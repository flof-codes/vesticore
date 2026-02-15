#ifndef MADGWICK_FILTER_H
#define MADGWICK_FILTER_H

// Based on: Madgwick, S. O. H., Harrison, A. J. L., & Vaidyanathan, R. (2011).
// "Estimation of IMU and MARG orientation using a gradient descent algorithm."
// IEEE International Conference on Rehabilitation Robotics (ICORR), pp. 1-7.
// DOI: 10.1109/ICORR.2011.5975346
//
// This is a custom implementation optimized for dual-IMU embedded use.

#include <cmath>
#include <cstdint>

#ifndef RAD_TO_DEG
#define RAD_TO_DEG 57.295779513082320876798154814105f
#endif

#ifndef DEG_TO_RAD
#define DEG_TO_RAD 0.01745329251994329576923690768489f
#endif

/**
 * Optimized Madgwick AHRS filter using quaternion representation.
 *
 * Interface matches MahonyFilter for easy swapping in OrientationEstimator.
 * Uses gradient descent to correct gyro drift based on accelerometer reference.
 *
 * Optimizations:
 * - Fast inverse sqrt with union-based type punning
 * - Pre-computed constants
 * - Cache-friendly member layout
 */
class MadgwickFilter {
public:
    /**
     * Constructor matching ComplementaryFilter interface exactly
     * @param cutoffHz Cutoff frequency in Hz (maps to beta: higher cutoff = faster convergence)
     * @param sampleFreqHz Update rate in Hz
     */
    MadgwickFilter(float cutoffHz, float sampleFreqHz)
        : q0_(1.0f), q1_(0.0f), q2_(0.0f), q3_(0.0f),
          beta_(cutoffToBeta(cutoffHz)),
          invSampleFreq_(1.0f / sampleFreqHz),
          cutoffHz_(cutoffHz),
          sampleFreq_(sampleFreqHz) {}

    /**
     * Set cutoff frequency (can be called at runtime)
     * Maps cutoff to Madgwick beta gain
     */
    void setCutoffFrequency(float cutoffHz) {
        cutoffHz_ = cutoffHz;
        beta_ = cutoffToBeta(cutoffHz);
    }

    float getCutoffFrequency() const { return cutoffHz_; }

    /**
     * Update filter with sensor data (hot path - heavily optimized)
     * @param ax,ay,az Accelerometer data (normalized or m/s^2)
     * @param gx,gy,gz Gyroscope data in rad/s
     */
    inline __attribute__((always_inline)) void update(float ax, float ay, float az,
                                                       float gx, float gy, float gz) {
        // Rate of change of quaternion from gyroscope (always computed)
        float qDot1 = 0.5f * (-q1_ * gx - q2_ * gy - q3_ * gz);
        float qDot2 = 0.5f * (q0_ * gx + q2_ * gz - q3_ * gy);
        float qDot3 = 0.5f * (q0_ * gy - q1_ * gz + q3_ * gx);
        float qDot4 = 0.5f * (q0_ * gz + q1_ * gy - q2_ * gx);

        // Compute feedback only if accelerometer measurement valid
        float accelMagSq = ax * ax + ay * ay + az * az;
        if (accelMagSq > 0.01f) {
            // Normalize accelerometer using fast invSqrt (avoid sqrtf)
            float recipNorm = invSqrt(accelMagSq);
            ax *= recipNorm;
            ay *= recipNorm;
            az *= recipNorm;

            // Adaptive beta: branchless trust calculation
            // Trust = 1.0 when |mag-1| < 0.1 and gyro < 0.5 rad/s
            float magError = accelMagSq * recipNorm * recipNorm - 1.0f; // Avoid fabsf: (mag-1)
            magError = magError * magError;  // Square it to avoid fabsf, threshold becomes 0.01
            float gyroMagSq = gx*gx + gy*gy + gz*gz;

            // Branchless: trust = clamp(1 - magError*100, 0, 1) * clamp(1 - gyroMagSq*4, 0.1, 1)
            float accelTrust = 1.0f - magError * 100.0f;  // 0.01 error → 0 trust
            accelTrust = fmaxf(0.0f, fminf(1.0f, accelTrust));
            float gyroTrust = 1.0f - gyroMagSq * 4.0f;    // 0.25 rad²/s² (0.5 rad/s) → 0 trust
            gyroTrust = fmaxf(0.1f, fminf(1.0f, gyroTrust));

            float effectiveBeta = beta_ * accelTrust * gyroTrust;

            // Pre-compute squared quaternion components
            float q0q0 = q0_ * q0_;
            float q1q1 = q1_ * q1_;
            float q2q2 = q2_ * q2_;
            float q3q3 = q3_ * q3_;
            float q1q1_q2q2 = q1q1 + q2q2;

            // Pre-compute 2x and 4x quaternion values
            float _2q0 = q0_ + q0_;
            float _2q1 = q1_ + q1_;  // Addition faster than multiply on some architectures
            float _2q2 = q2_ + q2_;
            float _2q3 = q3_ + q3_;
            float _4q0 = _2q0 + _2q0;
            float _4q1 = _2q1 + _2q1;
            float _4q2 = _2q2 + _2q2;
            float _8q1 = _4q1 + _4q1;
            float _8q2 = _4q2 + _4q2;

            // Gradient descent corrective step (optimized: reuse q1q1_q2q2)
            float s0 = _4q0 * q1q1_q2q2 + _2q2 * ax - _2q1 * ay;
            float s1 = _4q1 * q3q3 - _2q3 * ax + 4.0f * q0q0 * q1_ - _2q0 * ay - _4q1 + _8q1 * q1q1_q2q2 + _4q1 * az;
            float s2 = 4.0f * q0q0 * q2_ + _2q0 * ax + _4q2 * q3q3 - _2q3 * ay - _4q2 + _8q2 * q1q1_q2q2 + _4q2 * az;
            float s3 = 4.0f * (q1q1 + q2q2) * q3_ - _2q1 * ax - _2q2 * ay;

            // Normalize step magnitude
            recipNorm = invSqrt(s0 * s0 + s1 * s1 + s2 * s2 + s3 * s3);

            // Apply feedback step (fused multiply-subtract)
            qDot1 -= effectiveBeta * s0 * recipNorm;
            qDot2 -= effectiveBeta * s1 * recipNorm;
            qDot3 -= effectiveBeta * s2 * recipNorm;
            qDot4 -= effectiveBeta * s3 * recipNorm;
        }

        // Integrate rate of change of quaternion
        q0_ += qDot1 * invSampleFreq_;
        q1_ += qDot2 * invSampleFreq_;
        q2_ += qDot3 * invSampleFreq_;
        q3_ += qDot4 * invSampleFreq_;

        // Normalize quaternion
        float recipNorm = invSqrt(q0_ * q0_ + q1_ * q1_ + q2_ * q2_ + q3_ * q3_);
        q0_ *= recipNorm;
        q1_ *= recipNorm;
        q2_ *= recipNorm;
        q3_ *= recipNorm;
    }

