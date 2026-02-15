# Data Streaming Protocol Documentation

This document describes the binary data streaming protocol used by the vestibular training device for transmitting data to connected clients via BLE.

## Overview

The device uses efficient binary packet transmission for all data types:

- **Orientation data**: 9-byte packets with timestamp and pitch/roll/yaw
- **Home position data**: 15-byte packets with timestamp and base+movement offsets
- **Deadzone data**: 9-byte packets with timestamp and thresholds

## Frequency Configuration

Data streaming rates are configurable through the device configuration JSON. The frequency configuration affects both IMU sampling and output rates:

- **IMU Sampling Rate**: `imu_sampling_hz` (100-3840 Hz, default 3840)
- **Orientation Output Rate**: `orientation_output_hz` (10-500 Hz, default 100)
- **Home Position Max Rate**: `home_max_output_hz` (1-100 Hz, default 10)
- **Deadzone Max Rate**: `deadzone_max_output_hz` (1-100 Hz, default 10)
- **BLE Live Streaming Rate**: `ble_live_frequency_hz` (1-200 Hz, default 100)

Higher rates provide better temporal resolution but increase bandwidth usage and processing load. See `device-config.md` for detailed configuration options.

### BLE Live Streaming Downsampling

The BLE live streaming rate (`ble_live_frequency_hz`) controls how often orientation packets are transmitted over BLE during live feedback. This is independent of the internal processing rate (`orientation_output_hz`) and recorded data rate.

**Skip-Factor Algorithm:**

The device uses a modulo-based skip-factor to downsample live BLE data. Since `streamOrientation()` is called at IMU rate:

```
skip_factor = round(imu_sampling_hz / ble_live_frequency_hz)
```

For example with IMU at 3840 Hz:

- IMU rate: 3840 Hz, BLE rate: 200 Hz → skip_factor = 19 (transmit every 19th IMU sample)
- IMU rate: 3840 Hz, BLE rate: 50 Hz → skip_factor = 77 (transmit every 77th IMU sample)
- IMU rate: 1000 Hz, BLE rate: 100 Hz → skip_factor = 10 (transmit every 10th IMU sample)

**Key Properties:**

- **No effect on recorded data**: Batch export always uses full `orientation_output_hz` rate
- **No effect on internal processing**: Audio/haptic feedback runs at IMU rate
- **Reduced BLE bandwidth**: Lower rates save BLE bandwidth for real-time visualization
- **Automatic adjustment**: Skip factor recalculates when IMU rate changes
- **BLE rate independent of output rate**: You can have a high BLE rate (e.g., 200 Hz) with a lower output rate (e.g., 50 Hz)

### Safe Operating Ranges

**Critical**: Device stability depends on the **combined processing load** of all frequencies, not individual limits. Higher IMU rates require lower output rates to maintain stability.

**Recommended configurations:**

- **High IMU precision**: IMU 3840Hz, orientation 100Hz, home/deadzone 10Hz (default - at system limit)
- **Balanced**: IMU 2000Hz, orientation 200Hz, home/deadzone 20Hz
- **High output rates**: IMU 1000Hz, orientation 500Hz, home/deadzone 50Hz
- **Conservative**: IMU 1000Hz, orientation 50Hz, home/deadzone 5Hz

**Warning**: Exceeding the total processing capacity causes system crashes and data loss. The default configuration maximizes IMU precision while maintaining other essential rates. Test thoroughly when deviating from defaults.

## Exercise Lifecycle Sequence

The complete exercise protocol follows this temporal sequence:

