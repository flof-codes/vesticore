#include "AudioGenerator.h"
#include <math.h>
#include "../system/TimingTracker.h"
#include "../processing/OrientationEstimator.h"  // For OrientationData definition
#include "../system/PinConfig.h"

// Constructor
AudioGenerator::AudioGenerator() : _underrunCount(0),
                                   _totalBuffersWritten(0),
                                   _lastWriteSuccessful(true),
                                   _taskHandle(NULL),
                                   _mux(portMUX_INITIALIZER_UNLOCKED),
                                   _sineTableSize(2048)
{
    // Initialize channels with default values field by field
    // (can't use struct initialization with volatile)
    _leftChannel.amplitude = 0.0f;
    _leftChannel.phase = 0.0f;
    _leftChannel.phaseIncrement = 2.0f * PI * 200.0f / SAMPLE_RATE;
    _leftChannel.targetAmplitude = 0.0f;
    _leftChannel.targetFrequency = 200.0f;
    _leftChannel.targetPhaseIncrement = 2.0f * PI * 200.0f / SAMPLE_RATE;

    _rightChannel.amplitude = 0.0f;
    _rightChannel.phase = 0.0f;
    _rightChannel.phaseIncrement = 2.0f * PI * 200.0f / SAMPLE_RATE;
    _rightChannel.targetAmplitude = 0.0f;
    _rightChannel.targetFrequency = 200.0f;
    _rightChannel.targetPhaseIncrement = 2.0f * PI * 200.0f / SAMPLE_RATE;

    // Allocate sine table
    _sineTable = new int16_t[_sineTableSize];

    // Initialize both config buffers with default smoothing alpha
    // Default smoothing_ms is 0.33ms from AudioConfig
    float defaultSmoothingAlpha = 1.0f - exp(-1000.0f / (SAMPLE_RATE * 0.33f));
    for (int i = 0; i < 2; i++) {
        _configBuffers[i].smoothingAlpha = defaultSmoothingAlpha;
    }

    // Initialize harmonic state
    for (int i = 0; i < NUM_HARMONICS; i++) {
        _harmonicPhase[i] = 0.0f;
        _harmonicPhaseInc[i] = 0.0f;
        _harmonicAmplitude[i] = 0.0f;
        _harmonicTargetAmp[i] = 0.0f;
    }

    // Initialize pulse state
    _pulsePhase = 0.0f;
    _pulseTargetFrequency = 0.0f;
    _pulseCurrentFrequency = 0.0f;
}

bool AudioGenerator::begin()
{
    // Initialize sine table
    initSineTable();

    // Initialize I2S
    initI2S();

    // Create audio task on core 1
    BaseType_t result = xTaskCreatePinnedToCore(
        audioTaskWrapper,         // Task function
        "AudioTask",              // Name
        4096,                     // Stack size
        this,                     // Parameter (this instance)
        configMAX_PRIORITIES - 1, // Priority (highest)
        &_taskHandle,             // Task handle
        1                         // Core ID (use core 1)
    );

    if (result != pdPASS)
    {
        logger.log(Logger::LogLevel::ERROR, "Failed to create audio task");
        return false;
    }

    // Calculate and print expected latency
    float sampleTime = 1000000.0f / SAMPLE_RATE; // microseconds per sample
    float bufferTime = sampleTime * BUFFER_LEN;  // microseconds per buffer
    float maxLatency = bufferTime * 3;           // 3 DMA buffers

    logger.log(Logger::LogLevel::INFO, "Audio generator initialized successfully");
    logger.printf("Sample rate: %d Hz (%.2f μs per sample)\n", SAMPLE_RATE, sampleTime);
    logger.printf("Buffer size: %d samples (%.2f ms per buffer)\n", BUFFER_LEN, bufferTime / 1000.0f);
    logger.printf("Maximum latency: %.2f ms\n", maxLatency / 1000.0f);
    
    return true;
}

void AudioGenerator::initSineTable()
{
    for (int i = 0; i < _sineTableSize; i++)
    {
        _sineTable[i] = (int16_t)(32767.0 * sin(2.0 * PI * i / _sineTableSize));
    }
}

void AudioGenerator::initI2S()
{
    // Enable audio amplifiers (shutdown pin must be HIGH)
    pinMode(PIN_AUDIO_SD, OUTPUT);
    digitalWrite(PIN_AUDIO_SD, HIGH);
    logger.log(Logger::LogLevel::INFO, "Audio amplifiers enabled (SD pin HIGH)");

    // I2S configuration structure
    i2s_config_t i2s_config = {
        .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX),
        .sample_rate = SAMPLE_RATE,
        .bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT,
        .channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT,
        .communication_format = I2S_COMM_FORMAT_STAND_I2S,
        .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1 | ESP_INTR_FLAG_IRAM,
        .dma_buf_count = 3,
        .dma_buf_len = BUFFER_LEN,
        .use_apll = true,
        .tx_desc_auto_clear = true,
        .fixed_mclk = 0,
        .mclk_multiple = I2S_MCLK_MULTIPLE_256,
        .bits_per_chan = I2S_BITS_PER_CHAN_DEFAULT,
        .chan_mask = (i2s_channel_t)0,
        .total_chan = 0,
        .left_align = false,
        .big_edin = false,
        .bit_order_msb = false,
        .skip_msk = false};

    // I2S pin configuration - using LEFT channel as primary
    i2s_pin_config_t pin_config = {
        .mck_io_num = I2S_PIN_NO_CHANGE,
        .bck_io_num = I2S_BCK,
        .ws_io_num = I2S_WS,
        .data_out_num = I2S_DATA,
        .data_in_num = I2S_PIN_NO_CHANGE};

    // Install and start I2S driver
    i2s_driver_install(I2S_NUM_0, &i2s_config, 0, NULL);
    i2s_set_pin(I2S_NUM_0, &pin_config);

    // Set to highest priority
    i2s_set_clk(I2S_NUM_0, SAMPLE_RATE, I2S_BITS_PER_SAMPLE_16BIT, I2S_CHANNEL_STEREO);

    // Configure RIGHT channel pins to mirror the same I2S signals using GPIO matrix
    // This allows both amplifiers to receive the same stereo signal
    esp_rom_gpio_connect_out_signal(PIN_AUDIO_RIGHT_BCLK, I2S0O_BCK_OUT_IDX, false, false);
    esp_rom_gpio_connect_out_signal(PIN_AUDIO_RIGHT_LRCLK, I2S0O_WS_OUT_IDX, false, false);
    esp_rom_gpio_connect_out_signal(PIN_AUDIO_RIGHT_DIN, I2S0O_SD_OUT_IDX, false, false);

    logger.log(Logger::LogLevel::INFO, "Dual I2S outputs configured (LEFT + RIGHT amplifiers)");
}

