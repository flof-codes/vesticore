#ifndef MOCK_AUDIO_GENERATOR_H
#define MOCK_AUDIO_GENERATOR_H

#ifdef UNIT_TEST_BUILD
#include "ArduinoMock.h"
#include <cmath>
#else
#include <Arduino.h>
#endif

enum class MockAudioMapping {
    LINEAR,
    CIRCULAR,
    DEADZONE
};

class MockAudioGenerator {
private:
    MockAudioMapping currentMode = MockAudioMapping::LINEAR;
    bool audioEnabled = false;
    float lastPitch = 0.0f;
    float lastRoll = 0.0f;
    float lastYaw = 0.0f;
    
    // Audio output simulation
    float currentFrequency = 440.0f;
    float currentAmplitude = 0.0f;
    float currentBalance = 0.0f;  // -1.0 to 1.0 (left to right)
    
    // Configuration
    float sensitivity = 1.0f;
    float deadZoneSize = 1.0f;
    
public:
    MockAudioGenerator() = default;
    
    // Initialization
    void begin() {
        audioEnabled = true;
    }
    
    void stop() {
        audioEnabled = false;
        currentAmplitude = 0.0f;
    }
    
    // Mode control
    void setMappingMode(MockAudioMapping mode) {
        currentMode = mode;
    }
    
    MockAudioMapping getMappingMode() const {
        return currentMode;
    }
    
    // Configuration
    void setSensitivity(float sens) {
        sensitivity = sens;
    }
    
    float getSensitivity() const {
        return sensitivity;
    }
    
    void setDeadZoneSize(float size) {
        deadZoneSize = size;
    }
    
    float getDeadZoneSize() const {
        return deadZoneSize;
    }
    
    // Audio processing
    void updateOrientation(float pitch, float roll, float yaw) {
        lastPitch = pitch;
        lastRoll = roll;
        lastYaw = yaw;
        
        if (!audioEnabled) {
            currentAmplitude = 0.0f;
            return;
        }
        
        // Simulate audio mapping based on mode
        switch (currentMode) {
            case MockAudioMapping::LINEAR:
                mapLinear(pitch, roll, yaw);
                break;
            case MockAudioMapping::CIRCULAR:
                mapCircular(pitch, roll, yaw);
                break;
            case MockAudioMapping::DEADZONE:
                mapDeadzone(pitch, roll, yaw);
                break;
        }
    }
    
    // Audio state getters
    float getCurrentFrequency() const { return currentFrequency; }
    float getCurrentAmplitude() const { return currentAmplitude; }
    float getCurrentBalance() const { return currentBalance; }
    
    // Last orientation data
    float getLastPitch() const { return lastPitch; }
    float getLastRoll() const { return lastRoll; }
    float getLastYaw() const { return lastYaw; }
    
    bool isAudioEnabled() const { return audioEnabled; }
    
private:
    void mapLinear(float pitch, float roll, float yaw) {
        // Simple linear mapping simulation
        currentBalance = constrain(roll * sensitivity, -1.0f, 1.0f);
        currentFrequency = 440.0f + (pitch * sensitivity * 100.0f);
        
        // Check if within deadzone
        if (std::abs(pitch) < deadZoneSize && std::abs(roll) < deadZoneSize) {
            currentAmplitude = 0.0f;
        } else {
            // Simple binary amplitude - if outside deadzone, produce audio
            currentAmplitude = 0.5f;
        }
    }
    
    void mapCircular(float pitch, float roll, float yaw) {
        // Circular mapping simulation
        float distance = std::sqrt(pitch * pitch + roll * roll);
        
        if (distance < deadZoneSize) {
            currentAmplitude = 0.0f;
        } else {
            currentAmplitude = std::min(distance * sensitivity * 0.1f, 1.0f);
            currentFrequency = 440.0f + (distance * 50.0f);
        }
        
        // Balance based on roll
        currentBalance = constrain(roll * sensitivity, -1.0f, 1.0f);
    }
    
    void mapDeadzone(float pitch, float roll, float yaw) {
        // Binary deadzone mapping
        float distance = std::sqrt(pitch * pitch + roll * roll);
        
        if (distance < deadZoneSize) {
            currentAmplitude = 0.0f;
        } else {
            currentAmplitude = 0.7f;  // Constant amplitude outside deadzone
            currentFrequency = 440.0f + (distance * 20.0f);
        }
        
        currentBalance = constrain(roll * sensitivity, -1.0f, 1.0f);
    }
};

#endif // MOCK_AUDIO_GENERATOR_H