/**
 * @file ArduinoCompat.h
 * @brief Arduino compatibility layer for ESP-IDF migration
 *
 * Provides Arduino-like APIs implemented using native ESP-IDF functions.
 * This allows incremental migration from Arduino framework to pure ESP-IDF.
 *
 * Usage:
 * - During transition: Include after Arduino.h (guards prevent redefinition)
 * - After migration: Include instead of Arduino.h
 */

#ifndef ARDUINO_COMPAT_H
#define ARDUINO_COMPAT_H

#include <stdint.h>
#include <stddef.h>

// When Arduino framework is used, include Arduino.h for all functionality
#ifdef ARDUINO
#include <Arduino.h>
#endif

// ============================================================================
// TIMING FUNCTIONS
// ============================================================================
// Only define if not already provided by Arduino
#ifndef ARDUINO

#include <esp_timer.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <esp_rom_sys.h>

/**
 * @brief Get milliseconds since boot
 * @return Milliseconds since system start
 */
inline uint32_t millis() {
    return (uint32_t)(esp_timer_get_time() / 1000ULL);
}

/**
 * @brief Get microseconds since boot
 * @return Microseconds since system start
 */
inline uint64_t micros() {
    return esp_timer_get_time();
}

/**
 * @brief Delay for specified milliseconds (yields to scheduler)
 * @param ms Milliseconds to delay
 */
inline void delay(uint32_t ms) {
    if (ms > 0) {
        vTaskDelay(pdMS_TO_TICKS(ms));
    }
}

/**
 * @brief Delay for specified microseconds (busy wait)
 * @param us Microseconds to delay
 */
inline void delayMicroseconds(uint32_t us) {
    esp_rom_delay_us(us);
}

#endif // !ARDUINO

// ============================================================================
// MATH CONSTANTS AND FUNCTIONS
// ============================================================================

#ifndef PI
#define PI 3.14159265358979323846
#endif

#ifndef TWO_PI
#define TWO_PI 6.28318530717958647692
#endif

#ifndef HALF_PI
#define HALF_PI 1.5707963267948966
#endif

#ifndef DEG_TO_RAD
#define DEG_TO_RAD 0.017453292519943295
#endif

#ifndef RAD_TO_DEG
#define RAD_TO_DEG 57.29577951308232
#endif

#ifndef EULER
#define EULER 2.718281828459045
#endif

// constrain is provided as a macro by Arduino.h
// Only define if not already available
#ifndef constrain
/**
 * @brief Constrain a value between bounds
 * @param x Value to constrain
 * @param low Lower bound
 * @param high Upper bound
 * @return Constrained value
 */
#define constrain(x, low, high) ((x) < (low) ? (low) : ((x) > (high) ? (high) : (x)))
#endif

// min/max as template functions (Arduino style)
#ifndef ARDUINO
template<typename T>
inline T min(T a, T b) { return (a < b) ? a : b; }

template<typename T>
inline T max(T a, T b) { return (a > b) ? a : b; }

// abs for integral types
template<typename T>
inline T abs(T x) { return (x < 0) ? -x : x; }
#endif

// map is provided as a function by Arduino.h
// Only define if not already available
#ifndef ARDUINO
/**
 * @brief Map a value from one range to another
 * @param x Value to map
 * @param in_min Input range minimum
 * @param in_max Input range maximum
 * @param out_min Output range minimum
 * @param out_max Output range maximum
 * @return Mapped value
 */
template<typename T>
inline T mapValue(T x, T in_min, T in_max, T out_min, T out_max) {
    return (x - in_min) * (out_max - out_min) / (in_max - in_min) + out_min;
}
// Provide map as alias when not using Arduino
#define map mapValue
#endif

// ============================================================================
// GPIO FUNCTIONS
// ============================================================================
#ifndef ARDUINO

#include "driver/gpio.h"

// Pin mode constants
#define INPUT         GPIO_MODE_INPUT
#define OUTPUT        GPIO_MODE_OUTPUT
#define INPUT_PULLUP  0xFF  // Special marker for input with pull-up
#define INPUT_PULLDOWN 0xFE // Special marker for input with pull-down

// Logic level constants
#ifndef LOW
#define LOW  0
#endif
#ifndef HIGH
#define HIGH 1
#endif

