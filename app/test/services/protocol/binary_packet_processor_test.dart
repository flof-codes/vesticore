import 'dart:typed_data';
import 'package:flutter_test/flutter_test.dart';
import 'package:app/services/protocol/protocol_types.dart';
import 'package:app/services/protocol/binary_packet_processor.dart';
import 'package:app/models/session/core/orientation_sample.dart';
import 'package:app/models/session/core/home_position_sample.dart';
import 'package:app/models/session/core/deadzone_sample.dart';

/// Helper: Encode 24-bit timestamp into 3-byte array (little-endian)
void _encodeTimestamp24(ByteData data, int offset, int timestamp) {
  data.setUint8(offset, timestamp & 0xFF);
  data.setUint8(offset + 1, (timestamp >> 8) & 0xFF);
  data.setUint8(offset + 2, (timestamp >> 16) & 0xFF);
}

/// Helper: Encode angle (degrees) to int16 centidegrees
int _encodeAngle(double degrees) {
  return (degrees * 100.0).round();
}

void main() {
  group('BinaryPacketProcessor', () {
    late BinaryPacketProcessor processor;
    
    setUp(() {
      processor = BinaryPacketProcessor();
    });
    
    tearDown(() {
      processor.dispose();
    });
    
    test('processes orientation packets correctly', () async {
      final orientationSamples = <OrientationSample>[];
      processor.orientationStream.listen(orientationSamples.add);

      // Create test packet: timestamp=1000, pitch=45.0, roll=30.0, yaw=90.0
      final data = ByteData(9);
      _encodeTimestamp24(data, 0, 1000);
      data.setInt16(3, _encodeAngle(45.0), Endian.little);
      data.setInt16(5, _encodeAngle(30.0), Endian.little);
      data.setInt16(7, _encodeAngle(90.0), Endian.little);

      final result = processor.processBinaryPacket(data.buffer.asUint8List(), BinaryPacketType.orientation);

      // Orientation packets now return null (data flows through stream directly)
      expect(result, isNull);

      await Future.delayed(Duration.zero);

      expect(orientationSamples.length, 1);
      expect(orientationSamples[0].timestamp, 1000);
      expect(orientationSamples[0].pitch, closeTo(45.0, 0.01));
      expect(orientationSamples[0].roll, closeTo(30.0, 0.01));
      expect(orientationSamples[0].yaw, closeTo(90.0, 0.01));
    });
    
    test('processes home position packets correctly', () async {
      final homeSamples = <HomePositionSample>[];
      processor.homePositionStream.listen(homeSamples.add);

      // Create test packet: timestamp=2000, pitch_offset=10.0, roll_offset=20.0, yaw_offset=30.0
      final data = ByteData(15);
      _encodeTimestamp24(data, 0, 2000);
      data.setInt16(3, _encodeAngle(10.0), Endian.little);
      data.setInt16(5, _encodeAngle(20.0), Endian.little);
      data.setInt16(7, _encodeAngle(30.0), Endian.little);
      data.setInt16(9, 0, Endian.little);  // move pitch (unused)
      data.setInt16(11, 0, Endian.little); // move roll (unused)
      data.setInt16(13, 0, Endian.little); // move yaw (unused)

      final result = processor.processBinaryPacket(data.buffer.asUint8List(), BinaryPacketType.homePosition);

      // Home position packets now return null (data flows through stream directly)
      expect(result, isNull);

      await Future.delayed(Duration.zero);

      expect(homeSamples.length, 1);
      expect(homeSamples[0].timestamp, 2000);
      expect(homeSamples[0].pitchOffset, closeTo(10.0, 0.01));
      expect(homeSamples[0].rollOffset, closeTo(20.0, 0.01));
      expect(homeSamples[0].yawOffset, closeTo(30.0, 0.01));
    });
    
    test('processes deadzone packets correctly', () async {
      final deadzoneSamples = <DeadzoneSample>[];
      processor.deadzoneStream.listen(deadzoneSamples.add);

      // Create test packet: timestamp=3000, pitch_threshold=5.0, roll_threshold=7.5
      final data = ByteData(9);
      _encodeTimestamp24(data, 0, 3000);
      data.setInt16(3, _encodeAngle(5.0), Endian.little);
      data.setInt16(5, _encodeAngle(7.5), Endian.little);
      data.setInt16(7, 0, Endian.little); // yaw threshold (unused)

      final result = processor.processBinaryPacket(data.buffer.asUint8List(), BinaryPacketType.deadzone);

      // Deadzone packets now return null (data flows through stream directly)
      expect(result, isNull);

      await Future.delayed(Duration.zero);

      expect(deadzoneSamples.length, 1);
      expect(deadzoneSamples[0].timestamp, 3000);
      expect(deadzoneSamples[0].pitchThreshold, closeTo(5.0, 0.01));
      expect(deadzoneSamples[0].rollThreshold, closeTo(7.5, 0.01));
    });
    
    test('returns null for invalid packet sizes', () {
      // Wrong size for orientation packet
      // Invalid packet size still handled gracefully
      final result = processor.processBinaryPacket(Uint8List(10), BinaryPacketType.orientation);
      expect(result, isNull);
    });
    
    test('handles errors gracefully', () {
      // Invalid data that would cause parsing errors
      // Empty packet handled gracefully
      final result = processor.processBinaryPacket(Uint8List(0), BinaryPacketType.orientation);
      expect(result, isNull);
    });
    
    test('dispose closes all streams', () async {
      var orientationClosed = false;
      var homeClosed = false;
      var deadzoneClosed = false;
      
      processor.orientationStream.listen(
        (_) {},
        onDone: () => orientationClosed = true,
      );
      processor.homePositionStream.listen(
        (_) {},
        onDone: () => homeClosed = true,
      );
      processor.deadzoneStream.listen(
        (_) {},
        onDone: () => deadzoneClosed = true,
      );
      
      processor.dispose();
      await Future.delayed(Duration.zero);
      
      expect(orientationClosed, isTrue);
      expect(homeClosed, isTrue);
      expect(deadzoneClosed, isTrue);
    });
  });
}