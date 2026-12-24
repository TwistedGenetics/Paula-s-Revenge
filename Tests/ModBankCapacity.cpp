// Paula's Revenge - (Modulation V4, MOD-V4 D) the banks' capacity: every instrument's LFO 1-5 / ENV 1-4 and the mixer's, 64 x 9 = 576 sources,
// through the BankEngine exactly as the mixer runs them (runView: an instrument's sources triggered by its notes, links inside a bank).
// Measurements, not pass / fail - except the audio-thread checks (no allocation inside runView(), outputs finite and in range), which must
// hold at every load. Memory: a bank, the song's 64 banks at most (and the undo copy of one bank an edit keeps), the engine. CPU: the share of
// one core's real time at 44.1 / 48 / 96 / 192 kHz with blocks of 32 .. 1024, for a typical load (each instrument 2 sources on, 2 routes) and
// the worst (every source on, the heaviest settings - drawn LFOs with delay / fade, every envelope - all 8 routes: its synth's controls, its
// inserts, plug-in parameters, its strip and its EQ).
#include "engine/Modulation.h"
#include "engine/MixerTypes.h"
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

constexpr int kBanks = kAllBanks;   // 63 instruments', the mixer's of PW.5 and every mixer channel's (PW.6)

// a source at its heaviest (or, typical, plain), with `routes` routes into its bank's own scope
void fill (Modulator& m, int bank, int k, int routes, bool heavy)
{
    const bool lfo = k < kBankEnv0;
    initModulator (m, lfo ? ModSource::Lfo : ModSource::Env);
    if (heavy && lfo)
    {
        m.x.drawn = true; m.x.numPts = kModPoints;
        for (int q = 0; q < kModPoints; ++q) m.x.pts[q] = { (float) q / (kModPoints - 1), (float) ((q * 3 + k) % 5) / 4.0f, 0.5f };
        m.x.delay = 0.2f; m.x.fade = 0.4f; m.x.offset = 0.1f; m.p[1] = 0.3f + 0.1f * (float) k;
    }
    for (int r = 0; r < routes; ++r)
    {
        ModRoute rt; rt.amount = 0.2f; rt.base = 0.5f;
        if (bank < kMixInstruments)
        {
            switch (r % 5)
            {
                case 0:  rt.target = kAutoInstrumentBase + bank; rt.param = r; break;                       // its synth's controls
                case 1:  rt.target = instrumentSlot (bank, r % kInstInserts); rt.param = r % kFxParams; break; // its inserts
                case 2:  rt.target = instrumentSlot (bank, (r + 1) % kInstInserts); rt.param = kFxParams + r; break;   // a plug-in's parameter
                case 3:  rt.target = kModInstStripBase + bank; rt.param = r % kModInstStripParams; break;   // its VOL / OUT / PAN
                default: rt.target = kModEqInstBase + bank; rt.param = r % kModEqParams; break;             // its EQ
            }
        }
        else
        {
            switch (r % 4)
            {
                case 0:  rt.target = kModStripBase + (k + r) % kMixTracks; rt.param = r % kModStripParams; break;
                case 1:  rt.target = kModStripBase + (k + r) % kMixTracks; rt.param = kModStripPan; break;
                case 2:  rt.target = kModEqBase + (k + r) % kEqChannels; rt.param = r % kModEqParams; break;
                default: rt.target = kModMasterStrip; rt.param = 0; break;
            }
        }
        m.route[r] = rt;
    }
}

struct Result { double meanUs, p99Us, maxUs, cpuPct; long allocs; bool ok; };

