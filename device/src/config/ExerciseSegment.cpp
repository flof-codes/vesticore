#include "ExerciseSegment.h"
#include "../system/Logger.h"
#include <ArduinoJson.h>

// EndEvent helper functions
String endEventTypeToString(EndEventType type) {
    switch (type) {
        case EndEventType::STABILITY: return "stability";
        case EndEventType::JUMP_LANDING: return "jump_landing";
        case EndEventType::TIME_LIMIT: return "time_limit";
        case EndEventType::USER_TRIGGER: return "user_trigger";
        default: return "stability";
    }
}

EndEventType stringToEndEventType(const String& typeStr) {
    if (typeStr == "stability") return EndEventType::STABILITY;
    if (typeStr == "jump_landing") return EndEventType::JUMP_LANDING;
    if (typeStr == "time_limit") return EndEventType::TIME_LIMIT;
    if (typeStr == "user_trigger") return EndEventType::USER_TRIGGER;
    return EndEventType::STABILITY; // Default
}

String endEventToJSON(const EndEvent& event) {
    DynamicJsonDocument doc(256);

    doc["type"] = endEventTypeToString(event.type);

    JsonObject params = doc.createNestedObject("params");

    switch (event.type) {
        case EndEventType::STABILITY:
            params["ema_tc_ms"] = event.params.stability.ema_tc_ms;
            params["pitch_threshold_deg"] = event.params.stability.pitch_threshold_deg;
            params["roll_threshold_deg"] = event.params.stability.roll_threshold_deg;
            break;

        case EndEventType::JUMP_LANDING:
            // Use the JumpLandingParams::serializeToJson method
            event.params.jumpLanding.serializeToJson(params);
            break;

        default:
            // Empty params for unknown types
            break;
    }

    String result;
    serializeJson(doc, result);
    return result;
}

bool endEventFromJSON(const JsonObjectConst& json, EndEvent& event) {
    if (!json.containsKey("type") || !json.containsKey("params")) {
        return false;
    }

    String typeStr = json["type"].as<const char*>();
    event.type = stringToEndEventType(typeStr);

    JsonObjectConst params = json["params"];

    switch (event.type) {
        case EndEventType::STABILITY:
            event.params.stability.ema_tc_ms = params["ema_tc_ms"] | 0;
            event.params.stability.pitch_threshold_deg = params["pitch_threshold_deg"] | 0.0f;
            event.params.stability.roll_threshold_deg = params["roll_threshold_deg"] | 0.0f;
            return (event.params.stability.ema_tc_ms > 0);

        case EndEventType::JUMP_LANDING:
            // Use the JumpLandingParams::parseFromJson method
            return event.params.jumpLanding.parseFromJson(params);

        default:
            return false;
    }
}

// ExerciseSegment JSON implementation
String ExerciseSegment::toJSON() const {
    DynamicJsonDocument doc(2048);  // Increased capacity to avoid truncating nested configs

    doc["max_duration_ms"] = max_duration_ms;

    // Serialize end_conditions as object-based events
    if (!end_conditions.empty()) {
        JsonArray eventsArray = doc.createNestedArray("end_conditions");
        for (const auto& event : end_conditions) {
            DynamicJsonDocument eventDoc(256);
            String eventJson = endEventToJSON(event);
            deserializeJson(eventDoc, eventJson.c_str());
            eventsArray.add(eventDoc.as<JsonObject>());
        }
    }

    // Serialize audio configuration as nested object (if enabled)
    if (audio_config != nullptr) {
        JsonObject audioJson = doc.createNestedObject("audio");
        audio_config->serializeToJson(audioJson);
    }

    // Serialize deadzone configuration (if enabled)
    if (deadzone_config != nullptr) {
        JsonObject deadzoneJson = doc.createNestedObject("deadzone");
        deadzone_config->serializeToJson(deadzoneJson);
    }

    doc["latency_ms"] = latency_ms;

    // Serialize haptic configuration (if enabled)
    if (haptic_config != nullptr) {
        JsonObject hapticJson = doc.createNestedObject("haptic");
        haptic_config->serializeToJson(hapticJson);
    }

    // Serialize metronome configuration (if enabled)
    if (metronome_config != nullptr) {
        JsonObject metronomeJson = doc.createNestedObject("metronome");
        metronome_config->serializeToJson(metronomeJson);
    }

    // Serialize home movement configuration (if enabled)
    if (home_movement_config != nullptr) {
        JsonObject hmJson = doc.createNestedObject("home_movement");
        home_movement_config->serializeToJson(hmJson);
    }

    // Serialize streaming configuration with boolean flags
    JsonObject streamingJson = doc.createNestedObject("streaming");

    JsonObject orientationJson = streamingJson.createNestedObject("orientation");
    orientationJson["live"] = streaming.orientation.live;
    orientationJson["record"] = streaming.orientation.record;

    JsonObject homeJson = streamingJson.createNestedObject("home");
    homeJson["live"] = streaming.home_position.live;
    homeJson["record"] = streaming.home_position.record;

    JsonObject deadzoneStreamJson = streamingJson.createNestedObject("deadzone");
    deadzoneStreamJson["live"] = streaming.deadzone.live;
    deadzoneStreamJson["record"] = streaming.deadzone.record;

    String result;
    serializeJson(doc, result);
    return result;
}

