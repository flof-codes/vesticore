#include "CalibrationCommand.h"
#include "../../system/Logger.h"
#include "../../system/PowerManager.h"
#include "../../storage/SettingsStorage.h"
#include "../../system/RateManager.h"
#include "../../config/ExerciseConfig.h"
#include <cmath>

// ==============================================================================
// CONSTRUCTOR & INITIALIZATION
// ==============================================================================

CalibrationCommand::CalibrationCommand(OrientationEstimator* estimator,
                                     MultiIMU* imu,
                                     FeedbackLoopController* feedbackCtrl,
                                     AudioGenerator* audio,
                                     SettingsStorage* storage,
                                     RateManager* rateMgr,
                                     uint32_t userId)
    : BaseCommand("calibration"),
      orientationEstimator(estimator),
      multiIMU(imu),
      feedbackController(feedbackCtrl),
      audioGenerator(audio),
      settingsStorage(storage),
      rateManager(rateMgr),
      userId(userId),
      lastProgressUpdate(0),
      lastConvergenceCheck(0) {

    calibrationState.reset();
}

bool CalibrationCommand::doExecute() {
    PowerManager::resetIdleTimer();  // Reset idle timer on calibration start

    LOG_INFO("Starting motion-based calibration");
    LOG_INFO("Follow audio cues to perform motions");

    // Pause feedback loop before reconfiguring
    feedbackController->disable();

    // Temporarily change IMU to calibration frequency
    // Direct ODR change is sufficient for calibration (no full pipeline reconfiguration needed)
    uint32_t actualFreq = multiIMU->setOutputDataRate(CAL_SAMPLE_RATE_HZ);
    if (actualFreq == 0) {
        LOG_ERROR("Failed to set IMU rate for calibration");
        actualFreq = CAL_SAMPLE_RATE_HZ;  // Fallback
    }

    LOG_INFO(String("Calibration at ") + String(actualFreq) + String(" Hz"));

    // Allow bias convergence before starting calibration
    LOG_INFO("Waiting for bias convergence...");

    unsigned long startWait = millis();
    while (millis() - startWait < 1500) {
        orientationEstimator->checkAndUpdate();
        delay(1);
    }

    // Check if bias is valid
    if (orientationEstimator->isBiasValid()) {
        LOG_INFO("✓ Bias converged - starting calibration");
    } else {
        LOG_WARNING("✗ Bias not fully converged");
        LOG_WARNING("High gyro bias/noise prevents stillness detection");
        LOG_WARNING("Proceeding with calibration anyway...");
    }

    // CRITICAL: Clear any existing calibration by loading identity matrices
    // This ensures we read unrotated IMU data during calibration
    LOG_INFO("Clearing existing calibration (loading identity matrices)");
    UserCalibrationData identityCalib;  // Constructor initializes to identity
    identityCalib.userId = userId;
    orientationEstimator->loadCalibration(&identityCalib);

    // Start with static phase
    transitionToPhase(CAL_STATIC_RUNNING);
    return true;
}

// ==============================================================================
// UPDATE & MAIN LOOP
// ==============================================================================

