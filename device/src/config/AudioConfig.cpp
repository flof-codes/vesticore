#include "AudioConfig.h"
#include "../system/Logger.h"

/**
 * @file AudioConfig.cpp
 * @brief Implementation of AudioConfig JSON parsing and serialization
 *
 * Supports degree-based audio configuration with:
 * - Simplified axis inputs (no scale)
 * - Bidirectional frequency mapping
 * - Degree-based stereo panning with center behavior
 * - Base amplitude and saturation angle
 */

// Helper functions for parsing

/**
 * Parse a single AxisInput from JSON
 * Only axis (required) and invert (optional) are supported
 */
static bool parseAxisInput(const JsonObjectConst& json, AxisInput& input) {
    if (!json.containsKey("axis")) {
        return false;  // axis is required
    }

    input.axis = stringToAxisType(json["axis"].as<const char*>());
    input.invert = json["invert"] | false;

    return true;
}

/**
 * Parse array of AxisInputs from JSON into fixed array
 * Always replaces - empty array clears inputs, omitting field preserves defaults
 * Logs error and truncates if more than MAX_AXIS_INPUTS provided
 */
static bool parseAxisInputs(const JsonArrayConst& array, AxisInput* inputs, size_t& inputCount) {
    size_t count = 0;

    for (JsonVariantConst item : array) {
        if (!item.is<JsonObjectConst>()) {
            continue;  // Skip invalid items
        }

        if (count >= MAX_AXIS_INPUTS) {
            LOGF_ERROR_CONFIG("Too many axis inputs (%d max), extras ignored", MAX_AXIS_INPUTS);
            break;
        }

        AxisInput input;
        if (parseAxisInput(item.as<JsonObjectConst>(), input)) {
            inputs[count++] = input;
        }
    }

    inputCount = count;
    return true;
}

/**
 * Parse FrequencyParameter from JSON
 * Supports: inputs, base_hz, min_hz, max_hz, hz_per_deg, curve, aggregation
 */
static void parseFrequencyParameter(const JsonObjectConst& json, FrequencyParameter& freq) {
    // Parse inputs array (optional - keeps default if not provided)
    if (json.containsKey("inputs") && json["inputs"].is<JsonArrayConst>()) {
        parseAxisInputs(json["inputs"].as<JsonArrayConst>(), freq.inputs, freq.inputCount);
    }

    // Parse frequency values
    if (json.containsKey("base_hz")) {
        freq.base_hz = json["base_hz"].as<float>();
    }
    if (json.containsKey("min_hz")) {
        freq.min_hz = json["min_hz"].as<float>();
    } else {
        // Default min_hz = base_hz (non-bidirectional)
        freq.min_hz = freq.base_hz;
    }
    if (json.containsKey("max_hz")) {
        freq.max_hz = json["max_hz"].as<float>();
    }
    if (json.containsKey("hz_per_deg")) {
        freq.hz_per_deg = json["hz_per_deg"].as<float>();
    }

    // Parse curve type
    if (json.containsKey("curve")) {
        freq.curve = stringToCurveType(json["curve"].as<const char*>());
    }

    // Parse aggregation type
    if (json.containsKey("aggregation")) {
        freq.aggregation = stringToAggregationType(json["aggregation"].as<const char*>());
    }
}

/**
 * Parse StereoBalanceParameter from JSON
 * Supports: inputs, full_pan_deg, center_behavior, aggregation
 */
static void parseStereoBalanceParameter(const JsonObjectConst& json, StereoBalanceParameter& stereo) {
    // Parse inputs array (optional - keeps default if not provided)
    if (json.containsKey("inputs") && json["inputs"].is<JsonArrayConst>()) {
        parseAxisInputs(json["inputs"].as<JsonArrayConst>(), stereo.inputs, stereo.inputCount);
    }

    // Parse full_pan_deg (degrees for full L/R pan)
    if (json.containsKey("full_pan_deg")) {
        stereo.full_pan_deg = json["full_pan_deg"].as<float>();
    }

    // Parse center_behavior
    if (json.containsKey("center_behavior")) {
        stereo.center_behavior = stringToCenterBehavior(json["center_behavior"].as<const char*>());
    }

    // Parse aggregation type
    if (json.containsKey("aggregation")) {
        stereo.aggregation = stringToAggregationType(json["aggregation"].as<const char*>());
    }
}

