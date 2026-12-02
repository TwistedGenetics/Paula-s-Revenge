// Paula's Revenge - built-in instrument integration tests (CRAFTY 0.25, CHOPPAGE 0.17.5)
//
// Engineering integration and DSP validation, 1 December 2026: the "mandatory validation" lists of Phase A (CRAFTY) and
// Phase B (CHOPPAGE) that can be run headless, against Paula's own copies of the instruments, as Paula runs them.
//
//   prv_instrument_test                  every check; exit status 1 on any failure
//   prv_instrument_test renders DIR      (A/B) writes each CRAFTY factory preset's render, a CHOPPAGE state, timings
//   prv_instrument_test loadstate FILE   (A/B) loads a CHOPPAGE state written by another build; prints what it restored
//
// Thresholds are stated beside each check with their reason. Run it under ThreadSanitizer / AddressSanitizer builds too
// (docs/engineering/INSTRUMENT_INTEGRATION_REPORT.md says how).
#include <JuceHeader.h>
#include "../Source/engine/CraftySynth.h"
#include "../Source/engine/HelixSynth.h"
#include "../Source/engine/BuiltinSynths.h"
#include "../Source/engine/Song.h"
#include "ChoppageProcessor.h"
#include <atomic>
#include <chrono>
#include <cmath>
#include <complex>
#include <cstdio>
#include <cstdlib>
#include <cstdarg>
#include <fstream>
#include <random>
#include <thread>
#include <vector>

#if defined(__GLIBC__) && ! defined(__SANITIZE_ADDRESS__) && ! defined(__SANITIZE_THREAD__)
 #define PRV_HOOKS 1
#endif

// ---- allocations and blocking locks on a tracked thread (the same hooks as Tests/ProcessorTest.cpp's RT sweep)
static thread_local bool tracking = false;
static std::atomic<long> allocations { 0 }, mutexLocks { 0 };
#if PRV_HOOKS
 #include <dlfcn.h>
 #include <pthread.h>
void* operator new (std::size_t n) { if (tracking) allocations.fetch_add (1); if (void* p = std::malloc (n ? n : 1)) return p; throw std::bad_alloc(); }
void* operator new[] (std::size_t n) { return operator new (n); }
void operator delete (void* p) noexcept { std::free (p); }
void operator delete[] (void* p) noexcept { std::free (p); }
void operator delete (void* p, std::size_t) noexcept { std::free (p); }
void operator delete[] (void* p, std::size_t) noexcept { std::free (p); }
extern "C" int pthread_mutex_lock (pthread_mutex_t* m)
{
    using F = int (*) (pthread_mutex_t*);
    static const F real = (F) dlsym (RTLD_NEXT, "pthread_mutex_lock");
    if (tracking) mutexLocks.fetch_add (1);
    return real (m);
}
extern "C" void* __libc_malloc (size_t);
extern "C" void* __libc_calloc (size_t, size_t);
extern "C" void* __libc_realloc (void*, size_t);
extern "C" void* malloc (size_t n)           { if (tracking) allocations.fetch_add (1); return __libc_malloc (n); }
extern "C" void* calloc (size_t n, size_t m) { if (tracking) allocations.fetch_add (1); return __libc_calloc (n, m); }
extern "C" void* realloc (void* p, size_t n) { if (tracking) allocations.fetch_add (1); return __libc_realloc (p, n); }
#endif

using namespace prv;
static int failures = 0, checks = 0;
static void check (bool ok, const char* id, const std::string& what)
{
    ++checks; if (! ok) ++failures;
    std::printf ("  %s %-5s %s\n", ok ? "PASS" : "FAIL", id, what.c_str());
    std::fflush (stdout);
}
static void info (const std::string& s) { std::printf ("         %s\n", s.c_str()); std::fflush (stdout); }
static std::string fmt (const char* f, ...)
{
    char b[512]; va_list a; va_start (a, f); std::vsnprintf (b, sizeof b, f, a); va_end (a); return b;
}
using Clock = std::chrono::steady_clock;
// the message loop, where this JUCE build allows a nested one (JUCE_MODAL_LOOPS_PERMITTED); else a short sleep. CHOPPAGE
// loads on its own thread (Session::isBusy), so the checks do not depend on it
static void pumpMessages()
{
#if JUCE_MODAL_LOOPS_PERMITTED
    juce::MessageManager::getInstance()->runDispatchLoopUntil (1);
#else
    juce::Thread::sleep (1);
#endif
}
static double usSince (Clock::time_point t) { return std::chrono::duration<double, std::micro> (Clock::now() - t).count(); }

// ============================================================================ CRAFTY
// one preset, a note (or chord) held for `holdS`, released, `tailS` more; mono left channel is enough for comparisons
static std::vector<float> craftyRender (int preset, double sr, int block, std::vector<int> notes, double holdS, double tailS, int vel = 100)
{
    CraftySynth c; c.prepare (sr, std::max (block, 512));
    c.setValues (craftyPreset (preset));
    const int hold = (int) (holdS * sr), total = hold + (int) (tailS * sr);
    std::vector<float> out ((size_t) total), L ((size_t) block), R ((size_t) block);
    for (int n : notes) c.noteOn (n, vel, 0);
    for (int done = 0; done < total; done += block)
    {
        const int len = std::min (block, total - done);
        if (done <= hold && hold < done + len) for (int n : notes) c.noteOff (n, hold - done);
        c.render (L.data(), R.data(), len);
        std::copy (L.begin(), L.begin() + len, out.begin() + done);
    }
    return out;
}
static double maxDiff (const std::vector<float>& a, const std::vector<float>& b)
{
    double d = 0; for (size_t i = 0; i < std::min (a.size(), b.size()); ++i) d = std::max (d, (double) std::abs (a[i] - b[i])); return d;
}
static double peakOf (const std::vector<float>& a) { double p = 0; for (float v : a) p = std::max (p, (double) std::abs (v)); return p; }

