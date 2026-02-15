#ifndef FEEDBACK_LOOP_CONTROLLER_H
#define FEEDBACK_LOOP_CONTROLLER_H

#include <atomic>
#include "../compat/ArduinoCompat.h"
#include "../config/config.h"

// ESP-IDF gptimer is only available in ESP-IDF framework (not Arduino)
#if !defined(ARDUINO) && !defined(UNIT_TEST_BUILD)
#include "driver/gptimer.h"
#define HAS_GPTIMER 1
#else
#define HAS_GPTIMER 0
// Stub type for Arduino/test builds
typedef void* gptimer_handle_t;
#endif

/**
 * Controller for the high-frequency feedback loop task
 *
 * The feedback loop runs at 4kHz on Core 0 and handles:
 * - Orientation estimation
 * - Audio generation
 * - Data tracking
 *
 * This controller allows commands to control when the feedback loop
 * processes data and generates audio feedback using thread-safe atomic operations.
 *
 * Uses ESP-IDF gptimer driver for hardware timer control.
 */
class FeedbackLoopController {
private:
    std::atomic<bool> feedbackLoopEnabled{false};
    gptimer_handle_t timer{nullptr};
    uint32_t currentRateHz{3840};  // Track current rate for alarm reconfiguration

public:
    /**
     * Set the hardware timer reference
     * Must be called during initialization before enable/disable
     */
    void setTimer(gptimer_handle_t gpTimer) {
        timer = gpTimer;
    }

    /**
     * Enable the feedback loop processing
     * When enabled, the 4kHz task will:
     * - Update orientation estimator
     * - Generate audio feedback
     * - Feed data to DataTracker
     */
    void enable() {
        feedbackLoopEnabled.store(true);
#if HAS_GPTIMER
        if (timer) {
            gptimer_start(timer);
        }
#endif
    }

    /**
     * Disable the feedback loop processing
     * The task continues running but skips all processing
     */
    void disable() {
        feedbackLoopEnabled.store(false);
#if HAS_GPTIMER
        if (timer) {
            gptimer_stop(timer);
        }
#endif
    }

    /**
     * Check if feedback loop is currently enabled
     * @return true if feedback loop is processing data
     */
    bool isEnabled() const {
        return feedbackLoopEnabled.load();
    }

    /**
     * Update feedback loop rate at runtime
     * Reconfigures hardware timer alarm period to match new IMU sampling rate
     * @param rateHz New loop rate in Hz (e.g., 3840, 1920)
     */
    void setLoopRate(uint32_t rateHz) {
#if HAS_GPTIMER
        if (!timer) return;

        bool wasEnabled = isEnabled();
        if (wasEnabled) {
            disable();  // Pause timer during reconfiguration
        }

        // Calculate new alarm period using TIMER_RESOLUTION_HZ from config.h
        uint64_t alarmPeriod = TIMER_RESOLUTION_HZ / rateHz;

        gptimer_alarm_config_t alarm_config = {};
        alarm_config.alarm_count = alarmPeriod;
        alarm_config.reload_count = 0;
        alarm_config.flags.auto_reload_on_alarm = true;
        gptimer_set_alarm_action(timer, &alarm_config);

        currentRateHz = rateHz;

        if (wasEnabled) {
            enable();  // Resume timer
        }
#else
        currentRateHz = rateHz;
#endif
    }
};

#endif // FEEDBACK_LOOP_CONTROLLER_H
