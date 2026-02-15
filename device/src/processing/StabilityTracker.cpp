#include "StabilityTracker.h"

#ifdef UNIT_TEST_BUILD
#include <cmath>
#else
#include <math.h>
#endif

#include "../system/Logger.h"
extern Logger logger;

StabilityTracker::StabilityTracker(uint16_t updateRateHz)
    : enabled_(false)
    , pitchVariance_(0.0f)
    , rollVariance_(0.0f)
    , yawVariance_(0.0f)
    , emaAlpha_(0.0f)
    , updateRateHz_(updateRateHz)
    , emaTcMs_(5000)  // Default 5 second time constant
    , pitchThresholdDeg_(0.0f)
    , rollThresholdDeg_(0.0f)
    , sampleCount_(0)
    , minSamplesForConvergence_(0)
{
    recalculateAlpha();
    recalculateMinSamples();
}

void StabilityTracker::applyConfig(const StabilityParams* config) {
    // Handle nullptr - disable detection
    if (config == nullptr) {
        enabled_ = false;
        pitchThresholdDeg_ = 0.0f;
        rollThresholdDeg_ = 0.0f;
        emaTcMs_ = 5000;
        resetVariance();
        return;
    }

    // Copy config values
    emaTcMs_ = config->ema_tc_ms;
    pitchThresholdDeg_ = config->pitch_threshold_deg;
    rollThresholdDeg_ = config->roll_threshold_deg;
    enabled_ = true;

    // Recalculate alpha and minimum samples with new time constant
    recalculateAlpha();
    recalculateMinSamples();

    // Reset variance tracking when enabling
    resetVariance();

    logger.printf("StabilityTracker enabled: ema_tc=%ums, min_samples=%u, pitch_thresh=%.2f, roll_thresh=%.2f\n",
                 emaTcMs_, minSamplesForConvergence_, pitchThresholdDeg_, rollThresholdDeg_);
}

bool StabilityTracker::isEnabled() const {
    return enabled_;
}

void StabilityTracker::update(float pitchDeviation, float rollDeviation, float yawDeviation) {
    // Skip processing if detection is disabled
    if (!enabled_) {
        return;
    }

    sampleCount_++;

    // Update variance using EMA formula:
    // Variance_new = α * deviation² + (1-α) * Variance_old
    pitchVariance_ = emaAlpha_ * (pitchDeviation * pitchDeviation) + (1.0f - emaAlpha_) * pitchVariance_;
    rollVariance_ = emaAlpha_ * (rollDeviation * rollDeviation) + (1.0f - emaAlpha_) * rollVariance_;
    yawVariance_ = emaAlpha_ * (yawDeviation * yawDeviation) + (1.0f - emaAlpha_) * yawVariance_;
}

bool StabilityTracker::checkStabilityAchieved() const {
    // Return false if detection is disabled
    if (!enabled_) {
        return false;
    }

    // Need at least half of ema_tc_ms to elapse for EMA to converge
    // This prevents triggering on a single good sample at the start
    if (sampleCount_ < minSamplesForConvergence_) {
        return false;
    }

    // Calculate standard deviations
    float pitchSD = (pitchVariance_ >= 0) ? sqrt(pitchVariance_) : 0.0f;
    float rollSD = (rollVariance_ >= 0) ? sqrt(rollVariance_) : 0.0f;

    // Check each axis - 0.0 threshold means axis is ignored
    bool pitchMet = (pitchThresholdDeg_ <= 0.0f) || (pitchSD <= pitchThresholdDeg_);
    bool rollMet = (rollThresholdDeg_ <= 0.0f) || (rollSD <= rollThresholdDeg_);

    // Both enabled axes must meet their criteria
    return pitchMet && rollMet;
}

void StabilityTracker::getStandardDeviations(float& pitchSD, float& rollSD, float& yawSD) const {
    pitchSD = (pitchVariance_ >= 0) ? sqrt(pitchVariance_) : 0.0f;
    rollSD = (rollVariance_ >= 0) ? sqrt(rollVariance_) : 0.0f;
    yawSD = (yawVariance_ >= 0) ? sqrt(yawVariance_) : 0.0f;
}

void StabilityTracker::getVariances(float& pitchVar, float& rollVar, float& yawVar) const {
    pitchVar = pitchVariance_;
    rollVar = rollVariance_;
    yawVar = yawVariance_;
}

void StabilityTracker::reconfigureRates(uint32_t imuRateHz, uint32_t outputRateHz) {
    // imuRateHz is unused - StabilityTracker only cares about output rate
    (void)imuRateHz;

    updateRateHz_ = (uint16_t)outputRateHz;
    recalculateAlpha();
    recalculateMinSamples();

    logger.printf("StabilityTracker rate reconfigured: %u Hz (alpha: %.6f, min_samples: %u)\n",
                 outputRateHz, emaAlpha_, minSamplesForConvergence_);
}

void StabilityTracker::printDebugState() const {
    float pitchSD, rollSD, yawSD;
    getStandardDeviations(pitchSD, rollSD, yawSD);

    logger.printf("Stability: enabled=%d, pitch_sd=%.3f (thresh=%.3f), roll_sd=%.3f (thresh=%.3f), samples=%d\n",
                 enabled_, pitchSD, pitchThresholdDeg_, rollSD, rollThresholdDeg_, sampleCount_);
}

void StabilityTracker::recalculateAlpha() {
    // Calculate EMA alpha based on time constant and update rate
    // alpha = 1 - exp(-dt / tc), where dt = 1/updateRateHz
    if (updateRateHz_ == 0 || emaTcMs_ == 0) {
        emaAlpha_ = 0.0f;
        return;
    }

    float dt_ms = 1000.0f / updateRateHz_;
    emaAlpha_ = 1.0f - exp(-dt_ms / (float)emaTcMs_);
}

void StabilityTracker::recalculateMinSamples() {
    // Require at least half of ema_tc_ms to elapse before stability can trigger
    // This ensures the EMA has converged to a meaningful estimate
    // minSamples = (ema_tc_ms / 2) * (updateRateHz / 1000)
    if (updateRateHz_ == 0) {
        minSamplesForConvergence_ = 10;  // Fallback minimum
        return;
    }

    uint32_t halfTcMs = emaTcMs_ / 2;
    minSamplesForConvergence_ = (halfTcMs * updateRateHz_) / 1000;

    // Ensure at least 10 samples minimum
    if (minSamplesForConvergence_ < 10) {
        minSamplesForConvergence_ = 10;
    }
}

void StabilityTracker::resetVariance() {
    pitchVariance_ = 0.0f;
    rollVariance_ = 0.0f;
    yawVariance_ = 0.0f;
    sampleCount_ = 0;
}
