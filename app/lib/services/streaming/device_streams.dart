import 'dart:async';
import '../../models/session/core/orientation_sample.dart';
import '../../models/session/core/home_position_sample.dart';
import '../../models/session/core/deadzone_sample.dart';
import '../../models/session/core/console_message.dart';
import '../../models/session/segments/mode_transition.dart';
import '../../models/exercise_config.dart';
import '../protocol/protocol_types.dart';
import '../debug_service.dart';

/// Phase of the current exercise
enum ExercisePhase {
  idle, // No exercise running
  countdown, // Countdown in progress (COUNTDOWN_N markers)
  tracking, // Active tracking/recording (START_TRACKING marker)
  dataTransfer, // Tracking ended, transferring data (START_DATA_TRANSFER marker)
}

/// State of the current exercise with phase tracking
class ExerciseState {
  final ExercisePhase phase;
  final int? countdownSeconds; // Only set during countdown phase
  final DateTime? timestamp;

  const ExerciseState.idle()
    : phase = ExercisePhase.idle,
      countdownSeconds = null,
      timestamp = null;

  const ExerciseState.countdown(this.countdownSeconds, this.timestamp)
    : phase = ExercisePhase.countdown;

  const ExerciseState.tracking(this.timestamp)
    : phase = ExercisePhase.tracking,
      countdownSeconds = null;

  const ExerciseState.dataTransfer(this.timestamp)
    : phase = ExercisePhase.dataTransfer,
      countdownSeconds = null;

  /// Legacy compatibility: isActive is true when exercise is running (any phase except idle)
  bool get isActive => phase != ExercisePhase.idle;

  /// True only during actual tracking phase
  bool get isTracking => phase == ExercisePhase.tracking;
}

/// Manages all data streams from the device
class DeviceStreams {
  // Exercise lifecycle stream
  final _exerciseStateController = StreamController<ExerciseState>.broadcast();

  // Live data streams
  final _liveOrientationController =
      StreamController<OrientationSample>.broadcast();
  final _liveHomePositionController =
      StreamController<HomePositionSample>.broadcast();
  final _liveDeadzoneController = StreamController<DeadzoneSample>.broadcast();

  // Batch data streams (emitted when batch transfer completes)
  final _batchOrientationController =
      StreamController<List<OrientationSample>>.broadcast();
  final _batchHomePositionController =
      StreamController<List<HomePositionSample>>.broadcast();
  final _batchDeadzoneController =
      StreamController<List<DeadzoneSample>>.broadcast();

  // Other streams (no live/batch prefix needed)
  final _consoleController = StreamController<ConsoleMessage>.broadcast();
  final _metadataController = StreamController<Map<String, String>>.broadcast();
  final _modeTransitionController =
      StreamController<ModeTransition>.broadcast();

  // Exercise config stream - tracks the currently running exercise configuration
  final _exerciseConfigController = StreamController<ExerciseConfig?>.broadcast();

  // Current state
  ExerciseState _currentState = const ExerciseState.idle();

  // Current exercise configuration (set when exercise is sent to device)
  ExerciseConfig? _currentExerciseConfig;

  // Exercise start time for relative timestamps
  DateTime? _exerciseStartTime;

  // Public streams
  Stream<ExerciseState> get exerciseStateStream =>
      _exerciseStateController.stream;

  // Live data streams
  Stream<OrientationSample> get liveOrientationStream =>
      _liveOrientationController.stream;
  Stream<HomePositionSample> get liveHomePositionStream =>
      _liveHomePositionController.stream;
  Stream<DeadzoneSample> get liveDeadzoneStream =>
      _liveDeadzoneController.stream;

  // Batch data streams
  Stream<List<OrientationSample>> get batchOrientationStream =>
      _batchOrientationController.stream;
  Stream<List<HomePositionSample>> get batchHomePositionStream =>
      _batchHomePositionController.stream;
  Stream<List<DeadzoneSample>> get batchDeadzoneStream =>
      _batchDeadzoneController.stream;

  // Other streams
  Stream<ConsoleMessage> get consoleStream => _consoleController.stream;
  Stream<Map<String, String>> get metadataStream => _metadataController.stream;
  Stream<ModeTransition> get modeTransitionStream =>
      _modeTransitionController.stream;

  // Exercise config stream
  Stream<ExerciseConfig?> get exerciseConfigStream =>
      _exerciseConfigController.stream;

  // Current state getters
  ExerciseState get currentState => _currentState;
  bool get isExerciseActive => _currentState.isActive;

  // Current exercise config getter
  ExerciseConfig? get currentExerciseConfig => _currentExerciseConfig;

  /// Sets the current exercise configuration.
  /// Called by DeviceCommandService when sending an exercise to the device.
  void setCurrentExerciseConfig(ExerciseConfig? config) {
    _currentExerciseConfig = config;
    _exerciseConfigController.add(config);
  }

