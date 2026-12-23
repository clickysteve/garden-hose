// HoseEngine.h - sound going down a hose. Plain C++, no JUCE, so it can be tested on its own.
//
// Each hose is a two-way waveguide: sound travels from the speaker to the microphone, and whatever
// the ends (or a kink) reflect travels back. Speed, wall losses and the frequency where a tube stops
// carrying plain waves all come from the tube's size and what it is filled with. See docs/RESEARCH.md
// for the sources, and for the places where this cheats on purpose.
#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <vector>

namespace hose
{
constexpr double kPi = 3.14159265358979323846;
constexpr double kFeetPerMetre = 3.280839895;
constexpr int    kNumHoles = 8;
constexpr double kMaxSeconds = 10.0;   // a mile of air is 4.7 s; heavier fillings hit this

// Holes keep their places, so adding one never moves the others.
constexpr std::array<float, kNumHoles> kHoleAt { 0.50f, 0.25f, 0.75f, 0.37f, 0.62f, 0.13f, 0.88f, 0.44f };

struct HoseType
{
    const char* name;
    const char* blurb;
    double boreMm;      // inside diameter
    double wallLoss;    // 1 = smooth and rigid; soft or rough walls soak up more
    double reflect;     // how much a bare end sends back
    int    dispersion;  // ridges and thin walls smear highs away from lows: a chirp
    double chirpHz;     // where the smearing happens
    double stiffnessGPa, diameterOverWall; // sets the speed of sound when full of water
    bool   rigid, ridged;
    // What the material itself adds. Exaggerated, so that you can hear which hose it is.
    double hp, lp;
    struct Mode { double hz, db, q; } mode[3];
    double roomFrom, roomSize, roomBounce; // highs above roomFrom x the cross-mode frequency rattle about
};

inline const std::array<HoseType, 9>& hoseTypes()
{
    static const std::array<HoseType, 9> t {{
        { "Garden Hose",   "Green, vinyl, 5/8 inch. Honky and warm.",          16.0, 1.40, 0.55,  0, 3200, 0.010,  5.3, false, false,
          170,  4200, { { 720, 14, 1.6 }, { 1500,  6, 2 }, { 3000, -9, 1.2 } }, 1.0, 1.0, 0.50 },
        { "Lab Tubing",    "Smooth polyethylene. Closest to the 1971 box.",    10.0, 0.90, 0.15,  0, 3200, 0.300,  8.0, false, false,
           50, 16000, { { 300,  0, 1.0 }, { 1000,  0, 1 }, { 3000,  0, 1.0 } }, 1.0, 1.0, 0.40 },
        { "PVC Pipe",      "Rigid and hollow. Blow across the top.",           40.0, 0.90, 0.92,  0, 3200, 3.000, 17.0, true,  false,
           110,  8500, { { 230, 17, 3.5 }, {  690, 15, 4 }, { 1150, 13, 5.0 } }, 0.6, 1.3, 0.62 },
        { "Pool Hose",     "Fat, blue and ridged. Boingy.",                    38.0, 1.70, 0.70, 36, 2600, 0.050, 25.0, false, true,
          100,  4600, { { 400, 12, 2.0 }, { 1100, -16, 0.9 }, { 2700, 14, 2.5 } }, 0.5, 1.4, 0.60 },
        { "Vacuum Hose",   "Ridged all the way down. Pew pew.",                32.0, 1.60, 0.75, 88, 1700, 0.050, 40.0, false, true,
          240,  3800, { { 350, -8, 1.0 }, { 1150, 13, 2 }, { 2300, 11, 3.0 } }, 1.0, 1.0, 0.50 },
        { "Fire Hose",     "Huge, but made of canvas. Next door's party.",     64.0, 5.00, 0.35,  0, 3200, 0.500, 30.0, false, false,
           30,  1300, { { 115, 10, 1.4 }, {  260,  4, 1.5 }, { 900, -5, 1.0 } }, 0.3, 1.2, 0.60 },
        { "Aquarium Tube", "4 mm across. A wasp reading the news.",             4.0, 1.00, 0.30,  0, 3200, 0.010,  4.0, false, false,
          650,  3000, { { 1350, 12, 3.0 }, { 2300,  6, 4 }, { 400, -8, 1.0 } }, 1.0, 1.0, 0.40 },
        { "Copper Pipe",   "Ask a plumber first. It rings like a bell.",       15.0, 0.60, 0.97,  0, 3200, 117.0, 15.0, true,  false,
          320, 17000, { { 2150, 13, 14 }, { 3870, 15, 18 }, { 6900, 15, 20 } }, 1.0, 1.0, 0.50 },
        { "Drainpipe",     "A small cathedral for leaves.",                   110.0, 0.90, 0.88, 12, 1500, 3.000, 35.0, true,  false,
           35,  3000, { { 88, 14, 1.8 }, {  185, 10, 2 }, { 1000, -10, 0.8 } }, 0.14, 2.6, 0.72 },
    }};
    return t;
}

enum class Fill { air, helium, heavyGas, water, steam, laughingGas, lemonade, honey, jelly, sand, ice, bees };

// What is in the hose. The speeds of the first four are real; the rest range from roughly right to a joke.
struct Filling
{
    const char* name;
    double gas, fixed, liquid, stiffGPa;    // m/s: one of a gas at 0 C, a speed nothing changes, or a liquid that pushes the walls out
    double viscosity, thermal;              // for the loss at the walls
    double hp = 0, lp = 0, hz = 0, db = 0, q = 1;   // its own tone; hp of 0 means none
    double hiss = 0, fizz = 0, grit = 0;    // noise, bubbles and crunch, all following the sound
    double buzzHz = 0, buzz = 0;            // flutter in loudness
    double wobbleHz = 0, wobbleMs = 0;      // flutter in pitch
    double slosh = 0, trim = 1;
};

// New ones go at the end: saved sessions remember these by position.
inline const std::array<Filling, 12>& fillings()
{
    static const std::array<Filling, 12> f {{
        { "Air",            331.3,    0,    0, 0,   1.5e-5, 1.47 },
        { "Helium",         972.0,    0,    0, 0,   1.2e-4, 1.82 },
        { "Heavy Gas",      129.0,    0,    0, 0,   2.5e-6, 1.10 },   // sulphur hexafluoride
        { "Water",              0,    0, 1480, 2.2, 1.0e-6, 1.00, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 1.0 },
        { "Steam",              0,  473,    0, 0,   2.1e-5, 1.45, 450, 14000, 5200, 8, 1.0, 0.7 },
        { "Laughing Gas",   263.0,    0,    0, 0,   8.0e-6, 1.30, 160, 8000, 1000, 8, 1.5, 0, 0, 0, 6.5, 0.7, 6.5, 0.5, 0, 1.4 },
        { "Fizzy Lemonade",     0,  110,    0, 0,   1.0e-6, 1.00, 260, 11000, 3400, 10, 1.2, 0.1, 0.8, 0, 0, 0, 0, 0, 0.4 },
        { "Honey",              0,    0, 2000, 5.6, 2.0e-6, 1.00, 40, 750, 210, 8, 1.0, 0, 0, 0, 0, 0, 0.35, 2.0 },
        { "Jelly",              0,   60,    0, 0,   1.0e-6, 1.00, 60, 2600, 430, 12, 1.6, 0, 0, 0, 0, 0, 3.4, 2.0 },
        { "Sand",               0,  160,    0, 0,   1.0e-6, 1.00, 170, 4200, 1900, 9, 1.2, 0, 0, 0.9, 0, 0, 0, 0, 0, 0.9 },
        { "Ice",                0, 3800,    0, 0,   1.0e-6, 1.00, 500, 18000, 4300, 15, 5.0 },
        { "Bees",           331.3,    0,    0, 0,   1.5e-5, 1.47, 200, 7000, 1250, 9, 1.2, 0, 0, 0, 205, 0.85, 9.0, 0.08, 0, 1.55 },
    }};
    return f;
}
inline const Filling& fillingOf (Fill f) { return fillings()[(size_t) std::clamp ((int) f, 0, (int) fillings().size() - 1)]; }
enum class Plumbing { oneHose, sideBySide, endToEnd, midAndSide, bothTogether };

inline const HoseType& typeOf (int i) { return hoseTypes()[(size_t) std::clamp (i, 0, (int) hoseTypes().size() - 1)]; }

// Metres per second. Gases follow the square root of absolute temperature. Water pushes the walls
// out as it goes, so its speed depends on the hose (Korteweg): about 1300 m/s in copper but only
// about 40 m/s in soft vinyl, slower than air.
inline double soundSpeed (int type, Fill fill, double tempC)
{
    const auto& f = fillingOf (fill);
    if (f.fixed > 0) return f.fixed;
    if (f.liquid > 0) { const auto& t = typeOf (type); return f.liquid / std::sqrt (1.0 + f.stiffGPa * t.diameterOverWall / t.stiffnessGPa); }
    return f.gas * std::sqrt (std::max (0.1, 1.0 + tempC / 273.15));
}

// Loss in nepers per metre at 1 Hz; multiply by the square root of frequency. Boundary-layer
// friction and heat loss at the wall, from Kirchhoff's wide-tube result.
inline double wallLossPerMetre (int type, double boreScale, Fill fill, double tempC)
{
    const auto& t = typeOf (type);
    const double radius = t.boreMm * boreScale * 0.0005;
    return std::sqrt (kPi * fillingOf (fill).viscosity) * fillingOf (fill).thermal * t.wallLoss / (radius * soundSpeed (type, fill, tempC));
}

// Above this a tube is wide enough for sound to bounce from side to side as well as along.
inline double crossModeHz (int type, double boreScale, Fill fill, double tempC)
{
    return 1.841 * soundSpeed (type, fill, tempC) / (kPi * typeOf (type).boreMm * boreScale * 0.001);
}

// The cheat: a real 300 ft garden hose loses about 100 dB at 1 kHz. Past a dozen metres or so we
// pretend somebody has fitted booster pumps.
inline double lossyMetres (double metres) { return metres / (1.0 + metres / 14.0); }

struct EndPiece
{
    const char* name;
    double hp, lp, f1, g1, f2, g2;
    double grit;            // how easily it distorts
    double lean = 0;        // lopsided distortion
    double crushHz = 0;     // cheap electronics: a low sample rate, or 0
    double squash = 0;      // automatic volume control, 0 to 1
};

// New ones go at the end: saved sessions remember these by position.
inline const std::array<EndPiece, 14>& speakers()
{
    static const std::array<EndPiece, 14> s {{
        { "Mic Capsule, Backwards", 110,  9500, 2900,  5, 6500, 4, 0.6 },
        { "Tiny Amp",               100,  7000,  420,  4, 2300, 5, 1.0 },
        { "Megaphone",              480,  4800, 1500,  9, 3100, 5, 2.4 },
        { "Walkie-Talkie",          340,  3200, 1150,  6, 2400, 5, 3.0 },
        { "Bass Cab",                40,  4200,  105,  4,  900, 2, 0.7 },
        { "Telephone Earpiece",     420,  3400, 1000,  8, 2700, 7, 1.6, 0.3 },
        { "Transistor Radio",       260,  5200,  850,  7, 3300, 8, 2.2, 0.5 },
        { "Gramophone Horn",        230,  3600,  600, 11, 1700, 9, 1.2, 0.3 },
        { "Guitar Stack",            80,  5200,  130,  5, 2600, 7, 6.0, 0.15 },
        { "Subwoofer",               24,   260,   48,  6,  120, 3, 0.8 },
        { "Birthday Card",          950,  9500, 3900, 12, 7200, 7, 2.5, 0.2, 11000 },
        { "Toy Robot",              450,  5000, 1400,  8, 2800, 7, 3.0, 0.4, 5200 },
        { "Headphones",              26, 13000, 3000,  9, 8000, 9, 0.5 },
        { "Good Speaker",            30, 20000, 1000,  0, 5000, 0, 0.3 },
    }};
    return s;
}

inline const std::array<EndPiece, 14>& microphones()
{
    static const std::array<EndPiece, 14> m {{
        { "Old Lavalier",       110, 7800, 3300,  8, 6000,  3, 0 },
        { "Mic Capsule",        70, 14000, 5800,  7, 9000,  3, 0 },
        { "Good Mic",           25, 19000, 9000,  1,  200,  0, 0 },
        { "Contact Mic",       190,  5200,  880,  7, 2600,  6, 0 },
        { "Tin Can",           280,  7000, 1100, 10, 2900,  7, 0 },
        { "Ribbon Mic",         35,  6000,  160,  5, 3800, -5, 0 },
        { "Kick Drum Mic",      38, 12000,   75,  8, 4300,  7, 0 },
        { "Payphone",          420,  3300, 1100,  7, 2400,  8, 2.2, 0.3 },
        { "Stethoscope",        28,   650,   90,  7,  320,  5, 0 },
        { "Cassette Recorder", 180,  5400,  480,  9, 1500, -7, 1.2, 0.1, 0, 1.0 },
        { "Baby Monitor",      550,  4200, 1900, 11, 3300,  9, 1.4, 0.2, 7600, 0.8 },
        { "Seashell",          190,  6000,  620, 14, 1850, 11, 0 },
        { "Hydrophone",         45,  9000,  240,  8, 1400, 10, 0 },
        { "Answering Machine", 240,  2700,  700, 11, 2300,  4, 1.8, 0.2, 6000, 1.0 },
    }};
    return m;
}

inline int speakerCount() { return (int) speakers().size(); }
inline int micCount() { return (int) microphones().size(); }

struct HoseParams
{
    int   type = 0;
    float metres = 4.82f, bore = 1.0f, sock = 0.7f, kink = 0.0f, kinkAt = 0.5f;
    int   holes = 0;
    int   speaker = 1, mic = 0;
    Fill  fill = Fill::air;
    float hz = 0;      // cut to ring at this pitch, or 0
    std::array<float, kNumHoles> holeAt = kHoleAt;
};

struct Params
{
    std::array<HoseParams, 2> hose;
    Plumbing plumbing = Plumbing::sideBySide;
    int   weather = 0;     // fine, rain, storm, night
    double bpm = 120, beat = -1;             // where the song is, or -1 when it is not playing
    double bootBeats = 0, bootLate = 0;      // the boot comes down every so many beats, this late
    float tempC = 20.0f, driveDb = 0.0f, again = 0.0f, wiggle = 0.0f, wiggleHz = 0.6f, tidy = 0.4f;
    float garden = 0.0f, width = 1.0f, mix = 0.5f, levelDb = 0.0f;
    bool  stomp = false;
    bool  flip = false;    // hose B comes first
};

inline double delaySeconds (const HoseParams& h, double tempC)
{
    return std::min (kMaxSeconds, h.metres / soundSpeed (h.type, h.fill, tempC));
}

// ---------------------------------------------------------------------------------------------------
struct Biquad
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    void clear() { z1 = z2 = 0; }
    float process (float x)
    {
        const double y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return (float) y;
    }
    void set (double B0, double B1, double B2, double A0, double A1, double A2)
    { b0 = B0 / A0; b1 = B1 / A0; b2 = B2 / A0; a1 = A1 / A0; a2 = A2 / A0; }

