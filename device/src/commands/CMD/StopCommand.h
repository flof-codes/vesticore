#ifndef STOP_COMMAND_H
#define STOP_COMMAND_H

#include "BaseCommand.h"

class CommandManager;

class StopCommand : public BaseCommand {
private:
    CommandManager* commandManager;
    
public:
    StopCommand(CommandManager* cmdManager);
    
    bool allowsParallelExecution() const override { return true; }
    
protected:
    bool doExecute() override;
};

#endif // STOP_COMMAND_H