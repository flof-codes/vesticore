# VestiCore Domain Model

This document contains the complete domain model for the VestiCore platform, split into two sections:

1. **Current Implementation** — Entities that exist in the codebase and are functional
2. **Planned Features** — Designed entities for future development

> **Note**: This is the application domain model. Database implementation may differ (e.g., flattening nested configs, storing sensor data in CSV files).

---

## Current Implementation

These entities are implemented and functional across the stack.

### Implementation Status

| Area | Components | Where |
|------|-----------|-------|
| Exercise System | Exercise, ExerciseTemplateField, versioning, fork tracking | Prisma, Flutter, Server |
| Session & Sensor Data | Session, OrientationSample, DeadzoneSample, HomePositionSample, ConsoleMessage, ModeTransition | Prisma, Flutter, Server |
| Device Configuration | ExerciseConfig hierarchy (audio, haptic, deadzone, streaming, metronome, home movement, end conditions). Stored as JSON in `Exercise.deviceConfig` and `Session.executedConfig`. | Flutter, Device firmware |
| Stance & Enums | Stance, BaseStanceType, GroundCondition, HandsCondition, EyesCondition, ActivityType, VisibilityMode | Prisma, Flutter, Server |
| Participants | Participant | Prisma, Server |
| Question System | Question hierarchy (Rating, MultipleChoice, Text, YesNo, Likert) | Flutter only |
| Program Framework | ProgramBlock (abstract), BlockResult hierarchy | Flutter only |

