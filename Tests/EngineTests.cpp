// Tests for the hose, with no plugin around it.
#include "HoseEngine.h"
#include <chrono>
#include <cstdio>
using namespace hose;
static int failures = 0;
static void check (bool ok, const char* what, double got = 0)
{ if (! ok) ++failures; std::printf ("%s %-66s %.4g\n", ok ? "ok    " : "FAILED", what, got); }

struct Out { std::vector<float> l, r; };
static Out play (const Params& p, const std::vector<float>& in, double sr = 48000, int block = 256)
{
    Engine e; e.prepare (sr);
    Out o { std::vector<float> (in.size()), std::vector<float> (in.size()) };
    for (size_t i = 0; i < in.size(); i += (size_t) block)
    { const int n = (int) std::min ((size_t) block, in.size() - i); e.process (&in[i], &in[i], &o.l[i], &o.r[i], n, p); }
    return o;
}
static std::vector<float> click (size_t n) { std::vector<float> v (n, 0.0f); v[0] = 0.5f; return v; }
static std::vector<float> hissy (size_t n, float g = 0.3f) { Noise z; std::vector<float> v (n); for (auto& x : v) x = g * z.next(); return v; }
static double peakOf (const std::vector<float>& v, size_t a = 0) { double m = 0; for (size_t i = a; i < v.size(); ++i) { if (! std::isfinite (v[i])) return 1e30; m = std::max (m, (double) std::abs (v[i])); } return m; }
static double rms (const std::vector<float>& v, size_t a, size_t b) { double s = 0; for (size_t i = a; i < b; ++i) s += v[i] * v[i]; return std::sqrt (s / (double) (b - a)); }
static size_t onset (const std::vector<float>& v) { const double p = peakOf (v); for (size_t i = 0; i < v.size(); ++i) if (std::abs (v[i]) > p * 0.25) return i; return 0; }
static double tone (const std::vector<float>& v, double f, size_t a, double sr = 48000)
{ double c = 0, s = 0; for (size_t i = a; i < v.size(); ++i) { c += v[i] * std::cos (2 * kPi * f * (double) i / sr); s += v[i] * std::sin (2 * kPi * f * (double) i / sr); } return 2 * std::sqrt (c * c + s * s) / (double) (v.size() - a); }

