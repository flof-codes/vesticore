enum CommandType {
  calibration,
  systemInfo,
  recording,
  composedExercise,
  jsonExercise,
  stop,
  setHome,
  reset,
  printStatus,
  adjustDeadzone,
  mixedFeedback,
  toggleTactile,
  timingReport,
  help,
}

class Command {
  final CommandType type;
  final Map<String, dynamic> parameters;

  Command({required this.type, this.parameters = const {}});

  String toCommandString() {
    switch (type) {
      case CommandType.calibration:
        return 'calibrate';
      case CommandType.systemInfo:
        return 'info';
      case CommandType.recording:
        return 'recording';
      case CommandType.composedExercise:
        // No longer supported - use JSON exercise instead
        return 'recording';
      case CommandType.jsonExercise:
        // JSON exercises are sent differently - return the JSON payload
        return parameters['json'] as String? ?? '{}';
      case CommandType.stop:
        return 'stop';
      case CommandType.setHome:
        return 'home';
      case CommandType.reset:
        return 'reset';
      case CommandType.printStatus:
        return 'status';
      case CommandType.adjustDeadzone:
        // No longer supported - use set deadzone_config
        return 'status';
      case CommandType.mixedFeedback:
        // No longer supported - use JSON exercise
        return 'recording';
      case CommandType.toggleTactile:
        // Use parameter command instead
        return 'set tactile_enabled ${parameters['enabled'] ?? 'toggle'}';
      case CommandType.timingReport:
        return 'timing';
      case CommandType.help:
        return 'help';
    }
  }

  static Command? fromString(String cmd) {
    switch (cmd.toLowerCase()) {
      case 'calibrate':
        return Command(type: CommandType.calibration);
      case 'info':
        return Command(type: CommandType.systemInfo);
      case 'recording':
        return Command(type: CommandType.recording);
      case 'stop':
        return Command(type: CommandType.stop);
      case 'home':
        return Command(type: CommandType.setHome);
      case 'reset':
        return Command(type: CommandType.reset);
      case 'status':
        return Command(type: CommandType.printStatus);
      case 'timing':
        return Command(type: CommandType.timingReport);
      case 'help':
        return Command(type: CommandType.help);
      // Legacy single-character commands - convert to full words
      case 'c':
        return Command(type: CommandType.calibration);
      case 'i':
        return Command(type: CommandType.systemInfo);
      case 't':
        return Command(type: CommandType.recording);
      case 'h':
        return Command(type: CommandType.setHome);
      case 'r':
        return Command(type: CommandType.reset);
      case 'p':
        return Command(type: CommandType.printStatus);
      case 's':
        return Command(type: CommandType.stop);
      case '?':
        return Command(type: CommandType.help);
      default:
        return null;
    }
  }
}
