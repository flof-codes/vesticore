import 'dart:async';
import 'dart:convert';
import 'package:flutter/foundation.dart';
import 'package:universal_ble/universal_ble.dart' as uble;

// New streaming architecture
import 'streaming/device_streams.dart';
import '../models/session/core/orientation_sample.dart' as session;
import '../models/session/core/home_position_sample.dart' as session;
import '../models/session/core/deadzone_sample.dart' as session;

// Protocol package imports
import 'protocol/protocol_types.dart';
import 'protocol/protocol_message_router.dart';
import 'protocol/metadata_parser.dart';
import 'debug_service.dart';
import 'protocol/binary_packet_processor.dart';
import 'protocol/batch_transfer_processor.dart';
import 'protocol/protocol_handlers/exercise_marker_handler.dart';
import 'protocol/protocol_handlers/phase_marker_handler.dart';
import 'protocol/protocol_handlers/metadata_block_handler.dart';
import 'protocol/protocol_handlers/metadata_line_handler.dart';
import 'protocol/batch_data_parser.dart';

/// Refactored BLE Service focusing on BLE operations with protocol parsing delegated
///
/// Protocol parsing is delegated to dedicated processors.
/// Messages are routed through ProtocolMessageRouter.
/// See lib/services/protocol/README.md for architecture details.
class BleService {
  static const String serviceUuid = "12345678-1234-5678-1234-56789abcdef0";
  static const String messagesCharUuid = "12345678-1234-5678-1234-56789abcdef1";
  static const String commandsCharUuid = "12345678-1234-5678-1234-56789abcdef2";
  static const String orientationCharUuid = "12345678-1234-5678-1234-56789abcdef3";
  static const String homeCharUuid = "12345678-1234-5678-1234-56789abcdef4";
  static const String deadzoneCharUuid = "12345678-1234-5678-1234-56789abcdef5";
  static const String batchCharUuid = "12345678-1234-5678-1234-56789abcdef6";

  // BLE state
  uble.BleDevice? _connectedDevice;
  uble.BleCharacteristic? _messagesCharacteristic;
  uble.BleCharacteristic? _commandsCharacteristic;

  // Line accumulator for MESSAGES characteristic (handles BLE chunking)
  final StringBuffer _messagesLineAccumulator = StringBuffer();

  // Subscriptions
  StreamSubscription<Uint8List>? _messagesSubscription;
  StreamSubscription<Uint8List>? _orientationSubscription;
  StreamSubscription<Uint8List>? _homeSubscription;
  StreamSubscription<Uint8List>? _deadzoneSubscription;
  StreamSubscription<Uint8List>? _batchSubscription;
  StreamSubscription<bool>? _connectionStateSubscription;

  final _connectionStateController = StreamController<bool>.broadcast();

  // New streaming architecture
  late final DeviceStreams _deviceStreams;

  // Protocol processors
  late final ProtocolMessageRouter _messageRouter;
  late final MetadataParser _metadataParser;
  late final BinaryPacketProcessor _binaryProcessor;
  late final BatchTransferProcessor _batchProcessor;

  BleService() {
    // Initialize new streaming architecture
    _deviceStreams = DeviceStreams();

    // Initialize protocol processors
    _messageRouter = ProtocolMessageRouter();
    _metadataParser = MetadataParser();
    _binaryProcessor = BinaryPacketProcessor();
    _batchProcessor = BatchTransferProcessor();

    // Register protocol handlers
    _messageRouter.registerHandler(PhaseMarkerHandler());
    _messageRouter.registerHandler(ExerciseMarkerHandler());
    _messageRouter.registerHandler(MetadataBlockHandler());
    _messageRouter.registerHandler(MetadataLineHandler());

    // Wire up protocol processing
    _setupProtocolWiring();
  }

  // Expose DeviceStreams for data access
  DeviceStreams get deviceStreams => _deviceStreams;

  // Public getters
  Stream<bool> get connectionStateStream => _connectionStateController.stream;

  // Forward parameter updates from binary processor
  Stream<Map<String, dynamic>> get parameterUpdateStream =>
      _binaryProcessor.parameterUpdateStream;

  bool get isConnected =>
      _connectedDevice != null &&
      _messagesCharacteristic != null &&
      _commandsCharacteristic != null;

  uble.BleDevice? get connectedDevice => _connectedDevice;

