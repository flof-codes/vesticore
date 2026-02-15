import 'package:flutter/material.dart';

import '../../models/exercise.dart';
import '../../models/framework/block_result.dart';
import '../../services/device_command_service.dart';
import '../../services/fullscreen_live_tracking_service.dart';
import '../../services/service_locator.dart';
import '../../services/session_storage_service.dart';
import '../../services/streaming/device_streams.dart';
import '../../services/exercise_manager.dart';
import '../framework/blocks/card_exercise_block.dart';
import '../framework/blocks/exercise_block.dart';

/// Screen for executing a single exercise from the library.
///
/// Uses CardExerciseBlock for the exercise UI and automatically
/// saves the session to the server on completion.
class ExerciseExecutionScreen extends StatefulWidget {
  final Exercise exercise;
  final DeviceCommandService deviceCommandService;
  final ExerciseManager exerciseManager;
  final DeviceStreams deviceStreams;

  const ExerciseExecutionScreen({
    super.key,
    required this.exercise,
    required this.deviceCommandService,
    required this.exerciseManager,
    required this.deviceStreams,
  });

  @override
  State<ExerciseExecutionScreen> createState() =>
      _ExerciseExecutionScreenState();
}

class _ExerciseExecutionScreenState extends State<ExerciseExecutionScreen> {
  final SessionStorageService _sessionStorageService = SessionStorageService();
  bool _isSaving = false;
  bool _hasNavigatedAway = false;

  Future<void> _onClosePressed() async {
    if (_hasNavigatedAway) return;
    _hasNavigatedAway = true;

    // Stop the exercise on the device
    await widget.deviceCommandService.stop();
    if (mounted) {
      Navigator.pop(context);
    }
  }

  void _onExerciseComplete(BlockResult result) async {
    // Don't navigate if we've already navigated away (e.g., user manually closed)
    if (_hasNavigatedAway) return;
    _hasNavigatedAway = true;

    if (result is ExerciseBlockResult && result.completedSuccessfully) {
      await _saveSession(result);
    }

    if (mounted) {
      Navigator.pop(context);
    }
  }

  Future<void> _saveSession(ExerciseBlockResult result) async {
    setState(() {
      _isSaving = true;
    });

    try {
      await _sessionStorageService.uploadSession(result.session);
      if (mounted) {
        ScaffoldMessenger.of(context).showSnackBar(
          const SnackBar(
            content: Text('Session saved'),
            backgroundColor: Colors.green,
          ),
        );
      }
    } catch (e) {
      if (mounted) {
        ScaffoldMessenger.of(context).showSnackBar(
          SnackBar(
            content: Text('Failed to save session: $e'),
            backgroundColor: Colors.orange,
          ),
        );
      }
    } finally {
      if (mounted) {
        setState(() {
          _isSaving = false;
        });
      }
    }
  }

  int _parseExpectedDuration(String? duration) {
    if (duration == null) return 30;

    // Try to parse formats like "30 seconds", "2 minutes", "30s", "2m"
    final cleanDuration = duration.toLowerCase().trim();

    // Try numeric only
    final numericMatch = RegExp(r'^(\d+)$').firstMatch(cleanDuration);
    if (numericMatch != null) {
      return int.parse(numericMatch.group(1)!);
    }

    // Try seconds format
    final secondsMatch = RegExp(r'^(\d+)\s*(?:s|sec|seconds?)$')
        .firstMatch(cleanDuration);
    if (secondsMatch != null) {
      return int.parse(secondsMatch.group(1)!);
    }

    // Try minutes format
    final minutesMatch = RegExp(r'^(\d+)\s*(?:m|min|minutes?)$')
        .firstMatch(cleanDuration);
    if (minutesMatch != null) {
      return int.parse(minutesMatch.group(1)!) * 60;
    }

    return 30; // Default
  }

  Color _parseColor(String? hexColor) {
    if (hexColor == null) return Colors.green;

    try {
      final hex = hexColor.replaceAll('#', '');
      if (hex.length == 6) {
        return Color(int.parse('FF$hex', radix: 16));
      }
      if (hex.length == 8) {
        return Color(int.parse(hex, radix: 16));
      }
    } catch (_) {
      // Fall through to default
    }

    return Colors.green;
  }

  @override
  Widget build(BuildContext context) {
    if (_isSaving) {
      return Scaffold(
        appBar: AppBar(
          title: Text(widget.exercise.name),
          automaticallyImplyLeading: false,
        ),
        body: const Center(
          child: Column(
            mainAxisAlignment: MainAxisAlignment.center,
            children: [
              CircularProgressIndicator(),
              SizedBox(height: 16),
              Text('Saving session...'),
            ],
          ),
        ),
      );
    }

    final exerciseBlock = CardExerciseBlock(
      id: 'exercise_${widget.exercise.exerciseId}',
      title: widget.exercise.name,
      config: ExerciseBlockConfig(
        title: widget.exercise.name,
        conditionTitle: widget.exercise.name,
        expectedDurationSeconds: _parseExpectedDuration(
          widget.exercise.expectedDuration,
        ),
        accentColor: _parseColor(widget.exercise.displayColor),
        criticalInstructions: widget.exercise.instructions != null
            ? [widget.exercise.instructions!]
            : null,
        stance: widget.exercise.stance,
      ),
      deviceCommandService: widget.deviceCommandService,
      exerciseManager: widget.exerciseManager,
      deviceStreams: widget.deviceStreams,
      deviceConfigBuilder: () => widget.exercise.deviceConfig,
      onCancel: _onClosePressed,
      exercise: widget.exercise,
    );

    return Scaffold(
      appBar: AppBar(
        title: Text(widget.exercise.name),
        leading: IconButton(
          icon: const Icon(Icons.close),
          onPressed: _onClosePressed,
        ),
      ),
      body: exerciseBlock.createWidget(context, _onExerciseComplete),
      // Floating button to reopen fullscreen live view if available
      floatingActionButton: ListenableBuilder(
        listenable: getIt<FullscreenLiveTrackingService>(),
        builder: (context, _) {
          final trackingService = getIt<FullscreenLiveTrackingService>();
          if (!trackingService.canReopen) {
            return const SizedBox.shrink();
          }
          return FloatingActionButton.extended(
            onPressed: trackingService.reopen,
            backgroundColor: Colors.blue,
            icon: const Icon(Icons.fullscreen, color: Colors.white),
            label: const Text(
              'Live View',
              style: TextStyle(color: Colors.white),
            ),
          );
        },
      ),
    );
  }
}
