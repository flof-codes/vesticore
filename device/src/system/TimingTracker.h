#ifndef TIMING_TRACKER_H
#define TIMING_TRACKER_H

#include "../compat/ArduinoCompat.h"
#include "../config/config.h"
#include "esp_cpu.h"  // For esp_cpu_get_cycle_count()
#include <cmath>      // For sqrt() in extended stats

// TimingTracker configuration - can be overridden in config.h
#ifndef ENABLE_TIMING_TRACKER
#define ENABLE_TIMING_TRACKER 1  // Default enabled for development
#endif

// Extended stats (SD via sum-of-squares) - minimal hot path overhead
#ifndef ENABLE_TIMING_EXTENDED_STATS
#define ENABLE_TIMING_EXTENDED_STATS 1
#endif

// Histogram bucket analysis - tracks distribution of execution times
#ifndef ENABLE_TIMING_HISTOGRAM
#define ENABLE_TIMING_HISTOGRAM 1  // Default off
#endif

#if ENABLE_TIMING_HISTOGRAM
#define TIMING_HISTOGRAM_BUCKETS 23
// Bucket boundaries (us): 20us steps from 100-500, plus edge buckets
// [0-100, 100-120, 120-140, ..., 480-500, 500-1000, 1000+]
static const uint16_t TIMING_BUCKET_BOUNDS[TIMING_HISTOGRAM_BUCKETS - 1] = {
    100, 120, 140, 160, 180, 200, 220, 240, 260, 280,
    300, 320, 340, 360, 380, 400, 420, 440, 460, 480,
    500, 1000
};
#endif

// CPU frequency for cycle-to-microsecond conversion
#define TIMING_CPU_MHZ 240

#ifndef TIMING_TRACKER_MAX_SLOTS
#define TIMING_TRACKER_MAX_SLOTS 16
#endif

// Bitmask to selectively enable/disable slots (1 = enabled, 0 = disabled)
// Default: all enabled (0xFFFF)
// Example: To disable slots 6-14 (component timing), use 0x803F
#ifndef TIMING_SLOTS_ENABLED
#define TIMING_SLOTS_ENABLED 0xFFFF
#endif

// ===== TIMING SLOT INDICES =====
// Define indices for each tracked component (compile-time constants)
#define TIMING_IDX_FEEDBACK_LOOP       0
#define TIMING_IDX_FEEDBACK_EXEC       1
#define TIMING_IDX_MAIN_LOOP           2
#define TIMING_IDX_BLE_UPDATE          3
#define TIMING_IDX_SERIAL_COMMANDS     4
#define TIMING_IDX_COMMAND_UPDATE      5
#define TIMING_IDX_IMU_READ            6
#define TIMING_IDX_AUDIO_MAP           7
#define TIMING_IDX_AUDIO_TASK          8
#define TIMING_IDX_ORIENTATION_UPDATE  9   // Full checkAndUpdate call
#define TIMING_IDX_BIAS_FILTER        10   // Bias estimation + filter update
#define TIMING_IDX_DOWNSAMPLE         11   // Downsampling service
#define TIMING_IDX_STREAM_ORIENT      12   // DataGateway streaming
#define TIMING_IDX_DEADZONE_APPLY     13   // Deadzone transformation
#define TIMING_IDX_TACTILE            14   // Tactile feedback update
#define TIMING_IDX_RESERVED_15        15

// Slot names for reporting (must match indices above)
static const char* const TIMING_SLOT_NAMES[TIMING_TRACKER_MAX_SLOTS] = {
    "feedback_loop",
    "feedback_exec",
    "main_loop",
    "ble_update",
    "serial_commands",
    "command_update",
    "imu_read",
    "audio_map",
    "audio_task",
    "orient_update",
    "bias_filter",
    "downsample",
    "stream_orient",
    "deadzone_apply",
    "tactile",
    "reserved_15"
};

