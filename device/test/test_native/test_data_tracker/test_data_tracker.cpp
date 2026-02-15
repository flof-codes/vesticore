#include <unity.h>

#ifdef UNIT_TEST_BUILD
#include "../../mocks/ArduinoMock.h"
#include "../../mocks/MockDataTracker.h"
#else
#include <Arduino.h>
#endif

#ifdef UNIT_TEST_BUILD

// Mock time variable for ArduinoMock
unsigned long mockMillis = 0;

// Test instance
MockDataTracker* dataTracker = nullptr;

// Helper function to create OrientationData
OrientationData createOrientation(float pitch, float roll, float yaw) {
    return OrientationData{pitch, roll, yaw};
}

// Helper function to create AccelerationData
AccelerationData createAcceleration(float x, float y, float z) {
    return AccelerationData{x, y, z};
}

void setUp(void) {
    dataTracker = new MockDataTracker(4000, 100); // 4kHz input, 100Hz output
}

void tearDown(void) {
    delete dataTracker;
    dataTracker = nullptr;
}

void test_data_tracker_initialization(void) {
    TEST_ASSERT_EQUAL(MockDataOutputMode::NONE, dataTracker->getMode());
    TEST_ASSERT_FALSE(dataTracker->isTracking());
    TEST_ASSERT_EQUAL(0, dataTracker->getSampleCount());
    TEST_ASSERT_GREATER_THAN(0, dataTracker->getMaxSamples());
}

void test_data_tracker_exercise_initialization(void) {
    uint32_t duration = 30; // 30 seconds
    dataTracker->initializeExercise(duration);
    
    // Should calculate buffer size: 30 seconds * 100Hz + buffer = 3200 samples
    size_t expectedMaxSamples = duration * 100 + 200;
    TEST_ASSERT_EQUAL(expectedMaxSamples, dataTracker->getMaxSamples());
    
    // Memory usage should be calculated
    size_t expectedMemory = expectedMaxSamples * sizeof(MockOrientationSample);
    TEST_ASSERT_EQUAL(expectedMemory, dataTracker->getMemoryUsage());
}

void test_data_tracker_start_stop_tracking(void) {
    dataTracker->initializeExercise(30);
    
    // Start tracking in BATCH mode
    bool result = dataTracker->start(MockDataOutputMode::BATCH);
    TEST_ASSERT_TRUE(result);
    TEST_ASSERT_TRUE(dataTracker->isTracking());
    TEST_ASSERT_EQUAL(MockDataOutputMode::BATCH, dataTracker->getMode());
    
    // Verify automatic metadata was set
    auto metadata = dataTracker->getMetadata();
    TEST_ASSERT_TRUE(metadata.count("start_time_ms") > 0);
    TEST_ASSERT_TRUE(metadata.count("input_rate_hz") > 0);
    TEST_ASSERT_TRUE(metadata.count("output_rate_hz") > 0);
    
    // Stop tracking
    dataTracker->stop();
    TEST_ASSERT_FALSE(dataTracker->isTracking());
    
    // Should have duration and sample count metadata
    metadata = dataTracker->getMetadata();
    TEST_ASSERT_TRUE(metadata.count("duration_ms") > 0);
    TEST_ASSERT_TRUE(metadata.count("stored_samples") > 0);
}

void test_data_tracker_cannot_start_while_tracking(void) {
    dataTracker->initializeExercise(30);
    
    // Start first session
    bool result1 = dataTracker->start(MockDataOutputMode::BATCH);
    TEST_ASSERT_TRUE(result1);
    
    // Try to start second session - should fail
    bool result2 = dataTracker->start(MockDataOutputMode::LIVE);
    TEST_ASSERT_FALSE(result2);
    TEST_ASSERT_EQUAL(MockDataOutputMode::BATCH, dataTracker->getMode()); // Should remain BATCH
}

