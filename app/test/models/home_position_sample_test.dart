import 'package:flutter_test/flutter_test.dart';
import 'package:app/models/session/core/home_position_sample.dart';

void main() {
  group('HomePositionSample', () {
    test('constructor creates valid instance', () {
      final sample = HomePositionSample(
        timestamp: 1000,
        pitchOffset: 1.5,
        rollOffset: -2.0,
        yawOffset: 0.5,
      );

      expect(sample.timestamp, equals(1000));
      expect(sample.pitchOffset, equals(1.5));
      expect(sample.rollOffset, equals(-2.0));
      expect(sample.yawOffset, equals(0.5));
    });

    test('timestamp and offset values stored correctly', () {
      final sample = HomePositionSample(
        timestamp: 5432,
        pitchOffset: 10.25,
        rollOffset: -15.75,
        yawOffset: 3.14,
      );

      expect(sample.timestamp, equals(5432));
      expect(sample.pitchOffset, equals(10.25));
      expect(sample.rollOffset, equals(-15.75));
      expect(sample.yawOffset, equals(3.14));
    });

    test('equality works correctly', () {
      final sample1 = HomePositionSample(
        timestamp: 1000,
        pitchOffset: 1.5,
        rollOffset: -2.0,
        yawOffset: 0.5,
      );

      final sample2 = HomePositionSample(
        timestamp: 1000,
        pitchOffset: 1.5,
        rollOffset: -2.0,
        yawOffset: 0.5,
      );

      final sample3 = HomePositionSample(
        timestamp: 1001,
        pitchOffset: 1.5,
        rollOffset: -2.0,
        yawOffset: 0.5,
      );

      expect(sample1, equals(sample2));
      expect(sample1, isNot(equals(sample3)));
    });

    test('hashCode works correctly', () {
      final sample1 = HomePositionSample(
        timestamp: 1000,
        pitchOffset: 1.5,
        rollOffset: -2.0,
        yawOffset: 0.5,
      );

      final sample2 = HomePositionSample(
        timestamp: 1000,
        pitchOffset: 1.5,
        rollOffset: -2.0,
        yawOffset: 0.5,
      );

      final sample3 = HomePositionSample(
        timestamp: 1001,
        pitchOffset: 1.5,
        rollOffset: -2.0,
        yawOffset: 0.5,
      );

      expect(sample1.hashCode, equals(sample2.hashCode));
      expect(sample1.hashCode, isNot(equals(sample3.hashCode)));
    });

    test('toString provides readable output', () {
      final sample = HomePositionSample(
        timestamp: 1234,
        pitchOffset: 1.25,
        rollOffset: -2.5,
        yawOffset: 0.75,
      );

      final output = sample.toString();
      expect(output, contains('1234'));
      expect(output, contains('1.25'));
      expect(output, contains('-2.5'));
      expect(output, contains('0.75'));
      expect(output, contains('HomePositionSample'));
    });

    test('handles zero values correctly', () {
      final sample = HomePositionSample(
        timestamp: 0,
        pitchOffset: 0.0,
        rollOffset: 0.0,
        yawOffset: 0.0,
      );

      expect(sample.timestamp, equals(0));
      expect(sample.pitchOffset, equals(0.0));
      expect(sample.rollOffset, equals(0.0));
      expect(sample.yawOffset, equals(0.0));
    });

    test('handles negative timestamp correctly', () {
      final sample = HomePositionSample(
        timestamp: -100,
        pitchOffset: 1.0,
        rollOffset: 2.0,
        yawOffset: 3.0,
      );

      expect(sample.timestamp, equals(-100));
    });

    test('handles large values correctly', () {
      final sample = HomePositionSample(
        timestamp: 999999999,
        pitchOffset: 180.0,
        rollOffset: -180.0,
        yawOffset: 359.9,
      );

      expect(sample.timestamp, equals(999999999));
      expect(sample.pitchOffset, equals(180.0));
      expect(sample.rollOffset, equals(-180.0));
      expect(sample.yawOffset, equals(359.9));
    });
  });
}
