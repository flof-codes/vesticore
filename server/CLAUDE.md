# CLAUDE.md - Backend Server

This file provides server-specific guidance for the VestiCore backend.

> **Note**: This document describes the target architecture. Features marked with 🚧 are in development.

## Essential Documentation

**ALWAYS read relevant documentation before starting. Use @ notation.**

- **@docs/vision.md** - Platform vision, Programs/Exercises/Users model
- **@docs/vision-details.md** - Implementation details, versioning, database patterns
- **@docs/class-diagram.md** - Complete domain model with all entities

## Development Commands

```bash
npm install              # Install dependencies
npm run dev              # Development server with hot reload
npm run build            # Build TypeScript
npm start                # Production server

# Database
npm run db:migrate:dev   # Run migrations (development)
npm run db:migrate       # Run migrations (production)
npm run db:studio        # Open Prisma Studio
npm run db:generate      # Generate Prisma client

# Docker
npm run docker:dev       # Development with Docker
npm run docker:prod      # Production with Docker
npm run docker:setup     # Initial Docker setup
```

## Architecture Overview

The VestiCore server provides REST API endpoints for program management, exercise configuration, and research data collection.

### Technology Stack

- **Runtime**: Node.js 18+
- **Language**: TypeScript with strict configuration
- **Framework**: Express.js 5.x
- **Database**: PostgreSQL 14+ with Prisma ORM
- **Containerization**: Docker with development and production configs

### Directory Structure

```
server/
├── src/
│   ├── routes/         # API route handlers
│   ├── services/       # Business logic layer
│   ├── types/          # TypeScript definitions
│   ├── utils/          # Utility functions
│   └── config/         # Configuration files
├── prisma/
│   ├── schema.prisma   # Database schema
│   └── migrations/     # Database migrations
├── docker/             # Docker configuration
└── data/               # Data storage (recordings)
```

## Database Schema

See @docs/class-diagram.md for the complete domain model.

### Implemented Entities

**Exercise System** ✅:
- `Exercise` - Versioned exercises with template support, fork tracking
- `ExerciseTemplateField` - Template field definitions

**Session System** ✅:
- `Session` - Individual exercise execution with sensor data references
- `Participant` - Research participant records

**Data Storage** ✅:
- Sensor data stored as CSV files on disk
- Database stores references to CSV folder paths
- See @docs/vision-details.md for storage rationale

### Planned Entities 🚧

**User & Permissions**:
- `User` - With ADMIN/MANAGER/USER roles
- Visibility-based sharing (infrastructure exists in Exercise model, but no User table)

**Program System**:
- `Program` - Versioned programs with composable elements
- `ProgramElement` - Abstract base (ExerciseBlock, RestBlock, QuestionnaireBlock, ProgramGroup)
- `ProgramTemplateField` - Program template fields

**Program Execution**:
- `ProgramSession` - Complete program execution record
- `ProgramRunProgress` - In-progress run tracking
- `ChartResult` - Computed analysis results

## API Endpoints

### Current Endpoints

```http
# Health
GET    /api/health                                 # Server health check

# Sessions
GET    /api/sessions                               # List sessions (limit, offset)
POST   /api/sessions                               # Create session with sensor data
GET    /api/sessions/:sessionId                     # Get session by ID
DELETE /api/sessions/:sessionId                     # Delete session and CSV files
GET    /api/sessions/:sessionId/csv/orientation     # Download orientation CSV
GET    /api/sessions/:sessionId/csv/deadzone        # Download deadzone CSV
GET    /api/sessions/:sessionId/csv/home            # Download home position CSV
GET    /api/sessions/:sessionId/csv/modes           # Download mode transitions CSV
GET    /api/sessions/:sessionId/csv/console         # Download console log CSV

# Exercises
POST   /api/exercises                               # Create exercise
GET    /api/exercises                               # List exercises (filter by activity, visibility, search)
GET    /api/exercises/:exerciseId                    # Get latest version
GET    /api/exercises/:exerciseId/versions           # Get all versions
GET    /api/exercises/:exerciseId/versions/:version  # Get specific version
PUT    /api/exercises/:exerciseId                    # Update (creates new version if referenced)
DELETE /api/exercises/:exerciseId                    # Delete all versions
PUT    /api/exercises/:exerciseId/sharing            # Update visibility settings
POST   /api/exercises/:exerciseId/fork               # Fork exercise (copy with new ID)

# Participants
POST   /api/participants                            # Create participant
GET    /api/participants                            # List all participants
GET    /api/participants/:id                        # Get participant by ID
PUT    /api/participants/:id                        # Update participant
DELETE /api/participants/:id                        # Delete participant
```

