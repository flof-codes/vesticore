import 'package:flutter/material.dart';
import '../../models/exercise.dart';
import '../../models/exercise_template_field.dart';
import '../../models/template_field_registry.dart';

/// Dialog for adding a new template field to an exercise.
///
/// Displays a searchable list of available fields organized by category,
/// and allows configuration of display name, description, default value, and options.
class AddTemplateFieldDialog extends StatefulWidget {
  final Exercise currentExercise;
  final List<String> existingTargets;
  final ExerciseTemplateField? editingField;

  const AddTemplateFieldDialog({
    super.key,
    required this.currentExercise,
    required this.existingTargets,
    this.editingField,
  });

  @override
  State<AddTemplateFieldDialog> createState() => _AddTemplateFieldDialogState();
}

class _AddTemplateFieldDialogState extends State<AddTemplateFieldDialog> {
  TemplatableField? _selectedField;
  final _displayNameController = TextEditingController();
  final _descriptionController = TextEditingController();
  final _defaultValueController = TextEditingController();
  final _optionsController = TextEditingController();
  final _searchController = TextEditingController();
  String _searchQuery = '';

  late Map<String, List<TemplatableField>> _fieldsByCategory;
  late List<TemplatableField> _allFields;

  @override
  void initState() {
    super.initState();
    _loadAvailableFields();

    // If editing, pre-populate form
    if (widget.editingField != null) {
      _populateFromEditingField();
    }
  }

  void _loadAvailableFields() {
    _allFields = TemplateFieldRegistry.getFieldsForExercise(widget.currentExercise);

    // When editing, allow the current field's target; otherwise filter out existing targets
    final excludeTargets = widget.editingField != null
        ? widget.existingTargets.where((t) => t != widget.editingField!.targetField).toList()
        : widget.existingTargets;

    _allFields = _allFields
        .where((f) => !excludeTargets.contains(f.targetField))
        .toList();

    _fieldsByCategory = {};
    for (final field in _allFields) {
      _fieldsByCategory.putIfAbsent(field.category, () => []).add(field);
    }
  }

  void _populateFromEditingField() {
    final editField = widget.editingField!;

    // Find the matching TemplatableField
    _selectedField = _allFields.firstWhere(
      (f) => f.targetField == editField.targetField,
      orElse: () => _allFields.first,
    );

    _displayNameController.text = editField.displayName ?? '';
    _descriptionController.text = editField.description ?? '';
    _defaultValueController.text = editField.defaultValue ?? '';
    _optionsController.text = editField.options?.join(', ') ?? '';
  }

  @override
  void dispose() {
    _displayNameController.dispose();
    _descriptionController.dispose();
    _defaultValueController.dispose();
    _optionsController.dispose();
    _searchController.dispose();
    super.dispose();
  }

  List<TemplatableField> _getFilteredFields() {
    if (_searchQuery.isEmpty) return _allFields;

    final query = _searchQuery.toLowerCase();
    return _allFields.where((f) =>
      f.displayName.toLowerCase().contains(query) ||
      f.targetField.toLowerCase().contains(query) ||
      f.category.toLowerCase().contains(query)
    ).toList();
  }

  void _onFieldSelected(TemplatableField field) {
    setState(() {
      _selectedField = field;

      // Pre-populate display name and default value from registry
      if (_displayNameController.text.isEmpty) {
        _displayNameController.text = field.displayName;
      }

      // Get current value from exercise
      final currentValue = field.getValue(widget.currentExercise);
      if (_defaultValueController.text.isEmpty && currentValue != null) {
        _defaultValueController.text = currentValue;
      }

      // Pre-populate options for dropdown fields
      if (_optionsController.text.isEmpty && field.options != null) {
        _optionsController.text = field.options!.join(', ');
      }
    });
  }

  ExerciseTemplateField _buildTemplateField() {
    final options = _optionsController.text.trim().isNotEmpty
        ? _optionsController.text.split(',').map((s) => s.trim()).toList()
        : null;

    return ExerciseTemplateField(
      id: widget.editingField?.id,
      targetField: _selectedField!.targetField,
      displayName: _displayNameController.text.trim().isNotEmpty
          ? _displayNameController.text.trim()
          : null,
      description: _descriptionController.text.trim().isNotEmpty
          ? _descriptionController.text.trim()
          : null,
      defaultValue: _defaultValueController.text.trim().isNotEmpty
          ? _defaultValueController.text.trim()
          : null,
      options: options,
    );
  }

  @override
  Widget build(BuildContext context) {
    final isEditing = widget.editingField != null;
    final filteredFields = _getFilteredFields();

    return AlertDialog(
      title: Text(isEditing ? 'Edit Template Field' : 'Add Template Field'),
      content: SizedBox(
        width: 500,
        height: 500,
        child: Column(
          crossAxisAlignment: CrossAxisAlignment.start,
          children: [
            // Step 1: Field selection (or show selected field when editing)
            if (_selectedField == null) ...[
              Text(
                'Select a field to make templatable:',
                style: Theme.of(context).textTheme.titleSmall,
              ),
              const SizedBox(height: 8),

              // Search box
              TextField(
                controller: _searchController,
                decoration: const InputDecoration(
                  hintText: 'Search fields...',
                  prefixIcon: Icon(Icons.search),
                  isDense: true,
                ),
                onChanged: (value) => setState(() => _searchQuery = value),
              ),
              const SizedBox(height: 8),

              // Field list
              Expanded(
                child: _buildFieldList(filteredFields),
              ),
            ] else ...[
              // Show selected field and configuration form
              _buildSelectedFieldHeader(),
              const SizedBox(height: 16),
              Expanded(
                child: SingleChildScrollView(
                  child: _buildConfigurationForm(),
                ),
              ),
            ],
          ],
        ),
      ),
      actions: [
        TextButton(
          onPressed: () => Navigator.of(context).pop(),
          child: const Text('Cancel'),
        ),
        if (_selectedField != null)
          TextButton(
            onPressed: () {
              if (!isEditing) {
                // Go back to field selection
                setState(() => _selectedField = null);
              }
            },
            child: Text(isEditing ? '' : 'Back'),
          ),
        if (_selectedField != null)
          FilledButton(
            onPressed: () {
              Navigator.of(context).pop(_buildTemplateField());
            },
            child: Text(isEditing ? 'Save' : 'Add Field'),
          ),
      ],
    );
  }

