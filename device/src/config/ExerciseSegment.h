#ifndef EXERCISE_SEGMENT_H
#define EXERCISE_SEGMENT_H

#if defined(UNIT_TEST_BUILD) && !defined(ARDUINO)
#include "../../test/mocks/ArduinoMock.h"
#else
#include "../compat/ArduinoCompat.h"
#endif

#include <vector>
#include <ArduinoJson.h>
#include "AudioConfig.h"
#include "../streaming/StreamMode.h"
#include "../feedback/Metronome.h"
#include "DeadzoneConfig.h"
#include "HapticConfig.h"
#include "HomeMovementConfig.h"
#include "IConfig.h"
#include "JumpLandingParams.h"

/**
 * Structure to hold parsed stability event parameters
 */
struct StabilityEvent {
    uint32_t ema_tc_ms = 0;             // EMA time constant in milliseconds for variance calculation
    float pitch_threshold_deg = 0.0f;   // Standard deviation threshold for pitch (degrees)
    float roll_threshold_deg = 0.0f;    // Standard deviation threshold for roll (degrees)
};

/**
 * EndEvent type enumeration for object-based end events
 */
enum class EndEventType {
    STABILITY,
    JUMP_LANDING,
    TIME_LIMIT,
    USER_TRIGGER
};

/**
 * Parameters for stability end events
 */
struct StabilityParams {
    uint32_t ema_tc_ms = 0;             // EMA time constant for variance calculation (ms)
    float pitch_threshold_deg = 0.0f;   // Standard deviation threshold for pitch (degrees, 0 = disabled)
    float roll_threshold_deg = 0.0f;    // Standard deviation threshold for roll (degrees, 0 = disabled)
};

/**
 * Object-based end event structure
 */
struct EndEvent {
    EndEventType type = EndEventType::STABILITY;

    // Use a struct instead of union to avoid constructor complexity while maintaining access
    struct {
        StabilityParams stability;
        JumpLandingParams jumpLanding;
    } params;

    // Default constructor
    EndEvent() = default;

    // Constructor for specific type
    explicit EndEvent(EndEventType t) : type(t) {}
};

/**
 * ExerciseSegment represents a single segment of an exercise with its own parameters
 */
struct ExerciseSegment {

    // Duration and event-based endings
    uint32_t max_duration_ms = 30000;  // Maximum duration (default 30s)
    std::vector<EndEvent> end_conditions;  // Object-based end conditions

    // Audio parameters (nullptr = audio disabled)
    AudioConfig* audio_config = nullptr;

    // Deadzone parameters (nullptr = deadzone disabled)
    DeadzoneConfig* deadzone_config = nullptr;

    uint32_t latency_ms = 0;       // Audio feedback latency in milliseconds (0 = no latency)

    // Metronome configuration (nullptr = metronome disabled)
    MetronomeConfig* metronome_config = nullptr;

    // Haptic parameters (nullptr = haptic disabled)
    HapticConfig* haptic_config = nullptr;

    // Home movement configuration (nullptr = home movement disabled)
    HomeMovementConfig* home_movement_config = nullptr;

    // Streaming configuration for each data type
    struct StreamingConfig {
        StreamMode orientation;
        StreamMode home_position;
        StreamMode deadzone;
    } streaming;

    // Streaming mode accessors
    StreamMode getOrientationStreamMode() const;
    StreamMode getHomeStreamMode() const;
    StreamMode getDeadZoneStreamMode() const;

    // Streaming mode setters
    void setOrientationStreamMode(const StreamMode& mode);
    void setHomeStreamMode(const StreamMode& mode);
    void setDeadZoneStreamMode(const StreamMode& mode);

    // Audio configuration helpers
    bool isAudioEnabled() const { return audio_config != nullptr; }
    const AudioConfig* getAudioConfig() const { return audio_config; }
    void setAudioConfig(const AudioConfig& config) {
        delete audio_config;
        audio_config = new AudioConfig(config);
    }
    void disableAudio() {
        delete audio_config;
        audio_config = nullptr;
    }

    // Deadzone configuration helpers
    bool isDeadzoneEnabled() const { return deadzone_config != nullptr; }
    DeadzoneConfig getDeadzoneConfig() const { return deadzone_config ? *deadzone_config : DeadzoneConfig(); }
    void setDeadzoneConfig(const DeadzoneConfig& config) {
        delete deadzone_config;
        deadzone_config = new DeadzoneConfig(config);
    }
    void disableDeadzone() {
        delete deadzone_config;
        deadzone_config = nullptr;
    }

