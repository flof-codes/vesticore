#include "LSM6DSV16X.h"
#include "../system/Logger.h"
#include <string.h>  // For memcpy in readBurst

// Precomputed conversion factor for gyro: outputs rad/s directly
#ifndef DEG_TO_RAD
#define DEG_TO_RAD 0.01745329251994329576923690768489f
#endif

// --- Constructor ---
LSM6DSV16X::LSM6DSV16X(SPIClass &spiBus, uint8_t csPin,
                         OutputDataRate odr, AccelRange accelFs, GyroRange gyroFs)
    : _spi(&spiBus), _csPin(csPin),
      // 10MHz SPI clock for high-speed IMU communication
      // Note: GPIO41/42 (left IMU) use GPIO matrix but 10MHz works reliably with DMA
      _spiSettings(10000000, MSBFIRST, SPI_MODE0),
      _initialized(false),
      _odr_setting(odr),
      _fs_xl_setting(accelFs),
      _fs_g_setting(gyroFs),
      _useOdrTrigger(false), // Default to standard mode
      _readPending(false),   // Async read state
      _asyncRxBuffer{},      // Zero-initialize async RX buffer
      _fs_xl_reg_val(0),     // Initialize mapped values
      _fs_g_reg_val(0),
      _ctrl1_val(0),
      _ctrl2_val(0),
      _accelSensitivity(0.0f),
      _gyroSensitivity(0.0f)
{
    pinMode(_csPin, OUTPUT);
    digitalWrite(_csPin, HIGH);
    
    // Initialize fast CS pin control for ESP32 (handles GPIO >= 32)
    if (_csPin < 32) {
        _csSetReg = (volatile uint32_t*)GPIO_OUT_W1TS_REG;
        _csClearReg = (volatile uint32_t*)GPIO_OUT_W1TC_REG;
        _csMask = (1UL << _csPin);
    } else {
        _csSetReg = (volatile uint32_t*)GPIO_OUT1_W1TS_REG;
        _csClearReg = (volatile uint32_t*)GPIO_OUT1_W1TC_REG;
        _csMask = (1UL << (_csPin - 32));
    }
    
    mapFsToRegisterValues();   // Map enums to register bits
    calculateSensitivities();  // Calculate sensitivities based on enums. 
}

// --- Map FS Enums to Register Values ---
void LSM6DSV16X::mapFsToRegisterValues() {
    // Accel FS for CTRL8_XL [3:2]
    switch (_fs_xl_setting) {
        case AccelRange::RANGE_2G:  _fs_xl_reg_val = 0b00; break;
        case AccelRange::RANGE_4G:  _fs_xl_reg_val = 0b01; break;
        case AccelRange::RANGE_8G:  _fs_xl_reg_val = 0b10; break;
        case AccelRange::RANGE_16G: _fs_xl_reg_val = 0b11; break;
        default:                    _fs_xl_reg_val = 0b11; break; // Default to 16g
    }

    // Gyro FS for CTRL6_C FS_G[3:0] - values from ST/Zephyr drivers
    switch (_fs_g_setting) {
        case GyroRange::RANGE_125DPS:  _fs_g_reg_val = 0b0000; break;
        case GyroRange::RANGE_250DPS:  _fs_g_reg_val = 0b0001; break;
        case GyroRange::RANGE_500DPS:  _fs_g_reg_val = 0b0010; break;
        case GyroRange::RANGE_1000DPS: _fs_g_reg_val = 0b0011; break;
        case GyroRange::RANGE_2000DPS: _fs_g_reg_val = 0b0100; break;
        case GyroRange::RANGE_4000DPS: _fs_g_reg_val = 0b1100; break;  // Fixed: was 0b110
        default:                       _fs_g_reg_val = 0b0100; break;  // Default to 2000dps
    }
}

