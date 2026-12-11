// Twisted Tracker - active-tail study (Beta 3.1 checkpoint 6, PB-008 / PF-007). Measurements, not a test.
//
//   prv_active_tail_study matrix [s]   Test Build 3's native matrix only (section M; s seconds a row, default 5)
//   prv_active_tail_study properties   section P only (DSP-Lab R16 part 2, properties (a)-(d), every study on)
//   prv_active_tail_study      all parts; exit 1 only if an invariant fails (determinism, take-overs never cut by the
//                              sequencer alone, no allocation while rendering)
//
// DSP-Lab's round 13 candidate (tail_active_candidate.diff: busy-mask tracking, a 1 ms raised-cosine take-over fade in
// kQuickTails shared slots, key-voice take-over) is integrated TEST-ONLY in Player: it runs only when a study tool calls
// Player::setTailStudy. The app never does, so with the study off nothing changes a sample (heritage.baseline, 152 renders).
//
// What the checkpoint 5 review asked to be investigated (TASK.md section 5), part by part:
//   A  deterministic processing order: the same events at the same samples give the same output at any block size
//   B  sequencer take-over with long fades (DSP-Lab's PF-007 case, reproduced through the integrated code)
//   C  key-voice take-over (five keys on four key voices)
//   D  saturation of the take-over slots: key bursts at one sample and spread over time; sequencer and keys together
//   E  the most voices at once and the worst-case cost per block, against real time
//   F  rapid MIDI bursts (thousands of notes, 0.25 to 2 ms apart)
// All material is synthetic (a looped sub and a swept-sine kick that peaks at once). The machine is a shared 2-CPU Linux
// container: the costs are indicative, not a native measurement.

#include <JuceHeader.h>
#include "../Source/engine/Player.h"
#include "../Source/engine/Song.h"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <mutex>
#include <new>

using namespace prv;

// ---- every allocation made while a render is being timed or checked is counted (none is allowed on the audio path)
static std::atomic<bool> gCount { false };
static std::atomic<long> gAllocs { 0 };
void* operator new (std::size_t n)
{
    if (gCount.load (std::memory_order_relaxed)) gAllocs.fetch_add (1, std::memory_order_relaxed);
    if (void* p = std::malloc (n == 0 ? 1 : n)) return p;
    throw std::bad_alloc();
}
void* operator new[] (std::size_t n) { return operator new (n); }
void operator delete (void* p) noexcept { std::free (p); }
void operator delete[] (void* p) noexcept { std::free (p); }
void operator delete (void* p, std::size_t) noexcept { std::free (p); }
void operator delete[] (void* p, std::size_t) noexcept { std::free (p); }

// ---- (section P, DSP-Lab R16 part 2 property (d)) every mutex taken on the rendering thread while tLockCount is on. Counted
// where the C library lets a program stand in for pthread_mutex_lock (glibc); elsewhere only allocations are counted.
static thread_local bool tLockCount = false;
static std::atomic<long> gLocks { 0 };
#if defined(__GLIBC__)
 #include <dlfcn.h>
 #include <pthread.h>
using MutexFn = int (*) (pthread_mutex_t*);
static std::atomic<MutexFn> gRealLock { nullptr }, gRealTryLock { nullptr };   // (constant-initialised: no guard, no recursion)
static MutexFn realMutexFn (std::atomic<MutexFn>& slot, const char* name)
{
    MutexFn f = slot.load (std::memory_order_acquire);
    if (f == nullptr) { f = (MutexFn) dlsym (RTLD_NEXT, name); slot.store (f, std::memory_order_release); }
    return f;
}
extern "C" int pthread_mutex_lock (pthread_mutex_t* m)
{
    if (tLockCount) gLocks.fetch_add (1, std::memory_order_relaxed);
    return realMutexFn (gRealLock, "pthread_mutex_lock") (m);
}
extern "C" int pthread_mutex_trylock (pthread_mutex_t* m)
{
    if (tLockCount) gLocks.fetch_add (1, std::memory_order_relaxed);
    return realMutexFn (gRealTryLock, "pthread_mutex_trylock") (m);
}
static constexpr bool kLocksCounted = true;
#else
static constexpr bool kLocksCounted = false;
#endif

