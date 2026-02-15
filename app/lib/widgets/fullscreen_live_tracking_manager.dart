import 'dart:async';
import 'package:flutter/material.dart';
import '../services/fullscreen_live_tracking_service.dart';
import '../services/service_locator.dart';
import '../services/streaming/device_streams.dart';
import '../models/session/core/orientation_sample.dart';
import '../models/session/core/deadzone_sample.dart';
import '../models/session/core/home_position_sample.dart';
import '../models/exercise_config.dart';
import '../models/deadzone_config.dart';
import '../utils/exponential_average_filter.dart';
import 'console/fullscreen_live_tracking_widget.dart';

/// Manager widget that handles showing/hiding the fullscreen live tracking overlay.
/// Listens to both the service state and live data availability.
class FullscreenLiveTrackingManager extends StatefulWidget {
  final Widget child;
  final DeviceStreams deviceStreams;
  // Volume control
  final double volume;
  final ValueChanged<double> onVolumeChanged;
  final bool isVolumeEnabled;
  final double? batteryPercentage;

  const FullscreenLiveTrackingManager({
    super.key,
    required this.child,
    required this.deviceStreams,
    required this.volume,
    required this.onVolumeChanged,
    this.isVolumeEnabled = true,
    this.batteryPercentage,
  });

  @override
  State<FullscreenLiveTrackingManager> createState() =>
      _FullscreenLiveTrackingManagerState();
}

