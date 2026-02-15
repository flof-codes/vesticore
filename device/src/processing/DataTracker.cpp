#include "DataTracker.h"
#include "../streaming/PSRAMBuffer.h"
#include "OrientationEstimator.h"
#include "../streaming/StreamingPackets.h"
#include "../streaming/StreamingPacketsHelper.h"
#include "../compat/ArduinoCompat.h"
#include <new>
#include <algorithm>

DataTracker::DataTracker()
    : maxDurationSeconds(180),  // Default to 3 minutes
      psramBuffer(nullptr),
      currentMode(StreamMode::off()),
      maxSamples(0),
      trackingStartTime(0),
      isCurrentlyTracking(false),
      bufferAllocated(false) {
}

DataTracker::~DataTracker() {
    if (psramBuffer) {
        delete psramBuffer;
        psramBuffer = nullptr;
    }
}

void DataTracker::initializeExercise(uint32_t durationSeconds, uint16_t orientationOutputHz) {
    if (isCurrentlyTracking.load(std::memory_order_acquire)) {
        logger.printf("Cannot initialize exercise while tracking\n");
        return;
    }

    // Reset state
    maxDurationSeconds = durationSeconds;
    currentMode.store(StreamMode::off(), std::memory_order_relaxed);
    trackingStartTime = 0;

    // Cleanup existing buffer
    if (psramBuffer) {
        delete psramBuffer;
        psramBuffer = nullptr;
    }
    bufferAllocated.store(false, std::memory_order_release);

    // Calculate total samples needed (16 bytes per OrientationSample)
    maxSamples = (durationSeconds + BUFFER_EXTRA_SECONDS) * orientationOutputHz;

    // Allocate PSRAM buffer directly (use nothrow for OOM safety)
    psramBuffer = new (std::nothrow) PSRAMBuffer(maxSamples);
    if (!psramBuffer) {
        logger.printf("Failed to allocate PSRAMBuffer object\n");
        return;
    }

    if (!psramBuffer->initialize()) {
        logger.printf("Failed to initialize PSRAM buffer\n");
        delete psramBuffer;
        psramBuffer = nullptr;
        return;
    }

    bufferAllocated.store(true, std::memory_order_release);
    logger.printf("DataTracker initialized: %zu samples in PSRAM (%zu KB)\n",
                  maxSamples, (maxSamples * sizeof(OrientationSample)) / 1024);
}

bool DataTracker::start(const StreamMode& mode) {
    if (isCurrentlyTracking.load(std::memory_order_acquire)) {
        logger.printf("DataTracker already tracking\n");
        return false;
    }

    if (!bufferAllocated.load(std::memory_order_acquire) || !psramBuffer) {
        logger.printf("Buffer not allocated\n");
        return false;
    }

    // Reset PSRAM buffer (clears write index)
    psramBuffer->clear();
    trackingStartTime = millis();

    currentMode.store(mode, std::memory_order_release);
    isCurrentlyTracking.store(true, std::memory_order_release);

    return true;
}

void DataTracker::stop() {
    if (!isCurrentlyTracking.load(std::memory_order_acquire)) {
        return;
    }

    // Stop tracking first - use release to ensure all pending writes complete
    isCurrentlyTracking.store(false, std::memory_order_release);
    currentMode.store(StreamMode::off(), std::memory_order_release);

    size_t finalSampleCount = getSampleCount();
    logger.printf("DataTracker stopped, %zu samples collected\n", finalSampleCount);
}

void DataTracker::setMode(const StreamMode& newMode) {
    StreamMode oldMode = currentMode.load(std::memory_order_acquire);
    currentMode.store(newMode, std::memory_order_release);

    if (isCurrentlyTracking.load(std::memory_order_acquire)) {
        logger.printf("DataTracker mode changed - live: %s->%s, record: %s->%s\n",
                      oldMode.live ? "true" : "false", newMode.live ? "true" : "false",
                      oldMode.record ? "true" : "false", newMode.record ? "true" : "false");
    }
}

