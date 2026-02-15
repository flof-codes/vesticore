# BLE Protocol Parser Architecture

## Overview

The BLE Protocol Parser Architecture is a modular system for handling all communication between the Flutter app and the VestiCore device. This refactoring was implemented to fix a critical bug where mode transitions in the Stabilizing Jumps Program were not captured due to protocol marker prefix interference.

## Problem Solved

Previously, BleService added a `[PROTOCOL MARKER]` prefix to all protocol messages, which prevented the protocol pipeline (ProtocolMessageRouter/MetadataParser) from detecting metadata markers like `METADATA_START` and `METADATA_END`. This caused mode transitions to be lost.

## Architecture Components

### 1. ProtocolMessageRouter (`protocol_message_router.dart`)
- Central hub for routing all incoming BLE messages
- Processes messages WITHOUT adding any prefixes (fixes the bug)
- Manages registered handlers by priority
- Emits unhandled messages to a stream for console display

### 2. MetadataParser (`metadata_parser.dart`)
- State machine for parsing metadata blocks
- Tracks metadata between `[METADATA_START]` and `[METADATA_END]` markers
- Detects mode transitions and emits them to a dedicated stream
- Handles both block-style metadata and individual metadata lines

### 3. BinaryPacketProcessor (`binary_packet_processor.dart`)
- Processes all binary data packets from BLE characteristics
- Handles orientation, home position, deadzone, and parameter updates
- Provides typed streams for each data type
- Uses existing BinaryPacketParser for actual parsing

### 4. BatchTransferProcessor (`batch_transfer_processor.dart`)
- Handles large data transfers using batch protocol
- Supports both old enum-based and new string-based header formats
- Accumulates data chunks and emits complete batches
- Tracks transfer progress

### 5. Protocol Handlers (`protocol_handlers/`)
- Individual handlers for specific message types
- Each handler implements `ProtocolHandler` interface
- Priority-based processing order
- Current handlers:
  - `ExerciseMarkerHandler`: Detects `[EXERCISE_START]` and `[EXERCISE_END]`
  - `MetadataBlockHandler`: Detects `[METADATA_START]` and `[METADATA_END]`
  - `MetadataLineHandler`: Detects metadata lines (format: `# key: value`)
  - `CsvDataHandler`: Detects CSV orientation data

## Data Flow

1. **BLE Message Received** → BleService receives message on TX characteristic
2. **Protocol Routing** → ProtocolMessageRouter processes message without prefix
3. **Handler Selection** → Router checks handlers by priority order
4. **Message Processing** → Appropriate handler creates typed ProtocolMessage
5. **Service Integration** → BleService routes message to appropriate service
6. **Data Collection** → DeviceStreams and SessionStream manage typed data and assemble sessions

## Key Benefits

1. **Bug Fix**: Mode transitions now captured correctly
2. **Separation of Concerns**: Each component has single responsibility
3. **Extensibility**: Easy to add new protocol handlers
4. **Performance**: High-frequency operations isolated
5. **Maintainability**: BleService reduced from 857 to 495 lines (42%)

## Usage Example

```dart
// Initialize protocol processors
final messageRouter = ProtocolMessageRouter();
final metadataParser = MetadataParser();

// Register handlers
messageRouter.registerHandler(ExerciseMarkerHandler());
messageRouter.registerHandler(MetadataBlockHandler());

// Process incoming message
final protocolMessage = messageRouter.processMessage(bleMessage);
if (protocolMessage != null) {
  switch (protocolMessage.type) {
    case ProtocolMessageType.exerciseStart:
      // Start exercise handling in your streaming/session layer
      deviceStreams.startExercise();
      break;
    // ... handle other types
  }
}
```

## Protocol Message Types

```dart
enum ProtocolMessageType {
  // Exercise control
  exerciseStart,
  exerciseEnd,
  
  // Metadata
  metadataStart,
  metadataEnd,
  metadataLine,
  
  // Data
  csvData,
  orientationPacket,
  homePositionPacket,
  deadzonePacket,
  
  // Batch transfer
  batchHeader,
  batchData,
  
  // Generic
  console,
  unknown,
}
```

## Testing

All protocol components have comprehensive unit tests:
- 52 tests covering all scenarios
- Mock-based testing for isolation
- Integration tests for end-to-end verification

Run tests with:
```bash
flutter test test/services/protocol/
```
