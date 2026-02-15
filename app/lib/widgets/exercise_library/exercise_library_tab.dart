import 'dart:async';

import 'package:flutter/material.dart';

import '../../models/exercise.dart';
import '../../services/ble_service.dart';
import '../../services/device_command_service.dart';
import '../../services/exercise_service.dart';
import '../../services/streaming/device_streams.dart';
import '../../services/exercise_manager.dart';
import 'exercise_execution_screen.dart';
import 'exercise_list_item.dart';
import 'template_configuration_dialog.dart';

/// Tab widget displaying the exercise library.
///
/// Requires server connection to browse exercises.
/// Requires device connection to execute exercises.
class ExerciseLibraryTab extends StatefulWidget {
  final BleService bleService;
  final DeviceCommandService? deviceCommandService;
  final DeviceStreams? deviceStreams;
  final ExerciseManager? exerciseManager;
  final bool isDeviceConnected;
  final bool isServerConnected;
  final VoidCallback onConnectServer;

  /// Callback when user wants to edit an exercise.
  /// Parent should switch to ExerciseBuilder tab and load the exercise.
  final void Function(Exercise exercise)? onEditExercise;

  const ExerciseLibraryTab({
    super.key,
    required this.bleService,
    required this.deviceCommandService,
    required this.deviceStreams,
    required this.exerciseManager,
    required this.isDeviceConnected,
    required this.isServerConnected,
    required this.onConnectServer,
    this.onEditExercise,
  });

  @override
  State<ExerciseLibraryTab> createState() => ExerciseLibraryTabState();
}

class ExerciseLibraryTabState extends State<ExerciseLibraryTab> {
  final ExerciseService _exerciseService = ExerciseService();
  final TextEditingController _searchController = TextEditingController();
  Timer? _debounceTimer;
  String _searchQuery = '';
  List<Exercise>? _exercises;
  bool _isLoading = false;
  String? _errorMessage;

  @override
  void initState() {
    super.initState();
    if (widget.isServerConnected) {
      _loadExercises();
    }
  }

  @override
  void didUpdateWidget(ExerciseLibraryTab oldWidget) {
    super.didUpdateWidget(oldWidget);
    // Reload exercises when server connection is established
    if (!oldWidget.isServerConnected && widget.isServerConnected) {
      _loadExercises();
    }
  }

  @override
  void dispose() {
    _searchController.dispose();
    _debounceTimer?.cancel();
    super.dispose();
  }

  /// Public method to refresh the exercise list.
  /// Called when the Exercise Library tab becomes active.
  Future<void> refresh() async {
    if (widget.isServerConnected) {
      await _loadExercises();
    }
  }

  void _onSearchChanged(String query) {
    _debounceTimer?.cancel();
    _debounceTimer = Timer(const Duration(milliseconds: 300), () {
      if (_searchQuery != query) {
        setState(() => _searchQuery = query);
        _loadExercises();
      }
    });
  }

  void _clearSearch() {
    _searchController.clear();
    if (_searchQuery.isNotEmpty) {
      setState(() => _searchQuery = '');
      _loadExercises();
    }
  }

  Future<void> _loadExercises() async {
    setState(() {
      _isLoading = true;
      _errorMessage = null;
    });

    try {
      final exercises = await _exerciseService.listExercises(
        search: _searchQuery.isEmpty ? null : _searchQuery,
      );
      if (mounted) {
        setState(() {
          _exercises = exercises;
          _isLoading = false;
        });
      }
    } catch (e) {
      if (mounted) {
        setState(() {
          _errorMessage = 'Failed to load exercises: $e';
          _isLoading = false;
        });
      }
    }
  }