    // Metronome configuration helpers
    bool isMetronomeEnabled() const { return metronome_config != nullptr; }
    MetronomeConfig getMetronomeConfig() const { return metronome_config ? *metronome_config : MetronomeConfig(); }
    void setMetronomeConfig(const MetronomeConfig& config) {
        delete metronome_config;
        metronome_config = new MetronomeConfig(config);
    }
    void disableMetronome() {
        delete metronome_config;
        metronome_config = nullptr;
    }

    // Haptic configuration helpers
    bool isHapticEnabled() const { return haptic_config != nullptr; }
    HapticConfig getHapticConfig() const { return haptic_config ? *haptic_config : HapticConfig(); }
    void setHapticConfig(const HapticConfig& config) {
        delete haptic_config;
        haptic_config = new HapticConfig(config);
    }
    void disableHaptic() {
        delete haptic_config;
        haptic_config = nullptr;
    }

    // Home movement configuration helpers
    bool isHomeMovementEnabled() const { return home_movement_config != nullptr; }
    const HomeMovementConfig* getHomeMovementConfig() const { return home_movement_config; }
    void setHomeMovementConfig(const HomeMovementConfig& config) {
        delete home_movement_config;
        home_movement_config = new HomeMovementConfig(config);
    }
    void disableHomeMovement() {
        delete home_movement_config;
        home_movement_config = nullptr;
    }

    // Constructors and destructor
    ExerciseSegment() = default;  // Default constructor
    ~ExerciseSegment() {
        delete audio_config;
        delete deadzone_config;
        delete metronome_config;
        delete haptic_config;
        delete home_movement_config;
    }

    // Copy constructor
    ExerciseSegment(const ExerciseSegment& other)
        : max_duration_ms(other.max_duration_ms),
          end_conditions(other.end_conditions),
          audio_config(other.audio_config ? new AudioConfig(*other.audio_config) : nullptr),
          deadzone_config(other.deadzone_config ? new DeadzoneConfig(*other.deadzone_config) : nullptr),
          latency_ms(other.latency_ms),
          metronome_config(other.metronome_config ? new MetronomeConfig(*other.metronome_config) : nullptr),
          haptic_config(other.haptic_config ? new HapticConfig(*other.haptic_config) : nullptr),
          home_movement_config(other.home_movement_config ? new HomeMovementConfig(*other.home_movement_config) : nullptr),
          streaming(other.streaming) {}

    // Assignment operator
    ExerciseSegment& operator=(const ExerciseSegment& other) {
        if (this != &other) {
            delete audio_config;
            delete deadzone_config;
            delete metronome_config;
            delete haptic_config;
            delete home_movement_config;
            max_duration_ms = other.max_duration_ms;
            end_conditions = other.end_conditions;
            audio_config = other.audio_config ? new AudioConfig(*other.audio_config) : nullptr;
            deadzone_config = other.deadzone_config ? new DeadzoneConfig(*other.deadzone_config) : nullptr;
            latency_ms = other.latency_ms;
            metronome_config = other.metronome_config ? new MetronomeConfig(*other.metronome_config) : nullptr;
            haptic_config = other.haptic_config ? new HapticConfig(*other.haptic_config) : nullptr;
            home_movement_config = other.home_movement_config ? new HomeMovementConfig(*other.home_movement_config) : nullptr;
            streaming = other.streaming;
        }
        return *this;
    }

    // Event parsing
    void parseEndEvents(const JsonObjectConst& json);

    // Audio parsing
    void parseAudio(const JsonObjectConst& json);

    // Deadzone parsing
    void parseDeadzone(const JsonObjectConst& json);

    // Metronome parsing
    void parseMetronome(const JsonObjectConst& json);

    // Haptic parsing
    void parseHaptic(const JsonObjectConst& json);

    // Home movement parsing
    void parseHomeMovement(const JsonObjectConst& json);

    // Streaming parsing
    void parseStreaming(const JsonObjectConst& json);

    // JSON serialization
    String toJSON() const;
    static ExerciseSegment fromJSON(const JsonObjectConst& json);
    bool isValid() const;
};

// Helper functions for EndEvent JSON serialization/deserialization
String endEventTypeToString(EndEventType type);
EndEventType stringToEndEventType(const String& typeStr);
String endEventToJSON(const EndEvent& event);
bool endEventFromJSON(const JsonObjectConst& json, EndEvent& event);

#endif // EXERCISE_SEGMENT_H
