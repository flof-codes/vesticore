import 'dart:async';
import 'package:app/models/session/core/deadzone_sample.dart';
import 'package:app/models/session/core/home_position_sample.dart';
import 'package:app/models/session/core/orientation_sample.dart';
import 'package:flutter/material.dart';
import '../../services/device_command_service.dart';
import '../../services/streaming/device_streams.dart';
import '../../services/exercise_manager.dart';
import '../../models/session/core/session.dart';
import '../../services/debug_service.dart';
import '../../models/command.dart';
import 'package:app/models/exercise_config.dart';
import '../../models/deadzone_config.dart';
import '../../models/home_config.dart';
import '../../models/home_movement_config.dart';
import '../../models/stream_mode.dart';
import '../../screens/analysis_screen.dart';
import '../../mixins/stream_mixin.dart';
import '../shared/stream_mode_widget.dart';
import 'live_tracking_widget.dart';
import 'live_home_position_widget.dart';
import 'live_home_movement_widget.dart';
import 'live_deadzone_widget.dart';
import 'deadzone_config_panel.dart';
import 'home_config_panel.dart';
import 'home_movement_config_panel.dart';
import 'timing_config_panel.dart';
import 'audio_config_panel.dart';
import 'haptic_config_panel.dart';
import '../../models/timing_config.dart';

class LiveFeedbackTab extends StatefulWidget {
  final DeviceCommandService deviceCommandService;
  final DeviceStreams? deviceStreams;
  final ExerciseManager? exerciseManager;
  final bool isConnected;

  const LiveFeedbackTab({
    super.key,
    required this.deviceCommandService,
    this.deviceStreams,
    this.exerciseManager,
    this.isConnected = true, // Default to true for backward compatibility
  });

  @override
  State<LiveFeedbackTab> createState() => LiveFeedbackTabState();
}

// Make the state class public so we can access it from MainScreen
class LiveFeedbackTabState extends State<LiveFeedbackTab> with StreamMixin {
  // Session state
  bool _sessionActive = false;

  // Connection state tracking
  bool _isConnected = true;

  // Public getter for session state
  bool get isSessionActive => _sessionActive;

  // Parameter controls
  AudioConfig _audioConfig = AudioConfig.defaults();
  DeadzoneConfig _deadzoneConfig = DeadzoneConfig.pitchRoll(
    config: DeadzoneAxisConfig.adaptive(initSizeDeg: 4.0),
  );
  HomeConfig _homeConfig =
      const HomeConfig(); // Default: EMA mode, 30s time constant
  TimingConfig _timingConfig = const TimingConfig();
  int _latencyMs = 0;
  bool _audioEnabled = true;
  HapticConfig? _hapticConfig; // null = disabled (default)
  bool _deadzoneEnabled = true;
  bool _latencyEnabled = false; // Disabled by default

  // Session settings
  int _durationSeconds = 60; // Default 1 minute (60 seconds)
  int _countdownSec = 1;
  int _userId =
      0; // Default to 0 for default user (correlates with calibration)

  // Streaming configuration
  StreamMode _orientationStreaming = StreamMode.both();
  StreamMode _homePositionStreaming = StreamMode.both();
  StreamMode _deadzoneStreaming = StreamMode.both();

  // Metronome settings
  bool _metronomeEnabled = false;
  int _metronomePeriodMs = 4000;
  List<MetronomeBeat> _metronomeBeats = [
    const MetronomeBeat(atMs: 1000, toneHz: 200),
  ];

  // Home movement settings
  bool _homeMovementEnabled = false;
  HomeMovementConfig? _homeMovementConfig;

  // Session results
  Session? _lastCompletedSession;

  // Live tracking data (will be populated from parent or stream)
  final List<OrientationSample> _liveOrientationData = [];
  final List<HomePositionSample> _liveHomePositionData = [];
  final List<DeadzoneSample> _liveDeadzoneData = [];

  // Debounce timers for sliders (500ms delay)
  Timer? _sensitivityTimer;
  Timer? _deadZoneTimer;
  Timer? _latencyTimer;
  Timer? _hapticTimer;

  // No throttling - process all data in real-time
  bool _hasPendingOrientationUpdate = false;
  bool _hasPendingHomePositionUpdate = false;
  bool _hasPendingDeadzoneUpdate = false;

  // Current actual thresholds from device (for new deadzone config system)
  double? _currentPitchThreshold;
  double? _currentRollThreshold;
  double? _currentYawThreshold;

  StreamSubscription? _orientationSubscription;
  StreamSubscription? _homePositionSubscription;
  StreamSubscription? _deadzoneSubscription;

  void _scheduleUIUpdate() {
    if (!mounted) return;

    if (_hasPendingOrientationUpdate ||
        _hasPendingHomePositionUpdate ||
        _hasPendingDeadzoneUpdate) {
      setState(() {
        _hasPendingOrientationUpdate = false;
        _hasPendingHomePositionUpdate = false;
        _hasPendingDeadzoneUpdate = false;
      });
    }
  }

  @override
  void initState() {
    super.initState();

    // Initialize connection state
    _isConnected = widget.isConnected;

    // Listen to live orientation stream - process all data without throttling

    _orientationSubscription = widget.deviceStreams?.liveOrientationStream
        .listen((sample) {
          if (mounted && _sessionActive && _derivedLiveTrackingEnabled) {
            _liveOrientationData.add(sample);

            // Keep only last 100 samples for display
            if (_liveOrientationData.length > 100) {
              _liveOrientationData.removeAt(0);
            }

            _hasPendingOrientationUpdate = true;
            _scheduleUIUpdate();
          }
        });

    // Listen to live home position and deadzone streams
    _homePositionSubscription = widget.deviceStreams?.liveHomePositionStream
        .listen((sample) {
          if (mounted && _sessionActive) {
            _liveHomePositionData.add(sample);
            // Keep only last 100 samples
            if (_liveHomePositionData.length > 100) {
              _liveHomePositionData.removeAt(0);
            }
            _hasPendingHomePositionUpdate = true;
            _scheduleUIUpdate();
          }
        });

    _deadzoneSubscription = widget.deviceStreams?.liveDeadzoneStream.listen((
      sample,
    ) {
      if (mounted && _sessionActive) {
        _liveDeadzoneData.add(sample);
        // Keep only last 100 samples
        if (_liveDeadzoneData.length > 100) {
          _liveDeadzoneData.removeAt(0);
        }
        // Update current thresholds from latest sample
        _currentPitchThreshold = sample.pitchThreshold;
        _currentRollThreshold = sample.rollThreshold;
        _currentYawThreshold = sample.yawThreshold;

        _hasPendingDeadzoneUpdate = true;
        _scheduleUIUpdate();
      }
    });
  }

