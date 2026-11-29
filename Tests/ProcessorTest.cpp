// Paula's Revenge - the audio processor's real-time contract (engineering audit PR-AUD-002, PR-AUD-016)
//
// Runs the real PaulaProcessor (no window): an oversized host block, and saving the state while the audio lock is held.
// Exit status 1 on any failure.
#include <JuceHeader.h>
#include "../Source/PluginProcessor.h"
#include <atomic>
#include <chrono>
#include <cstdio>
#include <thread>
#if defined(__GLIBC__)
 #include <malloc.h>   // (mallinfo2: catches malloc-based allocations too - juce::HeapBlock - which an operator new hook misses)
#endif

// allocations on threads that have `tracking` on
static thread_local bool tracking = false;
static std::atomic<long> allocations { 0 };
void* operator new (std::size_t n) { if (tracking) allocations.fetch_add (1); if (void* p = std::malloc (n ? n : 1)) return p; throw std::bad_alloc(); }
void* operator new[] (std::size_t n) { return operator new (n); }
void operator delete (void* p) noexcept { std::free (p); }
void operator delete[] (void* p) noexcept { std::free (p); }
void operator delete (void* p, std::size_t) noexcept { std::free (p); }
void operator delete[] (void* p, std::size_t) noexcept { std::free (p); }

static int failures = 0;
#define CHECK(cond) do { if (! (cond)) { std::printf ("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond); ++failures; } else std::printf ("ok   %s\n", #cond); } while (0)

int main()
{
    std::setvbuf (stdout, nullptr, _IONBF, 0);   // (a crash still shows how far it got)
    juce::ScopedJuceInitialiser_GUI init;
    auto proc = std::make_unique<PaulaProcessor>();
    proc->prepareToPlay (48000, 256);
    proc->monitorInput = true;   // (the input heard through: what goes in must come out, sample for sample)

    std::printf ("== PR-AUD-002: a host block 8x longer than prepared\n");
    {
        const int N = 2048;
        auto run = [&] (int block, std::vector<float>& outL)
        {
            outL.clear();
            for (int a = 0; a < N; a += block)
            {
                const int n = std::min (block, N - a);
                juce::AudioBuffer<float> buf (2, n);
                for (int i = 0; i < n; ++i) { const float v = 0.25f * std::sin ((a + i) * 0.01f); buf.setSample (0, i, v); buf.setSample (1, i, -v); }
                juce::MidiBuffer midi;
#if defined(__GLIBC__)
                const auto heapBefore = mallinfo2().uordblks;
#endif
                tracking = true; const long before = allocations.load();
                proc->processBlock (buf, midi);
                const long made = allocations.load() - before; tracking = false;
                if (block > 256 && made != 0) std::printf ("     %ld allocations in an oversized block\n", made);
                if (block > 256) CHECK (made == 0);
#if defined(__GLIBC__)
                const long grew = (long) mallinfo2().uordblks - (long) heapBefore;
                if (block > 256) { std::printf ("     heap in use grew by %ld bytes during the oversized block\n", grew); CHECK (grew <= 0); }
#endif
                for (int i = 0; i < n; ++i) outL.push_back (buf.getSample (0, i));
            }
        };
        std::vector<float> small, big;
        for (int warm = 0; warm < 4; ++warm) run (256, small);   // (settle the monitor's fade-in)
        run (256, small);
        const uint32_t before = proc->oversizedBlocks.load();
        run (N, big);
        CHECK (proc->oversizedBlocks.load() == before + 1);
        double maxd = 0; for (int i = 0; i < N; ++i) maxd = std::max (maxd, (double) std::abs (small[(size_t) i] - big[(size_t) i]));
        std::printf ("     max |256-sample blocks - one 2048 block| = %g\n", maxd);
        CHECK (maxd < 1.0e-6);
        double e = 0; for (float v : big) e += (double) v * v;
        CHECK (e > 1.0);   // (the input really came through)
    }

    std::printf ("== PR-AUD-016: saving the state doesn't wait for the audio lock (message thread)\n");
    {
        // a big song: 30 s of stereo sample, so packing it takes a while
        proc->withLock ([&] { auto& in = proc->song.instruments[0]; in.data.assign (48000 * 30, 1234); in.dataR.assign (48000 * 30, -1234); });
        std::atomic<bool> held { false }, release { false };
        std::thread audio ([&] {
            const juce::SpinLock::ScopedLockType sl (proc->lock);   // the audio thread, mid-block
            held = true;
            while (! release.load()) std::this_thread::sleep_for (std::chrono::milliseconds (1));
        });
        while (! held.load()) std::this_thread::sleep_for (std::chrono::milliseconds (1));
        const auto t0 = std::chrono::steady_clock::now();
        std::thread releaser ([&] { std::this_thread::sleep_for (std::chrono::milliseconds (1500)); release = true; });
        juce::MemoryBlock mb;
        proc->getStateInformation (mb);
        const double ms = std::chrono::duration<double, std::milli> (std::chrono::steady_clock::now() - t0).count();
        release = true; audio.join(); releaser.join();
        std::printf ("     state saved in %.0f ms while the lock was held for 1500 ms (%zu bytes)\n", ms, mb.getSize());
        CHECK (ms < 1400.0);   // (it used to wait for the lock: at least 1500 ms)
        CHECK (mb.getSize() > 1000);
    }
    proc->releaseResources();
    std::printf (failures == 0 ? "\nALL PASSED\n" : "\n%d FAILED\n", failures);
    return failures == 0 ? 0 : 1;
}
