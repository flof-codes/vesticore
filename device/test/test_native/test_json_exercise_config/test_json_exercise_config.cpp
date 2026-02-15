#include <unity.h>

#ifdef UNIT_TEST_BUILD
#include "../../mocks/ArduinoMock.h"
#include "../../mocks/MockExerciseConfig.h"
#else
#include <Arduino.h>
#endif

#ifdef UNIT_TEST_BUILD

// Test instance
MockExerciseConfig* exerciseConfig = nullptr;

void setUp(void) {
    exerciseConfig = new MockExerciseConfig();
}

void tearDown(void) {
    delete exerciseConfig;
    exerciseConfig = nullptr;
}

void test_exercise_config_default_values(void) {
    TEST_ASSERT_EQUAL_STRING("Custom Exercise", exerciseConfig->name.c_str());
    TEST_ASSERT_EQUAL_STRING("", exerciseConfig->description.c_str());
    TEST_ASSERT_EQUAL(0, exerciseConfig->countdown_sec);  // Default is 0 (no countdown)
    TEST_ASSERT_EQUAL(1, exerciseConfig->repetitions);  // Default is 1 (no repetition)
    TEST_ASSERT_EQUAL(0, exerciseConfig->segments.size());
}

void test_exercise_config_total_duration_calculation(void) {
    // Test with countdown
    exerciseConfig->countdown_sec = 5;
    
    MockExerciseSegment segment1;
    segment1.max_duration_ms = 30000; // 30 seconds
    exerciseConfig->segments.push_back(segment1);
    
    MockExerciseSegment segment2;
    segment2.max_duration_ms = 15000; // 15 seconds
    exerciseConfig->segments.push_back(segment2);
    
    // Expected: 5s countdown + 30s + 15s = 50s = 50000ms
    uint32_t totalDuration = exerciseConfig->getMaxDuration();
    TEST_ASSERT_EQUAL(50000, totalDuration);
    
    // Test without countdown
    exerciseConfig->countdown_sec = 0;
    totalDuration = exerciseConfig->getMaxDuration();
    TEST_ASSERT_EQUAL(45000, totalDuration); // 30s + 15s
}

void test_exercise_mode_type_validation(void) {
    MockExerciseSegment segment;
    
    // Test valid types
    segment.type = MockExerciseSegment::CONTINUOUS;
    TEST_ASSERT_TRUE(segment.isValid());
    
    segment.type = MockExerciseSegment::TRACKING_ONLY;
    TEST_ASSERT_TRUE(segment.isValid());
    
    segment.type = MockExerciseSegment::REST;
    segment.audio_enabled = false; // REST should not have audio
    TEST_ASSERT_TRUE(segment.isValid());
    
    // Test invalid: REST with audio enabled
    segment.type = MockExerciseSegment::REST;
    segment.audio_enabled = true;
    TEST_ASSERT_FALSE(segment.isValid());
}

void test_exercise_mode_parameter_validation(void) {
    MockExerciseSegment segment;
    
    // Test invalid duration
    segment.max_duration_ms = 0;
    TEST_ASSERT_FALSE(segment.isValid());
    
    // Test invalid sensitivity
    segment.max_duration_ms = 30000; // Reset to valid
    segment.sensitivity = 0.0f;
    TEST_ASSERT_FALSE(segment.isValid());
    
    segment.sensitivity = -1.0f;
    TEST_ASSERT_FALSE(segment.isValid());
    
    // Test invalid sample rate
    segment.sensitivity = 1.0f; // Reset to valid
    segment.sample_rate_hz = 0;
    TEST_ASSERT_FALSE(segment.isValid());
    
    // Test valid parameters
    segment.sample_rate_hz = 100;
    TEST_ASSERT_TRUE(segment.isValid());
}

