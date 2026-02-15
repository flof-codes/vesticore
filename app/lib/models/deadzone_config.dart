// Deadzone configuration models matching the firmware structure
//
// This file contains Dart models that correspond to the C++ structures
// in the device firmware for deadzone configuration.
// See docs/device-interface/device-config-reference.md for the complete schema.

import 'dart:convert';

/// Deadzone mode enumeration matching firmware DeadzoneMode
enum DeadzoneMode {
  /// Fixed deadzone value with optional transition
  static('static'),

  /// Auto-adaptive deadzone based on movement variance
  adaptive('adaptive');

  const DeadzoneMode(this.value);
  final String value;

  static DeadzoneMode fromString(String value) {
    switch (value.toLowerCase()) {
      case 'static':
        return DeadzoneMode.static;
      case 'adaptive':
        return DeadzoneMode.adaptive;
      default:
        throw ArgumentError('Invalid DeadzoneMode: $value');
    }
  }

  @override
  String toString() => value;
}

/// Variance tracking mode for adaptive deadzone
enum DeadzoneVarianceTracking {
  /// Track movement variance across entire exercise
  perExercise('per_exercise'),

  /// Track movement variance per segment (default)
  perSegment('per_segment'),

  /// Track movement variance separately for each metronome phase
  perMetronomePhase('per_metronome_phase');

  const DeadzoneVarianceTracking(this.value);
  final String value;

  static DeadzoneVarianceTracking fromString(String value) {
    switch (value.toLowerCase()) {
      case 'per_exercise':
        return DeadzoneVarianceTracking.perExercise;
      case 'per_segment':
        return DeadzoneVarianceTracking.perSegment;
      case 'per_metronome_phase':
        return DeadzoneVarianceTracking.perMetronomePhase;
      default:
        throw ArgumentError('Invalid DeadzoneVarianceTracking: $value');
    }
  }

  @override
  String toString() => value;
}

/// Deadzone shape types matching firmware DeadzoneConfig::Shape
enum DeadzoneShape {
  /// Independent axis thresholds (3D box)
  rect('rect'),

  /// Elliptical boundary with different pitch/roll radii (3D ellipsoid)
  ellipse('ellipse');

  const DeadzoneShape(this.value);
  final String value;

  static DeadzoneShape fromString(String value) {
    switch (value.toLowerCase()) {
      case 'rect':
        return DeadzoneShape.rect;
      case 'ellipse':
        return DeadzoneShape.ellipse;
      default:
        throw ArgumentError('Invalid DeadzoneShape: $value');
    }
  }

  @override
  String toString() => value;
}

/// Value with optional transition from init to target
class TransitionValue {
  /// Initial value
  final double init;

  /// Target value (defaults to init if not specified)
  final double? target;

  const TransitionValue({required this.init, this.target});

  /// Target value or init if not specified
  double get effectiveTarget => target ?? init;

  /// Whether this has a transition (init != target)
  bool get hasTransition => target != null && target != init;

  factory TransitionValue.fromJson(Map<String, dynamic> json) {
    return TransitionValue(
      init: (json['init'] as num).toDouble(),
      target: (json['target'] as num?)?.toDouble(),
    );
  }

  Map<String, dynamic> toJson() {
    if (target != null && target != init) {
      return {'init': init, 'target': target};
    }
    return {'init': init};
  }

  @override
  bool operator ==(Object other) {
    if (identical(this, other)) return true;
    return other is TransitionValue &&
        other.init == init &&
        other.target == target;
  }

  @override
  int get hashCode => Object.hash(init, target);

  @override
  String toString() => 'TransitionValue(init: $init, target: $target)';
}

/// Bounds configuration for adaptive deadzone
class BoundsConfig {
  /// Minimum bound
  final double min;

  /// Maximum bound
  final double max;

  const BoundsConfig({required this.min, required this.max});

  factory BoundsConfig.fromJson(Map<String, dynamic> json) {
    return BoundsConfig(
      min: (json['min'] as num?)?.toDouble() ?? 0.1,
      max: (json['max'] as num?)?.toDouble() ?? 25.0,
    );
  }

