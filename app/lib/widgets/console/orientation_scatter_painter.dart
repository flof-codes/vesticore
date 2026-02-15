import 'package:app/models/session/core/orientation_sample.dart';
import 'package:flutter/material.dart';
import '../../models/deadzone_config.dart';
import 'dart:math' as math;

class OrientationScatterPainter extends CustomPainter {
  final List<OrientationSample> data;
  final int maxDataPoints;
  final double? deadZone; // Legacy support
  final DeadzoneConfig? deadzoneConfig;
  final double? currentPitchThreshold; // Real-time threshold from device
  final double? currentRollThreshold; // Real-time threshold from device
  // Note: basePitchOffset/baseRollOffset not needed - firmware already applies
  // base home offset to live samples before sending
  final double? movementPitchOffset; // Home movement offset in degrees
  final double? movementRollOffset; // Home movement offset in degrees

  OrientationScatterPainter({
    required this.data,
    required this.maxDataPoints,
    this.deadZone,
    this.deadzoneConfig,
    this.currentPitchThreshold,
    this.currentRollThreshold,
    this.movementPitchOffset,
    this.movementRollOffset,
  });

  @override
  void paint(Canvas canvas, Size size) {
    if (data.isEmpty) return;

    // Take only the most recent maxDataPoints
    final displayData = data.length > maxDataPoints
        ? data.sublist(data.length - maxDataPoints)
        : data;

    // Note: Live samples from firmware already have base home offset applied,
    // so we use them directly without additional adjustment.
    // Only movement offset is used to shift the deadzone center.

    // Find pitch and roll ranges
    double minPitch = displayData.first.pitch;
    double maxPitch = displayData.first.pitch;
    double minRoll = displayData.first.roll;
    double maxRoll = displayData.first.roll;

    for (var point in displayData) {
      minPitch = math.min(minPitch, point.pitch);
      maxPitch = math.max(maxPitch, point.pitch);
      minRoll = math.min(minRoll, point.roll);
      maxRoll = math.max(maxRoll, point.roll);
    }

    // Make ranges symmetric around 0
    final maxAbsPitch = math.max(math.max(maxPitch.abs(), minPitch.abs()), 5.0);
    final maxAbsRoll = math.max(math.max(maxRoll.abs(), minRoll.abs()), 5.0);

    // Add 20% padding
    const paddingPercent = 0.2;
    final pitchHalfRange = maxAbsPitch * (1 + paddingPercent);
    final rollHalfRange = maxAbsRoll * (1 + paddingPercent);

    minPitch = -pitchHalfRange;
    maxPitch = pitchHalfRange;
    minRoll = -rollHalfRange;
    maxRoll = rollHalfRange;

    final pitchRange = maxPitch - minPitch;
    final rollRange = maxRoll - minRoll;

    // Avoid division by zero
    if (pitchRange == 0 || rollRange == 0) return;

    // Draw grid
    _drawGrid(canvas, size);

    // Draw axes
    _drawAxes(canvas, size, minPitch, maxPitch, minRoll, maxRoll);

    // Draw deadzone based on configuration (new) or legacy deadzone (old)
    if (deadzoneConfig != null) {
      _drawDeadzoneConfig(canvas, size, minPitch, maxPitch, minRoll, maxRoll);
    } else if (deadZone != null && deadZone! > 0) {
      _drawDeadZone(canvas, size, minPitch, maxPitch, minRoll, maxRoll);
    }

    // Use smooth path for better visualization
    if (displayData.length >= 2) {
      _drawSmoothPath(
        canvas,
        size,
        displayData,
        minPitch,
        maxPitch,
        minRoll,
        maxRoll,
      );
    }
  }

