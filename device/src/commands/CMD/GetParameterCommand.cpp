#include "GetParameterCommand.h"
#include "../../config/DeadzoneConfig.h"
#include "../../system/RateManager.h"
#include "../../system/Logger.h"
#include "../../config/HapticConfig.h"

GetParameterCommand::GetParameterCommand(const String& param, AudioGenerator* audio,
                                       TactileFeedback* tactile,
                                       LatencyBuffer<OrientationData>* latencyBuf, DataTracker* dataTrack,
                                       DeadZone* deadZonePtr, HomePositionManager* homePosMgr,
                                       BatteryMonitor* battery,
                                       RateManager* rateMgr,
                                       Metronome* metr)
    : BaseCommand("get " + param), parameter(param), audioGen(audio),
      tactileFeedback(tactile),
      latencyBuffer(latencyBuf), dataTracker(dataTrack), deadZone(deadZonePtr),
      homePositionManager(homePosMgr), batteryMonitor(battery), rateManager(rateMgr),
      metronome(metr) {
}

bool GetParameterCommand::doExecute() {
    
    if (parameter == "audio_enabled") {
        bool enabled = audioGen->isEnabled();
        result = "{\"parameter\":\"" + parameter + "\",\"value\":" + (enabled ? "true" : "false") + ",\"status\":\"success\"}";
    }
    else if (parameter == "audio_gain") {
        AudioConfig config = audioGen->getAudioConfig();
        result = "{\"parameter\":\"" + parameter + "\",\"value\":" + String(config.gain) + ",\"status\":\"success\"}";
    }
    else if (parameter == "audio") {
        return getAudioConfig();
    }
    else if (parameter == "deadzone") {
        return getDeadzoneConfig();
    }
    else if (parameter == "audio_mapping") {
        // Legacy parameter - audio mapping is no longer a single enum
        // Return error suggesting to use 'get audio' instead
        result = "{\"parameter\":\"" + parameter + "\",\"error\":\"Deprecated parameter. Use 'get audio' to retrieve full audio configuration.\",\"status\":\"error\"}";
        return false;
    }
    else if (parameter.startsWith("audio.")) {
        return getAudioField();
    }
    else if (parameter == "volume") {
        float volume = audioGen->getVolume();
        result = "{\"parameter\":\"" + parameter + "\",\"value\":" + String(volume) + ",\"status\":\"success\"}";
    }
    else if (parameter == "timing") {
        return getTimingConfig();
    }
    else if (parameter.startsWith("timing.")) {
        return getTimingField();
    }
    else if (parameter == "latency_ms") {
        if (latencyBuffer != nullptr) {
            uint32_t latency = latencyBuffer->getLatencyMs();
            result = "{\"parameter\":\"" + parameter + "\",\"value\":" + String(latency) + ",\"status\":\"success\"}";
            } else {
            result = "{\"parameter\":\"" + parameter + "\",\"error\":\"Latency buffer not initialized\",\"status\":\"error\"}";
            return false;
        }
    }
    else if (parameter == "haptic") {
        return getHapticConfig();
    }
    else if (parameter.startsWith("haptic.")) {
        return getHapticField();
    }
    else if (parameter == "home_position") {
        if (homePositionManager) {
            PitchRollYaw home = homePositionManager->getCurrentHomeOffset();
            result = "{\"parameter\":\"" + parameter + "\",\"value\":{\"pitch\":" + String(home.pitch) +
                    ",\"roll\":" + String(home.roll) + ",\"yaw\":" + String(home.yaw) + "},\"status\":\"success\"}";
        } else {
            result = "{\"parameter\":\"" + parameter + "\",\"error\":\"Home position manager not available\",\"status\":\"error\"}";
            return false;
        }
    }
    else if (parameter == "home") {
        return getHomeConfig();
    }
    else if (parameter.startsWith("home.")) {
        return getHomeField();
    }
    else if (parameter == "battery") {
        if (batteryMonitor) {
            float percentage = batteryMonitor->readPercentage();
            result = "{\"parameter\":\"" + parameter + "\",\"value\":" + String(percentage) + ",\"status\":\"success\"}";
        } else {
            result = "{\"parameter\":\"" + parameter + "\",\"error\":\"Battery monitor not available\",\"status\":\"error\"}";
            return false;
        }
    }
    else if (parameter == "all") {
        return getAllConfig();
    }
    else if (parameter == "metronome") {
        return getMetronomeConfig();
    }
    else {
        LOGF_ERROR_COMMAND("Unknown parameter: %s", parameter.c_str());
        result = "{\"parameter\":\"" + parameter + "\",\"error\":\"Unknown parameter\",\"status\":\"error\"}";
        return false;
    }
    
    // Immediate command - complete immediately with result
    setCompleted(result);
    return true;
}