// ===== COUNTER INDICES =====
// Define indices for event counters (compile-time constants)
#ifndef TIMING_TRACKER_MAX_COUNTERS
#define TIMING_TRACKER_MAX_COUNTERS 8
#endif

#define COUNTER_IDX_IMU_SYNCED         0  // Both IMUs ready on first check
#define COUNTER_IDX_IMU_RECOVERED      1  // One ready first, got both after retry
#define COUNTER_IDX_IMU_PARTIAL        2  // Only got one IMU after all retries
#define COUNTER_IDX_IMU_NONE           3  // Neither IMU ready on first check
#define COUNTER_IDX_RESERVED_4         4
#define COUNTER_IDX_RESERVED_5         5
#define COUNTER_IDX_RESERVED_6         6
#define COUNTER_IDX_RESERVED_7         7

// Counter names for reporting
static const char* const COUNTER_NAMES[TIMING_TRACKER_MAX_COUNTERS] = {
    "imu_synced",
    "imu_recovered",
    "imu_partial",
    "imu_none",
    "reserved_4",
    "reserved_5",
    "reserved_6",
    "reserved_7"
};

#if ENABLE_TIMING_TRACKER

/**
 * Lightweight timing statistics structure
 * No dynamic allocation, no strings in hot path
 */
struct TimingSlot {
    // Cycle timing (frequency measurements)
    uint32_t cycleCount;
    uint32_t lastCycleTime;

    // Execution timing (duration measurements)
    uint32_t execCount;
    uint32_t maxExecTime;
    uint32_t minExecTime;  // Minimum execution time (us)
    uint64_t totalExecTime;
    uint32_t startTime;

#if ENABLE_TIMING_EXTENDED_STATS
    // Sum of squares for SD calculation (computed at report time)
    uint64_t totalExecTimeSquared;  // Sum of elapsed² values
#endif

#if ENABLE_TIMING_HISTOGRAM
    // Histogram bucket counts for distribution analysis
    uint32_t buckets[TIMING_HISTOGRAM_BUCKETS];
#endif

    // For frequency calculation
    uint32_t lastReportCycleCount;
    uint32_t lastReportTime;

    void reset() {
        cycleCount = 0;
        lastCycleTime = 0;
        execCount = 0;
        maxExecTime = 0;
        minExecTime = UINT32_MAX;  // Sentinel: first sample becomes min
        totalExecTime = 0;
        startTime = 0;
        lastReportCycleCount = 0;
        lastReportTime = 0;
#if ENABLE_TIMING_EXTENDED_STATS
        totalExecTimeSquared = 0;
#endif
#if ENABLE_TIMING_HISTOGRAM
        for (uint8_t i = 0; i < TIMING_HISTOGRAM_BUCKETS; i++) buckets[i] = 0;
#endif
    }
};

/**
 * Counter statistics structure for interval-based reporting
 */
struct CounterSlot {
    uint32_t count;
    uint32_t lastReportCount;
    uint32_t lastReportTime;

    void reset() {
        count = 0;
        lastReportCount = 0;
        lastReportTime = 0;
    }
};

/**
 * Fast array-based timing tracker
 * Uses compile-time indices instead of string lookups
 */
class TimingTracker {
private:
    TimingSlot slots[TIMING_TRACKER_MAX_SLOTS];
    CounterSlot counters[TIMING_TRACKER_MAX_COUNTERS];

public:
    TimingTracker() {
        resetAll();
    }

    // Fast inline methods for hot path
    // Uses micros() - simple and proven
    // NO bounds checking - indices are compile-time constants, trust them
    // Bitmask check: single AND operation, branch predictor friendly

    inline void markCycle(uint8_t idx) {
        if (!(TIMING_SLOTS_ENABLED & (1 << idx))) return;
        slots[idx].cycleCount++;
        slots[idx].lastCycleTime = micros();
    }

    inline void startTiming(uint8_t idx) {
        if (!(TIMING_SLOTS_ENABLED & (1 << idx))) return;
        slots[idx].startTime = micros();
    }

