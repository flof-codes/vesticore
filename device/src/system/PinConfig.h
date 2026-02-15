#ifndef PIN_CONFIG_H
#define PIN_CONFIG_H

#include "../compat/ArduinoCompat.h"

// ============================================================================
// HARDWARE VERSION 0.1.1 - Seed Studio ESP32S3 Plus
// ============================================================================
// Note: Previous hardware versions (0.0.1, 0.1.0) available in git history
//
// Changes from 0.1.0 to 0.1.1:
// - GPIO4: TACTILE_RIGHT -> BATT_MEASURE (GPIO4 is ADC1_CH3, supports analog input)
// - GPIO5: IMU_LEFT_CS -> DEEP_SLEEP_PIN (GPIO5 supports RTC_GPIO for wake-up)
// - GPIO41: BATT_MEASURE -> IMU_LEFT_CS
// - GPIO43: DEEP_SLEEP_PIN -> TACTILE_RIGHT

// IMU Pin Definitions
// Note: Pin naming follows physical orientation (LEFT/RIGHT from user perspective)
#define PIN_IMU_LEFT_CS            41
#define PIN_IMU_LEFT_MOSI          6
#define PIN_IMU_LEFT_MISO          10
#define PIN_IMU_LEFT_SCLK          42

#define PIN_IMU_RIGHT_CS           1
#define PIN_IMU_RIGHT_MOSI         2
#define PIN_IMU_RIGHT_MISO         38
#define PIN_IMU_RIGHT_SCLK         39

#define PIN_IMU_SYNC               3

// Audio Pin Definitions (Dual Channel I2S - Both channels receive same signal)
#define PIN_AUDIO_LEFT_DIN         7
#define PIN_AUDIO_LEFT_BCLK        11
#define PIN_AUDIO_LEFT_LRCLK       44

#define PIN_AUDIO_RIGHT_DIN        13
#define PIN_AUDIO_RIGHT_BCLK       8
#define PIN_AUDIO_RIGHT_LRCLK      12

#define PIN_AUDIO_SD               9   // Shutdown/Enable pin for amplifiers

// Tactile Feedback Pin Definitions
#define PIN_TACTILE_LEFT           40
#define PIN_TACTILE_RIGHT          43

// System Pin Definitions
#define PIN_DEEP_SLEEP             5
#define PIN_BATT_MEASURE           4
#define PIN_STATUS_LED             21
#define STATUS_LED_ACTIVE_LOW      true   // Active-low: LOW=ON, HIGH=OFF

// ============================================================================
// HELPER MACROS
// ============================================================================

// LED control macros that handle active-low logic
#define LED_ON()   digitalWrite(PIN_STATUS_LED, LOW)
#define LED_OFF()  digitalWrite(PIN_STATUS_LED, HIGH)

#endif // PIN_CONFIG_H
