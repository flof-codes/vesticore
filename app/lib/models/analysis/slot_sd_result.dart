/// Result of SD calculation for a single time slot
class SlotSdResult {
  /// Start time of the slot in milliseconds (relative to session start)
  final int startTimeMs;

  /// End time of the slot in milliseconds (relative to session start)
  final int endTimeMs;

  /// Number of samples in this slot
  final int sampleCount;

  /// Standard deviation of pitch values in degrees (null if no samples)
  final double? pitchSD;

  /// Standard deviation of roll values in degrees (null if no samples)
  final double? rollSD;

  /// Combined SD (Euclidean: sqrt(pitchSD^2 + rollSD^2)) in degrees (null if no samples)
  final double? combinedSD;

  /// Maximum sliding window roll SD within this slot (null if no data points)
  final double? maxRollSD;

  /// Minimum sliding window roll SD within this slot (null if no data points)
  final double? minRollSD;

  const SlotSdResult({
    required this.startTimeMs,
    required this.endTimeMs,
    required this.sampleCount,
    this.pitchSD,
    this.rollSD,
    this.combinedSD,
    this.maxRollSD,
    this.minRollSD,
  });

  /// Duration of this slot
  Duration get duration => Duration(milliseconds: endTimeMs - startTimeMs);

  /// Duration in seconds as double
  double get durationSeconds => (endTimeMs - startTimeMs) / 1000.0;

  /// Human-readable slot label (e.g., "0s - 1s")
  String get slotLabel {
    final startSec = startTimeMs / 1000.0;
    final endSec = endTimeMs / 1000.0;
    return '${_formatSeconds(startSec)} - ${_formatSeconds(endSec)}';
  }

  /// Format seconds nicely (e.g., 1.0 -> "1s", 1.5 -> "1.5s")
  String _formatSeconds(double seconds) {
    if (seconds == seconds.truncateToDouble()) {
      return '${seconds.toInt()}s';
    }
    return '${seconds.toStringAsFixed(1)}s';
  }

  /// Whether this slot has valid SD data
  bool get hasData => sampleCount > 0 && pitchSD != null && rollSD != null;
}
