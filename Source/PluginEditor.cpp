#include "PluginEditor.h"
using namespace look;

Knob::Knob (GardenHoseProcessor& p, const juce::String& id, const juce::String& l, const juce::String& tip) : proc (p), label (l)
{
    addAndMakeVisible (slider);
    slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    slider.setColour (juce::Slider::textBoxTextColourId, cream);
    slider.setTooltip (tip); slider.setTitle (l); slider.setWantsKeyboardFocus (true);
    slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.22f, juce::MathConstants<float>::pi * 2.78f, true);
    attach (id);
}
void Knob::attach (const juce::String& id)
{
    attachment.reset();
    auto* p = proc.apvts.getParameter (id);
    attachment = std::make_unique<juce::SliderParameterAttachment> (*p, slider);
    slider.setDoubleClickReturnValue (true, p->convertFrom0to1 (p->getDefaultValue()));
    slider.updateText();
}
void Knob::resized() { slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, getWidth(), 18); slider.setBounds (getLocalBounds().withTrimmedTop (18)); }
void Knob::paint (juce::Graphics& g) { g.setColour (mustard); g.setFont (font (13, true)); g.drawText (label, getLocalBounds().removeFromTop (17).withTrimmedRight (roomBesideLabel), juce::Justification::centred, false); }

void Rack::paint (juce::Graphics& g)
{
    const float w = (float) getWidth() / 9, h = (float) getHeight();
    for (int i = 0; i < 9; ++i)
    {
        const auto cell = juce::Rectangle<float> (w * (float) i, 0, w, h).reduced (2, 0);
        const bool on = i == chosen;
        if (on || i == over) { g.setColour (on ? cream : cream.withAlpha (0.18f)); g.fillRoundedRectangle (cell, 5); }
        if (on && hasKeyboardFocus (true)) { g.setColour (mustard); g.drawRoundedRectangle (cell.reduced (1), 5, 2.5f); }
        GardenScene::drawCoil (g, cell.withTrimmedBottom (22).reduced (0, 2), i);
        g.setColour (on ? ink : cream); g.setFont (font (12, on));
        g.drawFittedText (hose::typeOf (i).name, cell.withTrimmedTop (h - 21).toNearestInt(), juce::Justification::centred, 1, 0.8f);
    }
}
bool Rack::keyPressed (const juce::KeyPress& k)
{
    const int d = k == juce::KeyPress::rightKey ? 1 : k == juce::KeyPress::leftKey ? -1 : 0;
    if (d == 0) return false;
    if (onPick) onPick (juce::jlimit (0, 8, chosen + d));
    return true;
}

Picker::Picker (GardenHoseProcessor& p, const juce::String& id, const juce::String& l, const juce::String& tip) : proc (p)
{
    box.addItemList (p.apvts.getParameter (id)->getAllValueStrings(), 1); box.setTooltip (tip);
    addAndMakeVisible (box);
    attach (id, l);
}
void Picker::attach (const juce::String& id, const juce::String& l)
{
    attachment.reset();
    attachment = std::make_unique<juce::ComboBoxParameterAttachment> (*proc.apvts.getParameter (id), box);
    label = l; box.setTitle (l); repaint();
}
void Picker::paint (juce::Graphics& g) { g.setColour (mustard); g.setFont (font (13, true)); g.drawText (label, 1, 0, getWidth(), 16, juce::Justification::centredLeft); }

