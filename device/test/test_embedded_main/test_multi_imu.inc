// MultiIMU Hardware Integration tests - for unified runner
#ifndef UNIT_TEST_BUILD

#include "MultiIMU.h"
#include "TimingTracker.h"

// Test instance
MultiIMU* testMultiIMU = nullptr;

void init_multi_imu_tests() {
    if (!testMultiIMU) {
        // Use default configuration for testing
        testMultiIMU = new MultiIMU(960); // 960Hz target frequency
    }
}

void cleanup_multi_imu_tests() {
    if (testMultiIMU) {
        delete testMultiIMU;
        testMultiIMU = nullptr;
    }
}

void test_multi_imu_hardware_initialization(void) {
    init_multi_imu_tests();
    
    bool result = testMultiIMU->init(true);
    TEST_ASSERT_TRUE_MESSAGE(result, "MultiIMU hardware initialization failed");
    
    // Verify frequency configuration was applied
    uint32_t actualFreq = testMultiIMU->getActualFrequency();
    TEST_ASSERT_GREATER_THAN_MESSAGE(0, actualFreq, "Actual frequency should be greater than 0");
    TEST_ASSERT_LESS_OR_EQUAL_MESSAGE(7680, actualFreq, "Frequency should not exceed maximum ODR");
    
    cleanup_multi_imu_tests();
}

void test_multi_imu_dual_sensor_communication(void) {
    init_multi_imu_tests();
    
    // Initialize hardware
    TEST_ASSERT_TRUE(testMultiIMU->init(true));
    
    // Test data availability
    bool dataAvailable = testMultiIMU->dataReady();
    if (dataAvailable) {
        MultiIMU::DualImuData data;
        bool readResult = testMultiIMU->read(data);
        TEST_ASSERT_TRUE_MESSAGE(readResult, "Failed to read dual IMU data");
        
        // Verify both IMUs provide sensible data
        float accel1_magnitude = sqrt(data.imu1.accel.x * data.imu1.accel.x + 
                                     data.imu1.accel.y * data.imu1.accel.y + 
                                     data.imu1.accel.z * data.imu1.accel.z);
        float accel2_magnitude = sqrt(data.imu2.accel.x * data.imu2.accel.x + 
                                     data.imu2.accel.y * data.imu2.accel.y + 
                                     data.imu2.accel.z * data.imu2.accel.z);
        
        // Both accelerometers should read approximately 1g
        TEST_ASSERT_FLOAT_WITHIN_MESSAGE(5.0f, 9.81f, accel1_magnitude, 
            "IMU1 accelerometer magnitude not near 1g");
        TEST_ASSERT_FLOAT_WITHIN_MESSAGE(5.0f, 9.81f, accel2_magnitude, 
            "IMU2 accelerometer magnitude not near 1g");
            
        // Gyroscopes should be reasonably stable (within ±100 dps when stationary)
        TEST_ASSERT_FLOAT_WITHIN_MESSAGE(100.0f, 0.0f, data.imu1.gyro.x, 
            "IMU1 gyro X not stable");
        TEST_ASSERT_FLOAT_WITHIN_MESSAGE(100.0f, 0.0f, data.imu2.gyro.x, 
            "IMU2 gyro X not stable");
    } else {
        TEST_FAIL_MESSAGE("No data available from dual IMU sensors");
    }
    
    cleanup_multi_imu_tests();
}