namespace
{
constexpr double kOut = 48000.0;
using prv::kPi;
int failures = 0;
void check (bool ok, const char* what) { if (! ok) { ++failures; std::printf ("  ** INVARIANT FAILED: %s\n", what); } }

std::vector<int16_t> sig (const char* name)
{
    std::vector<int16_t> d;
    const bool kick = juce::String (name) == "kick";
    const int n = kick ? 9000 : 24000;
    for (int i = 0; i < n; ++i)
    {
        double v;
        if (kick) { const double t = i / 16574.0, tau = 0.012; v = 0.95 * std::sin (2 * kPi * (50.0 * t + 170.0 * tau * (1.0 - std::exp (-t / tau)))) * std::exp (-t / 0.09); }
        else      v = 0.85 * std::sin (2 * kPi * i / 300.0);   // ~28 Hz at C-3: a sub, looped
        d.push_back ((int16_t) std::lround (30000.0 * v));
    }
    return d;
}

// everyLine: a note on every line of each track; once: one note on the first line of each track (it then sustains)
std::unique_ptr<Song> makeSong (int tracks, bool everyLine, const char* material, int volume = 64, bool once = false)
{
    auto s = std::make_unique<Song>();
    s->numTracks = std::max (4, tracks); s->tempo = 255; s->speed = 1;   // speed 1 at 255 BPM: a line every 9.8 ms
    auto& in = s->instruments[0];
    in.data = sig (material); in.loopStart = 0; in.loopLength = juce::String (material) == "sub" ? (int) in.data.size() : 0; in.volume = volume;
    in.volEnv.on = false;
    for (int t = 0; t < tracks; ++t)
        for (int l = 0; l < (everyLine ? 64 : once ? 1 : 0); ++l) s->blocks[0].at (l, t) = { 37, 1, 0, 0 };
    if (once) s->speed = 31;   // (64 lines of 31 ticks: 19 s before the block repeats and the notes start again)
    return s;
}

struct Key { int at; int note; };   // a key pressed at sample 'at' (the instrument is always the first)

struct Result
{
    std::vector<float> L;
    int stolen = 0, cut = 0, maxBusy = 0, shortened = 0;
    long allocs = 0;
    double medianBlockUs = 0, maxBlockUs = 0;
};

// renders 'len' samples in blocks of 'block'; keys are applied at their exact sample, as the processor does with MIDI
struct Opt { bool skipUnsounded = false, onset = false; };

Result run (const Song& s, double tailMs, int len, int block, const std::vector<Key>& keys, bool seq, bool timed = false, Opt o = {})
{
    auto p = std::make_unique<Player>();
    p->setSampleRate (kOut); p->setSong (&s);
    p->options.model = PaulaOptions::Model::Clean; p->options.zeroOrderHold = false; p->options.eightBit = false;
    p->options.crunch8ch = false; p->options.stereoSep = 0.0f;
    p->setTailStudy (tailMs, true);
    p->setTailStudyOptions (o.skipUnsounded, o.onset);
    if (seq) p->playBlock (0);
    Result r;
    r.L.assign ((size_t) len, 0.0f);
    std::vector<float> R ((size_t) len, 0.0f);
    std::vector<double> times;
    times.reserve ((size_t) (len / std::max (1, block) + keys.size() + 2));
    size_t k = 0;
    gAllocs = 0; gCount = true;
    for (int at = 0; at < len; at += block)
    {
        // one audio block, as the processor runs it: render up to each key, press it, carry on (timed as a whole)
        const int end = std::min (len, at + block);
        const auto t0 = std::chrono::steady_clock::now();
        for (int pos = at; pos < end;)
        {
            while (k < keys.size() && keys[k].at <= pos) { p->jamNoteOn (keys[k].note, 0, 127); ++k; }
            int n = end - pos;
            if (k < keys.size()) n = std::min (n, keys[k].at - pos);
            p->render (r.L.data() + pos, R.data() + pos, n);
            pos += n;
        }
        if (timed) times.push_back (std::chrono::duration<double, std::micro> (std::chrono::steady_clock::now() - t0).count());
        r.maxBusy = std::max (r.maxBusy, p->tailsActive());
    }
    gCount = false;
    r.allocs = gAllocs.load();
    r.stolen = p->tailsStolen; r.cut = p->tailsCut; r.shortened = p->tailsShortened;
    if (! times.empty())
    {
        std::sort (times.begin(), times.end());
        r.medianBlockUs = times[times.size() / 2]; r.maxBlockUs = times.back();
    }
    return r;
}

float maxStep (const std::vector<float>& v, int from = 1, int to = 1 << 30)
{
    float m = 0;
    for (int i = std::max (1, from); i < std::min ((int) v.size(), to); ++i) m = std::max (m, std::abs (v[(size_t) i] - v[(size_t) i - 1]));
    return m;
}
// the largest second difference: a step of size a shows as a; a smooth 1 ms fade as about a x 0.002
float maxCorner (const std::vector<float>& v, int from = 2, int to = 1 << 30)
{
    float m = 0;
    for (int i = std::max (2, from); i < std::min ((int) v.size(), to); ++i) m = std::max (m, std::abs (v[(size_t) i] - 2.0f * v[(size_t) i - 1] + v[(size_t) i - 2]));
    return m;
}
float peak (const std::vector<float>& v, int from = 0, int to = 1 << 30) { float m = 0; for (int i = std::max (0, from); i < std::min ((int) v.size(), to); ++i) m = std::max (m, std::abs (v[(size_t) i])); return m; }
double db (double x) { return 20.0 * std::log10 (std::max (1e-12, x)); }
} // namespace