// ============================================================================
// Helper functions - each has its own stack frame to avoid cumulative allocation
// ============================================================================

bool GetParameterCommand::getAudioConfig() {
    AudioConfig config = audioGen->getAudioConfig();

    StaticJsonDocument<1024> doc;
    JsonObject audioObj = doc.to<JsonObject>();
    audioObj["gain"] = config.gain;
    audioObj["smoothing_ms"] = config.smoothing_ms;

    // Frequency parameter (degree-based)
    JsonObject freqObj = audioObj.createNestedObject("frequency");
    JsonArray freqInputs = freqObj.createNestedArray("inputs");
    for (size_t i = 0; i < config.frequency.inputCount; i++) {
        const AxisInput& input = config.frequency.inputs[i];
        JsonObject inputObj = freqInputs.createNestedObject();
        inputObj["axis"] = axisTypeToString(input.axis);
        inputObj["invert"] = input.invert;
    }
    freqObj["base_hz"] = config.frequency.base_hz;
    freqObj["min_hz"] = config.frequency.min_hz;
    freqObj["max_hz"] = config.frequency.max_hz;
    freqObj["hz_per_deg"] = config.frequency.hz_per_deg;
    freqObj["curve"] = curveTypeToString(config.frequency.curve);
    freqObj["aggregation"] = aggregationTypeToString(config.frequency.aggregation);

    // Stereo balance parameter (degree-based)
    JsonObject stereoObj = audioObj.createNestedObject("stereo_balance");
    JsonArray stereoInputs = stereoObj.createNestedArray("inputs");
    for (size_t i = 0; i < config.stereo_balance.inputCount; i++) {
        const AxisInput& input = config.stereo_balance.inputs[i];
        JsonObject inputObj = stereoInputs.createNestedObject();
        inputObj["axis"] = axisTypeToString(input.axis);
        inputObj["invert"] = input.invert;
    }
    stereoObj["full_pan_deg"] = config.stereo_balance.full_pan_deg;
    stereoObj["center_behavior"] = centerBehaviorToString(config.stereo_balance.center_behavior);
    stereoObj["aggregation"] = aggregationTypeToString(config.stereo_balance.aggregation);

    // Amplitude parameter (degree-based)
    JsonObject ampObj = audioObj.createNestedObject("amplitude");
    JsonArray ampInputs = ampObj.createNestedArray("inputs");
    for (size_t i = 0; i < config.amplitude.inputCount; i++) {
        const AxisInput& input = config.amplitude.inputs[i];
        JsonObject inputObj = ampInputs.createNestedObject();
        inputObj["axis"] = axisTypeToString(input.axis);
        inputObj["invert"] = input.invert;
    }
    ampObj["base"] = config.amplitude.base;
    ampObj["saturation_deg"] = config.amplitude.saturation_deg;
    ampObj["aggregation"] = aggregationTypeToString(config.amplitude.aggregation);
    ampObj["curve"] = curveTypeToString(config.amplitude.curve);

    String audioJson;
    serializeJson(doc, audioJson);
    result = "{\"parameter\":\"" + parameter + "\",\"value\":" + audioJson + ",\"status\":\"success\"}";
    setCompleted(result);
    return true;
}

