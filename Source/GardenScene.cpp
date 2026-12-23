#include "GardenScene.h"
using namespace look;
using juce::Point;
using juce::Rectangle;
static const Rectangle<float> kBootHome { 985, 318, 80, 96 };

struct Paint { C body, stripe; float width; };
static Paint paintFor (int type)
{
    static const Paint p[] {
        { C (0xff3f9a4d), mustard, 11 },         { C (0xffdfeee6), C (0xff9fc4b4), 8 }, { C (0xfff7f4ea), C (0xffcfcabb), 17 },
        { C (0xff4aa3cf), C (0xff2f7ca6), 17 },  { C (0xff8c9197), C (0xff62676d), 15 }, { C (0xffe3a33a), C (0xffc4452c), 22 },
        { C (0xffb9e3ee), C (0xffffffff), 5 },   { C (0xffd07a45), C (0xfff3b98a), 9 },  { C (0xff6b5a52), C (0xff51433c), 27 } };
    return p[juce::jlimit (0, 8, type)];
}

// Things you can see going past inside the hose. A speed of 0 means nothing to see.
struct Bits { C colour; float speed, size; int gap; bool shiny; };
static Bits bitsFor (hose::Fill f)
{
    switch (f)
    {
        case hose::Fill::water:    return { water,          14, 0.60f, 9, true };
        case hose::Fill::steam:    return { C (0xeeffffff), 26, 0.45f, 7, false };
        case hose::Fill::lemonade: return { C (0xfff6ea7a), 20, 0.42f, 4, true };
        case hose::Fill::honey:    return { C (0xffe08a1e),  2, 0.75f, 5, true };
        case hose::Fill::jelly:    return { C (0xffe0457b),  4, 0.80f, 7, true };
        case hose::Fill::sand:     return { C (0xffe3c98d), 11, 0.30f, 3, false };
        case hose::Fill::ice:      return { C (0xffe9f8ff),  0.01f, 0.65f, 6, true };
        case hose::Fill::bees:     return { mustard,        12, 0.45f, 8, false };
        default:                   return { water, 0, 0, 1, false };
    }
}

GardenScene::GardenScene (GardenHoseProcessor& p) : proc (p)
{
    setTitle ("Garden");
    tick (0);
    startTimerHz (40);
}

juce::RangedAudioParameter& GardenScene::param (const char* base, int h) const
{
    return *proc.apvts.getParameter (juce::String (base) + (h < 0 ? "" : h == 0 ? "A" : "B"));
}
void GardenScene::set (juce::RangedAudioParameter& p, float plain)
{
    if (std::find (held.begin(), held.end(), &p) == held.end()) { p.beginChangeGesture(); held.push_back (&p); }
    p.setValueNotifyingHost (p.convertTo0to1 (plain));
}

void GardenScene::tick (double seconds)
{
    clock += seconds;
    now = proc.readParams (proc.lastBpm());
    const float before = history[head], loud = std::pow (juce::jlimit (0.0f, 1.0f, proc.engine.inLevel.load()), 0.6f);
    head = (head + 1) % history.size();
    history[head] = before + (loud - before) * 0.4f;
    // The boot goes up and down with the sound, unless the host has stopped sending any.
    const auto heard = proc.engine.blocks.load(); idle = heard == blocks ? idle + 1 : 0; blocks = heard;
    down = now.stomp || (now.bootBeats > 0 && idle < 12 && proc.engine.standing.load());
    const float ease = seconds > 0 ? 0.08f : 1.0f;
    dark += ((now.weather == 3 ? 1.0f : 0.0f) - dark) * ease; grey += ((now.weather == 2 ? 1.0f : now.weather == 1 ? 0.6f : 0.0f) - grey) * ease;
    flash = now.garden > 0 && idle < 12 ? proc.engine.flash.load() : 0.0f;
    stomped += (down ? 1.0f - stomped : -stomped) * (seconds > 0 ? 0.55f : 0.0f);
    for (int h = 0; h < 2; ++h)
    {
        const float place = (h == 0) != now.flip ? 1.0f : 0.0f;
        front[(size_t) h] = seconds > 0 && std::abs (place - front[(size_t) h]) > 0.002f ? front[(size_t) h] + (place - front[(size_t) h]) * 0.2f : place;
        // whole loops only, so the ends always lie flat; new ones roll in as the hose gets longer
        const float feet = juce::jmax (1.0f, now.hose[(size_t) h].metres * (float) hose::kFeetPerMetre);
        const float want = std::round (std::log (feet) / std::log (330.0f) * 9.5f);
        auto& turns = drawnTurns[(size_t) h];
        turns = seconds > 0 ? turns + (want - turns) * 0.25f : want;
        runs[(size_t) h] = layOut (h);
    }
    repaint();
}

GardenScene::Run GardenScene::layOut (int h) const
{
    const auto& hp = now.hose[(size_t) h];
    const auto& type = hose::typeOf (hp.type);
    const float feet = juce::jmax (1.0f, hp.metres * (float) hose::kFeetPerMetre), much = std::log (feet) / std::log (330.0f);   // goes past 1 for silly lengths
    Run r;
    const float near = front[(size_t) h];
    r.size = juce::jmap (near, 0.8f, 1.0f);
    const float base = juce::jmap (near, 248.0f, 372.0f);
    r.start = { juce::jmap (near, 172.0f, 160.0f), base };
    const float reach = juce::jmap (juce::jmin (1.0f, much / 0.5f), 170.0f, juce::jmap (near, 710.0f, 740.0f));
    r.end = { r.start.x + reach, base };

    // helium floats, heavy gas sags, wiggling wiggles
    const float t = (float) clock;
    const float lift = r.size * [&]
    {
        switch (hp.fill)
        {
            case hose::Fill::helium:      return -34 + 6 * std::sin (t * 1.3f + (float) h);
            case hose::Fill::heavyGas: case hose::Fill::sand: return 8.0f;
            case hose::Fill::honey:       return 5.0f;
            case hose::Fill::steam:       return -9 + 3 * std::sin (t * 2.0f + (float) h);
            case hose::Fill::laughingGas: return -7 * std::abs (std::sin (t * 6.5f + (float) h));
            case hose::Fill::jelly:       return 6 * std::sin (t * 11.0f + (float) h);
            case hose::Fill::bees:        return 2 * std::sin (t * 47.0f + (float) h);
            default:                      return 0.0f;
        }
    }();
    const float sway = now.wiggle * now.wiggle * 26.0f * r.size, speed = juce::MathConstants<float>::twoPi * now.wiggleHz;

    juce::Path path;
    path.startNewSubPath (r.start);
    if (type.rigid)
    {
        const int bends = juce::roundToInt (much * 11.0f);
        const float amp = 30.0f * r.size, step = reach / (float) (bends + 1);
        float y = base;
        for (int i = 1; i <= bends; ++i)
        {
            const float x = r.start.x + step * (float) i;
            path.lineTo (x, y);
            y = (i == bends) ? base : (i & 1 ? base - amp * 1.6f : base + amp * 0.35f);
            path.lineTo (x, y);
        }
        path.lineTo (r.end);
        path = path.createPathWithRoundedCorners (11 * r.size);
    }
    else
    {
        const float turns = drawnTurns[(size_t) h], rx = 54.0f * r.size, ry = 31.0f * r.size;
        for (int i = 1; i <= 420; ++i)
        {
            const float u = (float) i / 420, a = juce::MathConstants<float>::twoPi * turns * u;
            const float soon = juce::jmax (5.0f, turns * 2.2f), ends = juce::jmin (1.0f, soon * u, soon * (1 - u)), e = ends * ends * (3 - 2 * ends);
            path.lineTo (r.start.x + reach * u + rx * e * std::sin (a),
                         base - 26 * r.size * e + ry * e * std::cos (a) + lift * e + sway * e * std::sin (speed * t + 9 * u + (float) h * 1.6f));
        }
    }

    // evenly spaced points, so that "half way along" is half way along
    std::vector<Point<float>> raw;
    juce::PathFlatteningIterator it (path, {}, 0.3f);
    raw.push_back (r.start);
    while (it.next()) raw.push_back ({ it.x2, it.y2 });
    std::vector<float> dist { 0 };
    for (size_t i = 1; i < raw.size(); ++i) dist.push_back (dist.back() + raw[i].getDistanceFrom (raw[i - 1]));
    constexpr int n = 420;
    r.pts.reserve (n + 1);
    for (size_t i = 0, j = 1; i <= n; ++i)
    {
        const float want = dist.back() * (float) i / n;
        while (j + 1 < raw.size() && dist[j] < want) ++j;
        const float span = juce::jmax (1e-4f, dist[j] - dist[j - 1]);
        r.pts.push_back (raw[j - 1] + (raw[j] - raw[j - 1]) * juce::jlimit (0.0f, 1.0f, (want - dist[j - 1]) / span));
    }
    const float k = juce::jmax (hp.kink, stomped);
    for (size_t i = 0; i < r.pts.size(); ++i)
    {
        const float d = std::abs ((float) i / n - hp.kinkAt) / 0.014f;
        if (d < 1) r.pts[i].y += 9 * r.size * k * (1 - d);
    }
    return r;
}

