import 'dart:async';
import 'dart:typed_data';
import 'protocol_types.dart';
import '../debug_service.dart';

/// Handles batch transfer protocol for large data transfers from device.
/// Manages header parsing, data accumulation, and chunk reassembly.
class BatchTransferProcessor {
  static const int _batchMarker = 0x42415443; // "BATC"
  
  // Current batch state
  BatchHeader? _currentHeader;
  final List<int> _buffer = [];
  
  // Stream controller
  final _completedBatchController = StreamController<Map<String, dynamic>>.broadcast();
  
  /// Stream of completed batch transfers
  Stream<Map<String, dynamic>> get completedBatchStream => 
      _completedBatchController.stream;
  
  /// Whether a batch transfer is currently active
  bool get isTransferActive => _currentHeader != null;
  
  /// Current transfer progress (0.0 to 1.0)
  double get currentProgress {
    if (_currentHeader == null) return 0.0;
    return (_buffer.length / _currentHeader!.totalSize).clamp(0.0, 1.0);
  }
  
  /// Process batch data (header or data chunk)
  ProtocolMessage? processBatchData(Uint8List data) {
    // Try to parse as header first
    if (data.length == 13) {
      final header = _tryParseHeader(data);
      if (header != null) {
        return _handleNewHeader(header, data);
      }
    }
    
    // If not a header, treat as data chunk
    if (_currentHeader != null) {
      return _handleDataChunk(data);
    }
    
    // No active transfer and not a valid header
    return null;
  }
  
  BatchHeader? _tryParseHeader(Uint8List data) {
    if (data.length != 13) return null;
    
    final byteData = ByteData.sublistView(data);
    final marker = byteData.getUint32(0, Endian.little);
    
    if (marker != _batchMarker) return null;
    
    // Device sends binary format only:
    // - marker (4 bytes)
    // - stream_type (1 byte): 1=orientation, 2=home, 3=deadzone
    // - sample_count (4 bytes)
    // - total_bytes (4 bytes)
    try {
      final streamTypeValue = byteData.getUint8(4);
      // sampleCount at offset 5-8 is not used in the app, only totalBytes matters
      final totalBytes = byteData.getUint32(9, Endian.little);
      
      // Map device stream type to batch transfer type
      BatchTransferType type;
      switch (streamTypeValue) {
        case 1: // orientation
          type = BatchTransferType.orientation;
          break;
        case 2: // home position
          type = BatchTransferType.homePosition;
          break;
        case 3: // deadzone
          type = BatchTransferType.deadzone;
          break;
        default:
          type = BatchTransferType.unknown;
      }
      
      return BatchHeader(
        type: type,
        totalSize: totalBytes,
      );
    } catch (e) {
      return null;
    }
  }
  
  ProtocolMessage? _handleNewHeader(BatchHeader header, Uint8List rawData) {
    debugService.debug('_handleNewHeader() - type: ${header.type}, totalSize: ${header.totalSize} bytes', category: DebugService.streaming);
    // Reset for new transfer
    _currentHeader = header;
    _buffer.clear();
    
    // No protocol message needed - batch processing is handled via completedBatchStream
    return null;
  }
  
  ProtocolMessage? _handleDataChunk(Uint8List data) {
    // Add to buffer
    _buffer.addAll(data);
    debugService.debug('_handleDataChunk() - added ${data.length} bytes, total: ${_buffer.length}/${_currentHeader!.totalSize}', category: DebugService.streaming);
    
    // Check if transfer is complete
    if (_buffer.length >= _currentHeader!.totalSize) {
      // Transfer complete
      final completedData = Uint8List.fromList(_buffer);
      final header = _currentHeader!;
      
      debugService.debug('Transfer complete! Emitting ${completedData.length} bytes of ${header.type} data to completedBatchStream', category: DebugService.streaming);
      // Emit completed batch
      _completedBatchController.add({
        'type': header.type,
        'data': completedData,
      });
      
      // Reset state
      _currentHeader = null;
      _buffer.clear();
    }
    
    // No protocol message needed - batch processing is handled via completedBatchStream
    return null;
  }
  
  /// Clean up resources
  void dispose() {
    _completedBatchController.close();
  }
}