#include "compat/ArduinoCompat.h"
#include "hardware/BatteryMonitor.h"
#include "system/Logger.h"
#include "system/PinConfig.h"

// Global objects
BatteryMonitor batteryMonitor;
Logger& logger = Logger::getInstance();

void setup() {
    // Initialize serial communication
    Serial.begin(921600);
    delay(1000);

    // Initialize logger
    logger.begin(Logger::OutputMode::SERIAL_ONLY);
    logger.setLogLevel(Logger::LogLevel::INFO);

    logger.log(Logger::LogLevel::INFO, "=== Battery Monitor Test Program ===");
    logger.log(Logger::LogLevel::INFO, "");
    logger.log(Logger::LogLevel::INFO, "Hardware Configuration:");
    logger.log(Logger::LogLevel::INFO, "  - ADC Pin: GPIO41");
    logger.log(Logger::LogLevel::INFO, "  - Voltage Divider: 470k + 470k (2:1 ratio)");
    logger.log(Logger::LogLevel::INFO, "  - Battery Range: 3.0V (0%) to 4.2V (100%)");
    logger.log(Logger::LogLevel::INFO, "");

    // Initialize battery monitor
    batteryMonitor.begin();

    logger.log(Logger::LogLevel::INFO, "Battery monitor initialized successfully");
    logger.log(Logger::LogLevel::INFO, "Reading battery percentage every 1 second...");
    logger.log(Logger::LogLevel::INFO, "");
}

void loop() {
    // Read battery percentage
    float percentage = batteryMonitor.readPercentage();

    // Display result
    logger.printf("Battery: %.1f%%\n", percentage);

    // Wait 1 second before next reading
    delay(1000);
}