### Planned Endpoints 🚧

```http
# Programs
GET    /api/programs               # List programs
POST   /api/programs               # Create program
GET    /api/programs/:id           # Get program with elements
PUT    /api/programs/:id           # Update program
DELETE /api/programs/:id           # Delete program

# Program Execution
POST   /api/programs/:id/execute   # Start program execution
GET    /api/program-sessions/:id   # Get session details

# Users & Permissions
GET    /api/users                  # List users
POST   /api/users                  # Create user
PUT    /api/users/:id/role         # Update user role
POST   /api/exercises/:id/share    # Share exercise
POST   /api/programs/:id/share     # Share program
```

## Development Patterns

### Service Layer Pattern

```typescript
// services/program.service.ts
export class ProgramService {
  async create(data: CreateProgramDto): Promise<Program> {
    // Validate elements
    // Create program with versioning
    // Return created program
  }

  async getLatestVersion(programId: number): Promise<Program> {
    // Query with ORDER BY version DESC LIMIT 1
  }
}
```

### Versioning Strategy 🚧

See @docs/vision-details.md for complete versioning rationale:

- Composite keys: `(programId, version)`, `(exerciseId, version)`
- Update in place when unreferenced
- Create new version when used in programs or executed

### Error Handling

```typescript
// Use typed error responses
throw new ApiError(404, 'Program not found');
throw new ApiError(400, 'Invalid exercise configuration');
```

## Testing

```bash
npm test                 # Run all tests
npm run test:watch       # Watch mode
npm run test:coverage    # With coverage report
```

### Test Structure

```
src/__tests__/
├── routes/              # Route integration tests
├── services/            # Service unit tests
└── utils/               # Utility function tests
```

## Configuration

### Environment Variables

```bash
# Database
DATABASE_URL="postgresql://user:pass@localhost:5432/vesticore"

# Server
PORT=3000
NODE_ENV=development

# CORS
CORS_ORIGIN="*"

# Storage
DATA_DIR="./data"
MAX_FILE_SIZE="50mb"
```

## Critical Rules

1. **Strongly Typed Code**: Use TypeScript interfaces, avoid `any`
2. **Simple Code**: Implement only what was requested
3. **No Deprecated Code**: Remove immediately, no backward compatibility
4. **Service Layer**: Business logic in services, not routes
5. **Validation**: Validate all inputs at API boundaries
6. **Error Handling**: Use typed errors with appropriate status codes

## Terminology 🚧

Use terminology from @docs/vision.md:

**Target Terms** (use these in new code):

- **Program**: Composable structure (replaces "Study")
- **Exercise**: Reusable device configuration
- **Session**: Individual exercise execution
- **ProgramSession**: Complete program execution
- **Manager**: Creates and shares exercises/programs
- **User**: Executes shared programs

**Deprecated** (DO NOT USE in new code):

- ~~Study~~ → use Program
- ~~ExerciseTemplate~~ → use Exercise with templateFields

## Important Documentation References

- **@docs/vision.md** - Platform vision and domain concepts
- **@docs/vision-details.md** - Implementation details and versioning
- **@docs/class-diagram.md** - Complete domain model
- **@docs/device-interface/device-config-reference.md** - Device configuration schema