    static double angle (double f, double sr) { return 2.0 * kPi * std::clamp (f, 10.0, sr * 0.45) / sr; }
    void highpass (double f, double sr)
    {
        const double w = angle (f, sr), c = std::cos (w), a = std::sin (w) / 1.4142;
        set ((1 + c) / 2, -(1 + c), (1 + c) / 2, 1 + a, -2 * c, 1 - a);
    }
    void lowpass (double f, double sr)
    {
        const double w = angle (f, sr), c = std::cos (w), a = std::sin (w) / 1.4142;
        set ((1 - c) / 2, 1 - c, (1 - c) / 2, 1 + a, -2 * c, 1 - a);
    }
    void peak (double f, double db, double q, double sr)
    {
        const double A = std::pow (10.0, db / 40), w = angle (f, sr), c = std::cos (w), a = std::sin (w) / (2 * q);
        set (1 + a * A, -2 * c, 1 - a * A, 1 + a / A, -2 * c, 1 - a / A);
    }
    void highShelf (double f, double db, double sr)
    {
        const double A = std::pow (10.0, db / 40), w = angle (f, sr), c = std::cos (w);
        const double k = 2 * std::sqrt (A) * std::sin (w) / 1.4142;
        set (A * ((A + 1) + (A - 1) * c + k), -2 * A * ((A - 1) + (A + 1) * c), A * ((A + 1) + (A - 1) * c - k),
             (A + 1) - (A - 1) * c + k, 2 * ((A - 1) - (A + 1) * c), (A + 1) - (A - 1) * c - k);
    }
    double gainAt (double f, double sr) const
    {
        const double w = 2 * kPi * f / sr, c1 = std::cos (w), s1 = std::sin (w), c2 = std::cos (2 * w), s2 = std::sin (2 * w);
        const double nr = b0 + b1 * c1 + b2 * c2, ni = b1 * s1 + b2 * s2;
        const double dr = 1 + a1 * c1 + a2 * c2, di = a1 * s1 + a2 * s2;
        return std::sqrt ((nr * nr + ni * ni) / std::max (1e-20, dr * dr + di * di));
    }
};

