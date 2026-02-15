import 'package:flutter/material.dart';
import '../../models/session/core/session.dart';
import '../../models/session/segments/session_segment.dart';
import '../../utils/session_utils.dart';

class StatisticsCard extends StatelessWidget {
  final Session session;
  final SessionSegment? segment;
  final String title;

  const StatisticsCard({
    super.key,
    required this.session,
    this.segment,
    this.title = 'Statistics',
  });

  @override
  Widget build(BuildContext context) {
    if (session.orientation.isEmpty) {
      return Card(
        child: Padding(
          padding: const EdgeInsets.all(16.0),
          child: Column(
            crossAxisAlignment: CrossAxisAlignment.start,
            children: [
              Text(
                title,
                style: const TextStyle(
                  fontSize: 18,
                  fontWeight: FontWeight.bold,
                ),
              ),
              const SizedBox(height: 16),
              const Text('No data available'),
            ],
          ),
        ),
      );
    }

    // Calculate standard deviations using SessionUtils
    final pitchSD = SessionUtils.calculatePitchSD(session) ?? 0.0;
    final rollSD = SessionUtils.calculateRollSD(session) ?? 0.0;
    final yawSD = SessionUtils.calculateYawSD(session) ?? 0.0;
    final combinedSD = SessionUtils.calculateCombinedSD(session);

    // Calculate duration
    final duration = SessionUtils.calculateDuration(session);
    final durationSeconds = duration;

    // Get mode configuration details (if segment provided)
    final config = segment?.config;
    final audioEnabled = config?.audioEnabled ?? false;

    // Extract deadzone if available
    double? deadzonePitch;
    double? deadzoneRoll;
    if (config?.deadzoneConfig != null) {
      final thresholds = config!.deadzoneConfig!.getEffectiveThresholds();
      deadzonePitch = thresholds.$1;
      deadzoneRoll = thresholds.$2;
    }

    return Card(
      child: Padding(
        padding: const EdgeInsets.all(16.0),
        child: Column(
          crossAxisAlignment: CrossAxisAlignment.start,
          children: [
            Row(
              mainAxisAlignment: MainAxisAlignment.spaceBetween,
              children: [
                Text(
                  title,
                  style: const TextStyle(
                    fontSize: 18,
                    fontWeight: FontWeight.bold,
                  ),
                ),
                Container(
                  padding: const EdgeInsets.symmetric(
                    horizontal: 8,
                    vertical: 4,
                  ),
                  decoration: BoxDecoration(
                    color: audioEnabled
                        ? Colors.blue.shade50
                        : Colors.grey.shade100,
                    borderRadius: BorderRadius.circular(12),
                  ),
                  child: Text(
                    audioEnabled ? 'AUDIO' : 'SILENT',
                    style: TextStyle(
                      fontSize: 11,
                      fontWeight: FontWeight.w500,
                      color: audioEnabled ? Colors.blue : Colors.grey,
                    ),
                  ),
                ),
              ],
            ),
            const SizedBox(height: 16),

            // Exercise name (if available)
            if (session.exercise != null) ...[
              _buildStatRow(
                icon: Icons.fitness_center,
                label: 'Exercise',
                value: session.exercise!.name,
              ),
              const SizedBox(height: 8),
            ],

            // Stance (from session or exercise)
            if (_getStanceDisplay() != null) ...[
              _buildStatRow(
                icon: Icons.accessibility_new,
                label: 'Stance',
                value: _getStanceDisplay()!,
              ),
              const SizedBox(height: 8),
            ],

            // Duration
            _buildStatRow(
              icon: Icons.timer_outlined,
              label: 'Duration',
              value: '${durationSeconds.toStringAsFixed(1)}s',
            ),
            const SizedBox(height: 8),

            // Sample count
            _buildStatRow(
              icon: Icons.data_usage,
              label: 'Samples',
              value: session.orientation.length.toString(),
            ),
            const SizedBox(height: 8),

            // Standard deviations
            _buildStatRow(
              icon: Icons.insights,
              label: 'Pitch SD',
              value: '${pitchSD.toStringAsFixed(3)}°',
              valueColor: _getColorForSD(pitchSD),
            ),
            const SizedBox(height: 8),

            _buildStatRow(
              icon: Icons.insights,
              label: 'Roll SD',
              value: '${rollSD.toStringAsFixed(3)}°',
              valueColor: _getColorForSD(rollSD),
            ),
            const SizedBox(height: 8),

            _buildStatRow(
              icon: Icons.insights,
              label: 'Yaw SD',
              value: '${yawSD.toStringAsFixed(3)}°',
              valueColor: _getColorForSD(yawSD),
            ),
            const SizedBox(height: 8),

            _buildStatRow(
              icon: Icons.analytics,
              label: 'Combined SD',
              value: '${combinedSD.toStringAsFixed(3)}°',
              valueColor: _getColorForSD(combinedSD),
            ),

            // Deadzone info if available
            if (deadzonePitch != null || deadzoneRoll != null) ...[
              const SizedBox(height: 12),
              const Divider(),
              const SizedBox(height: 12),

              if (deadzonePitch != null)
                _buildStatRow(
                  icon: Icons.tune,
                  label: 'Deadzone Pitch',
                  value: '${deadzonePitch.toStringAsFixed(1)}°',
                ),
              if (deadzonePitch != null && deadzoneRoll != null)
                const SizedBox(height: 8),
              if (deadzoneRoll != null)
                _buildStatRow(
                  icon: Icons.tune,
                  label: 'Deadzone Roll',
                  value: '${deadzoneRoll.toStringAsFixed(1)}°',
                ),
            ],

            // Audio configuration
            if (audioEnabled) ...[
              const SizedBox(height: 12),
              const Divider(),
              const SizedBox(height: 12),

              if (config != null && config.audioGain != 1.0) ...[
                const SizedBox(height: 8),
                _buildStatRow(
                  icon: Icons.speed,
                  label: 'Audio Gain',
                  value: config.audioGain.toStringAsFixed(1),
                ),
              ],
            ],
          ],
        ),
      ),
    );
  }

  Widget _buildStatRow({
    required IconData icon,
    required String label,
    required String value,
    Color? valueColor,
  }) {
    return Row(
      children: [
        Icon(icon, size: 16, color: Colors.grey),
        const SizedBox(width: 8),
        Expanded(
          child: Text(
            label,
            style: const TextStyle(fontSize: 14, color: Colors.grey),
          ),
        ),
        Text(
          value,
          style: TextStyle(
            fontSize: 14,
            fontWeight: FontWeight.w500,
            color: valueColor ?? Colors.black87,
          ),
        ),
      ],
    );
  }

  Color _getColorForSD(double sd) {
    if (sd < 2.0) return Colors.green;
    if (sd < 4.0) return Colors.orange;
    return Colors.red;
  }

  String? _getStanceDisplay() {
    // Try session stance first, then exercise stance
    final stance = session.stance ?? session.exercise?.stance;
    return stance?.displayName;
  }
}
