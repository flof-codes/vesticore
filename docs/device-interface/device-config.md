# Device Configuration JSON Format

This document describes the JSON format for sending device configuration over BLE and Serial interfaces to the vestibular training device.

## JSON Structure

### Complete ExerciseConfig JSON

```json
{
  "protocolSchemaVersion": "1.0", // JSON schema version (see docs/versioning.md)
  "name": "Custom Exercise",
  "description": "Exercise description",
  "user_id": 1250,
  "countdown_sec": 3,
  "repetitions": 1,
  "home": {
    "homing_contribution_norm": 0.5,
    "baseline_contribution_norm": 0.5,
    "adaptation_mode": "ema",
    "ema_tc_ms": 100000
  },
  "timing": {
    "imu_sampling_hz": 3840,
    "orientation_output_hz": 100,
    "home_max_output_hz": 10,
    "home_change_threshold_deg": 0.1,
    "deadzone_max_output_hz": 10,
    "deadzone_change_threshold_deg": 0.1,
    "ble_live_frequency_hz": 100
  },
  "segments": [
    {
      "max_duration_ms": 30000,
      "end_conditions": [
        {
          "type": "stability",
          "params": {
            "ema_tc_ms": 15000,
            "pitch_threshold_deg": 1.0,
            "roll_threshold_deg": 1.0
          }
        }
      ],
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
        "variance_tracking": "per_segment",
        "shared": {
          "apply_to": ["pitch", "roll"],
          "mode": "adaptive",
          "transition_ms": 2000,
          "adaptive": {
            "init_size_deg": 4.0,
            "sd_factor": {
              "init": 1.2,
              "target": 0.9
            },
            "ema_tc_ms": {
              "init": 500,
              "target": 5000
            },
            "size_bounds_deg": {
              "min": 0.5,
              "max": 15.0
            }
          }
        },
        "yaw": {
          "mode": "static",
          "transition_ms": 1000,
          "static": {
            "size_deg": {
              "init": 2.5,
              "target": 1.0
            }
          }
        }
      },
      "latency_ms": 0,
      "haptic": {
        "mode": "linear",
        "input": "roll",
        "saturation_deg": 15.0,
        "max_intensity": 0.9
      },
      "streaming": {
        "orientation": { "live": false, "record": true },
        "home": { "live": false, "record": false },
        "deadzone": { "live": false, "record": false }
      },
      "home_movement": {
        "period_ms": 5000,
        "path": [
          {
            "roll_deg": 0,
            "pitch_deg": 0,
            "time_ms": 0
          },
          {
            "roll_deg": 5,
            "pitch_deg": 0,
            "time_ms": 1250
          },
          {
            "roll_deg": 0,
            "pitch_deg": 0,
            "time_ms": 2500
          },
          {
            "roll_deg": -5,
            "pitch_deg": 0,
            "time_ms": 3750
          }
        ]
      }
    }
  ]
}
```

## Field Descriptions

### ExerciseConfig Fields

| Field                   | Type    | Required | Default | Description                                                                  |
| ----------------------- | ------- | -------- | ------- | ---------------------------------------------------------------------------- |
| `protocolSchemaVersion` | string  | No       | "1.0"   | JSON schema version for device config protocol (see versioning.md)           |
| `name`                  | string  | No       | ""      | Exercise name for identification                                             |
| `description`           | string  | No       | ""      | Human-readable exercise description                                          |
| `user_id`               | integer | No       | 0       | User ID for keeping track of baseline home orientation                       |
| `countdown_sec`         | integer | No       | 0       | Countdown duration in seconds (0 = no countdown; must be >= 0)               |
| `home`                  | object  | No       | Default | Home position config for the whole exercise                                  |
| `repetitions`           | integer | No       | 1       | Number of times to repeat the entire segment sequence                        |
| `timing`                | object  | No       | Default | Timing configuration for rates and change thresholds (see below)             |
| `segments`              | array   | Yes      | -       | Array of ExerciseSegment objects (see below). Must contain at least one item |

### About the protocolSchemaVersion Field

The `protocolSchemaVersion` field in the JSON configuration refers to the **Device Interface Protocol JSON Schema Version**, not a config revision number. It indicates which JSON schema format the configuration uses.

**Key Points:**

- **Current Version**: `"1.0"`
- **Default**: If omitted, firmware assumes `"1.0"`
- **Purpose**: Enables forward compatibility when protocol schema changes
- **Increment When**:
  - Major version (e.g., `"2.0"`): Breaking changes (removed/renamed fields, changed semantics)
  - Minor version (e.g., `"1.1"`): New features added (new optional fields, new capabilities)
- **Firmware Behavior**: Currently no enforcement or validation (documentation only)

For complete versioning semantics across the system, see `docs/versioning.md`.

### ExerciseSegment Fields

| Field             | Type          | Required | Default | Options                         | Description                                                                                                                                    |
| ----------------- | ------------- | -------- | ------- | ------------------------------- | ---------------------------------------------------------------------------------------------------------------------------------------------- |
| `max_duration_ms` | integer       | No       | 30000   | 0 < max_duration_ms <= 300000   | Maximum duration in milliseconds                                                                                                               |
| `end_conditions`  | array[object] | No       | []      | [{"type": "stability", ...}]    | Conditions that can end segment early                                                                                                          |
| `home_movement`   | object        | No       | null    | See Home Movement Configuration | Time-based offsets to the home position during the segment (omit to disable)                                                                   |
| `latency_ms`      | integer       | No       | 0       | 0 <= latency_ms <= 1000         | Feedback latency in milliseconds applied to audio and haptic feedback only (0 = no latency, 1000 = max). Does NOT affect streaming timestamps. |
| `audio`           | object        | No       | null    | See Audio Configuration         | Audio feedback configuration (if omitted, audio is disabled)                                                                                   |
| `haptic`          | object        | No       | null    | See Haptic Configuration        | Haptic feedback configuration (if omitted, haptic is disabled)                                                                                 |
| `deadzone`        | object        | No       | null    | See Deadzone Configuration      | Deadzone configuration with shape and per-axis settings (if omitted, deadzone is disabled)                                                     |
| `metronome`       | object        | No       | null    | See Metronome Configuration     | Metronome timing pattern configuration                                                                                                         |
| `streaming`       | object        | No       | null    | See Streaming Configuration     | Stream mode configuration for each data type                                                                                                   |

## BLE/Serial Usage

To send an exercise configuration:

1. **BLE**: Send JSON string through the COMMANDS characteristic
   - JSON configs >512 bytes are automatically chunked via BLE MTU
2. **Serial**: Send JSON string via Serial (921600 baud)

The device will parse the JSON, validate the configuration, and immediately start the exercise if valid. Invalid configurations will return an error message.

## Using the Repetitions Field

The `repetitions` field allows you to repeat the entire segment sequence multiple times without duplicating segment definitions. This is particularly useful for exercises with repetitive patterns, significantly reducing JSON size.

### Example: Stabilizing Jumps Study

```jsonc
{
  "name": "Stabilizing Jumps - 2 Jumps",
  "repetitions": 2,  // Repeat the 2-segment sequence twice
  "segments": [
    // Define segments once, repeat them N times
    {"max_duration_ms": 10000, "end_conditions": [...]},
    {"max_duration_ms": 5000, "audio": {"gain": 1.0}, "haptic": {"mode": "linear", "input": "roll", "saturation_deg": 15.0, "max_intensity": 1.0}, ...}
  ]
}
```

### How It Works

1. The device executes all segments in sequence
2. When reaching the last segment, if `currentRepeatCount < repetitions - 1`:
   - Increment repetition counter
   - Reset to first segment
   - Continue execution
3. After all repetitions complete, the exercise ends

### Notes

- Default value is `repetitions: 1` (no repetition)
- Segment transitions between repetitions are tracked in the data

## Home Configuration

The home configuration sets the zero point and the axis orientation for the head. It aligns the head frame with the IMU orientation.

### Structure

```json
{
  "home": {
    "homing_contribution_norm": 0.5,
    "baseline_contribution_norm": 0.5,
    "adaptation_mode": "ema",
    "ema_tc_ms": 100000
  }
}
```

### Home Configuration Fields