// --- Calculate CTRL1 & CTRL2 Register Values ---
void LSM6DSV16X::calculateControlRegisterValues() {
    // Start with the ODR bits (lower 4 bits)
    uint8_t odrBits = static_cast<uint8_t>(_odr_setting) & 0x0F;
    
    // Add operating mode bits (upper 4 bits)
    uint8_t modeBits = _useOdrTrigger ? LSM6DSV16X_OP_MODE_ODR_TRIG : LSM6DSV16X_OP_MODE_HIGH_PERF;
    
    // Combine to get full register values
    _ctrl1_val = modeBits | odrBits;
    _ctrl2_val = modeBits | odrBits;
}

// --- Calculate Sensitivities ---
// Precomputes full conversion factors so read() uses single multiply (no division)
void LSM6DSV16X::calculateSensitivities() {
    // Accelerometer: mg/LSB values, precompute to g/LSB
    float accelMg;
    switch (_fs_xl_setting) {
        case AccelRange::RANGE_2G:  accelMg = 61.0f; break;
        case AccelRange::RANGE_4G:  accelMg = 122.0f; break;
        case AccelRange::RANGE_8G:  accelMg = 244.0f; break;
        case AccelRange::RANGE_16G: accelMg = 488.0f; break;
        default: accelMg = 488.0f; break;
    }
    _accelSensitivity = accelMg / 1000000.0f;  // mg/LSB -> g/LSB

    // Gyroscope: mdps/LSB values, precompute to rad/s/LSB
    float gyroMdps;
    switch (_fs_g_setting) {
        case GyroRange::RANGE_125DPS:  gyroMdps = 4375.0f; break;
        case GyroRange::RANGE_250DPS:  gyroMdps = 8750.0f; break;
        case GyroRange::RANGE_500DPS:  gyroMdps = 17500.0f; break;
        case GyroRange::RANGE_1000DPS: gyroMdps = 35000.0f; break;
        case GyroRange::RANGE_2000DPS: gyroMdps = 70000.0f; break;
        case GyroRange::RANGE_4000DPS: gyroMdps = 140000.0f; break;
        default: gyroMdps = 70000.0f; break;
    }
    _gyroSensitivity = (gyroMdps / 1000000.0f) * DEG_TO_RAD;  // mdps/LSB -> rad/s/LSB
}