// the strongest frequency near `guess` (Hz): a fine Goertzel scan with a Hann window, then a parabolic peak
static double toneFrequency (const std::vector<float>& x, size_t from, size_t len, double sr, double guess)
{
    auto power = [&] (double f)
    {
        std::complex<double> acc = 0;
        const double w = 2 * juce::MathConstants<double>::pi * f / sr;
        for (size_t i = 0; i < len; ++i)
        {
            const double h = 0.5 - 0.5 * std::cos (2 * juce::MathConstants<double>::pi * (double) i / (double) (len - 1));
            acc += h * (double) x[from + i] * std::polar (1.0, -w * (double) i);
        }
        return std::norm (acc);
    };
    double best = guess, bp = -1;
    for (double c = -60; c <= 60; c += 1) { const double f = guess * std::pow (2.0, c / 1200); const double p = power (f); if (p > bp) { bp = p; best = f; } }
    for (double step : { 0.1, 0.01, 0.001 })   // (cents)
    {
        const double fm = best * std::pow (2.0, -step / 1200), fp = best * std::pow (2.0, step / 1200);
        const double a = power (fm), b = power (best), c = power (fp);
        const double den = a - 2 * b + c;
        const double off = den != 0 ? 0.5 * (a - c) / den : 0;
        best = best * std::pow (2.0, juce::jlimit (-1.0, 1.0, off) * step / 1200);
    }
    return best;
}