void GardenScene::drawHose (juce::Graphics& g, int h, const Run& r) const
{
    const auto& hp = now.hose[(size_t) h];
    const auto& type = hose::typeOf (hp.type);
    const auto look_ = paintFor (hp.type);
    const float n = (float) r.pts.size() - 1, k = juce::jmax (hp.kink, stomped);
    const float wide = juce::jlimit (3.0f, 38.0f, look_.width * r.size * std::pow (hp.bore, 0.45f));
    const auto bits = bitsFor (hp.fill);
    const float travel = juce::jlimit (0.4f, 2.6f, (float) hose::delaySeconds (hp, now.tempC) * 7.0f) * 40.0f;

    const auto widthAt = [&] (size_t i)
    {
        const float u = (float) i / n, d = std::abs (u - hp.kinkAt) / 0.016f;
        const float ago = u * travel; const auto whole = (size_t) ago;
        const float l0 = history[(head + history.size() - whole) % history.size()], l1 = history[(head + history.size() - whole - 1) % history.size()];
        float level = l0 + (l1 - l0) * (ago - (float) whole);
        if (u > hp.kinkAt) level *= 1 - k; else if (k > 0) level *= 1 + k * 0.5f;
        float w = wide * (1 + (type.rigid ? 0.12f : 0.75f) * level);
        if (d < 1) w *= 1 - 0.75f * k * (1 - d);
        return w;
    };
    constexpr size_t step = 3;
    for (size_t i = 0; i + 1 < r.pts.size(); i += step)
    {
        juce::Path s;
        const size_t from = i > 0 ? i - 1 : 0, back = i > 1 ? i - 2 : 0, to = juce::jmin (r.pts.size() - 1, i + step);
        s.startNewSubPath (r.pts[from]);
        for (size_t j = from + 1; j <= to; ++j) s.lineTo (r.pts[j]);
        const float w = widthAt (i);
        g.setColour (ink); g.strokePath (s, juce::PathStrokeType (w + 4.5f, juce::PathStrokeType::curved));
        juce::Path f; f.startNewSubPath (r.pts[back]);
        for (size_t j = back + 1; j <= to; ++j) f.lineTo (r.pts[j]);
        const bool rib = type.ridged && ((i / step) & 1);
        g.setColour (rib ? look_.stripe : look_.body); g.strokePath (f, juce::PathStrokeType (w, juce::PathStrokeType::curved));
        if (! type.ridged)
        {
            g.setColour (look_.stripe);
            if (hp.type == 5) { for (float off : { -0.3f, 0.3f }) { auto e = f; e.applyTransform (juce::AffineTransform::translation (0, off * w)); g.strokePath (e, juce::PathStrokeType (w * 0.09f)); } }
            else g.strokePath (f, juce::PathStrokeType (juce::jmax (1.0f, w * 0.17f)));
        }
        if (bits.speed > 0 && (i / step + (size_t) (clock * bits.speed)) % (size_t) bits.gap == 0)
        {
            const float jig = hp.fill == hose::Fill::bees ? w * 0.22f * std::sin ((float) i * 1.7f + (float) clock * 21) : 0.0f, d = juce::jmax (4.0f, w * bits.size);
            const auto at = r.pts[i].translated (0, jig);
            if (hp.fill == hose::Fill::bees)
            {
                g.setColour (juce::Colours::white.withAlpha (0.85f)); g.fillEllipse (Rectangle<float> (d * 0.7f, d * 0.8f).withCentre (at.translated (0, -d * 0.55f)));
                g.setColour (ink); g.fillEllipse (Rectangle<float> (d * 1.5f, d * 1.1f).withCentre (at));
                g.setColour (bits.colour); g.fillRect (Rectangle<float> (d * 0.28f, d * 0.8f).withCentre (at.translated (-d * 0.22f, 0))); g.fillRect (Rectangle<float> (d * 0.28f, d * 0.8f).withCentre (at.translated (d * 0.25f, 0)));
            }
            else
            {
                g.setColour (bits.colour); g.fillEllipse (Rectangle<float> (d, d).withCentre (at));
                if (bits.shiny) { g.setColour (juce::Colours::white); g.fillEllipse (Rectangle<float> (d / 3, d / 3).withCentre (at.translated (-d / 6, -d / 6))); }
            }
        }
    }

    // what comes out of the holes
    for (int i = 0; i < hp.holes; ++i)
    {
        const float at = juce::jlimit (0.02f, 0.98f, hp.holeAt[(size_t) i]);
        const auto p = r.pts[(size_t) (at * n)];
        float level = history[(head + history.size() - (size_t) (at * travel)) % history.size()];
        if (at > hp.kinkAt) level *= 1 - k;
        const bool held_ = hover.first == Grab::hole && hover.second == h && hole == i;
        g.setColour (held_ ? mustard : ink); g.fillEllipse (Rectangle<float> (held_ ? 11 : 6, held_ ? 10 : 5).withCentre (p)); if (held_) { g.setColour (ink); g.fillEllipse (Rectangle<float> (6, 5).withCentre (p)); }
        for (int j = 0; j < 9; ++j)
        {
            const float u = (float) std::fmod (clock * 1.4 + j / 9.0 + i * 0.13, 1.0), way = ((j * 5 + i) % 9 - 4) / 4.0f;
            const float power = r.size * (0.6f + level * 1.1f);
            const Point<float> d { p.x + way * 34 * u * power, p.y - 105 * power * u * (1 - u * 0.75f) };
            g.setColour ((j & 1 ? (bits.speed > 0 ? bits.colour : water) : juce::Colours::white).withAlpha (1 - u * 0.8f));
            const float s = (4.0f + 2.5f * (1 - u)) * r.size;
            g.fillEllipse (Rectangle<float> (s, s * 1.3f).withCentre (d));
        }
    }
}

