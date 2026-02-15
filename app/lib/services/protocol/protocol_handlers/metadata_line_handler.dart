import '../protocol_types.dart';
import 'protocol_handler.dart';

/// Handles metadata lines (format: # key: value)
class MetadataLineHandler extends BaseProtocolHandler {
  @override
  bool canHandle(String message) {
    return message.trim().startsWith('# ');
  }
  
  @override
  ProtocolMessage? handle(String message) {
    if (!canHandle(message)) return null;
    
    final parsed = parseMetadataLine(message);
    if (parsed == null) return null;
    
    return ProtocolMessage(
      type: ProtocolMessageType.metadataLine,
      rawContent: message,
      parsedData: parsed,
    );
  }
  
  @override
  int get priority => 5; // Medium priority
}