import 'package:flutter/material.dart';
import 'exercise_block.dart';

/// Card-based exercise block implementation
/// Similar to the current ExerciseTrackingWidget pattern
/// Features: Card layout with gradient backgrounds, clear information hierarchy
class CardExerciseBlock extends ExerciseBlock {
  const CardExerciseBlock({
    super.key,
    required super.id,
    required super.title,
    required super.config,
    required super.deviceCommandService,
    required super.exerciseManager,
    required super.deviceStreams,
    required super.deviceConfigBuilder,
    super.onCancel,
    super.exercise,
  });


  @override
  Widget buildExerciseUI(BuildContext context, ExerciseBlockState state) {
    return SingleChildScrollView(
      padding: const EdgeInsets.all(16),
      child: Column(
        crossAxisAlignment: CrossAxisAlignment.center,
        children: [
          const SizedBox(height: 32),
          _buildMainContent(state),
          const SizedBox(height: 32),
          if (state.isActive)
            _buildExerciseControls(state)
          else
            _buildTestControls(state),
          const SizedBox(height: 48),
          _buildCancelButton(state),
        ],
      ),
    );
  }

  /// Build main content card based on current exercise phase
  Widget _buildMainContent(ExerciseBlockState state) {
    if (!state.isActive) {
      return _buildConditionCard(state);
    }

    switch (state.phase) {
      case ExercisePhase.idle:
        return _buildConditionCard(state);
      case ExercisePhase.countdown:
        return _buildCountdownCard(state);
      case ExercisePhase.tracking:
        return _buildTrackingCard(state);
      case ExercisePhase.dataTransfer:
        return _buildDataTransferCard(state);
    }
  }

  Widget _buildConditionCard(ExerciseBlockState state) {
    return Card(
      elevation: 4,
      child: Container(
        width: double.infinity,
        padding: const EdgeInsets.all(24),
        decoration: BoxDecoration(
          borderRadius: BorderRadius.circular(8),
          gradient: LinearGradient(
            colors: [
              state.config.accentColor.withValues(alpha: 0.05),
              state.config.accentColor.withValues(alpha: 0.1),
            ],
            begin: Alignment.topLeft,
            end: Alignment.bottomRight,
          ),
        ),
        child: Column(
          children: [
            Icon(state.exerciseIcon, size: 48, color: state.config.accentColor),
            const SizedBox(height: 16),
            const Text(
              'Current Condition:',
              style: TextStyle(fontSize: 14, color: Colors.grey),
            ),
            const SizedBox(height: 8),
            if (state.config.conditionTitle != null) ...[
              Text(
                state.config.conditionTitle!,
                textAlign: TextAlign.center,
                style: const TextStyle(
                  fontSize: 20,
                  fontWeight: FontWeight.bold,
                  color: Colors.black87,
                ),
              ),
            ] else ...[
              Text(
                state.config.title,
                textAlign: TextAlign.center,
                style: const TextStyle(
                  fontSize: 20,
                  fontWeight: FontWeight.bold,
                  color: Colors.black87,
                ),
              ),
            ],
            
            // Critical instructions
            if (state.config.criticalInstructions != null &&
                state.config.criticalInstructions!.isNotEmpty) ...[
              const SizedBox(height: 16),
              ...state.config.criticalInstructions!.map(
                (instruction) => Padding(
                  padding: const EdgeInsets.symmetric(vertical: 6),
                  child: Text(
                    instruction,
                    textAlign: TextAlign.center,
                    style: TextStyle(
                      fontSize: 22,
                      fontWeight: FontWeight.bold,
                      color: state.config.accentColor,
                    ),
                  ),
                ),
              ),
            ],
            
            // Condition details
            if (state.config.conditionDetails != null &&
                state.config.conditionDetails!.isNotEmpty) ...[
              const SizedBox(height: 12),
              ...state.config.conditionDetails!.map(
                (detail) => Padding(
                  padding: const EdgeInsets.symmetric(vertical: 2),
                  child: Text(
                    detail,
                    textAlign: TextAlign.center,
                    style: const TextStyle(fontSize: 16, color: Colors.black54),
                  ),
                ),
              ),
            ],
            
            const SizedBox(height: 16),
            Text(
              'Duration: ${state.formattedExpectedDuration}',
              textAlign: TextAlign.center,
              style: const TextStyle(
                fontSize: 16,
                fontWeight: FontWeight.w500,
                color: Colors.black54,
              ),
            ),
            
            const SizedBox(height: 16),
            Container(
              padding: const EdgeInsets.all(12),
              decoration: BoxDecoration(
                color: Colors.orange.shade100,
                borderRadius: BorderRadius.circular(6),
                border: Border.all(color: Colors.orange.shade300),
              ),
              child: Text(
                state.config.instructionText ??
                    'Prepare for the exercise. Press START when ready.',
                textAlign: TextAlign.center,
                style: const TextStyle(
                  color: Colors.orange,
                  fontWeight: FontWeight.w500,
                ),
              ),
            ),
            
            // Progress bar if trial information is available
            if (state.config.currentTrial != null && state.config.totalTrials != null) ...[
              const SizedBox(height: 16),
              Row(
                mainAxisAlignment: MainAxisAlignment.spaceBetween,
                children: [
                  Text(
                    'Progress:',
                    style: TextStyle(
                      fontSize: 14,
                      fontWeight: FontWeight.w500,
                      color: Colors.grey.shade600,
                    ),
                  ),
                  Text(
                    '${state.config.currentTrial} of ${state.config.totalTrials}',
                    style: TextStyle(
                      fontSize: 14,
                      fontWeight: FontWeight.bold,
                      color: state.config.accentColor,
                    ),
                  ),
                ],
              ),
              const SizedBox(height: 8),
              LinearProgressIndicator(
                value: state.config.overallProgress ??
                    (state.config.currentTrial! / state.config.totalTrials!),
                backgroundColor: Colors.grey.shade300,
                valueColor: AlwaysStoppedAnimation<Color>(state.config.accentColor),
              ),
            ],
          ],
        ),
      ),
    );
  }

