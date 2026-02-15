#include "DeadzoneConfig.h"
#include "../system/Logger.h"

/**
 * @file DeadzoneConfig.cpp
 * @brief Implementation of DeadzoneConfig JSON parsing and serialization
 */

// Helper functions for parsing

/**
 * Parse TransitionValue from JSON
 * Supports both single value and {init, target} object formats
 */
static void parseTransitionValue(JsonVariantConst json, TransitionValue& value) {
    if (json.is<float>() || json.is<int>()) {
        // Single value: use for both init and target
        float val = json.as<float>();
        value.init = val;
        value.target = val;
    } else if (json.is<JsonObjectConst>()) {
        // Object with init and optional target
        JsonObjectConst obj = json.as<JsonObjectConst>();
        if (obj.containsKey("init")) {
            value.init = obj["init"] | value.init;
        }
        if (obj.containsKey("target")) {
            value.target = obj["target"] | value.init;  // Default to init if target not specified
        } else {
            value.target = value.init;  // No target specified, use init
        }
    }
}

/**
 * Parse BoundsConfig from JSON
 */
static void parseBoundsConfig(JsonObjectConst json, BoundsConfig& bounds) {
    if (json.containsKey("min")) {
        bounds.min = json["min"] | bounds.min;
    }
    if (json.containsKey("max")) {
        bounds.max = json["max"] | bounds.max;
    }
}

/**
 * Parse a single DeadzoneAxisConfig from JSON
 */
static DeadzoneAxisConfig parseAxisConfig(JsonObjectConst axisJson) {
    DeadzoneAxisConfig config;

    // Parse mode (required, defaults to "adaptive")
    const char* modeStr = axisJson["mode"] | "adaptive";
    config.mode = DeadzoneAxisConfig::stringToMode(modeStr);

    // Parse transition_ms (optional, default 0)
    if (axisJson.containsKey("transition_ms")) {
        config.transition_ms = axisJson["transition_ms"] | 0;
        // Constrain to valid range
        config.transition_ms = constrain(config.transition_ms, 0, 60000);
    }

    // Parse static configuration
    if (axisJson.containsKey("static")) {
        JsonObjectConst staticJson = axisJson["static"];
        if (staticJson.containsKey("size_deg")) {
            JsonVariantConst sizeDegJson = staticJson["size_deg"];
            parseTransitionValue(sizeDegJson, config.static_config.size_deg);

            // Constrain values
            config.static_config.size_deg.init = constrain(config.static_config.size_deg.init, 0.1f, 25.0f);
            config.static_config.size_deg.target = constrain(config.static_config.size_deg.target, 0.1f, 25.0f);
        }
    }

    // Parse adaptive configuration
    if (axisJson.containsKey("adaptive")) {
        JsonObjectConst adaptiveJson = axisJson["adaptive"];

        // Parse init_size_deg
        if (adaptiveJson.containsKey("init_size_deg")) {
            config.adaptive_config.init_size_deg = adaptiveJson["init_size_deg"] | config.adaptive_config.init_size_deg;
            config.adaptive_config.init_size_deg = constrain(config.adaptive_config.init_size_deg, 0.1f, 25.0f);
        }

        // Parse sd_factor transition
        if (adaptiveJson.containsKey("sd_factor")) {
            JsonVariantConst sdFactorJson = adaptiveJson["sd_factor"];
            parseTransitionValue(sdFactorJson, config.adaptive_config.sd_factor);

            // Constrain values
            config.adaptive_config.sd_factor.init = constrain(config.adaptive_config.sd_factor.init, 0.3f, 5.0f);
            config.adaptive_config.sd_factor.target = constrain(config.adaptive_config.sd_factor.target, 0.3f, 5.0f);
        }

        // Parse ema_tc_ms transition
        if (adaptiveJson.containsKey("ema_tc_ms")) {
            JsonVariantConst emaTcJson = adaptiveJson["ema_tc_ms"];
            parseTransitionValue(emaTcJson, config.adaptive_config.ema_tc_ms);

            // Constrain values
            config.adaptive_config.ema_tc_ms.init = constrain(config.adaptive_config.ema_tc_ms.init, 10.0f, 60000.0f);
            config.adaptive_config.ema_tc_ms.target = constrain(config.adaptive_config.ema_tc_ms.target, 10.0f, 60000.0f);
        }

        // Parse size_bounds_deg
        if (adaptiveJson.containsKey("size_bounds_deg")) {
            JsonObjectConst boundsJson = adaptiveJson["size_bounds_deg"];
            parseBoundsConfig(boundsJson, config.adaptive_config.size_bounds_deg);

            // Constrain and validate bounds
            config.adaptive_config.size_bounds_deg.min = constrain(config.adaptive_config.size_bounds_deg.min, 0.1f, 25.0f);
            config.adaptive_config.size_bounds_deg.max = constrain(config.adaptive_config.size_bounds_deg.max, 0.1f, 25.0f);

            // Ensure min < max
            if (config.adaptive_config.size_bounds_deg.min > config.adaptive_config.size_bounds_deg.max) {
                float temp = config.adaptive_config.size_bounds_deg.min;
                config.adaptive_config.size_bounds_deg.min = config.adaptive_config.size_bounds_deg.max;
                config.adaptive_config.size_bounds_deg.max = temp;
            }
        }
    }

    return config;
}

