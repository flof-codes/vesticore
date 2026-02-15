import 'package:flutter/material.dart';
import 'dart:async';
import '../../../services/device_command_service.dart';
import '../../../services/exercise_manager.dart';
import '../../../services/streaming/device_streams.dart';
import '../../../services/fullscreen_live_tracking_service.dart';
import '../../../services/service_locator.dart';
import '../../../models/exercise_config.dart';
import '../../../models/exercise.dart';
import '../../../models/session/core/session.dart';
import '../../../models/session/core/device_info.dart';
import '../../../models/session/core/orientation_sample.dart'
    as orientation_sample;
import '../../../models/stance.dart';
import '../../../models/framework/program_block.dart';
import '../../../models/framework/block_result.dart';

// Re-export ExercisePhase for use by exercise block implementations
export '../../../services/streaming/device_streams.dart' show ExercisePhase;

/// Exercise types for different categories of exercises
enum ExerciseType { stance, training, trial, movement, assessment }

/// Configuration class for exercise block behavior and appearance
class ExerciseBlockConfig {
  final String title;
  final String? conditionTitle;
  final List<String>? conditionDetails;
  final List<String> instructions;
  final List<String>? criticalInstructions;
  final int expectedDurationSeconds;
  final Color accentColor;
  final IconData? icon;
  final ExerciseType type;
  final String? instructionText;
  final bool showProgress;
  final bool showManualComplete;
  final int? currentTrial;
  final int? totalTrials;
  final double? overallProgress;
  final Stance? stance;

  const ExerciseBlockConfig({
    required this.title,
    this.instructions = const [],
    this.criticalInstructions,
    this.conditionDetails,
    required this.expectedDurationSeconds,
    this.accentColor = Colors.green,
    this.icon,
    this.type = ExerciseType.trial,
    this.instructionText,
    this.showProgress = true,
    this.showManualComplete = false,
    this.conditionTitle,
    this.currentTrial,
    this.totalTrials,
    this.overallProgress,
    this.stance,
  });

  ExerciseBlockConfig copyWith({
    String? title,
    List<String>? instructions,
    List<String>? criticalInstructions,
    List<String>? conditionDetails,
    int? expectedDurationSeconds,
    Color? accentColor,
    IconData? icon,
    ExerciseType? type,
    String? instructionText,
    bool? showProgress,
    bool? showManualComplete,
    String? conditionText,
    int? currentTrial,
    int? totalTrials,
    double? overallProgress,
    Stance? stance,
  }) {
    return ExerciseBlockConfig(
      title: title ?? this.title,
      instructions: instructions ?? this.instructions,
      criticalInstructions: criticalInstructions ?? this.criticalInstructions,
      conditionDetails: conditionDetails ?? this.conditionDetails,
      expectedDurationSeconds:
          expectedDurationSeconds ?? this.expectedDurationSeconds,
      accentColor: accentColor ?? this.accentColor,
      icon: icon ?? this.icon,
      type: type ?? this.type,
      instructionText: instructionText ?? this.instructionText,
      showProgress: showProgress ?? this.showProgress,
      showManualComplete: showManualComplete ?? this.showManualComplete,
      conditionTitle: conditionText ?? conditionTitle,
      currentTrial: currentTrial ?? this.currentTrial,
      totalTrials: totalTrials ?? this.totalTrials,
      overallProgress: overallProgress ?? this.overallProgress,
      stance: stance ?? this.stance,
    );
  }
}

/// State object passed to exercise block implementations
/// Contains all the data needed to render the UI
class ExerciseBlockState {
  final bool isActive;
  final ExercisePhase phase;  // Current exercise phase from device
  final int? countdownSeconds;  // Countdown seconds (only during countdown phase)
  final DateTime? startTime;
  final int elapsedSeconds;
  final double progress;
  final ExerciseBlockConfig config;
  final VoidCallback? onStart;
  final VoidCallback? onStop;
  final VoidCallback? onReset;
  final VoidCallback? onComplete;
  final VoidCallback? onCancel;
  final Session? currentSession;
  final String statusMessage;
  final bool canComplete;