void GardenScene::drawSpeaker (juce::Graphics& g, Point<float> at, float z, int which) const
{
    juce::Graphics::ScopedSaveState save (g);
    g.addTransform (juce::AffineTransform::scale (z).translated (at));
    const auto shape = [&] (const juce::Path& p, C c) { g.setColour (c); g.fillPath (p); g.setColour (ink); g.strokePath (p, juce::PathStrokeType (2.2f, juce::PathStrokeType::curved)); };
    const auto box = [&] (float x, float y, float w, float h, C c, float round = 4) { juce::Path p; p.addRoundedRectangle (x, y, w, h, round); shape (p, c); };
    g.setColour (ink.withAlpha (0.2f)); g.fillEllipse (-135, 24, 130, 18);

    const auto dot = [&] (float x, float y, float d, C c) { juce::Path p; p.addEllipse (x - d / 2, y - d / 2, d, d); shape (p, c); };
    const auto grille = [&] (float x, float y, float w, float h, int n) { g.setColour (ink); for (int i = 0; i < n; ++i) g.fillRect (x, y + h * (float) i / (float) n, w, 2.6f); };
    const C grey { 0xff62676d }, dark { 0xff3b3a40 };
    switch (which)
    {
        case 0: box (-120, -4, 74, 8, grey); box (-62, -14, 24, 28, tape, 8); break;
        case 2: { juce::Path p; p.addQuadrilateral (-128, -11, -46, -28, -46, 28, -128, 11); shape (p, cream); box (-138, -14, 16, 28, red); box (-104, 9, 11, 26, ink); break; }
        case 3: box (-116, -28, 60, 62, C (0xff4a5548)); grille (-106, -16, 40, 40, 5); box (-108, -66, 5, 38, tape, 2); break;
        case 5: { juce::Path p; p.addRoundedRectangle (-132.0f, -20.0f, 92.0f, 16.0f, 8.0f); shape (p, red); box (-134, -20, 28, 36, red, 9); box (-68, -22, 28, 38, red, 9);
                  juce::Path c; c.startNewSubPath (-120, 16); for (int i = 0; i < 6; ++i) c.quadraticTo (-128.0f + 7 * (float) i, 34, -114.0f + 7 * (float) i, 28); g.setColour (ink); g.strokePath (c, juce::PathStrokeType (2)); break; }
        case 6: box (-128, -28, 80, 62, mustard, 9); grille (-120, -16, 34, 40, 6); dot (-64, -10, 18, cream); dot (-64, 15, 12, red); { g.setColour (ink); g.drawLine (-120, -28, -92, -66, 3); } break;
        case 7: { box (-128, 14, 68, 20, wood.withMultipliedBrightness (0.7f)); juce::Path p; p.startNewSubPath (-100, 14); p.quadraticTo (-104, -10, -122, -26); p.lineTo (-114, -62); p.quadraticTo (-74, -52, -46, -24); p.quadraticTo (-72, -10, -88, 14); p.closeSubPath(); shape (p, mustard); dot (-110, -42, 14, ink); break; }
        case 8: box (-130, -20, 84, 54, dark); box (-130, -72, 84, 52, dark); for (float y : { -46.0f, 8.0f }) for (float x : { -108.0f, -68.0f }) dot (x, y, 32, grey); g.setColour (mustard); g.fillRect (-124, -24, 72, 4); break;
        case 9: box (-134, -44, 88, 78, dark, 6); dot (-90, -5, 64, grey); dot (-90, -5, 26, ink); break;
        case 10: { juce::Path p; p.addQuadrilateral (-128, -38, -92, -30, -92, 34, -128, 26); shape (p, cream); juce::Path q; q.addQuadrilateral (-92, -30, -50, -38, -50, 26, -92, 34); shape (q, C (0xfff3a9b4)); dot (-71, -2, 17, mustard); g.setColour (red); g.fillRect (-117, -8, 6, 24); g.setColour (mustard); g.fillEllipse (-118, -19, 8, 10); break; }
        case 11: box (-118, -2, 62, 36, tape, 5); box (-110, -48, 46, 42, water, 7); dot (-98, -30, 11, mustard); dot (-76, -30, 11, mustard); grille (-100, -17, 26, 9, 2); g.setColour (ink); g.drawLine (-87, -48, -87, -60, 3); dot (-87, -62, 8, red); dot (-98, 16, 9, red); dot (-78, 16, 9, mustard); break;
        case 12: { juce::Path p; p.addCentredArc (-88, 0, 34, 46, 0, -1.6f, 1.6f, true); g.setColour (ink); g.strokePath (p, juce::PathStrokeType (10)); g.setColour (grey); g.strokePath (p, juce::PathStrokeType (5.5f)); box (-132, -8, 20, 38, red, 8); box (-64, -8, 20, 38, red, 8); break; }
        case 13: box (-118, -66, 70, 100, wood, 4); dot (-83, 0, 48, dark); dot (-83, 0, 18, grey); dot (-83, -44, 22, dark); break;
        default:
        {
            const bool big = which == 4; const float w = big ? 1.28f : 1.0f;
            box (-46 - 76 * w, 34 - 72 * w, 76 * w, 72 * w, big ? dark : clay);
            box (-46 - 66 * w, 34 - 54 * w, 56 * w, 46 * w, wood.withMultipliedBrightness (0.85f), 3);
            g.setColour (ink); for (int i = 0; i < 6; ++i) g.drawVerticalLine ((int) (-46 - 58 * w + 9 * w * (float) i), 34 - 50 * w, 34 - 12 * w);
            for (int i = 0; i < 3; ++i) { g.setColour (mustard); g.fillEllipse (-46 - 62 * w + 15 * (float) i, 34 - 66 * w, 7, 7); }
        }
    }
    juce::Path funnel; funnel.startNewSubPath (-46, -29); funnel.lineTo (-12, -8); funnel.lineTo (8, -8); funnel.lineTo (8, 8); funnel.lineTo (-12, 8); funnel.lineTo (-46, 29); funnel.closeSubPath();
    shape (funnel, red);
    box (-3, -12, 13, 24, tape, 2);
}

