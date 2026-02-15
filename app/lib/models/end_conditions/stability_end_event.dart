import 'end_event.dart';

/// Stability end event
///
/// Terminates the exercise mode when both pitch and roll movement standard deviation
/// fall below specified thresholds. Uses EMA (Exponential Moving Average) for
/// variance tracking with configurable time constant.
///
/// Format: stability with ema_tc_ms, pitch_threshold_deg, roll_threshold_deg
class StabilityEndEvent extends EndEvent {
  /// EMA time constant in milliseconds for variance calculation
  final int emaTcMs;

  /// Maximum allowed pitch standard deviation in degrees
  final double pitchThresholdDeg;

  /// Maximum allowed roll standard deviation in degrees
  final double rollThresholdDeg;

  const StabilityEndEvent({
    required this.emaTcMs,
    required this.pitchThresholdDeg,
    required this.rollThresholdDeg,
  });

  @override
  EndEventType get type => EndEventType.stability;

  @override
  String toProtocolString() {
    return 'stability_${emaTcMs}_${pitchThresholdDeg}_$rollThresholdDeg';
  }

  @override
  Map<String, dynamic> toJson() {
    return {
      'type': 'stability',
      'params': {
        'ema_tc_ms': emaTcMs,
        'pitch_threshold_deg': pitchThresholdDeg,
        'roll_threshold_deg': rollThresholdDeg,
      },
    };
  }

  @override
  String get description {
    return 'Stop after EMA ${emaTcMs}ms if movement std dev ≤ $pitchThresholdDeg°/$rollThresholdDeg°';
  }

  @override
  bool isValid() {
    return emaTcMs >= 1000 &&
           emaTcMs <= 60000 &&
           pitchThresholdDeg >= 0.1 &&
           pitchThresholdDeg <= 5.0 &&
           rollThresholdDeg >= 0.1 &&
           rollThresholdDeg <= 5.0;
  }

  @override
  List<String> getValidationErrors() {
    final errors = <String>[];

    if (emaTcMs < 1000 || emaTcMs > 60000) {
      errors.add('EMA time constant must be between 1000-60000 milliseconds');
    }

    if (pitchThresholdDeg < 0.1 || pitchThresholdDeg > 5.0) {
      errors.add('Pitch threshold must be between 0.1-5.0 degrees');
    }

    if (rollThresholdDeg < 0.1 || rollThresholdDeg > 5.0) {
      errors.add('Roll threshold must be between 0.1-5.0 degrees');
    }

    return errors;
  }

  /// Create from JSON object
  /// Format: {"type": "stability", "params": {...}}
  static StabilityEndEvent? fromJson(Map<String, dynamic> json) {
    if (json['type'] != 'stability' || json['params'] == null) {
      return null;
    }

    try {
      final params = json['params'] as Map<String, dynamic>;

      return StabilityEndEvent(
        emaTcMs: (params['ema_tc_ms'] as num).toInt(),
        pitchThresholdDeg: (params['pitch_threshold_deg'] as num).toDouble(),
        rollThresholdDeg: (params['roll_threshold_deg'] as num).toDouble(),
      );
    } catch (e) {
      return null;
    }
  }

  /// Create a copy with modified values
  StabilityEndEvent copyWith({
    int? emaTcMs,
    double? pitchThresholdDeg,
    double? rollThresholdDeg,
  }) {
    return StabilityEndEvent(
      emaTcMs: emaTcMs ?? this.emaTcMs,
      pitchThresholdDeg: pitchThresholdDeg ?? this.pitchThresholdDeg,
      rollThresholdDeg: rollThresholdDeg ?? this.rollThresholdDeg,
    );
  }

  @override
  bool operator ==(Object other) {
    if (identical(this, other)) return true;
    return other is StabilityEndEvent &&
        other.emaTcMs == emaTcMs &&
        other.pitchThresholdDeg == pitchThresholdDeg &&
        other.rollThresholdDeg == rollThresholdDeg;
  }

  @override
  int get hashCode => Object.hash(emaTcMs, pitchThresholdDeg, rollThresholdDeg);
}