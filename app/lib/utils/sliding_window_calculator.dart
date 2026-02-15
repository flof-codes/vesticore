import 'dart:math';

import 'package:app/models/session/core/orientation_sample.dart';
import 'package:app/services/debug_service.dart';

/// Data point representing standard deviation at a specific time
class StdDeviationDataPoint {
  final int timestamp;
  final double pitchStdDeviation;
  final double rollStdDeviation;
  final double yawStdDeviation;
  final double combinedStdDeviation;

  const StdDeviationDataPoint({
    required this.timestamp,
    required this.pitchStdDeviation,
    required this.rollStdDeviation,
    required this.yawStdDeviation,
    required this.combinedStdDeviation,
  });
}

/// Result of sliding window standard deviation calculation
class SlidingWindowResult {
  final List<StdDeviationDataPoint> dataPoints;
  final double windowSizeSeconds;
  final int stepIntervalMs;

  const SlidingWindowResult({
    required this.dataPoints,
    required this.windowSizeSeconds,
    this.stepIntervalMs = 100,
  });
}

/// Calculator for sliding window standard deviation analysis
class SlidingWindowCalculator {
  static const double minWindowSize = 0.1; // seconds
  static const double maxWindowSize = 5.0; // seconds
  static const int stepIntervalMs = 100; // 10Hz sliding rate

  /// Calculate sliding window standard deviation for orientation samples
  ///
  /// [samples] - List of orientation samples to analyze
  /// [windowSizeSeconds] - Size of the sliding window in seconds (0.1 to 5.0)
  ///
  /// Returns a SlidingWindowResult with standard deviation data points every 100ms
  SlidingWindowResult calculateSlidingWindowStdDeviation({
    required List<OrientationSample> samples,
    required double windowSizeSeconds,
  }) {
    // Clamp window size to valid range
    final clampedWindowSize = windowSizeSeconds.clamp(
      minWindowSize,
      maxWindowSize,
    );
    final windowSizeMs = (clampedWindowSize * 1000).round();

    if (samples.isEmpty || samples.length < 2) {
      return SlidingWindowResult(
        dataPoints: [],
        windowSizeSeconds: clampedWindowSize,
      );
    }

    // Sort samples by timestamp to ensure correct order
    final sortedSamples = List<OrientationSample>.from(samples)
      ..sort((a, b) => a.timestamp.compareTo(b.timestamp));

    final dataPoints = <StdDeviationDataPoint>[];
    final startTime = sortedSamples.first.timestamp;
    final endTime = sortedSamples.last.timestamp;

    // If total duration is less than window size, return empty
    if (endTime - startTime < windowSizeMs) {
      return SlidingWindowResult(
        dataPoints: [],
        windowSizeSeconds: clampedWindowSize,
      );
    }

    // Slide window at stepIntervalMs intervals
    for (
      int windowStart = startTime;
      windowStart <= endTime - windowSizeMs;
      windowStart += stepIntervalMs
    ) {
      final windowEnd = windowStart + windowSizeMs;

      // Extract samples within this window
      final windowSamples = sortedSamples
          .where(
            (sample) =>
                sample.timestamp >= windowStart && sample.timestamp < windowEnd,
          )
          .toList();

      // Need at least 2 samples to calculate variance
      if (windowSamples.length < 2) {
        continue;
      }

      // Calculate standard deviation for this window
      final pitchStdDev = _calculateStandardDeviation(
        windowSamples.map((s) => s.pitch).toList(),
      );
      final rollStdDev = _calculateStandardDeviation(
        windowSamples.map((s) => s.roll).toList(),
      );
      final yawStdDev = _calculateStandardDeviation(
        windowSamples.map((s) => s.yaw).toList(),
      );
      final combinedStdDev = sqrt(
        pitchStdDev * pitchStdDev + rollStdDev * rollStdDev,
      );

      // Use window center as the timestamp, relative to start time (0-based)
      final centerTimestamp = (windowStart - startTime) + windowSizeMs ~/ 2;

      dataPoints.add(
        StdDeviationDataPoint(
          timestamp: centerTimestamp,
          pitchStdDeviation: pitchStdDev,
          rollStdDeviation: rollStdDev,
          yawStdDeviation: yawStdDev,
          combinedStdDeviation: combinedStdDev,
        ),
      );
    }

    return SlidingWindowResult(
      dataPoints: dataPoints,
      windowSizeSeconds: clampedWindowSize,
    );
  }

