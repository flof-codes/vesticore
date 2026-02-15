#include "MultiIMU.h"
#include "driver/gpio.h"  // For gpio_reset_pin()
#include "../system/Logger.h"
#include "../system/TimingTracker.h"

MultiIMU::MultiIMU(uint32_t targetFreqHz,
                   bool enableSync,
                   const PinConfig& pinConfig,
                   LSM6DSV16X::AccelRange accelRange,
                   LSM6DSV16X::GyroRange gyroRange)
    : _pinConfig(pinConfig),
      _targetFreqHz(targetFreqHz),
      _actualFreqHz(0),
      _accelRange(accelRange),
      _gyroRange(gyroRange),
      _initialized(false),
      _enableSync(enableSync),
      _ledcChannel(MULTI_IMU_DEFAULT_LEDC_CHANNEL),
      _ledcResolution(MULTI_IMU_DEFAULT_LEDC_RESOLUTION),
      _ledcDutyCycle(1 << (MULTI_IMU_DEFAULT_LEDC_RESOLUTION - 1))  // 50% duty cycle
{
    // Initialize SPI and IMU pointers to nullptr
    for (int i = 0; i < 2; i++) {
        _spi[i] = nullptr;
        _imu[i] = nullptr;
        _imuAvailable[i] = false;
        _lastImuDataTime[i] = 0;
        _imuRestartAttempts[i] = 0;
    }
    // Find the nearest ODR setting
    _odrSetting = findNearestOdr(_targetFreqHz);
    _actualFreqHz = odrToFrequency(_odrSetting);

    // In ODR-triggered sync mode, 7.68 kHz is not allowed by the datasheet
    if (_enableSync && _odrSetting == LSM6DSV16X::OutputDataRate::ODR_7680HZ) {
        _odrSetting = LSM6DSV16X::OutputDataRate::ODR_3840HZ; // Fall back to next highest supported
        _actualFreqHz = odrToFrequency(_odrSetting);
        if (DEBUG_MULTI_IMU) LOG_INFO_SENSOR("Sync mode: 7.68 kHz not allowed; falling back to 3.84 kHz");
    }
}

MultiIMU::~MultiIMU() {
    // Clean up resources
    for (int i = 0; i < 2; i++) {
        if (_imu[i]) {
            delete _imu[i];
            _imu[i] = nullptr;
        }
    }
    
    // If we created the SPI instances, delete them
    for (int i = 0; i < 2; i++) {
        if (_spi[i]) {
            delete _spi[i];
            _spi[i] = nullptr;
        }
    }
}

bool MultiIMU::initSpi() {
    // CRITICAL FIX: GPIO39-42 are JTAG pins (MTCK, MTMS, MTDO, MTDI) on ESP32-S3
    // Must call gpio_reset_pin() to disconnect from JTAG before using as GPIO/SPI
    // This does NOT affect USB programming (which uses GPIO19/20)
    #ifdef CONFIG_IDF_TARGET_ESP32S3
    // Reset all JTAG pins used for left IMU SPI bus
    if (_pinConfig.left_cs == 41) {
        if(DEBUG_MULTI_IMU) LOG_INFO_SENSOR("Resetting JTAG pins for left IMU SPI...");
        gpio_reset_pin(GPIO_NUM_41);  // MTDO - CS pin
        gpio_set_direction(GPIO_NUM_41, GPIO_MODE_OUTPUT);
        gpio_set_level(GPIO_NUM_41, 1);  // CS idle = HIGH
        if(DEBUG_MULTI_IMU) LOG_INFO_SENSOR("  GPIO41 (MTDO) configured for CS");
    }
    if (_pinConfig.left_sclk == 42) {
        gpio_reset_pin(GPIO_NUM_42);  // MTDI - SCLK pin
        if(DEBUG_MULTI_IMU) LOG_INFO_SENSOR("  GPIO42 (MTDI) reset for SCLK");
    }
    if (_pinConfig.left_miso == 10) {
        // GPIO10 is not a JTAG pin, no reset needed
    }
    if (_pinConfig.left_mosi == 6) {
        // GPIO6 is not a JTAG pin, no reset needed
    }
    #endif

    // Create and initialize SPI instances
    #ifdef CONFIG_IDF_TARGET_ESP32S3
    _spi[0] = new SPIClass(FSPI);
    _spi[1] = new SPIClass(HSPI);
    #else
    // For older ESP32 cores
    _spi[0] = new SPIClass(1); // HSPI (SPI2)
    _spi[1] = new SPIClass(2); // VSPI (SPI3)
    #endif
    
    if (!_spi[0] || !_spi[1]) {
        if(DEBUG_MULTI_IMU) LOG_ERROR_SENSOR("Failed to create SPI instances");
        return false;
    }
    
    // Initialize SPI interfaces (index 0 = left, index 1 = right)
    _spi[0]->begin(_pinConfig.left_sclk, _pinConfig.left_miso, _pinConfig.left_mosi, -1);
    _spi[1]->begin(_pinConfig.right_sclk, _pinConfig.right_miso, _pinConfig.right_mosi, -1);

    // Create IMU instances
    _imu[IMU_LEFT] = new LSM6DSV16X(*_spi[0], _pinConfig.left_cs, _odrSetting, _accelRange, _gyroRange);
    _imu[IMU_RIGHT] = new LSM6DSV16X(*_spi[1], _pinConfig.right_cs, _odrSetting, _accelRange, _gyroRange);
    
    if (!_imu[IMU_LEFT] || !_imu[IMU_RIGHT]) {
        if(DEBUG_MULTI_IMU) LOG_ERROR_SENSOR("Failed to create IMU instances");
        return false;
    }
    
    return true;
}

