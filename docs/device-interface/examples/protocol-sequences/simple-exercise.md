# Simple Exercise Protocol Sequence

This document illustrates the complete communication flow for a basic balance exercise.

## Overview

This example shows the minimal protocol sequence for:

1. Device preparation (calibration, home position)
2. Device configuration and start markers
3. Live data streaming for any enabled streams (orientation, home position, deadzone)
4. Optional batch export of recorded streams followed by metadata and completion markers

## Prerequisites

- Device powered and connected via BLE
- Client subscribed to MESSAGES, ORIENTATION, HOME, DEADZONE, and BATCH characteristics
- BLE MTU negotiated to 512 bytes

## Protocol Sequence

```mermaid
sequenceDiagram
participant App as Client App
      participant Device as VestiCore Device

      Note over App, Device: 1. Device Configuration
      App->>Device: JSON Device Config (COMMANDS)
      Device->>App: "EXERCISE_START" (MESSAGES)

      Note over App, Device: 2. Live Data Streaming (per segment settings)
      par Orientation live stream
          opt streaming.orientation.live
              loop ≤10ms (orientation_output_hz)
                  Device->>App: 9-byte Orientation packet (ORIENTATION)
              end
          end
      and Home live stream
          opt streaming.home.live
              loop ≤100ms (home_max_output_hz)
                  Device->>App: 15-byte Home packet (HOME)
              end
          end
      and Deadzone live stream
          opt streaming.deadzone.live
              loop ≤100ms (deadzone_max_output_hz)
                  Device->>App: 9-byte Deadzone packet (DEADZONE)
              end
          end
      end

      Note over App, Device: 3. Exercise completion
      Note right of Device: Max duration reached or end condition met

      opt Any stream has record:true
          Note over App, Device: 4. Batch export (after live phase)
          loop For each recorded stream type
              Device->>App: 13-byte BatchHeader (BATCH)
              loop Chunked binary payload
                  Device->>App: Stream sample chunk (BATCH)
              end
          end
      end

      Note over App, Device: 5. Metadata
      Device->>App: "METADATA_START" … "# key: value" … "METADATA_END" (MESSAGES)
      Device->>App: "EXERCISE_END" (MESSAGES)
```

## Detailed Command Flow

### 1. Device Configuration

**JSON Configuration** (sent to COMMANDS characteristic):

```json
{
  "name": "Basic Balance",
  "countdown_sec": 3,
  "segments": [
    {
      "max_duration_ms": 30000,
      "audio": {
        "gain": 1.0,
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
      "streaming": {
        "orientation": {
          "live": true,
          "record": false
        }
      }
    }
  ]
}
```

**Device Response**:

```
← EXERCISE_START
```

### 2. Live Data Streams

When a segment enables live streaming, the device emits binary packets on the matching characteristics.

**Orientation Packets** (`ORIENTATION`, up to `orientation_output_hz`): 9 bytes (24-bit timestamp + 3× int16 centidegrees).

**Home Position Packets** (`HOME`, up to `home_max_output_hz`):

15 bytes containing the 24-bit timestamp plus the current home baseline and `home_movement` offset values in centidegrees. Packets are present only when `streaming.home.live` is true.

**Deadzone Packets** (`DEADZONE`, up to `deadzone_max_output_hz`):

9 bytes with the 24-bit timestamp and active pitch/roll/yaw thresholds in centidegrees, emitted when `streaming.deadzone.live` is true.

### 3. Batch Export (Optional)

If any stream has `record: true`, the device exports the buffered samples over the `BATCH` characteristic once the exercise phase ends. Each transfer begins with a 13-byte `BatchHeader` (`BATC` marker, stream type, 32-bit sample count, 32-bit total bytes) followed by MTU-sized chunks until all bytes arrive. Orientation, home, and deadzone recordings are sent sequentially, matching the order shown in the sequence diagram.

### 4. Exercise Completion & Metadata

**Metadata Block** (MESSAGES characteristic):

```
← METADATA_START
← # firmware_version: 1.0.0
← # hardware_version: 1.0.0
← # device_id: ESP001
← # user_id: 789
← # name: Basic Balance
← # description: Simple balance exercise with linear audio feedback
← # exercise_config_json: {"name":"Basic Balance","segments":[...]}
← # actual_duration_ms: 30000
← # home_position_pitch: 0.123
← # home_position_roll: -0.045
← # home_position_yaw: 0.002
← METADATA_END
← EXERCISE_END
```

## Error Handling

### Invalid JSON Device Configuration

**Command**: Malformed JSON

```json
{
  "name": "Test",
  "segments": [
    {
      "max_duration_ms": "invalid"
    }
  ]
}
```

**Device Response (MESSAGES Characteristic)**:

```
error: Invalid value for max_duration_ms: must be > 0
```

### Exercise Already Running

```json
{
  "name": "Test",
  "segments": [
    {
      "max_duration_ms": "invalid"
    }
  ]
}
```

**Response:**

```
error: Exercise currently running.
```

## Variations

### With Batch Recording

Add to streaming configuration:

```json
"streaming": {
  "orientation": {
    "live": true,
    "record": true
  }
}
```

**Additional Protocol Steps**:

1. After the live streaming phase, the device sends batch data via the BATCH characteristic (BatchHeader + payload chunks)
2. Once all batches finish, the metadata block and EXERCISE_END markers follow on MESSAGES

### With End Conditions

Add early termination:

```json
"end_conditions": [
  {
    "type": "stability",
    "params": {
      "ema_tc_ms": 10000,
      "pitch_threshold_deg": 0.5,
      "roll_threshold_deg": 0.5
    }
  }
]
```

**Protocol Impact**:

- Exercise may end before max_duration_ms
- Metadata includes actual duration and termination reason
- Same completion sequence (METADATA_START → ... → EXERCISE_END)
