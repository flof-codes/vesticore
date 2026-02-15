import '../models/session/core/orientation_sample.dart';

/// Exponential Moving Average (EMA) filter for smoothing orientation data.
/// 
/// This filter is used to reduce the data rate from 100Hz to approximately 30fps
/// while maintaining smooth visual transitions. The EMA formula is:
/// 
/// smoothed_value = alpha * new_value + (1 - alpha) * previous_smoothed_value
/// 
/// Where alpha controls the smoothing factor:
/// - Higher alpha (0.3-0.5): Less smoothing, more responsive
/// - Lower alpha (0.1-0.2): More smoothing, less responsive
class ExponentialAverageFilter {
  /// Smoothing factor (0.0 to 1.0)
  /// Default 0.2 is good for 100Hz → 30fps conversion
  final double alpha;
  
  /// Current smoothed values
  double? _smoothedPitch;
  double? _smoothedRoll;
  double? _smoothedYaw;
  int? _lastTimestamp;
  
  /// Number of samples processed
  int _sampleCount = 0;
  
  /// Constructor with configurable alpha
  /// 
  /// [alpha] - Smoothing factor between 0.0 and 1.0
  /// Recommended values:
  /// - 0.15-0.25 for 100Hz → 30fps with good smoothing
  /// - 0.3-0.4 for more responsive but less smooth
  ExponentialAverageFilter({this.alpha = 0.2}) {
    if (alpha <= 0 || alpha > 1) {
      throw ArgumentError('Alpha must be between 0 and 1');
    }
  }
  
  /// Process a new orientation sample and update the smoothed values
  void update(OrientationSample sample) {
    _sampleCount++;
    
    // Initialize with first sample
    if (_smoothedPitch == null) {
      _smoothedPitch = sample.pitch;
      _smoothedRoll = sample.roll;
      _smoothedYaw = sample.yaw;
      _lastTimestamp = sample.timestamp;
      return;
    }
    
    // Apply exponential moving average
    _smoothedPitch = alpha * sample.pitch + (1 - alpha) * _smoothedPitch!;
    _smoothedRoll = alpha * sample.roll + (1 - alpha) * _smoothedRoll!;
    _smoothedYaw = alpha * sample.yaw + (1 - alpha) * _smoothedYaw!;
    _lastTimestamp = sample.timestamp;
  }
  
  /// Get the current smoothed orientation sample
  /// Returns null if no samples have been processed yet
  OrientationSample? getCurrentAverage() {
    if (_smoothedPitch == null) return null;
    
    return OrientationSample(
      timestamp: _lastTimestamp!,
      pitch: _smoothedPitch!,
      roll: _smoothedRoll!,
      yaw: _smoothedYaw!,
    );
  }
  
  /// Reset the filter to initial state
  void reset() {
    _smoothedPitch = null;
    _smoothedRoll = null;
    _smoothedYaw = null;
    _lastTimestamp = null;
    _sampleCount = 0;
  }
  
  /// Get the number of samples processed
  int get sampleCount => _sampleCount;
  
  /// Check if filter has been initialized with at least one sample
  bool get isInitialized => _smoothedPitch != null;
  
  /// Calculate recommended alpha for given input/output rates
  /// 
  /// [inputRate] - Input sample rate in Hz (e.g., 100)
  /// [outputRate] - Desired output rate in Hz (e.g., 30)
  /// Returns recommended alpha value
  static double calculateAlpha(double inputRate, double outputRate) {
    // Number of input samples per output sample
    final n = inputRate / outputRate;
    // EMA formula: alpha = 2 / (N + 1)
    // But for real-time smoothing, we use a slightly higher value
    return 2.0 / (n + 1) * 1.5; // Multiply by 1.5 for better responsiveness
  }
}

/// Filter specifically tuned for 100Hz → 30fps conversion
class OrientationSmoothingFilter extends ExponentialAverageFilter {
  OrientationSmoothingFilter() : super(
    alpha: ExponentialAverageFilter.calculateAlpha(100, 30)
  );
}