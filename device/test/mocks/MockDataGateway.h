#ifndef MOCK_DATA_GATEWAY_H
#define MOCK_DATA_GATEWAY_H

#include <stdint.h>
#include <string>
#include "../mocks/MockDataTracker.h"
#include "../../src/core/StreamMode.h"
#include "../../src/core/OrientationTypes.h"

class MockExerciseConfig;

class MockDataGateway {
private:
    MockDataTracker* orientationTracker;
    bool exerciseActive;
    uint32_t exerciseStartTime;
    bool homeStreamActive;
    bool deadZoneStreamActive;
    
    // Stream modes (use new StreamMode flags)
    StreamMode orientationMode;
    StreamMode homePositionMode;
    StreamMode deadZoneMode;
    
public:
    MockDataGateway() 
        : orientationTracker(new MockDataTracker(3840, 100))
        , exerciseActive(false)
        , exerciseStartTime(0)
        , homeStreamActive(false)
        , deadZoneStreamActive(false)
        , orientationMode(StreamMode::off())
        , homePositionMode(StreamMode::off())
        , deadZoneMode(StreamMode::off()) {
    }
    
    ~MockDataGateway() {
        if (orientationTracker) {
            delete orientationTracker;
        }
    }
    
    void startExercise(const MockExerciseConfig& config);
    void stopExercise();
    
    void addOrientationSample(const OrientationData& orientation, 
                             const AccelerationData& acceleration) {
        if (orientationTracker && exerciseActive) {
            orientationTracker->addSample(orientation, acceleration);
        }
    }
    
    void addHomePositionSample(const PitchRollYaw& base, const PitchRollYaw& move) {
        // Mock implementation - matches real DataGateway API
    }

    void addDeadZoneSample(const PitchRollYaw& thresholds) {
        // Mock implementation - matches real DataGateway API
    }
    
    MockDataTracker* getDataTracker() { return orientationTracker; }
    
    bool isHomeStreamActive() const { return homeStreamActive; }
    bool isDeadZoneStreamActive() const { return deadZoneStreamActive; }
    uint32_t getExerciseStartTime() const { return exerciseStartTime; }
    bool isExerciseActive() const { return exerciseActive; }
    
    // Stream configuration methods
    bool setOrientationMode(const StreamMode& mode) {
        orientationMode = mode;
        return true;
    }
    
    bool setHomePositionMode(const StreamMode& mode) {
        homePositionMode = mode;
        return true;
    }
    
    bool setDeadZoneMode(const StreamMode& mode) {
        deadZoneMode = mode;
        return true;
    }
    
    StreamMode getOrientationMode() const { return orientationMode; }
    StreamMode getHomePositionMode() const { return homePositionMode; }
    StreamMode getDeadZoneMode() const { return deadZoneMode; }
};

// Simple mock exercise config
class MockExerciseConfig {
public:
    std::string name;
    uint32_t duration_sec;
    
    MockExerciseConfig() : name("Test"), duration_sec(10) {}
};

// Implementation of methods that need config
inline void MockDataGateway::startExercise(const MockExerciseConfig& config) {
    exerciseActive = true;
    exerciseStartTime = 1000; // Mock start time
    homeStreamActive = true;   // Mock activation
    deadZoneStreamActive = true;
    
    orientationTracker->initializeExercise(config.duration_sec);
    orientationTracker->start(MockDataOutputMode::BATCH);
}

inline void MockDataGateway::stopExercise() {
    if (exerciseActive) {
        orientationTracker->stop();
        exerciseActive = false;
        homeStreamActive = false;
        deadZoneStreamActive = false;
    }
}

#endif // MOCK_DATA_GATEWAY_H
