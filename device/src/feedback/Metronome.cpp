#include "Metronome.h"
#include "../hardware/AudioGenerator.h"
#include "../compat/ArduinoCompat.h"

Metronome::Metronome(AudioGenerator* audioGen)
    : cycleStartTime(0),
      currentCycleTime(0),
      lastCycleTime(0),
      currentPhase(0),
      audioGenerator(audioGen) {
}

void Metronome::applyConfig(const MetronomeConfig* newConfig) {
    // Handle nullptr - disable metronome (auto-stop)
    if (newConfig == nullptr) {
        config = MetronomeConfig();  // Store invalid/empty config
        currentPhase = 0;
        return;
    }

    // Skip invalid configs
    if (!newConfig->isValid()) {
        config = MetronomeConfig();
        currentPhase = 0;
        return;
    }

    // Copy config immediately
    config = *newConfig;
    calculateAbsoluteTimes();

    // Auto-start with valid config
    cycleStartTime = millis();
    currentCycleTime = 0;
    lastCycleTime = UINT32_MAX;  // Sentinel to trigger at_ms=0 beats on first update
    currentPhase = 0;
}

void Metronome::calculateAbsoluteTimes() {
    // atMs is already the absolute time within the period
    // No conversion needed - just copy the values
    for (auto& beat : config.beats) {
        beat.absoluteTimeMs = beat.atMs;
    }
}

void Metronome::reset() {
    if (!config.isValid()) {
        return;
    }

    cycleStartTime = millis();
    currentCycleTime = 0;
    lastCycleTime = UINT32_MAX;  // Sentinel to trigger at_ms=0 beats on first update
    currentPhase = 0;
}

void Metronome::update(uint32_t currentTimeMs) {
    if (!config.isValid()) {
        return;
    }

    // Calculate current position within the cycle
    uint32_t elapsedTime = currentTimeMs - cycleStartTime;

    // Handle wrap FIRST - before phase/trigger logic
    // periodMs == 0 means single-shot (no cycling, beats play once)
    if (config.periodMs > 0 && elapsedTime >= config.periodMs) {
        // We've completed a cycle, reset for next cycle
        cycleStartTime = currentTimeMs;
        elapsedTime = 0;
        currentPhase = 0;
        // Note: lastCycleTime retains its old value (large) which will trigger at_ms=0 beats
    }

    currentCycleTime = elapsedTime;

    // Calculate current phase based on position within cycle
    updateCurrentPhase();

    // Check for beat triggers
    checkMarkerTriggers();

    // Update last cycle time for next iteration
    lastCycleTime = currentCycleTime;
}

void Metronome::updateCurrentPhase() {
    if (!config.isValid() || config.beats.empty()) {
        currentPhase = 0;
        return;
    }

    // Determine current phase based on position within cycle
    // Phase 0: from cycle start to first beat
    // Phase 1: from first beat to second beat, etc.
    // Last phase: from last beat to cycle end

    for (size_t i = 0; i < config.beats.size(); i++) {
        if (currentCycleTime < config.beats[i].absoluteTimeMs) {
            currentPhase = i;
            return;
        }
    }

    // After all beats - final phase
    currentPhase = config.beats.size();
}

void Metronome::checkMarkerTriggers() {
    // Check each beat to see if we crossed its trigger time
    for (const auto& beat : config.beats) {
        bool crossedBeat;

        if (beat.absoluteTimeMs == 0) {
            // Special case: at_ms == 0 triggers at start of each cycle
            // Detected when lastCycleTime > currentCycleTime:
            // - First update: lastCycleTime=UINT32_MAX, currentCycleTime=0
            // - After wrap: lastCycleTime=large, currentCycleTime=0
            crossedBeat = (lastCycleTime > currentCycleTime);
        } else {
            // Standard case: trigger when we cross from before to at-or-after the beat time
            crossedBeat = (lastCycleTime < beat.absoluteTimeMs && currentCycleTime >= beat.absoluteTimeMs);
        }

        if (crossedBeat) {
            // Trigger tone when crossing beat time (per-beat duration, 30% quieter)
            if (audioGenerator) {
                audioGenerator->playTone(beat.toneHz, 0.15f, beat.durationMs);
            }
            break; // Only one tone trigger per update
        }
    }
}