/**
 * Parse AmplitudeParameter from JSON
 * Supports: inputs, base, saturation_deg, curve, aggregation
 */
static void parseAmplitudeParameter(const JsonObjectConst& json, AmplitudeParameter& amp) {
    // Parse inputs array (optional - keeps default if not provided)
    if (json.containsKey("inputs") && json["inputs"].is<JsonArrayConst>()) {
        parseAxisInputs(json["inputs"].as<JsonArrayConst>(), amp.inputs, amp.inputCount);
    }

    // Parse base amplitude (amplitude at 0°)
    if (json.containsKey("base")) {
        amp.base = json["base"].as<float>();
    }

    // Parse saturation_deg (degrees for full amplitude)
    if (json.containsKey("saturation_deg")) {
        amp.saturation_deg = json["saturation_deg"].as<float>();
    }

    // Parse aggregation type
    if (json.containsKey("aggregation")) {
        amp.aggregation = stringToAggregationType(json["aggregation"].as<const char*>());
    }

    // Parse curve type
    if (json.containsKey("curve")) {
        amp.curve = stringToCurveType(json["curve"].as<const char*>());
    }
}

/**
 * Parse TimbreParameter from JSON
 * Supports: inputs, front_saturation_deg, back_saturation_deg, curve, aggregation
 */
static void parseTimbreParameter(const JsonObjectConst& json, TimbreParameter& timbre) {
    // Parse inputs array (optional - keeps default if not provided)
    if (json.containsKey("inputs") && json["inputs"].is<JsonArrayConst>()) {
        parseAxisInputs(json["inputs"].as<JsonArrayConst>(), timbre.inputs, timbre.inputCount);
    }

    // Parse front_saturation_deg (degrees for 100% front/bright)
    if (json.containsKey("front_saturation_deg")) {
        timbre.front_saturation_deg = json["front_saturation_deg"].as<float>();
    }

    // Parse back_saturation_deg (degrees for 100% back/dark)
    if (json.containsKey("back_saturation_deg")) {
        timbre.back_saturation_deg = json["back_saturation_deg"].as<float>();
    }

    // Parse curve type
    if (json.containsKey("curve")) {
        timbre.curve = stringToCurveType(json["curve"].as<const char*>());
    }

    // Parse aggregation type
    if (json.containsKey("aggregation")) {
        timbre.aggregation = stringToAggregationType(json["aggregation"].as<const char*>());
    }
}

/**
 * Parse PulseParameter from JSON
 * Supports: inputs, min_frequency_hz, max_frequency_hz, saturation_deg, duty_cycle, curve, aggregation
 */
static void parsePulseParameter(const JsonObjectConst& json, PulseParameter& pulse) {
    // Parse inputs array (optional - keeps default if not provided)
    if (json.containsKey("inputs") && json["inputs"].is<JsonArrayConst>()) {
        parseAxisInputs(json["inputs"].as<JsonArrayConst>(), pulse.inputs, pulse.inputCount);
    }

    // Parse min_frequency_hz (starting pulse frequency)
    if (json.containsKey("min_frequency_hz")) {
        pulse.min_frequency_hz = json["min_frequency_hz"].as<float>();
    }

    // Parse max_frequency_hz (max pulse frequency at saturation)
    if (json.containsKey("max_frequency_hz")) {
        pulse.max_frequency_hz = json["max_frequency_hz"].as<float>();
    }

    // Parse saturation_deg (degrees for max pulse rate)
    if (json.containsKey("saturation_deg")) {
        pulse.saturation_deg = json["saturation_deg"].as<float>();
    }

    // Parse duty_cycle (ON time ratio)
    if (json.containsKey("duty_cycle")) {
        pulse.duty_cycle = json["duty_cycle"].as<float>();
    }

    // Parse curve type
    if (json.containsKey("curve")) {
        pulse.curve = stringToCurveType(json["curve"].as<const char*>());
    }

    // Parse aggregation type
    if (json.containsKey("aggregation")) {
        pulse.aggregation = stringToAggregationType(json["aggregation"].as<const char*>());
    }
}

// AudioConfig methods

