import 'package:flutter/material.dart';
import 'dart:async';
import '../../models/exercise_config.dart';
import '../../models/deadzone_config.dart';
import '../../models/exercise.dart';
import '../../models/home_config.dart';
import '../../models/timing_config.dart';
import '../../models/stance.dart';
import '../../models/enums/activity_type.dart';
import '../../models/enums/visibility_mode.dart';
import '../../services/device_command_service.dart';
import '../../services/streaming/device_streams.dart';
import '../../services/exercise_service.dart';
import '../../services/debug_service.dart';
import '../../services/fullscreen_live_tracking_service.dart';
import '../../services/service_locator.dart';
import '../../models/command.dart';
import 'mode_editor_screen.dart';
import 'exercise_selection_widget.dart';
import 'home_config_panel.dart';
import 'timing_config_panel.dart';
import '../../models/end_conditions/end_event.dart';
import '../../models/exercise_template_field.dart';
import 'template_fields_section.dart';

class ExerciseBuilder extends StatefulWidget {
  final DeviceCommandService? deviceCommandService;
  final DeviceStreams? deviceStreams;
  final ExerciseService? exerciseService;
  final Function(VoidCallback?)? onRunExerciseChanged;

  const ExerciseBuilder({
    super.key,
    this.deviceCommandService,
    this.deviceStreams,
    this.exerciseService,
    this.onRunExerciseChanged,
  });

  /// Whether a device is connected and exercises can be run
  bool get isConnected => deviceCommandService?.isConnected ?? false;

  @override
  State<ExerciseBuilder> createState() => ExerciseBuilderState();
}

/// State class for ExerciseBuilder. Made public to allow access via GlobalKey.
class ExerciseBuilderState extends State<ExerciseBuilder> {
  final _nameController = TextEditingController();
  final _descriptionController = TextEditingController();
  final _instructionsController = TextEditingController();
  final _shortInstructionsController = TextEditingController();
  final _expectedDurationController = TextEditingController();
  int _countdownSec = 2;
  int _repetitions = 1;
  final List<ExerciseSegment> _segments = [];
  late final ExerciseService _exerciseService;
  bool _isLoadingExercise = false;
  bool _isSavingExercise = false;
  StreamSubscription<ExerciseState>? _systemEventSubscription;

  // Exercise model fields
  ActivityType _activityType = ActivityType.balance;
  VisibilityMode _visibilityMode = VisibilityMode.private;
  Color? _displayColor;
  bool _showStopButton = true;
  String _countdownDisplay = 'numeric';

  // Stance configuration
  BaseStanceType _baseStance = BaseStanceType.twoFeet;
  GroundCondition _ground = GroundCondition.hardGround;
  HandsCondition _hands = HandsCondition.free;
  EyesCondition _eyes = EyesCondition.open;

  // Template fields
  List<ExerciseTemplateField> _templateFields = [];

  // Exercise-level device settings (always present, use defaults if not customized)
  HomeConfig _homeConfig = const HomeConfig();
  TimingConfig _timingConfig = const TimingConfig();

  // Edit mode: tracks the exerciseId being edited (null = create mode)
  int? _editingExerciseId;

  /// Whether the builder is in edit mode (editing an existing exercise)
  bool get isEditMode => _editingExerciseId != null;

  @override
  void initState() {
    super.initState();
    debugService.info(
      'ExerciseBuilder: initState called',
      category: DebugService.exercise,
    );

    // Initialize services
    _exerciseService = widget.exerciseService ?? ExerciseService();

    // Listen for exercise end events to disable fullscreen tracking (only if connected)
    if (widget.deviceStreams != null) {
      _systemEventSubscription = widget.deviceStreams!.exerciseStateStream.listen((
        state,
      ) {
        // Exercise ended when phase returns to idle
        if (state.phase == ExercisePhase.idle) {
          debugService.info(
            'ExerciseBuilder: Exercise ended, disabling fullscreen tracking',
            category: DebugService.exercise,
          );
          getIt<FullscreenLiveTrackingService>().disableForExercise();
        }
      });
    }

    // Register the run exercise callback
    final canRun = _canRunExercise();
    debugService.info(
      'ExerciseBuilder: Registering callback - canRunExercise=$canRun',
      category: DebugService.exercise,
    );
    widget.onRunExerciseChanged?.call(canRun ? _runExercise : null);
  }

  @override
  void dispose() {
    // Unregister the callback
    widget.onRunExerciseChanged?.call(null);
    _systemEventSubscription?.cancel();
    _nameController.dispose();
    _descriptionController.dispose();
    _instructionsController.dispose();
    _shortInstructionsController.dispose();
    _expectedDurationController.dispose();
    if (widget.exerciseService == null) {
      _exerciseService.dispose();
    }
    super.dispose();
  }

  bool _canRunExercise() {
    // Require segments to be configured and device to be connected
    return _segments.isNotEmpty && widget.isConnected;
  }

  void _updateRunExerciseCallback() {
    final canRun = _canRunExercise();
    debugService.info(
      'ExerciseBuilder: _updateRunExerciseCallback - canRunExercise=$canRun, '
      'name="${_nameController.text}", segments=${_segments.length}',
      category: DebugService.exercise,
    );
    widget.onRunExerciseChanged?.call(canRun ? _runExercise : null);
  }

