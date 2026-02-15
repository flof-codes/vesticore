# Command Reference

This document describes all commands supported by the vestibular training device via BLE and Serial interfaces.

## Command Categories

### Single-Word Commands

These commands can be executed at any time:

| Command            | Description                      | Implementation       |
| ------------------ | -------------------------------- | -------------------- |
| `calibrate [userId]` | Calibrate IMU sensors for user | `CalibrationCommand` |
| `info`             | Display system information       | `SystemInfoCommand`  |
| `stop`             | Stop current exercise            | `StopCommand`        |
| `home`             | Set current position as home     | `HomeCommand`        |
| `reset`            | Reset system                     | `ResetCommand`       |
| `status`           | Print current system status      | `StatusCommand`      |
| `help`             | Show command help                | `HelpCommand`        |
| `stats [interval]` | Display FreeRTOS task statistics | `StatsCommand`       |

**Calibration Command Details:**
- `calibrate` - Calibrates for default user (userId 0)
- `calibrate <userId>` - Calibrates for specific user (e.g., `calibrate 123`)
- Calibration data is saved to persistent storage with the userId
- Each user should calibrate separately for personalized head-frame orientation

**Stats Command Details:**
- `stats` - Print task statistics once (one-shot mode)
- `stats <interval_ms>` - Print statistics every N ms (e.g., `stats 1000` for every 1s)
- Use `stop` to stop periodic output
- Shows: CPU utilization per task, task state, priority, stack high water mark, core assignment

### Set Commands (Exercise Runtime Only)

These commands can only be used while an exercise is running. They follow the exercise configuration structure and allow real-time modifications.

#### Command Syntax

```
set <parameter> <value>
get <parameter>
get all
```

**Important**: All `set` commands (except `volume`) can only be executed during exercise runtime. `get` commands can be used anytime and follow the same parameter structure as `set` commands.

#### Base Level Parameters

These parameters affect the currently running exercise:

| Parameter       | Type    | Range/Options | Description                             | Example                  |
| --------------- | ------- | ------------- | --------------------------------------- | ------------------------ |
| `name`          | string  | Any string    | Exercise name                           | `set name "New Name"`    |
| `description`   | string  | Any string    | Exercise description                    | `set description "Test"` |
| `user_id`       | integer | >= 0          | User ID for baseline tracking           | `set user_id 123`        |
| `countdown_sec` | integer | >= 0          | Countdown duration (if not yet started) | `set countdown_sec 5`    |

#### Home Configuration

Home position parameters can be set using either dot notation (specific field) or JSON (entire config):

**Dot Notation** (modifies specific field only):

```bash
set home.homing_contribution_norm 0.8
set home.baseline_contribution_norm 0.2
set home.adaptation_mode "avg"
set home.ema_tc_ms 25000
```

**JSON Replacement** (replaces entire home config with defaults + specified values):

```bash
set home {"ema_tc_ms": 25000, "adaptation_mode": "avg"}
# This sets ema_tc_ms=25000, adaptation_mode="avg", and uses defaults for other home fields
```

#### Segment Level Parameters

These parameters affect only the currently running segment:

| Parameter         | Type    | Description                 | Example                     |
| ----------------- | ------- | --------------------------- | --------------------------- |
| `max_duration_ms` | integer | Maximum segment duration    | `set max_duration_ms 45000` |
| `latency_ms`      | integer | Feedback latency (0-1000ms) | `set latency_ms 100`        |

##### Audio Parameters

The audio configuration uses a nested structure with separate parameter objects for frequency, stereo balance, and amplitude modulation.

**Dot Notation** (for simple parameters):

```bash
set audio.gain 2.0                           # Master gain multiplier
set audio.smoothing_ms 0.5                   # Smoothing/glide duration in ms (default 0.33)
```

**Dot Notation** (for nested parameters):

