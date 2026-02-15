#ifndef MULTI_IMU_H
#define MULTI_IMU_H

#include "../compat/ArduinoCompat.h"
#include "../compat/SPICompat.h"
#include "LSM6DSV16X.h"
#include "../system/PinConfig.h"

// Default pin values from PinConfig.h
#define MULTI_IMU_DEFAULT_LEFT_MOSI_PIN    PIN_IMU_LEFT_MOSI
#define MULTI_IMU_DEFAULT_LEFT_SCLK_PIN    PIN_IMU_LEFT_SCLK
#define MULTI_IMU_DEFAULT_LEFT_MISO_PIN    PIN_IMU_LEFT_MISO
#define MULTI_IMU_DEFAULT_LEFT_CS_PIN      PIN_IMU_LEFT_CS

#define MULTI_IMU_DEFAULT_RIGHT_MOSI_PIN   PIN_IMU_RIGHT_MOSI
#define MULTI_IMU_DEFAULT_RIGHT_SCLK_PIN   PIN_IMU_RIGHT_SCLK
#define MULTI_IMU_DEFAULT_RIGHT_MISO_PIN   PIN_IMU_RIGHT_MISO
#define MULTI_IMU_DEFAULT_RIGHT_CS_PIN     PIN_IMU_RIGHT_CS

#define MULTI_IMU_DEFAULT_SYNC_PIN         PIN_IMU_SYNC
#define MULTI_IMU_DEFAULT_LEDC_CHANNEL     0
#define MULTI_IMU_DEFAULT_LEDC_RESOLUTION  10

#define DEBUG_MULTI_IMU 0 // Set to 1 to enable debug prints (WARNING: causes blocking in 4kHz loop)

// IMU indices
#define IMU_LEFT 0
#define IMU_RIGHT 1

class MultiIMU {
public:
    /**
     * HARDWARE REQUIREMENT:
     * The sync_pin MUST be physically connected to the INT2 pin
     * of both LSM6DSV16X IMUs for ODR-triggered synchronization to work. Without
     * this wiring, sync mode will not function.
     */
    // Combined data structure for both IMUs
    struct DualImuData {
        LSM6DSV16X::ImuData left;
        LSM6DSV16X::ImuData right;
    };

    // Extended data structure including temperature and timestamp
    struct DualImuDataExtended {
        LSM6DSV16X::ImuDataExtended left;
        LSM6DSV16X::ImuDataExtended right;
    };

    // Pin configuration structure
    struct PinConfig {
        // Left IMU pins
        uint8_t left_mosi;
        uint8_t left_miso;
        uint8_t left_sclk;
        uint8_t left_cs;

        // Right IMU pins
        uint8_t right_mosi;
        uint8_t right_miso;
        uint8_t right_sclk;
        uint8_t right_cs;

        // Sync pin
        uint8_t sync_pin;

        // Constructor with defaults
        PinConfig(
            uint8_t left_mosi = MULTI_IMU_DEFAULT_LEFT_MOSI_PIN,
            uint8_t left_miso = MULTI_IMU_DEFAULT_LEFT_MISO_PIN,
            uint8_t left_sclk = MULTI_IMU_DEFAULT_LEFT_SCLK_PIN,
            uint8_t left_cs = MULTI_IMU_DEFAULT_LEFT_CS_PIN,
            uint8_t right_mosi = MULTI_IMU_DEFAULT_RIGHT_MOSI_PIN,
            uint8_t right_miso = MULTI_IMU_DEFAULT_RIGHT_MISO_PIN,
            uint8_t right_sclk = MULTI_IMU_DEFAULT_RIGHT_SCLK_PIN,
            uint8_t right_cs = MULTI_IMU_DEFAULT_RIGHT_CS_PIN,
            uint8_t sync_pin = MULTI_IMU_DEFAULT_SYNC_PIN
        ) : left_mosi(left_mosi), left_miso(left_miso), left_sclk(left_sclk), left_cs(left_cs),
            right_mosi(right_mosi), right_miso(right_miso), right_sclk(right_sclk), right_cs(right_cs),
            sync_pin(sync_pin) {}
    };

    /**
     * Constructor for MultiIMU
     * 
     * @param targetFreqHz Desired sampling frequency in Hz
     * @param enableSync Enable synchronization between IMUs
     * @param pinConfig Pin configuration for the IMUs (optional)
     * @param accelRange Accelerometer range to use for both IMUs
     * @param gyroRange Gyroscope range to use for both IMUs
     */
    MultiIMU(uint32_t targetFreqHz = 960,
             bool enableSync = false,
             const PinConfig& pinConfig = PinConfig(),
             LSM6DSV16X::AccelRange accelRange = LSM6DSV16X::AccelRange::RANGE_4G,
             LSM6DSV16X::GyroRange gyroRange = LSM6DSV16X::GyroRange::RANGE_2000DPS);

    /**
     * Destructor for MultiIMU
     */
    ~MultiIMU();

