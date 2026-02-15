#ifndef PSRAM_BUFFER_H
#define PSRAM_BUFFER_H

#include "../compat/ArduinoCompat.h"
#include <atomic>
#include <functional>
#include "../processing/DataTracker.h"  // For OrientationSample
#include "../system/Logger.h"

/**
 * PSRAMBuffer - High-performance PSRAM storage for large data recordings
 * 
 * Features:
 * - Uses DataTracker's ring buffer directly (no duplicate buffer)
 * - Background batch transfers to PSRAM for long-term storage
 * - Thread-safe operations with atomic coordination
 * - Efficient data export from PSRAM
 * 
 * Usage:
 * - Initialize with reference to DataTracker's ring buffer
 * - DataTracker writes directly to shared ring buffer
 * - Call performBatchTransfer() periodically from main loop
 * - Export data via formatDataChunk() when needed
 */
class PSRAMBuffer {
private:
    
    // PSRAM storage
    OrientationSample* psramBuffer;
    size_t psramTotalSize;
    size_t psramWriteIndex;
    
    // State
    bool psramBufferAllocated;
    
public:
    /**
     * Constructor
     * @param sharedBuffer Pointer to DataTracker's ring buffer (not owned)
     * @param ringSize Size of the shared ring buffer in samples
     * @param totalSamples Total capacity in samples (for PSRAM)
     */
    PSRAMBuffer(size_t totalSamples);
    
    /**
     * Destructor - automatically frees all allocated memory
     */
    ~PSRAMBuffer();
    
    /**
     * Initialize buffers (call after construction)
     * @return true if initialization successful
     */
    bool initialize();
    
    /**
     * Reset all buffers and indices for new recording
     */
    void reset();
    
    /**
     * Simple storage interface - just stores samples to PSRAM
     * @param samples Pointer to samples to store
     * @param count Number of samples to store
     * @return true if successfully stored, false if no space
     */
    bool store(const OrientationSample* samples, size_t count);
    
    
    
    // Status and information methods
    /**
     * Get total number of samples stored in PSRAM
     */
    size_t getSampleCount() const { return psramWriteIndex; }
    
    /**
     * Get total capacity of PSRAM buffer
     */
    size_t getCapacity() const { return psramTotalSize; }
    
    /**
     * Reset the buffer for a new recording
     */
    void clear() { psramWriteIndex = 0; }

    void readFromPSRAM(OrientationSample* buffer, size_t pos, size_t count);

private:
    /**
     * Initialize PSRAM buffer
     */
    bool initializePSRAMBuffer();
    
    /**
     * Free PSRAM buffer memory
     */
    void freePSRAMBuffer();
};

#endif // PSRAM_BUFFER_H