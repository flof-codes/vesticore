// Base classes and enums for exercise end events
//
// End events define conditions that can terminate an exercise mode early,
// before the maximum duration is reached.

/// Supported end event types
enum EndEventType {
  /// Stability event - terminates when movement standard deviation falls below thresholds
  stability('stability'),
  
  /// Jump landing detection event - terminates when a jump landing is detected
  jumpLanding('jump_landing');

  const EndEventType(this.identifier);
  
  /// String identifier used in the protocol
  final String identifier;

  /// Create EndEventType from string identifier
  static EndEventType? fromString(String identifier) {
    for (final type in EndEventType.values) {
      if (type.identifier == identifier) {
        return type;
      }
    }
    return null;
  }
}

/// Base class for all end events
abstract class EndEvent {
  const EndEvent();

  /// The type of this end event
  EndEventType get type;

  /// Convert this end event to its string representation for device communication
  String toProtocolString();

  /// Human-readable description of this end event
  String get description;

  /// Validate that this end event configuration is valid
  bool isValid();

  /// Get any validation error messages
  List<String> getValidationErrors();

  /// Convert this end event to JSON format for device communication
  Map<String, dynamic> toJson();

  @override
  bool operator ==(Object other) {
    if (identical(this, other)) return true;
    return other is EndEvent && 
           other.runtimeType == runtimeType &&
           other.toProtocolString() == toProtocolString();
  }

  @override
  int get hashCode => toProtocolString().hashCode;

  @override
  String toString() => toProtocolString();
}