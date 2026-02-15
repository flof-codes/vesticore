# Device Configuration Reference

Quick reference for device configuration JSON schema. For examples and detailed explanations, see device-config.md.

## Core Structure

```json
{
  "protocolSchemaVersion": "1.0",
  "name": string,
  "description": string,
  "user_id": integer,
  "countdown_sec": integer,
  "repetitions": integer,
  "home": HomeConfig,
  "timing": TimingConfig,
  "segments": [ExerciseSegment, ...]
}
```

## Field Definitions

### ExerciseConfig

| Field                 | Type            | Required | Default  | Range | Description               |
| --------------------- | --------------- | -------- | -------- | ----- | ------------------------- |
| protocolSchemaVersion | string          | No       | "1.0"    | -     | JSON schema version       |
| name                  | string          | No       | ""       | -     | Exercise name             |
| description           | string          | No       | ""       | -     | Description               |
| user_id               | integer         | No       | 0        | ≥ 0   | User ID for baseline home |
| countdown_sec         | integer         | No       | 0        | ≥ 0   | Countdown duration        |
| repetitions           | integer         | No       | 1        | ≥ 1   | Repeat count for segments |
| home                  | HomeConfig      | No       | defaults | -     | Home position config      |
| timing                | TimingConfig    | No       | defaults | -     | Timing and rate settings  |
| segments              | ExerciseSegment[] | Yes      | -        | ≥ 1   | Exercise segments         |

### HomeConfig

| Field                      | Type    | Range        | Default | Description         |
| -------------------------- | ------- | ------------ | ------- | ------------------- |
| homing_contribution_norm   | number  | 0-1          | 1.0     | Homing event weight |
| baseline_contribution_norm | number  | 0-1          | 0       | Baseline weight     |
| adaptation_mode            | string  | "ema", "avg" | "ema"   | Adaptation type     |
| ema_tc_ms                  | integer | 5000-1000000 | 100000  | EMA time constant   |

### TimingConfig

| Field                        | Type    | Range     | Default | Description                          |
| ---------------------------- | ------- | --------- | ------- | ------------------------------------ |
| imu_sampling_hz              | integer | 100-3840  | 3840    | IMU sampling rate                    |
| orientation_output_hz        | integer | 10-500    | 100     | Orientation output rate              |
| home_max_output_hz           | integer | 1-100     | 10      | Home position max output rate        |
| home_change_threshold_deg    | number  | 0.01-5.0  | 0.1     | Min change to trigger home update    |
| deadzone_max_output_hz       | integer | 1-100     | 10      | Deadzone max output rate             |
| deadzone_change_threshold_deg| number  | 0.01-5.0  | 0.1     | Min change to trigger deadzone update|
| ble_live_frequency_hz        | integer | 1-200     | 100     | BLE live streaming rate              |

### ExerciseSegment

| Field           | Type               | Required | Default | Range    | Description      |
| --------------- | ------------------ | -------- | ------- | -------- | ---------------- |
| max_duration_ms | integer            | No       | 30000   | 1-300000 | Max duration     |
| latency_ms      | integer            | No       | 0       | 0-1000   | Feedback latency |
| audio           | AudioConfig        | No       | null    | -        | Audio config     |
| haptic          | HapticConfig       | No       | null    | -        | Haptic config    |
| deadzone        | DeadzoneConfig     | No       | null    | -        | Deadzone config  |
| streaming       | StreamingConfig    | No       | null    | -        | Streaming config |
| metronome       | MetronomeConfig    | No       | null    | -        | Metronome config |
| home_movement   | HomeMovementConfig | No       | null    | -        | Home movement    |
| end_conditions  | EndCondition[]     | No       | []      | -        | End conditions   |

## Audio Configuration

### AudioConfig

| Field          | Type               | Default  | Range | Description       |
| -------------- | ------------------ | -------- | ----- | ----------------- |
| gain           | number             | 1.0      | 0-10  | Master gain       |
| smoothing_ms   | number             | 0.33     | > 0   | Parameter smoothing (EMA) |
| frequency      | FrequencyParameter | defaults | -     | Frequency mapping |
| stereo_balance | StereoParameter    | defaults | -     | Stereo mapping    |
| amplitude      | AmplitudeParameter | defaults | -     | Amplitude mapping |
| timbre         | TimbreParameter    | defaults | -     | Timbre mapping (front/back) |
| pulse          | PulseParameter     | defaults | -     | Pulsed amplitude modulation |