ExerciseSegment ExerciseSegment::fromJSON(const JsonObjectConst& json) {
    ExerciseSegment segment;

    // Parse max_duration_ms with validation
    if (json.containsKey("max_duration_ms")) {
        uint32_t parsed = json["max_duration_ms"].as<uint32_t>();
        if (parsed >= 1 && parsed <= 300000) {
            segment.max_duration_ms = parsed;
        } else {
            LOGF_ERROR_CONFIG("Invalid segment.max_duration_ms (%u), valid range: 1-300000, using default (30000)", parsed);
            segment.max_duration_ms = 30000;
        }
    } else {
        segment.max_duration_ms = 30000;
    }

    // end_conditions parsing is handled in parseEndEvents() method

    // Parse audio configuration
    segment.parseAudio(json);

    // Parse deadzone configuration
    segment.parseDeadzone(json);

    // Parse latency_ms with validation
    if (json.containsKey("latency_ms")) {
        uint32_t parsed = json["latency_ms"].as<uint32_t>();
        if (parsed <= 1000) {
            segment.latency_ms = parsed;
        } else {
            LOGF_ERROR_CONFIG("Invalid segment.latency_ms (%u), valid range: 0-1000, using default (0)", parsed);
            segment.latency_ms = 0;
        }
    } else {
        segment.latency_ms = 0;
    }

    // Parse haptic configuration
    segment.parseHaptic(json);

    // Parse home movement configuration
    segment.parseHomeMovement(json);

    // Parse end events, metronome and streaming after all fields are loaded
    segment.parseEndEvents(json);
    segment.parseMetronome(json);
    segment.parseStreaming(json);

    return segment;
}

bool ExerciseSegment::isValid() const {
    // Validate max_duration_ms
    if (max_duration_ms == 0) return false;

    // Validate audio configuration if enabled
    if (audio_config != nullptr && !audio_config->isValid()) return false;

    // Validate deadzone configuration if enabled
    if (deadzone_config != nullptr && !deadzone_config->isValid()) return false;

    // Validate haptic configuration if enabled
    if (haptic_config != nullptr && !haptic_config->isValid()) return false;

    // Validate metronome configuration if enabled
    if (metronome_config != nullptr && !metronome_config->isValid()) return false;

    // Validate home movement configuration if enabled
    if (home_movement_config != nullptr && !home_movement_config->isValid()) return false;

    return true;
}

// Streaming mode accessors
StreamMode ExerciseSegment::getOrientationStreamMode() const {
    // Return the explicitly configured streaming mode
    return streaming.orientation;
}

StreamMode ExerciseSegment::getHomeStreamMode() const {
    return streaming.home_position;
}

StreamMode ExerciseSegment::getDeadZoneStreamMode() const {
    return streaming.deadzone;
}

// Streaming mode setters
void ExerciseSegment::setOrientationStreamMode(const StreamMode& mode) {
    streaming.orientation = mode;
}

void ExerciseSegment::setHomeStreamMode(const StreamMode& mode) {
    streaming.home_position = mode;
}

void ExerciseSegment::setDeadZoneStreamMode(const StreamMode& mode) {
    streaming.deadzone = mode;
}

// Parse streaming configuration from JSON
void ExerciseSegment::parseStreaming(const JsonObjectConst& json) {
    if (json.containsKey("streaming")) {
        JsonObjectConst streamingJson = json["streaming"];

        // Parse orientation streaming
        if (streamingJson.containsKey("orientation")) {
            JsonObjectConst orientationJson = streamingJson["orientation"];
            bool live = orientationJson["live"] | false;
            bool record = orientationJson["record"] | false;
            streaming.orientation = StreamMode(live, record);
        }

        // Parse home position streaming
        if (streamingJson.containsKey("home")) {
            JsonObjectConst homeJson = streamingJson["home"];
            bool live = homeJson["live"] | false;
            bool record = homeJson["record"] | false;
            streaming.home_position = StreamMode(live, record);
        }

        // Parse deadzone streaming
        if (streamingJson.containsKey("deadzone")) {
            JsonObjectConst deadzoneJson = streamingJson["deadzone"];
            bool live = deadzoneJson["live"] | false;
            bool record = deadzoneJson["record"] | false;
            streaming.deadzone = StreamMode(live, record);
        }
    }
}

