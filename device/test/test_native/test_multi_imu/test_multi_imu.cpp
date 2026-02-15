#include <unity.h>
#include "../../mocks/ArduinoMock.h"

// For native tests, we need to define a simplified mock
class TestMultiIMU {
public:
    struct AccelData {
        float x, y, z;
    };
    
    struct GyroData {
        float x, y, z;
    };
    
    struct ImuData {
        AccelData accel;
        GyroData gyro;
    };
    
    struct ImuDataExtended {
        AccelData accel;
        GyroData gyro;
        float temperature;
        uint32_t timestamp;
    };
    
    struct DualImuData {
        ImuData imu1;
        ImuData imu2;
    };
    
    struct DualImuDataExtended {
        ImuDataExtended imu1;
        ImuDataExtended imu2;
    };
    
private:
    bool mockInitialized;
    bool mockDataReady;
    uint32_t mockActualFrequency;
    DualImuData mockDualData;
    DualImuDataExtended mockDualDataExtended;
    
public:
    TestMultiIMU() : mockInitialized(false), mockDataReady(true), mockActualFrequency(960) {
        // Initialize with default gravity
        mockDualData.imu1.accel = {0.0f, 0.0f, 9.81f};
        mockDualData.imu1.gyro = {0.0f, 0.0f, 0.0f};
        mockDualData.imu2.accel = {0.0f, 0.0f, 9.81f};
        mockDualData.imu2.gyro = {0.0f, 0.0f, 0.0f};
        
        mockDualDataExtended.imu1.accel = {0.0f, 0.0f, 9.81f};
        mockDualDataExtended.imu1.gyro = {0.0f, 0.0f, 0.0f};
        mockDualDataExtended.imu1.temperature = 25.0f;
        mockDualDataExtended.imu1.timestamp = 0;
        mockDualDataExtended.imu2.accel = {0.0f, 0.0f, 9.81f};
        mockDualDataExtended.imu2.gyro = {0.0f, 0.0f, 0.0f};
        mockDualDataExtended.imu2.temperature = 25.0f;
        mockDualDataExtended.imu2.timestamp = 0;
    }
    
    bool init(bool enableSync = true) {
        if (!mockDataReady) {
            // Simulate init failure when in failure state
            return false;
        }
        mockInitialized = true;
        return true;
    }
    
    bool dataReady() {
        return mockInitialized && mockDataReady;
    }
    
    bool read(DualImuData& data) {
        if (!mockInitialized) return false;
        data = mockDualData;
        return true;
    }
    
    bool readExtended(DualImuDataExtended& data) {
        if (!mockInitialized) return false;
        data = mockDualDataExtended;
        return true;
    }
    
    uint32_t getActualFrequency() const {
        return mockActualFrequency;
    }
    
    bool begin() { return init(); }
    bool isInitialized() const { return mockInitialized; }
    bool readSensors() { DualImuData dummy; return read(dummy); }
    
    float getAccelX() const { return mockDualData.imu1.accel.x; }
    float getAccelY() const { return mockDualData.imu1.accel.y; }
    float getAccelZ() const { return mockDualData.imu1.accel.z; }
    float getGyroX() const { return mockDualData.imu1.gyro.x; }
    float getGyroY() const { return mockDualData.imu1.gyro.y; }
    float getGyroZ() const { return mockDualData.imu1.gyro.z; }
    
    void setMockAccel(float x, float y, float z) {
        mockDualData.imu1.accel = {x, y, z};
        mockDualData.imu2.accel = {x, y, z};
        mockDualDataExtended.imu1.accel = {x, y, z};
        mockDualDataExtended.imu2.accel = {x, y, z};
    }
    
    void setMockGyro(float x, float y, float z) {
        mockDualData.imu1.gyro = {x, y, z};
        mockDualData.imu2.gyro = {x, y, z};
        mockDualDataExtended.imu1.gyro = {x, y, z};
        mockDualDataExtended.imu2.gyro = {x, y, z};
    }
    
    void setMockDualData(const DualImuData& data) {
        mockDualData = data;
    }
    
