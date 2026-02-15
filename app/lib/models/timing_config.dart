/// Timing configuration for device sampling, output rates, and change thresholds
///
/// Controls the sampling frequency of the IMU sensors, the output rates
/// for orientation, home position, and deadzone data streams, and the
/// change thresholds for triggering updates.
///
/// Based on device-config-reference.md timing settings.
class TimingConfig {
  /// IMU sampling rate in Hz (100-3840, default 3840)
  final int imuSamplingHz;

  /// Orientation output rate in Hz (10-500, default 100)
  final int orientationOutputHz;

  /// Home position maximum output rate in Hz (1-100, default 10)
  final int homeMaxOutputHz;

  /// Minimum change to trigger home position update in degrees (0.01-5.0, default 0.1)
  final double homeChangeThresholdDeg;

  /// Deadzone maximum output rate in Hz (1-100, default 10)
  final int deadzoneMaxOutputHz;

  /// Minimum change to trigger deadzone update in degrees (0.01-5.0, default 0.1)
  final double deadzoneChangeThresholdDeg;

  /// BLE live streaming frequency in Hz (1-200, default 100)
  final int bleLiveFrequencyHz;

  const TimingConfig({
    this.imuSamplingHz = 3840,
    this.orientationOutputHz = 100,
    this.homeMaxOutputHz = 10,
    this.homeChangeThresholdDeg = 0.1,
    this.deadzoneMaxOutputHz = 10,
    this.deadzoneChangeThresholdDeg = 0.1,
    this.bleLiveFrequencyHz = 100,
  });

  /// Create from JSON matching device schema
  factory TimingConfig.fromJson(Map<String, dynamic> json) {
    return TimingConfig(
      imuSamplingHz: json['imu_sampling_hz'] as int? ?? 3840,
      orientationOutputHz: json['orientation_output_hz'] as int? ?? 100,
      homeMaxOutputHz: json['home_max_output_hz'] as int? ?? 10,
      homeChangeThresholdDeg:
          (json['home_change_threshold_deg'] as num?)?.toDouble() ?? 0.1,
      deadzoneMaxOutputHz: json['deadzone_max_output_hz'] as int? ?? 10,
      deadzoneChangeThresholdDeg:
          (json['deadzone_change_threshold_deg'] as num?)?.toDouble() ?? 0.1,
      bleLiveFrequencyHz: json['ble_live_frequency_hz'] as int? ?? 100,
    );
  }

  /// Convert to JSON matching device schema
  Map<String, dynamic> toJson() {
    return {
      'imu_sampling_hz': imuSamplingHz,
      'orientation_output_hz': orientationOutputHz,
      'home_max_output_hz': homeMaxOutputHz,
      'home_change_threshold_deg': homeChangeThresholdDeg,
      'deadzone_max_output_hz': deadzoneMaxOutputHz,
      'deadzone_change_threshold_deg': deadzoneChangeThresholdDeg,
      'ble_live_frequency_hz': bleLiveFrequencyHz,
    };
  }

  /// Create a copy with modified fields
  TimingConfig copyWith({
    int? imuSamplingHz,
    int? orientationOutputHz,
    int? homeMaxOutputHz,
    double? homeChangeThresholdDeg,
    int? deadzoneMaxOutputHz,
    double? deadzoneChangeThresholdDeg,
    int? bleLiveFrequencyHz,
  }) {
    return TimingConfig(
      imuSamplingHz: imuSamplingHz ?? this.imuSamplingHz,
      orientationOutputHz: orientationOutputHz ?? this.orientationOutputHz,
      homeMaxOutputHz: homeMaxOutputHz ?? this.homeMaxOutputHz,
      homeChangeThresholdDeg:
          homeChangeThresholdDeg ?? this.homeChangeThresholdDeg,
      deadzoneMaxOutputHz: deadzoneMaxOutputHz ?? this.deadzoneMaxOutputHz,
      deadzoneChangeThresholdDeg:
          deadzoneChangeThresholdDeg ?? this.deadzoneChangeThresholdDeg,
      bleLiveFrequencyHz: bleLiveFrequencyHz ?? this.bleLiveFrequencyHz,
    );
  }