  // Setup protocol wiring
  void _setupProtocolWiring() {
    // Note: Unhandled messages are now handled by ProtocolMessageRouter.processMessage()
    // returning console-type ProtocolMessages, so no separate unhandled stream needed

    // Wire up metadata parser to streaming service
    _metadataParser.modeTransitionStream.listen((transition) {
      // Mode transitions are now properly parsed ModeTransition objects

      // Forward parsed transitions to DeviceStreams
      _deviceStreams.addModeTransition(transition);
    });

    // Forward completed metadata blocks to new streaming service
    _metadataParser.completedMetadataStream.listen((metadata) {
      if (_deviceStreams.isExerciseActive) {
        _deviceStreams.addMetadata(metadata);
      }
    });

    // Wire up binary processor streams
    _binaryProcessor.orientationStream.listen((sample) {
      if (_deviceStreams.isExerciseActive) {
        _deviceStreams.addLiveOrientationSample(
          session.OrientationSample(
            timestamp: sample.timestamp,
            pitch: sample.pitch,
            roll: sample.roll,
            yaw: sample.yaw,
          ),
        );
      }
    });

    _binaryProcessor.homePositionStream.listen((sample) {
      if (_deviceStreams.isExerciseActive) {
        _deviceStreams.addLiveHomePositionSample(
          session.HomePositionSample(
            timestamp: sample.timestamp,
            pitchOffset: sample.pitchOffset,
            rollOffset: sample.rollOffset,
            yawOffset: sample.yawOffset,
            movePitchOffset: sample.movePitchOffset,
            moveRollOffset: sample.moveRollOffset,
            moveYawOffset: sample.moveYawOffset,
          ),
        );
      }
    });

    _binaryProcessor.deadzoneStream.listen((sample) {
      if (_deviceStreams.isExerciseActive) {
        _deviceStreams.addLiveDeadzoneSample(
          session.DeadzoneSample(
            timestamp: sample.timestamp,
            pitchThreshold: sample.pitchThreshold,
            rollThreshold: sample.rollThreshold,
          ),
        );
      }
    });

    // Wire up batch processor
    _batchProcessor.completedBatchStream.listen((batch) {
      final type = batch['type'] as BatchTransferType;
      final data = batch['data'] as Uint8List;
      // Batch processor completed - type and data size available in variables

      switch (type) {
        case BatchTransferType.orientation:
          try {
            final samples = BatchDataParser.parseOrientationBatch(data);
            // Successfully parsed orientation samples from batch data
            // Send to DeviceStreams (converted to session model)
            final sessionSamples = samples
                .map(
                  (s) => session.OrientationSample(
                    timestamp: s.timestamp,
                    pitch: s.pitch,
                    roll: s.roll,
                    yaw: s.yaw,
                  ),
                )
                .toList();
            // Send samples to DeviceStreams
            _deviceStreams.addBatchOrientationData(sessionSamples);
          } catch (e) {
            debugService.error('Error parsing orientation batch: $e', category: DebugService.ble);
          }
          break;
        case BatchTransferType.homePosition:
          try {
            final samples = BatchDataParser.parseHomePositionBatch(data);
            // Successfully parsed home position samples from batch data
            // Send to DeviceStreams
            final sessionSamples = samples
                .map(
                  (s) => session.HomePositionSample(
                    timestamp: s.timestamp,
                    pitchOffset: s.pitchOffset,
                    rollOffset: s.rollOffset,
                    yawOffset: s.yawOffset,
                    movePitchOffset: s.movePitchOffset,
                    moveRollOffset: s.moveRollOffset,
                    moveYawOffset: s.moveYawOffset,
                  ),
                )
                .toList();
            // Send samples to DeviceStreams
            _deviceStreams.addBatchHomePositionData(sessionSamples);
          } catch (e) {
            debugService.error('Error parsing home position batch: $e', category: DebugService.ble);
          }
          break;
        case BatchTransferType.deadzone:
          try {
            final samples = BatchDataParser.parseDeadzoneBatch(data);
            // Successfully parsed deadzone samples from batch data
            // Send to DeviceStreams
            final sessionSamples = samples
                .map(
                  (s) => session.DeadzoneSample(
                    timestamp: s.timestamp,
                    pitchThreshold: s.pitchThreshold,
                    rollThreshold: s.rollThreshold,
                  ),
                )
                .toList();
            // Send samples to DeviceStreams
            _deviceStreams.addBatchDeadzoneData(sessionSamples);
          } catch (e) {
            debugService.error('Error parsing deadzone batch: $e', category: DebugService.ble);
          }
          break;
        case BatchTransferType.unknown:
          debugService.warning('Received unknown batch transfer type', category: DebugService.ble);
          break;
      }
    });
  }