  Map<String, dynamic> toJson() => {'min': min, 'max': max};

  @override
  bool operator ==(Object other) {
    if (identical(this, other)) return true;
    return other is BoundsConfig && other.min == min && other.max == max;
  }

  @override
  int get hashCode => Object.hash(min, max);

  @override
  String toString() => 'BoundsConfig(min: $min, max: $max)';
}

/// Static deadzone configuration
class StaticDeadzoneConfig {
  /// Deadzone size in degrees with optional transition
  final TransitionValue sizeDeg;

  const StaticDeadzoneConfig({required this.sizeDeg});

  factory StaticDeadzoneConfig.fromJson(Map<String, dynamic> json) {
    return StaticDeadzoneConfig(
      sizeDeg: TransitionValue.fromJson(json['size_deg'] as Map<String, dynamic>),
    );
  }

  Map<String, dynamic> toJson() => {'size_deg': sizeDeg.toJson()};

  @override
  bool operator ==(Object other) {
    if (identical(this, other)) return true;
    return other is StaticDeadzoneConfig && other.sizeDeg == sizeDeg;
  }

  @override
  int get hashCode => sizeDeg.hashCode;

  @override
  String toString() => 'StaticDeadzoneConfig(sizeDeg: $sizeDeg)';
}

/// Adaptive deadzone configuration
class AdaptiveDeadzoneConfig {
  /// Initial deadzone size in degrees
  final double initSizeDeg;

  /// SD multiplier with optional transition
  final TransitionValue sdFactor;

  /// EMA time constant in ms with optional transition
  final TransitionValue emaTcMs;

  /// Size bounds in degrees
  final BoundsConfig sizeBoundsDeg;

  const AdaptiveDeadzoneConfig({
    required this.initSizeDeg,
    required this.sdFactor,
    required this.emaTcMs,
    required this.sizeBoundsDeg,
  });

  factory AdaptiveDeadzoneConfig.fromJson(Map<String, dynamic> json) {
    return AdaptiveDeadzoneConfig(
      initSizeDeg: (json['init_size_deg'] as num).toDouble(),
      sdFactor: TransitionValue.fromJson(json['sd_factor'] as Map<String, dynamic>),
      emaTcMs: TransitionValue.fromJson(json['ema_tc_ms'] as Map<String, dynamic>),
      sizeBoundsDeg: BoundsConfig.fromJson(json['size_bounds_deg'] as Map<String, dynamic>),
    );
  }

  Map<String, dynamic> toJson() => {
    'init_size_deg': initSizeDeg,
    'sd_factor': sdFactor.toJson(),
    'ema_tc_ms': emaTcMs.toJson(),
    'size_bounds_deg': sizeBoundsDeg.toJson(),
  };

  @override
  bool operator ==(Object other) {
    if (identical(this, other)) return true;
    return other is AdaptiveDeadzoneConfig &&
        other.initSizeDeg == initSizeDeg &&
        other.sdFactor == sdFactor &&
        other.emaTcMs == emaTcMs &&
        other.sizeBoundsDeg == sizeBoundsDeg;
  }

  @override
  int get hashCode => Object.hash(initSizeDeg, sdFactor, emaTcMs, sizeBoundsDeg);

  @override
  String toString() => 'AdaptiveDeadzoneConfig(initSizeDeg: $initSizeDeg, '
      'sdFactor: $sdFactor, emaTcMs: $emaTcMs, sizeBoundsDeg: $sizeBoundsDeg)';
}

/// Configuration for a single axis deadzone behavior
class DeadzoneAxisConfig {
  /// Mode for this axis (static or adaptive)
  final DeadzoneMode mode;

  /// Transition duration in milliseconds
  final int transitionMs;

  /// Static mode configuration (when mode == static)
  final StaticDeadzoneConfig? staticConfig;

  /// Adaptive mode configuration (when mode == adaptive)
  final AdaptiveDeadzoneConfig? adaptiveConfig;

