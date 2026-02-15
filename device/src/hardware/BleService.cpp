#include "BleService.h"
#include "../system/Logger.h"
#include <stdarg.h>
#include <cstring>

// Static instance pointer for ESP-IDF callbacks
BleService* BleService::instance = nullptr;

// UUIDs in little-endian format (reversed byte order for ESP-IDF)
// Original: 12345678-1234-5678-1234-56789abcdef0
static const uint8_t SERVICE_UUID[16] = {
    0xf0, 0xde, 0xbc, 0x9a, 0x78, 0x56, 0x34, 0x12,
    0x78, 0x56, 0x34, 0x12, 0x78, 0x56, 0x34, 0x12
};
static const uint8_t MESSAGES_CHAR_UUID[16] = {
    0xf1, 0xde, 0xbc, 0x9a, 0x78, 0x56, 0x34, 0x12,
    0x78, 0x56, 0x34, 0x12, 0x78, 0x56, 0x34, 0x12
};
static const uint8_t COMMANDS_CHAR_UUID[16] = {
    0xf2, 0xde, 0xbc, 0x9a, 0x78, 0x56, 0x34, 0x12,
    0x78, 0x56, 0x34, 0x12, 0x78, 0x56, 0x34, 0x12
};
static const uint8_t ORIENTATION_CHAR_UUID[16] = {
    0xf3, 0xde, 0xbc, 0x9a, 0x78, 0x56, 0x34, 0x12,
    0x78, 0x56, 0x34, 0x12, 0x78, 0x56, 0x34, 0x12
};
static const uint8_t HOME_CHAR_UUID[16] = {
    0xf4, 0xde, 0xbc, 0x9a, 0x78, 0x56, 0x34, 0x12,
    0x78, 0x56, 0x34, 0x12, 0x78, 0x56, 0x34, 0x12
};
static const uint8_t DEADZONE_CHAR_UUID[16] = {
    0xf5, 0xde, 0xbc, 0x9a, 0x78, 0x56, 0x34, 0x12,
    0x78, 0x56, 0x34, 0x12, 0x78, 0x56, 0x34, 0x12
};
static const uint8_t BATCH_CHAR_UUID[16] = {
    0xf6, 0xde, 0xbc, 0x9a, 0x78, 0x56, 0x34, 0x12,
    0x78, 0x56, 0x34, 0x12, 0x78, 0x56, 0x34, 0x12
};

// Standard CCCD UUID (0x2902)
static const uint8_t CCCD_UUID[2] = {0x02, 0x29};

// GATT declarations
static const uint16_t PRIMARY_SERVICE_UUID = ESP_GATT_UUID_PRI_SERVICE;
static const uint16_t CHAR_DECL_UUID = ESP_GATT_UUID_CHAR_DECLARE;
static const uint8_t CHAR_PROP_NOTIFY = ESP_GATT_CHAR_PROP_BIT_NOTIFY;
static const uint8_t CHAR_PROP_NOTIFY_INDICATE = ESP_GATT_CHAR_PROP_BIT_NOTIFY | ESP_GATT_CHAR_PROP_BIT_INDICATE;
static const uint8_t CHAR_PROP_WRITE = ESP_GATT_CHAR_PROP_BIT_WRITE | ESP_GATT_CHAR_PROP_BIT_WRITE_NR;

