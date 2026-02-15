import 'package:flutter/material.dart';
import 'dart:async';
import '../models/exercise.dart';
import '../services/ble_service.dart';
import '../services/device_command_service.dart';
import '../services/streaming/device_streams.dart';
import '../services/exercise_manager.dart';
import '../services/service_locator.dart';
import '../services/data_upload_service.dart';
import '../services/session_storage_service.dart';
import '../services/debug_service.dart';
import '../controllers/main_screen_controller.dart';
import '../controllers/main_screen_tab_manager.dart';
import '../widgets/main_screen_dialogs.dart';
import '../widgets/connection/connection_widget.dart';
import '../widgets/console/exercise_builder.dart';
import '../widgets/console/live_feedback_tab.dart';
import '../widgets/fullscreen_live_tracking_manager.dart';
import '../widgets/volume_control.dart';
import '../screens/analysis_screen.dart';

class MainScreen extends StatefulWidget {
  const MainScreen({super.key});

  @override
  State<MainScreen> createState() => _MainScreenState();
}

class _MainScreenState extends State<MainScreen> with TickerProviderStateMixin {
  // Controllers
  late MainScreenController _controller;
  late TabController _tabController;
  final ScrollController _scrollController = ScrollController();
  final TextEditingController _commandController = TextEditingController();

  // Services - obtained from service locator
  final BleService _bleService = getIt<BleService>();
  final DeviceCommandService _commandService = getIt<DeviceCommandService>();
  final ExerciseManager _exerciseManager = getIt<ExerciseManager>();
  late final DeviceStreams _deviceStreams;
  final DataUploadService _uploadService = DataUploadService();
  final SessionStorageService _sessionStorageService = SessionStorageService();

  // Tab state
  int _currentTabIndex = MainScreenTabManager.historyTabIndex;

  // Live feedback tab reference
  final GlobalKey<LiveFeedbackTabState> _liveFeedbackKey =
      GlobalKey<LiveFeedbackTabState>();

  // Exercise builder reference for edit functionality
  final GlobalKey<ExerciseBuilderState> _exerciseBuilderKey =
      GlobalKey<ExerciseBuilderState>();

  // Exercise library reference for refresh on tab switch
  final GlobalKey<ExerciseLibraryTabState> _exerciseLibraryKey =
      GlobalKey<ExerciseLibraryTabState>();

  // History tab reference for refresh on tab switch
  final GlobalKey<HistoryTabWidgetState> _historyTabKey =
      GlobalKey<HistoryTabWidgetState>();

  // Exercise builder callback
  VoidCallback? _runExerciseCallback;

  // Server connection state
  bool _isServerConnected = false;

  // Timer for programs
  Timer? _programTimer;

  @override
  void initState() {
    super.initState();

    // Services are obtained from service locator (initialized in main.dart)
    _deviceStreams = _bleService.deviceStreams;

    // Debug output disabled in debug_service.dart
    _controller = MainScreenController(
      bleService: _bleService,
      commandService: _commandService,
      exerciseManager: _exerciseManager,
      onStateChanged: () {
        if (mounted) setState(() {});
      },
    );
    _setupTabController();
    _checkServerConnection();
  }

  Future<void> _checkServerConnection() async {
    final connected = await _uploadService.testConnection();
    if (mounted) {
      setState(() {
        _isServerConnected = connected;
      });
    }
  }

