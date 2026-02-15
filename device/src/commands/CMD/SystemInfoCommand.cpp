#include "SystemInfoCommand.h"
#include "../../compat/ArduinoCompat.h"

SystemInfoCommand::SystemInfoCommand(OrientationEstimator* estimator, AudioGenerator* audio, DataTracker* tracker, HomePositionManager* homePosMgr, DeadZone* deadZone)
    : BaseCommand("system_info"),
      orientationEstimator(estimator), 
      audioGenerator(audio),
      dataTracker(tracker),
      homePositionManager(homePosMgr),
      deadZone(deadZone) {
}

bool SystemInfoCommand::doExecute() {
    collectSystemInfo();
    setCompleted();
    return true;
}


void SystemInfoCommand::collectSystemInfo() {
    Logger &logger = getLogger();
    char buffer[100]; // Buffer for sprintf formatting
    results = "\n====== SYSTEM INFORMATION ======\n";
    
    // First, check IMU availability from MultiIMU
    results += "\n--- IMU AVAILABILITY STATUS ---\n";
    MultiIMU* multiIMU = orientationEstimator->getMultiIMU();
    if (multiIMU) {
        bool leftImuAvailable = multiIMU->isLeftImuAvailable();
        bool rightImuAvailable = multiIMU->isRightImuAvailable();
        uint8_t availableCount = multiIMU->getAvailableImuCount();
        
        results += "Left IMU:              " + String(leftImuAvailable ? "AVAILABLE" : "UNAVAILABLE") + "\n";
        results += "Right IMU:              " + String(rightImuAvailable ? "AVAILABLE" : "UNAVAILABLE") + "\n";
        results += "Mode:               ";
        
        if (availableCount == 2) {
            results += "DUAL IMU (full accuracy)\n";
        } else if (availableCount == 1) {
            results += "SINGLE IMU (reduced accuracy)\n";
        } else {
            results += "NO IMUS (SYSTEM FAILURE)\n";
        }
        results += "Available IMUs:     " + String(availableCount) + "/2\n";
    }
    
    // Then run detailed IMU diagnostics
    results += "\n--- IMU HARDWARE CHECK ---\n";
    bool imu1OK = checkIMUHealth(IMU_LEFT);
    bool imu2OK = checkIMUHealth(IMU_RIGHT);
    
    if (!imu1OK || !imu2OK) {
        results += "\n!!! WARNING: IMU HARDWARE ISSUE DETECTED !!!\n";
        if (!imu1OK) results += ">>> Left IMU is NOT responding correctly <<<\n";
        if (!imu2OK) results += ">>> Right IMU is NOT responding correctly <<<\n";
        results += "Check wiring connections and power supply!\n\n";
    } else {
        results += "Both IMUs responding correctly ✓\n";
    }
    
    // Performance Statistics
    unsigned long totalSamples, validSamples;
    orientationEstimator->getSamplingStatistics(totalSamples, validSamples);
    unsigned long elapsedTime = millis() / 1000;
    float actualUpdateRate = (elapsedTime > 0) ? (float)validSamples / elapsedTime : 0;
    
    results += "\n--- PERFORMANCE ---\n";
    results += "Target rate:        " + String(orientationEstimator->getActualFrequency()) + " Hz\n";
    results += "Actual rate:        " + String(actualUpdateRate, 1) + " Hz\n";
    results += "Samples Processed:  " + String(validSamples) + "/" + String(totalSamples);
    results += " (" + String((totalSamples > 0) ? (100.0f * validSamples / totalSamples) : 0.0f, 2) + "%)\n";
    results += "Runtime:            " + String(elapsedTime) + " seconds\n";
    logger.print(results);

    // Audio Performance
    results = "\n--- AUDIO PERFORMANCE ---\n";
    results += "Buffer Underruns:   " + String(audioGenerator->getUnderrunCount()) + "/" + 
               String(audioGenerator->getTotalBuffersWritten()) + " (" + 
               String(audioGenerator->getUnderrunPercentage(), 2) + "%)\n";
    results += "Master Volume:      " + String(audioGenerator->getVolume() * 100.0f, 0) + "%\n";
    results += "Dead Zone (Roll):   " + String(deadZone->getCurrentRollDeadzone(), 1) + " degrees\n";
    results += "Dead Zone (Pitch):  " + String(deadZone->getCurrentPitchDeadzone(), 1) + " degrees\n";
    
    // Memory Information
    results += "\n--- MEMORY ---\n";
    results += "Free Heap:          " + String(ESP_getFreeHeap()) + " bytes\n";
    results += "Total Heap:         " + String(ESP_getHeapSize()) + " bytes\n";
    results += "Min Free Heap:      " + String(ESP_getMinFreeHeap()) + " bytes\n";
    results += "Free PSRAM:         " + String(ESP_getFreePsram()) + " bytes\n";
    results += "Total PSRAM:        " + String(ESP_getPsramSize()) + " bytes\n";
    
    logger.print(results);

    // Bias Estimation
    results = "\n--- BIAS ESTIMATION ---\n";
    float accelBias1[3], gyroBias1[3], accelBias2[3], gyroBias2[3];
    orientationEstimator->getBiasValues(accelBias1, gyroBias1, accelBias2, gyroBias2);
    
    results += "Left IMU Bias:\n";
    sprintf(buffer, "  Accel: X=%9.6f Y=%9.6f Z=%9.6f g\n", 
            accelBias1[0], accelBias1[1], accelBias1[2]);
    results += buffer;
    sprintf(buffer, "  Gyro:  X=%9.6f Y=%9.6f Z=%9.6f dps\n", 
            gyroBias1[0], gyroBias1[1], gyroBias1[2]);
    results += buffer;
    
    results += "Right IMU Bias:\n";
    sprintf(buffer, "  Accel: X=%9.6f Y=%9.6f Z=%9.6f g\n", 
            accelBias2[0], accelBias2[1], accelBias2[2]);
    results += buffer;
    sprintf(buffer, "  Gyro:  X=%9.6f Y=%9.6f Z=%9.6f dps\n", 
            gyroBias2[0], gyroBias2[1], gyroBias2[2]);
    results += buffer;
    
    results += "Bias Valid:         " + String(orientationEstimator->isBiasValid() ? "YES" : "NO") + "\n";
    
    // Temperature
    float temp1, temp2;
    orientationEstimator->getTemperatures(temp1, temp2);
    sprintf(buffer, "\nTemperatures:       IMU1=%6.2f°C  IMU2=%6.2f°C\n", temp1, temp2);
    results += buffer;
    
    // Home Position
    results += "\n--- HOME POSITION ---\n";
    if (homePositionManager) {
        PitchRollYaw home = homePositionManager->getCurrentHomeOffset();

        // Check if home position has been set (any non-zero value indicates it was set)
        bool homePositionSet = (home.pitch != 0.0f || home.roll != 0.0f || home.yaw != 0.0f);

        if (homePositionSet) {
            sprintf(buffer, "Home: Pitch=%6.2f°  Roll=%6.2f°  Yaw=%6.2f°\n",
                    home.pitch, home.roll, home.yaw);
            results += buffer;
            results += "Status:             SET (readings are relative)\n";
        } else {
            results += "Status:             NOT SET (readings are absolute)\n";
        }
    } else {
        results += "Status:             NOT SET (readings are absolute)\n";
    }
    logger.print(results);
    
    // System State
    results = "\n--- SYSTEM STATE ---\n";
    results += "Init State:         ";
    switch (orientationEstimator->getInitState()) {
        case OrientationEstimator::InitState::NOT_INITIALIZED:
            results += "NOT_INITIALIZED\n";
            break;
        case OrientationEstimator::InitState::HARDWARE_INIT:
            results += "HARDWARE_INIT\n";
            break;
        case OrientationEstimator::InitState::READY:
            results += "READY\n";
            break;
    }
    
    results += "================================\n";
    getLogger().print(results);
}

