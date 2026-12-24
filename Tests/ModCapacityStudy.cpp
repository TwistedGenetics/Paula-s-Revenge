// Paula's Revenge - Test Build 6 (TB6 CP2 review s3): the modulator-capacity study. Measurements, not pass / fail - except
// the audio-thread checks (no allocation inside run(), outputs finite and in range), which must hold at every capacity.
//
// Built three times from the same engine source (CMake: prv_modcap_16 / _32 / _64, PRV_MOD_CAPACITY), each the engine
// alone at that capacity; the product keeps 16. For each capacity: memory (the song's settings, the engine's state, the
// undo copy that grows with it, the file record), routing capacity, and the cost of ModEngine::run() at 44.1 / 48 / 96 /
// 192 kHz with blocks of 32 .. 1024 samples, for a typical load and the worst case (every modulator on, the heaviest
// sources, all 8 routes, half of them to plug-in parameters). CPU is the share of real time the modulation takes.
#include "engine/Modulation.h"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <new>
#include <vector>

using namespace prv;

// allocation counting: anything allocated while the engine runs a block is an audio-thread allocation
static std::atomic<long> gAllocs { 0 };
static std::atomic<bool> gCounting { false };
void* operator new (std::size_t n) { if (gCounting.load (std::memory_order_relaxed)) gAllocs.fetch_add (1, std::memory_order_relaxed); if (void* p = std::malloc (n ? n : 1)) return p; throw std::bad_alloc(); }
void* operator new[] (std::size_t n) { return operator new (n); }
void operator delete (void* p) noexcept { std::free (p); }
void operator delete[] (void* p) noexcept { std::free (p); }
void operator delete (void* p, std::size_t) noexcept { std::free (p); }
void operator delete[] (void* p, std::size_t) noexcept { std::free (p); }

namespace
{
int failures = 0;
#define STUDY_CHECK(c) do { if (! (c)) { std::printf ("FAIL %s:%d  %s\n", __FILE__, __LINE__, #c); ++failures; } } while (0)

// the heaviest settings each source can have
void heavy (Modulator& m, int i, int routes, bool plugins)
{
    const ModSource kinds[] = { ModSource::Mseg, ModSource::Env, ModSource::Lfo, ModSource::Stepper, ModSource::Follower, ModSource::Random };
    const ModSource src = kinds[i % 6];
    initModulator (m, src);
    if (src == ModSource::Mseg)
    {
        m.x.numPts = kModPointsPool;
        for (int k = 0; k < kModPointsPool; ++k) m.x.pts[k] = { (float) k / (kModPointsPool - 1), (float) ((k * 5) % 7) / 6.0f, (k % 3 - 1) * 0.6f };
        m.p[2] = 1.0f; m.p[1] = 0.0f; m.p[0] = 0.3f;   // looping, free
    }
    if (src == ModSource::Lfo)
    {
        m.x.drawn = true; m.x.numPts = kModPointsPool;
        for (int k = 0; k < kModPointsPool; ++k) m.x.pts[k] = { (float) k / (kModPointsPool - 1), (float) ((k * 3) % 5) / 4.0f, 0.5f };
        m.x.delay = 0.2f; m.x.fade = 0.4f; m.x.offset = 0.1f; m.x.unipolar = true; m.p[2] = 0.0f; m.p[1] = 0.7f;
    }
    if (src == ModSource::Stepper) { m.x.stepCount = kModStepsMax; m.x.swing = 0.6f; m.p[2] = 0.4f; m.p[3] = 1.0f; }
    if (src == ModSource::Random) m.p[2] = 0.5f;
    for (int r = 0; r < routes; ++r)
    {
        const bool plug = plugins && (r % 2) == 1;
        m.route[r] = { (i * 3 + r) % kTotalSlots, plug ? 40 + r : r % kFxParams, 0.2f, 0.5f, "" };   // (param >= kFxParams: a plug-in's)
    }
}

struct Result { double meanUs, p99Us, maxUs, cpuPct; long allocs; bool ok; };

Result measure (const ModSettings& ms, double sr, int n, double seconds)
{
    auto me = std::make_unique<ModEngine>();
    me->prepare (sr);
    std::vector<float> sig ((size_t) n);
    for (int i = 0; i < n; ++i) sig[(size_t) i] = (float) std::sin (0.01 * i);
    const int blocks = std::max (64, (int) (seconds * sr / n));
    std::vector<double> us;
    us.reserve ((size_t) blocks);
    double ppq = 0.0;
    bool ok = true;
    gAllocs = 0;
    for (int b = 0; b < blocks; ++b)
    {
        if (b % 11 == 0) me->noteOn (b % 8, 36 + b % 24, 0.8f);
        if (b % 11 == 7) me->noteOff (b % 8);
        gCounting = true;
        const auto t0 = std::chrono::steady_clock::now();
        for (int t = 0; t < 16; ++t) me->listen (t, sig.data(), sig.data(), n);
        me->setTransport (ppq, true);
        me->run (ms, n, 174.0);
        const auto t1 = std::chrono::steady_clock::now();
        gCounting = false;
        us.push_back (std::chrono::duration<double, std::micro> (t1 - t0).count());
        for (int m = 0; m < kMods; ++m) { const float v = me->output (m); ok &= std::isfinite (v) && v >= -1.0001f && v <= 1.0001f; }
        ppq += n / sr * 174.0 / 60.0;
    }
    Result r {};
    double sum = 0; for (double u : us) sum += u;
    r.meanUs = sum / (double) us.size();
    auto sorted = us; std::sort (sorted.begin(), sorted.end());
    r.p99Us = sorted[(size_t) (0.99 * (double) (sorted.size() - 1))];
    r.maxUs = sorted.back();
    r.cpuPct = 100.0 * (sum * 1e-6) / ((double) blocks * n / sr);
    r.allocs = gAllocs.load();
    r.ok = ok;
    return r;
}
} // namespace