  // Scan for BLE devices
  Stream<uble.BleDevice> scanForDevices() {
    uble.UniversalBle.startScan(
      scanFilter: uble.ScanFilter(withServices: [serviceUuid]),
    );
    // Stop scan after 10 seconds
    Future.delayed(const Duration(seconds: 10), () {
      uble.UniversalBle.stopScan();
    });
    return uble.UniversalBle.scanStream;
  }

  // Stop scanning
  void stopScan() {
    uble.UniversalBle.stopScan();
  }

  // Connect to device
  Future<void> connectToDevice(uble.BleDevice device) async {
    _connectedDevice = device;

    try {
      await device.connect();

      // Discover services (returns list directly)
      final services = await device.discoverServices();

      // Setup characteristics FIRST before emitting connection state
      // This ensures _commandsCharacteristic is ready when commands are sent
      await _setupCharacteristics(services);

      // Subscribe to connection state AFTER characteristics are ready
      // This handles future disconnections/reconnections
      _connectionStateSubscription = device.connectionStream.listen((isConnected) {
        _connectionStateController.add(isConnected);

        if (!isConnected) {
          _handleDisconnection();
        }
      });

      // Manually emit connected state now that characteristics are ready
      _connectionStateController.add(true);
    } catch (e) {
      _connectedDevice = null;
      rethrow;
    }
  }

  // Setup characteristics
  Future<void> _setupCharacteristics(List<uble.BleService> services) async {
    for (final service in services) {
      if (service.uuid.toLowerCase() != serviceUuid.toLowerCase()) {
        continue;
      }

      for (final char in service.characteristics) {
        final charUuid = char.uuid.toLowerCase();

        if (charUuid == messagesCharUuid.toLowerCase()) {
          _messagesCharacteristic = char;
          await _setupTxNotifications(char);
        } else if (charUuid == commandsCharUuid.toLowerCase()) {
          _commandsCharacteristic = char;
        } else if (charUuid == orientationCharUuid.toLowerCase()) {
          await _setupDataNotifications(char);
        } else if (charUuid == homeCharUuid.toLowerCase()) {
          await _setupHomeNotifications(char);
        } else if (charUuid == deadzoneCharUuid.toLowerCase()) {
          await _setupDeadzoneNotifications(char);
        } else if (charUuid == batchCharUuid.toLowerCase()) {
          await _setupBatchNotifications(char);
        }
      }
    }
  }

  // TX characteristic (text protocol)
  Future<void> _setupTxNotifications(uble.BleCharacteristic char) async {
    _messagesSubscription = char.onValueReceived.listen((value) {
      try {
        // Decode the chunk
        final chunk = utf8.decode(value);

        // Add to accumulator
        _messagesLineAccumulator.write(chunk);

        // Get accumulated content
        final accumulated = _messagesLineAccumulator.toString();

        // Split by newlines to find complete lines
        final lines = accumulated.split('\n');

        // Process all complete lines (all but the last if no trailing newline)
        final linesToProcess = accumulated.endsWith('\n')
            ? lines.length -
                  1 // Last element is empty string after final \n
            : lines.length - 1; // Last element is incomplete line

        for (int i = 0; i < linesToProcess; i++) {
          final completeLine = lines[i];
          if (completeLine.isNotEmpty) {
            final protocolMessage = _messageRouter.processMessage(completeLine);
            if (protocolMessage != null) {
              _handleProtocolMessage(protocolMessage);
            }
          }
        }

        // Clear accumulator and keep any incomplete line
        _messagesLineAccumulator.clear();
        if (!accumulated.endsWith('\n') && lines.isNotEmpty) {
          // Keep the incomplete last line for next chunk
          _messagesLineAccumulator.write(lines.last);
        }
      } catch (e) {
        // Log error but don't crash
        // Silently ignore TX processing errors to avoid console spam
      }
    });

    await char.notifications.subscribe();
  }

  // Handle protocol messages
  void _handleProtocolMessage(ProtocolMessage message) {
    // Route metadata messages to MetadataParser (which forwards to both streaming systems)
    if (message.type == ProtocolMessageType.metadataStart ||
        message.type == ProtocolMessageType.metadataEnd ||
        message.type == ProtocolMessageType.metadataLine) {
      _metadataParser.processProtocolMessage(message);
      // MetadataParser will emit parsed metadata to both streaming services via completedMetadataStream
    } else {
      // Non-metadata messages go directly to streaming system
      _deviceStreams.processProtocolMessage(message);
    }
  }

