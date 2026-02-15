import 'package:flutter/material.dart';
import 'package:app/models/exercise_config.dart';
import 'package:app/models/stream_mode.dart';
import 'package:app/models/deadzone_config.dart';
import 'package:app/models/end_conditions/end_event.dart';
import 'package:app/models/home_movement_config.dart';
import 'package:app/widgets/console/deadzone_config_panel.dart';
import 'package:app/widgets/console/end_event_configuration_widget.dart';
import 'package:app/widgets/console/audio_config_panel.dart';
import 'package:app/widgets/console/haptic_config_panel.dart';
import 'package:app/widgets/console/home_movement_config_panel.dart';

class ModeEditorScreen extends StatefulWidget {
  final ExerciseSegment? mode;

  const ModeEditorScreen({super.key, this.mode});

  @override
  State<ModeEditorScreen> createState() => _ModeEditorScreenState();
}

class _ModeEditorScreenState extends State<ModeEditorScreen> {
  late int _durationMs;
  late int _latencyMs;

  // Audio state
  late bool _audioEnabled;
  late AudioConfig _audioConfig;

  // Haptic state
  late HapticConfig? _hapticConfig;

  // Deadzone state
  late bool _deadzoneEnabled;
  late DeadzoneConfig _deadzoneConfig;

  // End events state
  late bool _endEventsEnabled;
  late List<EndEvent> _endEvents;

  // Streaming configuration
  late StreamMode _orientationStreaming;
  late StreamMode _homePositionStreaming;
  late StreamMode _deadzoneStreaming;

  // Metronome state
  late bool _metronomeEnabled;
  late int _metronomePeriodMs;
  late List<MetronomeBeat> _metronomeBeats;

  // Home movement state
  late HomeMovementConfig? _homeMovementConfig;

  // Form validation
  final _formKey = GlobalKey<FormState>();
  final _durationController = TextEditingController();

  // Unsaved changes tracking
  bool _hasUnsavedChanges = false;
  late ExerciseSegment _initialMode;

  @override
  void initState() {
    super.initState();
    final mode = widget.mode ?? ExerciseSegment.continuous();
    _initialMode = mode;

    // Duration & timing
    _durationMs = mode.maxDurationMs;
    _durationController.text = _durationMs.toString();
    _latencyMs = mode.latencyMs;

    // Audio - disabled by default for new segments
    _audioEnabled = mode.audioEnabled;
    _audioConfig = mode.audioConfig ?? AudioConfig.defaults();

    // Haptic - disabled by default (null means disabled)
    _hapticConfig = mode.hapticConfig;

    // Deadzone - disabled by default for new segments
    _deadzoneEnabled = mode.deadzoneConfig != null;
    _deadzoneConfig =
        mode.deadzoneConfig ??
        DeadzoneConfig.pitchRoll(
          config: DeadzoneAxisConfig.static(initSizeDeg: 5.0),
        );

    // End events - disabled by default for new segments
    _endEventsEnabled = mode.endEvents.isNotEmpty;
    _endEvents = List<EndEvent>.from(mode.endEvents);

    // Streaming - disabled by default
    if (mode.streamingConfig != null) {
      _orientationStreaming = mode.streamingConfig!.orientation;
      _homePositionStreaming = mode.streamingConfig!.homePosition;
      _deadzoneStreaming = mode.streamingConfig!.deadzone;
    } else {
      _orientationStreaming = StreamMode.off();
      _homePositionStreaming = StreamMode.off();
      _deadzoneStreaming = StreamMode.off();
    }

    // Metronome - disabled by default
    _metronomeEnabled = mode.metronomeEnabled;
    if (mode.metronomeConfig != null) {
      _metronomePeriodMs = mode.metronomeConfig!.periodMs;
      _metronomeBeats = List<MetronomeBeat>.from(mode.metronomeConfig!.beats);
    } else {
      _metronomePeriodMs = 4000;
      _metronomeBeats = [const MetronomeBeat(atMs: 1000, toneHz: 200)];
    }

    // Home movement - disabled by default (null means disabled)
    _homeMovementConfig = mode.homeMovementConfig;

    // Add listener to track changes
    _durationController.addListener(_markAsChanged);
  }

