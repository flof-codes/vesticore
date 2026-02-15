#include "SettingsStorage.h"
#include "../system/Logger.h"
#include <cstring>
#include <cstdio>

SettingsStorage::SettingsStorage() {
    // NVS handles are opened/closed per operation for safety
}

SettingsStorage::~SettingsStorage() {
    // Nothing to clean up - handles are closed after each operation
}

bool SettingsStorage::initNvsFlash() {
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        // NVS partition was truncated or new version found, erase and retry
        LOG_WARNING("NVS partition issue, erasing and re-initializing...");
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    if (ret != ESP_OK) {
        LOGF_ERROR("NVS flash init failed: %s", esp_err_to_name(ret));
        return false;
    }
    LOG_INFO("NVS flash initialized");
    return true;
}

void SettingsStorage::getCalibrationNamespace(uint32_t userId, char* buffer) {
    snprintf(buffer, 16, "%s%lu", CALIBRATION_NS_PREFIX, (unsigned long)userId);
}

void SettingsStorage::getRotationKey(const char* prefix, int row, int col, char* buffer) {
    snprintf(buffer, 8, "%s%d%d", prefix, row, col);
}

esp_err_t SettingsStorage::nvsSetFloat(nvs_handle_t handle, const char* key, float value) {
    return nvs_set_blob(handle, key, &value, sizeof(float));
}

esp_err_t SettingsStorage::nvsGetFloat(nvs_handle_t handle, const char* key, float* value, float defaultVal) {
    size_t required_size = sizeof(float);
    esp_err_t err = nvs_get_blob(handle, key, value, &required_size);
    if (err != ESP_OK) {
        *value = defaultVal;
    }
    return err;
}

bool SettingsStorage::saveUserCalibration(uint32_t userId, const UserCalibrationData& calibData) {
    // Validate userId matches
    if (calibData.userId != userId) {
        LOGF_ERROR("userId mismatch: %lu != %lu", (unsigned long)userId, (unsigned long)calibData.userId);
        return false;
    }

    char ns[16];
    getCalibrationNamespace(userId, ns);

    nvs_handle_t handle;
    esp_err_t err = nvs_open(ns, NVS_READWRITE, &handle);
    if (err != ESP_OK) {
        LOGF_ERROR("Failed to open NVS namespace: %s (err: %s)", ns, esp_err_to_name(err));
        return false;
    }

    // Save scalar values
    nvs_set_u32(handle, KEY_USER_ID, calibData.userId);
    nvs_set_u32(handle, KEY_TIMESTAMP, calibData.timestamp);
    nvs_set_u8(handle, KEY_QUALITY, calibData.quality_score);

    // Save rotation matrices (3x3 = 9 values each)
    char keyBuf[8];
    for (int row = 0; row < 3; row++) {
        for (int col = 0; col < 3; col++) {
            getRotationKey(KEY_ROT_LEFT_PREFIX, row, col, keyBuf);
            nvsSetFloat(handle, keyBuf, calibData.rotation_left_to_head[row][col]);
            getRotationKey(KEY_ROT_RIGHT_PREFIX, row, col, keyBuf);
            nvsSetFloat(handle, keyBuf, calibData.rotation_right_to_head[row][col]);
        }
    }

    // Save baseline home position
    nvsSetFloat(handle, KEY_BASE_PITCH, calibData.baseline_home_pitch);
    nvsSetFloat(handle, KEY_BASE_ROLL, calibData.baseline_home_roll);
    nvsSetFloat(handle, KEY_BASE_YAW, calibData.baseline_home_yaw);
    nvs_set_u8(handle, KEY_HAS_BASE, calibData.has_baseline_home ? 1 : 0);

    // Commit and close
    err = nvs_commit(handle);
    nvs_close(handle);

    if (err != ESP_OK) {
        LOGF_ERROR("NVS commit failed: %s", esp_err_to_name(err));
        return false;
    }

    LOGF_INFO("Calibration saved for user %lu (quality: %d)", (unsigned long)userId, calibData.quality_score);
    return true;
}

