#ifndef COMMAND_PARSER_H
#define COMMAND_PARSER_H

#include "../compat/ArduinoCompat.h"
#include "CMD/ICommand.h"

// Forward declarations
class DeviceContext;

/**
 * CommandParser is responsible for parsing string and JSON commands into executable Command objects.
 * 
 * This class separates command parsing from execution:
 * - Receives string/JSON input
 * - Creates appropriate ICommand instances
 * - Returns commands for execution by CommandManager
 * 
 * Dependencies are injected via constructor to enable command creation.
 */
class CommandParser {
private:
    // Device context containing all system components
    DeviceContext& context;

public:
    /**
     * Constructor - inject device context containing all system components
     */
    CommandParser(DeviceContext& deviceContext);

    /**
     * Parse any command (auto-detects JSON vs string) and return the corresponding Command object
     * 
     * @param command Command string (JSON or text command)
     * @return ICommand* pointer to created command, or nullptr if invalid
     */
    ICommand* parseCommand(const String& command);

    /**
     * Parse a string command and return the corresponding Command object
     * 
     * Supported commands:
     * - "calibrate" - Start IMU calibration
     * - "info" - Get system information
     * - "recording" - Start recording session
     * - "stop" - Stop current operation
     * - "home" - Set home position
     * - "reset" - Reset system
     * - "status" - Get current status
     * - "help" - Show help information
     * - "set parameter value" - Set system parameter
     * - "get parameter" - Get parameter value
     * - "start recording" - Alternative start syntax
     * 
     * @param command String command to parse
     * @return ICommand* pointer to created command, or nullptr if invalid
     */
    ICommand* parseStringCommand(const String& command);

    /**
     * Parse a JSON exercise command and return the corresponding Command object
     * 
     * @param json JSON string containing exercise configuration
     * @return ICommand* pointer to created JsonExerciseCommand, or nullptr if invalid
     */
    ICommand* parseJsonCommand(const String& json);

private:
    /**
     * Helper method to parse "set parameter value" commands
     * @param params The parameter string after "set "
     * @return ICommand* pointer to SetParameterCommand or nullptr
     */
    ICommand* parseSetCommand(const String& params);

    /**
     * Helper method to parse "get parameter" commands
     * @param parameter The parameter name to get
     * @return ICommand* pointer to GetParameterCommand or nullptr
     */
    ICommand* parseGetCommand(const String& parameter);

    /**
     * Helper method to parse "start action" commands
     * @param action The action after "start "
     * @return ICommand* pointer to appropriate command or nullptr
     */
    ICommand* parseStartCommand(const String& action);

};

#endif // COMMAND_PARSER_H