void test_multi_imu_extended_data_reading(void) {
    init_multi_imu_tests();
    
    TEST_ASSERT_TRUE(testMultiIMU->init(true));
    
    if (testMultiIMU->dataReady()) {
        MultiIMU::DualImuDataExtended extData;
        bool result = testMultiIMU->readExtended(extData);
        TEST_ASSERT_TRUE_MESSAGE(result, "Failed to read extended dual IMU data");
        
        // Verify temperature readings are reasonable (0-70°C for electronics)
        TEST_ASSERT_FLOAT_WITHIN_MESSAGE(70.0f, 35.0f, extData.imu1.temperature,
            "IMU1 temperature reading outside reasonable range");
        TEST_ASSERT_FLOAT_WITHIN_MESSAGE(70.0f, 35.0f, extData.imu2.temperature,
            "IMU2 temperature reading outside reasonable range");
        
        // Verify timestamps are present and non-zero
        TEST_ASSERT_NOT_EQUAL_MESSAGE(0, extData.imu1.timestamp, 
            "IMU1 timestamp should not be zero");
        TEST_ASSERT_NOT_EQUAL_MESSAGE(0, extData.imu2.timestamp, 
            "IMU2 timestamp should not be zero");
            
        // Verify extended data includes same accelerometer data
        float accel1_mag = sqrt(extData.imu1.accel.x * extData.imu1.accel.x + 
                               extData.imu1.accel.y * extData.imu1.accel.y + 
                               extData.imu1.accel.z * extData.imu1.accel.z);
        TEST_ASSERT_FLOAT_WITHIN_MESSAGE(5.0f, 9.81f, accel1_mag,
            "Extended data accelerometer reading inconsistent");
    }
    
    cleanup_multi_imu_tests();
}

void test_multi_imu_sampling_rate_performance(void) {
    init_multi_imu_tests();
    
    TEST_ASSERT_TRUE(testMultiIMU->init(true));
    
    const int numSamples = 50; // Reduced for faster testing
    int successfulReads = 0;
    
    timingTracker.startTiming("multi_imu_sampling_test");
    
    uint32_t startTime = micros();
    
    for (int i = 0; i < numSamples; i++) {
        if (testMultiIMU->dataReady()) {
            MultiIMU::DualImuData data;
            if (testMultiIMU->read(data)) {
                successfulReads++;
            }
        }
        delayMicroseconds(100); // Brief delay between reads
    }
    
    uint32_t endTime = micros();
    timingTracker.endTiming("multi_imu_sampling_test");
    
    uint32_t totalTime = endTime - startTime;
    float samplingRate = (successfulReads * 1000000.0f) / totalTime;
    
    // Should achieve reasonable sampling rate
    TEST_ASSERT_GREATER_THAN_MESSAGE(100.0f, samplingRate, 
        "MultiIMU sampling rate too low - check SPI configuration");
    
    // Should successfully read most samples
    TEST_ASSERT_GREATER_THAN_MESSAGE(numSamples * 0.7, successfulReads,
        "Too many failed reads - check sensor communication");
    
    cleanup_multi_imu_tests();
}

void test_multi_imu_synchronization_accuracy(void) {
    init_multi_imu_tests();
    
    TEST_ASSERT_TRUE(testMultiIMU->init(true)); // Enable sync
    
    // Test multiple reads to check synchronization consistency
    const int numTests = 10;
    int synchronizedReads = 0;
    
    for (int i = 0; i < numTests; i++) {
        if (testMultiIMU->dataReady()) {
            MultiIMU::DualImuDataExtended data;
            if (testMultiIMU->readExtended(data)) {
                // Check if timestamps are close (within reasonable tolerance)
                uint32_t timestampDiff = abs((int32_t)(data.imu1.timestamp - data.imu2.timestamp));
                
                // Timestamps should be very close for synchronized sensors
                if (timestampDiff < 1000) { // Arbitrary tolerance
                    synchronizedReads++;
                }
            }
        }
        delay(10); // Small delay between tests
    }
    
    // Most reads should show good synchronization
    TEST_ASSERT_GREATER_THAN_MESSAGE(numTests * 0.6, synchronizedReads,
        "Poor synchronization between IMU sensors");
    
    cleanup_multi_imu_tests();
}

