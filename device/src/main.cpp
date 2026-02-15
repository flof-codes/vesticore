// Skip main.cpp when building test environments that provide their own app_main
#ifndef TEST_FRONTBACK_BUILD

#include "compat/ArduinoCompat.h"
#include "esp_log.h"
#include "system/Logger.h"

static const char* TAG = "MAIN";
#include "system/TimingTracker.h"
#include "system/DeviceContext.h"
#include "streaming/DataGateway.h"
#include "processing/DownsamplingService.h"
#include "feedback/DeadZone.h"
#include "system/PinConfig.h"
#include "types/Vec3.h"
#include "hardware/MultiIMU.h"
#include "commands/CMD/ICommand.h"
#include "commands/CMD/HelpCommand.h"
#include "commands/CMD/CalibrationCommand.h"
#include "commands/CommandParser.h"
#include "hardware/PowerButton.h"
#include "hardware/BatteryMonitor.h"
#include "system/PowerManager.h"
#include "storage/SettingsStorage.h"
#include "driver/gptimer.h"

// --- Global Device Context ---
DeviceContext deviceContext;

// --- Power Management ---
PowerButton powerButton;

// --- Feedback Loop Task Variables ---
TaskHandle_t feedbackLoopTaskHandle = nullptr;
gptimer_handle_t gpTimer = nullptr;
SemaphoreHandle_t timerSemaphore = nullptr;

// --- Function Prototypes ---
void handleSerialCommands();
void handleCommand(const String& command);
// Note: IRAM_ATTR only on definition, not forward declaration (avoids section conflict warning)
bool timerCallback(gptimer_handle_t timer, const gptimer_alarm_event_data_t *edata, void *user_ctx);
void feedbackLoopTask(void* parameter);
void createFeedbackLoopTask();

// --- Setup ---
void setup() {
    // EARLY BATTERY CHECK - prevents boot loop at low voltage
    // Must be done before any significant peripheral initialization
    float startupVoltage = BatteryMonitor::checkStartupVoltage();
    if (startupVoltage < BatteryMonitor::STARTUP_VOLTAGE_THRESHOLD) {
        // Battery too low - go back to sleep immediately
        PowerManager::lowBatterySleep();  // NEVER RETURNS
    }

    // Set up status LED
    pinMode(DeviceContext::STATUS_LED, OUTPUT);

    // Initialize NVS flash (required for calibration storage)
    if (!SettingsStorage::initNvsFlash()) {
        // Continue anyway - calibration will fail but device can still operate
    }

    // Basic serial for debugging - keep until ESP-IDF migration
    Serial.begin(921600);
    LOGF_INFO("=== BOOT START (Battery: %.2fV) ===", startupVoltage);

    // Check if woken from deep sleep and verify button hold
    esp_sleep_wakeup_cause_t wakeup_reason = esp_sleep_get_wakeup_cause();
    if (wakeup_reason == ESP_SLEEP_WAKEUP_EXT0) {
        if (!PowerManager::verifyButtonHold()) {
            PowerManager::quickSleep();  // NEVER RETURNS if verification fails
        }
        LOG_INFO("Wake-up verification passed - system staying awake");
    }

    // Initialize all system components in sequence
    LOG_INFO("Initializing logger...");
    deviceContext.initializeLogger();
    LOG_INFO("Logger initialized OK");

    deviceContext.initializeBatteryMonitor();
    LOG_INFO("Battery monitor initialized");
    
    if (!deviceContext.initializeAudioGenerator()) {
        LOG_ERROR("Failed to initialize audio generator!");
        while(1) {
            LED_ON();
            delay(200);
            LED_OFF();
            delay(200);
        }
    }

    // Play power-on tones (ascending: G4 -> C5 -> E5)
    deviceContext.audioGenerator->playPowerOnTones();
    LOG_INFO("Power-on tones played");

    if (!deviceContext.initializeDualIMU()) {
        LOG_ERROR("Failed to initialize dual IMU system!");
        while(1) {
            LED_ON();
            delay(200);
            LED_OFF();
            delay(200);
        }
    }

    deviceContext.initializeTactileFeedback();

    powerButton.begin();
    LOG_INFO("Power button initialized");

    if (!deviceContext.initializeBleService()) {
        LOG_ERROR("Failed to initialize BLE service!");
        while(1) {
            LED_ON();
            delay(200);
            LED_OFF();
            delay(200);
        }
    }

    // Initialize command parser (needed for BLE and Serial commands)
    if (!deviceContext.initializeCommandParser()) {
        LOG_ERROR("Failed to initialize command parser!");
        while(1) {
            LED_ON();
            delay(200);
            LED_OFF();
            delay(200);
        }
    }

    // Set up BLE command handler now that CommandParser is ready
    deviceContext.bleService.setCommandHandler(handleCommand);
    LOG_INFO("BLE command handler configured");

    createFeedbackLoopTask();


    // Small delay to ensure feedback loop is running
    delay(100);

#ifdef ORIENTATION_DEBUG_MODE
    // Reconfigure downsampling to higher rate for validation testing
    #ifndef ORIENTATION_DEBUG_RATE_HZ
    #define ORIENTATION_DEBUG_RATE_HZ 400
    #endif
    uint32_t actualImuRate = deviceContext.orientationEstimator.getActualFrequency();
    deviceContext.downsamplingService.reconfigureRates(actualImuRate, ORIENTATION_DEBUG_RATE_HZ);
    LOGF_INFO("=== ORIENTATION DEBUG MODE ===");
    LOGF_INFO("Output rate: %d Hz (IMU: %lu Hz)", ORIENTATION_DEBUG_RATE_HZ, actualImuRate);
    LOGF_INFO("Format: V,pitch,roll,yaw (averaged)");
    LOGF_INFO("        L,pitch,roll,yaw (left IMU)");
    LOGF_INFO("        R,pitch,roll,yaw (right IMU)");
    LOGF_INFO("==============================");
#endif

    // Start 15-minute idle countdown
    PowerManager::resetIdleTimer();
}

