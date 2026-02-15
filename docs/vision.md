# VestiCore Program System Vision

> 🚧 **Design Document**: This describes the target architecture for the VestiCore platform.

## Purpose
Establish a unified vision for the next-generation VestiCore platform where **programs** replace legacy studies and drive both the Flutter app refactor and backend redesign. The document captures how programs, exercises, blocks, permissions, data flow, and analytics should work so all teams can build toward the same target.

## Guiding Principles
- **Manager-authored, data-backed programs**: Programs and exercises live on the backend, ensuring shareability, auditing, and reuse across devices.
- **Separation of roles**: Managers craft and curate; users execute and review. Access is manager-controlled: exercises can be shared explicitly with specific users or made publicly available. Managers can revoke public status or specific access grants at any time.
- **Composable blocks**: Exercises, rests, charts, and future additions form reusable building units.
- **Deterministic execution**: Each run captures the exact configuration snapshot and raw data required for reproducible analysis.
- **Scalable hierarchy**: Nested grouping enables complex designs (e.g., crossover studies) without exposing structural complexity to end users.

## Roles & Permissions

### Role Hierarchy
**ADMIN → MANAGER → USER** (capability inheritance: each role can do everything the roles below can do)

| Role | Created By | Can Create |
|------|-----------|------------|
| ADMIN | Database script (manual) | MANAGER, USER |
| MANAGER | ADMIN | USER only |
| USER | MANAGER | Nothing |

### Role Capabilities
- **Admin**
  - Bootstraps the system, creates managers, and manages platform-level settings.
  - Can do everything a manager can do.
- **Manager**
  - Full access to exercise and program builders, consoles, and analytics configuration.
  - Owns the exercises/programs they create; controls visibility via visibility modes.
  - Can do everything a user can do.
- **User**
  - No builder or console access.
  - Can run shared exercises directly (live feedback) or complete assigned programs.
  - Sees exercise and program libraries filtered to assets they have access to.

### Visibility Modes
Every exercise and program has a `visibilityMode` that controls who can see and execute it:

| Mode | Description |
|------|-------------|
| `PUBLIC` | Everyone can see and execute |
| `PRIVATE` | Only creator can see |
| `SHARED` | Creator + specific users listed in `sharedWithUserIds` |
| `SHARED_CREATOR_USERS` | Creator + all users managed by creator (dynamic lookup) |

**Key behaviors:**
- `SHARED_CREATOR_USERS` is dynamic: adding/removing managed users immediately affects visibility
- `SHARED` uses explicit `sharedWithUserIds` array on the exercise/program

### Fork-on-Edit Pattern
**Only the creator can edit an exercise or program.** Others who want to modify must **fork** to create their own copy.

- Simplifies permission model (no edit permissions to track)
- Clear ownership: creator owns the asset
- Forking creates clean audit trail
- Non-creators can still view, execute, and fork—just not modify the original

## Core Domain Concepts

### Exercise System
- **Exercise** (unified template and instance model)
  - Single entity that can function as either a template (with unresolved fields) or a fully resolved instance.
  - When `templateFields` is populated, the exercise requires configuration before execution.
  - When `templateFields` is null/empty, the exercise is fully resolved and ready for execution.
  - **Template fields** define placeholders (e.g., stance, duration, instructions) that must be filled when adding the exercise to a program.
  - Managers can create reusable exercise configurations and share them; users receive exercises in their library.
  - Uses versioning: edits update in place while unreferenced, but once used in a program or executed, a new immutable version is created.

