import 'package:app/models/session/core/session.dart';
import 'package:app/models/session/core/orientation_sample.dart' as orientation;
import 'package:app/models/session/core/home_position_sample.dart';
import 'package:app/models/session/core/device_info.dart';
import 'package:app/models/exercise_config.dart';
import 'package:app/models/session/segments/session_segment.dart';
import 'package:flutter/material.dart';
import '../../services/analysis_service.dart';
import 'statistics_card.dart';
import 'scatter_plot.dart';
import 'yaw_timeline_widget.dart';
import 'combined_orientation_graph.dart';
import 'deadzone_history_fl_chart.dart';
import 'home_position_history_graph.dart';
import 'home_movement_history_graph.dart';
import 'sliding_window_sd_graph.dart';
import 'slot_sd_analysis_widget.dart';

class ModeAnalysisView extends StatelessWidget {
  /// The session to analyze
  final Session session;

  /// Optional: specific mode index to analyze (null = analyze all modes)
  final int? modeIndex;

  /// Optional: custom display name for the mode
  final String? modeName;

  const ModeAnalysisView({
    super.key,
    required this.session,
    this.modeIndex,
    this.modeName,
  });

  @override
  Widget build(BuildContext context) {
    // Determine if this is "All" mode or individual mode
    final isAllMode = modeIndex == null;

    // Get the specific mode segment if analyzing individual mode
    final SessionSegment? segment =
        !isAllMode && session.segments.length > modeIndex!
        ? session.segments[modeIndex!]
        : null;

    // Extract display properties
    final displayName =
        modeName ?? (isAllMode ? 'All Modes' : 'Mode ${modeIndex! + 1}');

    // Get samples and time boundaries
    final samples = isAllMode
        ? session.orientation
        : (segment?.absoluteOrientationSamples ?? []);

    final startTime = isAllMode
        ? (session.orientation.isNotEmpty ? session.orientation.first.timestamp : 0)
        : (segment?.startTime ?? 0);

    final endTime = isAllMode
        ? (session.orientation.isNotEmpty ? session.orientation.last.timestamp : 0)
        : (segment?.endTime ?? 0);

    final duration = Duration(milliseconds: endTime - startTime);

    // Get mode configuration
    final modeConfig = segment?.config;
    final audioConfig = modeConfig?.audioConfig ?? AudioConfig.defaults();

    // Create session for analysis
    final analysisSession = Session(
      recordingStartTime: DateTime.now(),
      recordingEndTime: DateTime.now().add(duration),
      actualDurationMs: duration.inMilliseconds,
      executedConfig: ExerciseConfig(
        name: displayName,
        segments: isAllMode
            ? session.executedConfig.segments
            : [
                modeConfig ??
                    ExerciseSegment(
                      audioConfig: audioConfig,
                      maxDurationMs: duration.inMilliseconds,
                    ),
              ],
      ),
      homePosition: orientation.Orientation(pitch: 0, roll: 0, yaw: 0),
      deviceInfo: const DeviceInfo(
        firmwareVersion: '1.0.0',
        hardwareVersion: '1.0.0',
      ),
      exercise: session.exercise,
      stance: session.stance,
      orientation: samples,
      deadzone: isAllMode
          ? session.deadzone
          : (segment?.absoluteDeadzoneSamples ?? []),
      homePositionHistory: isAllMode
          ? session.homePositionHistory
          : (segment?.absoluteHomePositionSamples ?? []),
      modeTransitions: isAllMode ? session.modeTransitions : [],
    );

    // Calculate mode transition indices for separator lines
    // Only show separators for "All" mode
    final showSeparators = isAllMode && session.modeTransitions.isNotEmpty;
    final transitionIndices = showSeparators
        ? session.modeTransitions.map((t) => t.sampleIndex).toList()
        : <int>[];

    // Analyze with appropriate session context
    // For "All" mode: analyze complete session data (already contains all samples)
    // For individual modes: analyze segment-specific data (contains only segment samples)
    final analysis = AnalysisService.analyzeRecordedSession(analysisSession);

    return SingleChildScrollView(
      padding: const EdgeInsets.all(16),
      child: Column(
        crossAxisAlignment: CrossAxisAlignment.stretch,
        children: [
          // Show statistics card for individual modes
          if (!isAllMode && segment != null)
            StatisticsCard(
              session: analysisSession,
              segment: segment,
              title: displayName,
            )
          else
            // For "All" mode, show basic info card
            Card(
              child: Padding(
                padding: const EdgeInsets.all(16),
                child: Column(
                  crossAxisAlignment: CrossAxisAlignment.start,
                  children: [
                    Text(
                      displayName,
                      style: Theme.of(context).textTheme.headlineSmall,
                    ),
                    const SizedBox(height: 8),
                    Text('Duration: ${duration.inSeconds}s'),
                    Text('Total Samples: ${samples.length}'),
                    if (session.modeTransitions.isNotEmpty)
                      Text(
                        'Mode Transitions: ${session.modeTransitions.length}',
                      ),
                  ],
                ),
              ),
            ),
          const SizedBox(height: 16),
          AnalysisScatterPlot(
            analysis: analysis,
            modeTransitionIndices: transitionIndices,
          ),
          const SizedBox(height: 16),
          YawTimelineWidget(
            analysis: analysis,
          ),
          const SizedBox(height: 16),
          SlidingWindowSdGraph(
            samples: samples,
            modeTransitionIndices: transitionIndices,
          ),
          const SizedBox(height: 16),
          CombinedOrientationGraph(
            analysis: analysis,
            modeTransitionIndices: transitionIndices,
          ),

          // Show deadzone history section
          const SizedBox(height: 16),
          Card(
            child: Padding(
              padding: const EdgeInsets.all(16),
              child: Column(
                crossAxisAlignment: CrossAxisAlignment.start,
                children: [
                  Row(
                    children: [
                      Text(
                        'Deadzone History',
                        style: Theme.of(context).textTheme.titleMedium
                            ?.copyWith(fontWeight: FontWeight.bold),
                      ),
                      const SizedBox(width: 8),
                      if (session.deadzone.isNotEmpty)
                        Container(
                          padding: const EdgeInsets.symmetric(
                            horizontal: 8,
                            vertical: 2,
                          ),
                          decoration: BoxDecoration(
                            color: Colors.green.shade100,
                            borderRadius: BorderRadius.circular(12),
                            border: Border.all(color: Colors.green.shade300),
                          ),
                          child: Text(
                            '${session.deadzone.length} points',
                            style: TextStyle(
                              fontSize: 11,
                              color: Colors.green.shade700,
                              fontWeight: FontWeight.w500,
                            ),
                          ),
                        )
                      else
                        Container(
                          padding: const EdgeInsets.symmetric(
                            horizontal: 8,
                            vertical: 2,
                          ),
                          decoration: BoxDecoration(
                            color: Colors.orange.shade100,
                            borderRadius: BorderRadius.circular(12),
                            border: Border.all(color: Colors.orange.shade300),
                          ),
                          child: Text(
                            'No Data',
                            style: TextStyle(
                              fontSize: 11,
                              color: Colors.orange.shade700,
                              fontWeight: FontWeight.w500,
                            ),
                          ),
                        ),
                    ],
                  ),
                  const SizedBox(height: 8),
                  if (session.deadzone.isNotEmpty) ...[
                    Text(
                      'Shows how deadzone size and standard deviation changed over time during auto-deadzone mode',
                      style: Theme.of(
                        context,
                      ).textTheme.bodySmall?.copyWith(color: Colors.grey[600]),
                    ),
                    const SizedBox(height: 16),
                    DeadZoneHistoryWidget(
                      historyData: session.deadzone,
                      displayStartTime: startTime,
                      displayEndTime: endTime,
                      height: 250,
                      modeTransitionTimestamps: showSeparators
                          ? session.modeTransitions
                                .map((t) => t.timestamp)
                                .toList()
                          : [],
                    ),
                  ] else
                    Container(
                      height: 100,
                      alignment: Alignment.center,
                      decoration: BoxDecoration(
                        color: Colors.grey.shade50,
                        borderRadius: BorderRadius.circular(8),
                        border: Border.all(color: Colors.grey.shade200),
                      ),
                      child: Column(
                        mainAxisAlignment: MainAxisAlignment.center,
                        children: [
                          Icon(Icons.tune, size: 36, color: Colors.grey[400]),
                          const SizedBox(height: 8),
                          Text(
                            'No deadzone history available',
                            style: TextStyle(
                              color: Colors.grey[600],
                              fontSize: 14,
                            ),
                          ),
                        ],
                      ),
                    ),
                ],
              ),
            ),
          ),

          // Show home position history section
          const SizedBox(height: 16),
          Card(
            child: Padding(
              padding: const EdgeInsets.all(16),
              child: Column(
                crossAxisAlignment: CrossAxisAlignment.start,
                children: [
                  Row(
                    children: [
                      Text(
                        'Home Position History',
                        style: Theme.of(context).textTheme.titleMedium
                            ?.copyWith(fontWeight: FontWeight.bold),
                      ),
                      const SizedBox(width: 8),
                      if (session.homePositionHistory.isNotEmpty)
                        Container(
                          padding: const EdgeInsets.symmetric(
                            horizontal: 8,
                            vertical: 2,
                          ),
                          decoration: BoxDecoration(
                            color: Colors.blue.shade100,
                            borderRadius: BorderRadius.circular(12),
                            border: Border.all(color: Colors.blue.shade300),
                          ),
                          child: Text(
                            '${session.homePositionHistory.length} points',
                            style: TextStyle(
                              fontSize: 11,
                              color: Colors.blue.shade700,
                              fontWeight: FontWeight.w500,
                            ),
                          ),
                        )
                      else
                        Container(
                          padding: const EdgeInsets.symmetric(
                            horizontal: 8,
                            vertical: 2,
                          ),
                          decoration: BoxDecoration(
                            color: Colors.grey.shade100,
                            borderRadius: BorderRadius.circular(12),
                            border: Border.all(color: Colors.grey.shade300),
                          ),
                          child: Text(
                            'No data',
                            style: TextStyle(
                              fontSize: 11,
                              color: Colors.grey.shade700,
                              fontWeight: FontWeight.w500,
                            ),
                          ),
                        ),
                    ],
                  ),
                  const SizedBox(height: 12),
                  if (session.homePositionHistory.isNotEmpty) ...[
                    // Legend
                    Row(
                      mainAxisAlignment: MainAxisAlignment.center,
                      children: [
                        _buildLegendItem('Pitch', Colors.blue),
                        const SizedBox(width: 24),
                        _buildLegendItem('Roll', Colors.green),
                        const SizedBox(width: 24),
                        _buildLegendItem('Yaw', Colors.orange),
                      ],
                    ),
                    const SizedBox(height: 12),
                    HomePositionHistoryGraph(
                      homePositionHistory: session.homePositionHistory,
                      displayStartTime: startTime,
                      displayEndTime: endTime,
                      height: 250,
                      modeTransitionTimestamps: showSeparators
                          ? session.modeTransitions
                                .map((t) => t.timestamp)
                                .toList()
                          : [],
                    ),
                  ] else
                    Container(
                      height: 150,
                      alignment: Alignment.center,
                      decoration: BoxDecoration(
                        color: Colors.grey.shade50,
                        borderRadius: BorderRadius.circular(8),
                        border: Border.all(color: Colors.grey.shade200),
                      ),
                      child: Column(
                        mainAxisAlignment: MainAxisAlignment.center,
                        children: [
                          Icon(Icons.home, size: 48, color: Colors.grey[400]),
                          const SizedBox(height: 8),
                          Text(
                            'No home position history available',
                            style: TextStyle(
                              color: Colors.grey[600],
                              fontSize: 14,
                            ),
                          ),
                        ],
                      ),
                    ),
                ],
              ),
            ),
          ),

          // Show home movement section (only if movement data exists)
          if (_hasMovementData(session.homePositionHistory)) ...[
            const SizedBox(height: 16),
            Card(
              child: Padding(
                padding: const EdgeInsets.all(16),
                child: Column(
                  crossAxisAlignment: CrossAxisAlignment.start,
                  children: [
                    Row(
                      children: [
                        Text(
                          'Home Movement',
                          style: Theme.of(context).textTheme.titleMedium
                              ?.copyWith(fontWeight: FontWeight.bold),
                        ),
                        const SizedBox(width: 8),
                        Container(
                          padding: const EdgeInsets.symmetric(
                            horizontal: 8,
                            vertical: 2,
                          ),
                          decoration: BoxDecoration(
                            color: Colors.purple.shade100,
                            borderRadius: BorderRadius.circular(12),
                            border: Border.all(color: Colors.purple.shade300),
                          ),
                          child: Text(
                            'Active',
                            style: TextStyle(
                              fontSize: 11,
                              color: Colors.purple.shade700,
                              fontWeight: FontWeight.w500,
                            ),
                          ),
                        ),
                      ],
                    ),
                    const SizedBox(height: 8),
                    Text(
                      'Moving target offsets applied during the exercise',
                      style: Theme.of(context)
                          .textTheme
                          .bodySmall
                          ?.copyWith(color: Colors.grey[600]),
                    ),
                    const SizedBox(height: 12),
                    // Legend
                    Row(
                      mainAxisAlignment: MainAxisAlignment.center,
                      children: [
                        _buildLegendItem('Pitch', Colors.purple),
                        const SizedBox(width: 24),
                        _buildLegendItem('Roll', Colors.teal),
                        const SizedBox(width: 24),
                        _buildLegendItem('Yaw', Colors.amber),
                      ],
                    ),
                    const SizedBox(height: 12),
                    HomeMovementHistoryGraph(
                      homePositionHistory: session.homePositionHistory,
                      displayStartTime: startTime,
                      displayEndTime: endTime,
                      height: 250,
                      modeTransitionTimestamps: showSeparators
                          ? session.modeTransitions
                                .map((t) => t.timestamp)
                                .toList()
                          : [],
                    ),
                  ],
                ),
              ),
            ),
          ],

          // Slot-based SD analysis
          const SizedBox(height: 16),
          SlotSdAnalysisWidget(
            samples: samples,
            sessionStartTime: startTime,
            sessionEndTime: endTime,
          ),
        ],
      ),
    );
  }

  /// Check if any sample has non-zero movement data
  bool _hasMovementData(
    List<HomePositionSample> homePositionHistory,
  ) {
    for (final sample in homePositionHistory) {
      if (sample.movePitchOffset != 0.0 ||
          sample.moveRollOffset != 0.0 ||
          sample.moveYawOffset != 0.0) {
        return true;
      }
    }
    return false;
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
