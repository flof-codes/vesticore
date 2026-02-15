import 'package:flutter/material.dart';
import 'dart:async';
import '../../models/deadzone_config.dart';
import 'axis_input_selector.dart';

/// Widget for configuring deadzone parameters with shape selection and per-axis settings
class DeadzoneConfigPanel extends StatefulWidget {
  /// Current deadzone configuration, null for default values
  final DeadzoneConfig? config;

  /// Callback when configuration changes
  final ValueChanged<DeadzoneConfig> onConfigChanged;

  /// Whether to show variance tracking selection
  final bool showVarianceTracking;

  const DeadzoneConfigPanel({
    super.key,
    required this.config,
    required this.onConfigChanged,
    this.showVarianceTracking = true,
  });

  @override
  State<DeadzoneConfigPanel> createState() => _DeadzoneConfigPanelState();
}

class _DeadzoneConfigPanelState extends State<DeadzoneConfigPanel> {
  late DeadzoneConfig _currentConfig;
  bool _useSeparatePitchRoll = false;

  // Debounce timer for parameter changes
  Timer? _debounceTimer;
  static const _debounceDuration = Duration(milliseconds: 500);

  @override
  void initState() {
    super.initState();
    _currentConfig = widget.config ?? _getDefaultConfig();
    // Separate pitch/roll if we have explicit configs for either
    _useSeparatePitchRoll = _currentConfig.pitch != null || _currentConfig.roll != null;
  }

  @override
  void didUpdateWidget(DeadzoneConfigPanel oldWidget) {
    super.didUpdateWidget(oldWidget);
    if (widget.config != oldWidget.config) {
      _currentConfig = widget.config ?? _getDefaultConfig();
      _useSeparatePitchRoll = _currentConfig.pitch != null || _currentConfig.roll != null;
    }
  }

  @override
  void dispose() {
    _debounceTimer?.cancel();
    super.dispose();
  }

  DeadzoneConfig _getDefaultConfig() {
    // Default: shared config for pitch and roll
    return DeadzoneConfig.pitchRoll(
      config: DeadzoneAxisConfig.adaptive(initSizeDeg: 4.0),
    );
  }

  void _updateConfig(DeadzoneConfig newConfig) {
    setState(() {
      _currentConfig = newConfig;
    });
    _notifyChange(newConfig);
  }

  void _updateConfigDebounced(DeadzoneConfig newConfig) {
    setState(() {
      _currentConfig = newConfig;
    });

    _debounceTimer?.cancel();
    _debounceTimer = Timer(_debounceDuration, () {
      _notifyChange(newConfig);
    });
  }

  void _notifyChange(DeadzoneConfig config) {
    widget.onConfigChanged(config);
  }

  @override
  Widget build(BuildContext context) {
    return Column(
      crossAxisAlignment: CrossAxisAlignment.start,
      children: [
        const Text(
          'Deadzone Configuration',
          style: TextStyle(fontSize: 16, fontWeight: FontWeight.bold),
        ),
        const SizedBox(height: 12),
        _buildShapeSelection(),
        const SizedBox(height: 12),
        if (widget.showVarianceTracking) ...[
          _buildVarianceTrackingSelection(),
          const SizedBox(height: 12),
        ],
        _buildAxisConfigurations(),
      ],
    );
  }

  Widget _buildShapeSelection() {
    return Row(
      children: [
        const Text('Shape:', style: TextStyle(fontWeight: FontWeight.w500)),
        const SizedBox(width: 16),
        _getShapeIcon(_currentConfig.shape),
        const SizedBox(width: 8),
        Expanded(
          child: DropdownButton<DeadzoneShape>(
            value: _currentConfig.shape,
            isExpanded: true,
            items: DeadzoneShape.values.map((shape) {
              return DropdownMenuItem(
                value: shape,
                child: Row(
                  children: [
                    _getShapeIcon(shape),
                    const SizedBox(width: 8),
                    Text(_getShapeDisplayName(shape)),
                  ],
                ),
              );
            }).toList(),
            onChanged: (shape) {
              if (shape != null) {
                _updateConfig(_currentConfig.copyWith(shape: shape));
              }
            },
          ),
        ),
      ],
    );
  }

