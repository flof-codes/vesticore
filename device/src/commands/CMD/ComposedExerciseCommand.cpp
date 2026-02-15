#include "ComposedExerciseCommand.h"

ComposedExerciseCommand::ComposedExerciseCommand(
    const ExerciseConfig& config,
    AudioGenerator* audioGen,
    OrientationEstimator* orientationEstimator,
    FeedbackLoopController* feedbackCtrl,
    DataGateway* dataGateway,
    HomePositionManager* homePositionManager,
    HomeMovementInterpolator* homeMovementInterpolator,
    LatencyBuffer<OrientationData>* latencyBuffer,
    DeadZone* deadZone,
    TactileFeedback* tactileFeedback,
    Metronome* metronome,
    JumpLandingDetector* jumpLandingDetector,
    StabilityTracker* stabilityTracker,
    SettingsStorage* settingsStorage,
    RateManager* rateManager
) : ExerciseCommand(
        orientationEstimator,
        audioGen,
        feedbackCtrl,
        dataGateway,
        homePositionManager,
        config.getMaxDuration(),
        config.countdown_sec * 1000,
        StreamMode::off()  // Set per segment dynamically
    ),
    config_(config),
    dataGateway_(dataGateway),
    dataTracker_(dataGateway->getDataTracker()),  // Get DataTracker from DataGateway
    homePositionManager_(homePositionManager),
    homeMovementInterpolator_(homeMovementInterpolator),
    latencyBuffer_(latencyBuffer),
    deadZone_(deadZone),
    tactileFeedback_(tactileFeedback),
    metronome_(metronome),
    settingsStorage_(settingsStorage),
    rateManager_(rateManager),
    jumpLandingDetector_(jumpLandingDetector),
    stabilityTracker_(stabilityTracker) {
}

void ComposedExerciseCommand::execute() {
    // Validate required dependencies
    if (!audioGen) {
        LOG_ERROR("AudioGenerator not available");
        setError("{\"error\":\"AudioGenerator not available\"}");
        return;
    }
    if (!settingsStorage_) {
        LOG_ERROR("SettingsStorage not available");
        setError("{\"error\":\"SettingsStorage not available\"}");
        return;
    }
    if (!deadZone_) {
        LOG_ERROR("DeadZone service not available");
        setError("{\"error\":\"DeadZone service not available\"}");
        return;
    }
    if (!tactileFeedback_) {
        LOG_ERROR("TactileFeedback service not available");
        setError("{\"error\":\"TactileFeedback service not available\"}");
        return;
    }
    if (!metronome_) {
        LOG_ERROR("Metronome service not available");
        setError("{\"error\":\"Metronome service not available\"}");
        return;
    }
    if (!jumpLandingDetector_) {
        LOG_ERROR("JumpLandingDetector service not available");
        setError("{\"error\":\"JumpLandingDetector service not available\"}");
        return;
    }
    if (!stabilityTracker_) {
        LOG_ERROR("StabilityTracker service not available");
        setError("{\"error\":\"StabilityTracker service not available\"}");
        return;
    }
    if (!homeMovementInterpolator_) {
        LOG_ERROR("HomeMovementInterpolator not available");
        setError("{\"error\":\"HomeMovementInterpolator not available\"}");
        return;
    }

    // Check if calibration exists for this user
    if (!settingsStorage_->hasUserCalibration(config_.userId)) {
        LOG_ERROR(String("No calibration found for user ") + String(config_.userId));
        setError("{\"error\":\"No calibration found for user\"}");
        return;
    }

    // Load calibration data
    UserCalibrationData calibData;
    if (!settingsStorage_->loadUserCalibration(config_.userId, calibData)) {
        LOG_ERROR(String("Failed to load calibration for user ") + String(config_.userId));
        setError("{\"error\":\"Failed to load calibration\"}");
        return;
    }

    // Apply calibration to orientation estimator
    if (orientationEstimator) {
        orientationEstimator->loadCalibration(&calibData);
        LOG_INFO(String("Loaded calibration for user ") + String(config_.userId) +
                 String(" (quality: ") + String(calibData.quality_score) + String(")"));
    } else {
        LOG_ERROR("OrientationEstimator not available");
        setError("{\"error\":\"OrientationEstimator not available\"}");
        return;
    }

    // Apply home configuration to HomePositionManager
    if (homePositionManager_) {
        homePositionManager_->updateConfig(config_.home);

        // Set estimated duration for AVG mode weight calculations
        homePositionManager_->setEstimatedDuration(config_.getMaxDuration());

        // Load baseline home position if it exists
        if (calibData.has_baseline_home) {
            homePositionManager_->loadBaselineHome(
                calibData.baseline_home_pitch,
                calibData.baseline_home_roll,
                calibData.baseline_home_yaw
            );
        }
    }

    // Call base class execute() to start the exercise
    ExerciseCommand::execute();
}

