import 'package:app/models/session/core/session.dart';
import 'package:flutter/material.dart';

typedef SessionNavigationCallback = void Function(int index);

class SessionNavigator extends StatelessWidget implements PreferredSizeWidget {
  final List<Session>? allSessions;
  final int currentIndex;
  final String exerciseName;
  final SessionNavigationCallback onSessionChanged;
  final VoidCallback onSave;

  const SessionNavigator({
    super.key,
    required this.allSessions,
    required this.currentIndex,
    required this.exerciseName,
    required this.onSessionChanged,
    required this.onSave,
  });

  @override
  Widget build(BuildContext context) {
    return AppBar(
      title: allSessions != null && allSessions!.length > 1
          ? Text('$exerciseName (${currentIndex + 1}/${allSessions!.length})')
          : Text(exerciseName),
      backgroundColor: Colors.indigo,
      actions: [
        IconButton(
          onPressed: onSave,
          icon: const Icon(Icons.save),
          tooltip: 'Save Recording',
        ),
        if (allSessions != null && allSessions!.length > 1) ...[
          IconButton(
            onPressed: currentIndex > 0
                ? () => onSessionChanged(currentIndex - 1)
                : null,
            icon: const Icon(Icons.chevron_left),
            tooltip: 'Previous Recording',
          ),
          IconButton(
            onPressed: currentIndex < allSessions!.length - 1
                ? () => onSessionChanged(currentIndex + 1)
                : null,
            icon: const Icon(Icons.chevron_right),
            tooltip: 'Next Recording',
          ),
        ],
      ],
    );
  }

  @override
  Size get preferredSize => const Size.fromHeight(kToolbarHeight);
}