| Field                        | Type    | Required | Default | Options                                | Description                                                 |
| ---------------------------- | ------- | -------- | ------- | -------------------------------------- | ----------------------------------------------------------- |
| `homing_contribution_norm`   | number  | No       | 1.0     | 0 <= `homing_contribution_norm` <= 1   | Weight applied to a homing event sample                     |
| `baseline_contribution_norm` | number  | No       | 0       | 0 <= `baseline_contribution_norm` <= 1 | Weight applied from the persisted baseline home for user_id |
| `adaptation_mode`            | string  | No       | "ema"   | "ema", "avg"                           | The type of home position drift correction                  |
| `ema_tc_ms`                  | integer | No       | 100000  | 5000 <= `ema_tc_ms` <= 1000000         | EMA time constant in ms for the EMA adaptation type         |

Notes

- `homing_contribution_norm` and `baseline_contribution_norm` are applied independently (no normalization). Set a value to 0 to ignore that contribution.

### Home Position System Flow

The following flowchart shows how baseline loading, homing events, and continuous adaptation work together throughout an exercise:

```mermaid
flowchart TD
    Start[Exercise Start] --> LoadCalib[Load User Calibration<br/> from NVS]
    LoadCalib --> CheckBaseline{Baseline<br/>Exists?}

    CheckBaseline -->|Yes| LoadBaseline[Load Baseline Home<br/>Weight: baseline_contribution_norm]
    CheckBaseline -->|No| NoBaseline[Home = 0°<br/>hasSetPosition = false]

    LoadBaseline --> SetFlag1[hasSetPosition = true]

    SetFlag1 --> Countdown[Countdown Phase]
    NoBaseline --> Countdown

    Countdown --> SecondBeep[Second Beep - Capture Current Position]

    SecondBeep --> CheckSet{hasSetPosition?}
    CheckSet -->|No| Initialize[Initialize Home Position<br/>Home = 100% current position]
    CheckSet -->|Yes| WeightedHoming[Trigger Homing Event<br/>Weight: homing_contribution_norm<br/>Blend baseline with current position]

    Initialize --> ExerciseActive[Exercise Running]
    WeightedHoming --> ExerciseActive

    ExerciseActive --> Adaptation[Continuous Adaptation<br/>EMA: time-based alpha<br/>AVG: sample-count alpha]

    Adaptation --> ManualHoming{User triggers<br/>'home' command?}
    ManualHoming -->|Yes| ManualEvent[Trigger Homing Event<br/>Weight: homing_contribution_norm]
    ManualEvent --> Adaptation
    ManualHoming -->|No| CheckEnd{Exercise<br/>Complete?}

    CheckEnd -->|No| Adaptation
    CheckEnd -->|Yes| SaveBaseline[Blend & Save New Baseline<br/>new = 90% old + 10% current<br/>Save to NVS for user_id]

    SaveBaseline --> End[Exercise End]

    style LoadBaseline fill:#e1f5ff
    style WeightedHoming fill:#e1f5ff
    style ManualEvent fill:#ffe1e1
    style SaveBaseline fill:#e1ffe1
    style Adaptation fill:#fff4e1
```

**Key Points:**

- **Baseline Loading** (blue): Applied with `baseline_contribution_norm` weight at initialization
- **Homing Events** (pink): Applied with `homing_contribution_norm` weight
  - Automatic: At exercise start (captures current position)
  - Manual: When user triggers `home` command during exercise
- **Continuous Adaptation** (yellow): Happens every sample during exercise
  - EMA mode: Time-based weighting
  - AVG mode: Sample-count based weighting
- **Baseline Saving** (green): Accumulated home saved for next exercise (90% old + 10% new)

### Home Adaptation Modes

#### EMA — Exponential Moving Average ("ema")

- Continuous EMA (default): on each sample with elapsed `dt`, use `alpha_tc = 1 - exp(-dt / ema_tc_ms)` and update `h ← (1 - alpha_tc)·h + alpha_tc·x`.
- Homing event (override): for that sample only, use `alpha_event = homing_contribution_norm` instead of `alpha_tc`: `h ← (1 - alpha_event)·h + alpha_event·x_h`. Resume continuous EMA afterward.
- Initialization: if `baseline_contribution_norm > 0`, apply a one-time blend at init: `h ← (1 - baseline_contribution_norm)·h + baseline_contribution_norm·baseline_home`.

#### AVG — Running Average ("avg")

Compute a running average based on an assumed sample count over the exercise. Example: for a 5-second exercise at 100 Hz, there are 100 samples per second, 500 total samples. Initialize with the persisted baseline if `baseline_contribution_norm > 0` by setting `sample_count = total_samples * baseline_contribution_norm` and `avg = baseline_home`. At a homing event, set `new_sample_count = sample_count + total_samples * homing_contribution_norm`, then `avg = avg * (sample_count / new_sample_count) + homing_pos / new_sample_count`.

Note: Mode names are lower case in the JSON (`"ema"`, `"avg"`).

### Home Configuration Examples

**AVG example**

```json
{
  "home": {
    "homing_contribution_norm": 0.5,
    "baseline_contribution_norm": 0.5,
    "adaptation_mode": "avg"
  }
}
```

**EMA example**

```json
{
  "home": {
    "homing_contribution_norm": 0.5,
    "baseline_contribution_norm": 0.5,
    "adaptation_mode": "ema",
    "ema_tc_ms": 100000
  }
}
```

## Timing Configuration

The timing configuration controls the sampling rates for IMU data acquisition, output rates for different data streams, and change thresholds that determine when updates are sent.

### Structure

```json
{
  "timing": {
    "imu_sampling_hz": 3840,
    "orientation_output_hz": 100,
    "home_max_output_hz": 10,
    "home_change_threshold_deg": 0.1,
    "deadzone_max_output_hz": 10,
    "deadzone_change_threshold_deg": 0.1,
    "ble_live_frequency_hz": 100
  }
}
```

### Timing Configuration Fields

| Field                          | Type    | Required | Default | Constraints  | Description                                                    |
| ------------------------------ | ------- | -------- | ------- | ------------ | -------------------------------------------------------------- |
| `imu_sampling_hz`              | integer | No       | 3840    | 100-3840 Hz  | IMU data acquisition frequency                                 |
| `orientation_output_hz`        | integer | No       | 100     | 10-500 Hz    | Orientation data output rate for streaming                     |
| `home_max_output_hz`           | integer | No       | 10      | 1-100 Hz     | Maximum home position data output rate                         |
| `home_change_threshold_deg`    | number  | No       | 0.1     | 0.01-5.0 deg | Minimum change in degrees to trigger home position update      |
| `deadzone_max_output_hz`       | integer | No       | 10      | 1-100 Hz     | Maximum deadzone data output rate                              |
| `deadzone_change_threshold_deg`| number  | No       | 0.1     | 0.01-5.0 deg | Minimum change in degrees to trigger deadzone update           |
| `ble_live_frequency_hz`        | integer | No       | 100     | 1-200 Hz     | BLE live streaming frequency (must be ≤ imu_sampling_hz) |

**Warning**: The default configuration (IMU 3840Hz, orientation 100Hz, home/deadzone 10Hz, BLE live 100Hz) operates near the system's safe maximum processing capacity. Increasing any frequency from default values may cause system instability unless other frequencies are reduced to compensate. Test thoroughly when deviating from defaults.

### Field Descriptions

- **imu_sampling_hz**: Controls how fast the device samples the IMU sensors and runs fusion. Higher values provide more precise motion tracking but increase processing load. Fusion runs at the configured IMU sampling rate (no hidden 4kHz floor/override).

- **orientation_output_hz**: Controls the rate at which processed orientation data is output for live streaming and recording. This affects the temporal resolution of the exercise data.

- **home_max_output_hz**: Sets the maximum rate for home position updates. The actual rate may be lower based on when home position changes occur.

- **home_change_threshold_deg**: Minimum change (in degrees) on any axis required to trigger a home position update. Updates are only sent when at least one axis (pitch, roll, or yaw) changes by more than this threshold. Lower values provide finer granularity but increase bandwidth usage.

- **deadzone_max_output_hz**: Sets the maximum rate for deadzone parameter updates. The actual rate may be lower based on when deadzone parameters change.

- **deadzone_change_threshold_deg**: Minimum change (in degrees) on any axis required to trigger a deadzone update. Updates are only sent when at least one deadzone threshold changes by more than this amount. Lower values provide finer granularity but increase bandwidth usage.

