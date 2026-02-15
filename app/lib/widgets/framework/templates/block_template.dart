import '../../../services/device_command_service.dart';
import '../../../services/exercise_manager.dart';
import '../../../services/streaming/device_streams.dart';
import '../../../models/framework/program_block.dart';

/// Base interface for block templates
/// Provides a simple way to create ProgramBlocks with customizable titles
abstract class BlockTemplate {
  /// Creates a ProgramBlock with the given title
  /// Title can be customized (e.g., "Balance Pretest", "Balance Posttest")
  ProgramBlock createBlock({
    required String title,
    required DeviceCommandService deviceCommandService,
    required ExerciseManager exerciseManager,
    required DeviceStreams deviceStreams,
    required String blockId,
  });

  /// Optional: Provide a default title for this template
  String get defaultTitle;
}