void ComposedExerciseCommand::onExerciseStart() {
    // Call base class to start HomePositionManager exercise tracking
    ExerciseCommand::onExerciseStart();

    LOG_INFO("Starting composed exercise");

    // NOTE: Rate reconfiguration is now handled by RateManager
    // in JsonExerciseCommand.createExerciseCommand() BEFORE creating this command.
    // Config already contains actual achieved rates at this point.

    // Calculate total duration and determine initial streaming config
    uint32_t totalDurationSec = config_.getMaxDuration() / 1000;

    // Get combined streaming configuration from all segments
    ExerciseSegment::StreamingConfig streamingConfig = config_.getCombinedStreamingConfig();

    // Start streaming for the exercise with timing configuration
    // Config has been updated with actual rates by RateManager
    dataGateway_->startExercise(streamingConfig, totalDurationSec, config_.timing);

    // Export config with actual rates and add separate metadata entries for clarity
    dataGateway_->setMetadata("exercise_config_json", config_.toJSON());
    dataGateway_->setMetadata("name", config_.name);
    dataGateway_->setMetadata("description", config_.description);
    dataGateway_->setMetadata("user_id", (unsigned long)config_.userId);
    dataGateway_->setMetadata("actual_imu_rate_hz", String(config_.timing.imu_sampling_hz));
    dataGateway_->setMetadata("actual_output_rate_hz", String(config_.timing.orientation_output_hz));

    // Add precise float rates from RateManager for reliability analysis
    if (rateManager_) {
        dataGateway_->setMetadata("actual_imu_rate_float", rateManager_->getActualImuRateFloat());
        dataGateway_->setMetadata("actual_output_rate_float", rateManager_->getActualOutputRateFloat());
        dataGateway_->setMetadata("actual_ble_rate_float", rateManager_->getActualBleRateFloat());
        dataGateway_->setMetadata("downsample_ratio", String(rateManager_->getDownsampleRatio()));
        dataGateway_->setMetadata("ble_downsample_ratio", String(rateManager_->getBleDownsampleRatio()));
    }

    startMode(0);
}

bool ComposedExerciseCommand::updateExercise() {
    if (!currentMode_ || currentModeIndex_ >= config_.segments.size()) {
        return false;
    }
    
    // Check for end events (variance threshold, etc.)
    checkEndEvents();
    
    // Check if current mode should end
    if (shouldEndCurrentMode()) {
        transitionToNextMode();
        
        // Check if exercise is complete after transition
        if (currentModeIndex_ >= config_.segments.size()) {
            return false; // Stop exercise - no more segments
        }
        
        return true; // Continue exercise with next segment
    }

    // Continue the exercise
    return true;
}

void ComposedExerciseCommand::onExerciseEnd() {
    // Save accumulated home position as baseline for future exercises
    if (settingsStorage_ && homePositionManager_ && config_.userId > 0) {
        // Get current home position (accumulated during exercise)
        PitchRollYaw currentHome = homePositionManager_->getCurrentHomeOffset();

        // Load existing calibration data
        UserCalibrationData calibData;
        if (settingsStorage_->loadUserCalibration(config_.userId, calibData)) {
            // Blend with existing baseline if present (90% old + 10% new)
            // Otherwise initialize baseline with current home position
            if (calibData.has_baseline_home) {
                calibData.baseline_home_pitch = 0.9f * calibData.baseline_home_pitch + 0.1f * currentHome.pitch;
                calibData.baseline_home_roll = 0.9f * calibData.baseline_home_roll + 0.1f * currentHome.roll;
                calibData.baseline_home_yaw = 0.9f * calibData.baseline_home_yaw + 0.1f * currentHome.yaw;
                LOGF_INFO("Updated baseline home: pitch=%.2f, roll=%.2f, yaw=%.2f (blended)",
                             calibData.baseline_home_pitch, calibData.baseline_home_roll, calibData.baseline_home_yaw);
            } else {
                // First baseline - use current home position directly
                calibData.baseline_home_pitch = currentHome.pitch;
                calibData.baseline_home_roll = currentHome.roll;
                calibData.baseline_home_yaw = currentHome.yaw;
                calibData.has_baseline_home = true;
                LOGF_INFO("Initialized baseline home: pitch=%.2f, roll=%.2f, yaw=%.2f",
                             calibData.baseline_home_pitch, calibData.baseline_home_roll, calibData.baseline_home_yaw);
            }

            // Save updated calibration with new baseline
            if (!settingsStorage_->saveUserCalibration(config_.userId, calibData)) {
                LOG_ERROR(String("Failed to save baseline home for user ") + String(config_.userId));
            }
        } else {
            LOG_ERROR(String("Failed to load calibration for baseline update (user ") + String(config_.userId) + String(")"));
        }
    }



    // Disable home movement
    homeMovementInterpolator_->applyConfig(nullptr);

    // Mute audio when exercise ends
    audioGen->applyConfig(nullptr);
    audioGen->setTone(0, 0);  // Mute audio

    // Stop / disable metronome, deadzone, haptic, jump detection, stability tracking
    metronome_->applyConfig(nullptr);
    tactileFeedback_->applyConfig(nullptr);
    deadZone_->applyConfig(nullptr);
    jumpLandingDetector_->applyConfig(nullptr);
    stabilityTracker_->applyConfig(nullptr);

    // Call base class to stop HomePositionManager exercise tracking
    ExerciseCommand::onExerciseEnd();
    
    // Exercise completed - StreamingManager handles data export
}

