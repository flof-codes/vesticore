import 'audio_config.dart';
import 'deadzone_config.dart';
import 'exercise.dart';
import 'haptic_config.dart';
import 'home_config.dart';
import 'stance.dart';

/// Type of input widget for a template field
enum FieldType {
  text,
  number,
  dropdown,
  boolean,
}

/// Represents a field that can be made into a template field
class TemplatableField {
  /// Path to the field using dot notation
  /// Examples: 'stance', 'instructions', 'deviceConfig.segments[0].audio.gain'
  final String targetField;

  /// Human-readable label
  final String displayName;

  /// Category for grouping in tree view (e.g., "Exercise", "Segment 1 > Audio")
  final String category;

  /// Type of input widget to use
  final FieldType type;

  /// Available options for dropdown fields
  final List<String>? options;

  /// Function to extract the current value from an exercise
  final String? Function(Exercise) getValue;

  const TemplatableField({
    required this.targetField,
    required this.displayName,
    required this.category,
    required this.type,
    this.options,
    required this.getValue,
  });
}

/// Central registry of all fields that can be templated
class TemplateFieldRegistry {
  /// Get all templatable fields for an exercise based on its current configuration
  static List<TemplatableField> getFieldsForExercise(Exercise exercise) {
    final fields = <TemplatableField>[];

    // Exercise-level fields
    fields.addAll(_getExerciseLevelFields());

    // ExerciseConfig home fields
    fields.addAll(_getHomeConfigFields());

    // Timing configuration fields
    fields.addAll(_getTimingConfigFields());

    // Segment-specific fields
    final segments = exercise.deviceConfig.segments;
    for (var i = 0; i < segments.length; i++) {
      fields.addAll(_getSegmentFields(exercise, i));
    }

    // All-segments wildcard fields (only if multiple segments)
    if (segments.length > 1) {
      fields.addAll(_getAllSegmentsFields(exercise));
    }

    return fields;
  }

  /// Get fields organized by category for tree view
  static Map<String, List<TemplatableField>> getFieldsByCategory(
    Exercise exercise,
  ) {
    final fields = getFieldsForExercise(exercise);
    final byCategory = <String, List<TemplatableField>>{};

    for (final field in fields) {
      byCategory.putIfAbsent(field.category, () => []).add(field);
    }

    return byCategory;
  }

  // ============== Exercise Level Fields ==============

  static List<TemplatableField> _getExerciseLevelFields() {
    return [
      // Stance components
      TemplatableField(
        targetField: 'stance.baseStance',
        displayName: 'Base Stance',
        category: 'Exercise > Stance',
        type: FieldType.dropdown,
        options: BaseStanceType.values.map((e) => e.name).toList(),
        getValue: (e) => e.stance?.baseStance.name,
      ),
      TemplatableField(
        targetField: 'stance.ground',
        displayName: 'Ground Condition',
        category: 'Exercise > Stance',
        type: FieldType.dropdown,
        options: GroundCondition.values.map((e) => e.name).toList(),
        getValue: (e) => e.stance?.ground.name,
      ),
      TemplatableField(
        targetField: 'stance.hands',
        displayName: 'Hands Position',
        category: 'Exercise > Stance',
        type: FieldType.dropdown,
        options: HandsCondition.values.map((e) => e.name).toList(),
        getValue: (e) => e.stance?.hands.name,
      ),
      TemplatableField(
        targetField: 'stance.eyes',
        displayName: 'Eyes Condition',
        category: 'Exercise > Stance',
        type: FieldType.dropdown,
        options: EyesCondition.values.map((e) => e.name).toList(),
        getValue: (e) => e.stance?.eyes.name,
      ),
      TemplatableField(
        targetField: 'instructions',
        displayName: 'Instructions',
        category: 'Exercise',
        type: FieldType.text,
        getValue: (e) => e.instructions,
      ),
      TemplatableField(
        targetField: 'shortInstructions',
        displayName: 'Short Instructions',
        category: 'Exercise',
        type: FieldType.text,
        getValue: (e) => e.shortInstructions,
      ),
      TemplatableField(
        targetField: 'expectedDuration',
        displayName: 'Expected Duration',
        category: 'Exercise',
        type: FieldType.text,
        getValue: (e) => e.expectedDuration,
      ),
    ];
  }

