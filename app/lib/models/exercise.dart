import 'exercise_config.dart';
import 'stance.dart';
import 'exercise_template_field.dart';
import 'enums/activity_type.dart';
import 'enums/visibility_mode.dart';

/// Exercise domain model representing a reusable exercise configuration.
///
/// This is the primary entity for the exercise system, containing:
/// - Exercise metadata (name, description, instructions)
/// - Exercise configuration (sent to the VestiCore device)
/// - Classification (activity type, stance)
/// - Visibility and sharing settings
/// - Optional template fields for parameterization
///
/// An Exercise can be either:
/// - **Resolved**: Ready for execution (templateFields is null/empty)
/// - **Template**: Requires configuration before execution (templateFields populated)
///
/// See docs/vision.md and docs/class-diagram.md for architecture details.
class Exercise {
  /// Database primary key
  final int? id;

  /// Logical exercise ID (stable across versions)
  final int exerciseId;

  /// Version number (increments when exercise is updated after being referenced)
  final int version;

  // ─────────────────────────────────────────────────────────────────────────
  // Metadata
  // ─────────────────────────────────────────────────────────────────────────

  /// Exercise name (required)
  final String name;

  /// Detailed description
  final String? description;

  /// Full instructions shown to user before exercise
  final String? instructions;

  /// Brief instructions shown during exercise
  final String? shortInstructions;

  /// Expected duration (e.g., "30 seconds", "2 minutes")
  final String? expectedDuration;

  /// Display color hex code (e.g., "#4CAF50")
  final String? displayColor;

  /// Whether to show stop button during execution
  final bool showStopButton;

  /// Countdown display style ("numeric", "circular", "none")
  final String countdownDisplay;

  // ─────────────────────────────────────────────────────────────────────────
  // Classification
  // ─────────────────────────────────────────────────────────────────────────

  /// Activity type for categorization
  final ActivityType activity;

  /// Stance configuration for the exercise
  final Stance? stance;

  // ─────────────────────────────────────────────────────────────────────────
  // Visibility & Sharing
  // ─────────────────────────────────────────────────────────────────────────

  /// Who can see and execute this exercise
  final VisibilityMode visibilityMode;

  /// User IDs with explicit access (only used when visibilityMode == shared)
  final List<int>? sharedWithUserIds;

  // ─────────────────────────────────────────────────────────────────────────
  // Configuration
  // ─────────────────────────────────────────────────────────────────────────

  /// Exercise configuration (segments, audio, haptic, deadzone, etc.)
  final ExerciseConfig deviceConfig;

  /// Template fields (null/empty = resolved exercise, populated = template)
  final List<ExerciseTemplateField>? templateFields;

  // ─────────────────────────────────────────────────────────────────────────
  // Audit
  // ─────────────────────────────────────────────────────────────────────────

  /// Creator identifier (username or ID string, no auth system yet)
  final String? createdBy;

  /// Creation timestamp
  final DateTime createdAt;

  /// Last update timestamp
  final DateTime updatedAt;

  /// Reference to original exercise if this was forked
  final int? forkedFromExerciseId;

  /// Version of the original exercise if forked
  final int? forkedFromVersion;

  const Exercise({
    this.id,
    required this.exerciseId,
    this.version = 1,
    required this.name,
    this.description,
    this.instructions,
    this.shortInstructions,
    this.expectedDuration,
    this.displayColor,
    this.showStopButton = true,
    this.countdownDisplay = 'numeric',
    this.activity = ActivityType.balance,
    this.stance,
    this.visibilityMode = VisibilityMode.private,
    this.sharedWithUserIds,
    required this.deviceConfig,
    this.templateFields,
    this.createdBy,
    required this.createdAt,
    required this.updatedAt,
    this.forkedFromExerciseId,
    this.forkedFromVersion,
  });

  // ─────────────────────────────────────────────────────────────────────────
  // Template System
  // ─────────────────────────────────────────────────────────────────────────

