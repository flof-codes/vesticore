import 'package:flutter/material.dart';
import '../../models/end_conditions/jump_landing_end_event.dart';

/// Widget for configuring jump landing end events
class JumpLandingConfigWidget extends StatefulWidget {
  final JumpLandingEndEvent event;
  final ValueChanged<JumpLandingEndEvent> onChanged;
  final bool enabled;

  const JumpLandingConfigWidget({
    super.key,
    required this.event,
    required this.onChanged,
    this.enabled = true,
  });

  @override
  State<JumpLandingConfigWidget> createState() =>
      _JumpLandingConfigWidgetState();
}

class _JumpLandingConfigWidgetState extends State<JumpLandingConfigWidget> {
  late double _pushOffThreshold;
  late double _airborneThreshold;
  late double _landingThreshold;
  late int _minPushOffDuration;
  late int _minFlightTime;

  @override
  void initState() {
    super.initState();
    _updateFromEvent(widget.event);
  }

  @override
  void didUpdateWidget(JumpLandingConfigWidget oldWidget) {
    super.didUpdateWidget(oldWidget);
    if (widget.event != oldWidget.event) {
      _updateFromEvent(widget.event);
    }
  }

  void _updateFromEvent(JumpLandingEndEvent event) {
    _pushOffThreshold = event.pushOffThreshold;
    _airborneThreshold = event.airborneThreshold;
    _landingThreshold = event.landingThreshold;
    _minPushOffDuration = event.minPushOffDuration;
    _minFlightTime = event.minFlightTime;
  }

  void _notifyChange() {
    final newEvent = JumpLandingEndEvent(
      pushOffThreshold: _pushOffThreshold,
      airborneThreshold: _airborneThreshold,
      landingThreshold: _landingThreshold,
      minPushOffDuration: _minPushOffDuration,
      minFlightTime: _minFlightTime,
    );
    widget.onChanged(newEvent);
  }

  @override
  Widget build(BuildContext context) {
    return Column(
      crossAxisAlignment: CrossAxisAlignment.start,
      children: [
        // Push-off Threshold Configuration
        _buildSliderField(
          label: 'Push-off Threshold',
          value: _pushOffThreshold,
          min: 1.5,
          max: 4.0,
          divisions: 25,
          suffix: 'g',
          helpText:
              'Acceleration above this triggers push-off detection (typically > 2.0g)',
          onChanged: widget.enabled
              ? (value) {
                  setState(() {
                    _pushOffThreshold = value;
                    // Ensure landing threshold is always higher than push-off
                    if (_landingThreshold <= _pushOffThreshold) {
                      _landingThreshold = _pushOffThreshold + 1.0;
                    }
                  });
                  _notifyChange();
                }
              : null,
        ),
        const SizedBox(height: 16),

        // Airborne Threshold Configuration
        _buildSliderField(
          label: 'Airborne Threshold',
          value: _airborneThreshold,
          min: 0.2,
          max: 0.8,
          divisions: 12,
          suffix: 'g',
          helpText:
              'Acceleration below this indicates free fall (typically < 0.6g)',
          onChanged: widget.enabled
              ? (value) {
                  setState(() {
                    _airborneThreshold = value;
                  });
                  _notifyChange();
                }
              : null,
        ),
        const SizedBox(height: 16),

        // Landing Threshold Configuration
        _buildSliderField(
          label: 'Landing Threshold',
          value: _landingThreshold,
          min: 1.0,
          max: 4.0,
          divisions: 30,
          suffix: 'g',
          helpText:
              'Acceleration above this triggers landing detection (typically 2.2-2.5g)',
          onChanged: widget.enabled
              ? (value) {
                  setState(() {
                    _landingThreshold = value;
                  });
                  _notifyChange();
                }
              : null,
        ),
        const SizedBox(height: 16),

        // Minimum Push-off Duration Configuration
        _buildSliderField(
          label: 'Minimum Push-off Duration',
          value: _minPushOffDuration.toDouble(),
          min: 10.0,
          max: 100.0,
          divisions: 18,
          suffix: 'ms',
          helpText: 'Minimum time required in push-off phase',
          onChanged: widget.enabled
              ? (value) {
                  setState(() {
                    _minPushOffDuration = value.round();
                  });
                  _notifyChange();
                }
              : null,
        ),
        const SizedBox(height: 16),

        // Minimum Flight Time Configuration
        _buildSliderField(
          label: 'Minimum Flight Time',
          value: _minFlightTime.toDouble(),
          min: 150.0,
          max: 500.0,
          divisions: 14,
          suffix: 'ms',
          helpText:
              'Minimum time in airborne phase before landing can be detected',
          onChanged: widget.enabled
              ? (value) {
                  setState(() {
                    _minFlightTime = value.round();
                  });
                  _notifyChange();
                }
              : null,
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