  @override
  void dispose() {
    _durationController.dispose();
    super.dispose();
  }

  void _markAsChanged() {
    if (!_hasUnsavedChanges) {
      setState(() {
        _hasUnsavedChanges = true;
      });
    }
  }

  bool _hasChanges() {
    // Check if current state differs from initial mode
    final currentMode = _buildExerciseMode();
    return !_modesEqual(_initialMode, currentMode);
  }

  bool _modesEqual(ExerciseSegment a, ExerciseSegment b) {
    return a.maxDurationMs == b.maxDurationMs &&
        a.audioEnabled == b.audioEnabled &&
        a.audioConfig == b.audioConfig &&
        a.latencyMs == b.latencyMs &&
        a.hapticConfig == b.hapticConfig &&
        a.metronomeEnabled == b.metronomeEnabled;
  }

  Future<bool> _onWillPop() async {
    if (!_hasChanges()) {
      return true;
    }

    final shouldDiscard = await showDialog<bool>(
      context: context,
      builder: (context) => AlertDialog(
        title: const Text('Discard changes?'),
        content: const Text(
          'You have unsaved changes. Are you sure you want to discard them?',
        ),
        actions: [
          TextButton(
            onPressed: () => Navigator.pop(context, false),
            child: const Text('Keep Editing'),
          ),
          TextButton(
            onPressed: () => Navigator.pop(context, true),
            child: const Text('Discard'),
          ),
        ],
      ),
    );

    return shouldDiscard ?? false;
  }

  void _saveMode() {
    if (!_formKey.currentState!.validate()) {
      return;
    }

    final mode = _buildExerciseMode();
    Navigator.pop(context, mode);
  }

  ExerciseSegment _buildExerciseMode() {
    // Create metronome config if enabled
    MetronomeConfig? metronomeConfig;
    if (_metronomeEnabled && _metronomeBeats.isNotEmpty) {
      metronomeConfig = MetronomeConfig(
        periodMs: _metronomePeriodMs,
        beats: _metronomeBeats,
      );
    }

    // Create streaming configuration
    final streamingConfig = StreamingConfig(
      orientation: _orientationStreaming,
      homePosition: _homePositionStreaming,
      deadzone: _deadzoneStreaming,
    );

    return ExerciseSegment(
      maxDurationMs: _durationMs,
      latencyMs: _latencyMs,
      audioConfig: _audioEnabled ? _audioConfig : null,
      hapticConfig: _hapticConfig,
      deadzoneConfig: _deadzoneEnabled ? _deadzoneConfig : null,
      endEvents: _endEventsEnabled ? _endEvents : [],
      streamingConfig: streamingConfig,
      metronomeEnabled: _metronomeEnabled,
      metronomeConfig: metronomeConfig,
      homeMovementConfig: _homeMovementConfig,
    );
  }

  void _cancel() async {
    if (await _onWillPop()) {
      if (!mounted) return;
      Navigator.pop(context);
    }
  }

