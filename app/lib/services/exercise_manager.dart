import 'dart:async';
import 'dart:convert';
import '../models/exercise_config.dart';
import '../models/exercise.dart';
import '../models/session/core/session.dart';
import '../models/session/core/orientation_sample.dart';
import '../models/session/core/home_position_sample.dart';
import '../models/session/core/deadzone_sample.dart';
import '../models/session/core/console_message.dart';
import '../models/session/core/device_info.dart';
import '../models/session/segments/mode_transition.dart';
import '../models/stance.dart';
import '../models/timing_config.dart';
import 'streaming/device_streams.dart';
import 'device_command_service.dart';
import 'reliability_analyzer.dart';

/// Manages exercise execution lifecycle and builds Session objects.
///
/// ExerciseManager is the central orchestrator for exercise execution:
/// - Sends exercise configuration to the device
/// - Tracks the current Exercise context (optional, for linking Session to Exercise)
/// - Accumulates sensor data during exercise from DeviceStreams
/// - Builds and emits complete Session objects when exercise ends
///
/// This replaces the SessionStream class with added Exercise context management.
///
/// Usage:
/// ```dart
/// final manager = getIt<ExerciseManager>();
///
/// // Start exercise with Exercise reference
/// await manager.startExercise(
///   config: deviceConfig,
///   exercise: myExercise,
///   templateValues: {'stance': 'TANDEM'},
/// );
///
/// // Or start without Exercise (ad-hoc live feedback)
/// await manager.startExercise(config: deviceConfig);
///
/// // Listen for completed sessions
/// manager.sessionStream.listen((session) {
///   // Session includes exercise reference if provided
///   print(session.exercise?.name ?? 'Ad-hoc exercise');
/// });
/// ```
class ExerciseManager {
  final DeviceStreams _deviceStreams;
  final DeviceCommandService _commandService;

  // Stream subscriptions
  final List<StreamSubscription> _subscriptions = [];

  // ==================== EXERCISE CONTEXT ====================

  Exercise? _currentExercise;
  Map<String, String>? _currentTemplateValues;
  ExerciseConfig? _currentConfig;
  Stance? _currentStance;

  // ==================== EXECUTION STATE ====================

  DateTime? _exerciseStartTime;
  DateTime? _exerciseEndTime;

  // ==================== DATA ACCUMULATION ====================

  // Live data buffers
  final List<OrientationSample> _orientationSamples = [];
  final List<HomePositionSample> _homePositionSamples = [];
  final List<DeadzoneSample> _deadzoneSamples = [];
  final List<ConsoleMessage> _consoleMessages = [];
  final List<ModeTransition> _modeTransitions = [];

  // Batch data buffers (preferred over live when available)
  final List<OrientationSample> _batchOrientationSamples = [];
  final List<HomePositionSample> _batchHomePositionSamples = [];
  final List<DeadzoneSample> _batchDeadzoneSamples = [];

  // Metadata from device
  final Map<String, String> _metadata = {};
  Orientation _homePositionCalibration = Orientation(pitch: 0, roll: 0, yaw: 0);
  String? _firmwareVersion;
  String? _hardwareVersion;
  int _actualDuration = 0;
  double? _actualOutputRateFloat;
  double? _actualBleRateFloat;

  // ==================== OUTPUT ====================

  final _sessionController = StreamController<Session>.broadcast();

  /// Stream of completed sessions (emitted when exercise ends)
  Stream<Session> get sessionStream => _sessionController.stream;

  // ==================== CONSTRUCTOR ====================

  ExerciseManager({
    required DeviceStreams deviceStreams,
    required DeviceCommandService commandService,
  })  : _deviceStreams = deviceStreams,
        _commandService = commandService {
    _setupSubscriptions();
  }

  // ==================== PUBLIC API: LIFECYCLE ====================

