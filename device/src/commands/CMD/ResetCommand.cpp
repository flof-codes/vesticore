#include "ResetCommand.h"
#include "../../processing/OrientationEstimator.h"

ResetCommand::ResetCommand(OrientationEstimator* orientationEst) 
    : BaseCommand("reset"), orientationEstimator(orientationEst) {
}

bool ResetCommand::doExecute() {
    if (orientationEstimator) {
        orientationEstimator->reset();
        results = "System reset completed - please calibrate again";
        getLogger().println("System reset - please calibrate again");
        setCompleted();
        return true;
    } else {
        results = "Error: OrientationEstimator not available";
        getLogger().println("ERROR: OrientationEstimator not available");
        return false;
    }
}

