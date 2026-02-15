#include "SetParameterCommand.h"
#include "../../config/DeadzoneConfig.h"
#include "../../system/Logger.h"
#include "../../config/HapticConfig.h"

SetParameterCommand::SetParameterCommand(const String& param, const String& val,
                                       AudioGenerator* audio, OrientationEstimator* orientation,
                                       DeadZone* deadZoneService,
                                       TactileFeedback* tactile, LatencyBuffer<OrientationData>* latencyBuf,
                                       DataGateway* dataGwy, HomePositionManager* homePosMgr,
                                       Metronome* metr)
    : BaseCommand("set " + param), parameter(param), value(val), audioGen(audio), orientationEst(orientation),
      deadZone(deadZoneService), tactileFeedback(tactile),
      latencyBuffer(latencyBuf), dataGateway(dataGwy), homePositionManager(homePosMgr), metronome(metr) {
}

bool SetParameterCommand::doExecute() {

    if (parameter == "audio_gain") {
        // Block audio config changes during exercise (thread safety)
        if (dataGateway && dataGateway->isExerciseActive()) {
            result = "{\"parameter\":\"" + parameter + "\",\"error\":\"Cannot modify audio config during exercise\",\"status\":\"error\"}";
            return false;
        }
        float gain = value.toFloat();
        if (gain > 0 && gain <= 10.0) {
            // Set input sensitivity gain in AudioGenerator
            audioGen->setGain(gain);
            result = "{\"parameter\":\"" + parameter + "\",\"value\":" + String(gain) + ",\"status\":\"success\"}";
            } else {
            result = "{\"parameter\":\"" + parameter + "\",\"error\":\"Invalid audio_gain range (0-10.0)\",\"status\":\"error\"}";
            return false;
        }
    }
    else if (parameter == "deadzone") {
        // Handle null to disable deadzone
        if (value == "null" || value.isEmpty()) {
            deadZone->applyConfig(nullptr);
            result = "{\"parameter\":\"" + parameter + "\",\"value\":null,\"status\":\"success\"}";
        } else {
            // Parse JSON deadzone configuration using DeadzoneConfig::parseFromJson()
            StaticJsonDocument<512> doc;
            DeserializationError error = deserializeJson(doc, value.c_str());

            if (error) {
                result = "{\"parameter\":\"" + parameter + "\",\"error\":\"Invalid JSON: " + String(error.c_str()) + "\",\"status\":\"error\"}";
                return false;
            }

            DeadzoneConfig config;
            if (!config.parseFromJson(doc.as<JsonObjectConst>())) {
                result = "{\"parameter\":\"" + parameter + "\",\"error\":\"Invalid deadzone configuration\",\"status\":\"error\"}";
                return false;
            }

            deadZone->applyConfig(&config);
            result = "{\"parameter\":\"" + parameter + "\",\"status\":\"success\"}";
        }
    }
    else if (parameter == "audio_mapping") {
        // Legacy parameter - audio mapping is no longer a single enum
        result = "{\"parameter\":\"" + parameter + "\",\"error\":\"Deprecated parameter. Use 'set audio' with full configuration JSON.\",\"status\":\"error\"}";
        return false;
    }
    else if (parameter == "audio") {
        // Block audio config changes during exercise (thread safety - avoids concurrent access)
        if (dataGateway && dataGateway->isExerciseActive()) {
            result = "{\"parameter\":\"" + parameter + "\",\"error\":\"Cannot modify audio config during exercise\",\"status\":\"error\"}";
            return false;
        }

        // Parse nested audio configuration JSON
        if (value == "null" || value.isEmpty()) {
            // Disable audio
            audioGen->applyConfig(nullptr);
            result = "{\"parameter\":\"" + parameter + "\",\"value\":null,\"status\":\"success\"}";
        } else {
            StaticJsonDocument<512> doc;
            DeserializationError error = deserializeJson(doc, value.c_str());

            if (error) {
                result = "{\"parameter\":\"" + parameter + "\",\"error\":\"Invalid JSON: " + String(error.c_str()) + "\",\"status\":\"error\"}";
                return false;
            }

            // Get current config as baseline
            AudioConfig config = audioGen->getAudioConfig();

            // Parse JSON using AudioConfig's parseFromJson method
            if (!config.parseFromJson(doc.as<JsonObjectConst>())) {
                result = "{\"parameter\":\"" + parameter + "\",\"error\":\"Invalid audio configuration\",\"status\":\"error\"}";
                return false;
            }

            // Apply configuration (config IS the enabled state)
            audioGen->applyConfig(&config);

            result = "{\"parameter\":\"" + parameter + "\",\"value\":" + value + ",\"status\":\"success\"}";
        }
    }
    else if (parameter.startsWith("audio.")) {
        return setAudioField();
    }
    else if (parameter == "volume") {
        float vol = value.toFloat();
        if (vol >= 0.0 && vol <= 1.5) {
            audioGen->setVolume(vol);
            result = "{\"parameter\":\"" + parameter + "\",\"value\":" + String(vol) + ",\"status\":\"success\"}";
            } else {
            result = "{\"parameter\":\"" + parameter + "\",\"error\":\"Invalid volume range (0.0-1.5)\",\"status\":\"error\"}";
            return false;
        }
    }
    else if (parameter == "home_position") {
        if (value == "set" || value == "1") {
            if (orientationEst->isReady() && homePositionManager && dataGateway) {
                DownsampledData downsampledData = dataGateway->getLastDownsampledSample();
                homePositionManager->triggerHomingEvent(downsampledData.orientation.pitch, downsampledData.orientation.roll, downsampledData.orientation.yaw);
                result = "{\"parameter\":\"" + parameter + "\",\"status\":\"success\"}";
                    } else {
                result = "{\"parameter\":\"" + parameter + "\",\"error\":\"System not ready - calibrate first\",\"status\":\"error\"}";
                return false;
            }
        } else {
            result = "{\"parameter\":\"" + parameter + "\",\"error\":\"Invalid value (use 'set' or '1')\",\"status\":\"error\"}";
            return false;
        }
    }
    else if (parameter == "home") {
        // Parse nested home configuration JSON
        if (homePositionManager) {
            StaticJsonDocument<256> doc;
            DeserializationError error = deserializeJson(doc, value.c_str());

            if (error) {
                result = "{\"parameter\":\"" + parameter + "\",\"error\":\"Invalid JSON: " + String(error.c_str()) + "\",\"status\":\"error\"}";
                return false;
            }

            // Get current config as baseline
            HomeConfig config = homePositionManager->getConfig();

            // Parse individual fields (use current values as defaults)
            config.homing_contribution_norm = doc["homing_contribution_norm"] | config.homing_contribution_norm;
            config.baseline_contribution_norm = doc["baseline_contribution_norm"] | config.baseline_contribution_norm;
            config.ema_tc_ms = doc["ema_tc_ms"] | config.ema_tc_ms;

            // Parse adaptation mode
            if (doc.containsKey("adaptation_mode")) {
                String modeStr = doc["adaptation_mode"].as<const char*>();
                config.adaptation_mode = HomeConfig::parseAdaptationMode(modeStr);
            }

            // Validate configuration
            if (!config.isValid()) {
                result = "{\"parameter\":\"" + parameter + "\",\"error\":\"Invalid home configuration values\",\"status\":\"error\"}";
                return false;
            }

            // Apply configuration
            homePositionManager->updateConfig(config);
            result = "{\"parameter\":\"" + parameter + "\",\"status\":\"success\"}";
        } else {
            result = "{\"parameter\":\"" + parameter + "\",\"error\":\"Home position manager not available\",\"status\":\"error\"}";
            return false;
        }
    }
    else if (parameter.startsWith("home.")) {
        return setHomeField();
    }
    else if (parameter == "latency_ms") {
        int latency = value.toInt();
        if (latency >= 0 && latency <= 1000) {
            if (latencyBuffer != nullptr) {
                latencyBuffer->setLatency(latency);
                result = "{\"parameter\":\"" + parameter + "\",\"value\":" + String(latency) + ",\"status\":\"success\"}";
                    } else {
                result = "{\"parameter\":\"" + parameter + "\",\"error\":\"Latency buffer not available\",\"status\":\"error\"}";
                return false;
            }
        } else {
            result = "{\"parameter\":\"" + parameter + "\",\"error\":\"Invalid latency range (0-1000ms)\",\"status\":\"error\"}";
            return false;
        }
    }
    else if (parameter == "haptic") {
        // Parse full haptic JSON configuration or disable
        if (!tactileFeedback) {
            result = "{\"parameter\":\"" + parameter + "\",\"error\":\"Haptic feedback not available\",\"status\":\"error\"}";
            return false;
        }

        if (value == "null" || value.isEmpty()) {
            tactileFeedback->applyConfig(nullptr);
            result = "{\"parameter\":\"" + parameter + "\",\"value\":null,\"status\":\"success\"}";
        } else {
            StaticJsonDocument<256> doc;
            DeserializationError error = deserializeJson(doc, value.c_str());

            if (error) {
                result = "{\"parameter\":\"" + parameter + "\",\"error\":\"Invalid JSON: " + String(error.c_str()) + "\",\"status\":\"error\"}";
                return false;
            }

            HapticConfig config;
            if (!config.parseFromJson(doc.as<JsonObjectConst>())) {
                result = "{\"parameter\":\"" + parameter + "\",\"error\":\"Invalid haptic config values\",\"status\":\"error\"}";
                return false;
            }

            tactileFeedback->applyConfig(&config);
            result = "{\"parameter\":\"" + parameter + "\",\"value\":" + value + ",\"status\":\"success\"}";
        }
    }
    else if (parameter.startsWith("haptic.")) {
        return setHapticField();
    }
    else if (parameter == "metronome") {
        // JSON replacement for metronome configuration using MetronomeConfig::parseFromJson()
        if (!metronome) {
            result = "{\"parameter\":\"" + parameter + "\",\"error\":\"Metronome not available\",\"status\":\"error\"}";
            return false;
        }

        // Handle null to disable metronome
        if (value == "null" || value.isEmpty()) {
            metronome->applyConfig(nullptr);
            result = "{\"parameter\":\"" + parameter + "\",\"value\":null,\"status\":\"success\"}";
        } else {
            StaticJsonDocument<512> doc;
            DeserializationError error = deserializeJson(doc, value.c_str());

            if (error) {
                result = "{\"parameter\":\"" + parameter + "\",\"error\":\"Invalid JSON: " + String(error.c_str()) + "\",\"status\":\"error\"}";
                return false;
            }

            MetronomeConfig config;
            if (!config.parseFromJson(doc.as<JsonObjectConst>())) {
                result = "{\"parameter\":\"" + parameter + "\",\"error\":\"Invalid metronome configuration\",\"status\":\"error\"}";
                return false;
            }

            metronome->applyConfig(&config);
            result = "{\"parameter\":\"" + parameter + "\",\"status\":\"success\"}";
        }
    }
    else {
        LOGF_ERROR_COMMAND("Unknown parameter: %s", parameter.c_str());
        result = "{\"parameter\":\"" + parameter + "\",\"error\":\"Unknown parameter\",\"status\":\"error\"}";
        return false;
    }
    
    // Immediate command - complete immediately
    setCompleted();
    return true;
}

