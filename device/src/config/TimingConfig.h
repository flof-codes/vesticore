#ifndef TIMING_CONFIG_H
#define TIMING_CONFIG_H

#if defined(UNIT_TEST_BUILD) && !defined(ARDUINO)
#include "../../test/mocks/ArduinoMock.h"
#else
#include "../compat/ArduinoCompat.h"
#endif

#include <ArduinoJson.h>
#include "IConfig.h"

/**
 * @file TimingConfig.h
 * @brief Timing configuration for IMU sampling, output rates, and change thresholds
 *
 * Implements timing configuration from device-config-reference.md
 * with support for:
 * - IMU sampling rate configuration
 * - Orientation output rate control
 * - Home position and deadzone output rates
 * - Change thresholds for home and deadzone updates
 * - BLE live streaming frequency
 */

/**
 * @brief Timing configuration for IMU sampling, output rates, and change thresholds
 */
class TimingConfig : public IConfig {
public:
    uint16_t imu_sampling_hz;              // IMU data acquisition frequency (100-3840 Hz)
    uint16_t orientation_output_hz;        // Orientation data output rate for streaming (10-500 Hz)
    uint16_t home_max_output_hz;           // Maximum home position data output rate (1-100 Hz)
    float home_change_threshold_deg;       // Minimum change to trigger home position update (0.01-5.0 deg)
    uint16_t deadzone_max_output_hz;       // Maximum deadzone data output rate (1-100 Hz)
    float deadzone_change_threshold_deg;   // Minimum change to trigger deadzone update (0.01-5.0 deg)
    uint16_t ble_live_frequency_hz;        // BLE live streaming frequency (1-200 Hz)

    // Default constructor with default values
    TimingConfig()
        : imu_sampling_hz(3840),
          orientation_output_hz(100),
          home_max_output_hz(10),
          home_change_threshold_deg(0.1f),
          deadzone_max_output_hz(10),
          deadzone_change_threshold_deg(0.1f),
          ble_live_frequency_hz(100) {}

    /**
     * Validate complete configuration
     * @return true if all parameters are valid
     */
    bool isValid() const override {
        return imu_sampling_hz >= 100 && imu_sampling_hz <= 3840
            && orientation_output_hz >= 10 && orientation_output_hz <= 500
            && home_max_output_hz >= 1 && home_max_output_hz <= 100
            && home_change_threshold_deg >= 0.01f && home_change_threshold_deg <= 5.0f
            && deadzone_max_output_hz >= 1 && deadzone_max_output_hz <= 100
            && deadzone_change_threshold_deg >= 0.01f && deadzone_change_threshold_deg <= 5.0f
            && ble_live_frequency_hz >= 1 && ble_live_frequency_hz <= 200
            && imu_sampling_hz >= orientation_output_hz  // Input must be >= output for downsampling
            && ble_live_frequency_hz <= imu_sampling_hz;  // BLE live must be <= IMU sampling rate
    }

    /**
     * Parse timing configuration from JSON
     * @param json JSON object containing timing configuration
     * @return true if parsing succeeded
     */
    bool parseFromJson(const JsonObjectConst& json) override;

    /**
     * Serialize timing configuration to JSON
     * @param json JSON object to write into
     */
    void serializeToJson(JsonObject& json) const override;
};

#endif // TIMING_CONFIG_H