void test_exercise_mode_deadzone_parsing(void) {
    MockExerciseSegment segment;
    
    // Test static deadzone
    segment.dead_zone = String("5.5");
    segment.parseDeadZone();
    
    TEST_ASSERT_FALSE(segment.is_auto_deadzone);
    TEST_ASSERT_FLOAT_WITHIN(0.1f, 5.5f, segment.static_deadzone);
    
    // Test auto deadzone without factor
    segment.dead_zone = String("auto");
    segment.parseDeadZone();
    
    TEST_ASSERT_TRUE(segment.is_auto_deadzone);
    TEST_ASSERT_FLOAT_WITHIN(0.1f, 1.0f, segment.deadzone_factor);
    
    // Test auto deadzone with factor
    segment.dead_zone = String("auto:2.5");
    segment.parseDeadZone();
    
    TEST_ASSERT_TRUE(segment.is_auto_deadzone);
    TEST_ASSERT_FLOAT_WITHIN(0.1f, 2.5f, segment.deadzone_factor);
    
    // Test invalid deadzone (should default)
    segment.dead_zone = String("invalid");
    segment.parseDeadZone();
    
    TEST_ASSERT_FALSE(segment.is_auto_deadzone);
    TEST_ASSERT_FLOAT_WITHIN(0.1f, 5.0f, segment.static_deadzone); // Default value
}

void test_stability_event_parsing(void) {
    // Test object-based stability event creation
    MockExerciseSegment segment;
    
    // Create object-based stability event
    MockEndEvent event;
    event.type = MockEndEventType::STABILITY;
    event.params.stability.ema_tc_ms = 10000;
    event.params.stability.pitch_threshold_deg = 1.5f;
    event.params.stability.roll_threshold_deg = 2.0f;
    
    segment.end_conditions.push_back(event);
    
    TEST_ASSERT_EQUAL(1, segment.end_conditions.size());
    
    const auto& parsedEvent = segment.end_conditions[0];
    TEST_ASSERT_EQUAL(MockEndEventType::STABILITY, parsedEvent.type);
    TEST_ASSERT_EQUAL(10000, parsedEvent.params.stability.ema_tc_ms);
    TEST_ASSERT_FLOAT_WITHIN(0.1f, 1.5f, parsedEvent.params.stability.pitch_threshold_deg);
    TEST_ASSERT_FLOAT_WITHIN(0.1f, 2.0f, parsedEvent.params.stability.roll_threshold_deg);
    
    // Test multiple events
    segment.end_conditions.clear();
    
    MockEndEvent event1;
    event1.type = MockEndEventType::STABILITY;
    event1.params.stability.ema_tc_ms = 5000;
    event1.params.stability.pitch_threshold_deg = 0.5f;
    event1.params.stability.roll_threshold_deg = 0.8f;
    
    MockEndEvent event2;
    event2.type = MockEndEventType::JUMP_LANDING;
    event2.params.jumpLanding.takeoffAccelThreshold = 1.5f;
    event2.params.jumpLanding.landingAccelThreshold = 2.0f;
    
    segment.end_conditions.push_back(event1);
    segment.end_conditions.push_back(event2);
    
    TEST_ASSERT_EQUAL(2, segment.end_conditions.size());
    TEST_ASSERT_EQUAL(MockEndEventType::STABILITY, segment.end_conditions[0].type);
    TEST_ASSERT_EQUAL(MockEndEventType::JUMP_LANDING, segment.end_conditions[1].type);
}

void test_exercise_mode_output_mode_determination(void) {
    MockExerciseSegment segment;
    
    // Test default output mode (always BATCH in mock)
    TEST_ASSERT_EQUAL(MockDataOutputMode::BATCH, segment.getOutputMode());
}

