import 'dart:math' as math;

import 'package:app/models/session/core/deadzone_sample.dart';
import 'package:app/models/session/core/session.dart';
import 'package:app/models/session/core/device_info.dart';
import 'package:app/models/session/core/orientation_sample.dart';
import 'package:app/models/exercise_config.dart';

class AnalysisService {
  /// Analyzes a recorded session with proper context for statistics calculation.
  ///
  /// For "All" mode analysis (when showing complete session), pass the full session.
  /// For individual mode analysis, pass a session containing only that mode's samples.
  static AnalysisResult analyzeRecordedSession(Session session) {
    if (session.orientation.isEmpty) {
      return AnalysisResult.empty();
    }

    // Extract data arrays
    final pitchValues = session.orientation.map((s) => s.pitch).toList();
    final rollValues = session.orientation.map((s) => s.roll).toList();
    final yawValues = session.orientation.map((s) => s.yaw).toList();
    final timestamps = session.orientation
        .map((s) => s.timestamp.toDouble())
        .toList();

    // Calculate statistics
    final pitchStats = _calculateStatistics(pitchValues);
    final rollStats = _calculateStatistics(rollValues);
    final yawStats = _calculateStatistics(yawValues);

    // Calculate correlation
    final correlation = _calculateCorrelation(pitchValues, rollValues);

    // Calculate confidence ellipse parameters
    // Pass rollValues as X, pitchValues as Y to match scatter chart axes
    final ellipseParams = _calculateEllipseParameters(rollValues, pitchValues);

    return AnalysisResult(
      session: session,
      pitchStats: pitchStats,
      rollStats: rollStats,
      yawStats: yawStats,
      correlation: correlation,
      ellipseParams: ellipseParams,
      timestamps: timestamps,
      pitchValues: pitchValues,
      rollValues: rollValues,
      yawValues: yawValues,
      deadzone: session.deadzone,
    );
  }

  static Statistics _calculateStatistics(List<double> values) {
    if (values.isEmpty) return Statistics.empty();

    final mean = values.reduce((a, b) => a + b) / values.length;

    double variance = 0;
    for (final value in values) {
      variance += math.pow(value - mean, 2);
    }
    variance /= values.length;
    final stdDev = math.sqrt(variance);

    final sortedValues = List<double>.from(values)..sort();
    final min = sortedValues.first;
    final max = sortedValues.last;

    return Statistics(
      mean: mean,
      stdDev: stdDev,
      min: min,
      max: max,
      range: max - min,
    );
  }

  static double _calculateCorrelation(List<double> x, List<double> y) {
    if (x.length != y.length || x.isEmpty) return 0;

    final xMean = x.reduce((a, b) => a + b) / x.length;
    final yMean = y.reduce((a, b) => a + b) / y.length;

    double numerator = 0;
    double xDenominator = 0;
    double yDenominator = 0;

    for (int i = 0; i < x.length; i++) {
      final xDiff = x[i] - xMean;
      final yDiff = y[i] - yMean;
      numerator += xDiff * yDiff;
      xDenominator += xDiff * xDiff;
      yDenominator += yDiff * yDiff;
    }

    if (xDenominator == 0 || yDenominator == 0) return 0;

    return numerator / math.sqrt(xDenominator * yDenominator);
  }