  // ============== Home Configuration Fields ==============

  static List<TemplatableField> _getHomeConfigFields() {
    return [
      TemplatableField(
        targetField: 'deviceConfig.home.homing_contribution_norm',
        displayName: 'Homing Contribution',
        category: 'Home Configuration',
        type: FieldType.number,
        getValue: (e) =>
            e.deviceConfig.homeConfig?.homingContributionNorm.toString(),
      ),
      TemplatableField(
        targetField: 'deviceConfig.home.baseline_contribution_norm',
        displayName: 'Baseline Contribution',
        category: 'Home Configuration',
        type: FieldType.number,
        getValue: (e) =>
            e.deviceConfig.homeConfig?.baselineContributionNorm.toString(),
      ),
      TemplatableField(
        targetField: 'deviceConfig.home.adaptation_mode',
        displayName: 'Adaptation Mode',
        category: 'Home Configuration',
        type: FieldType.dropdown,
        options: ['ema', 'avg'],
        getValue: (e) =>
            e.deviceConfig.homeConfig?.adaptationMode.toJsonString(),
      ),
      TemplatableField(
        targetField: 'deviceConfig.home.ema_tc_ms',
        displayName: 'EMA Time Constant (ms)',
        category: 'Home Configuration',
        type: FieldType.number,
        getValue: (e) => e.deviceConfig.homeConfig?.emaTcMs.toString(),
      ),
    ];
  }

  // ============== Timing Configuration Fields ==============

  static List<TemplatableField> _getTimingConfigFields() {
    return [
      TemplatableField(
        targetField: 'deviceConfig.timing.imu_sampling_hz',
        displayName: 'IMU Sampling (Hz)',
        category: 'Timing Configuration',
        type: FieldType.number,
        getValue: (e) => e.deviceConfig.timing.imuSamplingHz.toString(),
      ),
      TemplatableField(
        targetField: 'deviceConfig.timing.orientation_output_hz',
        displayName: 'Orientation Output (Hz)',
        category: 'Timing Configuration',
        type: FieldType.number,
        getValue: (e) => e.deviceConfig.timing.orientationOutputHz.toString(),
      ),
      TemplatableField(
        targetField: 'deviceConfig.timing.home_max_output_hz',
        displayName: 'Home Max Output (Hz)',
        category: 'Timing Configuration',
        type: FieldType.number,
        getValue: (e) => e.deviceConfig.timing.homeMaxOutputHz.toString(),
      ),
      TemplatableField(
        targetField: 'deviceConfig.timing.home_change_threshold_deg',
        displayName: 'Home Change Threshold (deg)',
        category: 'Timing Configuration',
        type: FieldType.number,
        getValue: (e) =>
            e.deviceConfig.timing.homeChangeThresholdDeg.toString(),
      ),
      TemplatableField(
        targetField: 'deviceConfig.timing.deadzone_max_output_hz',
        displayName: 'Deadzone Max Output (Hz)',
        category: 'Timing Configuration',
        type: FieldType.number,
        getValue: (e) => e.deviceConfig.timing.deadzoneMaxOutputHz.toString(),
      ),
      TemplatableField(
        targetField: 'deviceConfig.timing.deadzone_change_threshold_deg',
        displayName: 'Deadzone Change Threshold (deg)',
        category: 'Timing Configuration',
        type: FieldType.number,
        getValue: (e) =>
            e.deviceConfig.timing.deadzoneChangeThresholdDeg.toString(),
      ),
      TemplatableField(
        targetField: 'deviceConfig.timing.ble_live_frequency_hz',
        displayName: 'BLE Live Frequency (Hz)',
        category: 'Timing Configuration',
        type: FieldType.number,
        getValue: (e) => e.deviceConfig.timing.bleLiveFrequencyHz.toString(),
      ),
    ];
  }

  // ============== Segment Fields ==============