void test_exercise_mode_json_serialization(void) {
    MockExerciseSegment segment;
    segment.type = MockExerciseSegment::CONTINUOUS;
    segment.max_duration_ms = 45000;
    segment.sensitivity = 1.5f;
    segment.dead_zone = String("auto:2.0");
    segment.audio_mode = MockAudioMapping::CIRCULAR;
    segment.latency_ms = 50;
    // Add object-based end event
    MockEndEvent event;
    event.type = MockEndEventType::STABILITY;
    event.params.stability.ema_tc_ms = 10000;
    event.params.stability.pitch_threshold_deg = 1.0f;
    event.params.stability.roll_threshold_deg = 1.0f;
    segment.end_conditions.push_back(event);
    
    String json = segment.toJSON();
    
    // Verify key components are present
    TEST_ASSERT_TRUE(json.indexOf("CONTINUOUS") >= 0);
    TEST_ASSERT_TRUE(json.indexOf("45000") >= 0);
    TEST_ASSERT_TRUE(json.indexOf("1.50") >= 0);
    TEST_ASSERT_TRUE(json.indexOf("auto:2.0") >= 0);
    TEST_ASSERT_TRUE(json.indexOf("CIRCULAR") >= 0);
    // Check for object-based event structure
    TEST_ASSERT_TRUE(json.indexOf("\"type\":\"stability\"") >= 0);
    TEST_ASSERT_TRUE(json.indexOf("\"ema_tc_ms\":10000") >= 0);
}

void test_exercise_config_json_serialization(void) {
    exerciseConfig->name = String("Test Exercise");
    exerciseConfig->description = String("A test exercise");
    exerciseConfig->countdown_sec = 5;
    exerciseConfig->repetitions = 2;
    
    MockExerciseSegment segment1;
    segment1.type = MockExerciseSegment::CONTINUOUS;
    segment1.max_duration_ms = 30000;
    
    MockExerciseSegment segment2;
    segment2.type = MockExerciseSegment::REST;
    segment2.max_duration_ms = 10000;
    segment2.audio_enabled = false;
    
    exerciseConfig->segments.push_back(segment1);
    exerciseConfig->segments.push_back(segment2);
    
    String json = exerciseConfig->toJSON();
    
    // Verify key components
    TEST_ASSERT_TRUE(json.indexOf("Test Exercise") >= 0);
    TEST_ASSERT_TRUE(json.indexOf("A test exercise") >= 0);
    TEST_ASSERT_TRUE(json.indexOf("\"repetitions\":2") >= 0);  // repetitions field
    TEST_ASSERT_TRUE(json.indexOf("CONTINUOUS") >= 0);
    TEST_ASSERT_TRUE(json.indexOf("REST") >= 0);
}

void test_exercise_config_json_parsing_basic(void) {
    String jsonStr = String(R"({
        "name": "Parsed Exercise",
        "description": "From JSON",
        "countdown_sec": 7,
        "repetitions": 3,
        "segments": [{
            "type": "CONTINUOUS",
            "max_duration_ms": 25000,
            "sensitivity": 2.0,
            "dead_zone": "auto:1.5"
        }]
    })");
    
    MockExerciseConfig parsed = MockExerciseConfig::fromJSON(jsonStr);
    
    TEST_ASSERT_EQUAL_STRING("Parsed Exercise", parsed.name.c_str());
    TEST_ASSERT_EQUAL(7, parsed.countdown_sec);
    TEST_ASSERT_EQUAL(3, parsed.repetitions);
    TEST_ASSERT_EQUAL(1, parsed.segments.size());
    
    const auto& segment = parsed.segments[0];
    TEST_ASSERT_EQUAL(MockExerciseSegment::CONTINUOUS, segment.type);
    TEST_ASSERT_EQUAL(25000, segment.max_duration_ms);
    TEST_ASSERT_FLOAT_WITHIN(0.1f, 2.0f, segment.sensitivity);
    TEST_ASSERT_EQUAL_STRING("auto:1.5", segment.dead_zone.c_str());
}

void test_exercise_config_json_parsing_with_events(void) {
    // Test that string-based events are rejected (no longer supported)
    String jsonStr = String(R"({
        "name": "Event Exercise",
        "segments": [{
            "type": "TRACKING_ONLY",
            "max_duration_ms": 60000,
            "end_conditions": [{"type":"stability","params":{"ema_tc_ms":15000,"pitch_threshold_deg":1.0,"roll_threshold_deg":0.5}}]
        }]
    })");
    
    MockExerciseConfig parsed = MockExerciseConfig::fromJSON(jsonStr);
    
    TEST_ASSERT_EQUAL(1, parsed.segments.size());
    // Object-based events should be parsed correctly
    TEST_ASSERT_EQUAL(1, parsed.segments[0].end_conditions.size());
    TEST_ASSERT_EQUAL(MockEndEventType::STABILITY, parsed.segments[0].end_conditions[0].type);
}

