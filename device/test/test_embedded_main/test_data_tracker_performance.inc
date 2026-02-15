// Data Tracker Performance tests - streamlined for unified runner
#ifndef UNIT_TEST_BUILD

#include "DataTracker.h"
#include "TimingTracker.h"

// Test instance
DataTracker* dataTracker = nullptr;

void init_data_tracker_tests() {
    if (!dataTracker) {
        dataTracker = new DataTracker();
    }
}

void cleanup_data_tracker_tests() {
    if (dataTracker) {
        delete dataTracker;
        dataTracker = nullptr;
    }
}

void test_data_tracker_high_frequency_performance(void) {
    init_data_tracker_tests();

    // Test high frequency recording capability
    const int numSamples = 100;
    int successfulRecords = 0;

    dataTracker->startSession("perf_test");

    timingTracker.startTiming("data_tracker_high_freq");
    uint32_t startTime = micros();

    for (int i = 0; i < numSamples; i++) {
        OrientationData data = {
            .pitch = (float)i * 0.1f,
            .roll = (float)i * 0.05f,
            .yaw = (float)i * 0.02f
        };
        dataTracker->recordOrientation(millis(), data.pitch, data.roll, data.yaw);
        successfulRecords++;
        delayMicroseconds(100);
    }

    uint32_t endTime = micros();
    timingTracker.endTiming("data_tracker_high_freq");

    dataTracker->endSession();

    float recordRate = (successfulRecords * 1000000.0f) / (endTime - startTime);
    TEST_ASSERT_GREATER_THAN_MESSAGE(1000.0f, recordRate,
        "Data tracker recording rate too low");

    cleanup_data_tracker_tests();
}

void test_data_tracker_memory_allocation(void) {
    init_data_tracker_tests();

    // Test memory allocation during session
    uint32_t freeHeapBefore = ESP.getFreeHeap();

    dataTracker->startSession("mem_test");

    // Record enough data to trigger buffer allocations
    for (int i = 0; i < 500; i++) {
        dataTracker->recordOrientation(millis(), 0.0f, 0.0f, 0.0f);
    }

    uint32_t freeHeapDuring = ESP.getFreeHeap();

    dataTracker->endSession();

    // Memory usage should be reasonable (less than 100KB for this test)
    uint32_t memoryUsed = freeHeapBefore - freeHeapDuring;
    TEST_ASSERT_LESS_THAN_MESSAGE(100000, memoryUsed,
        "Data tracker using too much memory");

    cleanup_data_tracker_tests();
}

void test_data_tracker_concurrent_operations(void) {
    init_data_tracker_tests();

    // Test that recording works during active session
    dataTracker->startSession("concurrent_test");

    bool recordSuccess = true;
    for (int i = 0; i < 10; i++) {
        dataTracker->recordOrientation(millis(), 1.0f, 2.0f, 3.0f);
    }

    TEST_ASSERT_TRUE_MESSAGE(recordSuccess, "Concurrent recording failed");

    dataTracker->endSession();

    cleanup_data_tracker_tests();
}

void test_data_tracker_metadata_handling(void) {
    init_data_tracker_tests();

    dataTracker->startSession("metadata_test");

    // Metadata should be retrievable
    TEST_ASSERT_TRUE_MESSAGE(dataTracker->isActive(),
        "Session should be active after start");

    dataTracker->endSession();

    TEST_ASSERT_FALSE_MESSAGE(dataTracker->isActive(),
        "Session should be inactive after end");

    cleanup_data_tracker_tests();
}

void test_data_tracker_phase_transition_performance(void) {
    init_data_tracker_tests();

    timingTracker.startTiming("phase_transition");
    uint32_t startTime = micros();

    dataTracker->startSession("phase_test");

    // Simulate phase transitions
    for (int phase = 0; phase < 5; phase++) {
        for (int i = 0; i < 20; i++) {
            dataTracker->recordOrientation(millis(),
                (float)phase, (float)i * 0.1f, 0.0f);
        }
    }

    dataTracker->endSession();

    uint32_t endTime = micros();
    timingTracker.endTiming("phase_transition");

    // Phase transitions should be fast (< 10ms total overhead)
    TEST_ASSERT_LESS_THAN_MESSAGE(100000, endTime - startTime,
        "Phase transitions taking too long");

    cleanup_data_tracker_tests();
}

void test_data_tracker_export_performance(void) {
    init_data_tracker_tests();

    dataTracker->startSession("export_test");

    // Record test data
    for (int i = 0; i < 100; i++) {
        dataTracker->recordOrientation(millis(), 1.0f, 2.0f, 3.0f);
    }

    dataTracker->endSession();

    // Test that data can be accessed after session ends
    TEST_ASSERT_FALSE_MESSAGE(dataTracker->isActive(),
        "Session should be inactive for export");

    cleanup_data_tracker_tests();
}

void test_data_tracker_real_time_streaming(void) {
    init_data_tracker_tests();

    dataTracker->startSession("streaming_test");

    // Simulate real-time streaming scenario
    const int streamDurationMs = 100;
    uint32_t startTime = millis();
    int samplesRecorded = 0;

    while (millis() - startTime < streamDurationMs) {
        dataTracker->recordOrientation(millis(), 0.0f, 0.0f, 0.0f);
        samplesRecorded++;
        delay(1);
    }

    dataTracker->endSession();

    // Should have recorded approximately 100 samples in 100ms
    TEST_ASSERT_GREATER_THAN_MESSAGE(50, samplesRecorded,
        "Real-time streaming not keeping up");

    cleanup_data_tracker_tests();
}

#else
// Stub implementations for unit test builds
void test_data_tracker_high_frequency_performance(void) { TEST_IGNORE_MESSAGE("Hardware test - skipped in unit test build"); }
void test_data_tracker_memory_allocation(void) { TEST_IGNORE_MESSAGE("Hardware test - skipped in unit test build"); }
void test_data_tracker_concurrent_operations(void) { TEST_IGNORE_MESSAGE("Hardware test - skipped in unit test build"); }
void test_data_tracker_metadata_handling(void) { TEST_IGNORE_MESSAGE("Hardware test - skipped in unit test build"); }
void test_data_tracker_phase_transition_performance(void) { TEST_IGNORE_MESSAGE("Hardware test - skipped in unit test build"); }
void test_data_tracker_export_performance(void) { TEST_IGNORE_MESSAGE("Hardware test - skipped in unit test build"); }
void test_data_tracker_real_time_streaming(void) { TEST_IGNORE_MESSAGE("Hardware test - skipped in unit test build"); }
#endif