static void craftyTests()
{
    std::printf ("\n== CRAFTY %s (third_party/crafty)\n", "built in");
    const int presets = craftyPresetCount();

    // C1: several instances at once are independent (Crafty 0.22, e3303c7: per-instance wavetable working memory).
    // 8 instances, 8 different presets, rendered interleaved block by block, must equal each rendered alone: bit-exact
    // (the same code on the same input; any shared state shows as a difference)
    {
        const int n = 8;
        std::vector<std::vector<float>> alone;
        for (int k = 0; k < n; ++k) alone.push_back (craftyRender (k * 7 % presets, 48000, 512, { 48 + k }, 1.0, 0.5));
        std::vector<std::unique_ptr<CraftySynth>> cs;
        for (int k = 0; k < n; ++k) { cs.push_back (std::make_unique<CraftySynth>()); cs.back()->prepare (48000, 512); cs.back()->setValues (craftyPreset (k * 7 % presets)); cs.back()->noteOn (48 + k, 100, 0); }
        std::vector<std::vector<float>> together ((size_t) n, std::vector<float> (alone[0].size()));
        std::vector<float> L (512), R (512);
        const int hold = 48000;
        for (int done = 0; done < (int) alone[0].size(); done += 512)
            for (int k = 0; k < n; ++k)
            {
                const int len = std::min (512, (int) alone[0].size() - done);
                if (done <= hold && hold < done + len) cs[(size_t) k]->noteOff (48 + k, hold - done);
                cs[(size_t) k]->render (L.data(), R.data(), len);
                std::copy (L.begin(), L.begin() + len, together[(size_t) k].begin() + done);
            }
        double worst = 0; for (int k = 0; k < n; ++k) worst = std::max (worst, maxDiff (alone[(size_t) k], together[(size_t) k]));
        check (worst == 0.0, "C1", fmt ("8 simultaneous instances (8 presets) equal each played alone: largest difference %.3g", worst));
    }
    // C2 (PR-SW-007): instances created, played and destroyed on 8 threads at once, each building its own banks (presets chosen at
    // random), every render compared with its single-threaded reference: bit-exact. (Under TSan: no data race reports.)
    {
        const int threads = 8, rounds = 12;
        std::vector<std::vector<float>> ref;
        for (int p = 0; p < presets; ++p) ref.push_back (craftyRender (p, 48000, 256, { 57 }, 0.15, 0.05));
        std::atomic<int> wrong { 0 }, done { 0 };
        std::vector<std::thread> ts;
        for (int t = 0; t < threads; ++t)
            ts.emplace_back ([&, t]
            {
                std::mt19937 rng ((unsigned) (t + 1) * 7919u);
                for (int r = 0; r < rounds; ++r)
                {
                    const int p = (int) (rng() % (unsigned) presets);
                    if (maxDiff (craftyRender (p, 48000, 256, { 57 }, 0.15, 0.05), ref[(size_t) p]) != 0.0) ++wrong;
                    ++done;
                }
            });
        for (auto& t : ts) t.join();
        check (wrong.load() == 0 && done.load() == threads * rounds, "C2",
               fmt ("%d instances created / played / destroyed on %d threads at once, all bit-identical to their references (%d differ)", done.load(), threads, wrong.load()));
    }
    // C3: preset (bank) changes on one instance while others play on other threads: the others unaffected (bit-exact)
    {
        const auto ref = craftyRender (3, 48000, 512, { 60 }, 2.0, 0.2);
        std::atomic<bool> run { true };
        std::thread churn ([&]
        {
            CraftySynth c; c.prepare (48000, 512); std::vector<float> L (64), R (64); int p = 0;
            while (run.load()) { c.setValues (craftyPreset (p++ % presets)); c.noteOn (60, 100, 0); c.render (L.data(), R.data(), 64); }
        });
        const auto got = craftyRender (3, 48000, 512, { 60 }, 2.0, 0.2);
        run = false; churn.join();
        check (maxDiff (ref, got) == 0.0, "C3", "an instance plays unchanged while another rebuilds banks for every preset on another thread");
    }
    // C4: sample rates 44.1 / 48 / 88.2 / 96 kHz: the pitch must not depend on the rate. CRAFTY runs at 44.1 kHz and is
    // resampled, so any rate dependence is a converter error. Threshold 0.1 cent (the measurement resolves ~0.01 cent on
    // 1 s; 0.1 cent is 50x under the ~5 cent pitch JND) and level within 0.5 dB of 44.1 kHz (the cubic interpolator's
    // passband droop at 440 Hz is < 0.01 dB; 0.5 dB allows for the patch's own movement)
    {
        // a plain tone: the first preset whose spectrum is clearly pitched; we use the default (preset 0) at A4
        const double rates[] = { 44100, 48000, 88200, 96000 };
        double f44 = 0, rms44 = 0, worstC = 0, worstDb = 0;
        std::string row;
        for (double sr : rates)
        {
            const auto x = craftyRender (0, sr, 512, { 69 }, 1.5, 0.0);
            const size_t from = (size_t) (0.4 * sr), len = (size_t) (1.0 * sr);
            const double f = toneFrequency (x, from, len, sr, 440.0);
            double rms = 0; for (size_t i = from; i < from + len; ++i) rms += (double) x[i] * x[i]; rms = std::sqrt (rms / (double) len);
            bool finite = true; for (float v : x) if (! std::isfinite (v)) finite = false;
            if (sr == 44100) { f44 = f; rms44 = rms; }
            const double cents = 1200 * std::log2 (f / f44), db = 20 * std::log10 (rms / rms44);
            worstC = std::max (worstC, std::abs (cents)); worstDb = std::max (worstDb, std::abs (db));
            row += fmt (" %.1fk: %.4f Hz (%+.3f c, %+.2f dB)%s", sr / 1000, f, cents, db, finite ? "" : " NOT FINITE");
        }
        info ("A4, preset 0:" + row);
        check (worstC <= 0.1 && worstDb <= 0.5, "C4", fmt ("44.1 / 48 / 88.2 / 96 kHz: pitch within %.3f cent, level within %.2f dB of 44.1 kHz", worstC, worstDb));
    }
    // C5: the host's rate changing on a live instance (prepare again): it carries on at the new rate, finite, at the
    // same pitch as a fresh instance at that rate (within the C4 threshold)
    {
        CraftySynth c; c.prepare (48000, 512); c.setValues (craftyPreset (0)); c.noteOn (69, 100, 0);
        std::vector<float> L (512), R (512);
        for (int b = 0; b < 40; ++b) c.render (L.data(), R.data(), 512);
        c.prepare (96000, 512);
        std::vector<float> x; bool finite = true;
        for (int b = 0; b < 300; ++b) { c.render (L.data(), R.data(), 512); for (float v : L) finite &= std::isfinite (v); x.insert (x.end(), L.begin(), L.end()); }
        const double f = toneFrequency (x, 48000, 96000, 96000, 440);
        const auto fresh = craftyRender (0, 96000, 512, { 69 }, 1.5, 0.0);
        const double f0 = toneFrequency (fresh, (size_t) (0.4 * 96000), 96000, 96000, 440);
        check (finite && std::abs (1200 * std::log2 (f / f0)) <= 0.1, "C5", fmt ("48 -> 96 kHz on a sounding instance: finite, %.4f Hz against %.4f Hz fresh", f, f0));
    }
    // C6: block sizes, fixed and changing every block: the output must be bit-identical to blocks of 512 (the core
    // renders whole control steps whatever the blocks: Paula's PR-AUD-026 design)
    {
        const auto ref = craftyRender (5, 48000, 512, { 48, 55, 63 }, 1.0, 0.5);
        double worst = 0; std::string row;
        for (int b : { 1, 7, 37, 64, 480, 1024, 4096 }) { const double d = maxDiff (ref, craftyRender (5, 48000, b, { 48, 55, 63 }, 1.0, 0.5)); worst = std::max (worst, d); row += fmt (" %d:%.3g", b, d); }
        // a different size every block (1..2048)
        CraftySynth c; c.prepare (48000, 2048); c.setValues (craftyPreset (5));
        for (int n : { 48, 55, 63 }) c.noteOn (n, 100, 0);
        std::mt19937 rng (5); std::vector<float> out (ref.size()), L (2048), R (2048);
        for (int done = 0; done < (int) ref.size();)
        {
            const int len = std::min ((int) (1 + rng() % 2048), (int) ref.size() - done);
            if (done <= 48000 && 48000 < done + len) for (int n : { 48, 55, 63 }) c.noteOff (n, 48000 - done);
            c.render (L.data(), R.data(), len); std::copy (L.begin(), L.begin() + len, out.begin() + done); done += len;
        }
        const double dv = maxDiff (ref, out); worst = std::max (worst, dv);
        info ("largest difference from blocks of 512 by block size:" + row + fmt (" random:%.3g", dv));
        check (worst == 0.0, "C6", "blocks of 1, 7, 37, 64, 480, 1024, 4096 and a random size each block: bit-identical to 512");
    }
    // C6b (NEW-018): the same for the arpeggiator / sequencer presets (56..63): their steps come from CRAFTY's free-running arp
    // (cr_arp_run counts frames per render call). Reported per block size: the largest difference from blocks of 512 and
    // the arp's first step time. Expected bit-identical as C6 (block size must not change the music)
    {
        double worst = 0; std::string row;
        for (int p = 56; p < std::min (64, presets); ++p)
        {
            const auto ref = craftyRender (p, 48000, 512, { 48 }, 1.0, 0.2);
            for (int b : { 64, 480, 1024 })
            {
                const double d = maxDiff (ref, craftyRender (p, 48000, b, { 48 }, 1.0, 0.2));
                worst = std::max (worst, d);
                if (d > 0) row += fmt (" %d@%d:%.3g", p, b, d);
            }
        }
        if (! row.empty()) info ("arp presets differing from blocks of 512 (preset@block:max difference):" + row);
        check (worst == 0.0, "C6b", fmt ("arp / sequencer presets 56..63 at blocks of 64, 480, 1024: largest difference from 512 = %.3g", worst));
    }
    // C7: note timing at every rate: a note's onset after its offset in the block, offsets 0..511. The spread must be
    // within the core's control step (4 frames at 44.1 kHz = 4 * rate / 44100 samples, +1 for the converter's rounding)
    {
        for (double sr : { 44100.0, 48000.0, 88200.0, 96000.0 })
        {
            int lo = 1 << 30, hi = -1;
            for (int o = 0; o < 512; o += 23)
            {
                CraftySynth c; c.prepare (sr, 512); c.setValues (craftyPreset (0));
                std::vector<float> L (512), R (512), all;
                for (int b = 0; b < 4; ++b) { if (b == 1) c.noteOn (60, 127, o); c.render (L.data(), R.data(), 512); all.insert (all.end(), L.begin(), L.end()); }
                int on = -1; for (int i = 0; i < (int) all.size() && on < 0; ++i) if (std::abs (all[(size_t) i]) > 1.0e-4f) on = i;
                lo = std::min (lo, on - (512 + o)); hi = std::max (hi, on - (512 + o));
            }
            const int limit = (int) std::ceil (4.0 * sr / 44100.0) + 1;
            check (lo >= 0 && hi - lo <= limit, "C7", fmt ("%.1f kHz: onsets %d..%d samples after the event, spread %d (limit %d: the 4-frame control step)", sr / 1000, lo, hi, hi - lo, limit));
        }
    }
    // C8: every factory preset, a 4-note chord at full velocity: never anything but numbers. Peaks are reported (Paula
    // mixes in floating point, so > 1.0 is not clipping here; it is a level to know about, not a pass / fail)
    {
        int bad = 0; double worst = 0; int worstAt = 0, over = 0;
        for (int p = 0; p < presets; ++p)
        {
            const auto x = craftyRender (p, 48000, 512, { 36, 48, 55, 63 }, 1.5, 1.0, 127);
            bool finite = true; for (float v : x) finite &= std::isfinite (v);
            if (! finite) ++bad;
            const double pk = peakOf (x); if (pk > worst) { worst = pk; worstAt = p; } if (pk >= 1.0) ++over;
        }
        info (fmt ("loudest: preset %d %s at %.3f (%.2f dBFS); %d of %d presets reach 0 dBFS with a 4-note chord at velocity 127", worstAt, craftyPresetName (worstAt), worst, 20 * std::log10 (worst), over, presets));
        check (bad == 0, "C8", fmt ("all %d presets, 4-note chords at velocity 127: no NaN or Inf (%d not finite)", presets, bad));
    }
    // C9: automation: every control swept 0..127 and back while a note plays, in blocks of 64: finite, below +12 dBFS
    // (a wild-settings bound: the engine test's own limit for random settings is 4.0)
    {
        const auto& ps = craftyParams();
        CraftySynth c; c.prepare (48000, 512); c.setValues (craftyPreset (0)); c.noteOn (48, 100, 0);
        std::vector<float> L (64), R (64); bool finite = true; double pk = 0;
        for (size_t k = 1; k < ps.size(); ++k)
            for (int s = 0; s < 64; ++s)
            {
                c.setParameter ((int) k, std::abs (std::sin ((double) s / 63.0 * juce::MathConstants<double>::pi)) > 0 ? (float) (0.5 - 0.5 * std::cos ((double) s / 63.0 * 2 * juce::MathConstants<double>::pi)) : 0.0f);
                c.render (L.data(), R.data(), 64);
                for (float v : L) { finite &= std::isfinite (v); pk = std::max (pk, (double) std::abs (v)); }
            }
        check (finite && pk < 4.0, "C9", fmt ("%zu controls automated through their range under a held note: finite, peak %.3f", ps.size() - 1, pk));
    }
    // C10: real time: allocations and blocking locks on the rendering thread - note on / off, pitch bend, CCs, parameter
    // changes and rendering, after one warm-up block. Expected 0 (Paula's audio-thread rule, PR-AUD-002..010)
#if PRV_HOOKS
    {
        CraftySynth c; c.prepare (48000, 512); c.setValues (craftyPreset (0));
        std::vector<float> L (512), R (512);
        c.noteOn (60, 100, 0); c.render (L.data(), R.data(), 512);
        allocations = 0; mutexLocks = 0; tracking = true;
        for (int b = 0; b < 2000; ++b)
        {
            if (b % 7 == 0) c.noteOn (40 + b % 40, 100, b % 512);
            if (b % 7 == 3) c.noteOff (40 + (b - 3) % 40, (b * 13) % 512);
            if (b % 5 == 0) c.pitchBend ((b * 97) % 16384, 0);
            if (b % 3 == 0) c.controller (1, b % 128, 100);
            if (b % 11 == 0) c.setParameter (1 + b % 10, (float) (b % 100) / 100.0f);
            c.render (L.data(), R.data(), 512);
        }
        tracking = false;
        check (allocations.load() == 0 && mutexLocks.load() == 0, "C10", fmt ("2000 blocks with notes, bends, CCs and parameter changes: %ld allocations, %ld blocking locks", allocations.load(), mutexLocks.load()));
        // a preset change (it rebuilds wavetable banks in place: NEW-005, BY-DESIGN) - allocations / locks still 0
        std::vector<std::vector<float>> all; for (int p = 0; p < presets; ++p) all.push_back (craftyPreset (p));   // (made outside the tracking)
        allocations = 0; mutexLocks = 0; tracking = true;
        for (int p = 0; p < presets; ++p) { c.setValues (all[(size_t) p]); c.render (L.data(), R.data(), 512); }
        tracking = false;
        check (allocations.load() == 0 && mutexLocks.load() == 0, "C10b", fmt ("all %d preset changes (bank rebuilds) on the rendering thread: %ld allocations, %ld blocking locks", presets, allocations.load(), mutexLocks.load()));
    }
#else
    info ("C10: not run in a sanitizer build (the allocation hooks are off)");
#endif
    // C11: CPU and initialisation (reported, compared between builds in the report; release build only)
    {
        std::vector<double> ctor, preset, block;
        std::vector<float> L (512), R (512);
        for (int i = 0; i < 30; ++i) { auto t = Clock::now(); { CraftySynth c; c.prepare (48000, 512); } ctor.push_back (usSince (t)); }
        CraftySynth c; c.prepare (48000, 512);
        for (int p = 0; p < presets; ++p) { auto t = Clock::now(); c.setValues (craftyPreset (p)); preset.push_back (usSince (t)); }
        c.setValues (craftyPreset (0)); for (int n : { 48, 55, 60, 63 }) c.noteOn (n, 100, 0);
        for (int b = 0; b < 2000; ++b) { auto t = Clock::now(); c.render (L.data(), R.data(), 512); block.push_back (usSince (t)); }
        auto stat = [] (std::vector<double> v, double q) { std::sort (v.begin(), v.end()); return v[(size_t) std::min ((double) v.size() - 1, q * (double) v.size())]; };
        info (fmt ("C11 construct + prepare: median %.0f us, max %.0f us | preset change: median %.0f us, max %.0f us | block of 512 at 48 kHz (4 notes): median %.1f us, p99 %.1f us, max %.1f us (deadline 10667 us)",
                   stat (ctor, 0.5), stat (ctor, 1), stat (preset, 0.5), stat (preset, 1), stat (block, 0.5), stat (block, 0.99), stat (block, 1)));
    }
    // C12: state: the instrument's saved values come back exactly (song / preset compatibility of the format)
    {
        Instrument in; makeBuiltin (in, kCraftyKey);
        bool ok = true;
        for (int p = 0; p < presets; ++p) { auto v = craftyPreset (p); writeBuiltinState (in, v); ok &= readBuiltinState (in) == v; }
        check (ok, "C12", fmt ("all %d presets: saved and read back exactly", presets));
    }
}

