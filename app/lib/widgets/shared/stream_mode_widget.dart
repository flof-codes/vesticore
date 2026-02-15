import 'package:flutter/material.dart';
import '../../models/stream_mode.dart';

/// A widget for configuring StreamMode with two checkboxes for live and record flags
class StreamModeWidget extends StatelessWidget {
  final StreamMode value;
  final Function(StreamMode) onChanged;
  final bool enabled;

  const StreamModeWidget({
    super.key,
    required this.value,
    required this.onChanged,
    this.enabled = true,
  });

  @override
  Widget build(BuildContext context) {
    return Container(
      padding: const EdgeInsets.symmetric(horizontal: 12, vertical: 8),
      decoration: BoxDecoration(
        border: Border.all(color: Colors.grey.shade300),
        borderRadius: BorderRadius.circular(8),
      ),
      child: Row(
        mainAxisSize: MainAxisSize.min,
        children: [
          _buildCheckbox(
            label: 'Live',
            value: value.live,
            onChanged: enabled
                ? (bool? checked) => onChanged(StreamMode(
                      live: checked ?? false,
                      record: value.record,
                    ))
                : null,
            color: Colors.green,
          ),
          const SizedBox(width: 16),
          _buildCheckbox(
            label: 'Record',
            value: value.record,
            onChanged: enabled
                ? (bool? checked) => onChanged(StreamMode(
                      live: value.live,
                      record: checked ?? false,
                    ))
                : null,
            color: Colors.blue,
          ),
        ],
      ),
    );
  }

  Widget _buildCheckbox({
    required String label,
    required bool value,
    required Function(bool?)? onChanged,
    required Color color,
  }) {
    return Row(
      mainAxisSize: MainAxisSize.min,
      children: [
        SizedBox(
          height: 20,
          width: 20,
          child: Checkbox(
            value: value,
            onChanged: onChanged,
            activeColor: color,
            materialTapTargetSize: MaterialTapTargetSize.shrinkWrap,
          ),
        ),
        const SizedBox(width: 4),
        Text(
          label,
          style: TextStyle(
            fontSize: 12,
            fontWeight: value ? FontWeight.w600 : FontWeight.normal,
            color: value ? color : Colors.black87,
          ),
        ),
      ],
    );
  }
}

/// A complete streaming configuration row with label and widget
class StreamModeConfigRow extends StatelessWidget {
  final String label;
  final StreamMode value;
  final Function(StreamMode) onChanged;
  final bool enabled;

  const StreamModeConfigRow({
    super.key,
    required this.label,
    required this.value,
    required this.onChanged,
    this.enabled = true,
  });

  @override
  Widget build(BuildContext context) {
    return Row(
      children: [
        Expanded(
          child: Text(label),
        ),
        StreamModeWidget(
          value: value,
          onChanged: onChanged,
          enabled: enabled,
        ),
      ],
    );
  }
}