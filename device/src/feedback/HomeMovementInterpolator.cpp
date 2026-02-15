#include "HomeMovementInterpolator.h"

HomeMovementInterpolator::HomeMovementInterpolator()
    : _activeConfigIndex(0), _cachedPitch(0.0f), _cachedRoll(0.0f), _cachedYaw(0.0f), _lastIdx(0) {
}

void HomeMovementInterpolator::applyConfig(const HomeMovementConfig* config) {
    // Write to inactive buffer, then atomically swap
    uint8_t inactive = 1 - _activeConfigIndex.load(std::memory_order_acquire);
    HomeMovementConfigBuffer& buf = _configBuffers[inactive];

    // Handle nullptr - disable movement
    if (config == nullptr) {
        buf.config = HomeMovementConfig();
        buf.pathSize = 0;
        buf.periodMs = 0;
        buf.pathDuration = 0;
        buf.startTime = 0;
        _activeConfigIndex.store(inactive, std::memory_order_release);

        // Zero cached values immediately to prevent stale offsets in feedback loop
        _lastIdx = 0;
        _cachedPitch.store(0.0f, std::memory_order_release);
        _cachedRoll.store(0.0f, std::memory_order_release);
        _cachedYaw.store(0.0f, std::memory_order_release);
        return;
    }

    // Skip invalid/disabled configs
    if (!config->isValid() || !config->hasPath()) {
        buf.config = HomeMovementConfig();
        buf.pathSize = 0;
        buf.periodMs = 0;
        buf.pathDuration = 0;
        buf.startTime = 0;
        _activeConfigIndex.store(inactive, std::memory_order_release);

        // Zero cached values immediately to prevent stale offsets in feedback loop
        _lastIdx = 0;
        _cachedPitch.store(0.0f, std::memory_order_release);
        _cachedRoll.store(0.0f, std::memory_order_release);
        _cachedYaw.store(0.0f, std::memory_order_release);
        return;
    }

    // Copy config and cache values for hot path
    buf.config = *config;
    buf.pathSize = buf.config.path.size();
    buf.periodMs = buf.config.period_ms;
    buf.pathDuration = buf.config.path.back().time_ms;
    buf.startTime = millis();

    // Atomic swap - reader will now see the new config
    _activeConfigIndex.store(inactive, std::memory_order_release);

    // Reset local search state and cached values
    _lastIdx = 0;
    _cachedPitch.store(0.0f, std::memory_order_release);
    _cachedRoll.store(0.0f, std::memory_order_release);
    _cachedYaw.store(0.0f, std::memory_order_release);
}

bool HomeMovementInterpolator::isEnabled() const {
    const HomeMovementConfigBuffer& buf = _configBuffers[_activeConfigIndex.load(std::memory_order_acquire)];
    return buf.pathSize > 0;
}

void HomeMovementInterpolator::update() {
    // Read from active config buffer (lock-free, consistent snapshot)
    const HomeMovementConfigBuffer& buf = _configBuffers[_activeConfigIndex.load(std::memory_order_acquire)];

    if (buf.pathSize == 0) {
        _cachedPitch.store(0.0f, std::memory_order_release);
        _cachedRoll.store(0.0f, std::memory_order_release);
        _cachedYaw.store(0.0f, std::memory_order_release);
        return;
    }

    // Calculate elapsed time since movement start
    uint32_t elapsedMs = millis() - buf.startTime;

    // Handle looping if period is set
    if (buf.periodMs > 0) {
        elapsedMs = elapsedMs % buf.periodMs;
    } else if (elapsedMs >= buf.pathDuration) {
        // One-shot mode - stay at last point
        _cachedPitch.store(buf.config.path.back().pitch_deg, std::memory_order_release);
        _cachedRoll.store(buf.config.path.back().roll_deg, std::memory_order_release);
        _cachedYaw.store(buf.config.path.back().yaw_deg, std::memory_order_release);
        return;
    }

    // Find surrounding points
    size_t idx1, idx2;
    if (!findSurroundingPoints(buf, elapsedMs, idx1, idx2)) {
        _cachedPitch.store(0.0f, std::memory_order_release);
        _cachedRoll.store(0.0f, std::memory_order_release);
        _cachedYaw.store(0.0f, std::memory_order_release);
        return;
    }

    // Check for wraparound interpolation (idx2 == SIZE_MAX means wrap to first)
    if (idx2 == SIZE_MAX) {
        // Interpolate from last point to first point (at periodMs)
        const PathPoint& p1 = buf.config.path[idx1];  // Last point
        const PathPoint& p2 = buf.config.path[0];     // First point (target at periodMs)

        float timeDelta = buf.periodMs - p1.time_ms;
        float t = (timeDelta > 0) ? (float)(elapsedMs - p1.time_ms) / timeDelta : 0.0f;
        t = constrain(t, 0.0f, 1.0f);

        _cachedPitch.store(interpolate(t, p1.pitch_deg, p2.pitch_deg), std::memory_order_release);
        _cachedRoll.store(interpolate(t, p1.roll_deg, p2.roll_deg), std::memory_order_release);
        _cachedYaw.store(interpolate(t, p1.yaw_deg, p2.yaw_deg), std::memory_order_release);
        return;
    }

    // If both indices are the same, we're at a single point
    if (idx1 == idx2) {
        _cachedPitch.store(buf.config.path[idx1].pitch_deg, std::memory_order_release);
        _cachedRoll.store(buf.config.path[idx1].roll_deg, std::memory_order_release);
        _cachedYaw.store(buf.config.path[idx1].yaw_deg, std::memory_order_release);
        return;
    }

    // Calculate interpolation factor
    const PathPoint& p1 = buf.config.path[idx1];
    const PathPoint& p2 = buf.config.path[idx2];

    float timeDelta = p2.time_ms - p1.time_ms;
    float t = (timeDelta > 0) ? (float)(elapsedMs - p1.time_ms) / timeDelta : 0.0f;
    t = constrain(t, 0.0f, 1.0f);

    // Linear interpolation for each axis and store to cache
    _cachedPitch.store(interpolate(t, p1.pitch_deg, p2.pitch_deg), std::memory_order_release);
    _cachedRoll.store(interpolate(t, p1.roll_deg, p2.roll_deg), std::memory_order_release);
    _cachedYaw.store(interpolate(t, p1.yaw_deg, p2.yaw_deg), std::memory_order_release);
}

