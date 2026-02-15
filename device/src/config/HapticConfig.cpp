#include "HapticConfig.h"

const char* HapticConfig::modeToString(HapticMode mode) {
    switch (mode) {
        case HapticMode::BINARY: return "binary";
        case HapticMode::LINEAR: return "linear";
        default: return "binary";
    }
}

HapticMode HapticConfig::stringToMode(const String& str) {
    if (str == "linear") return HapticMode::LINEAR;
    return HapticMode::BINARY;  // Default
}

const char* HapticConfig::axisToString(HapticAxis axis) {
    switch (axis) {
        case HapticAxis::PITCH: return "pitch";
        case HapticAxis::ROLL: return "roll";
        case HapticAxis::YAW: return "yaw";
        default: return "roll";
    }
}

HapticAxis HapticConfig::stringToAxis(const String& str) {
    if (str == "pitch") return HapticAxis::PITCH;
    if (str == "yaw") return HapticAxis::YAW;
    return HapticAxis::ROLL;  // Default
}

bool HapticConfig::parseFromJson(const JsonObjectConst& json) {
    // Parse mode (default to binary)
    if (json.containsKey("mode")) {
        mode = stringToMode(json["mode"].as<const char*>());
    }

    // Parse input axis (flattened - just the axis string)
    if (json.containsKey("input")) {
        input = stringToAxis(json["input"].as<const char*>());
    }

    // Parse invert flag (top-level)
    invert = json["invert"] | false;

    // Parse saturation_deg (default 15.0, only used in linear mode)
    saturation_deg = json["saturation_deg"] | 15.0f;

    // Parse max_intensity (default 1.0)
    max_intensity = json["max_intensity"] | 1.0f;

    return isValid();
}

void HapticConfig::serializeToJson(JsonObject& json) const {
    json["mode"] = modeToString(mode);
    json["input"] = axisToString(input);
    if (invert) {
        json["invert"] = true;
    }
    if (mode == HapticMode::LINEAR) {
        json["saturation_deg"] = saturation_deg;
    }
    json["max_intensity"] = max_intensity;
}
