# Programs Framework Specification

> Version: 1.0.0
> Last Updated: 2025-10-21
> Status: Design Document

## Overview

The Programs Framework enables managers to create flexible, reusable study protocols without writing code. Programs are configurable sequences of exercises, rest periods, and questionnaires that can be shared with users and executed as complete training sessions.

This document defines the complete architecture, data models, and implementation patterns for the Programs system.

---

## Core Concepts

### 1. Unified Template Model

Both **Exercise** and **Program** use a unified template/instance model:

- **Template State**: When `templateFields` is populated, the entity requires configuration before execution
- **Resolved State**: When `templateFields` is null/empty, the entity is fully configured and ready to execute

This eliminates separate template classes and simplifies the data model.

### 2. JSONPath-Style Field Targeting

**ProgramTemplateField** uses JSONPath-style syntax to target fields across multiple blocks:

```
elements[*:RestBlock].durationSeconds        # All rest blocks
elements[0:ExerciseBlock].exercise.stance    # First exercise block
elements[2,5,7].instructions                  # Specific indices
```

This enables bulk configuration with a single template field.

### 3. Composition Over Inheritance

**ProgramGroup** uses a mode-based pattern instead of inheritance:

```dart
class ProgramGroup extends ProgramElement {
  ProgramGroupMode mode;  // SEQUENTIAL, CROSSOVER_MANUAL, etc.
  List<int>? manualOrder; // For explicit ordering
  List<ProgramElement> children;
}
```

Simpler than separate SequentialGroup, CrossoverGroup, RandomizedGroup classes.

---

## Domain Model

### Exercise (Unified Template/Instance)

```dart
class Exercise {
  int exerciseId;
  int version;
  String name;
  String description;
  String instructions;
  String shortInstructions;
  String expectedDuration;
  String displayColor;
  bool showStopButton;
  String countdownDisplay;

  // Template functionality
  List<ExerciseTemplateField>? templateFields;  // null = resolved

  // Sharing
  VisibilityMode visibilityMode;
  List<int>? sharedWithUserIds;  // Only used when visibilityMode = SHARED

  // Metadata
  ActivityType activity;
  Stance stance;
  ExerciseConfig deviceConfig;
  DateTime createdAt;
  DateTime updatedAt;
  User createdBy;

  // Methods
  bool isTemplate() => templateFields != null && templateFields!.isNotEmpty;
  bool isResolved() => templateFields == null || templateFields!.isEmpty;
}

/// Visibility modes for exercises and programs
enum VisibilityMode {
  PUBLIC,              // Everyone can see and execute
  PRIVATE,             // Only creator can see
  SHARED,              // Specific users in sharedWithUserIds can access
  SHARED_CREATOR_USERS // All users managed by creator (dynamic lookup)
}

/// Note: Fork-on-edit pattern - only creator can edit.
/// Other managers must fork (create their own copy) to modify.
```

**ExerciseTemplateField:**
```dart
class ExerciseTemplateField {
  String fieldName;           // UI label
  String defaultValue;
  String description;
  String placeholderText;
  List<String>? options;      // For dropdowns
  String targetField;         // Which Exercise field to populate
}
```

**Example Exercise Template:**
```json
{
  "exerciseId": 1,
  "version": 1,
  "name": "Balance Exercise Template",
  "description": "Configurable balance exercise",
  "templateFields": [
    {
      "fieldName": "stance",
      "defaultValue": "TWO_FEET",
      "description": "Select stance type",
      "options": ["TWO_FEET", "TANDEM", "SINGLE_LEG"],
      "targetField": "stance"
    },
    {
      "fieldName": "instructions",
      "defaultValue": "Stand still and maintain balance",
      "description": "Custom instructions",
      "targetField": "instructions"
    }
  ]
}
```

---

### Program (Unified Template/Instance)

```dart
class Program {
  int programId;
  int version;
  String name;
  String description;

  // Template functionality
  List<ProgramTemplateField>? templateFields;  // null = resolved

  // Structure
  List<ProgramElement> elements;
  SetupPageConfig? setupPage;
  List<Chart> charts;

  // Sharing
  VisibilityMode visibilityMode;
  List<int>? sharedWithUserIds;  // Only used when visibilityMode = SHARED

  // Metadata
  DateTime createdAt;
  DateTime updatedAt;
  User createdBy;

  // Methods
  bool isTemplate() => templateFields != null && templateFields!.isNotEmpty;
  bool isResolved() => templateFields == null || templateFields!.isEmpty;
  Program instantiate(Map<String, String> fieldValues);
}
```

