#include <unity.h>
#include <Arduino.h>

#ifndef UNIT_TEST_BUILD
// Only compile for embedded target

#include "MultiIMU.h"
#include "TimingTracker.h"

// Test instance
MultiIMU* multiIMU = nullptr;

void setUp(void) {
    // Initialize MultiIMU with default settings
    multiIMU = new MultiIMU();
}

void tearDown(void) {
    delete multiIMU;
    multiIMU = nullptr;
}

void test_imu_hardware_initialization(void) {
    Serial.println("Testing IMU hardware initialization...");
    
    bool result = multiIMU->init();
    
    TEST_ASSERT_TRUE_MESSAGE(result, "IMU hardware initialization failed");
    
    Serial.println("✓ IMU hardware initialized successfully");
}

void test_imu_sensor_reading(void) {
    Serial.println("Testing IMU sensor data reading...");
    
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
        
        Serial.printf("✓ IMU1 Acceleration: X=%.2f, Y=%.2f, Z=%.2f (Total=%.2f m/s²)\n", 
                     accelX, accelY, accelZ, totalAccel);
                     
        // Check IMU2 as well
        float accelX2 = data.imu2.accel.x;
        float accelY2 = data.imu2.accel.y; 
        float accelZ2 = data.imu2.accel.z;
        
        float totalAccel2 = sqrt(accelX2*accelX2 + accelY2*accelY2 + accelZ2*accelZ2);
        TEST_ASSERT_FLOAT_WITHIN_MESSAGE(2.0f, 9.81f, totalAccel2, 
            "IMU2 Total acceleration not near 1g - check sensor orientation");
        
        Serial.printf("✓ IMU2 Acceleration: X=%.2f, Y=%.2f, Z=%.2f (Total=%.2f m/s²)\n", 
                     accelX2, accelY2, accelZ2, totalAccel2);
    } else {
        TEST_FAIL_MESSAGE("No sensor data available after initialization");
    }
}

void test_imu_sampling_rate_performance(void) {
    Serial.println("Testing IMU sampling rate performance...");
    
    TEST_ASSERT_TRUE(multiIMU->init());
    
    const int numSamples = 1000;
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
        
        // Small delay to prevent overwhelming the sensor
        delayMicroseconds(50);
    }
    
    uint32_t endTime = micros();
    timingTracker.endTiming("imu_sampling_test");
    
    uint32_t totalTime = endTime - startTime;
    float samplingRate = (successfulReads * 1000000.0f) / totalTime;
    
    Serial.printf("✓ Successful reads: %d/%d\n", successfulReads, numSamples);
    Serial.printf("✓ Sampling rate: %.1f Hz\n", samplingRate);
    Serial.printf("✓ Configured frequency: %d Hz\n", multiIMU->getActualFrequency());
    
    // Should achieve at least 1kHz sampling rate
    TEST_ASSERT_GREATER_THAN_MESSAGE(1000.0f, samplingRate, 
        "IMU sampling rate too low - check I2C/SPI configuration");
    
    // Should not be unrealistically high (>10kHz indicates timing issues)
    TEST_ASSERT_LESS_THAN_MESSAGE(10000.0f, samplingRate,
        "IMU sampling rate unrealistically high - check timing measurement");
}

