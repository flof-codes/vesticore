#ifndef MOCK_BLE_SERVICE_H
#define MOCK_BLE_SERVICE_H

#ifdef UNIT_TEST_BUILD
#include "ArduinoMock.h"
#else
#include <Arduino.h>
#endif
#include <vector>
#include <functional>

class MockBleService {
private:
    bool connected = false;
    std::vector<String> sentData;
    std::vector<String> receivedCommands;
    
public:
    MockBleService() = default;
    
    // Connection management
    void begin() {}
    
    bool isConnected() const {
        return connected;
    }
    
    void setConnected(bool state) {
        connected = state;
    }
    
    // Data transmission
    void sendData(const String& data) {
        if (connected) {
            sentData.push_back(data);
        }
    }
    
    void sendChunkedData(const String& data) {
        if (connected) {
            // Simulate chunking for large data
            const size_t chunkSize = 512;
            for (size_t i = 0; i < data.length(); i += chunkSize) {
                String chunk = data.substring(i, i + chunkSize);
                sentData.push_back(chunk);
            }
        }
    }
    
    // Command injection for testing
    void injectCommand(const String& command) {
        receivedCommands.push_back(command);
    }
    
    bool hasCommand() const {
        return !receivedCommands.empty();
    }
    
    String getNextCommand() {
        if (receivedCommands.empty()) {
            return "";
        }
        String cmd = receivedCommands[0];
        receivedCommands.erase(receivedCommands.begin());
        return cmd;
    }
    
    // Test utilities
    std::vector<String> getSentData() const {
        return sentData;
    }
    
    void clearSentData() {
        sentData.clear();
    }
    
    size_t getSentDataCount() const {
        return sentData.size();
    }
    
    String getLastSentData() const {
        return sentData.empty() ? "" : sentData.back();
    }
    
    void simulateDisconnection() {
        connected = false;
        sentData.clear();
        receivedCommands.clear();
    }
    
    // Binary data methods for streaming
    void sendOrientationData(const void* data, size_t size) {
        // Default implementation - can be overridden in tests
    }
    
    void sendHomePositionData(const void* data, size_t size) {
        // Default implementation - can be overridden in tests
    }

    void sendDeadZoneData(const void* data, size_t size) {
        // Default implementation - can be overridden in tests
    }
    
    void sendBatchTransfer(const void* data, size_t size) {
        // Default implementation - can be overridden in tests
    }
    
    // Callback for batch transfer testing
    std::function<void(const void*, size_t)> sendBatchTransferCallback;
};

#endif // MOCK_BLE_SERVICE_H