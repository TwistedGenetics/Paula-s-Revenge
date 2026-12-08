// PB-005 / PB-006 (unwanted clicking in the 808 / 909): measurements, and the regression check.
//   prv_drum_click_test            one table per machine; exit 1 if a re-hit makes a jump the drum's own attack doesn't
//   prv_drum_click_test wav DIR    also writes each drum's first hit and worst re-hit (for listening)
//   prv_drum_click_test study [DIR] the validation asked for at Beta 3 checkpoint 1: rolls (16ths down to a 1 ms buzz), the
//                                  re-hit's attack against the drum's own, the low end, hit-to-hit evenness, and the cost -
//                                  for the re-hit as it was (HARD), the correction (TAIL 3 ms), DSP-Lab's experiment
//                                  (TAIL 2 ms) and envelope smoothing (RAMP). DIR: the rolls as WAVs, for listening.
// The default run also holds DSP-Lab's hand-off check (PRODUCT_TEST_TWISTED_TRACKER_01, section 6): eight hits 88.2 ms
// apart, the largest step within 16 samples of each repeated hit over the same at the first: below 3 for kick and toms,
// on both machines - here across the four presets, DRIVE 0 / 50 / 100, and 44.1 / 48 / 96 kHz - and: no allocation in a
// roll, the same output whatever the block size.
// For each drum: one hit (its own attack: the largest sample-to-sample step in the first 3 ms - the sound the drum is meant
// to make), then the same drum hit again while it still rings, at several moments (so the re-hit lands on different parts of
// the wave). A re-hit's step is read in the 1 ms around it. "Added" is the step the re-hit makes beyond the drum's own
// attack: an edge that isn't part of the sound.
#include <JuceHeader.h>
#include "engine/DrumSynth.h"
#include <cstdio>
#include <vector>
#include <cmath>
#include <atomic>
#include <chrono>
#include <cstdlib>
#include <new>

using namespace prv;

// (every operator new while `tracking` is on is counted: the re-hit path must not allocate)
static std::atomic<int> allocations { 0 };
static thread_local bool tracking = false;
void* operator new (std::size_t n) { if (tracking) allocations.fetch_add (1); if (void* p = std::malloc (n ? n : 1)) return p; throw std::bad_alloc(); }
void* operator new[] (std::size_t n) { return operator new (n); }
void operator delete (void* p) noexcept { std::free (p); }
void operator delete[] (void* p) noexcept { std::free (p); }
void operator delete (void* p, std::size_t) noexcept { std::free (p); }
void operator delete[] (void* p, std::size_t) noexcept { std::free (p); }

struct Cfg
{
    DrumSynth::Rehit mode = DrumSynth::Rehit::Tail; double ms = 3.0;
    double sr = 48000.0; int block = 128; int preset = 0; float drive = -1; float decay = -1;
};
static std::vector<float> renderCfg (const Cfg& c, bool is909, int slot, const std::vector<double>& hitsSec, double seconds, int vel = 127)
{
    DrumSynth d (is909);
    d.prepare (c.sr, c.block);
    auto vals = drumPreset (is909, c.preset);
    if (c.drive >= 0) vals[(size_t) drumOutParam (is909, drums::OutDrive)] = c.drive;
    if (c.decay >= 0) vals[(size_t) drumParam (is909, slot, drums::Decay)] = c.decay;
    d.setValues (vals);
    d.setRehitStudy (c.mode, c.ms);
    const int total = (int) (seconds * c.sr);
    std::vector<float> out, l ((size_t) c.block), r ((size_t) c.block);
    out.reserve ((size_t) total + (size_t) c.block);
    for (int pos = 0; pos < total; pos += c.block)
    {
        for (double h : hitsSec) { const int at = (int) std::llround (h * c.sr); if (at >= pos && at < pos + c.block) d.noteOn (60 + slot, vel, at - pos); }
        std::fill (l.begin(), l.end(), 0.0f); std::fill (r.begin(), r.end(), 0.0f);
        d.render (l.data(), r.data(), c.block);
        for (int i = 0; i < c.block; ++i) out.push_back (0.5f * (l[(size_t) i] + r[(size_t) i]));
    }
    out.resize ((size_t) total);
    return out;
}