```
CLIENT APP          DEVICE
     │                  │
     │ JSON Device      │
     │ Configuration    │
     ├────────────────▶ │
     │   COMMANDS       │
     │                  │ ◄─── Device receives JSON and starts countdown (if configured), then exercise
     │                  │
     │ EXERCISE_START   │
     │ ◄────────────────┤
     │   MESSAGES       │
     │                  │
     │                  │ ◄─── EXERCISE RUNNING PHASE
     │ Live Data        │      (if streaming enabled in JSON config)
     │ (Optional)       │
     │ ◄────────────────┤
     │ ORIENTATION      │ ◄─── 9-byte packets at configurable rate (default 100Hz)
     │                  │
     │ ◄────────────────┤
     │ HOME             │ ◄─── 15-byte packets at configurable rate (default 10Hz)
     │                  │
     │ ◄────────────────┤
     │ DEADZONE         │ ◄─── 9-byte packets at configurable rate (default 10Hz)
     │                  │
     │      ...         │ ◄─── Exercise runs until completion
     │                  │      (duration or end condition met)
     │                  │
     │                  │ ◄─── EXERCISE COMPLETED ON DEVICE
     │                  │
     │ Batch Data       │      (if recording enabled in JSON config)
     │ (Optional)       │
     │ ◄────────────────┤
     │ BATCH            │ ◄─── Header + binary data chunks
     │                  │      (orientation, home, deadzone)
     │                  │
     │ METADATA_START   │
     │ ◄────────────────┤
     │   MESSAGES       │
     │                  │
     │ # session_id: ...│
     │ # exercise_type: │
     │ # transitions:   │
     │ # statistics:    │
     │ ◄────────────────┤ ◄─── All metadata as "# key: value" lines
     │   MESSAGES       │
     │                  │
     │ METADATA_END     │
     │ ◄────────────────┤
     │   MESSAGES       │
     │                  │
     │ EXERCISE_END     │
     │ ◄────────────────┤ ◄─── Exercise fully complete
     │   MESSAGES       │
     │                  │
```

### Key Protocol Points

1. **Start Timing & Countdown**: Upon receiving valid JSON, if `countdown_sec > 0`, the device performs a countdown first. The exercise starts immediately after the countdown completes. If `countdown_sec = 0`, the exercise starts immediately.
2. **Timestamp Origin**: All `timestamp_ms` fields in binary packets count from the instant the first segment becomes active (i.e., right after countdown ends). This instant is `t = 0` and coincides with the `EXERCISE_START` marker. No samples are produced during the countdown.
3. **Live Streaming**: Occurs during exercise execution (after `EXERCISE_START`) if enabled in JSON config
4. **Batch Export**: Happens after exercise completion, before metadata
5. **Metadata Block**: Always transmitted as final step, bracketed by START/END markers
6. **Exercise Complete**: EXERCISE_END marker signals everything is transmitted

### Timestamp Origin and Countdown

- `timestamp_ms = 0` at the moment segment 0 begins, immediately following any configured countdown.
- If no countdown is configured (`countdown_sec = 0`), `timestamp_ms = 0` at the moment the exercise starts.
- Live streams (ORIENTATION, HOME, DEADZONE) only begin after `EXERCISE_START` (i.e., not during countdown).
- Batch data uses the same `timestamp_ms` origin as live data.

### Latency Handling

**Important**: The `latency_ms` configuration parameter delays audio and haptic feedback but does NOT affect streaming timestamps.

- **Timestamps**: Always reflect actual measurement time (no delay applied)
- **Audio/Haptic**: Delayed by `latency_ms` for feedback delay studies
- **Streaming Data**: Uses undelayed, original timestamps from sensor measurements
- **Client Behavior**: Apps should NOT compensate for latency - timestamps are already correct

This design ensures recorded data represents actual head movements at their true measurement times, while allowing researchers to study the effects of feedback delay on user performance.

### Stream Configuration

- **Live streams** (`live: true`): Real-time data during exercise via dedicated characteristics
- **Batch streams** (`record: true`): Post-exercise export via BATCH characteristic
- **Both enabled**: Live data during + batch export after exercise

## BLE Characteristics

