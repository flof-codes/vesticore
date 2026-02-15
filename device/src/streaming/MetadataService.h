#ifndef METADATA_SERVICE_H
#define METADATA_SERVICE_H

#if defined(UNIT_TEST_BUILD) && !defined(ARDUINO)
#include "../../test/mocks/ArduinoMock.h"
#else
#include "../compat/ArduinoCompat.h"
#endif

#include <map>
#include <list>
#include <functional>

#include "config.h"

/**
 * MetadataService handles all exercise metadata operations.
 *
 * This service extracts metadata functionality from DataTracker to provide:
 * - Storage and retrieval of key-value metadata
 * - Phase transition recording with proper formatting
 * - Export functionality matching existing protocol format
 * - Clear operation for resetting state between exercises
 *
 * Note: This service is only called from the main loop, never from the
 * feedback loop, so no mutex is needed.
 */
class MetadataService {
private:
    std::map<String, String> metadata;

    // List of phase transitions preserving insertion order (chronological)
    std::list<String> phaseTransitions;

    int phaseTransitionCounter;

public:
    /**
     * Constructor - initializes empty metadata state
     */
    MetadataService();
    
    /**
     * Destructor
     */
    ~MetadataService() = default;

    /**
     * Set metadata value for a string key
     * @param key Metadata key
     * @param value String value
     */
    void setMetadata(const String& key, const String& value);
    
    /**
     * Set metadata value for an integer key
     * @param key Metadata key
     * @param value Integer value (converted to string)
     */
    void setMetadata(const String& key, int value);
    
    /**
     * Set metadata value for a float key
     * @param key Metadata key
     * @param value Float value (converted to string)
     */
    void setMetadata(const String& key, float value);
    
    /**
     * Set metadata value for an unsigned long key
     * @param key Metadata key
     * @param value Unsigned long value (converted to string)
     */
    void setMetadata(const String& key, unsigned long value);
    
    /**
     * Record exercise phase transition for data analysis
     * Creates metadata entries in format:
     * "transition_X_to_Y": "sample:N,time:T,type:reason"
     * 
     * @param timestamp Timestamp in milliseconds since recording start
     * @param oldPhase Previous phase identifier
     * @param newPhase New phase identifier
     * @param sampleIndex The sample index where the transition occurred
     * @param reason Reason for the transition (e.g., "duration", "event", "manual")
     */
    void addPhaseTransition(uint32_t timestamp, const String& oldPhase, 
                           const String& newPhase, uint32_t sampleIndex, const String& reason);
    
    /**
     * Export all metadata in protocol format via callback
     * Exports metadata in format:
     * "# key: value"
     * 
     * @param outputCallback Function to handle each metadata line
     */
    void exportMetadata(std::function<void(const String&)> outputCallback);
    
    /**
     * Clear all metadata and reset state
     * Resets phase transition counter to 0.
     */
    void clear();
    
    /**
     * Get current number of stored metadata entries
     * @return Number of metadata key-value pairs
     */
    size_t getMetadataCount();
};

#endif // METADATA_SERVICE_H