  @override
  void didUpdateWidget(LiveFeedbackTab oldWidget) {
    super.didUpdateWidget(oldWidget);

    // Update connection state when widget is updated
    if (oldWidget.isConnected != widget.isConnected) {
      setState(() {
        _isConnected = widget.isConnected;
      });

      // If disconnected during active session, stop the session
      if (!_isConnected && _sessionActive) {
        setState(() {
          _sessionActive = false;
          _liveOrientationData.clear();
        });
      }
    }
  }

  @override
  void dispose() {
    // Cancel all pending timers
    _sensitivityTimer?.cancel();
    _deadZoneTimer?.cancel();
    _latencyTimer?.cancel();
    _hapticTimer?.cancel();
    _orientationSubscription?.cancel();
    _homePositionSubscription?.cancel();
    _deadzoneSubscription?.cancel();
    super.dispose();
  }

  @override
  Widget build(BuildContext context) {
    return Stack(
      children: [
        // Main content
        Padding(
          padding: const EdgeInsets.all(16),
          child: Column(
            children: [
              // Session Control Card
              Card(
                child: Padding(
                  padding: const EdgeInsets.all(16),
                  child: Column(
                    crossAxisAlignment: CrossAxisAlignment.start,
                    children: [
                      Row(
                        children: [
                          const Text(
                            'Live Feedback Session',
                            style: TextStyle(
                              fontSize: 18,
                              fontWeight: FontWeight.bold,
                            ),
                          ),
                          const Spacer(),
                          ElevatedButton.icon(
                            onPressed: _sessionActive ? null : _startSession,
                            icon: const Icon(Icons.play_arrow, size: 16),
                            label: const Text('Start'),
                            style: ElevatedButton.styleFrom(
                              backgroundColor: Colors.green,
                              foregroundColor: Colors.white,
                              padding: const EdgeInsets.symmetric(
                                horizontal: 12,
                                vertical: 8,
                              ),
                            ),
                          ),
                          const SizedBox(width: 8),
                          ElevatedButton.icon(
                            onPressed: _sessionActive ? _stopSession : null,
                            icon: const Icon(Icons.stop, size: 16),
                            label: const Text('Stop'),
                            style: ElevatedButton.styleFrom(
                              backgroundColor: Colors.red,
                              foregroundColor: Colors.white,
                              padding: const EdgeInsets.symmetric(
                                horizontal: 12,
                                vertical: 8,
                              ),
                            ),
                          ),
                          const SizedBox(width: 8),
                          ElevatedButton.icon(
                            onPressed: _resetToDefaults,
                            icon: const Icon(Icons.refresh, size: 16),
                            label: const Text('Reset'),
                            style: ElevatedButton.styleFrom(
                              backgroundColor: Colors.orange,
                              foregroundColor: Colors.white,
                              padding: const EdgeInsets.symmetric(
                                horizontal: 12,
                                vertical: 8,
                              ),
                            ),
                          ),
                          if (_lastCompletedSession != null) ...[
                            const SizedBox(width: 8),
                            ElevatedButton.icon(
                              onPressed: _viewAnalysis,
                              icon: const Icon(Icons.analytics, size: 16),
                              label: const Text('View Analysis'),
                              style: ElevatedButton.styleFrom(
                                backgroundColor: Colors.blue,
                                foregroundColor: Colors.white,
                                padding: const EdgeInsets.symmetric(
                                  horizontal: 12,
                                  vertical: 8,
                                ),
                              ),
                            ),
                          ],
                        ],
                      ),
                    ],
                  ),
                ),
              ),
              const SizedBox(height: 16),

              // Live Parameters and Visualization
              Expanded(
                child: Row(
                  children: [
                    // Parameter Controls (Left side)
                    Expanded(
                      flex: 2,
                      child: Card(
                        child: Padding(
                          padding: const EdgeInsets.all(16),
                          child: SingleChildScrollView(
                            child: Column(
                              crossAxisAlignment: CrossAxisAlignment.start,
                              children: [
                                const Text(
                                  'Real-time Parameters',
                                  style: TextStyle(
                                    fontSize: 16,
                                    fontWeight: FontWeight.bold,
                                  ),
                                ),
                                const SizedBox(height: 16),

                                // Audio Enabled Toggle
                                SwitchListTile(
                                  title: const Text('Audio Enabled'),
                                  value: _audioEnabled,
                                  onChanged: (value) {
                                    setState(() {
                                      _audioEnabled = value;
                                    });
                                    if (_sessionActive) {
                                      _sendParameterCommand(
                                        'audio_enabled',
                                        value ? '1' : '0',
                                      );
                                    }
                                  },
                                ),

                                // Deadzone Enabled Toggle
                                SwitchListTile(
                                  title: const Text('Deadzone Enabled'),
                                  value: _deadzoneEnabled,
                                  onChanged: (value) {
                                    setState(() {
                                      _deadzoneEnabled = value;
                                    });
                                    if (_sessionActive) {
                                      if (value) {
                                        _sendDeadzoneConfig(_deadzoneConfig);
                                      } else {
                                        _disableDeadzone();
                                      }
                                    }
                                  },
                                ),

                                // Haptic Enabled Toggle
                                SwitchListTile(
                                  title: const Text('Haptic Enabled'),
                                  value: _hapticConfig != null,
                                  onChanged: (value) {
                                    setState(() {
                                      _hapticConfig = value
                                          ? HapticConfig.defaults()
                                          : null;
                                    });
                                    if (_sessionActive) {
                                      _sendHapticConfig(_hapticConfig);
                                    }
                                  },
                                ),

                                // Metronome Enabled Toggle
                                SwitchListTile(
                                  title: const Text('Metronome Enabled'),
                                  value: _metronomeEnabled,
                                  onChanged: !_sessionActive
                                      ? (value) {
                                          setState(() {
                                            _metronomeEnabled = value;
                                          });
                                        }
                                      : null,
                                ),

                                // Home Movement Enabled Toggle
                                SwitchListTile(
                                  title: const Text('Home Movement Enabled'),
                                  value: _homeMovementEnabled,
                                  onChanged: !_sessionActive
                                      ? (value) {
                                          setState(() {
                                            _homeMovementEnabled = value;
                                            if (value &&
                                                _homeMovementConfig == null) {
                                              _homeMovementConfig =
                                                  HomeMovementConfig.defaults();
                                            }
                                          });
                                        }
                                      : null,
                                ),

                                // Latency Enabled Toggle
                                SwitchListTile(
                                  title: const Text('Latency Enabled'),
                                  value: _latencyEnabled,
                                  onChanged: !_sessionActive
                                      ? (value) {
                                          setState(() {
                                            _latencyEnabled = value;
                                            if (!value) {
                                              _latencyMs = 0;
                                            }
                                          });
                                        }
                                      : null,
                                ),

                                const Divider(),

                                // Session Configuration
                                if (!_sessionActive) ...[
                                  const Text(
                                    'Session Configuration',
                                    style: TextStyle(
                                      fontWeight: FontWeight.w500,
                                    ),
                                  ),
                                  const SizedBox(height: 8),

                                  // Duration Slider
                                  Text(
                                    'Duration: ${_durationSeconds}s (${(_durationSeconds / 60).toStringAsFixed(1)}min)',
                                    style: const TextStyle(
                                      fontWeight: FontWeight.w500,
                                    ),
                                  ),
                                  Slider(
                                    value: _durationSeconds.toDouble(),
                                    min: 10,
                                    max: 240, // 4 minutes = 240 seconds
                                    divisions:
                                        23, // (240 - 10) / 10 = 23 divisions for 10-second steps
                                    onChanged: (value) {
                                      setState(() {
                                        _durationSeconds =
                                            (value / 10).round() *
                                            10; // Round to nearest 10 seconds
                                      });
                                    },
                                  ),
                                  const SizedBox(height: 8),

                                  // Countdown Configuration
                                  Row(
                                    children: [
                                      const Text('Countdown: '),
                                      const SizedBox(width: 8),
                                      SizedBox(
                                        width: 80,
                                        child: TextField(
                                          decoration: const InputDecoration(
                                            suffixText: 'sec',
                                            border: OutlineInputBorder(),
                                            hintText: '0',
                                            contentPadding:
                                                EdgeInsets.symmetric(
                                                  horizontal: 8,
                                                  vertical: 4,
                                                ),
                                          ),
                                          keyboardType: TextInputType.number,
                                          onChanged: (value) {
                                            _countdownSec =
                                                int.tryParse(value) ?? 0;
                                          },
                                          controller: TextEditingController(
                                            text: _countdownSec.toString(),
                                          ),
                                        ),
                                      ),
                                      const SizedBox(width: 8),
                                      const Text(
                                        '(0 = no countdown)',
                                        style: TextStyle(
                                          fontSize: 12,
                                          color: Colors.grey,
                                        ),
                                      ),
                                    ],
                                  ),
                                  const SizedBox(height: 16),

                                  // User ID Configuration
                                  Row(
                                    children: [
                                      const Text('User ID: '),
                                      const SizedBox(width: 8),
                                      SizedBox(
                                        width: 80,
                                        child: TextField(
                                          decoration: const InputDecoration(
                                            border: OutlineInputBorder(),
                                            hintText: '0',
                                            contentPadding:
                                                EdgeInsets.symmetric(
                                                  horizontal: 8,
                                                  vertical: 4,
                                                ),
                                          ),
                                          keyboardType: TextInputType.number,
                                          onChanged: (value) {
                                            final parsed = int.tryParse(value);
                                            if (parsed != null && parsed >= 0) {
                                              setState(() {
                                                _userId = parsed;
                                              });
                                            }
                                          },
                                          controller: TextEditingController(
                                            text: _userId.toString(),
                                          ),
                                        ),
                                      ),
                                      const SizedBox(width: 8),
                                      const Text(
                                        '(0 = default user)',
                                        style: TextStyle(
                                          fontSize: 12,
                                          color: Colors.grey,
                                        ),
                                      ),
                                    ],
                                  ),
                                  const SizedBox(height: 16),

                                  const Divider(),

                                  // Streaming Configuration
                                  const Text(
                                    'Data Streaming Configuration',
                                    style: TextStyle(
                                      fontWeight: FontWeight.w500,
                                    ),
                                  ),
                                  const SizedBox(height: 8),

                                  // Orientation Stream
                                  StreamModeConfigRow(
                                    label: 'Orientation Data:',
                                    value: _orientationStreaming,
                                    onChanged: (value) {
                                      setState(() {
                                        _orientationStreaming = value;
                                      });
                                    },
                                    enabled: !_sessionActive,
                                  ),
                                  const SizedBox(height: 8),

                                  // Home Position Stream
                                  StreamModeConfigRow(
                                    label: 'Home Position Data:',
                                    value: _homePositionStreaming,
                                    onChanged: (value) {
                                      setState(() {
                                        _homePositionStreaming = value;
                                      });
                                    },
                                    enabled: !_sessionActive,
                                  ),
                                  const SizedBox(height: 8),

                                  // Deadzone Stream
                                  StreamModeConfigRow(
                                    label: 'Deadzone Data:',
                                    value: _deadzoneStreaming,
                                    onChanged: (value) {
                                      setState(() {
                                        _deadzoneStreaming = value;
                                      });
                                    },
                                    enabled: !_sessionActive,
                                  ),
                                  const SizedBox(height: 16),

                                  const Divider(),
                                ],

                                // Audio Configuration Panel
                                if (_audioEnabled) ...[
                                  ExpansionTile(
                                    title: const Text('Audio Configuration'),
                                    initiallyExpanded: false,
                                    tilePadding: EdgeInsets.zero,
                                    children: [
                                      AudioConfigPanel(
                                        config: _audioConfig,
                                        enabled: !_sessionActive,
                                        onConfigChanged: (config) {
                                          setState(() {
                                            _audioConfig = config;
                                          });
                                          if (_sessionActive) {
                                            _debouncedSendParameter(
                                              'audio.gain',
                                              config.gain.toStringAsFixed(2),
                                              _sensitivityTimer,
                                              (timer) =>
                                                  _sensitivityTimer = timer,
                                            );
                                          }
                                        },
                                      ),
                                    ],
                                  ),

                                  // Timing Configuration Panel
                                  ExpansionTile(
                                    title: const Text('Timing Configuration'),
                                    initiallyExpanded: false,
                                    tilePadding: EdgeInsets.zero,
                                    children: [
                                      TimingConfigPanel(
                                        config: _timingConfig,
                                        onConfigChanged: (config) {
                                          setState(() {
                                            _timingConfig = config;
                                          });
                                          // Note: Timing settings cannot be changed during active session
                                          // They are only applied when starting a new session
                                        },
                                      ),
                                    ],
                                  ),

                                  // Deadzone Configuration Panel
                                  ExpansionTile(
                                    title: const Text('Deadzone Configuration'),
                                    initiallyExpanded: false,
                                    tilePadding: EdgeInsets.zero,
                                    children: [
                                      DeadzoneConfigPanel(
                                        config: _deadzoneConfig,
                                        onConfigChanged: (config) {
                                          setState(() {
                                            _deadzoneConfig = config;
                                          });
                                          // If session is active, send updated config to device
                                          if (_sessionActive) {
                                            _sendDeadzoneConfig(config);
                                          }
                                        },
                                        showVarianceTracking: true,
                                      ),
                                    ],
                                  ),

                                  // Haptic Configuration Panel (only show when haptic is enabled)
                                  if (_hapticConfig != null)
                                    ExpansionTile(
                                      title: const Text('Haptic Configuration'),
                                      initiallyExpanded: false,
                                      tilePadding: EdgeInsets.zero,
                                      children: [
                                        HapticConfigPanel(
                                          config: _hapticConfig,
                                          enabled: true,
                                          showEnableToggle:
                                              false, // Parent manages enable state
                                          onConfigChanged: (config) {
                                            setState(() {
                                              _hapticConfig = config;
                                            });
                                            if (_sessionActive) {
                                              _sendHapticConfig(config);
                                            }
                                          },
                                        ),
                                      ],
                                    ),

                                  // Home Position Configuration Panel
                                  ExpansionTile(
                                    title: const Text(
                                      'Home Position Configuration',
                                    ),
                                    initiallyExpanded: false,
                                    tilePadding: EdgeInsets.zero,
                                    children: [
                                      HomeConfigPanel(
                                        config: _homeConfig,
                                        sessionActive: _sessionActive,
                                        onConfigChanged: (config) {
                                          setState(() {
                                            _homeConfig = config;
                                          });
                                          // If session is active, send updated config parameters to device
                                          if (_sessionActive) {
                                            _sendHomeConfigParameters(config);
                                          }
                                        },
                                      ),
                                    ],
                                  ),

                                  // Latency Slider (only show when latency is enabled)
                                  if (_latencyEnabled)
                                    ExpansionTile(
                                      title: Text(
                                        'Audio Latency: ${_latencyMs}ms',
                                      ),
                                      initiallyExpanded: false,
                                      tilePadding: EdgeInsets.zero,
                                      children: [
                                        Slider(
                                          value: _latencyMs.toDouble(),
                                          min: 0,
                                          max: 500,
                                          divisions: 50,
                                          onChanged: (value) {
                                            setState(() {
                                              _latencyMs = value.round();
                                            });
                                            if (_sessionActive) {
                                              _debouncedSendParameter(
                                                'latency_ms',
                                                _latencyMs.toString(),
                                                _latencyTimer,
                                                (timer) =>
                                                    _latencyTimer = timer,
                                              );
                                            }
                                          },
                                        ),
                                      ],
                                    ),
                                ],

                                // Metronome Configuration (only show when metronome is enabled)
                                if (_metronomeEnabled && !_sessionActive) ...[
                                  ExpansionTile(
                                    title: const Text('Metronome Settings'),
                                    initiallyExpanded: false,
                                    tilePadding: EdgeInsets.zero,
                                    children: [
                                      const SizedBox(height: 8),
                                      TextField(
                                        decoration: const InputDecoration(
                                          labelText: 'Period (ms)',
                                          border: OutlineInputBorder(),
                                          hintText:
                                              'Total cycle duration in milliseconds',
                                          contentPadding: EdgeInsets.symmetric(
                                            horizontal: 12,
                                            vertical: 8,
                                          ),
                                        ),
                                        keyboardType: TextInputType.number,
                                        controller: TextEditingController(
                                          text: _metronomePeriodMs.toString(),
                                        ),
                                        onChanged: (value) {
                                          _metronomePeriodMs =
                                              int.tryParse(value) ?? 4000;
                                        },
                                      ),
                                      const SizedBox(height: 16),

                                      // Markers section
                                      Row(
                                        children: [
                                          const Text(
                                            'Markers',
                                            style: TextStyle(
                                              fontSize: 14,
                                              fontWeight: FontWeight.w500,
                                            ),
                                          ),
                                          const Spacer(),
                                          Text(
                                            '${_metronomeBeats.length}/4',
                                            style: const TextStyle(
                                              color: Colors.grey,
                                              fontSize: 12,
                                            ),
                                          ),
                                        ],
                                      ),
                                      const SizedBox(height: 8),

                                      // Display markers
                                      ..._metronomeBeats.asMap().entries.map((
                                        entry,
                                      ) {
                                        final index = entry.key;
                                        final marker = entry.value;
                                        return Card(
                                          margin: const EdgeInsets.only(
                                            bottom: 8,
                                          ),
                                          child: Padding(
                                            padding: const EdgeInsets.all(12),
                                            child: Row(
                                              children: [
                                                Expanded(
                                                  child: Column(
                                                    crossAxisAlignment:
                                                        CrossAxisAlignment
                                                            .start,
                                                    children: [
                                                      Text(
                                                        'Marker ${index + 1}',
                                                        style: const TextStyle(
                                                          fontWeight:
                                                              FontWeight.w500,
                                                          fontSize: 12,
                                                        ),
                                                      ),
                                                      const SizedBox(height: 8),
                                                      Row(
                                                        children: [
                                                          Expanded(
                                                            child: TextField(
                                                              decoration: const InputDecoration(
                                                                labelText:
                                                                    'Time (ms)',
                                                                border:
                                                                    OutlineInputBorder(),
                                                                isDense: true,
                                                                contentPadding:
                                                                    EdgeInsets.symmetric(
                                                                      horizontal:
                                                                          8,
                                                                      vertical:
                                                                          4,
                                                                    ),
                                                              ),
                                                              keyboardType:
                                                                  TextInputType
                                                                      .number,
                                                              controller:
                                                                  TextEditingController(
                                                                    text: marker
                                                                        .atMs
                                                                        .toString(),
                                                                  ),
                                                              onChanged: (value) {
                                                                final newTime =
                                                                    int.tryParse(
                                                                      value,
                                                                    ) ??
                                                                    1000;
                                                                setState(() {
                                                                  _metronomeBeats[index] = MetronomeBeat(
                                                                    atMs:
                                                                        newTime,
                                                                    toneHz: _metronomeBeats[index]
                                                                        .toneHz,
                                                                    durationMs:
                                                                        _metronomeBeats[index]
                                                                            .durationMs,
                                                                  );
                                                                });
                                                              },
                                                            ),
                                                          ),
                                                          const SizedBox(
                                                            width: 8,
                                                          ),
                                                          Expanded(
                                                            child: TextField(
                                                              decoration: const InputDecoration(
                                                                labelText:
                                                                    'Freq (Hz)',
                                                                border:
                                                                    OutlineInputBorder(),
                                                                isDense: true,
                                                                contentPadding:
                                                                    EdgeInsets.symmetric(
                                                                      horizontal:
                                                                          8,
                                                                      vertical:
                                                                          4,
                                                                    ),
                                                              ),
                                                              keyboardType:
                                                                  TextInputType
                                                                      .number,
                                                              controller:
                                                                  TextEditingController(
                                                                    text: marker
                                                                        .toneHz
                                                                        .toString(),
                                                                  ),
                                                              onChanged: (value) {
                                                                final newFrequency =
                                                                    double.tryParse(
                                                                      value,
                                                                    ) ??
                                                                    200;
                                                                setState(() {
                                                                  _metronomeBeats[index] = MetronomeBeat(
                                                                    atMs: _metronomeBeats[index]
                                                                        .atMs,
                                                                    toneHz:
                                                                        newFrequency,
                                                                    durationMs:
                                                                        _metronomeBeats[index]
                                                                            .durationMs,
                                                                  );
                                                                });
                                                              },
                                                            ),
                                                          ),
                                                          const SizedBox(
                                                            width: 8,
                                                          ),
                                                          Expanded(
                                                            child: TextField(
                                                              decoration: const InputDecoration(
                                                                labelText:
                                                                    'Duration (ms)',
                                                                border:
                                                                    OutlineInputBorder(),
                                                                isDense: true,
                                                                contentPadding:
                                                                    EdgeInsets.symmetric(
                                                                      horizontal:
                                                                          8,
                                                                      vertical:
                                                                          4,
                                                                    ),
                                                              ),
                                                              keyboardType:
                                                                  TextInputType
                                                                      .number,
                                                              controller:
                                                                  TextEditingController(
                                                                    text: marker
                                                                        .durationMs
                                                                        .toString(),
                                                                  ),
                                                              onChanged: (value) {
                                                                final newDuration =
                                                                    int.tryParse(
                                                                      value,
                                                                    ) ??
                                                                    100;
                                                                setState(() {
                                                                  _metronomeBeats[index] = MetronomeBeat(
                                                                    atMs: _metronomeBeats[index]
                                                                        .atMs,
                                                                    toneHz: _metronomeBeats[index]
                                                                        .toneHz,
                                                                    durationMs:
                                                                        newDuration,
                                                                  );
                                                                });
                                                              },
                                                            ),
                                                          ),
                                                        ],
                                                      ),
                                                    ],
                                                  ),
                                                ),
                                                IconButton(
                                                  onPressed:
                                                      _metronomeBeats.length > 1
                                                      ? () {
                                                          setState(() {
                                                            _metronomeBeats
                                                                .removeAt(
                                                                  index,
                                                                );
                                                          });
                                                        }
                                                      : null,
                                                  icon: const Icon(
                                                    Icons.delete,
                                                    color: Colors.red,
                                                    size: 18,
                                                  ),
                                                  tooltip: 'Delete marker',
                                                ),
                                              ],
                                            ),
                                          ),
                                        );
                                      }),

                                      const SizedBox(height: 8),
                                      Row(
                                        children: [
                                          ElevatedButton.icon(
                                            onPressed:
                                                _metronomeBeats.length < 4
                                                ? () {
                                                    setState(() {
                                                      _metronomeBeats.add(
                                                        const MetronomeBeat(
                                                          atMs: 1000,
                                                          toneHz: 200,
                                                        ),
                                                      );
                                                    });
                                                  }
                                                : null,
                                            icon: const Icon(
                                              Icons.add,
                                              size: 16,
                                            ),
                                            label: const Text('Add Marker'),
                                            style: ElevatedButton.styleFrom(
                                              padding:
                                                  const EdgeInsets.symmetric(
                                                    horizontal: 12,
                                                    vertical: 8,
                                                  ),
                                            ),
                                          ),
                                          const SizedBox(width: 8),
                                          if (_metronomeBeats.length < 4)
                                            Expanded(
                                              child: Text(
                                                'Add ${4 - _metronomeBeats.length} more',
                                                style: const TextStyle(
                                                  color: Colors.grey,
                                                  fontSize: 11,
                                                ),
                                              ),
                                            ),
                                        ],
                                      ),
                                    ],
                                  ),
                                ],

                                // Home Movement Configuration (only show when enabled)
                                if (_homeMovementEnabled &&
                                    !_sessionActive) ...[
                                  ExpansionTile(
                                    title: const Text(
                                      'Home Movement Configuration',
                                    ),
                                    initiallyExpanded: false,
                                    tilePadding: EdgeInsets.zero,
                                    children: [
                                      HomeMovementConfigPanel(
                                        config: _homeMovementConfig,
                                        sessionActive: _sessionActive,
                                        onConfigChanged: (config) {
                                          setState(() {
                                            _homeMovementConfig = config;
                                          });
                                        },
                                      ),
                                    ],
                                  ),
                                ],

                                // Home Position Button (always accessible)
                                const Text(
                                  'Device Control',
                                  style: TextStyle(fontWeight: FontWeight.w500),
                                ),
                                const SizedBox(height: 8),
                                SizedBox(
                                  width: double.infinity,
                                  child: ElevatedButton.icon(
                                    onPressed: _setHomePosition,
                                    icon: const Icon(Icons.home, size: 18),
                                    label: const Text('Set Home Position'),
                                    style: ElevatedButton.styleFrom(
                                      backgroundColor: Colors.deepPurple,
                                      foregroundColor: Colors.white,
                                      padding: const EdgeInsets.symmetric(
                                        vertical: 12,
                                      ),
                                    ),
                                  ),
                                ),
                              ],
                            ),
                          ),
                        ),
                      ),
                    ),

                    const SizedBox(width: 16),

                    // Live Visualization (Right side)
                    Expanded(
                      flex: 3,
                      child: Card(
                        child: Padding(
                          padding: const EdgeInsets.all(16),
                          child: Column(
                            crossAxisAlignment: CrossAxisAlignment.start,
                            children: [
                              Row(
                                children: [
                                  const Text(
                                    'Live Orientation Tracking',
                                    style: TextStyle(
                                      fontSize: 16,
                                      fontWeight: FontWeight.bold,
                                    ),
                                  ),
                                  const Spacer(),
                                  if (_sessionActive &&
                                      _derivedLiveTrackingEnabled)
                                    Container(
                                      width: 12,
                                      height: 12,
                                      decoration: const BoxDecoration(
                                        color: Colors.green,
                                        shape: BoxShape.circle,
                                      ),
                                    ),
                                ],
                              ),
                              const SizedBox(height: 16),

                              // Live Tracking Widget with tabs for different visualizations
                              Expanded(
                                child: DefaultTabController(
                                  length: 4,
                                  child: Column(
                                    children: [
                                      TabBar(
                                        tabs: const [
                                          Tab(text: 'Orientation'),
                                          Tab(text: 'Home Position'),
                                          Tab(text: 'Movement'),
                                          Tab(text: 'Deadzone'),
                                        ],
                                        indicatorColor: Theme.of(
                                          context,
                                        ).primaryColor,
                                        labelColor: Theme.of(
                                          context,
                                        ).primaryColor,
                                        unselectedLabelColor: Colors.grey,
                                      ),
                                      Expanded(
                                        child: TabBarView(
                                          children: [
                                            // Orientation tracking tab
                                            Builder(
                                              builder: (context) {
                                                return (_sessionActive &&
                                                            _derivedLiveTrackingEnabled) ||
                                                        _liveOrientationData
                                                            .isNotEmpty
                                                    ? RepaintBoundary(
                                                        child: LiveTrackingWidget(
                                                          data:
                                                              _liveOrientationData,
                                                          maxDataPoints: 100,
                                                          deadzoneConfig:
                                                              _deadzoneConfig,
                                                          currentPitchThreshold:
                                                              _currentPitchThreshold,
                                                          currentRollThreshold:
                                                              _currentRollThreshold,
                                                          currentYawThreshold:
                                                              _currentYawThreshold,
                                                          movementPitchOffset:
                                                              _liveHomePositionData
                                                                  .isNotEmpty
                                                              ? _liveHomePositionData
                                                                    .last
                                                                    .movePitchOffset
                                                              : null,
                                                          movementRollOffset:
                                                              _liveHomePositionData
                                                                  .isNotEmpty
                                                              ? _liveHomePositionData
                                                                    .last
                                                                    .moveRollOffset
                                                              : null,
                                                        ),
                                                      )
                                                    : _buildPlaceholder(
                                                        _sessionActive,
                                                        _derivedLiveTrackingEnabled,
                                                        'Waiting for tracking data...',
                                                        'Live tracking disabled',
                                                        'Start session to see live tracking',
                                                      );
                                              },
                                            ),
                                            // Home position tab
                                            _sessionActive &&
                                                    _liveHomePositionData
                                                        .isNotEmpty
                                                ? LiveHomePositionWidget(
                                                    data: _liveHomePositionData,
                                                    maxDataPoints: 100,
                                                  )
                                                : _buildPlaceholder(
                                                    _sessionActive,
                                                    true,
                                                    'Waiting for home position data...',
                                                    'Home position tracking disabled',
                                                    'Start session to see home position tracking',
                                                  ),
                                            // Movement tab
                                            _sessionActive &&
                                                    _liveHomePositionData
                                                        .isNotEmpty
                                                ? LiveHomeMovementWidget(
                                                    data: _liveHomePositionData,
                                                    maxDataPoints: 100,
                                                  )
                                                : _buildPlaceholder(
                                                    _sessionActive,
                                                    true,
                                                    'Waiting for movement data...',
                                                    'Movement tracking disabled',
                                                    'Start session to see movement tracking',
                                                  ),
                                            // Deadzone tab
                                            _sessionActive &&
                                                    _liveDeadzoneData.isNotEmpty
                                                ? LiveDeadzoneWidget(
                                                    data: _liveDeadzoneData,
                                                    maxDataPoints: 100,
                                                  )
                                                : _buildPlaceholder(
                                                    _sessionActive,
                                                    true,
                                                    'Waiting for deadzone data...',
                                                    'Deadzone tracking disabled',
                                                    'Start session to see deadzone tracking',
                                                  ),
                                          ],
                                        ),
                                      ),
                                    ],
                                  ),
                                ),
                              ),
                            ],
                          ),
                        ),
                      ),
                    ),
                  ],
                ),
              ),
            ],
          ),
        ),

        // Disconnected state overlay
        if (!_isConnected)
          Container(
            color: Colors.black.withValues(alpha: 0.7),
            child: Center(
              child: Card(
                margin: const EdgeInsets.all(32),
                child: Padding(
                  padding: const EdgeInsets.all(24),
                  child: Column(
                    mainAxisSize: MainAxisSize.min,
                    children: [
                      const Icon(
                        Icons.settings_input_component_outlined,
                        size: 64,
                        color: Colors.grey,
                      ),
                      const SizedBox(height: 16),
                      const Text(
                        'Live Feedback',
                        style: TextStyle(
                          fontSize: 24,
                          fontWeight: FontWeight.bold,
                        ),
                      ),
                      const SizedBox(height: 8),
                      const Text(
                        'Real-time balance feedback and control',
                        style: TextStyle(color: Colors.grey),
                      ),
                      const SizedBox(height: 16),
                      const Text(
                        'Device not connected',
                        style: TextStyle(
                          fontSize: 16,
                          fontWeight: FontWeight.w500,
                        ),
                      ),
                      const SizedBox(height: 8),
                      const Text(
                        'Connect to a VestiCore device to use live feedback controls.\nYour configuration settings have been preserved.',
                        textAlign: TextAlign.center,
                        style: TextStyle(color: Colors.grey),
                      ),
                    ],
                  ),
                ),
              ),
            ),
          ),
      ],
    );
  }

