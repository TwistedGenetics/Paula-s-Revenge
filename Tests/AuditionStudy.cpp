// Twisted Tracker - browser / editor audition study (Beta 3.1 checkpoint 6, PB-008). Measurements, not a test.
//
//   prv_audition_study        exit 1 only if an invariant fails
//
// The audition player (PaulaProcessor::startPreview and friends: the sample browser, the sample editor, MIDI to the
// browser) is independent of the sequencer and stops dead: on stop, pause, switching or restarting a sample and moving
// the position, the sound ends on a step. PaulaProcessor::setAuditionReleaseStudy arms a TEST-ONLY release: the outgoing
// sound fades (raised cosine) while the new one starts at once, reading its own buffer, which the processor keeps until
// the fade has ended. The app never arms it: 0 ms (the default) is exactly today's code path.
//
// Compared: today (0), 3 ms and 5 ms (checkpoint 5 review, section 7). Invariant: no buffer is read after it was handed
// back to be freed (every buffer handed back is filled with NaN first: a later read would put NaN in the output).
// (checkpoint 8) DSP-Lab's improved design is the default of the study: a 1 ms take-over into two quick slots when both
// tails are busy, and buffers kept in a retire list until no fade reads them. Section 2 compares it with checkpoint 6's
// (take-over off: the fade nearest its end is cut, its message-thread rule); section 3 is the stress run of the design's s4.3 (1 000 switches at 1 ms, from the
// message thread and as MIDI notes on the audio thread): no NaN, no allocation inside processBlock, the retire list
// empty again after the fades. Run under AddressSanitizer for the memory check (CMAKE_CXX_FLAGS=-fsanitize=address).

#include <JuceHeader.h>
#include "../Source/PluginProcessor.h"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <memory>
#include <new>

// ---- (checkpoint 8) allocations made inside processBlock are counted (none is allowed on the audio thread)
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

namespace
{
constexpr double kOut = 48000.0;
constexpr double kPi = 3.14159265358979323846;
int failures = 0;
void check (bool ok, const char* what) { if (! ok) { ++failures; std::printf ("  ** INVARIANT FAILED: %s\n", what); } }
double db (double x) { return 20.0 * std::log10 (std::max (1e-12, x)); }

using Audio = PaulaProcessor::PreviewAudio;
std::unique_ptr<Audio> sound (double hz, double seconds, double amp, int seed = 0)
{
    auto a = std::make_unique<Audio>();
    a->rate = 44100.0;
    juce::Random rnd (seed);
    const int n = (int) (seconds * a->rate);
    for (int i = 0; i < n; ++i)
    {
        const double t = i / a->rate;
        a->left.push_back ((float) (hz > 0 ? amp * std::sin (2 * kPi * hz * t)                                  // a tone from zero
                                           : amp * (rnd.nextFloat() * 2.0f - 1.0f) * std::exp (-t / 0.3) * std::min (1.0, t * 2000.0)));   // noise, from zero
    }
    return a;
}

// a buffer handed back to be freed: poison it first, so that any later read shows as NaN in the output
void handBack (std::unique_ptr<Audio> a) { if (a != nullptr) { std::fill (a->left.begin(), a->left.end(), std::nanf ("")); std::fill (a->right.begin(), a->right.end(), std::nanf ("")); } }

struct Rig
{
    std::unique_ptr<PaulaProcessor> proc = std::make_unique<PaulaProcessor>();
    std::vector<float> out;
    juce::AudioBuffer<float> buf { 2, 512 };
    juce::MidiBuffer midi;
    explicit Rig (double releaseMs, bool takeover = true) { proc->prepareToPlay (kOut, 512); proc->setAuditionReleaseStudy (releaseMs, takeover); }
    void run (int samples, int block = 256)
    {
        for (int done = 0; done < samples;)
        {
            const int n = std::min (block, samples - done);
            buf.setSize (2, n, false, false, true); buf.clear();
            gCount = true;
            proc->processBlock (buf, midi);
            gCount = false;
            midi.clear();
            for (int i = 0; i < n; ++i) out.push_back (buf.getSample (0, i));
            done += n;
        }
    }
};

bool hasNaN (const std::vector<float>& v) { for (float x : v) if (std::isnan (x)) return true; return false; }
float corner (const std::vector<float>& v, int from, int to)
{
    float m = 0;
    for (int i = std::max (2, from); i < std::min ((int) v.size(), to); ++i) m = std::max (m, std::abs (v[(size_t) i] - 2.0f * v[(size_t) i - 1] + v[(size_t) i - 2]));
    return m;
}
float peak (const std::vector<float>& v, int from, int to) { float m = 0; for (int i = std::max (0, from); i < std::min ((int) v.size(), to); ++i) m = std::max (m, std::abs (v[(size_t) i])); return m; }
} // namespace

