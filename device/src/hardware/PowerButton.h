#ifndef POWER_BUTTON_H
#define POWER_BUTTON_H

#include "../compat/ArduinoCompat.h"
#include "../system/PinConfig.h"
#include "../system/Logger.h"

/**
 * PowerButton - Debounced button handler with 3-second hold detection
 *
 * This class provides robust button handling for the power button with:
 * - 50ms debounce time for stable reading
 * - 3-second hold detection for power toggle
 * - Non-blocking implementation using millis()
 * - One-shot trigger (returns true once per hold)
 *
 * Hardware Configuration:
 * - Button Pin: GPIO43 (PIN_DEEP_SLEEP)
 * - Pull-up: Internal pull-up enabled
 * - Active: LOW (button pressed = LOW, released = HIGH)
 *
 * State Machine:
 * IDLE → PRESSED (on debounced press) → HELD_3S (after 3 seconds)
 * HELD_3S → IDLE (on release)
 *
 * Usage:
 * ```cpp
 * PowerButton powerButton;
 * powerButton.begin();
 *
 * void loop() {
 *     powerButton.update();
 *     if (powerButton.isHeld3Seconds()) {
 *         // Trigger power action (happens once)
 *         enterDeepSleep();
 *     }
 * }
 * ```
 */
class PowerButton {
public:
    /**
     * Constructor
     */
    PowerButton();

    /**
     * Initialize the power button
     * Configures GPIO with internal pull-up
     */
    void begin();

    /**
     * Update button state
     * Must be called regularly from main loop
     * Handles debouncing and timing
     */
    void update();

    /**
     * Check if button is currently pressed (debounced)
     * @return True if button is pressed and stable
     */
    bool isPressedStable() const { return _stableState; }

    /**
     * Check if button has been held for 3 seconds
     * Returns true ONCE when 3-second threshold is crossed
     * Resets on button release
     * @return True once when button held for 3 seconds
     */
    bool isHeld3Seconds();

    /**
     * Get current press duration in milliseconds
     * @return Duration button has been held (0 if not pressed)
     */
    uint32_t getPressDuration() const;

private:
    // Button state machine
    enum class State {
        IDLE,           // Button not pressed
        DEBOUNCING,     // Waiting for debounce period
        PRESSED,        // Button pressed and stable
        HELD_3S         // Button held for 3 seconds
    };

    // Hardware configuration
    static constexpr uint8_t BUTTON_PIN = PIN_DEEP_SLEEP;
    static constexpr uint32_t DEBOUNCE_TIME_MS = 50;
    static constexpr uint32_t HOLD_TIME_MS = 3000;  // 3 seconds
    static constexpr bool ACTIVE_LOW = true;  // Button pressed = LOW

    // State variables
    State _state;
    bool _stableState;         // Debounced button state (true = pressed)
    bool _rawState;            // Current raw GPIO reading
    bool _hold3sTriggered;     // True if 3s event has been triggered

    // Timing
    uint32_t _lastChangeTime;  // Time of last state change
    uint32_t _pressStartTime;  // Time when stable press was detected

    // Initialization
    bool _initialized;

    // Logger reference
    Logger& _logger = Logger::getInstance();

    /**
     * Read current button state from GPIO
     * @return True if button is pressed (handles active-low)
     */
    bool readButtonRaw();

    /**
     * Update state machine based on current conditions
     */
    void updateStateMachine();
};

#endif // POWER_BUTTON_H