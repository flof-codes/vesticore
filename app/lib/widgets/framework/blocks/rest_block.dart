import 'package:flutter/material.dart';
import 'dart:async';
import '../../../models/framework/program_block.dart';
import '../../../models/framework/block_result.dart';

/// Configuration class for rest block behavior and appearance
class RestBlockConfig {
  final int durationSeconds;
  final String title;
  final Color accentColor;
  final IconData? icon;
  final List<String> infoLines;
  final String skipButtonText;
  final bool showSkipButton;
  final bool showProgress;
  final String? instructionText;

  const RestBlockConfig({
    required this.durationSeconds,
    this.title = 'Rest Period',
    this.accentColor = Colors.orange,
    this.icon,
    this.infoLines = const [],
    this.skipButtonText = 'SKIP REST',
    this.showSkipButton = true,
    this.showProgress = true,
    this.instructionText,
  });

  RestBlockConfig copyWith({
    int? durationSeconds,
    String? title,
    Color? accentColor,
    IconData? icon,
    List<String>? infoLines,
    String? skipButtonText,
    bool? showSkipButton,
    bool? showProgress,
    String? instructionText,
  }) {
    return RestBlockConfig(
      durationSeconds: durationSeconds ?? this.durationSeconds,
      title: title ?? this.title,
      accentColor: accentColor ?? this.accentColor,
      icon: icon ?? this.icon,
      infoLines: infoLines ?? this.infoLines,
      skipButtonText: skipButtonText ?? this.skipButtonText,
      showSkipButton: showSkipButton ?? this.showSkipButton,
      showProgress: showProgress ?? this.showProgress,
      instructionText: instructionText ?? this.instructionText,
    );
  }
}

/// Base class for all rest block implementations
/// Provides common timer logic and lifecycle management
abstract class RestBlock extends StatefulWidget implements ProgramBlock {
  final RestBlockConfig config;
  final VoidCallback? onSkip;

  // ProgramBlock implementation
  @override
  final String id;
  @override
  final String title;

  const RestBlock({
    super.key,
    required this.id,
    required this.title,
    required this.config,
    this.onSkip,
  });

  /// Subclasses must implement this to provide their specific UI
  Widget buildRestUI(BuildContext context, RestBlockState state);

  /// Creates widget with framework callback properly connected
  @override
  Widget createWidget(BuildContext context, Function(BlockResult) onComplete) {
    return _RestBlockWithFrameworkCallback(
      restBlock: this,
      frameworkOnComplete: onComplete,
    );
  }

  @override
  State<RestBlock> createState() => _RestBlockState();
}

/// Simple wrapper that connects RestBlock to framework callback
class _RestBlockWithFrameworkCallback extends StatefulWidget {
  final RestBlock restBlock;
  final Function(BlockResult) frameworkOnComplete;

  const _RestBlockWithFrameworkCallback({
    required this.restBlock,
    required this.frameworkOnComplete,
  });

  @override
  State<_RestBlockWithFrameworkCallback> createState() => _RestBlockWithFrameworkCallbackState();
}

class _RestBlockWithFrameworkCallbackState extends State<_RestBlockWithFrameworkCallback> {
  Timer? _timer;
  late int _remainingSeconds;
  bool _isCompleted = false;
  late DateTime _startTime;

  @override
  void initState() {
    super.initState();
    _startTime = DateTime.now();
    _remainingSeconds = widget.restBlock.config.durationSeconds;
    _startTimer();
  }

  @override
  void dispose() {
    _timer?.cancel();
    super.dispose();
  }

  void _startTimer() {
    _timer = Timer.periodic(const Duration(seconds: 1), (timer) {
      if (mounted && !_isCompleted) {
        setState(() {
          _remainingSeconds--;
          if (_remainingSeconds <= 0) {
            _isCompleted = true;
            timer.cancel();
            _completeRest(wasSkipped: false);
          }
        });
      } else {
        timer.cancel();
      }
    });
  }

  void _skipRest() {
    if (!_isCompleted) {
      _timer?.cancel();
      _isCompleted = true;
      widget.restBlock.onSkip?.call();
      _completeRest(wasSkipped: true);
    }
  }

  void _completeRest({required bool wasSkipped}) {
    final endTime = DateTime.now();
    final actualDuration = endTime.difference(_startTime);
    final plannedDuration = Duration(seconds: widget.restBlock.config.durationSeconds);

    final result = RestBlockResult(
      blockId: widget.restBlock.id,
      startTime: _startTime,
      endTime: endTime,
      plannedDuration: plannedDuration,
      actualDuration: actualDuration,
      wasSkipped: wasSkipped,
    );

    widget.frameworkOnComplete(result);
  }

  @override
  Widget build(BuildContext context) {
    final state = RestBlockState(
      remainingSeconds: _remainingSeconds,
      totalSeconds: widget.restBlock.config.durationSeconds,
      progress: 1.0 - (_remainingSeconds / widget.restBlock.config.durationSeconds),
      onSkip: widget.restBlock.config.showSkipButton ? _skipRest : null,
      config: widget.restBlock.config,
    );

    return widget.restBlock.buildRestUI(context, state);
  }
}

/// Legacy state class for RestBlock - now just a placeholder
class _RestBlockState extends State<RestBlock> {
  @override
  Widget build(BuildContext context) {
    // This should never be called since createWidget returns a wrapper
    return Text('Error: RestBlock should use createWidget method');
  }
}

/// State object passed to rest block implementations
/// Contains all the data needed to render the UI
class RestBlockState {
  final int remainingSeconds;
  final int totalSeconds;
  final double progress; // 0.0 to 1.0
  final VoidCallback? onSkip;
  final RestBlockConfig config;

  const RestBlockState({
    required this.remainingSeconds,
    required this.totalSeconds,
    required this.progress,
    required this.onSkip,
    required this.config,
  });

  /// Format remaining time as MM:SS
  String get formattedTime {
    final minutes = remainingSeconds ~/ 60;
    final seconds = remainingSeconds % 60;
    return '${minutes.toString().padLeft(2, '0')}:${seconds.toString().padLeft(2, '0')}';
  }

  /// Format remaining time as single number (for countdown style)
  String get formattedCountdown {
    return remainingSeconds.toString();
  }

  /// Check if rest period is nearly complete (last 10% of time)
  bool get isNearlyComplete {
    return progress > 0.9;
  }

  /// Check if rest period is in final countdown (last 10 seconds)
  bool get isFinalCountdown {
    return remainingSeconds <= 10;
  }
}

