#ifndef BATTERY_MONITOR_H
#define BATTERY_MONITOR_H

#include "../compat/ArduinoCompat.h"
#include "../system/PinConfig.h"
#include "../system/Logger.h"

/**
 * BatteryMonitor - ADC-based battery voltage and percentage monitoring
 *
 * This class monitors battery voltage through an ADC pin connected to a
 * voltage divider circuit (2:1 ratio using two 470k resistors).
 *
 * Hardware Configuration:
 * - ADC Pin: GPIO41 (PIN_BATT_MEASURE)
 * - Voltage Divider: 470k + 470k resistors (2:1 ratio)
 * - Battery Range: 3.0V (empty) to 4.2V (full)
 * - ADC Range: 1.5V to 2.1V (after divider)
 *
 * Voltage Conversion:
 * - ESP32-S3 ADC: 12-bit (0-4095), 3.3V reference
 * - Formula: voltage = (adc / 4095.0) * 3.3 * 2.0
 * - Full charge (4.2V): ~2600 ADC reading
 * - Empty (3.0V): ~1860 ADC reading
 *
 * Features:
 * - Raw ADC value reading
 * - Voltage calculation with divider compensation
 * - Percentage mapping (3.0V-4.2V → 0-100%)
 * - Low battery detection with configurable threshold
 */
class BatteryMonitor {
public:
    /**
     * Constructor
     */
    BatteryMonitor();

    /**
     * Initialize the battery monitor
     * Configures ADC pin for reading
     */
    void begin();

    
    /**
     * Read battery percentage
     * Maps voltage range (3.0V-4.2V) to percentage (0-100%)
     * @return Battery percentage (0-100%)
     */
    float readPercentage();

    /**
     * Read battery voltage directly
     * @return Battery voltage in volts
     */
    float readVoltage();

    /**
     * Static method to check battery voltage at startup (before full init)
     * Can be called before begin() - configures ADC internally
     * @return Battery voltage in volts
     */
    static float checkStartupVoltage();

    /**
     * Minimum voltage required for startup (prevents boot loops)
     */
    static constexpr float STARTUP_VOLTAGE_THRESHOLD = 3.3f;

private:
    // Hardware configuration constants
    static constexpr uint8_t ADC_PIN = PIN_BATT_MEASURE;
    static constexpr float ADC_MAX = 4095.0f;
    static constexpr float ADC_VREF = 3.3f;
    static constexpr float VOLTAGE_DIVIDER = 2.0f;  // 2:1 divider ratio

    // Battery voltage range
    static constexpr float BATTERY_MIN = 3.0f;  // Empty battery
    static constexpr float BATTERY_MAX = 4.2f;  // Full charge

    // State
    bool _initialized;

    // Logger reference
    Logger& _logger = Logger::getInstance();

    /**
     * Map voltage to percentage (0-100%)
     * @param voltage Battery voltage in volts
     * @return Percentage (0-100%)
     */
    float mapVoltageToPercentage(float voltage);
};

#endif // BATTERY_MONITOR_H