static std::vector<float> render (bool is909, int slot, const std::vector<double>& hitsSec, double seconds, int vel = 127)
{
    DrumSynth d (is909);
    const double sr = 48000.0; const int block = 128;
    d.prepare (sr, block);
    d.setValues (drumPreset (is909, 0));
    const int total = (int) (seconds * sr);
    std::vector<float> out, l ((size_t) block), r ((size_t) block);
    for (int pos = 0; pos < total; pos += block)
    {
        for (double h : hitsSec) { const int at = (int) std::llround (h * sr); if (at >= pos && at < pos + block) d.noteOn (60 + slot, vel, at - pos); }
        std::fill (l.begin(), l.end(), 0.0f); std::fill (r.begin(), r.end(), 0.0f);
        d.render (l.data(), r.data(), block);
        for (int i = 0; i < block; ++i) out.push_back (0.5f * (l[(size_t) i] + r[(size_t) i]));
    }
    return out;
}
static float stepIn (const std::vector<float>& y, int from, int to)
{
    float m = 0;
    for (int i = std::max (1, from); i < std::min ((int) y.size(), to); ++i) m = std::max (m, std::abs (y[(size_t) i] - y[(size_t) i - 1]));
    return m;
}
static void wav (const juce::File& f, const std::vector<float>& y)
{
    f.deleteFile();
    if (auto os = f.createOutputStream())
        if (auto w = std::unique_ptr<juce::AudioFormatWriter> (juce::WavAudioFormat().createWriterFor (os.release(), 48000.0, 1, 24, {}, 0)))
        { const float* p = y.data(); w->writeFromFloatArrays (&p, 1, (int) y.size()); }
}

static bool isRinging (drums::Kind k) { return k == drums::Kick || k == drums::LowTom || k == drums::MidTom || k == drums::HiTom || k == drums::Rim; }
static std::vector<double> roll (double gapSec, int hits) { std::vector<double> h; for (int i = 0; i < hits; ++i) h.push_back (0.01 + gapSec * i); return h; }
// DSP-Lab's measure: the largest step within 16 samples of each repeated hit, over the same at the first hit
static float handOffRatio (const std::vector<float>& y, const std::vector<double>& hits, double sr)
{
    const int lat = kDecimatorLatency;
    auto at = [&] (double h) { const int i = (int) std::llround (h * sr) + lat; return stepIn (y, i - 16, i + 17); };
    const float first = std::max (1.0e-9f, at (hits[0]));
    float worst = 0;
    for (size_t i = 1; i < hits.size(); ++i) worst = std::max (worst, at (hits[i]));
    return worst / first;
}
// the level below 150 Hz (two biquads, a 4th-order Butterworth low-pass), RMS, dB
static double lowDb (const std::vector<float>& y, double sr)
{
    std::vector<double> x (y.begin(), y.end());
    for (double q : { 0.5412, 1.3066 })
    {
        const double w = 2.0 * 3.141592653589793 * 150.0 / sr, al = std::sin (w) / (2.0 * q), c = std::cos (w), a0 = 1.0 + al;
        const double b0 = (1.0 - c) * 0.5 / a0, b1 = (1.0 - c) / a0, b2 = b0, a1 = -2.0 * c / a0, a2 = (1.0 - al) / a0;
        double x1 = 0, x2 = 0, y1 = 0, y2 = 0;
        for (auto& v : x) { const double o = b0 * v + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2; x2 = x1; x1 = v; y2 = y1; y1 = o; v = o; }
    }
    double e = 0; for (double v : x) e += v * v;
    return 10.0 * std::log10 (std::max (1.0e-20, e / (double) x.size()));
}
static double peakDb (const std::vector<float>& y) { float m = 0; for (float v : y) m = std::max (m, std::abs (v)); return 20.0 * std::log10 (std::max (1.0e-9f, m)); }

