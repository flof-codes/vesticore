import '../models/end_conditions/end_event.dart';
import '../models/end_conditions/stability_end_event.dart';
import '../models/end_conditions/jump_landing_end_event.dart';

/// Utility class for creating and managing end event objects
class EndEventParser {
  /// Parse JSON object into an EndEvent object
  static EndEvent? fromJson(Map<String, dynamic> json) {
    final type = json['type'] as String?;

    switch (type) {
      case 'stability':
        return StabilityEndEvent.fromJson(json);
      case 'jump_landing':
        return JumpLandingEndEvent.fromJson(json);
      default:
        return null;
    }
  }

  /// Parse multiple JSON objects into EndEvent objects
  static List<EndEvent> fromJsonList(List<dynamic> jsonList) {
    final events = <EndEvent>[];

    for (final json in jsonList) {
      if (json is Map<String, dynamic>) {
        final event = fromJson(json);
        if (event != null) {
          events.add(event);
        }
      }
    }

    return events;
  }

  /// Convert EndEvent objects to JSON objects
  static List<Map<String, dynamic>> toJsonList(List<EndEvent> events) {
    return events.map((event) => event.toJson()).toList();
  }

  /// Create a default stability end event
  static StabilityEndEvent createDefaultStability() {
    return const StabilityEndEvent(
      emaTcMs: 10000,
      pitchThresholdDeg: 0.5,
      rollThresholdDeg: 0.5,
    );
  }

  /// Create a default jump landing end event
  static JumpLandingEndEvent createDefaultJumpLanding() {
    return const JumpLandingEndEvent(
      pushOffThreshold: 1.8,
      airborneThreshold: 0.8,
      landingThreshold: 2.2,
      minPushOffDuration: 30,
      minFlightTime: 200,
    );
  }
}