// Attribute table
static const esp_gatts_attr_db_t gatt_db[BleService::IDX_NB] = {
    // Service Declaration
    [BleService::IDX_SVC] = {
        {ESP_GATT_AUTO_RSP},
        {ESP_UUID_LEN_16, (uint8_t*)&PRIMARY_SERVICE_UUID, ESP_GATT_PERM_READ,
         sizeof(SERVICE_UUID), sizeof(SERVICE_UUID),
         (uint8_t*)SERVICE_UUID}
    },

    // MESSAGES Characteristic (Notify) - text protocol messages
    [BleService::IDX_MESSAGES_CHAR] = {
        {ESP_GATT_AUTO_RSP},
        {ESP_UUID_LEN_16, (uint8_t*)&CHAR_DECL_UUID, ESP_GATT_PERM_READ,
         1, 1, (uint8_t*)&CHAR_PROP_NOTIFY}
    },
    [BleService::IDX_MESSAGES_VAL] = {
        {ESP_GATT_AUTO_RSP},
        {ESP_UUID_LEN_128, (uint8_t*)MESSAGES_CHAR_UUID, 0,
         512, 0, nullptr}
    },
    [BleService::IDX_MESSAGES_CCCD] = {
        {ESP_GATT_AUTO_RSP},
        {ESP_UUID_LEN_16, (uint8_t*)CCCD_UUID, ESP_GATT_PERM_READ | ESP_GATT_PERM_WRITE,
         2, 0, nullptr}
    },

    // COMMANDS Characteristic (Write) - commands and JSON configs
    [BleService::IDX_COMMANDS_CHAR] = {
        {ESP_GATT_AUTO_RSP},
        {ESP_UUID_LEN_16, (uint8_t*)&CHAR_DECL_UUID, ESP_GATT_PERM_READ,
         1, 1, (uint8_t*)&CHAR_PROP_WRITE}
    },
    [BleService::IDX_COMMANDS_VAL] = {
        {ESP_GATT_AUTO_RSP},
        {ESP_UUID_LEN_128, (uint8_t*)COMMANDS_CHAR_UUID, ESP_GATT_PERM_WRITE,
         512, 0, nullptr}
    },

    // ORIENTATION Characteristic (Notify) - binary orientation data
    [BleService::IDX_ORIENTATION_CHAR] = {
        {ESP_GATT_AUTO_RSP},
        {ESP_UUID_LEN_16, (uint8_t*)&CHAR_DECL_UUID, ESP_GATT_PERM_READ,
         1, 1, (uint8_t*)&CHAR_PROP_NOTIFY}
    },
    [BleService::IDX_ORIENTATION_VAL] = {
        {ESP_GATT_AUTO_RSP},
        {ESP_UUID_LEN_128, (uint8_t*)ORIENTATION_CHAR_UUID, 0,
         512, 0, nullptr}
    },
    [BleService::IDX_ORIENTATION_CCCD] = {
        {ESP_GATT_AUTO_RSP},
        {ESP_UUID_LEN_16, (uint8_t*)CCCD_UUID, ESP_GATT_PERM_READ | ESP_GATT_PERM_WRITE,
         2, 0, nullptr}
    },

    // Home Characteristic (Notify)
    [BleService::IDX_HOME_CHAR] = {
        {ESP_GATT_AUTO_RSP},
        {ESP_UUID_LEN_16, (uint8_t*)&CHAR_DECL_UUID, ESP_GATT_PERM_READ,
         1, 1, (uint8_t*)&CHAR_PROP_NOTIFY}
    },
    [BleService::IDX_HOME_VAL] = {
        {ESP_GATT_AUTO_RSP},
        {ESP_UUID_LEN_128, (uint8_t*)HOME_CHAR_UUID, 0,
         512, 0, nullptr}
    },
    [BleService::IDX_HOME_CCCD] = {
        {ESP_GATT_AUTO_RSP},
        {ESP_UUID_LEN_16, (uint8_t*)CCCD_UUID, ESP_GATT_PERM_READ | ESP_GATT_PERM_WRITE,
         2, 0, nullptr}
    },

    // Deadzone Characteristic (Notify)
    [BleService::IDX_DEADZONE_CHAR] = {
        {ESP_GATT_AUTO_RSP},
        {ESP_UUID_LEN_16, (uint8_t*)&CHAR_DECL_UUID, ESP_GATT_PERM_READ,
         1, 1, (uint8_t*)&CHAR_PROP_NOTIFY}
    },
    [BleService::IDX_DEADZONE_VAL] = {
        {ESP_GATT_AUTO_RSP},
        {ESP_UUID_LEN_128, (uint8_t*)DEADZONE_CHAR_UUID, 0,
         512, 0, nullptr}
    },
    [BleService::IDX_DEADZONE_CCCD] = {
        {ESP_GATT_AUTO_RSP},
        {ESP_UUID_LEN_16, (uint8_t*)CCCD_UUID, ESP_GATT_PERM_READ | ESP_GATT_PERM_WRITE,
         2, 0, nullptr}
    },

    // Batch Characteristic (Notify + Indicate for reliable ACK-based transfers)
    [BleService::IDX_BATCH_CHAR] = {
        {ESP_GATT_AUTO_RSP},
        {ESP_UUID_LEN_16, (uint8_t*)&CHAR_DECL_UUID, ESP_GATT_PERM_READ,
         1, 1, (uint8_t*)&CHAR_PROP_NOTIFY_INDICATE}
    },
    [BleService::IDX_BATCH_VAL] = {
        {ESP_GATT_AUTO_RSP},
        {ESP_UUID_LEN_128, (uint8_t*)BATCH_CHAR_UUID, 0,
         512, 0, nullptr}
    },
    [BleService::IDX_BATCH_CCCD] = {
        {ESP_GATT_AUTO_RSP},
        {ESP_UUID_LEN_16, (uint8_t*)CCCD_UUID, ESP_GATT_PERM_READ | ESP_GATT_PERM_WRITE,
         2, 0, nullptr}
    },
};

