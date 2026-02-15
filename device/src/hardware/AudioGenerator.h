#ifndef AUDIO_GENERATOR_H
#define AUDIO_GENERATOR_H

#include "../compat/ArduinoCompat.h"
#include <atomic>
#include "driver/i2s.h"
#include "esp_rom_gpio.h"
#include "soc/gpio_sig_map.h"
#include "../system/Logger.h"
#include "../system/PinConfig.h"
#include "../types/OrientationTypes.h"
#include "../config/AudioConfig.h"
#include "../types/IConfigState.h"

// I2S pin configuration from PinConfig.h
// Note: Using LEFT channel pins for I2S configuration
#define I2S_BCK PIN_AUDIO_LEFT_BCLK
#define I2S_WS PIN_AUDIO_LEFT_LRCLK
#define I2S_DATA PIN_AUDIO_LEFT_DIN

// Audio configuration
#define SAMPLE_RATE 96000 // Increased sample rate for lower latency
#define BUFFER_LEN 32    // Increased buffer size for stability

// Audio channel definitions
#define AUDIO_LEFT  true
#define AUDIO_RIGHT false

// Audio parameters structure for atomic updates
struct AudioChannel
{
    float amplitude;      // Amplitude (0.0-1.0)
    float phase;          // Current phase (0.0-2π)
    float phaseIncrement; // Phase increment per sample

    float targetFrequency;
    float targetAmplitude;
    float targetPhaseIncrement;
};

/**
 * @brief Double-buffered audio configuration for lock-free hot path access
 *
 * Contains both the configuration values and precomputed derived values.
 * Writer updates inactive buffer, then atomically swaps index.
 * Reader always gets a complete, consistent snapshot.
 *
 * Uses degree-based parameters for intuitive configuration:
 * - Frequency: hz_per_deg, min_hz, max_hz, bidirectional support
 * - Stereo: full_pan_deg with center behavior
 * - Amplitude: base amplitude and saturation_deg
 */
struct AudioConfigBuffer {
    // Frequency inputs and parameters (degree-based)
    AxisInput freqInputs[MAX_AXIS_INPUTS];
    size_t freqInputCount;
    float freqBaseHz;       // Center frequency at 0°
    float freqMinHz;        // Minimum frequency (for bidirectional)
    float freqMaxHz;        // Maximum frequency
    float freqHzPerDeg;     // Hz change per degree
    CurveType freqCurve;
    AggregationType freqAggregation;
    bool freqBidirectional; // Precomputed: min_hz < base_hz
    float freqRangeHz;      // Precomputed: freqMaxHz - freqBaseHz
    float freqInvRangeHz;   // Precomputed: 1.0 / (freqMaxHz - freqBaseHz)
    float freqNegRangeHz;   // Precomputed: freqBaseHz - freqMinHz (for bidirectional)

    // Stereo balance inputs and parameters (degree-based)
    AxisInput stereoInputs[MAX_AXIS_INPUTS];
    size_t stereoInputCount;
    float stereoFullPanDeg;      // Degrees for full L/R pan
    float stereoCenterL;         // Precomputed from center_behavior
    float stereoCenterR;         // Precomputed from center_behavior
    float stereoInvFullPanDeg;   // Precomputed: 1.0 / full_pan_deg (or 0 if hard pan)
    AggregationType stereoAggregation;

    // Amplitude inputs and parameters (degree-based)
    AxisInput ampInputs[MAX_AXIS_INPUTS];
    size_t ampInputCount;
    float ampBase;           // Base amplitude at 0°
    float ampSaturationDeg;  // Degrees for full amplitude
    float ampInvSaturation;  // Precomputed: 1.0 / saturation_deg
    CurveType ampCurve;
    AggregationType ampAggregation;

    // Timbre inputs and parameters (degree-based, bidirectional)
    AxisInput timbreInputs[MAX_AXIS_INPUTS];
    size_t timbreInputCount;
    float timbreFrontSaturationDeg;   // Degrees for 100% front (bright)
    float timbreBackSaturationDeg;    // Degrees for 100% back (dark)
    float timbreInvFrontSaturation;   // Precomputed: 1.0 / front_saturation_deg
    float timbreInvBackSaturation;    // Precomputed: 1.0 / back_saturation_deg
    CurveType timbreCurve;
    AggregationType timbreAggregation;
    bool timbreEnabled;               // True if inputCount > 0

