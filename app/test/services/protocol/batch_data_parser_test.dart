import 'dart:typed_data';
import 'package:flutter_test/flutter_test.dart';
import 'package:app/services/protocol/batch_data_parser.dart';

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
  group('BatchDataParser', () {
    group('parseOrientationBatch', () {
      test('parses single orientation sample correctly', () {
        // Create test data: 1 sample (9 bytes)
        final data = ByteData(9);
        _encodeTimestamp24(data, 0, 1000);
        data.setInt16(3, _encodeAngle(10.5), Endian.little);
        data.setInt16(5, _encodeAngle(-5.2), Endian.little);
        data.setInt16(7, _encodeAngle(180.0), Endian.little);

        final samples = BatchDataParser.parseOrientationBatch(data.buffer.asUint8List());

        expect(samples.length, 1);
        expect(samples[0].timestamp, 1000);
        expect(samples[0].pitch, closeTo(10.5, 0.01));
        expect(samples[0].roll, closeTo(-5.2, 0.01));
        expect(samples[0].yaw, closeTo(180.0, 0.01));
      });
      
      test('parses multiple orientation samples correctly', () {
        // Create test data: 3 samples (27 bytes)
        final data = ByteData(27);

        // Sample 1
        _encodeTimestamp24(data, 0, 1000);
        data.setInt16(3, _encodeAngle(10.0), Endian.little);
        data.setInt16(5, _encodeAngle(20.0), Endian.little);
        data.setInt16(7, _encodeAngle(30.0), Endian.little);

        // Sample 2
        _encodeTimestamp24(data, 9, 2000);
        data.setInt16(12, _encodeAngle(40.0), Endian.little);
        data.setInt16(14, _encodeAngle(50.0), Endian.little);
        data.setInt16(16, _encodeAngle(60.0), Endian.little);

        // Sample 3
        _encodeTimestamp24(data, 18, 3000);
        data.setInt16(21, _encodeAngle(70.0), Endian.little);
        data.setInt16(23, _encodeAngle(80.0), Endian.little);
        data.setInt16(25, _encodeAngle(90.0), Endian.little);

        final samples = BatchDataParser.parseOrientationBatch(data.buffer.asUint8List());

        expect(samples.length, 3);

        expect(samples[0].timestamp, 1000);
        expect(samples[0].pitch, closeTo(10.0, 0.01));
        expect(samples[0].roll, closeTo(20.0, 0.01));
        expect(samples[0].yaw, closeTo(30.0, 0.01));

        expect(samples[1].timestamp, 2000);
        expect(samples[1].pitch, closeTo(40.0, 0.01));

        expect(samples[2].timestamp, 3000);
        expect(samples[2].yaw, closeTo(90.0, 0.01));
      });
      
      test('throws on invalid data length', () {
        final data = Uint8List(10); // Not a multiple of 9

        expect(
          () => BatchDataParser.parseOrientationBatch(data),
          throwsA(isA<ArgumentError>()),
        );
      });
    });
    
    group('parseHomePositionBatch', () {
      test('parses home position samples correctly', () {
        final data = ByteData(30); // 2 samples (15 bytes each)

        // Sample 1
        _encodeTimestamp24(data, 0, 5000);
        data.setInt16(3, _encodeAngle(1.5), Endian.little);
        data.setInt16(5, _encodeAngle(-2.5), Endian.little);
        data.setInt16(7, _encodeAngle(3.5), Endian.little);
        data.setInt16(9, 0, Endian.little);  // move pitch (unused)
        data.setInt16(11, 0, Endian.little); // move roll (unused)
        data.setInt16(13, 0, Endian.little); // move yaw (unused)

        // Sample 2
        _encodeTimestamp24(data, 15, 6000);
        data.setInt16(18, _encodeAngle(-4.5), Endian.little);
        data.setInt16(20, _encodeAngle(5.5), Endian.little);
        data.setInt16(22, _encodeAngle(-6.5), Endian.little);
        data.setInt16(24, 0, Endian.little); // move pitch (unused)
        data.setInt16(26, 0, Endian.little); // move roll (unused)
        data.setInt16(28, 0, Endian.little); // move yaw (unused)

        final samples = BatchDataParser.parseHomePositionBatch(data.buffer.asUint8List());

        expect(samples.length, 2);

        expect(samples[0].timestamp, 5000);
        expect(samples[0].pitchOffset, closeTo(1.5, 0.01));
        expect(samples[0].rollOffset, closeTo(-2.5, 0.01));
        expect(samples[0].yawOffset, closeTo(3.5, 0.01));

        expect(samples[1].timestamp, 6000);
        expect(samples[1].pitchOffset, closeTo(-4.5, 0.01));
      });
    });
    
    group('parseDeadzoneBatch', () {
      test('parses deadzone samples correctly', () {
        final data = ByteData(18); // 2 samples (9 bytes each)

        // Sample 1
        _encodeTimestamp24(data, 0, 7000);
        data.setInt16(3, _encodeAngle(5.0), Endian.little);
        data.setInt16(5, _encodeAngle(5.0), Endian.little);
        data.setInt16(7, 0, Endian.little); // yaw threshold (unused)

        // Sample 2
        _encodeTimestamp24(data, 9, 8000);
        data.setInt16(12, _encodeAngle(3.0), Endian.little);
        data.setInt16(14, _encodeAngle(3.0), Endian.little);
        data.setInt16(16, 0, Endian.little); // yaw threshold (unused)

        final samples = BatchDataParser.parseDeadzoneBatch(data.buffer.asUint8List());

        expect(samples.length, 2);

        expect(samples[0].timestamp, 7000);
        expect(samples[0].pitchThreshold, closeTo(5.0, 0.01));
        expect(samples[0].rollThreshold, closeTo(5.0, 0.01));

        expect(samples[1].timestamp, 8000);
        expect(samples[1].pitchThreshold, closeTo(3.0, 0.01));
        expect(samples[1].rollThreshold, closeTo(3.0, 0.01));
      });
      
      test('throws on invalid data length', () {
        final data = Uint8List(10); // Not a multiple of 9

        expect(
          () => BatchDataParser.parseDeadzoneBatch(data),
          throwsA(isA<ArgumentError>()),
        );
      });
    });
  });
}