void GardenScene::drawMic (juce::Graphics& g, const Run& r, float sock, int which) const
{
    juce::Graphics::ScopedSaveState save (g);
    g.addTransform (juce::AffineTransform::scale (r.size).translated (r.end));
    const auto shape = [&] (const juce::Path& p, C c) { g.setColour (c); g.fillPath (p); g.setColour (ink); g.strokePath (p, juce::PathStrokeType (2.2f, juce::PathStrokeType::curved)); };
    const auto box = [&] (float x, float y, float w, float h, C c, float round = 4) { juce::Path p; p.addRoundedRectangle (x, y, w, h, round); shape (p, c); };
    g.setColour (ink.withAlpha (0.2f)); g.fillEllipse (-14, 24, 80, 13);
    box (32, -4, 7, 40, wood, 1);
    const auto dot = [&] (float x, float y, float d, C c) { juce::Path p; p.addEllipse (x - d / 2, y - d / 2, d, d); shape (p, c); };
    const auto lines = [&] (float x, float y, float w, float h, int n) { g.setColour (ink); for (int i = 0; i < n; ++i) g.fillRect (x, y + h * (float) i / (float) n, w, 1.7f); };
    const C dark { 0xff4b4f55 };
    switch (which)
    {
        case 0:  box (4, -9, 44, 18, C (0xffb9a779), 8); g.setColour (ink); for (int i = 0; i < 4; ++i) g.drawLine (12 + 5 * (float) i, -5, 12 + 5 * (float) i, 5, 1.5f); break;
        case 1:  box (4, -13, 20, 26, tape, 7); box (24, -8, 34, 16, dark); break;
        case 2:  box (2, -21, 32, 42, tape, 13); lines (6, -11, 24, 26, 4); box (34, -9, 22, 18, mustard); break;
        case 3:  box (0, -20, 11, 40, mustard, 3); break;
        case 5:  box (3, -30, 32, 46, tape, 14); lines (7, -22, 24, 32, 7); box (3, -9, 32, 6, red, 1); box (10, 16, 18, 12, dark); break;
        case 6:  { juce::Path p; p.addRoundedRectangle (2, -23, 50, 46, 20); shape (p, dark); dot (24, 0, 32, tape); lines (13, -8, 22, 18, 4); break; }
        case 7:  box (4, -40, 44, 70, water, 5); box (10, -33, 32, 11, cream, 2); for (int i = 0; i < 9; ++i) { g.setColour (cream); g.fillRect (13.0f + 10 * (float) (i % 3), -15.0f + 10 * (float) (i / 3), 6.0f, 6.0f); } break;
        case 8:  dot (12, 0, 30, tape); dot (12, 0, 18, cream); { juce::Path p; p.startNewSubPath (27, 0); p.quadraticTo (52, 2, 50, -26); p.startNewSubPath (50, -26); p.lineTo (40, -46); p.startNewSubPath (50, -26); p.lineTo (62, -46); g.setColour (ink); g.strokePath (p, juce::PathStrokeType (4)); } break;
        case 9:  box (4, -26, 58, 48, dark, 5); box (11, -20, 44, 24, cream, 3); dot (23, -8, 11, ink); dot (43, -8, 11, ink); for (int i = 0; i < 4; ++i) { g.setColour (i == 0 ? red : tape); g.fillRect (12.0f + 11 * (float) i, 9.0f, 8.0f, 8.0f); } break;
        case 10: box (6, -26, 40, 52, cream, 14); lines (15, -4, 22, 18, 4); dot (26, -14, 8, C (0xff7ed957)); g.setColour (ink); g.drawLine (40, -26, 40, -46, 4); break;
        case 11: { juce::Path p; p.startNewSubPath (2, 6); p.quadraticTo (4, -30, 34, -28); p.quadraticTo (60, -22, 62, 0); p.quadraticTo (40, 24, 2, 6); p.closeSubPath(); shape (p, C (0xfff3b7a0)); g.setColour (ink); for (int i = 0; i < 3; ++i) { juce::Path q; q.startNewSubPath (18.0f + 13 * (float) i, -26.0f + 3 * (float) i); q.quadraticTo (26.0f + 12 * (float) i, -8, 18.0f + 13 * (float) i, 12); g.strokePath (q, juce::PathStrokeType (1.8f)); } break; }
        case 12: box (6, -14, 44, 28, mustard, 14); g.setColour (ink); g.fillRect (22, -14, 4, 28); g.fillRect (32, -14, 4, 28); { juce::Path p; p.startNewSubPath (50, 0); p.quadraticTo (66, 0, 62, -24); g.strokePath (p, juce::PathStrokeType (3)); } break;
        case 13: box (4, -20, 60, 42, C (0xffd8cfb8), 4); box (10, -14, 26, 14, dark, 2); g.setColour (red); g.setFont (font (13, true)); g.drawText ("3", Rectangle<float> (42, -16, 16, 16), juce::Justification::centred); lines (11, 7, 46, 10, 3); break;
        default: box (2, -20, 42, 40, tape, 2); box (8, -20, 26, 40, red, 1); g.setColour (cream); g.setFont (font (11, true)); g.drawText ("BEANS", Rectangle<float> (4, -8, 38, 16), juce::Justification::centred); break;
    }
    if (sock > 0.02f)
    {
        const float s = 0.45f + 0.55f * sock;
        juce::Path p; p.startNewSubPath (-6, -12 * s); p.lineTo (-46 * s, -13 * s); p.quadraticTo (-54 * s, 6, -47 * s, 34 * s); p.quadraticTo (-36 * s, 46 * s, -25 * s, 34 * s);
        p.lineTo (-24 * s, 14 * s); p.lineTo (-6, 12 * s); p.closeSubPath();
        shape (p, cream);
        { juce::Graphics::ScopedSaveState clip (g); g.reduceClipRegion (p); g.setColour (red); for (int i = 0; i < 4; ++i) g.fillRect (-14.0f - 9.0f * (float) i * s, -20.0f, 4.0f * s, 34.0f * s); g.fillRect (-60.0f, 31.0f * s, 60.0f, 20.0f); }
        g.setColour (ink); g.strokePath (p, juce::PathStrokeType (2.2f));
    }
    box (-7, -13, 13, 26, tape, 2);
}

void GardenScene::drawPeg (juce::Graphics& g, Point<float> at, float kink, float z) const
{
    const float spread = 0.30f * (1 - juce::jmax (kink, stomped)) + 0.05f;
    for (float side : { -1.0f, 1.0f })
    {
        juce::Path p; p.addRoundedRectangle (side < 0 ? -7.0f : 0.0f, -40, 7, 46, 2);
        p.applyTransform (juce::AffineTransform::rotation (-side * spread, 0, -26).scaled (z).translated (at));
        g.setColour (kink > 0.005f ? mustard : wood); g.fillPath (p); g.setColour (ink); g.strokePath (p, juce::PathStrokeType (1.8f));
    }
    g.setColour (ink); g.drawEllipse (Rectangle<float> (9 * z, 6 * z).withCentre (at.translated (0, -26 * z)), 2);
}

void GardenScene::drawBoot (juce::Graphics& g, Point<float> sole, float z) const
{
    juce::Graphics::ScopedSaveState save (g);
    g.addTransform (juce::AffineTransform::scale (z).translated (sole));
    juce::Path p; p.startNewSubPath (-26, -84); p.lineTo (10, -84); p.lineTo (9, -34); p.quadraticTo (40, -32, 42, -9); p.lineTo (-25, -9); p.closeSubPath();
    p = p.createPathWithRoundedCorners (5);
    g.setColour (C (0xff2f7c4a)); g.fillPath (p); g.setColour (ink); g.strokePath (p, juce::PathStrokeType (2.5f));
    juce::Path s; s.addRoundedRectangle (-28, -11, 73, 11, 3); g.setColour (ink); g.fillPath (s);
    g.setColour (mustard); g.fillRect (-24.0f, -76.0f, 33.0f, 5.0f);
    g.setColour (juce::Colours::white.withAlpha (0.35f)); g.fillRoundedRectangle (-20, -64, 5, 40, 2.5f);
}

Point<float> GardenScene::sunAt() const { return { 905, juce::jmap (now.tempC, -10.0f, 50.0f, 146.0f, 84.0f) }; }

