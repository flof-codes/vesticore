import '../models/session/core/orientation_sample.dart';
import '../models/session/core/home_position_sample.dart';
import '../models/session/core/deadzone_sample.dart';
import '../models/timing_config.dart';
import 'debug_service.dart';

/// Result of reliability analysis for a data stream
class StreamReliabilityResult {
  /// Name of the stream (e.g., "batch_orientation", "live_orientation")
  final String streamName;

  /// Expected number of samples based on duration and configured rate
  final int expectedSamples;

  /// Actual number of samples received
  final int actualSamples;

  /// Dropout rate as percentage (0-100)
  final double dropoutPercent;

  /// Number of timestamp gaps detected (intervals > expected + tolerance)
  final int gapCount;

  /// Largest gap in milliseconds
  final int largestGapMs;

  /// Estimated samples missing based on gap analysis
  final int estimatedMissingSamples;

  /// Actual average interval between samples in milliseconds
  final double actualIntervalMs;

  /// Expected interval between samples in milliseconds
  final double expectedIntervalMs;

  /// Whether this stream used batch data (true) or live data (false)
  final bool isBatchData;

  /// First sample timestamp in milliseconds (relative to exercise start)
  final int firstTimestampMs;

  /// Last sample timestamp in milliseconds (relative to exercise start)
  final int lastTimestampMs;

  const StreamReliabilityResult({
    required this.streamName,
    required this.expectedSamples,
    required this.actualSamples,
    required this.dropoutPercent,
    required this.gapCount,
    required this.largestGapMs,
    required this.estimatedMissingSamples,
    required this.actualIntervalMs,
    required this.expectedIntervalMs,
    required this.isBatchData,
    required this.firstTimestampMs,
    required this.lastTimestampMs,
  });

  bool get isComplete => dropoutPercent < 1.0 && gapCount == 0;

  @override
  String toString() {
    final source = isBatchData ? 'batch' : 'live';
    return '$streamName ($source): $actualSamples/$expectedSamples samples '
        '(${dropoutPercent.toStringAsFixed(2)}% dropout), '
        '$gapCount gaps, largest ${largestGapMs}ms, '
        'avg interval ${actualIntervalMs.toStringAsFixed(2)}ms '
        '(expected ${expectedIntervalMs.toStringAsFixed(2)}ms)';
  }
}

/// Complete reliability analysis for a session
class SessionReliabilityAnalysis {
  /// Primary orientation result (whichever was used for session)
  final StreamReliabilityResult orientation;

  /// Live orientation analysis (compared against bleLiveFrequencyHz)
  final StreamReliabilityResult? liveOrientation;

  /// Batch orientation analysis (compared against orientationOutputHz)
  final StreamReliabilityResult? batchOrientation;

  final StreamReliabilityResult? homePosition;
  final StreamReliabilityResult? deadzone;
  final int durationMs;
  final TimingConfig timing;

  /// Actual output rate from metadata (float precision)
  final double actualOutputRateHz;

  /// Actual BLE rate from metadata (float precision)
  final double actualBleRateHz;

  const SessionReliabilityAnalysis({
    required this.orientation,
    this.liveOrientation,
    this.batchOrientation,
    this.homePosition,
    this.deadzone,
    required this.durationMs,
    required this.timing,
    required this.actualOutputRateHz,
    required this.actualBleRateHz,
  });

