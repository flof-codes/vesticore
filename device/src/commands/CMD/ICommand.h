#ifndef ICOMMAND_H
#define ICOMMAND_H

#include "../../compat/ArduinoCompat.h"

class ICommand {
public:
    enum State {
        IDLE,
        RUNNING,
        PAUSED,
        COMPLETED,
        ERROR
    };
    
    virtual ~ICommand() = default;
    
    // Lifecycle methods
    virtual void execute() = 0;      // Start command execution
    virtual void update() = 0;       // Called in main loop while running
    virtual void stop() = 0;         // Force stop the command
    
    // Status methods
    virtual State getState() const = 0;
    virtual String getName() const = 0;
    virtual float getProgress() const = 0;  // 0.0 to 1.0
    
    // Results
    virtual String getResults() = 0;
    virtual bool hasResults() const = 0;
    
    // Parallel execution control
    virtual bool allowsParallelExecution() const { return false; }  // Default: exclusive execution
};

#endif // ICOMMAND_H