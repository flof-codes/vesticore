#include <unity.h>
#include <Arduino.h>

#ifndef UNIT_TEST_BUILD
// Only compile for embedded target

#include "ExerciseConfig.h"
#include "CMD/JsonExerciseCommand.h"
#include "TimingTracker.h"
#include <ArduinoJson.h>

// Test instances - none needed for this test suite

void setUp(void) {
    // No setup needed for JSON integration tests
}

void tearDown(void) {
    // No cleanup needed for JSON integration tests
}

void test_arduino_json_library_basic_functionality(void) {
    Serial.println("Testing ArduinoJson library basic functionality...");
    
    // Test JSON document creation and parsing
    DynamicJsonDocument doc(1024);
    
    // Create a test JSON
    doc["name"] = "Test Exercise";
    doc["countdown_sec"] = 5;
    doc["repetitions"] = 1;
    
    JsonArray modes = doc.createNestedArray("modes");
    JsonObject mode1 = modes.createNestedObject();
    mode1["max_duration_ms"] = 30000;
    mode1["audio_enabled"] = true;
    mode1["tactile_enabled"] = true;
    mode1["sensitivity"] = 1.5;
    mode1["audio_mode"] = "LINEAR";
    
    // Serialize to string
    String jsonString;
    serializeJson(doc, jsonString);
    
    Serial.printf("✓ Generated JSON: %s\n", jsonString.c_str());
    TEST_ASSERT_GREATER_THAN(50, jsonString.length());
    
    // Parse it back
    DynamicJsonDocument parseDoc(1024);
    DeserializationError error = deserializeJson(parseDoc, jsonString);
    
    TEST_ASSERT_EQUAL_MESSAGE(DeserializationError::Ok, error, "JSON parsing failed");
    
    // Verify parsed values
    TEST_ASSERT_EQUAL_STRING("Test Exercise", parseDoc["name"]);
    TEST_ASSERT_EQUAL(5, parseDoc["countdown_sec"]);
    TEST_ASSERT_EQUAL(1, parseDoc["repetitions"]);
    
    JsonArray parsedModes = parseDoc["modes"];
    TEST_ASSERT_EQUAL(1, parsedModes.size());
    
    JsonObject parsedMode = parsedModes[0];
    TEST_ASSERT_EQUAL_STRING("CONTINUOUS", parsedMode["type"]);
    TEST_ASSERT_EQUAL(30000, parsedMode["max_duration_ms"]);
    
    Serial.println("✓ ArduinoJson basic functionality verified");
}

void test_exercise_config_real_json_parsing(void) {
    Serial.println("Testing ExerciseConfig real JSON parsing...");
    
    // Test with a realistic exercise JSON
    String exerciseJson = R"({
        "name": "Balance Training",
        "description": "Progressive balance exercise",
        "countdown_sec": 3,
        "repetitions": 1,
        "modes": [
            {
                "max_duration_ms": 45000,
                "end_conditions": [{
                    "type": "stability",
                    "params": {
                        "ema_tc_ms": 10000,
                        "pitch_threshold_deg": 1.0,
                        "roll_threshold_deg": 1.0
                    }
                }],
                "audio_enabled": true,
                "sensitivity": 1.2,
                "dead_zone": "auto:2.0",
                "audio_mode": "CIRCULAR",
                "latency_ms": 25,
                "sample_rate_hz": 100
            },
            {
                "max_duration_ms": 15000,
                "audio_enabled": false
            },
            {
                "max_duration_ms": 30000,
                "audio_enabled": false,
                "tactile_enabled": false,
                "end_conditions": [{
                    "type": "stability",
                    "params": {
                        "ema_tc_ms": 15000,
                        "pitch_threshold_deg": 0.5,
                        "roll_threshold_deg": 0.5
                    }
                }]
            }
        ]
    })";
    
    Serial.printf("✓ JSON size: %zu bytes\n", exerciseJson.length());
    
    timingTracker->startTiming("json_parsing");
    ExerciseConfig config = ExerciseConfig::fromJSON(exerciseJson);
    timingTracker->endTiming("json_parsing");
    
    // Verify parsing results
    TEST_ASSERT_TRUE_MESSAGE(config.isValid(), "Parsed exercise config is invalid");
    TEST_ASSERT_EQUAL_STRING("Balance Training", config.name.c_str());
    TEST_ASSERT_EQUAL(3, config.countdown_sec);
    TEST_ASSERT_EQUAL(1, config.repetitions);
    TEST_ASSERT_EQUAL(3, config.modes.size());
    
    // Test first mode (formerly CONTINUOUS)
    const auto& mode1 = config.modes[0];
    TEST_ASSERT_EQUAL(45000, mode1.max_duration_ms);
    TEST_ASSERT_TRUE(mode1.audio_enabled);
    TEST_ASSERT_FLOAT_WITHIN(0.1f, 1.2f, mode1.sensitivity);
    TEST_ASSERT_EQUAL_STRING("auto:2.0", mode1.dead_zone.c_str());
    TEST_ASSERT_EQUAL(AudioMapping::CIRCULAR, mode1.audio_mode);
    TEST_ASSERT_EQUAL(25, mode1.latency_ms);
    TEST_ASSERT_EQUAL(1, mode1.end_conditions.size());
    
    // Test second mode (formerly REST)
    const auto& mode2 = config.modes[1];
    TEST_ASSERT_EQUAL(15000, mode2.max_duration_ms);
    TEST_ASSERT_FALSE(mode2.audio_enabled);
    
    // Test third mode (formerly TRACKING_ONLY)
    const auto& mode3 = config.modes[2];
    TEST_ASSERT_EQUAL(30000, mode3.max_duration_ms);
    TEST_ASSERT_EQUAL(2, mode3.end_conditions.size());
    
    Serial.println("✓ Complex JSON parsing successful");
}

