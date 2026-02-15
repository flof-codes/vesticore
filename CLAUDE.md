# CLAUDE.md

Guidance for Claude Code when working with this repository.

## Project Overview

VestiCore is an open-source research platform for head-mounted multimodal feedback in balance training:

- **device/** - ESP32 wearable (dual IMU, bone conduction audio, vibration)
- **app/** - Flutter companion (iOS/Android/macOS)
- **server/** - Node.js backend (PostgreSQL, Prisma)

> Features marked 🚧 are in development. See status table below.

## Quick Start

```bash
# Device
pio run -e vesticore -t upload -t monitor

# App
flutter pub get && flutter run

# Server (first time)
cd server && npm install
cp .env.example .env          # Edit DATABASE_URL
npm run db:migrate:dev        # Required before first run!
npm run dev
```

## Essential Documentation

| Document | Purpose |
|----------|---------|
| `@docs/vision.md` | Platform vision, Programs, Exercises |
| `@docs/vision-details.md` | Implementation details, versioning |
| `@docs/class-diagram.md` | Complete domain model |
| `@docs/device-interface/device-config-reference.md` | Device JSON schema |
| `@docs/device-interface/command-reference.md` | Device commands |
| `@app/CLAUDE.md` | Flutter patterns, BLE protocol |
| `@device/CLAUDE.md` | Firmware architecture |

## Critical Rules

1. **Read documentation FIRST** - use @ notation
2. **Strongly typed code** - never `Map<String, dynamic>` or equivalent
3. **Simple code** - implement only what requested
4. **Ask before adding features** - don't implement without approval
5. **No deprecated code** - remove immediately
6. **Verify compilation** - always check code compiles
7. **File size limit** - max 500 lines

## Feature Status

| Feature | Status | Notes |
|---------|--------|-------|
| Device config | ✅ | Full JSON schema |
| Session capture | ✅ | CSV storage working |
| Exercise versioning | ✅ | Composite keys |
| Program system | 🚧 | Flutter framework only (abstract ProgramBlock, BlockResult, Questions), no database models |
| User permissions | 🚧 | Planned, not yet implemented |

## BLE Protocol Contract (DO NOT CHANGE)

**Service UUID**: `12345678-1234-5678-1234-56789abcdef0`

| Characteristic | Purpose | Format |
|----------------|---------|--------|
| def1 (MESSAGES) | Console, responses | Text (line-terminated) |
| def2 (COMMANDS) | Command input | Text |
| def3 (ORIENTATION) | Orientation data | 9 bytes, configurable (default 100Hz output, 100Hz BLE, up to 200Hz) |
| def4 (HOME) | Home position | 15 bytes, configurable (default 10Hz max) |
| def5 (DEADZONE) | Deadzone thresholds | 9 bytes, configurable (default 10Hz max) |
| def6 (BATCH) | Batch transfers | Variable |

**Rate Configuration**: All rates are configurable via the `timing` section. See `@docs/device-interface/device-config-reference.md`.

**Binary angles**: centidegrees (int16_t, -18000 to +18000)
**Timestamps**: 24-bit milliseconds (wraps at 4.66 hours)

## Terminology

**Use these** (from @docs/vision.md):
- **Program**: Composable structure with exercises, rests, questionnaires
- **Exercise**: Reusable device configuration (template or resolved)
- **Session**: Individual exercise execution
- **ProgramSession**: Complete program execution

**Deprecated** (DO NOT USE):
- ~~Study~~ → Program
- ~~ExerciseTemplate class~~ → Exercise with templateFields

## Branch Strategy

- **develop**: Main development branch
- **main**: Production/release (PR target)
- Feature branches: `feat/`, `fix/`, `refactor/`

## Common Mistakes to Avoid

| Mistake | Reality |
|---------|---------|
| Skip database migration | Server crashes with "table not found" |
| Change BLE UUIDs in one place | Must update device AND app |
| Use `Map<String, dynamic>` | Breaks type safety, harder debugging |
| Commit .env files | Contains passwords, in .gitignore |
| Add features without asking | User controls scope |
| Forget stream disposal | Memory leaks in Flutter |
| Skip reading device-config-reference | Invalid configs rejected |

## Testing Quick Reference

```bash
# Device
./run_all_tests.sh                    # All tests
pio test -e test_native               # Native only (no hardware)

# App
flutter test && flutter analyze

# Server
npm test
```

## Troubleshooting

| Error | Fix |
|-------|-----|
| "Database connection failed" | Check DATABASE_URL in .env, start PostgreSQL |
| "BLE connection fails" | Check UUID match, device advertising |
| "Exercise config rejected" | Validate against device-config-reference.md |
| "tsc not found" | Run `npm install` in server/ |

## Commit Guidelines

- Format: `[scope]: [description]` (e.g., `device: add jump landing detection`)
- Max 4 bullet points
- Never mention claude or AI tools
