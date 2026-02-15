#ifndef BLE_SERVICE_H
#define BLE_SERVICE_H

#include "../compat/ArduinoCompat.h"
#include <esp_bt.h>
#include <esp_bt_main.h>
#include <esp_gap_ble_api.h>
#include <esp_gatts_api.h>
#include <esp_gatt_common_api.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/semphr.h>
#include "../streaming/StreamingPackets.h"
#include "../config/config.h"

/**
 * BLE Service for IMU Control (Native ESP-IDF Implementation)
 * Provides command input and data output via BLE characteristics
 */
class BleService {
public:
    // Parameter notification constants (public for external access)
    static constexpr uint8_t PARAM_NOTIFICATION_MARKER = 0xFF;
    static constexpr uint8_t PARAM_ID_DEADZONE = 0x01;
    static constexpr uint8_t PARAM_ID_SENSITIVITY = 0x02;
    static constexpr uint8_t PARAM_ID_VOLUME = 0x03;
    static constexpr uint8_t PARAM_ID_AUDIO_MODE = 0x04;
    static constexpr uint8_t PARAM_ID_LATENCY_MS = 0x05;

    // Attribute table indices
    enum {
        IDX_SVC,

        IDX_MESSAGES_CHAR,
        IDX_MESSAGES_VAL,
        IDX_MESSAGES_CCCD,

        IDX_COMMANDS_CHAR,
        IDX_COMMANDS_VAL,

        IDX_ORIENTATION_CHAR,
        IDX_ORIENTATION_VAL,
        IDX_ORIENTATION_CCCD,

        IDX_HOME_CHAR,
        IDX_HOME_VAL,
        IDX_HOME_CCCD,

        IDX_DEADZONE_CHAR,
        IDX_DEADZONE_VAL,
        IDX_DEADZONE_CCCD,

        IDX_BATCH_CHAR,
        IDX_BATCH_VAL,
        IDX_BATCH_CCCD,

        IDX_NB,  // Total number of attributes
    };

private:

    // DEVICE_NAME now defined in config.h (constructed from DEVICE_ID)
    static constexpr uint16_t APP_ID = 0x55;

    // ESP-IDF BLE state
    esp_gatt_if_t gatts_if;
    uint16_t conn_id;
    uint16_t handles[IDX_NB];  // Attribute handles
    bool deviceConnected;
    bool oldDeviceConnected;
    uint16_t negotiatedMTU;

    // Advertising setup tracking
    bool advDataSet;
    bool scanRspDataSet;

    // Congestion control
    bool congested;
    SemaphoreHandle_t congestionSem;  // Signaled when uncongested
    SemaphoreHandle_t confirmSem;     // Signaled on indication ACK

    // Connection parameter management
    esp_bd_addr_t peerAddress;
    bool peerAddressValid;

    // Drop counters for live sends
    uint32_t liveOrientationDropped;
    uint32_t liveHomeDropped;
    uint32_t liveDeadzoneDropped;
    unsigned long lastDropLog;

    // Minimum queue space for live sends
    static constexpr uint16_t MIN_LIVE_QUEUE = 3;

    // Unified command queue for all commands
    static constexpr size_t MAX_COMMAND_QUEUE = 15;
    String commandQueue[MAX_COMMAND_QUEUE];
    volatile uint8_t commandQueueHead;
    volatile uint8_t commandQueueTail;

    // JSON parsing state for multi-line JSON
    static constexpr size_t MAX_JSON_SIZE = 3000;
    String jsonBuffer;
    bool isReceivingJson;

    // Command handling function pointer
    void (*commandCallback)(const String& cmd);

    // Line buffer for parsing commands line by line
    String lineBuffer;
    unsigned long lastInputTime;
    static constexpr unsigned long LINE_TIMEOUT_MS = 2000;

    // Orientation live data queue (single slot for latest-value semantics)
    static constexpr size_t ORI_QUEUE_LEN = 1;
    QueueHandle_t orientationQueue;
    StaticQueue_t orientationQueueStruct;
    uint8_t orientationQueueStorage[ORI_QUEUE_LEN * sizeof(OrientationPacket)];

    // Static instance pointer for callbacks
    static BleService* instance;

