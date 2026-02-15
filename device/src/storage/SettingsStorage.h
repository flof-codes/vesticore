#ifndef SETTINGS_STORAGE_H
#define SETTINGS_STORAGE_H

#include "../compat/ArduinoCompat.h"
#include "nvs_flash.h"
#include "nvs.h"
#include "../commands/CMD/CalibrationTypes.h"

/**
 * Persistent settings storage for user-specific and global device settings
 *
 * Uses ESP32 NVS (Non-Volatile Storage) via ESP-IDF nvs API to persist:
 * - User-specific calibration data (motion-based IMU→head frame matrices)
 * - Future: Global bias estimates
 * - Future: Other user preferences
 *
 * Storage Architecture:
 * - User calibration: namespace "cal_<userId>" for each user
 * - Global settings: namespace "global" (future)
 * - Each namespace can store up to 95KB
 * - UserCalibrationData ~80 bytes → supports 1000+ users per device
 */
class SettingsStorage {
private:
    // Namespace naming
    static constexpr const char* CALIBRATION_NS_PREFIX = "cal_";
    static constexpr const char* GLOBAL_NS = "global";

    // Key names for calibration data
    static constexpr const char* KEY_USER_ID = "userId";
    static constexpr const char* KEY_TIMESTAMP = "timestamp";
    static constexpr const char* KEY_QUALITY = "quality";

    // Rotation matrix keys (9 floats per matrix = 18 keys total)
    static constexpr const char* KEY_ROT_LEFT_PREFIX = "r1_";  // r1_00, r1_01, ..., r1_22
    static constexpr const char* KEY_ROT_RIGHT_PREFIX = "r2_";  // r2_00, r2_01, ..., r2_22

    // Baseline home position keys (3 floats + 1 bool = 4 keys)
    static constexpr const char* KEY_BASE_PITCH = "b_pitch";
    static constexpr const char* KEY_BASE_ROLL = "b_roll";
    static constexpr const char* KEY_BASE_YAW = "b_yaw";
    static constexpr const char* KEY_HAS_BASE = "has_base";

    /**
     * Get calibration namespace for userId
     * @param userId User identifier
     * @param buffer Buffer to store namespace (must be at least 16 bytes)
     */
    void getCalibrationNamespace(uint32_t userId, char* buffer);

    /**
     * Get rotation matrix key name
     * @param prefix "r1_" or "r2_"
     * @param row Matrix row (0-2)
     * @param col Matrix column (0-2)
     * @param buffer Buffer to store key (must be at least 8 bytes)
     */
    void getRotationKey(const char* prefix, int row, int col, char* buffer);

    /**
     * Helper to store float as blob in NVS (since NVS doesn't have native float support)
     */
    esp_err_t nvsSetFloat(nvs_handle_t handle, const char* key, float value);
    esp_err_t nvsGetFloat(nvs_handle_t handle, const char* key, float* value, float defaultVal);

public:
    SettingsStorage();
    ~SettingsStorage();

    /**
     * Initialize NVS flash storage
     * Call this early in setup() before using any storage functions
     * @return true if initialization successful
     */
    static bool initNvsFlash();

    // ========================================
    // USER CALIBRATION STORAGE
    // ========================================

    /**
     * Save user-specific calibration data to persistent storage
     * @param userId User identifier (must match calibData.userId)
     * @param calibData Complete calibration data structure
     * @return true if save successful, false otherwise
     */
    bool saveUserCalibration(uint32_t userId, const UserCalibrationData& calibData);

    /**
     * Load user-specific calibration data from persistent storage
     * @param userId User identifier to load
     * @param calibData Reference to structure to fill with loaded data
     * @return true if load successful, false if not found or error
     */
    bool loadUserCalibration(uint32_t userId, UserCalibrationData& calibData);

    /**
     * Check if calibration data exists for userId
     * @param userId User identifier to check
     * @return true if calibration data exists, false otherwise
     */
    bool hasUserCalibration(uint32_t userId);

    /**
     * Delete user-specific calibration data
     * @param userId User identifier to delete
     * @return true if deletion successful, false otherwise
     */
    bool deleteUserCalibration(uint32_t userId);

    /**
     * Get timestamp of last calibration for userId
     * @param userId User identifier
     * @return Unix timestamp, or 0 if not found
     */
    uint32_t getCalibrationTimestamp(uint32_t userId);

    /**
     * Get quality score of calibration for userId
     * @param userId User identifier
     * @return Quality score 0-100, or 0 if not found
     */
    uint8_t getCalibrationQuality(uint32_t userId);

    // ========================================
    // FUTURE: GLOBAL SETTINGS
    // ========================================

    // bool saveGlobalBias(const BiasData& bias);
    // bool loadGlobalBias(BiasData& bias);
    // bool hasGlobalBias();
};

#endif // SETTINGS_STORAGE_H
