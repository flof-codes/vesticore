#ifndef DEADZONE_H
#define DEADZONE_H

#include "../compat/ArduinoCompat.h"
#include <atomic>
#include "../system/Logger.h"
#include "../config/config.h"  // For DEADZONE_* constants
#include "../config/DeadzoneConfig.h"  // For DeadzoneConfig and Shape
#include "../types/OrientationTypes.h"  // For OrientationData
#include "../system/IRateConfigurable.h"
#include "../types/IConfigState.h"

// Forward declaration
class DeadZone;

/**
 * @brief Double-buffered hot path data for lock-free access
 *
 * Contains only the data needed by applyDeadZone() for the 4kHz feedback loop.
 * Writer updates inactive buffer, then atomically swaps index.
 * Reader always gets a complete, consistent snapshot.
 */
struct DeadzoneHotPathBuffer {
    static constexpr int NUM_AXES = 3;

    DeadzoneConfig::Shape shape;
    bool axisEnabled[NUM_AXES];
    float currentDeadZone[NUM_AXES];

    // Cached scaling for hot path optimization
    struct CachedScaling {
        float inv[NUM_AXES];      // 1.0 / threshold
        float avgThreshold;       // Average of enabled thresholds
        float scaleFactor;        // MAX_DEG / (MAX_DEG - avgThreshold)
    } cachedScaling;

    DeadzoneHotPathBuffer()
        : shape(DeadzoneConfig::Shape::RECT) {
        for (int i = 0; i < NUM_AXES; i++) {
            axisEnabled[i] = false;
            currentDeadZone[i] = 4.0f;
            cachedScaling.inv[i] = 0.25f;
        }
        cachedScaling.avgThreshold = 4.0f;
        cachedScaling.scaleFactor = 1.0f;
    }
};

/**
 * DeadZone - Shared dead zone service for both audio and tactile feedback
 *
 * This class provides centralized dead zone logic that can be shared between
 * the AudioGenerator and TactileFeedback systems. It supports both static
 * and auto-adjusting dead zones based on movement variance.
 *
 * Features:
 * - Static dead zone configuration (0-25 degrees)
 * - Adaptive dead zone based on RMS movement data
 * - Rectangular and elliptical dead zone shapes (3-axis support: pitch, roll, yaw)
 * - Smooth parameter transitions over time
 * - Thread-safe parameter updates
 */
class DeadZone : public IRateConfigurable, public IConfigState<DeadzoneConfig> {
public:
    // Axis indices for array access
    enum Axis { PITCH = 0, ROLL = 1, YAW = 2 };
    static constexpr int NUM_AXES = 3;

    /**
     * Constructor
     * @param updateRateHz Update rate in Hz for alpha calculations (default 100)
     */
    DeadZone(uint16_t updateRateHz = 100);

    /**
     * Destructor
     */
    ~DeadZone();

    /**
     * Apply dead zone to orientation data with shape and per-axis support (in-place)
     *
     * This method handles the complete dead zone application including:
     * - Shape-based dead zone checking (uses internal shape configuration)
     * - Per-axis thresholds (pitch, roll, yaw)
     * - Proper scaling to preserve full range outside dead zone
     *
     * @param orientation Input/output orientation data (pitch, roll, yaw in degrees) - modified in-place
     * @return True if successful, false if error occurred
     */
    bool applyDeadZone(OrientationData& orientation) const;




    /**
     * Update dead zone from direct sample data
     * Handles both per-phase and global modes internally
     * @param phase Current phase (0-based), use 0 for global mode
     * @param sample Orientation sample data with timestamp
     */
    void updateFromSample(int phase, const OrientationSample& sample);


    /**
     * Check if per-metronome-phase mode is enabled
     * @return True if per-metronome-phase mode is enabled
     */
    bool isPerMetronomePhaseEnabled() const { return _perMetronomePhaseEnabled; }


    /**
     * Apply deadzone configuration (IConfigState interface)
     * Pass nullptr to disable deadzone (values pass through unchanged)
     *
     * RMS reset behavior is automatic based on state transition:
     * - Coming from disabled (nullptr): Always reset RMS (exercise start)
     * - Coming from enabled: Only reset if variance_tracking != PER_EXERCISE
     *
     * @param config Pointer to deadzone configuration, or nullptr to disable
     */
    void applyConfig(const DeadzoneConfig* config) override;

    /**
     * Check if deadzone is currently enabled (has active configuration)
     * @return True if any axis is enabled
     */
    bool isEnabled() const override;