**ProgramTemplateField:**
```dart
class ProgramTemplateField {
  String fieldName;           // UI label
  String description;
  String placeholderText;
  String defaultValue;
  List<String>? options;      // For dropdowns
  List<String> targets;       // JSONPath-style field references
}
```

**Example Program Template:**
```json
{
  "programId": 1,
  "version": 1,
  "name": "Balance Training Program",
  "description": "Configurable balance training with rest periods",
  "templateFields": [
    {
      "fieldName": "rest_duration",
      "description": "Rest period duration in seconds",
      "defaultValue": "30",
      "targets": [
        "elements[*:RestBlock].durationSeconds"
      ]
    },
    {
      "fieldName": "exercise_stance",
      "description": "Stance for all exercises",
      "options": ["TWO_FEET", "TANDEM", "SINGLE_LEG"],
      "defaultValue": "TWO_FEET",
      "targets": [
        "elements[0:ExerciseBlock].exercise.stance",
        "elements[2:ExerciseBlock].exercise.stance"
      ]
    }
  ],
  "elements": [
    {
      "type": "ExerciseBlock",
      "id": 1,
      "title": "Baseline Test",
      "exercise": {
        "exerciseId": 10,
        "version": 1,
        "templateFields": null  // Must be resolved
      }
    },
    {
      "type": "RestBlock",
      "id": 2,
      "title": "Rest Period",
      "durationSeconds": null,  // Will be set by template field
      "instructions": "Take a break"
    }
  ]
}
```

---

### ProgramElement Hierarchy

```dart
abstract class ProgramElement {
  int id;
  String title;
}

// 1. Exercise Block
class ExerciseBlock extends ProgramElement {
  Exercise exercise;  // Can be template or resolved
  Map<String, String>? templateValueOverrides;

  bool isResolved() {
    if (exercise.isResolved()) return true;
    // Check if all template fields have overrides
    return _allTemplateFieldsHaveOverrides();
  }

  Exercise getExecutableExercise() {
    if (exercise.isResolved()) return exercise;
    return _applyOverrides(exercise, templateValueOverrides);
  }
}

// 2. Rest Block
class RestBlock extends ProgramElement {
  int? durationSeconds;  // Nullable for template configuration
  String instructions;
  bool allowEarlyCompletion;
}

// 3. Questionnaire Block
class QuestionnaireBlock extends ProgramElement {
  List<Question> questions;
}

// 4. Program Group
class ProgramGroup extends ProgramElement {
  List<ProgramElement> children;
  ProgramGroupMode mode;
  List<int>? manualOrder;  // For CROSSOVER_MANUAL mode
  String description;
}

enum ProgramGroupMode {
  SEQUENTIAL,                   // Fixed order execution
  CROSSOVER_MANUAL,             // User selects arm at runtime
  CROSSOVER_LEAST_FREQUENT,     // System assigns least-executed arm
  CROSSOVER_RANDOM              // Random arm assignment
}
```

---

### Chart System

```dart
abstract class Chart {
  int id;
  String title;

  ChartResult computeResults(ProgramSession session);
  Widget renderVisualization(ChartResult result);
}

class StandardDeviationChart extends Chart {
  List<int> sessionIndices;  // Which sessions to include
  String metric;             // "pitch", "roll", "combined"
}

class PhaseComparisonChart extends Chart {
  List<int> phaseAIndices;
  List<int> phaseBIndices;
  ComparisonMetric comparisonMetric;
}

class ImprovementSummaryChart extends Chart {
  int baselineSessionIndex;
  List<int> targetSessionIndices;
}

enum ComparisonMetric {
  MEAN_DIFFERENCE,
  PERCENT_IMPROVEMENT,
  STATISTICAL_SIGNIFICANCE,
  VARIANCE_REDUCTION
}
```

**Chart Results (Strongly-Typed, computed on demand):**

```dart
abstract class ChartResult {
  String chartId;
  DateTime computedAt;
}

class StandardDeviationChartResult extends ChartResult {
  List<SessionMetrics> sessionMetrics;
  double overallMean;
  double overallSD;
}

class SessionMetrics {
  int sessionId;
  double pitchSD;
  double rollSD;
  double combinedSD;
}

class PhaseComparisonResult extends ChartResult {
  PhaseMetrics phaseA;
  PhaseMetrics phaseB;
  ComparisonMetrics comparison;
}

class ImprovementSummaryResult extends ChartResult {
  BaselineMetrics baseline;
  List<TargetMetrics> targets;
  OverallImprovement overall;
}
```

