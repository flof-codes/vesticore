// Audio configuration model classes matching device-config.md schema.
//
// This file contains strongly-typed classes for the new audio configuration
// system that supports flexible axis-to-audio parameter mapping.

// =============================================================================
// Enums
// =============================================================================

/// Axis types for audio input mapping.
enum AxisType {
  pitch,
  roll,
  yaw;

  String toJsonString() => name;

  static AxisType fromJsonString(String? value) {
    switch (value?.toLowerCase()) {
      case 'pitch':
        return AxisType.pitch;
      case 'roll':
        return AxisType.roll;
      case 'yaw':
        return AxisType.yaw;
      default:
        return AxisType.pitch;
    }
  }
}

/// Curve types for frequency and amplitude scaling.
enum CurveType {
  linear,
  log,
  exp,
  square,
  sqrt,
  sigmoid;

  String toJsonString() => name;

  static CurveType fromJsonString(String? value) {
    switch (value?.toLowerCase()) {
      case 'linear':
        return CurveType.linear;
      case 'log':
        return CurveType.log;
      case 'exp':
        return CurveType.exp;
      case 'square':
        return CurveType.square;
      case 'sqrt':
        return CurveType.sqrt;
      case 'sigmoid':
        return CurveType.sigmoid;
      default:
        return CurveType.linear;
    }
  }
}

/// Center behavior for stereo balance when at 0 degrees.
enum CenterBehavior {
  silent,      // L=0, R=0
  bothFull,    // L=1, R=1
  bothHalf,    // L=0.5, R=0.5 (default)
  bothQuarter; // L=0.25, R=0.25

  String toJsonString() {
    switch (this) {
      case CenterBehavior.silent:
        return 'silent';
      case CenterBehavior.bothFull:
        return 'both_full';
      case CenterBehavior.bothHalf:
        return 'both_half';
      case CenterBehavior.bothQuarter:
        return 'both_quarter';
    }
  }

  static CenterBehavior fromJsonString(String? value) {
    switch (value?.toLowerCase()) {
      case 'silent':
        return CenterBehavior.silent;
      case 'both_full':
        return CenterBehavior.bothFull;
      case 'both_half':
        return CenterBehavior.bothHalf;
      case 'both_quarter':
        return CenterBehavior.bothQuarter;
      default:
        return CenterBehavior.bothHalf;
    }
  }
}

/// Aggregation types for combining multiple axis inputs.
enum AggregationType {
  sum,
  euclidean,
  manhattan,
  max;

  String toJsonString() => name;

  static AggregationType fromJsonString(String? value) {
    switch (value?.toLowerCase()) {
      case 'sum':
        return AggregationType.sum;
      case 'euclidean':
        return AggregationType.euclidean;
      case 'manhattan':
        return AggregationType.manhattan;
      case 'max':
        return AggregationType.max;
      default:
        return AggregationType.euclidean;
    }
  }
}

// =============================================================================
// AxisInput
// =============================================================================

/// Represents an axis input for audio parameter mapping.
class AxisInput {
  final AxisType axis;
  final bool invert;

  const AxisInput({
    required this.axis,
    this.invert = false,
  });

  Map<String, dynamic> toJson() {
    final json = <String, dynamic>{'axis': axis.toJsonString()};
    // Only include non-default values
    if (invert) {
      json['invert'] = invert;
    }
    return json;
  }

  factory AxisInput.fromJson(Map<String, dynamic> json) {
    return AxisInput(
      axis: AxisType.fromJsonString(json['axis'] as String?),
      invert: json['invert'] as bool? ?? false,
    );
  }

  AxisInput copyWith({
    AxisType? axis,
    bool? invert,
  }) {
    return AxisInput(
      axis: axis ?? this.axis,
      invert: invert ?? this.invert,
    );
  }

  @override
  bool operator ==(Object other) =>
      identical(this, other) ||
      other is AxisInput &&
          runtimeType == other.runtimeType &&
          axis == other.axis &&
          invert == other.invert;

  @override
  int get hashCode => axis.hashCode ^ invert.hashCode;

