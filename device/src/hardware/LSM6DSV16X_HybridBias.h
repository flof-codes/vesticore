#ifndef LSM6DSV16X_HYBRID_BIAS_H
#define LSM6DSV16X_HYBRID_BIAS_H

#include "../compat/ArduinoCompat.h"

class LSM6DSV16X_HybridBias {
public:
    // Constructor for high-speed operation
    LSM6DSV16X_HybridBias(uint32_t samplingFreq = 4000);
    
    // Main interface
    void addSample(float ax, float ay, float az, float gx, float gy, float gz, float temp);
    void correctReading(float &ax, float &ay, float &az, float &gx, float &gy, float &gz, float temp);
    
    // Status
    bool isBiasValid() const { return _biasValid; }
    float getConfidence() const { return _biasConfidence; }
    void getBias(float accelBias[3], float gyroBias[3]) const;
    
    // Configuration
    void setEnvironmentNoise(float level) {
        _vibrationScale = 1.0f + level;
        updateCachedThresholds();
    }
    void setContinuousAlpha(float alpha) { _continuousAlpha = alpha; }

    // Reconfigure sampling rate without losing bias estimates
    void reconfigureRate(uint32_t newSamplingFreq);

private:
    // LSM6DSV16X specifications from datasheet
    // Note: Gyro values are now in rad/s, so all gyro constants must be in rad/s
    static constexpr float ACCEL_NOISE_DENSITY = 60e-6f;      // 60 μg/√Hz (high-performance mode)
    static constexpr float GYRO_NOISE_DENSITY = 0.0000489f;   // 2.8 mdps/√Hz = 0.0028 dps/√Hz * DEG_TO_RAD

    // Temperature coefficients from datasheet
    static constexpr float ACCEL_TEMP_COEFF = 0.00007f;       // 0.07 mg/°C = 0.00007 g/°C
    static constexpr float GYRO_TEMP_COEFF = 0.000105f;       // 0.006 dps/°C * DEG_TO_RAD = 0.000105 rad/s/°C

    // Stillness parameters - adjusted for 4kHz
    // Note: Gyro threshold in rad/s (0.5 dps = 0.00873 rad/s)
    static constexpr float STILLNESS_DURATION_SEC = 0.5f;     // Shorter for high rate
    static constexpr float GYRO_THRESHOLD_BASE = 0.00873f;    // 0.5 dps in rad/s
    static constexpr float ACCEL_THRESHOLD_BASE = 0.02f;      // Tighter threshold (g)
    
    // Core parameters
    uint32_t _samplingFreq;
    float _dt;
    uint32_t _requiredStillSamples;
    
    // Thresholds
    float _gyroThreshold;
    float _accelThreshold;
    float _vibrationScale;
    float _gyroThresh2;    // Precomputed: (_gyroThreshold * _vibrationScale)^2
    float _accelThresh2;   // Precomputed: (_accelThreshold * _vibrationScale)^2
    
    // Stillness detection state
    float _accelSum[3];
    float _gyroSum[3];
    float _tempSum;
    uint32_t _stillSampleCount;
    uint32_t _motionSampleCount;
    
    // Bias estimates
    float _accelBias[3];
    float _gyroBias[3];
    float _refTemp;
    bool _biasValid;
    float _biasConfidence;
    
    // Continuous estimation parameters
    float _continuousAlpha;
    float _gravityVector[3];
    bool _gravityInitialized;
    
    // Motion statistics for hybrid decision
    float _recentMotionLevel;
    uint32_t _lastStillnessUpdate;
    
    // Methods
    void resetAccumulator();
    void updateCachedThresholds();  // Update _gyroThresh2 and _accelThresh2
    bool detectStillness(float ax, float ay, float az, float gx, float gy, float gz);
    void updateStillnessBias();
    void updateContinuousBias(float ax, float ay, float az, float gx, float gy, float gz);
    void updateMotionStatistics(float gx, float gy, float gz);
};

#endif