// ============================================================================ CHOPPAGE
struct Chop
{
    std::unique_ptr<ChoppageProcessor> p = std::make_unique<ChoppageProcessor>();
    double sr; int block;
    Chop (double rate = 48000, int bs = 512) : sr (rate), block (bs)
    {
        p->setRateAndBufferSizeDetails (sr, block);
        p->prepareToPlay (sr, block);
    }
    void demo (int slot = 0)
    {
        p->loadDemo (slot);
        for (int i = 0; i < 2000 && p->isBusy(); ++i) { juce::Thread::sleep (2); pumpMessages(); }
    }
    // one block with these MIDI events; returns its peak
    float run (juce::MidiBuffer& m, std::vector<float>* keep = nullptr, int n = -1)
    {
        juce::AudioBuffer<float> b (2, n < 0 ? block : n); b.clear();
        p->processBlock (b, m); m.clear();
        float pk = 0; bool finite = true;
        for (int c = 0; c < 2; ++c) for (int i = 0; i < b.getNumSamples(); ++i) { const float v = b.getSample (c, i); finite &= std::isfinite (v); pk = std::max (pk, std::abs (v)); }
        if (keep) keep->insert (keep->end(), b.getReadPointer (0), b.getReadPointer (0) + b.getNumSamples());
        return finite ? pk : 1.0e9f;
    }
    float silence (int blocks) { juce::MidiBuffer m; float pk = 0; for (int i = 0; i < blocks; ++i) pk = std::max (pk, run (m)); return pk; }
    // a parameter by its id (CHOPPAGE's own ids, ChopUI/ParamIds.h), to a choice index
    void choose (const char* id, int index, int choices)
    {
        for (auto* q : p->getParameters())
            if (auto* w = dynamic_cast<juce::AudioProcessorParameterWithID*> (q); w != nullptr && w->paramID == id)
                w->setValueNotifyingHost ((float) index / (float) (choices - 1));
    }
    void hold() { choose ("gateMode", 1, 3); }   // GATE: HOLD (plays while the key is held)
    float play (int blocks, int note = -1, bool on = true)
    {
        juce::MidiBuffer m;
        if (note >= 0) m.addEvent (on ? juce::MidiMessage::noteOn (1, note, (juce::uint8) 100) : juce::MidiMessage::noteOff (1, note), 0);
        float pk = 0; for (int i = 0; i < blocks; ++i) pk = std::max (pk, run (m));
        return pk;
    }
};