  /// True if this exercise has template fields requiring configuration
  bool get isTemplate => templateFields != null && templateFields!.isNotEmpty;

  /// True if this exercise is fully resolved and ready for execution
  bool get isResolved => !isTemplate;

  /// Resolves a template exercise by applying the given field values.
  ///
  /// Returns a new Exercise with:
  /// - Template field values applied to their target fields
  /// - templateFields set to null (marking it as resolved)
  ///
  /// The [fieldValues] map should contain targetField -> value pairs.
  /// Values are applied to:
  /// - Exercise-level fields (stance, instructions, expectedDuration, etc.)
  /// - ExerciseConfig fields via JSON path (e.g., deviceConfig.segments[0].audio.gain)
  ///
  /// Throws [ArgumentError] if this exercise is not a template.
  Exercise resolveTemplate(Map<String, String> fieldValues) {
    if (!isTemplate) {
      throw ArgumentError('Cannot resolve a non-template exercise');
    }

    // Start with current values
    String? newInstructions = instructions;
    String? newShortInstructions = shortInstructions;
    String? newExpectedDuration = expectedDuration;

    // Stance components - start with current values or defaults
    BaseStanceType newBaseStance =
        stance?.baseStance ?? BaseStanceType.twoFeet;
    GroundCondition newGround = stance?.ground ?? GroundCondition.hardGround;
    HandsCondition newHands = stance?.hands ?? HandsCondition.free;
    EyesCondition newEyes = stance?.eyes ?? EyesCondition.open;

    Map<String, dynamic> deviceConfigJson = deviceConfig.toJson();

    // Apply each field value
    for (final entry in fieldValues.entries) {
      final targetField = entry.key;
      final value = entry.value;

      if (value.isEmpty) continue;

      // Handle exercise-level fields
      switch (targetField) {
        case 'instructions':
          newInstructions = value;
        case 'shortInstructions':
          newShortInstructions = value;
        case 'expectedDuration':
          newExpectedDuration = value;
        // Individual stance components
        case 'stance.baseStance':
          newBaseStance = BaseStanceType.values.byName(value);
        case 'stance.ground':
          newGround = GroundCondition.values.byName(value);
        case 'stance.hands':
          newHands = HandsCondition.values.byName(value);
        case 'stance.eyes':
          newEyes = EyesCondition.values.byName(value);
        default:
          // Handle deviceConfig fields
          if (targetField.startsWith('deviceConfig.')) {
            final path = targetField.substring('deviceConfig.'.length);
            _applyValueToJson(deviceConfigJson, path, value);
          }
      }
    }

    // Build stance from components
    final newStance = Stance(
      baseStance: newBaseStance,
      ground: newGround,
      hands: newHands,
      eyes: newEyes,
    );

    // Create resolved exercise
    return copyWith(
      instructions: newInstructions,
      shortInstructions: newShortInstructions,
      expectedDuration: newExpectedDuration,
      stance: newStance,
      deviceConfig: ExerciseConfig.fromJson(deviceConfigJson),
      templateFields: null, // Mark as resolved
    );
  }

  /// Applies a value to a nested JSON path.
  ///
  /// Supports:
  /// - Dot notation: 'home.ema_tc_ms'
  /// - Array indexing: 'segments[0].audio.gain'
  /// - Wildcards: 'segments[*].max_duration_ms' (applies to all elements)
  void _applyValueToJson(
    Map<String, dynamic> json,
    String path,
    String value,
  ) {
    final parts = _parseJsonPath(path);
    _setNestedValue(json, parts, value);
  }

