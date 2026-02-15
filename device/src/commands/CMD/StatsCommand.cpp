#include "StatsCommand.h"
#include "../../compat/ArduinoCompat.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_system.h"
#include "esp_heap_caps.h"
#include "esp_timer.h"
#include <cstring>

// Static member definitions
StatsCommand::TaskSnapshot StatsCommand::baselineSnapshot[MAX_TASKS];
uint32_t StatsCommand::baselineRunTime = 0;
bool StatsCommand::baselineValid = false;
char StatsCommand::taskBuffer[TASK_BUFFER_SIZE];

StatsCommand::StatsCommand(RateManager* rateManager, uint32_t interval)
    : BaseCommand("stats"), intervalMs(interval), lastPrintTime(0), rateManager_(rateManager) {
    // Enforce minimum interval of 100ms to avoid flooding
    if (intervalMs > 0 && intervalMs < 100) {
        intervalMs = 100;
    }
}

bool StatsCommand::doExecute() {
    printStats();

    if (intervalMs == 0) {
        // One-shot mode - complete immediately
        setCompleted();
    } else {
        // Periodic mode - stay running
        lastPrintTime = millis();
        setRunning();
    }
    return true;
}

void StatsCommand::update() {
    if (intervalMs > 0 && state == RUNNING) {
        uint32_t now = millis();
        if (now - lastPrintTime >= intervalMs) {
            printStats();
            lastPrintTime = now;
        }
    }
}

void StatsCommand::captureSnapshot() {
    // Capture current state as new baseline for next interval
    TaskStatus_t taskStatusArray[MAX_TASKS];
    uint32_t totalRunTime;

    UBaseType_t taskCount = uxTaskGetSystemState(taskStatusArray, MAX_TASKS, &totalRunTime);

    // Clear old baseline
    memset(baselineSnapshot, 0, sizeof(baselineSnapshot));

    // Store snapshot
    for (UBaseType_t i = 0; i < taskCount && i < MAX_TASKS; i++) {
        strncpy(baselineSnapshot[i].name, taskStatusArray[i].pcTaskName, configMAX_TASK_NAME_LEN - 1);
        baselineSnapshot[i].name[configMAX_TASK_NAME_LEN - 1] = '\0';
        baselineSnapshot[i].runTimeCounter = taskStatusArray[i].ulRunTimeCounter;
        baselineSnapshot[i].valid = true;
    }

    baselineRunTime = totalRunTime;
    baselineValid = true;
}

void StatsCommand::resetBaseline() {
    captureSnapshot();
    timingTracker.resetAll();
    Serial.println("[STATS] Baseline reset - CPU stats and timing tracker now measured from this point");
    vTaskDelay(pdMS_TO_TICKS(10));
}

void StatsCommand::printChunked(const char* buffer) {
    // Print in small chunks to avoid TX buffer overflow
    // USB Serial JTAG TX buffer is only 256 bytes, writes are non-blocking
    const size_t CHUNK_SIZE = 128;
    size_t len = strlen(buffer);
    size_t offset = 0;

    while (offset < len) {
        size_t remaining = len - offset;
        size_t chunkLen = (remaining > CHUNK_SIZE) ? CHUNK_SIZE : remaining;
        Serial.write((const uint8_t*)(buffer + offset), chunkLen);
        offset += chunkLen;

        // Small delay to let TX buffer drain before next chunk
        if (offset < len) {
            vTaskDelay(pdMS_TO_TICKS(10));
        }
    }
}

void StatsCommand::printDeltaStats() {
    // Get current state
    TaskStatus_t currentState[MAX_TASKS];
    uint32_t currentTotalRunTime;

    UBaseType_t taskCount = uxTaskGetSystemState(currentState, MAX_TASKS, &currentTotalRunTime);

    if (!baselineValid) {
        // First call - no baseline yet, just capture and note
        Serial.println("(First sample - capturing baseline, run again for delta)");
        vTaskDelay(pdMS_TO_TICKS(10));
        captureSnapshot();
        return;
    }

    // Calculate elapsed time since baseline
    uint32_t elapsedTime = currentTotalRunTime - baselineRunTime;

    if (elapsedTime == 0) {
        Serial.println("(No time elapsed since last snapshot)");
        vTaskDelay(pdMS_TO_TICKS(10));
        return;
    }

    // Print header with interval info
    float elapsedMs = (float)elapsedTime / 1000.0f;  // ESP timer is in microseconds
    Serial.printf("Interval: %.0f ms\n", elapsedMs);
    vTaskDelay(pdMS_TO_TICKS(10));

    Serial.println("Task            Delta Ticks     CPU%    Core");
    vTaskDelay(pdMS_TO_TICKS(10));
    Serial.println("----------------------------------------------");
    vTaskDelay(pdMS_TO_TICKS(10));

    // For each current task, find its baseline and calculate delta
    for (UBaseType_t i = 0; i < taskCount; i++) {
        uint32_t baselineCounter = 0;

        // Find this task in baseline
        for (size_t j = 0; j < MAX_TASKS; j++) {
            if (baselineSnapshot[j].valid &&
                strcmp(baselineSnapshot[j].name, currentState[i].pcTaskName) == 0) {
                baselineCounter = baselineSnapshot[j].runTimeCounter;
                break;
            }
        }

        // Calculate delta
        uint32_t deltaTime = currentState[i].ulRunTimeCounter - baselineCounter;

        // Calculate percentage (account for dual core - divide by 2)
        // Use 2 cores for ESP32-S3, CONFIG_FREERTOS_NUMBER_OF_CORES only available in ESP-IDF
#ifdef CONFIG_FREERTOS_NUMBER_OF_CORES
        const int numCores = CONFIG_FREERTOS_NUMBER_OF_CORES;
#else
        const int numCores = 2;  // ESP32-S3 has 2 cores
#endif
        uint32_t percentage = (deltaTime * 100UL) / (elapsedTime / numCores);
        if (percentage > 100) percentage = 100;  // Cap at 100% per core

        // Get core affinity - xCoreID available when configTASKLIST_INCLUDE_COREID is set
#if configTASKLIST_INCLUDE_COREID
        int coreId = currentState[i].xCoreID;
        // tskNO_AFFINITY (0x7FFFFFFF) means task can run on any core
        if (coreId == tskNO_AFFINITY) coreId = -1;
#else
        int coreId = -1;  // Not available
#endif

        // Print task line
        Serial.printf("%-15s %10lu     %3lu%%      %d\n",
                      currentState[i].pcTaskName,
                      (unsigned long)deltaTime,
                      (unsigned long)percentage,
                      coreId);
        vTaskDelay(pdMS_TO_TICKS(5));
    }

    // Update baseline for next interval (rolling snapshot)
    captureSnapshot();
}