static void choppageTests()
{
    std::printf ("\n== CHOPPAGE %s (third_party/choppage, Paula's embedded build)\n", PRV_CHOPPAGE_VERSION);
    // MIDI map (CHOPPAGE's own, Model.h): notes 36..43 start break slots 1..8 (the demo is in slot 1), 44..51 FX pads,
    // 52..67 slices of the playing break. GATE (a parameter): LATCH (the default: the same key again stops), HOLD (plays
    // while held), ONE SHOT. Silence threshold: the last 0.5 s after a 2 s tail below 1e-4 (-80 dBFS)
    const int tailBlocks = (int) (2.0 * 48000 / 512), lastBlocks = (int) (0.5 * 48000 / 512);
    // P1: LATCH and HOLD as documented, note on / off
    {
        Chop c; c.demo();
        const float on = c.play (40, 36);
        const float stillAfterOff = c.play (40, 36, false);        // LATCH: the release does not stop it (by design)
        c.play (1, 36); c.play (tailBlocks); const float latchTail = c.silence (lastBlocks);   // the same key again stops it
        Chop h; h.demo(); h.hold();
        const float hOn = h.play (40, 36); h.play (1, 36, false); h.play (tailBlocks); const float holdTail = h.silence (lastBlocks);
        check (on > 1.0e-3f && stillAfterOff > 1.0e-3f && latchTail < 1.0e-4f && hOn > 1.0e-3f && holdTail < 1.0e-4f, "P1",
               fmt ("LATCH: plays (%.3f), keeps playing after the release (%.3f, by design), the key again stops it (%.2g); HOLD: plays (%.3f), the release stops it (%.2g)",
                    on, stillAfterOff, latchTail, hOn, holdTail));
        // slices of the playing break (52..67): each one sounds
        Chop sl; sl.demo(); sl.hold(); sl.play (2, 36);
        int sounded = 0; for (int n = 52; n < 68; ++n) { juce::MidiBuffer m; m.addEvent (juce::MidiMessage::noteOn (1, n, (juce::uint8) 100), 0); if (sl.run (m) + sl.play (10) > 1.0e-3f) ++sounded; }
        check (sounded == 16, "P1b", fmt ("slice notes 52..67 over the playing break: %d of 16 sound", sounded));
    }
    // P2: dense blocks (Choppage 0.17.3, 0442d41: "full MIDI blocks keep their releases"). HOLD: blocks of 1000 note on /
    // off pairs at random offsets (break keys and slice keys, every pair ending in its release); one block of 1000 note-ons
    // then a block of 1024 note-offs. Then the tail: silence
    {
        Chop c; c.demo(); c.hold();
        std::mt19937 rng (3); juce::MidiBuffer m; float pk = 0;
        for (int b = 0; b < 5; ++b)
        {
            for (int i = 0; i < 1000; ++i)
            {
                const int n = (rng() % 2) ? 36 + (int) (rng() % 2) : 52 + (int) (rng() % 16), o = (int) (rng() % 510);
                m.addEvent (juce::MidiMessage::noteOn (1, n, (juce::uint8) 100), o); m.addEvent (juce::MidiMessage::noteOff (1, n), o + 1 + (int) (rng() % (unsigned) (511 - o)));
            }
            pk = std::max (pk, c.run (m));
        }
        for (int i = 0; i < 1000; ++i) m.addEvent (juce::MidiMessage::noteOn (1, 36 + (int) (rng() % 2), (juce::uint8) 100), (int) (rng() % 512));
        pk = std::max (pk, c.run (m));
        const float held = c.play (20);
        for (int n = 0; n < 128; ++n) for (int k = 0; k < 8; ++k) m.addEvent (juce::MidiMessage::noteOff (1, n), (n * 8 + k) % 512);
        c.run (m);
        c.play (tailBlocks);
        const float tail = c.silence (lastBlocks);
        check (pk < 1.0e8f && held > 1.0e-3f && tail < 1.0e-4f, "P2", fmt ("HOLD: 5 blocks of 1000 on/off pairs, 1000 ons (held: %.3f), then 1024 offs in one block: %.2g in the last 0.5 s", held, tail));
    }
    // P2b: more events in one block than CHOPPAGE's MIDI list holds (2048): the break key pressed, 2100 other note-ons,
    // then its release at the block's end. The release must still arrive (0.17.3 keeps releases when the list is full;
    // before, events past the 2048th were dropped and the note hung - PR-AUD-033). HOLD; then the tail: silence
    {
        Chop c; c.demo(); c.hold();
        juce::MidiBuffer m;
        m.addEvent (juce::MidiMessage::noteOn (1, 36, (juce::uint8) 100), 0);
        for (int i = 0; i < 2100; ++i) m.addEvent (juce::MidiMessage::noteOn (1, 100 + i % 20, (juce::uint8) 100), 1 + i % 500);   // (unmapped keys)
        m.addEvent (juce::MidiMessage::noteOff (1, 36), 511);
        c.run (m);
        c.play (tailBlocks);
        const float tail = c.silence (lastBlocks);
        check (tail < 1.0e-4f, "P2b", fmt ("a block of 2102 events ending in the break key's release (list holds 2048): %.2g in the last 0.5 s", tail));
    }
    // P3 (PR-AUD-034): the sample replaced, cleared and reloaded from another thread while the audio thread plays it (Choppage 0.17.4,
    // 27de5ff). Pass: no crash, every sample finite. (Run under ASan and TSan for the memory-safety half of the claim.)
    {
        Chop c; c.demo(); c.demo (1);
        std::atomic<bool> run { true }; std::atomic<long> blocks { 0 }; std::atomic<bool> bad { false };
        std::thread audio ([&]
        {
            juce::MidiBuffer m; int k = 0;
            while (run.load())
            {
                if (k % 20 == 0) m.addEvent (juce::MidiMessage::noteOn (1, (k / 20) % 3 == 2 ? 52 + k % 16 : 36 + (k / 20) % 2, (juce::uint8) 110), 0);
                if (k % 20 == 10) m.addEvent (juce::MidiMessage::allNotesOff (1), 0);
                if (c.run (m) > 1.0e8f) bad = true;
                ++blocks; ++k;
            }
        });
        for (int i = 0; i < 60; ++i)
        {
            if (i % 3 == 0) c.p->clearSlot (i % 2);
            c.p->loadDemo (i % 2);
            if (i % 5 == 0) c.p->reslice (i % 2, (i % 2) == 0, 0.5f, 4);
            juce::Thread::sleep (8);
            pumpMessages();
        }
        run = false; audio.join();
        check (! bad.load() && blocks.load() > 100, "P3", fmt ("60 sample loads / clears / reslices on one thread while %ld blocks played on another: all finite", blocks.load()));
    }
    // P4: slice settings at their limits while every slice is played (bounds): random slice values (all fields, all
    // slices) between blocks, notes across the range. Pass: finite, no crash (ASan reports any out-of-bounds read).
    {
        Chop c; c.demo();
        std::mt19937 rng (11); juce::MidiBuffer m; bool ok = true;
        for (int b = 0; b < 3000; ++b)
        {
            if (b % 4 == 0)
            {
                const auto f = (ChoppageProcessor::SliceField) (rng() % (unsigned) 8);
                const float v = (rng() % 3 == 0) ? (rng() % 2 ? 0.0f : 1.0f) : (float) (rng() % 1000) / 1000.0f;
                c.p->setSliceValue (f, v, rng() % 4 == 0);
                c.p->selectSlice ((int) (rng() % 32), false);
            }
            if (b % 3 == 0) m.addEvent (juce::MidiMessage::noteOn (1, rng() % 2 ? 36 : 52 + (int) (rng() % 16), (juce::uint8) (1 + rng() % 127)), (int) (rng() % 512));
            if (b % 9 == 0) m.addEvent (juce::MidiMessage::allNotesOff (1), (int) (rng() % 512));
            ok &= c.run (m) < 1.0e8f;
        }
        check (ok, "P4", "3000 blocks of random slice settings (limits included) and notes: all finite");
    }
    // P5: state: saved, restored into a new instance, saved again - the same bytes (persistence round trip)
    {
        Chop a; a.demo(); a.p->setSliceValue ((ChoppageProcessor::SliceField) 1, 0.7f, false);
        juce::MemoryBlock s1, s2; a.p->getStateInformation (s1);
        Chop b; b.p->setStateInformation (s1.getData(), (int) s1.getSize());
        for (int i = 0; i < 2000 && b.p->isBusy(); ++i) { juce::Thread::sleep (2); pumpMessages(); }
        b.p->getStateInformation (s2);
        check (s1 == s2, "P5", fmt ("state round trip: %zu bytes saved, restored and saved again identically", s1.getSize()));
    }
    // P6: rates and block sizes: 44.1 / 48 / 88.2 / 96 kHz with blocks 32..2048 play finite and fall silent after release
    {
        bool ok = true; std::string row;
        for (double sr : { 44100.0, 48000.0, 88200.0, 96000.0 })
            for (int bs : { 32, 441, 2048 })
            {
                Chop c (sr, bs); c.demo(); c.hold();
                juce::MidiBuffer m; m.addEvent (juce::MidiMessage::noteOn (1, 36, (juce::uint8) 100), 0);
                float pk = c.run (m); for (int i = 0; i < (int) (0.5 * sr / bs); ++i) pk = std::max (pk, c.run (m));
                m.addEvent (juce::MidiMessage::noteOff (1, 36), 0); c.run (m);
                c.silence ((int) (2.0 * sr / bs));
                const float tail = c.silence ((int) (0.5 * sr / bs));
                if (! (pk > 1.0e-3f && pk < 1.0e8f && tail < 1.0e-4f)) { ok = false; row += fmt (" [%.0f/%d: peak %.3f tail %.2g]", sr, bs, pk, tail); }
            }
        check (ok, "P6", "44.1 / 48 / 88.2 / 96 kHz x blocks 32 / 441 / 2048 (HOLD): sounds, then silent after the release" + row);
    }
    // P8 (Private Beta 2, reliability): the host's transport and tempo under a playing break - stopped, started, jumped
    // back and forward, started mid-bar, tempo changed mid-play (slow, fast, the extremes a host may send), the tempo
    // gone and back, the host block size changing as it goes. Pass: no crash, every sample finite, levels bounded, the
    // break sounds while the key is held, and is silent after its release. Observation only.
    {
        struct ScriptedHead : juce::AudioPlayHead
        {
            double bpm = 170.0, ppq = 0.0; bool playing = false, hasBpm = true;
            juce::Optional<PositionInfo> getPosition() const override
            {
                PositionInfo p;
                if (hasBpm) p.setBpm (bpm);
                p.setIsPlaying (playing); p.setPpqPosition (ppq);
                p.setTimeInSeconds (ppq * 60.0 / std::max (1.0, bpm));
                return p;
            }
        } head;
        Chop c; c.demo(); c.hold();
        c.p->setPlayHead (&head);
        juce::MidiBuffer m; m.addEvent (juce::MidiMessage::noteOn (1, 36, (juce::uint8) 100), 0);
        bool finite = true; float peak = 0; int quietPhases = 0, phases = 0;
        std::string row;
        auto phase = [&] (const char* what, int blocks, std::function<void (int)> each, bool mustSound = true)
        {
            float pk = 0;
            for (int b = 0; b < blocks; ++b)
            {
                if (each) each (b);
                const int n = 32 + (b * 97) % 481;   // (32..512, within what it was prepared for: the host's block changes as it goes)
                const float v = c.run (m, nullptr, n);
                if (v >= 1.0e9f) finite = false;
                pk = std::max (pk, v);
                if (head.playing && head.hasBpm) head.ppq += n / 48000.0 * head.bpm / 60.0;
            }
            peak = std::max (peak, pk);
            if (! mustSound) { row += fmt (" [%s: %.2g, not required to sound]", what, pk); return; }
            ++phases;
            if (pk < 1.0e-3f) { ++quietPhases; row += fmt (" [%s: %.2g]", what, pk); }
        };
        phase ("stopped", 60, nullptr);
        phase ("started", 60, [&] (int b) { if (b == 0) head.playing = true; });
        phase ("jumped back to 0", 40, [&] (int b) { if (b == 0) head.ppq = 0.0; });
        phase ("jumped forward 64 beats", 40, [&] (int b) { if (b == 0) head.ppq += 64.0; });
        phase ("170 -> 90 BPM", 60, [&] (int b) { if (b == 0) head.bpm = 90.0; });
        phase ("90 -> 300 BPM", 60, [&] (int b) { if (b == 0) head.bpm = 300.0; });
        phase ("a tempo change every block", 60, [&] (int b) { head.bpm = 60.0 + (b * 37) % 240; });
        phase ("stopped mid-play", 40, [&] (int b) { if (b == 0) head.playing = false; });
        // (CHOPPAGE's design: "host stop ends every latch" - HOLD's too, so a key still held doesn't resume on restart;
        //  the key is pressed again, as the song's next note does in Paula)
        phase ("started mid-bar, key again", 40, [&] (int b) { if (b == 0) { head.playing = true; head.ppq = 7.3; head.bpm = 174.0;
                                                                                m.addEvent (juce::MidiMessage::noteOff (1, 36), 0); m.addEvent (juce::MidiMessage::noteOn (1, 36, (juce::uint8) 100), 1); } });
        phase ("no tempo from the host", 40, [&] (int b) { if (b == 0) head.hasBpm = false; });
        // (1 BPM: a sixteenth every 15 s - a slice may well have ended; finite and bounded is what counts)
        phase ("tempo back, 1 BPM", 40, [&] (int b) { if (b == 0) { head.hasBpm = true; head.bpm = 1.0; } }, false);
        phase ("999 BPM", 40, [&] (int b) { if (b == 0) head.bpm = 999.0; });
        phase ("jumping every block", 60, [&] (int b) { head.bpm = 160.0; head.ppq = (b % 2) ? 3.25 * b : 0.0; });
        // released (HOLD): silent after the tail
        m.addEvent (juce::MidiMessage::noteOff (1, 36), 0); c.run (m);
        c.silence ((int) (2.0 * 48000 / 512));
        const float tail = c.silence ((int) (0.5 * 48000 / 512));
        c.p->setPlayHead (nullptr);
        check (finite && peak < 8.0f && quietPhases == 0 && tail < 1.0e-4f, "P8",
               fmt ("transport: stop / start / jumps / start mid-bar / tempo 1..999 BPM and every block / no tempo, host blocks 32..512: "
                    "finite %d, peak %.3f, %d of %d phases sounding, %.2g after the release%s", (int) finite, peak, phases - quietPhases, phases, tail, row.c_str()));
    }
#if PRV_HOOKS
    // P7: real time: allocations and blocking locks in processBlock with notes, after warm-up (expected 0)
    {
        Chop c; c.demo(); c.hold(); juce::MidiBuffer m;
        m.addEvent (juce::MidiMessage::noteOn (1, 36, (juce::uint8) 100), 0); c.run (m);
        for (int i = 0; i < 20; ++i) { m.addEvent (juce::MidiMessage::noteOn (1, 52 + i % 16, (juce::uint8) 100), 0); c.run (m); }
        juce::AudioBuffer<float> b (2, 512); m.ensureSize (4096);
        allocations = 0; mutexLocks = 0;
        long allocs = 0, locks = 0;
        for (int i = 0; i < 2000; ++i)
        {
            if (i % 5 == 0) m.addEvent (juce::MidiMessage::noteOn (1, 52 + i % 16, (juce::uint8) 100), i % 512);
            if (i % 5 == 2) m.addEvent (juce::MidiMessage::noteOff (1, 52 + (i - 2) % 16), (i * 7) % 512);
            b.clear(); tracking = true; c.p->processBlock (b, m); tracking = false; m.clear();
        }
        allocs = allocations.load(); locks = mutexLocks.load();
        check (allocs == 0 && locks == 0, "P7", fmt ("2000 blocks of notes: %ld allocations, %ld blocking locks in processBlock", allocs, locks));
    }
#else
    info ("P7: not run in a sanitizer build (the allocation hooks are off)");
#endif
}

