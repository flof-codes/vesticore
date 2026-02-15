#ifndef MOCK_DATA_TRACKER_H
#define MOCK_DATA_TRACKER_H

#ifdef UNIT_TEST_BUILD
#include "ArduinoMock.h"
#include "../../src/types/OrientationTypes.h"
#include <cmath>
#else
#include <Arduino.h>
#include "types/OrientationTypes.h"
#endif
#include <map>
#include <vector>
#include <functional>

enum class MockDataOutputMode {
    NONE,
    LIVE,
    BATCH,
    HYBRID
};

struct MockOrientationSample {
    uint32_t timestamp;
    float pitch;
    float roll;
    float yaw;
};

class MockDataTracker {
private:
    uint16_t inputSampleRate;
    uint16_t outputSampleRate;
    uint32_t maxDurationSeconds;
    uint16_t downsampleRatio;
    uint16_t downsampleCounter;
    
    std::map<std::string, std::string> metadata;
    std::vector<MockOrientationSample> buffer;
    std::vector<String> liveOutputs;
    
    MockDataOutputMode currentMode;
    bool isCurrentlyTracking;
    uint32_t trackingStartTime;
    size_t maxSamples;
    
    // EMA filter simulation
    float alpha;
    float emaPitch, emaRoll, emaYaw;
    
    // Test utilities
    bool simulateMemoryFailure;
    size_t memoryUsageBytes;

public:
    MockDataTracker(uint16_t inputRate = 4000, uint16_t outputRate = 100, void* homePositionManager = nullptr)
        : inputSampleRate(inputRate),
          outputSampleRate(outputRate),
          maxDurationSeconds(180),
          downsampleCounter(0),
          currentMode(MockDataOutputMode::NONE),
          isCurrentlyTracking(false),
          trackingStartTime(0),
          emaPitch(0.0f), emaRoll(0.0f), emaYaw(0.0f),
          simulateMemoryFailure(false),
          memoryUsageBytes(0) {
        
        downsampleRatio = inputSampleRate / outputSampleRate;
        
        // Set default maxSamples for initialization test
        maxSamples = maxDurationSeconds * outputSampleRate + 200;
        
        // Calculate EMA coefficient
        float cutoffFreq = outputSampleRate / 2.0f;
        alpha = 1.0f - exp(-2.0f * PI * cutoffFreq / inputSampleRate);
    }
    
    ~MockDataTracker() = default;
    
    // Core API
    void initializeExercise(uint32_t durationSeconds) {
        if (isCurrentlyTracking) return;
        
        maxDurationSeconds = durationSeconds;
        maxSamples = durationSeconds * outputSampleRate + 200; // Buffer extra
        buffer.clear();
        buffer.reserve(maxSamples);
        liveOutputs.clear();
        metadata.clear();
        downsampleCounter = 0;
        currentMode = MockDataOutputMode::NONE;
        isCurrentlyTracking = false;
        trackingStartTime = 0;
        
        // Reset EMA states
        emaPitch = emaRoll = emaYaw = 0.0f;
        
        memoryUsageBytes = maxSamples * sizeof(MockOrientationSample);
    }
    
    bool start(MockDataOutputMode mode) {
        if (isCurrentlyTracking) return false;
        if (simulateMemoryFailure) return false;
        
        currentMode = mode;
        isCurrentlyTracking = true;
        trackingStartTime = millis();
        downsampleCounter = 0;
        
        // Set automatic metadata
        setMetadata("start_time_ms", (int)trackingStartTime);
        setMetadata("input_rate_hz", inputSampleRate);
        setMetadata("output_rate_hz", outputSampleRate);
        setMetadata("ema_alpha", alpha);
        
        return true;
    }
    
    void stop() {
        if (!isCurrentlyTracking) return;
        
        isCurrentlyTracking = false;
        uint32_t duration = millis() - trackingStartTime;
        setMetadata("duration_ms", (int)duration);
        setMetadata("stored_samples", (int)buffer.size());
    }
    
    void addSample(const OrientationData& orientation, const AccelerationData& acceleration) {
        if (!isCurrentlyTracking) return;
        
        // Update EMA filters
        emaPitch = alpha * orientation.pitch + (1.0f - alpha) * emaPitch;
        emaRoll = alpha * orientation.roll + (1.0f - alpha) * emaRoll;
        emaYaw = alpha * orientation.yaw + (1.0f - alpha) * emaYaw;
        
        
        // Downsample
        downsampleCounter++;
        if (downsampleCounter >= downsampleRatio) {
            downsampleCounter = 0;
            processDownsampledSample(emaPitch, emaRoll, emaYaw);
        }
    }
    
