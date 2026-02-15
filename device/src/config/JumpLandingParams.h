#ifndef JUMP_LANDING_PARAMS_H
#define JUMP_LANDING_PARAMS_H

#if defined(UNIT_TEST_BUILD) && !defined(ARDUINO)
#include "../../test/mocks/ArduinoMock.h"
#else
#include "../compat/ArduinoCompat.h"
#endif

#include <ArduinoJson.h>
#include "IConfig.h"

/**
 * @file JumpLandingParams.h
 * @brief Parameters for jump landing detection end events
 *
 * Implements jump landing configuration from device-config-reference.md
 * with support for:
 * - Push-off detection threshold
 * - Airborne detection threshold
 * - Landing detection threshold
 * - Minimum phase durations
 */

/**
 * @brief Parameters for jump landing detection end events
 */
struct JumpLandingParams : public IConfig {
    float pushOffThreshold = 1.8f;          // G-force threshold for push-off detection (>1.8g typical)
    float airborneThreshold = 0.8f;         // G-force threshold for airborne detection (<0.8g typical)
    float landingThreshold = 2.2f;          // G-force threshold for landing detection (>2.2g typical)
    uint32_t minPushOffDuration = 30;       // Minimum push-off phase duration (ms)
    uint32_t minFlightTime = 200;           // Minimum airborne time before landing (ms)

    /**
     * Validate jump landing parameters
     * @return true if all parameters are within valid ranges
     */
    bool isValid() const override;

    /**
     * Parse jump landing parameters from JSON
     * @param json JSON object containing jump landing parameters
     * @return true if parsing succeeded and parameters are valid
     */
    bool parseFromJson(const JsonObjectConst& json) override;

    /**
     * Serialize jump landing parameters to JSON
     * @param json JSON object to write into
     */
    void serializeToJson(JsonObject& json) const override;
};

#endif // JUMP_LANDING_PARAMS_H
