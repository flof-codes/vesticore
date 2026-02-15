#include "StatusCommand.h"
#include "../CommandManager.h"

StatusCommand::StatusCommand(CommandManager* cmdManager) 
    : BaseCommand("status"), commandManager(cmdManager) {
}

bool StatusCommand::doExecute() {
    results = "\n--- CURRENT STATUS ---\n";
    
    if (commandManager) {
        results += commandManager->getCurrentStatus();
    } else {
        results += "Error: CommandManager not available";
    }
    
    // Output status to logger (for both Serial and BLE)
    getLogger().println(results);
    
    // Immediate command - complete immediately
    setCompleted();
    return true;
}