    void addSample(const OrientationData& orientation) {
        // Delegate to the full version with zero acceleration
        AccelerationData zeroAccel{0.0f, 0.0f, 0.0f};
        addSample(orientation, zeroAccel);
    }
    
    // Metadata management
    void setMetadata(const String& key, const String& value) {
        metadata[key.str] = value.str;
    }
    
    void setMetadata(const String& key, int value) {
        metadata[key.str] = std::to_string(value);
    }
    
    void setMetadata(const String& key, float value) {
        std::ostringstream oss;
        oss << std::fixed << std::setprecision(3) << value;
        metadata[key.str] = oss.str();
    }
    
    void recordExercisePhaseTransition(size_t fromPhase, size_t toPhase, const String& reason) {
        if (!isCurrentlyTracking) return;
        
        uint32_t timestamp = millis() - trackingStartTime;
        
        std::string transitionKey = "transition_" + std::to_string(fromPhase) + "_to_" + std::to_string(toPhase);
        std::string transitionValue = "sample:" + std::to_string(buffer.size()) + 
                                    ",time:" + std::to_string(timestamp) + 
                                    ",type:" + reason.str;
        metadata[transitionKey] = transitionValue;
        
        // For live/hybrid modes, add to live outputs
        if (currentMode == MockDataOutputMode::LIVE || currentMode == MockDataOutputMode::HYBRID) {
            String liveMessage("# Exercise Phase Transition: " + std::to_string(fromPhase) + "->" + std::to_string(toPhase) + 
                              ", sample=" + std::to_string(buffer.size()) + 
                              ", time=" + std::to_string(timestamp) + "ms" + 
                              ", reason=" + reason.str);
            liveOutputs.push_back(liveMessage);
        }
    }
    
    // Export functions
    void exportBatch(std::function<void(const String&)> outputCallback) {
        if (buffer.empty()) {
            outputCallback("# No data to export");
            return;
        }
        
        // Calculate and add statistical metadata
        addStatisticalMetadata();
        
        // Export data only - protocol markers handled by StreamingManager
        outputCallback(formatMetadata());
        outputCallback("timestamp_ms,pitch_deg,roll_deg,yaw_deg");
        
        // Export data in chunks
        size_t chunkSize = 100;
        for (size_t i = 0; i < buffer.size(); i += chunkSize) {
            size_t count = min(chunkSize, buffer.size() - i);
            String chunk = formatDataChunk(i, count);
            if (chunk.length() > 0) {
                if (chunk.endsWith("\n")) {
                    chunk = chunk.substring(0, chunk.length() - 1);
                }
                outputCallback(chunk);
            }
        }
        
        // No END_OF_DATA marker - handled by StreamingManager
    }
    
    void exportMetadata(std::function<void(const String&)> outputCallback) {
        outputCallback("RECORDING_DATA");
        outputCallback(formatMetadata());
        outputCallback("END_OF_DATA");
    }
    
    void exportData(std::function<void(const String&)> outputCallback) {
        // Match real DataTracker behavior: check if we have stored samples
        if (buffer.size() > 0 && currentMode == MockDataOutputMode::BATCH) {
            // Has batch data - export everything
            exportBatch(outputCallback);
        } else if (buffer.size() > 0 && currentMode == MockDataOutputMode::HYBRID) {
            // HYBRID with stored samples - export batch data
            exportBatch(outputCallback);
        } else if (!metadata.empty()) {
            // No batch data but has metadata - export metadata only
            exportMetadata(outputCallback);
        } else {
            // Nothing to export
            outputCallback("# No data to export");
        }
    }
    
    // Status
    bool isTracking() const { return isCurrentlyTracking; }
    MockDataOutputMode getMode() const { return currentMode; }
    size_t getSampleCount() const { return buffer.size(); }
    size_t getMaxSamples() const { return maxSamples; }
    
    float getTrackingDuration() const {
        if (!isCurrentlyTracking) return 0.0f;
        return (millis() - trackingStartTime) / 1000.0f;
    }
    
    // Statistical analysis
    float calculatePitchVariance() const {
        if (buffer.size() < 2) return 0.0f;
        
        float mean = 0.0f;
        for (const auto& sample : buffer) {
            mean += sample.pitch;
        }
        mean /= buffer.size();
        
        float variance = 0.0f;
        for (const auto& sample : buffer) {
            float diff = sample.pitch - mean;
            variance += diff * diff;
        }
        return variance / (buffer.size() - 1);
    }
    