void GardenScene::drawSun (juce::Graphics& g) const
{
    const auto c = sunAt();
    if (dark > 0.5f)
    {   // the moon does the same job
        const auto disc = Rectangle<float> (56, 56).withCentre (c);
        g.setColour (cream); g.fillEllipse (disc); g.setColour (tape.withAlpha (0.6f));
        for (auto e : { Rectangle<float> (-19, -12, 10, 9), { 8, -20, 8, 7 }, { 10, 9, 11, 10 }, { -9, 14, 6, 5 } }) g.fillEllipse (e.translated (c.x, c.y));
        g.setColour (ink); g.drawEllipse (disc, 2.2f);
        g.drawLine (c.x - 11, c.y - 3, c.x - 5, c.y - 3, 2.2f); g.drawLine (c.x + 5, c.y - 3, c.x + 11, c.y - 3, 2.2f);
        juce::Path m; m.startNewSubPath (c.x - 5, c.y + 7); m.quadraticTo (c.x, c.y + 10, c.x + 5, c.y + 7); g.strokePath (m, juce::PathStrokeType (2.2f)); return;
    }
    const float heat = juce::jmap (now.tempC, -10.0f, 50.0f, 0.0f, 1.0f), r = 25 + 7 * heat;
    g.setColour (mustard.interpolatedWith (red, heat * heat * 0.75f));
    for (int i = 0; i < 12; ++i)
    {
        const float a = (float) i / 12 * juce::MathConstants<float>::twoPi + (float) clock * 0.05f;
        g.drawLine ({ c.getPointOnCircumference (r + 5, a), c.getPointOnCircumference (r + 7 + 13 * heat, a) }, 4);
    }
    const auto disc = Rectangle<float> (2 * r, 2 * r).withCentre (c);
    g.fillEllipse (disc); g.setColour (ink); g.drawEllipse (disc, 2.2f);
    if (now.tempC >= 30) { g.fillRoundedRectangle (c.x - 17, c.y - 9, 15, 10, 4); g.fillRoundedRectangle (c.x + 2, c.y - 9, 15, 10, 4); g.drawLine (c.x - 20, c.y - 7, c.x + 20, c.y - 7, 2.5f); }
    else { g.fillEllipse (c.x - 10, c.y - 7, 4.5f, 6); g.fillEllipse (c.x + 6, c.y - 7, 4.5f, 6); }
    juce::Path m; const float up = now.tempC < 5 ? -3.0f : 6.0f; m.startNewSubPath (c.x - 8, c.y + 8); m.quadraticTo (c.x, c.y + 8 + up, c.x + 8, c.y + 8); g.strokePath (m, juce::PathStrokeType (2.2f));
}

juce::String GardenScene::quip (const hose::Params& p)
{
    const auto& a = p.hose[p.flip ? 1 : 0];
    const auto& t = hose::typeOf (a.type);
    const float feet = a.metres * (float) hose::kFeetPerMetre;
    if (p.stomp) return "Oi. Get off it.";
    if (p.bootBeats > 0) return "Left, right, left, right.";
    if (p.again > 1.0f) return "Over 100%. It will now play itself.";
    if (a.metres / hose::soundSpeed (a.type, a.fill, p.tempC) > hose::kMaxSeconds) return "Ten seconds. That is all the hose the shed can hold.";
    if (a.hz > 0) return a.sock > 0.35f ? "In tune. Take the sock out and it will sing." : "In tune. Hit it with something.";
    if (feet > 5200) return "A mile of hose. Your water bill must be amazing.";
    if (feet > 500) return "Next door have started asking questions.";
    if (a.fill == hose::Fill::water)
        return juce::String (hose::soundSpeed (a.type, a.fill, p.tempC) < 343 ? "Soft walls: sound in this water does " : "Stiff walls: sound in this water does ")
             + juce::String (juce::roundToInt (hose::soundSpeed (a.type, a.fill, p.tempC))) + " m/s.";
    if (a.fill == hose::Fill::helium)   return "Helium: three times the speed, a third of the delay.";
    if (a.fill == hose::Fill::heavyGas) return "Sulphur hexafluoride. Do not breathe the echo.";
    if (p.garden > 0.3f && p.weather == 1) return "Lovely weather for ducks.";
    if (p.garden > 0.3f && p.weather == 2) return "Whose idea was it to stand out here with a copper pipe?";
    if (p.garden > 0.3f && p.weather == 3) return "Shh. You will wake the neighbours.";
    switch (a.fill)
    {
        case hose::Fill::steam:       return "Mind your ears. This one is hot.";
        case hose::Fill::laughingGas: return "The hose has got the giggles.";
        case hose::Fill::lemonade:    return "Full of bubbles, so sound crawls through it.";
        case hose::Fill::honey:       return "Give it a minute.";
        case hose::Fill::jelly:       return "Wibble.";
        case hose::Fill::sand:        return "Who left this at the beach?";
        case hose::Fill::ice:         return "Sound shoots through ice. Try a longer hose.";
        case hose::Fill::bees:        return "Do not take the sock out.";
        default: break;
    }
    if (p.tempC < 0) return "Frozen solid. Sounds a bit slower.";
    if (a.kink > 0.8f) return "There may be a kink in it.";
    if (a.holes > 4) return "More hole than hose.";
    if (p.tempC > 40) return "Hot air is faster air.";
    if (a.sock < 0.05f && t.reflect > 0.6) return "No sock. Every echo comes back to visit.";
    return t.blurb;
}

void GardenScene::drawSign (juce::Graphics& g) const
{
    const Rectangle<float> s { 484, 14, 338, 104 };
    g.setColour (ink); g.fillRect (s.getX() + 60, s.getBottom() - 2, 12.0f, 52.0f); g.fillRect (s.getRight() - 72, s.getBottom() - 2, 12.0f, 52.0f);
    g.setColour (wood); g.fillRect (s.getX() + 62, s.getBottom() - 2, 8.0f, 50.0f); g.fillRect (s.getRight() - 70, s.getBottom() - 2, 8.0f, 50.0f);
    g.setColour (cream); g.fillRoundedRectangle (s, 5); g.setColour (ink); g.drawRoundedRectangle (s, 5, 2.5f);
    for (int h = 0; h < 2; ++h)
    {
        const auto& hp = now.hose[(size_t) h];
        auto row = Rectangle<float> (s.getX() + 12, s.getY() + 7 + 32 * (float) h, s.getWidth() - 24, 30);
        const bool on = showing (h);
        g.setColour (on ? (h == 0 ? hedge : clay) : ink.withAlpha (0.3f)); g.fillEllipse (row.removeFromLeft (24).withSizeKeepingCentre (23, 23));
        g.setColour (cream); g.setFont (font (15, true)); g.drawText (h == 0 ? "A" : "B", row.withX (s.getX() + 12).withWidth (24), juce::Justification::centred);
        row.removeFromLeft (10);
        if (! on) { g.setColour (ink.withAlpha (0.65f)); g.setFont (font (16)); g.drawText ("Rolled up in the shed", row, juce::Justification::centredLeft); continue; }
        const double ms = hose::delaySeconds (hp, now.tempC) * 1000;
        g.setColour (ink); g.setFont (font (25, true)); g.drawText ((ms < 100 ? juce::String (ms, 1) : ms < 1000 ? juce::String (juce::roundToInt (ms)) : juce::String (ms / 1000, 2)) + (ms < 1000 ? " ms" : " s"), row.removeFromLeft (112), juce::Justification::centredLeft);
        g.setFont (font (16)); const float feet = hp.metres * (float) hose::kFeetPerMetre;
        const auto ft = (feet < 100 ? juce::String (feet, 1) : juce::String (juce::roundToInt (feet))) + " ft", m = juce::String (hp.metres, 1) + " m";
        g.drawText (hp.hz > 0 ? GardenHoseProcessor::noteName (hp.hz) + "  /  " + (Units::metres() ? m : ft) : Units::metres() ? m + "  /  " + ft : ft + "  /  " + m, row, juce::Justification::centredLeft);
    }
    g.setColour (red.darker (0.25f)); g.setFont (font (14)); g.drawFittedText (quip (now), Rectangle<float> (s.getX() + 12, s.getBottom() - 31, s.getWidth() - 24, 24).toNearestInt(), juce::Justification::centredLeft, 1);
}

