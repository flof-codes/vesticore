# VestiCore REST API Specification

> **Version**: 1.0.0
> **Last Updated**: 2025-12-05
> **Status**: Draft

> **⚠️ PLANNED — NOT YET IMPLEMENTED**
> This document describes the target API design for future development. The endpoints below do not exist in the current codebase. For the currently available API, see `server/README.md`.

## Overview

This document defines the REST API for the VestiCore platform, enabling communication between the Flutter app and Node.js backend server.

### Design Principles

- **JWT Authentication**: All endpoints except `/auth/login` require valid JWT token
- **Templates on Server, Resolution on App**: Templates stored on server; app fetches, user configures, app resolves locally, then uploads resolved snapshot after execution
- **Hybrid Session Upload**: Sessions uploaded after each block finishes; progress tracked separately; ProgramSession created only on completion
- **Server-Side Progress Tracking**: Active runs tracked via dedicated progress entries (resume after app restart)
- **Offline-First for Execution**: Live feedback works offline; library/setup requires connection

### Base URL

```
Production: https://api.vesticore.app/v1
Development: http://localhost:3000/api
```

---

## Authentication

### JWT Token Structure

```json
{
  "sub": 123,
  "role": "MANAGER",
  "iat": 1701792000,
  "exp": 1701878400
}
```

| Field | Description |
|-------|-------------|
| `sub` | User ID (subject) |
| `role` | User role: ADMIN, MANAGER, or USER |
| `iat` | Issued at (Unix timestamp) |
| `exp` | Expiration (Unix timestamp) |

### Headers

All authenticated requests must include:
```
Authorization: Bearer <jwt_token>
```

---

## Endpoints

### Authentication

#### POST /auth/login

Authenticate user and receive JWT token.

**Request (with email):**
```json
{
  "email": "user@example.com",
  "password": "securepassword"
}
```

**Request (with username):**
```json
{
  "username": "johndoe",
  "password": "securepassword"
}
```

**Notes:**
- Provide either `email` or `username`, not both
- Server checks which field is provided and looks up user accordingly

**Response (200):**
```json
{
  "success": true,
  "token": "eyJhbGciOiJIUzI1NiIs...",
  "user": {
    "id": 123,
    "email": "user@example.com",
    "username": "johndoe",
    "firstName": "John",
    "lastName": "Doe",
    "role": "MANAGER",
    "createdAt": "2025-01-15T10:30:00Z"
  }
}
```

**Response (401):**
```json
{
  "success": false,
  "error": "Invalid credentials"
}
```

#### POST /auth/refresh

Refresh JWT token before expiration.

**Request:**
```json
{
  "token": "eyJhbGciOiJIUzI1NiIs..."
}
```

**Response (200):**
```json
{
  "success": true,
  "token": "eyJhbGciOiJIUzI1NiIs..."
}
```

#### GET /auth/me

Get current authenticated user.

**Response (200):**
```json
{
  "success": true,
  "user": {
    "id": 123,
    "email": "user@example.com",
    "username": "johndoe",
    "firstName": "John",
    "lastName": "Doe",
    "role": "MANAGER",
    "createdAt": "2025-01-15T10:30:00Z",
    "managers": [
      {"id": 1, "username": "admin", "firstName": "Admin", "lastName": "User"}
    ]
  }
}
```

---

### User Management

#### POST /users

Create a new user. **Requires MANAGER or ADMIN role.**

**Request:**
```json
{
  "email": "newuser@example.com",
  "username": "newuser",
  "firstName": "New",
  "lastName": "User",
  "password": "securepassword",
  "role": "USER"
}
```

**Notes:**
- ADMIN can create MANAGER or USER
- MANAGER can only create USER
- Created user is automatically assigned to the creating manager

**Response (201):**
```json
{
  "success": true,
  "user": {
    "id": 456,
    "email": "newuser@example.com",
    "username": "newuser",
    "firstName": "New",
    "lastName": "User",
    "role": "USER",
    "createdAt": "2025-12-05T14:30:00Z"
  }
}
```