// Advertising data - contains flags and service UUID
static esp_ble_adv_data_t adv_data = {
    .set_scan_rsp = false,
    .include_name = false,  // Name in scan response instead
    .include_txpower = false,
    .min_interval = 0x0006,  // 7.5ms
    .max_interval = 0x0010,  // 20ms
    .appearance = 0x00,
    .manufacturer_len = 0,
    .p_manufacturer_data = nullptr,
    .service_data_len = 0,
    .p_service_data = nullptr,
    .service_uuid_len = sizeof(SERVICE_UUID),
    .p_service_uuid = (uint8_t*)SERVICE_UUID,
    .flag = (ESP_BLE_ADV_FLAG_GEN_DISC | ESP_BLE_ADV_FLAG_BREDR_NOT_SPT),
};

// Scan response data - contains device name and discovery flags
static esp_ble_adv_data_t scan_rsp_data = {
    .set_scan_rsp = true,
    .include_name = true,
    .include_txpower = false,
    .min_interval = 0,
    .max_interval = 0,
    .appearance = 0x00,
    .manufacturer_len = 0,
    .p_manufacturer_data = nullptr,
    .service_data_len = 0,
    .p_service_data = nullptr,
    .service_uuid_len = 0,
    .p_service_uuid = nullptr,
    .flag = (ESP_BLE_ADV_FLAG_GEN_DISC | ESP_BLE_ADV_FLAG_BREDR_NOT_SPT),
};

static esp_ble_adv_params_t adv_params = {
    .adv_int_min = 0x20,   // 20ms
    .adv_int_max = 0x40,   // 40ms
    .adv_type = ADV_TYPE_IND,
    .own_addr_type = BLE_ADDR_TYPE_PUBLIC,
    .peer_addr = {0},
    .peer_addr_type = BLE_ADDR_TYPE_PUBLIC,
    .channel_map = ADV_CHNL_ALL,
    .adv_filter_policy = ADV_FILTER_ALLOW_SCAN_ANY_CON_ANY,
};

// ========== Constructor/Destructor ==========

BleService::BleService() :
    gatts_if(ESP_GATT_IF_NONE),
    conn_id(0),
    deviceConnected(false),
    oldDeviceConnected(false),
    negotiatedMTU(23),
    advDataSet(false),
    scanRspDataSet(false),
    congested(false),
    congestionSem(nullptr),
    confirmSem(nullptr),
    peerAddressValid(false),
    liveOrientationDropped(0),
    liveHomeDropped(0),
    liveDeadzoneDropped(0),
    lastDropLog(0),
    commandQueueHead(0),
    commandQueueTail(0),
    isReceivingJson(false),
    commandCallback(nullptr),
    lineBuffer(""),
    lastInputTime(0),
    orientationQueue(nullptr)
{
    memset(handles, 0, sizeof(handles));
    memset(peerAddress, 0, sizeof(peerAddress));
    instance = this;
}

BleService::~BleService() {
    if (congestionSem) vSemaphoreDelete(congestionSem);
    if (confirmSem) vSemaphoreDelete(confirmSem);
}

// ========== Static Event Handlers ==========

void BleService::gattsEventHandler(esp_gatts_cb_event_t event, esp_gatt_if_t gatts_if,
                                    esp_ble_gatts_cb_param_t* param) {
    if (instance) {
        instance->handleGattsEvent(event, gatts_if, param);
    }
}

void BleService::gapEventHandler(esp_gap_ble_cb_event_t event, esp_ble_gap_cb_param_t* param) {
    if (instance) {
        instance->handleGapEvent(event, param);
    }
}

// ========== Instance Event Handlers ==========