  @override
  String toString() => 'AxisInput(axis: $axis, invert: $invert)';
}

// =============================================================================
// FrequencyParameter
// =============================================================================

/// Frequency parameter configuration for audio.
class FrequencyParameter {
  final List<AxisInput> inputs;
  final double baseHz;
  final double minHz;
  final double maxHz;
  final double hzPerDeg;
  final CurveType curve;
  final AggregationType aggregation;

  const FrequencyParameter({
    this.inputs = const [],
    this.baseHz = 400.0,
    double? minHz,
    this.maxHz = 1200.0,
    this.hzPerDeg = 80.0,
    this.curve = CurveType.linear,
    this.aggregation = AggregationType.euclidean,
  }) : minHz = minHz ?? baseHz;

  /// Returns true if bidirectional mode (minHz < baseHz).
  bool get isBidirectional => minHz < baseHz;

  /// Default frequency configuration with pitch input.
  factory FrequencyParameter.defaults() {
    return const FrequencyParameter(
      inputs: [AxisInput(axis: AxisType.pitch)],
      baseHz: 400.0,
      maxHz: 1200.0,
      hzPerDeg: 80.0,
      curve: CurveType.linear,
      aggregation: AggregationType.euclidean,
    );
  }

  Map<String, dynamic> toJson() {
    final json = <String, dynamic>{};
    if (inputs.isNotEmpty) {
      json['inputs'] = inputs.map((i) => i.toJson()).toList();
    }
    json['base_hz'] = baseHz;
    // Only include min_hz if bidirectional
    if (minHz < baseHz) {
      json['min_hz'] = minHz;
    }
    json['max_hz'] = maxHz;
    json['hz_per_deg'] = hzPerDeg;
    if (curve != CurveType.linear) {
      json['curve'] = curve.toJsonString();
    }
    if (aggregation != AggregationType.euclidean) {
      json['aggregation'] = aggregation.toJsonString();
    }
    return json;
  }

  factory FrequencyParameter.fromJson(Map<String, dynamic> json) {
    final baseHz = (json['base_hz'] as num?)?.toDouble() ?? 400.0;
    return FrequencyParameter(
      inputs: (json['inputs'] as List?)
              ?.map((i) => AxisInput.fromJson(i as Map<String, dynamic>))
              .toList() ??
          [],
      baseHz: baseHz,
      minHz: (json['min_hz'] as num?)?.toDouble() ?? baseHz,
      maxHz: (json['max_hz'] as num?)?.toDouble() ?? 1200.0,
      hzPerDeg: (json['hz_per_deg'] as num?)?.toDouble() ?? 80.0,
      curve: CurveType.fromJsonString(json['curve'] as String?),
      aggregation:
          AggregationType.fromJsonString(json['aggregation'] as String?),
    );
  }

  FrequencyParameter copyWith({
    List<AxisInput>? inputs,
    double? baseHz,
    double? minHz,
    double? maxHz,
    double? hzPerDeg,
    CurveType? curve,
    AggregationType? aggregation,
  }) {
    return FrequencyParameter(
      inputs: inputs ?? this.inputs,
      baseHz: baseHz ?? this.baseHz,
      minHz: minHz ?? this.minHz,
      maxHz: maxHz ?? this.maxHz,
      hzPerDeg: hzPerDeg ?? this.hzPerDeg,
      curve: curve ?? this.curve,
      aggregation: aggregation ?? this.aggregation,
    );
  }

  @override
  bool operator ==(Object other) =>
      identical(this, other) ||
      other is FrequencyParameter &&
          runtimeType == other.runtimeType &&
          _listEquals(inputs, other.inputs) &&
          baseHz == other.baseHz &&
          minHz == other.minHz &&
          maxHz == other.maxHz &&
          hzPerDeg == other.hzPerDeg &&
          curve == other.curve &&
          aggregation == other.aggregation;

  @override
  int get hashCode =>
      inputs.hashCode ^
      baseHz.hashCode ^
      minHz.hashCode ^
      maxHz.hashCode ^
      hzPerDeg.hashCode ^
      curve.hashCode ^
      aggregation.hashCode;