```bash
# Frequency parameters (degree-based)
set audio.frequency.base_hz 400              # Center frequency (Hz)
set audio.frequency.min_hz 200               # Minimum frequency for bidirectional (Hz)
set audio.frequency.max_hz 1500              # Maximum frequency (Hz)
set audio.frequency.hz_per_deg 80            # Hz change per degree
set audio.frequency.curve "log"              # Scaling curve (linear, log, exp, square, sqrt, sigmoid)
set audio.frequency.aggregation "euclidean"  # Input aggregation (sum, euclidean, manhattan, max)

# Stereo balance parameters (degree-based)
set audio.stereo_balance.full_pan_deg 15     # Degrees for full L/R pan (0 = hard pan)
set audio.stereo_balance.center_behavior "both_half"  # Audio at center (silent, both_full, both_half, both_quarter)
set audio.stereo_balance.aggregation "sum"   # Input aggregation (sum, euclidean, manhattan, max)

# Amplitude parameters (degree-based)
set audio.amplitude.base 0.0                 # Base amplitude at 0° (0.0-1.0)
set audio.amplitude.saturation_deg 10        # Degrees for full amplitude
set audio.amplitude.aggregation "euclidean"  # Input aggregation (sum, euclidean, manhattan, max)
set audio.amplitude.curve "sqrt"             # Output curve (linear, log, exp, square, sqrt, sigmoid)
```

**Note**: Setting individual items in `inputs` arrays is not supported via dot notation. Use JSON replacement to modify input configurations.

**JSON Replacement** (replaces entire audio config):

```bash
# Simple gain adjustment (uses all defaults for other parameters)
set audio {"gain": 2.5}

# Complete frequency configuration with degree-based parameters
set audio {"gain": 1.5, "frequency": {"inputs": [{"axis": "pitch"}], "base_hz": 400, "max_hz": 1200, "hz_per_deg": 80}}

# Bidirectional frequency (can go below base_hz)
set audio {"frequency": {"inputs": [{"axis": "pitch"}], "base_hz": 600, "min_hz": 200, "max_hz": 1200, "hz_per_deg": 40, "aggregation": "sum"}}

# Multi-parameter configuration (degree-based)
set audio {
  "gain": 1.0,
  "frequency": {"inputs": [{"axis": "pitch"}], "base_hz": 400, "hz_per_deg": 80, "curve": "exp"},
  "stereo_balance": {"inputs": [{"axis": "roll"}], "full_pan_deg": 15, "center_behavior": "both_half"},
  "amplitude": {"inputs": [{"axis": "pitch"}, {"axis": "roll"}], "base": 0.0, "saturation_deg": 10, "aggregation": "euclidean"}
}
```

##### Haptic Parameters

**Dot Notation**:

```bash
set haptic.mode "binary"              # Haptic mode (linear or binary)
set haptic.input "roll"               # Input axis (pitch, roll, or yaw)
set haptic.invert true                # Invert input direction
set haptic.saturation_deg 20.0        # Saturation angle (linear mode only)
set haptic.max_intensity 0.7          # Maximum intensity
```

**JSON Replacement**:

```bash
set haptic {"max_intensity": 0.9}  # Uses default mode="binary", input="roll"

set haptic {"mode": "linear", "input": "pitch", "invert": true, "saturation_deg": 10.0, "max_intensity": 0.6}
```

##### Deadzone Parameters

**Dot Notation** (highly specific):

```bash
set deadzone.shape "ellipse"
set deadzone.pitch.mode "static"
set deadzone.pitch.static.size_deg.target 2.0
set deadzone.roll.adaptive.sd_factor.init 1.8
```

**JSON Replacement**:

```bash
set deadzone {"shape": "rect", "roll": {"mode": "static", "static": {"size_deg": {"init": 3.0}}}}
# Replaces entire deadzone config with specified values + defaults
```

##### Streaming Parameters

**Dot Notation**:

```bash
set streaming.orientation.live true
set streaming.deadzone.record false
```

**JSON Replacement**:

```bash
set streaming {"orientation": {"live": true, "record": true}}
# Sets orientation flags, uses defaults for home and deadzone (off)
```

