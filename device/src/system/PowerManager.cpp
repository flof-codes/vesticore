#include "PowerManager.h"
#include "DeviceContext.h"
#include "config.h"
#include <driver/rtc_io.h>

// Static member initialization
uint32_t PowerManager::lastActivityTime_ = 0;

bool PowerManager::verifyButtonHold() {
    Logger& logger = Logger::getInstance();
    logger.log(Logger::LogLevel::INFO, "Verifying button hold after wake-up...");

    // Deinitialize RTC GPIO (was used during deep sleep)
    rtc_gpio_deinit(WAKE_BUTTON_PIN);

    // Configure button pin with pull-up for normal GPIO operation
    pinMode(PIN_DEEP_SLEEP, INPUT_PULLUP);

    uint32_t startTime = millis();

    while (millis() - startTime < HOLD_VERIFICATION_TIME_MS) {
        // Read button state (active LOW - pressed = LOW)
        bool buttonPressed = (digitalRead(PIN_DEEP_SLEEP) == LOW);

        if (!buttonPressed) {
            uint32_t heldTime = millis() - startTime;
            logger.printf("Button released after %lu ms - verification failed\n", heldTime);
            return false;
        }

        // Visual feedback every 500ms
        uint32_t elapsed = millis() - startTime;
        if (elapsed % 500 < VERIFICATION_CHECK_INTERVAL_MS) {
            logger.printf("Verifying hold... %lu / %lu ms\n", elapsed, HOLD_VERIFICATION_TIME_MS);
        }

        delay(VERIFICATION_CHECK_INTERVAL_MS);
    }

    logger.log(Logger::LogLevel::INFO, "Button hold verified - boot confirmed!");
    return true;
}

void PowerManager::enterDeepSleep(DeviceContext* context) {
    Logger& logger = Logger::getInstance();

    logger.log(Logger::LogLevel::INFO, "");
    logger.log(Logger::LogLevel::INFO, "=== ENTERING DEEP SLEEP ===");

    // Shutdown peripherals if context provided
    if (context != nullptr) {
        shutdownPeripherals(context);
    } else {
        logger.log(Logger::LogLevel::INFO, "No device context - skipping peripheral shutdown");
    }

    // Turn off status LED
    LED_OFF();

    // Configure wake-up source
    configureWakeup();

    logger.log(Logger::LogLevel::INFO, "Wake-up configured - press button to wake");
    logger.log(Logger::LogLevel::INFO, "Entering deep sleep...");
    logger.log(Logger::LogLevel::INFO, "");

    // Flush serial output
    Serial.flush();
    delay(100);

    // Enter deep sleep - NEVER RETURNS
    esp_deep_sleep_start();
}

void PowerManager::quickSleep() {
    Logger& logger = Logger::getInstance();

    logger.log(Logger::LogLevel::INFO, "Verification failed - returning to sleep");

    // Turn off status LED
    LED_OFF();

    // Configure wake-up source
    configureWakeup();

    // Flush serial output
    Serial.flush();
    delay(50);

    // Enter deep sleep - NEVER RETURNS
    esp_deep_sleep_start();
}

void PowerManager::lowBatterySleep() {
    // Minimal sleep for low battery - called before peripherals are initialized
    // No logging (logger may not be initialized)
    // No peripheral shutdown (nothing initialized yet)

    // Configure wake-up source
    configureWakeup();

    // Enter deep sleep - NEVER RETURNS
    esp_deep_sleep_start();
}

void PowerManager::shutdownPeripherals(DeviceContext* context) {
    Logger& logger = Logger::getInstance();

    logger.log(Logger::LogLevel::INFO, "Shutting down peripherals...");

    // 1. Stop any active exercises
    if (context->commandManager.isBusy()) {
        logger.log(Logger::LogLevel::INFO, "  - Stopping active command");
        context->commandManager.stopCurrent();
    }

    // 2. Stop BLE advertising (deep sleep will power down BLE hardware)
    logger.log(Logger::LogLevel::INFO, "  - Stopping BLE advertising");
    context->bleService.stopAdvertising();

    // 3. Power down audio amplifiers (shutdown pin LOW = disabled)
    logger.log(Logger::LogLevel::INFO, "  - Powering down audio amplifiers");
    digitalWrite(PIN_AUDIO_SD, LOW);

    // 4. Disable tactile feedback
    logger.log(Logger::LogLevel::INFO, "  - Disabling tactile feedback");
    context->tactileFeedback.applyConfig(nullptr);

    // 5. Put IMUs in low-power mode (if supported)
    // Note: LSM6DSV16X doesn't have explicit low-power mode accessible here
    // The deep sleep will cut power anyway
    logger.log(Logger::LogLevel::INFO, "  - IMUs will power down with ESP32");

    logger.log(Logger::LogLevel::INFO, "Peripheral shutdown complete");
}

void PowerManager::configureWakeup() {
    Logger& logger = Logger::getInstance();

    // Configure GPIO5 with RTC pull-up (active during deep sleep)
    // Button is active LOW, so pull-up keeps pin HIGH when not pressed
    rtc_gpio_init(WAKE_BUTTON_PIN);
    rtc_gpio_set_direction(WAKE_BUTTON_PIN, RTC_GPIO_MODE_INPUT_ONLY);
    rtc_gpio_pullup_en(WAKE_BUTTON_PIN);
    rtc_gpio_pulldown_dis(WAKE_BUTTON_PIN);

    // Configure GPIO5 as EXT0 wake source
    // Wake on LOW (button pressed)
    esp_sleep_enable_ext0_wakeup(WAKE_BUTTON_PIN, LOW);

    logger.printf("Wake-up source: GPIO%d (button press via EXT0 with pull-up)\n", PIN_DEEP_SLEEP);
}

void PowerManager::resetIdleTimer() {
    lastActivityTime_ = millis();
}

bool PowerManager::isIdleTimeoutExpired() {
    return (millis() - lastActivityTime_) >= IDLE_TIMEOUT_MS;
}