# VestiCore Platform - Vision Implementation Details

> 🚧 **Design Document**: Implementation details for the target architecture.

> **Companion to vision.md and class-diagram.md**
> Documents design decisions, implementation notes, and architectural rationale not explicitly captured in the vision document or class diagram.

**Last Updated:** 2025-01-23
**Status:** In Development

---

## Table of Contents

1. [Versioning Strategy](#versioning-strategy)
2. [User & Permission System](#user--permission-system)
3. [Exercise Architecture](#exercise-architecture)
4. [Program Structure & Groups](#program-structure--groups)
5. [Device Configuration](#device-configuration)
6. [Session & Data Model](#session--data-model)
7. [Database Implementation Notes](#database-implementation-notes)
8. [Future Extensibility](#future-extensibility)

---

## Versioning Strategy

All core entity identifiers use integer IDs internally; no public-facing string IDs are exposed at this stage.

### Exercise & Template Versioning

**Composite Primary Key:** `(exerciseId, version)` — applies to both fully resolved exercises and exercise templates (since templates inherit from Exercise in the domain model).

**Versioning Rules:**

1. **Update in place** when Exercise/ExerciseTemplate has:

   - No active Program references
   - No Session executions
   - Action: Modify existing row (same exerciseId, same version)
   - Note: Sharing alone does not force a new version; if the asset is shared but remains unreferenced it stays mutable.

2. **Create new version** when Exercise/ExerciseTemplate has:
   - Active Program references OR
   - Executed Sessions exist
   - Action: Insert new row (same exerciseId, increment version)

**Finding Latest Version:**

```sql
SELECT * FROM Exercise
WHERE exerciseId = ?
ORDER BY version DESC
LIMIT 1
```

### Program Versioning

**Same strategy as Exercise:**

- Composite key: `(programId, version)`
- Every save creates a new immutable version
- ProgramSession always references a specific version snapshot

**Version Snapshot Semantics:**

- When Program references Exercise, it stores `(exerciseId, version)` tuple
- Exercise changes don't affect existing Programs (immutable reference)
- New Program version = complete configuration snapshot

**Retention Policy:**

- Keep all versions with active Session references
- Cleanup orphaned versions (no Sessions, not latest)

---

## User & Permission System

### User Roles

**Three roles with hierarchical capabilities**

- **ADMIN**: Can create managers and users; can do everything a manager can do.
- **MANAGER**: Can create users, exercises, programs; can do everything a user can do.
- **USER**: Can execute shared programs.

**Rationale:**

- Supports bootstrap and platform administration while keeping the primary workflow manager-focused.
- Hierarchical capabilities make it easy to reason about permissions (Admin ⊃ Manager ⊃ User).

### Manager-User Relationships

**Many-to-Many via `UserManagerAssignment`:**

```
User A (Manager) ──┐
                   ├── User X (USER)
User B (Manager) ──┘

User A (Manager) ──> User B (Manager) ──> User C (USER)
```

**Inheritance Rules:**

- User can belong to multiple Managers
- Manager can be assigned to another Manager (hierarchical)
- Manager sees exercises/programs from:
  - Self-created
  - Managers they're assigned to (if shared)

### Visibility Modes

**Four visibility levels (simplified model):**

| Mode | Description | Access Check |
|------|-------------|--------------|
| `PUBLIC` | Everyone can see and execute | No check needed |
| `PRIVATE` | Only creator can see | `createdById = currentUser` |
| `SHARED` | Specific users only | `currentUser IN sharedWithUserIds` |
| `SHARED_CREATOR_USERS` | All users managed by creator | Dynamic lookup via manager relationship |

**Simplified Sharing Model:**

- No separate `ExerciseShare` or `ProgramShare` tables
- `sharedWithUserIds` array directly on Exercise/Program for `SHARED` mode
- `SHARED_CREATOR_USERS` uses dynamic lookup (no snapshot needed)
- Adding/removing managed users **immediately** affects `SHARED_CREATOR_USERS` visibility

**Permission Logic:**

```typescript
function canUserSeeExercise(exercise: Exercise, user: User): boolean {
  if (exercise.visibilityMode === "PUBLIC") return true;
  if (exercise.createdById === user.id) return true;

  if (exercise.visibilityMode === "SHARED") {
    return exercise.sharedWithUserIds?.includes(user.id) ?? false;
  }

  if (exercise.visibilityMode === "PRIVATE") return false;

  if (exercise.visibilityMode === "SHARED_CREATOR_USERS") {
    return userBelongsToCreator(user.id, exercise.createdById);
  }

  return false;
}
```

**Access Query:**

```sql
SELECT * FROM exercises e
WHERE
  e.visibilityMode = 'PUBLIC'
  OR e.createdById = :currentUserId
  OR (e.visibilityMode = 'SHARED' AND :currentUserId = ANY(e.sharedWithUserIds))
  OR (e.visibilityMode = 'SHARED_CREATOR_USERS' AND EXISTS (
    SELECT 1 FROM user_manager_assignments uma
    WHERE uma.managerId = e.createdById AND uma.userId = :currentUserId
  ))
```

**Fork-on-Edit Pattern:**

- Only the creator can edit an exercise/program
- Other managers who want to modify must fork (create their own copy)
- Keeps the model simple - no separate edit permission tracking
- Forked assets start as `PRIVATE` and belong to the forking manager

### When to Use Each Visibility Mode

- **PRIVATE**: Work in progress, unpublished research protocols, draft exercises
- **SHARED**: Targeted pilot studies, specific participant groups, selective sharing with named users
- **SHARED_CREATOR_USERS**: Active research studies with all assigned participants in a lab/organization
- **PUBLIC**: Standard exercises, calibration protocols, community-shared programs
  - Manager retains full control (can unpublish or delete anytime)
  - All executions still tracked and auditable for research purposes
  - Useful for exercise libraries, demos, and open-source contributions
  - Enables future community ecosystem when platform is open-sourced

---

## Exercise Architecture

### Template vs Instance Distinction

**Domain Model:** `ExerciseTemplate extends Exercise`, adding `templateFields: List<ExerciseTemplateField>`

**Database:** Single `exercises` table for both. Template fields stored in separate `exercise_template_fields` table. Exercise is a template if it has related template field rows.

**Rationale:** Domain model provides type safety, database avoids duplication.

---

## Program Structure & Groups

### Program Element Hierarchy

**Composite Pattern** with inheritance-based types:

```
ProgramElement (abstract)
  ├─ ExerciseBlock (leaf)
  ├─ RestBlock (leaf)
  ├─ QuestionnaireBlock (leaf)
  └─ ProgramGroup (composite, abstract)
       ├─ SequentialGroup
       ├─ CrossoverGroup
       └─ RandomizedGroup
```

**Benefits:**

- Type-safe composition (ProgramGroup contains ProgramElements)
- Polymorphic execution (each type behaves differently)
- Unlimited nesting depth

### Crossover Group Design

**N-way crossover support:**

```
CrossoverGroup {
  numberOfArms: 3,  // A, B, C conditions
  children: [
    SequentialGroup (Arm A),
    SequentialGroup (Arm B),
    SequentialGroup (Arm C)
  ]
}
```

**Execution logic:**

- At runtime, assign participant to arm (counterbalancing)
- Execute only the assigned arm's children
- Store which arm was executed in ProgramSession

**Counterbalancing example (2-arm):**

- Participant 1: A → B
- Participant 2: B → A
- System alternates based on participant order

**Why not hard-code 2-arm?**

- Research designs need 3+ arms (e.g., A-B-C-A)
- Flexibility for complex protocols
- Minimal implementation complexity

### Setup & Results Page Placement

**Fixed structure pattern:**

```
Program {
  setupPage: SetupPageConfig?,
  elements: List<ProgramElement>,
  resultsPage: ResultsPageConfig?
}
```

**Execution flow:**

1. Setup Page (if configured) → user proceeds when ready
2. Blocks execution → iterate through elements
3. Results Page (if configured) → display analysis

**Why not blocks in elements list?**

- Always same position (before/after main sequence)
- Different UI behavior (not part of progress tracking)
- Clearer semantic separation

**Setup Page:**

```typescript
SetupPageConfig {
  title: "Study Instructions",
  instructions: "Markdown content...",
  allowSkip: false
}
```

**Results Page:**

```typescript
ResultsPageConfig {
  title: "Your Results",
  analysisBlocks: [
    { type: "StandardDeviationChart", config: {...} },
    { type: "ImprovementSummary", config: {...} },
    { type: "PhaseComparison", config: {...} }
  ]
}
```

---

## Exercise Configuration

**Separate entity:** Exercise references ExerciseConfig (reusable across exercises).

**Database:** Flatten nested configs (AudioConfig, HapticConfig, etc.) into ExerciseSegment table columns to reduce table count and improve query performance.

**Home Movement:** Optional per-segment feature that applies time-based translation offsets to the base home position (path array with roll/pitch/yaw waypoints). Enables moving-target training. Streamed separately in HOME packets (15 bytes total: 3-byte timestamp + base + movement offsets in centidegrees).

---

## Session & Data Model

### Session Hierarchy

**Two-level structure:**

```
ProgramSession (parent)
  ├─ userId
  ├─ programId + version
  ├─ status
  └─ sessions: List<Session> (children)
       └─ Session
            ├─ recordingStartTime, recordingEndTime, actualDurationMs
            ├─ executedConfig: ExerciseConfig
            ├─ homePosition: Orientation
            ├─ deviceInfo: DeviceInfo { firmwareVersion, hardwareVersion }
            ├─ exercise: Exercise?
            ├─ stance: Stance?
            ├─ samples: List<OrientationSample>
            ├─ deadZoneHistory: List<DeadzoneSample>
            ├─ homePositionHistory: List<HomePositionSample>
            ├─ modeTransitions: List<ModeTransition>
            └─ consoleLog: List<ConsoleMessage>
```

**Why two levels?**

- ProgramSession captures entire study execution
- Session captures individual exercise execution
- Enables program-level analysis (compare exercises within program)

**Standalone exercises:**

Sessions can exist independently without a ProgramSession parent (for ad-hoc exercise execution).

### Device Info

Session captures device details in `deviceInfo` value object (firmwareVersion, hardwareVersion). No separate Device table is maintained in this iteration; fleet management can be added later if needed.

### Sensor Data Storage

**Domain model (in-memory):**

```
Session {
  samples: List<OrientationSample>,
  deadZoneHistory: List<DeadzoneSample>,
  homePositionHistory: List<HomePositionSample>,
  consoleLog: List<ConsoleMessage>,
  modeTransitions: List<ModeTransition>
}
```

**Backend storage (CSV files):**

```
sessions/
  session_12345/
    orientation.csv      # timestamp,pitch,roll,yaw
    deadzone.csv         # timestamp,pitchThreshold,rollThreshold,yawThreshold
    home_position.csv    # timestamp,basePitch,baseRoll,baseYaw,movePitch,moveRoll,moveYaw
    console.csv          # timestamp,message
    mode_transitions.csv # fromMode,toMode,sampleIndex,timestamp,reason
```

**Database stores:**

```
Session {
  id: number,
  sessionFolderPath: "/path/to/sessions/session_12345",
  recordingStartTime: DateTime,
  actualDurationMs: int
}
```

**Why CSV not database rows?**

- High-frequency data (100Hz orientation = 6000+ rows/minute)
- Read-optimized for analysis (sequential, not random access)
- Smaller storage footprint (compressed CSV)
- Easier export for external tools (R, Python, MATLAB)

### Mode Transitions & Segmentation

**ModeTransition captures segment changes:**

```
ModeTransition {
  fromMode: 0,
  toMode: 1,
  sampleIndex: 1250,
  timestamp: 12500,  // ms
  reason: "jump_landing"
}
```

**SessionSegment groups data by mode (computed, not stored in database):**

```
SessionSegment {
  modeIndex: 1,
  config: ExerciseSegment,  // Reference to config used
  startTime: 12500,
  endTime: 20500,
  orientationSamples: List<OrientationSample>,  // Filtered from session data
  exitTransition: ModeTransition
}
```

**Why SessionSegment?**

- Simplifies phase-based analysis
- Pre-computed data slicing from raw samples
- Matches device protocol semantics

**Implementation (computed getter):**

```dart
class Session {
  List<SessionSegment> get segments {
    return computeSegmentsFromTransitions(
      samples: orientation,
      transitions: modeTransitions,
      deviceConfig: exercise.deviceConfig
    );
  }
}
```

---

## Database Implementation Notes

### Flattening Strategy

Nested configuration structures (ExerciseConfig with segments, audio/haptic/deadzone configs) benefit from flattening in the database schema to reduce table count and improve query performance. Specific flattening decisions will be made during implementation based on query patterns and performance requirements.

### Enum Storage

**All enums as VARCHAR with CHECK constraints:**

```sql
CREATE TYPE user_role AS ENUM ('ADMIN', 'MANAGER', 'USER');
CREATE TYPE visibility_mode AS ENUM ('PUBLIC', 'PRIVATE', 'SHARED', 'SHARED_CREATOR_USERS');
CREATE TYPE activity_type AS ENUM ('BALANCE', 'WALK', 'STABILIZATION_JUMP');

-- Example usage
CREATE TABLE exercises (
  exercise_id INT,
  version INT,
  activity activity_type NOT NULL,
  visibility_mode visibility_mode DEFAULT 'PRIVATE',
  shared_with_user_ids INT[] DEFAULT NULL,  -- Only used when visibility_mode = 'SHARED'
  PRIMARY KEY (exercise_id, version)
);
```

**Why PostgreSQL enums?**

- Type safety at database level
- Better query performance (internal integer representation)
- Self-documenting schema

### Versioning Implementation

**Composite key with version counter:**

```sql
CREATE TABLE exercises (
  exercise_id INT NOT NULL,
  version INT NOT NULL,
  name VARCHAR NOT NULL,
  created_at TIMESTAMP DEFAULT NOW(),
  updated_at TIMESTAMP DEFAULT NOW(),
  PRIMARY KEY (exercise_id, version)
);

CREATE INDEX idx_exercise_latest
ON exercises (exercise_id, version DESC);

-- Query latest version
SELECT * FROM exercises
WHERE exercise_id = 123
ORDER BY version DESC
LIMIT 1;
```

---

## Future Extensibility

### Planned Block Types

**Already designed (not yet implemented):**

1. **ConditionalBlock**

   - Branching logic (if user score > X, go to advanced path)
   - Adaptive difficulty

2. **PassiveMonitoringBlock**

   - No active exercise
   - Just collect sensor data for period

3. **CalibrationBlock**

   - Device calibration with validation
   - User confirmation required

4. **VideoInstructionBlock**
   - Show video before exercise
   - Track completion

### Analysis Block System

**Inheritance-based design (deferred implementation):**

```typescript
// Abstract base
abstract class AnalysisBlock {
  id: number;
  title: string;
  abstract computeResults(sessions: Session[]): AnalysisResult;
  abstract renderVisualization(results: AnalysisResult): Widget;
}

// Concrete implementations
class StandardDeviationChart extends AnalysisBlock {
  sessionIndices: number[];
  metric: "pitch" | "roll" | "combined";
  // Complex implementation...
}

class PhaseComparisonBlock extends AnalysisBlock {
  phaseA: SessionSelector;
  phaseB: SessionSelector;
  comparisonMetric: ComparisonMetric;
  // Complex implementation...
}

class ImprovementSummaryBlock extends AnalysisBlock {
  baselineSession: SessionSelector;
  targetSessions: SessionSelector[];
  improvementCriteria: Criteria[];
  // Complex implementation...
}
```

**Why inheritance?**

- Each analysis type has complex, unique logic
- No shared implementation between types
- Type-safe polymorphism for execution
- Extensible for new analysis types

**Why deferred?**

- Core model stable without it
- Can iterate on analysis types based on research needs
- Doesn't block other features

---

## Execution State & Persistence

- **In-progress tracking store**: Active runs are tracked in a dedicated progress table (e.g., `ProgramRunProgress`) that holds the resolved program snapshot, `currentBlockIndex`, `completedSessionIds`, and any interim metadata while execution is ongoing.
- **Session persistence**: Session records are written only when an exercise block finishes (completed or cancelled). Each stored session references its progress entry to enable final assembly.
- **Finalization**: When all blocks complete, the progress entry is finalized into a `ProgramSession` record that references the completed sessions and the resolved program snapshot. Cancelled/abandoned runs are deleted from progress without creating a ProgramSession.
- **Chart outputs**: Chart results are computed on demand from raw session data; the backend does not persist chart outputs.

---

### Question 2: Questionnaire Validation

**Current:** Questions have basic types

**Missing:** Advanced validation

- Conditional questions (if Q1 = "Yes", show Q2)
- Cross-field validation (Q2 > Q1)
- Response patterns (detect non-serious responses)

**Future design:**

```typescript
Question {
  validationRules: List<ValidationRule>,
  displayCondition?: Condition
}

ValidationRule {
  type: "range" | "pattern" | "comparison",
  config: JSON
}

Condition {
  questionId: number,
  operator: "equals" | "greaterThan" | "contains",
  value: any
}
```

---

### Question 3: Bulk Operations

**Use case:** Admin wants to:

- Share 10 exercises with 5 users at once
- Update exercise visibility mode across multiple exercises
- Duplicate program with variations

**Missing:** Batch operation APIs

**Future design:**

```typescript
// Batch update
POST /api/exercises/batch-update
{
  exerciseIds: ["ex_1", "ex_2", "ex_3"],
  changes: { visibilityMode: "SHARED_CREATOR_USERS" }
}

// Batch share (update sharedWithUserIds for SHARED mode)
POST /api/exercises/batch-share
{
  exerciseIds: ["ex_1", "ex_2"],
  sharedWithUserIds: [456, 789, 101]
}

// Program duplication
POST /api/programs/{id}/duplicate
{
  changes: { name: "Study 2024 - Variant B" },
  preserveExerciseRefs: true
}
```

---

## Appendix: Design Rationale Summary

| Decision                           | Rationale                                                           |
| ---------------------------------- | ------------------------------------------------------------------- |
| **Composite versioning**           | Immutable history, simple queries, no flag management               |
| **Three-role system**              | ADMIN for bootstrap, MANAGER for content creation, USER for execution |
| **Four visibility modes**          | PUBLIC, PRIVATE, SHARED, SHARED_CREATOR_USERS covers all sharing needs |
| **Fork-on-edit pattern**           | Only creator edits; others fork. Eliminates edit permission tracking |
| **No separate Share tables**       | `sharedWithUserIds` on entity is simpler than ExerciseShare/ProgramShare tables |
| **Exercise inheritance**           | Domain: type safety; Database: single table simplicity              |
| **Immutable ExerciseConfig**         | Create-only pattern, reusable across exercises, no version tracking |
| **Inheritance for ProgramElement** | Type safety, polymorphic behavior, extensibility                    |
| **N-way crossover**                | Research flexibility, minimal complexity increase                   |
| **Fixed Setup/Results pages**      | Consistent execution flow, clearer semantics                        |
| **ProgramRunProgress + ProgramSession** | Separate in-progress tracking from finalized history         |
| **Charts computed on demand**      | No stale cache, storage minimal, reproducible from raw data         |
| **CSV for sensor data**            | High-frequency data, read-optimized, export-friendly                |
| **Flatten ExerciseConfig in DB**     | Query performance, reduces table count                              |
| **Deprecate StudyInfo**            | Redundant with Program structure, inconsistent semantics            |

---

**Document Maintenance:**

- Update when design decisions change
- Add rationale for new architectural choices
- Keep synchronized with class-diagram.md
- Version alongside vision.md