  /// Calculate sliding window standard deviation for multiple trial curves
  /// This is used when averaging across multiple jump trials
  List<StdDeviationDataPoint> calculateForMultipleTrials({
    required List<List<OrientationSample>> trials,
    required double windowSizeSeconds,
  }) {
    if (trials.isEmpty) return [];

    // Filter out trials that are too short or incomplete
    final validTrials = trials.where((trial) {
      if (trial.isEmpty) return false;
      if (trial.length < 10) {
        debugService.verbose('Filtering out trial with only ${trial.length} samples (need at least 10)', category: DebugService.streaming);
        return false;
      }

      final duration = (trial.last.timestamp - trial.first.timestamp) / 1000.0;

      // For stabilization phases, we expect approximately a few seconds of data (typically ~5–8s)
      // Allow shorter trials for phases with fewer jumps (minimum 1 second)
      // This accommodates control phases with single jumps
      if (duration < 1.0) {
        debugService.verbose('Filtering out trial with duration ${duration.toStringAsFixed(2)}s (need at least 1s)', category: DebugService.streaming);
        return false;
      }

      // Warn if duration is suspiciously long (might be preparation mode data)
      if (duration > 10.0) {
        debugService.verbose('Trial has unusually long duration: ${duration.toStringAsFixed(2)}s (expected ~5-8s)', category: DebugService.streaming);
        // Still include it but warn about it
      }

      return true;
    }).toList();

    if (validTrials.isEmpty) {
      debugService.verbose('No valid trials after filtering. All trials were too short or incomplete.', category: DebugService.streaming);
      return [];
    }

    debugService.verbose('Filtered trials: ${trials.length} -> ${validTrials.length} valid trials', category: DebugService.streaming);

    // Calculate sliding window standard deviation for each valid trial
    final trialResults = validTrials
        .map(
          (samples) => calculateSlidingWindowStdDeviation(
            samples: samples,
            windowSizeSeconds: windowSizeSeconds,
          ),
        )
        .toList();

    // Debug: Check if any trial produces 0 points
    for (int i = 0; i < trialResults.length; i++) {
      if (trialResults[i].dataPoints.isEmpty) {
        debugService.verbose('Trial $i produced 0 data points. Samples: ${validTrials[i].length}', category: DebugService.streaming);
        if (validTrials[i].isNotEmpty) {
          final firstTimestamp = validTrials[i].first.timestamp;
          final lastTimestamp = validTrials[i].last.timestamp;
          final duration = (lastTimestamp - firstTimestamp) / 1000.0;
          debugService.verbose('  Trial duration: ${duration}s, Window size: ${windowSizeSeconds}s', category: DebugService.streaming);
        }
      }
    }

    // Find the maximum number of data points across all trials
    // This ensures we use the full length of the longest trial
    final maxDataPoints = trialResults
        .map((r) => r.dataPoints.length)
        .reduce((a, b) => a > b ? a : b);

    if (maxDataPoints == 0) return [];

    // Average the standard deviation curves point by point
    // For each point, only average trials that have data at that index
    final averagedPoints = <StdDeviationDataPoint>[];

    for (int i = 0; i < maxDataPoints; i++) {
      double sumPitchStdDev = 0;
      double sumRollStdDev = 0;
      double sumYawStdDev = 0;
      double sumCombinedStdDev = 0;
      int timestamp = 0;
      int countAtThisPoint = 0;

      for (final result in trialResults) {
        if (i < result.dataPoints.length) {
          final point = result.dataPoints[i];
          sumPitchStdDev += point.pitchStdDeviation;
          sumRollStdDev += point.rollStdDeviation;
          sumYawStdDev += point.yawStdDeviation;
          sumCombinedStdDev += point.combinedStdDeviation;
          if (timestamp == 0) {
            timestamp = point.timestamp; // Use timestamp from first available trial
          }
          countAtThisPoint++;
        }
      }

      // Only add point if at least one trial has data at this index
      if (countAtThisPoint > 0) {
        averagedPoints.add(
          StdDeviationDataPoint(
            timestamp: timestamp,
            pitchStdDeviation: sumPitchStdDev / countAtThisPoint,
            rollStdDeviation: sumRollStdDev / countAtThisPoint,
            yawStdDeviation: sumYawStdDev / countAtThisPoint,
            combinedStdDeviation: sumCombinedStdDev / countAtThisPoint,
          ),
        );
      }
    }

    return averagedPoints;
  }

  /// Calculate standard deviation of a list of values
  double _calculateStandardDeviation(List<double> values) {
    if (values.isEmpty || values.length == 1) return 0.0;

    final mean = values.reduce((a, b) => a + b) / values.length;

    double sumSquaredDiff = 0;
    for (final value in values) {
      final diff = value - mean;
      sumSquaredDiff += diff * diff;
    }

    // Return standard deviation (square root of variance)
    return sqrt(sumSquaredDiff / values.length);
  }
}
