#include "DataGateway.h"
#include "StreamingPacketsHelper.h"
#include "../system/Logger.h"
#include "../config/config.h"
#include "../compat/ArduinoCompat.h"

DataGateway::DataGateway()
    : homeTracker(nullptr),
      deadZoneTracker(nullptr),
      exerciseActive(false),
      exerciseStartTime(0),
      bleLiveAccumulator_({0.0f, 0.0f, 0.0f}),
      bleLiveAccumCount_(0),
      bleLiveAccumTimestamp_(0),
      bleDownsampleRatio_(1),
      currentOrientationMode_(StreamMode::off()),
      globalExerciseConfig(),  // Default constructor initializes to off
      activeOrientationMode(StreamMode::off()),
      activeHomeMode(StreamMode::off()),
      activeDeadZoneMode(StreamMode::off()) {
    
    // Initialize the metadata service
    metadataService = new MetadataService();
    
    // Initialize lastDownsampledSample with zeros
    lastDownsampledSample.orientation.timestamp = 0;
    lastDownsampledSample.orientation.pitch = 0;
    lastDownsampledSample.orientation.roll = 0;
    lastDownsampledSample.orientation.yaw = 0;
    lastDownsampledSample.accelX = 0;
    lastDownsampledSample.accelY = 0;
    lastDownsampledSample.accelZ = 0;
    
    // Create DataTracker
    orientationTracker = new DataTracker();
    
    LOG_INFO("DataGateway initialized with all services");
}

DataGateway::~DataGateway() {
    // Clean up any active exercise
    if (exerciseActive) {
        stopExercise();
    }
    
    // Delete all owned services
    if (orientationTracker) {
        delete orientationTracker;
        orientationTracker = nullptr;
    }
    
    if (metadataService) {
        delete metadataService;
        metadataService = nullptr;
    }
}