// ---- G. the flam at break slice points. A break chopped with 9xx offsets: the outgoing voice is still playing the break
// when the next line cuts it, and its release carries the first milliseconds of whatever comes next in the OLD
// position. When the chop points sit on the hits, that is the old loop's next hit: a short flam against the new one.
//   G1 a synthetic break whose 16 hits are exactly 4096 frames apart (on the 9xx grid), played in a shuffled order, a line
//      per hit: every cut lands exactly on the old voice's next onset (the worst case);
//   G2 the repository's own synthetic break fixture (break170.wav, 170 BPM, 32 sixteenths), chopped at the 9xx step at or
//      before each sixteenth, shuffled: realistic placement.
// For each cut: the tail's contribution (with the study - without it: the new note is untouched, so this is the outgoing
// sound times the release, nothing else), against the old sound's level in the millisecond before the cut and the new
// hit's peak. A flam: the tail rises to more than twice the level it started from (a new onset inside the release).
namespace
{
struct FlamCase { const char* name; std::unique_ptr<Song> song; double lineSamples; int lines; };

FlamCase syntheticBreak()
{
    auto s = std::make_unique<Song>();
    s->numTracks = 4; s->tempo = 125; s->speed = 6;                 // a line every 120 ms
    auto& in = s->instruments[0];
    in.rate = 4096.0 / 0.12;                                        // 4096 frames a line at C-3
    in.volume = 32; in.volEnv.on = false; in.loopLength = 0;
    juce::Random rnd (11);
    for (int h = 0; h < 16; ++h)
        for (int i = 0; i < 4096; ++i)
        {
            const double t = i / in.rate;
            double v;
            switch (h % 4)
            {
                case 0:  v = 0.9 * std::sin (2 * kPi * (50.0 * t + 100.0 * 0.015 * (1.0 - std::exp (-t / 0.015)))) * std::exp (-t / 0.12); break;   // kick
                case 2:  v = (0.6 * (rnd.nextFloat() * 2.0f - 1.0f) + 0.3 * std::sin (2 * kPi * 190.0 * t)) * std::exp (-t / 0.07); break;            // snare
                default: v = 0.35 * (rnd.nextFloat() * 2.0f - 1.0f) * std::exp (-t / 0.025) * ((i & 1) ? 1.0 : -1.0); break;                         // hats
            }
            in.data.push_back ((int16_t) std::lround (30000.0 * v));
        }
    auto& b = s->blocks[0];
    for (int l = 0; l < 32; ++l) b.at (l, 0) = { 37, 1, 9, (uint8_t) (((l * 5 + 3) % 16) * 16) };
    return { "G1 synthetic break, cuts exactly on the old voice's next hit", std::move (s), 0.12 * kOut, 32 };
}

FlamCase fixtureBreak()
{
    auto s = std::make_unique<Song>();
    s->numTracks = 4; s->tempo = 170; s->speed = 6;                 // a line a sixteenth at 170 BPM
    const auto f = juce::File (__FILE__).getParentDirectory().getChildFile ("data/beta_fixtures/break170.wav");
    juce::AudioFormatManager fm; fm.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> rd (fm.createReaderFor (f));
    if (rd == nullptr) return { "G2 break170.wav (NOT FOUND)", nullptr, 0, 0 };
    juce::AudioBuffer<float> buf ((int) rd->numChannels, (int) rd->lengthInSamples);
    rd->read (&buf, 0, buf.getNumSamples(), 0, true, true);
    auto& in = s->instruments[0];
    in.rate = rd->sampleRate; in.volume = 32; in.volEnv.on = false; in.loopLength = 0;
    for (int i = 0; i < buf.getNumSamples(); ++i)
    {
        in.data.push_back ((int16_t) std::lround (32767.0f * juce::jlimit (-1.0f, 1.0f, buf.getSample (0, i))));
        if (buf.getNumChannels() > 1) in.dataR.push_back ((int16_t) std::lround (32767.0f * juce::jlimit (-1.0f, 1.0f, buf.getSample (1, i))));
    }
    const double sixteenth = in.rate * 60.0 / 170.0 / 4.0;          // frames
    auto& b = s->blocks[0];
    for (int l = 0; l < 32; ++l) b.at (l, 0) = { 37, 1, 9, (uint8_t) std::min (255, (int) std::floor (((l * 7 + 5) % 32) * sixteenth / 256.0)) };
    return { "G2 break170.wav, chopped at the 9xx step at or before each sixteenth", std::move (s), 2.5 * 6 / 170.0 * kOut, 32 };
}

void flamStudy()
{
    std::printf ("G  the flam at break slice points (a chopped break on one track, a note every line, CLEAN)\n");
    std::vector<FlamCase> cases;
    cases.push_back (syntheticBreak());
    cases.push_back (fixtureBreak());
    for (auto& fc : cases)
    {
        std::printf ("   %s\n", fc.name);
        if (fc.song == nullptr) continue;
        const int len = (int) std::lround (fc.lines * fc.lineSamples) + 4800;
        const auto off = run (*fc.song, 0.0, len, 256, {}, true);
        struct Setting { const char* name; double ms; bool onset; };
        for (const Setting st : { Setting { "0.5 ms", 0.5, false }, Setting { "2 ms", 2.0, false }, Setting { "3 ms", 3.0, false },
                                  Setting { "2 ms, ends before an onset", 2.0, true }, Setting { "3 ms, ends before an onset", 3.0, true } })
        {
            const auto r = run (*fc.song, st.ms, len, 256, {}, true, false, { true, st.onset });
            const int T = (int) std::lround (kOut * st.ms / 1000.0);
            int cuts = 0, flams = 0;
            std::vector<double> flamDb, tailDb;
            double endCorner = 0;
            for (int l = 1; l < fc.lines; ++l)
            {
                const int expect = (int) std::lround (l * fc.lineSamples);
                int cut = -1;
                for (int i = std::max (1, expect - 16); i < std::min (len, expect + 16) && cut < 0; ++i)
                    if (r.L[(size_t) i] != off.L[(size_t) i]) cut = i;
                if (cut < 0) continue;   // (no tail: the old note had ended)
                ++cuts;
                float pre = 0, newPk = 0, tailPk = 0;
                for (int i = cut - 48; i < cut; ++i) pre = std::max (pre, std::abs (off.L[(size_t) i]));
                for (int i = cut; i < cut + 240; ++i) newPk = std::max (newPk, std::abs (off.L[(size_t) i]));
                for (int i = cut; i < cut + T + 2; ++i) tailPk = std::max (tailPk, std::abs (r.L[(size_t) i] - off.L[(size_t) i]));
                // the release's own end: the corner of the tail's contribution where it stops
                std::vector<float> d;
                for (int i = cut - 2; i < cut + T + 6; ++i) d.push_back (r.L[(size_t) i] - off.L[(size_t) i]);
                endCorner = std::max (endCorner, (double) maxCorner (d, 4));
                tailDb.push_back (db (tailPk / std::max (1e-9f, newPk)));
                if (tailPk > 2.0f * pre && tailPk > 0.003f) { ++flams; flamDb.push_back (db (tailPk / std::max (1e-9f, newPk))); }
            }
            auto med = [] (std::vector<double> v) { if (v.empty()) return -999.0; std::sort (v.begin(), v.end()); return v[v.size() / 2]; };
            auto mx  = [] (const std::vector<double>& v) { double m = -999.0; for (double x : v) m = std::max (m, x); return m; };
            std::printf ("     %-28s cuts %2d  flams %2d (tail rises > 6 dB inside the release)  flam re the new hit: median %+6.1f dB, worst %+6.1f dB"
                         "  | any tail re the new hit: median %+6.1f, worst %+6.1f dB  | releases shortened %d  | largest corner in a tail %.4f\n",
                         st.name, cuts, flams, med (flamDb), mx (flamDb), med (tailDb), mx (tailDb), r.shortened, endCorner);
        }
    }
    std::printf ("   (no study: a hard cut, no tail, no flam; the clicks a hard cut leaves at these points are DSP-Lab's product test 07)\n");
}
} // namespace