  @override
  String toString() =>
      'FrequencyParameter(inputs: $inputs, baseHz: $baseHz, minHz: $minHz, maxHz: $maxHz, hzPerDeg: $hzPerDeg, curve: $curve, aggregation: $aggregation)';
}

// =============================================================================
// StereoBalanceParameter
// =============================================================================

/// Stereo balance parameter configuration for audio.
class StereoBalanceParameter {
  final List<AxisInput> inputs;
  final double fullPanDeg;
  final CenterBehavior centerBehavior;
  final AggregationType aggregation;

  const StereoBalanceParameter({
    this.inputs = const [],
    this.fullPanDeg = 15.0,
    this.centerBehavior = CenterBehavior.bothHalf,
    this.aggregation = AggregationType.sum,
  });

  /// Default stereo balance configuration with roll input.
  factory StereoBalanceParameter.defaults() {
    return const StereoBalanceParameter(
      inputs: [AxisInput(axis: AxisType.roll)],
      fullPanDeg: 15.0,
      centerBehavior: CenterBehavior.bothHalf,
      aggregation: AggregationType.sum,
    );
  }

  Map<String, dynamic> toJson() {
    final json = <String, dynamic>{};
    if (inputs.isNotEmpty) {
      json['inputs'] = inputs.map((i) => i.toJson()).toList();
    }
    json['full_pan_deg'] = fullPanDeg;
    if (centerBehavior != CenterBehavior.bothHalf) {
      json['center_behavior'] = centerBehavior.toJsonString();
    }
    if (aggregation != AggregationType.sum) {
      json['aggregation'] = aggregation.toJsonString();
    }
    return json;
  }

  factory StereoBalanceParameter.fromJson(Map<String, dynamic> json) {
    return StereoBalanceParameter(
      inputs: (json['inputs'] as List?)
              ?.map((i) => AxisInput.fromJson(i as Map<String, dynamic>))
              .toList() ??
          [],
      fullPanDeg: (json['full_pan_deg'] as num?)?.toDouble() ?? 15.0,
      centerBehavior:
          CenterBehavior.fromJsonString(json['center_behavior'] as String?),
      aggregation:
          AggregationType.fromJsonString(json['aggregation'] as String?),
    );
  }

  StereoBalanceParameter copyWith({
    List<AxisInput>? inputs,
    double? fullPanDeg,
    CenterBehavior? centerBehavior,
    AggregationType? aggregation,
  }) {
    return StereoBalanceParameter(
      inputs: inputs ?? this.inputs,
      fullPanDeg: fullPanDeg ?? this.fullPanDeg,
      centerBehavior: centerBehavior ?? this.centerBehavior,
      aggregation: aggregation ?? this.aggregation,
    );
  }

  @override
  bool operator ==(Object other) =>
      identical(this, other) ||
      other is StereoBalanceParameter &&
          runtimeType == other.runtimeType &&
          _listEquals(inputs, other.inputs) &&
          fullPanDeg == other.fullPanDeg &&
          centerBehavior == other.centerBehavior &&
          aggregation == other.aggregation;

  @override
  int get hashCode =>
      inputs.hashCode ^
      fullPanDeg.hashCode ^
      centerBehavior.hashCode ^
      aggregation.hashCode;

  @override
  String toString() =>
      'StereoBalanceParameter(inputs: $inputs, fullPanDeg: $fullPanDeg, centerBehavior: $centerBehavior, aggregation: $aggregation)';
}

// =============================================================================
// AmplitudeParameter
// =============================================================================

/// Amplitude parameter configuration for audio.
class AmplitudeParameter {
  final List<AxisInput> inputs;
  final double base;
  final double saturationDeg;
  final AggregationType aggregation;
  final CurveType curve;

  const AmplitudeParameter({
    this.inputs = const [],
    this.base = 0.0,
    this.saturationDeg = 10.0,
    this.aggregation = AggregationType.euclidean,
    this.curve = CurveType.sqrt,
  });

