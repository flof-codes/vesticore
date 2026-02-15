# VestiCore Server

A TypeScript-based research data server for the VestiCore vestibular rehabilitation system, featuring PostgreSQL database integration and Docker containerization.

> **Note**: Features marked with 🚧 are in development. See `docs/vision.md` for the complete target architecture.

## Quick Start

### Prerequisites

- Node.js 18+
- PostgreSQL 14+
- Docker 20.10+ (for containerized deployment)

### Development Setup

1. **Setup the server:**
   ```bash
   cd server
   npm install
   ```

2. **Configure environment:**
   ```bash
   cp .env.example .env
   # Update .env with your database URL
   ```

3. **Setup database:**
   ```bash
   npm run db:migrate:dev
   ```

4. **Start development server:**
   ```bash
   npm run dev
   ```

### Docker Setup

For containerized deployment with PostgreSQL:

```bash
# One-command setup
npm run docker:setup

# Or manually
npm run docker:dev    # Development environment
npm run docker:prod   # Production environment
```

Server will be available at `http://localhost:3000`

## Architecture

### Directory Structure
```
server/
├── src/
│   ├── routes/         # API route handlers
│   ├── services/       # Business logic layer
│   ├── utils/          # Utility functions
│   ├── config/         # Configuration files
│   └── types/          # TypeScript definitions
├── prisma/             # Database schema and migrations
├── docker/             # Docker configuration
└── data/               # Data storage directory
```

## Database Schema

### Core Entities

- **Exercise** - Versioned device configurations with template support, visibility controls, and forking. Composite key: `(exerciseId, version)`.
- **Session** - Individual exercise execution records. Links to an Exercise, stores timing, home position, device info, stance, and executed config. Sensor data (orientation, deadzone, home position, mode transitions, console log) stored as CSV files on disk.
- **ExerciseTemplateField** - Template field definitions for exercises (target field path, display name, default value, options).
- **Participant** - Research participants with basic contact info.

### Key Enums

- `ActivityType`: BALANCE, WALK, STABILIZATION_JUMP
- `BaseStanceType`: twoFeet, narrow, tandem, singleLeg
- `GroundCondition`: hardGround, foam, tiltedForward, tiltedBackward, tiltedLeft, tiltedRight
- `EyesCondition`: open, closed
- `VisibilityMode`: PUBLIC, PRIVATE, SHARED, SHARED_CREATOR_USERS

## API Endpoints

### Sessions
```http
GET    /api/sessions                              # List sessions (limit, offset)
POST   /api/sessions                              # Create session with sensor data
GET    /api/sessions/:sessionId                    # Get session by ID
DELETE /api/sessions/:sessionId                    # Delete session and CSV files
GET    /api/sessions/:sessionId/csv/orientation    # Download orientation CSV
GET    /api/sessions/:sessionId/csv/deadzone       # Download deadzone CSV
GET    /api/sessions/:sessionId/csv/home           # Download home position CSV
GET    /api/sessions/:sessionId/csv/modes          # Download mode transitions CSV
GET    /api/sessions/:sessionId/csv/console        # Download console log CSV
```

### Exercises
```http
POST   /api/exercises                              # Create exercise
GET    /api/exercises                              # List exercises (filter by activity, visibility, search)
GET    /api/exercises/:exerciseId                   # Get latest version
GET    /api/exercises/:exerciseId/versions          # Get all versions
GET    /api/exercises/:exerciseId/versions/:version # Get specific version
PUT    /api/exercises/:exerciseId                   # Update (creates new version if referenced)
DELETE /api/exercises/:exerciseId                   # Delete all versions
PUT    /api/exercises/:exerciseId/sharing           # Update visibility settings
POST   /api/exercises/:exerciseId/fork              # Fork exercise (copy with new ID)
```

### Participants
```http
POST   /api/participants                           # Create participant
GET    /api/participants                           # List all participants
GET    /api/participants/:id                       # Get participant by ID
PUT    /api/participants/:id                       # Update participant
DELETE /api/participants/:id                       # Delete participant
```

### Health
```http
GET    /api/health                                 # Server health status
```

## Configuration

### Environment Variables (.env)

```bash
# Database (for local development without Docker)
DATABASE_URL="postgresql://vesticore:your_password@localhost:5432/vesticore_dev"

# Server
PORT=3000
NODE_ENV=development

# CORS
CORS_ORIGIN="http://localhost:3000"

# File Storage
DATA_DIR="./data"
MAX_FILE_SIZE="50mb"
```

Note: When using Docker, environment variables are configured in the docker-compose files with sensible defaults. See README-Docker.md for details.

### Docker Configuration

The server includes comprehensive Docker support:

#### Development Environment
```bash
# Start with hot reload
npm run docker:dev

# Access services
# - Server: http://localhost:3000
# - Prisma Studio: http://localhost:5555
```

#### Production Environment
```bash
# Start production setup
npm run docker:prod

# Health monitoring
npm run docker:health
```

## Development

### TypeScript Commands
```bash
# Build TypeScript
npm run build

# Development with hot reload
npm run dev

# TypeScript development server
npm run dev:ts
```

### Database Operations
```bash
# Generate Prisma client
npm run db:generate

# Create and apply migrations
npm run db:migrate:dev

# Open Prisma Studio
npm run db:studio
```

### Docker Commands
```bash
# Setup and build
npm run docker:setup
npm run docker:build

# Control services
npm run docker:stop
npm run docker:clean

# Monitoring
npm run docker:logs
npm run docker:health
```

## Production Deployment

### Checklist
- [ ] Set `NODE_ENV=production`
- [ ] Configure secure database URL
- [ ] Run `npm run db:migrate`
- [ ] Set appropriate CORS origins
- [ ] Configure reverse proxy
- [ ] Set up SSL certificates
- [ ] Configure backup procedures

### Docker Production
```bash
# Start production environment
npm run docker:prod

# Monitor health
npm run docker:health

# View logs
npm run docker:logs
```

## Troubleshooting

### Common Issues

**TypeScript compilation errors:**
```bash
npm run build  # Check for type errors
```

**Database connection fails:**
```bash
# Check PostgreSQL status
npm run db:studio
```

**Docker issues:**
```bash
# Comprehensive health check
npm run docker:health

# Reset environment
npm run docker:clean
npm run docker:setup
```

## Known Limitations

This server is designed for **local development and research use**. Basic security hardening is in place (helmet, rate limiting, CORS restriction, path traversal protection), but the following remains open:

- **No runtime input validation**: Route handlers rely on TypeScript types but do not validate request bodies at runtime. Invalid payloads may cause unexpected behavior.

For production or network-exposed deployments, add runtime request validation (e.g., `zod` or `typia`).

## Planned Features

The following features are in development as part of the Programs Framework:

- **Programs** - Versioned, composable program system with template support
- **User Authentication** - Manager/User roles with permission controls
- **Exercise Sharing** - Share exercises with specific users or make public
- **Program Execution** - Track program sessions and collect results
- **Chart System** - Compute and store analysis results (StandardDeviation, PhaseComparison, ImprovementSummary)
- **Template Resolution** - JSONPath-style field targeting for program configuration

See `docs/vision.md` for complete architecture details.
