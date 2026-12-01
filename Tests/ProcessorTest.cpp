// Paula's Revenge - the audio processor's real-time contract (engineering audit PR-AUD-002, PR-AUD-016)
//
// Runs the real PaulaProcessor (no window): an oversized host block, and saving the state while the audio lock is held.
// Exit status 1 on any failure.
#include <JuceHeader.h>
#include "../Source/PluginProcessor.h"
#include "../Source/PluginHost.h"
#include "../Source/RadioHost.h"
#include "../Source/SongFile.h"
#include "../Source/Autosave.h"
#include "../Source/Diagnostics.h"
#include "../Source/engine/BuiltinSynths.h"
#include <cstdlib>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <thread>
#include <mutex>
#include <limits>
#include <cmath>
#if defined(__GLIBC__)
 #include <malloc.h>   // (mallinfo2: catches malloc-based allocations too - juce::HeapBlock - which an operator new hook misses)
#endif

// allocations on threads that have `tracking` on
static thread_local bool tracking = false;
static std::atomic<long> allocations { 0 };
// PRV_TRACE_ALLOC=1: the first few tracked allocations' call stacks are kept (raw addresses; printed after the RT sweep -
// run them through addr2line -f -C -e prv_processor_test)
#if defined(__GLIBC__)
 #include <execinfo.h>
#endif
static void* allocTrace[8][24]; static int allocTraceDepth[8]; static std::atomic<int> allocTraces { 0 };
static bool traceAllocs = std::getenv ("PRV_TRACE_ALLOC") != nullptr;
void* operator new (std::size_t n)
{
    if (tracking)
    {
        allocations.fetch_add (1);
#if defined(__GLIBC__)
        if (traceAllocs) if (const int k = allocTraces.fetch_add (1); k < 8) allocTraceDepth[k] = backtrace (allocTrace[k], 24);
#endif
    }
    if (void* p = std::malloc (n ? n : 1)) return p;
    throw std::bad_alloc();
}
void* operator new[] (std::size_t n) { return operator new (n); }
static std::atomic<long> frees { 0 };
void operator delete (void* p) noexcept { if (tracking && p != nullptr) frees.fetch_add (1); std::free (p); }
void operator delete[] (void* p) noexcept { operator delete (p); }
void operator delete (void* p, std::size_t) noexcept { operator delete (p); }
void operator delete[] (void* p, std::size_t) noexcept { operator delete (p); }

// (RT sweep) blocking locks taken on a tracked thread: pthread mutexes and read/write locks (std::mutex, juce::CriticalSection,
// std::shared_mutex all end up here). The executable's definitions interpose libc's; the real ones come from RTLD_NEXT.
// juce::SpinLock (the documented audio lock, PR-AUD-001) is an atomic and is not counted here.
#if defined(__GLIBC__)
 #include <dlfcn.h>
 #include <pthread.h>
static std::atomic<long> mutexLocks { 0 };
using MutexFn = int (*) (pthread_mutex_t*);
using RwFn = int (*) (pthread_rwlock_t*);
// (resolved on first use: libraries lock mutexes before this file's static constructors run)
extern "C" int pthread_mutex_lock (pthread_mutex_t* m)
{
    static const MutexFn real = (MutexFn) dlsym (RTLD_NEXT, "pthread_mutex_lock");
    if (tracking) mutexLocks.fetch_add (1);
    return real (m);
}
extern "C" int pthread_rwlock_rdlock (pthread_rwlock_t* l)
{
    static const RwFn real = (RwFn) dlsym (RTLD_NEXT, "pthread_rwlock_rdlock");
    if (tracking) mutexLocks.fetch_add (1);
    return real (l);
}
extern "C" int pthread_rwlock_wrlock (pthread_rwlock_t* l)
{
    static const RwFn real = (RwFn) dlsym (RTLD_NEXT, "pthread_rwlock_wrlock");
    if (tracking) mutexLocks.fetch_add (1);
    return real (l);
}
// and the C allocator itself on a tracked thread (juce::HeapBlock, strdup, C libraries): mallinfo2 is process-wide, so a
// worker thread's allocation would show there too; these count the tracked thread's own
static std::atomic<long> cAllocs { 0 }, cFrees { 0 };
extern "C" void* __libc_malloc (size_t);
extern "C" void* __libc_calloc (size_t, size_t);
extern "C" void* __libc_realloc (void*, size_t);
extern "C" void  __libc_free (void*);
extern "C" void* malloc (size_t n)            { if (tracking) cAllocs.fetch_add (1); return __libc_malloc (n); }
extern "C" void* calloc (size_t n, size_t m)  { if (tracking) cAllocs.fetch_add (1); return __libc_calloc (n, m); }
extern "C" void* realloc (void* p, size_t n)  { if (tracking) cAllocs.fetch_add (1); return __libc_realloc (p, n); }
extern "C" void  free (void* p)               { if (tracking && p != nullptr) cFrees.fetch_add (1); __libc_free (p); }
 #define PRV_COUNT_LOCKS 1
#endif