  // Setup binary characteristic notifications
  Future<void> _setupDataNotifications(uble.BleCharacteristic char) async {
    _orientationSubscription = char.onValueReceived.listen((value) {
      final data = Uint8List.fromList(value);

      // Determine packet type based on size and content
      // Parameter updates: 6 bytes starting with 0xFF marker
      // Orientation packets: 9 bytes (compressed format with 24-bit timestamp + int16 centidegrees)
      BinaryPacketType packetType;

      if (data.length == 6 && data[0] == 0xFF) {
        packetType = BinaryPacketType.parameterUpdate;
      } else if (data.length == 9) {
        packetType = BinaryPacketType.orientation;
      } else {
        return;
      }

      _binaryProcessor.processBinaryPacket(data, packetType);
    });
    await char.notifications.subscribe();
  }

  Future<void> _setupHomeNotifications(uble.BleCharacteristic char) async {
    _homeSubscription = char.onValueReceived.listen((value) {
      _binaryProcessor.processBinaryPacket(
        Uint8List.fromList(value),
        BinaryPacketType.homePosition,
      );
    });
    await char.notifications.subscribe();
  }

  Future<void> _setupDeadzoneNotifications(uble.BleCharacteristic char) async {
    _deadzoneSubscription = char.onValueReceived.listen((value) {
      _binaryProcessor.processBinaryPacket(
        Uint8List.fromList(value),
        BinaryPacketType.deadzone,
      );
    });
    await char.notifications.subscribe();
  }

  Future<void> _setupBatchNotifications(uble.BleCharacteristic char) async {
    _batchSubscription = char.onValueReceived.listen((value) {
      final protocolMessage = _batchProcessor.processBatchData(
        Uint8List.fromList(value),
      );
      if (protocolMessage != null) {
        _handleProtocolMessage(protocolMessage);
      }
    });
    await char.notifications.subscribe();
  }

  // Send raw command with automatic chunking for large payloads
  Future<bool> sendRawCommand(String command) async {
    if (!isConnected || _commandsCharacteristic == null) {
      return false;
    }

    try {
      final bytes = utf8.encode('$command\n'); // Add newline terminator

      // Use conservative chunk size to match original implementation
      const maxChunkSize = 512;

      if (bytes.length <= maxChunkSize) {
        // Small payload - send directly
        await _commandsCharacteristic!.write(bytes);
      } else {
        // Large payload - send in chunks without markers
        // Device will reassemble based on newline termination
        final chunks = <List<int>>[];
        for (int i = 0; i < bytes.length; i += maxChunkSize) {
          final end = (i + maxChunkSize > bytes.length)
              ? bytes.length
              : i + maxChunkSize;
          chunks.add(bytes.sublist(i, end));
        }

        for (int i = 0; i < chunks.length; i++) {
          // Send raw chunks - device handles line assembly
          await _commandsCharacteristic!.write(chunks[i]);
          // Use longer delay between chunks for reliability
          await Future.delayed(const Duration(milliseconds: 100));
        }
      }

      return true;
    } catch (e) {
      return false;
    }
  }

  // Check connection state
  Future<bool> checkConnectionState() async {
    if (_connectedDevice == null) return false;

    try {
      final state = await _connectedDevice!.connectionState;
      return state == uble.BleConnectionState.connected;
    } catch (e) {
      return false;
    }
  }

  // Disconnect
  Future<void> disconnect() async {
    await _cleanup();
  }

  // Handle disconnection
  void _handleDisconnection() {
    // Clear line accumulator to prevent carryover between connections
    _messagesLineAccumulator.clear();
    _cleanup();
  }

  // Cleanup
  Future<void> _cleanup() async {
    // Disconnect device
    if (_connectedDevice != null) {
      try {
        await _connectedDevice!.disconnect();
      } catch (e) {
        // Ignore disconnect errors - device may already be disconnected
      }
    }

    // Cancel subscriptions
    await _messagesSubscription?.cancel();
    await _orientationSubscription?.cancel();
    await _homeSubscription?.cancel();
    await _deadzoneSubscription?.cancel();
    await _batchSubscription?.cancel();
    await _connectionStateSubscription?.cancel();

    // Clear state
    _connectedDevice = null;
    _messagesCharacteristic = null;
    _commandsCharacteristic = null;

    _messagesSubscription = null;
    _orientationSubscription = null;
    _homeSubscription = null;
    _deadzoneSubscription = null;
    _batchSubscription = null;
    _connectionStateSubscription = null;
  }

  void dispose() {
    _cleanup();
    _connectionStateController.close();
    _messageRouter.dispose();
    _metadataParser.dispose();
    _binaryProcessor.dispose();
    _batchProcessor.dispose();
    _deviceStreams.dispose();
  }
}
