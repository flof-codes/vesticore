import 'dart:async';
import 'dart:convert';
import '../models/command.dart';
import '../models/exercise_config.dart';
import '../models/deadzone_config.dart';
import 'ble_service.dart';
import 'debug_service.dart';

/// Service that provides a clean, typed interface for sending commands to the device.
/// 
/// This service wraps BleService to provide:
/// - Type-safe command methods instead of string commands
/// - Clear separation between different command types
/// - Centralized command logic
class DeviceCommandService {
  final BleService _bleService;
  final StreamController<double> _batteryController = StreamController<double>.broadcast();
  StreamSubscription<dynamic>? _consoleSubscription;

  DeviceCommandService(this._bleService) {
    _setupBatteryStream();
  }

  /// Stream of battery percentage values (0-100)
  Stream<double> get batteryStream => _batteryController.stream;

  /// Setup listener for battery responses from console stream
  void _setupBatteryStream() {
    _consoleSubscription = _bleService.deviceStreams.consoleStream.listen((message) {
      // Parse battery response JSON: {"parameter":"battery","value":85.5,"status":"success"}
      final content = message.message;
      if (content.contains('"parameter":"battery"') && content.contains('"status":"success"')) {
        try {
          final json = jsonDecode(content) as Map<String, dynamic>;
          final value = json['value'];
          if (value != null) {
            final percentage = (value as num).toDouble();
            _batteryController.add(percentage);
          }
        } catch (e) {
          debugService.error(
            'DeviceCommandService: Failed to parse battery response: $e',
            category: DebugService.exercise,
          );
        }
      }
    });
  }

  /// Clean up resources
  void dispose() {
    _consoleSubscription?.cancel();
    _batteryController.close();
  }
  
  /// Check if device is connected
  bool get isConnected {
    final connected = _bleService.isConnected;
    debugService.debug(
      'DeviceCommandService: isConnected check - result=$connected',
      category: DebugService.exercise,
    );
    return connected;
  }
  
  /// Send a typed command
  Future<bool> sendCommand(Command command) async {
    debugService.info(
      'DeviceCommandService: sendCommand called - type=${command.type}',
      category: DebugService.exercise,
    );
    
    // Handle JSON exercises differently - add extra newline like original implementation
    if (command.type == CommandType.jsonExercise) {
      final jsonConfig = command.parameters['json'] as String? ?? '{}';
      debugService.info(
        'DeviceCommandService: Sending JSON exercise - ${jsonConfig.length} bytes',
        category: DebugService.exercise,
      );

      // Parse and store the exercise config in DeviceStreams for UI access
      try {
        final configJson = jsonDecode(jsonConfig) as Map<String, dynamic>;
        final deviceConfig = ExerciseConfig.fromJson(configJson);
        _bleService.deviceStreams.setCurrentExerciseConfig(deviceConfig);
        debugService.debug(
          'DeviceCommandService: Stored exercise config with ${deviceConfig.segments.length} segments',
          category: DebugService.exercise,
        );
      } catch (e) {
        debugService.error(
          'DeviceCommandService: Failed to parse exercise config for storage: $e',
          category: DebugService.exercise,
        );
      }

      // Add extra newline to match original sendJsonExercise behavior
      final result = await _bleService.sendRawCommand('$jsonConfig\n');
      debugService.info(
        'DeviceCommandService: JSON exercise send result=$result',
        category: DebugService.exercise,
      );
      return result;
    }
    
    final commandStr = command.toCommandString();
    debugService.info(
      'DeviceCommandService: Sending raw command="$commandStr"',
      category: DebugService.exercise,
    );
    final result = await _bleService.sendRawCommand(commandStr);
    debugService.info(
      'DeviceCommandService: Command send result=$result',
      category: DebugService.exercise,
    );
    return result;
  }
  
