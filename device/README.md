# Device Firmware

ESP32-S3 firmware for the VestiCore wearable headset. A real-time dual-core system that reads dual IMU sensors at 3840 Hz, estimates head orientation, and generates spatial audio and vibrotactile feedback with <10ms latency.

## Hardware Platform

| Component | Details |
|-----------|---------|
| **MCU** | Seeed Studio XIAO ESP32S3 Plus |
| **IMU Sensors** | 2x ST LSM6DSV16X (6-axis, SPI, hardware-synced, up to 3840 Hz) |
| **Audio** | 2x MAX98357A I2S amplifiers driving bone conduction transducers |
| **Haptics** | 2 vibrotactile motors (PWM, 20 kHz) |
| **Connectivity** | BLE 5.0 + USB Serial (921600 baud) |
| **Power** | LiPo battery with three-tier protection, deep sleep, power button wake |

See [`docs/hardware/`](../docs/hardware/) for component list, pin layout, cable specs, and battery details.

## Prerequisites

- [PlatformIO](https://platformio.org/) (CLI or IDE extension)
- VestiCore hardware (see [`docs/hardware/component_list.md`](../docs/hardware/component_list.md))
- Libraries are installed automatically via PlatformIO

## Build Commands

```bash
# Build only
pio run -e vesticore

# Build and upload
pio run -e vesticore -t upload

# Build, upload and monitor serial output
pio run -e vesticore -t upload -t monitor

# Just monitor serial output
pio device monitor -b 921600
```

## Testing

Tests use the [Unity](https://github.com/ThrowTheSwitch/Unity) framework. Native tests run on your host machine without hardware.

```bash
# Run all tests (auto-detects connected device)
./run_all_tests.sh

# Run native unit tests (no hardware required)
pio test -e test_native

# Run embedded hardware tests (requires device)
pio test -e test_embedded

# Run a specific test suite
pio test -e test_native -f test_native/test_command_manager
```

## Architecture

### Dual-Core Design

- **Core 0**: Feedback loop at 4 kHz (timer-driven, priority MAX-2) - IMU read, orientation fusion, downsampling, deadzone, audio/haptic output
- **Core 1**: Application loop - BLE stack, serial commands, power management, home/deadzone streaming

### Source Structure

```
src/
├── main.cpp              # Entry point, core task setup
├── hardware/             # Peripheral drivers (IMU, BLE, audio, haptics, battery, power)
├── processing/           # Sensor fusion, downsampling, jump detection, stability tracking
├── feedback/             # Deadzone, home position, metronome, home movement
├── config/               # JSON configuration classes (IConfig interface)
├── commands/             # Command parser + 16 command implementations (Template Method)
├── streaming/            # BLE data streaming, PSRAM buffering, batch export
├── system/               # DeviceContext (DI container), rate manager, logger, power
├── types/                # Shared data types (orientation, vectors)
└── compat/               # Arduino/ESP-IDF compatibility shims
include/common/           # Orientation filters (Complementary, Mahony, Madgwick)
```

### Key Components

All components are managed through `DeviceContext`, a dependency injection container passed to commands and subsystems.

| Component | Purpose |
|-----------|---------|
| `MultiIMU` | Dual LSM6DSV16X coordination via SPI |
| `OrientationEstimator` | Sensor fusion with selectable filter algorithm |
| `AudioGenerator` | Spatial audio synthesis (frequency, stereo, amplitude, timbre mapping) |
| `DeadZone` | Adaptive or static deadzone with per-metronome-phase support |
| `HomePositionManager` | EMA-based home position tracking and offset application |
| `DataGateway` | Coordinates recording (CSV) and live BLE streaming |
| `RateManager` | Centralized rate reconfiguration (pauses feedback loop, updates all components) |
| `CommandManager` | Thread-safe command queue with Template Method execution |

### Build Environments

| Environment | Purpose | Platform |
|-------------|---------|----------|
| `vesticore` | Production firmware | ESP32-S3 |
| `test_native` | Unit tests (no hardware) | Native (host) |
| `test_embedded` | Integration tests | ESP32-S3 |
| `orientation_validation` | IMU debugging (400 Hz output) | ESP32-S3 |
| `audio_test` | Audio system validation | ESP32-S3 |
| `battery_test` | Battery monitoring | ESP32-S3 |
| `power_button_test` | Power button state machine | ESP32-S3 |

## Documentation

- [`docs/device-interface/device-config-reference.md`](../docs/device-interface/device-config-reference.md) - Complete JSON configuration schema
- [`docs/device-interface/command-reference.md`](../docs/device-interface/command-reference.md) - All device commands with examples
- [`docs/device-interface/streaming-protocol.md`](../docs/device-interface/streaming-protocol.md) - BLE binary streaming protocol
- [`docs/hardware/`](../docs/hardware/) - Pin layout, component list, cable specs, battery system

## Known Technical Debt

The following files exceed the project's 500-line limit and are candidates for refactoring:

| File | Lines | Notes |
|------|-------|-------|
| `src/hardware/AudioGenerator.cpp` | ~1107 | Could split waveform generation |
| `src/hardware/BleService.cpp` | ~951 | Could extract characteristic handlers |
| `src/commands/CMD/CalibrationCommand.cpp` | ~772 | Could extract calibration phases |
| `src/commands/CMD/GetParameterCommand.cpp` | ~653 | Field helpers already extracted |
| `src/commands/CMD/ComposedExerciseCommand.cpp` | ~633 | Could extract segment/event handling |
| `src/commands/CMD/SetParameterCommand.cpp` | ~538 | Field helpers already extracted |
| `src/streaming/DataGateway.cpp` | ~536 | Could extract batch export logic |
