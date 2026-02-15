import 'dart:async';
import 'package:app/models/session/core/deadzone_sample.dart';
import 'debug_service.dart';

/// Centralized deadzone management service
/// Unifies deadzone state across all app components
class DeadzoneManager {
  // Current deadzone state
  double _currentDeadZone = 5.0;
  bool _autoDeadZoneEnabled = false;
  double _manualDeadZone = 5.0;
  bool _showDeadZone = true;

  // Exercise-specific deadzone
  double? _exerciseDeadZone;

  // Deadzone history tracking
  final List<DeadzoneSample> _deadZoneHistory = [];
  static const int _maxHistoryPoints = 100;

  // Stream controllers for reactive updates
  final _deadzoneUpdateController = StreamController<double?>.broadcast();
  final _historyUpdateController =
      StreamController<List<DeadzoneSample>>.broadcast();

  // Getters for current state
  double get currentDeadZone => _currentDeadZone;
  bool get autoDeadZoneEnabled => _autoDeadZoneEnabled;
  double get manualDeadZone => _manualDeadZone;
  bool get showDeadZone => _showDeadZone;
  double? get exerciseDeadZone => _exerciseDeadZone;
  List<DeadzoneSample> get deadZoneHistory =>
      List.unmodifiable(_deadZoneHistory);

  // Streams for reactive UI updates
  Stream<double?> get deadzoneUpdateStream => _deadzoneUpdateController.stream;
  Stream<List<DeadzoneSample>> get historyUpdateStream =>
      _historyUpdateController.stream;

  /// Get the effective deadzone value based on priority system
  /// Priority: auto > manual > exercise > default
  double? get effectiveDeadZone {
    if (!_showDeadZone) {
      debugService.debug('effectiveDeadZone: null (display disabled)', category: DebugService.streaming);
      return null;
    }

    double? result;
    String source;

    if (_autoDeadZoneEnabled && _currentDeadZone > 0) {
      result = _currentDeadZone;
      source = 'auto';
    } else if (_manualDeadZone > 0) {
      result = _manualDeadZone;
      source = 'manual';
    } else if (_exerciseDeadZone != null && _exerciseDeadZone! > 0) {
      result = _exerciseDeadZone;
      source = 'exercise';
    } else {
      result = 5.0;
      source = 'default';
    }

    debugService.debug('effectiveDeadZone: ${result?.toStringAsFixed(1) ?? 'null'}° (source: $source)', category: DebugService.streaming);
    return result;
  }

  /// Update auto deadzone from device parameter updates
  void updateAutoDeadZone(double value, DateTime timestamp) {
    debugService.debug('updateAutoDeadZone: ${value.toStringAsFixed(1)}°', category: DebugService.streaming);

    final oldEffective = effectiveDeadZone;

    _currentDeadZone = value;
    _autoDeadZoneEnabled = true;

    final newEffective = effectiveDeadZone;

    // Emit update if effective deadzone changed
    if (oldEffective != newEffective) {
      _deadzoneUpdateController.add(newEffective);
      debugService.debug('Effective deadzone changed: ${oldEffective?.toStringAsFixed(1)} → ${newEffective?.toStringAsFixed(1)}', category: DebugService.streaming);
    }
  }

  /// Set manual deadzone value
  void setManualDeadZone(double value) {
    debugService.debug('setManualDeadZone: ${value.toStringAsFixed(1)}°', category: DebugService.streaming);

    final oldEffective = effectiveDeadZone;

    _manualDeadZone = value;

    // If not in auto mode, this will affect the effective deadzone
    if (!_autoDeadZoneEnabled) {
      final newEffective = effectiveDeadZone;
      if (oldEffective != newEffective) {
        _deadzoneUpdateController.add(newEffective);
        debugService.debug('Effective deadzone changed: ${oldEffective?.toStringAsFixed(1)} → ${newEffective?.toStringAsFixed(1)}', category: DebugService.streaming);
      }
    }
  }