  void _setupTabController() {
    _tabController = TabController(
      length: MainScreenTabManager.totalTabCount,
      vsync: this,
      initialIndex: MainScreenTabManager.historyTabIndex,
    );

    _tabController.addListener(() {
      // Prevent switching to device-dependent tabs when disconnected
      if (!_controller.isConnected &&
          !MainScreenTabManager.canAccessWithoutDeviceConnection(_tabController.index)) {
        WidgetsBinding.instance.addPostFrameCallback((_) {
          if (mounted) {
            ScaffoldMessenger.of(context).showSnackBar(
              const SnackBar(
                content: Text('Connect to device to access this feature'),
                duration: Duration(seconds: 2),
              ),
            );
            // Switch back to History tab
            _tabController.animateTo(MainScreenTabManager.historyTabIndex);
          }
        });
        return;
      }

      setState(() {
        _currentTabIndex = _tabController.index;
      });

      // Refresh Exercise Library when tab becomes active
      if (_currentTabIndex == MainScreenTabManager.exerciseLibraryTabIndex) {
        _exerciseLibraryKey.currentState?.refresh();
      }

      // Refresh History when tab becomes active
      if (_currentTabIndex == MainScreenTabManager.historyTabIndex) {
        _historyTabKey.currentState?.refresh();
      }

      // Notify LiveFeedbackTab of exercise events
      if (_currentTabIndex == MainScreenTabManager.liveFeedbackTabIndex) {
        bool wasExerciseActive = false;
        _bleService.deviceStreams.exerciseStateStream.listen((state) {
          final isNowActive = state.isActive;

          // Detect exercise start (transition from inactive to active)
          if (isNowActive && !wasExerciseActive) {
            wasExerciseActive = true;
            final liveFeedbackKey = _liveFeedbackKey.currentState;
            if (liveFeedbackKey != null && !liveFeedbackKey.isSessionActive) {
              liveFeedbackKey.onExerciseStartedByDevice();
            }
          } else if (!isNowActive && wasExerciseActive) {
            // Detect exercise end (transition from active to inactive)
            wasExerciseActive = false;
            final liveFeedbackKey = _liveFeedbackKey.currentState;
            if (liveFeedbackKey != null && liveFeedbackKey.isSessionActive) {
              liveFeedbackKey.onExerciseEndedByDevice();
            }
          }
        });
      }
    });
  }

  @override
  void dispose() {
    _programTimer?.cancel();
    _tabController.dispose();
    _scrollController.dispose();
    _commandController.dispose();
    _controller.dispose();
    super.dispose();
  }

  void _sendRawCommand() {
    final commandText = _commandController.text.trim();
    if (commandText.isNotEmpty) {
      _controller.sendRawCommand(commandText);
      _commandController.clear();
    }
  }

  void _navigateToAnalysis() {
    if (_controller.lastRecordedSession != null) {
      final sessionIndex = _controller.sessionsInOrder.indexOf(
        _controller.lastRecordedSession!,
      );
      Navigator.push(
        context,
        MaterialPageRoute(
          builder: (context) => AnalysisScreen(
            session: _controller.lastRecordedSession!,
            allSessions: _controller.sessionsInOrder,
            currentSessionIndex: sessionIndex >= 0 ? sessionIndex : 0,
          ),
        ),
      );
    } else {
      ScaffoldMessenger.of(context).showSnackBar(
        const SnackBar(
          content: Text(
            'No recorded session available. Please complete an exercise first.',
          ),
          duration: Duration(seconds: 3),
          backgroundColor: Colors.orange,
        ),
      );
    }
  }

  void _showConnectionDialog() {
    showDialog(
      context: context,
      barrierDismissible: true,
      builder: (context) => Dialog(
        child: ConstrainedBox(
          constraints: const BoxConstraints(maxWidth: 500, maxHeight: 600),
          child: ConnectionWidget(
            onConnectionSuccess: _onConnectionSuccess,
            bleService: _bleService,
            onCancel: () => Navigator.of(context).pop(),
          ),
        ),
      ),
    );
  }

  void _onConnectionSuccess(BleService bleService) {
    Navigator.of(context).pop();

    // BleService was already initialized at startup
    // Just update the controller with the connected state
    _controller.updateConnectionState(true);

    _controller.addMessage('[SYSTEM] Successfully connected to device');

    // Handle live feedback tab updates
    if (_currentTabIndex == MainScreenTabManager.liveFeedbackTabIndex && _controller.lastRecordedSession != null) {
      _liveFeedbackKey.currentState?.onSessionCompleted(
        _controller.lastRecordedSession!,
      );
    }
  }