void test_exercise_config_json_serialization_performance(void) {
    Serial.println("Testing JSON serialization performance...");
    
    // Create a complex exercise config
    ExerciseConfig config;
    config.name = "Performance Test Exercise";
    config.description = "Testing serialization and parsing performance with complex configuration";
    config.countdown_sec = 5;
    config.repetitions = 1;
    
    // Add multiple modes with various configurations
    for (int i = 0; i < 3; i++) {
        ExerciseMode mode;
        mode.max_duration_ms = 20000 + i * 10000;
        mode.audio_enabled = (i == 0);  // Only first mode has audio
        mode.tactile_enabled = (i == 0);  // Only first mode has tactile
        mode.sensitivity = 1.0f + i * 0.3f;
        mode.dead_zone = (i % 2 == 0) ? "5.0" : "auto:1.5";
        mode.audio_mode = (i == 0) ? AudioMapping::LINEAR : 
                         (i == 1) ? AudioMapping::CIRCULAR : AudioMapping::DEADZONE;
        mode.latency_ms = i * 25;
        mode.sample_rate_hz = 100;
        
        // Add end events
        // Create stability end event as JSON string
        String stabilityEvent = "{\"type\":\"stability\",\"params\":{\"ema_tc_ms\":" + String(10000 + i * 1000) + ",\"pitch_threshold_deg\":1." + String(i) + ",\"roll_threshold_deg\":1." + String(i) + "}}";
        mode.end_conditions.push_back(stabilityEvent);
        if (i > 0) {
            mode.end_conditions.push_back("user_stopped");
        }
        
        config.modes.push_back(mode);
    }
    
    // Test serialization performance
    timingTracker->startTiming("json_serialization");
    String serialized = config.toJSON();
    timingTracker->endTiming("json_serialization");
    
    Serial.printf("✓ Serialized JSON size: %zu bytes\n", serialized.length());
    
    // Test parsing performance
    timingTracker->startTiming("json_deserialization");
    ExerciseConfig parsed = ExerciseConfig::fromJSON(serialized);
    timingTracker->endTiming("json_deserialization");
    
    // Verify round-trip integrity
    TEST_ASSERT_TRUE_MESSAGE(parsed.isValid(), "Round-trip parsing failed");
    TEST_ASSERT_EQUAL_STRING(config.name.c_str(), parsed.name.c_str());
    TEST_ASSERT_EQUAL(config.modes.size(), parsed.modes.size());
    
    // Compare first mode in detail
    TEST_ASSERT_EQUAL(config.modes[0].max_duration_ms, parsed.modes[0].max_duration_ms);
    TEST_ASSERT_FLOAT_WITHIN(0.1f, config.modes[0].sensitivity, parsed.modes[0].sensitivity);
    
    Serial.println("✓ JSON serialization round-trip successful");
}

