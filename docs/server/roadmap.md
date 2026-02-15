# Server Implementation Roadmap

> **Last Updated**: 2025-12-07

## Milestone 1: Foundation (Auth + Exercises + Sharing)

**Goal**: Managers can create, manage, and share exercises; users can browse their library.

### Auth System
- JWT tokens (access + refresh)
- Login/logout/refresh endpoints
- Password hashing

### User Management
- CRUD for users (respecting role hierarchy: ADMIN → MANAGER → USER)
- Invite system (email-based, for adding users to managed users)

### Exercise Management
- CRUD with versioning (exerciseId + version composite key)
- Template fields (ExerciseTemplateField)
- ExerciseConfig (immutable, referenced by exercises)

### Sharing
- Visibility modes (PUBLIC, PRIVATE, SHARED, SHARED_CREATOR_USERS)
- sharedWithUserIds management
- Fork endpoint
- Access filtering on list endpoints

---

## Milestone 2: Programs + Execution

**Goal**: Full program execution flow with data collection.

### Program Management
- CRUD with versioning
- ProgramElements: ExerciseBlock, RestBlock, ProgramGroup
- Program template fields with JSONPath targets
- Sharing (same model as exercises)

### Execution
- ProgramRunProgress (in-progress tracking)
- Session upload (CSV storage for sensor data)
- ProgramSession (finalized records)
- Resume capability

---

## Milestone 3: Analytics + Questionnaires

**Goal**: Chart computation and structured data collection.

### Charts
- StandardDeviationChart
- PhaseComparisonChart
- ImprovementSummaryChart
- On-demand computation from raw session data

### Questionnaires
- QuestionnaireBlock as ProgramElement
- Question types (rating, multiple choice, text, yes/no, Likert)
- Response storage

---

## Related Documents

- [Implementation Decisions](./implementation-decisions.md) - Architectural decisions
- [API Specification](./api-specification.md) - REST endpoint definitions
- [Vision](../vision.md) - Platform vision and domain concepts
