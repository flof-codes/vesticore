#include "DeadZone.h"
#include "../types/OrientationTypes.h"  // For OrientationData definition
#include <cmath>

// Axis name lookup for logging
static const char* AXIS_NAMES[DeadZone::NUM_AXES] = {"Pitch", "Roll", "Yaw"};

// Helper to access DeadzoneConfig enabled flag by axis index
inline bool isAxisEnabled(const DeadzoneConfig& cfg, int axis) {
    switch (axis) {
        case DeadZone::PITCH: return cfg.pitch_enabled;
        case DeadZone::ROLL: return cfg.roll_enabled;
        case DeadZone::YAW: return cfg.yaw_enabled;
        default: return false;
    }
}

// Helper to access DeadzoneAxisConfig by axis index
inline const DeadzoneAxisConfig& getAxisConfig(const DeadzoneConfig& cfg, int axis) {
    switch (axis) {
        case DeadZone::PITCH: return cfg.pitch;
        case DeadZone::ROLL: return cfg.roll;
        default: return cfg.yaw;
    }
}

// Helper to get orientation value by axis index
inline float getOrientationAxis(const OrientationData& o, int axis) {
    switch (axis) {
        case DeadZone::PITCH: return o.pitch;
        case DeadZone::ROLL: return o.roll;
        default: return o.yaw;
    }
}

// Helper to get mutable orientation reference by axis index
inline float& getOrientationAxisRef(OrientationData& o, int axis) {
    switch (axis) {
        case DeadZone::PITCH: return o.pitch;
        case DeadZone::ROLL: return o.roll;
        default: return o.yaw;
    }
}

// Helper to get sample value by axis index
inline float getSampleAxis(const OrientationSample& s, int axis) {
    switch (axis) {
        case DeadZone::PITCH: return s.pitch;
        case DeadZone::ROLL: return s.roll;
        default: return s.yaw;
    }
}

// Helper for rectangular deadzone scaling on a single axis
inline void applyRectDeadzone(float& value, float threshold, float maxDeg) {
    float absVal = fabsf(value);
    if (absVal < threshold) {
        value = 0.0f;
    } else {
        float scale = maxDeg / (maxDeg - threshold);
        value = copysignf(scale * (absVal - threshold), value);
    }
}

// Helper for ellipse: add normalized squared contribution for one axis
inline void addNormDist2(float& normDist2, float value, float invThreshold) {
    float norm = value * invThreshold;
    normDist2 += norm * norm;
}

// Helper for ellipse: apply scaling to one axis
inline void applyEllipseScaling(float& value, float invNormDist, float scaleFactor) {
    float boundary = value * invNormDist;
    value = boundary + (value - boundary) * scaleFactor;
}

DeadZone::DeadZone(uint16_t updateRateHz)
    : _activeHotPathIndex(0),
      _perMetronomePhaseEnabled(false),
      _transitionStartMs(0),
      _inTransition(false),
      _currentPhase(0),
      _updateRateHz(updateRateHz) {

    // Initialize both hot path buffers
    for (int b = 0; b < 2; b++) {
        for (int i = 0; i < NUM_AXES; i++) {
            _hotPathBuffers[b].currentDeadZone[i] = DEADZONE_INITIAL;
            _hotPathBuffers[b].axisEnabled[i] = false;
            _hotPathBuffers[b].cachedScaling.inv[i] = 1.0f / DEADZONE_INITIAL;
        }
        _hotPathBuffers[b].shape = DeadzoneConfig::Shape::RECT;
        _hotPathBuffers[b].cachedScaling.avgThreshold = DEADZONE_INITIAL;
        _hotPathBuffers[b].cachedScaling.scaleFactor = DEADZONE_MAX_DEG / (DEADZONE_MAX_DEG - DEADZONE_INITIAL);
    }

    _logger.printf("DeadZone service initialized with update rate: %dHz\n", updateRateHz);
}

DeadZone::~DeadZone() {
    // Nothing to clean up
}