void GardenScene::drawBackdrop (juce::Graphics& g) const
{
    const C night { 0xff1d2b4a }, storm { 0xff7f8f98 };
    g.fillAll (sky.interpolatedWith (storm, grey).interpolatedWith (night, dark).interpolatedWith (juce::Colours::white, flash * 0.5f));
    if (dark > 0.05f)
        for (int i = 0; i < 34; ++i)
        {
            g.setColour (cream.withAlpha (dark * (0.5f + 0.4f * std::sin ((float) clock * (1 + 0.1f * (float) i) + (float) i))));
            const float d = i % 5 == 0 ? 3.2f : 2.0f; g.fillEllipse ((float) std::fmod (i * 163.7 + 20, 1080.0), (float) std::fmod (i * 47.3 + 5, 125.0), d, d);
        }
    g.setColour ((hover.first == Grab::cloud ? juce::Colours::white : cream).interpolatedWith (C (0xff56636c), grey).interpolatedWith (C (0xff46587a), dark * 0.85f));
    for (auto r : { Rectangle<float> (180, 118, 110, 20), { 206, 108, 54, 24 }, { 330, 108, 100, 20 }, { 356, 96, 48, 26 }, { 975, 66, 90, 22 }, { 1000, 52, 44, 28 } }) g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
}
static const Rectangle<float> kClouds[] { { 178, 106, 114, 32 }, { 328, 94, 104, 34 }, { 973, 50, 94, 40 } };

void GardenScene::drawWeather (juce::Graphics& g) const
{
    const bool freezing = now.tempC < 2;
    const float wet = now.weather == 1 ? 1.0f : now.weather == 2 ? 1.7f : 0.0f, slant = now.weather == 2 ? 13.0f : 3.0f;
    if (freezing || wet > 0)
    {
        const int many = freezing ? 46 : (int) (70 * wet);
        for (int i = 0; i < many; ++i)
        {
            if (freezing)
            {
                g.setColour (juce::Colours::white);
                g.fillEllipse ((float) std::fmod (i * 137.5 + 12 * std::sin (clock + i), 1080.0), (float) std::fmod (i * 61.0 + clock * (18 + i % 7 * 4), 424.0), 5, 5);
                continue;
            }
            const double fall = std::fmod (i * 0.6180339 + clock * (1.25 + 0.06 * (i % 7)), 1.0);
            const float land = 190.0f + (float) std::fmod (i * 89.3, 228.0), x = (float) std::fmod (i * 137.5 + 37 * std::floor (i * 0.6180339 + clock * (1.25 + 0.06 * (i % 7))), 1080.0);
            if (fall < 0.86) { const float y = land * (float) (fall / 0.86); g.setColour (C (0xffdff1f8).withAlpha (0.75f)); g.drawLine (x - slant * (land - y) / 90, y - 13, x - slant * (land - y) / 90 + slant * 0.14f, y, 1.6f); }
            else { const float u = (float) ((fall - 0.86) / 0.14); g.setColour (C (0xffdff1f8).withAlpha (0.8f * (1 - u))); g.drawEllipse (Rectangle<float> (4 + 11 * u, 2 + 4 * u).withCentre ({ x, land }), 1.3f); }
        }
    }
    if (flash > 0.02f) { g.setColour (juce::Colours::white.withAlpha (flash * 0.16f)); g.fillRect (getLocalBounds()); }
}

static juce::Path hedgeShape()
{
    juce::Path bush; bush.startNewSubPath (0, 200); bush.lineTo (0, 158);
    for (int i = 0; i < 24; ++i) bush.quadraticTo (22.5f + 45 * (float) i, i % 3 == 0 ? 116.0f : 128.0f, 45.0f * (float) (i + 1), 158);
    bush.lineTo (1080, 200); bush.closeSubPath();
    return bush;
}
static void drawGround (juce::Graphics& g)
{
    const auto bush = hedgeShape();
    g.setColour (hedge); g.fillPath (bush); g.setColour (ink); g.strokePath (bush, juce::PathStrokeType (2.2f));
    for (int i = 0; i < 9; ++i)
    {
        juce::Path s; const float a = -260 + 178 * (float) i, b = 110 + 95 * (float) i;
        s.addQuadrilateral (b, 170, b + 47.5f, 170, a + 89, 424, a, 424);
        if (i == 0) { g.setColour (lawn); g.fillRect (0, 170, 1080, 254); }
        g.setColour (lawnDark); g.fillPath (s);
    }
    g.setColour (ink); g.fillRect (0.0f, 169.0f, 1080.0f, 2.2f);
    juce::Random r (4);
    for (int i = 0; i < 26; ++i)
    {
        const float x = r.nextFloat() * 1080, y = 186 + r.nextFloat() * 228, z = 0.6f + (y - 186) / 380;
        if (y > 335 && x > 960) continue;
        g.setColour (hedge); g.drawLine (x, y, x, y + 9 * z, 2);
        g.setColour (i % 3 ? cream : red); for (int j = 0; j < 5; ++j) g.fillEllipse (Rectangle<float> (4.6f * z, 4.6f * z).withCentre (Point<float> (x, y).getPointOnCircumference (3.6f * z, (float) j * 1.2566f)));
        g.setColour (mustard); g.fillEllipse (Rectangle<float> (4 * z, 4 * z).withCentre ({ x, y }));
    }
}