  Future<void> _startSession() async {
    if (!_isConnected) {
      _showSnackBar(
        'Device not connected. Please connect to a device first.',
        Colors.red,
      );
      return;
    }

    // Create exercise configuration with user-defined duration
    final config = ExerciseConfig(
      name: 'Live Feedback Session',
      description:
          'Live session with real-time parameter control (${_durationSeconds}s)',
      userId: _userId, // User ID for baseline home position correlation
      countdownSec: _countdownSec,
      homeConfig: _homeConfig, // Include home position configuration
      timing: _timingConfig,
      segments: [
        ExerciseSegment(
          maxDurationMs:
              _durationSeconds * 1000, // Convert seconds to milliseconds
          audioConfig: _audioEnabled ? _audioConfig : null,
          deadzoneConfig: _deadzoneEnabled ? _deadzoneConfig : null,
          latencyMs: _latencyEnabled ? _latencyMs : 0,
          hapticConfig: _hapticConfig,
          streamingConfig: StreamingConfig(
            orientation: _orientationStreaming,
            homePosition: _homePositionStreaming,
            deadzone: _deadzoneStreaming,
          ),
          metronomeEnabled: _metronomeEnabled,
          metronomeConfig: _metronomeEnabled && _metronomeBeats.isNotEmpty
              ? MetronomeConfig(
                  periodMs: _metronomePeriodMs,
                  beats: _metronomeBeats,
                )
              : null,
          homeMovementConfig: _homeMovementEnabled ? _homeMovementConfig : null,
        ),
      ],
    );

    final jsonString = config.toJsonString();
    final command = Command(
      type: CommandType.jsonExercise,
      parameters: {'json': jsonString},
    );

    final success = await widget.deviceCommandService.sendCommand(command);

    if (success) {
      setState(() {
        _sessionActive = true;
      });

      debugService.logStreaming(
        'Live feedback session started successfully - sessionActive=true',
        level: DebugService.infoLevel,
      );

      _showSnackBar('Live feedback session started!', Colors.green);
    } else {
      debugService.logStreaming(
        'Failed to start live feedback session',
        level: DebugService.warningLevel,
      );
      _showSnackBar('Failed to start session - check connection', Colors.red);
    }
  }

