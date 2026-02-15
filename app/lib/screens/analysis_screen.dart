import 'package:app/models/session/core/session.dart';
import 'package:app/models/session/segments/session_segment.dart';
import 'package:flutter/material.dart';
import '../widgets/analysis/save_dialog.dart';
import '../widgets/analysis/upload_handler.dart';
import '../widgets/analysis/session_navigator.dart';
import '../widgets/analysis/mode_analysis_view.dart';

class AnalysisScreen extends StatefulWidget {
  final Session session;
  final List<Session>? allSessions;
  final int? currentSessionIndex;

  const AnalysisScreen({
    super.key,
    required this.session,
    this.allSessions,
    this.currentSessionIndex,
  });

  @override
  State<AnalysisScreen> createState() => _AnalysisScreenState();
}

class _AnalysisScreenState extends State<AnalysisScreen>
    with TickerProviderStateMixin {
  late Session currentSession;
  late int currentIndex;
  TabController? _modeTabController;
  final AnalysisUploadHandler _uploadHandler = AnalysisUploadHandler();

  @override
  void initState() {
    super.initState();
    currentSession = widget.session;
    currentIndex = widget.currentSessionIndex ?? 0;
    _initializeAnalysis();
  }

  void _initializeAnalysis() {
    final modes = currentSession.segments;

    // Create tab controller if there are multiple mode segments
    // (could be from multiple unique modes or from repetitions)
    if (modes.length > 1) {
      _modeTabController?.dispose();
      _modeTabController = TabController(
        length: modes.length + 1, // +1 for "All" tab
        vsync: this,
        initialIndex: 0, // Start with "All" tab selected
      );
    } else {
      _modeTabController?.dispose();
      _modeTabController = null;
    }
  }

  void _navigateToSession(int newIndex) {
    if (widget.allSessions != null &&
        newIndex >= 0 &&
        newIndex < widget.allSessions!.length) {
      setState(() {
        currentIndex = newIndex;
        currentSession = widget.allSessions![newIndex];
        _initializeAnalysis();
      });
    }
  }

  @override
  void dispose() {
    _modeTabController?.dispose();
    super.dispose();
  }

  Future<void> _showSaveDialog() async {
    await SaveRecordingDialog.show(context, _uploadRecording);
  }

  Future<void> _uploadRecording(
    String personName,
    List<MapEntry<String, String>> metadataEntries,
  ) async {
    await _uploadHandler.uploadRecording(
      context: context,
      session: currentSession,
      personName: personName,
      metadataEntries: metadataEntries,
    );
  }

  @override
  Widget build(BuildContext context) {
    final modes = currentSession.segments;
    final exerciseName =
        currentSession.exercise?.name ?? currentSession.executedConfig.name;

    return Scaffold(
      appBar: SessionNavigator(
        allSessions: widget.allSessions,
        currentIndex: currentIndex,
        exerciseName: exerciseName,
        onSessionChanged: _navigateToSession,
        onSave: _showSaveDialog,
      ),
      body: modes.isEmpty
          ? const Center(child: Text('No data to analyze'))
          : modes.length > 1 && _modeTabController != null
          ? Column(
              children: [
                TabBar(
                  controller: _modeTabController,
                  isScrollable: true,
                  indicatorColor: Colors.indigo,
                  labelColor: Colors.indigo,
                  unselectedLabelColor: Colors.grey[600],
                  tabs: [
                    // "All" tab as first tab
                    Tab(
                      child: Container(
                        padding: const EdgeInsets.symmetric(horizontal: 8),
                        child: Row(
                          mainAxisSize: MainAxisSize.min,
                          children: [
                            Container(
                              width: 12,
                              height: 12,
                              decoration: const BoxDecoration(
                                color: Colors.indigo,
                                shape: BoxShape.circle,
                              ),
                            ),
                            const SizedBox(width: 8),
                            const Flexible(
                              child: Text(
                                'All',
                                overflow: TextOverflow.ellipsis,
                                style: TextStyle(fontSize: 12),
                              ),
                            ),
                          ],
                        ),
                      ),
                    ),
                    // Individual mode tabs
                    ...modes.asMap().entries.map(
                      (entry) => Tab(
                        child: Container(
                          padding: const EdgeInsets.symmetric(horizontal: 8),
                          child: Row(
                            mainAxisSize: MainAxisSize.min,
                            children: [
                              Container(
                                width: 12,
                                height: 12,
                                decoration: BoxDecoration(
                                  color: _getTabColor(
                                    entry.key + 1,
                                  ), // +1 to account for "All" tab
                                  shape: BoxShape.circle,
                                ),
                              ),
                              const SizedBox(width: 8),
                              Flexible(
                                child: Text(
                                  _getTabName(entry.value, entry.key),
                                  overflow: TextOverflow.ellipsis,
                                  style: const TextStyle(fontSize: 12),
                                ),
                              ),
                            ],
                          ),
                        ),
                      ),
                    ),
                  ],
                ),
                Expanded(
                  child: TabBarView(
                    controller: _modeTabController,
                    children: [
                      // "All" tab view - shows entire session with mode transitions
                      _buildAllModeView(),
                      // Individual mode tab views
                      ...modes.asMap().entries.map(
                        (entry) => ModeAnalysisView(
                          key: ValueKey(
                            'mode_${entry.key}_${currentSession.id}_$currentIndex',
                          ),
                          session: currentSession,
                          modeIndex: entry.key,
                        ),
                      ),
                    ],
                  ),
                ),
              ],
            )
          : ModeAnalysisView(
              key: ValueKey('single_mode_${currentSession.id}_$currentIndex'),
              session: currentSession,
              modeIndex: 0,
            ),
    );
  }

  Color _getTabColor(int index) {
    // Generate distinct colors for each tab
    final colors = [
      Colors.blue,
      Colors.green,
      Colors.orange,
      Colors.purple,
      Colors.teal,
      Colors.red,
      Colors.amber,
      Colors.pink,
    ];
    return colors[index % colors.length];
  }

  String _getTabName(SessionSegment segment, int index) {
    final durationMs = segment.duration;
    final durationSec = (durationMs / 1000).round();
    String baseName = '';

    // Create more descriptive names based on mode characteristics
    final config = segment.config;
    if (config.audioEnabled) {
      String audioInfo = 'AUDIO';

      // Extract deadzone value if available
      if (config.deadzoneConfig != null) {
        final thresholds = config.deadzoneConfig!.getEffectiveThresholds();
        // Use average of pitch and roll thresholds for display
        final avgDeadzone = (thresholds.$1 + thresholds.$2) / 2.0;
        if (avgDeadzone > 0) {
          audioInfo += ' (${avgDeadzone.toStringAsFixed(1)}°)';
        }
      }

      baseName = '$audioInfo ${durationSec}s';
    } else {
      baseName = 'SILENT ${durationSec}s';
    }

    return 'Mode ${index + 1}: $baseName';
  }

  /// Build the "All" mode view that shows the entire session with mode transitions
  Widget _buildAllModeView() {
    // Use ModeAnalysisView without a specific mode index to show all modes
    return ModeAnalysisView(
      key: ValueKey('all_mode_${currentSession.id}_$currentIndex'),
      session: currentSession,
      // No modeIndex means show all modes combined
    );
  }
}
