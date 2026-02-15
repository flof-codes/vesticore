import '../protocol_types.dart';

/// Base implementation for protocol handlers with common functionality
abstract class BaseProtocolHandler implements ProtocolHandler {
  @override
  int get priority => 0;
  
  /// Helper to create a console message when no specific handling is needed
  ProtocolMessage createConsoleMessage(String message) {
    return ProtocolMessage(
      type: ProtocolMessageType.console,
      rawContent: message,
    );
  }
  
  /// Helper to parse key-value pairs from metadata lines
  Map<String, String>? parseMetadataLine(String line) {
    if (!line.startsWith('# ')) return null;
    
    final content = line.substring(2).trim();
    final colonIndex = content.indexOf(':');
    if (colonIndex == -1) return null;
    
    final key = content.substring(0, colonIndex).trim();
    final value = content.substring(colonIndex + 1).trim();
    
    return {key: value};
  }
}