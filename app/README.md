# VestiCore App

Companion application for the VestiCore vestibular rehabilitation system. This Flutter app provides device control, exercise configuration, and data analysis capabilities for the VestiCore headset.

## Features

- **BLE Connectivity**: Reliable Bluetooth Low Energy communication with the VestiCore device
- **Exercise Configuration**: Visual exercise builder with JSON-based configuration
- **Real-time Monitoring**: Live orientation tracking and feedback visualization
- **Program Framework**: Comprehensive research program execution with type-safe data collection
- **Data Analysis**: Session recording, playback, and statistical analysis
- **Multi-platform**: Supports iOS, Android, and macOS

## Getting Started

### Prerequisites

- Flutter SDK 3.8.0 or higher
- iOS 12.0+ / Android API 21+ / macOS 10.15+
- VestiCore device for full functionality

### Installation

```bash
# Install dependencies
flutter pub get

# Run the app (default development config)
flutter run

# Build for production
flutter build ios
flutter build android
flutter build macos
```

### Environment Configuration

The app uses compile-time environment variables configured via `--dart-define` or `--dart-define-from-file`. Configuration files are located in the `config/` directory.

#### Running with Different Configurations

```bash
# Development (iOS Simulator/Web/macOS)
flutter run --dart-define-from-file=config/dev.json

# Development (Android Emulator - uses 10.0.2.2 instead of localhost)
flutter run --dart-define-from-file=config/dev-android.json

# Production Build
flutter build apk --dart-define-from-file=config/prod.json
flutter build ios --dart-define-from-file=config/prod.json

# Override single value
flutter run --dart-define=SERVER_URL=http://192.168.1.100:3000

# Running tests with configuration
flutter test --dart-define-from-file=config/dev.json
```

#### Configuration Files

- `config/dev.json` - Development configuration (localhost:3000)
- `config/dev-android.json` - Android emulator configuration (10.0.2.2:3000)
- `config/prod.json` - Production configuration
- `config/local.json` - Personal overrides (gitignored)

#### Platform-Specific Notes

- **iOS Simulator**: Use `localhost` or `127.0.0.1`
- **Android Emulator**: Use `10.0.2.2` to access host machine's localhost
- **Physical Devices**: Use your machine's LAN IP address (e.g., `192.168.1.100`)

#### Creating Custom Configurations

Create a new JSON file in the `config/` directory:

```json
{
  "SERVER_URL": "http://your-server.com:3000",
  "ENVIRONMENT": "staging"
}
```

Then run with:
```bash
flutter run --dart-define-from-file=config/your-config.json
```

### Permissions

The app requires the following permissions:
- **Bluetooth**: For device communication
- **Location** (Android only): Required for BLE scanning
- **Internet**: For data upload to research server

## Architecture

- **Service Layer**: Clean separation with BLE, data processing, and analysis services
- **Stream-based State**: Reactive architecture using Dart streams
- **Type-safe Models**: No dynamic types, full compile-time safety
- **Program Framework**: Reusable blocks for exercises, rest periods, and questionnaires

## Testing

```bash
# Run all tests
flutter test

# Run with coverage
flutter test --coverage

# Run tests (unit + integration in test/)
flutter test
```

## Development

For development guidance and patterns, refer to:
- `lib/widgets/framework/` - Program framework implementation
- `lib/services/` - Core service implementations