  static EllipseParameters _calculateEllipseParameters(
    List<double> x,
    List<double> y,
  ) {
    if (x.length < 3 || x.length != y.length) {
      return EllipseParameters(
        centerX: 0,
        centerY: 0,
        width: 0,
        height: 0,
        rotation: 0,
      );
    }

    final xMean = x.reduce((a, b) => a + b) / x.length;
    final yMean = y.reduce((a, b) => a + b) / y.length;

    // Calculate covariance matrix
    double cov00 = 0, cov01 = 0, cov11 = 0;
    for (int i = 0; i < x.length; i++) {
      final xDiff = x[i] - xMean;
      final yDiff = y[i] - yMean;
      cov00 += xDiff * xDiff;
      cov01 += xDiff * yDiff;
      cov11 += yDiff * yDiff;
    }
    cov00 /= x.length;
    cov01 /= x.length;
    cov11 /= x.length;

    // Calculate eigenvalues and eigenvectors
    final trace = cov00 + cov11;
    final det = cov00 * cov11 - cov01 * cov01;
    final discriminant = trace * trace - 4 * det;

    if (discriminant < 0) {
      return EllipseParameters(
        centerX: xMean,
        centerY: yMean,
        width: 0,
        height: 0,
        rotation: 0,
      );
    }

    final sqrtDisc = math.sqrt(discriminant);
    final eigenvalue1 = (trace + sqrtDisc) / 2;
    final eigenvalue2 = (trace - sqrtDisc) / 2;

    // Calculate rotation angle
    final rotation = cov01 != 0 ? math.atan2(eigenvalue1 - cov00, cov01) : 0;

    // 95% confidence ellipse (2 standard deviations)
    const nStd = 2.0;
    final width = 2 * nStd * math.sqrt(eigenvalue1);
    final height = 2 * nStd * math.sqrt(eigenvalue2);

    return EllipseParameters(
      centerX: xMean,
      centerY: yMean,
      width: width,
      height: height,
      rotation: rotation * 180 / math.pi, // Convert to degrees
    );
  }
}

class AnalysisResult {
  final Session session;
  final Statistics pitchStats;
  final Statistics rollStats;
  final Statistics yawStats;
  final double correlation;
  final EllipseParameters ellipseParams;
  final List<double> timestamps;
  final List<double> pitchValues;
  final List<double> rollValues;
  final List<double> yawValues;
  final List<DeadzoneSample> deadzone;

  AnalysisResult({
    required this.session,
    required this.pitchStats,
    required this.rollStats,
    required this.yawStats,
    required this.correlation,
    required this.ellipseParams,
    required this.timestamps,
    required this.pitchValues,
    required this.rollValues,
    required this.yawValues,
    required this.deadzone,
  });

  factory AnalysisResult.empty() {
    return AnalysisResult(
      session: Session(
        recordingStartTime: DateTime.now(),
        recordingEndTime: DateTime.now(),
        actualDurationMs: 0,
        executedConfig: ExerciseConfig(name: 'Empty', segments: []),
        homePosition: Orientation(pitch: 0, roll: 0, yaw: 0),
        deviceInfo: const DeviceInfo(
          firmwareVersion: '',
          hardwareVersion: '',
        ),
        orientation: [],
        deadzone: [],
      ),
      pitchStats: Statistics.empty(),
      rollStats: Statistics.empty(),
      yawStats: Statistics.empty(),
      correlation: 0,
      ellipseParams: EllipseParameters(
        centerX: 0,
        centerY: 0,
        width: 0,
        height: 0,
        rotation: 0,
      ),
      timestamps: [],
      pitchValues: [],
      rollValues: [],
      yawValues: [],
      deadzone: [],
    );
  }

  double get durationSeconds =>
      timestamps.isEmpty ? 0 : (timestamps.last - timestamps.first) / 1000.0;
  int get sampleCount => timestamps.length;
}

class Statistics {
  final double mean;
  final double stdDev;
  final double min;
  final double max;
  final double range;

  Statistics({
    required this.mean,
    required this.stdDev,
    required this.min,
    required this.max,
    required this.range,
  });

  factory Statistics.empty() {
    return Statistics(mean: 0, stdDev: 0, min: 0, max: 0, range: 0);
  }
}

class EllipseParameters {
  final double centerX;
  final double centerY;
  final double width;
  final double height;
  final double rotation;

  EllipseParameters({
    required this.centerX,
    required this.centerY,
    required this.width,
    required this.height,
    required this.rotation,
  });
}
