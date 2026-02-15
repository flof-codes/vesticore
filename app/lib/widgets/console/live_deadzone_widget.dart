import 'package:app/models/session/core/deadzone_sample.dart';
import 'package:flutter/material.dart';
import 'package:fl_chart/fl_chart.dart';
import 'dart:math' as math;

class LiveDeadzoneWidget extends StatelessWidget {
  final List<DeadzoneSample> data;
  final int maxDataPoints;

  const LiveDeadzoneWidget({
    super.key,
    required this.data,
    this.maxDataPoints = 100,
  });

  @override
  Widget build(BuildContext context) {
    return Container(
      padding: const EdgeInsets.all(16),
      child: Column(
        children: [
          const Text(
            'Live Deadzone Thresholds',
            style: TextStyle(fontSize: 16, fontWeight: FontWeight.bold),
          ),
          const SizedBox(height: 8),
          // Legend
          Row(
            mainAxisAlignment: MainAxisAlignment.center,
            children: [
              _buildLegendItem('Pitch Threshold', Colors.blue),
              const SizedBox(width: 24),
              _buildLegendItem('Roll Threshold', Colors.green),
            ],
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
                child: data.isEmpty
                    ? Center(
                        child: Column(
                          mainAxisAlignment: MainAxisAlignment.center,
                          children: [
                            Icon(Icons.tune, size: 48, color: Colors.grey[400]),
                            const SizedBox(height: 8),
                            Text(
                              'No deadzone data',
                              style: TextStyle(color: Colors.grey[600]),
                            ),
                          ],
                        ),
                      )
                    : _buildChart(),
              ),
            ),
          ),
          const SizedBox(height: 8),
          if (data.isNotEmpty) _buildCurrentValues(),
        ],
      ),
    );
  }

  Widget _buildChart() {
    // Calculate time range
    final startTime = data.first.timestamp;
    final endTime = data.last.timestamp;
    final timeRange = (endTime - startTime) / 1000.0; // Convert to seconds

    // Calculate min/max values for Y axis
    double minValue = double.infinity;
    double maxValue = double.negativeInfinity;

    for (final sample in data) {
      minValue = math.min(minValue, sample.pitchThreshold);
      minValue = math.min(minValue, sample.rollThreshold);
      maxValue = math.max(maxValue, sample.pitchThreshold);
      maxValue = math.max(maxValue, sample.rollThreshold);
    }

    // Add padding
    final yPadding = math.max((maxValue - minValue) * 0.1, 0.5);
    minValue = math.max(0, minValue - yPadding);
    maxValue += yPadding;

    return LineChart(
      LineChartData(
        gridData: FlGridData(
          show: true,
          drawVerticalLine: true,
          horizontalInterval: 1,
          verticalInterval: math.max(timeRange / 5, 1),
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
            sideTitles: SideTitles(
              showTitles: true,
              reservedSize: 30,
              interval: math.max(timeRange / 5, 1),
              getTitlesWidget: (value, meta) {
                return Text(
                  '${value.toInt()}s',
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
              interval: math.max((maxValue - minValue) / 5, 0.5),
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
        minX: 0,
        maxX: timeRange,
        minY: minValue,
        maxY: maxValue,
        lineBarsData: [
          // Pitch threshold line
          LineChartBarData(
            spots: data
                .map(
                  (sample) => FlSpot(
                    (sample.timestamp - startTime) / 1000.0,
                    sample.pitchThreshold,
                  ),
                )
                .toList(),
            isCurved: false,
            color: Colors.blue,
            barWidth: 2,
            isStrokeCapRound: true,
            dotData: const FlDotData(show: false),
            belowBarData: BarAreaData(
              show: true,
              color: Colors.blue.withValues(alpha: 0.1),
            ),
          ),
          // Roll threshold line
          LineChartBarData(
            spots: data
                .map(
                  (sample) => FlSpot(
                    (sample.timestamp - startTime) / 1000.0,
                    sample.rollThreshold,
                  ),
                )
                .toList(),
            isCurved: false,
            color: Colors.green,
            barWidth: 2,
            isStrokeCapRound: true,
            dotData: const FlDotData(show: false),
            belowBarData: BarAreaData(
              show: true,
              color: Colors.green.withValues(alpha: 0.1),
            ),
          ),
        ],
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
    );
  }

  Widget _buildCurrentValues() {
    final latest = data.last;

    return Container(
      padding: const EdgeInsets.symmetric(horizontal: 16, vertical: 8),
      decoration: BoxDecoration(
        color: Colors.grey[100],
        borderRadius: BorderRadius.circular(8),
      ),
      child: Row(
        mainAxisAlignment: MainAxisAlignment.spaceEvenly,
        children: [
          _buildValueDisplay('Pitch', latest.pitchThreshold, Colors.blue),
          _buildValueDisplay('Roll', latest.rollThreshold, Colors.green),
        ],
      ),
    );
  }

  Widget _buildValueDisplay(String label, double value, Color color) {
    return Column(
      children: [
        Text(label, style: TextStyle(fontSize: 12, color: Colors.grey[600])),
        const SizedBox(height: 2),
        Text(
          '${value.toStringAsFixed(2)}°',
          style: TextStyle(
            fontSize: 16,
            fontWeight: FontWeight.bold,
            color: color,
          ),
        ),
      ],
    );
  }

  Widget _buildLegendItem(String label, Color color) {
    return Row(
      mainAxisSize: MainAxisSize.min,
      children: [
        Container(width: 12, height: 3, color: color),
        const SizedBox(width: 4),
        Text(label, style: const TextStyle(fontSize: 12)),
      ],
    );
  }
}