// ============================================================================ owner audition (Private Beta 1, NEW-018)
// CRAFTY's arpeggiator / sequencer presets (56..63) as WAVs: a C minor chord held 4 s at 48 kHz, rendered with host blocks
// of 64 and of 1024 samples. Run on main and on the beta: on main the two block sizes differ, on the beta they are the same.
static int audition (const juce::File& dir, const juce::String& tag)
{
    dir.createDirectory();
    int n = 0;
    for (int p = 56; p < std::min (64, craftyPresetCount()); ++p)
        for (int block : { 64, 1024 })
        {
            const auto x = craftyRender (p, 48000, block, { 48, 51, 55 }, 4.0, 1.0);
            juce::AudioBuffer<float> b (1, (int) x.size());
            for (int i = 0; i < (int) x.size(); ++i) b.setSample (0, i, x[(size_t) i]);
            const auto f = dir.getChildFile (juce::String::formatted ("CRAFTY_%02d_", p) + tag + juce::String::formatted ("_block%d.wav", block));
            f.deleteFile();
            juce::WavAudioFormat wav;
            std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (new juce::FileOutputStream (f), 48000, 1, 24, {}, 0));
            if (w) { w->writeFromAudioSampleBuffer (b, 0, b.getNumSamples()); ++n; }
        }
    std::printf ("wrote %d audition WAVs to %s\n", n, dir.getFullPathName().toRawUTF8());
    return n > 0 ? 0 : 1;
}

