import 'package:flutter/material.dart';
import '../../models/analysis/slot_sd_result.dart';
import '../../models/session/core/orientation_sample.dart';
import '../../utils/session_utils.dart';

/// Widget for analyzing SD across configurable time slots
class SlotSdAnalysisWidget extends StatefulWidget {
  /// Orientation samples to analyze
  final List<OrientationSample> samples;

  /// Session start time in milliseconds
  final int sessionStartTime;

  /// Session end time in milliseconds
  final int sessionEndTime;

  const SlotSdAnalysisWidget({
    super.key,
    required this.samples,
    required this.sessionStartTime,
    required this.sessionEndTime,
  });

  @override
  State<SlotSdAnalysisWidget> createState() => _SlotSdAnalysisWidgetState();
}

class _SlotSdAnalysisWidgetState extends State<SlotSdAnalysisWidget> {
  /// Separator timestamps in milliseconds (relative to session start)
  late List<int> _separatorsMs;

  /// Sliding window size for max/min roll SD calculation
  double _windowSizeSeconds = 1.0;

  /// Calculated results for each slot
  List<SlotSdResult> _results = [];

  /// Track which slots are included in the average calculation
  List<bool> _includedInAvg = [];

  @override
  void initState() {
    super.initState();
    // Default separators: 1s, 2s, 4s, 5s, 35s (in ms, relative to start)
    _separatorsMs = [1000, 2000, 4000, 5000, 35000];
    _calculateResults();
  }

  @override
  void didUpdateWidget(SlotSdAnalysisWidget oldWidget) {
    super.didUpdateWidget(oldWidget);
    if (oldWidget.samples != widget.samples ||
        oldWidget.sessionStartTime != widget.sessionStartTime ||
        oldWidget.sessionEndTime != widget.sessionEndTime) {
      _calculateResults();
    }
  }

  void _calculateResults() {
    // Convert relative separators to absolute timestamps
    final absoluteSeparators =
        _separatorsMs.map((ms) => widget.sessionStartTime + ms).toList();

    _results = SessionUtils.calculateSlotBasedSDWithSlidingWindow(
      samples: widget.samples,
      separatorsMs: absoluteSeparators,
      sessionStartMs: widget.sessionStartTime,
      sessionEndMs: widget.sessionEndTime,
      windowSizeSeconds: _windowSizeSeconds,
    );

    // Reset included state - all slots included by default
    _includedInAvg = List.filled(_results.length, true);
  }

  void _addSeparator() async {
    final sessionDurationSec =
        (widget.sessionEndTime - widget.sessionStartTime) / 1000.0;

    final result = await showDialog<double>(
      context: context,
      builder: (context) => _SeparatorInputDialog(
        title: 'Add Separator',
        maxSeconds: sessionDurationSec,
        existingSeparators: _separatorsMs.map((ms) => ms / 1000.0).toList(),
      ),
    );

    if (result != null) {
      setState(() {
        _separatorsMs.add((result * 1000).round());
        _separatorsMs.sort();
        _calculateResults();
      });
    }
  }

  void _editSeparator(int index) async {
    final currentValue = _separatorsMs[index] / 1000.0;
    final sessionDurationSec =
        (widget.sessionEndTime - widget.sessionStartTime) / 1000.0;

    final otherSeparators = List<double>.from(
      _separatorsMs
          .asMap()
          .entries
          .where((e) => e.key != index)
          .map((e) => e.value / 1000.0),
    );

    final result = await showDialog<double>(
      context: context,
      builder: (context) => _SeparatorInputDialog(
        title: 'Edit Separator',
        initialValue: currentValue,
        maxSeconds: sessionDurationSec,
        existingSeparators: otherSeparators,
      ),
    );

    if (result != null) {
      setState(() {
        _separatorsMs[index] = (result * 1000).round();
        _separatorsMs.sort();
        _calculateResults();
      });
    }
  }

  void _removeSeparator(int index) {
    setState(() {
      _separatorsMs.removeAt(index);
      _calculateResults();
    });
  }

  void _applyPreset5And45() {
    setState(() {
      _separatorsMs = [5000, 45000];
      _calculateResults();
    });
  }

  void _applyPresetEvery5Seconds() {
    final sessionDurationMs = widget.sessionEndTime - widget.sessionStartTime;
    final separators = <int>[];

    // Add a separator every 5 seconds
    for (int ms = 5000; ms < sessionDurationMs; ms += 5000) {
      separators.add(ms);
    }

    setState(() {
      _separatorsMs = separators;
      _calculateResults();
    });
  }

