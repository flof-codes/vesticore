#include "TimingConfig.h"
#include "../system/Logger.h"

/**
 * @file TimingConfig.cpp
 * @brief Implementation of TimingConfig JSON parsing and serialization
 */

bool TimingConfig::parseFromJson(const JsonObjectConst& json) {
    // Parse individual fields with validation (optional - keeps defaults if not provided)
    if (json.containsKey("imu_sampling_hz")) {
        uint16_t parsed = json["imu_sampling_hz"].as<uint16_t>();
        if (parsed >= 100 && parsed <= 3840) {
            imu_sampling_hz = parsed;
        } else {
            LOGF_ERROR_CONFIG("Invalid timing.imu_sampling_hz (%u), valid range: 100-3840, using default (3840)", parsed);
            imu_sampling_hz = 3840;
        }
    }
    if (json.containsKey("orientation_output_hz")) {
        uint16_t parsed = json["orientation_output_hz"].as<uint16_t>();
        if (parsed >= 10 && parsed <= 500) {
            orientation_output_hz = parsed;
        } else {
            LOGF_ERROR_CONFIG("Invalid timing.orientation_output_hz (%u), valid range: 10-500, using default (100)", parsed);
            orientation_output_hz = 100;
        }
    }
    if (json.containsKey("home_max_output_hz")) {
        uint16_t parsed = json["home_max_output_hz"].as<uint16_t>();
        if (parsed >= 1 && parsed <= 100) {
            home_max_output_hz = parsed;
        } else {
            LOGF_ERROR_CONFIG("Invalid timing.home_max_output_hz (%u), valid range: 1-100, using default (10)", parsed);
            home_max_output_hz = 10;
        }
    }
    if (json.containsKey("home_change_threshold_deg")) {
        float parsed = json["home_change_threshold_deg"].as<float>();
        if (parsed >= 0.01f && parsed <= 5.0f) {
            home_change_threshold_deg = parsed;
        } else {
            LOGF_ERROR_CONFIG("Invalid timing.home_change_threshold_deg (%.2f), valid range: 0.01-5.0, using default (0.1)", parsed);
            home_change_threshold_deg = 0.1f;
        }
    }
    if (json.containsKey("deadzone_max_output_hz")) {
        uint16_t parsed = json["deadzone_max_output_hz"].as<uint16_t>();
        if (parsed >= 1 && parsed <= 100) {
            deadzone_max_output_hz = parsed;
        } else {
            LOGF_ERROR_CONFIG("Invalid timing.deadzone_max_output_hz (%u), valid range: 1-100, using default (10)", parsed);
            deadzone_max_output_hz = 10;
        }
    }
    if (json.containsKey("deadzone_change_threshold_deg")) {
        float parsed = json["deadzone_change_threshold_deg"].as<float>();
        if (parsed >= 0.01f && parsed <= 5.0f) {
            deadzone_change_threshold_deg = parsed;
        } else {
            LOGF_ERROR_CONFIG("Invalid timing.deadzone_change_threshold_deg (%.2f), valid range: 0.01-5.0, using default (0.1)", parsed);
            deadzone_change_threshold_deg = 0.1f;
        }
    }
    if (json.containsKey("ble_live_frequency_hz")) {
        uint16_t parsed = json["ble_live_frequency_hz"].as<uint16_t>();
        if (parsed >= 1 && parsed <= 200) {
            ble_live_frequency_hz = parsed;
        } else {
            LOGF_ERROR_CONFIG("Invalid timing.ble_live_frequency_hz (%u), valid range: 1-200, using default (100)", parsed);
            ble_live_frequency_hz = 100;
        }
    }

    // Cross-field validation (downsampling and BLE constraints)
    if (imu_sampling_hz < orientation_output_hz) {
        LOGF_ERROR_CONFIG("Invalid timing config: imu_sampling_hz (%u) must be >= orientation_output_hz (%u), adjusting",
            imu_sampling_hz, orientation_output_hz);
        orientation_output_hz = imu_sampling_hz;
    }
    if (ble_live_frequency_hz > imu_sampling_hz) {
        LOGF_ERROR_CONFIG("Invalid timing config: ble_live_frequency_hz (%u) must be <= imu_sampling_hz (%u), adjusting",
            ble_live_frequency_hz, imu_sampling_hz);
        ble_live_frequency_hz = imu_sampling_hz;
    }

    // Config is always valid after parsing with fallbacks
    return true;
}

void TimingConfig::serializeToJson(JsonObject& json) const {
    json["imu_sampling_hz"] = imu_sampling_hz;
    json["orientation_output_hz"] = orientation_output_hz;
    json["home_max_output_hz"] = home_max_output_hz;
    json["home_change_threshold_deg"] = home_change_threshold_deg;
    json["deadzone_max_output_hz"] = deadzone_max_output_hz;
    json["deadzone_change_threshold_deg"] = deadzone_change_threshold_deg;
    json["ble_live_frequency_hz"] = ble_live_frequency_hz;
}
