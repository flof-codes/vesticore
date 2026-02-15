#ifndef DEADZONE_CONFIG_H
#define DEADZONE_CONFIG_H

#include "../compat/ArduinoCompat.h"
#include <ArduinoJson.h>
#include "config.h"
#include "IConfig.h"

/**
 * @file DeadzoneConfig.h
 * @brief Deadzone configuration system for vestibular feedback
 *
 * Implements the complete deadzone configuration specification from device-config-reference.md
 * with support for:
 * - Static and adaptive deadzone modes
 * - Per-axis configuration (pitch, roll, yaw)
 * - Parameter transitions over time
 * - Rectangular and elliptical shapes
 * - Variance tracking modes
 */

/**
 * Deadzone variance tracking mode enumeration
 * Controls how adaptive deadzone tracks movement variance
 */
enum class DeadzoneVarianceTracking {
    PER_EXERCISE,          // Track variance across entire exercise (RMS persists across segments)
    PER_SEGMENT,           // Track variance per segment (RMS resets at boundaries) - default
    PER_METRONOME_PHASE    // Track variance separately per metronome phase within segment
};

/**
 * Transition value structure with init and target
 * Used for parameters that can transition over time
 */
struct TransitionValue {
    float init;      // Initial value at segment start
    float target;    // Target value after transition (defaults to init if not specified)

    TransitionValue() : init(0.0f), target(0.0f) {}
    explicit TransitionValue(float i) : init(i), target(i) {}
    TransitionValue(float i, float t) : init(i), target(t) {}
};

/**
 * Bounds configuration with min and max values
 */
struct BoundsConfig {
    float min = 0.1f;
    float max = 25.0f;

    BoundsConfig() = default;
    BoundsConfig(float minVal, float maxVal) : min(minVal), max(maxVal) {}
};

/**
 * Static deadzone mode configuration
 */
struct StaticDeadzoneConfig {
    TransitionValue size_deg = {4.0f, 4.0f};

    StaticDeadzoneConfig() = default;
    explicit StaticDeadzoneConfig(float initSize, float targetSize = -1.0f) {
        size_deg.init = initSize;
        size_deg.target = (targetSize < 0) ? initSize : targetSize;
    }
};

/**
 * Adaptive deadzone mode configuration
 */
struct AdaptiveDeadzoneConfig {
    float init_size_deg = 4.0f;                       // Initial size before adaptive calculation
    TransitionValue sd_factor = {1.0f, 1.0f};         // Standard deviation multiplier
    TransitionValue ema_tc_ms = {5000.0f, 5000.0f};   // EMA time constant in milliseconds
    BoundsConfig size_bounds_deg = {0.1f, 25.0f};     // Min/max bounds for adaptive size

    AdaptiveDeadzoneConfig() = default;
};

/**
 * Configuration for a single axis (pitch, roll, or yaw) deadzone behavior
 */
struct DeadzoneAxisConfig {
    enum class Mode {
        STATIC,     // Fixed deadzone value with optional transition
        ADAPTIVE    // Auto-adaptive deadzone based on movement variance
    };

    Mode mode = Mode::ADAPTIVE;
    int transition_ms = 0;  // Transition duration in milliseconds (0 = no transition)

    StaticDeadzoneConfig static_config;
    AdaptiveDeadzoneConfig adaptive_config;

    /**
     * Default constructor with sensible defaults
     */
    DeadzoneAxisConfig() = default;

    /**
     * Calculate alpha from EMA time constant for given update rate
     * @param timeConstantMs Time constant in milliseconds
     * @param updateRateHz Update rate in Hz
     * @return Alpha value for exponential moving average
     */
    static float calculateAlpha(float timeConstantMs, float updateRateHz) {
        float timeConstantSec = timeConstantMs / 1000.0f;
        return 1.0f / (timeConstantSec * updateRateHz);
    }

    /**
     * Convert Mode to string representation
     */
    static const char* modeToString(Mode mode) {
        switch(mode) {
            case Mode::STATIC: return "static";
            case Mode::ADAPTIVE: return "adaptive";
            default: return "unknown";
        }
    }

    /**
     * Convert string to Mode enumeration
     */
    static Mode stringToMode(const char* str) {
        if (strcasecmp(str, "adaptive") == 0) {
            return Mode::ADAPTIVE;
        }
        return Mode::STATIC;  // Default to static
    }

    /**
     * Validation
     */
    bool isValid() const {
        return transition_ms >= 0 && transition_ms <= 60000;
    }
};

/**
 * @brief Deadzone shape types
 */
enum class DeadzoneShape {
    RECT,     // Independent axis thresholds (pitch AND roll AND yaw)
    ELLIPSE   // Ellipsoidal boundary with different pitch/roll/yaw radii
};

// String conversion utilities for DeadzoneShape
inline const char* deadzoneShapeToString(DeadzoneShape shape) {
    switch(shape) {
        case DeadzoneShape::RECT: return "rect";
        case DeadzoneShape::ELLIPSE: return "ellipse";
        default: return "rect";
    }
}

inline DeadzoneShape stringToDeadzoneShape(const char* str) {
    if (strcasecmp(str, "ellipse") == 0) return DeadzoneShape::ELLIPSE;
    return DeadzoneShape::RECT;  // Default to rect
}

