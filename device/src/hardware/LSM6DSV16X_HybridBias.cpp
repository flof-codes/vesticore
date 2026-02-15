#include "LSM6DSV16X_HybridBias.h"
#include <math.h>

// Constructor
LSM6DSV16X_HybridBias::LSM6DSV16X_HybridBias(uint32_t samplingFreq)
    : _samplingFreq(samplingFreq),
      _dt(1.0f / samplingFreq),
      _vibrationScale(1.0f),
      _stillSampleCount(0),
      _motionSampleCount(0),
      _refTemp(25.0f),
      _biasValid(false),
      _biasConfidence(0.0f),
      _continuousAlpha(0.00001f),  // ~100s time constant at IMU_rate/4
      _gravityInitialized(false),
      _recentMotionLevel(0.0f),
      _lastStillnessUpdate(0)
{
    // At 4kHz, we need fewer samples for stillness (0.5s = 2000 samples)
    _requiredStillSamples = static_cast<uint32_t>(_samplingFreq * STILLNESS_DURATION_SEC);

    // Adjust thresholds for high-frequency noise
    float noiseScale = sqrtf(_samplingFreq / 1000.0f); // Scale with frequency
    _gyroThreshold = GYRO_THRESHOLD_BASE * noiseScale;
    _accelThreshold = ACCEL_THRESHOLD_BASE * noiseScale;
    updateCachedThresholds();  // Precompute squared thresholds

    // Initialize arrays
    for (int i = 0; i < 3; i++) {
        _accelSum[i] = 0.0f;
        _gyroSum[i] = 0.0f;
        _accelBias[i] = 0.0f;
        _gyroBias[i] = 0.0f;
        _gravityVector[i] = 0.0f;
    }
    _gravityVector[2] = 1.0f; // Z-axis gravity
    _tempSum = 0.0f;
}

// Main update - HYBRID approach
void LSM6DSV16X_HybridBias::addSample(float ax, float ay, float az, 
                                      float gx, float gy, float gz, float temp) {
    // Update motion statistics
    updateMotionStatistics(gx, gy, gz);
    
    // Check for stillness
    bool isStill = detectStillness(ax, ay, az, gx, gy, gz);
    
    if (isStill) {
        // STILLNESS MODE: Accumulate for precise estimation
        _accelSum[0] += ax;
        _accelSum[1] += ay;
        _accelSum[2] += az;
        
        _gyroSum[0] += gx;
        _gyroSum[1] += gy;
        _gyroSum[2] += gz;
        
        _tempSum += temp;
        _stillSampleCount++;
        _motionSampleCount = 0;
        
        // Update bias when enough samples
        if (_stillSampleCount >= _requiredStillSamples) {
            updateStillnessBias();
            _lastStillnessUpdate = millis();
        }
    } else {
        // MOTION MODE: Use continuous estimation
        _motionSampleCount++;
        
        // Reset stillness accumulator if not enough samples
        if (_stillSampleCount > 0 && _stillSampleCount < _requiredStillSamples) {
            resetAccumulator();
        }
        
        // Only do continuous update if we have initial bias
        if (_biasValid) {
            // Reduce update rate to save computation at 4kHz
            if (_motionSampleCount % 4 == 0) {  // Update at 1kHz during motion
                updateContinuousBias(ax, ay, az, gx, gy, gz);
            }
        }
    }
}

// Update cached squared thresholds (call when _vibrationScale or thresholds change)
void LSM6DSV16X_HybridBias::updateCachedThresholds() {
    float gyroThreshScaled = _gyroThreshold * _vibrationScale;
    _gyroThresh2 = gyroThreshScaled * gyroThreshScaled;
    float accelThreshScaled = _accelThreshold * _vibrationScale;
    _accelThresh2 = accelThreshScaled * accelThreshScaled;
}

// Stillness detection optimized for 4kHz
bool LSM6DSV16X_HybridBias::detectStillness(float ax, float ay, float az,
                                            float gx, float gy, float gz) {
    // Quick gyro check first (most discriminative)
    float gyroMag2 = gx*gx + gy*gy + gz*gz;  // Avoid sqrt
    if (gyroMag2 > _gyroThresh2) {
        return false;
    }

    // Accel magnitude check
    float accelMag = ax*ax + ay*ay + az*az;
    if (fabsf(accelMag - 1.0f) > _accelThresh2) {
        return false;
    }

    return true;
}