/**
 * @brief Configure a GPIO pin mode
 * @param pin GPIO pin number
 * @param mode Pin mode (INPUT, OUTPUT, INPUT_PULLUP, INPUT_PULLDOWN)
 */
inline void pinMode(int pin, int mode) {
    gpio_config_t cfg = {};
    cfg.pin_bit_mask = (1ULL << pin);
    cfg.intr_type = GPIO_INTR_DISABLE;
    cfg.pull_down_en = GPIO_PULLDOWN_DISABLE;
    cfg.pull_up_en = GPIO_PULLUP_DISABLE;

    if (mode == INPUT_PULLUP) {
        cfg.mode = GPIO_MODE_INPUT;
        cfg.pull_up_en = GPIO_PULLUP_ENABLE;
    } else if (mode == INPUT_PULLDOWN) {
        cfg.mode = GPIO_MODE_INPUT;
        cfg.pull_down_en = GPIO_PULLDOWN_ENABLE;
    } else {
        cfg.mode = (gpio_mode_t)mode;
    }

    gpio_config(&cfg);
}

/**
 * @brief Write a digital value to a GPIO pin
 * @param pin GPIO pin number
 * @param value Logic level (LOW or HIGH)
 */
inline void digitalWrite(int pin, int value) {
    gpio_set_level((gpio_num_t)pin, value);
}

/**
 * @brief Read a digital value from a GPIO pin
 * @param pin GPIO pin number
 * @return Logic level (0 or 1)
 */
inline int digitalRead(int pin) {
    return gpio_get_level((gpio_num_t)pin);
}

#endif // !ARDUINO

// ============================================================================
// ADC FUNCTIONS
// ============================================================================

#ifndef ARDUINO
#include "esp_adc/adc_oneshot.h"
#include "soc/adc_channel.h"

// ADC attenuation constants (Arduino names)
#define ADC_0db    ADC_ATTEN_DB_0
#define ADC_2_5db  ADC_ATTEN_DB_2_5
#define ADC_6db    ADC_ATTEN_DB_6
#define ADC_11db   ADC_ATTEN_DB_12  // Note: ESP-IDF 5.x uses ADC_ATTEN_DB_12 for full range

// Global ADC handle and configuration (singleton pattern)
// Declared extern here, defined in a cpp file
namespace ArduinoCompat {
    extern adc_oneshot_unit_handle_t adc1_handle;
    extern bool adc1_initialized;
    extern adc_atten_t pin_attenuation[10];  // Track attenuation per channel

    // Convert GPIO pin to ADC1 channel (for ESP32-S3)
    inline adc_channel_t gpio_to_adc1_channel(int pin) {
        switch (pin) {
            case 1: return ADC_CHANNEL_0;
            case 2: return ADC_CHANNEL_1;
            case 3: return ADC_CHANNEL_2;
            case 4: return ADC_CHANNEL_3;
            case 5: return ADC_CHANNEL_4;
            case 6: return ADC_CHANNEL_5;
            case 7: return ADC_CHANNEL_6;
            case 8: return ADC_CHANNEL_7;
            case 9: return ADC_CHANNEL_8;
            case 10: return ADC_CHANNEL_9;
            default: return ADC_CHANNEL_0;
        }
    }

    void init_adc1();
}

/**
 * @brief Set ADC attenuation for a pin
 * @param pin GPIO pin number
 * @param attenuation ADC attenuation (ADC_0db, ADC_2_5db, ADC_6db, ADC_11db)
 */
inline void analogSetPinAttenuation(int pin, int attenuation) {
    if (!ArduinoCompat::adc1_initialized) {
        ArduinoCompat::init_adc1();
    }

    adc_channel_t channel = ArduinoCompat::gpio_to_adc1_channel(pin);
    ArduinoCompat::pin_attenuation[(int)channel] = (adc_atten_t)attenuation;

    adc_oneshot_chan_cfg_t config = {
        .atten = (adc_atten_t)attenuation,
        .bitwidth = ADC_BITWIDTH_12,
    };
    adc_oneshot_config_channel(ArduinoCompat::adc1_handle, channel, &config);
}

/**
 * @brief Read analog value from a pin
 * @param pin GPIO pin number
 * @return ADC value (0-4095 for 12-bit resolution)
 */