#### Special Parameters

| Parameter | Type  | Range   | When Available | Description                    |
| --------- | ----- | ------- | -------------- | ------------------------------ |
| `volume`  | float | 0.0-1.0 | **Anytime**    | Master volume for audio/haptic |
| `battery` | -     | -       | **Get only**   | Battery percentage (read-only) |

```bash
set volume 0.8    # Can be used anytime, even when no exercise is running
get battery       # Returns battery percentage as JSON
```

#### Get Command Examples

The `get` command follows the same parameter structure as `set` and can be used anytime:

**Base Level Parameters**:

```bash
get name                    # Returns: "Balance Test"
get description            # Returns: "30-second balance exercise"
get user_id               # Returns: 123
get countdown_sec         # Returns: 3
```

**Home Configuration**:

```bash
get home                  # Returns entire home config JSON
get home.ema_tc_ms       # Returns: 100000
get home.adaptation_mode # Returns: "ema"
```

**Segment Level Parameters**:

```bash
get max_duration_ms      # Returns: 30000
get latency_ms          # Returns: 0

# Audio configuration (degree-based)
get audio                                    # Returns complete audio config JSON
get audio.gain                              # Returns: 1.0
get audio.smoothing_ms                      # Returns: 0.33
get audio.frequency                         # Returns frequency config object
get audio.frequency.base_hz                 # Returns: 400
get audio.frequency.min_hz                  # Returns: 400
get audio.frequency.max_hz                  # Returns: 1200
get audio.frequency.hz_per_deg              # Returns: 80
get audio.frequency.aggregation             # Returns: "euclidean"
get audio.stereo_balance.full_pan_deg       # Returns: 15
get audio.stereo_balance.center_behavior    # Returns: "both_half"
get audio.stereo_balance.aggregation        # Returns: "sum"
get audio.amplitude.base                    # Returns: 0.0
get audio.amplitude.saturation_deg          # Returns: 10
get audio.amplitude.aggregation             # Returns: "euclidean"

# Haptic configuration
get haptic                 # Returns: {"mode": "binary", "input": "roll", "invert": false, "saturation_deg": 15.0, "max_intensity": 1.0}
get haptic.mode            # Returns: "binary"
get haptic.input           # Returns: "roll"
get haptic.invert          # Returns: false
get haptic.saturation_deg  # Returns: 15.0
get haptic.max_intensity   # Returns: 1.0

# Deadzone configuration
get deadzone           # Returns entire deadzone config JSON
get deadzone.shape     # Returns: "rect"
get deadzone.pitch.mode # Returns: "static"
get deadzone.pitch.static.size_deg.init # Returns: 3.0

# Streaming configuration
get streaming          # Returns entire streaming config JSON
get streaming.orientation.live  # Returns: true
get streaming.deadzone.record   # Returns: false

# Timing configuration (read-only - set via JSON exercise config)
get timing                              # Returns entire timing config JSON
get timing.imu_sampling_hz              # Returns: 3840
get timing.orientation_output_hz        # Returns: 100
get timing.home_max_output_hz           # Returns: 10
get timing.home_change_threshold_deg    # Returns: 0.1
get timing.deadzone_max_output_hz       # Returns: 10
get timing.deadzone_change_threshold_deg # Returns: 0.1
get timing.ble_live_frequency_hz        # Returns: 100
```

**Special Parameters**:

```bash
get volume             # Returns: 0.8 (can be used anytime)
```

**All Parameters**:

```bash
get all               # Returns complete exercise configuration as JSON
```

### JSON Exercise Commands

Send complete exercise configurations as JSON. The device auto-detects JSON commands by the presence of `{`as start character.

**JSON Structure**: See [device-config.md](device-config.md) for complete schema.

**Example**:

```json
{
  "name": "Balance Test",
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
      }
    }
  ]
}
```

## Command Processing

### Command Detection

