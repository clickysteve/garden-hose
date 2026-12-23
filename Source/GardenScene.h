// The picture, which is also a control: drag the hoses, the peg, the sun; stand on it with the boot.
#pragma once
#include "Look.h"
#include "PluginProcessor.h"

class GardenScene : public juce::Component, public juce::SettableTooltipClient, private juce::Timer
{
public:
    explicit GardenScene (GardenHoseProcessor&);
    std::function<void (int)> onHosePicked;
    std::function<void (int hose, bool speaker, juce::Rectangle<int> at)> onEndClicked;
    std::function<void (juce::Rectangle<int> at)> onBootMenu, onCloudClicked;
    double time() const { return clock; }
    float turned() const { return front[1]; }   // 0 with hose A in front, 1 with hose B, and between the two while they swap
    void setSelected (int h) { selected = h; repaint(); }
    void paint (juce::Graphics&) override;
    void resized() override { backdrop = {}; }
    void mouseMove (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    juce::String getTooltip() override;

    void tick (double seconds);     // moves the picture on; the timer calls it, and so does the snapshot tool
    static void drawCoil (juce::Graphics&, juce::Rectangle<float>, int type);
    static juce::String quip (const hose::Params&);

private:
    enum class Grab { none, length, peg, sun, boot, speaker, mic, hole, cloud };
    struct Run { std::vector<juce::Point<float>> pts; float size = 1; juce::Point<float> start, end; };
    void timerCallback() override { tick (1.0 / 40); }
    Run layOut (int hose) const;
    void drawHose (juce::Graphics&, int hose, const Run&) const;
    void drawSpeaker (juce::Graphics&, juce::Point<float>, float size, int which) const;
    void drawMic (juce::Graphics&, const Run&, float sock, int which) const;
    void drawPeg (juce::Graphics&, juce::Point<float>, float kink, float size) const;
    void drawBoot (juce::Graphics&, juce::Point<float> sole, float size) const;
    void drawSun (juce::Graphics&) const;
    void drawSign (juce::Graphics&) const;
    void drawBackdrop (juce::Graphics&) const;
    void drawWeather (juce::Graphics&) const;
    std::pair<size_t, float> nearest (int hose, juce::Point<float>) const;   // the closest point along a hose, and how far off it is
    void poke (int hose, float where); void patch (int hose, int hole);
    void letGo() { for (auto* p : held) p->endChangeGesture(); held.clear(); }
    juce::Point<float> pegAt (int hose) const;
    juce::Point<float> sunAt() const;
    juce::Rectangle<float> speakerAt (int hose) const, micAt (int hose) const;
    std::array<int, 2> frontFirst() const { return front[0] >= front[1] ? std::array<int, 2> { 0, 1 } : std::array<int, 2> { 1, 0 }; }
    bool showing (int hose) const { return hose == (now.flip ? 1 : 0) || now.plumbing != hose::Plumbing::oneHose; }
    std::pair<Grab, int> under (juce::Point<float>) const;
    juce::RangedAudioParameter& param (const char* base, int hose = -1) const;
    void set (juce::RangedAudioParameter&, float plain);

    GardenHoseProcessor& proc;
    hose::Params now;
    std::array<Run, 2> runs;
    std::array<float, 256> history {};
    std::array<float, 2> drawnTurns {}, front { 1, 0 };   // front: 1 is the near row, 0 the far one, sliding when swapped
    size_t head = 0;
    double clock = 0;
    float stomped = 0; bool down = false; uint32_t blocks = 0; int idle = 0;
    float dark = 0, grey = 0, flash = 0;   // night, clouds, lightning
    int hole = 0;
    int selected = 0;
    juce::Image backdrop; float backdropScale = 0;
    Grab grab = Grab::none; int grabHose = 0; float grabFrom = 0, grabFrom2 = 0;
    std::pair<Grab, int> hover { Grab::none, 0 };
    std::vector<juce::RangedAudioParameter*> held;
};