    // Static event handlers (required by ESP-IDF)
    static void gattsEventHandler(esp_gatts_cb_event_t event, esp_gatt_if_t gatts_if,
                                   esp_ble_gatts_cb_param_t* param);
    static void gapEventHandler(esp_gap_ble_cb_event_t event, esp_ble_gap_cb_param_t* param);

    // Instance event handlers
    void handleGattsEvent(esp_gatts_cb_event_t event, esp_gatt_if_t gatts_if,
                          esp_ble_gatts_cb_param_t* param);
    void handleGapEvent(esp_gap_ble_cb_event_t event, esp_ble_gap_cb_param_t* param);

public:
    BleService();
    ~BleService();

    /**
     * Initialize BLE service
     * @return true if initialization successful
     */
    bool begin();

    /**
     * Update BLE service - call in main loop
     */
    void update();

    /**
     * Send data to connected client
     * @param data String data to send
     * @return true if sent successfully
     */
    bool sendData(const String& data);

    /**
     * Send formatted data (printf style)
     */
    bool printf(const char* format, ...);

    /**
     * Check if a client is connected
     */
    bool isConnected() const { return deviceConnected; }

    /**
     * Get number of connected clients
     */
    uint16_t getConnectedCount() const;

    /**
     * Get connection ID
     */
    uint16_t getConnId() const { return conn_id; }

    /**
     * Start advertising
     */
    void startAdvertising();

    /**
     * Stop advertising
     */
    void stopAdvertising();

    /**
     * Send live orientation data (legacy text format)
     */
    bool sendLiveData(uint32_t timestamp, float pitch, float roll, float yaw);

    /**
     * Send binary orientation packet via high-speed data characteristic
     */
    bool sendOrientationData(const OrientationPacket& packet);

    /**
     * Enqueue orientation packet for async transmission from update()
     */
    bool enqueueOrientationData(const OrientationPacket& packet);

    /**
     * Send parameter update notification via binary data characteristic
     */
    bool sendParameterNotification(uint8_t paramId, float value);

    /**
     * Set the command handler callback
     */
    void setCommandHandler(void (*cmdCallback)(const String& cmd));

    /**
     * Send home position data via binary characteristic (best-effort)
     */
    bool sendHomePositionData(const uint8_t* data, size_t size);

    /**
     * Send deadzone data via binary characteristic (best-effort)
     */
    bool sendDeadZoneData(const uint8_t* data, size_t size);

    /**
     * Send batch transfer data via batch characteristic (reliable)
     */
    bool sendBatchTransfer(const uint8_t* data, size_t size);

    /**
     * Set BLE connection interval based on required streaming rate
     * @param bleRateHz Target BLE streaming rate in Hz (0 = idle, use slow interval)
     *
     * Calculates optimal connection interval:
     * - 0 Hz (idle): 30-50ms interval (low power)
     * - 50 Hz: ~20ms interval
     * - 100 Hz: ~10ms interval
     * - 200 Hz: 7.5-10ms interval (max throughput)
     */
    void setConnectionIntervalForRate(uint16_t bleRateHz);

private:

    /**
     * Handle incoming data (all command types)
     */
    void handleIncomingData(const String& data);

    /**
     * Handle connection state changes
     */
    void handleConnectionState();

    /**
     * Send notification (best-effort, non-blocking)
     * @return true if sent, false if dropped due to congestion
     */
    bool sendNotify(uint16_t handle, const uint8_t* data, size_t size);

    /**
     * Send notification with congestion waiting (blocking)
     * @return true if sent, false if connection lost
     */
    bool sendNotifyReliable(uint16_t handle, const uint8_t* data, size_t size);

    /**
     * Send indication with ACK waiting (blocking, confirmed)
     * @return true if ACKed, false if timeout or connection lost
     */
    bool sendIndicate(uint16_t handle, const uint8_t* data, size_t size);

    /**
     * Wait for uncongested state
     * @return true if uncongested, false if timeout or disconnected
     */
    bool waitForUncongested(uint32_t timeoutMs);

    /**
     * Send reliable text data with line-aware chunking
     */
    bool sendReliableText(uint16_t handle, const String& text);

    /**
     * Send reliable binary data with chunking
     */
    bool sendReliableBinary(uint16_t handle, const uint8_t* data, size_t size);
};

#endif // BLE_SERVICE_H
