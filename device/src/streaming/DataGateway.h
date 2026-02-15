#ifndef DATA_GATEWAY_H
#define DATA_GATEWAY_H

#if defined(UNIT_TEST_BUILD) && !defined(ARDUINO)
#include "../../test/mocks/ArduinoMock.h"
#else
#include "../compat/ArduinoCompat.h"
#endif

#include "../processing/DataTracker.h"
#include "SimpleStreamingBuffer.h"
#include "../config/ExerciseConfig.h"
#include "../config/TimingConfig.h"
#include "../types/OrientationTypes.h"
#include "StreamingPackets.h"
#include "MetadataService.h"
#include "StreamMode.h"
#include "../config/config.h"
#include <functional>

/**
 * DataGateway - Centralized coordinator for data storage and metadata
 * 
 * This class owns the DataTracker and MetadataService. It manages streaming
 * buffers for home position and deadzone data, and provides a unified
 * interface for the rest of the system to interact with data collection
 * and metadata. Downsampling is handled externally in the feedback loop
 * for explicit data flow visibility.
 */
class DataGateway {
private:
    // DataGateway owns data storage and metadata services
    DataTracker* orientationTracker;
    MetadataService* metadataService;
    
    SimpleStreamingBuffer<HomePositionPacket>* homeTracker;
    SimpleStreamingBuffer<DeadZonePacket>* deadZoneTracker;
    
    bool exerciseActive;
    uint32_t exerciseStartTime;

    // Last downsampled sample for commands that need it
    DownsampledData lastDownsampledSample;
    
    // Flag to indicate new downsampled sample available (volatile for multi-core access)
    volatile bool newDownsampledSampleAvailable;

    // BLE live streaming state (moved from DataTracker)
    PitchRollYaw bleLiveAccumulator_;
    uint16_t bleLiveAccumCount_;
    uint32_t bleLiveAccumTimestamp_;
    uint16_t bleDownsampleRatio_;

    // Current orientation streaming mode
    StreamMode currentOrientationMode_;

public:
    /**
     * Constructor
     */
    DataGateway();
    
    /**
     * Destructor - cleans up all allocated resources
     */
    ~DataGateway();
    
    // Lifecycle management
    /**
     * Start exercise and initialize streaming buffers
     * @param config Streaming configuration for the exercise
     * @param durationSec Total exercise duration in seconds
     * @param timing Timing configuration with all rate settings
     */
    void startExercise(const ExerciseSegment::StreamingConfig& config, uint32_t durationSec,
                      const TimingConfig& timing);
    
    /**
     * Update streaming modes for current exercise mode and track transitions
     * @param config Streaming configuration for the current mode
     * @param reason Optional reason for mode change (default: "manual")
     */
    void updateMode(const ExerciseSegment::StreamingConfig& config, const String& reason = "");
    
    /**
     * Stop exercise, export batch data, and clean up buffers
     */
    void stopExercise();
    
    // Data input methods

    /**
     * Add home position sample (if stream is active)
     * Creates packet internally with timestamp from exercise start time
     * @param base Base home position offsets (degrees)
     * @param move Movement interpolator offsets (degrees)
     */
    void addHomePositionSample(const PitchRollYaw& base, const PitchRollYaw& move);

    /**
     * Add deadzone sample (if stream is active)
     * @param thresholds Deadzone thresholds for all axes (pitch, roll, yaw in degrees)
     */
    void addDeadZoneSample(const PitchRollYaw& thresholds);
    
    // DataTracker access (for main loop downsampling)
    /**
     * Get pointer to DataTracker for direct access
     * @return DataTracker pointer (never null)
     */
    DataTracker* getDataTracker() { return orientationTracker; }
    
    // Orientation recording and streaming (split methods for clarity)
    /**
     * Record raw orientation data for batch export
     * Called from feedback loop at output rate (when downsampled data available)
     * @param downsampledData Raw downsampled data (for batch recording - unmodified)
     */
    void recordOrientation(const DownsampledData& downsampledData);

    /**
     * Stream delayed orientation data for live BLE feedback
     * Called from feedback loop at output rate (when downsampled data available)
     * @param delayedOrientation Delayed orientation with home offset/movement applied
     */
    void streamOrientation(const OrientationData& delayedOrientation);
    
    /**
     * Get last downsampled sample (for commands that need it)
     * @return Last downsampled data from DataTracker
     */
    DownsampledData getLastDownsampledSample() const;
    
    // Metadata delegation methods
    /**
     * Set metadata value (delegates to MetadataService)
     * @param key Metadata key
     * @param value Metadata value
     */
    void setMetadata(const String& key, const String& value);
    void setMetadata(const String& key, int value);
    void setMetadata(const String& key, float value);
    void setMetadata(const String& key, unsigned long value);
    
    
    /**
     * Clear all metadata (delegates to MetadataService)
     */
    void clearMetadata();
    
    /**
     * Export metadata (delegates to MetadataService)
     * @param outputCallback Callback for each metadata line
     */
    void exportMetadata(std::function<void(const String&)> outputCallback);
    
    // Status queries
    /**
     * Check if home position stream is active
     */
    bool isHomeStreamActive() const { return homeTracker != nullptr; }
    
    /**
     * Check if deadzone stream is active
     */
    bool isDeadZoneStreamActive() const { return deadZoneTracker != nullptr; }
    
    /**
     * Get exercise start time for timestamp calculation
     */
    uint32_t getExerciseStartTime() const { return exerciseStartTime; }
    
    /**
     * Check if exercise is currently active
     */
    bool isExerciseActive() const { return exerciseActive; }
    
private:
    // Mode tracking
    int currentModeIndex_ = -1;  // -1 = not started, increments with each updateMode call
    
    /**
     * Add phase transition (delegates to MetadataService)
     * Private method that gets sample index from DataTracker
     * @param timestamp Timestamp in milliseconds
     * @param oldPhase Previous phase identifier
     * @param newPhase New phase identifier  
     * @param sampleIndex Sample index where transition occurred
     * @param reason Reason for transition
     */
    void addPhaseTransition(uint32_t timestamp, const String& oldPhase, 
                           const String& newPhase, uint32_t sampleIndex, const String& reason);
    
    // Global exercise streaming configuration (from startExercise)
    ExerciseSegment::StreamingConfig globalExerciseConfig;
    
    // Active stream mode tracking for current mode
    StreamMode activeOrientationMode;
    StreamMode activeHomeMode;
    StreamMode activeDeadZoneMode;
    
    /**
     * Check if any live streams are configured for the exercise
     */
    bool hasLiveStreams() const;
    
    /**
     * Check if any batch streams are configured for the exercise
     */
    bool hasBatchStreams() const;

    /**
     * Send live orientation data with averaging (moved from DataTracker)
     * Accumulates samples and sends averaged packet when skip factor reached
     * @param sample Delayed orientation sample to accumulate/send
     */
    void sendLiveOrientationData(const OrientationSample& sample);
};

#endif // DATA_GATEWAY_H