inline int analogRead(int pin) {
    if (!ArduinoCompat::adc1_initialized) {
        ArduinoCompat::init_adc1();
        // Configure with default attenuation (11db for full range)
        analogSetPinAttenuation(pin, ADC_11db);
    }

    adc_channel_t channel = ArduinoCompat::gpio_to_adc1_channel(pin);
    int value = 0;
    adc_oneshot_read(ArduinoCompat::adc1_handle, channel, &value);
    return value;
}

#endif // !ARDUINO

// ============================================================================
// LEDC / PWM FUNCTIONS
// ============================================================================

#ifndef ARDUINO
#include "driver/ledc.h"

namespace ArduinoCompat {
    // Track LEDC channel configurations
    struct LedcChannelConfig {
        bool configured;
        uint32_t freq;
        uint8_t resolution;
        int pin;
    };
    extern LedcChannelConfig ledc_channels[LEDC_CHANNEL_MAX];
}

/**
 * @brief Configure LEDC timer and channel
 * @param channel LEDC channel (0-7)
 * @param freq PWM frequency in Hz
 * @param resolution_bits PWM resolution (1-14 bits)
 * @return Actual frequency achieved
 */
inline double ledcSetup(uint8_t channel, double freq, uint8_t resolution_bits) {
    if (channel >= LEDC_CHANNEL_MAX) return 0;

    // Use low-speed mode for compatibility
    ledc_timer_t timer = (ledc_timer_t)(channel / 2);  // 2 channels per timer

    ledc_timer_config_t timer_conf = {
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .duty_resolution = (ledc_timer_bit_t)resolution_bits,
        .timer_num = timer,
        .freq_hz = (uint32_t)freq,
        .clk_cfg = LEDC_AUTO_CLK,
        .deconfigure = false,
    };

    if (ledc_timer_config(&timer_conf) != ESP_OK) {
        return 0;
    }

    // Store configuration
    ArduinoCompat::ledc_channels[channel].configured = true;
    ArduinoCompat::ledc_channels[channel].freq = (uint32_t)freq;
    ArduinoCompat::ledc_channels[channel].resolution = resolution_bits;

    return freq;
}

/**
 * @brief Attach a pin to a LEDC channel
 * @param pin GPIO pin number
 * @param channel LEDC channel (0-7)
 */
inline void ledcAttachPin(int pin, uint8_t channel) {
    if (channel >= LEDC_CHANNEL_MAX) return;
    if (!ArduinoCompat::ledc_channels[channel].configured) return;

    ledc_timer_t timer = (ledc_timer_t)(channel / 2);

    ledc_channel_config_t channel_conf = {
        .gpio_num = pin,
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .channel = (ledc_channel_t)channel,
        .intr_type = LEDC_INTR_DISABLE,
        .timer_sel = timer,
        .duty = 0,
        .hpoint = 0,
        .flags = { .output_invert = 0 },
    };

    ledc_channel_config(&channel_conf);
    ArduinoCompat::ledc_channels[channel].pin = pin;
}

/**
 * @brief Set PWM duty cycle
 * @param channel LEDC channel (0-7)
 * @param duty Duty cycle value (0 to 2^resolution - 1)
 */
inline void ledcWrite(uint8_t channel, uint32_t duty) {
    if (channel >= LEDC_CHANNEL_MAX) return;
    ledc_set_duty(LEDC_LOW_SPEED_MODE, (ledc_channel_t)channel, duty);
    ledc_update_duty(LEDC_LOW_SPEED_MODE, (ledc_channel_t)channel);
}

/**
 * @brief Detach a pin from LEDC
 * @param pin GPIO pin number
 */
inline void ledcDetachPin(int pin) {
    // Find channel by pin and reset
    for (int i = 0; i < LEDC_CHANNEL_MAX; i++) {
        if (ArduinoCompat::ledc_channels[i].pin == pin) {
            ledc_stop(LEDC_LOW_SPEED_MODE, (ledc_channel_t)i, 0);
            ArduinoCompat::ledc_channels[i].configured = false;
            break;
        }
    }
}

#endif // !ARDUINO

// ============================================================================
// PSRAM / HEAP FUNCTIONS
// ============================================================================

#include "esp_heap_caps.h"
#include "esp_system.h"
#include "esp_chip_info.h"

// Only define ps_malloc if not already available
#ifndef ps_malloc
/**
 * @brief Allocate memory from PSRAM
 * @param size Bytes to allocate
 * @return Pointer to allocated memory, or NULL if failed
 */