bool DeadZone::applyDeadZone(OrientationData& orientation) const {
    // Read from active hot path buffer (lock-free, consistent snapshot)
    const DeadzoneHotPathBuffer& buf = _hotPathBuffers[_activeHotPathIndex.load(std::memory_order_acquire)];

    switch (buf.shape) {
        case DeadzoneConfig::Shape::RECT:
            // Independent axis scaling - disabled axes pass through unchanged
            for (int axis = 0; axis < NUM_AXES; axis++) {
                if (buf.axisEnabled[axis]) {
                    applyRectDeadzone(getOrientationAxisRef(orientation, axis), buf.currentDeadZone[axis], DEADZONE_MAX_DEG);
                }
            }
            break;

        case DeadzoneConfig::Shape::ELLIPSE: {
            // Elliptical scaling - disabled axes pass through unchanged
            float normDist2 = 0.0f;
            for (int axis = 0; axis < NUM_AXES; axis++) {
                if (buf.axisEnabled[axis]) {
                    addNormDist2(normDist2, getOrientationAxis(orientation, axis), buf.cachedScaling.inv[axis]);
                }
            }

            // Inside deadzone (with small margin to reduce boundary jitter)
            if (normDist2 < 1.0201f) {  // 1.01^2 - includes ~1% margin
                for (int axis = 0; axis < NUM_AXES; axis++) {
                    if (buf.axisEnabled[axis]) {
                        getOrientationAxisRef(orientation, axis) = 0.0f;
                    }
                }
                break;
            }

            // Outside deadzone - apply scaling to enabled axes only
            float invNormDist = 1.0f / sqrtf(normDist2);
            float scaleFactor = buf.cachedScaling.scaleFactor;
            for (int axis = 0; axis < NUM_AXES; axis++) {
                if (buf.axisEnabled[axis]) {
                    applyEllipseScaling(getOrientationAxisRef(orientation, axis), invNormDist, scaleFactor);
                }
            }
            break;
        }
    }

    return true;
}

void DeadZone::updateFromSample(int phase, const OrientationSample& sample) {
    // Calculate elapsed time and update transition state
    uint32_t currentTime = millis();
    updateTransition(currentTime);

    // Check if any ENABLED axis is in ADAPTIVE mode
    bool hasAdaptive = false;
    for (int axis = 0; axis < NUM_AXES; axis++) {
        if (isAxisEnabled(_currentConfig, axis) &&
            getAxisConfig(_currentConfig, axis).mode == DeadzoneAxisConfig::Mode::ADAPTIVE) {
            hasAdaptive = true;
            break;
        }
    }

    // If all static and no transition active, we can skip RMS tracking
    if (!hasAdaptive && !_inTransition) {
        return;  // All static modes with no active transition, nothing to update
    }

    // Constrain phase to valid range
    // When per-metronome-phase is disabled, we always use phase 0 for per-segment/per-exercise tracking
    if (phase < 0 || phase >= DEADZONE_MAX_PHASES) {
        phase = 0;
    }

    _currentPhase = phase;
    PhaseRMSData& phaseData = _phaseData[phase];

    // Only update RMS tracking if we have adaptive axes
    if (hasAdaptive) {
        // Update alpha for each adaptive axis based on current EMA time constant
        for (int axis = 0; axis < NUM_AXES; axis++) {
            const auto& axisCfg = getAxisConfig(_currentConfig, axis);
            if (isAxisEnabled(_currentConfig, axis) && axisCfg.mode == DeadzoneAxisConfig::Mode::ADAPTIVE) {
                phaseData.alpha[axis] = DeadzoneAxisConfig::calculateAlpha(_axisState[axis].current_ema_tc_ms, _updateRateHz);
            }
        }

        // Update RMS values for adaptive mode
        updateRMSValues(phaseData, sample);
    }

    // Calculate new deadzone thresholds (needed for both adaptive and transitioning static axes)
    float newThresholds[NUM_AXES];
    calculateDeadzoneThresholds(phaseData, newThresholds);

    // Update current deadzone values
    updateCurrentDeadzoneValues(newThresholds);
}

void DeadZone::updateTransition(uint32_t currentMs) {
    if (!_inTransition) return;

    uint32_t elapsed = currentMs - _transitionStartMs;

    for (int axis = 0; axis < NUM_AXES; axis++) {
        if (!_axisState[axis].in_transition) continue;

        const auto& axisCfg = getAxisConfig(_currentConfig, axis);

        if (_axisState[axis].transition_duration_ms == 0 ||
            elapsed >= static_cast<uint32_t>(_axisState[axis].transition_duration_ms)) {
            // Transition complete
            _axisState[axis].in_transition = false;
            if (axisCfg.mode == DeadzoneAxisConfig::Mode::STATIC) {
                _axisState[axis].current_size_deg = axisCfg.static_config.size_deg.target;
                _currentDeadZone[axis] = axisCfg.static_config.size_deg.target;
            } else {
                _axisState[axis].current_sd_factor = axisCfg.adaptive_config.sd_factor.target;
                _axisState[axis].current_ema_tc_ms = axisCfg.adaptive_config.ema_tc_ms.target;
            }
        } else {
            // Interpolate based on progress
            float progress = (float)elapsed / (float)_axisState[axis].transition_duration_ms;
            if (axisCfg.mode == DeadzoneAxisConfig::Mode::STATIC) {
                _axisState[axis].current_size_deg = interpolateValue(
                    axisCfg.static_config.size_deg.init,
                    axisCfg.static_config.size_deg.target,
                    progress);
            } else {
                _axisState[axis].current_sd_factor = interpolateValue(
                    axisCfg.adaptive_config.sd_factor.init,
                    axisCfg.adaptive_config.sd_factor.target,
                    progress);
                _axisState[axis].current_ema_tc_ms = interpolateValue(
                    axisCfg.adaptive_config.ema_tc_ms.init,
                    axisCfg.adaptive_config.ema_tc_ms.target,
                    progress);
            }
        }
    }

    // Update global transition flag
    bool wasInTransition = _inTransition;
    _inTransition = _axisState[PITCH].in_transition ||
                    _axisState[ROLL].in_transition ||
                    _axisState[YAW].in_transition;

    // If transition just completed, update hot path buffer for final values
    if (wasInTransition && !_inTransition) {
        updateHotPathBuffer();
    }
}

