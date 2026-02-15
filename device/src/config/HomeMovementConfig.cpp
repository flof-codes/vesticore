#include "HomeMovementConfig.h"
#include "../system/Logger.h"

// HomeMovementConfig implementation

bool HomeMovementConfig::isValid() const {
    if (path.empty()) return true;  // Disabled is valid

    // Validate time ordering (must be strictly increasing for multi-point paths)
    for (size_t i = 1; i < path.size(); i++) {
        if (path[i].time_ms <= path[i-1].time_ms) {
            return false;  // Times must increase
        }
    }

    // Validate all points
    for (const auto& point : path) {
        if (!point.isValid()) return false;
    }

    // Note: We intentionally do NOT validate period_ms vs path duration.
    // If period_ms < path.back().time_ms, the path wraps via modulo and
    // later waypoints are unreachable. This is documented behavior.

    return true;
}

bool HomeMovementConfig::parseFromJson(const JsonObjectConst& json) {
    // Reset to defaults (disabled)
    period_ms = 0;
    path.clear();

    // Parse period_ms (optional - if absent, defaults to 0 for one-shot mode)
    if (json.containsKey("period_ms")) {
        // Explicit 0 or omission -> one-shot mode
        period_ms = json["period_ms"].as<uint32_t>();
    }

    // Parse path array (optional, defaults to empty = disabled)
    if (!json.containsKey("path")) {
        // Path not specified - home movement disabled (valid config)
        return true;
    }

    JsonArrayConst pathArray = json["path"];
    if (pathArray.size() == 0) {
        // Empty path - home movement disabled (valid config)
        return true;
    }

    // Parse each path point
    uint32_t lastTime = 0;

    for (JsonVariantConst pointVariant : pathArray) {
        if (!pointVariant.is<JsonObjectConst>()) {
            LOG_ERROR_CONFIG("Invalid home_movement path point format");
            return false;
        }

        JsonObjectConst point = pointVariant.as<JsonObjectConst>();

        // Parse required fields
        if (!point.containsKey("time_ms") || !point.containsKey("roll_deg") ||
            !point.containsKey("pitch_deg")) {
            LOG_ERROR_CONFIG("Invalid home_movement path point: missing required fields (time_ms, roll_deg, pitch_deg)");
            return false;
        }

        uint32_t timeMs = point["time_ms"].as<uint32_t>();
        float rollDeg = point["roll_deg"].as<float>();
        float pitchDeg = point["pitch_deg"].as<float>();
        float yawDeg = point["yaw_deg"] | 0.0f;  // Optional, defaults to 0

        // Validate time ordering (must be strictly increasing)
        if (path.size() > 0 && timeMs <= lastTime) {
            LOG_ERROR_CONFIG("Invalid home_movement: path points must be in strictly increasing time order");
            return false;
        }

        // Validate angle ranges (-45 to 45 degrees)
        if (rollDeg < -45.0f || rollDeg > 45.0f ||
            pitchDeg < -45.0f || pitchDeg > 45.0f ||
            yawDeg < -45.0f || yawDeg > 45.0f) {
            LOG_ERROR_CONFIG("Invalid home_movement: path point angles must be in range [-45, 45] degrees");
            return false;
        }

        path.push_back(PathPoint(timeMs, rollDeg, pitchDeg, yawDeg));
        lastTime = timeMs;
    }

    // Final validation
    if (!isValid()) {
        LOG_ERROR_CONFIG("Invalid home_movement config: validation failed");
        path.clear();
        period_ms = 0;
        return false;
    }

    LOGF_INFO_CONFIG("Home movement configured: %d points, period=%dms",
                     path.size(), period_ms);
    return true;
}

void HomeMovementConfig::serializeToJson(JsonObject& json) const {
    // Only serialize period_ms when > 0 (omit for one-shot mode)
    if (period_ms > 0) {
        json["period_ms"] = period_ms;
    }

    JsonArray pathArray = json.createNestedArray("path");
    for (const auto& point : path) {
        JsonObject pointJson = pathArray.createNestedObject();
        pointJson["time_ms"] = point.time_ms;
        pointJson["roll_deg"] = point.roll_deg;
        pointJson["pitch_deg"] = point.pitch_deg;
        // Only serialize yaw if non-zero (optional field)
        if (point.yaw_deg != 0.0f) {
            pointJson["yaw_deg"] = point.yaw_deg;
        }
    }
}
