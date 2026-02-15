#ifndef JUMP_LANDING_DETECTOR_H
#define JUMP_LANDING_DETECTOR_H

#if defined(UNIT_TEST_BUILD) && !defined(ARDUINO)
#include <stdint.h>
#else
#include "../compat/ArduinoCompat.h"
#endif

#include "../types/OrientationTypes.h"
#include "../system/IRateConfigurable.h"
#include "../types/IConfigState.h"
#include "../config/ExerciseSegment.h"  // For JumpLandingParams

/**
 * JumpLandingDetector - Real-time jump landing detection using IMU acceleration data
 *
 * This class implements a state machine for detecting jump phases:
 * - WAITING: Ready to detect takeoff
 * - TAKEOFF: Rising acceleration detected (brief transition phase)
 * - AIRBORNE: In flight phase with low acceleration
 * - LANDED: Landing impact detected
 *
 * The detector uses exponential moving average (EMA) filtering to reduce noise
 * and configurable thresholds for robust detection in various conditions.
 */
class JumpLandingDetector : public IRateConfigurable, public IConfigState<JumpLandingParams> {
public:
    /**
     * Jump phase enumeration
     */
    enum class JumpPhase {
        WAITING,     // Ready to detect push-off
        PUSH_OFF,    // Push-off acceleration detected (>2g typical)
        AIRBORNE,    // In flight phase (<0.6g typical)
        LANDED       // Landing detected (>3.5g typical)
    };

    /**
     * Constructor - initializes detector in WAITING phase
     * @param updateRateHz Update rate in Hz for EMA calculations (default 100)
     */
    JumpLandingDetector(uint16_t updateRateHz = 100);

    /**
     * Update acceleration data and apply EMA filtering
     * Should be called at high frequency (e.g., 4kHz) with raw IMU data
     *
     * @param accel AccelerationData containing x, y, z acceleration values in g
     */
    void updateAcceleration(const AccelerationData& accel);

    /**
     * Apply jump detection configuration
     * Pass nullptr to disable detection
     * @param config Pointer to jump landing parameters, or nullptr to disable
     */
    void applyConfig(const JumpLandingParams* config) override;

    /**
     * Check for landing event based on current state and internal parameters
     * This should be called at the output rate to check for state transitions
     *
     * @return true if landing was just detected, false otherwise (or if detection disabled)
     */
    bool checkLandingEvent();

    /**
     * Get current jump phase
     * @return Current JumpPhase
     */
    JumpPhase getCurrentPhase() const;

    /**
     * Get current filtered acceleration magnitude
     * @return EMA-filtered acceleration magnitude in g-force
     */
    float getCurrentAcceleration() const;

    /**
     * Get phase start time for diagnostics
     * @return Timestamp when current phase started (millis())
     */
    unsigned long getPhaseStartTime() const;

    /**
     * Get time spent in current phase
     * @return Time in current phase (milliseconds)
     */
    unsigned long getTimeInCurrentPhase() const;


    /**
     * Check if landing was detected in the last call to checkLandingEvent()
     * @return true if landing was just detected
     */
    bool wasLandingDetected() const;

    /**
     * Check if jump detection is currently enabled
     * @return true if detection is enabled with valid parameters
     */
    bool isEnabled() const override;

    /**
     * Print detailed debug information about current detector state
     * Useful for debugging jump detection issues
     */
    void printDebugState() const;

    /**
     * Reconfigure the update rate at runtime (IRateConfigurable interface)
     * Recalculates EMA alpha coefficient based on new update rate
     * Should be called before exercise start to match configured rate
     *
     * @param imuRateHz IMU sampling rate (unused by JumpLandingDetector)
     * @param outputRateHz Output rate in Hz (used for EMA calculations)
     */
    void reconfigureRates(uint32_t imuRateHz, uint32_t outputRateHz) override;

private:
    // State variables
    JumpPhase currentPhase_;
    unsigned long phaseStartTime_;
    bool landingDetected_;

    // Acceleration data
    float accelerationMagnitude_;  // Raw magnitude
    float emaAccel_;              // EMA-filtered magnitude

    // EMA filter alpha calculated from update rate
    // Time constant of ~20ms for fast response
    float emaAlpha_;

    // Detection configuration
    bool detectionEnabled_;
    float pushOffThreshold_;
    float airborneThreshold_;
    float landingThreshold_;
    uint32_t minPushOffDurationMs_;
    uint32_t minFlightTimeMs_;

    // Timing limits based on human biomechanics research
    static constexpr unsigned long MAX_PUSH_OFF_TIME_MS = 500; // Max push-off before timeout (prevents stuck state)
    static constexpr unsigned long MIN_FLIGHT_TIME_MS = 200;   // Minimum realistic jump duration
    static constexpr unsigned long MAX_FLIGHT_TIME_MS = 1200;  // Maximum realistic jump + safety margin

    // Post-landing settling period (ms) - prevents immediate re-triggering
    static constexpr unsigned long SETTLING_TIME_MS = 100;

    /**
     * Calculate acceleration magnitude from 3-axis data
     * @param x X-axis acceleration
     * @param y Y-axis acceleration
     * @param z Z-axis acceleration
     * @return Magnitude sqrt(x² + y² + z²)
     */
    float calculateMagnitude(float x, float y, float z) const;

    /**
     * Update phase timing
     */
    void updatePhaseStartTime();
};

#endif // JUMP_LANDING_DETECTOR_H
