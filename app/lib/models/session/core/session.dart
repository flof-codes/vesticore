import 'package:app/models/session/segments/mode_transition.dart';
import 'package:app/models/session/segments/session_segment.dart';
import 'package:app/models/exercise.dart';
import 'package:app/models/exercise_config.dart';
import 'package:app/models/stance.dart';
import 'console_message.dart';
import 'device_info.dart';
import 'orientation_sample.dart';
import 'deadzone_sample.dart';
import 'home_position_sample.dart';
import 'package:app/services/debug_service.dart';

class Session {
  final String id = DateTime.now().microsecondsSinceEpoch.toString();

  // ==================== TIMING ====================

  /// When the recording started
  final DateTime recordingStartTime;

  /// When the recording ended
  final DateTime recordingEndTime;

  /// Actual duration of the exercise in milliseconds
  final int actualDurationMs;

  // ==================== CONFIGURATION ====================

  /// The exercise configuration that was executed
  final ExerciseConfig executedConfig;

  /// Home position calibration (pitch, roll, yaw offsets)
  final Orientation homePosition;

  // ==================== DEVICE INFO ====================

  /// Device hardware/firmware information
  final DeviceInfo deviceInfo;

  // ==================== EXERCISE REFERENCE ====================

  /// Reference to the Exercise that was executed (null for ad-hoc live feedback)
  final Exercise? exercise;

  /// Template values used when resolving an exercise template
  final Map<String, String>? templateValues;

  /// Stance used during the exercise
  final Stance? stance;

  // ==================== SENSOR DATA ====================

  final List<OrientationSample> orientation;
  final List<DeadzoneSample> deadzone;
  final List<HomePositionSample> homePositionHistory;
  final List<ModeTransition> modeTransitions;

  final List<ConsoleMessage> consoleLog;

  List<SessionSegment> _segmentsCache = [];

  Session({
    required this.recordingStartTime,
    required this.recordingEndTime,
    required this.actualDurationMs,
    required this.executedConfig,
    required this.homePosition,
    required this.deviceInfo,
    this.exercise,
    this.templateValues,
    this.stance,
    required this.orientation,
    this.deadzone = const [],
    this.homePositionHistory = const [],
    this.modeTransitions = const [],
    this.consoleLog = const [],
  });

  List<SessionSegment> get segments {
    if (_segmentsCache.isEmpty && executedConfig.segments.isNotEmpty) {
      _segmentsCache = _buildModeSegments();
    }
    return _segmentsCache;
  }

  List<SessionSegment> _buildModeSegments() {
    debugService.debug('Building mode segments...', category: DebugService.session);
    final segments = <SessionSegment>[];
    final configModes = executedConfig.segments;
    final configModesRepeat = executedConfig.repetitions;
    debugService.debug('Config modes: ${configModes.length}', category: DebugService.session);
    debugService.debug('Config modes repetitions: $configModesRepeat', category: DebugService.session);
    debugService.debug('Mode Transitions: ${modeTransitions.length}', category: DebugService.session);

    if (configModes.isEmpty || orientation.isEmpty) {
      return segments;
    }

    // If no mode transitions, create a single segment for the entire session
    if (modeTransitions.isEmpty) {
      segments.add(
        SessionSegment(
          modeIndex: 0,
          config: configModes.first,
          startTime: orientation.first.timestamp,
          endTime: orientation.last.timestamp,
          orientationSamples: orientation,
          deadzoneSamples: deadzone,
          homePositionSamples: homePositionHistory,
          exitTransition: null,
        ),
      );
      return segments;
    }

    // CRITICAL FIX: Sort mode transitions by timestamp (and sampleIndex as tiebreaker)
    // CSV data is not sorted, causing wrong segment boundaries
    final sortedTransitions = List<ModeTransition>.from(modeTransitions)
      ..sort((a, b) {
        final timeCmp = a.timestamp.compareTo(b.timestamp);
        if (timeCmp != 0) return timeCmp;
        return a.sampleIndex.compareTo(b.sampleIndex);
      });

    // Build segments based on mode transitions
    int currentModeIndex = 0;
    int startTime = 0;

    for (int i = 0; i < sortedTransitions.length; i++) {
      final transition = sortedTransitions[i];

      // Skip malformed transitions that move backward in time
      if (transition.timestamp <= startTime) {
        debugService.warning('Skipping out-of-order transition: mode ${transition.fromMode}->${transition.toMode} at ${transition.timestamp}ms (current startTime: ${startTime}ms)', category: DebugService.session);
        continue;
      }

      final endTime = transition.timestamp;

      // Get samples for this time range
      final orientationSamples = orientation
          .where((s) => s.timestamp >= startTime && s.timestamp < endTime)
          .toList();

      final deadzoneSamples = deadzone
          .where((s) => s.timestamp >= startTime && s.timestamp < endTime)
          .toList();

      final homePositionSamples = homePositionHistory
          .where((s) => s.timestamp >= startTime && s.timestamp < endTime)
          .toList();

      // Create segment for current mode with normalized timestamps
      // Only skip if samples are empty - don't enforce config limits
      // This allows recovery of data from sessions with mismatched configs
      if (orientationSamples.isNotEmpty) {
        segments.add(
          SessionSegment(
            modeIndex: currentModeIndex,
            config: configModes[currentModeIndex % configModes.length],
            startTime: startTime,
            endTime: endTime,
            orientationSamples: orientationSamples
                .map(
                  (s) => OrientationSample(
                    timestamp: s.timestamp - startTime,
                    pitch: s.pitch,
                    roll: s.roll,
                    yaw: s.yaw,
                  ),
                )
                .toList(),
            deadzoneSamples: deadzoneSamples
                .map(
                  (s) => DeadzoneSample(
                    timestamp: s.timestamp - startTime,
                    pitchThreshold: s.pitchThreshold,
                    rollThreshold: s.rollThreshold,
                  ),
                )
                .toList(),
            homePositionSamples: homePositionSamples
                .map(
                  (s) => HomePositionSample(
                    timestamp: s.timestamp - startTime,
                    pitchOffset: s.pitchOffset,
                    rollOffset: s.rollOffset,
                    yawOffset: s.yawOffset,
                    movePitchOffset: s.movePitchOffset,
                    moveRollOffset: s.moveRollOffset,
                    moveYawOffset: s.moveYawOffset,
                  ),
                )
                .toList(),
            exitTransition: transition,
          ),
        );
      }

      // Update for next segment
      currentModeIndex = transition.toMode;
      startTime = endTime;
    }

    // Add final segment after last transition
    if (startTime < orientation.last.timestamp &&
        currentModeIndex < configModes.length * configModesRepeat) {
      final orientationSamples = orientation
          .where((s) => s.timestamp >= startTime)
          .toList();

      final deadzoneSamples = deadzone
          .where((s) => s.timestamp >= startTime)
          .toList();

      final homePositionSamples = homePositionHistory
          .where((s) => s.timestamp >= startTime)
          .toList();

      if (orientationSamples.isNotEmpty) {
        segments.add(
          SessionSegment(
            modeIndex: currentModeIndex,
            config: configModes[currentModeIndex % configModes.length],
            startTime: startTime,
            endTime: orientation.last.timestamp,
            orientationSamples: orientationSamples
                .map(
                  (s) => OrientationSample(
                    timestamp: s.timestamp - startTime,
                    pitch: s.pitch,
                    roll: s.roll,
                    yaw: s.yaw,
                  ),
                )
                .toList(),
            deadzoneSamples: deadzoneSamples
                .map(
                  (s) => DeadzoneSample(
                    timestamp: s.timestamp - startTime,
                    pitchThreshold: s.pitchThreshold,
                    rollThreshold: s.rollThreshold,
                  ),
                )
                .toList(),
            homePositionSamples: homePositionSamples
                .map(
                  (s) => HomePositionSample(
                    timestamp: s.timestamp - startTime,
                    pitchOffset: s.pitchOffset,
                    rollOffset: s.rollOffset,
                    yawOffset: s.yawOffset,
                    movePitchOffset: s.movePitchOffset,
                    moveRollOffset: s.moveRollOffset,
                    moveYawOffset: s.moveYawOffset,
                  ),
                )
                .toList(),
            exitTransition: null,
          ),
        );
      }
    }

    return segments;
  }