// String conversion utilities for DeadzoneVarianceTracking
inline const char* varianceTrackingToString(DeadzoneVarianceTracking tracking) {
    switch(tracking) {
        case DeadzoneVarianceTracking::PER_EXERCISE: return "per_exercise";
        case DeadzoneVarianceTracking::PER_SEGMENT: return "per_segment";
        case DeadzoneVarianceTracking::PER_METRONOME_PHASE: return "per_metronome_phase";
        default: return "per_segment";
    }
}

inline DeadzoneVarianceTracking stringToVarianceTracking(const char* str) {
    if (strcasecmp(str, "per_exercise") == 0) return DeadzoneVarianceTracking::PER_EXERCISE;
    if (strcasecmp(str, "per_metronome_phase") == 0) return DeadzoneVarianceTracking::PER_METRONOME_PHASE;
    return DeadzoneVarianceTracking::PER_SEGMENT;  // Default
}

/**
 * @brief Complete deadzone configuration with shape and per-axis settings
 *
 * Implements the full deadzone configuration specification with:
 * - Shape selection (rectangular or elliptical)
 * - Variance tracking mode for adaptive deadzone
 * - Per-axis configuration with mode, transitions, and bounds
 * - Automatic inheritance from roll axis for unspecified axes
 */
class DeadzoneConfig : public IConfig {
public:
    // Legacy enum for backward compatibility (deprecated, use DeadzoneShape instead)
    using Shape = DeadzoneShape;

    DeadzoneShape shape = DeadzoneShape::RECT;
    DeadzoneVarianceTracking variance_tracking = DeadzoneVarianceTracking::PER_SEGMENT;

    DeadzoneAxisConfig pitch;  // Pitch axis configuration (from shared or explicit)
    DeadzoneAxisConfig roll;   // Roll axis configuration (from shared or explicit)
    DeadzoneAxisConfig yaw;    // Yaw axis configuration (from shared or explicit)

    // Enabled flags: true if axis has valid configuration (from shared or explicit)
    // Disabled axes have no deadzone effect (threshold set to MAX_DEG)
    bool pitch_enabled = false;
    bool roll_enabled = false;
    bool yaw_enabled = false;

    /**
     * Default constructor with sensible defaults
     */
    DeadzoneConfig() = default;

    /**
     * Constructor with shape and variance tracking mode
     * @param shapeType The deadzone shape to use
     * @param tracking Variance tracking mode
     */
    DeadzoneConfig(DeadzoneShape shapeType, DeadzoneVarianceTracking tracking = DeadzoneVarianceTracking::PER_SEGMENT)
        : shape(shapeType), variance_tracking(tracking) {}

    /**
     * Check if pitch axis is enabled
     * @return True if pitch has a valid configuration
     */
    bool isPitchEnabled() const { return pitch_enabled; }

    /**
     * Check if roll axis is enabled
     * @return True if roll has a valid configuration
     */
    bool isRollEnabled() const { return roll_enabled; }

    /**
     * Check if yaw axis is enabled
     * @return True if yaw has a valid configuration
     */
    bool isYawEnabled() const { return yaw_enabled; }

    /**
     * Get pitch configuration
     * @return Reference to pitch config (caller should check isPitchEnabled() first)
     */
    const DeadzoneAxisConfig& getPitchConfig() const { return pitch; }

    /**
     * Get roll configuration
     * @return Reference to roll config (caller should check isRollEnabled() first)
     */
    const DeadzoneAxisConfig& getRollConfig() const { return roll; }

    /**
     * Get yaw configuration
     * @return Reference to yaw config (caller should check isYawEnabled() first)
     */
    const DeadzoneAxisConfig& getYawConfig() const { return yaw; }

    /**
     * Check if this configuration uses radial distance calculation
     * @return True if ELLIPSE shape
     */
    bool usesRadialDistance() const {
        return shape == DeadzoneShape::ELLIPSE;
    }

    /**
     * Check if any axis is enabled
     * @return True if at least one axis has a valid configuration
     */
    bool hasAnyAxisEnabled() const {
        return pitch_enabled || roll_enabled || yaw_enabled;
    }

    /**
     * Validate complete configuration
     * @return true if all enabled axes have valid parameters
     */
    bool isValid() const override {
        bool valid = true;
        if (pitch_enabled) valid = valid && pitch.isValid();
        if (roll_enabled) valid = valid && roll.isValid();
        if (yaw_enabled) valid = valid && yaw.isValid();
        return valid;
    }

    // Static methods for backward compatibility
    static const char* shapeToString(DeadzoneShape s) { return deadzoneShapeToString(s); }
    static DeadzoneShape stringToShape(const char* str) { return stringToDeadzoneShape(str); }
    static const char* varianceTrackingToString(DeadzoneVarianceTracking t) { return ::varianceTrackingToString(t); }
    static DeadzoneVarianceTracking stringToVarianceTracking(const char* str) { return ::stringToVarianceTracking(str); }

    /**
     * Parse deadzone configuration from JSON
     * @param json JSON object containing deadzone configuration
     * @return true if parsing succeeded
     */
    bool parseFromJson(const JsonObjectConst& json) override;

    /**
     * Serialize deadzone configuration to JSON
     * @param json JSON object to write into
     */
    void serializeToJson(JsonObject& json) const override;
};

#endif // DEADZONE_CONFIG_H
