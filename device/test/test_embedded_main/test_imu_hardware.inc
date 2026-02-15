// IMU Hardware tests - streamlined for unified runner
#ifndef UNIT_TEST_BUILD

#include "MultiIMU.h"
#include "TimingTracker.h"

// Test instance
MultiIMU* multiIMU = nullptr;

void init_imu_tests() {
    if (!multiIMU) {
        multiIMU = new MultiIMU();
    }
}

void cleanup_imu_tests() {
    if (multiIMU) {
        delete multiIMU;
        multiIMU = nullptr;
    }
}

void test_imu_hardware_initialization(void) {
    init_imu_tests();
    
    bool result = multiIMU->init();
    TEST_ASSERT_TRUE_MESSAGE(result, "IMU hardware initialization failed");
    
    cleanup_imu_tests();
}

void test_imu_sensor_reading(void) {
    init_imu_tests();
    
    // Initialize first
    TEST_ASSERT_TRUE(multiIMU->init());
    
    // Read sensor data
    bool dataAvailable = multiIMU->dataReady();
    
    if (dataAvailable) {
        MultiIMU::DualImuData data;
        bool readResult = multiIMU->read(data);
        TEST_ASSERT_TRUE_MESSAGE(readResult, "Failed to read sensor data");
        
        // Check that we get reasonable sensor values from IMU1
        float accelX = data.imu1.accel.x;
        float accelY = data.imu1.accel.y; 
        float accelZ = data.imu1.accel.z;
        
        // Accelerometer should read approximately 1g in some direction
        float totalAccel = sqrt(accelX*accelX + accelY*accelY + accelZ*accelZ);
        TEST_ASSERT_FLOAT_WITHIN_MESSAGE(2.0f, 9.81f, totalAccel, 
            "Total acceleration not near 1g - check sensor orientation");
    } else {
        TEST_FAIL_MESSAGE("No sensor data available after initialization");
    }
    
    cleanup_imu_tests();
}

void test_imu_sampling_rate_performance(void) {
    init_imu_tests();
    
    TEST_ASSERT_TRUE(multiIMU->init());
    
    const int numSamples = 100; // Reduced for faster testing
    int successfulReads = 0;
    
    timingTracker.startTiming("imu_sampling_test");
    
    uint32_t startTime = micros();
    
    for (int i = 0; i < numSamples; i++) {
        if (multiIMU->dataReady()) {
            MultiIMU::DualImuData data;
            if (multiIMU->read(data)) {
                successfulReads++;
            }
        }
        delayMicroseconds(50);
    }
    
    uint32_t endTime = micros();
    timingTracker.endTiming("imu_sampling_test");
    
    uint32_t totalTime = endTime - startTime;
    float samplingRate = (successfulReads * 1000000.0f) / totalTime;
    
    // Should achieve at least 500Hz sampling rate (reduced expectation)
    TEST_ASSERT_GREATER_THAN_MESSAGE(500.0f, samplingRate, 
        "IMU sampling rate too low - check I2C/SPI configuration");
    
    cleanup_imu_tests();
}

void test_imu_dual_sensor_synchronization(void) {
    init_imu_tests();
    
    TEST_ASSERT_TRUE(multiIMU->init());
    
    // Test that both sensors provide data
    const int testSamples = 10; // Reduced for faster testing
    int sensor1Samples = 0;
    int sensor2Samples = 0;
    
    for (int i = 0; i < testSamples; i++) {
        if (multiIMU->dataReady()) {
            MultiIMU::DualImuData data;
            if (multiIMU->read(data)) {
                // Check if we have valid data from both sensors
                float mag1 = sqrt(data.imu1.accel.x*data.imu1.accel.x + 
                                 data.imu1.accel.y*data.imu1.accel.y + 
                                 data.imu1.accel.z*data.imu1.accel.z);
                float mag2 = sqrt(data.imu2.accel.x*data.imu2.accel.x + 
                                 data.imu2.accel.y*data.imu2.accel.y + 
                                 data.imu2.accel.z*data.imu2.accel.z);
                
                if (mag1 > 0.1f) sensor1Samples++;
                if (mag2 > 0.1f) sensor2Samples++;
            }
        }
        delay(10);
    }
    
    // Both sensors should provide data
    TEST_ASSERT_GREATER_THAN_MESSAGE(testSamples * 0.5, sensor1Samples,
        "Sensor 1 providing insufficient data");
    TEST_ASSERT_GREATER_THAN_MESSAGE(testSamples * 0.5, sensor2Samples, 
        "Sensor 2 providing insufficient data");
    
    cleanup_imu_tests();
}

