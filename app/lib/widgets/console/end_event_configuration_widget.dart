import 'package:flutter/material.dart';
import '../../models/end_conditions/end_event.dart';
import '../../models/end_conditions/stability_end_event.dart';
import '../../models/end_conditions/jump_landing_end_event.dart';
import '../../utils/end_event_parser.dart';
import 'stability_config_widget.dart';
import 'jump_landing_config_widget.dart';

/// Widget for configuring exercise end events
class EndEventConfigurationWidget extends StatefulWidget {
  final List<EndEvent> endEvents;
  final ValueChanged<List<EndEvent>> onChanged;
  final bool enabled;

  const EndEventConfigurationWidget({
    super.key,
    required this.endEvents,
    required this.onChanged,
    this.enabled = true,
  });

  @override
  State<EndEventConfigurationWidget> createState() =>
      _EndEventConfigurationWidgetState();
}

class _EndEventConfigurationWidgetState
    extends State<EndEventConfigurationWidget> {
  late List<EndEvent> _endEvents;

  @override
  void initState() {
    super.initState();
    _endEvents = List<EndEvent>.from(widget.endEvents);
  }

  @override
  void didUpdateWidget(EndEventConfigurationWidget oldWidget) {
    super.didUpdateWidget(oldWidget);
    if (widget.endEvents != oldWidget.endEvents) {
      _endEvents = List<EndEvent>.from(widget.endEvents);
    }
  }

  void _notifyChange() {
    widget.onChanged(List<EndEvent>.from(_endEvents));
  }

  void _addEndEvent(EndEvent event) {
    setState(() {
      _endEvents.add(event);
    });
    _notifyChange();
  }

  void _removeEndEvent(int index) {
    setState(() {
      _endEvents.removeAt(index);
    });
    _notifyChange();
  }

  void _updateEndEvent(int index, EndEvent event) {
    setState(() {
      _endEvents[index] = event;
    });
    _notifyChange();
  }

  @override
  Widget build(BuildContext context) {
    return Column(
      crossAxisAlignment: CrossAxisAlignment.start,
      children: [
        // Header
        Row(
          children: [
            const Text(
              'End Events',
              style: TextStyle(fontSize: 16, fontWeight: FontWeight.bold),
            ),
            const SizedBox(width: 8),
            Icon(Icons.info_outline, size: 18, color: Colors.grey.shade600),
            const Spacer(),
            Text(
              '${_endEvents.length} configured',
              style: TextStyle(fontSize: 12, color: Colors.grey.shade600),
            ),
          ],
        ),
        const SizedBox(height: 4),
        Text(
          'Events that can end this mode early before maximum duration',
          style: TextStyle(fontSize: 12, color: Colors.grey.shade600),
        ),
        const SizedBox(height: 16),

        // Configured events list
        if (_endEvents.isNotEmpty) ...[
          ...List.generate(_endEvents.length, (index) {
            final event = _endEvents[index];
            return _buildEndEventCard(index, event);
          }),
          const SizedBox(height: 16),
        ],

        // Add new event section
        if (widget.enabled) ...[
          const Divider(),
          const SizedBox(height: 8),
          const Text(
            'Add End Event:',
            style: TextStyle(fontSize: 14, fontWeight: FontWeight.w500),
          ),
          const SizedBox(height: 8),
          _buildAddEventButtons(),
        ],

        // Empty state
        if (_endEvents.isEmpty) ...[
          Container(
            padding: const EdgeInsets.all(16),
            decoration: BoxDecoration(
              color: Colors.grey.shade50,
              borderRadius: BorderRadius.circular(8),
              border: Border.all(color: Colors.grey.shade200),
            ),
            child: Column(
              children: [
                Icon(
                  Icons.timer_off_outlined,
                  size: 32,
                  color: Colors.grey.shade400,
                ),
                const SizedBox(height: 8),
                Text(
                  'No end events configured',
                  style: TextStyle(
                    fontWeight: FontWeight.w500,
                    color: Colors.grey.shade600,
                  ),
                ),
                const SizedBox(height: 4),
                Text(
                  'Exercise will run for the full duration',
                  style: TextStyle(fontSize: 12, color: Colors.grey.shade500),
                ),
              ],
            ),
          ),
        ],
      ],
    );
  }

  Widget _buildEndEventCard(int index, EndEvent event) {
    return Card(
      margin: const EdgeInsets.only(bottom: 12),
      child: Padding(
        padding: const EdgeInsets.all(16),
        child: Column(
          crossAxisAlignment: CrossAxisAlignment.start,
          children: [
            // Header with type and actions
            Row(
              children: [
                Icon(
                  _getEventIcon(event.type),
                  size: 20,
                  color: _getEventColor(event.type),
                ),
                const SizedBox(width: 8),
                Expanded(
                  child: Column(
                    crossAxisAlignment: CrossAxisAlignment.start,
                    children: [
                      Text(
                        _getEventTypeName(event.type),
                        style: const TextStyle(
                          fontWeight: FontWeight.bold,
                          fontSize: 14,
                        ),
                      ),
                      Text(
                        event.description,
                        style: TextStyle(
                          fontSize: 12,
                          color: Colors.grey.shade600,
                        ),
                      ),
                    ],
                  ),
                ),
                if (widget.enabled) ...[
                  IconButton(
                    onPressed: () => _removeEndEvent(index),
                    icon: const Icon(Icons.delete, size: 18),
                    color: Colors.red.shade600,
                    tooltip: 'Remove end event',
                  ),
                ],
              ],
            ),
            const SizedBox(height: 12),

            // Event-specific configuration
            _buildEventConfigWidget(index, event),

            // Validation errors
            if (!event.isValid()) ...[
              const SizedBox(height: 8),
              Container(
                padding: const EdgeInsets.all(8),
                decoration: BoxDecoration(
                  color: Colors.red.shade50,
                  borderRadius: BorderRadius.circular(4),
                  border: Border.all(color: Colors.red.shade200),
                ),
                child: Column(
                  crossAxisAlignment: CrossAxisAlignment.start,
                  children: [
                    Row(
                      children: [
                        Icon(
                          Icons.warning,
                          size: 16,
                          color: Colors.red.shade600,
                        ),
                        const SizedBox(width: 4),
                        Text(
                          'Configuration Issues:',
                          style: TextStyle(
                            fontSize: 12,
                            fontWeight: FontWeight.bold,
                            color: Colors.red.shade700,
                          ),
                        ),
                      ],
                    ),
                    const SizedBox(height: 4),
                    ...event.getValidationErrors().map(
                      (error) => Text(
                        '• $error',
                        style: TextStyle(
                          fontSize: 11,
                          color: Colors.red.shade600,
                        ),
                      ),
                    ),
                  ],
                ),
              ),
            ],
          ],
        ),
      ),
    );
  }

  Widget _buildEventConfigWidget(int index, EndEvent event) {
    switch (event.type) {
      case EndEventType.stability:
        return StabilityConfigWidget(
          event: event as StabilityEndEvent,
          enabled: widget.enabled,
          onChanged: (newEvent) => _updateEndEvent(index, newEvent),
        );
      case EndEventType.jumpLanding:
        return JumpLandingConfigWidget(
          event: event as JumpLandingEndEvent,
          enabled: widget.enabled,
          onChanged: (newEvent) => _updateEndEvent(index, newEvent),
        );
    }
  }

  Widget _buildAddEventButtons() {
    return Wrap(
      spacing: 8,
      runSpacing: 8,
      children: [
        ElevatedButton.icon(
          onPressed: () {
            _addEndEvent(EndEventParser.createDefaultStability());
          },
          icon: const Icon(Icons.analytics, size: 18),
          label: const Text('Stability'),
          style: ElevatedButton.styleFrom(
            backgroundColor: Colors.blue,
            foregroundColor: Colors.white,
            padding: const EdgeInsets.symmetric(horizontal: 12, vertical: 8),
          ),
        ),
        ElevatedButton.icon(
          onPressed: () {
            _addEndEvent(EndEventParser.createDefaultJumpLanding());
          },
          icon: const Icon(Icons.sports_gymnastics, size: 18),
          label: const Text('Jump Landing'),
          style: ElevatedButton.styleFrom(
            backgroundColor: Colors.orange,
            foregroundColor: Colors.white,
            padding: const EdgeInsets.symmetric(horizontal: 12, vertical: 8),
          ),
        ),
      ],
    );
  }

  IconData _getEventIcon(EndEventType type) {
    switch (type) {
      case EndEventType.stability:
        return Icons.analytics;
      case EndEventType.jumpLanding:
        return Icons.sports_gymnastics;
    }
  }

  Color _getEventColor(EndEventType type) {
    switch (type) {
      case EndEventType.stability:
        return Colors.blue;
      case EndEventType.jumpLanding:
        return Colors.orange;
    }
  }

  String _getEventTypeName(EndEventType type) {
    switch (type) {
      case EndEventType.stability:
        return 'Stability';
      case EndEventType.jumpLanding:
        return 'Jump Landing';
    }
  }
}
