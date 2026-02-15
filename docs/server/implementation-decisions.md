# Server Implementation Decisions

> **Last Updated**: 2025-12-05
> **Status**: Decided

This document captures architectural and implementation decisions made for the VestiCore server refactor.

## Implementation Order

**Decision**: Server first, then app.

**Rationale**:
- Domain model is well-defined in vision.md and class-diagram.md
- Server forms the foundation - app depends on API
- Server development can proceed without app changes
- Easier to validate API design before app integration

---

## Authentication & Authorization

### Authentication Method
**Decision**: JWT tokens

**Rationale**:
- Standard for mobile apps
- Stateless server (no session storage needed)
- Easy to implement refresh token flow

### User Hierarchy
**Decision**: ADMIN → MANAGER → USER

| Role | Created By | Can Create |
|------|-----------|------------|
| ADMIN | Database script (manual) | MANAGER, USER |
| MANAGER | ADMIN | USER only |
| USER | MANAGER | Nothing |

**Admin Bootstrap**: Admin user created manually via database script on server. No self-registration for admin.
**Capability hierarchy**: Admin can do everything a manager can; manager can do everything a user can.

### Role vs Manager Relationship
**Decision**: Single role per user; manager relationship is separate from role.

**Role** defines *capabilities* (what you can do):
- `USER`: Execute programs, view shared content
- `MANAGER`: Create exercises/programs, invite users, share content
- `ADMIN`: Create managers, system administration

**Manager relationship** defines *access scope* (what you can access):
- Being in a manager's "managed users" list means that manager can share content with you
- A MANAGER can be added to another MANAGER's managed users (enables collaboration)
- Role capabilities remain unchanged regardless of manager relationships

**Example**:
- Alice (MANAGER) creates balance exercises
- Bob (MANAGER) wants to use Alice's exercises
- Alice invites Bob → Bob is now in Alice's managed users
- Alice sets exercises to `SHARED_CREATOR_USERS` visibility → Bob immediately sees them
- Bob retains full MANAGER capabilities (can create his own content)
- If Bob wants to modify an exercise, he must fork it (creates his own copy)

**Rationale**:
- Keeps role model simple (single role per user)
- Separates "what can you do" from "who can share with you"
- Enables manager-to-manager collaboration
- Avoids complexity of multiple roles per user

### Sharing Model
**Decision**: Simplified sharing with 4 visibility modes and no separate share tables.

**Visibility Modes**:

| Mode | Description |
|------|-------------|
| `PUBLIC` | Everyone can see and execute |
| `PRIVATE` | Only creator can see |
| `SHARED` | Specific users listed in `sharedWithUserIds` |
| `SHARED_CREATOR_USERS` | All users managed by creator (dynamic) |

**Key Design Choices**:
- `sharedWithUserIds` array directly on Exercise/Program (no separate ExerciseShare/ProgramShare tables)
- `SHARED_CREATOR_USERS` is dynamic: adding/removing managed users immediately affects visibility
- **Fork-on-edit pattern**: Only creator can edit; others must fork to modify
- No separate edit permissions - simplifies the model significantly

**Why no separate Share tables?**
- Simpler data model
- Fewer tables to maintain
- `sharedWithUserIds` array sufficient for `SHARED` mode
- `SHARED_CREATOR_USERS` uses existing manager relationship (dynamic lookup)

**Why fork-on-edit instead of edit permissions?**
- Much simpler model (no editorIds tracking)
- Clear ownership: creator owns the asset
- Forking creates clean audit trail
- Non-creators can still use and fork, just not modify original

---

## User Assignment (Invite System)

**Decision**: Invite-based system for adding users to a manager's managed users.

**Why not direct user listing?**
- Privacy: Managers shouldn't see all users in the system
- Security: Prevents user enumeration attacks
- Consent: User should be aware they're being managed

**Invite Flow**:
1. Manager creates invite by email address
2. Server checks if email exists:
   - **User exists**: Creates pending invite, notifies user
   - **User doesn't exist**: Creates pending invite with registration link
3. Invitee accepts or declines:
   - **Accept**: Added to manager's managed users
   - **Decline**: Invite deleted, manager notified
4. Manager can cancel pending invites
5. Manager can remove users from their managed users (revoke relationship)

**Invite States**:
- `PENDING`: Waiting for invitee response
- `ACCEPTED`: User added to managed users (invite record kept for audit)
- `DECLINED`: User rejected (invite record kept for audit)
- `CANCELLED`: Manager cancelled before response
- `EXPIRED`: No response within expiration period

**Invite Expiration**: 7 days (configurable)

