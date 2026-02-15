import 'package:app/models/session/core/deadzone_sample.dart';
import 'package:flutter/material.dart';
import 'package:fl_chart/fl_chart.dart';
import 'dart:math' as math;

class DeadZoneHistoryWidget extends StatelessWidget {
  final List<DeadzoneSample> historyData;
  final double height;
  final int displayStartTime; // milliseconds
  final int displayEndTime; // milliseconds
  final List<int> modeTransitionTimestamps;

  const DeadZoneHistoryWidget({
    super.key,
    required this.historyData,
    this.height = 250,
    required this.displayStartTime,
    required this.displayEndTime,
    this.modeTransitionTimestamps = const [],
  });

  @override
  Widget build(BuildContext context) {
    if (historyData.isEmpty) {
      return Container(
        height: height,
        alignment: Alignment.center,
        child: Column(
          mainAxisAlignment: MainAxisAlignment.center,
          children: [
            Icon(Icons.tune, size: 48, color: Colors.grey[400]),
            const SizedBox(height: 8),
            Text(
              'No deadzone history available',
              style: TextStyle(color: Colors.grey[600]),
            ),
          ],
        ),
      );
    }

    // Filter data to display range
    final displayData = historyData.where((sample) {
      return sample.timestamp >= displayStartTime &&
          sample.timestamp <= displayEndTime;
    }).toList();

    if (displayData.isEmpty) {
      return Container(
        height: height,
        alignment: Alignment.center,
        child: Text(
          'No deadzone data in this time range',
          style: TextStyle(color: Colors.grey[600]),
        ),
      );
    }

    // Calculate display time range
    final double minX = displayStartTime / 1000.0;
    final double maxX = displayEndTime / 1000.0;

    // Calculate Y-axis bounds
    double minY = double.infinity;
    double maxY = double.negativeInfinity;

    for (final sample in displayData) {
      minY = math.min(minY, sample.pitchThreshold);
      minY = math.min(minY, sample.rollThreshold);
      maxY = math.max(maxY, sample.pitchThreshold);
      maxY = math.max(maxY, sample.rollThreshold);
    }

    // Add padding to Y-axis
    final yPadding = (maxY - minY) * 0.1;
    if (yPadding > 0) {
      minY -= yPadding;
      maxY += yPadding;
    } else {
      // If all values are the same
      minY -= 1.0;
      maxY += 1.0;
    }

    return SizedBox(
      height: height,
      child: LineChart(
        LineChartData(
          gridData: FlGridData(
            show: true,
            drawVerticalLine: true,
            horizontalInterval: (maxY - minY) / 5,
            verticalInterval: (maxX - minX) / 5,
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
              axisNameWidget: const Text(
                'Threshold (°)',
                style: TextStyle(color: Colors.grey, fontSize: 12),
              ),
              sideTitles: SideTitles(
                showTitles: true,
                interval: (maxY - minY) / 5,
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
          minY: minY,
          maxY: maxY,
          lineBarsData: [
            // Pitch threshold line
            LineChartBarData(
              spots: historyData
                  .where(
                    (sample) =>
                        sample.timestamp >= displayStartTime &&
                        sample.timestamp <= displayEndTime,
                  )
                  .map(
                    (sample) => FlSpot(
                      sample.timestamp / 1000.0,
                      sample.pitchThreshold,
                    ),
                  )
                  .toList(),
              isCurved: true,
              color: Colors.red,
              barWidth: 2,
              isStrokeCapRound: true,
              dotData: const FlDotData(show: false),
              belowBarData: BarAreaData(show: false),
            ),
            // Roll threshold line
            LineChartBarData(
              spots: historyData
                  .where(
                    (sample) =>
                        sample.timestamp >= displayStartTime &&
                        sample.timestamp <= displayEndTime,
                  )
                  .map(
                    (sample) =>
                        FlSpot(sample.timestamp / 1000.0, sample.rollThreshold),
                  )
                  .toList(),
              isCurved: true,
              color: Colors.blue,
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
                    default:
                      label = '';
                  }

                  // Show time relative to display start
                  final timeValue = flSpot.x - (displayStartTime / 1000.0);

                  return LineTooltipItem(
                    '$label: ${flSpot.y.toStringAsFixed(2)}° @ ${timeValue.toStringAsFixed(1)}s',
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
