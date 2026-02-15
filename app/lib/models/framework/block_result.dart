import '../session/core/session.dart';

/// Base class for all block execution results
/// Provides common timing and identification data
abstract class BlockResult {
  final String blockId;
  final DateTime startTime;
  final DateTime endTime;

  BlockResult({
    required this.blockId,
    required this.startTime,
    required this.endTime,
  });

  /// Duration of block execution
  Duration get duration => endTime.difference(startTime);
}

/// Result from exercise block execution
/// Contains session data and completion status
class ExerciseBlockResult extends BlockResult {
  final Session session;
  final bool completedSuccessfully;
  final String? errorMessage;

  ExerciseBlockResult({
    required super.blockId,
    required super.startTime,
    required super.endTime,
    required this.session,
    this.completedSuccessfully = true,
    this.errorMessage,
  });
}

/// Result from rest block execution
/// Contains timing information and skip status
class RestBlockResult extends BlockResult {
  final Duration plannedDuration;
  final Duration actualDuration;
  final bool wasSkipped;

  RestBlockResult({
    required super.blockId,
    required super.startTime,
    required super.endTime,
    required this.plannedDuration,
    required this.actualDuration,
    required this.wasSkipped,
  });

  /// Percentage of planned rest time actually used
  double get completionPercentage {
    if (plannedDuration.inMilliseconds == 0) return 1.0;
    return (actualDuration.inMilliseconds / plannedDuration.inMilliseconds)
        .clamp(0.0, 1.0);
  }
}

/// Result from questions block execution
/// Contains all question responses and validation status
class QuestionsBlockResult extends BlockResult {
  final Map<String, QuestionResponse> responses;
  final bool allRequiredResponsesProvided;

  QuestionsBlockResult({
    required super.blockId,
    required super.startTime,
    required super.endTime,
    required this.responses,
    required this.allRequiredResponsesProvided,
  });

  /// Get response for a specific question
  QuestionResponse? getResponse(String questionId) {
    return responses[questionId];
  }

  /// Get all responses as a list
  List<QuestionResponse> get allResponses => responses.values.toList();
}

/// Individual question response with metadata
class QuestionResponse {
  final String questionId;
  final dynamic value; // Can be int, String, List<String>, etc.
  final DateTime timestamp;

  QuestionResponse({
    required this.questionId,
    required this.value,
    required this.timestamp,
  });

  /// Cast value to expected type with null safety
  T? getValue<T>() {
    if (value is T) return value as T;
    return null;
  }
}

/// Result from trial sequence execution
/// Contains all child block results and completion statistics
class TrialSequenceResult extends BlockResult {
  final List<BlockResult> childResults;
  final int completedRepetitions;
  final int totalRepetitions;

  TrialSequenceResult({
    required super.blockId,
    required super.startTime,
    required super.endTime,
    required this.childResults,
    required this.completedRepetitions,
    required this.totalRepetitions,
  });

  /// Whether all repetitions were completed
  bool get isFullyCompleted => completedRepetitions == totalRepetitions;

  /// Completion percentage
  double get completionPercentage {
    if (totalRepetitions == 0) return 1.0;
    return completedRepetitions / totalRepetitions;
  }

  /// Get all results of a specific type
  List<T> getResultsOfType<T extends BlockResult>() {
    return childResults.whereType<T>().toList();
  }

  /// Get results for a specific repetition (0-indexed)
  List<BlockResult> getRepetitionResults(int repetitionIndex) {
    if (repetitionIndex < 0 || repetitionIndex >= totalRepetitions) {
      return [];
    }
    
    // Assuming blocks are stored in order: rep0_block0, rep0_block1, rep1_block0, rep1_block1, etc.
    final blocksPerRepetition = childResults.length ~/ totalRepetitions;
    final startIndex = repetitionIndex * blocksPerRepetition;
    final endIndex = startIndex + blocksPerRepetition;
    
    if (endIndex <= childResults.length) {
      return childResults.sublist(startIndex, endIndex);
    }
    return [];
  }
}