  /// Start an exercise.
  ///
  /// [config] - ExerciseConfig to send to device (required)
  /// [exercise] - Optional Exercise reference to link Session to Exercise domain
  /// [templateValues] - Template values if exercise is a template
  /// [stance] - Stance for the exercise (used in ExerciseMetadata for backward compat)
  ///
  /// For ad-hoc live feedback without an Exercise, just pass the config.
  Future<void> startExercise({
    required ExerciseConfig config,
    Exercise? exercise,
    Map<String, String>? templateValues,
    Stance? stance,
  }) async {
    // Store context for session building
    _currentExercise = exercise;
    _currentTemplateValues = templateValues;
    _currentConfig = config;
    _currentStance = stance ?? exercise?.stance;

    // Clear previous data
    _clearBuffers();

    // Send config to device (this triggers exercise start on device)
    await _commandService.sendExerciseConfig(config);
  }

  /// Stop current exercise gracefully.
  ///
  /// Triggers session creation if exercise was active.
  /// The session will be emitted on the sessionStream.
  Future<void> stopExercise() async {
    await _commandService.stop();
  }

  /// Cancel exercise without creating session.
  ///
  /// Use this when user cancels mid-exercise and you don't want to save data.
  void cancelExercise() {
    _clearBuffers();
    _clearContext();
  }

  // ==================== PUBLIC API: STATE QUERIES ====================

  /// Currently executing exercise (null if none or ad-hoc)
  Exercise? get currentExercise => _currentExercise;

  /// Template values for current exercise
  Map<String, String>? get currentTemplateValues => _currentTemplateValues;

  /// Is an exercise currently active?
  bool get isActive => _deviceStreams.currentState.isActive;

  /// Current exercise phase
  ExercisePhase get currentPhase => _deviceStreams.currentState.phase;

  /// Stream of exercise state changes (re-exposed from DeviceStreams)
  Stream<ExerciseState> get exerciseStateStream =>
      _deviceStreams.exerciseStateStream;

  // ==================== PUBLIC API: LIVE DATA ACCESS ====================

  /// Live orientation stream (re-exposed from DeviceStreams)
  Stream<OrientationSample> get liveOrientationStream =>
      _deviceStreams.liveOrientationStream;

  /// Live deadzone stream (re-exposed from DeviceStreams)
  Stream<DeadzoneSample> get liveDeadzoneStream =>
      _deviceStreams.liveDeadzoneStream;

  /// Live home position stream (re-exposed from DeviceStreams)
  Stream<HomePositionSample> get liveHomePositionStream =>
      _deviceStreams.liveHomePositionStream;

  /// Console messages (re-exposed from DeviceStreams)
  Stream<ConsoleMessage> get consoleStream => _deviceStreams.consoleStream;

  // ==================== INTERNAL: SUBSCRIPTIONS ====================

  void _setupSubscriptions() {
    // Track exercise state transitions to detect start/end
    bool wasExerciseActive = false;

    _subscriptions.add(
      _deviceStreams.exerciseStateStream.listen((state) {
        final isNowActive = state.isActive;

        // Detect exercise start (transition from inactive to active)
        if (isNowActive && !wasExerciseActive) {
          wasExerciseActive = true;
          _onExerciseStarted(state.timestamp ?? DateTime.now());
        }
        // Detect exercise end (transition from active to inactive)
        else if (!isNowActive && wasExerciseActive) {
          wasExerciseActive = false;
          _onExerciseEnded(state.timestamp ?? DateTime.now());
        }
      }),
    );

    // Live data accumulation
    _subscriptions.add(
      _deviceStreams.liveOrientationStream.listen((sample) {
        _orientationSamples.add(sample);
      }),
    );

    _subscriptions.add(
      _deviceStreams.liveHomePositionStream.listen((sample) {
        _homePositionSamples.add(sample);
      }),
    );

    _subscriptions.add(
      _deviceStreams.liveDeadzoneStream.listen((sample) {
        _deadzoneSamples.add(sample);
      }),
    );

    _subscriptions.add(
      _deviceStreams.consoleStream.listen((message) {
        _consoleMessages.add(message);
      }),
    );

    _subscriptions.add(
      _deviceStreams.modeTransitionStream.listen((transition) {
        _modeTransitions.add(transition);
      }),
    );

    // Batch data (replaces live data when available)
    _subscriptions.add(
      _deviceStreams.batchOrientationStream.listen((samples) {
        _batchOrientationSamples.clear();
        _batchOrientationSamples.addAll(samples);
      }),
    );

    _subscriptions.add(
      _deviceStreams.batchHomePositionStream.listen((samples) {
        _batchHomePositionSamples.clear();
        _batchHomePositionSamples.addAll(samples);
      }),
    );

    _subscriptions.add(
      _deviceStreams.batchDeadzoneStream.listen((samples) {
        _batchDeadzoneSamples.clear();
        _batchDeadzoneSamples.addAll(samples);
      }),
    );

    // Metadata updates
    _subscriptions.add(
      _deviceStreams.metadataStream.listen(_processMetadata),
    );
  }