  @override
  Widget build(BuildContext context) {
    return SingleChildScrollView(
      padding: const EdgeInsets.all(16),
      child: Column(
        crossAxisAlignment: CrossAxisAlignment.stretch,
        children: [
          // Edit mode banner
          if (isEditMode)
            Container(
              margin: const EdgeInsets.only(bottom: 16),
              padding: const EdgeInsets.all(12),
              decoration: BoxDecoration(
                color: Colors.blue.shade50,
                borderRadius: BorderRadius.circular(8),
                border: Border.all(color: Colors.blue.shade200),
              ),
              child: Row(
                children: [
                  Icon(Icons.edit, color: Colors.blue.shade700, size: 20),
                  const SizedBox(width: 8),
                  Expanded(
                    child: Text(
                      'Editing: ${_nameController.text.isEmpty ? "Untitled" : _nameController.text}',
                      style: TextStyle(
                        color: Colors.blue.shade700,
                        fontWeight: FontWeight.w500,
                      ),
                    ),
                  ),
                  TextButton(
                    onPressed: clearForm,
                    child: const Text('Cancel'),
                  ),
                ],
              ),
            ),
          // Exercise metadata
          Card(
            child: Padding(
              padding: const EdgeInsets.all(16),
              child: Column(
                crossAxisAlignment: CrossAxisAlignment.start,
                children: [
                  Row(
                    children: [
                      Text(
                        isEditMode ? 'Edit Exercise' : 'Exercise Configuration',
                        style: const TextStyle(
                          fontSize: 18,
                          fontWeight: FontWeight.bold,
                        ),
                      ),
                      const Spacer(),
                      TextButton.icon(
                        onPressed: _isLoadingExercise ? null : _loadPreset,
                        icon: _isLoadingExercise
                            ? const SizedBox(
                                width: 16,
                                height: 16,
                                child: CircularProgressIndicator(strokeWidth: 2),
                              )
                            : const Icon(Icons.folder_open),
                        label: Text(_isLoadingExercise ? 'Loading...' : 'Load'),
                      ),
                    ],
                  ),
                  const SizedBox(height: 16),
                  TextField(
                    controller: _nameController,
                    decoration: const InputDecoration(
                      labelText: 'Exercise Name',
                      border: OutlineInputBorder(),
                    ),
                    onChanged: (_) => setState(() {}), // Update save button state
                  ),
                  const SizedBox(height: 12),
                  TextField(
                    controller: _descriptionController,
                    decoration: const InputDecoration(
                      labelText: 'Description',
                      border: OutlineInputBorder(),
                    ),
                    maxLines: 2,
                  ),
                  const SizedBox(height: 12),
                  TextField(
                    controller: _instructionsController,
                    decoration: const InputDecoration(
                      labelText: 'Instructions (shown before exercise)',
                      border: OutlineInputBorder(),
                      hintText: 'Instructions for the user...',
                    ),
                    maxLines: 3,
                  ),
                  const SizedBox(height: 12),
                  TextField(
                    controller: _shortInstructionsController,
                    decoration: const InputDecoration(
                      labelText: 'Short Instructions (shown during exercise)',
                      border: OutlineInputBorder(),
                      hintText: 'Brief instructions shown during exercise...',
                    ),
                    maxLines: 2,
                  ),
                  const SizedBox(height: 12),
                  Row(
                    children: [
                      Expanded(
                        child: TextField(
                          controller: _expectedDurationController,
                          decoration: const InputDecoration(
                            labelText: 'Expected Duration',
                            border: OutlineInputBorder(),
                            hintText: 'e.g., "30 seconds", "2 minutes"',
                          ),
                        ),
                      ),
                      const SizedBox(width: 16),
                      Expanded(
                        child: Row(
                          children: [
                            const Text('Color: '),
                            const SizedBox(width: 8),
                            GestureDetector(
                              onTap: _showColorPicker,
                              child: Container(
                                width: 40,
                                height: 40,
                                decoration: BoxDecoration(
                                  color: _displayColor ?? Colors.grey[300],
                                  border: Border.all(color: Colors.grey),
                                  borderRadius: BorderRadius.circular(8),
                                ),
                                child: _displayColor == null
                                    ? const Icon(Icons.color_lens, size: 20)
                                    : null,
                              ),
                            ),
                            if (_displayColor != null) ...[
                              const SizedBox(width: 8),
                              IconButton(
                                icon: const Icon(Icons.clear, size: 18),
                                onPressed: () => setState(() => _displayColor = null),
                                tooltip: 'Clear color',
                              ),
                            ],
                          ],
                        ),
                      ),
                    ],
                  ),
                  const SizedBox(height: 12),
                  Row(
                    children: [
                      Expanded(
                        child: DropdownButtonFormField<ActivityType>(
                          initialValue: _activityType,
                          decoration: const InputDecoration(
                            labelText: 'Activity Type',
                            border: OutlineInputBorder(),
                          ),
                          items: ActivityType.values.map((type) {
                            return DropdownMenuItem(
                              value: type,
                              child: Text(type.displayName),
                            );
                          }).toList(),
                          onChanged: (value) {
                            if (value != null) {
                              setState(() => _activityType = value);
                            }
                          },
                        ),
                      ),
                      const SizedBox(width: 16),
                      Expanded(
                        child: DropdownButtonFormField<VisibilityMode>(
                          initialValue: _visibilityMode,
                          decoration: const InputDecoration(
                            labelText: 'Visibility',
                            border: OutlineInputBorder(),
                          ),
                          items: VisibilityMode.values.map((mode) {
                            return DropdownMenuItem(
                              value: mode,
                              child: Text(mode.displayName),
                            );
                          }).toList(),
                          onChanged: (value) {
                            if (value != null) {
                              setState(() => _visibilityMode = value);
                            }
                          },
                        ),
                      ),
                    ],
                  ),
                  const SizedBox(height: 12),
                  // Stance Configuration
                  Row(
                    children: [
                      Expanded(
                        child: DropdownButtonFormField<BaseStanceType>(
                          initialValue: _baseStance,
                          decoration: const InputDecoration(
                            labelText: 'Base Stance',
                            border: OutlineInputBorder(),
                          ),
                          items: BaseStanceType.values.map((type) {
                            return DropdownMenuItem(
                              value: type,
                              child: Text(type.displayName),
                            );
                          }).toList(),
                          onChanged: (value) {
                            if (value != null) {
                              setState(() => _baseStance = value);
                            }
                          },
                        ),
                      ),
                      const SizedBox(width: 16),
                      Expanded(
                        child: DropdownButtonFormField<GroundCondition>(
                          initialValue: _ground,
                          decoration: const InputDecoration(
                            labelText: 'Ground',
                            border: OutlineInputBorder(),
                          ),
                          items: GroundCondition.values.map((condition) {
                            return DropdownMenuItem(
                              value: condition,
                              child: Text(condition.displayName),
                            );
                          }).toList(),
                          onChanged: (value) {
                            if (value != null) {
                              setState(() => _ground = value);
                            }
                          },
                        ),
                      ),
                      const SizedBox(width: 16),
                      Expanded(
                        child: DropdownButtonFormField<HandsCondition>(
                          initialValue: _hands,
                          decoration: const InputDecoration(
                            labelText: 'Hands',
                            border: OutlineInputBorder(),
                          ),
                          items: HandsCondition.values.map((condition) {
                            return DropdownMenuItem(
                              value: condition,
                              child: Text(condition.displayName),
                            );
                          }).toList(),
                          onChanged: (value) {
                            if (value != null) {
                              setState(() => _hands = value);
                            }
                          },
                        ),
                      ),
                      const SizedBox(width: 16),
                      Expanded(
                        child: DropdownButtonFormField<EyesCondition>(
                          initialValue: _eyes,
                          decoration: const InputDecoration(
                            labelText: 'Eyes',
                            border: OutlineInputBorder(),
                          ),
                          items: EyesCondition.values.map((condition) {
                            return DropdownMenuItem(
                              value: condition,
                              child: Text(condition.displayName),
                            );
                          }).toList(),
                          onChanged: (value) {
                            if (value != null) {
                              setState(() => _eyes = value);
                            }
                          },
                        ),
                      ),
                    ],
                  ),
                  const SizedBox(height: 12),
                  Row(
                    children: [
                      const Text('Countdown Duration: '),
                      const SizedBox(width: 8),
                      SizedBox(
                        width: 80,
                        child: TextField(
                          decoration: const InputDecoration(
                            suffixText: 'sec',
                            border: OutlineInputBorder(),
                            hintText: '0',
                          ),
                          keyboardType: TextInputType.number,
                          onChanged: (value) {
                            _countdownSec = int.tryParse(value) ?? 0;
                          },
                          controller: TextEditingController(
                            text: _countdownSec.toString(),
                          ),
                        ),
                      ),
                      const SizedBox(width: 16),
                      SizedBox(
                        width: 140,
                        child: DropdownButtonFormField<String>(
                          initialValue: _countdownDisplay,
                          decoration: const InputDecoration(
                            labelText: 'Display',
                            border: OutlineInputBorder(),
                            contentPadding: EdgeInsets.symmetric(
                              horizontal: 12,
                              vertical: 8,
                            ),
                          ),
                          items: const [
                            DropdownMenuItem(value: 'numeric', child: Text('Numeric')),
                            DropdownMenuItem(value: 'circular', child: Text('Circular')),
                            DropdownMenuItem(value: 'none', child: Text('None')),
                          ],
                          onChanged: (value) {
                            if (value != null) {
                              setState(() => _countdownDisplay = value);
                            }
                          },
                        ),
                      ),
                      const SizedBox(width: 16),
                      const Text('Repetitions: '),
                      const SizedBox(width: 8),
                      SizedBox(
                        width: 60,
                        child: TextField(
                          decoration: const InputDecoration(
                            border: OutlineInputBorder(),
                            hintText: '1',
                          ),
                          keyboardType: TextInputType.number,
                          onChanged: (value) {
                            setState(() {
                              _repetitions = int.tryParse(value) ?? 1;
                              if (_repetitions < 1) _repetitions = 1;
                            });
                          },
                          controller: TextEditingController(
                            text: _repetitions.toString(),
                          ),
                        ),
                      ),
                      const Spacer(),
                      Row(
                        children: [
                          const Text('Show Stop Button'),
                          const SizedBox(width: 8),
                          Switch(
                            value: _showStopButton,
                            onChanged: (value) {
                              setState(() => _showStopButton = value);
                            },
                          ),
                        ],
                      ),
                    ],
                  ),
                ],
              ),
            ),
          ),
          const SizedBox(height: 16),

          // Home Position Configuration
          Card(
            child: Padding(
              padding: const EdgeInsets.all(16),
              child: Column(
                crossAxisAlignment: CrossAxisAlignment.start,
                children: [
                  const Text(
                    'Home Position Configuration',
                    style: TextStyle(fontSize: 16, fontWeight: FontWeight.bold),
                  ),
                  const SizedBox(height: 8),
                  Text(
                    'Configure how the home position adapts during the exercise',
                    style: TextStyle(fontSize: 12, color: Colors.grey[600]),
                  ),
                  const SizedBox(height: 16),
                  HomeConfigPanel(
                    config: _homeConfig,
                    onConfigChanged: (config) {
                      setState(() => _homeConfig = config);
                    },
                  ),
                ],
              ),
            ),
          ),
          const SizedBox(height: 16),

          // Timing Configuration
          Card(
            child: Padding(
              padding: const EdgeInsets.all(16),
              child: Column(
                crossAxisAlignment: CrossAxisAlignment.start,
                children: [
                  const Text(
                    'Timing Configuration',
                    style: TextStyle(fontSize: 16, fontWeight: FontWeight.bold),
                  ),
                  const SizedBox(height: 8),
                  Text(
                    'Configure IMU sampling, output frequencies, and change thresholds',
                    style: TextStyle(fontSize: 12, color: Colors.grey[600]),
                  ),
                  const SizedBox(height: 16),
                  TimingConfigPanel(
                    config: _timingConfig,
                    onConfigChanged: (config) {
                      setState(() => _timingConfig = config);
                    },
                  ),
                ],
              ),
            ),
          ),
          const SizedBox(height: 16),

          // Template Fields section
          TemplateFieldsSection(
            templateFields: _templateFields,
            currentExercise: _buildExerciseFromUI(),
            onFieldsChanged: (fields) => setState(() => _templateFields = fields),
          ),
          const SizedBox(height: 16),

          // Modes section
          Row(
            children: [
              const Text(
                'Exercise Segments',
                style: TextStyle(fontSize: 18, fontWeight: FontWeight.bold),
              ),
              const Spacer(),
              ElevatedButton.icon(
                onPressed: _addMode,
                icon: const Icon(Icons.add),
                label: const Text('Add Segment'),
              ),
            ],
          ),
          const SizedBox(height: 8),

          // Modes list
          if (_segments.isEmpty)
            const Padding(
              padding: EdgeInsets.symmetric(vertical: 32),
              child: Center(
                child: Text(
                  'No segments added yet.\nTap "Add Segment" to start building your exercise.',
                  textAlign: TextAlign.center,
                  style: TextStyle(color: Colors.grey),
                ),
              ),
            )
          else
            ReorderableListView.builder(
              shrinkWrap: true,
              physics: const NeverScrollableScrollPhysics(),
              itemCount: _segments.length,
              onReorder: _reorderSegments,
              itemBuilder: (context, index) => _buildModeCard(index),
            ),

          // Save/Update button and New Exercise button at bottom
          const SizedBox(height: 24),
          Row(
            mainAxisAlignment: MainAxisAlignment.center,
            children: [
              // New Exercise button (only shown in edit mode)
              if (isEditMode) ...[
                OutlinedButton.icon(
                  onPressed: clearForm,
                  icon: const Icon(Icons.add),
                  label: const Text('New Exercise'),
                  style: OutlinedButton.styleFrom(
                    padding: const EdgeInsets.symmetric(horizontal: 24, vertical: 12),
                  ),
                ),
                const SizedBox(width: 16),
              ],
              // Save/Update button
              ElevatedButton.icon(
                onPressed: _isSavingExercise ||
                        _segments.isEmpty ||
                        _nameController.text.trim().isEmpty
                    ? null
                    : _saveExercise,
                icon: _isSavingExercise
                    ? const SizedBox(
                        width: 16,
                        height: 16,
                        child: CircularProgressIndicator(strokeWidth: 2),
                      )
                    : Icon(isEditMode ? Icons.update : Icons.save),
                label: Text(
                  _isSavingExercise
                      ? (isEditMode ? 'Updating...' : 'Saving...')
                      : (isEditMode ? 'Update Exercise' : 'Save Exercise'),
                ),
                style: ElevatedButton.styleFrom(
                  padding: const EdgeInsets.symmetric(horizontal: 32, vertical: 12),
                ),
              ),
            ],
          ),
        ],
      ),
    );
  }