  void printDebugSummary() {
    debugService.info('=== Session Reliability Analysis ===', category: DebugService.session);
    debugService.info('Duration: ${durationMs}ms | '
        'Actual rates: ${actualOutputRateHz.toStringAsFixed(2)}Hz output, ${actualBleRateHz.toStringAsFixed(2)}Hz BLE', category: DebugService.session);

    // Always show batch if available
    if (batchOrientation != null) {
      final b = batchOrientation!;
      final span = b.lastTimestampMs - b.firstTimestampMs;
      final startGap = b.firstTimestampMs;
      final endGap = durationMs - b.lastTimestampMs;
      debugService.info('BATCH: ${b.actualSamples}/${b.expectedSamples} samples '
          '(${b.dropoutPercent.toStringAsFixed(2)}% dropout), '
          '${b.gapCount} gaps (>${(b.expectedIntervalMs * 1.5).toStringAsFixed(1)}ms), '
          'largest ${b.largestGapMs}ms', category: DebugService.session);
      debugService.info('       first=${b.firstTimestampMs}ms, last=${b.lastTimestampMs}ms, '
          'span=${span}ms/${durationMs}ms', category: DebugService.session);
      debugService.info('       start_gap=${startGap}ms, end_gap=${endGap}ms, '
          'avg=${b.actualIntervalMs.toStringAsFixed(2)}ms (expected=${b.expectedIntervalMs.toStringAsFixed(2)}ms)', category: DebugService.session);
    }

    // Always show live if available
    if (liveOrientation != null) {
      final l = liveOrientation!;
      final span = l.lastTimestampMs - l.firstTimestampMs;
      final startGap = l.firstTimestampMs;
      final endGap = durationMs - l.lastTimestampMs;
      debugService.info('LIVE:  ${l.actualSamples}/${l.expectedSamples} samples '
          '(${l.dropoutPercent.toStringAsFixed(2)}% dropout), '
          '${l.gapCount} gaps (>${(l.expectedIntervalMs * 1.5).toStringAsFixed(1)}ms), '
          'largest ${l.largestGapMs}ms', category: DebugService.session);
      debugService.info('       first=${l.firstTimestampMs}ms, last=${l.lastTimestampMs}ms, '
          'span=${span}ms/${durationMs}ms', category: DebugService.session);
      debugService.info('       start_gap=${startGap}ms, end_gap=${endGap}ms, '
          'avg=${l.actualIntervalMs.toStringAsFixed(2)}ms (expected=${l.expectedIntervalMs.toStringAsFixed(2)}ms)', category: DebugService.session);
    }

    if (homePosition != null) {
      debugService.info('HOME:  ${homePosition!.actualSamples} samples, '
          'avg ${homePosition!.actualIntervalMs.toStringAsFixed(2)}ms', category: DebugService.session);
    }
    if (deadzone != null) {
      debugService.info('DZONE: ${deadzone!.actualSamples} samples, '
          'avg ${deadzone!.actualIntervalMs.toStringAsFixed(2)}ms', category: DebugService.session);
    }
    debugService.info('====================================', category: DebugService.session);
  }
}

/// Analyzes session data reliability by comparing expected vs actual samples
class ReliabilityAnalyzer {
  /// Analyze orientation data reliability
  ///
  /// [samples] - The orientation samples (batch or live)
  /// [durationMs] - Exercise duration in milliseconds
  /// [expectedHz] - Expected sample rate (orientationOutputHz for batch, bleLiveFrequencyHz for live)
  /// [isBatchData] - Whether this is batch data (true) or live data (false)
  static StreamReliabilityResult analyzeOrientationData({
    required List<OrientationSample> samples,
    required int durationMs,
    required int expectedHz,
    required bool isBatchData,
  }) {
    return _analyzeTimestampedDataFloat(
      streamName: isBatchData ? 'batch_orientation' : 'live_orientation',
      timestamps: samples.map((s) => s.timestamp).toList(),
      durationMs: durationMs,
      expectedHz: expectedHz.toDouble(),
      isBatchData: isBatchData,
    );
  }

  /// Analyze orientation data reliability with float rate
  static StreamReliabilityResult analyzeOrientationDataFloat({
    required List<OrientationSample> samples,
    required int durationMs,
    required double expectedHz,
    required bool isBatchData,
  }) {
    return _analyzeTimestampedDataFloat(
      streamName: isBatchData ? 'batch_orientation' : 'live_orientation',
      timestamps: samples.map((s) => s.timestamp).toList(),
      durationMs: durationMs,
      expectedHz: expectedHz,
      isBatchData: isBatchData,
    );
  }

  /// Analyze home position data reliability
  static StreamReliabilityResult analyzeHomePositionData({
    required List<HomePositionSample> samples,
    required int durationMs,
    required int expectedMaxHz,
    required bool isBatchData,
  }) {
    return _analyzeTimestampedDataFloat(
      streamName: isBatchData ? 'batch_home' : 'live_home',
      timestamps: samples.map((s) => s.timestamp).toList(),
      durationMs: durationMs,
      expectedHz: expectedMaxHz.toDouble(),
      isBatchData: isBatchData,
      isChangeTriggered: true, // Home position is change-triggered, not fixed rate
    );
  }