Asker::Asker()
{
    setTitle ("Question"); setWantsKeyboardFocus (true); setFocusContainerType (FocusContainerType::keyboardFocusContainer);
    addChildComponent (field); addAndMakeVisible (yes); addAndMakeVisible (no);
    field.setFont (font (18)); field.setTitle ("Name"); field.setInputRestrictions (60); field.setJustification (juce::Justification::centredLeft);
    field.onTextChange = [this] { looked(); };
    field.onReturnKey = [this] { looked(); if (yes.isEnabled()) yes.onClick(); };
    field.onEscapeKey = [this] { close(); };
    no.onClick = [this] { close(); };
    yes.onClick = [this] { const auto d = done; const auto text = field.getText(); close(); if (d) d (text); };
    setVisible (false);
}
void Asker::open (const juce::String& t, Done d)
{
    title_ = t; done = std::move (d); note = {}; look_ = nullptr;
    yes.setEnabled (true); no.setVisible (true); field.setVisible (false);
    setVisible (true); toFront (false); resized(); repaint();
    if (isShowing()) grabKeyboardFocus();
}
void Asker::ask (const juce::String& t, const juce::String& button, Done d) { open (t, std::move (d)); yes.setButtonText (button); }
void Asker::tell (const juce::String& t) { open (t, nullptr); yes.setButtonText ("OK"); no.setVisible (false); }
void Asker::askName (const juce::String& t, const juce::String& start, Done d, std::function<std::pair<juce::String, juce::String> (const juce::String&)> look)
{
    open (t, std::move (d)); look_ = std::move (look);
    field.setVisible (true); field.setText (start, juce::dontSendNotification); field.selectAll(); looked();
    if (field.isShowing()) field.grabKeyboardFocus();
}
void Asker::looked()
{
    if (! look_) return;
    const auto [words, button] = look_ (field.getText());
    note = words; yes.setEnabled (button.isNotEmpty()); yes.setButtonText (button.isEmpty() ? "SAVE" : button); yes.setAlpha (button.isEmpty() ? 0.45f : 1.0f); repaint();
}
bool Asker::keyPressed (const juce::KeyPress& k)
{
    if (k == juce::KeyPress::escapeKey) { close(); return true; }
    if (k == juce::KeyPress::returnKey && yes.isEnabled()) { yes.onClick(); return true; }
    return false;
}
void Asker::resized()
{
    auto c = card().reduced (22, 16);
    auto buttons = c.removeFromBottom (32);
    yes.setBounds (buttons.removeFromRight (104)); buttons.removeFromRight (10); no.setBounds (buttons.removeFromRight (104));
    c.removeFromTop (34); field.setBounds (c.removeFromTop (32));
}
void Asker::paint (juce::Graphics& g)
{
    g.fillAll (ink.withAlpha (0.6f));
    const auto c = card().toFloat();
    g.setColour (cream); g.fillRoundedRectangle (c, 7); g.setColour (ink); g.drawRoundedRectangle (c, 7, 3);
    auto t = card().reduced (22, 16);
    g.setFont (font (19, true)); g.drawFittedText (title_, field.isVisible() ? t.removeFromTop (28) : t.withTrimmedBottom (40), juce::Justification::centredLeft, 3);
    if (note.isNotEmpty()) { g.setColour (red.darker (0.25f)); g.setFont (font (14)); g.drawFittedText (note, field.getBounds().translated (0, 34).withHeight (20), juce::Justification::centredLeft, 1); }
}

void UnitSwitch::paintButton (juce::Graphics& g, bool over, bool)
{
    auto r = getLocalBounds().toFloat().reduced (0.75f);
    g.setColour (ink.withAlpha (over ? 0.75f : 0.45f)); g.fillRoundedRectangle (r, 4);
    if (hasKeyboardFocus (true)) { g.setColour (mustard); g.drawRoundedRectangle (r, 4, 1.5f); }
    const bool m = Units::metres();
    const auto put = [&] (const char* t, juce::Rectangle<float> at, bool on) { g.setColour (on ? mustard : cream.withAlpha (0.5f)); g.setFont (font (12, on)); g.drawText (t, at, juce::Justification::centred, false); };
    const float w = r.getWidth();
    put ("ft", r.withWidth (w * 0.45f), ! m); put ("/", juce::Rectangle<float> (14, r.getHeight()).withCentre ({ r.getX() + w * 0.49f, r.getCentreY() }), false); put ("m", r.withTrimmedLeft (w * 0.52f), m);
}

void SwapArrows::paintButton (juce::Graphics& g, bool over, bool down)
{
    const auto c = getLocalBounds().toFloat().getCentre();
    const float r = (float) getWidth() * 0.5f - 2, z = r / 19 * (down ? 0.92f : 1.0f);
    g.setColour (over ? juce::Colours::white : cream); g.fillEllipse (juce::Rectangle<float> (2 * r, 2 * r).withCentre (c));
    g.setColour (hasKeyboardFocus (true) ? mustard : ink); g.drawEllipse (juce::Rectangle<float> (2 * r, 2 * r).withCentre (c), hasKeyboardFocus (true) ? 3.0f : 2.2f);
    juce::Path arrow;   // pointing up
    arrow.addArrow ({ -5.5f, 9.5f, -5.5f, -11.5f }, 4.0f, 10.0f, 8.0f);
    for (int h = 0; h < 2; ++h)
    {
        const auto t = juce::AffineTransform::rotation (juce::MathConstants<float>::pi * (scene.turned() + (float) h)).scaled (z).translated (c);
        g.setColour (h == 0 ? hedge : clay); g.fillPath (arrow, t);
        g.setColour (ink); g.strokePath (arrow, juce::PathStrokeType (1.3f), t);
    }
}

