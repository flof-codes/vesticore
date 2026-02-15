import 'package:flutter/material.dart';

typedef SaveCallback = void Function(String personName, List<MapEntry<String, String>> metadataEntries);

class SaveRecordingDialog extends StatefulWidget {
  final SaveCallback onSave;

  const SaveRecordingDialog({
    super.key,
    required this.onSave,
  });

  @override
  State<SaveRecordingDialog> createState() => _SaveRecordingDialogState();

  /// Static method to show the dialog
  static Future<void> show(BuildContext context, SaveCallback onSave) async {
    await showDialog(
      context: context,
      builder: (BuildContext context) {
        return SaveRecordingDialog(onSave: onSave);
      },
    );
  }
}

class _SaveRecordingDialogState extends State<SaveRecordingDialog> {
  final TextEditingController _personNameController = TextEditingController();
  final List<MapEntry<TextEditingController, TextEditingController>> _metadataControllers = [
    MapEntry(TextEditingController(), TextEditingController()),
  ];

  @override
  void dispose() {
    // Dispose all controllers
    _personNameController.dispose();
    for (final controllers in _metadataControllers) {
      controllers.key.dispose();
      controllers.value.dispose();
    }
    super.dispose();
  }

  void _addMetadataField() {
    setState(() {
      _metadataControllers.add(
        MapEntry(
          TextEditingController(),
          TextEditingController(),
        ),
      );
    });
  }

  void _removeMetadataField(int index) {
    if (_metadataControllers.length > 1) {
      setState(() {
        // Dispose controllers before removing
        _metadataControllers[index].key.dispose();
        _metadataControllers[index].value.dispose();
        _metadataControllers.removeAt(index);
      });
    }
  }

  void _handleSave() {
    // Extract values from controllers
    final personName = _personNameController.text;
    final metadataEntries = _metadataControllers
        .map(
          (controllers) => MapEntry(
            controllers.key.text,
            controllers.value.text,
          ),
        )
        .toList();

    Navigator.of(context).pop();
    widget.onSave(personName, metadataEntries);
  }

  void _handleCancel() {
    Navigator.of(context).pop();
  }

  @override
  Widget build(BuildContext context) {
    return AlertDialog(
      title: const Text('Save Recording Data'),
      content: SingleChildScrollView(
        child: Column(
          mainAxisSize: MainAxisSize.min,
          crossAxisAlignment: CrossAxisAlignment.start,
          children: [
            const Text(
              'Person Name:',
              style: TextStyle(fontWeight: FontWeight.bold),
            ),
            const SizedBox(height: 8),
            TextField(
              controller: _personNameController,
              decoration: const InputDecoration(
                hintText: 'Enter person name',
                border: OutlineInputBorder(),
              ),
            ),
            const SizedBox(height: 16),
            const Text(
              'Additional Metadata:',
              style: TextStyle(fontWeight: FontWeight.bold),
            ),
            const SizedBox(height: 8),
            ..._buildMetadataFields(),
            const SizedBox(height: 8),
            TextButton(
              onPressed: _addMetadataField,
              child: const Text('+ Add Metadata'),
            ),
          ],
        ),
      ),
      actions: [
        TextButton(
          onPressed: _handleCancel,
          child: const Text('Cancel'),
        ),
        ElevatedButton(
          onPressed: _handleSave,
          child: const Text('Save'),
        ),
      ],
    );
  }

  List<Widget> _buildMetadataFields() {
    return _metadataControllers.asMap().entries.map((entry) {
      int index = entry.key;
      MapEntry<TextEditingController, TextEditingController> controllers = entry.value;

      return Padding(
        padding: const EdgeInsets.only(bottom: 8),
        child: Row(
          children: [
            Expanded(
              child: TextField(
                controller: controllers.key,
                decoration: const InputDecoration(
                  hintText: 'Key',
                  border: OutlineInputBorder(),
                ),
              ),
            ),
            const SizedBox(width: 8),
            Expanded(
              child: TextField(
                controller: controllers.value,
                decoration: const InputDecoration(
                  hintText: 'Value',
                  border: OutlineInputBorder(),
                ),
              ),
            ),
            IconButton(
              onPressed: _metadataControllers.length > 1
                  ? () => _removeMetadataField(index)
                  : null,
              icon: const Icon(Icons.remove_circle),
            ),
          ],
        ),
      );
    }).toList();
  }
}