    inline void endTiming(uint8_t idx) {
        if (!(TIMING_SLOTS_ENABLED & (1 << idx))) return;
        uint32_t elapsed = micros() - slots[idx].startTime;
        slots[idx].execCount++;
        slots[idx].totalExecTime += elapsed;
        if (elapsed > slots[idx].maxExecTime) {
            slots[idx].maxExecTime = elapsed;
        }
        if (elapsed < slots[idx].minExecTime) {
            slots[idx].minExecTime = elapsed;
        }
#if ENABLE_TIMING_EXTENDED_STATS
        // Integer-only accumulation - SD computed at report time
        slots[idx].totalExecTimeSquared += (uint64_t)elapsed * elapsed;
#endif
#if ENABLE_TIMING_HISTOGRAM
        // Find bucket and increment (linear search, compiler can unroll)
        uint8_t bucket = TIMING_HISTOGRAM_BUCKETS - 1;  // Default to last bucket
        for (uint8_t i = 0; i < TIMING_HISTOGRAM_BUCKETS - 1; i++) {
            if (elapsed < TIMING_BUCKET_BOUNDS[i]) {
                bucket = i;
                break;
            }
        }
        slots[idx].buckets[bucket]++;
#endif
    }

    // Reporting methods (called from main loop, not hot path)
    float getFrequency(uint8_t idx) {
        if (idx >= TIMING_TRACKER_MAX_SLOTS) return 0.0f;

        uint32_t now = millis();
        uint32_t elapsed = now - slots[idx].lastReportTime;
        if (elapsed == 0) return 0.0f;

        uint32_t cycles = slots[idx].cycleCount - slots[idx].lastReportCycleCount;
        float freq = (cycles * 1000.0f) / elapsed;

        // Update for next calculation
        slots[idx].lastReportCycleCount = slots[idx].cycleCount;
        slots[idx].lastReportTime = now;

        return freq;
    }

    uint32_t getAvgExecTime(uint8_t idx) {
        if (idx >= TIMING_TRACKER_MAX_SLOTS || slots[idx].execCount == 0) return 0;
        // Already in microseconds (using micros())
        return (uint32_t)(slots[idx].totalExecTime / slots[idx].execCount);
    }

    uint32_t getMaxExecTime(uint8_t idx) {
        if (idx >= TIMING_TRACKER_MAX_SLOTS) return 0;
        // Already in microseconds (using micros())
        return slots[idx].maxExecTime;
    }

    uint32_t getMinExecTime(uint8_t idx) {
        if (idx >= TIMING_TRACKER_MAX_SLOTS) return 0;
        // Return 0 if no samples yet (minExecTime is UINT32_MAX sentinel)
        if (slots[idx].minExecTime == UINT32_MAX) return 0;
        return slots[idx].minExecTime;
    }

#if ENABLE_TIMING_EXTENDED_STATS
    uint32_t getStdDevExecTime(uint8_t idx) {
        if (idx >= TIMING_TRACKER_MAX_SLOTS || slots[idx].execCount < 2) return 0;
        // SD = sqrt(E[X²] - E[X]²) = sqrt(sumSq/n - (sum/n)²)
        double n = slots[idx].execCount;
        double mean = slots[idx].totalExecTime / n;
        double meanSq = slots[idx].totalExecTimeSquared / n;
        double variance = meanSq - mean * mean;
        return (variance > 0) ? (uint32_t)sqrt(variance) : 0;
    }
#endif

    uint32_t getCycleCount(uint8_t idx) {
        if (idx >= TIMING_TRACKER_MAX_SLOTS) return 0;
        return slots[idx].cycleCount;
    }

    bool hasActivity(uint8_t idx) {
        if (idx >= TIMING_TRACKER_MAX_SLOTS) return false;
        if (!(TIMING_SLOTS_ENABLED & (1 << idx))) return false;
        return slots[idx].cycleCount > 0 || slots[idx].maxExecTime > 0;
    }

