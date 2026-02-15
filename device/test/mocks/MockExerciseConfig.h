#ifndef MOCK_EXERCISE_CONFIG_H
#define MOCK_EXERCISE_CONFIG_H

#ifdef UNIT_TEST_BUILD
#include "ArduinoMock.h"
#else
#include <Arduino.h>
#endif

#include <vector>
#include <map>
#include <algorithm>
#include <cctype>

// Mock enums for testing
enum class MockAudioMapping {
    LINEAR,
    CIRCULAR,
    DEADZONE
};

enum class MockDataOutputMode {
    NONE,
    LIVE,
    BATCH,
    HYBRID
};

// Mock structures for ExerciseConfig testing
struct MockVarianceThresholdEvent {
    uint32_t time_threshold_ms = 0;
    float pitch_threshold = 0.0f;
    float roll_threshold = 0.0f;
};

// Mock EndEvent structures
enum class MockEndEventType {
    STABILITY,
    JUMP_LANDING,
    TIME_LIMIT,
    USER_TRIGGER
};

struct MockStabilityParams {
    uint32_t ema_tc_ms = 0;
    float pitch_threshold_deg = 0.0f;
    float roll_threshold_deg = 0.0f;
};

struct MockJumpLandingParams {
    float takeoffAccelThreshold = 0.8f;
    float landingAccelThreshold = 2.0f;
    uint32_t airborneMinTimeMs = 200;
};

struct MockEndEvent {
    MockEndEventType type = MockEndEventType::STABILITY;
    
    // Use a struct instead of union to avoid constructor issues
    struct {
        MockStabilityParams stability;
        MockJumpLandingParams jumpLanding;
    } params;
    
    MockEndEvent() = default;
};

struct MockExerciseSegment {
    enum Type {
        CONTINUOUS,
        TRACKING_ONLY,
        REST
    };
    
    uint32_t max_duration_ms = 30000;
    std::vector<MockEndEvent> end_conditions;  // Object-based end conditions
    Type type = CONTINUOUS;
    
    // Audio parameters
    bool audio_enabled = true;
    bool collect_data = true;
    float sensitivity = 1.0f;
    String dead_zone = "5.0";
    MockAudioMapping audio_mode = MockAudioMapping::LINEAR;
    uint32_t latency_ms = 0;
    
    // Parsed deadzone parameters
    bool is_auto_deadzone = false;
    float deadzone_factor = 1.0f;
    float static_deadzone = 5.0f;
    
    // Data collection parameters
    uint16_t sample_rate_hz = 100;
    
    // Event parameters are now directly accessible through end_conditions object-based structure
    
    MockDataOutputMode getOutputMode() const {
        // Always return BATCH for mock testing
        return MockDataOutputMode::BATCH;
    }
    
    
    void parseDeadZone() {
        std::string dzStr = dead_zone.str;
        
        if (dzStr.find("auto") == 0) {
            is_auto_deadzone = true;
            
            // Check for auto:factor format
            size_t colon = dzStr.find(':');
            if (colon != std::string::npos) {
                try {
                    deadzone_factor = std::stof(dzStr.substr(colon + 1));
                } catch (...) {
                    deadzone_factor = 1.0f; // Default
                }
            } else {
                deadzone_factor = 1.0f;
            }
        } else {
            is_auto_deadzone = false;
            try {
                static_deadzone = std::stof(dzStr);
            } catch (...) {
                static_deadzone = 5.0f; // Default
            }
        }
    }
    
    bool isValid() const {
        // Check basic validity
        if (max_duration_ms == 0) return false;
        if (sensitivity <= 0.0f) return false;
        if (sample_rate_hz == 0) return false;
        
        // Type-specific validation
        if (type == REST && audio_enabled) {
            return false; // REST modes shouldn't have audio
        }
        
        return true;
    }
    