void StatsCommand::printStats() {
    // Output directly to Serial to avoid BLE congestion
    // Stats are diagnostic output that should go to console only

    // Header
    Serial.println("\n====== FREERTOS TASK STATS ======");

    // Rate configuration from RateManager
    if (rateManager_) {
        const TimingConfig& timing = rateManager_->getCurrentTimingConfig();
        Serial.println("\n--- RATE CONFIGURATION ---");
        Serial.printf("IMU Sampling:       %u Hz (actual: %.2f Hz)\n",
                      timing.imu_sampling_hz, rateManager_->getActualImuRateFloat());
        Serial.printf("Orientation Output: %u Hz (actual: %.2f Hz, ratio: %u)\n",
                      timing.orientation_output_hz, rateManager_->getActualOutputRateFloat(),
                      rateManager_->getDownsampleRatio());
        Serial.printf("BLE Live:           %u Hz (actual: %.2f Hz, ratio: %u)\n",
                      timing.ble_live_frequency_hz, rateManager_->getActualBleRateFloat(),
                      rateManager_->getBleDownsampleRatio());
    }

    // CPU utilization (delta from last snapshot, then update snapshot)
    Serial.println("\n--- CPU UTILIZATION (this interval) ---");
    vTaskDelay(pdMS_TO_TICKS(10));
    printDeltaStats();
    Serial.println();

    // Task list (state, priority, stack, core)
    Serial.println("--- TASK LIST ---");
    vTaskDelay(pdMS_TO_TICKS(10));
    memset(taskBuffer, 0, TASK_BUFFER_SIZE);
    vTaskList(taskBuffer);
    printChunked(taskBuffer);
    Serial.println();

    // Memory summary
    Serial.println("--- MEMORY ---");
    vTaskDelay(pdMS_TO_TICKS(10));
    Serial.printf("Free Heap:     %u bytes\n", (unsigned int)esp_get_free_heap_size());
    Serial.printf("Min Free Heap: %u bytes\n", (unsigned int)esp_get_minimum_free_heap_size());
    Serial.printf("Free PSRAM:    %u bytes\n", (unsigned int)heap_caps_get_free_size(MALLOC_CAP_SPIRAM));
    Serial.println();

    // TimingTracker metrics
    Serial.println("--- TIMING TRACKER ---");
    Serial.println("Feedback Loop:");
    TIMING_PRINT_REPORT(TIMING_IDX_FEEDBACK_LOOP);
    TIMING_PRINT_HISTOGRAM(TIMING_IDX_FEEDBACK_LOOP);
    TIMING_PRINT_PERCENTILES(TIMING_IDX_FEEDBACK_LOOP);
    TIMING_PRINT_REPORT(TIMING_IDX_FEEDBACK_EXEC);
    Serial.println("Feedback Components:");
    TIMING_PRINT_REPORT(TIMING_IDX_ORIENTATION_UPDATE);
    TIMING_PRINT_REPORT(TIMING_IDX_IMU_READ);
    TIMING_PRINT_REPORT(TIMING_IDX_BIAS_FILTER);
    TIMING_PRINT_REPORT(TIMING_IDX_DOWNSAMPLE);
    TIMING_PRINT_REPORT(TIMING_IDX_STREAM_ORIENT);
    TIMING_PRINT_REPORT(TIMING_IDX_DEADZONE_APPLY);
    TIMING_PRINT_REPORT(TIMING_IDX_AUDIO_MAP);
    TIMING_PRINT_REPORT(TIMING_IDX_TACTILE);
    Serial.println("Other:");
    TIMING_PRINT_REPORT(TIMING_IDX_AUDIO_TASK);
    TIMING_PRINT_REPORT(TIMING_IDX_MAIN_LOOP);
    TIMING_PRINT_REPORT(TIMING_IDX_BLE_UPDATE);
    TIMING_PRINT_REPORT(TIMING_IDX_SERIAL_COMMANDS);
    TIMING_PRINT_REPORT(TIMING_IDX_COMMAND_UPDATE);

    // IMU sync statistics
    Serial.println();
    static const uint8_t imuCounters[] = {
        COUNTER_IDX_IMU_SYNCED,
        COUNTER_IDX_IMU_RECOVERED,
        COUNTER_IDX_IMU_PARTIAL,
        COUNTER_IDX_IMU_NONE
    };
    COUNTER_PRINT_GROUP(imuCounters, 4);

    // Reset exec stats so next interval shows fresh avg/max
    timingTracker.resetAllExecStats();

    Serial.println("=================================\n");
}