  // ==================== INTERNAL: EXERCISE LIFECYCLE ====================

  void _onExerciseStarted(DateTime startTime) {
    _exerciseEndTime = null;

    // Clear buffers but keep context (exercise, templateValues, config)
    _clearBuffers();

    // Set start time AFTER clearing buffers (clearBuffers resets _exerciseStartTime)
    _exerciseStartTime = startTime;
  }

  void _onExerciseEnded(DateTime endTime) {
    if (_exerciseStartTime == null) {
      return; // No active session
    }

    _exerciseEndTime = endTime;
    _completeSession();
  }

  void _completeSession() {
    // Prefer batch data over live data
    final orientationData = _batchOrientationSamples.isNotEmpty
        ? _batchOrientationSamples
        : _orientationSamples;

    final homePositionData = _batchHomePositionSamples.isNotEmpty
        ? _batchHomePositionSamples
        : _homePositionSamples;

    final deadzoneData = _batchDeadzoneSamples.isNotEmpty
        ? _batchDeadzoneSamples
        : _deadzoneSamples;

    // Calculate actual duration
    final actualDurationMs = _actualDuration != 0
        ? _actualDuration
        : (orientationData.isNotEmpty ? orientationData.last.timestamp : 0);

    // Get timing config for reliability analysis
    final timing = _currentConfig?.timing ?? const TimingConfig();

    // Perform reliability analysis before creating session
    _analyzeReliability(
      orientationData: List.from(orientationData),
      homePositionData: List.from(homePositionData),
      deadzoneData: List.from(deadzoneData),
      durationMs: actualDurationMs,
      timing: timing,
    );

    // Create the session with flattened structure
    final session = Session(
      recordingStartTime: _exerciseStartTime!,
      recordingEndTime: _exerciseEndTime!,
      actualDurationMs: actualDurationMs,
      executedConfig: _currentConfig ??
          ExerciseConfig(
            name: 'Unknown',
            segments: [ExerciseSegment()],
          ),
      homePosition: _homePositionCalibration,
      deviceInfo: DeviceInfo(
        firmwareVersion:
            _firmwareVersion ?? _metadata['firmware_version'] ?? 'unknown',
        hardwareVersion:
            _hardwareVersion ?? _metadata['hardware_version'] ?? 'unknown',
      ),
      exercise: _currentExercise,
      templateValues: _currentTemplateValues,
      stance: _currentStance,
      orientation: List.from(orientationData),
      deadzone: List.from(deadzoneData),
      homePositionHistory: List.from(homePositionData),
      modeTransitions: List.from(_modeTransitions),
      consoleLog: List.from(_consoleMessages),
    );

    // Emit the session
    _sessionController.add(session);

    // Clear for next exercise
    _clearBuffers();
    _clearContext();
  }

