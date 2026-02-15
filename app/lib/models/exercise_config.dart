import 'dart:convert';
import 'audio_config.dart';
import 'deadzone_config.dart';
import 'end_conditions/end_event.dart';
import 'end_conditions/stability_end_event.dart';
import 'end_conditions/jump_landing_end_event.dart';
import 'timing_config.dart';
import 'haptic_config.dart';
import 'stream_mode.dart';
import 'home_config.dart';
import 'home_movement_config.dart';

// Re-export AudioConfig, HapticConfig and related types for convenience
export 'audio_config.dart';
export 'haptic_config.dart';

class MetronomeBeat {
  final int atMs;
  final double toneHz;
  final int durationMs;

  const MetronomeBeat({
    required this.atMs,
    required this.toneHz,
    this.durationMs = 100, // Default 100ms per spec
  });

  Map<String, dynamic> toJson() {
    return {
      'at_ms': atMs,
      'tone_hz': toneHz,
      'duration_ms': durationMs,
    };
  }

  factory MetronomeBeat.fromJson(Map<String, dynamic> json) {
    return MetronomeBeat(
      atMs: json['at_ms'] as int,
      toneHz: (json['tone_hz'] as num).toDouble(),
      durationMs: json['duration_ms'] as int? ?? 100, // Default 100ms
    );
  }

  @override
  bool operator ==(Object other) =>
      identical(this, other) ||
      other is MetronomeBeat &&
          runtimeType == other.runtimeType &&
          atMs == other.atMs &&
          toneHz == other.toneHz &&
          durationMs == other.durationMs;

  @override
  int get hashCode => atMs.hashCode ^ toneHz.hashCode ^ durationMs.hashCode;
}

class MetronomeConfig {
  final int periodMs;
  final List<MetronomeBeat> beats;

  const MetronomeConfig({this.periodMs = 0, required this.beats});

  Map<String, dynamic> toJson() {
    final json = <String, dynamic>{
      'beats': beats.map((b) => b.toJson()).toList(),
    };
    // Only include period_ms if > 0 (spec: optional, and when present must be > 0)
    if (periodMs > 0) {
      json['period_ms'] = periodMs;
    }
    return json;
  }

  factory MetronomeConfig.fromJson(Map<String, dynamic> json) {
    return MetronomeConfig(
      periodMs: json['period_ms'] as int? ?? 0, // Default 0 = single-shot
      beats: (json['beats'] as List)
          .map((b) => MetronomeBeat.fromJson(b as Map<String, dynamic>))
          .toList(),
    );
  }

  bool get isValid {
    // Must have 1-4 beats
    if (beats.isEmpty || beats.length > 4) return false;

    for (final beat in beats) {
      // atMs can be 0 (immediate beat), toneHz must be in range 50-3000 Hz
      if (beat.toneHz < 50 || beat.toneHz > 3000) return false;

      // If periodMs > 0, beat times must be within the period
      if (periodMs > 0 && beat.atMs >= periodMs) return false;

      // Validate duration range (10-1000ms per spec)
      if (beat.durationMs < 10 || beat.durationMs > 1000) return false;
    }

    return true;
  }

  @override
  bool operator ==(Object other) =>
      identical(this, other) ||
      other is MetronomeConfig &&
          runtimeType == other.runtimeType &&
          periodMs == other.periodMs &&
          beats.length == other.beats.length &&
          beats.every((b) => other.beats.contains(b));

  @override
  int get hashCode => periodMs.hashCode ^ beats.hashCode;
}

class StreamingConfig {
  final StreamMode orientation;
  final StreamMode homePosition;
  final StreamMode deadzone;

  const StreamingConfig({
    this.orientation = const StreamMode(live: true),
    this.homePosition = const StreamMode(),
    this.deadzone = const StreamMode(),
  });

  Map<String, dynamic> toJson() {
    return {
      'orientation': orientation.toJson(),
      'home': homePosition.toJson(),
      'deadzone': deadzone.toJson(),
    };
  }

  factory StreamingConfig.fromJson(Map<String, dynamic> json) {
    return StreamingConfig(
      orientation: StreamMode.fromJson(json['orientation'] ?? {}),
      homePosition: StreamMode.fromJson(json['home'] ?? {}),
      deadzone: StreamMode.fromJson(json['deadzone'] ?? {}),
    );
  }

  @override
  bool operator ==(Object other) =>
      identical(this, other) ||
      other is StreamingConfig &&
          runtimeType == other.runtimeType &&
          orientation == other.orientation &&
          homePosition == other.homePosition &&
          deadzone == other.deadzone;