bool GetParameterCommand::getDeadzoneConfig() {
    // Return null if deadzone is completely disabled
    if (!deadZone->isEnabled()) {
        result = "{\"parameter\":\"" + parameter + "\",\"value\":null,\"status\":\"success\"}";
        setCompleted(result);
        return true;
    }

    StaticJsonDocument<512> doc;
    JsonObject root = doc.to<JsonObject>();

    DeadzoneConfig config = deadZone->getCurrentConfig();

    root["shape"] = DeadzoneConfig::shapeToString(config.shape);
    root["variance_tracking"] = DeadzoneConfig::varianceTrackingToString(config.variance_tracking);

    // Add pitch configuration
    if (config.pitch_enabled) {
        const auto& pitchCfg = config.pitch;
        JsonObject pitch = root.createNestedObject("pitch");
        pitch["enabled"] = true;
        pitch["mode"] = DeadzoneAxisConfig::modeToString(pitchCfg.mode);
        pitch["transition_ms"] = pitchCfg.transition_ms;

        if (pitchCfg.mode == DeadzoneAxisConfig::Mode::STATIC) {
            JsonObject staticCfg = pitch.createNestedObject("static");
            JsonObject sizeDeg = staticCfg.createNestedObject("size_deg");
            sizeDeg["init"] = pitchCfg.static_config.size_deg.init;
            sizeDeg["target"] = pitchCfg.static_config.size_deg.target;
        } else {
            JsonObject adaptiveCfg = pitch.createNestedObject("adaptive");
            adaptiveCfg["init_size_deg"] = pitchCfg.adaptive_config.init_size_deg;
            JsonObject sdFactor = adaptiveCfg.createNestedObject("sd_factor");
            sdFactor["init"] = pitchCfg.adaptive_config.sd_factor.init;
            sdFactor["target"] = pitchCfg.adaptive_config.sd_factor.target;
            JsonObject emaTc = adaptiveCfg.createNestedObject("ema_tc_ms");
            emaTc["init"] = pitchCfg.adaptive_config.ema_tc_ms.init;
            emaTc["target"] = pitchCfg.adaptive_config.ema_tc_ms.target;
            JsonObject bounds = adaptiveCfg.createNestedObject("size_bounds_deg");
            bounds["min"] = pitchCfg.adaptive_config.size_bounds_deg.min;
            bounds["max"] = pitchCfg.adaptive_config.size_bounds_deg.max;
        }
        pitch["currentValue"] = deadZone->getCurrentPitchDeadzone();
    } else {
        root["pitch"] = (const char*)nullptr;
    }

    // Add roll configuration
    if (config.roll_enabled) {
        const auto& rollCfg = config.roll;
        JsonObject roll = root.createNestedObject("roll");
        roll["enabled"] = true;
        roll["mode"] = DeadzoneAxisConfig::modeToString(rollCfg.mode);
        roll["transition_ms"] = rollCfg.transition_ms;

        if (rollCfg.mode == DeadzoneAxisConfig::Mode::STATIC) {
            JsonObject staticCfg = roll.createNestedObject("static");
            JsonObject sizeDeg = staticCfg.createNestedObject("size_deg");
            sizeDeg["init"] = rollCfg.static_config.size_deg.init;
            sizeDeg["target"] = rollCfg.static_config.size_deg.target;
        } else {
            JsonObject adaptiveCfg = roll.createNestedObject("adaptive");
            adaptiveCfg["init_size_deg"] = rollCfg.adaptive_config.init_size_deg;
            JsonObject sdFactor = adaptiveCfg.createNestedObject("sd_factor");
            sdFactor["init"] = rollCfg.adaptive_config.sd_factor.init;
            sdFactor["target"] = rollCfg.adaptive_config.sd_factor.target;
            JsonObject emaTc = adaptiveCfg.createNestedObject("ema_tc_ms");
            emaTc["init"] = rollCfg.adaptive_config.ema_tc_ms.init;
            emaTc["target"] = rollCfg.adaptive_config.ema_tc_ms.target;
            JsonObject bounds = adaptiveCfg.createNestedObject("size_bounds_deg");
            bounds["min"] = rollCfg.adaptive_config.size_bounds_deg.min;
            bounds["max"] = rollCfg.adaptive_config.size_bounds_deg.max;
        }
        roll["currentValue"] = deadZone->getCurrentRollDeadzone();
    } else {
        root["roll"] = (const char*)nullptr;
    }

    // Add yaw configuration
    if (config.yaw_enabled) {
        const auto& yawCfg = config.yaw;
        JsonObject yaw = root.createNestedObject("yaw");
        yaw["enabled"] = true;
        yaw["mode"] = DeadzoneAxisConfig::modeToString(yawCfg.mode);
        yaw["transition_ms"] = yawCfg.transition_ms;

        if (yawCfg.mode == DeadzoneAxisConfig::Mode::STATIC) {
            JsonObject staticCfg = yaw.createNestedObject("static");
            JsonObject sizeDeg = staticCfg.createNestedObject("size_deg");
            sizeDeg["init"] = yawCfg.static_config.size_deg.init;
            sizeDeg["target"] = yawCfg.static_config.size_deg.target;
        } else {
            JsonObject adaptiveCfg = yaw.createNestedObject("adaptive");
            adaptiveCfg["init_size_deg"] = yawCfg.adaptive_config.init_size_deg;
            JsonObject sdFactor = adaptiveCfg.createNestedObject("sd_factor");
            sdFactor["init"] = yawCfg.adaptive_config.sd_factor.init;
            sdFactor["target"] = yawCfg.adaptive_config.sd_factor.target;
            JsonObject emaTc = adaptiveCfg.createNestedObject("ema_tc_ms");
            emaTc["init"] = yawCfg.adaptive_config.ema_tc_ms.init;
            emaTc["target"] = yawCfg.adaptive_config.ema_tc_ms.target;
            JsonObject bounds = adaptiveCfg.createNestedObject("size_bounds_deg");
            bounds["min"] = yawCfg.adaptive_config.size_bounds_deg.min;
            bounds["max"] = yawCfg.adaptive_config.size_bounds_deg.max;
        }
        yaw["currentValue"] = deadZone->getCurrentYawDeadzone();
    } else {
        root["yaw"] = (const char*)nullptr;
    }

    String configJson;
    serializeJson(doc, configJson);
    result = "{\"parameter\":\"" + parameter + "\",\"value\":" + configJson + ",\"status\":\"success\"}";
    setCompleted(result);
    return true;
}

