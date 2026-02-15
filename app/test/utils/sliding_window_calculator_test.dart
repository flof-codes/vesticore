import 'dart:math';
import 'package:flutter_test/flutter_test.dart';
import 'package:app/utils/sliding_window_calculator.dart';
import 'package:app/models/session/core/orientation_sample.dart';

void main() {
  group('SlidingWindowCalculator', () {
    // Helper to create test samples
    List<OrientationSample> createTestSamples({
      required int count,
      required int intervalMs,
      double Function(int)? pitchFunction,
      double Function(int)? rollFunction,
    }) {
      return List.generate(count, (i) {
        final timestamp = i * intervalMs;
        return OrientationSample(
          timestamp: timestamp,
          pitch: pitchFunction?.call(i) ?? 0.0,
          roll: rollFunction?.call(i) ?? 0.0,
          yaw: 0.0,
        );
      });
    }

    test('calculates std deviation for simple constant data', () {
      // Create 1 second of data at 100Hz (10ms intervals)
      final samples = createTestSamples(
        count: 100,
        intervalMs: 10,
        pitchFunction: (_) => 5.0,
        rollFunction: (_) => 3.0,
      );

      final calculator = SlidingWindowCalculator();
      final result = calculator.calculateSlidingWindowStdDeviation(
        samples: samples,
        windowSizeSeconds: 0.5,
      );

      // With constant data, std deviation should be 0
      expect(result.dataPoints.length, greaterThan(0));
      for (final point in result.dataPoints) {
        expect(point.combinedStdDeviation, equals(0.0));
        expect(point.pitchStdDeviation, equals(0.0));
        expect(point.rollStdDeviation, equals(0.0));
      }
    });

    test('calculates std deviation for oscillating data', () {
      // Create 2 seconds of oscillating data
      final samples = createTestSamples(
        count: 200,
        intervalMs: 10,
        pitchFunction: (i) =>
            10.0 * (i % 2 == 0 ? 1 : -1), // Oscillates between 10 and -10
        rollFunction: (i) =>
            5.0 * (i % 2 == 0 ? 1 : -1), // Oscillates between 5 and -5
      );

      final calculator = SlidingWindowCalculator();
      final result = calculator.calculateSlidingWindowStdDeviation(
        samples: samples,
        windowSizeSeconds: 0.2, // 200ms window
      );

      // Should have data points every 100ms
      expect(result.dataPoints.length, greaterThan(0));

      // Std deviation should be non-zero due to oscillation
      for (final point in result.dataPoints) {
        expect(point.combinedStdDeviation, greaterThan(0.0));
        expect(point.pitchStdDeviation, greaterThan(0.0));
        expect(point.rollStdDeviation, greaterThan(0.0));
      }
    });

    test('handles different window sizes correctly', () {
      // Create 5 seconds of data
      final samples = createTestSamples(
        count: 500,
        intervalMs: 10,
        pitchFunction: (i) => i * 0.1, // Linear increase
      );

      final calculator = SlidingWindowCalculator();

      // Test with 0.1s window
      final result1 = calculator.calculateSlidingWindowStdDeviation(
        samples: samples,
        windowSizeSeconds: 0.1,
      );

      // Test with 1.0s window
      final result2 = calculator.calculateSlidingWindowStdDeviation(
        samples: samples,
        windowSizeSeconds: 1.0,
      );

      // Should have different number of data points
      expect(result1.dataPoints.length, greaterThan(result2.dataPoints.length));

      // Larger window should have higher std deviation due to more spread in linear data
      final avgStdDev1 =
          result1.dataPoints
              .map((p) => p.combinedStdDeviation)
              .reduce((a, b) => a + b) /
          result1.dataPoints.length;
      final avgStdDev2 =
          result2.dataPoints
              .map((p) => p.combinedStdDeviation)
              .reduce((a, b) => a + b) /
          result2.dataPoints.length;

      expect(avgStdDev2, greaterThan(avgStdDev1));
    });

    test('respects step interval of 100ms', () {
      // Create 2 seconds of data
      final samples = createTestSamples(count: 200, intervalMs: 10);

      final calculator = SlidingWindowCalculator();
      final result = calculator.calculateSlidingWindowStdDeviation(
        samples: samples,
        windowSizeSeconds: 0.5,
      );

      // Check that timestamps are 100ms apart
      for (int i = 1; i < result.dataPoints.length; i++) {
        final timeDiff =
            result.dataPoints[i].timestamp - result.dataPoints[i - 1].timestamp;
        expect(timeDiff, equals(100));
      }
    });

    test('handles edge cases with insufficient data', () {
      final calculator = SlidingWindowCalculator();

      // Empty samples
      final emptyResult = calculator.calculateSlidingWindowStdDeviation(
        samples: [],
        windowSizeSeconds: 0.5,
      );
      expect(emptyResult.dataPoints, isEmpty);

      // Single sample
      final singleResult = calculator.calculateSlidingWindowStdDeviation(
        samples: [
          OrientationSample(timestamp: 0, pitch: 1.0, roll: 1.0, yaw: 0.0),
        ],
        windowSizeSeconds: 0.5,
      );
      expect(singleResult.dataPoints, isEmpty);

      // Less than window size
      final smallResult = calculator.calculateSlidingWindowStdDeviation(
        samples: createTestSamples(count: 10, intervalMs: 10), // 100ms of data
        windowSizeSeconds: 0.5, // 500ms window
      );
      expect(smallResult.dataPoints, isEmpty);
    });

    test('calculates correct std deviation for known data', () {
      // Create data with known std deviation
      // pitch: [0, 2, 4, 6, 8, 10, ...] - std deviation increases with window
      // roll: constant 5.0 - std deviation is 0
      final samples = createTestSamples(
        count: 100,
        intervalMs: 10,
        pitchFunction: (i) => i * 2.0,
        rollFunction: (_) => 5.0,
      );

      final calculator = SlidingWindowCalculator();
      final result = calculator.calculateSlidingWindowStdDeviation(
        samples: samples,
        windowSizeSeconds: 0.1, // 100ms = 10 samples
      );

      // First window should have samples [0, 2, 4, 6, 8, 10, 12, 14, 16, 18]
      // Mean = 9, StdDev = sqrt(33) ≈ 5.74
      final firstPoint = result.dataPoints.first;
      expect(firstPoint.rollStdDeviation, equals(0.0)); // Constant roll
      expect(firstPoint.pitchStdDeviation, closeTo(5.74, 0.1));
    });

    test('combined std deviation follows sqrt(pitch_std^2 + roll_std^2) formula', () {
      final samples = createTestSamples(
        count: 100,
        intervalMs: 10,
        pitchFunction: (i) => i % 5 == 0 ? 10.0 : 0.0,
        rollFunction: (i) => i % 3 == 0 ? 5.0 : 0.0,
      );

      final calculator = SlidingWindowCalculator();
      final result = calculator.calculateSlidingWindowStdDeviation(
        samples: samples,
        windowSizeSeconds: 0.3,
      );

      for (final point in result.dataPoints) {
        final expectedCombined = sqrt(point.pitchStdDeviation * point.pitchStdDeviation + 
                                      point.rollStdDeviation * point.rollStdDeviation);
        expect(point.combinedStdDeviation, closeTo(expectedCombined, 0.001));
      }
    });

    test('handles data with gaps correctly', () {
      // Create data with a gap
      final samples = <OrientationSample>[];

      // First segment: 0-500ms
      for (int i = 0; i < 50; i++) {
        samples.add(
          OrientationSample(
            timestamp: i * 10,
            pitch: i.toDouble(),
            roll: 0.0,
            yaw: 0.0,
          ),
        );
      }

      // Gap from 500-1000ms

      // Second segment: 1000-1500ms
      for (int i = 100; i < 150; i++) {
        samples.add(
          OrientationSample(
            timestamp: i * 10,
            pitch: i.toDouble(),
            roll: 0.0,
            yaw: 0.0,
          ),
        );
      }

      final calculator = SlidingWindowCalculator();
      final result = calculator.calculateSlidingWindowStdDeviation(
        samples: samples,
        windowSizeSeconds: 0.2,
      );

      // Should still produce valid results for available data
      expect(result.dataPoints.length, greaterThan(0));

      // Check that there's a gap in the output timestamps
      bool foundGap = false;
      for (int i = 1; i < result.dataPoints.length; i++) {
        final timeDiff =
            result.dataPoints[i].timestamp - result.dataPoints[i - 1].timestamp;
        if (timeDiff > 100) {
          foundGap = true;
          break;
        }
      }
      expect(foundGap, isTrue);
    });

    test('window size bounds are respected', () {
      final samples = createTestSamples(count: 200, intervalMs: 10);
      final calculator = SlidingWindowCalculator();

      // Test minimum bound
      final minResult = calculator.calculateSlidingWindowStdDeviation(
        samples: samples,
        windowSizeSeconds: 0.05, // Below minimum
      );
      // Should use minimum of 0.1
      expect(minResult.windowSizeSeconds, equals(0.1));

      // Test maximum bound (maxWindowSize = 5.0 in implementation)
      final maxResult = calculator.calculateSlidingWindowStdDeviation(
        samples: samples,
        windowSizeSeconds: 6.0, // Above maximum
      );
      // Should use maximum of 5.0
      expect(maxResult.windowSizeSeconds, equals(5.0));
    });
  });
}