class _FullscreenLiveTrackingManagerState
    extends State<FullscreenLiveTrackingManager> {
  StreamSubscription<OrientationSample>? _orientationSubscription;
  StreamSubscription<DeadzoneSample>? _deadzoneSubscription;
  StreamSubscription<HomePositionSample>? _homePositionSubscription;
  StreamSubscription<ExerciseState>? _systemEventSubscription;
  StreamSubscription<ExerciseConfig?>? _exerciseConfigSubscription;
  Timer? _dataTimeoutTimer;
  Timer? _displayUpdateTimer;
  bool _isShowingOverlay = false;

  // Live data
  final List<OrientationSample> _liveOrientationData = [];
  final List<HomePositionSample> _liveHomePositionData = [];
  DeadzoneConfig? _deadzoneConfig;
  double? _currentPitchThreshold;
  double? _currentRollThreshold;
  double? _currentYawThreshold;
  
  // Exponential averaging filter for BLE rate → 30fps display
  final OrientationSmoothingFilter _emaFilter = OrientationSmoothingFilter();
  OrientationSample? _latestSmoothedSample;
  bool _hasNewData = false;

  // Callback for overlay updates (replaces ChangeNotifier pattern)
  VoidCallback? _overlayUpdateCallback;

  @override
  void initState() {
    super.initState();
    getIt<FullscreenLiveTrackingService>().addListener(_onServiceStateChanged);
    _setupDataSubscriptions();
  }

  @override
  void dispose() {
    // Cancel timers and subscriptions first
    _dataTimeoutTimer?.cancel();
    _displayUpdateTimer?.cancel();
    _orientationSubscription?.cancel();
    _deadzoneSubscription?.cancel();
    _homePositionSubscription?.cancel();
    _systemEventSubscription?.cancel();
    _exerciseConfigSubscription?.cancel();

    // Remove listeners
    getIt<FullscreenLiveTrackingService>().removeListener(_onServiceStateChanged);

    // Call super.dispose() last
    super.dispose();
  }

  void _registerOverlayCallback(VoidCallback callback) {
    _overlayUpdateCallback = callback;
  }

  void _unregisterOverlayCallback() {
    _overlayUpdateCallback = null;
  }

  void _notifyOverlay() {
    _overlayUpdateCallback?.call();
  }

  void _setupDataSubscriptions() {
    // Setup 30fps display update timer
    _displayUpdateTimer = Timer.periodic(
      const Duration(milliseconds: 33), // ~30fps
      (_) => _updateDisplay(),
    );

    // Listen to exercise config to get initial deadzone from sent config
    // This ensures deadzone is shown even when deadzone streaming is disabled (static deadzone)
    _exerciseConfigSubscription = widget.deviceStreams.exerciseConfigStream
        .listen((config) {
      if (!mounted) return;

      if (config != null && config.segments.isNotEmpty) {
        final firstSegment = config.segments.first;
        final segmentDeadzone = firstSegment.deadzoneConfig;

        if (segmentDeadzone != null) {
          setState(() {
            _deadzoneConfig = segmentDeadzone;
            // Extract initial thresholds from config
            final pitchConfig = segmentDeadzone.effectivePitch;
            final rollConfig = segmentDeadzone.effectiveRoll;
            _currentPitchThreshold = pitchConfig?.initialSizeDeg;
            _currentRollThreshold = rollConfig?.initialSizeDeg;
            // Yaw threshold from config if available
            final yawConfig = segmentDeadzone.yaw;
            _currentYawThreshold = yawConfig?.initialSizeDeg;
          });
          _notifyOverlay();
        }
      } else if (config == null) {
        // Exercise ended - clear deadzone config
        setState(() {
          _deadzoneConfig = null;
          _currentPitchThreshold = null;
          _currentRollThreshold = null;
          _currentYawThreshold = null;
        });
        _notifyOverlay();
      }
    });

    // Listen to orientation data at configured BLE rate
    _orientationSubscription = widget.deviceStreams.liveOrientationStream
        .listen((sample) {
          if (!mounted) return;

          // Process through exponential moving average filter
          _emaFilter.update(sample);
          _latestSmoothedSample = _emaFilter.getCurrentAverage();
          _hasNewData = true;

          // Reset timeout timer
          _resetDataTimeout();

          // Check if we should show overlay (only if service says show and we're not already showing)
          if (getIt<FullscreenLiveTrackingService>().shouldShow && !_isShowingOverlay) {
            _showOverlay();
          }
        });

    // Listen to live deadzone updates (overrides config-based values when streaming is enabled)
    _deadzoneSubscription = widget.deviceStreams.liveDeadzoneStream.listen((
      sample,
    ) {
      if (!mounted) return;

      setState(() {
        // Update deadzone thresholds from live stream
        // This overrides the initial config values when deadzone streaming is enabled
        _deadzoneConfig = DeadzoneConfig.explicit(
          roll: DeadzoneAxisConfig.static(initSizeDeg: sample.rollThreshold),
          pitch: DeadzoneAxisConfig.static(initSizeDeg: sample.pitchThreshold),
        );
        _currentPitchThreshold = sample.pitchThreshold;
        _currentRollThreshold = sample.rollThreshold;
        _currentYawThreshold = sample.yawThreshold;
      });

      // Notify overlay to update
      _notifyOverlay();
    });

    // Listen to live home position updates for movement offset
    _homePositionSubscription = widget.deviceStreams.liveHomePositionStream
        .listen((sample) {
      if (!mounted) return;

      setState(() {
        _liveHomePositionData.add(sample);
        // Keep only last 10 samples (we only need the latest)
        if (_liveHomePositionData.length > 10) {
          _liveHomePositionData.removeAt(0);
        }
      });

      _notifyOverlay();
    });

    // Listen to system events for exercise lifecycle
    bool wasExerciseActive = false;
    _systemEventSubscription = widget.deviceStreams.exerciseStateStream.listen((
      state,
    ) {
      if (!mounted) return;

      final isNowActive = state.isActive;

      // Detect exercise start (transition from inactive to active)
      if (isNowActive && !wasExerciseActive) {
        wasExerciseActive = true;
        // Clear orientation and home position data when new exercise starts
        // Note: Don't clear deadzone here - exerciseConfigStream will set it from config
        setState(() {
          _liveOrientationData.clear();
          _liveHomePositionData.clear();
          _emaFilter.reset();
          _latestSmoothedSample = null;
          _hasNewData = false;
        });
        // Notify overlay to update
        _notifyOverlay();
      } else if (!isNowActive && wasExerciseActive) {
        // Detect exercise end (transition from active to inactive)
        wasExerciseActive = false;
        // Clear orientation and home position data when exercise ends
        // Note: Deadzone config is cleared by exerciseConfigStream (emits null on end)
        setState(() {
          _liveOrientationData.clear();
          _liveHomePositionData.clear();
          _emaFilter.reset();
          _latestSmoothedSample = null;
          _hasNewData = false;
        });
        // Notify overlay to update
        _notifyOverlay();

        // Hide overlay if showing
        if (_isShowingOverlay) {
          _hideOverlay();
        }
      }
    });
  }

  void _resetDataTimeout() {
    _dataTimeoutTimer?.cancel();
    _dataTimeoutTimer = Timer(const Duration(seconds: 1), () {
      // No data for 1 second - hide overlay if showing
      if (_isShowingOverlay) {
        _hideOverlay();
      }
    });
  }
  
  void _updateDisplay() {
    if (!mounted || !_hasNewData || _latestSmoothedSample == null) return;
    
    // Add the smoothed sample to display data
    setState(() {
      _liveOrientationData.add(_latestSmoothedSample!);
      // Keep only last 75 samples for performance (2.5 seconds at 30fps)
      if (_liveOrientationData.length > 75) {
        _liveOrientationData.removeAt(0);
      }
      _hasNewData = false;
    });
    
    // Notify overlay to update
    _notifyOverlay();
  }

  void _onServiceStateChanged() {
    // Only this manager instance should control overlays it created
    // Check if we should show overlay (only if we have data and service says show)
    if (getIt<FullscreenLiveTrackingService>().shouldShow && _liveOrientationData.isNotEmpty && !_isShowingOverlay) {
      _showOverlay();
    }
    // Note: We don't hide overlay here based on service state changes from other managers
    // The overlay is only hidden via _onUserClosed() which is called from our own overlay's close button

    // Trigger rebuild for floating button visibility
    if (mounted) {
      setState(() {});
    }
  }

  void _showOverlay() {
    if (_isShowingOverlay) return;

    setState(() {
      _isShowingOverlay = true;
    });

    // Navigate to fullscreen view with a stateful builder for reactive updates
    Navigator.of(context)
        .push(
          PageRouteBuilder(
            opaque: false,
            barrierDismissible: false,
            barrierColor: Colors.black.withValues(alpha: 0.5),
            pageBuilder: (context, animation, secondaryAnimation) {
              return FadeTransition(
                opacity: animation,
                child: _FullscreenOverlay(manager: this),
              );
            },
          ),
        )
        .then((_) {
          // Clean up when route is popped
          if (mounted) {
            setState(() {
              _isShowingOverlay = false;
            });
          }
        });
  }

  void _hideOverlay() {
    if (!_isShowingOverlay) return;

    // Pop the fullscreen route
    if (Navigator.of(context).canPop()) {
      Navigator.of(context).pop();
    }

    setState(() {
      _isShowingOverlay = false;
    });
  }

  void _onUserClosed() {
    // Notify service that user closed
    getIt<FullscreenLiveTrackingService>().userClosed();

    // Hide overlay
    _hideOverlay();
  }

  void _onReopenPressed() {
    getIt<FullscreenLiveTrackingService>().reopen();
  }

  @override
  Widget build(BuildContext context) {
    // Show floating button when tracking can be reopened (user closed but tracking still active)
    final showReopenButton = getIt<FullscreenLiveTrackingService>().canReopen && _liveOrientationData.isNotEmpty;

    if (!showReopenButton) {
      return widget.child;
    }

    return Stack(
      children: [
        widget.child,
        Positioned(
          right: 16,
          bottom: 80, // Above volume control
          child: FloatingActionButton.extended(
            onPressed: _onReopenPressed,
            backgroundColor: Colors.blue,
            icon: const Icon(Icons.fullscreen, color: Colors.white),
            label: const Text(
              'Live View',
              style: TextStyle(color: Colors.white),
            ),
          ),
        ),
      ],
    );
  }
}