  @override
  Widget build(BuildContext context) {
    return PopScope(
      canPop: false,
      onPopInvokedWithResult: (bool didPop, dynamic result) async {
        if (didPop) return;
        final shouldPop = await _onWillPop();
        if (shouldPop && context.mounted) {
          Navigator.pop(context);
        }
      },
      child: Scaffold(
        appBar: AppBar(
          title: const Text('Edit Mode'),
          leading: IconButton(
            icon: const Icon(Icons.close),
            onPressed: _cancel,
          ),
          actions: [
            TextButton(onPressed: _cancel, child: const Text('Cancel')),
            const SizedBox(width: 8),
            ElevatedButton(onPressed: _saveMode, child: const Text('Save')),
            const SizedBox(width: 16),
          ],
        ),
        body: Form(
          key: _formKey,
          child: SingleChildScrollView(
            padding: const EdgeInsets.all(16),
            child: Column(
              crossAxisAlignment: CrossAxisAlignment.start,
              children: [
                _buildDurationSection(),
                const SizedBox(height: 24),
                _buildAudioSection(),
                const SizedBox(height: 24),
                _buildHapticSection(),
                const SizedBox(height: 24),
                _buildDeadzoneSection(),
                const SizedBox(height: 24),
                _buildMetronomeSection(),
                const SizedBox(height: 24),
                _buildHomeMovementSection(),
                const SizedBox(height: 24),
                _buildStreamingSection(),
                const SizedBox(height: 24),
                _buildEndEventsSection(),
              ],
            ),
          ),
        ),
      ),
    );
  }

  Widget _buildDurationSection() {
    return Card(
      child: Padding(
        padding: const EdgeInsets.all(16),
        child: Column(
          crossAxisAlignment: CrossAxisAlignment.start,
          children: [
            const Text(
              'Duration & Timing',
              style: TextStyle(fontSize: 18, fontWeight: FontWeight.bold),
            ),
            const SizedBox(height: 16),
            TextFormField(
              key: const Key('duration_field'),
              controller: _durationController,
              decoration: const InputDecoration(
                labelText: 'Duration (ms)',
                border: OutlineInputBorder(),
                hintText: 'Enter duration in milliseconds',
              ),
              keyboardType: TextInputType.number,
              validator: (value) {
                if (value == null || value.isEmpty) {
                  return 'Duration is required';
                }
                final duration = int.tryParse(value);
                if (duration == null || duration <= 0) {
                  return 'Duration must be greater than 0';
                }
                return null;
              },
              onChanged: (value) {
                final duration = int.tryParse(value);
                if (duration != null) {
                  _durationMs = duration;
                }
                _markAsChanged();
              },
            ),
            const SizedBox(height: 16),
            TextFormField(
              key: const Key('latency_field'),
              initialValue: _latencyMs.toString(),
              decoration: const InputDecoration(
                labelText: 'Feedback Latency (ms)',
                border: OutlineInputBorder(),
                helperText: '0-1000ms delay before audio/haptic feedback',
              ),
              keyboardType: TextInputType.number,
              validator: (value) {
                if (value == null || value.isEmpty) {
                  return null; // Latency is optional, defaults to 0
                }
                final latency = int.tryParse(value);
                if (latency == null || latency < 0 || latency > 1000) {
                  return 'Latency must be between 0 and 1000';
                }
                return null;
              },
              onChanged: (value) {
                final latency = int.tryParse(value);
                if (latency != null && latency >= 0 && latency <= 1000) {
                  _latencyMs = latency;
                  _markAsChanged();
                }
              },
            ),
          ],
        ),
      ),
    );
  }

  Widget _buildAudioSection() {
    return Card(
      child: Padding(
        padding: const EdgeInsets.all(16),
        child: Column(
          crossAxisAlignment: CrossAxisAlignment.start,
          children: [
            const Text(
              'Audio Feedback',
              style: TextStyle(fontSize: 18, fontWeight: FontWeight.bold),
            ),
            const SizedBox(height: 16),
            SwitchListTile(
              key: const Key('audio_switch'),
              title: const Text('Enable Audio Feedback'),
              value: _audioEnabled,
              onChanged: (value) {
                setState(() {
                  _audioEnabled = value;
                });
                _markAsChanged();
              },
            ),
            if (_audioEnabled) ...[
              const SizedBox(height: 16),
              AudioConfigPanel(
                config: _audioConfig,
                enabled: true,
                onConfigChanged: (config) {
                  setState(() {
                    _audioConfig = config;
                  });
                  _markAsChanged();
                },
              ),
            ],
          ],
        ),
      ),
    );
  }

