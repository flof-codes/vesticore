#pragma once

#include "../config/MetronomeConfig.h"
#include "../types/IConfigState.h"

class AudioGenerator;

class Metronome : public IConfigState<MetronomeConfig> {
private:
    MetronomeConfig config;

    uint32_t cycleStartTime;     // When current cycle started (millis())
    uint32_t currentCycleTime;   // Current time within cycle (0 to periodMs)
    uint32_t lastCycleTime;      // Previous cycle time for trigger detection
    int currentPhase;            // Current phase based on markers (0 to markers.size()-1)

    AudioGenerator* audioGenerator;

    void calculateAbsoluteTimes();
    void checkMarkerTriggers();
    void updateCurrentPhase();

public:
    Metronome(AudioGenerator* audioGen);

    /**
     * Apply metronome configuration
     * Pass nullptr to disable (auto-stop)
     * Valid config will auto-start the metronome
     * @param config Pointer to metronome configuration, or nullptr to disable
     */
    void applyConfig(const MetronomeConfig* config) override;

    void update(uint32_t currentTimeMs);  // Called from output rate loop

    /**
     * Check if metronome is running
     * @return True if running with valid config
     */
    bool isEnabled() const override { return config.isValid(); }

    void reset();  // Reset to beginning of cycle

    /**
     * Get current metronome configuration
     * @return Current configuration
     */
    const MetronomeConfig& getCurrentConfig() const { return config; }

    /**
     * Get current phase within the metronome cycle
     * @return Phase index (0 to markers.size()-1), or 0 if not enabled
     */
    int getCurrentPhase() const { return currentPhase; }
};
