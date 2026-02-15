#ifndef ESTIMATE_BIAS_H
#define ESTIMATE_BIAS_H

#include "../compat/ArduinoCompat.h"

class EstimateBias {
public:
    // Constructor
    EstimateBias(
        uint32_t samplingFreq,
        const float accelTempCoeff,
        const float gyroTempCoeff
    );
    
    // Add a new sample and update bias estimate
    void addSample(float ax, float ay, float az, float gx, float gy, float gz, float temp);
    
    // Apply bias and temperature correction to sensor readings
    void correctReading(float &ax, float &ay, float &az, float &gx, float &gy, float &gz, float temp);
    
    // Get the current bias values
    void getBias(float accelBias[3], float gyroBias[3]);

private:
    // Configuration
    uint32_t _samplingFreq;        // Sampling frequency in Hz
    uint32_t _requiredStillSamples; // Number of samples needed for 0.6 seconds
    
    // Running average accumulators
    float _accelSum[3];            // Sum of accel x, y, z values
    float _gyroSum[3];             // Sum of gyro x, y, z values
    float _tempSum;                // Sum of temperature values
    uint32_t _stillSampleCount;    // Number of consecutive still samples
    
    // Bias values
    float _accelBias[3];           // x, y, z bias for accelerometer
    float _gyroBias[3];            // x, y, z bias for gyroscope
    float _refTemp;                // Reference temperature for bias
    
    // Temperature coefficients (provided by user)
    float _accelTempCoeff;      // Temperature coefficients for accel (per °C)
    float _gyroTempCoeff;       // Temperature coefficients for gyro (per °C)
    
    // State tracking
    bool _biasValid;               // Do we have valid bias values
    
    // Stillness thresholds
    // Note: Gyro is now in rad/s, so threshold must be in rad/s (1.0 dps = 0.01745 rad/s)
    static constexpr float STILLNESS_THRESHOLD_SEC = 0.6f;    // seconds
    static constexpr float GYRO_THRESHOLD = 0.01745f;         // 1.0 dps in rad/s
    static constexpr float ACCEL_MAG_THRESHOLD = 0.05f;       // g difference from 1g

    static constexpr float GYRO_THRESHOLD_2 = GYRO_THRESHOLD * GYRO_THRESHOLD; // rad^2/s^2
    static constexpr float ACCEL_MAG_THRESHOLD_2 = ACCEL_MAG_THRESHOLD * ACCEL_MAG_THRESHOLD; // g^2

    // Smoothing factors for bias updates
    static constexpr float ALPHA = 0.3f;
    static constexpr float INV_ALPHA = 1.0f - ALPHA;  // 0.7f
    // Private methods
    void resetRunningAverage();
    bool checkStillness(float ax, float ay, float az, float gx, float gy, float gz);
    void calculateBias();
};

#endif // ESTIMATE_BIAS_H