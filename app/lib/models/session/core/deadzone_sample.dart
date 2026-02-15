/// Deadzone threshold values at a specific time
class DeadzoneSample {
  final int timestamp;
  final double pitchThreshold;
  final double rollThreshold;
  final double yawThreshold;

  const DeadzoneSample({
    required this.timestamp,
    required this.pitchThreshold,
    required this.rollThreshold,
    this.yawThreshold = 0.0,
  });

  Map<String, dynamic> toJson() {
    return {
      'timestamp': timestamp,
      'pitchThreshold': pitchThreshold,
      'rollThreshold': rollThreshold,
      'yawThreshold': yawThreshold,
    };
  }

  factory DeadzoneSample.fromJson(Map<String, dynamic> json) {
    return DeadzoneSample(
      timestamp: json['timestamp'] as int,
      pitchThreshold: (json['pitchThreshold'] as num).toDouble(),
      rollThreshold: (json['rollThreshold'] as num).toDouble(),
      yawThreshold: (json['yawThreshold'] as num?)?.toDouble() ?? 0.0,
    );
  }

  @override
  bool operator ==(Object other) {
    if (identical(this, other)) return true;
    return other is DeadzoneSample &&
        other.timestamp == timestamp &&
        other.pitchThreshold == pitchThreshold &&
        other.rollThreshold == rollThreshold &&
        other.yawThreshold == yawThreshold;
  }

  @override
  int get hashCode {
    return Object.hash(timestamp, pitchThreshold, rollThreshold, yawThreshold);
  }

  @override
  String toString() {
    return 'DeadzoneSample(timestamp: $timestamp, pitch: $pitchThreshold, roll: $rollThreshold, yaw: $yawThreshold)';
  }
}
