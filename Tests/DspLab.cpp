// Paula's Revenge - the DSP LABORATORY's render harness (docs/engineering/DSP_LAB.md)
//
// Runs the production DSP headless - the same classes the app runs - and writes what it measures, or the raw audio for
// the independent analysis in tools/dsplab (Python / NumPy), into a folder:
//
//   prv_dsp_lab <mode> <out-folder>
//
//   spectra    every built-in synth, held notes at 44.1 / 48 / 96 / 192 / 384 kHz (raw float audio + manifest.jsonl)
//   oversample the 4x synth filter and the effects' 2x filter: impulse responses (raw) + measured delays
//   latency    every built-in effect: where an impulse comes out, dry (MIX 0) and as set; and what latency() reports
//   rt         allocations and lock-free-ness: each synth and effect, steady state, counted with an operator new hook;
//              block times (release build) as percentiles against the deadline
//   numeric    NaN / Inf / huge / denormal input into every effect: is the output finite, does it recover
//   blocks     the same render at block sizes 1, 7, 64, 480, 512: identical output?
//   events     dense MIDI: 1500 note-ons and their note-offs in one block; is anything left sounding?
//   all        everything above
//
// Everything is deterministic (fixed seeds, fixed block sizes); results carry the build's details for the record.
#include "../Source/engine/BuiltinSynths.h"
#include "../Source/engine/AcidSynth.h"
#include "../Source/engine/CraftySynth.h"
#include "../Source/engine/DrumSynth.h"
#include "../Source/engine/HelixSynth.h"
#include "../Source/engine/MorphSynth.h"
#include "../Source/engine/PadSynth.h"
#include "../Source/engine/RaveSynth.h"
#include "../Source/engine/ReeseSynth.h"
#include "../Source/engine/RomSynth.h"
#include "../Source/engine/Tg101Synth.h"
#include "../Source/engine/Effects.h"
#include "../Source/engine/FxKit.h"
#include "../Source/engine/Oversample.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <limits>
#include <new>
#include <string>
#include <vector>

// ------------------------------------------------------------------ allocation counting (this binary only)
// Every operator new on a thread that has `tracking` on is counted. The lab turns it on around the code under test.
static thread_local bool tracking = false;
static std::atomic<long> allocations { 0 }, frees { 0 };   // (frees: freeing on the audio thread is as bad - PR-AUD-027)
void* operator new (std::size_t n)
{
    if (tracking) allocations.fetch_add (1, std::memory_order_relaxed);
    if (void* p = std::malloc (n ? n : 1)) return p;
    throw std::bad_alloc();
}
void* operator new[] (std::size_t n) { return operator new (n); }
void* operator new (std::size_t n, const std::nothrow_t&) noexcept { if (tracking) allocations.fetch_add (1); return std::malloc (n ? n : 1); }
void* operator new[] (std::size_t n, const std::nothrow_t&) noexcept { if (tracking) allocations.fetch_add (1); return std::malloc (n ? n : 1); }
void operator delete (void* p) noexcept { if (tracking && p) frees.fetch_add (1, std::memory_order_relaxed); std::free (p); }
void operator delete[] (void* p) noexcept { if (tracking && p) frees.fetch_add (1, std::memory_order_relaxed); std::free (p); }
void operator delete (void* p, std::size_t) noexcept { if (tracking && p) frees.fetch_add (1, std::memory_order_relaxed); std::free (p); }
void operator delete[] (void* p, std::size_t) noexcept { if (tracking && p) frees.fetch_add (1, std::memory_order_relaxed); std::free (p); }

struct Track
{
    long before, freesBefore, freed = 0;
    Track() : before (allocations.load()), freesBefore (frees.load()) { tracking = true; }
    long stop() { tracking = false; freed = frees.load() - freesBefore; return allocations.load() - before; }
};

using namespace prv;

