/**
 * @file SPICompat.h
 * @brief Arduino SPI compatibility layer for ESP-IDF
 *
 * Provides Arduino-like SPI APIs using ESP-IDF spi_master driver.
 * This allows existing SPI code to work with minimal changes.
 */

#ifndef SPI_COMPAT_H
#define SPI_COMPAT_H

#include <stdint.h>
#include "driver/spi_master.h"
#include "driver/gpio.h"

// SPI Bus IDs for ESP32-S3
#define FSPI SPI2_HOST
#define HSPI SPI3_HOST
#define VSPI SPI3_HOST  // Alias for HSPI on ESP32-S3

/**
 * @brief SPI Settings class (Arduino compatibility)
 */
class SPISettings {
public:
    uint32_t clock;
    uint8_t bitOrder;
    uint8_t dataMode;

    SPISettings() : clock(1000000), bitOrder(0), dataMode(0) {}
    
    SPISettings(uint32_t clock, uint8_t bitOrder, uint8_t dataMode)
        : clock(clock), bitOrder(bitOrder), dataMode(dataMode) {}
};

// Bit order constants
#define MSBFIRST 0
#define LSBFIRST 1

// SPI modes
#define SPI_MODE0 0
#define SPI_MODE1 1
#define SPI_MODE2 2
#define SPI_MODE3 3

/**
 * @brief Arduino-compatible SPI class using ESP-IDF spi_master
 */
class SPIClass {
private:
    spi_host_device_t _host;
    spi_device_handle_t _device;
    bool _initialized;
    int8_t _cs_pin;  // -1 means no CS managed by SPI driver
    SPISettings _currentSettings;
    bool _inTransaction;

    // Bus configuration
    int8_t _sck;
    int8_t _miso;
    int8_t _mosi;

    // Async transaction support (for parallel SPI reads)
    spi_transaction_t _pendingTrans;
    uint8_t _txBuffer[20];  // Buffer for queued transaction TX data
    uint8_t _rxBuffer[20];  // Buffer for queued transaction RX data
    bool _transactionPending;

public:
    /**
     * @brief Constructor
     * @param host SPI host (FSPI, HSPI, or numeric bus ID)
     */
    SPIClass(spi_host_device_t host = FSPI)
        : _host(host), _device(nullptr), _initialized(false),
          _cs_pin(-1), _inTransaction(false),
          _sck(-1), _miso(-1), _mosi(-1),
          _pendingTrans{}, _txBuffer{}, _rxBuffer{}, _transactionPending(false) {}

    /**
     * @brief Constructor with numeric bus ID (Arduino compatibility)
     */
    SPIClass(uint8_t busId)
        : _host((spi_host_device_t)(busId + 1)), _device(nullptr),
          _initialized(false), _cs_pin(-1), _inTransaction(false),
          _sck(-1), _miso(-1), _mosi(-1),
          _pendingTrans{}, _txBuffer{}, _rxBuffer{}, _transactionPending(false) {}

    ~SPIClass() {
        end();
    }

    /**
     * @brief Initialize SPI bus
     * @param sck Clock pin
     * @param miso MISO pin
     * @param mosi MOSI pin
     * @param ss CS pin (not used, managed externally)
     */
    void begin(int8_t sck = -1, int8_t miso = -1, int8_t mosi = -1, int8_t ss = -1) {
        _sck = sck;
        _miso = miso;
        _mosi = mosi;
        _cs_pin = ss;

        // Configure bus
        spi_bus_config_t bus_cfg = {};
        bus_cfg.mosi_io_num = mosi;
        bus_cfg.miso_io_num = miso;
        bus_cfg.sclk_io_num = sck;
        bus_cfg.quadwp_io_num = -1;
        bus_cfg.quadhd_io_num = -1;
        bus_cfg.max_transfer_sz = 256;  // Increased for DMA efficiency
        bus_cfg.flags = SPICOMMON_BUSFLAG_MASTER;

        // Enable DMA for better performance - auto-select DMA channel
        esp_err_t ret = spi_bus_initialize(_host, &bus_cfg, SPI_DMA_CH_AUTO);
        if (ret != ESP_OK && ret != ESP_ERR_INVALID_STATE) {
            // ESP_ERR_INVALID_STATE means bus already initialized - OK
            return;
        }

        // Add a default device configuration
        spi_device_interface_config_t dev_cfg = {};
        dev_cfg.mode = 0;
        dev_cfg.clock_speed_hz = 1000000;  // Default 1MHz
        dev_cfg.spics_io_num = -1;  // CS managed externally
        dev_cfg.queue_size = 2;  // Allow 2 transactions for parallel reads
        dev_cfg.flags = 0;

        ret = spi_bus_add_device(_host, &dev_cfg, &_device);
        if (ret == ESP_OK) {
            _initialized = true;
        }
    }

    /**
     * @brief End SPI bus
     */
    void end() {
        if (_device) {
            spi_bus_remove_device(_device);
            _device = nullptr;
        }
        if (_initialized) {
            spi_bus_free(_host);
            _initialized = false;
        }
    }

