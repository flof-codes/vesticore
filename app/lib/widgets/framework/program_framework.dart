import 'package:flutter/material.dart';
import '../../services/ble_service.dart';
import '../../models/framework/program_block.dart';
import '../../models/framework/block_result.dart';
import 'program_progress_header.dart';
import 'blocks/trial_sequence.dart';

/// Phases of program execution
enum ProgramPhase { setup, execution, results }

/// Main framework widget that orchestrates program execution
/// Provides 3-phase flow: Setup → Block Execution → Results
class ProgramFramework<TSetupConfig, TResultsData> extends StatefulWidget {
  /// Title of the program (displayed in progress header)
  final String programTitle;

  /// Builder for the setup phase widget
  /// Must call onComplete with TSetupConfig when setup is finished
  final Widget Function(Function(TSetupConfig) onComplete) setupBuilder;

  /// Builder that creates the sequence of blocks to execute
  /// Receives the setup configuration and returns list of ProgramBlocks
  final List<ProgramBlock> Function(TSetupConfig config) sequenceBuilder;

  /// Builder for the results phase widget
  /// Receives processed results and onNewProgram callback
  final Widget Function(TResultsData results, VoidCallback onNewProgram)
      resultsBuilder;

  /// Processor that converts raw BlockResults into program-specific results
  /// Receives setup config and all block results, returns processed data
  final TResultsData Function(
      TSetupConfig config, List<BlockResult> blockResults) resultsProcessor;

  /// BLE service for device communication
  final BleService bleService;

  /// Whether to enable the "Redo Previous Block" feature
  final bool enableRedo;

  /// Connection state to show overlay when disconnected
  final bool isConnected;

  const ProgramFramework({
    super.key,
    required this.programTitle,
    required this.setupBuilder,
    required this.sequenceBuilder,
    required this.resultsBuilder,
    required this.resultsProcessor,
    required this.bleService,
    this.enableRedo = true,
    required this.isConnected,
  });

  @override
  State<ProgramFramework<TSetupConfig, TResultsData>> createState() =>
      _ProgramFrameworkState<TSetupConfig, TResultsData>();
}

