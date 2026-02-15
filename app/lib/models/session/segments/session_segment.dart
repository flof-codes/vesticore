import 'package:app/models/exercise_config.dart';

import '../core/orientation_sample.dart';
import '../core/deadzone_sample.dart';
import '../core/home_position_sample.dart';
import 'mode_transition.dart';

/// Represents one mode segment with time boundaries
class SessionSegment {
  /// Mode index (0, 1, 2, ...)
  final int modeIndex;

  final ExerciseSegment config;

  /// Start time in milliseconds since session start
  final int startTime; // in ms

  /// End time in milliseconds since session start
  final int endTime; // in ms

  /// All orientation samples collected during this mode (timestamps relative to mode start)
  final List<OrientationSample> orientationSamples;

  /// All deadzone changes during this mode (timestamps relative to mode start)
  final List<DeadzoneSample> deadzoneSamples;

  /// All home position changes during this mode (timestamps relative to mode start)
  final List<HomePositionSample> homePositionSamples;

  /// Transition that ended this mode (if any)
  final ModeTransition? exitTransition;

  const SessionSegment({
    required this.modeIndex,
    required this.config,
    required this.startTime,
    required this.endTime,
    required this.orientationSamples,
    required this.deadzoneSamples,
    required this.homePositionSamples,
    this.exitTransition,
  });

  /// Duration of this segment in milliseconds
  int get duration => endTime - startTime;

  /// Get orientation samples with absolute timestamps
  List<OrientationSample> get absoluteOrientationSamples => orientationSamples
      .map(
        (s) => OrientationSample(
          timestamp: s.timestamp + startTime,
          pitch: s.pitch,
          roll: s.roll,
          yaw: s.yaw,
        ),
      )
      .toList();

  /// Get deadzone samples with absolute timestamps
  List<DeadzoneSample> get absoluteDeadzoneSamples => deadzoneSamples
      .map(
        (s) => DeadzoneSample(
          timestamp: s.timestamp + startTime,
          pitchThreshold: s.pitchThreshold,
          rollThreshold: s.rollThreshold,
        ),
      )
      .toList();

  /// Get home position samples with absolute timestamps
  List<HomePositionSample> get absoluteHomePositionSamples =>
      homePositionSamples
          .map(
            (s) => HomePositionSample(
              timestamp: s.timestamp + startTime,
              pitchOffset: s.pitchOffset,
              rollOffset: s.rollOffset,
              yawOffset: s.yawOffset,
              movePitchOffset: s.movePitchOffset,
              moveRollOffset: s.moveRollOffset,
              moveYawOffset: s.moveYawOffset,
            ),
          )
          .toList();
}
