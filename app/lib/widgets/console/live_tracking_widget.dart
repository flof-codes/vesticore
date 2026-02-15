import 'package:app/models/session/core/orientation_sample.dart';
import 'package:flutter/material.dart';
import '../../models/deadzone_config.dart';
import 'orientation_scatter_painter.dart';
import 'yaw_gauge_widget.dart';

class LiveTrackingWidget extends StatelessWidget {
  final List<OrientationSample> data;
  final int maxDataPoints;
  final double? deadZone; // Legacy support
  final DeadzoneConfig? deadzoneConfig;
  final double? currentPitchThreshold; // Real-time threshold from device
  final double? currentRollThreshold; // Real-time threshold from device
  final double? currentYawThreshold; // Real-time yaw threshold from device
  final double? movementPitchOffset; // Home movement offset in degrees
  final double? movementRollOffset; // Home movement offset in degrees

  const LiveTrackingWidget({
    super.key,
    required this.data,
    this.maxDataPoints = 100,
    this.deadZone,
    this.deadzoneConfig,
    this.currentPitchThreshold,
    this.currentRollThreshold,
    this.currentYawThreshold,
    this.movementPitchOffset,
    this.movementRollOffset,
  });

  @override
  Widget build(BuildContext context) {
    return RepaintBoundary(
      child: Container(
        height: 370,
        padding: const EdgeInsets.all(16),
        child: Column(
          children: [
            Text(
              'Live Orientation Tracking (${data.length} points)',
              style: const TextStyle(fontSize: 16, fontWeight: FontWeight.bold),
            ),
            const SizedBox(height: 8),
            Expanded(
              child: Container(
                decoration: BoxDecoration(
                  border: Border.all(color: Colors.grey),
                  borderRadius: BorderRadius.circular(8),
                ),
                child: ClipRRect(
                  borderRadius: BorderRadius.circular(8),
                  child: CustomPaint(
                    painter: OrientationScatterPainter(
                      data: data,
                      maxDataPoints: maxDataPoints,
                      deadZone: deadZone,
                      deadzoneConfig: deadzoneConfig,
                      currentPitchThreshold: currentPitchThreshold,
                      currentRollThreshold: currentRollThreshold,
                      movementPitchOffset: movementPitchOffset,
                      movementRollOffset: movementRollOffset,
                    ),
                    size: Size.infinite,
                  ),
                ),
              ),
            ),
            const SizedBox(height: 8),
            // Color gradient legend
            Row(
              mainAxisAlignment: MainAxisAlignment.center,
              children: [
                Container(
                  height: 10,
                  width: 100,
                  decoration: BoxDecoration(
                    gradient: LinearGradient(
                      colors: [
                        Colors.blue.shade700,
                        Colors.cyan,
                        Colors.yellow,
                        Colors.orange,
                        Colors.red,
                      ],
                    ),
                    borderRadius: BorderRadius.circular(5),
                  ),
                ),
                const SizedBox(width: 8),
                const Text(
                  'Oldest → Newest',
                  style: TextStyle(fontSize: 10, color: Colors.grey),
                ),
              ],
            ),
            const SizedBox(height: 12),
            // Yaw gauge - shows horizontal heading relative to home position
            Padding(
              padding: const EdgeInsets.symmetric(horizontal: 16),
              child: YawGaugeWidget(
                yawDegrees: data.isNotEmpty ? data.last.yaw : 0.0,
                deadzoneThreshold: currentYawThreshold,
              ),
            ),
          ],
        ),
      ),
    );
  }
}