/**
 * Serialize a single axis configuration to JSON
 */
static void serializeAxisConfig(JsonObject& axisJson, const DeadzoneAxisConfig& axis) {
    axisJson["mode"] = DeadzoneAxisConfig::modeToString(axis.mode);
    axisJson["transition_ms"] = axis.transition_ms;

    if (axis.mode == DeadzoneAxisConfig::Mode::STATIC) {
        JsonObject staticJson = axisJson.createNestedObject("static");
        JsonObject sizeDegJson = staticJson.createNestedObject("size_deg");
        sizeDegJson["init"] = axis.static_config.size_deg.init;
        sizeDegJson["target"] = axis.static_config.size_deg.target;
    } else {
        JsonObject adaptiveJson = axisJson.createNestedObject("adaptive");
        adaptiveJson["init_size_deg"] = axis.adaptive_config.init_size_deg;

        JsonObject sdFactorJson = adaptiveJson.createNestedObject("sd_factor");
        sdFactorJson["init"] = axis.adaptive_config.sd_factor.init;
        sdFactorJson["target"] = axis.adaptive_config.sd_factor.target;

        JsonObject emaTcJson = adaptiveJson.createNestedObject("ema_tc_ms");
        emaTcJson["init"] = axis.adaptive_config.ema_tc_ms.init;
        emaTcJson["target"] = axis.adaptive_config.ema_tc_ms.target;

        JsonObject boundsJson = adaptiveJson.createNestedObject("size_bounds_deg");
        boundsJson["min"] = axis.adaptive_config.size_bounds_deg.min;
        boundsJson["max"] = axis.adaptive_config.size_bounds_deg.max;
    }
}

// Helper to check if axis name is in apply_to array
static bool axisInApplyTo(const char* axis, const String* applyTo, size_t count) {
    // Empty array means apply to all axes
    if (count == 0) return true;

    for (size_t i = 0; i < count; i++) {
        if (strcasecmp(applyTo[i].c_str(), axis) == 0) return true;
    }
    return false;
}

// DeadzoneConfig methods