    // Pulse parameters (for pulsed amplitude modulation)
    AxisInput pulseInputs[MAX_AXIS_INPUTS];
    size_t pulseInputCount;
    float pulseMinFreqHz;        // Minimum pulse frequency (default: 4)
    float pulseMaxFreqHz;        // Maximum pulse frequency (default: 8)
    float pulseSaturationDeg;    // Degrees for max pulse rate
    float pulseInvSaturation;    // Precomputed: 1.0 / saturation_deg
    float pulseDutyCycle;        // ON time ratio (default: 0.7)
    CurveType pulseCurve;
    AggregationType pulseAggregation;
    bool pulseEnabled;           // True if inputCount > 0

    // Global parameters
    float gain;
    float smoothingAlpha;   // Precomputed from smoothing_ms for EMA

    // Default initialization
    AudioConfigBuffer()
        : freqInputCount(0)
        , freqBaseHz(400.0f)
        , freqMinHz(400.0f)
        , freqMaxHz(1200.0f)
        , freqHzPerDeg(80.0f)
        , freqCurve(CurveType::LINEAR)
        , freqAggregation(AggregationType::EUCLIDEAN)
        , freqBidirectional(false)
        , freqRangeHz(800.0f)           // 1200 - 400
        , freqInvRangeHz(1.0f / 800.0f)
        , freqNegRangeHz(0.0f)          // 400 - 400
        , stereoInputCount(0)
        , stereoFullPanDeg(15.0f)
        , stereoCenterL(0.5f)
        , stereoCenterR(0.5f)
        , stereoInvFullPanDeg(1.0f / 15.0f)
        , stereoAggregation(AggregationType::SUM)
        , ampInputCount(0)
        , ampBase(0.0f)
        , ampSaturationDeg(10.0f)
        , ampInvSaturation(1.0f / 10.0f)
        , ampCurve(CurveType::SQRT)
        , ampAggregation(AggregationType::EUCLIDEAN)
        , timbreInputCount(0)
        , timbreFrontSaturationDeg(15.0f)
        , timbreBackSaturationDeg(15.0f)
        , timbreInvFrontSaturation(1.0f / 15.0f)
        , timbreInvBackSaturation(1.0f / 15.0f)
        , timbreCurve(CurveType::LINEAR)
        , timbreAggregation(AggregationType::SUM)
        , timbreEnabled(false)
        , pulseInputCount(0)
        , pulseMinFreqHz(4.0f)
        , pulseMaxFreqHz(8.0f)
        , pulseSaturationDeg(15.0f)
        , pulseInvSaturation(1.0f / 15.0f)
        , pulseDutyCycle(0.7f)
        , pulseCurve(CurveType::LINEAR)
        , pulseAggregation(AggregationType::EUCLIDEAN)
        , pulseEnabled(false)
        , gain(1.0f)
        , smoothingAlpha(0.0f)  // Will be computed properly in applyConfig
    {}
};

class AudioGenerator : public IConfigState<AudioConfig>
{
public:
    AudioGenerator();

    // Initialize the audio generator
    bool begin();

    // Set tone parameters (both channels with same frequency and amplitude)
    void setTone(float frequency, float amplitude);

    void setVolume(float volume);
    float getVolume();

    // IConfigState interface - config IS the enabled state
    void applyConfig(const AudioConfig* config) override;
    bool isEnabled() const override;

    // Get current config (for runtime queries)
    AudioConfig getAudioConfig() const;

    // Legacy gain setter (for backward compatibility during migration)
    void setGain(float gain);

    // Get current parameters
    float getFrequency(bool isLeftChannel);
    float getAmplitude(bool isLeftChannel);

    // Map orientation to audio parameters (main API)
    void mapOrientationToAudio(const OrientationData& orientation);

    // Generic tone API for timed tones (metronome, alerts, etc.)
    void playTone(float frequency, float amplitude, uint32_t durationMs);

    // Power state audio feedback
    void playPowerOnTones();   // Ascending: G4 -> C5 -> E5
    void playPowerOffTones();  // Descending: E5 -> C5 -> G4

    uint32_t getUnderrunCount() { return _underrunCount; }
    uint32_t getTotalBuffersWritten() { return _totalBuffersWritten; }
    float getUnderrunPercentage()
    {
        return _totalBuffersWritten > 0 ? (_underrunCount * 100.0f) / _totalBuffersWritten : 0;
    }
    bool wasLastWriteSuccessful() { return _lastWriteSuccessful; }

private:
    // Logger instance
    Logger& logger = Logger::getInstance();

