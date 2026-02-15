import 'dart:math' as math;
import '../models/analysis/slot_sd_result.dart';
import '../models/session/core/orientation_sample.dart';
import '../models/session/core/session.dart';
import 'sliding_window_calculator.dart';

/// Utility functions for analyzing session data
/// Provides statistical calculations that were previously computed properties on Session
class SessionUtils {
  /// Calculate session duration in seconds
  /// Uses actualDurationMs if available, otherwise calculates from samples
  static double calculateDuration(Session session) {
    // First try to use the actual duration
    if (session.actualDurationMs > 0) {
      return session.actualDurationMs / 1000.0; // Convert ms to seconds
    }

    // Fallback to calculating from orientation if not available
    if (session.orientation.isEmpty) return 0.0;
    return (session.orientation.last.timestamp - session.orientation.first.timestamp) / 1000.0;
  }

  /// Calculate pitch standard deviation for the session
  static double? calculatePitchSD(Session session) {
    if (session.orientation.isEmpty) return null;
    final pitchValues = session.orientation.map((s) => s.pitch).toList();
    return calculateStandardDeviation(pitchValues);
  }

  /// Calculate roll standard deviation for the session
  static double? calculateRollSD(Session session) {
    if (session.orientation.isEmpty) return null;
    final rollValues = session.orientation.map((s) => s.roll).toList();
    return calculateStandardDeviation(rollValues);
  }

  /// Calculate yaw standard deviation for the session
  static double? calculateYawSD(Session session) {
    if (session.orientation.isEmpty) return null;
    final yawValues = session.orientation.map((s) => s.yaw).toList();
    return calculateStandardDeviation(yawValues);
  }

  /// Calculate combined (pitch + roll) standard deviation for the session
  static double calculateCombinedSD(Session session) {
    final pitchSD = calculatePitchSD(session) ?? 0.0;
    final rollSD = calculateRollSD(session) ?? 0.0;
    // Use Euclidean distance for combined SD
    return math.sqrt((pitchSD * pitchSD) + (rollSD * rollSD));
  }

  /// Calculate standard deviation for a list of values
  static double calculateStandardDeviation(List<double> values) {
    if (values.isEmpty) return 0.0;
    
    final mean = values.reduce((a, b) => a + b) / values.length;
    final variance = values
        .map((x) => (x - mean) * (x - mean))
        .reduce((a, b) => a + b) / values.length;
    
    return variance.isNaN ? 0.0 : (variance > 0 ? math.sqrt(variance) : 0.0);
  }

  /// Calculate mean for a list of values
  static double calculateMean(List<double> values) {
    if (values.isEmpty) return 0.0;
    return values.reduce((a, b) => a + b) / values.length;
  }

  /// Calculate min and max values
  static (double min, double max) calculateRange(List<double> values) {
    if (values.isEmpty) return (0.0, 0.0);
    return (
      values.reduce((a, b) => a < b ? a : b),
      values.reduce((a, b) => a > b ? a : b)
    );
  }

  /// Calculate SD for each time slot defined by separators
  ///
  /// [samples] - List of orientation samples with timestamps
  /// [separatorsMs] - List of separator timestamps in milliseconds (will be sorted)
  /// [sessionStartMs] - Session start time in milliseconds
  /// [sessionEndMs] - Session end time in milliseconds
  ///
  /// Returns a list of [SlotSdResult] for each slot between separators.
  /// Slots are created from: [sessionStart, sep1], [sep1, sep2], ..., [sepN, sessionEnd]
  static List<SlotSdResult> calculateSlotBasedSD({
    required List<OrientationSample> samples,
    required List<int> separatorsMs,
    required int sessionStartMs,
    required int sessionEndMs,
  }) {
    if (samples.isEmpty) return [];

    // Create boundaries: start + sorted separators + end
    final boundaries = <int>[sessionStartMs];
    final sortedSeparators = List<int>.from(separatorsMs)..sort();

    for (final sep in sortedSeparators) {
      // Only add separators that fall within the session range
      if (sep > sessionStartMs && sep < sessionEndMs) {
        boundaries.add(sep);
      }
    }
    boundaries.add(sessionEndMs);

    // Remove duplicates while preserving order
    final uniqueBoundaries = boundaries.toSet().toList()..sort();

    // Calculate SD for each slot
    final results = <SlotSdResult>[];

    for (int i = 0; i < uniqueBoundaries.length - 1; i++) {
      final slotStart = uniqueBoundaries[i];
      final slotEnd = uniqueBoundaries[i + 1];

      // Filter samples within this slot
      final slotSamples = samples
          .where((s) => s.timestamp >= slotStart && s.timestamp < slotEnd)
          .toList();

      double? pitchSD;
      double? rollSD;
      double? combinedSD;

      if (slotSamples.isNotEmpty) {
        final pitchValues = slotSamples.map((s) => s.pitch).toList();
        final rollValues = slotSamples.map((s) => s.roll).toList();

        pitchSD = calculateStandardDeviation(pitchValues);
        rollSD = calculateStandardDeviation(rollValues);
        combinedSD = math.sqrt((pitchSD * pitchSD) + (rollSD * rollSD));
      }

      results.add(SlotSdResult(
        startTimeMs: slotStart,
        endTimeMs: slotEnd,
        sampleCount: slotSamples.length,
        pitchSD: pitchSD,
        rollSD: rollSD,
        combinedSD: combinedSD,
      ));
    }

    return results;
  }

