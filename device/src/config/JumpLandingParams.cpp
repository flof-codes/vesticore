#include "JumpLandingParams.h"

// JumpLandingParams IConfig implementation
bool JumpLandingParams::isValid() const {
    return pushOffThreshold > 0.0f && pushOffThreshold <= 4.0f
        && airborneThreshold >= 0.0f && airborneThreshold <= 1.0f
        && landingThreshold >= 1.0f && landingThreshold <= 4.0f
        && minPushOffDuration >= 10 && minPushOffDuration <= 100
        && minFlightTime >= 150 && minFlightTime <= 500;
}

bool JumpLandingParams::parseFromJson(const JsonObjectConst& json) {
    // Support old format for backward compatibility
    if (json.containsKey("takeoff_accel_threshold")) {
        // Old format - map to new parameters
        pushOffThreshold = 1.8f;  // Default push-off
        airborneThreshold = json["takeoff_accel_threshold"] | 0.8f;
        landingThreshold = json["landing_accel_threshold"] | 2.2f;
        minPushOffDuration = 30;  // Default 30ms
        minFlightTime = json["airborne_min_time_ms"] | 200;
    } else {
        // New format with all parameters
        if (json.containsKey("push_off_threshold"))
            pushOffThreshold = json["push_off_threshold"].as<float>();
        if (json.containsKey("airborne_threshold"))
            airborneThreshold = json["airborne_threshold"].as<float>();
        if (json.containsKey("landing_threshold"))
            landingThreshold = json["landing_threshold"].as<float>();
        if (json.containsKey("min_push_off_duration"))
            minPushOffDuration = json["min_push_off_duration"].as<uint32_t>();
        if (json.containsKey("min_flight_time"))
            minFlightTime = json["min_flight_time"].as<uint32_t>();
    }

    return isValid();
}

void JumpLandingParams::serializeToJson(JsonObject& json) const {
    json["push_off_threshold"] = pushOffThreshold;
    json["airborne_threshold"] = airborneThreshold;
    json["landing_threshold"] = landingThreshold;
    json["min_push_off_duration"] = minPushOffDuration;
    json["min_flight_time"] = minFlightTime;
}