  void _drawSmoothPath(
    Canvas canvas,
    Size size,
    List<OrientationSample> displayData,
    double minPitch,
    double maxPitch,
    double minRoll,
    double maxRoll,
  ) {
    final pitchRange = maxPitch - minPitch;
    final rollRange = maxRoll - minRoll;

    // Convert data points to screen coordinates
    // Note: Live samples already have base home offset applied by firmware
    final screenPoints = <Offset>[];
    for (var point in displayData) {
      final x = (point.roll - minRoll) / rollRange * size.width;
      final y =
          size.height - (point.pitch - minPitch) / pitchRange * size.height;
      screenPoints.add(Offset(x, y));
    }

    // Create smooth path using cubic splines
    final path = Path();
    if (screenPoints.isEmpty) return;

    path.moveTo(screenPoints.first.dx, screenPoints.first.dy);

    if (screenPoints.length == 2) {
      // Simple line for two points
      path.lineTo(screenPoints.last.dx, screenPoints.last.dy);
    } else {
      // Catmull-Rom spline for smooth curves
      for (int i = 0; i < screenPoints.length - 1; i++) {
        final p0 = i > 0 ? screenPoints[i - 1] : screenPoints[i];
        final p1 = screenPoints[i];
        final p2 = screenPoints[i + 1];
        final p3 = i < screenPoints.length - 2
            ? screenPoints[i + 2]
            : screenPoints[i + 1];

        // Calculate control points for cubic bezier
        final cp1 = Offset(
          p1.dx + (p2.dx - p0.dx) / 6,
          p1.dy + (p2.dy - p0.dy) / 6,
        );
        final cp2 = Offset(
          p2.dx - (p3.dx - p1.dx) / 6,
          p2.dy - (p3.dy - p1.dy) / 6,
        );

        path.cubicTo(cp1.dx, cp1.dy, cp2.dx, cp2.dy, p2.dx, p2.dy);
      }
    }

    // Draw path segments with gradient coloring and opacity
    _drawGradientPath(canvas, path, screenPoints);

    // Draw dots for each sample point with fading opacity
    _drawSampleDots(canvas, screenPoints);
  }

  void _drawGradientPath(Canvas canvas, Path path, List<Offset> screenPoints) {
    if (screenPoints.length < 2) return;

    // Draw multiple segments with different colors and opacity for gradient effect
    const segmentCount = 20;
    final pathMetrics = path.computeMetrics().toList();
    if (pathMetrics.isEmpty) return;

    final totalLength = pathMetrics.first.length;

    for (int i = 0; i < segmentCount; i++) {
      final startDistance = (i / segmentCount) * totalLength;
      final endDistance = ((i + 1) / segmentCount) * totalLength;

      final startTangent = pathMetrics.first.getTangentForOffset(startDistance);
      final endTangent = pathMetrics.first.getTangentForOffset(endDistance);

      if (startTangent == null || endTangent == null) continue;

      // Color and opacity based on position along path (age)
      final ageRatio = i / (segmentCount - 1);
      final color = _getAgeColorWithOpacity(ageRatio);

      // Also fade stroke width from thin (0.5) to thick (3.0)
      final strokeWidth = 0.5 + (ageRatio * 2.5);

      final segmentPaint = Paint()
        ..color = color
        ..style = PaintingStyle.stroke
        ..strokeWidth = strokeWidth
        ..strokeCap = StrokeCap.round;

      final segmentPath = Path();
      segmentPath.moveTo(startTangent.position.dx, startTangent.position.dy);
      segmentPath.lineTo(endTangent.position.dx, endTangent.position.dy);

      // Extract actual segment from main path
      final extractedPath = pathMetrics.first.extractPath(
        startDistance,
        endDistance,
      );
      canvas.drawPath(extractedPath, segmentPaint);
    }
  }

  Color _getAgeColor(double ageRatio) {
    // Blue (old) to Red (new) gradient
    if (ageRatio < 0.25) {
      return Color.lerp(Colors.blue.shade700, Colors.cyan, ageRatio * 4)!;
    } else if (ageRatio < 0.5) {
      return Color.lerp(Colors.cyan, Colors.yellow, (ageRatio - 0.25) * 4)!;
    } else if (ageRatio < 0.75) {
      return Color.lerp(Colors.yellow, Colors.orange, (ageRatio - 0.5) * 4)!;
    } else {
      return Color.lerp(Colors.orange, Colors.red, (ageRatio - 0.75) * 4)!;
    }
  }