bool AudioConfig::parseFromJson(const JsonObjectConst& json) {
    // Parse top-level fields with validation
    if (json.containsKey("gain")) {
        float parsedGain = json["gain"].as<float>();
        if (parsedGain > 0.0f && parsedGain <= 10.0f) {
            gain = parsedGain;
        } else {
            LOGF_ERROR_CONFIG("Invalid audio.gain (%.2f), valid range: 0-10, using default (1.0)", parsedGain);
            gain = 1.0f;
        }
    }

    if (json.containsKey("smoothing_ms")) {
        float parsedSmoothing = json["smoothing_ms"].as<float>();
        if (parsedSmoothing > 0.0f) {
            smoothing_ms = parsedSmoothing;
        } else {
            LOGF_ERROR_CONFIG("Invalid audio.smoothing_ms (%.2f), must be > 0, using default (0.33)", parsedSmoothing);
            smoothing_ms = 0.33f;
        }
    }

    // Parse frequency parameter (nested object)
    if (json.containsKey("frequency") && json["frequency"].is<JsonObjectConst>()) {
        FrequencyParameter parsedFreq;
        parseFrequencyParameter(json["frequency"].as<JsonObjectConst>(), parsedFreq);
        if (parsedFreq.isValid()) {
            frequency = parsedFreq;
        } else {
            LOGF_ERROR_CONFIG("Invalid audio.frequency config (base_hz=%.0f, min_hz=%.0f, max_hz=%.0f, hz_per_deg=%.0f), using defaults",
                parsedFreq.base_hz, parsedFreq.min_hz, parsedFreq.max_hz, parsedFreq.hz_per_deg);
            // Keep default frequency
        }
    }

    // Parse stereo_balance parameter (nested object)
    if (json.containsKey("stereo_balance") && json["stereo_balance"].is<JsonObjectConst>()) {
        StereoBalanceParameter parsedStereo;
        parseStereoBalanceParameter(json["stereo_balance"].as<JsonObjectConst>(), parsedStereo);
        if (parsedStereo.isValid()) {
            stereo_balance = parsedStereo;
        } else {
            LOGF_ERROR_CONFIG("Invalid audio.stereo_balance config (full_pan_deg=%.1f), using defaults",
                parsedStereo.full_pan_deg);
            // Keep default stereo_balance
        }
    }

    // Parse amplitude parameter (nested object)
    if (json.containsKey("amplitude") && json["amplitude"].is<JsonObjectConst>()) {
        AmplitudeParameter parsedAmp;
        parseAmplitudeParameter(json["amplitude"].as<JsonObjectConst>(), parsedAmp);
        if (parsedAmp.isValid()) {
            amplitude = parsedAmp;
        } else {
            LOGF_ERROR_CONFIG("Invalid audio.amplitude config (base=%.2f, saturation_deg=%.1f), using defaults",
                parsedAmp.base, parsedAmp.saturation_deg);
            // Keep default amplitude
        }
    }

    // Parse timbre parameter (nested object)
    if (json.containsKey("timbre") && json["timbre"].is<JsonObjectConst>()) {
        TimbreParameter parsedTimbre;
        parseTimbreParameter(json["timbre"].as<JsonObjectConst>(), parsedTimbre);
        if (parsedTimbre.isValid()) {
            timbre = parsedTimbre;
        } else {
            LOGF_ERROR_CONFIG("Invalid audio.timbre config (front_saturation_deg=%.1f, back_saturation_deg=%.1f), using defaults",
                parsedTimbre.front_saturation_deg, parsedTimbre.back_saturation_deg);
            // Keep default timbre
        }
    }

    // Parse pulse parameter (nested object)
    if (json.containsKey("pulse") && json["pulse"].is<JsonObjectConst>()) {
        PulseParameter parsedPulse;
        parsePulseParameter(json["pulse"].as<JsonObjectConst>(), parsedPulse);
        if (parsedPulse.isValid()) {
            pulse = parsedPulse;
        } else {
            LOGF_ERROR_CONFIG("Invalid audio.pulse config (min_freq=%.1f, max_freq=%.1f, saturation=%.1f, duty=%.2f), using defaults",
                parsedPulse.min_frequency_hz, parsedPulse.max_frequency_hz,
                parsedPulse.saturation_deg, parsedPulse.duty_cycle);
            // Keep default pulse
        }
    }

    // Config is always valid after parsing with fallbacks
    return true;
}