void BleService::handleGattsEvent(esp_gatts_cb_event_t event, esp_gatt_if_t gatt_if,
                                   esp_ble_gatts_cb_param_t* param) {
    switch (event) {
        case ESP_GATTS_REG_EVT:
            if (param->reg.status == ESP_GATT_OK) {
                gatts_if = gatt_if;
                LOGF_INFO_BLE("GATTS registered, app_id=%d, gatts_if=%d",
                             param->reg.app_id, gatt_if);

                // Set device name first
                esp_ble_gap_set_device_name(DEVICE_NAME);

                // Configure advertising data (will trigger ADV_DATA_SET_COMPLETE_EVT)
                esp_ble_gap_config_adv_data(&adv_data);

                // Configure scan response data (will trigger SCAN_RSP_DATA_SET_COMPLETE_EVT)
                esp_ble_gap_config_adv_data(&scan_rsp_data);

                // Create attribute table
                esp_ble_gatts_create_attr_tab(gatt_db, gatt_if, IDX_NB, 0);
            } else {
                LOGF_ERROR_BLE("GATTS registration failed, status=%d", param->reg.status);
            }
            break;

        case ESP_GATTS_CREAT_ATTR_TAB_EVT:
            if (param->add_attr_tab.status == ESP_GATT_OK) {
                if (param->add_attr_tab.num_handle == IDX_NB) {
                    // Copy handles
                    memcpy(handles, param->add_attr_tab.handles, sizeof(handles));
                    LOGF_INFO_BLE("Attribute table created, %d handles", IDX_NB);

                    // Start service
                    esp_ble_gatts_start_service(handles[IDX_SVC]);
                } else {
                    LOGF_ERROR_BLE("Attr table handle count mismatch: %d vs %d",
                                 param->add_attr_tab.num_handle, IDX_NB);
                }
            } else {
                LOGF_ERROR_BLE("Attr table creation failed, status=%d",
                             param->add_attr_tab.status);
            }
            break;

        case ESP_GATTS_START_EVT:
            if (param->start.status == ESP_GATT_OK) {
                LOG_INFO_BLE("GATT Service started");
                // Advertising is started from GAP event handler after adv data is set
            }
            break;

        case ESP_GATTS_CONNECT_EVT:
            conn_id = param->connect.conn_id;
            deviceConnected = true;
            congested = false;
            negotiatedMTU = 23;

            // Store peer address for connection parameter updates
            memcpy(peerAddress, param->connect.remote_bda, sizeof(esp_bd_addr_t));
            peerAddressValid = true;

            // Reset diagnostics
            liveOrientationDropped = 0;
            liveHomeDropped = 0;
            liveDeadzoneDropped = 0;
            lastDropLog = millis();

            LOGF_INFO_BLE("BLE connected - conn_id=%d, peer=%02x:%02x:%02x:%02x:%02x:%02x",
                         conn_id, peerAddress[0], peerAddress[1], peerAddress[2],
                         peerAddress[3], peerAddress[4], peerAddress[5]);

            // Request MTU update
            esp_ble_gatt_set_local_mtu(517);
            break;

        case ESP_GATTS_DISCONNECT_EVT:
            deviceConnected = false;
            congested = false;
            peerAddressValid = false;
            memset(peerAddress, 0, sizeof(peerAddress));
            LOG_INFO_BLE("BLE disconnected");

            // Signal any waiting sends to abort
            if (congestionSem) xSemaphoreGive(congestionSem);
            if (confirmSem) xSemaphoreGive(confirmSem);

            // Restart advertising
            startAdvertising();
            break;

        case ESP_GATTS_MTU_EVT:
            negotiatedMTU = param->mtu.mtu;
            LOGF_INFO_BLE("MTU changed to %d", negotiatedMTU);
            break;

        case ESP_GATTS_WRITE_EVT:
            if (param->write.handle == handles[IDX_COMMANDS_VAL]) {
                // Command received
                String data((char*)param->write.value, param->write.len);
                handleIncomingData(data);
            }
            break;

        case ESP_GATTS_CONF_EVT:
            // Indication confirmed
            if (confirmSem) {
                xSemaphoreGive(confirmSem);
            }
            break;

        case ESP_GATTS_CONGEST_EVT:
            congested = param->congest.congested;
            if (!congested && congestionSem) {
                // Signal waiters that congestion cleared
                xSemaphoreGive(congestionSem);
            }
            if (congested) {
                LOG_WARNING_BLE("BLE congested");
            }
            break;

        default:
            break;
    }
}