**Constraints**:
- Cannot invite yourself
- Cannot invite someone already in your managed users
- One active (PENDING) invite per email per manager

---

## Offline Support

**Decision**: Minimal offline support for simplicity.

| Feature | Offline? | Notes |
|---------|----------|-------|
| Live feedback (exercise execution) | Yes | Core functionality |
| Browse exercise library | No | Requires server connection |
| Program setup page | No | Requires server connection |
| Create/edit exercises | No | Requires server connection |
| Session upload | Queued | Upload when connection restored |

**Rationale**: Keep first implementation simple. Can add caching/sync later.

---

## Template Resolution

**Decision**: App-side resolution (templates stored on server, resolved on app).

**What's stored on server**:
- Exercise/Program **templates** (with `templateFields` populated)
- **Resolved snapshots** in ProgramSession (the actual config that was executed)

**Execution Flow**:
1. Manager creates Program Template → saved to server
2. User browses library → app fetches template from server
3. App shows setup page → user fills in template fields (e.g., stance, duration)
4. App resolves template locally: `program.instantiate(fieldValues)`
5. App executes resolved program (sends ExerciseConfig to device)
6. App uploads ProgramSession with:
   - `resolvedProgram`: The filled-in configuration snapshot
   - Sessions: Sensor data from execution

**Why app-side resolution?**
- Works offline after initial template fetch
- Server doesn't need template resolution logic
- App already has the template and user input

**Server still stores**:
- Original templates (for reuse)
- Resolved snapshots (for reproducibility/audit)

---

## Session Upload Strategy

**Decision**: Progress tracked separately; sessions saved only when finished.

**Flow**:
1. User starts program → App creates a `ProgramRunProgress` entry on server with resolved program snapshot and `currentBlockIndex = 0`.
2. After each exercise block completes → App uploads the finished Session (with block index and runId); server stores session and appends its sessionId to `completedSessionIds` in the progress entry.
3. App updates progress (`currentBlockIndex`) as it advances through blocks.
4. After program completes → Server finalizes progress into a `ProgramSession` record that references the completed sessionIds and removes the progress entry. If the run is abandoned/cancelled, the progress entry can be deleted without creating a ProgramSession.

**Rationale**:
- Avoids partial session storage; only finished blocks create sessions.
- Progress is resumable without polluting the finalized history.
- Keeps final ProgramSession records immutable summaries of completed runs.

---

## Program Resume

**Decision**: Server tracks in-progress runs via `ProgramRunProgress`.

**Stored on server**:
- `currentBlockIndex`: Which block user is on
- `completedSessionIds`: Session IDs for completed exercise blocks
- `resolvedProgram`: Snapshot used for execution

**Resume flow**:
1. App fetches `ProgramRunProgress` by runId
2. App reads `currentBlockIndex`, `completedSessionIds`, and `resolvedProgram`
3. App resumes from that block and continues uploading finished sessions

---

## Chart Computation

**Decision**: Compute on demand; do not persist chart results on the backend.

**Flow**:
1. Program completes; raw session data is stored.
2. When charts are needed, the client (or a future server endpoint) derives chart results from the stored raw data.
3. No ChartResult rows are persisted; outputs are transient.

**Rationale**:
- Keeps storage minimal (raw data only) while retaining reproducibility.
- Avoids stale cached analytics when chart definitions change.
- Still compatible with offline computation on the client.

---

## Device Information

**Decision**: No separate Device table. Store device info in Session metadata.

**Session.deviceMetadata stores**:
- `deviceId`: Hardware identifier (e.g., "VESTI-001")
- `hardwareVersion`: PCB version
- `firmwareVersion`: Current firmware

**Rationale**:
- Simpler model for research prototype
- Device info is already captured per-session
- Fleet management can be added later if needed
- Follows YAGNI principle

---

## Backward Compatibility

**Decision**: None required.

- No production version exists yet
- Remove all deprecated Study-based code
- Clean implementation of Program-based model

---

## Data Storage

### Sensor Data
**Decision**: CSV files (keep existing pattern)

- Orientation, deadzone, home position stored as CSV
- Database stores folder path reference
- Good for analysis tools (R, Python, MATLAB)

### Configuration Data
**Decision**: PostgreSQL with Prisma ORM

- Exercises, Programs, Users in relational tables
- ExerciseConfig as immutable entities (no versioning, create new for changes)
- JSONB for complex nested structures (elements, charts)

---

## Related Documents

- [API Specification](./api-specification.md) - REST endpoint definitions
- [Vision](../vision.md) - Platform vision and domain concepts
- [Vision Details](../vision-details.md) - Detailed design rationale
- [Class Diagram](../class-diagram.md) - Complete domain model