void test_multi_imu_frequency_configuration(void) {
    // Test different frequency configurations
    MultiIMU* testIMU_960 = new MultiIMU(960);
    MultiIMU* testIMU_3840 = new MultiIMU(3840);
    
    TEST_ASSERT_TRUE(testIMU_960->init(true));
    TEST_ASSERT_TRUE(testIMU_3840->init(true));
    
    uint32_t freq960 = testIMU_960->getActualFrequency();
    uint32_t freq3840 = testIMU_3840->getActualFrequency();
    
    // Verify frequencies are different and reasonable
    TEST_ASSERT_NOT_EQUAL_MESSAGE(freq960, freq3840, 
        "Different target frequencies should result in different actual frequencies");
    
    TEST_ASSERT_GREATER_OR_EQUAL_MESSAGE(480, freq960, 
        "960Hz target should result in at least 480Hz actual");
    TEST_ASSERT_LESS_OR_EQUAL_MESSAGE(1920, freq960, 
        "960Hz target should not exceed 1920Hz actual");
        
    TEST_ASSERT_GREATER_OR_EQUAL_MESSAGE(1920, freq3840,
        "3840Hz target should result in at least 1920Hz actual");
    TEST_ASSERT_LESS_OR_EQUAL_MESSAGE(7680, freq3840,
        "3840Hz target should not exceed 7680Hz actual");
    
    delete testIMU_960;
    delete testIMU_3840;
}

void test_multi_imu_concurrent_operations(void) {
    init_multi_imu_tests();
    
    TEST_ASSERT_TRUE(testMultiIMU->init(true));
    
    // Test mixing regular and extended reads
    const int numIterations = 5;
    
    for (int i = 0; i < numIterations; i++) {
        // Regular read
        if (testMultiIMU->dataReady()) {
            MultiIMU::DualImuData normalData;
            bool normalResult = testMultiIMU->read(normalData);
            TEST_ASSERT_TRUE(normalResult);
        }
        
        delay(5);
        
        // Extended read
        if (testMultiIMU->dataReady()) {
            MultiIMU::DualImuDataExtended extendedData;
            bool extendedResult = testMultiIMU->readExtended(extendedData);
            TEST_ASSERT_TRUE(extendedResult);
        }
        
        delay(5);
    }
    
    cleanup_multi_imu_tests();
}

void test_multi_imu_error_recovery(void) {
    init_multi_imu_tests();
    
    // Test re-initialization after potential errors
    bool firstInit = testMultiIMU->init(true);
    TEST_ASSERT_TRUE(firstInit);
    
    // Simulate some operations
    if (testMultiIMU->dataReady()) {
        MultiIMU::DualImuData data;
        testMultiIMU->read(data);
    }
    
    // Re-initialize (should not fail)
    bool secondInit = testMultiIMU->init(false); // Try without sync
    TEST_ASSERT_TRUE_MESSAGE(secondInit, "Re-initialization should succeed");
    
    // Verify still functional
    if (testMultiIMU->dataReady()) {
        MultiIMU::DualImuData data;
        bool readResult = testMultiIMU->read(data);
        TEST_ASSERT_TRUE_MESSAGE(readResult, "Should still be able to read after re-init");
    }
    
    cleanup_multi_imu_tests();
}

void test_multi_imu_memory_stability(void) {
    // Test multiple initialization/cleanup cycles for memory leaks
    const int cycles = 5;
    
    for (int i = 0; i < cycles; i++) {
        uint32_t freeBefore = ESP.getFreeHeap();
        
        MultiIMU* tempIMU = new MultiIMU(960);
        bool initResult = tempIMU->init(true);
        TEST_ASSERT_TRUE(initResult);
        
        // Do some operations
        if (tempIMU->dataReady()) {
            MultiIMU::DualImuData data;
            tempIMU->read(data);
        }
        
        delete tempIMU;
        
        uint32_t freeAfter = ESP.getFreeHeap();
        
        // Memory should not significantly decrease
        int32_t memoryDiff = (int32_t)freeBefore - (int32_t)freeAfter;
        TEST_ASSERT_LESS_THAN_MESSAGE(1000, memoryDiff, 
            "Significant memory leak detected in cycle");
    }
}