    String toJSON() const {
        std::ostringstream oss;
        oss << "{";

        // Segment type
        oss << "\"type\":\"";
        switch (type) {
            case CONTINUOUS: oss << "CONTINUOUS"; break;
            case TRACKING_ONLY: oss << "TRACKING_ONLY"; break;
            case REST: oss << "REST"; break;
        }
        oss << "\",";

        // Basic parameters
        oss << "\"max_duration_ms\":" << max_duration_ms << ",";
        oss << "\"audio_enabled\":" << (audio_enabled ? "true" : "false") << ",";
        oss << "\"sensitivity\":" << std::fixed << std::setprecision(2) << sensitivity << ",";
        oss << "\"dead_zone\":\"" << dead_zone.str << "\",";
        
        // Audio mode
        oss << "\"audio_mode\":\"";
        switch (audio_mode) {
            case MockAudioMapping::LINEAR: oss << "LINEAR"; break;
            case MockAudioMapping::CIRCULAR: oss << "CIRCULAR"; break;
            case MockAudioMapping::DEADZONE: oss << "DEADZONE"; break;
        }
        oss << "\",";
        
        oss << "\"latency_ms\":" << latency_ms << ",";
        oss << "\"collect_data\":" << (collect_data ? "true" : "false") << ",";
        oss << "\"sample_rate_hz\":" << sample_rate_hz;
        
        // End conditions objects
        if (!end_conditions.empty()) {
            oss << ",\"end_conditions\":[";
            for (size_t i = 0; i < end_conditions.size(); i++) {
                const auto& event = end_conditions[i];
                oss << "{\"type\":\"";
                
                switch (event.type) {
                    case MockEndEventType::STABILITY:
                        oss << "stability\",\"params\":{";
                        oss << "\"ema_tc_ms\":" << event.params.stability.ema_tc_ms << ",";
                        oss << "\"pitch_threshold_deg\":" << std::fixed << std::setprecision(2) << event.params.stability.pitch_threshold_deg << ",";
                        oss << "\"roll_threshold_deg\":" << std::fixed << std::setprecision(2) << event.params.stability.roll_threshold_deg;
                        oss << "}}";
                        break;
                        
                    case MockEndEventType::JUMP_LANDING:
                        oss << "jump_landing\",\"params\":{";
                        oss << "\"takeoff_accel_threshold\":" << std::fixed << std::setprecision(2) << event.params.jumpLanding.takeoffAccelThreshold << ",";
                        oss << "\"landing_accel_threshold\":" << std::fixed << std::setprecision(2) << event.params.jumpLanding.landingAccelThreshold << ",";
                        oss << "\"airborne_min_time_ms\":" << event.params.jumpLanding.airborneMinTimeMs;
                        oss << "}}";
                        break;
                        
                    default:
                        oss << "unknown\",\"params\":{}}";
                        break;
                }
                
                if (i < end_conditions.size() - 1) oss << ",";
            }
            oss << "]";
        }
        
        oss << "}";
        return String(oss.str());
    }
};

struct MockExerciseConfig {
    String name = "Custom Exercise";
    String description = "";
    uint16_t countdown_sec = 0;
    uint8_t repetitions = 1;  // Number of times to repeat the entire segment sequence
    std::vector<MockExerciseSegment> segments;
    
    uint32_t getMaxDuration() const {
        uint32_t total = countdown_sec * 1000;
        uint32_t segmentDuration = 0;
        for (const auto& segment : segments) {
            segmentDuration += segment.max_duration_ms;
        }
        // Multiply by repetitions count (default to 1 if not set)
        total += segmentDuration * (repetitions > 0 ? repetitions : 1);
        return total;
    }
    
    bool isValid() const {
        if (segments.empty()) return false;
        
        for (const auto& segment : segments) {
            if (!segment.isValid()) return false;
        }
        
        return true;
    }
    
    String toJSON() const {
        std::ostringstream oss;
        oss << "{";
        
        oss << "\"name\":\"" << name.str << "\",";
        oss << "\"description\":\"" << description.str << "\",";
        oss << "\"countdown_sec\":" << countdown_sec << ",";
        oss << "\"repetitions\":" << (int)repetitions << ",";
        
        oss << "\"segments\":[";
        for (size_t i = 0; i < segments.size(); i++) {
            oss << segments[i].toJSON().str;
            if (i < segments.size() - 1) oss << ",";
        }
        oss << "]";
        
        oss << "}";
        return String(oss.str());
    }
    