- **ble_live_frequency_hz**: Controls the rate at which live orientation data is streamed over BLE during exercise execution. This must be less than or equal to `imu_sampling_hz`. Lower values reduce BLE bandwidth usage while maintaining full data recording. For example, setting this to 30 Hz while keeping `orientation_output_hz` at 100 Hz will stream live data at 30 Hz but record at 100 Hz. You can also set a higher BLE rate than the output rate (e.g., 200 Hz BLE with 100 Hz output) - in this case, the effective BLE rate will be capped at the output rate.

  **Note:** The BLE live frequency is approximate and uses a skip-factor algorithm based on the orientation output rate. If the requested BLE rate exceeds the output rate, data is sent at the output rate.

### Examples

**High-precision configuration**:

```json
{
  "timing": {
    "imu_sampling_hz": 3840,
    "orientation_output_hz": 200,
    "home_max_output_hz": 20,
    "home_change_threshold_deg": 0.05,
    "deadzone_max_output_hz": 20,
    "deadzone_change_threshold_deg": 0.05,
    "ble_live_frequency_hz": 100
  }
}
```

**Low-bandwidth configuration**:

```json
{
  "timing": {
    "imu_sampling_hz": 1000,
    "orientation_output_hz": 50,
    "home_max_output_hz": 5,
    "home_change_threshold_deg": 0.5,
    "deadzone_max_output_hz": 5,
    "deadzone_change_threshold_deg": 0.5,
    "ble_live_frequency_hz": 30
  }
}
```

**Reduced live streaming** (record at 100Hz, stream at 30Hz):

```json
{
  "timing": {
    "imu_sampling_hz": 3840,
    "orientation_output_hz": 100,
    "home_max_output_hz": 10,
    "home_change_threshold_deg": 0.1,
    "deadzone_max_output_hz": 10,
    "deadzone_change_threshold_deg": 0.1,
    "ble_live_frequency_hz": 30
  }
}
```

**Default configuration** (omit timing object):

```jsonc
// Default rates: IMU 3840Hz, orientation 100Hz, home/deadzone 10Hz, BLE live 100Hz
// Default thresholds: 0.1 degrees for both home and deadzone
// Warning: This operates at system limit - see constraints above
```

## Home Movement Configuration

Home Movement applies an additional translation after the Home position transformation. For live tracking, the pre-home_movement orientation data is streamed, and the home_movement translation is sent with home position updates.

### Structure

```json
{
  "home_movement": {
    "period_ms": 5000,
    "path": [
      {
        "roll_deg": -5,
        "pitch_deg": -5,
        "time_ms": 0
      },
      {
        "roll_deg": -5,
        "pitch_deg": 5,
        "time_ms": 1250
      },
      {
        "roll_deg": 5,
        "pitch_deg": 5,
        "time_ms": 2500
      },
      {
        "roll_deg": 5,
        "pitch_deg": -5,
        "time_ms": 3750
      }
    ]
  }
}
```

### Home Movement Configuration Fields

| Field       | Type              | Required | Default        | Options | Description                                        |
| ----------- | ----------------- | -------- | -------------- | ------- | -------------------------------------------------- |
| `period_ms` | integer           | No       | not set (once) | > 0     | Repeat period in milliseconds (wrap using modulo). |
| `path`      | array[Path Point] | No       | []             | -       | Time-ordered path points for linear interpolation. |

**Path Point**

| Field       | Type    | Required | Default | Options                  | Description                                  |
| ----------- | ------- | -------- | ------- | ------------------------ | -------------------------------------------- |
| `roll_deg`  | number  | Yes      | -       | -45 <= `roll_deg` <= 45  | Relative roll offset at this time (degrees)  |
| `pitch_deg` | number  | Yes      | -       | -45 <= `pitch_deg` <= 45 | Relative pitch offset at this time (degrees) |
| `yaw_deg`   | number  | No       | 0       | -45 <= `yaw_deg` <= 45   | Relative yaw offset at this time (degrees)   |
| `time_ms`   | integer | Yes      | -       | >= 0                     | Time point within the period/segment         |

Notes

- Offsets are relative to the base home; the device applies base home and then current path offset.
- Interpolation is linear (no easing) between consecutive points.
- **Period Behavior:**
  - **Omitted or 0**: Path executes once (one-shot mode). After the last waypoint time, the offset remains at the last waypoint values.
  - **Explicit value > 0**: Path loops using modulo (`elapsed_time % period_ms`).
    - ⚠️ If `period_ms < path.back().time_ms`, waypoints after `period_ms` will never be reached due to wraparound.
    - Example: Path spans 0-5000ms with `period_ms: 3000` → Only waypoints 0-3000ms are reachable.

### Examples

Example — periodic sway including yaw

```json
{
  "home_movement": {
    "period_ms": 4000,
    "path": [
      { "time_ms": 0, "roll_deg": 0, "pitch_deg": 0, "yaw_deg": 0 },
      { "time_ms": 1000, "roll_deg": 5, "pitch_deg": 0, "yaw_deg": 5 },
      { "time_ms": 2000, "roll_deg": 0, "pitch_deg": 0, "yaw_deg": 0 },
      { "time_ms": 3000, "roll_deg": -5, "pitch_deg": 0, "yaw_deg": -5 }
    ]
  }
}
```

Example — single pass (no period)

```json
{
  "home_movement": {
    "path": [
      { "time_ms": 0, "roll_deg": 0, "pitch_deg": 0 },
      { "time_ms": 1500, "roll_deg": 10, "pitch_deg": 0 },
      { "time_ms": 3000, "roll_deg": 0, "pitch_deg": 0 }
    ]
  }
}
```

## Audio Configuration

The audio configuration controls all aspects of audio feedback using intuitive degree-based parameters. If the `audio` field is omitted, audio feedback is disabled.

### Structure

```json
{
  "audio": {
    "gain": 1.0,
    "smoothing_ms": 0.33,
    "frequency": {
      "inputs": [{ "axis": "pitch", "invert": false }],
      "base_hz": 400,
      "min_hz": 200,
      "max_hz": 1200,
      "hz_per_deg": 80,
      "curve": "linear",
      "aggregation": "euclidean"
    },
    "stereo_balance": {
      "inputs": [{ "axis": "roll" }],
      "full_pan_deg": 15,
      "center_behavior": "both_half",
      "aggregation": "sum"
    },
    "amplitude": {
      "inputs": [
        { "axis": "pitch" },
        { "axis": "roll" }
      ],
      "base": 0.0,
      "saturation_deg": 10,
      "curve": "sqrt",
      "aggregation": "euclidean"
    }
  }
}
```

### Audio Configuration Fields

| Field            | Type   | Required | Default                                        | Options                       | Description                                     |
| ---------------- | ------ | -------- | ---------------------------------------------- | ----------------------------- | ----------------------------------------------- |
| `gain`           | number | No       | 1.0                                            | 0 < `gain` <= 10              | Master gain multiplier applied after mixing.    |
| `smoothing_ms`   | number | No       | 0.33                                           | > 0                           | EMA smoothing time constant in milliseconds.    |
| `frequency`      | object | No       | Static tone at `base_hz` when `inputs` omitted | See frequency parameter.      |
| `stereo_balance` | object | No       | Centered audio using `center_behavior`         | See stereo balance parameter. |
| `amplitude`      | object | No       | Full amplitude (1.0)                           | See amplitude parameter.      |
| `timbre`         | object | No       | Disabled (pure sine) when `inputs` omitted     | See timbre parameter.         |

`gain` and `smoothing_ms` apply globally. Each parameter object nested under `audio` is optional; omit it to leave that modality at its firmware default. The default `smoothing_ms` of 0.33ms provides minimal smoothing for responsive audio feedback.

**Empty Inputs Behavior:**

- **Frequency**: No inputs = constant tone at `base_hz`
- **Stereo Balance**: No inputs = centered (uses `center_behavior`)
- **Amplitude**: No inputs = full amplitude (1.0)
- **Timbre**: No inputs = disabled (pure sine wave, no harmonics)

### Axis Inputs

Each parameter consumes an `inputs` array that reads device axes after deadzone processing.

| Field    | Type    | Required | Default | Description                                       |
| -------- | ------- | -------- | ------- | ------------------------------------------------- |
| `axis`   | string  | Yes      | -       | Source axis (`pitch`, `roll`, `yaw`).             |
| `invert` | boolean | No       | false   | Flips the sign of the incoming axis contribution. |

