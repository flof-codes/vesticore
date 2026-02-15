import 'package:flutter/material.dart';
import 'package:fl_chart/fl_chart.dart';
import '../../services/analysis_service.dart';

class AnalysisScatterPlot extends StatelessWidget {
  final AnalysisResult analysis;
  final List<int> modeTransitionIndices;

  const AnalysisScatterPlot({
    super.key,
    required this.analysis,
    this.modeTransitionIndices = const [],
  });

  /// Interpolate between blue (past) and red (recent) based on progress 0.0-1.0
  Color _getTimeColor(double progress) {
    // Blue (past) -> Red (recent)
    return Color.lerp(Colors.blue, Colors.red, progress)!;
  }

  @override
  Widget build(BuildContext context) {
    final totalPoints = analysis.rollValues.length;

    // Create scatter spots with time-based coloring
    final spots = <ScatterSpot>[];
    for (int i = 0; i < totalPoints; i++) {
      final progress = totalPoints > 1 ? i / (totalPoints - 1) : 0.0;
      spots.add(ScatterSpot(
        analysis.rollValues[i],
        analysis.pitchValues[i],
        dotPainter: FlDotCirclePainter(
          radius: 4,
          color: _getTimeColor(progress).withValues(alpha: 0.7),
          strokeWidth: 0,
        ),
      ));
    }

    return Card(
      elevation: 4,
      child: Padding(
        padding: const EdgeInsets.all(16),
        child: Column(
          crossAxisAlignment: CrossAxisAlignment.start,
          children: [
            const Text(
              'Orientation Distribution - Pitch vs Roll',
              style: TextStyle(fontSize: 18, fontWeight: FontWeight.bold),
            ),
            Text(
              'Pitch SD=${analysis.pitchStats.stdDev.toStringAsFixed(3)}° | '
              'Roll SD=${analysis.rollStats.stdDev.toStringAsFixed(3)}° | '
              'Yaw SD=${analysis.yawStats.stdDev.toStringAsFixed(3)}°',
              style: const TextStyle(fontSize: 12, color: Colors.grey),
            ),
            const SizedBox(height: 16),
            SizedBox(
              height: 300,
              child: ScatterChart(
                ScatterChartData(
                  scatterSpots: spots,
                  minX: analysis.rollStats.min - 5,
                  maxX: analysis.rollStats.max + 5,
                  minY: analysis.pitchStats.min - 5,
                  maxY: analysis.pitchStats.max + 5,
                  borderData: FlBorderData(show: true),
                  gridData: const FlGridData(show: true),
                  scatterLabelSettings: ScatterLabelSettings(
                    showLabel: false,
                  ),
                  titlesData: const FlTitlesData(
                    leftTitles: AxisTitles(
                      axisNameWidget: Text('Pitch (degrees)'),
                      sideTitles: SideTitles(showTitles: true),
                    ),
                    bottomTitles: AxisTitles(
                      axisNameWidget: Text('Roll (degrees)'),
                      sideTitles: SideTitles(showTitles: true),
                    ),
                    topTitles: AxisTitles(
                      sideTitles: SideTitles(showTitles: false),
                    ),
                    rightTitles: AxisTitles(
                      sideTitles: SideTitles(showTitles: false),
                    ),
                  ),
                  scatterTouchData: ScatterTouchData(
                    enabled: true,
                    touchTooltipData: ScatterTouchTooltipData(
                      getTooltipItems: (ScatterSpot spot) {
                        return ScatterTooltipItem(
                          'Roll: ${spot.x.toStringAsFixed(1)}°\nPitch: ${spot.y.toStringAsFixed(1)}°',
                          textStyle: const TextStyle(color: Colors.white),
                        );
                      },
                    ),
                  ),
                ),
              ),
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