// a stand-in plug-in instrument: counts what MIDI arrives, and when
struct MockSynth : juce::AudioPluginInstance
{
    MockSynth() : juce::AudioPluginInstance (BusesProperties().withOutput ("Out", juce::AudioChannelSet::stereo(), true)) {}
    int on[128] {}, off[128] {}, events = 0, lastBlockEvents = 0, firstOnAt = -1, blocks = 0;
    void fillInPluginDescription (juce::PluginDescription& d) const override { d.name = "MOCK"; d.isInstrument = true; }
    const juce::String getName() const override { return "MOCK"; }
    void prepareToPlay (double, int) override {}
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer& m) override
    {
        lastBlockEvents = 0;
        for (const auto meta : m)
        {
            const auto msg = meta.getMessage(); ++events; ++lastBlockEvents;
            if (msg.isNoteOn()) { ++on[msg.getNoteNumber()]; if (firstOnAt < 0) firstOnAt = blocks * 100000 + meta.samplePosition; }
            else if (msg.isNoteOff()) ++off[msg.getNoteNumber()];
            else if (msg.isAllNotesOff()) for (int k = 0; k < 128; ++k) off[k] = on[k];
        }
        b.clear(); ++blocks;
    }
    double getTailLengthSeconds() const override { return 0; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    juce::AudioProcessorEditor* createEditor() override { return nullptr; }
    bool hasEditor() const override { return false; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override {}
    void setStateInformation (const void*, int) override {}
};

// (PR-AUD-020) stand-in plug-ins with more than the main buses
struct MockBase : juce::AudioPluginInstance
{
    using juce::AudioPluginInstance::AudioPluginInstance;
    void fillInPluginDescription (juce::PluginDescription& d) const override { d.name = getName(); }
    const juce::String getName() const override { return "MOCKBUS"; }
    void prepareToPlay (double, int) override {}
    void releaseResources() override {}
    double getTailLengthSeconds() const override { return 0; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    juce::AudioProcessorEditor* createEditor() override { return nullptr; }
    bool hasEditor() const override { return false; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override {}
    void setStateInformation (const void*, int) override {}
};
// a compressor that keys off its sidechain whenever that bus is on (as many do): fed silence there, it shuts
struct MockKeyedComp : MockBase
{
    MockKeyedComp() : MockBase (BusesProperties().withInput ("In", juce::AudioChannelSet::stereo(), true)
                                                 .withOutput ("Out", juce::AudioChannelSet::stereo(), true)
                                                 .withInput ("Sidechain", juce::AudioChannelSet::stereo(), false)) {}
    bool isBusesLayoutSupported (const BusesLayout& l) const override
    {
        return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo() && l.getMainInputChannelSet() == juce::AudioChannelSet::stereo();
    }
    void processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer&) override
    {
        float key = 1.0f;
        if (auto* sc = getBus (true, 1); sc != nullptr && sc->isEnabled())
        {
            key = 0.0f;
            const auto sb = getBusBuffer (b, true, 1);
            for (int c = 0; c < sb.getNumChannels(); ++c) key = std::max (key, sb.getMagnitude (c, 0, sb.getNumSamples()));
        }
        // (keyed: louder key, more gain; the internal key: half gain)
        const float g = key > 0.0f ? 0.5f : 0.0f;
        for (int c = 0; c < 2; ++c) b.applyGain (c, 0, b.getNumSamples(), g);
    }
};
// mono only, in and out
struct MockMono : MockBase
{
    MockMono() : MockBase (BusesProperties().withInput ("In", juce::AudioChannelSet::mono(), true).withOutput ("Out", juce::AudioChannelSet::mono(), true)) {}
    bool isBusesLayoutSupported (const BusesLayout& l) const override
    {
        return l.getMainOutputChannelSet() == juce::AudioChannelSet::mono() && l.getMainInputChannelSet() == juce::AudioChannelSet::mono();
    }
    void processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer&) override { b.applyGain (2.0f); }
};
// an instrument with three extra stereo outputs, on by default: counts the channels it was asked to render
struct MockMultiOut : MockBase
{
    MockMultiOut() : MockBase (BusesProperties().withOutput ("Main", juce::AudioChannelSet::stereo(), true)
                                                .withOutput ("Aux 1", juce::AudioChannelSet::stereo(), true)
                                                .withOutput ("Aux 2", juce::AudioChannelSet::stereo(), true)
                                                .withOutput ("Aux 3", juce::AudioChannelSet::stereo(), true)) {}
    bool isBusesLayoutSupported (const BusesLayout& l) const override { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }
    int channelsRendered = 0;
    void processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer&) override
    {
        channelsRendered = getTotalNumOutputChannels();
        for (int c = 0; c < b.getNumChannels(); ++c) b.clear (c, 0, b.getNumSamples());
        for (int i = 0; i < b.getNumSamples(); ++i) { b.setSample (0, i, 0.25f); b.setSample (1, i, -0.25f); }
    }
};

