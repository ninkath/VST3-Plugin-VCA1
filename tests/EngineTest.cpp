// Offline measurements of the VCA1 compressor engine (all three voices sets are checked
// by building this test three times with different VCA1_VARIANT values).
#include <juce_dsp/juce_dsp.h>
#include "../Source/DSP/VcaCompressor.h"
#include "../Source/Variant.h"
#include <cstdio>
#include <cmath>

using namespace juce;
using Signal = std::vector<float>;
using S = VcaCompressor::Settings;
static constexpr double fs = 48000.0;
static double db (double v) { return Decibels::gainToDecibels (v, -200.0); }

static Signal sineBurst (double f, std::vector<std::pair<double, float>> segments)   // (seconds, dBFS)
{
    Signal s; double t = 0;
    for (auto [sec, lvl] : segments)
    {
        const float a = lvl < -150 ? 0.0f : Decibels::decibelsToGain (lvl);
        for (int i = 0; i < (int) (sec * fs); ++i, t += 1.0 / fs) s.push_back (a * (float) std::sin (MathConstants<double>::twoPi * f * t));
    }
    return s;
}

struct Out { Signal y; std::vector<float> gr; };
static Out run (const Signal& in, S s)
{
    VcaCompressor c; c.setSettings (s); c.prepare (fs, 2);
    AudioBuffer<float> buf (2, 1); Out o;
    for (auto x : in)
    {
        buf.setSample (0, 0, x); buf.setSample (1, 0, x);
        c.process (buf, 1, 2);
        o.y.push_back (buf.getSample (0, 0)); o.gr.push_back (c.getGainReductionDb());
    }
    return o;
}

static double amp (const Signal& x, size_t from, size_t to, double f)
{
    double re = 0, im = 0;
    for (size_t i = from; i < to; ++i) { const double ph = MathConstants<double>::twoPi * f * (double) i / fs; re += x[i] * std::cos (ph); im += x[i] * std::sin (ph); }
    return 2.0 * std::sqrt (re * re + im * im) / (double) (to - from);
}

// Instrument-like test signals
static Signal plucks (double f0, float peakDb, double seconds, double every, float decay)
{
    const int n = (int) (fs * seconds), step = (int) (fs * every);
    Signal out ((size_t) n, 0.0f); Random rng (5);
    for (int k = 0; k * step < n; ++k)
    {
        const int d = (int) std::round (fs / (f0 * (1.0 + 0.25 * (k % 4))));
        std::vector<float> line ((size_t) d); for (auto& v : line) v = rng.nextFloat() * 2 - 1;
        int idx = 0;
        for (int i = k * step; i < n; ++i) { const int nx = (idx + 1) % d; const float v = line[(size_t) idx]; line[(size_t) idx] = decay * 0.5f * (v + line[(size_t) nx]); out[(size_t) i] += v; idx = nx; }
    }
    float pk = 0; for (auto v : out) pk = jmax (pk, std::abs (v));
    for (auto& v : out) v *= Decibels::decibelsToGain (peakDb) / pk;
    return out;
}
static Signal drumLoop (float peakDb, double seconds)
{
    Signal out ((size_t) (fs * seconds), 0.0f); Random r (3);
    for (size_t i = 0; i < out.size(); ++i)
    {
        const double t = (double) (i % 24000) / fs, t2 = (double) ((i + 12000) % 24000) / fs, t3 = (double) (i % 6000) / fs;
        out[i] = (float) (0.9 * std::exp (-t * 14) * std::sin (6.2831853 * (50 + 80 * std::exp (-t * 30)) * t)
                        + 0.5 * std::exp (-t2 * 22) * (r.nextFloat() * 2 - 1) + 0.12 * std::exp (-t3 * 60) * (r.nextFloat() * 2 - 1));
    }
    float pk = 0; for (auto v : out) pk = jmax (pk, std::abs (v));
    for (auto& v : out) v *= Decibels::decibelsToGain (peakDb) / pk;
    return out;
}
static double rms (const Signal& x, size_t from) { double s = 0; for (size_t i = from; i < x.size(); ++i) s += x[i] * x[i]; return db (std::sqrt (s / (double) (x.size() - from))); }