  Widget _buildHapticSection() {
    return Card(
      child: Padding(
        padding: const EdgeInsets.all(16),
        child: Column(
          crossAxisAlignment: CrossAxisAlignment.start,
          children: [
            const Text(
              'Haptic Feedback',
              style: TextStyle(fontSize: 18, fontWeight: FontWeight.bold),
            ),
            const SizedBox(height: 16),
            HapticConfigPanel(
              config: _hapticConfig,
              onConfigChanged: (config) {
                setState(() {
                  _hapticConfig = config;
                });
                _markAsChanged();
              },
              enabled: true,
              showEnableToggle: true,
            ),
          ],
        ),
      ),
    );
  }

  Widget _buildDeadzoneSection() {
    return Card(
      child: Padding(
        padding: const EdgeInsets.all(16),
        child: Column(
          crossAxisAlignment: CrossAxisAlignment.start,
          children: [
            const Text(
              'Deadzone Configuration',
              style: TextStyle(fontSize: 18, fontWeight: FontWeight.bold),
            ),
            const SizedBox(height: 16),
            SwitchListTile(
              title: const Text('Enable Deadzone'),
              subtitle: const Text('Zone where no feedback is triggered'),
              value: _deadzoneEnabled,
              onChanged: (value) {
                setState(() {
                  _deadzoneEnabled = value;
                });
                _markAsChanged();
              },
            ),
            if (_deadzoneEnabled) ...[
              const SizedBox(height: 16),
              DeadzoneConfigPanel(
                config: _deadzoneConfig,
                onConfigChanged: (config) {
                  setState(() {
                    _deadzoneConfig = config;
                  });
                  _markAsChanged();
                },
              ),
            ],
          ],
        ),
      ),
    );
  }

  Widget _buildMetronomeSection() {
    return Card(
      child: Padding(
        padding: const EdgeInsets.all(16),
        child: Column(
          crossAxisAlignment: CrossAxisAlignment.start,
          children: [
            const Text(
              'Metronome Configuration',
              style: TextStyle(fontSize: 18, fontWeight: FontWeight.bold),
            ),
            const SizedBox(height: 16),
            SwitchListTile(
              title: const Text('Enable Metronome'),
              value: _metronomeEnabled,
              onChanged: (value) {
                setState(() {
                  _metronomeEnabled = value;
                });
                _markAsChanged();
              },
            ),
            if (_metronomeEnabled) ...[
              const SizedBox(height: 16),
              TextFormField(
                initialValue: _metronomePeriodMs.toString(),
                decoration: const InputDecoration(
                  labelText: 'Period (ms)',
                  border: OutlineInputBorder(),
                  hintText: 'Total cycle duration in milliseconds',
                ),
                keyboardType: TextInputType.number,
                onChanged: (value) {
                  final period = int.tryParse(value);
                  if (period != null) {
                    _metronomePeriodMs = period;
                    _markAsChanged();
                  }
                },
              ),
              const SizedBox(height: 16),
              _buildMarkersList(),
            ],
          ],
        ),
      ),
    );
  }

