// The plugin without a host: settings, saving, tempo, presets, channel layouts.
#include "PluginEditor.h"
static int failures = 0;
static void check (bool ok, const juce::String& what) { if (! ok) ++failures; std::printf ("%s %s\n", ok ? "ok    " : "FAILED", what.toRawUTF8()); }
int main (int argc, char** argv)
{
    // ProcessorTests [part]: 1 settings, 2 luck, 3 presets, 4 the picture. No part: all of them.
    const int only = argc > 1 ? std::atoi (argv[1]) : 0; const auto part = [only] (int n) { return only == 0 || only == n; };
    const juce::ScopedJuceInitialiser_GUI init;
    // Keep well away from the real presets.
    const auto temp = juce::File::createTempFile ("gardenhose"); temp.createDirectory();
    Places::presets() = temp.getChildFile ("presets"); Places::units() = temp.getChildFile ("units.txt");
    GardenHoseProcessor p;
    const auto set = [&] (GardenHoseProcessor& x, const char* id, float v) { auto* r = x.apvts.getParameter (id); r->setValueNotifyingHost (r->convertTo0to1 (v)); };
    if (part (1))
    {
    for (const auto& q : factoryPresets()) for (const auto& v : q.values)
    {
        auto* r = p.apvts.getParameter (v.first);
        if (r == nullptr || ! r->getNormalisableRange().getRange().expanded (0.001f).contains (v.second)) check (false, juce::String (q.name) + ": " + v.first);
    }
    check (true, "every preset names real settings, in range");
    set (p, "sync", 6);
    for (int t = 0; t < 9; ++t) for (int f = 0; f < (int) hose::fillings().size(); ++f)
    {
        set (p, "typeA", (float) t); set (p, "fill", (float) f);
        const auto r = p.readParams (120); const double ms = 1000 * hose::delaySeconds (r.hose[0], r.tempC);
        if (std::abs (ms - 250) > 0.1) check (false, "1/8 at 120 is 250 ms, got " + juce::String (ms));
    }
    check (true, "cut to 1/8 at 120 bpm is 250 ms in every hose, full of anything");
    {
        GardenHoseProcessor x; GardenHoseEditor e (x);
        set (x, "speaker", 7); auto r0 = x.readParams (120); check (r0.hose[0].speaker == 7 && r0.hose[1].speaker == 7, "shared ends: both hoses follow");
        set (x, "ownEnds", 1); set (x, "speakerB", 3); set (x, "micB", 11); r0 = x.readParams (120);
        check (r0.hose[0].speaker == 7 && r0.hose[1].speaker == 3 && r0.hose[0].mic == 0 && r0.hose[1].mic == 11, "separate ends: each hose has its own");
        const auto all = [&] { std::vector<float> v; for (auto* q : x.getParameters()) v.push_back (q->getValue()); return v; };
        const auto was = all(); e.yard.pickHose (1); e.yard.pickHose (0); e.yard.pickHose (1); check (was == all(), "looking at the other hose changes no settings");
        x.loadPreset (2); r0 = x.readParams (120); check (r0.hose[1].speaker == r0.hose[0].speaker && x.value ("speakerB") == 0, "presets keep hose B's ends in step");
        set (x, "lengthA", 5280); r0 = x.readParams (120); check (std::abs (hose::delaySeconds (r0.hose[0], r0.tempC) - 4.69) < 0.02, "a mile of air is 4.7 seconds");
    }
    {   // your own presets
        GardenHoseProcessor x; GardenHoseEditor e (x); auto& y = e.yard;
        const auto all = [&] { std::vector<float> v; for (auto* q : x.getParameters()) v.push_back (q->getValue()); return v; };
        x.loadPreset (19); set (x, "fill", 11); set (x, "flip", 1); set (x, "lengthA", 123.4f); set (x, "again", 105);
        const auto kept = all(); set (x, "stomp", 1);
        y.askToSave(); check (y.asker.isVisible() && ! y.asker.yes.isEnabled(), "an empty name cannot be saved");
        y.asker.field.setText ("Bob's \"best\" / hose", juce::dontSendNotification); y.asker.field.onTextChange(); check (y.asker.yes.isEnabled(), "a typed name can be"); y.asker.field.onReturnKey();
        const auto names = GardenHoseProcessor::savedPresets(); check (names.size() == 1 && ! y.asker.isVisible(), "saving makes one preset: " + names.joinIntoString (", "));
        const auto name = names[0]; check (y.presets.getText() == name, "and shows it as the current one");
        x.loadPreset (0); check (x.savedPresetName().isEmpty() && all() != kept, "built-in presets still load");
        check (x.loadSavedPreset (name), "it opens again"); const auto back = all(); float off = 0; for (size_t i = 0; i < back.size(); ++i) off = juce::jmax (off, std::abs (back[i] - kept[i]));
        check (off < 1e-5f, "with every setting as it was, and nobody standing on it");
        juce::MemoryBlock m; x.getStateInformation (m); GardenHoseProcessor z; z.setStateInformation (m.getData(), (int) m.getSize()); check (z.savedPresetName() == name, "a project remembers which preset it was");
        y.askToSave(); check (y.asker.yes.getButtonText() == "REPLACE", "saving over one says so first"); y.asker.no.onClick(); check (GardenHoseProcessor::savedPresets().size() == 1, "cancelling saves nothing");
        GardenHoseProcessor::presetFile ("Old").replaceWithText ("<GardenHosePreset><set id=\"mix\" value=\"900\"/><set id=\"nonsense\" value=\"1\"/><set id=\"level\" value=\"x\"/></GardenHosePreset>");
        check (x.loadSavedPreset ("Old") && std::abs (x.value ("mix") - 100) < 0.01f && std::abs (x.value ("level")) < 0.01f, "odd values are kept in range, unknown ones ignored");
        GardenHoseProcessor::presetFile ("Broken").replaceWithText ("rubbish"); const auto before = all(); check (! x.loadSavedPreset ("Broken") && before == all(), "a damaged preset changes nothing");
        check (GardenHoseProcessor::tidyName (" ../../x ").containsChar ('/') == false, "names cannot leave the folder");
    }
    {   // feet and metres
        GardenHoseProcessor x; GardenHoseEditor e (x); auto* q = x.apvts.getParameter ("lengthA"); set (x, "lengthA", 25);
        const auto text = [&] { return q->getText (q->getValue(), 64); }; const auto typed = [&] (const char* t) { return q->convertFrom0to1 (q->getValueForText (t)); };
        const float was = q->getValue();
        check (text() == "25 ft" && std::abs (typed ("10") - 10) < 0.01f && std::abs (typed ("10 m") - 32.808f) < 0.01f, "in feet: " + text());
        e.yard.setMetres (true); check (text() == "7.6 m" && std::abs (typed ("10") - 32.808f) < 0.01f && std::abs (typed ("10 ft") - 10) < 0.01f, "in metres: " + text());
        check (was == q->getValue(), "changing units leaves the hose alone");
        for (bool m : { false, true })
        {   // every reading is short: one decimal under 20, none above
            e.yard.setMetres (m); juce::String bad;
            for (int i = 0; i <= 20000 && bad.isEmpty(); ++i)
            {
                const auto t = q->getText ((float) i / 20000, 64), n = t.upToFirstOccurrenceOf (" ", false, false);
                if (n.fromFirstOccurrenceOf (".", false, false).length() > (n.getFloatValue() > 20 ? 0 : 1)) bad = t;
            }
            check (bad.isEmpty(), juce::String ("lengths read cleanly in ") + (m ? "metres " : "feet ") + bad);
        }
        GardenHoseProcessor again; check (Units::metres() && Places::units().loadFileAsString() == "m", "and the choice is remembered");
        e.yard.setMetres (false);
    }
    {   // swapping
        GardenHoseProcessor x; GardenHoseEditor e (x); set (x, "plumbing", 2); e.yard.swapHoses(); check (x.readParams (120).flip, "swap puts B first"); e.yard.swapHoses(); check (! x.readParams (120).flip, "and swaps back");
        // The words must keep up while the window is open.
        bool right = true; const char* first[] { "Only A", "A on the left", "A pours", "A in the middle", "A up close" };
        for (int i : { 3, 1, 0, 4, 2, 1 }) { set (x, "plumbing", (float) i); right &= e.yard.order.startsWith (first[i]); } check (right, "the plumbing words match the plumbing");
        set (x, "flip", 1); check (e.yard.order == "B on the left, A on the right", "and the swap: " + e.yard.order); set (x, "flip", 0); check (e.yard.order.startsWith ("A on"), "and swapping back");
        set (x, "ownEnds", 1); const auto on = e.yard.ends.getButtonText(); set (x, "ownEnds", 0); check (on == "SPLIT: ON" && e.yard.ends.getButtonText() == "SPLIT A / B", "the split button keeps up too");
    }
    {   // notes: hose A rings at the one asked for, hose B at a unison, fourth, fifth or octave of it
        GardenHoseProcessor x; bool ok = true, sweet = true;
        check (GardenHoseProcessor::noteName (440) == "A4" && std::abs (GardenHoseProcessor::noteHz (GardenHoseProcessor::syncNames().indexOf ("A4")) - 440) < 1e-6, "A4 is 440 Hz");
        for (int t = 0; t < 9; ++t) for (int n = GardenHoseProcessor::kFirstNote; n < GardenHoseProcessor::syncNames().size(); n += 7) for (float b : { 9.0f, 25.0f, 37.0f, 110.0f })
        {
            set (x, "typeA", (float) t); set (x, "typeB", (float) (8 - t)); set (x, "sync", (float) n); set (x, "lengthA", 25); set (x, "lengthB", b);
            const auto r = x.readParams (120); const double hz = GardenHoseProcessor::noteHz (n);
            for (const auto& h : r.hose) ok &= std::abs (2 * h.hz * hose::delaySeconds (h, r.tempC) - 1) < 1e-3;
            ok &= std::abs (r.hose[0].hz - hz) < 0.01;
            const int apart = ((juce::roundToInt (12 * std::log2 (r.hose[1].hz / hz)) % 12) + 12) % 12; sweet &= apart == 0 || apart == 5 || apart == 7;
        }
        check (ok, "notes cut every hose to the right length"); check (sweet, "and hose B always agrees with hose A");
        set (x, "sync", 6); check (x.readParams (120).hose[0].hz == 0, "cutting to time does not tune anything");
    }
    {   // a filling each
        GardenHoseProcessor x; GardenHoseEditor e (x); set (x, "fill", 11); set (x, "fillB", 7);
        check (x.readParams (120).hose[1].fill == hose::Fill::bees, "unsplit: both hoses hold the same");
        set (x, "ownEnds", 1); check (x.readParams (120).hose[0].fill == hose::Fill::bees && x.readParams (120).hose[1].fill == hose::Fill::honey, "split: bees in A, honey in B");
        set (x, "ownEnds", 0); set (x, "fillB", 0); e.yard.ends.setToggleState (true, juce::dontSendNotification); e.yard.ends.onClick(); check (x.value ("ownEnds") > 0.5f && x.value ("fillB") == 11, "splitting starts B off with what A has: " + juce::String (x.value ("fillB")));
        // A project from before there was a second filling.
        juce::MemoryBlock m; x.getStateInformation (m); auto xml = juce::AudioProcessor::getXmlFromBinary (m.getData(), (int) m.getSize());
        for (const char* gone : { "fillB", "boot", "weather", "hole1A" }) xml->removeChildElement (xml->getChildByAttribute ("id", gone), true);
        juce::AudioProcessor::copyXmlToBinary (*xml, m); GardenHoseProcessor old; set (old, "boot", 3); old.setStateInformation (m.getData(), (int) m.getSize());
        const auto r = old.readParams (120); check (r.hose[1].fill == hose::Fill::bees && r.bootBeats == 0 && r.weather == 0, "projects from before 0.5 open as they were");
    }
    {   // the drip
        GardenHoseProcessor x; GardenHoseEditor e (x); auto& y = e.yard; const auto wet = [&] { y.checkPreset(); return y.drip.isVisible(); };
        check (! wet(), "a new one does not drip");
        bool dry = true; for (int i = 0; i < (int) factoryPresets().size(); ++i) { x.loadPreset (i); dry &= ! wet(); } check (dry, "nor does any preset, freshly loaded");
        x.loadPreset (5); const float was = x.value ("lengthA"); set (x, "lengthA", was + 40); check (wet(), "changing something makes it drip");
        set (x, "lengthA", was); check (! wet(), "changing it back stops it"); set (x, "stomp", 1); check (! wet(), "standing on it is not a change"); set (x, "stomp", 0);
        set (x, "lengthA", was + 40); check (wet(), "drip"); y.presets.onPick (6); check (std::abs (x.value ("lengthA") - was) < 0.05f && ! wet(), "picking the same preset again puts it back");
        set (x, "again", 77); wet(); y.drip.onClick(); check (std::abs (x.value ("lengthA") - was) < 0.05f && std::abs (x.value ("again") - 77) > 1, "so does clicking the drip");
        for (int i = 0; i < 30; ++i) y.scene.tick (0.03); check (! wet(), "and it stops dripping");
        y.clover.onBack(); check (std::abs (x.value ("again") - 77) < 0.1f, "right-clicking the clover gets the changes back");
        x.savePreset ("Mine"); check (! wet(), "saving stops the drip"); set (x, "mix", 3); check (wet(), "your own presets drip too"); x.reloadPreset(); check (! wet() && x.savedPresetName() == "Mine", "and go back");
        juce::MemoryBlock m; set (x, "mix", 9); x.getStateInformation (m); GardenHoseProcessor z; z.setStateInformation (m.getData(), (int) m.getSize()); check (z.presetChanged(), "a project remembers that it was changed");
        GardenHoseProcessor::presetFile ("Mine").deleteFile(); GardenHoseProcessor w; w.setStateInformation (m.getData(), (int) m.getSize()); check (! w.presetChanged(), "a preset that is gone has nothing to go back to");
    }
    }
    if (part (2))
    {   // the clover
        GardenHoseProcessor x; juce::Random r (7); for (auto [id, v] : { std::pair { "mix", 100.0f }, { "level", -3.0f }, { "sync", 0.0f }, { "garden", 0.0f }, { "width", 80.0f } }) set (x, id, v);
        const auto all = [&] { std::vector<float> v; for (auto* q : x.getParameters()) v.push_back (q->getValue()); return v; };
        const auto first = all(); x.luck (r); check (first != all(), "the clover changes things"); const bool went = x.goBack(); const auto back = all(); float off = 0; for (size_t i = 0; i < back.size(); ++i) off = juce::jmax (off, std::abs (back[i] - first[i])); check (went && off < 1e-5f, "and right-click brings them back, off by " + juce::String (off, 7)); check (! x.goBack(), "but no further than the start");
        double quiet = 1e9, loud = 0, peak = 0; bool kept = true; juce::Random n (3); juce::MidiBuffer m;
        for (int i = 0; i < 100; ++i)
        {
            x.luck (r); kept &= std::abs (x.value ("mix") - 100) < 0.01f && std::abs (x.value ("level") + 3) < 0.01f && x.value ("sync") == 0 && x.value ("garden") == 0 && x.value ("boot") == 0;
            GardenHoseProcessor y; juce::MemoryBlock s; x.getStateInformation (s); y.setStateInformation (s.getData(), (int) s.getSize()); y.setPlayConfigDetails (2, 2, 44100, 441); y.prepareToPlay (44100, 441);
            double sum = 0; for (int b = 0; b < 600; ++b)
            {
                juce::AudioBuffer<float> a (2, 441); for (int j = 0; j < 441; ++j) { a.setSample (0, j, 0.5f * (n.nextFloat() - 0.5f)); a.setSample (1, j, a.getSample (0, j)); }
                y.processBlock (a, m); peak = juce::jmax (peak, (double) a.getMagnitude (0, 441)); if (b >= 400) sum += juce::jmax (a.getRMSLevel (0, 0, 441), a.getRMSLevel (1, 0, 441));
            }
            const double db = 20 * std::log10 (sum / 200 + 1e-9); if (db < quiet) quiet = db; loud = i == 0 ? db : juce::jmax (loud, db);
        }
        check (kept, "luck leaves mix, level, timing, the boot and the garden alone");
        check (quiet > -36 && loud < -6 && peak < 2.6, "a hundred lucky hoses: " + juce::String (quiet, 1) + " to " + juce::String (loud, 1) + " dB, peak " + juce::String (peak, 2));
    }
    if (part (1))
    {
    p.loadPreset (7); set (p, "lengthB", 77);
    juce::MemoryBlock saved; p.getStateInformation (saved);
    GardenHoseProcessor q; q.setStateInformation (saved.getData(), (int) saved.getSize());
    bool same = true; for (int i = 0; i < p.getParameters().size(); ++i) same &= std::abs (p.getParameters()[i]->getValue() - q.getParameters()[i]->getValue()) < 1e-4f;
    check (same, "saved settings come back");
    q.setStateInformation ("rubbish", 7); check (true, "rubbish state is ignored");
    }
    if (part (3))
    {
    for (auto [in, out] : { std::pair { 1, 1 }, { 1, 2 }, { 2, 2 } })
        for (int preset = 0; preset < (int) factoryPresets().size(); ++preset)
        {
            GardenHoseProcessor x; x.setPlayConfigDetails (in, out, 44100, 333); x.loadPreset (preset); x.prepareToPlay (44100, 333);
            juce::Random rnd (1); float most = 0; double sum = 0; juce::MidiBuffer m;
            for (int b = 0; b < 400; ++b)
            {
                juce::AudioBuffer<float> a (juce::jmax (in, out), 333); a.clear();
                if (b < 200) for (int c = 0; c < in; ++c) for (int i = 0; i < 333; ++i) a.setSample (c, i, rnd.nextFloat() - 0.5f);
                x.processBlock (a, m); most = juce::jmax (most, a.getMagnitude (0, 333));
                if (b > 100 && b < 200) sum += a.getRMSLevel (0, 0, 333);
            }
            if (! (most < 3.5f) || sum < 1) check (false, juce::String (factoryPresets()[(size_t) preset].name) + " peak " + juce::String (most) + " sum " + juce::String (sum));
        }
    check (true, "every preset makes a sensible level, mono and stereo");
    }
    if (part (4))
    {   // using the picture: find each thing by its tooltip, then drag it
        GardenHoseProcessor x; GardenHoseEditor e (x); auto& s = e.yard.scene; s.tick (1); 
        const auto now = juce::Time::getCurrentTime();
        const auto mouse = [&] (juce::Point<float> at, juce::Point<float> from)
        { return juce::MouseEvent (juce::Desktop::getInstance().getMainMouseSource(), at, juce::ModifierKeys::leftButtonModifier, 1, 0, 0, 0, 0, &s, &s, now, from, now, 1, true); };
        const auto find = [&] (const char* words) -> juce::Point<float>
        {
            for (int yy = 60; yy < 420; yy += 6) for (int xx = 0; xx < 1080; xx += 6)
            { const juce::Point<float> at ((float) xx, (float) yy); s.mouseMove (mouse (at, at)); if (s.getTooltip().startsWith (words)) return at; }
            return { -1, -1 };
        };
        const auto drag = [&] (const char* words, juce::Point<float> by) { const auto a = find (words); if (a.x < 0) check (false, words); s.mouseDown (mouse (a, a)); s.mouseDrag (mouse (a + by, a)); s.mouseUp (mouse (a + by, a)); s.tick (1); };
        drag ("Drag the sun", { 0, -30 });    check (std::abs (x.value ("sun") - 38) < 0.2f, "dragging the sun up warms it: " + juce::String (x.value ("sun")));
        drag ("Clothes peg", { 60, 55 });     const float k = juce::jmax (x.value ("kinkA"), x.value ("kinkB")); check (std::abs (k - 50) < 1, "dragging the peg down pinches: " + juce::String (k));
        const float a0 = x.value ("lengthA") + x.value ("lengthB"); drag ("Drag right", { 90, 0 }); check (x.value ("lengthA") + x.value ("lengthB") > a0 * 1.2f, "dragging a hose lengthens it");
        int asked = 0; s.onEndClicked = [&] (int, bool speaker, juce::Rectangle<int>) { asked += speaker ? 1 : 10; };
        for (const char* w : { "Click for a different speaker", "Click for a different microphone" }) { const auto q = find (w); s.mouseDown (mouse (q, q)); s.mouseUp (mouse (q, q)); }
        check (asked == 11, "clicking the speaker and the microphone asks for a new one");
        const auto b = find ("Stand on it"); s.mouseDown (mouse (b, b)); const bool down = x.value ("stomp") > 0.5f; s.mouseUp (mouse (b, b));
        check (down && x.value ("stomp") < 0.5f, "the boot stands on it, then gets off");
        // poke, drag, patch
        x.loadPreset (0); s.tick (1); const auto holes = [&] { return juce::roundToInt (x.value ("holesA") + x.value ("holesB")); }; const int h0 = holes();
        const auto click = [&] (juce::Point<float> at) { s.mouseDown (mouse (at, at)); s.mouseUp (mouse (at, at)); s.tick (0.02); };
        const auto q = find ("Drag right"); const float len = x.value ("lengthA") + x.value ("lengthB"); click (q);
        check (holes() == h0 + 1 && len == x.value ("lengthA") + x.value ("lengthB"), "clicking a hose pokes a hole in it");
        s.mouseMove (mouse (q, q)); check (s.getTooltip().startsWith ("A hole"), "right where it was clicked");
        const auto places = [&] { float t = 0; for (const char* id : { "hole1A", "hole2A", "hole3A", "hole1B", "hole2B", "hole3B" }) t += x.value (id); return t; };
        juce::Point<float> to { -1, -1 };   // further along the same hose
        for (int yy = 180; yy < 290 && to.x < 0; yy += 3) { const juce::Point<float> at (660.0f, (float) yy); s.mouseMove (mouse (at, at)); if (s.getTooltip().startsWith ("Drag right")) to = at.translated (0, 9); }
        const float p0 = places(); s.mouseMove (mouse (q, q)); s.mouseDown (mouse (q, q)); s.mouseDrag (mouse (to, q)); s.mouseUp (mouse (to, q)); s.tick (0.02);
        s.mouseMove (mouse (to, to)); check (to.x > 0 && s.getTooltip().startsWith ("A hole") && places() - p0 > 10 && holes() == h0 + 1, "a hole can be dragged along the hose, by " + juce::String (places() - p0) + "%");
        auto g = find ("A hole"); s.mouseDown (mouse (g, g)); s.mouseDrag (mouse (g + juce::Point<float> (0, -120), g)); s.mouseUp (mouse (g + juce::Point<float> (0, -120), g)); s.tick (0.02);
        check (holes() == h0, "dragging it off the hose patches it");
        const auto e2 = find ("Drag right"); click (e2); s.mouseDoubleClick (mouse (e2, e2)); s.tick (0.02); check (holes() == h0, "double-clicking bare hose leaves it as it was");
        for (int i = 0; i < 20; ++i) { const auto w = find ("Drag right"); click (w); } check (x.value ("holesA") <= 8 && x.value ("holesB") <= 8, "eight holes is the most a hose can take");
        int menus = 0; s.onCloudClicked = [&] (juce::Rectangle<int>) { ++menus; }; s.onBootMenu = [&] (juce::Rectangle<int>) { menus += 10; };
        click (find ("Click for different weather")); check (menus == 1, "clicking a cloud asks for weather");
        const juce::MouseEvent right (juce::Desktop::getInstance().getMainMouseSource(), b, juce::ModifierKeys::rightButtonModifier, 1, 0, 0, 0, 0, &s, &s, now, b, now, 1, false);
        s.mouseDown (right); check (menus == 11 && x.value ("stomp") < 0.5f, "right-clicking the boot asks how often, and does not stand on it"); s.mouseUp (right);
        for (int i = 0; i < x.getParameters().size(); ++i) for (float v : { 0.0f, 1.0f }) { x.getParameters()[i]->setValueNotifyingHost (v); s.tick (0.02); e.createComponentSnapshot (e.getLocalBounds(), true, 0.3f); }
        check (true, "the picture draws with every setting at both ends");
    }
    if (part (3))
    {   // switching presets while it plays: nothing worse than the sound itself
        GardenHoseProcessor x; x.setPlayConfigDetails (2, 2, 48000, 256); x.prepareToPlay (48000, 256); float most = 0; juce::MidiBuffer m; double ph = 0;
        for (int b = 0; b < 2600; ++b)
        {
            if (b % 100 == 99) x.loadPreset ((b / 100) % (int) factoryPresets().size());
            juce::AudioBuffer<float> a (2, 256); for (int i = 0; i < 256; ++i) { ph += 0.026; a.setSample (0, i, 0.25f * (float) std::sin (ph)); a.setSample (1, i, a.getSample (0, i)); }
            x.processBlock (a, m); most = juce::jmax (most, a.getMagnitude (0, 256));
        }
        check (most < 2.6f, "preset switching stays in bounds, peak " + juce::String (most));
    }
    temp.deleteRecursively();
    std::printf ("\n%s\n", failures ? "SOMETHING LEAKS" : "watertight"); return failures;
}
