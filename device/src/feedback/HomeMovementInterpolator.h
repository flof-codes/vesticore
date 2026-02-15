#ifndef HOME_MOVEMENT_INTERPOLATOR_H
#define HOME_MOVEMENT_INTERPOLATOR_H

#include "../compat/ArduinoCompat.h"
#include <atomic>
#include "../config/ExerciseConfig.h"
#include "../types/OrientationTypes.h"
#include "../types/IConfigState.h"

/**
 * @brief Double-buffered config for lock-free hot path access
 *
 * Contains the configuration and precomputed values.
 * Writer updates inactive buffer, then atomically swaps index.
 * Reader always gets a complete, consistent snapshot.
 */
struct HomeMovementConfigBuffer {
    HomeMovementConfig config;
    uint32_t startTime;
    uint32_t periodMs;      // Cached period (0 = one-shot)
    uint32_t pathDuration;  // Cached path duration (last waypoint time)
    size_t pathSize;        // Cached path size (0 = disabled)

    HomeMovementConfigBuffer()
        : startTime(0), periodMs(0), pathDuration(0), pathSize(0) {}
};

/**
 * HomeMovementInterpolator - Manages time-based home position movement
 *
 * Provides linear interpolation between path waypoints to create smooth
 * home position offset transitions. Supports both one-shot and looping modes.
 *
 * Thread-safe via double-buffering for lock-free hot path access.
 */
class HomeMovementInterpolator : public IConfigState<HomeMovementConfig> {
public:
    HomeMovementInterpolator();

    /**
     * Apply home movement configuration
     * Pass nullptr to disable
     * Valid config will auto-start the movement with current time
     * @param config Pointer to home movement configuration, or nullptr to disable
     */
    void applyConfig(const HomeMovementConfig* config) override;

    /**
     * Check if home movement is active
     * @return True if config has valid path
     */
    bool isEnabled() const override;

    /**
     * Update cached movement offset based on current time
     * Must be called from main loop at regular intervals (at output rate)
     * This is the only method that modifies _lastIdx and performs interpolation
     */
    void update();

    /**
     * Get current movement offset (returns cached values from last update())
     * Thread-safe for use from any thread
     * @param rollOffset [out] Roll offset in degrees
     * @param pitchOffset [out] Pitch offset in degrees
     * @param yawOffset [out] Yaw offset in degrees
     */
    void getCurrentOffset(float& rollOffset, float& pitchOffset, float& yawOffset) const;

    /**
     * Apply home movement offset to orientation data
     * Subtracts cached offset from orientation (shifts target position)
     * Thread-safe for use from any thread (uses cached values from update())
     * @param orientation Orientation data to modify in-place
     */
    void applyOffset(OrientationData& orientation) const;

    /**
     * Apply home movement offset to orientation sample
     * Subtracts cached offset from sample (shifts target position)
     * Thread-safe for use from any thread (uses cached values from update())
     * @param sample Orientation sample to modify in-place
     */
    void applyOffset(OrientationSample& sample) const;

private:
    // Double-buffered config for lock-free hot path access
    // Writer updates inactive buffer, then atomically swaps index
    HomeMovementConfigBuffer _configBuffers[2];
    std::atomic<uint8_t> _activeConfigIndex{0};

    // Cached offset values (written by update(), read by getCurrentOffset()/applyOffset())
    std::atomic<float> _cachedPitch{0.0f};
    std::atomic<float> _cachedRoll{0.0f};
    std::atomic<float> _cachedYaw{0.0f};

    // Search state for interpolation (only accessed by update())
    size_t _lastIdx;

    /**
     * Linear interpolation between two values
     */
    float interpolate(float t, float v1, float v2);

    /**
     * Find path points surrounding given time
     * Uses _lastIdx for incremental search optimization (only called from update())
     */
    bool findSurroundingPoints(const HomeMovementConfigBuffer& buf, uint32_t elapsedMs,
                               size_t& idx1, size_t& idx2);
};

#endif // HOME_MOVEMENT_INTERPOLATOR_H