// High-quality bias estimation during stillness
void LSM6DSV16X_HybridBias::updateStillnessBias() {
    // Calculate averages
    float invCount = 1.0f / _stillSampleCount;
    float avgAccel[3], avgGyro[3], avgTemp;

    for (int i = 0; i < 3; i++) {
        avgAccel[i] = _accelSum[i] * invCount;
        avgGyro[i] = _gyroSum[i] * invCount;  // Gyro bias = average (should be zero when still)
    }
    avgTemp = _tempSum * invCount;

    // Accelerometer bias calculation
    float accelMag = sqrtf(avgAccel[0]*avgAccel[0] +
                         avgAccel[1]*avgAccel[1] +
                         avgAccel[2]*avgAccel[2]);

    float newAccelBias[3];
    if (accelMag > 0.8f && accelMag < 1.2f) {
        // Get gravity direction
        float invMag = 1.0f / accelMag;
        float gravityDir[3];
        for (int i = 0; i < 3; i++) {
            gravityDir[i] = avgAccel[i] * invMag;
            newAccelBias[i] = avgAccel[i] - gravityDir[i];
        }

        // Update gravity vector
        if (!_gravityInitialized) {
            for (int i = 0; i < 3; i++) {
                _gravityVector[i] = gravityDir[i];
            }
            _gravityInitialized = true;
        } else {
            // Blend with existing estimate
            constexpr float gravAlpha = 0.2f;
            constexpr float gravInvAlpha = 1.0f - gravAlpha;
            for (int i = 0; i < 3; i++) {
                _gravityVector[i] = gravInvAlpha * _gravityVector[i] + gravAlpha * gravityDir[i];
            }
            // Renormalize
            float gMag = sqrtf(_gravityVector[0]*_gravityVector[0] +
                             _gravityVector[1]*_gravityVector[1] +
                             _gravityVector[2]*_gravityVector[2]);
            if (gMag > 0.5f) {
                float invGMag = 1.0f / gMag;
                for (int i = 0; i < 3; i++) {
                    _gravityVector[i] *= invGMag;
                }
            }
        }
    } else {
        resetAccumulator();
        return;
    }

    // Update confidence
    _biasConfidence = fminf(1.0f, (float)_stillSampleCount / (float)_samplingFreq);

    // Apply update with smoothing (lower alpha = smaller jumps, slower adaptation)
    float alpha = _biasValid ? 0.05f : 1.0f;
    float invAlpha = 1.0f - alpha;

    for (int i = 0; i < 3; i++) {
        _accelBias[i] = invAlpha * _accelBias[i] + alpha * newAccelBias[i];
        _gyroBias[i] = invAlpha * _gyroBias[i] + alpha * avgGyro[i];
    }

    _refTemp = invAlpha * _refTemp + alpha * avgTemp;
    _biasValid = true;
    
    resetAccumulator();
}

