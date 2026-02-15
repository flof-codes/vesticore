# VestiCore

[![License: GPL-3.0](https://img.shields.io/badge/License-GPL--3.0-blue.svg)](LICENSE)
[![Version](https://img.shields.io/badge/version-1.0.0-green.svg)](CITATION.cff)

An open-source platform for head-mounted multimodal biofeedback in balance rehabilitation. VestiCore combines an ESP32-S3 wearable headset with dual high-frequency IMU sensors, real-time spatial audio and vibrotactile feedback, a Flutter companion app, and a Node.js data collection server.

<p align="center">
  <img src="images/VestiCore_build.jpeg" alt="VestiCore headset" width="600">
</p>

## What VestiCore Does

VestiCore turns head orientation into real-time sound and vibration. A participant wears the headset, and the device continuously tracks head position using dual IMU sensors at 3840 Hz. When the head moves outside a configurable deadzone, the participant hears spatial audio cues (pitch, stereo balance, amplitude, timbre) and feels vibrotactile feedback guiding them back to center. Researchers configure exercises via JSON, control the device over BLE or USB Serial, and collect timestamped sensor data as CSV files.

**Key strengths:**

- **High-frequency dual-IMU sensor fusion** at 3840 Hz with configurable complementary, Madgwick, or Mahony filters on a dedicated CPU core
- **Rich multimodal feedback** with spatial audio (frequency, stereo, amplitude, timbre, pulse modulation) and dual vibrotactile motors
- **Flexible exercise configuration** via comprehensive JSON schema with multi-segment exercises, adaptive deadzones, and configurable end conditions
- **Complete data pipeline** from device through BLE binary streaming to app session capture and server-side CSV storage
- **Fully open-source** under GPL-3.0, designed for research reproducibility

## System Overview

### Hardware

| Component | Details |
|-----------|---------|
| **MCU** | ESP32-S3 (Seeed Studio XIAO ESP32S3 Plus) |
| **IMU Sensors** | 2x ST LSM6DSV16X (6-axis, SPI, hardware-synced) |
| **Audio** | 2x MAX98357A I2S amplifiers driving bone conduction transducers |
| **Haptics** | 2 vibrotactile motors (PWM, 20 kHz) |
| **Communication** | BLE 5.0 with binary streaming protocol + USB Serial (921600 baud) |
| **Power** | Battery with three-tier protection, deep sleep, power button wake |

### Firmware (`device/`)

Service-oriented C++ on ESP-IDF with a DeviceContext dependency injection container managing 18+ components. The feedback loop runs on Core 0 at 3840 Hz (timer-driven), while audio generation and BLE run on Core 1. Exercises are configured via JSON sent over BLE or Serial and support runtime parameter changes with `set`/`get` commands.

### Companion App (`app/`)

Flutter app (iOS, Android, macOS) that connects to the device over BLE, sends exercise configurations, displays real-time orientation tracking, and captures session data including orientation, deadzone, home position, mode transitions, and console logs. Sessions are stored locally and can be uploaded to the server.

### Data Server (`server/`)

Node.js/Express backend with TypeScript, PostgreSQL via Prisma ORM, and Docker support. Manages exercises with composite-key versioning, stores session data as CSV files on disk, and provides REST APIs for sessions, exercises, and participants.

## Quick Start

```bash
git clone https://github.com/flof-codes/vesticore.git
cd vesticore
```

### Device

```bash
cd device
pio run -e vesticore -t upload -t monitor
```

### App

```bash
cd app
flutter pub get
flutter run
```

### Server

```bash
cd server
npm install
cp .env.example .env       # Edit DATABASE_URL
npm run db:migrate:dev      # Required before first run
npm run dev
```

## Device Commands

**Single-word commands** (available anytime):

```
calibrate       Calibrate IMUs (keep device stationary)
home            Set current orientation as home position
info            System information
get battery     Battery status
stop            Stop current exercise
status          Print current status
reset           Reset system
help            Show help
```

**Runtime parameter commands** (during exercise, except volume):

```bash
set volume 0.8                                      # Master volume (anytime)
set audio.gain 1.5                                   # Dot notation
set deadzone.pitch.static.size_deg.target 2.0        # Nested parameters
set audio {"gain": 1.5}                              # JSON replacement
get audio.gain                                       # Query parameter
get all                                              # All parameters as JSON
```

## Exercise Configuration

Exercises are defined as JSON and sent to the device. See [`docs/device-interface/device-config-reference.md`](docs/device-interface/device-config-reference.md) for the complete schema.

```json
{
  "protocolSchemaVersion": "1.0",
  "name": "Balance Test",
  "countdown_sec": 3,
  "home": {
    "homing_contribution_norm": 0.5,
    "adaptation_mode": "ema",
    "ema_tc_ms": 100000
  },
  "frequency": {
    "imu_sampling_hz": 3840,
    "orientation_output_hz": 100
  },
  "segments": [
    {
      "max_duration_ms": 30000,
      "audio": {
        "gain": 1.0,
        "frequency": { "inputs": [{ "axis": "pitch" }] },
        "stereo_balance": { "inputs": [{ "axis": "roll" }] },
        "amplitude": { "inputs": [{ "axis": "pitch" }, { "axis": "roll" }] }
      },
      "deadzone": {
        "shape": "ellipse",
        "roll": { "mode": "adaptive", "adaptive": { "init_size_deg": 2.0 } }
      },
      "streaming": {
        "orientation": { "live": true, "record": true }
      },
      "end_conditions": [
        { "type": "stability", "params": { "ema_tc_ms": 10000, "pitch_threshold_deg": 0.5, "roll_threshold_deg": 0.5 } }
      ]
    }
  ]
}
```

## Testing

```bash
# Device
./run_all_tests.sh                # All tests
pio test -e test_native           # Unit tests (no hardware)

# App
flutter test && flutter analyze

# Server
npm test
```

## Documentation

### Device Interface

- [`docs/device-interface/device-config-reference.md`](docs/device-interface/device-config-reference.md) - Complete JSON configuration schema
- [`docs/device-interface/command-reference.md`](docs/device-interface/command-reference.md) - All device commands with examples
- [`docs/device-interface/streaming-protocol.md`](docs/device-interface/streaming-protocol.md) - BLE binary streaming protocol
- [`docs/device-interface/examples/`](docs/device-interface/examples/) - Protocol sequence examples

### Hardware

- [`docs/hardware/device.md`](docs/hardware/device.md) - Hardware specifications and battery system
- [`docs/hardware/`](docs/hardware/) - Pin layouts, component lists, cable specs

### Architecture

- [`device/README.md`](device/README.md) - Firmware platform, build instructions, testing
- [`app/README.md`](app/README.md) - Flutter app setup, architecture, permissions
- [`server/README.md`](server/README.md) - Server setup, API endpoints, Docker deployment

### Platform Design

- [`docs/vision.md`](docs/vision.md) - Platform vision and domain model
- [`docs/vision-details.md`](docs/vision-details.md) - Implementation details and design decisions
- [`docs/class-diagram.md`](docs/class-diagram.md) - Domain model class diagram

## Requirements

- **Hardware**: ESP32-S3 development board, 2x LSM6DSV16X IMUs, 2x MAX98357A amplifiers, bone conduction transducers, vibrotactile motors
- **Software**: PlatformIO, Flutter SDK 3.8.0+, Node.js 18+, PostgreSQL 14+
- **Platforms**: macOS/Linux/Windows for development; iOS/Android/macOS for the app

## Roadmap

The following features are designed but not yet fully implemented. See [`docs/vision.md`](docs/vision.md) and [`docs/future_specs/`](docs/future_specs/) for details.

- **Programs framework** - Composable rehabilitation sequences combining exercises, rest periods, and questionnaires into structured programs with nesting support
- **User and permission system** - Manager/User roles with sharing controls (public, private, shared) and JWT authentication
- **Template system** - Exercise templates with configurable fields that can be resolved at program creation or runtime
- **Analysis and charts** - Built-in chart types (StandardDeviation, PhaseComparison, ImprovementSummary) for session analysis
- **Program versioning** - Immutable program and exercise snapshots for research reproducibility
- **Server-side program management** - Program CRUD, execution tracking, and progress persistence

## Contributing

Contributions are welcome! Please read [`CONTRIBUTING.md`](CONTRIBUTING.md) for development setup, coding standards, and the pull request process. This project follows the [Contributor Covenant Code of Conduct](CODE_OF_CONDUCT.md).

## Citing

If you use VestiCore in your research, please cite it:

> Florian Fritz. *VestiCore: An Open-Source Research Platform for Head-Mounted Multimodal Balance Feedback* (Version 1.0.0). 2026. https://github.com/flof-codes/vesticore

See [`CITATION.cff`](CITATION.cff) for machine-readable citation metadata.

## License

GNU General Public License v3.0 (GPL-3.0-only). See [`LICENSE`](LICENSE).

## Contact

**Author**: Florian Fritz
**Email**: me@flof.codes
