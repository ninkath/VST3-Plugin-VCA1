#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "DSP/VcaCompressor.h"
#include "Variant.h"

namespace ParamIDs
{
    inline constexpr const char* threshold = "threshold";
    inline constexpr const char* ratio     = "ratio";
    inline constexpr const char* overEasy  = "overeasy";
    inline constexpr const char* output    = "output";
    inline constexpr const char* voice     = "voice";
    inline constexpr const char* meter     = "meter";    // 0 = in, 1 = out, 2 = gain reduction
    inline constexpr const char* bypass    = "bypass";
}

class Vca1Processor final : public juce::AudioProcessor
{
public:
    Vca1Processor();
    ~Vca1Processor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    void reset() override;

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorParameter* getBypassParameter() const override { return bypassParam; }

    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return juce::String ("VCA1 ") + getVariant().instrument; }
    bool acceptsMidi() const override  { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    // The three voices are also the host's program list
    int getNumPrograms() override { return 3; }
    int getCurrentProgram() override { return juce::roundToInt (apvts.getRawParameterValue (ParamIDs::voice)->load()); }
    void setCurrentProgram (int index) override { loadVoice (index); }
    const juce::String getProgramName (int index) override { return getVariant().voices[(size_t) juce::jlimit (0, 2, index)].name; }
    void changeProgramName (int, const juce::String&) override {}

    /** Selects a voice and moves THRESHOLD, COMPRESSION, OVER EASY and OUTPUT to its starting point. */
    void loadVoice (int index);

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    const VcaCompressor& getCompressor() const noexcept { return comp; }

    juce::AudioProcessorValueTreeState apvts;

private:
    juce::AudioProcessorEditor* createEditor() override;
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    VcaCompressor comp;
    juce::AudioProcessorParameter* bypassParam = nullptr;
    std::atomic<float>* thresholdParam = nullptr;
    std::atomic<float>* ratioParam = nullptr;
    std::atomic<float>* overEasyParam = nullptr;
    std::atomic<float>* outputParam = nullptr;
    std::atomic<float>* voiceParam = nullptr;
    std::atomic<float>* bypassValue = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Vca1Processor)
};