// ============================================================================ A/B between builds
static int renders (const juce::File& dir)
{
    dir.createDirectory();
    const int presets = craftyPresetCount();
    for (int p = 0; p < presets; ++p)
    {
        const auto x = craftyRender (p, 48000, 512, { 48, 55, 63 }, 1.0, 0.5);
        std::ofstream (dir.getChildFile (juce::String::formatted ("crafty_%02d.f32", p)).getFullPathName().toStdString(), std::ios::binary)
            .write ((const char*) x.data(), (std::streamsize) (x.size() * sizeof (float)));
    }
    // CRAFTY at the four host rates (for DSP-Lab's independent frequency / level analysis): preset 0, A4, 1.5 s, mono
    for (double sr : { 44100.0, 48000.0, 88200.0, 96000.0 })
    {
        const auto x = craftyRender (0, sr, 512, { 69 }, 1.5, 0.0);
        std::ofstream (dir.getChildFile (juce::String::formatted ("crafty_a4_%d.f32", (int) sr)).getFullPathName().toStdString(), std::ios::binary)
            .write ((const char*) x.data(), (std::streamsize) (x.size() * sizeof (float)));
    }
    // HELIX (Phase C: unchanged by work elsewhere): every factory preset, the same chord
    for (int p = 0; p < helixPresetCount(); ++p)
    {
        HelixSynth h; h.prepare (48000, 512); h.setValues (helixPreset (p)); h.waitTables();
        std::vector<float> x, L (512), R (512);
        for (int n : { 48, 55, 63 }) h.noteOn (n, 100, 0);
        for (int b = 0; b < 150; ++b) { if (b == 94) for (int n : { 48, 55, 63 }) h.noteOff (n, 0); h.render (L.data(), R.data(), 512); x.insert (x.end(), L.begin(), L.end()); x.insert (x.end(), R.begin(), R.end()); }
        std::ofstream (dir.getChildFile (juce::String::formatted ("helix_%02d.f32", p)).getFullPathName().toStdString(), std::ios::binary)
            .write ((const char*) x.data(), (std::streamsize) (x.size() * sizeof (float)));
    }
    Chop c; c.demo(); c.p->setSliceValue ((ChoppageProcessor::SliceField) 1, 0.7f, false);
    juce::MemoryBlock s; c.p->getStateInformation (s);
    dir.getChildFile ("choppage_state.bin").replaceWithData (s.getData(), s.getSize());
    // CHOPPAGE output for the same MIDI: one note per slice
    std::vector<float> keep; juce::MidiBuffer m;
    c.hold(); m.addEvent (juce::MidiMessage::noteOn (1, 36, (juce::uint8) 100), 0); for (int b = 0; b < 200; ++b) c.run (m, &keep);
    for (int n = 52; n < 68; ++n) { m.addEvent (juce::MidiMessage::noteOn (1, n, (juce::uint8) 100), 100); for (int b = 0; b < 20; ++b) c.run (m, &keep); }
    std::ofstream (dir.getChildFile ("choppage_slices.f32").getFullPathName().toStdString(), std::ios::binary).write ((const char*) keep.data(), (std::streamsize) (keep.size() * sizeof (float)));
    std::printf ("wrote %d CRAFTY renders, a CHOPPAGE state (%zu bytes) and its slices to %s\n", presets, s.getSize(), dir.getFullPathName().toRawUTF8());
    return 0;
}

