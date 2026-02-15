#include "HelpCommand.h"

HelpCommand::HelpCommand() : BaseCommand("help") {
}

bool HelpCommand::doExecute() {
    // Generate help text with full word commands only
    results = "\n=== COMMAND HELP ===\n";
    results += "BASIC COMMANDS:\n";
    results += "  calibrate       - Start IMU calibration (keep stationary)\n";
    results += "  info           - Show system information\n";
    results += "  recording      - Start 10s recording session\n";
    results += "  stop           - Stop current operation\n";
    results += "  home           - Set home position\n";
    results += "  reset          - Reset system\n";
    results += "  status         - Print current status\n";
    results += "  help           - Show this help\n";
    results += "\nPARAMETER COMMANDS:\n";
    results += "  set <parameter> <value> - Set system parameter\n";
    results += "  get <parameter>         - Get parameter value\n";
    results += "  get all                 - Get all parameters as JSON\n";
    results += "\nCONFIGURABLE PARAMETERS:\n";
    results += "  audio            (JSON) - Nested audio config {mapping,gain} or null\n";
    results += "  audio_enabled    (true/false) - Enable/disable audio feedback\n";
    results += "  audio_gain       (0-10) - Audio gain multiplier\n";
    results += "  audio_mapping    (linear/circular/binary) - Audio mapping\n";
    results += "  deadzone         (JSON) - Advanced deadzone configuration\n";
    results += "  volume           (0.0-1.0) - Master audio volume\n";
    results += "  home_position    (set) - Set current orientation as home\n";
    results += "  latency_ms       (0-1000) - Audio feedback delay\n";
    results += "  haptic           (JSON) - Haptic config {mode,input,saturation_deg,max_intensity} or null\n";
    results += "  haptic.mode      (linear/binary) - Haptic feedback mode\n";
    results += "  haptic.saturation_deg (1.0-45.0) - Angle for full intensity\n";
    results += "  haptic.max_intensity (0.0-1.0) - Maximum haptic intensity\n";
    results += "\nAUDIO CONFIG EXAMPLES:\n";
    results += "  set audio {\"mapping\":\"linear\",\"gain\":1.5}\n";
    results += "  set audio null  (to disable audio)\n";
    results += "\nDEADZONE CONFIG FORMAT:\n";
    results += "  {\"shape\":\"rectangular\",\n";
    results += "   \"pitch\":{\"strategy\":\"static\",\"size_deg\":{\"start\":5}},\n";
    results += "   \"roll\":{\"strategy\":\"static\",\"size_deg\":{\"start\":5}}}\n";
    results += "\nSTREAMING COMMANDS:\n";
    results += "  stream config <type> <mode> - Configure data streams\n";
    results += "  stream status               - Show streaming configuration\n";
    results += "\nBUTTON CONTROLS:\n";
    results += "  HOME button    - Set home position\n";
    results += "  SENS button    - Cycle sensitivity (1-5)\n";
    results += "  Volume knob    - Adjust audio volume\n";
    results += "==================\n";
    
    // Output help text to logger (for both Serial and BLE)
    getLogger().println(results);
    
    // Immediate command - complete immediately
    setCompleted();
    return true;
}