void Drip::show (bool changed)
{
    if (falling()) { if (scene.time() - fellAt < 0.5) return; fellAt = -1; setVisible (false); }
    if (changed && ! isVisible()) since = scene.time();
    setVisible (changed);
}
void Drip::paintButton (juce::Graphics& g, bool over, bool)
{
    const float w = (float) getWidth(), grown = juce::jlimit (0.0f, 1.0f, (float) (scene.time() - since) / 0.35f);
    const float t = falling() ? (float) (scene.time() - fellAt) : 0.0f, sway = std::sin ((float) scene.time() * 2.4f) * 1.0f;
    const float z = grown * (over ? 1.15f : 1.0f), y = 1 + 90 * t * t, alpha = juce::jmax (0.0f, 1 - t * 2);
    juce::Path p;   // hanging by its point
    p.startNewSubPath (0, 0); p.cubicTo (1.5f, 5, 7, 9, 7, 14.5f); p.cubicTo (7, 18.8f, 3.9f, 21.5f, 0, 21.5f); p.cubicTo (-3.9f, 21.5f, -7, 18.8f, -7, 14.5f); p.cubicTo (-7, 9, -1.5f, 5, 0, 0); p.closeSubPath();
    const auto at = juce::AffineTransform::scale (z).rotated (falling() ? 0.0f : sway * 0.06f).translated (w * 0.5f, y);
    g.setColour (water.withAlpha (alpha)); g.fillPath (p, at);
    g.setColour ((hasKeyboardFocus (true) ? mustard : ink).withAlpha (alpha)); g.strokePath (p, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved), at);
    juce::Path shine; shine.addEllipse (-4, 11, 3, 5.5f); g.setColour (juce::Colours::white.withAlpha (0.85f * alpha)); g.fillPath (shine, at);
}

void Clover::paintButton (juce::Graphics& g, bool over, bool down)
{
    const float w = (float) getWidth(), t = (float) (scene.time() - spunAt), turn = t < 1.2f ? juce::MathConstants<float>::twoPi * 2 * (1 - std::pow (1 - t / 1.2f, 3.0f)) : 0.0f;
    const juce::Point<float> c { w * 0.5f, w * 0.5f };
    g.setColour (ink.withAlpha (0.18f)); g.fillEllipse (juce::Rectangle<float> (w * 0.7f, 6).withCentre ({ c.x, (float) getHeight() - 5 }));
    juce::Path stem; stem.startNewSubPath (c); stem.quadraticTo (c.x + 1, c.y + 12, c.x - 4, (float) getHeight() - 5);
    g.setColour (ink); g.strokePath (stem, juce::PathStrokeType (4.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); g.setColour (hedge); g.strokePath (stem, juce::PathStrokeType (2.2f));
    juce::Path leaf; leaf.startNewSubPath (0, 0); leaf.cubicTo (-10, -4, -9, -14, -4, -14); leaf.cubicTo (-1.5f, -14, 0, -12, 0, -10.5f); leaf.cubicTo (0, -12, 1.5f, -14, 4, -14); leaf.cubicTo (9, -14, 10, -4, 0, 0); leaf.closeSubPath();
    const float z = w / 34 * (down ? 0.9f : over ? 1.12f : 1.0f), sway = 0.07f * std::sin ((float) scene.time() * 1.5f);
    for (int i = 0; i < 4; ++i)
    {
        const auto at = juce::AffineTransform::rotation (juce::MathConstants<float>::halfPi * ((float) i + 0.5f) + turn + sway).scaled (z).translated (c);
        g.setColour (over ? C (0xff6cc36a) : C (0xff4da354)); g.fillPath (leaf, at);
        g.setColour (hasKeyboardFocus (true) ? mustard : ink); g.strokePath (leaf, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved), at);
        juce::Path vein; vein.startNewSubPath (0, -2); vein.lineTo (0, -7.5f); g.setColour (cream.withAlpha (0.7f)); g.strokePath (vein, juce::PathStrokeType (1.1f), at);
    }
}