### AxisInput

| Field  | Type    | Default | Description            |
| ------ | ------- | ------- | ---------------------- |
| axis   | string  | -       | "pitch", "roll", "yaw" |
| invert | boolean | false   | Flip sign of input     |

### FrequencyParameter

| Field       | Type        | Default     | Range/Options          | Description                   |
| ----------- | ----------- | ----------- | ---------------------- | ----------------------------- |
| inputs      | AxisInput[] | []          | -                      | Axis inputs                   |
| base_hz     | number      | 400         | 20-20000               | Center frequency at 0°        |
| min_hz      | number      | = base_hz   | 20-20000               | Minimum frequency (bidirectional) |
| max_hz      | number      | 1200        | 20-20000               | Maximum frequency             |
| hz_per_deg  | number      | 80          | > 0                    | Hz change per degree of tilt  |
| curve       | string      | "linear"    | linear, log, exp, square, sqrt, sigmoid | Scaling curve |
| aggregation | string      | "euclidean" | sum, euclidean, manhattan, max | Input combination |

**Bidirectional Frequency:**
- If `min_hz < base_hz`, frequency can go below `base_hz` (bidirectional mode)
- Sign determines direction: positive aggregated value → toward `max_hz`, negative → toward `min_hz`
- Only `sum` and `max` aggregations preserve sign; `euclidean` and `manhattan` use magnitude only

### StereoParameter

| Field           | Type        | Default     | Range/Options                            | Description                |
| --------------- | ----------- | ----------- | ---------------------------------------- | -------------------------- |
| inputs          | AxisInput[] | []          | -                                        | Axis inputs                |
| full_pan_deg    | number      | 15          | ≥ 0                                      | Degrees for full L/R pan   |
| center_behavior | string      | "both_half" | silent, both_full, both_half, both_quarter | Audio at center (0°) |
| aggregation     | string      | "sum"       | sum, euclidean, manhattan, max           | Input combination          |

**Stereo Panning:**
- At 0°: Uses `center_behavior` (e.g., `both_half` = L:0.5, R:0.5)
- Linear crossfade from center to `±full_pan_deg`
- Beyond `full_pan_deg`: Full pan (L:1.0, R:0.0 or L:0.0, R:1.0)
- If `full_pan_deg = 0`: Hard pan (no crossfade zone)

**Center Behavior Options:**

| Mode         | Left | Right | Description              |
| ------------ | ---- | ----- | ------------------------ |
| silent       | 0.0  | 0.0   | No audio at center       |
| both_full    | 1.0  | 1.0   | Full volume both channels |
| both_half    | 0.5  | 0.5   | Half volume both (default) |
| both_quarter | 0.25 | 0.25  | Quarter volume both      |

### AmplitudeParameter

| Field          | Type        | Default     | Range/Options                            | Description                |
| -------------- | ----------- | ----------- | ---------------------------------------- | -------------------------- |
| inputs         | AxisInput[] | []          | -                                        | Axis inputs                |
| base           | number      | 0.0         | 0-1                                      | Base amplitude at 0°       |
| saturation_deg | number      | 10          | > 0                                      | Degrees for full amplitude |
| curve          | string      | "sqrt"      | linear, log, exp, square, sqrt, sigmoid  | Output curve               |
| aggregation    | string      | "euclidean" | sum, euclidean, manhattan, max           | Input combination          |

**Amplitude Calculation:**
- At 0°: Output = `base`
- At `saturation_deg`: Output = 1.0 (full amplitude)
- Formula: `amplitude = base + (1 - base) * curve(|angle| / saturation_deg)`

### TimbreParameter

Controls front/back audio perception via harmonic content modulation.

