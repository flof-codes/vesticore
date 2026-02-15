#ifndef DATA_TRACKER_H
#define DATA_TRACKER_H

#if defined(UNIT_TEST_BUILD) && !defined(ARDUINO)
#include "../../test/mocks/ArduinoMock.h"
#else
#include "../compat/ArduinoCompat.h"
#endif

#include "../config/config.h"
#include "../system/Logger.h"
#include "../types/OrientationTypes.h"
#include "../streaming/StreamMode.h"
#include <atomic>

// Forward declaration
class PSRAMBuffer;

/**
 * Simplified DataTracker class for orientation data buffer management
 *
 * Features:
 * - Receives already-downsampled data from DataGateway
 * - Direct PSRAM storage for all recordings (no ring buffer)
 * - record=true: Store everything, export binary at end
 *
 * Note: Live streaming is now handled by DataGateway directly.
 */
class DataTracker {
private:
    static constexpr size_t BUFFER_EXTRA_SECONDS = 2;

    uint32_t maxDurationSeconds;
    Logger& logger = Logger::getInstance();

    // PSRAM storage (single source of truth for sample count)
    PSRAMBuffer* psramBuffer;

    std::atomic<StreamMode> currentMode;
    size_t maxSamples;  // Capacity limit
    uint32_t trackingStartTime;
    std::atomic<bool> isCurrentlyTracking;
    std::atomic<bool> bufferAllocated;

public:
    /**
     * Constructor
     */
    DataTracker();

    /**
     * Destructor - automatically frees allocated buffer
     */
    ~DataTracker();

    // Core API
    /**
     * Initialize for new exercise - resets all state and sets duration
     * @param durationSeconds Maximum tracking duration in seconds
     * @param orientationOutputHz Orientation output rate in Hz for buffer sizing
     */
    void initializeExercise(uint32_t durationSeconds, uint16_t orientationOutputHz = 100);

    /**
     * Start tracking with specified streaming configuration
     * @param mode StreamMode configuration with live and record flags
     * @return true if started successfully
     */
    bool start(const StreamMode& mode);

    /**
     * Stop tracking
     */
    void stop();

    /**
     * Set streaming mode (can be changed during tracking)
     * @param newMode StreamMode configuration with record flag (live handled by DataGateway)
     */
    void setMode(const StreamMode& newMode);

    /**
     * Store raw sample for batch export
     * @param sample Raw orientation data to store
     */
    void storeSample(const OrientationSample& sample);

    // Export functions
    /**
     * Export batch data as binary packets via BATCH characteristic
     */
    void exportBatch();

    // Status
    /**
     * Check if currently tracking
     */
    bool isTracking() const { return isCurrentlyTracking.load(std::memory_order_acquire); }

    /**
     * Get current streaming mode
     */
    StreamMode getMode() const {
        return currentMode.load(std::memory_order_acquire);
    }

    // Data access
    /**
     * Get the total number of samples recorded since start
     */
    size_t getSampleCount() const;

    /**
     * Get the timestamp of the last recorded sample
     * @return Timestamp in milliseconds (relative to exercise start), or 0 if no samples
     */
    uint32_t getLastSampleTimestamp() const;


    /**
     * Calculate true statistical mean for specified axis
     */
    enum Axis { AXIS_PITCH = 0, AXIS_ROLL = 1, AXIS_YAW = 2 };
    float calculateMean(Axis axis) const;

private:
    /**
     * Export metadata as formatted string (for debugging only)
     */
    String formatMetadata() const;
};

#endif // DATA_TRACKER_H