bool SettingsStorage::loadUserCalibration(uint32_t userId, UserCalibrationData& calibData) {
    char ns[16];
    getCalibrationNamespace(userId, ns);

    nvs_handle_t handle;
    esp_err_t err = nvs_open(ns, NVS_READONLY, &handle);
    if (err != ESP_OK) {
        LOGF_WARNING("No calibration found for user %lu", (unsigned long)userId);
        return false;
    }

    // Check if userId key exists (validates namespace has data)
    uint32_t storedUserId = 0;
    err = nvs_get_u32(handle, KEY_USER_ID, &storedUserId);
    if (err != ESP_OK) {
        nvs_close(handle);
        LOGF_WARNING("Calibration namespace empty for user %lu", (unsigned long)userId);
        return false;
    }

    // Load scalar values
    calibData.userId = storedUserId;
    nvs_get_u32(handle, KEY_TIMESTAMP, &calibData.timestamp);
    nvs_get_u8(handle, KEY_QUALITY, &calibData.quality_score);

    // Validate loaded userId matches requested
    if (calibData.userId != userId) {
        nvs_close(handle);
        LOGF_ERROR("Loaded userId mismatch: %lu != %lu", (unsigned long)calibData.userId, (unsigned long)userId);
        return false;
    }

    // Load rotation matrices
    char keyBuf[8];
    for (int row = 0; row < 3; row++) {
        for (int col = 0; col < 3; col++) {
            getRotationKey(KEY_ROT_LEFT_PREFIX, row, col, keyBuf);
            nvsGetFloat(handle, keyBuf, &calibData.rotation_left_to_head[row][col], 0.0f);
            getRotationKey(KEY_ROT_RIGHT_PREFIX, row, col, keyBuf);
            nvsGetFloat(handle, keyBuf, &calibData.rotation_right_to_head[row][col], 0.0f);
        }
    }

    // Load baseline home position
    nvsGetFloat(handle, KEY_BASE_PITCH, &calibData.baseline_home_pitch, 0.0f);
    nvsGetFloat(handle, KEY_BASE_ROLL, &calibData.baseline_home_roll, 0.0f);
    nvsGetFloat(handle, KEY_BASE_YAW, &calibData.baseline_home_yaw, 0.0f);
    uint8_t hasBase = 0;
    nvs_get_u8(handle, KEY_HAS_BASE, &hasBase);
    calibData.has_baseline_home = (hasBase != 0);

    nvs_close(handle);

    LOGF_INFO("Calibration loaded for user %lu (quality: %d)", (unsigned long)userId, calibData.quality_score);
    return true;
}

bool SettingsStorage::hasUserCalibration(uint32_t userId) {
    char ns[16];
    getCalibrationNamespace(userId, ns);

    nvs_handle_t handle;
    esp_err_t err = nvs_open(ns, NVS_READONLY, &handle);
    if (err != ESP_OK) {
        return false;
    }

    // Check if userId key exists
    uint32_t storedUserId = 0;
    err = nvs_get_u32(handle, KEY_USER_ID, &storedUserId);
    nvs_close(handle);

    return (err == ESP_OK);
}

bool SettingsStorage::deleteUserCalibration(uint32_t userId) {
    char ns[16];
    getCalibrationNamespace(userId, ns);

    nvs_handle_t handle;
    esp_err_t err = nvs_open(ns, NVS_READWRITE, &handle);
    if (err != ESP_OK) {
        LOGF_WARNING("Failed to open namespace for deletion: %s", ns);
        return false;
    }

    // Erase all keys in namespace
    err = nvs_erase_all(handle);
    if (err == ESP_OK) {
        err = nvs_commit(handle);
    }
    nvs_close(handle);

    if (err == ESP_OK) {
        LOGF_INFO("Calibration deleted for user %lu", (unsigned long)userId);
        return true;
    } else {
        LOGF_ERROR("Failed to delete calibration for user %lu: %s", (unsigned long)userId, esp_err_to_name(err));
        return false;
    }
}

uint32_t SettingsStorage::getCalibrationTimestamp(uint32_t userId) {
    char ns[16];
    getCalibrationNamespace(userId, ns);

    nvs_handle_t handle;
    if (nvs_open(ns, NVS_READONLY, &handle) != ESP_OK) {
        return 0;
    }

    uint32_t timestamp = 0;
    nvs_get_u32(handle, KEY_TIMESTAMP, &timestamp);
    nvs_close(handle);

    return timestamp;
}

uint8_t SettingsStorage::getCalibrationQuality(uint32_t userId) {
    char ns[16];
    getCalibrationNamespace(userId, ns);

    nvs_handle_t handle;
    if (nvs_open(ns, NVS_READONLY, &handle) != ESP_OK) {
        return 0;
    }

    uint8_t quality = 0;
    nvs_get_u8(handle, KEY_QUALITY, &quality);
    nvs_close(handle);

    return quality;
}