| Field                | Type        | Default  | Range/Options                           | Description                    |
| -------------------- | ----------- | -------- | --------------------------------------- | ------------------------------ |
| inputs               | AxisInput[] | []       | -                                       | Axis inputs (empty = disabled) |
| front_saturation_deg | number      | 15       | > 0                                     | Degrees for 100% front (bright)|
| back_saturation_deg  | number      | 15       | > 0                                     | Degrees for 100% back (dark)   |
| curve                | string      | "linear" | linear, log, exp, square, sqrt, sigmoid | Scaling curve                  |
| aggregation          | string      | "sum"    | sum, euclidean, manhattan, max          | Input combination              |

**Timbre Behavior:**
- Positive aggregated value → Front (bright): Strong 6x harmonic creates forward sound
- Negative aggregated value → Back (dark): Strong 0.5x sub-harmonic creates warm sound
- Continuous crossfade between front and back (no neutral zone at 0°)
- Harmonic factors: 0.5x (sub), 2x, 3x, 4x, 5x, 6x relative to fundamental
- Only `sum` and `max` aggregations preserve sign for bidirectional behavior

**Timbre Calculation:**
- If aggregated value > 0: `front_intensity = curve(value / front_saturation_deg)` clamped to 0-1
- If aggregated value < 0: `back_intensity = curve(|value| / back_saturation_deg)` clamped to 0-1
- Continuous crossfade between front and back characteristics (no neutral zone)
- At full front: 6x harmonic at 50%, others at 5%, no sub-harmonic
- At full back: 0.5x sub-harmonic at 50%, other harmonics at 5%

**Empty Inputs Behavior:**
- **Timbre**: No inputs = disabled (pure sine wave, no harmonics)

### PulseParameter

Controls pulsed amplitude modulation based on deviation from center position.

| Field            | Type        | Default     | Range/Options                           | Description                     |
| ---------------- | ----------- | ----------- | --------------------------------------- | ------------------------------- |
| inputs           | AxisInput[] | []          | -                                       | Axis inputs (empty = disabled)  |
| min_frequency_hz | number      | 4           | > 0                                     | Starting pulse frequency (Hz)   |
| max_frequency_hz | number      | 8           | ≥ min_frequency_hz                      | Max pulse frequency at saturation |
| saturation_deg   | number      | 15          | > 0                                     | Degrees for maximum pulse rate  |
| duty_cycle       | number      | 0.7         | 0-1                                     | ON time ratio (0.7 = 70% ON)    |
| curve            | string      | "linear"    | linear, log, exp, square, sqrt, sigmoid | Scaling curve                   |
| aggregation      | string      | "euclidean" | sum, euclidean, manhattan, max          | Input combination               |

**Pulse Behavior:**
- At 0°: No pulsing - continuous tone
- As deviation increases: Pulse frequency increases from `min_frequency_hz` toward `max_frequency_hz`
- At `saturation_deg`: Maximum pulse frequency reached
- Multiplicative: Pulse envelope is applied ON TOP of existing amplitude (not replacing it)
- Soft edges: ~5ms attack/decay ramps to avoid audio clicks

**Pulse Calculation:**
- `normalized = curve(|aggregated_angle| / saturation_deg)` clamped to 0-1
- If `normalized < 0.01`: No pulsing (continuous tone)
- Otherwise: `pulse_freq = min_frequency_hz + normalized * (max_frequency_hz - min_frequency_hz)`
- Envelope uses duty cycle with soft attack/decay ramps

**Empty Inputs Behavior:**
- **Pulse**: No inputs = disabled (continuous tone, no pulsing)

### Curve Types

| Curve   | Formula                           | Behavior                      |
| ------- | --------------------------------- | ----------------------------- |
| linear  | `x`                               | Direct proportional           |
| log     | `log(1 + x) / log(2)`             | Quick initial rise, then slow |
| exp     | `(e^x - 1) / (e - 1)`             | Slow initial, quick at end    |
| square  | `x²`                              | Slow initial, accelerating    |
| sqrt    | `√x`                              | Quick initial, decelerating   |
| sigmoid | `1 / (1 + e^(-12*(x - 0.5)))`     | S-curve, smooth transitions   |

### Aggregation Types