  Future<void> _stopSession() async {
    final command = Command(type: CommandType.stop);
    final success = await widget.deviceCommandService.sendCommand(command);

    setState(() {
      _sessionActive = false;
      _liveOrientationData.clear();
      _liveHomePositionData.clear();
      _liveDeadzoneData.clear();
      // Don't clear _lastCompletedSession here as it might have been set by onSessionCompleted
    });

    _showSnackBar(
      success
          ? 'Session stopped'
          : 'Stop command sent (device may be disconnected)',
      success ? Colors.orange : Colors.red,
    );
  }

  void _resetToDefaults() {
    setState(() {
      _audioConfig = AudioConfig.defaults();
      _deadzoneConfig = DeadzoneConfig.pitchRoll(
        config: DeadzoneAxisConfig.adaptive(initSizeDeg: 4.0),
      );
      _latencyMs = 0;
      _audioEnabled = true;
      _hapticConfig = null;
      _durationSeconds = 60;
      _countdownSec = 1;
      _lastCompletedSession = null;

      // Reset streaming configuration to defaults
      _orientationStreaming = StreamMode.both();
      _homePositionStreaming = StreamMode.both();
      _deadzoneStreaming = StreamMode.both();

      // Reset metronome settings
      _metronomeEnabled = false;
      _metronomePeriodMs = 4000;
      _metronomeBeats = [const MetronomeBeat(atMs: 1000, toneHz: 200)];

      // Reset home movement settings
      _homeMovementEnabled = false;
      _homeMovementConfig = null;
    });

    // If session is active, send reset commands
    if (_sessionActive) {
      _sendParameterCommand('sensitivity', '1.0');
      _sendDeadzoneConfig(_deadzoneConfig);
      _sendParameterCommand('audio_mode', 'linear');
      _sendParameterCommand('latency_ms', '0');
      _sendParameterCommand('audio_enabled', '1');
      _sendHapticConfig(_hapticConfig);
    }

    _showSnackBar('Parameters reset to defaults', Colors.blue);
  }

