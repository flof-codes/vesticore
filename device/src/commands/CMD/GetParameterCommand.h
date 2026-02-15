#ifndef GET_PARAMETER_COMMAND_H
#define GET_PARAMETER_COMMAND_H

#include "BaseCommand.h"
#include "../../hardware/AudioGenerator.h"
#include "../../hardware/TactileFeedback.h"
#include "../../processing/LatencyBuffer.h"
#include "../../processing/DataTracker.h"
#include "../../feedback/DeadZone.h"
#include "../../feedback/HomePositionManager.h"
#include "../../feedback/Metronome.h"
#include "../../hardware/BatteryMonitor.h"
#include <ArduinoJson.h>
#include <atomic>

// Forward declaration
class RateManager;

class GetParameterCommand : public BaseCommand {
private:
    String parameter;
    String result;

    AudioGenerator* audioGen;
    TactileFeedback* tactileFeedback;
    LatencyBuffer<OrientationData>* latencyBuffer;
    DataTracker* dataTracker;
    DeadZone* deadZone;
    HomePositionManager* homePositionManager;
    BatteryMonitor* batteryMonitor;
    RateManager* rateManager;
    Metronome* metronome;

public:
    GetParameterCommand(const String& param, AudioGenerator* audio,
                       TactileFeedback* tactile,
                       LatencyBuffer<OrientationData>* latencyBuf, DataTracker* dataTrack,
                       DeadZone* deadZone, HomePositionManager* homePosMgr,
                       BatteryMonitor* battery,
                       RateManager* rateMgr,
                       Metronome* metr);
    
    String getName() const override { return "get " + parameter; }
    String getResults() override { return result; }
    
    // Allow parallel execution for parameter getting
    bool allowsParallelExecution() const override { return true; }
    
protected:
    bool doExecute() override;

private:
    // Helper functions to reduce stack usage in doExecute()
    // Each function has its own stack frame, avoiding cumulative StaticJsonDocument allocation
    bool getAudioConfig();
    bool getDeadzoneConfig();
    bool getTimingConfig();
    bool getHapticConfig();
    bool getHomeConfig();
    bool getAllConfig();
    bool getMetronomeConfig();
    bool getAudioField();
    bool getTimingField();
    bool getHapticField();
    bool getHomeField();
};

#endif