import 'dart:convert';
import 'package:http/http.dart' as http;
import '../config/app_config.dart';
import '../models/session/core/session.dart';
import 'debug_service.dart';

/// Service for session storage operations (CRUD via REST API).
///
/// This service handles all HTTP persistence operations for sessions:
/// - Upload (POST)
/// - Query (GET)
/// - Delete (DELETE)
///
/// Note: Real-time streaming is handled separately by ExerciseManager/DeviceStreams.
class SessionStorageService {
  final String baseUrl;
  final http.Client _httpClient;

  SessionStorageService({
    String? baseUrl,
    http.Client? httpClient,
  })  : baseUrl = baseUrl ?? AppConfig.serverUrl,
        _httpClient = httpClient ?? http.Client();

  // ========================================
  // UPLOAD OPERATIONS
  // ========================================

  /// Upload a Session to the server.
  /// Returns the sessionId assigned by the server.
  Future<String> uploadSession(Session session) async {
    try {
      final url = Uri.parse('$baseUrl/api/sessions');

      final response = await _httpClient.post(
        url,
        headers: {'Content-Type': 'application/json'},
        body: jsonEncode(session.toJson()),
      );

      if (response.statusCode == 201) {
        final responseData = jsonDecode(response.body);
        if (responseData['success'] == true) {
          return responseData['session']['sessionId'] as String;
        } else {
          throw Exception(
            'Server returned success=false: ${responseData['error']}',
          );
        }
      } else {
        final errorData = jsonDecode(response.body);
        throw Exception(
          'Failed to upload session: ${errorData['error'] ?? 'Unknown error'}',
        );
      }
    } catch (e) {
      debugService.error('Failed to upload session', category: DebugService.session);
      debugService.error('Session ID: ${session.id}', category: DebugService.session);
      debugService.error('Exercise: ${session.exercise?.name ?? session.executedConfig.name}', category: DebugService.session);
      debugService.error('Upload error details: $e', category: DebugService.session);

      throw Exception('Error uploading session: $e');
    }
  }

  /// Upload multiple sessions and return their session IDs.
  /// This is useful for programs that have multiple sessions.
  Future<List<String>> uploadSessions(List<Session> sessions) async {
    final sessionIds = <String>[];

    for (final session in sessions) {
      try {
        final sessionId = await uploadSession(session);
        sessionIds.add(sessionId);
      } catch (e) {
        debugService.error('Batch upload - Failed to upload session ${session.id}: $e', category: DebugService.session);
        debugService.error('Failed session details - Exercise: ${session.exercise?.name ?? session.executedConfig.name}', category: DebugService.session);
        rethrow;
      }
    }

    return sessionIds;
  }

  // ========================================
  // QUERY OPERATIONS
  // ========================================

  /// Get list of all recorded sessions (exercises).
  Future<List<Map<String, dynamic>>> getAllSessions({
    int limit = 100,
    int offset = 0,
  }) async {
    try {
      final uri = Uri.parse('$baseUrl/api/sessions').replace(
        queryParameters: {
          'limit': limit.toString(),
          'offset': offset.toString(),
        },
      );

      final response = await _httpClient
          .get(uri, headers: {'Content-Type': 'application/json'})
          .timeout(const Duration(seconds: 10));

      if (response.statusCode == 200) {
        final data = jsonDecode(response.body);
        if (data['success'] == true) {
          return List<Map<String, dynamic>>.from(data['sessions'] ?? []);
        }
      }
      return [];
    } catch (e) {
      debugService.error('Error fetching all sessions: $e', category: DebugService.session);
      return [];
    }
  }

  /// Get complete session data by ID.
  Future<Session?> getCompleteSession(String sessionId) async {
    try {
      final response = await _httpClient
          .get(
            Uri.parse('$baseUrl/api/sessions/$sessionId'),
            headers: {'Content-Type': 'application/json'},
          )
          .timeout(const Duration(seconds: 30));

      if (response.statusCode == 200) {
        final data = jsonDecode(response.body);
        if (data['success'] == true && data['session'] != null) {
          return Session.fromJson(data['session'] as Map<String, dynamic>);
        }
      }
      return null;
    } catch (e) {
      debugService.error('Error fetching complete session: $e', category: DebugService.session);
      return null;
    }
  }

  // ========================================
  // DELETE OPERATIONS
  // ========================================

  /// Delete a session by ID.
  /// Returns true if deletion was successful.
  Future<bool> deleteSession(String sessionId) async {
    try {
      final response = await _httpClient
          .delete(
            Uri.parse('$baseUrl/api/sessions/$sessionId'),
            headers: {'Content-Type': 'application/json'},
          )
          .timeout(const Duration(seconds: 10));

      if (response.statusCode == 200 || response.statusCode == 204) {
        return true;
      } else {
        debugService.error('Failed to delete session: ${response.statusCode} ${response.body}', category: DebugService.session);
        return false;
      }
    } catch (e) {
      debugService.error('Error deleting session: $e', category: DebugService.session);
      return false;
    }
  }

  void dispose() {
    // Only dispose if we created the client
    // If it was provided externally, the provider is responsible
  }
}