    void printReport(uint8_t idx) {
        if (!hasActivity(idx)) return;

        float freq = getFrequency(idx);
        uint32_t avgExec = getAvgExecTime(idx);
        uint32_t minExec = getMinExecTime(idx);
        uint32_t maxExec = getMaxExecTime(idx);
        uint32_t n = slots[idx].execCount;

#if ENABLE_TIMING_EXTENDED_STATS
        uint32_t sdExec = getStdDevExecTime(idx);
        Serial.printf("[TIMING] %s: %.1f Hz, n=%lu, avg %lu (sd %lu) us, min %lu, max %lu\n",
                      TIMING_SLOT_NAMES[idx], freq, (unsigned long)n,
                      (unsigned long)avgExec, (unsigned long)sdExec,
                      (unsigned long)minExec, (unsigned long)maxExec);
#else
        Serial.printf("[TIMING] %s: %.1f Hz, n=%lu, avg %lu us, min %lu, max %lu\n",
                      TIMING_SLOT_NAMES[idx], freq, (unsigned long)n,
                      (unsigned long)avgExec, (unsigned long)minExec, (unsigned long)maxExec);
#endif
    }

    void printAllReports() {
        for (uint8_t i = 0; i < TIMING_TRACKER_MAX_SLOTS; i++) {
            printReport(i);  // hasActivity check is inside printReport
        }
    }

#if ENABLE_TIMING_HISTOGRAM
    void printHistogram(uint8_t idx) {
        if (!hasActivity(idx)) return;
        uint32_t total = slots[idx].execCount;
        if (total == 0) return;

        Serial.printf("[HISTO] %s:\n", TIMING_SLOT_NAMES[idx]);

        // Print bucket counts
        for (uint8_t i = 0; i < TIMING_HISTOGRAM_BUCKETS; i++) {
            uint32_t count = slots[idx].buckets[i];
            float pct = (count * 100.0f) / total;
            if (i == 0) {
                Serial.printf("  <%-4u us: %6lu (%5.1f%%)\n", TIMING_BUCKET_BOUNDS[0], (unsigned long)count, pct);
            } else if (i == TIMING_HISTOGRAM_BUCKETS - 1) {
                Serial.printf("  >%-4u us: %6lu (%5.1f%%)\n", TIMING_BUCKET_BOUNDS[i-1], (unsigned long)count, pct);
            } else {
                Serial.printf("  %-3u-%-3u us: %6lu (%5.1f%%)\n", TIMING_BUCKET_BOUNDS[i-1], TIMING_BUCKET_BOUNDS[i], (unsigned long)count, pct);
            }
        }
    }

    // Get interpolated percentile value from histogram
    // Uses linear interpolation within the bucket containing the percentile
    uint32_t getPercentile(uint8_t idx, uint8_t percentile) {
        if (idx >= TIMING_TRACKER_MAX_SLOTS || slots[idx].execCount == 0) return 0;

        uint32_t target = (slots[idx].execCount * percentile) / 100;
        uint32_t cumulative = 0;
        uint32_t prevCumulative = 0;

        for (uint8_t i = 0; i < TIMING_HISTOGRAM_BUCKETS; i++) {
            prevCumulative = cumulative;
            cumulative += slots[idx].buckets[i];
            if (cumulative >= target) {
                // Get bucket bounds
                uint32_t lower = (i == 0) ? 0 : TIMING_BUCKET_BOUNDS[i-1];
                uint32_t upper = (i == TIMING_HISTOGRAM_BUCKETS - 1) ?
                                 slots[idx].maxExecTime : TIMING_BUCKET_BOUNDS[i];

                // Linear interpolation within bucket
                uint32_t bucketCount = slots[idx].buckets[i];
                if (bucketCount == 0) return lower;

                uint32_t posInBucket = target - prevCumulative;
                float fraction = (float)posInBucket / bucketCount;
                return lower + (uint32_t)(fraction * (upper - lower));
            }
        }
        return slots[idx].maxExecTime;
    }

