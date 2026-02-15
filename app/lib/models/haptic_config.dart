import 'audio_config.dart' show AxisType;

/// Haptic feedback configuration model matching device haptic schema.
///
/// Supports two modes:
/// - Binary: On/off at max_intensity when outside deadzone (default)
/// - Linear: Proportional intensity based on angle up to saturation point

// =============================================================================
// Enums
// =============================================================================

/// Haptic feedback mode.
enum HapticMode {
  binary,
  linear;

  String toJsonString() => name;

  static HapticMode fromJsonString(String? value) {
    switch (value?.toLowerCase()) {
      case 'linear':
        return HapticMode.linear;
      case 'binary':
      default:
        return HapticMode.binary;
    }
  }

  String get displayName {
    switch (this) {
      case HapticMode.binary:
        return 'Binary';
      case HapticMode.linear:
        return 'Linear';
    }
  }
}

// =============================================================================
// HapticConfig
// =============================================================================

/// Complete haptic feedback configuration.
///
/// Binary mode: On at max_intensity when outside deadzone, ignores saturationDeg
/// Linear mode: intensity = clamp(|angle| / saturationDeg, 0, 1) * maxIntensity
class HapticConfig {
  final HapticMode mode;
  final AxisType input;
  final bool invert;
  final double saturationDeg;
  final double maxIntensity;

  const HapticConfig({
    this.mode = HapticMode.binary,
    this.input = AxisType.roll,
    this.invert = false,
    this.saturationDeg = 15.0,
    this.maxIntensity = 1.0,
  });

  /// Creates a default haptic configuration.
  factory HapticConfig.defaults() {
    return const HapticConfig(
      mode: HapticMode.binary,
      input: AxisType.roll,
      invert: false,
      saturationDeg: 15.0,
      maxIntensity: 1.0,
    );
  }

  Map<String, dynamic> toJson() {
    final json = <String, dynamic>{
      'mode': mode.toJsonString(),
      'input': input.toJsonString(),
      'max_intensity': maxIntensity,
    };
    // Only include invert if true
    if (invert) {
      json['invert'] = invert;
    }
    // Only include saturation_deg for linear mode
    if (mode == HapticMode.linear) {
      json['saturation_deg'] = saturationDeg;
    }
    return json;
  }

  factory HapticConfig.fromJson(Map<String, dynamic> json) {
    return HapticConfig(
      mode: HapticMode.fromJsonString(json['mode'] as String?),
      input: AxisType.fromJsonString(json['input'] as String?),
      invert: json['invert'] as bool? ?? false,
      saturationDeg: (json['saturation_deg'] as num?)?.toDouble() ?? 15.0,
      maxIntensity: (json['max_intensity'] as num?)?.toDouble() ?? 1.0,
    );
  }

  HapticConfig copyWith({
    HapticMode? mode,
    AxisType? input,
    bool? invert,
    double? saturationDeg,
    double? maxIntensity,
  }) {
    return HapticConfig(
      mode: mode ?? this.mode,
      input: input ?? this.input,
      invert: invert ?? this.invert,
      saturationDeg: saturationDeg ?? this.saturationDeg,
      maxIntensity: maxIntensity ?? this.maxIntensity,
    );
  }

  @override
  bool operator ==(Object other) =>
      identical(this, other) ||
      other is HapticConfig &&
          runtimeType == other.runtimeType &&
          mode == other.mode &&
          input == other.input &&
          invert == other.invert &&
          saturationDeg == other.saturationDeg &&
          maxIntensity == other.maxIntensity;

  @override
  int get hashCode =>
      mode.hashCode ^
      input.hashCode ^
      invert.hashCode ^
      saturationDeg.hashCode ^
      maxIntensity.hashCode;

  @override
  String toString() =>
      'HapticConfig(mode: $mode, input: $input, invert: $invert, saturationDeg: $saturationDeg, maxIntensity: $maxIntensity)';
}