  @override
  int get hashCode =>
      orientation.hashCode ^ homePosition.hashCode ^ deadzone.hashCode;
}

/// A segment within an exercise configuration that defines feedback behavior
/// for a specific duration of an exercise.
class ExerciseSegment {
  int maxDurationMs;
  List<EndEvent> endEvents;

  // Audio parameters (null = audio disabled)
  AudioConfig? audioConfig;
  int latencyMs;

  // Haptic parameters (null = haptic disabled)
  HapticConfig? hapticConfig;

  // Metronome parameters
  bool metronomeEnabled;
  MetronomeConfig? metronomeConfig;

  // Deadzone parameters
  DeadzoneConfig? deadzoneConfig;

  // Streaming configuration
  StreamingConfig? streamingConfig;

  // Home movement configuration
  HomeMovementConfig? homeMovementConfig;

  ExerciseSegment({
    this.maxDurationMs = 30000,
    this.endEvents = const <EndEvent>[],
    this.audioConfig,
    this.latencyMs = 0,
    this.hapticConfig,
    this.metronomeEnabled = false,
    this.metronomeConfig,
    this.deadzoneConfig,
    this.streamingConfig,
    this.homeMovementConfig,
  });

  // Haptic configuration helpers
  bool get isHapticEnabled => hapticConfig != null;

  // Audio configuration helpers
  bool get isAudioEnabled => audioConfig != null;
  bool get audioEnabled => audioConfig != null; // For JSON compatibility
  double get audioGain => audioConfig?.gain ?? 1.0;

  AudioConfig get audio => audioConfig ?? AudioConfig.defaults();

  void enableAudio({double gain = 1.0}) {
    audioConfig = AudioConfig.defaults().copyWith(gain: gain);
  }

  void disableAudio() {
    audioConfig = null;
  }

  Map<String, dynamic> toJson() {
    final json = <String, dynamic>{'max_duration_ms': maxDurationMs};

    // Only include non-default values to minimize JSON size
    if (endEvents.isNotEmpty) {
      json['end_conditions'] = endEvents.map((event) => event.toJson()).toList();
    }

    // Include nested audio configuration if enabled
    if (audioConfig != null) {
      json['audio'] = audioConfig!.toJson();
    }

    json['latency_ms'] = latencyMs;

    // Include haptic configuration if enabled
    if (hapticConfig != null) {
      json['haptic'] = hapticConfig!.toJson();
    }

    // Include deadzone configuration if present
    if (deadzoneConfig != null) {
      json['deadzone'] = deadzoneConfig!.toJson();
    }

    // Include metronome configuration if enabled
    if (metronomeEnabled && metronomeConfig != null) {
      json['metronome'] = metronomeConfig!.toJson();
    }

    // Include streaming configuration if present
    if (streamingConfig != null) {
      json['streaming'] = streamingConfig!.toJson();
    }

    // Include home movement configuration if present
    if (homeMovementConfig != null) {
      json['home_movement'] = homeMovementConfig!.toJson();
    }

    return json;
  }

  factory ExerciseSegment.fromJson(Map<String, dynamic> json) {
    DeadzoneConfig? deadzoneConfig;
    if (json.containsKey('deadzone') && json['deadzone'] != null) {
      deadzoneConfig = DeadzoneConfig.fromJson(
        json['deadzone'] as Map<String, dynamic>,
      );
    }

    StreamingConfig? streamingConfig;
    if (json.containsKey('streaming') && json['streaming'] != null) {
      streamingConfig = StreamingConfig.fromJson(
        json['streaming'] as Map<String, dynamic>,
      );
    }

    // Handle audio configuration
    AudioConfig? audioConfig;
    if (json.containsKey('audio') && json['audio'] != null) {
      audioConfig = AudioConfig.fromJson(json['audio'] as Map<String, dynamic>);
    } else if (json['audio_enabled'] == true) {
      // Legacy format - use defaults with custom gain if provided
      audioConfig = AudioConfig.defaults().copyWith(
        gain: (json['audio_gain'] as num?)?.toDouble() ?? 1.0,
      );
    }

    // Handle haptic configuration
    HapticConfig? hapticConfig;
    if (json.containsKey('haptic') && json['haptic'] != null) {
      hapticConfig =
          HapticConfig.fromJson(json['haptic'] as Map<String, dynamic>);
    } else if (json['tactile_enabled'] == true) {
      // Legacy format - use defaults
      hapticConfig = HapticConfig.defaults();
    }

    // Handle home movement configuration
    HomeMovementConfig? homeMovementConfig;
    if (json.containsKey('home_movement') && json['home_movement'] != null) {
      homeMovementConfig = HomeMovementConfig.fromJson(
        json['home_movement'] as Map<String, dynamic>,
      );
    }

    return ExerciseSegment(
      maxDurationMs: json['max_duration_ms'] as int? ?? 30000,
      endEvents: _parseEndEvents(json['end_conditions'] as List? ?? []),
      audioConfig: audioConfig,
      latencyMs: json['latency_ms'] as int? ?? 0,
      hapticConfig: hapticConfig,
      metronomeEnabled: json.containsKey('metronome'),
      metronomeConfig: json.containsKey('metronome')
          ? MetronomeConfig.fromJson(json['metronome'] as Map<String, dynamic>)
          : null,
      deadzoneConfig: deadzoneConfig,
      streamingConfig: streamingConfig,
      homeMovementConfig: homeMovementConfig,
    );
  }