  /// Build countdown card with crosshair for head alignment and countdown number
  Widget _buildCountdownCard(ExerciseBlockState state) {
    return Card(
      elevation: 4,
      child: Container(
        width: double.infinity,
        padding: const EdgeInsets.all(24),
        decoration: BoxDecoration(
          borderRadius: BorderRadius.circular(8),
          gradient: LinearGradient(
            colors: [
              state.config.accentColor.withValues(alpha: 0.05),
              state.config.accentColor.withValues(alpha: 0.15),
            ],
            begin: Alignment.topLeft,
            end: Alignment.bottomRight,
          ),
        ),
        child: Column(
          mainAxisAlignment: MainAxisAlignment.center,
          children: [
            // Crosshair icon for head alignment
            Icon(
              Icons.center_focus_strong,
              size: 80,
              color: state.config.accentColor,
            ),
            const SizedBox(height: 24),
            // Large countdown number (if available)
            if (state.countdownSeconds != null) ...[
              Text(
                '${state.countdownSeconds}',
                style: TextStyle(
                  fontSize: 72,
                  fontWeight: FontWeight.bold,
                  color: state.config.accentColor,
                ),
              ),
              const SizedBox(height: 16),
            ],
            // Instructions
            const Text(
              'Look straight ahead\nYour starting position will be set',
              textAlign: TextAlign.center,
              style: TextStyle(
                fontSize: 16,
                color: Colors.black54,
              ),
            ),
          ],
        ),
      ),
    );
  }

  /// Build data transfer card showing spinner during data transfer phase
  Widget _buildDataTransferCard(ExerciseBlockState state) {
    return Card(
      elevation: 4,
      child: Container(
        width: double.infinity,
        padding: const EdgeInsets.all(24),
        decoration: BoxDecoration(
          borderRadius: BorderRadius.circular(8),
          gradient: LinearGradient(
            colors: [
              Colors.blue.withValues(alpha: 0.05),
              Colors.blue.withValues(alpha: 0.1),
            ],
            begin: Alignment.topLeft,
            end: Alignment.bottomRight,
          ),
        ),
        child: Column(
          mainAxisAlignment: MainAxisAlignment.center,
          children: [
            const SizedBox(
              width: 60,
              height: 60,
              child: CircularProgressIndicator(
                strokeWidth: 4,
                valueColor: AlwaysStoppedAnimation<Color>(Colors.blue),
              ),
            ),
            const SizedBox(height: 24),
            const Text(
              'Transferring data from device...',
              textAlign: TextAlign.center,
              style: TextStyle(
                fontSize: 16,
                color: Colors.black54,
              ),
            ),
          ],
        ),
      ),
    );
  }

