import '../../../../services/device_command_service.dart';
import '../../../../services/exercise_manager.dart';
import '../../../../services/streaming/device_streams.dart';
import '../../../../models/framework/program_block.dart';
import '../../blocks/framework_rest_block.dart';
import '../../blocks/rest_block.dart';
import '../block_template.dart';

/// Template for standard rest blocks
/// Used between exercises to allow participant recovery
class RestTemplate extends BlockTemplate {
  final int durationSeconds;
  final bool showSkipButton;

  RestTemplate({
    this.durationSeconds = 30,
    this.showSkipButton = true,
  });

  @override
  String get defaultTitle => 'Rest';

  @override
  ProgramBlock createBlock({
    required String title,
    required DeviceCommandService deviceCommandService,
    required ExerciseManager exerciseManager,
    required DeviceStreams deviceStreams,
    required String blockId,
  }) {
    return FrameworkRestBlock(
      id: blockId,
      title: title,
      config: RestBlockConfig(
        durationSeconds: durationSeconds,
        showSkipButton: showSkipButton,
      ),
    );
  }
}

/// Template for rest periods between major sections (e.g., repetitions)
/// Typically longer than standard rest blocks
class BetweenRepetitionsRestTemplate extends RestTemplate {
  BetweenRepetitionsRestTemplate() : super(durationSeconds: 30);

  @override
  String get defaultTitle => 'Rest Between Repetitions';
}
