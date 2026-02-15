import 'dart:async';
import 'dart:math' as math;
import 'package:app/models/session/core/orientation_sample.dart';
import 'package:app/models/session/core/session.dart';
import 'package:flutter/material.dart';
import 'package:shared_preferences/shared_preferences.dart';
import '../services/ble_service.dart';
import '../services/streaming/device_streams.dart';
import '../services/device_command_service.dart';
import '../services/deadzone_manager.dart';
import '../services/debug_service.dart';
import '../services/exercise_manager.dart';
import '../models/console_message.dart';

/// Controller for MainScreen that manages all business logic and state
class MainScreenController {
  // Stream subscriptions
  final List<StreamSubscription> _subscriptions = [];
  // Connection state
  bool _isConnected = false;
  final BleService _bleService;
  final DeviceCommandService _commandService;
  final ExerciseManager _exerciseManager;

  // Core state
  final List<ConsoleDisplayMessage> messages = [];
  final Map<String, Session> recordingSessions = {};
  final List<Session> sessionsInOrder = [];
  final Map<String, String> messageToSessionMap = {};

  // Live tracking state
  final List<OrientationSample> liveOrientationData = [];
  final int maxLiveDataPoints = 300;
  Session? lastRecordedSession;

  // Centralized deadzone management
  final DeadzoneManager deadzoneManager = DeadzoneManager();

  // Data processing state
  bool isProcessingData = false;

  // Track previous exercise state for transition detection
  bool _wasExerciseActive = false;

  // Volume control state
  double _currentVolume = 0.8; // Default 80%
  static const String _volumePrefsKey = 'device_volume';
  Timer? _volumeDebounceTimer;

  // Battery state
  double? _batteryPercentage;
  Timer? _batteryPollingTimer;

  // Callbacks
  final VoidCallback onStateChanged;

  // Getters
  bool get isConnected => _isConnected;
  double get currentVolume => _currentVolume;
  double? get batteryPercentage => _batteryPercentage;

  MainScreenController({
    required BleService bleService,
    required DeviceCommandService commandService,
    required ExerciseManager exerciseManager,
    required this.onStateChanged,
  }) : _bleService = bleService,
       _commandService = commandService,
       _exerciseManager = exerciseManager {
    // Set up device streams subscriptions immediately on creation
    setupDeviceStreamsSubscriptions();
    // Load saved volume from preferences
    _loadVolume();
    // Setup battery stream subscription
    _setupBatterySubscription();
  }

  void listenToStream<T>(Stream<T> stream, void Function(T) onData) {
    _subscriptions.add(stream.listen(onData));
  }

  void updateConnectionState(bool isConnected) {
    if (_isConnected != isConnected) {
      _isConnected = isConnected;

      if (!isConnected) {
        // Clear any ongoing live tracking state
        liveOrientationData.clear();
        // Stop battery polling
        _stopBatteryPolling();
        _batteryPercentage = null;
      } else {
        // Connected - restore volume to device
        _restoreVolumeToDevice();
        // Start battery polling
        _startBatteryPolling();
      }

      onStateChanged();
    }
  }

  void setupDeviceStreamsSubscriptions() {
    // Console message subscription
    listenToStream(_bleService.deviceStreams.consoleStream, (consoleMessage) {
      if (consoleMessage.message.startsWith('[SYSTEM]')) {
        addMessage(consoleMessage.message);
      } else {
        addMessage('[DEVICE] ${consoleMessage.message}');
      }
    });

    // Exercise state subscription
    listenToStream(_bleService.deviceStreams.exerciseStateStream, (state) {
      debugService.debug('MainScreenController received exercise state: phase=${state.phase}', category: DebugService.exercise);
      _handleExerciseState(state);
    });

    // Connection subscription
    listenToStream(_bleService.connectionStateStream, (isConnected) {
      debugService.debug('MainScreenController: Connection state changed: $isConnected', category: DebugService.exercise);
      updateConnectionState(isConnected);
    });

    // Recorded session subscription
    listenToStream(_exerciseManager.sessionStream, (session) {
      lastRecordedSession = session;

      // Store the session with its id
      final sessionId = session.id;
      recordingSessions[sessionId] = session;
      sessionsInOrder.add(session);

      // Add recording complete message
      final sampleCount = session.orientation.length;
      final message = addMessage(
        '[SYSTEM] Recording complete! $sampleCount samples collected.',
      );

      // Map the message ID to the session ID
      messageToSessionMap[message.id] = sessionId;

      onStateChanged();
    });

    // Live tracking subscription
    listenToStream(_bleService.deviceStreams.liveOrientationStream, (data) {
      if (_bleService.deviceStreams.isExerciseActive) {
        liveOrientationData.add(data);
        if (liveOrientationData.length > maxLiveDataPoints) {
          liveOrientationData.removeAt(0);
        }
        onStateChanged();
      }
    });
  }

