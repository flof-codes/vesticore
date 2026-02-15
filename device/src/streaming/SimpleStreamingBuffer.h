#ifndef SIMPLE_STREAMING_BUFFER_H
#define SIMPLE_STREAMING_BUFFER_H

#if defined(UNIT_TEST_BUILD) && !defined(ARDUINO)
#include "../../test/mocks/ArduinoMock.h"
#else
#include "../compat/ArduinoCompat.h"
#endif

#include <functional>
#include <cstring>
#include "StreamMode.h"
#include "../system/Logger.h"
#include "../config/config.h"
#include "StreamingPackets.h"
#include "../compat/ArduinoCompat.h"

/**
 * SimpleStreamingBuffer - Generic PSRAM-based buffer template for streaming data
 * 
 * This template class provides a unified approach for buffering and streaming
 * different types of data packets. It supports live streaming with rate limiting,
 * batch storage, and hybrid modes.
 * 
 * @tparam T The packet type to store (must be POD type)
 */
template<typename T>
class SimpleStreamingBuffer {
private:
    uint8_t* psramBuffer;
    size_t maxSamples;
    size_t writeIndex;
    size_t storedSamples;
    StreamMode mode;
    uint8_t streamType;
    
    // Callback for live data transmission
    std::function<void(const T&)> liveDataCallback;

    // Rate limiting for live output (configurable per instance)
    uint32_t lastLiveOutputTime;
    uint32_t live_throttle_interval_ms_;

public:
    /**
     * Constructor
     * @param type Stream type identifier (STREAM_TYPE_HOME, etc.)
     * @param callback Function to call for live data transmission
     * @param liveThrottleHz Maximum live streaming rate in Hz (default: 10 Hz)
     */
    SimpleStreamingBuffer(uint8_t type, std::function<void(const T&)> callback, uint16_t liveThrottleHz = 10)
        : psramBuffer(nullptr),
          maxSamples(0),
          writeIndex(0),
          storedSamples(0),
          mode(StreamMode::off()),
          streamType(type),
          liveDataCallback(callback),
          lastLiveOutputTime(0),
          live_throttle_interval_ms_(1000 / liveThrottleHz) {
    }
    
    /**
     * Destructor - frees PSRAM buffer
     */
    ~SimpleStreamingBuffer() {
        if (psramBuffer) {
            free(psramBuffer);
            psramBuffer = nullptr;
        }
    }
    
    /**
     * Initialize buffer with PSRAM allocation
     * @param samples Maximum number of samples to store
     * @return true if allocation successful
     */
    bool initialize(size_t samples) {
        // Clean up any existing buffer
        if (psramBuffer) {
            free(psramBuffer);
            psramBuffer = nullptr;
        }
        
        maxSamples = samples;
        writeIndex = 0;
        storedSamples = 0;
        
        // Allocate PSRAM buffer
        size_t bufferSize = samples * sizeof(T);
        psramBuffer = (uint8_t*)ps_malloc(bufferSize);
        
        if (!psramBuffer) {
            Logger::getInstance().printf("Failed to allocate %u bytes in PSRAM for stream type %d\n", 
                                       bufferSize, streamType);
            return false;
        }
        
        Logger::getInstance().printf("Allocated %u bytes in PSRAM for stream type %d (%u samples)\n", 
                                   bufferSize, streamType, samples);
        return true;
    }
    
    /**
     * Set output mode
     * @param newMode Data output mode (LIVE, BATCH, HYBRID)
     */
    void setMode(const StreamMode& newMode) {
        mode = newMode;
        lastLiveOutputTime = 0;
    }
    
    /**
     * Add sample to buffer
     * @param sample Sample to add
     */
    void addSample(const T& sample) {
        // Handle live streaming
        if (mode.live) {
            sendLiveData(sample);
        }
        
        // Handle batch storage
        if (mode.record && psramBuffer) {
            if (storedSamples < maxSamples) {
                // Copy sample to PSRAM
                T* buffer = reinterpret_cast<T*>(psramBuffer);
                memcpy(&buffer[writeIndex], &sample, sizeof(T));
                
                writeIndex = (writeIndex + 1) % maxSamples;
                storedSamples++;
            }
        }
    }
    
    /**
     * Export batch data with header
     */
    void exportBatch() {
        if (!mode.record) {
            return;  // Nothing to export - not recording
        }
        
        if (!psramBuffer || storedSamples == 0) {
            return;  // No data to export
        }
        
        Logger& logger = Logger::getInstance();
        
        // Create and send batch header
        BatchHeader header;
        header.marker = BATCH_MARKER;
        header.stream_type = streamType;
        header.sample_count = storedSamples;
        header.total_bytes = storedSamples * sizeof(T);
        
        logger.sendBatchData(streamType, (uint8_t*)&header, sizeof(BatchHeader));
        
        // Send data in chunks
        T* buffer = reinterpret_cast<T*>(psramBuffer);
        size_t samplesRemaining = storedSamples;
        size_t currentIndex = 0;
        
        const size_t MAX_CHUNK_SAMPLES = 512 / sizeof(T);  // Max samples per BLE chunk
        
        while (samplesRemaining > 0) {
            size_t samplesToSend = min(samplesRemaining, MAX_CHUNK_SAMPLES);
            size_t bytesToSend = samplesToSend * sizeof(T);
            
            logger.sendBatchData(streamType, (uint8_t*)&buffer[currentIndex], bytesToSend);
            
            currentIndex += samplesToSend;
            samplesRemaining -= samplesToSend;
        }
        
        logger.printf("Exported %u samples (%u bytes) for stream type %d\n", 
                     storedSamples, header.total_bytes, streamType);
    }
    
    /**
     * Get number of stored samples
     */
    size_t getSampleCount() const { return storedSamples; }
    
    /**
     * Get current mode
     */
    StreamMode getMode() const { return mode; }
    
private:
    /**
     * Send live data with rate limiting
     * @param sample Sample to send
     */
    void sendLiveData(const T& sample) {
        uint32_t now = ::millis();  // Use global scope to ensure Arduino's millis()
        uint32_t timeSinceLast = now - lastLiveOutputTime;

        if (timeSinceLast >= live_throttle_interval_ms_) {
            if (liveDataCallback) {
                liveDataCallback(sample);
            }
            lastLiveOutputTime = now;
        }
    }
};

// Rate configuration constant is now in config.h

#endif // SIMPLE_STREAMING_BUFFER_H