#ifndef COMPOSED_EXERCISE_COMMAND_H
#define COMPOSED_EXERCISE_COMMAND_H

#include "ExerciseCommand.h"
#include "../../config/ExerciseConfig.h"
#include "../../processing/DataTracker.h"
#include "../../streaming/DataGateway.h"
#include "../../processing/LatencyBuffer.h"
#include "../../feedback/DeadZone.h"
#include "../../feedback/HomeMovementInterpolator.h"
#include "../../hardware/TactileFeedback.h"
#include "../../feedback/Metronome.h"
#include "../../processing/JumpLandingDetector.h"
#include "../../processing/StabilityTracker.h"
#include "../../storage/SettingsStorage.h"
#include "../../system/RateManager.h"
#include <memory>

/**
 * ComposedExerciseCommand executes a sequence of exercise modes based on ExerciseConfig
 */
class ComposedExerciseCommand : public ExerciseCommand {
public:
    ComposedExerciseCommand(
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
    );
    
    String getName() const override { return config_.name; }

    // Override execute to load calibration before starting exercise
    void execute() override;

protected:
    // ExerciseCommand lifecycle hooks
    void onExerciseStart() override;
    bool updateExercise() override;
    void onExerciseEnd() override;
    void completeExercise() override;
    
private:
    ExerciseConfig config_;
    size_t currentModeIndex_ = 0;  // Index within config_.modes array (0-2)
    uint8_t currentRepeatCount_ = 0;  // Track current repeat iteration
    uint32_t modeStartTime_ = 0;
    bool modeTransitionPending_ = false;
    
    // Dependencies
    DataGateway* dataGateway_;
    DataTracker* dataTracker_;  // Reference from dataGateway
    HomePositionManager* homePositionManager_;
    HomeMovementInterpolator* homeMovementInterpolator_;
    LatencyBuffer<OrientationData>* latencyBuffer_;
    DeadZone* deadZone_;
    TactileFeedback* tactileFeedback_;
    Metronome* metronome_;
    SettingsStorage* settingsStorage_;
    RateManager* rateManager_;

    // Jump landing detection for object-based events
    JumpLandingDetector* jumpLandingDetector_;

    // Stability tracking for stability end events
    StabilityTracker* stabilityTracker_;

    // Current mode state
    ExerciseSegment* currentMode_ = nullptr;
    
    // Event handling
    bool endEventTriggered_ = false;
    String triggeredEventName_;
    
    
    // Mode management
    void startMode(size_t modeIndex);
    void transitionToNextMode();
    bool shouldEndCurrentMode();
    
    // Event system
    void checkEndEvents();
};

#endif // COMPOSED_EXERCISE_COMMAND_H