  static List<TemplatableField> _getSegmentFields(Exercise exercise, int i) {
    final segment = exercise.deviceConfig.segments[i];
    final prefix = 'deviceConfig.segments[$i]';
    final cat = 'Segment ${i + 1}';
    final fields = <TemplatableField>[];

    // Basic segment fields
    fields.addAll([
      TemplatableField(
        targetField: '$prefix.max_duration_ms',
        displayName: 'Max Duration (ms)',
        category: cat,
        type: FieldType.number,
        getValue: (e) => _segmentVal(e, i, (s) => s.maxDurationMs.toString()),
      ),
      TemplatableField(
        targetField: '$prefix.latency_ms',
        displayName: 'Latency (ms)',
        category: cat,
        type: FieldType.number,
        getValue: (e) => _segmentVal(e, i, (s) => s.latencyMs.toString()),
      ),
    ]);

    // Audio fields
    if (segment.audioConfig != null) {
      fields.addAll(_getAudioFields(i));
      fields.addAll(_getAudioFrequencyFields(i));
      fields.addAll(_getAudioStereoBalanceFields(i));
      fields.addAll(_getAudioAmplitudeFields(i));
      fields.addAll(_getAudioTimbreFields(i));
      fields.addAll(_getAudioPulseFields(i));
    }

    // Haptic fields
    if (segment.hapticConfig != null) {
      fields.addAll(_getHapticFields(i));
    }

    // Deadzone fields
    if (segment.deadzoneConfig != null) {
      fields.addAll(_getDeadzoneFields(i));
    }

    // Streaming fields
    if (segment.streamingConfig != null) {
      fields.addAll(_getStreamingFields(i));
    }

    // Metronome fields
    if (segment.metronomeConfig != null) {
      fields.addAll(_getMetronomeFields(i));
    }

    // Home movement fields
    if (segment.homeMovementConfig != null) {
      fields.addAll(_getHomeMovementFields(i));
    }

    return fields;
  }

  // ============== Audio Fields ==============

  static List<TemplatableField> _getAudioFields(int i) {
    final prefix = 'deviceConfig.segments[$i].audio';
    final cat = 'Segment ${i + 1} > Audio';
    return [
      TemplatableField(
        targetField: '$prefix.gain',
        displayName: 'Gain',
        category: cat,
        type: FieldType.number,
        getValue: (e) =>
            _segmentVal(e, i, (s) => s.audioConfig?.gain.toString()),
      ),
      TemplatableField(
        targetField: '$prefix.smoothing_ms',
        displayName: 'Smoothing (ms)',
        category: cat,
        type: FieldType.number,
        getValue: (e) =>
            _segmentVal(e, i, (s) => s.audioConfig?.smoothingMs.toString()),
      ),
    ];
  }

  static List<TemplatableField> _getAudioFrequencyFields(int i) {
    final prefix = 'deviceConfig.segments[$i].audio.frequency';
    final cat = 'Segment ${i + 1} > Audio > Frequency';
    return [
      TemplatableField(
        targetField: '$prefix.base_hz',
        displayName: 'Base (Hz)',
        category: cat,
        type: FieldType.number,
        getValue: (e) => _segmentVal(
            e, i, (s) => s.audioConfig?.frequency?.baseHz.toString()),
      ),
      TemplatableField(
        targetField: '$prefix.min_hz',
        displayName: 'Min (Hz)',
        category: cat,
        type: FieldType.number,
        getValue: (e) => _segmentVal(
            e, i, (s) => s.audioConfig?.frequency?.minHz?.toString()),
      ),
      TemplatableField(
        targetField: '$prefix.max_hz',
        displayName: 'Max (Hz)',
        category: cat,
        type: FieldType.number,
        getValue: (e) => _segmentVal(
            e, i, (s) => s.audioConfig?.frequency?.maxHz.toString()),
      ),
      TemplatableField(
        targetField: '$prefix.hz_per_deg',
        displayName: 'Hz per Degree',
        category: cat,
        type: FieldType.number,
        getValue: (e) => _segmentVal(
            e, i, (s) => s.audioConfig?.frequency?.hzPerDeg.toString()),
      ),
      TemplatableField(
        targetField: '$prefix.curve',
        displayName: 'Curve',
        category: cat,
        type: FieldType.dropdown,
        options: CurveType.values.map((c) => c.toJsonString()).toList(),
        getValue: (e) => _segmentVal(
            e, i, (s) => s.audioConfig?.frequency?.curve.toJsonString()),
      ),
      TemplatableField(
        targetField: '$prefix.aggregation',
        displayName: 'Aggregation',
        category: cat,
        type: FieldType.dropdown,
        options: AggregationType.values.map((a) => a.toJsonString()).toList(),
        getValue: (e) => _segmentVal(
            e, i, (s) => s.audioConfig?.frequency?.aggregation.toJsonString()),
      ),
    ];
  }