void AudioGenerator::_setTones(float frequency, float leftAmplitude, float rightAmplitude)
{
    // Clamp values
    leftAmplitude = constrain(leftAmplitude, 0.0f, 2.0f);
    rightAmplitude = constrain(rightAmplitude, 0.0f, 2.0f);
    frequency = frequency < 1.0f ? 1.0f : frequency;
    float phaseIncrement = 2.0f * PI * frequency / SAMPLE_RATE;

    // Single lock for both channels
    portENTER_CRITICAL(&_mux);
    _leftChannel.targetFrequency = frequency;
    _leftChannel.targetAmplitude = leftAmplitude;
    _leftChannel.targetPhaseIncrement = phaseIncrement;
    _rightChannel.targetFrequency = frequency;
    _rightChannel.targetAmplitude = rightAmplitude;
    _rightChannel.targetPhaseIncrement = phaseIncrement;
    portEXIT_CRITICAL(&_mux);
}

void AudioGenerator::setTone(float frequency, float amplitude)
{
    // Block external calls when orientation feedback is active
    if (isEnabled()) {
        return;
    }

    // Set both channels with the same frequency and amplitude
    _setTones(frequency, amplitude, amplitude);
}

float AudioGenerator::getFrequency(bool isLeftChannel)
{
    volatile AudioChannel &channel = isLeftChannel ? _leftChannel : _rightChannel;
    float frequency = 0.0f;

    portENTER_CRITICAL(&_mux);
    frequency = (channel.phaseIncrement * SAMPLE_RATE) / (2.0f * PI);
    portEXIT_CRITICAL(&_mux);

    return frequency;
}

float AudioGenerator::getAmplitude(bool isLeftChannel)
{
    volatile AudioChannel &channel = isLeftChannel ? _leftChannel : _rightChannel;
    float amplitude = 0.0f;

    portENTER_CRITICAL(&_mux);
    amplitude = channel.amplitude;
    portEXIT_CRITICAL(&_mux);

    return amplitude;
}



void AudioGenerator::setVolume(float volume)
{
    _volume = constrain(volume, 0.0f, 1.5f);
}

float AudioGenerator::getVolume()
{
    return _volume;
}

void AudioGenerator::setGain(float gain)
{
    float clampedGain = constrain(gain, 0.1f, 10.0f);
    _audioConfig.gain = clampedGain;

    // Write to inactive buffer, then swap (maintains double-buffer pattern)
    uint8_t active = _activeConfigIndex.load(std::memory_order_acquire);
    uint8_t inactive = 1 - active;
    _configBuffers[inactive] = _configBuffers[active];  // Copy current config
    _configBuffers[inactive].gain = clampedGain;        // Update gain
    _activeConfigIndex.store(inactive, std::memory_order_release);  // Atomic swap
}