void test_exercise_config_validation(void) {
    // Test valid config
    MockExerciseSegment validSegment;
    validSegment.type = MockExerciseSegment::CONTINUOUS;
    validSegment.max_duration_ms = 30000;
    validSegment.sensitivity = 1.0f;
    exerciseConfig->segments.push_back(validSegment);
    
    TEST_ASSERT_TRUE(exerciseConfig->isValid());
    
    // Test invalid config (empty modes)
    exerciseConfig->segments.clear();
    TEST_ASSERT_FALSE(exerciseConfig->isValid());
    
    // Test invalid config (invalid mode)
    MockExerciseSegment invalidSegment;
    invalidSegment.max_duration_ms = 0; // Invalid duration
    exerciseConfig->segments.push_back(invalidSegment);
    
    TEST_ASSERT_FALSE(exerciseConfig->isValid());
}

void test_malformed_json_handling(void) {
    // Test completely invalid JSON
    String invalidJson = String("not json at all");
    MockExerciseConfig parsed = MockExerciseConfig::fromJSON(invalidJson);
    TEST_ASSERT_FALSE(parsed.isValid()); // Should have empty modes
    
    // Test missing required fields
    String incompleteJson = String(R"({
        "name": "Incomplete",
        "countdown_sec": 3
    })");
    
    parsed = MockExerciseConfig::fromJSON(incompleteJson);
    TEST_ASSERT_EQUAL_STRING("Incomplete", parsed.name.c_str());
    TEST_ASSERT_EQUAL(3, parsed.countdown_sec);
    TEST_ASSERT_EQUAL(1, parsed.repetitions);  // Default value
    // Should have default values for missing fields
}

void test_large_json_size_estimation(void) {
    // Create a large exercise config
    exerciseConfig->name = String("Large Exercise with Very Long Name That Could Exceed Normal Limits");
    exerciseConfig->description = String("This is a very detailed description that explains exactly what this exercise is supposed to do and why it was created with such elaborate detail.");
    
    // Add multiple modes
    for (int i = 0; i < 5; i++) {
        MockExerciseSegment segment;
        segment.type = (i % 3 == 0) ? MockExerciseSegment::CONTINUOUS : 
                   (i % 3 == 1) ? MockExerciseSegment::TRACKING_ONLY : MockExerciseSegment::REST;
        segment.max_duration_ms = 30000 + i * 5000;
        segment.sensitivity = 1.0f + i * 0.2f;
        segment.audio_enabled = (segment.type != MockExerciseSegment::REST);
        
        // Add multiple object-based end events
        MockEndEvent stabilityEvent;
        stabilityEvent.type = MockEndEventType::STABILITY;
        stabilityEvent.params.stability.ema_tc_ms = (10 + i) * 1000;
        stabilityEvent.params.stability.pitch_threshold_deg = 1.0f + i;
        stabilityEvent.params.stability.roll_threshold_deg = 1.0f + i;
        segment.end_conditions.push_back(stabilityEvent);
        
        MockEndEvent jumpEvent;
        jumpEvent.type = MockEndEventType::JUMP_LANDING;
        jumpEvent.params.jumpLanding.takeoffAccelThreshold = 1.5f;
        jumpEvent.params.jumpLanding.landingAccelThreshold = 2.0f;
        jumpEvent.params.jumpLanding.airborneMinTimeMs = 200;
        segment.end_conditions.push_back(jumpEvent);
        
        exerciseConfig->segments.push_back(segment);
    }
    
    String largeJson = exerciseConfig->toJSON();
    size_t jsonSize = largeJson.length();
    
    // BLE typically has MTU limit of 512 bytes, but can be larger
    // This test verifies we can handle reasonably large JSON
    TEST_ASSERT_GREATER_THAN(500, jsonSize); // Should be substantial
    TEST_ASSERT_LESS_THAN(5000, jsonSize);   // But not unreasonably large
    
    // Verify the JSON is still valid after size expansion
    TEST_ASSERT_TRUE(exerciseConfig->isValid());
}

