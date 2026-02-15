#include "ExerciseConfig.h"
#include "../system/Logger.h"
#include <ArduinoJson.h>

// ExerciseConfig implementation

uint32_t ExerciseConfig::getMaxDuration() const {
    uint32_t total = countdown_sec * 1000;

    // Calculate duration for all segments
    uint32_t segmentDuration = 0;
    for (const auto& segment : segments) {
        segmentDuration += segment.max_duration_ms;
    }

    // Multiply by repetitions count (default to 1 if not set)
    total += segmentDuration * (repetitions > 0 ? repetitions : 1);

    return total;
}

StreamMode ExerciseConfig::getStreamingMode(const String& streamType) const {
    // If no segments, return off
    if (segments.empty()) {
        return StreamMode::off();
    }

    // Combine all segments - if any segment has live or record, result has it
    bool hasLive = false;
    bool hasRecord = false;

    for (const ExerciseSegment& segment : segments) {
        StreamMode segmentStreamMode = StreamMode::off();

        if (streamType == "orientation") {
            segmentStreamMode = segment.getOrientationStreamMode();
        } else if (streamType == "home") {
            segmentStreamMode = segment.getHomeStreamMode();
        } else if (streamType == "deadzone") {
            segmentStreamMode = segment.getDeadZoneStreamMode();
        }

        // Accumulate flags from all segments
        if (segmentStreamMode.live) hasLive = true;
        if (segmentStreamMode.record) hasRecord = true;
    }

    return StreamMode(hasLive, hasRecord);
}

ExerciseSegment::StreamingConfig ExerciseConfig::getCombinedStreamingConfig() const {
    ExerciseSegment::StreamingConfig combined;

    // Start with off for all streams
    combined.orientation = StreamMode::off();
    combined.home_position = StreamMode::off();
    combined.deadzone = StreamMode::off();

    // Track if we've seen live or record for each stream type
    bool hasOrientationLive = false;
    bool hasOrientationRecord = false;
    bool hasHomeLive = false;
    bool hasHomeRecord = false;
    bool hasDeadzoneLive = false;
    bool hasDeadzoneRecord = false;

    // Check all segments
    for (const auto& segment : segments) {
        // Orientation
        if (segment.streaming.orientation.live) hasOrientationLive = true;
        if (segment.streaming.orientation.record) hasOrientationRecord = true;

        // Home position
        if (segment.streaming.home_position.live) hasHomeLive = true;
        if (segment.streaming.home_position.record) hasHomeRecord = true;

        // Deadzone
        if (segment.streaming.deadzone.live) hasDeadzoneLive = true;
        if (segment.streaming.deadzone.record) hasDeadzoneRecord = true;
    }

    // Set final streaming modes based on accumulated flags
    combined.orientation = StreamMode(hasOrientationLive, hasOrientationRecord);
    combined.home_position = StreamMode(hasHomeLive, hasHomeRecord);
    combined.deadzone = StreamMode(hasDeadzoneLive, hasDeadzoneRecord);

    return combined;
}

// ExerciseConfig JSON implementation
String ExerciseConfig::toJSON() const {
    DynamicJsonDocument doc(4096);  // Increased from 2048 to handle complex configs with multiple modes

    // Always serialize protocol schema version
    doc["protocolSchemaVersion"] = protocolSchemaVersion;

    doc["name"] = name;
    doc["description"] = description;
    doc["user_id"] = userId;
    doc["countdown_sec"] = countdown_sec;
    doc["repetitions"] = repetitions;

    // Serialize home configuration
    JsonObject homeObj = doc.createNestedObject("home");
    home.serializeToJson(homeObj);

    // Serialize timing configuration
    JsonObject timingObj = doc.createNestedObject("timing");
    timing.serializeToJson(timingObj);

    JsonArray segmentsArray = doc.createNestedArray("segments");
    for (const auto& segment : segments) {
        DynamicJsonDocument segmentDoc(2048);  // Match segment serialization capacity
        String segmentJson = segment.toJSON();
        deserializeJson(segmentDoc, segmentJson.c_str());
        segmentsArray.add(segmentDoc.as<JsonObject>());
    }

    String result;
    serializeJson(doc, result);
    return result;
}

