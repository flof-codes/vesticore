#include "HomePositionManager.h"
#include "../processing/OrientationEstimator.h"  // For OrientationData definition
#include "../config/config.h"  // For SIMPLE_STREAMING_LIVE_RATE_HZ

HomePositionManager::HomePositionManager(uint16_t updateRateHz, const HomeConfig& config)
    : _config(config), _updateRateHz(updateRateHz) {

    // Calculate EMA alpha from config
    recalculateEmaAlpha();

    // Initialize AVG mode parameters (estimated duration: 60 seconds default)
    _estimatedTotalSamples = 60 * updateRateHz;  // Default 60-second exercise
    _avgSampleCount = 0;

    // Initialize all volatile variables to default values
    _currentHomePitch = 0.0f;
    _currentHomeRoll = 0.0f;
    _currentHomeYaw = 0.0f;

    _hasSetPosition = false;

    _lastUpdateTime = millis();

    _logger.printf("HomePositionManager initialized: mode=%s, ema_tc=%dms, update_rate=%dHz\n",
                  HomeConfig::adaptationModeToString(_config.adaptation_mode).c_str(),
                  _config.ema_tc_ms, updateRateHz);
}

void HomePositionManager::updateConfig(const HomeConfig& config) {
    _config = config;
    recalculateEmaAlpha();
    _logger.printf("HomePositionManager config updated: mode=%s, ema_tc=%dms\n",
                  HomeConfig::adaptationModeToString(_config.adaptation_mode).c_str(),
                  _config.ema_tc_ms);
}

const HomeConfig& HomePositionManager::getConfig() const {
    return _config;
}

bool HomePositionManager::hasSetPosition() const {
    return _hasSetPosition;
}

void HomePositionManager::setEstimatedDuration(uint32_t durationMs) {
    // Recalculate estimated total samples based on actual exercise duration
    // Multiply first to avoid truncation for sub-second durations, then clamp to minimum 1 sample
    _estimatedTotalSamples = max(1UL, (durationMs * (unsigned long)_updateRateHz) / 1000);
    _logger.printf("HomePositionManager: Estimated duration set to %dms (%d samples at %dHz)\n",
                  durationMs, _estimatedTotalSamples, _updateRateHz);
}

void HomePositionManager::loadBaselineHome(float baseline_pitch, float baseline_roll, float baseline_yaw) {
    if (_config.baseline_contribution_norm <= 0.0f) {
        return;  // Baseline disabled
    }

    _baselinePitch = baseline_pitch;
    _baselineRoll = baseline_roll;
    _baselineYaw = baseline_yaw;
    _hasBaseline = true;

    float beta = _config.baseline_contribution_norm;

    if (_config.adaptation_mode == HomeAdaptationMode::EMA) {
        // One-time blend: h ← (1 - β)·h + β·baseline
        _currentHomePitch = (1.0f - beta) * _currentHomePitch + beta * _baselinePitch;
        _currentHomeRoll = (1.0f - beta) * _currentHomeRoll + beta * _baselineRoll;
        _currentHomeYaw = (1.0f - beta) * _currentHomeYaw + beta * _baselineYaw;
    } else {
        // AVG mode: Initialize with baseline weight
        _avgSampleCount = _estimatedTotalSamples * beta;
        _currentHomePitch = _baselinePitch;
        _currentHomeRoll = _baselineRoll;
        _currentHomeYaw = _baselineYaw;
    }

    _hasSetPosition = true;

    // Reset time tracking for EMA mode to prevent jump on first update
    if (_config.adaptation_mode == HomeAdaptationMode::EMA) {
        _lastUpdateTime = millis();
    }

    _logger.printf("Loaded baseline home: pitch=%.2f, roll=%.2f, yaw=%.2f (weight=%.2f)\n",
                  _baselinePitch, _baselineRoll, _baselineYaw, beta);
}

void HomePositionManager::triggerHomingEvent(float pitch, float roll, float yaw) {
    // Reset time tracking to prevent large dt on next update
    if (_config.adaptation_mode == HomeAdaptationMode::EMA) {
        _lastUpdateTime = millis();
        // Override alpha with homing_contribution_norm for this sample only
        float alpha_event = _config.homing_contribution_norm;
        applyAdaptation(pitch, roll, yaw, alpha_event);
    } else {
        // AVG mode: add weighted samples
        uint32_t new_samples = _estimatedTotalSamples * _config.homing_contribution_norm;
        _avgSampleCount += new_samples;

        // Guard against division by zero (can happen if homing_contribution_norm = 0 or estimatedTotalSamples = 0)
        if (_avgSampleCount == 0) {
            _logger.log(Logger::LogLevel::WARNING, "Homing event with zero weight - ignored");
            return;
        }

        float alpha = new_samples / (float)_avgSampleCount;
        applyAdaptation(pitch, roll, yaw, alpha);
    }

    _hasSetPosition = true;

    _logger.log(Logger::LogLevel::INFO, "Homing event triggered");
}

