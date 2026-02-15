# Complex Program Protocol Sequence

This document illustrates the complete communication flow for a multi-segment program with batch data collection and comprehensive metadata.

## Overview

This example demonstrates:

1. Multi-segment exercise repeated three times with distinct streaming per segment
2. Audio cues (440Hz / 880Hz) signalling the start of each phase
3. End condition handling with early termination of the jump phase
4. Comprehensive live + recorded streams (orientation, home position, deadzone)
5. Rich metadata collection for research analysis

## Configuration

**Research Scenario**: Stabilizing Jumps program with:

- Three repetitions per participant (jump -> stabilization)
- Phase-change audio cues (440Hz before jump, 880Hz before stabilization)
- Jump phase with metronome timing and landing detection
- Stabilization phase with audio feedback and adaptive deadzone
- Live + recorded orientation/home/deadzone streams for analysis
- Metadata for statistical analysis

## Protocol Sequence

```mermaid
sequenceDiagram
    participant App as Research App
    participant Device as VestiCore Device
    Note over App, Device: 1. Complex Device Configuration
    App->>Device: Multi-segment JSON (COMMANDS)
    Note right of Device: 3-second countdown begins<br/>(countdown_sec: 3)
    Device->>App: "EXERCISE_START" (MESSAGES)
    loop Repetition x3
        Note over App, Device: Segment 0 - Jump Phase
        Device->>App: Metronome 440Hz beat
        Note right of Device: Orientation recorded only (record:true)<br/>no live orientation during jump
        Note over App, Device: Jump landing detected -> Segment 1
        Note over App, Device: Segment 1 - Stabilization Phase (8 seconds)
        Device->>App: Metronome 880Hz beat
        par Orientation live stream
            loop <=10ms (100Hz)
                Device->>App: 9-byte Orientation packet (ORIENTATION)
            end
        and Home live stream
            loop <=100ms (10Hz)
                Device->>App: 15-byte Home packet (HOME)
            end
        and Deadzone live stream
            loop <=100ms (10Hz)
                Device->>App: 9-byte Deadzone packet (DEADZONE)
            end
        end
        Note right of Device: Orientation, home, deadzone buffers<br/>accumulate per repetition (record:true)
    end
    Note over App, Device: 4. Exercise completion
    Note over App, Device: 5. Batch export (all streams recorded)
    Device->>App: 13-byte BatchHeader BATC type=1 (orientation) (BATCH)
    loop Orientation chunks
        Device->>App: Orientation sample chunk (BATCH)
    end
    Device->>App: 13-byte BatchHeader BATC type=2 (home) (BATCH)
    loop Home chunks
        Device->>App: Home sample chunk (BATCH)
    end
    Device->>App: 13-byte BatchHeader BATC type=3 (deadzone) (BATCH)
    loop Deadzone chunks
        Device->>App: Deadzone sample chunk (BATCH)
    end
    Note over App, Device: 6. Metadata
    Device->>App: "METADATA_START" ... "METADATA_END" (MESSAGES)
    Device->>App: "EXERCISE_END" (MESSAGES)
```

## Detailed Device Configuration

### Complete JSON Configuration

```json
{
  "name": "Stabilizing Jumps Study",
  "description": "Jump landing with stabilization analysis",
  "countdown_sec": 3,
  "user_id": 12345,
  "repetitions": 3,
  "segments": [
    {
      "max_duration_ms": 10000,
      "end_conditions": [
        {
          "type": "jump_landing",
          "params": {
            "push_off_threshold": 1.8,
            "airborne_threshold": 0.8,
            "landing_threshold": 2.2,
            "min_push_off_duration": 30,
            "min_flight_time": 200
          }
        }
      ],
      "metronome": {
        "beats": [
          {
            "at_ms": 0,
            "tone_hz": 440,
            "duration_ms": 100
          }
        ]
      },
      "streaming": {
        "orientation": {
          "live": false,
          "record": true
        }
      }
    },
    {
      "max_duration_ms": 8000,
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
      "deadzone": {
        "shape": "ellipse",
        "roll": {
          "mode": "static",
          "static": {
            "size_deg": {
              "init": 2.0
            }
          }
        }
      },
      "streaming": {
        "orientation": {
          "live": true,
          "record": true
        },
        "deadzone": {
          "live": true,
          "record": true
        },
        "home": {
          "live": true,
          "record": true
        }
      },
      "metronome": {
        "beats": [
          {
            "at_ms": 0,
            "tone_hz": 880,
            "duration_ms": 100
          }
        ]
      }
    }
  ]
}
```

