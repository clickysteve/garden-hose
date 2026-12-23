// Records the online manual's sounds through the plugin itself:  Clips <in.wav> <folder> <list>
// Each line of the list:  name  setting=value ...     Settings are parameter names. preset=n goes first.
#include "PluginProcessor.h"
int main (int argc, char** argv)
{
    if (argc < 4) { std::puts ("Clips <in.wav> <folder> <list>"); return 1; }
    const juce::ScopedJuceInitialiser_GUI init;
    const auto here = juce::File::getCurrentWorkingDirectory(); const auto dir = here.getChildFile (argv[2]); dir.createDirectory();
    juce::WavAudioFormat wav;
    std::unique_ptr<juce::AudioFormatReader> in (wav.createReaderFor (here.getChildFile (argv[1]).createInputStream().release(), true));
    if (! in) { std::puts ("cannot read it"); return 1; }
    const double sr = in->sampleRate; const int n = (int) in->lengthInSamples, total = n + (int) (sr * 6), fade = (int) (sr * 1.5);
    juce::StringArray lines; here.getChildFile (argv[3]).readLines (lines); int bad = 0;
    for (const auto& line : lines)
    {
        auto w = juce::StringArray::fromTokens (line, " ", ""); w.removeEmptyStrings(); if (w.isEmpty()) continue;
        GardenHoseProcessor p; p.setPlayConfigDetails (2, 2, sr, 512);
        for (int i = 1; i < w.size(); ++i)
        {
            const auto id = w[i].upToFirstOccurrenceOf ("=", false, false), v = w[i].fromFirstOccurrenceOf ("=", false, false);
            if (id == "preset") p.loadPreset (v.getIntValue());
            else if (auto* q = p.apvts.getParameter (id)) q->setValueNotifyingHost (q->convertTo0to1 (v.getFloatValue()));
            else { std::printf ("%s: no setting called %s\n", w[0].toRawUTF8(), id.toRawUTF8()); ++bad; }
        }
        p.prepareToPlay (sr, 512);
        juce::AudioBuffer<float> a (2, total); a.clear(); in->read (&a, 0, n, 0, true, true); if (in->numChannels == 1) a.copyFrom (1, 0, a, 0, 0, n);
        juce::MidiBuffer m;
        for (int at = 0; at < total; at += 512) { juce::AudioBuffer<float> b (a.getArrayOfWritePointers(), 2, at, juce::jmin (512, total - at)); p.processBlock (b, m); }
        // Stop where it has died away, then fade what is left.
        int end = total; while (end > n && a.getMagnitude (end - 256, 256) < 0.003f) end -= 256;
        end = juce::jmin (total, end + fade / 3); a.applyGainRamp (end - fade / 3, fade / 3, 1, 0); if (end == total) a.applyGainRamp (total - fade, fade, 1, 0);
        const float peak = a.getMagnitude (0, end); std::printf ("%-12s %5.1f s  peak %.2f  rms %.3f\n", w[0].toRawUTF8(), end / sr, peak, a.getRMSLevel (0, 0, n));
        // Quiet ones come up by as much as 10 dB, so that everything can be compared.
        a.applyGain (0, end, juce::jmin (0.9f / peak, juce::jlimit (1.0f, 3.2f, 0.09f / a.getRMSLevel (0, 0, n))));
        const auto f = dir.getChildFile (w[0] + ".wav"); f.deleteFile(); std::unique_ptr<juce::OutputStream> out = f.createOutputStream();
        if (auto o = wav.createWriterFor (out, juce::AudioFormatWriterOptions().withSampleRate (sr).withNumChannels (2).withBitsPerSample (16))) o->writeFromAudioSampleBuffer (a, 0, end);
    }
    return bad;
}