void AudioGenerator::applyConfig(const AudioConfig* config)
{
    // Write to inactive buffer, then atomically swap
    uint8_t inactive = 1 - _activeConfigIndex.load(std::memory_order_acquire);
    AudioConfigBuffer& buf = _configBuffers[inactive];

    if (config == nullptr) {
        // Disable audio feedback - clear all inputs (disabled sentinel)
        buf.freqInputCount = 0;
        buf.stereoInputCount = 0;
        buf.ampInputCount = 0;
        buf.timbreInputCount = 0;
        buf.timbreEnabled = false;
        buf.pulseInputCount = 0;
        buf.pulseEnabled = false;
        buf.gain = 0.0f;

        // Atomic swap
        _activeConfigIndex.store(inactive, std::memory_order_release);

        // Silence outputs, disable harmonics, reset pulse
        _setTones(buf.freqBaseHz, 0.0f, 0.0f);
        enableHarmonics(false);
        _pulseTargetFrequency = 0.0f;
        _pulseCurrentFrequency = 0.0f;
        _pulsePhase = 0.0f;

        // Clear stored config - set gain to 0 so getAudioConfig() reflects disabled state
        _audioConfig = AudioConfig();
        _audioConfig.gain = 0.0f;
        return;
    }

    // Enable with provided config
    _audioConfig = *config;

    // Frequency inputs and parameters (degree-based)
    buf.freqInputCount = config->frequency.inputCount;
    for (size_t i = 0; i < buf.freqInputCount; i++) {
        buf.freqInputs[i] = config->frequency.inputs[i];
    }
    buf.freqBaseHz = config->frequency.base_hz;
    buf.freqMinHz = config->frequency.min_hz;
    buf.freqMaxHz = config->frequency.max_hz;
    buf.freqHzPerDeg = config->frequency.hz_per_deg;
    buf.freqCurve = config->frequency.curve;
    buf.freqAggregation = config->frequency.aggregation;
    buf.freqBidirectional = config->frequency.isBidirectional();
    // Precompute frequency range values to avoid division in hot path
    buf.freqRangeHz = buf.freqMaxHz - buf.freqBaseHz;
    buf.freqInvRangeHz = (buf.freqRangeHz > 0.0f) ? (1.0f / buf.freqRangeHz) : 1.0f;
    buf.freqNegRangeHz = buf.freqBaseHz - buf.freqMinHz;

    // Stereo inputs and parameters (degree-based)
    buf.stereoInputCount = config->stereo_balance.inputCount;
    for (size_t i = 0; i < buf.stereoInputCount; i++) {
        buf.stereoInputs[i] = config->stereo_balance.inputs[i];
    }
    buf.stereoFullPanDeg = config->stereo_balance.full_pan_deg;
    buf.stereoAggregation = config->stereo_balance.aggregation;
    // Precompute center behavior values
    switch (config->stereo_balance.center_behavior) {
        case CenterBehavior::SILENT:
            buf.stereoCenterL = 0.0f;
            buf.stereoCenterR = 0.0f;
            break;
        case CenterBehavior::BOTH_FULL:
            buf.stereoCenterL = 1.0f;
            buf.stereoCenterR = 1.0f;
            break;
        case CenterBehavior::BOTH_QUARTER:
            buf.stereoCenterL = 0.25f;
            buf.stereoCenterR = 0.25f;
            break;
        case CenterBehavior::BOTH_HALF:
        default:
            buf.stereoCenterL = 0.5f;
            buf.stereoCenterR = 0.5f;
            break;
    }
    // Precompute inverse for division (0 for hard pan mode)
    buf.stereoInvFullPanDeg = (buf.stereoFullPanDeg > 0.0f) ? (1.0f / buf.stereoFullPanDeg) : 0.0f;

    // Amplitude inputs and parameters (degree-based)
    buf.ampInputCount = config->amplitude.inputCount;
    for (size_t i = 0; i < buf.ampInputCount; i++) {
        buf.ampInputs[i] = config->amplitude.inputs[i];
    }
    buf.ampBase = config->amplitude.base;
    buf.ampSaturationDeg = config->amplitude.saturation_deg;
    buf.ampInvSaturation = (buf.ampSaturationDeg > 0.0f) ? (1.0f / buf.ampSaturationDeg) : 1.0f;
    buf.ampCurve = config->amplitude.curve;
    buf.ampAggregation = config->amplitude.aggregation;

    // Timbre inputs and parameters (degree-based, bidirectional for front/back)
    buf.timbreInputCount = config->timbre.inputCount;
    for (size_t i = 0; i < buf.timbreInputCount; i++) {
        buf.timbreInputs[i] = config->timbre.inputs[i];
    }
    buf.timbreFrontSaturationDeg = config->timbre.front_saturation_deg;
    buf.timbreBackSaturationDeg = config->timbre.back_saturation_deg;
    buf.timbreInvFrontSaturation = (buf.timbreFrontSaturationDeg > 0.0f) ? (1.0f / buf.timbreFrontSaturationDeg) : 1.0f;
    buf.timbreInvBackSaturation = (buf.timbreBackSaturationDeg > 0.0f) ? (1.0f / buf.timbreBackSaturationDeg) : 1.0f;
    buf.timbreCurve = config->timbre.curve;
    buf.timbreAggregation = config->timbre.aggregation;
    buf.timbreEnabled = config->timbre.isEnabled();

    // Enable harmonics if timbre is configured
    enableHarmonics(buf.timbreEnabled);

    // Pulse inputs and parameters (for pulsed amplitude feedback)
    buf.pulseInputCount = config->pulse.inputCount;
    for (size_t i = 0; i < buf.pulseInputCount; i++) {
        buf.pulseInputs[i] = config->pulse.inputs[i];
    }
    buf.pulseMinFreqHz = config->pulse.min_frequency_hz;
    buf.pulseMaxFreqHz = config->pulse.max_frequency_hz;
    buf.pulseSaturationDeg = config->pulse.saturation_deg;
    buf.pulseInvSaturation = (buf.pulseSaturationDeg > 0.0f) ? (1.0f / buf.pulseSaturationDeg) : 1.0f;
    buf.pulseDutyCycle = config->pulse.duty_cycle;
    buf.pulseCurve = config->pulse.curve;
    buf.pulseAggregation = config->pulse.aggregation;
    buf.pulseEnabled = config->pulse.isEnabled();

    // Scalar values
    buf.gain = config->gain;

    // Precompute smoothing alpha from smoothing_ms
    if (config->smoothing_ms > 0.0f) {
        buf.smoothingAlpha = 1.0f - exp(-1000.0f / (SAMPLE_RATE * config->smoothing_ms));
    } else {
        buf.smoothingAlpha = 1.0f;  // No smoothing (instant update)
    }

    // Atomic swap - reader will now see the new config
    _activeConfigIndex.store(inactive, std::memory_order_release);
}

bool AudioGenerator::isEnabled() const
{
    const AudioConfigBuffer& cfg = _configBuffers[_activeConfigIndex.load(std::memory_order_acquire)];
    // Enabled if gain > 0 (disabled state sets gain to 0)
    return cfg.gain > 0.0f;
}

AudioConfig AudioGenerator::getAudioConfig() const
{
    return _audioConfig;
}

/**
 * Apply curve transformation to normalized [0, 1] input
 */
float AudioGenerator::applyCurve(float value, CurveType curve)
{
    // Clamp input to [0, 1]
    value = constrain(value, 0.0f, 1.0f);

    switch (curve) {
        case CurveType::LINEAR:
            return value;

        case CurveType::LOG:
            // y = log(1 + x) / log(2)
            return log(1.0f + value) / log(2.0f);

        case CurveType::EXP:
            // y = (exp(x) - 1) / (exp(1) - 1)
            return (exp(value) - 1.0f) / (exp(1.0f) - 1.0f);

        case CurveType::SQUARE:
            // y = x²
            return value * value;

        case CurveType::SQRT:
            // y = √x
            return sqrtf(value);

        case CurveType::SIGMOID:
            // y = 1 / (1 + exp(-12 * (x - 0.5)))
            // S-curve with smooth start and end transitions
            return 1.0f / (1.0f + expf(-12.0f * (value - 0.5f)));

        default:
            return value;
    }
}

/**
 * Aggregate multiple axis values using the specified method.
 * @param values Array of axis values (in degrees)
 * @param count Number of values
 * @param agg Aggregation method
 * @param preserveSign If true, SUM and MAX preserve sign; if false, all methods return magnitude
 * @return Aggregated value
 */
