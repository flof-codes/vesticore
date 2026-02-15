#ifndef STREAM_MODE_H
#define STREAM_MODE_H

/**
 * StreamMode represents the streaming configuration for a data type
 * Using explicit boolean flags for clarity instead of enum modes
 */
struct StreamMode {
    bool live = false;    // Stream data in real-time
    bool record = false;  // Record data for batch export
    
    /**
     * Default constructor
     */
    StreamMode() = default;
    
    /**
     * Constructor with explicit values
     */
    StreamMode(bool liveFlag, bool recordFlag) 
        : live(liveFlag), record(recordFlag) {}
    
    /**
     * Convenience factory methods for common configurations
     */
    static StreamMode liveOnly() { 
        return StreamMode(true, false); 
    }
    
    static StreamMode recordOnly() { 
        return StreamMode(false, true); 
    }
    
    static StreamMode both() { 
        return StreamMode(true, true); 
    }
    
    static StreamMode off() { 
        return StreamMode(false, false); 
    }
    
    /**
     * Helper methods
     */
    bool isActive() const { 
        return live || record; 
    }
    
    bool isOff() const { 
        return !live && !record; 
    }
    
    /**
     * Check if only streaming live without recording
     */
    bool isLiveOnly() const {
        return live && !record;
    }
    
    /**
     * Check if only recording without live streaming
     */
    bool isRecordOnly() const {
        return !live && record;
    }
    
    /**
     * Check if both streaming and recording
     */
    bool isBoth() const {
        return live && record;
    }
    
    /**
     * Equality operator
     */
    bool operator==(const StreamMode& other) const {
        return live == other.live && record == other.record;
    }
    
    /**
     * Inequality operator
     */
    bool operator!=(const StreamMode& other) const {
        return !(*this == other);
    }
};

#endif // STREAM_MODE_H