void CalibrationCommand::update() {
    if (state != RUNNING) return;

    // Use bias-corrected data from OrientationEstimator
    // This applies HybridBias correction before calibration processing
    // NOTE: getBiasAndRotationCorrectedData returns gyro in DEGREES/s, need to convert to radians/s
    if (orientationEstimator->checkAndUpdate()) {
        MultiIMU::DualImuData correctedData;
        orientationEstimator->getBiasAndRotationCorrectedData(correctedData);

        // Convert to Vec3 format with DEG_TO_RAD conversion for gyro data
        // Using DEG_TO_RAD macro from Arduino.h (0.017453292519943295769236907684886)
        Vec3 gyroLeft(correctedData.left.gyro.x * DEG_TO_RAD,
                     correctedData.left.gyro.y * DEG_TO_RAD,
                     correctedData.left.gyro.z * DEG_TO_RAD);
        Vec3 accelLeft(correctedData.left.accel.x, correctedData.left.accel.y, correctedData.left.accel.z);
        Vec3 gyroRight(correctedData.right.gyro.x * DEG_TO_RAD,
                      correctedData.right.gyro.y * DEG_TO_RAD,
                      correctedData.right.gyro.z * DEG_TO_RAD);
        Vec3 accelRight(correctedData.right.accel.x, correctedData.right.accel.y, correctedData.right.accel.z);

        // Process the sample for current phase
        if (calibrationState.phase == CAL_STATIC_RUNNING || calibrationState.phase == CAL_LOOK_DOWN_RUNNING) {
            processSample(gyroLeft, accelLeft, gyroRight, accelRight);
        }
    }

    uint32_t currentTime = millis();
    uint32_t elapsedTime = currentTime - calibrationState.phase_start_ms;

    // Check for timeouts
    if (calibrationState.phase == CAL_STATIC_RUNNING && elapsedTime > CAL_STATIC_MAX_MS) {
        LOG_WARNING("Static calibration timeout");
        transitionToPhase(CAL_FAILED);
        setCompleted();
        return;
    }

    if (calibrationState.phase == CAL_LOOK_DOWN_RUNNING && elapsedTime > CAL_LOOK_DOWN_MAX_MS) {
        LOG_WARNING("Look-down calibration timeout");
        transitionToPhase(CAL_FAILED);
        setCompleted();
        return;
    }

    // Check convergence periodically
    if (currentTime - lastConvergenceCheck >= CAL_CONVERGENCE_CHECK_MS) {
        lastConvergenceCheck = currentTime;

        bool converged = false;
        if (calibrationState.phase == CAL_STATIC_RUNNING) {
            converged = checkStaticConvergence();
            if (converged) {
                LOG_INFO("Static phase converged");
                transitionToPhase(CAL_STATIC_WAIT);
            }
        } else if (calibrationState.phase == CAL_LOOK_DOWN_RUNNING) {
            converged = checkLookDownConvergence();
            if (converged) {
                LOG_INFO("Look-down phase converged");
                transitionToPhase(CAL_PROCESSING);
            }
        }
    }

    // Handle phase transitions
    if (calibrationState.phase == CAL_STATIC_WAIT) {
        // Recalculate elapsed time for this phase (convergence check above may have changed phase_start_ms)
        uint32_t waitElapsed = millis() - calibrationState.phase_start_ms;
        if (waitElapsed >= CAL_PHASE_PAUSE_MS) {
            LOG_DEBUG("[DEBUG WAIT] 2 seconds elapsed! Transitioning to look-down");
            transitionToPhase(CAL_LOOK_DOWN_RUNNING);
        }
    } else if (calibrationState.phase == CAL_PROCESSING) {
        calculateRotationMatrices();

        if (validateCalibration()) {
            calibData.quality_score = calculateQualityScore();
            LOG_INFO(String("Calibration complete! Quality: ") + String(calibData.quality_score) + String("/100"));

            // Load calibration into OrientationEstimator
            orientationEstimator->loadCalibration(&calibData);

            // Save calibration to persistent storage
            if (settingsStorage && settingsStorage->saveUserCalibration(userId, calibData)) {
                LOG_INFO(String("Calibration saved to persistent storage for user ") + String(userId));
            } else {
                LOG_ERROR(String("Failed to save calibration for user ") + String(userId));
            }

            // Restore system state
            restoreSystemState();

            transitionToPhase(CAL_COMPLETE);
            setCompleted();
        } else {
            LOG_ERROR("Calibration validation failed");
            transitionToPhase(CAL_FAILED);
            setCompleted();
        }
    }

    // Progress updates
    if (currentTime - lastProgressUpdate >= 1000) {
        float progress = getProgress();
        LOG_INFO(String("Calibration progress: ") + String(progress * 100.0f, 1) + String("%"));
        lastProgressUpdate = currentTime;
    }
}

void CalibrationCommand::stop() {
    LOG_WARNING("Calibration stopped by user");

    // Restore system state
    restoreSystemState();

    transitionToPhase(CAL_FAILED);
    setCompleted();
}

void CalibrationCommand::restoreSystemState() {
    // Restore system default rates using RateManager
    if (rateManager) {
        rateManager->restoreSystemDefaults();
        LOG_INFO("Restored system default rates");
    } else {
        LOG_WARNING("Failed to restore rates (missing manager)");
    }

    // Disable audio feedback (exercises will enable when needed)
    if (audioGenerator) {
        audioGenerator->applyConfig(nullptr);
    }

    // Disable feedback loop (exercises will enable when starting)
    if (feedbackController) {
        feedbackController->disable();
    }
}