LSM6DSV16X::OutputDataRate MultiIMU::findNearestOdr(uint32_t targetFreq) {
    struct OdrMapping {
        uint32_t freq;
        LSM6DSV16X::OutputDataRate odr;
    };
    
    // Define all available ODR frequencies and their enum values
    const OdrMapping odrMap[] = {
        {7680, LSM6DSV16X::OutputDataRate::ODR_7680HZ},
        {3840, LSM6DSV16X::OutputDataRate::ODR_3840HZ},
        {1920, LSM6DSV16X::OutputDataRate::ODR_1920HZ},
        {960,  LSM6DSV16X::OutputDataRate::ODR_960HZ},
        {480,  LSM6DSV16X::OutputDataRate::ODR_480HZ},
        {240,  LSM6DSV16X::OutputDataRate::ODR_240HZ},
        {120,  LSM6DSV16X::OutputDataRate::ODR_120HZ},
        {60,   LSM6DSV16X::OutputDataRate::ODR_60HZ},
        {30,   LSM6DSV16X::OutputDataRate::ODR_30HZ},
        {15,   LSM6DSV16X::OutputDataRate::ODR_15HZ},
        {8,    LSM6DSV16X::OutputDataRate::ODR_7_5HZ}  // Rounded up from 7.5Hz
    };
    
    // Find the closest match
    LSM6DSV16X::OutputDataRate bestMatch = LSM6DSV16X::OutputDataRate::ODR_960HZ;  // Default
    uint32_t smallestDiff = UINT32_MAX;
    
    for (const auto &mapping : odrMap) {
        uint32_t diff = (mapping.freq > targetFreq) ? 
                       (mapping.freq - targetFreq) : 
                       (targetFreq - mapping.freq);
        
        if (diff < smallestDiff) {
            smallestDiff = diff;
            bestMatch = mapping.odr;
        }
    }
    
    return bestMatch;
}

uint32_t MultiIMU::odrToFrequency(LSM6DSV16X::OutputDataRate odr) {
    switch (odr) {
        case LSM6DSV16X::OutputDataRate::ODR_7680HZ: return 7680;
        case LSM6DSV16X::OutputDataRate::ODR_3840HZ: return 3840;
        case LSM6DSV16X::OutputDataRate::ODR_1920HZ: return 1920;
        case LSM6DSV16X::OutputDataRate::ODR_960HZ:  return 960;
        case LSM6DSV16X::OutputDataRate::ODR_480HZ:  return 480;
        case LSM6DSV16X::OutputDataRate::ODR_240HZ:  return 240;
        case LSM6DSV16X::OutputDataRate::ODR_120HZ:  return 120;
        case LSM6DSV16X::OutputDataRate::ODR_60HZ:   return 60;
        case LSM6DSV16X::OutputDataRate::ODR_30HZ:   return 30;
        case LSM6DSV16X::OutputDataRate::ODR_15HZ:   return 15;
        case LSM6DSV16X::OutputDataRate::ODR_7_5HZ:  return 8;  // 7.5 rounded up
        default: return 0;
    }
}