  static List<TemplatableField> _getAudioStereoBalanceFields(int i) {
    final prefix = 'deviceConfig.segments[$i].audio.stereo_balance';
    final cat = 'Segment ${i + 1} > Audio > Stereo Balance';
    return [
      TemplatableField(
        targetField: '$prefix.full_pan_deg',
        displayName: 'Full Pan (deg)',
        category: cat,
        type: FieldType.number,
        getValue: (e) => _segmentVal(
            e, i, (s) => s.audioConfig?.stereoBalance?.fullPanDeg.toString()),
      ),
      TemplatableField(
        targetField: '$prefix.center_behavior',
        displayName: 'Center Behavior',
        category: cat,
        type: FieldType.dropdown,
        options: CenterBehavior.values.map((c) => c.toJsonString()).toList(),
        getValue: (e) => _segmentVal(e, i,
            (s) => s.audioConfig?.stereoBalance?.centerBehavior.toJsonString()),
      ),
      TemplatableField(
        targetField: '$prefix.aggregation',
        displayName: 'Aggregation',
        category: cat,
        type: FieldType.dropdown,
        options: AggregationType.values.map((a) => a.toJsonString()).toList(),
        getValue: (e) => _segmentVal(e, i,
            (s) => s.audioConfig?.stereoBalance?.aggregation.toJsonString()),
      ),
    ];
  }

  static List<TemplatableField> _getAudioAmplitudeFields(int i) {
    final prefix = 'deviceConfig.segments[$i].audio.amplitude';
    final cat = 'Segment ${i + 1} > Audio > Amplitude';
    return [
      TemplatableField(
        targetField: '$prefix.base',
        displayName: 'Base',
        category: cat,
        type: FieldType.number,
        getValue: (e) => _segmentVal(
            e, i, (s) => s.audioConfig?.amplitude?.base.toString()),
      ),
      TemplatableField(
        targetField: '$prefix.saturation_deg',
        displayName: 'Saturation (deg)',
        category: cat,
        type: FieldType.number,
        getValue: (e) => _segmentVal(
            e, i, (s) => s.audioConfig?.amplitude?.saturationDeg.toString()),
      ),
      TemplatableField(
        targetField: '$prefix.curve',
        displayName: 'Curve',
        category: cat,
        type: FieldType.dropdown,
        options: CurveType.values.map((c) => c.toJsonString()).toList(),
        getValue: (e) => _segmentVal(
            e, i, (s) => s.audioConfig?.amplitude?.curve.toJsonString()),
      ),
      TemplatableField(
        targetField: '$prefix.aggregation',
        displayName: 'Aggregation',
        category: cat,
        type: FieldType.dropdown,
        options: AggregationType.values.map((a) => a.toJsonString()).toList(),
        getValue: (e) => _segmentVal(
            e, i, (s) => s.audioConfig?.amplitude?.aggregation.toJsonString()),
      ),
    ];
  }

