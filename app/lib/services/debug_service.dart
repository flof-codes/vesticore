import 'package:flutter/foundation.dart';

/// Simple debug service for filtered logging
class DebugService {
  static final DebugService _instance = DebugService._internal();
  factory DebugService() => _instance;
  DebugService._internal();

  // Debug levels
  static const int errorLevel = 0;
  static const int warningLevel = 1;
  static const int infoLevel = 2;
  static const int debugLevel = 3;
  static const int verboseLevel = 4;

  // Debug categories
  static const String general = 'GENERAL';
  static const String ble = 'BLE';
  static const String streaming = 'STREAMING';
  static const String jumpProgram = 'JUMP_PROGRAM';
  static const String modeTransition = 'MODE_TRANSITION';
  static const String exercise = 'EXERCISE';
  static const String session = 'SESSION';

  // Configuration
  int _currentLevel = debugLevel;
  final Set<String> _enabledCategories = {};

  // Disable specific noisy categories by default (but enable STREAMING for debugging)
  final Set<String> _disabledCategories = {ble, exercise};

  void setLevel(int level) {
    _currentLevel = level;
  }

  void enableCategory(String category) {
    _enabledCategories.add(category);
    _disabledCategories.remove(category);
  }

  void disableCategory(String category) {
    _disabledCategories.add(category);
    _enabledCategories.remove(category);
  }

  void log(
    String message, {
    String category = general,
    int level = infoLevel,
    bool forceShow = false,
  }) {
    // Skip if level is too high
    if (level > _currentLevel && !forceShow) return;

    // Skip if category is disabled
    if (_disabledCategories.contains(category) && !forceShow) return;

    // If enabled categories is not empty, only show if category is in enabled list
    // Otherwise, show all non-disabled categories
    if (_enabledCategories.isNotEmpty &&
        !_enabledCategories.contains(category) &&
        !forceShow) {
      return;
    }

    final levelStr = _levelToString(level);
    final timestamp = DateTime.now().toIso8601String().substring(11, 23);

    debugPrint('[$timestamp] [$levelStr] [$category] $message');
  }

  void error(String message, {String category = general}) {
    log(message, category: category, level: errorLevel, forceShow: true);
  }

  void warning(String message, {String category = general}) {
    log(message, category: category, level: warningLevel);
  }

  void info(String message, {String category = general}) {
    log(message, category: category, level: infoLevel);
  }

  void debug(String message, {String category = general}) {
    log(message, category: category, level: debugLevel);
  }

  void verbose(String message, {String category = general}) {
    log(message, category: category, level: verboseLevel);
  }

  String _levelToString(int level) {
    switch (level) {
      case errorLevel:
        return 'ERROR';
      case warningLevel:
        return 'WARN';
      case infoLevel:
        return 'INFO';
      case debugLevel:
        return 'DEBUG';
      case verboseLevel:
        return 'VERB';
      default:
        return 'UNKN';
    }
  }

  // Convenience method for jump program debugging
  void logJumpProgram(String message, {int level = infoLevel}) {
    log(message, category: jumpProgram, level: level);
  }

  // Convenience method for mode transition debugging
  void logModeTransition(String message, {int level = infoLevel}) {
    log(message, category: modeTransition, level: level);
  }

  // Convenience method for streaming debugging
  void logStreaming(String message, {int level = infoLevel}) {
    log(message, category: streaming, level: level);
  }
}

// Global instance for easy access
final debugService = DebugService();
