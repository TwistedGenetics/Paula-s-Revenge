// Twisted Tracker - breakbeat slice onset study (Beta 3.1 checkpoint 8, review s5). Measurements, not a test.
//
//   prv_slice_onset_study [outDir]   tables on stdout; with outDir: per-hit CSV, the breaks and level-matched A/B WAVs
//
// Compares the app's automatic slicer (detectSlices, as the BREAK page and slice tools call it) with the same points
// passed through DSP-Lab's round 15 refineSliceOnsets (in the engine, NOT called by the app). Nothing here changes the
// app: saved slice points, manual slicing and CHOPPAGE are untouched; the comparison is for review and listening only.
//
// Material: seven synthetic two-bar breaks at 170 BPM, made here so that every hit's true onset is known to the sample
// (licence-free; no recorded break is used or committed). Each break is built from synthetic kick, snare, hat, ride,
// crash and shaker voices, a few early reflections (a room) and a -70 dBFS noise floor:
//   amen-style   kicks, backbeat snares, ghost snares, eighth rides (an original pattern in the Amen idiom)
//   ghosts       main hits with ghost snares at -20 to -26 dB and quiet hats
//   close        flams (grace notes 10, 15 and 20 ms early), 32nd- and 64th-note snare rolls
//   quiet        kick / snare with shaker sixteenths at -36 dB and hats at -30 dB, hats panned right
//   layered      kick + crash, snare + open hat, kick + snare together, ghosts under a crash tail
//   high-energy  the amen-style pattern driven into saturation (tanh, 9 dB), fast attacks everywhere
//   vintage      the amen-style pattern with two-stage rises (a stick tick or beater click 3-5 ms before the body, the
//                true onset being the tick) and a 5 kHz band limit: the case refineSliceOnsets was written for
// Per hit, for each method: the point found nearest the true onset (within 30 ms), its error, and what it costs:
//   late  (point after the onset): the share of the hit's first 10 ms of energy cut off, and whether its peak is lost
//   early (point before the onset): how long and how loud the material before the hit is (the previous hit's tail)
#include "../Source/engine/Slicer.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <random>
#include <string>
#include <vector>

