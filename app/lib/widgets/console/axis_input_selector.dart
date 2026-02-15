import 'package:flutter/material.dart';
import '../../models/audio_config.dart';
import '../../models/deadzone_config.dart';

/// Generic axis selection widget with optional invert support.
///
/// Displays FilterChip widgets for PITCH, ROLL, YAW axes.
/// - Single tap: toggle axis selection
/// - Double tap: toggle invert (when invert is supported)
///
/// Use convenience constructors for common use cases:
/// - [AxisInputSelector.audioInputs] for audio config with invert support
/// - [AxisInputSelector.deadzoneAxes] for deadzone config without invert
class AxisInputSelector<T> extends StatelessWidget {
  /// Currently selected items
  final List<T> selectedItems;

  /// Callback when selection changes
  final ValueChanged<List<T>> onChanged;

  /// Whether editing is enabled
  final bool enabled;

  /// Function to get axis type from item (for display)
  final AxisType Function(T item) getAxisType;

  /// Function to check if item is inverted (null = no invert support)
  final bool Function(T item)? isInverted;

  /// Function to create new item for axis
  final T Function(AxisType axis) createItem;

  /// Function to toggle invert on item (null = no invert support)
  final T Function(T item)? toggleInvert;

  /// Custom hint text (null = use default when invert supported, none otherwise)
  final String? hintText;

  const AxisInputSelector({
    super.key,
    required this.selectedItems,
    required this.onChanged,
    required this.getAxisType,
    required this.createItem,
    this.enabled = true,
    this.isInverted,
    this.toggleInvert,
    this.hintText,
  });

  /// Creates an axis selector for audio config with invert support.
  ///
  /// Uses [AxisInput] items with axis and invert properties.
  static AxisInputSelector<AxisInput> audioInputs({
    Key? key,
    required List<AxisInput> inputs,
    required ValueChanged<List<AxisInput>> onChanged,
    bool enabled = true,
  }) {
    return AxisInputSelector<AxisInput>(
      key: key,
      selectedItems: inputs,
      onChanged: onChanged,
      enabled: enabled,
      getAxisType: (item) => item.axis,
      isInverted: (item) => item.invert,
      createItem: (axis) => AxisInput(axis: axis),
      toggleInvert: (item) => item.copyWith(invert: !item.invert),
      hintText: 'Double-tap to invert',
    );
  }

  /// Creates an axis selector for deadzone config without invert support.
  ///
  /// Uses [DeadzoneAxis] enum values directly.
  static AxisInputSelector<DeadzoneAxis> deadzoneAxes({
    Key? key,
    required List<DeadzoneAxis> selectedAxes,
    required ValueChanged<List<DeadzoneAxis>> onChanged,
    bool enabled = true,
  }) {
    return AxisInputSelector<DeadzoneAxis>(
      key: key,
      selectedItems: selectedAxes,
      onChanged: onChanged,
      enabled: enabled,
      getAxisType: (item) => _deadzoneAxisToAxisType(item),
      isInverted: null, // No invert support
      createItem: (axis) => _axisTypeToDeadzoneAxis(axis),
      toggleInvert: null, // No invert support
      hintText: null, // No hint needed
    );
  }

  static AxisType _deadzoneAxisToAxisType(DeadzoneAxis axis) {
    switch (axis) {
      case DeadzoneAxis.pitch:
        return AxisType.pitch;
      case DeadzoneAxis.roll:
        return AxisType.roll;
      case DeadzoneAxis.yaw:
        return AxisType.yaw;
    }
  }

  static DeadzoneAxis _axisTypeToDeadzoneAxis(AxisType axis) {
    switch (axis) {
      case AxisType.pitch:
        return DeadzoneAxis.pitch;
      case AxisType.roll:
        return DeadzoneAxis.roll;
      case AxisType.yaw:
        return DeadzoneAxis.yaw;
    }
  }

  bool get _supportsInvert => isInverted != null && toggleInvert != null;

  @override
  Widget build(BuildContext context) {
    return Column(
      crossAxisAlignment: CrossAxisAlignment.start,
      children: [
        Row(
          children: [
            const Text('Axes: ', style: TextStyle(fontWeight: FontWeight.w500)),
            const SizedBox(width: 8),
            ...AxisType.values.map((axis) => _buildAxisChip(axis)),
          ],
        ),
        if (_supportsInvert && selectedItems.isNotEmpty)
          Padding(
            padding: const EdgeInsets.only(left: 48, top: 2),
            child: Text(
              hintText ?? 'Double-tap to invert',
              style: TextStyle(fontSize: 11, color: Colors.grey[500]),
            ),
          ),
      ],
    );
  }

  Widget _buildAxisChip(AxisType axis) {
    final existingItem = selectedItems.cast<T?>().firstWhere(
          (item) => item != null && getAxisType(item) == axis,
          orElse: () => null,
        );
    final isSelected = existingItem != null;
    final isItemInverted =
        isSelected && _supportsInvert && isInverted!(existingItem);

    return Padding(
      padding: const EdgeInsets.only(right: 4),
      child: GestureDetector(
        onDoubleTap: enabled && isSelected && _supportsInvert
            ? () {
                // Toggle invert on double-tap (only if selected and invert supported)
                final newItems = selectedItems.map((item) {
                  if (getAxisType(item) == axis) {
                    return toggleInvert!(item);
                  }
                  return item;
                }).toList();
                onChanged(newItems);
              }
            : null,
        child: FilterChip(
          label: Row(
            mainAxisSize: MainAxisSize.min,
            children: [
              Text(axis.name.toUpperCase()),
              if (isItemInverted) ...[
                const SizedBox(width: 2),
                const Icon(Icons.swap_vert, size: 14),
              ],
            ],
          ),
          selected: isSelected,
          selectedColor:
              isItemInverted ? Colors.orange.withValues(alpha: 0.3) : null,
          onSelected: enabled
              ? (selected) {
                  final newItems = List<T>.from(selectedItems);
                  if (selected) {
                    if (!isSelected) {
                      newItems.add(createItem(axis));
                    }
                  } else {
                    newItems.removeWhere((item) => getAxisType(item) == axis);
                  }
                  onChanged(newItems);
                }
              : null,
        ),
      ),
    );
  }
}
