# Platform Abstraction Layer (PAL) Migration Plan

## Goal

Replace the monolithic `compat/ArduinoCompat.h` with a clean, minimal platform abstraction layer that:
- Provides only what the codebase actually needs (not Arduino parity)
- Is easy to port to other platforms (STM32, nRF52, Zephyr, etc.)
- Uses standard C++ where possible (`std::string`, not Arduino `String`)
- Has focused, single-responsibility headers
- Uses namespaced APIs to avoid global macro pollution

## Current State

```
src/compat/
├── ArduinoCompat.h   (~700 lines, mixed concerns)
├── ArduinoCompat.cpp
├── StringCompat.h    (~400 lines, String class + StringHelper)
└── SPICompat.h
```

**Problems:**
- One giant file mixing unrelated concerns
- Arduino-specific naming
- Unused code (bit macros, some math constants)
- Custom `String` class when `std::string` is portable
- Global macros polluting namespace

## Target State

```
src/platform/
├── Platform.h        # Convenience header, includes all below
├── Time.h            # platform::millis, platform::delay, etc.
├── Gpio.h            # platform::gpio::*, constants isolated here
├── Spi.h             # platform::SpiBus singleton + SPIClass
├── Adc.h             # platform::adc::*
├── Pwm.h             # platform::pwm::*
├── Memory.h          # platform::memory::*
├── Serial.h          # platform::Serial console wrapper
└── Math.h            # platform::math::* constants and functions

src/compat/
├── ArduinoCompat.h   # Bridge header: just includes platform/Platform.h (temporary)
├── StringCompat.h    # Keep StringHelper namespace only (drop String class)
└── (delete bridge after migration complete)
```

## API Design Principles

### Namespaced APIs
All platform functions live in the `platform` namespace to avoid global pollution:

```cpp
// New style (preferred)
platform::millis();
platform::gpio::write(pin, platform::gpio::HIGH);

// Legacy aliases provided during transition
using namespace platform;  // or individual: using platform::millis;
```

### Isolated Constants
Macros like `HIGH`/`LOW`/`INPUT`/`OUTPUT` are isolated in their respective headers:

```cpp
// In Gpio.h only
namespace platform::gpio {
    constexpr int HIGH = 1;
    constexpr int LOW = 0;
    constexpr int INPUT = ...;
    constexpr int OUTPUT = ...;
}
```

## API Surface (Based on Actual Usage)

### Time.h (used in 33 files)
```cpp
namespace platform {
    uint32_t millis();
    uint64_t micros();
    void delay(uint32_t ms);
    void delayMicroseconds(uint32_t us);
}

// Legacy aliases (for gradual migration)
inline uint32_t millis() { return platform::millis(); }
inline void delay(uint32_t ms) { platform::delay(ms); }
// etc.
```

### Gpio.h (used in 10 files)
```cpp
namespace platform::gpio {
    // Constants (not macros)
    constexpr int INPUT = 0;
    constexpr int OUTPUT = 1;
    constexpr int INPUT_PULLUP = 2;
    constexpr int INPUT_PULLDOWN = 3;
    constexpr int LOW = 0;
    constexpr int HIGH = 1;

    void setMode(int pin, int mode);
    void write(int pin, int value);
    int read(int pin);
}

// Legacy aliases
inline void pinMode(int pin, int mode) { platform::gpio::setMode(pin, mode); }
inline void digitalWrite(int pin, int val) { platform::gpio::write(pin, val); }
inline int digitalRead(int pin) { return platform::gpio::read(pin); }
#define HIGH platform::gpio::HIGH
#define LOW platform::gpio::LOW
// etc.
```

### Spi.h (used by IMU drivers)
```cpp
namespace platform::spi {
    // Bus management singleton - ensures bus init/free happens once per host
    class SpiBus {
    public:
        static SpiBus& getInstance(spi_host_device_t host);
        spi_host_device_t getHost() const;
        bool isInitialized() const;
    private:
        // Prevents multiple init/free of same bus
    };
}

// SPIClass uses SpiBus internally
class SPIClass {
public:
    SPIClass(spi_host_device_t host);
    void begin(int sclk, int miso, int mosi, int ss = -1);
    void end();
    // ... transfer methods
private:
    platform::spi::SpiBus& _bus;
};
```

