#include "CommandManager.h"

CommandManager::CommandManager() : currentCommand(nullptr) {
}

CommandManager::~CommandManager() {
    cleanup();
}

bool CommandManager::executeCommand(ICommand* command) {
    // Check if this command allows parallel execution
    if (command->allowsParallelExecution()) {
        // Execute immediately for parameter commands
        command->execute();
        
        // If it completed immediately, clean it up
        if (command->getState() == ICommand::COMPLETED ||
            command->getState() == ICommand::ERROR) {
            // Output results as raw JSON (no prefix) for app parsing
            if (command->hasResults()) {
                Logger::getInstance().println(command->getResults());
            }
            delete command;
        } else {
            // Add to parallel commands for tracking
            parallelCommands.push_back(command);
        }
        return true;
    }
    
    // For exclusive commands, check if busy
    if (isBusy()) {
        LOG_ERROR("ERROR: Command already running");
        return false;
    }
    
    currentCommand = command;
    currentCommand->execute();
    return true;
}

void CommandManager::update() {
    // Update primary command
    if (currentCommand && currentCommand->getState() == ICommand::RUNNING) {
        currentCommand->update();
        
        // Check if command completed
        if (currentCommand->getState() == ICommand::COMPLETED || 
            currentCommand->getState() == ICommand::ERROR) {
            // Command finished - clean it up immediately to prevent "busy" state
            delete currentCommand;
            currentCommand = nullptr;
        }
    }
    
    // Update and clean up parallel commands
    for (auto it = parallelCommands.begin(); it != parallelCommands.end();) {
        ICommand* cmd = *it;
        if (cmd->getState() == ICommand::RUNNING) {
            cmd->update();
        }
        
        // Clean up completed parallel commands
        if (cmd->getState() == ICommand::COMPLETED ||
            cmd->getState() == ICommand::ERROR) {
            // Output results as raw JSON (no prefix) for app parsing
            if (cmd->hasResults()) {
                Logger::getInstance().println(cmd->getResults());
            }
            delete cmd;
            it = parallelCommands.erase(it);
        } else {
            ++it;
        }
    }
}

void CommandManager::stopCurrent() {
    if (currentCommand) {
        currentCommand->stop();
    }
}

void CommandManager::stopParallelByName(const String& name) {
    for (ICommand* cmd : parallelCommands) {
        if (cmd->getName() == name && cmd->getState() == ICommand::RUNNING) {
            cmd->stop();
        }
    }
}

bool CommandManager::isBusy() const {
    return currentCommand && currentCommand->getState() == ICommand::RUNNING;
}

String CommandManager::getCurrentStatus() const {
    if (!currentCommand) {
        return "IDLE:No command";
    }
    
    String status;
    switch (currentCommand->getState()) {
        case ICommand::IDLE:
            status = "IDLE:";
            break;
        case ICommand::RUNNING:
            status = "RUNNING:";
            break;
        case ICommand::PAUSED:
            status = "PAUSED:";
            break;
        case ICommand::COMPLETED:
            status = "COMPLETED:";
            break;
        case ICommand::ERROR:
            status = "ERROR:";
            break;
    }
    
    status += currentCommand->getName();
    
    if (currentCommand->getState() == ICommand::RUNNING) {
        status += ",";
        status += String(currentCommand->getProgress(), 2);
    }
    
    return status;
}

String CommandManager::getLastResults() const {
    if (currentCommand && currentCommand->hasResults()) {
        return currentCommand->getResults();
    }
    return "NO_RESULTS";
}

bool CommandManager::hasResults() const {
    return currentCommand && currentCommand->hasResults();
}

void CommandManager::cleanup() {
    if (currentCommand) {
        if (currentCommand->getState() == ICommand::RUNNING) {
            currentCommand->stop();
        }
        delete currentCommand;
        currentCommand = nullptr;
    }
    
    // Clean up parallel commands
    for (ICommand* cmd : parallelCommands) {
        if (cmd->getState() == ICommand::RUNNING) {
            cmd->stop();
        }
        delete cmd;
    }
    parallelCommands.clear();
}