#include "JsonExerciseCommand.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

JsonExerciseCommand::JsonExerciseCommand() 
    : BaseCommand("json_exercise"), exerciseCommand(nullptr) {
}

JsonExerciseCommand::~JsonExerciseCommand() {
    if (exerciseCommand) {
        exerciseCommand->stop();
    }
}

bool JsonExerciseCommand::setExerciseFromJSON(const String& jsonStr) {
    lastError = "";

    // Parse JSON
    config = ExerciseConfig::fromJSON(jsonStr);

    // Validate complete configuration (recursively validates all sub-configs)
    if (!config.isValid()) {
        // Generate specific error message
        if (config.segments.empty()) {
            lastError = "Missing required field: segments";
        } else if (!config.home.isValid()) {
            lastError = "Invalid home configuration (check ranges: homing_contribution_norm, baseline_contribution_norm [0-1], ema_tc_ms [5000-1000000])";
        } else if (!config.timing.isValid()) {
            lastError = "Invalid timing configuration (check ranges: imu_sampling_hz [100-3840], orientation_output_hz [10-500], home/deadzone_max_output_hz [1-100], *_change_threshold_deg [0.01-5.0], ble_live_frequency_hz [1-200] and <= imu_sampling_hz)";
        } else {
            // Check individual segments for specific validation errors
            for (size_t i = 0; i < config.segments.size(); i++) {
                const auto& segment = config.segments[i];
                if (!segment.isValid()) {
                    if (segment.max_duration_ms == 0) {
                        lastError = "Invalid max_duration_ms: must be > 0 (segment " + String(i) + ")";
                    } else if (segment.audio_config && !segment.audio_config->isValid()) {
                        lastError = "Invalid audio configuration (segment " + String(i) + ")";
                    } else if (segment.deadzone_config && !segment.deadzone_config->isValid()) {
                        lastError = "Invalid deadzone configuration (segment " + String(i) + ")";
                    } else {
                        lastError = "Invalid segment configuration (segment " + String(i) + ")";
                    }
                    break;
                }
            }
        }
        if (lastError.isEmpty()) {
            lastError = "Invalid configuration";
        }
        return false;
    }

    // Output the parsed/normalized config for debugging
    // Note: Large JSON output may overflow USB Serial JTAG buffer (256 bytes)
    // so we print length first and then chunk the output
    String jsonOutput = config.toJSON();
    Logger& logger = Logger::getInstance();
    logger.printf("Parsed config length: %d bytes\n", jsonOutput.length());

    if (jsonOutput.length() == 0) {
        logger.println("WARNING: toJSON() returned empty string!");
    } else if (jsonOutput.length() < 200) {
        // Small enough to print directly
        logger.println("Parsed config: " + jsonOutput);
    } else {
        // Print in chunks to avoid buffer overflow
        logger.println("Parsed config (chunked):");
        const size_t CHUNK_SIZE = 128;
        for (size_t i = 0; i < jsonOutput.length(); i += CHUNK_SIZE) {
            String chunk = jsonOutput.substring(i, min(i + CHUNK_SIZE, jsonOutput.length()));
            Serial.print(chunk);
            Serial.flush();  // Wait for buffer to drain
            vTaskDelay(pdMS_TO_TICKS(5));  // Small delay between chunks
        }
        Serial.println();  // Final newline
        Serial.flush();
    }

    return true;
}

bool JsonExerciseCommand::createExerciseCommand(AudioGenerator* audioGen, OrientationEstimator* orientationEstimator,
                                               FeedbackLoopController* feedbackCtrl, DataGateway* dataGateway,
                                               HomePositionManager* homePositionManager,
                                               HomeMovementInterpolator* homeMovementInterpolator,
                                               LatencyBuffer<OrientationData>* latencyBuffer, DeadZone* deadZone,
                                               TactileFeedback* tactileFeedback, Metronome* metronome,
                                               JumpLandingDetector* jumpLandingDetector, StabilityTracker* stabilityTracker,
                                               SettingsStorage* settingsStorage, RateManager* rateManager) {
    if (config.segments.empty()) {
        lastError = "No configuration loaded";
        return false;
    }

    // Reconfigure sensor pipeline rates BEFORE creating exercise
    if (rateManager) {
        auto rates = rateManager->reconfigure(config);

        // Log the actual rates achieved
        Logger& logger = Logger::getInstance();
        logger.printf("Rate reconfiguration complete:\n");
        logger.printf("  IMU rate: %u Hz (requested: %u Hz)%s\n",
                     rates.actualImuRate, rates.requestedImuRate,
                     rates.imuRateRounded ? " [ROUNDED]" : "");
        logger.printf("  Output rate: %u Hz (requested: %u Hz)%s\n",
                     rates.actualOutputRate, rates.requestedOutputRate,
                     rates.outputRateRounded ? " [ROUNDED]" : "");
    }

    // Create the composed exercise command
    exerciseCommand.reset(new ComposedExerciseCommand(config, audioGen, orientationEstimator, feedbackCtrl, dataGateway, homePositionManager, homeMovementInterpolator, latencyBuffer, deadZone, tactileFeedback, metronome, jumpLandingDetector, stabilityTracker, settingsStorage, rateManager));

    return true;
}

bool JsonExerciseCommand::doExecute() {
    if (!exerciseCommand) {
        lastError = "No exercise configuration loaded";
        return false;
    }
    
    // Add the exercise configuration as metadata
    // Note: metadata is handled by the underlying ExerciseCommand now
    
    exerciseCommand->execute();
    // Don't setCompleted() here - wait for exercise to finish in update()
    return true;
}

void JsonExerciseCommand::update() {
    if (state == RUNNING && exerciseCommand) {
        exerciseCommand->update();
        
        // Update our state based on the exercise command state
        switch (exerciseCommand->getState()) {
            case COMPLETED:
                setCompleted();
                break;
            case ERROR:
                setError("Exercise execution error");
                lastError = "Exercise execution error";
                break;
            case IDLE:
                // Exercise completed normally
                setCompleted();
                break;
            default:
                // Still running
                break;
        }
    }
}

void JsonExerciseCommand::stop() {
    if (exerciseCommand) {
        exerciseCommand->stop();
    }
}

String JsonExerciseCommand::getName() const {
    if (exerciseCommand) {
        return "JSON: " + config.name;
    }
    return "JSON Exercise";
}

float JsonExerciseCommand::getProgress() const {
    if (exerciseCommand) {
        return exerciseCommand->getProgress();
    }
    return 0.0f;
}

String JsonExerciseCommand::getResults() {
    if (exerciseCommand && exerciseCommand->hasResults()) {
        return exerciseCommand->getResults();
    }
    
    if (state == ERROR) {
        // Return error information as JSON
        DynamicJsonDocument doc(256);
        doc["error"] = lastError;
        doc["status"] = "failed";
        
        String result;
        serializeJson(doc, result);
        return result;
    }
    
    if (state == COMPLETED) {
        // Return success information as JSON
        DynamicJsonDocument doc(512);
        doc["status"] = "completed";
        doc["exercise_name"] = config.name;
        doc["total_duration"] = config.getMaxDuration();
        doc["segments_count"] = config.segments.size();
        
        String result;
        serializeJson(doc, result);
        return result;
    }
    
    return "";
}