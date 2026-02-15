#ifndef COMMAND_MANAGER_H
#define COMMAND_MANAGER_H

#include "../compat/ArduinoCompat.h"
#include "CMD/ICommand.h"
#include <functional>
#include <vector>
#include "../system/Logger.h"

class CommandManager {
private:
    ICommand* currentCommand;  // Primary command (for exercises)
    std::vector<ICommand*> parallelCommands;  // For quick parameter commands
    
public:
    CommandManager();
    ~CommandManager();
    
    // Command execution
    bool executeCommand(ICommand* command);
    void update();              // Call in main loop
    void stopCurrent();
    void stopParallelByName(const String& name);  // Stop parallel commands by name
    
    // Status
    bool isBusy() const;
    String getCurrentStatus() const;
    
    // Results
    String getLastResults() const;
    bool hasResults() const;
    
private:
    void cleanup();
};

#endif // COMMAND_MANAGER_H