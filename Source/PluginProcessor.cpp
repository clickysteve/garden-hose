#include "PluginProcessor.h"
#include "PluginEditor.h"

static juce::File library()
{
    const auto f = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory);   // ~/Library on a Mac
   #if JUCE_MAC
    return f;
   #else
    return f.getChildFile ("AMFAS");
   #endif
}
juce::File& Places::presets() { static juce::File f = library().getChildFile ("Audio/Presets/AMFAS/Garden Hose"); return f; }
juce::File& Places::units()   { static juce::File f = library().getChildFile ("Application Support/AMFAS/Garden Hose/units.txt"); return f; }

void Units::recall() { flag() = Places::units().loadFileAsString().trim() == "m"; }
void Units::choose (bool m)
{
    flag() = m;
    Places::units().getParentDirectory().createDirectory();
    Places::units().replaceWithText (m ? "m" : "ft");
}
juce::String Units::show (float feet)
{
    const float v = metres() ? feet / (float) hose::kFeetPerMetre : feet;
    return (v < 20 ? juce::String (v, 1) : juce::String (juce::roundToInt (v))) + (metres() ? " m" : " ft");
}
float Units::read (const juce::String& s)
{
    const float v = s.getFloatValue();
    if (s.containsIgnoreCase ("mi")) return v * 5280.0f;
    const bool feet = s.containsIgnoreCase ("f") || s.containsChar ('\'');
    return s.containsIgnoreCase ("m") || (metres() && ! feet) ? v * (float) hose::kFeetPerMetre : v;
}

const juce::StringArray& GardenHoseProcessor::syncNames()
{
    static const juce::StringArray n = [] { juce::StringArray a { "By hand", "1/64", "1/32", "1/16 triplet", "1/16", "1/8 triplet", "1/8", "1/8 dotted", "1/4", "1/4 dotted", "1/2", "1 bar (4/4)" };
        for (int i = 0; i < kNotes; ++i) a.add (noteName (noteHz (kFirstNote + i)));
        return a; }();
    return n;
}