float AudioGenerator::aggregateValues(const float* values, size_t count, AggregationType agg, bool preserveSign)
{
    if (count == 0) {
        return 0.0f;
    }

    if (count == 1) {
        return preserveSign ? values[0] : fabsf(values[0]);
    }

    switch (agg) {
        case AggregationType::SUM: {
            float sum = 0.0f;
            for (size_t i = 0; i < count; i++) {
                sum += values[i];  // Signed sum
            }
            return preserveSign ? sum : fabsf(sum);
        }

        case AggregationType::MANHATTAN: {
            // Manhattan always uses magnitude (|x| + |y| + |z|)
            float sum = 0.0f;
            for (size_t i = 0; i < count; i++) {
                sum += fabsf(values[i]);
            }
            return sum;
        }

        case AggregationType::EUCLIDEAN: {
            // Euclidean always uses magnitude (√(x² + y² + z²))
            float sumSquares = 0.0f;
            for (size_t i = 0; i < count; i++) {
                sumSquares += values[i] * values[i];
            }
            return sqrtf(sumSquares);
        }

        case AggregationType::MAX: {
            // MAX finds the value with largest magnitude, preserving sign if requested
            float maxVal = 0.0f;
            float maxMag = 0.0f;
            for (size_t i = 0; i < count; i++) {
                float mag = fabsf(values[i]);
                if (mag > maxMag) {
                    maxMag = mag;
                    maxVal = values[i];
                }
            }
            return preserveSign ? maxVal : maxMag;
        }

        default:
            return preserveSign ? values[0] : fabsf(values[0]);
    }
}

/**
 * Map orientation to audio parameters using degree-based configuration.
 *
 * Frequency: Uses hz_per_deg for sensitivity, supports bidirectional (min_hz < base_hz)
 * Stereo: Uses full_pan_deg for crossfade zone, center_behavior for 0° audio
 * Amplitude: Uses base + saturation_deg for linear range
 */
