import 'package:flutter_test/flutter_test.dart';
import 'package:app/models/session/core/deadzone_sample.dart';

void main() {
  group('DeadzoneSample', () {
    test('constructor creates valid instance', () {
      final sample = DeadzoneSample(
        timestamp: 2000,
        pitchThreshold: 5.0,
        rollThreshold: 7.5,
      );

      expect(sample.timestamp, equals(2000));
      expect(sample.pitchThreshold, equals(5.0));
      expect(sample.rollThreshold, equals(7.5));
    });

    test('timestamp and threshold values stored correctly', () {
      final sample = DeadzoneSample(
        timestamp: 12345,
        pitchThreshold: 2.5,
        rollThreshold: 3.75,
      );

      expect(sample.timestamp, equals(12345));
      expect(sample.pitchThreshold, equals(2.5));
      expect(sample.rollThreshold, equals(3.75));
    });

    test('equality works correctly', () {
      final sample1 = DeadzoneSample(
        timestamp: 1000,
        pitchThreshold: 5.0,
        rollThreshold: 7.0,
      );

      final sample2 = DeadzoneSample(
        timestamp: 1000,
        pitchThreshold: 5.0,
        rollThreshold: 7.0,
      );

      final sample3 = DeadzoneSample(
        timestamp: 1000,
        pitchThreshold: 5.1,
        rollThreshold: 7.0,
      );

      expect(sample1, equals(sample2));
      expect(sample1, isNot(equals(sample3)));
    });

    test('hashCode works correctly', () {
      final sample1 = DeadzoneSample(
        timestamp: 1000,
        pitchThreshold: 5.0,
        rollThreshold: 7.0,
      );

      final sample2 = DeadzoneSample(
        timestamp: 1000,
        pitchThreshold: 5.0,
        rollThreshold: 7.0,
      );

      final sample3 = DeadzoneSample(
        timestamp: 1000,
        pitchThreshold: 5.1,
        rollThreshold: 7.0,
      );

      expect(sample1.hashCode, equals(sample2.hashCode));
      expect(sample1.hashCode, isNot(equals(sample3.hashCode)));
    });

    test('toString provides readable output', () {
      final sample = DeadzoneSample(
        timestamp: 5678,
        pitchThreshold: 4.25,
        rollThreshold: 6.5,
      );

      final output = sample.toString();
      expect(output, contains('5678'));
      expect(output, contains('4.25'));
      expect(output, contains('6.5'));
      expect(output, contains('DeadzoneSample'));
    });

    test('handles zero values correctly', () {
      final sample = DeadzoneSample(
        timestamp: 0,
        pitchThreshold: 0.0,
        rollThreshold: 0.0,
      );

      expect(sample.timestamp, equals(0));
      expect(sample.pitchThreshold, equals(0.0));
      expect(sample.rollThreshold, equals(0.0));
    });

    test('handles negative timestamp correctly', () {
      final sample = DeadzoneSample(
        timestamp: -500,
        pitchThreshold: 1.0,
        rollThreshold: 2.0,
      );

      expect(sample.timestamp, equals(-500));
    });

    test('handles large threshold values correctly', () {
      final sample = DeadzoneSample(
        timestamp: 999999,
        pitchThreshold: 90.0,
        rollThreshold: 180.0,
      );

      expect(sample.timestamp, equals(999999));
      expect(sample.pitchThreshold, equals(90.0));
      expect(sample.rollThreshold, equals(180.0));
    });

    test('handles very small threshold values correctly', () {
      final sample = DeadzoneSample(
        timestamp: 1000,
        pitchThreshold: 0.01,
        rollThreshold: 0.001,
      );

      expect(sample.timestamp, equals(1000));
      expect(sample.pitchThreshold, equals(0.01));
      expect(sample.rollThreshold, equals(0.001));
    });
  });
}
