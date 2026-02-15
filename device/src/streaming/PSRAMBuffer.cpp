#include "PSRAMBuffer.h"
#include "../system/Logger.h"
#include "../compat/ArduinoCompat.h"
#include <algorithm>

PSRAMBuffer::PSRAMBuffer(size_t totalSamples)
    : psramBuffer(nullptr),
      psramTotalSize(totalSamples),
      psramWriteIndex(0),
      psramBufferAllocated(false) {
}

PSRAMBuffer::~PSRAMBuffer() {
    freePSRAMBuffer();
}

bool PSRAMBuffer::initialize() {
    // Reset state
    reset();
    
    
    // Initialize PSRAM buffer
    if (!initializePSRAMBuffer()) {
        Logger::getInstance().printf("Failed to initialize PSRAM buffer\n");
        return false;
    }
    
    Logger::getInstance().printf("PSRAMBuffer initialized: PSRAM=%zu samples\n", psramTotalSize);
    
    return true;
}

void PSRAMBuffer::reset() {
    psramWriteIndex = 0;
}


bool PSRAMBuffer::store(const OrientationSample* samples, size_t count) {
    if (!psramBufferAllocated || psramBuffer == nullptr || samples == nullptr) {
        return false;
    }
    
    size_t currentIndex = psramWriteIndex;
    
    // Check if we have enough space
    if (currentIndex + count > psramTotalSize) {
        Logger::getInstance().printf("PSRAM buffer full - cannot store %zu samples\n", count);
        return false;
    }
    
    // Copy samples to PSRAM
    memcpy(&psramBuffer[currentIndex], samples, count * sizeof(OrientationSample));
    
    // Update write index
    psramWriteIndex = currentIndex + count;
    
    return true;
}

void PSRAMBuffer::readFromPSRAM(OrientationSample* destBuffer, size_t startPos, size_t count) {
    if (!psramBufferAllocated || psramBuffer == nullptr || destBuffer == nullptr) {
        return;
    }
    
    size_t available = psramWriteIndex;
    if (startPos >= available) {
        return;
    }
    
    size_t toRead = std::min(count, available - startPos);
    memcpy(destBuffer, &psramBuffer[startPos], toRead * sizeof(OrientationSample));
}

bool PSRAMBuffer::initializePSRAMBuffer() {
    if (psramBufferAllocated) {
        freePSRAMBuffer();
    }
    
    // Calculate required size
    size_t requiredSize = psramTotalSize * sizeof(OrientationSample);
    
    // Check available PSRAM
    size_t freePsram = heap_caps_get_free_size(MALLOC_CAP_SPIRAM);
    if (freePsram < requiredSize + 10000) {  // Keep 10KB margin
        Logger::getInstance().printf("Insufficient PSRAM: %zu bytes available, %zu bytes required\n", 
                      freePsram, requiredSize);
        return false;
    }
    
    // Allocate PSRAM buffer
    psramBuffer = (OrientationSample*)ps_malloc(requiredSize);
    if (psramBuffer == nullptr) {
        Logger::getInstance().printf("Failed to allocate PSRAM buffer\n");
        return false;
    }
    
    psramBufferAllocated = true;
    Logger::getInstance().printf("PSRAM buffer allocated: %zu bytes for %zu samples\n", 
                  requiredSize, psramTotalSize);
    
    return true;
}

void PSRAMBuffer::freePSRAMBuffer() {
    if (psramBufferAllocated && psramBuffer != nullptr) {
        free(psramBuffer);  // Use free() for ps_malloc'd memory
        psramBuffer = nullptr;
        psramBufferAllocated = false;
        Logger::getInstance().printf("PSRAM buffer freed\n");
    }
}