import 'package:flutter/material.dart';
import '../../../models/framework/program_block.dart';
import '../../../models/framework/block_result.dart';

/// Special ProgramBlock that repeats a sequence of blocks multiple times
/// Manages progression through repetitions transparently to the user
class TrialSequence extends ProgramBlock {
  final List<ProgramBlock> blocks;
  final int repetitions;

  TrialSequence({
    required super.id,
    required super.title,
    required this.blocks,
    required this.repetitions,
  })  : assert(blocks.isNotEmpty, 'blocks cannot be empty'),
        assert(repetitions > 0, 'repetitions must be positive');

  @override
  Widget createWidget(BuildContext context, Function(BlockResult) onComplete) {
    return _TrialSequenceWidget(
      trialSequence: this,
      onComplete: (TrialSequenceResult result) => onComplete(result),
    );
  }

  /// Expands the sequence into individual blocks for progress calculation
  /// Each repetition gets a unique ID to avoid conflicts
  List<ProgramBlock> expandBlocks() {
    List<ProgramBlock> expanded = [];
    for (int rep = 0; rep < repetitions; rep++) {
      for (int blockIndex = 0; blockIndex < blocks.length; blockIndex++) {
        final originalBlock = blocks[blockIndex];
        expanded.add(_createBlockCopy(originalBlock, rep, blockIndex));
      }
    }
    return expanded;
  }

  /// Creates a copy of a block with unique ID for the repetition
  ProgramBlock _createBlockCopy(
      ProgramBlock original, int repetition, int blockIndex) {
    // Create unique ID: originalId_rep{repetition}_block{blockIndex}
    final uniqueId = '${original.id}_rep${repetition}_block$blockIndex';

    // Create a wrapper that preserves the original block behavior but with unique ID
    return _BlockCopyWrapper(
      originalBlock: original,
      uniqueId: uniqueId,
      repetition: repetition,
      blockIndex: blockIndex,
    );
  }

  /// Get the total number of blocks when expanded
  int get totalExpandedBlocks => blocks.length * repetitions;
}

/// Wrapper that creates a unique copy of a ProgramBlock for repetition tracking
class _BlockCopyWrapper extends ProgramBlock {
  final ProgramBlock originalBlock;
  final int repetition;
  final int blockIndex;

  _BlockCopyWrapper({
    required this.originalBlock,
    required String uniqueId,
    required this.repetition,
    required this.blockIndex,
  }) : super(id: uniqueId, title: originalBlock.title);

  @override
  Widget createWidget(BuildContext context, Function(BlockResult) onComplete) {
    // Create the original widget but intercept the completion to update the block ID
    return originalBlock.createWidget(context, (BlockResult result) {
      // Create a new result with our unique ID
      final wrappedResult = _wrapResultWithUniqueId(result);
      onComplete(wrappedResult);
    });
  }

  /// Wraps the result with the unique ID for this repetition
  BlockResult _wrapResultWithUniqueId(BlockResult originalResult) {
    if (originalResult is ExerciseBlockResult) {
      return ExerciseBlockResult(
        blockId: id,
        startTime: originalResult.startTime,
        endTime: originalResult.endTime,
        session: originalResult.session,
        completedSuccessfully: originalResult.completedSuccessfully,
        errorMessage: originalResult.errorMessage,
      );
    } else if (originalResult is RestBlockResult) {
      return RestBlockResult(
        blockId: id,
        startTime: originalResult.startTime,
        endTime: originalResult.endTime,
        plannedDuration: originalResult.plannedDuration,
        actualDuration: originalResult.actualDuration,
        wasSkipped: originalResult.wasSkipped,
      );
    } else if (originalResult is QuestionsBlockResult) {
      return QuestionsBlockResult(
        blockId: id,
        startTime: originalResult.startTime,
        endTime: originalResult.endTime,
        responses: originalResult.responses,
        allRequiredResponsesProvided:
            originalResult.allRequiredResponsesProvided,
      );
    }

    // For any other type, we can't copy it safely, so return original
    return originalResult;
  }
}

/// Widget that manages the execution of a trial sequence
class _TrialSequenceWidget extends StatefulWidget {
  final TrialSequence trialSequence;
  final Function(TrialSequenceResult) onComplete;

  const _TrialSequenceWidget({
    required this.trialSequence,
    required this.onComplete,
  });

  @override
  State<_TrialSequenceWidget> createState() => _TrialSequenceWidgetState();
}

class _TrialSequenceWidgetState extends State<_TrialSequenceWidget> {
  late DateTime _startTime;
  int _currentRepetition = 0;
  int _currentBlockIndex = 0;
  final List<BlockResult> _allResults = [];

  @override
  void initState() {
    super.initState();
    _startTime = DateTime.now();
  }

  ProgramBlock get _currentBlock {
    return widget.trialSequence.blocks[_currentBlockIndex];
  }

  bool get _isLastBlock {
    return _currentBlockIndex >= widget.trialSequence.blocks.length - 1;
  }

  bool get _isLastRepetition {
    return _currentRepetition >= widget.trialSequence.repetitions - 1;
  }

  void _onBlockComplete(BlockResult result) {
    setState(() {
      _allResults.add(result);

      if (_isLastBlock) {
        // End of current repetition
        _currentRepetition++;
        _currentBlockIndex = 0;

        if (_isLastRepetition) {
          // Sequence complete
          _completeSequence();
          return;
        }
      } else {
        // Move to next block in current repetition
        _currentBlockIndex++;
      }
    });
  }

  void _completeSequence() {
    final result = TrialSequenceResult(
      blockId: widget.trialSequence.id,
      startTime: _startTime,
      endTime: DateTime.now(),
      childResults: _allResults,
      completedRepetitions: _currentRepetition + 1,
      totalRepetitions: widget.trialSequence.repetitions,
    );

    widget.onComplete(result);
  }

  @override
  Widget build(BuildContext context) {
    // Check if we've completed all repetitions
    if (_currentRepetition >= widget.trialSequence.repetitions) {
      return const Center(
        child: CircularProgressIndicator(),
      );
    }

    // Create the current block with unique ID for this repetition
    final blockCopy = widget.trialSequence._createBlockCopy(
      _currentBlock,
      _currentRepetition,
      _currentBlockIndex,
    );

    // Create and display the current block widget
    return blockCopy.createWidget(context, _onBlockComplete);
  }
}

/// Additional helper methods for TrialSequence analysis
extension TrialSequenceAnalysis on TrialSequence {
  /// Get blocks for a specific repetition (0-indexed)
  List<ProgramBlock> getRepetitionBlocks(int repetitionIndex) {
    if (repetitionIndex < 0 || repetitionIndex >= repetitions) {
      return [];
    }

    return blocks
        .map((block) =>
            _createBlockCopy(block, repetitionIndex, blocks.indexOf(block)))
        .toList();
  }

  /// Get unique block IDs for all expanded blocks
  List<String> getAllExpandedBlockIds() {
    return expandBlocks().map((block) => block.id).toList();
  }

  /// Calculate progress for a given position in the sequence
  double calculateProgress(int currentRepetition, int currentBlockIndex) {
    final totalBlocks = totalExpandedBlocks;
    final completedBlocks = (currentRepetition * blocks.length) + currentBlockIndex;
    return completedBlocks / totalBlocks;
  }
}