  /// Parse end events from JSON array (supporting object-based format)
  static List<EndEvent> _parseEndEvents(List<dynamic> endEventsJson) {
    final events = <EndEvent>[];

    for (final eventJson in endEventsJson) {
      if (eventJson is Map<String, dynamic>) {
        // Object-based format
        final type = eventJson['type'] as String?;
        if (type == 'stability') {
          final event = StabilityEndEvent.fromJson(eventJson);
          if (event != null) events.add(event);
        } else if (type == 'jump_landing') {
          final event = JumpLandingEndEvent.fromJson(eventJson);
          if (event != null) events.add(event);
        }
      }
      // Note: String-based format is no longer supported
    }

    return events;
  }

  // Convenience constructors for common modes
  factory ExerciseSegment.continuous({
    int durationMs = 30000,
    double audioGain = 1.0,
    AudioConfig? audioConfig,
    int latencyMs = 0,
    HapticConfig? hapticConfig,
    DeadzoneConfig? deadzoneConfig,
  }) {
    return ExerciseSegment(
      maxDurationMs: durationMs,
      audioConfig:
          audioConfig ?? AudioConfig.defaults().copyWith(gain: audioGain),
      latencyMs: latencyMs,
      hapticConfig: hapticConfig,
      deadzoneConfig: deadzoneConfig,
      streamingConfig: StreamingConfig(
        orientation: StreamMode.both(),
        homePosition: StreamMode.both(),
        deadzone: StreamMode.both(),
      ),
    );
  }

  factory ExerciseSegment.trackingOnly({
    int durationMs = 30000,
    int latencyMs = 0,
    HapticConfig? hapticConfig,
    DeadzoneConfig? deadzoneConfig,
  }) {
    return ExerciseSegment(
      maxDurationMs: durationMs,
      audioConfig: null, // No audio for tracking-only
      latencyMs: latencyMs,
      hapticConfig: hapticConfig,
      deadzoneConfig: deadzoneConfig,
    );
  }

  factory ExerciseSegment.rest({
    int durationMs = 10000,
    int latencyMs = 0,
    HapticConfig? hapticConfig,
    DeadzoneConfig? deadzoneConfig,
  }) {
    return ExerciseSegment(
      maxDurationMs: durationMs,
      audioConfig: null, // No audio for rest
      latencyMs: latencyMs,
      hapticConfig: hapticConfig,
      deadzoneConfig: deadzoneConfig,
    );
  }
}

/// Configuration sent to the VestiCore device to control feedback behavior.
///
/// This class represents the complete exercise configuration including:
/// - Exercise metadata (name, description, countdown)
/// - Timing settings for IMU, output rates, and change thresholds
/// - Home position tracking configuration
/// - One or more segments defining feedback behavior
class ExerciseConfig {
  String name;
  String description;
  int userId;
  int countdownSec;
  int repetitions;
  TimingConfig timing;
  List<ExerciseSegment> segments;
  HomeConfig? homeConfig;

  ExerciseConfig({
    required this.name,
    this.description = '',
    this.userId = 0,
    this.countdownSec = 0,
    this.repetitions = 1,
    this.timing = const TimingConfig(),
    this.segments = const [],
    this.homeConfig,
  });