  Future<void> _setHomePosition() async {
    if (!_isConnected) {
      _showSnackBar('Device not connected', Colors.red);
      return;
    }

    final success = await widget.deviceCommandService.setHomePosition();

    if (success) {
      _showSnackBar('Home position set successfully', Colors.green);
    } else {
      _showSnackBar('Failed to set home position', Colors.red);
    }
  }

  Future<void> _sendParameterCommand(String parameter, String value) async {
    if (!_isConnected) {
      _showSnackBar('Device not connected', Colors.red);
      return;
    }

    final success = await widget.deviceCommandService.setParameter(
      parameter,
      value,
    );

    if (success) {
      _showSnackBar('Parameter $parameter updated to $value', Colors.green);
    } else {
      _showSnackBar('Failed to update parameter', Colors.red);
    }
  }

  Future<void> _sendDeadzoneConfig(DeadzoneConfig config) async {
    if (!widget.isConnected) {
      _showSnackBar('Device not connected', Colors.red);
      return;
    }

    final success = await widget.deviceCommandService.setDeadzoneConfig(config);

    if (success) {
      _showSnackBar('Deadzone configuration updated', Colors.green);
    } else {
      _showSnackBar('Failed to update deadzone configuration', Colors.red);
    }
  }

  Future<void> _disableDeadzone() async {
    if (!widget.isConnected) {
      _showSnackBar('Device not connected', Colors.red);
      return;
    }

    final disabledConfig = DeadzoneConfig.disabled();
    final success = await widget.deviceCommandService.setDeadzoneConfig(
      disabledConfig,
    );

    if (success) {
      _showSnackBar('Deadzone disabled', Colors.green);
    } else {
      _showSnackBar('Failed to disable deadzone', Colors.red);
    }
  }