Logger& logger = Logger::getInstance();

// --- Loop ---
void loop() {
    TIMING_MARK_CYCLE_IDX(TIMING_IDX_MAIN_LOOP);
    TIMING_START_IDX(TIMING_IDX_MAIN_LOOP);

    // Handle serial commands
    TIMING_MARK_CYCLE_IDX(TIMING_IDX_SERIAL_COMMANDS);
    TIMED_VOID_IDX(TIMING_IDX_SERIAL_COMMANDS, handleSerialCommands);

    // Update BLE service
    TIMING_MARK_CYCLE_IDX(TIMING_IDX_BLE_UPDATE);
    TIMED_METHOD_IDX(TIMING_IDX_BLE_UPDATE, deviceContext.bleService, update);

    // Update command manager
    TIMING_MARK_CYCLE_IDX(TIMING_IDX_COMMAND_UPDATE);
    TIMED_METHOD_IDX(TIMING_IDX_COMMAND_UPDATE, deviceContext.commandManager, update);

    // Update power button state and check for 3-second hold
    powerButton.update();

    if (powerButton.isHeld3Seconds()) {
        LOG_INFO("3-second hold detected - entering deep sleep");

        // Play power-off tones (descending: E5 -> C5 -> G4)
        deviceContext.audioGenerator->playPowerOffTones();

        // Visual feedback: rapid LED blinks
        for (int i = 0; i < 3; i++) {
            LED_OFF();
            delay(200);
            LED_ON();
            delay(200);
        }

        // Enter deep sleep - NEVER RETURNS
        PowerManager::enterDeepSleep(&deviceContext);
    }

    // Auto-sleep after 15 minutes of inactivity
    if (PowerManager::isIdleTimeoutExpired()) {
        LOG_INFO("Idle timeout - entering deep sleep");
        deviceContext.audioGenerator->playPowerOffTones();
        PowerManager::enterDeepSleep(&deviceContext);
    }

    // Update metronome timing (every 100ms for efficiency)
    {
        static unsigned long lastMetronomeUpdate = 0;
        if (millis() - lastMetronomeUpdate >= 100) {
            deviceContext.metronome.update(millis());
            lastMetronomeUpdate = millis();
        }
    }


    // Process downsampled samples for deadzone updates (at configured output rate, default 100Hz)
    if (deviceContext.downsamplingService.hasNewDownsampledSample()) {
        int phase = deviceContext.metronome.getCurrentPhase();
        auto downsampledData = deviceContext.downsamplingService.getLastDownsampledSample();

#ifdef ORIENTATION_DEBUG_MODE
        // Output orientation data for validation testing
        // V = combined/averaged, L = left IMU, R = right IMU
        float pitchL, rollL, yawL, pitchR, rollR, yawR;
        deviceContext.orientationEstimator.getDualFilterOrientations(
            pitchL, rollL, yawL, pitchR, rollR, yawR);

        // Use printf for minimal overhead (no Logger formatting)
        Serial.printf("V,%.2f,%.2f,%.2f\n",
            downsampledData.orientation.pitch,
            downsampledData.orientation.roll,
            downsampledData.orientation.yaw);
        Serial.printf("L,%.2f,%.2f,%.2f\n", pitchL, rollL, yawL);
        Serial.printf("R,%.2f,%.2f,%.2f\n", pitchR, rollR, yawR);
#endif

        // Update home movement interpolator cache (output rate is sufficient for smooth paths)
        deviceContext.homeMovementInterpolator.update();
        
        // Feed raw orientation data to HomePositionManager for EMA tracking
        deviceContext.homePositionManager.updateFromSample(downsampledData.orientation);
        
        // Apply home position and movement offsets for deadzone calculation
        OrientationSample offsetDownsampledSample = downsampledData.orientation;
        deviceContext.homePositionManager.applyHomeOffset(offsetDownsampledSample);
        deviceContext.homeMovementInterpolator.applyOffset(offsetDownsampledSample);

        // Feed acceleration data to JumpLandingDetector at output rate
        AccelerationData accel{downsampledData.accelX, downsampledData.accelY, downsampledData.accelZ};
        
        deviceContext.jumpLandingDetector.updateAcceleration(accel);

        // Feed orientation deviations to StabilityTracker at output rate
        deviceContext.stabilityTracker.update(
            offsetDownsampledSample.pitch,
            offsetDownsampledSample.roll,
            offsetDownsampledSample.yaw);

        // Use current phase when per-metronome-phase enabled, otherwise use phase 0 for per-segment/per-exercise mode
        int deadzonePhase = deviceContext.deadZone.isPerMetronomePhaseEnabled() ? phase : 0;
        
        // Update deadzone (handles both auto and static modes internally)
        deviceContext.deadZone.updateFromSample(deadzonePhase, offsetDownsampledSample);
        
        
        // Feed streaming buffers if active
        DataGateway* dataGateway = deviceContext.dataGateway;
        
        // Sample home position for streaming
        if (dataGateway->isHomeStreamActive()) {
            static PitchRollYaw lastBase = {0, 0, 0};
            static PitchRollYaw lastMove = {0, 0, 0};

            // Get base home position offsets
            PitchRollYaw base = deviceContext.homePositionManager.getCurrentHomeOffset();

            // Get movement offsets (zero if not active)
            PitchRollYaw move = {0, 0, 0};
            if (deviceContext.homeMovementInterpolator.isEnabled()) {
                deviceContext.homeMovementInterpolator.getCurrentOffset(
                    move.roll, move.pitch, move.yaw);
            }

            // Check if any value has changed beyond threshold
            const float homeThreshold = deviceContext.rateManager->getHomeChangeThresholdDeg();
            if (fabs(base.pitch - lastBase.pitch) > homeThreshold ||
                fabs(base.roll - lastBase.roll) > homeThreshold ||
                fabs(base.yaw - lastBase.yaw) > homeThreshold ||
                fabs(move.pitch - lastMove.pitch) > homeThreshold ||
                fabs(move.roll - lastMove.roll) > homeThreshold ||
                fabs(move.yaw - lastMove.yaw) > homeThreshold) {

                dataGateway->addHomePositionSample(base, move);

                lastBase = base;
                lastMove = move;
            }
        }

        // Sample deadzone for streaming
        if (dataGateway->isDeadZoneStreamActive()) {
            static PitchRollYaw lastDz = {0, 0, 0};
            PitchRollYaw dz = deviceContext.deadZone.getCurrentDeadzone();

            const float dzThreshold = deviceContext.rateManager->getDeadzoneChangeThresholdDeg();
            if (fabs(dz.pitch - lastDz.pitch) > dzThreshold ||
                fabs(dz.roll - lastDz.roll) > dzThreshold ||
                fabs(dz.yaw - lastDz.yaw) > dzThreshold) {
                dataGateway->addDeadZoneSample(dz);
                lastDz = dz;
            }
        }
    }

    TIMING_END_IDX(TIMING_IDX_MAIN_LOOP);
}