void BleService::handleGapEvent(esp_gap_ble_cb_event_t event, esp_ble_gap_cb_param_t* param) {
    switch (event) {
        case ESP_GAP_BLE_ADV_DATA_SET_COMPLETE_EVT:
            if (param->adv_data_cmpl.status == ESP_BT_STATUS_SUCCESS) {
                LOG_INFO_BLE("Advertising data set complete");
                advDataSet = true;
                // Start advertising only when both adv data and scan rsp are configured
                if (scanRspDataSet) {
                    esp_ble_gap_start_advertising(&adv_params);
                }
            } else {
                LOGF_ERROR_BLE("Advertising data set failed: %d", param->adv_data_cmpl.status);
            }
            break;

        case ESP_GAP_BLE_SCAN_RSP_DATA_SET_COMPLETE_EVT:
            if (param->scan_rsp_data_cmpl.status == ESP_BT_STATUS_SUCCESS) {
                LOG_INFO_BLE("Scan response data set complete");
                scanRspDataSet = true;
                // Start advertising only when both adv data and scan rsp are configured
                if (advDataSet) {
                    esp_ble_gap_start_advertising(&adv_params);
                }
            } else {
                LOGF_ERROR_BLE("Scan response data set failed: %d", param->scan_rsp_data_cmpl.status);
            }
            break;

        case ESP_GAP_BLE_ADV_START_COMPLETE_EVT:
            if (param->adv_start_cmpl.status == ESP_BT_STATUS_SUCCESS) {
                LOG_INFO_BLE("Advertising started successfully");
            } else {
                LOGF_ERROR_BLE("Advertising start failed: %d", param->adv_start_cmpl.status);
            }
            break;

        case ESP_GAP_BLE_ADV_STOP_COMPLETE_EVT:
            LOG_INFO_BLE("Advertising stopped");
            break;

        case ESP_GAP_BLE_UPDATE_CONN_PARAMS_EVT:
            if (param->update_conn_params.status == ESP_BT_STATUS_SUCCESS) {
                LOGF_INFO_BLE("Connection params updated - interval: %d (%.2fms), latency: %d, timeout: %d",
                             param->update_conn_params.conn_int,
                             param->update_conn_params.conn_int * 1.25f,
                             param->update_conn_params.latency,
                             param->update_conn_params.timeout);
            } else {
                LOGF_WARNING_BLE("Connection params update failed: status=%d",
                                param->update_conn_params.status);
            }
            break;

        default:
            break;
    }
}

// ========== Initialization ==========

bool BleService::begin() {
    // Create semaphores
    congestionSem = xSemaphoreCreateBinary();
    confirmSem = xSemaphoreCreateBinary();

    if (!congestionSem || !confirmSem) {
        LOG_ERROR_BLE("Failed to create BLE semaphores");
        return false;
    }

    // Release Bluetooth Classic memory (BLE only)
    esp_bt_controller_mem_release(ESP_BT_MODE_CLASSIC_BT);

    // Initialize BT controller
    esp_bt_controller_config_t bt_cfg = BT_CONTROLLER_INIT_CONFIG_DEFAULT();
    esp_err_t ret = esp_bt_controller_init(&bt_cfg);
    if (ret != ESP_OK) {
        LOGF_ERROR_BLE("BT controller init failed: %s", esp_err_to_name(ret));
        return false;
    }

    ret = esp_bt_controller_enable(ESP_BT_MODE_BLE);
    if (ret != ESP_OK) {
        LOGF_ERROR_BLE("BT controller enable failed: %s", esp_err_to_name(ret));
        return false;
    }

    // Initialize Bluedroid
    ret = esp_bluedroid_init();
    if (ret != ESP_OK) {
        LOGF_ERROR_BLE("Bluedroid init failed: %s", esp_err_to_name(ret));
        return false;
    }

    ret = esp_bluedroid_enable();
    if (ret != ESP_OK) {
        LOGF_ERROR_BLE("Bluedroid enable failed: %s", esp_err_to_name(ret));
        return false;
    }

    // Register callbacks
    ret = esp_ble_gatts_register_callback(gattsEventHandler);
    if (ret != ESP_OK) {
        LOGF_ERROR_BLE("GATTS callback register failed: %s", esp_err_to_name(ret));
        return false;
    }

    ret = esp_ble_gap_register_callback(gapEventHandler);
    if (ret != ESP_OK) {
        LOGF_ERROR_BLE("GAP callback register failed: %s", esp_err_to_name(ret));
        return false;
    }

    // Register GATT application
    ret = esp_ble_gatts_app_register(APP_ID);
    if (ret != ESP_OK) {
        LOGF_ERROR_BLE("GATTS app register failed: %s", esp_err_to_name(ret));
        return false;
    }

    // Set MTU
    esp_ble_gatt_set_local_mtu(517);

    // Initialize orientation queue
    orientationQueue = xQueueCreateStatic(
        ORI_QUEUE_LEN,
        sizeof(OrientationPacket),
        orientationQueueStorage,
        &orientationQueueStruct
    );

    LOG_INFO("BLE service initialized (ESP-IDF native)");
    LOGF_INFO_BLE("Device name: %s", DEVICE_NAME);

    return true;
}

// ========== Update Loop ==========