  Widget _buildModeCard(int index) {
    final segment = _segments[index];
    return Card(
      key: ValueKey('segment_$index'),
      margin: const EdgeInsets.only(bottom: 8),
      child: Padding(
        padding: const EdgeInsets.all(12),
        child: Column(
          crossAxisAlignment: CrossAxisAlignment.start,
          children: [
            Row(
              children: [
                ReorderableDragStartListener(
                  index: index,
                  child: const Icon(Icons.drag_handle, color: Colors.grey),
                ),
                const SizedBox(width: 8),
                Icon(
                  Icons.fitness_center,
                  color: Theme.of(context).primaryColor,
                ),
                const SizedBox(width: 8),
                Text(
                  'Segment ${index + 1}',
                  style: const TextStyle(fontWeight: FontWeight.bold),
                ),
                const Spacer(),
                IconButton(
                  onPressed: () => _editMode(index),
                  icon: const Icon(Icons.edit, size: 20),
                  tooltip: 'Edit segment',
                ),
                IconButton(
                  onPressed: () => _duplicateSegment(index),
                  icon: const Icon(Icons.copy, size: 20),
                  tooltip: 'Duplicate segment',
                ),
                IconButton(
                  onPressed: () => _removeMode(index),
                  icon: const Icon(Icons.delete, size: 20, color: Colors.red),
                  tooltip: 'Delete segment',
                ),
              ],
            ),
            const SizedBox(height: 8),
            Text('Duration: ${segment.maxDurationMs ~/ 1000}s'),
            if (segment.endEvents.isNotEmpty) ...[
              Text(
                'End Events: ${_formatEndEvents(segment.endEvents)}',
                style: const TextStyle(fontSize: 12, color: Colors.blue),
              ),
            ],
            if (segment.isAudioEnabled) ...[
              Text('Audio Gain: ${segment.audioGain.toStringAsFixed(1)}x'),
              Text(
                'Dead Zone: ${_formatDeadZone(segment.deadzoneConfig)}',
              ),
              if (segment.latencyMs > 0)
                Text('Latency: ${segment.latencyMs}ms'),
            ],
            // Show streaming configuration if available, otherwise legacy data collection
            if (segment.streamingConfig != null) ...[
              Text(
                'Streaming: O:(L:${segment.streamingConfig!.orientation.live}, R:${segment.streamingConfig!.orientation.record}), '
                'H:(L:${segment.streamingConfig!.homePosition.live}, R:${segment.streamingConfig!.homePosition.record}), '
                'D:(L:${segment.streamingConfig!.deadzone.live}, R:${segment.streamingConfig!.deadzone.record})',
                style: const TextStyle(fontSize: 12, color: Colors.blue),
              ),
            ],
          ],
        ),
      ),
    );
  }

