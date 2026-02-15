import 'package:flutter/material.dart';
import '../../models/exercise.dart';
import '../../models/exercise_template_field.dart';

/// Dialog for configuring template fields before executing an exercise.
///
/// Displays all template fields with their defaults and options,
/// allowing users to customize values before running the exercise.
/// Returns a map of field values if user confirms, or null if cancelled.
class TemplateConfigurationDialog extends StatefulWidget {
  final Exercise exercise;

  const TemplateConfigurationDialog({
    super.key,
    required this.exercise,
  });

  /// Shows the dialog and returns configured field values, or null if cancelled.
  static Future<Map<String, String>?> show(
    BuildContext context,
    Exercise exercise,
  ) {
    return showDialog<Map<String, String>>(
      context: context,
      barrierDismissible: false,
      builder: (context) => TemplateConfigurationDialog(exercise: exercise),
    );
  }

  @override
  State<TemplateConfigurationDialog> createState() =>
      _TemplateConfigurationDialogState();
}

class _TemplateConfigurationDialogState
    extends State<TemplateConfigurationDialog> {
  final Map<String, TextEditingController> _controllers = {};
  final Map<String, String?> _dropdownValues = {};

  @override
  void initState() {
    super.initState();
    _initializeControllers();
  }

  void _initializeControllers() {
    for (final field in widget.exercise.templateFields!) {
      if (field.hasOptions) {
        // For dropdown fields, use defaultValue or first option
        _dropdownValues[field.targetField] =
            field.defaultValue ?? field.options!.first;
      } else {
        // For text fields, create controller with default value
        _controllers[field.targetField] = TextEditingController(
          text: field.defaultValue ?? '',
        );
      }
    }
  }

  @override
  void dispose() {
    for (final controller in _controllers.values) {
      controller.dispose();
    }
    super.dispose();
  }

  Map<String, String> _collectValues() {
    final values = <String, String>{};

    for (final field in widget.exercise.templateFields!) {
      if (field.hasOptions) {
        final value = _dropdownValues[field.targetField];
        if (value != null && value.isNotEmpty) {
          values[field.targetField] = value;
        }
      } else {
        final controller = _controllers[field.targetField];
        if (controller != null && controller.text.isNotEmpty) {
          values[field.targetField] = controller.text;
        }
      }
    }

    return values;
  }

  @override
  Widget build(BuildContext context) {
    final fields = widget.exercise.templateFields!;

    return AlertDialog(
      title: Row(
        children: [
          Icon(
            Icons.tune,
            color: Theme.of(context).colorScheme.primary,
          ),
          const SizedBox(width: 12),
          Expanded(
            child: Column(
              crossAxisAlignment: CrossAxisAlignment.start,
              children: [
                const Text(
                  'Configure Exercise',
                  style: TextStyle(fontSize: 18),
                ),
                Text(
                  widget.exercise.name,
                  style: TextStyle(
                    fontSize: 14,
                    fontWeight: FontWeight.normal,
                    color: Theme.of(context).colorScheme.onSurfaceVariant,
                  ),
                ),
              ],
            ),
          ),
        ],
      ),
      content: SizedBox(
        width: 400,
        child: SingleChildScrollView(
          child: Column(
            mainAxisSize: MainAxisSize.min,
            crossAxisAlignment: CrossAxisAlignment.start,
            children: [
              Text(
                'This exercise is a template. Configure the following fields before running:',
                style: TextStyle(
                  color: Theme.of(context).colorScheme.onSurfaceVariant,
                ),
              ),
              const SizedBox(height: 16),
              ...fields.map((field) => _buildFieldInput(field)),
            ],
          ),
        ),
      ),
      actions: [
        TextButton(
          onPressed: () => Navigator.of(context).pop(null),
          child: const Text('Cancel'),
        ),
        FilledButton.icon(
          onPressed: () => Navigator.of(context).pop(_collectValues()),
          icon: const Icon(Icons.play_arrow),
          label: const Text('Run Exercise'),
        ),
      ],
    );
  }

  Widget _buildFieldInput(ExerciseTemplateField field) {
    final displayName = field.displayName ?? _formatTargetField(field.targetField);

    return Padding(
      padding: const EdgeInsets.only(bottom: 16),
      child: Column(
        crossAxisAlignment: CrossAxisAlignment.start,
        children: [
          // Field label
          Text(
            displayName,
            style: const TextStyle(
              fontWeight: FontWeight.w500,
            ),
          ),
          // Target field path (smaller, monospace)
          Text(
            field.targetField,
            style: TextStyle(
              fontSize: 11,
              fontFamily: 'monospace',
              color: Theme.of(context).colorScheme.onSurfaceVariant,
            ),
          ),
          // Description if available
          if (field.description != null && field.description!.isNotEmpty) ...[
            const SizedBox(height: 4),
            Text(
              field.description!,
              style: TextStyle(
                fontSize: 12,
                color: Theme.of(context).colorScheme.onSurfaceVariant,
              ),
            ),
          ],
          const SizedBox(height: 8),
          // Input widget
          if (field.hasOptions)
            _buildDropdownField(field)
          else
            _buildTextField(field),
        ],
      ),
    );
  }

  Widget _buildTextField(ExerciseTemplateField field) {
    return TextField(
      controller: _controllers[field.targetField],
      decoration: InputDecoration(
        hintText: field.defaultValue ?? 'Enter value',
        isDense: true,
        border: const OutlineInputBorder(),
      ),
    );
  }

  Widget _buildDropdownField(ExerciseTemplateField field) {
    return DropdownButtonFormField<String>(
      initialValue: _dropdownValues[field.targetField],
      decoration: const InputDecoration(
        isDense: true,
        border: OutlineInputBorder(),
      ),
      items: field.options!.map((option) {
        return DropdownMenuItem(
          value: option,
          child: Text(option),
        );
      }).toList(),
      onChanged: (value) {
        setState(() {
          _dropdownValues[field.targetField] = value;
        });
      },
    );
  }

  /// Formats a target field path into a readable display name.
  /// Example: 'deviceConfig.segments[0].audio.gain' -> 'Audio Gain'
  String _formatTargetField(String targetField) {
    // Extract the last meaningful part of the path
    final parts = targetField.split('.');
    final lastPart = parts.last;

    // Remove array notation and convert to title case
    final cleaned = lastPart
        .replaceAll(RegExp(r'\[\d+\]'), '')
        .replaceAll(RegExp(r'\[\*\]'), '')
        .replaceAll('_', ' ');

    // Title case
    return cleaned
        .split(' ')
        .map((word) =>
            word.isEmpty ? word : word[0].toUpperCase() + word.substring(1))
        .join(' ');
  }
}