inline void* ps_malloc(size_t size) {
    return heap_caps_malloc(size, MALLOC_CAP_SPIRAM);
}
#endif

// Only define ps_calloc if not already available
#ifndef ps_calloc
/**
 * @brief Allocate zeroed memory from PSRAM
 * @param count Number of elements
 * @param size Size of each element
 * @return Pointer to allocated memory, or NULL if failed
 */
inline void* ps_calloc(size_t count, size_t size) {
    return heap_caps_calloc(count, size, MALLOC_CAP_SPIRAM);
}
#endif

// Only define ps_realloc if not already available
#ifndef ps_realloc
/**
 * @brief Reallocate PSRAM memory
 * @param ptr Pointer to existing allocation (or NULL)
 * @param size New size in bytes
 * @return Pointer to reallocated memory, or NULL if failed
 */
inline void* ps_realloc(void* ptr, size_t size) {
    return heap_caps_realloc(ptr, size, MALLOC_CAP_SPIRAM);
}
#endif

/**
 * @brief ESP class compatibility for heap/PSRAM queries
 *
 * Provides Arduino ESP.getXxx() style functions using ESP-IDF APIs
 */
namespace ESPCompat {
    /**
     * @brief Get free PSRAM size
     * @return Free PSRAM bytes
     */
    inline size_t getFreePsram() {
        return heap_caps_get_free_size(MALLOC_CAP_SPIRAM);
    }

    /**
     * @brief Get total PSRAM size
     * @return Total PSRAM bytes
     */
    inline size_t getPsramSize() {
        return heap_caps_get_total_size(MALLOC_CAP_SPIRAM);
    }

    /**
     * @brief Get free heap size
     * @return Free heap bytes
     */
    inline size_t getFreeHeap() {
        return esp_get_free_heap_size();
    }

    /**
     * @brief Get total heap size
     * @return Total heap bytes
     */
    inline size_t getHeapSize() {
        return heap_caps_get_total_size(MALLOC_CAP_8BIT);
    }

    /**
     * @brief Get minimum free heap since boot
     * @return Minimum free heap bytes
     */
    inline size_t getMinFreeHeap() {
        return esp_get_minimum_free_heap_size();
    }

    /**
     * @brief Get largest free block in heap
     * @return Largest free contiguous block in bytes
     */
    inline size_t getMaxAllocHeap() {
        return heap_caps_get_largest_free_block(MALLOC_CAP_8BIT);
    }

    /**
     * @brief Get chip revision
     * @return Chip revision number
     */
    inline uint8_t getChipRevision() {
        esp_chip_info_t info;
        esp_chip_info(&info);
        return info.revision;
    }

    /**
     * @brief Get chip model name
     * @return Chip model string
     */
    inline const char* getChipModel() {
        esp_chip_info_t info;
        esp_chip_info(&info);
        switch (info.model) {
            case CHIP_ESP32: return "ESP32";
            case CHIP_ESP32S2: return "ESP32-S2";
            case CHIP_ESP32S3: return "ESP32-S3";
            case CHIP_ESP32C3: return "ESP32-C3";
            default: return "Unknown";
        }
    }
}

// Macro aliases for common ESP.getXxx() patterns
// These can be used to replace ESP.getFreeHeap() etc. with minimal changes
#define ESP_getFreePsram()    ESPCompat::getFreePsram()
#define ESP_getPsramSize()    ESPCompat::getPsramSize()
#define ESP_getFreeHeap()     ESPCompat::getFreeHeap()
#define ESP_getHeapSize()     ESPCompat::getHeapSize()
#define ESP_getMinFreeHeap()  ESPCompat::getMinFreeHeap()
#define ESP_getMaxAllocHeap() ESPCompat::getMaxAllocHeap()

// ============================================================================
// STRING COMPATIBILITY (moved to StringCompat.h)
// ============================================================================

#include "StringCompat.h"

// ============================================================================
// BIT MANIPULATION MACROS
// ============================================================================

#ifndef _BV
#define _BV(bit) (1 << (bit))
#endif

#ifndef bit
#define bit(b) (1UL << (b))
#endif

#ifndef bitRead
#define bitRead(value, bit) (((value) >> (bit)) & 0x01)
#endif