void AudioGenerator::mapOrientationToAudio(const OrientationData& orientation)
{
    // Check if audio feedback is enabled (config IS the state)
    if (!isEnabled()) {
        return;
    }

    // Read from active config buffer (lock-free, consistent snapshot)
    const AudioConfigBuffer& cfg = _configBuffers[_activeConfigIndex.load(std::memory_order_acquire)];

    const float pitch = orientation.pitch;
    const float roll = orientation.roll;
    const float yaw = orientation.yaw;

    // 1. FREQUENCY (degree-based with optional bidirectional)
    float frequency = cfg.freqBaseHz;
    if (cfg.freqInputCount > 0) {
        // Extract degree values from each input
        for (size_t i = 0; i < cfg.freqInputCount; i++) {
            _ampValues[i] = cfg.freqInputs[i].extractDegrees(pitch, roll, yaw);
        }

        // Single input: use directly (preserves sign). Multiple inputs: aggregate.
        float aggregated;
        if (cfg.freqInputCount == 1) {
            aggregated = _ampValues[0];
        } else {
            bool needsSign = cfg.freqBidirectional &&
                            (cfg.freqAggregation == AggregationType::SUM ||
                             cfg.freqAggregation == AggregationType::MAX);
            aggregated = aggregateValues(_ampValues, cfg.freqInputCount, cfg.freqAggregation, needsSign);
        }

        // Calculate frequency based on direction
        float absDeg = fabsf(aggregated);
        // Normalize to [0, 1] based on range: how far along the hz_per_deg slope are we?
        // The curve scales the progression, then we multiply by range
        float normalized = constrain(absDeg * cfg.freqHzPerDeg * cfg.freqInvRangeHz, 0.0f, 1.0f);
        float curved = applyCurve(normalized, cfg.freqCurve);
        float deltaHz = curved * cfg.freqRangeHz;

        if (cfg.freqBidirectional && aggregated < 0.0f) {
            // Negative direction: go toward min_hz
            float deltaNeg = curved * cfg.freqNegRangeHz;
            frequency = cfg.freqBaseHz - deltaNeg;
            frequency = constrain(frequency, cfg.freqMinHz, cfg.freqBaseHz);
        } else {
            // Positive direction: go toward max_hz
            frequency = cfg.freqBaseHz + deltaHz;
            frequency = constrain(frequency, cfg.freqBaseHz, cfg.freqMaxHz);
        }
    }

    // 2. STEREO BALANCE (degree-based with center behavior)
    float leftAmp = cfg.stereoCenterL;
    float rightAmp = cfg.stereoCenterR;
    if (cfg.stereoInputCount > 0) {
        // Extract degree values from each input
        for (size_t i = 0; i < cfg.stereoInputCount; i++) {
            _ampValues[i] = cfg.stereoInputs[i].extractDegrees(pitch, roll, yaw);
        }

        // Aggregate - preserve sign for directional panning
        float aggregated = aggregateValues(_ampValues, cfg.stereoInputCount, cfg.stereoAggregation, true);

        if (cfg.stereoInvFullPanDeg == 0.0f) {
            // Hard pan mode (full_pan_deg = 0): binary L/R, center uses center_behavior
            if (aggregated > 0.0f) {
                leftAmp = 0.0f;
                rightAmp = 1.0f;
            } else if (aggregated < 0.0f) {
                leftAmp = 1.0f;
                rightAmp = 0.0f;
            }
            // else: stay at center behavior values
        } else {
            // Linear crossfade from center to ±full_pan_deg
            float t = aggregated * cfg.stereoInvFullPanDeg;  // Normalized to [-1, 1]
            t = constrain(t, -1.0f, 1.0f);

            // Crossfade: at t=0: center values, at t=±1: full pan
            if (t > 0.0f) {
                // Panning right
                leftAmp = cfg.stereoCenterL * (1.0f - t);
                rightAmp = cfg.stereoCenterR + (1.0f - cfg.stereoCenterR) * t;
            } else if (t < 0.0f) {
                // Panning left
                float absT = -t;
                leftAmp = cfg.stereoCenterL + (1.0f - cfg.stereoCenterL) * absT;
                rightAmp = cfg.stereoCenterR * (1.0f - absT);
            }
            // else: stay at center values
        }
    }

    // 3. AMPLITUDE (degree-based with base and saturation)
    float ampOut = 1.0f;
    if (cfg.ampInputCount > 0) {
        // Extract degree values from each input
        for (size_t i = 0; i < cfg.ampInputCount; i++) {
            _ampValues[i] = cfg.ampInputs[i].extractDegrees(pitch, roll, yaw);
        }

        // Aggregate - always use magnitude for amplitude
        float aggregated = aggregateValues(_ampValues, cfg.ampInputCount, cfg.ampAggregation, false);

        // Normalize by saturation_deg and apply curve
        float normalized = constrain(aggregated * cfg.ampInvSaturation, 0.0f, 1.0f);
        float curved = applyCurve(normalized, cfg.ampCurve);

        // Amplitude = base + (1 - base) * curved
        ampOut = cfg.ampBase + (1.0f - cfg.ampBase) * curved;
    }

    // 4. TIMBRE (bidirectional: positive = front/bright, negative = back/dark)
    if (cfg.timbreEnabled) {
        // Extract degree values from each input
        for (size_t i = 0; i < cfg.timbreInputCount; i++) {
            _timbreValues[i] = cfg.timbreInputs[i].extractDegrees(pitch, roll, yaw);
        }

        // Single input: use directly (preserves sign). Multiple inputs: aggregate.
        float aggregated;
        if (cfg.timbreInputCount == 1) {
            aggregated = _timbreValues[0];
        } else {
            // Aggregate - preserve sign for bidirectional (only SUM and MAX support sign)
            bool needsSign = (cfg.timbreAggregation == AggregationType::SUM ||
                             cfg.timbreAggregation == AggregationType::MAX);
            aggregated = aggregateValues(_timbreValues, cfg.timbreInputCount, cfg.timbreAggregation, needsSign);
        }

        // Map to front/back position [0, 1]:
        // - aggregated > 0 → position 0 (front/bright)
        // - aggregated = 0 → position 0.5 (neutral/pure sine)
        // - aggregated < 0 → position 1.0 (back/dark)
        float position = 0.5f;
        if (aggregated > 0.0f) {
            // Moving toward front (position 0)
            float normalized = constrain(aggregated * cfg.timbreInvFrontSaturation, 0.0f, 1.0f);
            float curved = applyCurve(normalized, cfg.timbreCurve);
            position = 0.5f - 0.5f * curved;  // From 0.5 toward 0.0
        } else if (aggregated < 0.0f) {
            // Moving toward back (position 1.0)
            float normalized = constrain(-aggregated * cfg.timbreInvBackSaturation, 0.0f, 1.0f);
            float curved = applyCurve(normalized, cfg.timbreCurve);
            position = 0.5f + 0.5f * curved;  // From 0.5 toward 1.0
        }

        setFrontBackPosition(position);
    }

    // 5. PULSE (deviation from center → pulse frequency)
    if (cfg.pulseEnabled) {
        // Extract degree values from each input
        for (size_t i = 0; i < cfg.pulseInputCount; i++) {
            _pulseValues[i] = cfg.pulseInputs[i].extractDegrees(pitch, roll, yaw);
        }

        // Single input: use magnitude directly. Multiple inputs: aggregate.
        float aggregated;
        if (cfg.pulseInputCount == 1) {
            aggregated = fabsf(_pulseValues[0]);
        } else {
            // Always use magnitude for pulse (deviation from center)
            aggregated = aggregateValues(_pulseValues, cfg.pulseInputCount, cfg.pulseAggregation, false);
        }

        // Normalize and apply curve
        float normalized = constrain(aggregated * cfg.pulseInvSaturation, 0.0f, 1.0f);
        float curved = applyCurve(normalized, cfg.pulseCurve);

        // Map to pulse frequency: 0 at center, interpolate from min to max
        if (curved < 0.01f) {
            // At center (essentially no deviation) - no pulsing
            _pulseTargetFrequency = 0.0f;
        } else {
            // Interpolate between min and max frequency
            _pulseTargetFrequency = cfg.pulseMinFreqHz + curved * (cfg.pulseMaxFreqHz - cfg.pulseMinFreqHz);
        }
    } else {
        _pulseTargetFrequency = 0.0f;
    }

    // 6. SET TONES (apply gain from buffer, smoothing happens in audio task)
    float finalAmplitude = ampOut * cfg.gain;
    _setTones(frequency, leftAmp * finalAmplitude, rightAmp * finalAmplitude);
}

// Static wrapper to call member function
void AudioGenerator::audioTaskWrapper(void *parameter)
{
    AudioGenerator *instance = static_cast<AudioGenerator *>(parameter);
    instance->audioGenerationTask();
}

// Precomputed constants for avoiding division in hot path
static constexpr float INV_TWO_PI = 1.0f / (2.0f * PI);
static constexpr float INV_32768 = 1.0f / 32768.0f;

// Fast inline function to get a sample from the sine table
// phaseToIndex = tableSize / (2 * PI), precomputed to avoid per-sample division
inline int16_t fastSine(float phase, int16_t *sineTable, float phaseToIndex, int tableMask)
{
    int index = (int)(phase * phaseToIndex) & tableMask;
    return sineTable[index];
}

// Normalized version returning float in [-1, 1] range - avoids extra division
inline float fastSineNorm(float phase, int16_t *sineTable, float phaseToIndex, int tableMask)
{
    int index = (int)(phase * phaseToIndex) & tableMask;
    return sineTable[index] * INV_32768;
}

