import '../protocol_types.dart';
import 'protocol_handler.dart';

/// Handles EXERCISE_START and EXERCISE_END protocol markers
class ExerciseMarkerHandler extends BaseProtocolHandler {
  @override
  bool canHandle(String message) {
    final trimmed = message.trim();
    return trimmed == '[EXERCISE_START]' || trimmed == '[EXERCISE_END]' ||
           trimmed == 'EXERCISE_START' || trimmed == 'EXERCISE_END';
  }
  
  @override
  ProtocolMessage? handle(String message) {
    if (!canHandle(message)) return null;
    
    final trimmed = message.trim();
    final isStart = trimmed == '[EXERCISE_START]' || trimmed == 'EXERCISE_START';
    return ProtocolMessage(
      type: isStart 
          ? ProtocolMessageType.exerciseStart 
          : ProtocolMessageType.exerciseEnd,
      rawContent: message,
    );
  }
  
  @override
  int get priority => 10; // High priority for protocol markers
}