  /// Parses a JSON path into segments.
  /// 'segments[0].audio.gain' -> ['segments', '[0]', 'audio', 'gain']
  /// 'segments[*].max_duration_ms' -> ['segments', '[*]', 'max_duration_ms']
  List<String> _parseJsonPath(String path) {
    final result = <String>[];
    final regex = RegExp(r'(\w+)|\[(\d+|\*)\]');

    for (final match in regex.allMatches(path)) {
      if (match.group(1) != null) {
        result.add(match.group(1)!);
      } else if (match.group(2) != null) {
        result.add('[${match.group(2)}]');
      }
    }

    return result;
  }

  /// Sets a nested value in a JSON structure.
  void _setNestedValue(
    dynamic current,
    List<String> pathParts,
    String value,
  ) {
    if (pathParts.isEmpty || current == null) return;

    final part = pathParts.first;
    final remaining = pathParts.sublist(1);

    // Handle array index
    if (part.startsWith('[') && part.endsWith(']')) {
      if (current is! List) return;
      final indexStr = part.substring(1, part.length - 1);

      if (indexStr == '*') {
        // Wildcard: apply to all elements
        for (final element in current) {
          if (remaining.isEmpty) {
            // Can't set value on list element directly with wildcard
          } else {
            _setNestedValue(element, remaining, value);
          }
        }
      } else {
        final index = int.tryParse(indexStr);
        if (index == null || index >= current.length) return;

        if (remaining.isEmpty) {
          current[index] = _parseValue(value);
        } else {
          _setNestedValue(current[index], remaining, value);
        }
      }
    } else {
      // Handle object key
      if (current is! Map<String, dynamic>) return;

      if (remaining.isEmpty) {
        current[part] = _parseValue(value);
      } else {
        if (current[part] == null) return;
        _setNestedValue(current[part], remaining, value);
      }
    }
  }

  /// Parses a string value to the appropriate type.
  dynamic _parseValue(String value) {
    // Try parsing as number
    final asInt = int.tryParse(value);
    if (asInt != null) return asInt;

    final asDouble = double.tryParse(value);
    if (asDouble != null) return asDouble;

    // Try parsing as boolean
    if (value.toLowerCase() == 'true') return true;
    if (value.toLowerCase() == 'false') return false;

    // Return as string
    return value;
  }

  // ─────────────────────────────────────────────────────────────────────────
  // Serialization
  // ─────────────────────────────────────────────────────────────────────────

  Map<String, dynamic> toJson() {
    return {
      if (id != null) 'id': id,
      'exerciseId': exerciseId,
      'version': version,
      'name': name,
      if (description != null) 'description': description,
      if (instructions != null) 'instructions': instructions,
      if (shortInstructions != null) 'shortInstructions': shortInstructions,
      if (expectedDuration != null) 'expectedDuration': expectedDuration,
      if (displayColor != null) 'displayColor': displayColor,
      'showStopButton': showStopButton,
      'countdownDisplay': countdownDisplay,
      'activity': activity.toJson(),
      if (stance != null) 'stance': stance!.toJson(),
      'visibilityMode': visibilityMode.toJson(),
      if (sharedWithUserIds != null) 'sharedWithUserIds': sharedWithUserIds,
      'deviceConfig': deviceConfig.toJson(),
      if (templateFields != null)
        'templateFields': templateFields!.map((f) => f.toJson()).toList(),
      if (createdBy != null) 'createdBy': createdBy,
      'createdAt': createdAt.toIso8601String(),
      'updatedAt': updatedAt.toIso8601String(),
      if (forkedFromExerciseId != null)
        'forkedFromExerciseId': forkedFromExerciseId,
      if (forkedFromVersion != null) 'forkedFromVersion': forkedFromVersion,
    };
  }