  String _getShapeDisplayName(DeadzoneShape shape) {
    switch (shape) {
      case DeadzoneShape.rect:
        return 'Rectangle (independent axes)';
      case DeadzoneShape.ellipse:
        return 'Ellipse (smooth boundary)';
    }
  }

  Widget _getShapeIcon(DeadzoneShape shape) {
    IconData iconData;
    switch (shape) {
      case DeadzoneShape.rect:
        iconData = Icons.crop_din;
        break;
      case DeadzoneShape.ellipse:
        iconData = Icons.circle_outlined;
        break;
    }

    return Icon(
      iconData,
      size: 24,
      color: Theme.of(context).colorScheme.primary,
    );
  }

  Widget _buildVarianceTrackingSelection() {
    return Row(
      children: [
        const Text('Variance Tracking:', style: TextStyle(fontWeight: FontWeight.w500)),
        const SizedBox(width: 16),
        Expanded(
          child: DropdownButton<DeadzoneVarianceTracking>(
            value: _currentConfig.varianceTracking,
            isExpanded: true,
            items: DeadzoneVarianceTracking.values.map((tracking) {
              return DropdownMenuItem(
                value: tracking,
                child: Text(_getVarianceTrackingDisplayName(tracking)),
              );
            }).toList(),
            onChanged: (tracking) {
              if (tracking != null) {
                _updateConfig(_currentConfig.copyWith(varianceTracking: tracking));
              }
            },
          ),
        ),
      ],
    );
  }

  String _getVarianceTrackingDisplayName(DeadzoneVarianceTracking tracking) {
    switch (tracking) {
      case DeadzoneVarianceTracking.perExercise:
        return 'Per Exercise';
      case DeadzoneVarianceTracking.perSegment:
        return 'Per Segment';
      case DeadzoneVarianceTracking.perMetronomePhase:
        return 'Per Metronome Phase';
    }
  }

  Widget _buildAxisConfigurations() {
    // Get effective configs for display
    final sharedConfig = _currentConfig.shared?.config;
    final pitchConfig = _currentConfig.effectivePitch;
    final rollConfig = _currentConfig.effectiveRoll;

    return Column(
      crossAxisAlignment: CrossAxisAlignment.start,
      children: [
        // Toggle for separate pitch/roll configuration
        Row(
          children: [
            Checkbox(
              value: _useSeparatePitchRoll,
              onChanged: (value) {
                setState(() {
                  _useSeparatePitchRoll = value ?? false;
                });
                if (_useSeparatePitchRoll) {
                  // Switch to explicit pitch/roll configs
                  final baseConfig = sharedConfig ?? DeadzoneAxisConfig.adaptive(initSizeDeg: 4.0);
                  _updateConfig(DeadzoneConfig.explicit(
                    pitch: baseConfig,
                    roll: baseConfig,
                    shape: _currentConfig.shape,
                    varianceTracking: _currentConfig.varianceTracking,
                  ));
                } else {
                  // Switch to shared config - preserve which axes were enabled
                  final baseConfig = pitchConfig ?? rollConfig ?? DeadzoneAxisConfig.adaptive(initSizeDeg: 4.0);

                  // Determine which axes were enabled in the current config
                  final enabledAxes = <DeadzoneAxis>[];
                  if (_currentConfig.pitchEnabled) enabledAxes.add(DeadzoneAxis.pitch);
                  if (_currentConfig.rollEnabled) enabledAxes.add(DeadzoneAxis.roll);
                  if (_currentConfig.yawEnabled) enabledAxes.add(DeadzoneAxis.yaw);

                  _updateConfig(DeadzoneConfig.shared(
                    config: baseConfig,
                    applyTo: enabledAxes.isEmpty ? null : enabledAxes,
                    shape: _currentConfig.shape,
                    varianceTracking: _currentConfig.varianceTracking,
                  ));
                }
              },
            ),
            const Text('Use separate pitch and roll configuration'),
          ],
        ),
        const SizedBox(height: 12),

        if (_useSeparatePitchRoll) ...[
          // Separate pitch and roll cards
          if (pitchConfig != null)
            _buildAxisCard('Pitch Axis', pitchConfig, (axis) {
              _updateConfigDebounced(_currentConfig.copyWith(pitch: axis));
            }),
          const SizedBox(height: 16),
          if (rollConfig != null)
            _buildAxisCard('Roll Axis', rollConfig, (axis) {
              _updateConfigDebounced(_currentConfig.copyWith(roll: axis));
            }),
        ] else ...[
          // Axis selection for shared config
          AxisInputSelector.deadzoneAxes(
            selectedAxes: _currentConfig.shared?.applyTo ?? DeadzoneAxis.values.toList(),
            onChanged: (axes) {
              final baseConfig = sharedConfig ?? DeadzoneAxisConfig.adaptive(initSizeDeg: 4.0);
              _updateConfig(DeadzoneConfig.shared(
                config: baseConfig,
                applyTo: axes.isEmpty ? null : axes,
                shape: _currentConfig.shape,
                varianceTracking: _currentConfig.varianceTracking,
              ));
            },
          ),
          const SizedBox(height: 12),
          // Shared config for selected axes
          if (sharedConfig != null)
            _buildAxisCard('Shared Configuration', sharedConfig, (axis) {
              // Preserve apply_to from current shared config
              final applyTo = _currentConfig.shared?.applyTo;
              _updateConfigDebounced(DeadzoneConfig.shared(
                config: axis,
                applyTo: applyTo?.isEmpty ?? true ? null : applyTo,
                shape: _currentConfig.shape,
                varianceTracking: _currentConfig.varianceTracking,
              ));
            }),
        ],
      ],
    );
  }