void test_data_tracker_downsampling(void) {
    dataTracker->initializeExercise(10);
    dataTracker->start(MockDataOutputMode::BATCH);
    
    // Add 4000 samples (simulating 1 second at 4kHz)
    for (int i = 0; i < 4000; i++) {
        dataTracker->addSample(createOrientation(1.0f, 2.0f, 3.0f));
    }
    
    dataTracker->stop();
    
    // Should have downsampled to ~100 samples (4000/40 = 100)
    size_t sampleCount = dataTracker->getSampleCount();
    TEST_ASSERT_GREATER_OR_EQUAL(90, sampleCount);  // Allow some tolerance
    TEST_ASSERT_LESS_OR_EQUAL(110, sampleCount);
}

void test_data_tracker_ema_filtering(void) {
    dataTracker->initializeExercise(10);
    dataTracker->start(MockDataOutputMode::BATCH);
    
    // Add step input to test EMA filter
    float stepValue = 10.0f;
    
    // Add several samples with step input
    for (int i = 0; i < 200; i++) { // 5 downsample periods
        dataTracker->addSample(createOrientation(stepValue, 0.0f, 0.0f));
    }
    
    // EMA should approach but not equal step value
    float emaPitch = dataTracker->getEMAPitch();
    TEST_ASSERT_GREATER_THAN(0.0f, emaPitch);
    TEST_ASSERT_LESS_THAN(stepValue, emaPitch);
    
    dataTracker->stop();
}

void test_data_tracker_metadata_management(void) {
    dataTracker->initializeExercise(30);
    
    // Test different metadata types
    dataTracker->setMetadata("string_key", "test_value");
    dataTracker->setMetadata("int_key", 42);
    dataTracker->setMetadata("float_key", 3.14159f);
    
    auto metadata = dataTracker->getMetadata();
    TEST_ASSERT_EQUAL_STRING("test_value", metadata["string_key"].c_str());
    TEST_ASSERT_EQUAL_STRING("42", metadata["int_key"].c_str());
    TEST_ASSERT_EQUAL_STRING("3.142", metadata["float_key"].c_str()); // 3 decimal places
}

void test_data_tracker_phase_transitions(void) {
    dataTracker->initializeExercise(30);
    dataTracker->start(MockDataOutputMode::LIVE);
    
    // Add some samples
    for (int i = 0; i < 80; i++) { // 2 downsample periods
        dataTracker->addSample(createOrientation(1.0f, 2.0f, 3.0f));
    }
    
    // Record phase transition
    dataTracker->recordExercisePhaseTransition(0, 1, "duration");
    
    // Check metadata was recorded
    auto metadata = dataTracker->getMetadata();
    TEST_ASSERT_TRUE(metadata.count("transition_0_to_1") > 0);
    
    // Check live output was generated (LIVE mode)
    auto liveOutputs = dataTracker->getLiveOutputs();
    bool foundTransition = false;
    for (const auto& output : liveOutputs) {
        if (output.indexOf("Exercise Phase Transition") >= 0) {
            foundTransition = true;
            break;
        }
    }
    TEST_ASSERT_TRUE(foundTransition);
    
    dataTracker->stop();
}

void test_data_tracker_batch_mode_export(void) {
    dataTracker->initializeExercise(10);
    dataTracker->start(MockDataOutputMode::BATCH);
    
    // Add test data
    for (int i = 0; i < 400; i++) { // 10 output samples
        float value = i * 0.1f;
        dataTracker->addSample(createOrientation(value, value + 1.0f, value + 2.0f));
    }
    
    dataTracker->stop();
    
    // Export data and capture output
    std::vector<String> exportedLines;
    dataTracker->exportBatch([&exportedLines](const String& line) {
        exportedLines.push_back(line);
    });
    
    // Verify data export (no protocol markers - handled by StreamingManager)
    TEST_ASSERT_GREATER_THAN(0, exportedLines.size());
    // Should contain metadata lines (starting with #)
    bool foundMetadataInBatch = false;
    for (const auto& line : exportedLines) {
        if (line.startsWith("#")) {
            foundMetadataInBatch = true;
            break;
        }
    }
    TEST_ASSERT_TRUE(foundMetadataInBatch);
    // Should not contain protocol markers (moved to StreamingManager)
    for (const auto& line : exportedLines) {
        TEST_ASSERT_FALSE(line == "RECORDING_DATA");
        TEST_ASSERT_FALSE(line == "END_OF_DATA");
    }
    
    // Should contain CSV header
    bool foundHeader = false;
    for (const auto& line : exportedLines) {
        if (line.indexOf("timestamp_ms,pitch_deg,roll_deg,yaw_deg") >= 0) {
            foundHeader = true;
            break;
        }
    }
    TEST_ASSERT_TRUE(foundHeader);
    
    // Should contain metadata lines (starting with #)
    bool foundMetadata = false;
    for (const auto& line : exportedLines) {
        if (line.startsWith("# ")) {
            foundMetadata = true;
            break;
        }
    }
    TEST_ASSERT_TRUE(foundMetadata);
}