float CalibrationCommand::getProgress() const {
    uint32_t elapsed = millis() - calibrationState.phase_start_ms;

    switch (calibrationState.phase) {
        case CAL_STATIC_RUNNING:
            return min(1.0f, (float)elapsed / (float)CAL_STATIC_MAX_MS) * 0.4f;
        case CAL_STATIC_WAIT:
            return 0.4f;
        case CAL_LOOK_DOWN_RUNNING:
            return 0.4f + min(1.0f, (float)elapsed / (float)CAL_LOOK_DOWN_MAX_MS) * 0.5f;
        case CAL_PROCESSING:
            return 0.9f;
        case CAL_COMPLETE:
            return 1.0f;
        default:
            return 0.0f;
    }
}

String CalibrationCommand::getResults() {
    if (calibrationState.phase == CAL_COMPLETE) {
        return String("Calibration successful - Quality: ") + String(calibData.quality_score) + "/100";
    } else if (calibrationState.phase == CAL_FAILED) {
        return "Calibration failed - Please retry";
    }
    return "Calibration in progress";
}

// ==============================================================================
// SAMPLE PROCESSING (500 Hz)
// ==============================================================================

void CalibrationCommand::processSample(const Vec3& gyroLeft, const Vec3& accelLeft,
                                      const Vec3& gyroRight, const Vec3& accelRight) {
    if (calibrationState.phase == CAL_STATIC_RUNNING) {
        processStaticSample(gyroLeft, accelLeft, gyroRight, accelRight);
    } else if (calibrationState.phase == CAL_LOOK_DOWN_RUNNING) {
        processLookDownSample(gyroLeft, accelLeft, gyroRight, accelRight);
    }
}

// ==============================================================================
// STATIC PHASE
// ==============================================================================

void CalibrationCommand::processStaticSample(const Vec3& gyroLeft, const Vec3& accelLeft,
                                            const Vec3& gyroRight, const Vec3& accelRight) {
    RunningStats* statsLeft = &calibrationState.stats_left;
    RunningStats* statsRight = &calibrationState.stats_right;

    // Update gravity estimate (EMA)
    statsLeft->gravity_est = statsLeft->gravity_est * (1.0f - CAL_GRAVITY_EMA_ALPHA) +
                         accelLeft.normalized() * CAL_GRAVITY_EMA_ALPHA;
    statsRight->gravity_est = statsRight->gravity_est * (1.0f - CAL_GRAVITY_EMA_ALPHA) +
                         accelRight.normalized() * CAL_GRAVITY_EMA_ALPHA;

    // Update gyro variance for stillness detection (Welford's algorithm)
    // This is used ONLY in static phase to verify user is standing still
    updateRunningVariance(statsLeft, gyroLeft);
    updateRunningVariance(statsRight, gyroRight);
}

bool CalibrationCommand::checkStaticConvergence() {
    uint32_t elapsed = millis() - calibrationState.phase_start_ms;

    // Minimum duration check
    if (elapsed < CAL_STATIC_MIN_MS) {
        return false;
    }

    // Sufficient samples check
    if (calibrationState.stats_left.valid_count < CAL_STATIC_MIN_SAMPLES ||
        calibrationState.stats_right.valid_count < CAL_STATIC_MIN_SAMPLES) {
        return false;
    }

    // Stillness check - total gyro variance should be low
    float totalVarLeft = calibrationState.stats_left.variance[0] +
                         calibrationState.stats_left.variance[1] +
                         calibrationState.stats_left.variance[2];
    float totalVarRight = calibrationState.stats_right.variance[0] +
                          calibrationState.stats_right.variance[1] +
                          calibrationState.stats_right.variance[2];

    if (totalVarLeft > CAL_STATIC_VARIANCE_THRESHOLD ||
        totalVarRight > CAL_STATIC_VARIANCE_THRESHOLD) {
        return false;
    }

    // Gravity magnitude check (should be close to 1.0)
    float gravMagLeft = calibrationState.stats_left.gravity_est.magnitude();
    float gravMagRight = calibrationState.stats_right.gravity_est.magnitude();

    if (gravMagLeft < CAL_STATIC_GRAVITY_MIN || gravMagLeft > CAL_STATIC_GRAVITY_MAX ||
        gravMagRight < CAL_STATIC_GRAVITY_MIN || gravMagRight > CAL_STATIC_GRAVITY_MAX) {
        return false;
    }

    return true;
}

// ==============================================================================
// LOOK-DOWN PHASE
// ==============================================================================