float DeadZone::interpolateValue(float init, float target, float progress) const {
    return init + (target - init) * progress;
}

void DeadZone::applyBounds(float& size, const BoundsConfig& bounds) const {
    size = constrain(size, bounds.min, bounds.max);
}

void DeadZone::updateRMSValues(PhaseRMSData& phaseData, const OrientationSample& sample) {
    for (int axis = 0; axis < NUM_AXES; axis++) {
        const auto& axisCfg = getAxisConfig(_currentConfig, axis);
        if (isAxisEnabled(_currentConfig, axis) && axisCfg.mode == DeadzoneAxisConfig::Mode::ADAPTIVE) {
            float val = fabs(getSampleAxis(sample, axis));
            phaseData.rms[axis] = phaseData.alpha[axis] * (val * val) +
                                  (1.0f - phaseData.alpha[axis]) * phaseData.rms[axis];
        }
    }
}

void DeadZone::calculateDeadzoneThresholds(const PhaseRMSData& phaseData, float newThresholds[NUM_AXES]) const {
    // Initialize with current values
    for (int axis = 0; axis < NUM_AXES; axis++) {
        newThresholds[axis] = _currentDeadZone[axis];
    }

    for (int axis = 0; axis < NUM_AXES; axis++) {
        if (!isAxisEnabled(_currentConfig, axis)) {
            // If disabled, axis passes through unchanged (threshold = 0)
            continue;
        }

        const auto& axisCfg = getAxisConfig(_currentConfig, axis);
        if (axisCfg.mode == DeadzoneAxisConfig::Mode::STATIC) {
            newThresholds[axis] = _axisState[axis].current_size_deg;
        } else {
            float sd = sqrt(phaseData.rms[axis]) * _axisState[axis].current_sd_factor;
            newThresholds[axis] = constrain(sd, DEADZONE_AUTO_MIN, DEADZONE_AUTO_MAX);
            // Apply size bounds
            applyBounds(newThresholds[axis], axisCfg.adaptive_config.size_bounds_deg);
        }
    }
}

void DeadZone::updateCurrentDeadzoneValues(const float newThresholds[NUM_AXES]) {
    bool changed = false;

    for (int axis = 0; axis < NUM_AXES; axis++) {
        const auto& axisCfg = getAxisConfig(_currentConfig, axis);
        // Update if ENABLED and (in ADAPTIVE mode or during STATIC transition)
        if (isAxisEnabled(_currentConfig, axis) &&
            (axisCfg.mode == DeadzoneAxisConfig::Mode::ADAPTIVE || _inTransition)) {
            if (_currentDeadZone[axis] != newThresholds[axis]) {
                _currentDeadZone[axis] = newThresholds[axis];
                changed = true;
            }
        }
    }

    // Update hot path buffer if thresholds changed
    if (changed) {
        updateHotPathBuffer();
    }
}