### Segment & Streaming Behavior

- **Segment 0 (Jump)**

  - Starts with a 440Hz tone to prompt the jump
  - Orientation is recorded (`record: true`) but not streamed live to preserve bandwidth during the explosive phase
  - Jump landing end-condition terminates the segment early when thresholds are met (typically ~1.2s)

- **Segment 1 (Stabilization)**

  - Begins with an 880Hz tone to signal balance hold
  - Live streams enabled: orientation (100Hz), home (10Hz), deadzone (10Hz)
  - All three streams also set `record: true` for batch export
  - Deadzone configured to an elliptical static roll boundary to emphasise roll control

- **Repetitions**
  - The same two-segment sequence repeats three times under a single exercise session
  - Batch recordings accumulate the entire session across repetitions before export
  - Segment transition metadata keeps counting across repetitions (e.g., `transition_4_to_5` marks the start of the third jump phase).

## Binary Data Formats

### Batch Transfer Headers

**Orientation Batch Header** (3 repetitions):

```
Bytes 0-3:  0x42415443 ("BATC" marker)
Byte 4:     0x01 (orientation type)
Bytes 5-7:  2760 (sample count = 3 × 920, 24-bit)
Bytes 8-10: 24840 (total bytes = 2760 × 9, 24-bit)
```

Here the 920 per-repetition samples come from recording ~1.2 s of jump data (≈120 samples) plus 8.0 s of stabilization (≈800 samples) at 100 Hz, matching the 27.6 s `actual_duration_ms` reported in metadata.

**Home Batch Header**:

```
Bytes 0-3:  0x42415443 ("BATC" marker)
Byte 4:     0x02 (home type)
Bytes 5-7:  240 (sample count = 3 × 80, 24-bit)
Bytes 8-10: 3600 (total bytes = 240 × 15, 24-bit)
```

**Deadzone Batch Header**:

```
Bytes 0-3:  0x42415443 ("BATC" marker)
Byte 4:     0x03 (deadzone type)
Bytes 5-7:  240 (sample count = 3 × 80, 24-bit)
Bytes 8-10: 2160 (total bytes = 240 × 9, 24-bit)
```

## Metadata Analysis

### Rich Research Metadata

The device generates comprehensive metadata for research analysis.

**Note on Transition Indices**: The segment indices in transition metadata increment continuously across the entire exercise. With 2 segments repeated 3 times, the indices go from 0→1, 1→2, 2→3, 3→4, 4→5, 5→6 (not resetting between repetitions).

```
METADATA_START
# firmware_version: 1.0.0
# hardware_version: 1.0.0
# device_id: ESP001
# exercise_config_json: <... whole exercise config string ...>

# name: Stabilizing Jumps Study
# description: Jump landing with stabilization analysis
# user_id: 12345
# actual_duration_ms: 27600

# home_position_pitch: 0.145
# home_position_roll: 15.434
# home_position_yaw: 0.00001

# Segment transitions
# transition_0_to_1: sample:45,time:1200,type:jump_landing
# transition_3_to_4: sample:1200,time:8400,type:duration
# transition_1_to_2: sample:1260,time:9200,type:jump_landing
# transition_2_to_3: sample:2475,time:18400,type:duration
# transition_4_to_5: sample:9200,time:20000,type:jump_landing
# transition_5_to_6: sample:18400,time:22000,type:duration

METADATA_END
EXERCISE_END
```
