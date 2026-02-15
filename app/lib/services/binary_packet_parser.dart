import 'dart:typed_data';

import 'package:app/models/session/core/deadzone_sample.dart';
import 'package:app/models/session/core/home_position_sample.dart';
import 'package:app/models/session/core/orientation_sample.dart';

/// Stream types for batch transfer protocol
enum BatchStreamType {
  orientation(1),
  homePosition(2),
  deadzone(3),
  metadata(4);

  const BatchStreamType(this.value);
  final int value;

  static BatchStreamType fromValue(int value) {
    switch (value) {
      case 1:
        return BatchStreamType.orientation;
      case 2:
        return BatchStreamType.homePosition;
      case 3:
        return BatchStreamType.deadzone;
      case 4:
        return BatchStreamType.metadata;
      default:
        throw ArgumentError('Invalid stream type: $value');
    }
  }
}

/// Batch header for batch transfer protocol
class BatchHeader {
  final int marker;
  final BatchStreamType streamType;
  final int sampleCount;
  final int totalBytes;

  const BatchHeader({
    required this.marker,
    required this.streamType,
    required this.sampleCount,
    required this.totalBytes,
  });

  @override
  String toString() {
    return 'BatchHeader(marker: 0x${marker.toRadixString(16)}, type: $streamType, samples: $sampleCount, bytes: $totalBytes)';
  }
}

/// Binary packet parser for VestiCore device data
///
/// Handles parsing of compressed binary packets from BLE characteristics:
/// - OrientationPacket: 9 bytes (24-bit timestamp + 3× int16_t centidegrees)
/// - HomePositionPacket: 15 bytes (24-bit timestamp + 6× int16_t centidegrees)
/// - DeadzonePacket: 9 bytes (24-bit timestamp + 3× int16_t centidegrees)
/// - BatchHeader: 13 bytes (marker + metadata for batch transfers)
///
/// All data uses little-endian byte order to match ESP32 architecture.
class BinaryPacketParser {
  static const int _batchMarker =
      0x42415443; // "BATC" - must match device BATCH_MARKER

  /// Decode 24-bit timestamp from 3-byte little-endian array
  static int _decodeTimestamp24(ByteData byteData, int offset) {
    return byteData.getUint8(offset) |
        (byteData.getUint8(offset + 1) << 8) |
        (byteData.getUint8(offset + 2) << 16);
  }

  /// Decode int16 centidegrees to double degrees
  static double _decodeAngle(int centidegrees) {
    return centidegrees / 100.0;
  }

  /// Parse orientation packet from ORIENTATION characteristic (9 bytes)
  ///
  /// Format:
  /// [0-2]   uint8_t[3] timestamp_ms (24-bit)
  /// [3-4]   int16_t pitch_cdeg
  /// [5-6]   int16_t roll_cdeg
  /// [7-8]   int16_t yaw_cdeg
  static OrientationSample parseOrientationPacket(Uint8List data) {
    if (data.length != 9) {
      throw ArgumentError(
        'Orientation packet must be exactly 9 bytes, got ${data.length}',
      );
    }

    final byteData = ByteData.sublistView(data);

    final timestamp = _decodeTimestamp24(byteData, 0);
    final pitch = _decodeAngle(byteData.getInt16(3, Endian.little));
    final roll = _decodeAngle(byteData.getInt16(5, Endian.little));
    final yaw = _decodeAngle(byteData.getInt16(7, Endian.little));

    return OrientationSample(
      timestamp: timestamp,
      pitch: pitch,
      roll: roll,
      yaw: yaw,
    );
  }

