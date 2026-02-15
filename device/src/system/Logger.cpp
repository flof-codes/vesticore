#include "Logger.h"
#include "../hardware/BleService.h"
#include "../streaming/StreamingPackets.h"
#include <stdarg.h>

// Initialize static member
Logger* Logger::instance = nullptr;

Logger::Logger() : 
    outputMode(OutputMode::SERIAL_ONLY),
    minLogLevel(LogLevel::INFO),
    bleService(nullptr) {
}

Logger& Logger::getInstance() {
    if (!instance) {
        instance = new Logger();
    }
    return *instance;
}

void Logger::begin(OutputMode mode, BleService* ble) {
    outputMode = mode;
    bleService = ble;
    
    if (outputMode != OutputMode::BLE_ONLY) {
        Serial.begin(921600);
        while (!Serial && millis() < 1000) { // Wait up to 1 second
            delay(10);
        }
    }
}

void Logger::print(const String& message) {
    output(message);
}

void Logger::println(const String& message) {
    output(message + "\n");
}

void Logger::printf(const char* format, ...) {
    char buffer[128];  // Reduced from 256 to save stack space
    va_list args;
    va_start(args, format);
    vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);
    output(String(buffer));
}

void Logger::log(LogLevel level, const String& message) {
    if (level < minLogLevel) return;
    
    String logMessage = String(getLogLevelPrefix(level)) + message;
    println(logMessage);
}

void Logger::logf(LogLevel level, const char* format, ...) {
    if (level < minLogLevel) return;
    
    char buffer[128];  // Reduced from 256 to save stack space
    va_list args;
    va_start(args, format);
    vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);
    
    log(level, String(buffer));
}

void Logger::sendTrackingData(const String& data) {
    // Now only used for protocol markers and debug messages
    println(data);
}


void Logger::sendOrientationData(OrientationPacket& packet) {
    // Enqueue for async BLE transmission in main loop context
    if (bleService && bleService->isConnected()) {
        bleService->enqueueOrientationData(packet);
    }
}


void Logger::sendBatchData(uint8_t streamType, const uint8_t* data, size_t size) {
    // Send binary batch data via new BATCH characteristic
    if (bleService && bleService->isConnected()) {
        bleService->sendBatchTransfer(data, size);
    }
}

void Logger::setConnectionIntervalForRate(uint16_t bleRateHz) {
    if (bleService) {
        bleService->setConnectionIntervalForRate(bleRateHz);
    }
}

void Logger::sendHomePositionData(const HomePositionPacket& packet) {
    if (bleService && bleService->isConnected()) {
        bleService->sendHomePositionData((const uint8_t*)&packet, sizeof(packet));
    }
}

void Logger::sendDeadZoneData(const DeadZonePacket& packet) {
    if (bleService && bleService->isConnected()) {
        bleService->sendDeadZoneData((const uint8_t*)&packet, sizeof(packet));
    }
}

void Logger::output(const String& message) {
    switch (outputMode) {
        case OutputMode::SERIAL_ONLY:
            if (Serial) {  // Only print if Serial is available
                Serial.print(message);
            }
            break;
            
        case OutputMode::BLE_ONLY:
            if (bleService && bleService->isConnected()) {
                bleService->sendData(message);
            }
            break;
            
        case OutputMode::BOTH:
            if (Serial) {  // Safety check for Serial
                Serial.print(message);
            }
            if (bleService && bleService->isConnected()) {
                bleService->sendData(message);
            }
            break;
    }
}

const char* Logger::getLogLevelPrefix(LogLevel level) const {
    switch (level) {
        case LogLevel::DEBUG:   return "[DEBUG] ";
        case LogLevel::INFO:    return "[INFO] ";
        case LogLevel::WARNING: return "[WARN] ";
        case LogLevel::ERROR:   return "[ERROR] ";
        default:                return "[UNKNOWN] ";
    }
}

const char* Logger::getCategoryPrefix(LogCategory cat) const {
    switch (cat) {
        case LogCategory::CONFIG:  return "[CONFIG] ";
        case LogCategory::COMMAND: return "[COMMAND] ";
        case LogCategory::SENSOR:  return "[SENSOR] ";
        case LogCategory::BLE:     return "[BLE] ";
        case LogCategory::SYSTEM:  return "[SYSTEM] ";
        default:                   return "[UNKNOWN] ";
    }
}

void Logger::error(LogCategory cat, const String& message) {
    if (LogLevel::ERROR < minLogLevel) return;
    String logMessage = String("[ERROR]") + getCategoryPrefix(cat) + message;
    println(logMessage);
}

void Logger::warning(LogCategory cat, const String& message) {
    if (LogLevel::WARNING < minLogLevel) return;
    String logMessage = String("[WARNING]") + getCategoryPrefix(cat) + message;
    println(logMessage);
}

void Logger::info(LogCategory cat, const String& message) {
    if (LogLevel::INFO < minLogLevel) return;
    String logMessage = String("[INFO]") + getCategoryPrefix(cat) + message;
    println(logMessage);
}

void Logger::errorf(LogCategory cat, const char* format, ...) {
    if (LogLevel::ERROR < minLogLevel) return;

    char buffer[128];
    va_list args;
    va_start(args, format);
    vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);

    error(cat, String(buffer));
}

void Logger::warningf(LogCategory cat, const char* format, ...) {
    if (LogLevel::WARNING < minLogLevel) return;

    char buffer[128];
    va_list args;
    va_start(args, format);
    vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);

    warning(cat, String(buffer));
}

void Logger::infof(LogCategory cat, const char* format, ...) {
    if (LogLevel::INFO < minLogLevel) return;

    char buffer[128];
    va_list args;
    va_start(args, format);
    vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);

    info(cat, String(buffer));
}
