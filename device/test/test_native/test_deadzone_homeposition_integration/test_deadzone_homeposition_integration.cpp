#include <unity.h>

#ifdef UNIT_TEST_BUILD
#include "../../mocks/ArduinoMock.h"
#include "../../../src/types/OrientationTypes.h"
#else
#include <Arduino.h>
#include "core/OrientationTypes.h"
#endif

#include <cmath>

// Helper function to create OrientationSample
OrientationSample createSample(float pitch, float roll, float yaw, uint32_t timestamp = 0) {
    return OrientationSample{timestamp, pitch, roll, yaw};
}

// Mock classes for testing the DeadZone and HomePositionManager integration
class MockHomePositionManager {
private:
    // EMA state for dynamic home calculation
    float _emaPitch = 0.0f, _emaRoll = 0.0f, _emaYaw = 0.0f;
    float _emaAlpha = 0.0033f; // 100Hz updates, 30s time constant
    
    // Manual set position and weighting
    float _setPitch = 0.0f, _setRoll = 0.0f, _setYaw = 0.0f;
    bool _hasSetPosition = false;
    float _setWeight = 0.8f; // 80% weighting for set position
    
    // Exercise boundary controls
    bool _dynamicTrackingEnabled = false;
    bool _exerciseActive = false;
    
    // Variance tracking for auto deadzone
    float _pitchVariance = 0.0f, _rollVariance = 0.0f, _yawVariance = 0.0f;
    int _sampleCount = 0;
    
    float normalizeAngle(float angle) const {
        while (angle > 180.0f) angle -= 360.0f;
        while (angle < -180.0f) angle += 360.0f;
        return angle;
    }
    
    void updateStatistics(float pitch, float roll, float yaw) {
        _sampleCount++;
        
        // Calculate differences from current EMA (for variance calculation)
        float pitchDiff = normalizeAngle(pitch - _emaPitch);
        float rollDiff = normalizeAngle(roll - _emaRoll);
        float yawDiff = normalizeAngle(yaw - _emaYaw);
        
        // Update variance using EMA approach
        _pitchVariance = _emaAlpha * (pitchDiff * pitchDiff) + (1.0f - _emaAlpha) * _pitchVariance;
        _rollVariance = _emaAlpha * (rollDiff * rollDiff) + (1.0f - _emaAlpha) * _rollVariance;
        _yawVariance = _emaAlpha * (yawDiff * yawDiff) + (1.0f - _emaAlpha) * _yawVariance;
    }
    
public:
    MockHomePositionManager() = default;
    
    void updateEMA(const OrientationSample& sample) {
        // Only update when exercise is active and dynamic tracking is enabled
        if (!_exerciseActive || !_dynamicTrackingEnabled) {
            return;
        }
        
        // Normalize angles for proper averaging
        float pitch = normalizeAngle(sample.pitch);
        float roll = normalizeAngle(sample.roll);
        float yaw = normalizeAngle(sample.yaw);
        
        // Update EMA values
        _emaPitch = _emaAlpha * pitch + (1.0f - _emaAlpha) * _emaPitch;
        _emaRoll = _emaAlpha * roll + (1.0f - _emaAlpha) * _emaRoll;
        _emaYaw = _emaAlpha * yaw + (1.0f - _emaAlpha) * _emaYaw;
        
        // Update statistical calculations
        updateStatistics(pitch, roll, yaw);
    }
    
    void setHomePosition(float pitch, float roll, float yaw) {
        _setPitch = normalizeAngle(pitch);
        _setRoll = normalizeAngle(roll);
        _setYaw = normalizeAngle(yaw);
        _hasSetPosition = true;
        _setWeight = 0.8f;
        
        // Initialize EMA with set position if this is the first time
        if (_sampleCount == 0) {
            _emaPitch = _setPitch;
            _emaRoll = _setRoll;
            _emaYaw = _setYaw;
        }
    }
    
    void getCurrentHomeOffset(float& pitch, float& roll, float& yaw) {
        if (_hasSetPosition) {
            // Weighted combination of set position and EMA
            pitch = _setWeight * _setPitch + (1.0f - _setWeight) * _emaPitch;
            roll = _setWeight * _setRoll + (1.0f - _setWeight) * _emaRoll;
            yaw = _setWeight * _setYaw + (1.0f - _setWeight) * _emaYaw;
        } else {
            // Use EMA only when no manual position is set
            pitch = _emaPitch;
            roll = _emaRoll;
            yaw = _emaYaw;
        }
        
        // Normalize output angles
        pitch = normalizeAngle(pitch);
        roll = normalizeAngle(roll);
        yaw = normalizeAngle(yaw);
    }
    