| Type      | Formula                  | Sign Preserved | Use Case                     |
| --------- | ------------------------ | -------------- | ---------------------------- |
| sum       | `Σ values`               | Yes            | Directional (stereo, bidir freq) |
| euclidean | `√(Σ values²)`           | No             | Smooth magnitude (default)   |
| manhattan | `Σ |values|`             | No             | Linear magnitude             |
| max       | `max(values)` with sign  | Yes            | Dominant axis                |

**Empty Inputs Behavior:**

- **Frequency**: No inputs = constant tone at `base_hz`
- **Stereo Balance**: No inputs = centered (uses `center_behavior`)
- **Amplitude**: No inputs = full amplitude (1.0)
- **Timbre**: No inputs = disabled (pure sine wave, no harmonics)
- **Pulse**: No inputs = disabled (continuous tone, no pulsing)

## Haptic Configuration

### HapticConfig

| Field          | Type    | Default  | Range/Options            | Description                                          |
| -------------- | ------- | -------- | ------------------------ | ---------------------------------------------------- |
| mode           | string  | "binary" | "linear", "binary"       | Haptic output behavior                               |
| input          | string  | "roll"   | "pitch", "roll", "yaw"   | Source axis for haptic feedback                      |
| invert         | boolean | false    | -                        | Invert axis direction                                |
| saturation_deg | number  | 15.0     | 1.0-45.0                 | Angle at which output reaches max (linear mode only) |
| max_intensity  | number  | 1.0      | 0-1                      | Maximum motor intensity                              |

### Haptic Modes

- **linear**: `intensity = clamp(angle / saturation_deg, 0, 1) * max_intensity`
- **binary**: Motor on at `max_intensity` when outside deadzone, off otherwise (ignores `saturation_deg`)

## Deadzone Configuration

### DeadzoneConfig

| Field             | Type             | Default       | Options                                              | Description                              |
| ----------------- | ---------------- | ------------- | ---------------------------------------------------- | ---------------------------------------- |
| shape             | string           | "rect"        | "rect", "ellipse"                                    | Shape type                               |
| variance_tracking | string           | "per_segment" | "per_exercise", "per_segment", "per_metronome_phase" | Variance tracking mode                   |
| shared            | SharedAxisConfig | -             | -                                                    | Shared config for multiple axes          |
| pitch             | AxisConfig       | -             | -                                                    | Pitch-specific config (overrides shared) |
| roll              | AxisConfig       | -             | -                                                    | Roll-specific config (overrides shared)  |
| yaw               | AxisConfig       | -             | -                                                    | Yaw-specific config (overrides shared)   |

**Configuration Resolution:**
1. Check for explicit `pitch`, `roll`, or `yaw` config
2. If not found, check if axis is in `shared.apply_to` (or if `apply_to` is omitted or empty `[]`, all axes use shared)
3. If not found in either, axis is **disabled** (no deadzone on that axis)

**Disabled Axis Behavior:**
- Disabled axes **pass through unchanged** - no zeroing or scaling is applied
- Only enabled axes participate in deadzone calculations
- For ellipse shape, only enabled axes contribute to the normalized distance

**Disabling Deadzone:**
- Omit the `deadzone` field entirely, or set `"deadzone": null`
- Individual axes are disabled by not including them in `shared.apply_to` and not providing explicit config
- Example: `{"roll": {...}}` enables only roll axis; pitch and yaw pass through unchanged

**Variance Tracking Modes:**
- `"per_exercise"`: Track movement variance across entire exercise (RMS persists across segment boundaries)
- `"per_segment"`: Track movement variance per segment (RMS resets at each segment boundary) - **default**
- `"per_metronome_phase"`: Track movement variance separately for each metronome phase within segment

### SharedAxisConfig

| Field         | Type          | Default                     | Options              | Description                       |
| ------------- | ------------- | --------------------------- | -------------------- | --------------------------------- |
| apply_to      | array[string] | ["pitch", "roll", "yaw"]    | Any combination      | Which axes this config applies to |
| mode          | string        | "adaptive"                  | "static", "adaptive" | Deadzone calculation mode         |
| transition_ms | integer       | 0                           | 0-60000              | Transition duration in ms         |
| static        | StaticConfig  | -                           | -                    | Required when mode="static"       |
| adaptive      | AdaptiveConfig| -                           | -                    | Required when mode="adaptive"     |

