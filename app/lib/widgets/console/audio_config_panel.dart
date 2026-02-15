import 'package:flutter/material.dart';
import 'dart:async';
import '../../models/audio_config.dart';
import 'axis_input_selector.dart';

/// Widget for configuring audio parameters with axis mapping and curve selection
class AudioConfigPanel extends StatefulWidget {
  /// Current audio configuration
  final AudioConfig config;

  /// Callback when configuration changes
  final ValueChanged<AudioConfig> onConfigChanged;

  /// Whether the panel is enabled
  final bool enabled;

  const AudioConfigPanel({
    super.key,
    required this.config,
    required this.onConfigChanged,
    this.enabled = true,
  });

  @override
  State<AudioConfigPanel> createState() => _AudioConfigPanelState();
}

class _AudioConfigPanelState extends State<AudioConfigPanel> {
  late AudioConfig _currentConfig;

  // Debounce timer for slider changes
  Timer? _debounceTimer;
  static const _debounceDuration = Duration(milliseconds: 300);

  @override
  void initState() {
    super.initState();
    _currentConfig = widget.config;
  }

  @override
  void didUpdateWidget(AudioConfigPanel oldWidget) {
    super.didUpdateWidget(oldWidget);
    if (widget.config != oldWidget.config) {
      _currentConfig = widget.config;
    }
  }

  @override
  void dispose() {
    _debounceTimer?.cancel();
    super.dispose();
  }

  void _updateConfig(AudioConfig newConfig) {
    setState(() {
      _currentConfig = newConfig;
    });
    widget.onConfigChanged(newConfig);
  }

