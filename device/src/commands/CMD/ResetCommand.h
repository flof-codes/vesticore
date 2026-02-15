#ifndef RESET_COMMAND_H
#define RESET_COMMAND_H

#include "BaseCommand.h"

class OrientationEstimator;

class ResetCommand : public BaseCommand {
private:
    OrientationEstimator* orientationEstimator;
    
public:
    ResetCommand(OrientationEstimator* orientationEst);
    
protected:
    bool doExecute() override;
};

#endif // RESET_COMMAND_H