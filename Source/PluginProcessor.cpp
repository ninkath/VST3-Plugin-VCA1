#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace juce;

static String dbText (float v, int)
{
    if (std::abs (v) < 0.05f) return "0.0 dB";
    return (v > 0.0f ? "+" : "") + String (v, 1) + " dB";
}

AudioProcessorValueTreeState::ParameterLayout Vca1Processor::createParameterLayout()
{
    AudioProcessorValueTreeState::ParameterLayout layout;
    const auto& v0 = getVariant().voices[0];

    NormalisableRange<float> ratioRange (1.0f, VcaCompressor::infiniteRatio, 0.01f);
    ratioRange.setSkewForCentre (4.0f);

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { ParamIDs::threshold, 1 }, "Threshold",
                    NormalisableRange<float> (-50.0f, 0.0f, 0.1f), v0.thresholdDb, AudioParameterFloatAttributes().withLabel ("dB").withStringFromValueFunction (dbText)));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { ParamIDs::ratio, 1 }, "Compression", ratioRange, v0.ratio,
                    AudioParameterFloatAttributes().withStringFromValueFunction ([] (float r, int)
                    { return r >= VcaCompressor::infiniteRatio - 0.01f ? String::fromUTF8 ("\xe2\x88\x9e:1") : String (r, r < 10.0f ? 1 : 0) + ":1"; })));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { ParamIDs::overEasy, 1 }, "Over Easy", v0.overEasy));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { ParamIDs::output, 1 }, "Output Gain",
                    NormalisableRange<float> (-20.0f, 20.0f, 0.1f), v0.outputDb, AudioParameterFloatAttributes().withLabel ("dB").withStringFromValueFunction (dbText)));

    StringArray voiceNames;
    for (const auto& v : getVariant().voices) voiceNames.add (v.name);
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { ParamIDs::voice, 1 }, "Voice", voiceNames, 0));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { ParamIDs::meter, 1 }, "Meter", StringArray { "Input", "Output", "Gain Reduction" }, 2));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { ParamIDs::bypass, 1 }, "Bypass", false));
    return layout;
}

Vca1Processor::Vca1Processor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  AudioChannelSet::stereo(), true)
                          .withOutput ("Output", AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "VCA1", createParameterLayout())
{
    bypassParam    = apvts.getParameter (ParamIDs::bypass);
    thresholdParam = apvts.getRawParameterValue (ParamIDs::threshold);
    ratioParam     = apvts.getRawParameterValue (ParamIDs::ratio);
    overEasyParam  = apvts.getRawParameterValue (ParamIDs::overEasy);
    outputParam    = apvts.getRawParameterValue (ParamIDs::output);
    voiceParam     = apvts.getRawParameterValue (ParamIDs::voice);
    bypassValue    = apvts.getRawParameterValue (ParamIDs::bypass);
}

bool Vca1Processor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out != AudioChannelSet::mono() && out != AudioChannelSet::stereo())
        return false;
    return layouts.getMainInputChannelSet() == out;
}

void Vca1Processor::loadVoice (int index)
{
    const auto& v = getVariant().voices[(size_t) jlimit (0, 2, index)];
    auto set = [this] (const char* id, float value)
    {
        if (auto* p = apvts.getParameter (id))
        {
            p->beginChangeGesture();
            p->setValueNotifyingHost (p->convertTo0to1 (value));
            p->endChangeGesture();
        }
    };
    set (ParamIDs::voice, (float) jlimit (0, 2, index));
    set (ParamIDs::threshold, v.thresholdDb);
    set (ParamIDs::ratio, v.ratio);
    set (ParamIDs::overEasy, v.overEasy ? 1.0f : 0.0f);
    set (ParamIDs::output, v.outputDb);
}

void Vca1Processor::prepareToPlay (double sampleRate, int)
{
    comp.prepare (sampleRate, getTotalNumInputChannels());
    setLatencySamples (0);
}

void Vca1Processor::reset()
{
    comp.reset();
}

void Vca1Processor::processBlock (AudioBuffer<float>& buffer, MidiBuffer&)
{
    ScopedNoDenormals noDenormals;

    const auto& voice = getVariant().voices[(size_t) jlimit (0, 2, roundToInt (voiceParam->load()))];
    VcaCompressor::Settings s;
    s.thresholdDb = thresholdParam->load();
    s.ratio       = ratioParam->load();
    s.overEasy    = overEasyParam->load() > 0.5f;
    s.outputDb    = outputParam->load();
    s.scHpfHz = voice.scHpfHz;  s.timing = voice.timing;  s.colour = voice.colour;  s.mix = voice.mix; s.holdMs = getVariant().holdMs;
    s.bypass      = bypassValue->load() > 0.5f;
    comp.setSettings (s);

    comp.process (buffer, buffer.getNumSamples(), getTotalNumInputChannels());
}

void Vca1Processor::getStateInformation (MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void Vca1Processor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (ValueTree::fromXml (*xml));
}

AudioProcessorEditor* Vca1Processor::createEditor()
{
    return new Vca1Editor (*this);
}

AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new Vca1Processor();
}
