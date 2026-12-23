#pragma once
#include "GardenScene.h"

struct Knob : juce::Component
{
    Knob (GardenHoseProcessor&, const juce::String& id, const juce::String& label, const juce::String& tip);
    void attach (const juce::String& id);
    void resized() override;
    void paint (juce::Graphics&) override;
    juce::Slider slider { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow };
    int roomBesideLabel = 0;   // for something small that belongs with the label
private:
    GardenHoseProcessor& proc; juce::String label;
    std::unique_ptr<juce::SliderParameterAttachment> attachment;
};

// Nine hoses hanging on hooks.
struct Rack : juce::Component, juce::SettableTooltipClient
{
    std::function<void (int)> onPick; int chosen = 0, over = -1;
    Rack() { setTitle ("Hose type"); setWantsKeyboardFocus (true); }
    void paint (juce::Graphics&) override;
    void mouseMove (const juce::MouseEvent& e) override { over = at (e.x); repaint(); }
    void mouseExit (const juce::MouseEvent&) override { over = -1; repaint(); }
    void mouseDown (const juce::MouseEvent& e) override { if (onPick) onPick (at (e.x)); }
    bool keyPressed (const juce::KeyPress&) override;
    void focusGained (FocusChangeType) override { repaint(); }
    void focusLost (FocusChangeType) override { repaint(); }
    juce::String getTooltip() override { return over < 0 ? juce::String() : juce::String (hose::typeOf (over).name) + ". " + hose::typeOf (over).blurb; }
private:
    int at (int x) const { return juce::jlimit (0, 8, x * 9 / juce::jmax (1, getWidth())); }
};

struct Picker : juce::Component
{
    Picker (GardenHoseProcessor&, const juce::String& id, const juce::String& label, const juce::String& tip);
    void resized() override { box.setBounds (0, 18, getWidth(), getHeight() - 18); }
    void paint (juce::Graphics&) override;
    void attach (const juce::String& id, const juce::String& label);
    juce::ComboBox box;
private:
    GardenHoseProcessor& proc; juce::String label; std::unique_ptr<juce::ComboBoxParameterAttachment> attachment;
};

struct PresetBox : juce::ComboBox
{
    std::function<void()> beforeOpening;
    std::function<void (int)> onPick;   // unlike onChange, also when it is the one already showing
    void showPopup() override
    {
        if (beforeOpening) beforeOpening();
        auto menu = *getRootMenu();
        for (juce::PopupMenu::MenuItemIterator it (menu, true); it.next();) if (it.getItem().itemID != 0) it.getItem().isTicked = it.getItem().itemID == getSelectedId();
        menu.setLookAndFeel (&getLookAndFeel());
        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withMinimumWidth (getWidth()).withItemThatMustBeVisible (getSelectedId()),
            [safe = juce::Component::SafePointer<PresetBox> (this)] (int id) { if (safe != nullptr) { safe->hidePopup(); if (id > 0 && safe->onPick) safe->onPick (id); } });
    }
};

// A question, asked inside the plugin's own window: hosts do not always cope with a second one.
struct Asker : juce::Component
{
    Asker();
    using Done = std::function<void (const juce::String&)>;
    void ask (const juce::String& title, const juce::String& button, Done);                       // yes or no
    void askName (const juce::String& title, const juce::String& start, Done,                     // a name
                  std::function<std::pair<juce::String, juce::String> (const juce::String&)> look); // what to say about it, and the button's words (none: not allowed)
    void tell (const juce::String& title);
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent& e) override { if (! card().contains (e.getPosition())) close(); }
    bool keyPressed (const juce::KeyPress&) override;
    void close() { setVisible (false); }
    juce::TextEditor field; juce::TextButton yes, no { "CANCEL" };
private:
    juce::Rectangle<int> card() const { return getLocalBounds().withSizeKeepingCentre (400, 178); }
    void open (const juce::String& title, Done); void looked();
    juce::String title_, note; Done done; std::function<std::pair<juce::String, juce::String> (const juce::String&)> look_;
};

// "ft/m", beside the length knob, with the one in use lit.
struct UnitSwitch : juce::Button
{
    UnitSwitch() : juce::Button ("Feet or metres") {}
    void paintButton (juce::Graphics&, bool over, bool down) override;
};