void CalibrationCommand::processLookDownSample(const Vec3& gyroLeft, const Vec3& accelLeft,
                                               const Vec3& gyroRight, const Vec3& accelRight) {
    RunningStats* statsLeft = &calibrationState.stats_left;
    RunningStats* statsRight = &calibrationState.stats_right;

    // Update tilted gravity estimate (EMA - same method as static phase)
    statsLeft->tilted_gravity_est = statsLeft->tilted_gravity_est * (1.0f - CAL_GRAVITY_EMA_ALPHA) +
                                    accelLeft.normalized() * CAL_GRAVITY_EMA_ALPHA;
    statsRight->tilted_gravity_est = statsRight->tilted_gravity_est * (1.0f - CAL_GRAVITY_EMA_ALPHA) +
                                     accelRight.normalized() * CAL_GRAVITY_EMA_ALPHA;

    // Update gyro variance for stillness detection (Welford's algorithm)
    // Same as static phase - we need user to hold still
    updateRunningVariance(statsLeft, gyroLeft);
    updateRunningVariance(statsRight, gyroRight);
}

bool CalibrationCommand::checkLookDownConvergence() {
    uint32_t elapsed = millis() - calibrationState.phase_start_ms;

    // Minimum duration check
    if (elapsed < CAL_LOOK_DOWN_MIN_MS) {
        return false;
    }

    // Sufficient samples check
    if (calibrationState.stats_left.valid_count < CAL_LOOK_DOWN_MIN_SAMPLES ||
        calibrationState.stats_right.valid_count < CAL_LOOK_DOWN_MIN_SAMPLES) {
        CAL_DEBUG_LN(String("✗ Insufficient samples: L=") + String(calibrationState.stats_left.valid_count) +
                     String(" R=") + String(calibrationState.stats_right.valid_count));
        return false;
    }

    // Stillness check - same threshold as static phase
    float totalVarLeft = calibrationState.stats_left.variance[0] +
                         calibrationState.stats_left.variance[1] +
                         calibrationState.stats_left.variance[2];
    float totalVarRight = calibrationState.stats_right.variance[0] +
                          calibrationState.stats_right.variance[1] +
                          calibrationState.stats_right.variance[2];

    if (totalVarLeft > CAL_STATIC_VARIANCE_THRESHOLD ||
        totalVarRight > CAL_STATIC_VARIANCE_THRESHOLD) {
        CAL_DEBUG_LN(String("✗ Too much motion: L=") + String(totalVarLeft, 4) +
                     String(" R=") + String(totalVarRight, 4) +
                     String(" (max=") + String(CAL_STATIC_VARIANCE_THRESHOLD, 4) + String(")"));
        return false;
    }

    // Gravity magnitude check (should be close to 1.0)
    float gravMagLeft = calibrationState.stats_left.tilted_gravity_est.magnitude();
    float gravMagRight = calibrationState.stats_right.tilted_gravity_est.magnitude();

    if (gravMagLeft < CAL_STATIC_GRAVITY_MIN || gravMagLeft > CAL_STATIC_GRAVITY_MAX ||
        gravMagRight < CAL_STATIC_GRAVITY_MIN || gravMagRight > CAL_STATIC_GRAVITY_MAX) {
        CAL_DEBUG_LN(String("✗ Gravity magnitude out of range: L=") + String(gravMagLeft, 2) +
                     String(" R=") + String(gravMagRight, 2));
        return false;
    }

    // Tilt angle check - ensure head is tilted forward sufficiently
    Vec3 up_left = calibrationState.stats_left.gravity_est * -1.0f;  // From static phase
    Vec3 tilted_left = calibrationState.stats_left.tilted_gravity_est * -1.0f;
    up_left.normalize();
    tilted_left.normalize();

    float tiltAngle = acos(up_left.dot(tilted_left)) * RAD_TO_DEG;

    if (tiltAngle < CAL_LOOK_DOWN_MIN_TILT_DEG ||
        tiltAngle > CAL_LOOK_DOWN_MAX_TILT_DEG) {
        CAL_DEBUG_LN(String("✗ Tilt angle out of range: ") + String(tiltAngle, 1) +
                     String("° (need ") + String(CAL_LOOK_DOWN_MIN_TILT_DEG, 0) +
                     String("-") + String(CAL_LOOK_DOWN_MAX_TILT_DEG, 0) + String("°)"));
        return false;
    }

    LOG_INFO(String("Look-down convergence achieved! Tilt angle: ") + String(tiltAngle, 1) + String("°"));
    playAudioFeedback(CAL_AUDIO_LOOK_DOWN_COMPLETE);
    return true;
}