// --- Serial Command Handler ---
void handleSerialCommands() {
    if (Serial && Serial.available() > 0) {
        String command = Serial.readStringUntil('\n');
        command.trim(); // Remove whitespace and newline characters
        
        if (command.length() > 0) {
            handleCommand(command);
        }
    }
}

// --- Unified Command Handler ---
void handleCommand(const String& command) {
    Logger& logger = Logger::getInstance();
    
    if (!deviceContext.commandParser) {
        LOG_ERROR("Command parser not initialized");
        return;
    }
    
    // Use unified command parser for all commands (auto-detects JSON vs string)
    ICommand* cmd = deviceContext.commandParser->parseCommand(command);
    if (cmd) {
        if (!deviceContext.commandManager.executeCommand(cmd)) {
            logger.println("Failed to execute command - another command may be running");
            delete cmd; // Clean up if execution failed
        } else {
            // Success - log appropriate message based on command type
            if (command.indexOf('{') >= 0) {
                logger.println("Started JSON exercise successfully");
            }
        }
        }
    // If cmd is nullptr, the parser already logged the error
}

// --- Feedback Loop Task Implementation ---

/**
 * @brief Timer ISR callback for ESP-IDF gptimer
 * @return true if high priority task was woken
 */
bool IRAM_ATTR timerCallback(gptimer_handle_t timer, const gptimer_alarm_event_data_t *edata, void *user_ctx) {
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;
    xSemaphoreGiveFromISR(timerSemaphore, &xHigherPriorityTaskWoken);
    return xHigherPriorityTaskWoken == pdTRUE;
}