  Color _getAgeColorWithOpacity(double ageRatio) {
    // Get base color
    final baseColor = _getAgeColor(ageRatio);

    // Apply exponential opacity fade for more prominent effect
    // Older samples fade to near-invisible (0.05) while newest are fully opaque (1.0)
    // Using exponential curve for more dramatic fade
    final opacity = math.pow(ageRatio, 2.5).toDouble(); // Exponential fade
    final clampedOpacity = opacity.clamp(0.05, 1.0); // Keep minimum visibility

    return baseColor.withValues(alpha: clampedOpacity);
  }

  void _drawSampleDots(Canvas canvas, List<Offset> screenPoints) {
    if (screenPoints.isEmpty) return;

    // Only draw the current (newest) sample as a prominent dot
    final currentPoint = screenPoints.last;
    final radius = 8.0;

    // Draw the current position dot in red
    final paint = Paint()
      ..color = Colors.red
      ..style = PaintingStyle.fill;

    canvas.drawCircle(currentPoint, radius, paint);

    // Add a white border to make it stand out more
    final borderPaint = Paint()
      ..color = Colors.white
      ..style = PaintingStyle.stroke
      ..strokeWidth = 2.0;
    canvas.drawCircle(currentPoint, radius, borderPaint);
  }

  void _drawGrid(Canvas canvas, Size size) {
    final paint = Paint()
      ..color = Colors.grey.shade300
      ..strokeWidth = 0.5;

    // Vertical lines
    for (int i = 1; i < 10; i++) {
      final x = (size.width / 10) * i;
      canvas.drawLine(Offset(x, 0), Offset(x, size.height), paint);
    }

    // Horizontal lines
    for (int i = 1; i < 10; i++) {
      final y = (size.height / 10) * i;
      canvas.drawLine(Offset(0, y), Offset(size.width, y), paint);
    }
  }

  void _drawAxes(
    Canvas canvas,
    Size size,
    double minPitch,
    double maxPitch,
    double minRoll,
    double maxRoll,
  ) {
    final paint = Paint()
      ..color = Colors.grey.shade600
      ..strokeWidth = 1;

    // X-axis (center)
    final centerY = size.height / 2;
    canvas.drawLine(Offset(0, centerY), Offset(size.width, centerY), paint);

    // Y-axis (center)
    final centerX = size.width / 2;
    canvas.drawLine(Offset(centerX, 0), Offset(centerX, size.height), paint);

    // Add axis labels
    final textStyle = TextStyle(color: Colors.grey.shade600, fontSize: 10);

    // Roll labels (X-axis)
    _drawText(
      canvas,
      'Roll: ${minRoll.toStringAsFixed(1)}°',
      Offset(5, size.height - 15),
      textStyle,
    );
    _drawText(
      canvas,
      '${maxRoll.toStringAsFixed(1)}°',
      Offset(size.width - 40, size.height - 15),
      textStyle,
    );

    // Pitch labels (Y-axis)
    _drawText(
      canvas,
      'Pitch: ${maxPitch.toStringAsFixed(1)}°',
      const Offset(5, 5),
      textStyle,
    );
    _drawText(
      canvas,
      '${minPitch.toStringAsFixed(1)}°',
      Offset(5, size.height - 30),
      textStyle,
    );
  }

  /// Calculate offset center position based on home movement offsets
  Offset _getOffsetCenter(
    Size size,
    double minPitch,
    double maxPitch,
    double minRoll,
    double maxRoll,
  ) {
    final pitchRange = maxPitch - minPitch;
    final rollRange = maxRoll - minRoll;

    // Base center
    double centerX = size.width / 2;
    double centerY = size.height / 2;

    // Apply movement offsets if present
    if (movementRollOffset != null && movementRollOffset != 0.0) {
      final rollScale = size.width / rollRange;
      centerX += movementRollOffset! * rollScale;
    }
    if (movementPitchOffset != null && movementPitchOffset != 0.0) {
      final pitchScale = size.height / pitchRange;
      // Pitch is inverted (positive pitch = up = lower Y in screen coords)
      centerY -= movementPitchOffset! * pitchScale;
    }

    return Offset(centerX, centerY);
  }

