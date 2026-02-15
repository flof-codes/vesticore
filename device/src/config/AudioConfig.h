#ifndef AUDIO_CONFIG_H
#define AUDIO_CONFIG_H

#include "../compat/ArduinoCompat.h"
#include <ArduinoJson.h>
#include "IConfig.h"

// Maximum axis inputs per parameter (pitch, roll, yaw = 3 max)
static constexpr size_t MAX_AXIS_INPUTS = 3;

/**
 * @file AudioConfig.h
 * @brief Flexible audio feedback configuration system with degree-based parameters
 *
 * Implements the complete audio configuration specification from device-config-reference.md
 * with support for:
 * - Multi-axis input mapping (degree-based)
 * - Configurable curve transformations (including sigmoid)
 * - Degree-based stereo panning with center behavior
 * - Flexible amplitude control with base and saturation
 * - Bidirectional frequency mapping
 * - Configurable aggregation for all parameters
 */

/**
 * @brief Axis types for orientation mapping
 */
enum class AxisType {
    PITCH,  // Forward/backward tilt
    ROLL,   // Left/right tilt
    YAW     // Rotation around vertical axis
};

/**
 * @brief Curve types for parameter transformation
 */
enum class CurveType {
    LINEAR,   // y = x
    LOG,      // y = log(1 + x) / log(2)
    EXP,      // y = (exp(x) - 1) / (exp(1) - 1)
    SQUARE,   // y = x²
    SQRT,     // y = √x
    SIGMOID   // y = 1 / (1 + exp(-12 * (x - 0.5))) - S-curve
};

/**
 * @brief Center behavior for stereo balance when at 0 degrees
 */
enum class CenterBehavior {
    SILENT,        // L=0.0, R=0.0 - no audio at center
    BOTH_FULL,     // L=1.0, R=1.0 - full volume both channels
    BOTH_HALF,     // L=0.5, R=0.5 - half volume both (default)
    BOTH_QUARTER   // L=0.25, R=0.25 - quarter volume both
};

/**
 * @brief Aggregation methods for multi-axis inputs
 */
enum class AggregationType {
    SUM,        // Σ values (preserves sign for bidirectional)
    EUCLIDEAN,  // √(Σ values²) - magnitude only
    MANHATTAN,  // Σ |values| - magnitude only
    MAX         // max(values) with sign preserved
};

/**
 * @brief Single axis input with optional inversion
 *
 * Extracts degree values directly from orientation without scaling.
 */
struct AxisInput {
    AxisType axis;
    bool invert;

    AxisInput()
        : axis(AxisType::PITCH), invert(false) {}

    AxisInput(AxisType a, bool i = false)
        : axis(a), invert(i) {}

    /**
     * Extract the axis value in degrees from orientation
     * @param pitch Pitch angle (degrees)
     * @param roll Roll angle (degrees)
     * @param yaw Yaw angle (degrees)
     * @return Value in degrees (optionally inverted)
     */
    inline float extractDegrees(float pitch, float roll, float yaw) const {
        float value = 0.0f;
        switch (axis) {
            case AxisType::PITCH: value = pitch; break;
            case AxisType::ROLL:  value = roll;  break;
            case AxisType::YAW:   value = yaw;   break;
        }
        return invert ? -value : value;
    }
};

/**
 * @brief Frequency parameter configuration
 *
 * Controls tone frequency based on orientation inputs in degrees.
 * Supports bidirectional frequency when min_hz < base_hz.
 */
struct FrequencyParameter {
    AxisInput inputs[MAX_AXIS_INPUTS];
    size_t inputCount;
    float base_hz;       // Center frequency at 0° (default: 400)
    float min_hz;        // Minimum frequency for bidirectional (default: = base_hz)
    float max_hz;        // Maximum frequency (default: 1200)
    float hz_per_deg;    // Hz change per degree (default: 80)
    CurveType curve;
    AggregationType aggregation;

    FrequencyParameter()
        : inputCount(0), base_hz(400.0f), min_hz(400.0f), max_hz(1200.0f),
          hz_per_deg(80.0f), curve(CurveType::LINEAR), aggregation(AggregationType::EUCLIDEAN) {
        // Empty inputs = static tone at base_hz (per spec)
    }

    bool isBidirectional() const { return min_hz < base_hz; }

    bool isValid() const {
        return base_hz >= 20.0f &&
               base_hz <= 20000.0f &&
               min_hz >= 20.0f &&
               min_hz <= base_hz &&
               max_hz >= base_hz &&
               max_hz <= 20000.0f &&
               hz_per_deg > 0.0f;
    }
};

