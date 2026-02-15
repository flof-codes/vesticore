import 'package:flutter/material.dart';
import 'dart:async';
import '../../models/haptic_config.dart';
import '../../models/audio_config.dart' show AxisType;

/// Widget for configuring haptic feedback parameters
class HapticConfigPanel extends StatefulWidget {
  /// Current haptic configuration (null = disabled)
  final HapticConfig? config;

  /// Callback when configuration changes (null = disabled)
  final ValueChanged<HapticConfig?> onConfigChanged;

  /// Whether the panel is enabled for editing
  final bool enabled;

  /// Whether to show the internal enable toggle (false when parent manages enable state)
  final bool showEnableToggle;

  const HapticConfigPanel({
    super.key,
    required this.config,
    required this.onConfigChanged,
    this.enabled = true,
    this.showEnableToggle = true,
  });

  @override
  State<HapticConfigPanel> createState() => _HapticConfigPanelState();
}

class _HapticConfigPanelState extends State<HapticConfigPanel> {
  late HapticConfig _currentConfig;
  late bool _isEnabled;

  // Debounce timer for slider changes
  Timer? _debounceTimer;
  static const _debounceDuration = Duration(milliseconds: 300);

  @override
  void initState() {
    super.initState();
    _isEnabled = widget.config != null;
    _currentConfig = widget.config ?? HapticConfig.defaults();
  }

  @override
  void didUpdateWidget(HapticConfigPanel oldWidget) {
    super.didUpdateWidget(oldWidget);
    if (widget.config != oldWidget.config) {
      _isEnabled = widget.config != null;
      _currentConfig = widget.config ?? HapticConfig.defaults();
    }
  }

  @override
  void dispose() {
    _debounceTimer?.cancel();
    super.dispose();
  }

  void _updateConfig(HapticConfig newConfig) {
    setState(() {
      _currentConfig = newConfig;
    });
    if (_isEnabled) {
      widget.onConfigChanged(newConfig);
    }
  }

  void _updateConfigDebounced(HapticConfig newConfig) {
    setState(() {
      _currentConfig = newConfig;
    });

    _debounceTimer?.cancel();
    _debounceTimer = Timer(_debounceDuration, () {
      if (_isEnabled) {
        widget.onConfigChanged(newConfig);
      }
    });
  }

  void _toggleEnabled(bool enabled) {
    setState(() {
      _isEnabled = enabled;
    });
    widget.onConfigChanged(enabled ? _currentConfig : null);
  }

  @override
  Widget build(BuildContext context) {
    // When showEnableToggle is false, show config directly (parent manages enable state)
    final showConfig = widget.showEnableToggle ? _isEnabled : true;

    return Column(
      crossAxisAlignment: CrossAxisAlignment.start,
      children: [
        if (widget.showEnableToggle) _buildEnableToggle(),
        if (showConfig) ...[
          if (widget.showEnableToggle) const SizedBox(height: 12),
          _buildModeDropdown(),
          const SizedBox(height: 12),
          _buildInputAxisDropdown(),
          const SizedBox(height: 8),
          _buildInvertToggle(),
          if (_currentConfig.mode == HapticMode.linear) ...[
            const SizedBox(height: 12),
            _buildSaturationSlider(),
          ],
          const SizedBox(height: 12),
          _buildIntensitySlider(),
        ],
      ],
    );
  }

  Widget _buildEnableToggle() {
    return SwitchListTile(
      title: const Text(
        'Haptic Feedback',
        style: TextStyle(fontSize: 16, fontWeight: FontWeight.bold),
      ),
      value: _isEnabled,
      onChanged: widget.enabled ? _toggleEnabled : null,
      contentPadding: EdgeInsets.zero,
    );
  }

  Widget _buildModeDropdown() {
    return Row(
      children: [
        const Text('Mode: ', style: TextStyle(fontWeight: FontWeight.w500)),
        const SizedBox(width: 8),
        Expanded(
          child: DropdownButton<HapticMode>(
            value: _currentConfig.mode,
            isExpanded: true,
            onChanged: widget.enabled
                ? (mode) {
                    if (mode != null) {
                      _updateConfig(_currentConfig.copyWith(mode: mode));
                    }
                  }
                : null,
            items: HapticMode.values.map((mode) {
              return DropdownMenuItem(
                value: mode,
                child: Text(mode.displayName),
              );
            }).toList(),
          ),
        ),
      ],
    );
  }

  Widget _buildInputAxisDropdown() {
    return Row(
      children: [
        const Text('Input Axis: ',
            style: TextStyle(fontWeight: FontWeight.w500)),
        const SizedBox(width: 8),
        Expanded(
          child: DropdownButton<AxisType>(
            value: _currentConfig.input,
            isExpanded: true,
            onChanged: widget.enabled
                ? (axis) {
                    if (axis != null) {
                      _updateConfig(_currentConfig.copyWith(input: axis));
                    }
                  }
                : null,
            items: AxisType.values.map((axis) {
              return DropdownMenuItem(
                value: axis,
                child: Text(axis.name.toUpperCase()),
              );
            }).toList(),
          ),
        ),
      ],
    );
  }

  Widget _buildInvertToggle() {
    return Row(
      children: [
        const Text('Invert: ', style: TextStyle(fontWeight: FontWeight.w500)),
        const SizedBox(width: 8),
        Switch(
          value: _currentConfig.invert,
          onChanged: widget.enabled
              ? (invert) {
                  _updateConfig(_currentConfig.copyWith(invert: invert));
                }
              : null,
        ),
      ],
    );
  }

  Widget _buildSaturationSlider() {
    return Column(
      crossAxisAlignment: CrossAxisAlignment.start,
      children: [
        Text(
          'Saturation: ${_currentConfig.saturationDeg.toStringAsFixed(1)}°',
          style: const TextStyle(fontWeight: FontWeight.w500),
        ),
        Slider(
          value: _currentConfig.saturationDeg.clamp(1.0, 45.0),
          min: 1.0,
          max: 45.0,
          divisions: 44,
          onChanged: widget.enabled
              ? (value) {
                  _updateConfigDebounced(
                      _currentConfig.copyWith(saturationDeg: value));
                }
              : null,
        ),
        const Text(
          'Angle at which motor reaches max intensity',
          style: TextStyle(fontSize: 12, color: Colors.grey),
        ),
      ],
    );
  }

  Widget _buildIntensitySlider() {
    return Column(
      crossAxisAlignment: CrossAxisAlignment.start,
      children: [
        Text(
          'Max Intensity: ${(_currentConfig.maxIntensity * 100).toInt()}%',
          style: const TextStyle(fontWeight: FontWeight.w500),
        ),
        Slider(
          value: _currentConfig.maxIntensity.clamp(0.0, 1.0),
          min: 0.0,
          max: 1.0,
          divisions: 20,
          onChanged: widget.enabled
              ? (value) {
                  _updateConfigDebounced(
                      _currentConfig.copyWith(maxIntensity: value));
                }
              : null,
        ),
      ],
    );
  }
}
