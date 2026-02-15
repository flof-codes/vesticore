#include "ExerciseCommand.h"
#include "../../config/config.h"
#include "../../system/PowerManager.h"

ExerciseCommand::ExerciseCommand(OrientationEstimator* estimator, AudioGenerator* audio, 
                                 FeedbackLoopController* feedbackCtrl, DataGateway* dataGateway,
                                 HomePositionManager* homePosMgr,
                                 uint32_t durationMs, uint32_t countdownMs, const StreamMode& outputMode)
    : BaseCommand("exercise"),  // Placeholder name, derived classes override getName()
      orientationEstimator(estimator),
      audioGen(audio),
      feedbackController(feedbackCtrl),
      dataGateway(dataGateway),
      dataTracker(dataGateway->getDataTracker()),  // Get DataTracker from DataGateway
      homePositionManager(homePosMgr),
      outputMode(outputMode),
      startTime(0),
      exerciseStartTime(0),
      exerciseDurationMs(durationMs),
      countdownDurationMs(countdownMs),
      exercisePhase(ExercisePhase::COUNTDOWN),
      lastBeepTime(0),
      beepCount(0),
      beepStartTime(0),
      lastProcessedUpdateCounter(0) {
}


ExerciseCommand::~ExerciseCommand() {
    // Disable feedback loop when exercise ends
    feedbackController->disable();
    // DataGateway handles all stream cleanup in stopExercise()
    
    // Latency buffer cleanup is now handled by ComposedExerciseCommand
}

void ExerciseCommand::execute() {
    PowerManager::resetIdleTimer();  // Reset idle timer on exercise start

    // Check if system is ready
    if (orientationEstimator->getInitState() != OrientationEstimator::InitState::READY) {
        LOG_ERROR("System not calibrated. Run calibration first.");
        state = ERROR;
        return;
    }
    
    // Initialize state
    state = RUNNING;
    startTime = millis();
    lastBeepTime = startTime;
    beepCount = 0;
    
    if (countdownDurationMs > 0) {
        exercisePhase = ExercisePhase::COUNTDOWN;
        audioGen->applyConfig(nullptr);  // Disable audio during countdown
        stopBeep(); // Ensure beep is stopped before starting countdown

        // Send initial countdown marker
        int initialSeconds = (countdownDurationMs + 999) / 1000;
        logger.sendTrackingData("COUNTDOWN_" + String(initialSeconds));

        logger.printf("%s started - %d second countdown, then %d seconds of exercise...\n",
                      getName().c_str(), countdownDurationMs / 1000, exerciseDurationMs / 1000);
    } else {
        // No countdown, start exercise immediately with double beep
        exercisePhase = ExercisePhase::START_BEEP_DOUBLE_FIRST;
        exerciseStartTime = startTime;
        // Capture home position from current orientation
        if (homePositionManager) {
            DownsampledData downsampledData = dataGateway->getLastDownsampledSample();

            if (!homePositionManager->hasSetPosition()) {
                // No baseline: initialize with 100% weight from current position
                homePositionManager->initializeHomePosition(downsampledData.orientation.pitch, downsampledData.orientation.roll, downsampledData.orientation.yaw);
                LOG_INFO("Home position initialized from current orientation");
            } else {
                // Baseline exists: blend with current position using homing_contribution_norm
                homePositionManager->triggerHomingEvent(downsampledData.orientation.pitch, downsampledData.orientation.roll, downsampledData.orientation.yaw);
                LOG_INFO("Home position updated via weighted homing event at exercise start");
            }
        }
        startBeep();
        beepStartTime = millis();
        logger.printf("%s started - %d seconds of exercise...\n",
                      getName().c_str(), exerciseDurationMs / 1000);
    }


    feedbackController->enable(); // must be enabled before starting the exercise to give the sensor fusion time to stabilize
}