Yard::Yard (GardenHoseProcessor& p) : scene (p), proc (p)
{
    addAndMakeVisible (scene); addAndMakeVisible (rack);
    const auto a = [&] (const char* id, const char* name, const char* tip) { addAndMakeVisible (perHose.add (new Knob (p, juce::String (id) + "A", name, tip))); perHose.getLast()->setComponentID (id); };
    a ("length", "LENGTH",  "How much hose. About a foot per millisecond. Goes up to a mile. Type 25 ft or 7.6 m.");
    a ("bore",   "FATNESS", "Narrow hoses lose more top end to the walls. Very wide ones let the highs rattle from side to side.");
    a ("sock",   "SOCK",    "Stuffs the end so it stops echoing back up the hose. The original used foam and four feet of spare hose. Take it out for ringing.");
    a ("kink",   "KINK",    "Pinches the hose. Sound bounces off the pinch both ways, and what gets through hisses.");
    a ("kinkAt", "KINK AT", "Where the kink is, from speaker to microphone. Changes the notes it rings at.");
    a ("holes",  "HOLES",   "Pokes holes. Each one lets the sound out early, on alternate sides, so you hear a cluster of echoes.");

    const auto r = [&] (const char* id, const char* name, const char* tip) { addAndMakeVisible (rest.add (new Knob (p, id, name, tip))); };
    r ("drive",      "TAP",         "Opens the tap: pushes the little speaker until it distorts.");
    r ("again",      "ROUND AGAIN", "Feeds the far end back into the funnel. Dies away below 100%, sings by itself above.");
    r ("wiggle",     "WIGGLE",      "Somebody is waving the hose about. Chorus, then seasickness.");
    r ("wiggleRate", "HOW FAST",    "Speed of the wiggling.");
    r ("tidy",       "TIDY UP",     "0% is duct tape and a funnel. 100% is a careful engineer with foam and tuning screws: flatter and brighter.");
    r ("garden",     "GARDEN",      "You are outside. The hoses bounce off the shed, the fence and the house, and there is weather: click a cloud to change it. Rain plays the hoses.");
    r ("width",      "WIDTH",       "Stereo width of the hoses. 0% is mono.");
    r ("mix",        "MIX",         "Dry to hose. At 50% both are at full level, for doubling.");
    r ("level",      "LEVEL",       "Output level.");

    const auto c = [&] (const char* id, const char* name, const char* tip) { addAndMakeVisible (pickers.add (new Picker (p, id, name, tip))); };
    c ("speaker",  "SPEAKER",       "What is taped to the funnel. You can also click it in the garden.");
    c ("mic",      "MICROPHONE",    "What is taped to the far end. You can also click it in the garden.");
    c ("plumbing", "PLUMBING",      "One hose, one per side, one into the other, one in the middle with the other at the sides, or both at once.");
    c ("fill",     "FILLED WITH",   "Changes the speed of sound, so it changes the delay and the tone. Liquids depend on how stretchy the hose is.");
    c ("sync",     "CUT TO",        "Cuts the hoses to length. In time: hose A is exactly that long, and B stays in proportion. To a note: they ring at that pitch when you play something into them, and SOCK sets how long for. B's LENGTH then picks unison, fourth, fifth or octave.");
    {   // sixty notes are too many for one list
        auto& box = pickers.getLast()->box; auto& menu = *box.getRootMenu(); menu.clear();
        const auto& names = GardenHoseProcessor::syncNames();
        for (int i = 0; i < GardenHoseProcessor::kFirstNote; ++i) menu.addItem (i + 1, names[i]);
        menu.addSeparator(); menu.addSectionHeader ("Ring at a note");
        for (int o = 0; o < GardenHoseProcessor::kNotes / 12; ++o)
        {
            juce::PopupMenu notes;
            for (int i = 0; i < 12; ++i) { const int at = GardenHoseProcessor::kFirstNote + o * 12 + i; notes.addItem (at + 1, names[at]); }
            const double hz = GardenHoseProcessor::noteHz (GardenHoseProcessor::kFirstNote + o * 12);
            menu.addSubMenu ("C" + juce::String (o + 1) + " to B" + juce::String (o + 1) + "   (from " + juce::String (juce::roundToInt (hz)) + " Hz)", notes);
        }
        pickers.getLast()->attach ("sync", "CUT TO");
    }

    stomp.setTooltip ("Hold to squash both hoses flat. Right-click to have it done in time.");
    stomp.setTitle ("Stand on it");
    stomp.onMenu = [this] { choose ("boot", stomp.getBounds(), "Stomp in time"); };
    scene.onBootMenu = [this] (juce::Rectangle<int> at) { choose ("boot", at, "Stomp in time"); };
    scene.onCloudClicked = [this] (juce::Rectangle<int> at)
    {
        choose ("weather", at, "Weather", [this] (int)
        {   // no use having weather that cannot be heard
            auto* g = proc.apvts.getParameter ("garden");
            if (g->getValue() <= 0) { g->beginChangeGesture(); g->setValueNotifyingHost (g->convertTo0to1 (35)); g->endChangeGesture(); }
        });
    };
    bootAttachment = std::make_unique<juce::ParameterAttachment> (*p.apvts.getParameter ("boot"), [this] (float) { showBoot(); });
    showBoot();
    addAndMakeVisible (stomp);
    stompAttachment = std::make_unique<juce::ParameterAttachment> (*p.apvts.getParameter ("stomp"), [this] (float v) { stomp.setToggleState (v > 0.5f, juce::dontSendNotification); });
    stomp.onStateChange = [this]
    {
        const bool down = stomp.isDown();
        if (down == (stomp.getProperties()["was"].operator bool())) return;
        stomp.getProperties().set ("was", down);
        if (down) { stompAttachment->beginGesture(); stompAttachment->setValueAsPartOfGesture (1); }
        else      { stompAttachment->setValueAsPartOfGesture (0); stompAttachment->endGesture(); }
    };

    ends.setTooltip ("Gives hose A and hose B their own speaker, microphone and filling. When it is on, choose HOSE A or HOSE B below to see what that hose has.");
    ends.setTitle ("Separate ends"); ends.setClickingTogglesState (true);
    addAndMakeVisible (ends);
    ends.onClick = [this]
    {
        if (ends.getToggleState())   // start from what is already there, so that splitting changes nothing by itself
            for (const char* id : { "speaker", "mic", "fill" })
            {
                auto* b = proc.apvts.getParameter (juce::String (id) + "B");
                b->beginChangeGesture(); b->setValueNotifyingHost (proc.apvts.getParameter (id)->getValue()); b->endChangeGesture();
            }
        endsAttachment->setValueAsCompleteGesture (ends.getToggleState() ? 1.0f : 0.0f);
    };
    endsAttachment = std::make_unique<juce::ParameterAttachment> (*p.apvts.getParameter ("ownEnds"), [this] (float v) { ends.setToggleState (v > 0.5f, juce::dontSendNotification); showEnds(); });
    endsAttachment->sendInitialUpdate();
    scene.onEndClicked = [this] (int h, bool speaker, juce::Rectangle<int> at) { chooseEnd (h, speaker, at); };

    presets.setTitle ("Preset"); presets.setTooltip ("Presets, and the ones you have saved");
    presets.beforeOpening = [this] { listPresets(); };
    presets.onChange = [this] { if (presets.getSelectedId() > 0) choosePreset (presets.getSelectedId()); };   // from the keyboard
    presets.onPick = [this] (int id) { choosePreset (id); };
    drip.setTooltip ("You have changed this preset. Click the drip to put it back how it was.");
    drip.onClick = [this] { if (drip.falling()) return; proc.reloadPreset(); drip.fall(); };
    clover.setTooltip ("Feeling lucky? Click for hoses nobody has thought of. Right-click to go back to what you had.");
    clover.onClick = [this] { proc.luck (dice); clover.spin(); checkPreset(); };
    clover.onBack = [this] { if (proc.goBack()) { clover.spin(); listPresets(); checkPreset(); } };
    for (auto* x : { (juce::Button*) &clover, (juce::Button*) &drip }) { x->setMouseCursor (juce::MouseCursor::PointingHandCursor); addAndMakeVisible (x); }
    drip.setVisible (false);
    listPresets();
    prev.onClick = [this] { turnPreset (-1); }; next.onClick = [this] { turnPreset (1); };
    save.setTooltip ("Saves these settings as a preset of your own."); save.setTitle ("Save preset");
    save.onClick = [this] { askToSave(); };
    swap.setTooltip ("Swaps the hoses round. End to end, the other one goes first. Side by side, they change sides. Both at once, the one in front is close to you and the other is further off.");
    swap.setMouseCursor (juce::MouseCursor::PointingHandCursor); units.setMouseCursor (juce::MouseCursor::PointingHandCursor);
    swap.onClick = [this] { swapHoses(); };
    units.setTooltip ("Lengths in feet or metres. Click to change."); units.setTitle ("Feet or metres");
    units.onClick = [this] { setMetres (! Units::metres()); };
    flipAttachment = std::make_unique<juce::ParameterAttachment> (*p.apvts.getParameter ("flip"), [this] (float) { showOrder(); });
    plumbingAttachment = std::make_unique<juce::ParameterAttachment> (*p.apvts.getParameter ("plumbing"), [this] (float) { showOrder(); });
    flipAttachment->sendInitialUpdate();
    for (auto* x : { (juce::Button*) &save, (juce::Button*) &swap, (juce::Button*) &units }) addAndMakeVisible (x);
    prev.setTitle ("Previous preset"); next.setTitle ("Next preset");
    for (auto* x : { (juce::Component*) &presets, (juce::Component*) &prev, (juce::Component*) &next, (juce::Component*) &tabA, (juce::Component*) &tabB }) addAndMakeVisible (x);

    tabA.onClick = [this] { pickHose (0); }; tabB.onClick = [this] { pickHose (1); };
    scene.onHosePicked = [this] (int h) { pickHose (h); };
    rack.onPick = [this] (int t) { typeAttachment->setValueAsCompleteGesture ((float) t); };
    addChildComponent (asker);
    setSize (W, H);
    pickHose (0); showUnits();
    startTimerHz (5);
}

