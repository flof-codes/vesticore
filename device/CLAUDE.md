# CLAUDE.md - Device Firmware

Firmware-specific guidance for the VestiCore ESP32 device.

> See main `CLAUDE.md` for critical rules, terminology, and documentation references.

## Build Commands

```bash
pio run -e vesticore -t upload -t monitor  # Build, upload, monitor
pio device monitor -b 921600               # Monitor only
./run_all_tests.sh                         # Run all tests
```

## Architecture Overview

Vestibular training device using dual IMU sensors at 4kHz with real-time audio feedback.

**DeviceContext Dependency Injection**: All components accessible through single context object.

### Core Components

| Component | Purpose |
|-----------|---------|
| `MultiIMU` | Dual LSM6DSV16X sensors (up to 3840Hz) |
| `OrientationEstimator` | Sensor fusion with calibration |
| `AudioGenerator` | Spatial audio with axis mapping |
| `DeadZone` | Adaptive/static deadzone service |
| `TactileFeedback` | Vibration motor control |
| `BleService` | BLE stack with bidirectional comms |
| `DataGateway` | Streaming coordinator (owns DataTracker, MetadataService) |
| `HomePositionManager` | EMA-based home position tracking |
| `RateManager` | Centralized rate reconfiguration |

### Data Flow Pipeline

```
IMU (up to 3840Hz) → OrientationEstimator
                            │
           ┌────────────────┴────────────────┐
           ↓                                 ↓
    DownsamplingService              HomePositionManager.applyHomeOffset()
    (truncation to output rate)              ↓
           ↓                          LatencyBuffer (0-1000ms delay)
    DataGateway.recordOrientation()          ↓
    [OUTPUT rate, raw, no offset]     DataGateway.streamOrientation()
                                      [IMU rate, with BLE accumulator]
                                             ↓
                                      DeadZone → AudioGenerator → I2S
```

**Key distinction**:
- **Recording**: Called at OUTPUT rate (e.g., 100Hz), stores RAW orientation (no home offset)
- **Live streaming**: Called at IMU rate (e.g., 3840Hz), internal accumulator downsamples to BLE rate
- **Batch export**: Mean-centered (means subtracted during export)

### BLE Characteristics

| Characteristic | Purpose | Rate |
|----------------|---------|------|
| `ORIENTATION` (def3) | Binary orientation packets | 1-200Hz (configurable) |
| `HOME` (def4) | Home position packets | configurable max rate (default 10Hz, change-triggered) |
| `DEADZONE` (def5) | Deadzone packets | configurable max rate (default 10Hz, change-triggered) |
| `BATCH` (def6) | Batch transfers with headers | After exercise |

Service UUID: `12345678-1234-5678-1234-56789abcdef0`

## Performance Architecture

**Core Assignment** (verified from main.cpp):
- **Core 0**: FeedbackLoop task at 4kHz (priority: max-2)
- **Core 1**: Main loop, AudioTask, BLE stack (Bluedroid + Controller)

**Key Optimizations**: PSRAM buffers, DMA for I2S, -O3 -ffast-math

## Device Configuration

**ALWAYS refer to @docs/device-interface/device-config-reference.md for complete JSON schema.**

Key configuration sections: Home, Timing, Segments (with Audio, Haptic, Deadzone, Streaming, Metronome, EndConditions).

### IConfig Interface

All configuration structs implement `IConfig`:
- `isValid()` - Validate configuration values
- `parseFromJson(JsonObjectConst&)` - Deserialize from JSON
- `serializeToJson(JsonObject&)` - Serialize to JSON

## Command System

**See @docs/device-interface/command-reference.md for complete documentation.**

Quick reference:
- `calibrate [userId]` - IMU calibration
- `info`, `battery`, `status` - System info
- `stop`, `home`, `reset` - Control commands
- `set/get <param> <value>` - Runtime parameters (during exercise)

### Adding a New Command

**Template Method Pattern**: Override `doExecute()`, NOT `execute()`.

```cpp
// 1. Create command class (CMD/YourCommand.h)
class YourCommand : public BaseCommand {
private:
    YourDependency* dep;
public:
    YourCommand(YourDependency* d) : BaseCommand("yourcommand"), dep(d) {}
protected:
    bool doExecute() override {
        // Do work
        results = "Success";
        setCompleted();  // Call for immediate completion
        return true;
    }
};

// 2. Register in CommandParser.cpp (receives DeviceContext, passes specific deps)
else if (command == "yourcommand") {
    return new YourCommand(&context.yourDependency);
}
```

**Key Methods**: `setCompleted()`, `setError()`, `appendResult()`, `getLogger()`

## Rate Configuration System

**IRateConfigurable Interface**: Components implement `reconfigureRates(imuRateHz, outputRateHz)`.

**RateManager** coordinates reconfiguration:
1. Pauses FeedbackLoop
2. Reconfigures OrientationEstimator (IMU ODR)
3. Reconfigures DownsamplingService (ratio)
4. Reconfigures all registered components
5. Resumes FeedbackLoop

**Components using output rate** (EMA alpha recalculation):
- HomePositionManager, DeadZone, JumpLandingDetector, StabilityTracker

**Components using IMU rate**:
- OrientationEstimator (filters, bias), LatencyBuffer (buffer size)

## Power Management

- Auto-sleep after 15 minutes inactivity
- Three-tier battery protection: Firmware (3.3V) → Supervisor (2.93V) → Emergency (2.5V)
- Power button: Short press = wake, Long press (3s) = sleep
