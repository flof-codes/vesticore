#pragma once

#include <vector>
#include <cstdint>
#include <ArduinoJson.h>
#include "IConfig.h"

/**
 * Single beat within a metronome pattern.
 * Defines when and how a tone should be played.
 */
struct MetronomeBeat {
    uint32_t atMs;            // Absolute timestamp within period when this beat plays
    float toneHz;             // Tone frequency in Hz (50-3000)
    int durationMs;           // Beat duration in milliseconds (10-1000)
    uint32_t absoluteTimeMs;  // Internal use: copy of atMs for trigger detection

    /**
     * Construct a metronome beat.
     * @param at Timestamp within period (ms)
     * @param tone Frequency in Hz (default 400)
     * @param duration Duration in ms (default 100)
     */
    MetronomeBeat(uint32_t at = 0, float tone = 400.0f, int duration = 100)
        : atMs(at), toneHz(tone), durationMs(duration), absoluteTimeMs(0) {}

    /**
     * Validate beat parameters.
     * @return true if tone and duration are within valid ranges
     */
    bool isValid() const;
};

/**
 * Complete metronome configuration.
 * Defines a repeating or single-shot pattern of beats.
 */
struct MetronomeConfig : public IConfig {
    uint32_t periodMs = 0;                 // Period duration (0 = single-shot, >0 = repeating)
    std::vector<MetronomeBeat> beats;      // 1-4 beats defining the pattern

    MetronomeConfig() = default;

    /**
     * Validate the complete configuration.
     * @return true if config has valid beats and timing
     */
    bool isValid() const override;

    /**
     * Parse configuration from JSON.
     * Validates all fields and logs errors for invalid values.
     * @param json JSON object containing metronome config
     * @return true if parsing succeeded and config is valid
     */
    bool parseFromJson(const JsonObjectConst& json) override;

    /**
     * Serialize configuration to JSON.
     * Only includes period_ms when > 0 (single-shot mode omits it).
     * @param json JSON object to write to
     */
    void serializeToJson(JsonObject& json) const override;
};