// ---- presets. Built-in ones are 1 and up, yours 1001 and up; 9001 and 9002 are things to do.
void Yard::listPresets()
{
    mine = GardenHoseProcessor::savedPresets();
    presets.clear (juce::dontSendNotification);
    if (! mine.isEmpty())
    {
        presets.addSectionHeading ("Yours");
        for (int i = 0; i < mine.size(); ++i) presets.addItem (mine[i], 1001 + i);
        presets.addSectionHeading ("Built in");
    }
    int id = 0; for (const auto& q : factoryPresets()) presets.addItem (q.name, ++id);
    presets.addSeparator();
    const auto name = proc.savedPresetName();
    presets.addItem (mine.contains (name) ? "Delete \"" + name + "\"..." : juce::String ("Delete..."), 9001);
    presets.setItemEnabled (9001, mine.contains (name));
    presets.addItem ("Show my presets in Finder", 9002);
    showPreset();
}
void Yard::showPreset()
{
    shown = presetKey();
    const auto name = proc.savedPresetName();
    if (name.isEmpty()) presets.setSelectedId ((int) proc.apvts.state.getProperty ("preset", 0) + 1, juce::dontSendNotification);
    else if (const int i = mine.indexOf (name); i >= 0) presets.setSelectedId (1001 + i, juce::dontSendNotification);
    else { presets.setSelectedId (0, juce::dontSendNotification); presets.setText (name, juce::dontSendNotification); }   // since deleted, but still what this is
}
void Yard::checkPreset() { drip.show (proc.presetChanged()); }
void Yard::choose (const char* id, juce::Rectangle<int> at, const juce::String& title, std::function<void (int)> after)
{
    auto* q = proc.apvts.getParameter (id);
    const auto names = q->getAllValueStrings(); const int now = juce::roundToInt (live (id));
    juce::PopupMenu m; m.setLookAndFeel (&getLookAndFeel()); m.addSectionHeader (title);
    for (int i = 0; i < names.size(); ++i) m.addItem (i + 1, names[i], true, i == now);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetScreenArea (localAreaToGlobal (at)).withParentComponent (getTopLevelComponent()),
        [q, after, safe = juce::Component::SafePointer<Yard> (this)] (int chosen)
        {
            if (chosen <= 0 || safe == nullptr) return;
            q->beginChangeGesture(); q->setValueNotifyingHost (q->convertTo0to1 ((float) chosen - 1)); q->endChangeGesture();
            if (after) after (chosen - 1);
        });
}
void Yard::showBoot()
{
    const int i = juce::roundToInt (live ("boot"));
    stomp.setButtonText (i == 0 ? juce::String ("STAND ON IT") : "STOMP\n" + GardenHoseProcessor::bootNames()[i].upToFirstOccurrenceOf (",", false, false) + (i > 5 ? " OFF" : ""));
}
void Yard::choosePreset (int id)
{
    if (id == 9001) { showPreset(); askToDelete(); return; }
    if (id == 9002) { showPreset(); Places::presets().createDirectory(); Places::presets().revealToUser(); return; }
    if (proc.presetChanged()) proc.remember();   // so the clover can bring it back
    if (id > 1000)
    {
        const auto name = mine[id - 1001];
        if (! proc.loadSavedPreset (name)) asker.tell ("\"" + name + "\" would not open. The file may be damaged or gone.");
    }
    else proc.loadPreset (id - 1);
    listPresets(); checkPreset();
}
void Yard::turnPreset (int by)
{
    listPresets();
    const int all = mine.size() + (int) factoryPresets().size(), id = presets.getSelectedId();
    const int at = id > 1000 ? id - 1001 : id > 0 ? mine.size() + id - 1 : by > 0 ? -1 : 0, to = (at + by + all) % all;
    choosePreset (to < mine.size() ? 1001 + to : to - mine.size() + 1);
}
void Yard::askToSave()
{
    asker.askName ("Name this preset", proc.savedPresetName(),
        [this] (const juce::String& name)
        {
            if (! proc.savePreset (name)) asker.tell ("That could not be saved. Check that this folder can be written to: " + Places::presets().getFullPathName());
            listPresets(); checkPreset();
        },
        [] (const juce::String& typed) -> std::pair<juce::String, juce::String>
        {
            const auto name = GardenHoseProcessor::tidyName (typed);
            if (name.isEmpty()) return { typed.trim().isEmpty() ? "" : "That name cannot be used.", "" };
            if (GardenHoseProcessor::presetFile (name).existsAsFile()) return { "You already have one called that. This replaces it.", "REPLACE" };
            return { name != typed.trim() ? "Saved as: " + name : juce::String(), "SAVE" };
        });
}
void Yard::askToDelete()
{
    const auto name = proc.savedPresetName();
    if (! mine.contains (name)) return;
    asker.ask ("Delete \"" + name + "\"? It goes to the Trash.", "DELETE", [this, name] (const juce::String&)
    {
        if (! GardenHoseProcessor::presetFile (name).moveToTrash()) asker.tell ("\"" + name + "\" could not be deleted.");
        listPresets();
    });
}
void Yard::timerCallback()
{   // the host, or another Garden Hose, may have changed things
    if (shown != presetKey()) listPresets();
    checkPreset();
    if (shownMetres != Units::metres()) showUnits();
}