Multiple entries allow combining axes; omit `inputs` to leave a parameter static.

### Frequency Parameter

Controls the tone frequency based on head orientation in degrees.

| Field         | Type          | Required | Default       | Range/Options                            | Description                                   |
| ------------- | ------------- | -------- | ------------- | ---------------------------------------- | --------------------------------------------- |
| `inputs`      | array[object] | No       | `[]`          | -                                        | Axis contributions that drive frequency.      |
| `base_hz`     | number        | No       | 400           | 20-20000                                 | Center frequency in Hz at 0° (head level).    |
| `min_hz`      | number        | No       | = `base_hz`   | 20-20000                                 | Minimum frequency (enables bidirectional).    |
| `max_hz`      | number        | No       | 1200          | 20-20000                                 | Maximum frequency at positive tilt.           |
| `hz_per_deg`  | number        | No       | 80            | > 0                                      | Hz change per degree of tilt.                 |
| `curve`       | string        | No       | `linear`      | linear, log, exp, square, sqrt, sigmoid  | Scaling curve applied to normalized input.    |
| `aggregation` | string        | No       | `euclidean`   | sum, euclidean, manhattan, max           | How multiple axis inputs are combined.        |

**Frequency Calculation:**
1. Extract degree values from each input axis
2. Aggregate using the specified method
3. Calculate frequency change: `delta_hz = hz_per_deg × curve(|aggregated| / reference)`
4. If bidirectional (`min_hz < base_hz`) and aggregated is negative: `freq = base_hz - delta_hz` (clamped to `min_hz`)
5. Otherwise: `freq = base_hz + delta_hz` (clamped to `max_hz`)

**Bidirectional Frequency:**
When `min_hz < base_hz`, the frequency can go below the base frequency:
- **Positive aggregated value** → frequency increases toward `max_hz`
- **Negative aggregated value** → frequency decreases toward `min_hz`
- Only `sum` and `max` aggregations preserve sign for bidirectional behavior
- `euclidean` and `manhattan` produce magnitude only, so can't go below `base_hz`

### Stereo Balance Parameter

Controls left/right panning based on head orientation in degrees.

| Field             | Type          | Required | Default       | Options                                    | Description                                   |
| ----------------- | ------------- | -------- | ------------- | ------------------------------------------ | --------------------------------------------- |
| `inputs`          | array[object] | No       | `[]`          | -                                          | Axis contributions for left/right balance.    |
| `full_pan_deg`    | number        | No       | 15            | ≥ 0                                        | Degrees of tilt for full left or right pan.   |
| `center_behavior` | string        | No       | `both_half`   | silent, both_full, both_half, both_quarter | Audio output when at center (0°).             |
| `aggregation`     | string        | No       | `sum`         | sum, euclidean, manhattan, max             | How multiple axis inputs are combined.        |

**Stereo Panning Behavior:**
- At exactly 0°: Uses `center_behavior` to determine left/right amplitudes
- From 0° to ±`full_pan_deg`: Linear crossfade from center to full pan
- Beyond ±`full_pan_deg`: Full pan (L:1.0, R:0.0 or L:0.0, R:1.0)
- If `full_pan_deg = 0`: Hard pan with no crossfade zone

**Center Behavior Options:**

| Mode           | Left | Right | Description                           |
| -------------- | ---- | ----- | ------------------------------------- |
| `silent`       | 0.0  | 0.0   | No audio output at center             |
| `both_full`    | 1.0  | 1.0   | Full volume in both channels          |
| `both_half`    | 0.5  | 0.5   | Half volume in both channels (default)|
| `both_quarter` | 0.25 | 0.25  | Quarter volume in both channels       |

### Amplitude Parameter

Controls overall audio amplitude based on head orientation in degrees.

| Field            | Type          | Required | Default     | Options                                  | Description                                     |
| ---------------- | ------------- | -------- | ----------- | ---------------------------------------- | ----------------------------------------------- |
| `inputs`         | array[object] | No       | `[]`        | -                                        | Axis contributions that control amplitude.      |
| `base`           | number        | No       | 0.0         | 0-1                                      | Base amplitude when head is level (at 0°).      |
| `saturation_deg` | number        | No       | 10          | > 0                                      | Degrees of tilt for full amplitude (1.0).       |
| `curve`          | string        | No       | `sqrt`      | linear, log, exp, square, sqrt, sigmoid  | Output curve applied to normalized tilt.        |
| `aggregation`    | string        | No       | `euclidean` | sum, euclidean, manhattan, max           | How multiple axis inputs are combined.          |

**Amplitude Calculation:**
```
normalized = |aggregated_degrees| / saturation_deg  (clamped to 0-1)
amplitude = base + (1 - base) × curve(normalized)
```

- At 0°: Output = `base`
- At `saturation_deg` or beyond: Output = 1.0 (full amplitude)
- The `base` parameter allows audio to play even when perfectly centered

### Timbre Parameter

Controls front/back audio perception via harmonic content modulation. This adds harmonics and sub-harmonics to the fundamental frequency to create brightness/darkness cues that can help convey front/back spatial information.

| Field                  | Type          | Required | Default   | Options                                  | Description                                         |
| ---------------------- | ------------- | -------- | --------- | ---------------------------------------- | --------------------------------------------------- |
| `inputs`               | array[object] | No       | `[]`      | -                                        | Axis contributions (empty = disabled/pure sine).    |
| `front_saturation_deg` | number        | No       | 15        | > 0                                      | Degrees of tilt for 100% front (bright) sound.      |
| `back_saturation_deg`  | number        | No       | 15        | > 0                                      | Degrees of tilt for 100% back (dark) sound.         |
| `curve`                | string        | No       | `linear`  | linear, log, exp, square, sqrt, sigmoid  | Scaling curve applied to normalized tilt.           |
| `aggregation`          | string        | No       | `sum`     | sum, euclidean, manhattan, max           | How multiple axis inputs are combined.              |

**Timbre Behavior:**

- **At 0°**: Pure sine wave (no harmonics added)
- **Positive tilt → Front (bright)**: High harmonics become active (2x and 3x fundamental)
- **Negative tilt → Back (dark)**: Sub-harmonics become active (0.33x and 0.5x fundamental)
- Only `sum` and `max` aggregations preserve sign for bidirectional timbre control

**Timbre Calculation:**
```
if aggregated_degrees > 0:
    front_intensity = curve(aggregated_degrees / front_saturation_deg) clamped to 0-1
else:
    back_intensity = curve(|aggregated_degrees| / back_saturation_deg) clamped to 0-1
```

**Fixed Harmonic Ratios:**
- Front (bright) at full saturation: 2x harmonic at 50%, 3x harmonic at 40%
- Back (dark) at full saturation: 0.33x sub-harmonic at 50%, 0.5x sub-harmonic at 60%

**Example - Front/back from pitch:**
```json
{
  "audio": {
    "timbre": {
      "inputs": [{"axis": "pitch"}],
      "front_saturation_deg": 15,
      "back_saturation_deg": 15,
      "aggregation": "sum"
    }
  }
}
```

In this example, looking up (positive pitch) creates a brighter sound, while looking down (negative pitch) creates a darker, bassier sound.

### Curve Types

All parameters support the following scaling curves:

| Curve     | Formula                           | Behavior                                |
| --------- | --------------------------------- | --------------------------------------- |
| `linear`  | `x`                               | Direct proportional response            |
| `log`     | `log(1 + x) / log(2)`             | Quick initial rise, slows toward end    |
| `exp`     | `(e^x - 1) / (e - 1)`             | Slow initial response, accelerates      |
| `square`  | `x²`                              | Slow initial, then accelerating         |
| `sqrt`    | `√x`                              | Quick initial, then decelerating        |
| `sigmoid` | `1 / (1 + e^(-12×(x - 0.5)))`     | S-curve with smooth start and end       |

### Aggregation Types

Controls how multiple axis inputs are combined:

| Type        | Formula                    | Sign Preserved | Best For                          |
| ----------- | -------------------------- | -------------- | --------------------------------- |
| `sum`       | `Σ values`                 | Yes            | Directional (stereo, bidir freq)  |
| `euclidean` | `√(Σ values²)`             | No             | Smooth magnitude (default)        |
| `manhattan` | `Σ |values|`               | No             | Linear magnitude                  |
| `max`       | `max(values)` with sign    | Yes            | Dominant axis response            |