  Widget _buildAxisCard(
    String title,
    DeadzoneAxisConfig axis,
    ValueChanged<DeadzoneAxisConfig> onChanged,
  ) {
    return Container(
      padding: const EdgeInsets.all(12),
      decoration: BoxDecoration(
        border: Border.all(color: Colors.grey.shade300),
        borderRadius: BorderRadius.circular(8),
      ),
      child: Column(
        crossAxisAlignment: CrossAxisAlignment.start,
        children: [
          Text(
            title,
            style: const TextStyle(fontSize: 14, fontWeight: FontWeight.w600),
          ),
          const SizedBox(height: 12),
          _buildModeSelection(axis, onChanged),
          const SizedBox(height: 12),
          _buildAxisControls(axis, onChanged),
        ],
      ),
    );
  }

  Widget _buildModeSelection(
    DeadzoneAxisConfig axis,
    ValueChanged<DeadzoneAxisConfig> onChanged,
  ) {
    return Row(
      children: [
        const Text('Mode:', style: TextStyle(fontSize: 12)),
        const SizedBox(width: 12),
        SegmentedButton<DeadzoneMode>(
          segments: const [
            ButtonSegment(value: DeadzoneMode.static, label: Text('Static')),
            ButtonSegment(value: DeadzoneMode.adaptive, label: Text('Adaptive')),
          ],
          selected: {axis.mode},
          onSelectionChanged: (modes) {
            final newMode = modes.first;
            if (newMode == DeadzoneMode.static) {
              onChanged(DeadzoneAxisConfig.static(
                initSizeDeg: axis.initialSizeDeg,
                transitionMs: axis.transitionMs,
              ));
            } else {
              onChanged(DeadzoneAxisConfig.adaptive(
                initSizeDeg: axis.initialSizeDeg,
                transitionMs: axis.transitionMs,
              ));
            }
          },
        ),
      ],
    );
  }

  Widget _buildAxisControls(
    DeadzoneAxisConfig axis,
    ValueChanged<DeadzoneAxisConfig> onChanged,
  ) {
    if (axis.mode == DeadzoneMode.static) {
      return _buildStaticControls(axis, onChanged);
    } else {
      return _buildAdaptiveControls(axis, onChanged);
    }
  }