  /// Analyze deadzone data reliability
  static StreamReliabilityResult analyzeDeadzoneData({
    required List<DeadzoneSample> samples,
    required int durationMs,
    required int expectedMaxHz,
    required bool isBatchData,
  }) {
    return _analyzeTimestampedDataFloat(
      streamName: isBatchData ? 'batch_deadzone' : 'live_deadzone',
      timestamps: samples.map((s) => s.timestamp).toList(),
      durationMs: durationMs,
      expectedHz: expectedMaxHz.toDouble(),
      isBatchData: isBatchData,
      isChangeTriggered: true, // Deadzone is change-triggered, not fixed rate
    );
  }

  /// Core analysis logic for timestamped data (with float rate for precision)
  static StreamReliabilityResult _analyzeTimestampedDataFloat({
    required String streamName,
    required List<int> timestamps,
    required int durationMs,
    required double expectedHz,
    required bool isBatchData,
    bool isChangeTriggered = false,
  }) {
    if (timestamps.isEmpty) {
      return StreamReliabilityResult(
        streamName: streamName,
        expectedSamples: (durationMs * expectedHz / 1000).round(),
        actualSamples: 0,
        dropoutPercent: 100.0,
        gapCount: 0,
        largestGapMs: 0,
        estimatedMissingSamples: (durationMs * expectedHz / 1000).round(),
        actualIntervalMs: 0,
        expectedIntervalMs: 1000.0 / expectedHz,
        isBatchData: isBatchData,
        firstTimestampMs: 0,
        lastTimestampMs: 0,
      );
    }

    final expectedIntervalMs = 1000.0 / expectedHz;
    final expectedSamples = (durationMs * expectedHz / 1000).round();
    final actualSamples = timestamps.length;

    // Calculate dropout percentage
    final dropoutPercent = expectedSamples > 0
        ? ((expectedSamples - actualSamples) / expectedSamples * 100).clamp(0.0, 100.0)
        : 0.0;

    // Analyze timestamp gaps
    int gapCount = 0;
    int largestGapMs = 0;
    int estimatedMissingSamples = 0;
    double totalInterval = 0;

    // For change-triggered streams, we can't detect "gaps" the same way
    // since samples only arrive when values change
    if (!isChangeTriggered && timestamps.length > 1) {
      // Tolerance: 50% of expected interval (generous for timing jitter)
      final toleranceMs = (expectedIntervalMs * 0.5).round();

      for (int i = 1; i < timestamps.length; i++) {
        final interval = timestamps[i] - timestamps[i - 1];
        totalInterval += interval;

        if (interval > expectedIntervalMs + toleranceMs) {
          gapCount++;
          if (interval > largestGapMs) {
            largestGapMs = interval;
          }
          // Estimate how many samples should have been in this gap
          final missedInGap = (interval / expectedIntervalMs).round() - 1;
          estimatedMissingSamples += missedInGap;
        }
      }
    } else if (timestamps.length > 1) {
      // For change-triggered, just calculate average interval
      for (int i = 1; i < timestamps.length; i++) {
        totalInterval += timestamps[i] - timestamps[i - 1];
      }
    }

    final actualIntervalMs = timestamps.length > 1
        ? totalInterval / (timestamps.length - 1)
        : expectedIntervalMs;

    // Get first and last timestamps for edge gap analysis
    final firstTimestampMs = timestamps.first;
    final lastTimestampMs = timestamps.last;

    return StreamReliabilityResult(
      streamName: streamName,
      expectedSamples: isChangeTriggered ? actualSamples : expectedSamples, // For change-triggered, expected = actual
      actualSamples: actualSamples,
      dropoutPercent: isChangeTriggered ? 0.0 : dropoutPercent,
      gapCount: gapCount,
      largestGapMs: largestGapMs,
      estimatedMissingSamples: estimatedMissingSamples,
      actualIntervalMs: actualIntervalMs,
      expectedIntervalMs: expectedIntervalMs,
      isBatchData: isBatchData,
      firstTimestampMs: firstTimestampMs,
      lastTimestampMs: lastTimestampMs,
    );
  }