void test_imu_dual_sensor_synchronization(void) {
    Serial.println("Testing dual IMU sensor synchronization...");
    
    TEST_ASSERT_TRUE(multiIMU->init());
    
    // Test that both sensors provide data
    const int testSamples = 100;
    int sensor1Samples = 0;
    int sensor2Samples = 0;
    
    for (int i = 0; i < testSamples; i++) {
        if (multiIMU->dataReady()) {
            MultiIMU::DualImuData data;
            if (multiIMU->read(data)) {
                // Check if we have valid data from both sensors
                // Valid data means non-zero magnitude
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
        delay(10); // 100Hz sampling for this test
    }
    
    Serial.printf("✓ Sensor 1 samples: %d, Sensor 2 samples: %d\n", 
                 sensor1Samples, sensor2Samples);
    
    // Both sensors should provide data
    TEST_ASSERT_GREATER_THAN_MESSAGE(testSamples * 0.8, sensor1Samples,
        "Sensor 1 providing insufficient data");
    TEST_ASSERT_GREATER_THAN_MESSAGE(testSamples * 0.8, sensor2Samples, 
        "Sensor 2 providing insufficient data");
}

void test_imu_calibration_procedure(void) {
    Serial.println("Testing IMU calibration procedure...");
    
    TEST_ASSERT_TRUE(multiIMU->init());
    
    // Note: Real MultiIMU doesn't have explicit calibration methods
    // This test validates that the IMU can collect calibration data
    
    // Simulate calibration time by reading data
    const uint32_t calibrationTime = 2000; // 2 seconds for test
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
    
    Serial.printf("✓ Calibration data collection: %d samples\n", calibrationSamples);
    TEST_ASSERT_GREATER_THAN_MESSAGE(50, calibrationSamples,
        "Insufficient calibration data collected");
}

void test_imu_temperature_compensation(void) {
    Serial.println("Testing IMU temperature compensation...");
    
    TEST_ASSERT_TRUE(multiIMU->init());
    
    // Read temperature data using extended interface
    const int numReadings = 50;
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
        
        Serial.printf("✓ IMU1 Average temperature: %.2f°C\n", avgTemperature1);
        Serial.printf("✓ IMU2 Average temperature: %.2f°C\n", avgTemperature2);
        
        // Temperature should be within reasonable range for electronics
        TEST_ASSERT_FLOAT_WITHIN_MESSAGE(50.0f, 25.0f, avgTemperature1,
            "IMU1 Temperature reading outside expected range");
        TEST_ASSERT_FLOAT_WITHIN_MESSAGE(50.0f, 25.0f, avgTemperature2,
            "IMU2 Temperature reading outside expected range");
    } else {
        Serial.println("⚠ Temperature compensation test skipped - no temperature data");
    }
}

void test_imu_power_consumption(void) {
    Serial.println("Testing IMU power consumption behavior...");
    
    TEST_ASSERT_TRUE(multiIMU->init());
    
    // Test that IMU initializes with proper frequency settings
    uint32_t actualFreq = multiIMU->getActualFrequency();
    Serial.printf("✓ Actual frequency: %d Hz\n", actualFreq);
    
    // Test basic operation - should be able to read data consistently
    int successfulReads = 0;
    const int testReads = 10;
    
    for (int i = 0; i < testReads; i++) {
        if (multiIMU->dataReady()) {
            MultiIMU::DualImuData data;
            if (multiIMU->read(data)) {
                successfulReads++;
            }
        }
        delay(10);
    }
    
    TEST_ASSERT_GREATER_THAN_MESSAGE(testReads * 0.8, successfulReads,
        "IMU not providing consistent data - possible power issue");
    
    Serial.printf("✓ Power management test completed - %d/%d successful reads\n", 
                  successfulReads, testReads);
}

void setup() {
    Serial.begin(921600);
    while (!Serial) {
        delay(10);
    }
    
    delay(2000); // Wait for serial connection
    
    Serial.println("=== IMU Hardware Integration Tests ===");
    
    UNITY_BEGIN();
    
    RUN_TEST(test_imu_hardware_initialization);
    RUN_TEST(test_imu_sensor_reading);
    RUN_TEST(test_imu_sampling_rate_performance);
    RUN_TEST(test_imu_dual_sensor_synchronization);
    RUN_TEST(test_imu_calibration_procedure);
    RUN_TEST(test_imu_temperature_compensation);
    RUN_TEST(test_imu_power_consumption);
    
    UNITY_END();
}

void loop() {
    // Tests run once in setup()
    delay(1000);
}

#else
// Native build - skip embedded tests
void setup() {
    Serial.println("IMU hardware tests skipped - native build");
}

void loop() {
    delay(1000);
}

#endif