  Widget _buildMarkersList() {
    return Column(
      crossAxisAlignment: CrossAxisAlignment.start,
      children: [
        Row(
          children: [
            const Text(
              'Markers',
              style: TextStyle(fontSize: 16, fontWeight: FontWeight.bold),
            ),
            const Spacer(),
            Text(
              '${_metronomeBeats.length}/4',
              style: const TextStyle(color: Colors.grey),
            ),
          ],
        ),
        const SizedBox(height: 8),
        ..._metronomeBeats.asMap().entries.map((entry) {
          final index = entry.key;
          final beat = entry.value;
          return Card(
            margin: const EdgeInsets.only(bottom: 8),
            child: Padding(
              padding: const EdgeInsets.all(12),
              child: Row(
                children: [
                  Expanded(
                    child: Column(
                      crossAxisAlignment: CrossAxisAlignment.start,
                      children: [
                        Text(
                          'Beat ${index + 1}',
                          style: const TextStyle(fontWeight: FontWeight.bold),
                        ),
                        const SizedBox(height: 8),
                        Row(
                          children: [
                            Expanded(
                              child: TextFormField(
                                initialValue: beat.atMs.toString(),
                                decoration: const InputDecoration(
                                  labelText: 'Time (ms)',
                                  border: OutlineInputBorder(),
                                  isDense: true,
                                ),
                                keyboardType: TextInputType.number,
                                onChanged: (value) {
                                  final newTime = int.tryParse(value) ?? 1000;
                                  setState(() {
                                    _metronomeBeats[index] = MetronomeBeat(
                                      atMs: newTime,
                                      toneHz: _metronomeBeats[index].toneHz,
                                      durationMs: _metronomeBeats[index].durationMs,
                                    );
                                  });
                                  _markAsChanged();
                                },
                              ),
                            ),
                            const SizedBox(width: 8),
                            Expanded(
                              child: TextFormField(
                                initialValue: beat.toneHz.toString(),
                                decoration: const InputDecoration(
                                  labelText: 'Frequency (Hz)',
                                  border: OutlineInputBorder(),
                                  isDense: true,
                                ),
                                keyboardType: TextInputType.number,
                                onChanged: (value) {
                                  final newFrequency =
                                      double.tryParse(value) ?? 200;
                                  setState(() {
                                    _metronomeBeats[index] = MetronomeBeat(
                                      atMs: _metronomeBeats[index].atMs,
                                      toneHz: newFrequency,
                                      durationMs: _metronomeBeats[index].durationMs,
                                    );
                                  });
                                  _markAsChanged();
                                },
                              ),
                            ),
                            const SizedBox(width: 8),
                            Expanded(
                              child: TextFormField(
                                initialValue: beat.durationMs.toString(),
                                decoration: const InputDecoration(
                                  labelText: 'Duration (ms)',
                                  border: OutlineInputBorder(),
                                  isDense: true,
                                ),
                                keyboardType: TextInputType.number,
                                onChanged: (value) {
                                  final newDuration =
                                      int.tryParse(value) ?? 100;
                                  setState(() {
                                    _metronomeBeats[index] = MetronomeBeat(
                                      atMs: _metronomeBeats[index].atMs,
                                      toneHz: _metronomeBeats[index].toneHz,
                                      durationMs: newDuration,
                                    );
                                  });
                                  _markAsChanged();
                                },
                              ),
                            ),
                          ],
                        ),
                      ],
                    ),
                  ),
                  IconButton(
                    onPressed: _metronomeBeats.length > 1
                        ? () {
                            setState(() {
                              _metronomeBeats.removeAt(index);
                            });
                            _markAsChanged();
                          }
                        : null,
                    icon: const Icon(Icons.delete, color: Colors.red),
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
              onPressed: _metronomeBeats.length < 4
                  ? () {
                      setState(() {
                        _metronomeBeats.add(
                          const MetronomeBeat(atMs: 1000, toneHz: 200),
                        );
                      });
                      _markAsChanged();
                    }
                  : null,
              icon: const Icon(Icons.add),
              label: const Text('Add Marker'),
            ),
            const SizedBox(width: 8),
            if (_metronomeBeats.length < 4)
              Text(
                'You can add ${4 - _metronomeBeats.length} more beat(s)',
                style: const TextStyle(color: Colors.grey, fontSize: 12),
              ),
          ],
        ),
      ],
    );
  }

  Widget _buildHomeMovementSection() {
    return Card(
      child: Padding(
        padding: const EdgeInsets.all(16),
        child: Column(
          crossAxisAlignment: CrossAxisAlignment.start,
          children: [
            const Text(
              'Home Movement Configuration',
              style: TextStyle(fontSize: 18, fontWeight: FontWeight.bold),
            ),
            const SizedBox(height: 16),
            SwitchListTile(
              title: const Text('Enable Home Movement'),
              subtitle: const Text('Moving target training with waypoints'),
              value: _homeMovementConfig != null,
              onChanged: (value) {
                setState(() {
                  _homeMovementConfig =
                      value ? HomeMovementConfig.defaults() : null;
                });
                _markAsChanged();
              },
            ),
            if (_homeMovementConfig != null) ...[
              const SizedBox(height: 16),
              HomeMovementConfigPanel(
                config: _homeMovementConfig!,
                onConfigChanged: (config) {
                  setState(() {
                    _homeMovementConfig = config;
                  });
                  _markAsChanged();
                },
              ),
            ],
          ],
        ),
      ),
    );
  }

  Widget _buildStreamingSection() {
    return Card(
      child: Padding(
        padding: const EdgeInsets.all(16),
        child: Column(
          crossAxisAlignment: CrossAxisAlignment.start,
          children: [
            const Text(
              'Data Streaming Configuration',
              style: TextStyle(fontSize: 18, fontWeight: FontWeight.bold),
            ),
            const SizedBox(height: 16),
            _buildStreamingConfigRow(
              'Orientation Data:',
              _orientationStreaming,
              (value) {
                setState(() {
                  _orientationStreaming = value;
                });
                _markAsChanged();
              },
            ),
            const SizedBox(height: 8),
            _buildStreamingConfigRow(
              'Home Position Data:',
              _homePositionStreaming,
              (value) {
                setState(() {
                  _homePositionStreaming = value;
                });
                _markAsChanged();
              },
            ),
            const SizedBox(height: 8),
            _buildStreamingConfigRow('Deadzone Data:', _deadzoneStreaming, (
              value,
            ) {
              setState(() {
                _deadzoneStreaming = value;
              });
              _markAsChanged();
            }),
          ],
        ),
      ),
    );
  }

  Widget _buildStreamingConfigRow(
    String label,
    StreamMode value,
    Function(StreamMode) onChanged,
  ) {
    // Define display names for different StreamMode states
    String getDisplayName(StreamMode mode) {
      if (!mode.isActive) return 'Disabled';
      if (mode.isLiveOnly) return 'Live Only';
      if (mode.isRecordOnly) return 'Record Only';
      if (mode.isBoth) return 'Live + Record';
      return 'Unknown';
    }

    // Create available StreamMode options
    final streamModeOptions = [
      StreamMode.off(),
      StreamMode.liveOnly(),
      StreamMode.recordOnly(),
      StreamMode.both(),
    ];

    return Row(
      children: [
        SizedBox(
          width: 150,
          child: Text(
            label,
            style: const TextStyle(fontWeight: FontWeight.w500),
          ),
        ),
        Expanded(
          child: DropdownButton<StreamMode>(
            value: value,
            isExpanded: true,
            items: streamModeOptions.map((mode) {
              return DropdownMenuItem(
                value: mode,
                child: Text(getDisplayName(mode)),
              );
            }).toList(),
            onChanged: (newValue) {
              if (newValue != null) {
                onChanged(newValue);
              }
            },
          ),
        ),
      ],
    );
  }

  Widget _buildEndEventsSection() {
    return Card(
      child: Padding(
        padding: const EdgeInsets.all(16),
        child: Column(
          crossAxisAlignment: CrossAxisAlignment.start,
          children: [
            const Text(
              'End Events',
              style: TextStyle(fontSize: 18, fontWeight: FontWeight.bold),
            ),
            const SizedBox(height: 16),
            SwitchListTile(
              title: const Text('Enable End Events'),
              subtitle: const Text('Conditions that can end the segment early'),
              value: _endEventsEnabled,
              onChanged: (value) {
                setState(() {
                  _endEventsEnabled = value;
                });
                _markAsChanged();
              },
            ),
            if (_endEventsEnabled) ...[
              const SizedBox(height: 16),
              EndEventConfigurationWidget(
                endEvents: _endEvents,
                onChanged: (newEndEvents) {
                  setState(() {
                    _endEvents = newEndEvents;
                  });
                  _markAsChanged();
                },
              ),
            ],
          ],
        ),
      ),
    );
  }
}