void GardenScene::paint (juce::Graphics& g)
{
    // The still parts are drawn once per size: sky below the sun, ground above it.
    const float scale = juce::jmax (1.0f, g.getInternalContext().getPhysicalPixelScaleFactor());
    if (backdrop.isNull() || std::abs (scale - backdropScale) > 0.01f)
    {
        backdropScale = scale;
        backdrop = juce::Image (juce::Image::ARGB, juce::roundToInt ((float) getWidth() * scale), juce::roundToInt ((float) getHeight() * scale), true);
        juce::Graphics b (backdrop); b.addTransform (juce::AffineTransform::scale (scale));
        drawGround (b); drawLogo (b, { 32, 30, 0, 44 });
        b.setColour (ink); b.setFont (font (14)); b.drawText ("Sound goes in. Sound comes out later.   v" GH_VERSION_LABEL, 26, 86, 400, 20, juce::Justification::centredLeft);
    }
    drawBackdrop (g); drawSun (g);
    if (grey > 0.02f)   // the sun is behind something
    {
        const auto c = sunAt(); g.setColour (C (0xff56636c).withAlpha (juce::jmin (1.0f, grey * 1.6f)));
        for (auto e : { Rectangle<float> (-52, 6, 104, 24), { -30, -7, 56, 28 } }) g.fillRoundedRectangle (e.translated (c.x + 6 * std::sin ((float) clock * 0.4f), c.y), e.getHeight() * 0.5f);
    }
    g.drawImageTransformed (backdrop, juce::AffineTransform::scale (1.0f / scale));
    if (dark + grey > 0.01f)   // the ground goes darker; the name of the thing does not
    {
        g.setColour (C (0xff16233f).withAlpha (0.52f * dark + 0.20f * grey)); g.fillRect (0, 170, 1080, 254);
        static const auto bush = hedgeShape();
        { juce::Graphics::ScopedSaveState keep (g); g.reduceClipRegion (0, 0, 1080, 170); g.fillPath (bush); }
        if (dark > 0.3f) { g.setColour (cream.withAlpha (dark)); g.setFont (font (14)); g.drawText ("Sound goes in. Sound comes out later.   v" GH_VERSION_LABEL, 26, 86, 400, 20, juce::Justification::centredLeft); }
    }
    drawSign (g);

    const auto near = frontFirst();
    for (int h : { near[1], near[0] })
    {
        if (! showing (h)) continue;
        const auto& r = runs[(size_t) h]; const auto& hp = now.hose[(size_t) h];
        if (h == near[1] && now.plumbing == hose::Plumbing::endToEnd)
        {   // the first microphone, plugged into the second speaker
            juce::Path w; const auto a = runs[(size_t) near[0]].end.translated (46, 0), b = r.start.translated (-112 * r.size, 10);
            w.startNewSubPath (a); w.cubicTo (a.translated (150, -70), { 700, 292 }, { 520, 298 }); w.cubicTo ({ 300, 304 }, { 20, 316 }, b);
            g.setColour (ink); g.strokePath (w, juce::PathStrokeType (3));
        }
        drawHose (g, h, r); drawSpeaker (g, r.start, r.size, hp.speaker); drawMic (g, r, hp.sock, hp.mic);
        if (stomped > 0.3f) drawBoot (g, r.pts[(size_t) (hp.kinkAt * (float) (r.pts.size() - 1))].translated (0, 3 - 60 * (1 - stomped)), r.size);
        else drawPeg (g, pegAt (h), hp.kink, r.size);
        g.setColour (h == 0 ? hedge : clay);
        const auto tag = Rectangle<float> (24, 24).withCentre ({ r.start.x - 136 * r.size, r.start.y - 40 * r.size });
        g.fillEllipse (tag); g.setColour (h == selected ? mustard : ink); g.drawEllipse (tag, h == selected ? 3.0f : 2.0f);
        g.setColour (cream); g.setFont (font (14, true)); g.drawText (h == 0 ? "A" : "B", tag, juce::Justification::centred);
    }
    drawWeather (g);
    if (stomped <= 0.3f) drawBoot (g, { kBootHome.getX() + 28, kBootHome.getBottom() - 14 }, hover.first == Grab::boot ? 0.95f : 0.88f);
}

Point<float> GardenScene::pegAt (int h) const
{
    const auto& r = runs[(size_t) h];
    return r.pts[(size_t) (now.hose[(size_t) h].kinkAt * (float) (r.pts.size() - 1))];
}

Rectangle<float> GardenScene::speakerAt (int h) const { const auto& r = runs[(size_t) h]; return { r.start.x - 140 * r.size, r.start.y - 62 * r.size, 134 * r.size, 100 * r.size }; }
Rectangle<float> GardenScene::micAt (int h) const { const auto& r = runs[(size_t) h]; return { r.end.x - 4, r.end.y - 38 * r.size, 70 * r.size, 76 * r.size }; }

std::pair<GardenScene::Grab, int> GardenScene::under (Point<float> p) const
{
    if (kBootHome.contains (p)) return { Grab::boot, 0 };
    if (p.getDistanceFrom (sunAt()) < 36 && p.y < 165) return { Grab::sun, 0 };
    for (const auto& c : kClouds) if (c.contains (p)) return { Grab::cloud, 0 };
    for (int h : frontFirst())
        if (showing (h)) for (int i = 0; i < now.hose[(size_t) h].holes; ++i)
            if (runs[(size_t) h].pts[(size_t) (juce::jlimit (0.02f, 0.98f, now.hose[(size_t) h].holeAt[(size_t) i]) * (float) (runs[(size_t) h].pts.size() - 1))].getDistanceFrom (p) < 14.5f) return { Grab::hole, h };
    for (int h : frontFirst())
        if (showing (h) && Rectangle<float> (30, 54).withCentre (pegAt (h).translated (0, -20)).contains (p)) return { Grab::peg, h };
    for (int h : frontFirst()) if (showing (h)) { if (micAt (h).contains (p)) return { Grab::mic, h }; if (speakerAt (h).contains (p)) return { Grab::speaker, h }; }
    for (int h : frontFirst())
        if (showing (h) && Rectangle<float> (110, 76).withCentre (runs[(size_t) h].end.translated (12, 4)).contains (p)) return { Grab::length, h };
    for (int h : frontFirst())
        if (showing (h)) for (const auto& q : runs[(size_t) h].pts) if (q.getDistanceFrom (p) < 14) return { Grab::length, h };
    return { Grab::none, 0 };
}

std::pair<size_t, float> GardenScene::nearest (int h, Point<float> p) const
{
    std::pair<size_t, float> best { 0, 1e9f };
    const auto& pts = runs[(size_t) h].pts;
    for (size_t i = 0; i < pts.size(); ++i) if (const float d = pts[i].getDistanceFrom (p); d < best.second) best = { i, d };
    return best;
}
static juce::String holeId (int i) { return "hole" + juce::String (i + 1); }
void GardenScene::poke (int h, float where)
{
    const int n = juce::roundToInt (proc.value (h == 0 ? "holesA" : "holesB"));
    if (n >= hose::kNumHoles) return;
    set (param (holeId (n).toRawUTF8(), h), where * 100); set (param ("holes", h), (float) n + 1); letGo();
}
void GardenScene::patch (int h, int i)
{   // the last hole moves into the gap, so the others stay where they are
    const int n = juce::roundToInt (proc.value (h == 0 ? "holesA" : "holesB"));
    if (i < 0 || i >= n) return;
    auto& last = param (holeId (n - 1).toRawUTF8(), h);
    if (i != n - 1) set (param (holeId (i).toRawUTF8(), h), last.convertFrom0to1 (last.getValue()));
    set (param ("holes", h), (float) n - 1); letGo();
}

