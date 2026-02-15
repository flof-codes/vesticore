import 'dart:async';
import 'protocol_types.dart';

/// Central router for protocol messages from BLE device.
/// Routes messages to appropriate handlers based on registration and priority.
class ProtocolMessageRouter {
  final List<ProtocolHandler> _handlers = [];
  final StreamController<String> _unhandledMessageController = 
      StreamController<String>.broadcast();
  
  /// Stream of messages that weren't handled by any registered handler
  Stream<String> get unhandledMessageStream => _unhandledMessageController.stream;
  
  /// Register a protocol handler
  void registerHandler(ProtocolHandler handler) {
    _handlers.add(handler);
    // Sort by priority (highest first)
    _handlers.sort((a, b) => b.priority.compareTo(a.priority));
  }
  
  /// Process a raw message from BLE and return typed protocol message
  ProtocolMessage? processMessage(String message) {
    // Try each handler in priority order
    for (final handler in _handlers) {
      if (handler.canHandle(message)) {
        final result = handler.handle(message);
        if (result != null) {
          return result;
        }
      }
    }
    
    // No handler found - treat as console message
    _unhandledMessageController.add(message);
    return ProtocolMessage(
      type: ProtocolMessageType.console,
      rawContent: message,
    );
  }
  
  /// Clean up resources
  void dispose() {
    _unhandledMessageController.close();
  }
}