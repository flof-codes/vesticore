import 'package:flutter_test/flutter_test.dart';
import 'package:app/services/protocol/protocol_types.dart';
import 'package:app/services/protocol/protocol_message_router.dart';
import 'package:app/services/protocol/protocol_handlers/protocol_handler.dart';

// Test handler for exercise messages
class ExerciseHandler extends BaseProtocolHandler {
  @override
  bool canHandle(String message) {
    final trimmed = message.trim();
    return trimmed == 'EXERCISE_START' || trimmed == 'EXERCISE_END';
  }
  
  @override
  ProtocolMessage? handle(String message) {
    if (!canHandle(message)) return null;
    
    final trimmed = message.trim();
    return ProtocolMessage(
      type: trimmed == 'EXERCISE_START' 
          ? ProtocolMessageType.exerciseStart 
          : ProtocolMessageType.exerciseEnd,
      rawContent: message,
    );
  }
  
  @override
  int get priority => 10;
}

// Test handler for metadata markers
class MetadataMarkerHandler extends BaseProtocolHandler {
  @override
  bool canHandle(String message) {
    final trimmed = message.trim();
    return trimmed == 'METADATA_START' || trimmed == 'METADATA_END';
  }
  
  @override
  ProtocolMessage? handle(String message) {
    if (!canHandle(message)) return null;
    
    final trimmed = message.trim();
    return ProtocolMessage(
      type: trimmed == 'METADATA_START' 
          ? ProtocolMessageType.metadataStart 
          : ProtocolMessageType.metadataEnd,
      rawContent: message,
    );
  }
  
  @override
  int get priority => 10;
}

void main() {
  group('ProtocolMessageRouter', () {
    late ProtocolMessageRouter router;
    
    setUp(() {
      router = ProtocolMessageRouter();
    });
    
    test('handles unregistered messages as console', () async {
      final result = router.processMessage('Random console message');
      
      expect(result, isNotNull);
      expect(result!.type, ProtocolMessageType.console);
      expect(result.rawContent, 'Random console message');
    });
    
    test('unhandled messages are emitted to stream', () async {
      final messages = <String>[];
      router.unhandledMessageStream.listen(messages.add);
      
      router.processMessage('Unhandled message 1');
      router.processMessage('Unhandled message 2');
      
      await Future.delayed(Duration.zero);
      
      expect(messages, ['Unhandled message 1', 'Unhandled message 2']);
    });
    
    test('registers and uses handlers', () {
      router.registerHandler(ExerciseHandler());
      
      final result = router.processMessage('EXERCISE_START');
      
      expect(result, isNotNull);
      expect(result!.type, ProtocolMessageType.exerciseStart);
      expect(result.rawContent, 'EXERCISE_START');
    });
    
    test('handlers are checked by priority order', () {
      // Register in reverse priority order
      final handler1 = ExerciseHandler();
      final handler2 = MetadataMarkerHandler();
      
      router.registerHandler(handler1);
      router.registerHandler(handler2);
      
      // Both handlers have same priority, so first registered wins
      final result = router.processMessage('EXERCISE_START');
      expect(result!.type, ProtocolMessageType.exerciseStart);
    });
    
    test('processes messages without adding prefix', () {
      router.registerHandler(MetadataMarkerHandler());
      
      final result = router.processMessage('METADATA_START');
      
      expect(result, isNotNull);
      expect(result!.type, ProtocolMessageType.metadataStart);
      // Ensure no prefix was added
      expect(result.rawContent, 'METADATA_START');
      expect(result.rawContent, isNot(contains('[PROTOCOL MARKER]')));
    });
    
    test('handles messages with whitespace', () {
      router.registerHandler(ExerciseHandler());
      
      final result = router.processMessage('  EXERCISE_END  \n');
      
      expect(result, isNotNull);
      expect(result!.type, ProtocolMessageType.exerciseEnd);
      expect(result.rawContent, '  EXERCISE_END  \n');
    });
    
    test('multiple handlers can be registered', () {
      router.registerHandler(ExerciseHandler());
      router.registerHandler(MetadataMarkerHandler());
      
      final exerciseResult = router.processMessage('EXERCISE_START');
      expect(exerciseResult!.type, ProtocolMessageType.exerciseStart);
      
      final metadataResult = router.processMessage('METADATA_START');
      expect(metadataResult!.type, ProtocolMessageType.metadataStart);
      
      final consoleResult = router.processMessage('Random message');
      expect(consoleResult!.type, ProtocolMessageType.console);
    });
    
    test('dispose closes streams', () async {
      var streamClosed = false;
      router.unhandledMessageStream.listen(
        (_) {},
        onDone: () => streamClosed = true,
      );
      
      router.dispose();
      await Future.delayed(Duration.zero);
      
      expect(streamClosed, isTrue);
    });
  });
}