bool GetParameterCommand::getTimingConfig() {
    if (!rateManager) {
        result = "{\"parameter\":\"" + parameter + "\",\"error\":\"Rate configuration not available\",\"status\":\"error\"}";
        return false;
    }

    const TimingConfig& timing = rateManager->getCurrentTimingConfig();
    StaticJsonDocument<384> doc;
    JsonObject timingObj = doc.to<JsonObject>();
    timingObj["imu_sampling_hz"] = timing.imu_sampling_hz;
    timingObj["orientation_output_hz"] = timing.orientation_output_hz;
    timingObj["home_max_output_hz"] = timing.home_max_output_hz;
    timingObj["home_change_threshold_deg"] = timing.home_change_threshold_deg;
    timingObj["deadzone_max_output_hz"] = timing.deadzone_max_output_hz;
    timingObj["deadzone_change_threshold_deg"] = timing.deadzone_change_threshold_deg;
    timingObj["ble_live_frequency_hz"] = timing.ble_live_frequency_hz;

    String timingJson;
    serializeJson(doc, timingJson);
    result = "{\"parameter\":\"" + parameter + "\",\"value\":" + timingJson + ",\"status\":\"success\"}";
    setCompleted(result);
    return true;
}

bool GetParameterCommand::getHapticConfig() {
    if (!tactileFeedback) {
        result = "{\"parameter\":\"" + parameter + "\",\"error\":\"Haptic feedback not available\",\"status\":\"error\"}";
        return false;
    }

    if (!tactileFeedback->isEnabled()) {
        result = "{\"parameter\":\"" + parameter + "\",\"value\":null,\"status\":\"success\"}";
        setCompleted(result);
        return true;
    }

    HapticConfig config = tactileFeedback->getCurrentConfig();
    StaticJsonDocument<256> doc;
    JsonObject hapticObj = doc.to<JsonObject>();
    config.serializeToJson(hapticObj);

    String hapticJson;
    serializeJson(doc, hapticJson);
    result = "{\"parameter\":\"" + parameter + "\",\"value\":" + hapticJson + ",\"status\":\"success\"}";
    setCompleted(result);
    return true;
}