int main()
{
    Params base; base.mix = 1; 
    for (auto& h : base.hose) { h.type = 1; h.sock = 1; h.mic = 2; h.speaker = 0; }

    { // the patent: 15.82 ft = 14 ms and 18.08 ft = 16 ms, at 1130 ft/s
        Params p = base; p.hose[0].metres = (float) (15.82 / kFeetPerMetre); p.hose[1].metres = (float) (18.08 / kFeetPerMetre);
        const auto o = play (p, click (9600));
        check (std::abs (onset (o.l) / 48.0 - 14) < 0.25, "15.82 ft arrives at 14 ms", onset (o.l) / 48.0);
        check (std::abs (onset (o.r) / 48.0 - 16) < 0.25, "18.08 ft arrives at 16 ms", onset (o.r) / 48.0);
        p.plumbing = Plumbing::endToEnd; p.tidy = 1;   // tight joins
        const auto s = play (p, click (9600));
        check (std::abs (onset (s.l) / 48.0 - 30) < 0.5, "joined end to end, 30 ms", onset (s.l) / 48.0);
        Params q = p; q.plumbing = Plumbing::oneHose;
        const auto hi = play (q, click (19200), 96000);
        check (std::abs (onset (hi.l) / 96.0 - 14) < 0.25, "still 14 ms at 96 kHz", onset (hi.l) / 96.0);
    }
    check (std::abs (soundSpeed (0, Fill::air, 20) - 343.2) < 0.5, "air at 20 C", soundSpeed (0, Fill::air, 20));
    check (soundSpeed (0, Fill::water, 20) < 60, "water in a vinyl hose is slower than air", soundSpeed (0, Fill::water, 20));
    check (soundSpeed (7, Fill::water, 20) > 1200, "water in copper is not", soundSpeed (7, Fill::water, 20));

    { // wall loss filter against the formula
        double worst = 0;
        for (double n : { 0.002, 0.01, 0.03 })
            for (double f : { 200.0, 1000.0, 3000.0, 8000.0 })
            {
                WallLoss w; w.set (n, 48000);
                std::vector<float> v (24000);
                for (size_t i = 0; i < v.size(); ++i) v[i] = w.process ((float) std::sin (2 * kPi * f * (double) i / 48000));
                worst = std::max (worst, std::abs (20 * std::log10 (tone (v, f, 4800)) + 8.686 * n * std::sqrt (f)));
            }
        check (worst < 2.5, "wall loss within 2.5 dB of the formula, worst dB", worst);
    }
    { Params p = base; p.mix = 0; const auto in = hissy (4800); const auto o = play (p, in); double d = 0; for (size_t i = 0; i < in.size(); ++i) d = std::max (d, (double) std::abs (o.l[i] - in[i])); check (d < 1e-6, "mix at 0 is the dry signal", d); }
    { // no sock = echoes in the pipe
        Params p = base; p.plumbing = Plumbing::oneHose; p.hose[0].type = 7; p.hose[0].metres = 5;
        const auto stuffed = play (p, click (48000)); p.hose[0].sock = 0; const auto bare = play (p, click (48000));
        check (rms (bare.l, 4000, 12000) > 20 * rms (stuffed.l, 4000, 12000), "a sock stops the ringing, ratio", rms (bare.l, 4000, 12000) / (1e-12 + rms (stuffed.l, 4000, 12000)));
    }
    { // standing on it
        Params p = base; const auto in = hissy (48000); Engine e; e.prepare (48000); std::vector<float> l (48000), r (48000);
        e.process (in.data(), in.data(), l.data(), r.data(), 24000, p); p.stomp = true;
        e.process (&in[24000], &in[24000], &l[24000], &r[24000], 24000, p);
        check (rms (l, 40000, 48000) < 0.003 * rms (l, 12000, 24000), "standing on it stops it, ratio", rms (l, 40000, 48000) / rms (l, 12000, 24000));
    }
    const auto pink = [] (size_t n) { Noise z; float a = 0, b = 0, c = 0; std::vector<float> v (n); for (auto& x : v) { const float w = 0.3f * z.next(); a = 0.99765f * a + w * 0.099046f; b = 0.963f * b + w * 0.2965164f; c = 0.57f * c + w * 1.0526913f; x = 0.5f * (a + b + c + w * 0.1848f); } return v; };
    const auto loud = [&] (const Params& p) { return 20 * std::log10 (rms (play (p, pink (48000)).l, 24000, 48000)); };
    { // everything about as loud as everything else
        double lo = 1e9, hi = -1e9;
        for (int t = 0; t < 9; ++t) for (float m : { 0.5f, 5.0f, 60.0f, 1609.0f })
        { Params p = base; for (auto& h : p.hose) { h.type = t; h.metres = m; if (m > 1000) h.metres = 170; } const double v = loud (p); lo = std::min (lo, v); hi = std::max (hi, v); std::printf ("         %-22s %6.1f m %6.1f dB\n", typeOf (t).name, (double) m, v); }
        check (hi - lo < 14, "level spread over every hose and length, dB", hi - lo);
        lo = 1e9; hi = -1e9;
        for (int i = 0; i < 14; ++i) for (int which = 0; which < 2; ++which)
        { Params p = base; for (auto& h : p.hose) { h.type = 0; h.speaker = which ? 13 : i; h.mic = which ? i : 2; } const double v = loud (p); lo = std::min (lo, v); hi = std::max (hi, v); std::printf ("         %-22s %6.1f dB\n", (which ? microphones()[(size_t) i] : speakers()[(size_t) i]).name, v); }
        check (hi - lo < 14, "level spread over every speaker and mic, dB", hi - lo);
        lo = 1e9; hi = -1e9;
        for (int i = 0; i < 12; ++i) for (int t = 0; t < 9; ++t)
        { Params p = base; for (auto& h_ : p.hose) h_.fill = (Fill) i; for (auto& h : p.hose) h.type = t; const double v = loud (p); lo = std::min (lo, v); hi = std::max (hi, v); if (t == 0 || v < -28 || v > -10) std::printf ("         %-22s %-14s %6.1f dB\n", fillings()[(size_t) i].name, typeOf (t).name, v); }
        check (hi - lo < 18, "level spread over every filling in every hose, dB", hi - lo);
    }
    { // each hose, speaker and mic sounds like itself: third-octave spectra, level removed
        const auto shape = [&] (const Params& p)
        {
            const auto o = play (p, hissy (96000, 0.2f)); std::array<double, 24> s {}; double mean = 0;
            for (size_t b = 0; b < 24; ++b)
            {
                const double f = 60 * std::pow (2, (double) b / 3), w = 2 * kPi * f / 48000, al = std::sin (w) / 8.6; Biquad x, y; x.set (al, 0, -al, 1 + al, -2 * std::cos (w), 1 - al); y = x;
                double q = 0; for (size_t i = 0; i < o.l.size(); ++i) { const double v = y.process (x.process (o.l[i])); if (i > 24000) q += v * v; }
                s[b] = 10 * std::log10 (q + 1e-12) - 10 * std::log10 (f); mean += s[b] / 24;
            }
            for (auto& v : s) v = std::max (v - mean, -40.0);
            return s;
        };
        char pair[64] = {};
        const auto closest = [&] (const std::vector<std::array<double, 24>>& all) { double least = 99; for (size_t a = 0; a < all.size(); ++a) for (size_t b = a + 1; b < all.size(); ++b) { double d = 0; for (size_t i = 0; i < 24; ++i) d += std::pow (all[a][i] - all[b][i], 2) / 24; if (std::sqrt (d) < least) { least = std::sqrt (d); std::snprintf (pair, sizeof pair, "         closest: %d and %d\n", (int) a, (int) b); } } std::printf ("%s", pair); return least; };
        std::vector<std::array<double, 24>> hoses, sp, mi;
        Params p; p.mix = 1; p.plumbing = Plumbing::oneHose; p.hose[0].metres = 7.6f;
        for (int t = 0; t < 9; ++t) { p.hose[0].type = t; hoses.push_back (shape (p)); }
        p.hose[0].type = 1;
        for (int i = 0; i < 14; ++i) { p.hose[0].speaker = i; p.hose[0].mic = 2; sp.push_back (shape (p)); p.hose[0].speaker = 13; p.hose[0].mic = i; mi.push_back (shape (p)); }
        std::vector<std::array<double, 24>> fi; { Params f = p; f.hose[0].type = 1; f.hose[0].speaker = 13; f.hose[0].mic = 2; for (int i : { 0, 4, 5, 6, 7, 8, 9, 10, 11 }) { for (auto& h_ : f.hose) h_.fill = (Fill) i; fi.push_back (shape (f)); } }
        const double d_fi = closest (fi); check (d_fi > 2, "closest two of air and the new fillings, dB apart", d_fi);
        const double d_hoses = closest (hoses); check (d_hoses > 3.5, "closest two hoses, dB apart", d_hoses); const double d_sp = closest (sp); check (d_sp > 1.2, "closest two speakers, dB apart", d_sp); const double d_mi = closest (mi); check (d_mi > 1.2, "closest two mics, dB apart", d_mi);
    }
    { // switching anything while it plays: a low sine in, listen for anything above 6 kHz
        const auto pop = [&] (const char* what, auto change)
        {
            Params p = base; for (auto& h : p.hose) { h.metres = 7.6f; h.speaker = 13; }
            Engine e; e.prepare (48000); std::vector<float> in (96000), l (in), r (in); for (size_t i = 0; i < in.size(); ++i) in[i] = 0.25f * (float) std::sin (2 * kPi * 200 * (double) i / 48000);
            for (int i = 0; i < 96000; i += 256) { if (i == 51200) change (p); e.process (&in[(size_t) i], &in[(size_t) i], &l[(size_t) i], &r[(size_t) i], std::min (256, 96000 - i), p); }
            Biquad a, b, c; a.highpass (6000, 48000); b = c = a; double worst = 0; for (size_t i = 0; i < l.size(); ++i) { const double y = std::abs (c.process (b.process (a.process (l[i])))); if (i > 51000 && i < 80000) worst = std::max (worst, y); }
            const double db = 20 * std::log10 (worst + 1e-9); check (db < -65, what, db);
        };
        pop ("no pop: cut to a note", [] (Params& p) { for (auto& h : p.hose) { h.hz = 110; h.metres = (float) (soundSpeed (h.type, h.fill, p.tempC) / 220); } });
        pop ("no pop: a hole poked", [] (Params& p) { for (auto& h : p.hose) { h.holes = 1; h.holeAt[0] = 0.33f; } });
        pop ("no pop: a hole poked at the kink", [] (Params& p) { for (auto& h : p.hose) { h.holes = 1; h.holeAt[0] = h.kinkAt; } });
        pop ("no pop: honey in one hose only", [] (Params& p) { p.hose[1].fill = Fill::honey; });
        for (int t : { 0, 2, 3, 4, 5, 6, 7, 8 }) pop (typeOf (t).name, [t] (Params& p) { for (auto& h : p.hose) h.type = t; });
        pop ("no pop: speaker", [] (Params& p) { for (auto& h : p.hose) h.speaker = 7; }); pop ("no pop: mic", [] (Params& p) { for (auto& h : p.hose) h.mic = 11; });
        pop ("no pop: water", [] (Params& p) { for (auto& h_ : p.hose) h_.fill = Fill::water; }); pop ("no pop: helium", [] (Params& p) { for (auto& h_ : p.hose) h_.fill = Fill::helium; });
        pop ("no pop: hose and length together", [] (Params& p) { p.hose[0].type = 0; p.hose[0].metres = 300; });
        for (int i = 0; i < 5; ++i) pop ("no pop: plumbing", [i] (Params& p) { p.plumbing = (Plumbing) i; });
        for (Fill f : { Fill::laughingGas, Fill::honey, Fill::jelly, Fill::ice }) pop (fillingOf (f).name, [f] (Params& p) { for (auto& h_ : p.hose) h_.fill = f; });
        pop ("no pop: swapping the hoses", [] (Params& p) { p.flip = true; });
    }
    { // swapping the hoses is the same as swapping every setting on them
        for (int i = 0; i < 5; ++i)
        {
            Params p; p.mix = 1; p.plumbing = (Plumbing) i; p.driveDb = 12; p.tidy = i == 2 ? 1.0f : 0.4f; p.again = i == 2 ? 0.0f : 0.5f; p.hose[0].type = 5; p.hose[1].type = 7; p.hose[0].metres = 4; p.hose[1].metres = 9; p.hose[0].holes = i == 2 ? 0 : 3;
            Params q = p; std::swap (q.hose[0], q.hose[1]); q.flip = true;
            const auto in = hissy (48000); const auto a = play (p, in), b = play (q, in); const size_t late = i == 2 ? 1 : 0;
            const auto apart = [&] (const std::vector<float>& x, const std::vector<float>& y, size_t by) { double e = 0; for (size_t j = 0; j + by < 24000; ++j) e += std::pow (x[j] - y[j + by], 2); return std::sqrt (e / 24000) / rms (x, 0, 24000); };
            // End to end, sound crossing from B to A takes one sample more. Round again would add that up, and holes do not wait for it, so both are off there. TIDY UP stops the join leaking.
            const double d = std::max (apart (a.l, b.l, late), apart (a.r, b.r, late)); check (d < 0.01, "swapped hoses match swapped settings, difference", d);
            Params f = p; f.flip = true; const auto c = play (f, in); f.tidy = p.tidy = 0.35f; const auto a2 = play (p, in); const auto c2 = play (f, in); if (i == 2) std::printf ("         with a leaky join: %.0f%%\n", 100 * apart (a2.l, c2.l, 0)); std::printf ("         swapping changes the sound by %.0f%%\n", 100 * std::max (apart (a.l, c.l, 0), apart (a.r, c.r, 0)));
        }
    }
    { // cut to a note: ring it and see what comes out, in cents
        double worst = 0, quiet = 1e9;
        for (double sr : { 44100.0, 96000.0 }) for (int t = 0; t < 9; ++t) for (double hz : { 55.0, 110.0, 220.0, 440.0, 880.0 })
        {
            Params p; p.mix = 1; p.plumbing = Plumbing::oneHose; p.tidy = 1; auto& h = p.hose[0]; h.type = t; h.sock = 0; h.speaker = 13; h.mic = 2; h.hz = (float) hz; h.metres = (float) (soundSpeed (t, Fill::air, 20) / (2 * hz));
            std::vector<float> in ((size_t) sr, 0.0f); Noise z; for (size_t i = 0; i < 400; ++i) in[i] = 0.4f * z.next();
            const auto o = play (p, in, sr); const size_t from = (size_t) (0.1 * sr); double best = 0, at = 0;
            const std::vector<float> ring (o.l.begin() + (long) from, o.l.begin() + (long) from + (long) (0.5 * sr));
            for (double c = -60; c <= 60; c += 4) { double e = 0; for (int k = 1; k <= 6 && k * hz < 3000; ++k) e += tone (ring, k * hz * std::pow (2, c / 1200), 0, sr);   // narrow hoses leave out the lowest partials, as small speakers do
                if (e > best) { best = e; at = c; } }
            if (std::abs (at) > 12) std::printf ("         %s %.0f Hz is %.0f cents off\n", typeOf (t).name, hz, at);
            worst = std::max (worst, std::abs (at)); if (hz > 100) quiet = std::min (quiet, best);
        }
        check (worst <= 12, "notes are in tune in every hose, worst cents", worst); check (quiet > 1e-4, "and can be heard ringing, quietest", quiet);
    }
    { // the boot lands on the beat, wherever the song is
        Params p; p.mix = 1; p.plumbing = Plumbing::oneHose; p.hose[0].type = 1; p.hose[0].metres = 0.4f; p.hose[0].sock = 1; p.bpm = 120; p.bootBeats = 0.5;
        Engine e; e.prepare (48000); const auto in = hissy (48000); std::vector<float> l (48000), r (48000); double shut = 0, open = 0;
        for (size_t i = 0; i < 48000; i += 200) { p.beat = 7.0 + (double) i / 24000; e.process (&in[i], &in[i], &l[i], &r[i], 200, p); }
        for (int b = 0; b < 4; ++b) { shut += rms (l, (size_t) (b * 12000 + 3000), (size_t) (b * 12000 + 5000)) / 4; open += rms (l, (size_t) (b * 12000 + 8000), (size_t) (b * 12000 + 11500)) / 4; }
        check (open > 20 * shut, "the boot stomps in time, open over shut", open / std::max (1e-9, shut));
    }
    { // a hole lets sound out where it was poked
        Params p = base; p.plumbing = Plumbing::oneHose; auto& h = p.hose[0]; h.metres = 34.32f; h.holes = 1; h.bore = 4; double off = 0;
        for (float at : { 0.2f, 0.45f, 0.8f }) { h.holeAt[0] = at; const auto o = play (p, click (4000)); size_t first = 0; while (first < 3999 && std::abs (o.l[first]) < 1e-4f) ++first; off = std::max (off, std::abs ((double) first / 48 - 100 * at)); }
        check (off < 1.5, "holes sound where they were poked, worst ms off", off);
        Engine e; e.prepare (48000); std::vector<float> l (96000), r (96000); Biquad a, b, c; a.highpass (6000, 48000); b = c = a; double worst = 0;
        for (size_t i = 0; i < 96000; i += 256) { h.holeAt[0] = std::clamp ((float) i / 96000, 0.1f, 0.9f); std::vector<float> x (256); for (size_t j = 0; j < 256; ++j) x[j] = 0.25f * (float) std::sin (2 * kPi * 200 * (double) (i + j) / 48000); const int n = (int) std::min<size_t> (256, 96000 - i); e.process (x.data(), x.data(), &l[i], &r[i], n, p); }
        for (size_t i = 0; i < l.size(); ++i) { const double y = std::abs (c.process (b.process (a.process (l[i] - r[i])))); if (i > 24000) worst = std::max (worst, y); }
        check (20 * std::log10 (worst + 1e-9) < -55, "dragging a hole along makes no clicks, dB", 20 * std::log10 (worst + 1e-9));
    }
    { // the garden
        const char* names[] { "fine", "rain", "storm", "night" };
        for (int w = 0; w < 4; ++w)
        {
            Params p; p.mix = 1; p.garden = 1; p.weather = w; const auto o = play (p, std::vector<float> (48000 * 12, 0.0f)); const double level = 20 * std::log10 (rms (o.l, 48000, 48000 * 12));
            std::printf ("         %-6s on its own %.1f dB, peak %.2f\n", names[w], level, peakOf (o.l)); check (level > -50 && level < -18 && peakOf (o.l) < 1.6, "weather is there, and not too much", level);
            auto in = click (48000 * 3); for (size_t i = 0; i < 2000; ++i) in[i] = 0.4f * std::sin ((float) i * 0.08f); const auto wetter = play (p, in), alone = play (p, std::vector<float> (48000 * 3, 0.0f)); p.garden = 0; const auto dry = play (p, in);
            std::vector<float> only (wetter.l); for (size_t i = 0; i < only.size(); ++i) only[i] -= alone.l[i];   // the weather is the same each time, so this leaves the bounces
            const double early = rms (only, 6000, 12000), late = rms (only, 96000, 144000), was = rms (dry.l, 6000, 12000);
            std::printf ("         bounces %.4f, without %.4f, two seconds later %.6f\n", early, was, late); if (w != 2) check (early > 1.5 * was && late < early * 0.1, "the garden bounces, then dies away", late / early);
        }
        Params p; p.mix = 1; p.garden = 0; p.weather = 2; check (peakOf (play (p, std::vector<float> (96000, 0.0f)).l) == 0, "GARDEN at 0 is silent in any weather");
    }
    { // silence in, silence out, whatever it is full of
        double worst = 0; for (int i = 0; i < 12; ++i) { Params p = base; for (auto& h_ : p.hose) h_.fill = (Fill) i; worst = std::max (worst, peakOf (play (p, std::vector<float> (48000, 0.0f)).l)); } check (worst < 1e-6, "fillings make no noise by themselves", worst);
    }
    { // holes add echoes, not a wall of noise
        double worst = -99;
        for (int t = 0; t < 9; ++t) for (float m : { 5.0f, 70.0f })
        { Params p = base; p.hose[0].type = t; p.hose[0].metres = m; const double shut = rms (play (p, hissy (48000)).l, 24000, 48000); p.hose[0].holes = 8; worst = std::max (worst, 20 * std::log10 (rms (play (p, hissy (48000)).l, 24000, 48000) / shut)); }
        check (worst < 6, "eight holes add less than 6 dB, worst", worst);
    }
    { // round again: decays below 100%, does not blow up above
        Params p = base; p.again = 0.7f; auto in = click (48000 * 6); for (size_t i = 0; i < 2400; ++i) in[i] = 0.4f * std::sin ((float) i * 0.1f);
        for (int t = 0; t < 9; ++t) { p.hose[0].type = t; const auto o = play (p, in); if (peakOf (o.l, 48000 * 5) > 0.01) check (false, typeOf (t).name, peakOf (o.l, 48000 * 5)); }
        check (true, "round again at 70% dies away in every hose");
        { Params f = p; f.hose[0].type = 0; for (int i = 0; i < 12; ++i) { for (auto& h_ : f.hose) h_.fill = (Fill) i; const auto o = play (f, in); if (peakOf (o.l, 48000 * 5) > 0.02) check (false, fillings()[(size_t) i].name, peakOf (o.l, 48000 * 5)); } check (true, "and with every filling"); }
        p.again = 1.1f; p.driveDb = 30; const auto o = play (p, in); check (peakOf (o.l) < 3, "round again at 110% stays bounded", peakOf (o.l)); check (rms (o.l, 48000 * 5, 48000 * 6) > 0.01, "and keeps going by itself, level", rms (o.l, 48000 * 5, 48000 * 6));
    }
    { // abuse: random everything, changing constantly, at several rates
        Noise z; auto u = [&] { return std::abs (z.next()); }; double worst = 0;
        for (double sr : { 44100.0, 48000.0, 96000.0, 192000.0 })
        {
            Engine e; e.prepare (sr); std::vector<float> in = hissy (512, 0.9f), l (512), r (512); Params p;
            for (int b = 0; b < 1500; ++b)
            {
                if (b % 5 == 0)
                {
                    for (auto& h : p.hose) { h.type = (int) (u() * 8.99f); h.metres = 0.3f + 1609.0f * u() * u() * u(); h.bore = 0.25f + 3.75f * u(); h.sock = u(); h.kink = u(); h.kinkAt = u(); h.holes = (int) (u() * 8.99f); h.speaker = (int) (u() * 13.99f); h.mic = (int) (u() * 13.99f); }
                    p.plumbing = (Plumbing) (int) (u() * 4.99f); for (auto& h_ : p.hose) h_.fill = (Fill) (int) (u() * 11.99f); p.flip = u() > 0.5f; p.weather = (int) (u() * 3.99f); p.bootBeats = u() > 0.7f ? 0.25 : 0; for (auto& h : p.hose) { h.hz = u() > 0.7f ? 30 + 900 * u() : 0; if (h.hz > 0) h.metres = (float) (soundSpeed (h.type, h.fill, p.tempC) / (2 * h.hz)); for (auto& a : h.holeAt) a = u(); }
                    p.tempC = -10 + 60 * u(); p.driveDb = 30 * u(); p.again = 1.1f * u(); p.wiggle = u(); p.wiggleHz = 8 * u(); p.tidy = u(); p.garden = u(); p.stomp = u() > 0.8f; p.mix = 1;
                }
                e.process (in.data(), in.data(), l.data(), r.data(), 1 + (int) (u() * 511), p);
                worst = std::max ({ worst, peakOf (l), peakOf (r) });
            }
        }
        check (worst < 3, "random abuse never blows up, peak", worst);
    }
    {
        Params p; p.hose[0].type = p.hose[1].type = 4; p.hose[0].holes = p.hose[1].holes = 8; p.wiggle = 0.5f; p.again = 0.5f; for (auto& h_ : p.hose) h_.fill = Fill::lemonade;
        const auto in = hissy (480000); const auto t0 = std::chrono::steady_clock::now(); play (p, in);
        const double s = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count(); check (s < 1.0, "CPU, worst case, % of one core", s * 10);
    }
    std::printf ("\n%s\n", failures ? "SOMETHING LEAKS" : "watertight"); return failures;
}