  Future<void> _sendHomeConfigParameters(HomeConfig config) async {
    if (!widget.isConnected) {
      _showSnackBar('Device not connected', Colors.red);
      return;
    }

    // Send individual home config parameters using set commands
    // The device firmware supports runtime parameter updates via "set home.*"
    await _sendParameterCommand(
      'home.homing_contribution_norm',
      config.homingContributionNorm.toStringAsFixed(2),
    );
    await _sendParameterCommand(
      'home.baseline_contribution_norm',
      config.baselineContributionNorm.toStringAsFixed(2),
    );
    await _sendParameterCommand(
      'home.adaptation_mode',
      config.adaptationMode.toJsonString(),
    );
    await _sendParameterCommand('home.ema_tc_ms', config.emaTcMs.toString());

    debugService.logStreaming(
      'Home configuration sent: ${config.toString()}',
      level: DebugService.infoLevel,
    );
  }

  /// Send haptic configuration to device with debouncing
  Future<void> _sendHapticConfig(HapticConfig? config) async {
    if (!widget.isConnected) {
      _showSnackBar('Device not connected', Colors.red);
      return;
    }

    // Cancel existing timer
    _hapticTimer?.cancel();

    // Debounce the send
    _hapticTimer = Timer(const Duration(milliseconds: 300), () async {
      bool success;
      if (config != null) {
        success = await widget.deviceCommandService.setHapticConfig(config);
      } else {
        success = await widget.deviceCommandService.disableHaptic();
      }

      if (success) {
        debugService.logStreaming(
          'Haptic configuration sent: ${config?.toString() ?? "disabled"}',
          level: DebugService.infoLevel,
        );
      } else {
        _showSnackBar('Failed to update haptic configuration', Colors.red);
      }
    });
  }