void BleService::update() {
    handleConnectionState();

    // Check for line buffer timeout
    if (lineBuffer.length() > 0 && (millis() - lastInputTime) > LINE_TIMEOUT_MS) {
        lineBuffer = "";
    }

    // Check for JSON buffer timeout (same timeout applies)
    if (isReceivingJson && (millis() - lastInputTime) > LINE_TIMEOUT_MS) {
        LOG_WARNING_BLE("JSON reception timeout, discarding incomplete JSON");
        isReceivingJson = false;
        jsonBuffer = "";
    }

    // Process queued commands
    while (commandQueueHead != commandQueueTail) {
        String cmd = commandQueue[commandQueueTail];
        commandQueueTail = (commandQueueTail + 1) % MAX_COMMAND_QUEUE;

        Logger::getInstance().println("BLE command received: " + cmd);

        if (commandCallback) {
            commandCallback(cmd);
        }
    }

    // Drain orientation queue
    if (deviceConnected && orientationQueue) {
        OrientationPacket pkt;
        size_t drained = 0;
        const size_t MAX_DRAIN = 5;
        while (drained < MAX_DRAIN && xQueueReceive(orientationQueue, &pkt, 0) == pdTRUE) {
            sendOrientationData(pkt);
            drained++;
        }
    }

    // Log drop counters
    if (deviceConnected && (millis() - lastDropLog) >= 1000) {
        if (liveOrientationDropped > 0 || liveHomeDropped > 0 || liveDeadzoneDropped > 0) {
            LOGF_WARNING_BLE("BLE drops (1s): orientation=%u, home=%u, deadzone=%u",
                         liveOrientationDropped, liveHomeDropped, liveDeadzoneDropped);
            liveOrientationDropped = 0;
            liveHomeDropped = 0;
            liveDeadzoneDropped = 0;
        }
        lastDropLog = millis();
    }
}

void BleService::handleConnectionState() {
    if (!deviceConnected && oldDeviceConnected) {
        oldDeviceConnected = deviceConnected;
    }
    if (deviceConnected && !oldDeviceConnected) {
        oldDeviceConnected = deviceConnected;
    }
}

// ========== Send Helpers ==========

bool BleService::sendNotify(uint16_t handle, const uint8_t* data, size_t size) {
    if (!deviceConnected || gatts_if == ESP_GATT_IF_NONE) {
        return false;
    }

    // Best-effort: drop if congested
    if (congested || esp_ble_get_sendable_packets_num() < MIN_LIVE_QUEUE) {
        return false;
    }

    esp_err_t ret = esp_ble_gatts_send_indicate(gatts_if, conn_id, handle,
                                                 size, (uint8_t*)data, false);
    return (ret == ESP_OK);
}

bool BleService::sendNotifyReliable(uint16_t handle, const uint8_t* data, size_t size) {
    if (!deviceConnected || gatts_if == ESP_GATT_IF_NONE) {
        return false;
    }

    // Wait for uncongested state
    if (!waitForUncongested(5000)) {
        return false;
    }

    esp_err_t ret = esp_ble_gatts_send_indicate(gatts_if, conn_id, handle,
                                                 size, (uint8_t*)data, false);
    return (ret == ESP_OK);
}

bool BleService::sendIndicate(uint16_t handle, const uint8_t* data, size_t size) {
    if (!deviceConnected || gatts_if == ESP_GATT_IF_NONE) {
        return false;
    }

    // Wait for uncongested
    if (!waitForUncongested(5000)) {
        return false;
    }

    // Clear confirm semaphore
    xSemaphoreTake(confirmSem, 0);

    // Send indication (need_confirm = true)
    esp_err_t ret = esp_ble_gatts_send_indicate(gatts_if, conn_id, handle,
                                                 size, (uint8_t*)data, true);
    if (ret != ESP_OK) {
        return false;
    }

    // Wait for confirmation (timeout 2s)
    if (xSemaphoreTake(confirmSem, pdMS_TO_TICKS(2000)) != pdTRUE) {
        LOG_WARNING_BLE("Indication ACK timeout");
        return false;
    }

    return deviceConnected;
}

bool BleService::waitForUncongested(uint32_t timeoutMs) {
    unsigned long start = millis();

    while (congested || esp_ble_get_sendable_packets_num() == 0) {
        if (!deviceConnected) {
            return false;
        }

        if ((millis() - start) > timeoutMs) {
            LOG_WARNING_BLE("BLE congestion timeout");
            return false;
        }

        // Wait on semaphore with short timeout, then recheck
        xSemaphoreTake(congestionSem, pdMS_TO_TICKS(10));
        vTaskDelay(1);  // Yield to allow other tasks to run
    }

    return true;
}

bool BleService::sendReliableBinary(uint16_t handle, const uint8_t* data, size_t size) {
    if (!deviceConnected) {
        return false;
    }

    size_t chunkSize = (negotiatedMTU > 3) ? (negotiatedMTU - 3) : 20;

    for (size_t offset = 0; offset < size; offset += chunkSize) {
        size_t chunk = std::min(chunkSize, size - offset);

        // Use indications (need_confirm=true) for reliable delivery with ACK
        if (!sendIndicate(handle, data + offset, chunk)) {
            LOG_ERROR_BLE("Reliable binary send failed");
            return false;
        }
    }

    return true;
}