  String _formatDeadZone(dynamic deadZone) {
    // Handle DeadzoneConfig objects
    if (deadZone is DeadzoneConfig) {
      final config = deadZone;
      final rollConfig = config.effectiveRoll;
      final pitchConfig = config.effectivePitch;

      final rollThreshold = rollConfig?.initialSizeDeg ?? 5.0;
      final pitchThreshold = pitchConfig?.initialSizeDeg ?? rollThreshold;

      String shapeText = config.shape.value;
      String valuesText;

      if (pitchThreshold == rollThreshold) {
        valuesText = '${rollThreshold.toStringAsFixed(1)}°';
      } else {
        valuesText =
            'P:${pitchThreshold.toStringAsFixed(1)}° R:${rollThreshold.toStringAsFixed(1)}°';
      }

      String modeText = (rollConfig?.mode ?? DeadzoneMode.adaptive) == DeadzoneMode.adaptive
          ? 'Auto'
          : 'Static';
      String result = '$shapeText $valuesText ($modeText)';

      if (config.varianceTracking == DeadzoneVarianceTracking.perMetronomePhase) {
        result += ' (per-phase)';
      }

      return result;
    }

    // Handle null deadzone
    if (deadZone == null) {
      return 'Default (5.0°)';
    }

    return 'Unknown';
  }

