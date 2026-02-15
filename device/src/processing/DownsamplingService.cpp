#include "DownsamplingService.h"
#include "../compat/ArduinoCompat.h"
#include <math.h>
#include <algorithm>

DownsamplingService::DownsamplingService(uint16_t inputRateHz, uint16_t outputRateHz)
    : inputRate(inputRateHz),
      outputRate(std::min(outputRateHz, inputRateHz)),  // Clamp to prevent divide-by-zero
      downsampleRatio(inputRateHz / std::min(outputRateHz, inputRateHz)),
      alpha(1.0f - exp(-2.0f * PI * (std::min(outputRateHz, inputRateHz) / 2.0f) / inputRateHz)),
      oneMinusAlpha(1.0f - alpha),  // Optimization: Precompute (1.0 - alpha) once
      downsampleCounter(0),
      newSampleAvailable(false) {
    
    // Initialize filter states
    resetEMA();
    
    // Initialize result structure
    result.orientation = {0, 0.0f, 0.0f, 0.0f};  // timestamp, pitch, roll, yaw
    result.accelX = 0.0f;
    result.accelY = 0.0f;
    result.accelZ = 0.0f;
}

DownsampledData* DownsamplingService::processSample(const OrientationData& rawOrientation,
                                                   const AccelerationData& rawAcceleration) {
    
    // Optimize: Update EMA filters for all channels (anti-aliasing)
    // Use precomputed oneMinusAlpha to avoid 6 subtractions per call (23,040/sec at 3840 Hz)
    emaPitch = alpha * rawOrientation.pitch + oneMinusAlpha * emaPitch;
    emaRoll = alpha * rawOrientation.roll + oneMinusAlpha * emaRoll;
    emaYaw = alpha * rawOrientation.yaw + oneMinusAlpha * emaYaw;
    emaAccelX = alpha * rawAcceleration.x + oneMinusAlpha * emaAccelX;
    emaAccelY = alpha * rawAcceleration.y + oneMinusAlpha * emaAccelY;
    emaAccelZ = alpha * rawAcceleration.z + oneMinusAlpha * emaAccelZ;
    
    // Increment downsample counter
    downsampleCounter++;
    
    // Check if we've reached the downsample ratio
    if (downsampleCounter >= downsampleRatio) {
        downsampleCounter = 0;
        
        // Fill result with filtered data
        result.orientation.timestamp = millis();  // Absolute time, DataGateway will convert to relative
        result.orientation.pitch = emaPitch;
        result.orientation.roll = emaRoll;
        result.orientation.yaw = emaYaw;
        result.accelX = emaAccelX;
        result.accelY = emaAccelY;
        result.accelZ = emaAccelZ;
        
        // Set flag for main loop
        newSampleAvailable = true;
        
        // Return pointer to instance member
        return &result;
    }
    
    // Not ready yet
    return nullptr;
}

void DownsamplingService::reset() {
    resetEMA();
    downsampleCounter = 0;
    newSampleAvailable = false;
}

void DownsamplingService::reconfigureRates(uint32_t imuRateHz, uint32_t outputRateHz) {
    // Clamp output rate to IMU rate to prevent divide-by-zero
    // (Can't downsample to higher rate than input)
    outputRateHz = std::min(outputRateHz, imuRateHz);

    // Update rates
    inputRate = (uint16_t)imuRateHz;
    outputRate = (uint16_t)outputRateHz;

    // Recalculate derived values (downsampleRatio now guaranteed >= 1)
    downsampleRatio = imuRateHz / outputRateHz;
    alpha = 1.0f - exp(-2.0f * PI * (outputRateHz / 2.0f) / imuRateHz);
    oneMinusAlpha = 1.0f - alpha;

    // Reset state for clean start
    reset();
}

void DownsamplingService::resetEMA() {
    emaPitch = 0.0f;
    emaRoll = 0.0f;
    emaYaw = 0.0f;
    emaAccelX = 0.0f;
    emaAccelY = 0.0f;
    emaAccelZ = 0.0f;
}