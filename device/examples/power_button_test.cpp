#include "compat/ArduinoCompat.h"
#include "hardware/PowerButton.h"
#include "system/PowerManager.h"
#include "system/Logger.h"
#include "system/PinConfig.h"

// Global objects
PowerButton powerButton;
Logger& logger = Logger::getInstance();

// Boot counter stored in RTC memory (survives deep sleep)
RTC_DATA_ATTR int bootCount = 0;

void setup() {
    // Initialize serial communication
    Serial.begin(921600);
    delay(1000);

    // Set up status LED
    pinMode(PIN_STATUS_LED, OUTPUT);
    LED_ON();  // LED on during active operation

    // Initialize logger
    logger.begin(Logger::OutputMode::SERIAL_ONLY);
    logger.setLogLevel(Logger::LogLevel::INFO);

    // Increment boot counter
    bootCount++;

    logger.log(Logger::LogLevel::INFO, "");
    logger.log(Logger::LogLevel::INFO, "========================================");
    logger.log(Logger::LogLevel::INFO, "  Power Management System Test");
    logger.log(Logger::LogLevel::INFO, "========================================");
    logger.printf("Boot #%d\n", bootCount);
    logger.log(Logger::LogLevel::INFO, "");

    // Check wake-up reason
    esp_sleep_wakeup_cause_t wakeup_reason = esp_sleep_get_wakeup_cause();

    switch (wakeup_reason) {
        case ESP_SLEEP_WAKEUP_EXT0:
            logger.log(Logger::LogLevel::INFO, "Wake-up source: Button press (EXT0)");
            logger.log(Logger::LogLevel::INFO, "");

            // Verify button is still held for 3 seconds
            if (!PowerManager::verifyButtonHold()) {
                // Button released early - go back to sleep immediately
                logger.log(Logger::LogLevel::INFO, "");
                PowerManager::quickSleep();
                // NEVER RETURNS
            }

            logger.log(Logger::LogLevel::INFO, "");
            logger.log(Logger::LogLevel::INFO, "Verification passed - system staying awake");
            break;

        case ESP_SLEEP_WAKEUP_UNDEFINED:
        default:
            logger.log(Logger::LogLevel::INFO, "Wake-up source: Power-on reset or manual reset");
            logger.log(Logger::LogLevel::INFO, "This is the first boot or a manual reset");
            break;
    }

    logger.log(Logger::LogLevel::INFO, "");
    logger.log(Logger::LogLevel::INFO, "========================================");
    logger.log(Logger::LogLevel::INFO, "  Test Instructions");
    logger.log(Logger::LogLevel::INFO, "========================================");
    logger.log(Logger::LogLevel::INFO, "1. Device prints 'Active' every second");
    logger.log(Logger::LogLevel::INFO, "2. Hold button for 3 seconds");
    logger.log(Logger::LogLevel::INFO, "3. Device enters deep sleep");
    logger.log(Logger::LogLevel::INFO, "4. Output stops (main loop not running)");
    logger.log(Logger::LogLevel::INFO, "5. Press button to wake");
    logger.log(Logger::LogLevel::INFO, "6. Must hold 3 seconds or goes back to sleep");
    logger.log(Logger::LogLevel::INFO, "");
    logger.log(Logger::LogLevel::INFO, "Test Scenarios:");
    logger.log(Logger::LogLevel::INFO, "  A) Hold 3s → Sleep → Tap briefly → Back to sleep");
    logger.log(Logger::LogLevel::INFO, "  B) Hold 3s → Sleep → Hold 3s → System wakes");
    logger.log(Logger::LogLevel::INFO, "========================================");
    logger.log(Logger::LogLevel::INFO, "");

    // Initialize power button
    powerButton.begin();

    logger.log(Logger::LogLevel::INFO, "System active - monitoring button state...");
    logger.log(Logger::LogLevel::INFO, "");
}

void loop() {
    static unsigned long lastPrintTime = 0;
    unsigned long now = millis();

    // Print "Active" every second to prove main loop is running
    if (now - lastPrintTime >= 1000) {
        unsigned long runtimeSeconds = now / 1000;
        logger.printf("[Boot #%d] Active - Runtime: %lu s\n", bootCount, runtimeSeconds);
        lastPrintTime = now;
    }

    // Update power button state
    powerButton.update();

    // Check for 3-second hold
    if (powerButton.isHeld3Seconds()) {
        logger.log(Logger::LogLevel::INFO, "");
        logger.log(Logger::LogLevel::INFO, "========================================");
        logger.log(Logger::LogLevel::INFO, "  3-SECOND HOLD DETECTED");
        logger.log(Logger::LogLevel::INFO, "========================================");
        logger.log(Logger::LogLevel::INFO, "Initiating deep sleep sequence...");
        logger.log(Logger::LogLevel::INFO, "");

        // Visual feedback: blink LED rapidly
        for (int i = 0; i < 3; i++) {
            LED_OFF();
            delay(200);
            LED_ON();
            delay(200);
        }

        // Enter deep sleep - NEVER RETURNS
        // Device will reboot on button press
        PowerManager::enterDeepSleep(nullptr);  // nullptr = no DeviceContext (test mode)
    }

    delay(10);  // Small delay to avoid overwhelming CPU
}