#ifndef STATUS_COMMAND_H
#define STATUS_COMMAND_H

#include "BaseCommand.h"

class CommandManager;

class StatusCommand : public BaseCommand {
private:
    CommandManager* commandManager;
    
public:
    StatusCommand(CommandManager* cmdManager);
    
protected:
    bool doExecute() override;
};

#endif // STATUS_COMMAND_H