#ifndef MOCK_COMMAND_DEPENDENCIES_H
#define MOCK_COMMAND_DEPENDENCIES_H

#ifdef UNIT_TEST_BUILD
#include "ArduinoMock.h"
#else
#include <Arduino.h>
#endif

#include <atomic>

// Mock OrientationEstimator for command testing
class MockOrientationEstimator {
public:
    enum class InitState {
        UNINITIALIZED,
        CALIBRATION_INIT,
        CALIBRATING,
        READY,
        ERROR
    };
    
private:
    InitState currentState;
    bool calibrationInProgress;
    float calibrationProgress;
    bool dataAvailableFlag;
    
public:
    MockOrientationEstimator() 
        : currentState(InitState::CALIBRATION_INIT), calibrationInProgress(false), 
          calibrationProgress(0.0f), dataAvailableFlag(true) {}
    
    bool init(bool enableSync = true) {
        currentState = InitState::CALIBRATION_INIT;
        return true;
    }
    
    InitState getInitState() const { return currentState; }
    
    bool startCalibration() {
        if (currentState == InitState::CALIBRATION_INIT || currentState == InitState::READY) {
            currentState = InitState::CALIBRATING;
            calibrationInProgress = true;
            calibrationProgress = 0.0f;
            return true;
        }
        return false;
    }
    
    bool isCalibrating() const { return calibrationInProgress; }
    
    float getCalibrationProgress() const { return calibrationProgress; }
    
    void updateCalibration() {
        if (calibrationInProgress) {
            calibrationProgress += 0.1f;
            if (calibrationProgress >= 1.0f) {
                calibrationProgress = 1.0f;
                calibrationInProgress = false;
                currentState = InitState::READY;
            }
        }
    }
    
    bool isReady() const { return currentState == InitState::READY; }
    
    void reset() {
        currentState = InitState::CALIBRATION_INIT;
        calibrationInProgress = false;
        calibrationProgress = 0.0f;
    }
    
    void setHomePosition() {
        // Mock implementation
    }
    
    bool dataAvailable() const { return dataAvailableFlag; }
    void setDataAvailable(bool available) { dataAvailableFlag = available; }
    
    void update() {
        if (calibrationInProgress) {
            updateCalibration();
        }
    }
    
    // Test utilities
    void setState(InitState state) { currentState = state; }
    void simulateCalibrationFailure() { 
        currentState = InitState::ERROR;
        calibrationInProgress = false;
    }
    
    String getSystemInfo() const {
        String stateStr;
        switch (currentState) {
            case InitState::UNINITIALIZED: stateStr = "UNINITIALIZED"; break;
            case InitState::CALIBRATION_INIT: stateStr = "CALIBRATION_INIT"; break;
            case InitState::CALIBRATING: stateStr = "CALIBRATING"; break;
            case InitState::READY: stateStr = "READY"; break;
            case InitState::ERROR: stateStr = "ERROR"; break;
        }
        return "MockOrientationEstimator: " + stateStr + ", progress=" + String(calibrationProgress);
    }
};

// Mock AudioGenerator for command testing
class MockAudioGenerator {
private:
    bool initialized;
    float volume;
    bool enabled;
    String lastParameterSet;
    String lastParameterValue;
    
public:
    MockAudioGenerator() : initialized(false), volume(0.5f), enabled(true) {}
    
    bool begin() {
        initialized = true;
        return true;
    }
    
    bool isInitialized() const { return initialized; }
    
    void setVolume(float vol) { 
        volume = vol; 
        lastParameterSet = "volume";
        lastParameterValue = String(vol);
    }
    
    float getVolume() const { return volume; }
    
    void setEnabled(bool en) { 
        enabled = en;
        lastParameterSet = "enabled"; 
        lastParameterValue = en ? "true" : "false";
    }
    
    bool isEnabled() const { return enabled; }
    
    // Parameter operation tracking
    String getLastParameterSet() const { return lastParameterSet; }
    String getLastParameterValue() const { return lastParameterValue; }
    
    void clearParameterTracking() {
        lastParameterSet = "";
        lastParameterValue = "";
    }
    
    // System info methods
    String getSystemInfo() const {
        return "MockAudioGenerator: " + String(initialized ? "initialized" : "not initialized") +
               ", volume=" + String(volume) + ", enabled=" + String(enabled);
    }
};

// Mock DataTracker for command testing
class MockDataTracker {
private:
    bool tracking;
    uint32_t sampleCount;
    String lastMetadata;
    bool hasDataFlag;
    
public:
    MockDataTracker() : tracking(false), sampleCount(0), hasDataFlag(false) {}
    
    bool start() {
        tracking = true;
        sampleCount = 0;
        hasDataFlag = false;
        return true;
    }
    
    void stop() {
        tracking = false;
        hasDataFlag = sampleCount > 0;
    }
    
    bool isTracking() const { return tracking; }
    
    void addSample(float pitch, float roll, float yaw) {
        if (tracking) {
            sampleCount++;
        }
    }
    
    uint32_t getSampleCount() const { return sampleCount; }
    
    void setMetadata(const String& key, const String& value) {
        lastMetadata = key + "=" + value;
    }
    
    String getLastMetadata() const { return lastMetadata; }
    
    bool hasData() const { return hasDataFlag; }
    
    String exportData() {
        if (!hasDataFlag) return "";
        return "Mock data: " + String((int)sampleCount) + " samples";
    }
    
    void reset() {
        tracking = false;
        sampleCount = 0;
        hasDataFlag = false;
        lastMetadata = "";
    }
};

// Mock DeadZone for command testing
class MockDeadZone {
private:
    float deadZoneValue;
    bool autoEnabled;
    
public:
    MockDeadZone() : deadZoneValue(1.0f), autoEnabled(false) {}
    
    void setDeadZone(float value) { deadZoneValue = value; }
    float getDeadZone() const { return deadZoneValue; }
    
    void setAutoDeadZoneEnabled(bool enabled) { autoEnabled = enabled; }
    bool isAutoDeadZoneEnabled() const { return autoEnabled; }
    
    String getSystemInfo() const {
        return "MockDeadZone: " + String(deadZoneValue) + " degrees, auto=" + String(autoEnabled);
    }
};

// Mock TactileFeedback for command testing
class MockTactileFeedback {
private:
    bool enabled;
    float intensity;
    
public:
    MockTactileFeedback() : enabled(true), intensity(1.0f) {}
    
    void setEnabled(bool en) { enabled = en; }
    bool isEnabled() const { return enabled; }
    
    void setIntensity(float intens) { intensity = intens; }
    float getIntensity() const { return intensity; }
    
    String getSystemInfo() const {
        return "MockTactileFeedback: enabled=" + String(enabled) + ", intensity=" + String(intensity);
    }
};

// Mock FeedbackLoopController for command testing
class MockFeedbackLoopController {
private:
    bool enabled;
    
public:
    MockFeedbackLoopController() : enabled(false) {}
    
    void enable() { enabled = true; }
    void disable() { enabled = false; }
    bool isEnabled() const { return enabled; }
    
    String getSystemInfo() const {
        return "MockFeedbackLoopController: " + String(enabled ? "enabled" : "disabled");
    }
};

// Simple atomic float mock for testing
class MockAtomicFloat {
private:
    float value;
    
public:
    MockAtomicFloat(float initial = 1.0f) : value(initial) {}
    
    float load() const { return value; }
    void store(float val) { value = val; }
    
    // Allow assignment like std::atomic
    MockAtomicFloat& operator=(float val) { value = val; return *this; }
    operator float() const { return value; }
};

#endif // MOCK_COMMAND_DEPENDENCIES_H