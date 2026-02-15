# CLAUDE.md - Flutter App

Flutter-specific guidance for the VestiCore companion app.

> See main `CLAUDE.md` for critical rules, terminology, and documentation references.

## Build Commands

```bash
flutter pub get && flutter run   # Development
flutter analyze && flutter test  # Analysis and testing
flutter build ios/android/macos  # Production builds
```

## Architecture Overview

Companion app for VestiCore headset. Communicates via BLE to control device, configure exercises, and collect data.

### Service Locator Pattern (CRITICAL)

All services are lazy singletons via GetIt:

```dart
// RIGHT - use service locator
final bleService = getIt<BleService>();

// WRONG - don't instantiate directly
final bleService = BleService();  // Memory leak, duplicate state
```

**Service registration order** (`service_locator.dart`):
1. `BleService` - owns DeviceStreams internally
2. `DeviceCommandService(bleService)` - sends commands via BLE
3. `ExerciseManager(bleService.deviceStreams, commandService)` - orchestrates exercises

**Teardown**: `teardownServices()` exists but is NOT called on app shutdown.

### Stream Subscription Cleanup (CRITICAL)

**Two patterns used**:

1. **List-based** (ExerciseManager): Track subscriptions in `List<StreamSubscription>`, cancel all in dispose
2. **Nullable singles** (BleService): Named `StreamSubscription?` fields, cancel + null in cleanup

All StreamControllers use `.broadcast()` for multiple listeners.

## Core Components

| Layer | Components |
|-------|------------|
| **BLE Service** | `BleService` - connection, typed streams, chunking |
| **Protocol Parsing** | `ProtocolMessageRouter`, `MetadataParser`, `BinaryPacketProcessor`, `BatchTransferProcessor` |
| **Data Hub** | `DeviceStreams` (owned by BleService) |
| **Session Building** | `ExerciseManager` - accumulates data, emits Session |

### DeviceStreams (Central Data Hub)

**Owned by BleService**, passed to ExerciseManager by reference.

**Streams exposed** (all broadcast):
- `exerciseStateStream` - ExerciseState (phase: idle → countdown → tracking → dataTransfer)
- `liveOrientationStream`, `batchOrientationStream`
- `liveHomePositionStream`, `batchHomePositionStream`
- `liveDeadzoneStream`, `batchDeadzoneStream`
- `consoleStream`, `metadataStream`, `modeTransitionStream`
- `exerciseConfigStream`

**ExercisePhase enum**: `idle`, `countdown`, `tracking`, `dataTransfer`

### ExerciseManager Lifecycle

```dart
final manager = getIt<ExerciseManager>();

// Start exercise (sends config to device)
await manager.startExercise(
  config: deviceConfig,      // Required
  exercise: myExercise,      // Optional - for Session reference
  templateValues: {...},     // Optional
  stance: Stance.tandem(),   // Optional
);

// Listen for completed sessions
manager.sessionStream.listen((session) {
  // session.orientation, session.deadzone, session.homePositionHistory
});

// Stop (triggers Session emit) vs Cancel (discards data)
await manager.stopExercise();   // Session emitted
manager.cancelExercise();       // No Session, buffers cleared
```

**Batch data preferred**: If batch data received, it's used over live data for Session.

### Protocol Parsing Architecture

**Priority-based routing** (highest first):
- `PhaseMarkerHandler` (priority 10) - COUNTDOWN_N, START_TRACKING, START_DATA_TRANSFER
- `ExerciseMarkerHandler` (priority 10) - EXERCISE_START, EXERCISE_END
- `MetadataBlockHandler` (priority 10) - METADATA_START, METADATA_END
- `MetadataLineHandler` (priority 5) - # key: value lines

**Binary packets**:
- Orientation: 9 bytes, Home: 15 bytes, Deadzone: 9 bytes
- Batch header: 13 bytes (BATC marker + type + count + size)

## Session Model

See @docs/class-diagram.md for complete structure.

**Note**: `ProgramSession` is defined in vision docs but NOT yet implemented.

**Session fields**:
- `recordingStartTime`, `recordingEndTime`, `actualDurationMs`
- `executedConfig: ExerciseConfig`, `homePosition: Orientation`
- `deviceInfo: DeviceInfo` (firmwareVersion, hardwareVersion)
- `exercise: Exercise?`, `templateValues: Map?`, `stance: Stance?`
- `orientation: List<OrientationSample>`
- `deadzone: List<DeadzoneSample>`
- `homePositionHistory: List<HomePositionSample>`
- `modeTransitions: List<ModeTransition>`
- `consoleLog: List<ConsoleMessage>`

**SessionSegment**: Computed getter from `modeTransitions` (not stored). Timestamps normalized to segment start.

## Debug Service

```dart
import 'services/debug_service.dart';

debugService.info('Message', category: DebugService.EXERCISE);
debugService.error('Error', category: DebugService.BLE);
debugService.enableCategory(DebugService.BLE);
```

Categories: BLE, STREAMING, EXERCISE, SESSION, GENERAL (BLE/EXERCISE disabled by default).

## Platform Notes

| Platform | Key Requirements |
|----------|------------------|
| iOS | Bluetooth permission in Info.plist, background mode |
| Android | Location permission for BLE, handle Doze mode |
| macOS | Bluetooth entitlement, sandbox configuration |

## Common Mistakes

| Mistake | Fix |
|---------|-----|
| Bare `stream.listen()` | Track in `_subscriptions` list |
| Create service directly | Use `getIt<ServiceName>()` |
| Use `Map<String, dynamic>` | Use typed models |
| Access DeviceStreams during idle | Check `state.isActive` first |
| Expect ProgramSession class | Not implemented yet (vision docs only) |