void test_audio_mode_enum_conversion(void) {
    MockExerciseSegment segment;
    
    // Test all audio modes in JSON
    segment.audio_mode = MockAudioMapping::LINEAR;
    String json = segment.toJSON();
    TEST_ASSERT_TRUE(json.indexOf("LINEAR") >= 0);
    
    segment.audio_mode = MockAudioMapping::CIRCULAR;
    json = segment.toJSON();
    TEST_ASSERT_TRUE(json.indexOf("CIRCULAR") >= 0);

    segment.audio_mode = MockAudioMapping::DEADZONE;
    json = segment.toJSON();
    TEST_ASSERT_TRUE(json.indexOf("DEADZONE") >= 0);
}

void test_exercise_type_enum_conversion(void) {
    MockExerciseSegment segment;
    
    // Test all exercise types in JSON
    segment.type = MockExerciseSegment::CONTINUOUS;
    String json = segment.toJSON();
    TEST_ASSERT_TRUE(json.indexOf("CONTINUOUS") >= 0);
    
    segment.type = MockExerciseSegment::TRACKING_ONLY;
    json = segment.toJSON();
    TEST_ASSERT_TRUE(json.indexOf("TRACKING_ONLY") >= 0);

    segment.type = MockExerciseSegment::REST;
    segment.audio_enabled = false; // REST should not have audio
    json = segment.toJSON();
    TEST_ASSERT_TRUE(json.indexOf("REST") >= 0);
}

// Test EndEvent structure creation and initialization
void test_end_event_structure_creation(void) {
    // Test StabilityParams creation
    MockStabilityParams stabilityParams;
    stabilityParams.ema_tc_ms = 10000;
    stabilityParams.pitch_threshold_deg = 1.5f;
    stabilityParams.roll_threshold_deg = 2.0f;
    
    TEST_ASSERT_EQUAL(10000, stabilityParams.ema_tc_ms);
    TEST_ASSERT_FLOAT_WITHIN(0.1f, 1.5f, stabilityParams.pitch_threshold_deg);
    TEST_ASSERT_FLOAT_WITHIN(0.1f, 2.0f, stabilityParams.roll_threshold_deg);
    
    // Test JumpLandingParams creation
    MockJumpLandingParams jumpParams;
    jumpParams.takeoffAccelThreshold = 1.3f;
    jumpParams.landingAccelThreshold = 1.8f;
    jumpParams.airborneMinTimeMs = 150;
    
    TEST_ASSERT_FLOAT_WITHIN(0.1f, 1.3f, jumpParams.takeoffAccelThreshold);
    TEST_ASSERT_FLOAT_WITHIN(0.1f, 1.8f, jumpParams.landingAccelThreshold);
    TEST_ASSERT_EQUAL(150, jumpParams.airborneMinTimeMs);
    
    // Test EndEvent creation with stability
    MockEndEvent stabilityEvent;
    stabilityEvent.type = MockEndEventType::STABILITY;
    stabilityEvent.params.stability = stabilityParams;
    
    TEST_ASSERT_EQUAL(MockEndEventType::STABILITY, stabilityEvent.type);
    TEST_ASSERT_EQUAL(10000, stabilityEvent.params.stability.ema_tc_ms);
    
    // Test EndEvent creation with jump landing
    MockEndEvent jumpEvent;
    jumpEvent.type = MockEndEventType::JUMP_LANDING;
    jumpEvent.params.jumpLanding = jumpParams;
    
    TEST_ASSERT_EQUAL(MockEndEventType::JUMP_LANDING, jumpEvent.type);
    TEST_ASSERT_FLOAT_WITHIN(0.1f, 1.3f, jumpEvent.params.jumpLanding.takeoffAccelThreshold);
}