    void applyHomeOffset(OrientationSample& sample) {
        float homePitch, homeRoll, homeYaw;
        getCurrentHomeOffset(homePitch, homeRoll, homeYaw);
        
        // Apply offset by subtracting home position
        sample.pitch -= homePitch;
        sample.roll -= homeRoll;
        sample.yaw -= homeYaw;
    }
    
    void getVariances(float& pitchVariance, float& rollVariance, float& yawVariance) {
        pitchVariance = _pitchVariance;
        rollVariance = _rollVariance;
        yawVariance = _yawVariance;
    }
    
    void startExercise() {
        _exerciseActive = true;
        _dynamicTrackingEnabled = true;
    }
    
    void stopExercise() {
        _exerciseActive = false;
    }
    
    bool isExerciseActive() const { return _exerciseActive; }
    bool isDynamicTrackingEnabled() const { return _dynamicTrackingEnabled; }
    int getSampleCount() const { return _sampleCount; }
    
    void resetHome() {
        _emaPitch = _emaRoll = _emaYaw = 0.0f;
        _setPitch = _setRoll = _setYaw = 0.0f;
        _hasSetPosition = false;
        _setWeight = 0.8f;
        _pitchVariance = _rollVariance = _yawVariance = 0.0f;
        _sampleCount = 0;
        _exerciseActive = false;
        _dynamicTrackingEnabled = false;
    }
};

class MockDeadZone {
private:
    static constexpr float MIN_DEADZONE = 0.1f;
    static constexpr float MAX_DEADZONE = 25.0f;
    static constexpr float AUTO_DEADZONE_MIN = 0.1f;
    static constexpr float AUTO_DEADZONE_MAX = 25.0f;
    
    float _currentDeadZone = 0.5f;
    bool _autoDeadZoneEnabled = false;
    float _autoDeadZoneFactor = 1.0f;
    
    float constrainValue(float value, float minVal, float maxVal) const {
        if (value < minVal) return minVal;
        if (value > maxVal) return maxVal;
        return value;
    }
    
public:
    MockDeadZone() = default;
    
    void setDeadZone(float deadZone) {
        _currentDeadZone = constrainValue(deadZone, MIN_DEADZONE, MAX_DEADZONE);
    }
    
    float getDeadZone() const { return _currentDeadZone; }
    
    void setAutoDeadZone(bool enabled, float factor = 1.0f) {
        _autoDeadZoneEnabled = enabled;
        _autoDeadZoneFactor = constrainValue(factor, 0.1f, 10.0f);
    }
    
    bool isAutoDeadZoneEnabled() const { return _autoDeadZoneEnabled; }
    float getAutoDeadZoneFactor() const { return _autoDeadZoneFactor; }
    
    void updateFromSample(int phase, float pitch, float roll, bool useCircular) {
        if (!_autoDeadZoneEnabled) {
            return;
        }
        
        // Simple RMS calculation for mock (no per-phase tracking)
        float rmsPitch = pitch * pitch;
        float rmsRoll = roll * roll;
        
        float avgRMS;
        if (useCircular) {
            avgRMS = (rmsPitch + rmsRoll) / 2.0f;
        } else {
            avgRMS = rmsRoll; // Linear mode uses roll only
        }
        
        // Calculate new dead zone using same algorithm as real implementation
        float sd = sqrt(avgRMS) * _autoDeadZoneFactor;
        float newDeadZone = constrainValue(sd, AUTO_DEADZONE_MIN, AUTO_DEADZONE_MAX);
        
        // Only update if there's a significant change
        if (fabs(newDeadZone - _currentDeadZone) > 0.05f) {
            setDeadZone(newDeadZone);
        }
    }
    
    void reset() {
        _currentDeadZone = 0.5f;
        _autoDeadZoneEnabled = false;
        _autoDeadZoneFactor = 1.0f;
    }
};

// Test fixtures
MockHomePositionManager* homePositionManager;
MockDeadZone* deadZone;

void setUp(void) {
    homePositionManager = new MockHomePositionManager();
    deadZone = new MockDeadZone();
}

void tearDown(void) {
    delete homePositionManager;
    delete deadZone;
}

