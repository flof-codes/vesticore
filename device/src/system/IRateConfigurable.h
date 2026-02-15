#ifndef IRATE_CONFIGURABLE_H
#define IRATE_CONFIGURABLE_H

#include <cstdint>

/**
 * Interface for components that support runtime rate reconfiguration.
 *
 * Components implement this to adjust their operating frequency when
 * the sensor pipeline changes IMU sampling or output rates.
 *
 * Components may use only the rate(s) relevant to their operation:
 * - IMU rate (imuRateHz): Used by OrientationEstimator, LatencyBuffer
 * - Output rate (outputRateHz): Used by HomePositionManager, DeadZone, JumpLandingDetector
 * - Both rates: Used by DownsamplingService
 *
 * The RateManager coordinates reconfiguration by:
 * 1. Pausing the feedback loop
 * 2. Calling reconfigureRates() on all components
 * 3. Resuming the feedback loop
 *
 * This ensures thread-safe, atomic updates across the sensor pipeline.
 */
class IRateConfigurable {
public:
    /**
     * Reconfigure component for new sensor pipeline rates.
     *
     * @param imuRateHz IMU sampling rate in Hz (e.g., 3840)
     * @param outputRateHz Downsampled output rate in Hz (e.g., 100)
     *
     * Components should:
     * - Use the rate(s) they need (ignore others)
     * - Update internal state (EMA alphas, buffer sizes, etc.)
     * - Not assume the feedback loop is running (manager handles pause/resume)
     */
    virtual void reconfigureRates(uint32_t imuRateHz, uint32_t outputRateHz) = 0;

    virtual ~IRateConfigurable() = default;
};

#endif // IRATE_CONFIGURABLE_H
