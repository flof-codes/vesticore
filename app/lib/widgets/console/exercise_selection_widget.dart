import 'package:flutter/material.dart';
import '../../services/exercise_service.dart';
import '../../models/exercise.dart';

enum ExerciseSortOption {
  mostRecent,
  nameAZ,
  createdDate,
}

/// Widget for selecting an exercise to load into the Exercise Builder.
class ExerciseSelectionWidget extends StatefulWidget {
  final ExerciseService? exerciseService;
  final Function(Exercise) onExerciseSelected;
  final VoidCallback onClose;

  const ExerciseSelectionWidget({
    super.key,
    this.exerciseService,
    required this.onExerciseSelected,
    required this.onClose,
  });

  @override
  State<ExerciseSelectionWidget> createState() => _ExerciseSelectionWidgetState();
}

class _ExerciseSelectionWidgetState extends State<ExerciseSelectionWidget> {
  List<Exercise> _allExercises = [];
  List<Exercise> _filteredExercises = [];
  bool _isLoading = true;
  bool _isGridView = false;
  String _searchQuery = '';
  ExerciseSortOption _sortOption = ExerciseSortOption.mostRecent;

  late final ExerciseService _exerciseService;

  @override
  void initState() {
    super.initState();
    _exerciseService = widget.exerciseService ?? ExerciseService();
    _loadExercises();
  }

  @override
  void dispose() {
    if (widget.exerciseService == null) {
      _exerciseService.dispose();
    }
    super.dispose();
  }

  Future<void> _loadExercises() async {
    setState(() => _isLoading = true);

    final exercises = await _exerciseService.listExercises();

    if (mounted) {
      setState(() {
        _allExercises = exercises ?? [];
        _filterAndSortExercises();
        _isLoading = false;
      });
    }
  }

  void _filterAndSortExercises() {
    // Filter by search query
    var filtered = _allExercises.where((exercise) {
      final name = exercise.name.toLowerCase();
      final description = exercise.description?.toLowerCase() ?? '';
      final query = _searchQuery.toLowerCase();
      return name.contains(query) || description.contains(query);
    }).toList();

    // Sort exercises
    switch (_sortOption) {
      case ExerciseSortOption.mostRecent:
        filtered.sort((a, b) => b.updatedAt.compareTo(a.updatedAt));
        break;
      case ExerciseSortOption.nameAZ:
        filtered.sort((a, b) => a.name.compareTo(b.name));
        break;
      case ExerciseSortOption.createdDate:
        filtered.sort((a, b) => b.createdAt.compareTo(a.createdAt));
        break;
    }

    _filteredExercises = filtered;
  }

  void _selectExercise(Exercise exercise) {
    widget.onExerciseSelected(exercise);
  }