    float calculateRollVariance() const {
        if (buffer.size() < 2) return 0.0f;
        
        float mean = 0.0f;
        for (const auto& sample : buffer) {
            mean += sample.roll;
        }
        mean /= buffer.size();
        
        float variance = 0.0f;
        for (const auto& sample : buffer) {
            float diff = sample.roll - mean;
            variance += diff * diff;
        }
        return variance / (buffer.size() - 1);
    }
    
    size_t getMemoryUsage() const { return memoryUsageBytes; }
    
    
    // Statistical methods for all samples
    enum Axis {
        AXIS_PITCH = 0,
        AXIS_ROLL = 1,
        AXIS_YAW = 2
    };
    
    float calculateMean(Axis axis) const {
        if (buffer.empty()) return 0.0f;
        
        float sum = 0.0f;
        for (const auto& sample : buffer) {
            switch (axis) {
                case AXIS_PITCH: sum += sample.pitch; break;
                case AXIS_ROLL: sum += sample.roll; break;
                case AXIS_YAW: sum += sample.yaw; break;
            }
        }
        return sum / buffer.size();
    }
    
    float calculateStandardDeviation(Axis axis) const {
        if (buffer.size() < 2) return 0.0f;
        
        float mean = calculateMean(axis);
        float variance = 0.0f;
        
        for (const auto& sample : buffer) {
            float value = 0.0f;
            switch (axis) {
                case AXIS_PITCH: value = sample.pitch; break;
                case AXIS_ROLL: value = sample.roll; break;
                case AXIS_YAW: value = sample.yaw; break;
            }
            float diff = value - mean;
            variance += diff * diff;
        }
        
        return std::sqrt(variance / (buffer.size() - 1));
    }
    
    // Test utilities
    void setSimulateMemoryFailure(bool simulate) { simulateMemoryFailure = simulate; }
    std::vector<String> getLiveOutputs() const { return liveOutputs; }
    std::map<std::string, std::string> getMetadata() const { return metadata; }
    std::vector<MockOrientationSample> getBuffer() const { return buffer; }
    
    float getEMAPitch() const { return emaPitch; }
    float getEMARoll() const { return emaRoll; }
    float getEMAYaw() const { return emaYaw; }

private:
    void processDownsampledSample(float pitch, float roll, float yaw) {
        uint32_t timestamp = millis() - trackingStartTime;
        
        // Store sample for BATCH and HYBRID modes
        if (currentMode == MockDataOutputMode::BATCH || currentMode == MockDataOutputMode::HYBRID) {
            if (buffer.size() < maxSamples) {
                buffer.push_back({timestamp, pitch, roll, yaw});
            }
        }
        
        // Send live data for LIVE and HYBRID modes
        if (currentMode == MockDataOutputMode::LIVE || currentMode == MockDataOutputMode::HYBRID) {
            std::ostringstream oss;
            oss << std::fixed << std::setprecision(2);
            oss << timestamp << "," << pitch << "," << roll << "," << yaw;
            liveOutputs.push_back(String(oss.str()));
        }
    }
    
    void addStatisticalMetadata() {
        if (buffer.empty()) return;
        
        // Calculate means for all axes
        float pitchMean = calculateMean(AXIS_PITCH);
        float rollMean = calculateMean(AXIS_ROLL);
        float yawMean = calculateMean(AXIS_YAW);
        
        setMetadata("pitch_mean_deg", pitchMean);
        setMetadata("roll_mean_deg", rollMean);
        setMetadata("yaw_mean_deg", yawMean);
        
        // Calculate standard deviations (only pitch and yaw per spec)
        if (buffer.size() >= 2) {
            float pitchSD = calculateStandardDeviation(AXIS_PITCH);
            float yawSD = calculateStandardDeviation(AXIS_YAW);
            
            setMetadata("pitch_sd_deg", pitchSD);
            setMetadata("yaw_sd_deg", yawSD);
            // Note: Roll SD is intentionally NOT included per spec
        }
    }
    
    String formatMetadata() const {
        std::string result = "";
        for (const auto& pair : metadata) {
            result += "# " + pair.first + ": " + pair.second + "\n";
        }
        return String(result);
    }
    
    String formatDataChunk(size_t startIdx, size_t count) const {
        std::ostringstream oss;
        oss << std::fixed << std::setprecision(2);
        
        for (size_t i = 0; i < count && (startIdx + i) < buffer.size(); i++) {
            const auto& sample = buffer[startIdx + i];
            oss << sample.timestamp << "," << sample.pitch << "," << sample.roll << "," << sample.yaw << "\n";
        }
        return String(oss.str());
    }
};

#endif // MOCK_DATA_TRACKER_H