#### GET /users

List users. **Requires MANAGER or ADMIN role.**

**Query Parameters:**
- `role` (optional): Filter by role (MANAGER, USER)
- `limit` (optional): Max results (default: 50)
- `offset` (optional): Pagination offset

**Response (200):**
```json
{
  "success": true,
  "users": [
    {
      "id": 456,
      "email": "user@example.com",
      "username": "user1",
      "firstName": "User",
      "lastName": "One",
      "role": "USER",
      "createdAt": "2025-01-15T10:30:00Z"
    }
  ],
  "total": 25
}
```

**Notes:**
- MANAGER sees only their assigned users
- ADMIN sees all users

#### GET /users/:id

Get user details.

**Response (200):**
```json
{
  "success": true,
  "user": {
    "id": 456,
    "email": "user@example.com",
    "username": "user1",
    "firstName": "User",
    "lastName": "One",
    "role": "USER",
    "createdAt": "2025-01-15T10:30:00Z",
    "managers": [
      {"id": 123, "username": "manager1", "firstName": "Manager", "lastName": "One"}
    ]
  }
}
```

#### PUT /users/:id

Update user. **Requires MANAGER (own users) or ADMIN.**

**Request:**
```json
{
  "username": "updatedname",
  "firstName": "Updated",
  "lastName": "Name",
  "email": "newemail@example.com"
}
```

#### DELETE /users/:id

Delete user. **Requires MANAGER (own users) or ADMIN.**

**Response (200):**
```json
{
  "success": true,
  "message": "User deleted"
}
```

#### DELETE /users/:id/managers/:managerId

Remove a user from a manager's managed users. **Requires MANAGER (own relationship) or ADMIN.**

**Response (200):**
```json
{
  "success": true,
  "message": "User removed from managed users"
}
```

---

### Invites

Invite system for adding users to a manager's managed users. See [Implementation Decisions](./implementation-decisions.md#user-assignment-invite-system) for design rationale.

#### POST /invites

Create a new invite. **Requires MANAGER or ADMIN role.**

**Request:**
```json
{
  "email": "invitee@example.com"
}
```

**Response (201) - User exists:**
```json
{
  "success": true,
  "invite": {
    "id": 1,
    "email": "invitee@example.com",
    "inviteeId": 456,
    "invitee": {
      "id": 456,
      "username": "existinguser",
      "firstName": "Existing",
      "lastName": "User"
    },
    "status": "PENDING",
    "expiresAt": "2025-12-12T14:30:00Z",
    "createdAt": "2025-12-05T14:30:00Z"
  }
}
```

**Response (201) - User doesn't exist:**
```json
{
  "success": true,
  "invite": {
    "id": 2,
    "email": "newuser@example.com",
    "inviteeId": null,
    "status": "PENDING",
    "expiresAt": "2025-12-12T14:30:00Z",
    "createdAt": "2025-12-05T14:30:00Z"
  },
  "registrationRequired": true
}
```

**Error (409) - Already managed:**
```json
{
  "success": false,
  "error": "User is already in your managed users",
  "code": "ALREADY_MANAGED"
}
```

**Error (409) - Pending invite exists:**
```json
{
  "success": false,
  "error": "A pending invite already exists for this email",
  "code": "INVITE_EXISTS"
}
```

#### GET /invites

List invites created by current manager. **Requires MANAGER or ADMIN role.**

**Query Parameters:**
- `status` (optional): Filter by status (PENDING, ACCEPTED, DECLINED, CANCELLED, EXPIRED)
- `limit`, `offset`: Pagination