// ---- which hose goes first
void Yard::swapHoses()
{
    const bool flip = live ("flip") < 0.5f;
    flipAttachment->setValueAsCompleteGesture (flip ? 1.0f : 0.0f);
    if (juce::roundToInt (live ("plumbing")) == (int) hose::Plumbing::oneHose) pickHose (flip ? 1 : 0);
}
void Yard::showOrder()
{
    const bool flip = live ("flip") > 0.5f;
    const juce::String a = flip ? "B" : "A", b = flip ? "A" : "B";
    switch ((hose::Plumbing) juce::roundToInt (live ("plumbing")))
    {
        case hose::Plumbing::oneHose:      order = "Only " + a + " is playing"; break;
        case hose::Plumbing::sideBySide:   order = a + " on the left, " + b + " on the right"; break;
        case hose::Plumbing::endToEnd:     order = a + " pours into " + b; break;
        case hose::Plumbing::midAndSide:   order = a + " in the middle, " + b + " at the sides"; break;
        case hose::Plumbing::bothTogether: order = a + " up close, " + b + " further off"; break;
    }
    repaint();
}

// ---- feet or metres
void Yard::setMetres (bool m)
{
    Units::choose (m); showUnits();
    proc.updateHostDisplay (juce::AudioProcessorListener::ChangeDetails().withParameterInfoChanged (true));
}
void Yard::showUnits()
{
    shownMetres = Units::metres(); units.repaint();
    perHose[0]->slider.updateText(); scene.repaint();
}