### Program System
- **Program** (unified template and instance model)
  - Like Exercise, a single entity that can function as template or resolved instance.
  - When `templateFields` is populated, the program requires setup before execution (shows setup page to user).
  - When `templateFields` is null/empty, the program is fully resolved and ready to execute.
  - **Template fields** use JSONPath-style targets to populate multiple blocks at once:
    - `elements[*:RestBlock].durationSeconds` - set duration for all rest blocks
    - `elements[0:ExerciseBlock].exercise.stance` - set stance for first exercise block
  - Ordered tree of **ProgramElements** (exercises, rests, questionnaires, groups) with arbitrary nesting depth.
  - **ProgramGroup** supports multiple execution modes:
    - `SEQUENTIAL`: Fixed order execution
    - `CROSSOVER_MANUAL`: User selects arm at runtime
    - `CROSSOVER_LEAST_FREQUENT`: System assigns least-executed arm (counterbalancing)
    - `CROSSOVER_RANDOM`: Random arm assignment
  - Optional **SetupPage** and **ResultsPage** configurations.
  - Stored on backend; users see curated library of shared programs.

### Program Elements (Building Blocks)
- **ExerciseBlock**
  - References an Exercise (template or resolved).
  - Can override exercise template fields via `templateValueOverrides`.
  - If the referenced Exercise has unresolved template fields and no overrides, the program must provide values during setup.
- **RestBlock**
  - Timer-based rest period with duration, instructions, and early completion option.
  - Duration can be left unset, requiring program-level template field to configure it.
- **QuestionnaireBlock**
  - Presents questions to user; collects structured responses.
  - Supports multiple question types (rating, multiple choice, text, yes/no, Likert).
- **ProgramGroup**
  - Container for nested ProgramElements with execution mode control.
  - Enables complex study designs (crossover, sequential phases, randomization).

### Analysis System
- **Chart** (abstract)
  - Reusable computation/visualization component for results pages.
  - Configured with session indices to specify which data to analyze.
  - Results are computed on demand from raw session data; the backend does not persist chart outputs.
- **StandardDeviationChart**: Charts orientation stability metrics for selected sessions.
- **PhaseComparisonChart**: Compares two phases (sets of sessions) with statistical metrics.
- **ImprovementSummaryChart**: Analyzes improvement from baseline to target sessions.
- Results are **strongly-typed** (not generic JSON) for each chart type and produced transiently when requested.

## Program Authoring Experience (Manager)

### Building Programs
1. **Builder Overview**: Visual tree editor showing groups, blocks, and nested structure. Drag-and-drop interface for adding exercises, rests, questionnaires, and groups.
2. **Block Palette**:
   - **Exercise**: Add from library (template or resolved) with optional overrides
   - **Rest**: Configure duration and instructions (or leave unset for program-level configuration)
   - **Questionnaire**: Add questions with validation rules
   - **Group**: Wrap blocks in groups with execution modes (sequential, crossover variants)
3. **Template Field Configuration**:
   - When creating a program with unresolved fields, define **ProgramTemplateFields**:
     - Field name and description (shown in setup UI)
     - Default value and placeholder text
     - Options list (for dropdowns)
     - **Targets**: JSONPath-style field references (e.g., `elements[*:RestBlock].durationSeconds`)
   - System validates targets reference valid fields at save time
   - Users fill these fields in setup page before program execution
4. **Exercise Integration**:
   - Add exercises from shared library (templates or resolved instances)
   - Override exercise template fields at block level via `templateValueOverrides`
   - Or leave unresolved and configure via program template fields
5. **Chart Configuration**:
   - Add charts to results page
   - Configure session indices to specify which data to analyze
   - Preview expected outputs based on chart types
6. **Version Snapshotting**: Each save creates a new immutable version. Historical versions remain queryable to preserve past session context.
7. **Sharing Controls**: Set visibility mode (`PUBLIC`, `PRIVATE`, `SHARED`, `SHARED_CREATOR_USERS`) and optionally populate `sharedWithUserIds` for `SHARED` mode.

### Exercise Management
- **Creation**: Define exercise with device config (segments, audio, haptic, deadzone, streaming, metronome, home movement, end conditions), UI metadata (name, instructions, colors, etc.), and optional template fields.
- **Template Fields**: Specify which fields require configuration when used:
  - Field name, description, default value, placeholder
  - Options list for dropdown fields
  - Target field name in Exercise class (e.g., `stance`, `instructions`)
