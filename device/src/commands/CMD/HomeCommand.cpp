#include "HomeCommand.h"
#include "../../processing/OrientationEstimator.h"
#include "../../feedback/HomePositionManager.h"
#include "../../processing/DownsamplingService.h"

HomeCommand::HomeCommand(OrientationEstimator* orientationEst, HomePositionManager* homePosMgr, DownsamplingService* downsampling) 
    : BaseCommand("home"), orientationEstimator(orientationEst), homePositionManager(homePosMgr), downsamplingService(downsampling) {
}

bool HomeCommand::doExecute() {
    if (orientationEstimator && orientationEstimator->isReady() && homePositionManager && downsamplingService) {
        DownsampledData downsampledData = downsamplingService->getLastDownsampledSample();
        homePositionManager->triggerHomingEvent(downsampledData.orientation.pitch, downsampledData.orientation.roll, downsampledData.orientation.yaw);
        results = "Home position updated via homing event";
        getLogger().println("Homing event triggered (using downsampled sample with configured weighting)");
        setCompleted();
        return true;
    } else {
        results = "Cannot set home - system not ready. Please calibrate first.";
        getLogger().println("WARNING: Cannot set home - system not ready");
        return false;
    }
}