    void setMockDualDataExtended(const DualImuDataExtended& data) {
        mockDualDataExtended = data;
    }
    
    void setDataReady(bool ready) {
        mockDataReady = ready;
    }
    
    void setActualFrequency(uint32_t freq) {
        mockActualFrequency = freq;
    }
    
    void simulateFailure() {
        mockInitialized = false;
        mockDataReady = false;
    }
    
    void simulateSuccess() {
        // Don't set mockInitialized here - let init() do it
        mockDataReady = true;
    }
};

// Test fixture
TestMultiIMU* multiIMU;

void setUp(void) {
    multiIMU = new TestMultiIMU();
}

void tearDown(void) {
    delete multiIMU;
    multiIMU = nullptr;
}

// ========================================
// Constructor and Initialization Tests
// ========================================

void test_multi_imu_constructor_default_parameters(void) {
    // Test that constructor initializes with default values
    TestMultiIMU testIMU;
    
    // Should be able to get default frequency (constructor sets this)
    uint32_t freq = testIMU.getActualFrequency();
    TEST_ASSERT_EQUAL(960, freq); // Default frequency from mock
    
    // Should not be initialized yet
    TEST_ASSERT_FALSE(testIMU.isInitialized());
}

void test_multi_imu_initialization_success(void) {
    bool result = multiIMU->init();
    
    TEST_ASSERT_TRUE_MESSAGE(result, "MultiIMU initialization should succeed");
    TEST_ASSERT_TRUE_MESSAGE(multiIMU->isInitialized(), "MultiIMU should be marked as initialized");
}

void test_multi_imu_initialization_with_sync(void) {
    bool result = multiIMU->init(true);
    
    TEST_ASSERT_TRUE_MESSAGE(result, "MultiIMU initialization with sync should succeed");
    TEST_ASSERT_TRUE_MESSAGE(multiIMU->isInitialized(), "MultiIMU should be initialized with sync enabled");
}

void test_multi_imu_initialization_without_sync(void) {
    bool result = multiIMU->init(false);
    
    TEST_ASSERT_TRUE_MESSAGE(result, "MultiIMU initialization without sync should succeed");
    TEST_ASSERT_TRUE_MESSAGE(multiIMU->isInitialized(), "MultiIMU should be initialized with sync disabled");
}

void test_multi_imu_double_initialization(void) {
    // First initialization
    bool result1 = multiIMU->init();
    TEST_ASSERT_TRUE(result1);
    
    // Second initialization should still work
    bool result2 = multiIMU->init();
    TEST_ASSERT_TRUE_MESSAGE(result2, "Double initialization should not fail");
    TEST_ASSERT_TRUE_MESSAGE(multiIMU->isInitialized(), "MultiIMU should remain initialized");
}

// ========================================
// Data Ready and Reading Tests
// ========================================

void test_multi_imu_data_ready_before_init(void) {
    // Should not be ready before initialization
    bool ready = multiIMU->dataReady();
    TEST_ASSERT_FALSE_MESSAGE(ready, "Data should not be ready before initialization");
}

void test_multi_imu_data_ready_after_init(void) {
    multiIMU->init();
    
    bool ready = multiIMU->dataReady();
    TEST_ASSERT_TRUE_MESSAGE(ready, "Data should be ready after initialization");
}

void test_multi_imu_read_before_initialization(void) {
    TestMultiIMU::DualImuData data;
    
    bool result = multiIMU->read(data);
    TEST_ASSERT_FALSE_MESSAGE(result, "Read should fail before initialization");
}

void test_multi_imu_read_after_initialization(void) {
    multiIMU->init();
    TestMultiIMU::DualImuData data;
    
    bool result = multiIMU->read(data);
    TEST_ASSERT_TRUE_MESSAGE(result, "Read should succeed after initialization");
    
    // Verify default gravity values
    TEST_ASSERT_FLOAT_WITHIN(0.1f, 9.81f, data.imu1.accel.z);
    TEST_ASSERT_FLOAT_WITHIN(0.1f, 9.81f, data.imu2.accel.z);
    
    // Verify gyro values are near zero
    TEST_ASSERT_FLOAT_WITHIN(0.1f, 0.0f, data.imu1.gyro.x);
    TEST_ASSERT_FLOAT_WITHIN(0.1f, 0.0f, data.imu2.gyro.x);
}

