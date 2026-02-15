#ifndef CALIBRATION_CONFIG_H
#define CALIBRATION_CONFIG_H

// ===== Sampling Configuration =====
#define CAL_SAMPLE_RATE_HZ 3840              // Calibration sampling rate

// ===== Phase Duration Limits =====
#define CAL_STATIC_MIN_MS 2000              // Minimum 2 seconds
#define CAL_STATIC_MAX_MS 10000             // Maximum 10 seconds
#define CAL_LOOK_DOWN_MIN_MS 2000           // Minimum 2 seconds
#define CAL_LOOK_DOWN_MAX_MS 10000          // Maximum 10 seconds
#define CAL_PHASE_PAUSE_MS 2000             // 2 second pause for repositioning

// ===== Convergence Criteria =====

// Static Phase
#define CAL_STATIC_MIN_SAMPLES 100          // Minimum samples required for static phase
#define CAL_STATIC_VARIANCE_THRESHOLD 0.01f // Maximum total gyro variance for stillness (rad²/s²)
#define CAL_STATIC_GRAVITY_MIN 0.9f         // Minimum gravity magnitude
#define CAL_STATIC_GRAVITY_MAX 1.1f         // Maximum gravity magnitude
#define CAL_CONVERGENCE_CHECK_MS 500        // Check convergence every 500ms

// Look-Down Phase
#define CAL_LOOK_DOWN_MIN_SAMPLES 100       // Minimum samples required (same as static)
#define CAL_LOOK_DOWN_MIN_TILT_DEG 20.0f    // Minimum tilt angle from vertical
#define CAL_LOOK_DOWN_MAX_TILT_DEG 65.0f    // Maximum tilt angle from vertical

// ===== Gravity Estimation =====
#define CAL_GRAVITY_EMA_ALPHA 0.01f         // EMA smoothing factor (0.99 * old + 0.01 * new)

// ===== Audio Feedback =====

// Tone frequencies (Hz)
#define CAL_TONE_STATIC_START_HZ 440        // A4 - Static phase start
#define CAL_TONE_STATIC_COMPLETE_HZ 523     // C5 - Static complete
#define CAL_TONE_LOOK_DOWN_START_HZ 587     // D5 - Look-down phase start
#define CAL_TONE_LOOK_DOWN_COMPLETE_HZ 659  // E5 - Look-down complete
#define CAL_TONE_SUCCESS_C_HZ 523           // C5 - Success chord C
#define CAL_TONE_SUCCESS_E_HZ 659           // E5 - Success chord E
#define CAL_TONE_SUCCESS_G_HZ 784           // G5 - Success chord G
#define CAL_TONE_ERROR_HZ 220               // A3 - Error tone

// Tone durations (ms)
#define CAL_TONE_SHORT_MS 200               // Short beep
#define CAL_TONE_MEDIUM_MS 400              // Medium beep
#define CAL_TONE_LONG_MS 500                // Long beep
#define CAL_TONE_SUCCESS_NOTE_MS 150        // Success melody note duration
#define CAL_TONE_SUCCESS_FINAL_MS 300       // Success melody final note
#define CAL_TONE_GAP_MS 100                 // Gap between tones

// ===== Validation Limits =====
#define CAL_MATRIX_ORTHOGONALITY_TOL 0.1f   // Tolerance for rotation matrix orthogonality check


// ===== Debug Configuration =====
#define CAL_DEBUG_ENABLED                // Uncomment to enable debug output

#ifdef CAL_DEBUG_ENABLED
#include "../system/Logger.h"
#define CAL_DEBUG(x) Logger::getInstance().print(x)
#define CAL_DEBUG_LN(x) Logger::getInstance().println(x)
#else
#define CAL_DEBUG(x)
#define CAL_DEBUG_LN(x)
#endif

#endif // CALIBRATION_CONFIG_H