double GardenHoseProcessor::syncBeats (int i)
{
    static constexpr double b[] { 0, 1.0 / 16, 1.0 / 8, 1.0 / 6, 1.0 / 4, 1.0 / 3, 1.0 / 2, 3.0 / 4, 1.0, 1.5, 2.0, 4.0 };
    return i >= kFirstNote ? 0 : b[juce::jlimit (0, 11, i)];
}
double GardenHoseProcessor::noteHz (int i) { return i < kFirstNote ? 0 : 440.0 * std::pow (2.0, (24 + i - kFirstNote - 69) / 12.0); }
juce::String GardenHoseProcessor::noteName (double hz)
{
    static const char* names[] { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    const int m = juce::roundToInt (69 + 12 * std::log2 (hz / 440.0));
    return juce::String (names[(m % 12 + 12) % 12]) + juce::String (m / 12 - 1);
}
const juce::StringArray& GardenHoseProcessor::bootNames()
{
    static const juce::StringArray n { "Only when pressed", "1/2", "1/4", "1/8", "1/8 triplet", "1/16", "1/4, off the beat", "1/8, off the beat" };
    return n;
}
std::pair<double, double> GardenHoseProcessor::bootBeats (int i)
{
    static constexpr std::pair<double, double> b[] { { 0, 0 }, { 2, 0 }, { 1, 0 }, { 0.5, 0 }, { 1.0 / 3, 0 }, { 0.25, 0 }, { 1, 0.5 }, { 0.5, 0.25 } };
    return b[juce::jlimit (0, 7, i)];
}
const juce::StringArray& GardenHoseProcessor::weatherNames()
{
    static const juce::StringArray n { "Fine day", "Rain", "Storm", "Still night" };
    return n;
}

juce::AudioProcessorValueTreeState::ParameterLayout GardenHoseProcessor::layout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout out;

    const auto number = [&] (const String& id, const String& name, NormalisableRange<float> range, float def,
                             std::function<String (float)> text, std::function<float (const String&)> parse = nullptr)
    {
        if (! parse) parse = [] (const String& s) { return s.getFloatValue(); };
        out.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, range, def,
            AudioParameterFloatAttributes().withStringFromValueFunction ([text] (float v, int) { return text (v); })
                                           .withValueFromStringFunction (parse)));
    };
    const auto percent = [&] (const String& id, const String& name, float def, float most = 100.0f)
    { number (id, name, { 0.0f, most, 0.1f }, def, [] (float v) { return String (roundToInt (v)) + "%"; }); };
    const auto choice = [&] (const String& id, const String& name, const StringArray& items, int def)
    { out.add (std::make_unique<AudioParameterChoice> (ParameterID { id, 1 }, name, items, def)); };

    StringArray types, spk, mics, fills;
    for (const auto& t : hose::fillings())    fills.add (t.name);
    for (const auto& t : hose::hoseTypes())   types.add (t.name);
    for (const auto& t : hose::speakers())    spk.add (t.name);
    for (const auto& t : hose::microphones()) mics.add (t.name);

    // Even steps in how long it sounds, rather than in feet.
    NormalisableRange<float> feet (1.0f, 5280.0f,
        [] (float a, float b, float x) { return a * std::pow (b / a, x); },
        [] (float a, float b, float v) { return std::log (v / a) / std::log (b / a); });
    NormalisableRange<float> bore (0.25f, 4.0f,
        [] (float a, float b, float x) { return a * std::pow (b / a, x); },
        [] (float a, float b, float v) { return std::log (v / a) / std::log (b / a); });

    for (const String h : { "A", "B" })
    {
        const String n = "Hose " + h + " ";
        const bool a = h == "A";
        choice  ("type" + h, n + "Type", types, 0);
        // Massy's demo used 25 ft. The second hose keeps the original's 16:14 proportion.
        number  ("length" + h, n + "Length", feet, a ? 25.0f : 28.6f, [] (float v) { return Units::show (v); }, [] (const String& s) { return Units::read (s); });
        number  ("bore" + h, n + "Fatness", bore, 1.0f, [] (float v) { return "x" + String (v, 2); },
                 [] (const String& s) { return s.trimCharactersAtStart ("xX ").getFloatValue(); });
        percent ("sock" + h, n + "Sock", 50);
        percent ("kink" + h, n + "Kink", 0);
        number  ("kinkAt" + h, n + "Kink Position", { 5.0f, 95.0f, 0.1f }, 50, [] (float v) { return String (roundToInt (v)) + "%"; });
        out.add (std::make_unique<AudioParameterInt> (ParameterID { "holes" + h, 1 }, n + "Holes", 0, hose::kNumHoles, 0));
    }

    choice ("plumbing", "Plumbing", { "One hose", "Side by side", "End to end", "Middle and sides", "Both at once" }, 1);
    choice ("fill", "Filled With", fills, 0);
    choice ("speaker", "Speaker", spk, 1);
    choice ("mic", "Microphone", mics, 0);
    // Off: both hoses share the speaker and microphone above. On: those are hose A's, and these are B's.
    out.add (std::make_unique<AudioParameterBool> (ParameterID { "ownEnds", 1 }, "Separate Ends", false));
    choice ("speakerB", "Speaker B", spk, 1);
    choice ("micB", "Microphone B", mics, 0);
    choice ("sync", "Cut To", syncNames(), 0);
    number ("sun", "Sun", { -10.0f, 50.0f, 0.1f }, 20.0f, [] (float v) { return String (v, 1) + " C"; });
    number ("drive", "Tap", { 0.0f, 30.0f, 0.1f }, 0.0f, [] (float v) { return "+" + String (v, 1) + " dB"; });
    percent ("again", "Round Again", 0, 110);
    percent ("wiggle", "Wiggle", 0);
    number ("wiggleRate", "Wiggle Speed", NormalisableRange<float> (0.05f, 8.0f, 0.01f, 0.4f), 0.6f, [] (float v) { return String (v, 2) + " Hz"; });
    percent ("tidy", "Tidy Up", 35);
    percent ("garden", "Garden", 0);
    percent ("width", "Width", 100, 150);
    percent ("mix", "Mix", 50);
    number ("level", "Level", { -24.0f, 12.0f, 0.1f }, 0.0f, [] (float v) { return String (v, 1) + " dB"; });
    out.add (std::make_unique<AudioParameterBool> (ParameterID { "stomp", 1 }, "Stand On It", false));
    out.add (std::make_unique<AudioParameterBool> (ParameterID { "flip", 2 }, "Hose B First", false));
    // From here on, added in 0.5.
    out.add (std::make_unique<AudioParameterChoice> (ParameterID { "fillB", 3 }, "Hose B Filled With", fills, 0));
    out.add (std::make_unique<AudioParameterChoice> (ParameterID { "boot", 3 }, "Stomp In Time", bootNames(), 0));
    out.add (std::make_unique<AudioParameterChoice> (ParameterID { "weather", 3 }, "Weather", weatherNames(), 0));
    for (const String h : { "A", "B" })
        for (int i = 0; i < hose::kNumHoles; ++i)
            out.add (std::make_unique<AudioParameterFloat> (ParameterID { "hole" + String (i + 1) + h, 3 }, "Hose " + h + " Hole " + String (i + 1) + " Place",
                NormalisableRange<float> (2.0f, 98.0f, 0.1f), 100 * hose::kHoleAt[(size_t) i],
                AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v)) + "%"; })));
    return out;
}

