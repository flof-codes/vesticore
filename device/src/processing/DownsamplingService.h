#ifndef DOWNSAMPLING_SERVICE_H
#define DOWNSAMPLING_SERVICE_H

#if defined(UNIT_TEST_BUILD) && !defined(ARDUINO)
#include "../../test/mocks/ArduinoMock.h"
#else
#include "../compat/ArduinoCompat.h"
#endif

#include "../types/OrientationTypes.h"
#include "../system/IRateConfigurable.h"

// DownsampledData is already defined in OrientationTypes.h
// It contains:
//   OrientationSample orientation;  // timestamp, pitch, roll, yaw
//   float accelX, accelY, accelZ;   // acceleration axes

/**
 * High-performance downsampling service for sensor data
 * 
 * Implements Exponential Moving Average (EMA) filtering for anti-aliasing
 * and rate reduction from high-frequency sensor input to lower output rate.
 * 
 * Features:
 * - Configurable input/output rates (default: 3840Hz → 100Hz)
 * - First-order low-pass filter with Nyquist-based cutoff
 * - Zero dynamic memory allocation
 * - Thread-safe for single-writer pattern (IMU rate feedback loop)
 */
class DownsamplingService : public IRateConfigurable {
private:
    // Configuration (mutable to support reconfiguration)
    uint16_t inputRate;
    uint16_t outputRate;
    uint16_t downsampleRatio;
    float alpha;  // EMA coefficient for anti-aliasing
    float oneMinusAlpha;  // Optimization: Precomputed (1.0 - alpha)
    
    // Filter state variables
    float emaPitch, emaRoll, emaYaw;
    float emaAccelX, emaAccelY, emaAccelZ;
    uint16_t downsampleCounter;
    
    // Result storage (instance member to avoid allocation)
    DownsampledData result;
    
    // Flag for main loop to check (volatile for multi-core access)
    volatile bool newSampleAvailable;
    
    /**
     * Reset EMA filter states to zero
     */
    void resetEMA();
    
public:
    /**
     * Constructor
     * @param inputRateHz Input sampling rate in Hz (e.g., 4000)
     * @param outputRateHz Output sampling rate in Hz (e.g., 100)
     */
    DownsamplingService(uint16_t inputRateHz = 4000, uint16_t outputRateHz = 100);
    
    /**
     * Process a raw sample with EMA filtering and downsampling
     * 
     * @param rawOrientation Raw orientation data from sensors
     * @param rawAcceleration Raw acceleration data from sensors
     * @return Pointer to downsampled data when ready (every Nth sample), nullptr otherwise
     *         WARNING: The returned pointer is only valid until the next call to processSample()
     *         Callers must copy the data immediately if they need to store it
     */
    DownsampledData* processSample(const OrientationData& rawOrientation,
                                  const AccelerationData& rawAcceleration);
    
    /**
     * Reset all filter state and counters
     * After reset, will need N samples before first output
     */
    void reset();

    /**
     * Reconfigure the downsampling service with new rates (IRateConfigurable interface)
     * Recalculates downsample ratio and EMA alpha coefficient
     * Resets all filter state for clean start
     *
     * @param imuRateHz New IMU sampling rate in Hz (e.g., 3840)
     * @param outputRateHz New output sampling rate in Hz (e.g., 100)
     */
    void reconfigureRates(uint32_t imuRateHz, uint32_t outputRateHz) override;

    /**
     * Get the EMA filter coefficient (for debugging/testing)
     * @return Alpha value (0 < α < 1)
     */
    float getAlpha() const { return alpha; }
    
    /**
     * Get the downsample ratio (input rate / output rate)
     * @return Number of input samples per output sample
     */
    uint16_t getDownsampleRatio() const { return downsampleRatio; }

    /**
     * Get the actual achieved output rate after integer downsampling
     * This accounts for integer quantization (e.g., 3840 Hz / 38 = 101.05 Hz, not 100 Hz)
     * @return Actual output rate in Hz (inputRate / downsampleRatio)
     */
    uint16_t getActualOutputRate() const { return inputRate / downsampleRatio; }

    /**
     * Get the last downsampled sample
     * @return Last downsampled data (may be zero if no samples processed yet)
     */
    DownsampledData getLastDownsampledSample() const { return result; }
    
    /**
     * Check if a new downsampled sample is available and clear the flag
     * Used by main loop to detect when new output rate data is ready
     * @return true if new sample available since last check
     */
    bool hasNewDownsampledSample() {
        bool hasNew = newSampleAvailable;
        newSampleAvailable = false;
        return hasNew;
    }
};

#endif // DOWNSAMPLING_SERVICE_H