struct OnePole
{
    float z = 0, k = 1;
    void set (double f, double sr) { k = (float) (1.0 - std::exp (-2 * kPi * std::min (f, sr * 0.49) / sr)); }
    float low (float x) { z += k * (x - z); return z; }
};

// exp(-n * sqrt(f)) built from four gentle shelves, one per two octaves or so.
struct WallLoss
{
    struct Shelf { float b0 = 1, b1 = 0, a1 = 0, z = 0; };
    std::array<Shelf, 4> s;
    float gain = 1;
    void clear() { for (auto& x : s) x.z = 0; }
    void set (double nepersAt1Hz, double sr)
    {
        static constexpr std::array<double, 5> edge { 80, 400, 1600, 5600, 18000 };
        gain = (float) std::exp (-nepersAt1Hz * std::sqrt (edge[0]));
        for (size_t i = 0; i < 4; ++i)
        {
            const double g = std::max (1e-4, std::exp (-nepersAt1Hz * (std::sqrt (edge[i + 1]) - std::sqrt (edge[i]))));
            const double w = std::tan (kPi * std::min (std::sqrt (edge[i] * edge[i + 1]), sr * 0.45) / sr);
            const double r = std::sqrt (g) * w;
            s[i].b0 = (float) ((g + r) / (1 + r));
            s[i].b1 = (float) ((r - g) / (1 + r));
            s[i].a1 = (float) ((r - 1) / (1 + r));
        }
    }
    float process (float x)
    {
        x *= gain;
        for (auto& f : s)
        {
            const float y = f.b0 * x + f.z;
            f.z = f.b1 * x - f.a1 * y;
            x = y;
        }
        return x;
    }
};

struct Line
{
    std::vector<float> buf;
    size_t mask = 0, w = 0;
    void prepare (size_t samples)
    {
        size_t n = 16;
        while (n < samples + 8) n <<= 1;
        buf.assign (n, 0.0f); mask = n - 1; w = 0;
    }
    void clear() { std::fill (buf.begin(), buf.end(), 0.0f); }
    void write (float x) { buf[w] = x; w = (w + 1) & mask; }
    // d counts back from the sample about to be written, and must be at least 2.
    float read (double d) const
    {
        const auto i = (size_t) d;
        const float f = (float) (d - (double) i);
        const float a = buf[(w - i + 1) & mask], b = buf[(w - i) & mask], c = buf[(w - i - 1) & mask], e = buf[(w - i - 2) & mask];
        const float c1 = 0.5f * (c - a), c2 = a - 2.5f * b + 2.0f * c - 0.5f * e, c3 = 0.5f * (e - a) + 1.5f * (b - c);
        return ((c3 * f + c2) * f + c1) * f + b;
    }
};

struct Allpass
{
    Line line; double d = 10;
    float process (float x, float g)
    {
        const float z = line.read (d), v = x + g * z;
        line.write (v);
        return z - g * v;
    }
};

// Clean up to full scale, then a soft ceiling at twice that. Ears first.
inline float softCeiling (float x)
{
    const float a = std::abs (x);
    return a <= 1.0f ? x : std::copysign (1.0f + std::tanh (a - 1.0f), x);
}

struct Noise
{
    uint32_t s = 22222;
    float next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float) (int32_t) s * 4.6566129e-10f; }
};

struct Glide   // a value that eases towards its target
{
    double now = 0, target = 0;
    void step (double k) { now += k * (target - now); if (std::abs (target - now) < 1e-7 * (1 + std::abs (target))) now = target; }
    void snap() { now = target; }
};

// ---------------------------------------------------------------------------------------------------
// Cheap electronics: hold each sample for a while.
struct Crush
{
    double phase = 1; float held = 0;
    float process (float x, double hz, double sr)
    {
        if (hz <= 0) return x;
        phase += hz / sr;
        if (phase >= 1) { phase -= std::floor (phase); held = x; }
        return held;
    }
};

// One speaker, one hose, one microphone.
//
// Everything that depends on WHICH hose, speaker or microphone it is lives in a Rig. Swapping one
// builds a second Rig and crossfades, with the sound that is already in the hose left where it is.
class HoseRun
{
public:
    float leftSpray = 0, rightSpray = 0;   // what came out of the holes this sample
    double loopNorm = 1;                   // gain that makes "round again" at 100% exactly break even

    void prepare (double sampleRate, uint32_t seed)
    {
        sr = sampleRate;
        noise.s = seed;
        const auto n = (size_t) (sr * (kMaxSeconds + 0.1));
        for (auto* l : { &fwd1, &fwd2, &back1, &back2 }) l->prepare (n);
        for (auto* v : { &rig, &was }) for (auto& a : v->smear) a.line.prepare ((size_t) (sr * 0.13));
        reset();
    }

    void reset()
    {
        for (auto* l : { &fwd1, &fwd2, &back1, &back2 }) l->clear();
        for (auto* v : { &rig, &was }) v->clear();
        endTone.z = turbTone.z = 0; turbEnv = 0;
        first = true; fade = 1;
    }

    void setTarget (const HoseParams& h, const Params& p)
    {
        wanted = { h.type, std::clamp (h.speaker, 0, speakerCount() - 1), std::clamp (h.mic, 0, micCount() - 1), h.fill };
        seconds.target = std::max (4.0, delaySeconds (h, p.tempC) * sr);
        metres.target = h.metres;
        bore.target   = h.bore;
        sock.target   = h.sock;
        kinkOpen = 0.97 * h.kink; if (first) kink.target = p.stomp ? 1.0 : kinkOpen;
        hz = h.hz; tuneTo.target = hz > 0 ? 1 : 0;
        kinkAt.target = std::clamp (h.kinkAt, 0.05f, 0.95f);
        temp.target   = p.tempC;
        tidy.target   = p.tidy;
        drive.target  = p.driveDb;
        for (int i = 0; i < kNumHoles; ++i) 
        {
            auto& at = holeAt[(size_t) i];
            holeGain[(size_t) i].target = i < h.holes ? 1.0 : 0.0;
            at.target = std::clamp (h.holeAt[(size_t) i], 0.02f, 0.98f);
            if (first || holeAmp[(size_t) i] < 0.0005f) { at.snap(); holeNow[(size_t) i] = at.now; }   // a new hole is simply there
        }
        if (first)
        {
            for (auto* g : { &seconds, &metres, &bore, &sock, &kink, &kinkAt, &temp, &tidy, &drive, &tuneTo }) g->snap();
            tuned.target = tuneTo.now; tuned.snap();
            for (auto& g : holeGain) g.snap();
        }
    }

    void stand (bool on) { kink.target = on ? 1.0 : kinkOpen; }

