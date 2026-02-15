import 'package:app/models/exercise_config.dart';
import 'package:app/models/stance.dart';
import 'package:app/models/session/core/session.dart';
import 'package:app/models/session/core/device_info.dart';
import 'package:app/models/session/core/deadzone_sample.dart';
import 'package:app/models/session/core/home_position_sample.dart';
import 'package:app/models/session/core/orientation_sample.dart';
import 'package:app/models/session/segments/mode_transition.dart';

// This file provides test fixtures and is not a runnable test.
// ignore_for_file: avoid_classes_with_only_static_members

/// Test fixtures for Session and related models
class SessionFixtures {
  /// Generate test orientation samples
  static List<OrientationSample> generateOrientationSamples({
    int count = 10,
    int startTime = 0,
    int interval = 100,
  }) {
    return List.generate(
      count,
      (i) => OrientationSample(
        timestamp: startTime + (i * interval),
        pitch: 1.0 + (i * 0.1),
        roll: 2.0 + (i * 0.1),
        yaw: 3.0 + (i * 0.1),
      ),
    );
  }

  /// Generate test deadzone samples
  static List<DeadzoneSample> generateDeadzoneSamples({
    int count = 3,
    int startTime = 0,
    int interval = 1000,
  }) {
    return List.generate(
      count,
      (i) => DeadzoneSample(
        timestamp: startTime + (i * interval),
        pitchThreshold: 10.0 + (i * 5.0),
        rollThreshold: 10.0 + (i * 5.0),
      ),
    );
  }

  /// Generate test home position samples
  static List<HomePositionSample> generateHomePositionSamples({
    int count = 2,
    int startTime = 0,
    int interval = 5000,
  }) {
    return List.generate(
      count,
      (i) => HomePositionSample(
        timestamp: startTime + (i * interval),
        pitchOffset: i * 0.5,
        rollOffset: i * 0.3,
        yawOffset: i * 0.1,
      ),
    );
  }

  /// Generate test mode transitions
  static List<ModeTransition> generateModeTransitions({
    int count = 2,
    int startTime = 0,
    int interval = 10000,
  }) {
    return List.generate(
      count,
      (i) => ModeTransition(
        fromMode: i,
        toMode: i + 1,
        sampleIndex: i * 100,
        timestamp: startTime + (i * interval),
        reason: i == 0 ? 'duration' : 'user',
      ),
    );
  }

  /// Generate a test ExerciseConfig
  static ExerciseConfig generateTestConfig({
    String? name,
    int maxDurationMs = 10000,
  }) {
    return ExerciseConfig(
      name: name ?? 'Test Exercise',
      segments: [
        ExerciseSegment(
          maxDurationMs: maxDurationMs,
          audioConfig: AudioConfig.defaults(),
        ),
      ],
    );
  }

  /// Generate a complete Session with all data types
  static Session generateSession({
    int sampleCount = 10,
    bool includeDeadzone = true,
    bool includeHomePosition = true,
    bool includeModeTransitions = true,
    DateTime? recordingStartTime,
    DateTime? recordingEndTime,
    ExerciseConfig? executedConfig,
    Orientation? homePosition,
    DeviceInfo? deviceInfo,
    Stance? stance,
  }) {
    final start = recordingStartTime ?? DateTime.now();
    final end = recordingEndTime ?? start.add(const Duration(seconds: 10));

    return Session(
      recordingStartTime: start,
      recordingEndTime: end,
      actualDurationMs: end.difference(start).inMilliseconds,
      executedConfig: executedConfig ?? generateTestConfig(),
      homePosition: homePosition ?? const Orientation(pitch: 0.0, roll: 0.0, yaw: 0.0),
      deviceInfo: deviceInfo ?? const DeviceInfo(
        firmwareVersion: '2.0.0',
        hardwareVersion: '1.0.0',
      ),
      stance: stance,
      orientation: generateOrientationSamples(count: sampleCount),
      deadzone: includeDeadzone ? generateDeadzoneSamples() : [],
      homePositionHistory: includeHomePosition ? generateHomePositionSamples() : [],
      modeTransitions: includeModeTransitions ? generateModeTransitions() : [],
    );
  }