bool MultiIMU::initIMU(uint8_t index) {
    if (index >= 2 || !_imu[index]) {
        return false;
    }
    
    const char* imuName = (index == IMU_LEFT) ? "Left IMU" : "Right IMU";
    
    // Try to initialize the IMU with retries
    int8_t counter = 0;
    while (!_imu[index]->init(_enableSync) && counter++ < MAX_INIT_RETRIES) {
        if(DEBUG_MULTI_IMU) LOGF_ERROR_SENSOR("Failed to initialize %s", imuName);
        delay(100);  // Retry initialization
    }

    if(counter >= MAX_INIT_RETRIES) {
        if(DEBUG_MULTI_IMU) LOGF_WARNING_SENSOR("%s initialization failed after %d attempts - continuing without %s",
                                         imuName, MAX_INIT_RETRIES, imuName);
        _imuAvailable[index] = false;
        return false;
    } else {
        if(DEBUG_MULTI_IMU) LOGF_INFO_SENSOR("%s initialized successfully", imuName);
        _imuAvailable[index] = true;
        _lastImuDataTime[index] = millis();  // Initialize watchdog timer
        return true;
    }
}

bool MultiIMU::init() {
    if (_initialized) {
        return true;
    }
    
    // Initialize SPI and create IMU instances
    if (!initSpi()) {
        if(DEBUG_MULTI_IMU) LOG_ERROR_SENSOR("Failed to initialize SPI");
        return false;
    }

    // Initialize both IMUs with ODR-triggered mode if _enableSync is true
    if(DEBUG_MULTI_IMU) LOGF_INFO_SENSOR("Initializing MultiIMU with %lu Hz frequency (actual: %lu Hz)",
                 _targetFreqHz, _actualFreqHz);

    // Try to initialize both IMUs
    initIMU(IMU_LEFT);  // Left IMU
    initIMU(IMU_RIGHT);  // Right IMU
    
    // Check if at least one IMU is available
    if(!_imuAvailable[IMU_LEFT] && !_imuAvailable[IMU_RIGHT]) {
        if(DEBUG_MULTI_IMU) LOG_ERROR_SENSOR("No IMUs available - MultiIMU initialization failed");
        return false;
    }
    
    // Reset restart attempt counters
    _imuRestartAttempts[IMU_LEFT] = 0;
    _imuRestartAttempts[IMU_RIGHT] = 0;
    
    // If using ODR-triggered mode, initialize the sync clock
    if (_enableSync) {
        if (!initSyncClock()) {
            if(DEBUG_MULTI_IMU) LOG_ERROR_SENSOR("Failed to initialize sync clock");
            return false;
        }
    }

    _initialized = true;
    if(DEBUG_MULTI_IMU) {
        LOGF_INFO_SENSOR("MultiIMU initialized successfully with %d/%d IMUs available",
                     getAvailableImuCount(), 2);
        if(_imuAvailable[IMU_LEFT] && _imuAvailable[IMU_RIGHT]) {
            LOG_INFO_SENSOR("Status: Dual IMU mode - full accuracy");
        } else if(_imuAvailable[IMU_LEFT]) {
            LOG_INFO_SENSOR("Status: Single IMU mode (Left IMU only) - reduced accuracy");
        } else if(_imuAvailable[IMU_RIGHT]) {
            LOG_INFO_SENSOR("Status: Single IMU mode (Right IMU only) - reduced accuracy");
        }
    }
    
    return true;
}

