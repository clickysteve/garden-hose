// Draws the real editor to PNGs without a window:  Snapshot <folder> [preset index ...]
#include "PluginEditor.h"
int main (int argc, char** argv)
{
    const juce::ScopedJuceInitialiser_GUI init;
    const juce::File dir (juce::File::getCurrentWorkingDirectory().getChildFile (argc > 1 ? argv[1] : "."));
    dir.createDirectory();
    std::vector<int> list; for (int i = 2; i < argc; ++i) list.push_back (std::atoi (argv[i]));
    if (list.empty()) list = { 0 };
    for (int which : list)
    {
        GardenHoseProcessor p; p.setPlayConfigDetails (2, 2, 48000, 512); p.prepareToPlay (48000, 512);
        const bool foot = which < 0; p.loadPreset (which < 1000 ? std::abs (which) : 0);
        if (which >= 1000)   // 1000 + n: hose A wears speaker and mic n, hose B wears n + 1
            for (auto [id, plus] : { std::pair { "speaker", 0 }, { "mic", 0 }, { "speakerB", 1 }, { "micB", 1 } })
            { auto* q = p.apvts.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 ((float) (which - 1000 + plus))); p.apvts.getParameter ("ownEnds")->setValueNotifyingHost (1); }
        if (foot) p.apvts.getParameter ("stomp")->setValueNotifyingHost (1);
        const int extra = argc > 1 && which >= 200 && which < 300 ? which - 200 : -1;   // 200 + n: full of filling n, end to end, B first; 299: the save box
        if (extra >= 0)
        {
            const auto put = [&] (const char* id, float v) { auto* q = p.apvts.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); };
            put ("typeA", 4); put ("lengthB", 90); put ("holesB", 3); put ("plumbing", 2); put ("flip", 1); put ("fill", (float) (extra % 12));
        }
        if (which >= 300 && which < 1000)   // 300 + weather, with everything from 0.5 in the picture; 304: stomping; 305: tuned
        {
            const auto put = [&] (const char* id, float v) { auto* q = p.apvts.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); };
            p.loadPreset (0); put ("ownEnds", 1); put ("fill", 11); put ("fillB", 7); put ("typeA", 6); put ("typeB", 2); put ("holesA", 4); put ("hole1A", 20); put ("hole2A", 30); put ("hole3A", 45); put ("hole4A", 80); put ("garden", 60);
            put ("weather", (float) (which == 304 ? 0 : which == 305 ? 0 : which - 300)); if (which == 304) put ("boot", 3); if (which == 305) { put ("sync", 33); put ("plumbing", 4); put ("fill", 0); }
        }
        GardenHoseEditor e (p);
        if (which == 299) { e.yard.askToSave(); e.yard.asker.field.setText ("Shed Reverb", juce::dontSendNotification); e.yard.asker.field.onTextChange(); }
        for (int i = 0; i < 90; ++i) { p.engine.inLevel = i % 14 < 5 ? 0.8f : 0.02f; e.yard.scene.tick (1.0 / 40); }
        if (which >= 300 && which < 1000) { e.yard.checkPreset(); juce::MidiBuffer m; juce::AudioBuffer<float> a (2, 512); int n = 0; for (int i = 0; i < 200; ++i) { a.clear(); p.processBlock (a, m); e.yard.scene.tick (512.0 / 48000); n = p.engine.standing ? n + 1 : 0; if (i > 60 && n > 6) break; } }
        const auto img = e.createComponentSnapshot (e.getLocalBounds(), true, 1.5f);
        const auto f = dir.getChildFile ("ui" + juce::String (which) + ".png"); f.deleteFile();
        juce::FileOutputStream out (f); juce::PNGImageFormat().writeImageToStream (img, out);
    }
    return 0;
}
