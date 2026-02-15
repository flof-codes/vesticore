#ifndef CALIBRATION_TYPES_H
#define CALIBRATION_TYPES_H

#include "../../compat/ArduinoCompat.h"
#include "../../types/Vec3.h"

// Calibration phase states
enum CalibrationPhase {
    CAL_IDLE,              // Not calibrating
    CAL_STATIC_RUNNING,    // User standing still for gravity measurement
    CAL_STATIC_WAIT,       // 2 second pause for repositioning
    CAL_LOOK_DOWN_RUNNING, // User tilted forward, holding still
    CAL_PROCESSING,        // Computing final matrices
    CAL_COMPLETE,          // Success
    CAL_FAILED             // Error occurred
};

// Calibration modes
enum CalibrationMode {
    CAL_MODE_FULL   // Full motion-based calibration
};

// Audio feedback events
enum CalibrationAudioEvent {
    CAL_AUDIO_STATIC_START,
    CAL_AUDIO_STATIC_COMPLETE,
    CAL_AUDIO_LOOK_DOWN_START,
    CAL_AUDIO_LOOK_DOWN_COMPLETE,
    CAL_AUDIO_SUCCESS,
    CAL_AUDIO_FAILED
};

// User-specific calibration data (saved per user)
struct UserCalibrationData {
    uint32_t userId;                        // User identifier
    float rotation_left_to_head[3][3];      // left IMU frame → head frame rotation matrix
    float rotation_right_to_head[3][3];      // right IMU frame → head frame rotation matrix
    uint32_t timestamp;                     // Unix timestamp of calibration
    uint8_t quality_score;                  // Calibration quality 0-100

    // Baseline home position (accumulated from exercises)
    float baseline_home_pitch = 0.0f;
    float baseline_home_roll = 0.0f;
    float baseline_home_yaw = 0.0f;
    bool has_baseline_home = false;

    // Constructor
    UserCalibrationData() : userId(0), timestamp(0), quality_score(0),
                            baseline_home_pitch(0.0f), baseline_home_roll(0.0f),
                            baseline_home_yaw(0.0f), has_baseline_home(false) {
        // Initialize rotation matrices to identity
        for (int i = 0; i < 3; i++) {
            for (int j = 0; j < 3; j++) {
                rotation_left_to_head[i][j] = (i == j) ? 1.0f : 0.0f;
                rotation_right_to_head[i][j] = (i == j) ? 1.0f : 0.0f;
            }
        }
    }
};

// Running statistics for real-time calibration (per IMU)
struct RunningStats {
    // Sample counting
    int valid_count;         // Number of valid samples

    // Axis detection (Welford's algorithm - used for stillness detection)
    Vec3 mean_gyro;          // Running mean
    Vec3 M2_gyro;            // Running sum of squared differences from mean
    float variance[3];       // Variance per axis [X, Y, Z]

    // Gravity estimation
    Vec3 gravity_est;        // Upright gravity (from static phase)
    Vec3 tilted_gravity_est; // Tilted gravity (from look-down phase)

    // Convergence tracking
    uint32_t last_check_ms;  // Timestamp of last convergence check

    // Constructor
    RunningStats() :
        valid_count(0),
        mean_gyro(0, 0, 0),
        M2_gyro(0, 0, 0),
        gravity_est(0, 0, -1),       // Initial guess: gravity pointing down
        tilted_gravity_est(0, 0, -1), // Initial guess: gravity pointing down
        last_check_ms(0) {
        variance[0] = variance[1] = variance[2] = 0.0f;
    }

    void reset() {
        valid_count = 0;
        mean_gyro = Vec3(0, 0, 0);
        M2_gyro = Vec3(0, 0, 0);
        variance[0] = variance[1] = variance[2] = 0.0f;
        last_check_ms = 0;
    }
};

// Complete calibration state
struct CalibrationState {
    CalibrationPhase phase;
    uint32_t phase_start_ms;
    bool convergence_achieved;

    RunningStats stats_left;
    RunningStats stats_right;

    // Detected axes (indices: 0=X, 1=Y, 2=Z)
    int pitch_axis_left;
    int pitch_axis_right;
    int yaw_axis_left;
    int yaw_axis_right;

    // Axis signs
    int forward_sign;

    // Constructor
    CalibrationState() :
        phase(CAL_IDLE),
        phase_start_ms(0),
        convergence_achieved(false),
        pitch_axis_left(-1),
        pitch_axis_right(-1),
        yaw_axis_left(-1),
        yaw_axis_right(-1),
        forward_sign(1) {}

    void reset() {
        phase = CAL_IDLE;
        phase_start_ms = 0;
        convergence_achieved = false;
        stats_left.reset();
        stats_right.reset();
        pitch_axis_left = -1;
        pitch_axis_right = -1;
        yaw_axis_left = -1;
        yaw_axis_right = -1;
        forward_sign = 1;
    }
};

#endif // CALIBRATION_TYPES_H
