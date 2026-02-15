import 'package:flutter/material.dart';
import '../../services/session_storage_service.dart';
import 'all_exercises_history.dart';

class HistoryTabWidget extends StatefulWidget {
  final SessionStorageService sessionStorageService;

  const HistoryTabWidget({
    super.key,
    required this.sessionStorageService,
  });

  @override
  State<HistoryTabWidget> createState() => HistoryTabWidgetState();
}

class HistoryTabWidgetState extends State<HistoryTabWidget> {
  final GlobalKey<AllExercisesHistoryState> _allExercisesKey =
      GlobalKey<AllExercisesHistoryState>();

  /// Public method to refresh the All Exercises history.
  /// Called when the History tab becomes active.
  Future<void> refresh() async {
    await _allExercisesKey.currentState?.refresh();
  }

  @override
  Widget build(BuildContext context) {
    return AllExercisesHistory(
      key: _allExercisesKey,
      storageService: widget.sessionStorageService,
    );
  }
}