```mermaid
classDiagram
    %% ========== EXERCISE & VERSIONING ==========

    class Exercise {
        + int exerciseId
        + int version
        + String name
        + String description
        + String instructions
        + String shortInstructions
        + String expectedDuration
        + String displayColor
        + boolean showStopButton
        + String countdownDisplay
        + List~int~? sharedWithUserIds
        + List~ExerciseTemplateField~? templateFields
        + int? forkedFromExerciseId
        + int? forkedFromVersion
        + String? createdBy
        + DateTime createdAt
        + DateTime updatedAt
        + isTemplate() boolean
        + isResolved() boolean
    }

    note for Exercise "Unified template and instance model.\nIf templateFields is null/empty: fully resolved exercise.\nIf templateFields is populated: template requiring configuration.\nVersioning: composite key (exerciseId, version).\nFork tracking via forkedFromExerciseId/Version."

    class ExerciseTemplateField {
        + int id
        + String targetField
        + String? displayName
        + String? description
        + String? defaultValue
        + List~String~? options
    }

    note for ExerciseTemplateField "targetField is unique per exercise.\nExamples: 'stance', 'instructions',\n'deviceConfig.segments[0].audio.gain',\n'deviceConfig.segments[*].max_duration_ms'"

    class VisibilityMode {
        <<enumeration>>
        + PUBLIC
        + PRIVATE
        + SHARED
        + SHARED_CREATOR_USERS
    }

    class ActivityType {
        <<enumeration>>
        + BALANCE
        + WALK
        + STABILIZATION_JUMP
    }

    Exercise --> ActivityType : activity
    Exercise --> VisibilityMode : visibilityMode
    Exercise --> Stance : stance
    Exercise --> ExerciseConfig : deviceConfig
    Exercise "1" o-- "0..*" ExerciseTemplateField : templateFields

    %% ========== PARTICIPANT ==========

    class Participant {
        + String id
        + String name
        + String? email
        + String? notes
        + String? createdBy
        + DateTime createdAt
        + DateTime updatedAt
    }

    %% ========== STANCE ==========

    class Stance {
        + displayName() String
        + shortName() String
        + difficultyScore() float
    }

    class BaseStanceType {
        <<enumeration>>
        + twoFeet
        + narrow
        + tandem
        + singleLeg
    }

    class GroundCondition {
        <<enumeration>>
        + hardGround
        + foam
        + tiltedForward
        + tiltedBackward
        + tiltedLeft
        + tiltedRight
    }

    class HandsCondition {
        <<enumeration>>
        + free
        + crossed
    }

    class EyesCondition {
        <<enumeration>>
        + open
        + closed
    }

    Stance --> BaseStanceType : baseStance
    Stance --> GroundCondition : ground
    Stance --> HandsCondition : hands
    Stance --> EyesCondition : eyes

    %% ========== DEVICE CONFIG (JSON structure) ==========
    %% Stored as JSON blob in Exercise.deviceConfig and Session.executedConfig.
    %% Typed classes in Flutter (app/lib/models/) and C++ (device/src/).
    %% See docs/device-interface/device-config-reference.md for full schema.

    class ExerciseConfig {
        + String protocolSchemaVersion
        + String name
        + String description
        + int countdown_sec
        + int repetitions
    }

    class HomeConfig {
        + float homing_contribution_norm
        + float baseline_contribution_norm
        + String adaptation_mode
        + int ema_tc_ms
    }

    class TimingConfig {
        + int imu_sampling_hz
        + int orientation_output_hz
        + int home_max_output_hz
        + float home_change_threshold_deg
        + int deadzone_max_output_hz
        + float deadzone_change_threshold_deg
        + int ble_live_frequency_hz
    }

    class ExerciseSegment {
        + int max_duration_ms
        + int latency_ms
    }

    class HomeMovementConfig {
        + int period_ms
    }

    class PathPoint {
        + int time_ms
        + float roll_deg
        + float pitch_deg
        + float yaw_deg
    }

    class AudioConfig {
        + float gain
        + float smoothing_ms
    }

    class FrequencyConfig {
        + float base_hz
        + float max_hz
        + CurveType curve
    }

    class StereoBalanceConfig

    class AmplitudeConfig {
        + AggregationType aggregation
        + CurveType curve
    }

    class AxisInput {
        + float scale
        + boolean invert
    }

    class AxisType {
        <<enumeration>>
        + PITCH
        + ROLL
        + YAW
    }

    class CurveType {
        <<enumeration>>
        + LINEAR
        + LOG
        + EXP
        + SQUARE
        + SQRT
    }

    class StereoMode {
        <<enumeration>>
        + HARD_PAN
        + NARROW
        + MEDIUM
        + WIDE
    }

    class AggregationType {
        <<enumeration>>
        + SUM
        + EUCLIDEAN
        + MANHATTAN
        + MAX
    }

    class HapticConfig {
        + HapticMode mode
        + AxisType input
        + boolean invert
        + float saturation_deg
        + float max_intensity
    }

    class HapticMode {
        <<enumeration>>
        + LINEAR
        + BINARY
    }

    class DeadzoneConfig {
        + String variance_tracking
    }

    class DeadzoneShape {
        <<enumeration>>
        + RECT
        + ELLIPSE
    }

    class SharedAxisConfig {
        + List~String~ apply_to
        + int transition_ms
    }

    class AxisConfig {
        + int transition_ms
    }

    class DeadzoneMode {
        <<enumeration>>
        + STATIC
        + ADAPTIVE
    }

    class StaticDeadzoneConfig

    class AdaptiveDeadzoneConfig {
        + float init_size_deg
    }

    class TransitionConfig {
        + float init
        + float target
    }

    class BoundsConfig {
        + float min
        + float max
    }

    class StreamingConfig

    class StreamMode {
        + boolean live
        + boolean record
    }

    class EndCondition

    class EndConditionType {
        <<enumeration>>
        + STABILITY
        + JUMP_LANDING
    }

    class StabilityParams {
        + int ema_tc_ms
        + float pitch_threshold_deg
        + float roll_threshold_deg
    }

    class JumpLandingParams {
        + float push_off_threshold
        + float airborne_threshold
        + float landing_threshold
        + int min_push_off_duration
        + int min_flight_time
    }

    class MetronomeConfig {
        + int period_ms
    }

    class MetronomeBeat {
        + int at_ms
        + float tone_hz
        + int duration_ms
    }

    ExerciseConfig *-- HomeConfig : home
    ExerciseConfig *-- TimingConfig : timing
    ExerciseConfig "1" *-- "1..*" ExerciseSegment : segments

    ExerciseSegment *-- AudioConfig : audio
    ExerciseSegment *-- HapticConfig : haptic
    ExerciseSegment *-- DeadzoneConfig : deadzone
    ExerciseSegment *-- StreamingConfig : streaming
    ExerciseSegment *-- MetronomeConfig : metronome
    ExerciseSegment *-- HomeMovementConfig : homeMovement
    ExerciseSegment "1" *-- "0..*" EndCondition : endConditions

    HomeMovementConfig "1" *-- "0..*" PathPoint : path

    AudioConfig *-- FrequencyConfig : frequency
    AudioConfig *-- StereoBalanceConfig : stereoBalance
    AudioConfig *-- AmplitudeConfig : amplitude

    FrequencyConfig *-- "0..*" AxisInput : inputs
    StereoBalanceConfig *-- "0..*" AxisInput : inputs
    AmplitudeConfig *-- "0..*" AxisInput : inputs

    AxisInput --> AxisType : axis
    FrequencyConfig --> CurveType : curve
    AmplitudeConfig --> CurveType : curve
    StereoBalanceConfig --> StereoMode : mode
    AmplitudeConfig --> AggregationType : aggregation

    HapticConfig --> HapticMode : mode
    HapticConfig --> AxisType : input

    DeadzoneConfig --> DeadzoneShape : shape
    DeadzoneConfig *-- SharedAxisConfig : shared
    DeadzoneConfig *-- AxisConfig : pitch
    DeadzoneConfig *-- AxisConfig : roll
    DeadzoneConfig *-- AxisConfig : yaw

    SharedAxisConfig --> DeadzoneMode : mode
    SharedAxisConfig *-- StaticDeadzoneConfig : static
    SharedAxisConfig *-- AdaptiveDeadzoneConfig : adaptive

    AxisConfig --> DeadzoneMode : mode
    AxisConfig *-- StaticDeadzoneConfig : static
    AxisConfig *-- AdaptiveDeadzoneConfig : adaptive

    StaticDeadzoneConfig *-- TransitionConfig : size_deg
    AdaptiveDeadzoneConfig *-- TransitionConfig : sd_factor
    AdaptiveDeadzoneConfig *-- TransitionConfig : ema_tc_ms
    AdaptiveDeadzoneConfig *-- BoundsConfig : size_bounds_deg

    StreamingConfig *-- StreamMode : orientation
    StreamingConfig *-- StreamMode : home
    StreamingConfig *-- StreamMode : deadzone

    EndCondition --> EndConditionType : type
    EndCondition *-- StabilityParams : stabilityParams
    EndCondition *-- JumpLandingParams : jumpLandingParams

    MetronomeConfig "1" *-- "0..*" MetronomeBeat : beats

    %% ========== SESSION & SENSOR DATA ==========

    class Session {
        + String id
        + DateTime recordingStartTime
        + DateTime recordingEndTime
        + int actualDurationMs
        + Map~String,String~? templateValues
        + String sessionFolderPath
    }

    class DeviceInfo {
        + String? deviceId
        + String firmwareVersion
        + String hardwareVersion
    }

    class Orientation {
        + float pitch
        + float roll
        + float yaw
    }

    class OrientationSample {
        + int timestamp
        + float pitch
        + float roll
        + float yaw
    }

    class DeadzoneSample {
        + int timestamp
        + float pitchThreshold
        + float rollThreshold
        + float yawThreshold
    }

    class HomePositionSample {
        + int timestamp
        + float pitchOffset
        + float rollOffset
        + float yawOffset
        + float movePitchOffset
        + float moveRollOffset
        + float moveYawOffset
    }

    class ConsoleMessage {
        + int timestamp
        + String message
    }

    class ModeTransition {
        + int fromMode
        + int toMode
        + int sampleIndex
        + int timestamp
        + String reason
    }

    class SessionSegment {
        + int modeIndex
        + int startTime
        + int endTime
    }

    Session --> Exercise : exercise
    Session --> ExerciseConfig : executedConfig
    Session *-- DeviceInfo : deviceInfo
    Session *-- Orientation : homePosition
    Session --> Stance : stance
    Session "1" *-- "0..*" OrientationSample : orientation
    Session "1" *-- "0..*" DeadzoneSample : deadzone
    Session "1" *-- "0..*" HomePositionSample : homePositionHistory
    Session "1" *-- "0..*" ConsoleMessage : consoleLog
    Session "1" *-- "0..*" ModeTransition : modeTransitions
    Session "1" *-- "0..*" SessionSegment : segments

    SessionSegment --> ExerciseSegment : config
    SessionSegment --> ModeTransition : exitTransition
    SessionSegment "1" *-- "0..*" OrientationSample : orientationSamples
    SessionSegment "1" *-- "0..*" DeadzoneSample : deadzoneSamples
    SessionSegment "1" *-- "0..*" HomePositionSample : homePositionSamples

    %% ========== QUESTION SYSTEM (Flutter framework only) ==========

    class Question {
        <<abstract>>
        + String id
        + String text
        + boolean required
        + validate(response) boolean
    }

    class RatingQuestion {
        + int minValue
        + int maxValue
        + String minLabel
        + String maxLabel
    }

    class MultipleChoiceQuestion {
        + List~String~ options
        + boolean allowMultiple
    }

    class TextQuestion {
        + int? maxLength
        + boolean multiline
        + int minLength
    }

    class YesNoQuestion

    class LikertQuestion

    Question <|-- RatingQuestion
    Question <|-- MultipleChoiceQuestion
    Question <|-- TextQuestion
    MultipleChoiceQuestion <|-- YesNoQuestion
    RatingQuestion <|-- LikertQuestion

    %% ========== PROGRAM FRAMEWORK (Flutter framework only) ==========

    class ProgramBlock {
        <<abstract>>
        + String id
        + String title
        + createWidget(context, onComplete) Widget
    }

    class BlockResult {
        <<abstract>>
        + String blockId
        + DateTime startTime
        + DateTime endTime
        + duration() Duration
    }

    class ExerciseBlockResult {
        + Session session
        + boolean completedSuccessfully
        + String? errorMessage
    }

    class RestBlockResult_App {
        + Duration plannedDuration
        + Duration actualDuration
        + boolean wasSkipped
    }

    class QuestionsBlockResult {
        + Map responses
        + boolean allRequiredResponsesProvided
    }

    class TrialSequenceResult {
        + List~BlockResult~ childResults
        + int completedRepetitions
        + int totalRepetitions
    }

    class QuestionResponse {
        + String questionId
        + dynamic value
        + DateTime timestamp
    }

    BlockResult <|-- ExerciseBlockResult
    BlockResult <|-- RestBlockResult_App
    BlockResult <|-- QuestionsBlockResult
    BlockResult <|-- TrialSequenceResult
    QuestionsBlockResult "1" *-- "0..*" QuestionResponse : responses
```