    // Called every kChunk samples. `bend` is the extra delay in samples from wiggling the hose.
    void control (int chunk, double bend)
    {
        const auto ease = [&] (double s) { return 1.0 - std::exp (-chunk / (s * sr)); };
        bool rebuilt = false;
        if (first) { rig.kit = wanted; rebuilt = true; }
        else if (fade >= 1 && ! (rig.kit == wanted))
        {
            was = rig;                       // same sizes, so this never allocates
            rig.kit = wanted; rebuilt = true; fade = -1; rig.clearFarEnd();
            seconds.snap(); metres.snap();   // a different hose is simply there; only dragging glides
        }
        seconds.step (ease (0.10)); metres.step (ease (0.10)); bore.step (ease (0.05)); sock.step (ease (0.03));
        kink.step (ease (0.006)); kinkAt.step (ease (0.05)); temp.step (ease (0.05)); tidy.step (ease (0.03)); drive.step (ease (0.02));
        tuneTo.step (ease (0.08)); tuned.target = tuneTo.now; tuned.step (ease (0.08));   // twice, so that it starts gently too
        for (auto& g : holeGain) g.step (ease (0.02));
        for (size_t i = 0; i < kNumHoles; ++i) { holeAt[i].step (ease (0.04)); holeStep[i] = (holeAt[i].now - holeNow[i]) / chunk; }

        std::array<double, 8 + kNumHoles> key { metres.now, bore.now, temp.now, kinkAt.now, tidy.now, drive.now, hz, tuned.now };
        for (size_t i = 0; i < kNumHoles; ++i) key[8 + i] = holeAt[i].now;
        if (rebuilt || key != lastKey) { lastKey = key; design (rig); }
        // Ridges hold the lows back a little, so the hose is trimmed to keep the time on the sign.
        // A tuned one is trimmed by what its filters add to each round trip, or it would ring flat.
        const double trim = rig.lag + tuned.now * (rig.loopLag - rig.lag);
        const double goal = std::clamp (seconds.now + bend - std::min (trim, seconds.now * 0.5), 4.0, sr * kMaxSeconds);
        if (rebuilt) rig.length = goal;
        rig.lengthStep = (goal - rig.length) / chunk;
        was.lengthStep = 0;

        wander = std::fmod (wander + chunk / sr * 5.3, 2 * kPi);
        const double bare = typeOf (rig.kit.type).reflect * (1.0 - sock.now), k = first ? 1.0 : ease (0.02);
        // Tuned, any hose rings, for up to three seconds. The sock is how long.
        double ends = 0;
        if (hz > 0)
        {
            const double seconds60 = 3.0 * (1.0 - sock.now) * (1.0 - sock.now);
            ends = seconds60 < 1e-4 ? 0.0 : std::sqrt (std::min (0.9985, std::pow (10.0, -3.0 / (hz * seconds60)) / rig.loopGain));
        }
        const double endT = 0.98 * bare + tuned.now * (ends - 0.98 * bare), startT = 0.95 * bare + tuned.now * (ends - 0.95 * bare);
        reflectEnd += (float) (k * (endT - reflectEnd)); reflectStart += (float) (k * (startT - reflectStart));
        const double round = reflectEnd * reflectStart, trimT = 1.0 - tuned.now * (1.0 - std::sqrt (std::max (0.05, 1.0 - round * round)));
        ringTrim += (float) (k * (trimT - ringTrim));
        const double normT = (1.0 - 0.92 * round) / std::max (1e-6, rig.peakGain * ringTrim);
        loopNorm += k * (normT - loopNorm);
        if (first)
        {
            rig.makeup = rig.makeupTarget; trimNow = ringTrim; endNow = reflectEnd; startNow = reflectStart; soft = (float) (1 - std::exp (-1 / (0.004 * sr)));
            for (size_t i = 0; i < kNumHoles; ++i) holeAmp[i] = (float) holeGain[i].now;
        }
        first = false;
    }

    float process (float x)
    {
        const bool fading = fade < 1;
        // Below zero the new rig runs unheard, so that its echoes settle before anyone listens.
        const float in = fading ? 0.5f - 0.5f * std::cos ((float) kPi * std::max (0.0f, fade)) : 1.0f, out = 1.0f - in;
        if (fading) fade = std::min (1.0f, fade + (float) (1.0 / (0.06 * sr)));

        for (size_t i = 0; i < kNumHoles; ++i) { holeNow[i] += holeStep[i]; holeAmp[i] += soft * ((float) holeGain[i].now - holeAmp[i]); }
        trimNow += soft * (ringTrim - trimNow); endNow += soft * (reflectEnd - endNow); startNow += soft * (reflectStart - startNow);
        float spoken = speak (rig, x) * in;
        if (fading) spoken += speak (was, x) * out;

        // down the hose and back
        Ends e = hear (rig);
        leftSpray = e.left * in; rightSpray = e.right * in;
        Ends o;
        if (fading) { o = hear (was); leftSpray += o.left * out; rightSpray += o.right * out; }
        const auto mix = [&] (float a, float b) { return a * in + b * out; };
        const float a1 = mix (e.a1, o.a1), b2 = mix (e.b2, o.b2), atStart = mix (e.start, o.start), y = mix (e.y, o.y);

        // air squeezing through a kink hisses
        const float k = (float) kink.now, through = 1.0f - k, squeeze = k * through * 4.0f;
        turbEnv += 0.01f * (std::abs (a1) - turbEnv);
        const float hiss = squeeze > 0.001f ? turbTone.low (noise.next()) * turbEnv * squeeze * 0.35f : 0.0f;

        fwd1.write (spoken + startNow * atStart);
        back1.write (k * a1 + through * b2);
        fwd2.write (through * a1 + k * b2 + hiss);
        back2.write (endNow * endTone.low (y));

        // Its echoes start empty, and sound is eased into them.
        float result = listen (rig, fade < 0 ? e.y * (1.0f + fade) : e.y) * in;
        if (fading) result += listen (was, o.y) * out;
        return result * trimNow;
    }

private:
    struct Kit
    {
        int type = 0, speaker = 0, mic = 0; Fill fill = Fill::air;
        bool operator== (const Kit& o) const { return type == o.type && speaker == o.speaker && mic == o.mic && fill == o.fill; }
    };
    struct Ends { float a1 = 0, b2 = 0, start = 0, y = 0, left = 0, right = 0; };
    static constexpr size_t kBounces = 6;

    struct Rig
    {
        Kit kit;
        double length = 100, lengthStep = 0, lag = 0, loopLag = 0, loopGain = 1, peakGain = 1;
        WallLoss lossF1, lossF2, lossB1, lossB2;
        std::array<Biquad, 4> sp, mi;            // high-pass, low-pass, two resonances
        std::array<Biquad, 5> body;              // high-pass, low-pass... and three modes of the material
        std::array<Biquad, 3> inside;            // what it is filled with: high-pass, low-pass, resonance
        OnePole hissTone; float fillEnv = 0, grain = 0, blip = 0, blipInc = 0; double grainAt = 0, blipAt = 0, buzzAt = 0;
        Biquad shelf;
        std::array<OnePole, kNumHoles> holeTone; std::array<float, kNumHoles> holeLevel {};
        std::array<Allpass, kBounces> smear;
        std::array<float, 96> disp {};
        OnePole split;
        Crush spCrush, miCrush;
        float dispA = 0, driveIn = 1, driveOut = 1, leanDc = 0, micGrit = 0, squash = 0, squashEnv = 0, makeup = 1, makeupTarget = 1;

        void clear()
        {
            for (auto* l : { &lossF1, &lossF2, &lossB1, &lossB2 }) l->clear();
            for (auto& b : sp) b.clear();
            for (auto& h : holeTone) h.z = 0;
            spCrush = {};
            clearFarEnd();
        }
        void clearFarEnd()
        {
            for (auto& b : mi) b.clear();
            for (auto& b : body) b.clear();
            for (auto& b : inside) b.clear();
            hissTone.z = fillEnv = grain = blip = 0;
            shelf.clear();
            for (auto& a : smear) a.line.clear();
            disp.fill (0); split.z = squashEnv = 0; miCrush = {};
        }
    };

