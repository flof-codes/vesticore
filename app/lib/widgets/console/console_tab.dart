import 'package:flutter/material.dart';
import '../../models/console_message.dart';
import '../../models/session/core/orientation_sample.dart';
import '../../models/session/core/session.dart';
import '../../screens/analysis_screen.dart';
import '../../services/streaming/device_streams.dart';
import '../../services/exercise_manager.dart';
import 'live_tracking_widget.dart';
import 'command_input.dart';
import '../../services/debug_service.dart';

class ConsoleTab extends StatefulWidget {
  final List<ConsoleDisplayMessage> messages;
  final ScrollController scrollController;
  final bool isLiveTracking;
  final List<OrientationSample> liveOrientationData;
  final Map<String, String> messageToSessionMap;
  final Map<String, Session> recordingSessions;
  final List<Session> sessionsInOrder;
  final TextEditingController commandController;
  final VoidCallback onSendCommand;
  final DeviceStreams deviceStreams;
  final ExerciseManager exerciseManager;
  final VoidCallback? onShowFullscreen;

  const ConsoleTab({
    super.key,
    required this.messages,
    required this.scrollController,
    required this.isLiveTracking,
    required this.liveOrientationData,
    required this.messageToSessionMap,
    required this.recordingSessions,
    required this.sessionsInOrder,
    required this.commandController,
    required this.onSendCommand,
    required this.deviceStreams,
    required this.exerciseManager,
    this.onShowFullscreen,
  });

  @override
  State<ConsoleTab> createState() => _ConsoleTabState();
}

enum LiveStreamType { orientation, homePosition, deadzone }

class LiveDataEntry {
  final LiveStreamType type;
  final String data;
  final DateTime timestamp;

  LiveDataEntry({
    required this.type,
    required this.data,
    required this.timestamp,
  });
}

class _ConsoleTabState extends State<ConsoleTab> {
  bool _showLiveDataStream = false;
  final List<LiveDataEntry> _liveDataEntries = [];
  final ScrollController _liveDataScrollController = ScrollController();

  // Stream filter checkboxes
  bool _showOrientationStream = true;
  bool _showHomePositionStream = true;
  bool _showDeadzoneStream = true;

  @override
  void dispose() {
    _liveDataScrollController.dispose();
    super.dispose();
  }

  @override
  Widget build(BuildContext context) {
    return Column(
      mainAxisSize: MainAxisSize.min,
      children: [
        // Status indicators
        _buildStatusIndicators(),

        // Live data stream checkbox
        _buildLiveDataCheckbox(),

        // Live tracking graph (only show if split view is not active)
        if (widget.isLiveTracking &&
            widget.liveOrientationData.isNotEmpty &&
            !_showLiveDataStream)
          _buildLiveTrackingWithFullscreenButton(),

        // Split view or regular message display
        if (_showLiveDataStream)
          _buildSplitView()
        else
          _buildRegularMessageView(),

        // Command input
        CommandInput(
          controller: widget.commandController,
          onSubmitted: widget.onSendCommand,
          onPressed: widget.onSendCommand,
        ),
      ],
    );
  }

  Widget _buildRecordingCompleteMessage(
    BuildContext context,
    int index,
    ConsoleDisplayMessage message,
  ) {
    return Padding(
      padding: const EdgeInsets.symmetric(vertical: 4.0),
      child: Row(
        children: [
          Expanded(
            child: Text(
              message.formattedContent,
              style: TextStyle(
                fontFamily: 'monospace',
                fontSize: 12,
                color: Colors.blue.shade700,
                height: 1.2,
              ),
            ),
          ),
          const SizedBox(width: 8),
          ElevatedButton.icon(
            onPressed: () {
              debugService.debug('View Analysis button clicked for message at index: $index', category: DebugService.session);
              debugService.debug('Message: ${message.formattedContent}', category: DebugService.session);
              debugService.debug('Message ID: ${message.id}', category: DebugService.session);

              final sessionId = widget.messageToSessionMap[message.id];
              debugService.debug('Session ID from map: $sessionId', category: DebugService.session);
              debugService.debug('messageToSessionMap contents: ${widget.messageToSessionMap}', category: DebugService.session);

              final session = sessionId != null
                  ? widget.recordingSessions[sessionId]
                  : null;
              debugService.debug('Found session: ${session != null}', category: DebugService.session);
              debugService.debug('recordingSessions keys: ${widget.recordingSessions.keys.toList()}', category: DebugService.session);

              if (session != null) {
                final sessionIndex = widget.sessionsInOrder.indexOf(session);
                Navigator.push(
                  context,
                  MaterialPageRoute(
                    builder: (context) => AnalysisScreen(
                      session: session,
                      allSessions: widget.sessionsInOrder,
                      currentSessionIndex: sessionIndex >= 0 ? sessionIndex : 0,
                    ),
                  ),
                );
              } else {
                debugService.error('Session is null, cannot navigate to AnalysisScreen', category: DebugService.session);
              }
            },
            icon: const Icon(Icons.analytics, size: 16),
            label: const Text('View Analysis'),
            style: ElevatedButton.styleFrom(
              backgroundColor: Colors.indigo,
              foregroundColor: Colors.white,
              padding: const EdgeInsets.symmetric(horizontal: 12, vertical: 6),
              textStyle: const TextStyle(fontSize: 12),
            ),
          ),
        ],
      ),
    );
  }