void test_multi_imu_read_extended_data(void) {
    multiIMU->init();
    TestMultiIMU::DualImuDataExtended extData;
    
    bool result = multiIMU->readExtended(extData);
    TEST_ASSERT_TRUE_MESSAGE(result, "Extended read should succeed after initialization");
    
    // Verify extended data includes temperature
    TEST_ASSERT_FLOAT_WITHIN(5.0f, 25.0f, extData.imu1.temperature);
    TEST_ASSERT_FLOAT_WITHIN(5.0f, 25.0f, extData.imu2.temperature);
    
    // Verify timestamp is present
    TEST_ASSERT_GREATER_OR_EQUAL(0, extData.imu1.timestamp);
    TEST_ASSERT_GREATER_OR_EQUAL(0, extData.imu2.timestamp);
}

// ========================================
// Data Structure Validation Tests
// ========================================

void test_multi_imu_dual_data_structure_integrity(void) {
    multiIMU->init();
    
    // Set specific test values
    TestMultiIMU::DualImuData testData;
    testData.imu1.accel = {1.0f, 2.0f, 3.0f};
    testData.imu1.gyro = {10.0f, 20.0f, 30.0f};
    testData.imu2.accel = {4.0f, 5.0f, 6.0f};
    testData.imu2.gyro = {40.0f, 50.0f, 60.0f};
    
    multiIMU->setMockDualData(testData);
    
    TestMultiIMU::DualImuData readData;
    bool result = multiIMU->read(readData);
    
    TEST_ASSERT_TRUE(result);
    
    // Verify IMU1 data
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 1.0f, readData.imu1.accel.x);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 2.0f, readData.imu1.accel.y);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 3.0f, readData.imu1.accel.z);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 10.0f, readData.imu1.gyro.x);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 20.0f, readData.imu1.gyro.y);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 30.0f, readData.imu1.gyro.z);
    
    // Verify IMU2 data
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 4.0f, readData.imu2.accel.x);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 5.0f, readData.imu2.accel.y);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 6.0f, readData.imu2.accel.z);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 40.0f, readData.imu2.gyro.x);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 50.0f, readData.imu2.gyro.y);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 60.0f, readData.imu2.gyro.z);
}

void test_multi_imu_extended_data_structure_integrity(void) {
    multiIMU->init();
    
    // Set specific extended test values
    TestMultiIMU::DualImuDataExtended testData;
    testData.imu1.accel = {1.1f, 2.2f, 3.3f};
    testData.imu1.gyro = {11.1f, 22.2f, 33.3f};
    testData.imu1.temperature = 26.5f;
    testData.imu1.timestamp = 12345;
    testData.imu2.accel = {4.4f, 5.5f, 6.6f};
    testData.imu2.gyro = {44.4f, 55.5f, 66.6f};
    testData.imu2.temperature = 27.8f;
    testData.imu2.timestamp = 67890;
    
    multiIMU->setMockDualDataExtended(testData);
    
    TestMultiIMU::DualImuDataExtended readData;
    bool result = multiIMU->readExtended(readData);
    
    TEST_ASSERT_TRUE(result);
    
    // Verify IMU1 extended data
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 1.1f, readData.imu1.accel.x);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 26.5f, readData.imu1.temperature);
    TEST_ASSERT_EQUAL(12345, readData.imu1.timestamp);
    
    // Verify IMU2 extended data
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 6.6f, readData.imu2.accel.z);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 27.8f, readData.imu2.temperature);
    TEST_ASSERT_EQUAL(67890, readData.imu2.timestamp);
}

// ========================================
// Frequency Configuration Tests
// ========================================

void test_multi_imu_default_frequency(void) {
    uint32_t freq = multiIMU->getActualFrequency();
    TEST_ASSERT_EQUAL(960, freq); // Default mock frequency
}