  /// Preset: High IMU precision (default, at system limit)
  /// IMU 3840Hz, orientation 100Hz, home/deadzone 10Hz, BLE live 100Hz
  static TimingConfig highIMUPrecision() {
    return const TimingConfig(
      imuSamplingHz: 3840,
      orientationOutputHz: 100,
      homeMaxOutputHz: 10,
      homeChangeThresholdDeg: 0.1,
      deadzoneMaxOutputHz: 10,
      deadzoneChangeThresholdDeg: 0.1,
      bleLiveFrequencyHz: 100,
    );
  }

  /// Preset: Balanced configuration
  /// IMU 2000Hz, orientation 200Hz, home/deadzone 20Hz, BLE live 100Hz
  static TimingConfig balanced() {
    return const TimingConfig(
      imuSamplingHz: 2000,
      orientationOutputHz: 200,
      homeMaxOutputHz: 20,
      homeChangeThresholdDeg: 0.1,
      deadzoneMaxOutputHz: 20,
      deadzoneChangeThresholdDeg: 0.1,
      bleLiveFrequencyHz: 100,
    );
  }

  /// Preset: High output rates
  /// IMU 1000Hz, orientation 500Hz, home/deadzone 50Hz, BLE live 100Hz
  static TimingConfig highOutput() {
    return const TimingConfig(
      imuSamplingHz: 1000,
      orientationOutputHz: 500,
      homeMaxOutputHz: 50,
      homeChangeThresholdDeg: 0.1,
      deadzoneMaxOutputHz: 50,
      deadzoneChangeThresholdDeg: 0.1,
      bleLiveFrequencyHz: 100,
    );
  }

  /// Preset: Conservative (lower processing load)
  /// IMU 1000Hz, orientation 50Hz, home/deadzone 5Hz, BLE live 25Hz
  static TimingConfig conservative() {
    return const TimingConfig(
      imuSamplingHz: 1000,
      orientationOutputHz: 50,
      homeMaxOutputHz: 5,
      homeChangeThresholdDeg: 0.2,
      deadzoneMaxOutputHz: 5,
      deadzoneChangeThresholdDeg: 0.2,
      bleLiveFrequencyHz: 25,
    );
  }