void DeadZone::applyConfig(const DeadzoneConfig* config) {
    // Detect if we're coming from disabled state (exercise start)
    // This replaces the old isFirstSegment parameter
    bool wasDisabled = !isEnabled();

    // Handle nullptr - full reset for pass-through mode
    if (config == nullptr) {
        // Set all thresholds to 0 (pass-through)
        for (int i = 0; i < NUM_AXES; i++) {
            _currentDeadZone[i] = 0.0f;
        }

        // Reset axis state (variance tracking, transition state)
        for (int i = 0; i < NUM_AXES; i++) {
            _axisState[i] = AxisTransitionState();  // Reset to defaults
        }

        // Clear transition flags
        _inTransition = false;
        _transitionStartMs = 0;

        // Store disabled config (all axes disabled)
        _currentConfig = DeadzoneConfig();  // Default has all axes disabled

        // Reset per-metronome-phase mode
        _perMetronomePhaseEnabled = false;

        // Update hot path buffer for pass-through
        updateHotPathBuffer();

        return;
    }

    // Store configuration
    _currentConfig = *config;

    // Initialize per-axis transition durations and flags (only for enabled axes)
    for (int axis = 0; axis < NUM_AXES; axis++) {
        const auto& axisCfg = getAxisConfig(*config, axis);
        bool enabled = isAxisEnabled(*config, axis);

        _axisState[axis].transition_duration_ms = enabled ? axisCfg.transition_ms : 0;
        _axisState[axis].in_transition = enabled && (axisCfg.transition_ms > 0);

        // Initialize start values
        if (enabled) {
            if (axisCfg.mode == DeadzoneAxisConfig::Mode::STATIC) {
                _axisState[axis].current_size_deg = axisCfg.static_config.size_deg.init;
                _currentDeadZone[axis] = axisCfg.static_config.size_deg.init;
            } else {
                _axisState[axis].current_size_deg = axisCfg.adaptive_config.init_size_deg;
                _axisState[axis].current_sd_factor = axisCfg.adaptive_config.sd_factor.init;
                _axisState[axis].current_ema_tc_ms = axisCfg.adaptive_config.ema_tc_ms.init;
                _currentDeadZone[axis] = axisCfg.adaptive_config.init_size_deg;
            }
        } else {
            // Disabled axis: set to 0 (no deadzone, all values pass through)
            _axisState[axis].current_size_deg = 0.0f;
            _currentDeadZone[axis] = 0.0f;
        }
    }

    // Set global transition flag if ANY enabled axis is transitioning
    _inTransition = _axisState[PITCH].in_transition ||
                    _axisState[ROLL].in_transition ||
                    _axisState[YAW].in_transition;

    // Initialize shared transition start time
    if (_inTransition) {
        _transitionStartMs = millis();
    }

    // If no transition is configured, set to init values immediately (respecting enabled state)
    if (!_inTransition) {
        for (int axis = 0; axis < NUM_AXES; axis++) {
            if (isAxisEnabled(*config, axis)) {
                const auto& axisCfg = getAxisConfig(*config, axis);
                _currentDeadZone[axis] = axisCfg.mode == DeadzoneAxisConfig::Mode::STATIC ?
                                         axisCfg.static_config.size_deg.init :
                                         axisCfg.adaptive_config.init_size_deg;
                _axisState[axis].current_size_deg = _currentDeadZone[axis];
            }
        }
    }

    // Set per-metronome-phase mode from variance_tracking
    _perMetronomePhaseEnabled = (config->variance_tracking == DeadzoneVarianceTracking::PER_METRONOME_PHASE);

    // Initialize phase RMS data based on variance_tracking mode and state transition:
    // - Coming from disabled (wasDisabled): Always reset (exercise start)
    // - PER_EXERCISE: Preserve RMS across segment transitions within exercise
    // - PER_SEGMENT / PER_METRONOME_PHASE: Reset on every segment
    bool shouldResetRMS = wasDisabled ||
                          (config->variance_tracking != DeadzoneVarianceTracking::PER_EXERCISE);

    if (shouldResetRMS) {
        for (int i = 0; i < DEADZONE_MAX_PHASES; i++) {
            for (int axis = 0; axis < NUM_AXES; axis++) {
                const auto& axisCfg = getAxisConfig(*config, axis);
                if (isAxisEnabled(*config, axis) && axisCfg.mode == DeadzoneAxisConfig::Mode::ADAPTIVE) {
                    float targetRMS = pow(_currentDeadZone[axis] / _axisState[axis].current_sd_factor, 2.0f);
                    _phaseData[i].rms[axis] = targetRMS;
                    _phaseData[i].alpha[axis] = DeadzoneAxisConfig::calculateAlpha(
                        axisCfg.adaptive_config.ema_tc_ms.init, _updateRateHz);
                } else {
                    _phaseData[i].rms[axis] = 1.0f;
                    _phaseData[i].alpha[axis] = 0.01f;  // Default alpha for non-adaptive/disabled
                }
            }
        }
    }

    _logger.printf("DeadZone configured - Shape: %s, Variance tracking: %s, Enabled: [P:%c R:%c Y:%c]\n",
                  DeadzoneConfig::shapeToString(config->shape),
                  DeadzoneConfig::varianceTrackingToString(config->variance_tracking),
                  config->pitch_enabled ? 'Y' : 'N',
                  config->roll_enabled ? 'Y' : 'N',
                  config->yaw_enabled ? 'Y' : 'N');

    // Debug output for each axis
    for (int axis = 0; axis < NUM_AXES; axis++) {
        if (isAxisEnabled(*config, axis)) {
            const auto& axisCfg = getAxisConfig(*config, axis);
            _logger.printf("  %s: mode=%s, init=%.2f, transition=%dms",
                          AXIS_NAMES[axis],
                          DeadzoneAxisConfig::modeToString(axisCfg.mode),
                          _currentDeadZone[axis],
                          axisCfg.transition_ms);
            if (axisCfg.mode == DeadzoneAxisConfig::Mode::STATIC) {
                _logger.printf(", target=%.2f", axisCfg.static_config.size_deg.target);
            } else {
                _logger.printf(", sd_factor=[%.2f,%.2f], ema_tc=[%.0f,%.0f]ms",
                              axisCfg.adaptive_config.sd_factor.init,
                              axisCfg.adaptive_config.sd_factor.target,
                              axisCfg.adaptive_config.ema_tc_ms.init,
                              axisCfg.adaptive_config.ema_tc_ms.target);
            }
            _logger.println("");
        } else {
            _logger.printf("  %s: DISABLED\n", AXIS_NAMES[axis]);
        }
    }

    // Populate hot path buffer with initial values and swap
    updateHotPathBuffer();
}