// ==============================================================================
// MATRIX CALCULATION
// ==============================================================================

void CalibrationCommand::calculateRotationMatrices() {
    LOG_INFO("Calculating rotation matrices using vector-based approach...");

    // Step 5: Now build rotation matrices with corrected forward directions
    LOG_INFO("=== LEFT IMU CALIBRATION ===");
    buildRotationMatrixFromVectors(
        &calibrationState.stats_left,
        calibData.rotation_left_to_head
    );

    LOG_INFO("=== RIGHT IMU CALIBRATION ===");
    buildRotationMatrixFromVectors(
        &calibrationState.stats_right,
        calibData.rotation_right_to_head
    );

    // Step 6: Final check - ensure both IMUs share the same head frame orientation
    Vec3 forward_vec_left(calibData.rotation_left_to_head[0][0],
                          calibData.rotation_left_to_head[0][1],
                          calibData.rotation_left_to_head[0][2]);
    Vec3 forward_vec_right(calibData.rotation_right_to_head[0][0],
                           calibData.rotation_right_to_head[0][1],
                           calibData.rotation_right_to_head[0][2]);
    Vec3 left_vec_left(calibData.rotation_left_to_head[1][0],
                       calibData.rotation_left_to_head[1][1],
                       calibData.rotation_left_to_head[1][2]);
    Vec3 left_vec_right(calibData.rotation_right_to_head[1][0],
                        calibData.rotation_right_to_head[1][1],
                        calibData.rotation_right_to_head[1][2]);
    Vec3 down_vec_left(calibData.rotation_left_to_head[2][0],
                       calibData.rotation_left_to_head[2][1],
                       calibData.rotation_left_to_head[2][2]);
    Vec3 down_vec_right(calibData.rotation_right_to_head[2][0],
                        calibData.rotation_right_to_head[2][1],
                        calibData.rotation_right_to_head[2][2]);

    const float sameAxisThreshold = 0.7f;   // cos(45°)
    const float oppositeAxisThreshold = -0.7f;
    float forwardDot = forward_vec_left.dot(forward_vec_right);
    float leftDot = left_vec_left.dot(left_vec_right);
    float downDot = down_vec_left.dot(down_vec_right);

    if (downDot > sameAxisThreshold &&
        forwardDot < oppositeAxisThreshold &&
        leftDot < oppositeAxisThreshold) {
        for (int col = 0; col < 3; ++col) {
            calibData.rotation_right_to_head[0][col] = -calibData.rotation_right_to_head[0][col];
            calibData.rotation_right_to_head[1][col] = -calibData.rotation_right_to_head[1][col];
        }
        LOG_WARNING("Applied 180 deg yaw correction to right IMU calibration");
    }

    LOG_INFO("Calibration complete - rotation matrices calculated");

    // Set metadata
    calibData.userId = userId;
    calibData.timestamp = millis();

    LOG_INFO("Rotation matrices calculated successfully");
}