void test_json_memory_usage_on_esp32(void) {
    Serial.println("Testing JSON memory usage on ESP32...");
    
    size_t initialFreeHeap = ESP.getFreeHeap();
    Serial.printf("✓ Initial free heap: %zu bytes\n", initialFreeHeap);
    
    // Test with various JSON sizes
    const char* testJsons[] = {
        // Small JSON
        R"({"name":"Small","modes":[{"type":"CONTINUOUS","max_duration_ms":30000}]})",
        
        // Medium JSON
        R"({
            "name": "Medium Exercise",
            "countdown_sec": 3,
            "repetitions": 1,
            "modes": [
                {
                    "type": "CONTINUOUS",
                    "max_duration_ms": 45000,
                    "sensitivity": 1.5,
                    "audio_mode": "LINEAR",
                    "end_conditions": [{
                        "type": "stability",
                        "params": {
                            "ema_tc_ms": 10000,
                            "pitch_threshold_deg": 1.0,
                            "roll_threshold_deg": 1.0
                        }
                    }]
                },
                {
                    "type": "REST",
                    "max_duration_ms": 15000,
                    "audio_enabled": false
                }
            ]
        })",
        
        // Large JSON
        R"({
            "name": "Large Complex Exercise with Very Detailed Configuration",
            "description": "This is a comprehensive exercise designed to test the full capabilities of the vestibular training system with multiple modes and complex configurations",
            "countdown_sec": 5,
            "repetitions": 2,
            "modes": [
                {
                    "type": "CONTINUOUS",
                    "max_duration_ms": 60000,
                    "end_conditions": [{
                        "type": "stability",
                        "params": {
                            "ema_tc_ms": 15000,
                            "pitch_threshold_deg": 1.0,
                            "roll_threshold_deg": 1.0
                        }
                    }, {
                        "type": "stability",
                        "params": {
                            "ema_tc_ms": 20000,
                            "pitch_threshold_deg": 0.5,
                            "roll_threshold_deg": 0.5
                        }
                    }],
                    "audio_enabled": true,
                    "sensitivity": 1.8,
                    "dead_zone": "auto:2.5",
                    "audio_mode": "CIRCULAR",
                    "latency_ms": 50,
                    "collect_data": true,
                    "sample_rate_hz": 100
                },
                {
                    "type": "REST",
                    "max_duration_ms": 20000,
                    "audio_enabled": false,
                    "sample_rate_hz": 50
                },
                {
                    "type": "TRACKING_ONLY",
                    "max_duration_ms": 45000,
                    "end_conditions": [{
                        "type": "stability",
                        "params": {
                            "ema_tc_ms": 25000,
                            "pitch_threshold_deg": 0.8,
                            "roll_threshold_deg": 0.8
                        }
                    }],
                    "audio_enabled": false,
                    "sample_rate_hz": 100
                }
            ]
        })"
    };
    
    for (int i = 0; i < 3; i++) {
        String jsonStr = testJsons[i];
        size_t jsonSize = jsonStr.length();
        
        Serial.printf("  Testing JSON %d (size: %zu bytes)\n", i + 1, jsonSize);
        
        size_t beforeParsing = ESP.getFreeHeap();
        
        timingTracker->startTiming("parse_test_" + String(i));
        ExerciseConfig config = ExerciseConfig::fromJSON(jsonStr);
        timingTracker->endTiming("parse_test_" + String(i));
        
        size_t afterParsing = ESP.getFreeHeap();
        size_t usedMemory = beforeParsing - afterParsing;
        
        Serial.printf("    Memory used: %zu bytes\n", usedMemory);
        Serial.printf("    Valid config: %s\n", config.isValid() ? "Yes" : "No");
        
        TEST_ASSERT_TRUE_MESSAGE(config.isValid(), "JSON parsing produced invalid config");
        
        // Memory usage should be reasonable
        TEST_ASSERT_LESS_THAN_MESSAGE(jsonSize * 3, usedMemory, "Memory usage too high");
        
        // Force cleanup and check for memory leaks
        config = ExerciseConfig(); // Clear the config
        delay(10); // Allow garbage collection
        
        size_t afterCleanup = ESP.getFreeHeap();
        int32_t memoryDrift = (int32_t)afterCleanup - (int32_t)beforeParsing;
        
        Serial.printf("    Memory drift: %d bytes\n", memoryDrift);
        
        // Allow small drift but catch major leaks
        TEST_ASSERT_GREATER_THAN_MESSAGE(-1000, memoryDrift, "Significant memory leak detected");
    }
    
    size_t finalFreeHeap = ESP.getFreeHeap();
    Serial.printf("✓ Final free heap: %zu bytes\n", finalFreeHeap);
    
    int32_t totalDrift = (int32_t)finalFreeHeap - (int32_t)initialFreeHeap;
    Serial.printf("✓ Total memory drift: %d bytes\n", totalDrift);
    
    // Overall memory should be stable
    TEST_ASSERT_GREATER_THAN_MESSAGE(-2000, totalDrift, "Overall memory leak detected");
}

