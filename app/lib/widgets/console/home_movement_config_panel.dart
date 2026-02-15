import 'package:flutter/material.dart';
import 'package:flutter/services.dart';
import '../../models/home_movement_config.dart';

/// Widget for configuring home movement path-based waypoints
/// Uses compact table layout for waypoint editing
class HomeMovementConfigPanel extends StatefulWidget {
  final HomeMovementConfig? config;
  final ValueChanged<HomeMovementConfig> onConfigChanged;
  final bool sessionActive;

  const HomeMovementConfigPanel({
    super.key,
    required this.config,
    required this.onConfigChanged,
    this.sessionActive = false,
  });

  @override
  State<HomeMovementConfigPanel> createState() => _HomeMovementConfigPanelState();
}

class _HomeMovementConfigPanelState extends State<HomeMovementConfigPanel> {
  late HomeMovementConfig _currentConfig;
  late TextEditingController _periodController;
  late List<_WaypointControllers> _waypointControllers;

  @override
  void initState() {
    super.initState();
    _currentConfig = widget.config ?? HomeMovementConfig.defaults();
    _periodController = TextEditingController(
      text: _currentConfig.periodMs.toString(),
    );
    _initWaypointControllers();
  }

  void _initWaypointControllers() {
    _waypointControllers = _currentConfig.path.map((point) {
      return _WaypointControllers(
        time: TextEditingController(text: point.timeMs.toString()),
        roll: TextEditingController(text: point.rollDeg.toStringAsFixed(1)),
        pitch: TextEditingController(text: point.pitchDeg.toStringAsFixed(1)),
        yaw: TextEditingController(text: point.yawDeg.toStringAsFixed(1)),
      );
    }).toList();
  }

  @override
  void didUpdateWidget(HomeMovementConfigPanel oldWidget) {
    super.didUpdateWidget(oldWidget);
    // Only reinitialize if config changed AND it's different from our internal state
    // This prevents controller recreation when the change came from our own onChanged
    if (widget.config != oldWidget.config &&
        widget.config != null &&
        widget.config != _currentConfig) {
      setState(() {
        _currentConfig = widget.config!;
        _periodController.text = _currentConfig.periodMs.toString();
        _disposeWaypointControllers();
        _initWaypointControllers();
      });
    }
  }

  void _disposeWaypointControllers() {
    for (final controllers in _waypointControllers) {
      controllers.dispose();
    }
  }

  @override
  void dispose() {
    _periodController.dispose();
    _disposeWaypointControllers();
    super.dispose();
  }

  void _updateConfig(HomeMovementConfig newConfig, {bool rebuild = true}) {
    _currentConfig = newConfig;
    widget.onConfigChanged(newConfig);
    if (rebuild) {
      setState(() {});
    }
  }

  /// Sync all text controller values to the config
  /// Call this before operations that use _currentConfig.path
  void _syncControllersToConfig() {
    final newPath = <PathPoint>[];
    for (int i = 0; i < _currentConfig.path.length && i < _waypointControllers.length; i++) {
      final controllers = _waypointControllers[i];
      final currentPoint = _currentConfig.path[i];
      newPath.add(PathPoint(
        timeMs: int.tryParse(controllers.time.text) ?? currentPoint.timeMs,
        rollDeg: double.tryParse(controllers.roll.text) ?? currentPoint.rollDeg,
        pitchDeg: double.tryParse(controllers.pitch.text) ?? currentPoint.pitchDeg,
        yawDeg: double.tryParse(controllers.yaw.text) ?? currentPoint.yawDeg,
      ));
    }
    if (newPath.isNotEmpty) {
      _currentConfig = _currentConfig.copyWith(path: newPath);
    }
  }

  void _addWaypoint() {
    // Sync existing controller values first
    _syncControllersToConfig();

    final lastPoint = _currentConfig.path.isNotEmpty
        ? _currentConfig.path.last
        : const PathPoint(timeMs: 0, rollDeg: 0.0, pitchDeg: 0.0);

    final newPoint = PathPoint(
      timeMs: lastPoint.timeMs + 1000, // Default 1 second after last
      rollDeg: 0.0,
      pitchDeg: 0.0,
      yawDeg: 0.0,
    );

    final newPath = [..._currentConfig.path, newPoint];
    _waypointControllers.add(_WaypointControllers(
      time: TextEditingController(text: newPoint.timeMs.toString()),
      roll: TextEditingController(text: '0.0'),
      pitch: TextEditingController(text: '0.0'),
      yaw: TextEditingController(text: '0.0'),
    ));

    _updateConfig(_currentConfig.copyWith(path: newPath));
  }

  void _removeWaypoint(int index) {
    if (_currentConfig.path.length <= 1) return; // Keep at least one waypoint

    // Sync existing controller values first
    _syncControllersToConfig();

    final newPath = List<PathPoint>.from(_currentConfig.path)..removeAt(index);
    _waypointControllers[index].dispose();
    _waypointControllers.removeAt(index);

    _updateConfig(_currentConfig.copyWith(path: newPath));
  }