void CalibrationCommand::buildRotationMatrixFromVectors(RunningStats* stats, float matrix[3][3]) {
    // Step 1: Get DOWN vector from gravity (static phase result)
    // Use Z-down convention (standard for accelerometers) so complementary filter works naturally
    Vec3 down_imu = stats->gravity_est;  // Gravity points down
    down_imu.normalize();

    // Step 2: Get FORWARD vector from gravity tilt direction
    // During look-down, head tilts forward and gravity vector tilts BACKWARD relative to head
    // The horizontal component of tilted gravity points backward (away from nose)
    Vec3 tilted_imu = stats->tilted_gravity_est;

    // Project tilted gravity onto horizontal plane (perpendicular to DOWN)
    // The tilt direction points where the back of the head goes, so we use it directly
    // to get forward direction (where the nose points)
    Vec3 forward_imu = tilted_imu - down_imu * tilted_imu.dot(down_imu);

    // Safety check: ensure sufficient magnitude
    if (forward_imu.magnitude() < 0.1f) {
        LOG_ERROR("Tilt direction has insufficient horizontal component!");
        LOG_INFO(String("Down vector: [") + String(down_imu.x, 3) + ", " +
                 String(down_imu.y, 3) + ", " + String(down_imu.z, 3) + "]");
        LOG_INFO(String("Tilted vector: [") + String(tilted_imu.x, 3) + ", " +
                 String(tilted_imu.y, 3) + ", " + String(tilted_imu.z, 3) + "]");
        // Fallback to a default forward direction (perpendicular to down)
        // This should rarely happen with proper tilt angle
        forward_imu = Vec3(1, 0, 0);  // Default to X-axis
    }

    forward_imu.normalize();

    // Step 3: Get LEFT vector from cross product
    // left = forward × down (right-hand rule: forward × down = left)
    Vec3 left_imu = forward_imu.cross(down_imu);
    left_imu.normalize();

    // Step 4: Refine FORWARD to ensure perfect orthogonality
    // forward = left × down (ensures forward is perpendicular to both left and down)
    forward_imu = left_imu.cross(down_imu);
    forward_imu.normalize();

    // Step 5: Build rotation matrix (rows = head axes in IMU frame)
    // Matrix transforms: head_vector = R * imu_vector
    // CRITICAL: Store as ROWS to match row-wise multiplication in applyCalibrationMatrix

    // Row 0: head X (forward) expressed in IMU coordinates
    matrix[0][0] = forward_imu.x;
    matrix[0][1] = forward_imu.y;
    matrix[0][2] = forward_imu.z;

    // Row 1: head Y (left) expressed in IMU coordinates
    matrix[1][0] = left_imu.x;
    matrix[1][1] = left_imu.y;
    matrix[1][2] = left_imu.z;

    // Row 2: head Z (down) expressed in IMU coordinates
    matrix[2][0] = down_imu.x;
    matrix[2][1] = down_imu.y;
    matrix[2][2] = down_imu.z;

    // Debug output
    LOG_INFO(String("Down vector (IMU): [") + String(down_imu.x, 3) + ", " +
             String(down_imu.y, 3) + ", " + String(down_imu.z, 3) + "]");
    LOG_INFO(String("Tilted vector (IMU): [") + String(tilted_imu.x, 3) + ", " +
             String(tilted_imu.y, 3) + ", " + String(tilted_imu.z, 3) + "]");
    LOG_INFO(String("Forward vector (IMU): [") + String(forward_imu.x, 3) + ", " +
             String(forward_imu.y, 3) + ", " + String(forward_imu.z, 3) + "]");
    LOG_INFO(String("Left vector (IMU): [") + String(left_imu.x, 3) + ", " +
             String(left_imu.y, 3) + ", " + String(left_imu.z, 3) + "]");
}

// ==============================================================================
// WELFORD'S ALGORITHM
// ==============================================================================

void CalibrationCommand::updateRunningVariance(RunningStats* stats, const Vec3& value) {
    stats->valid_count++;
    float n = (float)stats->valid_count;

    // Update mean and M2 for each axis (Welford's method)
    Vec3 delta = value - stats->mean_gyro;
    stats->mean_gyro = stats->mean_gyro + delta / n;
    Vec3 delta2 = value - stats->mean_gyro;
    stats->M2_gyro = stats->M2_gyro + delta.elementwise(delta2);

    // Calculate variance (sample variance with N-1)
    if (stats->valid_count > 1) {
        stats->variance[0] = stats->M2_gyro.x / (n - 1.0f);
        stats->variance[1] = stats->M2_gyro.y / (n - 1.0f);
        stats->variance[2] = stats->M2_gyro.z / (n - 1.0f);
    }
}

// ==============================================================================
// VALIDATION
// ==============================================================================

bool CalibrationCommand::validateCalibration() {
    // Check rotation matrix orthogonality
    if (!isMatrixOrthogonal(calibData.rotation_left_to_head)) {
        LOG_ERROR("left IMU rotation matrix not orthogonal");
        return false;
    }

    if (!isMatrixOrthogonal(calibData.rotation_right_to_head)) {
        LOG_ERROR("right IMU rotation matrix not orthogonal");
        return false;
    }

    return true;
}