  String _formatEndEvents(List<EndEvent> endEvents) {
    if (endEvents.isEmpty) return 'None';

    final descriptions = endEvents.map((event) => event.description).toList();

    return descriptions.join(', ');
  }

  void _addMode() {
    _showModeEditor();
  }

  void _editMode(int index) {
    _showModeEditor(editingSegment: _segments[index], editingIndex: index);
  }

  void _removeMode(int index) {
    setState(() {
      _segments.removeAt(index);
    });
    _updateRunExerciseCallback();
  }

  void _duplicateSegment(int index) {
    setState(() {
      // Deep copy using JSON serialization
      final original = _segments[index];
      final copy = ExerciseSegment.fromJson(original.toJson());
      // Insert after the original
      _segments.insert(index + 1, copy);
    });
    _updateRunExerciseCallback();
  }

  void _reorderSegments(int oldIndex, int newIndex) {
    setState(() {
      // Adjust for removal shifting indices
      if (newIndex > oldIndex) newIndex--;
      final segment = _segments.removeAt(oldIndex);
      _segments.insert(newIndex, segment);
    });
  }

  void _showModeEditor({
    ExerciseSegment? editingSegment,
    int? editingIndex,
  }) async {
    final result = await Navigator.push<ExerciseSegment>(
      context,
      MaterialPageRoute(
        builder: (context) => ModeEditorScreen(mode: editingSegment),
      ),
    );

    if (result != null) {
      setState(() {
        if (editingIndex != null) {
          _segments[editingIndex] = result;
        } else {
          _segments.add(result);
        }
      });
      _updateRunExerciseCallback();
    }
  }