  const ExerciseBlockState({
    required this.isActive,
    this.phase = ExercisePhase.idle,
    this.countdownSeconds,
    this.startTime,
    required this.elapsedSeconds,
    required this.progress,
    required this.config,
    this.onStart,
    this.onStop,
    this.onReset,
    this.onComplete,
    this.onCancel,
    this.currentSession,
    this.statusMessage = 'Exercise Ready',
    this.canComplete = true,
  });

  /// Format elapsed time as MM:SS or just seconds for short durations
  String get formattedElapsedTime {
    if (config.expectedDurationSeconds >= 60 || elapsedSeconds >= 60) {
      final minutes = elapsedSeconds ~/ 60;
      final seconds = elapsedSeconds % 60;
      return '${minutes.toString().padLeft(2, '0')}:${seconds.toString().padLeft(2, '0')}';
    } else {
      return '${elapsedSeconds}s';
    }
  }

  /// Format expected duration as MM:SS or just seconds
  String get formattedExpectedDuration {
    if (config.expectedDurationSeconds >= 60) {
      final minutes = config.expectedDurationSeconds ~/ 60;
      final seconds = config.expectedDurationSeconds % 60;
      if (seconds == 0) {
        return '$minutes:00';
      } else {
        return '$minutes:${seconds.toString().padLeft(2, '0')}';
      }
    } else {
      return '${config.expectedDurationSeconds}s';
    }
  }

  /// Get icon for exercise type
  IconData get exerciseIcon {
    if (config.icon != null) return config.icon!;

    switch (config.type) {
      case ExerciseType.stance:
        return Icons.accessibility_new;
      case ExerciseType.training:
        return Icons.fitness_center;
      case ExerciseType.trial:
        return Icons.timer;
      case ExerciseType.movement:
        return Icons.directions_run;
      case ExerciseType.assessment:
        return Icons.assessment;
    }
  }
}

/// Base class for all exercise block implementations
/// Provides common device communication and state management
abstract class ExerciseBlock extends StatefulWidget implements ProgramBlock {
  final ExerciseBlockConfig config;
  final DeviceCommandService deviceCommandService;
  final ExerciseManager exerciseManager;
  final DeviceStreams deviceStreams;
  final ExerciseConfig Function() deviceConfigBuilder;
  final VoidCallback? onCancel;

  /// Optional Exercise reference for linking Session to Exercise domain.
  /// When provided, the session will include this exercise reference.
  final Exercise? exercise;

  // ProgramBlock implementation
  @override
  final String id;
  @override
  final String title;

  const ExerciseBlock({
    super.key,
    required this.id,
    required this.title,
    required this.config,
    required this.deviceCommandService,
    required this.exerciseManager,
    required this.deviceStreams,
    required this.deviceConfigBuilder,
    this.onCancel,
    this.exercise,
  });

  /// Subclasses must implement this to provide their specific UI
  Widget buildExerciseUI(BuildContext context, ExerciseBlockState state);

  /// Creates widget with framework callback properly connected
  @override
  Widget createWidget(BuildContext context, Function(BlockResult) onComplete) {
    return _ExerciseBlockWithFrameworkCallback(
      exerciseBlock: this,
      frameworkOnComplete: onComplete,
    );
  }

  @override
  State<ExerciseBlock> createState() => _ExerciseBlockState();
}

/// Simple wrapper that connects ExerciseBlock to framework callback
class _ExerciseBlockWithFrameworkCallback extends StatefulWidget {
  final ExerciseBlock exerciseBlock;
  final Function(BlockResult) frameworkOnComplete;

  const _ExerciseBlockWithFrameworkCallback({
    required this.exerciseBlock,
    required this.frameworkOnComplete,
  });

  @override
  State<_ExerciseBlockWithFrameworkCallback> createState() =>
      _ExerciseBlockWithFrameworkCallbackState();
}