    /**
     * @brief Begin SPI transaction with settings
     * @param settings SPI settings to use
     */
    void beginTransaction(const SPISettings& settings) {
        if (!_initialized) return;
        
        // If settings changed, we need to reconfigure the device
        if (settings.clock != _currentSettings.clock || 
            settings.dataMode != _currentSettings.dataMode) {
            
            // Remove old device and add new one with updated settings
            if (_device) {
                spi_bus_remove_device(_device);
                _device = nullptr;
            }

            spi_device_interface_config_t dev_cfg = {};
            dev_cfg.mode = settings.dataMode;
            dev_cfg.clock_speed_hz = settings.clock;
            dev_cfg.spics_io_num = -1;  // CS managed externally
            dev_cfg.queue_size = 2;  // Allow 2 transactions for parallel reads
            dev_cfg.flags = (settings.bitOrder == LSBFIRST) ? SPI_DEVICE_BIT_LSBFIRST : 0;

            spi_bus_add_device(_host, &dev_cfg, &_device);
            _currentSettings = settings;
        }
        
        _inTransaction = true;
    }

    /**
     * @brief End SPI transaction
     */
    void endTransaction() {
        _inTransaction = false;
    }

    /**
     * @brief Transfer a single byte
     * @param data Byte to send
     * @return Received byte
     */
    uint8_t transfer(uint8_t data) {
        if (!_device) return 0;

        spi_transaction_t trans = {};
        trans.flags = SPI_TRANS_USE_TXDATA | SPI_TRANS_USE_RXDATA;
        trans.length = 8;
        trans.tx_data[0] = data;

        esp_err_t ret = spi_device_polling_transmit(_device, &trans);
        if (ret != ESP_OK) {
            return 0;
        }

        return trans.rx_data[0];
    }

    /**
     * @brief Transfer 16-bit value
     * @param data Value to send
     * @return Received value
     */
    uint16_t transfer16(uint16_t data) {
        if (!_device) return 0;

        spi_transaction_t trans = {};
        trans.flags = SPI_TRANS_USE_TXDATA | SPI_TRANS_USE_RXDATA;
        trans.length = 16;
        trans.tx_data[0] = (data >> 8) & 0xFF;
        trans.tx_data[1] = data & 0xFF;

        esp_err_t ret = spi_device_polling_transmit(_device, &trans);
        if (ret != ESP_OK) {
            return 0;
        }

        return (trans.rx_data[0] << 8) | trans.rx_data[1];
    }

    /**
     * @brief Transfer buffer (byte-by-byte, slow - use transferBulk for performance)
     * @param buf Buffer to send/receive
     * @param count Number of bytes
     */
    void transfer(void* buf, size_t count) {
        if (!_device || !buf || count == 0) return;

        uint8_t* data = (uint8_t*)buf;
        for (size_t i = 0; i < count; i++) {
            data[i] = transfer(data[i]);
        }
    }

    /**
     * @brief Bulk transfer using single SPI transaction (fast)
     *
     * Performs a full-duplex SPI transfer in a single transaction.
     * Much faster than byte-by-byte transfer() for multi-byte operations.
     *
     * @param txBuf Transmit buffer (can be nullptr for read-only)
     * @param rxBuf Receive buffer (can be nullptr for write-only)
     * @param len Number of bytes to transfer
     */
    void transferBulk(const uint8_t* txBuf, uint8_t* rxBuf, size_t len) {
        if (!_device || len == 0) return;

        spi_transaction_t trans = {};
        trans.length = len * 8;  // Length in bits
        trans.tx_buffer = txBuf;
        trans.rx_buffer = rxBuf;

        spi_device_polling_transmit(_device, &trans);
    }

    /**
     * @brief Queue a transfer (non-blocking, for parallel SPI reads)
     *
     * Queues an SPI transaction that will execute in hardware.
     * Call getQueuedResult() to wait for completion and get data.
     * Only one transaction can be pending per SPIClass instance.
     *
     * @param tx Transmit buffer (copied to internal buffer)
     * @param len Number of bytes to transfer
     * @return true if queued successfully, false if busy or error
     */
    bool queueTransfer(const uint8_t* tx, size_t len) {
        if (!_device || len == 0 || len > sizeof(_txBuffer) || _transactionPending) {
            return false;
        }

        // Copy TX data to internal buffer (must remain valid until transaction completes)
        memcpy(_txBuffer, tx, len);

        // Setup transaction
        memset(&_pendingTrans, 0, sizeof(_pendingTrans));
        _pendingTrans.length = len * 8;  // Length in bits
        _pendingTrans.tx_buffer = _txBuffer;
        _pendingTrans.rx_buffer = _rxBuffer;

        // Queue transaction (non-blocking)
        esp_err_t ret = spi_device_queue_trans(_device, &_pendingTrans, 0);
        if (ret != ESP_OK) {
            return false;
        }

        _transactionPending = true;
        return true;
    }