  /// Calculate SD for each time slot with sliding window max/min roll SD
  ///
  /// This method calculates:
  /// - pitchSD, rollSD, combinedSD from raw samples (same as calculateSlotBasedSD)
  /// - maxRollSD, minRollSD from sliding window SD curve
  ///
  /// [samples] - List of orientation samples with timestamps
  /// [separatorsMs] - List of separator timestamps in milliseconds (absolute)
  /// [sessionStartMs] - Session start time in milliseconds
  /// [sessionEndMs] - Session end time in milliseconds
  /// [windowSizeSeconds] - Sliding window size for max/min calculation (0.1 to 5.0)
  static List<SlotSdResult> calculateSlotBasedSDWithSlidingWindow({
    required List<OrientationSample> samples,
    required List<int> separatorsMs,
    required int sessionStartMs,
    required int sessionEndMs,
    required double windowSizeSeconds,
  }) {
    if (samples.isEmpty) return [];

    // Step 1: Calculate sliding window SD curve for ENTIRE session
    final calculator = SlidingWindowCalculator();
    final slidingWindowResult = calculator.calculateSlidingWindowStdDeviation(
      samples: samples,
      windowSizeSeconds: windowSizeSeconds,
    );
    final sdCurve = slidingWindowResult.dataPoints;

    // Step 2: Create boundaries: start + sorted separators + end
    final boundaries = <int>[sessionStartMs];
    final sortedSeparators = List<int>.from(separatorsMs)..sort();

    for (final sep in sortedSeparators) {
      if (sep > sessionStartMs && sep < sessionEndMs) {
        boundaries.add(sep);
      }
    }
    boundaries.add(sessionEndMs);

    final uniqueBoundaries = boundaries.toSet().toList()..sort();

    // Step 3: Calculate SD for each slot
    final results = <SlotSdResult>[];

    for (int i = 0; i < uniqueBoundaries.length - 1; i++) {
      final slotStart = uniqueBoundaries[i];
      final slotEnd = uniqueBoundaries[i + 1];

      // Calculate pitchSD, rollSD, combinedSD from raw samples
      final slotSamples = samples
          .where((s) => s.timestamp >= slotStart && s.timestamp < slotEnd)
          .toList();

      double? pitchSD;
      double? rollSD;
      double? combinedSD;

      if (slotSamples.isNotEmpty) {
        final pitchValues = slotSamples.map((s) => s.pitch).toList();
        final rollValues = slotSamples.map((s) => s.roll).toList();

        pitchSD = calculateStandardDeviation(pitchValues);
        rollSD = calculateStandardDeviation(rollValues);
        combinedSD = math.sqrt((pitchSD * pitchSD) + (rollSD * rollSD));
      }

      // Calculate max/min roll SD from sliding window curve
      // SD curve timestamps are relative to session start (0-based)
      final relativeSlotStart = slotStart - sessionStartMs;
      final relativeSlotEnd = slotEnd - sessionStartMs;

      final slotSdPoints = sdCurve
          .where((p) =>
              p.timestamp >= relativeSlotStart && p.timestamp < relativeSlotEnd)
          .toList();

      double? maxRollSD;
      double? minRollSD;

      if (slotSdPoints.isNotEmpty) {
        final rollSdValues = slotSdPoints.map((p) => p.rollStdDeviation).toList();
        maxRollSD = rollSdValues.reduce((a, b) => a > b ? a : b);
        minRollSD = rollSdValues.reduce((a, b) => a < b ? a : b);
      }

      results.add(SlotSdResult(
        startTimeMs: slotStart,
        endTimeMs: slotEnd,
        sampleCount: slotSamples.length,
        pitchSD: pitchSD,
        rollSD: rollSD,
        combinedSD: combinedSD,
        maxRollSD: maxRollSD,
        minRollSD: minRollSD,
      ));
    }

    return results;
  }
}