  void _setRunExerciseCallback(VoidCallback? callback) {
    debugService.info(
      'MainScreen: _setRunExerciseCallback called - callback is ${callback != null ? "SET" : "NULL"}',
      category: DebugService.exercise,
    );

    // Defer setState to avoid calling it during build
    if (mounted) {
      WidgetsBinding.instance.addPostFrameCallback((_) {
        if (mounted) {
          setState(() {
            _runExerciseCallback = callback;
          });
        }
      });
    }
  }

  void _onEditExerciseFromLibrary(Exercise exercise) {
    // Switch to ExerciseBuilder tab
    _tabController.animateTo(MainScreenTabManager.exerciseBuilderTabIndex);

    // Load exercise into builder (after tab switch completes)
    WidgetsBinding.instance.addPostFrameCallback((_) {
      _exerciseBuilderKey.currentState?.loadExercise(exercise);
    });
  }

  void _runExercise() {
    debugService.info(
      'MainScreen: Run Exercise button clicked - callback is ${_runExerciseCallback != null ? "SET" : "NULL"}',
      category: DebugService.exercise,
    );

    if (_runExerciseCallback != null) {
      debugService.info(
        'MainScreen: Calling exercise callback...',
        category: DebugService.exercise,
      );
      _runExerciseCallback?.call();
      debugService.info(
        'MainScreen: Exercise callback completed',
        category: DebugService.exercise,
      );
    } else {
      debugService.error(
        'MainScreen: No exercise callback set!',
        category: DebugService.exercise,
      );
    }
  }

  @override
  Widget build(BuildContext context) {
    // Only wrap with FullscreenLiveTrackingManager when connected to a device
    Widget scaffold = Scaffold(
      appBar: AppBar(
        title: Align(
          alignment: Alignment.centerLeft,
          child: TabBar(
            controller: _tabController,
            labelColor: Colors.black,
            unselectedLabelColor: Colors.grey[600],
            isScrollable: true,
            indicatorColor: Colors.blue,
            indicatorSize: TabBarIndicatorSize.tab,
            indicator: BoxDecoration(
              color: Colors.grey[200],
              borderRadius: BorderRadius.circular(8),
            ),
            labelPadding: const EdgeInsets.symmetric(
              horizontal: 20.0,
              vertical: 8.0,
            ),
            tabs: MainScreenTabManager.getTabs(
              isDeviceConnected: _controller.isConnected,
              isServerConnected: _isServerConnected,
            ),
          ),
        ),
        backgroundColor: Colors.white,
        foregroundColor: Colors.black,
        actions: _buildAppBarActions(),
      ),
      body: Column(
        children: [
          Expanded(
            child: Stack(
              children: [
                MainScreenTabManager.buildTabContent(
                  currentTabIndex: _currentTabIndex,
                  isDeviceConnected: _controller.isConnected,
                  isServerConnected: _isServerConnected,
                  controller: _controller,
                  bleService: _bleService,
                  commandService: _commandService,
                  deviceStreams: _deviceStreams,
                  uploadService: _uploadService,
                  sessionStorageService: _sessionStorageService,
                  scrollController: _scrollController,
                  commandController: _commandController,
                  onSendCommand: _sendRawCommand,
                  onRunExercise: _runExercise,
                  onRunExerciseChanged: _setRunExerciseCallback,
                  onShowConnectionDialog: _showConnectionDialog,
                  onConnectServer: () {
                    MainScreenDialogs.showServerSettingsDialog(
                      context: context,
                      uploadService: _uploadService,
                      onMessage: _controller.addMessage,
                    );
                    // Re-check server connection after dialog closes
                    Future.delayed(const Duration(milliseconds: 500), () {
                      _checkServerConnection();
                    });
                  },
                  liveFeedbackKey: _liveFeedbackKey,
                  exerciseBuilderKey: _exerciseBuilderKey,
                  exerciseLibraryKey: _exerciseLibraryKey,
                  historyTabKey: _historyTabKey,
                  onEditExercise: _onEditExerciseFromLibrary,
                ),
              ],
            ),
          ),
          VolumeControl(
            volume: _controller.currentVolume,
            onVolumeChanged: _controller.setVolume,
            isEnabled: _controller.isConnected,
            batteryPercentage: _controller.batteryPercentage,
          ),
        ],
      ),
    );

    // Always wrap with FullscreenLiveTrackingManager to prevent widget tree recreation
    // The manager itself handles its visibility based on connection state
    return FullscreenLiveTrackingManager(
      deviceStreams: _deviceStreams,
      volume: _controller.currentVolume,
      onVolumeChanged: _controller.setVolume,
      isVolumeEnabled: _controller.isConnected,
      batteryPercentage: _controller.batteryPercentage,
      child: scaffold,
    );
  }

