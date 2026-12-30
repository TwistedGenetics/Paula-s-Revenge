// Paula's Revenge - (PW.14, PR-AUD-001) a large song played by the real audio processor, paced as a sound card asks, while things are done to it. Measurements of this machine, not a test
//   prv_reliability_study [SECONDS PER ACTION]      exit 1: a sample that isn't a number, or live and export that differ
// The song: StudioLoadStudy's (16 tracks, 16 instruments, 43 effects, 174 routes, automation in every block), its hosted stand-ins made built-in, its groups nested four deep.
#define main studio_load_main
#include "StudioLoadStudy.cpp"
#undef main
#include <JuceHeader.h>
#include "../Source/PluginProcessor.h"
#include "../Source/SongFile.h"
#include "../Source/Diagnostics.h"
#include <thread>
#if JUCE_LINUX
namespace juce::detail { bool dispatchNextMessageOnSystemQueue (bool returnIfNoPendingMessages); }   // (the test runs its own message loop)
#endif
#include <time.h>
namespace
{
using Clock = std::chrono::steady_clock;
double cpuUs() { timespec t; clock_gettime (CLOCK_THREAD_CPUTIME_ID, &t); return t.tv_sec * 1e6 + t.tv_nsec * 1e-3; }
void pump (int ms)
{
   #if JUCE_LINUX
    const auto end = Clock::now() + std::chrono::milliseconds (ms); do { while (juce::detail::dispatchNextMessageOnSystemQueue (true)) {} juce::Thread::sleep (1); } while (Clock::now() < end);
   #else
    juce::Thread::sleep (ms);
   #endif
}
std::unique_ptr<Song> big (int seed)
{
    auto s = studioSong (true); for (int i = 14; i < 16; ++i) makeBuiltin (s->instruments[(size_t) i], kSubKey);
    for (int k = 0; k < kTotalSlots; ++k) if (auto& sl = s->mixer.slot (k); sl.type == FxType::Plugin) initFxSlot (sl, FxType::Drive);
    for (int g = 0; g < 3; ++g) s->mixer.group[g].dest = g + 2;   // (1 -> 2 -> 3 -> 4 -> the master)
    s->name = "big " + std::to_string (seed); for (int l = 0; l < 64; ++l) s->blocks[0].at (l, seed % 16).note = (uint8_t) (30 + (l * seed) % 20);
    return s;
}
}
int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init; const double secs = argc > 1 ? std::atof (argv[1]) : 8; bool bad = false;
    // 1. what is heard live is what is exported
    {
        std::printf ("Live against RENDER WAV, the same song from its start, 48 kHz\n");
        const char* names[] = { "samples, effects, groups", "the same, automation", "the same, built-in synths", "the same, 28 modulation banks" };
        for (int which = 0; which < 4; ++which)
        {
            auto s = big (1); if (which < 3) { for (auto& in : s->instruments) in.bank.p.reset(); for (auto& c : s->mixer.chanBank) c.p.reset(); } if (which < 1) s->blocks[0].lanes.clear(); if (which < 2) for (int i = 8; i < 16; ++i) s->instruments[(size_t) i] = s->instruments[(size_t) i - 8];
            const auto f = juce::File::getSpecialLocation (juce::File::tempDirectory).getNonexistentChildFile ("prv live", ".wav"); juce::String e; PaulaOptions o; o.model = PaulaOptions::Model::Clean;
            auto fac = [] (int, const Instrument& in, double r) -> std::unique_ptr<PluginSynth> { return createBuiltinSynth (in, r); }; if (! renderSongToWav (*s, o, 48000, f, e, {}, fac)) { std::printf ("  no render: %s\n", e.toRawUTF8()); bad = true; continue; }
            juce::AudioFormatManager m; m.registerBasicFormats(); std::unique_ptr<juce::AudioFormatReader> rd (m.createReaderFor (f)); const int n = (int) std::min<juce::int64> (rd->lengthInSamples, 48000 * 5);   // (the song is 5.5 s: a render ends there, live goes round)
            juce::AudioBuffer<float> w (2, n); rd->read (&w, 0, n, 0, true, true); rd.reset(); f.deleteFile();
            for (int block : { 4096, 1024, 256, 64 })
            {
                // (started as a render starts: the synths' own sounds made, the mixer run once - so that what is left is the buffer's size)
                auto p = std::make_unique<Player>(); p->options = o; p->setSampleRate (48000); p->synths().factory = fac; p->synths().syncNow (*s, 48000); p->synths().prepare (48000, MixerEngine::kMaxBlock); p->synths().readyForRender (*s); p->setSong (s.get()); p->mixer().syncEffectsNow (s->mixer); std::vector<float> l ((size_t) std::max (block, MixerEngine::kMaxBlock)), r = l; p->render (l.data(), r.data(), MixerEngine::kMaxBlock); const int late = p->latencySamples(); p->playSong();
                double most = 0, pk = 0, sum = 0, own = 0; for (int d = 0; d < n + late; d += block) { p->render (l.data(), r.data(), block); for (int i = 0; i < block; ++i) if (const int q = d + i - late; q >= 0 && q < n) { const double v = w.getSample (0, q), x = std::abs (l[(size_t) i] - v); sum += x * x; own += v * v; most = std::max (most, x); pk = std::max (pk, std::abs (v)); } }
                std::printf ("  %-32s buffers of %4d against the WAV: furthest apart %.6f (peak %.2f), the difference %6.1f dB under the song\n", names[which], block, most, pk, 10 * std::log10 ((own + 1e-20) / (sum + 1e-20)));
            }
        }
    }
    // 2. while it plays
    const double rate = 48000; const int block = 256; const double budget = 1e6 * block / rate; PaulaProcessor proc; proc.setRateAndBufferSizeDetails (rate, block); proc.prepareToPlay (rate, block); { auto s = big (1); proc.replaceSong (std::move (*s)); } juce::Thread::sleep (300); proc.withLock ([&] { proc.player.playSong (0, 0); });
    std::atomic<bool> stop { false }; std::atomic<int> act { 0 }; struct Rec { float wall, cpu; int act; }; std::vector<Rec> rec; rec.reserve (1 << 20); std::atomic<bool> nan { false }; std::atomic<int> silent { 0 };
    std::thread audio ([&] { juce::AudioBuffer<float> b (2, block); juce::MidiBuffer m; auto next = Clock::now(); const auto period = std::chrono::nanoseconds ((long long) (1e9 * block / rate));
        while (! stop) { b.clear(); const double c0 = cpuUs(); const auto t = Clock::now(); proc.processBlock (b, m); rec.push_back ({ (float) std::chrono::duration<double, std::micro> (Clock::now() - t).count(), (float) (cpuUs() - c0), act.load() }); for (int i = 0; i < block; ++i) if (! std::isfinite (b.getSample (0, i))) nan = true; if (b.getMagnitude (0, block) == 0.0f) ++silent; next += period; std::this_thread::sleep_until (next); if (Clock::now() > next + period * 8) next = Clock::now(); } });
    struct Act { const char* name; std::function<void (int)> fn; int everyMs; };
    auto keep = big (7); juce::Random rnd (3);
    const Act acts[] = {
        { "nothing done (the control)", [] (int) {}, 100 },
        { "a note entered, with its undo step", [&] (int k) { proc.history.block (0, "EDIT", false); proc.withLock ([&] { proc.song.blocks[0].at (k % 64, k % 16).note = (uint8_t) (30 + k % 20); }); }, 50 },
        { "UNDO and REDO", [&] (int k) { if (k % 2) proc.history.redo(); else proc.history.undo(); }, 100 },
        { "an instrument replaced (a synth for a sample and back)", [&] (int k) { Instrument in; if (k % 2) makeBuiltin (in, kGrainKey); else in = keep->instruments[3]; proc.loadClearingSettings (3, in, "LOAD"); }, 250 },
        { "an effect put in and taken out", [&] (int k) { proc.history.mixer ("FX", false); proc.withLock ([&] { if (k % 2) proc.song.mixer.slot (trackSlot (2, 3)) = FxSlot(); else initFxSlot (proc.song.mixer.slot (trackSlot (2, 3)), FxType::Reverb); }); proc.updateMixerEffects(); }, 200 },
        { "a track sent to another group", [&] (int k) { proc.withLock ([&] { mixroute::setTrackDest (proc.song.mixer, 5, k % 5); }); }, 200 },
        { "SAVE: the song written to a file", [&] (int) { proc.capturePluginStates(); auto c = std::make_unique<Song> (proc.song); const auto d = writeSong (*c); if (d.getSize() < 100) bad = true; }, 300 },
        { "another large song opened, playing", [&] (int k) { auto s = big (2 + k); proc.replaceSong (std::move (*s)); proc.withLock ([&] { proc.player.playSong (0, 0); }); }, 500 },
    };
    std::printf ("\nThe large song through the app's own processor, 48 kHz / 256 (%.0f us a buffer), %d cores, while things are done to it\n%-56s %6s %8s %8s %8s %8s %9s %10s\n", budget, (int) std::thread::hardware_concurrency(), "", "times", "mean us", "p99", "longest", "its CPU", "late", "lock wait");
    int id = 0; for (const auto& a : acts)
    {
        pump (300); Diagnostics::get().resetCounts(); act = ++id; const auto end = Clock::now() + std::chrono::milliseconds ((int) (secs * 1000)); int k = 0; double slow = 0;
        while (Clock::now() < end) { const auto t = Clock::now(); a.fn (k++); slow = std::max (slow, std::chrono::duration<double, std::milli> (Clock::now() - t).count()); pump (a.everyMs); }
        const auto c = Diagnostics::get().counts(); act = 0; juce::Thread::sleep (30); std::vector<float> w; double cpu = 0, mean = 0; int late = 0; const size_t upto = rec.size(); for (size_t i = 0; i < upto; ++i) if (rec[i].act == id) { w.push_back (rec[i].wall); mean += rec[i].wall; cpu = std::max (cpu, (double) rec[i].cpu); late += rec[i].wall > budget; } std::sort (w.begin(), w.end());
        std::printf ("%-56s %6d %8.0f %8.0f %8.0f %8.0f %4d/%-5d %7.3f ms   the window held %.1f ms at most\n", a.name, k, mean / (double) w.size(), w[w.size() * 99 / 100], w.back(), cpu, late, (int) w.size(), c.maxLockMs, slow);
    }
    stop = true; audio.join(); std::printf ("\nnot a number anywhere: %s; silent buffers %d of %d\n", nan ? "NO, SOME" : "none", silent.load(), (int) rec.size()); return nan || bad ? 1 : 0;
}