// Two arrows in the grass between the hoses. They go round as the hoses change places.
struct SwapArrows : juce::Button
{
    explicit SwapArrows (GardenScene& s) : juce::Button ("Swap the hoses"), scene (s) {}
    void paintButton (juce::Graphics&, bool over, bool down) override;
    bool hitTest (int x, int y) override { return juce::Point<int> (x, y).getDistanceFrom (getLocalBounds().getCentre()) <= getWidth() / 2; }
    GardenScene& scene;
};

// The preset has sprung a leak: it is not quite what the name says. Click, and it is put back.
struct Drip : juce::Button
{
    explicit Drip (GardenScene& s) : juce::Button ("Put the preset back"), scene (s) { setVisible (false); }
    void show (bool changed);      // called now and then
    void fall() { fellAt = scene.time(); }
    void paintButton (juce::Graphics&, bool over, bool down) override;
    bool falling() const { return fellAt >= 0; }
private:
    GardenScene& scene; double since = 0, fellAt = -1;
};

// Four leaves. Pick it for a hose nobody has thought of.
struct Clover : juce::Button
{
    explicit Clover (GardenScene& s) : juce::Button ("Lucky clover"), scene (s) {}
    void paintButton (juce::Graphics&, bool over, bool down) override;
    void mouseUp (const juce::MouseEvent& e) override { if (e.mods.isPopupMenu()) { setState (buttonNormal); if (onBack && contains (e.getPosition())) onBack(); } else juce::Button::mouseUp (e); }
    void spin() { spunAt = scene.time(); }
    std::function<void()> onBack;
private:
    GardenScene& scene; double spunAt = -10;
};

// Holds a right-click back for a menu.
struct BootButton : juce::TextButton
{
    std::function<void()> onMenu;
    void mouseDown (const juce::MouseEvent& e) override { if (e.mods.isPopupMenu()) { if (onMenu) onMenu(); } else juce::TextButton::mouseDown (e); }
    void mouseUp (const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu()) juce::TextButton::mouseUp (e); }
};

class Yard : public juce::Component, private juce::Timer
{
public:
    static constexpr int W = 1080, H = 716;
    explicit Yard (GardenHoseProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override;
    void pickHose (int);
    void askToSave(); void askToDelete();
    void swapHoses();
    void setMetres (bool);
    GardenScene scene;
    Asker asker;
    PresetBox presets;
    juce::TextButton ends;
    juce::String order;   // what goes where, in words
    Drip drip { scene }; Clover clover { scene };
    void checkPreset();
private:
    void timerCallback() override;
    void listPresets(); void showPreset(); void choosePreset (int id); void turnPreset (int by);
    juce::String presetKey() const { return proc.savedPresetName() + "/" + proc.apvts.state.getProperty ("preset", 0).toString(); }
    void showOrder(); void showUnits();
    void showType (int type);
    void showEnds();
    void chooseEnd (int hose, bool speaker, juce::Rectangle<int> at);
    // Straight from the parameter. proc.value() is still the old one while a parameter is telling us it has changed.
    float live (const char* id) const { auto* q = proc.apvts.getParameter (id); return q->convertFrom0to1 (q->getValue()); }
    bool ownEnds() const { return live ("ownEnds") > 0.5f; }
    GardenHoseProcessor& proc;
    int hose_ = 0;
    Rack rack;
    juce::TextButton tabA { "HOSE A" }, tabB { "HOSE B" }, prev { "<" }, next { ">" };
    juce::TextButton save { "SAVE" };
    BootButton stomp;
    void showBoot(); void choose (const char* id, juce::Rectangle<int> at, const juce::String& title, std::function<void (int)> after = nullptr);
    juce::Random dice;
    UnitSwitch units; SwapArrows swap { scene };
    juce::StringArray mine; juce::String shown; bool shownMetres = false;
    juce::OwnedArray<Knob> perHose, rest;
    juce::OwnedArray<Picker> pickers;
    std::unique_ptr<juce::ParameterAttachment> typeAttachment, stompAttachment, endsAttachment, flipAttachment, plumbingAttachment, bootAttachment;
};

class GardenHoseEditor : public juce::AudioProcessorEditor
{
public:
    explicit GardenHoseEditor (GardenHoseProcessor&);
    ~GardenHoseEditor() override { setLookAndFeel (nullptr); }
    void resized() override { yard.setTransform (juce::AffineTransform::scale ((float) getWidth() / Yard::W)); yard.setBounds (0, 0, Yard::W, Yard::H); }
    void paint (juce::Graphics& g) override { g.fillAll (look::shed); }
    look::Look laf;
    Yard yard;
private:
    juce::TooltipWindow tips { this, 600 };
};