    float speak (Rig& v, float x) const
    {
        const auto& s = speakers()[(size_t) v.kit.speaker];
        x = v.sp[0].process (x);
        x = (std::tanh (x * v.driveIn + (float) s.lean) - v.leanDc) * v.driveOut;
        x = v.spCrush.process (x, s.crushHz, sr);
        for (size_t i = 1; i < 4; ++i) x = v.sp[i].process (x);
        return x;
    }

    Ends hear (Rig& v)
    {
        v.length += v.lengthStep;
        const double d1 = std::max (2.0, v.length * kinkAt.now), d2 = std::max (2.0, v.length - d1);
        Ends e;
        e.a1 = v.lossF1.process (fwd1.read (d1)); e.b2 = v.lossB2.process (back2.read (d2));
        e.start = v.lossB1.process (back1.read (d1)); e.y = v.lossF2.process (fwd2.read (d2));
        for (size_t i = 0; i < kNumHoles; ++i)
        {
            const float g = holeAmp[i];
            if (g < 0.00005f) continue;
            const double at = holeNow[i];
            const float past = std::clamp ((float) ((at - kinkAt.now) / 0.02) + 0.5f, 0.0f, 1.0f);   // which side of the kink, without a step
            float s = 0;
            if (past < 1) s += (1 - past) * fwd1.read (std::max (2.0, v.length * at));
            if (past > 0) s += past * fwd2.read (std::max (2.0, v.length * (at - kinkAt.now)));
            const float out = v.holeTone[i].low (s) * v.holeLevel[i] * g * v.makeup, pan = (i & 1) ? 0.85f : 0.15f;
            e.left += out * (1.0f - pan); e.right += out * pan;
        }
        return e;
    }

    float listen (Rig& v, float y)
    {
        const auto& t = typeOf (v.kit.type);
        const auto& m = microphones()[(size_t) v.kit.mic];
        float open = 0;
        for (const auto& g : holeGain) open += (float) g.now;
        y /= 1.0f + 0.12f * open;

        // ridges and thin walls: highs get there before lows
        for (int i = 0; i < t.dispersion; ++i)
        {
            auto& z = v.disp[(size_t) i];
            const float a = y - v.dispA * z, o = v.dispA * a + z;
            z = a; y = o;
        }
        // wide tubes: the top end bounces from side to side
        const float lo = v.split.low (y);
        float hi = y - lo;
        for (auto& a : v.smear) hi = a.process (hi, (float) t.roomBounce);
        y = lo + hi;
        for (auto& b : v.body) y = b.process (y);
        y = steep (v, y);

        // the microphone, and the line amp behind it
        for (size_t i = 0; i < 4; ++i) y = v.mi[i].process (y);
        v.makeup += 0.004f * (v.makeupTarget - v.makeup);
        y = v.shelf.process (y) * v.makeup;
        if (v.squash > 0)
        {
            const float a = std::abs (y);
            v.squashEnv += (a > v.squashEnv ? squashUp : squashDown) * (a - v.squashEnv);
            y *= (1.0f + 1.5f * v.squash) / (1.0f + 9.0f * v.squash * v.squashEnv);
        }
        if (v.micGrit > 0) y = (std::tanh (y * v.micGrit + (float) m.lean) - std::tanh ((float) m.lean)) / v.micGrit;
        return v.miCrush.process (y, m.crushHz, sr);
    }

    // Whatever the hose is full of. Everything here follows the sound, so silence stays silent.
    float steep (Rig& v, float y)
    {
        const auto& f = fillingOf (v.kit.fill);
        if (f.hp <= 0) return y;
        for (auto& b : v.inside) y = b.process (y);
        const float a = std::abs (y);
        v.fillEnv += (a > v.fillEnv ? squashUp : hissDown) * (a - v.fillEnv);
        if (f.grit > 0)
        {
            if ((v.grainAt += 2600 / sr) >= 1) { v.grainAt -= 1; v.grain = noise.next(); }
            y *= 1.0f + (float) f.grit * v.grain;
        }
        if (f.buzz > 0)
        {
            v.buzzAt += f.buzzHz * (1.0 + 0.12 * std::sin (wander)) / sr; v.buzzAt -= std::floor (v.buzzAt);
            y *= 1.0f - (float) f.buzz * (f.buzzHz < 20 ? 0.5f - 0.5f * (float) std::cos (2 * kPi * v.buzzAt) : (float) v.buzzAt);
        }
        if (f.hiss > 0) { const float n = noise.next(); y += (n - v.hissTone.low (n)) * v.fillEnv * (float) f.hiss; }
        if (f.fizz > 0)
        {
            if (noise.next() > 1.0 - 2.0 * 90.0 / sr) { v.blip = v.fillEnv * (float) f.fizz; v.blipAt = 0; v.blipInc = (float) (2 * kPi * (2600 + 1700 * noise.next()) / sr); }
            y += v.blip * (float) std::sin (v.blipAt); v.blipAt += v.blipInc; v.blip *= blipFade;
        }
        return y;
    }

