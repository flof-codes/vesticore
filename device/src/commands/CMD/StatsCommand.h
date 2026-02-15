#ifndef STATS_COMMAND_H
#define STATS_COMMAND_H

#include "BaseCommand.h"
#include "../../system/TimingTracker.h"
#include "../../system/RateManager.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

/**
 * Command to display system performance statistics.
 * Shows CPU utilization, task states, memory usage, and TimingTracker metrics.
 *
 * CPU percentages use rolling snapshots - each interval shows CPU usage for that
 * specific interval only, not cumulative since boot. This gives accurate real-time
 * CPU utilization readings.
 *
 * Usage:
 *   stats           - Print stats once (one-shot mode, captures baseline for next call)
 *   stats <ms>      - Print stats every <ms> milliseconds (periodic mode, min 100ms)
 *   stats reset     - Reset baseline snapshot and TimingTracker counters
 *   stop            - Stop periodic output
 *
 * Runs in parallel with other commands (e.g., during exercise).
 */
class StatsCommand : public BaseCommand {
private:
    uint32_t intervalMs;      // 0 = one-shot, >0 = periodic interval
    uint32_t lastPrintTime;
    RateManager* rateManager_;

    // Maximum number of tasks to track
    static constexpr size_t MAX_TASKS = 20;

    // Baseline snapshot for delta calculations
    struct TaskSnapshot {
        char name[configMAX_TASK_NAME_LEN];
        uint32_t runTimeCounter;
        bool valid;
    };
    static TaskSnapshot baselineSnapshot[MAX_TASKS];
    static uint32_t baselineRunTime;
    static bool baselineValid;

    // Output buffer for task list
    static constexpr size_t TASK_BUFFER_SIZE = 2048;
    static char taskBuffer[TASK_BUFFER_SIZE];

    void printStats();
    void printChunked(const char* buffer);
    static void captureSnapshot();
    void printDeltaStats();

public:
    /**
     * @param rateManager RateManager for current rate information
     * @param interval Interval in milliseconds. 0 = one-shot, >0 = periodic (min 100ms)
     */
    explicit StatsCommand(RateManager* rateManager, uint32_t interval = 0);

    // Allow running alongside exercises
    bool allowsParallelExecution() const override { return true; }

    /**
     * Manually reset the baseline snapshot for CPU measurements.
     * Normally not needed - rolling snapshots update automatically each interval.
     */
    static void resetBaseline();

protected:
    bool doExecute() override;
    void update() override;
};

#endif // STATS_COMMAND_H