  void _updateConfigDebounced(AudioConfig newConfig) {
    setState(() {
      _currentConfig = newConfig;
    });

    _debounceTimer?.cancel();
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
          'Audio Configuration',
          style: TextStyle(fontSize: 16, fontWeight: FontWeight.bold),
        ),
        const SizedBox(height: 12),
        _buildGainSlider(),
        const SizedBox(height: 16),
        _buildSmoothingSlider(),
        const SizedBox(height: 16),
        _buildFrequencySection(),
        const SizedBox(height: 16),
        _buildStereoBalanceSection(),
        const SizedBox(height: 16),
        _buildAmplitudeSection(),
        const SizedBox(height: 16),
        _buildTimbreSection(),
        const SizedBox(height: 16),
        _buildPulseSection(),
      ],
    );
  }

  Widget _buildGainSlider() {
    return Column(
      crossAxisAlignment: CrossAxisAlignment.start,
      children: [
        Text(
          'Gain: ${_currentConfig.gain.toStringAsFixed(1)}x',
          style: const TextStyle(fontWeight: FontWeight.w500),
        ),
        Slider(
          value: _currentConfig.gain.clamp(0.5, 3.0),
          min: 0.5,
          max: 3.0,
          divisions: 25,
          onChanged: widget.enabled
              ? (value) {
                  _updateConfigDebounced(_currentConfig.copyWith(gain: value));
                }
              : null,
        ),
      ],
    );
  }

  Widget _buildSmoothingSlider() {
    return Column(
      crossAxisAlignment: CrossAxisAlignment.start,
      children: [
        Text(
          'Smoothing: ${_currentConfig.smoothingMs.toStringAsFixed(2)} ms',
          style: const TextStyle(fontWeight: FontWeight.w500),
        ),
        Slider(
          value: _currentConfig.smoothingMs.clamp(0.1, 2.0),
          min: 0.1,
          max: 2.0,
          divisions: 19,
          onChanged: widget.enabled
              ? (value) {
                  _updateConfigDebounced(
                      _currentConfig.copyWith(smoothingMs: value));
                }
              : null,
        ),
      ],
    );
  }

  Widget _buildFrequencySection() {
    final frequency = _currentConfig.frequency ?? FrequencyParameter.defaults();

    return Column(
      crossAxisAlignment: CrossAxisAlignment.start,
      children: [
        const Text(
          'Frequency',
          style: TextStyle(fontWeight: FontWeight.w500),
        ),
        const SizedBox(height: 8),
        AxisInputSelector.audioInputs(
          inputs: frequency.inputs,
          onChanged: (inputs) {
            _updateConfig(_currentConfig.copyWith(
              frequency: frequency.copyWith(inputs: inputs),
            ));
          },
          enabled: widget.enabled,
        ),
        const SizedBox(height: 8),
        Row(
          children: [
            Expanded(
              child: Column(
                crossAxisAlignment: CrossAxisAlignment.start,
                children: [
                  Text('Base: ${frequency.baseHz.toInt()} Hz'),
                  Slider(
                    value: frequency.baseHz.clamp(100, 1000),
                    min: 100,
                    max: 1000,
                    divisions: 18,
                    onChanged: widget.enabled
                        ? (value) {
                            _updateConfigDebounced(_currentConfig.copyWith(
                              frequency: frequency.copyWith(
                                baseHz: value,
                                // Keep minHz in sync if bidirectional is disabled
                                minHz: frequency.isBidirectional
                                    ? frequency.minHz
                                    : value,
                              ),
                            ));
                          }
                        : null,
                  ),
                ],
              ),
            ),
            const SizedBox(width: 16),
            Expanded(
              child: Column(
                crossAxisAlignment: CrossAxisAlignment.start,
                children: [
                  Text('Max: ${frequency.maxHz.toInt()} Hz'),
                  Slider(
                    value: frequency.maxHz.clamp(500, 10000),
                    min: 500,
                    max: 10000,
                    divisions: 95,
                    onChanged: widget.enabled
                        ? (value) {
                            _updateConfigDebounced(_currentConfig.copyWith(
                              frequency: frequency.copyWith(maxHz: value),
                            ));
                          }
                        : null,
                  ),
                ],
              ),
            ),
          ],
        ),
        const SizedBox(height: 8),
        Row(
          children: [
            Checkbox(
              value: frequency.isBidirectional,
              onChanged: widget.enabled
                  ? (value) {
                      _updateConfig(_currentConfig.copyWith(
                        frequency: frequency.copyWith(
                          minHz: value == true ? 200.0 : frequency.baseHz,
                        ),
                      ));
                    }
                  : null,
            ),
            const Text('Bidirectional'),
            if (frequency.isBidirectional) ...[
              const SizedBox(width: 16),
              Expanded(
                child: Column(
                  crossAxisAlignment: CrossAxisAlignment.start,
                  children: [
                    Text('Min: ${frequency.minHz.toInt()} Hz'),
                    Slider(
                      value: frequency.minHz.clamp(20, frequency.baseHz),
                      min: 20,
                      max: frequency.baseHz,
                      divisions: ((frequency.baseHz - 20) / 10).round().clamp(1, 100),
                      onChanged: widget.enabled
                          ? (value) {
                              _updateConfigDebounced(_currentConfig.copyWith(
                                frequency: frequency.copyWith(minHz: value),
                              ));
                            }
                          : null,
                    ),
                  ],
                ),
              ),
            ],
          ],
        ),
        const SizedBox(height: 8),
        Column(
          crossAxisAlignment: CrossAxisAlignment.start,
          children: [
            Text('Hz per Degree: ${frequency.hzPerDeg.toInt()}'),
            Slider(
              value: frequency.hzPerDeg.clamp(10, 200),
              min: 10,
              max: 200,
              divisions: 19,
              onChanged: widget.enabled
                  ? (value) {
                      _updateConfigDebounced(_currentConfig.copyWith(
                        frequency: frequency.copyWith(hzPerDeg: value),
                      ));
                    }
                  : null,
            ),
          ],
        ),
        const SizedBox(height: 8),
        Row(
          children: [
            Expanded(
              child: _buildCurveDropdown(
                'Curve',
                frequency.curve,
                CurveType.values,
                (curve) {
                  _updateConfig(_currentConfig.copyWith(
                    frequency: frequency.copyWith(curve: curve),
                  ));
                },
              ),
            ),
            if (frequency.inputs.length > 1) ...[
              const SizedBox(width: 16),
              Expanded(
                child: _buildAggregationDropdown(
                  'Aggregation',
                  frequency.aggregation,
                  AggregationType.values,
                  (agg) {
                    _updateConfig(_currentConfig.copyWith(
                      frequency: frequency.copyWith(aggregation: agg),
                    ));
                  },
                ),
              ),
            ],
          ],
        ),
      ],
    );
  }

  Widget _buildStereoBalanceSection() {
    final stereo =
        _currentConfig.stereoBalance ?? StereoBalanceParameter.defaults();

    return Column(
      crossAxisAlignment: CrossAxisAlignment.start,
      children: [
        const Text(
          'Stereo Balance',
          style: TextStyle(fontWeight: FontWeight.w500),
        ),
        const SizedBox(height: 8),
        AxisInputSelector.audioInputs(
          inputs: stereo.inputs,
          onChanged: (inputs) {
            _updateConfig(_currentConfig.copyWith(
              stereoBalance: stereo.copyWith(inputs: inputs),
            ));
          },
          enabled: widget.enabled,
        ),
        const SizedBox(height: 8),
        Column(
          crossAxisAlignment: CrossAxisAlignment.start,
          children: [
            Text(
                'Full Pan: ${stereo.fullPanDeg.toStringAsFixed(1)}° (0 = hard pan)'),
            Slider(
              value: stereo.fullPanDeg.clamp(0, 45),
              min: 0,
              max: 45,
              divisions: 90,
              onChanged: widget.enabled
                  ? (value) {
                      _updateConfigDebounced(_currentConfig.copyWith(
                        stereoBalance: stereo.copyWith(fullPanDeg: value),
                      ));
                    }
                  : null,
            ),
          ],
        ),
        const SizedBox(height: 8),
        Row(
          children: [
            Expanded(
              child: _buildCenterBehaviorDropdown(
                'Center',
                stereo.centerBehavior,
                CenterBehavior.values,
                (behavior) {
                  _updateConfig(_currentConfig.copyWith(
                    stereoBalance: stereo.copyWith(centerBehavior: behavior),
                  ));
                },
              ),
            ),
            if (stereo.inputs.length > 1) ...[
              const SizedBox(width: 16),
              Expanded(
                child: _buildAggregationDropdown(
                  'Aggregation',
                  stereo.aggregation,
                  AggregationType.values,
                  (agg) {
                    _updateConfig(_currentConfig.copyWith(
                      stereoBalance: stereo.copyWith(aggregation: agg),
                    ));
                  },
                ),
              ),
            ],
          ],
        ),
      ],
    );
  }

  Widget _buildAmplitudeSection() {
    final amplitude =
        _currentConfig.amplitude ?? AmplitudeParameter.defaults();

    return Column(
      crossAxisAlignment: CrossAxisAlignment.start,
      children: [
        const Text(
          'Amplitude',
          style: TextStyle(fontWeight: FontWeight.w500),
        ),
        const SizedBox(height: 8),
        AxisInputSelector.audioInputs(
          inputs: amplitude.inputs,
          onChanged: (inputs) {
            _updateConfig(_currentConfig.copyWith(
              amplitude: amplitude.copyWith(inputs: inputs),
            ));
          },
          enabled: widget.enabled,
        ),
        const SizedBox(height: 8),
        Row(
          children: [
            Expanded(
              child: Column(
                crossAxisAlignment: CrossAxisAlignment.start,
                children: [
                  Text('Base: ${amplitude.base.toStringAsFixed(2)}'),
                  Slider(
                    value: amplitude.base.clamp(0, 1),
                    min: 0,
                    max: 1,
                    divisions: 20,
                    onChanged: widget.enabled
                        ? (value) {
                            _updateConfigDebounced(_currentConfig.copyWith(
                              amplitude: amplitude.copyWith(base: value),
                            ));
                          }
                        : null,
                  ),
                ],
              ),
            ),
            const SizedBox(width: 16),
            Expanded(
              child: Column(
                crossAxisAlignment: CrossAxisAlignment.start,
                children: [
                  Text('Saturation: ${amplitude.saturationDeg.toInt()}°'),
                  Slider(
                    value: amplitude.saturationDeg.clamp(1, 45),
                    min: 1,
                    max: 45,
                    divisions: 44,
                    onChanged: widget.enabled
                        ? (value) {
                            _updateConfigDebounced(_currentConfig.copyWith(
                              amplitude: amplitude.copyWith(saturationDeg: value),
                            ));
                          }
                        : null,
                  ),
                ],
              ),
            ),
          ],
        ),
        const SizedBox(height: 8),
        Row(
          children: [
            if (amplitude.inputs.length > 1) ...[
              Expanded(
                child: _buildAggregationDropdown(
                  'Aggregation',
                  amplitude.aggregation,
                  AggregationType.values,
                  (agg) {
                    _updateConfig(_currentConfig.copyWith(
                      amplitude: amplitude.copyWith(aggregation: agg),
                    ));
                  },
                ),
              ),
              const SizedBox(width: 16),
            ],
            Expanded(
              child: _buildCurveDropdown(
                'Curve',
                amplitude.curve,
                CurveType.values,
                (curve) {
                  _updateConfig(_currentConfig.copyWith(
                    amplitude: amplitude.copyWith(curve: curve),
                  ));
                },
              ),
            ),
          ],
        ),
      ],
    );
  }

  Widget _buildTimbreSection() {
    final timbre = _currentConfig.timbre ?? TimbreParameter.defaults();

    return Column(
      crossAxisAlignment: CrossAxisAlignment.start,
      children: [
        const Text(
          'Timbre (Front/Back)',
          style: TextStyle(fontWeight: FontWeight.w500),
        ),
        const SizedBox(height: 4),
        Text(
          'Front = bright (high harmonics), Back = dark (sub-harmonics)',
          style: TextStyle(
            fontSize: 12,
            color: Colors.grey[600],
          ),
        ),
        const SizedBox(height: 8),
        AxisInputSelector.audioInputs(
          inputs: timbre.inputs,
          onChanged: (inputs) {
            _updateConfig(_currentConfig.copyWith(
              timbre: timbre.copyWith(inputs: inputs),
            ));
          },
          enabled: widget.enabled,
        ),
        const SizedBox(height: 8),
        Row(
          children: [
            Expanded(
              child: Column(
                crossAxisAlignment: CrossAxisAlignment.start,
                children: [
                  Text('Front Sat: ${timbre.frontSaturationDeg.toInt()}°'),
                  Slider(
                    value: timbre.frontSaturationDeg.clamp(1, 45),
                    min: 1,
                    max: 45,
                    divisions: 44,
                    onChanged: widget.enabled
                        ? (value) {
                            _updateConfigDebounced(_currentConfig.copyWith(
                              timbre:
                                  timbre.copyWith(frontSaturationDeg: value),
                            ));
                          }
                        : null,
                  ),
                ],
              ),
            ),
            const SizedBox(width: 16),
            Expanded(
              child: Column(
                crossAxisAlignment: CrossAxisAlignment.start,
                children: [
                  Text('Back Sat: ${timbre.backSaturationDeg.toInt()}°'),
                  Slider(
                    value: timbre.backSaturationDeg.clamp(1, 45),
                    min: 1,
                    max: 45,
                    divisions: 44,
                    onChanged: widget.enabled
                        ? (value) {
                            _updateConfigDebounced(_currentConfig.copyWith(
                              timbre: timbre.copyWith(backSaturationDeg: value),
                            ));
                          }
                        : null,
                  ),
                ],
              ),
            ),
          ],
        ),
        const SizedBox(height: 8),
        Row(
          children: [
            if (timbre.inputs.length > 1) ...[
              Expanded(
                child: _buildAggregationDropdown(
                  'Aggregation',
                  timbre.aggregation,
                  AggregationType.values,
                  (agg) {
                    _updateConfig(_currentConfig.copyWith(
                      timbre: timbre.copyWith(aggregation: agg),
                    ));
                  },
                ),
              ),
              const SizedBox(width: 16),
            ],
            Expanded(
              child: _buildCurveDropdown(
                'Curve',
                timbre.curve,
                CurveType.values,
                (curve) {
                  _updateConfig(_currentConfig.copyWith(
                    timbre: timbre.copyWith(curve: curve),
                  ));
                },
              ),
            ),
          ],
        ),
      ],
    );
  }

  Widget _buildPulseSection() {
    final pulse = _currentConfig.pulse ?? const PulseParameter();

    return Column(
      crossAxisAlignment: CrossAxisAlignment.start,
      children: [
        const Text(
          'Pulse (Amplitude Modulation)',
          style: TextStyle(fontWeight: FontWeight.w500),
        ),
        const SizedBox(height: 4),
        Text(
          'At center = continuous, deviation = pulsing',
          style: TextStyle(
            fontSize: 12,
            color: Colors.grey[600],
          ),
        ),
        const SizedBox(height: 8),
        AxisInputSelector.audioInputs(
          inputs: pulse.inputs,
          onChanged: (inputs) {
            _updateConfig(_currentConfig.copyWith(
              pulse: pulse.copyWith(inputs: inputs),
            ));
          },
          enabled: widget.enabled,
        ),
        const SizedBox(height: 8),
        Row(
          children: [
            Expanded(
              child: Column(
                crossAxisAlignment: CrossAxisAlignment.start,
                children: [
                  Text('Min Freq: ${pulse.minFrequencyHz.toStringAsFixed(1)} Hz'),
                  Slider(
                    value: pulse.minFrequencyHz.clamp(1, 10),
                    min: 1,
                    max: 10,
                    divisions: 18,
                    onChanged: widget.enabled
                        ? (value) {
                            _updateConfigDebounced(_currentConfig.copyWith(
                              pulse: pulse.copyWith(minFrequencyHz: value),
                            ));
                          }
                        : null,
                  ),
                ],
              ),
            ),
            const SizedBox(width: 16),
            Expanded(
              child: Column(
                crossAxisAlignment: CrossAxisAlignment.start,
                children: [
                  Text('Max Freq: ${pulse.maxFrequencyHz.toStringAsFixed(1)} Hz'),
                  Slider(
                    value: pulse.maxFrequencyHz.clamp(2, 20),
                    min: 2,
                    max: 20,
                    divisions: 18,
                    onChanged: widget.enabled
                        ? (value) {
                            _updateConfigDebounced(_currentConfig.copyWith(
                              pulse: pulse.copyWith(maxFrequencyHz: value),
                            ));
                          }
                        : null,
                  ),
                ],
              ),
            ),
          ],
        ),
        const SizedBox(height: 8),
        Row(
          children: [
            Expanded(
              child: Column(
                crossAxisAlignment: CrossAxisAlignment.start,
                children: [
                  Text('Saturation: ${pulse.saturationDeg.toInt()}°'),
                  Slider(
                    value: pulse.saturationDeg.clamp(1, 45),
                    min: 1,
                    max: 45,
                    divisions: 44,
                    onChanged: widget.enabled
                        ? (value) {
                            _updateConfigDebounced(_currentConfig.copyWith(
                              pulse: pulse.copyWith(saturationDeg: value),
                            ));
                          }
                        : null,
                  ),
                ],
              ),
            ),
            const SizedBox(width: 16),
            Expanded(
              child: Column(
                crossAxisAlignment: CrossAxisAlignment.start,
                children: [
                  Text('Duty Cycle: ${(pulse.dutyCycle * 100).toInt()}%'),
                  Slider(
                    value: pulse.dutyCycle.clamp(0.1, 0.9),
                    min: 0.1,
                    max: 0.9,
                    divisions: 16,
                    onChanged: widget.enabled
                        ? (value) {
                            _updateConfigDebounced(_currentConfig.copyWith(
                              pulse: pulse.copyWith(dutyCycle: value),
                            ));
                          }
                        : null,
                  ),
                ],
              ),
            ),
          ],
        ),
        const SizedBox(height: 8),
        Row(
          children: [
            if (pulse.inputs.length > 1) ...[
              Expanded(
                child: _buildAggregationDropdown(
                  'Aggregation',
                  pulse.aggregation,
                  AggregationType.values,
                  (agg) {
                    _updateConfig(_currentConfig.copyWith(
                      pulse: pulse.copyWith(aggregation: agg),
                    ));
                  },
                ),
              ),
              const SizedBox(width: 16),
            ],
            Expanded(
              child: _buildCurveDropdown(
                'Curve',
                pulse.curve,
                CurveType.values,
                (curve) {
                  _updateConfig(_currentConfig.copyWith(
                    pulse: pulse.copyWith(curve: curve),
                  ));
                },
              ),
            ),
          ],
        ),
      ],
    );
  }

  Widget _buildCurveDropdown(
    String label,
    CurveType value,
    List<CurveType> options,
    ValueChanged<CurveType> onChanged,
  ) {
    return Row(
      children: [
        Text('$label: ', style: const TextStyle(fontWeight: FontWeight.w500)),
        const SizedBox(width: 8),
        Expanded(
          child: DropdownButton<CurveType>(
            value: value,
            isExpanded: true,
            onChanged: widget.enabled
                ? (v) {
                    if (v != null) onChanged(v);
                  }
                : null,
            items: options.map((curve) {
              return DropdownMenuItem(
                value: curve,
                child: Text(curve.name),
              );
            }).toList(),
          ),
        ),
      ],
    );
  }

  Widget _buildCenterBehaviorDropdown(
    String label,
    CenterBehavior value,
    List<CenterBehavior> options,
    ValueChanged<CenterBehavior> onChanged,
  ) {
    return Row(
      children: [
        Text('$label: ', style: const TextStyle(fontWeight: FontWeight.w500)),
        const SizedBox(width: 8),
        Expanded(
          child: DropdownButton<CenterBehavior>(
            value: value,
            isExpanded: true,
            onChanged: widget.enabled
                ? (v) {
                    if (v != null) onChanged(v);
                  }
                : null,
            items: options.map((behavior) {
              return DropdownMenuItem(
                value: behavior,
                child: Text(_getCenterBehaviorDisplayName(behavior)),
              );
            }).toList(),
          ),
        ),
      ],
    );
  }

  String _getCenterBehaviorDisplayName(CenterBehavior behavior) {
    switch (behavior) {
      case CenterBehavior.silent:
        return 'Silent';
      case CenterBehavior.bothFull:
        return 'Both Full';
      case CenterBehavior.bothHalf:
        return 'Both Half';
      case CenterBehavior.bothQuarter:
        return 'Both Quarter';
    }
  }

  Widget _buildAggregationDropdown(
    String label,
    AggregationType value,
    List<AggregationType> options,
    ValueChanged<AggregationType> onChanged,
  ) {
    return Row(
      children: [
        Text('$label: ', style: const TextStyle(fontWeight: FontWeight.w500)),
        const SizedBox(width: 8),
        Expanded(
          child: DropdownButton<AggregationType>(
            value: value,
            isExpanded: true,
            onChanged: widget.enabled
                ? (v) {
                    if (v != null) onChanged(v);
                  }
                : null,
            items: options.map((agg) {
              return DropdownMenuItem(
                value: agg,
                child: Text(agg.name),
              );
            }).toList(),
          ),
        ),
      ],
    );
  }
}