- **JSON Commands**: Start with `{`, read until `\n`, auto-start exercise
- **String Commands**: All others (`calibrate`, `set`, `get`), terminated by `\n`

### Parsing Rules

- All commands must end with `\n`
- Multiple commands per transmission supported
- Large JSON configs (>512 bytes) auto-chunked via BLE MTU

### Execution

Commands execute asynchronously to maintain 4kHz sensor loop. JSON parsing may cause brief (<50ms) feedback interruption.

### Error Recovery

`stop` and `reset` commands always available regardless of system state.

## Exercise Control Commands

### Exercise Workflow

Typical workflow for exercise execution and control:

```bash
# 1. Send JSON exercise configuration - starts automatically
{
  "name": "Balance Test",
  "countdown_sec": 3,
  "segments": [...]
}

# 2. Optional: Modify parameters during exercise
set volume 0.8              # Adjust volume anytime
set audio.gain 1.5          # Change current segment audio
set max_duration_ms 45000   # Extend current segment

# 3. Control exercise flow
stop                       # Stop entire exercise
```

### Device Configuration

Device behavior is configured via JSON commands. Key configuration options:

- **Duration**: `max_duration_ms` per segment
- **End Conditions**: Stability, jump landing detection
- **Audio Settings**: Frequency, stereo balance, amplitude, gain
- **Haptic Settings**: Mapping, intensity
- **Deadzone**: Shape, adaptation, thresholds
- **Streaming**: Live/batch recording options

## Error Codes and Handling

### Structured Log Format

The device uses a structured logging system for diagnostics. All log messages follow this format:

```
[LEVEL][CATEGORY] message
```

**Log Levels:**

| Level       | Description                                      |
| ----------- | ------------------------------------------------ |
| `[ERROR]`   | Critical issues that prevent normal operation    |
| `[WARNING]` | Non-critical issues, operation continues         |
| `[INFO]`    | Informational messages about system state        |

**Log Categories:**

| Category    | Description                                      |
| ----------- | ------------------------------------------------ |
| `[CONFIG]`  | Configuration parsing and validation errors      |
| `[COMMAND]` | Command processing errors (set/get parameters)   |
| `[SENSOR]`  | IMU sensor issues and calibration problems       |
| `[BLE]`     | Bluetooth communication errors                   |
| `[SYSTEM]`  | General system events and startup messages       |

**Example Log Messages:**

```
[ERROR][CONFIG] JSON parse error: InvalidInput, using defaults
[ERROR][CONFIG] Missing required field: segments
[ERROR][COMMAND] Unknown parameter: audio.invalid_param
[ERROR][COMMAND] Invalid audio.gain value (15.0), valid range: 0-10
[WARNING][SENSOR] IMU calibration quality low, consider recalibrating
[INFO][SYSTEM] Exercise started: Balance Test
```

**Config Validation Behavior:**

The device handles configuration errors gracefully with three levels of response:

| Scenario | Behavior | Example |
| -------- | -------- | ------- |
| **Omitted config** | Feature disabled, no error | No `audio` field → audio disabled |
| **Invalid parameter** | Error logged, default used, exercise continues | `{"audio": {"gain": 15}}` → logs error, uses gain=1.0 |
| **Critical error** | Exercise rejected with error message | Missing `segments` field, malformed JSON |

**Example Log Messages for Invalid Config:**

```
[ERROR][CONFIG] Invalid audio.gain (15.00), valid range: 0-10, using default (1.0)
[ERROR][CONFIG] Invalid timing.imu_sampling_hz (5000), valid range: 100-3840, using default (3840)
[ERROR][CONFIG] Invalid home.ema_tc_ms (100), valid range: 5000-1000000, using default (100000)
[ERROR][CONFIG] Invalid segment.max_duration_ms (0), valid range: 1-300000, using default (30000)
[ERROR][CONFIG] Invalid metronome.period_ms (0), must be > 0, metronome disabled
[ERROR][CONFIG] Missing required field: segments
[ERROR][CONFIG] JSON parse error: InvalidInput, using defaults
```