// ============================================================================
// Helper methods - extracted to reduce doExecute() size
// ============================================================================

bool SetParameterCommand::setAudioField() {
    // Block audio config changes during exercise (thread safety)
    if (dataGateway && dataGateway->isExerciseActive()) {
        result = "{\"parameter\":\"" + parameter + "\",\"error\":\"Cannot modify audio config during exercise\",\"status\":\"error\"}";
        return false;
    }

    if (parameter == "audio.frequency.base_hz") {
        float freq = value.toFloat();
        AudioConfig config = audioGen->getAudioConfig();
        if (freq >= 20.0f && freq < config.frequency.max_hz) {
            config.frequency.base_hz = freq;
            audioGen->applyConfig(&config);
            result = "{\"parameter\":\"" + parameter + "\",\"value\":" + String(freq) + ",\"status\":\"success\"}";
        } else {
            result = "{\"parameter\":\"" + parameter + "\",\"error\":\"Invalid frequency (must be 20-20000 Hz and less than max_hz)\",\"status\":\"error\"}";
            return false;
        }
    }
    else if (parameter == "audio.frequency.max_hz") {
        float freq = value.toFloat();
        AudioConfig config = audioGen->getAudioConfig();
        if (freq > config.frequency.base_hz && freq <= 20000.0f) {
            config.frequency.max_hz = freq;
            audioGen->applyConfig(&config);
            result = "{\"parameter\":\"" + parameter + "\",\"value\":" + String(freq) + ",\"status\":\"success\"}";
        } else {
            result = "{\"parameter\":\"" + parameter + "\",\"error\":\"Invalid frequency (must be 20-20000 Hz and greater than base_hz)\",\"status\":\"error\"}";
            return false;
        }
    }
    else if (parameter == "audio.frequency.curve") {
        AudioConfig config = audioGen->getAudioConfig();
        config.frequency.curve = stringToCurveType(value);
        audioGen->applyConfig(&config);
        result = "{\"parameter\":\"" + parameter + "\",\"value\":\"" + value + "\",\"status\":\"success\"}";
    }
    else if (parameter == "audio.gain") {
        float gain = value.toFloat();
        AudioConfig config = audioGen->getAudioConfig();
        if (gain > 0.0f && gain <= 10.0f) {
            config.gain = gain;
            audioGen->applyConfig(&config);
            result = "{\"parameter\":\"" + parameter + "\",\"value\":" + String(gain) + ",\"status\":\"success\"}";
        } else {
            LOGF_ERROR_COMMAND("Invalid audio.gain value (%.1f), valid range: 0-10", gain);
            result = "{\"parameter\":\"" + parameter + "\",\"error\":\"Invalid gain range (0-10.0)\",\"status\":\"error\"}";
            return false;
        }
    }
    else if (parameter == "audio.smoothing_ms") {
        float smoothing = value.toFloat();
        if (smoothing > 0.0f) {
            AudioConfig config = audioGen->getAudioConfig();
            config.smoothing_ms = smoothing;
            audioGen->applyConfig(&config);
            result = "{\"parameter\":\"" + parameter + "\",\"value\":" + String(smoothing) + ",\"status\":\"success\"}";
        } else {
            result = "{\"parameter\":\"" + parameter + "\",\"error\":\"Invalid smoothing_ms (must be > 0)\",\"status\":\"error\"}";
            return false;
        }
    }
    else if (parameter == "audio.stereo_balance.full_pan_deg") {
        float fullPanDeg = value.toFloat();
        if (fullPanDeg >= 0.0f) {
            AudioConfig config = audioGen->getAudioConfig();
            config.stereo_balance.full_pan_deg = fullPanDeg;
            audioGen->applyConfig(&config);
            result = "{\"parameter\":\"" + parameter + "\",\"value\":" + String(fullPanDeg) + ",\"status\":\"success\"}";
        } else {
            result = "{\"parameter\":\"" + parameter + "\",\"error\":\"Invalid full_pan_deg (must be >= 0)\",\"status\":\"error\"}";
            return false;
        }
    }
    else if (parameter == "audio.stereo_balance.center_behavior") {
        AudioConfig config = audioGen->getAudioConfig();
        config.stereo_balance.center_behavior = stringToCenterBehavior(value);
        audioGen->applyConfig(&config);
        result = "{\"parameter\":\"" + parameter + "\",\"value\":\"" + value + "\",\"status\":\"success\"}";
    }
    else if (parameter == "audio.stereo_balance.aggregation") {
        AudioConfig config = audioGen->getAudioConfig();
        config.stereo_balance.aggregation = stringToAggregationType(value);
        audioGen->applyConfig(&config);
        result = "{\"parameter\":\"" + parameter + "\",\"value\":\"" + value + "\",\"status\":\"success\"}";
    }
    else if (parameter == "audio.frequency.min_hz") {
        float freq = value.toFloat();
        AudioConfig config = audioGen->getAudioConfig();
        if (freq >= 20.0f && freq <= config.frequency.base_hz) {
            config.frequency.min_hz = freq;
            audioGen->applyConfig(&config);
            result = "{\"parameter\":\"" + parameter + "\",\"value\":" + String(freq) + ",\"status\":\"success\"}";
        } else {
            result = "{\"parameter\":\"" + parameter + "\",\"error\":\"Invalid frequency (must be 20-20000 Hz and <= base_hz)\",\"status\":\"error\"}";
            return false;
        }
    }
    else if (parameter == "audio.frequency.hz_per_deg") {
        float hzPerDeg = value.toFloat();
        if (hzPerDeg > 0.0f) {
            AudioConfig config = audioGen->getAudioConfig();
            config.frequency.hz_per_deg = hzPerDeg;
            audioGen->applyConfig(&config);
            result = "{\"parameter\":\"" + parameter + "\",\"value\":" + String(hzPerDeg) + ",\"status\":\"success\"}";
        } else {
            result = "{\"parameter\":\"" + parameter + "\",\"error\":\"Invalid hz_per_deg (must be > 0)\",\"status\":\"error\"}";
            return false;
        }
    }
    else if (parameter == "audio.frequency.aggregation") {
        AudioConfig config = audioGen->getAudioConfig();
        config.frequency.aggregation = stringToAggregationType(value);
        audioGen->applyConfig(&config);
        result = "{\"parameter\":\"" + parameter + "\",\"value\":\"" + value + "\",\"status\":\"success\"}";
    }
    else if (parameter == "audio.amplitude.base") {
        float base = value.toFloat();
        if (base >= 0.0f && base <= 1.0f) {
            AudioConfig config = audioGen->getAudioConfig();
            config.amplitude.base = base;
            audioGen->applyConfig(&config);
            result = "{\"parameter\":\"" + parameter + "\",\"value\":" + String(base) + ",\"status\":\"success\"}";
        } else {
            result = "{\"parameter\":\"" + parameter + "\",\"error\":\"Invalid base (must be 0.0-1.0)\",\"status\":\"error\"}";
            return false;
        }
    }
    else if (parameter == "audio.amplitude.saturation_deg") {
        float saturationDeg = value.toFloat();
        if (saturationDeg > 0.0f) {
            AudioConfig config = audioGen->getAudioConfig();
            config.amplitude.saturation_deg = saturationDeg;
            audioGen->applyConfig(&config);
            result = "{\"parameter\":\"" + parameter + "\",\"value\":" + String(saturationDeg) + ",\"status\":\"success\"}";
        } else {
            result = "{\"parameter\":\"" + parameter + "\",\"error\":\"Invalid saturation_deg (must be > 0)\",\"status\":\"error\"}";
            return false;
        }
    }
    else if (parameter == "audio.amplitude.aggregation") {
        AudioConfig config = audioGen->getAudioConfig();
        config.amplitude.aggregation = stringToAggregationType(value);
        audioGen->applyConfig(&config);
        result = "{\"parameter\":\"" + parameter + "\",\"value\":\"" + value + "\",\"status\":\"success\"}";
    }
    else if (parameter == "audio.amplitude.curve") {
        AudioConfig config = audioGen->getAudioConfig();
        config.amplitude.curve = stringToCurveType(value);
        audioGen->applyConfig(&config);
        result = "{\"parameter\":\"" + parameter + "\",\"value\":\"" + value + "\",\"status\":\"success\"}";
    }
    else {
        LOGF_ERROR_COMMAND("Unknown audio parameter: %s", parameter.c_str());
        result = "{\"parameter\":\"" + parameter + "\",\"error\":\"Unknown audio parameter\",\"status\":\"error\"}";
        return false;
    }

    setCompleted();
    return true;
}