bool GetParameterCommand::getHomeConfig() {
    if (!homePositionManager) {
        result = "{\"parameter\":\"" + parameter + "\",\"error\":\"Home position manager not available\",\"status\":\"error\"}";
        return false;
    }

    const HomeConfig& config = homePositionManager->getConfig();
    StaticJsonDocument<256> doc;
    JsonObject homeObj = doc.to<JsonObject>();
    homeObj["homing_contribution_norm"] = config.homing_contribution_norm;
    homeObj["baseline_contribution_norm"] = config.baseline_contribution_norm;
    homeObj["adaptation_mode"] = HomeConfig::adaptationModeToString(config.adaptation_mode);
    homeObj["ema_tc_ms"] = config.ema_tc_ms;

    String homeJson;
    serializeJson(doc, homeJson);
    result = "{\"parameter\":\"" + parameter + "\",\"value\":" + homeJson + ",\"status\":\"success\"}";
    setCompleted(result);
    return true;
}

bool GetParameterCommand::getAllConfig() {
    StaticJsonDocument<2048> doc;
    JsonObject root = doc.to<JsonObject>();

    // Audio configuration
    if (audioGen->isEnabled()) {
        AudioConfig config = audioGen->getAudioConfig();
        JsonObject audioObj = root.createNestedObject("audio");
        audioObj["gain"] = config.gain;
        JsonObject freqObj = audioObj.createNestedObject("frequency");
        freqObj["base_hz"] = config.frequency.base_hz;
        freqObj["max_hz"] = config.frequency.max_hz;
    }

    root["volume"] = audioGen->getVolume();

    // Timing configuration
    if (rateManager) {
        const TimingConfig& timing = rateManager->getCurrentTimingConfig();
        JsonObject timingObj = root.createNestedObject("timing");
        timingObj["imu_sampling_hz"] = timing.imu_sampling_hz;
        timingObj["orientation_output_hz"] = timing.orientation_output_hz;
        timingObj["home_max_output_hz"] = timing.home_max_output_hz;
        timingObj["home_change_threshold_deg"] = timing.home_change_threshold_deg;
        timingObj["deadzone_max_output_hz"] = timing.deadzone_max_output_hz;
        timingObj["deadzone_change_threshold_deg"] = timing.deadzone_change_threshold_deg;
        timingObj["ble_live_frequency_hz"] = timing.ble_live_frequency_hz;
    }

    // Deadzone configuration
    if (deadZone->isEnabled()) {
        DeadzoneConfig dzConfig = deadZone->getCurrentConfig();
        JsonObject deadzoneObj = root.createNestedObject("deadzone");
        deadzoneObj["shape"] = DeadzoneConfig::shapeToString(dzConfig.shape);

        JsonObject pitch = deadzoneObj.createNestedObject("pitch");
        pitch["mode"] = DeadzoneAxisConfig::modeToString(dzConfig.pitch.mode);
        if (dzConfig.pitch.mode == DeadzoneAxisConfig::Mode::STATIC) {
            pitch["size_deg_init"] = dzConfig.pitch.static_config.size_deg.init;
            pitch["size_deg_target"] = dzConfig.pitch.static_config.size_deg.target;
        } else {
            pitch["init_size_deg"] = dzConfig.pitch.adaptive_config.init_size_deg;
            pitch["sd_factor_init"] = dzConfig.pitch.adaptive_config.sd_factor.init;
            pitch["sd_factor_target"] = dzConfig.pitch.adaptive_config.sd_factor.target;
        }
        pitch["currentValue"] = deadZone->getCurrentPitchDeadzone();

        JsonObject roll = deadzoneObj.createNestedObject("roll");
        roll["mode"] = DeadzoneAxisConfig::modeToString(dzConfig.roll.mode);
        if (dzConfig.roll.mode == DeadzoneAxisConfig::Mode::STATIC) {
            roll["size_deg_init"] = dzConfig.roll.static_config.size_deg.init;
            roll["size_deg_target"] = dzConfig.roll.static_config.size_deg.target;
        } else {
            roll["init_size_deg"] = dzConfig.roll.adaptive_config.init_size_deg;
            roll["sd_factor_init"] = dzConfig.roll.adaptive_config.sd_factor.init;
            roll["sd_factor_target"] = dzConfig.roll.adaptive_config.sd_factor.target;
        }
        roll["currentValue"] = deadZone->getCurrentRollDeadzone();

        JsonObject yaw = deadzoneObj.createNestedObject("yaw");
        yaw["mode"] = DeadzoneAxisConfig::modeToString(dzConfig.yaw.mode);
        if (dzConfig.yaw.mode == DeadzoneAxisConfig::Mode::STATIC) {
            yaw["size_deg_init"] = dzConfig.yaw.static_config.size_deg.init;
            yaw["size_deg_target"] = dzConfig.yaw.static_config.size_deg.target;
        } else {
            yaw["init_size_deg"] = dzConfig.yaw.adaptive_config.init_size_deg;
            yaw["sd_factor_init"] = dzConfig.yaw.adaptive_config.sd_factor.init;
            yaw["sd_factor_target"] = dzConfig.yaw.adaptive_config.sd_factor.target;
        }
        yaw["currentValue"] = deadZone->getCurrentYawDeadzone();
    } else {
        root["deadzone"] = nullptr;
    }

    if (latencyBuffer != nullptr) {
        root["latency_ms"] = latencyBuffer->getLatencyMs();
    }

    if (tactileFeedback) {
        if (tactileFeedback->isEnabled()) {
            HapticConfig hapticConfig = tactileFeedback->getCurrentConfig();
            JsonObject hapticObj = root.createNestedObject("haptic");
            hapticConfig.serializeToJson(hapticObj);
        } else {
            root["haptic"] = nullptr;
        }
    }

    if (homePositionManager) {
        PitchRollYaw home = homePositionManager->getCurrentHomeOffset();
        JsonObject homePos = root.createNestedObject("home_position");
        homePos["pitch"] = home.pitch;
        homePos["roll"] = home.roll;
        homePos["yaw"] = home.yaw;

        const HomeConfig& config = homePositionManager->getConfig();
        JsonObject homeConfig = root.createNestedObject("home");
        homeConfig["homing_contribution_norm"] = config.homing_contribution_norm;
        homeConfig["baseline_contribution_norm"] = config.baseline_contribution_norm;
        homeConfig["adaptation_mode"] = HomeConfig::adaptationModeToString(config.adaptation_mode);
        homeConfig["ema_tc_ms"] = config.ema_tc_ms;
    }

    root["status"] = "success";

    if (doc.overflowed()) {
        result = "{\"error\":\"JSON buffer overflow\",\"status\":\"error\"}";
        return false;
    }

    serializeJson(doc, result);
    setCompleted(result);
    return true;
}

