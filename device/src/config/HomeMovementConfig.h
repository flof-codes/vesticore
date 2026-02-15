#ifndef HOME_MOVEMENT_CONFIG_H
#define HOME_MOVEMENT_CONFIG_H

#include "../compat/ArduinoCompat.h"
#include <ArduinoJson.h>
#include <vector>
#include "IConfig.h"

/**
 * @file HomeMovementConfig.h
 * @brief Home movement configuration for path-based dynamic home position
 *
 * Implements the home movement specification from device-config-reference.md
 * with support for:
 * - Path-based waypoint interpolation
 * - One-shot and looping modes
 * - Per-axis roll/pitch/yaw offsets
 */

/**
 * Single waypoint in home movement path
 * Defines a position offset at a specific time
 */
struct PathPoint {
    uint32_t time_ms;      // Time offset from segment start (ms)
    float roll_deg;        // Roll offset at this time (degrees)
    float pitch_deg;       // Pitch offset at this time (degrees)
    float yaw_deg;         // Yaw offset at this time (degrees, optional)

    PathPoint() : time_ms(0), roll_deg(0.0f), pitch_deg(0.0f), yaw_deg(0.0f) {}

    PathPoint(uint32_t t, float r, float p, float y = 0.0f)
        : time_ms(t), roll_deg(r), pitch_deg(p), yaw_deg(y) {}

    /**
     * Validate point parameters.
     * @return true if angles are within valid range [-45, 45] degrees
     */
    bool isValid() const {
        return roll_deg >= -45.0f && roll_deg <= 45.0f &&
               pitch_deg >= -45.0f && pitch_deg <= 45.0f &&
               yaw_deg >= -45.0f && yaw_deg <= 45.0f;
    }
};

/**
 * Home movement configuration for path-based dynamic home position
 * Applies time-based offsets to the base home position during exercise execution
 */
class HomeMovementConfig : public IConfig {
public:
    uint32_t period_ms;                // Repeat period (0 = run once/one-shot, >0 = looping)
    std::vector<PathPoint> path;       // Waypoints defining the movement path

    HomeMovementConfig() : period_ms(0) {}

    /**
     * Check if path is defined
     * @return true if path has at least one point
     */
    bool hasPath() const { return !path.empty(); }

    /**
     * Validate the complete configuration.
     * @return true if config has valid path and timing
     */
    bool isValid() const override;

    /**
     * Get total path duration
     * @return Duration in ms (time of last waypoint)
     */
    uint32_t getDuration() const {
        return path.empty() ? 0 : path.back().time_ms;
    }

    /**
     * Parse configuration from JSON.
     * Validates all fields and logs errors for invalid values.
     * @param json JSON object containing home_movement config
     * @return true if parsing succeeded and config is valid
     */
    bool parseFromJson(const JsonObjectConst& json) override;

    /**
     * Serialize configuration to JSON.
     * Only includes period_ms when > 0 (one-shot mode omits it).
     * @param json JSON object to write to
     */
    void serializeToJson(JsonObject& json) const override;
};

#endif // HOME_MOVEMENT_CONFIG_H
