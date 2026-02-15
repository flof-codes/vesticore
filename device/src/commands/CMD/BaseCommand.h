#ifndef BASE_COMMAND_H
#define BASE_COMMAND_H

#include "ICommand.h"
#include "../../system/Logger.h"

/**
 * BaseCommand provides common functionality for all commands to eliminate boilerplate code.
 * Uses template method pattern to standardize execution flow while allowing customization.
 */
class BaseCommand : public ICommand {
protected:
    State state;
    String results;
    String commandName;
    
public:
    BaseCommand(const String& name) 
        : state(IDLE), commandName(name) {}
    
    virtual ~BaseCommand() = default;
    
    // Common implementations from ICommand interface
    State getState() const override { return state; }
    String getName() const override { return commandName; }
    String getResults() override { return results; }
    bool hasResults() const override { return !results.isEmpty(); }
    
    // Default progress implementation - can be overridden
    float getProgress() const override { 
        switch(state) {
            case IDLE: return 0.0f;
            case RUNNING: return 0.5f;  // Can be overridden for custom progress
            case COMPLETED: return 1.0f;
            case ERROR: return 0.0f;
            default: return 0.0f;
        }
    }
    
    // Template method pattern for execution flow
    // Can be overridden by complex commands like ExerciseCommand
    void execute() override {
        if (state != IDLE) return;

        if (doExecute()) {
            // doExecute() succeeded - only set to RUNNING if not already completed
            // Some commands complete synchronously in doExecute()
            if (state != COMPLETED) {
                state = RUNNING;
            }
        } else {
            // doExecute() failed - set to ERROR
            state = ERROR;
        }
    }
    
    // Default implementations for update and stop - can be overridden
    void update() override {
        // Most simple commands don't need update logic
    }
    
    void stop() override {
        if (state == RUNNING) {
            state = COMPLETED;
        }
    }
    
protected:
    // Derived classes implement this instead of execute()
    virtual bool doExecute() = 0;
    
    // Helper methods for common operations
    void setCompleted(const String& result = "") {
        state = COMPLETED;
        if (!result.isEmpty()) {
            results = result;
        }
    }
    
    void setError(const String& error) {
        state = ERROR;
        results = error;
    }
    
    void setRunning() {
        state = RUNNING;
    }
    
    void appendResult(const String& text) {
        results += text;
    }
    
    // Convenient logger access
    Logger& getLogger() {
        return Logger::getInstance();
    }
};

#endif // BASE_COMMAND_H