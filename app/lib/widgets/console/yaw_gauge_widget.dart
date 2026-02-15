import 'package:flutter/material.dart';

/// A horizontal gauge widget displaying yaw orientation.
/// - Left edge: -90°
/// - Center: 0° (home position)
/// - Right edge: +90°
/// Shows a red indicator line at the current yaw position.
class YawGaugeWidget extends StatelessWidget {
  /// Current yaw angle in degrees (-90 to +90, clamped if outside range)
  final double yawDegrees;

  /// Optional yaw deadzone threshold in degrees (if configured)
  final double? deadzoneThreshold;

  /// Height of the gauge track
  final double trackHeight;

  const YawGaugeWidget({
    super.key,
    required this.yawDegrees,
    this.deadzoneThreshold,
    this.trackHeight = 24,
  });

  @override
  Widget build(BuildContext context) {
    return Column(
      mainAxisSize: MainAxisSize.min,
      children: [
        // Label
        const Text(
          'Yaw',
          style: TextStyle(fontSize: 12, fontWeight: FontWeight.w500),
        ),
        const SizedBox(height: 4),
        // Gauge
        SizedBox(
          height: trackHeight,
          child: LayoutBuilder(
            builder: (context, constraints) {
              final width = constraints.maxWidth;
              // Convert yaw (-90 to +90) to position (0 to width)
              // -90° -> 0, 0° -> width/2, +90° -> width
              final normalizedYaw = (yawDegrees + 90) / 180;
              final indicatorPosition = normalizedYaw.clamp(0.0, 1.0) * width;

              return CustomPaint(
                painter: _YawGaugePainter(
                  indicatorPosition: indicatorPosition,
                  trackHeight: trackHeight,
                  deadzoneThreshold: deadzoneThreshold,
                  width: width,
                ),
                size: Size(width, trackHeight),
              );
            },
          ),
        ),
        const SizedBox(height: 2),
        // Tick labels
        Row(
          mainAxisAlignment: MainAxisAlignment.spaceBetween,
          children: const [
            Text('-90°', style: TextStyle(fontSize: 9, color: Colors.grey)),
            Text('-45°', style: TextStyle(fontSize: 9, color: Colors.grey)),
            Text('0°', style: TextStyle(fontSize: 9, color: Colors.grey)),
            Text('45°', style: TextStyle(fontSize: 9, color: Colors.grey)),
            Text('90°', style: TextStyle(fontSize: 9, color: Colors.grey)),
          ],
        ),
      ],
    );
  }
}

class _YawGaugePainter extends CustomPainter {
  final double indicatorPosition;
  final double trackHeight;
  final double? deadzoneThreshold;
  final double width;

  _YawGaugePainter({
    required this.indicatorPosition,
    required this.trackHeight,
    required this.width,
    this.deadzoneThreshold,
  });

  @override
  void paint(Canvas canvas, Size size) {
    final trackRect = Rect.fromLTWH(0, 0, size.width, trackHeight);

    // Draw track background
    final trackPaint = Paint()
      ..color = Colors.grey.shade300
      ..style = PaintingStyle.fill;
    canvas.drawRRect(
      RRect.fromRectAndRadius(trackRect, const Radius.circular(4)),
      trackPaint,
    );

    // Draw deadzone region around center if configured
    if (deadzoneThreshold != null && deadzoneThreshold! > 0) {
      // Convert deadzone degrees to pixels
      // deadzoneThreshold degrees on each side of center -> (deadzoneThreshold / 90) * (width/2) * 2
      final deadzoneWidth = (deadzoneThreshold! / 90) * size.width;
      final centerX = size.width / 2;

      final deadzonePaint = Paint()
        ..color = Colors.green.withValues(alpha: 0.3)
        ..style = PaintingStyle.fill;

      final deadzoneRect = Rect.fromCenter(
        center: Offset(centerX, trackHeight / 2),
        width: deadzoneWidth,
        height: trackHeight,
      );
      canvas.drawRRect(
        RRect.fromRectAndRadius(deadzoneRect, const Radius.circular(4)),
        deadzonePaint,
      );
    }

    // Draw tick marks at -90, -45, 0, 45, 90
    final tickPaint = Paint()
      ..color = Colors.grey.shade500
      ..strokeWidth = 1;

    final tickPositions = [0.0, 0.25, 0.5, 0.75, 1.0];
    for (final pos in tickPositions) {
      final x = pos * size.width;
      final tickHeight = pos == 0.5 ? trackHeight * 0.6 : trackHeight * 0.4;
      final yStart = (trackHeight - tickHeight) / 2;
      canvas.drawLine(
        Offset(x, yStart),
        Offset(x, yStart + tickHeight),
        tickPaint,
      );
    }

    // Draw indicator line (red)
    final indicatorPaint = Paint()
      ..color = Colors.red
      ..strokeWidth = 3
      ..strokeCap = StrokeCap.round;

    canvas.drawLine(
      Offset(indicatorPosition, 2),
      Offset(indicatorPosition, trackHeight - 2),
      indicatorPaint,
    );

    // Draw small triangle pointer at top
    final trianglePath = Path()
      ..moveTo(indicatorPosition - 4, 0)
      ..lineTo(indicatorPosition + 4, 0)
      ..lineTo(indicatorPosition, 6)
      ..close();

    final trianglePaint = Paint()
      ..color = Colors.red
      ..style = PaintingStyle.fill;
    canvas.drawPath(trianglePath, trianglePaint);
  }

  @override
  bool shouldRepaint(_YawGaugePainter oldDelegate) {
    return indicatorPosition != oldDelegate.indicatorPosition ||
        deadzoneThreshold != oldDelegate.deadzoneThreshold;
  }
}