  String _formatSeparator(int ms) {
    final seconds = ms / 1000.0;
    if (seconds == seconds.truncateToDouble()) {
      return '${seconds.toInt()}s';
    }
    return '${seconds.toStringAsFixed(1)}s';
  }

  String _formatSD(double? value) {
    if (value == null) return '-';
    return '${value.toStringAsFixed(2)}°';
  }

  @override
  Widget build(BuildContext context) {
    final theme = Theme.of(context);

    return Card(
      child: Padding(
        padding: const EdgeInsets.all(16),
        child: Column(
          crossAxisAlignment: CrossAxisAlignment.start,
          children: [
            // Header
            Row(
              children: [
                Text(
                  'Slot-based SD Analysis',
                  style: theme.textTheme.titleMedium?.copyWith(
                    fontWeight: FontWeight.bold,
                  ),
                ),
                const SizedBox(width: 8),
                Container(
                  padding: const EdgeInsets.symmetric(
                    horizontal: 8,
                    vertical: 2,
                  ),
                  decoration: BoxDecoration(
                    color: Colors.indigo.shade100,
                    borderRadius: BorderRadius.circular(12),
                    border: Border.all(color: Colors.indigo.shade300),
                  ),
                  child: Text(
                    '${_results.length} slots',
                    style: TextStyle(
                      fontSize: 11,
                      color: Colors.indigo.shade700,
                      fontWeight: FontWeight.w500,
                    ),
                  ),
                ),
              ],
            ),
            const SizedBox(height: 8),
            Text(
              'Configure time separators to analyze SD in each slot',
              style: theme.textTheme.bodySmall?.copyWith(
                color: Colors.grey[600],
              ),
            ),
            const SizedBox(height: 16),

            // Presets row
            Row(
              children: [
                Text(
                  'Presets: ',
                  style: theme.textTheme.bodySmall?.copyWith(
                    color: Colors.grey[600],
                  ),
                ),
                const SizedBox(width: 8),
                ActionChip(
                  label: const Text('5s, 45s'),
                  onPressed: _applyPreset5And45,
                  backgroundColor: Colors.orange.shade50,
                  side: BorderSide(color: Colors.orange.shade200),
                ),
                const SizedBox(width: 8),
                ActionChip(
                  label: const Text('Every 5s'),
                  onPressed: _applyPresetEvery5Seconds,
                  backgroundColor: Colors.orange.shade50,
                  side: BorderSide(color: Colors.orange.shade200),
                ),
              ],
            ),
            const SizedBox(height: 12),

            // Separator chips
            Wrap(
              spacing: 8,
              runSpacing: 8,
              children: [
                ..._separatorsMs.asMap().entries.map((entry) {
                  return InputChip(
                    label: Text(_formatSeparator(entry.value)),
                    onPressed: () => _editSeparator(entry.key),
                    onDeleted: () => _removeSeparator(entry.key),
                    deleteIcon: const Icon(Icons.close, size: 16),
                    backgroundColor: Colors.blue.shade50,
                    side: BorderSide(color: Colors.blue.shade200),
                  );
                }),
                ActionChip(
                  label: const Icon(Icons.add, size: 18),
                  onPressed: _addSeparator,
                  backgroundColor: Colors.grey.shade100,
                  side: BorderSide(color: Colors.grey.shade300),
                ),
              ],
            ),
            const SizedBox(height: 12),

            // Window size slider for max/min roll SD
            Row(
              children: [
                Text(
                  'Window: ',
                  style: theme.textTheme.bodySmall?.copyWith(
                    color: Colors.grey[700],
                  ),
                ),
                Expanded(
                  child: Slider(
                    value: _windowSizeSeconds,
                    min: 0.1,
                    max: 5.0,
                    divisions: 49,
                    label: '${_windowSizeSeconds.toStringAsFixed(1)}s',
                    onChanged: (value) {
                      setState(() => _windowSizeSeconds = value);
                    },
                    onChangeEnd: (value) {
                      _calculateResults();
                    },
                  ),
                ),
                SizedBox(
                  width: 45,
                  child: Text(
                    '${_windowSizeSeconds.toStringAsFixed(1)}s',
                    style: theme.textTheme.bodySmall?.copyWith(
                      color: Colors.grey[700],
                    ),
                  ),
                ),
              ],
            ),
            const SizedBox(height: 8),

            // Results table
            if (widget.samples.isEmpty)
              _buildEmptyState()
            else
              _buildResultsTable(theme),
          ],
        ),
      ),
    );
  }

