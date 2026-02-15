import 'dart:async';
import 'package:app/models/session/segments/mode_transition.dart';

import 'protocol_types.dart';
import '../debug_service.dart';

/// Parses metadata blocks and tracks mode transitions.
/// Handles METADATA_START/END state management and extracts key-value pairs.
class MetadataParser {
  // State management
  bool _inMetadataBlock = false;
  final Map<String, String> _currentMetadata = {};

  // Stream controllers
  final _modeTransitionController =
      StreamController<ModeTransition>.broadcast();
  final _completedMetadataController =
      StreamController<Map<String, String>>.broadcast();

  /// Whether we're currently inside a metadata block
  bool get isInMetadataBlock => _inMetadataBlock;

  /// Current metadata being collected
  Map<String, String> get currentMetadata => Map.unmodifiable(_currentMetadata);

  /// Stream of mode transitions detected in metadata
  Stream<ModeTransition> get modeTransitionStream =>
      _modeTransitionController.stream;

  /// Stream of completed metadata blocks (emitted on METADATA_END)
  Stream<Map<String, String>> get completedMetadataStream =>
      _completedMetadataController.stream;

  /// Process a protocol message
  void processProtocolMessage(ProtocolMessage message) {
    switch (message.type) {
      case ProtocolMessageType.metadataStart:
        _handleMetadataStart();
        break;
      case ProtocolMessageType.metadataEnd:
        _handleMetadataEnd();
        break;
      case ProtocolMessageType.metadataLine:
        _handleMetadataLine(message);
        break;
      default:
        // Ignore non-metadata messages
        break;
    }
  }

  /// Process a raw metadata line (fallback for direct line parsing)
  void processRawLine(String line) {
    if (!_inMetadataBlock) return;

    if (line.startsWith('# ')) {
      final content = line.substring(2).trim();
      final colonIndex = content.indexOf(':');
      if (colonIndex != -1) {
        final key = content.substring(0, colonIndex).trim();
        final value = content.substring(colonIndex + 1).trim();
        _addMetadata(key, value);
      }
    }
  }

  void _handleMetadataStart() {
    _inMetadataBlock = true;
    _currentMetadata.clear();
  }

  void _handleMetadataEnd() {
    if (_inMetadataBlock) {
      // Emit completed metadata block
      if (_currentMetadata.isNotEmpty) {
        _completedMetadataController.add(Map.from(_currentMetadata));
      }

      _inMetadataBlock = false;
      _currentMetadata.clear();
    }
  }

  void _handleMetadataLine(ProtocolMessage message) {
    // Special handling for transition lines - they can come outside metadata blocks
    bool isTransitionLine = false;
    if (message.parsedData != null && message.parsedData!.isNotEmpty) {
      final key = message.parsedData!.keys.first;
      isTransitionLine = key.startsWith('transition_') && key.contains('_to_');
    }

    if (!_inMetadataBlock && !isTransitionLine) {
      return;
    }

    // Use parsed data if available
    if (message.parsedData != null && message.parsedData!.isNotEmpty) {
      message.parsedData!.forEach((key, value) {
        _addMetadata(key, value.toString());
      });
    } else {
      debugService.debug('No parsed data, falling back to raw line parsing', category: DebugService.streaming);
      // Fallback to raw line parsing
      processRawLine(message.rawContent);
    }
  }

  void _addMetadata(String key, String value) {
    _currentMetadata[key] = value;

    // Check for mode transitions in the format: transition_X_to_Y
    // Example: transition_0_to_1: "sample:0,time:1096,type:duration"
    if (key.startsWith('transition_') && key.contains('_to_')) {
      // Use the ModeTransition.fromMetadata static method to parse
      final transition = ModeTransition.fromMetadata(key, value);
      if (transition != null) {
        _modeTransitionController.add(transition);
      }
    }
  }

  /// Clean up resources
  void dispose() {
    _modeTransitionController.close();
    _completedMetadataController.close();
  }
}
