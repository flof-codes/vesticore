import 'package:get_it/get_it.dart';
import 'ble_service.dart';
import 'device_command_service.dart';
import 'exercise_manager.dart';
import 'fullscreen_live_tracking_service.dart';

final getIt = GetIt.instance;

/// Initialize all services. Call once at app startup.
void setupServices() {
  // Core BLE service - handles BLE connection and protocol parsing
  getIt.registerLazySingleton<BleService>(() => BleService());

  // Command service - sends commands to device
  getIt.registerLazySingleton<DeviceCommandService>(
    () => DeviceCommandService(getIt<BleService>()),
  );

  // Fullscreen live tracking service - manages fullscreen overlay state
  getIt.registerLazySingleton<FullscreenLiveTrackingService>(
    () => FullscreenLiveTrackingService(),
  );

  // Exercise manager - orchestrates exercise execution and builds sessions
  getIt.registerLazySingleton<ExerciseManager>(
    () => ExerciseManager(
      deviceStreams: getIt<BleService>().deviceStreams,
      commandService: getIt<DeviceCommandService>(),
    ),
  );
}

/// Cleanup services. Call on app shutdown if needed.
Future<void> teardownServices() async {
  // Dispose in reverse order of dependencies
  if (getIt.isRegistered<FullscreenLiveTrackingService>()) {
    getIt<FullscreenLiveTrackingService>().dispose();
  }
  if (getIt.isRegistered<ExerciseManager>()) {
    getIt<ExerciseManager>().dispose();
  }
  if (getIt.isRegistered<DeviceCommandService>()) {
    getIt<DeviceCommandService>().dispose();
  }
  if (getIt.isRegistered<BleService>()) {
    getIt<BleService>().dispose();
  }
  await getIt.reset();
}
