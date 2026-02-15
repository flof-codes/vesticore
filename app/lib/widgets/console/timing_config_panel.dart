import 'package:flutter/material.dart';
import 'dart:async';
import '../../models/timing_config.dart';

/// Widget for configuring device timing parameters
///
/// Provides sliders for all timing settings including frequency rates
/// and change thresholds with real-time device updates.
class TimingConfigPanel extends StatefulWidget {
  /// Current timing configuration
  final TimingConfig config;

  /// Callback when configuration changes (debounced)
  final ValueChanged<TimingConfig> onConfigChanged;

  const TimingConfigPanel({
    super.key,
    required this.config,
    required this.onConfigChanged,
  });

  @override
  State<TimingConfigPanel> createState() => _TimingConfigPanelState();
}

class _TimingConfigPanelState extends State<TimingConfigPanel> {
  late TimingConfig _currentConfig;

  // Debounce timer for parameter changes
  Timer? _debounceTimer;
  static const _debounceDuration = Duration(milliseconds: 500);

  // Slider step values for frequencies (Hz)
  static const List<int> _imuSteps = [100, 500, 1000, 2000, 3840];
  static const List<int> _outputSteps = [10, 50, 100, 200, 400, 500];
  static const List<int> _homeDeadzoneSteps = [1, 5, 10, 20, 50, 100];
  static const List<int> _bleLiveSteps = [1, 10, 25, 50, 75, 100, 150, 200];

  // Slider step values for thresholds (degrees)
  static const List<double> _thresholdSteps = [0.05, 0.1, 0.2, 0.5, 1.0, 2.0, 5.0];

  @override
  void initState() {
    super.initState();
    _currentConfig = widget.config;
  }

  @override
  void didUpdateWidget(TimingConfigPanel oldWidget) {
    super.didUpdateWidget(oldWidget);
    if (widget.config != oldWidget.config) {
      setState(() {
        _currentConfig = widget.config;
      });
    }
  }

  @override
  void dispose() {
    _debounceTimer?.cancel();
    super.dispose();
  }

  void _updateConfigDebounced(TimingConfig newConfig) {
    setState(() {
      _currentConfig = newConfig;
    });

    // Cancel previous timer
    _debounceTimer?.cancel();

    // Start new timer
    _debounceTimer = Timer(_debounceDuration, () {
      widget.onConfigChanged(newConfig);
    });
  }

  @override
  Widget build(BuildContext context) {
    return Column(
      crossAxisAlignment: CrossAxisAlignment.start,
      children: [
        const Text(
          'Timing Configuration',
          style: TextStyle(fontSize: 16, fontWeight: FontWeight.bold),
        ),
        const SizedBox(height: 12),

        // Frequency sliders
        _buildFrequencySlider(
          label: 'IMU Sampling Rate',
          value: _currentConfig.imuSamplingHz,
          steps: _imuSteps,
          onChanged: (value) {
            _updateConfigDebounced(_currentConfig.copyWith(imuSamplingHz: value));
          },
        ),
        const SizedBox(height: 12),

        _buildFrequencySlider(
          label: 'Orientation Output Rate',
          value: _currentConfig.orientationOutputHz,
          steps: _outputSteps,
          onChanged: (value) {
            _updateConfigDebounced(
                _currentConfig.copyWith(orientationOutputHz: value));
          },
        ),
        const SizedBox(height: 12),

        _buildFrequencySlider(
          label: 'Home Position Max Rate',
          value: _currentConfig.homeMaxOutputHz,
          steps: _homeDeadzoneSteps,
          onChanged: (value) {
            _updateConfigDebounced(_currentConfig.copyWith(homeMaxOutputHz: value));
          },
        ),
        const SizedBox(height: 8),

        _buildThresholdSlider(
          label: 'Home Change Threshold',
          value: _currentConfig.homeChangeThresholdDeg,
          steps: _thresholdSteps,
          onChanged: (value) {
            _updateConfigDebounced(
                _currentConfig.copyWith(homeChangeThresholdDeg: value));
          },
        ),
        const SizedBox(height: 12),

        _buildFrequencySlider(
          label: 'Deadzone Max Rate',
          value: _currentConfig.deadzoneMaxOutputHz,
          steps: _homeDeadzoneSteps,
          onChanged: (value) {
            _updateConfigDebounced(
                _currentConfig.copyWith(deadzoneMaxOutputHz: value));
          },
        ),
        const SizedBox(height: 8),

        _buildThresholdSlider(
          label: 'Deadzone Change Threshold',
          value: _currentConfig.deadzoneChangeThresholdDeg,
          steps: _thresholdSteps,
          onChanged: (value) {
            _updateConfigDebounced(
                _currentConfig.copyWith(deadzoneChangeThresholdDeg: value));
          },
        ),
        const SizedBox(height: 12),

        _buildFrequencySlider(
          label: 'BLE Live Streaming Rate',
          value: _currentConfig.bleLiveFrequencyHz,
          steps: _bleLiveSteps,
          onChanged: (value) {
            _updateConfigDebounced(
                _currentConfig.copyWith(bleLiveFrequencyHz: value));
          },
        ),
      ],
    );
  }