  Future<void> _onExerciseTap(Exercise exercise) async {
    // Check device connection first
    if (!widget.isDeviceConnected) {
      _showConnectDeviceDialog();
      return;
    }

    // For templates, show configuration dialog
    if (exercise.isTemplate) {
      final fieldValues = await TemplateConfigurationDialog.show(
        context,
        exercise,
      );

      // User cancelled
      if (fieldValues == null) return;

      // Resolve template with configured values
      try {
        final resolvedExercise = exercise.resolveTemplate(fieldValues);
        _executeExercise(resolvedExercise);
      } catch (e) {
        if (mounted) {
          ScaffoldMessenger.of(context).showSnackBar(
            SnackBar(
              content: Text('Failed to configure exercise: $e'),
              backgroundColor: Colors.red,
            ),
          );
        }
      }
      return;
    }

    // Execute resolved exercise directly
    _executeExercise(exercise);
  }

  void _showConnectDeviceDialog() {
    showDialog(
      context: context,
      builder: (context) => AlertDialog(
        title: const Text('Device Required'),
        content: const Text(
          'Please connect to a device to run this exercise.',
        ),
        actions: [
          TextButton(
            onPressed: () => Navigator.pop(context),
            child: const Text('OK'),
          ),
        ],
      ),
    );
  }

  void _executeExercise(Exercise exercise) {
    Navigator.push(
      context,
      MaterialPageRoute(
        builder: (_) => ExerciseExecutionScreen(
          exercise: exercise,
          deviceCommandService: widget.deviceCommandService!,
          exerciseManager: widget.exerciseManager!,
          deviceStreams: widget.deviceStreams!,
        ),
      ),
    );
  }

  void _onEditExercise(Exercise exercise) {
    widget.onEditExercise?.call(exercise);
  }