ChartResult objects are derived from raw session data when requested (client-side or server-side) and are not persisted in the backend database.

---

## JSONPath Field Targeting Specification

### Syntax Rules

**Basic Syntax:**
```
elements[selector].fieldPath
```

**Selectors:**
- `[*]` - All elements
- `[0]` - Single index
- `[0,2,5]` - Multiple specific indices
- `[*:TypeName]` - All elements of specific type

**Field Paths:**
- Simple field: `.durationSeconds`
- Nested field: `.exercise.stance`
- Deep nested: `.exercise.deviceConfig.countdown_sec`

### Examples

```dart
// Set duration for all rest blocks
"elements[*:RestBlock].durationSeconds"

// Set stance for first exercise block
"elements[0:ExerciseBlock].exercise.stance"

// Set instructions for exercises at indices 1, 3, 5
"elements[1,3,5].instructions"

// Set display color for all exercise blocks
"elements[*:ExerciseBlock].exercise.displayColor"
```

### Validation Rules

1. **Selector must be valid**: Index in range or type exists
2. **Field path must exist**: Target field must be valid for block type
3. **Type compatibility**: Value must match field type (int, string, enum, etc.)
4. **No circular references**: Template fields cannot reference other template fields

### Implementation

```dart
class FieldTargetResolver {
  List<TargetMatch> resolveTargets(
    List<ProgramElement> elements,
    String targetPath
  ) {
    // Parse: "elements[selector].fieldPath"
    final parsed = _parseTargetPath(targetPath);

    // Apply selector
    final matches = _applySelector(elements, parsed.selector);

    // Return field references
    return matches.map((element) => TargetMatch(
      element: element,
      fieldPath: parsed.fieldPath
    )).toList();
  }

  void applyValue(TargetMatch match, String value) {
    // Navigate field path and set value
    _setNestedField(match.element, match.fieldPath, value);
  }
}
```

---

## Program Execution Flow

### 1. User Selects Program

```dart
// User sees program in library
Program program = programRepository.getById(programId);

if (program.isTemplate()) {
  // Show setup page
  navigateToSetupPage(program);
} else {
  // Directly execute
  startProgramExecution(program);
}
```

### 2. Setup Page (For Templates)

```dart
class ProgramSetupPage extends StatefulWidget {
  final Program program;

  @override
  Widget build(BuildContext context) {
    return Column(
      children: program.templateFields!.map((field) {
        return _buildFieldInput(field);
      }).toList(),
    );
  }

  Widget _buildFieldInput(ProgramTemplateField field) {
    if (field.options != null) {
      return DropdownField(
        label: field.fieldName,
        description: field.description,
        options: field.options!,
        defaultValue: field.defaultValue,
      );
    } else {
      return TextField(
        label: field.fieldName,
        description: field.description,
        placeholder: field.placeholderText,
        defaultValue: field.defaultValue,
      );
    }
  }

  void onStart() {
    final fieldValues = _collectFieldValues();
    final resolvedProgram = program.instantiate(fieldValues);
    startProgramExecution(resolvedProgram);
  }
}
```

### 3. Program Instantiation

```dart
extension ProgramInstantiation on Program {
  Program instantiate(Map<String, String> fieldValues) {
    // Clone program
    final resolved = this.clone();

    // Clear template fields
    resolved.templateFields = null;

    // Apply field values to targets
    final resolver = FieldTargetResolver();

    for (final field in this.templateFields!) {
      final value = fieldValues[field.fieldName]!;

      for (final targetPath in field.targets) {
        final matches = resolver.resolveTargets(resolved.elements, targetPath);

        for (final match in matches) {
          resolver.applyValue(match, value);
        }
      }
    }

    // Validate all blocks resolved
    if (!_isFullyResolved(resolved)) {
      throw ProgramNotResolvedException();
    }

    return resolved;
  }
}
```

### 4. Program Execution

Uses **ProgramRunProgress** for in-progress tracking; **ProgramSession** created only at finalization.