  Map<String, dynamic> toJson() {
    return {
      'id': id,
      'recordingStartTime': recordingStartTime.toIso8601String(),
      'recordingEndTime': recordingEndTime.toIso8601String(),
      'actualDurationMs': actualDurationMs,
      'executedConfig': executedConfig.toJson(),
      'homePosition': homePosition.toJson(),
      'deviceInfo': deviceInfo.toJson(),
      if (exercise != null) 'exercise': exercise!.toJson(),
      if (templateValues != null) 'templateValues': templateValues,
      if (stance != null) 'stance': stance!.toJson(),
      'orientation': orientation.map((s) => s.toJson()).toList(),
      'deadzone': deadzone.map((d) => d.toJson()).toList(),
      'homePositionHistory': homePositionHistory
          .map((h) => h.toJson())
          .toList(),
      'modeTransitions': modeTransitions.map((m) => m.toJson()).toList(),
      'consoleLog': consoleLog.map((c) => c.toJson()).toList(),
    };
  }

  factory Session.fromJson(Map<String, dynamic> json) {
    return Session(
      recordingStartTime: DateTime.parse(json['recordingStartTime'] as String),
      recordingEndTime: DateTime.parse(json['recordingEndTime'] as String),
      actualDurationMs: json['actualDurationMs'] as int,
      executedConfig: ExerciseConfig.fromJson(
        json['executedConfig'] as Map<String, dynamic>,
      ),
      homePosition: Orientation.fromJson(
        json['homePosition'] as Map<String, dynamic>,
      ),
      deviceInfo: DeviceInfo.fromJson(
        json['deviceInfo'] as Map<String, dynamic>,
      ),
      exercise: json['exercise'] != null
          ? Exercise.fromJson(json['exercise'] as Map<String, dynamic>)
          : null,
      templateValues: json['templateValues'] != null
          ? Map<String, String>.from(json['templateValues'] as Map)
          : null,
      stance: json['stance'] != null
          ? Stance.fromJson(json['stance'] as Map<String, dynamic>)
          : null,
      orientation:
          (json['orientation'] as List<dynamic>?)
              ?.map(
                (s) => OrientationSample.fromJson(s as Map<String, dynamic>),
              )
              .toList() ??
          [],
      deadzone:
          (json['deadzone'] as List<dynamic>?)
              ?.map((d) => DeadzoneSample.fromJson(d as Map<String, dynamic>))
              .toList() ??
          [],
      homePositionHistory:
          (json['homePositionHistory'] as List<dynamic>?)
              ?.map(
                (h) => HomePositionSample.fromJson(h as Map<String, dynamic>),
              )
              .toList() ??
          [],
      modeTransitions:
          (json['modeTransitions'] as List<dynamic>?)
              ?.map((m) => ModeTransition.fromJson(m as Map<String, dynamic>))
              .toList() ??
          [],
      consoleLog:
          (json['consoleLog'] as List<dynamic>?)
              ?.map((c) => ConsoleMessage.fromJson(c as Map<String, dynamic>))
              .toList() ??
          [],
    );
  }
}