void test_multi_imu_custom_frequency_configuration(void) {
    multiIMU->setActualFrequency(3840);
    
    uint32_t freq = multiIMU->getActualFrequency();
    TEST_ASSERT_EQUAL(3840, freq);
}

void test_multi_imu_frequency_boundary_values(void) {
    // Test very high frequency
    multiIMU->setActualFrequency(7680);
    TEST_ASSERT_EQUAL(7680, multiIMU->getActualFrequency());
    
    // Test very low frequency
    multiIMU->setActualFrequency(15);
    TEST_ASSERT_EQUAL(15, multiIMU->getActualFrequency());
    
    // Test common frequencies
    multiIMU->setActualFrequency(1920);
    TEST_ASSERT_EQUAL(1920, multiIMU->getActualFrequency());
}

// ========================================
// Error Handling and Edge Cases
// ========================================

void test_multi_imu_simulate_initialization_failure(void) {
    multiIMU->simulateFailure();
    
    bool result = multiIMU->init();
    TEST_ASSERT_FALSE_MESSAGE(result, "Initialization should fail when simulated");
    TEST_ASSERT_FALSE_MESSAGE(multiIMU->isInitialized(), "Should not be marked as initialized");
}

void test_multi_imu_read_after_failure(void) {
    multiIMU->init();
    multiIMU->simulateFailure();
    
    TestMultiIMU::DualImuData data;
    bool result = multiIMU->read(data);
    TEST_ASSERT_FALSE_MESSAGE(result, "Read should fail after simulated failure");
}

void test_multi_imu_data_ready_after_failure(void) {
    multiIMU->init();
    multiIMU->simulateFailure();
    
    bool ready = multiIMU->dataReady();
    TEST_ASSERT_FALSE_MESSAGE(ready, "Data should not be ready after failure");
}

void test_multi_imu_recovery_after_failure(void) {
    // Simulate failure
    multiIMU->simulateFailure();
    TEST_ASSERT_FALSE(multiIMU->init());
    
    // Simulate recovery
    multiIMU->simulateSuccess();
    bool result = multiIMU->init();
    TEST_ASSERT_TRUE_MESSAGE(result, "Should recover after simulated success");
    TEST_ASSERT_TRUE_MESSAGE(multiIMU->dataReady(), "Data should be ready after recovery");
}

// ========================================
// Mock Utility Tests
// ========================================

void test_multi_imu_mock_data_setting(void) {
    multiIMU->init();
    
    // Test individual sensor value setting
    multiIMU->setMockAccel(1.5f, 2.5f, 9.5f);
    multiIMU->setMockGyro(15.0f, 25.0f, 35.0f);
    
    TestMultiIMU::DualImuData data;
    multiIMU->read(data);
    
    // Verify both IMUs got the same values (mock behavior)
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 1.5f, data.imu1.accel.x);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 1.5f, data.imu2.accel.x);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 15.0f, data.imu1.gyro.x);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 15.0f, data.imu2.gyro.x);
}

void test_multi_imu_data_ready_control(void) {
    multiIMU->init();
    
    // Test data ready control
    multiIMU->setDataReady(false);
    TEST_ASSERT_FALSE(multiIMU->dataReady());
    
    multiIMU->setDataReady(true);
    TEST_ASSERT_TRUE(multiIMU->dataReady());
}

// ========================================
// Backward Compatibility Tests
// ========================================

void test_multi_imu_legacy_interface_compatibility(void) {
    // Test legacy begin() method
    bool result = multiIMU->begin();
    TEST_ASSERT_TRUE_MESSAGE(result, "Legacy begin() should work");
    
    // Test legacy readSensors() method
    bool readResult = multiIMU->readSensors();
    TEST_ASSERT_TRUE_MESSAGE(readResult, "Legacy readSensors() should work");
    
    // Test individual accessors
    float accelX = multiIMU->getAccelX();
    float gyroZ = multiIMU->getGyroZ();
    TEST_ASSERT_FLOAT_WITHIN(15.0f, 0.0f, accelX); // Should be reasonable value
    TEST_ASSERT_FLOAT_WITHIN(360.0f, 0.0f, gyroZ); // Should be reasonable value
}