namespace
{
constexpr double kRate = 44100.0;
constexpr double kPiD = 3.14159265358979323846;
const double kStep = 60.0 / 170.0 / 4.0;          // a sixteenth at 170 BPM: 88.2 ms
const int kSteps = 32;                             // two bars

std::mt19937 rng (20261210);
double noise() { return std::uniform_real_distribution<double> (-1.0, 1.0) (rng); }

using Mono = std::vector<double>;
double fromDbPre (double d) { return std::pow (10.0, d / 20.0); }

Mono kick()
{
    Mono v ((size_t) (0.30 * kRate)); double ph = 0;
    for (size_t i = 0; i < v.size(); ++i)
    {
        const double t = i / kRate; ph += 2 * kPiD * (50.0 + 70.0 * std::exp (-t / 0.03)) / kRate;
        v[i] = std::sin (ph) * std::exp (-t / 0.12) + 0.3 * noise() * std::exp (-t / 0.002);
    }
    return v;
}
Mono snare()
{
    Mono v ((size_t) (0.25 * kRate)); double prev = 0;
    for (size_t i = 0; i < v.size(); ++i)
    {
        const double t = i / kRate, n = noise(), hp = n - prev; prev = n;
        const double env = std::min (1.0, t / 0.0003);
        v[i] = env * (0.5 * std::sin (2 * kPiD * 185.0 * t) * std::exp (-t / 0.05) + (0.56 * hp + 0.24 * n) * std::exp (-t / 0.07));
    }
    return v;
}
Mono hiss (double seconds, double decay, double attack, double gain)
{
    Mono v ((size_t) (seconds * kRate)); double p1 = 0, p2 = 0;
    for (size_t i = 0; i < v.size(); ++i)
    {
        const double t = i / kRate, n = noise(), d1 = n - p1, d2 = d1 - p2; p1 = n; p2 = d1;   // (twice high-passed)
        v[i] = gain * d2 * std::min (1.0, t / std::max (1e-6, attack)) * std::exp (-t / decay);
    }
    return v;
}
Mono hat()    { return hiss (0.10, 0.020, 0.0002, 0.45); }
Mono ohat()   { return hiss (0.40, 0.150, 0.0002, 0.40); }
Mono ride()   { auto v = hiss (0.50, 0.35, 0.0002, 0.25); for (size_t i = 0; i < v.size(); ++i) v[i] += 0.08 * std::sin (2 * kPiD * 4120.0 * i / kRate) * std::exp (-(i / kRate) / 0.3); return v; }
Mono crash()  { return hiss (1.50, 0.90, 0.0005, 0.65); }
Mono shaker() { return hiss (0.08, 0.040, 0.005, 0.5); }
// two-stage rises, as recorded drums often have: a stick tick or beater click (the true onset) a few ms before the body
Mono twoStage (Mono body, double tickDb, double gapMs)
{
    const int gap = (int) (gapMs * 0.001 * kRate);
    Mono v (body.size() + (size_t) gap, 0.0); const auto tick = hiss (0.004, 0.0012, 0.0001, fromDbPre (tickDb));
    for (size_t i = 0; i < tick.size(); ++i) v[i] += tick[i];
    for (size_t i = 0; i < body.size(); ++i) v[i + (size_t) gap] += body[i];
    return v;
}

struct Hit { int at; Mono sound; double gain, panL, panR; bool truth; };
struct Break
{
    std::string name;
    std::vector<int16_t> L, R;
    std::vector<int> truth;                // the true onsets, sorted (hits closer than 1 ms count once)
    std::vector<Mono> own;                 // each true onset's own hit (summed if layered), for the cost measures
    std::vector<double> ownGain;
};

int stepAt (double step) { return (int) std::lround (step * kStep * kRate); }
double fromDb (double d) { return std::pow (10.0, d / 20.0); }

Break render (const std::string& name, std::vector<Hit> hits, double drive = 0.0, double lowpassHz = 0.0)
{
    Break b; b.name = name;
    const int len = stepAt (kSteps) + (int) (0.5 * kRate);
    Mono L ((size_t) len, 0.0), R ((size_t) len, 0.0);
    std::sort (hits.begin(), hits.end(), [] (const Hit& a, const Hit& c) { return a.at < c.at; });
    for (const auto& h : hits)
    {
        for (size_t i = 0; i < h.sound.size() && h.at + (int) i < len; ++i)
        {
            const double x = h.sound[i] * h.gain;
            L[(size_t) h.at + i] += x * h.panL; R[(size_t) h.at + i] += x * h.panR;
        }
        if (! h.truth) continue;
        Mono mine ((size_t) (0.02 * kRate), 0.0);
        for (size_t i = 0; i < mine.size() && i < h.sound.size(); ++i) mine[i] = h.sound[i] * h.gain * 0.5 * (h.panL + h.panR);
        if (! b.truth.empty() && h.at - b.truth.back() < (int) (0.001 * kRate))
            for (size_t i = 0; i < mine.size(); ++i) { const int k = h.at - b.truth.back() + (int) i; if (k < (int) mine.size()) b.own.back()[(size_t) k] += mine[i]; }
        else { b.truth.push_back (h.at); b.own.push_back (mine); }
    }
    // a small room: early reflections at 7, 13, 21 and 29 ms, then a -70 dBFS noise floor
    const int taps[] = { 7, 13, 21, 29 }; const double tg[] = { 0.20, 0.14, 0.10, 0.07 };
    Mono L2 = L, R2 = R;
    for (int k = 0; k < 4; ++k)
    {
        const int d = (int) (taps[k] * 0.001 * kRate);
        for (int i = d; i < len; ++i) { L2[(size_t) i] += tg[k] * R[(size_t) (i - d)]; R2[(size_t) i] += tg[k] * L[(size_t) (i - d)]; }
    }
    if (lowpassHz > 0.0)   // (a record's band limit: a one-pole low-pass twice, on the mix and on each hit's own sound)
    {
        const double a = std::exp (-2.0 * kPiD * lowpassHz / kRate);
        auto lp = [a] (Mono& x) { for (int pass = 0; pass < 2; ++pass) { double y = 0; for (auto& v : x) { y = (1.0 - a) * v + a * y; v = y; } } };
        lp (L2); lp (R2); for (auto& o : b.own) lp (o);
    }
    double pk = 1e-9;
    for (int i = 0; i < len; ++i)
    {
        if (drive > 0.0) { const double g = fromDb (drive); L2[(size_t) i] = std::tanh (g * L2[(size_t) i]); R2[(size_t) i] = std::tanh (g * R2[(size_t) i]); }
        pk = std::max ({ pk, std::abs (L2[(size_t) i]), std::abs (R2[(size_t) i]) });
    }
    const double norm = fromDb (-1.0) / pk;
    b.L.resize ((size_t) len); b.R.resize ((size_t) len);
    for (int i = 0; i < len; ++i)
    {
        b.L[(size_t) i] = (int16_t) std::lround (32767.0 * std::clamp (L2[(size_t) i] * norm + 0.0003 * noise(), -1.0, 1.0));
        b.R[(size_t) i] = (int16_t) std::lround (32767.0 * std::clamp (R2[(size_t) i] * norm + 0.0003 * noise(), -1.0, 1.0));
    }
    for (auto& o : b.own) for (auto& x : o) x *= norm;
    return b;
}

void addAmen (std::vector<Hit>& h, bool ghosts, bool vintage = false)
{
    auto K = [&] { return vintage ? twoStage (kick(), -14.0, 3.0) : kick(); };
    auto S = [&] { return vintage ? twoStage (snare(), -16.0, 5.0) : snare(); };
    // an original two-bar pattern in the Amen idiom: kicks on 1 and the "and", backbeat snares, ghosts around them
    const int k1[] = { 0, 2, 10, 11 }, k2[] = { 0, 2, 10 }, s1[] = { 4, 12 }, s2[] = { 4, 9, 12 }, g1[] = { 7, 9, 15 }, g2[] = { 7, 14 };
    for (int s : k1) h.push_back ({ stepAt (s), K(), 1.0, 1, 1, true });
    for (int s : k2) h.push_back ({ stepAt (16 + s), K(), 1.0, 1, 1, true });
    for (int s : s1) h.push_back ({ stepAt (s), S(), 0.9, 1, 1, true });
    for (int s : s2) h.push_back ({ stepAt (16 + s), S(), 0.9, 1, 1, true });
    if (ghosts)
    {
        for (int s : g1) h.push_back ({ stepAt (s), S(), fromDb (-20), 1, 1, true });
        for (int s : g2) h.push_back ({ stepAt (16 + s), S(), fromDb (-22), 1, 1, true });
    }
    for (int s = 0; s < kSteps; s += 2) h.push_back ({ stepAt (s), ride(), fromDb (-8), 0.8, 1.0, true });
}

std::vector<Break> makeBreaks()
{
    std::vector<Break> out;
    { std::vector<Hit> h; addAmen (h, true); out.push_back (render ("amen-style", h)); }
    {
        std::vector<Hit> h;
        for (int s : { 0, 6, 10, 16, 22, 26 }) h.push_back ({ stepAt (s), kick(), 1.0, 1, 1, true });
        for (int s : { 4, 12, 20, 28 }) h.push_back ({ stepAt (s), snare(), 0.9, 1, 1, true });
        const int gs[] = { 3, 7, 9, 14, 15, 19, 23, 25, 30, 31 };
        for (size_t k = 0; k < std::size (gs); ++k) h.push_back ({ stepAt (gs[k]), snare(), fromDb (-20.0 - 6.0 * (double) (k % 2)), 1, 1, true });
        for (int s = 1; s < kSteps; s += 2) h.push_back ({ stepAt (s), hat(), fromDb (-14), 0.7, 1.0, true });
        out.push_back (render ("ghosts", h));
    }
    {
        std::vector<Hit> h;
        for (int s : { 0, 10, 16, 26 }) h.push_back ({ stepAt (s), kick(), 1.0, 1, 1, true });
        const double grace[] = { 0.010, 0.015, 0.020 };
        int k = 0;
        for (int s : { 4, 12, 20 })   // flams: a grace note (-10 dB) 10, 15, 20 ms before the main stroke
        {
            h.push_back ({ stepAt (s) - (int) (grace[k] * kRate), snare(), fromDb (-10), 1, 1, true });
            h.push_back ({ stepAt (s), snare(), 0.9, 1, 1, true }); ++k;
        }
        for (int j = 0; j < 4; ++j) h.push_back ({ stepAt (6) + stepAt (j * 0.5), snare(), fromDb (-6 - 2 * j), 1, 1, true });    // 32nd roll (44 ms)
        for (int j = 0; j < 8; ++j) h.push_back ({ stepAt (28) + stepAt (j * 0.25), snare(), fromDb (-4 - j), 1, 1, true });   // 64th roll (22 ms)
        out.push_back (render ("close", h));
    }
    {
        std::vector<Hit> h;
        for (int s : { 0, 10, 16, 26 }) h.push_back ({ stepAt (s), kick(), 1.0, 1, 1, true });
        for (int s : { 4, 12, 20, 28 }) h.push_back ({ stepAt (s), snare(), 0.9, 1, 1, true });
        for (int s = 0; s < kSteps; ++s) if (s % 4 != 0) h.push_back ({ stepAt (s), shaker(), fromDb (-36), 0.9, 1.0, true });
        for (int s = 2; s < kSteps; s += 4) h.push_back ({ stepAt (s) + (int) (0.004 * kRate), hat(), fromDb (-30), 0.25, 1.0, true });   // (panned right)
        out.push_back (render ("quiet", h));
    }
    {
        std::vector<Hit> h;
        h.push_back ({ 0, kick(), 1.0, 1, 1, true }); h.push_back ({ 0, crash(), 0.8, 1, 1, true });
        h.push_back ({ stepAt (16), kick(), 1.0, 1, 1, true }); h.push_back ({ stepAt (16), crash(), 0.8, 1, 1, true });
        for (int s : { 4, 12, 20, 28 }) { h.push_back ({ stepAt (s), snare(), 0.9, 1, 1, true }); h.push_back ({ stepAt (s), ohat(), fromDb (-6), 0.8, 1, true }); }
        for (int s : { 8, 24 }) { h.push_back ({ stepAt (s), kick(), 1.0, 1, 1, true }); h.push_back ({ stepAt (s), snare(), 0.8, 1, 1, true }); }
        for (int s : { 2, 6, 7, 18, 22, 23 }) h.push_back ({ stepAt (s), snare(), fromDb (-22), 1, 1, true });   // ghosts under the crash tail
        for (int s : { 10, 14, 26, 30 }) h.push_back ({ stepAt (s), kick(), 0.9, 1, 1, true });
        out.push_back (render ("layered", h));
    }
    { std::vector<Hit> h; addAmen (h, true); out.push_back (render ("high-energy", h, 9.0)); }
    { std::vector<Hit> h; addAmen (h, true, true); out.push_back (render ("vintage", h, 0.0, 5000.0)); }
    return out;
}

struct HitResult { int point = -1; double errMs = 0, lostPct = 0, preMs = 0, preDb = -120; bool peakLost = false; };

// one point to one hit: the closest pairs (within 25 ms) first, each point and each hit used once
std::vector<int> match (const Break& b, const std::vector<int>& pts)
{
    struct Pair { int d; size_t k, j; };
    std::vector<Pair> pairs;
    const int win = (int) (0.025 * kRate);
    for (size_t k = 0; k < b.truth.size(); ++k)
        for (size_t j = 0; j < pts.size(); ++j)
            if (std::abs (pts[j] - b.truth[k]) <= win) pairs.push_back ({ std::abs (pts[j] - b.truth[k]), k, j });
    std::sort (pairs.begin(), pairs.end(), [] (const Pair& x, const Pair& y) { return x.d < y.d || (x.d == y.d && x.k < y.k); });
    std::vector<int> got (b.truth.size(), -1); std::vector<bool> used (pts.size(), false);
    for (const auto& pr : pairs) if (got[pr.k] < 0 && ! used[pr.j]) { got[pr.k] = pts[pr.j]; used[pr.j] = true; }
    return got;
}

HitResult judge (const Break& b, size_t k, int best)
{
    HitResult r;
    const int t = b.truth[k];
    if (best < 0) return r;
    r.point = best; r.errMs = 1000.0 * (best - t) / kRate;
    const auto& o = b.own[k];
    const int n10 = std::min ((int) o.size(), (int) (0.010 * kRate));
    if (best > t)
    {
        double lost = 0, all = 1e-18, pkAll = 0, pkKept = 0;
        for (int i = 0; i < n10; ++i) { all += o[(size_t) i] * o[(size_t) i]; pkAll = std::max (pkAll, std::abs (o[(size_t) i])); }
        for (int i = 0; i < std::min (n10, best - t); ++i) lost += o[(size_t) i] * o[(size_t) i];
        for (int i = std::max (0, best - t); i < n10; ++i) pkKept = std::max (pkKept, std::abs (o[(size_t) i]));
        r.lostPct = 100.0 * lost / all; r.peakLost = pkKept < 0.708 * pkAll;   // (the kept part peaks 3 dB or more below)
    }
    else if (best < t)
    {
        double e = 0, pk = 1e-9;
        for (int i = best; i < t; ++i) e += 0.5 * ((double) b.L[(size_t) i] * b.L[(size_t) i] + (double) b.R[(size_t) i] * b.R[(size_t) i]);
        for (int i = 0; i < n10; ++i) pk = std::max (pk, std::abs (o[(size_t) i]));
        r.preMs = 1000.0 * (t - best) / kRate;
        r.preDb = 20.0 * std::log10 (std::sqrt (e / std::max (1, t - best)) / 32768.0 / pk + 1e-12);
    }
    return r;
}

void writeWav (const std::string& path, const std::vector<int16_t>& L, const std::vector<int16_t>* R)
{
    std::ofstream f (path, std::ios::binary);
    const int ch = R != nullptr ? 2 : 1; const uint32_t bytes = (uint32_t) (L.size() * 2 * (size_t) ch), sr = (uint32_t) kRate;
    auto u32 = [&] (uint32_t v) { f.write ((const char*) &v, 4); }; auto u16 = [&] (uint16_t v) { f.write ((const char*) &v, 2); };
    f.write ("RIFF", 4); u32 (36 + bytes); f.write ("WAVEfmt ", 8); u32 (16); u16 (1); u16 ((uint16_t) ch); u32 (sr);
    u32 (sr * 2 * (uint32_t) ch); u16 ((uint16_t) (2 * ch)); u16 (16); f.write ("data", 4); u32 (bytes);
    for (size_t i = 0; i < L.size(); ++i) { f.write ((const char*) &L[i], 2); if (R != nullptr) f.write ((const char*) &(*R)[i], 2); }
}

// a jungle chop: every truth onset matched by BOTH methods, in one fixed shuffled order, a sixteenth each, played from
// each method's own point (the truth's for the reference). No fade-in (the onset is what is compared); a 2 ms raised-
// cosine fade at each slice's end (the primary release candidate) so that slice-end clicks do not mask the onsets.
std::vector<double> chop (const Break& b, const std::vector<int>& starts, const std::vector<size_t>& order)
{
    const int step = stepAt (1), fade = (int) std::lround (0.002 * kRate);
    std::vector<double> out;
    for (size_t k : order)
        for (int i = 0; i < step; ++i)
        {
            const int s = starts[k] + i;
            double x = s < (int) b.L.size() ? 0.5 * ((double) b.L[(size_t) s] + b.R[(size_t) s]) / 32768.0 : 0.0;
            if (i >= step - fade) x *= 0.5 + 0.5 * std::cos (kPiD * (i - (step - fade) + 1) / fade);
            out.push_back (x);
        }
    return out;
}
} // namespace