// --- Initialization ---
bool LSM6DSV16X::init(bool useOdrTrigger) {
    if (_initialized) {
        return true; 
    }

    // Store ODR-triggered mode setting
    _useOdrTrigger = useOdrTrigger;
    
    // Calculate control register values based on mode
    calculateControlRegisterValues();

    digitalWrite(_csPin, HIGH);

    // 1. Verify WHO_AM_I
    uint8_t whoami = 0;
    if (!readRegister(LSM6DSV16X_REG_WHO_AM_I, whoami)) {
        if(DEBUG_LSM6DSV16X) LOGF_ERROR_SENSOR("LSM6DSV16X: Failed to read WHO_AM_I on CS %d", _csPin);
        return false;
    }
    if (whoami != LSM6DSV16X_VAL_WHO_AM_I) {
        if(DEBUG_LSM6DSV16X) LOGF_ERROR_SENSOR("LSM6DSV16X: WHO_AM_I mismatch on CS %d. Expected=0x%02X, Got=0x%02X",
                      _csPin, LSM6DSV16X_VAL_WHO_AM_I, whoami);
        return false;
    }
    if(DEBUG_LSM6DSV16X) LOGF_INFO_SENSOR("LSM6DSV16X OK: WHO_AM_I=0x%02X on CS %d", whoami, _csPin);

    // 2. Basic Configuration (CTRL3: Enable BDU & Auto-Increment)
    if (!writeRegister(LSM6DSV16X_REG_CTRL3_C, 0x44)) { // BDU=1, IF_INC=1
        if(DEBUG_LSM6DSV16X) LOGF_ERROR_SENSOR("LSM6DSV16X: Failed to write CTRL3_C on CS %d", _csPin);
        return false;
    }

    // 3. Set Full-Scale Ranges using pre-mapped values
    if(DEBUG_LSM6DSV16X) LOGF_INFO_SENSOR("CTRL8_XL: 0x%02X, CTRL6_C: 0x%02X", _fs_xl_reg_val, _fs_g_reg_val);
    if (!writeRegister(LSM6DSV16X_REG_CTRL8_XL, _fs_xl_reg_val)) {
        if(DEBUG_LSM6DSV16X) LOGF_ERROR_SENSOR("LSM6DSV16X: Failed to write CTRL8_XL on CS %d", _csPin);
        return false;
    }
    if (!writeRegister(LSM6DSV16X_REG_CTRL6_C, _fs_g_reg_val)) {
        if(DEBUG_LSM6DSV16X) LOGF_ERROR_SENSOR("LSM6DSV16X: Failed to write CTRL6_C on CS %d", _csPin);
        return false;
    }

    // 4. Configure ODR-triggered mode sequence if enabled
    if (_useOdrTrigger) {
        // Step 4.1: Write power-down with ODR-triggered OP_MODE (OP_MODE=011, ODR=0000)
        uint8_t modeBits = LSM6DSV16X_OP_MODE_ODR_TRIG; // 0b011 << 4
        uint8_t powerdown_val = modeBits | 0x00;
        if(DEBUG_LSM6DSV16X) LOGF_INFO_SENSOR("Applying ODR-triggered power-down: CTRL1/2 = 0x%02X on CS %d", powerdown_val, _csPin);
        if (!writeRegister(LSM6DSV16X_REG_CTRL1_XL, powerdown_val)) {
            if(DEBUG_LSM6DSV16X) LOGF_ERROR_SENSOR("LSM6DSV16X: Failed to write CTRL1_XL (power-down) on CS %d", _csPin);
            return false;
        }
        if (!writeRegister(LSM6DSV16X_REG_CTRL2_G, powerdown_val)) {
            if(DEBUG_LSM6DSV16X) LOGF_ERROR_SENSOR("LSM6DSV16X: Failed to write CTRL2_G (power-down) on CS %d", _csPin);
            return false;
        }

        // Step 4.2: Configure ODR_TRIG_CFG (0x06)
        if (!writeRegister(LSM6DSV16X_REG_ODR_TRIG_CFG, 0x0A)) { // Default: 1 sample per reference (datasheet default)
            if(DEBUG_LSM6DSV16X) LOGF_ERROR_SENSOR("LSM6DSV16X: Failed to write ODR_TRIG_CFG on CS %d", _csPin);
            return false;
        }

        // Step 4.3: Configure CTRL4_C INT2 polarity (active-high for external reference clock)
        uint8_t ctrl4 = 0;
        if (!readRegister(LSM6DSV16X_REG_CTRL4_C, ctrl4)) {
            if(DEBUG_LSM6DSV16X) LOGF_ERROR_SENSOR("LSM6DSV16X: Failed to read CTRL4_C on CS %d", _csPin);
            return false;
        }
        ctrl4 |= LSM6DSV16X_CTRL4_C_INT2_IN_LH_BM; // Set INT2 input trigger active-high
        if (!writeRegister(LSM6DSV16X_REG_CTRL4_C, ctrl4)) {
            if(DEBUG_LSM6DSV16X) LOGF_ERROR_SENSOR("LSM6DSV16X: Failed to write CTRL4_C on CS %d", _csPin);
            return false;
        }

        // Step 4.4: Power-up with target ODR and ODR-triggered OP_MODE
        if(DEBUG_LSM6DSV16X) LOGF_INFO_SENSOR("ODR-triggered: Enabling target ODR, CTRL1_XL=0x%02X, CTRL2_G=0x%02X on CS %d", _ctrl1_val, _ctrl2_val, _csPin);
        if (!writeRegister(LSM6DSV16X_REG_CTRL1_XL, _ctrl1_val)) {
            if(DEBUG_LSM6DSV16X) LOGF_ERROR_SENSOR("LSM6DSV16X: Failed to write CTRL1_XL (enable) on CS %d", _csPin);
            return false;
        }
        if (!writeRegister(LSM6DSV16X_REG_CTRL2_G, _ctrl2_val)) {
            if(DEBUG_LSM6DSV16X) LOGF_ERROR_SENSOR("LSM6DSV16X: Failed to write CTRL2_G (enable) on CS %d", _csPin);
            return false;
        }
    } else {
        // Standard mode: Set ODR with operating mode bits (use calculated values)
        if(DEBUG_LSM6DSV16X) LOGF_INFO_SENSOR("CTRL1_XL: 0x%02X, CTRL2_G: 0x%02X", _ctrl1_val, _ctrl2_val);
        if (!writeRegister(LSM6DSV16X_REG_CTRL1_XL, _ctrl1_val)) {
            if(DEBUG_LSM6DSV16X) LOGF_ERROR_SENSOR("LSM6DSV16X: Failed to write CTRL1_XL on CS %d", _csPin);
            return false;
        }
        if (!writeRegister(LSM6DSV16X_REG_CTRL2_G, _ctrl2_val)) {
            if(DEBUG_LSM6DSV16X) LOGF_ERROR_SENSOR("LSM6DSV16X: Failed to write CTRL2_G on CS %d", _csPin);
            return false;
        }
    }

    // 5. Enable Timestamp Counter in FUNCTIONS_ENABLE (0x50)
    uint8_t functions_enable_val = 0;
    // Read the current value first to preserve other bits, though default is 0
    if (!readRegister(LSM6DSV16X_REG_FUNCTIONS_ENABLE, functions_enable_val)) {
        if(DEBUG_LSM6DSV16X) LOGF_ERROR_SENSOR("LSM6DSV16X: Failed to read FUNCTIONS_ENABLE on CS %d", _csPin);
        return false;
    }
    functions_enable_val |= LSM6DSV16X_FUNCTIONS_ENABLE_TIMESTAMP_EN_BM; // Set TIMESTAMP_EN bit (bit 6) to 1
    if (!writeRegister(LSM6DSV16X_REG_FUNCTIONS_ENABLE, functions_enable_val)) {
        if(DEBUG_LSM6DSV16X) LOGF_ERROR_SENSOR("LSM6DSV16X: Failed to write FUNCTIONS_ENABLE on CS %d", _csPin);
        return false;
    }
    if(DEBUG_LSM6DSV16X) LOGF_INFO_SENSOR("LSM6DSV16X OK: Enabled Timestamp counter on CS %d", _csPin);

    delay(20); // Allow stabilization

    _initialized = true;
    if(DEBUG_LSM6DSV16X) LOGF_INFO_SENSOR("LSM6DSV16X Initialized on CS %d: ODR=0x%X, Mode=%s, AccelFS=%d, GyroFS=%d",
                  _csPin,
                  static_cast<uint8_t>(_odr_setting),
                  _useOdrTrigger ? "ODR-Triggered" : "High-Performance",
                  static_cast<uint8_t>(_fs_xl_setting),
                  static_cast<uint8_t>(_fs_g_setting));
    return true;
}

