import 'block_result.dart';

/// Abstract base class for all question types
/// Defines the common interface for questions in programs
abstract class Question {
  /// Unique identifier for this question
  final String id;
  
  /// The question text to display to the user
  final String text;
  
  /// Whether this question must be answered
  final bool required;

  Question({
    required this.id,
    required this.text,
    this.required = false,
  });

  /// Validates the response for this question
  /// Returns true if the response is valid for this question type
  bool validate(dynamic response);

  /// Creates appropriate QuestionResponse with timestamp
  QuestionResponse createResponse(dynamic value) {
    return QuestionResponse(
      questionId: id,
      value: value,
      timestamp: DateTime.now(),
    );
  }

  @override
  String toString() => 'Question(id: $id, text: $text, required: $required)';

  @override
  bool operator ==(Object other) {
    if (identical(this, other)) return true;
    return other is Question && other.id == id;
  }

  @override
  int get hashCode => id.hashCode;
}

/// Rating question with numeric scale
/// User selects an integer value between min and max
class RatingQuestion extends Question {
  /// Minimum value on the scale
  final int minValue;
  
  /// Maximum value on the scale
  final int maxValue;
  
  /// Label for minimum value (e.g., "Very Poor")
  final String minLabel;
  
  /// Label for maximum value (e.g., "Excellent")
  final String maxLabel;

  RatingQuestion({
    required super.id,
    required super.text,
    required this.minValue,
    required this.maxValue,
    required this.minLabel,
    required this.maxLabel,
    super.required,
  }) : assert(minValue < maxValue, 'minValue must be less than maxValue');

  @override
  bool validate(dynamic response) {
    if (response is! int) return false;
    return response >= minValue && response <= maxValue;
  }

  /// Number of possible rating values
  int get rangeSize => maxValue - minValue + 1;

  @override
  String toString() => 
      'RatingQuestion(id: $id, range: $minValue-$maxValue, required: $required)';
}

/// Multiple choice question with predefined options
/// User can select one or multiple options depending on configuration
class MultipleChoiceQuestion extends Question {
  /// List of available options
  final List<String> options;
  
  /// Whether user can select multiple options
  final bool allowMultiple;

  MultipleChoiceQuestion({
    required super.id,
    required super.text,
    required this.options,
    this.allowMultiple = false,
    super.required,
  }) : assert(options.isNotEmpty, 'options cannot be empty');

  @override
  bool validate(dynamic response) {
    if (allowMultiple) {
      if (response is! List<String>) return false;
      // Check that all selected options are valid
      return response.every((item) => options.contains(item));
    } else {
      if (response is! String) return false;
      return options.contains(response);
    }
  }

  /// Check if response is empty (no selection made)
  bool isEmpty(dynamic response) {
    if (allowMultiple) {
      return response is List && response.isEmpty;
    } else {
      return response == null || response == '';
    }
  }

  @override
  String toString() => 
      'MultipleChoiceQuestion(id: $id, options: ${options.length}, multiple: $allowMultiple, required: $required)';
}

/// Free text question
/// User enters text response with optional constraints
class TextQuestion extends Question {
  /// Maximum allowed length of response (null = unlimited)
  final int? maxLength;
  
  /// Whether to allow multiline input
  final bool multiline;
  
  /// Minimum required length (0 = no minimum)
  final int minLength;

  TextQuestion({
    required super.id,
    required super.text,
    this.maxLength,
    this.multiline = false,
    this.minLength = 0,
    super.required,
  }) : assert(minLength >= 0, 'minLength cannot be negative'),
       assert(maxLength == null || maxLength > 0, 'maxLength must be positive'),
       assert(maxLength == null || maxLength >= minLength, 'maxLength must be >= minLength');

  @override
  bool validate(dynamic response) {
    if (response is! String) return false;
    
    final length = response.length;
    
    // Check minimum length
    if (length < minLength) return false;
    
    // Check maximum length
    if (maxLength != null && length > maxLength!) return false;
    
    return true;
  }

  /// Check if response is empty
  bool isEmpty(String? response) {
    return response == null || response.trim().isEmpty;
  }

  @override
  String toString() => 
      'TextQuestion(id: $id, minLength: $minLength, maxLength: $maxLength, multiline: $multiline, required: $required)';
}

/// Yes/No question for simple binary choices
/// Convenience subclass of MultipleChoiceQuestion
class YesNoQuestion extends MultipleChoiceQuestion {
  YesNoQuestion({
    required super.id,
    required super.text,
    super.required,
  }) : super(
          options: const ['Yes', 'No'],
          allowMultiple: false,
        );

  /// Get boolean value from response
  bool? getBooleanValue(String? response) {
    switch (response) {
      case 'Yes':
        return true;
      case 'No':
        return false;
      default:
        return null;
    }
  }
}

/// Likert scale question for agreement/disagreement
/// Convenience subclass of RatingQuestion with standard scale
class LikertQuestion extends RatingQuestion {
  LikertQuestion({
    required super.id,
    required super.text,
    super.required,
  }) : super(
          minValue: 1,
          maxValue: 5,
          minLabel: 'Strongly Disagree',
          maxLabel: 'Strongly Agree',
        );
}