int main (int argc, char** argv)
{
    const std::string outDir = argc > 1 ? argv[1] : "";
    const auto breaks = makeBreaks();
    std::FILE* csv = outDir.empty() ? nullptr : std::fopen ((outDir + "/slice_onsets.csv").c_str(), "w");
    if (csv != nullptr) std::fprintf (csv, "break,sensitivity,hit,truth,detect,refine,detect_err_ms,refine_err_ms,detect_lost_pct,refine_lost_pct,detect_pre_ms,refine_pre_ms,detect_pre_db,refine_pre_db\n");
    std::printf ("Slice onset study: detectSlices alone against detectSlices + refineSliceOnsets (DSP-Lab round 15; not used by the app).\n");
    std::printf ("Seven synthetic two-bar breaks at 170 BPM, 44.1 kHz; every true onset known. Errors in ms (+ = the point is inside the hit).\n\n");
    for (float sens : { 0.5f, 0.8f })
    {
        std::printf ("Sensitivity %.1f%s\n", sens, sens == 0.5f ? " (the BREAK page's and slice tools' default)" : " (high, as for ghost notes)");
        std::printf ("  %-12s %4s %5s | %-38s | %-38s | %5s %6s\n", "", "", "", "detectSlices alone", "detectSlices + refineSliceOnsets", "", "");
        std::printf ("  %-12s %4s %5s | %-38s | %-38s | %5s %6s\n", "break", "hits", "found", "in lost(pk) median latest >5e earliest",
                     "in lost(pk) median latest >5e earliest", "moved", "most");
        for (const auto& b : breaks)
        {
            const auto det = prv::detectSlices (b.L, b.R, kRate, sens, 64);
            auto ref = det; prv::refineSliceOnsets (b.L, b.R, kRate, ref);
            int moved = 0; double most = 0;
            for (size_t i = 0; i < det.size(); ++i) if (ref[i] != det[i]) { ++moved; most = std::max (most, 1000.0 * (det[i] - ref[i]) / kRate); }
            struct Sum { int found = 0, inside = 0, lost = 0, peak = 0, early5 = 0; std::vector<double> err; double late = 0, early = 0; } sd, sr;
            std::vector<size_t> both;
            const auto md = match (b, det), mr = match (b, ref);
            for (size_t k = 0; k < b.truth.size(); ++k)
            {
                const auto a = judge (b, k, md[k]), c = judge (b, k, mr[k]);
                for (auto [h, s] : { std::pair { a, &sd }, std::pair { c, &sr } })
                {
                    if (h.point < 0) continue;
                    ++s->found; s->err.push_back (h.errMs);
                    if (h.errMs > 0.5) ++s->inside;
                    if (h.lostPct > 10.0) ++s->lost;
                    if (h.peakLost) ++s->peak;
                    s->late = std::max (s->late, h.errMs); s->early = std::min (s->early, h.errMs);
                    if (h.errMs < -5.0) ++s->early5;
                }
                if (a.point >= 0 && c.point >= 0) both.push_back (k);
                if (csv != nullptr)
                    std::fprintf (csv, "%s,%.1f,%zu,%d,%d,%d,%.3f,%.3f,%.2f,%.2f,%.3f,%.3f,%.1f,%.1f\n", b.name.c_str(), sens, k, b.truth[k], a.point, c.point,
                                  a.errMs, c.errMs, a.lostPct, c.lostPct, a.preMs, c.preMs, a.preDb, c.preDb);
            }
            auto med = [] (std::vector<double> v) { if (v.empty()) return 0.0; std::sort (v.begin(), v.end()); return v[v.size() / 2]; };
            char a[80], c[80];
            std::snprintf (a, sizeof a, "%2d %2d(%2d) %+6.2f %+6.2f %2d %+7.2f", sd.inside, sd.lost, sd.peak, med (sd.err), sd.late, sd.early5, sd.early);
            std::snprintf (c, sizeof c, "%2d %2d(%2d) %+6.2f %+6.2f %2d %+7.2f", sr.inside, sr.lost, sr.peak, med (sr.err), sr.late, sr.early5, sr.early);
            std::printf ("  %-12s %4zu %5d | %-38s | %-38s | %5d %6.2f\n", b.name.c_str(), b.truth.size(), sd.found, a, c, moved, most);
            if (! outDir.empty() && sens == 0.5f)
            {
                writeWav (outDir + "/break_" + b.name + ".wav", b.L, &b.R);
                std::vector<size_t> order = both; std::mt19937 shuffle (170); std::shuffle (order.begin(), order.end(), shuffle);
                if (order.size() > 32) order.resize (32);
                std::vector<int> tP (b.truth.size()), dP (b.truth.size()), rP (b.truth.size());
                for (size_t k : both) { tP[k] = b.truth[k]; dP[k] = md[k]; rP[k] = mr[k]; }
                const auto xd = chop (b, dP, order), xr = chop (b, rP, order), xt = chop (b, tP, order);
                // level-matched: each to the same RMS (-20 dBFS), then all three by the same factor if any would clip
                auto rms = [] (const std::vector<double>& x) { double e = 0; for (double v : x) e += v * v; return std::sqrt (e / std::max<size_t> (1, x.size())); };
                auto pk = [] (const std::vector<double>& x) { double m = 0; for (double v : x) m = std::max (m, std::abs (v)); return m; };
                const double target = fromDb (-20.0), gd = target / rms (xd), gr = target / rms (xr), gt = target / rms (xt);
                const double trim = std::min (1.0, fromDb (-1.0) / std::max ({ pk (xd) * gd, pk (xr) * gr, pk (xt) * gt }));
                auto to16 = [] (const std::vector<double>& x, double g) { std::vector<int16_t> o (x.size()); for (size_t i = 0; i < x.size(); ++i) o[i] = (int16_t) std::lround (32767.0 * std::clamp (x[i] * g, -1.0, 1.0)); return o; };
                writeWav (outDir + "/chop_" + b.name + "_A_detect.wav", to16 (xd, gd * trim), nullptr);
                writeWav (outDir + "/chop_" + b.name + "_B_refine.wav", to16 (xr, gr * trim), nullptr);
                writeWav (outDir + "/chop_" + b.name + "_ref_truth.wav", to16 (xt, gt * trim), nullptr);
            }
        }
        std::printf ("\n");
    }
    std::printf ("Columns: hits = true onsets; found = hits matched one-to-one by a point within 25 ms (refine never adds or removes\n"
                 "a point); in = points more than 0.5 ms after their onset (inside the hit); lost = hits losing more than 10%% of their first\n"
                 "10 ms of energy, (pk) = of those, the kept part peaks 3 dB or more lower; median, latest, earliest = point minus onset (ms);\n"
                 ">5e = points more than 5 ms early (the hit then sounds that late on the grid, after the previous hit's tail);\n"
                 "moved = points refine moved; most = its furthest move (ms, always earlier).\n");
    if (csv != nullptr) std::fclose (csv);
    return 0;
}
