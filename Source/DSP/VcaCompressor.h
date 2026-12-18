#pragma once

#include <juce_dsp/juce_dsp.h>
#include <array>
#include <atomic>
#include "Adaa.h"

/*  dbx-style compressor: feed-forward, true RMS detection, VCA gain stage.

    - The detector taps the input (feed-forward), squares it and averages it: true RMS,
      worked out in the dB (log) domain like an RMS detector chip.
    - No attack/release knobs. Timing is program dependent, after the classic spec:
      the further the level jumps above threshold, the faster it grabs (about 15 ms for
      10 dB, 5 ms for 20 dB, 3 ms for 30 dB), and it recovers at a constant 120 dB/s.
    - OVER EASY: a 10 dB soft knee around the threshold.
    - The VCA adds a little asymmetric colour when it works hard, then a gentle soft clip.
    - Zero latency; the colour stage uses ADAA instead of oversampling.
*/
class VcaCompressor
{
public:
    struct Settings
    {
        float thresholdDb = -20.0f;
        float ratio = 4.0f;            // >= 20 means infinity
        bool  overEasy = true;
        float outputDb = 0.0f;
        float scHpfHz = 0.0f, timing = 1.0f, colour = 0.4f, mix = 1.0f;   // from the voice
        float detectorMs = 2.0f;       // RMS averaging time
        float holdMs = 0.0f;           // release starts this long after the last peak
        bool  bypass = false;
    };

    static constexpr float infiniteRatio = 20.0f;
    static constexpr float kneeDb = 10.0f;

    void prepare (double sampleRate, int numChannels);
    void reset();
    void setSettings (const Settings&);
    void process (juce::AudioBuffer<float>&, int numSamples, int numChannels);

    // Meter feeds (linear rectified averages), gain reduction in dB, and threshold state
    float getInputLevel() const noexcept         { return inMeter.load (std::memory_order_relaxed); }
    float getOutputLevel() const noexcept        { return outMeter.load (std::memory_order_relaxed); }
    float getGainReductionDb() const noexcept    { return grMeter.load (std::memory_order_relaxed); }
    /** -1 below threshold, 0 in the OVER EASY region, +1 above. */
    int   getThresholdState() const noexcept     { return thresholdState.load (std::memory_order_relaxed); }

    /** Static curve, for tests: output level for an input level (dB). */
    float staticGainDb (float levelDb) const noexcept;

private:
    double fs = 44100.0;
    int channels = 2;
    Settings settings;

    juce::dsp::StateVariableTPTFilter<float> scHpf;
    float hpfNow = -1.0f;

    float meanSquare = 0.0f, rmsCoeff = 0.0f;
    float grDb = 0.0f;
    int holdLeft = 0;                       // current gain change (<= 0)

    adaa::Triode vcaCurve;
    std::array<adaa::ResidualADAA<adaa::Triode>, 2> vcaStage;
    std::array<float, 2> dcIn {}, dcOut {};
    float dcCoeff = 0.0f;

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> outGain { 1.0f };
    juce::SmoothedValue<float> colour { 0.4f }, mix { 1.0f }, active { 1.0f };

    float inAvg = 0.0f, outAvg = 0.0f, meterCoeff = 0.0f;
    std::atomic<float> inMeter { 0.0f }, outMeter { 0.0f }, grMeter { 0.0f };
    std::atomic<int> thresholdState { -1 };
};