  /// Parse home position packet from HOME characteristic (15 bytes)
  ///
  /// Format:
  /// [0-2]   uint8_t[3] timestamp_ms (24-bit)
  /// [3-4]   int16_t base_pitch_cdeg
  /// [5-6]   int16_t base_roll_cdeg
  /// [7-8]   int16_t base_yaw_cdeg
  /// [9-10]  int16_t move_pitch_cdeg (from home_movement interpolation)
  /// [11-12] int16_t move_roll_cdeg (from home_movement interpolation)
  /// [13-14] int16_t move_yaw_cdeg (from home_movement interpolation)
  static HomePositionSample parseHomePositionPacket(Uint8List data) {
    if (data.length != 15) {
      throw ArgumentError(
        'Home position packet must be exactly 15 bytes, got ${data.length}',
      );
    }

    final byteData = ByteData.sublistView(data);

    final timestamp = _decodeTimestamp24(byteData, 0);
    // Base home position offsets
    final pitchOffset = _decodeAngle(byteData.getInt16(3, Endian.little));
    final rollOffset = _decodeAngle(byteData.getInt16(5, Endian.little));
    final yawOffset = _decodeAngle(byteData.getInt16(7, Endian.little));
    // Movement offsets from home_movement interpolation
    final movePitchOffset = _decodeAngle(byteData.getInt16(9, Endian.little));
    final moveRollOffset = _decodeAngle(byteData.getInt16(11, Endian.little));
    final moveYawOffset = _decodeAngle(byteData.getInt16(13, Endian.little));

    return HomePositionSample(
      timestamp: timestamp,
      pitchOffset: pitchOffset,
      rollOffset: rollOffset,
      yawOffset: yawOffset,
      movePitchOffset: movePitchOffset,
      moveRollOffset: moveRollOffset,
      moveYawOffset: moveYawOffset,
    );
  }

  /// Parse deadzone packet from DEADZONE characteristic (9 bytes)
  ///
  /// Format:
  /// [0-2]   uint8_t[3] timestamp_ms (24-bit)
  /// [3-4]   int16_t pitch_threshold_cdeg
  /// [5-6]   int16_t roll_threshold_cdeg
  /// [7-8]   int16_t yaw_threshold_cdeg (currently unused, always 0)
  static DeadzoneSample parseDeadzonePacket(Uint8List data) {
    if (data.length != 9) {
      throw ArgumentError(
        'Deadzone packet must be exactly 9 bytes, got ${data.length}',
      );
    }

    final byteData = ByteData.sublistView(data);

    final timestamp = _decodeTimestamp24(byteData, 0);
    final pitchThreshold = _decodeAngle(byteData.getInt16(3, Endian.little));
    final rollThreshold = _decodeAngle(byteData.getInt16(5, Endian.little));
    // Yaw threshold (bytes 7-8) is currently unused

    return DeadzoneSample(
      timestamp: timestamp,
      pitchThreshold: pitchThreshold,
      rollThreshold: rollThreshold,
    );
  }

  /// Parse batch header from BATCH characteristic (13 bytes)
  ///
  /// Format:
  /// [0-3]   uint32_t marker (0xBATC4D4D)
  /// [4]     uint8_t stream_type (1=orientation, 2=home, 3=deadzone, 4=metadata)
  /// [5-8]   uint32_t sample_count
  /// [9-12]  uint32_t total_bytes
  static BatchHeader parseBatchHeader(Uint8List data) {
    if (data.length != 13) {
      throw ArgumentError(
        'Batch header must be exactly 13 bytes, got ${data.length}',
      );
    }

    final byteData = ByteData.sublistView(data);

    final marker = byteData.getUint32(0, Endian.little);
    if (marker != _batchMarker) {
      throw ArgumentError(
        'Invalid batch marker: 0x${marker.toRadixString(16)}, expected: 0x${_batchMarker.toRadixString(16)}',
      );
    }

    final streamTypeValue = byteData.getUint8(4);
    final streamType = BatchStreamType.fromValue(streamTypeValue);

    final sampleCount = byteData.getUint32(5, Endian.little);
    final totalBytes = byteData.getUint32(9, Endian.little);

    return BatchHeader(
      marker: marker,
      streamType: streamType,
      sampleCount: sampleCount,
      totalBytes: totalBytes,
    );
  }
}
