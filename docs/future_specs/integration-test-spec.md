# VestiCore Integration Test System Specification

**Version:** 1.1
**Date:** 2025-01-17
**Status:** Design Phase - Not Yet Implemented

---

## Table of Contents

1. [Overview](#overview)
2. [System Architecture](#system-architecture)
3. [Component Specifications](#component-specifications)
4. [Data Flow](#data-flow)
5. [File Formats & Protocols](#file-formats--protocols)
6. [Build System](#build-system)
7. [Testing Workflow](#testing-workflow)
8. [Implementation Phases](#implementation-phases)
9. [Known Limitations & Trade-offs](#known-limitations--trade-offs)

---

## 1. Overview

### 1.1 Goals

Enable end-to-end integration testing of the VestiCore app with a simulated device that:
- Uses **real device firmware code** (CommandManager, OrientationEstimator, DataGateway, etc.)
- Replays **real recorded IMU sensor data** from CSV files
- Communicates via **mocked BLE layer** using TCP sockets
- Runs **locally on macOS** (no ESP32 hardware required)
- Supports **accelerated playback** for fast test execution
- Validates **complete exercise workflows** from JSON config to session completion

### 1.2 Key Components

1. **Data Extraction Firmware** - Records raw dual-IMU data from device at maximum achievable rate (1000-1200Hz)
2. **Python Augmentation Script** - Augments recorded data to 3840Hz using interpolation and realistic noise characteristics
3. **Device Simulator** - Native executable running real device logic with mocked hardware
4. **BLE Transport Abstraction** - Interface layer for swapping BLE with TCP in tests
5. **Integration Test Suite** - Flutter integration tests spawning simulator and verifying flows

### 1.3 Non-Goals

- Supporting platforms other than macOS (for now)
- Testing hardware-specific failures (sensor errors, power issues)
- Real-time device firmware debugging
- Production deployment of simulator
- Bit-perfect replication of 3840Hz native sampling (see [Known Limitations](#known-limitations--trade-offs))

---

## 2. System Architecture

### 2.1 Serial Throughput Analysis

**Maximum Serial Bandwidth Calculation:**
```
Serial configuration: 921,600 baud, 8N1 (8 data bits, 1 start, 1 stop = 10 bits/byte)
Effective bandwidth: 921,600 ÷ 10 = 92,160 bytes/second
```

**Dual-IMU Data Requirements:**
```
Native rate (3840 Hz):
  3840 Hz × 2 IMUs × 31 bytes/packet = 237,120 bytes/second
  237,120 ÷ 92,160 = 2.57× OVER CAPACITY ❌

Maximum achievable rate (with 80% utilization for safety):
  (92,160 × 0.8) ÷ (2 IMUs × 31 bytes) = 1,190 Hz ✓
```

**Conclusion:** We record at **1000-1200 Hz** (maximum achievable rate), then augment to 3840 Hz.

### 2.2 Architecture Diagram

```
┌─────────────────────────────────────────────────────────────────┐
│                    RECORDING PHASE                              │
│                                                                 │
│  ┌──────────────┐   Binary    ┌─────────────────────────────┐ │
│  │   Device     │   Stream    │   Python Recording Script   │ │
│  │   (ESP32)    │────────────>│   - Send commands           │ │
│  │              │   921600    │   - Capture binary data     │ │
│  │  Extraction  │   baud      │   - Augment 1200→3840Hz     │ │
│  │  Firmware    │   1200 Hz   │   - Add realistic noise     │ │
│  └──────────────┘             │   - Output CSV              │ │
│                                └─────────────────────────────┘ │
│                                           │                     │
│                                           ▼                     │
│                              sensor_data/balance_30s.csv        │
│                              (3840 Hz × 30s × 2 IMUs)          │
└─────────────────────────────────────────────────────────────────┘

┌─────────────────────────────────────────────────────────────────┐
│                    TESTING PHASE                                │
│                                                                 │
│  ┌────────────────────────────────────────────────────────┐   │
│  │          Flutter Integration Test                       │   │
│  │  ┌──────────────────────────────────────────────────┐  │   │
│  │  │  App Code (Dart)                                 │  │   │
│  │  │  ├── BleService (uses IBleTransport)            │  │   │
│  │  │  ├── SessionStream                               │  │   │
│  │  │  ├── DeviceStreams                               │  │   │
│  │  │  └── Protocol Parsers                            │  │   │
│  │  └──────────────────────────────────────────────────┘  │   │
│  │                          │                              │   │
│  │                          │ IBleTransport                │   │
│  │                          │ (6 virtual channels)         │   │
│  │                          ▼                              │   │
│  │  ┌──────────────────────────────────────────────────┐  │   │
│  │  │  SocketTransport (implements IBleTransport)     │  │   │
│  │  │  └── TCP Socket Client (localhost:5555)         │  │   │
│  │  └──────────────────────────────────────────────────┘  │   │
│  └────────────────────────────────────────────────────────┘   │
│                          │ TCP                                 │
│                          │ (6 virtual channels)                │
│                          ▼                                      │
│  ┌────────────────────────────────────────────────────────┐   │
│  │     Device Simulator Process (Native Executable)       │   │
│  │  ┌──────────────────────────────────────────────────┐  │   │
│  │  │  Real Device Code (C++)                          │  │   │
│  │  │  ├── CommandManager ✓                            │  │   │
│  │  │  ├── OrientationEstimator ✓                      │  │   │
│  │  │  ├── HomePositionManager ✓                       │  │   │
│  │  │  ├── DeadZone ✓                                  │  │   │
│  │  │  ├── DataGateway ✓                               │  │   │
│  │  │  ├── Metronome ✓                                 │  │   │
│  │  │  ├── JumpLandingDetector ✓                       │  │   │
│  │  │  ├── CalibrationCommand ✓                        │  │   │
│  │  │  └── FeedbackLoopController ✓                    │  │   │
│  │  └──────────────────────────────────────────────────┘  │   │
│  │  ┌──────────────────────────────────────────────────┐  │   │
│  │  │  Mocked Hardware Layer                           │  │   │
│  │  │  ├── MockMultiIMU (CSV playback @ 3840Hz)       │  │   │
│  │  │  ├── SocketTransport (TCP server)                │  │   │
│  │  │  ├── MockAudioGenerator                          │  │   │
│  │  │  └── MockTactileFeedback                         │  │   │
│  │  └──────────────────────────────────────────────────┘  │   │
│  └────────────────────────────────────────────────────────┘   │
│                          ▲                                      │
│                          │                                      │
│                ENV: SENSOR_DATA_CSV=path/to/balance_30s.csv    │
└─────────────────────────────────────────────────────────────────┘
```

### 2.3 Key Design Decisions

| Decision | Rationale |
|----------|-----------|
| **1000-1200Hz recording rate** | Maximum achievable over serial (921,600 baud) |
| **Linear interpolation + noise** | Augment to 3840Hz while maintaining timing relationships |
| **TCP with virtual channels** | Simpler than mocking BLE stack, identical protocol semantics |
| **Environment variable for CSV** | Clean test isolation, no runtime protocol changes needed |
| **Restart simulator per test** | Fresh state, avoid state pollution between tests |
| **10x default playback speed** | Fast tests while maintaining timing relationships |
| **IBleTransport interface** | Clean abstraction, app code unchanged except DI layer |

---

## 3. Component Specifications

### 3.1 Data Extraction Firmware

**Location:** `device/src/data_extraction_main.cpp` (to be created)

**Purpose:** Record raw dual-IMU sensor data at maximum achievable rate (1000-1200Hz) and transmit via Serial as binary stream.

**Features:**
- Configurable sampling rate (100Hz - 1200Hz)
- Binary packet format for high throughput
- Command-driven start/stop recording
- LED indication when recording active
- Fixed-size packet structure

**Binary Packet Format:**
```cpp
struct IMUDataPacket {
    uint32_t timestamp_ms;     // 4 bytes - milliseconds since recording start
    uint8_t imu_id;            // 1 byte - 1=left IMU, 2=right IMU
    float gyro_x;              // 4 bytes - rad/s
    float gyro_y;              // 4 bytes - rad/s
    float gyro_z;              // 4 bytes - rad/s
    float accel_x;             // 4 bytes - g
    float accel_y;             // 4 bytes - g
    float accel_z;             // 4 bytes - g
    // TOTAL: 29 bytes per packet
};
```

**Throughput at 1200Hz:**
```
1200 Hz × 2 IMUs × 29 bytes = 69,600 bytes/second
69,600 ÷ 92,160 = 75% utilization ✓
```

**Commands:**
- `RECORD_START <rate_hz>` - Start recording at specified rate (100-1200)
- `RECORD_STOP` - Stop recording
- `RECORD_STATUS` - Query recording status

**Serial Configuration:**
- Baud: 921600
- Format: 8N1
- Flow control: None

**PlatformIO Environment:**
```ini
[env:data_extraction]
platform = espressif32
framework = arduino
board = waveshare_esp32_s3_nano
build_flags =
    -I include/common
    -DDATA_EXTRACTION_MODE
monitor_speed = 921600
lib_deps =
    ${env.lib_deps}
    ESP32 BLE Arduino
build_src_filter = +<*> -<main.cpp> -<simulator/*> +<data_extraction_main.cpp>
```

---

### 3.2 Python Recording & Augmentation Script

**Location:** `device/tools/record_sensor_data.py` (to be created)

**Purpose:** Control data extraction firmware, capture binary stream, augment to 3840Hz, and output CSV.

**Usage:**
```bash
python device/tools/record_sensor_data.py \
  --device /dev/cu.usbmodem101 \
  --baud 921600 \
  --output device/test/fixtures/sensor_data/balance_30s.csv \
  --rate 1200 \
  --duration 30 \
  --target-rate 3840
```

**Workflow:**
1. Connect to device serial port
2. Send `RECORD_START <rate>` command
3. Capture binary packets for `duration` seconds
4. Send `RECORD_STOP` command
5. Augment data from `rate` to `target-rate` using linear interpolation
6. Add realistic sensor noise based on LSM6DSV16X datasheet specs
7. Write CSV file with header row

**Augmentation Algorithm:**
```python
def augment_imu_data(samples, source_rate, target_rate):
    """
    Augment IMU data from source_rate (e.g., 1200Hz) to target_rate (3840Hz).

    Steps:
    1. Linear interpolation between samples
    2. Add realistic sensor noise

    Note: This does NOT perfectly replicate native 3840Hz sampling - see limitations.
    """
    # 1. Linear interpolation
    interpolated = []
    ratio = target_rate / source_rate  # e.g., 3840/1200 = 3.2

    for i in range(len(samples) - 1):
        s1, s2 = samples[i], samples[i + 1]
        time_delta = s2.timestamp - s1.timestamp

        # Generate intermediate samples
        num_intermediate = int(ratio) - 1
        for j in range(num_intermediate + 1):
            alpha = j / ratio
            interpolated_sample = IMUSample(
                timestamp=s1.timestamp + time_delta * alpha,
                gyro=s1.gyro * (1 - alpha) + s2.gyro * alpha,
                accel=s1.accel * (1 - alpha) + s2.accel * alpha,
            )
            interpolated.append(interpolated_sample)

    # 2. Add realistic noise
    # LSM6DSV16X Noise Characteristics at 3840 Hz:
    # - Gyro noise density: 3.8 mdps/√Hz @ 4000 Hz ODR
    # - Accel noise density: 65 μg/√Hz @ 6.4 kHz ODR

    gyro_noise_std = 3.8e-3 * np.sqrt(target_rate / 2)  # deg/s
    accel_noise_std = 65e-6 * np.sqrt(target_rate / 2)  # g

    for sample in interpolated:
        sample.gyro += np.random.normal(0, gyro_noise_std, 3)
        sample.accel += np.random.normal(0, accel_noise_std, 3)

    return interpolated
```

**CSV Output Format:**
```csv
timestamp_ms,imu1_gx,imu1_gy,imu1_gz,imu1_ax,imu1_ay,imu1_az,imu2_gx,imu2_gy,imu2_gz,imu2_ax,imu2_ay,imu2_az
0,0.010000,-0.020000,0.005000,0.980000,0.010000,0.150000,0.015000,-0.018000,0.008000,0.970000,0.020000,0.160000
0,0.000000,0.000000,0.000000,0.000000,0.000000,0.000000,0.016000,-0.019000,0.009000,0.971000,0.021000,0.161000
1,0.011000,-0.021000,0.006000,0.981000,0.011000,0.151000,0.000000,0.000000,0.000000,0.000000,0.000000,0.000000
```

**Notes:**
- All-zero entries indicate no data from that IMU at that timestamp
- Most timestamps have both IMUs, but misalignment possible
- Timestamps are absolute (milliseconds since recording start)
- Expected row count: `~230,401 rows` (header + 3840 Hz × 30s × 2 IMUs)

**Dependencies:**
```bash
pip install pyserial numpy pandas
```

---

### 3.3 Device Simulator

**Location:** `device/src/simulator/` (to be created)

**Purpose:** Native executable that runs real device firmware logic with mocked hardware layers.

**Architecture:**

```
simulator/
├── main.cpp                    # Entry point, setup, main loop
├── MockMultiIMU.h/cpp          # CSV playback as IMU data
├── SocketTransport.h/cpp       # TCP server with 6 virtual channels
├── MockAudioGenerator.h/cpp    # No-op audio output
├── MockTactileFeedback.h/cpp   # No-op haptic output
├── SimulatorConfig.h           # Configuration constants
└── arduino_mocks.h             # Arduino API mocks
```

**MockMultiIMU:**
```cpp
class MockMultiIMU {
public:
    MockMultiIMU(const char* csvPath, float playbackSpeed = 10.0f);

    bool begin();
    bool update();  // Called in main loop, advances playback

    // Same interface as real MultiIMU
    bool getIMU1Data(Vec3& gyro, Vec3& accel);
    bool getIMU2Data(Vec3& gyro, Vec3& accel);

private:
    std::vector<IMUSample> samples_;
    size_t currentIndex_;
    uint32_t startTime_;
    float playbackSpeed_;

    void loadCSV(const char* path);
    uint32_t getCurrentPlaybackTime();

    // Buffering for high-rate playback
    std::queue<IMUSample> imu1Buffer_;
    std::queue<IMUSample> imu2Buffer_;
    void fillBuffers();  // Called by update(), queues samples due for transmission
};
```

**SocketTransport:**
```cpp
class SocketTransport {
public:
    SocketTransport(uint16_t port = 5555);

    bool begin();
    bool isConnected() const;
    void update();  // Process incoming commands, send queued data

    // Same interface as BleService
    bool sendData(const String& data);
    bool sendOrientationData(uint32_t ts, float p, float r, float y);
    bool sendHomePositionData(const uint8_t* data, size_t size);
    bool sendDeadZoneData(const uint8_t* data, size_t size);
    bool sendBatchTransfer(const uint8_t* data, size_t size);

    void setCommandHandler(void (*callback)(const String&));

private:
    int serverSocket_;
    int clientSocket_;
    uint16_t port_;

    // Outgoing data queues (to avoid blocking)
    std::queue<std::vector<uint8_t>> txQueue_;
    std::queue<std::vector<uint8_t>> dataQueue_;
    std::queue<std::vector<uint8_t>> homeQueue_;
    std::queue<std::vector<uint8_t>> deadzoneQueue_;
    std::queue<std::vector<uint8_t>> batchQueue_;

    // Virtual channel protocol: [channel_id: 1 byte][data_length: 2 bytes][data: N bytes]
    enum Channel { TX = 0x01, RX = 0x02, DATA = 0x03, HOME = 0x04, DEADZONE = 0x05, BATCH = 0x06 };

    void sendQueuedData();  // Drain queues without blocking
};
```

**Main Loop (Fixed Timing):**
```cpp
int main(int argc, char* argv[]) {
    // Parse command-line arguments
    const char* csvPath = getenv("SENSOR_DATA_CSV");
    if (!csvPath) {
        fprintf(stderr, "ERROR: SENSOR_DATA_CSV environment variable not set\n");
        return 1;
    }

    float playbackSpeed = 10.0f;  // Default
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--playback-speed") == 0 && i + 1 < argc) {
            playbackSpeed = atof(argv[i + 1]);
        }
    }

    // Initialize mocked hardware
    MockMultiIMU mockIMU(csvPath, playbackSpeed);
    SocketTransport transport(5555);
    MockAudioGenerator mockAudio;
    MockTactileFeedback mockHaptic;

    // Initialize DeviceContext with mocks
    DeviceContext context;
    context.initializeWithMocks(&mockIMU, &transport, &mockAudio, &mockHaptic);

    // Main loop timing
    const uint32_t TARGET_LOOP_RATE_HZ = 4000;  // Match real device
    const uint32_t LOOP_PERIOD_US = 1000000 / TARGET_LOOP_RATE_HZ;  // 250 µs

    auto lastLoopTime = std::chrono::high_resolution_clock::now();

    while (true) {
        auto loopStart = std::chrono::high_resolution_clock::now();

        // Core updates (same as real device)
        mockIMU.update();                        // Advance CSV playback, fill buffers
        context.feedbackController.update();     // Process sensor fusion, audio, etc.
        context.commandManager.update();         // Process commands
        transport.update();                      // Send queued TCP data, recv commands

        // Sleep to maintain loop rate
        auto loopEnd = std::chrono::high_resolution_clock::now();
        auto elapsed = std::chrono::duration_cast<std::chrono::microseconds>(loopEnd - loopStart);

        if (elapsed.count() < LOOP_PERIOD_US) {
            usleep(LOOP_PERIOD_US - elapsed.count());
        }
    }

    return 0;
}
```

**Arduino API Mocks:**

Required mocks for PlatformIO native environment:

```cpp
// arduino_mocks.h
#include <string>
#include <cstdint>
#include <chrono>

// String class
class String {
public:
    String() : data_() {}
    String(const char* str) : data_(str ? str : "") {}
    String(int n);
    String(unsigned int n);
    String(long n);
    String(unsigned long n);
    String(float n, int decimals = 2);

    const char* c_str() const { return data_.c_str(); }
    size_t length() const { return data_.length(); }
    bool startsWith(const String& prefix) const;
    String substring(size_t start) const;
    String substring(size_t start, size_t end) const;
    int indexOf(char c) const;
    int indexOf(const String& str) const;
    bool equals(const String& other) const;

    String& operator=(const String& other);
    String& operator+=(const String& other);
    String& operator+=(const char* str);
    String& operator+=(char c);

    char operator[](size_t index) const;

private:
    std::string data_;
};

// Time functions
unsigned long millis();
unsigned long micros();
void delay(unsigned long ms);
void delayMicroseconds(unsigned int us);

// Serial mock
class SerialClass {
public:
    void begin(unsigned long baud) {}
    void print(const char* str);
    void print(const String& str);
    void print(int n);
    void print(float n);
    void println(const char* str);
    void println(const String& str);
    void println(int n);
    void println(float n);
    void println();
    size_t write(const uint8_t* buf, size_t size);
    bool available() { return false; }
    int read() { return -1; }

    // Printf-style formatting
    size_t printf(const char* format, ...);
};
extern SerialClass Serial;

// GPIO constants
#define HIGH 1
#define LOW 0
#define INPUT 0
#define OUTPUT 1
#define INPUT_PULLUP 2
#define LED_BUILTIN 13

void pinMode(uint8_t pin, uint8_t mode);
void digitalWrite(uint8_t pin, uint8_t val);
int digitalRead(uint8_t pin);

// Math helpers
#define PI 3.14159265358979323846
#define DEG_TO_RAD 0.017453292519943295
#define RAD_TO_DEG 57.29577951308232

// Utility functions
long map(long x, long in_min, long in_max, long out_min, long out_max);
long constrain(long x, long a, long b);
```

**PlatformIO Environment:**
```ini
[env:simulator]
platform = native
build_flags =
    -DSIMULATOR_MODE
    -std=c++17
    -I device/src/simulator
    -I device/src
    -I device/include/common
lib_deps =
    bblanchon/ArduinoJson @ ^6.21.0
build_src_filter =
    +<*>
    -<main.cpp>
    -<data_extraction_main.cpp>
    -<hardware/BleService.*>
    -<hardware/MultiIMU.*>
    -<hardware/AudioGenerator.*>
    -<hardware/TactileFeedback.*>
    +<simulator/*>
```

---

### 3.4 BLE Transport Abstraction (App Side)

**Location:** `app/lib/services/transport/` (to be created)

**Purpose:** Abstract BLE communication to allow swapping with TCP in tests.

**Interface:**
```dart
// transport/i_ble_transport.dart
abstract class IBleTransport {
  // Connection management
  Stream<bool> get connectionStateStream;
  bool get isConnected;
  Future<void> connect();
  Future<void> disconnect();

  // Command transmission
  Future<bool> sendRawCommand(String command);

  // Data reception streams (6 characteristics)
  Stream<String> get txStream;              // Text messages
  Stream<Uint8List> get dataStream;         // Orientation packets
  Stream<Uint8List> get homeStream;         // Home position packets
  Stream<Uint8List> get deadzoneStream;     // Deadzone packets
  Stream<Uint8List> get batchStream;        // Batch transfers

  void dispose();
}
```

**Real BLE Implementation:**
```dart
// transport/flutter_blue_transport.dart
class FlutterBlueTransport implements IBleTransport {
  final BluetoothDevice device;

  FlutterBlueTransport(this.device);

  @override
  Future<void> connect() async {
    await device.connect();
    await _setupCharacteristics();
  }

  // ... implements all IBleTransport methods using flutter_blue_plus
}
```

**Mock TCP Implementation:**
```dart
// transport/socket_transport.dart
class SocketTransport implements IBleTransport {
  final String host;
  final int port;

  Socket? _socket;
  final _connectionStateController = StreamController<bool>.broadcast();
  final _txController = StreamController<String>.broadcast();
  final _dataController = StreamController<Uint8List>.broadcast();
  final _homeController = StreamController<Uint8List>.broadcast();
  final _deadzoneController = StreamController<Uint8List>.broadcast();
  final _batchController = StreamController<Uint8List>.broadcast();

  SocketTransport({this.host = 'localhost', this.port = 5555});

  @override
  Stream<bool> get connectionStateStream => _connectionStateController.stream;

  @override
  Stream<String> get txStream => _txController.stream;

  @override
  Stream<Uint8List> get dataStream => _dataController.stream;

  @override
  Stream<Uint8List> get homeStream => _homeController.stream;

  @override
  Stream<Uint8List> get deadzoneStream => _deadzoneController.stream;

  @override
  Stream<Uint8List> get batchStream => _batchController.stream;

  @override
  Future<void> connect() async {
    _socket = await Socket.connect(host, port);
    _connectionStateController.add(true);

    // Listen for incoming data and route to appropriate stream
    _socket!.listen(
      (data) => _processIncomingData(Uint8List.fromList(data)),
      onDone: () {
        _connectionStateController.add(false);
      },
      onError: (error) {
        _connectionStateController.add(false);
      },
    );
  }

  void _processIncomingData(Uint8List data) {
    // Virtual channel protocol: [channel_id: 1 byte][length: 2 bytes][data: N bytes]
    if (data.length < 3) return;

    final channelId = data[0];
    final length = (data[1] << 8) | data[2];

    if (data.length < 3 + length) return;  // Incomplete packet

    final payload = data.sublist(3, 3 + length);

    switch (channelId) {
      case 0x01: // TX channel
        _txController.add(utf8.decode(payload));
        break;
      case 0x03: // DATA channel
        _dataController.add(payload);
        break;
      case 0x04: // HOME channel
        _homeController.add(payload);
        break;
      case 0x05: // DEADZONE channel
        _deadzoneController.add(payload);
        break;
      case 0x06: // BATCH channel
        _batchController.add(payload);
        break;
    }
  }

  @override
  Future<bool> sendRawCommand(String command) async {
    if (_socket == null) return false;

    final bytes = utf8.encode('$command\n');
    // Wrap in virtual channel protocol: RX channel = 0x02
    final packet = Uint8List(3 + bytes.length);
    packet[0] = 0x02;  // RX channel
    packet[1] = (bytes.length >> 8) & 0xFF;
    packet[2] = bytes.length & 0xFF;
    packet.setRange(3, packet.length, bytes);

    _socket!.add(packet);
    return true;
  }

  @override
  bool get isConnected => _socket != null;

  @override
  Future<void> disconnect() async {
    await _socket?.close();
    _socket = null;
    _connectionStateController.add(false);
  }

  @override
  void dispose() {
    disconnect();
    _connectionStateController.close();
    _txController.close();
    _dataController.close();
    _homeController.close();
    _deadzoneController.close();
    _batchController.close();
  }
}
```

**BleService Refactor:**
```dart
// services/ble_service.dart (refactored to use IBleTransport)
class BleService {
  final IBleTransport _transport;

  // Constructor injection - defaults to real BLE, can be overridden for tests
  BleService({IBleTransport? transport})
      : _transport = transport ?? _createDefaultTransport();

  static IBleTransport _createDefaultTransport() {
    // In real app, this would discover and connect to device
    // For now, throw - transport must be provided
    throw UnimplementedError('Must provide transport in constructor');
  }

  Future<void> connect() => _transport.connect();

  Future<bool> sendCommand(String cmd) => _transport.sendRawCommand(cmd);

  // Wire up protocol processors to transport streams
  void _setupProtocolWiring() {
    _transport.txStream.listen((line) {
      final msg = _messageRouter.processMessage(line);
      if (msg != null) _handleProtocolMessage(msg);
    });

    _transport.dataStream.listen((data) {
      _binaryProcessor.processBinaryPacket(data, BinaryPacketType.orientation);
    });

    _transport.homeStream.listen((data) {
      _binaryProcessor.processBinaryPacket(data, BinaryPacketType.homePosition);
    });

    _transport.deadzoneStream.listen((data) {
      _binaryProcessor.processBinaryPacket(data, BinaryPacketType.deadzone);
    });

    _transport.batchStream.listen((data) {
      final protocolMessage = _batchProcessor.processBatchData(data);
      if (protocolMessage != null) _handleProtocolMessage(protocolMessage);
    });
  }

  // ... rest of BleService implementation unchanged
}
```

---

### 3.5 Integration Test Suite

**Location:** `app/integration_test/` (to be created)

**Test Structure:**
```
integration_test/
├── device_simulator_test.dart       # Main test suite
├── helpers/
│   ├── simulator_process.dart       # Spawn/kill simulator
│   └── test_assertions.dart         # Custom matchers
└── fixtures/
    └── exercise_configs/
        ├── balance_30s.json
        ├── jump_landing_15s.json
        └── calibration_test.json
```

**Example Test:**
```dart
// integration_test/device_simulator_test.dart
void main() {
  group('Device Simulator Integration Tests', () {
    late SimulatorProcess simulator;
    late BleService bleService;

    setUp(() async {
      // Set environment variable for CSV file
      Platform.environment['SENSOR_DATA_CSV'] =
        'device/test/fixtures/sensor_data/balance_30s.csv';

      // Spawn simulator process
      simulator = SimulatorProcess();
      await simulator.start(playbackSpeed: 10.0);

      // Wait for simulator ready
      await Future.delayed(Duration(milliseconds: 500));

      // Create BleService with mock transport
      bleService = BleService(
        transport: SocketTransport(host: 'localhost', port: 5555),
      );

      // Connect to simulator
      await bleService.connect();

      // Verify connection
      expect(bleService.isConnected, true);
    });

    tearDown(() async {
      await bleService.disconnect();
      await simulator.stop();
    });

    testWidgets('Complete exercise flow with orientation streaming',
      (tester) async {
      // Load exercise config
      final exerciseJson = File('integration_test/fixtures/exercise_configs/balance_30s.json')
        .readAsStringSync();

      // Send exercise to simulator
      await bleService.sendRawCommand(exerciseJson);

      // Wait for exercise start
      await expectLater(
        bleService.deviceStreams.exerciseStream,
        emits(predicate((e) => e.type == ProtocolMessageType.exerciseStart)),
      );

      // Collect orientation samples
      final samples = <OrientationSample>[];
      final subscription = bleService.deviceStreams.liveOrientationStream
        .listen(samples.add);

      // Wait for exercise completion (CSV playback ends)
      // 30s recording at 10x speed = 3 seconds
      await Future.delayed(Duration(seconds: 5));

      await subscription.cancel();

      // Verify orientation data received
      expect(samples.length, greaterThan(100));
      expect(samples.first.timestamp, equals(0));

      // Verify session completion
      final session = await bleService.sessionStream.sessionStream.first
        .timeout(Duration(seconds: 2));

      expect(session.orientationSamples.length, equals(samples.length));
      expect(session.metadata, isNotNull);
    });

    testWidgets('Runtime parameter changes during exercise',
      (tester) async {
      // Start exercise
      final exerciseJson = File('integration_test/fixtures/exercise_configs/balance_30s.json')
        .readAsStringSync();
      await bleService.sendRawCommand(exerciseJson);

      // Wait for exercise start
      await expectLater(
        bleService.deviceStreams.exerciseStream,
        emits(predicate((e) => e.type == ProtocolMessageType.exerciseStart)),
      );

      // Send runtime parameter change
      await bleService.sendRawCommand('set audio.gain 1.5');

      // Verify parameter update received (via parameter notification)
      await expectLater(
        bleService.parameterUpdateStream,
        emits(predicate((update) =>
          update['parameter'] == 'audio.gain' && update['value'] == 1.5
        )),
      );
    });

    testWidgets('Calibration command flow', (tester) async {
      // Set CSV with calibration motion data
      await simulator.restartWithCSV(
        'device/test/fixtures/sensor_data/yes_nod_calibration_15s.csv',
      );

      await bleService.reconnect();

      // Send calibration command
      await bleService.sendRawCommand('calibrate 123');

      // Wait for calibration phases (audio feedback messages)
      final messages = <String>[];
      final subscription = bleService.deviceStreams.consoleStream
        .listen((msg) => messages.add(msg.content));

      // ~15s calibration at 10x = 1.5s
      await Future.delayed(Duration(seconds: 3));

      await subscription.cancel();

      // Verify calibration completed
      expect(
        messages.any((m) => m.contains('Calibration complete')),
        isTrue,
      );
    });
  });
}
```

**SimulatorProcess Helper:**
```dart
// integration_test/helpers/simulator_process.dart
class SimulatorProcess {
  Process? _process;
  String? _currentCSV;

  Future<void> start({double playbackSpeed = 10.0, String? csvPath}) async {
    final executable = 'device/.pio/build/simulator/program';

    _currentCSV = csvPath ?? Platform.environment['SENSOR_DATA_CSV'];

    final env = Map<String, String>.from(Platform.environment);
    if (_currentCSV != null) {
      env['SENSOR_DATA_CSV'] = _currentCSV!;
    }

    _process = await Process.start(
      executable,
      ['--playback-speed', playbackSpeed.toString()],
      environment: env,
    );

    // Log simulator output for debugging
    _process!.stdout.transform(utf8.decoder).listen((line) {
      print('[SIMULATOR] $line');
    });

    _process!.stderr.transform(utf8.decoder).listen((line) {
      print('[SIMULATOR ERROR] $line');
    });
  }

  Future<void> stop() async {
    _process?.kill(ProcessSignal.sigterm);
    await _process?.exitCode;
    _process = null;
  }

  Future<void> restart({double playbackSpeed = 10.0}) async {
    await stop();
    await Future.delayed(Duration(milliseconds: 100));
    await start(playbackSpeed: playbackSpeed);
  }

  Future<void> restartWithCSV(String csvPath, {double playbackSpeed = 10.0}) async {
    await stop();
    await Future.delayed(Duration(milliseconds: 100));
    await start(csvPath: csvPath, playbackSpeed: playbackSpeed);
  }
}
```

---

## 4. Data Flow

### 4.1 Recording Flow

```
┌─────────────┐
│   Python    │
│   Script    │
└──────┬──────┘
       │ 1. RECORD_START 1200
       ▼
┌─────────────────────┐
│  Data Extraction    │
│  Firmware (ESP32)   │
│                     │
│  Loop at 1200Hz:    │
│  ├─ Read dual IMU   │
│  ├─ Pack binary     │
│  └─ Send via Serial │
└──────┬──────────────┘
       │ 2. Binary stream @ 921600 baud
       │    (31 bytes/packet × 2400 packets/s = ~74KB/s, 81% utilization)
       ▼
┌─────────────────────┐
│   Python Script     │
│  ├─ Capture packets │
│  ├─ Parse binary    │
│  └─ Buffer data     │
└──────┬──────────────┘
       │ 3. After 30s
       │ RECORD_STOP
       ▼
┌─────────────────────┐
│   Augmentation      │
│  ├─ Interpolate     │
│  │   1200→3840Hz    │
│  ├─ Add noise       │
│  └─ Write CSV       │
└──────┬──────────────┘
       │ 4. Output
       ▼
    balance_30s.csv
    (3840 samples/s × 30s × 2 IMUs = ~230,401 rows including header)
```

### 4.2 Testing Flow

```
┌──────────────────┐
│ Integration Test │
└────────┬─────────┘
         │ 1. Set ENV var
         │    SENSOR_DATA_CSV=balance_30s.csv
         │
         │ 2. Spawn process
         ▼
┌─────────────────────────────────┐
│      Simulator Process          │
│  ┌────────────────────────────┐ │
│  │ main():                    │ │
│  │  ├─ Load CSV from ENV      │ │
│  │  ├─ Initialize mocks       │ │
│  │  ├─ Setup DeviceContext    │ │
│  │  └─ Start TCP server 5555  │ │
│  └────────────────────────────┘ │
└────────┬────────────────────────┘
         │ 3. Listen on :5555
         ▼
┌──────────────────┐
│ Integration Test │
│  └─ Connect TCP  │
└────────┬─────────┘
         │ 4. Send JSON exercise config
         ▼
┌─────────────────────────────────┐
│      Simulator Process          │
│  ┌────────────────────────────┐ │
│  │ SocketTransport receives   │ │
│  │  └─> CommandManager        │ │
│  │       └─> JsonExerciseCmd  │ │
│  │            └─> DataGateway │ │
│  │                 └─> Start  │ │
│  └────────────────────────────┘ │
│  ┌────────────────────────────┐ │
│  │ FeedbackLoop @ 4kHz:       │ │
│  │  ├─ MockMultiIMU.update()  │ │
│  │  │   └─ Read CSV rows      │ │
│  │  │   └─ Fill buffers       │ │
│  │  ├─ OrientationEstimator   │ │
│  │  ├─ HomePositionManager    │ │
│  │  ├─ DeadZone               │ │
│  │  └─ DataGateway            │ │
│  │       └─> Queue packets    │ │
│  └────────┬───────────────────┘ │
│  ┌────────┼───────────────────┐ │
│  │ SocketTransport.update()   │ │
│  │  └─ Drain queued packets   │ │
│  └────────┬───────────────────┘ │
└───────────┼─────────────────────┘
            │ 5. Binary orientation packets
            │    (virtual channel DATA)
            ▼
┌──────────────────────────────────┐
│      Integration Test            │
│  ┌─────────────────────────────┐ │
│  │ SocketTransport receives    │ │
│  │  └─> BinaryPacketProcessor  │ │
│  │       └─> DeviceStreams     │ │
│  │            └─> SessionStream│ │
│  └─────────────────────────────┘ │
└──────────────────────────────────┘
```

---

## 5. File Formats & Protocols

### 5.1 Binary IMU Packet Format

**Structure:**
```
Offset | Size | Field        | Type     | Description
-------|------|--------------|----------|---------------------------
0      | 4    | timestamp_ms | uint32_t | Milliseconds since start
4      | 1    | imu_id       | uint8_t  | 1=left IMU, 2=right IMU
5      | 4    | gyro_x       | float    | Gyroscope X (rad/s)
9      | 4    | gyro_y       | float    | Gyroscope Y (rad/s)
13     | 4    | gyro_z       | float    | Gyroscope Z (rad/s)
17     | 4    | accel_x      | float    | Accel X (g)
21     | 4    | accel_y      | float    | Accel Y (g)
25     | 4    | accel_z      | float    | Accel Z (g)
-------|------|--------------|----------|---------------------------
TOTAL: 29 bytes
```

**Endianness:** Little-endian (ESP32 native)

### 5.2 CSV Format (After Augmentation)

**Header Row:**
```csv
timestamp_ms,imu1_gx,imu1_gy,imu1_gz,imu1_ax,imu1_ay,imu1_az,imu2_gx,imu2_gy,imu2_gz,imu2_ax,imu2_ay,imu2_az
```

**Data Rows:**
- **Timestamp:** Absolute milliseconds since recording start (integer)
- **IMU values:** Floating-point, 6 decimal places precision
- **Missing data:** All zeros (e.g., `0.0,0.0,0.0,0.0,0.0,0.0`) when no data from that IMU

**Example:**
```csv
timestamp_ms,imu1_gx,imu1_gy,imu1_gz,imu1_ax,imu1_ay,imu1_az,imu2_gx,imu2_gy,imu2_gz,imu2_ax,imu2_ay,imu2_az
0,0.010000,-0.020000,0.005000,0.980000,0.010000,0.150000,0.015000,-0.018000,0.008000,0.970000,0.020000,0.160000
0,0.000000,0.000000,0.000000,0.000000,0.000000,0.000000,0.016000,-0.019000,0.009000,0.971000,0.021000,0.161000
1,0.011000,-0.021000,0.006000,0.981000,0.011000,0.151000,0.000000,0.000000,0.000000,0.000000,0.000000,0.000000
```

**Expected row count:** `~230,401 rows` (1 header + 3840 Hz × 30s × 2 IMUs = 1 + 230,400)

### 5.3 TCP Virtual Channel Protocol

**Packet Structure:**
```
Offset | Size | Field      | Type     | Description
-------|------|------------|----------|---------------------------
0      | 1    | channel_id | uint8_t  | Channel identifier
1      | 2    | length     | uint16_t | Payload length (big-endian)
3      | N    | payload    | bytes    | Channel-specific data
-------|------|------------|----------|---------------------------
TOTAL: 3 + N bytes
```

**Channel IDs:**
```
0x01 - TX          (Device → App, text messages)
0x02 - RX          (App → Device, commands)
0x03 - DATA        (Device → App, orientation packets)
0x04 - HOME        (Device → App, home position packets)
0x05 - DEADZONE    (Device → App, deadzone packets)
0x06 - BATCH       (Device → App, batch transfers)
```

**Payload Formats:**
- **TX/RX:** UTF-8 text, newline-terminated
- **DATA/HOME/DEADZONE/BATCH:** Binary, same format as BLE characteristics

---

## 6. Build System

### 6.1 PlatformIO Environments

**Data Extraction Firmware:**
```bash
# Build and upload extraction firmware
pio run -e data_extraction -t upload -t monitor
```

**Device Simulator:**
```bash
# Build simulator executable
pio run -e simulator

# Output: device/.pio/build/simulator/program
```

### 6.2 Python Script Setup

```bash
# Install dependencies
pip install -r device/tools/requirements.txt

# requirements.txt:
# pyserial>=3.5
# numpy>=1.24.0
# pandas>=2.0.0
```

### 6.3 Flutter Integration Tests

```bash
# Run integration tests
cd app
flutter test integration_test/device_simulator_test.dart

# With verbose output
flutter test integration_test/device_simulator_test.dart --verbose
```

---

## 7. Testing Workflow

### 7.1 Recording New Test Data

**Step 1: Build and upload extraction firmware**
```bash
cd device
pio run -e data_extraction -t upload -t monitor
```

**Step 2: Record sensor data**
```bash
# Static balance (30 seconds at 1200Hz)
python device/tools/record_sensor_data.py \
  --device /dev/cu.usbmodem101 \
  --baud 921600 \
  --output device/test/fixtures/sensor_data/balance_static_30s.csv \
  --rate 1200 \
  --duration 30 \
  --target-rate 3840

# Yes-nod calibration motion (15 seconds)
python device/tools/record_sensor_data.py \
  --device /dev/cu.usbmodem101 \
  --baud 921600 \
  --output device/test/fixtures/sensor_data/yes_nod_calibration_15s.csv \
  --rate 1200 \
  --duration 15 \
  --target-rate 3840

# Walking exercise (30 seconds)
python device/tools/record_sensor_data.py \
  --device /dev/cu.usbmodem101 \
  --baud 921600 \
  --output device/test/fixtures/sensor_data/walking_30s.csv \
  --rate 1200 \
  --duration 30 \
  --target-rate 3840

# Jump landing sequences (15 seconds)
python device/tools/record_sensor_data.py \
  --device /dev/cu.usbmodem101 \
  --baud 921600 \
  --output device/test/fixtures/sensor_data/jump_landing_15s.csv \
  --rate 1200 \
  --duration 15 \
  --target-rate 3840
```

**Step 3: Verify CSV output**
```bash
# Check file size and row count
wc -l device/test/fixtures/sensor_data/balance_static_30s.csv
# Expected: ~230,401 rows (header + 3840 Hz × 30s × 2 IMUs)

# Inspect first few rows
head -n 5 device/test/fixtures/sensor_data/balance_static_30s.csv
```

### 7.2 Running Integration Tests

**Step 1: Build simulator**
```bash
cd device
pio run -e simulator
```

**Step 2: Run tests**
```bash
cd ../app
flutter test integration_test/device_simulator_test.dart
```

**Step 3: View test results**
```
00:01 +1: Complete exercise flow with orientation streaming
00:03 +2: Runtime parameter changes during exercise
00:05 +3: Calibration command flow
00:05 +3: All tests passed!
```

### 7.3 Debugging Test Failures

**View simulator logs:**
```bash
# Simulator stdout/stderr is captured by SimulatorProcess helper
# Check test output for [SIMULATOR] prefixed lines
```

**Manual simulator testing:**
```bash
# Start simulator manually
SENSOR_DATA_CSV=device/test/fixtures/sensor_data/balance_static_30s.csv \
  device/.pio/build/simulator/program --playback-speed 1.0

# Connect with netcat to test TCP protocol
nc localhost 5555

# Send commands (type and press Enter)
{"name":"test","segments":[{"max_duration_ms":5000}]}
stop
```

---

## 8. Implementation Phases

### Phase 1: Data Extraction & Augmentation (Week 1)

**Status:** Not Started

**Deliverables:**
- [ ] Data extraction firmware (`data_extraction_main.cpp`)
- [ ] Binary packet format implementation
- [ ] Python recording script (`record_sensor_data.py`)
- [ ] CSV augmentation algorithm with LSM6DSV16X noise specs
- [ ] 3-5 test fixture CSV files (balance, calibration, walking, jump)
- [ ] PlatformIO `data_extraction` environment

**Validation:**
- CSV files load without errors
- Row counts match expected (~230,401 for 30s recordings)
- Noise characteristics match datasheet values (gyro: ~0.166 deg/s RMS, accel: ~0.00285 g RMS)

---

### Phase 2: Arduino Mocks & Simulator Core (Week 2)

**Status:** Not Started

**Deliverables:**
- [ ] Arduino API mocks (`simulator/arduino_mocks.h/cpp`)
- [ ] MockMultiIMU with CSV playback (`simulator/MockMultiIMU.cpp`)
- [ ] SocketTransport TCP server (`simulator/SocketTransport.cpp`)
- [ ] Simulator main loop with proper 4kHz timing (`simulator/main.cpp`)
- [ ] PlatformIO simulator environment configuration

**Validation:**
- Simulator builds successfully (`pio run -e simulator`)
- Executable runs and loads CSV
- TCP server listens on port 5555
- netcat can connect and send/receive messages
- Main loop maintains 4kHz rate without blocking

---

### Phase 3: DeviceContext Mock Integration (Week 3)

**Status:** Not Started

**Deliverables:**
- [ ] MockAudioGenerator (no-op implementation)
- [ ] MockTactileFeedback (no-op implementation)
- [ ] DeviceContext initialization with mocks
- [ ] Command routing (JSON exercises, runtime params)
- [ ] Orientation data streaming via TCP with queuing

**Validation:**
- Simulator accepts JSON exercise config
- Orientation packets transmitted correctly at 3840Hz (batched)
- Metadata blocks and mode transitions sent
- Batch transfer at exercise end works
- No timing drift over 30s playback

---

### Phase 4: App Transport Abstraction (Week 4)

**Status:** Not Started

**Deliverables:**
- [ ] IBleTransport interface (`app/lib/services/transport/i_ble_transport.dart`)
- [ ] FlutterBlueTransport (existing BleService refactored)
- [ ] SocketTransport implementation
- [ ] BleService constructor injection
- [ ] Protocol processor wiring to transport streams

**Validation:**
- App connects to real device (no regression)
- App connects to simulator via SocketTransport
- All 6 channels work correctly
- Protocol parsing unchanged
- Existing app tests still pass

---

### Phase 5: Integration Test Infrastructure (Week 5)

**Status:** Not Started

**Deliverables:**
- [ ] SimulatorProcess helper class
- [ ] Test assertion utilities
- [ ] Example integration tests (3-5 scenarios)
- [ ] Test fixture exercise configs (JSON files)
- [ ] Documentation updates (README for running tests)

**Validation:**
- All integration tests pass
- Tests run in <30 seconds total (with 10x playback)
- Clear error messages on failure
- Documentation complete and accurate

---

## 9. Known Limitations & Trade-offs

### 9.1 Data Fidelity

**Recording Rate Limitation:**
- **Native device rate:** 3840 Hz
- **Maximum recordable rate:** ~1200 Hz (serial bandwidth constraint)
- **Testing rate:** 3840 Hz (augmented via interpolation)

**Implications:**
- ❌ High-frequency dynamics lost (quick head jerks, tremors >600 Hz)
- ❌ OrientationEstimator complementary filter not tested at native tuning
- ❌ Jump landing detector may behave differently (fast acceleration spikes smoothed)
- ✅ Timing relationships preserved (mode transitions, metronome sync)
- ✅ Low-frequency motion captured accurately (< 600 Hz)
- ✅ Still vastly better than 480Hz (12.5% of native rate)

**Rationale:** Despite limitations, 1200Hz→3840Hz augmentation provides **sufficient fidelity** for integration testing:
- Tests protocol parsing (100% accurate)
- Tests command handling (100% accurate)
- Tests data flow (100% accurate)
- Tests algorithms with ~31% degradation (acceptable for integration tests)

### 9.2 Sensor Noise Characteristics

**Noise Model:**
- **Based on:** LSM6DSV16X datasheet specifications
- **Applied to:** Interpolated samples (not measured from real high-rate data)
- **Accuracy:** Statistical properties match, but not time-domain characteristics

**Implications:**
- ✅ Mean and standard deviation correct
- ✅ Spectral density close to real sensor
- ❌ Temporal correlation structure different
- ❌ Outliers and non-Gaussian tails missing

### 9.3 Alternative Approaches Considered

**Why not just use 480Hz recordings?**
- Too much fidelity loss (12.5% of native rate)
- Orientation estimation severely degraded
- Jump detection likely broken entirely

**Why not capture at native 3840Hz over WiFi/SD card?**
- WiFi: Adds complexity, latency variability, connection stability issues
- SD card: Requires firmware changes, longer data extraction workflow, manual card removal
- Verdict: Not worth the complexity for integration testing

**Why not just test with synthetic data?**
- Doesn't validate sensor fusion algorithms with realistic motion
- Doesn't catch integration issues with real head dynamics
- Testing value significantly reduced

**Selected approach (1200Hz + augmentation):**
- ✅ Best balance of fidelity and practicality
- ✅ Captures 31% of native bandwidth (vs 12.5% for 480Hz)
- ✅ Simple workflow (serial capture + Python script)
- ✅ Good enough for integration testing goals

---

## 10. Success Criteria

### Functional Requirements

- [ ] Simulator runs real device code (CommandManager, OrientationEstimator, etc.)
- [ ] All 6 BLE channels work identically to real device
- [ ] CSV playback provides realistic dual-IMU data at 3840Hz
- [ ] Integration tests validate complete exercise flows
- [ ] Tests run locally on macOS without ESP32 hardware

### Performance Requirements

- [ ] Test suite completes in <30 seconds
- [ ] 10x playback speed default (30s recording = 3s test)
- [ ] Simulator startup time <500ms
- [ ] Memory usage <100MB per simulator instance
- [ ] Main loop maintains 4kHz rate without timing drift

### Quality Requirements

- [ ] Zero regressions in app BLE functionality
- [ ] Clean separation: IBleTransport abstraction implemented
- [ ] Comprehensive test coverage (happy path scenarios)
- [ ] Clear documentation with examples
- [ ] Known limitations explicitly documented

---

## 11. Future Enhancements

### Short-term (Post-MVP)

1. **Error scenario testing** - CSV files with sensor dropouts, malformed packets
2. **Multiple CSV switching** - Runtime command to change recording mid-test
3. **Parallel test execution** - Multiple simulators on different ports
4. **Performance profiling** - Timing analysis of simulator vs real device

### Long-term

1. **Cross-platform support** - Linux and Windows simulator builds
2. **Recording UI** - Desktop app for easier sensor data capture
3. **Cloud test fixtures** - Shared library of test recordings
4. **Continuous integration** - Automated testing on PR commits
5. **Higher-fidelity capture** - Explore WiFi/SD card options for native 3840Hz

---

## Appendix A: LSM6DSV16X Noise Characteristics

**Source:** LSM6DSV16X Datasheet (STMicroelectronics)

**Gyroscope Noise Density:**
- At 4000 Hz ODR: 3.8 mdps/√Hz
- At 1920 Hz ODR: 4.2 mdps/√Hz
- At 960 Hz ODR: 4.5 mdps/√Hz

**Accelerometer Noise Density:**
- At 6.4 kHz ODR: 65 μg/√Hz
- At 3.2 kHz ODR: 70 μg/√Hz
- At 1.6 kHz ODR: 75 μg/√Hz

**Noise Calculation for 3840 Hz Augmented Data:**
```python
# Gyroscope RMS noise (deg/s)
gyro_noise_density = 3.8e-3  # mdps/√Hz = 0.0038 deg/s/√Hz
gyro_noise_rms = gyro_noise_density * np.sqrt(3840 / 2)  # √(bandwidth)
# Result: ~0.166 deg/s RMS

# Accelerometer RMS noise (g)
accel_noise_density = 65e-6  # μg/√Hz = 0.000065 g/√Hz
accel_noise_rms = accel_noise_density * np.sqrt(3840 / 2)  # √(bandwidth)
# Result: ~0.00285 g RMS
```

---

## Appendix B: TCP Port Assignments

**Single TCP Connection with Virtual Channels:**

| Port | Purpose                  |
|------|--------------------------|
| 5555 | Simulator TCP Server     |

**Virtual Channel IDs:**

| ID   | Name     | Direction      | Purpose                  |
|------|----------|----------------|--------------------------|
| 0x01 | TX       | Device → App   | Text messages, metadata  |
| 0x02 | RX       | App → Device   | Commands (JSON, params)  |
| 0x03 | DATA     | Device → App   | Orientation packets      |
| 0x04 | HOME     | Device → App   | Home position packets    |
| 0x05 | DEADZONE | Device → App   | Deadzone packets         |
| 0x06 | BATCH    | Device → App   | Batch transfers          |

---

## Appendix C: File Structure

```
device/
├── src/
│   ├── main.cpp                           # Real device main (unchanged)
│   ├── data_extraction_main.cpp           # NEW: Data extraction firmware
│   ├── simulator/                         # NEW: Simulator code
│   │   ├── main.cpp                       # Simulator entry point
│   │   ├── MockMultiIMU.h/cpp            # CSV playback
│   │   ├── SocketTransport.h/cpp         # TCP server
│   │   ├── MockAudioGenerator.h/cpp      # No-op audio
│   │   ├── MockTactileFeedback.h/cpp     # No-op haptic
│   │   ├── arduino_mocks.h/cpp           # Arduino API mocks
│   │   └── SimulatorConfig.h             # Configuration
│   ├── core/                              # Existing device code (reused)
│   ├── hardware/                          # Existing hardware layer
│   └── commands/                          # Existing commands
├── test/
│   └── fixtures/
│       └── sensor_data/                   # NEW: Test CSV files
│           ├── balance_static_30s.csv
│           ├── yes_nod_calibration_15s.csv
│           ├── walking_30s.csv
│           └── jump_landing_15s.csv
├── tools/                                 # NEW: Python tools
│   ├── record_sensor_data.py             # Recording script
│   └── requirements.txt                   # Python dependencies
└── platformio.ini                         # Updated with new envs

app/
├── lib/
│   ├── services/
│   │   ├── ble_service.dart              # Refactored with IBleTransport
│   │   └── transport/                     # NEW: Transport abstraction
│   │       ├── i_ble_transport.dart      # Interface
│   │       ├── flutter_blue_transport.dart # Real BLE
│   │       └── socket_transport.dart      # Mock TCP
│   └── ...
└── integration_test/                      # NEW: Integration tests
    ├── device_simulator_test.dart
    ├── helpers/
    │   ├── simulator_process.dart
    │   └── test_assertions.dart
    └── fixtures/
        └── exercise_configs/
            ├── balance_30s.json
            └── jump_landing_15s.json
```

---

**End of Specification**
