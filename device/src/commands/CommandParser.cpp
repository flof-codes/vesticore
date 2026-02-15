#include "CommandParser.h"
#include "../system/DeviceContext.h"
#include "../system/Logger.h"

// Command includes
#include "CMD/CalibrationCommand.h"
#include "CMD/SystemInfoCommand.h"
#include "CMD/ComposedExerciseCommand.h"
#include "CMD/JsonExerciseCommand.h"
#include "CMD/SetParameterCommand.h"
#include "CMD/GetParameterCommand.h"
#include "CMD/HelpCommand.h"
#include "CMD/StopCommand.h"
#include "CMD/StatusCommand.h"
#include "CMD/HomeCommand.h"
#include "CMD/ResetCommand.h"
#include "CMD/StatsCommand.h"

CommandParser::CommandParser(DeviceContext& deviceContext)
    : context(deviceContext)
{
}

ICommand* CommandParser::parseCommand(const String& command) {
    // Auto-detect command type and route to appropriate parser
    if (command.indexOf('{') >= 0) {
        // Contains JSON syntax - parse as JSON command
        return parseJsonCommand(command);
    } else {
        // Text command - parse as string command
        return parseStringCommand(command);
    }
}

ICommand* CommandParser::parseStringCommand(const String& command) {
    Logger& logger = Logger::getInstance();
    
    logger.printf("Parsing command: '%s'\n", command.c_str());
    
    // Find first space to separate action from parameters
    int firstSpace = command.indexOf(' ');

    // Handle calibrate command (with optional userId parameter)
    if (command == "calibrate" || command.startsWith("calibrate ")) {
        uint32_t userId = 0;  // Default to user 0
        if (firstSpace != -1) {
            String userIdStr = command.substring(firstSpace + 1);
            userIdStr.trim();
            userId = userIdStr.toInt();
            logger.printf("Calibrating for userId: %u\n", userId);
        } else {
            logger.println("Calibrating for default user (userId: 0)");
        }
        return new CalibrationCommand(&context.orientationEstimator,
                                    context.orientationEstimator.getMultiIMU(),
                                    &context.feedbackController,
                                    context.audioGenerator,
                                    context.settingsStorage,
                                    context.rateManager,
                                    userId);
    }

    if (firstSpace == -1) {
        // Single word commands
        if (command == "info") {
            return new SystemInfoCommand(&context.orientationEstimator, context.audioGenerator, context.dataGateway->getDataTracker(), &context.homePositionManager, &context.deadZone);
        }
        else if (command == "stop") {
            return new StopCommand(&context.commandManager);
        }
        else if (command == "home") {
            return new HomeCommand(&context.orientationEstimator, &context.homePositionManager, &context.downsamplingService);
        }
        else if (command == "reset") {
            return new ResetCommand(&context.orientationEstimator);
        }
        else if (command == "status") {
            return new StatusCommand(&context.commandManager);
        }
        else if (command == "help") {
            return new HelpCommand();
        }
        else if (command == "stats") {
            return new StatsCommand(context.rateManager, 0);  // One-shot mode
        }
        else {
            logger.println("Unknown command: " + command);
            return nullptr;
        }
    }
    
    // Multi-word commands
    String action = command.substring(0, firstSpace);
    String params = command.substring(firstSpace + 1);
    
    if (action == "set") {
        return parseSetCommand(params);
    }
    else if (action == "get") {
        return parseGetCommand(params);
    }
    else if (action == "start") {
        return parseStartCommand(params);
    }
    else if (action == "stats") {
        uint32_t interval = params.toInt();
        return new StatsCommand(context.rateManager, interval);  // Periodic mode
    }
    else {
        logger.println("Unknown action: " + action);
        return nullptr;
    }
}

ICommand* CommandParser::parseJsonCommand(const String& json) {
    Logger& logger = Logger::getInstance();
    
    logger.println("Processing JSON exercise command...");
    
    // Create and configure JSON exercise command
    JsonExerciseCommand* jsonCmd = new JsonExerciseCommand();
    
    if (!jsonCmd->setExerciseFromJSON(json)) {
        logger.println("ERROR: Failed to parse JSON exercise config");
        logger.println("Error: " + jsonCmd->getLastError());
        delete jsonCmd;
        return nullptr;
    }
    
    // Create the exercise command with dependencies
    if (!jsonCmd->createExerciseCommand(context.audioGenerator, &context.orientationEstimator, &context.feedbackController,
                                      context.dataGateway, &context.homePositionManager, &context.homeMovementInterpolator, &context.latencyBuffer, &context.deadZone, &context.tactileFeedback, &context.metronome, &context.jumpLandingDetector, &context.stabilityTracker, context.settingsStorage, context.rateManager)) {
        logger.println("ERROR: Failed to create exercise command");
        logger.println("Error: " + jsonCmd->getLastError());
        delete jsonCmd;
        return nullptr;
    }
    
    return jsonCmd;
}

ICommand* CommandParser::parseSetCommand(const String& params) {
    Logger& logger = Logger::getInstance();
    
    logger.println("Processing set command: " + params);
    
    // Parse "set parameter value"
    int secondSpace = params.indexOf(' ');
    if (secondSpace == -1) {
        logger.println("Set command requires parameter and value");
        return nullptr;
    }
    
    String parameter = params.substring(0, secondSpace);
    String value = params.substring(secondSpace + 1);
    
    logger.printf("Setting parameter '%s' to '%s'\n", parameter.c_str(), value.c_str());

    return new SetParameterCommand(parameter, value, context.audioGenerator, &context.orientationEstimator,
                                 &context.deadZone, &context.tactileFeedback,
                                 &context.latencyBuffer, context.dataGateway, &context.homePositionManager,
                                 &context.metronome);
}

ICommand* CommandParser::parseGetCommand(const String& parameter) {
    return new GetParameterCommand(parameter, context.audioGenerator,
                                 &context.tactileFeedback, &context.latencyBuffer, context.dataGateway->getDataTracker(), &context.deadZone, &context.homePositionManager,
                                 &context.batteryMonitor,
                                 context.rateManager,
                                 &context.metronome);
}

ICommand* CommandParser::parseStartCommand(const String& action) {
    Logger::getInstance().println("Unknown start command: " + action);
    return nullptr;
}