#ifndef bitSet
#define bitSet(value, bit) ((value) |= (1UL << (bit)))
#endif

#ifndef bitClear
#define bitClear(value, bit) ((value) &= ~(1UL << (bit)))
#endif

#ifndef bitWrite
#define bitWrite(value, bit, bitvalue) ((bitvalue) ? bitSet(value, bit) : bitClear(value, bit))
#endif

#ifndef lowByte
#define lowByte(w) ((uint8_t)((w) & 0xff))
#endif

#ifndef highByte
#define highByte(w) ((uint8_t)((w) >> 8))
#endif

// ============================================================================
// SERIAL COMPATIBILITY (must come after String class)
// ============================================================================

#ifndef ARDUINO
#include "driver/usb_serial_jtag.h"

/**
 * @brief Arduino Serial compatibility class using USB Serial JTAG
 */
class SerialClass {
private:
    bool _initialized = false;
    static constexpr size_t RX_BUF_SIZE = 256;
    static constexpr size_t TX_BUF_SIZE = 256;
    uint8_t _peekBuffer = 0;
    bool _peekBufferValid = false;

public:
    void begin(unsigned long baud = 115200) {
        if (_initialized) return;

        usb_serial_jtag_driver_config_t config = {
            .tx_buffer_size = TX_BUF_SIZE,
            .rx_buffer_size = RX_BUF_SIZE,
        };
        usb_serial_jtag_driver_install(&config);
        _initialized = true;
    }

    void end() {
        if (!_initialized) return;
        usb_serial_jtag_driver_uninstall();
        _initialized = false;
    }

    operator bool() const {
        return _initialized;
    }

    int available() {
        if (!_initialized) return 0;
        // Check peek buffer first
        if (_peekBufferValid) return 1;
        // Try to read one byte with zero timeout (non-blocking peek)
        uint8_t c;
        int len = usb_serial_jtag_read_bytes(&c, 1, 0);
        if (len > 0) {
            // Store in peek buffer for later read()
            _peekBuffer = c;
            _peekBufferValid = true;
            return 1;
        }
        return 0;
    }

    int read() {
        if (!_initialized) return -1;
        // Check peek buffer first
        if (_peekBufferValid) {
            _peekBufferValid = false;
            return _peekBuffer;
        }
        uint8_t c;
        int len = usb_serial_jtag_read_bytes(&c, 1, 0);
        return (len > 0) ? c : -1;
    }

    String readStringUntil(char terminator) {
        String result;
        if (!_initialized) return result;

        // Check peek buffer first
        if (_peekBufferValid) {
            _peekBufferValid = false;
            if (_peekBuffer == terminator) return result;
            result += (char)_peekBuffer;
        }

        while (true) {
            uint8_t c;
            int len = usb_serial_jtag_read_bytes(&c, 1, pdMS_TO_TICKS(100));
            if (len <= 0) break;
            if (c == terminator) break;
            result += (char)c;
        }
        return result;
    }

    size_t write(uint8_t c) {
        if (!_initialized) return 0;
        // Non-blocking write to avoid stalling high-frequency tasks
        return usb_serial_jtag_write_bytes(&c, 1, 0);
    }

    size_t write(const uint8_t* buf, size_t size) {
        if (!_initialized || size == 0) return 0;
        // Non-blocking write to avoid stalling high-frequency tasks
        return usb_serial_jtag_write_bytes(buf, size, 0);
    }

    size_t print(const char* str) {
        if (!str) return 0;
        size_t len = 0;
        while (str[len]) len++;
        return write((const uint8_t*)str, len);
    }

    size_t print(const String& str) {
        return print(str.c_str());
    }

    size_t println(const char* str = "") {
        size_t n = print(str);
        n += print("\r\n");
        return n;
    }

    size_t println(const String& str) {
        return println(str.c_str());
    }

    size_t printf(const char* format, ...) {
        char buf[256];
        va_list args;
        va_start(args, format);
        int len = vsnprintf(buf, sizeof(buf), format, args);
        va_end(args);
        if (len > 0) {
            return write((const uint8_t*)buf, len);
        }
        return 0;
    }

    void flush() {
        // USB Serial JTAG doesn't need explicit flush
    }
};

// Global Serial instance
extern SerialClass Serial;

#endif // !ARDUINO

#endif // ARDUINO_COMPAT_H
