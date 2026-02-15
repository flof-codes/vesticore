import 'dart:typed_data';
import 'package:flutter_test/flutter_test.dart';
import 'package:app/services/binary_packet_parser.dart';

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
  group('BinaryPacketParser', () {
    group('parseOrientationPacket', () {
      test('parses valid orientation packet correctly', () {
        // Create test packet: 9 bytes little-endian
        // timestamp: 1000ms, pitch: 1.5°, roll: -2.3°, yaw: 45.0°
        final data = ByteData(9);
        _encodeTimestamp24(data, 0, 1000);
        data.setInt16(3, _encodeAngle(1.5), Endian.little); // pitch
        data.setInt16(5, _encodeAngle(-2.3), Endian.little); // roll
        data.setInt16(7, _encodeAngle(45.0), Endian.little); // yaw

        final sample = BinaryPacketParser.parseOrientationPacket(
          data.buffer.asUint8List(),
        );

        expect(sample.timestamp, equals(1000));
        expect(sample.pitch, closeTo(1.5, 0.01));
        expect(sample.roll, closeTo(-2.3, 0.01));
        expect(sample.yaw, closeTo(45.0, 0.01));
      });

      test('throws ArgumentError for invalid packet size', () {
        final invalidData = Uint8List(8); // Wrong size

        expect(
          () => BinaryPacketParser.parseOrientationPacket(invalidData),
          throwsArgumentError,
        );
      });

      test('handles extreme values correctly', () {
        final data = ByteData(9);
        _encodeTimestamp24(data, 0, 16777215); // Max 24-bit
        data.setInt16(3, _encodeAngle(-180.0), Endian.little); // Min pitch
        data.setInt16(5, _encodeAngle(180.0), Endian.little); // Max roll
        data.setInt16(7, _encodeAngle(-180.0), Endian.little); // Min yaw

        final sample = BinaryPacketParser.parseOrientationPacket(
          data.buffer.asUint8List(),
        );

        expect(sample.timestamp, equals(16777215));
        expect(sample.pitch, closeTo(-180.0, 0.01));
        expect(sample.roll, closeTo(180.0, 0.01));
        expect(sample.yaw, closeTo(-180.0, 0.01));
      });
    });

    group('parseHomePositionPacket', () {
      test('parses valid home position packet correctly', () {
        // timestamp: 2000ms, pitchOffset: 0.5°, rollOffset: -1.2°, yawOffset: 3.8°
        final data = ByteData(15);
        _encodeTimestamp24(data, 0, 2000);
        data.setInt16(3, _encodeAngle(0.5), Endian.little); // base pitch
        data.setInt16(5, _encodeAngle(-1.2), Endian.little); // base roll
        data.setInt16(7, _encodeAngle(3.8), Endian.little); // base yaw
        data.setInt16(9, 0, Endian.little); // move pitch (unused)
        data.setInt16(11, 0, Endian.little); // move roll (unused)
        data.setInt16(13, 0, Endian.little); // move yaw (unused)

        final sample = BinaryPacketParser.parseHomePositionPacket(
          data.buffer.asUint8List(),
        );

        expect(sample.timestamp, equals(2000));
        expect(sample.pitchOffset, closeTo(0.5, 0.01));
        expect(sample.rollOffset, closeTo(-1.2, 0.01));
        expect(sample.yawOffset, closeTo(3.8, 0.01));
      });

      test('throws ArgumentError for invalid packet size', () {
        final invalidData = Uint8List(14); // Wrong size

        expect(
          () => BinaryPacketParser.parseHomePositionPacket(invalidData),
          throwsArgumentError,
        );
      });

      test('handles zero offsets correctly', () {
        final data = ByteData(15);
        _encodeTimestamp24(data, 0, 1500);
        data.setInt16(3, 0, Endian.little);
        data.setInt16(5, 0, Endian.little);
        data.setInt16(7, 0, Endian.little);
        data.setInt16(9, 0, Endian.little);
        data.setInt16(11, 0, Endian.little);
        data.setInt16(13, 0, Endian.little);

        final sample = BinaryPacketParser.parseHomePositionPacket(
          data.buffer.asUint8List(),
        );

        expect(sample.timestamp, equals(1500));
        expect(sample.pitchOffset, equals(0.0));
        expect(sample.rollOffset, equals(0.0));
        expect(sample.yawOffset, equals(0.0));
      });
    });

    group('parseDeadzonePacket', () {
      test('parses valid deadzone packet correctly', () {
        // timestamp: 3000ms, pitchThreshold: 5.0°, rollThreshold: 7.5°
        final data = ByteData(9);
        _encodeTimestamp24(data, 0, 3000);
        data.setInt16(3, _encodeAngle(5.0), Endian.little);
        data.setInt16(5, _encodeAngle(7.5), Endian.little);
        data.setInt16(7, 0, Endian.little); // yaw threshold (unused)

        final sample = BinaryPacketParser.parseDeadzonePacket(
          data.buffer.asUint8List(),
        );

        expect(sample.timestamp, equals(3000));
        expect(sample.pitchThreshold, closeTo(5.0, 0.01));
        expect(sample.rollThreshold, closeTo(7.5, 0.01));
      });

      test('throws ArgumentError for invalid packet size', () {
        final invalidData = Uint8List(8); // Wrong size

        expect(
          () => BinaryPacketParser.parseDeadzonePacket(invalidData),
          throwsArgumentError,
        );
      });

      test('handles large threshold values correctly', () {
        final data = ByteData(9);
        _encodeTimestamp24(data, 0, 4000);
        data.setInt16(3, _encodeAngle(90.0), Endian.little); // Max threshold
        data.setInt16(5, _encodeAngle(180.0), Endian.little); // Very large threshold
        data.setInt16(7, 0, Endian.little); // yaw threshold (unused)

        final sample = BinaryPacketParser.parseDeadzonePacket(
          data.buffer.asUint8List(),
        );

        expect(sample.timestamp, equals(4000));
        expect(sample.pitchThreshold, closeTo(90.0, 0.01));
        expect(sample.rollThreshold, closeTo(180.0, 0.01));
      });
    });

    group('parseBatchHeader', () {
      test('parses valid batch header correctly', () {
        // marker: 0x42415443 ("BATC"), stream_type: 1, sample_count: 100, total_bytes: 900
        final data = ByteData(13);
        data.setUint32(0, 0x42415443, Endian.little); // Magic marker "BATC"
        data.setUint8(4, 1); // Orientation stream
        data.setUint32(5, 100, Endian.little); // Sample count
        data.setUint32(9, 900, Endian.little); // Total bytes (100 samples × 9 bytes)

        final header = BinaryPacketParser.parseBatchHeader(
          data.buffer.asUint8List(),
        );

        expect(header.marker, equals(0x42415443));
        expect(header.streamType, equals(BatchStreamType.orientation));
        expect(header.sampleCount, equals(100));
        expect(header.totalBytes, equals(900));
      });

      test('throws ArgumentError for invalid packet size', () {
        final invalidData = Uint8List(12); // Wrong size

        expect(
          () => BinaryPacketParser.parseBatchHeader(invalidData),
          throwsArgumentError,
        );
      });

      test('throws ArgumentError for invalid marker', () {
        final data = ByteData(13);
        data.setUint32(0, 0x12345678, Endian.little); // Wrong marker
        data.setUint8(4, 1);
        data.setUint32(5, 100, Endian.little);
        data.setUint32(9, 1600, Endian.little);

        expect(
          () => BinaryPacketParser.parseBatchHeader(data.buffer.asUint8List()),
          throwsArgumentError,
        );
      });

      test('parses all stream types correctly', () {
        final testCases = [
          (1, BatchStreamType.orientation),
          (2, BatchStreamType.homePosition),
          (3, BatchStreamType.deadzone),
          (4, BatchStreamType.metadata),
        ];

        for (final (streamTypeValue, expectedType) in testCases) {
          final data = ByteData(13);
          data.setUint32(0, 0x42415443, Endian.little);
          data.setUint8(4, streamTypeValue);
          data.setUint32(5, 50, Endian.little);
          data.setUint32(9, 450, Endian.little); // 50 samples × 9 bytes

          final header = BinaryPacketParser.parseBatchHeader(
            data.buffer.asUint8List(),
          );
          expect(header.streamType, equals(expectedType));
        }
      });

      test('throws ArgumentError for invalid stream type', () {
        final data = ByteData(13);
        data.setUint32(0, 0x42415443, Endian.little);
        data.setUint8(4, 99); // Invalid stream type
        data.setUint32(5, 100, Endian.little);
        data.setUint32(9, 1600, Endian.little);

        expect(
          () => BinaryPacketParser.parseBatchHeader(data.buffer.asUint8List()),
          throwsArgumentError,
        );
      });

      test('handles edge case values correctly', () {
        final data = ByteData(13);
        data.setUint32(0, 0x42415443, Endian.little);
        data.setUint8(4, 3); // Deadzone stream
        data.setUint32(5, 0, Endian.little); // Zero samples
        data.setUint32(9, 0, Endian.little); // Zero bytes

        final header = BinaryPacketParser.parseBatchHeader(
          data.buffer.asUint8List(),
        );

        expect(header.streamType, equals(BatchStreamType.deadzone));
        expect(header.sampleCount, equals(0));
        expect(header.totalBytes, equals(0));
      });
    });

    group('edge cases and error handling', () {
      test('handles null input gracefully', () {
        expect(
          () => BinaryPacketParser.parseOrientationPacket(Uint8List(0)),
          throwsArgumentError,
        );
      });

      test('handles very small packets gracefully', () {
        final tinyPacket = Uint8List(1);

        expect(
          () => BinaryPacketParser.parseOrientationPacket(tinyPacket),
          throwsArgumentError,
        );
        expect(
          () => BinaryPacketParser.parseHomePositionPacket(tinyPacket),
          throwsArgumentError,
        );
        expect(
          () => BinaryPacketParser.parseDeadzonePacket(tinyPacket),
          throwsArgumentError,
        );
        expect(
          () => BinaryPacketParser.parseBatchHeader(tinyPacket),
          throwsArgumentError,
        );
      });

      test('verifies packet sizes exactly', () {
        // Test oversized packets
        expect(
          () => BinaryPacketParser.parseOrientationPacket(Uint8List(10)),
          throwsArgumentError,
        );
        expect(
          () => BinaryPacketParser.parseHomePositionPacket(Uint8List(16)),
          throwsArgumentError,
        );
        expect(
          () => BinaryPacketParser.parseDeadzonePacket(Uint8List(10)),
          throwsArgumentError,
        );
        expect(
          () => BinaryPacketParser.parseBatchHeader(Uint8List(14)),
          throwsArgumentError,
        );
      });
    });
  });
}