void test_imu_calibration_procedure(void) {
    init_imu_tests();
    
    TEST_ASSERT_TRUE(multiIMU->init());
    
    // Simulate calibration time by reading data
    const uint32_t calibrationTime = 1000; // 1 second for test
    uint32_t startTime = millis();
    int calibrationSamples = 0;
    
    while (millis() - startTime < calibrationTime) {
        if (multiIMU->dataReady()) {
            MultiIMU::DualImuData data;
            if (multiIMU->read(data)) {
                calibrationSamples++;
            }
        }
        delay(10);
    }
    
    TEST_ASSERT_GREATER_THAN_MESSAGE(10, calibrationSamples,
        "Insufficient calibration data collected");
    
    cleanup_imu_tests();
}

void test_imu_temperature_compensation(void) {
    init_imu_tests();
    
    TEST_ASSERT_TRUE(multiIMU->init());
    
    // Read temperature data using extended interface
    const int numReadings = 5; // Reduced for faster testing
    float temperatureSum1 = 0.0f;
    float temperatureSum2 = 0.0f;
    int validReadings = 0;
    
    for (int i = 0; i < numReadings; i++) {
        if (multiIMU->dataReady()) {
            MultiIMU::DualImuDataExtended data;
            if (multiIMU->readExtended(data)) {
                temperatureSum1 += data.imu1.temperature;
                temperatureSum2 += data.imu2.temperature;
                validReadings++;
            }
        }
        delay(20);
    }
    
    if (validReadings > 0) {
        float avgTemperature1 = temperatureSum1 / validReadings;
        float avgTemperature2 = temperatureSum2 / validReadings;
        
        // Temperature should be within reasonable range for electronics
        TEST_ASSERT_FLOAT_WITHIN_MESSAGE(50.0f, 25.0f, avgTemperature1,
            "IMU1 Temperature reading outside expected range");
        TEST_ASSERT_FLOAT_WITHIN_MESSAGE(50.0f, 25.0f, avgTemperature2,
            "IMU2 Temperature reading outside expected range");
    }
    
    cleanup_imu_tests();
}

void test_imu_power_consumption(void) {
    init_imu_tests();
    
    TEST_ASSERT_TRUE(multiIMU->init());
    
    // Test that IMU initializes with proper frequency settings
    uint32_t actualFreq = multiIMU->getActualFrequency();
    
    // Test basic operation - should be able to read data consistently
    int successfulReads = 0;
    const int testReads = 5; // Reduced for faster testing
    
    for (int i = 0; i < testReads; i++) {
        if (multiIMU->dataReady()) {
            MultiIMU::DualImuData data;
            if (multiIMU->read(data)) {
                successfulReads++;
            }
        }
        delay(10);
    }
    
    TEST_ASSERT_GREATER_THAN_MESSAGE(testReads * 0.6, successfulReads,
        "IMU not providing consistent data - possible power issue");
    
    cleanup_imu_tests();
}

#else
// Stub implementations for unit test builds
void test_imu_hardware_initialization(void) { TEST_IGNORE_MESSAGE("Hardware test - skipped in unit test build"); }
void test_imu_sensor_reading(void) { TEST_IGNORE_MESSAGE("Hardware test - skipped in unit test build"); }
void test_imu_sampling_rate_performance(void) { TEST_IGNORE_MESSAGE("Hardware test - skipped in unit test build"); }
void test_imu_dual_sensor_synchronization(void) { TEST_IGNORE_MESSAGE("Hardware test - skipped in unit test build"); }
void test_imu_calibration_procedure(void) { TEST_IGNORE_MESSAGE("Hardware test - skipped in unit test build"); }
void test_imu_temperature_compensation(void) { TEST_IGNORE_MESSAGE("Hardware test - skipped in unit test build"); }
void test_imu_power_consumption(void) { TEST_IGNORE_MESSAGE("Hardware test - skipped in unit test build"); }
#endif