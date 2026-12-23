#pragma once
#include <JuceHeader.h>
#include "HoseEngine.h"
#include "Presets.h"

// Where things are kept on disk. The tests point these somewhere else.
struct Places
{
    static juce::File& presets();   // one file per saved preset
    static juce::File& units();     // "ft" or "m"
};

// Feet or metres, for every Garden Hose at once. Only how lengths are shown and typed: settings are always kept in feet.
struct Units
{
    static bool metres() { return flag().load(); }
    static void choose (bool useMetres);
    static void recall();
    static juce::String show (float feet);
    static float read (const juce::String&);
private:
    static std::atomic<bool>& flag() { static std::atomic<bool> f { false }; return f; }
};

class GardenHoseProcessor : public juce::AudioProcessor
{
public:
    GardenHoseProcessor();

    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    void reset() override { engine.reset(); }
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 30.0; }

    // Presets live in the plugin's own menu: hosts that restore a "program" on load would
    // otherwise overwrite the saved settings.
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    float value (const char* id) const { return apvts.getRawParameterValue (id)->load (std::memory_order_relaxed); }
    hose::Params readParams (double bpm) const;
    double lastBpm() const { return bpmSeen.load(); }
    void loadPreset (int index);

    // Presets you have saved, by name.
    static constexpr const char* kPresetEnding = ".gardenhose";
    static juce::String tidyName (const juce::String&);
    static juce::File presetFile (const juce::String& name) { return Places::presets().getChildFile (name + kPresetEnding); }
    static juce::StringArray savedPresets();
    bool savePreset (const juce::String& name);
    bool loadSavedPreset (const juce::String& name);
    bool presetChanged();        // since it was loaded or saved
    void reloadPreset();         // back to how it was
    void luck (juce::Random&, int tries = 6);   // new hoses, new everything, except how loud, how wet, the timing and the weather
    void remember(); bool goBack();   // one step at a time

    juce::String savedPresetName() const { return apvts.state.getProperty ("savedPreset").toString(); }   // empty when it is a built-in one

    juce::AudioProcessorValueTreeState apvts;
    hose::Engine engine;

    static const juce::StringArray& syncNames();
    static double syncBeats (int index);   // 0 by hand, or for a note
    static constexpr int kFirstNote = 12, kNotes = 60;
    static double noteHz (int index);      // 0 unless it is a note
    static juce::String noteName (double hz);
    static const juce::StringArray& bootNames();
    static std::pair<double, double> bootBeats (int index);   // how often, and how late
    static const juce::StringArray& weatherNames();

private:
    using Targets = std::vector<std::pair<juce::RangedAudioParameter*, float>>;
    Targets targetsFor (const std::function<bool (const juce::String&, float&)>&) const;
    std::function<bool (const juce::String&, float&)> builtIn (int index) const, saved (const juce::String& name) const;
    void go (const Targets&);
    double audition();   // how loud it is with the settings as they are, in dB
    struct Moment { std::vector<float> values; juce::var preset, savedPreset; };
    std::vector<Moment> moments;
    Targets targets; juce::String targetKey { "none yet" };
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    std::atomic<double> bpmSeen { 120.0 };
    std::vector<float> spare;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GardenHoseProcessor)
};