bool BleService::sendReliableText(uint16_t handle, const String& text) {
    if (!deviceConnected) {
        return false;
    }

    size_t maxPayload = (negotiatedMTU > 3) ? (negotiatedMTU - 3) : 20;
    const size_t MAX_TEXT_CHUNK = std::min((size_t)500, maxPayload);

    size_t dataLen = text.length();
    size_t offset = 0;

    while (offset < dataLen) {
        int newlinePos = text.indexOf('\n', offset);
        size_t lineEnd = (newlinePos == -1) ? dataLen : (newlinePos + 1);
        size_t lineLength = lineEnd - offset;

        if (lineLength > MAX_TEXT_CHUNK) {
            // Long line - send in chunks
            size_t lineOffset = offset;
            while (lineOffset < lineEnd) {
                size_t chunkEnd = std::min(lineOffset + MAX_TEXT_CHUNK, lineEnd);
                size_t chunkLen = chunkEnd - lineOffset;

                // Use notifications with congestion waiting (faster than indications for text)
                if (!sendNotifyReliable(handle, (uint8_t*)(text.c_str() + lineOffset), chunkLen)) {
                    return false;
                }
                lineOffset = chunkEnd;
            }
        } else {
            // Use notifications with congestion waiting (faster than indications for text)
            if (!sendNotifyReliable(handle, (uint8_t*)(text.c_str() + offset), lineLength)) {
                return false;
            }
        }

        offset = lineEnd;
    }

    return true;
}

// ========== Public API ==========

bool BleService::sendData(const String& data) {
    if (!deviceConnected) {
        return false;
    }
    return sendReliableText(handles[IDX_MESSAGES_VAL], data);
}

bool BleService::printf(const char* format, ...) {
    char buffer[256];
    va_list args;
    va_start(args, format);
    int len = vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);

    if (len > 0 && len < (int)sizeof(buffer)) {
        return sendData(String(buffer));
    }
    return false;
}

uint16_t BleService::getConnectedCount() const {
    return deviceConnected ? 1 : 0;
}

void BleService::startAdvertising() {
    if (!advDataSet || !scanRspDataSet) {
        LOG_WARNING_BLE("startAdvertising called before adv/scan data configured");
        return;
    }
    esp_ble_gap_start_advertising(&adv_params);
}

void BleService::stopAdvertising() {
    esp_ble_gap_stop_advertising();
}

bool BleService::sendLiveData(uint32_t timestamp, float pitch, float roll, float yaw) {
    if (!deviceConnected) {
        return false;
    }

    char buffer[64];
    snprintf(buffer, sizeof(buffer), "%lu,%.2f,%.2f,%.2f\n", timestamp, pitch, roll, yaw);

    return sendNotify(handles[IDX_MESSAGES_VAL], (uint8_t*)buffer, strlen(buffer));
}

bool BleService::sendOrientationData(const OrientationPacket& packet) {
    if (!deviceConnected) {
        return false;
    }

    bool sent = sendNotify(handles[IDX_ORIENTATION_VAL], (const uint8_t*)&packet, sizeof(OrientationPacket));
    if (!sent) {
        liveOrientationDropped++;
    }
    return sent;
}

bool BleService::enqueueOrientationData(const OrientationPacket& packet) {
    if (!orientationQueue) return false;
    return xQueueOverwrite(orientationQueue, &packet) == pdTRUE;
}

bool BleService::sendParameterNotification(uint8_t paramId, float value) {
    if (!deviceConnected) {
        return false;
    }

    struct __attribute__((packed)) ParameterUpdate {
        uint8_t marker;
        uint8_t param_id;
        float value;
    };

    ParameterUpdate update = {
        .marker = PARAM_NOTIFICATION_MARKER,
        .param_id = paramId,
        .value = value
    };

    return sendNotify(handles[IDX_ORIENTATION_VAL], (uint8_t*)&update, sizeof(update));
}

void BleService::setCommandHandler(void (*cmdCallback)(const String& cmd)) {
    commandCallback = cmdCallback;
}

bool BleService::sendHomePositionData(const uint8_t* data, size_t size) {
    if (!deviceConnected) {
        return false;
    }

    bool sent = sendNotify(handles[IDX_HOME_VAL], data, size);
    if (!sent) liveHomeDropped++;
    return sent;
}

bool BleService::sendDeadZoneData(const uint8_t* data, size_t size) {
    if (!deviceConnected) {
        return false;
    }

    bool sent = sendNotify(handles[IDX_DEADZONE_VAL], data, size);
    if (!sent) liveDeadzoneDropped++;
    return sent;
}