void AudioGenerator::audioGenerationTask()
{

    // Buffer for audio samples with alignment for DMA
    static int16_t __attribute__((aligned(16))) samples[BUFFER_LEN * 2];
    size_t bytes_written;
    unsigned long startTime, endTime, processingTime;

    // Local copies of volatile variables for efficiency
    float leftPhase, leftAmp, leftInc;
    float rightPhase, rightAmp, rightInc;

    while (true)
    {
        TIMING_MARK_CYCLE_IDX(TIMING_IDX_AUDIO_TASK);
        TIMING_START_IDX(TIMING_IDX_AUDIO_TASK);
        static unsigned long lastPrintTime = 0;
        if(millis() - lastPrintTime > 1000) // Print every second
        {
            lastPrintTime = millis();
        }
        startTime = micros(); // Start timing

        // Read smoothing alpha from active config buffer (lock-free)
        float smoothingAlpha = _configBuffers[_activeConfigIndex.load(std::memory_order_acquire)].smoothingAlpha;

        // Grab current parameters and target values
        float targetLeftInc, targetLeftAmp;
        float targetRightInc, targetRightAmp;
        portENTER_CRITICAL(&_mux);
        leftPhase = _leftChannel.phase;
        leftAmp = _leftChannel.amplitude;
        leftInc = _leftChannel.phaseIncrement;
        rightPhase = _rightChannel.phase;
        rightAmp = _rightChannel.amplitude;
        rightInc = _rightChannel.phaseIncrement;

        // Get target values for EMA smoothing
        targetLeftInc = _leftChannel.targetPhaseIncrement;
        targetLeftAmp = _leftChannel.targetAmplitude;
        targetRightInc = _rightChannel.targetPhaseIncrement;
        targetRightAmp = _rightChannel.targetAmplitude;
        portEXIT_CRITICAL(&_mux);

        // Harmonic factors: 2x, 3x, 4x, 5x, 6x, 7x (overtones of fundamental)
        // Lower harmonics create warm/dark "back" perception, high harmonics create bright "front"
        static const float harmonicFactors[NUM_HARMONICS] = {2.0f, 3.0f, 4.0f, 5.0f, 6.0f, 7.0f};
        bool harmonicsEnabled = _harmonicsEnabled.load(std::memory_order_relaxed);

        // Precompute phase-to-index conversion (avoids division per sample)
        const float phaseToIndex = _sineTableSize * INV_TWO_PI;
        const int tableMask = _sineTableSize - 1;  // Works because table size is power of 2

        // Pre-buffer harmonic setup: smooth amplitudes and compute normalization once
        float invNormalizeFactor = 1.0f;
        float harmonicAmp[NUM_HARMONICS];
        constexpr int HARMONIC_STEP = 4;  // Compute harmonics every 4th sample
        constexpr int HARMONIC_POINTS = BUFFER_LEN / HARMONIC_STEP + 1;  // 9 points for 32 samples
        float harmonicSums[HARMONIC_POINTS];

        if (harmonicsEnabled) {
            float normSum = 1.0f;  // Start with fundamental
            for (int h = 0; h < NUM_HARMONICS; h++) {
                // Single smoothing step per buffer (amplitudes change slowly)
                _harmonicAmplitude[h] = _harmonicAmplitude[h] * (1.0f - smoothingAlpha)
                                       + _harmonicTargetAmp[h] * smoothingAlpha;
                harmonicAmp[h] = _harmonicAmplitude[h];
                normSum += harmonicAmp[h];
            }
            invNormalizeFactor = 1.0f / normSum;  // Single division per buffer

            // Precompute harmonic sums at every 4th sample (48 lookups instead of 192)
            // Use average of initial and target phase increment for accuracy
            float avgPhaseInc = (leftInc + targetLeftInc) * 0.5f;

            for (int p = 0; p < HARMONIC_POINTS; p++) {
                float sum = 0.0f;
                for (int h = 0; h < NUM_HARMONICS; h++) {
                    // Calculate phase at sample p * HARMONIC_STEP
                    float phase = _harmonicPhase[h] + avgPhaseInc * harmonicFactors[h] * (p * HARMONIC_STEP);
                    // Wrap phase
                    while (phase >= 2.0f * PI) phase -= 2.0f * PI;
                    sum += fastSineNorm(phase, _sineTable, phaseToIndex, tableMask) * harmonicAmp[h];
                }
                harmonicSums[p] = sum;
            }
        }

        // Pre-buffer pulse setup: read config and smooth pulse frequency
        const AudioConfigBuffer& cfg = _configBuffers[_activeConfigIndex.load(std::memory_order_acquire)];
        bool pulseEnabled = cfg.pulseEnabled;
        float pulseDutyCycle = cfg.pulseDutyCycle;

        // Smooth pulse frequency (once per buffer to avoid per-sample access to target)
        float targetPulseFreq = _pulseTargetFrequency;
        _pulseCurrentFrequency = _pulseCurrentFrequency * (1.0f - smoothingAlpha) + targetPulseFreq * smoothingAlpha;

        // Precompute pulse envelope constants (avoid per-sample division)
        float pulsePhaseInc = 0.0f;
        float pulseActualRamp = 0.0f;
        float pulseInvRamp = 0.0f;
        float pulseDecayStart = 0.0f;
        bool pulseActive = pulseEnabled && _pulseCurrentFrequency > 0.1f;
        bool pulseHardEdge = false;

        if (pulseActive) {
            pulsePhaseInc = _pulseCurrentFrequency / SAMPLE_RATE;
            float rampFraction = (PULSE_RAMP_MS / 1000.0f) * _pulseCurrentFrequency;
            float maxRamp = fminf(pulseDutyCycle, 1.0f - pulseDutyCycle) * 0.5f;
            pulseActualRamp = fminf(rampFraction, maxRamp);

            if (pulseActualRamp < 0.001f) {
                pulseHardEdge = true;
            } else {
                pulseInvRamp = 1.0f / pulseActualRamp;
                pulseDecayStart = pulseDutyCycle - pulseActualRamp;
            }
        }

        // Generate stereo samples with per-sample EMA smoothing
        for (int i = 0; i < BUFFER_LEN; i++)
        {
            // Apply EMA smoothing: current = current * (1 - alpha) + target * alpha
            leftInc = leftInc * (1.0f - smoothingAlpha) + targetLeftInc * smoothingAlpha;
            leftAmp = leftAmp * (1.0f - smoothingAlpha) + targetLeftAmp * smoothingAlpha;
            rightInc = rightInc * (1.0f - smoothingAlpha) + targetRightInc * smoothingAlpha;
            rightAmp = rightAmp * (1.0f - smoothingAlpha) + targetRightAmp * smoothingAlpha;

            // Generate fundamental using optimized lookup (no division)
            float leftSampleF = fastSineNorm(leftPhase, _sineTable, phaseToIndex, tableMask);
            float rightSampleF = fastSineNorm(rightPhase, _sineTable, phaseToIndex, tableMask);

            // Add harmonics using precomputed values with interpolation
            if (harmonicsEnabled) {
                // Interpolate between precomputed harmonic sums (computed every 4th sample)
                int p = i >> 2;  // i / 4
                float t = (i & 3) * 0.25f;  // (i % 4) / 4
                float harmonicSum = harmonicSums[p] + t * (harmonicSums[p + 1] - harmonicSums[p]);
                leftSampleF += harmonicSum;
                rightSampleF += harmonicSum;
                // Apply precomputed normalization (multiply instead of divide)
                leftSampleF *= invNormalizeFactor;
                rightSampleF *= invNormalizeFactor;
            }

            // Calculate pulse envelope using precomputed constants (no per-sample division)
            float pulseEnv = 1.0f;
            if (pulseActive) {
                _pulsePhase += pulsePhaseInc;
                if (_pulsePhase >= 1.0f) _pulsePhase -= 1.0f;

                if (pulseHardEdge) {
                    pulseEnv = (_pulsePhase < pulseDutyCycle) ? 1.0f : 0.0f;
                } else if (_pulsePhase < pulseActualRamp) {
                    pulseEnv = _pulsePhase * pulseInvRamp;  // Attack ramp
                } else if (_pulsePhase < pulseDecayStart) {
                    pulseEnv = 1.0f;  // Full ON plateau
                } else if (_pulsePhase < pulseDutyCycle) {
                    pulseEnv = (pulseDutyCycle - _pulsePhase) * pulseInvRamp;  // Decay ramp
                } else {
                    pulseEnv = 0.0f;  // OFF phase
                }
            }

            // Convert to int16 with amplitude, volume, and pulse envelope
            int16_t leftSample = (int16_t)(leftSampleF * leftAmp * _volume * pulseEnv * 32767.0f);
            int16_t rightSample = (int16_t)(rightSampleF * rightAmp * _volume * pulseEnv * 32767.0f);

            // Store final mixed samples
            samples[i * 2] = leftSample;
            samples[i * 2 + 1] = rightSample;

            leftPhase += leftInc;
            if (leftPhase >= 2.0f * PI)
                leftPhase -= 2.0f * PI;

            rightPhase += rightInc;
            if (rightPhase >= 2.0f * PI)
                rightPhase -= 2.0f * PI;
        }

        // Add external tone if active (separate loop to avoid per-sample atomic check)
        if (_toneActive.load(std::memory_order_relaxed)) {
            for (int i = 0; i < BUFFER_LEN; i++) {
                int16_t tone = generateTone();
                samples[i * 2] += tone;
                samples[i * 2 + 1] += tone;
            }
        }

        // Update harmonic phases for next buffer (advance by full buffer length)
        if (harmonicsEnabled) {
            float avgPhaseInc = (leftInc + targetLeftInc) * 0.5f;
            for (int h = 0; h < NUM_HARMONICS; h++) {
                _harmonicPhase[h] += avgPhaseInc * harmonicFactors[h] * BUFFER_LEN;
                while (_harmonicPhase[h] >= 2.0f * PI) _harmonicPhase[h] -= 2.0f * PI;
            }
        }

        // After processing the buffer, update the global phase and parameter state
        portENTER_CRITICAL(&_mux);
        _leftChannel.phase = leftPhase;
        _leftChannel.phaseIncrement = leftInc;
        _leftChannel.amplitude = leftAmp;
        _rightChannel.phase = rightPhase;
        _rightChannel.phaseIncrement = rightInc;
        _rightChannel.amplitude = rightAmp;
        portEXIT_CRITICAL(&_mux);
        endTime = micros();
        processingTime = endTime - startTime;
        TIMING_END_IDX(TIMING_IDX_AUDIO_TASK);  // End timing BEFORE DMA blocking write

        // Write the buffer to I2S (with timeout to prevent hanging)
        // This blocks waiting for DMA buffer space - not counted in timing
        esp_err_t result = i2s_write(I2S_NUM_0, samples, BUFFER_LEN * 2 * sizeof(int16_t), &bytes_written, 10);

        _totalBuffersWritten++;

        // Check for underrun conditions
        if (result != ESP_OK || bytes_written < BUFFER_LEN * 2 * sizeof(int16_t))
        {
            _underrunCount++;
            _lastWriteSuccessful = false;

            // Log every 100th underrun to avoid flooding the serial console
            if (_underrunCount % 100 == 1)
            {
                logger.printf("Buffer underrun detected! Count: %u/%u (%.2f%%) Processing time: %lu μs\n",
                              _underrunCount,
                              _totalBuffersWritten,
                              (_underrunCount * 100.0f) / _totalBuffersWritten,
                              processingTime);
            }
        }
        else
        {
            _lastWriteSuccessful = true;
        }
    }
}