### Key Design Principles (Implemented)

#### Exercise Architecture (Unified Template Model)

- **Unified Model**: Exercise serves as both template and instance
  - When `templateFields` is null/empty: fully resolved exercise (ready for execution)
  - When `templateFields` is populated: template requiring configuration
- **ExerciseTemplateField**: Defines configurable fields for templates
  - `targetField` is the unique identifier per exercise and specifies the field path
  - Supports Exercise-level fields (e.g., `stance`, `instructions`) and ExerciseConfig fields (e.g., `deviceConfig.segments[0].audio.gain`)
  - Wildcard syntax `[*]` applies to all segments (e.g., `deviceConfig.segments[*].max_duration_ms`)
- **Database Implementation**: Single `exercises` table with composite unique key `(exerciseId, version)`
- **Fork Tracking**: `forkedFromExerciseId` and `forkedFromVersion` track the origin of forked exercises

#### Versioning Strategy

- **Exercise**: Composite key `(exerciseId, version)`
  - Edits update in place while unreferenced
  - Once used in program or executed, new version created
- **Query Latest**: `SELECT * FROM exercises WHERE exerciseId = ? ORDER BY version DESC LIMIT 1`

#### Exercise Configuration

- **Immutable Template Pattern**: No versioning on ExerciseConfig
- **Create-only**: New instance for any configuration change
- **Nested Configs**: Audio, Haptic, Deadzone, Streaming, EndConditions, Metronome, HomeMovement
- **Home Movement**: Optional per-segment path-based translation offsets for moving-target training