**Sign Preservation:**
- `sum` and `max` preserve sign → can trigger bidirectional frequency and directional stereo
- `euclidean` and `manhattan` return magnitude only → always positive

### Examples

**Basic pitch-to-frequency, roll-to-stereo:**

```json
{
  "audio": {
    "gain": 1.0,
    "frequency": {
      "inputs": [{ "axis": "pitch" }],
      "base_hz": 400,
      "max_hz": 1200,
      "hz_per_deg": 80
    },
    "stereo_balance": {
      "inputs": [{ "axis": "roll" }],
      "full_pan_deg": 15,
      "center_behavior": "both_half"
    },
    "amplitude": {
      "inputs": [{ "axis": "pitch" }, { "axis": "roll" }],
      "saturation_deg": 10,
      "curve": "sqrt"
    }
  }
}
```

**Bidirectional frequency (pitch up = higher, pitch down = lower):**

```json
{
  "audio": {
    "frequency": {
      "inputs": [{ "axis": "pitch" }],
      "base_hz": 600,
      "min_hz": 200,
      "max_hz": 1400,
      "hz_per_deg": 40,
      "aggregation": "sum"
    }
  }
}
```

**Constant tone with amplitude from movement:**

```json
{
  "audio": {
    "frequency": {
      "base_hz": 440
    },
    "amplitude": {
      "inputs": [{ "axis": "pitch" }, { "axis": "roll" }],
      "base": 0.2,
      "saturation_deg": 15,
      "curve": "sigmoid"
    }
  }
}
```

**Silent at center, audio only when off-balance:**

```json
{
  "audio": {
    "stereo_balance": {
      "inputs": [{ "axis": "roll" }],
      "full_pan_deg": 10,
      "center_behavior": "silent"
    },
    "amplitude": {
      "inputs": [{ "axis": "pitch" }, { "axis": "roll" }],
      "base": 0.0,
      "saturation_deg": 5
    }
  }
}
```

**Audio Disabled:**

```jsonc
// Simply omit the audio field - no audio configuration needed
```

## Haptic Configuration

The haptic configuration controls vibration/haptic feedback. If the `haptic` field is omitted, haptic feedback is disabled.

### Structure

```json
{
  "haptic": {
    "mode": "binary",
    "input": "roll",
    "invert": false,
    "saturation_deg": 15.0,
    "max_intensity": 1.0
  }
}
```

### Haptic Modes

- `binary`: Motor engages at `max_intensity` when outside the deadzone, off otherwise. The `saturation_deg` parameter is ignored in this mode. **(default)**
- `linear`: Intensity scales linearly from 0 at the deadzone edge to `max_intensity` at `saturation_deg`. Formula: `intensity = clamp(angle / saturation_deg, 0, 1) * max_intensity`

### Haptic Configuration Fields

| Field            | Type    | Required | Default  | Options                | Description                                                    |
| ---------------- | ------- | -------- | -------- | ---------------------- | -------------------------------------------------------------- |
| `mode`           | string  | No       | `binary` | `linear`, `binary`     | Haptic output behavior.                                        |
| `input`          | string  | No       | `roll`   | `pitch`, `roll`, `yaw` | Source axis for haptic feedback.                               |
| `invert`         | boolean | No       | false    | -                      | Flips the sign of the incoming axis.                           |
| `saturation_deg` | number  | No       | 15.0     | 1.0-45.0               | Angle (degrees) at which output reaches max (linear mode only) |
| `max_intensity`  | number  | No       | 1.0      | 0 < value <= 1.0       | Upper bound for motor drive (also on-level for `binary`).      |

### Examples

**Default binary response (roll axis)**

```jsonc
{
  "haptic": {}
}
```

**Linear with custom saturation angle**

```json
{
  "haptic": {
    "mode": "linear",
    "input": "pitch",
    "saturation_deg": 10.0,
    "max_intensity": 0.8
  }
}
```

**Binary alert on roll with inversion**

```json
{
  "haptic": {
    "mode": "binary",
    "input": "roll",
    "invert": true,
    "max_intensity": 0.4
  }
}
```

**Haptic Disabled**

```jsonc
// Simply omit the haptic field - no haptic configuration needed
```

## Deadzone Configuration

The deadzone configuration provides control over the amount of feedback given. It transforms the space and sets everything inside the deadzone to zero.

### Structure

```json
{
  "deadzone": {
    "shape": "ellipse",
    "variance_tracking": "per_segment",
    "shared": {
      "apply_to": ["pitch", "roll"],
      "mode": "adaptive",
      "transition_ms": 2000,
      "adaptive": {
        "init_size_deg": 4.0,
        "sd_factor": { "init": 1.5, "target": 1.2 },
        "ema_tc_ms": { "init": 500, "target": 5000 },
        "size_bounds_deg": { "min": 0.5, "max": 6.0 }
      }
    },
    "yaw": {
      "mode": "static",
      "transition_ms": 1000,
      "static": {
        "size_deg": { "init": 2.5, "target": 1.0 }
      }
    }
  }
}
```

**Notes**

- **Configuration Resolution**:
  1. Check for explicit `pitch`, `roll`, or `yaw` config
  2. If not found, check if axis is in `shared.apply_to` (or if `apply_to` is omitted or empty `[]`, all axes use shared)
  3. If not found in either, axis is **disabled** (no deadzone on that axis)
- **Disabled Axis Behavior**: Disabled axes **pass through unchanged** - orientation values are neither zeroed nor scaled. Only enabled axes participate in deadzone calculations. For ellipse shape, only enabled axes contribute to the normalized distance.
- **Disabling Axes**: Axes not listed in `shared.apply_to` and without explicit config are disabled
- **Disabling Deadzone Entirely**: Omit the `deadzone` field or set `"deadzone": null`

### Configuration Fields

| Field               | Type                        | Required | Default       | Options                                              | Description                              |
| ------------------- | --------------------------- | -------- | ------------- | ---------------------------------------------------- | ---------------------------------------- |
| `shape`             | string                      | No       | "rect"        | "rect", "ellipse"                                    | Deadzone boundary shape                  |
| `variance_tracking` | string                      | No       | "per_segment" | "per_exercise", "per_segment", "per_metronome_phase" | Movement variance tracking mode          |
| `shared`            | object(Shared Axis Config)  | No       | -             | See Shared Axis Configuration                        | Shared config for multiple axes          |
| `pitch`             | object(Axis Configuration)  | No       | -             | See Axis Configuration                               | Pitch-specific config (overrides shared) |
| `roll`              | object(Axis Configuration)  | No       | -             | See Axis Configuration                               | Roll-specific config (overrides shared)  |
| `yaw`               | object(Axis Configuration)  | No       | -             | See Axis Configuration                               | Yaw-specific config (overrides shared)   |

**Variance Tracking Modes:**

Controls how the adaptive deadzone tracks movement variance:

- **`"per_exercise"`**: Track variance across the entire exercise
  - RMS (Root Mean Square) tracking persists across all segment boundaries
  - Deadzone continues learning throughout the entire exercise
  - Use when: You want the deadzone to adapt based on the complete exercise history

- **`"per_segment"`**: Track variance per segment (**default**)
  - RMS tracking resets at each segment boundary
  - Each segment starts with fresh variance tracking
  - Use when: Different segments represent distinct difficulty levels or conditions

- **`"per_metronome_phase"`**: Track variance separately for each metronome phase
  - Separate RMS tracker for each metronome phase within the segment (up to 8 phases)
  - Each phase independently adapts its deadzone based on movement in that phase
  - Use when: Exercise has repeating metronome patterns with varying difficulty per phase
  - Example: Phase 0 (eyes open) vs Phase 1 (eyes closed) need different deadzones

#### Shared Axis Configuration

The `shared` block defines configuration that applies to multiple axes at once. Use `apply_to` to specify which axes, or omit it to apply to all three axes.

| Field           | Type                    | Required | Default                  | Options              | Description                            |
| --------------- | ----------------------- | -------- | ------------------------ | -------------------- | -------------------------------------- |
| `apply_to`      | array[string]           | No       | ["pitch", "roll", "yaw"] | Any combination      | Which axes this config applies to      |
| `mode`          | string                  | No       | "adaptive"               | "static", "adaptive" | Deadzone calculation mode              |
| `transition_ms` | integer                 | No       | 0                        | 0-60000 ms           | Transition duration for all parameters |
| `static`        | object(Static Fields)   | No\*     | -                        | See Static Fields    | Required when mode="static"            |
| `adaptive`      | object(Adaptive Fields) | No\*     | -                        | See Adaptive Fields  | Required when mode="adaptive"          |

