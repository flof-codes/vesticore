import 'package:flutter/material.dart';

/// Header widget that displays program progress information
/// Shown during block execution phase (not setup or results)
class ProgramProgressHeader extends StatelessWidget {
  final String programTitle;
  final String participantId;
  final double overallProgress; // 0.0 to 1.0
  final int currentStep;
  final int totalSteps;
  final VoidCallback onCancel;
  final VoidCallback? onRedoPrevious;

  const ProgramProgressHeader({
    super.key,
    required this.programTitle,
    required this.participantId,
    required this.overallProgress,
    required this.currentStep,
    required this.totalSteps,
    required this.onCancel,
    this.onRedoPrevious,
  })  : assert(overallProgress >= 0.0 && overallProgress <= 1.0,
            'overallProgress must be between 0.0 and 1.0'),
        assert(currentStep >= 0, 'currentStep must be non-negative'),
        assert(totalSteps > 0, 'totalSteps must be positive'),
        assert(currentStep <= totalSteps, 'currentStep cannot exceed totalSteps');

  @override
  Widget build(BuildContext context) {
    return Column(
      mainAxisSize: MainAxisSize.min,
      children: [
        Container(
          padding: const EdgeInsets.symmetric(horizontal: 16, vertical: 8),
          color: Theme.of(context).primaryColor.withValues(alpha: 0.05),
          child: Column(
            children: [
              // Header row with title and cancel button
              Row(
                children: [
                  Expanded(
                    child: Column(
                      crossAxisAlignment: CrossAxisAlignment.start,
                      children: [
                        Text(
                          programTitle,
                          style: const TextStyle(
                            fontSize: 18,
                            fontWeight: FontWeight.bold,
                            color: Colors.black87,
                          ),
                        ),
                        const SizedBox(height: 2),
                        Text(
                          'Participant: $participantId',
                          style: TextStyle(
                            fontSize: 14,
                            color: Colors.grey[600],
                            fontWeight: FontWeight.w500,
                          ),
                        ),
                      ],
                    ),
                  ),

                  // Progress text
                  Container(
                    padding:
                        const EdgeInsets.symmetric(horizontal: 12, vertical: 6),
                    decoration: BoxDecoration(
                      color:
                          Theme.of(context).primaryColor.withValues(alpha: 0.1),
                      borderRadius: BorderRadius.circular(16),
                    ),
                    child: Text(
                      '$currentStep of $totalSteps',
                      style: TextStyle(
                        fontSize: 14,
                        fontWeight: FontWeight.bold,
                        color: Theme.of(context).primaryColor,
                      ),
                    ),
                  ),

                  const SizedBox(width: 16),

                  // Redo Previous button (if enabled and not on first block)
                  if (onRedoPrevious != null)
                    IconButton(
                      icon: const Icon(Icons.replay),
                      onPressed: onRedoPrevious,
                      tooltip: 'Redo Previous Block',
                      color: Colors.orange[600],
                    ),

                  // Cancel button
                  IconButton(
                    icon: const Icon(Icons.close),
                    onPressed: () => _showCancelDialog(context),
                    tooltip: 'Cancel Program',
                    color: Colors.red[600],
                  ),
                ],
              ),

              const SizedBox(height: 12),

              // Progress bar
              Row(
                children: [
                  Expanded(
                    child: LinearProgressIndicator(
                      value: overallProgress,
                      backgroundColor: Colors.grey[300],
                      valueColor: AlwaysStoppedAnimation<Color>(
                        Theme.of(context).primaryColor,
                      ),
                      minHeight: 6,
                    ),
                  ),
                  const SizedBox(width: 12),
                  Text(
                    '${(overallProgress * 100).round()}%',
                    style: TextStyle(
                      fontSize: 12,
                      fontWeight: FontWeight.bold,
                      color: Theme.of(context).primaryColor,
                    ),
                  ),
                ],
              ),
            ],
          ),
        ),

        // Divider
        Container(
          height: 1,
          color: Colors.grey[300],
        ),
      ],
    );
  }