uint8_t CalibrationCommand::calculateQualityScore() {
    int score = 100;

    // Penalize based on sample count (fewer samples = lower quality)
    int minSamples = min(calibrationState.stats_left.valid_count,
                        calibrationState.stats_right.valid_count);
    if (minSamples < 200) {
        score -= (200 - minSamples) / 10;  // -1 point per 10 samples below 200
    }

    // Penalize if convergence took long time
    uint32_t totalTime = millis() - calibrationState.phase_start_ms;
    if (totalTime > 15000) {
        score -= 10;
    }

    // Penalize if tilt angle is not optimal (too shallow or too steep)
    Vec3 up_left = calibrationState.stats_left.gravity_est * -1.0f;
    Vec3 tilted_left = calibrationState.stats_left.tilted_gravity_est * -1.0f;
    up_left.normalize();
    tilted_left.normalize();
    float tiltAngle = acos(up_left.dot(tilted_left)) * RAD_TO_DEG;

    if (tiltAngle < 30.0f) {
        score -= 20;  // Insufficient tilt
    } else if (tiltAngle < 40.0f || tiltAngle > 50.0f) {
        score -= 10;  // Suboptimal tilt angle
    }
    // Optimal: 40-50 degrees (no penalty)

    return (uint8_t)max(0, min(100, score));
}

bool CalibrationCommand::isMatrixOrthogonal(const float matrix[3][3]) const {
    // Check if matrix is orthogonal: M^T * M = I
    // For simplicity, check if column vectors are orthogonal and unit length

    Vec3 col0(matrix[0][0], matrix[1][0], matrix[2][0]);
    Vec3 col1(matrix[0][1], matrix[1][1], matrix[2][1]);
    Vec3 col2(matrix[0][2], matrix[1][2], matrix[2][2]);

    // Check unit length
    if (fabsf(col0.magnitude() - 1.0f) > CAL_MATRIX_ORTHOGONALITY_TOL) return false;
    if (fabsf(col1.magnitude() - 1.0f) > CAL_MATRIX_ORTHOGONALITY_TOL) return false;
    if (fabsf(col2.magnitude() - 1.0f) > CAL_MATRIX_ORTHOGONALITY_TOL) return false;

    // Check orthogonality
    if (fabsf(col0.dot(col1)) > CAL_MATRIX_ORTHOGONALITY_TOL) return false;
    if (fabsf(col1.dot(col2)) > CAL_MATRIX_ORTHOGONALITY_TOL) return false;
    if (fabsf(col2.dot(col0)) > CAL_MATRIX_ORTHOGONALITY_TOL) return false;

    return true;
}

// ==============================================================================
// PHASE MANAGEMENT
// ==============================================================================

void CalibrationCommand::transitionToPhase(CalibrationPhase newPhase) {
    calibrationState.phase = newPhase;
    calibrationState.phase_start_ms = millis();
    calibrationState.convergence_achieved = false;

    switch (newPhase) {
        case CAL_STATIC_RUNNING:
            calibrationState.stats_left.reset();
            calibrationState.stats_right.reset();
            playAudioFeedback(CAL_AUDIO_STATIC_START);
            LOG_INFO("Phase: Static - Stand still and look straight ahead");
            break;

        case CAL_STATIC_WAIT:
            playAudioFeedback(CAL_AUDIO_STATIC_COMPLETE);
            LOG_INFO("Phase: Pause (2 seconds) - Get ready to tilt your head forward");
            break;

        case CAL_LOOK_DOWN_RUNNING:
            // Reset stats for look-down analysis (keep gravity_est from static phase)
            calibrationState.stats_left.valid_count = 0;
            calibrationState.stats_left.mean_gyro = Vec3(0, 0, 0);
            calibrationState.stats_left.M2_gyro = Vec3(0, 0, 0);
            calibrationState.stats_left.variance[0] = 0.0f;
            calibrationState.stats_left.variance[1] = 0.0f;
            calibrationState.stats_left.variance[2] = 0.0f;
            // Initialize tilted_gravity_est to current gravity_est as starting point
            calibrationState.stats_left.tilted_gravity_est = calibrationState.stats_left.gravity_est;

            calibrationState.stats_right.valid_count = 0;
            calibrationState.stats_right.mean_gyro = Vec3(0, 0, 0);
            calibrationState.stats_right.M2_gyro = Vec3(0, 0, 0);
            calibrationState.stats_right.variance[0] = 0.0f;
            calibrationState.stats_right.variance[1] = 0.0f;
            calibrationState.stats_right.variance[2] = 0.0f;
            // Initialize tilted_gravity_est to current gravity_est as starting point
            calibrationState.stats_right.tilted_gravity_est = calibrationState.stats_right.gravity_est;

            LOG_DEBUG("[DEBUG] About to call playAudioFeedback(CAL_AUDIO_LOOK_DOWN_START)");
            playAudioFeedback(CAL_AUDIO_LOOK_DOWN_START);
            LOG_DEBUG("[DEBUG] Returned from playAudioFeedback()");
            LOG_INFO("Phase: Look down - Tilt your head forward and hold still");
            break;

        case CAL_PROCESSING:
            LOG_INFO("Phase: Processing calibration data");
            break;

        case CAL_COMPLETE:
            playAudioFeedback(CAL_AUDIO_SUCCESS);
            LOG_INFO("Phase: Complete!");
            break;

        case CAL_FAILED:
            playAudioFeedback(CAL_AUDIO_FAILED);
            LOG_ERROR("Phase: Failed");
            break;

        default:
            break;
    }
}