  Color _getMessageColor(String message) {
    if (message.contains('[DEVICE]')) {
      return Colors.green.shade700;
    } else if (message.contains('[SYSTEM]')) {
      return Colors.blue.shade700;
    } else if (message.contains('[ERROR]')) {
      return Colors.red.shade700;
    }
    return Colors.black87;
  }

  Widget _buildStatusIndicators() {
    final isExerciseActive = widget.deviceStreams.isExerciseActive;

    if (!isExerciseActive) {
      return const SizedBox.shrink();
    }

    return Container(
      padding: const EdgeInsets.symmetric(horizontal: 16, vertical: 8),
      child: Row(
        children: [
          _buildStatusChip(
            label: 'Exercise Active',
            color: Colors.blue,
            icon: Icons.directions_run,
          ),
        ],
      ),
    );
  }

  Widget _buildStatusChip({
    required String label,
    required Color color,
    required IconData icon,
  }) {
    return Container(
      padding: const EdgeInsets.symmetric(horizontal: 12, vertical: 6),
      decoration: BoxDecoration(
        color: color.withValues(alpha: 0.1),
        borderRadius: BorderRadius.circular(16),
        border: Border.all(color: color.withValues(alpha: 0.3)),
      ),
      child: Row(
        mainAxisSize: MainAxisSize.min,
        children: [
          Icon(icon, size: 16, color: color),
          const SizedBox(width: 6),
          Text(
            label,
            style: TextStyle(
              fontSize: 12,
              fontWeight: FontWeight.w500,
              color: color,
            ),
          ),
        ],
      ),
    );
  }

  Widget _buildLiveDataCheckbox() {
    // Only show checkbox when live tracking is active
    if (!widget.deviceStreams.isExerciseActive) {
      return const SizedBox.shrink();
    }

    return Container(
      padding: const EdgeInsets.symmetric(horizontal: 16, vertical: 8),
      child: Row(
        children: [
          Checkbox(
            value: _showLiveDataStream,
            onChanged: (value) {
              setState(() {
                _showLiveDataStream = value ?? false;
                if (_showLiveDataStream) {
                  _startLiveDataCollection();
                } else {
                  _liveDataEntries.clear();
                }
              });
            },
          ),
          const SizedBox(width: 8),
          const Text('Show Live Data Stream', style: TextStyle(fontSize: 14)),
          const Spacer(),
          if (_showLiveDataStream) ...[
            IconButton(
              icon: const Icon(Icons.clear),
              tooltip: 'Clear Data',
              onPressed: () {
                setState(() {
                  _liveDataEntries.clear();
                });
              },
            ),
            IconButton(
              icon: const Icon(Icons.close),
              tooltip: 'Close Split View',
              onPressed: () {
                setState(() {
                  _showLiveDataStream = false;
                  _liveDataEntries.clear();
                });
              },
            ),
          ],
        ],
      ),
    );
  }