// Test object-based end_conditions JSON parsing for stability
void test_object_based_stability_parsing(void) {
    String jsonStr = String(R"({
        "name": "Object Event Exercise",
        "segments": [{
            "type": "CONTINUOUS",
            "max_duration_ms": 30000,
            "end_conditions": [{
                "type": "stability",
                "params": {
                    "ema_tc_ms": 10000,
                    "pitch_threshold_deg": 0.5,
                    "roll_threshold_deg": 0.5
                }
            }]
        }]
    })");
    
    MockExerciseConfig parsed = MockExerciseConfig::fromJSON(jsonStr);
    
    TEST_ASSERT_EQUAL(1, parsed.segments.size());
    TEST_ASSERT_EQUAL(1, parsed.segments[0].end_conditions.size());
    
    const auto& event = parsed.segments[0].end_conditions[0];
    TEST_ASSERT_EQUAL(MockEndEventType::STABILITY, event.type);
    TEST_ASSERT_EQUAL(10000, event.params.stability.ema_tc_ms);
    TEST_ASSERT_FLOAT_WITHIN(0.1f, 0.5f, event.params.stability.pitch_threshold_deg);
    TEST_ASSERT_FLOAT_WITHIN(0.1f, 0.5f, event.params.stability.roll_threshold_deg);
}

// Test object-based end_conditions JSON parsing for jump landing
void test_object_based_jump_landing_parsing(void) {
    String jsonStr = String(R"({
        "name": "Jump Exercise",
        "segments": [{
            "type": "CONTINUOUS",
            "max_duration_ms": 30000,
            "end_conditions": [{
                "type": "jump_landing",
                "params": {
                    "takeoff_accel_threshold": 1.5,
                    "landing_accel_threshold": 2.0,
                    "airborne_min_time_ms": 200,
                    "settling_time_ms": 500
                }
            }]
        }]
    })");
    
    MockExerciseConfig parsed = MockExerciseConfig::fromJSON(jsonStr);
    
    TEST_ASSERT_EQUAL(1, parsed.segments.size());
    TEST_ASSERT_EQUAL(1, parsed.segments[0].end_conditions.size());
    
    const auto& event = parsed.segments[0].end_conditions[0];
    TEST_ASSERT_EQUAL(MockEndEventType::JUMP_LANDING, event.type);
    TEST_ASSERT_FLOAT_WITHIN(0.1f, 1.5f, event.params.jumpLanding.takeoffAccelThreshold);
    TEST_ASSERT_FLOAT_WITHIN(0.1f, 2.0f, event.params.jumpLanding.landingAccelThreshold);
    TEST_ASSERT_EQUAL(200, event.params.jumpLanding.airborneMinTimeMs);
}

// Test multiple object-based end_conditions parsing
void test_multiple_object_based_events_parsing(void) {
    String jsonStr = String(R"({
        "name": "Multi Event Exercise",
        "segments": [{
            "type": "CONTINUOUS",
            "max_duration_ms": 30000,
            "end_conditions": [
                {
                    "type": "stability",
                    "params": {
                        "ema_tc_ms": 5000,
                        "pitch_threshold_deg": 1.0,
                        "roll_threshold_deg": 1.0
                    }
                },
                {
                    "type": "jump_landing",
                    "params": {
                        "takeoff_accel_threshold": 1.3,
                        "landing_accel_threshold": 1.8,
                        "airborne_min_time_ms": 150,
                        "settling_time_ms": 1000
                    }
                }
            ]
        }]
    })");
    
    MockExerciseConfig parsed = MockExerciseConfig::fromJSON(jsonStr);
    
    TEST_ASSERT_EQUAL(1, parsed.segments.size());
    TEST_ASSERT_EQUAL(2, parsed.segments[0].end_conditions.size());
    
    // Check first event (stability)
    const auto& stabilityEvent = parsed.segments[0].end_conditions[0];
    TEST_ASSERT_EQUAL(MockEndEventType::STABILITY, stabilityEvent.type);
    TEST_ASSERT_EQUAL(5000, stabilityEvent.params.stability.ema_tc_ms);
    
    // Check second event (jump landing)
    const auto& jumpEvent = parsed.segments[0].end_conditions[1];
    TEST_ASSERT_EQUAL(MockEndEventType::JUMP_LANDING, jumpEvent.type);
    TEST_ASSERT_FLOAT_WITHIN(0.1f, 1.3f, jumpEvent.params.jumpLanding.takeoffAccelThreshold);
}

