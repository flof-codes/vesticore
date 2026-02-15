import 'dart:typed_data';

import 'package:app/models/session/core/deadzone_sample.dart';
import 'package:app/models/session/core/home_position_sample.dart';
import 'package:app/models/session/core/orientation_sample.dart';
import 'package:app/services/binary_packet_parser.dart';

/// Parses binary batch data into typed sample lists.
///
/// The device sends batch data as concatenated compressed binary packets:
/// - Orientation: 9-byte packets (24-bit timestamp + 3x int16 centidegrees)
/// - Home Position: 15-byte packets (24-bit timestamp + 6x int16 centidegrees)
/// - Deadzone: 9-byte packets (24-bit timestamp + 3x int16 centidegrees)
class BatchDataParser {
  /// Parse batch orientation data into samples
  static List<OrientationSample> parseOrientationBatch(Uint8List data) {
    if (data.length % 9 != 0) {
      throw ArgumentError(
        'Orientation batch data must be multiple of 9 bytes, got ${data.length}',
      );
    }

    final samples = <OrientationSample>[];

    for (int offset = 0; offset < data.length; offset += 9) {
      final packetData = data.sublist(offset, offset + 9);
      final sample = BinaryPacketParser.parseOrientationPacket(packetData);
      samples.add(sample);
    }

    return samples;
  }

  /// Parse batch home position data into samples
  static List<HomePositionSample> parseHomePositionBatch(Uint8List data) {
    if (data.length % 15 != 0) {
      throw ArgumentError(
        'Home position batch data must be multiple of 15 bytes, got ${data.length}',
      );
    }

    final samples = <HomePositionSample>[];

    for (int offset = 0; offset < data.length; offset += 15) {
      final packetData = data.sublist(offset, offset + 15);
      final sample = BinaryPacketParser.parseHomePositionPacket(packetData);
      samples.add(sample);
    }

    return samples;
  }

  /// Parse batch deadzone data into samples
  static List<DeadzoneSample> parseDeadzoneBatch(Uint8List data) {
    if (data.length % 9 != 0) {
      throw ArgumentError(
        'Deadzone batch data must be multiple of 9 bytes, got ${data.length}',
      );
    }

    final samples = <DeadzoneSample>[];

    for (int offset = 0; offset < data.length; offset += 9) {
      final packetData = data.sublist(offset, offset + 9);
      final sample = BinaryPacketParser.parseDeadzonePacket(packetData);
      samples.add(sample);
    }

    return samples;
  }
}
