#include <unity.h>

#ifdef UNIT_TEST_BUILD
#include "../../mocks/ArduinoMock.h"
#else
#include <Arduino.h>
#endif

// Mock time variable for ArduinoMock
unsigned long mockMillis = 0;

// Mock implementation for native testing
#ifdef UNIT_TEST_BUILD
#define SYSTEM_IMU_SAMPLE_RATE_HZ 3840
#define SYSTEM_DEFAULT_FILTER_K 0.97f
#define SYSTEM_CALIBRATION_TIME_MS 5000

// Mock axis definitions
#define X_AXIS 0
#define Y_AXIS 1
#define Z_AXIS 2

#define IMU_PITCH_AXIS X_AXIS
#define IMU_ROLL_AXIS Y_AXIS  
#define IMU_YAW_AXIS Z_AXIS

#define IMU_INVERT_PITCH 1
#define IMU_INVERT_ROLL -1
#define IMU_INVERT_YAW 1

// Mock OrientationEstimator for unit testing
class MockOrientationEstimator {
public:
    enum class InitState {
        NOT_INITIALIZED,
        HARDWARE_INIT,
        CALIBRATION_INIT,
        CALIBRATING,
        CALIBRATION_COMPLETE,
        READY
    };

private:
    InitState initState;
    uint32_t targetFreq;
    float filterK;
    uint32_t calibrationTime;
    uint32_t calibrationStartTime;
    bool hardwareInitialized;
    
    // Orientation data
    float pitch, roll, yaw;
    bool newDataAvailable;

public:
    MockOrientationEstimator(
        uint32_t targetFreqHz = SYSTEM_IMU_SAMPLE_RATE_HZ,
        float filterK = SYSTEM_DEFAULT_FILTER_K,
        uint32_t calibrationTimeMs = SYSTEM_CALIBRATION_TIME_MS
    ) : initState(InitState::NOT_INITIALIZED),
        targetFreq(targetFreqHz),
        filterK(filterK),
        calibrationTime(calibrationTimeMs),
        calibrationStartTime(0),
        hardwareInitialized(false),
        pitch(0.0f), roll(0.0f), yaw(0.0f),
        newDataAvailable(false) {}

    bool init(bool enableSync = false) {
        if (hardwareInitialized) {
            initState = InitState::HARDWARE_INIT;
            return true;
        }
        return false;
    }

    bool startCalibration() {
        if (initState == InitState::HARDWARE_INIT) {
            initState = InitState::CALIBRATING;
            calibrationStartTime = millis();
            return true;
        }
        return false;
    }

    InitState getInitState() const {
        return initState;
    }

    float getCalibrationProgress() const {
        if (initState != InitState::CALIBRATING) {
            return (initState == InitState::READY) ? 1.0f : 0.0f;
        }
        
        uint32_t elapsed = millis() - calibrationStartTime;
        return min(1.0f, (float)elapsed / calibrationTime);
    }

    bool isReady() const {
        return initState == InitState::READY;
    }

    bool dataAvailable() {
        return newDataAvailable;
    }

    bool update() {
        if (initState == InitState::CALIBRATING) {
            uint32_t elapsed = millis() - calibrationStartTime;
            if (elapsed >= calibrationTime) {
                initState = InitState::READY;
            }
            return true;
        }
        
        if (initState == InitState::READY && newDataAvailable) {
            newDataAvailable = false;
            return true;
        }
        
        return false;
    }

    float getPitch() const { return pitch * IMU_INVERT_PITCH; }
    float getRoll() const { return roll * IMU_INVERT_ROLL; }
    float getYaw() const { return yaw * IMU_INVERT_YAW; }

    // Test utilities
    void setHardwareInitialized(bool initialized) {
        hardwareInitialized = initialized;
    }

    void setMockOrientation(float p, float r, float y) {
        pitch = p;
        roll = r;
        yaw = y;
        newDataAvailable = true;
    }

    void simulateCalibrationComplete() {
        initState = InitState::READY;
    }
};

#endif

// Test instance
MockOrientationEstimator* orientationEstimator = nullptr;

void setUp(void) {
    orientationEstimator = new MockOrientationEstimator();
}

void tearDown(void) {
    delete orientationEstimator;
    orientationEstimator = nullptr;
}