// DSP-Lab's hand-off check, and the two real-time checks. Returns the number of failures.
static int handOffChecks()
{
    int bad = 0, n = 0; float worstAll = 0; std::string worstWhere;
    for (bool is909 : { false, true })
        for (int slot = 0; slot < drumSlots (is909); ++slot)
        {
            const auto k = drumKind (is909, slot);
            if (! (k == drums::Kick || k == drums::LowTom || k == drums::MidTom || k == drums::HiTom)) continue;
            for (double sr : { 44100.0, 48000.0, 96000.0 })
                for (int preset = 0; preset < kDrumPresets; ++preset)
                    for (float drive : { 0.0f, 50.0f, 100.0f })
                    {
                        Cfg c; c.sr = sr; c.preset = preset; c.drive = drive;
                        const auto hits = roll (0.0882, 8);
                        const float r = handOffRatio (renderCfg (c, is909, slot, hits, 0.8), hits, sr);
                        ++n;
                        if (r > worstAll) { worstAll = r; worstWhere = std::string (is909 ? "909 " : "808 ") + drumName (is909, slot) + ", " + drumPresetName (is909, preset) + ", drive " + std::to_string ((int) drive) + ", " + std::to_string ((int) sr) + " Hz"; }
                        if (r >= 3.0f) { ++bad; std::printf ("  HAND-OFF CHECK FAILED %.1fx: %s %s preset %d drive %.0f %.0f Hz\n", (double) r, is909 ? "909" : "808", drumName (is909, slot), preset, (double) drive, sr); }
                    }
        }
    std::printf ("DSP-Lab hand-off check (8 hits 88.2 ms apart; repeated-hit step / first-hit step < 3): %d cases, worst %.2fx (%s)\n", n, (double) worstAll, worstWhere.c_str());
    {   // (the checkpoint 3 proposal, TAIL FIT: the same check - reported, not part of the pass / fail)
        float w2 = 0; std::string where2; int n2 = 0, over = 0;
        for (bool is909 : { false, true })
            for (int slot = 0; slot < drumSlots (is909); ++slot)
            {
                const auto k = drumKind (is909, slot);
                if (! (k == drums::Kick || k == drums::LowTom || k == drums::MidTom || k == drums::HiTom)) continue;
                for (double sr : { 44100.0, 48000.0, 96000.0 })
                    for (int preset = 0; preset < kDrumPresets; ++preset)
                        for (float drive : { 0.0f, 50.0f, 100.0f })
                        {
                            Cfg c; c.sr = sr; c.preset = preset; c.drive = drive; c.mode = DrumSynth::Rehit::TailFit;
                            const auto hits = roll (0.0882, 8);
                            const float r = handOffRatio (renderCfg (c, is909, slot, hits, 0.8), hits, sr);
                            ++n2; if (r >= 3.0f) ++over;
                            if (r > w2) { w2 = r; where2 = std::string (is909 ? "909 " : "808 ") + drumName (is909, slot) + ", " + drumPresetName (is909, preset) + ", drive " + std::to_string ((int) drive) + ", " + std::to_string ((int) sr) + " Hz"; }
                        }
            }
        std::printf ("  (proposal TAIL FIT, per-drum fades, same check: %d cases, worst %.2fx (%s), %d at 3x or over)\n", n2, (double) w2, where2.c_str(), over);
    }

    // hits closer together than the fade, and the same drum hit twice at one instant while it rings (two tracks, one line):
    // no edge beyond the drum's own attack (found by the study: one fading ring per drum was not enough)
    {
        int n2 = 0; float worst = 0; std::string where;
        for (bool is909 : { false, true })
            for (int slot = 0; slot < drumSlots (is909); ++slot)
            {
                if (! isRinging (drumKind (is909, slot))) continue;
                Cfg c;
                const auto single = renderCfg (c, is909, slot, { 0.01 }, 0.3);
                const int h0 = (int) (0.01 * 48000) + kDecimatorLatency;
                const float attack = std::max (1.0e-9f, stepIn (single, h0 - 8, h0 + 144));
                struct Pat { const char* name; std::vector<double> hits; };
                const Pat pats[] = { { "2 ms roll", roll (0.002, 16) }, { "1 ms roll", roll (0.001, 16) }, { "0.8 ms roll", roll (0.0008, 16) },
                                     { "twice at once, ringing", { 0.01, 0.0722, 0.0722 } }, { "three times at once, ringing", { 0.01, 0.0563, 0.0563, 0.0563 } },
                                     { "flam 1.5 ms, ringing", { 0.01, 0.0722, 0.0737 } } };
                for (auto& p : pats)
                {
                    const auto y = renderCfg (c, is909, slot, p.hits, 0.3);
                    float s = 0;
                    for (size_t i = 1; i < p.hits.size(); ++i) { const int h = (int) std::llround (p.hits[i] * 48000) + kDecimatorLatency; s = std::max (s, stepIn (y, h - 24, h + 24)); }
                    const float ratio = s / attack; ++n2;
                    if (ratio > worst) { worst = ratio; where = std::string (is909 ? "909 " : "808 ") + drumName (is909, slot) + ", " + p.name; }
                    if (ratio >= 3.0f && s - attack > 0.02f) { ++bad; std::printf ("  CLOSE HITS CLICK %.1fx: %s %s, %s\n", (double) ratio, is909 ? "909" : "808", drumName (is909, slot), p.name); }
                }
            }
        std::printf ("close hits (2 / 1 / 0.8 ms rolls, flam, the same drum two and three times at one instant): %d cases, worst %.2fx its own attack (%s)\n", n2, (double) worst, where.c_str());
    }
    // no allocation: every drum rolled at 5 ms, both machines
    for (bool is909 : { false, true })
    {
        DrumSynth d (is909); d.prepare (48000.0, 128); d.setValues (drumPreset (is909, 0));
        std::vector<float> l (128), r (128);
        d.noteOn (60, 127, 0); d.render (l.data(), r.data(), 128);   // (warm)
        allocations = 0; tracking = true;
        for (int b = 0; b < 3000; ++b)
        {
            if (b % 2 == 0) for (int slot = 0; slot < drumSlots (is909); ++slot) d.noteOn (60 + slot, 60 + (b * 7 + slot * 13) % 68, (b * 31 + slot * 17) % 128);
            if (b % 500 == 499) d.allNotesOff (64);
            d.render (l.data(), r.data(), 128);
        }
        tracking = false;
        const int a = allocations.load();
        if (a != 0) ++bad;
        std::printf ("%s: 8 s of every drum rolled at 5.3 ms, all notes off six times: %d allocations%s\n", is909 ? "909" : "808", a, a ? "  FAILED" : "");
    }
    // the same output whatever the block size (a hit lands on its sample, wherever the block's edge is)
    for (bool is909 : { false, true })
        for (int slot = 0; slot < drumSlots (is909); ++slot)
        {
            if (! isRinging (drumKind (is909, slot))) continue;
            const auto hits = roll (0.0217, 12);
            Cfg a; a.block = 128; Cfg b; b.block = 32; Cfg c; c.block = 1024;
            const auto ya = renderCfg (a, is909, slot, hits, 0.5), yb = renderCfg (b, is909, slot, hits, 0.5), yc = renderCfg (c, is909, slot, hits, 0.5);
            float dmax = 0;
            for (size_t i = 0; i < ya.size(); ++i) dmax = std::max ({ dmax, std::abs (ya[i] - yb[i]), std::abs (ya[i] - yc[i]) });
            if (dmax > 1.0e-6f) { ++bad; std::printf ("  BLOCK SIZE CHANGES THE ROLL: %s %s, difference %g\n", is909 ? "909" : "808", drumName (is909, slot), (double) dmax); }
        }
    std::printf ("rolls rendered in blocks of 32, 128 and 1024: %s\n", bad ? "see above" : "the same");
    return bad;
}

