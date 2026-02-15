import 'dart:async';
import 'dart:typed_data';
import 'package:app/models/session/core/deadzone_sample.dart';
import 'package:app/models/session/core/home_position_sample.dart';
import 'package:app/models/session/core/orientation_sample.dart';

import '../../services/binary_packet_parser.dart';
import 'protocol_types.dart';
import '../debug_service.dart';

/// Consolidates all binary packet parsing from BLE characteristics.
/// Provides typed streams for each data type.
class BinaryPacketProcessor {
  // Stream controllers for each data type
  final _orientationController =
      StreamController<OrientationSample>.broadcast();
  final _homePositionController =
      StreamController<HomePositionSample>.broadcast();
  final _deadzoneController = StreamController<DeadzoneSample>.broadcast();
  final _parameterUpdateController =
      StreamController<Map<String, dynamic>>.broadcast();

  /// Stream of orientation samples
  Stream<OrientationSample> get orientationStream =>
      _orientationController.stream;

  /// Stream of home position updates
  Stream<HomePositionSample> get homePositionStream =>
      _homePositionController.stream;

  /// Stream of deadzone threshold updates
  Stream<DeadzoneSample> get deadzoneStream => _deadzoneController.stream;

  /// Stream of parameter updates
  Stream<Map<String, dynamic>> get parameterUpdateStream =>
      _parameterUpdateController.stream;

  /// Process a binary packet of a specific type
  /// Returns ProtocolMessage only for parameterUpdate, null for others (they use streams directly)
  ProtocolMessage? processBinaryPacket(Uint8List data, BinaryPacketType type) {
    try {
      switch (type) {
        case BinaryPacketType.orientation:
          _processOrientationPacket(data);
          return null; // Data flows through orientationStream
        case BinaryPacketType.homePosition:
          _processHomePositionPacket(data);
          return null; // Data flows through homePositionStream
        case BinaryPacketType.deadzone:
          _processDeadzonePacket(data);
          return null; // Data flows through deadzoneStream
        case BinaryPacketType.parameterUpdate:
          return _processParameterUpdatePacket(data);
      }
    } catch (e) {
      // Log error but don't crash
      debugService.error('Error processing binary packet of type $type: $e', category: DebugService.streaming);
      return null;
    }
  }

  void _processOrientationPacket(Uint8List data) {
    if (data.length != 9) return;

    final sample = BinaryPacketParser.parseOrientationPacket(data);

    _orientationController.add(sample);
  }

  void _processHomePositionPacket(Uint8List data) {
    if (data.length != 15) return;

    final sample = BinaryPacketParser.parseHomePositionPacket(data);
    _homePositionController.add(sample);
  }

  void _processDeadzonePacket(Uint8List data) {
    if (data.length != 9) return;

    final sample = BinaryPacketParser.parseDeadzonePacket(data);
    _deadzoneController.add(sample);
  }

  ProtocolMessage? _processParameterUpdatePacket(Uint8List data) {
    if (data.length != 6) return null;

    final byteData = ByteData.sublistView(data);
    final marker = byteData.getUint8(0);
    if (marker != 0xFF) return null;

    final paramId = byteData.getUint8(1);
    final value = byteData.getFloat32(2, Endian.little);

    final update = {'paramId': paramId, 'value': value};

    _parameterUpdateController.add(update);

    return ProtocolMessage(
      type: ProtocolMessageType.parameterUpdate,
      rawContent: 'Parameter: id=$paramId, value=$value',
      parsedData: update,
    );
  }

  /// Clean up resources
  void dispose() {
    _orientationController.close();
    _homePositionController.close();
    _deadzoneController.close();
    _parameterUpdateController.close();
  }
}
