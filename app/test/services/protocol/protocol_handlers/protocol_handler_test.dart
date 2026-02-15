import 'package:flutter_test/flutter_test.dart';
import 'package:app/services/protocol/protocol_types.dart';
import 'package:app/services/protocol/protocol_handlers/protocol_handler.dart';

// Test implementation of BaseProtocolHandler
class TestProtocolHandler extends BaseProtocolHandler {
  @override
  bool canHandle(String message) {
    return message.startsWith('TEST:');
  }
  
  @override
  ProtocolMessage? handle(String message) {
    if (!canHandle(message)) return null;
    
    return ProtocolMessage(
      type: ProtocolMessageType.console,
      rawContent: message,
      parsedData: {'test': true},
    );
  }
  
  @override
  int get priority => 5;
}

void main() {
  group('BaseProtocolHandler', () {
    late TestProtocolHandler handler;
    
    setUp(() {
      handler = TestProtocolHandler();
    });
    
    test('priority returns correct value', () {
      expect(handler.priority, 5);
    });
    
    test('canHandle returns true for matching messages', () {
      expect(handler.canHandle('TEST: some message'), isTrue);
      expect(handler.canHandle('OTHER: message'), isFalse);
    });
    
    test('handle returns null for non-matching messages', () {
      expect(handler.handle('OTHER: message'), isNull);
    });
    
    test('handle returns ProtocolMessage for matching messages', () {
      final result = handler.handle('TEST: hello');
      
      expect(result, isNotNull);
      expect(result!.type, ProtocolMessageType.console);
      expect(result.rawContent, 'TEST: hello');
      expect(result.parsedData, {'test': true});
    });
    
    test('createConsoleMessage creates proper console message', () {
      final message = handler.createConsoleMessage('Console output');
      
      expect(message.type, ProtocolMessageType.console);
      expect(message.rawContent, 'Console output');
      expect(message.parsedData, isNull);
    });
    
    test('parseMetadataLine parses valid metadata', () {
      final result = handler.parseMetadataLine('# sessionId: test-123');
      
      expect(result, isNotNull);
      expect(result, {'sessionId': 'test-123'});
    });
    
    test('parseMetadataLine handles spaces correctly', () {
      final result = handler.parseMetadataLine('#  key  :  value with spaces  ');
      
      expect(result, isNotNull);
      expect(result, {'key': 'value with spaces'});
    });
    
    test('parseMetadataLine returns null for invalid lines', () {
      expect(handler.parseMetadataLine('not metadata'), isNull);
      expect(handler.parseMetadataLine('# no colon'), isNull);
      expect(handler.parseMetadataLine(''), isNull);
    });
  });
}