void ComposedExerciseCommand::completeExercise() {
     // Stop streaming and export data
    dataGateway_->stopExercise();
    ExerciseCommand::completeExercise();
}

void ComposedExerciseCommand::startMode(size_t modeIndex) {
    if (modeIndex >= config_.segments.size()) { // Invalid segment index or finished all segments
        audioGen->applyConfig(nullptr);
        return;
    }

    currentModeIndex_ = modeIndex;
    currentMode_ = &config_.segments[modeIndex];
    modeStartTime_ = millis();
    endEventTriggered_ = false;
    

    // Configure audio feedback for this segment
    const AudioConfig* audioConfig = currentMode_->audio_config;
    audioGen->applyConfig(audioConfig);
    if (audioConfig) {
        LOGF_DEBUG("Audio: gain=%.1f, freq=%.0f-%.0fHz, smoothing=%.2fms",
            audioConfig->gain, audioConfig->frequency.base_hz, audioConfig->frequency.max_hz, audioConfig->smoothing_ms);
    } else {
        LOG_DEBUG("Audio: disabled");
    }

    // Configure haptic feedback for this segment
    const HapticConfig* hapticConfig = currentMode_->haptic_config;
    tactileFeedback_->applyConfig(hapticConfig);
    if (hapticConfig) {
        LOGF_DEBUG("Haptic: mode=%s, axis=%s, invert=%d, sat=%.1f, max=%.2f",
            HapticConfig::modeToString(hapticConfig->mode),
            HapticConfig::axisToString(hapticConfig->input),
            hapticConfig->invert ? 1 : 0,
            hapticConfig->saturation_deg, hapticConfig->max_intensity);
    } else {
        LOG_DEBUG("Haptic: disabled");
    }

    // Configure deadzone using advanced per-axis configuration
    const DeadzoneConfig* deadzoneConfig = currentMode_->deadzone_config;
    deadZone_->applyConfig(deadzoneConfig);
    if (deadzoneConfig) {
        LOGF_DEBUG("Deadzone: shape=%d, pitch_mode=%d, roll_mode=%d",
                      static_cast<int>(deadzoneConfig->shape),
                      static_cast<int>(deadzoneConfig->pitch.mode),
                      static_cast<int>(deadzoneConfig->roll.mode));
    } else {
        LOG_DEBUG("Deadzone: disabled");
    }
    
    // Configure jump landing detection for this segment
    const JumpLandingParams* jumpParams = nullptr;
    for (const auto& endEvent : currentMode_->end_conditions) {
        if (endEvent.type == EndEventType::JUMP_LANDING) {
            jumpParams = &endEvent.params.jumpLanding;
            LOGF_DEBUG("Jump on: PO%.1f AB%.1f L%.1f POD%u FT%u",
                jumpParams->pushOffThreshold,
                jumpParams->airborneThreshold,
                jumpParams->landingThreshold,
                jumpParams->minPushOffDuration,
                jumpParams->minFlightTime);
            break; // Use first jump config found
        }
    }
    jumpLandingDetector_->applyConfig(jumpParams);  // nullptr disables detection

    // Configure stability tracking for this segment
    const StabilityParams* stabilityParams = nullptr;
    for (const auto& endEvent : currentMode_->end_conditions) {
        if (endEvent.type == EndEventType::STABILITY) {
            stabilityParams = &endEvent.params.stability;
            LOGF_DEBUG("Stability on: tc=%ums, pitch_thresh=%.2f, roll_thresh=%.2f",
                stabilityParams->ema_tc_ms,
                stabilityParams->pitch_threshold_deg,
                stabilityParams->roll_threshold_deg);
            break; // Use first stability config found
        }
    }
    stabilityTracker_->applyConfig(stabilityParams);  // nullptr disables tracking

    // Configure metronome for this segment
    const MetronomeConfig* metronomeConfig = currentMode_->metronome_config;
    metronome_->applyConfig(metronomeConfig);
    if (metronomeConfig) {
        LOGF_DEBUG("Metronome: period=%dms, beats=%zu",
            metronomeConfig->periodMs, metronomeConfig->beats.size());
    } else {
        LOG_DEBUG("Metronome: disabled");
    }

    // Configure home movement for this segment
    const HomeMovementConfig* hmConfig = currentMode_->home_movement_config;
    homeMovementInterpolator_->applyConfig(hmConfig);
    if (hmConfig) {
        LOGF_DEBUG("Home movement: %zu points, period=%dms",
            hmConfig->path.size(), hmConfig->period_ms);
    } else {
        LOG_DEBUG("Home movement: disabled");
    }

    // Update streaming modes for the current segment
    String reason = triggeredEventName_.length() > 0 ? triggeredEventName_ : "duration";
    dataGateway_->updateMode(currentMode_->streaming, reason);
    triggeredEventName_ = "";

    if (latencyBuffer_ && currentMode_->latency_ms > 0 && currentMode_->isAudioEnabled()) {
        latencyBuffer_->setLatency(currentMode_->latency_ms);
    } else if (latencyBuffer_) {
        latencyBuffer_->setLatency(0);
    }

    LOGF_DEBUG("Starting segment %zu (max %dms)", modeIndex, currentMode_->max_duration_ms);
}

