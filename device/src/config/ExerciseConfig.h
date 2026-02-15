#ifndef EXERCISE_CONFIG_H
#define EXERCISE_CONFIG_H

#if defined(UNIT_TEST_BUILD) && !defined(ARDUINO)
#include "../../test/mocks/ArduinoMock.h"
#else
#include "../compat/ArduinoCompat.h"
#endif

#include <vector>
#include <ArduinoJson.h>
#include "ExerciseSegment.h"
#include "HomeConfig.h"
#include "HomeMovementConfig.h"
#include "TimingConfig.h"
#include "../streaming/StreamMode.h"
#include "config.h"

/**
 * ExerciseConfig represents a complete exercise composed of multiple segments
 */
struct ExerciseConfig {
    // Protocol schema version - identifies JSON format version
    // Default "1.0" for backward compatibility with unversioned configs
    String protocolSchemaVersion = "1.0";

    // User identification
    uint32_t userId = 0;  // User identifier for calibration loading (required for exercises)

    // Exercise metadata
    String name = "Custom Exercise";
    String description = "";

    // Countdown configuration
    uint16_t countdown_sec = 0;  // Countdown duration in seconds (0 = no countdown)

    // Repeat configuration
    uint8_t repetitions = 1;  // Number of times to repeat the entire segment sequence

    // Home position configuration
    HomeConfig home;  // Home position adaptation settings

    // Timing configuration
    TimingConfig timing;  // IMU sampling, output rates, and change thresholds

    // Linear sequence of exercise segments
    std::vector<ExerciseSegment> segments;

    // Calculate total maximum duration
    uint32_t getMaxDuration() const;

    // Get streaming mode for a specific stream type (uses first segment's config)
    StreamMode getStreamingMode(const String& streamType) const;

    // Get combined streaming configuration from all segments
    // Properly combines live and record flags across segments
    ExerciseSegment::StreamingConfig getCombinedStreamingConfig() const;

    // JSON serialization
    String toJSON() const;
    static ExerciseConfig fromJSON(const String& json);
    static ExerciseConfig fromJSON(const JsonDocument& doc);
    bool isValid() const;
};

#endif // EXERCISE_CONFIG_H