void test_multi_imu_availability_tracking(void) {
    init_multi_imu_tests();
    
    // Initialize hardware
    bool result = testMultiIMU->init(true);
    TEST_ASSERT_TRUE_MESSAGE(result, "MultiIMU initialization failed");
    
    // Test availability tracking functions
    bool imu1Available = testMultiIMU->isImu1Available();
    bool imu2Available = testMultiIMU->isImu2Available();
    uint8_t availableCount = testMultiIMU->getAvailableImuCount();
    
    // At least one IMU should be available for successful initialization
    TEST_ASSERT_TRUE_MESSAGE(imu1Available || imu2Available, 
        "At least one IMU should be available after successful init");
    
    // Available count should match the sum of individual availability
    uint8_t expectedCount = (imu1Available ? 1 : 0) + (imu2Available ? 1 : 0);
    TEST_ASSERT_EQUAL_MESSAGE(expectedCount, availableCount, 
        "Available count should match sum of individual IMU availability");
    
    // Count should be between 0 and 2
    TEST_ASSERT_GREATER_OR_EQUAL_MESSAGE(0, availableCount, 
        "Available count should be non-negative");
    TEST_ASSERT_LESS_OR_EQUAL_MESSAGE(2, availableCount, 
        "Available count should not exceed 2");
    
    // If both IMUs are available, we should be able to read dual data
    if (imu1Available && imu2Available) {
        TEST_ASSERT_EQUAL_MESSAGE(2, availableCount, 
            "Both IMUs available should result in count of 2");
        
        if (testMultiIMU->dataReady()) {
            MultiIMU::DualImuData data;
            bool readResult = testMultiIMU->read(data);
            TEST_ASSERT_TRUE_MESSAGE(readResult, 
                "Should be able to read data when both IMUs are available");
        }
    }
    
    cleanup_multi_imu_tests();
}

void test_multi_imu_single_sensor_operation(void) {
    init_multi_imu_tests();
    
    // Initialize hardware
    bool result = testMultiIMU->init(true);
    TEST_ASSERT_TRUE_MESSAGE(result, "MultiIMU initialization failed");
    
    uint8_t availableCount = testMultiIMU->getAvailableImuCount();
    
    // Test continues regardless of whether we have 1 or 2 IMUs
    // This tests that the system gracefully handles whatever is available
    if (availableCount >= 1) {
        // Should be able to read data with at least one IMU
        if (testMultiIMU->dataReady()) {
            MultiIMU::DualImuData data;
            bool readResult = testMultiIMU->read(data);
            TEST_ASSERT_TRUE_MESSAGE(readResult, 
                "Should be able to read data with available IMUs");
            
            // Test that at least one IMU provides sensible accelerometer data
            bool validData = false;
            
            if (testMultiIMU->isImu1Available()) {
                float accel1_magnitude = sqrt(data.imu1.accel.x * data.imu1.accel.x + 
                                             data.imu1.accel.y * data.imu1.accel.y + 
                                             data.imu1.accel.z * data.imu1.accel.z);
                if (accel1_magnitude > 5.0f && accel1_magnitude < 15.0f) {
                    validData = true;
                }
            }
            
            if (testMultiIMU->isImu2Available()) {
                float accel2_magnitude = sqrt(data.imu2.accel.x * data.imu2.accel.x + 
                                             data.imu2.accel.y * data.imu2.accel.y + 
                                             data.imu2.accel.z * data.imu2.accel.z);
                if (accel2_magnitude > 5.0f && accel2_magnitude < 15.0f) {
                    validData = true;
                }
            }
            
            TEST_ASSERT_TRUE_MESSAGE(validData, 
                "At least one available IMU should provide sensible accelerometer data");
        }
    } else {
        TEST_FAIL_MESSAGE("No IMUs available - hardware may be disconnected");
    }
    
    cleanup_multi_imu_tests();
}