bool SetParameterCommand::setHomeField() {
    if (!homePositionManager) {
        result = "{\"parameter\":\"" + parameter + "\",\"error\":\"Home position manager not available\",\"status\":\"error\"}";
        return false;
    }

    if (parameter == "home.homing_contribution_norm") {
        float norm = value.toFloat();
        if (norm >= 0.0f && norm <= 1.0f) {
            HomeConfig config = homePositionManager->getConfig();
            config.homing_contribution_norm = norm;
            homePositionManager->updateConfig(config);
            result = "{\"parameter\":\"" + parameter + "\",\"value\":" + String(norm) + ",\"status\":\"success\"}";
        } else {
            result = "{\"parameter\":\"" + parameter + "\",\"error\":\"Invalid range (0.0-1.0)\",\"status\":\"error\"}";
            return false;
        }
    }
    else if (parameter == "home.baseline_contribution_norm") {
        float norm = value.toFloat();
        if (norm >= 0.0f && norm <= 1.0f) {
            HomeConfig config = homePositionManager->getConfig();
            config.baseline_contribution_norm = norm;
            homePositionManager->updateConfig(config);
            result = "{\"parameter\":\"" + parameter + "\",\"value\":" + String(norm) + ",\"status\":\"success\"}";
        } else {
            result = "{\"parameter\":\"" + parameter + "\",\"error\":\"Invalid range (0.0-1.0)\",\"status\":\"error\"}";
            return false;
        }
    }
    else if (parameter == "home.adaptation_mode") {
        HomeAdaptationMode mode = HomeConfig::parseAdaptationMode(value);
        HomeConfig config = homePositionManager->getConfig();
        config.adaptation_mode = mode;
        homePositionManager->updateConfig(config);
        result = "{\"parameter\":\"" + parameter + "\",\"value\":\"" + value + "\",\"status\":\"success\"}";
    }
    else if (parameter == "home.ema_tc_ms") {
        uint32_t tc_ms = value.toInt();
        if (tc_ms >= 5000 && tc_ms <= 1000000) {
            HomeConfig config = homePositionManager->getConfig();
            config.ema_tc_ms = tc_ms;
            homePositionManager->updateConfig(config);
            result = "{\"parameter\":\"" + parameter + "\",\"value\":" + String(tc_ms) + ",\"status\":\"success\"}";
        } else {
            result = "{\"parameter\":\"" + parameter + "\",\"error\":\"Invalid range (5000-1000000 ms)\",\"status\":\"error\"}";
            return false;
        }
    }
    else {
        LOGF_ERROR_COMMAND("Unknown home parameter: %s", parameter.c_str());
        result = "{\"parameter\":\"" + parameter + "\",\"error\":\"Unknown home parameter\",\"status\":\"error\"}";
        return false;
    }

    setCompleted();
    return true;
}