  const DeadzoneAxisConfig({
    required this.mode,
    this.transitionMs = 0,
    this.staticConfig,
    this.adaptiveConfig,
  });

  /// Constructor for static mode
  DeadzoneAxisConfig.static({
    required double initSizeDeg,
    double? targetSizeDeg,
    this.transitionMs = 0,
  }) : mode = DeadzoneMode.static,
       staticConfig = StaticDeadzoneConfig(
         sizeDeg: TransitionValue(init: initSizeDeg, target: targetSizeDeg),
       ),
       adaptiveConfig = null;

  /// Constructor for adaptive mode
  DeadzoneAxisConfig.adaptive({
    required double initSizeDeg,
    double sdFactorInit = 1.0,
    double? sdFactorTarget,
    double emaTcMsInit = 5000,
    double? emaTcMsTarget,
    double sizeBoundsMin = 0.1,
    double sizeBoundsMax = 25.0,
    this.transitionMs = 0,
  }) : mode = DeadzoneMode.adaptive,
       staticConfig = null,
       adaptiveConfig = AdaptiveDeadzoneConfig(
         initSizeDeg: initSizeDeg,
         sdFactor: TransitionValue(init: sdFactorInit, target: sdFactorTarget),
         emaTcMs: TransitionValue(init: emaTcMsInit, target: emaTcMsTarget),
         sizeBoundsDeg: BoundsConfig(min: sizeBoundsMin, max: sizeBoundsMax),
       );

  factory DeadzoneAxisConfig.fromJson(Map<String, dynamic> json) {
    final mode = DeadzoneMode.fromString(json['mode'] ?? 'adaptive');
    return DeadzoneAxisConfig(
      mode: mode,
      transitionMs: (json['transition_ms'] as int?) ?? 0,
      staticConfig: json['static'] != null
          ? StaticDeadzoneConfig.fromJson(json['static'] as Map<String, dynamic>)
          : null,
      adaptiveConfig: json['adaptive'] != null
          ? AdaptiveDeadzoneConfig.fromJson(json['adaptive'] as Map<String, dynamic>)
          : null,
    );
  }

  Map<String, dynamic> toJson() {
    final json = <String, dynamic>{
      'mode': mode.value,
      'transition_ms': transitionMs,
    };

    if (mode == DeadzoneMode.static && staticConfig != null) {
      json['static'] = staticConfig!.toJson();
    } else if (mode == DeadzoneMode.adaptive && adaptiveConfig != null) {
      json['adaptive'] = adaptiveConfig!.toJson();
    }

    return json;
  }

  /// Get the initial size in degrees for this axis
  double get initialSizeDeg {
    if (mode == DeadzoneMode.static && staticConfig != null) {
      return staticConfig!.sizeDeg.init;
    } else if (mode == DeadzoneMode.adaptive && adaptiveConfig != null) {
      return adaptiveConfig!.initSizeDeg;
    }
    return 4.0; // Default
  }

  /// Get the target size in degrees (for static mode with transition)
  double get targetSizeDeg {
    if (mode == DeadzoneMode.static && staticConfig != null) {
      return staticConfig!.sizeDeg.effectiveTarget;
    }
    return initialSizeDeg;
  }

  /// Validate configuration values
  bool isValid() {
    if (transitionMs < 0 || transitionMs > 60000) return false;

    if (mode == DeadzoneMode.static) {
      if (staticConfig == null) return false;
      final size = staticConfig!.sizeDeg;
      if (size.init < 0.1 || size.init > 25.0) return false;
      if (size.target != null && (size.target! < 0.1 || size.target! > 25.0)) {
        return false;
      }
    } else {
      if (adaptiveConfig == null) return false;
      final config = adaptiveConfig!;
      if (config.initSizeDeg < 0.1 || config.initSizeDeg > 25.0) return false;
      if (config.sdFactor.init < 0.3 || config.sdFactor.init > 5.0) return false;
      if (config.emaTcMs.init < 10 || config.emaTcMs.init > 60000) return false;
      if (config.sizeBoundsDeg.min < 0.1 || config.sizeBoundsDeg.max > 25.0) {
        return false;
      }
    }

    return true;
  }