bool DeadzoneConfig::parseFromJson(const JsonObjectConst& json) {
    // ERROR DETECTION: Check for very old format fields and reject with clear error
    if (json.containsKey("strategy")) {
        LOGF_ERROR_CONFIG("Invalid deadzone config: Old format detected (uses 'strategy' field). Use 'mode' instead.");
        return false;
    }

    if (json.containsKey("warmup_ms")) {
        LOGF_ERROR_CONFIG("Invalid deadzone config: Old format detected (uses 'warmup_ms' field). Use 'transition_ms' instead.");
        return false;
    }

    if (json.containsKey("response_time_sec") || json.containsKey("response_time")) {
        LOGF_ERROR_CONFIG("Invalid deadzone config: Old format detected (uses 'response_time' field). This field is deprecated.");
        return false;
    }

    // Parse shape (default: rect)
    const char* shapeStr = json["shape"] | "rect";

    // ERROR DETECTION: Reject SQUARE and CIRCLE shapes
    if (strcasecmp(shapeStr, "square") == 0 || strcasecmp(shapeStr, "circle") == 0) {
        LOGF_ERROR_CONFIG("Invalid deadzone shape '%s'. Only 'rect' and 'ellipse' are supported.", shapeStr);
        return false;
    }

    shape = stringToDeadzoneShape(shapeStr);

    // Parse variance_tracking (default: per_segment)
    const char* trackingStr = json["variance_tracking"] | "per_segment";
    variance_tracking = stringToVarianceTracking(trackingStr);

    // Check which config blocks are present
    bool hasRoll = json.containsKey("roll") && !json["roll"].isNull();
    bool hasShared = json.containsKey("shared") && !json["shared"].isNull();
    bool hasPitch = json.containsKey("pitch") && !json["pitch"].isNull();
    bool hasYaw = json.containsKey("yaw") && !json["yaw"].isNull();

    // Note: Roll-only config (without shared/pitch/yaw) is now valid.
    // It means only roll axis has deadzone, pitch and yaw pass through unchanged.

    // Initialize all axes as disabled
    pitch_enabled = false;
    roll_enabled = false;
    yaw_enabled = false;

    // Parse shared config if present
    DeadzoneAxisConfig sharedConfig;
    String applyToAxes[3];  // Max 3 axes
    size_t applyToCount = 0;

    if (hasShared) {
        JsonObjectConst sharedJson = json["shared"];
        sharedConfig = parseAxisConfig(sharedJson);

        // Parse apply_to array (defaults to all three if omitted)
        if (sharedJson.containsKey("apply_to")) {
            JsonArrayConst arr = sharedJson["apply_to"];
            for (JsonVariantConst v : arr) {
                if (applyToCount < 3) {
                    String axisName = v.as<const char*>();
                    // Validate axis name
                    if (strcasecmp(axisName.c_str(), "pitch") == 0 ||
                        strcasecmp(axisName.c_str(), "roll") == 0 ||
                        strcasecmp(axisName.c_str(), "yaw") == 0) {
                        applyToAxes[applyToCount++] = axisName;
                    } else {
                        LOGF_ERROR_CONFIG("Invalid axis name in apply_to: '%s'. Valid: pitch, roll, yaw.", axisName.c_str());
                    }
                }
            }
        }
        // Note: if apply_to is omitted, applyToCount stays 0 which means "apply to all"
    }

    // Resolve PITCH configuration
    // Priority: explicit pitch > shared (if pitch in apply_to) > disabled
    if (hasPitch) {
        JsonObjectConst pitchJson = json["pitch"];
        pitch = parseAxisConfig(pitchJson);
        pitch_enabled = true;
    } else if (hasShared && axisInApplyTo("pitch", applyToAxes, applyToCount)) {
        pitch = sharedConfig;
        pitch_enabled = true;
    }
    // else: pitch_enabled stays false (disabled)

    // Resolve ROLL configuration
    if (hasRoll) {
        JsonObjectConst rollJson = json["roll"];
        roll = parseAxisConfig(rollJson);
        roll_enabled = true;
    } else if (hasShared && axisInApplyTo("roll", applyToAxes, applyToCount)) {
        roll = sharedConfig;
        roll_enabled = true;
    }
    // else: roll_enabled stays false (disabled)

    // Resolve YAW configuration
    if (hasYaw) {
        JsonObjectConst yawJson = json["yaw"];
        yaw = parseAxisConfig(yawJson);
        yaw_enabled = true;
    } else if (hasShared && axisInApplyTo("yaw", applyToAxes, applyToCount)) {
        yaw = sharedConfig;
        yaw_enabled = true;
    }
    // else: yaw_enabled stays false (disabled)

    // Log configuration summary
    if (!hasAnyAxisEnabled()) {
        LOG_WARNING_CONFIG("Deadzone config has no enabled axes. Deadzone will have no effect.");
    }

    return true;
}

void DeadzoneConfig::serializeToJson(JsonObject& json) const {
    // Top-level fields
    json["shape"] = deadzoneShapeToString(shape);
    json["variance_tracking"] = varianceTrackingToString(variance_tracking);

    // Serialize each enabled axis
    if (pitch_enabled) {
        JsonObject pitchJson = json.createNestedObject("pitch");
        pitchJson["enabled"] = true;
        serializeAxisConfig(pitchJson, pitch);
    } else {
        json["pitch"] = (const char*)nullptr;  // null indicates disabled
    }

    if (roll_enabled) {
        JsonObject rollJson = json.createNestedObject("roll");
        rollJson["enabled"] = true;
        serializeAxisConfig(rollJson, roll);
    } else {
        json["roll"] = (const char*)nullptr;
    }

    if (yaw_enabled) {
        JsonObject yawJson = json.createNestedObject("yaw");
        yawJson["enabled"] = true;
        serializeAxisConfig(yawJson, yaw);
    } else {
        json["yaw"] = (const char*)nullptr;
    }
}