static int loadstate (const juce::File& f)
{
    juce::MemoryBlock s; f.loadFileAsData (s);
    Chop c; c.p->setStateInformation (s.getData(), (int) s.getSize());
    for (int i = 0; i < 2000 && c.p->isBusy(); ++i) { juce::Thread::sleep (2); pumpMessages(); }
    const auto& slot = c.p->getSlot (0);
    juce::MemoryBlock again; c.p->getStateInformation (again);
    std::printf ("loaded %zu bytes: slot 0 %s, slice 1 field 1 = %.3f; saved again: %zu bytes\n", s.getSize(), bc::Session::statusText (slot.status),
                 c.p->getSliceValue ((ChoppageProcessor::SliceField) 1, false), again.getSize());
    return slot.status == bc::Session::Status::ready ? 0 : 1;
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI juce;
    if (argc > 2 && std::string (argv[1]) == "renders") return renders (juce::File (argv[2]));
    if (argc > 3 && std::string (argv[1]) == "audition") return audition (juce::File (argv[2]), argv[3]);
    if (argc > 2 && std::string (argv[1]) == "loadstate") return loadstate (juce::File (argv[2]));
    std::printf ("Paula's Revenge - built-in instrument integration tests (Tests/InstrumentTest.cpp)\n");
    const char* only = std::getenv ("PRV_ONLY");
    if (! only || std::string (only) == "crafty") craftyTests();
    if (! only || std::string (only) == "choppage") choppageTests();
    std::printf ("\n%d / %d checks passed%s\n", checks - failures, checks, failures ? " - FAILURES" : "");
    return failures ? 1 : 0;
}