  /// Build tracking card shown during active exercise tracking
  Widget _buildTrackingCard(ExerciseBlockState state) {
    return Card(
      elevation: 4,
      child: Container(
        width: double.infinity,
        padding: const EdgeInsets.all(24),
        decoration: BoxDecoration(
          borderRadius: BorderRadius.circular(8),
          gradient: LinearGradient(
            colors: [
              state.config.accentColor.withValues(alpha: 0.1),
              state.config.accentColor.withValues(alpha: 0.2),
            ],
            begin: Alignment.topLeft,
            end: Alignment.bottomRight,
          ),
        ),
        child: Column(
          children: [
            // Running status circle inside the card
            const SizedBox(
              width: 60,
              height: 60,
              child: CircularProgressIndicator(
                strokeWidth: 6,
                valueColor: AlwaysStoppedAnimation<Color>(Colors.green),
              ),
            ),
            const SizedBox(height: 16),
            Text(
              state.statusMessage,
              style: const TextStyle(
                fontSize: 18,
                fontWeight: FontWeight.bold,
                color: Colors.green,
              ),
            ),
            
            // Show condition title during exercise
            if (state.config.conditionTitle != null) ...[
              const SizedBox(height: 16),
              Text(
                state.config.conditionTitle!,
                style: const TextStyle(
                  fontSize: 20,
                  fontWeight: FontWeight.bold,
                  color: Colors.black87,
                ),
                textAlign: TextAlign.center,
              ),
            ],
            
            // Show critical instructions during exercise
            if (state.config.criticalInstructions != null &&
                state.config.criticalInstructions!.isNotEmpty) ...[
              const SizedBox(height: 16),
              ...state.config.criticalInstructions!.map(
                (instruction) => Padding(
                  padding: const EdgeInsets.symmetric(vertical: 4),
                  child: Text(
                    instruction,
                    textAlign: TextAlign.center,
                    style: TextStyle(
                      fontSize: 18,
                      fontWeight: FontWeight.bold,
                      color: state.config.accentColor,
                    ),
                  ),
                ),
              ),
            ],
          ],
        ),
      ),
    );
  }


  Widget _buildTestControls(ExerciseBlockState state) {
    return ElevatedButton.icon(
      onPressed: state.onStart,
      icon: const Icon(Icons.play_arrow, size: 28),
      label: const Text('Start Exercise'),
      style: ElevatedButton.styleFrom(
        backgroundColor: state.config.accentColor,
        foregroundColor: Colors.white,
        padding: const EdgeInsets.symmetric(horizontal: 32, vertical: 20),
        textStyle: const TextStyle(fontSize: 18, fontWeight: FontWeight.bold),
        minimumSize: const Size(200, 70),
      ),
    );
  }

  Widget _buildExerciseControls(ExerciseBlockState state) {
    return Row(
      mainAxisAlignment: MainAxisAlignment.center,
      children: [
        // Reset button
        if (state.onReset != null) ...[
          ElevatedButton.icon(
            onPressed: state.onReset,
            icon: const Icon(Icons.refresh, size: 20),
            label: const Text('Reset Exercise'),
            style: ElevatedButton.styleFrom(
              backgroundColor: Colors.orange,
              foregroundColor: Colors.white,
              padding: const EdgeInsets.symmetric(horizontal: 24, vertical: 16),
              textStyle: const TextStyle(fontSize: 16, fontWeight: FontWeight.bold),
            ),
          ),
          const SizedBox(width: 16),
        ],
        // Complete button (if manual complete is enabled)
        if (state.config.showManualComplete && state.onComplete != null)
          ElevatedButton.icon(
            onPressed: state.canComplete ? state.onComplete : null,
            icon: const Icon(Icons.check, size: 20),
            label: const Text('Complete Exercise'),
            style: ElevatedButton.styleFrom(
              backgroundColor: Colors.blue,
              foregroundColor: Colors.white,
              padding: const EdgeInsets.symmetric(horizontal: 32, vertical: 16),
              textStyle: const TextStyle(fontSize: 18, fontWeight: FontWeight.bold),
            ),
          ),
      ],
    );
  }

  Widget _buildCancelButton(ExerciseBlockState state) {
    if (state.onCancel == null) return const SizedBox.shrink();

    return TextButton.icon(
      onPressed: state.onCancel,
      icon: const Icon(Icons.close, color: Colors.red),
      label: const Text('Cancel', style: TextStyle(color: Colors.red)),
    );
  }
}