import 'package:flutter/material.dart';
import 'block_result.dart';

/// Abstract base class for all program execution blocks
/// Defines the contract for blocks that can be executed in a program sequence
abstract class ProgramBlock {
  /// Unique identifier for this block instance
  final String id;

  /// Human-readable title for this block
  final String title;

  ProgramBlock({
    required this.id,
    required this.title,
  });

  /// Creates the widget for this block
  ///
  /// [context] - Build context for widget creation
  /// [onComplete] - Callback to call when block execution is finished
  ///               Should be called with the appropriate BlockResult subtype
  Widget createWidget(BuildContext context, Function(BlockResult) onComplete);

  @override
  String toString() => 'ProgramBlock(id: $id, title: $title)';

  @override
  bool operator ==(Object other) {
    if (identical(this, other)) return true;
    return other is ProgramBlock && other.id == id;
  }

  @override
  int get hashCode => id.hashCode;
}