/**
 * @brief Stereo balance parameter configuration
 *
 * Controls left/right channel balance based on orientation inputs in degrees.
 * Uses full_pan_deg for panning sensitivity and center_behavior for 0° audio.
 */
struct StereoBalanceParameter {
    AxisInput inputs[MAX_AXIS_INPUTS];
    size_t inputCount;
    float full_pan_deg;            // Degrees for full L/R pan (default: 15)
    CenterBehavior center_behavior; // Audio at center (default: BOTH_HALF)
    AggregationType aggregation;

    StereoBalanceParameter()
        : inputCount(0), full_pan_deg(15.0f),
          center_behavior(CenterBehavior::BOTH_HALF),
          aggregation(AggregationType::SUM) {}

    bool isValid() const {
        return full_pan_deg >= 0.0f;
    }
};

/**
 * @brief Amplitude parameter configuration
 *
 * Controls overall amplitude based on orientation inputs in degrees.
 * Output range: base to 1.0
 */
struct AmplitudeParameter {
    AxisInput inputs[MAX_AXIS_INPUTS];
    size_t inputCount;
    float base;            // Base amplitude at 0° (default: 0.0)
    float saturation_deg;  // Degrees for full amplitude (default: 10)
    CurveType curve;
    AggregationType aggregation;

    AmplitudeParameter()
        : inputCount(0), base(0.0f), saturation_deg(10.0f),
          curve(CurveType::SQRT), aggregation(AggregationType::EUCLIDEAN) {}

    bool isValid() const {
        return base >= 0.0f && base <= 1.0f && saturation_deg > 0.0f;
    }
};

/**
 * @brief Timbre parameter configuration
 *
 * Controls front/back audio perception via harmonic content modulation.
 * Positive aggregated values → front (bright, high harmonics)
 * Negative aggregated values → back (dark, sub-harmonics)
 * At 0°: pure sine wave
 */
struct TimbreParameter {
    AxisInput inputs[MAX_AXIS_INPUTS];
    size_t inputCount;
    float front_saturation_deg;  // Degrees for 100% front (default: 15)
    float back_saturation_deg;   // Degrees for 100% back (default: 15)
    CurveType curve;
    AggregationType aggregation;

    TimbreParameter()
        : inputCount(0), front_saturation_deg(15.0f), back_saturation_deg(15.0f),
          curve(CurveType::LINEAR), aggregation(AggregationType::SUM) {}

    bool isEnabled() const { return inputCount > 0; }

    bool isValid() const {
        return front_saturation_deg > 0.0f && back_saturation_deg > 0.0f;
    }
};

/**
 * @brief Pulse parameter configuration
 *
 * Controls pulsed amplitude modulation based on deviation from center.
 * At 0°: continuous tone (no pulsing)
 * As deviation increases: pulse frequency increases from min to max
 * At saturation_deg: maximum pulse frequency
 */
struct PulseParameter {
    AxisInput inputs[MAX_AXIS_INPUTS];
    size_t inputCount;
    float min_frequency_hz;  // Starting pulse frequency when deviation begins (default: 4)
    float max_frequency_hz;  // Max pulse frequency at saturation (default: 8)
    float saturation_deg;    // Degrees for max pulse rate (default: 15)
    float duty_cycle;        // ON time ratio 0.0-1.0 (default: 0.7)
    CurveType curve;
    AggregationType aggregation;

    PulseParameter()
        : inputCount(0), min_frequency_hz(4.0f), max_frequency_hz(8.0f),
          saturation_deg(15.0f), duty_cycle(0.7f),
          curve(CurveType::LINEAR), aggregation(AggregationType::EUCLIDEAN) {}

    bool isEnabled() const { return inputCount > 0; }

    bool isValid() const {
        return min_frequency_hz > 0.0f &&
               max_frequency_hz >= min_frequency_hz &&
               saturation_deg > 0.0f &&
               duty_cycle > 0.0f && duty_cycle <= 1.0f;
    }
};

/**
 * @brief Complete audio feedback configuration
 *
 * Implements the full audio configuration specification with:
 * - Master gain control
 * - EMA smoothing time constant
 * - Frequency parameter (axis degrees → tone frequency)
 * - Stereo balance parameter (axis degrees → L/R channel)
 * - Amplitude parameter (axis degrees → overall amplitude)
 * - Timbre parameter (axis degrees → harmonic content for front/back)
 */
class AudioConfig : public IConfig {
public:
    float gain;           // Master gain multiplier (0 < gain <= 10)
    float smoothing_ms;   // EMA smoothing time constant in milliseconds (> 0)

