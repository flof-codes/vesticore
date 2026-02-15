import 'package:flutter/material.dart';
import '../../models/exercise_template_field.dart';

/// Card widget displaying a single template field configuration.
class TemplateFieldCard extends StatelessWidget {
  final ExerciseTemplateField field;
  final VoidCallback onEdit;
  final VoidCallback onDelete;

  const TemplateFieldCard({
    super.key,
    required this.field,
    required this.onEdit,
    required this.onDelete,
  });

  @override
  Widget build(BuildContext context) {
    final displayName = field.displayName ?? field.targetField;
    final hasOptions = field.options != null && field.options!.isNotEmpty;

    return Card(
      margin: const EdgeInsets.only(bottom: 8),
      child: Padding(
        padding: const EdgeInsets.all(12),
        child: Column(
          crossAxisAlignment: CrossAxisAlignment.start,
          children: [
            // Header row with name and action buttons
            Row(
              children: [
                Expanded(
                  child: Text(
                    displayName,
                    style: Theme.of(context).textTheme.titleMedium?.copyWith(
                      fontWeight: FontWeight.bold,
                    ),
                  ),
                ),
                IconButton(
                  icon: const Icon(Icons.edit, size: 20),
                  onPressed: onEdit,
                  tooltip: 'Edit field',
                  constraints: const BoxConstraints(minWidth: 32, minHeight: 32),
                  padding: EdgeInsets.zero,
                ),
                IconButton(
                  icon: const Icon(Icons.delete, size: 20),
                  onPressed: onDelete,
                  tooltip: 'Remove field',
                  constraints: const BoxConstraints(minWidth: 32, minHeight: 32),
                  padding: EdgeInsets.zero,
                ),
              ],
            ),

            const SizedBox(height: 4),

            // Target field path
            _buildDetailRow(
              context,
              'Target:',
              field.targetField,
              color: Theme.of(context).colorScheme.primary.withValues(alpha: 0.8),
            ),

            // Description (if present)
            if (field.description != null && field.description!.isNotEmpty)
              _buildDetailRow(context, 'Description:', field.description!),

            // Options (for dropdowns)
            if (hasOptions)
              _buildDetailRow(
                context,
                'Options:',
                field.options!.join(', '),
              ),

            // Default value
            if (field.defaultValue != null && field.defaultValue!.isNotEmpty)
              _buildDetailRow(context, 'Default:', field.defaultValue!),
          ],
        ),
      ),
    );
  }

  Widget _buildDetailRow(BuildContext context, String label, String value,
      {Color? color}) {
    return Padding(
      padding: const EdgeInsets.only(top: 4),
      child: Row(
        crossAxisAlignment: CrossAxisAlignment.start,
        children: [
          SizedBox(
            width: 80,
            child: Text(
              label,
              style: Theme.of(context).textTheme.bodySmall?.copyWith(
                color: Theme.of(context).colorScheme.onSurfaceVariant,
              ),
            ),
          ),
          Expanded(
            child: Text(
              value,
              style: Theme.of(context).textTheme.bodySmall?.copyWith(
                color: color,
                fontFamily: label == 'Target:' ? 'monospace' : null,
              ),
            ),
          ),
        ],
      ),
    );
  }
}