bool MultiIMU::initSyncClock() {
    if(DEBUG_MULTI_IMU) LOGF_INFO_SENSOR("Configuring LEDC Clock: Channel=%d, Freq=%lu Hz, Pin=%d",
                 _ledcChannel, _actualFreqHz, _pinConfig.sync_pin);

    if (ledcSetup(_ledcChannel, _actualFreqHz / 10, _ledcResolution) == 0) {
        if(DEBUG_MULTI_IMU) LOG_ERROR_SENSOR("Failed to setup LEDC timer!");
        return false;
    }

    ledcAttachPin(_pinConfig.sync_pin, _ledcChannel);
    ledcWrite(_ledcChannel, _ledcDutyCycle); // Start clock with 50% duty cycle

    if(DEBUG_MULTI_IMU) LOG_INFO_SENSOR("Sync Clock Initialized and Started");
    return true;
}

bool MultiIMU::updateSyncClock(uint32_t newImuFreqHz) {
    if (!_enableSync) {
        return true;  // Sync not enabled, nothing to do (not an error)
    }

    _actualFreqHz = newImuFreqHz;
    uint32_t syncClockFreq = _actualFreqHz / 10;  // Match initSyncClock() logic

    if(DEBUG_MULTI_IMU) {
        LOGF_INFO_SENSOR("Updating LEDC Sync Clock: %lu Hz (IMU: %lu Hz)",
                     syncClockFreq, _actualFreqHz);
    }

    // Reconfigure LEDC channel with new frequency
    if (ledcSetup(_ledcChannel, syncClockFreq, _ledcResolution) == 0) {
        if(DEBUG_MULTI_IMU) LOG_ERROR_SENSOR("Failed to update LEDC frequency!");
        return false;
    }

    // Maintain 50% duty cycle
    ledcWrite(_ledcChannel, _ledcDutyCycle);

    return true;
}



bool MultiIMU::checkIMUReady(uint8_t index, uint32_t currentTime) {
    if (index >= 2 || !_imuAvailable[index] || !_imu[index]) {
        return false;
    }
    
    bool isReady = _imu[index]->isDataReady();
    
    if (isReady) {
        // IMU is responding normally
        _lastImuDataTime[index] = currentTime;
        _imuRestartAttempts[index] = 0;  // Reset recovery attempts on success
    } else {
        // Check for timeout condition
        uint32_t timeSinceLastData = currentTime - _lastImuDataTime[index];
        
        if (timeSinceLastData > IMU_TIMEOUT_MS) {
            // IMU hasn't responded for too long
            if (_imuRestartAttempts[index] < MAX_INIT_RETRIES) {
                // Attempt recovery
                attemptIMURecovery(index);
            }
            // After max retries, IMU is considered failed (but we keep checking)
        }
    }
    
    return isReady;
}

bool MultiIMU::attemptIMURecovery(uint8_t index) {
    if (index >= 2 || !_imu[index]) {
        return false;
    }
    
    const char* imuName = (index == IMU_LEFT) ? "Left IMU" : "Right IMU";
    
    if(DEBUG_MULTI_IMU) {
        LOGF_WARNING_SENSOR("%s timeout detected, recovery attempt %d/%d",
                      imuName, _imuRestartAttempts[index] + 1, MAX_INIT_RETRIES);
    }

    // Attempt to reinitialize the IMU
    bool success = _imu[index]->init(_enableSync);
    _imuRestartAttempts[index]++;

    if (success) {
        _imuAvailable[index] = true;
        _lastImuDataTime[index] = millis();  // Reset timeout
        if(DEBUG_MULTI_IMU) LOGF_INFO_SENSOR("%s recovered successfully", imuName);
    } else {
        _imuAvailable[index] = false;
        if (_imuRestartAttempts[index] >= MAX_INIT_RETRIES) {
            if(DEBUG_MULTI_IMU) LOGF_WARNING_SENSOR("%s recovery failed after max attempts - marking as unavailable", imuName);
        }
    }
    
    return success;
}