void ComposedExerciseCommand::transitionToNextMode() {
    size_t nextIndex = currentModeIndex_ + 1;
    
    // Record the transition in DataTracker
    // Determine transition type based on why we're transitioning
    String transitionType = "duration";  // Default
    if (endEventTriggered_) {
        transitionType = triggeredEventName_;
    }
    
    // Store the transition type for the next mode's updateMode call
    triggeredEventName_ = transitionType;
    
    if (nextIndex >= config_.segments.size()) {
        // Check if we should repeat the entire sequence
        if (currentRepeatCount_ < config_.repetitions - 1) {
            // Repeat the sequence
            currentRepeatCount_++;
            LOGF_DEBUG("Repeating exercise sequence (iteration %d of %d)",
                         currentRepeatCount_ + 1, config_.repetitions);

            // Reset to first segment
            currentModeIndex_ = 0;
            startMode(0);
        } else {
            // Exercise complete - log final transition and update index
            LOGF_DEBUG("Final mode transition: %zu -> %zu (%s)", currentModeIndex_, nextIndex, transitionType.c_str());
            currentModeIndex_ = nextIndex; // Update index to indicate completion
            LOG_INFO("Exercise complete: All segments finished");
        }
    } else {
        // More segments to go - log transition and start next segment
        LOGF_DEBUG("Segment transition: %zu -> %zu (%s)", currentModeIndex_, nextIndex, transitionType.c_str());
        startMode(nextIndex);
    }
}

bool ComposedExerciseCommand::shouldEndCurrentMode() {
    if (!currentMode_) return true;
    
    // Check duration
    uint32_t elapsed = millis() - modeStartTime_;
    if (elapsed >= currentMode_->max_duration_ms) {
        return true;
    }
    
    // Check if any events have been triggered
    if (endEventTriggered_) {
        return true;
    }
    
    return false;
}


void ComposedExerciseCommand::checkEndEvents() {
    if (!currentMode_) return;

    uint32_t currentTime = millis();
    uint32_t elapsed = currentTime - modeStartTime_;

    // Check each object-based end event
    for (const auto& endEvent : currentMode_->end_conditions) {
        if (endEvent.type == EndEventType::STABILITY) {
            // Check for stability using StabilityTracker (configured per segment)
            if (stabilityTracker_ && stabilityTracker_->checkStabilityAchieved()) {
                float pitchSD, rollSD, yawSD;
                stabilityTracker_->getStandardDeviations(pitchSD, rollSD, yawSD);
                LOGF_DEBUG("Stability achieved: pitch_sd=%.3f, roll_sd=%.3f after %lums",
                             pitchSD, rollSD, elapsed);

                endEventTriggered_ = true;
                triggeredEventName_ = "stability_end_event";
                break; // Only trigger the first matching event
            }
        }
        else if (endEvent.type == EndEventType::JUMP_LANDING) {
            // Check for jump landing detection (uses internally configured parameters)
            bool landingDetected = jumpLandingDetector_->checkLandingEvent();

            if (landingDetected) {
                LOGF_DEBUG("Landing detected at T%lu", elapsed);
                endEventTriggered_ = true;
                triggeredEventName_ = "jump_end_event";
                break; // Only trigger the first matching event
            }
        }
    }
}