void DataGateway::startExercise(const ExerciseSegment::StreamingConfig& config, uint32_t durationSec,
                               const TimingConfig& timing) {
    Logger& logger = Logger::getInstance();
    
    // Log PSRAM status at start of exercise
    logger.printf("DataGateway: Starting exercise - Free PSRAM: %zu KB, Free Heap: %zu KB\n",
                  heap_caps_get_free_size(MALLOC_CAP_SPIRAM) / 1024, esp_get_free_heap_size() / 1024);
    
    // Clean up any previous exercise
    if (exerciseActive) {
        stopExercise();
    }
    
    // Clear metadata from previous exercises
    if (metadataService) {
        metadataService->clear();
    }

    exerciseActive = true;
    // Note: exerciseStartTime is set in updateMode() on first mode, right before recording starts

    // Reset mode tracking for new exercise
    currentModeIndex_ = 0;  // Start at mode 0
    
    // Store global exercise config for export decisions
    globalExerciseConfig = config;
    
    // Initialize active modes to off (will be set by updateMode)
    activeOrientationMode = StreamMode::off();
    activeHomeMode = StreamMode::off();
    activeDeadZoneMode = StreamMode::off();
    currentOrientationMode_ = StreamMode::off();

    // Calculate BLE downsample ratio based on IMU rate (streamOrientation called at IMU rate)
    // e.g., 3840Hz IMU -> 50Hz BLE = ratio 77
    if (timing.ble_live_frequency_hz > 0 && timing.ble_live_frequency_hz <= timing.imu_sampling_hz) {
        bleDownsampleRatio_ = (timing.imu_sampling_hz + (timing.ble_live_frequency_hz / 2)) / timing.ble_live_frequency_hz;
    } else {
        bleDownsampleRatio_ = 1;
    }

    // Reset BLE live streaming accumulator
    bleLiveAccumulator_ = {0.0f, 0.0f, 0.0f};
    bleLiveAccumCount_ = 0;
    bleLiveAccumTimestamp_ = 0;

    logger.printf("DataGateway: BLE downsample ratio = %u (IMU: %u Hz, BLE: %u Hz)\n",
                  bleDownsampleRatio_, timing.imu_sampling_hz, timing.ble_live_frequency_hz);

    // Send EXERCISE_START marker to notify app of exercise lifecycle
    logger.sendTrackingData("EXERCISE_START");
    logger.printf("DataGateway: Sent EXERCISE_START marker\n");
    
    // Log streaming modes for debugging
    if (hasBatchStreams()) {
        logger.printf("DataGateway: Batch mode active - data will be sent after exercise\n");
    }
    
    if (hasLiveStreams()) {
        logger.printf("DataGateway: Live binary streams active\n");
        // Set BLE connection interval for configured streaming rate
        logger.setConnectionIntervalForRate(timing.ble_live_frequency_hz);
    }

    // Initialize DataTracker for orientation (always create if any orientation mode needed)
    if (globalExerciseConfig.orientation.isActive()) {
        orientationTracker->initializeExercise(durationSec, timing.orientation_output_hz);

        // Start with off mode (will be updated by updateMode)
        if (!orientationTracker->start(StreamMode::off())) {
            logger.printf("Failed to start orientation tracking\n");
            exerciseActive = false;
            return;
        }
        logger.printf("Initialized orientation tracking for %u sec exercise at %u Hz\n",
                     durationSec, timing.orientation_output_hz);
    }
    
    // Create home position tracker if ANY home mode will be used during exercise
    if (globalExerciseConfig.home_position.isActive()) {
        homeTracker = new SimpleStreamingBuffer<HomePositionPacket>(
            STREAM_TYPE_HOME,
            [](const HomePositionPacket& packet) {
                Logger::getInstance().sendHomePositionData(packet);
            },
            timing.home_max_output_hz
        );

        // Allocate buffer for expected samples based on configured output rate
        if (homeTracker->initialize(durationSec * timing.home_max_output_hz)) {
            homeTracker->setMode(StreamMode::off());  // Start with off, updateMode will set actual mode
            logger.printf("Initialized home position buffer for %u sec at %u Hz\n",
                         durationSec, timing.home_max_output_hz);
        } else {
            logger.println("Failed to initialize home position buffer");
            delete homeTracker;
            homeTracker = nullptr;
        }
    }

    // Create deadzone tracker if ANY deadzone mode will be used during exercise
    if (globalExerciseConfig.deadzone.isActive()) {
        deadZoneTracker = new SimpleStreamingBuffer<DeadZonePacket>(
            STREAM_TYPE_DEADZONE,
            [](const DeadZonePacket& packet) {
                Logger::getInstance().sendDeadZoneData(packet);
            },
            timing.deadzone_max_output_hz
        );

        // Allocate buffer for expected samples based on configured output rate
        if (deadZoneTracker->initialize(durationSec * timing.deadzone_max_output_hz)) {
            deadZoneTracker->setMode(StreamMode::off());  // Start with off, updateMode will set actual mode
            logger.printf("Initialized deadzone buffer for %u sec at %u Hz\n",
                         durationSec, timing.deadzone_max_output_hz);
        } else {
            logger.println("Failed to initialize deadzone buffer");
            delete deadZoneTracker;
            deadZoneTracker = nullptr;
        }
    }
    
    logger.println("DataGateway: Exercise setup complete, waiting for first updateMode()");
}

