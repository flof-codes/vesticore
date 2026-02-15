#ifndef HOME_CONFIG_H
#define HOME_CONFIG_H

#if defined(UNIT_TEST_BUILD) && !defined(ARDUINO)
#include "../../test/mocks/ArduinoMock.h"
#else
#include "../compat/ArduinoCompat.h"
#endif

#include <ArduinoJson.h>
#include "IConfig.h"

/**
 * @file HomeConfig.h
 * @brief Home position configuration system
 *
 * Implements home position configuration from device-config-reference.md
 * with support for:
 * - Homing event contribution weighting
 * - Baseline contribution weighting
 * - Adaptation mode selection (EMA or AVG)
 * - EMA time constant configuration
 */

/**
 * @brief Home position adaptation modes
 */
enum class HomeAdaptationMode {
    EMA,  // Exponential Moving Average (continuous adaptation)
    AVG   // Running Average (sample-count based)
};

/**
 * @brief Home position configuration
 *
 * Controls zero-point tracking and baseline blending
 */
class HomeConfig : public IConfig {
public:
    float homing_contribution_norm;      // Weight for homing events [0-1]
    float baseline_contribution_norm;    // Weight for persisted baseline [0-1]
    HomeAdaptationMode adaptation_mode;  // Adaptation mode (EMA or AVG)
    uint32_t ema_tc_ms;                  // EMA time constant in ms [5000-1000000]

    // Default constructor with default values
    HomeConfig()
        : homing_contribution_norm(1.0f),
          baseline_contribution_norm(0.0f),
          adaptation_mode(HomeAdaptationMode::EMA),
          ema_tc_ms(100000) {}

    /**
     * Validate complete configuration
     * @return true if all parameters are valid
     */
    bool isValid() const override {
        return homing_contribution_norm >= 0.0f && homing_contribution_norm <= 1.0f
            && baseline_contribution_norm >= 0.0f && baseline_contribution_norm <= 1.0f
            && ema_tc_ms >= 5000 && ema_tc_ms <= 1000000;
    }

    /**
     * Parse home configuration from JSON
     * @param json JSON object containing home configuration
     * @return true if parsing succeeded
     */
    bool parseFromJson(const JsonObjectConst& json) override;

    /**
     * Serialize home configuration to JSON
     * @param json JSON object to write into
     */
    void serializeToJson(JsonObject& json) const override;

    /**
     * Parse adaptation mode from string
     * @param mode String representation ("ema" or "avg")
     * @return Corresponding HomeAdaptationMode enum value
     */
    static HomeAdaptationMode parseAdaptationMode(const String& mode);

    /**
     * Convert adaptation mode to string
     * @param mode HomeAdaptationMode enum value
     * @return String representation ("ema" or "avg")
     */
    static String adaptationModeToString(HomeAdaptationMode mode);
};

#endif // HOME_CONFIG_H
