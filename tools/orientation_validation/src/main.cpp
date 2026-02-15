/**
 * BNO086 Reference Device for VestiCore Orientation Validation
 *
 * Outputs Game Rotation Vector via serial for comparison
 * with VestiCore's dual-IMU complementary filter.
 *
 * Using SPI mode (PS0 and PS1 jumpers soldered)
 *
 * Output format: B,pitch,roll,yaw\n (degrees, 2 decimal places)
 *
 * Wiring (SPI):
 *   BNO086 VCC  -> 3.3V
 *   BNO086 GND  -> GND
 *   BNO086 SCK  -> GPIO 9
 *   BNO086 MOSI -> GPIO 7 (DI on BNO086)
 *   BNO086 MISO -> GPIO 8 (DO on BNO086)
 *   BNO086 CS   -> GPIO 44
 *   BNO086 INT  -> GPIO 5  (REQUIRED for SPI!)
 *   BNO086 RST  -> GPIO 4
 */

#include <Arduino.h>
#include <SPI.h>
#include <SparkFun_BNO08x_Arduino_Library.h>

// === Pin Definitions (SPI) ===
constexpr int PIN_SCK  = 9;
constexpr int PIN_MOSI = 7;
constexpr int PIN_MISO = 8;
constexpr int PIN_CS   = 44;
constexpr int PIN_INT  = 5;   // INT is REQUIRED for SPI mode
constexpr int PIN_RST  = 4;

// === Configuration ===
constexpr uint32_t SERIAL_BAUD = 921600;
constexpr uint32_t SPI_SPEED = 3000000;  // 3 MHz (BNO086 supports up to 3 MHz)
constexpr uint16_t REPORT_INTERVAL_MS = 1;      // 1ms = 1000Hz request, hardware clamps to 400Hz max

// === BNO086 Instance ===
BNO08x myIMU;

// === Statistics ===
uint32_t sampleCount = 0;
uint32_t lastStatsTime = 0;
uint32_t resetCount = 0;
constexpr uint32_t STATS_INTERVAL_MS = 5000;

void quaternionToEuler(float qr, float qi, float qj, float qk,
                       float& pitch, float& roll, float& yaw) {
    float sinr_cosp = 2.0f * (qr * qi + qj * qk);
    float cosr_cosp = 1.0f - 2.0f * (qi * qi + qj * qj);
    roll = atan2f(sinr_cosp, cosr_cosp);

    float sinp = 2.0f * (qr * qj - qk * qi);
    if (fabsf(sinp) >= 1.0f) {
        pitch = copysignf(M_PI / 2.0f, sinp);
    } else {
        pitch = asinf(sinp);
    }

    float siny_cosp = 2.0f * (qr * qk + qi * qj);
    float cosy_cosp = 1.0f - 2.0f * (qj * qj + qk * qk);
    yaw = atan2f(siny_cosp, cosy_cosp);

    pitch *= (180.0f / M_PI);
    roll *= (180.0f / M_PI);
    yaw *= (180.0f / M_PI);
}

void printStats() {
    uint32_t now = millis();
    if (now - lastStatsTime >= STATS_INTERVAL_MS) {
        float rate = (float)sampleCount * 1000.0f / (float)STATS_INTERVAL_MS;
        Serial.printf("# Stats: %.1f Hz (%lu samples, %lu resets)\n",
                      rate, sampleCount, resetCount);
        sampleCount = 0;
        lastStatsTime = now;
    }
}

bool setReports() {
    delay(50);  // Give BNO086 time to stabilize
    for (int attempt = 0; attempt < 3; attempt++) {
        if (myIMU.enableGameRotationVector(REPORT_INTERVAL_MS)) {
            return true;
        }
        Serial.printf("# Report enable attempt %d failed, retrying...\n", attempt + 1);
        delay(100);
    }
    return false;
}