  void _debouncedSendParameter(
    String parameter,
    String value,
    Timer? currentTimer,
    Function(Timer?) updateTimer,
  ) {
    // Cancel existing timer if any
    currentTimer?.cancel();

    // Create new timer with 500ms delay
    final newTimer = Timer(const Duration(milliseconds: 500), () {
      _sendParameterCommand(parameter, value);
    });

    // Update the timer reference
    updateTimer(newTimer);
  }

  void _showSnackBar(String message, Color color) {
    if (mounted) {
      ScaffoldMessenger.of(context).showSnackBar(
        SnackBar(
          content: Text(message),
          backgroundColor: color,
          duration: const Duration(seconds: 2),
        ),
      );
    }
  }

  // Method to update live tracking data from parent
  void updateLiveTrackingData(List<OrientationSample> data) {
    if (mounted && _sessionActive && _derivedLiveTrackingEnabled) {
      setState(() {
        _liveOrientationData.clear();
        _liveOrientationData.addAll(data);
      });
    }
  }

  // Method to handle session completion with recorded data
  void onSessionCompleted(Session? session) {
    if (mounted && session != null && _derivedCollectDataEnabled) {
      setState(() {
        _lastCompletedSession = session;
        _sessionActive = false;
      });
      _showSnackBar(
        'Session completed! Data ready for analysis.',
        Colors.green,
      );
    }
  }