  void _updateWaypoint(int index, PathPoint newPoint, {bool rebuild = true}) {
    final newPath = List<PathPoint>.from(_currentConfig.path);
    newPath[index] = newPoint;
    _updateConfig(_currentConfig.copyWith(path: newPath), rebuild: rebuild);
  }

  @override
  Widget build(BuildContext context) {
    final isDisabled = widget.sessionActive;

    return Column(
      crossAxisAlignment: CrossAxisAlignment.start,
      children: [
        _buildPeriodModeSection(isDisabled),
        const SizedBox(height: 16),
        _buildWaypointTable(isDisabled),
        const SizedBox(height: 8),
        if (!isDisabled)
          TextButton.icon(
            onPressed: _addWaypoint,
            icon: const Icon(Icons.add, size: 18),
            label: const Text('Add Waypoint'),
          ),
        if (!_currentConfig.isValid)
          Padding(
            padding: const EdgeInsets.only(top: 8),
            child: Text(
              _getValidationError(),
              style: TextStyle(color: Theme.of(context).colorScheme.error, fontSize: 12),
            ),
          ),
      ],
    );
  }

  Widget _buildPeriodModeSection(bool isDisabled) {
    return Row(
      children: [
        const Text('Period (ms): '),
        SizedBox(
          width: 100,
          child: TextField(
            controller: _periodController,
            enabled: !isDisabled,
            keyboardType: TextInputType.number,
            inputFormatters: [FilteringTextInputFormatter.digitsOnly],
            decoration: const InputDecoration(
              isDense: true,
              contentPadding: EdgeInsets.symmetric(horizontal: 8, vertical: 8),
              hintText: '0',
            ),
            onChanged: (value) {
              final periodMs = int.tryParse(value) ?? _currentConfig.periodMs;
              _updateConfig(_currentConfig.copyWith(periodMs: periodMs), rebuild: false);
            },
            onEditingComplete: () {
              final periodMs = int.tryParse(_periodController.text) ?? _currentConfig.periodMs;
              _updateConfig(_currentConfig.copyWith(periodMs: periodMs));
            },
          ),
        ),
        const SizedBox(width: 8),
        Text(
          _currentConfig.isOneShot ? '(one-shot)' : '(looping)',
          style: TextStyle(fontSize: 12, color: Colors.grey.shade600),
        ),
      ],
    );
  }

  Widget _buildWaypointTable(bool isDisabled) {
    return Column(
      crossAxisAlignment: CrossAxisAlignment.start,
      children: [
        const Text(
          'Waypoints',
          style: TextStyle(fontWeight: FontWeight.bold),
        ),
        const SizedBox(height: 8),
        // Header row
        Row(
          children: const [
            SizedBox(width: 80, child: Text('Time (ms)', style: TextStyle(fontSize: 12, fontWeight: FontWeight.w500))),
            SizedBox(width: 8),
            SizedBox(width: 70, child: Text('Roll (°)', style: TextStyle(fontSize: 12, fontWeight: FontWeight.w500))),
            SizedBox(width: 8),
            SizedBox(width: 70, child: Text('Pitch (°)', style: TextStyle(fontSize: 12, fontWeight: FontWeight.w500))),
            SizedBox(width: 8),
            SizedBox(width: 70, child: Text('Yaw (°)', style: TextStyle(fontSize: 12, fontWeight: FontWeight.w500))),
            SizedBox(width: 40), // Space for delete button
          ],
        ),
        const Divider(height: 8),
        // Data rows
        ...List.generate(_currentConfig.path.length, (index) {
          return _buildWaypointRow(index, isDisabled);
        }),
      ],
    );
  }