  /// Default amplitude configuration with pitch and roll inputs.
  factory AmplitudeParameter.defaults() {
    return const AmplitudeParameter(
      inputs: [
        AxisInput(axis: AxisType.pitch),
        AxisInput(axis: AxisType.roll),
      ],
      base: 0.0,
      saturationDeg: 10.0,
      aggregation: AggregationType.euclidean,
      curve: CurveType.sqrt,
    );
  }

  Map<String, dynamic> toJson() {
    final json = <String, dynamic>{};
    if (inputs.isNotEmpty) {
      json['inputs'] = inputs.map((i) => i.toJson()).toList();
    }
    if (base != 0.0) {
      json['base'] = base;
    }
    json['saturation_deg'] = saturationDeg;
    if (aggregation != AggregationType.euclidean) {
      json['aggregation'] = aggregation.toJsonString();
    }
    if (curve != CurveType.sqrt) {
      json['curve'] = curve.toJsonString();
    }
    return json;
  }

  factory AmplitudeParameter.fromJson(Map<String, dynamic> json) {
    return AmplitudeParameter(
      inputs: (json['inputs'] as List?)
              ?.map((i) => AxisInput.fromJson(i as Map<String, dynamic>))
              .toList() ??
          [],
      base: (json['base'] as num?)?.toDouble() ?? 0.0,
      saturationDeg: (json['saturation_deg'] as num?)?.toDouble() ?? 10.0,
      aggregation:
          AggregationType.fromJsonString(json['aggregation'] as String?),
      curve: CurveType.fromJsonString(json['curve'] as String?),
    );
  }

  AmplitudeParameter copyWith({
    List<AxisInput>? inputs,
    double? base,
    double? saturationDeg,
    AggregationType? aggregation,
    CurveType? curve,
  }) {
    return AmplitudeParameter(
      inputs: inputs ?? this.inputs,
      base: base ?? this.base,
      saturationDeg: saturationDeg ?? this.saturationDeg,
      aggregation: aggregation ?? this.aggregation,
      curve: curve ?? this.curve,
    );
  }

  @override
  bool operator ==(Object other) =>
      identical(this, other) ||
      other is AmplitudeParameter &&
          runtimeType == other.runtimeType &&
          _listEquals(inputs, other.inputs) &&
          base == other.base &&
          saturationDeg == other.saturationDeg &&
          aggregation == other.aggregation &&
          curve == other.curve;

  @override
  int get hashCode =>
      inputs.hashCode ^
      base.hashCode ^
      saturationDeg.hashCode ^
      aggregation.hashCode ^
      curve.hashCode;

  @override
  String toString() =>
      'AmplitudeParameter(inputs: $inputs, base: $base, saturationDeg: $saturationDeg, aggregation: $aggregation, curve: $curve)';
}

// =============================================================================
// TimbreParameter
// =============================================================================

/// Timbre parameter configuration for front/back audio perception.
///
/// Controls harmonic content modulation:
/// - Positive aggregated values → front (bright, high harmonics)
/// - Zero → neutral (pure sine wave)
/// - Negative aggregated values → back (dark, sub-harmonics)
class TimbreParameter {
  final List<AxisInput> inputs;
  final double frontSaturationDeg;
  final double backSaturationDeg;
  final CurveType curve;
  final AggregationType aggregation;

  const TimbreParameter({
    this.inputs = const [],
    this.frontSaturationDeg = 15.0,
    this.backSaturationDeg = 15.0,
    this.curve = CurveType.linear,
    this.aggregation = AggregationType.sum,
  });

  /// Returns true if timbre is enabled (has inputs configured).
  bool get isEnabled => inputs.isNotEmpty;

  /// Default timbre configuration with pitch input.
  factory TimbreParameter.defaults() {
    return const TimbreParameter(
      inputs: [AxisInput(axis: AxisType.pitch)],
      frontSaturationDeg: 15.0,
      backSaturationDeg: 15.0,
      curve: CurveType.linear,
      aggregation: AggregationType.sum,
    );
  }

