// Paula's Revenge - (PW.6 corrections, R05) a studio song's load, the whole engine as the app runs it (Player::render): sixteen tracks of jungle
// at 174 BPM - eight sampled instruments with their filters and envelopes, six built-in synths, two hosted plug-in instruments (stand-ins that
// cost what a small synth does) - with built-in and hosted effects on instruments, tracks, groups, sends and the master, everything in subgroups,
// automation running in every block. Then the same song with its modulation: sixteen instrument banks (four sources, two or three routes each:
// filter, envelopes, synth controls, effects, WIDTH) and twelve mixer banks (volume, pan, sends, effects, EQ points).
// Measurements of this machine, not pass / fail - except: nothing allocates while it plays, the output is finite, the modulation moves the sound
#include "engine/Player.h"
#include "engine/BuiltinSynths.h"
#include "engine/Modulation.h"
#include "engine/MixRouting.h"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <new>
#include <string>
#include <vector>

using namespace prv;

static thread_local bool counting = false;
static std::atomic<long> allocs { 0 };
void* operator new (std::size_t n) { if (counting) allocs.fetch_add (1); if (void* p = std::malloc (n ? n : 1)) return p; throw std::bad_alloc(); }
void* operator new[] (std::size_t n) { return operator new (n); }
void operator delete (void* p) noexcept { std::free (p); }
void operator delete[] (void* p) noexcept { std::free (p); }
void operator delete (void* p, std::size_t) noexcept { std::free (p); }
void operator delete[] (void* p, std::size_t) noexcept { std::free (p); }