  Widget _buildWaypointRow(int index, bool isDisabled) {
    final point = _currentConfig.path[index];
    final controllers = _waypointControllers[index];

    return Padding(
      padding: const EdgeInsets.symmetric(vertical: 4),
      child: Row(
        children: [
          // Time input
          SizedBox(
            width: 80,
            child: TextField(
              controller: controllers.time,
              enabled: !isDisabled,
              keyboardType: TextInputType.number,
              inputFormatters: [FilteringTextInputFormatter.digitsOnly],
              decoration: InputDecoration(
                isDense: true,
                contentPadding: const EdgeInsets.symmetric(horizontal: 8, vertical: 8),
                errorText: int.tryParse(controllers.time.text) == null ? '' : null,
              ),
              onChanged: (value) {
                final timeMs = int.tryParse(value) ?? point.timeMs;
                _updateWaypoint(index, point.copyWith(timeMs: timeMs), rebuild: false);
              },
              onEditingComplete: () {
                final timeMs = int.tryParse(controllers.time.text) ?? point.timeMs;
                _updateWaypoint(index, point.copyWith(timeMs: timeMs));
              },
            ),
          ),
          const SizedBox(width: 8),
          // Roll input
          SizedBox(
            width: 70,
            child: TextField(
              controller: controllers.roll,
              enabled: !isDisabled,
              keyboardType: const TextInputType.numberWithOptions(decimal: true, signed: true),
              inputFormatters: [FilteringTextInputFormatter.allow(RegExp(r'^-?\d*\.?\d*'))],
              decoration: InputDecoration(
                isDense: true,
                contentPadding: const EdgeInsets.symmetric(horizontal: 8, vertical: 8),
                errorText: _isAngleValid(controllers.roll.text) ? null : '',
              ),
              onChanged: (value) {
                final rollDeg = double.tryParse(value) ?? point.rollDeg;
                _updateWaypoint(index, point.copyWith(rollDeg: rollDeg), rebuild: false);
              },
              onEditingComplete: () {
                final rollDeg = double.tryParse(controllers.roll.text) ?? point.rollDeg;
                _updateWaypoint(index, point.copyWith(rollDeg: rollDeg));
              },
            ),
          ),
          const SizedBox(width: 8),
          // Pitch input
          SizedBox(
            width: 70,
            child: TextField(
              controller: controllers.pitch,
              enabled: !isDisabled,
              keyboardType: const TextInputType.numberWithOptions(decimal: true, signed: true),
              inputFormatters: [FilteringTextInputFormatter.allow(RegExp(r'^-?\d*\.?\d*'))],
              decoration: InputDecoration(
                isDense: true,
                contentPadding: const EdgeInsets.symmetric(horizontal: 8, vertical: 8),
                errorText: _isAngleValid(controllers.pitch.text) ? null : '',
              ),
              onChanged: (value) {
                final pitchDeg = double.tryParse(value) ?? point.pitchDeg;
                _updateWaypoint(index, point.copyWith(pitchDeg: pitchDeg), rebuild: false);
              },
              onEditingComplete: () {
                final pitchDeg = double.tryParse(controllers.pitch.text) ?? point.pitchDeg;
                _updateWaypoint(index, point.copyWith(pitchDeg: pitchDeg));
              },
            ),
          ),
          const SizedBox(width: 8),
          // Yaw input
          SizedBox(
            width: 70,
            child: TextField(
              controller: controllers.yaw,
              enabled: !isDisabled,
              keyboardType: const TextInputType.numberWithOptions(decimal: true, signed: true),
              inputFormatters: [FilteringTextInputFormatter.allow(RegExp(r'^-?\d*\.?\d*'))],
              decoration: InputDecoration(
                isDense: true,
                contentPadding: const EdgeInsets.symmetric(horizontal: 8, vertical: 8),
                errorText: _isAngleValid(controllers.yaw.text) ? null : '',
              ),
              onChanged: (value) {
                final yawDeg = double.tryParse(value) ?? point.yawDeg;
                _updateWaypoint(index, point.copyWith(yawDeg: yawDeg), rebuild: false);
              },
              onEditingComplete: () {
                final yawDeg = double.tryParse(controllers.yaw.text) ?? point.yawDeg;
                _updateWaypoint(index, point.copyWith(yawDeg: yawDeg));
              },
            ),
          ),
          // Delete button
          SizedBox(
            width: 40,
            child: _currentConfig.path.length > 1 && !isDisabled
                ? IconButton(
                    icon: const Icon(Icons.delete_outline, size: 18),
                    padding: EdgeInsets.zero,
                    constraints: const BoxConstraints(),
                    onPressed: () => _removeWaypoint(index),
                  )
                : null,
          ),
        ],
      ),
    );
  }

  bool _isAngleValid(String value) {
    final angle = double.tryParse(value);
    if (angle == null) return false;
    return angle >= -45.0 && angle <= 45.0;
  }

  String _getValidationError() {
    if (_currentConfig.path.isEmpty) {
      return 'At least one waypoint is required';
    }

    for (int i = 0; i < _currentConfig.path.length; i++) {
      final point = _currentConfig.path[i];
      if (!point.isValid) {
        return 'Waypoint ${i + 1}: Angles must be between -45° and 45°';
      }
    }

    // Check path is sorted by time
    for (int i = 1; i < _currentConfig.path.length; i++) {
      if (_currentConfig.path[i].timeMs < _currentConfig.path[i - 1].timeMs) {
        return 'Waypoints must be sorted by time';
      }
    }

    // Check period >= duration for looping mode (period > 0)
    if (_currentConfig.isLooping && _currentConfig.periodMs < _currentConfig.duration) {
      return 'Period must be >= last waypoint time (${_currentConfig.duration}ms) for looping';
    }

    return '';
  }
}

/// Helper class to manage TextEditingControllers for a waypoint
class _WaypointControllers {
  final TextEditingController time;
  final TextEditingController roll;
  final TextEditingController pitch;
  final TextEditingController yaw;

  _WaypointControllers({
    required this.time,
    required this.roll,
    required this.pitch,
    required this.yaw,
  });

  void dispose() {
    time.dispose();
    roll.dispose();
    pitch.dispose();
    yaw.dispose();
  }
}
