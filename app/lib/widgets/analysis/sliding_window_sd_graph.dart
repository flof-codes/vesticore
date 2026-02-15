import 'package:flutter/material.dart';
import 'package:fl_chart/fl_chart.dart';
import '../../models/session/core/orientation_sample.dart';
import '../../utils/sliding_window_calculator.dart';

/// Chart widget for displaying sliding window standard deviation over time
/// Shows pitch SD, roll SD, and combined SD as toggleable lines with a window size slider
class SlidingWindowSdGraph extends StatefulWidget {
  final List<OrientationSample> samples;
  final List<int> modeTransitionIndices;

  const SlidingWindowSdGraph({
    super.key,
    required this.samples,
    this.modeTransitionIndices = const [],
  });

  @override
  State<SlidingWindowSdGraph> createState() => _SlidingWindowSdGraphState();
}

class _SlidingWindowSdGraphState extends State<SlidingWindowSdGraph> {
  double _windowSize = 1.0;
  bool _showPitch = false;
  bool _showRoll = false;
  bool _showYaw = false;
  bool _showCombined = true;

  final SlidingWindowCalculator _calculator = SlidingWindowCalculator();
  SlidingWindowResult? _result;

  @override
  void initState() {
    super.initState();
    _calculateData();
  }

  @override
  void didUpdateWidget(SlidingWindowSdGraph oldWidget) {
    super.didUpdateWidget(oldWidget);
    if (oldWidget.samples != widget.samples) {
      _calculateData();
    }
  }

  void _calculateData() {
    if (widget.samples.isEmpty) {
      setState(() => _result = null);
      return;
    }

    setState(() {
      _result = _calculator.calculateSlidingWindowStdDeviation(
        samples: widget.samples,
        windowSizeSeconds: _windowSize,
      );
    });
  }

  @override
  Widget build(BuildContext context) {
    return Card(
      elevation: 4,
      child: Padding(
        padding: const EdgeInsets.all(16),
        child: Column(
          crossAxisAlignment: CrossAxisAlignment.start,
          children: [
            // Title
            const Text(
              'Standard Deviation Over Time',
              style: TextStyle(fontSize: 18, fontWeight: FontWeight.bold),
            ),
            const SizedBox(height: 12),

            // Checkboxes
            Row(
              children: [
                _buildCheckbox('Combined', _showCombined, Colors.purple, (v) {
                  setState(() => _showCombined = v ?? false);
                }),
                const SizedBox(width: 16),
                _buildCheckbox('Pitch', _showPitch, Colors.blue, (v) {
                  setState(() => _showPitch = v ?? false);
                }),
                const SizedBox(width: 16),
                _buildCheckbox('Roll', _showRoll, Colors.green, (v) {
                  setState(() => _showRoll = v ?? false);
                }),
                const SizedBox(width: 16),
                _buildCheckbox('Yaw', _showYaw, Colors.orange, (v) {
                  setState(() => _showYaw = v ?? false);
                }),
              ],
            ),
            const SizedBox(height: 16),

            // Chart
            SizedBox(
              height: 250,
              child: _buildChart(),
            ),
            const SizedBox(height: 16),

            // Slider
            Row(
              children: [
                const Text('Window: ', style: TextStyle(fontSize: 14)),
                Expanded(
                  child: Slider(
                    value: _windowSize,
                    min: 0.1,
                    max: 5.0,
                    divisions: 49, // 0.1 steps from 0.1 to 5.0
                    label: '${_windowSize.toStringAsFixed(1)}s',
                    onChanged: (value) {
                      setState(() => _windowSize = value);
                    },
                    onChangeEnd: (value) {
                      _calculateData();
                    },
                  ),
                ),
                SizedBox(
                  width: 50,
                  child: Text(
                    '${_windowSize.toStringAsFixed(1)}s',
                    style: const TextStyle(fontSize: 14),
                  ),
                ),
              ],
            ),
          ],
        ),
      ),
    );
  }

  Widget _buildCheckbox(
    String label,
    bool value,
    Color color,
    ValueChanged<bool?> onChanged,
  ) {
    return Row(
      mainAxisSize: MainAxisSize.min,
      children: [
        SizedBox(
          width: 24,
          height: 24,
          child: Checkbox(
            value: value,
            onChanged: onChanged,
            activeColor: color,
          ),
        ),
        const SizedBox(width: 4),
        Container(width: 16, height: 3, color: color),
        const SizedBox(width: 4),
        Text(label, style: const TextStyle(fontSize: 12)),
      ],
    );
  }