struct Mode { const char* name; DrumSynth::Rehit m; double ms; };
static const Mode kModes[] = { { "HARD (was)", DrumSynth::Rehit::Hard, 3 }, { "TAIL 3 ms", DrumSynth::Rehit::Tail, 3 }, { "TAIL 2 ms", DrumSynth::Rehit::Tail, 2 }, { "TAIL FIT", DrumSynth::Rehit::TailFit, 3 }, { "TAIL 1 ms", DrumSynth::Rehit::Tail, 1 },
                               { "RAMP 1 ms", DrumSynth::Rehit::Ramp, 1 }, { "RAMP 3 ms", DrumSynth::Rehit::Ramp, 3 } };

static void study (const juce::File& dir)
{
    const double sr = 48000.0; const int lat = kDecimatorLatency;
    const double gapsMs[] = { 88.2, 44.1, 22.05, 11.03, 5.51, 2.0, 1.0 };
    std::printf ("ROLLS: 16 hits, velocity 127, 48 kHz, preset 1. For each way of handling a re-hit:\n"
                 "  click   worst re-hit step over the drum's own attack step (1.0 = no more edge than a single hit)\n"
                 "  attack  how closely each re-hit's first 4 ms follows the drum's own first 4 ms (correlation, 1.000 = the same attack), worst hit\n"
                 "  even    spread of the hits' peak levels in the roll, dB (0 = every hit the same)\n"
                 "  low     level below 150 Hz over the roll, dB relative to HARD\n"
                 "  peak    the roll's peak, dB relative to one hit of the drum (0 = a roll is no louder than a single hit)\n\n");
    for (bool is909 : { false, true })
        for (int slot = 0; slot < drumSlots (is909); ++slot)
        {
            if (! isRinging (drumKind (is909, slot))) continue;
            Cfg one;
            const auto single = renderCfg (one, is909, slot, { 0.01 }, 1.0);
            const int h0 = (int) (0.01 * sr) + lat;
            const float attack = std::max (1.0e-9f, stepIn (single, h0 - 8, h0 + 144));
            const double singlePeak = peakDb (single);
            std::printf ("%s %s   (own attack step %.4f)\n", is909 ? "909" : "808", drumName (is909, slot), (double) attack);
            std::printf ("  %-8s", "gap ms");
            for (auto& m : kModes) std::printf (" | %-10s click attack  even   low  peak", m.name);
            std::printf ("\n");
            for (double g : gapsMs)
            {
                const auto hits = roll (g * 0.001, 16);
                const double len = 0.01 + g * 0.001 * 16 + 0.6;
                std::printf ("  %-8.2f", g);
                double hardLow = 0;
                for (auto& m : kModes)
                {
                    Cfg c; c.mode = m.m; c.ms = m.ms;
                    const auto y = renderCfg (c, is909, slot, hits, len);
                    const int win = (int) std::min (0.004 * sr, g * 0.001 * sr);
                    float click = 0, corrWorst = 1; float pkMin = 1.0e9f, pkMax = 0;
                    for (size_t i = 1; i < hits.size(); ++i)
                    {
                        const int h = (int) std::llround (hits[i] * sr) + lat;
                        click = std::max (click, stepIn (y, h - 24, h + 24));
                        double ab = 0, aa = 0, bb = 0; float pk = 0;
                        for (int k = 0; k < win; ++k) { const double a = y[(size_t) (h + k)], b = single[(size_t) (h0 + k)]; ab += a * b; aa += a * a; bb += b * b; }
                        const int span = (int) (g * 0.001 * sr);
                        for (int k = 0; k < span; ++k) pk = std::max (pk, std::abs (y[(size_t) (h + k)]));
                        corrWorst = std::min (corrWorst, (float) (ab / std::sqrt (std::max (1.0e-30, aa * bb))));
                        pkMin = std::min (pkMin, pk); pkMax = std::max (pkMax, pk);
                    }
                    const double low = lowDb (y, sr), peak = peakDb (y);
                    if (m.m == DrumSynth::Rehit::Hard) hardLow = low;
                    std::printf (" | %-10s %5.1f %6.3f %5.1f %5.1f %5.1f", "", (double) (click / attack), (double) corrWorst,
                                 20.0 * std::log10 (std::max (1.0e-9f, pkMax) / std::max (1.0e-9f, pkMin)), low - hardLow, peak - singlePeak);
                    if (dir != juce::File() && (g == 88.2 || g == 22.05 || g == 5.51))
                        wav (dir.getChildFile (juce::String (is909 ? "909_" : "808_") + drumName (is909, slot) + "_roll_" + juce::String (g, 1) + "ms_" + juce::String (m.name).replaceCharacter (' ', '_').removeCharacters ("()") + ".wav"), y);
                }
                std::printf ("\n");
            }
        }
    std::printf ("\nCOST: 20 s of every ringing drum rolled at 5.5 ms (the worst case: a tail always fading), time to render, ms per second of audio\n");
    for (bool is909 : { false, true })
        for (auto& m : kModes)
        {
            DrumSynth d (is909); d.prepare (sr, 128); d.setValues (drumPreset (is909, 0)); d.setRehitStudy (m.m, m.ms);
            std::vector<float> l (128), r (128);
            double best = 1.0e9;
            for (int rep = 0; rep < 3; ++rep)
            {
                const auto t0 = std::chrono::steady_clock::now();
                for (int b = 0; b < 7500; ++b)
                {
                    if (b % 2 == 0) for (int slot = 0; slot < drumSlots (is909); ++slot) if (isRinging (drumKind (is909, slot))) d.noteOn (60 + slot, 127, 0);
                    d.render (l.data(), r.data(), 128);
                }
                best = std::min (best, std::chrono::duration<double, std::milli> (std::chrono::steady_clock::now() - t0).count() / 20.0);
            }
            std::printf ("  %s %-10s %6.2f ms/s\n", is909 ? "909" : "808", m.name, best);
        }
}