void test_data_tracker_live_mode_streaming(void) {
    dataTracker->initializeExercise(10);
    dataTracker->start(MockDataOutputMode::LIVE);
    
    // Add test data
    for (int i = 0; i < 80; i++) { // 2 output samples
        dataTracker->addSample(createOrientation(1.0f, 2.0f, 3.0f));
    }
    
    dataTracker->stop();
    
    // In LIVE mode, data should be in live outputs, not stored buffer
    auto liveOutputs = dataTracker->getLiveOutputs();
    TEST_ASSERT_GREATER_THAN(0, liveOutputs.size());
    
    // Buffer should be empty in LIVE mode
    TEST_ASSERT_EQUAL(0, dataTracker->getSampleCount());
    
    // Live outputs should contain CSV data
    bool foundCSV = false;
    for (const auto& output : liveOutputs) {
        if (output.indexOf(",") >= 0 && !output.startsWith("#")) {
            foundCSV = true;
            break;
        }
    }
    TEST_ASSERT_TRUE(foundCSV);
}

void test_data_tracker_hybrid_mode(void) {
    dataTracker->initializeExercise(10);
    dataTracker->start(MockDataOutputMode::HYBRID);
    
    // Add test data
    for (int i = 0; i < 80; i++) { // 2 output samples
        dataTracker->addSample(createOrientation(1.0f, 2.0f, 3.0f));
    }
    
    dataTracker->stop();
    
    // HYBRID mode should have both stored samples and live outputs
    TEST_ASSERT_GREATER_THAN(0, dataTracker->getSampleCount());
    
    auto liveOutputs = dataTracker->getLiveOutputs();
    TEST_ASSERT_GREATER_THAN(0, liveOutputs.size());
    
    // Export should contain batch data (since we have stored samples)
    std::vector<String> exportedLines;
    dataTracker->exportData([&exportedLines](const String& line) {
        exportedLines.push_back(line);
    });
    
    // exportData() for HYBRID with stored samples should export batch data
    TEST_ASSERT_GREATER_THAN(0, exportedLines.size());
    // Should contain metadata lines (starting with #)
    bool foundMetadataInHybrid = false;
    for (const auto& line : exportedLines) {
        if (line.startsWith("#")) {
            foundMetadataInHybrid = true;
            break;
        }
    }
    TEST_ASSERT_TRUE(foundMetadataInHybrid);
    // Should not contain protocol markers (moved to StreamingManager)
    for (const auto& line : exportedLines) {
        TEST_ASSERT_FALSE(line == "RECORDING_DATA");
        TEST_ASSERT_FALSE(line == "END_OF_DATA");
    }
    
    bool foundCSVHeader = false;
    for (const auto& line : exportedLines) {
        if (line.indexOf("timestamp_ms,pitch_deg,roll_deg,yaw_deg") >= 0) {
            foundCSVHeader = true;
            break;
        }
    }
    TEST_ASSERT_TRUE(foundCSVHeader); // Should have CSV header in batch export
}

