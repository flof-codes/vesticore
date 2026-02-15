#ifndef TACTILE_FEEDBACK_H
#define TACTILE_FEEDBACK_H

#include "../compat/ArduinoCompat.h"
#include <atomic>
#include "../config/config.h"
#include "../system/Logger.h"
#include "../system/PinConfig.h"
#include "../types/OrientationTypes.h"
#include "../config/HapticConfig.h"
#include "../types/IConfigState.h"

/**
 * @brief Double-buffered config for lock-free hot path access
 *
 * Contains the haptic configuration needed by update() for the 4kHz feedback loop.
 * Writer updates inactive buffer, then atomically swaps index.
 * Reader always gets a complete, consistent snapshot.
 */
struct TactileConfigBuffer {
    HapticMode mode;
    HapticAxis input;
    bool invert;
    float saturation_deg;
    float max_intensity;

    // Precomputed for hot path
    uint8_t max_duty;  // max_intensity * PWM_MAX_DUTY

    TactileConfigBuffer()
        : mode(HapticMode::BINARY),
          input(HapticAxis::ROLL),
          invert(false),
          saturation_deg(15.0f),
          max_intensity(0.0f),
          max_duty(0) {}
};

/**
 * TactileFeedback - PWM-controlled tactile feedback using 2 vibration motors
 *
 * This class provides configurable tactile feedback using PWM to control
 * left and right vibration motors based on orientation input.
 *
 * Features:
 * - PWM intensity control (20kHz, 8-bit resolution)
 * - Configurable input axis (pitch, roll, yaw)
 * - Linear mode: intensity scales with angle up to saturation point
 * - Binary mode: on/off when outside deadzone
 * - Efficient state tracking (only updates GPIO when changed)
 */
class TactileFeedback : public IConfigState<HapticConfig> {
public:
    // GPIO pin definitions from PinConfig.h
    static constexpr uint8_t GPIO_LEFT = PIN_TACTILE_LEFT;   // Left vibration motor
    static constexpr uint8_t GPIO_RIGHT = PIN_TACTILE_RIGHT; // Right vibration motor

    // PWM configuration
    static constexpr uint8_t PWM_CHANNEL_LEFT = 2;   // LEDC channel for left motor
    static constexpr uint8_t PWM_CHANNEL_RIGHT = 3;  // LEDC channel for right motor
    static constexpr uint32_t PWM_FREQUENCY = 20000; // 20kHz (inaudible)
    static constexpr uint8_t PWM_RESOLUTION = 8;     // 8-bit (0-255)
    static constexpr uint8_t PWM_MAX_DUTY = 255;

    /**
     * Constructor
     */
    TactileFeedback();

    /**
     * Initialize PWM channels and GPIO pins
     */
    void begin();

    /**
     * Apply haptic configuration
     * Pass nullptr to disable haptic feedback
     * @param config Pointer to haptic configuration, or nullptr to disable
     */
    void applyConfig(const HapticConfig* config) override;

    /**
     * Update tactile feedback based on orientation
     * Uses configured axis for feedback
     * @param pitch Current pitch angle in degrees
     * @param roll Current roll angle in degrees
     * @param yaw Current yaw angle in degrees (optional)
     */
    void update(float pitch, float roll, float yaw = 0.0f);

    /**
     * Update tactile feedback based on orientation data
     * @param orientation Current orientation data
     */
    void update(const OrientationData& orientation);

    /**
     * Check if feedback is enabled (max_intensity > 0)
     * @return True if enabled
     */
    bool isEnabled() const override { return _config.max_intensity > 0.0f; }

    /**
     * Get current haptic configuration
     * @return Current configuration
     */
    const HapticConfig& getCurrentConfig() const { return _config; }

    /**
     * Clear all PWM outputs
     */
    void clearAllOutputs();

    /**
     * Get current motor duty cycles for debugging
     * @param leftDuty Reference to store left motor duty cycle (0-255)
     * @param rightDuty Reference to store right motor duty cycle (0-255)
     */
    void getMotorStates(uint8_t& leftDuty, uint8_t& rightDuty) const {
        leftDuty = _leftDuty;
        rightDuty = _rightDuty;
    }

private:
    // Double-buffered config for lock-free hot path access
    // Writer updates inactive buffer, then atomically swaps index
    TactileConfigBuffer _configBuffers[2];
    std::atomic<uint8_t> _activeConfigIndex{0};

    // State tracking (duty cycle 0-255)
    uint8_t _leftDuty;
    uint8_t _rightDuty;

    // Configuration (authoritative state for non-hot-path access)
    HapticConfig _config;
    bool _initialized;

    // Threshold for activation (post-deadzone, very small to detect any movement)
    static constexpr float ACTIVATION_THRESHOLD = 0.01f;

    // Logger reference
    Logger& _logger = Logger::getInstance();

    /**
     * Initialize PWM channels using ESP32 LEDC
     */
    void initializePWM();
};

#endif // TACTILE_FEEDBACK_H
