#include "PowerButton.h"

PowerButton::PowerButton()
    : _state(State::IDLE),
      _stableState(false),
      _rawState(false),
      _hold3sTriggered(false),
      _lastChangeTime(0),
      _pressStartTime(0),
      _initialized(false)
{
}

void PowerButton::begin() {
    // Configure button pin with internal pull-up
    pinMode(BUTTON_PIN, INPUT_PULLUP);

    // Read initial state
    _rawState = readButtonRaw();
    _stableState = _rawState;
    _lastChangeTime = millis();
    _pressStartTime = 0;
    _state = State::IDLE;
    _hold3sTriggered = false;

    _logger.log(Logger::LogLevel::INFO, "PowerButton initialized");
    _initialized = true;
}

void PowerButton::update() {
    if (!_initialized) {
        return;
    }

    // Read current button state
    bool currentRaw = readButtonRaw();

    // Detect state change
    if (currentRaw != _rawState) {
        _rawState = currentRaw;
        _lastChangeTime = millis();
    }

    // Update state machine
    updateStateMachine();
}

bool PowerButton::isHeld3Seconds() {
    // Return true only once when 3-second threshold is crossed
    if (_state == State::HELD_3S && !_hold3sTriggered) {
        _hold3sTriggered = true;
        _logger.log(Logger::LogLevel::INFO, "Button held for 3 seconds - power action triggered");
        return true;
    }
    return false;
}

uint32_t PowerButton::getPressDuration() const {
    if (!_stableState) {
        return 0;
    }
    return millis() - _pressStartTime;
}

bool PowerButton::readButtonRaw() {
    // Read GPIO state and handle active-low logic
    bool pinState = digitalRead(BUTTON_PIN);
    return ACTIVE_LOW ? !pinState : pinState;
}

void PowerButton::updateStateMachine() {
    uint32_t now = millis();
    uint32_t timeSinceChange = now - _lastChangeTime;

    switch (_state) {
        case State::IDLE:
            if (_rawState) {
                // Button pressed - start debouncing
                _state = State::DEBOUNCING;
                _lastChangeTime = now;
            }
            break;

        case State::DEBOUNCING:
            if (!_rawState) {
                // Button released during debounce - back to idle
                _state = State::IDLE;
            } else if (timeSinceChange >= DEBOUNCE_TIME_MS) {
                // Debounce period passed - confirm press
                _stableState = true;
                _pressStartTime = now;
                _state = State::PRESSED;
                _logger.log(Logger::LogLevel::DEBUG, "Button press confirmed (debounced)");
            }
            break;

        case State::PRESSED:
            if (!_rawState) {
                // Button released - back to idle
                _stableState = false;
                _state = State::IDLE;
                _logger.log(Logger::LogLevel::DEBUG, "Button released");
            } else if ((now - _pressStartTime) >= HOLD_TIME_MS) {
                // 3-second threshold reached
                _state = State::HELD_3S;
                _logger.log(Logger::LogLevel::INFO, "Button held for 3 seconds");
            }
            break;

        case State::HELD_3S:
            if (!_rawState) {
                // Button released - back to idle
                _stableState = false;
                _state = State::IDLE;
                _hold3sTriggered = false;  // Reset trigger for next hold
                _logger.log(Logger::LogLevel::DEBUG, "Button released after 3s hold");
            }
            // Stay in this state while button is held
            break;
    }
}