**Response (200):**
```json
{
  "success": true,
  "invites": [
    {
      "id": 1,
      "email": "invitee@example.com",
      "inviteeId": 456,
      "invitee": {
        "id": 456,
        "username": "existinguser",
        "firstName": "Existing",
        "lastName": "User"
      },
      "status": "PENDING",
      "expiresAt": "2025-12-12T14:30:00Z",
      "createdAt": "2025-12-05T14:30:00Z"
    }
  ],
  "total": 5
}
```

#### GET /invites/received

List invites received by current user (pending invites to accept/decline).

**Query Parameters:**
- `status` (optional): Filter by status (default: PENDING)

**Response (200):**
```json
{
  "success": true,
  "invites": [
    {
      "id": 1,
      "invitedBy": {
        "id": 123,
        "username": "manager1",
        "firstName": "Manager",
        "lastName": "One"
      },
      "status": "PENDING",
      "expiresAt": "2025-12-12T14:30:00Z",
      "createdAt": "2025-12-05T14:30:00Z"
    }
  ]
}
```

#### PUT /invites/:id/accept

Accept an invite. **Requires being the invitee.**

**Response (200):**
```json
{
  "success": true,
  "invite": {
    "id": 1,
    "status": "ACCEPTED",
    "respondedAt": "2025-12-06T10:00:00Z"
  },
  "manager": {
    "id": 123,
    "username": "manager1",
    "firstName": "Manager",
    "lastName": "One"
  }
}
```

#### PUT /invites/:id/decline

Decline an invite. **Requires being the invitee.**

**Response (200):**
```json
{
  "success": true,
  "invite": {
    "id": 1,
    "status": "DECLINED",
    "respondedAt": "2025-12-06T10:00:00Z"
  }
}
```

#### DELETE /invites/:id

Cancel a pending invite. **Requires being the invite creator (manager).**

**Response (200):**
```json
{
  "success": true,
  "message": "Invite cancelled"
}
```

**Error (400) - Not pending:**
```json
{
  "success": false,
  "error": "Only pending invites can be cancelled",
  "code": "INVALID_STATE"
}
```

---

### Exercises

#### POST /exercises

Create a new exercise. **Requires MANAGER role.**

**Request:**
```json
{
  "name": "Balance Test",
  "description": "30-second balance assessment",
  "instructions": "Stand still with feet together",
  "shortInstructions": "Balance 30s",
  "expectedDuration": "30 seconds",
  "displayColor": "#4CAF50",
  "showStopButton": true,
  "countdownDisplay": "numeric",
  "activity": "BALANCE",
  "visibilityMode": "SHARED_CREATOR_USERS",
  "sharedWithUserIds": null,
  "stance": {
    "baseStance": "TWO_FEET",
    "ground": "HARD_GROUND",
    "hands": "FREE",
    "eyes": "OPEN"
  },
  "deviceConfig": {
    "countdown_sec": 3,
    "segments": [
      {
        "max_duration_ms": 30000,
        "audio": {
          "gain": 1.0,
          "frequency": {"inputs": [{"axis": "pitch"}], "base_hz": 300, "max_hz": 1700}
        }
      }
    ]
  },
  "templateFields": null
}
```

**Notes:**
- `sharedWithUserIds` is only used when `visibilityMode = SHARED`
- For `SHARED_CREATOR_USERS`, access is determined dynamically via manager relationship

**Response (201):**
```json
{
  "success": true,
  "exercise": {
    "exerciseId": 1,
    "version": 1,
    "name": "Balance Test",
    "visibilityMode": "SHARED_CREATOR_USERS",
    "sharedWithUserIds": null,
    "createdBy": {"id": 123, "username": "manager1"},
    "createdAt": "2025-12-05T14:30:00Z",
    "isTemplate": false
  }
}
```

#### GET /exercises

List exercises visible to current user.

**Query Parameters:**
- `activity` (optional): Filter by activity type (BALANCE, WALK, STABILIZATION_JUMP)
- `isTemplate` (optional): Filter templates (true/false)
- `visibilityMode` (optional): Filter by visibility
- `search` (optional): Search name/description
- `limit` (optional): Max results (default: 50)
- `offset` (optional): Pagination offset