  /// Set exercise-specific deadzone
  void setExerciseDeadZone(dynamic deadZoneValue) {
    debugService.debug('setExerciseDeadZone: $deadZoneValue', category: DebugService.streaming);

    final oldEffective = effectiveDeadZone;

    if (deadZoneValue is double) {
      _exerciseDeadZone = deadZoneValue;
    } else if (deadZoneValue is String) {
      if (deadZoneValue.startsWith('auto')) {
        // Auto deadzone string - extract factor if present
        if (deadZoneValue.contains(':')) {
          final factor = double.tryParse(deadZoneValue.split(':')[1]) ?? 1.0;
          _exerciseDeadZone = 5.0 * factor; // Use factor with base deadzone
        } else {
          _exerciseDeadZone = 5.0; // Default auto deadzone
        }
      } else {
        // Try to parse as double
        _exerciseDeadZone = double.tryParse(deadZoneValue);
      }
    } else {
      _exerciseDeadZone = null;
    }

    final newEffective = effectiveDeadZone;
    if (oldEffective != newEffective) {
      _deadzoneUpdateController.add(newEffective);
      debugService.debug('Effective deadzone changed: ${oldEffective?.toStringAsFixed(1)} → ${newEffective?.toStringAsFixed(1)}', category: DebugService.streaming);
    }
  }

  /// Toggle deadzone display on/off
  void setShowDeadZone(bool show) {
    debugService.debug('setShowDeadZone: $show', category: DebugService.streaming);

    final oldEffective = effectiveDeadZone;
    _showDeadZone = show;
    final newEffective = effectiveDeadZone;

    if (oldEffective != newEffective) {
      _deadzoneUpdateController.add(newEffective);
    }
  }

  /// Disable auto deadzone mode
  void disableAutoDeadZone() {
    debugService.debug('disableAutoDeadZone', category: DebugService.streaming);

    final oldEffective = effectiveDeadZone;
    _autoDeadZoneEnabled = false;
    final newEffective = effectiveDeadZone;

    if (oldEffective != newEffective) {
      _deadzoneUpdateController.add(newEffective);
      debugService.debug('Effective deadzone changed: ${oldEffective?.toStringAsFixed(1)} → ${newEffective?.toStringAsFixed(1)}', category: DebugService.streaming);
    }
  }

  /// Add deadzone history point
  void addHistoryPoint(DeadzoneSample point) {
    debugService.debug('addHistoryPoint: pitch=${point.pitchThreshold.toStringAsFixed(1)}°, roll=${point.rollThreshold.toStringAsFixed(1)}° at ${point.timestamp}ms', category: DebugService.streaming);

    _deadZoneHistory.add(point);

    // Maintain max history size
    if (_deadZoneHistory.length > _maxHistoryPoints) {
      _deadZoneHistory.removeAt(0);
    }

    // Emit history update
    _historyUpdateController.add(List.unmodifiable(_deadZoneHistory));

    debugService.debug('History now has ${_deadZoneHistory.length} points', category: DebugService.streaming);
  }

  /// Clear deadzone history
  void clearHistory() {
    debugService.debug('clearHistory', category: DebugService.streaming);
    _deadZoneHistory.clear();
    _historyUpdateController.add(List.unmodifiable(_deadZoneHistory));
  }

  /// Reset to default state
  void reset() {
    debugService.debug('reset', category: DebugService.streaming);

    _currentDeadZone = 5.0;
    _autoDeadZoneEnabled = false;
    _manualDeadZone = 5.0;
    _showDeadZone = true;
    _exerciseDeadZone = null;
    clearHistory();

    _deadzoneUpdateController.add(effectiveDeadZone);
  }

  /// Dispose of resources
  void dispose() {
    debugService.debug('dispose', category: DebugService.streaming);
    _deadzoneUpdateController.close();
    _historyUpdateController.close();
  }
}