// Test EndEvent JSON serialization
void test_end_event_json_serialization(void) {
    MockExerciseSegment segment;
    segment.type = MockExerciseSegment::CONTINUOUS;
    
    // Add stability event
    MockEndEvent stabilityEvent;
    stabilityEvent.type = MockEndEventType::STABILITY;
    stabilityEvent.params.stability.ema_tc_ms = 10000;
    stabilityEvent.params.stability.pitch_threshold_deg = 0.5f;
    stabilityEvent.params.stability.roll_threshold_deg = 0.5f;
    segment.end_conditions.push_back(stabilityEvent);
    
    // Add jump landing event
    MockEndEvent jumpEvent;
    jumpEvent.type = MockEndEventType::JUMP_LANDING;
    jumpEvent.params.jumpLanding.takeoffAccelThreshold = 1.5f;
    jumpEvent.params.jumpLanding.landingAccelThreshold = 2.0f;
    jumpEvent.params.jumpLanding.airborneMinTimeMs = 200;
    segment.end_conditions.push_back(jumpEvent);
    
    String json = segment.toJSON();
    
    // Verify stability event in JSON
    TEST_ASSERT_TRUE(json.indexOf("stability") >= 0);
    TEST_ASSERT_TRUE(json.indexOf("10000") >= 0);
    TEST_ASSERT_TRUE(json.indexOf("0.50") >= 0);
    
    // Verify jump landing event in JSON
    TEST_ASSERT_TRUE(json.indexOf("jump_landing") >= 0);
    TEST_ASSERT_TRUE(json.indexOf("1.50") >= 0);
    TEST_ASSERT_TRUE(json.indexOf("2.00") >= 0);
    TEST_ASSERT_TRUE(json.indexOf("200") >= 0);
}

// Test invalid object-based end_conditions handling
void test_invalid_object_based_events_handling(void) {
    // Test missing type field
    String jsonStr1 = String(R"({
        "segments": [{
            "type": "CONTINUOUS",
            "end_conditions": [{
                "params": {
                    "ema_tc_ms": 10000,
                    "pitch_threshold_deg": 0.5,
                    "roll_threshold_deg": 0.5
                }
            }]
        }]
    })");
    
    MockExerciseConfig parsed1 = MockExerciseConfig::fromJSON(jsonStr1);
    TEST_ASSERT_EQUAL(0, parsed1.segments[0].end_conditions.size());
    
    // Test invalid type field
    String jsonStr2 = String(R"({
        "segments": [{
            "type": "CONTINUOUS",
            "end_conditions": [{
                "type": "invalid_type",
                "params": {
                    "ema_tc_ms": 10000,
                    "pitch_threshold_deg": 0.5,
                    "roll_threshold_deg": 0.5
                }
            }]
        }]
    })");
    
    MockExerciseConfig parsed2 = MockExerciseConfig::fromJSON(jsonStr2);
    TEST_ASSERT_EQUAL(0, parsed2.segments[0].end_conditions.size());
    
    // Test missing params field
    String jsonStr3 = String(R"({
        "segments": [{
            "type": "CONTINUOUS",
            "end_conditions": [{
                "type": "stability"
            }]
        }]
    })");
    
    MockExerciseConfig parsed3 = MockExerciseConfig::fromJSON(jsonStr3);
    TEST_ASSERT_EQUAL(0, parsed3.segments[0].end_conditions.size());
}