void feedbackLoopTask(void* parameter) {
    OrientationData orientation;
    AccelerationData acceleration;
    OrientationData delayedOrientation;

    while (true) {
        // Wait for timer semaphore with timeout
        // Normal operation: semaphore given every ~260µs by timer ISR (3840 Hz)
        // Timeout of 5ms allows detecting if timer stops firing
        if (xSemaphoreTake(timerSemaphore, pdMS_TO_TICKS(1)) == pdTRUE) {

            TIMING_MARK_CYCLE_IDX(TIMING_IDX_FEEDBACK_LOOP);

        
            TIMING_START_IDX(TIMING_IDX_FEEDBACK_LOOP);

            // IMU read + sensor fusion
            TIMING_START_IDX(TIMING_IDX_ORIENTATION_UPDATE);
            bool hasNewData = deviceContext.orientationEstimator.checkAndUpdate(&orientation, &acceleration);
            TIMING_END_IDX(TIMING_IDX_ORIENTATION_UPDATE);

            if (hasNewData) {
                TIMING_MARK_CYCLE_IDX(TIMING_IDX_FEEDBACK_EXEC);
                TIMING_START_IDX(TIMING_IDX_FEEDBACK_EXEC);

                // Process through downsampling service (4kHz → 100Hz)
                TIMING_START_IDX(TIMING_IDX_DOWNSAMPLE);
                DownsampledData *downsampled = deviceContext.downsamplingService.processSample(orientation, acceleration);
                if (downsampled) {
                    deviceContext.dataGateway->recordOrientation(*downsampled);
                }
                TIMING_END_IDX(TIMING_IDX_DOWNSAMPLE);

                // Apply home position offset for user feedback systems
                deviceContext.homePositionManager.applyHomeOffset(orientation);

                // Apply latency delay for feedback systems
                if (deviceContext.latencyBuffer.getLatencyMs() == 0) {
                    delayedOrientation = orientation; // No delay
                } else {
                    delayedOrientation = deviceContext.latencyBuffer.pushAndPull(orientation);
                }

                // Stream orientation data
                TIMING_START_IDX(TIMING_IDX_STREAM_ORIENT);
                deviceContext.dataGateway->streamOrientation(delayedOrientation);
                TIMING_END_IDX(TIMING_IDX_STREAM_ORIENT);

                // Apply home movement offset if active (additive to base home)
                deviceContext.homeMovementInterpolator.applyOffset(delayedOrientation);

                // Apply deadzone transformation in-place (optimized - no copy)
                TIMING_START_IDX(TIMING_IDX_DEADZONE_APPLY);
                deviceContext.deadZone.applyDeadZone(delayedOrientation);
                TIMING_END_IDX(TIMING_IDX_DEADZONE_APPLY);

                // Update feedback systems with transformed data
                TIMING_MARK_CYCLE_IDX(TIMING_IDX_AUDIO_MAP);
                TIMING_START_IDX(TIMING_IDX_AUDIO_MAP);
                deviceContext.audioGenerator->mapOrientationToAudio(delayedOrientation);
                TIMING_END_IDX(TIMING_IDX_AUDIO_MAP);

                TIMING_START_IDX(TIMING_IDX_TACTILE);
                deviceContext.tactileFeedback.update(delayedOrientation);
                TIMING_END_IDX(TIMING_IDX_TACTILE);

                TIMING_END_IDX(TIMING_IDX_FEEDBACK_EXEC);
            }
            TIMING_END_IDX(TIMING_IDX_FEEDBACK_LOOP);
        }

    }
}