void ExerciseCommand::update() {
    if (state != RUNNING) return;
    
    uint32_t currentTime = millis();
    uint32_t elapsedTime = currentTime - startTime;
    
    // Handle exercise phases using new enum-based state machine
    switch (exercisePhase) {
        case ExercisePhase::COUNTDOWN:
            // Single beep every second during countdown
            if (currentTime - lastBeepTime >= BEEP_INTERVAL_MS) {
                // Send countdown marker with remaining seconds
                int remainingMs = countdownDurationMs - elapsedTime;
                int remainingSeconds = (remainingMs + 999) / 1000;  // Ceiling
                if (remainingSeconds > 0) {
                    logger.sendTrackingData("COUNTDOWN_" + String(remainingSeconds));
                }

                exercisePhase = ExercisePhase::COUNTDOWN_BEEP_SINGLE;
                startBeep();
                beepStartTime = currentTime;
                lastBeepTime = currentTime;
                beepCount++;
            }

            // Check if countdown is complete
            if (elapsedTime >= countdownDurationMs) {
                exercisePhase = ExercisePhase::START_BEEP_DOUBLE_FIRST;
                startBeep();
                beepStartTime = currentTime;
            }
            break;
            
        case ExercisePhase::COUNTDOWN_BEEP_SINGLE:
            if (currentTime - beepStartTime >= SINGLE_BEEP_DURATION_MS) {
                stopBeep();
                exercisePhase = ExercisePhase::COUNTDOWN;
            }
            break;
            
        case ExercisePhase::START_BEEP_DOUBLE_FIRST:
            if (currentTime - beepStartTime >= SINGLE_BEEP_DURATION_MS) {
                stopBeep();
                exercisePhase = ExercisePhase::START_BEEP_DOUBLE_GAP;
                beepStartTime = currentTime;
            }
            break;
            
        case ExercisePhase::START_BEEP_DOUBLE_GAP:
            if (currentTime - beepStartTime >= DOUBLE_BEEP_GAP_MS) {
                exercisePhase = ExercisePhase::START_BEEP_DOUBLE_SECOND;
                // Capture home position from current orientation
                if (homePositionManager) {
                    DownsampledData downsampledData = dataGateway->getLastDownsampledSample();

                    if (!homePositionManager->hasSetPosition()) {
                        // No baseline: initialize with 100% weight from current position
                        homePositionManager->initializeHomePosition(downsampledData.orientation.pitch, downsampledData.orientation.roll, downsampledData.orientation.yaw);
                        LOG_INFO("Home position initialized from current orientation");
                    } else {
                        // Baseline exists: blend with current position using homing_contribution_norm
                        homePositionManager->triggerHomingEvent(downsampledData.orientation.pitch, downsampledData.orientation.roll, downsampledData.orientation.yaw);
                        LOG_INFO("Home position updated via weighted homing event at exercise start");
                    }
                }
                startBeep();
                beepStartTime = currentTime;
            }
            break;
            
        case ExercisePhase::START_BEEP_DOUBLE_SECOND:
            if (currentTime - beepStartTime >= SINGLE_BEEP_DURATION_MS) {
                stopBeep();

                // Signal that tracking/recording is starting
                logger.sendTrackingData("START_TRACKING");

                exercisePhase = ExercisePhase::EXERCISE;
                exerciseStartTime = currentTime;
                // DataGateway will handle starting all streams in onExerciseStart()
                onExerciseStart();
                LOG_INFO(String(getName()) + " started! Collecting orientation data...");
            }
            break;
            
        case ExercisePhase::EXERCISE: {
            
            // Check if exercise duration elapsed or exercise ended early
            uint32_t exerciseElapsed = currentTime - exerciseStartTime;
            if (exerciseElapsed >= exerciseDurationMs || !updateExercise()) {

                stop();
            }
            break;
        }
        
        case ExercisePhase::COMPLETION_BEEP:
            if (currentTime - beepStartTime >= SINGLE_BEEP_DURATION_MS) {
                logger.println("Completion beep finished.");
                stopBeep();
                exercisePhase = ExercisePhase::DATA_SENDING;
            }
            break;
            
        case ExercisePhase::DATA_SENDING:
            // Send data and complete
            completeExercise();
            // DataGateway will handle stopping all streams in onExerciseEnd()
            exercisePhase = ExercisePhase::FINISHED;
            break;
            
        case ExercisePhase::FINISHED:
            // Exercise is done
            break;
    }
}



