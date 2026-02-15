#ifndef MAHONY_FILTER_H
#define MAHONY_FILTER_H

// Based on: Mahony, R., Hamel, T., & Pflimlin, J.-M. (2008).
// "Nonlinear Complementary Filters on the Special Orthogonal Group."
// IEEE Transactions on Automatic Control, 53(5), 1203-1218.
// DOI: 10.1109/TAC.2008.919528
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

#ifndef M_PI
#define M_PI 3.14159265358979323846f
#endif

/**
 * Optimized Mahony AHRS filter using quaternion representation.
 *
 * Interface matches ComplementaryFilter for easy swapping.
 * Uses PI controller to correct gyro drift based on accelerometer reference.
 *
 * Optimizations:
 * - Fast inverse sqrt with union-based type punning
 * - Pre-computed constants (halfDt, twoKiDt)
 * - Branchless integral feedback
 * - Cache-friendly member layout
 */
class MahonyFilter {
public:
    /**
     * Constructor matching ComplementaryFilter interface exactly
     * @param cutoffHz Cutoff frequency in Hz (maps to Kp: higher cutoff = faster correction)
     * @param sampleFreqHz Update rate in Hz
     */
    MahonyFilter(float cutoffHz, float sampleFreqHz)
        : q0_(1.0f), q1_(0.0f), q2_(0.0f), q3_(0.0f),
          integralFBx_(0.0f), integralFBy_(0.0f), integralFBz_(0.0f),
          twoKp_(2.0f * cutoffToKp(cutoffHz)),
          halfDt_(0.5f / sampleFreqHz),
          twoKiDt_(2.0f * 0.01f / sampleFreqHz),
          twoKi_(2.0f * 0.01f),
          cutoffHz_(cutoffHz),
          sampleFreq_(sampleFreqHz) {}

    /**
     * Set cutoff frequency (can be called at runtime)
     * Maps cutoff to Mahony Kp gain
     */
    void setCutoffFrequency(float cutoffHz) {
        cutoffHz_ = cutoffHz;
        twoKp_ = 2.0f * cutoffToKp(cutoffHz);
    }

    float getCutoffFrequency() const { return cutoffHz_; }

    /**
     * Update filter with sensor data (hot path - optimized)
     * @param ax,ay,az Accelerometer data (normalized or m/s^2)
     * @param gx,gy,gz Gyroscope data in rad/s
     */
    inline __attribute__((always_inline)) void update(float ax, float ay, float az,
                                                       float gx, float gy, float gz) {
        float recipNorm;
        float halfvx, halfvy, halfvz;
        float halfex, halfey, halfez;

        // Compute feedback only if accelerometer measurement valid
        // Use squared magnitude check to avoid sqrt when possible
        float accelMagSq = ax * ax + ay * ay + az * az;
        if (accelMagSq > 0.01f) {  // Threshold check avoids near-zero division
            // Normalize accelerometer measurement
            recipNorm = invSqrt(accelMagSq);
            ax *= recipNorm;
            ay *= recipNorm;
            az *= recipNorm;

            // Estimated direction of gravity from quaternion
            // Optimized: reuse q0_*q0_ calculation
            float q0q0 = q0_ * q0_;
            halfvx = q1_ * q3_ - q0_ * q2_;
            halfvy = q0_ * q1_ + q2_ * q3_;
            halfvz = q0q0 - 0.5f + q3_ * q3_;

            // Error is cross product between estimated and measured gravity
            halfex = ay * halfvz - az * halfvy;
            halfey = az * halfvx - ax * halfvz;
            halfez = ax * halfvy - ay * halfvx;

            // Apply integral feedback (branchless - twoKiDt_ is 0 if disabled)
            integralFBx_ += twoKiDt_ * halfex;
            integralFBy_ += twoKiDt_ * halfey;
            integralFBz_ += twoKiDt_ * halfez;

            // Apply PI feedback to gyro
            gx += twoKp_ * halfex + integralFBx_;
            gy += twoKp_ * halfey + integralFBy_;
            gz += twoKp_ * halfez + integralFBz_;
        }

        // Integrate rate of change of quaternion
        // Pre-multiply by halfDt (pre-computed)
        gx *= halfDt_;
        gy *= halfDt_;
        gz *= halfDt_;

        // Quaternion integration (store copies to avoid read-after-write hazards)
        float qa = q0_, qb = q1_, qc = q2_, qd = q3_;
        q0_ = qa + (-qb * gx - qc * gy - qd * gz);
        q1_ = qb + (qa * gx + qc * gz - qd * gy);
        q2_ = qc + (qa * gy - qb * gz + qd * gx);
        q3_ = qd + (qa * gz + qb * gy - qc * gx);

        // Normalize quaternion
        recipNorm = invSqrt(q0_ * q0_ + q1_ * q1_ + q2_ * q2_ + q3_ * q3_);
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
        integralFBx_ = 0.0f;
        integralFBy_ = 0.0f;
        integralFBz_ = 0.0f;
    }

    /**
     * Reconfigure sampling rate without losing orientation state
     */
    void reconfigureRate(uint32_t newFrequencyHz) {
        sampleFreq_ = static_cast<float>(newFrequencyHz);
        float invFreq = 1.0f / sampleFreq_;
        halfDt_ = 0.5f * invFreq;
        twoKiDt_ = twoKi_ * invFreq;
    }

    /**
     * Set PI gains directly (for advanced tuning)
     */
    void setGains(float Kp, float Ki) {
        twoKp_ = 2.0f * Kp;
        twoKi_ = 2.0f * Ki;
        twoKiDt_ = twoKi_ * halfDt_ * 2.0f;  // Recompute derived constant
    }

private:
    // === HOT DATA (accessed every update() call) - 44 bytes, fits in cache line ===
    float q0_, q1_, q2_, q3_;                       // Quaternion state (16 bytes)
    float integralFBx_, integralFBy_, integralFBz_; // Integral feedback (12 bytes)
    float twoKp_;                                   // 2*Kp for proportional (4 bytes)
    float halfDt_;                                  // 0.5/sampleFreq pre-computed (4 bytes)
    float twoKiDt_;                                 // 2*Ki/sampleFreq pre-computed (4 bytes)

    // === COLD DATA (rarely accessed) ===
    float twoKi_;                                   // 2*Ki stored for reconfiguration
    float cutoffHz_;                                // Stored for getCutoffFrequency()
    float sampleFreq_;                              // Stored for reconfiguration

    /**
     * Convert cutoff frequency to Mahony Kp
     * Higher cutoff = faster accel correction = higher Kp
     * Mapping: Kp = cutoffHz * 0.5 (so 2Hz cutoff → Kp=1.0)
     */
    static float cutoffToKp(float cutoffHz) {
        float Kp = cutoffHz * 0.5f;
        if (Kp < 0.1f) Kp = 0.1f;
        if (Kp > 2.0f) Kp = 2.0f;
        return Kp;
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

#endif // MAHONY_FILTER_H
