import '../protocol_types.dart';
import 'protocol_handler.dart';

/// Handles METADATA_START and METADATA_END protocol markers
class MetadataBlockHandler extends BaseProtocolHandler {
  @override
  bool canHandle(String message) {
    final trimmed = message.trim();
    return trimmed == '[METADATA_START]' || trimmed == '[METADATA_END]' ||
           trimmed == 'METADATA_START' || trimmed == 'METADATA_END';
  }
  
  @override
  ProtocolMessage? handle(String message) {
    if (!canHandle(message)) return null;
    
    final trimmed = message.trim();
    final isStart = trimmed == '[METADATA_START]' || trimmed == 'METADATA_START';
    return ProtocolMessage(
      type: isStart 
          ? ProtocolMessageType.metadataStart 
          : ProtocolMessageType.metadataEnd,
      rawContent: message,
    );
  }
  
  @override
  int get priority => 10; // High priority for protocol markers
}