  void _loadPreset() async {
    // Check if we need to show confirmation dialog
    if (_segments.isNotEmpty) {
      final confirmed = await showDialog<bool>(
        context: context,
        builder: (context) => AlertDialog(
          title: const Text('Replace Current Configuration?'),
          content: const Text(
            'Loading an exercise will replace your current configuration. Continue?',
          ),
          actions: [
            TextButton(
              onPressed: () => Navigator.of(context).pop(false),
              child: const Text('Cancel'),
            ),
            TextButton(
              onPressed: () => Navigator.of(context).pop(true),
              child: const Text('Replace'),
            ),
          ],
        ),
      );

      if (confirmed != true) {
        return; // User cancelled
      }
    }

    setState(() => _isLoadingExercise = true);

    try {
      if (!mounted) return;

      final selectedExercise = await showDialog<Exercise>(
        context: context,
        barrierDismissible: true,
        builder: (dialogContext) => Dialog(
          child: ExerciseSelectionWidget(
            exerciseService: _exerciseService,
            onExerciseSelected: (exercise) {
              Navigator.of(dialogContext).pop(exercise);
            },
            onClose: () => Navigator.of(dialogContext).pop(),
          ),
        ),
      );

      if (selectedExercise != null && mounted) {
        loadExerciseAsPreset(selectedExercise);
        ScaffoldMessenger.of(context).showSnackBar(
          SnackBar(
            content: Text('Loaded as preset: ${selectedExercise.name}'),
            backgroundColor: Colors.green,
            duration: const Duration(seconds: 2),
          ),
        );
      }
    } finally {
      if (mounted) {
        setState(() => _isLoadingExercise = false);
      }
    }
  }

  void _showColorPicker() {
    final colors = [
      Colors.red,
      Colors.pink,
      Colors.purple,
      Colors.deepPurple,
      Colors.indigo,
      Colors.blue,
      Colors.lightBlue,
      Colors.cyan,
      Colors.teal,
      Colors.green,
      Colors.lightGreen,
      Colors.lime,
      Colors.yellow,
      Colors.amber,
      Colors.orange,
      Colors.deepOrange,
      Colors.brown,
      Colors.grey,
      Colors.blueGrey,
    ];

    showDialog(
      context: context,
      builder: (context) => AlertDialog(
        title: const Text('Select Color'),
        content: SizedBox(
          width: 300,
          child: Wrap(
            spacing: 8,
            runSpacing: 8,
            children: colors.map((color) {
              return GestureDetector(
                onTap: () {
                  setState(() => _displayColor = color);
                  Navigator.of(context).pop();
                },
                child: Container(
                  width: 40,
                  height: 40,
                  decoration: BoxDecoration(
                    color: color,
                    borderRadius: BorderRadius.circular(8),
                    border: _displayColor == color
                        ? Border.all(color: Colors.black, width: 2)
                        : null,
                  ),
                ),
              );
            }).toList(),
          ),
        ),
        actions: [
          TextButton(
            onPressed: () => Navigator.of(context).pop(),
            child: const Text('Cancel'),
          ),
        ],
      ),
    );
  }

  Exercise _buildExerciseFromUI() {
    final deviceConfig = ExerciseConfig(
      name: _nameController.text,
      description: _descriptionController.text,
      countdownSec: _countdownSec,
      repetitions: _repetitions,
      segments: _segments,
      homeConfig: _homeConfig,
      timing: _timingConfig,
    );

    final now = DateTime.now();
    return Exercise(
      exerciseId: 0, // Auto-assigned by server
      version: 1,
      name: _nameController.text.isEmpty ? 'Untitled Exercise' : _nameController.text,
      description: _descriptionController.text.isEmpty ? null : _descriptionController.text,
      instructions: _instructionsController.text.isEmpty ? null : _instructionsController.text,
      shortInstructions: _shortInstructionsController.text.isEmpty ? null : _shortInstructionsController.text,
      expectedDuration: _expectedDurationController.text.isEmpty ? null : _expectedDurationController.text,
      displayColor: _displayColor != null
          ? '#${_displayColor!.toARGB32().toRadixString(16).padLeft(8, '0').substring(2)}'
          : null,
      showStopButton: _showStopButton,
      countdownDisplay: _countdownDisplay,
      activity: _activityType,
      stance: Stance(
        baseStance: _baseStance,
        ground: _ground,
        hands: _hands,
        eyes: _eyes,
      ),
      visibilityMode: _visibilityMode,
      deviceConfig: deviceConfig,
      templateFields: _templateFields.isEmpty ? null : _templateFields,
      createdAt: now,
      updatedAt: now,
    );
  }