### Adc.h (used in 2 files - BatteryMonitor)
```cpp
namespace platform::adc {
    enum class Attenuation { DB_0, DB_2_5, DB_6, DB_12 };

    void setAttenuation(int pin, Attenuation atten);
    int read(int pin);
}

// Legacy aliases
inline void analogSetPinAttenuation(int pin, int atten) { ... }
inline int analogRead(int pin) { return platform::adc::read(pin); }
```

### Pwm.h (used in 4 files - TactileFeedback, MultiIMU)
```cpp
namespace platform::pwm {
    uint32_t setup(uint8_t channel, uint32_t freq, uint8_t resolution);
    void attachPin(int pin, uint8_t channel);
    void write(uint8_t channel, uint32_t duty);
    void detachPin(int pin);
}

// Legacy aliases
inline double ledcSetup(uint8_t ch, double freq, uint8_t res) { ... }
inline void ledcAttachPin(int pin, uint8_t ch) { platform::pwm::attachPin(pin, ch); }
inline void ledcWrite(uint8_t ch, uint32_t duty) { platform::pwm::write(ch, duty); }
```

### Memory.h (used in 4 files)
```cpp
namespace platform::memory {
    void* allocPsram(size_t size);
    void* callocPsram(size_t count, size_t size);
    void* reallocPsram(void* ptr, size_t size);

    size_t getFreePsram();
    size_t getTotalPsram();
    size_t getFreeHeap();
    size_t getTotalHeap();
    size_t getMinFreeHeap();
    size_t getLargestFreeBlock();

    const char* getChipModel();
    uint8_t getChipRevision();
}

// Legacy aliases
inline void* ps_malloc(size_t size) { return platform::memory::allocPsram(size); }
```

### Serial.h (used in 9 files)
```cpp
namespace platform {
    class SerialPort {
    public:
        void begin(unsigned long baud = 115200);
        void end();
        int available();
        int read();
        size_t write(uint8_t c);
        size_t write(const uint8_t* buf, size_t size);
        size_t print(const char* str);
        size_t print(const std::string& str);
        size_t println(const char* str = "");
        size_t printf(const char* format, ...);
    };

    extern SerialPort Serial;
}

// Legacy alias
using platform::Serial;
```

### Math.h
```cpp
namespace platform::math {
    constexpr double PI = 3.14159265358979323846;
    constexpr double DEG_TO_RAD = 0.017453292519943295;
    constexpr double RAD_TO_DEG = 57.29577951308232;

    template<typename T>
    constexpr T constrain(T x, T low, T high) {
        return (x < low) ? low : ((x > high) ? high : x);
    }

    template<typename T>
    constexpr T min(T a, T b) { return (a < b) ? a : b; }

    template<typename T>
    constexpr T max(T a, T b) { return (a > b) ? a : b; }
}

// Legacy macros (only if needed)
#ifndef PI
#define PI platform::math::PI
#endif
#define constrain(x, lo, hi) platform::math::constrain(x, lo, hi)
```

## Migration Phases

### Phase 1: Create Platform Headers + Bridge (Low Risk)
1. Create `src/platform/` directory
2. Create each focused header with namespaced ESP-IDF implementations
3. Create `Platform.h` that includes all headers
4. **Convert `compat/ArduinoCompat.h` to bridge**: just `#include "platform/Platform.h"`
5. All existing code continues to work via bridge

**Files to create:**
- [ ] `platform/Time.h`
- [ ] `platform/Gpio.h`
- [ ] `platform/Adc.h`
- [ ] `platform/Pwm.h`
- [ ] `platform/Memory.h`
- [ ] `platform/Serial.h`
- [ ] `platform/Math.h`
- [ ] `platform/Spi.h` (refactor from SPICompat.h with SpiBus singleton)
- [ ] `platform/Platform.h`