  /// Generate a minimal Session with only required fields
  static Session generateMinimalSession() {
    final now = DateTime.now();
    return Session(
      recordingStartTime: now,
      recordingEndTime: now.add(const Duration(seconds: 1)),
      actualDurationMs: 1000,
      executedConfig: ExerciseConfig(
        name: 'Minimal Exercise',
        segments: [ExerciseSegment(maxDurationMs: 1000)],
      ),
      homePosition: const Orientation(pitch: 0.0, roll: 0.0, yaw: 0.0),
      deviceInfo: const DeviceInfo(
        firmwareVersion: '1.0.0',
        hardwareVersion: '1.0.0',
      ),
      orientation: [
        const OrientationSample(timestamp: 0, pitch: 0.0, roll: 0.0, yaw: 0.0),
      ],
    );
  }

  /// Generate a Session for specific test scenarios
  static Session generateSessionForUploadTest({
    String sessionId = 'upload-test-session',
  }) {
    final now = DateTime.now();
    return Session(
      recordingStartTime: now,
      recordingEndTime: now.add(const Duration(seconds: 10)),
      actualDurationMs: 10000,
      executedConfig: generateTestConfig(),
      homePosition: const Orientation(pitch: 0.0, roll: 0.0, yaw: 0.0),
      deviceInfo: const DeviceInfo(
        firmwareVersion: '2.0.0',
        hardwareVersion: '1.0.0',
      ),
      orientation: generateOrientationSamples(count: 5),
      deadzone: generateDeadzoneSamples(count: 2),
      homePositionHistory: generateHomePositionSamples(count: 1),
      modeTransitions: generateModeTransitions(count: 1),
    );
  }

  /// Generate multiple sessions for batch upload testing
  static List<Session> generateBatchSessions({
    int count = 3,
  }) {
    return List.generate(
      count,
      (i) {
        final now = DateTime.now();
        return Session(
          recordingStartTime: now,
          recordingEndTime: now.add(const Duration(seconds: 10)),
          actualDurationMs: 10000,
          executedConfig: generateTestConfig(name: 'Batch Test $i'),
          homePosition: const Orientation(pitch: 0.0, roll: 0.0, yaw: 0.0),
          deviceInfo: const DeviceInfo(
            firmwareVersion: '2.0.0',
            hardwareVersion: '1.0.0',
          ),
          orientation: generateOrientationSamples(count: 3),
          deadzone: i == 0 ? generateDeadzoneSamples(count: 1) : [],
          homePositionHistory: i == 1 ? generateHomePositionSamples(count: 1) : [],
          modeTransitions: i == 2 ? generateModeTransitions(count: 1) : [],
        );
      },
    );
  }

  /// Generate CSV content for testing CSV parsing
  static String generateCsvContent({
    int sampleCount = 5,
    bool includeMetadata = true,
  }) {
    final buffer = StringBuffer();

    if (includeMetadata) {
      buffer.writeln('# Start of session');
      buffer.writeln('# Exercise: Test Exercise');
      buffer.writeln('# home_position:0:0.0:0.0:0.0');
      buffer.writeln('# deadzone_update:0:10.0:10.0');
    }

    buffer.writeln('timestamp_ms,pitch_deg,roll_deg,yaw_deg');

    for (int i = 0; i < sampleCount; i++) {
      final timestamp = i * 100;
      final pitch = 1.0 + (i * 0.1);
      final roll = 2.0 + (i * 0.1);
      final yaw = 3.0 + (i * 0.1);
      buffer.writeln('$timestamp,$pitch,$roll,$yaw');
    }

    if (includeMetadata) {
      buffer.writeln('# End of session');
    }

    return buffer.toString();
  }
}