#### Axis Configuration (for pitch, roll, yaw)

Explicit axis configurations override the `shared` config for that specific axis.

| Field           | Type                    | Required | Default    | Options              | Description                            |
| --------------- | ----------------------- | -------- | ---------- | -------------------- | -------------------------------------- |
| `mode`          | string                  | No       | "adaptive" | "static", "adaptive" | Deadzone calculation mode              |
| `transition_ms` | integer                 | No       | 0          | 0-60000 ms           | Transition duration for all parameters |
| `static`        | object(Static Fields)   | No\*     | -          | See Static Fields    | Required when mode="static"            |
| `adaptive`      | object(Adaptive Fields) | No\*     | -          | See Adaptive Fields  | Required when mode="adaptive"          |

#### Static Fields

| Field      | Type                    | Required | Default     | Constraints      | Description                                              |
| ---------- | ----------------------- | -------- | ----------- | ---------------- | -------------------------------------------------------- |
| `size_deg` | object(TransitionValue) | No       | {init: 4.0} | 0.1-25.0 degrees | Size with `init` (required) and optional `target` values |

#### Adaptive Fields

| Field             | Type                    | Required | Default             | Constraints      | Description                                        |
| ----------------- | ----------------------- | -------- | ------------------- | ---------------- | -------------------------------------------------- |
| `init_size_deg`   | number                  | No       | 4.0                 | 0.1-25.0 degrees | Initial size before adaptive calculation begins    |
| `sd_factor`       | object(TransitionValue) | No       | {init: 1.0}         | 0.3-5.0          | Standard deviation multiplier with `init`/`target` |
| `ema_tc_ms`       | object(TransitionValue) | No       | {init: 5000}        | 10-60000 ms      | EMA time constant with `init`/`target`             |
| `size_bounds_deg` | object(Bounds)          | No       | {min: 0.1, max: 25} | 0.1-25.0 degrees | Safety bounds with `min`/`max`                     |

#### TransitionValue (init/target)

Some deadzone parameters use a two-field object to enable smooth transitions over `transition_ms`.

| Field    | Type   | Required | Default        | Description                                          |
| -------- | ------ | -------- | -------------- | ---------------------------------------------------- |
| `init`   | number | Yes      | -              | Initial value applied at the start of the segment.   |
| `target` | number | No       | same as `init` | Value to transition toward; if omitted, equals init. |

#### Transition Timing

- Start: transitions begin when the segment (and deadzone) becomes active
- Progress: linear from `init` to `target` over `transition_ms`; after that, values stay at `target`.
- Repetitions: when `repetitions > 1`, each new pass of the segment restarts transitions from `init`.
- Phases: with `variance_tracking = "per_metronome_phase"`, transitions do not reset at phase boundaries; they run once across all phases. A phase is the interval between metronome beats (single phase if no metronome).
- Axes: pitch, roll, and yaw transition independently based on their configuration (from `shared` or explicit axis config).

#### Bounds (min/max)

Some deadzone parameters define lower/upper limits using a two-field object.

| Field | Type   | Required | Default | Description                         |
| ----- | ------ | -------- | ------- | ----------------------------------- |
| `min` | number | No       | 0.1     | Lower bound for the parameter value |
| `max` | number | No       | 25.0    | Upper bound for the parameter value |

### Shapes and Behavior

**Rectangular**: Independent axis thresholds (3D box/cube)

- Formula: `abs(pitch) < pitchThreshold && abs(roll) < rollThreshold && abs(yaw) < yawThreshold`

**Ellipse**: Ellipsoidal boundary with independent axis radii (3D ellipsoid/sphere)

- Formula: `(pitch/pitchRadius)² + (roll/rollRadius)² + (yaw/yawRadius)² < 1`

**Axis Modes**:

- **Static**: Fixed `size_deg` with optional transition from `init` to `target`
- **Adaptive**: Size adjusts based on movement statistics using `sd_factor` and `ema_tc_ms`

### Examples

**All Axes Same Config** (simplest - no apply_to needed):

```json
{
  "deadzone": {
    "shape": "ellipse",
    "shared": {
      "mode": "static",
      "static": { "size_deg": { "init": 3.0 } }
    }
  }
}
```

**Pitch and Roll Only** (yaw disabled):

```json
{
  "deadzone": {
    "shape": "ellipse",
    "shared": {
      "apply_to": ["pitch", "roll"],
      "mode": "adaptive",
      "adaptive": { "init_size_deg": 2.0, "sd_factor": { "init": 1.2 } }
    }
  }
}
```

**Roll Only** (pitch and yaw disabled):

```json
{
  "deadzone": {
    "shape": "rect",
    "shared": {
      "apply_to": ["roll"],
      "mode": "static",
      "static": { "size_deg": { "init": 2.0 } }
    }
  }
}
```

**Different Configs Per Axis** (no shared):

```json
{
  "deadzone": {
    "shape": "ellipse",
    "pitch": {
      "mode": "adaptive",
      "adaptive": { "init_size_deg": 2.0 }
    },
    "roll": {
      "mode": "adaptive",
      "adaptive": { "init_size_deg": 3.0 }
    },
    "yaw": {
      "mode": "static",
      "static": { "size_deg": { "init": 5.0 } }
    }
  }
}
```

**Mixed: Shared Base with Yaw Override**:

```json
{
  "deadzone": {
    "shape": "ellipse",
    "shared": {
      "mode": "adaptive",
      "adaptive": { "init_size_deg": 2.0 }
    },
    "yaw": {
      "mode": "static",
      "static": { "size_deg": { "init": 5.0 } }
    }
  }
}
```

**Phase-Based Adaptation** (requires metronome):

```json
{
  "deadzone": {
    "shape": "rect",
    "variance_tracking": "per_metronome_phase",
    "shared": {
      "mode": "adaptive",
      "adaptive": {
        "init_size_deg": 2.0,
        "sd_factor": { "init": 1.2 }
      }
    }
  }
}
```

Phase-based adaptation maintains independent movement statistics for each metronome phase, enabling tighter deadzones during hold phases and more variability during movement phases.

**Shrinking Deadzone** (cube that gets smaller in the first four seconds):

```json
{
  "deadzone": {
    "shape": "rect",
    "shared": {
      "mode": "static",
      "transition_ms": 4000,
      "static": {
        "size_deg": { "init": 5.0, "target": 1.0 }
      }
    }
  }
}
```

**Deadzone Disabled**:

```jsonc
// Simply omit the deadzone field, or:
{ "deadzone": null }
```

## Streaming Configuration

The streaming configuration uses boolean flags to independently control real-time streaming and recording for each data type (orientation, home position, and deadzone).

### Structure

```json
{
  "streaming": {
    "orientation": { "live": true, "record": false },
    "home": { "live": true, "record": true },
    "deadzone": { "live": false, "record": true }
  }
}
```

### Streaming Fields

Each data type (`orientation`, `home`, `deadzone`) is an object with:

| Field    | Type    | Required | Default | Description                       |
| -------- | ------- | -------- | ------- | --------------------------------- |
| `live`   | boolean | No       | false   | Enable real-time streaming        |
| `record` | boolean | No       | false   | Enable recording for later export |

### Defaults

If any `streaming.<type>` object is omitted, it defaults to `{ "live": false, "record": false }`.

### Default Behavior

If the `streaming` object is omitted:

- **orientation**: Defaults to `{ "live": false, "record": false }`
- **home**: Defaults to `{ "live": false, "record": false }`
- **deadzone**: Defaults to `{ "live": false, "record": false }`

### Binary Data Transmission

When streaming is enabled, data is transmitted as binary packets:

- **Orientation**: 9-byte packets on ORIENTATION characteristic (100Hz when `live: true`)
- **Home Position**: 15-byte packets on HOME characteristic (10Hz max when `live: true`)
- **Deadzone**: 9-byte packets on DEADZONE characteristic (10Hz max, includes yaw threshold)
- **Recorded data**: Sent via BATCH characteristic with headers

### Examples

**Real-time only**:

```json
{
  "streaming": {
    "orientation": { "live": true, "record": false },
    "home": { "live": true, "record": false },
    "deadzone": { "live": true, "record": false }
  }
}
```

