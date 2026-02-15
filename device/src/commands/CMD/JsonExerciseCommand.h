#ifndef JSON_EXERCISE_COMMAND_H
#define JSON_EXERCISE_COMMAND_H

#include "BaseCommand.h"
#include "../../config/ExerciseConfig.h"
#include "ComposedExerciseCommand.h"
#include "../../feedback/DeadZone.h"
#include "../../system/RateManager.h"
#include <memory>

/**
 * Command to receive JSON exercise configuration and execute it
 * Handles JSON parsing, validation, and exercise execution
 */
class JsonExerciseCommand : public BaseCommand {
private:
    String lastError;
    std::unique_ptr<ComposedExerciseCommand> exerciseCommand;
    ExerciseConfig config;
    
public:
    JsonExerciseCommand();
    ~JsonExerciseCommand();
    
    // Parse and start exercise from JSON
    bool setExerciseFromJSON(const String& jsonStr);
    
    // Create the exercise command with dependencies
    bool createExerciseCommand(AudioGenerator* audioGen, OrientationEstimator* orientationEstimator,
                              FeedbackLoopController* feedbackCtrl, DataGateway* dataGateway,
                              HomePositionManager* homePositionManager,
                              class HomeMovementInterpolator* homeMovementInterpolator,
                              LatencyBuffer<OrientationData>* latencyBuffer, DeadZone* deadZone,
                              TactileFeedback* tactileFeedback, Metronome* metronome,
                              JumpLandingDetector* jumpLandingDetector, class StabilityTracker* stabilityTracker,
                              class SettingsStorage* settingsStorage, class RateManager* rateManager);
    
    // Override BaseCommand methods that need custom behavior
    void update() override;
    void stop() override;
    
    String getName() const override;
    float getProgress() const override;
    
    String getResults() override;
    
    // Get last parsing/validation error
    String getLastError() const { return lastError; }
    
protected:
    bool doExecute() override;
    
    // Get parsed config
    const ExerciseConfig& getConfig() const { return config; }
};

#endif // JSON_EXERCISE_COMMAND_H