**Response (200):**
```json
{
  "success": true,
  "exercises": [
    {
      "exerciseId": 1,
      "version": 1,
      "name": "Balance Test",
      "description": "30-second balance assessment",
      "activity": "BALANCE",
      "visibilityMode": "PUBLIC",
      "isTemplate": false,
      "createdBy": {"id": 123, "username": "manager1"},
      "createdAt": "2025-12-05T14:30:00Z"
    }
  ],
  "total": 15
}
```

**Visibility Rules:**
- Returns exercises where:
  - `visibilityMode = PUBLIC`, OR
  - `createdById = currentUser.id`, OR
  - `visibilityMode = SHARED` AND `currentUser.id` is in `sharedWithUserIds`, OR
  - `visibilityMode = SHARED_CREATOR_USERS` AND user is managed by creator
- ADMIN bypasses all visibility checks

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

**Note:** Adding/removing users from managed users immediately affects `SHARED_CREATOR_USERS` visibility (no background sync needed).

#### GET /exercises/:exerciseId

Get exercise by ID (returns latest version).

**Query Parameters:**
- `version` (optional): Specific version number

**Response (200):**
```json
{
  "success": true,
  "exercise": {
    "exerciseId": 1,
    "version": 1,
    "name": "Balance Test",
    "description": "30-second balance assessment",
    "instructions": "Stand still with feet together",
    "shortInstructions": "Balance 30s",
    "expectedDuration": "30 seconds",
    "displayColor": "#4CAF50",
    "showStopButton": true,
    "countdownDisplay": "numeric",
    "activity": "BALANCE",
    "visibilityMode": "SHARED_CREATOR_USERS",
    "sharedWithUserIds": null,
    "stance": {
      "baseStance": "TWO_FEET",
      "ground": "HARD_GROUND",
      "hands": "FREE",
      "eyes": "OPEN"
    },
    "deviceConfig": {
      "countdown_sec": 3,
      "segments": [...]
    },
    "templateFields": null,
    "createdBy": {"id": 123, "username": "manager1"},
    "createdAt": "2025-12-05T14:30:00Z",
    "updatedAt": "2025-12-05T14:30:00Z"
  }
}
```

#### PUT /exercises/:exerciseId

Update exercise. **Requires MANAGER role and ownership (fork-on-edit for non-creators).**

**Versioning Behavior:**
- If exercise has no ProgramSession references → update in place
- If exercise has references → creates new version

**Request:**
```json
{
  "name": "Updated Balance Test",
  "description": "Updated description"
}
```

**Response (200):**
```json
{
  "success": true,
  "exercise": {
    "exerciseId": 1,
    "version": 2,
    "name": "Updated Balance Test"
  },
  "newVersionCreated": true
}
```

#### DELETE /exercises/:exerciseId

Delete exercise. **Requires MANAGER role and ownership.**

**Response (200):**
```json
{
  "success": true,
  "message": "Exercise deleted"
}
```

**Note:** Fails if exercise has Session references.

#### PUT /exercises/:exerciseId/sharing

Update exercise sharing settings. **Requires MANAGER role and ownership.**

**Request:**
```json
{
  "visibilityMode": "SHARED",
  "sharedWithUserIds": [456, 789]
}
```

**Notes:**
- `sharedWithUserIds` is only used when `visibilityMode = SHARED`
- Setting `visibilityMode = SHARED_CREATOR_USERS` ignores `sharedWithUserIds`
- Only the creator can modify sharing settings (fork-on-edit pattern)

**Response (200):**
```json
{
  "success": true,
  "exercise": {
    "exerciseId": 1,
    "version": 1,
    "visibilityMode": "SHARED",
    "sharedWithUserIds": [456, 789]
  }
}
```

#### POST /exercises/:exerciseId/fork

Create a copy of an exercise for modification. **Requires MANAGER role and access to the original.**