// --- Check Data Ready ---
bool LSM6DSV16X::isDataReady() {
    if (!_initialized) {
        return false;
    }
    uint8_t status = 0;
    if (!readRegister(LSM6DSV16X_REG_STATUS_REG, status)) {
        return false;
    }
    // Check if *both* XLDA (bit 0) and GDA (bit 1) are set
    return (status & (LSM6DSV16X_STATUS_XLDA_BM | LSM6DSV16X_STATUS_GDA_BM))
           == (LSM6DSV16X_STATUS_XLDA_BM | LSM6DSV16X_STATUS_GDA_BM);
}

// --- Read Scaled IMU Data ---
bool LSM6DSV16X::read(ImuData &data) {
    if (!_initialized) {
        return false;
    }

    uint8_t rawData[12]; // All 12 bytes in single burst read

    // Single burst read from OUTX_L_G (0x22) to OUTZ_H_A (0x2D) - 12 consecutive bytes
    // Gyro: 0x22-0x27, Accel: 0x28-0x2D
    if (!readBurst(LSM6DSV16X_REG_OUTX_L_G, rawData, 12)) {
        return false;
    }

    // Parse gyro data (bytes 0-5)
    int16_t raw_gx = (int16_t)((rawData[1] << 8) | rawData[0]);
    int16_t raw_gy = (int16_t)((rawData[3] << 8) | rawData[2]);
    int16_t raw_gz = (int16_t)((rawData[5] << 8) | rawData[4]);

    // Parse accel data (bytes 6-11)
    int16_t raw_ax = (int16_t)((rawData[7] << 8) | rawData[6]);
    int16_t raw_ay = (int16_t)((rawData[9] << 8) | rawData[8]);
    int16_t raw_az = (int16_t)((rawData[11] << 8) | rawData[10]);

    // Check for SPI failure pattern (all 0xFFFF)
    if (raw_gx == -1 && raw_gy == -1 && raw_gz == -1 &&
        raw_ax == -1 && raw_ay == -1 && raw_az == -1) {
        if(DEBUG_LSM6DSV16X) LOGF_ERROR_SENSOR("LSM6DSV16X: SPI failure detected (0xFFFF pattern) on CS %d", _csPin);
        return false;
    }

    // Apply sensitivity scaling and store in the struct
    data.accel.x = raw_ax * _accelSensitivity;
    data.accel.y = raw_ay * _accelSensitivity;
    data.accel.z = raw_az * _accelSensitivity;
    data.gyro.x = raw_gx * _gyroSensitivity;  // Now outputs rad/s
    data.gyro.y = raw_gy * _gyroSensitivity;
    data.gyro.z = raw_gz * _gyroSensitivity;

    return true;
}

