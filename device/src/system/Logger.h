#ifndef LOGGER_H
#define LOGGER_H

#if defined(UNIT_TEST_BUILD) && !defined(ARDUINO)
    #include <stdint.h>
    #include <cstdarg>
    // Forward declarations for test environment
    class String;
#else
    #include "../compat/ArduinoCompat.h"
#endif

// Forward declaration to avoid circular dependency
class BleService;

// Forward declarations for packet structures
struct OrientationPacket;
struct HomePositionPacket; 
struct DeadZonePacket;

/**
 * Logger class for centralized logging and data transmission
 * Supports output to Serial, BLE, or both
 */
class Logger {
public:
    enum class OutputMode {
        SERIAL_ONLY,
        BLE_ONLY,
        BOTH
    };
    
    enum class LogLevel {
        DEBUG,
        INFO,
        WARNING,
        ERROR
    };

    enum class LogCategory {
        CONFIG,     // Configuration parsing/validation
        COMMAND,    // Command processing
        SENSOR,     // IMU/sensor issues
        BLE,        // Bluetooth communication
        SYSTEM      // General system events
    };

private:
    static Logger* instance;
    OutputMode outputMode;
    LogLevel minLogLevel;
    BleService* bleService;
    
    Logger();
    
public:
    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;
    
    static Logger& getInstance();
    
    void begin(OutputMode mode = OutputMode::SERIAL_ONLY, BleService* ble = nullptr);
    void setOutputMode(OutputMode mode) { outputMode = mode; }
    OutputMode getOutputMode() const { return outputMode; }
    void setLogLevel(LogLevel level) { minLogLevel = level; }

    // Basic logging
    void print(const String& message);
    void println(const String& message);
    void printf(const char* format, ...);
    
    // Logging with levels
    void log(LogLevel level, const String& message);
    void logf(LogLevel level, const char* format, ...);

    // Category-aware logging (format: [LEVEL][CATEGORY] message)
    void error(LogCategory cat, const String& message);
    void warning(LogCategory cat, const String& message);
    void info(LogCategory cat, const String& message);

    // Format versions
    void errorf(LogCategory cat, const char* format, ...);
    void warningf(LogCategory cat, const char* format, ...);
    void infof(LogCategory cat, const char* format, ...);
    
    
    // Protocol marker transmission (for lifecycle markers only)
    void sendTrackingData(const String& data);
    
    void sendOrientationData(struct OrientationPacket& packet);
    void sendHomePositionData(const struct HomePositionPacket& packet);
    void sendDeadZoneData(const struct DeadZonePacket& packet);

    void sendBatchData(uint8_t streamType, const uint8_t* data, size_t size);

    // Connection interval management (pass-through to BleService)
    void setConnectionIntervalForRate(uint16_t bleRateHz);

private:
    void output(const String& message);
    const char* getLogLevelPrefix(LogLevel level) const;
    const char* getCategoryPrefix(LogCategory cat) const;
};

// Convenience macros (legacy - no category)
#define LOG_DEBUG(msg) Logger::getInstance().log(Logger::LogLevel::DEBUG, msg)
#define LOG_INFO(msg) Logger::getInstance().log(Logger::LogLevel::INFO, msg)
#define LOG_WARNING(msg) Logger::getInstance().log(Logger::LogLevel::WARNING, msg)
#define LOG_ERROR(msg) Logger::getInstance().log(Logger::LogLevel::ERROR, msg)

// Printf-style macros (no category)
#define LOGF_DEBUG(...) Logger::getInstance().logf(Logger::LogLevel::DEBUG, __VA_ARGS__)
#define LOGF_INFO(...) Logger::getInstance().logf(Logger::LogLevel::INFO, __VA_ARGS__)
#define LOGF_WARNING(...) Logger::getInstance().logf(Logger::LogLevel::WARNING, __VA_ARGS__)
#define LOGF_ERROR(...) Logger::getInstance().logf(Logger::LogLevel::ERROR, __VA_ARGS__)

