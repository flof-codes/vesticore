import 'package:flutter/material.dart';
import '../../screens/analysis_screen.dart';
import '../../services/session_storage_service.dart';
import '../../services/debug_service.dart';

class AllExercisesHistory extends StatefulWidget {
  final SessionStorageService storageService;

  const AllExercisesHistory({
    super.key,
    required this.storageService,
  });

  @override
  State<AllExercisesHistory> createState() => AllExercisesHistoryState();
}

class AllExercisesHistoryState extends State<AllExercisesHistory> {
  List<_SessionListItem> _sessions = [];
  bool _isLoading = false;
  bool _isLoadingSession = false;
  String _searchQuery = '';

  @override
  void initState() {
    super.initState();
    _loadSessions();
  }

  /// Public method to refresh the sessions list.
  /// Called when the History tab becomes active.
  Future<void> refresh() => _loadSessions();

  Future<void> _loadSessions() async {
    setState(() {
      _isLoading = true;
    });

    try {
      final sessionsData = await widget.storageService.getAllSessions();
      final sessions =
          sessionsData.map((data) => _SessionListItem.fromJson(data)).toList();

      setState(() {
        _sessions = sessions;
        _isLoading = false;
      });
    } catch (e) {
      debugService.error('Error loading sessions: $e', category: DebugService.session);
      setState(() {
        _isLoading = false;
      });
    }
  }

  List<_SessionListItem> get _filteredSessions {
    if (_searchQuery.isEmpty) return _sessions;

    final query = _searchQuery.toLowerCase();
    return _sessions.where((session) {
      return session.sessionId.toLowerCase().contains(query) ||
          session.exerciseName.toLowerCase().contains(query) ||
          (session.participantId?.toLowerCase().contains(query) ?? false);
    }).toList();
  }

  Future<void> _openAnalysis(_SessionListItem session) async {
    if (_isLoadingSession) return;

    setState(() => _isLoadingSession = true);

    try {
      final completeSession =
          await widget.storageService.getCompleteSession(session.sessionId);

      if (completeSession != null && mounted) {
        Navigator.push(
          context,
          MaterialPageRoute(
            builder: (_) => AnalysisScreen(session: completeSession),
          ),
        );
      } else if (mounted) {
        ScaffoldMessenger.of(context).showSnackBar(
          const SnackBar(content: Text('Failed to load session data')),
        );
      }
    } catch (e) {
      if (mounted) {
        ScaffoldMessenger.of(context).showSnackBar(
          SnackBar(content: Text('Error: $e')),
        );
      }
    } finally {
      if (mounted) {
        setState(() => _isLoadingSession = false);
      }
    }
  }

  Future<void> _deleteSession(_SessionListItem session) async {
    final confirmed = await showDialog<bool>(
      context: context,
      builder: (context) => AlertDialog(
        title: const Text('Delete Exercise Run'),
        content: const Text(
          'Are you sure you want to delete this exercise run? This cannot be undone.',
        ),
        actions: [
          TextButton(
            onPressed: () => Navigator.pop(context, false),
            child: const Text('Cancel'),
          ),
          TextButton(
            onPressed: () => Navigator.pop(context, true),
            style: TextButton.styleFrom(foregroundColor: Colors.red),
            child: const Text('Delete'),
          ),
        ],
      ),
    );

    if (confirmed != true || !mounted) return;

    try {
      final success =
          await widget.storageService.deleteSession(session.sessionId);

      if (mounted) {
        if (success) {
          ScaffoldMessenger.of(context).showSnackBar(
            const SnackBar(content: Text('Exercise run deleted')),
          );
          _loadSessions();
        } else {
          ScaffoldMessenger.of(context).showSnackBar(
            const SnackBar(
              content: Text('Failed to delete exercise run'),
              backgroundColor: Colors.red,
            ),
          );
        }
      }
    } catch (e) {
      if (mounted) {
        ScaffoldMessenger.of(context).showSnackBar(
          SnackBar(
            content: Text('Error: $e'),
            backgroundColor: Colors.red,
          ),
        );
      }
    }
  }