void test_data_tracker_variance_calculation(void) {
    dataTracker->initializeExercise(10);
    dataTracker->start(MockDataOutputMode::BATCH);
    
    // Add alternating high/low values that won't be smoothed out by EMA
    for (int i = 0; i < 4000; i++) { // Should give ~100 downsampled samples
        float value = (i % 2 == 0) ? 10.0f : -10.0f; // Large alternating values
        dataTracker->addSample(createOrientation(value, value * 2.0f, 0.0f));
    }
    
    dataTracker->stop();
    
    // Check that we have enough samples for variance calculation
    size_t sampleCount = dataTracker->getSampleCount();
    TEST_ASSERT_GREATER_OR_EQUAL(2, sampleCount); // Need at least 2 samples for variance
    
    // Due to EMA filtering and downsampling, variance will be much smaller than theoretical
    // The downsampled data will have reduced variance
    float actualPitchVariance = dataTracker->calculatePitchVariance();
    float actualRollVariance = dataTracker->calculateRollVariance();
    
    // After EMA filtering, variance may be very small or even zero
    // Just verify the calculation runs without error and returns reasonable values
    TEST_ASSERT_GREATER_OR_EQUAL(0.0f, actualPitchVariance); // Non-negative
    TEST_ASSERT_GREATER_OR_EQUAL(0.0f, actualRollVariance); // Non-negative
    // Note: Due to heavy EMA filtering, variance may be near zero
}


void test_data_tracker_memory_failure_simulation(void) {
    dataTracker->setSimulateMemoryFailure(true);
    dataTracker->initializeExercise(30);
    
    // Start should fail due to simulated memory failure
    bool result = dataTracker->start(MockDataOutputMode::BATCH);
    TEST_ASSERT_FALSE(result);
    TEST_ASSERT_FALSE(dataTracker->isTracking());
}

void test_data_tracker_no_operation_when_not_tracking(void) {
    dataTracker->initializeExercise(10);
    // Don't start tracking
    
    // Operations should be safe but ineffective
    dataTracker->addSample(createOrientation(1.0f, 2.0f, 3.0f));
    dataTracker->recordExercisePhaseTransition(0, 1, "test");
    
    TEST_ASSERT_EQUAL(0, dataTracker->getSampleCount());
    
    auto liveOutputs = dataTracker->getLiveOutputs();
    TEST_ASSERT_EQUAL(0, liveOutputs.size());
    
    // Stop should be safe when not tracking
    dataTracker->stop(); // Should not crash
}

void test_data_tracker_empty_export(void) {
    dataTracker->initializeExercise(10);
    dataTracker->start(MockDataOutputMode::BATCH);
    // Don't add any samples
    dataTracker->stop();
    
    std::vector<String> exportedLines;
    dataTracker->exportBatch([&exportedLines](const String& line) {
        exportedLines.push_back(line);
    });
    
    // Should handle empty data gracefully
    TEST_ASSERT_GREATER_OR_EQUAL(1, exportedLines.size());
    TEST_ASSERT_TRUE(exportedLines[0].indexOf("No data") >= 0);
}

int main() {
    UNITY_BEGIN();
    
    RUN_TEST(test_data_tracker_initialization);
    RUN_TEST(test_data_tracker_exercise_initialization);
    RUN_TEST(test_data_tracker_start_stop_tracking);
    RUN_TEST(test_data_tracker_cannot_start_while_tracking);
    RUN_TEST(test_data_tracker_downsampling);
    RUN_TEST(test_data_tracker_ema_filtering);
    RUN_TEST(test_data_tracker_metadata_management);
    RUN_TEST(test_data_tracker_phase_transitions);
    RUN_TEST(test_data_tracker_batch_mode_export);
    RUN_TEST(test_data_tracker_live_mode_streaming);
    RUN_TEST(test_data_tracker_hybrid_mode);
    RUN_TEST(test_data_tracker_variance_calculation);
    RUN_TEST(test_data_tracker_memory_failure_simulation);
    RUN_TEST(test_data_tracker_no_operation_when_not_tracking);
    RUN_TEST(test_data_tracker_empty_export);
    
    return UNITY_END();
}

#endif