    static MockExerciseConfig fromJSON(const String& jsonStr) {
        MockExerciseConfig config;
        std::string json = jsonStr.str;
        
        try {
            // Parse name
            config.name = parseStringValue(json, "name", "Custom Exercise");
            
            // Parse description
            config.description = parseStringValue(json, "description", "");
            
            // Parse countdown_sec
            config.countdown_sec = parseIntValue(json, "countdown_sec", 0);
            
            // Parse repetitions
            config.repetitions = parseIntValue(json, "repetitions", 1);
            
            // Parse segments array
            config.segments = parseSegmentsArray(json);
            
            // Parse and process the events for all segments
            for (auto& segment : config.segments) {
                segment.parseDeadZone();
            }
            
        } catch (...) {
            // Parsing failed - return invalid config with empty segments
            config.segments.clear();
        }
        
        return config;
    }
    
private:
    // Utility functions for JSON parsing
    static String parseStringValue(const std::string& json, const std::string& key, const std::string& defaultValue) {
        std::string keyStr = "\"" + key + "\"";
        size_t keyPos = json.find(keyStr);
        if (keyPos == std::string::npos) {
            return String(defaultValue);
        }
        
        size_t colonPos = json.find(':', keyPos);
        if (colonPos == std::string::npos) {
            return String(defaultValue);
        }
        
        size_t start = colonPos + 1;
        // Skip whitespace
        while (start < json.length() && std::isspace(json[start])) {
            start++;
        }
        
        // Expect opening quote
        if (start >= json.length() || json[start] != '"') {
            return String(defaultValue);
        }
        
        start++; // Skip opening quote
        size_t end = json.find('"', start);
        if (end == std::string::npos) {
            return String(defaultValue);
        }
        
        return String(json.substr(start, end - start));
    }
    
    static bool parseBoolValue(const std::string& json, const std::string& key, bool defaultValue) {
        std::string keyStr = "\"" + key + "\"";
        size_t keyPos = json.find(keyStr);
        if (keyPos == std::string::npos) {
            return defaultValue;
        }
        
        size_t colonPos = json.find(':', keyPos);
        if (colonPos == std::string::npos) {
            return defaultValue;
        }
        
        size_t start = colonPos + 1;
        // Skip whitespace
        while (start < json.length() && std::isspace(json[start])) {
            start++;
        }
        
        if (start + 4 <= json.length() && json.substr(start, 4) == "true") {
            return true;
        } else if (start + 5 <= json.length() && json.substr(start, 5) == "false") {
            return false;
        }
        
        return defaultValue;
    }
    
    static int parseIntValue(const std::string& json, const std::string& key, int defaultValue) {
        std::string keyStr = "\"" + key + "\"";
        size_t keyPos = json.find(keyStr);
        if (keyPos == std::string::npos) {
            return defaultValue;
        }
        
        size_t colonPos = json.find(':', keyPos);
        if (colonPos == std::string::npos) {
            return defaultValue;
        }
        
        size_t start = colonPos + 1;
        // Skip whitespace
        while (start < json.length() && std::isspace(json[start])) {
            start++;
        }
        
        size_t end = json.find_first_of(",}\n\r", start);
        if (end == std::string::npos) {
            return defaultValue;
        }
        
        try {
            std::string valueStr = json.substr(start, end - start);
            // Trim trailing whitespace
            while (!valueStr.empty() && std::isspace(valueStr.back())) {
                valueStr.pop_back();
            }
            return std::stoi(valueStr);
        } catch (...) {
            return defaultValue;
        }
    }
    
    static float parseFloatValue(const std::string& json, const std::string& key, float defaultValue) {
        std::string keyStr = "\"" + key + "\"";
        size_t keyPos = json.find(keyStr);
        if (keyPos == std::string::npos) {
            return defaultValue;
        }
        
        size_t colonPos = json.find(':', keyPos);
        if (colonPos == std::string::npos) {
            return defaultValue;
        }
        
        size_t start = colonPos + 1;
        // Skip whitespace
        while (start < json.length() && std::isspace(json[start])) {
            start++;
        }
        
        size_t end = json.find_first_of(",}\n\r", start);
        if (end == std::string::npos) {
            return defaultValue;
        }
        
        try {
            std::string valueStr = json.substr(start, end - start);
            // Trim trailing whitespace
            while (!valueStr.empty() && std::isspace(valueStr.back())) {
                valueStr.pop_back();
            }
            return std::stof(valueStr);
        } catch (...) {
            return defaultValue;
        }
    }
    