juce::String GardenScene::getTooltip()
{
    switch (hover.first)
    {
        case Grab::boot:   return "Stand on it. Hold the mouse down to squash both hoses flat; let go to let them breathe. Right-click to have it stomp in time.";
        case Grab::hole:   return "A hole. Drag it along the hose. Double-click it, or drag it right off, to patch it.";
        case Grab::cloud:  return "Click for different weather. GARDEN sets how much of it you hear.";
        case Grab::sun:    return "Drag the sun. Sound is quicker in warm air, so the delay gets shorter.";
        case Grab::peg:    return "Clothes peg. Drag along the hose to move it, down to pinch harder, up to let go.";
        case Grab::speaker: return "Click for a different speaker.";
        case Grab::mic:    return "Click for a different microphone, or drag it to change the length.";
        case Grab::length: return "Drag right for more hose, left for less. Click to poke a hole in it.";
        case Grab::none:   break;
    }
    return {};
}
void GardenScene::mouseMove (const juce::MouseEvent& e)
{
    hover = under (e.position);
    if (hover.first == Grab::hole)   // the nearest one
    {
        float best = 1e9f; const auto& pts = runs[(size_t) hover.second].pts; const auto& of = now.hose[(size_t) hover.second];
        for (int i = 0; i < of.holes; ++i)
            if (const float d = pts[(size_t) (juce::jlimit (0.02f, 0.98f, of.holeAt[(size_t) i]) * (float) (pts.size() - 1))].getDistanceFrom (e.position); d < best) { best = d; hole = i; }
    }
    setMouseCursor (hover.first == Grab::none ? juce::MouseCursor::NormalCursor : hover.first == Grab::length ? juce::MouseCursor::LeftRightResizeCursor
                    : hover.first == Grab::boot || hover.first == Grab::cloud || hover.first == Grab::speaker || hover.first == Grab::mic ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::DraggingHandCursor);
}
void GardenScene::mouseDown (const juce::MouseEvent& e)
{
    mouseMove (e);
    std::tie (grab, grabHose) = hover;
    if (grab == Grab::boot && e.mods.isPopupMenu()) { grab = Grab::none; if (onBootMenu) onBootMenu (kBootHome.toNearestInt()); return; }
    if (grab != Grab::none && grab != Grab::boot && grab != Grab::sun && grab != Grab::cloud) { if (onHosePicked) onHosePicked (grabHose); }
    if (grab == Grab::boot)   set (param ("stomp"), 1);
    if (grab == Grab::sun)    grabFrom = now.tempC;
    if (grab == Grab::length || grab == Grab::mic) grabFrom = param ("length", grabHose).getValue();
    if (grab == Grab::peg)    { grabFrom = now.hose[(size_t) grabHose].kinkAt; grabFrom2 = now.hose[(size_t) grabHose].kink; }
}
void GardenScene::mouseDrag (const juce::MouseEvent& e)
{
    const auto d = e.getOffsetFromDragStart().toFloat();
    if (grab == Grab::sun) set (param ("sun"), juce::jlimit (-10.0f, 50.0f, grabFrom - d.y * 0.6f));
    if (grab == Grab::mic && e.mouseWasDraggedSinceMouseDown()) grab = Grab::length;
    if (grab == Grab::hole)
        if (const auto [i, off] = nearest (grabHose, e.position); off < 45)
            set (param (holeId (hole).toRawUTF8(), grabHose), juce::jlimit (2.0f, 98.0f, 100 * (float) i / (float) (runs[(size_t) grabHose].pts.size() - 1)));
    if (grab == Grab::length)
    {
        auto& p = param ("length", grabHose);
        set (p, p.convertFrom0to1 (juce::jlimit (0.0f, 1.0f, grabFrom + d.x / (e.mods.isShiftDown() ? 5000.0f : 900.0f))));
    }
    if (grab == Grab::peg)
    {
        const auto& r = runs[(size_t) grabHose];
        set (param ("kinkAt", grabHose), juce::jlimit (5.0f, 95.0f, 100 * (grabFrom + d.x / juce::jmax (100.0f, r.end.x - r.start.x))));
        set (param ("kink", grabHose), juce::jlimit (0.0f, 100.0f, 100 * (grabFrom2 + d.y / 110)));
    }
}
void GardenScene::mouseUp (const juce::MouseEvent& e)
{
    const auto clicked = grab;
    const bool still = e.getOffsetFromDragStart().toFloat().getDistanceFromOrigin() < 4;
    if (grab == Grab::boot) set (param ("stomp"), 0);
    letGo(); grab = Grab::none;
    if (clicked == Grab::length && still && ! e.mods.isPopupMenu())
        if (const auto [i, off] = nearest (grabHose, e.position); off < 14)
            poke (grabHose, juce::jlimit (0.03f, 0.97f, (float) i / (float) (runs[(size_t) grabHose].pts.size() - 1)));
    if (clicked == Grab::hole && nearest (grabHose, e.position).second >= 45) patch (grabHose, hole);
    if (clicked == Grab::cloud && onCloudClicked)
        for (const auto& c : kClouds) if (c.contains (e.position)) onCloudClicked (c.toNearestInt());
    if (onEndClicked && (clicked == Grab::speaker || clicked == Grab::mic) && (still || clicked == Grab::speaker))
        onEndClicked (grabHose, clicked == Grab::speaker, (clicked == Grab::speaker ? speakerAt (grabHose) : micAt (grabHose)).toNearestInt());
}
void GardenScene::mouseDoubleClick (const juce::MouseEvent& e)
{
    now = proc.readParams (proc.lastBpm());   // the first of the two clicks may just have poked a hole
    mouseMove (e);
    const auto [what, h] = hover;
    const auto home = [&] (juce::RangedAudioParameter& p) { set (p, p.convertFrom0to1 (p.getDefaultValue())); };
    if (what == Grab::hole) patch (h, hole);
    if (what == Grab::sun) home (param ("sun"));
    if (what == Grab::peg) { home (param ("kink", h)); home (param ("kinkAt", h)); }
    letGo();
}

void GardenScene::drawCoil (juce::Graphics& g, Rectangle<float> a, int type)
{
    const auto p = paintFor (type);
    const float w = juce::jlimit (3.5f, 12.0f, p.width * 0.52f);
    const auto c = a.getCentre();
    if (hose::typeOf (type).rigid)
    {
        juce::Path s; const float x = a.getX() + 5, y = c.y - 15;
        s.startNewSubPath (x, y); s.lineTo (c.x, y); s.lineTo (c.x, y + 30); s.lineTo (a.getRight() - 5, y + 30);
        s = s.createPathWithRoundedCorners (8);
        g.setColour (ink); g.strokePath (s, juce::PathStrokeType (w + 4)); g.setColour (p.body); g.strokePath (s, juce::PathStrokeType (w)); g.setColour (p.stripe); g.strokePath (s, juce::PathStrokeType (w * 0.2f));
        return;
    }
    juce::Path tail; tail.startNewSubPath (c.x + 19, c.y + 2); tail.quadraticTo (c.x + 21, c.y + 22, c.x + 31, c.y + 21);
    g.setColour (ink); g.strokePath (tail, juce::PathStrokeType (w + 4)); g.setColour (p.body); g.strokePath (tail, juce::PathStrokeType (w));
    for (float r : { 20.0f, 20.0f - w - 1.5f })
    {
        if (r < 6) continue;
        const auto e = Rectangle<float> (2 * r, 2 * r).withCentre (c);
        g.setColour (ink); g.drawEllipse (e, w + 4); g.setColour (p.body); g.drawEllipse (e, w);
        juce::Path q; q.addEllipse (e); g.setColour (p.stripe);
        if (hose::typeOf (type).ridged) { const float dash[] { 2.5f, 3.0f }; juce::PathStrokeType (w).createDashedStroke (q, q, dash, 2); g.fillPath (q); }
        else g.strokePath (q, juce::PathStrokeType (juce::jmax (1.0f, w * 0.2f)));
    }
}