  Map<String, dynamic> toJson() {
    final json = <String, dynamic>{};
    if (inputs.isNotEmpty) {
      json['inputs'] = inputs.map((i) => i.toJson()).toList();
    }
    json['front_saturation_deg'] = frontSaturationDeg;
    json['back_saturation_deg'] = backSaturationDeg;
    if (curve != CurveType.linear) {
      json['curve'] = curve.toJsonString();
    }
    if (aggregation != AggregationType.sum) {
      json['aggregation'] = aggregation.toJsonString();
    }
    return json;
  }

  factory TimbreParameter.fromJson(Map<String, dynamic> json) {
    return TimbreParameter(
      inputs: (json['inputs'] as List?)
              ?.map((i) => AxisInput.fromJson(i as Map<String, dynamic>))
              .toList() ??
          [],
      frontSaturationDeg:
          (json['front_saturation_deg'] as num?)?.toDouble() ?? 15.0,
      backSaturationDeg:
          (json['back_saturation_deg'] as num?)?.toDouble() ?? 15.0,
      curve: CurveType.fromJsonString(json['curve'] as String?),
      aggregation:
          AggregationType.fromJsonString(json['aggregation'] as String?),
    );
  }

  TimbreParameter copyWith({
    List<AxisInput>? inputs,
    double? frontSaturationDeg,
    double? backSaturationDeg,
    CurveType? curve,
    AggregationType? aggregation,
  }) {
    return TimbreParameter(
      inputs: inputs ?? this.inputs,
      frontSaturationDeg: frontSaturationDeg ?? this.frontSaturationDeg,
      backSaturationDeg: backSaturationDeg ?? this.backSaturationDeg,
      curve: curve ?? this.curve,
      aggregation: aggregation ?? this.aggregation,
    );
  }

  @override
  bool operator ==(Object other) =>
      identical(this, other) ||
      other is TimbreParameter &&
          runtimeType == other.runtimeType &&
          _listEquals(inputs, other.inputs) &&
          frontSaturationDeg == other.frontSaturationDeg &&
          backSaturationDeg == other.backSaturationDeg &&
          curve == other.curve &&
          aggregation == other.aggregation;

  @override
  int get hashCode =>
      inputs.hashCode ^
      frontSaturationDeg.hashCode ^
      backSaturationDeg.hashCode ^
      curve.hashCode ^
      aggregation.hashCode;

  @override
  String toString() =>
      'TimbreParameter(inputs: $inputs, frontSaturationDeg: $frontSaturationDeg, backSaturationDeg: $backSaturationDeg, curve: $curve, aggregation: $aggregation)';
}

// =============================================================================
// PulseParameter
// =============================================================================

/// Pulse parameter configuration for pulsed amplitude modulation.
///
/// Controls pulsing rate based on deviation from center:
/// - At 0° → continuous tone (no pulsing)
/// - As deviation increases → pulse frequency increases
/// - At saturation_deg → maximum pulse frequency
class PulseParameter {
  final List<AxisInput> inputs;
  final double minFrequencyHz;
  final double maxFrequencyHz;
  final double saturationDeg;
  final double dutyCycle;
  final CurveType curve;
  final AggregationType aggregation;

  const PulseParameter({
    this.inputs = const [],
    this.minFrequencyHz = 4.0,
    this.maxFrequencyHz = 8.0,
    this.saturationDeg = 15.0,
    this.dutyCycle = 0.7,
    this.curve = CurveType.linear,
    this.aggregation = AggregationType.euclidean,
  });

  /// Returns true if pulse is enabled (has inputs configured).
  bool get isEnabled => inputs.isNotEmpty;

  /// Default pulse configuration with pitch and roll inputs.
  factory PulseParameter.defaults() {
    return const PulseParameter(
      inputs: [
        AxisInput(axis: AxisType.pitch),
        AxisInput(axis: AxisType.roll),
      ],
      minFrequencyHz: 4.0,
      maxFrequencyHz: 8.0,
      saturationDeg: 15.0,
      dutyCycle: 0.7,
      curve: CurveType.linear,
      aggregation: AggregationType.euclidean,
    );
  }