// (PR-AUD-021) a ramp that runs on from block to block, with a spike where each note-on lands
struct MockRamp : MockBase
{
    MockRamp() : MockBase (BusesProperties().withOutput ("Out", juce::AudioChannelSet::stereo(), true)) {}
    bool isBusesLayoutSupported (const BusesLayout& l) const override { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }
    long t = 0;
    void processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer& m) override
    {
        for (int i = 0; i < b.getNumSamples(); ++i) { const float v = (float) ((t + i) % 1000) * 0.001f; b.setSample (0, i, v); b.setSample (1, i, -v); }
        for (const auto meta : m) if (meta.getMessage().isNoteOn()) b.setSample (0, meta.samplePosition, 5.0f);
        t += b.getNumSamples();
    }
};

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

    std::printf ("== PR-SW-005: the song copied without the lock while it plays and is edited (a race test: run under TSan)\n");
    {
        // the audio thread plays the song; the message thread edits it under the lock (as the editor does) and, between
        // edits, copies it without the lock and packs the copy on a worker (as the autosave and Save do). The claim
        // under test: nothing but the message thread ever writes the song. TSan reports any write the copy races with
        const char* env = std::getenv ("PRV_STRESS_MS");
        const int ms = env != nullptr ? std::max (100, std::atoi (env)) : 600;
        proc->withLock ([&]
        {
            proc->song.instruments[0].clear();   // (the 30 s sample from above: copies are quicker without it)
            auto& in = proc->song.instruments[1]; in.clear(); in.name = "STRESS"; in.volume = 64; in.data.assign (4800, 0);
            for (int i = 0; i < 4800; ++i) in.data[(size_t) i] = (int16_t) (8000 * std::sin (i * 0.05));
            for (int line = 0; line < 64; line += 2) proc->song.blocks[0].at (line, line % 4) = { (uint8_t) (37 + line % 12), 2, 0, 0 };
            proc->player.playSong (0, 0);
        });
        std::atomic<bool> stop { false };
        std::atomic<long> blocks { 0 };
        // (the control: PRV_STRESS_RACE=1 makes the audio thread write the song itself, unlocked - TSan must report it)
        const bool plantRace = std::getenv ("PRV_STRESS_RACE") != nullptr;
        std::thread audio ([&]
        {
            juce::AudioBuffer<float> buf (2, 256); juce::MidiBuffer midi;
            while (! stop.load())
            {
                if (plantRace) proc->song.instruments[1].volume = (int) (blocks.load() % 64);
                buf.clear();
                midi.clear(); midi.addEvent (juce::MidiMessage::noteOn (1, 48 + (int) (blocks.load() % 24), (juce::uint8) 100), 3);
                proc->processBlock (buf, midi);
                ++blocks;
            }
        });
        std::vector<std::thread> packers;
        long copies = 0, edits = 0; size_t bytes = 0;
        std::atomic<size_t> packed { 0 };
        const auto end = std::chrono::steady_clock::now() + std::chrono::milliseconds (ms);
        while (edits < 2000 && (edits < 40 || std::chrono::steady_clock::now() < end))   // (40 at least: slow under sanitizers)
        {
            proc->withLock ([&]
            {
                auto& b = proc->song.blocks[0];
                const int line = (int) (edits % 64);
                b.at (line, (int) (edits % 4)) = { (uint8_t) (37 + edits % 24), 2, 0, 0 };
                auto& in = proc->song.instruments[1];
                in.volume = (int) (32 + edits % 32);
                if (edits % 16 == 0) in.data.resize (in.data.size() == 4800 ? 9600 : 4800, 1000);
            });
            proc->history.block (0, "STRESS", true);
            ++edits;
            auto copy = std::make_shared<prv::Song> (proc->song);   // (no lock: the autosave's and Save's copy)
            ++copies;
            if (packers.size() < 4)
                packers.emplace_back ([copy, &packed] { packed += prv::writeSong (*copy).getSize(); });
            else { for (auto& t : packers) t.join(); packers.clear(); }
            if (edits % 25 == 0) { juce::MemoryBlock mb; proc->getStateInformation (mb); bytes += mb.getSize(); }
        }
        stop = true; audio.join();
        for (auto& t : packers) t.join();
        proc->withLock ([&] { proc->player.stop(); });
        std::printf ("     %ld edits, %ld copies (%zu bytes packed), %ld audio blocks, %zu bytes of state, in %d ms\n",
                     edits, copies, packed.load(), blocks.load(), bytes, ms);
        CHECK (edits > 10 && blocks.load() > 10 && packed.load() > 0);
    }

    std::printf ("== PR-AUD-018: replacing the project doesn't keep the audio waiting while the undo history is freed\n");
    {
        // a large history (instrument steps of a 1.5 M-sample instrument and block steps), then a new song loaded while the
        // audio thread runs; the audio thread's longest wait for the lock (DIAGNOSTICS, measured in processBlock) is compared
        // with a control that frees the same history inside the lock (what replaceSong did before the correction)
        auto fill = [&]
        {
            proc->withLock ([&] { auto& in = proc->song.instruments[2]; in.clear(); in.name = "BIG"; in.data.assign (1500000, 100); });
            for (int i = 0; i < 100; ++i)
            {
                proc->history.instrument (2, "BIG " + juce::String (i));
                proc->withLock ([&] { proc->song.instruments[2].data[(size_t) i] = (int16_t) i; });   // (a different step each time)
                proc->history.block (0, "B " + juce::String (i));
            }
        };
        auto runWith = [&] (std::function<void()> action)
        {
            std::atomic<bool> stop { false };
            std::thread audio ([&]
            {
                juce::AudioBuffer<float> buf (2, 128); juce::MidiBuffer midi;
                while (! stop.load()) { buf.clear(); proc->processBlock (buf, midi); }
            });
            std::this_thread::sleep_for (std::chrono::milliseconds (50));
            prv::Diagnostics::get().resetCounts();
            const auto t0 = std::chrono::steady_clock::now();
            action();
            const double actionMs = std::chrono::duration<double, std::milli> (std::chrono::steady_clock::now() - t0).count();
            std::this_thread::sleep_for (std::chrono::milliseconds (50));
            stop = true; audio.join();
            return std::make_pair (prv::Diagnostics::get().counts().maxLockMs, actionMs);
        };
        fill();
        const int steps = proc->history.size();
        const auto [controlWait, controlMs] = runWith ([&] { proc->withLock ([&] { proc->history.clear(); }); });   // (the old order)
        fill();
        const auto [wait, loadMs] = runWith ([&] { prv::Song fresh; proc->replaceSong (std::move (fresh)); });
        std::printf ("     history of %d steps: freed inside the lock (control) -> the audio waited up to %.3f ms (action %.1f ms);\n"
                     "     replaceSong -> the audio waited up to %.3f ms (load %.1f ms); history after the load: %d steps\n",
                     steps, controlWait, controlMs, wait, loadMs, proc->history.size());
        CHECK (proc->history.size() == 0);
        // the load's own locked section (swap, mixer and synth changes) is small: the wait must be under a fifth of the
        // control's when the control is measurable (> 1 ms), and under 2 ms in any case (a 128-sample block at 48 kHz is 2.67 ms)
        CHECK (wait < 2.0 && (controlWait < 1.0 || wait < controlWait * 0.2));
    }

    std::printf ("== PR-AUD-009: a hosted plug-in instrument's MIDI: no allocation, no stuck notes\n");
    {
        prv::PluginHost host;
        auto mockOwned = std::make_unique<MockSynth>();
        auto* mock = mockOwned.get();
        prv::PluginSynthImpl syn (host, std::move (mockOwned), nullptr);
        syn.prepare (48000, 512);
        std::vector<float> L (512), R (512);
        syn.render (L.data(), R.data(), 512);   // (warm)
        // 1500 note-ons and their note-offs in one block: more than the queue holds
#if defined(__GLIBC__)
        const auto heapBefore = mallinfo2().uordblks;
#endif
        tracking = true; const long before = allocations.load();
        for (int i = 0; i < 1500; ++i) syn.noteOn (24 + i % 72, 100, 10);
        for (int i = 0; i < 1500; ++i) syn.noteOff (24 + i % 72, 20);
        syn.render (L.data(), R.data(), 512);
        const long made = allocations.load() - before; tracking = false;
#if defined(__GLIBC__)
        const long grew = (long) mallinfo2().uordblks - (long) heapBefore;
        std::printf ("     heap grew %ld bytes\n", grew);
        CHECK (grew <= 0);
#endif
        CHECK (made == 0);
        int stuck = 0; for (int k = 0; k < 128; ++k) if (mock->on[k] > mock->off[k]) ++stuck;
        std::printf ("     %d events delivered, %u dropped, %d notes left on\n", mock->lastBlockEvents, syn.droppedMidi(), stuck);
        CHECK (stuck == 0);
        CHECK (syn.droppedMidi() > 0);
        // an event past this block arrives in the next one, at the right place (PR-AUD-014's contract)
        MockSynth* m2 = nullptr;
        { auto o = std::make_unique<MockSynth>(); m2 = o.get(); prv::PluginSynthImpl s2 (host, std::move (o), nullptr); s2.prepare (48000, 512);
          s2.noteOn (60, 100, 600); s2.render (L.data(), R.data(), 512); s2.render (L.data(), R.data(), 512);
          std::printf ("     a note queued at 600 arrived at block %d, sample %d\n", m2->firstOnAt / 100000, m2->firstOnAt % 100000);
          CHECK (m2->firstOnAt == 1 * 100000 + 88); }
    }

    std::printf ("== PR-AUD-020: hosted plug-ins get their main buses only\n");
    {
        prv::PluginHost host;
        std::vector<float> L (256), R (256);
        auto fill = [&] { for (int i = 0; i < 256; ++i) { L[(size_t) i] = 0.5f; R[(size_t) i] = -0.5f; } };
        {
            auto o = std::make_unique<MockKeyedComp>(); auto* m = o.get();
            prv::PluginEffect fx (host, std::move (o), nullptr); fx.prepare (48000);
            fill(); fx.process (L.data(), R.data(), 256, nullptr, 125);
            std::printf ("     keyed compressor: sidechain on %d, out %.3f / %.3f (in 0.5 / -0.5)\n", (int) m->getBus (true, 1)->isEnabled(), L[100], R[100]);
            CHECK (! m->getBus (true, 1)->isEnabled());
            CHECK (std::abs (L[100] - 0.25f) < 1e-6f && std::abs (R[100] + 0.25f) < 1e-6f);   // (it used to shut: 0)
        }
        {
            auto o = std::make_unique<MockMono>(); auto* m = o.get();
            prv::PluginEffect fx (host, std::move (o), nullptr); fx.prepare (48000);
            fill(); L[0] = 1.0f; R[0] = 0.0f; fx.process (L.data(), R.data(), 256, nullptr, 125);
            std::printf ("     mono effect: %d in, %d out; out %.3f / %.3f\n", m->getTotalNumInputChannels(), m->getTotalNumOutputChannels(), L[0], R[0]);
            CHECK (m->getTotalNumInputChannels() == 1 && m->getTotalNumOutputChannels() == 1);
            CHECK (std::abs (L[0] - 1.0f) < 1e-6f && std::abs (R[0] - 1.0f) < 1e-6f && std::abs (L[100]) < 1e-6f);   // (L+R)/2 * 2, both sides
        }
        {
            auto o = std::make_unique<MockMultiOut>(); auto* m = o.get();
            prv::PluginSynthImpl syn (host, std::move (o), nullptr); syn.prepare (48000, 512);
            syn.render (L.data(), R.data(), 256);
            std::printf ("     multi-output instrument: %d channels rendered, out %.3f / %.3f\n", m->channelsRendered, L[10], R[10]);
            CHECK (m->channelsRendered == 2);   // (it used to be 8: three outputs nobody hears)
            CHECK (std::abs (L[10] - 0.25f) < 1e-6f && std::abs (R[10] + 0.25f) < 1e-6f);
        }
    }

    std::printf ("== PR-AUD-021: a hosted instrument asked for more than it was prepared for\n");
    {
        prv::PluginHost host;
        auto render = [&] (bool oneCall)
        {
            prv::PluginSynthImpl syn (host, std::make_unique<MockRamp>(), nullptr); syn.prepare (48000, 512);
            std::vector<float> L (2048, -9.0f), R (2048, -9.0f);
            syn.noteOn (60, 100, 100); syn.noteOn (62, 100, 700); syn.noteOn (64, 100, 1900);
            if (oneCall) syn.render (L.data(), R.data(), 2048);
            else for (int a = 0; a < 2048; a += 512) syn.render (L.data() + a, R.data() + a, 512);
            return L;
        };
        const auto one = render (true), split = render (false);
        double d = 0; int spikes = 0, untouched = 0;
        for (size_t i = 0; i < one.size(); ++i) { d = std::max (d, (double) std::abs (one[i] - split[i])); spikes += one[i] > 4.0f; untouched += one[i] == -9.0f; }
        std::printf ("     one 2048 call vs four 512s: largest difference %g; notes %d of 3; samples left untouched %d\n", d, spikes, untouched);
        CHECK (d == 0.0 && spikes == 3 && untouched == 0);   // (it used to render 512 and leave 1536 as they were)
        CHECK (one[100] > 4.0f && one[700] > 4.0f && one[1900] > 4.0f);
    }

    std::printf ("== PR-AUD-017: arming a 5-minute take holds the audio lock for a swap, not an allocation\n");
    {
        using C = std::chrono::steady_clock;
        auto ms = [] (C::time_point a) { return std::chrono::duration<double, std::milli> (C::now() - a).count(); };
        double worstArm = 0, worstStop = 0, worstTake = 0, worstMake = 0; size_t kept = 0, cap = 0;
        std::vector<float> takeL, takeR, blk (256, 0.25f);
        for (int round = 0; round < 3; ++round)
        {
            auto t = C::now();
            auto room = prv::TakeRecorder::makeBuffers (48000, 300.0);   // (the message thread, no lock)
            worstMake = std::max (worstMake, ms (t));
            prv::TakeRecorder::Buffers old;
            double held = 0;
            proc->withLock ([&] { const auto a = C::now(); old = proc->recorder.arm (std::move (room), 48000, prv::RecTrigger::Manual, 0.1f); held = ms (a); });
            worstArm = std::max (worstArm, held);
            old = {};
            for (int b = 0; b < 100; ++b) proc->recorder.process (blk.data(), blk.data(), 256, false);
            proc->withLock ([&] { const auto a = C::now(); old = proc->recorder.stop(); held = ms (a); });
            worstStop = std::max (worstStop, held);
            proc->withLock ([&] { const auto a = C::now(); old = proc->recorder.takeAway (takeL, takeR); held = ms (a); });
            worstTake = std::max (worstTake, held);
            takeL.shrink_to_fit(); takeR.shrink_to_fit();
            kept = takeL.size(); cap = takeL.capacity();
        }
        std::printf ("     making the room (outside the lock) up to %.1f ms; under the lock: arm %.3f ms, stop %.3f ms, take %.3f ms\n",
                     worstMake, worstArm, worstStop, worstTake);
        std::printf ("     the take: %zu frames kept, capacity %zu (it used to keep the whole 5-minute room)\n", kept, cap);
        CHECK (worstArm < 1.0 && worstStop < 1.0 && worstTake < 1.0);   // (arm used to hold it 12-89 ms)
        CHECK (kept == 25600 && cap == kept);
        CHECK (proc->recorder.state() == prv::TakeRecorder::State::Idle);
    }

    std::printf ("== PR-SW-006: a radio directory fetch that outlives the directory\n");
    {
        // a network that hangs for 3 s on every request (a stalled connection)
        struct SlowNet : prv::RadioNet
        {
            std::atomic<int> calls { 0 }, finished { 0 };
            juce::String get (const juce::String&, juce::String& e) override { ++calls; juce::Thread::sleep (3000); ++finished; e = "TIMED OUT"; return {}; }
            std::unique_ptr<Stream> open (const juce::String&, juce::String& e) override { e = "NO"; return nullptr; }
        };
        auto slow = std::make_shared<SlowNet>();
        {
            auto sw = std::make_unique<prv::RadioNetSwitch>();
            sw->inner = slow;
            {
                prv::RadioDirectory dir (*sw);
                dir.fetch (prv::RadioDirectory::Kind::Genre, "jungle", [] (std::vector<prv::RadioStation>, juce::String) {});
                juce::Thread::sleep (200);
            }   // (the directory goes after its 2 s wait; the fetch is still stuck in the network)
        }       // (and the net switch goes too)
        // the fetch finishes later, with nothing it touches freed (it holds the directory's state and the network)
        for (int i = 0; i < 100 && slow->finished.load() < 2; ++i) juce::Thread::sleep (100);
        juce::Thread::sleep (300);
        std::printf ("     the fetch made %d requests, %d finished after the directory had gone\n", slow->calls.load(), slow->finished.load());
        CHECK (slow->calls.load() >= 1 && slow->finished.load() == slow->calls.load());
        CHECK (slow->calls.load() <= 2);   // (it stops trying more servers once the directory has gone)
    }

    std::printf ("== PR-AUD-001 / PR-QA-002: the audio lock is measured - every wait, and who held it long\n");
    {
        auto& dg = prv::Diagnostics::get();
        int64_t waitsBefore = 0; for (int b = 0; b < prv::Diagnostics::kWaitBuckets; ++b) waitsBefore += dg.waitCount (b);
        juce::AudioBuffer<float> buf (2, 256); juce::MidiBuffer midi;
        for (int i = 0; i < 20; ++i) proc->processBlock (buf, midi);
        int64_t waitsAfter = 0; for (int b = 0; b < prv::Diagnostics::kWaitBuckets; ++b) waitsAfter += dg.waitCount (b);
        std::printf ("     %lld blocks counted in the wait histogram (short waits included)\n", (long long) (waitsAfter - waitsBefore));
        CHECK (waitsAfter - waitsBefore == 20);
        const int line = __LINE__ + 1;
        proc->withLock ([] { std::this_thread::sleep_for (std::chrono::milliseconds (3)); });   // (a holder that takes too long)
        bool found = false;
        for (const auto& h : dg.holders())
            if (juce::String (h.file).endsWith ("ProcessorTest.cpp") && h.line == line) { found = h.maxMs >= 3.0; std::printf ("     recorded: %s:%d held %.2f ms\n", juce::File (h.file).getFileName().toRawUTF8(), h.line, h.maxMs); }
        CHECK (found);
    }

    std::printf ("== PR-AUD-019 / -022: the hosted plug-ins' play head reports the song's own position\n");
    {
        prv::HostPlayHead ph;
        ph.chunkTransport (6.5, 120.0, true, 48000.0);
        const auto pos = ph.getPosition();
        CHECK (pos.hasValue() && *pos->getPpqPosition() == 6.5 && *pos->getPpqPositionOfLastBarStart() == 4.0);
        CHECK (pos->getIsPlaying() && *pos->getBpm() == 120.0 && *pos->getTimeInSamples() == 156000);
        ph.chunkTransport (6.5, 120.0, false, 48000.0);
        CHECK (! ph.getPosition()->getIsPlaying());
    }
    // (evidence for NEW-001 settings copies, NEW-008 modulation tables from the first block, NEW-009 SysEx input, with
    //  PR-AUD-002 / -010: every built-in synth and effect, counted from block 0 - no allocation, free or mutex)
    std::printf ("== RT-SWEEP: a full song through processBlock - every built-in synth, every built-in effect, live MIDI,\n"
                 "   transport jumps, block sizes 1..2048, NaN / Inf input: no allocation, no free, no mutex, finite output\n");
    {
        const char* keys[] = { "SYN:SUB", "SYN:REESE", "SYN:RAVE", "SYN:ROM", "SYN:MORPH", "SYN:ACID", "SYN:TG101",
                               "SYN:HELIX", "SYN:CRAFTY", "SYN:PAD", "SYN:808", "SYN:909", "SYN:GRAIN" };
        constexpr int kSynths = (int) (sizeof (keys) / sizeof (keys[0]));
        prv::Song s;
        s.numTracks = 16;
        for (int i = 0; i < kSynths; ++i) prv::makeBuiltin (s.instruments[(size_t) i], keys[i]);
        {   // two sample instruments: a looped square and a one-shot noise burst (stereo)
            auto& sq = s.instruments[(size_t) kSynths];
            sq.name = "SQUARE"; sq.data.resize (64);
            for (int i = 0; i < 64; ++i) sq.data[(size_t) i] = (int16_t) (i < 32 ? 20000 : -20000);
            sq.loopStart = 0; sq.loopLength = 64;
            auto& nz = s.instruments[(size_t) kSynths + 1];
            nz.name = "NOISE"; nz.data.resize (4000); nz.dataR.resize (4000);
            uint32_t r = 1;
            for (int i = 0; i < 4000; ++i) { r = r * 1664525u + 1013904223u; nz.data[(size_t) i] = (int16_t) ((int) (r >> 17) - 16384); nz.dataR[(size_t) i] = (int16_t) -nz.data[(size_t) i]; }
        }
        const int kIns = kSynths + 2;
        s.blocks.assign (2, prv::Block {});
        for (int b = 0; b < 2; ++b)
        {
            auto& bl = s.blocks[(size_t) b];
            bl.lines = b == 0 ? 64 : 48;
            for (int t = 0; t < 16; ++t)
                for (int l = (t % 4); l < bl.lines; l += 4 + (t % 3))
                {
                    const int ins = (t + l / 8) % kIns;
                    bl.at (l, t) = prv::Cell { (uint8_t) (25 + (t * 5 + l) % 36), (uint8_t) (ins + 1), 0, 0 };
                    if (l + 2 < bl.lines) bl.at (l + 2, t) = prv::Cell { prv::kNoteOff, 0, 0, 0 };
                }
            bl.at (8, 0).cmd = 0x0; bl.at (8, 0).param = 0x37;     // arpeggio
            bl.at (16, 1).cmd = 0x4; bl.at (16, 1).param = 0x46;   // vibrato
            bl.at (20, 2).cmd = 0x3; bl.at (20, 2).param = 0x08;   // tone porta
            bl.at (40, 4).cmd = 0xA; bl.at (40, 4).param = 0x02;   // volume slide
            bl.at (44, 5).cmd = 0xE; bl.at (44, 5).param = 0x93;   // retrigger
            bl.at (30, 6).cmd = 0xF; bl.at (30, 6).param = b == 0 ? 0x8C : 0xA0;   // tempo changes
        }
        s.sequence = { 0, 1, 0, 1 };
        // every built-in effect somewhere: the 16 tracks' inserts, then the master's
        int fx = 1;
        for (int t = 0; t < 16; ++t)
        {
            s.mixer.ch[t].send[0] = 0.3f; s.mixer.ch[t].send[1] = 0.2f;
            for (int k = 0; k < prv::kInserts; ++k)
            {
                auto type = (prv::FxType) fx;
                if (type == prv::FxType::Plugin) type = (prv::FxType) ++fx;
                if (! prv::isBuiltinFx (type)) continue;
                auto& sl = s.mixer.slot (prv::trackSlot (t, k));
                sl.type = type;
                for (int q = 0; q < prv::kFxParams; ++q) sl.p[q] = 0.15f + 0.07f * (float) ((q * 3 + fx) % 10);
                if (++fx >= (int) prv::FxType::Count) fx = 1;
            }
        }
        s.mixer.setUpDuck (0, 0xFFFEu, 0.5f, 120.0f);
        proc->replaceSong (std::move (s));
        proc->updateMixerEffects();
        int loaded = 0; for (int i = 0; i < kSynths; ++i) loaded += proc->pluginLoadedInstrument (i) ? 1 : 0;
        std::printf ("     %d of %d built-in synths running\n", loaded, kSynths);
        CHECK (loaded == kSynths);
        proc->withLock ([&] { proc->player.playSong(); });

        uint32_t rng = 12345;
        auto rnd = [&] (int n) { rng = rng * 1664525u + 1013904223u; return (int) ((rng >> 8) % (uint32_t) n); };
        long allocs = 0, freed = 0, locks = 0, cAllocated = 0, cFreed = 0, heapGrowth = 0, nonFinite = 0, worstAllocBlock = -1;
        double afterNaN = 0;
        int nanBlocks = 0, blocks = 0;
        const long totalSamples = (long) (std::getenv ("PRV_RT_SECONDS") ? std::atof (std::getenv ("PRV_RT_SECONDS")) : 30.0) * 48000;
        juce::AudioBuffer<float> buf (2, 2048);
        juce::MidiBuffer midi;
        midi.ensureSize (4096);
        long done = 0;
        bool warm = false;
#if defined(__GLIBC__)
        if (traceAllocs) { void* t[2]; backtrace (t, 2); }   // (its first call loads libgcc: not on the audio thread)
#endif
        allocTraces = 0;
        while (done < totalSamples)
        {
            const int pick = rnd (100);
            const int n = pick < 2 ? 2048 : pick < 10 ? 1 + rnd (16) : pick < 20 ? 256 : 1 + rnd (256);
            buf.setSize (2, n, false, false, true);
            const bool poison = warm && rnd (100) < 3;
            for (int c = 0; c < 2; ++c)
                for (int i = 0; i < n; ++i)
                    buf.setSample (c, i, poison && i == n / 2 ? (c == 0 ? std::numeric_limits<float>::quiet_NaN() : std::numeric_limits<float>::infinity())
                                                                : 0.05f * std::sin ((float) (done + i) * 0.02f));
            nanBlocks += poison ? 1 : 0;
            midi.clear();
            if (rnd (4) == 0)
            {
                const int note = 36 + rnd (48);
                midi.addEvent (juce::MidiMessage::noteOn (1, note, (juce::uint8) (40 + rnd (80))), rnd (n));
                midi.addEvent (juce::MidiMessage::noteOff (1, note), rnd (n));
                if (rnd (3) == 0) midi.addEvent (juce::MidiMessage::controllerEvent (1, 1, rnd (128)), rnd (n));
                if (rnd (5) == 0) midi.addEvent (juce::MidiMessage::pitchWheel (1, rnd (16384)), rnd (n));
                if (rnd (6) == 0)
                {   // (RT-002) a System Exclusive message longer than juce::MidiMessage keeps inline (8 bytes)
                    uint8_t sx[40]; sx[0] = 0xF0; for (int i = 1; i < 39; ++i) sx[i] = (uint8_t) rnd (128); sx[39] = 0xF7;
                    midi.addEvent (sx, 40, rnd (n));
                }
            }
            // the message thread's side (not tracked): jam another instrument, jump around, stop and start
            if (blocks % 40 == 39)
            {
                const int what = rnd (4);
                proc->jamInstrument = rnd (kIns);
                proc->withLock ([&] {
                    if (what == 0) proc->player.playSong (rnd (4));
                    else if (what == 1) proc->player.playBlock (rnd (2), rnd (32));
                    else if (what == 2) { proc->player.stop(); }
                    else proc->player.playSong (0, rnd (48));
                });
            }
            if (blocks % 40 == 0 && ! proc->player.isPlaying()) proc->withLock ([&] { proc->player.playSong(); });
#if defined(__GLIBC__)
            const auto heapBefore = (long) mallinfo2().uordblks;
#endif
            const long a0 = allocations.load(), f0 = frees.load();
#if defined(PRV_COUNT_LOCKS)
            const long m0 = mutexLocks.load(), c0 = cAllocs.load(), cf0 = cFrees.load();
#endif
            tracking = true;
            proc->processBlock (buf, midi);
            tracking = false;
            // (RT-001) from the very first block: the song was loaded and prepared on the message thread, nothing is
            // left to build lazily on the audio thread
            {
                const long a = allocations.load() - a0;
                allocs += a; freed += frees.load() - f0;
                if (a > 0 && worstAllocBlock < 0) worstAllocBlock = blocks;
#if defined(PRV_COUNT_LOCKS)
                locks += mutexLocks.load() - m0;
                cAllocated += cAllocs.load() - c0; cFreed += cFrees.load() - cf0;
#endif
#if defined(__GLIBC__)
                heapGrowth += std::max (0L, (long) mallinfo2().uordblks - heapBefore);
#endif
            }
            for (int c = 0; c < 2; ++c)
                for (int i = 0; i < n; ++i)
                {
                    const float v = buf.getSample (c, i);
                    if (! std::isfinite (v)) ++nonFinite;
                    else if (nanBlocks > 0) afterNaN += (double) v * v;
                }
            done += n; ++blocks;
            if (! warm && done >= 4 * 48000) warm = true;   // (NaN / Inf input from 4 s in: the song is going by then)
        }
#if defined(__GLIBC__)
        for (int k = 0; k < std::min (8, allocTraces.load()); ++k)
        {
            std::printf ("     allocation %d:", k);
            for (int d = 0; d < allocTraceDepth[k]; ++d)
            {
                Dl_info di {};   // (as file offsets, for addr2line)
                const bool ours = dladdr (allocTrace[k][d], &di) != 0 && di.dli_fname != nullptr && juce::String (di.dli_fname).contains ("prv_processor_test");
                if (ours) std::printf (" 0x%lx", (unsigned long) ((char*) allocTrace[k][d] - (char*) di.dli_fbase));
            }
            std::printf ("\n");
        }
#endif
        std::printf ("     the C allocator on the audio thread: %ld allocations, %ld frees (operator new included)\n", cAllocated, cFreed);
        std::printf ("     %d blocks, %d with NaN / Inf input; from the first block: %ld allocations (first in block %ld), %ld frees, "
                     "%ld mutex locks, heap grew by %ld bytes; %ld non-finite output samples; energy after the first NaN %.3g\n",
                     blocks, nanBlocks, allocs, worstAllocBlock, freed, locks, heapGrowth, nonFinite, afterNaN);
        // controls: each counter really sees its kind of call on a tracked thread
        {
#if defined(PRV_COUNT_LOCKS)
            std::mutex m; const long l0 = mutexLocks.load(), c0 = cAllocs.load();
            tracking = true; { std::lock_guard<std::mutex> g (m); } void* volatile p = std::malloc (8); tracking = false; std::free (p);
            std::printf ("     control: a planted mutex counted %ld, a planted malloc counted %ld\n", mutexLocks.load() - l0, cAllocs.load() - c0);
            CHECK (mutexLocks.load() - l0 == 1 && cAllocs.load() - c0 == 1);
#endif
        }
        CHECK (allocs == 0);
        CHECK (freed == 0);
#if defined(PRV_COUNT_LOCKS)
        CHECK (locks == 0);
        CHECK (cAllocated == 0 && cFreed == 0);
#else
        CHECK (heapGrowth == 0);   // (process-wide: only where the audio thread's own allocator calls can't be counted)
#endif
        CHECK (nonFinite == 0);
        CHECK (nanBlocks > 0 && afterNaN > 1.0);   // (still making sound after the poisoned blocks)
        proc->withLock ([&] { proc->player.stop(); });
    }
    // (NEW-010)
    std::printf ("== RT-003: a note-off placed past the end of an oversized block still ends the note\n");
    {
        // (the RT sweep's song is loaded: instrument 1 is SUB, which sounds for as long as the key is held and stops
        // when it is let go; the mixer's sends still carry some reverb, so a released note is compared with a held one)
        proc->withLock ([&] { proc->player.stop(); proc->player.jamAllOff(); });
        proc->jamInstrument = 0;
        auto tailEnergy = [&] (int offAt)   // (offAt < 0: no note-off at all - the stuck note)
        {
            juce::AudioBuffer<float> big (2, 2048); big.clear();
            juce::MidiBuffer m;
            m.addEvent (juce::MidiMessage::noteOn (1, 48, (juce::uint8) 100), 0);
            if (offAt >= 0) m.addEvent (juce::MidiMessage::noteOff (1, 48), offAt);
            proc->processBlock (big, m);
            double e = 0;
            juce::AudioBuffer<float> b (2, 256); juce::MidiBuffer none;
            for (int k = 0; k < 60; ++k)
            {
                b.clear(); proc->processBlock (b, none);
                if (k >= 40) for (int i = 0; i < 256; ++i) e += (double) b.getSample (0, i) * b.getSample (0, i);
            }
            proc->withLock ([&] { proc->player.jamAllOff(); });
            for (int k = 0; k < 400; ++k) { b.clear(); proc->processBlock (b, none); }   // (2 s: the reverb dies away)
            return e;
        };
        const double held = tailEnergy (-1), inside = tailEnergy (2047), past = tailEnergy (2048), farPast = tailEnergy (5000);
        std::printf ("     energy 0.21-0.32 s after the block: held %.3g; note-off at 2047 %.3g, at 2048 %.3g, at 5000 %.3g\n",
                     held, inside, past, farPast);
        CHECK (held > 1.0);
        CHECK (inside < 0.3 * held);   // (released: only SUB's release and the reverb are left)
        CHECK (std::abs (past - inside) < 0.05 * inside && std::abs (farPast - inside) < 0.05 * inside);   // (as if in the block)
    }
    std::printf ("== BETA-COEXIST: a labelled build's autosaves live in their own folder (Beta 1 / Beta 2 side by side)\n");
    {
        const auto base = prv::Autosave::folderFor ({});
        const auto b2 = prv::Autosave::folderFor ("beta.2");
        CHECK (b2.isAChildOf (base) && b2.getFileName() == "beta.2" && b2 != base);
        CHECK (prv::Autosave::folderFor ("beta.3") != b2);
        CHECK (prv::Autosave::folder() == prv::Autosave::folderFor (prv::buildLabel()));
        // two autosaves, one per build: neither build's writes touch the other's
        const auto root = juce::File::createTempFile ("coexist"); root.createDirectory();
        const auto d1 = root.getChildFile ("Autosave"), d2 = d1.getChildFile ("beta.2");
        prv::Song one, two; one.name = "BETA ONE SONG"; two.name = "BETA TWO SONG";
        CHECK (prv::writeAutosave (one, "one.prv", d1) && prv::writeAutosave (two, "two.prv", d2) && prv::writeAutosave (two, "two.prv", d2));
        const auto c1 = prv::recoveryCandidates (d1, {});
        bool oneKept = false; for (auto& c : c1) { prv::Song s; juce::String e; juce::StringArray n; oneKept |= prv::loadSongFile (c.file, s, e, n) && s.name == "BETA ONE SONG"; }
        CHECK (oneKept);
        root.deleteRecursively();
    }

    std::printf ("== NEW-011 / -013: autosave retries on a bounded schedule, says when it fails and recovers, waits for the\n"
                 "   recovery question - and the audio thread, playing throughout, never allocates, frees or locks\n");
    {
        auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("prv-autosave-retry");
        dir.deleteRecursively(); dir.createDirectory();
        // a session that "crashed": its flag and an autosave written by an earlier session
        prv::Song old; old.name = "EARLIER";
        CHECK (prv::writeAutosave (old, "/songs/earlier.prv", dir, "2026-11-29T09:00:00", nullptr));
        dir.getChildFile ("running.flag").replaceWithText ("2026-11-30T20:00:00");

        // the audio, on its own thread, the whole time (tracked: allocations, frees, C allocator, mutexes)
        std::atomic<bool> stop { false };
        std::atomic<long> audioBlocks { 0 }, audioAllocs { 0 }, audioFrees { 0 }, audioC { 0 }, audioLocks { 0 };
        proc->withLock ([&] { proc->player.playSong(); });
        std::thread audio ([&]
        {
            juce::AudioBuffer<float> b (2, 256); juce::MidiBuffer m;
            while (! stop.load())
            {
                const long a0 = allocations.load(), f0 = frees.load();
#if defined(PRV_COUNT_LOCKS)
                const long c0 = cAllocs.load() + cFrees.load(), l0 = mutexLocks.load();
#endif
                b.clear();
                tracking = true; proc->processBlock (b, m); tracking = false;
                audioAllocs += allocations.load() - a0; audioFrees += frees.load() - f0;
#if defined(PRV_COUNT_LOCKS)
                audioC += cAllocs.load() + cFrees.load() - c0; audioLocks += mutexLocks.load() - l0;
#endif
                ++audioBlocks;
                std::this_thread::sleep_for (std::chrono::milliseconds (2));
            }
        });

        prv::Autosave as (*proc, dir);
        double t = 1000.0;
        as.clockMs = [&] { return t; };
        const bool crashed = as.startSession();
        const auto offered = as.candidates();
        std::printf ("     crash found %d; offered: \"%s\"\n", (int) crashed, offered.empty() ? "" : prv::recoveryLabel (offered[0]).toRawUTF8());
        CHECK (crashed && offered.size() == 1 && offered[0].earlierSession);
        CHECK (dir.getChildFile ("running.flag").loadFileAsString().trim() == as.sessionStamp());

        // while the question is open, nothing is written over what it offers
        as.hold = true;
        proc->history.markChanged();
        t += 200000.0;
        CHECK (! as.tick());
        as.hold = false;

        // every write fails (the temporary file refused): retried after 10, 30, 60 s, then each interval (120 s)
        prv::autosaveFaultHook() = [] (prv::AutosaveStep s) { return s == prv::AutosaveStep::WriteTemp; };
        juce::StringArray said;
        std::vector<double> gaps;
        double lastWrite = t;
        CHECK (as.tick());   // (first write: the interval had passed)
        for (int k = 0; k < 6; ++k)
        {
            as.waitForIt();
            if (auto m = as.takeStatus(); m.isNotEmpty()) said.add (m);
            const double next = as.nextRetryMs();
            gaps.push_back ((next - lastWrite) / 1000.0);
            t = next - 1.0; CHECK (! as.tick());   // (not before its time)
            t = next; CHECK (as.tick());           // (then it goes)
            lastWrite = t;
        }
        as.waitForIt();
        std::printf ("     retry gaps (s):"); for (double g : gaps) std::printf (" %.0f", g); std::printf ("; failures in a row %d\n", as.failuresInARow());
        CHECK (gaps.size() == 6 && gaps[0] == 10 && gaps[1] == 30 && gaps[2] == 60 && gaps[3] == 120 && gaps[4] == 120 && gaps[5] == 120);
        // the good autosave from before is untouched by all of it
        CHECK (prv::recoveryCandidates (dir, "x").size() == 1);
        // the disk works again
        prv::autosaveFaultHook() = nullptr;
        t = as.nextRetryMs(); CHECK (as.tick()); as.waitForIt();
        if (auto m = as.takeStatus(); m.isNotEmpty()) said.add (m);
        for (const auto& m : said) std::printf ("     status line: %s\n", m.toRawUTF8());
        CHECK (said.size() >= 2 && said[0].startsWith ("AUTOSAVE FAILED: COULDN'T WRITE THE FILE") && said[said.size() - 1] == "AUTOSAVE WORKING AGAIN");
        CHECK (as.failuresInARow() == 0 && as.changesSafe() && as.savesFailed() == 7 && as.savesMade() == 1);
        const auto after = prv::recoveryCandidates (dir, as.sessionStamp());
        CHECK (after.size() == 2 && ! after[0].earlierSession && after[1].from == "/songs/earlier.prv");   // (the new one, and the earlier one as the spare)
        as.endSession();
        CHECK (! dir.getChildFile ("running.flag").exists());

        stop = true; audio.join();
        proc->withLock ([&] { proc->player.stop(); });
        std::printf ("     the audio thread meanwhile: %ld blocks, %ld allocations, %ld frees, %ld C allocator calls, %ld mutex locks\n",
                     audioBlocks.load(), audioAllocs.load(), audioFrees.load(), audioC.load(), audioLocks.load());
        CHECK (audioBlocks.load() > 0 && audioAllocs.load() == 0 && audioFrees.load() == 0 && audioC.load() == 0 && audioLocks.load() == 0);
        dir.deleteRecursively();
    }

    proc->releaseResources();
    std::printf (failures == 0 ? "\nALL PASSED\n" : "\n%d FAILED\n", failures);
    return failures == 0 ? 0 : 1;
}