void DataTracker::storeSample(const OrientationSample& sample) {
    if (!bufferAllocated.load(std::memory_order_acquire) || !psramBuffer) {
        return;
    }

    // PSRAMBuffer::store() handles capacity check and index increment
    // Returns false if buffer full (logs internally on first failure)
    psramBuffer->store(&sample, 1);
}

size_t DataTracker::getSampleCount() const {
    return psramBuffer ? psramBuffer->getSampleCount() : 0;
}

uint32_t DataTracker::getLastSampleTimestamp() const {
    size_t count = getSampleCount();
    if (count == 0 || !bufferAllocated.load(std::memory_order_acquire) || !psramBuffer) {
        return 0;
    }

    // Read the last sample from PSRAM
    OrientationSample lastSample;
    psramBuffer->readFromPSRAM(&lastSample, count - 1, 1);
    return lastSample.timestamp;
}

void DataTracker::exportBatch() {
    size_t samples = getSampleCount();
    if (samples == 0 || !bufferAllocated.load(std::memory_order_acquire) || !psramBuffer) {
        logger.printf("DataTracker: No samples to export\n");
        return;
    }

    // Calculate means for centering the data
    float pitchMean = calculateMean(AXIS_PITCH);
    float rollMean = calculateMean(AXIS_ROLL);
    float yawMean = calculateMean(AXIS_YAW);

    logger.printf("DataTracker: Calculated means - Pitch: %.2f, Roll: %.2f, Yaw: %.2f\n",
                  pitchMean, rollMean, yawMean);

    // Create and send batch header
    BatchHeader header;
    header.marker = BATCH_MARKER;
    header.stream_type = STREAM_TYPE_ORIENTATION;
    header.sample_count = samples;
    header.total_bytes = samples * sizeof(OrientationPacket);

    logger.sendBatchData(STREAM_TYPE_ORIENTATION, (uint8_t*)&header, sizeof(BatchHeader));
    logger.printf("DataTracker: Sent batch header - %zu samples, %u bytes\n", samples, header.total_bytes);

    // Export directly from PSRAM (single path, no ring buffer)
    const size_t MAX_CHUNK_SAMPLES = 512 / sizeof(OrientationPacket);
    OrientationSample readBuffer[MAX_CHUNK_SAMPLES];

    for (size_t i = 0; i < samples; i += MAX_CHUNK_SAMPLES) {
        size_t toRead = std::min(MAX_CHUNK_SAMPLES, samples - i);
        psramBuffer->readFromPSRAM(readBuffer, i, toRead);

        OrientationPacket packets[MAX_CHUNK_SAMPLES];
        for (size_t j = 0; j < toRead; j++) {
            OrientationSample offsetSample = readBuffer[j];
            offsetSample.pitch -= pitchMean;
            offsetSample.roll -= rollMean;
            offsetSample.yaw -= yawMean;
            packets[j] = createOrientationPacket(offsetSample);
        }

        logger.sendBatchData(STREAM_TYPE_ORIENTATION, (uint8_t*)packets, toRead * sizeof(OrientationPacket));
    }

    logger.printf("DataTracker: Batch export complete\n");
}

float DataTracker::calculateMean(Axis axis) const {
    size_t totalSamples = getSampleCount();
    if (!bufferAllocated.load(std::memory_order_acquire) || !psramBuffer || totalSamples == 0) {
        return 0.0f;
    }

    float sum = 0.0f;
    const size_t CHUNK_SIZE = 100;
    OrientationSample chunk[CHUNK_SIZE];

    for (size_t i = 0; i < totalSamples; i += CHUNK_SIZE) {
        size_t toRead = std::min(CHUNK_SIZE, totalSamples - i);
        psramBuffer->readFromPSRAM(chunk, i, toRead);

        for (size_t j = 0; j < toRead; j++) {
            switch (axis) {
                case AXIS_PITCH: sum += chunk[j].pitch; break;
                case AXIS_ROLL: sum += chunk[j].roll; break;
                case AXIS_YAW: sum += chunk[j].yaw; break;
            }
        }
    }

    return sum / totalSamples;
}