bool BleService::sendBatchTransfer(const uint8_t* data, size_t size) {
    if (!deviceConnected) {
        return false;
    }

    bool result = sendReliableBinary(handles[IDX_BATCH_VAL], data, size);

    if (!result) {
        LOG_ERROR_BLE("BATCH_ABORTED");
    }

    return result;
}

void BleService::setConnectionIntervalForRate(uint16_t bleRateHz) {
    if (!deviceConnected || !peerAddressValid) {
        return;
    }

    esp_ble_conn_update_params_t conn_params;
    memcpy(conn_params.bda, peerAddress, sizeof(esp_bd_addr_t));
    conn_params.latency = 0;     // No slave latency for max throughput
    conn_params.timeout = 400;   // 4 seconds supervision timeout

    if (bleRateHz == 0) {
        // Idle mode: slow interval for power saving
        conn_params.min_int = 24;    // 24 * 1.25ms = 30ms
        conn_params.max_int = 40;    // 40 * 1.25ms = 50ms
        LOGF_INFO_BLE("Setting idle connection interval (30-50ms) for power saving");
    } else {
        // Calculate interval from rate with 20% headroom
        // interval_ms = 1000 / rate * 0.8, then convert to BLE units (1.25ms each)
        // Minimum is 6 (7.5ms), maximum for streaming is 16 (20ms)
        uint16_t intervalMs = (800 / bleRateHz);  // 80% of period in ms
        uint16_t intervalUnits = intervalMs * 10 / 125;  // Convert to 1.25ms units (multiply by 10/12.5)
        if (intervalUnits < 6) intervalUnits = 6;        // Min 7.5ms
        if (intervalUnits > 16) intervalUnits = 16;      // Max 20ms for streaming

        conn_params.min_int = intervalUnits;
        conn_params.max_int = intervalUnits + 4;  // Small range for iOS flexibility

        LOGF_INFO_BLE("Setting connection interval for %u Hz: %u-%u units (%.1f-%.1fms)",
                     bleRateHz, conn_params.min_int, conn_params.max_int,
                     conn_params.min_int * 1.25f, conn_params.max_int * 1.25f);
    }

    esp_err_t ret = esp_ble_gap_update_conn_params(&conn_params);
    if (ret != ESP_OK) {
        LOGF_ERROR_BLE("Failed to update connection params: %s", esp_err_to_name(ret));
    }
}

// ========== Command Handling ==========

void BleService::handleIncomingData(const String& data) {
    lastInputTime = millis();
    lineBuffer += data;

    int newlinePos;
    while ((newlinePos = lineBuffer.indexOf('\n')) >= 0) {
        String line = lineBuffer.substring(0, newlinePos);
        lineBuffer = lineBuffer.substring(newlinePos + 1);

        line.trim();
        if (line.length() == 0) {
            continue;
        }

        if (line.indexOf("{") >= 0) {
            // JSON command starting - may be complete or chunked
            if (isReceivingJson) {
                LOG_WARNING_BLE("Incomplete JSON discarded, starting new JSON");
            }

            // Start new JSON reception
            int jsonStart = line.indexOf("{");
            jsonBuffer = line.substring(jsonStart);
            isReceivingJson = true;
        } else if (isReceivingJson) {
            // Continue receiving chunked JSON
            jsonBuffer += line;
        } else {
            // Text command
            uint8_t nextHead = (commandQueueHead + 1) % MAX_COMMAND_QUEUE;
            if (nextHead != commandQueueTail) {
                commandQueue[commandQueueHead] = line;
                commandQueueHead = nextHead;
            }
            continue;
        }

        // Check if JSON is complete (only reached when handling JSON)
        if (isReceivingJson) {
            int openBraces = 0;
            int closeBraces = 0;
            for (size_t i = 0; i < jsonBuffer.length(); i++) {
                if (jsonBuffer[i] == '{') openBraces++;
                else if (jsonBuffer[i] == '}') closeBraces++;
            }

            if (openBraces > 0 && openBraces == closeBraces && jsonBuffer.endsWith("}")) {
                // Complete JSON received
                isReceivingJson = false;

                uint8_t nextHead = (commandQueueHead + 1) % MAX_COMMAND_QUEUE;
                if (nextHead != commandQueueTail) {
                    commandQueue[commandQueueHead] = jsonBuffer;
                    commandQueueHead = nextHead;
                } else {
                    LOG_WARNING_BLE("Command queue full, JSON dropped");
                }
                jsonBuffer = "";
            }
            // If braces don't balance, isReceivingJson stays true - wait for more chunks or timeout
        }
    }
}