bool MultiIMU::dataReady() {
    if (!_initialized) {
        return false;
    }

    static size_t debugCount = 0;
    debugCount++;

    uint32_t currentTime = millis();
    
    // For dual IMU mode, try multiple times to get both IMUs ready
    if (_imuAvailable[IMU_LEFT] && _imuAvailable[IMU_RIGHT]) {
        // Check both IMUs initially
        bool leftImuReady = checkIMUReady(IMU_LEFT, currentTime);
        bool rightImuReady = checkIMUReady(IMU_RIGHT, currentTime);
        
        // If both are ready immediately, return success
        if (leftImuReady && rightImuReady) {
            if (debugCount % 1000 == 0) {
            }
            return true;
        }

       
        // Otherwise, keep checking the one that wasn't ready
        for (uint16_t i = 0; i < MAX_SYNC_ATTEMPTS; i++) {
            currentTime = millis();
            
            // Only check the IMU that wasn't ready
            if (!leftImuReady) {
                leftImuReady = checkIMUReady(IMU_LEFT, currentTime);
            }
            if (!rightImuReady) {
                rightImuReady = checkIMUReady(IMU_RIGHT, currentTime);
            }
            
            // Both ready - success
            if (leftImuReady && rightImuReady) {
                return true;
            }
        }

        // After max attempts, log warning and return false
        if(DEBUG_MULTI_IMU) {
            LOGF_WARNING_SENSOR("IMU sync mismatch after %d attempts - Left:%d, Right:%d",
                        MAX_SYNC_ATTEMPTS, leftImuReady, rightImuReady);
        }
        return false;
        
    } else {
        // Single IMU mode - just check once
        if (_imuAvailable[IMU_LEFT]) {
            return checkIMUReady(IMU_LEFT, currentTime);
        } else if (_imuAvailable[IMU_RIGHT]) {
            return checkIMUReady(IMU_RIGHT, currentTime);
        } else {
            // No IMUs available
            return false;
        }
    }
}

bool MultiIMU::checkAndRead(DualImuData &data) {
    // Note: Timing is done by caller (OrientationEstimator) to avoid duplicate overhead

    if (!_initialized) {
        return false;
    }

    uint32_t currentTime = millis();
    bool leftImuSuccess = false;
    bool rightImuSuccess = false;
    bool leftImuDataFetched = false;
    bool rightImuDataFetched = false;

    // For dual IMU mode, use combined checkAndRead for efficiency
    if (_imuAvailable[IMU_LEFT] && _imuAvailable[IMU_RIGHT]) {
        // Try to read both IMUs using combined check+read (saves SPI transactions)
        leftImuSuccess = _imu[IMU_LEFT]->checkAndRead(data.left);
        if (leftImuSuccess) {
            leftImuDataFetched = true;
            _lastImuDataTime[IMU_LEFT] = currentTime;
        }

        rightImuSuccess = _imu[IMU_RIGHT]->checkAndRead(data.right);
        if (rightImuSuccess) {
            rightImuDataFetched = true;
            _lastImuDataTime[IMU_RIGHT] = currentTime;
        }

        // Neither IMU ready on first check
        if (!leftImuDataFetched && !rightImuDataFetched) {
            COUNTER_INCREMENT(COUNTER_IDX_IMU_NONE);
            return false;
        }

        // Both ready on first check (synced case)
        if (leftImuDataFetched && rightImuDataFetched) {
            COUNTER_INCREMENT(COUNTER_IDX_IMU_SYNCED);
            return true;
        }

        // One ready, wait for the other (retry to recover sync)
        for (uint16_t i = 0; i < MAX_SYNC_ATTEMPTS; i++) {
            if (!leftImuDataFetched) {
                leftImuSuccess = _imu[IMU_LEFT]->checkAndRead(data.left);
                if (leftImuSuccess) {
                    leftImuDataFetched = true;
                    _lastImuDataTime[IMU_LEFT] = millis();
                }
            }

            if (!rightImuDataFetched) {
                rightImuSuccess = _imu[IMU_RIGHT]->checkAndRead(data.right);
                if (rightImuSuccess) {
                    rightImuDataFetched = true;
                    _lastImuDataTime[IMU_RIGHT] = millis();
                }
            }

            if (leftImuDataFetched && rightImuDataFetched) {
                COUNTER_INCREMENT(COUNTER_IDX_IMU_RECOVERED);
                return true;
            }
        }

        // After max attempts, only got partial data (one IMU)
        COUNTER_INCREMENT(COUNTER_IDX_IMU_PARTIAL);
        if(DEBUG_MULTI_IMU) {
            static size_t counter = 0;
            counter++;
            if(counter%1000 == 0)
            LOGF_WARNING_SENSOR("IMU sync timeout - Left IMU fetched:%d, Right IMU fetched:%d",
                          leftImuDataFetched, rightImuDataFetched);
        }
        return false;

    } else if (_imuAvailable[IMU_LEFT] && !_imuAvailable[IMU_RIGHT]) {
        // Single IMU mode (Left IMU only) - use combined checkAndRead
        leftImuSuccess = _imu[IMU_LEFT]->checkAndRead(data.left);
        if (leftImuSuccess) {
            data.right = data.left;  // Duplicate data
            _lastImuDataTime[IMU_LEFT] = currentTime;
        }
        return leftImuSuccess;

    } else if (!_imuAvailable[IMU_LEFT] && _imuAvailable[IMU_RIGHT]) {
        // Single IMU mode (Right IMU only) - use combined checkAndRead
        rightImuSuccess = _imu[IMU_RIGHT]->checkAndRead(data.right);
        if (rightImuSuccess) {
            data.left = data.right;  // Duplicate data
            _lastImuDataTime[IMU_RIGHT] = currentTime;
        }
        return rightImuSuccess;

    } else {
        // No IMUs available
        return false;
    }
}