  Future<void> _onDeleteExercise(Exercise exercise) async {
    final confirmed = await showDialog<bool>(
      context: context,
      builder: (context) => AlertDialog(
        title: const Text('Delete Exercise'),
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
      if (mounted) {
        if (success) {
          _loadExercises();
          ScaffoldMessenger.of(context).showSnackBar(
            SnackBar(content: Text('Deleted "${exercise.name}"')),
          );
        } else {
          ScaffoldMessenger.of(context).showSnackBar(
            const SnackBar(
              content: Text('Failed to delete exercise'),
              backgroundColor: Colors.red,
            ),
          );
        }
      }
    }
  }

  @override
  Widget build(BuildContext context) {
    // Check server connection first - show disabled state if not connected
    if (!widget.isServerConnected) {
      return _buildDisabledContent();
    }

    // Always show search field + content area
    return Column(
      children: [
        _buildSearchField(),
        Expanded(child: _buildContent()),
      ],
    );
  }

  Widget _buildSearchField() {
    return Padding(
      padding: const EdgeInsets.fromLTRB(16, 16, 16, 8),
      child: TextField(
        controller: _searchController,
        onChanged: _onSearchChanged,
        decoration: InputDecoration(
          hintText: 'Search exercises...',
          prefixIcon: const Icon(Icons.search),
          suffixIcon: _searchQuery.isNotEmpty
              ? IconButton(
                  icon: const Icon(Icons.clear),
                  onPressed: _clearSearch,
                )
              : null,
          border: OutlineInputBorder(
            borderRadius: BorderRadius.circular(8),
          ),
          contentPadding: const EdgeInsets.symmetric(horizontal: 16),
        ),
      ),
    );
  }

  Widget _buildContent() {
    if (_isLoading) {
      return const Center(child: CircularProgressIndicator());
    }

    if (_errorMessage != null) {
      return _buildErrorContent();
    }

    if (_exercises == null || _exercises!.isEmpty) {
      return _buildEmptyContent();
    }

    return _buildExerciseList();
  }

  Widget _buildDisabledContent() {
    return Center(
      child: Column(
        mainAxisAlignment: MainAxisAlignment.center,
        children: [
          Icon(Icons.cloud_off, size: 64, color: Colors.grey[400]),
          const SizedBox(height: 16),
          Text(
            'Exercise Library',
            style: TextStyle(
              fontSize: 24,
              fontWeight: FontWeight.bold,
              color: Colors.grey[600],
            ),
          ),
          const SizedBox(height: 8),
          Text(
            'Connect to server to browse and run exercises',
            textAlign: TextAlign.center,
            style: TextStyle(fontSize: 16, color: Colors.grey[500]),
          ),
          const SizedBox(height: 24),
          ElevatedButton.icon(
            onPressed: widget.onConnectServer,
            icon: const Icon(Icons.cloud),
            label: const Text('Connect to Server'),
            style: ElevatedButton.styleFrom(
              backgroundColor: Colors.blue,
              foregroundColor: Colors.white,
              padding: const EdgeInsets.symmetric(horizontal: 24, vertical: 12),
            ),
          ),
        ],
      ),
    );
  }

  Widget _buildErrorContent() {
    return Center(
      child: Column(
        mainAxisAlignment: MainAxisAlignment.center,
        children: [
          Icon(Icons.error_outline, size: 64, color: Colors.red[400]),
          const SizedBox(height: 16),
          Text(
            'Failed to Load Exercises',
            style: TextStyle(
              fontSize: 24,
              fontWeight: FontWeight.bold,
              color: Colors.grey[600],
            ),
          ),
          const SizedBox(height: 8),
          Text(
            _errorMessage ?? 'Unknown error',
            textAlign: TextAlign.center,
            style: TextStyle(fontSize: 16, color: Colors.grey[500]),
          ),
          const SizedBox(height: 24),
          ElevatedButton.icon(
            onPressed: _loadExercises,
            icon: const Icon(Icons.refresh),
            label: const Text('Retry'),
            style: ElevatedButton.styleFrom(
              backgroundColor: Colors.blue,
              foregroundColor: Colors.white,
              padding: const EdgeInsets.symmetric(horizontal: 24, vertical: 12),
            ),
          ),
        ],
      ),
    );
  }

  Widget _buildEmptyContent() {
    final hasSearch = _searchQuery.isNotEmpty;

    return Center(
      child: Column(
        mainAxisAlignment: MainAxisAlignment.center,
        children: [
          Icon(
            hasSearch ? Icons.search_off : Icons.fitness_center,
            size: 64,
            color: Colors.grey[400],
          ),
          const SizedBox(height: 16),
          Text(
            hasSearch ? 'No Results' : 'No Exercises Yet',
            style: TextStyle(
              fontSize: 24,
              fontWeight: FontWeight.bold,
              color: Colors.grey[600],
            ),
          ),
          const SizedBox(height: 8),
          Text(
            hasSearch
                ? 'No exercises found for "$_searchQuery"'
                : 'Create your first exercise in the Exercise Builder',
            textAlign: TextAlign.center,
            style: TextStyle(fontSize: 16, color: Colors.grey[500]),
          ),
          const SizedBox(height: 24),
          ElevatedButton.icon(
            onPressed: hasSearch ? _clearSearch : _loadExercises,
            icon: Icon(hasSearch ? Icons.clear : Icons.refresh),
            label: Text(hasSearch ? 'Clear Search' : 'Refresh'),
            style: ElevatedButton.styleFrom(
              backgroundColor: Colors.blue,
              foregroundColor: Colors.white,
              padding: const EdgeInsets.symmetric(horizontal: 24, vertical: 12),
            ),
          ),
        ],
      ),
    );
  }

  Widget _buildExerciseList() {
    return RefreshIndicator(
      onRefresh: _loadExercises,
      child: ListView.builder(
        padding: const EdgeInsets.fromLTRB(16, 8, 16, 16),
        itemCount: _exercises!.length,
        itemBuilder: (context, index) {
          final exercise = _exercises![index];
          return ExerciseListItem(
            exercise: exercise,
            onTap: () => _onExerciseTap(exercise),
            onEdit: () => _onEditExercise(exercise),
            onDelete: () => _onDeleteExercise(exercise),
          );
        },
      ),
    );
  }
}
