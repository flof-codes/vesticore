import 'package:flutter/material.dart';

class VolumeControl extends StatelessWidget {
  final double volume;
  final ValueChanged<double> onVolumeChanged;
  final bool isEnabled;
  final double? batteryPercentage;

  const VolumeControl({
    super.key,
    required this.volume,
    required this.onVolumeChanged,
    this.isEnabled = true,
    this.batteryPercentage,
  });

  @override
  Widget build(BuildContext context) {
    return Container(
      padding: const EdgeInsets.symmetric(horizontal: 16, vertical: 8),
      decoration: BoxDecoration(
        color: Colors.grey.shade100,
        border: Border(
          top: BorderSide(color: Colors.grey.shade300),
        ),
      ),
      child: Row(
        children: [
          Icon(
            _getVolumeIcon(),
            color: isEnabled ? Colors.blue : Colors.grey,
            size: 24,
          ),
          const SizedBox(width: 12),
          Expanded(
            child: CustomPaint(
              foregroundPainter: _VolumeMarkerPainter(
                markerColor: Colors.grey.shade400,
              ),
              child: SliderTheme(
                data: SliderTheme.of(context).copyWith(
                  activeTrackColor: Colors.blue,
                  inactiveTrackColor: Colors.grey.shade300,
                  thumbColor: Colors.blue,
                  overlayColor: Colors.blue.withValues(alpha: 0.2),
                  trackHeight: 4,
                ),
                child: Slider(
                  value: volume.clamp(0.0, 1.5),
                  min: 0.0,
                  max: 1.5,
                  onChanged: isEnabled ? onVolumeChanged : null,
                ),
              ),
            ),
          ),
          const SizedBox(width: 12),
          SizedBox(
            width: 45,
            child: Text(
              '${(volume * 100).round()}%',
              style: TextStyle(
                fontSize: 14,
                fontWeight: FontWeight.w500,
                color: isEnabled ? Colors.black87 : Colors.grey,
              ),
            ),
          ),
          if (batteryPercentage != null) ...[
            const SizedBox(width: 16),
            _BatteryIndicator(percentage: batteryPercentage!),
          ],
        ],
      ),
    );
  }

  IconData _getVolumeIcon() {
    if (volume == 0.0) {
      return Icons.volume_off;
    } else if (volume < 0.5) {
      return Icons.volume_down;
    } else {
      return Icons.volume_up;
    }
  }
}

class _VolumeMarkerPainter extends CustomPainter {
  final Color markerColor;

  _VolumeMarkerPainter({required this.markerColor});

  @override
  void paint(Canvas canvas, Size size) {
    // Draw 100% marker at 2/3 position (since max is 1.5, 100% is at 1.0/1.5)
    final markerX = size.width * (1.0 / 1.5);
    final paint = Paint()
      ..color = markerColor
      ..strokeWidth = 2;
    canvas.drawLine(
      Offset(markerX, (size.height - 20) / 2),
      Offset(markerX, (size.height + 20) / 2),
      paint,
    );
  }

  @override
  bool shouldRepaint(_VolumeMarkerPainter oldDelegate) =>
      markerColor != oldDelegate.markerColor;
}

class _BatteryIndicator extends StatelessWidget {
  final double percentage;

  const _BatteryIndicator({required this.percentage});

  @override
  Widget build(BuildContext context) {
    return Row(
      mainAxisSize: MainAxisSize.min,
      children: [
        Icon(
          _getBatteryIcon(),
          color: _getBatteryColor(),
          size: 24,
        ),
        const SizedBox(width: 4),
        Text(
          '${percentage.round()}%',
          style: TextStyle(
            fontSize: 14,
            fontWeight: FontWeight.w500,
            color: _getBatteryColor(),
          ),
        ),
      ],
    );
  }

  IconData _getBatteryIcon() {
    if (percentage >= 90) return Icons.battery_full;
    if (percentage >= 70) return Icons.battery_6_bar;
    if (percentage >= 50) return Icons.battery_4_bar;
    if (percentage >= 30) return Icons.battery_3_bar;
    if (percentage >= 15) return Icons.battery_2_bar;
    if (percentage >= 5) return Icons.battery_1_bar;
    return Icons.battery_0_bar;
  }

  Color _getBatteryColor() {
    if (percentage >= 30) return Colors.green;
    if (percentage >= 15) return Colors.orange;
    return Colors.red;
  }
}