void HomeMovementInterpolator::getCurrentOffset(float& rollOffset,
                                               float& pitchOffset,
                                               float& yawOffset) const {
    // Return cached values (thread-safe read)
    pitchOffset = _cachedPitch.load(std::memory_order_acquire);
    rollOffset = _cachedRoll.load(std::memory_order_acquire);
    yawOffset = _cachedYaw.load(std::memory_order_acquire);
}

void HomeMovementInterpolator::applyOffset(OrientationData& orientation) const {
    // Subtract cached movement offset (thread-safe read)
    orientation.pitch -= _cachedPitch.load(std::memory_order_acquire);
    orientation.roll -= _cachedRoll.load(std::memory_order_acquire);
    orientation.yaw -= _cachedYaw.load(std::memory_order_acquire);
}

void HomeMovementInterpolator::applyOffset(OrientationSample& sample) const {
    // Subtract cached movement offset (thread-safe read)
    sample.pitch -= _cachedPitch.load(std::memory_order_acquire);
    sample.roll -= _cachedRoll.load(std::memory_order_acquire);
    sample.yaw -= _cachedYaw.load(std::memory_order_acquire);
}

float HomeMovementInterpolator::interpolate(float t, float v1, float v2) {
    return v1 + t * (v2 - v1);
}

bool HomeMovementInterpolator::findSurroundingPoints(const HomeMovementConfigBuffer& buf,
                                                     uint32_t elapsedMs,
                                                     size_t& idx1, size_t& idx2) {
    if (buf.pathSize < 1) {
        return false;
    }

    // Check if time wrapped (looping) or went backwards - reset to start
    if (_lastIdx < buf.pathSize && elapsedMs < buf.config.path[_lastIdx].time_ms) {
        _lastIdx = 0;
    }

    // Handle time before first point
    if (elapsedMs <= buf.config.path[0].time_ms) {
        _lastIdx = 0;
        idx1 = 0;
        idx2 = 0;
        return true;
    }

    // Search forward from last known position
    for (size_t i = _lastIdx; i < buf.pathSize - 1; i++) {
        if (elapsedMs >= buf.config.path[i].time_ms &&
            elapsedMs <= buf.config.path[i + 1].time_ms) {
            _lastIdx = i;
            idx1 = i;
            idx2 = i + 1;
            return true;
        }
    }

    // Time after last point - check if we should wraparound
    if (buf.periodMs > 0 && buf.pathSize > 0) {
        // Looping mode: interpolate from last point toward first point
        // Use SIZE_MAX as special marker for wraparound
        _lastIdx = buf.pathSize - 1;
        idx1 = buf.pathSize - 1;  // Last point
        idx2 = SIZE_MAX;          // Special marker for wraparound to first
        return true;
    }

    // One-shot mode: stay at last point
    _lastIdx = buf.pathSize - 1;
    idx1 = buf.pathSize - 1;
    idx2 = buf.pathSize - 1;
    return true;
}
