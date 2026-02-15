import 'package:flutter/material.dart';
import 'package:universal_ble/universal_ble.dart' as uble;
import 'package:permission_handler/permission_handler.dart';
import 'dart:async';
import 'dart:math' as math;
import '../../services/ble_service.dart';
import '../../mixins/stream_mixin.dart';
import '../../services/debug_service.dart';

class ConnectionWidget extends StatefulWidget {
  final Function(BleService bleService) onConnectionSuccess;
  final VoidCallback? onCancel;
  final BleService bleService;

  const ConnectionWidget({
    super.key,
    required this.onConnectionSuccess,
    required this.bleService,
    this.onCancel,
  });

  @override
  State<ConnectionWidget> createState() => _ConnectionWidgetState();
}

class _ConnectionWidgetState extends State<ConnectionWidget> with StreamMixin {
  late BleService _bleService;
  final List<uble.BleDevice> _scanResults = [];
  bool _isScanning = false;
  bool _isConnecting = false;

  @override
  void initState() {
    super.initState();
    _bleService = widget.bleService;
    _checkPermissions();
  }

  Future<void> _checkPermissions() async {
    try {
      // Request BLE permissions (skip on platforms that don't support it)
      Map<Permission, PermissionStatus> statuses = await [
        Permission.bluetooth,
        Permission.bluetoothScan,
        Permission.bluetoothConnect,
        Permission.location,
      ].request();

      // Check if all permissions are granted
      bool allGranted = statuses.values.every((status) => status.isGranted);
      if (!allGranted) {
        if (mounted) {
          ScaffoldMessenger.of(context).showSnackBar(
            const SnackBar(
              content: Text('Bluetooth permissions are required for this app'),
            ),
          );
        }
      }
    } catch (e) {
      debugService.error('Permission check failed (probably unsupported platform): $e', category: DebugService.ble);
      // Continue anyway - might be desktop platform
    }
  }

  void _startScan() async {
    // Check if Bluetooth is available and enabled
    try {
      final bleState = await uble.UniversalBle.getBluetoothAvailabilityState();

      if (bleState == uble.AvailabilityState.unsupported) {
        if (mounted) {
          ScaffoldMessenger.of(context).showSnackBar(
            const SnackBar(content: Text('Bluetooth not available on this device')),
          );
        }
        return;
      }

      if (bleState != uble.AvailabilityState.poweredOn) {
        if (mounted) {
          ScaffoldMessenger.of(context).showSnackBar(
            const SnackBar(content: Text('Please turn on Bluetooth')),
          );
        }
        return;
      }
    } catch (e) {
      // Availability check may fail on some platforms - proceed to scan anyway
      debugService.error('BLE availability check failed: $e', category: DebugService.ble);
    }

    setState(() {
      _isScanning = true;
      _scanResults.clear();
    });

    debugService.info('Starting BLE scan...', category: DebugService.ble);
    try {
      // Cancel any existing scan subscriptions
      cancelAllSubscriptions();

      listenToStream(
        _bleService.scanForDevices(),
        (uble.BleDevice device) {
          // Filter to only show VestiCore devices
          final deviceName = device.name;
          if (deviceName == null || !deviceName.startsWith('VestiCore-')) {
            return;
          }

          debugService.info('VestiCore Device: ${device.name} - ${device.deviceId}', category: DebugService.ble);

          if (mounted) {
            setState(() {
              // Deduplicate by deviceId
              final existingIndex = _scanResults.indexWhere(
                (d) => d.deviceId == device.deviceId,
              );
              if (existingIndex >= 0) {
                _scanResults[existingIndex] = device;
              } else {
                _scanResults.add(device);
              }
            });
          }
        },
        onDone: () {
          debugService.info('BLE scan completed', category: DebugService.ble);
          if (mounted) {
            setState(() {
              _isScanning = false;
            });
          }
        },
        onError: (error) {
          debugService.error('BLE scan error: $error', category: DebugService.ble);
          if (mounted) {
            ScaffoldMessenger.of(context).showSnackBar(
              SnackBar(content: Text('Scan error: $error')),
            );
            setState(() {
              _isScanning = false;
            });
          }
        },
      );
    } catch (e) {
      debugService.error('Failed to start scan: $e', category: DebugService.ble);
      if (mounted) {
        ScaffoldMessenger.of(context).showSnackBar(
          SnackBar(content: Text('Failed to start scan: $e')),
        );
        setState(() {
          _isScanning = false;
        });
      }
    }
  }

  void _stopScan() {
    _bleService.stopScan();
    cancelAllSubscriptions();
    if (mounted) {
      setState(() {
        _isScanning = false;
      });
    }
  }