  Widget _buildStaticControls(
    DeadzoneAxisConfig axis,
    ValueChanged<DeadzoneAxisConfig> onChanged,
  ) {
    final staticConfig = axis.staticConfig!;
    final hasTransition = axis.transitionMs > 0;

    return Column(
      children: [
        _buildParameterField(
          label: hasTransition ? 'Initial Size' : 'Size',
          value: staticConfig.sizeDeg.init,
          min: 0.1,
          max: 25.0,
          decimals: 2,
          suffix: '°',
          onChanged: (value) {
            onChanged(DeadzoneAxisConfig.static(
              initSizeDeg: value,
              targetSizeDeg: hasTransition ? staticConfig.sizeDeg.target : null,
              transitionMs: axis.transitionMs,
            ));
          },
        ),
        const SizedBox(height: 8),
        _buildParameterField(
          label: 'Transition Duration',
          value: axis.transitionMs.toDouble(),
          min: 0,
          max: 60000,
          decimals: 0,
          suffix: ' ms',
          helpText: 'Time to transition from init to target',
          onChanged: (value) {
            onChanged(DeadzoneAxisConfig.static(
              initSizeDeg: staticConfig.sizeDeg.init,
              targetSizeDeg: value.round() > 0 ? staticConfig.sizeDeg.target : null,
              transitionMs: value.round(),
            ));
          },
        ),
        // Only show target size when transition duration > 0
        if (hasTransition) ...[
          const SizedBox(height: 8),
          _buildParameterField(
            label: 'Target Size',
            value: staticConfig.sizeDeg.effectiveTarget,
            min: 0.1,
            max: 25.0,
            decimals: 2,
            suffix: '°',
            helpText: 'Target size after transition',
            onChanged: (value) {
              onChanged(DeadzoneAxisConfig.static(
                initSizeDeg: staticConfig.sizeDeg.init,
                targetSizeDeg: value,
                transitionMs: axis.transitionMs,
              ));
            },
          ),
        ],
      ],
    );
  }