int main()
{
    juce::ScopedJuceInitialiser_GUI juce;
    std::printf ("Twisted Tracker audition study (test-only release). Today = 0 ms, then 3 ms and 5 ms raised cosine.\n\n");

    // At each event, the OUTGOING sound's own ending is isolated: the same event rendered again with only what starts at
    // it (the new sample, or the same one from its new position, started fresh at that sample) is subtracted. What is
    // left is the old sound up to the event and its ending: a step today, a fade with the study.
    struct Event { const char* name; int kind; };
    const Event events[] = { { "stop", 0 }, { "pause", 1 }, { "switch to another sample", 2 }, { "restart the sample", 3 },
                             { "move the position (to 0.6 s)", 4 }, { "MIDI note to the browser (restarts it)", 5 } };
    for (double hz : { 110.0, 41.0 })
    {
        std::printf ("1  tone %.0f Hz cut at about 250 ms: the worst of 12 cut points 1.3 ms apart. The ending's largest corner\n", hz);
        std::printf ("   (second difference) re the sound's level, dB: a hard step shows near 0 dB\n");
        for (const auto& ev : events)
        {
            std::printf ("   %-40s", ev.name);
            for (double ms : { 0.0, 3.0, 5.0 })
            {
                float worst = 0; bool nan = false; int cut = 0;
                for (int ph = 0; ph < 12; ++ph)
                {
                    const int at = 12000 + ph * 64;
                    Rig rig (ms), only (ms);
                    handBack (rig.proc->startPreview (sound (hz, 2.0, 0.8, 1), 0, -1, false, 1.0, true));
                    rig.run (at, 64);
                    only.run (at, 64);
                    const float level = std::max (1e-6f, peak (rig.out, at - 480, at));
                    switch (ev.kind)
                    {
                        case 0: handBack (rig.proc->stopPreview()); break;
                        case 1: rig.proc->pausePreview(); break;
                        case 2: handBack (rig.proc->startPreview (sound (hz * 1.5, 2.0, 0.8, 2), 0, -1, false, 1.0, true));
                                handBack (only.proc->startPreview (sound (hz * 1.5, 2.0, 0.8, 2), 0, -1, false, 1.0, true)); break;
                        case 3: rig.proc->restartPreview (0, 1.0);
                                handBack (only.proc->startPreview (sound (hz, 2.0, 0.8, 1), 0, -1, false, 1.0, true)); break;
                        case 4: rig.proc->restartPreview ((int) (0.6 * 44100.0), 1.0);
                                handBack (only.proc->startPreview (sound (hz, 2.0, 0.8, 1), (int) (0.6 * 44100.0), -1, false, 1.0, true)); break;
                        case 5: rig.proc->midiToPreview = true; rig.midi.addEvent (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100), 0);
                                handBack (only.proc->startPreview (sound (hz, 2.0, 0.8, 1), 0, -1, false, 1.0, true)); break;
                    }
                    rig.run (4800, 64);
                    only.run (4800, 64);
                    if (ms > 0.0 && ev.kind != 0 && ev.kind != 1)
                    {
                        // (checkpoint 8; design s4.2) the new audition is not delayed or faded in: started fresh with the
                        // release armed, it is bit-identical to today's
                        Rig today (0.0); today.run (at, 64);
                        if (ev.kind == 2) handBack (today.proc->startPreview (sound (hz * 1.5, 2.0, 0.8, 2), 0, -1, false, 1.0, true));
                        else handBack (today.proc->startPreview (sound (hz, 2.0, 0.8, 1), ev.kind == 4 ? (int) (0.6 * 44100.0) : 0, -1, false, 1.0, true));
                        today.run (4800, 64);
                        check (today.out == only.out, "a new audition starts exactly as today: no delay, no fade-in (design s4.2)");
                    }
                    std::vector<float> ending (rig.out.size());
                    for (size_t i = 0; i < ending.size(); ++i) ending[i] = rig.out[i] - only.out[i];
                    worst = std::max (worst, std::abs (corner (ending, at - 1, at + 480) / level));
                    nan = nan || hasNaN (rig.out);
                    cut += rig.proc->auditionReleasesCut.load();
                }
                std::printf (" | %s %+6.1f dB%s", ms <= 0.0 ? "today" : ms < 4.0 ? "3 ms " : "5 ms ", db (worst), cut > 0 ? " (cut)" : "");
                check (! nan, "no buffer is read after it was handed back");
            }
            std::printf ("\n");
        }
        std::printf ("\n");
    }

    std::printf ("2  rapid navigation: a new tone every s ms for 1 s (each one handed back). Largest corner in the output re the\n");
    std::printf ("   level (a new tone starting from zero has a corner of its own, about -30 dB); fades started; fades cut short\n");
    for (double sp : { 1.0, 2.0, 5.0, 10.0, 33.0, 100.0 })
    {
        std::printf ("   every %5.1f ms", sp);
        struct Col { double ms; bool takeover; const char* name; };
        for (const Col c : { Col { 0.0, true, "today" }, Col { 3.0, false, "3 ms, no t/o" }, Col { 3.0, true, "3 ms" }, Col { 5.0, true, "5 ms" } })
        {
            const double ms = c.ms;
            Rig rig (ms, c.takeover);
            const int step = std::max (1, (int) std::lround (sp * 48.0));
            int k = 0;
            for (int t = 0; t < 48000; t += step, ++k)
            {
                handBack (rig.proc->startPreview (sound (110.0 + 30.0 * (k % 5), 0.5, 0.8, k), 0, -1, false, 1.0, true));
                rig.run (step, std::min (step, 256));
            }
            handBack (rig.proc->stopPreview());
            rig.run (4800, 64);
            std::printf (" | %-12s %+6.1f dB, fades %4d, taken over %4d, cut %3d%s", c.name, db (corner (rig.out, 2, (int) rig.out.size()) / 0.64),
                         rig.proc->auditionReleases.load(), rig.proc->auditionTakeovers.load(), rig.proc->auditionReleasesCut.load(), hasNaN (rig.out) ? " NaN!" : "");
            (void) ms;
            check (! hasNaN (rig.out), "no buffer is read after it was handed back (rapid navigation)");
        }
        std::printf ("\n");
    }
    // ---- 3. (checkpoint 8; design s4.3) stress: 1 000 switches at 1 ms - from the message thread (startPreview, every
    // buffer handed back and poisoned) and, every third, a MIDI note to the browser on the audio thread - then stop, the
    // fades' length, and one reclaim (what the browser's timer would do)
    std::printf ("\n3  stress: 1 000 switches 1 ms apart (a third of them MIDI notes on the audio thread), then stop and one reclaim\n");
    for (double ms : { 3.0, 5.0 })
        for (bool takeover : { false, true })
        {
            Rig rig (ms, takeover);
            rig.proc->midiToPreview = true;
            rig.run (512, 64);
            gAllocs = 0;
            for (int k = 0; k < 1000; ++k)
            {
                if (k % 3 == 2) rig.midi.addEvent (juce::MidiMessage::noteOn (1, 48 + k % 24, (juce::uint8) 100), 0);
                else handBack (rig.proc->startPreview (sound (110.0 + 30.0 * (k % 7), 0.3, 0.8, k), 0, -1, false, 1.0, true));
                rig.run (48, 48);
            }
            const long allocs = gAllocs.load();
            handBack (rig.proc->stopPreview());
            rig.run (4800, 64);
            const int keptBefore = rig.proc->previewBuffersKept();
            const int freed = rig.proc->reclaimPreviewBuffers();
            const int keptAfter = rig.proc->previewBuffersKept();
            std::printf ("   %.0f ms %-12s fades %4d, taken over %4d, cut %3d; most buffers kept %d, list full %d; after the fades %d kept, %d freed by the reclaim, %d left; allocations in processBlock %ld%s\n",
                         ms, takeover ? "(take-over)" : "(no take-over)", rig.proc->auditionReleases.load(), rig.proc->auditionTakeovers.load(),
                         rig.proc->auditionReleasesCut.load(), rig.proc->auditionRetirePeak.load(), rig.proc->auditionRetireFallbacks.load(),
                         keptBefore, freed, keptAfter, allocs, hasNaN (rig.out) ? " NaN!" : "");
            check (! hasNaN (rig.out), "no buffer is read after it was handed back (stress)");
            check (allocs == 0, "no allocation inside processBlock (stress)");
            check (keptAfter == 0, "the retire list is empty after the fades and one reclaim (stress)");
            check (rig.proc->auditionRetireFallbacks.load() == 0, "the retire list never fills (stress)");
            if (takeover) check (rig.proc->auditionReleasesCut.load() == 0, "with the take-over no fade is cut at 1 ms switching (stress)");
        }
    std::printf ("\n%s\n", failures == 0 ? "All invariants hold." : "INVARIANTS FAILED.");
    return failures == 0 ? 0 : 1;
}