GardenHoseProcessor::GardenHoseProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "GardenHose", layout())
{
    Units::recall();
}

bool GardenHoseProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto in = l.getMainInputChannelSet(), out = l.getMainOutputChannelSet();
    const auto mono = juce::AudioChannelSet::mono(), stereo = juce::AudioChannelSet::stereo();
    return (in == mono || in == stereo) && (out == stereo || (out == mono && in == mono));
}

void GardenHoseProcessor::prepareToPlay (double sampleRate, int blockSize)
{
    engine.prepare (sampleRate);
    spare.assign ((size_t) juce::jmax (1, blockSize), 0.0f);
}

hose::Params GardenHoseProcessor::readParams (double bpm) const
{
    hose::Params p;
    const auto pick = [this] (const char* id) { return juce::roundToInt (value (id)); };
    static constexpr const char* ids[2][7] {
        { "typeA", "lengthA", "boreA", "sockA", "kinkA", "kinkAtA", "holesA" },
        { "typeB", "lengthB", "boreB", "sockB", "kinkB", "kinkAtB", "holesB" } };
    for (size_t i = 0; i < 2; ++i)
    {
        auto& h = p.hose[i];
        h.type = pick (ids[i][0]);
        h.metres = value (ids[i][1]) / (float) hose::kFeetPerMetre;
        h.bore = value (ids[i][2]);
        h.sock = value (ids[i][3]) * 0.01f;
        h.kink = value (ids[i][4]) * 0.01f;
        h.kinkAt = value (ids[i][5]) * 0.01f;
        h.holes = pick (ids[i][6]);
        static constexpr const char* places[2][hose::kNumHoles] {
            { "hole1A", "hole2A", "hole3A", "hole4A", "hole5A", "hole6A", "hole7A", "hole8A" },
            { "hole1B", "hole2B", "hole3B", "hole4B", "hole5B", "hole6B", "hole7B", "hole8B" } };
        for (size_t j = 0; j < hose::kNumHoles; ++j) h.holeAt[j] = value (places[i][j]) * 0.01f;
    }
    p.plumbing = (hose::Plumbing) pick ("plumbing");
    const bool own = value ("ownEnds") > 0.5f;
    p.hose[0].speaker = pick ("speaker"); p.hose[1].speaker = pick (own ? "speakerB" : "speaker");
    p.hose[0].mic = pick ("mic");         p.hose[1].mic = pick (own ? "micB" : "mic");
    p.hose[0].fill = (hose::Fill) pick ("fill"); p.hose[1].fill = (hose::Fill) pick (own ? "fillB" : "fill");
    p.weather = pick ("weather"); p.bpm = juce::jlimit (20.0, 400.0, bpm); std::tie (p.bootBeats, p.bootLate) = bootBeats (pick ("boot"));
    p.tempC = value ("sun"); p.driveDb = value ("drive"); p.again = value ("again") * 0.01f;
    p.wiggle = value ("wiggle") * 0.01f; p.wiggleHz = value ("wiggleRate"); p.tidy = value ("tidy") * 0.01f;
    p.garden = value ("garden") * 0.01f; p.width = value ("width") * 0.01f; p.mix = value ("mix") * 0.01f;
    p.levelDb = value ("level"); p.stomp = value ("stomp") > 0.5f; p.flip = value ("flip") > 0.5f;

    // Cutting to tempo: hose A becomes exactly as long as the note needs, and hose B keeps the
    // proportion the two lengths were set to.
    if (const double beats = syncBeats (pick ("sync")); beats > 0)
    {
        const double seconds = juce::jmin (hose::kMaxSeconds, beats * 60.0 / juce::jlimit (20.0, 400.0, bpm));
        const double ratio = p.hose[1].metres / p.hose[0].metres;
        p.hose[0].metres = (float) (seconds * hose::soundSpeed (p.hose[0].type, p.hose[0].fill, p.tempC));
        p.hose[1].metres = (float) (juce::jmin (hose::kMaxSeconds, seconds * ratio) * hose::soundSpeed (p.hose[1].type, p.hose[1].fill, p.tempC));
    }
    // Cutting to a note: hose A rings at it. Hose B is moved to the nearest unison, fourth, fifth or octave of it, so the two always agree.
    if (const double hz = noteHz (pick ("sync")); hz > 0)
    {
        const double apart = 12 * std::log2 (p.hose[1].metres / p.hose[0].metres);
        double best = 0;
        for (int octave = -5; octave <= 5; ++octave) for (int step : { 0, 5, 7 }) if (std::abs (octave * 12 + step - apart) < std::abs (best - apart)) best = octave * 12 + step;
        double other = hz * std::pow (2.0, -best / 12);
        while (other < 20) other *= 2;
        while (other > 2000) other *= 0.5;
        for (size_t i_ = 0; i_ < 2; ++i_)
        {
            auto& h = p.hose[i_];
            h.hz = (float) (i_ == 0 ? hz : other);
            h.metres = (float) (hose::soundSpeed (h.type, h.fill, p.tempC) / (2.0 * h.hz));   // there and back is one cycle
        }
    }
    return p;
}

void GardenHoseProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    const juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples(), ins = getTotalNumInputChannels(), outs = getTotalNumOutputChannels();
    if (n == 0 || outs == 0) return;

    double beat = -1;
    if (auto* head = getPlayHead())
        if (const auto pos = head->getPosition())
        {
            if (const auto bpm = pos->getBpm(); bpm && *bpm > 0) bpmSeen.store (*bpm);
            if (const auto at = pos->getPpqPosition(); at && pos->getIsPlaying()) beat = juce::jmax (0.0, *at);
        }

    auto p = readParams (bpmSeen.load());
    p.beat = beat;
    auto* l = buffer.getWritePointer (0);
    if (outs > 1)
    {
        auto* r = buffer.getWritePointer (1);
        engine.process (l, ins > 1 ? r : l, l, r, n, p);
        return;
    }
    for (int at = 0; at < n;)   // mono out
    {
        const int some = juce::jmin (n - at, (int) spare.size());
        engine.process (l + at, l + at, l + at, spare.data(), some, p);
        if (p.beat >= 0) p.beat += some * p.bpm / 60.0 / getSampleRate();
        for (int i = 0; i < some; ++i) l[at + i] = 0.5f * (l[at + i] + spare[(size_t) i]);
        at += some;
    }
}

GardenHoseProcessor::Targets GardenHoseProcessor::targetsFor (const std::function<bool (const juce::String&, float&)>& find) const
{
    Targets out;
    for (auto* q : getParameters())
        if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (q))
        {
            float plain = r->convertFrom0to1 (r->getDefaultValue());
            // What hose B has at its ends and inside follows A unless the preset says otherwise, ready for when they are split.
            if (! find (r->paramID, plain) && (r->paramID == "speakerB" || r->paramID == "micB" || r->paramID == "fillB")) find (r->paramID.dropLastCharacters (1), plain);
            out.push_back ({ r, r->convertTo0to1 (r->getNormalisableRange().getRange().clipValue (plain)) });
        }
    return out;
}
void GardenHoseProcessor::go (const Targets& to)
{
    for (auto [q, v] : to)
        if (std::abs (q->getValue() - v) > 1e-6f) { q->beginChangeGesture(); q->setValueNotifyingHost (v); q->endChangeGesture(); }
}