**SPI Bus Lifecycle (important):**
- Current SPICompat.h calls `spi_bus_initialize`/`spi_bus_free` in `begin`/`end`
- Problem: Multiple SPIClass instances on same host would conflict
- Solution: `SpiBus` singleton per host manages bus lifetime
- Multiple `SPIClass` instances share the bus via `SpiBus::getInstance(host)`

### Phase 2: Gradual Include Updates (Medium Risk)
1. Update includes **gradually** (not one huge sweep)
2. Each file can switch from `compat/ArduinoCompat.h` to specific `platform/*.h`
3. Bridge header ensures nothing breaks during transition
4. Build + smoke test after each batch

**Batches (by subsystem):**
1. Hardware drivers (MultiIMU, LSM6DSV16X, AudioGenerator, BatteryMonitor)
2. Feedback system (DeadZone, HomePositionManager, Metronome)
3. Streaming (DataGateway, DataTracker)
4. Commands (all CMD/*.cpp files)
5. System (Logger, PowerManager, DeviceContext)
6. Main application

### Phase 3: String Migration (Higher Risk, Separate Effort)
1. Add `using String = std::string;` typedef as temporary bridge
2. Replace `String` with `std::string` in function signatures slice by slice
3. Add small helper functions to `StringHelper` as needed (trim, toLower, split)
4. Remove typedef and `String` class when done

**Migration slices:**
1. Config classes (ExerciseConfig, AudioConfig, etc.) - foundational
2. Command interface (ICommand, BaseCommand) - defines API
3. Command implementations - follows interface
4. Services (BleService, DataGateway, MetadataService)
5. Main application code

### Phase 4: Cleanup
1. Delete bridge `compat/ArduinoCompat.h` (all includes updated)
2. Delete `compat/ArduinoCompat.cpp`
3. Keep `compat/StringCompat.h` with only `StringHelper` namespace
4. Delete `compat/SPICompat.h` (replaced by platform/Spi.h)
5. Remove legacy aliases from platform headers (optional, can keep for convenience)

## Code Dropped (Unused)

- `_BV`, `bit`, `bitRead`, `bitSet`, `bitClear`, `bitWrite` macros
- `lowByte`, `highByte` macros
- `EULER` constant
- `HALF_PI`, `TWO_PI` constants (verify unused)
- `map`/`mapValue` function
- Arduino `String` class (replace with `std::string`)

## Testing Strategy

1. Build after each header creation
2. Build after each include update batch
3. Run on hardware to verify timing-critical code (millis, SPI)
4. Test BLE communication
5. Test audio/haptic feedback
6. Full integration test

## Portability Notes

When porting to another platform, implement each `platform/*.h`:

| Header | ESP-IDF | STM32 HAL | Zephyr | Arduino |
|--------|---------|-----------|--------|---------|
| Time.h | esp_timer, vTaskDelay | HAL_GetTick, HAL_Delay | k_uptime_get, k_sleep | millis, delay |
| Gpio.h | gpio_* | HAL_GPIO_* | gpio_pin_* | pinMode, digital* |
| Spi.h | spi_device_* | HAL_SPI_* | spi_* | SPI class |
| Adc.h | adc_oneshot_* | HAL_ADC_* | adc_* | analogRead |
| Pwm.h | ledc_* | HAL_TIM_PWM_* | pwm_* | analogWrite |
| Memory.h | heap_caps_* | malloc | k_malloc | malloc |
| Serial.h | usb_serial_jtag_* | HAL_UART_* | uart_* | Serial |

## Success Criteria

- [ ] All functionality preserved
- [ ] Build succeeds with no warnings
- [ ] No Arduino-specific types in public APIs (`String` → `std::string`)
- [ ] Each platform header is <100 lines
- [ ] Easy to understand which header provides what
- [ ] Porting guide is clear (this document)