Result measure (const std::vector<ModBank>& banks, double sr, int n, double seconds)
{
    auto eng = std::make_unique<BankEngine>();
    eng->prepare (sr);
    std::vector<const Modulator*> view ((size_t) kModBankSlots);
    std::vector<int> instrOf ((size_t) kModBankSlots), linkBase ((size_t) kModBankSlots);
    for (int b = 0; b < kBanks; ++b)
        for (int k = 0; k < kBankSources; ++k)
        {
            const int s = modBankSlot (b, k);
            view[(size_t) s] = &banks[(size_t) b].src[k];
            instrOf[(size_t) s] = b < kMixInstruments ? b : -1;
            linkBase[(size_t) s] = modBankSlot (b, 0);
        }
    const int blocks = std::max (64, (int) (seconds * sr / n));
    std::vector<double> us;
    us.reserve ((size_t) blocks);
    double ppq = 0.0;
    bool ok = true;
    gAllocs = 0;
    for (int bl = 0; bl < blocks; ++bl)
    {
        if (bl % 11 == 0) eng->noteOn (bl % 16, 36 + bl % 24, 0.8f, bl % kMixInstruments);   // (an instrument's notes: its bank's AUTO envelopes)
        if (bl % 11 == 7) eng->noteOff (bl % 16);
        gCounting = true;
        const auto t0 = std::chrono::steady_clock::now();
        eng->setTransport (ppq, true);
        eng->runView (view.data(), instrOf.data(), linkBase.data(), n, 174.0, nullptr);
        const auto t1 = std::chrono::steady_clock::now();
        gCounting = false;
        us.push_back (std::chrono::duration<double, std::micro> (t1 - t0).count());
        for (int s = 0; s < kModBankSlots; ++s) { const float v = eng->output (s); ok &= std::isfinite (v) && v >= -1.0001f && v <= 1.0001f; }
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
    std::printf ("== Modulation banks capacity (MOD-V4 D): %d banks x %d sources = %d, %d routes each\n", kBanks, kBankSources, kModBankSlots, kModRoutes);
    std::printf ("memory: ModBank %zu bytes (Modulator %zu); the song's banks at most %d x %zu = %zu bytes (only banks in use exist - an empty one is no\n"
                 "        allocation); an edit's undo step keeps a copy of the one bank it changed; BankEngine %zu bytes (one, the mixer's)\n",
                 sizeof (ModBank), sizeof (Modulator), kBanks, sizeof (ModBank), (size_t) kBanks * sizeof (ModBank), sizeof (BankEngine));
    std::vector<ModBank> worst ((size_t) kBanks), typical ((size_t) kBanks);
    for (int b = 0; b < kBanks; ++b)
    {
        for (int k = 0; k < kBankSources; ++k) fill (worst[(size_t) b].src[k], b, k, kModRoutes, true);
        fill (typical[(size_t) b].src[0], b, 0, 2, false);
        fill (typical[(size_t) b].src[kBankEnv0], b, kBankEnv0, 2, false);
    }
    (void) measure (worst, 48000, 256, 0.5);   // (a warm-up)
    std::printf ("\n%-8s %-6s | %-34s | %-34s\n", "rate", "block", "TYPICAL (2 sources a bank, 2 routes)", "WORST (all of them on, heaviest, 8 routes)");
    std::printf ("%-8s %-6s | %8s %8s %8s %7s | %8s %8s %8s %7s\n", "", "", "mean us", "p99 us", "max us", "CPU %", "mean us", "p99 us", "max us", "CPU %");
    long allocs = 0;
    bool ok = true;
    double worst48 = 0.0;
    for (double sr : { 44100.0, 48000.0, 96000.0, 192000.0 })
        for (int n : { 32, 64, 128, 256, 512, 1024 })
        {
            Result best[2] {};
            for (int which = 0; which < 2; ++which)
            {
                std::vector<Result> rs;
                for (int r = 0; r < reps; ++r) rs.push_back (measure (which == 0 ? typical : worst, sr, n, 1.0));
                std::sort (rs.begin(), rs.end(), [] (const Result& a, const Result& b) { return a.meanUs < b.meanUs; });
                best[which] = rs[rs.size() / 2];
                for (const auto& r : rs) { best[which].p99Us = std::max (best[which].p99Us, r.p99Us); best[which].maxUs = std::max (best[which].maxUs, r.maxUs); allocs += r.allocs; ok &= r.ok; }
            }
            if (std::abs (sr - 48000.0) < 1.0 && n == 256) worst48 = best[1].cpuPct;
            std::printf ("%-8.1f %-6d | %8.2f %8.2f %8.1f %7.3f | %8.2f %8.2f %8.1f %7.3f\n", sr / 1000.0, n,
                         best[0].meanUs, best[0].p99Us, best[0].maxUs, best[0].cpuPct, best[1].meanUs, best[1].p99Us, best[1].maxUs, best[1].cpuPct);
        }
    std::printf ("\nworst case at 48 kHz / 256: %.3f %% of one core\n", worst48);
    std::printf ("audio thread: %ld allocations inside runView() across every measurement; outputs finite and in range: %s\n", allocs, ok ? "yes" : "NO");
    STUDY_CHECK (allocs == 0);
    STUDY_CHECK (ok);
    std::printf ("(measurements on this machine only; the CPU %% is of one core)\n%d checks failed\n", failures);
    return failures ? 1 : 0;
}