**Research Data Collection**:

```json
{
  "streaming": {
    "orientation": { "live": false, "record": true },
    "home": { "live": false, "record": true },
    "deadzone": { "live": false, "record": true }
  }
}
```

**Real-time with recording**:

```json
{
  "streaming": {
    "orientation": { "live": true, "record": true },
    "home": { "live": true, "record": true },
    "deadzone": { "live": false, "record": false }
  }
}
```

**Selective streaming**:

```jsonc
{
  "streaming": {
    "orientation": { "live": true, "record": false },
    "deadzone": { "live": false, "record": true }
    // home live = false, record = false because was omitted
  }
}
```

## Metronome Configuration

The metronome feature provides rhythmic audio cues during exercises, useful for pacing, timing training, and rhythmic movement exercises.

### Structure

```json
{
  "metronome": {
    "period_ms": 4000,
    "beats": [
      { "at_ms": 1000 },
      { "at_ms": 3000, "tone_hz": 500, "duration_ms": 200 }
    ]
  }
}
```

If the `metronome` object is omitted, then there will be no metronome data and for the deadzone there is only one phase when per_phase is enabled.

### Metronome Fields

| Field       | Type    | Required | Default | Description                                        |
| ----------- | ------- | -------- | ------- | -------------------------------------------------- |
| `period_ms` | integer | No       | not set | Total cycle duration in milliseconds (must be > 0) |
| `beats`     | array   | Yes      | -       | Array of 1-4 beat objects defining the pattern     |

If `period_ms` is omitted, the device does not supply a default; clients should provide it when a repeating cycle is needed.

### Beat Fields

| Field         | Type    | Required | Default | Constraints                 | Description                                                 |
| ------------- | ------- | -------- | ------- | --------------------------- | ----------------------------------------------------------- |
| `at_ms`       | integer | Yes      | -       | 0 <= `at_ms`< `period_ms`   | Absolute timestamp within period when this beat should play |
| `tone_hz`     | number  | No       | 400 Hz  | 50 <= `tone_hz` <= 3000     | Tone frequency in Hz                                        |
| `duration_ms` | integer | No       | 100 ms  | 10 <= `duration_ms` <= 1000 | Duration of a tone                                          |

### How It Works

1. **Timing Pattern**: Beats define absolute times within the period when tones should play
2. **Tone Generation**: Each beat plays a `duration_ms` long tone at the specified frequency
3. **Cycle Repetition**: The pattern repeats every `period_ms` milliseconds

### Example Timing

With the configuration above:

- At 1 second: 400Hz tone for 0.1s
- At 3 seconds: 500Hz tone for 0.2s
- At 4 seconds: Cycle restarts
- At 5 seconds (4s + 1s): 400Hz tone again
- At 7 seconds (4s + 3s): 500Hz tone again
- And so on...

### Use Cases

**Rhythmic Balance Training**:

```json
{
  "metronome": {
    "period_ms": 2000,
    "beats": [{ "at_ms": 1000 }, { "at_ms": 1900, "tone_hz": 880 }]
  }
}
```

**Complex Timing Pattern**:

```json
{
  "metronome": {
    "period_ms": 6000,
    "beats": [
      { "at_ms": 1000, "tone_hz": 200 },
      { "at_ms": 2000, "tone_hz": 300 },
      { "at_ms": 4000, "tone_hz": 400, "duration_ms": 300 },
      { "at_ms": 5000, "tone_hz": 500, "duration_ms": 50 }
    ]
  }
}
```

### Audio Mixing

Metronome tones are mixed with orientation-based audio feedback, allowing both to play simultaneously without interruption.

## End Conditions

End events define conditions that can terminate an exercise segment early, before the maximum duration is reached. All end events use an object-based JSON format.

Evaluation: conditions are ORed. The first condition that becomes true ends the current segment immediately. For multi-segment exercises, proceed to the next segment; if the last segment ends, the exercise completes.

### End Condition Structure

All end events follow this structure:

```jsonc
{
  "type": "event_type_name",
  "params": {
    // Event-specific parameters
  }
}
```

**Available Types:**

- `"stability"` - Terminates when orientation stability is achieved
- `"jump_landing"` - Terminates when jump landing is detected

**Note**: Time-based termination is handled by `max_duration_ms` on the segment configuration itself, not as an end condition type. Manual termination is available via the `stop_segment` command.

### Stability Events

Terminates when movement standard deviation (in degrees) falls below specified thresholds after a minimum time window.

#### Structure

```json
{
  "type": "stability",
  "params": {
    "ema_tc_ms": 10000,
    "pitch_threshold_deg": 0.5,
    "roll_threshold_deg": 0.5
  }
}
```

#### Parameters

| Field                 | Type    | Required | Range      | Description                                           |
| --------------------- | ------- | -------- | ---------- | ----------------------------------------------------- |
| `ema_tc_ms`           | integer | Yes      | 1000–60000 | EMA time constant for variance tracking (ms)          |
| `pitch_threshold_deg` | number  | No       | 0.0–5.0    | Max allowed pitch standard deviation (0 = disabled)   |
| `roll_threshold_deg`  | number  | No       | 0.0–5.0    | Max allowed roll standard deviation (0 = disabled)    |

#### Implementation Details

- Variance is tracked using EMA: `σ² = α * deviation² + (1-α) * σ²_prev` where `α = 1 - exp(-dt / ema_tc_ms)`
- Standard deviation is `sqrt(variance)` for each axis
- Setting a threshold to 0.0 disables that axis from the stability check
- All enabled axes must meet their thresholds simultaneously for the event to trigger
- Event triggers immediately when conditions are met, ending the current segment
- For single-segment exercises, this ends the entire exercise; for multi-segment exercises, it transitions to the next segment

#### Common Use Cases

```jsonc
// Balance difficulty test (10s window, tight thresholds)
{
  "type": "stability",
  "params": {
    "ema_tc_ms": 10000,
    "pitch_threshold_deg": 0.5,
    "roll_threshold_deg": 0.5
  }
}

// Stability assessment (15s window, moderate thresholds)
{
  "type": "stability",
  "params": {
    "ema_tc_ms": 15000,
    "pitch_threshold_deg": 1.0,
    "roll_threshold_deg": 1.0
  }
}

// Quick stability check (5s window, loose thresholds)
{
  "type": "stability",
  "params": {
    "ema_tc_ms": 5000,
    "pitch_threshold_deg": 2.0,
    "roll_threshold_deg": 2.0
  }
}
```

**Note**: When multiple end conditions are specified in the `end_conditions` array, they are evaluated with OR logic - the first condition that becomes true ends the segment.

### Jump Landing Detection Events

Terminates when a jump landing is detected based on acceleration thresholds and timing parameters.

#### Structure

```json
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
```

#### Parameters

| Field                   | Type    | Required | Range                          | Description                                          |
| ----------------------- | ------- | -------- | ------------------------------ | ---------------------------------------------------- |
| `push_off_threshold`    | number  | Yes      | 0.0–4.0 (typical > 1.8)        | G-force threshold for push-off detection             |
| `airborne_threshold`    | number  | Yes      | 0.0–1.0 (typical < 0.8)        | G-force threshold indicating airborne state          |
| `landing_threshold`     | number  | Yes      | 1.0–4.0                        | G-force threshold for landing impact detection       |
| `min_push_off_duration` | integer | Yes      | 10–100 ms                      | Minimum time required in push-off phase              |
| `min_flight_time`       | integer | Yes      | 150–500 ms                     | Minimum airborne time before landing can be detected |

#### Implementation Details

- Uses JumpLandingDetector state machine: WAITING → PUSH_OFF → AIRBORNE → LANDED
- Acceleration magnitude is filtered using exponential moving average (EMA) to reduce noise
- Push-off is detected when acceleration exceeds push-off threshold
- Airborne phase begins when acceleration drops below airborne threshold after push-off duration
- Landing is detected when acceleration exceeds landing threshold after minimum flight time
- Internal settling period (100ms) prevents immediate re-triggering between jumps
- Maximum flight time limit (1200ms) prevents infinite airborne state

#### Jump Detection State Machine

1. **WAITING**: Ready to detect push-off (acceleration > push_off_threshold)
2. **PUSH_OFF**: High acceleration during explosive push-off phase
3. **AIRBORNE**: In flight phase with low acceleration (< airborne_threshold)
4. **LANDED**: Landing impact detected (acceleration > landing_threshold) - triggers end event