### AxisConfig (for pitch, roll, yaw)

| Field         | Type           | Default    | Options              | Description                 |
| ------------- | -------------- | ---------- | -------------------- | --------------------------- |
| mode          | string         | "adaptive" | "static", "adaptive" | Deadzone calculation mode   |
| transition_ms | integer        | 0          | 0-60000              | Transition duration in ms   |
| static        | StaticConfig   | -          | -                    | Required when mode="static" |
| adaptive      | AdaptiveConfig | -          | -                    | Required when mode="adaptive"|

### StaticConfig

| Field    | Type            | Default     | Range    | Description   |
| -------- | --------------- | ----------- | -------- | ------------- |
| size_deg | TransitionValue | {init: 4.0} | 0.1-25.0 | Deadzone size |

### AdaptiveConfig

| Field           | Type            | Default             | Range    | Description       |
| --------------- | --------------- | ------------------- | -------- | ----------------- |
| init_size_deg   | number          | 4.0                 | 0.1-25.0 | Initial size      |
| sd_factor       | TransitionValue | {init: 1.0}         | 0.3-5.0  | SD multiplier     |
| ema_tc_ms       | TransitionValue | {init: 5000}        | 10-60000 | EMA time constant |
| size_bounds_deg | BoundsConfig    | {min: 0.1, max: 25} | 0.1-25.0 | Size bounds       |

### TransitionValue

| Field  | Type   | Required | Description                     |
| ------ | ------ | -------- | ------------------------------- |
| init   | number | Yes      | Initial value                   |
| target | number | No       | Target value (defaults to init) |

### BoundsConfig

| Field | Type   | Default | Description |
| ----- | ------ | ------- | ----------- |
| min   | number | 0.1     | Lower bound |
| max   | number | 25.0    | Upper bound |

## Streaming Configuration

### StreamingConfig

| Field       | Type       | Default                      | Description           |
| ----------- | ---------- | ---------------------------- | --------------------- |
| orientation | StreamMode | {live: false, record: false} | Orientation streaming |
| home        | StreamMode | {live: false, record: false} | Home streaming        |
| deadzone    | StreamMode | {live: false, record: false} | Deadzone streaming    |

### StreamMode

| Field  | Type    | Default | Description         |
| ------ | ------- | ------- | ------------------- |
| live   | boolean | false   | Real-time streaming |
| record | boolean | false   | Recording           |

## Metronome Configuration

### MetronomeConfig

| Field     | Type            | Required | Range     | Description    |
| --------- | --------------- | -------- | --------- | -------------- |
| period_ms | integer         | No       | > 0       | Cycle duration |
| beats     | MetronomeBeat[] | Yes      | 1-4 beats | Beat pattern   |

### MetronomeBeat

| Field       | Type    | Default | Range                 | Description    |
| ----------- | ------- | ------- | --------------------- | -------------- |
| at_ms       | integer | -       | 0 ≤ at_ms < period_ms | Beat timestamp |
| tone_hz     | number  | 400     | 50-3000               | Tone frequency |
| duration_ms | integer | 100     | 10-1000               | Tone duration  |

## Home Movement Configuration

### HomeMovementConfig

| Field     | Type        | Default | Range | Description   |
| --------- | ----------- | ------- | ----- | ------------- |
| period_ms | integer     | once    | > 0   | Repeat period |
| path      | PathPoint[] | []      | -     | Path points   |

### PathPoint

| Field     | Type    | Required | Range     | Description  |
| --------- | ------- | -------- | --------- | ------------ |
| time_ms   | integer | Yes      | ≥ 0       | Time point   |
| roll_deg  | number  | Yes      | -45 to 45 | Roll offset  |
| pitch_deg | number  | Yes      | -45 to 45 | Pitch offset |
| yaw_deg   | number  | No       | -45 to 45 | Yaw offset   |

