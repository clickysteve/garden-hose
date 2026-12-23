// Plays a WAV through presets:  Render <in.wav> <out folder> [preset index ...]   (no indices: all of them)
#include "PluginProcessor.h"
int main (int argc, char** argv)
{
    if (argc < 3) { std::puts ("Render <in.wav> <out folder> [preset ...]"); return 1; }
    const juce::ScopedJuceInitialiser_GUI init;
    const auto here = juce::File::getCurrentWorkingDirectory();
    juce::WavAudioFormat wav;
    std::unique_ptr<juce::AudioFormatReader> in (wav.createReaderFor (here.getChildFile (argv[1]).createInputStream().release(), true));
    if (! in) { std::puts ("cannot read it"); return 1; }
    const auto dir = here.getChildFile (argv[2]); dir.createDirectory();
    std::vector<int> list; for (int i = 3; i < argc; ++i) list.push_back (std::atoi (argv[i]));
    if (list.empty()) for (int i = 0; i < (int) factoryPresets().size(); ++i) list.push_back (i);
    const int n = (int) in->lengthInSamples, total = n + (int) (in->sampleRate * 2.5);
    for (int which : list)
    {
        GardenHoseProcessor p; p.setPlayConfigDetails (2, 2, in->sampleRate, 512); p.loadPreset (which); p.prepareToPlay (in->sampleRate, 512);
        juce::AudioBuffer<float> a (2, total); a.clear(); in->read (&a, 0, n, 0, true, true);
        if (in->numChannels == 1) a.copyFrom (1, 0, a, 0, 0, n);
        juce::MidiBuffer m;
        for (int at = 0; at < total; at += 512) { juce::AudioBuffer<float> b (a.getArrayOfWritePointers(), 2, at, juce::jmin (512, total - at)); p.processBlock (b, m); }
        const float peak = a.getMagnitude (0, total); std::printf ("%-26s peak %.2f  rms %.3f\n", factoryPresets()[(size_t) which].name, peak, a.getRMSLevel (0, 0, n));
        if (peak > 0.95f) a.applyGain (0.95f / peak);
        const auto f = dir.getChildFile (juce::String (which + 1).paddedLeft ('0', 2) + " " + juce::File::createLegalFileName (factoryPresets()[(size_t) which].name) + ".wav"); f.deleteFile();
        std::unique_ptr<juce::OutputStream> out = f.createOutputStream();
        if (auto w = wav.createWriterFor (out, juce::AudioFormatWriterOptions().withSampleRate (in->sampleRate).withNumChannels (2).withBitsPerSample (16))) w->writeFromAudioSampleBuffer (a, 0, total);
    }
    return 0;
}