  Widget _buildFrequencySlider({
    required String label,
    required int value,
    required List<int> steps,
    required ValueChanged<int> onChanged,
  }) {
    // Find closest step to current value
    final index = _findClosestStepIndex(value, steps);

    return Column(
      crossAxisAlignment: CrossAxisAlignment.start,
      children: [
        Row(
          mainAxisAlignment: MainAxisAlignment.spaceBetween,
          children: [
            Text(
              label,
              style: const TextStyle(fontWeight: FontWeight.w500),
            ),
            Text(
              '$value Hz',
              style: const TextStyle(
                color: Colors.blue,
                fontWeight: FontWeight.bold,
              ),
            ),
          ],
        ),
        Slider(
          value: index.toDouble(),
          min: 0,
          max: (steps.length - 1).toDouble(),
          divisions: steps.length - 1,
          label: '${steps[index]} Hz',
          onChanged: (newIndex) {
            onChanged(steps[newIndex.round()]);
          },
        ),
        // Show step labels
        Row(
          mainAxisAlignment: MainAxisAlignment.spaceBetween,
          children: steps.map((step) {
            final isActive = step == value;
            return Text(
              '$step',
              style: TextStyle(
                fontSize: 11,
                color: isActive ? Colors.blue : Colors.grey,
                fontWeight: isActive ? FontWeight.bold : FontWeight.normal,
              ),
            );
          }).toList(),
        ),
      ],
    );
  }

  Widget _buildThresholdSlider({
    required String label,
    required double value,
    required List<double> steps,
    required ValueChanged<double> onChanged,
  }) {
    // Find closest step to current value
    final index = _findClosestThresholdStepIndex(value, steps);

    return Column(
      crossAxisAlignment: CrossAxisAlignment.start,
      children: [
        Row(
          mainAxisAlignment: MainAxisAlignment.spaceBetween,
          children: [
            Text(
              label,
              style: const TextStyle(fontWeight: FontWeight.w500, fontSize: 13),
            ),
            Text(
              '${value.toStringAsFixed(2)}°',
              style: const TextStyle(
                color: Colors.orange,
                fontWeight: FontWeight.bold,
              ),
            ),
          ],
        ),
        SliderTheme(
          data: SliderTheme.of(context).copyWith(
            activeTrackColor: Colors.orange,
            thumbColor: Colors.orange,
            overlayColor: Colors.orange.withValues(alpha: 0.2),
            inactiveTrackColor: Colors.orange.withValues(alpha: 0.3),
          ),
          child: Slider(
            value: index.toDouble(),
            min: 0,
            max: (steps.length - 1).toDouble(),
            divisions: steps.length - 1,
            label: '${steps[index]}°',
            onChanged: (newIndex) {
              onChanged(steps[newIndex.round()]);
            },
          ),
        ),
        // Show step labels
        Row(
          mainAxisAlignment: MainAxisAlignment.spaceBetween,
          children: steps.map((step) {
            final isActive = (step - value).abs() < 0.001;
            return Text(
              step < 1 ? step.toStringAsFixed(2) : step.toStringAsFixed(1),
              style: TextStyle(
                fontSize: 10,
                color: isActive ? Colors.orange : Colors.grey,
                fontWeight: isActive ? FontWeight.bold : FontWeight.normal,
              ),
            );
          }).toList(),
        ),
      ],
    );
  }

  int _findClosestStepIndex(int value, List<int> steps) {
    int closestIndex = 0;
    int minDiff = (value - steps[0]).abs();

    for (int i = 1; i < steps.length; i++) {
      final diff = (value - steps[i]).abs();
      if (diff < minDiff) {
        minDiff = diff;
        closestIndex = i;
      }
    }

    return closestIndex;
  }

  int _findClosestThresholdStepIndex(double value, List<double> steps) {
    int closestIndex = 0;
    double minDiff = (value - steps[0]).abs();

    for (int i = 1; i < steps.length; i++) {
      final diff = (value - steps[i]).abs();
      if (diff < minDiff) {
        minDiff = diff;
        closestIndex = i;
      }
    }

    return closestIndex;
  }
}
