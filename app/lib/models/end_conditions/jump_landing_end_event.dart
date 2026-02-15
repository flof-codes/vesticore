import 'end_event.dart';

/// Jump landing detection end event
/// 
/// Terminates the exercise mode when a jump landing is detected based on
/// acceleration thresholds and timing parameters.
/// 
/// Format: {"type": "jump_landing", "params": {...}}
class JumpLandingEndEvent extends EndEvent {
  /// G-force threshold for push-off detection (typically > 2.0g)
  final double pushOffThreshold;
  
  /// G-force threshold for airborne detection (typically < 0.6g)
  final double airborneThreshold;
  
  /// G-force threshold for landing detection (typically > 3.5g)
  final double landingThreshold;
  
  /// Minimum time required in push-off phase (ms)
  final int minPushOffDuration;
  
  /// Minimum time required in airborne phase before landing can be detected (ms)
  final int minFlightTime;

  const JumpLandingEndEvent({
    required this.pushOffThreshold,
    required this.airborneThreshold,
    required this.landingThreshold,
    required this.minPushOffDuration,
    required this.minFlightTime,
  });

  @override
  EndEventType get type => EndEventType.jumpLanding;

  @override
  String toProtocolString() {
    // For now, this might not be used since we're moving to object-based format
    // But keeping for compatibility
    return 'jump_landing_${pushOffThreshold}_${airborneThreshold}_${landingThreshold}_${minPushOffDuration}_$minFlightTime';
  }

  /// Convert to JSON object format for device communication
  @override
  Map<String, dynamic> toJson() {
    return {
      'type': 'jump_landing',
      'params': {
        'push_off_threshold': pushOffThreshold,
        'airborne_threshold': airborneThreshold,
        'landing_threshold': landingThreshold,
        'min_push_off_duration': minPushOffDuration,
        'min_flight_time': minFlightTime,
      },
    };
  }

  @override
  String get description {
    return 'Jump landing (push-off: ${pushOffThreshold}g, airborne: ${airborneThreshold}g, landing: ${landingThreshold}g)';
  }

  @override
  bool isValid() {
    return pushOffThreshold > 0 &&
           pushOffThreshold <= 4.0 &&
           airborneThreshold > 0 &&
           airborneThreshold < 1.0 &&
           landingThreshold >= 1.0 &&
           landingThreshold <= 4.0 &&
           minPushOffDuration >= 10 &&
           minPushOffDuration <= 100 &&
           minFlightTime >= 150 &&
           minFlightTime <= 500;
  }

  @override
  List<String> getValidationErrors() {
    final errors = <String>[];
    
    if (pushOffThreshold <= 0 || pushOffThreshold > 4.0) {
      errors.add('Push-off threshold must be between 0-4.0 g-force');
    }
    
    if (airborneThreshold <= 0 || airborneThreshold >= 1.0) {
      errors.add('Airborne threshold must be between 0-1.0 g-force');
    }
    
    if (landingThreshold < 1.0 || landingThreshold > 4.0) {
      errors.add('Landing threshold must be between 1.0-4.0 g-force');
    }
    
    if (minPushOffDuration < 10 || minPushOffDuration > 100) {
      errors.add('Push-off duration must be between 10-100 milliseconds');
    }
    
    if (minFlightTime < 150 || minFlightTime > 500) {
      errors.add('Flight time must be between 150-500 milliseconds');
    }
    
    return errors;
  }

  /// Create from JSON object
  /// Format: {"type": "jump_landing", "params": {...}}
  static JumpLandingEndEvent? fromJson(Map<String, dynamic> json) {
    if (json['type'] != 'jump_landing' || json['params'] == null) {
      return null;
    }
    
    try {
      final params = json['params'] as Map<String, dynamic>;
      
      // Support old format for backward compatibility
      if (params.containsKey('takeoff_accel_threshold')) {
        return JumpLandingEndEvent(
          pushOffThreshold: 1.8, // Default
          airborneThreshold: (params['takeoff_accel_threshold'] as num).toDouble(),
          landingThreshold: (params['landing_accel_threshold'] as num).toDouble(),
          minPushOffDuration: 30, // Default
          minFlightTime: params['airborne_min_time_ms'] as int,
        );
      }
      
      // New format
      return JumpLandingEndEvent(
        pushOffThreshold: (params['push_off_threshold'] as num).toDouble(),
        airborneThreshold: (params['airborne_threshold'] as num).toDouble(),
        landingThreshold: (params['landing_threshold'] as num).toDouble(),
        minPushOffDuration: params['min_push_off_duration'] as int,
        minFlightTime: params['min_flight_time'] as int,
      );
    } catch (e) {
      return null;
    }
  }

  /// Create a copy with modified values
  JumpLandingEndEvent copyWith({
    double? pushOffThreshold,
    double? airborneThreshold,
    double? landingThreshold,
    int? minPushOffDuration,
    int? minFlightTime,
  }) {
    return JumpLandingEndEvent(
      pushOffThreshold: pushOffThreshold ?? this.pushOffThreshold,
      airborneThreshold: airborneThreshold ?? this.airborneThreshold,
      landingThreshold: landingThreshold ?? this.landingThreshold,
      minPushOffDuration: minPushOffDuration ?? this.minPushOffDuration,
      minFlightTime: minFlightTime ?? this.minFlightTime,
    );
  }

  @override
  bool operator ==(Object other) {
    if (identical(this, other)) return true;
    return other is JumpLandingEndEvent &&
           other.pushOffThreshold == pushOffThreshold &&
           other.airborneThreshold == airborneThreshold &&
           other.landingThreshold == landingThreshold &&
           other.minPushOffDuration == minPushOffDuration &&
           other.minFlightTime == minFlightTime;
  }

  @override
  int get hashCode => Object.hash(
    pushOffThreshold,
    airborneThreshold,
    landingThreshold,
    minPushOffDuration,
    minFlightTime
  );
}