  /// Analyze and log reliability metrics for the completed session
  void _analyzeReliability({
    required List<OrientationSample> orientationData,
    required List<HomePositionSample> homePositionData,
    required List<DeadzoneSample> deadzoneData,
    required int durationMs,
    required TimingConfig timing,
  }) {
    if (durationMs <= 0) return;

    final analysis = ReliabilityAnalyzer.analyzeSession(
      orientationData: orientationData,
      liveOrientationData: List.from(_orientationSamples),
      batchOrientationData: List.from(_batchOrientationSamples),
      homePositionData: homePositionData,
      liveHomePositionData: List.from(_homePositionSamples),
      batchHomePositionData: List.from(_batchHomePositionSamples),
      deadzoneData: deadzoneData,
      liveDeadzoneData: List.from(_deadzoneSamples),
      batchDeadzoneData: List.from(_batchDeadzoneSamples),
      durationMs: durationMs,
      timing: timing,
      actualOutputRateHz: _actualOutputRateFloat,
      actualBleRateHz: _actualBleRateFloat,
    );

    // Output debug summary
    analysis.printDebugSummary();
  }

  // ==================== INTERNAL: METADATA PROCESSING ====================

  void _processMetadata(Map<String, String> metadata) {
    _metadata.addAll(metadata);

    // Parse specific metadata fields
    for (final entry in metadata.entries) {
      final key = entry.key;
      final value = entry.value;

      switch (key) {
        case 'firmware_version':
          _firmwareVersion = value;
          break;

        case 'hardware_version':
          _hardwareVersion = value;
          break;

        case 'exercise_config_json':
          // If config wasn't set via startExercise, parse from device
          if (_currentConfig == null) {
            try {
              final json = jsonDecode(value);
              _currentConfig = ExerciseConfig.fromJson(json);
            } catch (e) {
              // Silently ignore parse errors
            }
          }
          break;

        case 'home_position_pitch':
          _homePositionCalibration = Orientation(
            roll: _homePositionCalibration.roll,
            pitch: double.tryParse(value) ?? 0.0,
            yaw: _homePositionCalibration.yaw,
          );
          break;

        case 'home_position_roll':
          _homePositionCalibration = Orientation(
            roll: double.tryParse(value) ?? 0.0,
            pitch: _homePositionCalibration.pitch,
            yaw: _homePositionCalibration.yaw,
          );
          break;

        case 'home_position_yaw':
          _homePositionCalibration = Orientation(
            roll: _homePositionCalibration.roll,
            pitch: _homePositionCalibration.pitch,
            yaw: double.tryParse(value) ?? 0.0,
          );
          break;

        case 'actual_duration':
          _actualDuration = int.tryParse(value) ?? 0;
          break;

        case 'actual_output_rate_float':
          _actualOutputRateFloat = double.tryParse(value);
          break;

        case 'actual_ble_rate_float':
          _actualBleRateFloat = double.tryParse(value);
          break;
      }
    }
  }

  // ==================== INTERNAL: CLEANUP ====================

  void _clearBuffers() {
    _orientationSamples.clear();
    _homePositionSamples.clear();
    _deadzoneSamples.clear();
    _consoleMessages.clear();
    _modeTransitions.clear();
    _batchOrientationSamples.clear();
    _batchHomePositionSamples.clear();
    _batchDeadzoneSamples.clear();
    _metadata.clear();
    _homePositionCalibration = Orientation(pitch: 0, roll: 0, yaw: 0);
    _firmwareVersion = null;
    _hardwareVersion = null;
    _actualDuration = 0;
    _actualOutputRateFloat = null;
    _actualBleRateFloat = null;
    _exerciseStartTime = null;
    _exerciseEndTime = null;
  }

  void _clearContext() {
    _currentExercise = null;
    _currentTemplateValues = null;
    _currentConfig = null;
    _currentStance = null;
  }

  void dispose() {
    for (final sub in _subscriptions) {
      sub.cancel();
    }
    _subscriptions.clear();
    _sessionController.close();
  }
}