class _ExerciseBlockWithFrameworkCallbackState
    extends State<_ExerciseBlockWithFrameworkCallback> {
  bool _isExerciseActive = false;
  DateTime? _exerciseStartTime;
  Session? _currentSession;
  StreamSubscription<Session>? _sessionSubscription;
  StreamSubscription<bool>? _connectionSubscription;
  StreamSubscription<ExerciseState>? _phaseSubscription;
  Timer? _elapsedTimer;
  Timer? _enableCompleteTimer;
  Timer? _connectionCheckTimer;
  int _elapsedSeconds = 0;
  bool _canComplete = false;
  bool _wasDisconnectedDuringExercise = false;
  bool _isResetting = false;

  // Phase tracking from device markers
  ExercisePhase _currentPhase = ExercisePhase.idle;
  int? _countdownSeconds;

  @override
  void initState() {
    super.initState();
    _setupSessionSubscription();
    _setupConnectionSubscription();
    _setupPhaseSubscription();
  }

  @override
  void dispose() {
    _sessionSubscription?.cancel();
    _connectionSubscription?.cancel();
    _phaseSubscription?.cancel();
    _elapsedTimer?.cancel();
    _enableCompleteTimer?.cancel();
    _connectionCheckTimer?.cancel();
    super.dispose();
  }

  void _setupSessionSubscription() {
    _sessionSubscription = widget.exerciseBlock.exerciseManager.sessionStream
        .listen((session) {
          // Ignore session completions during reset
          if (_isResetting) {
            return;
          }

          if (mounted && _isExerciseActive) {
            setState(() {
              _currentSession = session;
            });
            _processExerciseComplete(session);
          }
        });
  }

  void _setupConnectionSubscription() {
    // Monitor connection state during exercise
    // Check connection state periodically since we don't have direct access to BleService
    _connectionCheckTimer = Timer.periodic(const Duration(milliseconds: 500), (
      timer,
    ) {
      if (!mounted) {
        timer.cancel();
        return;
      }

      // Only monitor connection if we have an active exercise
      if (!_isExerciseActive) {
        return;
      }

      final isConnected = widget.exerciseBlock.deviceCommandService.isConnected;

      // Handle disconnection during active exercise
      if (!isConnected && !_wasDisconnectedDuringExercise) {
        _wasDisconnectedDuringExercise = true;
        _handleDisconnectionDuringExercise();
      }

      // Handle reconnection after disconnection
      if (_wasDisconnectedDuringExercise && isConnected) {
        _wasDisconnectedDuringExercise = false;
        // Exercise will be reset by ProgramFramework
      }
    });
  }

  void _setupPhaseSubscription() {
    _phaseSubscription = widget.exerciseBlock.deviceStreams.exerciseStateStream
        .listen((state) {
          if (mounted) {
            setState(() {
              _currentPhase = state.phase;
              _countdownSeconds = state.countdownSeconds;
            });
          }
        });
  }

  void _handleDisconnectionDuringExercise() {
    // Mark exercise as inactive immediately
    setState(() {
      _isExerciseActive = false;
    });

    // Stop timers
    _elapsedTimer?.cancel();
    _enableCompleteTimer?.cancel();

    // Create a minimal empty session for the incomplete result
    final emptySession = Session(
      recordingStartTime: _exerciseStartTime ?? DateTime.now(),
      recordingEndTime: DateTime.now(),
      actualDurationMs: 0,
      executedConfig: ExerciseConfig(name: 'Interrupted', segments: []),
      homePosition: const orientation_sample.Orientation(
        pitch: 0,
        roll: 0,
        yaw: 0,
      ),
      deviceInfo: const DeviceInfo(
        firmwareVersion: 'unknown',
        hardwareVersion: 'unknown',
      ),
      stance: widget.exerciseBlock.config.stance,
      orientation: [],
    );

    // Create an incomplete result to signal the framework
    final result = ExerciseBlockResult(
      blockId: widget.exerciseBlock.id,
      startTime: _exerciseStartTime ?? DateTime.now(),
      endTime: DateTime.now(),
      session: emptySession,
      completedSuccessfully: false,
      errorMessage: 'Exercise interrupted by disconnection',
    );

    // Notify framework of incomplete exercise
    widget.frameworkOnComplete(result);
  }

  Future<void> _startExercise() async {
    if (!widget.exerciseBlock.deviceCommandService.isConnected) {
      _showSnackBar('Device not connected', Colors.red);
      return;
    }

    final exerciseConfig = widget.exerciseBlock.deviceConfigBuilder();

    setState(() {
      _isExerciseActive = true;
      _exerciseStartTime = DateTime.now();
      _currentSession = null;
      _elapsedSeconds = 0;
      _canComplete = false; // Disable complete button initially
      _currentPhase = ExercisePhase.countdown; // Start in countdown phase
      _countdownSeconds = null;
    });

    _startElapsedTimer();
    _startEnableCompleteTimer();

    // Enable fullscreen tracking for this exercise
    getIt<FullscreenLiveTrackingService>().enableForExercise();

    // Start exercise via ExerciseManager (handles session building with exercise reference)
    await widget.exerciseBlock.exerciseManager.startExercise(
      config: exerciseConfig,
      exercise: widget.exerciseBlock.exercise,
      stance: widget.exerciseBlock.config.stance,
    );

    final success = widget.exerciseBlock.deviceCommandService.isConnected;
    if (!success && mounted) {
      setState(() {
        _isExerciseActive = false;
        _exerciseStartTime = null;
        _canComplete = false;
      });
      _stopElapsedTimer();
      _enableCompleteTimer?.cancel();

      // Disable fullscreen tracking on error
      getIt<FullscreenLiveTrackingService>().disableForExercise();

      // Create error result with minimal session
      final now = DateTime.now();
      final errorResult = ExerciseBlockResult(
        blockId: widget.exerciseBlock.id,
        startTime: _exerciseStartTime ?? now,
        endTime: now,
        session: Session(
          recordingStartTime: now,
          recordingEndTime: now,
          actualDurationMs: 0,
          executedConfig: ExerciseConfig(name: 'Error', segments: [ExerciseSegment()]),
          homePosition: orientation_sample.Orientation(
            pitch: 0,
            roll: 0,
            yaw: 0,
          ),
          deviceInfo: const DeviceInfo(
            firmwareVersion: 'unknown',
            hardwareVersion: 'unknown',
          ),
          orientation: [],
          consoleLog: [],
        ), // Empty session for error case
        completedSuccessfully: false,
        errorMessage: 'Failed to start exercise - device communication error',
      );

      widget.frameworkOnComplete(errorResult);
      _showSnackBar('Failed to start exercise', Colors.red);
    }
  }

  Future<void> _stopExercise({bool sendStopCommand = true}) async {
    if (!_isExerciseActive) return;

    if (sendStopCommand) {
      await widget.exerciseBlock.deviceCommandService.stop();
    }

    // Don't manually end exercise here - let the device's EXERCISE_END marker handle it
    // The device will send EXERCISE_END after completing batch data transfer
    // widget.exerciseBlock.deviceStreams.endExercise(); // REMOVED - causes premature session completion
    await Future.delayed(const Duration(milliseconds: 500));

    _stopElapsedTimer();

    // Don't set _isExerciseActive = false here
    // Let _processExerciseComplete handle it when session data arrives
  }

  Future<void> _completeExercise() async {
    if (!_isExerciseActive) return;
    await _stopExercise(sendStopCommand: true);
  }

  void _processExerciseComplete(Session session) {
    // Don't process completion if we're resetting
    if (_isResetting) {
      return;
    }

    setState(() {
      _isExerciseActive = false;
    });

    _stopElapsedTimer();

    // Disable fullscreen tracking when exercise completes
    getIt<FullscreenLiveTrackingService>().disableForExercise();

    // Create ExerciseBlockResult with session data
    final result = ExerciseBlockResult(
      blockId: widget.exerciseBlock.id,
      startTime: _exerciseStartTime ?? DateTime.now(),
      endTime: DateTime.now(),
      session: session,
      completedSuccessfully: true,
    );

    widget.frameworkOnComplete(result);
  }

  void _startElapsedTimer() {
    _elapsedTimer?.cancel();
    _elapsedTimer = Timer.periodic(const Duration(seconds: 1), (timer) {
      if (mounted && _isExerciseActive) {
        setState(() {
          _elapsedSeconds++;
        });
      } else {
        timer.cancel();
      }
    });
  }

  void _stopElapsedTimer() {
    _elapsedTimer?.cancel();
  }

  void _startEnableCompleteTimer() {
    _enableCompleteTimer?.cancel();
    _enableCompleteTimer = Timer(const Duration(seconds: 5), () {
      if (mounted && _isExerciseActive) {
        setState(() {
          _canComplete = true;
        });
      }
    });
  }

  double _getProgressValue() {
    if (widget.exerciseBlock.config.overallProgress != null) {
      return widget.exerciseBlock.config.overallProgress!;
    }
    if (widget.exerciseBlock.config.expectedDurationSeconds > 0) {
      return (_elapsedSeconds /
              widget.exerciseBlock.config.expectedDurationSeconds)
          .clamp(0.0, 1.0);
    }
    return 0.0;
  }

  void _showSnackBar(String message, Color backgroundColor) {
    if (mounted) {
      ScaffoldMessenger.of(context).showSnackBar(
        SnackBar(content: Text(message), backgroundColor: backgroundColor),
      );
    }
  }

  Future<void> _resetExercise() async {
    // Set resetting flag to prevent completion
    setState(() {
      _isResetting = true;
    });

    // First, stop the device from recording
    await widget.exerciseBlock.deviceCommandService.stop();

    // Clear the exercise state without triggering completion
    setState(() {
      _isExerciseActive = false;
      _exerciseStartTime = null;
      _currentSession = null;
      _elapsedSeconds = 0;
      _canComplete = false;
      _currentPhase = ExercisePhase.idle;
      _countdownSeconds = null;
    });

    // Stop timers
    _stopElapsedTimer();
    _enableCompleteTimer?.cancel();

    // Clear any pending session data
    widget.exerciseBlock.deviceStreams.endExercise();

    // Wait a moment for cleanup
    await Future.delayed(const Duration(milliseconds: 1000));

    // Clear resetting flag - user will need to click start button
    setState(() {
      _isResetting = false;
    });

    // DO NOT automatically start the exercise - let user click start button
  }

  @override
  Widget build(BuildContext context) {
    final state = ExerciseBlockState(
      isActive: _isExerciseActive,
      phase: _currentPhase,
      countdownSeconds: _countdownSeconds,
      startTime: _exerciseStartTime,
      elapsedSeconds: _elapsedSeconds,
      progress: _getProgressValue(),
      config: widget.exerciseBlock.config,
      onStart: _startExercise,
      onStop: _stopExercise,
      onReset: _isExerciseActive ? _resetExercise : null,
      onComplete: _completeExercise,
      onCancel: widget.exerciseBlock.onCancel,
      currentSession: _currentSession,
      statusMessage: _getStatusMessage(),
      canComplete: _canComplete,
    );

    return widget.exerciseBlock.buildExerciseUI(context, state);
  }

  String _getStatusMessage() {
    if (!_isExerciseActive) {
      return '${widget.exerciseBlock.config.title} Ready';
    }

    switch (_currentPhase) {
      case ExercisePhase.idle:
        return '${widget.exerciseBlock.config.title} Ready';
      case ExercisePhase.countdown:
        return 'Get Ready...';
      case ExercisePhase.tracking:
        return '${widget.exerciseBlock.config.title} in Progress';
      case ExercisePhase.dataTransfer:
        return 'Transferring data...';
    }
  }
}

/// Legacy state class for ExerciseBlock - now just a placeholder
class _ExerciseBlockState extends State<ExerciseBlock> {
  @override
  Widget build(BuildContext context) {
    // This should never be called since createWidget returns a wrapper
    return Text('Error: ExerciseBlock should use createWidget method');
  }
}