// --- Combined Check and Read ---
// Optimized: Single SPI transaction reads status + data together
// Register layout from 0x1E to 0x2D (16 bytes):
//   0x1E: STATUS_REG
//   0x1F: Reserved
//   0x20-21: Temperature (OUT_TEMP_L/H)
//   0x22-2D: Gyro + Accel data (12 bytes)
bool LSM6DSV16X::checkAndRead(ImuData &data) {
    if (!_initialized) {
        return false;
    }

    // Single burst read: status + reserved + temp + gyro + accel (16 bytes)
    uint8_t rawData[16];
    if (!readBurst(LSM6DSV16X_REG_STATUS_REG, rawData, 16)) {
        return false;
    }

    // Check status byte (offset 0) - both XLDA and GDA must be set
    uint8_t status = rawData[0];
    if ((status & (LSM6DSV16X_STATUS_XLDA_BM | LSM6DSV16X_STATUS_GDA_BM))
            != (LSM6DSV16X_STATUS_XLDA_BM | LSM6DSV16X_STATUS_GDA_BM)) {
        return false;  // Data not ready
    }

    // Parse gyro data (bytes 4-9, offset from 0x22)
    int16_t raw_gx = (int16_t)((rawData[5] << 8) | rawData[4]);
    int16_t raw_gy = (int16_t)((rawData[7] << 8) | rawData[6]);
    int16_t raw_gz = (int16_t)((rawData[9] << 8) | rawData[8]);

    // Parse accel data (bytes 10-15)
    int16_t raw_ax = (int16_t)((rawData[11] << 8) | rawData[10]);
    int16_t raw_ay = (int16_t)((rawData[13] << 8) | rawData[12]);
    int16_t raw_az = (int16_t)((rawData[15] << 8) | rawData[14]);

    // Check for SPI failure pattern
    if (raw_gx == -1 && raw_gy == -1 && raw_gz == -1 &&
        raw_ax == -1 && raw_ay == -1 && raw_az == -1) {
        if(DEBUG_LSM6DSV16X) LOGF_ERROR_SENSOR("LSM6DSV16X: SPI failure detected (0xFFFF pattern) on CS %d", _csPin);
        return false;
    }

    // Apply sensitivity scaling
    data.accel.x = raw_ax * _accelSensitivity;
    data.accel.y = raw_ay * _accelSensitivity;
    data.accel.z = raw_az * _accelSensitivity;
    data.gyro.x = raw_gx * _gyroSensitivity;  // Now outputs rad/s
    data.gyro.y = raw_gy * _gyroSensitivity;
    data.gyro.z = raw_gz * _gyroSensitivity;

    return true;
}

// --- Async Read Methods for Parallel SPI (Zero-Copy Optimized) ---

// Static TX buffer - same for every read, never changes
static const uint8_t BURST_READ_TX_BUFFER[17] = {
    LSM6DSV16X_REG_STATUS_REG | 0x80,  // Read bit set
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF
};

