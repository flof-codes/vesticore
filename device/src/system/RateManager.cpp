#include "RateManager.h"
#include "FeedbackLoopController.h"
#include "../processing/OrientationEstimator.h"
#include "../processing/DownsamplingService.h"
#include "Logger.h"
#include "../config/config.h"
#include <algorithm>

RateManager::RateManager(
    FeedbackLoopController* feedbackController,
    OrientationEstimator* orientationEstimator,
    DownsamplingService* downsamplingService
) : feedbackController_(feedbackController),
    orientationEstimator_(orientationEstimator),
    downsamplingService_(downsamplingService) {
}

void RateManager::registerComponent(IRateConfigurable* component) {
    if (component) {
        components_.push_back(component);
    }
}

RateManager::ActualRates RateManager::reconfigure(ExerciseConfig& config) {
    Logger& logger = Logger::getInstance();

    ActualRates rates = {};  // Zero-initialize all fields
    rates.requestedImuRate = config.timing.imu_sampling_hz;
    rates.requestedOutputRate = config.timing.orientation_output_hz;
    rates.requestedBleRate = config.timing.ble_live_frequency_hz;

    logger.println("RateManager: Starting sensor pipeline reconfiguration");

    // Step 1: Check feedback loop state and pause if enabled
    bool feedbackWasEnabled = false;
    if (feedbackController_) {
        feedbackWasEnabled = feedbackController_->isEnabled();
        if (feedbackWasEnabled) {
            feedbackController_->disable();
            logger.println("Feedback loop paused");
        }
    }

    // Step 2: Reconfigure OrientationEstimator (IMU rate)
    // This updates hardware ODR, rebuilds filters, resets bias estimators
    if (orientationEstimator_) {
        orientationEstimator_->reconfigureRates(rates.requestedImuRate, 0);
        rates.actualImuRate = orientationEstimator_->getActualFrequency();

        if (rates.actualImuRate == 0) {
            logger.println("ERROR: Failed to reconfigure IMU rate");
            rates.actualImuRate = rates.requestedImuRate;  // Fallback
        }
    } else {
        logger.println("WARNING: OrientationEstimator not available");
        rates.actualImuRate = rates.requestedImuRate;
    }

    // Step 3: Reconfigure DownsamplingService with requested output rate
    // Integer downsampling quantization happens here
    if (downsamplingService_) {
        downsamplingService_->reconfigureRates(rates.actualImuRate, rates.requestedOutputRate);

        // Step 4: Query actual output rate from DownsamplingService (accounts for integer quantization)
        rates.actualOutputRate = downsamplingService_->getActualOutputRate();
        rates.downsampleRatio = downsamplingService_->getDownsampleRatio();
        logger.printf("Downsampling: %u Hz → %u Hz (ratio: %u)\n",
                     rates.actualImuRate, rates.actualOutputRate, rates.downsampleRatio);
    } else {
        logger.println("WARNING: DownsamplingService not available");
        rates.actualOutputRate = rates.requestedOutputRate;
        rates.downsampleRatio = 1;
    }

    // Step 4b: Calculate precise float rates
    rates.actualImuRateFloat = static_cast<float>(rates.actualImuRate);
    rates.actualOutputRateFloat = (rates.downsampleRatio > 0)
        ? static_cast<float>(rates.actualImuRate) / rates.downsampleRatio
        : static_cast<float>(rates.actualOutputRate);

    // Step 4c: Calculate BLE downsample ratio and actual BLE rate
    // BLE rate is relative to IMU rate (streamOrientation called at IMU rate)
    if (rates.requestedBleRate > 0 && rates.requestedBleRate <= rates.actualImuRate) {
        // Round to nearest integer ratio
        rates.bleDownsampleRatio = (rates.actualImuRate + (rates.requestedBleRate / 2)) / rates.requestedBleRate;
        rates.actualBleRateFloat = rates.actualImuRateFloat / rates.bleDownsampleRatio;
    } else {
        rates.bleDownsampleRatio = 1;
        rates.actualBleRateFloat = rates.actualImuRateFloat;
    }
    rates.bleRateRounded = (rates.bleDownsampleRatio > 1 &&
        rates.actualBleRateFloat != static_cast<float>(rates.requestedBleRate));

    // Step 5: Update hardware timer to match actual IMU rate
    if (feedbackController_) {
        feedbackController_->setLoopRate(rates.actualImuRate);
        logger.printf("Updated hardware timer to %u Hz\n", rates.actualImuRate);
    }

    // Step 6: Reconfigure all registered components with actual output rate
    logger.printf("Reconfiguring %zu rate-dependent components\n", components_.size());
    for (IRateConfigurable* component : components_) {
        if (component) {
            component->reconfigureRates(rates.actualImuRate, rates.actualOutputRate);
        }
    }

    // Step 7: Resume feedback loop (only if it was enabled before)
    if (feedbackController_ && feedbackWasEnabled) {
        feedbackController_->enable();
        logger.println("Feedback loop resumed");
    }

    // Step 8: Determine if rounding occurred
    rates.imuRateRounded = (rates.actualImuRate != rates.requestedImuRate);
    rates.outputRateRounded = (rates.actualOutputRate != rates.requestedOutputRate);

    // Step 9: Update config with actual rates
    config.timing.imu_sampling_hz = rates.actualImuRate;
    config.timing.orientation_output_hz = rates.actualOutputRate;

    // Store current configuration for GetParameterCommand queries
    currentConfig_ = config.timing;

    // Step 10: Log warnings if rounding occurred
    logRateWarnings(rates);

    // Store for later access by accessors
    lastActualRates_ = rates;

    logger.println("RateManager: Reconfiguration complete");

    return rates;
}

void RateManager::restoreSystemDefaults() {
    Logger& logger = Logger::getInstance();
    logger.println("RateManager: Restoring system defaults");

    // Create config with system default rates
    ExerciseConfig defaults;
    defaults.timing.imu_sampling_hz = SYSTEM_IMU_SAMPLE_RATE_HZ;
    defaults.timing.orientation_output_hz = SYSTEM_DATA_TRACKING_RATE_HZ;

    // Add dummy segment (required for valid config)
    ExerciseSegment segment;
    segment.max_duration_ms = 1000;
    defaults.segments.push_back(segment);

    // Reconfigure (feedback loop state is preserved by reconfigure())
    reconfigure(defaults);
}

void RateManager::logRateWarnings(const ActualRates& rates) {
    Logger& logger = Logger::getInstance();

    if (rates.imuRateRounded) {
        logger.printf("WARNING: Requested IMU rate %u Hz rounded to %u Hz (hardware limitation)\n",
                     rates.requestedImuRate, rates.actualImuRate);
    }

    if (rates.outputRateRounded) {
        logger.printf("WARNING: Requested output rate %u Hz rounded to %u Hz due to integer downsampling\n",
                     rates.requestedOutputRate, rates.actualOutputRate);
        logger.printf("         Consider using output rates that evenly divide IMU rate for exact timing\n");
    }

    if (rates.bleRateRounded) {
        logger.printf("WARNING: Requested BLE rate %u Hz rounded to %.2f Hz (ratio: %u)\n",
                     rates.requestedBleRate, rates.actualBleRateFloat, rates.bleDownsampleRatio);
    }

    if (!rates.imuRateRounded && !rates.outputRateRounded && !rates.bleRateRounded) {
        logger.printf("✓ No rate rounding: IMU=%u Hz, Output=%u Hz, BLE=%u Hz\n",
                     rates.actualImuRate, rates.actualOutputRate, static_cast<uint32_t>(rates.actualBleRateFloat));
    }
}