// Core integration test that reproduces the exact bug scenario
void test_deadzone_auto_adjustment_requires_active_exercise() {
    // Scenario: Auto deadzone enabled but exercise not started (the bug case)
    deadZone->setAutoDeadZone(true, 1.0f);
    homePositionManager->setHomePosition(20.0f, 5.0f, 0.0f);
    
    // Simulate orientation data processing like in main.cpp
    float rawPitch = 25.0f, rawRoll = 8.0f, rawYaw = 2.0f;
    
    // Apply home offset (this should work regardless of exercise state)
    float offsetPitch = rawPitch, offsetRoll = rawRoll, offsetYaw = rawYaw;
    OrientationSample offsetSample = createSample(offsetPitch, offsetRoll, offsetYaw);
    homePositionManager->applyHomeOffset(offsetSample);
    offsetPitch = offsetSample.pitch;
    offsetRoll = offsetSample.roll;
    offsetYaw = offsetSample.yaw;
    
    // Verify offset was applied correctly
    TEST_ASSERT_FLOAT_WITHIN(0.1f, 5.0f, offsetPitch);  // 25-20 = 5
    TEST_ASSERT_FLOAT_WITHIN(0.1f, 3.0f, offsetRoll);   // 8-5 = 3
    TEST_ASSERT_FLOAT_WITHIN(0.1f, 2.0f, offsetYaw);    // 2-0 = 2
    
    // Process variance calculation (this is where the bug occurs)
    homePositionManager->updateEMA(createSample(offsetPitch, offsetRoll, offsetYaw));
    
    float pitchVariance, rollVariance, yawVariance;
    homePositionManager->getVariances(pitchVariance, rollVariance, yawVariance);
    
    // BUG: Exercise not started, so variance should be zero
    TEST_ASSERT_EQUAL_FLOAT(0.0f, pitchVariance);
    TEST_ASSERT_EQUAL_FLOAT(0.0f, rollVariance);
    TEST_ASSERT_EQUAL_FLOAT(0.0f, yawVariance);
    TEST_ASSERT_FALSE(homePositionManager->isExerciseActive());
    
    // Convert variance to RMS for DeadZone (this is what main.cpp does)
    float pitchRMS = sqrt(pitchVariance);
    float rollRMS = sqrt(rollVariance);
    
    // BUG: RMS will be zero, leading to minimum deadzone
    TEST_ASSERT_EQUAL_FLOAT(0.0f, pitchRMS);
    TEST_ASSERT_EQUAL_FLOAT(0.0f, rollRMS);
    
    // Set initial deadzone to something higher
    deadZone->setDeadZone(5.0f);
    float initialDeadzone = deadZone->getDeadZone();
    TEST_ASSERT_EQUAL_FLOAT(5.0f, initialDeadzone);
    
    // Update deadzone with samples (phase 0 for global mode)
    deadZone->updateFromSample(0, sqrt(pitchRMS), sqrt(rollRMS), false); // LINEAR mode
    
    // BUG: Deadzone drops to minimum (0.1) instead of staying reasonable
    float finalDeadzone = deadZone->getDeadZone();
    TEST_ASSERT_EQUAL_FLOAT(0.1f, finalDeadzone);
}

void test_deadzone_auto_adjustment_works_with_active_exercise() {
    // Scenario: Auto deadzone enabled AND exercise started (correct behavior)
    deadZone->setAutoDeadZone(true, 1.0f);
    homePositionManager->setHomePosition(20.0f, 5.0f, 0.0f);
    homePositionManager->startExercise(); // KEY: Start the exercise
    
    // Set initial deadzone
    deadZone->setDeadZone(5.0f);
    float initialDeadzone = deadZone->getDeadZone();
    
    // Simulate multiple samples to build up variance
    for (int i = 0; i < 100; i++) {
        // Simulate realistic movement around home position
        float rawPitch = 20.0f + sin(i * 0.1f) * 3.0f;  // ±3° movement
        float rawRoll = 5.0f + cos(i * 0.1f) * 2.0f;    // ±2° movement
        float rawYaw = 0.0f + sin(i * 0.05f) * 1.0f;    // ±1° movement
        
        // Apply home offset
        float offsetPitch = rawPitch, offsetRoll = rawRoll, offsetYaw = rawYaw;
        OrientationSample offsetSample = createSample(offsetPitch, offsetRoll, offsetYaw);
    homePositionManager->applyHomeOffset(offsetSample);
    offsetPitch = offsetSample.pitch;
    offsetRoll = offsetSample.roll;
    offsetYaw = offsetSample.yaw;
        
        // Update EMA (this should now work because exercise is active)
        homePositionManager->updateEMA(createSample(offsetPitch, offsetRoll, offsetYaw));
    }
    
    // Verify variance was accumulated
    float pitchVariance, rollVariance, yawVariance;
    homePositionManager->getVariances(pitchVariance, rollVariance, yawVariance);
    
    TEST_ASSERT_GREATER_THAN(0.0f, pitchVariance);
    TEST_ASSERT_GREATER_THAN(0.0f, rollVariance);
    TEST_ASSERT_TRUE(homePositionManager->isExerciseActive());
    TEST_ASSERT_GREATER_THAN(0, homePositionManager->getSampleCount());
    
    // Convert variance to RMS
    float pitchRMS = sqrt(pitchVariance);
    float rollRMS = sqrt(rollVariance);
    
    TEST_ASSERT_GREATER_THAN(0.0f, pitchRMS);
    TEST_ASSERT_GREATER_THAN(0.0f, rollRMS);
    
    // Update deadzone with samples (phase 0 for global mode)
    deadZone->updateFromSample(0, sqrt(pitchRMS), sqrt(rollRMS), false); // LINEAR mode
    
    float finalDeadzone = deadZone->getDeadZone();
    
    // Deadzone should adjust based on actual movement variance
    TEST_ASSERT_NOT_EQUAL(initialDeadzone, finalDeadzone);
    TEST_ASSERT_GREATER_THAN(0.1f, finalDeadzone); // Should be above minimum
}