    void design (Rig& v)
    {
        const Kit k = v.kit;
        const auto& t = typeOf (k.type);
        const double speed = soundSpeed (k.type, k.fill, temp.now), speedUp = std::clamp (speed / 343.0, 0.3, 3.0);
        const auto& s = speakers()[(size_t) k.speaker];
        const auto& m = microphones()[(size_t) k.mic];
        // Tidying up is what the original's tuning screws, foam and T-blocks were for.
        const double raw = 1.0 - 0.9 * tidy.now, material = 1.0 - 0.45 * tidy.now;
        const auto end = [&] (std::array<Biquad, 4>& f, const EndPiece& e, double q1, double q2)
        {
            f[0].highpass (e.hp, sr); f[1].lowpass (e.lp, sr);
            f[2].peak (e.f1 * speedUp, e.g1 * raw, q1, sr); f[3].peak (e.f2 * speedUp, e.g2 * raw, q2, sr);
        };
        end (v.sp, s, 2.0, 3.0); end (v.mi, m, 2.5, 3.5);
        v.body[0].highpass (t.hp, sr); v.body[1].lowpass (t.lp * (1.0 + 0.5 * tidy.now), sr);
        for (size_t i = 0; i < 3; ++i) v.body[i + 2].peak (t.mode[i].hz * speedUp, t.mode[i].db * material, t.mode[i].q, sr);

        const auto& f_ = fillingOf (k.fill);
        const bool flavoured = f_.hp > 0;
        if (flavoured) { v.inside[0].highpass (f_.hp, sr); v.inside[1].lowpass (f_.lp, sr); v.inside[2].peak (f_.hz, f_.db, f_.q, sr); }
        v.hissTone.set (2500, sr);
        hissDown = (float) (1 - std::exp (-1 / (0.04 * sr))); blipFade = (float) std::exp (-1 / (0.005 * sr));

        const double n = wallLossPerMetre (k.type, bore.now, k.fill, temp.now) * lossyMetres (metres.now) * (1.0 - 0.85 * tuned.now);   // smoother inside when tuned, or high notes would not last
        const double at = kinkAt.now;
        v.lossF1.set (n * at, sr); v.lossB1.set (n * at, sr); v.lossF2.set (n * (1 - at), sr); v.lossB2.set (n * (1 - at), sr);
        v.shelf.highShelf (2500, tidy.now * std::min (15.0, 8.686 * n * (std::sqrt (5000.0) - std::sqrt (500.0))), sr);

        for (size_t i = 0; i < kNumHoles; ++i)
        {
            const double lost = n * holeAt[i].now;
            v.holeTone[i].set (std::clamp (9000.0 / (1.0 + lost * 40.0), 500.0, 9000.0), sr);
            // The line amp makes up for the whole length, which this sound never travelled.
            v.holeLevel[i] = (float) (0.55 * std::exp (-(lost + n) * std::sqrt (700.0)));
        }
        v.split.set (std::clamp (crossModeHz (k.type, bore.now, k.fill, temp.now) * t.roomFrom, 150.0, 20000.0), sr);
        const double across = t.boreMm * bore.now * 0.001 / speed * sr * t.roomSize;
        const std::array<double, kBounces> bounce { 7.3, 11.9, 17.1, 23.9, 31.7, 43.3 };
        for (size_t i = 0; i < kBounces; ++i) v.smear[i].d = std::clamp (across * bounce[i], 2.0, sr * 0.12);
        const double fc = std::min (t.chirpHz * speedUp, sr * 0.4), tn = std::tan (kPi * fc / sr);
        v.dispA = (float) ((tn - 1) / (tn + 1));
        v.lag = 0.6 * t.dispersion * (1 - v.dispA) / (1 + v.dispA);
        endTone.set (7000 + 9000 * tuned.now, sr); turbTone.set (5000, sr);
        if (hz > 0)
        {   // samples of delay at the note, one way
            const double w = 2 * kPi * hz / sr;
            const auto lagOf = [w] (double b0, double b1, double a1)   // (b0 + b1 z) / (1 + a1 z)
            { return (std::atan2 (b1 * std::sin (w), b0 + b1 * std::cos (w)) - std::atan2 (a1 * std::sin (w), 1 + a1 * std::cos (w))) / w; };
            const auto gainOf = [w] (double b0, double b1, double a1) { return std::sqrt ((b0 * b0 + b1 * b1 + 2 * b0 * b1 * std::cos (w)) / (1 + a1 * a1 + 2 * a1 * std::cos (w))); };
            double all = lagOf (endTone.k, 0, endTone.k - 1.0), g_ = gainOf (endTone.k, 0, endTone.k - 1.0);
            for (const auto* l : { &v.lossF1, &v.lossF2, &v.lossB1, &v.lossB2 }) { g_ *= l->gain; for (const auto& x : l->s) { all += lagOf (x.b0, x.b1, x.a1); g_ *= gainOf (x.b0, x.b1, x.a1); } }
            v.loopLag = 0.5 * all; v.loopGain = std::max (1e-3, g_);
        }
        squashUp = (float) (1 - std::exp (-1 / (0.004 * sr))); squashDown = (float) (1 - std::exp (-1 / (0.25 * sr)));

        const double g = std::pow (10.0, drive.now / 20.0), leanT = std::tanh (s.lean);
        v.driveIn = (float) (g * s.grit); v.leanDc = (float) leanT;
        v.driveOut = (float) (std::pow (g, -0.6) / (s.grit * (1 - leanT * leanT)));
        v.micGrit = (float) m.grit; v.squash = (float) m.squash;

        // Match the wet level to the dry, as the line amp did.
        const auto chain = [&] (double f)
        {
            double a = std::exp (-n * std::sqrt (f)) * std::pow (g, 0.4) * v.shelf.gainAt (f, sr);
            for (const auto& b : v.sp) a *= b.gainAt (f, sr);
            for (const auto& b : v.mi) a *= b.gainAt (f, sr);
            for (const auto& b : v.body) a *= b.gainAt (f, sr);
            if (flavoured) for (const auto& b : v.inside) a *= b.gainAt (f, sr);
            return a;
        };
        double sum = 0, peak = 0;
        for (double f : { 100.0, 160.0, 250.0, 400.0, 630.0, 1000.0, 1600.0, 2500.0, 4000.0, 6300.0 }) { const double a = chain (f); sum += a * a; }
        for (double f = 40; f < 14000; f *= 1.1) peak = std::max (peak, chain (f));
        v.makeupTarget = (float) std::min (400.0, f_.trim * std::pow (g, 0.4) / std::max (1e-6, std::sqrt (sum / 9)));
        v.peakGain = peak * v.makeupTarget * (1 + 1.5 * v.squash) * (1 + f_.hiss + f_.fizz + f_.grit);
    }

    double sr = 48000;
    Kit wanted;
    Rig rig, was; float fade = 1;   // -1 to 0: settling, unheard. 0 to 1: crossfading.
    Glide seconds, metres, bore, sock, kink, kinkAt, temp, tidy, drive, tuned, tuneTo;
    std::array<Glide, kNumHoles> holeGain, holeAt; std::array<double, kNumHoles> holeNow {}, holeStep {};
    double kinkOpen = 0, hz = 0; float ringTrim = 1, trimNow = 1, endNow = 0, startNow = 0, soft = 0.005f; std::array<float, kNumHoles> holeAmp {};
    std::array<double, 8 + kNumHoles> lastKey {};
    bool first = true;
    Line fwd1, fwd2, back1, back2;
    OnePole endTone, turbTone;
    Noise noise;
    float reflectEnd = 0, reflectStart = 0, turbEnv = 0, squashUp = 0.01f, squashDown = 0.0001f, hissDown = 0.001f, blipFade = 0.99f;
    double wander = 0;
};

// ---------------------------------------------------------------------------------------------------
// The mic is outdoors. Wind, and birds with opinions.
// The microphone is outdoors. Two things come of that: whatever leaves the hoses bounces off the shed,
// the fence and the house, and there is weather. Rain also lands on the hoses, and plays them.
class Garden
{
public:
    float left = 0, right = 0, bounceL = 0, bounceR = 0, flash = 0;
    std::array<float, 2> drop {};   // rain hitting each hose

    void prepare (double sampleRate)
    {
        sr = sampleRate;
        for (size_t c = 0; c < 2; ++c) { wind[c].set (420, sr); wind2[c].set (900, sr); rainLow[c].set (1400, sr); rainTop[c].set (7500, sr); }
        gust.set (0.25, sr); rumble.set (85, sr); rumble2.set (140, sr);
        shedTone.peak (330, 9, 1.4, sr); shedTop.set (2600, sr); lowCut.highpass (140, sr);
        yard.prepare ((size_t) (sr * 0.06));
        for (size_t i = 0; i < 4; ++i) { tail[i].prepare ((size_t) (sr * 0.09)); tailAt[i] = sr * std::array<double, 4> { 0.0317, 0.0413, 0.0539, 0.0671 }[i]; }
        // Each picket sends its own echo a little later than the one before: clap by a fence and it zings.
        for (size_t i = 0; i < kPickets; ++i) picket[i] = (size_t) (sr * 2 * std::sqrt (2.6 * 2.6 + std::pow (0.34 * (double) i, 2)) / 343.0);
        blipFade = (float) std::exp (-1 / (0.005 * sr)); dropFade = (float) std::exp (-1 / (0.0009 * sr));
        reset();
    }
    void reset()
    {
        yard.clear(); for (auto& t : tail) t.clear();
        for (auto& t : tailTone) t.z = 0;
        shedTone.clear(); lowCut.clear(); shedTop.z = 0; drop.fill (0); dropEnv.fill (0); flash = 0; clap = 0; first = true;
        birdWait = sr; thunderWait = 2.0 * sr; owlWait = 3 * sr; chirps = 0; birdLeft = owlLeft = 0;
    }

    void control (int weather, double tempC, int chunk)
    {
        const double k = first ? 1.0 : 1.0 - std::exp (-chunk / (0.35 * sr)); first = false;
        for (size_t i = 0; i < 4; ++i) is[i] += (float) (k * ((int) i == weather ? 1.0 - is[i] : -is[i]));
        wet = is[1] + 1.4f * is[2];
        // Wet ground is bright, wind blows the echoes about, and sound carries on a still night.
        again = 0.60f * is[0] + 0.68f * is[1] + 0.58f * is[2] + 0.80f * is[3];
        const double top = 3500 * is[0] + 6500 * is[1] + 2600 * is[2] + 4600 * is[3];
        for (auto& t : tailTone) t.set (std::max (500.0, top), sr);
        swirl = std::fmod (swirl + chunk / sr * 0.9, 2 * kPi);
        for (size_t i = 0; i < 4; ++i) tailStep[i] = (is[2] * 0.0011 * sr * std::sin (swirl * (i & 1 ? 1 : 2) + (double) i * 1.7) - tailBend[i]) / chunk * 0.3;
        // Crickets really do go by the temperature.
        cricketPace = std::clamp (0.35 + tempC / 31.0, 0.25, 2.0);
    }

    void next (float hose)
    {
        weatherNoise();
        bounce (hose);
    }

private:
    static constexpr size_t kPickets = 14;
    float some() { return std::abs (n.next()); }

