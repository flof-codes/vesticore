import 'package:flutter/material.dart';
import 'package:fl_chart/fl_chart.dart';
import '../../services/analysis_service.dart';

class CombinedOrientationGraph extends StatelessWidget {
  final AnalysisResult analysis;
  final List<int> modeTransitionIndices;

  const CombinedOrientationGraph({
    super.key,
    required this.analysis,
    required this.modeTransitionIndices,
  });

  @override
  Widget build(BuildContext context) {
    final pitchSpots = <FlSpot>[];
    final rollSpots = <FlSpot>[];
    final yawSpots = <FlSpot>[];
    final timeInSeconds = analysis.timestamps.isEmpty
        ? <double>[]
        : analysis.timestamps
            .map((t) => (t - analysis.timestamps.first) / 1000.0)
            .toList();

    // Build spots for pitch, roll, and yaw
    for (int i = 0; i < analysis.pitchValues.length; i++) {
      pitchSpots.add(FlSpot(timeInSeconds[i], analysis.pitchValues[i]));
      rollSpots.add(FlSpot(timeInSeconds[i], analysis.rollValues[i]));
      yawSpots.add(FlSpot(timeInSeconds[i], analysis.yawValues[i]));
    }

    // Calculate Y-axis bounds to accommodate all datasets
    final allValues = [...analysis.pitchValues, ...analysis.rollValues, ...analysis.yawValues];
    final minY = allValues.isEmpty ? -10 : allValues.reduce((a, b) => a < b ? a : b) - 5;
    final maxY = allValues.isEmpty ? 10 : allValues.reduce((a, b) => a > b ? a : b) + 5;

    return Card(
      elevation: 4,
      child: Padding(
        padding: const EdgeInsets.all(16),
        child: Column(
          crossAxisAlignment: CrossAxisAlignment.start,
          children: [
            // Title and Legend Row
            Row(
              mainAxisAlignment: MainAxisAlignment.spaceBetween,
              children: [
                const Text(
                  'Pitch & Roll Over Time',
                  style: TextStyle(fontSize: 18, fontWeight: FontWeight.bold),
                ),
                // Legend
                Row(
                  mainAxisSize: MainAxisSize.min,
                  children: [
                    _buildLegendItem('Pitch', Colors.blue),
                    const SizedBox(width: 16),
                    _buildLegendItem('Roll', Colors.green),
                    const SizedBox(width: 16),
                    _buildLegendItem('Yaw', Colors.orange),
                  ],
                ),
              ],
            ),
            const SizedBox(height: 16),
            // Chart
            SizedBox(
              height: 250,
              child: LineChart(
                LineChartData(
                  lineBarsData: [
                    // Pitch line
                    LineChartBarData(
                      spots: pitchSpots,
                      isCurved: false,
                      color: Colors.blue,
                      barWidth: 2,
                      dotData: FlDotData(show: false),
                    ),
                    // Roll line
                    LineChartBarData(
                      spots: rollSpots,
                      isCurved: false,
                      color: Colors.green,
                      barWidth: 2,
                      dotData: FlDotData(show: false),
                    ),
                    // Yaw line
                    LineChartBarData(
                      spots: yawSpots,
                      isCurved: false,
                      color: Colors.orange,
                      barWidth: 2,
                      dotData: FlDotData(show: false),
                    ),
                  ],
                  extraLinesData: ExtraLinesData(
                    horizontalLines: [
                      // Pitch mean line
                      HorizontalLine(
                        y: analysis.pitchStats.mean,
                        color: Colors.blue.withValues(alpha: 0.5),
                        strokeWidth: 2,
                        dashArray: [5, 5],
                        label: HorizontalLineLabel(
                          show: true,
                          labelResolver: (line) =>
                              'Pitch Mean: ${analysis.pitchStats.mean.toStringAsFixed(3)}°',
                          style: TextStyle(
                            color: Colors.blue.shade700,
                            fontSize: 10,
                            fontWeight: FontWeight.w500,
                          ),
                          alignment: Alignment.topRight,
                        ),
                      ),
                      // Roll mean line
                      HorizontalLine(
                        y: analysis.rollStats.mean,
                        color: Colors.green.withValues(alpha: 0.5),
                        strokeWidth: 2,
                        dashArray: [5, 5],
                        label: HorizontalLineLabel(
                          show: true,
                          labelResolver: (line) =>
                              'Roll Mean: ${analysis.rollStats.mean.toStringAsFixed(3)}°',
                          style: TextStyle(
                            color: Colors.green.shade700,
                            fontSize: 10,
                            fontWeight: FontWeight.w500,
                          ),
                          alignment: Alignment.bottomRight,
                        ),
                      ),
                      // Pitch standard deviation lines
                      HorizontalLine(
                        y: analysis.pitchStats.mean + analysis.pitchStats.stdDev,
                        color: Colors.blue.withValues(alpha: 0.2),
                        strokeWidth: 1,
                      ),
                      HorizontalLine(
                        y: analysis.pitchStats.mean - analysis.pitchStats.stdDev,
                        color: Colors.blue.withValues(alpha: 0.2),
                        strokeWidth: 1,
                      ),
                      // Roll standard deviation lines
                      HorizontalLine(
                        y: analysis.rollStats.mean + analysis.rollStats.stdDev,
                        color: Colors.green.withValues(alpha: 0.2),
                        strokeWidth: 1,
                      ),
                      HorizontalLine(
                        y: analysis.rollStats.mean - analysis.rollStats.stdDev,
                        color: Colors.green.withValues(alpha: 0.2),
                        strokeWidth: 1,
                      ),
                      // Yaw mean line
                      HorizontalLine(
                        y: analysis.yawStats.mean,
                        color: Colors.orange.withValues(alpha: 0.5),
                        strokeWidth: 2,
                        dashArray: [5, 5],
                        label: HorizontalLineLabel(
                          show: true,
                          labelResolver: (line) =>
                              'Yaw Mean: ${analysis.yawStats.mean.toStringAsFixed(3)}°',
                          style: TextStyle(
                            color: Colors.orange.shade700,
                            fontSize: 10,
                            fontWeight: FontWeight.w500,
                          ),
                          alignment: Alignment.centerRight,
                        ),
                      ),
                      // Yaw standard deviation lines
                      HorizontalLine(
                        y: analysis.yawStats.mean + analysis.yawStats.stdDev,
                        color: Colors.orange.withValues(alpha: 0.2),
                        strokeWidth: 1,
                      ),
                      HorizontalLine(
                        y: analysis.yawStats.mean - analysis.yawStats.stdDev,
                        color: Colors.orange.withValues(alpha: 0.2),
                        strokeWidth: 1,
                      ),
                    ],
                    verticalLines: _buildModeTransitionLines(timeInSeconds),
                  ),
                  minX: 0,
                  maxX: timeInSeconds.isNotEmpty ? timeInSeconds.last : 1,
                  minY: minY.toDouble(),
                  maxY: maxY.toDouble(),
                  borderData: FlBorderData(show: true),
                  gridData: FlGridData(show: true),
                  titlesData: FlTitlesData(
                    leftTitles: AxisTitles(
                      axisNameWidget: const Text('Orientation (degrees)'),
                      sideTitles: SideTitles(showTitles: true),
                    ),
                    bottomTitles: AxisTitles(
                      axisNameWidget: const Text('Time (seconds)'),
                      sideTitles: SideTitles(showTitles: true),
                    ),
                    topTitles: AxisTitles(
                      sideTitles: SideTitles(showTitles: false),
                    ),
                    rightTitles: AxisTitles(
                      sideTitles: SideTitles(showTitles: false),
                    ),
                  ),
                  lineTouchData: LineTouchData(
                    enabled: true,
                    touchTooltipData: LineTouchTooltipData(
                      getTooltipItems: (List<LineBarSpot> spots) {
                        return spots.map((LineBarSpot spot) {
                          String label;
                          Color color;
                          switch (spot.barIndex) {
                            case 0:
                              label = 'Pitch';
                              color = Colors.blue;
                              break;
                            case 1:
                              label = 'Roll';
                              color = Colors.green;
                              break;
                            case 2:
                              label = 'Yaw';
                              color = Colors.orange;
                              break;
                            default:
                              label = '';
                              color = Colors.grey;
                          }
                          return LineTooltipItem(
                            '$label: ${spot.y.toStringAsFixed(1)}°\nTime: ${spot.x.toStringAsFixed(1)}s',
                            TextStyle(
                              color: color,
                              fontWeight: FontWeight.bold,
                            ),
                          );
                        }).toList();
                      },
                    ),
                  ),
                ),
              ),
            ),
            const SizedBox(height: 8),
            // Standard deviation info
            Row(
              mainAxisAlignment: MainAxisAlignment.center,
              children: [
                Text(
                  'Pitch σ: ${analysis.pitchStats.stdDev.toStringAsFixed(3)}°',
                  style: TextStyle(
                    fontSize: 12,
                    color: Colors.blue.withValues(alpha: 0.7),
                  ),
                ),
                const SizedBox(width: 24),
                Text(
                  'Roll σ: ${analysis.rollStats.stdDev.toStringAsFixed(3)}°',
                  style: TextStyle(
                    fontSize: 12,
                    color: Colors.green.withValues(alpha: 0.7),
                  ),
                ),
                const SizedBox(width: 24),
                Text(
                  'Yaw σ: ${analysis.yawStats.stdDev.toStringAsFixed(3)}°',
                  style: TextStyle(
                    fontSize: 12,
                    color: Colors.orange.withValues(alpha: 0.7),
                  ),
                ),
              ],
            ),
          ],
        ),
      ),
    );
  }

  Widget _buildLegendItem(String label, Color color) {
    return Row(
      mainAxisSize: MainAxisSize.min,
      children: [
        Container(
          width: 20,
          height: 3,
          decoration: BoxDecoration(
            color: color,
            borderRadius: BorderRadius.circular(1.5),
          ),
        ),
        const SizedBox(width: 4),
        Text(
          label,
          style: const TextStyle(fontSize: 12),
        ),
      ],
    );
  }

  List<VerticalLine> _buildModeTransitionLines(List<double> timeInSeconds) {
    if (modeTransitionIndices.isEmpty || timeInSeconds.isEmpty) {
      return [];
    }

    final lines = <VerticalLine>[];
    for (final index in modeTransitionIndices) {
      if (index >= 0 && index < timeInSeconds.length) {
        lines.add(
          VerticalLine(
            x: timeInSeconds[index],
            color: Colors.red,
            strokeWidth: 1,
            dashArray: [5, 5], // 5px dash, 5px gap as specified
          ),
        );
      }
    }
    return lines;
  }
}