#### Session & Data Storage

- **Sensor Data**: Modeled as lists in domain, stored as CSV files in backend
- **SessionSegment**: Computed from mode transitions for phase-based analysis
- **Device Info**: Stored in Session metadata (no separate Device entity)

---

## Planned Features

> These entities are designed but **not yet implemented** in the codebase. They represent the target architecture for future development. See `docs/vision.md` and `docs/vision-details.md` for full rationale.

```mermaid
classDiagram
    %% ========== USER & PERMISSIONS ==========

    class User {
        + int id
        + String username
        + String firstName
        + String lastName
        + String email
        + String passwordHash
        + DateTime createdAt
        + DateTime updatedAt
    }

    class UserRole {
        <<enumeration>>
        + ADMIN
        + MANAGER
        + USER
    }

    User --> UserRole : role
    User "0..*" --> "0..*" User : managers

    %% ========== INVITES ==========

    class Invite {
        + int id
        + String email
        + int? inviteeId
        + int invitedById
        + DateTime expiresAt
        + DateTime? respondedAt
        + DateTime createdAt
    }

    class InviteStatus {
        <<enumeration>>
        + PENDING
        + ACCEPTED
        + DECLINED
        + CANCELLED
        + EXPIRED
    }

    Invite --> InviteStatus : status
    Invite --> User : invitee
    Invite --> User : invitedBy

    note for Invite "Invite system for adding users to managed users.\nIf inviteeId is null: user doesn't exist yet.\nExpires after 7 days if no response."

    %% ========== PROGRAM & BLOCKS ==========

    class Program {
        + int id
        + int version
        + String name
        + String description
        + List~int~? sharedWithUserIds
        + List~ProgramTemplateField~? templateFields
        + DateTime createdAt
        + DateTime updatedAt
        + isTemplate() boolean
        + isResolved() boolean
        + instantiate(fieldValues) Program
    }

    note for Program "Unified template and instance model.\nIf templateFields is null/empty: fully resolved program.\nIf templateFields is populated: template requiring setup.\nVersioning: composite key (programId, version)."

    class ProgramTemplateField {
        + String fieldName
        + String description
        + String placeholderText
        + String defaultValue
        + List~String~? options
        + List~String~ targets
    }

    note for ProgramTemplateField "targets use JSONPath-style field references:\n'elements[*:RestBlock].durationSeconds'\n'elements[0:ExerciseBlock].exercise.stance'"

    class SetupPageConfig {
        + String title
        + String instructions
    }

    class Chart {
        <<abstract>>
        + int id
        + String title
        + computeResults(ProgramSession) ChartResult
    }

    class StandardDeviationChart {
        + List~int~ sessionIndices
        + String metric
    }

    class PhaseComparisonChart {
        + List~int~ phaseAIndices
        + List~int~ phaseBIndices
        + ComparisonMetric comparisonMetric
    }

    class ImprovementSummaryChart {
        + int baselineSessionIndex
        + List~int~ targetSessionIndices
    }

    class ComparisonMetric {
        <<enumeration>>
        + MEAN_DIFFERENCE
        + PERCENT_IMPROVEMENT
        + STATISTICAL_SIGNIFICANCE
        + VARIANCE_REDUCTION
    }

    Chart <|-- StandardDeviationChart
    Chart <|-- PhaseComparisonChart
    Chart <|-- ImprovementSummaryChart

    PhaseComparisonChart --> ComparisonMetric : comparisonMetric

    class ProgramElement {
        <<abstract>>
        + int id
        + String title
    }

    class ExerciseBlock {
        + Map~String,String~? templateValueOverrides
        + isResolved() boolean
    }

    class RestBlock {
        + int? durationSeconds
        + String instructions
        + boolean allowEarlyCompletion
    }

    class QuestionnaireBlock {
        + List~Question~ questions
    }

    class ProgramGroup {
        + List~ProgramElement~ children
        + ProgramGroupMode mode
        + List~int~? manualOrder
        + String description
    }

    class ProgramGroupMode {
        <<enumeration>>
        + SEQUENTIAL
        + CROSSOVER_MANUAL
        + CROSSOVER_LEAST_FREQUENT
        + CROSSOVER_RANDOM
    }

    Program --> User : createdBy
    Program --> VisibilityMode : visibilityMode
    Program "1" o-- "0..*" ProgramTemplateField : templateFields
    Program *-- SetupPageConfig : setupPage
    Program "1" *-- "0..*" Chart : charts
    Program "1" *-- "0..*" ProgramElement : elements

    ProgramElement <|-- ExerciseBlock
    ProgramElement <|-- RestBlock
    ProgramElement <|-- QuestionnaireBlock
    ProgramElement <|-- ProgramGroup

    ProgramGroup --> ProgramGroupMode : mode
    ProgramGroup "1" *-- "0..*" ProgramElement : children

    ExerciseBlock --> Exercise : exercise

    %% ========== PROGRAM EXECUTION ==========

    class ProgramRunProgress {
        + int id
        + int userId
        + int programId
        + int programVersion
        + Object resolvedProgram
        + int currentBlockIndex
        + List~String~ completedSessionIds
        + DateTime createdAt
        + DateTime updatedAt
    }

    note for ProgramRunProgress "Tracks in-progress runs only.\nDeleted when run completes or is abandoned.\nProgramSession created only upon completion."

    class ProgramSession {
        + int id
        + int programId
        + int programVersion
        + List~String~ completedSessionIds
        + Object resolvedProgram
        + DateTime completedAt
        + int totalDurationSeconds
    }

    note for ProgramSession "Created only when a run completes.\nReferences finished session IDs, not in-progress state."

    class RestBlockResult {
        + int plannedDurationSeconds
        + int actualDurationSeconds
        + boolean skipped
        + DateTime startTime
        + DateTime endTime
    }

    class QuestionnaireResult {
        + List~String~ answers
        + DateTime completedAt
    }

    ProgramRunProgress --> User : user
    ProgramRunProgress --> Program : program

    ProgramSession --> User : user
    ProgramSession --> Program : program
    ProgramSession "1" o-- "0..*" RestBlockResult : restResults
    ProgramSession "1" o-- "0..*" QuestionnaireResult : questionnaireResults

    RestBlockResult --> RestBlock : block
    QuestionnaireResult --> QuestionnaireBlock : block

    %% ========== CHART RESULTS ==========

    class ChartResult {
        <<abstract>>
        + String chartId
        + DateTime computedAt
    }

    note for ChartResult "Computed on demand from raw session data.\nNot persisted in the database."

    class StandardDeviationChartResult {
        + List~SessionMetrics~ sessionMetrics
        + double overallMean
        + double overallSD
    }

    class SessionMetrics {
        + int sessionId
        + double pitchSD
        + double rollSD
        + double combinedSD
    }

    class PhaseComparisonResult {
        + PhaseMetrics phaseA
        + PhaseMetrics phaseB
        + ComparisonMetrics comparison
    }

    class PhaseMetrics {
        + List~int~ sessionIds
        + double meanPitchSD
        + double meanRollSD
        + int sampleCount
    }

    class ComparisonMetrics {
        + double meanDifference
        + double percentImprovement
        + double? pValue
    }

    class ImprovementSummaryResult {
        + BaselineMetrics baseline
        + List~TargetMetrics~ targets
        + OverallImprovement overall
    }

    class BaselineMetrics {
        + int sessionId
        + double pitchSD
        + double rollSD
    }

    class TargetMetrics {
        + int sessionId
        + double pitchSD
        + double rollSD
        + double improvementPercent
    }

    class OverallImprovement {
        + double averageImprovement
        + int improvedCount
        + int unchangedCount
        + int worsenedCount
    }

    ChartResult <|-- StandardDeviationChartResult
    ChartResult <|-- PhaseComparisonResult
    ChartResult <|-- ImprovementSummaryResult

    StandardDeviationChartResult "1" *-- "0..*" SessionMetrics : sessionMetrics
    PhaseComparisonResult *-- PhaseMetrics : phaseA
    PhaseComparisonResult *-- PhaseMetrics : phaseB
    PhaseComparisonResult *-- ComparisonMetrics : comparison
    ImprovementSummaryResult *-- BaselineMetrics : baseline
    ImprovementSummaryResult "1" *-- "0..*" TargetMetrics : targets
    ImprovementSummaryResult *-- OverallImprovement : overall

    ChartResult --> Chart : chart
```