    /**
     * Initialize both IMUs and the synchronization clock
     * 
     * @return true if initialization successful
     */
    bool init();

    /**
     * Check if both IMUs have new data available
     * 
     * @return true if both IMUs have data ready
     */
    bool dataReady();
    
    /**
     * Optimized check and read operation that fetches data as soon as available
     * Reduces redundant polling by fetching data immediately when first IMU is ready
     * In dual IMU mode: Reads first IMU as soon as ready, then waits for second
     * In single IMU mode: Reads immediately when available IMU is ready
     * 
     * @param data Reference to a DualImuData struct to store the results
     * @return true if data from all available IMUs has been successfully read
     */
    bool checkAndRead(DualImuData &data);

    /**
     * Parallel check and read using async SPI transactions
     * Queues both IMU reads simultaneously, then waits for results.
     * Reduces total read time from ~90µs to ~45-50µs.
     *
     * @param data Reference to a DualImuData struct to store the results
     * @return true if data from both IMUs has been successfully read
     */
    bool checkAndReadParallel(DualImuData &data);

    /**
     * Read data from both IMUs
     * 
     * @param data Reference to a DualImuData struct to store the results
     * @return true if data was read successfully
     */
    bool read(DualImuData &data);
    
    /**
     * Read extended data from both IMUs including temperature and timestamp
     * 
     * @param data Reference to a DualImuDataExtended struct to store the results
     * @return true if data was read successfully
     */
    bool readExtended(DualImuDataExtended &data);

    /**
     * Get the actual ODR that was set (may differ from requested frequency)
     *
     * @return Actual frequency in Hz
     */
    uint32_t getActualFrequency() const;

    /**
     * Change output data rate at runtime for both IMUs
     *
     * @param targetFreqHz Desired frequency in Hz
     * @return Actual frequency achieved
     */
    uint32_t setOutputDataRate(uint32_t targetFreqHz);

    /**
     * Update LEDC sync clock frequency at runtime
     * Called when IMU ODR changes to keep sync clock synchronized
     * Sync clock runs at IMU_FREQ / 10 (e.g., 384 Hz for 3840 Hz IMU)
     *
     * @param newImuFreqHz New IMU frequency in Hz
     * @return true if update successful, false if sync disabled or error
     */
    bool updateSyncClock(uint32_t newImuFreqHz);

    /**
     * Access to left IMU directly
     *
     * @return Pointer to left IMU instance
     */
    LSM6DSV16X* getLeftImu() { return _imu[IMU_LEFT]; }

    /**
     * Access to right IMU directly
     *
     * @return Pointer to right IMU instance
     */
    LSM6DSV16X* getRightImu() { return _imu[IMU_RIGHT]; }

    /**
     * Check if left IMU is available and working
     *
     * @return true if left IMU is available
     */
    bool isLeftImuAvailable() const { return _imuAvailable[IMU_LEFT]; }

    /**
     * Check if right IMU is available and working
     *
     * @return true if right IMU is available
     */
    bool isRightImuAvailable() const { return _imuAvailable[IMU_RIGHT]; }
    
    /**
     * Get count of available IMUs
     *
     * @return Number of working IMUs (0, 1, or 2)
     */
    uint8_t getAvailableImuCount() const { return (_imuAvailable[IMU_LEFT] ? 1 : 0) + (_imuAvailable[IMU_RIGHT] ? 1 : 0); }

private:
    static constexpr uint16_t MAX_SYNC_ATTEMPTS = 3;  // Reduced from 10 - with DMA SPI, sync should be fast
    static constexpr uint8_t MAX_INIT_RETRIES = 5;
    static constexpr uint32_t IMU_TIMEOUT_MS = 100;  // 100ms timeout for IMU data

    // SPI interfaces and IMU instances
    SPIClass *_spi[2];
    LSM6DSV16X *_imu[2];

    bool _imuAvailable[2];
    uint32_t _lastImuDataTime[2];
    uint8_t _imuRestartAttempts[2];

    // Configuration
    PinConfig _pinConfig;
    uint32_t _targetFreqHz;
    uint32_t _actualFreqHz;
    LSM6DSV16X::AccelRange _accelRange;
    LSM6DSV16X::GyroRange _gyroRange;
    LSM6DSV16X::OutputDataRate _odrSetting;
    bool _initialized;
    bool _enableSync;  // Store sync mode for restart attempts

    // LEDC settings for clock generation
    uint8_t _ledcChannel;
    uint8_t _ledcResolution;
    uint32_t _ledcDutyCycle;

    // Helper methods
    LSM6DSV16X::OutputDataRate findNearestOdr(uint32_t targetFreq);
    bool initSyncClock();
    uint32_t odrToFrequency(LSM6DSV16X::OutputDataRate odr);
    bool initSpi();
    bool initIMU(uint8_t index);
    bool checkIMUReady(uint8_t index, uint32_t currentTime);
    bool attemptIMURecovery(uint8_t index);
};

#endif // MULTI_IMU_H