    static std::vector<MockExerciseSegment> parseSegmentsArray(const std::string& json) {
        std::vector<MockExerciseSegment> segments;
        
        std::string keyStr = "\"segments\"";
        size_t keyPos = json.find(keyStr);
        if (keyPos == std::string::npos) {
            return segments;
        }
        
        size_t colonPos = json.find(':', keyPos);
        if (colonPos == std::string::npos) {
            return segments;
        }
        
        size_t start = colonPos + 1;
        // Skip whitespace
        while (start < json.length() && std::isspace(json[start])) {
            start++;
        }
        
        // Expect opening bracket
        if (start >= json.length() || json[start] != '[') {
            return segments;
        }
        
        start++; // Skip opening bracket
        
        // Find the matching closing bracket
        int braceCount = 0;
        size_t pos = start;
        size_t segmentsEnd = std::string::npos;
        
        while (pos < json.length()) {
            if (json[pos] == '[') {
                braceCount++;
            } else if (json[pos] == ']') {
                if (braceCount == 0) {
                    segmentsEnd = pos;
                    break;
                }
                braceCount--;
            }
            pos++;
        }
        
        if (segmentsEnd == std::string::npos) {
            return segments;
        }
        
        // Parse individual segment objects
        pos = start;
        while (pos < segmentsEnd) {
            // Skip whitespace and commas
            while (pos < segmentsEnd && (std::isspace(json[pos]) || json[pos] == ',')) {
                pos++;
            }
            
            if (pos >= segmentsEnd || json[pos] != '{') {
                break;
            }
            
            // Find the matching closing brace for this segment object
            size_t segmentStart = pos;
            int braceCount2 = 0;
            size_t segmentEnd = std::string::npos;
            
            while (pos < segmentsEnd) {
                if (json[pos] == '{') {
                    braceCount2++;
                } else if (json[pos] == '}') {
                    braceCount2--;
                    if (braceCount2 == 0) {
                        segmentEnd = pos + 1;
                        break;
                    }
                }
                pos++;
            }
            
            if (segmentEnd != std::string::npos) {
                std::string segmentJson = json.substr(segmentStart, segmentEnd - segmentStart);
                MockExerciseSegment segment = parseSegmentFromJSON(segmentJson);
                segments.push_back(segment);
                pos = segmentEnd;
            } else {
                break;
            }
        }
        
        return segments;
    }
    
    static MockExerciseSegment parseSegmentFromJSON(const std::string& segmentJson) {
        MockExerciseSegment segment;
        
        // Parse type
        String typeStr = parseStringValue(segmentJson, "type", "CONTINUOUS");
        // Type field has been removed
        
        // Parse all other fields
        segment.max_duration_ms = parseIntValue(segmentJson, "max_duration_ms", 30000);
        segment.audio_enabled = parseBoolValue(segmentJson, "audio_enabled", true);
        segment.sensitivity = parseFloatValue(segmentJson, "sensitivity", 1.0f);
        segment.dead_zone = parseStringValue(segmentJson, "dead_zone", "5.0");
        segment.latency_ms = parseIntValue(segmentJson, "latency_ms", 0);
        segment.sample_rate_hz = parseIntValue(segmentJson, "sample_rate_hz", 100);
        
        // Parse audio_mode
        String audioModeStr = parseStringValue(segmentJson, "audio_mode", "LINEAR");
        if (audioModeStr.str == "LINEAR") segment.audio_mode = MockAudioMapping::LINEAR;
        else if (audioModeStr.str == "CIRCULAR") segment.audio_mode = MockAudioMapping::CIRCULAR;
        else if (audioModeStr.str == "DEADZONE") segment.audio_mode = MockAudioMapping::DEADZONE;
        
        // Parse end_conditions array - object-based only
        segment.end_conditions = parseEndConditionsObjectsArray(segmentJson);
        
        return segment;
    }
    