#### Common Use Cases

```jsonc
// Standard jump landing detection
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

// Sensitive jump detection (for small hops)
{
  "type": "jump_landing",
  "params": {
    "push_off_threshold": 1.5,
    "airborne_threshold": 0.9,
    "landing_threshold": 2.0,
    "min_push_off_duration": 20,
    "min_flight_time": 150
  }
}

// Robust jump detection (for large jumps)
{
  "type": "jump_landing",
  "params": {
    "push_off_threshold": 2.2,
    "airborne_threshold": 0.7,
    "landing_threshold": 3.0,
    "min_push_off_duration": 50,
    "min_flight_time": 250
  }
}
```

## Example Configurations

### Simple 30-second Exercise

```json
{
  "name": "Basic Balance",
  "description": "30 seconds of continuous feedback",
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
      "haptic": {
        "mode": "linear",
        "input": "roll",
        "saturation_deg": 15.0,
        "max_intensity": 1.0
      }
    }
  ]
}
```

### Multi-segment Exercise

```json
{
  "name": "Multi-Mode Training",
  "description": "Continuous + Rest + Tracking",
  "countdown_sec": 5,
  "segments": [
    {
      "max_duration_ms": 20000,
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
      "haptic": {
        "mode": "linear",
        "input": "pitch",
        "saturation_deg": 15.0,
        "max_intensity": 1.0
      },
      "deadzone": {
        "shape": "rect",
        "shared": {
          "apply_to": ["pitch", "roll"],
          "mode": "static",
          "static": { "size_deg": { "init": 3.0 } }
        }
      },
      "latency_ms": 100
    },
    {
      "max_duration_ms": 10000
    },
    {
      "max_duration_ms": 15000
    }
  ]
}
```

### Advanced Exercise with Event Termination

```json
{
  "name": "Target Practice",
  "description": "Exercise that ends when target is reached",
  "segments": [
    {
      "max_duration_ms": 60000,
      "end_conditions": [
        {
          "type": "stability",
          "params": {
            "ema_tc_ms": 10000,
            "pitch_threshold_deg": 0.5,
            "roll_threshold_deg": 0.5
          }
        }
      ],
      "audio": {
        "gain": 2.0,
        "frequency": {
          "inputs": [{ "axis": "pitch" }],
          "curve": "exp"
        },
        "stereo_balance": {
          "inputs": [{ "axis": "roll" }],
          "mode": "hard_pan"
        },
        "amplitude": {
          "inputs": [{ "axis": "pitch" }, { "axis": "roll" }],
          "aggregation": "max",
          "curve": "sqrt"
        }
      },
      "haptic": {
        "mode": "linear",
        "input": "pitch",
        "saturation_deg": 15.0,
        "max_intensity": 1.0
      },
      "deadzone": {
        "shape": "ellipse",
        "shared": {
          "apply_to": ["pitch", "roll"],
          "mode": "static",
          "transition_ms": 2000,
          "static": {
            "size_deg": {
              "init": 2.0,
              "target": 2.0
            }
          }
        }
      },
      "latency_ms": 200
    }
  ]
}
```

### Balance Difficulty Test with Variance Threshold

```json
{
  "name": "Balance Difficulty Test",
  "description": "20s balance test with early termination",
  "countdown_sec": 3,
  "segments": [
    {
      "max_duration_ms": 20000,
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
    }
  ]
}
```

### Adaptive Training with Auto Deadzone

```json
{
  "name": "Adaptive Balance Training",
  "description": "Self-adjusting difficulty based on performance",
  "countdown_sec": 3,
  "segments": [
    {
      "max_duration_ms": 60000,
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
      "haptic": { "max_intensity": 1.0 },
      "deadzone": {
        "shape": "ellipse",
        "shared": {
          "apply_to": ["pitch", "roll"],
          "mode": "adaptive",
          "transition_ms": 2000,
          "adaptive": {
            "init_size_deg": 2.0,
            "sd_factor": {
              "init": 1.5,
              "target": 1.5
            },
            "ema_tc_ms": {
              "init": 500,
              "target": 500
            },
            "size_bounds_deg": {
              "min": 0.5,
              "max": 4.0
            }
          }
        }
      }
    }
  ]
}
```

### Exercise with Metronome

```json
{
  "name": "Rhythmic Balance Training",
  "description": "Balance exercise with metronome pacing",
  "countdown_sec": 3,
  "segments": [
    {
      "max_duration_ms": 60000,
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
      "haptic": { "max_intensity": 1.0 },
      "deadzone": {
        "shape": "rect",
        "shared": {
          "apply_to": ["pitch", "roll"],
          "mode": "static",
          "transition_ms": 2000,
          "static": {
            "size_deg": {
              "init": 3.0,
              "target": 3.0
            }
          }
        }
      },
      "metronome": {
        "period_ms": 4000,
        "beats": [
          { "at_ms": 1000, "tone_hz": 200 },
          { "at_ms": 3000, "tone_hz": 400 }
        ]
      }
    }
  ]
}
```

### Exercise with Streaming Configuration

```json
{
  "name": "Research Balance Assessment",
  "description": "Multi-stream data collection with live monitoring",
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
      "deadzone": {
        "shape": "ellipse",
        "pitch": {
          "mode": "adaptive",
          "transition_ms": 2000,
          "adaptive": {
            "init_size_deg": 2.0,
            "sd_factor": { "init": 1.5, "target": 1.5 },
            "ema_tc_ms": { "init": 500, "target": 500 },
            "size_bounds_deg": { "min": 0.5, "max": 4.0 }
          }
        },
        "roll": {
          "mode": "static",
          "transition_ms": 3000,
          "static": { "size_deg": { "init": 3.0, "target": 1.5 } }
        }
      },
      "streaming": {
        "orientation": { "live": true, "record": true },
        "home": { "live": false, "record": true },
        "deadzone": { "live": true, "record": false }
      }
    },
    {
      "max_duration_ms": 10000,
      "streaming": {
        "orientation": { "live": false, "record": false },
        "home": { "live": false, "record": false },
        "deadzone": { "live": false, "record": false }
      }
    },
    {
      "max_duration_ms": 20000,
      "streaming": {
        "orientation": { "live": false, "record": true },
        "home": { "live": false, "record": true },
        "deadzone": { "live": false, "record": true }
      }
    }
  ]
}
```

## Validation and Error Handling

The device validates all configuration values and handles errors gracefully with three levels of response:

| Scenario              | Behavior                                       | Example                                               |
| --------------------- | ---------------------------------------------- | ----------------------------------------------------- |
| **Omitted config**    | Feature disabled, no error                     | No `audio` field → audio disabled                     |
| **Invalid parameter** | Error logged, default used, exercise continues | `{"audio": {"gain": 15}}` → logs error, uses gain=1.0 |
| **Critical error**    | Exercise rejected with error message           | Missing `segments`, malformed JSON                    |

### Per-Section Behavior

| Config Section | On Invalid Values               | On Omission            |
| -------------- | ------------------------------- | ---------------------- |
| `audio`        | Logs error, uses field defaults | Audio disabled         |
| `home`         | Logs error, uses field defaults | Uses defaults          |
| `timing`       | Logs error, uses field defaults | Uses defaults          |
| `deadzone`     | Logs error, uses field defaults | Deadzone disabled      |
| `metronome`    | Logs error, metronome disabled  | Metronome disabled     |
| `streaming`    | Uses defaults for invalid flags | All streams disabled   |
| `segments`     | N/A (required)                  | **Exercise rejected**  |

### Error Log Format

Errors are logged with structured format `[LEVEL][CATEGORY] message`:

```
[ERROR][CONFIG] Invalid audio.gain (15.00), valid range: 0-10, using default (1.0)
[ERROR][CONFIG] Invalid timing.imu_sampling_hz (5000), valid range: 100-3840, using default (3840)
[ERROR][CONFIG] Missing required field: segments
[ERROR][CONFIG] JSON parse error: InvalidInput, using defaults
```

### Critical Errors

Critical errors cause the exercise to be rejected. The device responds through the MESSAGES characteristic with:

```
error: <error message>
```

Critical error conditions:

- Malformed JSON (parse error)
- Missing required `segments` field
- Empty `segments` array

See [command-reference.md](command-reference.md#structured-log-format) for complete logging documentation.
