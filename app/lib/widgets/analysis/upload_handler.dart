import 'package:app/models/session/core/session.dart';
import 'package:flutter/material.dart';
import '../../services/session_storage_service.dart';

class AnalysisUploadHandler {
  final SessionStorageService _storageService = SessionStorageService();

  /// Uploads a recording session with metadata
  Future<void> uploadRecording({
    required BuildContext context,
    required Session session,
    required String personName,
    required List<MapEntry<String, String>> metadataEntries,
  }) async {
    try {
      // Upload the session directly using the SessionStorageService
      final sessionId = await _storageService.uploadSession(session);

      // Store additional metadata separately if needed
      // For now, we'll just store them in debug mode
      if (metadataEntries.isNotEmpty) {
        // In a production app, you might want to store these in a separate
        // metadata table or include them in the session metadata
        // For debugging purposes, we can use debugPrint
        assert(() {
          debugPrint('Additional metadata for session $sessionId:');
          for (final entry in metadataEntries) {
            if (entry.key.isNotEmpty && entry.value.isNotEmpty) {
              debugPrint('  ${entry.key}: ${entry.value}');
            }
          }
          return true;
        }());
      }

      if (context.mounted) {
        _showResult(context, sessionId);
      }
    } catch (e) {
      if (context.mounted) {
        _showError(context, 'Upload failed: $e');
      }
    }
  }

  /// Shows success result to the user
  void _showResult(BuildContext context, String sessionId) {
    ScaffoldMessenger.of(context).showSnackBar(
      SnackBar(
        content: Text('Recording saved successfully! Session ID: $sessionId'),
        backgroundColor: Colors.green,
        duration: const Duration(seconds: 3),
      ),
    );
  }

  /// Shows an error message to the user
  void _showError(BuildContext context, String error) {
    ScaffoldMessenger.of(context).showSnackBar(
      SnackBar(
        content: Text(error),
        backgroundColor: Colors.red,
        duration: const Duration(seconds: 5),
      ),
    );
  }
}