std::function<bool (const juce::String&, float&)> GardenHoseProcessor::builtIn (int index) const
{
    if (! juce::isPositiveAndBelow (index, (int) factoryPresets().size())) return nullptr;
    return [index] (const juce::String& id, float& plain)
    {
        for (const auto& [name, v] : factoryPresets()[(size_t) index].values) if (id == name) { plain = v; return true; }
        return false;
    };
}
std::function<bool (const juce::String&, float&)> GardenHoseProcessor::saved (const juce::String& name) const
{
    const std::shared_ptr<juce::XmlElement> xml (juce::parseXML (presetFile (name)).release());
    if (xml == nullptr || ! xml->hasTagName ("GardenHosePreset")) return nullptr;
    return [xml] (const juce::String& id, float& plain)
    {
        constexpr auto none = std::numeric_limits<double>::quiet_NaN();
        const auto* e = xml->getChildByAttribute ("id", id);
        const double v = e == nullptr ? none : e->getDoubleAttribute ("value", none);
        if (! std::isfinite (v)) return false;
        plain = (float) v; return true;
    };
}

void GardenHoseProcessor::loadPreset (int index)
{
    const auto find = builtIn (index);
    if (! find) return;
    go (targetsFor (find));
    apvts.state.setProperty ("preset", index, nullptr);
    apvts.state.removeProperty ("savedPreset", nullptr);
    targetKey = "none yet";
}

bool GardenHoseProcessor::presetChanged()
{
    const auto name = savedPresetName();
    const int index = apvts.state.getProperty ("preset", 0);
    if (const auto key = name + "/" + juce::String (index); key != targetKey)
    {
        const auto find = name.isNotEmpty() ? saved (name) : builtIn (index);
        targets = find ? targetsFor (find) : Targets();   // a preset that is gone has nothing to go back to
        targetKey = key;
    }
    for (auto [q, v] : targets) if (q->paramID != "stomp" && std::abs (q->getValue() - v) > 1e-4f) return true;
    return false;
}
void GardenHoseProcessor::reloadPreset()
{
    remember();
    if (const auto name = savedPresetName(); name.isNotEmpty()) loadSavedPreset (name);
    else loadPreset (apvts.state.getProperty ("preset", 0));
}

void GardenHoseProcessor::remember()
{
    Moment m { {}, apvts.state.getProperty ("preset"), apvts.state.getProperty ("savedPreset") };
    for (auto* q : getParameters()) m.values.push_back (q->getValue());
    if (! moments.empty() && moments.back().values == m.values) return;
    moments.push_back (std::move (m));
    if (moments.size() > 30) moments.erase (moments.begin());
}
bool GardenHoseProcessor::goBack()
{
    if (moments.empty()) return false;
    const auto m = moments.back(); moments.pop_back();
    Targets to; for (int i = 0; i < getParameters().size(); ++i) if (auto* q = dynamic_cast<juce::RangedAudioParameter*> (getParameters()[i])) if (q->paramID != "stomp") to.push_back ({ q, m.values[(size_t) i] });
    go (to);
    for (auto [id, v] : { std::pair { "preset", m.preset }, { "savedPreset", m.savedPreset } }) { if (v.isVoid()) apvts.state.removeProperty (id, nullptr); else apvts.state.setProperty (id, v, nullptr); }
    return true;
}

