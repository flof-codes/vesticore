#include "MetronomeConfig.h"
#include "../system/Logger.h"

// MetronomeBeat implementation

bool MetronomeBeat::isValid() const {
    // Validate tone frequency range (50-3000 Hz per spec)
    if (toneHz < 50.0f || toneHz > 3000.0f) {
        return false;
    }

    // Validate duration range (10-1000ms per spec)
    if (durationMs < 10 || durationMs > 1000) {
        return false;
    }

    return true;
}

// MetronomeConfig implementation

bool MetronomeConfig::isValid() const {
    // Must have 1-4 beats
    if (beats.size() < 1 || beats.size() > 4) {
        return false;
    }

    // Validate each beat
    for (const auto& beat : beats) {
        // Check beat-level validity (tone, duration)
        if (!beat.isValid()) {
            return false;
        }

        // If periodMs > 0, beat times must be within the period
        if (periodMs > 0 && beat.atMs >= periodMs) {
            return false;
        }
    }

    return true;
}

bool MetronomeConfig::parseFromJson(const JsonObjectConst& json) {
    // Reset to defaults
    periodMs = 0;
    beats.clear();

    // Parse period_ms (optional, defaults to 0 = single-shot mode)
    // Spec: when present, must be > 0. If absent, defaults to 0 (single-shot).
    if (json.containsKey("period_ms")) {
        uint32_t parsedPeriod = json["period_ms"].as<uint32_t>();
        if (parsedPeriod == 0) {
            LOG_ERROR_CONFIG("Invalid metronome.period_ms (0), must be > 0 when present");
            return false;
        }
        periodMs = parsedPeriod;
    }

    // Parse beats array (required)
    if (!json.containsKey("beats")) {
        LOG_ERROR_CONFIG("Invalid metronome config: missing required field 'beats'");
        return false;
    }

    JsonArrayConst beatsArray = json["beats"];
    size_t beatCount = beatsArray.size();

    if (beatCount < 1 || beatCount > 4) {
        LOGF_ERROR_CONFIG("Invalid metronome.beats count (%d), must have 1-4 beats", beatCount);
        return false;
    }

    // Parse each beat
    for (JsonVariantConst beatVariant : beatsArray) {
        if (!beatVariant.is<JsonObjectConst>()) {
            LOG_ERROR_CONFIG("Invalid metronome beat format");
            return false;
        }

        JsonObjectConst beatJson = beatVariant.as<JsonObjectConst>();

        // Parse at_ms (required)
        if (!beatJson.containsKey("at_ms")) {
            LOG_ERROR_CONFIG("Invalid metronome beat: missing required field 'at_ms'");
            return false;
        }

        uint32_t atMs = beatJson["at_ms"].as<uint32_t>();
        float toneHz = beatJson["tone_hz"] | 400.0f;  // Default 400 Hz per spec
        int durationMs = beatJson["duration_ms"] | 100;  // Default 100ms per spec

        // Validate tone_hz range (50-3000 Hz per spec)
        if (toneHz < 50.0f || toneHz > 3000.0f) {
            LOGF_ERROR_CONFIG("Invalid metronome beat tone_hz (%.1f), must be 50-3000 Hz", toneHz);
            return false;
        }

        // Validate duration_ms range (10-1000ms per spec)
        if (durationMs < 10 || durationMs > 1000) {
            LOGF_ERROR_CONFIG("Invalid metronome beat duration_ms (%d), must be 10-1000 ms", durationMs);
            return false;
        }

        beats.push_back(MetronomeBeat(atMs, toneHz, durationMs));
    }

    // Validate complete configuration
    if (!isValid()) {
        LOG_ERROR_CONFIG("Invalid metronome config: beat times must be within period");
        return false;
    }

    return true;
}

void MetronomeConfig::serializeToJson(JsonObject& json) const {
    // Only serialize period_ms when > 0 (omit for single-shot mode)
    if (periodMs > 0) {
        json["period_ms"] = periodMs;
    }

    JsonArray beatsArray = json.createNestedArray("beats");
    for (const auto& beat : beats) {
        JsonObject beatJson = beatsArray.createNestedObject();
        beatJson["at_ms"] = beat.atMs;
        beatJson["tone_hz"] = beat.toneHz;
        beatJson["duration_ms"] = beat.durationMs;
    }
}