// Category-aware macros: ERROR
#define LOG_ERROR_CONFIG(msg) Logger::getInstance().error(Logger::LogCategory::CONFIG, msg)
#define LOG_ERROR_COMMAND(msg) Logger::getInstance().error(Logger::LogCategory::COMMAND, msg)
#define LOG_ERROR_SENSOR(msg) Logger::getInstance().error(Logger::LogCategory::SENSOR, msg)
#define LOG_ERROR_BLE(msg) Logger::getInstance().error(Logger::LogCategory::BLE, msg)
#define LOG_ERROR_SYSTEM(msg) Logger::getInstance().error(Logger::LogCategory::SYSTEM, msg)

// Category-aware macros: WARNING
#define LOG_WARNING_CONFIG(msg) Logger::getInstance().warning(Logger::LogCategory::CONFIG, msg)
#define LOG_WARNING_COMMAND(msg) Logger::getInstance().warning(Logger::LogCategory::COMMAND, msg)
#define LOG_WARNING_SENSOR(msg) Logger::getInstance().warning(Logger::LogCategory::SENSOR, msg)
#define LOG_WARNING_BLE(msg) Logger::getInstance().warning(Logger::LogCategory::BLE, msg)
#define LOG_WARNING_SYSTEM(msg) Logger::getInstance().warning(Logger::LogCategory::SYSTEM, msg)

// Category-aware macros: INFO
#define LOG_INFO_CONFIG(msg) Logger::getInstance().info(Logger::LogCategory::CONFIG, msg)
#define LOG_INFO_COMMAND(msg) Logger::getInstance().info(Logger::LogCategory::COMMAND, msg)
#define LOG_INFO_SENSOR(msg) Logger::getInstance().info(Logger::LogCategory::SENSOR, msg)
#define LOG_INFO_BLE(msg) Logger::getInstance().info(Logger::LogCategory::BLE, msg)
#define LOG_INFO_SYSTEM(msg) Logger::getInstance().info(Logger::LogCategory::SYSTEM, msg)

// Category-aware format macros: ERRORF (printf-style)
#define LOGF_ERROR_CONFIG(...) Logger::getInstance().errorf(Logger::LogCategory::CONFIG, __VA_ARGS__)
#define LOGF_ERROR_COMMAND(...) Logger::getInstance().errorf(Logger::LogCategory::COMMAND, __VA_ARGS__)
#define LOGF_ERROR_SENSOR(...) Logger::getInstance().errorf(Logger::LogCategory::SENSOR, __VA_ARGS__)
#define LOGF_ERROR_BLE(...) Logger::getInstance().errorf(Logger::LogCategory::BLE, __VA_ARGS__)
#define LOGF_ERROR_SYSTEM(...) Logger::getInstance().errorf(Logger::LogCategory::SYSTEM, __VA_ARGS__)

// Category-aware format macros: WARNINGF (printf-style)
#define LOGF_WARNING_CONFIG(...) Logger::getInstance().warningf(Logger::LogCategory::CONFIG, __VA_ARGS__)
#define LOGF_WARNING_COMMAND(...) Logger::getInstance().warningf(Logger::LogCategory::COMMAND, __VA_ARGS__)
#define LOGF_WARNING_SENSOR(...) Logger::getInstance().warningf(Logger::LogCategory::SENSOR, __VA_ARGS__)
#define LOGF_WARNING_BLE(...) Logger::getInstance().warningf(Logger::LogCategory::BLE, __VA_ARGS__)
#define LOGF_WARNING_SYSTEM(...) Logger::getInstance().warningf(Logger::LogCategory::SYSTEM, __VA_ARGS__)

// Category-aware format macros: INFOF (printf-style)
#define LOGF_INFO_CONFIG(...) Logger::getInstance().infof(Logger::LogCategory::CONFIG, __VA_ARGS__)
#define LOGF_INFO_COMMAND(...) Logger::getInstance().infof(Logger::LogCategory::COMMAND, __VA_ARGS__)
#define LOGF_INFO_SENSOR(...) Logger::getInstance().infof(Logger::LogCategory::SENSOR, __VA_ARGS__)
#define LOGF_INFO_BLE(...) Logger::getInstance().infof(Logger::LogCategory::BLE, __VA_ARGS__)
#define LOGF_INFO_SYSTEM(...) Logger::getInstance().infof(Logger::LogCategory::SYSTEM, __VA_ARGS__)

#endif // LOGGER_H