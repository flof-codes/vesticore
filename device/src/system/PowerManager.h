#ifndef POWER_MANAGER_H
#define POWER_MANAGER_H

#include "../compat/ArduinoCompat.h"
#include <esp_sleep.h>
#include "../system/PinConfig.h"
#include "../system/Logger.h"

// Forward declaration
class DeviceContext;

/**
 * PowerManager - Orchestrates deep sleep and wake-up verification
 *
 * This class manages the complete power state lifecycle:
 * - Full hardware shutdown before sleep
 * - Wake-up source configuration
 * - Button hold verification after wake-up
 * - Deep sleep entry
 *
 * Deep Sleep Flow:
 * 1. Shutdown all peripherals (audio, IMUs, BLE, tactile)
 * 2. Configure GPIO5 as EXT0 wake source (GPIO5 is RTC GPIO)
 * 3. Enter esp_deep_sleep_start()
 * 4. Device reboots on button press
 *
 * Wake-Up Verification Flow:
 * 1. Check wake-up reason in setup()
 * 2. If woken by button, verify 3-second hold
 * 3. If released early → quickSleep()
 * 4. If held 3 seconds → continue normal boot
 *
 * Usage:
 * ```cpp
 * // In setup()
 * if (esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_EXT0) {
 *     if (!PowerManager::verifyButtonHold()) {
 *         PowerManager::quickSleep();  // Never returns
 *     }
 * }
 *
 * // In loop() when button held 3 seconds
 * PowerManager::enterDeepSleep(&deviceContext);  // Never returns
 * ```
 */
class PowerManager {
public:
    /**
     * Verify that button is held for 3 seconds after wake-up
     * Called during setup() after wake from deep sleep
     * @return True if button held for full 3 seconds, false if released early
     */
    static bool verifyButtonHold();

    /**
     * Enter deep sleep with full hardware shutdown
     * Shuts down all peripherals, configures wake-up, and sleeps
     * NEVER RETURNS - device reboots on wake-up
     * @param context Device context for accessing peripherals (can be nullptr for minimal test)
     */
    static void enterDeepSleep(DeviceContext* context = nullptr);

    /**
     * Quick sleep without full shutdown
     * Used when wake-up verification fails (button released early)
     * NEVER RETURNS - device reboots on wake-up
     */
    static void quickSleep();

    /**
     * Immediate sleep for low battery condition
     * Called very early in setup() before peripherals are initialized
     * Minimal operations - no logging, no peripheral shutdown
     * NEVER RETURNS - device reboots on wake-up
     */
    static void lowBatterySleep();

    /**
     * Reset idle timer - called on exercise/calibration start
     */
    static void resetIdleTimer();

    /**
     * Check if idle timeout has expired
     * @return True if device has been idle for IDLE_TIMEOUT_MS
     */
    static bool isIdleTimeoutExpired();

private:
    // Hardware configuration
    static constexpr gpio_num_t WAKE_BUTTON_PIN = static_cast<gpio_num_t>(PIN_DEEP_SLEEP);
    static constexpr uint32_t HOLD_VERIFICATION_TIME_MS = 3000;  // 3 seconds
    static constexpr uint32_t VERIFICATION_CHECK_INTERVAL_MS = 100;  // Check every 100ms

    // Idle timeout tracking
    static uint32_t lastActivityTime_;

    /**
     * Shutdown all hardware peripherals
     * @param context Device context for accessing peripherals
     */
    static void shutdownPeripherals(DeviceContext* context);

    /**
     * Configure wake-up source for button press
     */
    static void configureWakeup();
};

#endif // POWER_MANAGER_H