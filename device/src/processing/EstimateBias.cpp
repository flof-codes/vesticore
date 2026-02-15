#include "EstimateBias.h"
#include <cmath>

// sq macro for squaring (Arduino provides this)
#ifndef sq
#define sq(x) ((x)*(x))
#endif

// Constructor implementation
// Member init order must match declaration order in header
EstimateBias::EstimateBias(
    uint32_t samplingFreq,
    const float accelTempCoeff,
    const float gyroTempCoeff
) : _samplingFreq(samplingFreq),
    // _requiredStillSamples initialized in body
    // _accelSum, _gyroSum, _tempSum arrays initialized in body
    _stillSampleCount(0),
    // _accelBias, _gyroBias arrays initialized in body
    _refTemp(25.0f),  // Default reference temperature
    _accelTempCoeff(accelTempCoeff),
    _gyroTempCoeff(gyroTempCoeff),
    _biasValid(false)
{
    // Calculate how many samples we need for 0.6 seconds
    _requiredStillSamples = static_cast<uint32_t>(_samplingFreq * STILLNESS_THRESHOLD_SEC);
    
    // Initialize arrays
    for (int i = 0; i < 3; i++) {
        _accelSum[i] = 0.0f;
        _gyroSum[i] = 0.0f;
        _accelBias[i] = 0.0f;
        _gyroBias[i] = 0.0f;
    }
    _tempSum = 0.0f;
}

// Reset the running average accumulators
void EstimateBias::resetRunningAverage() {
    for (int i = 0; i < 3; i++) {
        _accelSum[i] = 0.0f;
        _gyroSum[i] = 0.0f;
    }
    _tempSum = 0.0f;
    _stillSampleCount = 0;
}

// Check if a sample indicates stillness
bool EstimateBias::checkStillness(float ax, float ay, float az, float gx, float gy, float gz) {
    // 1. Check gyroscope magnitude (if rotation detected, not still)
    float gyroMag = sq(gx) + sq(gy) + sq(gz);
    if (gyroMag > GYRO_THRESHOLD_2) {
        return false;
    }

    // 2. Check accelerometer magnitude (should be close to 1g)
    float accelMag = sq(ax) + sq(ay) + sq(az);
    if (fabsf(accelMag - 1.0f) > ACCEL_MAG_THRESHOLD_2) {
        return false;
    }
   
    // All checks passed - device is still
    return true;
}

// Add a new sample and update bias if enough still samples collected
void EstimateBias::addSample(float ax, float ay, float az, float gx, float gy, float gz, float temp) {
    // Check if this sample indicates stillness
    bool sampleIsStill = checkStillness(ax, ay, az, gx, gy, gz);
    
    if (sampleIsStill) {
        // Add to running averages
        _accelSum[0] += ax;
        _accelSum[1] += ay;
        _accelSum[2] += az;
        
        _gyroSum[0] += gx;
        _gyroSum[1] += gy;
        _gyroSum[2] += gz;
        
        _tempSum += temp;
        
        _stillSampleCount++;
        
        
        if (_stillSampleCount >= _requiredStillSamples) {
            calculateBias();
            _biasValid = true;
        }
    } else {
        // If not still, reset accumulators
        resetRunningAverage();
    }
}

// Calculate bias from the accumulated samples
void EstimateBias::calculateBias() {
    // Calculate averages
    float avgAccel[3], avgGyro[3], avgTemp;

    for (int i = 0; i < 3; i++) {
        avgAccel[i] = _accelSum[i] / _stillSampleCount;
        avgGyro[i] = _gyroSum[i] / _stillSampleCount;  // Gyro bias = average (should be zero when still)
    }
    avgTemp = _tempSum / _stillSampleCount;

    // For accelerometer: calculate magnitude
    float avgAccelMag = sqrtf(
        sq(avgAccel[0]) +
        sq(avgAccel[1]) +
        sq(avgAccel[2])
    );

    // Normalized direction vector scaled to exactly 1g
    float idealAccel[3] = {
        avgAccel[0] / avgAccelMag,
        avgAccel[1] / avgAccelMag,
        avgAccel[2] / avgAccelMag
    };

    // Bias is difference between actual and ideal
    float newAccelBias[3] = {
        avgAccel[0] - idealAccel[0],
        avgAccel[1] - idealAccel[1],
        avgAccel[2] - idealAccel[2]
    };

    // If this is the first bias estimate, just use it directly
    if (!_biasValid) {
        for (int i = 0; i < 3; i++) {
            _accelBias[i] = newAccelBias[i];
            _gyroBias[i] = avgGyro[i];
        }
    } else {
        // Otherwise, apply some smoothing to avoid jumps
        for (int i = 0; i < 3; i++) {
            _accelBias[i] = INV_ALPHA * _accelBias[i] + ALPHA * newAccelBias[i];
            _gyroBias[i] = INV_ALPHA * _gyroBias[i] + ALPHA * avgGyro[i];
        }
    }
    
    // Update reference temperature
    _refTemp = avgTemp;
    
    // Reset running average to start fresh
    resetRunningAverage();
}

// Apply bias correction with temperature compensation
void EstimateBias::correctReading(float &ax, float &ay, float &az, float &gx, float &gy, float &gz, float temp) {
    if (!_biasValid) {
        return;  // No correction without valid bias
    }
    
    // Calculate temperature difference from reference
    float tempDiff = temp - _refTemp;
    float accelTemp = _accelTempCoeff * tempDiff;
    float gyroTemp = _gyroTempCoeff * tempDiff;
    
    // Apply accel bias and temperature correction
    ax -= (_accelBias[0] + accelTemp);
    ay -= (_accelBias[1] + accelTemp);
    az -= (_accelBias[2] + accelTemp);
    
    // Apply gyro bias and temperature correction
    gx -= (_gyroBias[0] + gyroTemp);
    gy -= (_gyroBias[1] + gyroTemp);
    gz -= (_gyroBias[2] + gyroTemp);
}

// Get the current bias values
void EstimateBias::getBias(float accelBias[3], float gyroBias[3]) {
    for (int i = 0; i < 3; i++) {
        accelBias[i] = _accelBias[i];
        gyroBias[i] = _gyroBias[i];
    }
}