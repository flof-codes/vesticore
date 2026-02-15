import 'package:app/models/session/core/orientation_sample.dart';
import 'package:flutter/material.dart';
import '../../models/deadzone_config.dart';
import '../volume_control.dart';
import 'orientation_scatter_painter.dart';
import 'yaw_gauge_widget.dart';

class FullscreenLiveTrackingWidget extends StatefulWidget {
  final List<OrientationSample> data;
  final VoidCallback onCancel;
  final int maxDataPoints;
  final double? deadZone; // Legacy support
  final DeadzoneConfig? deadzoneConfig;
  final double? currentPitchThreshold; // Real-time threshold from device
  final double? currentRollThreshold; // Real-time threshold from device
  final double? movementPitchOffset; // Home movement offset in degrees
  final double? movementRollOffset; // Home movement offset in degrees
  final double? currentYawThreshold; // Real-time yaw threshold from device
  // Volume control
  final double volume;
  final ValueChanged<double> onVolumeChanged;
  final bool isVolumeEnabled;
  final double? batteryPercentage;

  const FullscreenLiveTrackingWidget({
    super.key,
    required this.data,
    required this.onCancel,
    required this.volume,
    required this.onVolumeChanged,
    this.maxDataPoints = 300,
    this.deadZone,
    this.deadzoneConfig,
    this.currentPitchThreshold,
    this.currentRollThreshold,
    this.movementPitchOffset,
    this.movementRollOffset,
    this.currentYawThreshold,
    this.isVolumeEnabled = true,
    this.batteryPercentage,
  });

  @override
  State<FullscreenLiveTrackingWidget> createState() =>
      _FullscreenLiveTrackingWidgetState();
}

class _FullscreenLiveTrackingWidgetState
    extends State<FullscreenLiveTrackingWidget> {
  @override
  Widget build(BuildContext context) {
    return Scaffold(
      backgroundColor: Colors.white,
      body: SafeArea(
        child: Column(
          children: [
            // Main content area with padding
            Expanded(
              child: Stack(
                children: [
                  // Full screen live tracking visualization
                  Padding(
                    padding: const EdgeInsets.all(16.0),
                    child: Column(
                      children: [
                        const Text(
                          'Live Orientation Tracking',
                          style: TextStyle(
                            fontSize: 24,
                            fontWeight: FontWeight.bold,
                            color: Colors.black,
                          ),
                        ),
                        const SizedBox(height: 16),
                        // Scatter plot visualization - now takes full available space
                        Expanded(
                          child: Container(
                            decoration: BoxDecoration(
                              color: Colors.white,
                              border: Border.all(color: Colors.grey.shade300),
                              borderRadius: BorderRadius.circular(16),
                            ),
                            child: ClipRRect(
                              borderRadius: BorderRadius.circular(16),
                              child: CustomPaint(
                                painter: OrientationScatterPainter(
                                  data: widget.data,
                                  maxDataPoints: widget.maxDataPoints,
                                  deadZone: widget.deadZone,
                                  deadzoneConfig: widget.deadzoneConfig,
                                  currentPitchThreshold: widget.currentPitchThreshold,
                                  currentRollThreshold: widget.currentRollThreshold,
                                  movementPitchOffset: widget.movementPitchOffset,
                                  movementRollOffset: widget.movementRollOffset,
                                ),
                                child: Container(),
                              ),
                            ),
                          ),
                        ),
                        const SizedBox(height: 16),
                        // Color gradient legend
                        Row(
                          mainAxisAlignment: MainAxisAlignment.center,
                          children: [
                            Container(
                              height: 12,
                              width: 120,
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
                                borderRadius: BorderRadius.circular(6),
                              ),
                            ),
                            const SizedBox(width: 12),
                            Text(
                              'Oldest → Newest',
                              style: TextStyle(
                                fontSize: 12,
                                color: Colors.grey.shade600,
                              ),
                            ),
                          ],
                        ),
                        const SizedBox(height: 16),
                        // Yaw gauge - shows horizontal heading relative to home position
                        Padding(
                          padding: const EdgeInsets.symmetric(horizontal: 32),
                          child: YawGaugeWidget(
                            yawDegrees: widget.data.isNotEmpty ? widget.data.last.yaw : 0.0,
                            deadzoneThreshold: widget.currentYawThreshold,
                          ),
                        ),
                      ],
                    ),
                  ),
                  // Cancel button in top right corner
                  Positioned(
                    top: 16,
                    right: 16,
                    child: Container(
                      decoration: BoxDecoration(
                        color: Colors.white,
                        border: Border.all(color: Colors.black),
                        borderRadius: BorderRadius.circular(30),
                      ),
                      child: IconButton(
                        icon: const Icon(Icons.close, color: Colors.black, size: 30),
                        onPressed: widget.onCancel,
                        tooltip: 'Cancel Live Tracking',
                      ),
                    ),
                  ),
                ],
              ),
            ),
            // Volume control - edge to edge at bottom
            VolumeControl(
              volume: widget.volume,
              onVolumeChanged: widget.onVolumeChanged,
              isEnabled: widget.isVolumeEnabled,
              batteryPercentage: widget.batteryPercentage,
            ),
          ],
        ),
      ),
    );
  }
}
