#include "JumpLandingDetector.h"

#ifdef UNIT_TEST_BUILD
#include <cmath>
#else
#include <math.h>
#endif

#include "../system/Logger.h"
extern Logger logger;

JumpLandingDetector::JumpLandingDetector(uint16_t updateRateHz)
    : currentPhase_(JumpPhase::WAITING)
    , phaseStartTime_(0)
    , landingDetected_(false)
    , accelerationMagnitude_(0.0f)
    , emaAccel_(1.0f)  // Initialize to 1g (gravity baseline)
    , detectionEnabled_(false)
    , pushOffThreshold_(0.0f)
    , airborneThreshold_(0.0f)
    , landingThreshold_(0.0f)
    , minPushOffDurationMs_(0)
    , minFlightTimeMs_(0)
{
    // Calculate EMA alpha for ~20ms time constant
    // Alpha = 1 - exp(-dt/tau) where dt = 1/updateRate and tau = 0.02s
    float dt = 1.0f / updateRateHz;
    float tau = 0.02f; // 20ms time constant
    emaAlpha_ = 1.0f - exp(-dt / tau);
}

void JumpLandingDetector::applyConfig(const JumpLandingParams* config) {
    // Handle nullptr - disable detection
    if (config == nullptr) {
        detectionEnabled_ = false;
        pushOffThreshold_ = 0.0f;
        airborneThreshold_ = 0.0f;
        landingThreshold_ = 0.0f;
        minPushOffDurationMs_ = 0;
        minFlightTimeMs_ = 0;

        // Reset to clean state
        currentPhase_ = JumpPhase::WAITING;
        phaseStartTime_ = millis();
        landingDetected_ = false;
        accelerationMagnitude_ = 0.0f;
        emaAccel_ = 1.0f;  // Reset to gravity baseline
        return;
    }

    // Copy config values
    pushOffThreshold_ = config->pushOffThreshold;
    airborneThreshold_ = config->airborneThreshold;
    landingThreshold_ = config->landingThreshold;
    minPushOffDurationMs_ = config->minPushOffDuration;
    minFlightTimeMs_ = config->minFlightTime;
    detectionEnabled_ = true;

    // Reset to clean state when enabling
    currentPhase_ = JumpPhase::WAITING;
    phaseStartTime_ = millis();
    landingDetected_ = false;
}

void JumpLandingDetector::updateAcceleration(const AccelerationData& accel) {
    // Skip processing if detection is disabled
    if (!detectionEnabled_) {
        return;
    }

    // Calculate raw magnitude
    accelerationMagnitude_ = calculateMagnitude(accel.x, accel.y, accel.z);

    // Apply EMA filter for noise reduction
    emaAccel_ = emaAlpha_ * accelerationMagnitude_ + (1.0f - emaAlpha_) * emaAccel_;

}

bool JumpLandingDetector::checkLandingEvent() {
    // Return false if detection is disabled
    if (!detectionEnabled_) {
        return false;
    }

    landingDetected_ = false;


    switch (currentPhase_) {
        case JumpPhase::WAITING:
            // Check for push-off - acceleration rises above threshold
            if (emaAccel_ > pushOffThreshold_) {
                currentPhase_ = JumpPhase::PUSH_OFF;
                updatePhaseStartTime();
            }
            break;

        case JumpPhase::PUSH_OFF:
            // Timeout - return to WAITING if stuck in push-off too long
            if (getTimeInCurrentPhase() >= MAX_PUSH_OFF_TIME_MS) {
                currentPhase_ = JumpPhase::WAITING;
                updatePhaseStartTime();
                break;
            }
            // Check for airborne transition - acceleration drops below threshold
            // after minimum push-off duration
            if (getTimeInCurrentPhase() >= minPushOffDurationMs_) {
                if (emaAccel_ < airborneThreshold_) {
                    currentPhase_ = JumpPhase::AIRBORNE;
                    updatePhaseStartTime();
                }
            }
            break;

        case JumpPhase::AIRBORNE:
            // Check for landing - acceleration spikes above threshold
            if (emaAccel_ > landingThreshold_) {
                // Ensure minimum flight time has elapsed
                if (getTimeInCurrentPhase() >= minFlightTimeMs_) {
                    currentPhase_ = JumpPhase::LANDED;
                    updatePhaseStartTime();
                    landingDetected_ = true;
                }
            }

            // Check for maximum flight time timeout - prevents infinite airborne state
            if (getTimeInCurrentPhase() >= MAX_FLIGHT_TIME_MS) {
                currentPhase_ = JumpPhase::WAITING;
                updatePhaseStartTime();
            }
            break;

        case JumpPhase::LANDED:
            // Wait for settling period before allowing new jump detection
            if (getTimeInCurrentPhase() >= SETTLING_TIME_MS) {
                currentPhase_ = JumpPhase::WAITING;
                updatePhaseStartTime();
            }
            break;
    }

    return landingDetected_;
}

JumpLandingDetector::JumpPhase JumpLandingDetector::getCurrentPhase() const {
    return currentPhase_;
}

float JumpLandingDetector::getCurrentAcceleration() const {
    return emaAccel_;
}

unsigned long JumpLandingDetector::getPhaseStartTime() const {
    return phaseStartTime_;
}

unsigned long JumpLandingDetector::getTimeInCurrentPhase() const {
    return millis() - phaseStartTime_;
}


bool JumpLandingDetector::wasLandingDetected() const {
    return landingDetected_;
}

bool JumpLandingDetector::isEnabled() const {
    return detectionEnabled_;
}

float JumpLandingDetector::calculateMagnitude(float x, float y, float z) const {
    return sqrt(x * x + y * y + z * z);
}

void JumpLandingDetector::updatePhaseStartTime() {
    phaseStartTime_ = millis();
}

void JumpLandingDetector::printDebugState() const {
    const char* phaseName = currentPhase_ == JumpPhase::WAITING ? "WAITING" :
                           currentPhase_ == JumpPhase::PUSH_OFF ? "PUSH_OFF" :
                           currentPhase_ == JumpPhase::AIRBORNE ? "AIRBORNE" : "LANDED";

    logger.printf("Jump: %s, EMA: %.2fg, T: %lums\n",
                 phaseName, emaAccel_, getTimeInCurrentPhase());
}

void JumpLandingDetector::reconfigureRates(uint32_t imuRateHz, uint32_t outputRateHz) {
    // imuRateHz is unused - JumpLandingDetector only cares about output rate
    (void)imuRateHz;

    // Recalculate EMA alpha using same formula as constructor
    // Alpha = 1 - exp(-dt/tau) where dt = 1/updateRate and tau = 0.02s (20ms time constant)
    float dt = 1.0f / outputRateHz;
    float tau = 0.02f;
    emaAlpha_ = 1.0f - exp(-dt / tau);

    logger.printf("JumpLandingDetector rate reconfigured: %u Hz (alpha: %.6f)\n",
                 outputRateHz, emaAlpha_);
}
