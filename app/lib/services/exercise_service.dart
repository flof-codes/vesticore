import 'dart:convert';
import 'package:http/http.dart' as http;
import '../config/app_config.dart';
import '../models/exercise.dart';
import '../models/exercise_config.dart';
import '../models/enums/activity_type.dart';
import '../models/enums/visibility_mode.dart';
import 'debug_service.dart';

/// Service for managing exercises via the new /api/exercises endpoints.
///
/// This service works with the Exercise domain model which includes
/// versioning, visibility modes, and template support.
/// See docs/vision.md for architecture details.
class ExerciseService {
  String _serverUrl = AppConfig.serverUrl;
  final http.Client _httpClient;

  ExerciseService({http.Client? httpClient})
      : _httpClient = httpClient ?? http.Client();

  String get serverUrl => _serverUrl;

  void setServerUrl(String url) {
    _serverUrl = url.endsWith('/') ? url.substring(0, url.length - 1) : url;
  }

  /// Create a new exercise
  Future<Exercise?> createExercise(Exercise exercise) async {
    try {
      final response = await _httpClient
          .post(
            Uri.parse('$_serverUrl/api/exercises'),
            headers: {'Content-Type': 'application/json'},
            body: jsonEncode(exercise.toJson()),
          )
          .timeout(const Duration(seconds: 30));

      if (response.statusCode == 201) {
        final data = jsonDecode(response.body);
        return Exercise.fromJson(data['exercise']);
      } else {
        debugService.error('Create exercise failed with status ${response.statusCode}: ${response.body}', category: DebugService.exercise);
        return null;
      }
    } catch (e) {
      debugService.error('Create exercise error: $e', category: DebugService.exercise);
      return null;
    }
  }

  /// Get the latest version of an exercise by exerciseId
  Future<Exercise?> getExercise(int exerciseId) async {
    try {
      final response = await _httpClient
          .get(
            Uri.parse('$_serverUrl/api/exercises/$exerciseId'),
            headers: {'Content-Type': 'application/json'},
          )
          .timeout(const Duration(seconds: 10));

      if (response.statusCode == 200) {
        final data = jsonDecode(response.body);
        return Exercise.fromJson(data['exercise']);
      } else if (response.statusCode == 404) {
        return null;
      } else {
        debugService.error('Get exercise failed with status ${response.statusCode}: ${response.body}', category: DebugService.exercise);
        return null;
      }
    } catch (e) {
      debugService.error('Get exercise error: $e', category: DebugService.exercise);
      return null;
    }
  }

  /// Get a specific version of an exercise
  Future<Exercise?> getExerciseVersion(int exerciseId, int version) async {
    try {
      final response = await _httpClient
          .get(
            Uri.parse('$_serverUrl/api/exercises/$exerciseId/versions/$version'),
            headers: {'Content-Type': 'application/json'},
          )
          .timeout(const Duration(seconds: 10));

      if (response.statusCode == 200) {
        final data = jsonDecode(response.body);
        return Exercise.fromJson(data['exercise']);
      } else if (response.statusCode == 404) {
        return null;
      } else {
        debugService.error('Get exercise version failed with status ${response.statusCode}: ${response.body}', category: DebugService.exercise);
        return null;
      }
    } catch (e) {
      debugService.error('Get exercise version error: $e', category: DebugService.exercise);
      return null;
    }
  }

  /// Get all versions of an exercise
  Future<List<Exercise>?> getVersionHistory(int exerciseId) async {
    try {
      final response = await _httpClient
          .get(
            Uri.parse('$_serverUrl/api/exercises/$exerciseId/versions'),
            headers: {'Content-Type': 'application/json'},
          )
          .timeout(const Duration(seconds: 10));

      if (response.statusCode == 200) {
        final data = jsonDecode(response.body);
        final versions = data['versions'] as List;
        return versions.map((e) => Exercise.fromJson(e)).toList();
      } else if (response.statusCode == 404) {
        return null;
      } else {
        debugService.error('Get version history failed with status ${response.statusCode}: ${response.body}', category: DebugService.exercise);
        return null;
      }
    } catch (e) {
      debugService.error('Get version history error: $e', category: DebugService.exercise);
      return null;
    }
  }

  /// List exercises with filtering
  Future<List<Exercise>?> listExercises({
    ActivityType? activity,
    VisibilityMode? visibilityMode,
    String? createdBy,
    String? search,
    bool includeTemplates = true,
    int? limit,
    int? offset,
  }) async {
    try {
      var uri = Uri.parse('$_serverUrl/api/exercises');

      Map<String, String> queryParams = {};
      if (activity != null) queryParams['activity'] = activity.toJson();
      if (visibilityMode != null) {
        queryParams['visibilityMode'] = visibilityMode.toJson();
      }
      if (createdBy != null) queryParams['createdBy'] = createdBy;
      if (search != null) queryParams['search'] = search;
      if (!includeTemplates) queryParams['includeTemplates'] = 'false';
      if (limit != null) queryParams['limit'] = limit.toString();
      if (offset != null) queryParams['offset'] = offset.toString();

      if (queryParams.isNotEmpty) {
        uri = uri.replace(queryParameters: queryParams);
      }

      final response = await _httpClient
          .get(
            uri,
            headers: {'Content-Type': 'application/json'},
          )
          .timeout(const Duration(seconds: 10));

      if (response.statusCode == 200) {
        final data = jsonDecode(response.body);
        final exercises = data['exercises'] as List;
        return exercises.map((e) => Exercise.fromJson(e)).toList();
      } else {
        debugService.error('List exercises failed with status ${response.statusCode}: ${response.body}', category: DebugService.exercise);
        return null;
      }
    } catch (e) {
      debugService.error('List exercises error: $e', category: DebugService.exercise);
      return null;
    }
  }