| Characteristic | UUID                                   | Purpose                                  | Direction  |
| -------------- | -------------------------------------- | ---------------------------------------- | ---------- |
| COMMANDS       | `12345678-1234-5678-1234-56789abcdef2` | Commands and JSON exercises              | App→Device |
| MESSAGES       | `12345678-1234-5678-1234-56789abcdef1` | Log messages, protocol markers, metadata | Device→App |
| ORIENTATION    | `12345678-1234-5678-1234-56789abcdef3` | Binary orientation data (live)           | Device→App |
| HOME           | `12345678-1234-5678-1234-56789abcdef4` | Binary home position data (live)         | Device→App |
| DEADZONE       | `12345678-1234-5678-1234-56789abcdef5` | Binary deadzone data (live)              | Device→App |
| BATCH          | `12345678-1234-5678-1234-56789abcdef6` | Binary batch transfers (recorded data)   | Device→App |

### Service UUID

**All characteristics belong to service**: `12345678-1234-5678-1234-56789abcdef0`

**Quick Reference by Purpose:**

- Send commands/JSON config → **COMMANDS** (`...def2`)
- Receive status messages → **MESSAGES** (`...def1`)
- Real-time orientation data → **ORIENTATION** (`...def3`)
- Real-time home position → **HOME** (`...def4`)
- Real-time deadzone thresholds → **DEADZONE** (`...def5`)
- Batch data after exercise → **BATCH** (`...def6`)

**See Also:**

- [command-reference.md](command-reference.md) - Command syntax and examples
- [device-config.md](device-config.md) - Complete JSON exercise schema

## Binary Packet Formats

All binary data uses little-endian byte order.

### Orientation Data Packet (9 bytes)

```c
struct __attribute__((packed)) OrientationPacket {
    uint8_t timestamp_ms[3];  // 0-2: Milliseconds since exercise start (24-bit)
    int16_t pitch_cdeg;       // 3-4: Pitch in centidegrees (range: -18000 to +18000 = -180.00° to +180.00°)
    int16_t roll_cdeg;        // 5-6: Roll in centidegrees
    int16_t yaw_cdeg;         // 7-8: Yaw in centidegrees
};
```

**Encoding:**

- Timestamp: 24-bit unsigned integer (max 16,777,215 ms = 4.66 hours)
- Angles: int16_t centidegrees (precision: 0.01°, range: ±180.00°)
- Decoding: `angle_deg = angle_cdeg / 100.0f`

### Home Position Packet (15 bytes)

```c
struct __attribute__((packed)) HomePositionPacket {
    uint8_t timestamp_ms[3];     // 0-2: Milliseconds since exercise start (24-bit)
    int16_t base_pitch_cdeg;     // 3-4: Base pitch home offset (centidegrees)
    int16_t base_roll_cdeg;      // 5-6: Base roll home offset (centidegrees)
    int16_t base_yaw_cdeg;       // 7-8: Base yaw home offset (centidegrees)
    int16_t move_pitch_cdeg;     // 9-10: Movement pitch offset (centidegrees)
    int16_t move_roll_cdeg;      // 11-12: Movement roll offset (centidegrees)
    int16_t move_yaw_cdeg;       // 13-14: Movement yaw offset (centidegrees)
};
```

### Deadzone Packet (9 bytes)

```c
struct __attribute__((packed)) DeadZonePacket {
    uint8_t timestamp_ms[3];        // 0-2: Milliseconds since exercise start (24-bit)
    int16_t pitch_threshold_cdeg;   // 3-4: Pitch deadzone threshold (centidegrees)
    int16_t roll_threshold_cdeg;    // 5-6: Roll deadzone threshold (centidegrees)
    int16_t yaw_threshold_cdeg;     // 7-8: Yaw deadzone threshold (centidegrees)
};
```

### Batch Transfer Header (13 bytes)

```c
struct __attribute__((packed)) BatchHeader {
    uint32_t marker;          // 0-3: 0x42415443 ("BATC" in hex)
    uint8_t stream_type;      // 4: 1=orientation, 2=home, 3=deadzone
    uint32_t sample_count;    // 5-8: Number of samples
    uint32_t total_bytes;     // 9-12: Total payload size in bytes
};
```