// ========================================
// Integration Test Scenarios
// ========================================

void test_multi_imu_typical_usage_scenario(void) {
    // Simulate typical usage pattern
    
    // 1. Initialize
    bool initResult = multiIMU->init(true);
    TEST_ASSERT_TRUE(initResult);
    
    // 2. Check data ready
    bool ready = multiIMU->dataReady();
    TEST_ASSERT_TRUE(ready);
    
    // 3. Read multiple times
    for (int i = 0; i < 10; i++) {
        TestMultiIMU::DualImuData data;
        bool readResult = multiIMU->read(data);
        TEST_ASSERT_TRUE_MESSAGE(readResult, "Each read should succeed");
        
        // Verify reasonable data ranges
        TEST_ASSERT_FLOAT_WITHIN(50.0f, 0.0f, data.imu1.accel.x);
        TEST_ASSERT_FLOAT_WITHIN(50.0f, 0.0f, data.imu2.accel.x);
        TEST_ASSERT_FLOAT_WITHIN(1000.0f, 0.0f, data.imu1.gyro.y);
        TEST_ASSERT_FLOAT_WITHIN(1000.0f, 0.0f, data.imu2.gyro.y);
    }
}

void test_multi_imu_mixed_read_types(void) {
    multiIMU->init();
    
    // Alternate between regular and extended reads
    TestMultiIMU::DualImuData normalData;
    TestMultiIMU::DualImuDataExtended extendedData;
    
    bool result1 = multiIMU->read(normalData);
    bool result2 = multiIMU->readExtended(extendedData);
    bool result3 = multiIMU->read(normalData);
    
    TEST_ASSERT_TRUE(result1);
    TEST_ASSERT_TRUE(result2);
    TEST_ASSERT_TRUE(result3);
    
    // Verify data consistency
    TEST_ASSERT_FLOAT_WITHIN(0.001f, normalData.imu1.accel.x, extendedData.imu1.accel.x);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, normalData.imu2.gyro.z, extendedData.imu2.gyro.z);
}

// ========================================
// Test Runner Registration
// ========================================

int main() {
    UNITY_BEGIN();
    
    // Constructor and Initialization Tests
    RUN_TEST(test_multi_imu_constructor_default_parameters);
    RUN_TEST(test_multi_imu_initialization_success);
    RUN_TEST(test_multi_imu_initialization_with_sync);
    RUN_TEST(test_multi_imu_initialization_without_sync);
    RUN_TEST(test_multi_imu_double_initialization);
    
    // Data Ready and Reading Tests
    RUN_TEST(test_multi_imu_data_ready_before_init);
    RUN_TEST(test_multi_imu_data_ready_after_init);
    RUN_TEST(test_multi_imu_read_before_initialization);
    RUN_TEST(test_multi_imu_read_after_initialization);
    RUN_TEST(test_multi_imu_read_extended_data);
    
    // Data Structure Validation Tests
    RUN_TEST(test_multi_imu_dual_data_structure_integrity);
    RUN_TEST(test_multi_imu_extended_data_structure_integrity);
    
    // Frequency Configuration Tests
    RUN_TEST(test_multi_imu_default_frequency);
    RUN_TEST(test_multi_imu_custom_frequency_configuration);
    RUN_TEST(test_multi_imu_frequency_boundary_values);
    
    // Error Handling and Edge Cases
    RUN_TEST(test_multi_imu_simulate_initialization_failure);
    RUN_TEST(test_multi_imu_read_after_failure);
    RUN_TEST(test_multi_imu_data_ready_after_failure);
    RUN_TEST(test_multi_imu_recovery_after_failure);
    
    // Mock Utility Tests
    RUN_TEST(test_multi_imu_mock_data_setting);
    RUN_TEST(test_multi_imu_data_ready_control);
    
    // Backward Compatibility Tests
    RUN_TEST(test_multi_imu_legacy_interface_compatibility);
    
    // Integration Test Scenarios
    RUN_TEST(test_multi_imu_typical_usage_scenario);
    RUN_TEST(test_multi_imu_mixed_read_types);
    
    return UNITY_END();
}