    static std::vector<MockEndEvent> parseEndConditionsObjectsArray(const std::string& json) {
        std::vector<MockEndEvent> events;
        
        std::string keyStr = "\"end_conditions\"";
        size_t keyPos = json.find(keyStr);
        if (keyPos == std::string::npos) {
            return events;
        }
        
        size_t colonPos = json.find(':', keyPos);
        if (colonPos == std::string::npos) {
            return events;
        }
        
        size_t start = colonPos + 1;
        // Skip whitespace
        while (start < json.length() && std::isspace(json[start])) {
            start++;
        }
        
        // Expect opening bracket
        if (start >= json.length() || json[start] != '[') {
            return events;
        }
        
        start++; // Skip opening bracket
        
        // Find the matching closing bracket
        size_t pos = start;
        size_t eventsEnd = std::string::npos;
        int bracketCount = 0;
        
        while (pos < json.length()) {
            if (json[pos] == '[') {
                bracketCount++;
            } else if (json[pos] == ']') {
                if (bracketCount == 0) {
                    eventsEnd = pos;
                    break;
                }
                bracketCount--;
            }
            pos++;
        }
        
        if (eventsEnd == std::string::npos) {
            return events;
        }
        
        // Parse individual event objects
        pos = start;
        while (pos < eventsEnd) {
            // Skip whitespace and commas
            while (pos < eventsEnd && (std::isspace(json[pos]) || json[pos] == ',')) {
                pos++;
            }
            
            if (pos >= eventsEnd || json[pos] != '{') {
                // If we don't find an object, this might be string-based events
                return events; // Return empty to fall back to string parsing
            }
            
            // Find the matching closing brace for this event object
            size_t eventStart = pos;
            int braceCount = 0;
            size_t eventEnd = std::string::npos;
            
            while (pos < eventsEnd) {
                if (json[pos] == '{') {
                    braceCount++;
                } else if (json[pos] == '}') {
                    braceCount--;
                    if (braceCount == 0) {
                        eventEnd = pos + 1;
                        break;
                    }
                }
                pos++;
            }
            
            if (eventEnd != std::string::npos) {
                std::string eventJson = json.substr(eventStart, eventEnd - eventStart);
                MockEndEvent event;
                if (parseEndEventFromJSON(eventJson, event)) {
                    events.push_back(event);
                }
                pos = eventEnd;
            } else {
                break;
            }
        }
        
        return events;
    }
    