void setup() {
    Serial.begin(SERIAL_BAUD);

    pinMode(LED_BUILTIN, OUTPUT);
    uint32_t startWait = millis();
    while (!Serial && (millis() - startWait < 5000)) {
        digitalWrite(LED_BUILTIN, (millis() / 250) % 2);
        delay(10);
    }
    digitalWrite(LED_BUILTIN, HIGH);

    Serial.println();
    Serial.println("################################");
    Serial.println("# BNO086 Reference Device (SPI)");
    Serial.println("################################");
    Serial.printf("# SCK=%d, MOSI=%d, MISO=%d\n", PIN_SCK, PIN_MOSI, PIN_MISO);
    Serial.printf("# CS=%d, INT=%d, RST=%d\n", PIN_CS, PIN_INT, PIN_RST);
    Serial.printf("# SPI speed: %lu Hz\n", SPI_SPEED);

    // Initialize SPI
    Serial.println("# Initializing SPI...");
    SPI.begin(PIN_SCK, PIN_MISO, PIN_MOSI, -1);

    delay(100);

    // Connect to BNO086
    Serial.println("# Connecting to BNO086 via SPI...");
    if (!myIMU.beginSPI(PIN_CS, PIN_INT, PIN_RST, SPI_SPEED)) {
        Serial.println("# ERROR: BNO086 not detected via SPI");
        Serial.println("#");
        Serial.println("# Checklist:");
        Serial.println("#   1. PS0 and PS1 jumpers soldered? (required for SPI)");
        Serial.println("#   2. INT pin connected to GPIO 5?");
        Serial.println("#   3. All SPI wires connected?");
        Serial.println("#");
        Serial.println("# Current wiring expected:");
        Serial.printf("#   SCK  -> GPIO %d\n", PIN_SCK);
        Serial.printf("#   MOSI -> GPIO %d (DI on BNO086)\n", PIN_MOSI);
        Serial.printf("#   MISO -> GPIO %d (DO on BNO086)\n", PIN_MISO);
        Serial.printf("#   CS   -> GPIO %d\n", PIN_CS);
        Serial.printf("#   INT  -> GPIO %d\n", PIN_INT);
        Serial.printf("#   RST  -> GPIO %d\n", PIN_RST);
        while (1) {
            digitalWrite(LED_BUILTIN, (millis() / 100) % 2);
            delay(100);
        }
    }

    Serial.println("# BNO086 connected via SPI!");

    // Allow BNO086 to fully initialize
    delay(500);

    // Perform soft reset and wait
    myIMU.softReset();
    delay(300);

    if (!setReports()) {
        Serial.println("# WARNING: Failed to enable reports");
    } else {
        Serial.printf("# Game Rotation Vector enabled at %lu Hz (requested)\n", 1000UL / REPORT_INTERVAL_MS);
    }

    Serial.println("# Output format: B,pitch,roll,yaw (degrees)");
    Serial.println("# Starting data stream...");

    lastStatsTime = millis();
}

void loop() {
    if (myIMU.wasReset()) {
        resetCount++;
        Serial.printf("# Device reset detected (#%lu), re-enabling reports...\n", resetCount);
        delay(100);  // Wait before re-enabling
        if (!setReports()) {
            Serial.println("# Failed to re-enable reports after reset");
        }
    }

    if (myIMU.getSensorEvent()) {
        if (myIMU.getSensorEventID() == SENSOR_REPORTID_GAME_ROTATION_VECTOR) {
            float qr = myIMU.getGameQuatReal();
            float qi = myIMU.getGameQuatI();
            float qj = myIMU.getGameQuatJ();
            float qk = myIMU.getGameQuatK();

            float pitch, roll, yaw;
            quaternionToEuler(qr, qi, qj, qk, pitch, roll, yaw);

            Serial.printf("B,%.2f,%.2f,%.2f\n", pitch, roll, yaw);
            sampleCount++;
        }
    }

    printStats();
}