  Widget _buildSplitView() {
    return Expanded(
      child: Row(
        children: [
          // Console messages section (left side)
          Expanded(flex: 1, child: _buildRegularMessageView()),
          const SizedBox(width: 8),
          // Live data stream section (right side)
          Expanded(
            flex: 1,
            child: Container(
              decoration: BoxDecoration(
                border: Border.all(color: Colors.grey.shade300),
                borderRadius: BorderRadius.circular(4),
              ),
              child: Column(
                children: [
                  Container(
                    padding: const EdgeInsets.symmetric(
                      horizontal: 12,
                      vertical: 6,
                    ),
                    decoration: BoxDecoration(
                      color: Colors.green.shade50,
                      borderRadius: const BorderRadius.only(
                        topLeft: Radius.circular(4),
                        topRight: Radius.circular(4),
                      ),
                    ),
                    child: Row(
                      children: [
                        Icon(
                          Icons.sensors,
                          size: 16,
                          color: Colors.green.shade700,
                        ),
                        const SizedBox(width: 6),
                        Text(
                          'Live Data Stream (${_getFilteredEntries().length} samples)',
                          style: TextStyle(
                            fontSize: 12,
                            fontWeight: FontWeight.w500,
                            color: Colors.green.shade700,
                          ),
                        ),
                        const Spacer(),
                        _buildStreamFilters(),
                      ],
                    ),
                  ),
                  Expanded(
                    child: ListView.builder(
                      controller: _liveDataScrollController,
                      itemCount: _getFilteredEntries().length,
                      itemBuilder: (context, index) {
                        final entry = _getFilteredEntries()[index];
                        return Padding(
                          padding: const EdgeInsets.symmetric(
                            vertical: 1.0,
                            horizontal: 8.0,
                          ),
                          child: SelectableText(
                            entry.data,
                            style: TextStyle(
                              fontFamily: 'monospace',
                              fontSize: 11,
                              color: _getStreamColor(entry.type),
                              height: 1.1,
                            ),
                          ),
                        );
                      },
                    ),
                  ),
                ],
              ),
            ),
          ),
        ],
      ),
    );
  }

  Widget _buildRegularMessageView() {
    return Expanded(
      child: ListView.builder(
        controller: widget.scrollController,
        itemCount: widget.messages.length,
        itemBuilder: (context, index) {
          final message = widget.messages[index];

          // Check if this is a recording complete message
          if (message.content.contains('Recording complete!') &&
              message.content.contains('samples collected')) {
            return _buildRecordingCompleteMessage(context, index, message);
          }

          // Regular message
          return Padding(
            padding: const EdgeInsets.symmetric(vertical: 2.0),
            child: SelectableText(
              message.formattedContent,
              style: TextStyle(
                fontFamily: 'monospace',
                fontSize: 12,
                color: _getMessageColor(message.content),
                height: 1.2,
              ),
            ),
          );
        },
      ),
    );
  }

  void _startLiveDataCollection() {
    // Subscribe to orientation data stream
    widget.deviceStreams.liveOrientationStream.listen((sample) {
      if (_showLiveDataStream && mounted) {
        final timestamp = DateTime.now();
        final timeStr = timestamp.toString().substring(11, 19);
        final dataLine =
            '$timeStr [ORIENTATION] Pitch: ${sample.pitch.toStringAsFixed(2)}°, '
            'Roll: ${sample.roll.toStringAsFixed(2)}°, '
            'Yaw: ${sample.yaw.toStringAsFixed(2)}°';

        _addLiveDataEntry(
          LiveDataEntry(
            type: LiveStreamType.orientation,
            data: dataLine,
            timestamp: timestamp,
          ),
        );
      }
    });

    // Subscribe to home position data stream
    widget.deviceStreams.liveHomePositionStream.listen((sample) {
      if (_showLiveDataStream && mounted) {
        final timestamp = DateTime.now();
        final timeStr = timestamp.toString().substring(11, 19);
        final dataLine =
            '$timeStr [HOME_POS] Pitch: ${sample.pitchOffset.toStringAsFixed(2)}°, '
            'Roll: ${sample.rollOffset.toStringAsFixed(2)}°, '
            'Yaw: ${sample.yawOffset.toStringAsFixed(2)}°';

        _addLiveDataEntry(
          LiveDataEntry(
            type: LiveStreamType.homePosition,
            data: dataLine,
            timestamp: timestamp,
          ),
        );
      }
    });

    // Subscribe to deadzone data stream
    widget.deviceStreams.liveDeadzoneStream.listen((sample) {
      if (_showLiveDataStream && mounted) {
        final timestamp = DateTime.now();
        final timeStr = timestamp.toString().substring(11, 19);
        final dataLine =
            '$timeStr [DEADZONE] Pitch: ${sample.pitchThreshold.toStringAsFixed(2)}°, '
            'Roll: ${sample.rollThreshold.toStringAsFixed(2)}°';

        _addLiveDataEntry(
          LiveDataEntry(
            type: LiveStreamType.deadzone,
            data: dataLine,
            timestamp: timestamp,
          ),
        );
      }
    });
  }