- **Editing & Versioning**: Edits update in place while unreferenced; once used in program or executed, new version created.
- **Sharing**: Set visibility mode and optionally `sharedWithUserIds`. Other managers can view and fork (fork-on-edit pattern).
- **Library View**:
  - Managers see own exercises plus exercises shared with them (can fork to modify)
  - Users see only exercises shared with them
  - Filter by template status, activity type, stance

## Program Execution (User)
1. **Selection**: User chooses a shared exercise for live feedback or a program to run.
2. **Detail Page** (optional per program): Shows instructions; user can proceed when ready.
3. **Execution Flow**
   - User only sees progress through blocks (e.g., “Block 1 of 6”). Group hierarchies remain hidden.
   - Live exercises stream data to the device per the resolved config snapshot.
   - Rest blocks show countdown timers; future blocks (e.g., questionnaires) will plug in seamlessly.
4. **Results Page** (optional): Displays composed charts for the run (visualizations, tables, summaries). Multiple charts can appear on the page in the configured order; charts are computed on demand from stored raw data.
5. **Live Exercise Shortcut**: For quick sessions, user runs a standalone exercise (no group context) using the shared finalized configuration.

## Backend Responsibilities
- **Asset Storage**: Persist programs, program versions, exercise templates, finalized exercises, chart configurations, and sharing metadata.
- **Access Control**: Enforce role restrictions and sharing rules when listing or mutating assets.
- **Version Snapshotting**
  - Programs: Every publication/save creates a new immutable version. Users always execute against a specific version ID.
  - Exercises: When a program uses a template, store the fully resolved exercise payload inside the program version.
- **Execution Logging**
  - For every run, persist: user, time, program version/exercise ID, and raw device data; chart outputs are recomputed on demand and not stored long-term.
  - Track in-progress runs in a lightweight progress store (resolved program, currentBlockIndex, completedSessionIds); create a finalized ProgramSession record only when the run completes. Sessions are stored only when an exercise block finishes; cancelled/abandoned runs are deleted from progress without a ProgramSession.
  - Maintain links so historical sessions always reference the configuration snapshot used at runtime.
- **Device Metadata**
  - Store device details per session as metadata (deviceId, firmwareVersion, hardwareVersion) without a separate Device table in this iteration.
- **Data APIs**
  - Libraries: list programs/exercises visible to the current user.
  - Execution: start/complete program runs, upload raw data, compute charts on demand.
  - Administration: manage shares, assign assets to users and managers, review usage history.

## Analysis & Reporting
- **Chart Catalog**: Backend/API exposes available chart types (StandardDeviationChart, PhaseComparisonChart, ImprovementSummaryChart) with required configuration.
- **Results Composition**: Program's charts list stores ordered chart configurations with session index specifications.
- **Execution Flow**:
  1. User completes program → All sessions collected
  2. When charts are needed, the client (or a future server endpoint) computes them from stored raw data
  3. Results are transient (not persisted), but strongly-typed structures are used in memory/UI
- **Historical Review**: Managers inspect past runs by combining stored raw data + resolved program snapshot and computing charts on demand.

## Extensibility Roadmap
- **Expanded Block Types**: Questionnaire, passive monitoring, conditional logic blocks.
- **Scheduling Enhancements**: Participant assignments to group correlations, calendar integration, automated crossover sequencing.
- **Collaboration Tools**: Comments, draft workflows, template duplication between managers.
- **Data Science Hooks**: Export pipelines, custom chart SDK, integration with external analytics.

## Outstanding Considerations
- Define the exact correlation rule language for group schedules (e.g., crossover, randomized order, repeats).
- Specify coordinated version numbering (semantic vs incremental) and retention policies.
- Decide on UI/UX patterns for editing large nested structures (tree view, timeline view, etc.).
- Plan migrations from existing study data into the new program model when ready.