void test_home_offset_application_without_exercise() {
    // Verify that home offset works independently of exercise state
    homePositionManager->setHomePosition(10.0f, -5.0f, 15.0f);
    
    // Test raw values
    float pitch = 20.0f, roll = 10.0f, yaw = 30.0f;
    OrientationSample sample = createSample(pitch, roll, yaw);
    homePositionManager->applyHomeOffset(sample);
    pitch = sample.pitch;
    roll = sample.roll;
    yaw = sample.yaw;
    
    // Should apply offset correctly regardless of exercise state
    TEST_ASSERT_FLOAT_WITHIN(0.1f, 10.0f, pitch);  // 20-10 = 10
    TEST_ASSERT_FLOAT_WITHIN(0.1f, 15.0f, roll);   // 10-(-5) = 15
    TEST_ASSERT_FLOAT_WITHIN(0.1f, 15.0f, yaw);    // 30-15 = 15
}

void test_deadzone_static_mode_behavior() {
    // Static mode should not be affected by variance data
    deadZone->setAutoDeadZone(false);
    deadZone->setDeadZone(3.0f);
    
    float initialDeadzone = deadZone->getDeadZone();
    TEST_ASSERT_EQUAL_FLOAT(3.0f, initialDeadzone);
    
    // Update with any sample values - should not change
    deadZone->updateFromSample(0, 1.0f, 2.0f, false);
    
    float finalDeadzone = deadZone->getDeadZone();
    TEST_ASSERT_EQUAL_FLOAT(3.0f, finalDeadzone);
}

void test_deadzone_minimum_constraint() {
    deadZone->setAutoDeadZone(true, 1.0f);
    
    // Very small values should result in minimum deadzone
    deadZone->updateFromSample(0, 0.001f, 0.001f, false);
    
    float deadzone = deadZone->getDeadZone();
    TEST_ASSERT_EQUAL_FLOAT(0.1f, deadzone); // Should be constrained to minimum
}

void test_exercise_lifecycle_integration() {
    homePositionManager->setHomePosition(0.0f, 0.0f, 0.0f);
    deadZone->setAutoDeadZone(true, 1.0f);
    
    // Before exercise start
    TEST_ASSERT_FALSE(homePositionManager->isExerciseActive());
    TEST_ASSERT_EQUAL(0, homePositionManager->getSampleCount());
    
    // Start exercise
    homePositionManager->startExercise();
    TEST_ASSERT_TRUE(homePositionManager->isExerciseActive());
    
    // Process some samples
    for (int i = 0; i < 10; i++) {
        homePositionManager->updateEMA(createSample(i * 0.1f, i * 0.1f, 0.0f));
    }
    
    TEST_ASSERT_EQUAL(10, homePositionManager->getSampleCount());
    
    // Stop exercise
    homePositionManager->stopExercise();
    TEST_ASSERT_FALSE(homePositionManager->isExerciseActive());
    
    // Further updates should not increase sample count
    homePositionManager->updateEMA(createSample(5.0f, 5.0f, 0.0f));
    TEST_ASSERT_EQUAL(10, homePositionManager->getSampleCount()); // Should remain 10
}

#ifdef UNIT_TEST_BUILD
// Test runner for native environment
int main() {
    UNITY_BEGIN();
    
    RUN_TEST(test_deadzone_auto_adjustment_requires_active_exercise);
    RUN_TEST(test_deadzone_auto_adjustment_works_with_active_exercise);
    RUN_TEST(test_home_offset_application_without_exercise);
    RUN_TEST(test_deadzone_static_mode_behavior);
    RUN_TEST(test_deadzone_minimum_constraint);
    RUN_TEST(test_exercise_lifecycle_integration);
    
    return UNITY_END();
}
#else
// Test runner for embedded environment
void setup() {
    delay(2000);
    
    UNITY_BEGIN();
    
    RUN_TEST(test_deadzone_auto_adjustment_requires_active_exercise);
    RUN_TEST(test_deadzone_auto_adjustment_works_with_active_exercise);
    RUN_TEST(test_home_offset_application_without_exercise);
    RUN_TEST(test_deadzone_static_mode_behavior);
    RUN_TEST(test_deadzone_minimum_constraint);
    RUN_TEST(test_exercise_lifecycle_integration);
    
    UNITY_END();
}

void loop() {
    // Empty loop for embedded tests
}
#endif