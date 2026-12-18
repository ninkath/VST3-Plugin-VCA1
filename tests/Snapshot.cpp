// Renders the VCA1 editor to a PNG. usage: VCA1_SnapshotN out.png [voice 0..2] [meter 0..2]
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"
#include "PluginEditor.h"

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    const juce::File outFile (argc > 1 ? argv[1] : "vca1.png");

    Vca1Processor proc;
    proc.setPlayConfigDetails (2, 2, 48000.0, 512);
    proc.setCurrentProgram (argc > 2 ? juce::String (argv[2]).getIntValue() : 0);
    if (argc > 3)
        if (auto* p = proc.apvts.getParameter (ParamIDs::meter))
            p->setValueNotifyingHost (p->convertTo0to1 ((float) juce::String (argv[3]).getIntValue()));
    proc.prepareToPlay (48000.0, 512);

    std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditorAndMakeActive());
    ed->setSize (Vca1Panel::designWidth, Vca1Panel::designHeight);
    auto* vcaEd = dynamic_cast<Vca1Editor*> (ed.get());

    // Sustained playing so the meter and LEDs show something
    juce::AudioBuffer<float> buf (2, 512);
    juce::MidiBuffer midi;
    for (int b = 0; b < 90; ++b)
    {
        for (int i = 0; i < 512; ++i)
        {
            const double t = ((b * 512 + i) % 48000) / 48000.0;
            const float v = 0.35f * (float) (std::exp (-t * 1.5) * std::sin (6.2831853 * 110.0 * t));
            buf.setSample (0, i, v); buf.setSample (1, i, v);
        }
        proc.processBlock (buf, midi);
        vcaEd->advanceMeters (512.0f / 48000.0f);
    }

    auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
    outFile.deleteFile();
    juce::FileOutputStream os (outFile);
    juce::PNGImageFormat().writeImageToStream (img, os);
    std::printf ("wrote %s, voice '%s', GR %.1f dB\n", outFile.getFullPathName().toRawUTF8(),
                 proc.getProgramName (proc.getCurrentProgram()).toRawUTF8(), proc.getCompressor().getGainReductionDb());
    return 0;
}