void test_orientation_estimator_initial_state(void) {
    TEST_ASSERT_EQUAL(MockOrientationEstimator::InitState::NOT_INITIALIZED, 
                      orientationEstimator->getInitState());
    TEST_ASSERT_FALSE(orientationEstimator->isReady());
    TEST_ASSERT_EQUAL_FLOAT(0.0f, orientationEstimator->getCalibrationProgress());
}

void test_orientation_estimator_init_success(void) {
    orientationEstimator->setHardwareInitialized(true);
    
    bool result = orientationEstimator->init();
    
    TEST_ASSERT_TRUE(result);
    TEST_ASSERT_EQUAL(MockOrientationEstimator::InitState::HARDWARE_INIT, 
                      orientationEstimator->getInitState());
}

void test_orientation_estimator_init_failure(void) {
    orientationEstimator->setHardwareInitialized(false);
    
    bool result = orientationEstimator->init();
    
    TEST_ASSERT_FALSE(result);
    TEST_ASSERT_EQUAL(MockOrientationEstimator::InitState::NOT_INITIALIZED, 
                      orientationEstimator->getInitState());
}

void test_orientation_estimator_calibration_start(void) {
    orientationEstimator->setHardwareInitialized(true);
    orientationEstimator->init();
    
    bool result = orientationEstimator->startCalibration();
    
    TEST_ASSERT_TRUE(result);
    TEST_ASSERT_EQUAL(MockOrientationEstimator::InitState::CALIBRATING, 
                      orientationEstimator->getInitState());
}

void test_orientation_estimator_calibration_progress(void) {
    orientationEstimator->setHardwareInitialized(true);
    orientationEstimator->init();
    orientationEstimator->startCalibration();
    
    float progress = orientationEstimator->getCalibrationProgress();
    
    TEST_ASSERT_GREATER_OR_EQUAL(0.0f, progress);
    TEST_ASSERT_LESS_OR_EQUAL(1.0f, progress);
}

void test_orientation_estimator_axis_mapping(void) {
    orientationEstimator->setHardwareInitialized(true);
    orientationEstimator->init();
    orientationEstimator->simulateCalibrationComplete();
    
    // Test axis mapping and inversion
    orientationEstimator->setMockOrientation(10.0f, -5.0f, 15.0f);
    
    // Pitch should be normal (invert = 1)
    TEST_ASSERT_EQUAL_FLOAT(10.0f, orientationEstimator->getPitch());
    
    // Roll should be inverted (invert = -1) 
    TEST_ASSERT_EQUAL_FLOAT(5.0f, orientationEstimator->getRoll());
    
    // Yaw should be normal (invert = 1)
    TEST_ASSERT_EQUAL_FLOAT(15.0f, orientationEstimator->getYaw());
}

void test_orientation_estimator_data_availability(void) {
    orientationEstimator->setHardwareInitialized(true);
    orientationEstimator->init();
    orientationEstimator->simulateCalibrationComplete();
    
    // Initially no data available
    TEST_ASSERT_FALSE(orientationEstimator->dataAvailable());
    
    // Set mock data
    orientationEstimator->setMockOrientation(1.0f, 2.0f, 3.0f);
    
    // Now data should be available
    TEST_ASSERT_TRUE(orientationEstimator->dataAvailable());
    
    // After update, data should be consumed
    orientationEstimator->update();
    TEST_ASSERT_FALSE(orientationEstimator->dataAvailable());
}

void test_orientation_estimator_update_during_calibration(void) {
    orientationEstimator->setHardwareInitialized(true);
    orientationEstimator->init();
    orientationEstimator->startCalibration();
    
    // Update should return true during calibration
    bool result = orientationEstimator->update();
    TEST_ASSERT_TRUE(result);
    
    // State should remain in calibrating until timeout
    TEST_ASSERT_EQUAL(MockOrientationEstimator::InitState::CALIBRATING, 
                      orientationEstimator->getInitState());
}

int main() {
    UNITY_BEGIN();
    
    RUN_TEST(test_orientation_estimator_initial_state);
    RUN_TEST(test_orientation_estimator_init_success);
    RUN_TEST(test_orientation_estimator_init_failure);
    RUN_TEST(test_orientation_estimator_calibration_start);
    RUN_TEST(test_orientation_estimator_calibration_progress);
    RUN_TEST(test_orientation_estimator_axis_mapping);
    RUN_TEST(test_orientation_estimator_data_availability);
    RUN_TEST(test_orientation_estimator_update_during_calibration);
    
    return UNITY_END();
}