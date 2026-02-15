#ifndef RATE_MANAGER_H
#define RATE_MANAGER_H

#include <cstdint>
#include <vector>
#include "IRateConfigurable.h"
#include "../config/ExerciseConfig.h"

// Forward declarations
class FeedbackLoopController;
class OrientationEstimator;
class DownsamplingService;

/**
 * RateManager - Centralized sensor pipeline rate reconfiguration
 *
 * Coordinates atomic reconfiguration of all rate-dependent components in the sensor pipeline.
 * Ensures thread-safe updates by pausing the feedback loop during reconfiguration.
 *
 * Responsibilities:
 * - Pause/resume feedback loop for safe reconfiguration
 * - Reconfigure OrientationEstimator (IMU rate)
 * - Reconfigure DownsamplingService (both rates)
 * - Reconfigure all output-rate dependent components (HomePositionManager, DeadZone, etc.)
 * - Calculate and report actual achieved rates
 * - Update exercise config with actual rates
 * - Log warnings when rate rounding occurs
 *
 * Usage:
 *   auto rates = rateManager->reconfigure(config);
 *   // config.timing now contains actual achieved rates
 */
class RateManager {
public:
    /**
     * Actual rates achieved after reconfiguration
     */
    struct ActualRates {
        // Requested rates (from config)
        uint32_t requestedImuRate;
        uint32_t requestedOutputRate;
        uint32_t requestedBleRate;

        // Actual integer rates (for backward compat)
        uint32_t actualImuRate;
        uint32_t actualOutputRate;

        // Actual float rates (precise, for analysis/display)
        float actualImuRateFloat;
        float actualOutputRateFloat;
        float actualBleRateFloat;

        // Downsample ratios
        uint16_t downsampleRatio;      // IMU → Output
        uint16_t bleDownsampleRatio;   // Output → BLE

        // Rounding flags
        bool imuRateRounded;
        bool outputRateRounded;
        bool bleRateRounded;
    };

    /**
     * Constructor
     *
     * @param feedbackController Feedback loop controller (for pause/resume)
     * @param orientationEstimator Orientation estimator (for IMU rate)
     * @param downsamplingService Downsampling service (for ratio calculation)
     */
    RateManager(
        FeedbackLoopController* feedbackController,
        OrientationEstimator* orientationEstimator,
        DownsamplingService* downsamplingService
    );

    /**
     * Register a rate-configurable component
     * Components will be reconfigured in registration order
     *
     * @param component Component implementing IRateConfigurable
     */
    void registerComponent(IRateConfigurable* component);

    /**
     * Atomically reconfigure all sensor pipeline components
     *
     * Process:
     * 1. Check feedback loop state and pause if enabled
     * 2. Reconfigure OrientationEstimator (IMU rate, also updates sync clock internally)
     * 3. Query actual achieved IMU rate
     * 4. Reconfigure DownsamplingService (both rates)
     * 5. Query actual output rate from DownsamplingService (integer downsampling)
     * 6. Update hardware timer to match actual IMU rate
     * 7. Reconfigure all registered components (output rate)
     * 8. Resume feedback loop (only if it was enabled before)
     * 9. Update config with actual rates
     * 10. Log warnings if rounding occurred
     *
     * @param config Exercise config (will be updated with actual rates)
     * @return Actual achieved rates and rounding information
     */
    ActualRates reconfigure(ExerciseConfig& config);

    /**
     * Restore sensor pipeline to system default rates
     * Used after calibration to return to normal operation
     * Does NOT enable feedback loop (caller controls that)
     */
    void restoreSystemDefaults();

    /**
     * Get the current timing configuration
     * Returns the configuration from the last reconfigure() call
     *
     * @return Current timing configuration
     */
    const TimingConfig& getCurrentTimingConfig() const { return currentConfig_; }

    /**
     * Get home position change threshold in degrees
     * Used by main loop for change detection before streaming
     *
     * @return Threshold in degrees (default 0.1)
     */
    float getHomeChangeThresholdDeg() const { return currentConfig_.home_change_threshold_deg; }

    /**
     * Get deadzone change threshold in degrees
     * Used by main loop for change detection before streaming
     *
     * @return Threshold in degrees (default 0.1)
     */
    float getDeadzoneChangeThresholdDeg() const { return currentConfig_.deadzone_change_threshold_deg; }

    /**
     * Get maximum home position output rate in Hz
     * Used by main loop for timer-based rate limiting
     *
     * @return Max output rate in Hz (default 10)
     */
    uint16_t getHomeMaxOutputHz() const { return currentConfig_.home_max_output_hz; }

    /**
     * Get maximum deadzone output rate in Hz
     * Used by main loop for timer-based rate limiting
     *
     * @return Max output rate in Hz (default 10)
     */
    uint16_t getDeadzoneMaxOutputHz() const { return currentConfig_.deadzone_max_output_hz; }

    /**
     * Get the last actual rates from most recent reconfigure() call
     * @return ActualRates struct with all rate information
     */
    const ActualRates& getLastActualRates() const { return lastActualRates_; }

    /**
     * Get actual IMU rate as float (precise)
     * @return Actual IMU rate in Hz
     */
    float getActualImuRateFloat() const { return lastActualRates_.actualImuRateFloat; }

    /**
     * Get actual output rate as float (precise)
     * @return Actual orientation output rate in Hz
     */
    float getActualOutputRateFloat() const { return lastActualRates_.actualOutputRateFloat; }

    /**
     * Get actual BLE rate as float (precise)
     * @return Actual BLE live streaming rate in Hz
     */
    float getActualBleRateFloat() const { return lastActualRates_.actualBleRateFloat; }

    /**
     * Get IMU→Output downsample ratio
     * @return Downsample ratio (integer)
     */
    uint16_t getDownsampleRatio() const { return lastActualRates_.downsampleRatio; }

    /**
     * Get Output→BLE downsample ratio
     * @return BLE downsample ratio (integer)
     */
    uint16_t getBleDownsampleRatio() const { return lastActualRates_.bleDownsampleRatio; }

private:
    FeedbackLoopController* feedbackController_;
    OrientationEstimator* orientationEstimator_;
    DownsamplingService* downsamplingService_;
    std::vector<IRateConfigurable*> components_;
    TimingConfig currentConfig_;  // Current timing configuration
    ActualRates lastActualRates_ = {};  // Last rates from reconfigure()

    /**
     * Log warnings when rate rounding occurs
     *
     * @param rates Actual rates structure
     */
    void logRateWarnings(const ActualRates& rates);
};

#endif // RATE_MANAGER_H
