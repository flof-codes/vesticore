/// Defines a configurable field in an exercise template.
///
/// Template fields allow exercises to be reused with different configurations.
/// When an exercise has template fields, it requires configuration before execution.
///
/// The [targetField] serves as the unique identifier per exercise and specifies
/// the field path using dot notation:
/// - Exercise-level: 'stance', 'instructions'
/// - ExerciseConfig: 'deviceConfig.segments[0].audio.gain'
/// - Wildcard: 'deviceConfig.segments[*].max_duration_ms' (applies to all segments)
///
/// See docs/vision.md and docs/class-diagram.md for template system details.
class ExerciseTemplateField {
  /// Database ID (null for new fields not yet persisted)
  final int? id;

  /// Path to the target field - unique per exercise.
  /// Uses dot notation for nested fields and array indexing for segments.
  /// Examples:
  /// - 'stance' - Exercise-level stance field
  /// - 'instructions' - Exercise-level instructions
  /// - 'deviceConfig.home.ema_tc_ms' - Home config EMA time constant
  /// - 'deviceConfig.segments[0].audio.gain' - Audio gain for segment 0
  /// - 'deviceConfig.segments[*].max_duration_ms' - Duration for ALL segments
  final String targetField;

  /// Human-readable label shown to users.
  /// Defaults to the field's label from the builder UI if not specified.
  final String? displayName;

  /// Help text shown to users explaining what this field controls
  final String? description;

  /// Default value (taken from the current value in the builder)
  final String? defaultValue;

  /// List of valid options for dropdown/select fields.
  /// For enums, defaults to the available enum values.
  final List<String>? options;

  const ExerciseTemplateField({
    this.id,
    required this.targetField,
    this.displayName,
    this.description,
    this.defaultValue,
    this.options,
  });

  /// Whether this field has a constrained set of options
  bool get hasOptions => options != null && options!.isNotEmpty;

  /// Whether this field has a default value
  bool get hasDefault => defaultValue != null && defaultValue!.isNotEmpty;

  /// Creates a copy with the given fields replaced
  ExerciseTemplateField copyWith({
    int? id,
    String? targetField,
    String? displayName,
    String? description,
    String? defaultValue,
    List<String>? options,
  }) {
    return ExerciseTemplateField(
      id: id ?? this.id,
      targetField: targetField ?? this.targetField,
      displayName: displayName ?? this.displayName,
      description: description ?? this.description,
      defaultValue: defaultValue ?? this.defaultValue,
      options: options ?? this.options,
    );
  }

  Map<String, dynamic> toJson() {
    return {
      if (id != null) 'id': id,
      'targetField': targetField,
      if (displayName != null) 'displayName': displayName,
      if (description != null) 'description': description,
      if (defaultValue != null) 'defaultValue': defaultValue,
      if (options != null) 'options': options,
    };
  }

  factory ExerciseTemplateField.fromJson(Map<String, dynamic> json) {
    return ExerciseTemplateField(
      id: json['id'] as int?,
      targetField: json['targetField'] as String,
      displayName: json['displayName'] as String?,
      description: json['description'] as String?,
      defaultValue: json['defaultValue'] as String?,
      options: (json['options'] as List<dynamic>?)?.cast<String>(),
    );
  }

  @override
  bool operator ==(Object other) =>
      identical(this, other) ||
      other is ExerciseTemplateField &&
          runtimeType == other.runtimeType &&
          id == other.id &&
          targetField == other.targetField &&
          displayName == other.displayName &&
          description == other.description &&
          defaultValue == other.defaultValue;

  @override
  int get hashCode =>
      id.hashCode ^
      targetField.hashCode ^
      displayName.hashCode ^
      description.hashCode ^
      defaultValue.hashCode;

  @override
  String toString() =>
      'ExerciseTemplateField(id: $id, targetField: $targetField, displayName: $displayName)';
}
