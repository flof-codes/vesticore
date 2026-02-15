#include "StopCommand.h"
#include "../CommandManager.h"

StopCommand::StopCommand(CommandManager* cmdManager) 
    : BaseCommand("stop"), commandManager(cmdManager) {
}

bool StopCommand::doExecute() {
    getLogger().println("Stopping commands...");

    if (commandManager) {
        commandManager->stopCurrent();
        commandManager->stopParallelByName("stats");  // Also stop periodic stats
        results = "Commands stopped";
        getLogger().println("Commands stopped");
    } else {
        results = "Error: CommandManager not available";
        getLogger().println("ERROR: CommandManager not available");
    }

    // Immediate command - complete immediately
    setCompleted();
    return true;
}