  Map<String, dynamic> toJson() {
    final json = <String, dynamic>{};
    if (inputs.isNotEmpty) {
      json['inputs'] = inputs.map((i) => i.toJson()).toList();
    }
    json['min_frequency_hz'] = minFrequencyHz;
    json['max_frequency_hz'] = maxFrequencyHz;
    json['saturation_deg'] = saturationDeg;
    if (dutyCycle != 0.7) {
      json['duty_cycle'] = dutyCycle;
    }
    if (curve != CurveType.linear) {
      json['curve'] = curve.toJsonString();
    }
    if (aggregation != AggregationType.euclidean) {
      json['aggregation'] = aggregation.toJsonString();
    }
    return json;
  }

  factory PulseParameter.fromJson(Map<String, dynamic> json) {
    return PulseParameter(
      inputs: (json['inputs'] as List?)
              ?.map((i) => AxisInput.fromJson(i as Map<String, dynamic>))
              .toList() ??
          [],
      minFrequencyHz: (json['min_frequency_hz'] as num?)?.toDouble() ?? 4.0,
      maxFrequencyHz: (json['max_frequency_hz'] as num?)?.toDouble() ?? 8.0,
      saturationDeg: (json['saturation_deg'] as num?)?.toDouble() ?? 15.0,
      dutyCycle: (json['duty_cycle'] as num?)?.toDouble() ?? 0.7,
      curve: CurveType.fromJsonString(json['curve'] as String?),
      aggregation:
          AggregationType.fromJsonString(json['aggregation'] as String?),
    );
  }

  PulseParameter copyWith({
    List<AxisInput>? inputs,
    double? minFrequencyHz,
    double? maxFrequencyHz,
    double? saturationDeg,
    double? dutyCycle,
    CurveType? curve,
    AggregationType? aggregation,
  }) {
    return PulseParameter(
      inputs: inputs ?? this.inputs,
      minFrequencyHz: minFrequencyHz ?? this.minFrequencyHz,
      maxFrequencyHz: maxFrequencyHz ?? this.maxFrequencyHz,
      saturationDeg: saturationDeg ?? this.saturationDeg,
      dutyCycle: dutyCycle ?? this.dutyCycle,
      curve: curve ?? this.curve,
      aggregation: aggregation ?? this.aggregation,
    );
  }

  @override
  bool operator ==(Object other) =>
      identical(this, other) ||
      other is PulseParameter &&
          runtimeType == other.runtimeType &&
          _listEquals(inputs, other.inputs) &&
          minFrequencyHz == other.minFrequencyHz &&
          maxFrequencyHz == other.maxFrequencyHz &&
          saturationDeg == other.saturationDeg &&
          dutyCycle == other.dutyCycle &&
          curve == other.curve &&
          aggregation == other.aggregation;

  @override
  int get hashCode =>
      inputs.hashCode ^
      minFrequencyHz.hashCode ^
      maxFrequencyHz.hashCode ^
      saturationDeg.hashCode ^
      dutyCycle.hashCode ^
      curve.hashCode ^
      aggregation.hashCode;

  @override
  String toString() =>
      'PulseParameter(inputs: $inputs, minFrequencyHz: $minFrequencyHz, maxFrequencyHz: $maxFrequencyHz, saturationDeg: $saturationDeg, dutyCycle: $dutyCycle, curve: $curve, aggregation: $aggregation)';
}

// =============================================================================
// AudioConfig
// =============================================================================

/// Main audio configuration class matching device-config.md schema.
class AudioConfig {
  final double gain;
  final double smoothingMs;
  final FrequencyParameter? frequency;
  final StereoBalanceParameter? stereoBalance;
  final AmplitudeParameter? amplitude;
  final TimbreParameter? timbre;
  final PulseParameter? pulse;

  const AudioConfig({
    this.gain = 1.0,
    this.smoothingMs = 0.33,
    this.frequency,
    this.stereoBalance,
    this.amplitude,
    this.timbre,
    this.pulse,
  });