ExerciseConfig ExerciseConfig::fromJSON(const String& json) {
    DynamicJsonDocument doc(4096);
    DeserializationError error = deserializeJson(doc, json.c_str());

    if (error) {
        LOGF_ERROR_CONFIG("JSON parse error: %s, using defaults", error.c_str());
        ExerciseConfig config;
        return config;
    }

    return fromJSON(doc);
}

ExerciseConfig ExerciseConfig::fromJSON(const JsonDocument& doc) {
    ExerciseConfig config;

    // Parse protocol schema version (default "1.0" for unversioned configs)
    config.protocolSchemaVersion = doc["protocolSchemaVersion"] | "1.0";

    // Log if version differs from current (for future migration awareness)
    if (config.protocolSchemaVersion != "1.0") {
        LOGF_WARNING_CONFIG("Config uses schema version '%s', current is '1.0'",
                           config.protocolSchemaVersion.c_str());
    }

    // Parse user identification (required for calibration loading)
    config.userId = doc["user_id"] | 0;

    // Parse top-level fields
    config.name = doc["name"] | "Custom Exercise";
    config.description = doc["description"] | "";
    config.countdown_sec = doc["countdown_sec"] | 0;

    // Parse repetitions configuration
    config.repetitions = doc["repetitions"] | 1;

    // Parse home configuration (optional, uses defaults if omitted)
    if (doc.containsKey("home")) {
        config.home.parseFromJson(doc["home"].as<JsonObjectConst>());
        // Note: Home validation is deferred to caller (JsonExerciseCommand)
        // This allows proper error reporting with context
    }
    // If "home" key omitted, class uses default values (homing=1.0, baseline=0, mode=EMA, tc=100000)

    // Parse timing configuration (optional, uses defaults if not provided)
    if (doc.containsKey("timing")) {
        config.timing.parseFromJson(doc["timing"].as<JsonObjectConst>());
    }
    // If timing object omitted, class uses defaults (3840, 100, 10, 0.1, 10, 0.1, 50)

    // Parse segments array (required)
    if (doc.containsKey("segments")) {
        config.segments.clear();

        JsonArrayConst segmentsArray = doc["segments"];
        size_t segmentCount = segmentsArray.size();

        if (segmentCount == 0) {
            LOG_ERROR_CONFIG("Empty segments array - at least one segment required");
        } else if (segmentCount > 100) {
            LOGF_ERROR_CONFIG("Too many segments (%d) - maximum 100 allowed for memory safety", segmentCount);
        } else {
            LOGF_INFO_CONFIG("Parsing exercise with %d segment(s)", segmentCount);

            for (size_t i = 0; i < segmentCount; i++) {
                JsonVariantConst segmentVariant = segmentsArray[i];
                if (segmentVariant.isNull()) {
                    LOGF_WARNING_CONFIG("Null segment at index %d, skipping", i);
                    continue;
                }

                ExerciseSegment segment = ExerciseSegment::fromJSON(segmentVariant.as<JsonObjectConst>());
                config.segments.push_back(segment);
            }
        }
    } else {
        LOG_ERROR_CONFIG("Missing required field: segments");
    }

    return config;
}

bool ExerciseConfig::isValid() const {
    // Must have at least one segment
    if (segments.empty()) return false;

    // Validate home configuration
    if (!home.isValid()) return false;

    // Validate timing configuration
    if (!timing.isValid()) return false;

    // Validate all segments (each validates its own sub-configs)
    for (const auto& segment : segments) {
        if (!segment.isValid()) return false;
    }

    return true;
}