bool SystemInfoCommand::checkIMUHealth(int imuNumber) {
    // Get access to the MultiIMU through OrientationEstimator
    MultiIMU* multiIMU = orientationEstimator->getMultiIMU();
    if (!multiIMU) return false;

    LSM6DSV16X* imu = (imuNumber == IMU_LEFT) ? multiIMU->getLeftImu() : multiIMU->getRightImu();
    if (!imu) return false;
    
    // Check 1: Verify WHO_AM_I register
    uint8_t whoami = 0;
    if (!imu->readRegister(0x0F, whoami)) {  // WHO_AM_I register
        results += "IMU " + String(imuNumber) + ": Failed to read WHO_AM_I register\n";
        return false;
    }
    
    if (whoami != 0x70) {  // Expected value for LSM6DSV16X
        results += "IMU " + String(imuNumber) + ": WHO_AM_I mismatch (got 0x" + 
                   String(whoami, HEX) + ", expected 0x70)\n";
        return false;
    }
    
    // Check 2: Try to read some data
    LSM6DSV16X::ImuData testData;
    bool dataValid = false;
    
    // Try multiple times to get valid data
    for (int i = 0; i < 10; i++) {
        if (imu->isDataReady() && imu->read(testData)) {
            // Check if data is reasonable (not all zeros, not saturated)
            if (testData.accel.x != 0.0f || testData.accel.y != 0.0f || testData.accel.z != 0.0f ||
                testData.gyro.x != 0.0f || testData.gyro.y != 0.0f || testData.gyro.z != 0.0f) {
                
                // Check if values are within reasonable ranges
                if (abs(testData.accel.x) < 50.0f && abs(testData.accel.y) < 50.0f && 
                    abs(testData.accel.z) < 50.0f && abs(testData.gyro.x) < 5000.0f && 
                    abs(testData.gyro.y) < 5000.0f && abs(testData.gyro.z) < 5000.0f) {
                    dataValid = true;
                    break;
                }
            }
        }
        delay(10);  // Wait a bit between attempts
    }
    
    if (!dataValid) {
        results += "IMU " + String(imuNumber) + ": No valid data received\n";
        return false;
    }
    
    // Check 3: Read temperature to verify sensor is alive
    float temp = 0.0f;
    LSM6DSV16X::ImuDataExtended extData;
    if (imu->readExtended(extData)) {
        temp = extData.temperature;
        if (temp < -40.0f || temp > 85.0f) {  // Outside operating range
            results += "IMU " + String(imuNumber) + ": Temperature out of range (" + 
                       String(temp, 1) + "°C)\n";
            return false;
        }
    }
    
    // IMU seems healthy
    results += "IMU " + String(imuNumber) + ": WHO_AM_I=0x" + String(whoami, HEX) + 
               ", Temp=" + String(temp, 1) + "°C, Data OK\n";
    return true;
}