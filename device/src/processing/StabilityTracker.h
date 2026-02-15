#ifndef STABILITY_TRACKER_H
#define STABILITY_TRACKER_H

#if defined(UNIT_TEST_BUILD) && !defined(ARDUINO)
#include <stdint.h>
#else
#include "../compat/ArduinoCompat.h"
#endif

#include "../system/IRateConfigurable.h"
#include "../types/IConfigState.h"
#include "../config/ExerciseSegment.h"  // For StabilityParams

/**
 * StabilityTracker - Real-time orientation stability tracking using EMA variance
 *
 * This class implements stability detection for balance exercises by tracking
 * the variance of orientation deviations from the home position using
 * exponential moving average (EMA) filtering.
 *
 * Pattern mirrors JumpLandingDetector:
 * - IConfigState interface for per-segment configuration
 * - IRateConfigurable interface for rate-dependent EMA alpha
 * - applyConfig(nullptr) disables tracking
 * - checkStabilityAchieved() returns true when thresholds are met
 *
 * Stability is achieved when the standard deviation of orientation
 * (sqrt of variance) is below the configured thresholds for each enabled axis.
 */
class StabilityTracker : public IRateConfigurable, public IConfigState<StabilityParams> {
public:
    /**
     * Constructor - initializes tracker in disabled state
     * @param updateRateHz Update rate in Hz for EMA calculations (default 100)
     */
    StabilityTracker(uint16_t updateRateHz = 100);

    /**
     * Apply stability detection configuration
     * Pass nullptr to disable detection
     * @param config Pointer to stability parameters, or nullptr to disable
     */
    void applyConfig(const StabilityParams* config) override;

    /**
     * Check if stability detection is currently enabled
     * @return true if detection is enabled with valid parameters
     */
    bool isEnabled() const override;

    /**
     * Update variance tracking with new orientation deviations from home
     * Should be called at the configured output rate
     *
     * @param pitchDeviation Pitch deviation from home position in degrees
     * @param rollDeviation Roll deviation from home position in degrees
     * @param yawDeviation Yaw deviation from home position in degrees
     */
    void update(float pitchDeviation, float rollDeviation, float yawDeviation);

    /**
     * Check if stability threshold is met
     * Returns true when standard deviation is below thresholds for all enabled axes
     * An axis is enabled if its threshold is > 0.0
     *
     * @return true if stability achieved, false otherwise (or if detection disabled)
     */
    bool checkStabilityAchieved() const;

    /**
     * Get current standard deviation values for diagnostics
     * @param pitchSD [out] Current pitch standard deviation in degrees
     * @param rollSD [out] Current roll standard deviation in degrees
     * @param yawSD [out] Current yaw standard deviation in degrees
     */
    void getStandardDeviations(float& pitchSD, float& rollSD, float& yawSD) const;

    /**
     * Get current variance values (for advanced diagnostics)
     * @param pitchVar [out] Current pitch variance
     * @param rollVar [out] Current roll variance
     * @param yawVar [out] Current yaw variance
     */
    void getVariances(float& pitchVar, float& rollVar, float& yawVar) const;

    /**
     * Reconfigure the update rate at runtime (IRateConfigurable interface)
     * Recalculates EMA alpha coefficient based on new update rate
     * Should be called before exercise start to match configured rate
     *
     * @param imuRateHz IMU sampling rate (unused by StabilityTracker)
     * @param outputRateHz Output rate in Hz (used for EMA calculations)
     */
    void reconfigureRates(uint32_t imuRateHz, uint32_t outputRateHz) override;

    /**
     * Print debug information about current tracker state
     */
    void printDebugState() const;

private:
    // Detection state
    bool enabled_;

    // Variance tracking (EMA-filtered squared deviations)
    float pitchVariance_;
    float rollVariance_;
    float yawVariance_;

    // EMA parameters
    float emaAlpha_;
    uint16_t updateRateHz_;
    uint32_t emaTcMs_;

    // Thresholds from config (0.0 = axis ignored)
    float pitchThresholdDeg_;
    float rollThresholdDeg_;

    // Sample count for convergence tracking
    uint32_t sampleCount_;

    // Minimum samples before stability can trigger (half of EMA time constant)
    uint32_t minSamplesForConvergence_;

    /**
     * Recalculate EMA alpha from current emaTcMs_ and updateRateHz_
     */
    void recalculateAlpha();

    /**
     * Recalculate minimum samples for convergence (half of ema_tc_ms)
     */
    void recalculateMinSamples();

    /**
     * Reset variance tracking to initial state
     */
    void resetVariance();
};

#endif // STABILITY_TRACKER_H
