#include "TactileFeedback.h"
#include "../processing/OrientationEstimator.h"  // For OrientationData definition

TactileFeedback::TactileFeedback()
    : _activeConfigIndex(0),
      _leftDuty(0),
      _rightDuty(0),
      _config(),
      _initialized(false) {
    // Initialize both hot path buffers as disabled
    for (int b = 0; b < 2; b++) {
        _configBuffers[b] = TactileConfigBuffer();  // max_intensity = 0 (disabled)
    }
    // Initialize authoritative config as disabled
    _config.max_intensity = 0.0f;
}

void TactileFeedback::begin() {
    // Initialize PWM channels
    initializePWM();

    // Clear all outputs initially
    clearAllOutputs();

    _initialized = true;

    _logger.printf("TactileFeedback initialized: pins %d (left), %d (right)\n",
                  GPIO_LEFT, GPIO_RIGHT);
    _logger.printf("PWM: %d Hz, %d-bit resolution, channels %d/%d\n",
                  PWM_FREQUENCY, PWM_RESOLUTION, PWM_CHANNEL_LEFT, PWM_CHANNEL_RIGHT);
}

void TactileFeedback::initializePWM() {
    // Setup LEDC channels for PWM
    ledcSetup(PWM_CHANNEL_LEFT, PWM_FREQUENCY, PWM_RESOLUTION);
    ledcSetup(PWM_CHANNEL_RIGHT, PWM_FREQUENCY, PWM_RESOLUTION);

    // Attach pins to channels
    ledcAttachPin(GPIO_LEFT, PWM_CHANNEL_LEFT);
    ledcAttachPin(GPIO_RIGHT, PWM_CHANNEL_RIGHT);

    // Start with 0 duty cycle
    ledcWrite(PWM_CHANNEL_LEFT, 0);
    ledcWrite(PWM_CHANNEL_RIGHT, 0);
}

void TactileFeedback::applyConfig(const HapticConfig* config) {
    // Write to inactive buffer, then atomically swap
    uint8_t inactive = 1 - _activeConfigIndex.load(std::memory_order_acquire);
    TactileConfigBuffer& buf = _configBuffers[inactive];

    // Handle nullptr - disable haptic feedback
    if (config == nullptr) {
        if (_initialized) {
            clearAllOutputs();
        }
        _config = HapticConfig();
        _config.max_intensity = 0.0f;  // Disabled sentinel

        // Update inactive buffer as disabled
        buf = TactileConfigBuffer();  // max_intensity = 0, max_duty = 0
        _activeConfigIndex.store(inactive, std::memory_order_release);

        _logger.println("Haptic feedback disabled");
        return;
    }

    // Copy to authoritative config
    _config = *config;

    // Populate hot path buffer
    buf.mode = config->mode;
    buf.input = config->input;
    buf.invert = config->invert;
    buf.saturation_deg = config->saturation_deg;
    buf.max_intensity = config->max_intensity;
    buf.max_duty = static_cast<uint8_t>(config->max_intensity * PWM_MAX_DUTY);

    // Atomic swap - reader will now see the new config
    _activeConfigIndex.store(inactive, std::memory_order_release);

    _logger.printf("Haptic config applied: mode=%s, axis=%s, invert=%d, sat=%.1f, max=%.2f\n",
                  HapticConfig::modeToString(_config.mode),
                  HapticConfig::axisToString(_config.input),
                  _config.invert ? 1 : 0,
                  _config.saturation_deg,
                  _config.max_intensity);
}

void TactileFeedback::update(float pitch, float roll, float yaw) {
    // Read from active config buffer (lock-free, consistent snapshot)
    const TactileConfigBuffer& buf = _configBuffers[_activeConfigIndex.load(std::memory_order_acquire)];

    // Skip if not initialized or disabled
    if (!_initialized || buf.max_intensity <= 0.0f) {
        return;
    }

    // Get input value based on configured axis
    float inputValue = 0.0f;
    switch (buf.input) {
        case HapticAxis::PITCH:
            inputValue = pitch;
            break;
        case HapticAxis::ROLL:
            inputValue = roll;
            break;
        case HapticAxis::YAW:
            inputValue = yaw;
            break;
    }

    // Apply invert if configured
    if (buf.invert) {
        inputValue = -inputValue;
    }

    // Calculate duty cycle based on mode
    uint8_t duty = 0;
    float magnitude = fabs(inputValue);

    if (magnitude > ACTIVATION_THRESHOLD) {
        if (buf.mode == HapticMode::BINARY) {
            // Binary mode: on at max_intensity when outside deadzone
            duty = buf.max_duty;
        } else {
            // Linear mode: intensity = clamp(|angle| / saturation_deg, 0, 1) * max_intensity
            float normalized = magnitude / buf.saturation_deg;
            normalized = constrain(normalized, 0.0f, 1.0f);
            duty = static_cast<uint8_t>(normalized * buf.max_duty);
        }
    }

    // Determine which motor to activate based on sign
    uint8_t newLeftDuty = 0;
    uint8_t newRightDuty = 0;

    if (magnitude > ACTIVATION_THRESHOLD) {
        if (inputValue < 0) {
            newLeftDuty = duty;
        } else {
            newRightDuty = duty;
        }
    }

    // Update left motor if duty changed
    if (newLeftDuty != _leftDuty) {
        ledcWrite(PWM_CHANNEL_LEFT, newLeftDuty);
        _leftDuty = newLeftDuty;
    }

    // Update right motor if duty changed
    if (newRightDuty != _rightDuty) {
        ledcWrite(PWM_CHANNEL_RIGHT, newRightDuty);
        _rightDuty = newRightDuty;
    }
}

void TactileFeedback::update(const OrientationData& orientation) {
    update(orientation.pitch, orientation.roll, orientation.yaw);
}

void TactileFeedback::clearAllOutputs() {
    ledcWrite(PWM_CHANNEL_LEFT, 0);
    ledcWrite(PWM_CHANNEL_RIGHT, 0);
    _leftDuty = 0;
    _rightDuty = 0;
}