    static bool parseEndEventFromJSON(const std::string& eventJson, MockEndEvent& event) {
        // Parse type field
        String typeStr = parseStringValue(eventJson, "type", "");
        if (typeStr.str.empty()) {
            return false;
        }
        
        if (typeStr.str == "stability") {
            event.type = MockEndEventType::STABILITY;
            
            // Parse params object
            std::string paramsKey = "\"params\"";
            size_t paramsPos = eventJson.find(paramsKey);
            if (paramsPos == std::string::npos) {
                return false;
            }
            
            size_t colonPos = eventJson.find(':', paramsPos);
            if (colonPos == std::string::npos) {
                return false;
            }
            
            size_t start = colonPos + 1;
            while (start < eventJson.length() && std::isspace(eventJson[start])) {
                start++;
            }
            
            if (start >= eventJson.length() || eventJson[start] != '{') {
                return false;
            }
            
            // Find the matching closing brace for params
            size_t pos = start;
            int braceCount = 0;
            size_t paramsEnd = std::string::npos;
            
            while (pos < eventJson.length()) {
                if (eventJson[pos] == '{') {
                    braceCount++;
                } else if (eventJson[pos] == '}') {
                    braceCount--;
                    if (braceCount == 0) {
                        paramsEnd = pos + 1;
                        break;
                    }
                }
                pos++;
            }
            
            if (paramsEnd != std::string::npos) {
                std::string paramsJson = eventJson.substr(start, paramsEnd - start);
                event.params.stability.ema_tc_ms = parseIntValue(paramsJson, "ema_tc_ms", 0);
                event.params.stability.pitch_threshold_deg = parseFloatValue(paramsJson, "pitch_threshold_deg", 0.0f);
                event.params.stability.roll_threshold_deg = parseFloatValue(paramsJson, "roll_threshold_deg", 0.0f);
                return true;
            }
            
        } else if (typeStr.str == "jump_landing") {
            event.type = MockEndEventType::JUMP_LANDING;
            
            // Parse params object (similar logic as above)
            std::string paramsKey = "\"params\"";
            size_t paramsPos = eventJson.find(paramsKey);
            if (paramsPos == std::string::npos) {
                return false;
            }
            
            size_t colonPos = eventJson.find(':', paramsPos);
            if (colonPos == std::string::npos) {
                return false;
            }
            
            size_t start = colonPos + 1;
            while (start < eventJson.length() && std::isspace(eventJson[start])) {
                start++;
            }
            
            if (start >= eventJson.length() || eventJson[start] != '{') {
                return false;
            }
            
            // Find the matching closing brace for params
            size_t pos = start;
            int braceCount = 0;
            size_t paramsEnd = std::string::npos;
            
            while (pos < eventJson.length()) {
                if (eventJson[pos] == '{') {
                    braceCount++;
                } else if (eventJson[pos] == '}') {
                    braceCount--;
                    if (braceCount == 0) {
                        paramsEnd = pos + 1;
                        break;
                    }
                }
                pos++;
            }
            
            if (paramsEnd != std::string::npos) {
                std::string paramsJson = eventJson.substr(start, paramsEnd - start);
                event.params.jumpLanding.takeoffAccelThreshold = parseFloatValue(paramsJson, "takeoff_accel_threshold", 1.5f);
                event.params.jumpLanding.landingAccelThreshold = parseFloatValue(paramsJson, "landing_accel_threshold", 2.0f);
                event.params.jumpLanding.airborneMinTimeMs = parseIntValue(paramsJson, "airborne_min_time_ms", 200);
                return true;
            }
        }
        
        return false;
    }
    
    static std::vector<String> parseEndEventsArray(const std::string& json) {
        std::vector<String> events;
        
        std::string keyStr = "\"end_conditions\"";
        size_t keyPos = json.find(keyStr);
        if (keyPos == std::string::npos) {
            return events;
        }
        
        size_t colonPos = json.find(':', keyPos);
        if (colonPos == std::string::npos) {
            return events;
        }
        
        size_t start = colonPos + 1;
        // Skip whitespace
        while (start < json.length() && std::isspace(json[start])) {
            start++;
        }
        
        // Expect opening bracket
        if (start >= json.length() || json[start] != '[') {
            return events;
        }
        
        start++; // Skip opening bracket
        
        // Find the matching closing bracket
        size_t pos = start;
        size_t eventsEnd = std::string::npos;
        int bracketCount = 0;
        
        while (pos < json.length()) {
            if (json[pos] == '[') {
                bracketCount++;
            } else if (json[pos] == ']') {
                if (bracketCount == 0) {
                    eventsEnd = pos;
                    break;
                }
                bracketCount--;
            }
            pos++;
        }
        
        if (eventsEnd == std::string::npos) {
            return events;
        }
        
        // Parse individual string elements
        pos = start;
        while (pos < eventsEnd) {
            // Skip whitespace and commas
            while (pos < eventsEnd && (std::isspace(json[pos]) || json[pos] == ',')) {
                pos++;
            }
            
            if (pos >= eventsEnd || json[pos] != '"') {
                break;
            }
            
            // Find the closing quote
            size_t stringStart = pos + 1;
            size_t stringEnd = json.find('"', stringStart);
            
            if (stringEnd != std::string::npos && stringEnd < eventsEnd) {
                std::string event = json.substr(stringStart, stringEnd - stringStart);
                events.push_back(String(event));
                pos = stringEnd + 1;
            } else {
                break;
            }
        }
        
        return events;
    }
};

#endif // MOCK_EXERCISE_CONFIG_H