  /// Perform complete reliability analysis for a session
  ///
  /// Analyzes batch and live orientation data independently against their
  /// respective expected rates. Also analyzes home position and deadzone.
  ///
  /// Note: The timing config should contain ACTUAL device rates (not requested),
  /// as the device updates the config with actual rates after RateManager reconfiguration.
  static SessionReliabilityAnalysis analyzeSession({
    required List<OrientationSample> orientationData,
    required List<OrientationSample> liveOrientationData,
    required List<OrientationSample> batchOrientationData,
    required List<HomePositionSample> homePositionData,
    required List<HomePositionSample> liveHomePositionData,
    required List<HomePositionSample> batchHomePositionData,
    required List<DeadzoneSample> deadzoneData,
    required List<DeadzoneSample> liveDeadzoneData,
    required List<DeadzoneSample> batchDeadzoneData,
    required int durationMs,
    required TimingConfig timing,
    double? actualOutputRateHz,
    double? actualBleRateHz,
  }) {
    // Use float rates from metadata if available, otherwise fall back to integer config
    final outputRate = actualOutputRateHz ?? timing.orientationOutputHz.toDouble();
    final bleRate = actualBleRateHz ?? timing.bleLiveFrequencyHz.toDouble();

    // Determine which data source was used for the final session
    final usedBatchOrientation = batchOrientationData.isNotEmpty;
    final usedBatchHome = batchHomePositionData.isNotEmpty;
    final usedBatchDeadzone = batchDeadzoneData.isNotEmpty;

    // Analyze batch orientation data against actual output rate
    StreamReliabilityResult? batchOrientationResult;
    if (batchOrientationData.isNotEmpty) {
      batchOrientationResult = analyzeOrientationDataFloat(
        samples: batchOrientationData,
        durationMs: durationMs,
        expectedHz: outputRate,
        isBatchData: true,
      );
    }

    // Analyze live orientation data against actual BLE rate
    StreamReliabilityResult? liveOrientationResult;
    if (liveOrientationData.isNotEmpty) {
      liveOrientationResult = analyzeOrientationDataFloat(
        samples: liveOrientationData,
        durationMs: durationMs,
        expectedHz: bleRate,
        isBatchData: false,
      );
    }

    // Use whichever was used for the session as the primary result
    final orientationResult = usedBatchOrientation
        ? batchOrientationResult!
        : (liveOrientationResult ?? StreamReliabilityResult(
            streamName: 'orientation',
            expectedSamples: 0,
            actualSamples: 0,
            dropoutPercent: 100.0,
            gapCount: 0,
            largestGapMs: 0,
            estimatedMissingSamples: 0,
            actualIntervalMs: 0,
            expectedIntervalMs: 1000.0 / timing.orientationOutputHz,
            isBatchData: false,
            firstTimestampMs: 0,
            lastTimestampMs: 0,
          ));

    // Analyze home position (if any data)
    StreamReliabilityResult? homeResult;
    if (homePositionData.isNotEmpty) {
      homeResult = analyzeHomePositionData(
        samples: homePositionData,
        durationMs: durationMs,
        expectedMaxHz: timing.homeMaxOutputHz,
        isBatchData: usedBatchHome,
      );
    }

    // Analyze deadzone (if any data)
    StreamReliabilityResult? deadzoneResult;
    if (deadzoneData.isNotEmpty) {
      deadzoneResult = analyzeDeadzoneData(
        samples: deadzoneData,
        durationMs: durationMs,
        expectedMaxHz: timing.deadzoneMaxOutputHz,
        isBatchData: usedBatchDeadzone,
      );
    }

    return SessionReliabilityAnalysis(
      orientation: orientationResult,
      liveOrientation: liveOrientationResult,
      batchOrientation: batchOrientationResult,
      homePosition: homeResult,
      deadzone: deadzoneResult,
      durationMs: durationMs,
      timing: timing,
      actualOutputRateHz: outputRate,
      actualBleRateHz: bleRate,
    );
  }
}