  Widget _buildEmptyState() {
    return Container(
      height: 100,
      alignment: Alignment.center,
      decoration: BoxDecoration(
        color: Colors.grey.shade50,
        borderRadius: BorderRadius.circular(8),
        border: Border.all(color: Colors.grey.shade200),
      ),
      child: Column(
        mainAxisAlignment: MainAxisAlignment.center,
        children: [
          Icon(Icons.analytics_outlined, size: 36, color: Colors.grey[400]),
          const SizedBox(height: 8),
          Text(
            'No samples available',
            style: TextStyle(color: Colors.grey[600], fontSize: 14),
          ),
        ],
      ),
    );
  }

  Widget _buildResultsTable(ThemeData theme) {
    // Build data rows
    final dataRows = <DataRow>[];

    for (int i = 0; i < _results.length; i++) {
      final result = _results[i];
      // Use relative timestamps for display
      final relativeStart = result.startTimeMs - widget.sessionStartTime;
      final relativeEnd = result.endTimeMs - widget.sessionStartTime;
      final relativeResult = SlotSdResult(
        startTimeMs: relativeStart,
        endTimeMs: relativeEnd,
        sampleCount: result.sampleCount,
        pitchSD: result.pitchSD,
        rollSD: result.rollSD,
        combinedSD: result.combinedSD,
        maxRollSD: result.maxRollSD,
        minRollSD: result.minRollSD,
      );

      dataRows.add(DataRow(
        cells: [
          DataCell(
            Checkbox(
              value: _includedInAvg.length > i ? _includedInAvg[i] : true,
              onChanged: (value) {
                setState(() {
                  if (_includedInAvg.length > i) {
                    _includedInAvg[i] = value ?? true;
                  }
                });
              },
            ),
          ),
          DataCell(Text(relativeResult.slotLabel)),
          DataCell(Text('${relativeResult.durationSeconds.toStringAsFixed(1)}s')),
          DataCell(Text('${result.sampleCount}')),
          DataCell(Text(_formatSD(result.pitchSD))),
          DataCell(Text(_formatSD(result.rollSD))),
          DataCell(
            Text(
              _formatSD(result.combinedSD),
              style: const TextStyle(fontWeight: FontWeight.w500),
            ),
          ),
          DataCell(Text(_formatSD(result.maxRollSD))),
          DataCell(Text(_formatSD(result.minRollSD))),
        ],
      ));
    }

    // Add AVG row
    dataRows.add(_buildAvgRow());

    return SingleChildScrollView(
      scrollDirection: Axis.horizontal,
      child: DataTable(
        headingRowColor: WidgetStateProperty.all(Colors.grey.shade100),
        columnSpacing: 24,
        columns: const [
          DataColumn(label: Text('Avg')),
          DataColumn(label: Text('Slot')),
          DataColumn(label: Text('Duration')),
          DataColumn(label: Text('Samples'), numeric: true),
          DataColumn(label: Text('Pitch SD'), numeric: true),
          DataColumn(label: Text('Roll SD'), numeric: true),
          DataColumn(label: Text('Combined'), numeric: true),
          DataColumn(label: Text('Max Roll SD'), numeric: true),
          DataColumn(label: Text('Min Roll SD'), numeric: true),
        ],
        rows: dataRows,
      ),
    );
  }

