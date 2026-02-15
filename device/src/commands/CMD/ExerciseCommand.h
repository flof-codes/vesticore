#ifndef EXERCISE_COMMAND_H
#define EXERCISE_COMMAND_H

#include "BaseCommand.h"
#include "../../processing/OrientationEstimator.h"
#include "../../processing/DataTracker.h"
#include "../../streaming/DataGateway.h"
#include "../../streaming/StreamMode.h"
#include "../../hardware/AudioGenerator.h"
#include "../../system/Logger.h"
#include "../../system/FeedbackLoopController.h"
#include "../../processing/LatencyBuffer.h"
#include "../../feedback/HomePositionManager.h"
#include <map>

/**
 * Abstract base class for exercise commands that follow a standard pattern:
 * 1. Optional countdown phase with beeps
 * 2. Set home position at start
 * 3. Track orientation data during exercise
 * 4. Optional completion beep
 * 5. Send tracked data over serial
 * 
 * Audio feedback is optional - if audioGen is provided, beeping functions are available
 */
class ExerciseCommand : public BaseCommand {
protected:
    // Exercise phase states (integrates beeping and exercise phases)
    enum class ExercisePhase {
        COUNTDOWN,
        COUNTDOWN_BEEP_SINGLE,
        START_BEEP_DOUBLE_FIRST,
        START_BEEP_DOUBLE_GAP, 
        START_BEEP_DOUBLE_SECOND,
        EXERCISE,
        COMPLETION_BEEP,
        DATA_SENDING,
        FINISHED
    };
    // Common timing constants (using defaults from config.h)
    static constexpr uint32_t BEEP_INTERVAL_MS = 1000;              // 1 second between countdown beeps
    static constexpr float BEEP_FREQUENCY = 440.0f;                 // A4 note
    static constexpr float BEEP_AMPLITUDE = 0.3f;
    static constexpr uint32_t SINGLE_BEEP_DURATION_MS = 150;
    static constexpr uint32_t DOUBLE_BEEP_GAP_MS = 80;
    
    // Core components
    OrientationEstimator* orientationEstimator;
    AudioGenerator* audioGen;  // Optional - can be nullptr
    FeedbackLoopController* feedbackController;
    DataGateway* dataGateway;  // NEW: Manages all streaming
    DataTracker* dataTracker;  // Reference to DataTracker inside StreamingManager
    HomePositionManager* homePositionManager;
    StreamMode outputMode;
    
    // State management - using BaseCommand's state
    uint32_t startTime;
    uint32_t exerciseStartTime;
    uint32_t exerciseDurationMs;
    uint32_t countdownDurationMs;
    
    // Exercise phase management
    ExercisePhase exercisePhase;
    uint32_t lastBeepTime;
    uint32_t beepCount;
    uint32_t beepStartTime;
    

    Logger& logger = Logger::getInstance();

    
    // Orientation update tracking
    uint32_t lastProcessedUpdateCounter;
    
public:
    /**
     * Constructor
     * @param estimator Orientation estimator instance (required)
     * @param audio Audio generator instance (optional, can be nullptr)
     * @param feedbackCtrl Feedback loop controller instance (required)
     * @param streamingMgr Streaming manager instance (required)
     * @param homePosMgr Home position manager instance (required)
     * @param durationMs Exercise duration in milliseconds
     * @param countdownMs Countdown duration in milliseconds (0 = no countdown)
     * @param outputMode Data output mode (BATCH, LIVE, or HYBRID)
     */
    ExerciseCommand(OrientationEstimator* estimator, AudioGenerator* audio, 
                    FeedbackLoopController* feedbackCtrl, DataGateway* dataGwy,
                    HomePositionManager* homePosMgr,
                    uint32_t durationMs, uint32_t countdownMs = SYSTEM_DEFAULT_COUNTDOWN_DURATION_MS,
                    const StreamMode& outputMode = StreamMode::liveOnly());
    
    
    /**
     * Destructor
     */
    virtual ~ExerciseCommand();
    
    // ICommand implementation
    void execute() override;
    void update() override;
    void stop() override;
    // BaseCommand provides getState() implementation
    float getProgress() const override;
    String getResults() override;
    // BaseCommand provides hasResults() implementation
    
    // Pure virtual methods that derived classes must implement
    virtual String getName() const override = 0;
    
protected:
    // ExerciseCommand overrides execute() completely, so doExecute() is not used
    bool doExecute() override { return true; }
    // Exercise lifecycle hooks for derived classes
    
    /**
     * Called once when exercise starts (after countdown)
     * Base implementation starts HomePositionManager exercise tracking
     * Derived classes can override and call the base implementation
     */
    virtual void onExerciseStart();
    
    /**
     * Called during the exercise phase to perform exercise-specific updates
     * Default implementation collects orientation data
     * @return true to continue exercise, false to end it early
     */
    virtual bool updateExercise();
    
    /**
     * Called once when exercise ends (before completion beep)
     * Base implementation stops HomePositionManager exercise tracking
     * Derived classes can override and call the base implementation
     */
    virtual void onExerciseEnd();
    
    // Beeping functions (only work if audioGen is provided)
    
    /**
     * Play a simple beep
     */
    void startBeep();
    
    /**
     * Stop current beep and restore audio state
     */
    void stopBeep();
    
    
    virtual void completeExercise();
    
private:
};

#endif // EXERCISE_COMMAND_H