int main()
{
    const auto& v = getVariant();
    std::printf ("VCA1 %s\n", v.instrument);

    // Static curve
    std::printf ("Static curve, threshold -20, 1 kHz sine (expected in brackets):\n");
    for (bool oe : { false, true })
        for (float ratio : { 2.0f, 4.0f, 20.0f })
        {
            S s; s.thresholdDb = -20; s.ratio = ratio; s.overEasy = oe; s.colour = 0;
            std::printf ("  %s %s:", oe ? "OVER EASY" : "hard     ", ratio >= 20 ? "inf:1" : (String (ratio, 0) + ":1").toRawUTF8());
            for (float lvl : { -30.0f, -22.0f, -20.0f, -18.0f, -10.0f, 0.0f })
            {
                auto o = run (sineBurst (1000, { { 1.0, lvl } }), s);
                VcaCompressor ref; ref.setSettings (s);
                std::printf ("  %3.0f:%5.1f (%5.1f)", lvl, o.gr.back(), -ref.staticGainDb (lvl));
            }
            std::printf ("\n");
        }

    // Program-dependent attack and the 120 dB/s release
    std::printf ("Attack: time to 63%% of the reduction after a jump to N dB over threshold (spec ~15/5/3 ms):\n ");
    for (float over : { 10.0f, 20.0f, 30.0f })
    {
        S s; s.thresholdDb = -30; s.ratio = 20; s.overEasy = false; s.colour = 0; s.holdMs = getVariant().holdMs;
        auto o = run (sineBurst (1000, { { 0.3, -40 }, { 0.3, -30 + over } }), s);
        const float final = o.gr.back();
        size_t start = (size_t) (0.3 * fs), i = start;
        while (i < o.gr.size() && o.gr[i] < 0.632f * final) ++i;
        std::printf ("  %2.0f dB over: %.1f ms", over, (double) (i - start) / fs * 1000.0);
    }
    {
        S s; s.thresholdDb = -30; s.ratio = 20; s.overEasy = false; s.colour = 0; s.holdMs = getVariant().holdMs;
        auto o = run (sineBurst (1000, { { 0.5, -6 }, { 0.5, -120 } }), s);
        const size_t a = (size_t) (0.55 * fs), b = (size_t) (0.65 * fs);
        std::printf ("\nRelease rate: %.0f dB/s (spec 120)\n", (o.gr[a] - o.gr[b]) / 0.1);
    }

    // Colour
    {
        S s; s.thresholdDb = -30; s.ratio = 4; s.overEasy = true; s.holdMs = getVariant().holdMs;
        for (float col : { 0.0f, 0.5f, 1.0f })
        {
            s.colour = col;
            auto o = run (sineBurst (200, { { 1.0, -6 } }), s);
            const size_t a = (size_t) (0.5 * fs), b = o.y.size();
            const double f1 = amp (o.y, a, b, 200);
            std::printf ("Colour %.1f at ~15 dB GR: H2 %.1f dB, H3 %.1f dB re fundamental\n", col, db (amp (o.y, a, b, 400) / f1), db (amp (o.y, a, b, 600) / f1));
        }
    }

    // Low-frequency distortion from gain ripple: a steady low sine ~10 dB over each voice's threshold
    {
        const double fLow = VCA1_VARIANT == 1 ? 41.2 : (VCA1_VARIANT == 2 ? 55.0 : 82.4);
        std::printf ("Low-frequency THD, %.1f Hz sine 10 dB over threshold (no VCA colour / with the voice's colour):\n", fLow);
        for (const auto& voice : v.voices)
        {
            S s; s.thresholdDb = voice.thresholdDb; s.ratio = voice.ratio; s.overEasy = voice.overEasy;
            s.scHpfHz = voice.scHpfHz; s.timing = voice.timing; s.mix = voice.mix; s.holdMs = getVariant().holdMs;
            double thd[2];
            for (int k = 0; k < 2; ++k)
            {
                s.colour = k == 0 ? 0.0f : voice.colour;
                auto o = run (sineBurst (fLow, { { 2.0, voice.thresholdDb + 10.0f } }), s);
                const size_t a0 = (size_t) (1.0 * fs), b0 = (size_t) (2.0 * fs);
                const double f1 = amp (o.y, a0, b0, fLow);
                double h = 0; for (int n = 2; n <= 7; ++n) { const double an = amp (o.y, a0, b0, fLow * n); h += an * an; }
                thd[k] = 100.0 * std::sqrt (h) / f1;
            }
            std::printf ("  %-7s %.2f %% / %.2f %%\n", voice.name, thd[0], thd[1]);
        }
    }

    // Voices on a matching instrument signal
    Signal sig = VCA1_VARIANT == 2 ? drumLoop (-6, 4.0) : (VCA1_VARIANT == 1 ? plucks (41.2, -8, 4.0, 0.5, 0.9985f) : plucks (164.8, -8, 4.0, 0.6, 0.997f));
    std::printf ("Voices on a %s test signal (in RMS %.1f dBFS):\n", v.instrument, rms (sig, 0));
    for (const auto& voice : v.voices)
    {
        S s; s.thresholdDb = voice.thresholdDb; s.ratio = voice.ratio; s.overEasy = voice.overEasy; s.outputDb = voice.outputDb;
        s.scHpfHz = voice.scHpfHz; s.timing = voice.timing; s.colour = voice.colour; s.mix = voice.mix; s.holdMs = getVariant().holdMs;
        auto o = run (sig, s);
        double g = 0, mx = 0; for (size_t i = (size_t) fs; i < o.gr.size(); ++i) { g += o.gr[i]; mx = jmax (mx, (double) o.gr[i]); }
        g /= (double) (o.gr.size() - (size_t) fs);
        float pk = 0; for (auto y : o.y) pk = jmax (pk, std::abs (y));
        std::printf ("  %-7s GR avg %4.1f max %4.1f dB, out RMS %6.1f, peak %6.1f dBFS\n", voice.name, g, mx, rms (o.y, (size_t) fs), db (pk));
    }

    // Bypass and speed
    {
        S s; s.bypass = true; s.thresholdDb = -40; s.ratio = 20; auto in = sineBurst (440, { { 0.5, -10 } }); auto o = run (in, s);
        double e = 0; for (size_t i = 0; i < in.size(); ++i) e = jmax (e, (double) std::abs (o.y[i] - in[i]));
        std::printf ("Bypass: max difference %g\n", e);
        VcaCompressor c; S t; t.thresholdDb = -30; t.colour = 1; c.setSettings (t); c.prepare (fs, 2);
        AudioBuffer<float> buf (2, 512); Random r (1);
        const double t0 = Time::getMillisecondCounterHiRes();
        for (int b = 0; b < (int) (10 * fs / 512); ++b)
        {
            for (int ch = 0; ch < 2; ++ch) for (int i = 0; i < 512; ++i) buf.setSample (ch, i, r.nextFloat() - 0.5f);
            c.process (buf, 512, 2);
        }
        std::printf ("Speed: 10 s stereo in %.0f ms (%.1f%% of one core)\n", Time::getMillisecondCounterHiRes() - t0, (Time::getMillisecondCounterHiRes() - t0) / 100.0);
    }
    return 0;
}