    float getRoll() const {
        return atan2f(2.0f * (q0_ * q1_ + q2_ * q3_),
                      1.0f - 2.0f * (q1_ * q1_ + q2_ * q2_)) * RAD_TO_DEG;
    }

    float getPitch() const {
        return asinf(2.0f * (q0_ * q2_ - q3_ * q1_)) * RAD_TO_DEG;
    }

    float getYaw() const {
        return atan2f(2.0f * (q0_ * q3_ + q1_ * q2_),
                      1.0f - 2.0f * (q2_ * q2_ + q3_ * q3_)) * RAD_TO_DEG;
    }

    /**
     * Reset yaw to zero while preserving roll/pitch
     */
    void resetYaw() {
        float roll = atan2f(2.0f * (q0_ * q1_ + q2_ * q3_),
                           1.0f - 2.0f * (q1_ * q1_ + q2_ * q2_));
        float pitch = asinf(2.0f * (q0_ * q2_ - q3_ * q1_));

        // Rebuild quaternion with zero yaw (cy=1, sy=0 simplified)
        float cp = cosf(pitch * 0.5f);
        float sp = sinf(pitch * 0.5f);
        float cr = cosf(roll * 0.5f);
        float sr = sinf(roll * 0.5f);

        q0_ = cr * cp;
        q1_ = sr * cp;
        q2_ = cr * sp;
        q3_ = -sr * sp;
    }

    /**
     * Reset all orientation to identity
     */
    void reset() {
        q0_ = 1.0f;
        q1_ = 0.0f;
        q2_ = 0.0f;
        q3_ = 0.0f;
    }

    /**
     * Reconfigure sampling rate without losing orientation state
     */
    void reconfigureRate(uint32_t newFrequencyHz) {
        sampleFreq_ = static_cast<float>(newFrequencyHz);
        invSampleFreq_ = 1.0f / sampleFreq_;
    }

    /**
     * Set beta gain directly
     */
    void setBeta(float beta) {
        beta_ = beta;
    }

    /**
     * Set gains (for interface compatibility with MahonyFilter)
     * Maps first parameter to beta, ignores second
     */
    void setGains(float beta, float unused) {
        beta_ = beta;
        (void)unused;
    }

private:
    // === HOT DATA (accessed every update() call) - 24 bytes ===
    float q0_, q1_, q2_, q3_;  // Quaternion state (16 bytes)
    float beta_;               // Algorithm gain (4 bytes)
    float invSampleFreq_;      // Pre-computed 1/sampleFreq (4 bytes)

    // === COLD DATA (rarely accessed) ===
    float cutoffHz_;           // Stored for getCutoffFrequency()
    float sampleFreq_;         // Stored for reconfiguration

    /**
     * Convert cutoff frequency to Madgwick beta
     * Higher cutoff = faster convergence = higher beta
     * Mapping: beta = cutoffHz * 0.05 (so 2Hz cutoff → beta=0.1)
     */
    static float cutoffToBeta(float cutoffHz) {
        float beta = cutoffHz * 0.05f;
        if (beta < 0.01f) beta = 0.01f;
        if (beta > 0.5f) beta = 0.5f;
        return beta;
    }

    /**
     * Fast inverse square root using union-based type punning
     * Avoids strict-aliasing violations while maintaining performance
     */
    static inline __attribute__((always_inline)) float invSqrt(float x) {
        union {
            float f;
            int32_t i;
        } conv;
        conv.f = x;
        conv.i = 0x5f3759df - (conv.i >> 1);
        // One Newton-Raphson iteration for accuracy
        conv.f *= 1.5f - (0.5f * x * conv.f * conv.f);
        return conv.f;
    }
};

#endif // MADGWICK_FILTER_H
