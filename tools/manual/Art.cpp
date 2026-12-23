// Draws the manual's pictures from the plugin itself:  Art <folder> <list>
// Each line of the list:  name  scale  x,y,w,h  setting=value ...     a piece of the window, in window units (1080 x 716)
//                         name  scale  coil=n  |  logo                 one hose, or the name, with nothing behind it
// Settings are parameter names. Also: preset=n (goes first), tab=B, changed=1 (shows the drip), bare=1 (hides the swap arrows).
#include "PluginEditor.h"
static void write (const juce::Image& img, const juce::File& f) { f.deleteFile(); juce::FileOutputStream out (f); juce::PNGImageFormat().writeImageToStream (img, out); }
int main (int argc, char** argv)
{
    if (argc < 3) { std::puts ("Art <folder> <list>"); return 1; }
    const juce::ScopedJuceInitialiser_GUI init;
    const auto here = juce::File::getCurrentWorkingDirectory(); const auto dir = here.getChildFile (argv[1]); dir.createDirectory();
    // Not the owner's units or presets.
    const auto temp = juce::File::createTempFile ("gardenhose"); temp.createDirectory(); Places::presets() = temp; Places::units() = temp.getChildFile ("units.txt");
    int bad = 0;
    juce::StringArray lines; here.getChildFile (argv[2]).readLines (lines);
    for (const auto& line : lines)
    {
        auto w = juce::StringArray::fromTokens (line, " ", ""); w.removeEmptyStrings();
        if (w.size() < 3 || w[0].startsWith ("#")) continue;
        const auto f = dir.getChildFile (w[0] + ".png"); const float scale = w[1].getFloatValue();
        if (w[2] == "logo" || w[2].startsWith ("coil="))
        {
            const bool logo = w[2] == "logo"; juce::Image img (juce::Image::ARGB, juce::roundToInt ((logo ? 470 : 66) * scale), juce::roundToInt ((logo ? 64 : 62) * scale), true);
            juce::Graphics g (img); g.addTransform (juce::AffineTransform::scale (scale));
            if (logo) look::drawLogo (g, { 10, 10, 0, 44 }); else GardenScene::drawCoil (g, { 2, 2, 62, 58 }, w[2].substring (5).getIntValue());
            write (img, f); continue;
        }
        GardenHoseProcessor p; p.setPlayConfigDetails (2, 2, 48000, 512); p.prepareToPlay (48000, 512);
        bool tabB = false, changed = false, bare = false;
        for (int i = 3; i < w.size(); ++i)
        {
            const auto id = w[i].upToFirstOccurrenceOf ("=", false, false), v = w[i].fromFirstOccurrenceOf ("=", false, false);
            if (id == "preset") p.loadPreset (v.getIntValue());
            else if (id == "tab") tabB = v == "B";
            else if (id == "changed") changed = true;
            else if (id == "bare") bare = true;
            else if (auto* q = p.apvts.getParameter (id)) q->setValueNotifyingHost (q->convertTo0to1 (v.getFloatValue()));
            else { std::printf ("%s: no setting called %s\n", w[0].toRawUTF8(), id.toRawUTF8()); ++bad; }
        }
        GardenHoseEditor e (p); e.yard.pickHose (tabB ? 1 : 0);
        if (bare) for (auto* c : e.yard.getChildren()) if (dynamic_cast<SwapArrows*> (c) != nullptr) c->setVisible (false);
        for (int i = 0; i < 130; ++i) { p.engine.inLevel = i % 14 < 5 ? 0.8f : 0.02f; e.yard.scene.tick (1.0 / 40); }
        if (changed) { e.yard.checkPreset(); for (int i = 0; i < 40; ++i) e.yard.scene.tick (1.0 / 40); }
        const auto xy = juce::StringArray::fromTokens (w[2], ",", ""); const float fit = (float) e.getWidth() / (float) Yard::W;
        const juce::Rectangle<float> area (xy[0].getFloatValue() * fit, xy[1].getFloatValue() * fit, xy[2].getFloatValue() * fit, xy[3].getFloatValue() * fit);
        write (e.createComponentSnapshot (area.toNearestInt(), true, scale / fit), f);
    }
    temp.deleteRecursively();
    return bad;
}
