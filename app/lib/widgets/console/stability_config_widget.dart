import 'package:flutter/material.dart';
import '../../models/end_conditions/stability_end_event.dart';

/// Widget for configuring stability end events
class StabilityConfigWidget extends StatefulWidget {
  final StabilityEndEvent event;
  final ValueChanged<StabilityEndEvent> onChanged;
  final bool enabled;

  const StabilityConfigWidget({
    super.key,
    required this.event,
    required this.onChanged,
    this.enabled = true,
  });

  @override
  State<StabilityConfigWidget> createState() => _StabilityConfigWidgetState();
}

class _StabilityConfigWidgetState extends State<StabilityConfigWidget> {
  late int _emaTcMs;
  late double _pitchThresholdDeg;
  late double _rollThresholdDeg;

  @override
  void initState() {
    super.initState();
    _updateFromEvent(widget.event);
  }

  @override
  void didUpdateWidget(StabilityConfigWidget oldWidget) {
    super.didUpdateWidget(oldWidget);
    if (widget.event != oldWidget.event) {
      _updateFromEvent(widget.event);
    }
  }

  void _updateFromEvent(StabilityEndEvent event) {
    _emaTcMs = event.emaTcMs;
    _pitchThresholdDeg = event.pitchThresholdDeg;
    _rollThresholdDeg = event.rollThresholdDeg;
  }

  void _notifyChange() {
    final newEvent = StabilityEndEvent(
      emaTcMs: _emaTcMs,
      pitchThresholdDeg: _pitchThresholdDeg,
      rollThresholdDeg: _rollThresholdDeg,
    );
    widget.onChanged(newEvent);
  }

  @override
  Widget build(BuildContext context) {
    return Column(
      crossAxisAlignment: CrossAxisAlignment.start,
      children: [
        // EMA Time Constant Configuration
        _buildSliderField(
          label: 'EMA Time Constant',
          value: (_emaTcMs / 1000.0),
          min: 3.0,
          max: 20.0,
          divisions: 17,
          suffix: 's',
          helpText: 'EMA time constant for variance calculation',
          onChanged: widget.enabled
              ? (value) {
                  setState(() {
                    _emaTcMs = (value * 1000).round();
                  });
                  _notifyChange();
                }
              : null,
        ),
        const SizedBox(height: 16),

        // Standard Deviation Thresholds
        Row(
          children: [
            Expanded(
              child: _buildSliderField(
                label: 'Pitch Std Dev Threshold',
                value: _pitchThresholdDeg,
                min: 0.1,
                max: 2.0,
                divisions: 19,
                suffix: '°',
                helpText: 'Maximum pitch standard deviation',
                onChanged: widget.enabled
                    ? (value) {
                        setState(() {
                          _pitchThresholdDeg = value;
                        });
                        _notifyChange();
                      }
                    : null,
              ),
            ),
            const SizedBox(width: 16),
            Expanded(
              child: _buildSliderField(
                label: 'Roll Std Dev Threshold',
                value: _rollThresholdDeg,
                min: 0.1,
                max: 2.0,
                divisions: 19,
                suffix: '°',
                helpText: 'Maximum roll standard deviation',
                onChanged: widget.enabled
                    ? (value) {
                        setState(() {
                          _rollThresholdDeg = value;
                        });
                        _notifyChange();
                      }
                    : null,
              ),
            ),
          ],
        ),
      ],
    );
  }

  Widget _buildSliderField({
    required String label,
    required double value,
    required double min,
    required double max,
    required int divisions,
    required String suffix,
    required String helpText,
    required ValueChanged<double>? onChanged,
  }) {
    return Column(
      crossAxisAlignment: CrossAxisAlignment.start,
      children: [
        // Label with value display
        Row(
          children: [
            Text(
              label,
              style: const TextStyle(fontSize: 14, fontWeight: FontWeight.w500),
            ),
            const Spacer(),
            Text(
              '${value.toStringAsFixed(value == value.round() ? 0 : 1)}$suffix',
              style: TextStyle(
                fontSize: 14,
                fontWeight: FontWeight.w500,
                color: Theme.of(context).colorScheme.primary,
              ),
            ),
          ],
        ),
        const SizedBox(height: 4),

        // Slider
        SliderTheme(
          data: SliderTheme.of(context).copyWith(
            trackHeight: 2.0,
            thumbShape: const RoundSliderThumbShape(enabledThumbRadius: 8.0),
            overlayShape: const RoundSliderOverlayShape(overlayRadius: 16.0),
          ),
          child: Slider(
            value: value.clamp(min, max),
            min: min,
            max: max,
            divisions: divisions,
            onChanged: onChanged,
          ),
        ),

        // Help text
        Text(
          helpText,
          style: TextStyle(fontSize: 12, color: Colors.grey.shade600),
        ),
      ],
    );
  }
}
