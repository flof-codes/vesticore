/**
 * @file ArduinoCompat.cpp
 * @brief Implementation of Arduino compatibility layer for ESP-IDF
 *
 * Defines global state and initialization functions for Arduino-like APIs
 */

#include "ArduinoCompat.h"

#ifndef ARDUINO

namespace ArduinoCompat {
    // ADC1 handle for oneshot reads
    adc_oneshot_unit_handle_t adc1_handle = nullptr;
    bool adc1_initialized = false;
    adc_atten_t pin_attenuation[10] = {ADC_ATTEN_DB_12};  // Default to full range

    void init_adc1() {
        if (adc1_initialized) return;

        adc_oneshot_unit_init_cfg_t init_config = {
            .unit_id = ADC_UNIT_1,
            .clk_src = ADC_RTC_CLK_SRC_DEFAULT,
            .ulp_mode = ADC_ULP_MODE_DISABLE,
        };

        esp_err_t ret = adc_oneshot_new_unit(&init_config, &adc1_handle);
        if (ret == ESP_OK) {
            adc1_initialized = true;
        }
    }

    // LEDC channel configurations
    LedcChannelConfig ledc_channels[LEDC_CHANNEL_MAX] = {};
}

// Global Serial instance (USB Serial JTAG)
SerialClass Serial;

#endif // !ARDUINO
