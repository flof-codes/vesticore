#include "HomeConfig.h"
#include "../system/Logger.h"

/**
 * @file HomeConfig.cpp
 * @brief Implementation of HomeConfig JSON parsing and serialization
 */

bool HomeConfig::parseFromJson(const JsonObjectConst& json) {
    // Parse individual fields with validation (optional - keeps defaults if not provided)
    if (json.containsKey("homing_contribution_norm")) {
        float parsed = json["homing_contribution_norm"].as<float>();
        if (parsed >= 0.0f && parsed <= 1.0f) {
            homing_contribution_norm = parsed;
        } else {
            LOGF_ERROR_CONFIG("Invalid home.homing_contribution_norm (%.2f), valid range: 0-1, using default (1.0)", parsed);
            homing_contribution_norm = 1.0f;
        }
    }
    if (json.containsKey("baseline_contribution_norm")) {
        float parsed = json["baseline_contribution_norm"].as<float>();
        if (parsed >= 0.0f && parsed <= 1.0f) {
            baseline_contribution_norm = parsed;
        } else {
            LOGF_ERROR_CONFIG("Invalid home.baseline_contribution_norm (%.2f), valid range: 0-1, using default (0.0)", parsed);
            baseline_contribution_norm = 0.0f;
        }
    }
    if (json.containsKey("adaptation_mode")) {
        String mode = json["adaptation_mode"].as<const char*>();
        adaptation_mode = parseAdaptationMode(mode);
    }
    if (json.containsKey("ema_tc_ms")) {
        uint32_t parsed = json["ema_tc_ms"].as<uint32_t>();
        if (parsed >= 5000 && parsed <= 1000000) {
            ema_tc_ms = parsed;
        } else {
            LOGF_ERROR_CONFIG("Invalid home.ema_tc_ms (%u), valid range: 5000-1000000, using default (100000)", parsed);
            ema_tc_ms = 100000;
        }
    }

    // Config is always valid after parsing with fallbacks
    return true;
}

void HomeConfig::serializeToJson(JsonObject& json) const {
    json["homing_contribution_norm"] = homing_contribution_norm;
    json["baseline_contribution_norm"] = baseline_contribution_norm;
    json["adaptation_mode"] = adaptationModeToString(adaptation_mode);
    json["ema_tc_ms"] = ema_tc_ms;
}

HomeAdaptationMode HomeConfig::parseAdaptationMode(const String& mode) {
    if (mode == "avg") return HomeAdaptationMode::AVG;
    return HomeAdaptationMode::EMA;  // Default
}

String HomeConfig::adaptationModeToString(HomeAdaptationMode mode) {
    return (mode == HomeAdaptationMode::AVG) ? "avg" : "ema";
}