void CalibrationCommand::playAudioFeedback(CalibrationAudioEvent event) {
    LOGF_DEBUG("playAudioFeedback called with event: %d", (int)event);

    if (!audioGenerator) {
        LOG_DEBUG("[DEBUG] audioGenerator is NULL!");
        return;
    }

    const float amplitude = 0.5f;  // Medium volume for feedback tones
    LOGF_DEBUG("audioGenerator OK, amplitude: %.2f", amplitude);

    switch (event) {
        case CAL_AUDIO_STATIC_START:
            LOG_DEBUG("[DEBUG] Case STATIC_START - calling playTone()");
            audioGenerator->playTone(CAL_TONE_STATIC_START_HZ, amplitude, CAL_TONE_SHORT_MS);
            break;

        case CAL_AUDIO_STATIC_COMPLETE:
            LOG_DEBUG("[DEBUG] Case STATIC_COMPLETE - calling playTone()");
            audioGenerator->playTone(CAL_TONE_STATIC_COMPLETE_HZ, amplitude, CAL_TONE_SHORT_MS);
            break;

        case CAL_AUDIO_LOOK_DOWN_START:
            LOGF_DEBUG("Case LOOK_DOWN_START - calling playTone(freq=%d, amp=%.2f, dur=%d)",
                      CAL_TONE_LOOK_DOWN_START_HZ, amplitude, CAL_TONE_SHORT_MS);
            audioGenerator->playTone(CAL_TONE_LOOK_DOWN_START_HZ, amplitude, CAL_TONE_SHORT_MS);
            LOG_DEBUG("[DEBUG] playTone() returned");
            break;

        case CAL_AUDIO_LOOK_DOWN_COMPLETE:
            audioGenerator->playTone(CAL_TONE_LOOK_DOWN_COMPLETE_HZ, amplitude, CAL_TONE_SHORT_MS);
            break;

        case CAL_AUDIO_SUCCESS:
            audioGenerator->playTone(CAL_TONE_SUCCESS_C_HZ, amplitude, CAL_TONE_SUCCESS_NOTE_MS);
            audioGenerator->playTone(CAL_TONE_SUCCESS_E_HZ, amplitude, CAL_TONE_SUCCESS_NOTE_MS);
            audioGenerator->playTone(CAL_TONE_SUCCESS_G_HZ, amplitude, CAL_TONE_SUCCESS_FINAL_MS);
            break;

        case CAL_AUDIO_FAILED:
            audioGenerator->playTone(CAL_TONE_ERROR_HZ, amplitude, CAL_TONE_LONG_MS);
            break;
    }
}

// ==============================================================================
// DEBUG
// ==============================================================================

void CalibrationCommand::printDebugInfo() const {
    #ifdef CAL_DEBUG_ENABLED
    LOG_INFO("=== Calibration Debug Info ===");
    LOG_INFO(String("Phase: ") + String((int)calibrationState.phase));
    LOG_INFO(String("left IMU valid samples: ") + String(calibrationState.stats_left.valid_count));
    LOG_INFO(String("right IMU valid samples: ") + String(calibrationState.stats_right.valid_count));
    LOG_INFO(String("left IMU variance: [") + String(calibrationState.stats_left.variance[0], 3) + ", " +
            String(calibrationState.stats_left.variance[1], 3) + ", " +
            String(calibrationState.stats_left.variance[2], 3) + "]");
    LOG_INFO(String("right IMU variance: [") + String(calibrationState.stats_right.variance[0], 3) + ", " +
            String(calibrationState.stats_right.variance[1], 3) + ", " +
            String(calibrationState.stats_right.variance[2], 3) + "]");
    #endif
}
