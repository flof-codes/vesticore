import '../../../services/device_command_service.dart';
import '../../../services/exercise_manager.dart';
import '../../../services/streaming/device_streams.dart';
import '../../../models/framework/program_block.dart';
import 'block_template.dart';

/// Simple builder for creating program sequences using block templates
class ProgramTemplateBuilder {
  final List<ProgramBlockDefinition> _blocks = [];

  /// Add a single block with a custom title
  ProgramTemplateBuilder addBlock(BlockTemplate template, String title) {
    _blocks.add(ProgramBlockDefinition(template: template, title: title));
    return this;
  }

  /// Add multiple blocks at once
  ProgramTemplateBuilder addBlocks(List<ProgramBlockDefinition> blocks) {
    _blocks.addAll(blocks);
    return this;
  }

  /// Build the final list of ProgramBlocks
  List<ProgramBlock> build({
    required DeviceCommandService deviceCommandService,
    required ExerciseManager exerciseManager,
    required DeviceStreams deviceStreams,
  }) {
    final blocks = <ProgramBlock>[];

    for (int i = 0; i < _blocks.length; i++) {
      final definition = _blocks[i];
      final blockId = _generateBlockId(definition.template, i);

      blocks.add(definition.template.createBlock(
        title: definition.title,
        deviceCommandService: deviceCommandService,
        exerciseManager: exerciseManager,
        deviceStreams: deviceStreams,
        blockId: blockId,
      ));
    }

    return blocks;
  }

  /// Generate a unique block ID based on template type and index
  String _generateBlockId(BlockTemplate template, int index) {
    final templateName = template.runtimeType.toString().toLowerCase();
    return '${templateName}_${index + 1}';
  }
}

/// Definition of a block in the program sequence
class ProgramBlockDefinition {
  final BlockTemplate template;
  final String title;

  ProgramBlockDefinition({
    required this.template,
    required this.title,
  });
}