bool GetParameterCommand::getMetronomeConfig() {
    if (!metronome) {
        result = "{\"parameter\":\"" + parameter + "\",\"error\":\"Metronome not available\",\"status\":\"error\"}";
        return false;
    }

    if (!metronome->isEnabled()) {
        result = "{\"parameter\":\"" + parameter + "\",\"value\":null,\"status\":\"success\"}";
        setCompleted(result);
        return true;
    }

    const MetronomeConfig& config = metronome->getCurrentConfig();
    StaticJsonDocument<512> doc;
    JsonObject metronomeObj = doc.to<JsonObject>();
    config.serializeToJson(metronomeObj);

    String metronomeJson;
    serializeJson(doc, metronomeJson);
    result = "{\"parameter\":\"" + parameter + "\",\"value\":" + metronomeJson + ",\"status\":\"success\"}";
    setCompleted(result);
    return true;
}

bool GetParameterCommand::getAudioField() {
    AudioConfig config = audioGen->getAudioConfig();

    if (parameter == "audio.frequency.base_hz") {
        result = "{\"parameter\":\"" + parameter + "\",\"value\":" + String(config.frequency.base_hz) + ",\"status\":\"success\"}";
    }
    else if (parameter == "audio.frequency.max_hz") {
        result = "{\"parameter\":\"" + parameter + "\",\"value\":" + String(config.frequency.max_hz) + ",\"status\":\"success\"}";
    }
    else if (parameter == "audio.frequency.curve") {
        result = "{\"parameter\":\"" + parameter + "\",\"value\":\"" + curveTypeToString(config.frequency.curve) + "\",\"status\":\"success\"}";
    }
    else if (parameter == "audio.gain") {
        result = "{\"parameter\":\"" + parameter + "\",\"value\":" + String(config.gain) + ",\"status\":\"success\"}";
    }
    else if (parameter == "audio.smoothing_ms") {
        result = "{\"parameter\":\"" + parameter + "\",\"value\":" + String(config.smoothing_ms) + ",\"status\":\"success\"}";
    }
    else if (parameter == "audio.stereo_balance.full_pan_deg") {
        result = "{\"parameter\":\"" + parameter + "\",\"value\":" + String(config.stereo_balance.full_pan_deg) + ",\"status\":\"success\"}";
    }
    else if (parameter == "audio.stereo_balance.center_behavior") {
        result = "{\"parameter\":\"" + parameter + "\",\"value\":\"" + centerBehaviorToString(config.stereo_balance.center_behavior) + "\",\"status\":\"success\"}";
    }
    else if (parameter == "audio.stereo_balance.aggregation") {
        result = "{\"parameter\":\"" + parameter + "\",\"value\":\"" + aggregationTypeToString(config.stereo_balance.aggregation) + "\",\"status\":\"success\"}";
    }
    else if (parameter == "audio.frequency.min_hz") {
        result = "{\"parameter\":\"" + parameter + "\",\"value\":" + String(config.frequency.min_hz) + ",\"status\":\"success\"}";
    }
    else if (parameter == "audio.frequency.hz_per_deg") {
        result = "{\"parameter\":\"" + parameter + "\",\"value\":" + String(config.frequency.hz_per_deg) + ",\"status\":\"success\"}";
    }
    else if (parameter == "audio.frequency.aggregation") {
        result = "{\"parameter\":\"" + parameter + "\",\"value\":\"" + aggregationTypeToString(config.frequency.aggregation) + "\",\"status\":\"success\"}";
    }
    else if (parameter == "audio.amplitude.base") {
        result = "{\"parameter\":\"" + parameter + "\",\"value\":" + String(config.amplitude.base) + ",\"status\":\"success\"}";
    }
    else if (parameter == "audio.amplitude.saturation_deg") {
        result = "{\"parameter\":\"" + parameter + "\",\"value\":" + String(config.amplitude.saturation_deg) + ",\"status\":\"success\"}";
    }
    else if (parameter == "audio.amplitude.aggregation") {
        result = "{\"parameter\":\"" + parameter + "\",\"value\":\"" + aggregationTypeToString(config.amplitude.aggregation) + "\",\"status\":\"success\"}";
    }
    else if (parameter == "audio.amplitude.curve") {
        result = "{\"parameter\":\"" + parameter + "\",\"value\":\"" + curveTypeToString(config.amplitude.curve) + "\",\"status\":\"success\"}";
    }
    else {
        result = "{\"parameter\":\"" + parameter + "\",\"error\":\"Unknown audio parameter\",\"status\":\"error\"}";
        return false;
    }

    setCompleted(result);
    return true;
}