  factory Exercise.fromJson(Map<String, dynamic> json) {
    return Exercise(
      id: json['id'] as int?,
      exerciseId: json['exerciseId'] as int,
      version: json['version'] as int? ?? 1,
      name: json['name'] as String,
      description: json['description'] as String?,
      instructions: json['instructions'] as String?,
      shortInstructions: json['shortInstructions'] as String?,
      expectedDuration: json['expectedDuration'] as String?,
      displayColor: json['displayColor'] as String?,
      showStopButton: json['showStopButton'] as bool? ?? true,
      countdownDisplay: json['countdownDisplay'] as String? ?? 'numeric',
      activity: ActivityType.fromJson(json['activity'] as String? ?? 'BALANCE'),
      stance: json['stance'] != null
          ? Stance.fromJson(json['stance'] as Map<String, dynamic>)
          : null,
      visibilityMode:
          VisibilityMode.fromJson(json['visibilityMode'] as String? ?? 'PRIVATE'),
      sharedWithUserIds: (json['sharedWithUserIds'] as List<dynamic>?)
          ?.map((e) => e as int)
          .toList(),
      deviceConfig:
          ExerciseConfig.fromJson(json['deviceConfig'] as Map<String, dynamic>),
      templateFields: (json['templateFields'] as List<dynamic>?)
          ?.map((f) => ExerciseTemplateField.fromJson(f as Map<String, dynamic>))
          .toList(),
      createdBy: json['createdBy'] as String?,
      createdAt: DateTime.parse(json['createdAt'] as String),
      updatedAt: DateTime.parse(json['updatedAt'] as String),
      forkedFromExerciseId: json['forkedFromExerciseId'] as int?,
      forkedFromVersion: json['forkedFromVersion'] as int?,
    );
  }

  // ─────────────────────────────────────────────────────────────────────────
  // Copy and Modification
  // ─────────────────────────────────────────────────────────────────────────

  Exercise copyWith({
    int? id,
    int? exerciseId,
    int? version,
    String? name,
    String? description,
    String? instructions,
    String? shortInstructions,
    String? expectedDuration,
    String? displayColor,
    bool? showStopButton,
    String? countdownDisplay,
    ActivityType? activity,
    Stance? stance,
    VisibilityMode? visibilityMode,
    List<int>? sharedWithUserIds,
    ExerciseConfig? deviceConfig,
    List<ExerciseTemplateField>? templateFields,
    String? createdBy,
    DateTime? createdAt,
    DateTime? updatedAt,
    int? forkedFromExerciseId,
    int? forkedFromVersion,
  }) {
    return Exercise(
      id: id ?? this.id,
      exerciseId: exerciseId ?? this.exerciseId,
      version: version ?? this.version,
      name: name ?? this.name,
      description: description ?? this.description,
      instructions: instructions ?? this.instructions,
      shortInstructions: shortInstructions ?? this.shortInstructions,
      expectedDuration: expectedDuration ?? this.expectedDuration,
      displayColor: displayColor ?? this.displayColor,
      showStopButton: showStopButton ?? this.showStopButton,
      countdownDisplay: countdownDisplay ?? this.countdownDisplay,
      activity: activity ?? this.activity,
      stance: stance ?? this.stance,
      visibilityMode: visibilityMode ?? this.visibilityMode,
      sharedWithUserIds: sharedWithUserIds ?? this.sharedWithUserIds,
      deviceConfig: deviceConfig ?? this.deviceConfig,
      templateFields: templateFields ?? this.templateFields,
      createdBy: createdBy ?? this.createdBy,
      createdAt: createdAt ?? this.createdAt,
      updatedAt: updatedAt ?? this.updatedAt,
      forkedFromExerciseId: forkedFromExerciseId ?? this.forkedFromExerciseId,
      forkedFromVersion: forkedFromVersion ?? this.forkedFromVersion,
    );
  }

  @override
  bool operator ==(Object other) =>
      identical(this, other) ||
      other is Exercise &&
          runtimeType == other.runtimeType &&
          exerciseId == other.exerciseId &&
          version == other.version;

  @override
  int get hashCode => exerciseId.hashCode ^ version.hashCode;

  @override
  String toString() => 'Exercise(exerciseId: $exerciseId, version: $version, '
      'name: $name, isTemplate: $isTemplate)';
}