  /// Send an exercise configuration
  Future<bool> sendExerciseConfig(ExerciseConfig config) async {
    // Store the exercise config in DeviceStreams for UI access
    _bleService.deviceStreams.setCurrentExerciseConfig(config);
    debugService.debug(
      'DeviceCommandService: Stored exercise config with ${config.segments.length} segments',
      category: DebugService.exercise,
    );

    final jsonStr = jsonEncode(config.toJson());
    // Add extra newline to match original sendJsonExercise behavior
    return await _bleService.sendRawCommand('$jsonStr\n');
  }
  
  /// Set the current position as home position
  /// Sends the 'home' command to trigger a weighted homing event
  Future<bool> setHomePosition() async {
    return await _bleService.sendRawCommand('home');
  }
  
  /// Set a device parameter
  Future<bool> setParameter(String parameter, dynamic value) async {
    return await _bleService.sendRawCommand('set $parameter $value');
  }
  
  /// Set deadzone configuration
  Future<bool> setDeadzoneConfig(DeadzoneConfig config) async {
    final jsonConfig = jsonEncode(config.toJson());
    return await _bleService.sendRawCommand('set deadzone $jsonConfig');
  }
  
  /// Send a console command (for user input/debugging)
  /// Tries to parse as known command first, otherwise sends as raw string
  Future<bool> sendConsoleCommand(String command) async {
    final trimmed = command.trim();
    if (trimmed.isEmpty) return false;

    // Try to parse as known command first
    final knownCommand = Command.fromString(trimmed);
    if (knownCommand != null) {
      return await sendCommand(knownCommand);
    } else {
      // Send as raw string for custom/debug commands
      return await _bleService.sendRawCommand(trimmed);
    }
  }
  
  /// Convenience methods for common operations
  
  Future<bool> calibrate() async {
    return await sendCommand(Command(type: CommandType.calibration));
  }
  
  Future<bool> stop() async {
    return await sendCommand(Command(type: CommandType.stop));
  }
  
  Future<bool> reset() async {
    return await sendCommand(Command(type: CommandType.reset));
  }
  
  Future<bool> getStatus() async {
    return await sendCommand(Command(type: CommandType.printStatus));
  }
  
  Future<bool> getSystemInfo() async {
    return await sendCommand(Command(type: CommandType.systemInfo));
  }
  
  Future<bool> getTimingReport() async {
    return await sendCommand(Command(type: CommandType.timingReport));
  }
  
  Future<bool> showHelp() async {
    return await sendCommand(Command(type: CommandType.help));
  }
  
  /// Set common parameters
  
  Future<bool> setAudio(String audioJson) async {
    return await setParameter('audio', audioJson);
  }
  
  Future<bool> disableAudio() async {
    return await setParameter('audio', 'null');
  }
  
  Future<bool> setVolume(double volume) async {
    return await setParameter('volume', volume);
  }
  
  Future<bool> setLatency(int latencyMs) async {
    return await setParameter('latency_ms', latencyMs);
  }
  
  Future<bool> setLiveTracking(bool enabled) async {
    return await setParameter('live_tracking', enabled);
  }

  /// Set haptic feedback configuration (full JSON config)
  Future<bool> setHapticConfig(HapticConfig config) async {
    final jsonConfig = jsonEncode(config.toJson());
    return await setParameter('haptic', jsonConfig);
  }

  /// Disable haptic feedback
  Future<bool> disableHaptic() async {
    return await setParameter('haptic', 'null');
  }

  /// Set haptic mode (binary or linear)
  Future<bool> setHapticMode(HapticMode mode) async {
    return await setParameter('haptic.mode', mode.toJsonString());
  }

  /// Set haptic max intensity (0.0-1.0)
  Future<bool> setHapticIntensity(double intensity) async {
    return await setParameter('haptic.max_intensity', intensity);
  }

  /// Set haptic saturation angle in degrees (linear mode only)
  Future<bool> setHapticSaturation(double degrees) async {
    return await setParameter('haptic.saturation_deg', degrees);
  }

  /// Request battery status from device
  /// Response will come through batteryStream
  Future<bool> requestBattery() async {
    return await _bleService.sendRawCommand('get battery');
  }
}