  static List<TemplatableField> _getAudioTimbreFields(int i) {
    final prefix = 'deviceConfig.segments[$i].audio.timbre';
    final cat = 'Segment ${i + 1} > Audio > Timbre';
    return [
      TemplatableField(
        targetField: '$prefix.front_saturation_deg',
        displayName: 'Front Saturation (deg)',
        category: cat,
        type: FieldType.number,
        getValue: (e) => _segmentVal(
            e, i, (s) => s.audioConfig?.timbre?.frontSaturationDeg.toString()),
      ),
      TemplatableField(
        targetField: '$prefix.back_saturation_deg',
        displayName: 'Back Saturation (deg)',
        category: cat,
        type: FieldType.number,
        getValue: (e) => _segmentVal(
            e, i, (s) => s.audioConfig?.timbre?.backSaturationDeg.toString()),
      ),
      TemplatableField(
        targetField: '$prefix.curve',
        displayName: 'Curve',
        category: cat,
        type: FieldType.dropdown,
        options: CurveType.values.map((c) => c.toJsonString()).toList(),
        getValue: (e) => _segmentVal(
            e, i, (s) => s.audioConfig?.timbre?.curve.toJsonString()),
      ),
      TemplatableField(
        targetField: '$prefix.aggregation',
        displayName: 'Aggregation',
        category: cat,
        type: FieldType.dropdown,
        options: AggregationType.values.map((a) => a.toJsonString()).toList(),
        getValue: (e) => _segmentVal(
            e, i, (s) => s.audioConfig?.timbre?.aggregation.toJsonString()),
      ),
    ];
  }

  static List<TemplatableField> _getAudioPulseFields(int i) {
    final prefix = 'deviceConfig.segments[$i].audio.pulse';
    final cat = 'Segment ${i + 1} > Audio > Pulse';
    return [
      TemplatableField(
        targetField: '$prefix.min_frequency_hz',
        displayName: 'Min Frequency (Hz)',
        category: cat,
        type: FieldType.number,
        getValue: (e) => _segmentVal(
            e, i, (s) => s.audioConfig?.pulse?.minFrequencyHz.toString()),
      ),
      TemplatableField(
        targetField: '$prefix.max_frequency_hz',
        displayName: 'Max Frequency (Hz)',
        category: cat,
        type: FieldType.number,
        getValue: (e) => _segmentVal(
            e, i, (s) => s.audioConfig?.pulse?.maxFrequencyHz.toString()),
      ),
      TemplatableField(
        targetField: '$prefix.saturation_deg',
        displayName: 'Saturation (deg)',
        category: cat,
        type: FieldType.number,
        getValue: (e) => _segmentVal(
            e, i, (s) => s.audioConfig?.pulse?.saturationDeg.toString()),
      ),
      TemplatableField(
        targetField: '$prefix.duty_cycle',
        displayName: 'Duty Cycle',
        category: cat,
        type: FieldType.number,
        getValue: (e) => _segmentVal(
            e, i, (s) => s.audioConfig?.pulse?.dutyCycle.toString()),
      ),
      TemplatableField(
        targetField: '$prefix.curve',
        displayName: 'Curve',
        category: cat,
        type: FieldType.dropdown,
        options: CurveType.values.map((c) => c.toJsonString()).toList(),
        getValue: (e) => _segmentVal(
            e, i, (s) => s.audioConfig?.pulse?.curve.toJsonString()),
      ),
      TemplatableField(
        targetField: '$prefix.aggregation',
        displayName: 'Aggregation',
        category: cat,
        type: FieldType.dropdown,
        options: AggregationType.values.map((a) => a.toJsonString()).toList(),
        getValue: (e) => _segmentVal(
            e, i, (s) => s.audioConfig?.pulse?.aggregation.toJsonString()),
      ),
    ];
  }

  // ============== Haptic Fields ==============