    void bounce (float x)
    {
        x = lowCut.process (x);
        yard.write (x);
        float fence = 0;
        for (size_t i = 0; i < kPickets; ++i) fence += yard.buf[(yard.w - 1 - picket[i]) & yard.mask] * (0.26f - 0.013f * (float) i);
        const float shed = shedTop.low (shedTone.process (yard.buf[(yard.w - 1 - (size_t) (0.0193 * sr)) & yard.mask])) * 0.5f;
        std::array<float, 4> t; float sum = 0;
        for (size_t i = 0; i < 4; ++i) { tailBend[i] += tailStep[i]; t[i] = tailTone[i].low (tail[i].read (tailAt[i] + tailBend[i])); sum += t[i]; }
        for (size_t i = 0; i < 4; ++i) tail[i].write (again * (t[i] - 0.5f * sum) + 0.45f * ((i & 1) ? shed : fence) + 0.25f * x);
        bounceL = shed + 0.25f * fence + 0.75f * (t[0] - t[2]);
        bounceR = fence + 0.25f * shed + 0.75f * (t[1] - t[3]);
    }

    void weatherNoise()
    {
        const float swell = 0.35f + 60.0f * std::abs (gust.low (n.next()));
        const float blow = swell * (0.35f * is[0] + 0.25f * is[1] + 1.6f * is[2] + 0.12f * is[3]);
        left = wind2[0].low (wind[0].low (n.next())) * blow; right = wind2[1].low (wind[1].low (n.next())) * blow;
        if (is[0] > 0.001f) birds();
        if (wet > 0.001f) rain(); else drop.fill (0);
        if (is[2] > 0.001f) thunder(); else { flash = 0; clap = 0; }
        if (is[3] > 0.001f) night();
    }

    void birds()
    {
        if (--birdWait <= 0)
        {
            if (chirps <= 0) { chirps = 2 + (int) (some() * 6); base = 2400 + 2200 * some(); sweep = 900 * n.next(); pan = 0.5f + 0.4f * n.next(); }
            birdLeft = span = sr * (0.05 + 0.05 * some());
            birdWait = --chirps > 0 ? span + sr * 0.05 : sr * (1.0 + 4.0 * some());
        }
        if (birdLeft <= 0) return;
        const double u = 1 - birdLeft / span;
        phase = std::fmod (phase + 2 * kPi * (base + sweep * u + 350 * std::sin (u * 25)) / sr, 2 * kPi);
        const float out = (float) (0.14 * std::sin (phase) * std::sin (kPi * u)) * is[0];
        left += out * (1 - pan); right += out * pan; --birdLeft;
    }

    void rain()
    {
        for (size_t c = 0; c < 2; ++c)
        {
            const float w = n.next();
            float out = rainTop[c].low (w - rainLow[c].low (w)) * 0.045f;
            if (some() < 45.0f * wet / (float) sr) { blip[c] = 0.03f + 0.13f * some() * some(); blipAt[c] = 0; blipInc[c] = 2 * kPi * (700 + 2800 * some()) / sr; }
            out += blip[c] * (float) std::sin (blipAt[c]); blipAt[c] += blipInc[c]; blip[c] *= blipFade;
            (c ? right : left) += out * wet;
            // and on the hose
            if (some() < 6.0f * wet / (float) sr) dropEnv[c] = 0.25f + 0.65f * some();
            drop[c] = n.next() * dropEnv[c] * std::min (1.0f, wet); dropEnv[c] *= dropFade;
        }
    }

    void thunder()
    {
        if (--thunderWait <= 0) { thunderWait = sr * (7 + 11 * some()); flash = 1; clapWait = sr * (0.4 + 0.8 * some()); }
        flash *= (float) (1 - 5.0 / sr);
        if (clapWait > 0 && --clapWait <= 0) clap = 1;
        const float body = clap * 9.0f * rumble2.low (rumble.low (n.next())) * (0.5f + 0.8f * std::min (1.5f, 40 * std::abs (gust.z))) * is[2];
        clapNow += 0.03f * (body - clapNow); clap *= (float) (1 - 1.1 / sr);
        left += clapNow; right += clapNow * 0.8f;
    }

    void night()
    {
        cricketAt += cricketPace / sr;
        for (int c = 0; c < 2; ++c)
        {
            const double u = std::fmod (cricketAt * (c ? 1.13 : 1.0) + 0.37 * c, 0.75);
            cricketPhase[(size_t) c] = std::fmod (cricketPhase[(size_t) c] + 2 * kPi * (c ? 4650 : 4230) / sr, 2 * kPi);
            if (u < 0.30) { const double p = std::sin (kPi * std::fmod (u * 26, 1.0)), out = 0.045 * p * p * std::sin (cricketPhase[(size_t) c]) * is[3]; left += (float) out * (c ? 0.2f : 1.0f); right += (float) out * (c ? 1.0f : 0.2f); }
        }
        if (--owlWait <= 0) { owlWait = sr * (9 + 10 * some()); owlLeft = 1.9 * sr; }
        if (owlLeft > 0)
        {   // hoo... hoo-hoo
            const double t = 1.9 - --owlLeft / sr; double e = 0;
            for (auto [at, len] : { std::pair { 0.0, 0.55 }, { 0.95, 0.18 }, { 1.2, 0.6 } }) if (t > at && t < at + len) e = std::pow (std::sin (kPi * (t - at) / len), 0.7);
            owlPhase = std::fmod (owlPhase + 2 * kPi * (345 + 18 * e) / sr, 2 * kPi);
            const float out = (float) (0.11 * e * (std::sin (owlPhase) + 0.15 * std::sin (2 * owlPhase))) * is[3]; left += 0.4f * out; right += out;
        }
    }

    double sr = 48000; bool first = true;
    std::array<float, 4> is { 1, 0, 0, 0 }; float wet = 0, again = 0.6f;
    Noise n { 77171 };
    std::array<OnePole, 2> wind, wind2, rainLow, rainTop; OnePole gust, rumble, rumble2;
    double birdWait = 0, birdLeft = 0, span = 1, base = 3000, sweep = 0, phase = 0; int chirps = 0; float pan = 0.5f;
    std::array<float, 2> blip {}, dropEnv {}; std::array<double, 2> blipAt {}, blipInc {}; float blipFade = 0.99f, dropFade = 0.9f;
    double thunderWait = 0, clapWait = 0; float clap = 0, clapNow = 0;
    double cricketAt = 0, cricketPace = 1, owlWait = 0, owlLeft = 0, owlPhase = 0; std::array<double, 2> cricketPhase {};
    Line yard; std::array<size_t, kPickets> picket {}; Biquad shedTone, lowCut; OnePole shedTop;
    std::array<Line, 4> tail; std::array<OnePole, 4> tailTone; std::array<double, 4> tailAt {}, tailBend {}, tailStep {}; double swirl = 0;
};

class Engine
{
public:
    static constexpr int kChunk = 32;
    std::atomic<float> inLevel { 0 }, outLevel { 0 }, flash { 0 };
    std::atomic<bool> standing { false }; std::atomic<uint32_t> blocks { 0 };
      // for the picture

    void prepare (double sampleRate)
    {
        sr = sampleRate;
        run[0].prepare (sr, 91531); run[1].prepare (sr, 40591);
        garden.prepare (sr);
        reset();
    }
    void reset()
    {
        for (auto& r : run) r.reset();
        garden.reset(); farTone[0].z = farTone[1].z = 0;
        loop.fill (0); lastB = 0; chunkLeft = 0; first = true; peakIn = peakOut = 0;
    }