bool LSM6DSV16X::queueBurstRead() {
    if (_readPending || !_initialized) return false;

    // Pull CS low before queueing (CS stays low during transfer)
    csLow();

    // Queue with static TX buffer and member RX buffer - no copies!
    if (!_spi->startAsync(BURST_READ_TX_BUFFER, _asyncRxBuffer, 17)) {
        csHigh();
        return false;
    }

    _readPending = true;
    return true;
}

bool LSM6DSV16X::checkBurstReadComplete() {
    if (!_readPending) return true;  // Nothing pending = complete

    if (_spi->checkAsyncComplete()) {
        // SPI transaction finished, cleanup CS
        csHigh();
        _readPending = false;
        return true;
    }
    return false;  // Still in progress
}

bool LSM6DSV16X::parseAsyncResult(ImuData &data) {
    // Parse directly from member RX buffer (no copy!)
    // Check status byte (_asyncRxBuffer[1] = first data byte after address)
    uint8_t status = _asyncRxBuffer[1];
    if ((status & (LSM6DSV16X_STATUS_XLDA_BM | LSM6DSV16X_STATUS_GDA_BM))
            != (LSM6DSV16X_STATUS_XLDA_BM | LSM6DSV16X_STATUS_GDA_BM)) {
        return false;  // Data not ready
    }

    // Parse gyro data (_asyncRxBuffer[5..10] = bytes 4-9 of data)
    int16_t raw_gx = (int16_t)((_asyncRxBuffer[6] << 8) | _asyncRxBuffer[5]);
    int16_t raw_gy = (int16_t)((_asyncRxBuffer[8] << 8) | _asyncRxBuffer[7]);
    int16_t raw_gz = (int16_t)((_asyncRxBuffer[10] << 8) | _asyncRxBuffer[9]);

    // Parse accel data (_asyncRxBuffer[11..16] = bytes 10-15 of data)
    int16_t raw_ax = (int16_t)((_asyncRxBuffer[12] << 8) | _asyncRxBuffer[11]);
    int16_t raw_ay = (int16_t)((_asyncRxBuffer[14] << 8) | _asyncRxBuffer[13]);
    int16_t raw_az = (int16_t)((_asyncRxBuffer[16] << 8) | _asyncRxBuffer[15]);

    // Check for SPI failure pattern
    if (raw_gx == -1 && raw_gy == -1 && raw_gz == -1 &&
        raw_ax == -1 && raw_ay == -1 && raw_az == -1) {
        return false;
    }

    // Apply sensitivity scaling
    data.accel.x = raw_ax * _accelSensitivity;
    data.accel.y = raw_ay * _accelSensitivity;
    data.accel.z = raw_az * _accelSensitivity;
    data.gyro.x = raw_gx * _gyroSensitivity;  // Now outputs rad/s
    data.gyro.y = raw_gy * _gyroSensitivity;
    data.gyro.z = raw_gz * _gyroSensitivity;

    return true;
}

bool LSM6DSV16X::getQueuedReadResult(ImuData &data) {
    if (!_readPending) return false;

    bool success = _spi->waitAsyncComplete();

    // Always cleanup CS
    csHigh();
    _readPending = false;

    if (!success) return false;

    return parseAsyncResult(data);
}

// --- Temperature Reading Method ---
bool LSM6DSV16X::readTemperature(float &temperature) {
    if (!_initialized) {
        return false;
    }

    uint8_t rawData[2]; // 2 bytes for temperature

    // Read temperature registers
    if (!readBurst(LSM6DSV16X_REG_OUT_TEMP_L, rawData, 2)) {
        return false;
    }
    
    // Combine low and high bytes into a signed 16-bit value
    int16_t rawTemp = (int16_t)((rawData[1] << 8) | rawData[0]);
    
    // Convert to Celsius
    temperature = convertRawToCelsius(rawTemp);
    
    return true;
}

