/// Home position configuration for dynamic home position tracking
/// Matches device firmware HomeConfig structure
class HomeConfig {
  /// Weight for homing events (manual or exercise start) [0-1]
  /// 1.0 = 100% weight from homing event
  /// 0.0 = ignore homing events
  final double homingContributionNorm;

  /// Weight for persisted baseline from previous exercises [0-1]
  /// 1.0 = 100% weight from baseline
  /// 0.0 = ignore baseline
  final double baselineContributionNorm;

  /// Adaptation mode: how home position adapts during exercise
  final HomeAdaptationMode adaptationMode;

  /// EMA time constant in milliseconds [5000-1000000]
  /// Only used when adaptationMode = EMA
  /// Smaller = faster adaptation, Larger = slower adaptation
  final int emaTcMs;

  const HomeConfig({
    this.homingContributionNorm = 1.0,
    this.baselineContributionNorm = 0.0,
    this.adaptationMode = HomeAdaptationMode.ema,
    this.emaTcMs = 100000, // 100 seconds default
  });

  /// Validate configuration values
  bool isValid() {
    if (homingContributionNorm < 0.0 || homingContributionNorm > 1.0) {
      return false;
    }
    if (baselineContributionNorm < 0.0 || baselineContributionNorm > 1.0) {
      return false;
    }
    if (emaTcMs < 5000 || emaTcMs > 1000000) {
      return false;
    }
    return true;
  }

  /// Create from JSON (matches device firmware JSON format)
  factory HomeConfig.fromJson(Map<String, dynamic> json) {
    return HomeConfig(
      homingContributionNorm: (json['homing_contribution_norm'] as num?)?.toDouble() ?? 1.0,
      baselineContributionNorm: (json['baseline_contribution_norm'] as num?)?.toDouble() ?? 0.0,
      adaptationMode: _parseAdaptationMode(json['adaptation_mode'] as String?),
      emaTcMs: json['ema_tc_ms'] as int? ?? 100000,
    );
  }

  /// Convert to JSON for device firmware
  Map<String, dynamic> toJson() {
    return {
      'homing_contribution_norm': homingContributionNorm,
      'baseline_contribution_norm': baselineContributionNorm,
      'adaptation_mode': adaptationMode.toJsonString(),
      'ema_tc_ms': emaTcMs,
    };
  }

  /// Create a copy with optional field updates
  HomeConfig copyWith({
    double? homingContributionNorm,
    double? baselineContributionNorm,
    HomeAdaptationMode? adaptationMode,
    int? emaTcMs,
  }) {
    return HomeConfig(
      homingContributionNorm: homingContributionNorm ?? this.homingContributionNorm,
      baselineContributionNorm: baselineContributionNorm ?? this.baselineContributionNorm,
      adaptationMode: adaptationMode ?? this.adaptationMode,
      emaTcMs: emaTcMs ?? this.emaTcMs,
    );
  }

  /// Parse adaptation mode from string
  static HomeAdaptationMode _parseAdaptationMode(String? mode) {
    if (mode == null) return HomeAdaptationMode.ema;
    switch (mode.toLowerCase()) {
      case 'ema':
        return HomeAdaptationMode.ema;
      case 'avg':
        return HomeAdaptationMode.avg;
      default:
        return HomeAdaptationMode.ema;
    }
  }

  @override
  String toString() {
    return 'HomeConfig('
        'mode: ${adaptationMode.toJsonString()}, '
        'homing: ${(homingContributionNorm * 100).toStringAsFixed(0)}%, '
        'baseline: ${(baselineContributionNorm * 100).toStringAsFixed(0)}%, '
        'ema_tc: ${emaTcMs}ms)';
  }

  @override
  bool operator ==(Object other) {
    if (identical(this, other)) return true;
    return other is HomeConfig &&
        other.homingContributionNorm == homingContributionNorm &&
        other.baselineContributionNorm == baselineContributionNorm &&
        other.adaptationMode == adaptationMode &&
        other.emaTcMs == emaTcMs;
  }

  @override
  int get hashCode {
    return Object.hash(
      homingContributionNorm,
      baselineContributionNorm,
      adaptationMode,
      emaTcMs,
    );
  }
}

/// Home position adaptation mode
/// Matches device firmware HomeAdaptationMode enum
enum HomeAdaptationMode {
  /// Exponential Moving Average - continuous time-based adaptation
  /// Uses alpha = 1 - exp(-dt / ema_tc_ms)
  ema,

  /// Running Average - sample-count based adaptation
  /// Uses alpha = 1 / sample_count
  avg,
}

extension HomeAdaptationModeExtension on HomeAdaptationMode {
  /// Convert to JSON string format (lowercase)
  String toJsonString() {
    switch (this) {
      case HomeAdaptationMode.ema:
        return 'ema';
      case HomeAdaptationMode.avg:
        return 'avg';
    }
  }

  /// Get display name for UI
  String get displayName {
    switch (this) {
      case HomeAdaptationMode.ema:
        return 'EMA (Time-based)';
      case HomeAdaptationMode.avg:
        return 'AVG (Sample-based)';
    }
  }

  /// Get short name for UI
  String get shortName {
    switch (this) {
      case HomeAdaptationMode.ema:
        return 'EMA';
      case HomeAdaptationMode.avg:
        return 'AVG';
    }
  }
}
