#include "BatteryMonitor.h"

// Number of samples to average for stable readings
static constexpr uint8_t NUM_SAMPLES = 16;
// Delay between samples in microseconds (let sampling cap settle)
static constexpr uint8_t SAMPLE_DELAY_US = 10;
// Calibration factor to compensate for high-impedance divider droop
// Tuned to recent measurement: 3.75V reported as 82% (should be ~62.5%),
// meaning the ADC reading is ~7% low → use 1.07x correction
static constexpr float CALIBRATION_FACTOR = 1.07f;

BatteryMonitor::BatteryMonitor()
    : _initialized(false)
{
}

void BatteryMonitor::begin() {
    // Configure ADC pin for analog reading
    pinMode(ADC_PIN, INPUT);

    // Set ADC attenuation for full 0-3.3V range
    analogSetPinAttenuation(ADC_PIN, ADC_11db);

    _logger.log(Logger::LogLevel::INFO, "BatteryMonitor initialized");
    _initialized = true;
}

float BatteryMonitor::readPercentage() {
    if (!_initialized) {
        _logger.log(Logger::LogLevel::WARNING, "BatteryMonitor not initialized");
        return 0.0f;
    }

    // Take multiple samples and average for stability
    uint32_t adcSum = 0;
    for (uint8_t i = 0; i < NUM_SAMPLES; i++) {
        adcSum += analogRead(ADC_PIN);
        delayMicroseconds(SAMPLE_DELAY_US);
    }
    float adcAverage = static_cast<float>(adcSum) / NUM_SAMPLES;

    // Convert to voltage using formula:
    // voltage = (adc / ADC_MAX) * ADC_VREF * VOLTAGE_DIVIDER * CALIBRATION_FACTOR
    float voltage = (adcAverage / ADC_MAX) * ADC_VREF * VOLTAGE_DIVIDER * CALIBRATION_FACTOR;

    return mapVoltageToPercentage(voltage);
}

float BatteryMonitor::readVoltage() {
    if (!_initialized) {
        _logger.log(Logger::LogLevel::WARNING, "BatteryMonitor not initialized");
        return 0.0f;
    }

    // Take multiple samples and average for stability
    uint32_t adcSum = 0;
    for (uint8_t i = 0; i < NUM_SAMPLES; i++) {
        adcSum += analogRead(ADC_PIN);
        delayMicroseconds(SAMPLE_DELAY_US);
    }
    float adcAverage = static_cast<float>(adcSum) / NUM_SAMPLES;

    // Convert to voltage
    return (adcAverage / ADC_MAX) * ADC_VREF * VOLTAGE_DIVIDER * CALIBRATION_FACTOR;
}

float BatteryMonitor::checkStartupVoltage() {
    // Configure ADC pin (can be called before begin())
    pinMode(PIN_BATT_MEASURE, INPUT);
    analogSetPinAttenuation(PIN_BATT_MEASURE, ADC_11db);

    // Take multiple samples for stability
    uint32_t adcSum = 0;
    for (uint8_t i = 0; i < NUM_SAMPLES; i++) {
        adcSum += analogRead(PIN_BATT_MEASURE);
        delayMicroseconds(SAMPLE_DELAY_US);
    }
    float adcAverage = static_cast<float>(adcSum) / NUM_SAMPLES;

    // Convert to voltage using same formula as readVoltage()
    return (adcAverage / ADC_MAX) * ADC_VREF * VOLTAGE_DIVIDER * CALIBRATION_FACTOR;
}

float BatteryMonitor::mapVoltageToPercentage(float voltage) {
    // Clamp voltage to valid range
    if (voltage >= BATTERY_MAX) {
        return 100.0f;
    }
    if (voltage <= BATTERY_MIN) {
        return 0.0f;
    }

    // Linear mapping from 3.0V-4.2V to 0-100%
    float percentage = ((voltage - BATTERY_MIN) / (BATTERY_MAX - BATTERY_MIN)) * 100.0f;

    return percentage;
}
