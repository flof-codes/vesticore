#ifndef HELP_COMMAND_H
#define HELP_COMMAND_H

#include "BaseCommand.h"

class HelpCommand : public BaseCommand {
public:
    HelpCommand();
    
protected:
    bool doExecute() override;
};

#endif // HELP_COMMAND_H