  List<Widget> _buildAppBarActions() {
    final actions = <Widget>[];

    // Console-specific actions
    if (_controller.isConnected && _currentTabIndex == 0) {
      if (_controller.lastRecordedSession != null) {
        actions.add(
          IconButton(
            icon: const Icon(Icons.analytics),
            tooltip: 'View Analysis',
            onPressed: _navigateToAnalysis,
          ),
        );
      } else {
        actions.add(
          Tooltip(
            message: 'No recorded session available',
            child: IconButton(
              icon: Icon(Icons.analytics, color: Colors.grey[400]),
              onPressed: () {
                ScaffoldMessenger.of(context).showSnackBar(
                  const SnackBar(
                    content: Text(
                      'No recorded session available. Complete an exercise first.',
                    ),
                    duration: Duration(seconds: 3),
                    backgroundColor: Colors.orange,
                  ),
                );
              },
            ),
          ),
        );
      }

      actions.addAll([
        IconButton(
          icon: const Icon(Icons.help_outline),
          onPressed: () => MainScreenDialogs.showHelpDialog(context),
        ),
        IconButton(
          icon: const Icon(Icons.clear),
          onPressed: () => _controller.clearMessages(),
        ),
      ]);
    }

    // Exercise Builder actions
    if (_controller.isConnected && _currentTabIndex == 1) {
      actions.add(
        ElevatedButton.icon(
          onPressed: _runExerciseCallback,
          icon: const Icon(Icons.play_arrow, size: 18),
          label: const Text('Start Exercise'),
          style: ElevatedButton.styleFrom(
            backgroundColor: Colors.green,
            foregroundColor: Colors.white,
            padding: const EdgeInsets.symmetric(horizontal: 12, vertical: 8),
            textStyle: const TextStyle(fontSize: 12),
          ),
        ),
      );
      actions.add(const SizedBox(width: 8));
    }

    // Live Feedback tab info
    if (_controller.isConnected && _currentTabIndex == MainScreenTabManager.liveFeedbackTabIndex) {
      actions.add(
        Container(
          padding: const EdgeInsets.symmetric(horizontal: 12, vertical: 6),
          decoration: BoxDecoration(
            color: Colors.blue.shade100,
            borderRadius: BorderRadius.circular(16),
          ),
          child: const Text(
            'Real-time Control',
            style: TextStyle(fontSize: 12, color: Colors.blue),
          ),
        ),
      );
      actions.add(const SizedBox(width: 8));
    }

    // Server settings (always visible)
    actions.add(
      IconButton(
        icon: const Icon(Icons.settings),
        tooltip: 'Server Settings',
        onPressed: () => MainScreenDialogs.showServerSettingsDialog(
          context: context,
          uploadService: _uploadService,
          onMessage: _controller.addMessage,
        ),
      ),
    );

    // Connection button
    if (_controller.isConnected) {
      actions.add(
        IconButton(
          icon: const Icon(Icons.bluetooth_disabled),
          tooltip: 'Disconnect',
          onPressed: _controller.disconnect,
        ),
      );
    } else {
      actions.add(
        IconButton(
          icon: const Icon(Icons.bluetooth),
          tooltip: 'Connect to Device',
          onPressed: _showConnectionDialog,
        ),
      );
    }

    return actions;
  }
}