  @override
  Widget build(BuildContext context) {
    return Column(
      children: [
        Padding(
          padding: const EdgeInsets.all(16.0),
          child: Row(
            children: [
              Expanded(
                child: TextField(
                  decoration: const InputDecoration(
                    hintText: 'Search exercises...',
                    prefixIcon: Icon(Icons.search),
                    border: OutlineInputBorder(),
                    isDense: true,
                  ),
                  onChanged: (value) {
                    setState(() {
                      _searchQuery = value;
                    });
                  },
                ),
              ),
              const SizedBox(width: 12),
              IconButton(
                onPressed: _loadSessions,
                icon: const Icon(Icons.refresh),
                tooltip: 'Refresh',
              ),
            ],
          ),
        ),
        if (_isLoading)
          const Expanded(
            child: Center(child: CircularProgressIndicator()),
          )
        else if (_filteredSessions.isEmpty)
          Expanded(
            child: Center(
              child: Column(
                mainAxisAlignment: MainAxisAlignment.center,
                children: [
                  const Icon(Icons.history, size: 64, color: Colors.grey),
                  const SizedBox(height: 16),
                  Text(
                    _searchQuery.isEmpty
                        ? 'No exercises found'
                        : 'No exercises match your search',
                    style: const TextStyle(fontSize: 16, color: Colors.grey),
                  ),
                  if (_searchQuery.isEmpty) ...[
                    const SizedBox(height: 8),
                    const Text(
                      'Exercises will appear here after completing sessions',
                      style: TextStyle(color: Colors.grey),
                    ),
                  ],
                ],
              ),
            ),
          )
        else
          Expanded(
            child: RefreshIndicator(
              onRefresh: _loadSessions,
              child: ListView.builder(
                itemCount: _filteredSessions.length,
                itemBuilder: (context, index) {
                final session = _filteredSessions[index];
                return Card(
                  margin:
                      const EdgeInsets.symmetric(horizontal: 16, vertical: 4),
                  child: ListTile(
                    onTap: _isLoadingSession
                        ? null
                        : () => _openAnalysis(session),
                    leading: CircleAvatar(
                      backgroundColor: Colors.blue.shade100,
                      child: Icon(
                        Icons.fitness_center,
                        color: Colors.blue.shade700,
                      ),
                    ),
                    title: Text(
                      session.exerciseName,
                      style: const TextStyle(fontWeight: FontWeight.bold),
                    ),
                    subtitle: Text(
                      '${session.participantId ?? 'Unknown'} | ${session.formattedDate}\n'
                      'Session: ${session.sessionId.substring(0, 8)}...',
                    ),
                    isThreeLine: true,
                    trailing: Row(
                      mainAxisSize: MainAxisSize.min,
                      children: [
                        if (session.formattedDuration.isNotEmpty)
                          Text(
                            session.formattedDuration,
                            style: TextStyle(
                              color: Colors.grey.shade600,
                              fontSize: 12,
                            ),
                          ),
                        PopupMenuButton<String>(
                          icon: const Icon(Icons.more_vert),
                          onSelected: (value) {
                            if (value == 'delete') {
                              _deleteSession(session);
                            }
                          },
                          itemBuilder: (context) => [
                            const PopupMenuItem(
                              value: 'delete',
                              child: Row(
                                children: [
                                  Icon(Icons.delete, color: Colors.red),
                                  SizedBox(width: 8),
                                  Text(
                                    'Delete',
                                    style: TextStyle(color: Colors.red),
                                  ),
                                ],
                              ),
                            ),
                          ],
                        ),
                      ],
                    ),
                  ),
                );
              },
              ),
            ),
          ),
      ],
    );
  }
}

class _SessionListItem {
  final String id;
  final String sessionId;
  final String exerciseName;
  final String? participantId;
  final DateTime createdAt;
  final int? durationMs;

  _SessionListItem({
    required this.id,
    required this.sessionId,
    required this.exerciseName,
    this.participantId,
    required this.createdAt,
    this.durationMs,
  });

  factory _SessionListItem.fromJson(Map<String, dynamic> json) {
    // New format: exercise object with name field
    final exercise = json['exercise'] as Map<String, dynamic>?;
    // Legacy format: exerciseMetadata with exerciseName
    final exerciseMetadata = json['exerciseMetadata'] as Map<String, dynamic>?;
    final deviceMetadata = json['deviceMetadata'] as Map<String, dynamic>?;

    // Try new format first, then fall back to legacy
    String exerciseName = 'Unknown Exercise';
    if (exercise != null) {
      exerciseName = exercise['name'] as String? ?? 'Unknown Exercise';
    } else if (exerciseMetadata != null) {
      exerciseName = exerciseMetadata['exerciseName'] as String? ??
          exerciseMetadata['name'] as String? ??
          'Unknown Exercise';
    }

    String? participantId;
    if (exerciseMetadata != null) {
      participantId = exerciseMetadata['participantId'] as String?;
    }

    // New format: actualDurationMs at root level
    // Legacy format: in deviceMetadata
    int? durationMs = json['actualDurationMs'] as int?;
    if (durationMs == null && deviceMetadata != null) {
      durationMs = deviceMetadata['actualDurationMs'] as int?;
    }

    // New format: createdAt or recordingStartTime at root
    DateTime createdAt;
    if (json['createdAt'] != null) {
      createdAt = DateTime.parse(json['createdAt'] as String);
    } else if (json['recordingStartTime'] != null) {
      createdAt = DateTime.parse(json['recordingStartTime'] as String);
    } else {
      createdAt = DateTime.now();
    }

    return _SessionListItem(
      id: json['id'] as String,
      sessionId: json['sessionId'] as String,
      exerciseName: exerciseName,
      participantId: participantId,
      createdAt: createdAt,
      durationMs: durationMs,
    );
  }

  String get formattedDate {
    return '${createdAt.year}-${createdAt.month.toString().padLeft(2, '0')}-${createdAt.day.toString().padLeft(2, '0')} '
        '${createdAt.hour.toString().padLeft(2, '0')}:${createdAt.minute.toString().padLeft(2, '0')}';
  }

  String get formattedDuration {
    if (durationMs == null) return '';
    final seconds = durationMs! ~/ 1000;
    final minutes = seconds ~/ 60;
    final remainingSeconds = seconds % 60;
    if (minutes > 0) {
      return '${minutes}m ${remainingSeconds}s';
    }
    return '${remainingSeconds}s';
  }
}
