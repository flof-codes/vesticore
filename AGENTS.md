# VestiCore Repository Guidelines

VestiCore is an open-source research platform for head-mounted multimodal balance feedback:

- `device/`: ESP32-S3 firmware (PlatformIO C++ / ESP-IDF)
- `app/`: Flutter companion app (iOS/Android/macOS)
- `server/`: Node.js/TypeScript API (Express + Prisma + PostgreSQL)
- `docs/`: Protocol specs, architecture/design docs

> Many documents describe the *target* architecture (features marked with 🚧). When changing code, validate what’s implemented today vs. what’s planned.

## Read First (by Task Area)

**Repo overview**
- `README.md`
- `CLAUDE.md` (high-level architecture + key docs to consult)

**Domain model & terminology**
- `docs/vision.md`
- `docs/class-diagram.md`
- `docs/vision-details.md`
- `docs/future_specs/programs-framework-spec.md`
- `docs/versioning.md`

**Device interface (config/commands/streaming)**
- `docs/device-interface/device-config-reference.md` (quick field reference)
- `docs/device-interface/device-config.md` (full schema narrative)
- `docs/device-interface/device-config.schema.json` (machine-readable schema)
- `docs/device-interface/command-reference.md`
- `docs/device-interface/streaming-protocol.md`
- `docs/hardware/device.md`

**Server API & backend decisions**
- `docs/server/api-specification.md`
- `docs/server/implementation-decisions.md`

## Component-Specific Guides

- `device/CLAUDE.md` (firmware architecture, commands, DeviceContext usage)
- `app/CLAUDE.md` (BLE protocol parsing, session model, program system 🚧)
- `server/CLAUDE.md` (server layout, scripts, Docker, testing)

## Development Commands

### Device (Firmware)

- Build/flash/monitor: `cd device && pio run -e vesticore -t upload -t monitor`
- Monitor only (921600 baud): `cd device && pio device monitor -b 921600`
- Tests: `cd device && ./run_all_tests.sh`
- Native vs embedded: `cd device && pio test -e test_native` / `cd device && pio test -e test_embedded`
- Additional envs (when relevant): `audio_test`, `battery_test`, `power_button_test`, `test_streaming_manager_integration`, `test_streaming_performance`

### App (Flutter)

- Install/run: `cd app && flutter pub get && flutter run`
- Quality: `cd app && flutter analyze && flutter test`
- Format: `cd app && dart format .`

### Server (API)

- Install: `cd server && npm install`
- Configure: `cd server && cp .env.example .env` (set `DATABASE_URL`)
- Migrate + dev: `cd server && npm run db:migrate:dev && npm run dev`
- Build + run: `cd server && npm run build && npm start`
- Tests: `cd server && npm test` (coverage: `cd server && npm run test:coverage`)
- Docker: `cd server && npm run docker:dev` / `cd server && npm run docker:prod`

## Coding Style & Conventions

**Repo-wide**
- Prefer strong typing (avoid `Map<String, dynamic>` in Dart and `any` in TypeScript unless unavoidable).
- Keep changes scoped; ask before adding “nice-to-have” features or broad refactors.
- Reuse existing models/services; check for existing patterns before introducing new abstractions.
- Avoid keeping deprecated/parallel codepaths around; if you replace something, remove the old path unless explicitly required.
- Keep files reasonably small (target: <500 lines) by splitting into focused modules.

**C++ (device)**
- Follow existing patterns; keep modules focused under `device/src/` and `device/include/`.

**Dart (app)**
- Adhere to `flutter_lints`; file names `snake_case.dart`; types `PascalCase`, members `camelCase`.

**TypeScript (server)**
- File names `kebab-case.ts`; types `PascalCase`, vars/functions `camelCase`. Keep `tsc` passing.

## Terminology (Use These Names)

Prefer domain terms from `docs/vision.md` / `docs/class-diagram.md` (and avoid legacy “Study” wording where practical):

- Program, Exercise, ProgramSession, Session
- Manager, User, Admin
- Template fields, visibility modes, fork-on-edit

## Testing Guidelines

- Device: Unity tests via PlatformIO under `device/test/` (native + embedded envs).
- App: Flutter tests under `app/test/`.
- Server: Jest tests under `server/src/__tests__/`.
- Add regression coverage for bug fixes when practical.

## Commit & Pull Request Guidelines

- Commits: `[scope]: [description]` (e.g., `device: add jump landing detection`).
- PRs: include scope/summary, linked issues, test plan (commands run), and screenshots for UI changes.
- Keep CI green: `pio test -e test_native`, `flutter test`, `npm test`.

## Security & Configuration

- Server: `server/.env` must set `DATABASE_URL` (see `server/.env.example`).
- Device/client protocol: treat `docs/device-interface/device-config.schema.json` and the command/streaming references as the source of truth.
