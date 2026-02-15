#include "../../src/system/Logger.h"
#include "../../src/streaming/StreamingPackets.h"
#include <cstdarg>
#include <cstdio>

#ifdef UNIT_TEST_BUILD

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
}

void Logger::printf(const char* format, ...) {
    // Silent logger for tests
}

void Logger::sendBatchData(uint8_t streamType, const uint8_t* data, size_t size) {
    // Silent logger for tests
}

#endif // UNIT_TEST_BUILD