    /**
     * Get current pitch deadzone threshold
     * @return Current pitch threshold in degrees
     */
    float getCurrentPitchDeadzone() const;

    /**
     * Get current roll deadzone threshold
     * @return Current roll threshold in degrees
     */
    float getCurrentRollDeadzone() const;

    /**
     * Get current yaw deadzone threshold
     * @return Current yaw threshold in degrees
     */
    float getCurrentYawDeadzone() const;

    /**
     * Get current deadzone thresholds for all axes
     * @return PitchRollYaw containing current threshold values
     */
    PitchRollYaw getCurrentDeadzone() const;
    /**
     * Get current deadzone configuration
     * @return Current DeadzoneConfig structure
     */
    DeadzoneConfig getCurrentConfig() const { return _currentConfig; }

    /**
     * Reconfigure the update rate at runtime (IRateConfigurable interface)
     * Recalculates EMA alpha coefficients based on new update rate
     * Should be called before exercise start to match configured rate
     *
     * @param imuRateHz IMU sampling rate (unused by DeadZone)
     * @param outputRateHz Output rate in Hz (used for EMA alpha calculations)
     */
    void reconfigureRates(uint32_t imuRateHz, uint32_t outputRateHz) override;

private:
    // Double-buffered hot path data for lock-free access
    // Writer updates inactive buffer, then atomically swaps index
    DeadzoneHotPathBuffer _hotPathBuffers[2];
    std::atomic<uint8_t> _activeHotPathIndex{0};

    // Current state - authoritative values updated by non-hot-path code
    float _currentDeadZone[NUM_AXES];  // Threshold values for each axis

    volatile bool _perMetronomePhaseEnabled;

    // Current configuration (for non-hot-path access)
    DeadzoneConfig _currentConfig;

    // Transition state per axis
    struct AxisTransitionState {
        float current_size_deg = 4.0f;
        float current_sd_factor = 1.0f;
        float current_ema_tc_ms = 5000.0f;
        int transition_duration_ms = 0;    // Per-axis transition duration
        bool in_transition = false;        // Per-axis transition active flag
    };

    AxisTransitionState _axisState[NUM_AXES];

    uint32_t _transitionStartMs = 0;       // Shared start time for all axes
    bool _inTransition = false;            // True if ANY axis is transitioning

    // Per-phase RMS tracking using arrays
    struct PhaseRMSData {
        float rms[NUM_AXES];
        float alpha[NUM_AXES];

        PhaseRMSData(float alphaValue = 0.01f) {
            for (int i = 0; i < NUM_AXES; i++) {
                rms[i] = 1.0f;
                alpha[i] = alphaValue;
            }
        }
    };

    PhaseRMSData _phaseData[DEADZONE_MAX_PHASES];
    int _currentPhase;

    uint16_t _updateRateHz;  // Store update rate for alpha calculations

    /**
     * Update hot path buffer with current thresholds and swap
     * Called when thresholds change (config start or adaptive update)
     */
    void updateHotPathBuffer();

    // Logger reference
    Logger& _logger = Logger::getInstance();

    /**
     * Update transition state and interpolate parameter values
     * @param currentMs Current timestamp in milliseconds
     */
    void updateTransition(uint32_t currentMs);

    /**
     * Linear interpolation between init and target values
     * @param init Initial value
     * @param target Target value
     * @param progress Progress from 0.0 (start) to 1.0 (complete)
     * @return Interpolated value
     */
    float interpolateValue(float init, float target, float progress) const;

    /**
     * Apply size bounds clamping
     * @param size Size value to clamp
     * @param bounds Bounds configuration (min, max)
     */
    void applyBounds(float& size, const BoundsConfig& bounds) const;

    /**
     * Update RMS values for adaptive mode
     * @param phaseData Reference to current phase RMS data
     * @param sample Current orientation sample
     */
    void updateRMSValues(PhaseRMSData& phaseData, const OrientationSample& sample);

    /**
     * Calculate new deadzone thresholds based on shape
     * @param phaseData Current phase RMS data
     * @param newThresholds Output array for new thresholds [PITCH, ROLL, YAW]
     */
    void calculateDeadzoneThresholds(const PhaseRMSData& phaseData, float newThresholds[NUM_AXES]) const;

    /**
     * Update current deadzone values if there's significant change
     * @param newThresholds Array of new thresholds [PITCH, ROLL, YAW]
     */
    void updateCurrentDeadzoneValues(const float newThresholds[NUM_AXES]);
};

#endif // DEADZONE_H