    void process (const float* inL, const float* inR, float* outL, float* outR, int n, const Params& p)
    {
        for (int i = 0; i < 2; ++i) run[(size_t) i].setTarget (p.hose[(size_t) i], p);
        const float dryT = std::min (1.0f, 2.0f * (1.0f - p.mix)), wetT = std::min (1.0f, 2.0f * p.mix);
        const float levelT = std::pow (10.0f, p.levelDb / 20.0f);
        dry.target = dryT; wet.target = wetT; level.target = levelT; width.target = p.width;
        again.target = p.again; bird.target = p.garden * p.garden; space.target = p.garden; leak.target = 0.36 * (1.0 - p.tidy);
        if (p.beat >= 0) beat = p.beat;
        const double step = p.bpm / 60.0 / sr;
        if (first) { for (auto* g : { &dry, &wet, &level, &width, &again, &bird, &space, &leak }) g->snap(); joined = leaving = pipes (p.plumbing, p.flip); plumbing = p.plumbing; flip = p.flip; swap = 1; first = false; }
        if ((p.plumbing != plumbing || p.flip != flip) && swap >= 1) { leaving = joined; plumbing = p.plumbing; flip = p.flip; joined = pipes (plumbing, flip); swap = 0; }

        const float swapStep = (float) (1.0 / (0.05 * sr));
        const double k = 1.0 - std::exp (-1.0 / (0.02 * sr));
        for (int i = 0; i < n; ++i)
        {
            if (chunkLeft <= 0) { control (p); chunkLeft = kChunk; }
            --chunkLeft; beat += step;
            for (auto* g : { &dry, &wet, &level, &width, &again, &bird, &space, &leak }) g->now += k * (g->target - g->now);
            const float l = inL[i], r = inR[i], m = 0.5f * (l + r);
            const auto fb = (float) again.now;
            Pipes at = joined;
            if (swap < 1)
            {   // slide every join from the old plumbing to the new
                swap = std::min (1.0f, swap + swapStep);
                const float u = 0.5f - 0.5f * std::cos ((float) kPi * swap);
                for (size_t j = 0; j < at.size(); ++j) at[j] = leaving[j] + u * (joined[j] - leaving[j]);
            }
            // Both always run, if only on silence, so that a hose brought back never replays old sound.
            const float d1 = l - m;
            const float a = run[0].process (at[dryA] * (m + at[sideA] * d1) + fb * (at[ownA] * loop[0] + at[bigA] * loop[1]) + at[toA] * lastB + garden.drop[0] * (float) space.now);
            const float b = run[1].process (at[dryB] * (m + at[sideB] * d1) + fb * (at[ownB] * loop[2] + at[bigB] * loop[3]) + at[toB] * a + garden.drop[1] * (float) space.now);
            lastB = b;
            const float na = (float) run[0].loopNorm, nb = (float) run[1].loopNorm;
            loop = { a * na, b * na * nb, b * nb, a * na * nb };
            // Further off, you lose the top. A leaky join lets the first hose out early.
            const float ha = a + at[farA] * (farTone[0].low (a) - a), hb = b + at[farB] * (farTone[1].low (b) - b);
            const float leaks = (at[leakA] * a + at[leakB] * b) * (float) leak.now;
            float wl = at[aLeft]  * ha + at[bLeft]  * hb + leaks + at[useA] * run[0].leftSpray  + at[useB] * run[1].leftSpray;
            float wr = at[aRight] * ha + at[bRight] * hb + leaks + at[useA] * run[0].rightSpray + at[useB] * run[1].rightSpray;

            const float mid = 0.5f * (wl + wr), side = 0.5f * (wl - wr) * (float) width.now;
            garden.next (mid);
            const float gl = garden.left * (float) bird.now, gr = garden.right * (float) bird.now, sp = (float) space.now, wg = (float) wet.now;
            wl = (softCeiling (mid + side + garden.bounceL * sp) + gl) * wg; wr = (softCeiling (mid - side + garden.bounceR * sp) + gr) * wg;
            const float g = (float) level.now, d = (float) dry.now;
            peakIn = std::max (peakIn * 0.9995f, std::abs (m)); peakOut = std::max (peakOut * 0.9995f, std::max (std::abs (wl), std::abs (wr)));
            outL[i] = (l * d + wl) * g; outR[i] = (r * d + wr) * g;
        }
        blocks.fetch_add (1, std::memory_order_relaxed); flash.store (garden.flash, std::memory_order_relaxed);
        inLevel.store (peakIn, std::memory_order_relaxed); outLevel.store (peakOut, std::memory_order_relaxed);
    }

private:
    // How the hoses are joined up, as amounts, so that one arrangement can fade into another.
    // For each hose: dry sound in, which side of it, itself again, the far end of the pair again, the
    // other hose in, in use, left out, right out, far away,
    // leaking at the join. Swapping the hoses swaps the two halves.
    enum Join { dryA, sideA, ownA, bigA, toA, useA, aLeft, aRight, farA, leakA, dryB, sideB, ownB, bigB, toB, useB, bLeft, bRight, farB, leakB, numJoins };
    using Pipes = std::array<float, numJoins>;
    static Pipes pipes (Plumbing p, bool flipped)
    {
        Pipes j { 1, 0, 1, 0, 0, 1, 0.95f, 0.95f, 0, 0,   1, 0, 1, 0, 0, 1, 0.5f, 0.5f, 1, 0 };   // both at once: one near you, one further off
        switch (p)
        {
            case Plumbing::oneHose:    j = { 1, 0, 1, 0, 0, 1, 1, 1, 0, 0,         0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }; break;
            case Plumbing::sideBySide: j = { 1, 1, 1, 0, 0, 1, 1, 0, 0, 0,         1, -1, 1, 0, 0, 1, 0, 1, 0, 0 }; break;
            case Plumbing::endToEnd:   j = { 1, 0, 0, 1, 0, 1, 0, 0, 0, 1,         0, 0, 0, 0, 1, 1, 1, 1, 0, 0 }; break;
            case Plumbing::midAndSide: j = { 1, 0, 1, 0, 0, 1, 0.8f, 0.8f, 0, 0,   1, 0, 1, 0, 0, 1, 0.56f, -0.56f, 0, 0 }; break;
            case Plumbing::bothTogether: break;
        }
        if (flipped) std::rotate (j.begin(), j.begin() + dryB, j.end());
        return j;
    }

    void control (const Params& p)
    {
        // Wiggling: two slow swings that never quite line up, the second hose moving against the first.
        const double dt = kChunk / sr;
        ph1 = std::fmod (ph1 + dt * p.wiggleHz, 1.0); ph2 = std::fmod (ph2 + dt * p.wiggleHz * 0.618, 1.0);
        const bool down = p.stomp || (p.bootBeats > 0 && [&] { const double u = (beat - p.bootLate) / p.bootBeats; return u - std::floor (u) < 0.45; }());
        standing.store (down, std::memory_order_relaxed);
        garden.control (p.weather, p.tempC, kChunk);
        for (auto& t : farTone) t.set (1500, sr);
        slosh += (1.0 - std::exp (-dt * 9.0)) * (noise.next() - slosh);
        for (int i = 0; i < 2; ++i)
        {
            const double d = delaySeconds (p.hose[(size_t) i], p.tempC) * sr;
            const auto& f = fillingOf (p.hose[(size_t) i].fill);
            auto& ph3 = wobble[(size_t) i]; ph3 = std::fmod (ph3 + dt * f.wobbleHz, 1.0);
            run[(size_t) i].stand (down);
            const double deep = p.wiggle * p.wiggle * std::min (d * 0.25, 0.006 * sr);
            const double swing = 0.7 * std::sin (2 * kPi * (ph1 + 0.25 * i)) + 0.3 * std::sin (2 * kPi * (ph2 + 0.4 * i));
            const double gurgle = f.slosh * slosh * std::min (d * 0.1, 0.0025 * sr) * (i ? -1 : 1)
                                + std::sin (2 * kPi * (ph3 + 0.2 * i)) * std::min (d * 0.2, f.wobbleMs * 0.001 * sr);
            run[(size_t) i].control (kChunk, deep * swing + gurgle);
        }
    }

    double sr = 48000, ph1 = 0, ph2 = 0, slosh = 0, beat = 0;
    std::array<double, 2> wobble {}; std::array<OnePole, 2> farTone;
    std::array<HoseRun, 2> run;
    Garden garden; Noise noise { 5150 };
    Glide dry, wet, level, width, again, bird, space, leak;
    std::array<float, 4> loop {}; float lastB = 0;
    Pipes joined {}, leaving {}; Plumbing plumbing = Plumbing::sideBySide; bool flip = false;
    float swap = 1, peakIn = 0, peakOut = 0;
    int chunkLeft = 0; bool first = true;
};
} // namespace hose