int main (int argc, char** argv)
{
    if (argc > 1 && std::string (argv[1]) == "study") { juce::File d = argc > 2 ? juce::File (argv[2]) : juce::File(); if (argc > 2) d.createDirectory(); study (d); return 0; }
    const bool wavs = argc > 2 && std::string (argv[1]) == "wav";
    const juce::File dir = wavs ? juce::File (argv[2]) : juce::File();
    if (wavs) dir.createDirectory();
    const int lat = kDecimatorLatency;
    const double gaps[] = { 0.0313, 0.0471, 0.0622, 0.0817, 0.1033, 0.1409 };
    int bad = 0;
    juce::MemoryBlock single;   // (every drum hit once, both machines: its hash shows a single hit is bit-for-bit what it was)
    for (bool is909 : { false, true })
    {
        std::printf ("%s   (steps as a fraction of full scale; drum's own attack = largest step in its first 3 ms)\n", is909 ? "909" : "808");
        std::printf ("  %-10s %10s %12s %10s %8s  %s\n", "drum", "own attack", "worst re-hit", "added", "at (ms)", "");
        for (int slot = 0; slot < drumSlots (is909); ++slot)
        {
            const auto one = render (is909, slot, { 0.01 }, 1.0);
            single.append (one.data(), one.size() * sizeof (float));
            const int h0 = (int) (0.01 * 48000) + lat;
            const float attack = stepIn (one, h0 - 8, h0 + 144);
            float worst = 0; double worstGap = 0; std::vector<float> worstY;
            for (double g : gaps)
            {
                const auto two = render (is909, slot, { 0.01, 0.01 + g }, 1.0);
                const int h1 = (int) std::llround ((0.01 + g) * 48000) + lat;
                const float s = stepIn (two, h1 - 24, h1 + 24);
                if (s > worst) { worst = s; worstGap = g; worstY = two; }
            }
            const float added = std::max (0.0f, worst - attack);
            // an edge of 2 % of full scale or more that the drum's own attack doesn't have. Checked for the ringing drums (kick,
            // toms, rim shot); the noise drums' figures differ from run to run of the noise and are shown for the record
            const auto kind = drumKind (is909, slot);
            const bool ringing = kind == drums::Kick || kind == drums::LowTom || kind == drums::MidTom || kind == drums::HiTom || kind == drums::Rim;
            const bool click = added > 0.02f && worst > attack * 1.5f;
            bad += (click && ringing) ? 1 : 0;
            std::printf ("  %-10s %10.4f %12.4f %10.4f %8.1f  %s\n", drumName (is909, slot), attack, worst, added, worstGap * 1000.0, click ? (ringing ? "RE-HIT CLICK" : "(noise drum: not checked)") : "");
            if (wavs) { wav (dir.getChildFile (juce::String (is909 ? "909_" : "808_") + drumName (is909, slot) + "_one.wav"), one);
                        wav (dir.getChildFile (juce::String (is909 ? "909_" : "808_") + drumName (is909, slot) + "_rehit.wav"), worstY); }
        }
    }
    std::printf ("single hits, every drum, both machines: SHA-256 %s\n", juce::SHA256 (single.getData(), single.getSize()).toHexString().substring (0, 16).toRawUTF8());
    std::printf (bad == 0 ? "no ringing drum's re-hit adds an edge beyond its own attack\n" : "%d ringing drums click when hit again\n", bad);
    bad += handOffChecks();
    return bad == 0 ? 0 : 1;
}