  // Method to handle exercise start initiated by device
  void onExerciseStartedByDevice() {
    debugService.logStreaming(
      'onExerciseStartedByDevice called - mounted=$mounted, sessionActive=$_sessionActive',
      level: DebugService.infoLevel,
    );

    if (mounted && !_sessionActive) {
      setState(() {
        _sessionActive = true;
        _liveOrientationData.clear();
        _liveHomePositionData.clear();
        _liveDeadzoneData.clear();
      });

      debugService.logStreaming(
        'Exercise started by device - session now active',
        level: DebugService.infoLevel,
      );

      _showSnackBar('Exercise started by device', Colors.green);
    }
  }

  // Method to handle exercise end initiated by device
  void onExerciseEndedByDevice() {
    if (mounted && _sessionActive) {
      setState(() {
        _sessionActive = false;
        _liveOrientationData.clear();
        _liveHomePositionData.clear();
        _liveDeadzoneData.clear();
      });
      _showSnackBar('Exercise ended by device', Colors.orange);
    }
  }

  // Navigate to analysis screen
  void _viewAnalysis() {
    if (_lastCompletedSession != null) {
      Navigator.push(
        context,
        MaterialPageRoute(
          builder: (context) => AnalysisScreen(
            session: _lastCompletedSession!,
            allSessions: [_lastCompletedSession!],
            currentSessionIndex: 0,
          ),
        ),
      );
    }
  }

  // Public getters for real-time thresholds
  double? get currentPitchThreshold => _currentPitchThreshold;
  double? get currentRollThreshold => _currentRollThreshold;

  // Public getter for current deadzone value (for compatibility with control screen)
  // Returns the average of effective thresholds
  double get currentDeadZone {
    final (pitchThreshold, rollThreshold) = _deadzoneConfig
        .getEffectiveThresholds();
    return (pitchThreshold + rollThreshold) / 2.0;
  }

  // Derived values from streaming configuration for backward compatibility
  bool get _derivedLiveTrackingEnabled => _orientationStreaming.isActive;
  bool get _derivedCollectDataEnabled =>
      _orientationStreaming.record ||
      _homePositionStreaming.record ||
      _deadzoneStreaming.record;

  Widget _buildPlaceholder(
    bool sessionActive,
    bool featureEnabled,
    String waitingText,
    String disabledText,
    String notStartedText,
  ) {
    return Container(
      decoration: BoxDecoration(
        border: Border.all(color: Colors.grey.shade300),
        borderRadius: BorderRadius.circular(8),
      ),
      child: Center(
        child: Column(
          mainAxisAlignment: MainAxisAlignment.center,
          children: [
            Icon(
              sessionActive
                  ? (featureEnabled
                        ? Icons.hourglass_empty
                        : Icons.visibility_off)
                  : Icons.play_circle_outline,
              size: 48,
              color: Colors.grey.shade400,
            ),
            const SizedBox(height: 16),
            Text(
              sessionActive
                  ? (featureEnabled ? waitingText : disabledText)
                  : notStartedText,
              style: TextStyle(color: Colors.grey.shade600, fontSize: 16),
              textAlign: TextAlign.center,
            ),
          ],
        ),
      ),
    );
  }

  // Method to update live data streams from parent if needed
  void updateLiveHomePositionData(List<HomePositionSample> data) {
    if (mounted && _sessionActive) {
      setState(() {
        _liveHomePositionData.clear();
        _liveHomePositionData.addAll(data);
      });
    }
  }

  void updateLiveDeadzoneData(List<DeadzoneSample> data) {
    if (mounted && _sessionActive) {
      setState(() {
        _liveDeadzoneData.clear();
        _liveDeadzoneData.addAll(data);
      });
    }
  }
}