## Stream Flags and Behavior

Streams are controlled by two independent flags per type (`orientation`, `home`, `deadzone`). See the authoritative flag schema and defaults in `docs/device-interface/device-config.md` (Streaming Configuration).

- `live`: When on, the device emits real-time samples during the exercise via dedicated characteristics.

  - Orientation → ORIENTATION (pre-home_movement orientation)
  - Home → HOME (base home + current home_movement offset as separate fields), rate-limited to configurable frequency (default 10 Hz)
  - Deadzone → DEADZONE, rate-limited to configurable frequency (default 10 Hz)

- `record`: When on, the device buffers samples during the exercise and transfers them after completion via the BATCH characteristic. Each transfer starts with a BatchHeader followed by the binary packets for the selected stream type.

## Batch Transfer Protocol

For batch data export, the BATCH characteristic uses a header-followed-by-data format:

1. **Send BatchHeader** (13 bytes)

   - Marker: 0x42415443
   - Stream type: 1 (orientation), 2 (home), or 3 (deadzone)
   - Sample count and total bytes (32-bit fields)

2. **Send Binary Data** in chunks

   - Maximum 512 bytes per BLE notification
   - Continuous stream of packed structures

3. **Client Reconstruction**
   - Parse header to determine data type and size
   - Accumulate chunks until total_bytes received
   - Parse binary packets according to stream type

## Exercise Lifecycle Markers

The following text markers are sent via MESSAGES characteristic for UI coordination:

- **EXERCISE_START**: Sent when exercise begins
- **METADATA_START**: Sent when metadata transmission begins (after batch export, before EXERCISE_END)
- **METADATA_END**: Sent when metadata transmission completes
- **EXERCISE_END**: Sent when exercise completes (after all data and metadata)

**Important**: After the exercise run completes, any batch exports are sent first (when `record: true`). Metadata is then transmitted (between METADATA_START and METADATA_END), and finally the EXERCISE_END marker is sent via MESSAGES. In short: EXERCISE_START → live streams (if enabled) → batch export(s) → METADATA_START … METADATA_END → EXERCISE_END.

### Metadata Format

Between METADATA_START and METADATA_END markers, metadata is sent as text lines in "# key: value" format:

```
METADATA_START
# firmware_version: 1.0.0
# hardware_version: 1.0.0
# device_id: 1001
# user_id: 12345
# name: Stabilizing Jumps Study
# description: Jump landing with stabilization analysis
# exercise_config_json: {"name":"Test","segments":[...]}
# actual_imu_rate_hz: 3840
# actual_output_rate_hz: 101
# actual_imu_rate_float: 3840.000
# actual_output_rate_float: 101.053
# actual_ble_rate_float: 50.526
# downsample_ratio: 38
# ble_downsample_ratio: 2
# actual_duration_ms: 27600
# home_position_pitch: 0.145
# home_position_roll: 15.434
# home_position_yaw: 0.000
# transition_0_to_1: sample:45,time:1200,type:jump_landing
# transition_1_to_2: sample:1260,time:9200,type:duration
METADATA_END
```

#### Metadata Entries

**System Information** (always generated):

- `firmware_version` - Device firmware version string
- `hardware_version` - Hardware version string
- `device_id` - Unique numeric device identifier (integer)
  - Example: Device with ID 1001 advertises as "VestiCore-1001" in BLE advertising name
- `actual_duration_ms` - Total exercise duration in milliseconds (including all segments and repetitions), excluding contdown at the start and batch data sending at the end.

**Exercise Identification** (from JSON configuration):

- `user_id` - Participant identifier for research studies
- `name` - Exercise name from configuration
- `description` - Exercise description from configuration

**Home Position** (when orientation tracking active):