float DeadZone::getCurrentPitchDeadzone() const {
    return _currentDeadZone[PITCH];
}

float DeadZone::getCurrentRollDeadzone() const {
    return _currentDeadZone[ROLL];
}

float DeadZone::getCurrentYawDeadzone() const {
    return _currentDeadZone[YAW];
}

PitchRollYaw DeadZone::getCurrentDeadzone() const {
    return PitchRollYaw{_currentDeadZone[PITCH], _currentDeadZone[ROLL], _currentDeadZone[YAW]};
}

bool DeadZone::isEnabled() const {
    return _currentConfig.pitch_enabled || _currentConfig.roll_enabled || _currentConfig.yaw_enabled;
}

void DeadZone::reconfigureRates(uint32_t imuRateHz, uint32_t outputRateHz) {
    // imuRateHz is unused - DeadZone only cares about output rate
    (void)imuRateHz;

    _updateRateHz = (uint16_t)outputRateHz;

    _logger.printf("DeadZone rate reconfigured: %u Hz\n", outputRateHz);
}

void DeadZone::updateHotPathBuffer() {
    // Write to inactive buffer, then atomically swap
    uint8_t inactive = 1 - _activeHotPathIndex.load(std::memory_order_acquire);
    DeadzoneHotPathBuffer& buf = _hotPathBuffers[inactive];

    // Copy current config state
    buf.shape = _currentConfig.shape;
    for (int axis = 0; axis < NUM_AXES; axis++) {
        buf.axisEnabled[axis] = isAxisEnabled(_currentConfig, axis);
        buf.currentDeadZone[axis] = _currentDeadZone[axis];
    }

    // Cache reciprocals to avoid divisions in hot path
    // Use safe minimum to avoid division by zero
    constexpr float MIN_THRESHOLD = 0.001f;

    float thresholds[NUM_AXES];
    for (int axis = 0; axis < NUM_AXES; axis++) {
        thresholds[axis] = fmax(_currentDeadZone[axis], MIN_THRESHOLD);
        buf.cachedScaling.inv[axis] = 1.0f / thresholds[axis];
    }

    // Average threshold for ellipse scaling - only include ENABLED axes
    float thresholdSum = 0.0f;
    int enabledCount = 0;

    for (int axis = 0; axis < NUM_AXES; axis++) {
        if (buf.axisEnabled[axis]) {
            thresholdSum += thresholds[axis];
            enabledCount++;
        }
    }

    if (enabledCount > 0) {
        buf.cachedScaling.avgThreshold = thresholdSum / (float)enabledCount;
    } else {
        buf.cachedScaling.avgThreshold = 0.0f;  // No axes enabled
    }

    // Precompute scale factor: DEADZONE_MAX_DEG / (DEADZONE_MAX_DEG - avgThreshold)
    float denominator = DEADZONE_MAX_DEG - buf.cachedScaling.avgThreshold;
    if (denominator > 0.1f) {
        buf.cachedScaling.scaleFactor = DEADZONE_MAX_DEG / denominator;
    } else {
        buf.cachedScaling.scaleFactor = 1.0f;  // Fallback for edge case
    }

    // Atomic swap - reader will now see the new config
    _activeHotPathIndex.store(inactive, std::memory_order_release);
}
