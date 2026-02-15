/// Single waypoint in home movement path
/// Defines a position offset at a specific time
class PathPoint {
  final int timeMs;
  final double rollDeg;
  final double pitchDeg;
  final double yawDeg;

  const PathPoint({
    required this.timeMs,
    required this.rollDeg,
    required this.pitchDeg,
    this.yawDeg = 0.0,
  });

  /// Validate point parameters
  /// Returns true if angles are within valid range [-45, 45] degrees
  bool get isValid {
    return rollDeg >= -45.0 && rollDeg <= 45.0 &&
        pitchDeg >= -45.0 && pitchDeg <= 45.0 &&
        yawDeg >= -45.0 && yawDeg <= 45.0 &&
        timeMs >= 0;
  }

  Map<String, dynamic> toJson() {
    final json = <String, dynamic>{
      'time_ms': timeMs,
      'roll_deg': rollDeg,
      'pitch_deg': pitchDeg,
    };
    // Only include yaw if non-zero (optional per spec)
    if (yawDeg != 0.0) {
      json['yaw_deg'] = yawDeg;
    }
    return json;
  }

  factory PathPoint.fromJson(Map<String, dynamic> json) {
    return PathPoint(
      timeMs: json['time_ms'] as int,
      rollDeg: (json['roll_deg'] as num).toDouble(),
      pitchDeg: (json['pitch_deg'] as num).toDouble(),
      yawDeg: (json['yaw_deg'] as num?)?.toDouble() ?? 0.0,
    );
  }

  PathPoint copyWith({
    int? timeMs,
    double? rollDeg,
    double? pitchDeg,
    double? yawDeg,
  }) {
    return PathPoint(
      timeMs: timeMs ?? this.timeMs,
      rollDeg: rollDeg ?? this.rollDeg,
      pitchDeg: pitchDeg ?? this.pitchDeg,
      yawDeg: yawDeg ?? this.yawDeg,
    );
  }

  @override
  bool operator ==(Object other) {
    if (identical(this, other)) return true;
    return other is PathPoint &&
        other.timeMs == timeMs &&
        other.rollDeg == rollDeg &&
        other.pitchDeg == pitchDeg &&
        other.yawDeg == yawDeg;
  }

  @override
  int get hashCode => Object.hash(timeMs, rollDeg, pitchDeg, yawDeg);

  @override
  String toString() =>
      'PathPoint(time: ${timeMs}ms, roll: $rollDeg°, pitch: $pitchDeg°, yaw: $yawDeg°)';
}

/// Home movement configuration for path-based dynamic home position
/// Applies time-based offsets to the base home position during exercise execution
class HomeMovementConfig {
  final int periodMs;
  final List<PathPoint> path;

  const HomeMovementConfig({
    this.periodMs = 0,
    required this.path,
  });

  /// Check if this is one-shot mode (runs once)
  bool get isOneShot => periodMs == 0;

  /// Check if this is looping mode
  bool get isLooping => periodMs > 0;

  /// Check if path is defined
  bool get hasPath => path.isNotEmpty;

  /// Get total path duration (time of last waypoint)
  int get duration => path.isEmpty ? 0 : path.last.timeMs;

  /// Validate the complete configuration
  bool get isValid {
    if (path.isEmpty) return false;

    // All points must be valid
    for (final point in path) {
      if (!point.isValid) return false;
    }

    // Path must be sorted by time (strictly increasing, matching firmware)
    for (int i = 1; i < path.length; i++) {
      if (path[i].timeMs <= path[i - 1].timeMs) return false;
    }

    // Note: periodMs < duration is valid - firmware handles wraparound
    // Use hasUnreachableWaypoints for UI warnings about truncated paths

    return true;
  }

  /// Check if looping period will cause some waypoints to be unreachable
  /// Useful for UI warnings, not a validation error
  bool get hasUnreachableWaypoints =>
      isLooping && periodMs < duration;

  Map<String, dynamic> toJson() {
    final json = <String, dynamic>{
      'path': path.map((p) => p.toJson()).toList(),
    };
    // Only include period_ms if > 0 (spec: omit for one-shot)
    if (periodMs > 0) {
      json['period_ms'] = periodMs;
    }
    return json;
  }

  factory HomeMovementConfig.fromJson(Map<String, dynamic> json) {
    return HomeMovementConfig(
      periodMs: json['period_ms'] as int? ?? 0,
      path: (json['path'] as List)
          .map((p) => PathPoint.fromJson(p as Map<String, dynamic>))
          .toList(),
    );
  }

  HomeMovementConfig copyWith({
    int? periodMs,
    List<PathPoint>? path,
  }) {
    return HomeMovementConfig(
      periodMs: periodMs ?? this.periodMs,
      path: path ?? this.path,
    );
  }

  /// Create a default config with origin point
  factory HomeMovementConfig.defaults() {
    return const HomeMovementConfig(
      periodMs: 0,
      path: [PathPoint(timeMs: 0, rollDeg: 0.0, pitchDeg: 0.0)],
    );
  }

  /// Create a simple oscillation pattern (back and forth on one axis)
  factory HomeMovementConfig.oscillate({
    required double amplitude,
    required int periodMs,
    bool pitchAxis = true,
  }) {
    final halfPeriod = periodMs ~/ 2;
    return HomeMovementConfig(
      periodMs: periodMs,
      path: [
        PathPoint(
          timeMs: 0,
          rollDeg: pitchAxis ? 0.0 : -amplitude,
          pitchDeg: pitchAxis ? -amplitude : 0.0,
        ),
        PathPoint(
          timeMs: halfPeriod,
          rollDeg: pitchAxis ? 0.0 : amplitude,
          pitchDeg: pitchAxis ? amplitude : 0.0,
        ),
        PathPoint(
          timeMs: periodMs,
          rollDeg: pitchAxis ? 0.0 : -amplitude,
          pitchDeg: pitchAxis ? -amplitude : 0.0,
        ),
      ],
    );
  }

  @override
  bool operator ==(Object other) {
    if (identical(this, other)) return true;
    if (other is! HomeMovementConfig) return false;
    if (other.periodMs != periodMs) return false;
    if (other.path.length != path.length) return false;
    for (int i = 0; i < path.length; i++) {
      if (other.path[i] != path[i]) return false;
    }
    return true;
  }

  @override
  int get hashCode => Object.hash(periodMs, Object.hashAll(path));

  @override
  String toString() =>
      'HomeMovementConfig(period: ${periodMs}ms, points: ${path.length})';
}