  DeadzoneAxisConfig copyWith({
    DeadzoneMode? mode,
    int? transitionMs,
    StaticDeadzoneConfig? staticConfig,
    AdaptiveDeadzoneConfig? adaptiveConfig,
  }) {
    return DeadzoneAxisConfig(
      mode: mode ?? this.mode,
      transitionMs: transitionMs ?? this.transitionMs,
      staticConfig: staticConfig ?? this.staticConfig,
      adaptiveConfig: adaptiveConfig ?? this.adaptiveConfig,
    );
  }

  @override
  bool operator ==(Object other) {
    if (identical(this, other)) return true;
    return other is DeadzoneAxisConfig &&
        other.mode == mode &&
        other.transitionMs == transitionMs &&
        other.staticConfig == staticConfig &&
        other.adaptiveConfig == adaptiveConfig;
  }

  @override
  int get hashCode => Object.hash(mode, transitionMs, staticConfig, adaptiveConfig);

  @override
  String toString() => 'DeadzoneAxisConfig(mode: $mode, transitionMs: $transitionMs, '
      'staticConfig: $staticConfig, adaptiveConfig: $adaptiveConfig)';
}

/// Axis type enum for deadzone configuration
enum DeadzoneAxis {
  pitch('pitch'),
  roll('roll'),
  yaw('yaw');

  const DeadzoneAxis(this.value);
  final String value;

  static DeadzoneAxis fromString(String value) {
    switch (value.toLowerCase()) {
      case 'pitch':
        return DeadzoneAxis.pitch;
      case 'roll':
        return DeadzoneAxis.roll;
      case 'yaw':
        return DeadzoneAxis.yaw;
      default:
        throw ArgumentError('Invalid DeadzoneAxis: $value');
    }
  }

  @override
  String toString() => value;
}

/// Shared axis configuration with apply_to list
class SharedAxisConfig {
  /// Which axes this config applies to (empty = all axes)
  final List<DeadzoneAxis> applyTo;

  /// The axis configuration to apply
  final DeadzoneAxisConfig config;

  const SharedAxisConfig({
    required this.applyTo,
    required this.config,
  });

  /// Check if this shared config applies to a specific axis
  bool appliesTo(DeadzoneAxis axis) {
    return applyTo.isEmpty || applyTo.contains(axis);
  }

  factory SharedAxisConfig.fromJson(Map<String, dynamic> json) {
    final applyToList = json['apply_to'] as List<dynamic>?;
    final applyTo = applyToList != null
        ? applyToList.map((e) => DeadzoneAxis.fromString(e as String)).toList()
        : <DeadzoneAxis>[];

    return SharedAxisConfig(
      applyTo: applyTo,
      config: DeadzoneAxisConfig.fromJson(json),
    );
  }

  Map<String, dynamic> toJson() {
    final json = config.toJson();
    if (applyTo.isNotEmpty) {
      json['apply_to'] = applyTo.map((a) => a.value).toList();
    }
    return json;
  }

  @override
  bool operator ==(Object other) {
    if (identical(this, other)) return true;
    if (other is! SharedAxisConfig) return false;
    if (applyTo.length != other.applyTo.length) return false;
    for (var i = 0; i < applyTo.length; i++) {
      if (applyTo[i] != other.applyTo[i]) return false;
    }
    return config == other.config;
  }

  @override
  int get hashCode => Object.hash(Object.hashAll(applyTo), config);

  @override
  String toString() => 'SharedAxisConfig(applyTo: $applyTo, config: $config)';
}

/// Complete deadzone configuration with shape and per-axis settings
/// Uses the "shared + explicit axes" pattern:
/// - shared: default config with optional apply_to list
/// - pitch/roll/yaw: explicit overrides for specific axes
class DeadzoneConfig {
  /// Deadzone boundary shape
  final DeadzoneShape shape;

  /// Variance tracking mode
  final DeadzoneVarianceTracking varianceTracking;

  /// Shared configuration (applies to axes in apply_to list, or all if empty)
  final SharedAxisConfig? shared;