### Key Design Principles (Planned)

#### User & Permission Model

- **Three Roles** (single role per user):
  - `ADMIN`: System administration, can create managers
  - `MANAGER`: Create exercises/programs, invite users, share content
  - `USER`: Execute programs, view shared content
- **Role vs Manager Relationship**: Role defines *capabilities*, manager relationship defines *access scope*
- **Many-to-many relationships**: Users can belong to multiple managers
- **Visibility Modes** (4 total): PUBLIC, PRIVATE, SHARED, SHARED_CREATOR_USERS
- **Fork-on-Edit**: Only the creator can edit; others must fork

#### Invite System

- **Purpose**: Privacy-preserving way to add users to managed users
- **Flow**: Manager creates invite by email → invitee accepts/declines → user added to manager's managed users
- **States**: PENDING, ACCEPTED, DECLINED, CANCELLED, EXPIRED
- **Expiration**: 7 days (configurable)

#### Program Architecture (Unified Template Model)

- **Unified Model**: Program serves as both template and instance (same pattern as Exercise)
- **ProgramTemplateField**: Defines placeholder fields with JSONPath targets
- **Versioning**: Composite primary key `(programId, version)` — same strategy as Exercise
- **Tree Hierarchy**: `ProgramElement` abstract base with composition pattern
- **ProgramGroup**: Single class with mode-based behavior (SEQUENTIAL, CROSSOVER_MANUAL, CROSSOVER_LEAST_FREQUENT, CROSSOVER_RANDOM)
- **Nested Elements**: Unlimited depth, groups can contain groups

#### Chart System

- **Chart**: Abstract class defining result computations (StandardDeviationChart, PhaseComparisonChart, ImprovementSummaryChart)
- **Session Selection**: Simple integer indices into the session list
- **Results**: Computed on demand from raw session data (not persisted), strongly-typed per chart type

#### Program Execution Model

- **ProgramRunProgress**: Tracks in-progress runs only; deleted when run completes or is abandoned
- **ProgramSession**: Created only at finalization (COMPLETED or CANCELLED); immutable record of completed run
- **Session Upload**: Sessions uploaded after each exercise block finishes, appended to `completedSessionIds`
