#ifndef SET_PARAMETER_COMMAND_H
#define SET_PARAMETER_COMMAND_H

#include "BaseCommand.h"
#include "../../hardware/AudioGenerator.h"
#include "../../processing/OrientationEstimator.h"
#include "../../feedback/DeadZone.h"
#include "../../hardware/TactileFeedback.h"
#include "../../processing/LatencyBuffer.h"
#include "../../streaming/DataGateway.h"
#include "../../feedback/HomePositionManager.h"
#include "../../feedback/Metronome.h"
#include <ArduinoJson.h>

class SetParameterCommand : public BaseCommand {
private:
    String parameter;
    String value;
    String result;

    AudioGenerator* audioGen;
    OrientationEstimator* orientationEst;
    DeadZone* deadZone;
    TactileFeedback* tactileFeedback;
    LatencyBuffer<OrientationData>* latencyBuffer;
    DataGateway* dataGateway;
    HomePositionManager* homePositionManager;
    Metronome* metronome;

public:
    SetParameterCommand(const String& param, const String& val,
                       AudioGenerator* audio, OrientationEstimator* orientation,
                       DeadZone* deadZone,
                       TactileFeedback* tactile, LatencyBuffer<OrientationData>* latencyBuf,
                       DataGateway* dataGwy, HomePositionManager* homePosMgr,
                       Metronome* metr);
    
    String getName() const override { return "set " + parameter; }
    String getResults() override { return result; }
    
    // Allow parallel execution for parameter setting
    bool allowsParallelExecution() const override { return true; }
    
protected:
    bool doExecute() override;

private:
    bool setAudioField();
    bool setHomeField();
    bool setHapticField();
};

#endif