# Contributing to VestiCore

Thank you for your interest in contributing to VestiCore! This platform benefits from contributions by both researchers and developers.

## Getting Started

### Prerequisites

| Component | Requirements |
|-----------|-------------|
| **Device** | [PlatformIO](https://platformio.org/), ESP32-S3 board with dual LSM6DSV16X IMUs |
| **App** | [Flutter SDK](https://flutter.dev/) 3.8.0+ |
| **Server** | Node.js 18+, PostgreSQL 14+ (or Docker) |

### Setup

```bash
git clone https://github.com/flof-codes/vesticore.git
cd vesticore
```

**Device firmware:**
```bash
cd device
pio run -e vesticore -t upload -t monitor
```

**Flutter app:**
```bash
cd app
flutter pub get
flutter run
```

**Server (with Docker):**
```bash
cd server
npm run docker:setup
```

**Server (without Docker):**
```bash
cd server
npm install
cp .env.example .env       # Edit DATABASE_URL for your PostgreSQL
npm run db:migrate:dev      # Creates database tables
npm run dev
```

## How to Contribute

### Reporting Bugs

Open a GitHub issue with:
- Clear description of the problem
- Steps to reproduce
- Expected vs actual behavior
- Environment details (OS, firmware version, app platform)
- Relevant logs (serial output, app console, server logs)

For hardware issues, include serial monitor output (`pio device monitor -b 921600`).

### Suggesting Features

Open a GitHub issue describing:
- The problem you're trying to solve
- Your proposed solution
- Who benefits (researchers, developers, end users)

### Submitting Code

1. Fork the repository
2. Create a feature branch from `develop`: `git checkout -b feat/your-feature develop`
3. Make your changes following the coding standards below
4. Run tests for the affected component
5. Submit a pull request targeting `develop`

## Branch Strategy

- `main` - Stable releases
- `develop` - Active development (PR target)
- `feat/` - Feature branches
- `fix/` - Bug fix branches
- `refactor/` - Refactoring branches

## Coding Standards

### General Rules

- **Strongly typed code** - No `Map<String, dynamic>` (Dart), minimal `any` (TypeScript)
- **Max 500 lines per file** - Split larger files into focused modules
- **No deprecated code** - Remove immediately, don't leave commented-out blocks
- **Verify compilation** - Ensure your changes compile before submitting

### Commit Messages

Format: `[scope]: [description]`

Examples:
- `device: add jump landing detection`
- `app: fix BLE reconnection on iOS`
- `server: add exercise validation endpoint`
- `docs: update device configuration reference`

Keep commit descriptions concise (max 4 bullet points for details).

### Component-Specific

**Device (C++):**
- Use the DeviceContext dependency injection pattern
- New commands use the Template Method Pattern (override `doExecute()`)
- Route output through Logger, not direct `Serial.print()`
- See `device/CLAUDE.md` for architecture details

**App (Flutter/Dart):**
- Use the service locator pattern (`getIt<ServiceName>()`)
- Track all stream subscriptions for proper disposal
- Use `DebugService` for logging, not `print()`
- See `app/CLAUDE.md` for architecture details

**Server (TypeScript):**
- Business logic in services, not routes
- Validate all inputs at API boundaries
- Use typed error responses
- See `server/CLAUDE.md` for architecture details

## Running Tests

```bash
# Device
cd device
pio test -e test_native              # Unit tests (no hardware needed)
pio test -e test_embedded            # Hardware tests (device required)

# App
cd app
flutter test
flutter analyze

# Server
cd server
npm test
```

## Documentation

Key documentation lives in `docs/`:
- `docs/device-interface/` - Device configuration and command reference
- `docs/hardware/` - Hardware specifications
- `docs/vision.md` - Platform vision and domain model

The `CLAUDE.md` files in each component contain architectural documentation useful for understanding the codebase.

## License

By contributing, you agree that your contributions will be licensed under the GPL-3.0 license.
