import 'package:app/models/session/core/home_position_sample.dart';
import 'package:flutter/material.dart';
import 'package:fl_chart/fl_chart.dart';
import 'dart:math' as math;

/// Graph showing home movement offsets over time
/// These are the movement offsets from home_movement config interpolation
class HomeMovementHistoryGraph extends StatelessWidget {
  final List<HomePositionSample> homePositionHistory;
  final double height;
  final int displayStartTime; // milliseconds
  final int displayEndTime; // milliseconds
  final List<int> modeTransitionTimestamps;

  const HomeMovementHistoryGraph({
    super.key,
    required this.homePositionHistory,
    this.height = 200,
    required this.displayStartTime,
    required this.displayEndTime,
    this.modeTransitionTimestamps = const [],
  });

  /// Check if any sample has non-zero movement data
  bool get hasMovementData {
    return homePositionHistory.any(
      (sample) =>
          sample.movePitchOffset != 0.0 ||
          sample.moveRollOffset != 0.0 ||
          sample.moveYawOffset != 0.0,
    );
  }

  @override
  Widget build(BuildContext context) {
    if (homePositionHistory.isEmpty || !hasMovementData) {
      return Container(
        height: height,
        alignment: Alignment.center,
        child: Column(
          mainAxisAlignment: MainAxisAlignment.center,
          children: [
            Icon(Icons.moving, size: 48, color: Colors.grey[400]),
            const SizedBox(height: 8),
            Text(
              'No home movement data available',
              style: TextStyle(color: Colors.grey[600]),
            ),
          ],
        ),
      );
    }

    // Filter data to display range
    final displayData = homePositionHistory.where((sample) {
      return sample.timestamp >= displayStartTime &&
          sample.timestamp <= displayEndTime;
    }).toList();

    if (displayData.isEmpty) {
      return Container(
        height: height,
        alignment: Alignment.center,
        child: Text(
          'No home movement data in this time range',
          style: TextStyle(color: Colors.grey[600]),
        ),
      );
    }

    // Calculate min/max values for Y axis
    double minValue = double.infinity;
    double maxValue = double.negativeInfinity;

    for (final sample in displayData) {
      minValue = math.min(minValue, sample.movePitchOffset);
      minValue = math.min(minValue, sample.moveRollOffset);
      minValue = math.min(minValue, sample.moveYawOffset);
      maxValue = math.max(maxValue, sample.movePitchOffset);
      maxValue = math.max(maxValue, sample.moveRollOffset);
      maxValue = math.max(maxValue, sample.moveYawOffset);
    }

    // Add padding to Y axis
    final yPadding = (maxValue - minValue) * 0.1;
    minValue -= yPadding;
    maxValue += yPadding;

    // Ensure reasonable Y-axis range
    if ((maxValue - minValue) < 1.0) {
      final center = (maxValue + minValue) / 2;
      minValue = center - 0.5;
      maxValue = center + 0.5;
    }

    // Calculate X-axis bounds
    final minX = displayStartTime / 1000.0;
    final maxX = displayEndTime / 1000.0;

    return SizedBox(
      height: height,
      child: LineChart(
        LineChartData(
          gridData: FlGridData(
            show: true,
            drawVerticalLine: true,
            horizontalInterval: 10,
            verticalInterval: 1,
            getDrawingHorizontalLine: (value) {
              return FlLine(color: Colors.grey[300]!, strokeWidth: 1);
            },
            getDrawingVerticalLine: (value) {
              return FlLine(color: Colors.grey[300]!, strokeWidth: 1);
            },
          ),
          titlesData: FlTitlesData(
            show: true,
            rightTitles: const AxisTitles(
              sideTitles: SideTitles(showTitles: false),
            ),
            topTitles: const AxisTitles(
              sideTitles: SideTitles(showTitles: false),
            ),
            bottomTitles: AxisTitles(
              axisNameWidget: const Text(
                'Time (s)',
                style: TextStyle(color: Colors.grey, fontSize: 12),
              ),
              sideTitles: SideTitles(
                showTitles: true,
                reservedSize: 30,
                interval: math.max((maxX - minX) / 5, 1),
                getTitlesWidget: (value, meta) {
                  // Show time relative to display start
                  final displayValue = value - (displayStartTime / 1000.0);

                  if (displayValue < 0) return Container();

                  return Text(
                    '${displayValue.toStringAsFixed(0)}s',
                    style: const TextStyle(
                      color: Colors.grey,
                      fontWeight: FontWeight.bold,
                      fontSize: 12,
                    ),
                  );
                },
              ),
            ),
            leftTitles: AxisTitles(
              sideTitles: SideTitles(
                showTitles: true,
                interval: 10,
                reservedSize: 40,
                getTitlesWidget: (value, meta) {
                  return Text(
                    '${value.toStringAsFixed(1)}°',
                    style: const TextStyle(
                      color: Colors.grey,
                      fontWeight: FontWeight.bold,
                      fontSize: 12,
                    ),
                  );
                },
              ),
            ),
          ),
          borderData: FlBorderData(
            show: true,
            border: Border.all(color: Colors.grey[400]!),
          ),
          minX: minX,
          maxX: maxX,
          minY: minValue,
          maxY: maxValue,
          lineBarsData: [
            // Move Pitch offset line
            LineChartBarData(
              spots: homePositionHistory
                  .where(
                    (sample) =>
                        sample.timestamp >= displayStartTime &&
                        sample.timestamp <= displayEndTime,
                  )
                  .map(
                    (sample) => FlSpot(
                      sample.timestamp / 1000.0,
                      sample.movePitchOffset,
                    ),
                  )
                  .toList(),
              isCurved: true,
              color: Colors.purple,
              barWidth: 2,
              isStrokeCapRound: true,
              dotData: const FlDotData(show: false),
              belowBarData: BarAreaData(show: false),
            ),
            // Move Roll offset line
            LineChartBarData(
              spots: homePositionHistory
                  .where(
                    (sample) =>
                        sample.timestamp >= displayStartTime &&
                        sample.timestamp <= displayEndTime,
                  )
                  .map(
                    (sample) => FlSpot(
                      sample.timestamp / 1000.0,
                      sample.moveRollOffset,
                    ),
                  )
                  .toList(),
              isCurved: true,
              color: Colors.teal,
              barWidth: 2,
              isStrokeCapRound: true,
              dotData: const FlDotData(show: false),
              belowBarData: BarAreaData(show: false),
            ),
            // Move Yaw offset line
            LineChartBarData(
              spots: homePositionHistory
                  .where(
                    (sample) =>
                        sample.timestamp >= displayStartTime &&
                        sample.timestamp <= displayEndTime,
                  )
                  .map(
                    (sample) => FlSpot(
                      sample.timestamp / 1000.0,
                      sample.moveYawOffset,
                    ),
                  )
                  .toList(),
              isCurved: true,
              color: Colors.amber,
              barWidth: 2,
              isStrokeCapRound: true,
              dotData: const FlDotData(show: false),
              belowBarData: BarAreaData(show: false),
            ),
          ],
          extraLinesData: ExtraLinesData(
            verticalLines: modeTransitionTimestamps
                .where(
                  (timestamp) =>
                      timestamp >= displayStartTime &&
                      timestamp <= displayEndTime,
                )
                .map(
                  (timestamp) => VerticalLine(
                    x: timestamp / 1000.0,
                    color: Colors.grey.shade400,
                    strokeWidth: 2,
                    dashArray: [5, 5],
                  ),
                )
                .toList(),
          ),
          lineTouchData: LineTouchData(
            touchTooltipData: LineTouchTooltipData(
              fitInsideHorizontally: true,
              fitInsideVertically: true,
              getTooltipItems: (List<LineBarSpot> touchedBarSpots) {
                return touchedBarSpots.map((barSpot) {
                  final flSpot = barSpot;
                  String label;
                  switch (barSpot.barIndex) {
                    case 0:
                      label = 'Pitch';
                      break;
                    case 1:
                      label = 'Roll';
                      break;
                    case 2:
                      label = 'Yaw';
                      break;
                    default:
                      label = '';
                  }
                  return LineTooltipItem(
                    '$label: ${flSpot.y.toStringAsFixed(2)}°',
                    TextStyle(
                      color: barSpot.bar.color,
                      fontWeight: FontWeight.bold,
                    ),
                  );
                }).toList();
              },
            ),
          ),
        ),
      ),
    );
  }
}