  static List<TemplatableField> _getHapticFields(int i) {
    final prefix = 'deviceConfig.segments[$i].haptic';
    final cat = 'Segment ${i + 1} > Haptic';
    return [
      TemplatableField(
        targetField: '$prefix.mode',
        displayName: 'Mode',
        category: cat,
        type: FieldType.dropdown,
        options: HapticMode.values.map((m) => m.toJsonString()).toList(),
        getValue: (e) =>
            _segmentVal(e, i, (s) => s.hapticConfig?.mode.toJsonString()),
      ),
      TemplatableField(
        targetField: '$prefix.input',
        displayName: 'Input Axis',
        category: cat,
        type: FieldType.dropdown,
        options: AxisType.values.map((a) => a.toJsonString()).toList(),
        getValue: (e) =>
            _segmentVal(e, i, (s) => s.hapticConfig?.input.toJsonString()),
      ),
      TemplatableField(
        targetField: '$prefix.invert',
        displayName: 'Invert',
        category: cat,
        type: FieldType.boolean,
        getValue: (e) =>
            _segmentVal(e, i, (s) => s.hapticConfig?.invert.toString()),
      ),
      TemplatableField(
        targetField: '$prefix.saturation_deg',
        displayName: 'Saturation (deg)',
        category: cat,
        type: FieldType.number,
        getValue: (e) =>
            _segmentVal(e, i, (s) => s.hapticConfig?.saturationDeg.toString()),
      ),
      TemplatableField(
        targetField: '$prefix.max_intensity',
        displayName: 'Max Intensity',
        category: cat,
        type: FieldType.number,
        getValue: (e) =>
            _segmentVal(e, i, (s) => s.hapticConfig?.maxIntensity.toString()),
      ),
    ];
  }

  // ============== Deadzone Fields ==============

  static List<TemplatableField> _getDeadzoneFields(int i) {
    final prefix = 'deviceConfig.segments[$i].deadzone';
    final cat = 'Segment ${i + 1} > Deadzone';
    return [
      TemplatableField(
        targetField: '$prefix.shape',
        displayName: 'Shape',
        category: cat,
        type: FieldType.dropdown,
        options: DeadzoneShape.values.map((s) => s.value).toList(),
        getValue: (e) =>
            _segmentVal(e, i, (s) => s.deadzoneConfig?.shape.value),
      ),
      TemplatableField(
        targetField: '$prefix.variance_tracking',
        displayName: 'Variance Tracking',
        category: cat,
        type: FieldType.dropdown,
        options: DeadzoneVarianceTracking.values.map((v) => v.value).toList(),
        getValue: (e) =>
            _segmentVal(e, i, (s) => s.deadzoneConfig?.varianceTracking.value),
      ),
    ];
  }

  // ============== Streaming Fields ==============

  static List<TemplatableField> _getStreamingFields(int i) {
    final prefix = 'deviceConfig.segments[$i].streaming';
    final cat = 'Segment ${i + 1} > Streaming';
    return [
      TemplatableField(
        targetField: '$prefix.orientation.live',
        displayName: 'Orientation Live',
        category: cat,
        type: FieldType.boolean,
        getValue: (e) => _segmentVal(
            e, i, (s) => s.streamingConfig?.orientation.live.toString()),
      ),
      TemplatableField(
        targetField: '$prefix.orientation.record',
        displayName: 'Orientation Record',
        category: cat,
        type: FieldType.boolean,
        getValue: (e) => _segmentVal(
            e, i, (s) => s.streamingConfig?.orientation.record.toString()),
      ),
      TemplatableField(
        targetField: '$prefix.home.live',
        displayName: 'Home Live',
        category: cat,
        type: FieldType.boolean,
        getValue: (e) => _segmentVal(
            e, i, (s) => s.streamingConfig?.homePosition.live.toString()),
      ),
      TemplatableField(
        targetField: '$prefix.home.record',
        displayName: 'Home Record',
        category: cat,
        type: FieldType.boolean,
        getValue: (e) => _segmentVal(
            e, i, (s) => s.streamingConfig?.homePosition.record.toString()),
      ),
      TemplatableField(
        targetField: '$prefix.deadzone.live',
        displayName: 'Deadzone Live',
        category: cat,
        type: FieldType.boolean,
        getValue: (e) => _segmentVal(
            e, i, (s) => s.streamingConfig?.deadzone.live.toString()),
      ),
      TemplatableField(
        targetField: '$prefix.deadzone.record',
        displayName: 'Deadzone Record',
        category: cat,
        type: FieldType.boolean,
        getValue: (e) => _segmentVal(
            e, i, (s) => s.streamingConfig?.deadzone.record.toString()),
      ),
    ];
  }

