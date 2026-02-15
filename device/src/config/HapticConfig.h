#ifndef HAPTIC_CONFIG_H
#define HAPTIC_CONFIG_H

#if defined(UNIT_TEST_BUILD) && !defined(ARDUINO)
#include "../../test/mocks/ArduinoMock.h"
#else
#include "../compat/ArduinoCompat.h"
#endif
#include <ArduinoJson.h>
#include "IConfig.h"

/**
 * Haptic feedback mode
 */
enum class HapticMode {
    BINARY,     // On/off at max_intensity when outside deadzone (default)
    LINEAR      // Proportional PWM output based on angle
};

/**
 * Axis selection for haptic input
 */
enum class HapticAxis {
    PITCH,
    ROLL,
    YAW
};

/**
 * Complete haptic feedback configuration
 *
 * Binary mode: On at max_intensity when outside deadzone, ignores saturation_deg (default)
 * Linear mode: intensity = clamp(|angle| / saturation_deg, 0, 1) * max_intensity
 */
struct HapticConfig : public IConfig {
    HapticMode mode = HapticMode::BINARY;
    HapticAxis input = HapticAxis::ROLL;  // Source axis for haptic feedback
    bool invert = false;                   // Invert axis direction
    float saturation_deg = 15.0f;          // Angle at which output reaches max (1.0-45.0, linear mode only)
    float max_intensity = 1.0f;            // Maximum motor intensity (0.0-1.0)

    HapticConfig() = default;

    HapticConfig(HapticMode m, HapticAxis inp, bool inv, float sat, float maxInt)
        : mode(m), input(inp), invert(inv), saturation_deg(sat), max_intensity(maxInt) {}

    /**
     * Validate configuration parameters
     */
    bool isValid() const override {
        return saturation_deg >= 1.0f && saturation_deg <= 45.0f &&
               max_intensity >= 0.0f && max_intensity <= 1.0f;
    }

    /**
     * Convert HapticMode to string for JSON/logging
     */
    static const char* modeToString(HapticMode mode);

    /**
     * Parse HapticMode from string
     */
    static HapticMode stringToMode(const String& str);

    /**
     * Convert HapticAxis to string for JSON/logging
     */
    static const char* axisToString(HapticAxis axis);

    /**
     * Parse HapticAxis from string
     */
    static HapticAxis stringToAxis(const String& str);

    /**
     * Parse haptic configuration from JSON
     * @param json JSON object containing haptic configuration
     * @return true if parsing succeeded and config is valid
     */
    bool parseFromJson(const JsonObjectConst& json) override;

    /**
     * Serialize haptic configuration to JSON
     * @param json JSON object to write into
     */
    void serializeToJson(JsonObject& json) const override;
};

#endif // HAPTIC_CONFIG_H