  void _addLiveDataEntry(LiveDataEntry entry) {
    setState(() {
      _liveDataEntries.add(entry);
      // Limit to 500 entries to prevent memory issues
      if (_liveDataEntries.length > 500) {
        _liveDataEntries.removeAt(0);
      }
    });

    // Auto-scroll to bottom
    WidgetsBinding.instance.addPostFrameCallback((_) {
      if (_liveDataScrollController.hasClients) {
        _liveDataScrollController.animateTo(
          _liveDataScrollController.position.maxScrollExtent,
          duration: const Duration(milliseconds: 100),
          curve: Curves.easeOut,
        );
      }
    });
  }

  List<LiveDataEntry> _getFilteredEntries() {
    return _liveDataEntries.where((entry) {
      switch (entry.type) {
        case LiveStreamType.orientation:
          return _showOrientationStream;
        case LiveStreamType.homePosition:
          return _showHomePositionStream;
        case LiveStreamType.deadzone:
          return _showDeadzoneStream;
      }
    }).toList();
  }

  Color _getStreamColor(LiveStreamType type) {
    switch (type) {
      case LiveStreamType.orientation:
        return Colors.blue.shade600; // Blue for orientation
      case LiveStreamType.homePosition:
        return Colors.orange.shade600; // Orange for home position
      case LiveStreamType.deadzone:
        return Colors.purple.shade600; // Purple for deadzone
    }
  }

  Widget _buildStreamFilters() {
    return Row(
      mainAxisSize: MainAxisSize.min,
      children: [
        _buildStreamFilterChip(
          label: 'Orient',
          color: Colors.blue.shade600,
          isSelected: _showOrientationStream,
          onChanged: (value) {
            setState(() {
              _showOrientationStream = value;
            });
          },
        ),
        const SizedBox(width: 4),
        _buildStreamFilterChip(
          label: 'Home',
          color: Colors.orange.shade600,
          isSelected: _showHomePositionStream,
          onChanged: (value) {
            setState(() {
              _showHomePositionStream = value;
            });
          },
        ),
        const SizedBox(width: 4),
        _buildStreamFilterChip(
          label: 'Dead',
          color: Colors.purple.shade600,
          isSelected: _showDeadzoneStream,
          onChanged: (value) {
            setState(() {
              _showDeadzoneStream = value;
            });
          },
        ),
      ],
    );
  }

  Widget _buildStreamFilterChip({
    required String label,
    required Color color,
    required bool isSelected,
    required Function(bool) onChanged,
  }) {
    return InkWell(
      onTap: () => onChanged(!isSelected),
      borderRadius: BorderRadius.circular(12),
      child: Container(
        padding: const EdgeInsets.symmetric(horizontal: 8, vertical: 4),
        decoration: BoxDecoration(
          color: isSelected ? color.withValues(alpha: 0.2) : Colors.transparent,
          borderRadius: BorderRadius.circular(12),
          border: Border.all(
            color: color.withValues(alpha: isSelected ? 0.5 : 0.3),
            width: 1,
          ),
        ),
        child: Row(
          mainAxisSize: MainAxisSize.min,
          children: [
            Container(
              width: 8,
              height: 8,
              decoration: BoxDecoration(
                color: isSelected ? color : color.withValues(alpha: 0.3),
                shape: BoxShape.circle,
              ),
            ),
            const SizedBox(width: 4),
            Text(
              label,
              style: TextStyle(
                fontSize: 10,
                fontWeight: FontWeight.w500,
                color: isSelected ? color : color.withValues(alpha: 0.7),
              ),
            ),
          ],
        ),
      ),
    );
  }

  Widget _buildLiveTrackingWithFullscreenButton() {
    return Stack(
      children: [
        LiveTrackingWidget(data: widget.liveOrientationData),
        if (widget.onShowFullscreen != null)
          Positioned(
            top: 8,
            right: 8,
            child: IconButton(
              icon: const Icon(Icons.fullscreen),
              tooltip: 'Show Fullscreen',
              onPressed: widget.onShowFullscreen,
              style: IconButton.styleFrom(
                backgroundColor: Colors.white.withValues(alpha: 0.9),
                foregroundColor: Colors.black,
              ),
            ),
          ),
      ],
    );
  }
}