// --- Timestamp Reading Method ---
bool LSM6DSV16X::readTimestamp(uint32_t &timestamp) {
    if (!_initialized) {
        return false;
    }

    uint8_t rawData[4]; // 4 bytes for timestamp

    // Read timestamp registers
    if (!readBurst(LSM6DSV16X_REG_TIMESTAMP0, rawData, 4)) {
        return false;
    }
    
    // Combine four bytes into a 32-bit value
    timestamp = ((uint32_t)rawData[3] << 24) | 
                ((uint32_t)rawData[2] << 16) | 
                ((uint32_t)rawData[1] << 8) | 
                (uint32_t)rawData[0];
    
    return true;
}

// --- Extended Read Method ---
bool LSM6DSV16X::readExtended(ImuDataExtended &data) {
    if (!_initialized) {
        return false;
    }

    // First read the regular IMU data
    if (!read(reinterpret_cast<ImuData&>(data))) {
        return false;
    }
    
    // Then read timestamp
    if (!readTimestamp(data.timestamp)) {
        return false;
    }
    
    // And temperature
    if (!readTemperature(data.temperature)) {
        return false;
    }
    
    return true;
}

// --- Helper method for temperature conversion ---
float LSM6DSV16X::convertRawToCelsius(int16_t rawTemp) {
    // According to the datasheet:
    // Temperature sensitivity is 256 LSB/°C
    // Temperature offset (0 LSB) is at 25°C
    return 25.0f + ((float)rawTemp / 256.0f);
}

// --- Private SPI Helper Methods ---
bool LSM6DSV16X::writeRegister(uint8_t regAddr, uint8_t value) {
    _spi->beginTransaction(_spiSettings);
    csLow();
    _spi->transfer(regAddr & 0x7F); // Write command (MSB=0)
    _spi->transfer(value);
    csHigh();
    _spi->endTransaction();
    return true;
}

bool LSM6DSV16X::readRegister(uint8_t regAddr, uint8_t &value) {
    // Use single SPI transaction for register read (faster than two separate transfers)
    uint8_t txBuf[2] = {(uint8_t)(regAddr | 0x80), 0xFF};
    uint8_t rxBuf[2];

    _spi->beginTransaction(_spiSettings);
    csLow();
    _spi->transferBulk(txBuf, rxBuf, 2);
    csHigh();
    _spi->endTransaction();

    value = rxBuf[1];  // First byte is dummy during address phase
    return true;
}

bool LSM6DSV16X::readBurst(uint8_t startRegAddr, uint8_t* buffer, size_t len) {
    // Use single SPI transaction for entire burst read (much faster than byte-by-byte)
    // TX buffer: [read_cmd | 0xFF padding for each data byte]
    // RX buffer: [dummy | actual data bytes]
    uint8_t txBuf[18];  // Max 17 bytes (1 addr + 16 data for combined status+IMU burst)
    uint8_t rxBuf[18];

    txBuf[0] = startRegAddr | 0x80;  // Read command (MSB=1)
    for (size_t i = 1; i <= len; i++) {
        txBuf[i] = 0xFF;  // Dummy bytes to clock out data
    }

    _spi->beginTransaction(_spiSettings);
    csLow();
    _spi->transferBulk(txBuf, rxBuf, len + 1);
    csHigh();
    _spi->endTransaction();

    // Copy received data (skip first byte which is dummy during address phase)
    memcpy(buffer, &rxBuf[1], len);
    return true;
}

bool LSM6DSV16X::setOutputDataRate(OutputDataRate odr) {
    if (!_initialized) {
        return false;
    }

    // Update stored ODR setting
    _odr_setting = odr;

    // Recalculate control register values with new ODR
    calculateControlRegisterValues();

    // Write updated values to both CTRL1_XL and CTRL2_G registers
    if (!writeRegister(LSM6DSV16X_REG_CTRL1_XL, _ctrl1_val)) {
        return false;
    }
    if (!writeRegister(LSM6DSV16X_REG_CTRL2_G, _ctrl2_val)) {
        return false;
    }

    return true;
}

inline void LSM6DSV16X::csLow() {
    *_csClearReg = _csMask;
}

inline void LSM6DSV16X::csHigh() {
    *_csSetReg = _csMask;
}