  DataRow _buildAvgRow() {
    // Get included results
    final includedResults = <SlotSdResult>[];
    for (int i = 0; i < _results.length; i++) {
      if (_includedInAvg.length > i && _includedInAvg[i]) {
        includedResults.add(_results[i]);
      }
    }

    if (includedResults.isEmpty) {
      return DataRow(
        color: WidgetStateProperty.all(Colors.amber.shade50),
        cells: [
          const DataCell(Text('')),
          DataCell(
            Text('AVG', style: TextStyle(fontWeight: FontWeight.bold, color: Colors.amber.shade800)),
          ),
          const DataCell(Text('-')),
          const DataCell(Text('-')),
          const DataCell(Text('-')),
          const DataCell(Text('-')),
          const DataCell(Text('-')),
          const DataCell(Text('-')),
          const DataCell(Text('-')),
        ],
      );
    }

    // Calculate averages
    final count = includedResults.length;

    // Duration average
    double totalDuration = 0;
    for (final r in includedResults) {
      totalDuration += r.durationSeconds;
    }
    final avgDuration = totalDuration / count;

    // Samples average
    int totalSamples = 0;
    for (final r in includedResults) {
      totalSamples += r.sampleCount;
    }
    final avgSamples = totalSamples / count;

    // Pitch SD average
    final pitchValues = includedResults.where((r) => r.pitchSD != null).map((r) => r.pitchSD!).toList();
    final avgPitchSD = pitchValues.isNotEmpty ? pitchValues.reduce((a, b) => a + b) / pitchValues.length : null;

    // Roll SD average
    final rollValues = includedResults.where((r) => r.rollSD != null).map((r) => r.rollSD!).toList();
    final avgRollSD = rollValues.isNotEmpty ? rollValues.reduce((a, b) => a + b) / rollValues.length : null;

    // Combined SD average
    final combinedValues = includedResults.where((r) => r.combinedSD != null).map((r) => r.combinedSD!).toList();
    final avgCombinedSD = combinedValues.isNotEmpty ? combinedValues.reduce((a, b) => a + b) / combinedValues.length : null;

    // Max Roll SD average
    final maxRollValues = includedResults.where((r) => r.maxRollSD != null).map((r) => r.maxRollSD!).toList();
    final avgMaxRollSD = maxRollValues.isNotEmpty ? maxRollValues.reduce((a, b) => a + b) / maxRollValues.length : null;

    // Min Roll SD average
    final minRollValues = includedResults.where((r) => r.minRollSD != null).map((r) => r.minRollSD!).toList();
    final avgMinRollSD = minRollValues.isNotEmpty ? minRollValues.reduce((a, b) => a + b) / minRollValues.length : null;

    return DataRow(
      color: WidgetStateProperty.all(Colors.amber.shade50),
      cells: [
        const DataCell(Text('')),
        DataCell(
          Text('AVG', style: TextStyle(fontWeight: FontWeight.bold, color: Colors.amber.shade800)),
        ),
        DataCell(Text('${avgDuration.toStringAsFixed(1)}s')),
        DataCell(Text(avgSamples.toStringAsFixed(0))),
        DataCell(Text(_formatSD(avgPitchSD))),
        DataCell(Text(_formatSD(avgRollSD))),
        DataCell(
          Text(
            _formatSD(avgCombinedSD),
            style: const TextStyle(fontWeight: FontWeight.w500),
          ),
        ),
        DataCell(Text(_formatSD(avgMaxRollSD))),
        DataCell(Text(_formatSD(avgMinRollSD))),
      ],
    );
  }
}

/// Dialog for adding/editing separator values
class _SeparatorInputDialog extends StatefulWidget {
  final String title;
  final double? initialValue;
  final double maxSeconds;
  final List<double> existingSeparators;

  const _SeparatorInputDialog({
    required this.title,
    this.initialValue,
    required this.maxSeconds,
    required this.existingSeparators,
  });

  @override
  State<_SeparatorInputDialog> createState() => _SeparatorInputDialogState();
}

class _SeparatorInputDialogState extends State<_SeparatorInputDialog> {
  late TextEditingController _controller;
  String? _errorText;

  @override
  void initState() {
    super.initState();
    _controller = TextEditingController(
      text: widget.initialValue?.toString() ?? '',
    );
  }

  @override
  void dispose() {
    _controller.dispose();
    super.dispose();
  }

  void _validate() {
    final text = _controller.text.trim();
    if (text.isEmpty) {
      setState(() => _errorText = 'Enter a value');
      return;
    }

    final value = double.tryParse(text);
    if (value == null) {
      setState(() => _errorText = 'Invalid number');
      return;
    }

    if (value <= 0) {
      setState(() => _errorText = 'Must be greater than 0');
      return;
    }

    if (value >= widget.maxSeconds) {
      setState(() => _errorText = 'Must be less than ${widget.maxSeconds.toStringAsFixed(1)}s');
      return;
    }

    // Check for duplicates
    if (widget.existingSeparators.any((s) => (s - value).abs() < 0.01)) {
      setState(() => _errorText = 'Separator already exists');
      return;
    }

    setState(() => _errorText = null);
  }

  @override
  Widget build(BuildContext context) {
    return AlertDialog(
      title: Text(widget.title),
      content: TextField(
        controller: _controller,
        keyboardType: const TextInputType.numberWithOptions(decimal: true),
        autofocus: true,
        decoration: InputDecoration(
          labelText: 'Time (seconds)',
          hintText: 'e.g., 1.5',
          errorText: _errorText,
          suffixText: 's',
        ),
        onChanged: (_) => _validate(),
        onSubmitted: (_) => _submit(),
      ),
      actions: [
        TextButton(
          onPressed: () => Navigator.of(context).pop(),
          child: const Text('Cancel'),
        ),
        TextButton(
          onPressed: _submit,
          child: const Text('OK'),
        ),
      ],
    );
  }

  void _submit() {
    _validate();
    if (_errorText != null) return;

    final value = double.tryParse(_controller.text.trim());
    if (value != null) {
      Navigator.of(context).pop(value);
    }
  }
}