void AudioConfig::serializeToJson(JsonObject& json) const {
    // Top-level fields
    json["gain"] = gain;
    json["smoothing_ms"] = smoothing_ms;

    // Frequency parameter
    JsonObject frequencyJson = json.createNestedObject("frequency");
    JsonArray freqInputs = frequencyJson.createNestedArray("inputs");
    for (size_t i = 0; i < frequency.inputCount; i++) {
        JsonObject inputObj = freqInputs.createNestedObject();
        inputObj["axis"] = axisTypeToString(frequency.inputs[i].axis);
        inputObj["invert"] = frequency.inputs[i].invert;
    }
    frequencyJson["base_hz"] = frequency.base_hz;
    frequencyJson["min_hz"] = frequency.min_hz;
    frequencyJson["max_hz"] = frequency.max_hz;
    frequencyJson["hz_per_deg"] = frequency.hz_per_deg;
    frequencyJson["curve"] = curveTypeToString(frequency.curve);
    frequencyJson["aggregation"] = aggregationTypeToString(frequency.aggregation);

    // Stereo balance parameter
    JsonObject stereoJson = json.createNestedObject("stereo_balance");
    JsonArray stereoInputs = stereoJson.createNestedArray("inputs");
    for (size_t i = 0; i < stereo_balance.inputCount; i++) {
        JsonObject inputObj = stereoInputs.createNestedObject();
        inputObj["axis"] = axisTypeToString(stereo_balance.inputs[i].axis);
        inputObj["invert"] = stereo_balance.inputs[i].invert;
    }
    stereoJson["full_pan_deg"] = stereo_balance.full_pan_deg;
    stereoJson["center_behavior"] = centerBehaviorToString(stereo_balance.center_behavior);
    stereoJson["aggregation"] = aggregationTypeToString(stereo_balance.aggregation);

    // Amplitude parameter
    JsonObject amplitudeJson = json.createNestedObject("amplitude");
    JsonArray ampInputs = amplitudeJson.createNestedArray("inputs");
    for (size_t i = 0; i < amplitude.inputCount; i++) {
        JsonObject inputObj = ampInputs.createNestedObject();
        inputObj["axis"] = axisTypeToString(amplitude.inputs[i].axis);
        inputObj["invert"] = amplitude.inputs[i].invert;
    }
    amplitudeJson["base"] = amplitude.base;
    amplitudeJson["saturation_deg"] = amplitude.saturation_deg;
    amplitudeJson["curve"] = curveTypeToString(amplitude.curve);
    amplitudeJson["aggregation"] = aggregationTypeToString(amplitude.aggregation);

    // Timbre parameter
    JsonObject timbreJson = json.createNestedObject("timbre");
    JsonArray timbreInputs = timbreJson.createNestedArray("inputs");
    for (size_t i = 0; i < timbre.inputCount; i++) {
        JsonObject inputObj = timbreInputs.createNestedObject();
        inputObj["axis"] = axisTypeToString(timbre.inputs[i].axis);
        inputObj["invert"] = timbre.inputs[i].invert;
    }
    timbreJson["front_saturation_deg"] = timbre.front_saturation_deg;
    timbreJson["back_saturation_deg"] = timbre.back_saturation_deg;
    timbreJson["curve"] = curveTypeToString(timbre.curve);
    timbreJson["aggregation"] = aggregationTypeToString(timbre.aggregation);

    // Pulse parameter
    JsonObject pulseJson = json.createNestedObject("pulse");
    JsonArray pulseInputs = pulseJson.createNestedArray("inputs");
    for (size_t i = 0; i < pulse.inputCount; i++) {
        JsonObject inputObj = pulseInputs.createNestedObject();
        inputObj["axis"] = axisTypeToString(pulse.inputs[i].axis);
        inputObj["invert"] = pulse.inputs[i].invert;
    }
    pulseJson["min_frequency_hz"] = pulse.min_frequency_hz;
    pulseJson["max_frequency_hz"] = pulse.max_frequency_hz;
    pulseJson["saturation_deg"] = pulse.saturation_deg;
    pulseJson["duty_cycle"] = pulse.duty_cycle;
    pulseJson["curve"] = curveTypeToString(pulse.curve);
    pulseJson["aggregation"] = aggregationTypeToString(pulse.aggregation);
}