// ExerciseSegment parsing methods
void ExerciseSegment::parseEndEvents(const JsonObjectConst& json) {
    end_conditions.clear();

    if (!json.containsKey("end_conditions")) {
        return;
    }

    JsonVariantConst eventsVariant = json["end_conditions"];

    // Check if it's an array
    if (!eventsVariant.is<JsonArrayConst>()) {
        return;
    }

    JsonArrayConst eventsArray = eventsVariant.as<JsonArrayConst>();

    for (JsonVariantConst eventVariant : eventsArray) {
        // Only accept object-based end events
        if (!eventVariant.is<JsonObjectConst>()) {
            // String-based events are no longer supported - silently skip
            continue;
        }

        JsonObjectConst eventObj = eventVariant.as<JsonObjectConst>();
        EndEvent event;

        if (endEventFromJSON(eventObj, event)) {
            end_conditions.push_back(event);
        }
        // Silently skip invalid events
    }
}

void ExerciseSegment::parseMetronome(const JsonObjectConst& json) {
    // Clean up existing metronome config
    delete metronome_config;
    metronome_config = nullptr;

    // Check if metronome configuration is present (omission is valid - feature disabled)
    if (!json.containsKey("metronome")) {
        return;
    }

    // Handle "metronome": null explicitly to disable metronome
    if (json["metronome"].isNull()) {
        return;
    }

    // Create new metronome config and parse from JSON
    MetronomeConfig config;
    if (config.parseFromJson(json["metronome"])) {
        metronome_config = new MetronomeConfig(config);
    }
}

// Parse deadzone configuration from JSON
void ExerciseSegment::parseDeadzone(const JsonObjectConst& json) {
    // Clean up existing deadzone config
    delete deadzone_config;
    deadzone_config = nullptr;

    // Check if deadzone configuration is present (omission is valid - deadzone disabled)
    if (!json.containsKey("deadzone")) {
        return;
    }

    // Handle "deadzone": null explicitly to disable deadzone
    if (json["deadzone"].isNull()) {
        return;
    }

    JsonVariantConst deadzoneVariant = json["deadzone"];
    if (!deadzoneVariant.is<JsonObjectConst>()) {
        Logger::getInstance().log(Logger::LogLevel::ERROR, "Invalid deadzone config format");
        return;
    }

    // Create new deadzone config and parse from JSON
    DeadzoneConfig config;
    if (config.parseFromJson(deadzoneVariant.as<JsonObjectConst>())) {
        deadzone_config = new DeadzoneConfig(config);
    } else {
        Logger::getInstance().log(Logger::LogLevel::ERROR, "Failed to parse deadzone config");
    }
}

// Parse audio configuration from JSON
void ExerciseSegment::parseAudio(const JsonObjectConst& json) {
    // Clean up existing audio config
    delete audio_config;
    audio_config = nullptr;

    // Check if audio configuration is present (omission is valid - audio disabled)
    if (!json.containsKey("audio")) {
        return;  // Audio disabled (nullptr)
    }

    // Create new audio config and parse from JSON
    // Note: AudioConfig::parseFromJson now handles validation internally with logging
    // and always returns true (using fallback defaults for invalid values)
    AudioConfig* config = new AudioConfig();
    config->parseFromJson(json["audio"].as<JsonObjectConst>());
    audio_config = config;
}

// Parse haptic configuration from JSON
void ExerciseSegment::parseHaptic(const JsonObjectConst& json) {
    // Clean up existing haptic config
    delete haptic_config;
    haptic_config = nullptr;

    // Check if haptic configuration is present
    if (!json.containsKey("haptic")) {
        // No haptic config - disabled
        return;
    }

    // Handle "haptic": null explicitly to disable haptic
    if (json["haptic"].isNull()) {
        // haptic_config already nullptr, haptics disabled
        return;
    }

    JsonObjectConst hapticJson = json["haptic"];

    HapticConfig config;
    if (config.parseFromJson(hapticJson)) {
        haptic_config = new HapticConfig(config);
    } else {
        Logger::getInstance().log(Logger::LogLevel::ERROR,
            "Invalid haptic config: saturation_deg must be 1.0-45.0, max_intensity must be 0.0-1.0");
    }
}

// Parse home movement configuration from JSON
void ExerciseSegment::parseHomeMovement(const JsonObjectConst& json) {
    // Clean up existing home movement config
    delete home_movement_config;
    home_movement_config = nullptr;

    // Check if home movement configuration is present (omission is valid - feature disabled)
    if (!json.containsKey("home_movement")) {
        return;
    }

    // Handle "home_movement": null explicitly to disable
    if (json["home_movement"].isNull()) {
        return;
    }

    // Create new home movement config and parse from JSON
    HomeMovementConfig config;
    if (config.parseFromJson(json["home_movement"])) {
        home_movement_config = new HomeMovementConfig(config);
    }
}