void HomePositionManager::updateFromSample(const OrientationSample& sample) {
    // Only update offset if we have a set position to adapt from
    if (!_hasSetPosition) {
        return;
    }

    // Normalize angles for proper averaging (especially important for yaw)
    float pitch = normalizeAngle(sample.pitch);
    float roll = normalizeAngle(sample.roll);
    float yaw = normalizeAngle(sample.yaw);

    float alpha;

    if (_config.adaptation_mode == HomeAdaptationMode::EMA) {
        // Time-based alpha
        unsigned long currentTime = millis();
        float dt_ms = currentTime - _lastUpdateTime;
        _lastUpdateTime = currentTime;
        alpha = 1.0f - exp(-dt_ms / _config.ema_tc_ms);
    } else {
        // Sample-count based alpha (AVG mode)
        _avgSampleCount++;
        alpha = 1.0f / _avgSampleCount;
    }

    applyAdaptation(pitch, roll, yaw, alpha);
}

void HomePositionManager::initializeHomePosition(float pitch, float roll, float yaw) {
    // Normalize input angles and set offset directly
    _currentHomePitch = normalizeAngle(pitch);
    _currentHomeRoll = normalizeAngle(roll);
    _currentHomeYaw = normalizeAngle(yaw);
    _hasSetPosition = true;

    // Reset time tracking for EMA mode to prevent jump on first update
    if (_config.adaptation_mode == HomeAdaptationMode::EMA) {
        _lastUpdateTime = millis();
    }
}

PitchRollYaw HomePositionManager::getCurrentHomeOffset() const {
    return PitchRollYaw{_currentHomePitch, _currentHomeRoll, _currentHomeYaw};
}

void HomePositionManager::applyHomeOffsetInternal(float& pitch, float& roll, float& yaw) {
    // Get current home offset
    PitchRollYaw home = getCurrentHomeOffset();

    // Apply offset by subtracting home position
    pitch -= home.pitch;
    roll -= home.roll;
    yaw -= home.yaw;
}

void HomePositionManager::applyHomeOffset(OrientationSample& sample) {
    applyHomeOffsetInternal(sample.pitch, sample.roll, sample.yaw);
}

void HomePositionManager::applyHomeOffset(OrientationData& orientation) {
    applyHomeOffsetInternal(orientation.pitch, orientation.roll, orientation.yaw);
}

void HomePositionManager::resetHome() {
    // Clear offset values
    _currentHomePitch = 0.0f;
    _currentHomeRoll = 0.0f;
    _currentHomeYaw = 0.0f;
    _hasSetPosition = false;

    _logger.log(Logger::LogLevel::INFO, "Home position reset to zero");
}




void HomePositionManager::recalculateEmaAlpha() {
    // Calculate EMA alpha based on config time constant and update rate
    // alpha = 1 - exp(-dt / tc), where dt = 1/updateRateHz seconds
    // For continuous updates: alpha ≈ dt / tc for small dt
    float dt_sec = 1.0f / _updateRateHz;
    float tc_sec = _config.ema_tc_ms / 1000.0f;
    _emaAlpha = dt_sec / tc_sec;
}

void HomePositionManager::applyAdaptation(float pitch, float roll, float yaw, float alpha) {
    // Normalize input angles
    pitch = normalizeAngle(pitch);
    roll = normalizeAngle(roll);
    yaw = normalizeAngle(yaw);

    // Apply EMA formula: h_new = (1-α)*h_old + α*measurement
    _currentHomePitch = (1.0f - alpha) * _currentHomePitch + alpha * pitch;
    _currentHomeRoll = (1.0f - alpha) * _currentHomeRoll + alpha * roll;
    _currentHomeYaw = normalizeAngle((1.0f - alpha) * _currentHomeYaw + alpha * yaw);
}

float HomePositionManager::normalizeAngle(float angle) const {
    // Normalize angle to [-180, 180] range
    while (angle > 180.0f) {
        angle -= 360.0f;
    }
    while (angle < -180.0f) {
        angle += 360.0f;
    }
    return angle;
}

void HomePositionManager::reconfigureRates(uint32_t imuRateHz, uint32_t outputRateHz) {
    // imuRateHz is unused - HomePositionManager only cares about output rate
    (void)imuRateHz;

    _updateRateHz = (uint16_t)outputRateHz;

    // Recalculate EMA alpha based on new update rate using same formula as recalculateEmaAlpha()
    float dt_sec = 1.0f / _updateRateHz;
    float tc_sec = _config.ema_tc_ms / 1000.0f;
    _emaAlpha = dt_sec / tc_sec;

    _logger.printf("HomePositionManager rate reconfigured: %u Hz (alpha: %.6f)\n",
                  outputRateHz, _emaAlpha);
}