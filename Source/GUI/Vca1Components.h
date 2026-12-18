#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_basics/juce_audio_basics.h>

/*  Warm yellow backlit VU meter. Shows INPUT, OUTPUT or GAIN REDUCTION.
    Needle ballistics follow IEC 60268-17 (99 % in 300 ms, about 1.3 % overshoot); 0 VU = -18 dBFS.
    In GR mode the needle rests at 0 and falls to the left by the gain reduction in dB. */
class WarmVU final : public juce::Component
{
public:
    enum Mode { input = 0, output = 1, gainReduction = 2 };

    void update (Mode mode, float rectifiedLevel, float grDb, float dt);
    void paint (juce::Graphics&) override;
    void resized() override { face = {}; }

private:
    juce::Rectangle<float> faceArea() const;
    juce::Point<float> pivot() const;
    float radius() const;
    static float positionForVU (float vu);
    static float angleFor (float position);
    void renderStatic();

    juce::Image face;
    Mode mode = gainReduction;
    float pos = 0.0f, vel = 0.0f;
};

/*  Square black push button with a chrome bezel, a status LED above and a legend below. */
class ChromeButton final : public juce::Component, public juce::SettableTooltipClient
{
public:
    ChromeButton (juce::String legend, juce::Colour ledColour, juce::Colour legendColour);

    void setLit (bool shouldBeLit) { if (lit != shouldBeLit) { lit = shouldBeLit; repaint(); } }
    bool isLit() const noexcept { return lit; }

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override { pressed = true; repaint(); }
    void mouseUp (const juce::MouseEvent& e) override;

    std::function<void()> onClick;

private:
    juce::String legend;
    juce::Colour ledColour, legendColour;
    bool lit = false, pressed = false;
};

/** Round panel LED with a glow when lit. */
void drawPanelLed (juce::Graphics&, juce::Point<float> centre, float radius, juce::Colour, bool lit);