  void _drawDeadZone(
    Canvas canvas,
    Size size,
    double minPitch,
    double maxPitch,
    double minRoll,
    double maxRoll,
  ) {
    if (deadZone == null) return;

    final center = _getOffsetCenter(size, minPitch, maxPitch, minRoll, maxRoll);
    final centerX = center.dx;
    final centerY = center.dy;

    // Calculate radius in pixels based on deadzone value in degrees
    final pitchRange = maxPitch - minPitch;
    final rollRange = maxRoll - minRoll;

    // Use the average scale factor to convert degrees to pixels
    final avgScale = (size.height / pitchRange + size.width / rollRange) / 2;
    final radiusPixels = deadZone! * avgScale;

    // Draw deadzone circle
    final paint = Paint()
      ..color = Colors.red.withValues(alpha: 0.3)
      ..style = PaintingStyle.stroke
      ..strokeWidth = 2;

    canvas.drawCircle(Offset(centerX, centerY), radiusPixels, paint);

    // Draw deadzone text label
    final textStyle = TextStyle(
      color: Colors.red.shade700,
      fontSize: 10,
      fontWeight: FontWeight.bold,
    );

    _drawText(
      canvas,
      'Dead Zone: ${deadZone!.toStringAsFixed(1)}°',
      Offset(centerX + radiusPixels + 5, centerY - 5),
      textStyle,
    );
  }

  void _drawText(Canvas canvas, String text, Offset offset, TextStyle style) {
    final textPainter = TextPainter(
      text: TextSpan(text: text, style: style),
      textDirection: TextDirection.ltr,
    );
    textPainter.layout();
    textPainter.paint(canvas, offset);
  }

  /// Draw deadzone based on DeadzoneConfig with shape-specific rendering
  void _drawDeadzoneConfig(
    Canvas canvas,
    Size size,
    double minPitch,
    double maxPitch,
    double minRoll,
    double maxRoll,
  ) {
    if (deadzoneConfig == null) return;

    // Get current thresholds (either real-time or from config)
    final (pitchThreshold, rollThreshold) = _getCurrentThresholds();

    // Skip drawing if both thresholds are zero
    if (pitchThreshold == 0.0 && rollThreshold == 0.0) return;

    switch (deadzoneConfig!.shape) {
      case DeadzoneShape.rect:
        _drawRectangularDeadzone(
          canvas,
          size,
          minPitch,
          maxPitch,
          minRoll,
          maxRoll,
          pitchThreshold,
          rollThreshold,
        );
        break;
      case DeadzoneShape.ellipse:
        _drawEllipticalDeadzone(
          canvas,
          size,
          minPitch,
          maxPitch,
          minRoll,
          maxRoll,
          pitchThreshold,
          rollThreshold,
        );
        break;
    }
  }

  /// Get current thresholds from real-time updates or configuration
  (double, double) _getCurrentThresholds() {
    if (deadzoneConfig == null) return (0.0, 0.0);

    // Use real-time thresholds if available, otherwise fall back to config
    final rollConfig = deadzoneConfig!.effectiveRoll;
    final pitchConfig = deadzoneConfig!.effectivePitch;

    final rollThreshold = currentRollThreshold ?? rollConfig?.initialSizeDeg ?? 5.0;
    final pitchThreshold = currentPitchThreshold ?? pitchConfig?.initialSizeDeg ?? rollThreshold;

    return (pitchThreshold, rollThreshold);
  }

