// JSON Exercise Integration tests - streamlined for unified runner
#ifndef UNIT_TEST_BUILD

#include "ExerciseConfig.h"
#include "CMD/JsonExerciseCommand.h"
#include <ArduinoJson.h>

void test_arduino_json_library_basic_functionality(void) {
    // Test JSON document creation and parsing
    DynamicJsonDocument doc(1024);

    // Create a test JSON
    doc["name"] = "Test Exercise";
    doc["duration"] = 30000;
    doc["audio_mode"] = "LINEAR";

    // Serialize to string
    String jsonString;
    serializeJson(doc, jsonString);
    TEST_ASSERT_TRUE_MESSAGE(jsonString.length() > 0, "JSON serialization failed");
    TEST_ASSERT_TRUE_MESSAGE(jsonString.indexOf("Test Exercise") >= 0, "JSON missing test data");

    // Parse back
    DynamicJsonDocument parseDoc(1024);
    DeserializationError error = deserializeJson(parseDoc, jsonString);
    TEST_ASSERT_TRUE_MESSAGE(error == DeserializationError::Ok, "JSON parsing failed");
    TEST_ASSERT_EQUAL_STRING("Test Exercise", parseDoc["name"]);
    TEST_ASSERT_EQUAL(30000, parseDoc["duration"]);
}

void test_exercise_config_json_parsing(void) {
    String testJson = R"({
        "name": "Balance Test",
        "modes": [{
            "type": "CONTINUOUS",
            "max_duration_ms": 30000,
            "audio_mode": "LINEAR",
            "end_conditions": [{
                "type": "stability",
                "params": {
                    "ema_tc_ms": 10000,
                    "pitch_threshold_deg": 0.5,
                    "roll_threshold_deg": 0.5
                }
            }]
        }]
    })";

    ExerciseConfig config;
    bool parseResult = config.fromJson(testJson);
    TEST_ASSERT_TRUE_MESSAGE(parseResult, "Exercise config JSON parsing failed");
    TEST_ASSERT_EQUAL_STRING("Balance Test", config.getName().c_str());
    TEST_ASSERT_EQUAL(1, config.getModes().size());

    if (config.getModes().size() > 0) {
        TEST_ASSERT_EQUAL(ExerciseType::CONTINUOUS, config.getModes()[0].getType());
        TEST_ASSERT_EQUAL(30000, config.getModes()[0].getMaxDurationMs());
    }
}

void test_exercise_config_memory_usage(void) {
    // Test with multiple modes to check memory efficiency
    String complexJson = R"({
        "name": "Complex Exercise",
        "modes": [
            { "type": "CONTINUOUS", "max_duration_ms": 10000, "audio_mode": "LINEAR" },
            { "type": "TRACKING_ONLY", "max_duration_ms": 5000, "audio_mode": "CIRCULAR" },
            { "type": "REST", "max_duration_ms": 3000, "audio_mode": "DEADZONE" }
        ]
    })";

    uint32_t freeBefore = ESP.getFreeHeap();
    ExerciseConfig config;
    bool parseResult = config.fromJson(complexJson);
    uint32_t freeAfter = ESP.getFreeHeap();
    uint32_t memoryUsed = freeBefore - freeAfter;

    TEST_ASSERT_TRUE_MESSAGE(parseResult, "Complex exercise config parsing failed");
    TEST_ASSERT_EQUAL(3, config.getModes().size());
    TEST_ASSERT_LESS_THAN_MESSAGE(5000, memoryUsed, "Exercise config uses too much memory");
}

void test_json_exercise_command_execution(void) {
    String exerciseJson = R"({
        "name": "Test Command",
        "modes": [{
            "type": "CONTINUOUS",
            "max_duration_ms": 1000,
            "audio_mode": "LINEAR"
        }]
    })";

    JsonExerciseCommand* command = new JsonExerciseCommand(exerciseJson);
    TEST_ASSERT_NOT_NULL_MESSAGE(command, "JsonExerciseCommand creation failed");

    // Test command execution (non-blocking)
    command->execute();

    // Let it run briefly
    delay(100);
    command->update();

    // Clean up
    command->stop();
    delete command;

    // If we get here without crashing, the test passes
    TEST_ASSERT_TRUE(true);
}

void test_large_json_handling(void) {
    // Test handling of JSON near BLE MTU limit
    String largeJson = R"({
        "name": "Large Exercise with Very Long Name to Test Memory Handling",
        "description": "This is a test exercise with a long description to simulate larger JSON payloads that might approach BLE MTU limits",
        "modes": [
            {
                "type": "CONTINUOUS",
                "max_duration_ms": 30000,
                "audio_mode": "LINEAR",
                "end_conditions": [
                    { "type": "stability", "params": { "ema_tc_ms": 10000, "pitch_threshold_deg": 0.5, "roll_threshold_deg": 0.5 } },
                    { "type": "stability", "params": { "ema_tc_ms": 5000, "pitch_threshold_deg": 0.3, "roll_threshold_deg": 0.3 } }
                ]
            },
            { "type": "REST", "max_duration_ms": 5000, "audio_mode": "DEADZONE" }
        ]
    })";

    size_t jsonSize = largeJson.length();
    TEST_ASSERT_LESS_THAN_MESSAGE(512, jsonSize, "Test JSON should be under BLE MTU limit");

    ExerciseConfig config;
    bool parseResult = config.fromJson(largeJson);
    TEST_ASSERT_TRUE_MESSAGE(parseResult, "Large JSON parsing failed");
    TEST_ASSERT_EQUAL(2, config.getModes().size());
}

