import 'package:flutter/material.dart';
import 'dart:async';
import '../../models/home_config.dart';

/// Widget for configuring home position parameters
/// Allows adjustment of adaptation mode, homing weight, baseline weight, and EMA time constant
class HomeConfigPanel extends StatefulWidget {
  /// Current home configuration, null for default values
  final HomeConfig? config;

  /// Callback when configuration changes
  final ValueChanged<HomeConfig> onConfigChanged;

  /// Whether the session is active (enables debounced parameter updates)
  final bool sessionActive;

  const HomeConfigPanel({
    super.key,
    required this.config,
    required this.onConfigChanged,
    this.sessionActive = false,
  });

  @override
  State<HomeConfigPanel> createState() => _HomeConfigPanelState();
}

class _HomeConfigPanelState extends State<HomeConfigPanel> {
  late HomeConfig _currentConfig;

  // Debounce timer for parameter changes during active session
  Timer? _debounceTimer;
  static const _debounceDuration = Duration(milliseconds: 500);

  @override
  void initState() {
    super.initState();
    _currentConfig = widget.config ?? const HomeConfig();
  }

  @override
  void didUpdateWidget(HomeConfigPanel oldWidget) {
    super.didUpdateWidget(oldWidget);
    if (widget.config != oldWidget.config && widget.config != null) {
      setState(() {
        _currentConfig = widget.config!;
      });
    }
  }

  @override
  void dispose() {
    _debounceTimer?.cancel();
    super.dispose();
  }

  void _updateConfig(HomeConfig newConfig, {bool debounce = false}) {
    setState(() {
      _currentConfig = newConfig;
    });

    if (debounce && widget.sessionActive) {
      _updateConfigDebounced(newConfig);
    } else {
      widget.onConfigChanged(newConfig);
    }
  }

  void _updateConfigDebounced(HomeConfig config) {
    // Cancel previous timer
    _debounceTimer?.cancel();

    // Start new timer
    _debounceTimer = Timer(_debounceDuration, () {
      widget.onConfigChanged(config);
    });
  }

  @override
  Widget build(BuildContext context) {
    return Column(
      crossAxisAlignment: CrossAxisAlignment.start,
      children: [
        const Text(
          'Home Position Configuration',
          style: TextStyle(fontSize: 16, fontWeight: FontWeight.bold),
        ),
        const SizedBox(height: 12),
        _buildAdaptationModeSelection(),
        const SizedBox(height: 16),
        _buildHomingWeightSlider(),
        const SizedBox(height: 16),
        _buildBaselineWeightSlider(),
        const SizedBox(height: 16),
        if (_currentConfig.adaptationMode == HomeAdaptationMode.ema) ...[
          _buildEmaTimeConstantSlider(),
          const SizedBox(height: 8),
        ],
      ],
    );
  }

  Widget _buildAdaptationModeSelection() {
    return Row(
      children: [
        const SizedBox(width: 120, child: Text('Adaptation Mode:')),
        Expanded(
          child: DropdownButtonFormField<HomeAdaptationMode>(
            initialValue: _currentConfig.adaptationMode,
            decoration: const InputDecoration(
              isDense: true,
              contentPadding: EdgeInsets.symmetric(horizontal: 12, vertical: 8),
            ),
            items: HomeAdaptationMode.values.map((mode) {
              return DropdownMenuItem(
                value: mode,
                child: Text(mode.displayName),
              );
            }).toList(),
            onChanged: (mode) {
              if (mode != null) {
                _updateConfig(
                  _currentConfig.copyWith(adaptationMode: mode),
                  debounce: false, // Mode changes are immediate
                );
              }
            },
          ),
        ),
      ],
    );
  }

  Widget _buildHomingWeightSlider() {
    final percentage = (_currentConfig.homingContributionNorm * 100).round();
    return Column(
      crossAxisAlignment: CrossAxisAlignment.start,
      children: [
        Row(
          mainAxisAlignment: MainAxisAlignment.spaceBetween,
          children: [
            const Text('Homing Weight:'),
            Text(
              '$percentage%',
              style: const TextStyle(fontWeight: FontWeight.bold),
            ),
          ],
        ),
        const SizedBox(height: 4),
        Slider(
          value: _currentConfig.homingContributionNorm,
          min: 0.0,
          max: 1.0,
          divisions: 20,
          label: '$percentage%',
          onChanged: (value) {
            _updateConfig(
              _currentConfig.copyWith(homingContributionNorm: value),
              debounce: true,
            );
          },
        ),
        const Padding(
          padding: EdgeInsets.only(left: 12),
          child: Text(
            'Weight for homing events (exercise start, manual home command)',
            style: TextStyle(fontSize: 12, color: Colors.grey),
          ),
        ),
      ],
    );
  }

  Widget _buildBaselineWeightSlider() {
    final percentage = (_currentConfig.baselineContributionNorm * 100).round();
    return Column(
      crossAxisAlignment: CrossAxisAlignment.start,
      children: [
        Row(
          mainAxisAlignment: MainAxisAlignment.spaceBetween,
          children: [
            const Text('Baseline Weight:'),
            Text(
              '$percentage%',
              style: const TextStyle(fontWeight: FontWeight.bold),
            ),
          ],
        ),
        const SizedBox(height: 4),
        Slider(
          value: _currentConfig.baselineContributionNorm,
          min: 0.0,
          max: 1.0,
          divisions: 20,
          label: '$percentage%',
          onChanged: (value) {
            _updateConfig(
              _currentConfig.copyWith(baselineContributionNorm: value),
              debounce: true,
            );
          },
        ),
        const Padding(
          padding: EdgeInsets.only(left: 12),
          child: Text(
            'Weight for persisted baseline from previous exercises',
            style: TextStyle(fontSize: 12, color: Colors.grey),
          ),
        ),
      ],
    );
  }

  Widget _buildEmaTimeConstantSlider() {
    // Convert ms to seconds for display
    final seconds = (_currentConfig.emaTcMs / 1000).round();
    return Column(
      crossAxisAlignment: CrossAxisAlignment.start,
      children: [
        Row(
          mainAxisAlignment: MainAxisAlignment.spaceBetween,
          children: [
            const Text('EMA Time Constant:'),
            Text(
              '${seconds}s',
              style: const TextStyle(fontWeight: FontWeight.bold),
            ),
          ],
        ),
        const SizedBox(height: 4),
        Slider(
          value: _currentConfig.emaTcMs.toDouble(),
          min: 5000,  // 5 seconds
          max: 100000,  // 100 seconds
          divisions: 19,  // 5s steps
          label: '${seconds}s',
          onChanged: (value) {
            _updateConfig(
              _currentConfig.copyWith(emaTcMs: value.round()),
              debounce: true,
            );
          },
        ),
        const Padding(
          padding: EdgeInsets.only(left: 12),
          child: Text(
            'Smaller = faster adaptation, Larger = slower adaptation',
            style: TextStyle(fontSize: 12, color: Colors.grey),
          ),
        ),
      ],
    );
  }
}