  /// Draw rectangular deadzone with independent pitch/roll thresholds
  void _drawRectangularDeadzone(
    Canvas canvas,
    Size size,
    double minPitch,
    double maxPitch,
    double minRoll,
    double maxRoll,
    double pitchThreshold,
    double rollThreshold,
  ) {
    final center = _getOffsetCenter(size, minPitch, maxPitch, minRoll, maxRoll);
    final centerX = center.dx;
    final centerY = center.dy;

    // Calculate pixel dimensions
    final pitchRange = maxPitch - minPitch;
    final rollRange = maxRoll - minRoll;

    final pitchScale = size.height / pitchRange;
    final rollScale = size.width / rollRange;

    final halfHeight = pitchThreshold * pitchScale;
    final halfWidth = rollThreshold * rollScale;

    // Draw rectangle
    final rect = Rect.fromCenter(
      center: Offset(centerX, centerY),
      width: halfWidth * 2,
      height: halfHeight * 2,
    );

    final paint = Paint()
      ..color = Colors.red.withValues(alpha: 0.3)
      ..style = PaintingStyle.stroke
      ..strokeWidth = 2;

    canvas.drawRect(rect, paint);

    // Draw threshold labels
    _drawThresholdLabels(
      canvas,
      centerX,
      centerY,
      halfWidth,
      halfHeight,
      'P: ${pitchThreshold.toStringAsFixed(1)}°',
      'R: ${rollThreshold.toStringAsFixed(1)}°',
    );
  }

  /// Draw elliptical deadzone with different pitch/roll radii
  void _drawEllipticalDeadzone(
    Canvas canvas,
    Size size,
    double minPitch,
    double maxPitch,
    double minRoll,
    double maxRoll,
    double pitchRadius,
    double rollRadius,
  ) {
    final center = _getOffsetCenter(size, minPitch, maxPitch, minRoll, maxRoll);
    final centerX = center.dx;
    final centerY = center.dy;

    // Calculate pixel dimensions
    final pitchRange = maxPitch - minPitch;
    final rollRange = maxRoll - minRoll;

    final pitchScale = size.height / pitchRange;
    final rollScale = size.width / rollRange;

    final radiusY = pitchRadius * pitchScale;
    final radiusX = rollRadius * rollScale;

    // Draw ellipse
    final rect = Rect.fromCenter(
      center: Offset(centerX, centerY),
      width: radiusX * 2,
      height: radiusY * 2,
    );

    final paint = Paint()
      ..color = Colors.red.withValues(alpha: 0.3)
      ..style = PaintingStyle.stroke
      ..strokeWidth = 2;

    canvas.drawOval(rect, paint);

    // Draw ellipse labels
    _drawThresholdLabels(
      canvas,
      centerX,
      centerY,
      radiusX,
      radiusY,
      'P: ${pitchRadius.toStringAsFixed(1)}°',
      'R: ${rollRadius.toStringAsFixed(1)}°',
    );
  }

  /// Draw threshold labels for deadzone shapes
  void _drawThresholdLabels(
    Canvas canvas,
    double centerX,
    double centerY,
    double offsetX,
    double offsetY,
    String primaryLabel,
    String? secondaryLabel,
  ) {
    final textStyle = TextStyle(
      color: Colors.red.shade700,
      fontSize: 10,
      fontWeight: FontWeight.bold,
    );

    // Primary label (top-right of deadzone)
    _drawText(
      canvas,
      primaryLabel,
      Offset(centerX + offsetX + 5, centerY - offsetY - 15),
      textStyle,
    );

    // Secondary label if provided (bottom-right of deadzone)
    if (secondaryLabel != null) {
      _drawText(
        canvas,
        secondaryLabel,
        Offset(centerX + offsetX + 5, centerY + offsetY + 5),
        textStyle,
      );
    }
  }

  @override
  bool shouldRepaint(covariant CustomPainter oldDelegate) {
    // For live tracking data, always repaint to show the latest data
    // This is necessary because when we're at buffer capacity (e.g., 300 points),
    // the length stays constant but the data is changing
    return true;
  }
}
