/// Home position offset values at a specific time
/// Includes both base home offsets and movement offsets from home_movement config
class HomePositionSample {
  final int timestamp;
  // Base home position offsets
  final double pitchOffset;
  final double rollOffset;
  final double yawOffset;
  // Movement offsets from home_movement interpolation
  final double movePitchOffset;
  final double moveRollOffset;
  final double moveYawOffset;

  const HomePositionSample({
    required this.timestamp,
    required this.pitchOffset,
    required this.rollOffset,
    required this.yawOffset,
    this.movePitchOffset = 0.0,
    this.moveRollOffset = 0.0,
    this.moveYawOffset = 0.0,
  });

  // Combined offsets (base + movement)
  double get totalPitchOffset => pitchOffset + movePitchOffset;
  double get totalRollOffset => rollOffset + moveRollOffset;
  double get totalYawOffset => yawOffset + moveYawOffset;

  Map<String, dynamic> toJson() {
    return {
      'timestamp': timestamp,
      'pitchOffset': pitchOffset,
      'rollOffset': rollOffset,
      'yawOffset': yawOffset,
      'movePitchOffset': movePitchOffset,
      'moveRollOffset': moveRollOffset,
      'moveYawOffset': moveYawOffset,
    };
  }

  factory HomePositionSample.fromJson(Map<String, dynamic> json) {
    return HomePositionSample(
      timestamp: json['timestamp'] as int,
      pitchOffset: (json['pitchOffset'] as num).toDouble(),
      rollOffset: (json['rollOffset'] as num).toDouble(),
      yawOffset: (json['yawOffset'] as num).toDouble(),
      movePitchOffset: (json['movePitchOffset'] as num?)?.toDouble() ?? 0.0,
      moveRollOffset: (json['moveRollOffset'] as num?)?.toDouble() ?? 0.0,
      moveYawOffset: (json['moveYawOffset'] as num?)?.toDouble() ?? 0.0,
    );
  }

  @override
  bool operator ==(Object other) {
    if (identical(this, other)) return true;
    return other is HomePositionSample &&
        other.timestamp == timestamp &&
        other.pitchOffset == pitchOffset &&
        other.rollOffset == rollOffset &&
        other.yawOffset == yawOffset &&
        other.movePitchOffset == movePitchOffset &&
        other.moveRollOffset == moveRollOffset &&
        other.moveYawOffset == moveYawOffset;
  }

  @override
  int get hashCode {
    return Object.hash(
      timestamp,
      pitchOffset,
      rollOffset,
      yawOffset,
      movePitchOffset,
      moveRollOffset,
      moveYawOffset,
    );
  }

  @override
  String toString() {
    return 'HomePositionSample(timestamp: $timestamp, pitch: $pitchOffset, roll: $rollOffset, yaw: $yawOffset)';
  }
}