    void printPercentiles(uint8_t idx) {
        if (!hasActivity(idx)) return;
        // Confidence intervals: range containing X% of values (symmetric around median)
        // 50% CI = p25 to p75 (interquartile range)
        // 95% CI = p2.5 to p97.5
        // 99% CI = p0.5 to p99.5
        uint32_t p25 = getPercentile(idx, 25);
        uint32_t p75 = getPercentile(idx, 75);
        uint32_t p2_5 = getPercentile(idx, 2);   // Approximation for 2.5%
        uint32_t p97_5 = getPercentile(idx, 97); // Approximation for 97.5%
        uint32_t p0_5 = getPercentile(idx, 1);   // Approximation for 0.5%
        uint32_t p99_5 = getPercentile(idx, 99); // Approximation for 99.5%

        Serial.printf("[CI] %s: 50%%=%lu-%lu, 95%%=%lu-%lu, 99%%=%lu-%lu us\n",
                      TIMING_SLOT_NAMES[idx],
                      (unsigned long)p25, (unsigned long)p75,
                      (unsigned long)p2_5, (unsigned long)p97_5,
                      (unsigned long)p0_5, (unsigned long)p99_5);
    }
#endif

    void reset(uint8_t idx) {
        if (idx < TIMING_TRACKER_MAX_SLOTS) {
            slots[idx].reset();
        }
    }

    void resetAll() {
        for (uint8_t i = 0; i < TIMING_TRACKER_MAX_SLOTS; i++) {
            slots[i].reset();
        }
        for (uint8_t i = 0; i < TIMING_TRACKER_MAX_COUNTERS; i++) {
            counters[i].reset();
        }
    }

    void resetMaxExecTime(uint8_t idx) {
        if (idx < TIMING_TRACKER_MAX_SLOTS) {
            slots[idx].maxExecTime = 0;
        }
    }

    void resetAllMaxExecTimes() {
        for (uint8_t i = 0; i < TIMING_TRACKER_MAX_SLOTS; i++) {
            slots[i].maxExecTime = 0;
        }
    }

    void resetAllExecStats() {
        for (uint8_t i = 0; i < TIMING_TRACKER_MAX_SLOTS; i++) {
            slots[i].execCount = 0;
            slots[i].totalExecTime = 0;
            slots[i].maxExecTime = 0;
            slots[i].minExecTime = UINT32_MAX;
#if ENABLE_TIMING_EXTENDED_STATS
            slots[i].totalExecTimeSquared = 0;
#endif
#if ENABLE_TIMING_HISTOGRAM
            for (uint8_t j = 0; j < TIMING_HISTOGRAM_BUCKETS; j++) slots[i].buckets[j] = 0;
#endif
        }
    }

    // ===== COUNTER METHODS =====
    // Fast inline increment for hot path (no bounds check)
    inline void incrementCounter(uint8_t idx) {
        counters[idx].count++;
    }

    // Get counts since last report (and update for next interval)
    uint32_t getCounterInterval(uint8_t idx) {
        if (idx >= TIMING_TRACKER_MAX_COUNTERS) return 0;

        uint32_t count = counters[idx].count - counters[idx].lastReportCount;
        counters[idx].lastReportCount = counters[idx].count;
        counters[idx].lastReportTime = millis();
        return count;
    }

    uint32_t getCounterTotal(uint8_t idx) {
        if (idx >= TIMING_TRACKER_MAX_COUNTERS) return 0;
        return counters[idx].count;
    }

    void printCounterReport(uint8_t idx) {
        if (idx >= TIMING_TRACKER_MAX_COUNTERS) return;
        uint32_t intervalCount = getCounterInterval(idx);
        Serial.printf("[COUNTER] %s: %lu (total: %lu)\n",
                      COUNTER_NAMES[idx],
                      (unsigned long)intervalCount,
                      (unsigned long)counters[idx].count);
    }

