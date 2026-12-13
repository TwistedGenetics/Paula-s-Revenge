// Paula's Revenge - (Test Build 6, WP15) the built-in effects' cost with SMOOTH FX MOVES off and on, and the factory libraries'
// memory and search time. Measurements, not a test.
//
//   prv_fx_cost_study [runs]   exit 1 only if an invariant of the measurement fails (an output not finite, a library empty)
//
// Each built-in effect alone (makeEffect, as the mixer runs it): 4 s of a noisy chord through it at 44.1 / 48 / 96 / 192 kHz in
// blocks of 256 (and 64 at 48 kHz), every continuous control that a route or lane can move (not a MODE / TYPE / ALGO choice, not
// a switch) given a new value each block - the worst case D3 smooths. Wall time, the best of `runs` (default 3), as microseconds
// per block and as a share of the block's real time; "on / off" is SMOOTH FX MOVES' own cost. Environment-sensitive: run with
// nothing else compiling; a native run (the "profile" tests) is the one that counts, not this VM's.
// The libraries: the presets' memory (their strings, values and rows, counted), the first call's time (built on first use),
// and the browser's search (every preset's name, style and description against a word) per keystroke.

#include <JuceHeader.h>
#include "../Source/engine/Effects.h"
#include "../Source/engine/MixerTypes.h"
#include "../Source/engine/FxLibrary.h"
#include "../Source/engine/FactoryTables.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

using namespace prv;

namespace
{
int failures = 0;
void check (bool ok, const char* what) { if (! ok) { ++failures; std::printf ("  ** INVARIANT FAILED: %s\n", what); } }

bool moves (FxType t, int i)
{
    const auto& ps = fxParams (t);
    if (i >= (int) ps.size() || ! ps[(size_t) i].target() || ps[(size_t) i].toggle) return false;
    const auto& nm = ps[(size_t) i].name;
    for (const char* skip : { "MODE", "MODEL", "TYPE", "SPRINGS", "TAPS", "ALGO", "SYNC", "CARRIER", "DETECT", "FREEZE" })
        if (nm.find (skip) != std::string::npos) return false;
    return true;
}

// one render; returns microseconds, and whether every sample was finite
double renderOnce (FxType t, double sr, int block, bool enhanced, bool& finite)
{
    auto fx = makeEffect (t);
    fx->prepare (sr);
    fx->setEnhanced (enhanced);
    FxSlot slot; initFxSlot (slot, t);
    float p[kFxParams];
    std::copy (slot.p, slot.p + kFxParams, p);
    const int total = (int) (sr * 4.0);
    std::vector<float> L ((size_t) block), R ((size_t) block);
    uint32_t rng = 777u;
    double ph[3] = { 0, 0, 0 };
    const double hz[3] = { 110.0, 164.8, 220.0 };
    float peak = 0.0f;
    finite = true;
    const auto t0 = std::chrono::steady_clock::now();
    int done = 0, blk = 0;
    while (done < total)
    {
        const int n = std::min (block, total - done);
        const float sweep = (float) (0.5 + 0.45 * std::sin (2.0 * 3.141592653589793 * 3.0 * done / sr));
        const float step = (blk / 3) % 4 == 0 ? 0.9f : (blk / 3) % 4 == 2 ? 0.2f : 0.55f;
        for (int i = 0; i < kFxParams; ++i) if (moves (t, i)) p[i] = (i % 2 == 0) ? 0.25f + 0.5f * sweep : 0.2f + 0.6f * step;
        for (int i = 0; i < n; ++i)
        {
            rng = rng * 1664525u + 1013904223u;
            float s = 0.05f * ((float) (rng >> 9) / 4194304.0f - 1.0f);
            for (int k = 0; k < 3; ++k) { s += 0.12f * (float) std::sin (ph[k]); ph[k] += 2.0 * 3.141592653589793 * hz[k] / sr; }
            L[(size_t) i] = s; R[(size_t) i] = 0.9f * s;
        }
        fx->process (L.data(), R.data(), n, p, 120.0);
        for (int i = 0; i < n; ++i) { if (! std::isfinite (L[(size_t) i]) || ! std::isfinite (R[(size_t) i])) finite = false; peak = std::max (peak, std::abs (L[(size_t) i])); }
        done += n; ++blk;
    }
    const auto t1 = std::chrono::steady_clock::now();
    (void) peak;
    return std::chrono::duration<double, std::micro> (t1 - t0).count();
}

size_t strBytes (const std::string& s) { return s.capacity() + sizeof (std::string); }
}