- `home_position_pitch/roll/yaw` - Initial home position from exercise start in degrees
  - Format: Full single-precision float values (may show varying decimal places)
  - Example: `0.145`, `15.434`, `0.00001` (do not assume fixed decimal precision)

**Exercise Configuration** (JSON exercises only):

- `exercise_config_json` - Complete exercise configuration string
- `actual_imu_rate_hz` - Actual achieved IMU sampling rate in Hz (integer, may differ from requested rate due to hardware constraints)
- `actual_output_rate_hz` - Actual achieved orientation output rate in Hz (integer, may differ from requested rate due to downsampling)

**Precise Rate Information** (for reliability analysis):

- `actual_imu_rate_float` - Precise IMU sampling rate in Hz (float, e.g., `3840.000`)
- `actual_output_rate_float` - Precise orientation output rate in Hz (float, accounts for integer downsampling, e.g., `101.053` when 3840/38)
- `actual_ble_rate_float` - Precise BLE live streaming rate in Hz (float, accounts for BLE downsampling, e.g., `50.526` when 101.053/2)
- `downsample_ratio` - IMU → Output downsample ratio (integer, e.g., `38` means every 38th IMU sample becomes an output sample)
- `ble_downsample_ratio` - Output → BLE downsample ratio (integer, e.g., `2` means every 2nd output sample is sent via BLE)

**Segment Transitions** (multi-segment exercises):

- `transition_<from>_to_<to>` - Format: `sample:<index>,time:<ms>,type:<reason>`
- Segment indices (`<from>` and `<to>`) increment continuously across the entire exercise
- When using `repetitions`, indices continue counting (e.g., with 2 segments × 3 repetitions: transitions are 0→1, 1→2, 2→3, 3→4, 4→5)
- Reasons: `duration` (max_duration_ms reached), `jump_landing`, `stability` (stability threshold met), `manual` (stop_segment command)

These markers help the app track exercise state and capture metadata. All actual sensor data is transmitted as binary packets through dedicated characteristics:

- Live data arrives via ORIENTATION, HOME, or DEADZONE characteristics during exercise
- Batch data arrives via BATCH characteristic after exercise completion
- Metadata always arrives via MESSAGES characteristic between METADATA_START/END markers

### Exercise Execution Behavior

**Segment Transitions**:

- Immediate switching between segments (no delays)
- Streaming configurations change instantly per segment
- Transition metadata recorded with sample index, timestamp, and trigger type
- Segment indices in the `transition_<from>_to_<to>` keys increase continuously across the whole exercise, even when the exercise repeats the same segment definitions via `repetitions`.

**Home Position**:

- Persists across all segments and repetitions within a single exercise

**Repetitions**:

- All repetitions recorded as single session
- The same segment definitions are replayed each cycle while transition metadata keeps a continuous counter across repetitions
- Home position continues evolving across repetitions

**Data Recording**:

- Single session file for entire exercise (all segments + repetitions)
- Each segment's streaming config controls what data is included
- Gaps occur when segments have `record: false`

## Command Protocol

The device supports parameter configuration via string commands sent over BLE/Serial.

### Parameter Commands

**Set Parameter**:

```
set <parameter> <value>
```

**Get Parameter**:

```
get <parameter>
```

**Get All Parameters**:

```
get all
```

## Performance Characteristics

- **Orientation packets**: 9 bytes @ configurable rate (default 100Hz output = 900 bytes/s, 100Hz BLE = 900 bytes/s)
- **Home position packets**: 15 bytes @ configurable max rate (default 10Hz = 150 bytes/s)
- **Deadzone packets**: 9 bytes @ configurable max rate (default 10Hz = 90 bytes/s)
- **Live Latency**: <10ms for orientation data
- **Rate Limiting**: Home/deadzone limited to configurable frequency (default 10Hz) to prevent congestion
- **Batch Chunks**: 512 bytes maximum per BLE notification

## Version History

- **v1.0**: Full binary protocol for all data types
