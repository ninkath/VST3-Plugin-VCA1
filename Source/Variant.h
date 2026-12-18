#pragma once

#include <juce_graphics/juce_graphics.h>
#include <array>

/*  The three instrument versions share all code. VCA1_VARIANT is set by CMake:
    0 = Guitar, 1 = Bass, 2 = Drums.

    Each version has three VOICE settings. A voice sets the compressor's inner character
    (sidechain high-pass, how fast it reacts, how much the VCA colours the sound, and the
    parallel mix), and when picked on the panel it also moves the knobs to a good start. */

#ifndef VCA1_VARIANT
 #define VCA1_VARIANT 0
#endif

struct Voice
{
    const char* name;
    // knob starting points
    float thresholdDb, ratio; bool overEasy; float outputDb;
    // inner character
    float scHpfHz;      // sidechain high-pass (0 = off)
    float timing;       // 1 = classic; above 1 slower attack (more punch), below 1 faster
    float colour;       // VCA saturation amount 0..1
    float mix;          // 1 = fully compressed, lower = parallel compression
};

struct Theme
{
    juce::Colour panelTop, panelBottom, accent, legend, stripe, led;
};

struct VariantInfo
{
    const char* instrument;
    const char* tagline;
    Theme theme;
    std::array<Voice, 3> voices;
    float holdMs;               // release waits this long after the last peak, so low notes don't ripple the gain
};

inline const VariantInfo& getVariant()
{
    //                                  name        thr     ratio  OE     out   scHpf  timing colour mix
    static const VariantInfo guitar { "GUITAR", "RMS VCA COMPRESSOR FOR GUITAR",
        { juce::Colour (0xff2b3e4c), juce::Colour (0xff22323e), juce::Colour (0xffdfe6ea), juce::Colour (0xffeae6df), juce::Colour (0xff8fa5b3), juce::Colour (0xffffb347) },
        { { { "CLEAN",   -27.0f,  3.0f, true,   4.5f,  80.0f, 1.0f, 0.30f, 1.0f },     // even, glassy cleans and funk
            { "RHYTHM",  -23.0f,  2.5f, true,   2.0f, 120.0f, 1.4f, 0.50f, 1.0f },     // lets the pick through, glues chords
            { "LEAD",    -30.0f,  6.0f, false,  8.0f, 100.0f, 0.7f, 0.40f, 1.0f } } }, 12.0f }; // long, singing sustain

    static const VariantInfo bass { "BASS", "RMS VCA COMPRESSOR FOR BASS",
        { juce::Colour (0xff15203a), juce::Colour (0xff0e1729), juce::Colour (0xfff28c28), juce::Colour (0xffeee6da), juce::Colour (0xfff28c28), juce::Colour (0xffff9a3c) },
        { { { "FINGER",  -22.0f,  4.0f, true,   4.0f,   0.0f, 1.2f, 0.40f, 1.0f },     // round, even fingerstyle
            { "PICK",    -24.0f,  5.0f, false,  5.0f,  40.0f, 0.8f, 0.50f, 1.0f },     // controls the pick attack
            { "SLAP",    -26.0f,  8.0f, false,  7.5f,  60.0f, 0.5f, 0.30f, 1.0f } } }, 26.0f }; // fast and firm on pops

    static const VariantInfo drums { "DRUMS", "RMS VCA COMPRESSOR FOR DRUMS",
        { juce::Colour (0xff141b2e), juce::Colour (0xff0d1322), juce::Colour (0xffc23a48), juce::Colour (0xffeee6e0), juce::Colour (0xff7a1f2b), juce::Colour (0xffff4d5e) },
        { { { "PUNCH",   -24.0f,  4.0f, false,  5.5f,  40.0f, 1.6f, 0.50f, 1.0f },     // kick and snare: transient first, then grab
            { "ROOM",    -28.0f,  3.0f, true,   4.0f, 150.0f, 1.0f, 0.30f, 1.0f },     // overheads/room: cymbals don't pump
            { "SMASH",   -34.0f, 10.0f, false,  6.0f,  60.0f, 0.6f, 0.80f, 0.55f } } }, 20.0f }; // parallel bus crush

    switch (VCA1_VARIANT)
    {
        case 1:  return bass;
        case 2:  return drums;
        default: return guitar;
    }
}