  // Process protocol messages from BLE service
  void processProtocolMessage(ProtocolMessage message) {
    // Debug log to track what messages DeviceStreams receives

    switch (message.type) {
      case ProtocolMessageType.exerciseStart:
        debugService.info('Received EXERCISE_START - starting exercise', category: DebugService.streaming);
        startExercise();
        break;

      case ProtocolMessageType.exerciseEnd:
        debugService.info('Received EXERCISE_END - ending exercise', category: DebugService.streaming);
        endExercise();
        break;

      case ProtocolMessageType.countdown:
        final seconds = message.parsedData?['seconds'] as int?;
        debugService.info('Received COUNTDOWN_$seconds', category: DebugService.streaming);
        if (seconds != null) {
          _updateToCountdown(seconds);
        }
        break;

      case ProtocolMessageType.trackingStart:
        debugService.info('Received START_TRACKING - tracking phase', category: DebugService.streaming);
        _updateToTracking();
        break;

      case ProtocolMessageType.dataTransferStart:
        debugService.info('Received START_DATA_TRANSFER - data transfer phase', category: DebugService.streaming);
        _updateToDataTransfer();
        break;

      case ProtocolMessageType.console:
        // Console messages can come anytime
        // Use relative timestamp if exercise is active, otherwise absolute
        final now = DateTime.now();
        final timestamp = _exerciseStartTime != null
            ? now.difference(_exerciseStartTime!).inMilliseconds
            : now.millisecondsSinceEpoch;
        addConsoleMessage(
          ConsoleMessage(timestamp: timestamp, message: message.rawContent),
        );
        break;

      // Metadata parsing is now handled by MetadataParser in BleService
      // We receive parsed metadata via addMetadata() method

      default:
        // Other message types handled elsewhere
        break;
    }
  }

  // Exercise lifecycle methods
  void startExercise() {
    if (_currentState.isActive) {
      // Ignore duplicate start
      return;
    }

    final now = DateTime.now();
    _exerciseStartTime = now;
    // Start in countdown phase - will transition when we get phase markers
    // If no countdown, START_TRACKING will come immediately
    _currentState = ExerciseState.countdown(null, now);
    _exerciseStateController.add(_currentState);
  }

  void _updateToCountdown(int seconds) {
    if (!_currentState.isActive) {
      // Auto-start if we receive countdown before EXERCISE_START
      _exerciseStartTime = DateTime.now();
    }

    _currentState = ExerciseState.countdown(seconds, DateTime.now());
    _exerciseStateController.add(_currentState);
  }

  void _updateToTracking() {
    if (!_currentState.isActive) {
      // Auto-start if we receive tracking before EXERCISE_START
      _exerciseStartTime = DateTime.now();
    }

    _currentState = ExerciseState.tracking(DateTime.now());
    _exerciseStateController.add(_currentState);
  }

  void _updateToDataTransfer() {
    // Only valid if exercise is active
    if (!_currentState.isActive) return;

    _currentState = ExerciseState.dataTransfer(DateTime.now());
    _exerciseStateController.add(_currentState);
  }

  void endExercise() {
    if (!_currentState.isActive) {
      // Ignore if not active
      return;
    }

    // Reset to idle for next exercise
    _currentState = const ExerciseState.idle();
    _exerciseStartTime = null;
    _exerciseStateController.add(_currentState);

    // Clear exercise config
    setCurrentExerciseConfig(null);
  }

  // Live data input methods (only work during active exercise)
  void addLiveOrientationSample(OrientationSample sample) {
    if (!_currentState.isActive) {
      throw StateError('Cannot add live data without active exercise');
    }
    _liveOrientationController.add(sample);
  }

  void addLiveHomePositionSample(HomePositionSample sample) {
    if (!_currentState.isActive) {
      throw StateError('Cannot add live data without active exercise');
    }
    _liveHomePositionController.add(sample);
  }

  void addLiveDeadzoneSample(DeadzoneSample sample) {
    if (!_currentState.isActive) {
      throw StateError('Cannot add live data without active exercise');
    }
    _liveDeadzoneController.add(sample);
  }

  // Batch data input methods (accept data anytime - protocol ensures proper ordering)
  void addBatchOrientationData(List<OrientationSample> samples) {
    debugService.debug('Emitting ${samples.length} batch orientation samples to stream', category: DebugService.streaming);
    _batchOrientationController.add(samples);
  }

  void addBatchHomePositionData(List<HomePositionSample> samples) {
    debugService.debug('Emitting ${samples.length} batch home position samples to stream', category: DebugService.streaming);
    _batchHomePositionController.add(samples);
  }

  void addBatchDeadzoneData(List<DeadzoneSample> samples) {
    debugService.debug('Emitting ${samples.length} batch deadzone samples to stream', category: DebugService.streaming);
    _batchDeadzoneController.add(samples);
  }

  // Other data input methods (can be called anytime)
  void addConsoleMessage(ConsoleMessage message) {
    _consoleController.add(message);
  }

  void addMetadata(Map<String, String> metadata) {
    debugService.debug('Received metadata with ${metadata.length} entries', category: DebugService.streaming);
    metadata.forEach((key, value) {
      debugService.debug('  $key: $value', category: DebugService.streaming);
    });

    _metadataController.add(metadata);
  }

  void addModeTransition(ModeTransition transition) {
    _modeTransitionController.add(transition);
  }

  // Cleanup
  void dispose() {
    _exerciseStateController.close();
    _liveOrientationController.close();
    _liveHomePositionController.close();
    _liveDeadzoneController.close();
    _batchOrientationController.close();
    _batchHomePositionController.close();
    _batchDeadzoneController.close();
    _consoleController.close();
    _metadataController.close();
    _modeTransitionController.close();
    _exerciseConfigController.close();
  }
}