void DataGateway::updateMode(const ExerciseSegment::StreamingConfig& config, const String& reason) {
    Logger& logger = Logger::getInstance();

    // Track mode transition if this is not the first mode
    if (currentModeIndex_ > 0) {
        // Record the transition from previous mode to new mode
        uint32_t sampleIndex = orientationTracker ? orientationTracker->getSampleCount() : 0;
        uint32_t timestamp = millis() - exerciseStartTime;

        addPhaseTransition(timestamp,
                          String(currentModeIndex_ - 1),
                          String(currentModeIndex_),
                          sampleIndex,
                          reason);

        logger.printf("DataGateway: Mode transition %d -> %d at sample %d, time %dms, reason: %s\n",
                     currentModeIndex_ - 1, currentModeIndex_, sampleIndex, timestamp, reason.c_str());
    } else {
        // First mode - set exerciseStartTime NOW, right before recording starts
        // This eliminates the gap from setup time in startExercise()
        exerciseStartTime = millis();
        logger.printf("DataGateway: Recording starts at %lu ms\n", exerciseStartTime);
    }

    // Increment mode index for next transition
    currentModeIndex_++;
    
    // Update active modes
    activeOrientationMode = config.orientation;
    activeHomeMode = config.home_position;
    activeDeadZoneMode = config.deadzone;
    currentOrientationMode_ = config.orientation;

    // Update DataTracker mode (record only, live streaming handled by DataGateway)
    if (orientationTracker) {
        // DataTracker only needs record mode, live is handled by DataGateway
        orientationTracker->setMode(StreamMode(false, config.orientation.record));
    }

    if (homeTracker) {
        homeTracker->setMode(config.home_position);
    }
    
    if (deadZoneTracker) {
        deadZoneTracker->setMode(config.deadzone);
    }
    
    logger.printf("StreamingManager: Updated streaming modes - orientation: (live=%d, record=%d), home: (live=%d, record=%d), deadzone: (live=%d, record=%d)\n",
                  config.orientation.live, config.orientation.record, 
                  config.home_position.live, config.home_position.record,
                  config.deadzone.live, config.deadzone.record);
}