    // For buffer underrun detection
    uint32_t _underrunCount;
    uint32_t _totalBuffersWritten;
    bool _lastWriteSuccessful;

    float _volume = 1.0f;

    // Audio configuration (kept for getAudioConfig() API)
    AudioConfig _audioConfig;

    // Double-buffered config for lock-free hot path access
    // Writer updates inactive buffer, then atomically swaps index
    AudioConfigBuffer _configBuffers[2];
    std::atomic<uint8_t> _activeConfigIndex{0};

    // Preallocated work arrays for aggregation
    float _ampValues[MAX_AXIS_INPUTS];
    float _timbreValues[MAX_AXIS_INPUTS];
    float _pulseValues[MAX_AXIS_INPUTS];

    // Generic tone state (for playTone API)
    std::atomic<bool> _toneActive{false};
    std::atomic<float> _toneFrequency{0.0f};
    std::atomic<float> _toneAmplitude{0.0f};
    std::atomic<uint32_t> _toneRemainingSamples{0};
    
    // Cached tone parameters for performance (updated once per tone)
    float _toneCachedFrequency = 0.0f;
    float _toneCachedAmplitude = 0.0f;
    float _toneCachedPhaseIncrement = 0.0f;
    float _tonePhase = 0.0f;
    uint32_t _toneLocalRemainingSamples = 0;
    std::atomic<bool> _toneNeedsUpdate{true};

    // Task handle for audio generation
    TaskHandle_t _taskHandle;

    // Audio channels
    AudioChannel _leftChannel;
    AudioChannel _rightChannel;

    // Harmonic generation state (6 overtones: 2x, 3x, 4x, 5x, 6x, 7x fundamental)
    static const int NUM_HARMONICS = 6;
    float _harmonicPhase[NUM_HARMONICS];         // Phase accumulators
    float _harmonicPhaseInc[NUM_HARMONICS];      // Phase increments (derived from fundamental)
    float _harmonicAmplitude[NUM_HARMONICS];     // Current amplitude (0.0-1.0)
    float _harmonicTargetAmp[NUM_HARMONICS];     // Target amplitude for smoothing
    std::atomic<bool> _harmonicsEnabled{false};

    // Pulse modulation state
    float _pulsePhase;               // 0.0 to 1.0 cycle position
    float _pulseTargetFrequency;     // Target pulse frequency from orientation
    float _pulseCurrentFrequency;    // Smoothed pulse frequency
    static constexpr float PULSE_RAMP_MS = 5.0f;  // Attack/decay ramp time

    // Spinlock for atomic operations
    portMUX_TYPE _mux;

    // Sine table for fast sine wave generation
    int16_t *_sineTable;
    int _sineTableSize;

    // Initialize I2S
    void initI2S();

    // Initialize sine table
    void initSineTable();

    // Audio generation task (static wrapper for member function)
    static void audioTaskWrapper(void *parameter);

    // Actual audio generation method
    void audioGenerationTask();

    // Batched stereo tone setting (single lock for both channels)
    void _setTones(float frequency, float leftAmplitude, float rightAmplitude);

    // Harmonic control for timbre (front/back perception)
    void enableHarmonics(bool enable);
    void setFrontBackPosition(float position);  // 0.0 = front (bright), 1.0 = back (dark)

    // Audio processing methods
    float applyCurve(float value, CurveType curve);

    /**
     * Aggregate multiple axis values using the specified method.
     * @param values Array of axis values (in degrees)
     * @param count Number of values
     * @param agg Aggregation method
     * @param preserveSign If true, SUM and MAX preserve sign; if false, all methods return magnitude
     * @return Aggregated value
     */
    float aggregateValues(const float* values, size_t count, AggregationType agg, bool preserveSign = false);

    /**
     * Calculate pulse envelope with soft attack/decay edges.
     * @param phase Current phase in cycle (0.0-1.0)
     * @param dutyCycle Fraction of cycle that is ON (0.0-1.0)
     * @param pulseFrequency Current pulse frequency for ramp calculation
     * @return Envelope value (0.0-1.0)
     */
    float calculatePulseEnvelope(float phase, float dutyCycle, float pulseFrequency);

    // Generic tone generation
    int16_t generateTone();
};

// Global instance declaration (defined in main.cpp)
extern AudioGenerator* audioGenerator;

#endif // AUDIO_GENERATOR_H