bool MultiIMU::checkAndReadParallel(DualImuData &data) {
    if (!_initialized) {
        return false;
    }

    // Only works in dual IMU mode
    if (!_imuAvailable[IMU_LEFT] || !_imuAvailable[IMU_RIGHT]) {
        // Fall back to sequential for single IMU
        return checkAndRead(data);
    }

    uint32_t currentTime = millis();

    // Phase 1: Queue both SPI reads (non-blocking, ~2-4 µs each)
    bool leftQueued = _imu[IMU_LEFT]->queueBurstRead();
    bool rightQueued = _imu[IMU_RIGHT]->queueBurstRead();

    if (!leftQueued && !rightQueued) {
        COUNTER_INCREMENT(COUNTER_IDX_IMU_NONE);
        return false;
    }

    // Phase 2: Poll both until complete (true parallel wait)
    bool leftComplete = !leftQueued;   // Already complete if not queued
    bool rightComplete = !rightQueued;

    // Poll with timeout (~100µs max - typical SPI transfer is ~15-20µs at 10MHz)
    for (uint16_t i = 0; i < 200 && (!leftComplete || !rightComplete); i++) {
        if (!leftComplete) {
            leftComplete = _imu[IMU_LEFT]->checkBurstReadComplete();
        }
        if (!rightComplete) {
            rightComplete = _imu[IMU_RIGHT]->checkBurstReadComplete();
        }
    }

    // Phase 3: Parse results from completed transfers
    bool leftOk = leftComplete && _imu[IMU_LEFT]->parseAsyncResult(data.left);
    bool rightOk = rightComplete && _imu[IMU_RIGHT]->parseAsyncResult(data.right);

    // Update timestamps on success
    if (leftOk) _lastImuDataTime[IMU_LEFT] = currentTime;
    if (rightOk) _lastImuDataTime[IMU_RIGHT] = currentTime;

    if (leftOk && rightOk) {
        COUNTER_INCREMENT(COUNTER_IDX_IMU_SYNCED);
        return true;
    }

    // At least one IMU failed (data not ready or SPI error)
    if (leftOk || rightOk) {
        COUNTER_INCREMENT(COUNTER_IDX_IMU_PARTIAL);
    } else {
        COUNTER_INCREMENT(COUNTER_IDX_IMU_NONE);
    }
    return false;
}