int main (int argc, char** argv)
{
    const int runs = argc > 1 ? std::max (1, std::atoi (argv[1])) : 3;
    std::printf ("== Test Build 6 WP15: the built-in effects' cost, SMOOTH FX MOVES off / on (best of %d; wall time; not native unless the profile run says so)\n", runs);
    struct Cfg { double sr; int block; };
    const Cfg cfgs[] = { { 44100.0, 256 }, { 48000.0, 256 }, { 48000.0, 64 }, { 96000.0, 256 }, { 192000.0, 256 } };
    std::printf ("%-13s", "effect");
    for (const auto& c : cfgs) std::printf (" | %3.0fk/%-3d off  on  on/off", c.sr / 1000.0, c.block);
    std::printf ("\n  (each figure: %% of the block's real time for one effect)\n");
    double worstOn = 0.0, worstRatio = 0.0; std::string worstOnName, worstRatioName;
    for (int ti = 1; ti < (int) FxType::Count; ++ti)
    {
        const auto t = (FxType) ti;
        if (! isBuiltinFx (t)) continue;
        std::printf ("%-13s", fxName (t).c_str());
        for (const auto& c : cfgs)
        {
            double best[2] = { 1e30, 1e30 };
            for (int e = 0; e < 2; ++e)
                for (int r = 0; r < runs; ++r)
                {
                    bool fin = true;
                    best[e] = std::min (best[e], renderOnce (t, c.sr, c.block, e == 1, fin));
                    check (fin, "an effect's output is finite");
                }
            const double realUs = 4.0 * 1e6;   // (4 s rendered)
            const double off = 100.0 * best[0] / realUs, on = 100.0 * best[1] / realUs, ratio = best[1] / std::max (1e-9, best[0]);
            std::printf (" | %13.3f %5.3f %5.2f", off, on, ratio);
            if (on > worstOn) { worstOn = on; worstOnName = fxName (t) + " at " + std::to_string ((int) (c.sr / 1000)) + "k/" + std::to_string (c.block); }
            if (ratio > worstRatio && best[0] > 2000.0) { worstRatio = ratio; worstRatioName = fxName (t) + " at " + std::to_string ((int) (c.sr / 1000)) + "k/" + std::to_string (c.block); }
        }
        std::printf ("\n");
    }
    std::printf ("the most expensive with it on: %s %.3f %% of real time; the largest on / off ratio (renders over 2 ms): %s x%.2f\n",
                 worstOnName.c_str(), worstOn, worstRatioName.c_str(), worstRatio);

    std::printf ("\n== the factory libraries: memory, first call, the browser's search\n");
    {
        const auto t0 = std::chrono::steady_clock::now();
        const auto& fl = fxLibrary();
        const auto t1 = std::chrono::steady_clock::now();
        const auto& tl = tableFactoryPresets();
        const auto t2 = std::chrono::steady_clock::now();
        check (! fl.empty() && ! tl.empty(), "the libraries are not empty");
        size_t fb = fl.capacity() * sizeof (FxLibraryPreset), mods = 0;
        for (const auto& p : fl)
        {
            fb += strBytes (p.name) + strBytes (p.category) + strBytes (p.description) - 3 * sizeof (std::string) + p.p.capacity() * sizeof (float);
            fb += p.mods.capacity() * sizeof (FxLibraryMod);
            for (const auto& m : p.mods) { ++mods; fb += m.p.capacity() * sizeof (m.p[0]) + m.steps.capacity() * sizeof (float) + m.routes.capacity() * sizeof (m.routes[0]); }
        }
        size_t tb = tl.capacity() * sizeof (TableFactoryPreset);
        for (const auto& p : tl) tb += p.name.capacity() + p.category.capacity() + p.description.capacity() + p.suits.capacity();
        std::printf ("FX library: %d presets, %d modulators, about %.1f KB; built in %.2f ms on first use\n", (int) fl.size(), (int) mods, fb / 1024.0,
                     std::chrono::duration<double, std::milli> (t1 - t0).count());
        std::printf ("TABLE library: %d tables, about %.1f KB (sizeof one %d bytes); built in %.2f ms on first use\n", (int) tl.size(), tb / 1024.0,
                     (int) sizeof (TableFactoryPreset), std::chrono::duration<double, std::milli> (t2 - t1).count());
        // the browser's search: every preset's name, style and description against a word, case-insensitive (as PresetBrowser)
        auto search = [&] (const char* word, bool fx)
        {
            const juce::String w (word);
            int hits = 0;
            const auto a = std::chrono::steady_clock::now();
            for (int r = 0; r < 20; ++r)
            {
                hits = 0;
                if (fx) { for (const auto& p : fl) if (juce::String (p.name).containsIgnoreCase (w) || juce::String (p.category).containsIgnoreCase (w) || juce::String (p.description).containsIgnoreCase (w)) ++hits; }
                else    { for (const auto& p : tl) if (juce::String (p.name).containsIgnoreCase (w) || juce::String (p.category).containsIgnoreCase (w) || juce::String (p.description).containsIgnoreCase (w)) ++hits; }
            }
            const auto b = std::chrono::steady_clock::now();
            std::printf ("  search \"%s\" in the %s library: %d found, %.3f ms a keystroke\n", word, fx ? "FX" : "TABLE", hits,
                         std::chrono::duration<double, std::milli> (b - a).count() / 20.0);
        };
        search ("dub", true); search ("reverb", true); search ("x", true); search ("arp", false); search ("glide", false);
    }
    std::printf ("\n%s\n", failures == 0 ? "FX COST STUDY: invariants held (measurements only)" : "FX COST STUDY: AN INVARIANT FAILED");
    return failures == 0 ? 0 : 1;
}
