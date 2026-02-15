# Device Interface Documentation

This documentation defines the complete interface between the vestibular training device and client applications. It provides machine-readable specifications, comprehensive examples, and implementation guidelines for integrating with the device.

## Overview

The VestiCore device uses a multi-layered communication protocol:

- **Device Configuration**: JSON-based device configuration with comprehensive validation
- **Command Interface**: Text-based commands for device control and parameter management
- **Data Streaming**: Binary protocols for real-time and batch data transmission
- **BLE Transport**: Bluetooth Low Energy with chunking support for reliable communication

## Table of Contents

### Core Documentation

- **[Device Configuration](device-config.md)** - Complete JSON schema for device configuration
- **[Streaming Protocol](streaming-protocol.md)** - Binary data transmission and lifecycle management
- **[Command Reference](command-reference.md)** - All device commands with examples and responses

### Machine-Readable Specifications

- **[device-config.schema.json](device-config.schema.json)** - JSON Schema for validation and tooling

### Examples and Templates

- **[examples/](examples/)** - Sample configurations and protocol sequences
  - **[device-configs/](examples/device-configs/)** - Ready-to-use device configuration JSON files
  - **[protocol-sequences/](examples/protocol-sequences/)** - Communication flow examples

## Quick Start

### 1. Device Connection

**BLE Service UUID**: `12345678-1234-5678-1234-56789abcdef0`
**BLE Device Name**: `VestiCore-{device_id}` (e.g., "VestiCore-ESP001")

- The `device_id` is a unique identifier configured in device firmware
- Used for BLE advertising name to distinguish multiple devices
- Also appears in exercise metadata for data tracking

**Characteristics**: See [streaming-protocol.md](streaming-protocol.md#ble-characteristics) for complete characteristic UUID table and usage patterns

### 2. Basic Device Configuration Workflow

Send the following JSON payload to the `COMMANDS` characteristic to configure and start the device:

```json
{
  "name": "Basic Balance",
  "countdown_sec": 3,
  "segments": [
    {
      "max_duration_ms": 30000,
      "audio": {
        "gain": 1.5,
        "frequency": {
          "inputs": [{ "axis": "pitch" }]
        },
        "stereo_balance": {
          "inputs": [{ "axis": "roll" }]
        },
        "amplitude": {
          "inputs": [{ "axis": "pitch" }, { "axis": "roll" }]
        }
      },
      "streaming": { "orientation": { "live": true, "record": true } }
    }
  ]
}
```

Once accepted, the device will automatically:

- Perform the 3-second countdown
- Capture the home position
- Start the exercise with the supplied settings
- Emit EXERCISE_START/END markers on the MESSAGES characteristic and stream orientation data when enabled

Optional runtime adjustments can then be issued while the segment is active:

```bash
set volume 0.8
```

### 3. Live Parameter Updates

```bash
# Audio settings (can be updated during exercise)
set volume 0.8
set audio.frequency.base_hz 440

# Query current settings
get all
```

## Version Compatibility Matrix

| Device Firmware | Schema Version | Breaking Changes |
| --------------- | -------------- | ---------------- |
| v1.0.0          | v1.0           | Initial release  |

## Implementation Guidelines

### Device Configuration

1. **Validation**: Use `device-config.schema.json` for client-side validation
2. **Required Fields**: Only `segments` array is mandatory
3. **Size Limits**:
   - JSON configs >512 bytes are automatically chunked via BLE MTU
   - Maximum recommended size: 4KB for reliable transmission
4. **Defaults**: All optional fields have sensible defaults

### Data Streaming

1. **Live Streams**: 9-byte orientation packets at configurable rate (default 100Hz output, 100Hz BLE, up to 200Hz)
2. **Batch Export**: Complete datasets after exercise completion
3. **Rate Configuration**: All rates configurable via `timing` section (see `streaming-protocol.md` for safe combinations)
4. **Buffer Management**: Client must handle chunked batch transfers

### Error Handling

1. **Command Errors**: JSON responses via MESSAGES characteristic
2. **Validation**: Schema validation prevents most configuration errors
3. **Recovery**: `stop` and `reset` commands always available
4. **Diagnostics**: `status` and `info` commands for troubleshooting

### Binary Protocol Efficiency

- **Orientation**: 16 bytes vs 50+ bytes text (68% reduction)
- **Little-endian**: Direct memory mapping on ARM processors
- **Packed Structures**: No padding, optimal BLE MTU usage

## Security Considerations

### Data Integrity

- **Schema Validation**: JSON structure validation before execution
- **Parameter Bounds**: All values validated against safe ranges

### Access Control

- **BLE Pairing**: Secure device pairing required
- **Command Authorization**: No authentication beyond BLE pairing
- **Data Privacy**: All processing on-device, no cloud dependency

## Troubleshooting

### Common Issues

| Issue                 | Symptom                            | Solution                                       |
| --------------------- | ---------------------------------- | ---------------------------------------------- |
| JSON too large        | Transmission errors                | Keep JSON <4KB; configs >512B auto-chunked    |
| No data streaming     | Live stream enabled but no packets | Check streaming configuration in JSON          |
| Connection drops      | BLE disconnections                 | Check MTU negotiation and chunk handling       |
| Frequency instability | System crashes                     | Reduce frequencies from defaults |

### Debug Commands

```bash
status   # Current system state
info     # Hardware status
z        # Performance timing report
get all  # All parameter values
```

### Log Analysis

- **MESSAGES**: Protocol lifecycle and errors
- **Serial Output**: Detailed system logs at 921600 baud
- **Timing Report**: Core utilization and bottleneck identification

---

_This documentation is maintained as part of the VestiCore open-source vestibular training platform._
