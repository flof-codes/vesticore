#ifndef MOCK_MULTI_IMU_H
#define MOCK_MULTI_IMU_H

#include <Arduino.h>

class MockMultiIMU {
public:
    // Mock data structures matching LSM6DSV16X interface
    struct AccelData {
        float x; // g (gravitational acceleration)
        float y;
        float z;
    };

    struct GyroData {
        float x; // degrees per second (dps)
        float y;
        float z;
    };

    struct ImuData {
        AccelData accel;
        GyroData gyro;
    };

    struct ImuDataExtended {
        AccelData accel;
        GyroData gyro;
        float temperature;  // Temperature in degrees Celsius
        uint32_t timestamp; // Internal timestamp value
    };

    // Mock dual IMU structures matching MultiIMU interface
    struct DualImuData {
        ImuData imu1;
        ImuData imu2;
    };

    struct DualImuDataExtended {
        ImuDataExtended imu1;
        ImuDataExtended imu2;
    };

private:
    bool mockInitialized = false;
    bool mockDataReady = true;
    uint32_t mockActualFrequency = 960;
    
    // Mock sensor data
    DualImuData mockDualData;
    DualImuDataExtended mockDualDataExtended;

public:
    MockMultiIMU() {
        // Initialize with default values
        mockDualData.imu1.accel = {0.0f, 0.0f, 9.81f};  // Default gravity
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
    
    // Interface matching real MultiIMU
    bool init(bool enableSync = true) {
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
    
    // Legacy methods for backward compatibility with existing tests
    bool begin() {
        return init();
    }
    
    bool isInitialized() const {
        return mockInitialized;
    }
    
    bool readSensors() {
        DualImuData dummy;
        return read(dummy);
    }
    
    // Individual accessor methods for backward compatibility
    float getAccelX() const { return mockDualData.imu1.accel.x; }
    float getAccelY() const { return mockDualData.imu1.accel.y; }
    float getAccelZ() const { return mockDualData.imu1.accel.z; }
    
    float getGyroX() const { return mockDualData.imu1.gyro.x; }
    float getGyroY() const { return mockDualData.imu1.gyro.y; }
    float getGyroZ() const { return mockDualData.imu1.gyro.z; }
    
    // Test utilities - methods to set mock data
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
        mockInitialized = true;
        mockDataReady = true;
    }
};

#endif // MOCK_MULTI_IMU_H