  /// Update an exercise
  Future<Exercise?> updateExercise(int exerciseId, Exercise exercise) async {
    try {
      final response = await _httpClient
          .put(
            Uri.parse('$_serverUrl/api/exercises/$exerciseId'),
            headers: {'Content-Type': 'application/json'},
            body: jsonEncode(exercise.toJson()),
          )
          .timeout(const Duration(seconds: 30));

      if (response.statusCode == 200) {
        final data = jsonDecode(response.body);
        return Exercise.fromJson(data['exercise']);
      } else {
        debugService.error('Update exercise failed with status ${response.statusCode}: ${response.body}', category: DebugService.exercise);
        return null;
      }
    } catch (e) {
      debugService.error('Update exercise error: $e', category: DebugService.exercise);
      return null;
    }
  }

  /// Delete an exercise (all versions)
  Future<bool> deleteExercise(int exerciseId) async {
    try {
      final response = await _httpClient
          .delete(
            Uri.parse('$_serverUrl/api/exercises/$exerciseId'),
            headers: {'Content-Type': 'application/json'},
          )
          .timeout(const Duration(seconds: 10));

      if (response.statusCode == 200) {
        return true;
      } else {
        debugService.error('Delete exercise failed with status ${response.statusCode}: ${response.body}', category: DebugService.exercise);
        return false;
      }
    } catch (e) {
      debugService.error('Delete exercise error: $e', category: DebugService.exercise);
      return false;
    }
  }

  /// Update visibility settings
  Future<Exercise?> updateSharing(
    int exerciseId,
    VisibilityMode visibilityMode, {
    List<int>? sharedWithUserIds,
  }) async {
    try {
      final body = {
        'visibilityMode': visibilityMode.toJson(),
        if (sharedWithUserIds != null) 'sharedWithUserIds': sharedWithUserIds,
      };

      final response = await _httpClient
          .put(
            Uri.parse('$_serverUrl/api/exercises/$exerciseId/sharing'),
            headers: {'Content-Type': 'application/json'},
            body: jsonEncode(body),
          )
          .timeout(const Duration(seconds: 10));

      if (response.statusCode == 200) {
        final data = jsonDecode(response.body);
        return Exercise.fromJson(data['exercise']);
      } else {
        debugService.error('Update sharing failed with status ${response.statusCode}: ${response.body}', category: DebugService.exercise);
        return null;
      }
    } catch (e) {
      debugService.error('Update sharing error: $e', category: DebugService.exercise);
      return null;
    }
  }

  /// Fork an exercise (create copy with new exerciseId)
  Future<Exercise?> forkExercise(
    int exerciseId, {
    String? newName,
    String? newCreatedBy,
  }) async {
    try {
      final body = <String, dynamic>{};
      if (newName != null) body['newName'] = newName;
      if (newCreatedBy != null) body['newCreatedBy'] = newCreatedBy;

      final response = await _httpClient
          .post(
            Uri.parse('$_serverUrl/api/exercises/$exerciseId/fork'),
            headers: {'Content-Type': 'application/json'},
            body: jsonEncode(body),
          )
          .timeout(const Duration(seconds: 30));

      if (response.statusCode == 201) {
        final data = jsonDecode(response.body);
        return Exercise.fromJson(data['exercise']);
      } else {
        debugService.error('Fork exercise failed with status ${response.statusCode}: ${response.body}', category: DebugService.exercise);
        return null;
      }
    } catch (e) {
      debugService.error('Fork exercise error: $e', category: DebugService.exercise);
      return null;
    }
  }

  /// Create an Exercise from an ExerciseConfig
  Exercise createExerciseFromConfig(
    ExerciseConfig deviceConfig, {
    String? instructions,
    ActivityType activity = ActivityType.balance,
    VisibilityMode visibilityMode = VisibilityMode.private,
    String? createdBy,
  }) {
    final now = DateTime.now();
    return Exercise(
      exerciseId: 0, // Will be assigned by server
      version: 1,
      name: deviceConfig.name,
      description: deviceConfig.description,
      instructions: instructions,
      activity: activity,
      visibilityMode: visibilityMode,
      deviceConfig: deviceConfig,
      createdBy: createdBy,
      createdAt: now,
      updatedAt: now,
    );
  }

  /// Dispose resources
  void dispose() {
    _httpClient.close();
  }
}
