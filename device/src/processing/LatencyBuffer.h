#ifndef LATENCY_BUFFER_H
#define LATENCY_BUFFER_H

#include "../config/config.h"
#include <cstring>
#include <mutex>
#include <atomic>
#include "../system/Logger.h"
#include "../system/IRateConfigurable.h"

/**
 * High-performance latency buffer for orientation samples
 * Implements a ring buffer where push() returns the element being overwritten
 * Buffer size is calculated based on desired latency and sample rate
 */
template<typename T>
class LatencyBuffer : public IRateConfigurable {
private:
    T* buffer;
    size_t bufferSize;
    size_t writeIndex;
    bool filled;
    uint32_t currentLatencyMs;
    uint32_t sampleRate;
    mutable std::mutex bufferMutex;

public:
    /**
     * Constructor
     * @param latencyMs Desired latency in milliseconds
     * @param sampleRateHz Sample rate in Hz (default: SYSTEM_IMU_SAMPLE_RATE_HZ)
     */
    explicit LatencyBuffer(uint32_t latencyMs, uint32_t sampleRateHz = SYSTEM_IMU_SAMPLE_RATE_HZ) 
        : currentLatencyMs(latencyMs), sampleRate(sampleRateHz) {
        // Calculate buffer size: latency (ms) * sample rate (Hz) / 1000
        bufferSize = (latencyMs * sampleRate + 999) / 1000; // Round up
        if (bufferSize == 0) bufferSize = 1; // Minimum buffer size
        
        buffer = new T[bufferSize];
        writeIndex = 0;
        filled = false;
        
        // Initialize buffer with zeros
        memset(buffer, 0, bufferSize * sizeof(T));
    }
    
    /**
     * Destructor
     */
    ~LatencyBuffer() {
        delete[] buffer;
    }
    
    /**
     * Push new sample and return the overwritten sample
     * @param sample New sample to store
     * @return The sample that was overwritten (delayed by latency)
     */
    inline T pushAndPull(const T& sample) {
        std::lock_guard<std::mutex> lock(bufferMutex);
        T delayed = buffer[writeIndex];
        buffer[writeIndex] = sample;
        
        writeIndex++;
        if (writeIndex >= bufferSize) {
            writeIndex = 0;
            filled = true;
        }
        
        return delayed;
    }
    
    /**
     * Set new latency and resize buffer accordingly (thread-safe)
     * @param latencyMs New desired latency in milliseconds
     */
    void setLatency(uint32_t latencyMs) {
       
        std::lock_guard<std::mutex> lock(bufferMutex);
        
        if (latencyMs == currentLatencyMs) {
            return; // No change needed
        }
        
        currentLatencyMs = latencyMs;
        
        // Calculate new buffer size
        size_t newBufferSize = (latencyMs * sampleRate + 999) / 1000; // Round up
        if (newBufferSize == 0) newBufferSize = 1; // Minimum buffer size
        
        if (newBufferSize != bufferSize) {
            // Allocate new buffer
            T* newBuffer = new T[newBufferSize];
            memset(newBuffer, 0, newBufferSize * sizeof(T));
            
            // Delete old buffer and update
            delete[] buffer;
            buffer = newBuffer;
            bufferSize = newBufferSize;
            writeIndex = 0;
            filled = false;
        }

        Logger::getInstance().printf("\n\n!!! - Setting latency to %u ms\n", latencyMs);
        Logger::getInstance().printf("!!! - Buffer size is now %zu samples (%.1f ms)\n",
                                      bufferSize, (float(bufferSize) * 1000.0f) / sampleRate);
    }

    /**
     * Reconfigure the sample rate at runtime (IRateConfigurable interface)
     * Recalculates buffer size based on new sample rate and current latency
     * Should be called before exercise start to match configured IMU rate
     *
     * @param imuRateHz IMU sampling rate in Hz (used for buffer sizing)
     * @param outputRateHz Output rate (unused by LatencyBuffer)
     */
    void reconfigureRates(uint32_t imuRateHz, uint32_t outputRateHz) override {
        // outputRateHz is unused - LatencyBuffer only cares about IMU rate
        (void)outputRateHz;

        std::lock_guard<std::mutex> lock(bufferMutex);

        if (imuRateHz == sampleRate) {
            return; // No change needed
        }

        sampleRate = imuRateHz;

        // Recalculate buffer size with new sample rate
        size_t newBufferSize = (currentLatencyMs * sampleRate + 999) / 1000; // Round up
        if (newBufferSize == 0) newBufferSize = 1; // Minimum buffer size

        if (newBufferSize != bufferSize) {
            // Allocate new buffer
            T* newBuffer = new T[newBufferSize];
            memset(newBuffer, 0, newBufferSize * sizeof(T));

            // Delete old buffer and update
            delete[] buffer;
            buffer = newBuffer;
            bufferSize = newBufferSize;
            writeIndex = 0;
            filled = false;
        }

        Logger::getInstance().printf("LatencyBuffer rate reconfigured: %u Hz\n", imuRateHz);
        Logger::getInstance().printf("Buffer size: %zu samples (%.1f ms actual latency)\n",
                                      bufferSize, (float(bufferSize) * 1000.0f) / sampleRate);
    }

    /**
     * Get current latency setting in milliseconds
     */
    uint32_t getLatencyMs() const {
        return currentLatencyMs;
    }
    
    /**
     * Get buffer size (number of samples for the specified latency)
     */
    size_t size() const { 
        return bufferSize; 
    }
    
    /**
     * Get actual latency in milliseconds
     */
    float getActualLatencyMs() const {
        return (float(bufferSize) * 1000.0f) / sampleRate;
    }
    
    /**
     * Check if buffer has been filled at least once (valid delayed data available)
     */
    bool hasValidDelayedData() const { 
        return filled; 
    }
    
    /**
     * Peek at the delayed sample without consuming it
     */
    const T& peekDelayed() const {
        return buffer[writeIndex];
    }
};

#endif // LATENCY_BUFFER_H