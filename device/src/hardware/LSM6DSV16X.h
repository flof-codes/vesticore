#ifndef LSM6DSV16X_H
#define LSM6DSV16X_H

// Custom SPI driver for the ST LSM6DSV16X IMU sensor.
// Register addresses and bit definitions derived from the ST LSM6DSV16X datasheet:
// https://www.st.com/resource/en/datasheet/lsm6dsv16x.pdf

#include "../compat/ArduinoCompat.h"
#include "../compat/SPICompat.h"
#include "soc/gpio_reg.h"

// --- Register Definitions ---
#define LSM6DSV16X_REG_ODR_TRIG_CFG     0x06 // ODR-triggered configuration
#define LSM6DSV16X_REG_WHO_AM_I         0x0F
#define LSM6DSV16X_REG_CTRL1_XL         0x10 // Accel control
#define LSM6DSV16X_REG_CTRL2_G          0x11 // Gyro control
#define LSM6DSV16X_REG_CTRL3_C          0x12 // BDU, IF_INC
#define LSM6DSV16X_REG_CTRL4_C          0x13 // INT2 polarity and DRDY options
#define LSM6DSV16X_REG_CTRL6_C          0x15 // Gyro Full Scale & ODR Trigger mode setting for Gyro
#define LSM6DSV16X_REG_CTRL8_XL         0x17 // Accel Full Scale
#define LSM6DSV16X_REG_STATUS_REG       0x1E // Status register
#define LSM6DSV16X_REG_OUT_TEMP_L       0x20 // Temperature Data Low Byte
#define LSM6DSV16X_REG_OUT_TEMP_H       0x21 // Temperature Data High Byte
#define LSM6DSV16X_REG_OUTX_L_G         0x22 // Gyro Data Start
#define LSM6DSV16X_REG_OUTX_L_A         0x28 // Accel Data Start
#define LSM6DSV16X_REG_TIMESTAMP0       0x40 // Timestamp Byte 0 (LSB)
#define LSM6DSV16X_REG_TIMESTAMP1       0x41 // Timestamp Byte 1
#define LSM6DSV16X_REG_TIMESTAMP2       0x42 // Timestamp Byte 2
#define LSM6DSV16X_REG_TIMESTAMP3       0x43 // Timestamp Byte 3 (MSB)
#define LSM6DSV16X_REG_FUNCTIONS_ENABLE 0x50 // Functions enable register


#define LSM6DSV16X_FUNCTIONS_ENABLE_TIMESTAMP_EN_BM (1 << 6)

// CTRL4_C (0x13) bitfields
// INT2_IN_LH: 1 -> INT2 input trigger for DEN/embedded functions is active high
#define LSM6DSV16X_CTRL4_C_INT2_IN_LH_BM (1 << 0)

// --- Expected WHO_AM_I Value ---
#define LSM6DSV16X_VAL_WHO_AM_I         0x70

// --- Status Register Bits ---
#define LSM6DSV16X_STATUS_XLDA_BM       (1 << 0) // Accelerometer new data available
#define LSM6DSV16X_STATUS_GDA_BM        (1 << 1) // Gyroscope new data available
#define LSM6DSV16X_STATUS_TDA_BM        (1 << 2) // Temperature new data available

// --- Operating Modes ---
#define LSM6DSV16X_OP_MODE_HIGH_PERF    (0b000 << 4) // High Performance mode
#define LSM6DSV16X_OP_MODE_HIGH_ACCURACY (0b001 << 4) // High Accuracy ODR mode
#define LSM6DSV16X_OP_MODE_ODR_TRIG     (0b011 << 4) // ODR-Triggered mode
#define LSM6DSV16X_OP_MODE_LP1          (0b100 << 4) // Low Power mode 1
#define LSM6DSV16X_OP_MODE_LP2          (0b101 << 4) // Low Power mode 2
#define LSM6DSV16X_OP_MODE_LP3          (0b110 << 4) // Low Power mode 3
#define LSM6DSV16X_OP_MODE_NORMAL       (0b111 << 4) // Normal mode


#define DEBUG_LSM6DSV16X 0 // Set to 1 to enable debug prints (WARNING: causes blocking in 4kHz loop)

class LSM6DSV16X {
public:
    // --- Data Structures ---
    struct GyroData {
        float x; // degrees per second (dps)
        float y;
        float z;
    };

    struct AccelData {
        float x; // g (gravitational acceleration)
        float y;
        float z;
    };

    struct ImuData {
        AccelData accel;
        GyroData gyro;
    };
    
    // --- Extended Data Structure with temperature and timestamp ---
    struct ImuDataExtended {
        AccelData accel;
        GyroData gyro;
        float temperature;  // Temperature in degrees Celsius
        uint32_t timestamp; // Internal timestamp value
    };

    // --- Configuration Enums ---
    // Full-scale ranges for accelerometer
    enum class AccelRange : uint8_t { // Use enum class for stronger typing
        RANGE_2G = 0,    // Register value pattern: 00
        RANGE_4G = 1,    // Register value pattern: 01 -> Mapped later
        RANGE_8G = 2,    // Register value pattern: 10 -> Mapped later
        RANGE_16G = 3    // Register value pattern: 11
    };