  Future<void> _deleteExercise(Exercise exercise) async {
    final confirmed = await showDialog<bool>(
      context: context,
      builder: (context) => AlertDialog(
        title: const Text('Delete Exercise?'),
        content: Text('Are you sure you want to delete "${exercise.name}"?'),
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

    if (confirmed == true) {
      final success = await _exerciseService.deleteExercise(exercise.exerciseId);

      if (success) {
        _loadExercises();
        if (mounted) {
          ScaffoldMessenger.of(context).showSnackBar(
            const SnackBar(content: Text('Exercise deleted')),
          );
        }
      } else {
        if (mounted) {
          ScaffoldMessenger.of(context).showSnackBar(
            const SnackBar(content: Text('Failed to delete exercise')),
          );
        }
      }
    }
  }

  String _formatDuration(int milliseconds) {
    if (milliseconds <= 0) return '0s';
    final seconds = milliseconds ~/ 1000;
    if (seconds < 60) return '${seconds}s';
    final minutes = seconds ~/ 60;
    final remainingSeconds = seconds % 60;
    if (remainingSeconds == 0) return '${minutes}m';
    return '${minutes}m ${remainingSeconds}s';
  }

  @override
  Widget build(BuildContext context) {
    return Scaffold(
      appBar: AppBar(
        title: const Text('Load Exercise'),
        leading: IconButton(
          icon: const Icon(Icons.close),
          onPressed: widget.onClose,
        ),
        actions: [
          IconButton(
            icon: Icon(_isGridView ? Icons.list : Icons.grid_view),
            onPressed: () => setState(() => _isGridView = !_isGridView),
          ),
          PopupMenuButton<ExerciseSortOption>(
            icon: const Icon(Icons.sort),
            onSelected: (option) {
              setState(() {
                _sortOption = option;
                _filterAndSortExercises();
              });
            },
            itemBuilder: (context) => [
              const PopupMenuItem(
                value: ExerciseSortOption.mostRecent,
                child: Text('Most Recent'),
              ),
              const PopupMenuItem(
                value: ExerciseSortOption.nameAZ,
                child: Text('Name (A-Z)'),
              ),
              const PopupMenuItem(
                value: ExerciseSortOption.createdDate,
                child: Text('Created Date'),
              ),
            ],
          ),
        ],
      ),
      body: Column(
        children: [
          // Search bar
          Padding(
            padding: const EdgeInsets.all(8.0),
            child: TextField(
              decoration: const InputDecoration(
                hintText: 'Search exercises...',
                prefixIcon: Icon(Icons.search),
                border: OutlineInputBorder(),
              ),
              onChanged: (value) {
                setState(() {
                  _searchQuery = value;
                  _filterAndSortExercises();
                });
              },
            ),
          ),

          // Content
          Expanded(
            child: _buildContent(),
          ),
        ],
      ),
    );
  }

  Widget _buildContent() {
    if (_isLoading) {
      return const Center(
        child: Column(
          mainAxisAlignment: MainAxisAlignment.center,
          children: [
            CircularProgressIndicator(),
            SizedBox(height: 16),
            Text('Loading exercises...'),
          ],
        ),
      );
    }

    if (_filteredExercises.isEmpty) {
      return Center(
        child: Column(
          mainAxisAlignment: MainAxisAlignment.center,
          children: [
            const Icon(Icons.folder_open, size: 64, color: Colors.grey),
            const SizedBox(height: 16),
            Text(
              _searchQuery.isNotEmpty
                  ? 'No exercises match your search'
                  : 'No exercises available',
              style: Theme.of(context).textTheme.titleMedium,
            ),
            const SizedBox(height: 8),
            const Text(
              'Create your first exercise by configuring segments and tapping "Save Exercise"',
              textAlign: TextAlign.center,
              style: TextStyle(color: Colors.grey),
            ),
          ],
        ),
      );
    }

    return RefreshIndicator(
      onRefresh: _loadExercises,
      child: _isGridView ? _buildGridView() : _buildListView(),
    );
  }

  Widget _buildListView() {
    return ListView.builder(
      itemCount: _filteredExercises.length,
      itemBuilder: (context, index) {
        final exercise = _filteredExercises[index];
        final segmentCount = exercise.deviceConfig.segments.length;
        final totalDuration = exercise.deviceConfig.getMaxDuration();

        return ListTile(
          leading: Icon(
            Icons.fitness_center,
            color: exercise.displayColor != null
                ? _parseColor(exercise.displayColor!)
                : Colors.blue,
          ),
          title: Text(exercise.name),
          subtitle: Column(
            crossAxisAlignment: CrossAxisAlignment.start,
            children: [
              if (exercise.description != null && exercise.description!.isNotEmpty)
                Text(
                  exercise.description!,
                  maxLines: 1,
                  overflow: TextOverflow.ellipsis,
                ),
              Row(
                children: [
                  Text(
                    '$segmentCount segments',
                    style: Theme.of(context).textTheme.bodySmall,
                  ),
                  const SizedBox(width: 8),
                  Text(
                    _formatDuration(totalDuration),
                    style: Theme.of(context).textTheme.bodySmall,
                  ),
                  const SizedBox(width: 8),
                  Container(
                    padding: const EdgeInsets.symmetric(horizontal: 6, vertical: 2),
                    decoration: BoxDecoration(
                      color: Colors.grey[200],
                      borderRadius: BorderRadius.circular(4),
                    ),
                    child: Text(
                      exercise.activity.displayName,
                      style: TextStyle(fontSize: 10, color: Colors.grey[700]),
                    ),
                  ),
                ],
              ),
            ],
          ),
          trailing: const Icon(Icons.chevron_right),
          onTap: () => _selectExercise(exercise),
          onLongPress: () => _showExerciseMenu(exercise),
        );
      },
    );
  }

  Widget _buildGridView() {
    return GridView.builder(
      padding: const EdgeInsets.all(8),
      gridDelegate: const SliverGridDelegateWithFixedCrossAxisCount(
        crossAxisCount: 2,
        childAspectRatio: 1.5,
        crossAxisSpacing: 8,
        mainAxisSpacing: 8,
      ),
      itemCount: _filteredExercises.length,
      itemBuilder: (context, index) {
        final exercise = _filteredExercises[index];
        final totalDuration = exercise.deviceConfig.getMaxDuration();

        return Card(
          child: InkWell(
            onTap: () => _selectExercise(exercise),
            onLongPress: () => _showExerciseMenu(exercise),
            child: Padding(
              padding: const EdgeInsets.all(12),
              child: Column(
                crossAxisAlignment: CrossAxisAlignment.start,
                children: [
                  Row(
                    children: [
                      Icon(
                        Icons.fitness_center,
                        size: 16,
                        color: exercise.displayColor != null
                            ? _parseColor(exercise.displayColor!)
                            : Colors.blue,
                      ),
                      const SizedBox(width: 4),
                      Expanded(
                        child: Text(
                          exercise.name,
                          style: Theme.of(context).textTheme.titleMedium,
                          maxLines: 1,
                          overflow: TextOverflow.ellipsis,
                        ),
                      ),
                    ],
                  ),
                  const SizedBox(height: 4),
                  if (exercise.description != null && exercise.description!.isNotEmpty)
                    Text(
                      exercise.description!,
                      style: Theme.of(context).textTheme.bodySmall,
                      maxLines: 2,
                      overflow: TextOverflow.ellipsis,
                    ),
                  const Spacer(),
                  Row(
                    children: [
                      Icon(Icons.timer, size: 16, color: Colors.grey[600]),
                      const SizedBox(width: 4),
                      Text(
                        _formatDuration(totalDuration),
                        style: Theme.of(context).textTheme.bodySmall,
                      ),
                    ],
                  ),
                ],
              ),
            ),
          ),
        );
      },
    );
  }

  void _showExerciseMenu(Exercise exercise) {
    showModalBottomSheet(
      context: context,
      builder: (context) => Column(
        mainAxisSize: MainAxisSize.min,
        children: [
          ListTile(
            leading: const Icon(Icons.play_arrow),
            title: const Text('Load Exercise'),
            onTap: () {
              Navigator.pop(context);
              _selectExercise(exercise);
            },
          ),
          ListTile(
            leading: const Icon(Icons.delete, color: Colors.red),
            title: const Text('Delete', style: TextStyle(color: Colors.red)),
            onTap: () {
              Navigator.pop(context);
              _deleteExercise(exercise);
            },
          ),
        ],
      ),
    );
  }

  Color? _parseColor(String colorString) {
    try {
      final hex = colorString.startsWith('#')
          ? colorString.substring(1)
          : colorString;
      final colorValue = int.parse(
        hex.length == 6 ? 'FF$hex' : hex,
        radix: 16,
      );
      return Color(colorValue);
    } catch (e) {
      return null;
    }
  }
}