  /// Pitch axis configuration (explicit override)
  final DeadzoneAxisConfig? pitch;

  /// Roll axis configuration (explicit override)
  final DeadzoneAxisConfig? roll;

  /// Yaw axis configuration (explicit override)
  final DeadzoneAxisConfig? yaw;

  /// Whether pitch axis is enabled
  final bool pitchEnabled;

  /// Whether roll axis is enabled
  final bool rollEnabled;

  /// Whether yaw axis is enabled
  final bool yawEnabled;

  const DeadzoneConfig({
    this.shape = DeadzoneShape.rect,
    this.varianceTracking = DeadzoneVarianceTracking.perSegment,
    this.shared,
    this.pitch,
    this.roll,
    this.yaw,
    this.pitchEnabled = true,
    this.rollEnabled = true,
    this.yawEnabled = false,
  });

  /// Constructor using shared config for all axes
  DeadzoneConfig.shared({
    required DeadzoneAxisConfig config,
    List<DeadzoneAxis>? applyTo,
    this.shape = DeadzoneShape.rect,
    this.varianceTracking = DeadzoneVarianceTracking.perSegment,
  }) : shared = SharedAxisConfig(
         applyTo: applyTo ?? [],
         config: config,
       ),
       pitch = null,
       roll = null,
       yaw = null,
       pitchEnabled = applyTo == null || applyTo.isEmpty || applyTo.contains(DeadzoneAxis.pitch),
       rollEnabled = applyTo == null || applyTo.isEmpty || applyTo.contains(DeadzoneAxis.roll),
       yawEnabled = applyTo == null || applyTo.isEmpty || applyTo.contains(DeadzoneAxis.yaw);

  /// Constructor for pitch and roll only (most common use case)
  DeadzoneConfig.pitchRoll({
    required DeadzoneAxisConfig config,
    this.shape = DeadzoneShape.rect,
    this.varianceTracking = DeadzoneVarianceTracking.perSegment,
  }) : shared = SharedAxisConfig(
         applyTo: [DeadzoneAxis.pitch, DeadzoneAxis.roll],
         config: config,
       ),
       pitch = null,
       roll = null,
       yaw = null,
       pitchEnabled = true,
       rollEnabled = true,
       yawEnabled = false;

  /// Constructor with explicit per-axis configs
  DeadzoneConfig.explicit({
    this.pitch,
    this.roll,
    this.yaw,
    this.shape = DeadzoneShape.rect,
    this.varianceTracking = DeadzoneVarianceTracking.perSegment,
  }) : shared = null,
       pitchEnabled = pitch != null,
       rollEnabled = roll != null,
       yawEnabled = yaw != null;

  /// Get the effective config for an axis (explicit > shared > null)
  DeadzoneAxisConfig? getEffectiveConfig(DeadzoneAxis axis) {
    switch (axis) {
      case DeadzoneAxis.pitch:
        if (pitch != null) return pitch;
        if (shared != null && shared!.appliesTo(axis)) return shared!.config;
        return null;
      case DeadzoneAxis.roll:
        if (roll != null) return roll;
        if (shared != null && shared!.appliesTo(axis)) return shared!.config;
        return null;
      case DeadzoneAxis.yaw:
        if (yaw != null) return yaw;
        if (shared != null && shared!.appliesTo(axis)) return shared!.config;
        return null;
    }
  }

  /// Check if an axis is enabled
  bool isAxisEnabled(DeadzoneAxis axis) {
    switch (axis) {
      case DeadzoneAxis.pitch:
        return pitchEnabled;
      case DeadzoneAxis.roll:
        return rollEnabled;
      case DeadzoneAxis.yaw:
        return yawEnabled;
    }
  }

  /// Get effective pitch config (for backward compatibility)
  DeadzoneAxisConfig? get effectivePitch => getEffectiveConfig(DeadzoneAxis.pitch);

  /// Get effective roll config (for backward compatibility)
  DeadzoneAxisConfig? get effectiveRoll => getEffectiveConfig(DeadzoneAxis.roll);

