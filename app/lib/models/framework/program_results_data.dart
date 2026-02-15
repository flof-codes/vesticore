/// Base interface for all program result data types.
///
/// This interface ensures that all program results can be handled uniformly
/// by the generic program framework while maintaining type safety.
///
/// Every program result class must implement this interface to work with
/// the unified upload/retrieval system.
abstract class ProgramResultsData {
  /// Unique identifier for the participant
  String get participantId;

  /// Type identifier for this program (e.g., 'exercise_transfer', 'balance_training')
  String get programType;

  /// When this program was completed
  DateTime get completionTime;

  /// Serialize this program result to JSON for server upload
  ///
  /// Each program type implements its own serialization logic,
  /// preserving all program-specific fields and structure.
  Map<String, dynamic> toJson();
}

/// Base interface for program configuration data.
///
/// This interface ensures that all program configurations can be handled
/// uniformly while maintaining type safety.
abstract class ProgramConfigData {
  /// Unique identifier for the participant
  String get participantId;

  /// Type identifier for this program
  String get programType;

  /// Serialize this configuration to JSON
  Map<String, dynamic> toJson();
}
