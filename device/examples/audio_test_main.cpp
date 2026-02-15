#include "compat/ArduinoCompat.h"
#include "system/Logger.h"
#include "hardware/AudioGenerator.h"

// --- Global Variables ---
AudioGenerator* audioGenerator = nullptr;
float currentFrequency = 440.0f;  // Start at A4
float currentVolume = 1.0f;       // Start at 100%

// --- Function Prototypes ---
void handleSerialCommands();
void playTestTone();

// --- Setup ---
void setup() {
    // Set up status LED
    pinMode(2, OUTPUT);  // Most ESP32 boards have LED on pin 2

    // Basic serial for debugging
    Serial.begin(921600);
    delay(100);
    Serial.println("\n\n=== AUDIO VOLUME TEST PROGRAM ===");
    Serial.println("Commands:");
    Serial.println("  frequency <Hz>     - Set test tone frequency (20-20000 Hz)");
    Serial.println("  volume <0.0-1.5>   - Set master volume (1.0 = 100%)");
    Serial.println("\nInitializing audio generator...");

    // Initialize logger (serial mode only)
    Logger::getInstance().begin(Logger::OutputMode::SERIAL_ONLY);

    // Initialize audio generator
    audioGenerator = new AudioGenerator();
    if (!audioGenerator->begin()) {
        Serial.println("ERROR: Failed to initialize audio generator!");
        while(1) {
            digitalWrite(2, HIGH);
            delay(200);
            digitalWrite(2, LOW);
            delay(200);
        }
    }

    // Set initial volume
    audioGenerator->setMasterVolume(currentVolume);

    // Disable orientation feedback (we want manual control)
    audioGenerator->applyConfig(nullptr);

    Serial.println("Audio generator initialized successfully!");
    Serial.printf("Starting test tone at %.0f Hz, volume %.2f (%.0f%%)\n",
                  currentFrequency, currentVolume, currentVolume * 100);

    // Start initial test tone
    playTestTone();

    Serial.println("\nReady for commands!");
}

// --- Loop ---
void loop() {
    handleSerialCommands();
    delay(10);  // Small delay to prevent watchdog issues
}

// --- Play Test Tone ---
void playTestTone() {
    // Play tone for effectively infinite duration (1 hour)
    audioGenerator->playTone(currentFrequency, 1.0f, 3600000);
}

// --- Serial Command Handler ---
void handleSerialCommands() {
    if (Serial.available() > 0) {
        String command = Serial.readStringUntil('\n');
        command.trim();

        if (command.length() == 0) return;

        Serial.printf("> %s\n", command.c_str());

        // Find first space
        int spaceIndex = command.indexOf(' ');

        if (spaceIndex == -1) {
            Serial.println("ERROR: Invalid command format");
            Serial.println("Usage: frequency <Hz> or volume <0.0-1.5>");
            return;
        }

        String action = command.substring(0, spaceIndex);
        String value = command.substring(spaceIndex + 1);
        value.trim();

        if (action == "frequency") {
            float freq = value.toFloat();

            if (freq < 20.0f || freq > 20000.0f) {
                Serial.printf("ERROR: Frequency %.1f Hz out of range (20-20000 Hz)\n", freq);
                return;
            }

            currentFrequency = freq;
            playTestTone();
            Serial.printf("✓ Frequency set to %.1f Hz\n", currentFrequency);
        }
        else if (action == "volume") {
            float vol = value.toFloat();

            if (vol < 0.0f || vol > 1.5f) {
                Serial.printf("ERROR: Volume %.2f out of range (0.0-1.5)\n", vol);
                return;
            }

            currentVolume = vol;
            audioGenerator->setMasterVolume(currentVolume);
            Serial.printf("✓ Volume set to %.2f (%.0f%%)\n", currentVolume, currentVolume * 100);
        }
        else {
            Serial.printf("ERROR: Unknown command '%s'\n", action.c_str());
            Serial.println("Available commands: frequency, volume");
        }
    }
}