**Per-Config Section Behavior:**

| Config Section | On Invalid Values | On Omission |
| -------------- | ----------------- | ----------- |
| `audio` | Logs error, uses defaults for invalid fields | Audio disabled (no feedback) |
| `home` | Logs error, uses defaults | Uses defaults (homing=1.0, EMA mode) |
| `timing` | Logs error, uses defaults | Uses defaults (3840Hz IMU, 100Hz output) |
| `deadzone` | Logs error, uses defaults | Uses defaults (adaptive mode) |
| `metronome` | Logs error, metronome disabled | Metronome disabled |
| `streaming` | Uses defaults for invalid flags | All streams disabled |
| `segments` | N/A (required) | **Critical error - exercise rejected** |

This design allows debugging configuration issues while keeping the device operational.

### Common Error Responses

| Error Type          | Description                           | Resolution                  |
| ------------------- | ------------------------------------- | --------------------------- |
| "Invalid command"   | Unknown command name                  | Check command spelling      |
| "Invalid parameter" | Parameter not recognized              | Verify parameter name       |
| "Invalid value"     | Value outside valid range             | Check value constraints     |
| "JSON parse error"  | Malformed JSON device configuration | Validate JSON syntax        |
| "Exercise running"  | Cannot execute while exercise active  | Stop current exercise first |
| "Sensor error"      | IMU sensor communication failure      | Check hardware connections  |

### Error Recovery

1. **Stop Command**: Always available to halt current operations
2. **Reset Command**: Full system restart for recovery
3. **Status Command**: Check current system state
4. **Info Command**: Verify sensor and system health

## Integration Notes

### BLE Integration

- **MTU Limit**: Commands >512 bytes are chunked automatically
- **Line Termination**: All commands must end with `\n`
- **Response Handling**: Responses sent via MESSAGES characteristic
- **Error Reporting**: Errors sent as JSON via MESSAGES characteristic

### Serial Integration (If Debugging is activated on the device)

- **Baud Rate**: 921600 for optimal performance
- **Echo**: Commands echoed back for confirmation
- **Logging**: System logs interleaved with command responses
- **Buffer Size**: Large JSON commands supported via chunking

## Command Limitations

### Exercise State Requirements

**Commands Available Anytime**:

- All single-word commands (`calibrate`, `info`, `stop`, etc.)
- `set volume <value>` (special exception)
- `get` commands
- JSON device configurations

**Commands Only During Exercise**:

- All other `set` commands (base level, home, segment parameters)

**Error Response** (when setting non-volume parameters without running exercise):

```
Exercise not running. Only 'volume' can be set when no exercise is active.
```

### Memory Constraints

- JSON configs >512 bytes are automatically chunked via BLE MTU
- Maximum recommended JSON size: 4KB for reliable transmission
- Complex multi-segment exercises limited by available PSRAM
- Streaming buffer sizes constrain maximum exercise duration

### Timing Constraints

- Commands execute asynchronously to maintain 4kHz feedback loop
- Audio parameter changes may have brief glitches during transition
- IMU calibration requires device to be stationary

## Troubleshooting

### Command Not Recognized

1. Verify command spelling and syntax
2. Check for extra spaces or characters
3. Ensure proper line termination (`\n`)
4. Try `help` command to see available options

### Parameter Setting Failed

1. Verify parameter name is correct (`get all` to see valid parameters)
2. Check value is within valid range (same validation as JSON schema)
3. Ensure exercise is running for non-volume parameters
4. For dot notation, verify the complete parameter path exists
5. Try `status` command to check exercise state

### Device Configuration Failed

1. Validate JSON syntax using online JSON validator
2. Check all required fields are present (`segments` is mandatory)
3. Verify parameter values are within valid ranges
4. Review [device-config.md](device-config.md) for schema details

### System Unresponsive

1. Send `stop` command to halt current operations
2. Use `reset` command for full system restart
3. Check serial output for error messages
4. Verify hardware connections and power supply