**Period Behavior:**
- **Omitted or 0**: Path executes once (one-shot mode). After the last waypoint time, the offset remains at the last waypoint values.
- **Explicit value > 0**: Path loops using modulo. Time wraps at `period_ms`, so `elapsed_time % period_ms` determines the current position.
  - ⚠️ If `period_ms < path.back().time_ms`, waypoints after `period_ms` will never be reached due to wraparound.
  - Example: Path spans 0-5000ms with `period_ms: 3000` → Only waypoints 0-3000ms are reachable.

## End Conditions

End conditions allow segments to terminate early based on runtime criteria. Only two types exist:

- **stability**: Ends when movement stability is achieved
- **jump_landing**: Ends when jump landing is detected

**Note**: Time-based termination is handled by `max_duration_ms` on the segment itself, not as an end condition.

### EndCondition Structure

```json
{
  "type": "stability" | "jump_landing",
  "params": {...}
}
```

### StabilityParams

| Field               | Type    | Range      | Description                              |
| ------------------- | ------- | ---------- | ---------------------------------------- |
| ema_tc_ms           | integer | 1000-60000 | EMA time constant for variance tracking  |
| pitch_threshold_deg | number  | 0.0-5.0    | Pitch SD threshold (0 = axis disabled)   |
| roll_threshold_deg  | number  | 0.0-5.0    | Roll SD threshold (0 = axis disabled)    |

**Notes:**
- The stability end condition triggers when the standard deviation (SD) of orientation is below the configured thresholds for all enabled axes
- Setting a threshold to 0.0 disables that axis from the stability check
- EMA variance tracking: `σ² = α * deviation² + (1-α) * σ²_prev` where `α = 1 - exp(-dt / ema_tc_ms)`

### JumpLandingParams

| Field                 | Type    | Range     | Description       |
| --------------------- | ------- | --------- | ----------------- |
| push_off_threshold    | number  | 0.0-4.0   | Push-off G-force  |
| airborne_threshold    | number  | 0.0-1.0   | Airborne G-force  |
| landing_threshold     | number  | 1.0-4.0   | Landing G-force   |
| min_push_off_duration | integer | 10-100ms  | Min push-off time |
| min_flight_time       | integer | 150-500ms | Min flight time   |

## Validation and Error Behavior

The device validates all configuration values and handles errors gracefully:

| Scenario              | Behavior                   | Example                                               |
| --------------------- | -------------------------- | ----------------------------------------------------- |
| **Omitted config**    | Feature disabled, no error | No `audio` field → audio disabled                     |
| **Invalid parameter** | Error logged, default used | `{"audio": {"gain": 15}}` → logs error, uses gain=1.0 |
| **Critical error**    | Exercise rejected          | Missing `segments`, malformed JSON                    |

**Per-Section Behavior:**

| Config Section | On Invalid Values               | On Omission            |
| -------------- | ------------------------------- | ---------------------- |
| `audio`        | Logs error, uses field defaults | Audio disabled         |
| `home`         | Logs error, uses field defaults | Uses defaults          |
| `timing`       | Logs error, uses field defaults | Uses defaults          |
| `deadzone`     | Logs error, uses field defaults | Deadzone disabled      |
| `metronome`    | Logs error, metronome disabled  | Metronome disabled     |
| `streaming`    | Uses defaults for invalid flags | All streams disabled   |
| `segments`     | N/A (required)                  | **Exercise rejected**  |

**Example Error Log:**

```
[ERROR][CONFIG] Invalid audio.gain (15.00), valid range: 0-10, using default (1.0)
```

See [command-reference.md](command-reference.md#structured-log-format) for complete logging documentation.

## Usage Notes

- **BLE**: Auto-chunked via MTU for configs >512 bytes
- **Serial**: 921600 baud
- **Line Termination**: All commands end with `\n`
- **Disable Features**: Omit config object (audio, haptic, deadzone, etc.)
- **Deadzone Axes**: Use `shared` for common config, explicit `pitch`/`roll`/`yaw` for overrides

## Version Information

**Current protocolSchemaVersion**: "1.0"

- Major version: Breaking changes
- Minor version: New optional fields
- Default: "1.0" if omitted