void DataGateway::stopExercise() {
    if (!exerciseActive) {
        return;
    }

    // Mark exercise inactive FIRST to stop new writes
    exerciseActive = false;

    // Use last sample timestamp as actual_duration (more accurate than stopExercise call time)
    uint32_t lastSampleTimestamp = orientationTracker ? orientationTracker->getLastSampleTimestamp() : 0;
    uint32_t actualDuration = lastSampleTimestamp > 0 ? lastSampleTimestamp : (millis() - exerciseStartTime);
    this->setMetadata("actual_duration", (unsigned long)actualDuration);

    Logger& logger = Logger::getInstance();
    logger.println("StreamingManager: Stopping exercise and exporting data");

    bool hasBatchData = hasBatchStreams();

    // Stop orientation tracking BEFORE calculating means (prevents race condition)
    if (orientationTracker) {
        orientationTracker->stop();
    }

    // Now safe to calculate means (no concurrent writes)
    if (orientationTracker && orientationTracker->getSampleCount() > 0) {
        float pitchMean = orientationTracker->calculateMean(DataTracker::AXIS_PITCH);
        float rollMean = orientationTracker->calculateMean(DataTracker::AXIS_ROLL);
        float yawMean = orientationTracker->calculateMean(DataTracker::AXIS_YAW);

        // Add calibration values to metadata
        this->setMetadata("home_position_pitch", pitchMean);
        this->setMetadata("home_position_roll", rollMean);
        this->setMetadata("home_position_yaw", yawMean);

        logger.printf("DataGateway: Saved calibration values - Pitch: %.2f, Roll: %.2f, Yaw: %.2f\n",
                      pitchMean, rollMean, yawMean);
    }

    // Signal that tracking has ended and data transfer is starting
    logger.sendTrackingData("START_DATA_TRANSFER");
    logger.printf("Sending batch data...\n");

    // Export binary batch data if any batch streams are active
    if (hasBatchData) {
        // Set fastest connection interval for batch transfer
        logger.setConnectionIntervalForRate(300);

        // Start timing measurement
        uint32_t batchStartTime = millis();
        size_t totalBytes = 0;

        // Calculate expected bytes for logging
        if (orientationTracker) {
            totalBytes += orientationTracker->getSampleCount() * sizeof(OrientationPacket);
        }

        // Export all batch data via binary BATCH characteristic
        orientationTracker->exportBatch();
        delay(10);

        // Export home position batch data if needed
        if (homeTracker) {
            totalBytes += homeTracker->getSampleCount() * sizeof(HomePositionPacket);
            homeTracker->exportBatch();
            delay(10);
        }

        // Export deadzone batch data if needed
        if (deadZoneTracker) {
            totalBytes += deadZoneTracker->getSampleCount() * sizeof(DeadZonePacket);
            deadZoneTracker->exportBatch();
            delay(10);
        }

        // Calculate and report timing
        uint32_t batchDuration = millis() - batchStartTime;
        float throughputKBps = (totalBytes > 0 && batchDuration > 0)
                               ? (totalBytes / 1024.0f) / (batchDuration / 1000.0f)
                               : 0.0f;

        // Print to serial and BLE console
        logger.printf("BATCH_TRANSFER: %u bytes in %u ms (%.2f KB/s)\n",
                      totalBytes, batchDuration, throughputKBps);
    }

    // Export metadata (including mode transitions) through MetadataService
    if (metadataService) {
        logger.printf("DataGateway: Exporting metadata...\n");
        // Send METADATA_START marker
        logger.sendTrackingData("METADATA_START");

        // Export metadata lines
        metadataService->exportMetadata([](const String& line) {
            Logger::getInstance().sendTrackingData(line);
        });
        delay(10);
        // Send METADATA_END marker
        logger.sendTrackingData("METADATA_END");
    }
    delay(10);  // Small delay before EXERCISE_END

    // Send exercise lifecycle marker
    logger.sendTrackingData("EXERCISE_END");
    logger.printf("DataGateway: Sent EXERCISE_END marker\n");

    // Clean up trackers
    if (homeTracker) {
        delete homeTracker;
        homeTracker = nullptr;
    }

    if (deadZoneTracker) {
        delete deadZoneTracker;
        deadZoneTracker = nullptr;
    }

    // Reset active modes
    activeOrientationMode = StreamMode::off();
    activeHomeMode = StreamMode::off();
    activeDeadZoneMode = StreamMode::off();

    // Reset global exercise config
    globalExerciseConfig.orientation = StreamMode::off();
    globalExerciseConfig.home_position = StreamMode::off();
    globalExerciseConfig.deadzone = StreamMode::off();

    // Log PSRAM status at end of exercise
    logger.printf("DataGateway: Exercise stopped - Free PSRAM: %zu KB, Free Heap: %zu KB\n",
                  heap_caps_get_free_size(MALLOC_CAP_SPIRAM) / 1024, esp_get_free_heap_size() / 1024);

    // Set BLE connection to idle mode for power saving
    logger.setConnectionIntervalForRate(0);

    logger.println("DataGateway: Exercise stopped and protocol sequence completed");
}


void DataGateway::addHomePositionSample(const PitchRollYaw& base, const PitchRollYaw& move) {
    if (homeTracker && exerciseActive) {
        uint32_t timestamp_ms = millis() - exerciseStartTime;
        HomePositionPacket packet = createHomePositionPacket(
            timestamp_ms, base.pitch, base.roll, base.yaw, move.pitch, move.roll, move.yaw);
        homeTracker->addSample(packet);
    }
}

void DataGateway::addDeadZoneSample(const PitchRollYaw& thresholds) {
    if (deadZoneTracker && exerciseActive) {
        uint32_t timestamp_ms = millis() - exerciseStartTime;
        DeadZonePacket packet = createDeadZonePacket(
            timestamp_ms, thresholds.pitch, thresholds.roll, thresholds.yaw);
        deadZoneTracker->addSample(packet);
    }
}


bool DataGateway::hasLiveStreams() const {
    return globalExerciseConfig.orientation.live ||
           globalExerciseConfig.home_position.live ||
           globalExerciseConfig.deadzone.live;
}

bool DataGateway::hasBatchStreams() const {
    return globalExerciseConfig.orientation.record ||
           globalExerciseConfig.home_position.record ||
           globalExerciseConfig.deadzone.record;
}