  Future<void> _connectToDevice(uble.BleDevice device) async {
    setState(() {
      _isConnecting = true;
    });

    bool connected = false;
    try {
      await _bleService.connectToDevice(device);
      connected = true;
    } catch (e) {
      connected = false;
    }

    if (mounted) {
      setState(() {
        _isConnecting = false;
      });

      if (connected) {
        // Connection successful - call the callback
        widget.onConnectionSuccess(_bleService);
      } else {
        ScaffoldMessenger.of(context).showSnackBar(
          const SnackBar(content: Text('Failed to connect to device')),
        );
      }
    }
  }

  @override
  Widget build(BuildContext context) {
    return Card(
      margin: const EdgeInsets.all(16),
      child: Padding(
        padding: const EdgeInsets.all(16),
        child: Column(
          mainAxisSize: MainAxisSize.min,
          crossAxisAlignment: CrossAxisAlignment.stretch,
          children: [
            // Header
            Row(
              mainAxisAlignment: MainAxisAlignment.spaceBetween,
              children: [
                const Text(
                  'Connect to Device',
                  style: TextStyle(
                    fontSize: 20,
                    fontWeight: FontWeight.bold,
                  ),
                ),
                if (widget.onCancel != null)
                  IconButton(
                    icon: const Icon(Icons.close),
                    onPressed: widget.onCancel,
                  ),
              ],
            ),
            const SizedBox(height: 16),

            // Scan button
            ElevatedButton(
              onPressed: _isConnecting ? null : (_isScanning ? _stopScan : _startScan),
              style: ElevatedButton.styleFrom(
                minimumSize: const Size(double.infinity, 50),
                backgroundColor: Colors.blue,
                foregroundColor: Colors.white,
              ),
              child: Text(_isScanning ? 'Stop Scanning' : 'Start Scanning for VestiCore Devices'),
            ),

            const SizedBox(height: 16),

            // Scanning indicator
            if (_isScanning)
              const Column(
                children: [
                  LinearProgressIndicator(),
                  SizedBox(height: 8),
                  Text('Scanning for devices...'),
                  SizedBox(height: 16),
                ],
              ),

            // Connecting indicator
            if (_isConnecting)
              const Column(
                children: [
                  CircularProgressIndicator(),
                  SizedBox(height: 8),
                  Text('Connecting to device...'),
                  SizedBox(height: 16),
                ],
              ),

            // Device list
            if (_scanResults.isNotEmpty && !_isConnecting) ...[
              const Text(
                'Available Devices:',
                style: TextStyle(
                  fontSize: 16,
                  fontWeight: FontWeight.w600,
                ),
              ),
              const SizedBox(height: 8),
              SizedBox(
                height: math.min(300, _scanResults.length * 80.0),
                child: ListView.builder(
                  shrinkWrap: true,
                  itemCount: _scanResults.length,
                  itemBuilder: (context, index) {
                    final device = _scanResults[index];
                    final name = device.name ?? 'Unknown Device';
                    final rssi = device.rssi ?? 0;

                    return Card(
                      margin: const EdgeInsets.only(bottom: 8),
                      child: ListTile(
                        title: Text(
                          name,
                          style: const TextStyle(fontWeight: FontWeight.w600),
                        ),
                        subtitle: Column(
                          crossAxisAlignment: CrossAxisAlignment.start,
                          children: [
                            Text(
                              device.deviceId,
                              style: TextStyle(
                                color: Colors.grey[600],
                                fontSize: 12,
                              ),
                            ),
                            Text(
                              'Signal: $rssi dBm',
                              style: TextStyle(
                                color: rssi > -70 ? Colors.green : Colors.orange,
                                fontSize: 12,
                                fontWeight: FontWeight.w500,
                              ),
                            ),
                          ],
                        ),
                        leading: Icon(
                          Icons.bluetooth,
                          color: rssi > -70 ? Colors.blue : Colors.grey,
                        ),
                        trailing: const Icon(Icons.arrow_forward_ios),
                        onTap: () => _connectToDevice(device),
                      ),
                    );
                  },
                ),
              ),
            ],

            // No devices found message
            if (!_isScanning && !_isConnecting && _scanResults.isEmpty) ...[
              const SizedBox(height: 16),
              Container(
                padding: const EdgeInsets.all(16),
                decoration: BoxDecoration(
                  color: Colors.grey[100],
                  borderRadius: BorderRadius.circular(8),
                ),
                child: const Column(
                  children: [
                    Icon(
                      Icons.bluetooth_searching,
                      size: 48,
                      color: Colors.grey,
                    ),
                    SizedBox(height: 8),
                    Text(
                      'No VestiCore devices found',
                      style: TextStyle(
                        fontSize: 16,
                        color: Colors.grey,
                      ),
                    ),
                    SizedBox(height: 4),
                    Text(
                      'Make sure your device is powered on and in pairing mode',
                      textAlign: TextAlign.center,
                      style: TextStyle(
                        fontSize: 12,
                        color: Colors.grey,
                      ),
                    ),
                  ],
                ),
              ),
            ],
          ],
        ),
      ),
    );
  }

  @override
  void dispose() {
    // StreamMixin automatically handles subscription disposal
    _bleService.stopScan();
    super.dispose();
  }
}