  /// Creates a default audio configuration with standard settings.
  factory AudioConfig.defaults() {
    return AudioConfig(
      gain: 1.0,
      smoothingMs: 0.33,
      frequency: FrequencyParameter.defaults(),
      stereoBalance: StereoBalanceParameter.defaults(),
      amplitude: AmplitudeParameter.defaults(),
    );
  }

  Map<String, dynamic> toJson() {
    final json = <String, dynamic>{
      'gain': gain,
    };
    if (smoothingMs != 0.33) {
      json['smoothing_ms'] = smoothingMs;
    }
    if (frequency != null) {
      json['frequency'] = frequency!.toJson();
    }
    if (stereoBalance != null) {
      json['stereo_balance'] = stereoBalance!.toJson();
    }
    if (amplitude != null) {
      json['amplitude'] = amplitude!.toJson();
    }
    if (timbre != null) {
      json['timbre'] = timbre!.toJson();
    }
    if (pulse != null) {
      json['pulse'] = pulse!.toJson();
    }
    return json;
  }

  factory AudioConfig.fromJson(Map<String, dynamic> json) {
    return AudioConfig(
      gain: (json['gain'] as num?)?.toDouble() ?? 1.0,
      smoothingMs: (json['smoothing_ms'] as num?)?.toDouble() ?? 0.33,
      frequency: json['frequency'] != null
          ? FrequencyParameter.fromJson(
              json['frequency'] as Map<String, dynamic>)
          : null,
      stereoBalance: json['stereo_balance'] != null
          ? StereoBalanceParameter.fromJson(
              json['stereo_balance'] as Map<String, dynamic>)
          : null,
      amplitude: json['amplitude'] != null
          ? AmplitudeParameter.fromJson(
              json['amplitude'] as Map<String, dynamic>)
          : null,
      timbre: json['timbre'] != null
          ? TimbreParameter.fromJson(json['timbre'] as Map<String, dynamic>)
          : null,
      pulse: json['pulse'] != null
          ? PulseParameter.fromJson(json['pulse'] as Map<String, dynamic>)
          : null,
    );
  }

  AudioConfig copyWith({
    double? gain,
    double? smoothingMs,
    FrequencyParameter? frequency,
    StereoBalanceParameter? stereoBalance,
    AmplitudeParameter? amplitude,
    TimbreParameter? timbre,
    PulseParameter? pulse,
  }) {
    return AudioConfig(
      gain: gain ?? this.gain,
      smoothingMs: smoothingMs ?? this.smoothingMs,
      frequency: frequency ?? this.frequency,
      stereoBalance: stereoBalance ?? this.stereoBalance,
      amplitude: amplitude ?? this.amplitude,
      timbre: timbre ?? this.timbre,
      pulse: pulse ?? this.pulse,
    );
  }

  @override
  bool operator ==(Object other) =>
      identical(this, other) ||
      other is AudioConfig &&
          runtimeType == other.runtimeType &&
          gain == other.gain &&
          smoothingMs == other.smoothingMs &&
          frequency == other.frequency &&
          stereoBalance == other.stereoBalance &&
          amplitude == other.amplitude &&
          timbre == other.timbre &&
          pulse == other.pulse;

  @override
  int get hashCode =>
      gain.hashCode ^
      smoothingMs.hashCode ^
      frequency.hashCode ^
      stereoBalance.hashCode ^
      amplitude.hashCode ^
      timbre.hashCode ^
      pulse.hashCode;

  @override
  String toString() =>
      'AudioConfig(gain: $gain, smoothingMs: $smoothingMs, frequency: $frequency, stereoBalance: $stereoBalance, amplitude: $amplitude, timbre: $timbre, pulse: $pulse)';
}

// =============================================================================
// Helper Functions
// =============================================================================

/// Helper function to compare lists for equality.
bool _listEquals<T>(List<T>? a, List<T>? b) {
  if (a == null) return b == null;
  if (b == null || a.length != b.length) return false;
  for (int i = 0; i < a.length; i++) {
    if (a[i] != b[i]) return false;
  }
  return true;
}