namespace
{
std::string out;
int failures = 0;

struct Json
{
    std::string s;
    bool first = true;
    Json& raw (const std::string& k, const std::string& v) { s += (first ? "" : ", "); first = false; s += "\"" + k + "\": " + v; return *this; }
    Json& str (const std::string& k, const std::string& v) { return raw (k, "\"" + v + "\""); }
    Json& num (const std::string& k, double v)
    {
        if (! std::isfinite (v)) return raw (k, "null");
        char b[64]; std::snprintf (b, sizeof b, "%.9g", v); return raw (k, b);
    }
    std::string done() const { return "{" + s + "}"; }
};

bool writeFile (const std::string& name, const void* data, size_t bytes)
{
    const std::string path = out + "/" + name;
    FILE* f = std::fopen (path.c_str(), "wb");
    if (! f) { std::printf ("FAIL can't open %s\n", path.c_str()); ++failures; return false; }
    const size_t w = std::fwrite (data, 1, bytes, f);
    const bool ok = std::fclose (f) == 0 && w == bytes;
    if (! ok) { std::printf ("FAIL short write %s\n", path.c_str()); ++failures; }
    return ok;
}
void appendLine (const std::string& name, const std::string& line)
{
    const std::string path = out + "/" + name;
    FILE* f = std::fopen (path.c_str(), "ab");
    if (! f || std::fputs ((line + "\n").c_str(), f) < 0 || std::fclose (f) != 0) { std::printf ("FAIL can't append %s\n", path.c_str()); ++failures; }
}
void writeText (const std::string& name, const std::string& text) { writeFile (name, text.data(), text.size()); }

std::string buildInfo()
{
    Json j;
#if defined(__clang__)
    j.str ("compiler", std::string ("clang ") + __clang_version__);
#elif defined(__GNUC__)
    j.str ("compiler", std::string ("gcc ") + __VERSION__);
#elif defined(_MSC_VER)
    j.num ("msvc", _MSC_VER);
#endif
#if defined(__x86_64__) || defined(_M_X64)
    j.str ("arch", "x86_64");
#elif defined(__aarch64__) || defined(_M_ARM64)
    j.str ("arch", "arm64");
#endif
#ifdef NDEBUG
    j.str ("build", "release");
#else
    j.str ("build", "debug");
#endif
    if (const char* c = std::getenv ("PRV_COMMIT")) j.str ("commit", c);
    return j.done();
}

// ------------------------------------------------------------------ the subjects
struct SynthKind { const char* key; const char* name; };
const SynthKind kSynths[] = {
    { kSubKey, "SUB" }, { kAcidKey, "ACID" }, { kReeseKey, "REESE" }, { kRaveKey, "RAVE" }, { kTg101Key, "TG101" },
    { kPadKey, "PAD" }, { kMorphKey, "MORPH" }, { kRomKey, "ROM" }, { kCraftyKey, "CRAFTY" }, { kHelixKey, "HELIX" },
    { kDrum808Key, "DRUM808" }, { kDrum909Key, "DRUM909" }, { kGrainKey, "GRAIN" },
};

// (G4) a static patch: the default with everything that moves or beats on its own turned off (detune, drift, noise,
// LFOs and their depths, chorus / echo / reverb, unison, envelope sweeps; sustain full, attacks short), so the
// non-harmonic energy a held note leaves is what the synth's own sampling folds back, not its character. Picked by
// parameter name, so it follows each synth's list. PRV_LAB_STATIC=1 makes spectra use it
static bool staticPatch() { return std::getenv ("PRV_LAB_STATIC") != nullptr; }
static std::vector<float> staticValues (const char* key)
{
    auto v = builtinDefaults (key);
    const auto& ps = builtinParams (key);
    static const char* zero[] = { "DETUNE", "DRIFT", "NOISE", "MOVE", "PWM", "WOBBLE", "CHORUS", "VIBRATO", "LFO", "ECHO",
                                  "REVERB", "DEPTH", "ENV MOD", "ENV AMT", "ENV", "ENV>CUT", "SWEEP", "BEAT", "SPREAD",
                                  "FINE", "ACCENT", "FILTER FM", "VEL>CUT", "BEND", "DROP", "DROP ON", "CLICK" };
    int layers = 0;
    for (size_t i = 0; i < ps.size() && i < v.size(); ++i)
    {
        const std::string n = ps[i].name;
        if (n == "LAYER" && layers++ > 0) v[i] = ps[i].min;   // (PAD: the first layer alone - layers are tuned apart)
        for (auto z : zero) if (n == z) v[i] = std::clamp (0.0f, ps[i].min, ps[i].max);
        if (n == "VOICES" || n == "UNISON") v[i] = std::clamp (1.0f, ps[i].min, ps[i].max);
        if (n == "SUSTAIN") v[i] = ps[i].max;
        if (n == "ATTACK" || n == "ENV ATK") v[i] = ps[i].min;
    }
    return v;
}

std::unique_ptr<PluginSynth> makeSynth (const char* key, double sr, int maxBlock, Instrument& in)
{
    makeBuiltin (in, key);
    if (staticPatch()) writeBuiltinState (in, staticValues (key));
    auto s = createBuiltinSynth (in, sr);
    if (! s) return nullptr;
    s->prepare (sr, maxBlock);
    s->update (in);
    if (auto* h = dynamic_cast<HelixSynth*> (s.get())) h->waitTables();
    return s;
}

std::vector<FxType> builtinEffects()
{
    std::vector<FxType> v;
    for (int t = 1; t < (int) FxType::Count; ++t) if (isBuiltinFx ((FxType) t)) v.push_back ((FxType) t);
    return v;
}
void defaults (FxType t, float* p)
{
    FxSlot s; initFxSlot (s, t);
    for (int i = 0; i < kFxParams; ++i) p[i] = s.p[i];
}
int mixParam (FxType t)
{
    const auto& ps = fxParams (t);
    for (size_t i = 0; i < ps.size(); ++i) if (ps[i].name == "MIX" || ps[i].name == "DRY/WET" || ps[i].name == "WET") return (int) i;
    return -1;
}
std::string fxId (FxType t) { std::string n = fxName (t); for (auto& c : n) if (! std::isalnum ((unsigned char) c)) c = '_'; return n; }

double pct (std::vector<double> v, double q)
{
    if (v.empty()) return 0;
    std::sort (v.begin(), v.end());
    const double pos = q * (double) (v.size() - 1);
    const size_t i = (size_t) pos; const double f = pos - (double) i;
    return i + 1 < v.size() ? v[i] * (1 - f) + v[i + 1] * f : v[i];
}

// ------------------------------------------------------------------ modes
void spectra()
{
    // held notes, both channels, after the attack (0.25 s skipped), 0.5 s analysed; block 256 at every rate
    const double rates[] = { 44100, 48000, 96000, 192000, 384000 };
    const int notes[] = { 36, 60, 84, 108 };   // (low, middle, high: where folding shows first; 108 for static patches)
    const int nNotes = staticPatch() ? 4 : 3;
    for (const auto& k : kSynths)
    {
        const bool drum = std::strncmp (k.key, "SYN:80", 6) == 0 || std::strncmp (k.key, "SYN:90", 6) == 0;
        if (drum || std::strcmp (k.key, kGrainKey) == 0) continue;   // (one-shots and sample-based: their own tests)
        for (double sr : rates)
            for (int ni = 0; ni < nNotes; ++ni)
            {
                const int note = notes[ni];
                Instrument in;
                auto s = makeSynth (k.key, sr, 256, in);
                if (! s) continue;
                const int skip = (int) (sr * 0.25), len = (int) (sr * 0.5);
                std::vector<float> L ((size_t) (skip + len)), R (L.size());
                s->noteOn (note, 100, 0);
                for (int a = 0; a < skip + len; a += 256) { const int n = std::min (256, skip + len - a); s->render (L.data() + a, R.data() + a, n); }
                std::vector<float> both ((size_t) len * 2);
                std::copy (L.begin() + skip, L.end(), both.begin());
                std::copy (R.begin() + skip, R.end(), both.begin() + len);
                char nm[96]; std::snprintf (nm, sizeof nm, "spec_%s_%d_%d.f32", k.name, note, (int) sr);
                writeFile (nm, both.data(), both.size() * 4);
                appendLine ("spectra.jsonl", Json().str ("synth", k.name).num ("note", note).num ("rate", sr).num ("frames", len).str ("file", nm).str ("layout", "planar L then R, float32").done());
            }
        std::printf ("spectra %s\n", k.name);
    }
}

void oversample()
{
    // the 4x decimator (synths): one impulse at the high rate; the 4x oversampler with an identity stage; the 2x one (effects)
    Json j;
    {
        Decimator d; d.reset();
        std::vector<float> y (64);
        for (int i = 0; i < 64; ++i) { float hi[kOs] {}; if (i == 0) hi[0] = 1.0f; y[(size_t) i] = d.push (hi); }
        const auto& h = OsFilter::taps();
        writeFile ("os4_taps.f32", h.data(), h.size() * 4);
        double c = 0, sw = 0; for (size_t i = 0; i < h.size(); ++i) { c += h[i] * (double) i; sw += h[i]; }
        j.num ("os4_taps", (double) h.size()).num ("os4_group_delay_high_rate", c / sw).num ("os4_decimator_delay_out_samples", c / sw / kOs);
    }
    {
        Oversampler o; o.reset();
        std::vector<float> y (128);
        for (int i = 0; i < 128; ++i) y[(size_t) i] = o.process (i == 0 ? 1.0f : 0.0f, [] (float x) { return x; });
        writeFile ("os4_roundtrip_impulse.f32", y.data(), y.size() * 4);
        double c = 0, e = 0; for (size_t i = 0; i < y.size(); ++i) { c += y[i] * y[i] * (double) i; e += y[i] * y[i]; }
        j.num ("os4_roundtrip_energy_centroid", c / e);
    }
    {
        fxkit::Oversampler2x o; o.reset();
        std::vector<float> y (96);
        for (int i = 0; i < 96; ++i) y[(size_t) i] = o.process (i == 0 ? 1.0f : 0.0f, [] (float x) { return x; });
        writeFile ("os2_roundtrip_impulse.f32", y.data(), y.size() * 4);
        double c = 0, e = 0; for (size_t i = 0; i < y.size(); ++i) { c += y[i] * y[i] * (double) i; e += y[i] * y[i]; }
        j.num ("os2_roundtrip_energy_centroid", c / e).num ("os2_declared_kLatency", fxkit::Oversampler2x::kLatency);
    }
    writeText ("oversample.json", j.done());
    std::printf ("oversample done\n");
}

void latency()
{
    // an impulse at sample 1000 into each effect at its defaults, and again with MIX at 0 (the dry path alone)
    const double sr = 48000; const int n = 48000;
    std::string rows = "[";
    for (auto t : builtinEffects())
    {
        auto run = [&] (bool dryOnly, int& peakAt, float& peak)
        {
            auto fx = makeEffect (t); fx->prepare (sr); fx->reset();
            float p[kFxParams]; defaults (t, p);
            if (dryOnly) { const int m = mixParam (t); if (m < 0) { peakAt = -1; peak = 0; return; } p[m] = 0.0f; }
            std::vector<float> L ((size_t) n), R ((size_t) n); L[1000] = R[1000] = 1.0f;
            for (int a = 0; a < n; a += 256) fx->process (L.data() + a, R.data() + a, std::min (256, n - a), p, 125.0);
            peakAt = 0; peak = 0;
            for (int i = 0; i < n; ++i) if (std::abs (L[(size_t) i]) > peak) { peak = std::abs (L[(size_t) i]); peakAt = i; }
            peakAt -= 1000;
        };
        int dAt, wAt; float dPk, wPk;
        run (true, dAt, dPk); run (false, wAt, wPk);
        auto fx = makeEffect (t); fx->prepare (sr);
        rows += (rows.size() > 1 ? ", " : "") + Json().str ("effect", fxId (t)).num ("reported_latency", fx->latency())
                    .num ("dry_peak_offset", dAt).num ("dry_peak", dPk).num ("default_peak_offset", wAt).num ("default_peak", wPk)
                    .num ("has_mix", mixParam (t) >= 0).done();
    }
    writeText ("latency.json", rows + "]");
    std::printf ("latency done\n");
}

void rt()
{
    // steady state: after warm-up, a block of 128 at 48 kHz with notes coming and going; allocations and block times
    const double sr = 48000; const int B = 128, warm = 50, blocks = 1500;
    const double deadlineUs = 1.0e6 * B / sr;
    std::string rows = "[";
    long automationAllocs = 0, automationFrees = 0; double automationMaxUs = 0;
    auto report = [&] (const std::string& kind, const std::string& name, long allocWarm, long alloc, std::vector<double>& us, long allocEdit)
    {
        rows += (rows.size() > 1 ? ",\n " : "") + Json().str ("kind", kind).str ("name", name).num ("alloc_first_blocks", allocWarm)
                    .num ("alloc_steady", alloc).num ("alloc_param_edit", allocEdit).num ("alloc_automation", kind == "synth" ? automationAllocs : 0).num ("free_automation", kind == "synth" ? automationFrees : 0).num ("automation_max_block_us", kind == "synth" ? automationMaxUs : 0).num ("blocks", (double) us.size())
                    .num ("mean_us", [&] { double s = 0; for (double v : us) s += v; return us.empty() ? 0 : s / us.size(); }())
                    .num ("p50_us", pct (us, 0.5)).num ("p95_us", pct (us, 0.95)).num ("p99_us", pct (us, 0.99)).num ("p999_us", pct (us, 0.999))
                    .num ("max_us", us.empty() ? 0 : *std::max_element (us.begin(), us.end())).num ("deadline_us", deadlineUs).done();
    };
    for (const auto& k : kSynths)
    {
        Instrument in;
        auto s = makeSynth (k.key, sr, B, in);
        if (! s) continue;
        std::vector<float> L (B), R (B);
        int note = 36;
        auto block = [&] (int b)
        {
            // a chord on every 8th block, released 4 blocks later; a pitch bend each block (dense, realistic)
            if (b % 8 == 0) for (int v = 0; v < 4; ++v) s->noteOn (note + v * 7, 100, (b * 13 + v) % B);
            if (b % 8 == 4) for (int v = 0; v < 4; ++v) s->noteOff (note + v * 7, (b * 7 + v) % B);
            s->pitchBend (8192 + (b % 64) * 16, b % B);
            s->render (L.data(), R.data(), B);
            if (b % 64 == 63) note = note == 36 ? 48 : 36;
        };
        Track tw; for (int b = 0; b < warm; ++b) block (b); const long aw = tw.stop();
        std::vector<double> us; us.reserve (blocks);
        Track ts;
        for (int b = warm; b < warm + blocks; ++b)
        {
            const auto t0 = std::chrono::steady_clock::now();
            block (b);
            us.push_back (std::chrono::duration<double, std::micro> (std::chrono::steady_clock::now() - t0).count());
        }
        const long as = ts.stop();
        // a knob turned on the page: the instrument's settings change and update() runs (as Player::updateSynths does)
        long ae = 0;
        {
            auto vals = readBuiltinState (in);
            if (vals.size() > 1) vals[1] = vals[1] * 0.97f + 0.01f;
            writeBuiltinState (in, vals);
            Track te; s->update (in); s->render (L.data(), R.data(), B); ae = te.stop();
        }
        // automation: every parameter moved once, a block each (as Player's automation does on the audio thread)
        long aa = 0; automationMaxUs = 0;
        {
            const int np = (int) readBuiltinState (in).size();
            Track ta;
            for (int rep = 0; rep < 3; ++rep)   // (three passes: a table changed in one is retired - and was freed - in the next)
                for (int i = 1; i < np; ++i)
                {
                    s->setParameterAt (i, ((i + rep) % 7) / 7.0f, 0);
                    for (int b = 0; b < 4; ++b)
                    {
                        const auto t0 = std::chrono::steady_clock::now();
                        s->render (L.data(), R.data(), B);
                        automationMaxUs = std::max (automationMaxUs, std::chrono::duration<double, std::micro> (std::chrono::steady_clock::now() - t0).count());
                    }
                    if (auto* h = dynamic_cast<HelixSynth*> (s.get()); h && i % 8 == 0) { tracking = false; h->waitTables(); tracking = true; }   // (let loads land: their tables get swapped in on the audio thread)
                }
            aa = ta.stop();
            automationFrees = ta.freed;
        }
        automationAllocs = aa;
        report ("synth", k.name, aw, as, us, ae);
        std::printf ("rt %s steady allocs %ld, edit allocs %ld, automation allocs %ld frees %ld (slowest automated block %.0f us), p99 %.1f us\n", k.name, as, ae, aa, automationFrees, automationMaxUs, pct (us, 0.99));
    }
    for (auto t : builtinEffects())
    {
        auto fx = makeEffect (t); fx->prepare (sr); fx->reset();
        float p[kFxParams]; defaults (t, p);
        std::vector<float> L (B), R (B);
        uint32_t seed = 12345;
        auto block = [&] (int b)
        {
            for (int i = 0; i < B; ++i) { seed = seed * 1664525u + 1013904223u; L[(size_t) i] = ((int) (seed >> 9) - (1 << 22)) / (float) (1 << 23) * 0.5f; R[(size_t) i] = L[(size_t) i] * (b & 1 ? 0.7f : 1.0f); }
            fx->process (L.data(), R.data(), B, p, 125.0);
        };
        Track tw; for (int b = 0; b < warm; ++b) block (b); const long aw = tw.stop();
        std::vector<double> us; us.reserve (blocks);
        Track ts;
        for (int b = warm; b < warm + blocks; ++b)
        {
            const auto t0 = std::chrono::steady_clock::now();
            block (b);
            us.push_back (std::chrono::duration<double, std::micro> (std::chrono::steady_clock::now() - t0).count());
        }
        const long as = ts.stop();
        long ae = 0;
        { Track te; for (int i = 0; i < kFxParams; ++i) p[i] = std::min (1.0f, p[i] + 0.05f); block (0); ae = te.stop(); }
        report ("effect", fxId (t), aw, as, us, ae);
    }
    writeText ("rt.json", rows + "]");
    std::printf ("rt done\n");
}

void numeric()
{
    // into every effect: 0.5 s of noise, then one bad sample (NaN / +Inf / 1e30 / denormals for 0.1 s), then 2 s of noise
    const double sr = 48000; const int B = 256;
    std::string rows = "[";
    const char* kinds[] = { "nan", "inf", "huge", "denormal" };
    for (auto t : builtinEffects())
        for (int kind = 0; kind < 4; ++kind)
        {
            auto fx = makeEffect (t); fx->prepare (sr); fx->reset();
            float p[kFxParams]; defaults (t, p);
            const int total = (int) (sr * 2.5), at = (int) (sr * 0.5);
            std::vector<float> L ((size_t) total), R ((size_t) total);
            uint32_t seed = 777;
            for (int i = 0; i < total; ++i) { seed = seed * 1664525u + 1013904223u; L[(size_t) i] = R[(size_t) i] = ((int) (seed >> 9) - (1 << 22)) / (float) (1 << 23) * 0.25f; }
            if (kind == 0) L[(size_t) at] = std::numeric_limits<float>::quiet_NaN();
            if (kind == 1) L[(size_t) at] = std::numeric_limits<float>::infinity();
            if (kind == 2) L[(size_t) at] = 1.0e30f;
            if (kind == 3) for (int i = at; i < at + (int) (sr * 0.1); ++i) L[(size_t) i] = R[(size_t) i] = 1.0e-39f;
            const auto t0 = std::chrono::steady_clock::now();
            for (int a = 0; a < total; a += B) fx->process (L.data() + a, R.data() + a, std::min (B, total - a), p, 125.0);
            const double ms = std::chrono::duration<double, std::milli> (std::chrono::steady_clock::now() - t0).count();
            int bad = 0, lastBad = -1; float peak = 0;
            for (int i = 0; i < total; ++i)
                for (float v : { L[(size_t) i], R[(size_t) i] })
                {
                    if (! std::isfinite (v)) { ++bad; lastBad = i; }
                    else peak = std::max (peak, std::abs (v));
                }
            rows += (rows.size() > 1 ? ",\n " : "") + Json().str ("effect", fxId (t)).str ("input", kinds[kind]).num ("nonfinite_samples", bad)
                        .num ("last_nonfinite_s", lastBad < 0 ? -1.0 : lastBad / sr).num ("recovered", bad == 0 || lastBad < total - (int) sr)
                        .num ("peak_finite", peak).num ("render_ms", ms).done();
        }
    writeText ("numeric.json", rows + "]");
    std::printf ("numeric done\n");
}

void blocks()
{
    // a note held then released, rendered at different block sizes: the outputs should be the same sample for sample
    const double sr = 48000; const int len = 24000;
    std::string rows = "[";
    for (const auto& k : kSynths)
    {
        std::vector<float> ref;
        for (int bs : { 512, 480, 64, 7, 1 })
        {
            Instrument in;
            auto s = makeSynth (k.key, sr, 512, in);
            if (! s) break;
            std::vector<float> L ((size_t) len), R ((size_t) len);
            s->noteOn (48, 100, 0);
            int offAt = 12000;
            for (int a = 0; a < len; a += bs)
            {
                const int n = std::min (bs, len - a);
                if (offAt >= a && offAt < a + n) s->noteOff (48, offAt - a);
                s->render (L.data() + a, R.data() + a, n);
            }
            if (ref.empty()) { ref = L; continue; }
            double maxd = 0; int firstAt = -1;
            for (int i = 0; i < len; ++i) { const double d = std::abs ((double) L[(size_t) i] - ref[(size_t) i]); if (d > maxd) maxd = d; if (d > 0 && firstAt < 0) firstAt = i; }
            double rms = 0; for (float v : ref) rms += (double) v * v; rms = std::sqrt (rms / len);
            rows += (rows.size() > 1 ? ",\n " : "") + Json().str ("synth", k.name).num ("block", bs).num ("max_abs_diff_vs_512", maxd)
                        .num ("first_diff_sample", firstAt).num ("ref_rms", rms).done();
        }
    }
    writeText ("blocks.json", rows + "]");
    std::printf ("blocks done\n");
}

void events()
{
    // N note-ons at offset 10 and the same N note-offs at offset 20 in one block; then 4 s of silence. Anything still
    // sounding at the end is a stuck note (a dropped note-off). N = 64 is the control (well inside every queue);
    // N = 1500 overflows the 1024-event queues the synths have at the snapshot.
    const double sr = 48000; const int B = 512;
    std::string rows = "[";
    for (int count : { 64, 1500 })
        for (const auto& k : kSynths)
        {
            Instrument in;
            auto s = makeSynth (k.key, sr, B, in);
            if (! s) continue;
            std::vector<float> L (B), R (B);
            Track tr;
            for (int i = 0; i < count; ++i) s->noteOn (24 + i % 72, 100, 10);
            for (int i = 0; i < count; ++i) s->noteOff (24 + i % 72, 20);
            s->render (L.data(), R.data(), B);
            const long a = tr.stop();
            double tail = 0;
            const int tailBlocks = (int) (sr * 4 / B);
            for (int b = 0; b < tailBlocks; ++b)
            {
                s->render (L.data(), R.data(), B);
                if (b >= tailBlocks - 20) for (int i = 0; i < B; ++i) tail = std::max (tail, (double) std::abs (L[(size_t) i]) + std::abs (R[(size_t) i]));
            }
            rows += (rows.size() > 1 ? ",\n " : "") + Json().str ("synth", k.name).num ("events_each_way", count).num ("allocations_in_dense_block", a)
                        .num ("peak_after_4s", tail).num ("stuck", tail > 1.0e-4).done();
            std::printf ("events %4d %s: allocations %ld, peak after 4 s %.3g\n", count, k.name, a, tail);
        }
    writeText ("events.json", rows + "]");
}

// (G4) the effects' nonlinear stages: a sine through each effect at its defaults, at the same five rates as the synths,
// written as spectra rows ("FX:<id>", the note naming the sine) so dsplab.py's analysis applies unchanged: the sine's
// own harmonics are the effect's distortion (kept), anything else in excess of the 384 kHz run is folding back
void fxspectra()
{
    const double rates[] = { 44100, 48000, 96000, 192000, 384000 };
    const int notes[] = { 84, 100 };   // (1046.5 Hz and 2637 Hz: high enough that harmonics pass Nyquist)
    for (auto t : builtinEffects())
    {
        char name[64]; std::snprintf (name, sizeof name, "FX:%s", fxId (t).c_str());
        for (double sr : rates)
            for (int note : notes)
            {
                auto fx = makeEffect (t); fx->prepare (sr); fx->reset();
                float p[kFxParams]; defaults (t, p);
                const double f0 = 440.0 * std::pow (2.0, (note - 69) / 12.0);
                const int skip = (int) (sr * 0.25), len = (int) (sr * 0.5);
                std::vector<float> L ((size_t) (skip + len)), R (L.size());
                for (size_t i = 0; i < L.size(); ++i) L[i] = R[i] = 0.5f * (float) std::sin (2.0 * 3.141592653589793 * f0 * (double) i / sr);
                for (int a = 0; a < skip + len; a += 256) fx->process (L.data() + a, R.data() + a, std::min (256, skip + len - a), p, 125.0);
                std::vector<float> both ((size_t) len * 2);
                std::copy (L.begin() + skip, L.end(), both.begin());
                std::copy (R.begin() + skip, R.end(), both.begin() + len);
                char nm[128]; std::snprintf (nm, sizeof nm, "spec_FX_%s_%d_%d.f32", fxId (t).c_str(), note, (int) sr);
                writeFile (nm, both.data(), both.size() * 4);
                appendLine ("spectra.jsonl", Json().str ("synth", name).num ("note", note).num ("rate", sr).num ("frames", len).str ("file", nm).str ("layout", "planar L then R, float32").done());
            }
        std::printf ("fxspectra %s\n", name);
    }
}
} // namespace

int main (int argc, char** argv)
{
    if (argc < 3) { std::printf ("usage: prv_dsp_lab <spectra|fxspectra|oversample|latency|rt|numeric|blocks|events|all> <out-folder>\n"); return 2; }
    const std::string mode = argv[1];
    out = argv[2];
    std::error_code ec;
    std::filesystem::create_directories (out, ec);
    if (! std::filesystem::is_directory (out, ec)) { std::printf ("FAIL can't make %s\n", out.c_str()); return 1; }
    writeText ("build.json", buildInfo());
    const bool all = mode == "all";
    bool known = false;
    if (all || mode == "oversample") { oversample(); known = true; }
    if (all || mode == "latency")    { latency(); known = true; }
    if (all || mode == "numeric")    { numeric(); known = true; }
    if (all || mode == "blocks")     { blocks(); known = true; }
    if (all || mode == "events")     { events(); known = true; }
    if (all || mode == "rt")         { rt(); known = true; }
    if (all || mode == "spectra")    { spectra(); known = true; }
    if (mode == "fxspectra")         { fxspectra(); known = true; }   // (G4: not in "all" - ~150 MB)
    if (! known) { std::printf ("unknown mode %s\n", mode.c_str()); return 2; }
    return failures ? 1 : 0;
}