bool GetParameterCommand::getTimingField() {
    if (!rateManager) {
        result = "{\"parameter\":\"" + parameter + "\",\"error\":\"Rate configuration not available\",\"status\":\"error\"}";
        return false;
    }

    const TimingConfig& timing = rateManager->getCurrentTimingConfig();

    if (parameter == "timing.imu_sampling_hz") {
        result = "{\"parameter\":\"" + parameter + "\",\"value\":" + String(timing.imu_sampling_hz) + ",\"status\":\"success\"}";
    }
    else if (parameter == "timing.orientation_output_hz") {
        result = "{\"parameter\":\"" + parameter + "\",\"value\":" + String(timing.orientation_output_hz) + ",\"status\":\"success\"}";
    }
    else if (parameter == "timing.home_max_output_hz") {
        result = "{\"parameter\":\"" + parameter + "\",\"value\":" + String(timing.home_max_output_hz) + ",\"status\":\"success\"}";
    }
    else if (parameter == "timing.home_change_threshold_deg") {
        result = "{\"parameter\":\"" + parameter + "\",\"value\":" + String(timing.home_change_threshold_deg) + ",\"status\":\"success\"}";
    }
    else if (parameter == "timing.deadzone_max_output_hz") {
        result = "{\"parameter\":\"" + parameter + "\",\"value\":" + String(timing.deadzone_max_output_hz) + ",\"status\":\"success\"}";
    }
    else if (parameter == "timing.deadzone_change_threshold_deg") {
        result = "{\"parameter\":\"" + parameter + "\",\"value\":" + String(timing.deadzone_change_threshold_deg) + ",\"status\":\"success\"}";
    }
    else if (parameter == "timing.ble_live_frequency_hz") {
        result = "{\"parameter\":\"" + parameter + "\",\"value\":" + String(timing.ble_live_frequency_hz) + ",\"status\":\"success\"}";
    }
    else {
        result = "{\"parameter\":\"" + parameter + "\",\"error\":\"Unknown timing parameter\",\"status\":\"error\"}";
        return false;
    }

    setCompleted(result);
    return true;
}