**Request:**
```json
{
  "name": "My Balance Test (Modified)"
}
```

**Response (201):**
```json
{
  "success": true,
  "exercise": {
    "exerciseId": 2,
    "version": 1,
    "name": "My Balance Test (Modified)",
    "visibilityMode": "PRIVATE",
    "createdBy": {"id": 456, "username": "manager2"},
    "forkedFrom": {"exerciseId": 1, "version": 1}
  }
}
```

---

### Programs

#### POST /programs

Create a new program. **Requires MANAGER role.**

**Request:**
```json
{
  "name": "Balance Training Program",
  "description": "4-week progressive balance training",
  "visibilityMode": "SHARED_CREATOR_USERS",
  "sharedWithUserIds": null,
  "setupPage": {
    "title": "Welcome",
    "instructions": "This program will assess and improve your balance."
  },
  "elements": [
    {
      "type": "ExerciseBlock",
      "title": "Baseline Assessment",
      "exerciseId": 1,
      "exerciseVersion": 1,
      "templateValueOverrides": null
    },
    {
      "type": "RestBlock",
      "title": "Rest",
      "durationSeconds": 30,
      "instructions": "Take a short break",
      "allowEarlyCompletion": true
    },
    {
      "type": "ExerciseBlock",
      "title": "Training Exercise",
      "exerciseId": 2,
      "exerciseVersion": 1
    }
  ],
  "charts": [
    {
      "type": "StandardDeviationChart",
      "title": "Stability Analysis",
      "sessionIndices": [0, 2],
      "metric": "combined"
    }
  ],
  "templateFields": null
}
```

**Response (201):**
```json
{
  "success": true,
  "program": {
    "programId": 1,
    "version": 1,
    "name": "Balance Training Program",
    "visibilityMode": "SHARED_CREATOR_USERS",
    "sharedWithUserIds": null,
    "isTemplate": false,
    "createdBy": {"id": 123, "username": "manager1"},
    "createdAt": "2025-12-05T14:30:00Z"
  }
}
```

#### GET /programs

List programs visible to current user.

**Query Parameters:**
- `isTemplate` (optional): Filter templates
- `visibilityMode` (optional): Filter by visibility
- `search` (optional): Search name/description
- `limit`, `offset`: Pagination

**Response (200):**
```json
{
  "success": true,
  "programs": [
    {
      "programId": 1,
      "version": 1,
      "name": "Balance Training Program",
      "description": "4-week progressive balance training",
      "visibilityMode": "SHARED_CREATOR_USERS",
      "sharedWithUserIds": null,
      "isTemplate": false,
      "elementCount": 3,
      "createdBy": {"id": 123, "username": "manager1"},
      "createdAt": "2025-12-05T14:30:00Z"
    }
  ],
  "total": 5
}
```

