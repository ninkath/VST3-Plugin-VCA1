#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "GUI/StompLookAndFeel.h"
#include "GUI/Vca1Components.h"

class Vca1Panel final : public juce::Component
{
public:
    static constexpr int designWidth  = 1200;
    static constexpr int designHeight = 360;

    explicit Vca1Panel (Vca1Processor&);
    ~Vca1Panel() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void tick (float dt);

private:
    struct Knob
    {
        juce::Slider slider;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
        juce::RangedAudioParameter* param = nullptr;
        juce::String title;
        juce::Point<float> centre;
        std::vector<std::pair<float, juce::String>> scale;   // (position 0..1, label)
        juce::String shownValue;
    };

    void setUpKnob (Knob&, const char* paramID, const juce::String& title, const juce::String& tooltip, juce::Point<float> centre);
    void drawKnobLegend (juce::Graphics&, const Knob&) const;
    void renderStatic();

    Vca1Processor& processor;
    StompLookAndFeel lookAndFeel;

    Knob threshold, compression, output;
    std::array<std::unique_ptr<ChromeButton>, 3> voiceButtons, meterButtons;
    std::unique_ptr<ChromeButton> overEasyButton, bypassButton;
    std::unique_ptr<juce::ParameterAttachment> voiceAttachment, meterAttachment, overEasyAttachment, bypassAttachment;
    WarmVU vu;
    juce::TooltipWindow tooltips { this, 700 };

    int meterMode = 2, thresholdState = -1;
    bool bypassed = false;
    juce::Image background;
};

class Vca1Editor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit Vca1Editor (Vca1Processor&);
    ~Vca1Editor() override = default;

    void paint (juce::Graphics&) override;
    void resized() override;

    /** Steps the meters by hand (used by the screenshot test, which has no message loop). */
    void advanceMeters (float dt) { panel.tick (dt); }

private:
    void timerCallback() override;

    Vca1Panel panel;
    double lastTick = 0.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Vca1Editor)
};
