#ifndef DEVICE_CONTEXT_H
#define DEVICE_CONTEXT_H

#include "../compat/ArduinoCompat.h"
#include "../config/config.h"
#include "PinConfig.h"
#include "../processing/OrientationEstimator.h"
#include "../hardware/AudioGenerator.h"
#include "../commands/CommandManager.h"
#include "../hardware/BleService.h"
#include "../processing/DataTracker.h"
#include "../streaming/DataGateway.h"
#include "../processing/DownsamplingService.h"
#include "TimingTracker.h"
#include "../processing/LatencyBuffer.h"
#include "../feedback/DeadZone.h"
#include "../hardware/TactileFeedback.h"
#include "FeedbackLoopController.h"
#include "../feedback/Metronome.h"
#include "../feedback/HomePositionManager.h"
#include "../feedback/HomeMovementInterpolator.h"
#include "../processing/JumpLandingDetector.h"
#include "../processing/StabilityTracker.h"
#include "../storage/SettingsStorage.h"
#include "../hardware/BatteryMonitor.h"
#include "RateManager.h"

// Forward declarations
class CommandParser;
class ICommand;

/**
 * DeviceContext contains all the core system components and manages their lifecycle.
 * This eliminates the need for CommandParser and other classes to have many dependencies.
 */
class DeviceContext {
public:
    // Core system components
    OrientationEstimator orientationEstimator;
    DeadZone deadZone;
    HomePositionManager homePositionManager;
    AudioGenerator* audioGenerator;
    CommandManager commandManager;
    BleService bleService;
    DataGateway* dataGateway;  // DataGateway owns DataTracker and MetadataService
    DownsamplingService downsamplingService;  // Separate service for explicit data flow
    TactileFeedback tactileFeedback;
    LatencyBuffer<OrientationData> latencyBuffer;
    FeedbackLoopController feedbackController;
    Metronome metronome;
    HomeMovementInterpolator homeMovementInterpolator;
    JumpLandingDetector jumpLandingDetector;
    StabilityTracker stabilityTracker;
    SettingsStorage* settingsStorage;
    BatteryMonitor batteryMonitor;
    RateManager* rateManager;

    // Command system
    CommandParser* commandParser = nullptr;
    ICommand* activeCommand = nullptr;

    // Constants from PinConfig.h
    static const int STATUS_LED = PIN_STATUS_LED;
    
public:
    DeviceContext();
    ~DeviceContext();
    
    // Initialization methods (called explicitly from main.cpp)
    void initializeLogger();
    bool initializeAudioGenerator();
    bool initializeDualIMU();
    void initializeTactileFeedback();
    bool initializeBleService();
    bool initializeCommandParser();
    void initializeBatteryMonitor();
    
private:
    // No private methods needed for pure dependency container
};

#endif // DEVICE_CONTEXT_H