// Continuous bias tracking during motion
void LSM6DSV16X_HybridBias::updateContinuousBias(float ax, float ay, float az,
                                                 float gx, float gy, float gz) {
    // For gyroscope: low-pass filter during slow rotation
    // Note: _recentMotionLevel is in rad/s (5 dps = 0.0873 rad/s)
    if (_recentMotionLevel < 0.0873f) {  // Below 5 dps average
        float alpha = _continuousAlpha;  // ~100s time constant
        float invAlpha = 1.0f - alpha;
        _gyroBias[0] = invAlpha * _gyroBias[0] + alpha * gx;
        _gyroBias[1] = invAlpha * _gyroBias[1] + alpha * gy;
        _gyroBias[2] = invAlpha * _gyroBias[2] + alpha * gz;
    }
    
    // For accelerometer: only update if close to 1g (±0.1g → squared: 0.81 to 1.21)
    float accelMag2 = ax*ax + ay*ay + az*az;
    if (accelMag2 > 0.81f && accelMag2 < 1.21f && _gravityInitialized) {
        // Very slow gravity vector update
        float alpha = _continuousAlpha;
        float invAlpha = 1.0f - alpha;
        float correctedAx = ax - _accelBias[0];
        float correctedAy = ay - _accelBias[1];
        float correctedAz = az - _accelBias[2];

        float mag = sqrtf(correctedAx*correctedAx + correctedAy*correctedAy + correctedAz*correctedAz);
        if (mag > 0.5f) {
            float alphaInvMag = alpha / mag;  // Precompute alpha * invMag
            _gravityVector[0] = invAlpha * _gravityVector[0] + alphaInvMag * correctedAx;
            _gravityVector[1] = invAlpha * _gravityVector[1] + alphaInvMag * correctedAy;
            _gravityVector[2] = invAlpha * _gravityVector[2] + alphaInvMag * correctedAz;
        }
    }
    
    // Decay confidence during motion
    _biasConfidence *= 0.9999f;  // Slow decay at 4kHz
}

// Track motion level for adaptive behavior
void LSM6DSV16X_HybridBias::updateMotionStatistics(float gx, float gy, float gz) {
    float gyroMag = sqrtf(gx*gx + gy*gy + gz*gz);
    _recentMotionLevel = 0.99f * _recentMotionLevel + 0.01f * gyroMag;
}

// Apply bias correction with temperature compensation
void LSM6DSV16X_HybridBias::correctReading(float &ax, float &ay, float &az,
                                           float &gx, float &gy, float &gz, float temp) {
    if (!_biasValid) {
        return;
    }

    // Apply bias
    ax -= _accelBias[0];
    ay -= _accelBias[1];
    az -= _accelBias[2];

    gx -= _gyroBias[0];
    gy -= _gyroBias[1];
    gz -= _gyroBias[2];

    // Temperature compensation - compute correction factors once
    float tempDiff = temp - _refTemp;
    float accelTempCorr = ACCEL_TEMP_COEFF * tempDiff;
    float gyroTempCorr = GYRO_TEMP_COEFF * tempDiff;

    ax -= accelTempCorr;
    ay -= accelTempCorr;
    az -= accelTempCorr;

    gx -= gyroTempCorr;
    gy -= gyroTempCorr;
    gz -= gyroTempCorr;
}

void LSM6DSV16X_HybridBias::resetAccumulator() {
    for (int i = 0; i < 3; i++) {
        _accelSum[i] = 0.0f;
        _gyroSum[i] = 0.0f;
    }
    _tempSum = 0.0f;
    _stillSampleCount = 0;
}

void LSM6DSV16X_HybridBias::getBias(float accelBias[3], float gyroBias[3]) const {
    for (int i = 0; i < 3; i++) {
        accelBias[i] = _accelBias[i];
        gyroBias[i] = _gyroBias[i];
    }
}

// Reconfigure sampling rate without losing bias state
void LSM6DSV16X_HybridBias::reconfigureRate(uint32_t newSamplingFreq) {
    // Update rate-dependent parameters
    _samplingFreq = newSamplingFreq;
    _dt = 1.0f / newSamplingFreq;

    // Recalculate stillness sample requirements
    _requiredStillSamples = static_cast<uint32_t>(_samplingFreq * STILLNESS_DURATION_SEC);

    // Recalculate noise-scaled thresholds
    float noiseScale = sqrtf(_samplingFreq / 1000.0f);
    _gyroThreshold = GYRO_THRESHOLD_BASE * noiseScale;
    _accelThreshold = ACCEL_THRESHOLD_BASE * noiseScale;
    updateCachedThresholds();  // Update squared thresholds

    // Reset accumulators to start fresh stillness detection
    resetAccumulator();

    // Keep all bias state intact:
    // - _accelBias, _gyroBias (learned bias)
    // - _refTemp (reference temperature)
    // - _biasValid, _biasConfidence (validity state)
    // - _gravityVector, _gravityInitialized (gravity estimate)
    // - _continuousAlpha (user configuration)
    // - _recentMotionLevel (motion tracking)
}