```dart
class ProgramExecutor {
  final Program program;
  final ProgramRunProgress progress;  // In-progress tracking

  void start() async {
    // Create progress entry on server
    progress = await api.createProgramRun(
      programId: program.programId,
      programVersion: program.version,
      resolvedProgram: program,
    );

    _executeNextElement();
  }

  void _executeNextElement() {
    if (progress.currentBlockIndex >= program.elements.length) {
      _complete();
      return;
    }

    final element = program.elements[progress.currentBlockIndex];

    if (element is ExerciseBlock) {
      _executeExerciseBlock(element);
    } else if (element is RestBlock) {
      _executeRestBlock(element);
    } else if (element is QuestionnaireBlock) {
      _executeQuestionnaireBlock(element);
    } else if (element is ProgramGroup) {
      _executeGroup(element);
    }
  }

  void onExerciseBlockComplete(Session session) async {
    // Upload finished session
    final sessionId = await api.uploadSession(session, progress.id);

    // Update progress on server
    progress.completedSessionIds.add(sessionId);
    progress.currentBlockIndex++;
    await api.updateProgress(progress);

    _executeNextElement();
  }

  void _complete() async {
    // Finalize progress into ProgramSession
    final programSession = await api.completeProgramRun(
      progressId: progress.id,
      totalDurationSeconds: _calculateDuration(),
    );

    // Compute chart results on demand (not stored)
    final chartResults = program.charts.map(
      (chart) => chart.computeResults(programSession)
    ).toList();

    // Navigate to results page
    navigateToResults(programSession, chartResults);
  }
}

/// ProgramRunProgress - tracks in-progress runs (server-side)
class ProgramRunProgress {
  int id;
  int userId;
  int programId;
  int programVersion;
  Program resolvedProgram;
  int currentBlockIndex;
  List<String> completedSessionIds;
  DateTime createdAt;
}

/// ProgramSession - finalized record (created only on completion)
class ProgramSession {
  int id;
  int programId;
  int programVersion;
  List<String> completedSessionIds;
  Program resolvedProgram;
  DateTime completedAt;
  int totalDurationSeconds;
}
```

### 5. Group Execution

```dart
void _executeGroup(ProgramGroup group) {
  List<ProgramElement> orderedChildren;

  switch (group.mode) {
    case ProgramGroupMode.SEQUENTIAL:
      orderedChildren = group.children;
      break;

    case ProgramGroupMode.CROSSOVER_MANUAL:
      // Show UI for user to select arm
      final armIndex = await showArmSelectionDialog(group);
      orderedChildren = _reorderByManualOrder(group, armIndex);
      break;

    case ProgramGroupMode.CROSSOVER_LEAST_FREQUENT:
      // Query database for least-executed arm
      final armIndex = await _findLeastFrequentArm(group);
      orderedChildren = _reorderByManualOrder(group, armIndex);
      break;

    case ProgramGroupMode.CROSSOVER_RANDOM:
      orderedChildren = group.children..shuffle();
      break;
  }

  // Execute children in order
  for (final child in orderedChildren) {
    await _executeElement(child);
  }
}

List<ProgramElement> _reorderByManualOrder(ProgramGroup group, int armIndex) {
  if (group.manualOrder == null) {
    throw StateError('manualOrder required for this mode');
  }

  return group.manualOrder!.map((i) => group.children[i]).toList();
}
```

---

## Chart System Implementation

### Chart Computation

```dart
class StandardDeviationChart extends Chart {
  @override
  StandardDeviationChartResult computeResults(ProgramSession session) {
    final metrics = <SessionMetrics>[];

    for (final index in sessionIndices) {
      final sessionData = session.sessions[index];

      final pitchSD = _calculateSD(sessionData.samples.map((s) => s.pitch));
      final rollSD = _calculateSD(sessionData.samples.map((s) => s.roll));
      final combinedSD = sqrt(pow(pitchSD, 2) + pow(rollSD, 2));

      metrics.add(SessionMetrics(
        sessionId: sessionData.id,
        pitchSD: pitchSD,
        rollSD: rollSD,
        combinedSD: combinedSD,
      ));
    }

    final overallMean = metrics.map((m) => m.combinedSD).reduce((a, b) => a + b) / metrics.length;
    final overallSD = _calculateSD(metrics.map((m) => m.combinedSD));

    return StandardDeviationChartResult(
      id: _generateId(),
      chartId: this.id,
      programSessionId: session.id,
      computedAt: DateTime.now(),
      sessionMetrics: metrics,
      overallMean: overallMean,
      overallSD: overallSD,
    );
  }
}
```

### Chart Rendering