  Widget _buildAdaptiveControls(
    DeadzoneAxisConfig axis,
    ValueChanged<DeadzoneAxisConfig> onChanged,
  ) {
    final adaptiveConfig = axis.adaptiveConfig!;
    final hasTransition = axis.transitionMs > 0;

    return Column(
      children: [
        _buildParameterField(
          label: 'Initial Size',
          value: adaptiveConfig.initSizeDeg,
          min: 0.1,
          max: 25.0,
          decimals: 1,
          suffix: '°',
          onChanged: (value) {
            onChanged(DeadzoneAxisConfig.adaptive(
              initSizeDeg: value,
              sdFactorInit: adaptiveConfig.sdFactor.init,
              sdFactorTarget: hasTransition ? adaptiveConfig.sdFactor.target : null,
              emaTcMsInit: adaptiveConfig.emaTcMs.init,
              emaTcMsTarget: hasTransition ? adaptiveConfig.emaTcMs.target : null,
              sizeBoundsMin: adaptiveConfig.sizeBoundsDeg.min,
              sizeBoundsMax: adaptiveConfig.sizeBoundsDeg.max,
              transitionMs: axis.transitionMs,
            ));
          },
        ),
        const SizedBox(height: 8),
        _buildParameterField(
          label: hasTransition ? 'SD Factor (Init)' : 'SD Factor',
          value: adaptiveConfig.sdFactor.init,
          min: 0.3,
          max: 5.0,
          decimals: 2,
          suffix: 'x',
          helpText: 'Multiplier for standard deviation',
          onChanged: (value) {
            onChanged(DeadzoneAxisConfig.adaptive(
              initSizeDeg: adaptiveConfig.initSizeDeg,
              sdFactorInit: value,
              sdFactorTarget: hasTransition ? adaptiveConfig.sdFactor.target : null,
              emaTcMsInit: adaptiveConfig.emaTcMs.init,
              emaTcMsTarget: hasTransition ? adaptiveConfig.emaTcMs.target : null,
              sizeBoundsMin: adaptiveConfig.sizeBoundsDeg.min,
              sizeBoundsMax: adaptiveConfig.sizeBoundsDeg.max,
              transitionMs: axis.transitionMs,
            ));
          },
        ),
        const SizedBox(height: 8),
        _buildParameterField(
          label: hasTransition ? 'EMA Time Constant (Init)' : 'EMA Time Constant',
          value: adaptiveConfig.emaTcMs.init,
          min: 10,
          max: 60000,
          decimals: 0,
          suffix: ' ms',
          helpText: 'Response time for variance tracking',
          onChanged: (value) {
            onChanged(DeadzoneAxisConfig.adaptive(
              initSizeDeg: adaptiveConfig.initSizeDeg,
              sdFactorInit: adaptiveConfig.sdFactor.init,
              sdFactorTarget: hasTransition ? adaptiveConfig.sdFactor.target : null,
              emaTcMsInit: value,
              emaTcMsTarget: hasTransition ? adaptiveConfig.emaTcMs.target : null,
              sizeBoundsMin: adaptiveConfig.sizeBoundsDeg.min,
              sizeBoundsMax: adaptiveConfig.sizeBoundsDeg.max,
              transitionMs: axis.transitionMs,
            ));
          },
        ),
        const SizedBox(height: 8),
        _buildParameterField(
          label: 'Min Size Bound',
          value: adaptiveConfig.sizeBoundsDeg.min,
          min: 0.1,
          max: 10.0,
          decimals: 1,
          suffix: '°',
          helpText: 'Minimum adaptive deadzone size',
          onChanged: (value) {
            onChanged(DeadzoneAxisConfig.adaptive(
              initSizeDeg: adaptiveConfig.initSizeDeg,
              sdFactorInit: adaptiveConfig.sdFactor.init,
              sdFactorTarget: hasTransition ? adaptiveConfig.sdFactor.target : null,
              emaTcMsInit: adaptiveConfig.emaTcMs.init,
              emaTcMsTarget: hasTransition ? adaptiveConfig.emaTcMs.target : null,
              sizeBoundsMin: value,
              sizeBoundsMax: adaptiveConfig.sizeBoundsDeg.max,
              transitionMs: axis.transitionMs,
            ));
          },
        ),
        const SizedBox(height: 8),
        _buildParameterField(
          label: 'Max Size Bound',
          value: adaptiveConfig.sizeBoundsDeg.max,
          min: 1.0,
          max: 25.0,
          decimals: 1,
          suffix: '°',
          helpText: 'Maximum adaptive deadzone size',
          onChanged: (value) {
            onChanged(DeadzoneAxisConfig.adaptive(
              initSizeDeg: adaptiveConfig.initSizeDeg,
              sdFactorInit: adaptiveConfig.sdFactor.init,
              sdFactorTarget: hasTransition ? adaptiveConfig.sdFactor.target : null,
              emaTcMsInit: adaptiveConfig.emaTcMs.init,
              emaTcMsTarget: hasTransition ? adaptiveConfig.emaTcMs.target : null,
              sizeBoundsMin: adaptiveConfig.sizeBoundsDeg.min,
              sizeBoundsMax: value,
              transitionMs: axis.transitionMs,
            ));
          },
        ),
        const SizedBox(height: 8),
        _buildParameterField(
          label: 'Transition Duration',
          value: axis.transitionMs.toDouble(),
          min: 0,
          max: 60000,
          decimals: 0,
          suffix: ' ms',
          helpText: 'Time to transition from init to target values',
          onChanged: (value) {
            final newTransitionMs = value.round();
            onChanged(DeadzoneAxisConfig.adaptive(
              initSizeDeg: adaptiveConfig.initSizeDeg,
              sdFactorInit: adaptiveConfig.sdFactor.init,
              sdFactorTarget: newTransitionMs > 0 ? adaptiveConfig.sdFactor.target : null,
              emaTcMsInit: adaptiveConfig.emaTcMs.init,
              emaTcMsTarget: newTransitionMs > 0 ? adaptiveConfig.emaTcMs.target : null,
              sizeBoundsMin: adaptiveConfig.sizeBoundsDeg.min,
              sizeBoundsMax: adaptiveConfig.sizeBoundsDeg.max,
              transitionMs: newTransitionMs,
            ));
          },
        ),
        // Only show target values when transition duration > 0
        if (hasTransition) ...[
          const SizedBox(height: 8),
          _buildParameterField(
            label: 'SD Factor (Target)',
            value: adaptiveConfig.sdFactor.effectiveTarget,
            min: 0.3,
            max: 5.0,
            decimals: 2,
            suffix: 'x',
            onChanged: (value) {
              onChanged(DeadzoneAxisConfig.adaptive(
                initSizeDeg: adaptiveConfig.initSizeDeg,
                sdFactorInit: adaptiveConfig.sdFactor.init,
                sdFactorTarget: value,
                emaTcMsInit: adaptiveConfig.emaTcMs.init,
                emaTcMsTarget: adaptiveConfig.emaTcMs.target,
                sizeBoundsMin: adaptiveConfig.sizeBoundsDeg.min,
                sizeBoundsMax: adaptiveConfig.sizeBoundsDeg.max,
                transitionMs: axis.transitionMs,
              ));
            },
          ),
          const SizedBox(height: 8),
          _buildParameterField(
            label: 'EMA Time Constant (Target)',
            value: adaptiveConfig.emaTcMs.effectiveTarget,
            min: 10,
            max: 60000,
            decimals: 0,
            suffix: ' ms',
            onChanged: (value) {
              onChanged(DeadzoneAxisConfig.adaptive(
                initSizeDeg: adaptiveConfig.initSizeDeg,
                sdFactorInit: adaptiveConfig.sdFactor.init,
                sdFactorTarget: adaptiveConfig.sdFactor.target,
                emaTcMsInit: adaptiveConfig.emaTcMs.init,
                emaTcMsTarget: value,
                sizeBoundsMin: adaptiveConfig.sizeBoundsDeg.min,
                sizeBoundsMax: adaptiveConfig.sizeBoundsDeg.max,
                transitionMs: axis.transitionMs,
              ));
            },
          ),
        ],
      ],
    );
  }