// ---- M. (checkpoint 8; DSP-Lab handover R16 s3) the native measurement matrix for Test Build 3: every rate, every block
// size and the same loads as Test Build 2's section E plus 2 / 3 ms releases and STOP, so that 24 and 32 slots compare row
// for row. Per row: mean, p99 and worst block against its real time (median and p95 at the end of the row, checkpoint 11), missed deadlines (blocks over their real time),
// the most tails and the most voices at once, and the published counters. Run as "prv_active_tail_study matrix [seconds]".
namespace
{
struct Load { const char* name; double tailMs; bool every, burst, stops; };

int matrix (double seconds)
{
    const Load loads[] = {
        { "study off",        0.0,   false, false, false },
        { "idle (study on)",  400.0, false, false, false },
        { "hard cuts",        0.0,   true,  false, false },
        { "2 ms release",     2.0,   true,  false, false },
        { "3 ms release",     3.0,   true,  false, false },
        { "400 ms tails",     400.0, true,  false, false },
        { "flood",            400.0, true,  true,  false },
        { "STOP (2 ms)",      2.0,   true,  false, true  },
    };
    std::printf ("M  native matrix (handover R16 s3). Candidate: DSP-Lab round 15, take-over slots %d, tails a voice %d. %.1f s a row.\n",
                 Player::kQuickTails, Player::kTailsPerVoice, seconds);
    std::printf ("   Loads: 16 tracks of a looped sub (volume 8) + %d key voices; 'every line' = a note every 9.8 ms; flood = 16 keys a ms;\n"
                 "   STOP = the STOP study (2 ms) with a stop and restart every 50 ms. Times include key handling, as the processor runs it.\n",
                 Player::kJamVoices);
    // (checkpoint 11, DSP-Lab's TB3 readiness request P-1) median and p95 added at the END of each row, so the columns before
    // them stay where Test Build 3's output had them
    std::printf ("   %-6s %-5s %-16s %9s %9s %9s %7s %6s %5s %6s %6s %5s %5s %5s %9s %9s\n", "rate", "block", "load", "mean us", "p99 us", "worst us",
                 "worst%", "missed", "tails", "voices", "stolen", "cut", "stops", "qpeak", "median us", "p95 us");
    for (double rate : { 44100.0, 48000.0, 96000.0, 192000.0 })
        for (int block : { 32, 128, 256, 512 })
            for (const auto& ld : loads)
            {
                auto s = makeSong (16, ld.every, "sub", 8, ! ld.every);
                auto p = std::make_unique<Player>();
                p->setSampleRate (rate); p->setSong (s.get());
                p->options.model = PaulaOptions::Model::Clean; p->options.zeroOrderHold = false; p->options.eightBit = false;
                p->options.crunch8ch = false; p->options.stereoSep = 0.0f;
                p->setTailStudy (ld.tailMs, true);
                if (ld.stops) p->setStopReleaseStudy (2.0);
                p->playBlock (0);
                const int len = (int) (rate * seconds), msS = (int) std::lround (rate / 1000.0), stopEvery = (int) std::lround (rate * 0.05);
                std::vector<float> L ((size_t) block), R ((size_t) block);
                std::vector<double> times; times.reserve ((size_t) (len / block + 2));
                for (int j = 0; j < Player::kJamVoices; ++j) p->jamNoteOn (37, 0, 127);
                int maxTails = 0, maxVoices = 0, nextBurst = msS, nextStop = stopEvery;
                gAllocs = 0; gCount = true;
                for (int at = 0; at < len; at += block)
                {
                    const int end = std::min (len, at + block);
                    const auto t0 = std::chrono::steady_clock::now();
                    for (int pos = at; pos < end;)
                    {
                        int n = end - pos;
                        if (ld.burst) n = std::min (n, nextBurst - pos);
                        if (ld.stops) n = std::min (n, nextStop - pos);
                        if (n > 0) { p->render (L.data(), R.data(), n); pos += n; }
                        if (ld.burst && pos == nextBurst) { for (int j = 0; j < 16; ++j) p->jamNoteOn (37, 0, 127); nextBurst += msS; }
                        if (ld.stops && pos == nextStop) { p->stop(); p->playBlock (0); nextStop += stopEvery; }
                    }
                    times.push_back (std::chrono::duration<double, std::micro> (std::chrono::steady_clock::now() - t0).count());
                    maxTails = std::max (maxTails, p->tailsActive());
                    maxVoices = std::max (maxVoices, p->voicesSounding() + p->tailsActive());
                }
                gCount = false;
                check (gAllocs.load() == 0, "no allocation while rendering (M)");
                const double budget = 1e6 * block / rate;
                double sum = 0; int missed = 0;
                for (double t : times) { sum += t; missed += t > budget ? 1 : 0; }
                std::sort (times.begin(), times.end());
                auto pct = [&] (double q) { return times[std::min (times.size() - 1, (size_t) std::max (1.0, std::ceil (q * (double) times.size())) - 1)]; };
                const double p99 = pct (0.99), p95 = pct (0.95), median = pct (0.50);
                const auto st = p->tailStats();
                std::printf ("   %-6.0f %-5d %-16s %9.1f %9.1f %9.1f %6.1f%% %6d %5d %6d %6d %5d %5d %5d %9.1f %9.1f\n", rate, block, ld.name,
                             sum / (double) times.size(), p99, times.back(), 100.0 * times.back() / budget, missed, maxTails, maxVoices,
                             st.stolen, st.cut, st.stops, st.quickPeak, median, p95);
                std::fflush (stdout);
            }
    std::printf ("   Missed: blocks that took longer than their own real time (a hosted runner's scheduling counts too; a driver's\n"
                 "   dropouts are not visible here). The worst block is one sample of the machine; p99 is the figure to compare.\n");
    return failures == 0 ? 0 : 1;
}
} // namespace