bool SetParameterCommand::setHapticField() {
    if (!tactileFeedback) {
        result = "{\"parameter\":\"" + parameter + "\",\"error\":\"Haptic feedback not available\",\"status\":\"error\"}";
        return false;
    }

    if (parameter == "haptic.mode") {
        HapticConfig config = tactileFeedback->getCurrentConfig();
        config.mode = HapticConfig::stringToMode(value);
        tactileFeedback->applyConfig(&config);
        result = "{\"parameter\":\"" + parameter + "\",\"value\":\"" + value + "\",\"status\":\"success\"}";
    }
    else if (parameter == "haptic.saturation_deg") {
        float saturation = value.toFloat();
        if (saturation < 1.0f || saturation > 45.0f) {
            result = "{\"parameter\":\"" + parameter + "\",\"error\":\"saturation_deg must be 1.0-45.0\",\"status\":\"error\"}";
            return false;
        }
        HapticConfig config = tactileFeedback->getCurrentConfig();
        config.saturation_deg = saturation;
        tactileFeedback->applyConfig(&config);
        result = "{\"parameter\":\"" + parameter + "\",\"value\":" + String(saturation) + ",\"status\":\"success\"}";
    }
    else if (parameter == "haptic.max_intensity") {
        float intensity = value.toFloat();
        if (intensity < 0.0f || intensity > 1.0f) {
            result = "{\"parameter\":\"" + parameter + "\",\"error\":\"max_intensity must be 0.0-1.0\",\"status\":\"error\"}";
            return false;
        }
        HapticConfig config = tactileFeedback->getCurrentConfig();
        config.max_intensity = intensity;
        tactileFeedback->applyConfig(&config);
        result = "{\"parameter\":\"" + parameter + "\",\"value\":" + String(intensity) + ",\"status\":\"success\"}";
    }
    else if (parameter == "haptic.input") {
        HapticConfig config = tactileFeedback->getCurrentConfig();
        config.input = HapticConfig::stringToAxis(value);
        tactileFeedback->applyConfig(&config);
        result = "{\"parameter\":\"" + parameter + "\",\"value\":\"" + value + "\",\"status\":\"success\"}";
    }
    else if (parameter == "haptic.invert") {
        bool invert = (value == "true" || value == "1");
        HapticConfig config = tactileFeedback->getCurrentConfig();
        config.invert = invert;
        tactileFeedback->applyConfig(&config);
        result = "{\"parameter\":\"" + parameter + "\",\"value\":" + (invert ? "true" : "false") + ",\"status\":\"success\"}";
    }
    else {
        LOGF_ERROR_COMMAND("Unknown haptic parameter: %s", parameter.c_str());
        result = "{\"parameter\":\"" + parameter + "\",\"error\":\"Unknown haptic parameter\",\"status\":\"error\"}";
        return false;
    }

    setCompleted();
    return true;
}