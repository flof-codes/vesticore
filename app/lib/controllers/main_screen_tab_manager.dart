import 'package:flutter/material.dart';
import '../models/exercise.dart';
import '../services/ble_service.dart';
import '../services/device_command_service.dart';
import '../services/data_upload_service.dart';
import '../services/session_storage_service.dart';
import '../services/streaming/device_streams.dart';
import '../services/exercise_manager.dart';
import '../services/service_locator.dart';
import '../widgets/console/console_tab.dart';
import '../widgets/console/exercise_builder.dart';
import '../widgets/console/live_feedback_tab.dart';
import '../widgets/history/history_tab_widget.dart';
import '../widgets/exercise_library/exercise_library_tab.dart';
import 'main_screen_controller.dart';

// Export state classes for GlobalKey usage
export '../widgets/exercise_library/exercise_library_tab.dart' show ExerciseLibraryTabState;
export '../widgets/history/history_tab_widget.dart' show HistoryTabWidgetState;

/// Manages tab configuration and content for MainScreen
class MainScreenTabManager {
  static const int exerciseBuilderTabIndex = 1;
  static const int exerciseLibraryTabIndex = 2;
  static const int liveFeedbackTabIndex = 3;
  static const int historyTabIndex = 4;
  static const int totalTabCount = 5;

  /// Tabs that can be accessed without a device connection
  /// Exercise Library requires server connection (handled separately)
  static bool canAccessWithoutDeviceConnection(int tabIndex) {
    return tabIndex == exerciseBuilderTabIndex ||
        tabIndex == historyTabIndex ||
        tabIndex == exerciseLibraryTabIndex;
  }

  static List<Tab> getTabs({
    required bool isDeviceConnected,
    required bool isServerConnected,
  }) {
    return [
      // 0: Console
      Tab(
        icon: Icon(
          Icons.terminal,
          color: isDeviceConnected ? null : Colors.grey,
        ),
        text: 'Console',
      ),
      // 1: Exercise Builder
      const Tab(
        icon: Icon(Icons.fitness_center),
        text: 'Exercise Builder',
      ),
      // 2: Exercise Library
      Tab(
        icon: Icon(
          Icons.library_books,
          color: isServerConnected ? null : Colors.grey,
        ),
        text: 'Exercise Library',
      ),
      // 3: Live Feedback
      Tab(
        icon: Icon(
          Icons.settings_input_component,
          color: isDeviceConnected ? null : Colors.grey,
        ),
        text: 'Live Feedback',
      ),
      // 4: History
      const Tab(
        icon: Icon(Icons.history),
        text: 'History',
      ),
    ];
  }

  static Widget buildDisabledTabContent(
    String title,
    IconData icon,
    String description,
    VoidCallback onConnect,
  ) {
    return Center(
      child: Column(
        mainAxisAlignment: MainAxisAlignment.center,
        children: [
          Icon(icon, size: 64, color: Colors.grey[400]),
          const SizedBox(height: 16),
          Text(
            title,
            style: TextStyle(
              fontSize: 24,
              fontWeight: FontWeight.bold,
              color: Colors.grey[600],
            ),
          ),
          const SizedBox(height: 8),
          Text(
            description,
            textAlign: TextAlign.center,
            style: TextStyle(fontSize: 16, color: Colors.grey[500]),
          ),
          const SizedBox(height: 24),
          ElevatedButton.icon(
            onPressed: onConnect,
            icon: const Icon(Icons.bluetooth),
            label: const Text('Connect to Device'),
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

  static Widget buildTabContent({
    required int currentTabIndex,
    required bool isDeviceConnected,
    required bool isServerConnected,
    required MainScreenController controller,
    required BleService? bleService,
    required DeviceCommandService? commandService,
    required DeviceStreams? deviceStreams,
    required DataUploadService uploadService,
    required SessionStorageService sessionStorageService,
    required ScrollController scrollController,
    required TextEditingController commandController,
    required VoidCallback onSendCommand,
    required VoidCallback? onRunExercise,
    required Function(VoidCallback?) onRunExerciseChanged,
    required VoidCallback onShowConnectionDialog,
    required VoidCallback onConnectServer,
    required GlobalKey<LiveFeedbackTabState> liveFeedbackKey,
    required GlobalKey<ExerciseBuilderState> exerciseBuilderKey,
    required GlobalKey<ExerciseLibraryTabState> exerciseLibraryKey,
    required GlobalKey<HistoryTabWidgetState> historyTabKey,
    required void Function(Exercise) onEditExercise,
  }) {
    // Get ExerciseManager from service locator
    final exerciseManager = getIt<ExerciseManager>();
    return IndexedStack(
      index: currentTabIndex,
      children: [
        // 0: Console Tab
        isDeviceConnected && deviceStreams != null
            ? ConsoleTab(
                messages: controller.messages,
                scrollController: scrollController,
                isLiveTracking: deviceStreams.isExerciseActive,
                liveOrientationData: controller.liveOrientationData,
                messageToSessionMap: controller.messageToSessionMap,
                recordingSessions: controller.recordingSessions,
                sessionsInOrder: controller.sessionsInOrder,
                commandController: commandController,
                onSendCommand: onSendCommand,
                deviceStreams: deviceStreams,
                exerciseManager: exerciseManager,
                onShowFullscreen: () {
                  // Fullscreen disabled for now
                },
              )
            : buildDisabledTabContent(
                'Console',
                Icons.terminal,
                'Send commands and view device responses in real-time',
                onShowConnectionDialog,
              ),

        // 1: Exercise Builder Tab - Always available, but running exercises requires connection
        ExerciseBuilder(
          key: exerciseBuilderKey,
          deviceCommandService: commandService,
          deviceStreams: deviceStreams,
          onRunExerciseChanged: onRunExerciseChanged,
        ),

        // 2: Exercise Library Tab - Requires server connection
        ExerciseLibraryTab(
          key: exerciseLibraryKey,
          bleService: bleService ?? BleService(),
          deviceCommandService: commandService,
          deviceStreams: deviceStreams,
          exerciseManager: exerciseManager,
          isDeviceConnected: isDeviceConnected,
          isServerConnected: isServerConnected,
          onConnectServer: onConnectServer,
          onEditExercise: onEditExercise,
        ),

        // 3: Live Feedback Tab
        LiveFeedbackTab(
          key: liveFeedbackKey,
          deviceCommandService:
              commandService ??
              DeviceCommandService(bleService ?? BleService()),
          deviceStreams: deviceStreams,
          exerciseManager: exerciseManager,
          isConnected: isDeviceConnected,
        ),

        // 4: History Tab
        HistoryTabWidget(
          key: historyTabKey,
          sessionStorageService: sessionStorageService,
        ),
      ],
    );
  }
}