// Generic tone API
void AudioGenerator::playTone(float frequency, float amplitude, uint32_t durationMs) {
    if (frequency <= 0.0f || amplitude <= 0.0f || durationMs == 0) {
        return;
    }

    // Convert duration to samples and set tone parameters atomically
    uint32_t durationSamples = (durationMs * SAMPLE_RATE) / 1000;
    _toneFrequency.store(frequency);
    _toneAmplitude.store(amplitude);
    _toneRemainingSamples.store(durationSamples);
    _toneNeedsUpdate.store(true);
    _toneActive.store(true);
}

int16_t AudioGenerator::generateTone() {
    // Quick check - most common case (no tone playing)
    if (!_toneActive.load()) {
        return 0;
    }

    // Update parameters only when needed
    if (_toneNeedsUpdate.load()) {
        _toneLocalRemainingSamples = _toneRemainingSamples.load();
        if (_toneLocalRemainingSamples == 0) {
            _toneActive.store(false);
            return 0;
        }
        _toneCachedFrequency = _toneFrequency.load();
        _toneCachedAmplitude = _toneAmplitude.load();
        _toneCachedPhaseIncrement = 2.0f * PI * _toneCachedFrequency / SAMPLE_RATE;
        _toneNeedsUpdate.store(false);
    }

    // Fast countdown and generation
    _toneLocalRemainingSamples--;
    if (_toneLocalRemainingSamples == 0) {
        _toneActive.store(false);
        _toneNeedsUpdate.store(true); // Reset for next tone
        return 0;
    }

    // Generate sample (compute phase-to-index here since generateTone called less frequently)
    const float phaseToIndex = _sineTableSize * INV_TWO_PI;
    const int tableMask = _sineTableSize - 1;
    int16_t tone = (int16_t)(_toneCachedAmplitude * _volume * fastSine(_tonePhase, _sineTable, phaseToIndex, tableMask));

    _tonePhase += _toneCachedPhaseIncrement;
    if (_tonePhase >= 2.0f * PI) {
        _tonePhase -= 2.0f * PI;
    }

    return tone;
}