```dart
class StandardDeviationChartWidget extends StatelessWidget {
  final StandardDeviationChartResult result;

  @override
  Widget build(BuildContext context) {
    return Column(
      children: [
        Text('Standard Deviation Analysis'),
        _buildBarChart(result.sessionMetrics),
        _buildSummaryStats(result),
      ],
    );
  }

  Widget _buildBarChart(List<SessionMetrics> metrics) {
    return BarChart(
      BarChartData(
        barGroups: metrics.asMap().entries.map((entry) {
          return BarChartGroupData(
            x: entry.key,
            barRods: [
              BarChartRodData(
                toY: entry.value.combinedSD,
                color: Colors.blue,
              ),
            ],
          );
        }).toList(),
      ),
    );
  }
}
```

---

## Database Schema

### Programs Table

```sql
CREATE TABLE programs (
  program_id INT NOT NULL,
  version INT NOT NULL,
  name VARCHAR(255) NOT NULL,
  description TEXT,
  template_fields JSONB,  -- null for resolved programs
  setup_page_config JSONB,
  charts JSONB,  -- Array of Chart configurations
  elements JSONB NOT NULL,  -- Array of ProgramElements
  visibility_mode VARCHAR(50),
  created_by_user_id INT,
  created_at TIMESTAMP,
  updated_at TIMESTAMP,
  PRIMARY KEY (program_id, version)
);

CREATE INDEX idx_programs_latest ON programs (program_id, version DESC);
CREATE INDEX idx_programs_template ON programs ((template_fields IS NOT NULL));
```

### Program Run Progress & Sessions

```sql
-- Tracks active runs (in-progress only)
CREATE TABLE program_run_progress (
  id SERIAL PRIMARY KEY,
  user_id INT NOT NULL,
  program_id INT NOT NULL,
  program_version INT NOT NULL,
  resolved_program JSONB NOT NULL,
  current_block_index INT DEFAULT 0,
  completed_session_ids TEXT[] DEFAULT '{}', -- session IDs for finished exercise blocks
  created_at TIMESTAMP DEFAULT NOW(),
  updated_at TIMESTAMP DEFAULT NOW(),
  FOREIGN KEY (user_id) REFERENCES users(id),
  FOREIGN KEY (program_id, program_version) REFERENCES programs(program_id, version)
);

-- Created only when a run completes
CREATE TABLE program_sessions (
  id SERIAL PRIMARY KEY,
  user_id INT NOT NULL,
  program_id INT NOT NULL,
  program_version INT NOT NULL,
  resolved_program JSONB NOT NULL,
  completed_session_ids TEXT[] NOT NULL DEFAULT '{}',
  completed_at TIMESTAMP,
  total_duration_seconds INT,
  FOREIGN KEY (user_id) REFERENCES users(id),
  FOREIGN KEY (program_id, program_version) REFERENCES programs(program_id, version)
);
```

---

## Manager UI Flow

### 1. Program Builder

```dart
class ProgramBuilderPage extends StatefulWidget {
  @override
  Widget build(BuildContext context) {
    return Scaffold(
      appBar: AppBar(title: Text('Build Program')),
      body: Column(
        children: [
          _buildProgramInfo(),
          _buildTemplateFieldsEditor(),
          _buildElementsTree(),
          _buildChartsEditor(),
        ],
      ),
    );
  }

  Widget _buildElementsTree() {
    return DragDropTree(
      items: program.elements,
      onReorder: _handleReorder,
      itemBuilder: (element) {
        if (element is ExerciseBlock) {
          return ExerciseBlockTile(block: element);
        } else if (element is RestBlock) {
          return RestBlockTile(block: element);
        }
        // ... other types
      },
    );
  }

  Widget _buildTemplateFieldsEditor() {
    return Column(
      children: [
        Text('Template Fields'),
        ...program.templateFields?.map((field) {
          return TemplateFieldCard(
            field: field,
            onEdit: _editTemplateField,
            onDelete: _deleteTemplateField,
          );
        }) ?? [],
        ElevatedButton(
          onPressed: _addTemplateField,
          child: Text('Add Template Field'),
        ),
      ],
    );
  }
}
```

### 2. Template Field Editor

