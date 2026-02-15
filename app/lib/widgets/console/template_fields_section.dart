import 'package:flutter/material.dart';
import '../../models/exercise.dart';
import '../../models/exercise_template_field.dart';
import 'template_field_card.dart';
import 'add_template_field_dialog.dart';

/// Section widget for managing template fields in the Exercise Builder.
///
/// Displays a card containing:
/// - Header with "Template Fields" title and "+ Add" button
/// - Empty state message when no fields configured
/// - List of TemplateFieldCard widgets for each configured field
class TemplateFieldsSection extends StatelessWidget {
  final List<ExerciseTemplateField> templateFields;
  final Exercise currentExercise;
  final Function(List<ExerciseTemplateField>) onFieldsChanged;

  const TemplateFieldsSection({
    super.key,
    required this.templateFields,
    required this.currentExercise,
    required this.onFieldsChanged,
  });

  void _addField(BuildContext context) async {
    final existingTargets = templateFields.map((f) => f.targetField).toList();

    final result = await showDialog<ExerciseTemplateField>(
      context: context,
      builder: (context) => AddTemplateFieldDialog(
        currentExercise: currentExercise,
        existingTargets: existingTargets,
      ),
    );

    if (result != null) {
      onFieldsChanged([...templateFields, result]);
    }
  }

  void _editField(BuildContext context, int index) async {
    final existingTargets = templateFields.map((f) => f.targetField).toList();

    final result = await showDialog<ExerciseTemplateField>(
      context: context,
      builder: (context) => AddTemplateFieldDialog(
        currentExercise: currentExercise,
        existingTargets: existingTargets,
        editingField: templateFields[index],
      ),
    );

    if (result != null) {
      final updatedList = [...templateFields];
      updatedList[index] = result;
      onFieldsChanged(updatedList);
    }
  }

  void _deleteField(BuildContext context, int index) async {
    final confirmed = await showDialog<bool>(
      context: context,
      builder: (context) => AlertDialog(
        title: const Text('Remove Template Field'),
        content: Text(
          'Remove "${templateFields[index].displayName ?? templateFields[index].targetField}" from template fields?',
        ),
        actions: [
          TextButton(
            onPressed: () => Navigator.of(context).pop(false),
            child: const Text('Cancel'),
          ),
          FilledButton(
            onPressed: () => Navigator.of(context).pop(true),
            child: const Text('Remove'),
          ),
        ],
      ),
    );

    if (confirmed == true) {
      final updatedList = [...templateFields];
      updatedList.removeAt(index);
      onFieldsChanged(updatedList);
    }
  }

  @override
  Widget build(BuildContext context) {
    final hasFields = templateFields.isNotEmpty;

    return Card(
      child: Padding(
        padding: const EdgeInsets.all(16),
        child: Column(
          crossAxisAlignment: CrossAxisAlignment.start,
          children: [
            // Header row
            Row(
              children: [
                Icon(
                  hasFields ? Icons.tune : Icons.tune_outlined,
                  size: 20,
                  color: hasFields
                      ? Theme.of(context).colorScheme.primary
                      : Theme.of(context).colorScheme.onSurfaceVariant,
                ),
                const SizedBox(width: 8),
                Expanded(
                  child: Text(
                    'Template Fields',
                    style: Theme.of(context).textTheme.titleMedium?.copyWith(
                      fontWeight: FontWeight.bold,
                    ),
                  ),
                ),
                if (hasFields)
                  Container(
                    padding: const EdgeInsets.symmetric(horizontal: 8, vertical: 2),
                    decoration: BoxDecoration(
                      color: Theme.of(context).colorScheme.primaryContainer,
                      borderRadius: BorderRadius.circular(12),
                    ),
                    child: Text(
                      '${templateFields.length}',
                      style: Theme.of(context).textTheme.labelSmall?.copyWith(
                        color: Theme.of(context).colorScheme.onPrimaryContainer,
                      ),
                    ),
                  ),
                const SizedBox(width: 8),
                FilledButton.tonalIcon(
                  onPressed: () => _addField(context),
                  icon: const Icon(Icons.add, size: 18),
                  label: const Text('Add'),
                ),
              ],
            ),

            const SizedBox(height: 12),

            // Content: empty state or field list
            if (!hasFields)
              _buildEmptyState(context)
            else
              _buildFieldList(context),
          ],
        ),
      ),
    );
  }

  Widget _buildEmptyState(BuildContext context) {
    return Container(
      padding: const EdgeInsets.symmetric(vertical: 24, horizontal: 16),
      decoration: BoxDecoration(
        color: Theme.of(context).colorScheme.surfaceContainerHighest.withValues(alpha: 0.3),
        borderRadius: BorderRadius.circular(8),
        border: Border.all(
          color: Theme.of(context).colorScheme.outline.withValues(alpha: 0.2),
          style: BorderStyle.solid,
        ),
      ),
      child: Row(
        children: [
          Icon(
            Icons.info_outline,
            color: Theme.of(context).colorScheme.onSurfaceVariant,
          ),
          const SizedBox(width: 12),
          Expanded(
            child: Text(
              'No template fields. Add fields to make this exercise a reusable template that users can customize.',
              style: Theme.of(context).textTheme.bodyMedium?.copyWith(
                color: Theme.of(context).colorScheme.onSurfaceVariant,
              ),
            ),
          ),
        ],
      ),
    );
  }

  Widget _buildFieldList(BuildContext context) {
    return Column(
      children: [
        for (var i = 0; i < templateFields.length; i++)
          TemplateFieldCard(
            field: templateFields[i],
            onEdit: () => _editField(context, i),
            onDelete: () => _deleteField(context, i),
          ),
      ],
    );
  }
}