**Visibility Rules:** Same as exercises - see [GET /exercises](#get-exercises) for details.

#### GET /programs/:programId

Get program by ID (returns latest version).

**Query Parameters:**
- `version` (optional): Specific version

**Response (200):**
```json
{
  "success": true,
  "program": {
    "programId": 1,
    "version": 1,
    "name": "Balance Training Program",
    "description": "4-week progressive balance training",
    "visibilityMode": "SHARED_CREATOR_USERS",
    "sharedWithUserIds": null,
    "setupPage": {...},
    "elements": [...],
    "charts": [...],
    "templateFields": null,
    "createdBy": {"id": 123, "username": "manager1"},
    "createdAt": "2025-12-05T14:30:00Z"
  }
}
```

#### PUT /programs/:programId

Update program. **Requires MANAGER role and ownership (fork-on-edit for non-creators).**

**Versioning:** Same rules as exercises.

#### DELETE /programs/:programId

Delete program. **Requires MANAGER role and ownership.**

#### PUT /programs/:programId/sharing

Update program sharing settings. **Requires MANAGER role and ownership.**

Same request/response format as [PUT /exercises/:exerciseId/sharing](#put-exercisesexerciseidsharing).

#### POST /programs/:programId/fork

Create a copy of a program for modification. **Requires MANAGER role and access to the original.**

Same request/response format as [POST /exercises/:exerciseId/fork](#post-exercisesexerciseidfork).

---

### Program Runs (In-Progress Tracking)

#### POST /program-runs

Start a new program run (creates a progress entry).

**Request:**
```json
{
  "programId": 1,
  "programVersion": 1,
  "resolvedProgram": {
    "name": "Balance Training Program",
    "elements": [...],
    "charts": [...]
  }
}
```

**Response (201):**
```json
{
  "success": true,
  "programRun": {
    "id": 200,
    "programId": 1,
    "programVersion": 1,
    "userId": 456,
    "currentBlockIndex": 0,
    "completedSessionIds": [],
    "createdAt": "2025-12-05T14:30:00Z"
  }
}
```

#### GET /program-runs/:id

Fetch in-progress run state for resume.

**Response (200):**
```json
{
  "success": true,
  "programRun": {
    "id": 200,
    "programId": 1,
    "programVersion": 1,
    "userId": 456,
    "currentBlockIndex": 2,
    "completedSessionIds": ["session-uuid-1", "session-uuid-2"],
    "resolvedProgram": {...},
    "createdAt": "2025-12-05T14:30:00Z"
  }
}
```

#### PUT /program-runs/:id/progress

Update progress (current block and finished session ids).

**Request:**
```json
{
  "currentBlockIndex": 3,
  "completedSessionIds": ["session-uuid-1", "session-uuid-2"]
}
```

#### POST /program-runs/:id/rest-result

Record rest block completion for an in-progress run.

**Request:**
```json
{
  "blockIndex": 1,
  "plannedDurationSeconds": 30,
  "actualDurationSeconds": 28,
  "skipped": false
}
```

#### POST /program-runs/:id/questionnaire-result

Record questionnaire completion for an in-progress run.

**Request:**
```json
{
  "blockIndex": 3,
  "answers": ["4", "Good", "Yes"],
  "completedAt": "2025-12-05T14:35:00Z"
}
```

#### POST /program-runs/:id/complete

Finalize a run into a ProgramSession (history record) and remove progress entry.

**Request:**
```json
{
  "totalDurationSeconds": 450,
  "completedSessionIds": ["session-uuid-1", "session-uuid-2"]
}
```

**Response (200):**
```json
{
  "success": true,
  "programSession": {
    "id": 100,
    "programId": 1,
    "programVersion": 1,
    "userId": 456,
    "completedSessionIds": ["session-uuid-1", "session-uuid-2"],
    "completedAt": "2025-12-05T14:37:30Z",
    "totalDurationSeconds": 450
  }
}
```

#### DELETE /program-runs/:id

Cancel a run by deleting its progress entry (no ProgramSession created).

#### GET /program-sessions

List finalized program sessions for current user.

**Query Parameters:**
- `programId` (optional): Filter by program
- `limit`, `offset`: Pagination

#### GET /program-sessions/:id

Get finalized program session details.

**Response (200):**
```json
{
  "success": true,
  "programSession": {
    "id": 100,
    "programId": 1,
    "programVersion": 1,
    "userId": 456,
    "completedSessionIds": ["session-uuid-1", "session-uuid-2"],
    "resolvedProgram": {...},
    "completedAt": "2025-12-05T14:30:00Z",
    "totalDurationSeconds": 450,
    "restResults": [...],
    "questionnaireResults": [...]
  }
}
```

---

### Sessions (Sensor Data)

#### POST /sessions

Upload session sensor data.

**Request:**
```json
{
  "id": "session-uuid-123",
  "programRunId": 200,
  "exerciseBlockIndex": 0,
  "deviceMetadata": {
    "recordingStartTime": "2025-12-05T14:30:00Z",
    "recordingEndTime": "2025-12-05T14:30:30Z",
    "config": {...},
    "homePosition": {"pitch": 0.5, "roll": -0.2, "yaw": 0.0},
    "actualDuration": 30000,
    "maxDuration": 30000,
    "firmwareVersion": "3.2.1",
    "hardwareVersion": "2.1.0"
  },
  "exerciseMetadata": {
    "exerciseName": "Balance Test",
    "stance": {...}
  },
  "samples": [
    {"timestamp": 0, "pitch": 0.5, "roll": -0.2, "yaw": 0.0},
    {"timestamp": 10, "pitch": 0.6, "roll": -0.1, "yaw": 0.1}
  ],
  "deadZoneHistory": [
    {"timestamp": 0, "pitchThreshold": 2.0, "rollThreshold": 2.0}
  ],
  "homePositionHistory": [
    {"timestamp": 0, "pitchOffset": 0.0, "rollOffset": 0.0, "yawOffset": 0.0}
  ],
  "modeTransitions": [
    {"fromMode": 0, "toMode": 1, "sampleIndex": 100, "timestamp": 1000, "reason": "duration"}
  ],
  "consoleLog": []
}
```

**Response (201):**
```json
{
  "success": true,
  "session": {
    "id": "session-uuid-123",
    "sessionFolderPath": "/data/sessions/session-uuid-123",
    "createdAt": "2025-12-05T14:30:35Z"
  }
}
```

#### GET /sessions/:sessionId

Get session metadata.

**Response (200):**
```json
{
  "success": true,
  "session": {
    "id": "session-uuid-123",
    "programRunId": 200,
    "exerciseBlockIndex": 0,
    "deviceMetadata": {...},
    "exerciseMetadata": {...},
    "sessionFolderPath": "/data/sessions/session-uuid-123",
    "createdAt": "2025-12-05T14:30:35Z"
  }
}
```

#### GET /sessions/:sessionId/complete

Get complete session with all sensor data.

**Response (200):**
```json
{
  "success": true,
  "session": {
    "id": "session-uuid-123",
    "deviceMetadata": {...},
    "exerciseMetadata": {...},
    "samples": [...],
    "deadZoneHistory": [...],
    "homePositionHistory": [...],
    "modeTransitions": [...],
    "consoleLog": [...]
  }
}
```

#### GET /sessions/:sessionId/csv/orientation

Download orientation data as CSV.

**Response:** CSV file download

#### GET /sessions/:sessionId/csv/deadzone

Download deadzone data as CSV.

#### GET /sessions/:sessionId/csv/home

Download home position data as CSV.

#### GET /sessions/:sessionId/csv/modes

Download mode transitions as CSV.

#### DELETE /sessions/:sessionId

Delete session and associated CSV files.

---

### Chart Results

Chart results are computed on demand from stored session data; no chart-results endpoints are provided.

---

### Health & Utility

#### GET /health

Health check endpoint.

**Response (200):**
```json
{
  "status": "healthy",
  "timestamp": "2025-12-05T14:30:00Z",
  "version": "1.0.0",
  "database": {"connected": true}
}
```

---

## Error Responses

All errors follow this format:

```json
{
  "success": false,
  "error": "Error message",
  "code": "ERROR_CODE",
  "details": {}
}
```

### HTTP Status Codes

| Code | Description |
|------|-------------|
| 200 | Success |
| 201 | Created |
| 400 | Bad Request (validation error) |
| 401 | Unauthorized (missing/invalid token) |
| 403 | Forbidden (insufficient permissions) |
| 404 | Not Found |
| 409 | Conflict (e.g., version conflict) |
| 500 | Internal Server Error |

### Error Codes

| Code | Description |
|------|-------------|
| `AUTH_INVALID_CREDENTIALS` | Wrong email/password |
| `AUTH_TOKEN_EXPIRED` | JWT token expired |
| `AUTH_INSUFFICIENT_ROLE` | User lacks required role |
| `VALIDATION_ERROR` | Request body validation failed |
| `RESOURCE_NOT_FOUND` | Requested resource doesn't exist |
| `PERMISSION_DENIED` | User cannot access this resource |
| `VERSION_CONFLICT` | Optimistic locking conflict |
| `DELETE_REFERENCED` | Cannot delete: resource has references |
| `ALREADY_MANAGED` | User is already in manager's managed users |
| `INVITE_EXISTS` | A pending invite already exists for this email |
| `INVALID_STATE` | Operation not allowed in current state |
| `INVITE_EXPIRED` | Invite has expired |
| `SELF_INVITE` | Cannot invite yourself |

---

## Data Types

### Enums

**UserRole:**
- `ADMIN`
- `MANAGER`
- `USER`

**VisibilityMode:**
- `PUBLIC` - Everyone can see and execute
- `PRIVATE` - Only creator can see
- `SHARED` - Specific users listed in `sharedWithUserIds` can access
- `SHARED_CREATOR_USERS` - All users managed by creator can access (dynamic lookup)

**ActivityType:**
- `BALANCE`
- `WALK`
- `STABILIZATION_JUMP`

**ProgramGroupMode:**
- `SEQUENTIAL`
- `CROSSOVER_MANUAL`
- `CROSSOVER_LEAST_FREQUENT`
- `CROSSOVER_RANDOM`

**InviteStatus:**
- `PENDING` - Waiting for invitee response
- `ACCEPTED` - User added to managed users
- `DECLINED` - User rejected the invite
- `CANCELLED` - Manager cancelled before response
- `EXPIRED` - No response within expiration period (7 days)

### ProgramElement Types

```typescript
type ProgramElement = ExerciseBlock | RestBlock | QuestionnaireBlock | ProgramGroup;

interface ExerciseBlock {
  type: "ExerciseBlock";
  id: number;
  title: string;
  exerciseId: number;
  exerciseVersion: number;
  templateValueOverrides?: Record<string, string>;
}

interface RestBlock {
  type: "RestBlock";
  id: number;
  title: string;
  durationSeconds: number;
  instructions: string;
  allowEarlyCompletion: boolean;
}

interface QuestionnaireBlock {
  type: "QuestionnaireBlock";
  id: number;
  title: string;
  questions: Question[];
}

interface ProgramGroup {
  type: "ProgramGroup";
  id: number;
  title: string;
  mode: ProgramGroupMode;
  manualOrder?: number[];
  children: ProgramElement[];
}
```

### Chart Types

```typescript
type Chart = StandardDeviationChart | PhaseComparisonChart | ImprovementSummaryChart;

interface StandardDeviationChart {
  type: "StandardDeviationChart";
  title: string;
  sessionIndices: number[];
  metric: "pitch" | "roll" | "combined";
}

interface PhaseComparisonChart {
  type: "PhaseComparisonChart";
  title: string;
  phaseAIndices: number[];
  phaseBIndices: number[];
  comparisonMetric: "MEAN_DIFFERENCE" | "PERCENT_IMPROVEMENT" | "STATISTICAL_SIGNIFICANCE" | "VARIANCE_REDUCTION";
}

interface ImprovementSummaryChart {
  type: "ImprovementSummaryChart";
  title: string;
  baselineSessionIndex: number;
  targetSessionIndices: number[];
}
```

---

## Rate Limiting

| Endpoint Category | Limit |
|-------------------|-------|
| Authentication | 10 requests/minute |
| Session Upload | 100 requests/minute |
| Read Operations | 1000 requests/minute |
| Write Operations | 100 requests/minute |

---

## Changelog

### v1.0.0 (2025-12-05)
- Initial API specification
- Authentication with JWT
- User management (Admin → Manager → User hierarchy)
- Exercise and Program CRUD with versioning
- Session upload with CSV storage
- Program session tracking with resume support
- Chart result storage
