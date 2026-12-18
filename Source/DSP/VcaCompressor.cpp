#include "VcaCompressor.h"

#include <cmath>

using namespace juce;

void VcaCompressor::prepare (double sampleRate, int numChannels)
{
    fs = sampleRate;
    channels = jlimit (1, 2, numChannels);

    scHpf.prepare ({ fs, 4096, 2 });
    scHpf.setType (dsp::StateVariableTPTFilterType::highpass);
    scHpf.setResonance (1.0f / MathConstants<float>::sqrt2);
    hpfNow = -1.0f;

    meterCoeff = (float) std::exp (-1.0 / (0.010 * fs));
    dcCoeff = (float) std::exp (-MathConstants<double>::twoPi * 8.0 / fs);
    vcaCurve.set (1.0, 0.15);

    outGain.reset (fs, 0.03);
    colour.reset (fs, 0.05);
    mix.reset (fs, 0.05);
    active.reset (fs, 0.02);

    setSettings (settings);
    reset();
}

void VcaCompressor::reset()
{
    scHpf.reset();
    meanSquare = grDb = 0.0f;
    holdLeft = 0;
    for (auto& v : vcaStage) v.reset();
    dcIn = {}; dcOut = {};
    inAvg = outAvg = 0.0f;
    outGain.setCurrentAndTargetValue (outGain.getTargetValue());
    colour.setCurrentAndTargetValue (colour.getTargetValue());
    mix.setCurrentAndTargetValue (mix.getTargetValue());
    active.setCurrentAndTargetValue (active.getTargetValue());
}

void VcaCompressor::setSettings (const Settings& s)
{
    settings = s;
    // RMS averaging window: short enough to follow transients, long enough to read loudness
    rmsCoeff = (float) std::exp (-1.0 / (jmax (0.5f, s.detectorMs) * 0.001 * fs));
    outGain.setTargetValue (Decibels::decibelsToGain (s.outputDb));
    colour.setTargetValue (jlimit (0.0f, 1.0f, s.colour));
    mix.setTargetValue (jlimit (0.0f, 1.0f, s.mix));
    active.setTargetValue (s.bypass ? 0.0f : 1.0f);

    if (std::abs (s.scHpfHz - hpfNow) > 0.5f)
    {
        hpfNow = s.scHpfHz;
        if (hpfNow > 0.0f)
            scHpf.setCutoffFrequency (jmin (hpfNow, (float) fs * 0.4f));
    }
}

float VcaCompressor::staticGainDb (float level) const noexcept
{
    const float slope = settings.ratio >= infiniteRatio ? -1.0f : 1.0f / jmax (1.0f, settings.ratio) - 1.0f;
    const float over = level - settings.thresholdDb;
    if (! settings.overEasy)
        return over > 0.0f ? slope * over : 0.0f;
    if (2.0f * over > kneeDb)  return slope * over;
    if (2.0f * over > -kneeDb) return slope * (over + kneeDb * 0.5f) * (over + kneeDb * 0.5f) / (2.0f * kneeDb);
    return 0.0f;
}

void VcaCompressor::process (AudioBuffer<float>& buf, int n, int numChannelsIn)
{
    const int numCh = jmin (numChannelsIn, channels, buf.getNumChannels());
    if (n <= 0 || numCh <= 0) return;

    const bool useHpf = hpfNow > 0.0f;
    const float releasePerSample = 120.0f / (float) fs / jmax (0.2f, settings.timing);   // dB per sample
    const float chScale = 1.0f / (float) numCh;
    const int holdSamples = (int) (settings.holdMs * 0.001 * fs);
    int state = -1;

    for (int i = 0; i < n; ++i)
    {
        // ---- Sidechain: tapped from the input (feed-forward), true RMS, linked
        float sq = 0.0f, inAbs = 0.0f;
        for (int c = 0; c < numCh; ++c)
        {
            const float x = buf.getSample (c, i);
            const float d = useHpf ? scHpf.processSample (c, x) : x;
            sq += d * d;
            inAbs += std::abs (x);
        }
        meanSquare = rmsCoeff * meanSquare + (1.0f - rmsCoeff) * sq * chScale;
        const float levelDb = meanSquare > 1.0e-12f ? 10.0f * std::log10 (meanSquare) + 3.01f : -120.0f;   // sine RMS read as its peak level

        // ---- Gain computer
        const float target = staticGainDb (levelDb);
        const float over = levelDb - settings.thresholdDb;
        state = over > kneeDb * 0.5f || (! settings.overEasy && over > 0.0f) ? 1 : (settings.overEasy && over > -kneeDb * 0.5f ? 0 : -1);

        // ---- Program-dependent ballistics
        if (target < grDb)
        {
            // The further the level is above threshold, the faster it grabs:
            // ~15 ms at 10 dB, ~5 ms at 20 dB, ~3 ms at 30 dB over
            const float overDb = jmax (1.0f, levelDb - settings.thresholdDb);
            const float tcMs = jlimit (0.5f, 40.0f, 576.0f * std::pow (overDb, -1.585f)) * settings.timing;
            const float a = std::exp (-1.0f / (tcMs * 0.001f * (float) fs));
            grDb = a * grDb + (1.0f - a) * target;
            holdLeft = holdSamples;
        }
        else if (holdLeft > 0)
            --holdLeft;                                       // ride over the ripple between low-note peaks
        else
            grDb = jmin (target, grDb + releasePerSample);   // constant-rate recovery, like the original

        const float gain = std::pow (10.0f, grDb * 0.05f);

        // ---- VCA, colour, mix, output
        const float col = colour.getNextValue();
        const float m = mix.getNextValue();
        const float og = outGain.getNextValue();
        const float on = active.getNextValue();
        const float drive = 1.0f + 2.5f * col * jlimit (0.0f, 1.0f, -grDb / 20.0f);   // the harder it works, the more colour

        float outAbs = 0.0f;
        for (int c = 0; c < numCh; ++c)
        {
            const float dry = buf.getSample (c, i);
            float y = dry * gain;

            // Asymmetric VCA colour on the distortion residual only (stays clean when quiet)
            const float r = (float) vcaStage[(size_t) c].process (vcaCurve, y * drive) / drive;
            const float rDc = r - dcIn[(size_t) c] + dcCoeff * dcOut[(size_t) c];
            dcIn[(size_t) c] = r; dcOut[(size_t) c] = rDc;
            y += col * rDc;

            y = (dry + m * (y - dry)) * og;

            // Gentle soft clip near full scale
            const float ay = std::abs (y);
            if (ay > 0.8f)
                y = std::copysign (0.8f + 0.2f * std::tanh ((ay - 0.8f) / 0.2f), y);

            y = on >= 1.0f ? y : dry + on * (y - dry);
            buf.setSample (c, i, y);
            outAbs += std::abs (y);
        }

        inAvg  = meterCoeff * inAvg  + (1.0f - meterCoeff) * inAbs * chScale;
        outAvg = meterCoeff * outAvg + (1.0f - meterCoeff) * outAbs * chScale;
    }

    if (meanSquare < 1.0e-15f) meanSquare = 0.0f;
    if (inAvg < 1.0e-9f) inAvg = 0.0f;
    if (outAvg < 1.0e-9f) outAvg = 0.0f;
    inMeter.store (inAvg, std::memory_order_relaxed);
    outMeter.store (outAvg, std::memory_order_relaxed);
    grMeter.store (settings.bypass ? 0.0f : -grDb, std::memory_order_relaxed);
    thresholdState.store (state, std::memory_order_relaxed);
}
