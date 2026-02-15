import 'package:flutter_test/flutter_test.dart';
import 'package:app/utils/end_event_parser.dart';
import 'package:app/models/end_conditions/stability_end_event.dart';

void main() {
  group('EndEventParser', () {
    test('should parse stability end event JSON', () {
      final json = {
        'type': 'stability',
        'params': {
          'ema_tc_ms': 10000,
          'pitch_threshold_deg': 0.5,
          'roll_threshold_deg': 0.7,
        },
      };

      final event = EndEventParser.fromJson(json);

      expect(event, isA<StabilityEndEvent>());
      final stabilityEvent = event as StabilityEndEvent;
      expect(stabilityEvent.emaTcMs, 10000);
      expect(stabilityEvent.pitchThresholdDeg, 0.5);
      expect(stabilityEvent.rollThresholdDeg, 0.7);
    });

    test('should return null for invalid JSON', () {
      final invalidJson = {'type': 'invalid_type', 'params': {}};

      final event = EndEventParser.fromJson(invalidJson);

      expect(event, isNull);
    });

    test('should parse multiple end events from JSON list', () {
      final jsonList = [
        {
          'type': 'stability',
          'params': {
            'ema_tc_ms': 10000,
            'pitch_threshold_deg': 0.5,
            'roll_threshold_deg': 0.5,
          },
        },
        {
          'type': 'stability',
          'params': {
            'ema_tc_ms': 15000,
            'pitch_threshold_deg': 1.0,
            'roll_threshold_deg': 1.0,
          },
        },
      ];

      final events = EndEventParser.fromJsonList(jsonList);

      expect(events, hasLength(2));
      expect(events[0], isA<StabilityEndEvent>());
      expect(events[1], isA<StabilityEndEvent>());
    });

    test('should convert events to JSON list', () {
      final events = [
        StabilityEndEvent(
          emaTcMs: 10000,
          pitchThresholdDeg: 0.5,
          rollThresholdDeg: 0.5,
        ),
        StabilityEndEvent(
          emaTcMs: 15000,
          pitchThresholdDeg: 1.0,
          rollThresholdDeg: 1.0,
        ),
      ];

      final jsonList = EndEventParser.toJsonList(events);

      expect(jsonList, hasLength(2));
      expect(jsonList[0]['type'], 'stability');
      expect(jsonList[0]['params']['ema_tc_ms'], 10000);
      expect(jsonList[1]['params']['pitch_threshold_deg'], 1.0);
    });

    test('should create default stability event', () {
      final defaultEvent = EndEventParser.createDefaultStability();

      expect(defaultEvent.emaTcMs, 10000);
      expect(defaultEvent.pitchThresholdDeg, 0.5);
      expect(defaultEvent.rollThresholdDeg, 0.5);
    });

    test('stability event should validate correctly', () {
      final validEvent = StabilityEndEvent(
        emaTcMs: 10000,
        pitchThresholdDeg: 0.5,
        rollThresholdDeg: 0.5,
      );

      final invalidEvent = StabilityEndEvent(
        emaTcMs: 100, // Too short
        pitchThresholdDeg: 10.0, // Too high
        rollThresholdDeg: 0.05, // Too low
      );

      expect(validEvent.isValid(), isTrue);
      expect(invalidEvent.isValid(), isFalse);
      expect(invalidEvent.getValidationErrors(), isNotEmpty);
    });
  });
}