  Widget _buildParameterField({
    required String label,
    required double value,
    required double min,
    required double max,
    required int decimals,
    required String suffix,
    String? helpText,
    required ValueChanged<double> onChanged,
  }) {
    return Column(
      crossAxisAlignment: CrossAxisAlignment.start,
      children: [
        Row(
          children: [
            Text(label, style: const TextStyle(fontSize: 12)),
            const Spacer(),
            Text(
              '${value.toStringAsFixed(decimals)}$suffix',
              style: TextStyle(
                fontSize: 12,
                fontWeight: FontWeight.w500,
                color: Theme.of(context).colorScheme.primary,
              ),
            ),
          ],
        ),
        const SizedBox(height: 4),
        SliderTheme(
          data: SliderTheme.of(context).copyWith(
            trackHeight: 2.0,
            thumbShape: const RoundSliderThumbShape(enabledThumbRadius: 6.0),
            overlayShape: const RoundSliderOverlayShape(overlayRadius: 12.0),
          ),
          child: Slider(
            value: value.clamp(min, max),
            min: min,
            max: max,
            divisions: _getSliderDivisions(min, max, decimals),
            onChanged: (newValue) {
              final roundedValue = _roundToDecimals(newValue, decimals);
              onChanged(roundedValue);
            },
          ),
        ),
        if (helpText != null)
          Text(
            helpText,
            style: TextStyle(fontSize: 10, color: Colors.grey.shade600),
          ),
      ],
    );
  }

  int? _getSliderDivisions(double min, double max, int decimals) {
    final range = max - min;
    double step;
    if (decimals == 0) {
      step = 1.0;
    } else if (decimals == 1 || decimals == 2) {
      // 0.05 steps for both 1 and 2 decimal display
      step = 0.05;
    } else {
      step = 0.001;
    }

    final divisions = (range / step).round();
    if (divisions > 500) return 500;
    if (divisions < 10) return null;
    return divisions;
  }

  double _roundToDecimals(double value, int decimals) {
    if (decimals == 0) return value.round().toDouble();
    if (decimals == 1 || decimals == 2) {
      // Round to 0.05 for degree-based fields
      return (value * 20).round() / 20;
    }
    final factor = [1.0, 10.0, 100.0, 1000.0][decimals.clamp(0, 3)];
    return (value * factor).round() / factor;
  }
}