  /// Get effective yaw config
  DeadzoneAxisConfig? get effectiveYaw => getEffectiveConfig(DeadzoneAxis.yaw);

  factory DeadzoneConfig.fromJson(Map<String, dynamic> json) {
    final sharedJson = json['shared'] as Map<String, dynamic>?;
    final pitchJson = json['pitch'] as Map<String, dynamic>?;
    final rollJson = json['roll'] as Map<String, dynamic>?;
    final yawJson = json['yaw'] as Map<String, dynamic>?;

    SharedAxisConfig? shared;
    if (sharedJson != null) {
      shared = SharedAxisConfig.fromJson(sharedJson);
    }

    // Determine enabled state for each axis
    // Resolution: explicit > shared (if in apply_to) > disabled
    bool pitchEnabled = false;
    bool rollEnabled = false;
    bool yawEnabled = false;

    if (pitchJson != null) {
      pitchEnabled = true;
    } else if (shared != null && shared.appliesTo(DeadzoneAxis.pitch)) {
      pitchEnabled = true;
    }

    if (rollJson != null) {
      rollEnabled = true;
    } else if (shared != null && shared.appliesTo(DeadzoneAxis.roll)) {
      rollEnabled = true;
    }

    if (yawJson != null) {
      yawEnabled = true;
    } else if (shared != null && shared.appliesTo(DeadzoneAxis.yaw)) {
      yawEnabled = true;
    }

    return DeadzoneConfig(
      shape: DeadzoneShape.fromString(json['shape'] ?? 'rect'),
      varianceTracking: DeadzoneVarianceTracking.fromString(
        json['variance_tracking'] ?? 'per_segment',
      ),
      shared: shared,
      pitch: pitchJson != null ? DeadzoneAxisConfig.fromJson(pitchJson) : null,
      roll: rollJson != null ? DeadzoneAxisConfig.fromJson(rollJson) : null,
      yaw: yawJson != null ? DeadzoneAxisConfig.fromJson(yawJson) : null,
      pitchEnabled: pitchEnabled,
      rollEnabled: rollEnabled,
      yawEnabled: yawEnabled,
    );
  }

  Map<String, dynamic> toJson() {
    final json = <String, dynamic>{
      'shape': shape.value,
      'variance_tracking': varianceTracking.value,
    };

    // Output shared config if present
    if (shared != null) {
      json['shared'] = shared!.toJson();
    }

    // Output explicit axis configs
    if (pitch != null) {
      json['pitch'] = pitch!.toJson();
    }
    if (roll != null) {
      json['roll'] = roll!.toJson();
    }
    if (yaw != null) {
      json['yaw'] = yaw!.toJson();
    }

    return json;
  }

  /// Validate configuration
  bool isValid() {
    // Disabled config is always valid
    if (isDisabled) return true;

    if (shared != null && !shared!.config.isValid()) return false;
    if (pitch != null && !pitch!.isValid()) return false;
    if (roll != null && !roll!.isValid()) return false;
    if (yaw != null && !yaw!.isValid()) return false;

    // At least one axis should be enabled (unless disabled)
    if (!pitchEnabled && !rollEnabled && !yawEnabled) return false;

    return true;
  }

  /// Check if this is a disabled deadzone configuration
  bool get isDisabled => !pitchEnabled && !rollEnabled && !yawEnabled;

  /// Constructor for a disabled deadzone (all axes disabled)
  /// Used when the user wants to completely disable deadzone processing
  const DeadzoneConfig.disabled()
      : shape = DeadzoneShape.rect,
        varianceTracking = DeadzoneVarianceTracking.perSegment,
        shared = null,
        pitch = null,
        roll = null,
        yaw = null,
        pitchEnabled = false,
        rollEnabled = false,
        yawEnabled = false;