  Future<void> _saveExercise() async {
    if (_segments.isEmpty) {
      ScaffoldMessenger.of(context).showSnackBar(
        const SnackBar(
          content: Text('Please add at least one segment before saving'),
          backgroundColor: Colors.orange,
        ),
      );
      return;
    }

    setState(() => _isSavingExercise = true);

    try {
      final exercise = _buildExerciseFromUI();

      Exercise? savedExercise;
      String successMessage;

      if (isEditMode) {
        // Update existing exercise
        savedExercise = await _exerciseService.updateExercise(
          _editingExerciseId!,
          exercise,
        );
        successMessage = 'Exercise "${savedExercise?.name}" updated successfully';
      } else {
        // Create new exercise
        savedExercise = await _exerciseService.createExercise(exercise);
        successMessage = 'Exercise "${savedExercise?.name}" saved successfully';
      }

      if (mounted) {
        if (savedExercise != null) {
          ScaffoldMessenger.of(context).showSnackBar(
            SnackBar(
              content: Text(successMessage),
              backgroundColor: Colors.green,
            ),
          );
        } else {
          ScaffoldMessenger.of(context).showSnackBar(
            SnackBar(
              content: Text(
                isEditMode
                    ? 'Failed to update exercise. Please check server connection.'
                    : 'Failed to save exercise. Please check server connection.',
              ),
              backgroundColor: Colors.red,
            ),
          );
        }
      }
    } catch (e) {
      if (mounted) {
        ScaffoldMessenger.of(context).showSnackBar(
          SnackBar(
            content: Text('Error ${isEditMode ? 'updating' : 'saving'} exercise: $e'),
            backgroundColor: Colors.red,
          ),
        );
      }
    } finally {
      if (mounted) {
        setState(() => _isSavingExercise = false);
      }
    }
  }

  /// Loads an exercise as a preset/template to create a new exercise.
  /// This copies all fields but does NOT enter edit mode.
  void loadExerciseAsPreset(Exercise exercise) {
    setState(() {
      _nameController.text = exercise.name;
      _descriptionController.text = exercise.description ?? '';
      _instructionsController.text = exercise.instructions ?? '';
      _shortInstructionsController.text = exercise.shortInstructions ?? '';
      _expectedDurationController.text = exercise.expectedDuration ?? '';
      _activityType = exercise.activity;
      _visibilityMode = exercise.visibilityMode;
      _displayColor = _parseDisplayColor(exercise.displayColor);
      _showStopButton = exercise.showStopButton;
      _countdownDisplay = exercise.countdownDisplay;
      // Load stance configuration
      if (exercise.stance != null) {
        _baseStance = exercise.stance!.baseStance;
        _ground = exercise.stance!.ground;
        _hands = exercise.stance!.hands;
        _eyes = exercise.stance!.eyes;
      }
      _homeConfig = exercise.deviceConfig.homeConfig ?? const HomeConfig();
      _timingConfig = exercise.deviceConfig.timing;
      _countdownSec = exercise.deviceConfig.countdownSec;
      _repetitions = exercise.deviceConfig.repetitions;
      _segments.clear();
      _segments.addAll(exercise.deviceConfig.segments);
      _templateFields = exercise.templateFields != null
          ? List.from(exercise.templateFields!)
          : [];
      // Do NOT set _editingExerciseId - this stays in "create new" mode
      _editingExerciseId = null;
    });
    _updateRunExerciseCallback();
  }

  /// Loads an existing exercise for editing.
  /// Call this from parent (Exercise Library) to switch to edit mode.
  void loadExercise(Exercise exercise) {
    setState(() {
      _nameController.text = exercise.name;
      _descriptionController.text = exercise.description ?? '';
      _instructionsController.text = exercise.instructions ?? '';
      _shortInstructionsController.text = exercise.shortInstructions ?? '';
      _expectedDurationController.text = exercise.expectedDuration ?? '';
      _activityType = exercise.activity;
      _visibilityMode = exercise.visibilityMode;
      _displayColor = _parseDisplayColor(exercise.displayColor);
      _showStopButton = exercise.showStopButton;
      _countdownDisplay = exercise.countdownDisplay;
      // Load stance configuration
      if (exercise.stance != null) {
        _baseStance = exercise.stance!.baseStance;
        _ground = exercise.stance!.ground;
        _hands = exercise.stance!.hands;
        _eyes = exercise.stance!.eyes;
      }
      _homeConfig = exercise.deviceConfig.homeConfig ?? const HomeConfig();
      _timingConfig = exercise.deviceConfig.timing;
      _countdownSec = exercise.deviceConfig.countdownSec;
      _repetitions = exercise.deviceConfig.repetitions;
      _segments.clear();
      _segments.addAll(exercise.deviceConfig.segments);
      _templateFields = exercise.templateFields != null
          ? List.from(exercise.templateFields!)
          : [];
      _editingExerciseId = exercise.exerciseId;
    });
    _updateRunExerciseCallback();
  }

  /// Parses display color string (e.g., "#FF5722") to Color
  Color? _parseDisplayColor(String? colorString) {
    if (colorString == null || colorString.isEmpty) return null;
    try {
      // Remove # prefix if present
      final hex = colorString.startsWith('#')
          ? colorString.substring(1)
          : colorString;
      // Parse as ARGB (add FF alpha if only RGB provided)
      final colorValue = int.parse(
        hex.length == 6 ? 'FF$hex' : hex,
        radix: 16,
      );
      return Color(colorValue);
    } catch (e) {
      return null;
    }
  }

