#ifndef MOCK_COMMANDS_H
#define MOCK_COMMANDS_H

#ifdef UNIT_TEST_BUILD
#include "ArduinoMock.h"
#else
#include <Arduino.h>
#endif

// Mock ICommand interface for testing
class MockICommand {
public:
    enum State {
        IDLE,
        RUNNING,
        PAUSED,
        COMPLETED,
        ERROR
    };
    
protected:
    State currentState;
    String name;
    float progress;
    String results;
    bool allowsParallel;
    bool hasResultsFlag;
    uint32_t executionStartTime;
    uint32_t executionDuration;
    
public:
    MockICommand(const String& commandName, bool parallel = false, uint32_t durationMs = 1000) 
        : currentState(IDLE), name(commandName), progress(0.0f), allowsParallel(parallel),
          hasResultsFlag(false), executionStartTime(0), executionDuration(durationMs) {}
    
    virtual ~MockICommand() = default;
    
    // Core ICommand interface
    virtual void execute() {
        currentState = RUNNING;
        progress = 0.0f;
        hasResultsFlag = false;
        executionStartTime = millis();
    }
    
    virtual void update() {
        if (currentState == RUNNING) {
            uint32_t elapsed = millis() - executionStartTime;
            progress = (float)elapsed / executionDuration;
            
            if (progress >= 1.0f) {
                progress = 1.0f;
                currentState = COMPLETED;
                results = name + " completed successfully";
                hasResultsFlag = true;
            }
        }
    }
    
    virtual void stop() {
        if (currentState == RUNNING) {
            currentState = COMPLETED;
            progress = (float)(millis() - executionStartTime) / executionDuration;
            results = name + " stopped at " + String(progress * 100) + "%";
            hasResultsFlag = true;
        }
    }
    
    virtual State getState() const { return currentState; }
    virtual String getName() const { return name; }
    virtual float getProgress() const { return progress; }
    virtual String getResults() { return results; }
    virtual bool hasResults() const { return hasResultsFlag; }
    virtual bool allowsParallelExecution() const { return allowsParallel; }
    
    // Test utilities
    void setProgress(float p) { progress = p; }
    void setState(State s) { currentState = s; }
    void setResults(const String& r) { results = r; hasResultsFlag = true; }
    void simulateError() { currentState = ERROR; results = name + " failed"; hasResultsFlag = true; }
    void setExecutionDuration(uint32_t ms) { executionDuration = ms; }
};

// Mock command that always fails
class MockFailingCommand : public MockICommand {
public:
    MockFailingCommand(const String& commandName = "failing_command") 
        : MockICommand(commandName, false, 100) {}
    
    void execute() override {
        currentState = ERROR;
        progress = 0.0f;
        results = "Simulated failure in " + name;
        hasResultsFlag = true;
    }
    
    void update() override {
        // Do nothing - stay in error state
    }
};

// Mock long-running command for async testing
class MockAsyncCommand : public MockICommand {
protected:
    uint32_t updateCounter;
    uint32_t maxUpdates;
    
public:
    MockAsyncCommand(const String& commandName = "async_command", uint32_t totalUpdates = 10) 
        : MockICommand(commandName, false, totalUpdates * 100), updateCounter(0), maxUpdates(totalUpdates) {}
    
    void execute() override {
        MockICommand::execute();
        updateCounter = 0;
    }
    
    void update() override {
        if (currentState == RUNNING) {
            updateCounter++;
            progress = (float)updateCounter / maxUpdates;
            
            if (updateCounter >= maxUpdates) {
                currentState = COMPLETED;
                progress = 1.0f;
                results = name + " completed after " + String((int)updateCounter) + " updates";
                hasResultsFlag = true;
            }
        }
    }
    
    uint32_t getUpdateCount() const { return updateCounter; }
};

// Mock parallel command for testing concurrent execution
class MockParallelCommand : public MockICommand {
public:
    MockParallelCommand(const String& commandName = "parallel_command") 
        : MockICommand(commandName, true, 500) {}
    
    void execute() override {
        // Parallel commands execute immediately
        currentState = COMPLETED;
        progress = 1.0f;
        results = name + " executed in parallel";
        hasResultsFlag = true;
    }
    
    void update() override {
        // No updates needed for immediate execution
    }
};

// Mock parameter command for testing parameter operations
class MockParameterCommand : public MockICommand {
protected:
    String parameter;
    String value;
    bool isSet;
    
public:
    MockParameterCommand(const String& param, const String& val = "", bool isSetOperation = true) 
        : MockICommand(isSetOperation ? ("set_" + param) : ("get_" + param), true, 50),
          parameter(param), value(val), isSet(isSetOperation) {}
    
    void execute() override {
        currentState = COMPLETED;
        progress = 1.0f;
        
        if (isSet) {
            results = "Set " + parameter + " to " + value;
        } else {
            results = "Get " + parameter + ": current value";
        }
        hasResultsFlag = true;
    }
    
    String getParameter() const { return parameter; }
    String getValue() const { return value; }
    bool isSetOperation() const { return isSet; }
};

// Mock exercise command for testing exercise operations
class MockExerciseCommand : public MockICommand {
protected:
    uint32_t phases;
    uint32_t currentPhase;
    
public:
    MockExerciseCommand(const String& exerciseType = "test_exercise", uint32_t numPhases = 3) 
        : MockICommand(exerciseType, false, numPhases * 1000), phases(numPhases), currentPhase(0) {}
    
    void execute() override {
        MockICommand::execute();
        currentPhase = 0;
    }
    
    void update() override {
        if (currentState == RUNNING) {
            uint32_t elapsed = millis() - executionStartTime;
            uint32_t phaseTime = executionDuration / phases;
            
            currentPhase = elapsed / phaseTime;
            progress = (float)elapsed / executionDuration;
            
            if (currentPhase >= phases) {
                currentState = COMPLETED;
                progress = 1.0f;
                results = name + " completed all " + String((int)phases) + " phases";
                hasResultsFlag = true;
            }
        }
    }
    
    uint32_t getCurrentPhase() const { return currentPhase; }
    uint32_t getTotalPhases() const { return phases; }
};

#endif // MOCK_COMMANDS_H