namespace
{
int failures = 0;
#define STUDY_CHECK(c) do { if (! (c)) { std::printf ("FAIL %s:%d  %s\n", __FILE__, __LINE__, #c); ++failures; } } while (0)

struct HostedSynth : PluginSynth   // (a stand-in for a hosted plug-in instrument: eight detuned saws through a filter)
{
    double ph[8] {}, f = 0; float cut = 0.4f, z = 0; int held = 0;
    void prepare (double, int) override {}
    void noteOn (int n, int, int) override { f = 440.0 * std::pow (2.0, (n - 69) / 12.0) / 48000.0; ++held; }
    void noteOff (int, int) override { held = std::max (0, held - 1); }
    void allNotesOff (int) override { held = 0; }
    void pitchBend (int, int) override {}
    void controller (int, int, int) override {}
    void setParameter (int, float v) override { cut = v; }
    void render (float* l, float* r, int n) override
    {
        for (int i = 0; i < n; ++i)
        {
            float s = 0;
            if (held > 0) for (int k = 0; k < 8; ++k) { ph[k] += f * (1.0 + 0.002 * (k - 3.5)); ph[k] -= std::floor (ph[k]); s += (float) (2.0 * ph[k] - 1.0) * 0.05f; }
            z += (s - z) * (0.02f + 0.6f * cut); l[i] = r[i] = z;
        }
    }
};
struct HostedFx : Effect            // (a stand-in for a hosted effect: a saturator with a tone control)
{
    float p[4] { 0.5f, 0.5f, 0.5f, 0.5f }, zl = 0, zr = 0;
    void prepare (double) override {}
    void reset() override { zl = zr = 0; }
    void process (float* l, float* r, int n, const float*, double) override
    {
        const float g = 1.0f + 3.0f * p[0], c = 0.05f + 0.9f * p[1];
        for (int i = 0; i < n; ++i) { zl += (std::tanh (l[i] * g) - zl) * c; zr += (std::tanh (r[i] * g) - zr) * c; l[i] = zl; r[i] = zr; }
    }
    void setParameter (int i, float x) override { if (i >= 0 && i < 4) p[i] = x; }
};

std::unique_ptr<Song> studioSong (bool modulated)
{
    auto s = std::make_unique<Song>();
    s->numTracks = kMaxTracks; s->tempo = 174; s->speed = 6;
    auto& mx = s->mixer;
    const char* synths[] = { kSubKey, kGrainKey, kSubKey, kSubKey, kGrainKey, kSubKey };
    for (int i = 0; i < 16; ++i)
    {
        auto& in = s->instruments[(size_t) i];
        if (i < 8)
        {
            in.data.resize (24000); in.dataR.resize (24000); uint32_t rnd = 1234u + (uint32_t) i;
            for (int k = 0; k < 24000; ++k) { rnd = rnd * 1664525u + 1013904223u; const float e = std::exp (-(float) (k % 6000) / 1800.0f); in.data[(size_t) k] = (int16_t) (((int) (rnd >> 16) - 32768) * 0.4f * e); in.dataR[(size_t) k] = (int16_t) (in.data[(size_t) k] / 2); }
            in.volEnv = { true, 0.002f, 0.2f, 0.7f, 0.1f }; in.filter = FilterType::LowPass; in.cutoff = 3000.0f; in.filterModel = i % 2 == 0 ? 0 : 4; in.filterEnvAmount = 1.5f;
        }
        else if (i < 14) makeBuiltin (in, synths[i - 8]);
        else { in.plugin = true; in.pluginKey = "hosted"; in.pluginName = "HOSTED"; }
        initFxSlot (mx.slot (instrumentSlot (i, 0)), i % 3 == 0 ? FxType::Drive : i % 3 == 1 ? FxType::Filter : FxType::Chorus);
        auto& ts = mx.slot (trackSlot (i, 0));
        if (i % 4 == 3) { ts.type = FxType::Plugin; ts.pluginKey = "fx"; ts.pluginName = "FX"; } else initFxSlot (ts, i % 2 ? FxType::Phaser : FxType::Compressor);
        mixroute::setTrackDest (mx, i, 1 + i / 4);   // (four subgroups)
    }
    for (int g = 0; g < 4; ++g) { initFxSlot (mx.slot (groupSlot (g, 0)), FxType::Compressor); initFxSlot (mx.slot (groupSlot (g, 1)), FxType::Drive); }
    initFxSlot (mx.slot (returnSlot (0, 0)), FxType::DubDelay); initFxSlot (mx.slot (returnSlot (1, 0)), FxType::Reverb);
    initFxSlot (mx.slot (masterSlot (0)), FxType::Compressor);
    auto& b = s->blocks[0]; b.lines = 64;
    for (int t = 0; t < kMaxTracks; ++t) for (int l = 0; l < 64; l += t < 8 ? 4 : 8) { b.at (l + (t % 4), t) = { (uint8_t) (25 + (l / 4 + t * 3) % 24), (uint8_t) (t + 1), 0, 0 }; }
    auto lane = [&] (int target, int param) { AutoLane a; a.target = target; a.param = param; for (int k = 0; k <= 8; ++k) a.points.push_back ({ (float) k * 8.0f, k % 2 ? 0.8f : 0.3f, 0.0f }); b.lanes.push_back (a); };
    for (int t = 0; t < 8; ++t) { lane (trackSlot (t, 0), 1); lane (kModStripBase + t, 0); }
    lane (masterSlot (0), 0); lane (groupSlot (0, 0), 0);
    auto route = [] (Modulator& md, int k, int target, int param, float a) { ModRoute r; r.target = target; r.param = param; r.amount = a; r.base = 0.5f; md.route[k] = r; };
    const float k = modulated ? 1.0f : 0.0f;
    if (modulated)
        for (int i = 0; i < 16; ++i)
        {
            auto& in = s->instruments[(size_t) i]; in.bank.p = std::make_unique<ModBank> (makeModBank()); auto& bk = *in.bank.get();
            const int strip = kModInstStripBase + i, own = kAutoInstrumentBase + i;
            if (i < 8) { route (bk.src[0], 0, strip, kShapeCutoff, 0.25f * k); route (bk.src[0], 1, strip, kShapeReso, 0.2f); route (bk.src[kBankEnv0], 0, strip, kShapeEnvAmt, 0.2f); route (bk.src[kBankEnv0], 1, strip, kShapeVolD, 0.2f); }
            else { route (bk.src[0], 0, own, 1, 0.2f); route (bk.src[0], 1, own, 2, 0.15f); route (bk.src[kBankEnv0], 0, own, 3, 0.2f); route (bk.src[kBankEnv0], 1, strip, 1, 0.1f); }
            route (bk.src[kBankDraw0], 0, instrumentSlot (i, 0), 1, 0.2f); route (bk.src[kBankDraw0], 1, strip, kShapeWidth, 0.2f); route (bk.src[1], 0, instrumentSlot (i, 0), 0, 0.1f); route (bk.src[1], 1, strip, 2, 0.3f);
        }
    if (modulated)
        for (int c : { 0, 1, 2, 3, 4, 5, kChanBankGroup, kChanBankGroup + 1, kChanBankGroup + 2, kChanBankGroup + 3, kChanBankReturn, kChanBankMaster })
        {
            mx.chanBank[c].p = std::make_unique<ModBank> (makeModBank()); auto& bk = *mx.chanBank[c].get();
            const int slot = c < kChanBankGroup ? trackSlot (c, 0) : c < kChanBankReturn ? groupSlot (c - kChanBankGroup, 0) : c < kChanBankMaster ? returnSlot (0, 0) : masterSlot (0);
            const int strip = c < kChanBankGroup ? kModStripBase + c : c < kChanBankReturn ? kModGroupStripBase + c - kChanBankGroup : c < kChanBankMaster ? kModReturnStripBase : kModMasterStrip;
            route (bk.src[0], 0, slot, 1, 0.2f); route (bk.src[1], 0, strip, 0, 0.1f); route (bk.src[kBankDraw0], 0, slot, 2, 0.15f); if (c < kChanBankReturn) route (bk.src[1], 1, strip, 3, 0.2f);
        }
    return s;
}

struct Run { double mean = 0, p99 = 0, worst = 0; long allocations = 0; int late = 0, blocks = 0; bool finite = true; std::vector<float> out; };
Run play (const Song& song, double sr, int n, double seconds)
{
    auto p = std::make_unique<Player>();
    p->setSampleRate (sr); if (const char* e = std::getenv ("EXACT")) p->exactStep = std::atoi (e); if (const char* e = std::getenv ("FINE")) p->mixer().setFineStep (std::atoi (e));
    p->synths().factory = [] (int, const Instrument& in, double r) -> std::unique_ptr<PluginSynth> { if (in.isBuiltin()) return createBuiltinSynth (in, r); return std::make_unique<HostedSynth>(); };
    p->mixer().pluginFactory = [] (int, const FxSlot&, double) { return std::make_unique<HostedFx>(); };
    p->setSong (&song); p->synths().syncNow (song, sr); p->mixer().syncEffectsNow (song.mixer);
    p->playBlock (0);
    std::vector<float> l ((size_t) n), r ((size_t) n);
    for (int i = 0; i < 100; ++i) p->render (l.data(), r.data(), n);   // (warm)
    Run res; res.blocks = (int) (seconds * sr / n);
    std::vector<double> us; us.reserve ((size_t) res.blocks); res.out.reserve ((size_t) res.blocks);
    allocs = 0;
    for (int i = 0; i < res.blocks; ++i)
    {
        counting = true; const auto t0 = std::chrono::steady_clock::now();
        p->render (l.data(), r.data(), n);
        const auto t1 = std::chrono::steady_clock::now(); counting = false;
        us.push_back (std::chrono::duration<double, std::micro> (t1 - t0).count());
        for (int j = 0; j < n; ++j) res.finite = res.finite && std::isfinite (l[(size_t) j]) && std::isfinite (r[(size_t) j]);
        res.out.push_back (l[(size_t) n / 2]);
    }
    res.allocations = allocs.load();
    const double budget = n * 1e6 / sr;
    for (double u : us) { res.mean += u; res.worst = std::max (res.worst, u); res.late += u > budget; }
    res.mean /= (double) us.size(); std::sort (us.begin(), us.end()); res.p99 = us[us.size() * 99 / 100];
    return res;
}
}