bool MultiIMU::read(DualImuData &data) {
    if (!_initialized) {
        return false;
    }
    
    bool leftImuSuccess = false;
    bool rightImuSuccess = false;
    
    // Read from Left IMU if available
    if (_imuAvailable[IMU_LEFT]) {
        leftImuSuccess = _imu[IMU_LEFT]->read(data.left);

        // If read failed (including SPI failure detection in LSM6DSV16X), mark for recovery
        if (!leftImuSuccess) {
            if(DEBUG_MULTI_IMU) LOG_WARNING_SENSOR("Left IMU read failed - will attempt recovery");
            _imuAvailable[IMU_LEFT] = false;  // Mark IMU as failed
            _imuRestartAttempts[IMU_LEFT] = 0;  // Reset for recovery attempt
        }
    }

    // Read from Right IMU if available
    if (_imuAvailable[IMU_RIGHT]) {
        rightImuSuccess = _imu[IMU_RIGHT]->read(data.right);

        // If read failed (including SPI failure detection in LSM6DSV16X), mark for recovery
        if (!rightImuSuccess) {
            if(DEBUG_MULTI_IMU) LOG_WARNING_SENSOR("Right IMU read failed - will attempt recovery");
            _imuAvailable[IMU_RIGHT] = false;  // Mark IMU as failed
            _imuRestartAttempts[IMU_RIGHT] = 0;  // Reset for recovery attempt
        }
    }
    
    // Handle different scenarios
    if (_imuAvailable[IMU_LEFT] && _imuAvailable[IMU_RIGHT]) {
        // Dual IMU mode - both must succeed
        return leftImuSuccess && rightImuSuccess;
    } else if (_imuAvailable[IMU_LEFT] && !_imuAvailable[IMU_RIGHT]) {
        // Single IMU mode (Left IMU only) - duplicate Left IMU data to IMU2
        if (leftImuSuccess) {
            data.right = data.left;  // Copy Left IMU data to Right IMU structure
        }
        return leftImuSuccess;
    } else if (!_imuAvailable[IMU_LEFT] && _imuAvailable[IMU_RIGHT]) {
        // Single IMU mode (Right IMU only) - duplicate Right IMU data to IMU1
        if (rightImuSuccess) {
            data.left = data.right;  // Copy Right IMU data to Left IMU structure
        }
        return rightImuSuccess;
    }
    
    // No IMUs available
    return false;
}

bool MultiIMU::readExtended(DualImuDataExtended &data) {
    if (!_initialized) {
        return false;
    }
    
    bool leftImuSuccess = false;
    bool rightImuSuccess = false;
    
    // Read extended data from Left IMU if available
    if (_imuAvailable[IMU_LEFT]) {
        leftImuSuccess = _imu[IMU_LEFT]->readExtended(data.left);
    }
    
    // Read extended data from Right IMU if available
    if (_imuAvailable[IMU_RIGHT]) {
        rightImuSuccess = _imu[IMU_RIGHT]->readExtended(data.right);
    }
    
    // Handle different scenarios
    if (_imuAvailable[IMU_LEFT] && _imuAvailable[IMU_RIGHT]) {
        // Dual IMU mode - both must succeed
        return leftImuSuccess && rightImuSuccess;
    } else if (_imuAvailable[IMU_LEFT] && !_imuAvailable[IMU_RIGHT]) {
        // Single IMU mode (Left IMU only) - duplicate Left IMU data to IMU2
        if (leftImuSuccess) {
            data.right = data.left;  // Copy Left IMU data to Right IMU structure
        }
        return leftImuSuccess;
    } else if (!_imuAvailable[IMU_LEFT] && _imuAvailable[IMU_RIGHT]) {
        // Single IMU mode (Right IMU only) - duplicate Right IMU data to IMU1
        if (rightImuSuccess) {
            data.left = data.right;  // Copy Right IMU data to Left IMU structure
        }
        return rightImuSuccess;
    }
    
    // No IMUs available
    return false;
}

uint32_t MultiIMU::getActualFrequency() const {
    return _actualFreqHz;
}

uint32_t MultiIMU::setOutputDataRate(uint32_t targetFreqHz) {
    // Find nearest supported ODR
    LSM6DSV16X::OutputDataRate newOdr = findNearestOdr(targetFreqHz);

    // Update both IMUs if available
    if (_imuAvailable[IMU_LEFT] && _imu[IMU_LEFT]) {
        _imu[IMU_LEFT]->setOutputDataRate(newOdr);
    }
    if (_imuAvailable[IMU_RIGHT] && _imu[IMU_RIGHT]) {
        _imu[IMU_RIGHT]->setOutputDataRate(newOdr);
    }

    // Update stored settings
    _odrSetting = newOdr;
    _actualFreqHz = odrToFrequency(newOdr);
    _targetFreqHz = targetFreqHz;

    // Update sync clock to match new IMU frequency (internal implementation detail)
    updateSyncClock(_actualFreqHz);

    return _actualFreqHz;
}