void Yard::pickHose (int h)
{
    hose_ = h;
    const juce::String s = h == 0 ? "A" : "B";
    for (auto* k : perHose) k->attach (k->getComponentID() + s);
    typeAttachment = std::make_unique<juce::ParameterAttachment> (*proc.apvts.getParameter ("type" + s), [this] (float v) { showType (juce::roundToInt (v)); });
    typeAttachment->sendInitialUpdate();
    tabA.setToggleState (h == 0, juce::dontSendNotification); tabB.setToggleState (h == 1, juce::dontSendNotification);
    scene.setSelected (h); showEnds(); repaint();
}
void Yard::showEnds()
{
    const bool own = ownEnds();
    const juce::String id = own && hose_ == 1 ? "B" : "", name = own ? (hose_ == 0 ? " A" : " B") : "";
    ends.setButtonText (own ? "SPLIT: ON" : "SPLIT A / B");
    pickers[0]->attach ("speaker" + id, "SPEAKER" + name);
    pickers[3]->attach ("fill" + id, own ? "HOSE" + name + " FILLED WITH" : juce::String ("FILLED WITH"));
    pickers[1]->attach ("mic" + id, own ? "MIC" + name : juce::String ("MICROPHONE"));
}
void Yard::chooseEnd (int h, bool speaker, juce::Rectangle<int> at)
{
    auto* q = proc.apvts.getParameter (juce::String (speaker ? "speaker" : "mic") + (h == 1 && ownEnds() ? "B" : ""));
    const auto names = q->getAllValueStrings();
    const int now = juce::roundToInt (q->convertFrom0to1 (q->getValue()));
    juce::PopupMenu m; m.setLookAndFeel (&getLookAndFeel());
    m.addSectionHeader (ownEnds() ? (h == 0 ? "Hose A" : "Hose B") : "Both hoses");
    for (int i = 0; i < names.size(); ++i) m.addItem (i + 1, names[i], true, i == now);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetScreenArea (scene.localAreaToGlobal (at)).withParentComponent (getTopLevelComponent()),
        [q] (int chosen) { if (chosen > 0) { q->beginChangeGesture(); q->setValueNotifyingHost (q->convertTo0to1 ((float) chosen - 1)); q->endChangeGesture(); } });
}
void Yard::showType (int t) { rack.chosen = t; rack.repaint(); }