    /**
     * @brief Wait for queued transaction and get result
     *
     * Blocks until the queued transaction completes, then copies
     * received data to the provided buffer.
     *
     * @param rx Receive buffer (data copied from internal buffer)
     * @param len Number of bytes to copy
     * @return true if successful, false if no pending transaction or error
     */
    bool getQueuedResult(uint8_t* rx, size_t len) {
        if (!_device || !_transactionPending) {
            return false;
        }

        // Wait for transaction to complete
        spi_transaction_t* result = nullptr;
        esp_err_t ret = spi_device_get_trans_result(_device, &result, portMAX_DELAY);

        _transactionPending = false;

        if (ret != ESP_OK || result != &_pendingTrans) {
            return false;
        }

        // Copy RX data to caller's buffer
        size_t copyLen = (len <= sizeof(_rxBuffer)) ? len : sizeof(_rxBuffer);
        if (rx) {
            memcpy(rx, _rxBuffer, copyLen);
        }

        return true;
    }

    /**
     * @brief Check if a transaction is pending
     */
    bool isTransactionPending() const { return _transactionPending; }

    /**
     * @brief Zero-copy async transfer - queue with caller-owned buffers
     *
     * IMPORTANT: Caller must ensure tx and rx buffers remain valid until
     * waitAsyncComplete() returns. Buffers must be in DMA-capable memory.
     *
     * @param tx Transmit buffer (must remain valid, can be static const)
     * @param rx Receive buffer (must remain valid, caller-owned)
     * @param len Number of bytes to transfer
     * @return true if queued successfully
     */
    bool startAsync(const uint8_t* tx, uint8_t* rx, size_t len) {
        if (!_device || len == 0 || _transactionPending) {
            return false;
        }

        // Setup transaction with caller's buffers directly (no copy!)
        _pendingTrans.length = len * 8;  // Length in bits
        _pendingTrans.tx_buffer = tx;
        _pendingTrans.rx_buffer = rx;
        _pendingTrans.flags = 0;
        _pendingTrans.user = nullptr;

        // Queue transaction (non-blocking)
        esp_err_t ret = spi_device_queue_trans(_device, &_pendingTrans, 0);
        if (ret != ESP_OK) {
            return false;
        }

        _transactionPending = true;
        return true;
    }

    /**
     * @brief Wait for async transaction to complete (zero-copy)
     *
     * Data is already in the rx buffer passed to startAsync().
     *
     * @return true if transaction completed successfully
     */
    bool waitAsyncComplete() {
        if (!_device || !_transactionPending) {
            return false;
        }

        spi_transaction_t* result = nullptr;
        esp_err_t ret = spi_device_get_trans_result(_device, &result, portMAX_DELAY);

        _transactionPending = false;

        return (ret == ESP_OK && result == &_pendingTrans);
    }

    /**
     * @brief Check if async transaction completed (non-blocking)
     *
     * Use this to poll multiple SPI buses for true parallel operation.
     * Call finalizeAsync() after this returns true to mark transaction done.
     *
     * @return true if transaction completed, false if still in progress
     */
    bool checkAsyncComplete() {
        if (!_device || !_transactionPending) {
            return !_transactionPending;  // Not pending = complete
        }

        spi_transaction_t* result = nullptr;
        esp_err_t ret = spi_device_get_trans_result(_device, &result, 0);  // No wait

        if (ret == ESP_OK && result == &_pendingTrans) {
            _transactionPending = false;
            return true;
        }
        return false;  // Still in progress or error
    }

    /**
     * @brief Set bit order
     * @param order MSBFIRST or LSBFIRST
     */
    void setBitOrder(uint8_t order) {
        _currentSettings.bitOrder = order;
    }

    /**
     * @brief Set data mode
     * @param mode SPI_MODE0, SPI_MODE1, SPI_MODE2, or SPI_MODE3
     */
    void setDataMode(uint8_t mode) {
        _currentSettings.dataMode = mode;
    }

    /**
     * @brief Set clock divider (frequency)
     * @param clockDiv Clock divider (ignored, use frequency directly)
     */
    void setClockDivider(uint8_t clockDiv) {
        // Arduino uses dividers, we'll estimate frequency
        // Assuming 80MHz APB clock
        _currentSettings.clock = 80000000 / clockDiv;
    }

    /**
     * @brief Set frequency directly
     * @param frequency Frequency in Hz
     */
    void setFrequency(uint32_t frequency) {
        _currentSettings.clock = frequency;
    }

    /**
     * @brief Check if bus is initialized
     */
    bool isInitialized() const { return _initialized; }

    /**
     * @brief Get the SPI host
     */
    spi_host_device_t getHost() const { return _host; }
};

// Global SPI instance (for compatibility with code using 'SPI' directly)
// Note: This is not defined here to avoid multiple definition errors
// Each translation unit that needs it should define their own or use SPIClass directly

#endif // SPI_COMPAT_H
