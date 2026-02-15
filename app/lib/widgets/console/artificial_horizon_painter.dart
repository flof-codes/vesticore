import 'package:flutter/material.dart';
import 'dart:math' as math;

class ArtificialHorizonPainter extends CustomPainter {
  final double pitch; // Up/down movement
  final double roll; // Rotation of horizon line

  ArtificialHorizonPainter({required this.pitch, required this.roll});

  @override
  void paint(Canvas canvas, Size size) {
    final centerX = size.width / 2;
    final centerY = size.height / 2;

    // Clamp pitch to reasonable limits for display
    final clampedPitch = pitch.clamp(-45.0, 45.0);

    // Calculate pitch offset (positive pitch moves line up)
    final pitchOffset = (clampedPitch / 45.0) * (size.height * 0.3);
    final horizonY = centerY - pitchOffset;

    // Convert roll to radians for rotation
    final rollRadians = roll * math.pi / 180.0;

    // Calculate line endpoints after rotation
    final lineLength = size.width * 1.5; // Make line longer than box width
    final halfLength = lineLength / 2;

    // Calculate rotated line endpoints
    final x1 = centerX - halfLength * math.cos(rollRadians);
    final y1 = horizonY + halfLength * math.sin(rollRadians);
    final x2 = centerX + halfLength * math.cos(rollRadians);
    final y2 = horizonY - halfLength * math.sin(rollRadians);

    // Draw background split (sky/ground effect)
    final skyPath = Path();
    skyPath.moveTo(0, 0);
    skyPath.lineTo(size.width, 0);
    skyPath.lineTo(x2, y2);
    skyPath.lineTo(x1, y1);
    skyPath.close();

    final skyPaint = Paint()
      ..color = Colors.lightBlue.shade100
      ..style = PaintingStyle.fill;
    canvas.drawPath(skyPath, skyPaint);

    final groundPath = Path();
    groundPath.moveTo(x1, y1);
    groundPath.lineTo(x2, y2);
    groundPath.lineTo(size.width, size.height);
    groundPath.lineTo(0, size.height);
    groundPath.close();

    final groundPaint = Paint()
      ..color = Colors.brown.shade200
      ..style = PaintingStyle.fill;
    canvas.drawPath(groundPath, groundPaint);

    // Draw horizon line
    final horizonPaint = Paint()
      ..color = Colors.black
      ..strokeWidth = 3
      ..style = PaintingStyle.stroke;

    canvas.drawLine(Offset(x1, y1), Offset(x2, y2), horizonPaint);

    // Draw center reference marks
    final referencePaint = Paint()
      ..color = Colors.red
      ..strokeWidth = 2
      ..style = PaintingStyle.stroke;

    // Center dot
    canvas.drawCircle(Offset(centerX, centerY), 4, referencePaint);

    // Horizontal reference lines
    const refLength = 20.0;
    canvas.drawLine(
      Offset(centerX - refLength, centerY),
      Offset(centerX + refLength, centerY),
      referencePaint,
    );

    // Vertical reference line
    canvas.drawLine(
      Offset(centerX, centerY - refLength / 2),
      Offset(centerX, centerY + refLength / 2),
      referencePaint,
    );

    // Add value labels
    const textStyle = TextStyle(
      color: Colors.black,
      fontSize: 12,
      fontWeight: FontWeight.bold,
    );

    _drawText(
      canvas,
      'Pitch: ${pitch.toStringAsFixed(1)}°',
      const Offset(10, 10),
      textStyle,
    );
    _drawText(
      canvas,
      'Roll: ${roll.toStringAsFixed(1)}°',
      const Offset(10, 25),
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

  @override
  bool shouldRepaint(covariant CustomPainter oldDelegate) => true;
}