  Map<String, dynamic> toJson() {
    final json = <String, dynamic>{
      'name': name,
      'segments': segments.map((segment) => segment.toJson()).toList(),
    };

    // Only include non-default values to minimize JSON size
    if (description.isNotEmpty && description.trim().isNotEmpty) {
      json['description'] = description;
    }

    // Include user_id (device firmware expects this field)
    json['user_id'] = userId;

    json['countdown_sec'] = countdownSec;

    // Only include repetitions if it's not the default value of 1
    if (repetitions != 1) {
      json['repetitions'] = repetitions;
    }

    // Include home config if present
    if (homeConfig != null) {
      json['home'] = homeConfig!.toJson();
    }

    // Include timing configuration
    json['timing'] = timing.toJson();

    return json;
  }

  String toJsonString() {
    return jsonEncode(toJson());
  }

  factory ExerciseConfig.fromJson(Map<String, dynamic> json) {
    // Parse timing configuration if present
    TimingConfig timingConfig = const TimingConfig();
    if (json.containsKey('timing') && json['timing'] is Map) {
      timingConfig =
          TimingConfig.fromJson(json['timing'] as Map<String, dynamic>);
    }

    return ExerciseConfig(
      name: json['name'] as String? ?? 'Custom Exercise',
      description: json['description'] as String? ?? '',
      userId: json['user_id'] as int? ?? 0,
      countdownSec: json['countdown_sec'] as int? ?? 0,
      repetitions: json['repetitions'] as int? ?? 1,
      timing: timingConfig,
      segments: (json['segments'] as List?)
              ?.map(
                (segment) =>
                    ExerciseSegment.fromJson(segment as Map<String, dynamic>),
              )
              .toList() ??
          [],
      homeConfig: json['home'] != null
          ? HomeConfig.fromJson(json['home'] as Map<String, dynamic>)
          : null,
    );
  }

  factory ExerciseConfig.fromJsonString(String jsonString) {
    final json = jsonDecode(jsonString) as Map<String, dynamic>;
    return ExerciseConfig.fromJson(json);
  }

  int getMaxDuration() {
    return (countdownSec * 1000) +
        segments.fold(0, (sum, segment) => sum + segment.maxDurationMs);
  }

  bool isValid() {
    return name.isNotEmpty && segments.isNotEmpty;
  }

  /// Creates an intermittent feedback pattern by alternating between active and rest phases
  /// Active phase: Normal audio feedback
  /// Rest phase: Large deadzone (fall prevention only)
  /// Uses exact phase durations - total exercise duration will be close to but may not exactly match totalDurationMs
  static List<ExerciseSegment> createIntermittentPattern({
    required int totalDurationMs,
    required int fullFeedbackDurationMs,
    required int minimalFeedbackDurationMs,
    double audioGain = 1.0,
    AudioConfig? activeAudioConfig,
    AudioConfig? restAudioConfig,
    double activeDeadZone = 5.0,
    double restDeadZone = 7.0, // Large deadzone for fall prevention
  }) {
    List<ExerciseSegment> segments = [];
    int currentDuration = 0;
    bool isActivePhase = true;

    // Default active config with full feedback
    final effectiveActiveConfig =
        activeAudioConfig ?? AudioConfig.defaults().copyWith(gain: audioGain);

    // Default rest config with same settings as active (fall prevention through audio feedback)
    final effectiveRestConfig =
        restAudioConfig ?? AudioConfig.defaults().copyWith(gain: audioGain);

    // Create complete cycles until we would exceed the total duration
    while (currentDuration < totalDurationMs) {
      if (isActivePhase) {
        // Active phase with full feedback
        segments.add(
          ExerciseSegment.continuous(
            durationMs: fullFeedbackDurationMs,
            audioConfig: effectiveActiveConfig,
            deadzoneConfig: DeadzoneConfig.pitchRoll(
              config: DeadzoneAxisConfig.static(initSizeDeg: activeDeadZone),
              shape: DeadzoneShape.ellipse,
            ),
          ),
        );
        currentDuration += fullFeedbackDurationMs;
      } else {
        // Rest phase with minimal feedback (fall prevention)
        segments.add(
          ExerciseSegment.continuous(
            durationMs: minimalFeedbackDurationMs,
            audioConfig: effectiveRestConfig,
            deadzoneConfig: DeadzoneConfig.pitchRoll(
              config: DeadzoneAxisConfig.static(initSizeDeg: restDeadZone),
              shape: DeadzoneShape.ellipse,
            ),
          ),
        );
        currentDuration += minimalFeedbackDurationMs;
      }

      isActivePhase = !isActivePhase;
    }

    return segments;
  }
}