bool ExerciseCommand::updateExercise() {
    // The feedback loop task handles all orientation processing and data collection at 4kHz
    // This method is now just for exercise-specific logic
    // Derived classes can override this for custom behavior
    
    return true;  // Continue exercise
}

void ExerciseCommand::stop() {
    if (state == RUNNING) {
        feedbackController->disable();

        onExerciseEnd();
        startBeep();
        beepStartTime = millis();

        logger.printf("\n%s completed! %d seconds of data recorded.\n",
                        getName().c_str(), exerciseDurationMs / 1000);
        logger.printf("Total samples collected: %d\n", dataGateway->getDataTracker()->getSampleCount());

        // Start completion beep
        exercisePhase = ExercisePhase::COMPLETION_BEEP;
    }
}

float ExerciseCommand::getProgress() const {
    switch (exercisePhase) {
        case ExercisePhase::COUNTDOWN:
        case ExercisePhase::COUNTDOWN_BEEP_SINGLE:
            if (countdownDurationMs > 0) {
                uint32_t elapsed = millis() - startTime;
                float countdownProgress = min(1.0f, (float)elapsed / countdownDurationMs);
                return countdownProgress * 0.1f;  // 0-10% for countdown
            }
            return 0.0f;
            
        case ExercisePhase::START_BEEP_DOUBLE_FIRST:
        case ExercisePhase::START_BEEP_DOUBLE_GAP:
        case ExercisePhase::START_BEEP_DOUBLE_SECOND:
            return 0.1f;  // 10% - start beep phase
            
        case ExercisePhase::EXERCISE:
            if (exerciseStartTime > 0) {
                uint32_t exerciseElapsed = millis() - exerciseStartTime;
                float exerciseProgress = min(1.0f, (float)exerciseElapsed / exerciseDurationMs);
                return 0.1f + (exerciseProgress * 0.89f);  // 10-99% for exercise
            }
            return 0.1f;
            
        case ExercisePhase::COMPLETION_BEEP:
            return 0.95f;  // 95% during completion beep
            
        case ExercisePhase::DATA_SENDING:
            return 0.99f;  // 99% while sending data
            
        case ExercisePhase::FINISHED:
            return 1.0f;   // 100% when complete
    }
    return 0.0f;
}

String ExerciseCommand::getResults() {
    // DataTracker handles all data transmission internally via sendBatchData()
    // This method is kept for interface compatibility but simplified
    if (dataGateway->getDataTracker()->getSampleCount() == 0) {
        return "No exercise data available";
    }
    
    return "Exercise completed. Data sent via DataTracker.";
}


void ExerciseCommand::startBeep() {
    logger.println("Starting beep...");
    audioGen->setTone(BEEP_FREQUENCY, BEEP_AMPLITUDE);
}

void ExerciseCommand::stopBeep() {
    logger.println("Stopping beep...");
    audioGen->setTone(0, 0);  // Mute audio
}


void ExerciseCommand::onExerciseStart() {
    // HomePositionManager now runs continuously - no exercise boundaries needed
}

void ExerciseCommand::onExerciseEnd() {
    // HomePositionManager now runs continuously - no exercise boundaries needed
}

void ExerciseCommand::completeExercise() {
    audioGen->applyConfig(nullptr);  // Disable audio feedback
    stopBeep();

    // DataGateway will handle data export in onExerciseEnd()
    // via stopExercise() which is called by derived classes
    
    // NOW we can set state to COMPLETED
    state = COMPLETED;
}