void test_malformed_json_error_handling(void) {
    Serial.println("Testing malformed JSON error handling...");
    
    const char* malformedJsons[] = {
        "not json at all",
        "{incomplete json",
        R"({"name": "test", "modes": [})",  // Invalid array
        R"({"name": 12345, "modes": []})",  // Wrong type for name
        R"({"modes": [{"type": "INVALID_TYPE"}]})",  // Invalid enum
        R"({"modes": [{"max_duration_ms": -1000}]})"  // Invalid duration
    };
    
    for (int i = 0; i < 6; i++) {
        String malformedJson = malformedJsons[i];
        
        Serial.printf("  Testing malformed JSON %d: %.50s...\n", i + 1, malformedJson.c_str());
        
        size_t beforeParsing = ESP.getFreeHeap();
        
        ExerciseConfig config = ExerciseConfig::fromJSON(malformedJson);
        
        size_t afterParsing = ESP.getFreeHeap();
        
        // Should handle errors gracefully without crashing
        Serial.printf("    Valid: %s, Modes: %zu\n", 
                     config.isValid() ? "Yes" : "No", config.modes.size());
        
        // Memory should not leak even with parsing errors
        int32_t memoryChange = (int32_t)beforeParsing - (int32_t)afterParsing;
        TEST_ASSERT_LESS_THAN_MESSAGE(1000, memoryChange, "Memory leak during error handling");
    }
    
    Serial.println("✓ Malformed JSON handled gracefully");
}

void test_json_exercise_command_integration(void) {
    Serial.println("Testing JsonExerciseCommand integration...");
    
    JsonExerciseCommand* jsonCommand = new JsonExerciseCommand();
    
    // Test with valid JSON
    String validJson = R"({
        "name": "Command Test Exercise",
        "countdown_sec": 0,
        "modes": [{
            "type": "CONTINUOUS",
            "max_duration_ms": 15000,
            "sensitivity": 1.0,
            "audio_mode": "LINEAR"
        }]
    })";
    
    bool setResult = jsonCommand->setExerciseFromJSON(validJson);
    TEST_ASSERT_TRUE_MESSAGE(setResult, "Failed to set valid JSON exercise");
    
    // Verify parsed config
    const ExerciseConfig& config = jsonCommand->getConfig();
    TEST_ASSERT_TRUE_MESSAGE(config.isValid(), "Parsed config is invalid");
    TEST_ASSERT_EQUAL_STRING("Command Test Exercise", config.name.c_str());
    TEST_ASSERT_EQUAL(0, config.countdown_sec);  // No countdown
    TEST_ASSERT_EQUAL(1, config.modes.size());
    
    // Test with invalid JSON
    String invalidJson = "not valid json";
    bool invalidResult = jsonCommand->setExerciseFromJSON(invalidJson);
    TEST_ASSERT_FALSE_MESSAGE(invalidResult, "Should reject invalid JSON");
    
    String lastError = jsonCommand->getLastError();
    TEST_ASSERT_GREATER_THAN_MESSAGE(0, lastError.length(), "Should provide error message");
    
    Serial.printf("✓ Error message: %s\n", lastError.c_str());
    
    delete jsonCommand;
    Serial.println("✓ JsonExerciseCommand integration successful");
}