void test_multi_imu_fault_tolerance(void) {
    init_multi_imu_tests();
    
    // Test that initialization can succeed even with potential single sensor failures
    bool result = testMultiIMU->init(true);
    TEST_ASSERT_TRUE_MESSAGE(result, "MultiIMU should initialize with available sensors");
    
    uint8_t availableCount = testMultiIMU->getAvailableImuCount();
    bool imu1Available = testMultiIMU->isImu1Available();
    bool imu2Available = testMultiIMU->isImu2Available();
    
    // System should be functional with at least one sensor
    TEST_ASSERT_GREATER_THAN_MESSAGE(0, availableCount, 
        "At least one IMU should be available for system operation");
    
    // Test system behavior based on available sensors
    if (availableCount == 2) {
        // Dual sensor mode - both should be available
        TEST_ASSERT_TRUE_MESSAGE(imu1Available, "IMU1 should be available in dual mode");
        TEST_ASSERT_TRUE_MESSAGE(imu2Available, "IMU2 should be available in dual mode");
        
        // Test that we can read extended data from both sensors
        if (testMultiIMU->dataReady()) {
            MultiIMU::DualImuDataExtended extData;
            bool extResult = testMultiIMU->readExtended(extData);
            TEST_ASSERT_TRUE_MESSAGE(extResult, "Should read extended data in dual mode");
        }
        
    } else if (availableCount == 1) {
        // Single sensor mode - exactly one should be available
        TEST_ASSERT_TRUE_MESSAGE(imu1Available != imu2Available, 
            "Exactly one IMU should be available in single sensor mode");
        
        // System should still function with degraded performance
        if (testMultiIMU->dataReady()) {
            MultiIMU::DualImuData data;
            bool readResult = testMultiIMU->read(data);
            TEST_ASSERT_TRUE_MESSAGE(readResult, 
                "Should be able to read data in single sensor mode");
        }
        
    } else {
        TEST_FAIL_MESSAGE("No sensors available - system cannot function");
    }
    
    // Test re-initialization maintains fault tolerance
    bool reinitResult = testMultiIMU->init(false); // Try without sync
    TEST_ASSERT_TRUE_MESSAGE(reinitResult, 
        "Re-initialization should maintain fault tolerance");
    
    // Availability should remain consistent after re-init
    uint8_t newAvailableCount = testMultiIMU->getAvailableImuCount();
    TEST_ASSERT_EQUAL_MESSAGE(availableCount, newAvailableCount, 
        "Available sensor count should be consistent after re-init");
    
    cleanup_multi_imu_tests();
}

#else
// Stub implementations for unit test builds
void test_multi_imu_hardware_initialization(void) { TEST_IGNORE_MESSAGE("Hardware test - skipped in unit test build"); }
void test_multi_imu_dual_sensor_communication(void) { TEST_IGNORE_MESSAGE("Hardware test - skipped in unit test build"); }
void test_multi_imu_extended_data_reading(void) { TEST_IGNORE_MESSAGE("Hardware test - skipped in unit test build"); }
void test_multi_imu_sampling_rate_performance(void) { TEST_IGNORE_MESSAGE("Hardware test - skipped in unit test build"); }
void test_multi_imu_synchronization_accuracy(void) { TEST_IGNORE_MESSAGE("Hardware test - skipped in unit test build"); }
void test_multi_imu_frequency_configuration(void) { TEST_IGNORE_MESSAGE("Hardware test - skipped in unit test build"); }
void test_multi_imu_concurrent_operations(void) { TEST_IGNORE_MESSAGE("Hardware test - skipped in unit test build"); }
void test_multi_imu_error_recovery(void) { TEST_IGNORE_MESSAGE("Hardware test - skipped in unit test build"); }
void test_multi_imu_memory_stability(void) { TEST_IGNORE_MESSAGE("Hardware test - skipped in unit test build"); }
void test_multi_imu_availability_tracking(void) { TEST_IGNORE_MESSAGE("Hardware test - skipped in unit test build"); }
void test_multi_imu_single_sensor_operation(void) { TEST_IGNORE_MESSAGE("Hardware test - skipped in unit test build"); }
void test_multi_imu_fault_tolerance(void) { TEST_IGNORE_MESSAGE("Hardware test - skipped in unit test build"); }
#endif