void Yard::paint (juce::Graphics& g)
{
    g.fillAll (shed);
    g.setColour (ink.withAlpha (0.35f)); for (int x = 60; x < W; x += 60) g.fillRect (x, 424, 2, H - 424);
    g.setColour (ink); g.fillRect (0, 423, W, 3);
    g.setColour (mustard); g.setFont (font (13, true)); g.drawText ("HOSES", 427, 432, 90, 16, juce::Justification::centredLeft);
    g.setColour (cream); g.setFont (font (14)); g.drawFittedText (order, 230, 483, 380, 24, juce::Justification::centredLeft, 1);
    g.setColour (hose_ == 0 ? hedge.darker (0.25f) : clay.darker (0.55f)); g.fillRoundedRectangle (12, 506, 606, 200, 6);
    g.setColour (ink); g.drawRoundedRectangle (12, 506, 606, 200, 6, 2);
}
void Yard::resized()
{
    scene.setBounds (0, 0, W, 424);
    prev.setBounds (830, 14, 22, 28); presets.setBounds (855, 14, 146, 28); next.setBounds (1004, 14, 22, 28); save.setBounds (1029, 14, 45, 28);
    swap.setBounds (14, 249, 42, 42); clover.setBounds (1022, 262, 34, 44); drip.setBounds (862, 41, 24, 50); units.setBounds (79, 599, 31, 16); perHose[0]->roomBesideLabel = 35; asker.setBounds (0, 0, W, H);
    pickers[0]->setBounds (14, 432, 208, 44); pickers[1]->setBounds (230, 432, 190, 44); ends.setBounds (426, 450, 96, 26);
    pickers[2]->setBounds (540, 432, 180, 44); pickers[3]->setBounds (728, 432, 150, 44); pickers[4]->setBounds (886, 432, 180, 44);
    tabA.setBounds (22, 483, 96, 26); tabB.setBounds (122, 483, 96, 26);
    rack.setBounds (18, 514, 594, 80);
    for (int i = 0; i < 6; ++i) perHose[i]->setBounds (22 + i * 98, 598, 96, 104);
    for (int i = 0; i < 9; ++i) rest[i]->setBounds (628 + (i % 5) * 89, i < 5 ? 488 : 598, 87, 104);
    stomp.setBounds (628 + 4 * 89 + 4, 626, 78, 52);
}

GardenHoseEditor::GardenHoseEditor (GardenHoseProcessor& p) : AudioProcessorEditor (p), yard (p)
{
    setLookAndFeel (&laf);
    addAndMakeVisible (yard);
    setResizable (true, true);
    getConstrainer()->setFixedAspectRatio ((double) Yard::W / Yard::H);
    setResizeLimits (Yard::W * 7 / 10, Yard::H * 7 / 10, Yard::W * 2, Yard::H * 2);
    setSize (Yard::W, Yard::H);
}