  void _showCancelDialog(BuildContext context) {
    showDialog(
      context: context,
      builder: (BuildContext context) {
        return AlertDialog(
          title: const Text('Cancel Program'),
          content: const Text(
            'Are you sure you want to cancel this program?\n\n'
            'All progress will be lost and you will need to start over.',
          ),
          actions: [
            TextButton(
              onPressed: () => Navigator.of(context).pop(),
              child: const Text('Continue'),
            ),
            ElevatedButton(
              onPressed: () {
                Navigator.of(context).pop(); // Close dialog
                onCancel(); // Call the cancel callback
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
}

/// Compact version of ProgramProgressHeader for smaller spaces
class CompactProgramProgressHeader extends StatelessWidget {
  final String programTitle;
  final double overallProgress;
  final int currentStep;
  final int totalSteps;
  final VoidCallback onCancel;

  const CompactProgramProgressHeader({
    super.key,
    required this.programTitle,
    required this.overallProgress,
    required this.currentStep,
    required this.totalSteps,
    required this.onCancel,
  });

  @override
  Widget build(BuildContext context) {
    return Container(
      padding: const EdgeInsets.symmetric(horizontal: 16, vertical: 8),
      color: Theme.of(context).primaryColor.withValues(alpha: 0.05),
      child: Row(
        children: [
          Expanded(
            child: Column(
              crossAxisAlignment: CrossAxisAlignment.start,
              mainAxisSize: MainAxisSize.min,
              children: [
                Text(
                  programTitle,
                  style: const TextStyle(
                    fontSize: 16,
                    fontWeight: FontWeight.bold,
                  ),
                  overflow: TextOverflow.ellipsis,
                ),
                const SizedBox(height: 4),
                LinearProgressIndicator(
                  value: overallProgress,
                  backgroundColor: Colors.grey[300],
                  valueColor: AlwaysStoppedAnimation<Color>(
                    Theme.of(context).primaryColor,
                  ),
                  minHeight: 4,
                ),
              ],
            ),
          ),
          const SizedBox(width: 12),
          Text(
            '$currentStep/$totalSteps',
            style: const TextStyle(
              fontSize: 12,
              fontWeight: FontWeight.bold,
            ),
          ),
          const SizedBox(width: 8),
          IconButton(
            icon: const Icon(Icons.close, size: 20),
            onPressed: onCancel,
            tooltip: 'Cancel',
            color: Colors.red[600],
          ),
        ],
      ),
    );
  }
}

/// Program progress indicator that can be embedded in other widgets
class ProgramProgressIndicator extends StatelessWidget {
  final double progress;
  final int currentStep;
  final int totalSteps;
  final Color? color;
  final double height;

  const ProgramProgressIndicator({
    super.key,
    required this.progress,
    required this.currentStep,
    required this.totalSteps,
    this.color,
    this.height = 6,
  });

  @override
  Widget build(BuildContext context) {
    final indicatorColor = color ?? Theme.of(context).primaryColor;

    return Column(
      mainAxisSize: MainAxisSize.min,
      crossAxisAlignment: CrossAxisAlignment.start,
      children: [
        Row(
          mainAxisAlignment: MainAxisAlignment.spaceBetween,
          children: [
            Text(
              'Progress',
              style: TextStyle(
                fontSize: 12,
                color: Colors.grey[600],
                fontWeight: FontWeight.w500,
              ),
            ),
            Text(
              '$currentStep of $totalSteps',
              style: TextStyle(
                fontSize: 12,
                color: indicatorColor,
                fontWeight: FontWeight.bold,
              ),
            ),
          ],
        ),
        const SizedBox(height: 4),
        LinearProgressIndicator(
          value: progress,
          backgroundColor: Colors.grey[300],
          valueColor: AlwaysStoppedAnimation<Color>(indicatorColor),
          minHeight: height,
        ),
      ],
    );
  }
}
