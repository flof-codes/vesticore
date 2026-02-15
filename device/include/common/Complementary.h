#ifndef COMPLEMENTARY_H
#define COMPLEMENTARY_H

// Complementary filter for IMU sensor fusion.
// Standard technique combining gyroscope integration (high-pass) with
// accelerometer angle estimation (low-pass). Uses exponential weighting
// with error-norm-based adaptive gain adjustment.
//
// This is a custom implementation optimized for dual-IMU embedded use.

#include <cmath>

#ifndef RAD_TO_DEG
#define RAD_TO_DEG 57.295779513082320876798154814105f
#endif

#ifndef DEG_TO_RAD
#define DEG_TO_RAD 0.01745329251994329576923690768489f
#endif

#ifndef M_PI
#define M_PI 3.14159265358979323846f
#endif

#ifndef M_PI_2  // 2*M_PI
    #define M_PI_2 6.28318530717958647692f
#endif

class ComplementaryFilter
{
public:
    // Constructor: cutoffHz is the low-pass cutoff frequency for accel correction
    // Lower cutoff = slower correction = more gyro trust
    // Typical values: 0.5-2.0 Hz
    ComplementaryFilter(float cutoffHz, float sampleFreqHz)
        : sampleFreq_(sampleFreqHz), dt_(1.0f / sampleFreqHz),
          roll_(0.0f), pitch_(0.0f), yaw_(0.0f)
    {
        setCutoffFrequency(cutoffHz);
    }

    // Set cutoff frequency (can be called at runtime)
    void setCutoffFrequency(float cutoffHz) {
        cutoffHz_ = cutoffHz;
        // k = e^(-2π × fc / fs)
        k_ = expf(-2.0f * M_PI * cutoffHz / sampleFreq_);
        invK_ = 1.0f - k_;
    }

    float getCutoffFrequency() const { return cutoffHz_; }

    // Update filter using accelerometer (ax, ay, az) and gyroscope (gx, gy, gz) data.
    // Assumes gyro values in rad/s. Accelerometer angles are computed from gravity.
    void update(float ax, float ay, float az, float gx, float gy, float gz)
    {
        // Calculate accelerometer-based angles:
        float rollAcc = atan2f(ay, az);
        float tmp = ay * ay + az * az;
        float pitchAcc = atan2f(-ax, sqrtf(tmp));

        // Adaptive gain: reduce accelerometer trust when magnitude deviates from 1g
        float magAcc = sqrtf(ax * ax + tmp);
        float errorNom = fminf(fabs(magAcc - 1.0f) * 2.5f, 0.9f);
        float k = k_ + invK_ * errorNom;
        float invK = 1.0f - k;


        // Integrate gyro rates
        roll_ += gx * dt_;
        pitch_ += gy * dt_;
        yaw_ += gz * dt_;

        // Normalize yaw to [-π, π] to prevent overflow
        if (yaw_ > M_PI) yaw_ -= M_PI_2;
        if (yaw_ < -M_PI) yaw_ +=  M_PI_2;

        // Apply complementary filter to roll and pitch
        roll_ = k * roll_ + invK * rollAcc;
        pitch_ = k * pitch_ + invK * pitchAcc;
    }

    float getRoll() const { return roll_ * RAD_TO_DEG; }
    float getPitch() const { return pitch_ * RAD_TO_DEG; }
    float getYaw() const { return yaw_ * RAD_TO_DEG; }

    void resetYaw() { yaw_ = 0.0f; }

    void reset() {
        roll_ = 0.0f;
        pitch_ = 0.0f;
        yaw_ = 0.0f;
    }

    void reconfigureRate(uint32_t newFrequencyHz) {
        sampleFreq_ = static_cast<float>(newFrequencyHz);
        dt_ = 1.0f / sampleFreq_;
        // Recalculate k for new sample rate (keeps same cutoff frequency)
        setCutoffFrequency(cutoffHz_);
    }

private:
    float k_;                  // Calculated filter coefficient
    float invK_;               // 1 - k
    float cutoffHz_;           // Cutoff frequency (Hz)
    float sampleFreq_;         // Sample frequency (Hz)
    float dt_;                 // Time interval (seconds)
    float roll_, pitch_, yaw_; // Estimated angles (radians)
};

#endif // COMPLEMENTARY_H
