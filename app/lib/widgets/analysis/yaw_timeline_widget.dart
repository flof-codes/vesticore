import 'package:flutter/material.dart';
import '../../services/analysis_service.dart';

/// A horizontal beam visualization showing yaw distribution over time.
/// Similar to YawGaugeWidget but displays all data points with time-based coloring.
/// - X-axis: -90° to +90° (yaw range)
/// - Points colored from blue (oldest) to red (newest)
class YawTimelineWidget extends StatelessWidget {
  final AnalysisResult analysis;

  /// Height of the gauge track
  final double trackHeight;

  const YawTimelineWidget({
    super.key,
    required this.analysis,
    this.trackHeight = 32,
  });

  @override
  Widget build(BuildContext context) {
    return Card(
      elevation: 4,
      child: Padding(
        padding: const EdgeInsets.all(16),
        child: Column(
          crossAxisAlignment: CrossAxisAlignment.start,
          children: [
            Row(
              mainAxisAlignment: MainAxisAlignment.spaceBetween,
              children: [
                const Text(
                  'Yaw Distribution Over Time',
                  style: TextStyle(fontSize: 18, fontWeight: FontWeight.bold),
                ),
                Text(
                  'avg=${analysis.yawStats.mean.toStringAsFixed(3)}°, SD=${analysis.yawStats.stdDev.toStringAsFixed(3)}°',
                  style: const TextStyle(fontSize: 12, color: Colors.grey),
                ),
              ],
            ),
            const SizedBox(height: 16),
            // Gauge
            SizedBox(
              height: trackHeight,
              child: LayoutBuilder(
                builder: (context, constraints) {
                  final width = constraints.maxWidth;
                  return CustomPaint(
                    painter: _YawTimelinePainter(
                      yawValues: analysis.yawValues,
                      trackHeight: trackHeight,
                      width: width,
                    ),
                    size: Size(width, trackHeight),
                  );
                },
              ),
            ),
            const SizedBox(height: 4),
            // Tick labels
            Row(
              mainAxisAlignment: MainAxisAlignment.spaceBetween,
              children: const [
                Text('-90°', style: TextStyle(fontSize: 10, color: Colors.grey)),
                Text('-45°', style: TextStyle(fontSize: 10, color: Colors.grey)),
                Text('0°', style: TextStyle(fontSize: 10, color: Colors.grey)),
                Text('45°', style: TextStyle(fontSize: 10, color: Colors.grey)),
                Text('90°', style: TextStyle(fontSize: 10, color: Colors.grey)),
              ],
            ),
            const SizedBox(height: 8),
            // Time gradient legend
            Center(
              child: Row(
                mainAxisAlignment: MainAxisAlignment.center,
                children: [
                  const Text(
                    'Start',
                    style: TextStyle(fontSize: 12, color: Colors.grey),
                  ),
                  const SizedBox(width: 8),
                  Container(
                    width: 100,
                    height: 12,
                    decoration: BoxDecoration(
                      borderRadius: BorderRadius.circular(6),
                      gradient: const LinearGradient(
                        colors: [Colors.blue, Colors.red],
                      ),
                    ),
                  ),
                  const SizedBox(width: 8),
                  const Text(
                    'End',
                    style: TextStyle(fontSize: 12, color: Colors.grey),
                  ),
                ],
              ),
            ),
          ],
        ),
      ),
    );
  }
}

class _YawTimelinePainter extends CustomPainter {
  final List<double> yawValues;
  final double trackHeight;
  final double width;

  _YawTimelinePainter({
    required this.yawValues,
    required this.trackHeight,
    required this.width,
  });

  /// Interpolate between blue (past) and red (recent) based on progress 0.0-1.0
  Color _getTimeColor(double progress) {
    return Color.lerp(Colors.blue, Colors.red, progress)!;
  }

  @override
  void paint(Canvas canvas, Size size) {
    final trackRect = Rect.fromLTWH(0, 0, size.width, trackHeight);

    // Draw track background
    final trackPaint = Paint()
      ..color = Colors.grey.shade200
      ..style = PaintingStyle.fill;
    canvas.drawRRect(
      RRect.fromRectAndRadius(trackRect, const Radius.circular(4)),
      trackPaint,
    );

    // Draw center line (0° position)
    final centerLinePaint = Paint()
      ..color = Colors.grey.shade400
      ..strokeWidth = 1;
    canvas.drawLine(
      Offset(size.width / 2, 0),
      Offset(size.width / 2, trackHeight),
      centerLinePaint,
    );

    // Draw tick marks at -90, -45, 0, 45, 90
    final tickPaint = Paint()
      ..color = Colors.grey.shade500
      ..strokeWidth = 1;

    final tickPositions = [0.0, 0.25, 0.5, 0.75, 1.0];
    for (final pos in tickPositions) {
      final x = pos * size.width;
      final tickHeightSize = pos == 0.5 ? trackHeight * 0.6 : trackHeight * 0.4;
      final yStart = (trackHeight - tickHeightSize) / 2;
      canvas.drawLine(
        Offset(x, yStart),
        Offset(x, yStart + tickHeightSize),
        tickPaint,
      );
    }

    if (yawValues.isEmpty) return;

    // Draw all yaw data points as small markers
    final totalPoints = yawValues.length;
    for (int i = 0; i < totalPoints; i++) {
      final progress = totalPoints > 1 ? i / (totalPoints - 1) : 0.0;
      final yaw = yawValues[i];

      // Convert yaw (-90 to +90) to position (0 to width)
      final normalizedYaw = (yaw + 90) / 180;
      final xPos = normalizedYaw.clamp(0.0, 1.0) * size.width;

      // Draw marker
      final markerPaint = Paint()
        ..color = _getTimeColor(progress).withValues(alpha: 0.7)
        ..style = PaintingStyle.fill;

      canvas.drawCircle(
        Offset(xPos, trackHeight / 2),
        2.5,
        markerPaint,
      );
    }
  }

  @override
  bool shouldRepaint(_YawTimelinePainter oldDelegate) {
    return yawValues != oldDelegate.yawValues;
  }
}