/// Internal overlay widget that listens to manager state changes
class _FullscreenOverlay extends StatefulWidget {
  final _FullscreenLiveTrackingManagerState manager;

  const _FullscreenOverlay({required this.manager});

  @override
  State<_FullscreenOverlay> createState() => _FullscreenOverlayState();
}

class _FullscreenOverlayState extends State<_FullscreenOverlay> {
  @override
  Widget build(BuildContext context) {
    // This rebuilds when manager calls setState
    return FullscreenLiveTrackingWidget(
      data: widget.manager._liveOrientationData,
      onCancel: widget.manager._onUserClosed,
      maxDataPoints: 75,
      deadzoneConfig: widget.manager._deadzoneConfig,
      currentPitchThreshold: widget.manager._currentPitchThreshold,
      currentRollThreshold: widget.manager._currentRollThreshold,
      currentYawThreshold: widget.manager._currentYawThreshold,
      movementPitchOffset: widget.manager._liveHomePositionData.isNotEmpty
          ? widget.manager._liveHomePositionData.last.movePitchOffset
          : null,
      movementRollOffset: widget.manager._liveHomePositionData.isNotEmpty
          ? widget.manager._liveHomePositionData.last.moveRollOffset
          : null,
      volume: widget.manager.widget.volume,
      onVolumeChanged: widget.manager.widget.onVolumeChanged,
      isVolumeEnabled: widget.manager.widget.isVolumeEnabled,
      batteryPercentage: widget.manager.widget.batteryPercentage,
    );
  }

  @override
  void initState() {
    super.initState();
    // Register callback for manager state changes
    widget.manager._registerOverlayCallback(_onManagerStateChanged);
  }

  @override
  void dispose() {
    widget.manager._unregisterOverlayCallback();
    super.dispose();
  }

  void _onManagerStateChanged() {
    if (mounted) {
      setState(() {});
    }
  }
}