  Widget _buildChart() {
    if (_result == null || _result!.dataPoints.isEmpty) {
      return const Center(
        child: Text(
          'Not enough data for selected window size',
          style: TextStyle(color: Colors.grey),
        ),
      );
    }

    if (!_showPitch && !_showRoll && !_showYaw && !_showCombined) {
      return const Center(
        child: Text(
          'Select at least one line to display',
          style: TextStyle(color: Colors.grey),
        ),
      );
    }

    // Build line data
    final lineBars = <LineChartBarData>[];
    double maxY = 0;

    // Combined SD (purple)
    if (_showCombined) {
      final spots = _result!.dataPoints
          .map((p) => FlSpot(p.timestamp / 1000.0, p.combinedStdDeviation))
          .toList();
      for (final spot in spots) {
        if (spot.y > maxY) maxY = spot.y;
      }
      lineBars.add(_buildLineData(spots, Colors.purple));
    }

    // Pitch SD (blue)
    if (_showPitch) {
      final spots = _result!.dataPoints
          .map((p) => FlSpot(p.timestamp / 1000.0, p.pitchStdDeviation))
          .toList();
      for (final spot in spots) {
        if (spot.y > maxY) maxY = spot.y;
      }
      lineBars.add(_buildLineData(spots, Colors.blue));
    }

    // Roll SD (green)
    if (_showRoll) {
      final spots = _result!.dataPoints
          .map((p) => FlSpot(p.timestamp / 1000.0, p.rollStdDeviation))
          .toList();
      for (final spot in spots) {
        if (spot.y > maxY) maxY = spot.y;
      }
      lineBars.add(_buildLineData(spots, Colors.green));
    }

    // Yaw SD (orange)
    if (_showYaw) {
      final spots = _result!.dataPoints
          .map((p) => FlSpot(p.timestamp / 1000.0, p.yawStdDeviation))
          .toList();
      for (final spot in spots) {
        if (spot.y > maxY) maxY = spot.y;
      }
      lineBars.add(_buildLineData(spots, Colors.orange));
    }

    // Calculate time range
    final timeInSeconds = widget.samples.isEmpty
        ? <double>[]
        : widget.samples
              .map((s) => (s.timestamp - widget.samples.first.timestamp) / 1000.0)
              .toList();
    final maxX = timeInSeconds.isNotEmpty ? timeInSeconds.last : 1.0;

    // Auto-scale Y with padding, minimum 2.0
    maxY = (maxY * 1.2).clamp(2.0, double.infinity);

    return LineChart(
      LineChartData(
        lineBarsData: lineBars,
        extraLinesData: ExtraLinesData(
          verticalLines: _buildModeTransitionLines(timeInSeconds),
        ),
        minX: 0,
        maxX: maxX,
        minY: 0,
        maxY: maxY,
        borderData: FlBorderData(show: true),
        gridData: const FlGridData(show: true),
        titlesData: FlTitlesData(
          leftTitles: AxisTitles(
            axisNameWidget: const Text('Std Dev (°)'),
            sideTitles: SideTitles(
              showTitles: true,
              reservedSize: 40,
              getTitlesWidget: (value, meta) {
                return Text(
                  value.toStringAsFixed(1),
                  style: const TextStyle(fontSize: 10),
                );
              },
            ),
          ),
          bottomTitles: AxisTitles(
            axisNameWidget: const Text('Time (s)'),
            sideTitles: SideTitles(
              showTitles: true,
              reservedSize: 30,
              getTitlesWidget: (value, meta) {
                return Text(
                  value.toStringAsFixed(0),
                  style: const TextStyle(fontSize: 10),
                );
              },
            ),
          ),
          topTitles: const AxisTitles(
            sideTitles: SideTitles(showTitles: false),
          ),
          rightTitles: const AxisTitles(
            sideTitles: SideTitles(showTitles: false),
          ),
        ),
        lineTouchData: LineTouchData(
          enabled: true,
          touchTooltipData: LineTouchTooltipData(
            getTooltipItems: (List<LineBarSpot> spots) {
              return spots.map((spot) {
                String label = '';
                int expectedIndex = 0;
                if (_showCombined) {
                  if (spot.barIndex == expectedIndex) {
                    label = 'Combined';
                  }
                  expectedIndex++;
                }
                if (_showPitch) {
                  if (spot.barIndex == expectedIndex) {
                    label = 'Pitch';
                  }
                  expectedIndex++;
                }
                if (_showRoll) {
                  if (spot.barIndex == expectedIndex) {
                    label = 'Roll';
                  }
                  expectedIndex++;
                }
                if (_showYaw) {
                  if (spot.barIndex == expectedIndex) {
                    label = 'Yaw';
                  }
                }
                return LineTooltipItem(
                  '$label: ${spot.y.toStringAsFixed(2)}°\nTime: ${spot.x.toStringAsFixed(1)}s',
                  const TextStyle(
                    color: Colors.white,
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

  LineChartBarData _buildLineData(List<FlSpot> spots, Color color) {
    return LineChartBarData(
      spots: spots,
      isCurved: false,
      color: color,
      barWidth: 2,
      dotData: const FlDotData(show: false),
    );
  }

  List<VerticalLine> _buildModeTransitionLines(List<double> timeInSeconds) {
    if (widget.modeTransitionIndices.isEmpty || timeInSeconds.isEmpty) {
      return [];
    }

    final lines = <VerticalLine>[];
    for (final index in widget.modeTransitionIndices) {
      if (index >= 0 && index < timeInSeconds.length) {
        lines.add(
          VerticalLine(
            x: timeInSeconds[index],
            color: Colors.red,
            strokeWidth: 1,
            dashArray: [5, 5],
          ),
        );
      }
    }
    return lines;
  }
}