  // ============== Metronome Fields ==============

  static List<TemplatableField> _getMetronomeFields(int i) {
    final prefix = 'deviceConfig.segments[$i].metronome';
    final cat = 'Segment ${i + 1} > Metronome';
    return [
      TemplatableField(
        targetField: '$prefix.period_ms',
        displayName: 'Period (ms)',
        category: cat,
        type: FieldType.number,
        getValue: (e) =>
            _segmentVal(e, i, (s) => s.metronomeConfig?.periodMs.toString()),
      ),
    ];
  }

  // ============== Home Movement Fields ==============

  static List<TemplatableField> _getHomeMovementFields(int i) {
    final prefix = 'deviceConfig.segments[$i].home_movement';
    final cat = 'Segment ${i + 1} > Home Movement';
    return [
      TemplatableField(
        targetField: '$prefix.period_ms',
        displayName: 'Period (ms)',
        category: cat,
        type: FieldType.number,
        getValue: (e) =>
            _segmentVal(e, i, (s) => s.homeMovementConfig?.periodMs.toString()),
      ),
    ];
  }

  // ============== All Segments Wildcard Fields ==============

  static List<TemplatableField> _getAllSegmentsFields(Exercise exercise) {
    const prefix = 'deviceConfig.segments[*]';
    const cat = 'All Segments';
    final fields = <TemplatableField>[];

    fields.addAll([
      TemplatableField(
        targetField: '$prefix.max_duration_ms',
        displayName: 'Max Duration (ms)',
        category: cat,
        type: FieldType.number,
        getValue: (e) => _firstSegmentVal(e, (s) => s.maxDurationMs.toString()),
      ),
      TemplatableField(
        targetField: '$prefix.latency_ms',
        displayName: 'Latency (ms)',
        category: cat,
        type: FieldType.number,
        getValue: (e) => _firstSegmentVal(e, (s) => s.latencyMs.toString()),
      ),
    ]);

    // Add wildcard audio fields if any segment has audio
    if (exercise.deviceConfig.segments.any((s) => s.audioConfig != null)) {
      fields.addAll(_getAllSegmentsAudioFields());
    }

    // Add wildcard haptic fields if any segment has haptic
    if (exercise.deviceConfig.segments.any((s) => s.hapticConfig != null)) {
      fields.addAll(_getAllSegmentsHapticFields());
    }

    return fields;
  }

  static List<TemplatableField> _getAllSegmentsAudioFields() {
    const prefix = 'deviceConfig.segments[*].audio';
    const cat = 'All Segments > Audio';
    return [
      TemplatableField(
        targetField: '$prefix.gain',
        displayName: 'Gain',
        category: cat,
        type: FieldType.number,
        getValue: (e) =>
            _firstSegmentVal(e, (s) => s.audioConfig?.gain.toString()),
      ),
      TemplatableField(
        targetField: '$prefix.smoothing_ms',
        displayName: 'Smoothing (ms)',
        category: cat,
        type: FieldType.number,
        getValue: (e) =>
            _firstSegmentVal(e, (s) => s.audioConfig?.smoothingMs.toString()),
      ),
    ];
  }

  static List<TemplatableField> _getAllSegmentsHapticFields() {
    const prefix = 'deviceConfig.segments[*].haptic';
    const cat = 'All Segments > Haptic';
    return [
      TemplatableField(
        targetField: '$prefix.max_intensity',
        displayName: 'Max Intensity',
        category: cat,
        type: FieldType.number,
        getValue: (e) =>
            _firstSegmentVal(e, (s) => s.hapticConfig?.maxIntensity.toString()),
      ),
    ];
  }

  // ============== Helper Methods ==============

  static String? _segmentVal<T>(
      Exercise e, int i, String? Function(dynamic) getter) {
    if (i >= e.deviceConfig.segments.length) return null;
    return getter(e.deviceConfig.segments[i]);
  }

  static String? _firstSegmentVal(
      Exercise e, String? Function(dynamic) getter) {
    if (e.deviceConfig.segments.isEmpty) return null;
    return getter(e.deviceConfig.segments.first);
  }

}