// Orientation recording and streaming (split methods for clarity)

void DataGateway::recordOrientation(const DownsampledData& downsampledData) {
    // Store the last downsampled sample for commands that need it
    lastDownsampledSample = downsampledData;

    if (!exerciseActive) return;
    if (!currentOrientationMode_.record) return;
    if (!orientationTracker || !orientationTracker->isTracking()) return;

    // Convert absolute timestamp to relative timestamp
    OrientationSample rawSample = downsampledData.orientation;
    rawSample.timestamp = downsampledData.orientation.timestamp - exerciseStartTime;

    orientationTracker->storeSample(rawSample);
}

void DataGateway::streamOrientation(const OrientationData& delayedOrientation) {
    if (!exerciseActive) return;
    if (!currentOrientationMode_.live) return;

    // Create sample with relative timestamp
    uint32_t relativeTimestamp = millis() - exerciseStartTime;
    OrientationSample delayedSample = {
        relativeTimestamp,
        delayedOrientation.pitch,
        delayedOrientation.roll,
        delayedOrientation.yaw
    };

    sendLiveOrientationData(delayedSample);
}

void DataGateway::sendLiveOrientationData(const OrientationSample& sample) {
    // Accumulate for averaging
    bleLiveAccumulator_.pitch += sample.pitch;
    bleLiveAccumulator_.roll += sample.roll;
    bleLiveAccumulator_.yaw += sample.yaw;
    bleLiveAccumCount_++;

    // Store timestamp of first sample in window
    if (bleLiveAccumCount_ == 1) {
        bleLiveAccumTimestamp_ = sample.timestamp;
    }

    // When accumulated enough samples, average and send
    if (bleLiveAccumCount_ >= bleDownsampleRatio_) {
        float avgPitch = bleLiveAccumulator_.pitch / bleLiveAccumCount_;
        float avgRoll = bleLiveAccumulator_.roll / bleLiveAccumCount_;
        float avgYaw = bleLiveAccumulator_.yaw / bleLiveAccumCount_;

        OrientationSample avgSample = {
            bleLiveAccumTimestamp_,
            avgPitch,
            avgRoll,
            avgYaw
        };

        OrientationPacket packet = createOrientationPacket(avgSample);
        Logger::getInstance().sendOrientationData(packet);

        // Reset accumulator
        bleLiveAccumulator_ = {0.0f, 0.0f, 0.0f};
        bleLiveAccumCount_ = 0;
        bleLiveAccumTimestamp_ = 0;
    }
}

DownsampledData DataGateway::getLastDownsampledSample() const {
    return lastDownsampledSample;
}

// Metadata delegation methods

void DataGateway::setMetadata(const String& key, const String& value) {
    if (metadataService) {
        metadataService->setMetadata(key, value);
    }
}

void DataGateway::setMetadata(const String& key, int value) {
    if (metadataService) {
        metadataService->setMetadata(key, String(value));
    }
}

void DataGateway::setMetadata(const String& key, float value) {
    if (metadataService) {
        metadataService->setMetadata(key, String(value, 3));  // 3 decimal places
    }
}

void DataGateway::setMetadata(const String& key, unsigned long value) {
    if (metadataService) {
        metadataService->setMetadata(key, value);
    }
}

void DataGateway::addPhaseTransition(uint32_t timestamp, const String& oldPhase, 
                                     const String& newPhase, uint32_t sampleIndex, const String& reason) {
    if (metadataService) {
        metadataService->addPhaseTransition(timestamp, oldPhase, newPhase, sampleIndex, reason);
    }
}

void DataGateway::clearMetadata() {
    if (metadataService) {
        metadataService->clear();
    }
}

void DataGateway::exportMetadata(std::function<void(const String&)> outputCallback) {
    if (metadataService) {
        metadataService->exportMetadata(outputCallback);
    }
}