    FrequencyParameter frequency;
    StereoBalanceParameter stereo_balance;
    AmplitudeParameter amplitude;
    TimbreParameter timbre;
    PulseParameter pulse;

    // Default constructor
    AudioConfig()
        : gain(1.0f), smoothing_ms(0.33f) {
        // Defaults are set in parameter constructors
    }

    /**
     * Validate complete configuration
     * @return true if all parameters are valid
     */
    bool isValid() const override {
        return gain > 0.0f && gain <= 10.0f &&
               smoothing_ms > 0.0f &&
               frequency.isValid() &&
               stereo_balance.isValid() &&
               amplitude.isValid() &&
               timbre.isValid() &&
               pulse.isValid();
    }

    /**
     * Parse audio configuration from JSON
     * @param json JSON object containing audio configuration
     * @return true if parsing succeeded
     */
    bool parseFromJson(const JsonObjectConst& json) override;

    /**
     * Serialize audio configuration to JSON
     * @param json JSON object to write into
     */
    void serializeToJson(JsonObject& json) const override;
};

// String conversion utilities for JSON parsing/serialization

inline String axisTypeToString(AxisType axis) {
    switch (axis) {
        case AxisType::PITCH: return "pitch";
        case AxisType::ROLL:  return "roll";
        case AxisType::YAW:   return "yaw";
        default: return "pitch";
    }
}

inline AxisType stringToAxisType(const String& str) {
    if (str.equalsIgnoreCase("pitch")) return AxisType::PITCH;
    if (str.equalsIgnoreCase("roll"))  return AxisType::ROLL;
    if (str.equalsIgnoreCase("yaw"))   return AxisType::YAW;
    return AxisType::PITCH;
}

inline String curveTypeToString(CurveType curve) {
    switch (curve) {
        case CurveType::LINEAR:  return "linear";
        case CurveType::LOG:     return "log";
        case CurveType::EXP:     return "exp";
        case CurveType::SQUARE:  return "square";
        case CurveType::SQRT:    return "sqrt";
        case CurveType::SIGMOID: return "sigmoid";
        default: return "linear";
    }
}

inline CurveType stringToCurveType(const String& str) {
    if (str.equalsIgnoreCase("linear"))  return CurveType::LINEAR;
    if (str.equalsIgnoreCase("log"))     return CurveType::LOG;
    if (str.equalsIgnoreCase("exp"))     return CurveType::EXP;
    if (str.equalsIgnoreCase("square"))  return CurveType::SQUARE;
    if (str.equalsIgnoreCase("sqrt"))    return CurveType::SQRT;
    if (str.equalsIgnoreCase("sigmoid")) return CurveType::SIGMOID;
    return CurveType::LINEAR;
}

inline String centerBehaviorToString(CenterBehavior cb) {
    switch (cb) {
        case CenterBehavior::SILENT:       return "silent";
        case CenterBehavior::BOTH_FULL:    return "both_full";
        case CenterBehavior::BOTH_HALF:    return "both_half";
        case CenterBehavior::BOTH_QUARTER: return "both_quarter";
        default: return "both_half";
    }
}

inline CenterBehavior stringToCenterBehavior(const String& str) {
    if (str.equalsIgnoreCase("silent"))       return CenterBehavior::SILENT;
    if (str.equalsIgnoreCase("both_full"))    return CenterBehavior::BOTH_FULL;
    if (str.equalsIgnoreCase("both_half"))    return CenterBehavior::BOTH_HALF;
    if (str.equalsIgnoreCase("both_quarter")) return CenterBehavior::BOTH_QUARTER;
    return CenterBehavior::BOTH_HALF;
}

inline String aggregationTypeToString(AggregationType agg) {
    switch (agg) {
        case AggregationType::SUM:       return "sum";
        case AggregationType::EUCLIDEAN: return "euclidean";
        case AggregationType::MANHATTAN: return "manhattan";
        case AggregationType::MAX:       return "max";
        default: return "euclidean";
    }
}

inline AggregationType stringToAggregationType(const String& str) {
    if (str.equalsIgnoreCase("sum"))       return AggregationType::SUM;
    if (str.equalsIgnoreCase("euclidean")) return AggregationType::EUCLIDEAN;
    if (str.equalsIgnoreCase("manhattan")) return AggregationType::MANHATTAN;
    if (str.equalsIgnoreCase("max"))       return AggregationType::MAX;
    return AggregationType::EUCLIDEAN;
}

#endif // AUDIO_CONFIG_H