class _ProgramFrameworkState<TSetupConfig, TResultsData>
    extends State<ProgramFramework<TSetupConfig, TResultsData>> {
  // Program state
  ProgramPhase _currentPhase = ProgramPhase.setup;
  TSetupConfig? _setupConfig;
  List<ProgramBlock> _blocks = [];
  List<ProgramBlock> _expandedBlocks = []; // For progress calculation
  int _currentBlockIndex = 0;
  List<BlockResult> _blockResults = [];
  TResultsData? _results;

  // Connection tracking for reconnection handling
  bool _wasDisconnected = false;
  bool _blockInProgress = false;

  @override
  void initState() {
    super.initState();
  }

  @override
  void dispose() {
    super.dispose();
  }

  @override
  void didUpdateWidget(ProgramFramework<TSetupConfig, TResultsData> oldWidget) {
    super.didUpdateWidget(oldWidget);

    // Detect reconnection (was disconnected, now connected)
    if (!oldWidget.isConnected && widget.isConnected && _wasDisconnected) {
      // We've reconnected! Reset the current block if we're in execution phase
      if (_currentPhase == ProgramPhase.execution && _blockInProgress) {
        _resetCurrentBlock();
      }
      _wasDisconnected = false;
    }
    // Detect disconnection
    else if (oldWidget.isConnected && !widget.isConnected) {
      _wasDisconnected = true;
      // Mark that a block was in progress during disconnection
      if (_currentPhase == ProgramPhase.execution) {
        _blockInProgress = true;
      }
    }
  }

  /// Reset the current block to allow retry after reconnection
  void _resetCurrentBlock() {
    // Remove the last result if it was an error/incomplete result
    if (_blockResults.isNotEmpty && _blockResults.length > _currentBlockIndex) {
      // Check if the last result was from the current block and was an error
      final lastResult = _blockResults.last;
      if (lastResult is ExerciseBlockResult &&
          !lastResult.completedSuccessfully) {
        _blockResults.removeLast();
      }
    }

    // Mark that block is no longer in progress
    _blockInProgress = false;

    // Force rebuild to recreate the current block widget
    setState(() {});
  }

  @override
  Widget build(BuildContext context) {
    // Build the current phase content
    Widget phaseContent;
    switch (_currentPhase) {
      case ProgramPhase.setup:
        phaseContent = _buildSetupPhase();
        break;
      case ProgramPhase.execution:
        phaseContent = _buildExecutionPhase();
        break;
      case ProgramPhase.results:
        phaseContent = _buildResultsPhase();
        break;
    }

    // Wrap with Stack to show disconnect overlay when needed
    return Stack(
      children: [
        // Main program content
        phaseContent,

        // Disconnect overlay (only shown when disconnected)
        if (!widget.isConnected)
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
                        Icons.bluetooth_disabled,
                        size: 64,
                        color: Colors.grey,
                      ),
                      const SizedBox(height: 16),
                      const Text(
                        'Device Disconnected',
                        style: TextStyle(
                          fontSize: 24,
                          fontWeight: FontWeight.bold,
                        ),
                      ),
                      const SizedBox(height: 8),
                      const Text(
                        'Your progress has been preserved',
                        style: TextStyle(color: Colors.grey),
                      ),
                      const SizedBox(height: 8),
                      const Text(
                        'Please reconnect to continue',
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

  /// Setup phase: Show the program-specific setup widget
  Widget _buildSetupPhase() {
    return widget.setupBuilder((config) {
      setState(() {
        _setupConfig = config;
        _blocks = widget.sequenceBuilder(config);
        _expandedBlocks = _expandBlocks(_blocks);
        _currentPhase = ProgramPhase.execution;
        _currentBlockIndex = 0;
        _blockResults = [];
      });
    });
  }

  /// Execution phase: Show blocks sequentially with progress header
  Widget _buildExecutionPhase() {
    // Guard against empty blocks array (can happen during disconnect/reconnect)
    if (_expandedBlocks.isEmpty) {
      return const Scaffold(
        body: Center(
          child: Column(
            mainAxisAlignment: MainAxisAlignment.center,
            children: [
              CircularProgressIndicator(),
              SizedBox(height: 16),
              Text('Loading blocks...'),
            ],
          ),
        ),
      );
    }

    // Check if all blocks are completed
    if (_currentBlockIndex >= _expandedBlocks.length) {
      // Process results immediately if not already processed
      if (_currentPhase == ProgramPhase.execution) {
        _processProgramComplete();
      }

      // If processing changed phase to results, build results phase
      if (_currentPhase == ProgramPhase.results) {
        return _buildResultsPhase();
      }

      // Fallback: should not reach here, but return simple completion indicator
      return const Scaffold(
        body: Center(
          child: Text('Program completed'),
        ),
      );
    }

    try {
      final currentBlock = _expandedBlocks[_currentBlockIndex];

      return Scaffold(
        body: Column(
          children: [
            ProgramProgressHeader(
              programTitle: widget.programTitle,
              participantId: _getParticipantId(_setupConfig),
              currentStep: _currentBlockIndex + 1,
              totalSteps: _expandedBlocks.length,
              overallProgress: (_currentBlockIndex + 1) / _expandedBlocks.length,
              onCancel: _showCancelDialog,
              onRedoPrevious: (widget.enableRedo && _currentBlockIndex > 0)
                  ? _showRedoPreviousDialog
                  : null,
            ),
            Expanded(
              child: currentBlock.createWidget(context, _onBlockComplete),
            ),
          ],
        ),
      );
    } catch (e) {
      return Scaffold(
        body: Center(
          child: Text('Error building block: $e'),
        ),
      );
    }
  }

  /// Results phase: Show the program-specific results widget
  Widget _buildResultsPhase() {
    if (_results == null) {
      return const Scaffold(
        body: Center(
          child: CircularProgressIndicator(),
        ),
      );
    }

    return widget.resultsBuilder(_results as TResultsData, () {
      // Reset for new program
      setState(() {
        _currentPhase = ProgramPhase.setup;
        _setupConfig = null;
        _blocks = [];
        _expandedBlocks = [];
        _currentBlockIndex = 0;
        _blockResults = [];
        _results = null;
      });
    });
  }

  /// Handle completion of a block
  void _onBlockComplete(BlockResult result) {
    // Check if this is an incomplete exercise due to disconnection
    if (result is ExerciseBlockResult && !result.completedSuccessfully) {
      setState(() {
        _blockInProgress = true;
        _wasDisconnected = true;
        // Don't increment block index - stay on the same block
        // The block will be reset when reconnection is detected
      });
      return;
    }

    setState(() {
      _blockResults.add(result);
      _currentBlockIndex++;

      // Check if program is complete after incrementing index
      if (_currentBlockIndex >= _expandedBlocks.length) {
        // Process results asynchronously to allow UI update
        WidgetsBinding.instance.addPostFrameCallback((_) {
          if (mounted && _currentPhase == ProgramPhase.execution) {
            _processProgramComplete();
          }
        });
      }
    });
  }

  /// Process program completion and transition to results
  void _processProgramComplete() {
    if (_setupConfig == null) return;

    final results =
        widget.resultsProcessor(_setupConfig as TSetupConfig, _blockResults);
    setState(() {
      _results = results;
      _currentPhase = ProgramPhase.results;
    });
  }

  /// Expand blocks, handling TrialSequence specially
  List<ProgramBlock> _expandBlocks(List<ProgramBlock> blocks) {
    List<ProgramBlock> expanded = [];
    for (var block in blocks) {
      if (block is TrialSequence) {
        expanded.addAll(block.expandBlocks());
      } else {
        expanded.add(block);
      }
    }
    return expanded;
  }

  /// Extract participant ID from setup config
  /// This is a simple implementation - programs can override this logic
  String _getParticipantId(TSetupConfig? config) {
    if (config == null) return 'Unknown';

    // Try to find a participant ID field using reflection-like approach
    try {
      final configString = config.toString();
      final participantMatch =
          RegExp(r'participantId[:\s]*([^,}]+)').firstMatch(configString);
      if (participantMatch != null) {
        return participantMatch.group(1)?.trim() ?? 'Unknown';
      }

      // Fallback: look for any field containing "participant"
      final fallbackMatch =
          RegExp(r'participant[^:]*[:\s]*([^,}]+)', caseSensitive: false)
              .firstMatch(configString);
      if (fallbackMatch != null) {
        return fallbackMatch.group(1)?.trim() ?? 'Unknown';
      }
    } catch (e) {
      // If anything goes wrong, fall back to unknown
    }

    return 'Unknown';
  }

  /// Show cancel confirmation dialog
  void _showCancelDialog() {
    showDialog(
      context: context,
      builder: (BuildContext context) {
        return AlertDialog(
          title: const Text('Cancel Program'),
          content: Text(
            'Are you sure you want to cancel ${widget.programTitle}?\n\n'
            'All progress will be lost and you will return to the beginning.',
          ),
          actions: [
            TextButton(
              onPressed: () => Navigator.of(context).pop(),
              child: const Text('Continue'),
            ),
            ElevatedButton(
              onPressed: () {
                Navigator.of(context).pop(); // Close dialog
                _cancelProgram();
              },
              style: ElevatedButton.styleFrom(
                backgroundColor: Colors.red,
                foregroundColor: Colors.white,
              ),
              child: const Text('Cancel Program'),
            ),
          ],
        );
      },
    );
  }

  /// Cancel the program and return to setup
  void _cancelProgram() {
    setState(() {
      _currentPhase = ProgramPhase.setup;
      _setupConfig = null;
      _blocks = [];
      _expandedBlocks = [];
      _currentBlockIndex = 0;
      _blockResults = [];
      _results = null;
    });
  }

  /// Show redo previous block confirmation dialog
  void _showRedoPreviousDialog() {
    showDialog(
      context: context,
      builder: (BuildContext context) {
        return AlertDialog(
          title: const Text('Redo Previous Block?'),
          content: const Text(
            'This will discard the current block\'s progress and let you redo the previous block.\n\n'
            'This is useful if there was a device issue or other problem.\n\n'
            'Continue?',
          ),
          actions: [
            TextButton(
              onPressed: () => Navigator.of(context).pop(),
              child: const Text('Cancel'),
            ),
            ElevatedButton(
              onPressed: () {
                Navigator.of(context).pop(); // Close dialog
                _redoPreviousBlock();
              },
              style: ElevatedButton.styleFrom(
                backgroundColor: Colors.orange,
                foregroundColor: Colors.white,
              ),
              child: const Text('Redo Previous'),
            ),
          ],
        );
      },
    );
  }

  /// Redo the previous block
  void _redoPreviousBlock() {
    if (_currentBlockIndex <= 0) return; // Safety check

    setState(() {
      // Remove the last result if it exists for the previous block
      if (_blockResults.length >= _currentBlockIndex) {
        _blockResults.removeLast();
      }

      // Go back to the previous block
      _currentBlockIndex--;
    });
  }
}

/// Helper class for creating program configurations with common patterns
class ProgramConfigurationHelper {
  /// Create a simple trial sequence with exercise → questions → rest pattern
  static TrialSequence createTrialSequence({
    required String id,
    required String title,
    required int repetitions,
    required ProgramBlock exerciseBlock,
    required ProgramBlock questionsBlock,
    required ProgramBlock restBlock,
  }) {
    return TrialSequence(
      id: id,
      title: title,
      repetitions: repetitions,
      blocks: [exerciseBlock, questionsBlock, restBlock],
    );
  }

  /// Create a simple pre/post test pattern
  static List<ProgramBlock> createPrePostTestPattern({
    required ProgramBlock preTest,
    required List<ProgramBlock> trainingBlocks,
    required ProgramBlock postTest,
  }) {
    return [
      preTest,
      ...trainingBlocks,
      postTest,
    ];
  }

  /// Extract common participant information from config objects
  static Map<String, String> extractParticipantInfo(dynamic config) {
    final Map<String, String> info = {};

    try {
      final configString = config.toString();

      // Common fields to extract
      final patterns = {
        'participantId': RegExp(r'participantId[:\s]*([^,}]+)'),
        'age': RegExp(r'age[:\s]*([^,}]+)'),
        'gender': RegExp(r'gender[:\s]*([^,}]+)'),
        'condition': RegExp(r'condition[:\s]*([^,}]+)'),
      };

      for (final entry in patterns.entries) {
        final match = entry.value.firstMatch(configString);
        if (match != null) {
          info[entry.key] = match.group(1)?.trim() ?? '';
        }
      }
    } catch (e) {
      // Ignore extraction errors
    }

    return info;
  }
}

/// Exception thrown when program framework encounters an error
class ProgramFrameworkException implements Exception {
  final String message;
  final ProgramPhase phase;
  final dynamic originalError;

  ProgramFrameworkException(this.message, this.phase, [this.originalError]);

  @override
  String toString() {
    return 'ProgramFrameworkException in phase $phase: $message';
  }
}