    // Print multiple counters as a group with percentages
    void printCounterGroup(const uint8_t* indices, uint8_t count) {
        uint32_t total = 0;
        uint32_t values[TIMING_TRACKER_MAX_COUNTERS];

        // Gather interval counts
        for (uint8_t i = 0; i < count && i < TIMING_TRACKER_MAX_COUNTERS; i++) {
            values[i] = getCounterInterval(indices[i]);
            total += values[i];
        }

        // Print with percentages
        Serial.print("[COUNTER] ");
        for (uint8_t i = 0; i < count; i++) {
            float pct = (total > 0) ? (values[i] * 100.0f / total) : 0.0f;
            Serial.printf("%s: %lu (%.1f%%)", COUNTER_NAMES[indices[i]],
                          (unsigned long)values[i], pct);
            if (i < count - 1) Serial.print(", ");
        }
        Serial.printf(" | total: %lu\n", (unsigned long)total);
    }

    void resetCounter(uint8_t idx) {
        if (idx < TIMING_TRACKER_MAX_COUNTERS) {
            counters[idx].reset();
        }
    }

    // Legacy string-based methods for compatibility (slower, use in non-hot paths only)
    void markCycle(const String& component) { /* no-op for legacy calls */ }
    void startTiming(const String& function) { /* no-op for legacy calls */ }
    void endTiming(const String& function) { /* no-op for legacy calls */ }
    void printReport(const String& component) { /* no-op for legacy calls */ }
};

// Global instance
extern TimingTracker timingTracker;

#else // ENABLE_TIMING_TRACKER == 0

// Empty stub implementation when disabled
class TimingTracker {
public:
    inline void markCycle(uint8_t idx) {}
    inline void startTiming(uint8_t idx) {}
    inline void endTiming(uint8_t idx) {}
    inline float getFrequency(uint8_t idx) { return 0.0f; }
    inline uint32_t getAvgExecTime(uint8_t idx) { return 0; }
    inline uint32_t getMaxExecTime(uint8_t idx) { return 0; }
    inline uint32_t getMinExecTime(uint8_t idx) { return 0; }
#if ENABLE_TIMING_EXTENDED_STATS
    inline uint32_t getStdDevExecTime(uint8_t idx) { return 0; }
#endif
    inline uint32_t getCycleCount(uint8_t idx) { return 0; }
    inline void printReport(uint8_t idx) {}
    inline void printAllReports() {}
#if ENABLE_TIMING_HISTOGRAM
    inline void printHistogram(uint8_t idx) {}
    inline uint32_t getPercentile(uint8_t idx, uint8_t percentile) { return 0; }
    inline void printPercentiles(uint8_t idx) {}
#endif
    inline void reset(uint8_t idx) {}
    inline void resetAll() {}
    inline void resetMaxExecTime(uint8_t idx) {}
    inline void resetAllMaxExecTimes() {}
    inline void resetAllExecStats() {}

    // Counter stubs (no-op)
    inline void incrementCounter(uint8_t idx) {}
    inline uint32_t getCounterInterval(uint8_t idx) { return 0; }
    inline uint32_t getCounterTotal(uint8_t idx) { return 0; }
    inline void printCounterReport(uint8_t idx) {}
    inline void printCounterGroup(const uint8_t* indices, uint8_t count) {}
    inline void resetCounter(uint8_t idx) {}

    // Legacy string-based (no-op)
    inline void markCycle(const String& component) {}
    inline void startTiming(const String& function) {}
    inline void endTiming(const String& function) {}
    inline void printReport(const String& component) {}
};

// Empty global instance when disabled
extern TimingTracker timingTracker;

#endif // ENABLE_TIMING_TRACKER

// ===== TIMING MACROS =====
// Fast macros using array indices (for hot paths)