int main (int argc, char** argv)
{
    const double secs = argc > 1 ? std::atof (argv[1]) : 6.0;
    const auto plain = studioSong (false), moved = studioSong (true);
    int routes = 0; for (const auto& in : moved->instruments) if (in.bank) routes += in.bank.get()->routes(); for (const auto& c : moved->mixer.chanBank) if (c) routes += c.get()->routes();
    int builtins = 0, hosted = 0; for (int k = 0; k < kTotalSlots; ++k) { const auto t = plain->mixer.slot (k).type; builtins += isBuiltinFx (t); hosted += t == FxType::Plugin; }
    std::printf ("== PW.6 corrections, R05: a studio song - 16 tracks, 16 instruments (8 sampled, 6 built-in, 2 hosted stand-ins), 4 subgroups, %d built-in and %d hosted-stand-in effects, 18 automation lanes; with 28 banks and %d routes\n", builtins, hosted, routes);
    std::printf ("%-7s %-6s | %-41s | %-41s | the modulation\n%-7s %-6s | %8s %8s %8s %7s %5s | %8s %8s %8s %7s %5s |\n", "rate", "block", "the song without modulation", "the song with it", "", "", "mean us", "p99 us", "max us", "CPU %", "late", "mean us", "p99 us", "max us", "CPU %", "late");
    long worstAllocs = 0; bool finite = true, movesIt = true;
    struct Case { double sr; int n; };
    for (const auto& c : { Case { 48000, 256 }, Case { 48000, 128 }, Case { 48000, 512 }, Case { 44100, 256 }, Case { 96000, 256 } })
    {
        const auto a = play (*plain, c.sr, c.n, secs), b = play (*moved, c.sr, c.n, secs);
        const double budget = c.n * 1e6 / c.sr;
        std::printf ("%-7.1f %-6d | %8.1f %8.1f %8.1f %6.2f%% %5d | %8.1f %8.1f %8.1f %6.2f%% %5d | +%.1f us (%.2f%% of a core)\n", c.sr / 1000.0, c.n, a.mean, a.p99, a.worst, 100 * a.mean / budget, a.late, b.mean, b.p99, b.worst, 100 * b.mean / budget, b.late,
                     b.mean - a.mean, 100 * (b.mean - a.mean) / budget);
        worstAllocs = std::max ({ worstAllocs, a.allocations, b.allocations }); finite = finite && a.finite && b.finite;
        double d = 0; for (size_t i = 0; i < std::min (a.out.size(), b.out.size()); ++i) d = std::max (d, (double) std::abs (a.out[i] - b.out[i]));
        movesIt = movesIt && d > 0.01;
    }
    std::printf ("allocations on the audio thread while playing: %ld; output finite: %s; the modulation moves the sound: %s\n(measurements of this machine only; CPU %% is of one core; hosted plug-ins are stand-ins, a real one costs its own)\n", worstAllocs, finite ? "yes" : "NO", movesIt ? "yes" : "NO");
    STUDY_CHECK (worstAllocs == 0); STUDY_CHECK (finite); STUDY_CHECK (movesIt);
    std::printf ("%d checks failed\n", failures);
    return failures == 0 ? 0 : 1;
}