void AudioGenerator::playPowerOnTones() {
    // Ascending tones: G4 -> C5 -> E5
    constexpr float AMPLITUDE = 0.3f;
    constexpr uint32_t TONE_DURATION_MS = 180;
    constexpr uint32_t FINAL_DURATION_MS = 200;
    constexpr uint32_t GAP_MS = 180;
    constexpr uint32_t FINAL_GAP_MS = 250;

    playTone(392.0f, AMPLITUDE, TONE_DURATION_MS);  // G4
    delay(GAP_MS);
    playTone(523.0f, AMPLITUDE, TONE_DURATION_MS);  // C5
    delay(GAP_MS);
    playTone(659.0f, AMPLITUDE, FINAL_DURATION_MS); // E5
    delay(FINAL_GAP_MS);
}

void AudioGenerator::playPowerOffTones() {
    // Descending tones: E5 -> C5 -> G4
    constexpr float AMPLITUDE = 0.3f;
    constexpr uint32_t TONE_DURATION_MS = 180;
    constexpr uint32_t FINAL_DURATION_MS = 200;
    constexpr uint32_t GAP_MS = 180;
    constexpr uint32_t FINAL_GAP_MS = 250;

    playTone(659.0f, AMPLITUDE, TONE_DURATION_MS);  // E5
    delay(GAP_MS);
    playTone(523.0f, AMPLITUDE, TONE_DURATION_MS);  // C5
    delay(GAP_MS);
    playTone(392.0f, AMPLITUDE, FINAL_DURATION_MS); // G4
    delay(FINAL_GAP_MS);
}

void AudioGenerator::enableHarmonics(bool enable) {
    _harmonicsEnabled.store(enable);
    if (!enable) {
        // Reset harmonic phases and amplitudes
        for (int i = 0; i < NUM_HARMONICS; i++) {
            _harmonicPhase[i] = 0.0f;
            _harmonicAmplitude[i] = 0.0f;
            _harmonicTargetAmp[i] = 0.0f;
        }
    }
}

void AudioGenerator::setFrontBackPosition(float position) {
    position = constrain(position, 0.0f, 1.0f);

    // Front/back perception via harmonic content:
    // Front (0.0): Strong high harmonics (6x, 7x) create bright, forward sound
    // Back (1.0): Strong low harmonics (2x, 3x) create warm, dark sound
    //
    // Index mapping: 0=2x, 1=3x, 2=4x, 3=5x, 4=6x, 5=7x
    //
    // Continuous crossfade between front and back characteristics

    // Front amplitudes (position 0.0): minimal low harmonics, peak at 6x/7x
    static const float frontAmps[NUM_HARMONICS] = {0.05f, 0.05f, 0.15f, 0.30f, 0.50f, 0.60f};

    // Back amplitudes (position 1.0): strong low harmonics, minimal high harmonics
    static const float backAmps[NUM_HARMONICS] = {0.60f, 0.50f, 0.30f, 0.15f, 0.05f, 0.05f};

    // Direct crossfade between front and back (no neutral zone)
    for (int i = 0; i < NUM_HARMONICS; i++) {
        _harmonicTargetAmp[i] = frontAmps[i] * (1.0f - position) + backAmps[i] * position;
    }
}

float AudioGenerator::calculatePulseEnvelope(float phase, float dutyCycle, float pulseFrequency) {
    // phase: 0.0-1.0 through one pulse cycle
    // dutyCycle: fraction of cycle that is ON (0.0-1.0)
    // pulseFrequency: current pulse frequency (used to calculate ramp duration)
    //
    // Envelope shape:
    //   [attack ramp] [full ON] [decay ramp] [OFF]
    //   |<---- duty cycle ---->|
    //
    // The ramp time is fixed at PULSE_RAMP_MS (5ms), but we need to express it
    // as a fraction of the cycle period.

    if (pulseFrequency <= 0.0f || dutyCycle <= 0.0f) {
        return 1.0f;  // No pulsing
    }

    // Calculate ramp as fraction of one cycle
    // rampFraction = rampTime / cyclePeriod = (PULSE_RAMP_MS/1000) * pulseFrequency
    float rampFraction = (PULSE_RAMP_MS / 1000.0f) * pulseFrequency;

    // Clamp ramp to not exceed half of duty cycle or half of off time
    // This ensures we always have valid attack/decay/on/off phases
    float maxRamp = fminf(dutyCycle, 1.0f - dutyCycle) * 0.5f;
    float actualRamp = fminf(rampFraction, maxRamp);

    // Ensure we have some ramp (avoid division by zero)
    if (actualRamp < 0.001f) {
        // Hard on/off transition
        return (phase < dutyCycle) ? 1.0f : 0.0f;
    }

    // Calculate envelope based on phase position
    if (phase < actualRamp) {
        // Attack ramp (rising edge): 0 -> 1
        return phase / actualRamp;
    } else if (phase < dutyCycle - actualRamp) {
        // Full ON plateau
        return 1.0f;
    } else if (phase < dutyCycle) {
        // Decay ramp (falling edge): 1 -> 0
        return (dutyCycle - phase) / actualRamp;
    } else {
        // OFF phase
        return 0.0f;
    }
}