    // Full-scale ranges for gyroscope
    enum class GyroRange : uint8_t { // Use enum class for stronger typing
        RANGE_125DPS = 0,   // Register value pattern: 000 << 1
        RANGE_250DPS = 1,   // Register value pattern: 001 << 1
        RANGE_500DPS = 2,   // Register value pattern: 010 << 1
        RANGE_1000DPS = 3,  // Register value pattern: 011 << 1
        RANGE_2000DPS = 4,  // Register value pattern: 100 << 1
        RANGE_4000DPS = 5   // Register value pattern: 110 << 1
    };

    // ODR (Output Data Rate) values - Using the actual register values directly
    enum class OutputDataRate : uint8_t {
        ODR_POWER_DOWN = 0b0000, // Common power down value
        ODR_1_875HZ_LP = 0b0001, // Low Power Only
        ODR_7_5HZ      = 0b0010,
        ODR_15HZ       = 0b0011,
        ODR_30HZ       = 0b0100,
        ODR_60HZ       = 0b0101,
        ODR_120HZ      = 0b0110,
        ODR_240HZ      = 0b0111,
        ODR_480HZ      = 0b1000,
        ODR_960HZ      = 0b1001,
        ODR_1920HZ     = 0b1010,
        ODR_3840HZ     = 0b1011,
        ODR_7680HZ     = 0b1100
        // Add other ODR/mode combinations if needed (e.g., HAODR)
    };

    // Constructor now uses enums
    LSM6DSV16X(SPIClass &spiBus, uint8_t csPin,
                 OutputDataRate odr = OutputDataRate::ODR_960HZ,
                 AccelRange accelFs = AccelRange::RANGE_4G,
                 GyroRange gyroFs = GyroRange::RANGE_2000DPS);

    // Initialization function (now with ODR-triggered mode parameter)
    bool init(bool useOdrTrigger = false);

    // Check if *both* Accel and Gyro have new data
    bool isDataReady();

    // Read Accel and Gyro data (scaled to g's and dps) into the struct
    bool read(ImuData &data);

    // Combined check and read - returns false if not ready, true if data was read
    // More efficient than separate isDataReady() + read() calls
    bool checkAndRead(ImuData &data);

    // Async read methods for parallel SPI (used by MultiIMU::checkAndReadParallel)
    // Queue a burst read starting from STATUS_REG (non-blocking)
    bool queueBurstRead();
    // Check if queued read completed (non-blocking poll)
    bool checkBurstReadComplete();
    // Parse async result after checkBurstReadComplete returns true (call once)
    bool parseAsyncResult(ImuData &data);
    // Get queued read result and parse into ImuData (blocking wait)
    bool getQueuedReadResult(ImuData &data);

    // Temperature reading method
    bool readTemperature(float &temperature);
    
    // Timestamp methods
    bool readTimestamp(uint32_t &timestamp);
    
    // Extended read method that includes temperature and timestamp
    bool readExtended(ImuDataExtended &data);

    // Change output data rate at runtime
    bool setOutputDataRate(OutputDataRate odr);

    // Public access to register reading for diagnostics
    bool readRegister(uint8_t regAddr, uint8_t &value);

private:
    SPIClass*   _spi;
    uint8_t     _csPin;
    SPISettings _spiSettings;
    bool        _initialized;

    // Fast CS pin control (supports GPIO >= 32)
    volatile uint32_t* _csSetReg;
    volatile uint32_t* _csClearReg;
    uint32_t _csMask;

    // Store the desired configuration using enums
    OutputDataRate _odr_setting;
    AccelRange     _fs_xl_setting;
    GyroRange      _fs_g_setting;
    bool           _useOdrTrigger;  // New field to store ODR-triggered mode setting

    // Async read state (for parallel SPI)
    bool           _readPending;
    uint8_t        _asyncRxBuffer[17];  // Persistent RX buffer for async reads

    // Store the calculated register values
    uint8_t        _fs_xl_reg_val; // Mapped value for CTRL8_XL
    uint8_t        _fs_g_reg_val;  // Mapped value for CTRL6_C
    uint8_t        _ctrl1_val;     // Complete value for CTRL1_XL (ODR + mode)
    uint8_t        _ctrl2_val;     // Complete value for CTRL2_G (ODR + mode)

    // Sensitivity values (calculated based on FS enum)
    float       _accelSensitivity; // LSB to g
    float       _gyroSensitivity;  // LSB to dps

    // Helper methods
    bool writeRegister(uint8_t regAddr, uint8_t value);
    bool readBurst(uint8_t startRegAddr, uint8_t* buffer, size_t len);
    void mapFsToRegisterValues(); // Helper for FS mapping
    void calculateSensitivities(); // Helper for sensitivity calculation
    void calculateControlRegisterValues(); // New helper for CTRL register values
    inline void csLow();
    inline void csHigh();
    
    // Helper method to convert raw temperature to Celsius
    float convertRawToCelsius(int16_t rawTemp);
};

#endif // LSM6DSV16X_H