void test_large_json_chunking_simulation(void) {
    Serial.println("Testing large JSON that would require BLE chunking...");
    
    // Create a JSON that exceeds typical BLE MTU (512 bytes)
    ExerciseConfig largeConfig;
    largeConfig.name = "Large Multi-Mode Exercise for Comprehensive Vestibular Training";
    largeConfig.description = "This exercise contains multiple modes with detailed configurations designed to thoroughly test the vestibular system across various challenging scenarios including continuous feedback, rest periods, and tracking-only phases with complex end conditions.";
    
    // Add many modes to increase size
    for (int i = 0; i < 6; i++) {
        ExerciseMode mode;
        mode.type = (ExerciseMode::Type)(i % 3); // Rotate through types
        mode.max_duration_ms = 30000 + i * 5000;
        mode.audio_enabled = (mode.type != ExerciseMode::REST);
        mode.sensitivity = 1.0f + i * 0.2f;
        mode.dead_zone = (i % 2 == 0) ? ("5." + String(i)) : ("auto:1." + String(i));
        mode.audio_mode = (AudioMapping)(i % 3);
        mode.latency_ms = i * 20;
        mode.sample_rate_hz = 100;
        
        // Add multiple end events to increase JSON size
        // Create first stability end event as JSON string
        String stabilityEvent1 = "{\"type\":\"stability\",\"params\":{\"ema_tc_ms\":" + String(10000 + i * 1000) + ",\"pitch_threshold_deg\":1." + String(i) + ",\"roll_threshold_deg\":1." + String(i + 1) + "}}";
        mode.end_conditions.push_back(stabilityEvent1);
        // Create second stability end event as JSON string
        String stabilityEvent2 = "{\"type\":\"stability\",\"params\":{\"ema_tc_ms\":" + String(15000 + i * 1000) + ",\"pitch_threshold_deg\":0." + String(i + 2) + ",\"roll_threshold_deg\":0." + String(i + 3) + "}}";
        mode.end_conditions.push_back(stabilityEvent2);
        mode.end_conditions.push_back("user_stopped");
        mode.end_conditions.push_back("time_limit_reached");
        
        largeConfig.modes.push_back(mode);
    }
    
    String largeJson = largeConfig.toJSON();
    size_t jsonSize = largeJson.length();
    
    Serial.printf("✓ Large JSON size: %zu bytes\n", jsonSize);
    TEST_ASSERT_GREATER_THAN_MESSAGE(512, jsonSize, "JSON should exceed BLE MTU for chunking test");
    
    // Simulate chunking (in real BLE, this would be handled by the BLE stack)
    const size_t chunkSize = 512;
    size_t totalChunks = (jsonSize + chunkSize - 1) / chunkSize;
    
    Serial.printf("✓ Would require %zu chunks for BLE transmission\n", totalChunks);
    
    // Reassemble chunks (simulating BLE reception)
    String reassembled = "";
    for (size_t i = 0; i < totalChunks; i++) {
        size_t start = i * chunkSize;
        size_t length = min(chunkSize, jsonSize - start);
        String chunk = largeJson.substring(start, start + length);
        reassembled += chunk;
        
        Serial.printf("  Chunk %zu: %zu bytes\n", i + 1, chunk.length());
    }
    
    // Verify reassembly
    TEST_ASSERT_EQUAL_MESSAGE(jsonSize, reassembled.length(), "Chunk reassembly size mismatch");
    TEST_ASSERT_TRUE_MESSAGE(reassembled.equals(largeJson), "Chunk reassembly content mismatch");
    
    // Parse reassembled JSON
    timingTracker->startTiming("large_json_parsing");
    ExerciseConfig parsedLarge = ExerciseConfig::fromJSON(reassembled);
    timingTracker->endTiming("large_json_parsing");
    
    TEST_ASSERT_TRUE_MESSAGE(parsedLarge.isValid(), "Large JSON parsing failed");
    TEST_ASSERT_EQUAL(largeConfig.modes.size(), parsedLarge.modes.size());
    
    Serial.println("✓ Large JSON chunking simulation successful");
}

void setup() {
    Serial.begin(921600);
    while (!Serial) {
        delay(10);
    }
    
    delay(2000); // Wait for serial connection
    
    Serial.println("=== JSON Exercise Integration Tests ===");
    
    UNITY_BEGIN();
    
    RUN_TEST(test_arduino_json_library_basic_functionality);
    RUN_TEST(test_exercise_config_real_json_parsing);
    RUN_TEST(test_exercise_config_json_serialization_performance);
    RUN_TEST(test_json_memory_usage_on_esp32);
    RUN_TEST(test_malformed_json_error_handling);
    RUN_TEST(test_json_exercise_command_integration);
    RUN_TEST(test_large_json_chunking_simulation);
    
    UNITY_END();
}

void loop() {
    // Tests run once in setup()
    delay(1000);
}

#else
// Native build - skip embedded tests
void setup() {
    Serial.println("JSON exercise integration tests skipped - native build");
}

void loop() {
    delay(1000);
}

#endif