  /// Get effective thresholds based on current config
  /// Returns (pitchThreshold, rollThreshold) - yaw not used for 2D visualization
  (double, double) getEffectiveThresholds() {
    final pitchConfig = effectivePitch;
    final rollConfig = effectiveRoll;

    final pitchThreshold = pitchEnabled && pitchConfig != null
        ? pitchConfig.initialSizeDeg
        : double.infinity;
    final rollThreshold = rollEnabled && rollConfig != null
        ? rollConfig.initialSizeDeg
        : double.infinity;

    return (pitchThreshold, rollThreshold);
  }

  /// Check if a point is inside the deadzone
  bool isInside(double pitchDegrees, double rollDegrees) {
    final (pitchThreshold, rollThreshold) = getEffectiveThresholds();

    // Disabled axes have infinite threshold (always inside)
    final effectivePitchThreshold = pitchThreshold.isFinite ? pitchThreshold : double.infinity;
    final effectiveRollThreshold = rollThreshold.isFinite ? rollThreshold : double.infinity;

    if (effectivePitchThreshold == double.infinity && effectiveRollThreshold == double.infinity) {
      return true; // No deadzone, always inside
    }

    switch (shape) {
      case DeadzoneShape.rect:
        final pitchInside = effectivePitchThreshold == double.infinity ||
            pitchDegrees.abs() < effectivePitchThreshold;
        final rollInside = effectiveRollThreshold == double.infinity ||
            rollDegrees.abs() < effectiveRollThreshold;
        return pitchInside && rollInside;

      case DeadzoneShape.ellipse:
        if (effectivePitchThreshold == double.infinity) {
          return rollDegrees.abs() < effectiveRollThreshold;
        }
        if (effectiveRollThreshold == double.infinity) {
          return pitchDegrees.abs() < effectivePitchThreshold;
        }
        final normalized =
            (pitchDegrees * pitchDegrees) / (effectivePitchThreshold * effectivePitchThreshold) +
            (rollDegrees * rollDegrees) / (effectiveRollThreshold * effectiveRollThreshold);
        return normalized < 1.0;
    }
  }

  DeadzoneConfig copyWith({
    DeadzoneShape? shape,
    DeadzoneVarianceTracking? varianceTracking,
    SharedAxisConfig? shared,
    DeadzoneAxisConfig? pitch,
    DeadzoneAxisConfig? roll,
    DeadzoneAxisConfig? yaw,
    bool? pitchEnabled,
    bool? rollEnabled,
    bool? yawEnabled,
  }) {
    return DeadzoneConfig(
      shape: shape ?? this.shape,
      varianceTracking: varianceTracking ?? this.varianceTracking,
      shared: shared ?? this.shared,
      pitch: pitch ?? this.pitch,
      roll: roll ?? this.roll,
      yaw: yaw ?? this.yaw,
      pitchEnabled: pitchEnabled ?? this.pitchEnabled,
      rollEnabled: rollEnabled ?? this.rollEnabled,
      yawEnabled: yawEnabled ?? this.yawEnabled,
    );
  }

  @override
  bool operator ==(Object other) {
    if (identical(this, other)) return true;
    return other is DeadzoneConfig &&
        other.shape == shape &&
        other.varianceTracking == varianceTracking &&
        other.shared == shared &&
        other.pitch == pitch &&
        other.roll == roll &&
        other.yaw == yaw &&
        other.pitchEnabled == pitchEnabled &&
        other.rollEnabled == rollEnabled &&
        other.yawEnabled == yawEnabled;
  }

  @override
  int get hashCode => Object.hash(
    shape,
    varianceTracking,
    shared,
    pitch,
    roll,
    yaw,
    pitchEnabled,
    rollEnabled,
    yawEnabled,
  );

  @override
  String toString() => 'DeadzoneConfig(shape: $shape, '
      'varianceTracking: $varianceTracking, shared: $shared, '
      'pitch: $pitch, roll: $roll, yaw: $yaw, '
      'pitchEnabled: $pitchEnabled, rollEnabled: $rollEnabled, yawEnabled: $yawEnabled)';

  String toJsonString() => jsonEncode(toJson());

  static DeadzoneConfig fromJsonString(String jsonString) {
    return DeadzoneConfig.fromJson(jsonDecode(jsonString) as Map<String, dynamic>);
  }
}