void createFeedbackLoopTask() {
    Logger &logger = Logger::getInstance();

    // Create feedback loop task with highest priority
    logger.println("\nCreating feedback loop task with high priority...");

    // Create binary semaphore for timer synchronization
    // Binary is sufficient since IMU output registers hold only the latest sample -
    // no benefit to "catching up" after slow cycles, just read latest data
    timerSemaphore = xSemaphoreCreateBinary();
    if (timerSemaphore == nullptr) {
        LOG_ERROR("Failed to create timer semaphore");
        return;
    }

    // Setup hardware timer using ESP-IDF gptimer
    // Resolution defined in config.h for consistency with FeedbackLoopController
    gptimer_config_t timer_config = {};
    timer_config.clk_src = GPTIMER_CLK_SRC_DEFAULT;
    timer_config.direction = GPTIMER_COUNT_UP;
    timer_config.resolution_hz = TIMER_RESOLUTION_HZ;

    esp_err_t err = gptimer_new_timer(&timer_config, &gpTimer);
    if (err != ESP_OK) {
        LOG_ERROR("Failed to create gptimer");
        return;
    }

    // Calculate alarm period from actual IMU frequency for precise timing
    uint32_t actualImuFreq = deviceContext.orientationEstimator.getActualFrequency();
    uint64_t alarmPeriod = TIMER_RESOLUTION_HZ / actualImuFreq;

    gptimer_alarm_config_t alarm_config = {};
    alarm_config.alarm_count = alarmPeriod;
    alarm_config.reload_count = 0;
    alarm_config.flags.auto_reload_on_alarm = true;

    err = gptimer_set_alarm_action(gpTimer, &alarm_config);
    if (err != ESP_OK) {
        LOG_ERROR("Failed to set timer alarm");
        return;
    }

    // Register callback
    gptimer_event_callbacks_t cbs = {};
    cbs.on_alarm = timerCallback;
    err = gptimer_register_event_callbacks(gpTimer, &cbs, nullptr);
    if (err != ESP_OK) {
        LOG_ERROR("Failed to register timer callback");
        return;
    }

    // Enable timer (but don't start - FeedbackLoopController manages that)
    err = gptimer_enable(gpTimer);
    if (err != ESP_OK) {
        LOG_ERROR("Failed to enable gptimer");
        return;
    }

    // Let FeedbackLoopController manage the timer
    deviceContext.feedbackController.setTimer(gpTimer);

    // Pin FeedbackLoop to Core 0 (same as Arduino default)
    // Core 0: FeedbackLoop (high-frequency real-time), BLE, system tasks
    // Core 1: Main loop, command processing
    // Task yields when detecting backlog to allow IDLE0 to feed WDT
    BaseType_t result = xTaskCreatePinnedToCore(
        feedbackLoopTask,                   // Task function
        "FeedbackLoop",                     // Name
        65536,                               // Stack size (64KB)
        nullptr,                            // Parameter
        configMAX_PRIORITIES - 2,           // Priority (highest available)
        &feedbackLoopTaskHandle,            // Task handle
        0                                   // Core 0
    );

    if (result == pdPASS) {
        LOG_INFO("Feedback loop task created successfully with high priority");
    } else {
        LOG_ERROR("Failed to create feedback loop task");
    }
}

// --- Main Loop Task (runs on Core 1 like Arduino) ---
void mainLoopTask(void* parameter) {
    ESP_LOGI(TAG, "Main loop task started on Core 1");

    while (true) {
        loop();
        // Small delay to prevent watchdog issues and allow other tasks to run
        vTaskDelay(1);
    }
}

// --- ESP-IDF Entry Point ---
extern "C" void app_main(void) {
    // Very early debug output using ESP-IDF native logging
    ESP_LOGI(TAG, "===========================================");
    ESP_LOGI(TAG, "VestiCore app_main() started");
    ESP_LOGI(TAG, "===========================================");

    // Small delay to allow USB Serial JTAG to enumerate
    vTaskDelay(pdMS_TO_TICKS(500));

    ESP_LOGI(TAG, "Calling setup()...");

    // Call Arduino-style setup once
    setup();

    ESP_LOGI(TAG, "setup() complete, entering main loop");

    // Create main loop task on Core 1 (like Arduino loopTask)
    xTaskCreatePinnedToCore(
        mainLoopTask,           // Task function
        "loopTask",             // Name (same as Arduino)
        8192,                   // Stack size
        nullptr,                // Parameter
        1,                      // Priority (same as Arduino loopTask)
        nullptr,                // Task handle
        1                       // Core 1 (like Arduino)
    );

    // app_main task can now exit - main loop runs on Core 1
    vTaskDelete(nullptr);
}

#endif // TEST_FRONTBACK_BUILD
