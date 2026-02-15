#ifndef CALIBRATION_COMMAND_H
#define CALIBRATION_COMMAND_H

#include "BaseCommand.h"
#include "../../processing/OrientationEstimator.h"
#include "../../hardware/MultiIMU.h"
#include "../../system/FeedbackLoopController.h"
#include "../../hardware/AudioGenerator.h"
#include "../../config/CalibrationConfig.h"
#include "CalibrationTypes.h"

/**
 * Motion-Based Calibration Command
 *
 * Implements simplified static calibration that automatically determines
 * IMU orientation and head frame alignment through two static poses:
 * 1. Static phase: Stand still, look straight ahead → measure gravity (up axis)
 * 2. Look-down phase: Tilt head forward, hold still → measure forward direction
 * 3. Calculate rotation matrices: Roll axis from cross product (forward × up)
 *
 * Features:
 * - Direct IMU reading at 480 Hz (IMU frequency set during calibration)
 * - Adaptive duration based on convergence criteria
 * - Audio feedback for phase transitions
 * - Welford's algorithm for online variance (static phase only)
 * - Quality score calculation
 */
class CalibrationCommand : public BaseCommand {
private:
    // Component dependencies
    OrientationEstimator* orientationEstimator;
    MultiIMU* multiIMU;
    FeedbackLoopController* feedbackController;
    AudioGenerator* audioGenerator;
    class SettingsStorage* settingsStorage;
    class RateManager* rateManager;

    // User identification
    uint32_t userId;

    // Calibration state
    CalibrationState calibrationState;
    UserCalibrationData calibData;

    // Progress tracking
    unsigned long lastProgressUpdate;
    unsigned long lastConvergenceCheck;

public:
    /**
     * Constructor
     * @param estimator OrientationEstimator to load calibration into
     * @param imu MultiIMU for direct sensor reading
     * @param feedbackCtrl FeedbackLoopController for pausing/resuming feedback loop
     * @param audio AudioGenerator for feedback tones
     * @param storage SettingsStorage for persistent calibration storage
     * @param rateMgr RateManager for restoring rates
     * @param userId User identifier for calibration data
     */
    CalibrationCommand(OrientationEstimator* estimator,
                      MultiIMU* imu,
                      FeedbackLoopController* feedbackCtrl,
                      AudioGenerator* audio,
                      class SettingsStorage* storage,
                      class RateManager* rateMgr,
                      uint32_t userId);

    /**
     * Process a single sensor sample at calibration rate (480 Hz)
     * Called from update() when new downsampled data is available
     * @param gyroLeft left IMU gyroscope reading (rad/s)
     * @param accelLeft left IMU accelerometer reading (m/s²)
     * @param gyroRight right IMU gyroscope reading (rad/s)
     * @param accelRight right IMU accelerometer reading (m/s²)
     */
    void processSample(const Vec3& gyroLeft, const Vec3& accelLeft,
                      const Vec3& gyroRight, const Vec3& accelRight);

    /**
     * Get current calibration data
     * @return Reference to calibration data structure
     */
    const UserCalibrationData& getCalibrationData() const { return calibData; }

    /**
     * Get current calibration phase
     * @return Current phase
     */
    CalibrationPhase getCurrentPhase() const { return calibrationState.phase; }

    // BaseCommand overrides
    void update() override;
    void stop() override;
    float getProgress() const override;
    String getResults() override;

protected:
    bool doExecute() override;

private:
    // Phase management
    void transitionToPhase(CalibrationPhase newPhase);
    void playAudioFeedback(CalibrationAudioEvent event);

    // Static phase processing
    void processStaticSample(const Vec3& gyroLeft, const Vec3& accelLeft,
                            const Vec3& gyroRight, const Vec3& accelRight);
    bool checkStaticConvergence();

    // Look-down phase processing
    void processLookDownSample(const Vec3& gyroLeft, const Vec3& accelLeft,
                              const Vec3& gyroRight, const Vec3& accelRight);
    bool checkLookDownConvergence();

    // Matrix calculation
    void calculateRotationMatrices();
    void buildRotationMatrixFromVectors(RunningStats* stats, float matrix[3][3]);

    // Welford's online variance algorithm (static phase only)
    void updateRunningVariance(RunningStats* stats, const Vec3& value);

    // Validation
    bool validateCalibration();
    uint8_t calculateQualityScore();
    bool isMatrixOrthogonal(const float matrix[3][3]) const;

    // System state management
    void restoreSystemState();

    // Debug output
    void printDebugInfo() const;
};

#endif // CALIBRATION_COMMAND_H
