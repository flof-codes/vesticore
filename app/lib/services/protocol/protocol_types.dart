/// Protocol message types for device communication
enum ProtocolMessageType {
  // Exercise control
  exerciseStart,
  exerciseEnd,

  // Exercise phase markers
  countdown,         // COUNTDOWN_N markers during countdown phase
  trackingStart,     // START_TRACKING marker when recording begins
  dataTransferStart, // START_DATA_TRANSFER marker when data transfer begins

  // Metadata
  metadataStart,
  metadataEnd,
  metadataLine,

  // Mode transitions
  modeTransition,

  // Parameter updates
  parameterUpdate,


  // Console/unhandled
  console,
}

/// Wrapper for protocol messages with type and parsed content
class ProtocolMessage {
  final ProtocolMessageType type;
  final String rawContent;
  final Map<String, dynamic>? parsedData;
  final DateTime timestamp;

  ProtocolMessage({
    required this.type,
    required this.rawContent,
    this.parsedData,
    DateTime? timestamp,
  }) : timestamp = timestamp ?? DateTime.now();

  @override
  String toString() => 'ProtocolMessage($type): $rawContent';
}

/// Base interface for protocol handlers
abstract class ProtocolHandler {
  /// Check if this handler can process the given message
  bool canHandle(String message);
  
  /// Process the message and return a typed ProtocolMessage
  ProtocolMessage? handle(String message);
  
  /// Get the priority of this handler (higher = checked first)
  int get priority => 0;
}

/// Binary packet types for type safety
enum BinaryPacketType {
  orientation,
  homePosition,
  deadzone,
  parameterUpdate,
}

/// Batch transfer types matching device protocol stream types
enum BatchTransferType {
  orientation,    // stream_type = 1
  homePosition,   // stream_type = 2
  deadzone,       // stream_type = 3
  unknown,        // fallback for unrecognized types
}

/// Parsed batch transfer header
class BatchHeader {
  final BatchTransferType type;
  final int totalSize;

  BatchHeader({
    required this.type,
    required this.totalSize,
  });
}