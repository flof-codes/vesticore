#ifndef HOME_COMMAND_H
#define HOME_COMMAND_H

#include "BaseCommand.h"

class OrientationEstimator;
class HomePositionManager;
class DownsamplingService;

class HomeCommand : public BaseCommand {
private:
    OrientationEstimator* orientationEstimator;
    HomePositionManager* homePositionManager;
    DownsamplingService* downsamplingService;
    
public:
    HomeCommand(OrientationEstimator* orientationEst, HomePositionManager* homePosMgr, DownsamplingService* downsampling);
    
protected:
    bool doExecute() override;
};

#endif // HOME_COMMAND_H