// ---- P. (checkpoint 10; DSP-Lab round 16 part 2, properties (a)-(d) for the product's suite) with EVERY Player study on -
// the take-over at 2 ms with skipUnsounded and stopAtOnset, the end guard (regions too, rule 0), the STOP release, the
// limiter reset - all on the CLEAN model:
//   (a) the incoming note is independent of the take-over: what it adds is that note rendered alone, within 1e-6. Its part
//       is isolated by rendering it with its sample and with the sample negated: (out(+B) - out(-B)) / 2.
//   (b) the change is zero outside its window: against every study off, the output differs only from the take-over (T, the
//       sample where the study-off engine cuts the outgoing note) to the end of the 2 ms take-over fade
//   (c) live = offline: a song rendered as the offline bounce renders (Bounce.cpp: blocks of 1024) and live in blocks of 1,
//       64, 512, 4096 and varying ones, bit for bit
//   (d) no allocation and no lock in render: allocations on every platform, mutexes where the C library allows them to be
//       counted (glibc; the native macOS / Windows run reports allocations only)
// Test-only: the studies are set here, by this tool; the app sets none of them.
static void propertiesR16()
{
    constexpr double tailMs = 2.0;
    std::printf ("\nP  (DSP-Lab R16 part 2) properties (a)-(d), every study on (take-over %.0f ms + skipUnsounded + stopAtOnset, end guard\n"
                 "   2 ms with regions and rule 0, STOP release 3 ms, limiter reset), CLEAN, 48 kHz. Locks counted here: %s\n",
                 tailMs, kLocksCounted ? "yes (glibc)" : "no (this platform: allocations only)");
    auto everyStudy = [&] (Player& p)
    {
        p.setTailStudy (tailMs, true); p.setTailStudyOptions (true, true);
        p.setEndGuardStudy (2.0, true); p.setEndGuardStudyOptions (true, 0);
        p.setStopReleaseStudy (3.0, true);
        p.setLimiterResetStudy (true);
    };
    struct Out { std::vector<float> L; long allocs = 0, locks = 0; };
    auto render = [&] (const Song& s, bool studies, int len, std::vector<int> blocks)
    {
        auto p = std::make_unique<Player>();
        p->setSampleRate (kOut); p->setSong (&s);
        p->options.model = PaulaOptions::Model::Clean; p->options.zeroOrderHold = false; p->options.eightBit = false;
        p->options.crunch8ch = false; p->options.stereoSep = 0.0f;
        if (studies) everyStudy (*p);
        p->playBlock (0);
        Out o; o.L.assign ((size_t) len, 0.0f);
        std::vector<float> R ((size_t) len, 0.0f);
        gAllocs = 0; gLocks = 0; gCount = true; tLockCount = true;
        for (int at = 0, k = 0; at < len; ++k)
        {
            const int n = std::min (blocks[(size_t) k % blocks.size()], len - at);
            p->render (o.L.data() + at, R.data() + at, n);
            at += n;
        }
        tLockCount = false; gCount = false;
        o.allocs = gAllocs.load(); o.locks = gLocks.load();
        return o;
    };
    long allocs = 0, locks = 0;
    auto tally = [&] (const Out& o) { allocs += o.allocs; locks += o.locks; };

    // (a) and (b): a looped sub on track 1 (line 0), taken over on line 4 by a kick (another instrument); quiet enough that the
    // limiter never acts, so the mix is linear
    auto pair = [] (bool withA, bool withB, bool negB)
    {
        auto s = std::make_unique<Song>();
        s->numTracks = 4; s->tempo = 255; s->speed = 1;
        auto& a = s->instruments[0]; a.data = sig ("sub"); a.loopStart = 0; a.loopLength = (int) a.data.size(); a.volume = 24; a.volEnv.on = false;
        auto& b = s->instruments[1]; b.data = sig ("kick"); b.volume = 24; b.volEnv.on = false;
        if (negB) for (auto& x : b.data) x = (int16_t) -x;
        if (withA) s->blocks[0].at (0, 0) = { 37, 1, 0, 0 };
        if (withB) s->blocks[0].at (4, 0) = { 37, 2, 0, 0 };
        return s;
    };
    const int len = 24000;
    const auto both = pair (true, true, false), bothNeg = pair (true, true, true), aOnly = pair (true, false, false), bOnly = pair (false, true, false);
    const auto plus = render (*both, true, len, { 256 }), minus = render (*bothNeg, true, len, { 256 }), alone = render (*bOnly, true, len, { 256 });
    tally (plus); tally (minus); tally (alone);
    {
        double worst = 0; int at = 0;
        for (int i = 0; i < len; ++i)
        {
            const double d = std::abs (0.5 * ((double) plus.L[(size_t) i] - minus.L[(size_t) i]) - alone.L[(size_t) i]);
            if (d > worst) { worst = d; at = i; }
        }
        std::printf ("   (a) incoming note: (out(+B) - out(-B)) / 2 against B alone: largest difference %.3g (%.1f dB) at sample %d; peak %.3f\n",
                     worst, db (worst), at, (double) peak (plus.L));
        check (peak (plus.L) < 0.7f, "the material stays below the limiter (P a: a linear mix)");
        check (worst < 1.0e-6, "the incoming note is independent of the take-over, within 1e-6 (R16 part 2 a)");
    }
    {
        const auto offBoth = render (*both, false, len, { 256 }), offA = render (*aOnly, false, len, { 256 });
        int T = -1; for (int i = 0; i < len && T < 0; ++i) if (offBoth.L[(size_t) i] != offA.L[(size_t) i]) T = i;
        int first = -1, last = -1;
        for (int i = 0; i < len; ++i) if (plus.L[(size_t) i] != offBoth.L[(size_t) i]) { if (first < 0) first = i; last = i; }
        const int window = (int) std::ceil (tailMs * kOut / 1000.0);
        std::printf ("   (b) against every study off: T (the take-over) at sample %d; outputs differ from %d to %d (%d samples; the fade is %d)\n",
                     T, first, last, last < 0 ? 0 : last - first + 1, window);
        check (T > 0 && first >= T && last >= 0 && last < T + window, "the change is zero outside the take-over window (R16 part 2 b)");
    }

    // (c): 8 tracks retriggering every line (take-overs throughout) and a sustained note on 4 more, every study on
    {
        auto s = makeSong (12, true, "sub", 8);
        for (int t = 8; t < 12; ++t) for (int l = 1; l < 64; ++l) s->blocks[0].at (l, t) = {};   // (tracks 9-12: one note each, sustained)
        const int n = 48000;
        const auto offline = render (*s, true, n, { 1024 });
        tally (offline);
        bool all = true;
        for (const auto& b : std::vector<std::pair<const char*, std::vector<int>>> {
                 { "1", { 1 } }, { "64", { 64 } }, { "512", { 512 } }, { "4096", { 4096 } }, { "varying (1 / 37 / 512 / 3 / 4096 / 128 / 900)", { 1, 37, 512, 3, 4096, 128, 900 } } })
        {
            const auto live = render (*s, true, n, b.second);
            tally (live);
            const bool eq = live.L == offline.L;
            all = all && eq;
            std::printf ("   (c) live in blocks of %s: %s\n", b.first, eq ? "bit-identical to the offline render (1024)" : "DIFFERENT from the offline render");
        }
        check (all, "live = offline at 1 / 64 / 512 / 4096 and varying blocks, every study on (R16 part 2 c)");
    }

    // (d): everything rendered above, every study on (the study-off renders are counted too)
    {
        long seen = 0;
        { std::mutex m; gLocks = 0; tLockCount = true; { std::lock_guard<std::mutex> g (m); } tLockCount = false; seen = gLocks.load(); }
        std::printf ("   (d) in render, everything above: %ld allocations, %s; the lock counter sees a std::mutex: %s\n", allocs,
                     kLocksCounted ? (juce::String (locks) + " locks").toRawUTF8() : "locks not counted on this platform",
                     kLocksCounted ? (seen > 0 ? "yes" : "NO") : "n/a");
        check (allocs == 0, "no allocation in render, every study on (R16 part 2 d)");
        if (kLocksCounted) check (seen > 0 && locks == 0, "no lock in render, every study on (R16 part 2 d)");
    }
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI juce;   // (not needed by the engine; keeps JUCE's leak checks quiet)
    if (argc > 1 && juce::String (argv[1]) == "properties") { propertiesR16(); std::printf ("\n%s\n", failures == 0 ? "All invariants hold." : "INVARIANTS FAILED."); return failures == 0 ? 0 : 1; }
    if (argc > 1 && juce::String (argv[1]) == "matrix")
        return matrix (argc > 2 ? std::max (0.5, std::atof (argv[2])) : 5.0);
    std::printf ("Twisted Tracker active-tail study (DSP-Lab round 13 candidate + round 15 changes, test-only). Take-over slots: %d, tails a voice: %d, voices: %d\n\n",
                 Player::kQuickTails, Player::kTailsPerVoice, Player::kVoices);

    // ---- A. deterministic order: 8 tracks retriggering every line, 100 ms tails, key presses at fixed samples
    {
        auto s = makeSong (8, true, "sub");
        std::vector<Key> keys;
        for (int i = 0; i < 40; ++i) keys.push_back ({ 1000 + i * 337, 25 + (i * 7) % 24 });
        const auto ref = run (*s, 100.0, 48000, 512, keys, true);
        const auto again = run (*s, 100.0, 48000, 512, keys, true);
        bool same = again.L == ref.L;
        std::printf ("A  deterministic order (8 tracks a line every 9.8 ms + 40 keys, 100 ms tails; %d take-overs, %d cut)\n", ref.stolen, ref.cut);
        for (int b : { 1, 7, 64, 256, 2048 })
        {
            const auto o = run (*s, 100.0, 48000, b, keys, true);
            const bool eq = o.L == ref.L;
            same = same && eq;
            std::printf ("   block %4d: %s\n", b, eq ? "bit-identical to block 512" : "DIFFERENT");
        }
        {
            // (if the order differs, is it the engine's own, with the study off?)
            const auto off512 = run (*s, 0.0, 48000, 512, keys, true), off7 = run (*s, 0.0, 48000, 7, keys, true);
            std::printf ("   study off, block 7 against 512: %s\n", off7.L == off512.L ? "bit-identical" : "DIFFERENT (the engine's own)");
        }
        check (same, "the same events give the same output at every block size and on a second run");
        check (ref.allocs == 0, "no allocation while rendering (A)");
        std::printf ("\n");
    }

    // ---- B. sequencer take-over with long fades (DSP-Lab product test 07 section 4: 4 tracks, a note every line)
    {
        std::printf ("B  sequencer take-over, 4 tracks, a note every line (9.8 ms), 1 s, after the first line:\n");
        std::printf ("   largest step (first difference) and corner (second difference: a step shows at its size, a 1 ms fade\n");
        std::printf ("   of full scale at about 0.002). DSP-Lab's figures are on other material and are not comparable directly.\n");
        for (const char* m : { "sub", "kick" })
        {
            auto s = makeSong (4, true, m);
            const auto off = run (*s, 0.0, 48000, 256, {}, true);
            std::printf ("   %-5s no study (hard cut): step %.4f  corner %.4f\n", m, maxStep (off.L, 480), maxCorner (off.L, 480));
            for (double f : { 2.0, 30.0, 100.0, 400.0 })
            {
                const auto r = run (*s, f, 48000, 256, {}, true);
                std::printf ("   %-5s fade %3.0f ms: step %.4f  corner %.4f   take-overs %4d  cut %d  busy at most %d\n",
                             m, f, maxStep (r.L, 480), maxCorner (r.L, 480), r.stolen, r.cut, r.maxBusy);
                check (r.cut == 0, "the sequencer alone never cuts a take-over (B)");
            }
        }
        std::printf ("\n");
    }

    // ---- C. key-voice take-over: five keys 50 ms apart on four key voices; the fifth takes over the first
    {
        auto s = makeSong (4, false, "sub");
        std::vector<Key> keys;
        for (int i = 0; i < 5; ++i) keys.push_back ({ 2400 * (i + 1), 37 });
        const int at = keys.back().at;
        const auto off = run (*s, 0.0, 24000, 256, keys, false);
        std::printf ("C  key-voice take-over (looped sub, 5 keys on %d key voices; DSP-Lab: today 0.0098, candidate 0.0030)\n", Player::kJamVoices);
        std::printf ("   no study: step at the take-over %.4f  corner %.4f\n", maxStep (off.L, at - 2, at + 96), maxCorner (off.L, at - 2, at + 96));
        for (double f : { 2.0, 3.0 })
        {
            const auto r = run (*s, f, 24000, 256, keys, false);
            std::printf ("   %.0f ms tails: step at the take-over %.4f  corner %.4f\n", f, maxStep (r.L, at - 2, at + 96), maxCorner (r.L, at - 2, at + 96));
        }
        std::printf ("\n");
    }

    // ---- D. saturation of the take-over slots (instrument at volume 8, so that sums stay under the output's 0.9 limit)
    {
        std::printf ("D1 key burst: N keys at ONE sample (a chord preview, a host sending a chord), one key sounding before.\n");
        std::printf ("   Peak of the 5 ms after the burst re ONE key pressed alone (4 key voices: +12 dB is four in phase).\n");
        std::printf ("   DSP-Lab's candidate as given, then with 'a note replaced before it sounded leaves no tail'.\n");
        for (const char* m : { "kick", "sub" })
            for (double f : { 2.0, 400.0 })
            {
                auto s = makeSong (4, false, m, 8);
                const auto one = run (*s, 0.0, 12000, 256, { { 4800, 37 } }, false);
                const float ref = peak (one.L, 4800, 4800 + 240);
                for (int n : { 4, 8, 16, 32, 64, 128 })
                {
                    std::vector<Key> keys { { 0, 37 } };
                    for (int i = 0; i < n; ++i) keys.push_back ({ 4800, 37 });
                    const auto off = run (*s, 0.0, 12000, 256, keys, false);
                    const auto r = run (*s, f, 12000, 256, keys, false);
                    const auto u = run (*s, f, 12000, 256, keys, false, false, { true, false });
                    std::printf ("   %-4s %3.0f ms  N %3d: no study %+5.1f dB | candidate %+5.1f dB, take-overs %3d, cut %3d, busy %2d | no tail if unheard %+5.1f dB, take-overs %3d, cut %d\n",
                                 m, f, n, db (peak (off.L, 4800, 5040) / ref), db (peak (r.L, 4800, 5040) / ref), r.stolen, r.cut, r.maxBusy,
                                 db (peak (u.L, 4800, 5040) / ref), u.stolen, u.cut);
                }
            }
        std::printf ("\nD2 key burst spread over time: 64 keys, s ms apart, 400 ms tails, volume 8. From the burst on: largest step,\n");
        std::printf ("   corner, take-overs, cuts (candidate as given | no tail if unheard)\n");
        for (const char* m : { "sub", "kick" })
            for (double sp : { 0.02, 0.05, 0.1, 0.25, 0.5, 1.0 })
            {
                auto s = makeSong (4, false, m, 8);
                std::vector<Key> keys { { 0, 37 } };
                for (int i = 0; i < 64; ++i) keys.push_back ({ 4800 + (int) std::lround (i * sp * 48.0), 37 });
                const auto off = run (*s, 0.0, 24000, 256, keys, false);
                const auto r = run (*s, 400.0, 24000, 256, keys, false);
                const auto u = run (*s, 400.0, 24000, 256, keys, false, false, { true, false });
                std::printf ("   %-4s every %.2f ms: no study step %.4f corner %.4f | step %.4f corner %.4f take-overs %2d cut %2d busy %2d | step %.4f corner %.4f cut %d\n",
                             m, sp, maxStep (off.L, 4800), maxCorner (off.L, 4800), maxStep (r.L, 4800), maxCorner (r.L, 4800), r.stolen, r.cut, r.maxBusy,
                             maxStep (u.L, 4800), maxCorner (u.L, 4800), u.cut);
            }
        std::printf ("\nD3 sequencer and keys at one sample: 16 tracks retrigger on every line (400 ms tails, every tail busy)\n");
        std::printf ("   and the four key voices are re-pressed on the same samples: %d take-overs at once at most\n", Player::kVoices);
        {
            auto s = makeSong (16, true, "sub", 8);
            std::vector<Key> keys;
            const int line = (int) std::lround (kOut * 2.5 / 255.0);   // (a line at speed 1, 255 BPM, in samples)
            for (int l = 0; l < 64; ++l) for (int j = 0; j < Player::kJamVoices; ++j) keys.push_back ({ l * line, 37 });
            const auto r = run (*s, 400.0, 64 * line, 256, keys, true);
            std::printf ("   take-overs %d  cut %d  busy at most %d (of %d tails and %d take-over slots)\n",
                         r.stolen, r.cut, r.maxBusy, Player::kVoices * Player::kTailsPerVoice, Player::kQuickTails);
            check (r.cut == 0, "every voice can hand over at the same sample (D3)");
            check (r.allocs == 0, "no allocation while rendering (D3)");
        }
        std::printf ("\n");
    }

    // ---- E. the most voices at once, and the cost per block against real time
    {
        std::printf ("E  cost per block (median and worst of the timed blocks, 10 s at 48 kHz) against the block's real time.\n");
        std::printf ("   The worst block includes the shared machine's scheduling; the median is the figure to compare.\n");
        struct Cfg { const char* name; double ms; bool every, burst; };
        const Cfg cfgs[] = {
            { "16 tracks + 4 keys sounding, study off",                     0.0,   false, false },
            { "the same, study on, no tail sounding (idle cost)",           400.0, false, false },
            { "16 tracks a line every 9.8 ms, study off (hard cuts)",       0.0,   true,  false },
            { "the same, 400 ms tails (every tail busy)",                   400.0, true,  false },
            { "the same + 16-key bursts every 1 ms (take-over slots full)", 400.0, true,  true  },
        };
        for (int block : { 512, 128, 32 })
        {
            const double budgetUs = 1e6 * block / kOut;
            std::printf ("   block %d (%.0f us):\n", block, budgetUs);
            for (const auto& c : cfgs)
            {
                auto s = makeSong (16, c.every, "sub", 8, ! c.every);
                std::vector<Key> keys;
                for (int j = 0; j < Player::kJamVoices; ++j) keys.push_back ({ 0, 37 });
                if (c.burst) for (int t = 48; t < 480000; t += 48) for (int j = 0; j < 16; ++j) keys.push_back ({ t, 37 });
                const auto r = run (*s, c.ms, 480000, block, keys, true, true);
                std::printf ("     %-62s median %6.1f us (%4.1f %%)  worst %7.1f us (%5.1f %%)  busy at most %2d  cut %d\n",
                             c.name, r.medianBlockUs, 100.0 * r.medianBlockUs / budgetUs, r.maxBlockUs, 100.0 * r.maxBlockUs / budgetUs, r.maxBusy, r.cut);
                check (r.allocs == 0, "no allocation while rendering (E)");
            }
        }
        std::printf ("   Bound: %d voices + %d tails + %d take-over fades = %d voice renders a sample at most.\n\n",
                     Player::kVoices, Player::kVoices * Player::kTailsPerVoice, Player::kQuickTails,
                     Player::kVoices * (1 + Player::kTailsPerVoice) + Player::kQuickTails);
    }

    // ---- F. rapid MIDI bursts
    {
        std::printf ("F  rapid MIDI: 2000 keys, one every s ms, kick (peaks at once) at volume 8. Largest step and corner, peak re\n");
        std::printf ("   one key, cost\n");
        auto s = makeSong (4, false, "kick", 8);
        const auto one = run (*s, 0.0, 9000, 256, { { 0, 37 } }, false);
        for (double f : { 0.0, 2.0, 400.0 })
            for (double sp : { 0.25, 0.5, 1.0, 2.0 })
            {
                std::vector<Key> keys;
                for (int i = 0; i < 2000; ++i) keys.push_back ({ (int) std::lround (i * sp * 48.0), 25 + (i * 5) % 36 });
                const int len = keys.back().at + 9600;
                const auto t0 = std::chrono::steady_clock::now();
                const auto r = run (*s, f, len, 256, keys, false);
                const double secs = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count();
                std::printf ("   %s every %.2f ms: step %.4f  corner %.4f  peak %+5.1f dB  take-overs %4d  cut %4d  busy at most %2d  render %4.1f %% of real time\n",
                             f <= 0.0 ? "no study    " : f < 10.0 ? "2 ms tails  " : "400 ms tails", sp, maxStep (r.L), maxCorner (r.L), db (peak (r.L) / peak (one.L)),
                             r.stolen, r.cut, r.maxBusy, 100.0 * secs / (len / kOut));
                check (r.allocs == 0, "no allocation while rendering (F)");
            }
        std::printf ("\n");
    }

    // ---- G. the "flam" at break slice points (checkpoint 5 review, section 4)
    flamStudy();

    // ---- H. (checkpoint 7, DSP-Lab round 15) a song replaced while tails sound; the STOP release study; the published counters
    {
        std::printf ("\nH  (DSP-Lab round 15) song replacement, STOP and the counters (sub sustaining on 4 tracks, CLEAN, 400 ms tails)\n");
        auto render = [] (Player& p, std::vector<float>& L, int n)
        {
            std::vector<float> R ((size_t) n, 0.0f); L.assign ((size_t) n, 0.0f);
            for (int at = 0; at < n; at += 256) p.render (L.data() + at, R.data() + at, std::min (256, n - at));
        };
        auto setUp = [] (Player& p, const Song& s, double tailMs)
        {
            p.setSampleRate (kOut); p.setSong (&s);
            p.options.model = PaulaOptions::Model::Clean; p.options.zeroOrderHold = false; p.options.eightBit = false;
            p.options.crunch8ch = false; p.options.stereoSep = 0.0f;
            p.setTailStudy (tailMs, true);
        };
        // H1: replaceSong's order (stop, then the new song). Song B has a loud kick as instrument 1 and no notes: after the
        // switch nothing may sound. Before round 15's fix the 400 ms tails went on reading B's instrument 1.
        {
            auto a = makeSong (4, true, "sub");
            auto b = makeSong (4, false, "kick");
            for (double ms : { 400.0, 2.0 })
            {
                auto p = std::make_unique<Player>(); setUp (*p, *a, ms);
                p->playBlock (0);
                std::vector<float> L; render (*p, L, 24000);
                p->stop(); p->setSong (b.get());
                const int left = p->tailsActive();
                render (*p, L, 24000);
                std::printf ("   H1 %3.0f ms tails, song replaced while they sound: tails left %d, peak after %+6.1f dB re full scale\n", ms, left, db (peak (L)));
                check (left == 0 && db (peak (L)) < -60.0, "a replaced song leaves no tail: nothing reads the new song's data (H1)");
            }
        }
        // H2: STOP over a sustaining sub; today (hard cut) against the round 15 study's release (2 and 3 ms); and heritage
        {
            auto s = makeSong (4, false, "sub", 64, true);
            for (double rel : { 0.0, 2.0, 3.0 })
                for (bool heritage : { false, true })
                {
                    if (rel <= 0.0 && heritage) continue;
                    auto p = std::make_unique<Player>(); setUp (*p, *s, 0.0);
                    if (heritage) { p->options.model = PaulaOptions::Model::A500; p->options.zeroOrderHold = true; }
                    p->setStopReleaseStudy (rel);
                    p->playBlock (0);
                    std::vector<float> L1, L2; render (*p, L1, 12000);
                    p->stop();
                    render (*p, L2, 4800);
                    std::vector<float> both (L1.end() - 4, L1.end()); both.insert (both.end(), L2.begin(), L2.end());
                    const int relLen = (int) std::lround (kOut * rel / 1000.0);
                    const float after = peak (L2, relLen + 48);   // (1 ms after the release: the output stage may ring for a moment)
                    std::printf ("   H2 STOP, %s%s: largest step %.4f, corner %.4f; peak 1 ms after the release %+6.1f dB; STOP releases %d\n",
                                 rel <= 0.0 ? "today (hard cut)  " : rel < 2.5 ? "2 ms release      " : "3 ms release      ", heritage ? " A500 (heritage: off unless asked)" : " CLEAN",
                                 maxStep (both), maxCorner (both), db (after), p->stopReleases);
                    check (heritage || db (after) < -60.0, "STOP is prompt: below -60 dB 1 ms after the release (H2)");
                    check (heritage || rel <= 0.0 || p->stopReleases > 0, "the release acts on CLEAN when switched on (H2)");
                    check (! heritage || p->stopReleases == 0, "heritage models keep the hard cut unless heritageToo (H2)");
                }
        }
        // H3: the counters published once a block (relaxed atomics) agree with the engine's own; reset clears them
        {
            auto s = makeSong (16, true, "sub", 8);
            auto p = std::make_unique<Player>(); setUp (*p, *s, 400.0);
            p->playBlock (0);
            std::vector<float> L; render (*p, L, 9600);
            for (int j = 0; j < 64; ++j) p->jamNoteOn (37, 0, 127);
            render (*p, L, 4800);
            const auto t = p->tailStats();
            std::printf ("   H3 counters: stolen %d (engine %d), cut %d (engine %d), peak quick slots %d of %d, peak tails %d\n",
                         t.stolen, p->tailsStolen, t.cut, p->tailsCut, t.quickPeak, Player::kQuickTails, t.tailPeak);
            check (t.stolen == p->tailsStolen && t.cut == p->tailsCut && t.quickPeak <= Player::kQuickTails, "published counters equal the engine's (H3)");
            p->resetTailStats(); render (*p, L, 256);
            const auto z = p->tailStats();
            check (z.stolen == 0 && z.cut == 0, "resetTailStats clears them at the next block (H3)");
        }
        // H4 (checkpoint 8, DSP-Lab round 15 point 1) STOP over voices already fading for longer than the release: a track
        // voice in its 5 ms switch-off fade, and 400 ms anti-click tails. Before checkpoint 8 the track voice kept its own
        // fade (up to 5 ms) past a 0.5 or 2 ms release. Everything must end within the release, from the gain it had.
        {
            auto held = makeSong (4, false, "sub", 64, true);   // (sustaining: switched off, its voices fade over 5 ms)
            auto lines = makeSong (4, true, "sub");             // (a note every line: 400 ms tails pile up)
            for (double rel : { 0.5, 2.0 })
                for (bool longTails : { false, true })
                {
                    auto p = std::make_unique<Player>(); setUp (*p, longTails ? *lines : *held, longTails ? 400.0 : 0.0);
                    p->setStopReleaseStudy (rel);
                    p->playBlock (0);
                    std::vector<float> L1, L2, L3; render (*p, L1, 12000);
                    if (! longTails) p->setInstrumentOn (0, 0);   // (then 1 ms into its 5 ms fade)
                    render (*p, L2, 48);
                    p->stop();
                    render (*p, L3, 4800);
                    std::vector<float> both (L2.end() - 4, L2.end()); both.insert (both.end(), L3.begin(), L3.end());
                    const int relLen = (int) std::lround (kOut * rel / 1000.0);
                    const float after = peak (L3, relLen + 48);
                    std::printf ("   H4 STOP %.1f ms release over %s: largest step %.4f; peak 1 ms after the release %+6.1f dB\n",
                                 rel, longTails ? "400 ms tails        " : "a 5 ms switch-off fade", maxStep (both), db (after));
                    check (db (after) < -60.0, "a fade longer than the STOP release ends within it (H4)");
                }
        }
        // H5 (checkpoint 8) with every study off - the app - the counters stay at zero and nothing is published; a reset
        // still applies
        {
            auto s = makeSong (16, true, "sub", 8);
            auto p = std::make_unique<Player>(); setUp (*p, *s, 0.0);
            p->playBlock (0);
            std::vector<float> L; render (*p, L, 9600);
            for (int j = 0; j < 64; ++j) p->jamNoteOn (37, 0, 127);
            render (*p, L, 4800);
            const auto t = p->tailStats();
            p->resetTailStats(); render (*p, L, 256);
            const auto z = p->tailStats();
            std::printf ("   H5 every study off: published stolen %d cut %d peaks %d / %d; after a reset %d\n", t.stolen, t.cut, t.quickPeak, t.tailPeak, z.stolen);
            check (t.stolen == 0 && t.cut == 0 && t.quickPeak == 0 && t.tailPeak == 0 && p->tailsActive() == 0, "studies off: no tails, counters zero (H5)");
        }
    }
    // ---- P. (checkpoint 10) DSP-Lab round 16 part 2's properties, every study on
    propertiesR16();
    std::printf ("\n%s\n", failures == 0 ? "All invariants hold." : "INVARIANTS FAILED.");
    return failures == 0 ? 0 : 1;
}