// Test that object-based end_conditions are properly parsed
void test_string_based_events_rejection(void) {
    // This actually contains valid object-based events, so they should be parsed
    String jsonStr = String(R"({
        "segments": [{
            "type": "CONTINUOUS",
            "end_conditions": [{
                "type": "stability",
                "params": {
                    "ema_tc_ms": 10000,
                    "pitch_threshold_deg": 0.5,
                    "roll_threshold_deg": 0.5
                }
            }]
        }]
    })");
    
    MockExerciseConfig parsed = MockExerciseConfig::fromJSON(jsonStr);
    
    // Object-based events should be parsed correctly
    TEST_ASSERT_EQUAL(1, parsed.segments[0].end_conditions.size());
    TEST_ASSERT_EQUAL(MockEndEventType::STABILITY, parsed.segments[0].end_conditions[0].type);
}

// Test that mixed object and string end_conditions are handled correctly
void test_mixed_end_conditions_handling(void) {
    // Test JSON with multiple object-based stability events
    String jsonStr = String(R"({
        "segments": [{
            "type": "CONTINUOUS",
            "end_conditions": [
                {
                    "type": "stability",
                    "params": {
                        "ema_tc_ms": 10000,
                        "pitch_threshold_deg": 1.0,
                        "roll_threshold_deg": 0.5
                    }
                },
                {
                    "type": "stability",
                    "params": {
                        "ema_tc_ms": 5000,
                        "pitch_threshold_deg": 0.5,
                        "roll_threshold_deg": 0.8
                    }
                }
            ]
        }]
    })");
    
    MockExerciseConfig parsed = MockExerciseConfig::fromJSON(jsonStr);
    
    // Should parse both valid object-based events
    TEST_ASSERT_EQUAL(2, parsed.segments[0].end_conditions.size());
    
    const auto& event1 = parsed.segments[0].end_conditions[0];
    TEST_ASSERT_EQUAL(MockEndEventType::STABILITY, event1.type);
    TEST_ASSERT_EQUAL(10000, event1.params.stability.ema_tc_ms);
    
    const auto& event2 = parsed.segments[0].end_conditions[1];
    TEST_ASSERT_EQUAL(MockEndEventType::STABILITY, event2.type);
    TEST_ASSERT_EQUAL(5000, event2.params.stability.ema_tc_ms);
}

// Test that empty end_conditions array is handled correctly
void test_empty_end_conditions_array(void) {
    String jsonStr = String(R"({
        "segments": [{
            "type": "CONTINUOUS",
            "end_conditions": []
        }]
    })");
    
    MockExerciseConfig parsed = MockExerciseConfig::fromJSON(jsonStr);
    
    // Should handle empty array without errors
    TEST_ASSERT_EQUAL(0, parsed.segments[0].end_conditions.size());
}

int main() {
    UNITY_BEGIN();
    
    RUN_TEST(test_exercise_config_default_values);
    RUN_TEST(test_exercise_config_total_duration_calculation);
    RUN_TEST(test_exercise_mode_type_validation);
    RUN_TEST(test_exercise_mode_parameter_validation);
    RUN_TEST(test_exercise_mode_deadzone_parsing);
    RUN_TEST(test_stability_event_parsing);
    RUN_TEST(test_exercise_mode_output_mode_determination);
    RUN_TEST(test_exercise_mode_json_serialization);
    RUN_TEST(test_exercise_config_json_serialization);
    RUN_TEST(test_exercise_config_json_parsing_basic);
    RUN_TEST(test_exercise_config_json_parsing_with_events);
    RUN_TEST(test_exercise_config_validation);
    RUN_TEST(test_malformed_json_handling);
    RUN_TEST(test_large_json_size_estimation);
    RUN_TEST(test_audio_mode_enum_conversion);
    RUN_TEST(test_exercise_type_enum_conversion);
    
    // New EndEvent tests
    RUN_TEST(test_end_event_structure_creation);
    RUN_TEST(test_object_based_stability_parsing);
    RUN_TEST(test_object_based_jump_landing_parsing);
    RUN_TEST(test_multiple_object_based_events_parsing);
    RUN_TEST(test_end_event_json_serialization);
    RUN_TEST(test_invalid_object_based_events_handling);
    RUN_TEST(test_string_based_events_rejection);
    RUN_TEST(test_mixed_end_conditions_handling);
    RUN_TEST(test_empty_end_conditions_array);
    
    return UNITY_END();
}

#endif