double GardenHoseProcessor::audition()
{
    auto p = readParams (lastBpm()); p.mix = 1; p.levelDb = 0; p.garden = 0; p.bootBeats = 0; p.stomp = false;
    const double wait = hose::delaySeconds (p.hose[0], p.tempC) + hose::delaySeconds (p.hose[1], p.tempC);
    const int n = 512, skip = (int) ((wait * 1.2 + 0.3) * 32000 / n), listen = 24;
    auto e = std::make_unique<hose::Engine>(); e->prepare (32000);
    std::array<float, 512> in, l, r; hose::Noise noise; double sum = 0;
    for (int b = 0; b < skip + listen; ++b)
    {
        for (auto& x : in) x = 0.25f * noise.next();
        e->process (in.data(), in.data(), l.data(), r.data(), n, p);
        if (b >= skip) { double a = 0, c = 0; for (size_t i = 0; i < in.size(); ++i) { a += l[i] * l[i]; c += r[i] * r[i]; } sum += juce::jmax (a, c) / n; }
    }
    return 10 * std::log10 (sum / listen + 1e-12);
}
void GardenHoseProcessor::luck (juce::Random& r, int tries)
{
    if (tries == 6) remember();
    Targets to;
    const auto put = [&] (const juce::String& id, float plain) { auto* q = apvts.getParameter (id); to.push_back ({ q, q->convertTo0to1 (q->getNormalisableRange().getRange().clipValue (plain)) }); };
    const auto chance = [&] (float x) { return r.nextFloat() < x; };
    const auto between = [&] (float a, float b) { return a + (b - a) * r.nextFloat(); };
    const auto any = [&] (int n) { return (float) r.nextInt (n); };
    const float feet = std::exp (between (std::log (3.0f), std::log (chance (0.15f) ? 1500.0f : 260.0f)));
    for (const juce::String h : { "A", "B" })
    {
        put ("type" + h, any (9));
        put ("length" + h, h == "A" ? feet : feet * std::pow (2.0f, between (-1.0f, 1.0f)));
        put ("bore" + h, chance (0.6f) ? 1.0f : std::pow (2.0f, between (-1.2f, 1.6f)));
        put ("sock" + h, chance (0.3f) ? 0.0f : between (5, 90));
        put ("kink" + h, chance (0.25f) ? between (15, 70) : 0.0f);
        put ("kinkAt" + h, between (12, 88));
        put ("holes" + h, chance (0.3f) ? 1 + any (5) : 0.0f);
        for (int i = 1; i <= hose::kNumHoles; ++i) put ("hole" + juce::String (i) + h, between (6, 94));
    }
    const bool own = chance (0.5f);
    put ("ownEnds", own ? 1.0f : 0.0f);
    for (const char* id : { "speaker", "mic", "fill" })
        for (const juce::String b : { "", "B" })
            put (id + b, juce::String (id) == "fill" ? (chance (0.55f) ? 0.0f : any ((int) hose::fillings().size())) : any (hose::speakerCount()));
    put ("plumbing", 1 + any (4)); put ("flip", any (2));
    put ("drive", chance (0.3f) ? between (3, 18) : 0.0f);
    put ("again", chance (0.45f) ? between (15, 80) : 0.0f);
    put ("wiggle", chance (0.35f) ? between (8, 45) : 0.0f); put ("wiggleRate", std::exp (between (-1.6f, 1.2f)));
    put ("tidy", between (0, 80));
    go (to);
    // A hose you cannot hear is not lucky.
    if (tries > 1 && audition() < -31) luck (r, tries - 1);
}

juce::String GardenHoseProcessor::tidyName (const juce::String& name)
{
    return juce::File::createLegalFileName (name.trim()).trimCharactersAtStart (". ").substring (0, 60).trim();
}

juce::StringArray GardenHoseProcessor::savedPresets()
{
    juce::StringArray names;
    for (const auto& f : Places::presets().findChildFiles (juce::File::findFiles, false, juce::String ("*") + kPresetEnding))
        names.add (f.getFileName().dropLastCharacters ((int) std::strlen (kPresetEnding)));
    names.sortNatural();
    return names;
}

bool GardenHoseProcessor::savePreset (const juce::String& wanted)
{
    const auto name = tidyName (wanted);
    if (name.isEmpty()) return false;
    juce::XmlElement xml ("GardenHosePreset");
    xml.setAttribute ("version", 1);
    for (auto* q : getParameters())
        if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (q))
            if (r->paramID != "stomp")   // nobody wants a preset with a foot on it
            {
                auto* e = xml.createNewChildElement ("set");
                e->setAttribute ("id", r->paramID); e->setAttribute ("value", (double) r->convertFrom0to1 (r->getValue()));
            }
    if (! Places::presets().createDirectory() || ! xml.writeTo (presetFile (name))) return false;
    apvts.state.setProperty ("savedPreset", name, nullptr);
    targetKey = "none yet";
    return true;
}

bool GardenHoseProcessor::loadSavedPreset (const juce::String& name)
{
    const auto find = saved (name);
    if (! find) return false;
    go (targetsFor (find));
    apvts.state.setProperty ("savedPreset", name, nullptr);
    targetKey = "none yet";
    return true;
}

void GardenHoseProcessor::getStateInformation (juce::MemoryBlock& out)
{
    if (const auto xml = apvts.copyState().createXml()) copyXmlToBinary (*xml, out);
}

void GardenHoseProcessor::setStateInformation (const void* data, int size)
{
    if (const auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
        {
            const bool old = xml->getChildByAttribute ("id", "fillB") == nullptr;
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
            // Before 0.5 both hoses always held the same thing.
            if (old) apvts.getParameter ("fillB")->setValueNotifyingHost (apvts.getParameter ("fill")->getValue());
        }
}

juce::AudioProcessorEditor* GardenHoseProcessor::createEditor() { return new GardenHoseEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new GardenHoseProcessor(); }