```dart
class TemplateFieldEditorDialog extends StatefulWidget {
  final ProgramTemplateField? field;

  @override
  Widget build(BuildContext context) {
    return Dialog(
      child: Column(
        children: [
          TextField(
            label: 'Field Name',
            controller: _fieldNameController,
          ),
          TextField(
            label: 'Description',
            controller: _descriptionController,
          ),
          TextField(
            label: 'Default Value',
            controller: _defaultValueController,
          ),
          _buildOptionsEditor(),
          _buildTargetsEditor(),
        ],
      ),
    );
  }

  Widget _buildTargetsEditor() {
    return Column(
      children: [
        Text('Target Fields'),
        ...targets.map((target) {
          return TargetPathField(
            value: target,
            onChanged: (newValue) => _updateTarget(target, newValue),
            onDelete: () => _deleteTarget(target),
          );
        }),
        ElevatedButton(
          onPressed: _addTarget,
          child: Text('Add Target'),
        ),
      ],
    );
  }
}
```

---

## Validation & Error Handling

### Program Validation

```dart
class ProgramValidator {
  List<ValidationError> validate(Program program) {
    final errors = <ValidationError>[];

    // Check all elements resolved (if not template)
    if (!program.isTemplate()) {
      for (final element in program.elements) {
        if (element is ExerciseBlock && !element.isResolved()) {
          errors.add(ValidationError(
            'ExerciseBlock "${element.title}" has unresolved exercise'
          ));
        }
        if (element is RestBlock && element.durationSeconds == null) {
          errors.add(ValidationError(
            'RestBlock "${element.title}" missing duration'
          ));
        }
      }
    }

    // Check template field targets valid
    if (program.isTemplate()) {
      for (final field in program.templateFields!) {
        for (final target in field.targets) {
          if (!_isValidTargetPath(target, program.elements)) {
            errors.add(ValidationError(
              'Invalid target path: $target'
            ));
          }
        }
      }
    }

    // Check chart session indices valid
    for (final chart in program.charts) {
      final maxIndex = _countTotalSessions(program.elements);

      if (chart is StandardDeviationChart) {
        for (final index in chart.sessionIndices) {
          if (index >= maxIndex) {
            errors.add(ValidationError(
              'Chart "${chart.title}" references invalid session index: $index'
            ));
          }
        }
      }
    }

    return errors;
  }
}
```

---

## Future Extensions

### 1. Conditional Blocks

```dart
class ConditionalBlock extends ProgramElement {
  String condition;  // e.g., "session[0].pitchSD < 2.0"
  List<ProgramElement> thenBranch;
  List<ProgramElement> elseBranch;
}
```

### 2. Loop Blocks

```dart
class LoopBlock extends ProgramElement {
  int iterations;
  String? whileCondition;  // Optional condition-based looping
  List<ProgramElement> body;
}
```

### 3. Dynamic Chart Generation

```dart
class DynamicChart extends Chart {
  String chartType;  // Selected at runtime
  Map<String, dynamic> configuration;
}
```

### 4. Program Import/Export

```dart
class ProgramExporter {
  String exportToJson(Program program);
  Program importFromJson(String json);
}
```

---

## Migration from Current Studies

### Step 1: Extract Common Patterns

Analyze existing studies (Feedback, Latency, Transfer, etc.) to identify:
- Common exercise configurations → ExerciseTemplates
- Common block sequences → ProgramTemplates
- Common analysis patterns → Charts

### Step 2: Create Template Library

Build reusable templates:
- Balance Exercise Template
- Rest Period Template
- Questionnaire Templates
- Common chart configurations

### Step 3: Recreate Studies as Programs

For each existing study, create equivalent Program:
- Define template fields
- Build element tree
- Configure charts
- Test equivalence

### Step 4: Deprecate Old Studies

Once Programs proven equivalent:
- Mark old studies as deprecated
- Redirect users to new Programs
- Remove old code after migration period

---

## Summary

The Programs Framework provides:

✅ **Flexibility**: Managers configure studies without coding
✅ **Reusability**: Templates shared across programs
✅ **Type Safety**: Strongly-typed results and configurations
✅ **Simplicity**: Unified template model, composition over inheritance
✅ **Extensibility**: Easy to add new block types and charts
✅ **Clear Sharing Model**: Four visibility modes (PUBLIC, PRIVATE, SHARED, SHARED_CREATOR_USERS)
✅ **Fork-on-Edit**: Only creator can edit; others fork to modify
✅ **Robust Execution**: ProgramRunProgress for in-progress tracking; ProgramSession for finalized history
✅ **On-Demand Charts**: ChartResults computed when needed, not stored in database

This architecture replaces the hardcoded study system with a dynamic, user-configurable framework while maintaining type safety and data integrity.
