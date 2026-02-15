#ifndef SYSTEM_INFO_COMMAND_H
#define SYSTEM_INFO_COMMAND_H

#include "BaseCommand.h"
#include "../../processing/OrientationEstimator.h"
#include "../../hardware/AudioGenerator.h"
#include "../../processing/DataTracker.h"
#include "../../feedback/HomePositionManager.h"
#include "../../feedback/DeadZone.h"

class SystemInfoCommand : public BaseCommand {
private:
    OrientationEstimator* orientationEstimator;
    AudioGenerator* audioGenerator;
    DataTracker* dataTracker;
    HomePositionManager* homePositionManager;
    DeadZone* deadZone;
    
public:
    SystemInfoCommand(OrientationEstimator* estimator, AudioGenerator* audio, DataTracker* tracker, HomePositionManager* homePosMgr, DeadZone* deadZone);
    
protected:
    bool doExecute() override;
    
private:
    void collectSystemInfo();
    bool checkIMUHealth(int imuNumber);
};

#endif // SYSTEM_INFO_COMMAND_H