int main (int argc, char** argv)
{
    const int reps = argc > 1 ? std::max (1, std::atoi (argv[1])) : 3;
    std::printf ("== Modulator capacity study (Test Build 6): %d modulators, %d routes each\n", kMods, kModRoutes);
    // memory and capacity
    const size_t perMod = sizeof (Modulator);
    std::printf ("memory: Modulator %zu bytes (ModExt %zu), song's MODULATION %zu bytes (in every undo copy of the mixer), ModEngine %zu bytes\n",
                 perMod, sizeof (ModExt), sizeof (ModSettings), sizeof (ModEngine));
    std::printf ("        the mixer's settings in all (each MIXER undo step keeps a copy): %zu bytes, %.0f %% of it MODULATION\n",
                 sizeof (MixerSettings), 100.0 * (double) sizeof (ModSettings) / (double) sizeof (MixerSettings));
    std::printf ("routing: %d routes in all (%d per modulator); plug-in parameter sets reserved per block: %d\n",
                 kMods * kModRoutes, kModRoutes, kMods * kModRoutes + kMixInstruments * kInstMacros * kInstMacroRoutes);
    // the file: v25 record per modulator (source, 6 params, 16 steps, 8 routes without names) and the v41 record at its largest
    const int v25 = 1 + 1 + kModParams * 4 + kModSteps * 4 + 1 + kModRoutes * (4 + 4 + 4 + 4 + 4);
    const int v41 = 1 + 2 + 3 * 4 + 1 + 1 + 4 + (kModStepsMax - kModSteps) * 4 + 1 + 1 + kModPointsPool * 12;
    std::printf ("file: up to %d bytes per modulator (v25 %d + v41 %d, before route names and compression); %d modulators: %d bytes\n",
                 v25 + v41, v25, v41, kMods, kMods * (v25 + v41));
    std::printf ("format: the modulator's number and the count are bytes (room for 255); a song from a %d-modulator build that\n"
                 "        uses more than 16 would need its own gate - earlier builds keep only numbers below 16\n", kMods);

    auto worst = std::make_unique<ModSettings>();
    auto typical = std::make_unique<ModSettings>();
    for (int m = 0; m < kMods; ++m) heavy (worst->mod[m], m, kModRoutes, true);
    for (int m = 0; m < kMods / 2; ++m) heavy (typical->mod[m], m, 2, false);
    // a warm-up so the first measurement isn't the cold one
    (void) measure (*worst, 48000, 256, 0.5);

    std::printf ("\n%-8s %-6s %-6s | %-34s | %-34s\n", "rate", "block", "", "TYPICAL (half on, 2 routes)", "WORST (all on, heaviest, 8 routes)");
    std::printf ("%-8s %-6s %-6s | %8s %8s %8s %7s | %8s %8s %8s %7s\n", "", "", "", "mean us", "p99 us", "max us", "CPU %", "mean us", "p99 us", "max us", "CPU %");
    long allocs = 0;
    bool ok = true;
    for (double sr : { 44100.0, 48000.0, 96000.0, 192000.0 })
        for (int n : { 32, 64, 128, 256, 512, 1024 })
        {
            Result best[2] {};
            for (int which = 0; which < 2; ++which)
            {
                // the median of the repetitions' means (and their worst p99 / max)
                std::vector<Result> rs;
                for (int r = 0; r < reps; ++r) rs.push_back (measure (which == 0 ? *typical : *worst, sr, n, 2.0));
                std::sort (rs.begin(), rs.end(), [] (const Result& a, const Result& b) { return a.meanUs < b.meanUs; });
                best[which] = rs[rs.size() / 2];
                for (const auto& r : rs) { best[which].p99Us = std::max (best[which].p99Us, r.p99Us); best[which].maxUs = std::max (best[which].maxUs, r.maxUs); allocs += r.allocs; ok &= r.ok; }
            }
            std::printf ("%-8.1f %-6d %-6s | %8.2f %8.2f %8.1f %7.3f | %8.2f %8.2f %8.1f %7.3f\n", sr / 1000.0, n, "",
                         best[0].meanUs, best[0].p99Us, best[0].maxUs, best[0].cpuPct, best[1].meanUs, best[1].p99Us, best[1].maxUs, best[1].cpuPct);
        }
    std::printf ("\naudio thread: %ld allocations inside run() / listen() across every measurement; outputs finite and in range: %s\n", allocs, ok ? "yes" : "NO");
    STUDY_CHECK (allocs == 0);
    STUDY_CHECK (ok);
    std::printf ("(measurements on this machine only; the CPU %% is of one core)\n%d checks failed\n", failures);
    return failures ? 1 : 0;
}
