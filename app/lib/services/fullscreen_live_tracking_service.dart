import 'package:flutter/foundation.dart';

/// Service that manages the fullscreen live tracking overlay state.
/// Supports both global enabling (for all exercises) and per-exercise enabling.
class FullscreenLiveTrackingService extends ChangeNotifier {
  // Global enable/disable state
  bool _globallyEnabled = false;
  
  // Track if manually closed for current exercise
  bool _closedForCurrentExercise = false;
  
  // Track if enabled for current exercise
  bool _enabledForCurrentExercise = false;
  
  /// Enable fullscreen tracking globally for all exercises
  void enableGlobally() {
    _globallyEnabled = true;
    _closedForCurrentExercise = false;
    notifyListeners();
  }
  
  /// Disable fullscreen tracking globally
  void disableGlobally() {
    _globallyEnabled = false;
    _closedForCurrentExercise = false;
    _enabledForCurrentExercise = false;
    notifyListeners();
  }
  
  /// Enable fullscreen tracking for the current exercise only
  void enableForExercise() {
    _closedForCurrentExercise = false;
    _enabledForCurrentExercise = true;
    notifyListeners();
  }
  
  /// Disable fullscreen tracking for the current exercise
  void disableForExercise() {
    _enabledForCurrentExercise = false;
    _closedForCurrentExercise = false;
    notifyListeners();
  }
  
  /// Called when user manually closes the fullscreen view
  void userClosed() {
    _closedForCurrentExercise = true;
    notifyListeners();
  }

  /// Called when user wants to reopen the fullscreen view after closing it
  void reopen() {
    _closedForCurrentExercise = false;
    notifyListeners();
  }
  
  /// Reset state for the next exercise (useful in global mode)
  void resetForNextExercise() {
    _closedForCurrentExercise = false;
    if (_globallyEnabled) {
      notifyListeners();
    }
  }
  
  /// Whether the fullscreen view should be shown
  /// Returns true if either globally enabled OR enabled for exercise
  /// AND not closed by user for current exercise
  bool get shouldShow => 
    (_globallyEnabled || _enabledForCurrentExercise) && !_closedForCurrentExercise;
  
  /// Whether globally enabled
  bool get isGloballyEnabled => _globallyEnabled;
  
  /// Whether enabled for current exercise
  bool get isEnabledForExercise => _enabledForCurrentExercise;
  
  /// Whether user closed for current exercise
  bool get isClosedByUser => _closedForCurrentExercise;

  /// Whether tracking is active (enabled) but user closed the view
  /// Used to show a "reopen" button
  bool get canReopen =>
      (_globallyEnabled || _enabledForCurrentExercise) && _closedForCurrentExercise;
}