#if ENABLE_TIMING_TRACKER
#define TIMING_MARK_CYCLE_IDX(idx) timingTracker.markCycle(idx)
#define TIMING_START_IDX(idx) timingTracker.startTiming(idx)
#define TIMING_END_IDX(idx) timingTracker.endTiming(idx)
#define TIMING_PRINT_REPORT(idx) timingTracker.printReport(idx)
#define TIMING_PRINT_ALL() timingTracker.printAllReports()
#define COUNTER_INCREMENT(idx) timingTracker.incrementCounter(idx)
#define COUNTER_PRINT(idx) timingTracker.printCounterReport(idx)
#define COUNTER_PRINT_GROUP(indices, count) timingTracker.printCounterGroup(indices, count)
#else
#define TIMING_MARK_CYCLE_IDX(idx) do {} while(0)
#define TIMING_START_IDX(idx) do {} while(0)
#define TIMING_END_IDX(idx) do {} while(0)
#define TIMING_PRINT_REPORT(idx) do {} while(0)
#define TIMING_PRINT_ALL() do {} while(0)
#define COUNTER_INCREMENT(idx) do {} while(0)
#define COUNTER_PRINT(idx) do {} while(0)
#define COUNTER_PRINT_GROUP(indices, count) do {} while(0)
#endif

// Histogram macros
#if ENABLE_TIMING_TRACKER && ENABLE_TIMING_HISTOGRAM
#define TIMING_PRINT_HISTOGRAM(idx) timingTracker.printHistogram(idx)
#define TIMING_PRINT_PERCENTILES(idx) timingTracker.printPercentiles(idx)
#else
#define TIMING_PRINT_HISTOGRAM(idx) do {} while(0)
#define TIMING_PRINT_PERCENTILES(idx) do {} while(0)
#endif

// Legacy string-based macros (no-op - use index-based for hot paths)
#define TIMING_MARK_CYCLE(component) do {} while(0)
#define TIMING_START(function) do {} while(0)
#define TIMING_END(function) do {} while(0)
#define TIMING_SCOPED(function) do {} while(0)

// ===== TIMED EXECUTION MACROS =====
// These wrap function calls and time their execution using slot indices

#if ENABLE_TIMING_TRACKER

#define TIMED_CALL_IDX(idx, function_call) do { \
    timingTracker.startTiming(idx); \
    function_call; \
    timingTracker.endTiming(idx); \
} while(0)

#define TIMED_CALL_RETURN_IDX(idx, function_call) ({ \
    timingTracker.startTiming(idx); \
    auto _result = (function_call); \
    timingTracker.endTiming(idx); \
    _result; \
})

#else

#define TIMED_CALL_IDX(idx, function_call) do { function_call; } while(0)
#define TIMED_CALL_RETURN_IDX(idx, function_call) (function_call)

#endif

// Convenient wrapper macros
#define TIMED_VOID_IDX(idx, func, ...) TIMED_CALL_IDX(idx, func(__VA_ARGS__))
#define TIMED_FUNC_IDX(idx, func, ...) TIMED_CALL_RETURN_IDX(idx, func(__VA_ARGS__))
#define TIMED_METHOD_IDX(idx, object, method, ...) TIMED_CALL_IDX(idx, object.method(__VA_ARGS__))
#define TIMED_METHOD_RETURN_IDX(idx, object, method, ...) TIMED_CALL_RETURN_IDX(idx, object.method(__VA_ARGS__))

// Legacy wrapper macros (no timing, just execute)
#define TIMED_CALL(name, function_call) do { function_call; } while(0)
#define TIMED_CALL_RETURN(name, function_call) (function_call)
#define TIMED_VOID(name, func, ...) func(__VA_ARGS__)
#define TIMED_FUNC(name, func, ...) func(__VA_ARGS__)
#define TIMED_METHOD(name, object, method, ...) object.method(__VA_ARGS__)
#define TIMED_METHOD_RETURN(name, object, method, ...) object.method(__VA_ARGS__)

#endif // TIMING_TRACKER_H