bool GetParameterCommand::getHapticField() {
    if (!tactileFeedback) {
        result = "{\"parameter\":\"" + parameter + "\",\"error\":\"Haptic feedback not available\",\"status\":\"error\"}";
        return false;
    }

    HapticConfig config = tactileFeedback->getCurrentConfig();

    if (parameter == "haptic.mode") {
        result = "{\"parameter\":\"" + parameter + "\",\"value\":\"" + HapticConfig::modeToString(config.mode) + "\",\"status\":\"success\"}";
    }
    else if (parameter == "haptic.saturation_deg") {
        result = "{\"parameter\":\"" + parameter + "\",\"value\":" + String(config.saturation_deg) + ",\"status\":\"success\"}";
    }
    else if (parameter == "haptic.max_intensity") {
        result = "{\"parameter\":\"" + parameter + "\",\"value\":" + String(config.max_intensity) + ",\"status\":\"success\"}";
    }
    else if (parameter == "haptic.input") {
        result = "{\"parameter\":\"" + parameter + "\",\"value\":\"" + HapticConfig::axisToString(config.input) + "\",\"status\":\"success\"}";
    }
    else if (parameter == "haptic.invert") {
        result = "{\"parameter\":\"" + parameter + "\",\"value\":" + (config.invert ? "true" : "false") + ",\"status\":\"success\"}";
    }
    else {
        result = "{\"parameter\":\"" + parameter + "\",\"error\":\"Unknown haptic parameter\",\"status\":\"error\"}";
        return false;
    }

    setCompleted(result);
    return true;
}

bool GetParameterCommand::getHomeField() {
    if (!homePositionManager) {
        result = "{\"parameter\":\"" + parameter + "\",\"error\":\"Home position manager not available\",\"status\":\"error\"}";
        return false;
    }

    const HomeConfig& config = homePositionManager->getConfig();

    if (parameter == "home.homing_contribution_norm") {
        result = "{\"parameter\":\"" + parameter + "\",\"value\":" + String(config.homing_contribution_norm) + ",\"status\":\"success\"}";
    }
    else if (parameter == "home.baseline_contribution_norm") {
        result = "{\"parameter\":\"" + parameter + "\",\"value\":" + String(config.baseline_contribution_norm) + ",\"status\":\"success\"}";
    }
    else if (parameter == "home.adaptation_mode") {
        result = "{\"parameter\":\"" + parameter + "\",\"value\":\"" + HomeConfig::adaptationModeToString(config.adaptation_mode) + "\",\"status\":\"success\"}";
    }
    else if (parameter == "home.ema_tc_ms") {
        result = "{\"parameter\":\"" + parameter + "\",\"value\":" + String(config.ema_tc_ms) + ",\"status\":\"success\"}";
    }
    else {
        result = "{\"parameter\":\"" + parameter + "\",\"error\":\"Unknown home parameter\",\"status\":\"error\"}";
        return false;
    }

    setCompleted(result);
    return true;
}