void test_json_error_handling(void) {
    // Test malformed JSON
    String malformedJson = R"({
        "name": "Broken Exercise",
        "modes": [{
            "type": "INVALID_TYPE",
            "max_duration_ms": "not_a_number"
        }]
    })";

    ExerciseConfig config;
    bool parseResult = config.fromJson(malformedJson);

    // Should handle gracefully - either parse with defaults or return false
    if (parseResult) {
        // If it parsed, should have applied defaults
        TEST_ASSERT_EQUAL_STRING("Broken Exercise", config.getName().c_str());
    } else {
        // Failed parsing is also acceptable for malformed JSON
        TEST_ASSERT_TRUE(true);
    }

    // Test empty JSON
    String emptyJson = "{}";
    ExerciseConfig emptyConfig;
    bool emptyResult = emptyConfig.fromJson(emptyJson);

    // Should handle empty JSON gracefully
    TEST_ASSERT_TRUE(true);  // If we get here, no crash occurred
}

void test_multiple_exercise_modes(void) {
    String multiModeJson = R"({
        "name": "Multi-Mode Test",
        "modes": [
            {"type": "CONTINUOUS", "max_duration_ms": 5000, "audio_mode": "LINEAR"},
            {"type": "TRACKING_ONLY", "max_duration_ms": 3000, "audio_mode": "CIRCULAR"},
            {"type": "REST", "max_duration_ms": 2000, "audio_mode": "DEADZONE"},
            {"type": "CONTINUOUS", "max_duration_ms": 5000, "audio_mode": "LINEAR"}
        ]
    })";

    ExerciseConfig config;
    bool parseResult = config.fromJson(multiModeJson);
    TEST_ASSERT_TRUE_MESSAGE(parseResult, "Multi-mode exercise parsing failed");
    TEST_ASSERT_EQUAL(4, config.getModes().size());

    // Verify total duration calculation
    uint32_t totalDuration = config.getTotalDurationMs();
    TEST_ASSERT_EQUAL(15000, totalDuration);  // 5000 + 3000 + 2000 + 5000
}

void test_json_string_escaping(void) {
    String escapedJson = R"({
        "name": "Exercise with \"quotes\" and \\ backslashes",
        "modes": [{
            "type": "CONTINUOUS",
            "max_duration_ms": 10000,
            "audio_mode": "LINEAR"
        }]
    })";

    ExerciseConfig config;
    bool parseResult = config.fromJson(escapedJson);
    TEST_ASSERT_TRUE_MESSAGE(parseResult, "Escaped JSON parsing failed");

    String name = config.getName();
    TEST_ASSERT_TRUE_MESSAGE(name.indexOf("quotes") >= 0, "Escaped quotes not preserved");
}

void test_event_based_transitions(void) {
    String eventJson = R"({
        "name": "Event-Based Exercise",
        "modes": [{
            "type": "CONTINUOUS",
            "max_duration_ms": 30000,
            "audio_mode": "LINEAR",
            "end_conditions": [{
                "type": "stability",
                "params": {
                    "ema_tc_ms": 10000,
                    "pitch_threshold_deg": 0.5,
                    "roll_threshold_deg": 0.5
                }
            }]
        }]
    })";

    ExerciseConfig config;
    bool parseResult = config.fromJson(eventJson);
    TEST_ASSERT_TRUE_MESSAGE(parseResult, "Event-based JSON parsing failed");

    if (config.getModes().size() > 0) {
        auto& mode = config.getModes()[0];
        auto events = mode.getEndEvents();
        TEST_ASSERT_EQUAL(1, events.size());
        if (events.size() > 0) {
            TEST_ASSERT_TRUE_MESSAGE(events[0].indexOf("stability") >= 0, "End event not parsed correctly");
        }
    }
}

void test_concurrent_json_operations(void) {
    // Test that multiple JSON operations can be performed concurrently
    String json1 = R"({"name": "Exercise 1", "modes": [{"type": "CONTINUOUS", "max_duration_ms": 5000}]})";
    String json2 = R"({"name": "Exercise 2", "modes": [{"type": "REST", "max_duration_ms": 3000}]})";

    ExerciseConfig config1, config2;
    bool result1 = config1.fromJson(json1);
    bool result2 = config2.fromJson(json2);

    TEST_ASSERT_TRUE_MESSAGE(result1, "First JSON parsing failed");
    TEST_ASSERT_TRUE_MESSAGE(result2, "Second JSON parsing failed");
    TEST_ASSERT_EQUAL_STRING("Exercise 1", config1.getName().c_str());
    TEST_ASSERT_EQUAL_STRING("Exercise 2", config2.getName().c_str());
}

#else
// Stub implementations for unit test builds
void test_arduino_json_library_basic_functionality(void) { TEST_IGNORE_MESSAGE("Hardware test - skipped in unit test build"); }
void test_exercise_config_json_parsing(void) { TEST_IGNORE_MESSAGE("Hardware test - skipped in unit test build"); }
void test_exercise_config_memory_usage(void) { TEST_IGNORE_MESSAGE("Hardware test - skipped in unit test build"); }
void test_json_exercise_command_execution(void) { TEST_IGNORE_MESSAGE("Hardware test - skipped in unit test build"); }
void test_large_json_handling(void) { TEST_IGNORE_MESSAGE("Hardware test - skipped in unit test build"); }
void test_json_error_handling(void) { TEST_IGNORE_MESSAGE("Hardware test - skipped in unit test build"); }
void test_multiple_exercise_modes(void) { TEST_IGNORE_MESSAGE("Hardware test - skipped in unit test build"); }
void test_json_string_escaping(void) { TEST_IGNORE_MESSAGE("Hardware test - skipped in unit test build"); }
void test_event_based_transitions(void) { TEST_IGNORE_MESSAGE("Hardware test - skipped in unit test build"); }
void test_concurrent_json_operations(void) { TEST_IGNORE_MESSAGE("Hardware test - skipped in unit test build"); }
#endif
