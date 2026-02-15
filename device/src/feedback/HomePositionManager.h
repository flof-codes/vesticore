#ifndef HOME_POSITION_MANAGER_H
#define HOME_POSITION_MANAGER_H

#include "../compat/ArduinoCompat.h"
#include <cmath>
#include "../system/Logger.h"
#include "../types/OrientationTypes.h"
#include "../config/ExerciseConfig.h"
#include "../system/IRateConfigurable.h"

/**
 * HomePositionManager - Dynamic home position tracking with EMA-based adaptation
 * 
 * This class provides dynamic home position management using exponential moving average
 * with a 30-second time constant. It supports manual home position setting with
 * configurable weight decay and exercise boundary controls to prevent cross-exercise
 * contamination.
 * 
 * Features:
 * - 30-second EMA for gradual home position adaptation
 * - Manual home position setting with 80% initial weight
 * - Exercise boundary controls (start/stop tracking)
 * - Standard deviation calculation for pitch and yaw axes
 * - Thread-safe parameter updates using volatile variables
 * - Configurable update rate for optimal performance
 */
class HomePositionManager : public IRateConfigurable {
public:
    /**
     * Constructor
     * Initializes the home position manager with configuration and update rate
     * @param updateRateHz Update rate in Hz for EMA calculations
     * @param config Home configuration (adaptation mode, weighting, time constant)
     */
    HomePositionManager(uint16_t updateRateHz, const HomeConfig& config);

    /**
     * Update configuration (can be called between exercises or during runtime for certain parameters)
     * @param config New home configuration
     */
    void updateConfig(const HomeConfig& config);

    /**
     * Get current home configuration
     * @return Current HomeConfig settings
     */
    const HomeConfig& getConfig() const;

    /**
     * Check if home position has been set
     * @return true if home position is initialized, false otherwise
     */
    bool hasSetPosition() const;

    /**
     * Set estimated exercise duration for AVG mode weight calculations
     * Updates _estimatedTotalSamples based on duration and update rate
     * @param durationMs Exercise duration in milliseconds
     */
    void setEstimatedDuration(uint32_t durationMs);

    /**
     * Load baseline home position from user calibration data
     * Applies baseline_contribution_norm weighting
     * @param baseline_pitch Baseline pitch from user profile
     * @param baseline_roll Baseline roll from user profile
     * @param baseline_yaw Baseline yaw from user profile
     */
    void loadBaselineHome(float baseline_pitch, float baseline_roll, float baseline_yaw);

    /**
     * Trigger homing event with configurable weighting
     * Applies homing_contribution_norm as one-time alpha override
     * @param pitch Current pitch (will become new home reference)
     * @param roll Current roll
     * @param yaw Current yaw
     */
    void triggerHomingEvent(float pitch, float roll, float yaw);

    /**
     * Update EMA values with new orientation data
     * Only processes updates when exercise is active and dynamic tracking is enabled
     * Behavior depends on adaptation mode (EMA vs AVG)
     *
     * @param sample OrientationSample containing pitch, roll, yaw and timestamp
     */
    void updateFromSample(const OrientationSample& sample);

    /**
     * Initialize home position with immediate effect (100% weight)
     * Used for initial setup when no prior home position exists
     * Should only be called when hasSetPosition() returns false
     * For weighted adjustments during exercise, use triggerHomingEvent() instead
     *
     * @param pitch Home pitch angle in degrees
     * @param roll Home roll angle in degrees
     * @param yaw Home yaw angle in degrees
     */
    void initializeHomePosition(float pitch, float roll, float yaw);

    /**
     * Get current home offset values
     * Returns weighted combination of manual set position and EMA values
     * Thread-safe for use from both command and feedback threads
     *
     * @return PitchRollYaw containing current home offset values
     */
    PitchRollYaw getCurrentHomeOffset() const;

    /**
     * Apply home offset to orientation sample
     * Subtracts the current home position offset from the provided sample
     * Thread-safe for use from both command and feedback threads
     * 
     * @param sample [in/out] OrientationSample to be offset-corrected
     */
    void applyHomeOffset(OrientationSample& sample);

    /**
     * Apply home offset to orientation data
     * Subtracts the current home position offset from the provided OrientationData
     * Thread-safe for use from both command and feedback threads
     * 
     * @param orientation [in/out] OrientationData to be offset-corrected
     */
    void applyHomeOffset(OrientationData& orientation);


    /**
     * Reset all home position state to zero
     * Clears EMA values, manual position, and statistical data
     */
    void resetHome();

    /**
     * Reconfigure the update rate at runtime (IRateConfigurable interface)
     * Updates EMA alpha coefficient based on new update rate
     * Should be called before exercise start to match configured rate
     *
     * @param imuRateHz IMU sampling rate (unused by HomePositionManager)
     * @param outputRateHz Output rate in Hz (used for EMA calculations)
     */
    void reconfigureRates(uint32_t imuRateHz, uint32_t outputRateHz) override;

private:
    // Configuration
    HomeConfig _config;
    uint16_t _updateRateHz;

    // EMA mode
    float _emaAlpha;  // Calculated from _config.ema_tc_ms and _updateRateHz
    unsigned long _lastUpdateTime = 0;  // For time-based EMA

    // AVG mode
    uint32_t _estimatedTotalSamples;  // For AVG mode (duration * rate)
    uint32_t _avgSampleCount = 0;     // Current sample count for AVG

    // Baseline tracking
    bool _hasBaseline = false;
    float _baselinePitch = 0.0f;
    float _baselineRoll = 0.0f;
    float _baselineYaw = 0.0f;

    // Current home offset values (volatile for thread safety)
    volatile float _currentHomePitch = 0.0f;
    volatile float _currentHomeRoll = 0.0f;
    volatile float _currentHomeYaw = 0.0f;

    // Position tracking
    volatile bool _hasSetPosition = false;


    // Logger reference
    Logger& _logger = Logger::getInstance();

    /**
     * Internal helper for applying home offset to orientation data
     * Centralizes the logic for both overloads
     * 
     * @param pitch [in/out] Pitch value to modify
     * @param roll [in/out] Roll value to modify
     * @param yaw [in/out] Yaw value to modify
     */
    void applyHomeOffsetInternal(float& pitch, float& roll, float& yaw);


    /**
     * Normalize angle to [-180, 180] range for proper averaging
     * Handles angle wrapping for yaw calculations
     *
     * @param angle Input angle in degrees
     * @return Normalized angle in [-180, 180] range
     */
    float normalizeAngle(float angle) const;

    /**
     * Recalculate EMA alpha from config
     * Called when config is updated or during initialization
     */
    void recalculateEmaAlpha();

    /**
     * Apply adaptation update based on mode
     * Unified logic for both EMA and AVG modes
     *
     * @param pitch New pitch value
     * @param roll New roll value
     * @param yaw New yaw value
     * @param alpha Blending factor (0-1)
     */
    void applyAdaptation(float pitch, float roll, float yaw, float alpha);
};

#endif // HOME_POSITION_MANAGER_H