  /// Validate configuration and return warnings
  ///
  /// Returns list of validation warnings with severity levels:
  /// - error: Configuration likely to cause system crash
  /// - warning: High processing load, may cause instability
  /// - info: Non-default configuration
  List<ValidationWarning> validate() {
    final warnings = <ValidationWarning>[];

    // Check individual parameter ranges
    if (imuSamplingHz < 100 || imuSamplingHz > 3840) {
      warnings.add(ValidationWarning(
        severity: ValidationSeverity.error,
        message: 'IMU sampling rate must be 100-3840 Hz',
      ));
    }

    if (orientationOutputHz < 10 || orientationOutputHz > 500) {
      warnings.add(ValidationWarning(
        severity: ValidationSeverity.error,
        message: 'Orientation output rate must be 10-500 Hz',
      ));
    }

    if (homeMaxOutputHz < 1 || homeMaxOutputHz > 100) {
      warnings.add(ValidationWarning(
        severity: ValidationSeverity.error,
        message: 'Home max output rate must be 1-100 Hz',
      ));
    }

    if (homeChangeThresholdDeg < 0.01 || homeChangeThresholdDeg > 5.0) {
      warnings.add(ValidationWarning(
        severity: ValidationSeverity.error,
        message: 'Home change threshold must be 0.01-5.0 degrees',
      ));
    }

    if (deadzoneMaxOutputHz < 1 || deadzoneMaxOutputHz > 100) {
      warnings.add(ValidationWarning(
        severity: ValidationSeverity.error,
        message: 'Deadzone max output rate must be 1-100 Hz',
      ));
    }

    if (deadzoneChangeThresholdDeg < 0.01 || deadzoneChangeThresholdDeg > 5.0) {
      warnings.add(ValidationWarning(
        severity: ValidationSeverity.error,
        message: 'Deadzone change threshold must be 0.01-5.0 degrees',
      ));
    }

    if (bleLiveFrequencyHz < 1 || bleLiveFrequencyHz > 200) {
      warnings.add(ValidationWarning(
        severity: ValidationSeverity.error,
        message: 'BLE live frequency must be 1-200 Hz',
      ));
    }

    // Check BLE constraint: must be <= IMU sampling rate
    if (bleLiveFrequencyHz > imuSamplingHz) {
      warnings.add(ValidationWarning(
        severity: ValidationSeverity.error,
        message: 'BLE live frequency ($bleLiveFrequencyHz Hz) cannot exceed '
            'IMU sampling rate ($imuSamplingHz Hz)',
      ));
    }

    // Check for unsafe combinations based on device-config.md
    // Heuristic: Combined processing load estimate
    final processingLoad = (imuSamplingHz * 0.5) +
        (orientationOutputHz * 2) +
        (homeMaxOutputHz * 1) +
        (deadzoneMaxOutputHz * 1);

    // Threshold based on documented safe configurations
    // High IMU Precision: (3840*0.5) + (100*2) + 10 + 10 = 2140
    // Balanced: (2000*0.5) + (200*2) + 20 + 20 = 1440
    // High Output: (1000*0.5) + (500*2) + 50 + 50 = 1600
    const safeThreshold = 2140.0; // At system limit
    const warningThreshold = 1800.0; // Warning zone

    if (processingLoad > safeThreshold) {
      warnings.add(ValidationWarning(
        severity: ValidationSeverity.error,
        message: 'Combined processing load exceeds system limit. '
            'May cause crashes and data loss.',
      ));
    } else if (processingLoad > warningThreshold) {
      warnings.add(ValidationWarning(
        severity: ValidationSeverity.warning,
        message: 'High processing load. Test thoroughly for stability.',
      ));
    }

    // Check output rates don't exceed IMU rate
    if (orientationOutputHz > imuSamplingHz) {
      warnings.add(ValidationWarning(
        severity: ValidationSeverity.error,
        message: 'Orientation output rate cannot exceed IMU sampling rate',
      ));
    }

    // Warn if using non-default configuration
    final defaultConfig = TimingConfig.highIMUPrecision();
    if (imuSamplingHz != defaultConfig.imuSamplingHz ||
        orientationOutputHz != defaultConfig.orientationOutputHz ||
        homeMaxOutputHz != defaultConfig.homeMaxOutputHz ||
        deadzoneMaxOutputHz != defaultConfig.deadzoneMaxOutputHz) {
      warnings.add(ValidationWarning(
        severity: ValidationSeverity.info,
        message: 'Using non-default timing configuration',
      ));
    }

    return warnings;
  }

  @override
  bool operator ==(Object other) {
    if (identical(this, other)) return true;
    return other is TimingConfig &&
        other.imuSamplingHz == imuSamplingHz &&
        other.orientationOutputHz == orientationOutputHz &&
        other.homeMaxOutputHz == homeMaxOutputHz &&
        other.homeChangeThresholdDeg == homeChangeThresholdDeg &&
        other.deadzoneMaxOutputHz == deadzoneMaxOutputHz &&
        other.deadzoneChangeThresholdDeg == deadzoneChangeThresholdDeg &&
        other.bleLiveFrequencyHz == bleLiveFrequencyHz;
  }

  @override
  int get hashCode {
    return Object.hash(
      imuSamplingHz,
      orientationOutputHz,
      homeMaxOutputHz,
      homeChangeThresholdDeg,
      deadzoneMaxOutputHz,
      deadzoneChangeThresholdDeg,
      bleLiveFrequencyHz,
    );
  }

  @override
  String toString() {
    return 'TimingConfig(imu: ${imuSamplingHz}Hz, '
        'output: ${orientationOutputHz}Hz, '
        'home: ${homeMaxOutputHz}Hz@${homeChangeThresholdDeg}deg, '
        'deadzone: ${deadzoneMaxOutputHz}Hz@${deadzoneChangeThresholdDeg}deg)';
  }
}

/// Validation warning with severity level
class ValidationWarning {
  final ValidationSeverity severity;
  final String message;

  const ValidationWarning({
    required this.severity,
    required this.message,
  });
}

/// Validation severity levels
enum ValidationSeverity {
  /// Critical error - configuration will likely fail or cause crash
  error,

  /// Warning - configuration may cause instability
  warning,

  /// Informational - non-default but safe configuration
  info,
}