  /// Clears the form and switches back to create mode.
  void clearForm() {
    setState(() {
      _nameController.clear();
      _descriptionController.clear();
      _instructionsController.clear();
      _shortInstructionsController.clear();
      _expectedDurationController.clear();
      _activityType = ActivityType.balance;
      _visibilityMode = VisibilityMode.private;
      _displayColor = null;
      _showStopButton = true;
      _countdownDisplay = 'numeric';
      // Reset stance to defaults
      _baseStance = BaseStanceType.twoFeet;
      _ground = GroundCondition.hardGround;
      _hands = HandsCondition.free;
      _eyes = EyesCondition.open;
      _homeConfig = const HomeConfig();
      _timingConfig = const TimingConfig();
      _countdownSec = 2;
      _repetitions = 1;
      _segments.clear();
      _templateFields = [];
      _editingExerciseId = null;
    });
    _updateRunExerciseCallback();
  }

  Future<void> _runExercise() async {
    debugService.info(
      'ExerciseBuilder: _runExercise called!',
      category: DebugService.exercise,
    );

    // Check if device is connected first
    if (!widget.isConnected || widget.deviceCommandService == null) {
      debugService.error(
        'ExerciseBuilder: Device not connected!',
        category: DebugService.exercise,
      );
      ScaffoldMessenger.of(context).showSnackBar(
        const SnackBar(
          content: Text(
            'Device not connected. Please connect to a device first.',
          ),
          backgroundColor: Colors.red,
          duration: Duration(seconds: 4),
        ),
      );
      return;
    }

    // Generate a default name if not provided
    final exerciseName = _nameController.text.isEmpty
        ? 'Exercise-${DateTime.now().millisecondsSinceEpoch}'
        : _nameController.text;

    debugService.info(
      'ExerciseBuilder: Using exercise name="$exerciseName"',
      category: DebugService.exercise,
    );

    debugService.info(
      'ExerciseBuilder: Segments check - segments count=${_segments.length}',
      category: DebugService.exercise,
    );
    if (_segments.isEmpty) {
      debugService.error(
        'ExerciseBuilder: No segments configured!',
        category: DebugService.exercise,
      );
      ScaffoldMessenger.of(context).showSnackBar(
        const SnackBar(
          content: Text('Please add at least one exercise segment'),
        ),
      );
      return;
    }

    // Check for valid exercise configuration
    final config = ExerciseConfig(
      name: exerciseName,
      description: _descriptionController.text,
      countdownSec: _countdownSec,
      segments: _segments,
      homeConfig: _homeConfig,
      timing: _timingConfig,
    );

    if (!config.isValid()) {
      ScaffoldMessenger.of(context).showSnackBar(
        const SnackBar(
          content: Text(
            'Exercise configuration is invalid. Please check all segment settings.',
          ),
          backgroundColor: Colors.orange,
          duration: Duration(seconds: 4),
        ),
      );
      return;
    }

    final jsonString = config.toJsonString();
    debugService.info(
      'ExerciseBuilder: JSON size = ${jsonString.length} bytes',
      category: DebugService.exercise,
    );

    // Check JSON size limits (BLE MTU is typically 512 bytes)
    if (jsonString.length > 8192) {
      debugService.error(
        'ExerciseBuilder: JSON too large! ${jsonString.length} > 8192',
        category: DebugService.exercise,
      );
      ScaffoldMessenger.of(context).showSnackBar(
        SnackBar(
          content: Text(
            'Exercise too large (${jsonString.length} bytes). Please reduce complexity.',
          ),
          backgroundColor: Colors.orange,
          duration: const Duration(seconds: 5),
        ),
      );
      return;
    }

    try {
      final command = Command(
        type: CommandType.jsonExercise,
        parameters: {'json': jsonString},
      );

      debugService.info(
        'ExerciseBuilder: Sending command to device...',
        category: DebugService.exercise,
      );

      // Enable fullscreen tracking for this exercise
      getIt<FullscreenLiveTrackingService>().enableForExercise();

      final success = await widget.deviceCommandService!.sendCommand(command);

      debugService.info(
        'ExerciseBuilder: Command result - success=$success',
        category: DebugService.exercise,
      );

      if (!success) {
        // Disable fullscreen tracking if exercise failed to start
        getIt<FullscreenLiveTrackingService>().disableForExercise();
      }

      if (mounted) {
        ScaffoldMessenger.of(context).showSnackBar(
          SnackBar(
            content: Text(
              success
                  ? 'Exercise sent and running on device! (${jsonString.length} bytes)'
                  : 'Failed to send exercise - check connection status.',
            ),
            backgroundColor: success ? Colors.green : Colors.red,
            duration: success
                ? const Duration(seconds: 2)
                : const Duration(seconds: 5),
            action: !success
                ? SnackBarAction(label: 'Retry', onPressed: _runExercise)
                : null,
          ),
        );
      }
    } catch (e) {
      if (mounted) {
        ScaffoldMessenger.of(context).showSnackBar(
          SnackBar(
            content: Text('Error sending exercise: ${e.toString()}'),
            backgroundColor: Colors.red,
            duration: const Duration(seconds: 5),
            action: SnackBarAction(label: 'Retry', onPressed: _runExercise),
          ),
        );
      }
    }
  }
}