  void _handleExerciseState(ExerciseState state) {
    final isNowActive = state.isActive;

    // Detect exercise start (transition from inactive to active)
    if (isNowActive && !_wasExerciseActive) {
      _wasExerciseActive = true;
      liveOrientationData.clear();
      addMessage('[SYSTEM] Exercise started');
      isProcessingData = true;
      onStateChanged();
    } else if (!isNowActive && _wasExerciseActive) {
      // Detect exercise end (transition from active to inactive)
      _wasExerciseActive = false;
      addMessage('[SYSTEM] Exercise ended');
      isProcessingData = false;
      // Refresh battery after exercise completes
      if (_isConnected) {
        _commandService.requestBattery();
      }
      onStateChanged();
    }
    // No action needed for intermediate phase changes (countdown, tracking, dataTransfer)
  }

  ConsoleDisplayMessage addMessage(String content) {
    final message = ConsoleDisplayMessage(content: content);
    messages.add(message);
    if (messages.length > 200) {
      messages.removeAt(0);
    }
    onStateChanged();
    return message;
  }

  void sendRawCommand(String commandText) {
    if (commandText.isEmpty) return;

    _commandService.sendConsoleCommand(commandText);
    addMessage('[USER] Command sent: $commandText');
  }

  double calculateCurrentStandardDeviation() {
    if (liveOrientationData.length < 10) return 0.0;

    // Use last 50 points or all available data
    final recentData = liveOrientationData.length > 50
        ? liveOrientationData.sublist(liveOrientationData.length - 50)
        : liveOrientationData;

    // Calculate combined RMS (Root Mean Square) of pitch and roll
    double sumSquares = 0.0;
    for (final sample in recentData) {
      sumSquares += (sample.pitch * sample.pitch + sample.roll * sample.roll);
    }

    return math.sqrt(
      sumSquares / (recentData.length * 2),
    ); // Divide by 2 for pitch+roll
  }

  double? get currentDeadZone => deadzoneManager.effectiveDeadZone;

  void clearMessages() {
    messages.clear();
    onStateChanged();
  }

  Future<void> disconnect() async {
    await _bleService.disconnect();
    // Connection state will be updated via stream subscription
  }

  void dispose() {
    // Cancel all stream subscriptions
    for (final subscription in _subscriptions) {
      subscription.cancel();
    }
    _subscriptions.clear();
    _volumeDebounceTimer?.cancel();
    _batteryPollingTimer?.cancel();
    deadzoneManager.dispose();
  }

  // Battery polling methods

  void _setupBatterySubscription() {
    listenToStream(_commandService.batteryStream, (percentage) {
      _batteryPercentage = percentage;
      onStateChanged();
    });
  }

  void _startBatteryPolling() {
    // Request battery immediately (only if no exercise running)
    if (!_bleService.deviceStreams.isExerciseActive) {
      _commandService.requestBattery();
    }
    // Start polling every 30 seconds
    _batteryPollingTimer = Timer.periodic(const Duration(seconds: 30), (_) {
      if (_isConnected && !_bleService.deviceStreams.isExerciseActive) {
        _commandService.requestBattery();
      }
    });
  }

  void _stopBatteryPolling() {
    _batteryPollingTimer?.cancel();
    _batteryPollingTimer = null;
  }

  // Volume control methods

  Future<void> _loadVolume() async {
    try {
      final prefs = await SharedPreferences.getInstance();
      final savedVolume = prefs.getDouble(_volumePrefsKey);
      if (savedVolume != null) {
        _currentVolume = savedVolume.clamp(0.0, 1.0);
        onStateChanged();
      }
    } catch (e) {
      // Ignore errors, use default volume
    }
  }

  Future<void> _saveVolume() async {
    try {
      final prefs = await SharedPreferences.getInstance();
      await prefs.setDouble(_volumePrefsKey, _currentVolume);
    } catch (e) {
      // Ignore errors
    }
  }

  void setVolume(double volume) {
    final clampedVolume = volume.clamp(0.0, 1.5);
    if (_currentVolume != clampedVolume) {
      _currentVolume = clampedVolume;
      onStateChanged();

      // Save to preferences
      _saveVolume();

      // Debounce sending to device to avoid command spam
      _volumeDebounceTimer?.cancel();
      _volumeDebounceTimer = Timer(const Duration(milliseconds: 200), () {
        if (_isConnected) {
          _commandService.setVolume(_currentVolume);
        }
      });
    }
  }

  void _restoreVolumeToDevice() {
    // Send current volume to device when connected
    _commandService.setVolume(_currentVolume);
  }
}