  Widget _buildFieldList(List<TemplatableField> fields) {
    if (fields.isEmpty) {
      return Center(
        child: Text(
          _searchQuery.isNotEmpty
              ? 'No fields match your search.'
              : 'No available fields.',
          style: Theme.of(context).textTheme.bodyMedium?.copyWith(
            color: Theme.of(context).colorScheme.onSurfaceVariant,
          ),
        ),
      );
    }

    // Group filtered fields by category
    final groupedFields = <String, List<TemplatableField>>{};
    for (final field in fields) {
      groupedFields.putIfAbsent(field.category, () => []).add(field);
    }

    return ListView(
      children: groupedFields.entries.map((entry) {
        return Column(
          crossAxisAlignment: CrossAxisAlignment.start,
          children: [
            // Category header
            Padding(
              padding: const EdgeInsets.symmetric(vertical: 8, horizontal: 4),
              child: Text(
                entry.key,
                style: Theme.of(context).textTheme.labelMedium?.copyWith(
                  color: Theme.of(context).colorScheme.primary,
                  fontWeight: FontWeight.bold,
                ),
              ),
            ),
            // Fields in category
            ...entry.value.map((field) => _buildFieldListItem(field)),
          ],
        );
      }).toList(),
    );
  }

  Widget _buildFieldListItem(TemplatableField field) {
    final currentValue = field.getValue(widget.currentExercise);

    return InkWell(
      onTap: () => _onFieldSelected(field),
      child: Padding(
        padding: const EdgeInsets.symmetric(vertical: 6, horizontal: 4),
        child: Row(
          children: [
            Expanded(
              child: Text(
                field.targetField,
                style: TextStyle(
                  fontFamily: 'monospace',
                  fontSize: 12,
                  color: Theme.of(context).colorScheme.onSurface,
                ),
              ),
            ),
            if (currentValue != null)
              Container(
                constraints: const BoxConstraints(maxWidth: 120),
                child: Text(
                  currentValue,
                  overflow: TextOverflow.ellipsis,
                  textAlign: TextAlign.right,
                  style: Theme.of(context).textTheme.bodySmall?.copyWith(
                        color: Theme.of(context).colorScheme.onSurfaceVariant,
                      ),
                ),
              ),
          ],
        ),
      ),
    );
  }

  Widget _buildSelectedFieldHeader() {
    return Container(
      padding: const EdgeInsets.all(12),
      decoration: BoxDecoration(
        color: Theme.of(context).colorScheme.primaryContainer.withValues(alpha: 0.3),
        borderRadius: BorderRadius.circular(8),
      ),
      child: Row(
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
                Text(
                  _selectedField!.displayName,
                  style: Theme.of(context).textTheme.titleMedium?.copyWith(
                    fontWeight: FontWeight.bold,
                  ),
                ),
                Text(
                  _selectedField!.targetField,
                  style: TextStyle(
                    fontFamily: 'monospace',
                    fontSize: 12,
                    color: Theme.of(context).colorScheme.onSurfaceVariant,
                  ),
                ),
              ],
            ),
          ),
          Text(
            _selectedField!.category,
            style: Theme.of(context).textTheme.labelSmall?.copyWith(
              color: Theme.of(context).colorScheme.primary,
            ),
          ),
        ],
      ),
    );
  }

  Widget _buildConfigurationForm() {
    return Column(
      crossAxisAlignment: CrossAxisAlignment.start,
      children: [
        // Display Name
        TextField(
          controller: _displayNameController,
          decoration: InputDecoration(
            labelText: 'Display Name',
            hintText: _selectedField!.displayName,
            helperText: 'Label shown to users when filling in the template',
          ),
        ),
        const SizedBox(height: 16),

        // Description
        TextField(
          controller: _descriptionController,
          decoration: const InputDecoration(
            labelText: 'Description (optional)',
            hintText: 'Help text for users',
            helperText: 'Additional context about this field',
          ),
          maxLines: 2,
        ),
        const SizedBox(height: 16),

        // Default Value
        TextField(
          controller: _defaultValueController,
          decoration: InputDecoration(
            labelText: 'Default Value',
            hintText: _selectedField!.getValue(widget.currentExercise) ?? 'Enter default',
            helperText: 'Pre-filled value when template is used',
          ),
        ),
        const SizedBox(height: 16),

        // Options (for dropdown fields)
        if (_selectedField!.type == FieldType.dropdown) ...[
          TextField(
            controller: _optionsController,
            decoration: const InputDecoration(
              labelText: 'Options',
              hintText: 'Option 1, Option 2, Option 3',
              helperText: 'Comma-separated list of choices',
            ),
          ),
          const SizedBox(height: 8),
          if (_selectedField!.options != null)
            Text(
              'Available: ${_selectedField!.options!.join(", ")}',
              style: Theme.of(context).textTheme.bodySmall?.copyWith(
                color: Theme.of(context).colorScheme.onSurfaceVariant,
              ),
            ),
        ],
      ],
    );
  }
}
