// Paula's Revenge - the audio processor's real-time contract (engineering audit PR-AUD-002, PR-AUD-016)
//
// Runs the real PaulaProcessor (no window): an oversized host block, and saving the state while the audio lock is held.
// Exit status 1 on any failure.
#include <JuceHeader.h>
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"
#include "../Source/PluginHost.h"
#include "../Source/RadioHost.h"
#include "../Source/SongFile.h"
#include "../Source/Autosave.h"
#include "../Source/Diagnostics.h"
#include "../Source/engine/BuiltinSynths.h"
#include "../Source/engine/StretchSync.h"
#include "ChoppageProcessor.h"
#include "../Source/engine/FxLibrary.h"
#include "../Source/engine/FactoryTables.h"
#include <cstdlib>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <thread>
#include <mutex>
#include <algorithm>
#include <functional>
#include <limits>
#include <cmath>
#include <cstring>
#include <string>
#if defined(__GLIBC__)
 #include <malloc.h>   // (mallinfo2: catches malloc-based allocations too - juce::HeapBlock - which an operator new hook misses)
#endif

// (Checkpoint 10 independent review) a sanitizer build (ASan / TSan) keeps the sanitizer's own malloc, free and pthread
// interceptors: the interposers below are left out, so the lock and C-allocation counts are not taken (as on macOS and Windows)
// and a TSan build keeps TSan's own operator new / delete too, so it counts no allocations (its runs check races, not counts)
#if defined(__SANITIZE_ADDRESS__) || defined(__SANITIZE_THREAD__)
 #define PRV_SANITIZED 1
#elif defined(__has_feature)
 #if __has_feature(address_sanitizer) || __has_feature(thread_sanitizer)
  #define PRV_SANITIZED 1
 #endif
#endif
#if defined(__SANITIZE_THREAD__)
 #define PRV_TSAN 1
#elif defined(__has_feature)
 #if __has_feature(thread_sanitizer)
  #define PRV_TSAN 1
 #endif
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
static std::atomic<long> frees { 0 };
#if ! defined(PRV_TSAN)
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
void operator delete (void* p) noexcept { if (tracking && p != nullptr) frees.fetch_add (1); std::free (p); }
void operator delete[] (void* p) noexcept { operator delete (p); }
void operator delete (void* p, std::size_t) noexcept { operator delete (p); }
void operator delete[] (void* p, std::size_t) noexcept { operator delete (p); }
#endif

// (RT sweep) blocking locks taken on a tracked thread: pthread mutexes and read/write locks (std::mutex, juce::CriticalSection,
// std::shared_mutex all end up here). The executable's definitions interpose libc's; the real ones come from RTLD_NEXT.
// juce::SpinLock (the documented audio lock, PR-AUD-001) is an atomic and is not counted here.
#if defined(__GLIBC__)
 #include <dlfcn.h>
 #include <pthread.h>
static std::atomic<long> mutexLocks { 0 };
using MutexFn = int (*) (pthread_mutex_t*);
using RwFn = int (*) (pthread_rwlock_t*);
#if ! defined(PRV_SANITIZED)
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
#endif
// and the C allocator itself on a tracked thread (juce::HeapBlock, strdup, C libraries): mallinfo2 is process-wide, so a
// worker thread's allocation would show there too; these count the tracked thread's own
static std::atomic<long> cAllocs { 0 }, cFrees { 0 };
extern "C" void* __libc_malloc (size_t);
extern "C" void* __libc_calloc (size_t, size_t);
extern "C" void* __libc_realloc (void*, size_t);
extern "C" void  __libc_free (void*);
// (Beta 3.1: the intermittent "heap grew 128 bytes" in the PR-AUD-009 check. The check is unchanged. While its window is
// open, EVERY allocation in the process is noted - size, whether it was on the audited thread, and where from - so that
// the next time the heap grows the output says who did it.)
static std::atomic<bool> heapWindow { false };
struct WindowAlloc { size_t size; bool audited; int depth; void* frames[14]; };
static WindowAlloc windowAllocs[24]; static std::atomic<int> windowAllocCount { 0 }, windowFreesElsewhere { 0 };
// (PW.6 corrections, R04) what the other threads asked for while the window was open: the most the heap can have grown by because of them
static std::atomic<long> windowElsewhere { 0 }, windowElsewhereBytes { 0 };
static thread_local bool noting = false;
[[maybe_unused]] static void noteWindowAlloc (size_t n)
{
    static thread_local bool met = false;   // (a thread's first call also makes glibc's cache for it: 640 bytes and a header)
    const bool first = ! met; met = true;
    if (! heapWindow.load (std::memory_order_relaxed) || noting) return;
    noting = true;
    if (! tracking) { windowElsewhere.fetch_add (1); windowElsewhereBytes.fetch_add ((long) ((n + 8 + 15) / 16 * 16 + 32) + (first ? 656 : 0)); }   // (glibc's own rounding, and a chunk's remainder)
    if (const int k = windowAllocCount.fetch_add (1); k < 24)
    {
        windowAllocs[k].size = n; windowAllocs[k].audited = tracking;
#if defined(__GLIBC__)
        windowAllocs[k].depth = backtrace (windowAllocs[k].frames, 14);
#endif
    }
    noting = false;
}
#if ! defined(PRV_SANITIZED)
extern "C" void* malloc (size_t n)            { if (tracking) cAllocs.fetch_add (1); noteWindowAlloc (n); return __libc_malloc (n); }
extern "C" void* calloc (size_t n, size_t m)  { if (tracking) cAllocs.fetch_add (1); noteWindowAlloc (n * m); return __libc_calloc (n, m); }
extern "C" void* realloc (void* p, size_t n)  { if (tracking) cAllocs.fetch_add (1); noteWindowAlloc (n); return __libc_realloc (p, n); }
extern "C" void* __libc_memalign (size_t, size_t);
extern "C" void* memalign (size_t a, size_t n)      { if (tracking) cAllocs.fetch_add (1); noteWindowAlloc (n + a); return __libc_memalign (a, n); }
extern "C" void* aligned_alloc (size_t a, size_t n) { if (tracking) cAllocs.fetch_add (1); noteWindowAlloc (n + a); return __libc_memalign (a, n); }
extern "C" int   posix_memalign (void** out, size_t a, size_t n) { if (tracking) cAllocs.fetch_add (1); noteWindowAlloc (n + a); *out = __libc_memalign (a, n); return *out != nullptr ? 0 : 12; }
extern "C" void  free (void* p)               { if (tracking && p != nullptr) cFrees.fetch_add (1); if (p != nullptr && ! tracking && heapWindow.load (std::memory_order_relaxed)) windowFreesElsewhere.fetch_add (1); __libc_free (p); }
 #define PRV_COUNT_LOCKS 1
#endif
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

// ---- (Private Beta 2, reliability) stand-in plug-ins made through a plug-in FORMAT, so the real PluginHost paths
// (findDescription, createPluginInstance, wrap / createSynth with the stored settings) load them like a VST3 / AU
// an insert that delays its input by its latency (which can change while it runs, as a lookahead plug-in's does)
struct MockLateFx : MockBase
{
    MockLateFx() : MockBase (BusesProperties().withInput ("In", juce::AudioChannelSet::stereo(), true).withOutput ("Out", juce::AudioChannelSet::stereo(), true))
    { setLatencySamples (100); }
    const juce::String getName() const override { return "MOCKLATEFX"; }
    bool isBusesLayoutSupported (const BusesLayout& l) const override { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }
    static constexpr int kRing = 1 << 16;
    std::vector<float> ring[2] { std::vector<float> (kRing, 0.0f), std::vector<float> (kRing, 0.0f) };
    int w = 0;
    void processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer&) override
    {
        const int lat = std::clamp (getLatencySamples(), 0, kRing - 1);
        for (int i = 0; i < b.getNumSamples(); ++i)
        {
            for (int c = 0; c < 2; ++c) { ring[c][(size_t) w] = b.getSample (c, i); b.setSample (c, i, ring[c][(size_t) ((w - lat + kRing) % kRing)]); }
            w = (w + 1) % kRing;
        }
    }
};
// an instrument whose sound is late by its latency: 0.1 from (note-on + latency) on
struct MockLateSyn : MockBase
{
    MockLateSyn() : MockBase (BusesProperties().withOutput ("Out", juce::AudioChannelSet::stereo(), true)) { setLatencySamples (64); }
    const juce::String getName() const override { return "MOCKLATESYN"; }
    bool isBusesLayoutSupported (const BusesLayout& l) const override { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }
    long t = 0, startAt = -1;
    void processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer& m) override
    {
        for (const auto meta : m) if (meta.getMessage().isNoteOn() && startAt < 0) startAt = t + meta.samplePosition + getLatencySamples();
        for (int i = 0; i < b.getNumSamples(); ++i) { const float v = startAt >= 0 && t + i >= startAt ? 0.1f : 0.0f; b.setSample (0, i, v); b.setSample (1, i, v); }
        t += b.getNumSamples();
    }
};
// an instrument with settings of its own (one value), as a VST3 / AU keeps them: what UNDO has to bring back
struct MockStateSyn : MockBase
{
    MockStateSyn() : MockBase (BusesProperties().withOutput ("Out", juce::AudioChannelSet::stereo(), true)) {}
    const juce::String getName() const override { return "MOCKSTATESYN"; }
    bool isBusesLayoutSupported (const BusesLayout& l) const override { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }
    float value = 0.25f;
    void processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer&) override { b.clear(); }
    void getStateInformation (juce::MemoryBlock& mb) override { mb.reset(); mb.append ("MOCK", 4); mb.append (&value, sizeof (value)); }
    void setStateInformation (const void* d, int n) override
    {
        if (n == 4 + (int) sizeof (float) && std::memcmp (d, "MOCK", 4) == 0) std::memcpy (&value, (const char*) d + 4, sizeof (float));
    }
};
struct MockFormat : juce::AudioPluginFormat
{
    juce::String getName() const override { return "PRVMOCK"; }
    void findAllTypesForFile (juce::OwnedArray<juce::PluginDescription>&, const juce::String&) override {}
    bool fileMightContainThisPluginType (const juce::String& f) override { return f.startsWith ("MOCK"); }
    juce::String getNameOfPluginFromIdentifier (const juce::String& f) override { return f; }
    bool pluginNeedsRescanning (const juce::PluginDescription&) override { return false; }
    bool doesPluginStillExist (const juce::PluginDescription&) override { return true; }
    bool canScanForPlugins() const override { return false; }
    bool isTrivialToScan() const override { return true; }
    juce::StringArray searchPathsForPlugins (const juce::FileSearchPath&, bool, bool) override { return {}; }
    juce::FileSearchPath getDefaultLocationsToSearch() override { return {}; }
    bool requiresUnblockedMessageThreadDuringCreation (const juce::PluginDescription&) const override { return false; }
    void createPluginInstance (const juce::PluginDescription& d, double, int, PluginCreationCallback cb) override
    {
        std::unique_ptr<juce::AudioPluginInstance> p;
        if (d.name == "MOCKLATEFX") p = std::make_unique<MockLateFx>();
        else if (d.name == "MOCKLATESYN") p = std::make_unique<MockLateSyn>();
        else if (d.name == "MOCKSTATESYN") p = std::make_unique<MockStateSyn>();
        const juce::String err = p == nullptr ? "NO SUCH MOCK" : "";
        cb (std::move (p), err);
    }
};
static juce::PluginDescription mockDesc (const char* name, bool instrument)
{
    juce::PluginDescription d;
    d.name = d.descriptiveName = name; d.pluginFormatName = "PRVMOCK"; d.fileOrIdentifier = name; d.manufacturerName = "TEST"; d.version = "1";
    d.uniqueId = d.deprecatedUid = juce::String (name).hashCode();
    d.isInstrument = instrument; d.numInputChannels = instrument ? 0 : 2; d.numOutputChannels = 2;
    return d;
}
static void addMocks (prv::PluginHost& host)
{
    host.showWindows = false;
    host.formats.addFormat (new MockFormat());   // (the manager owns it)
    for (auto [n, ins] : { std::pair<const char*, bool> { "MOCKLATEFX", false }, { "MOCKLATESYN", true }, { "MOCKSTATESYN", true } })
        host.known.addType (mockDesc (n, ins));
}

// (NEW-022, a confirmed defect in History.cpp / the UI's instrument pages - not this workstream's files to correct)
// `prv_processor_test defect-new-022`: an instrument step recorded without capturing the plug-in's own settings first
// (BACK TO A SAMPLE, CLEAR INSTRUMENT, LOAD INSTRUMENT do this) brings the plug-in back on UNDO with the settings it had at
// the last capture (save, autosave, render), not those it had when the step was made. Exit 1 while the defect is there.
static int defectNew022()
{
    juce::ScopedJuceInitialiser_GUI init;
    auto proc = std::make_unique<PaulaProcessor>();
    proc->prepareToPlay (48000, 256);
    addMocks (proc->pluginHost);
    const std::string key = prv::PluginHost::keyFor (mockDesc ("MOCKSTATESYN", true));
    const int i = 5;
    auto mockAt = [&] { auto* s = proc->synthAt (i); return s != nullptr ? dynamic_cast<MockStateSyn*> (&s->instance()) : nullptr; };
    int bad = 0;
    for (const char* what : { "BACK TO A SAMPLE", "CLEAR INSTRUMENT" })
    {
        proc->withLock ([&] { auto& in = proc->song.instruments[(size_t) i]; in = prv::Instrument {}; in.plugin = true; in.pluginKey = key; in.pluginName = "MOCKSTATESYN"; });
        proc->updateMixerEffects();
        if (mockAt() == nullptr) { std::printf ("FAIL the mock didn't load\n"); return 2; }
        mockAt()->value = 0.8f;
        proc->capturePluginStates();   // (the last save / autosave: 0.8 is in the song)
        mockAt()->value = 0.6f;        // (then a tweak in the plug-in's own window)
        // exactly what SynthPage's BACK TO A SAMPLE / InstrumentPanel::clearInstrument do
        proc->history.instrument (i, what);
        proc->withLock ([&] { auto& in = proc->song.instruments[(size_t) i];
                              if (std::string (what) == "CLEAR INSTRUMENT") in = prv::Instrument {};
                              else { in.plugin = false; in.pluginKey.clear(); in.pluginName.clear(); in.pluginState.clear(); } });
        proc->updateMixerEffects();
        proc->history.undo();
        const float got = mockAt() != nullptr ? mockAt()->value : -1.0f;
        std::printf ("%s, then UNDO: the plug-in is back with %.2f (it had 0.60 when the step was made; 0.80 was the last capture)\n", what, got);
        bad += got != 0.6f ? 1 : 0;
        proc->history.clear();
    }
    std::printf (bad == 0 ? "NEW-022: not reproduced (corrected)\n" : "NEW-022: REPRODUCED in %d of 2 paths\n", bad);
    return bad == 0 ? 0 : 1;
}

// (PR-AUD-001, Private Beta 2) `prv_processor_test lockprofile [ROUNDS]`: how long the message thread holds the audio lock
// in the sections a static scan (tools/lock_audit.py) ranks highest, measured here (not real time; not part of ctest). Two
// numbers each: the hold itself (timed inside the lock) and the longest wait it caused an audio thread spinning on 128-sample
// blocks (DIAGNOSTICS' own lock-wait measurement in processBlock). Sections in UI files this program can't call are
// reproduced statement for statement (the file and line are named), next to the narrowed form proposed for them.
// Nothing here changes the app; these are figures for a ranked list, on whatever machine runs it.
static int lockProfile (int rounds)
{
    juce::ScopedJuceInitialiser_GUI init;
    auto proc = std::make_unique<PaulaProcessor>();
    proc->prepareToPlay (48000, 128);
    using C = std::chrono::steady_clock;
    auto ms = [] (C::time_point a, C::time_point b) { return std::chrono::duration<double, std::milli> (b - a).count(); };
    // a big song, as a sample-heavy project is: 16 instruments of 30 s stereo at 48 kHz (~184 MB of sample data), 64 blocks,
    // a built-in effect on every track insert
    auto big = []
    {
        prv::Song s; s.numTracks = 16;
        for (int i = 0; i < 16; ++i)
        {
            auto& in = s.instruments[(size_t) i]; in.name = "BIG"; in.volume = 64;
            in.data.assign (48000 * 30, (int16_t) (100 + i)); in.dataR.assign (48000 * 30, (int16_t) (-100 - i));
        }
        s.blocks.assign (64, prv::Block {});
        for (int b = 0; b < 64; ++b) for (int l = 0; l < 64; l += 4) s.blocks[(size_t) b].at (l, l % 16) = prv::Cell { 37, (uint8_t) (1 + l % 16), 0, 0 };
        s.sequence.clear(); for (int b = 0; b < 64; ++b) s.sequence.push_back (b);
        int fx = 1;
        for (int t = 0; t < 16; ++t)
        {
            auto type = (prv::FxType) fx;
            while (! prv::isBuiltinFx (type)) type = (prv::FxType) (++fx < (int) prv::FxType::Count ? fx : (fx = 1));
            s.mixer.ch[t].inserts[0].type = type;
            fx = fx + 1 < (int) prv::FxType::Count ? fx + 1 : 1;
        }
        return s;
    };
    proc->replaceSong (big());
    proc->updateMixerEffects();
    proc->withLock ([&] { proc->player.playSong(); });

    // the audio thread, as a sound card's: 128-sample blocks, back to back
    std::atomic<bool> stop { false };
    std::thread audio ([&]
    {
        juce::AudioBuffer<float> b (2, 128); juce::MidiBuffer m;
        while (! stop.load()) { b.clear(); proc->processBlock (b, m); std::this_thread::sleep_for (std::chrono::microseconds (200)); }
    });
    std::this_thread::sleep_for (std::chrono::milliseconds (100));

    struct Row { std::string what, where; std::vector<double> hold, wait; };
    std::vector<Row> rowsOut;
    auto measure = [&] (const std::string& what, const std::string& where, std::function<double()> once, std::function<void()> setup = {})
    {
        Row r { what, where, {}, {} };
        for (int k = 0; k < rounds; ++k)
        {
            if (setup) setup();
            std::this_thread::sleep_for (std::chrono::milliseconds (20));
            prv::Diagnostics::get().resetCounts();
            const double h = once();
            std::this_thread::sleep_for (std::chrono::milliseconds (20));
            r.hold.push_back (h); r.wait.push_back (prv::Diagnostics::get().counts().maxLockMs);
        }
        rowsOut.push_back (r);
        std::printf ("  measured: %s\n", what.c_str());
    };
    auto held = [&] (std::function<void()> fn) { double h = 0; proc->withLock ([&] { const auto a = C::now(); fn(); h = ms (a, C::now()); }); return h; };

    // 1. RENDER WAV / BOUNCE / RESAMPLE: the copy of the song. (Checkpoint 8: the app has copied it OUTSIDE the lock since
    // Beta 2 - PluginEditor.cpp, the three "PR-AUD-001 rank 1" lines; the first row is the old way, kept as the control)
    {
        prv::PaulaOptions opts;
        measure ("CONTROL (Beta 1, not the app): song copied inside the lock", "",
                 [&] { prv::Song copy; const double h = held ([&] { copy = proc->song; opts = proc->player.options; }); return h; });
        measure ("  RENDER WAV / BOUNCE / RESAMPLE as the app does it: song copied outside, options inside", "PluginEditor.cpp (rank 1)",
                 [&] { prv::Song copy = proc->song; return held ([&] { opts = proc->player.options; }); });
    }
    // 2. an instrument replaced by a fresh one (choose a plug-in instrument, CHOPPAGE, MIDI out): its sample freed inside
    {
        const int i = 3;
        auto refill = [&] { proc->withLock ([&] { auto& in = proc->song.instruments[(size_t) i]; if (in.data.size() < 48000 * 30) { std::vector<int16_t> d (48000 * 30, 7), r (48000 * 30, -7); std::swap (in.data, d); std::swap (in.dataR, r); } }); };
        measure ("instrument replaced in place (in = Instrument {}): the old sample freed inside", "SynthPage.cpp:208, PluginEditor.cpp:1601, MidiOutPage.cpp:165",
                 [&] { return held ([&] { auto& in = proc->song.instruments[(size_t) i]; const auto v = in.volume; in = prv::Instrument {}; in.volume = v; }); }, refill);
        measure ("  proposed: the fresh instrument built outside, swapped in, the old one freed after", "",
                 [&] { prv::Instrument fresh; fresh.volume = 64; const double h = held ([&] { std::swap (proc->song.instruments[(size_t) i], fresh); }); return h; }, refill);
    }
    // 3. GET SAMPLE FROM THE S1000: the received sample copied inside the lock (and the old one freed there)
    {
        const int i = 4;
        std::vector<int16_t> got (2000000, 1234);   // (an S1000's 2 M frames)
        measure ("Akai receive: in.data = received (copy, old freed) inside", "AkaiPanel.cpp:235",
                 [&] { return held ([&] { auto& in = proc->song.instruments[(size_t) i]; in.data = got; in.dataR.clear(); }); },
                 [&] { proc->withLock ([&] { std::vector<int16_t> d (48000 * 30, 3); std::swap (proc->song.instruments[(size_t) i].data, d); }); });
        measure ("  proposed: copied outside, swapped in, the old freed after", "",
                 [&] { auto d = got; std::vector<int16_t> r; const double h = held ([&] { auto& in = proc->song.instruments[(size_t) i]; std::swap (in.data, d); std::swap (in.dataR, r); }); return h; },
                 [&] { proc->withLock ([&] { std::vector<int16_t> d (48000 * 30, 3); std::swap (proc->song.instruments[(size_t) i].data, d); }); });
    }
    // 4. STRETCH off / edited: the stretched sample (or the source) freed inside the lock
    {
        const int i = 5;
        auto stretched = [&] { proc->withLock ([&] { auto& in = proc->song.instruments[(size_t) i]; std::vector<int16_t> a (48000 * 20, 9), b (48000 * 20, 9); std::swap (in.stretchSrc.data, a); std::swap (in.stretchSrc.dataR, b); }); };
        measure ("STRETCH off: stretch::restore (the stretched data freed by the move) inside", "PluginProcessor.cpp:231 (refreshStretches)",
                 [&] { return held ([&] { prv::stretch::restore (proc->song.instruments[(size_t) i]); }); }, stretched);
        measure ("STRETCH kept as the sample: stretch::bake (the source freed) inside", "PluginProcessor.cpp:238 (refreshStretches)",
                 [&] { return held ([&] { prv::stretch::bake (proc->song.instruments[(size_t) i]); }); }, stretched);
        measure ("  proposed: the parts to free swapped out inside, freed after", "",
                 [&] { prv::Instrument::StretchSource gone; const double h = held ([&] { std::swap (proc->song.instruments[(size_t) i].stretchSrc, gone); }); return h; }, stretched);
    }
    // 5. the app's own functions, as they are (their whole locked sections)
    {
        measure ("replaceSong (open a song): its locked section (swap, mixer reset, effects in)", "PluginProcessor.cpp:277",
                 [&] { auto s = std::make_unique<prv::Song> (big()); const auto a = C::now(); proc->replaceSong (std::move (*s)); const double t = ms (a, C::now()); s.reset();
                       proc->withLock ([&] { proc->player.playSong(); }); return -t; });   // (negative: the whole call, not the hold)
        measure ("undo of an instrument step (the 30 s sample swapped back)", "History.cpp:168",
                 [&] { const auto a = C::now(); proc->history.undo(); return -ms (a, C::now()); },
                 [&] { proc->history.instrument (6, "X"); proc->withLock ([&] { proc->song.instruments[6].volume = 10; }); });
        measure ("undo of a mixer step (the whole mixer swapped)", "History.cpp:179",
                 [&] { const auto a = C::now(); proc->history.undo(); return -ms (a, C::now()); },
                 [&] { proc->history.mixer ("X"); proc->withLock ([&] { proc->song.mixer.ch[0].volumeDb = -3.0f; }); });
        measure ("updateMixerEffects after every track insert changed type", "PluginProcessor.cpp:213",
                 [&] { const auto a = C::now(); proc->updateMixerEffects(); return -ms (a, C::now()); },
                 [&] { proc->withLock ([&] { for (int t = 0; t < 16; ++t) { auto& sl = proc->song.mixer.ch[t].inserts[1]; sl.type = sl.type == prv::FxType::None ? prv::FxType::Morph : prv::FxType::None; } }); });
        measure ("a pattern cell typed (the baseline: what most edits are)", "PatternEditor.cpp (cell entry)",
                 [&] { return held ([&] { proc->song.blocks[3].at (5, 2) = prv::Cell { 40, 2, 0, 0 }; }); });
    }
    stop = true; audio.join();
    proc->withLock ([&] { proc->player.stop(); });

    auto stat = [] (std::vector<double> v, double q) { for (auto& x : v) x = std::abs (x); std::sort (v.begin(), v.end()); return v[(size_t) std::min ((double) v.size() - 1, q * (double) v.size())]; };
    std::printf ("\n%d rounds each; ms. 'hold' = inside the lock (* = the whole call, the hold not separable here); 'audio wait' = the longest\n"
                 "wait of the audio thread for the lock in that round (DIAGNOSTICS, measured in processBlock)\n\n", rounds);
    std::printf ("%-92s %9s %9s %11s %11s  %s\n", "section", "hold p50", "hold max", "wait p50", "wait max", "where");
    for (const auto& r : rowsOut)
    {
        const bool whole = ! r.hold.empty() && r.hold[0] < 0;
        std::printf ("%-92s %8.3f%s %8.3f%s %11.3f %11.3f  %s\n", r.what.c_str(), stat (r.hold, 0.5), whole ? "*" : " ", stat (r.hold, 1.0), whole ? "*" : " ",
                     stat (r.wait, 0.5), stat (r.wait, 1.0), r.where.c_str());
    }
    std::printf ("\nDIAGNOSTICS' long holders over the whole run (withLock > %.1f ms, file:line, longest):\n", prv::Diagnostics::kHoldReportMs);
    for (const auto& h : prv::Diagnostics::get().holders())
        std::printf ("  %s:%d  %lldx  %.2f ms\n", juce::File (h.file).getFileName().toRawUTF8(), h.line, (long long) h.count, h.maxMs);
    return 0;
}

static int failures = 0;
#define CHECK(cond) do { if (! (cond)) { std::printf ("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond); ++failures; } else std::printf ("ok   %s\n", #cond); } while (0)

// (PR-AUD-018 investigation, Beta 2 review item 6 - not in ctest, the threshold in the ctest check is unchanged)
// `prv_processor_test aud018-study [rounds] [hogs]`: the PR-AUD-018 scenario repeated, with `hogs` busy threads competing for
// the CPUs, and beside it a control with NO lock holder at all (the audio thread alone). The audio thread's recorded "wait" is
// the time from asking for the lock to having it; when that exceeds the whole time anything held the lock (the replaceSong call
// is the only holder, and its total time bounds its hold), the excess is time the audio thread was not running.
static int aud018Study (int rounds, int hogs)
{
    std::setvbuf (stdout, nullptr, _IONBF, 0);
    juce::ScopedJuceInitialiser_GUI init;
    auto proc = std::make_unique<PaulaProcessor>();
    proc->prepareToPlay (48000, 256);
    std::atomic<bool> hogStop { false };
    std::vector<std::thread> hogThreads;
    for (int h = 0; h < hogs; ++h) hogThreads.emplace_back ([&] { volatile double x = 1; while (! hogStop.load (std::memory_order_relaxed)) x = x * 1.0000001 + 1e-9; });
    // (NEW-026, checkpoint 6) paced = true: the audio thread runs like a real device - one 128-sample block, then idle until
    // the next period (2.67 ms at 48 kHz) - instead of block after block with no pause. The achieved periods are recorded,
    // because a system timer can sleep longer than asked (Windows' default granularity is about 15.6 ms).
    double pacedPeriodSumMs = 0; long pacedPeriods = 0; double pacedPeriodWorstMs = 0;
    auto window = [&] (std::function<void()> action, double& actionMs, bool paced = false)
    {
        std::atomic<bool> stop { false };
        std::thread audio ([&]
        {
            juce::AudioBuffer<float> buf (2, 128); juce::MidiBuffer midi;
            using Clock = std::chrono::steady_clock;
            const auto period = std::chrono::duration_cast<Clock::duration> (std::chrono::duration<double> (128.0 / 48000.0));
            auto next = Clock::now(), last = next;
            while (! stop.load())
            {
                buf.clear(); proc->processBlock (buf, midi);
                if (! paced) continue;
                next += period;
                // (checkpoint 8; DSP-Lab handover R16 s3.5) a timer sleep can overshoot by milliseconds - macOS runners slept
                // 18-19 ms for a 2.67 ms period, so Test Build 2's paced rows were not paced - so the period is held by
                // yielding until it is due (the achieved period is still recorded, and the rows are marked if it misses)
                while (Clock::now() < next) std::this_thread::yield();
                const auto now = Clock::now();
                const double p = std::chrono::duration<double, std::milli> (now - last).count();
                last = now; pacedPeriodSumMs += p; ++pacedPeriods; pacedPeriodWorstMs = std::max (pacedPeriodWorstMs, p);
                if (now > next + 4 * period) next = now;   // (fell behind: carry on from now, as a device would after an underrun)
            }
        });
        std::this_thread::sleep_for (std::chrono::milliseconds (20));
        prv::Diagnostics::get().resetCounts();
        const auto t0 = std::chrono::steady_clock::now();
        action();
        actionMs = std::chrono::duration<double, std::milli> (std::chrono::steady_clock::now() - t0).count();
        std::this_thread::sleep_for (std::chrono::milliseconds (20));
        stop = true; audio.join();
        return (double) prv::Diagnostics::get().counts().maxLockMs;
    };
    int over2 = 0, overAction = 0, ctrlOver1 = 0, ctrlOver2 = 0;
    double worst = 0, worstCtrl = 0, sumAction = 0;
    // (Beta 3.1, NEW-026: on the Windows CI runner replaceSong took up to 10 s in this study, against 3 ms in Beta 3. Two
    // more measurements a round tell the possible causes apart: the message thread merely GETTING the lock while the audio
    // thread runs block after block - an empty withLock - and freeing the same undo history with no audio running at all.)
    double sumLockOnly = 0, worstLockOnly = 0, sumClear = 0, worstClear = 0;
    int lockOnlyOver100 = 0;
    double sumPacedAction = 0, worstPacedAction = 0, worstPacedWait = 0, sumPacedLockOnly = 0, worstPacedLockOnly = 0;
    int pacedWaitOver2 = 0;
    for (int r = 0; r < rounds; ++r)
    {
        proc->withLock ([&] { auto& in = proc->song.instruments[2]; in.clear(); in.name = "BIG"; in.data.assign (1500000, 100); });
        for (int i = 0; i < 20; ++i) { proc->history.instrument (2, "BIG"); proc->history.block (0, "B"); }
        double actionMs = 0;
        const double wait = window ([&] { prv::Song fresh; proc->replaceSong (std::move (fresh)); }, actionMs);
        double idleMs = 0;
        const double ctrl = window ([&] { std::this_thread::sleep_for (std::chrono::milliseconds (1)); }, idleMs);   // (no holder)
        double lockOnlyMs = 0;
        window ([&] { proc->withLock ([] {}); }, lockOnlyMs);                                                  // (getting the lock, nothing else)
        proc->withLock ([&] { auto& in = proc->song.instruments[2]; in.clear(); in.name = "BIG"; in.data.assign (1500000, 100); });
        for (int i = 0; i < 20; ++i) { proc->history.instrument (2, "BIG"); proc->history.block (0, "B"); }
        const auto c0 = std::chrono::steady_clock::now();
        proc->history.clear();                                                                                    // (freeing, no audio)
        const double clearMs = std::chrono::duration<double, std::milli> (std::chrono::steady_clock::now() - c0).count();
        proc->withLock ([&] { proc->song.instruments[2].clear(); });
        // (NEW-026, checkpoint 6) the same replaceSong and empty withLock with the audio thread paced like a real device
        proc->withLock ([&] { auto& in = proc->song.instruments[2]; in.clear(); in.name = "BIG"; in.data.assign (1500000, 100); });
        for (int i = 0; i < 20; ++i) { proc->history.instrument (2, "BIG"); proc->history.block (0, "B"); }
        double pacedActionMs = 0, pacedLockOnlyMs = 0;
        const double pacedWait = window ([&] { prv::Song fresh; proc->replaceSong (std::move (fresh)); }, pacedActionMs, true);
        window ([&] { proc->withLock ([] {}); }, pacedLockOnlyMs, true);
        sumPacedAction += pacedActionMs; worstPacedAction = std::max (worstPacedAction, pacedActionMs);
        worstPacedWait = std::max (worstPacedWait, pacedWait); pacedWaitOver2 += pacedWait >= 2.0 ? 1 : 0;
        sumPacedLockOnly += pacedLockOnlyMs; worstPacedLockOnly = std::max (worstPacedLockOnly, pacedLockOnlyMs);
        if (pacedActionMs > 100.0 || pacedWait >= 2.0) std::printf ("     round %d (paced): replaceSong took %.3f ms, the audio thread's recorded wait %.3f ms\n", r, pacedActionMs, pacedWait);
        sumLockOnly += lockOnlyMs; worstLockOnly = std::max (worstLockOnly, lockOnlyMs); lockOnlyOver100 += lockOnlyMs > 100.0 ? 1 : 0;
        sumClear += clearMs; worstClear = std::max (worstClear, clearMs);
        if (lockOnlyMs > 100.0 || clearMs > 100.0) std::printf ("     round %d: an empty withLock took %.3f ms with the audio running; freeing the history alone %.3f ms\n", r, lockOnlyMs, clearMs);
        sumAction += actionMs;
        worst = std::max (worst, wait); worstCtrl = std::max (worstCtrl, ctrl);
        if (wait >= 2.0) ++over2;
        if (wait > actionMs + 0.05) ++overAction;
        if (ctrl > 1.0) ++ctrlOver1;
        if (ctrl >= 2.0) ++ctrlOver2;
        if (wait >= 2.0) std::printf ("     round %d: replaceSong took %.3f ms, the audio thread's recorded wait %.3f ms\n", r, actionMs, wait);
    }
    hogStop = true; for (auto& t : hogThreads) t.join();
    std::printf ("aud018-study: %d rounds, %d busy threads, %u CPUs\n", rounds, hogs, std::thread::hardware_concurrency());
    std::printf ("  replaceSong: mean %.3f ms; recorded audio wait >= 2.0 ms in %d rounds (worst %.3f); wait longer than the whole replaceSong in %d\n",
                 sumAction / rounds, over2, worst, overAction);
    std::printf ("  control, nothing holding the lock: recorded wait > 1.0 ms in %d rounds, >= 2.0 ms in %d (worst %.3f)\n", ctrlOver1, ctrlOver2, worstCtrl);
    std::printf ("  (NEW-026) an empty withLock while the audio thread runs: mean %.3f ms, worst %.3f, over 100 ms in %d rounds\n",
                 sumLockOnly / rounds, worstLockOnly, lockOnlyOver100);
    std::printf ("  (NEW-026) freeing the same undo history with no audio running: mean %.3f ms, worst %.3f\n", sumClear / rounds, worstClear);
    const double askedMs = 1000.0 * 128.0 / 48000.0, achievedMs = pacedPeriodSumMs / std::max (1L, pacedPeriods);
    const bool pacedValid = achievedMs <= 1.25 * askedMs;
    std::printf ("  (NEW-026, paced audio: 128 samples every %.2f ms asked; achieved mean %.2f ms, worst %.2f ms)%s\n",
                 askedMs, achievedMs, pacedPeriodWorstMs, pacedValid ? "" : "  ** PACED ROWS INVALID: the period was not held **");
    std::printf ("  (NEW-026, paced) replaceSong: mean %.3f ms, worst %.3f; recorded audio wait >= 2.0 ms in %d rounds (worst %.3f)\n",
                 sumPacedAction / rounds, worstPacedAction, pacedWaitOver2, worstPacedWait);
    std::printf ("  (NEW-026, paced) an empty withLock: mean %.3f ms, worst %.3f\n", sumPacedLockOnly / rounds, worstPacedLockOnly);
    return 0;
}

// `prv_processor_test pb008-song-replacement` (checkpoint 8; DSP-Lab handover R16 s5, test-only): a song loaded or
// exchanged while PB-008 study tails sound. Through the processor's own replaceSong / exchangeSong (stop, keys off,
// setSong), with the tail study on (400 ms; 2 ms with skipUnsounded), CLEAN:
//   SR-01 a note retriggered, then replaceSong 1 ms later with: another sample, an empty project, the used instrument
//         missing, a sample shorter than the tail's position, more instruments -> exactly 0.0 from the load on
//   SR-02 three replaceSong calls within 64 samples; and STOP (with the STOP study) 1 ms before replaceSong -> exactly 0.0
//   SR-03 the new song played 10 ms after the load, against the same load made with the old song stopped long before ->
//         bit-identical from the load on
//   SR-04 SR-01 and SR-02 with every study off -> exactly 0.0 (today's hard cut; identity with the app's engine is
//         heritage.baseline's and the engine suite's)
//   SR-05 SR-01 through exchangeSong (whole-song undo)
// Exit 1 if any fails.
static int pb008SongReplacement()
{
    juce::ScopedJuceInitialiser_GUI init;
    int failed = 0;
    auto expect = [&] (bool ok, const juce::String& what) { std::printf ("  %s %s\n", ok ? "ok  " : "FAIL", what.toRawUTF8()); failed += ok ? 0 : 1; };
    auto sample = [] (int n, double period, double amp)
    {
        std::vector<int16_t> d ((size_t) n);
        for (int i = 0; i < n; ++i) d[(size_t) i] = (int16_t) std::lround (30000.0 * amp * std::sin (2.0 * 3.14159265358979 * i / period));
        return d;
    };
    // song A: a looped sub retriggered on every line of 4 tracks (a line every 9.8 ms), so that tails sound
    auto songA = [&]
    {
        prv::Song s; s.numTracks = 4; s.tempo = 255; s.speed = 1;
        auto& in = s.instruments[0]; in.name = "SUB"; in.data = sample (24000, 300.0, 0.85); in.loopStart = 0; in.loopLength = 24000; in.volEnv.on = false;
        for (int t = 0; t < 4; ++t) for (int l = 0; l < 64; ++l) s.blocks[0].at (l, t) = { 37, 1, 0, 0 };
        return s;
    };
    struct Variant { const char* name; std::function<prv::Song()> make; };
    const Variant variants[] = {
        { "another sample",            [&] { prv::Song s; s.instruments[0].name = "KICK"; s.instruments[0].data = sample (9000, 120.0, 0.95); return s; } },
        { "an empty project",          [&] { return prv::Song {}; } },
        { "the used instrument missing", [&] { prv::Song s = songA(); s.instruments[0].clear(); return s; } },
        { "a sample shorter than the tail's position", [&] { prv::Song s = songA(); s.instruments[0].data.resize (100); s.instruments[0].loopLength = 0; return s; } },
        { "more instruments",          [&] { prv::Song s; for (int i = 0; i < 12; ++i) { s.instruments[(size_t) i].name = "I"; s.instruments[(size_t) i].data = sample (9000, 80.0 + i, 0.9); } return s; } },
    };
    auto make = [&] (double tailMs, bool skip, bool stopStudy)
    {
        auto proc = std::make_unique<PaulaProcessor>();
        proc->prepareToPlay (48000, 256);
        proc->withLock ([&]
        {
            proc->song = songA(); proc->player.setSong (&proc->song);
            auto& o = proc->player.options;
            o.model = prv::PaulaOptions::Model::Clean; o.zeroOrderHold = false; o.eightBit = false; o.crunch8ch = false; o.stereoSep = 0.0f;
            proc->player.setTailStudy (tailMs, true); proc->player.setTailStudyOptions (skip, false);
            if (stopStudy) proc->player.setStopReleaseStudy (2.0);
            proc->player.playSong();
        });
        return proc;
    };
    // n samples in blocks of up to 'block'; returns the largest absolute sample of both channels
    auto run = [] (PaulaProcessor& p, int n, int block = 48, std::vector<float>* out = nullptr)
    {
        float m = 0.0f; juce::MidiBuffer midi;
        for (int done = 0; done < n;)
        {
            const int k = std::min (block, n - done);
            juce::AudioBuffer<float> b (2, k); b.clear(); p.processBlock (b, midi);
            for (int c = 0; c < 2; ++c) for (int i = 0; i < k; ++i) m = std::max (m, std::abs (b.getSample (c, i)));
            if (out != nullptr) for (int i = 0; i < k; ++i) out->push_back (b.getSample (0, i));
            done += k;
        }
        return m;
    };
    // 250 ms of song A, then on in 16-sample steps until a tail sounds (a note has just been retriggered; with 2 ms tails
    // that is within 2 ms of a retrigger). With every study off there are no tails: 250 ms + 1 ms.
    auto warm = [&] (PaulaProcessor& p) { run (p, 12000); run (p, 48); for (int k = 0; k < 64 && p.player.tailsActive() == 0; ++k) run (p, 16, 16); };
    struct Study { const char* name; double tailMs; bool skip; };
    const Study studies[] = { { "400 ms tails", 400.0, false }, { "2 ms + skipUnsounded", 2.0, true }, { "every study off", 0.0, false } };
    for (const auto& st : studies)
    {
        const char* id = st.tailMs > 0.0 ? "SR-01" : "SR-04";
        for (const auto& v : variants)
            for (bool exchange : { false, true })
            {
                if (exchange && st.tailMs <= 0.0) continue;
                auto p = make (st.tailMs, st.skip, false);
                warm (*p);
                const int tails = p->player.tailsActive();
                prv::Song next = v.make();
                if (exchange) p->exchangeSong (next); else p->replaceSong (std::move (next));
                const float after = run (*p, 24000);
                expect (after == 0.0f && (st.tailMs <= 0.0 || tails > 0),
                        juce::String (exchange ? "SR-05" : id) + " " + st.name + ", " + v.name + (exchange ? " (exchangeSong)" : "")
                        + ": " + juce::String (tails) + " tails at the load; peak after it " + juce::String (after, 9));
            }
        // SR-02: three loads within 64 samples; and STOP (with the STOP study) 1 ms before a load
        {
            auto p = make (st.tailMs, st.skip, false);
            warm (*p);
            p->replaceSong (variants[0].make()); const float a1 = run (*p, 32, 32);
            p->replaceSong (variants[4].make()); const float a2 = run (*p, 32, 32);
            p->replaceSong (variants[1].make()); const float a3 = run (*p, 24000);
            expect (a1 == 0.0f && a2 == 0.0f && a3 == 0.0f, juce::String (st.tailMs > 0.0 ? "SR-02 " : "SR-04 ") + st.name + ": three loads within 64 samples, peak after the first "
                    + juce::String (std::max ({ a1, a2, a3 }), 9));
        }
        {
            auto p = make (st.tailMs, st.skip, true);
            warm (*p);
            p->withLock ([&] { p->player.stop(); });
            run (*p, 48);
            p->replaceSong (variants[0].make());
            const float after = run (*p, 24000);
            expect (after == 0.0f, juce::String (st.tailMs > 0.0 ? "SR-02 " : "SR-04 ") + st.name + ": STOP study 1 ms before the load, peak after it " + juce::String (after, 9));
        }
    }
    // SR-03: the new song played 10 ms after the load, against the same load made long after the old song stopped
    for (double sr03Tail : { 400.0, 0.0 })
    {
        auto songB = [&] { prv::Song s; s.numTracks = 4; s.tempo = 125; s.speed = 6; s.instruments[0].name = "KICK"; s.instruments[0].data = sample (9000, 120.0, 0.95);
                           for (int l = 0; l < 64; l += 4) s.blocks[0].at (l, 0) = { 37, 1, 0, 0 }; return s; };
        std::vector<float> outLive, outCold;
        for (bool live : { true, false })
        {
            auto p = make (sr03Tail, false, false);
            p->withLock ([&] { p->song.instruments[0].volume = 8; });   // (quiet: the output stage's limiter never acts)
            warm (*p);
            if (! live) { p->withLock ([&] { p->player.stop(); }); run (*p, 96000, 256); }   // (2 s: every tail long finished)
            p->replaceSong (songB());
            auto& out = live ? outLive : outCold;
            run (*p, 480, 48, &out);
            p->withLock ([&] { p->player.playSong(); });
            run (*p, 48000, 48, &out);
        }
        auto firstSound = [] (const std::vector<float>& v) { for (size_t i = 0; i < v.size(); ++i) if (v[i] != 0.0f) return (int) i; return -1; };
        std::printf ("  (SR-03 %s: first non-zero sample after the load: live %d, long after a stop %d)\n", sr03Tail > 0.0 ? "400 ms" : "off", firstSound (outLive), firstSound (outCold));
        int firstDiff = -1; float most = 0.0f;
        for (size_t i = 0; i < std::min (outLive.size(), outCold.size()); ++i)
        {
            if (outLive[i] != outCold[i] && firstDiff < 0) firstDiff = (int) i;
            most = std::max (most, std::abs (outLive[i] - outCold[i]));
        }
        expect (outLive.size() == outCold.size() && firstDiff < 0, juce::String ("SR-03 ") + (sr03Tail > 0.0 ? "400 ms tails" : "every study off")
                + ": the new song 10 ms after the load is bit-identical to the same load long after a stop"
                + (firstDiff >= 0 ? juce::String (" (first difference at sample ") + juce::String (firstDiff) + ", largest " + juce::String (most, 9) + ")" : juce::String()));
    }
    std::printf ("pb008-song-replacement: %s\n", failed == 0 ? "all pass" : "FAILURES");
    return failed == 0 ? 0 : 1;
}

// `prv_processor_test new029-limiter` (checkpoint 9, NEW-029, Checkpoint 8 review s15; test-only): the output stage's
// safety limiter across a song load. A loud song A pulls the limiter's gain down; B, an unrelated moderate song, is loaded
// 10 ms after A was last playing and started 10 ms later. Compared, sample for sample, from the load on:
//   retained  - today's app: B starts under A's gain reduction
//   reset     - the NEW-029 study (Player::setLimiterResetStudy): replaceSong starts B with the limiter at rest
//   cold      - the same load long after A stopped (the limiter long recovered; what a fresh player, as an offline
//               render uses, starts with)
// and: the silence between load and play (no step can come from a reset), STOP / PLAY of the same song (the study does
// nothing there), whole-song undo (exchangeSong: no reset), five loads 5 ms apart, determinism. Reports levels in dB.
// Exit 1 if a check fails; the comparison itself is a measurement for review, not a pass / fail of either behaviour.
static int new029Limiter()
{
    juce::ScopedJuceInitialiser_GUI init;
    int failed = 0;
    auto expect = [&] (bool ok, const juce::String& what) { std::printf ("  %s %s\n", ok ? "ok  " : "FAIL", what.toRawUTF8()); failed += ok ? 0 : 1; };
    auto sine = [] (int n, double period, double amp)
    {
        std::vector<int16_t> d ((size_t) n);
        for (int i = 0; i < n; ++i) d[(size_t) i] = (int16_t) std::lround (30000.0 * amp * std::sin (2.0 * 3.14159265358979 * i / period));
        return d;
    };
    auto songA = [&]   // loud: a full-scale looped sub on 8 tracks at once
    {
        prv::Song s; s.numTracks = 8; s.tempo = 125; s.speed = 6;
        auto& in = s.instruments[0]; in.name = "LOUD SUB"; in.data = sine (48000, 300.0, 0.95); in.loopStart = 0; in.loopLength = 48000; in.volEnv.on = false;
        for (int t = 0; t < 8; ++t) s.blocks[0].at (0, t) = { 37, 1, 0, 0 };
        return s;
    };
    auto songB = [&]   // unrelated, moderate: a kick on every beat of one track
    {
        prv::Song s; s.numTracks = 4; s.tempo = 125; s.speed = 6;
        s.instruments[0].name = "KICK"; s.instruments[0].data = sine (9000, 120.0, 0.9); s.instruments[0].volume = 40;
        for (int l = 0; l < 64; l += 4) s.blocks[0].at (l, 0) = { 37, 1, 0, 0 };
        return s;
    };
    auto make = [&] (bool resetStudy)
    {
        auto proc = std::make_unique<PaulaProcessor>();
        proc->prepareToPlay (48000, 256);
        proc->withLock ([&]
        {
            proc->song = songA(); proc->player.setSong (&proc->song);
            auto& o = proc->player.options;
            o.model = prv::PaulaOptions::Model::Clean; o.zeroOrderHold = false; o.eightBit = false; o.crunch8ch = false; o.stereoSep = 0.0f;
            proc->player.setLimiterResetStudy (resetStudy);
            proc->player.playSong();
        });
        return proc;
    };
    auto run = [] (PaulaProcessor& p, int n, std::vector<float>* out = nullptr, int block = 48)
    {
        float m = 0.0f; juce::MidiBuffer midi;
        for (int done = 0; done < n;)
        {
            const int k = std::min (block, n - done);
            juce::AudioBuffer<float> b (2, k); b.clear(); p.processBlock (b, midi);
            for (int c = 0; c < 2; ++c) for (int i = 0; i < k; ++i) m = std::max (m, std::abs (b.getSample (c, i)));
            if (out != nullptr) for (int i = 0; i < k; ++i) { out->push_back (b.getSample (0, i)); out->push_back (b.getSample (1, i)); }
            done += k;
        }
        return m;
    };
    auto db = [] (double v) { return 20.0 * std::log10 (std::max (1.0e-12, v)); };
    auto rms = [] (const std::vector<float>& v, size_t from, size_t to)
    {
        double a = 0; to = std::min (to, v.size()); for (size_t i = from; i < to; ++i) a += (double) v[i] * v[i];
        return std::sqrt (a / (double) std::max<size_t> (1, to - from));
    };
    struct Result { std::vector<float> out; float gainAtLoad = 0, gainLoud = 0; float gap = 0; };
    // A for 500 ms (cold: then stopped for 2 s), load B, 10 ms stopped, play B for 500 ms (stereo interleaved)
    auto scenario = [&] (bool reset, bool cold)
    {
        Result r; auto p = make (reset);
        run (*p, 24000);
        r.gainLoud = p->player.limiterGain();
        if (cold) { p->withLock ([&] { p->player.stop(); }); run (*p, 96000); }
        p->replaceSong (songB());
        r.gainAtLoad = p->player.limiterGain();
        r.gap = run (*p, 480);
        p->withLock ([&] { p->player.playSong(); });
        run (*p, 24000, &r.out);
        return r;
    };
    const auto retained = scenario (false, false), reset = scenario (true, false), cold = scenario (false, true);
    const size_t n150 = 2 * 7200, n500 = retained.out.size();
    std::printf ("  limiter gain while A plays: %.3f (%.1f dB)\n", (double) retained.gainLoud, db (retained.gainLoud));
    std::printf ("  limiter gain at the load:   retained %.3f (%.1f dB), reset study %.6f, cold %.6f\n",
                 (double) retained.gainAtLoad, db (retained.gainAtLoad), (double) reset.gainAtLoad, (double) cold.gainAtLoad);
    for (auto* x : { &retained, &reset, &cold })
        std::printf ("  B's first 150 ms: %6.2f dB RMS, 150-500 ms: %6.2f dB RMS (%s)\n", db (rms (x->out, 0, n150)), db (rms (x->out, n150, n500)),
                     x == &retained ? "retained" : x == &reset ? "reset" : "cold");
    expect (retained.gainLoud < 0.9f, "song A drives the limiter (gain " + juce::String (retained.gainLoud, 3) + ")");
    {
        double most = 0; for (size_t i = 0; i < n500; ++i) most = std::max (most, (double) std::abs (retained.out[i] - cold.out[i]));
        std::printf ("  retained against cold: first 150 ms %+.2f dB, largest sample difference %.4f\n", db (rms (retained.out, 0, n150)) - db (rms (cold.out, 0, n150)), most);
        expect (retained.out != cold.out, "NEW-029 reproduced: with the gain reduction kept, B's start differs from the same load made long after A stopped");
    }
    {
        // (the cold load's limiter is still recovering exponentially after 2 s - a hair under 1 - while the reset puts it at
        //  exactly 1, as a fresh player has it: so they differ by that hair, sample for sample)
        double most = 0; size_t at = 0;
        for (size_t i = 0; i < n500; ++i) if (std::abs (reset.out[i] - cold.out[i]) > most) { most = std::abs (reset.out[i] - cold.out[i]); at = i / 2; }
        double after = 0; for (size_t i = 2 * 2400; i < n500; ++i) after = std::max (after, (double) std::abs (reset.out[i] - cold.out[i]));
        std::printf ("  reset against cold: largest sample difference %.6f (%.1f dB) at %.1f ms after PLAY; after 50 ms %.6f; first 150 ms %+.3f dB\n",
                     most, db (most), at / 48.0, after, db (rms (reset.out, 0, n150)) - db (rms (cold.out, 0, n150)));
        expect (most < 0.001 && std::abs (db (rms (reset.out, 0, n150)) - db (rms (cold.out, 0, n150))) < 0.05,
                "reset study: B starts as from a cold load (within -60 dB sample for sample, level within 0.05 dB): it inherits A's gain reduction no longer");
    }
    expect (retained.gap == 0.0f && reset.gap == 0.0f, "between the load and PLAY both are exactly silent (peaks " + juce::String (retained.gap) + ", " + juce::String (reset.gap)
                                                       + "): a reset at the load cannot make a step");
    {
        auto step = [] (const std::vector<float>& v) { float m = 0; for (size_t i = 2; i < 2 * 240; ++i) m = std::max (m, std::abs (v[i] - v[i - 2])); return m; };   // (B's first 5 ms)
        std::printf ("  largest sample-to-sample step in B's first 5 ms: retained %.4f, reset %.4f, cold %.4f\n", (double) step (retained.out), (double) step (reset.out), (double) step (cold.out));
    }
    {
        // STOP / PLAY of the same song: the study does nothing (only a load resets)
        float g[2] {};
        for (bool st : { false, true })
        {
            auto p = make (st); run (*p, 24000);
            p->withLock ([&] { p->player.stop(); }); run (*p, 480);
            p->withLock ([&] { p->player.playSong(); });
            g[st ? 1 : 0] = p->player.limiterGain();
        }
        expect (g[0] == g[1] && g[0] < 0.95f, "STOP / PLAY of the same song keeps the gain reduction with the study on or off (" + juce::String (g[0], 3) + ", " + juce::String (g[1], 3) + ")");
    }
    {
        // whole-song undo (exchangeSong): the same project, no reset
        auto p = make (true); run (*p, 24000);
        const float before = p->player.limiterGain();
        prv::Song other = songA(); p->exchangeSong (other);
        expect (p->player.limiterGain() == before, "a whole-song undo step (exchangeSong) keeps the limiter as it was, study on (" + juce::String (before, 3) + ")");
    }
    {
        // five loads 5 ms apart while playing, study on: finite, within full scale, deterministic
        auto storm = [&]
        {
            std::vector<float> o; auto p = make (true); run (*p, 24000);
            for (int k = 0; k < 5; ++k) { p->replaceSong (k % 2 ? songA() : songB()); p->withLock ([&] { p->player.playSong(); }); run (*p, 240, &o); }
            run (*p, 24000, &o);
            return o;
        };
        const auto a = storm(), b = storm();
        bool finite = true; float peak = 0; for (auto v : a) { finite = finite && std::isfinite (v); peak = std::max (peak, std::abs (v)); }
        expect (finite && peak <= 1.0f && a == b, "five loads 5 ms apart, study on: finite, peak " + juce::String (peak, 3) + " (within full scale), the same twice");
    }
    // ---- (checkpoint 10, owner-approved further validation; still test-only: nothing in the app switches the study on)
    std::printf ("  further validation (checkpoint 10):\n");
    auto biggest = [] (const std::vector<float>& x, const std::vector<float>& y)
    {
        double m = 0; for (size_t i = 0; i < std::min (x.size(), y.size()); ++i) m = std::max (m, (double) std::abs (x[i] - y[i])); return m;
    };
    // what an offline render starts from: a fresh processor that has only ever had B, loaded and played the same way
    // (tails: with the PB-008 take-over study on, as the load it is compared with)
    auto freshB = [&] (bool tails)
    {
        auto fresh = std::make_unique<PaulaProcessor>();
        fresh->prepareToPlay (48000, 256);
        fresh->withLock ([&]
        {
            auto& o = fresh->player.options;
            o.model = prv::PaulaOptions::Model::Clean; o.zeroOrderHold = false; o.eightBit = false; o.crunch8ch = false; o.stereoSep = 0.0f;
            if (tails) { fresh->player.setTailStudy (2.0, true); fresh->player.setTailStudyOptions (true, true); }
        });
        fresh->replaceSong (songB()); run (*fresh, 480);
        fresh->withLock ([&] { fresh->player.playSong(); });
        std::vector<float> out; run (*fresh, 24000, &out);
        return out;
    };
    {
        const auto out = freshB (false);
        const double d = biggest (reset.out, out), dr = biggest (retained.out, out);
        std::printf ("  reset study against a fresh processor (an offline render's start): largest sample difference %.6g; retained %.4f\n", d, dr);
        expect (d < 0.001, "reset study: B's live start after a load matches a processor that never played A (within -60 dB sample for sample)");
    }
    {
        // the same load in blocks of 512 rather than 48: the reset happens at the load, not at a block boundary
        Result r512; auto p = make (true);
        run (*p, 24000, nullptr, 512);
        p->replaceSong (songB());
        r512.gap = run (*p, 480, nullptr, 512);
        p->withLock ([&] { p->player.playSong(); });
        run (*p, 24000, &r512.out, 512);
        const double d = biggest (reset.out, r512.out);
        std::printf ("  reset study, blocks of 512 against 48: largest sample difference %.6g\n", d);
        expect (r512.gap == 0.0f && d < 1.0e-6, "reset study: the same at blocks of 512 as at 48, and silent between load and PLAY");
    }
    {
        // a load while A plays with the PB-008 take-over study on (2 ms, skipUnsounded, stopAtOnset): A's tails go at the load
        // (SR-01) whether or not the limiter is reset; with the reset, B starts as with the take-over study off
        auto withTails = [&] (bool resetStudy)
        {
            Result r; auto p = make (resetStudy);
            p->withLock ([&] { p->player.setTailStudy (2.0, true); p->player.setTailStudyOptions (true, true); });
            run (*p, 24000);
            p->replaceSong (songB());
            const int tailsAfter = p->player.tailsActive();
            r.gainAtLoad = p->player.limiterGain();
            r.gap = run (*p, 480);
            p->withLock ([&] { p->player.playSong(); });
            run (*p, 24000, &r.out);
            return std::make_pair (r, tailsAfter);
        };
        const auto [tr, tailsR] = withTails (false);
        const auto [tz, tailsZ] = withTails (true);
        bool finite = true; for (auto v : tz.out) finite = finite && std::isfinite (v);
        // (the reference has the take-over study on too: B's own kicks retrigger through 2 ms tails, so B with the study off
        //  is a different render - checkpoint 10's first run compared with that one and failed for that reason alone)
        const auto ref = freshB (true);
        const double d = biggest (tz.out, ref), dr = biggest (tr.out, ref);
        std::printf ("  with the take-over study on: tails sounding after the load %d (retained) / %d (reset); limiter at the load %.3f / %.6f;"
                     " against a fresh processor with the same study: reset %.6g, retained %.4f\n", tailsR, tailsZ, (double) tr.gainAtLoad, (double) tz.gainAtLoad, d, dr);
        expect (tailsR == 0 && tailsZ == 0 && tr.gap == 0.0f && tz.gap == 0.0f, "a load cuts A's tails, retained or reset, and is silent until PLAY (SR-01)");
        expect (finite && tz.gainAtLoad == 1.0f && d < 1.0e-6, "reset study with the take-over study on: B starts as on a processor that never played A, sample for sample (nothing of A carries over)");
    }
    {
        // undo and redo of a whole-song step (exchangeSong both ways): the same project, never a reset
        auto p = make (true); run (*p, 24000);
        const float before = p->player.limiterGain();
        prv::Song other = songA(); p->exchangeSong (other); const float afterUndo = p->player.limiterGain();
        p->exchangeSong (other); const float afterRedo = p->player.limiterGain();
        expect (afterUndo == before && afterRedo == before, "whole-song undo then redo keep the limiter as it was, study on (" + juce::String (afterRedo, 3) + ")");
    }
    {
        // the master settings: B with its master raised 12 dB drives the limiter itself. The reset touches only the gain and
        // hold, so B behaves as from a cold load - its own limiting, at its own master level, is unchanged
        auto loudB = [&] { auto s = songB(); s.mixer.master.volumeDb = 12.0f; return s; };
        auto go = [&] (bool resetStudy, bool cold)
        {
            std::vector<float> out; auto p = make (resetStudy); run (*p, 24000);
            if (cold) { p->withLock ([&] { p->player.stop(); }); run (*p, 96000); }
            p->replaceSong (loudB()); run (*p, 480);
            p->withLock ([&] { p->player.playSong(); });
            run (*p, 24000, &out);
            return std::make_pair (out, p->player.limiterGain());
        };
        const auto [zOut, zGain] = go (true, false);
        const auto [cOut, cGain] = go (false, true);
        const double d = biggest (zOut, cOut);
        std::printf ("  B at +12 dB master: limiter gain after 500 ms reset %.3f, cold %.3f; largest sample difference %.6g\n", (double) zGain, (double) cGain, d);
        expect (zGain < 0.99f && d < 0.001, "with B's master at +12 dB, B limits itself exactly as from a cold load (the reset leaves the master settings alone)");
    }
    std::printf ("new029-limiter: %s\n", failed == 0 ? "all pass" : "FAILURES");
    return failed == 0 ? 0 : 1;
}

// `prv_processor_test monitor` (PW.4 C04): the top-right dial is MONITOR - the listening level after everything. It scales only what goes to
// the device (outputs 1-2), glides, stops at unity, leaves the meters (the master before MONITOR) and every export as they are, is an app
// preference, and takes the old MASTER level once from an older state. Planted: the same check on the meters with the gain applied
// before them (as MASTER was) fails
static int monitorTest()
{
    juce::ScopedJuceInitialiser_GUI init;
    std::setvbuf (stdout, nullptr, _IONBF, 0);
    std::printf ("PW.4 C04 MONITOR: the listening level only - not the mix, the meters or an export\n");
    int bad = 0;
    auto report = [&] (const juce::String& what, bool ok) { std::printf ("  %s  %s\n", ok ? "ok  " : "FAIL", what.toRawUTF8()); bad += ok ? 0 : 1; };
    const double keepPref = prv::prefs().getDoubleValue ("monitorLevel", 1.0);
    const bool hadPref = prv::prefs().containsKey ("monitorLevel");
    const int B = 256;
    auto make = [&]
    {
        auto proc = std::make_unique<PaulaProcessor>();
        proc->prepareToPlay (48000, B);
        proc->withLock ([&]
        {
            auto& s = proc->song;
            for (auto& blk : s.blocks) for (auto& row : blk.rows) for (auto& c : row) c = prv::Cell {};
            auto& in = s.instruments[0]; in.clear(); in.name = "TONE"; in.volume = 64; in.data.assign (4800, 0);
            for (size_t i = 0; i < in.data.size(); ++i) in.data[i] = (int16_t) (12000.0 * std::sin ((double) i * 2.0 * 3.14159265358979 / 48.0));
            in.loopStart = 0; in.loopLength = (int) in.data.size();   // (a held tone)
            s.blocks[0].at (0, 0) = prv::Cell { 25, 1, 0, 0 };
            proc->player.options.model = prv::PaulaOptions::Model::Clean;
        });
        return proc;
    };
    auto run = [&] (PaulaProcessor& p, int blocks, std::vector<float>* out, float* meter)
    {
        juce::AudioBuffer<float> buf (2, B); juce::MidiBuffer midi;
        for (int i = 0; i < blocks; ++i)
        {
            buf.clear(); p.processBlock (buf, midi);
            if (out) out->insert (out->end(), buf.getReadPointer (0), buf.getReadPointer (0) + B);
            if (meter) *meter = std::max (*meter, p.player.uiOutL.load());
        }
    };
    // 1. unity against 25 %: the device's output scaled exactly, the meters the same
    auto a = make(); auto b = make();
    a->setMonitor (1.0f); b->setMonitor (0.25f);
    a->player.playSong (0, 0); b->player.playSong (0, 0);
    std::vector<float> oa, ob; float ma = 0, mb = 0;
    run (*a, 40, &oa, &ma); run (*b, 40, &ob, &mb);
    float err = 0, pk = 0;
    for (size_t i = 0; i < oa.size(); ++i) { err = std::max (err, std::abs (ob[i] - oa[i] * 0.25f)); pk = std::max (pk, std::abs (oa[i])); }
    report ("MONITOR 25 %: the output exactly a quarter (error " + juce::String (err, 9) + ", peak " + juce::String (pk, 3) + ")", pk > 0.05f && err <= 0.0f);
    report ("the meters show the master before MONITOR: " + juce::String (ma, 4) + " at 100 %, " + juce::String (mb, 4) + " at 25 %", ma > 0.05f && std::abs (ma - mb) <= 0.0f);
    // planted: a gain before the meters (as MASTER was) shows on them
    {
        auto c = make(); c->setMonitor (1.0f); c->player.options.studyGain = 0.25f; c->player.playSong (0, 0);
        float mc = 0; run (*c, 40, nullptr, &mc);
        report ("planted: the same quarter before the meters moves them (" + juce::String (mc, 4) + ")", std::abs (mc - ma * 0.25f) < 1e-3f);
    }
    // 2. moving it: a glide (no step), exactly silent at 0 once settled, and never above unity
    {
        std::vector<float> o; run (*a, 1, &o, nullptr); o.clear();
        a->setMonitor (0.0f);
        run (*a, 8, &o, nullptr);
        const int gl = prv::gainGlideLength (48000.0);
        float worstJump = 0; for (size_t i = 1; i < (size_t) gl; ++i) worstJump = std::max (worstJump, std::abs (o[i] - o[i - 1]));
        float after = 0; for (size_t i = (size_t) gl; i < o.size(); ++i) after = std::max (after, std::abs (o[i]));
        float meter = 0; run (*a, 4, nullptr, &meter);
        report ("MONITOR 100 -> 0 %: glides over " + juce::String (gl) + " samples (largest step " + juce::String (worstJump, 4) + "), then silent (" + juce::String (after, 9) + "); the meters still show "
                + juce::String (meter, 3), after <= 0.0f && worstJump < 0.05f && meter > 0.05f);
        a->setMonitor (3.0f);
        report ("MONITOR stops at unity (asked 300 %: " + juce::String (a->monitor(), 3) + ")", std::abs (a->monitor() - 1.0f) <= 0.0f);
    }
    // 3. exports: the same file at any MONITOR, silence included
    {
        auto e = make();
        auto render = [&] (float level, const juce::String& name)
        {
            e->setMonitor (level);
            auto f = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile (name);
            juce::String errText; prv::PaulaOptions opts; e->withLock ([&] { opts = e->player.options; });
            auto copy = std::make_unique<prv::Song> (e->song);
            const bool ok = prv::renderSongToWav (*copy, opts, 48000.0, f, errText, e->pluginFactory(), e->synthFactory(), false, nullptr, nullptr);
            juce::MemoryBlock mbk; if (ok) f.loadFileAsData (mbk);
            f.deleteFile();
            return mbk;
        };
        const auto full = render (1.0f, "prv_monitor_full.wav"), quiet = render (0.3f, "prv_monitor_quiet.wav"), off = render (0.0f, "prv_monitor_off.wav");
        report ("RENDER WAV identical at MONITOR 100 %, 30 % and 0 % (" + juce::String ((int) full.getSize()) + " bytes)", full.getSize() > 1000 && full == quiet && full == off);
    }
    // 4. an app preference; an older state's MASTER taken once (capped at unity)
    {
        a->setMonitor (0.4f);
        auto fresh = std::make_unique<PaulaProcessor>();
        report ("a new processor starts at the saved MONITOR (" + juce::String (fresh->monitor(), 3) + ")", std::abs (fresh->monitor() - 0.4f) < 1e-6f);
        juce::MemoryBlock st; fresh->getStateInformation (st);
        auto tree = juce::ValueTree::readFromData (st.getData(), st.getSize());
        const bool noMaster = tree.isValid() && ! tree.hasProperty ("master");
        tree.setProperty ("master", 1.6f, nullptr);
        juce::MemoryOutputStream mos; tree.writeToStream (mos);
        prv::prefs().removeValue ("monitorLevel");
        fresh->setStateInformation (mos.getData(), (int) mos.getDataSize());
        const float migrated = fresh->monitor();
        tree.setProperty ("master", 0.5f, nullptr);
        juce::MemoryOutputStream mos2; tree.writeToStream (mos2);
        fresh->setStateInformation (mos2.getData(), (int) mos2.getDataSize());   // (a preference exists now: the state's MASTER no longer counts)
        report ("the state no longer carries MASTER (" + juce::String (noMaster ? "none" : "still there") + "); an older state's 160 % became MONITOR " + juce::String (migrated, 3)
                + " (capped), and only once (then " + juce::String (fresh->monitor(), 3) + ")", noMaster && std::abs (migrated - 1.0f) <= 0.0f && std::abs (fresh->monitor() - 1.0f) <= 0.0f);
    }
    if (hadPref) prv::prefs().setValue ("monitorLevel", keepPref); else prv::prefs().removeValue ("monitorLevel");
    std::printf ("monitor: %s\n", bad == 0 ? "all pass" : "FAILURES");
    return bad == 0 ? 0 : 1;
}

// `prv_processor_test defect-pb-004` (PB-004: UNDO unexpectedly stops playback): with the song playing, each kind of undo
// step is made, undone and redone; playback must carry on and the song must be as it was. Exit 1 while the defect is there.
static int defectPb004()
{
    juce::ScopedJuceInitialiser_GUI init;
    auto proc = std::make_unique<PaulaProcessor>();
    proc->prepareToPlay (48000, 256);
    proc->withLock ([&] { auto& s = proc->song; s.blocks.assign (3, prv::Block {}); for (auto& b : s.blocks) b.lines = 64; s.sequence = { 0, 1, 2, 1 }; });
    auto run = [&] (int blocks) { juce::AudioBuffer<float> buf (2, 256); juce::MidiBuffer midi; for (int i = 0; i < blocks; ++i) { buf.clear(); proc->processBlock (buf, midi); } };
    struct Step { const char* name; std::function<void()> make; };
    const Step steps[] = {
        { "pattern edit (Block)",       [&] { proc->history.block (0, "NOTE"); proc->withLock ([&] { proc->song.blocks[0].at (0, 0).note = 25; }); } },
        { "sequence edit (Structure)",  [&] { proc->history.structure ("ARRANGE"); proc->withLock ([&] { proc->song.sequence.push_back (2); }); } },
        { "new block (Structure)",      [&] { proc->history.structure ("NEW BLOCK"); proc->withLock ([&] { proc->song.blocks.push_back (prv::Block {}); }); } },
        { "remove the playing position (Structure)", [&] { proc->history.structure ("DELETE"); proc->withLock ([&] { proc->song.sequence = { 0 }; }); } },
        { "instrument edit",            [&] { proc->history.instrument (1, "VOLUME"); proc->withLock ([&] { proc->song.instruments[1].volume = 32; }); } },
        { "mixer edit",                 [&] { proc->history.mixer ("FADER"); proc->withLock ([&] { proc->song.mixer.ch[0].volumeDb = -6.0f; }); } },
        { "song settings",              [&] { proc->history.settings ("TEMPO"); proc->withLock ([&] { proc->song.tempo = 150; }); } } };
    int bad = 0;
    for (const auto& st : steps)
    {
        proc->history.clear();
        proc->player.playSong (2, 0);
        run (40);
        st.make();
        run (10);
        const bool afterEdit = proc->player.isPlaying();
        proc->history.undo(); run (10);
        const bool afterUndo = proc->player.isPlaying();
        proc->history.redo(); run (10);
        const bool afterRedo = proc->player.isPlaying();
        proc->history.undo(); run (200);   // (and on through the song: positions stay valid)
        const bool later = proc->player.isPlaying();
        std::printf ("%-42s playing after the edit %d, after UNDO %d, after REDO %d, 200 blocks later %d\n", st.name, afterEdit, afterUndo, afterRedo, later);
        bad += (afterEdit && afterUndo && afterRedo && later) ? 0 : 1;
        proc->player.stop();
    }
    std::printf (bad == 0 ? "PB-004 not reproduced: playback carries on through every kind of UNDO / REDO\n" : "PB-004 REPRODUCED in %d of 7 kinds of step\n", bad);
    return bad == 0 ? 0 : 1;
}

// `prv_processor_test defect-pb-002` (PB-002, reopened in Beta 3 owner testing: "When the owner selects the Block section
// and presses Delete on macOS, notes elsewhere are deleted"). Beta 3 passed a plain Delete from the position list and the
// arranger on to the pattern, and the BLOCK section never took the keyboard at all - so in all three the note under the
// pattern's cursor went. The rule now: a section that was clicked has the keyboard; Delete acts inside it or not at all.
// The instrument list is a picker for the page (notes typed after choosing an instrument go to the pattern), so there the
// page keeps the keyboard and Delete is the pattern's - but never clears the instrument. Exit 1 while the defect is there.
static int defectPb002()
{
    juce::ScopedJuceInitialiser_GUI init;
    auto proc = std::make_unique<PaulaProcessor>();
    proc->prepareToPlay (48000, 256);
    auto note = [&] { proc->withLock ([&] { proc->song.blocks[0].at (0, 0) = prv::Cell { 25, 1, 0, 0, 0, 0 }; }); };
    proc->withLock ([&] { auto& s = proc->song; s.blocks.assign (2, prv::Block {}); s.sequence = { 0, 1, 0 };
                          auto& in = s.instruments[0]; in.name = "KICK"; in.data.assign (4000, 1000); in.volume = 64; });
    note();
    auto ed = std::unique_ptr<PaulaEditor> (dynamic_cast<PaulaEditor*> (proc->createEditor()));
    ed->setSize (1440, 940);
    auto& st = proc->editorState;
    st.view = PaulaProcessor::EditorState::View::Pattern; st.block = 0; st.seqPos = 0; st.line = 0; st.track = 0; st.instrument = 0; st.editMode = true;
    ed->refreshAll();
    using K = juce::KeyPress;
    using F = PaulaProcessor::FocusSection;
    int bad = 0;
    auto report = [&] (const char* what, bool ok) { std::printf ("%s  %s\n", ok ? "ok  " : "FAIL", what); bad += ok ? 0 : 1; };
    auto noteThere = [&] { return proc->song.blocks[0].at (0, 0).note == 25; };
    auto home = [&] { st.line = 0; st.track = 0; st.seqPos = 0; st.block = 0; };
    juce::StringArray asked; std::function<void (int)> answer;
    auto savedHook = prv::ui::menuHook();
    prv::ui::menuHook() = [&] (const juce::String&, const juce::StringArray& names, std::function<void (int)> f) { asked = names; answer = f; };

    // the page has the keyboard: Delete is the pattern's, as ever
    ed->setFocusSection (F::Page);
    ed->keyPressed (K (K::deleteKey));
    report ("the pattern has the keyboard: Delete clears the note under its cursor", ! noteThere());
    proc->history.undo(); note(); home();

    // the instrument list: (PW.4 C11) Delete is the list's - it asks before clearing; nothing reaches the pattern; CANCEL keeps it
    asked.clear(); answer = nullptr;
    ed->setFocusSection (F::Instruments);
    ed->getInstruments().keyPressed (K (K::deleteKey));
    report ("INSTRUMENTS, Delete: it asks before clearing (CLEAR / CANCEL); the instrument keeps its sample; the pattern's note is NOT deleted",
            asked.size() == 2 && asked[0].startsWith ("CLEAR INSTRUMENT 01") && proc->song.instruments[0].hasData() && noteThere());
    if (answer) answer (1);
    report ("... CANCEL: nothing cleared", proc->song.instruments[0].hasData());
    asked.clear(); answer = nullptr;
    ed->keyPressed (K (K::backspaceKey));   // (the Mac's Delete key, landing on the window with the list's keyboard)
    if (answer) answer (0);
    const bool cleared = ! proc->song.instruments[0].hasData();
    proc->history.undo();
    report ("... the Mac's Delete key from the window asks too; CLEAR empties it (one undo step brings it back)", asked.size() == 2 && cleared && proc->song.instruments[0].hasData() && noteThere());
    asked.clear(); answer = nullptr;
    ed->setFocusSection (F::Page);
    note(); home();

    // the BLOCK section was clicked (the owner's report)
    ed->setFocusSection (F::Block);
    ed->keyPressed (K (K::deleteKey));     // (as on a Mac's fn+Delete, landing on the window)
    report ("BLOCK section, Delete: the note in the pattern is NOT deleted", noteThere());
    report ("BLOCK section, Delete: it asks before deleting the block; nothing deleted yet", asked.size() == 2 && asked[0].startsWith ("DELETE THE BLOCK ITSELF") && proc->song.blocks.size() == 2);
    if (answer) answer (1);
    report ("... CANCEL: both blocks still there", proc->song.blocks.size() == 2 && noteThere());
    asked.clear(); answer = nullptr;
    ed->keyPressed (K (K::backspaceKey));  // (a Mac's Delete key)
    report ("BLOCK section, Backspace (the Mac's Delete key): the note is NOT deleted, and it asks", noteThere() && asked.size() == 2);
    st.block = 1; ed->refreshAll();
    asked.clear(); answer = nullptr; ed->keyPressed (K (K::deleteKey));
    if (answer) answer (0);
    report ("... confirmed on block 1: that block is deleted, the song keeps its 3 positions, block 0 keeps its note", proc->song.blocks.size() == 1 && proc->song.sequence.size() == 3 && noteThere());
    proc->history.undo();
    report ("... and UNDO brings the block back", proc->song.blocks.size() == 2 && proc->song.sequence == std::vector<int> ({ 0, 1, 0 }));
    home(); ed->refreshAll();
    ed->keyPressed (K ('q', juce::ModifierKeys(), 'q'));
    report ("BLOCK section, a note key: nothing is written into the pattern", noteThere() && proc->song.blocks[0].at (0, 0).instr == 1);
    ed->keyPressed (K ('x', juce::ModifierKeys::commandModifier, 0));
    proc->history.undo();   // (Cmd+X here cuts the BLOCK - its own section's cut; put it back)
    home(); note(); ed->refreshAll();

    // the song's position list was clicked
    ed->setFocusSection (F::Sequence);
    ed->keyPressed (K (K::deleteKey));
    report ("SEQUENCE list, Delete: the note in the pattern is NOT deleted", noteThere());
    report ("SEQUENCE list, Delete: the position is taken out of the song (2 left); both blocks are kept", proc->song.sequence.size() == 2 && proc->song.blocks.size() == 2);
    proc->history.undo();
    report ("... and UNDO puts the position back", proc->song.sequence.size() == 3);
    proc->history.redo();
    report ("... and REDO takes it out again", proc->song.sequence.size() == 2);
    proc->history.undo(); home(); ed->refreshAll();
    ed->getSequence().keyPressed (K (K::backspaceKey));
    report ("SEQUENCE list, Backspace: the same - a position, not a note", noteThere() && proc->song.sequence.size() == 2);
    proc->history.undo(); home(); ed->refreshAll();
    // the pattern itself refuses every destructive key while a side section has the keyboard, however the key arrives
    {
        note(); home(); ed->refreshAll();
        int touched = 0;
        for (auto f : { F::Sequence, F::Block })
        {
            ed->setFocusSection (f);
            const auto seqBefore = proc->song.sequence; const auto blocksBefore = proc->song.blocks.size();
            for (const auto& key : { K (K::deleteKey), K (K::backspaceKey), K (K::deleteKey, juce::ModifierKeys::shiftModifier, 0), K ('x', juce::ModifierKeys::commandModifier, 0),
                                     K ('v', juce::ModifierKeys::commandModifier, 0), K (K::insertKey), K ('q', juce::ModifierKeys(), 'q'), K ('1', juce::ModifierKeys(), '1') })
            {
                ed->getPattern().keyPressed (key);   // (straight at the pattern, past the window)
                touched += noteThere() && proc->song.blocks[0].at (0, 0).instr == 1 && proc->song.blocks[0].at (1, 0).note == 0 ? 0 : 1;
            }
            touched += proc->song.sequence == seqBefore && proc->song.blocks.size() == blocksBefore ? 0 : 1;
        }
        report ("8 destructive keys sent straight to the pattern while SEQUENCE, then BLOCK, has the keyboard: the pattern, the song and the blocks are untouched", touched == 0);
        home();
    }
    ed->keyPressed (K (K::escapeKey));
    report ("Esc: the keyboard is the page's again", st.focus == F::Page);
    ed->keyPressed (K (K::deleteKey));
    report ("... and Delete clears the note under the pattern's cursor again", ! noteThere() && proc->song.sequence.size() == 3);
    prv::ui::menuHook() = savedHook;
    ed.reset();
    std::printf (bad == 0 ? "PB-002 not reproduced\n" : "PB-002 REPRODUCED (%d checks)\n", bad);
    return bad == 0 ? 0 : 1;
}

// `prv_processor_test defect-new-030` (NEW-030; DSP-Lab R16 part 2, request 3): LOAD INSTRUMENT's step inside the audio lock
// (InstrumentPanel::loadInstrument, statement for statement) allocates and frees nothing - the slot's old instrument (its
// sample data, its inserts' plug-in state, its macros) comes back to the caller and is freed after the lock - and the song
// ends up byte for byte as the old assignment left it. The assignment is measured too, so the counter is shown to see the
// defect. Exit 1 while the defect is there.
static int defectNew030()
{
    juce::ScopedJuceInitialiser_GUI init;
    auto proc = std::make_unique<PaulaProcessor>();
    proc->prepareToPlay (48000, 256);
    const int r = 3;
    // the slot's occupant: 10 s stereo at 48 kHz, an insert with plug-in state, a named macro route (all on the heap)
    proc->withLock ([&]
    {
        auto& in = proc->song.instruments[(size_t) r];
        in.name = "THE OLD INSTRUMENT, NAMED LONG ENOUGH FOR THE HEAP"; in.volume = 64;
        in.data.assign (480000, (int16_t) 1000); in.dataR.assign (480000, (int16_t) -1000); in.slices = { 0, 120000, 240000 };
        auto& fx = proc->song.mixer.inst[r][0]; fx.type = prv::FxType::Delay; fx.pluginName = "AN OLD INSERT WITH A LONG NAME"; fx.pluginState.assign (4096, 7);
        proc->song.mixer.instMacro[r][0].value = 0.25f; proc->song.mixer.instMacro[r][0].route[0].name = "AN OLD MACRO ROUTE, LONG NAMED";
    });
    // what loadInstrumentFile hands over: a different instrument with its own insert and macro
    prv::InstrumentFile loaded;
    loaded.instrument.name = "THE LOADED INSTRUMENT, ALSO NAMED LONG"; loaded.instrument.volume = 50;
    loaded.instrument.data.assign (24000, (int16_t) 2000);
    loaded.fx[1].type = prv::FxType::Reverb; loaded.fx[1].pluginState.assign (100, 3);
    loaded.macros[2].value = 0.75f; loaded.macros[2].route[1].name = "THE LOADED MACRO ROUTE, LONG NAMED";

    // the reference: the old placement (prepare + assignment), on a copy, with its frees counted
    prv::Song reference = proc->song;
    long refFrees = 0;
    {
        auto f = loaded;
        prv::prepareInstrument (f, r);
        frees = 0; tracking = true;
        reference.instruments[(size_t) r] = std::move (f.instrument);
        for (int k = 0; k < prv::kInstInserts; ++k) reference.mixer.inst[r][k] = f.fx[k];
        for (int k = 0; k < prv::kInstMacros; ++k) reference.mixer.instMacro[r][k] = f.macros[k];
        tracking = false; refFrees = frees.load();
    }

    // the corrected path, exactly as InstrumentPanel::loadInstrument runs it
    auto inf = loaded;
    prv::prepareInstrument (inf, r);
    long inAllocs = 0, inFrees = 0;
    proc->withLock ([&]
    {
        proc->player.jamAllOff();
        allocations = 0; frees = 0; tracking = true;
        prv::placeInstrument (proc->song, r, inf);
        tracking = false; inAllocs = allocations.load(); inFrees = frees.load();
    });
    const bool oldBack = inf.instrument.data.size() == 480000 && inf.instrument.dataR.size() == 480000
                      && inf.fx[0].pluginState.size() == 4096 && inf.macros[0].route[0].name == "AN OLD MACRO ROUTE, LONG NAMED";
    inf = prv::InstrumentFile {};   // (freed here, after the lock)

    const auto a = prv::writeInstrument (proc->song, r), b = prv::writeInstrument (reference, r);
    const bool same = a == b && prv::writeSong (proc->song) == prv::writeSong (reference);
    std::printf ("the old assignment (reference): %ld frees while it ran (what the lock used to hold through)\n", refFrees);
    std::printf ("inside the lock now: %ld allocations, %ld frees; the old instrument came back to the caller: %s; "
                 "the song is byte for byte the reference: %s\n", inAllocs, inFrees, oldBack ? "yes" : "NO", same ? "yes" : "NO");
    const bool ok = refFrees > 0 && inAllocs == 0 && inFrees == 0 && oldBack && same;
    std::printf (ok ? "NEW-030: not reproduced (corrected)\n" : "NEW-030: REPRODUCED\n");
    return ok ? 0 : 1;
}

#if defined(PRV_SANITIZED)
static const char* kSanitizer = "a sanitizer build (ASan or TSan)";
#else
static const char* kSanitizer = "a plain build (no sanitizer)";
#endif

// a song for the stress tests: instrument `r` (1-based r + 1) retriggers on track 0 every 2 lines, instrument 0 holds on track 1
static void stressSong (PaulaProcessor& proc, int r)
{
    proc.withLock ([&]
    {
        auto& s = proc.song;
        auto& h = s.instruments[0]; h.clear(); h.name = "HELD"; h.volume = 48; h.data.assign (96000, 0);
        for (size_t i = 0; i < h.data.size(); ++i) h.data[i] = (int16_t) (6000 * std::sin ((double) i * 0.031));
        auto& b = s.blocks[0];
        for (int line = 0; line < 64; ++line) { b.at (line, 0) = {}; b.at (line, 1) = {}; }
        for (int line = 0; line < 64; line += 2) b.at (line, 0) = { (uint8_t) (25 + line % 12), (uint8_t) (r + 1), 0, 0 };
        b.at (0, 1) = { 37, 1, 0, 0 };
        proc.player.playSong (0, 0);
    });
}

// `prv_processor_test new030-lifetime` (NEW-030, Checkpoint 10 independent review: object lifetime and concurrency).
// LOAD INSTRUMENT through the real InstrumentPanel::loadInstrument, again and again, into a slot the song is playing - track
// notes retrigger it every 2 lines and MIDI jam notes play it - while the audio thread renders without pause; UNDO and REDO
// of the load in between. Under ASan any read of a freed instrument (sample data, insert state, macros) is reported; under
// TSan any unsynchronised access. Functional checks only (no timing): every load lands, the slot holds what was loaded (or
// undone / redone), the audio thread kept rendering, the output is finite and the loaded instrument sounds. Exit 1 on a failure.
static int new030Lifetime (int loads)
{
    juce::ScopedJuceInitialiser_GUI init;
    std::printf ("NEW-030 lifetime and concurrency: %s, %d loads\n", kSanitizer, loads);
    auto proc = std::make_unique<PaulaProcessor>();
    proc->prepareToPlay (48000, 256);
    const int r = 3;
    int bad = 0;
    auto report = [&] (const char* what, bool ok) { std::printf ("  %s  %s\n", ok ? "ok  " : "FAIL", what); bad += ok ? 0 : 1; };

    // the two instruments loaded in turn, saved as LOAD INSTRUMENT reads them: A 10 s stereo with an insert (plug-in state)
    // and a named macro route; B a short mono hit with no insert
    const auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("prv-new030-" + juce::String (juce::Time::currentTimeMillis()));
    dir.createDirectory();
    const auto fileA = dir.getChildFile ("LONG"), fileB = dir.getChildFile ("SHORT");
    {
        auto scratch = std::make_unique<prv::Song>();
        auto& a = scratch->instruments[0]; a.name = "LONG"; a.volume = 64;
        a.data.resize (480000); a.dataR.resize (480000);
        for (size_t i = 0; i < a.data.size(); ++i) { a.data[i] = (int16_t) (9000 * std::sin ((double) i * 0.013)); a.dataR[i] = (int16_t) -a.data[i]; }
        auto& fx = scratch->mixer.inst[0][0]; fx.type = prv::FxType::Delay; fx.pluginName = "AN INSERT WITH A LONG NAME"; fx.pluginState.assign (4096, 7);
        scratch->mixer.instMacro[0][0].value = 0.25f; scratch->mixer.instMacro[0][0].route[0].name = "A MACRO ROUTE, LONG NAMED";
        auto& s2 = scratch->instruments[1]; s2.name = "SHORT"; s2.volume = 64; s2.data.resize (6000);
        for (size_t i = 0; i < s2.data.size(); ++i) s2.data[i] = (int16_t) (12000 * std::sin ((double) i * 0.07) * (1.0 - (double) i / 6000.0));
        juce::String err;
        report ("the two instrument files are written", prv::saveInstrumentFile (*scratch, 0, fileA, err) && prv::saveInstrumentFile (*scratch, 1, fileB, err));
    }
    auto ed = std::unique_ptr<PaulaEditor> (dynamic_cast<PaulaEditor*> (proc->createEditor()));
    ed->setSize (1440, 940);
    // the slot starts with A (loaded the same way), then the song plays it
    report ("the first load lands", ed->getInstruments().loadInstrument (r, fileA));
    stressSong (*proc, r);

    std::atomic<bool> stop { false };
    std::atomic<long> blocks { 0 };
    std::atomic<long> nonFinite { 0 };
    std::atomic<float> lastPeak { 0.0f };
    std::thread audio ([&]
    {
        juce::AudioBuffer<float> buf (2, 256); juce::MidiBuffer midi;
        while (! stop.load())
        {
            buf.clear(); midi.clear();
            const long k = blocks.load();
            if (k % 8 == 0) midi.addEvent (juce::MidiMessage::noteOn (1, 48 + (int) (k % 24), (juce::uint8) 100), 5);   // (jam notes: the selected instrument)
            if (k % 8 == 4) midi.addEvent (juce::MidiMessage::allNotesOff (1), 0);
            proc->processBlock (buf, midi);
            float peak = 0.0f;
            for (int c = 0; c < 2; ++c)
                for (int i = 0; i < 256; ++i) { const float x = buf.getSample (c, i); if (! std::isfinite (x)) ++nonFinite; peak = std::max (peak, std::abs (x)); }
            lastPeak = peak;
            ++blocks;
        }
    });
    // waits for the audio thread to render `n` more blocks (it never pauses; 20 s allows for a slow sanitizer build)
    auto rendered = [&] (long n)
    {
        const long until = blocks.load() + n;
        const auto end = std::chrono::steady_clock::now() + std::chrono::seconds (20);
        while (blocks.load() < until && std::chrono::steady_clock::now() < end) std::this_thread::sleep_for (std::chrono::microseconds (200));
        return blocks.load() >= until;
    };
    const auto slotSize = [&] { return proc->song.instruments[(size_t) r].data.size(); };   // (the message thread: the song's one writer)
    int loaded = 0, landed = 0, undone = 0, redone = 0, stalls = 0;
    // (the control: PRV_PLANT_UAF=1 keeps a pointer to the slot's sample data across a load and reads it afterwards, as a
    // voice holding on to the old instrument would - ASan must report a heap-use-after-free)
    if (std::getenv ("PRV_PLANT_UAF") != nullptr)
    {
        const int16_t* stale = proc->song.instruments[(size_t) r].data.data();
        ed->getInstruments().loadInstrument (r, fileB);
        std::printf ("  (planted) reading the old instrument after the load: %d\n", (int) stale[100]);
    }
    for (int i = 0; i < loads; ++i)
    {
        const bool longOne = i % 2 == 1;
        const size_t want = longOne ? 480000 : 6000;
        ++loaded;
        landed += ed->getInstruments().loadInstrument (r, longOne ? fileA : fileB) && slotSize() == want ? 1 : 0;
        stalls += rendered (3) ? 0 : 1;   // (the new instrument is played by the track and the jam notes)
        if (i % 4 == 3)
        {
            proc->history.undo();
            undone += slotSize() == (longOne ? 6000u : 480000u) ? 1 : 0;
            stalls += rendered (2) ? 0 : 1;
            proc->history.redo();
            redone += slotSize() == want ? 1 : 0;
            stalls += rendered (2) ? 0 : 1;
        }
    }
    // the last load (A, a 10 s sample) sounds: the next blocks are not silent
    stalls += rendered (8) ? 0 : 1;
    const float endPeak = lastPeak.load();
    const int track0 = proc->player.uiTrackInstr[0].load();
    stop = true; audio.join();

    std::printf ("  %d loads, %d landed with the slot holding what was loaded; %d undos and %d redos restored the slot; %ld blocks rendered\n",
                 loaded, landed, undone, redone, blocks.load());
    report ("every LOAD INSTRUMENT landed and the slot held the loaded instrument", landed == loaded);
    report ("every UNDO brought the previous instrument back and every REDO the loaded one", undone == loads / 4 && redone == loads / 4);
    report ("the audio thread never stalled (it rendered after every step)", stalls == 0);
    report ("every rendered sample is finite", nonFinite.load() == 0);
    report ("the loaded instrument sounds after the last load (track 0 plays the slot; the output is not silent)", track0 == r && endPeak > 1.0e-4f);
    // (measurement, not a check) withLock records holds over 0.5 ms with their call site
    for (const auto& h : prv::Diagnostics::get().holders())
        std::printf ("  (holds over %.1f ms) %s:%d  x%lld  longest %.3f ms\n", prv::Diagnostics::kHoldReportMs,
                     juce::File (h.file).getFileName().toRawUTF8(), h.line, (long long) h.count, h.maxMs);
    ed.reset();
    dir.deleteRecursively();
    std::printf (bad == 0 ? "NEW-030 lifetime and concurrency: PASS\n" : "NEW-030 lifetime and concurrency: FAIL (%d)\n", bad);
    return bad == 0 ? 0 : 1;
}

// `prv_processor_test new030-holds [reps]` (NEW-030, Checkpoint 10 independent review: lock duration). Measurement only, in
// the "profile" run: how long the audio lock is held for LOAD INSTRUMENT's step, the old assignment (frees the slot's old
// instrument inside the lock) against the swap (frees it after), for an old instrument of 1, 10 and 60 s stereo; with the
// audio thread rendering all the while, the longest block it saw in each case. The step is InstrumentPanel::loadInstrument's,
// statement for statement (jamAllOff, then the placement); each repetition puts a fresh old instrument in the slot first.
static int new030Holds (int reps)
{
    juce::ScopedJuceInitialiser_GUI init;
    std::printf ("NEW-030 lock holds: %s, %d repetitions per case\n", kSanitizer, reps);
#if defined(__GLIBC__) && ! defined(PRV_SANITIZED)
    // glibc raises its mmap threshold after the first large free, so later large blocks come from the heap and free almost
    // for nothing - unlike macOS and Windows, which hand large blocks back to the system as they are freed. Fixed at the
    // default 128 KB, every sample buffer here is mapped and unmapped, as there
    mallopt (M_MMAP_THRESHOLD, 128 * 1024);
    std::printf ("  (glibc: large blocks mapped and unmapped, as on macOS and Windows)\n");
#endif
    auto proc = std::make_unique<PaulaProcessor>();
    proc->prepareToPlay (48000, 256);
    const int r = 3;
    stressSong (*proc, r);
    std::atomic<bool> stop { false };
    std::atomic<int> phase { -1 };
    std::atomic<double> worstBlock[2] { 0.0, 0.0 };
    std::thread audio ([&]
    {
        juce::AudioBuffer<float> buf (2, 256); juce::MidiBuffer midi;
        while (! stop.load())
        {
            const int ph = phase.load();
            const auto t0 = std::chrono::steady_clock::now();
            buf.clear(); proc->processBlock (buf, midi);
            const double ms = std::chrono::duration<double, std::milli> (std::chrono::steady_clock::now() - t0).count();
            if (ph >= 0 && ph == phase.load() && ms > worstBlock[ph].load()) worstBlock[ph] = ms;
        }
    });
    auto stat = [] (std::vector<double> v, double q) { std::sort (v.begin(), v.end()); return v.empty() ? 0.0 : v[(size_t) std::min ((double) v.size() - 1, q * (double) (v.size() - 1) + 0.5)]; };
    std::printf ("  old instrument | placement  | hold median | hold p90 | hold max | freed after the lock (median) | longest audio block\n");
    for (const int seconds : { 1, 10, 60 })
    {
        for (int mode = 0; mode < 2; ++mode)   // 0: the assignment (before), 1: the swap (now)
        {
            std::vector<double> holds, after;
            worstBlock[mode] = 0.0;
            for (int k = 0; k < reps; ++k)
            {
                // a fresh old instrument in the slot (its own placement is not measured)
                prv::InstrumentFile old;
                old.instrument.name = "OLD"; old.instrument.volume = 64;
                old.instrument.data.assign ((size_t) seconds * 48000, (int16_t) 1000); old.instrument.dataR.assign ((size_t) seconds * 48000, (int16_t) -1000);
                old.fx[0].type = prv::FxType::Delay; old.fx[0].pluginState.assign (4096, 7);
                old.macros[0].route[0].name = "AN OLD MACRO ROUTE, LONG NAMED";
                proc->withLock ([&] { prv::placeInstrument (proc->song, r, old); });
                old = prv::InstrumentFile {};
                // what loadInstrumentFile hands over (a short instrument), prepared before the lock as loadInstrument does
                prv::InstrumentFile f;
                f.instrument.name = "LOADED"; f.instrument.volume = 50; f.instrument.data.assign (24000, (int16_t) 2000);
                prv::prepareInstrument (f, r);
                phase = mode;
                double held = 0;
                proc->withLock ([&]
                {
                    const auto t0 = std::chrono::steady_clock::now();
                    proc->player.jamAllOff();
                    if (mode == 0)
                    {
                        proc->song.instruments[(size_t) r] = std::move (f.instrument);
                        for (int i = 0; i < prv::kInstInserts; ++i) proc->song.mixer.inst[r][i] = f.fx[i];
                        for (int i = 0; i < prv::kInstMacros; ++i) proc->song.mixer.instMacro[r][i] = f.macros[i];
                    }
                    else prv::placeInstrument (proc->song, r, f);
                    held = std::chrono::duration<double, std::milli> (std::chrono::steady_clock::now() - t0).count();
                });
                const auto t1 = std::chrono::steady_clock::now();
                f = prv::InstrumentFile {};   // (the swap: the old instrument; the assignment: what is left of the loaded one)
                after.push_back (std::chrono::duration<double, std::milli> (std::chrono::steady_clock::now() - t1).count());
                holds.push_back (held);
                std::this_thread::sleep_for (std::chrono::milliseconds (3));   // (a few blocks in between)
                phase = -1;
            }
            std::printf ("  %3d s stereo   | %-10s | %8.4f ms | %6.4f ms | %6.4f ms | %8.4f ms                   | %7.3f ms\n",
                         seconds, mode == 0 ? "assignment" : "swap", stat (holds, 0.5), stat (holds, 0.9), stat (holds, 1.0),
                         stat (after, 0.5), worstBlock[mode].load());
        }
    }
    stop = true; audio.join();
    std::printf ("  (a block lasts %.3f ms at 256 samples, 48 kHz; the longest audio block includes any wait for the lock)\n", 256 * 1000.0 / 48000.0);
    return 0;
}

// `prv_processor_test table-preview` (PR-AUD-001 table-preview correction, Checkpoint 10 independent review: lifetime,
// concurrency, regression). The TABLE page's HOLD TO PLAY, as TablePage::play calls it (under the lock), again and again
// while the song plays and the message thread switches the instrument's TABLE on and off and edits its rows. Checks: the
// player never writes the song's switch (it reads as the message thread left it after every preview), a preview runs the
// table whether the switch is on or off, STOP ends it, and the output is finite. Under TSan: no race on the changed path.
static int tablePreviewStress (int rounds)
{
    juce::ScopedJuceInitialiser_GUI init;
    std::printf ("table preview (PR-AUD-001): %s, %d previews\n", kSanitizer, rounds);
    auto proc = std::make_unique<PaulaProcessor>();
    proc->prepareToPlay (48000, 256);
    int bad = 0;
    auto report = [&] (const char* what, bool ok) { std::printf ("  %s  %s\n", ok ? "ok  " : "FAIL", what); bad += ok ? 0 : 1; };
    const int ti = 2;   // the TABLE page's instrument
    proc->withLock ([&]
    {
        auto& in = proc->song.instruments[(size_t) ti]; in.clear(); in.name = "TABLED"; in.volume = 64; in.data.assign (24000, 0);
        for (size_t i = 0; i < in.data.size(); ++i) in.data[i] = (int16_t) (8000 * std::sin ((double) i * 0.04));
        auto& t = in.table; t.on = false; t.speed = 1;
        t.rows[0].note = 0; t.rows[1].note = 3; t.rows[2].note = 7; t.rows[3].cmd = prv::kCmdHop; t.rows[3].param = 0x00;
    });
    stressSong (*proc, ti);   // (the song plays the same instrument on track 0)
    std::atomic<bool> stop { false };
    std::atomic<long> blocks { 0 }, nonFinite { 0 };
    std::thread audio ([&]
    {
        juce::AudioBuffer<float> buf (2, 256); juce::MidiBuffer midi;
        while (! stop.load())
        {
            buf.clear(); proc->processBlock (buf, midi);
            for (int c = 0; c < 2; ++c) for (int i = 0; i < 256; ++i) if (! std::isfinite (buf.getSample (c, i))) ++nonFinite;
            ++blocks;
        }
    });
    auto rendered = [&] (long n)
    {
        const long until = blocks.load() + n;
        const auto end = std::chrono::steady_clock::now() + std::chrono::seconds (20);
        while (blocks.load() < until && std::chrono::steady_clock::now() < end) std::this_thread::sleep_for (std::chrono::microseconds (200));
        return blocks.load() >= until;
    };
    int switchKept = 0, ranOn = 0, ranOff = 0, offRounds = 0, onRounds = 0, stopped = 0, stalls = 0;
    // (the control: PRV_PLANT_RACE=1 switches the TABLE without the lock while the song plays it - TSan must report a race)
    const bool plantRace = std::getenv ("PRV_PLANT_RACE") != nullptr;
    for (int i = 0; i < rounds; ++i)
    {
        const bool on = i % 3 == 0;
        if (plantRace) { proc->song.instruments[(size_t) ti].table.on = on; rendered (2); }
        proc->withLock ([&]   // (the TABLE page's own edits: the switch and a row)
        {
            auto& t = proc->song.instruments[(size_t) ti].table;
            t.on = on;
            t.rows[1].note = 3 + i % 5;
        });
        proc->withLock ([&] { proc->player.previewTable (ti, 37 + i % 12); });   // (HOLD TO PLAY, as TablePage::play)
        switchKept += proc->song.instruments[(size_t) ti].table.on == on ? 1 : 0;
        stalls += rendered (2) ? 0 : 1;
        int row = -1;
        proc->withLock ([&] { row = proc->player.previewTableRow(); });
        (on ? onRounds : offRounds) += 1;
        (on ? ranOn : ranOff) += row >= 0 ? 1 : 0;
        switchKept += proc->song.instruments[(size_t) ti].table.on == on ? 1 : 0;
        proc->withLock ([&] { proc->player.stopTablePreview(); row = proc->player.previewTableRow(); });   // (let go)
        stopped += row == -1 ? 1 : 0;
    }
    stop = true; audio.join();
    std::printf ("  %d previews (%d with the switch on, %d off); %ld blocks rendered\n", rounds, onRounds, offRounds, blocks.load());
    report ("the player never wrote the song's TABLE switch (as the page left it, after every preview and render)", switchKept == 2 * rounds);
    report ("the preview ran the table with the switch on, every time", ranOn == onRounds);
    report ("the preview ran the table with the switch off, every time (the page plays its table, on or not)", ranOff == offRounds);
    report ("letting go ended the preview every time", stopped == rounds);
    report ("the audio thread never stalled", stalls == 0);
    report ("every rendered sample is finite", nonFinite.load() == 0);
    std::printf (bad == 0 ? "table preview: PASS\n" : "table preview: FAIL (%d)\n", bad);
    return bad == 0 ? 0 : 1;
}

// `prv_processor_test stack-512` (Test Build 4 native finding: macOS's app.processor stopped with a bus error in
// COEXIST-RECOVERY - the autosave thread's read-back put two Songs (~265 KB each with the TABLE BANK) on a 512 KB stack).
// The file work the app does off the message thread, run on a thread with macOS's default 512 KB stack: autosave with its
// read-back check (a full bank, tables, a bypassed lane), loading the file back, reading it, writing an instrument. Pass:
// it all completes and the song reads back. Control: PRV_PLANT_STACK=1 puts two Songs on that thread's stack first (as the
// read-back did before the correction) - the run must not complete (a stack overflow stops the process).
// (the control's frame, kept out of the test's own: the old read-back held a Song here, then readSong held another)
[[gnu::noinline]] static void plantedSongsOnStack()
{
    prv::Song held; held.name = "PLANTED"; juce::String e;
    const auto mb = prv::writeSong (held);
    prv::Song again;
    prv::readSong (mb.getData(), mb.getSize(), again, e);
    std::printf ("  planted: %s read back\n", again.name.c_str());
}
static int stack512()
{
    juce::ScopedJuceInitialiser_GUI init;
    std::printf ("song file work on a 512 KB thread (TB4 macOS bus error): sizeof (Song) %zu bytes\n", sizeof (prv::Song));
    auto songHeld = std::make_unique<prv::Song>(); auto& song = *songHeld;
    song.name = "STACK TEST";
    for (int b = 0; b < prv::kBankSlots; ++b)
    {
        auto& bt = song.tableBank[(size_t) b]; bt.name = "BANK " + std::to_string (b); bt.category = "TEST"; bt.table.speed = 2;
        bt.table.rows[0].note = 3; bt.table.rows[1].cmd = prv::kCmdHop; bt.table.rows[1].param = 0x00;
    }
    song.blocks[0].at (0, 0) = prv::Cell { 37, 1, prv::kCmdBank, 0x05 };
    song.instruments[0].name = "STACK"; song.instruments[0].data.assign (4800, 1000);
    const auto dir = juce::File::createTempFile ("stack512"); dir.createDirectory();
    std::atomic<int> stage { 0 }; std::atomic<bool> ok { false };
    struct Worker : juce::Thread
    {
        std::function<void()> fn;
        Worker() : juce::Thread ("stack512", 512 * 1024) {}
        void run() override { fn(); }
    } w;
    w.fn = [&]
    {
        if (std::getenv ("PRV_PLANT_STACK") != nullptr) plantedSongsOnStack();
        prv::AutosaveStep step = prv::AutosaveStep::None;
        const bool saved = prv::writeAutosave (song, "/songs/stack.prv", dir, "S-STACK", &step); stage = 1;
        auto backHeld = std::make_unique<prv::Song>(); juce::String e; juce::StringArray n;
        const bool loads = prv::loadSongFile (dir.getChildFile ("autosave.prv"), *backHeld, e, n); stage = 2;
        const auto mb = prv::writeSong (song);
        auto readHeld = std::make_unique<prv::Song>();
        const bool reads = prv::readSong (mb.getData(), mb.getSize(), *readHeld, e); stage = 3;
        const auto inst = prv::writeInstrument (song, 0);
        prv::InstrumentFile f; const bool instOk = prv::readInstrument (inst.getData(), inst.getSize(), f, e); stage = 4;
        const bool same = backHeld->tableBank[200].name == "BANK 200" && readHeld->tableBank[5].present();
        std::printf ("  autosave %d (step %d), load %d, read %d, instrument %d, bank read back %d\n", (int) saved, (int) step, (int) loads, (int) reads, (int) instOk, (int) same);
        ok = saved && loads && reads && instOk && same;
    };
    w.startThread(); w.waitForThreadToExit (120000);
    dir.deleteRecursively();
    std::printf ("  reached stage %d of 4 (autosave with read-back, load, read, instrument)\n", stage.load());
    std::printf (ok ? "song file work on a 512 KB thread: PASS\n" : "song file work on a 512 KB thread: FAIL\n");
    return ok ? 0 : 1;
}

// `prv_processor_test table-publish` (NEW-032, approved at the Checkpoint 12 review): the TABLE page's playing-row light reads
// what the player publishes as relaxed atomics at the end of each block, never the voices. The audio thread renders a song
// whose tables step while the message thread reads as the page does (no lock). Checks: the published row moves, its values
// are in range, the output is finite. Under TSan: no report. Control: PRV_PLANT_RACE=1 reads the voices' own fields (the old
// way, tableRow / tableInstrument) without the lock - TSan must report a race there.
static int tablePublishStress (int reads)
{
    juce::ScopedJuceInitialiser_GUI init;
    std::printf ("table row publication (NEW-032): %s, %d reads\n", kSanitizer, reads);
    auto proc = std::make_unique<PaulaProcessor>();
    proc->prepareToPlay (48000, 256);
    int bad = 0;
    auto report = [&] (const char* what, bool ok) { std::printf ("  %s  %s\n", ok ? "ok  " : "FAIL", what); bad += ok ? 0 : 1; };
    const int ti = 2;
    proc->withLock ([&]
    {
        auto& in = proc->song.instruments[(size_t) ti]; in.clear(); in.name = "TABLED"; in.volume = 64; in.data.assign (24000, 0);
        for (size_t i = 0; i < in.data.size(); ++i) in.data[i] = (int16_t) (8000 * std::sin ((double) i * 0.04));
        auto& t = in.table; t.on = true; t.speed = 1;
        t.rows[0].note = 0; t.rows[1].note = 3; t.rows[2].note = 7; t.rows[3].cmd = prv::kCmdHop; t.rows[3].param = 0x00;
    });
    stressSong (*proc, ti);
    std::atomic<bool> stop { false };
    std::atomic<long> blocks { 0 }, nonFinite { 0 };
    std::thread audio ([&]
    {
        juce::AudioBuffer<float> buf (2, 256); juce::MidiBuffer midi;
        while (! stop.load())
        {
            buf.clear(); proc->processBlock (buf, midi);
            for (int c = 0; c < 2; ++c) for (int i = 0; i < 256; ++i) if (! std::isfinite (buf.getSample (c, i))) ++nonFinite;
            ++blocks;
        }
    });
    const bool plantRace = std::getenv ("PRV_PLANT_RACE") != nullptr;
    int inRange = 0, rowsSeen = 0, distinct = 0, last = -2;
    for (int i = 0; i < reads; ++i)
    {
        int row = -1, src = -1;
        if (plantRace) { row = proc->player.tableRow (0); src = proc->player.tableInstrument (0); }   // (the control: the voices themselves)
        else { row = proc->player.uiTableRow (0); src = proc->player.uiTableSource (0); }
        inRange += (row >= -1 && row <= prv::kTableRows && src >= -1 && src < prv::kTableSourceBank + prv::kBankSlots) ? 1 : 0;
        if (row >= 0) ++rowsSeen;
        if (row != last) { ++distinct; last = row; }
        std::this_thread::sleep_for (std::chrono::microseconds (300));
    }
    stop = true; audio.join();
    std::printf ("  %d reads, %ld blocks rendered, %d with a row, %d changes\n", reads, blocks.load(), rowsSeen, distinct);
    report ("every published value read was in range", inRange == reads);
    report ("the published row moved while the song played (the light follows)", rowsSeen > 0 && distinct > 2);
    report ("every rendered sample is finite", nonFinite.load() == 0);
    std::printf (bad == 0 ? "table row publication: PASS\n" : "table row publication: FAIL (%d)\n", bad);
    return bad == 0 ? 0 : 1;
}

// `prv_processor_test mf-telemetry` (Mac feedback MF-003 / MF-004, ChatGPT's review): the new display telemetry between the audio thread
// and the screen. The audio thread renders a song whose track 1 runs a MORPH FILTER moved by two modulators and an automated control,
// while the message thread does what the window does: reads the published playback mode (Player::uiMode, SONG / BLOCK lights) and
// the effect's published controls with their block stamp (MixerEngine::uiFxEff / uiFxEffAt / uiBlocks, the knobs' live markers),
// and starts, switches and stops playback under the lock (as the SONG / BLOCK / STOP keys). Checks: every value read in range, the
// stamps never go backwards, the marker live while it plays, the mode follows. Under TSan: no report. Control: PRV_PLANT_RACE=1 also
// edits the MORPH's own control without the lock while the audio thread plays it (what a knob would do without the lock) - TSan must
// report the race. (A first control - reading the player's mode field without the lock - gave no report and showed nothing: every
// mode change in this test is made on the reading thread itself, so it is no race; kept in the evidence, sanitizers.txt.)
static int macTelemetryStress (int rounds)
{
    juce::ScopedJuceInitialiser_GUI init;
    std::printf ("Mac feedback display telemetry concurrency (MF-003 / MF-004): %s, %d rounds\n", kSanitizer, rounds);
    auto proc = std::make_unique<PaulaProcessor>();
    proc->prepareToPlay (48000, 256);
    int bad = 0;
    auto report = [&] (const char* what, bool ok) { std::printf ("  %s  %s\n", ok ? "ok  " : "FAIL", what); bad += ok ? 0 : 1; };
    const int ti = 2, slot = prv::trackSlot (0, 0);
    proc->withLock ([&]
    {
        auto& in = proc->song.instruments[(size_t) ti]; in.clear(); in.name = "TONE"; in.volume = 64; in.data.assign (24000, 0);
        for (size_t i = 0; i < in.data.size(); ++i) in.data[i] = (int16_t) (14000 * std::sin ((double) i * 0.04));
        auto& m = proc->song.mixer;
        auto& fx = m.slot (slot); prv::initFxSlot (fx, prv::FxType::Morph);
        fx.p[prv::kMorphLfoShape] = 0.2f; m.morphShapeOn = true;   // (TRIANGLE: the MF-001 path too)
        prv::initModulator (m.mods.mod[0], prv::ModSource::Lfo); m.mods.mod[0].p[1] = 0.7f;
        prv::initModulator (m.mods.mod[1], prv::ModSource::Lfo); m.mods.mod[1].p[1] = 0.3f;
        m.mods.mod[0].route[0] = { slot, 1, 0.4f, 0.5f, "TRACK 1 MORPH FILTER: MORPH" };
        m.mods.mod[1].route[0] = { slot, 1, -0.3f, 0.5f, "TRACK 1 MORPH FILTER: MORPH" };
    });
    proc->updateMixerEffects();
    stressSong (*proc, ti);
    proc->withLock ([&] { proc->player.mixer().setAutomation (slot, 2, 0.7f); proc->player.playSong (0); });
    std::atomic<bool> stop { false };
    std::atomic<long> blocks { 0 }, nonFinite { 0 };
    std::thread audio ([&]
    {
        juce::AudioBuffer<float> buf (2, 256); juce::MidiBuffer midi;
        while (! stop.load())
        {
            buf.clear(); proc->processBlock (buf, midi);
            for (int c = 0; c < 2; ++c) for (int i = 0; i < 256; ++i) if (! std::isfinite (buf.getSample (c, i))) ++nonFinite;
            ++blocks;
        }
    });
    const bool plantRace = std::getenv ("PRV_PLANT_RACE") != nullptr;
    auto& me = proc->player.mixer();
    int reads = 0, inRange = 0, backwards = 0, live = 0, modeSeen[3] {}, plantedSeen = 0;
    uint32_t lastBlocks = 0, lastStamp = 0;
    for (int r = 0; r < rounds; ++r)
    {
        // what the keys do, under the lock: SONG, a cued block, STOP, SONG again
        if (r % 40 == 10) proc->withLock ([&] { proc->player.cueBlock (1); });
        if (r % 40 == 25) proc->withLock ([&] { proc->player.stop(); });
        if (r % 40 == 30) proc->withLock ([&] { proc->player.playSong (0); });
        for (int k = 0; k < 6; ++k)
        {
            const int mode = proc->player.uiMode.load (std::memory_order_relaxed);
            const uint32_t now = me.uiBlocks.load (std::memory_order_relaxed), at = me.uiFxEffAt[slot].load (std::memory_order_relaxed);
            bool ok = mode >= 0 && mode <= 2;
            for (int i = 0; i < prv::kFxParams; ++i) { const float v = me.uiFxEff[slot][i].load (std::memory_order_relaxed); ok &= std::isfinite (v) && v >= 0.0f && v <= 1.0f; }
            ++reads; inRange += ok ? 1 : 0;
            backwards += (now < lastBlocks || at < lastStamp) ? 1 : 0;
            lastBlocks = now; lastStamp = at;
            if (at != 0 && now - at < 16) ++live;
            modeSeen[std::clamp (mode, 0, 2)]++;
            if (plantRace) { proc->song.mixer.slot (slot).p[0] = 0.3f + 0.01f * (float) (k + 1); ++plantedSeen; }   // (the control: no lock)
            std::this_thread::sleep_for (std::chrono::microseconds (300));
        }
    }
    stop = true; audio.join();
    std::printf ("  %d reads, %ld blocks rendered; mode seen stopped %d / song %d / block %d; live %d%s\n", reads, blocks.load(), modeSeen[0], modeSeen[1], modeSeen[2], live,
                 plantRace ? " (planted race on)" : "");
    report ("every published value read was in range (mode 0..2, controls 0..1, finite)", inRange == reads);
    report ("the block count and the stamp never went backwards", backwards == 0);
    report ("the marker was live while the song played", live > reads / 4);
    report ("the published mode followed SONG, the cued block and STOP", modeSeen[0] > 0 && modeSeen[1] > 0 && modeSeen[2] > 0);
    report ("every rendered sample is finite", nonFinite.load() == 0);
    juce::ignoreUnused (plantedSeen);
    std::printf (bad == 0 ? "display telemetry: PASS\n" : "display telemetry: FAIL (%d)\n", bad);
    return bad == 0 ? 0 : 1;
}

// `prv_processor_test tb6-browse` (Test Build 6, WP15): what Test Build 6 adds between the screen and the audio thread, under
// load. The audio thread renders a song whose track 1 runs a COMPRESSOR insert (the GAIN REDUCTION meter) on a stepping table
// with NEW TABLE COMMANDS (a G glide and an arpeggio lane), while the message thread does what the pages do: reads the
// meter and the GATE step as the screen does (exchange / load, no lock), auditions FX library presets in place (applyFxPreset
// under the lock, then updateMixerEffects), LOADs them with their modulators (loadFxLibraryPreset under the lock), and loads
// factory TABLE presets into the playing instrument's table (under the lock, as TablePage::edit). Checks: the meter showed
// reduction, every value read in range, every load landed, the output finite. Under TSan: no report. Control: PRV_PLANT_RACE=1
// writes the table presets without the lock - TSan must report the race against the player reading the table.
static int tb6BrowseStress (int rounds)
{
    juce::ScopedJuceInitialiser_GUI init;
    std::printf ("Test Build 6 browse / meter concurrency (WP15): %s, %d rounds\n", kSanitizer, rounds);
    auto proc = std::make_unique<PaulaProcessor>();
    proc->prepareToPlay (48000, 256);
    int bad = 0;
    auto report = [&] (const char* what, bool ok) { std::printf ("  %s  %s\n", ok ? "ok  " : "FAIL", what); bad += ok ? 0 : 1; };
    const int ti = 2, slot = prv::trackSlot (0, 0);
    proc->withLock ([&]
    {
        auto& in = proc->song.instruments[(size_t) ti]; in.clear(); in.name = "TABLED"; in.volume = 64; in.data.assign (24000, 0);
        for (size_t i = 0; i < in.data.size(); ++i) in.data[i] = (int16_t) (14000 * std::sin ((double) i * 0.04));
        proc->song.tableCommands2 = true;
        auto& t = in.table; t.on = true; t.speed = 2;
        t.rows[0].note = 0; t.rows[0].cmd = 0x0; t.rows[0].param = 0x37;
        t.rows[1].note = 12; t.rows[1].cmd = prv::cmdLetter ('G'); t.rows[1].param = 0x06;
        t.rows[2].cmd = 0x0; t.rows[2].param = 0x47; t.rows[2].cmd2 = prv::kCmdHop; t.rows[2].param2 = 0x00;
        auto& fx = proc->song.mixer.slot (slot); prv::initFxSlot (fx, prv::FxType::Compressor);
        fx.p[0] = 0.15f; fx.p[1] = 0.8f;   // (a low threshold, a high ratio: it reduces)
    });
    proc->updateMixerEffects();
    stressSong (*proc, ti);
    std::atomic<bool> stop { false };
    std::atomic<long> blocks { 0 }, nonFinite { 0 };
    std::thread audio ([&]
    {
        juce::AudioBuffer<float> buf (2, 256); juce::MidiBuffer midi;
        while (! stop.load())
        {
            buf.clear(); proc->processBlock (buf, midi);
            for (int c = 0; c < 2; ++c) for (int i = 0; i < 256; ++i) if (! std::isfinite (buf.getSample (c, i))) ++nonFinite;
            ++blocks;
        }
    });
    const bool plantRace = std::getenv ("PRV_PLANT_RACE") != nullptr;
    const auto& fl = prv::fxLibrary();
    const auto& tl = prv::tableFactoryPresets();
    std::vector<int> comps;   // (the COMPRESSOR presets: auditioned and loaded on the metered slot)
    for (int i = 0; i < (int) fl.size(); ++i) if (fl[(size_t) i].type == prv::FxType::Compressor) comps.push_back (i);
    int reads = 0, inRange = 0, loads = 0, landed = 0, tables = 0, tablesLanded = 0, withMods = 0;
    float deepest = 0.0f;
    for (int r = 0; r < rounds; ++r)
    {
        for (int k = 0; k < 8; ++k)
        {
            const float gr = proc->player.mixer().uiFxGr[slot].exchange (0.0f, std::memory_order_relaxed);
            const int step = proc->player.mixer().uiFxStep[slot].load (std::memory_order_relaxed);
            ++reads; inRange += (std::isfinite (gr) && gr <= 0.0f && gr > -200.0f && step >= -1 && step < 64) ? 1 : 0;
            deepest = std::min (deepest, gr);
            std::this_thread::sleep_for (std::chrono::microseconds (400));
        }
        // AUDITION: the controls in place (no modulators), as MixerPage::auditionLibraryPreset
        const auto& au = fl[(size_t) comps[(size_t) r % comps.size()]];
        proc->withLock ([&] { prv::applyFxPreset (proc->song.mixer.slot (slot), au.controls()); });
        proc->updateMixerEffects();
        // LOAD: any preset (every 7th a different effect on another track's slot, with its modulators), as loadLibraryPreset
        const auto& ld = (r % 7 == 3) ? fl[(size_t) (r * 37) % fl.size()] : au;
        const int ldSlot = (r % 7 == 3) ? prv::trackSlot (1, 0) : slot;
        prv::FxLibraryLoad res;
        proc->withLock ([&] { res = prv::loadFxLibraryPreset (proc->song.mixer, ldSlot, ld, "TRACK", -1); });
        proc->updateMixerEffects();
        ++loads; landed += proc->song.mixer.slot (ldSlot).type == ld.type ? 1 : 0; withMods += res.taken > 0 ? 1 : 0;
        if (r % 7 == 3) proc->withLock ([&] { prv::initFxSlot (proc->song.mixer.slot (ldSlot), prv::FxType::None); for (int m : res.modulators) proc->song.mixer.mods.mod[m] = {}; });
        // a factory TABLE preset into the playing instrument's table (TablePage: edit under the lock)
        const auto& tp = tl[(size_t) (r * 13) % tl.size()];
        auto apply = [&] { prv::applyTableFactoryPreset (proc->song.instruments[(size_t) ti].table, tp); };
        if (plantRace) apply(); else proc->withLock (apply);
        ++tables; tablesLanded += proc->song.instruments[(size_t) ti].table.speed == tp.table.speed ? 1 : 0;
    }
    stop = true; audio.join();
    std::printf ("  %d meter reads (deepest %.1f dB), %d loads (%d with modulators), %d table loads, %ld blocks rendered\n", reads, deepest, loads, withMods, tables, blocks.load());
    report ("every meter / GATE step value read was in range", inRange == reads);
    report ("the meter showed the COMPRESSOR's reduction", deepest < -1.0f);
    report ("every FX load landed (the slot holds the preset's effect)", landed == loads);
    report ("every TABLE load landed", tablesLanded == tables);
    report ("every rendered sample is finite", nonFinite.load() == 0);
    std::printf (bad == 0 ? "tb6 browse / meter concurrency: PASS\n" : "tb6 browse / meter concurrency: FAIL (%d)\n", bad);
    return bad == 0 ? 0 : 1;
}

// (Mac feedback MF-007) the spectrum displays' taps after STOP: an instrument's reverb tail is still sound - the tap keeps it coming
// while the output is heard (the previous build stopped it with the last voice, so a tail never reached the displays and they held
// their last frame); a quarter of a second after the output falls silent (-96 dBFS) the tap stops, and the displays fall to their
// floor. A song load clears both taps (the displays start again with nothing of the old song). Nothing allocated or locked on the
// audio thread in those blocks (plain build; a sanitizer build keeps its own allocator: counts NOT TAKEN)
static int mf007TapTail()
{
    juce::ScopedJuceInitialiser_GUI init;
    std::setvbuf (stdout, nullptr, _IONBF, 0);
    std::printf ("MF-007 spectrum taps: a reverb tail after STOP, the tap's stop in silence, a song load (%s)\n", kSanitizer);
    auto proc = std::make_unique<PaulaProcessor>();
    const int B = 256;
    proc->prepareToPlay (48000, B);
    int bad = 0;
    auto report = [&] (const juce::String& what, bool ok) { std::printf ("  %s  %s\n", ok ? "ok  " : "FAIL", what.toRawUTF8()); bad += ok ? 0 : 1; };
    const int ti = 2;
    proc->withLock ([&]
    {
        auto& in = proc->song.instruments[(size_t) ti]; in.clear(); in.name = "HIT"; in.volume = 64; in.data.assign (4800, 0);   // (0.1 s)
        for (size_t i = 0; i < in.data.size(); ++i) in.data[i] = (int16_t) (16000.0 * std::sin ((double) i * 0.05) * std::exp (-(double) i / 1200.0));
        prv::initFxSlot (proc->song.mixer.slot (prv::instrumentSlot (ti, 0)), prv::FxType::Reverb);
    });
    proc->updateMixerEffects();
    auto& tap = proc->player.insTap;
    tap.source.store (ti);
    juce::AudioBuffer<float> buf (2, B); juce::MidiBuffer midi;
    long allocs = 0, locks = 0;
    auto block = [&] (bool counted)
    {
        buf.clear();
        const long a0 = allocations.load();
#if defined(__GLIBC__)
        const long l0 = mutexLocks.load();
#endif
        tracking = counted;
        proc->processBlock (buf, midi);
        tracking = false;
        if (counted) allocs += allocations.load() - a0;
#if defined(__GLIBC__)
        if (counted) locks += mutexLocks.load() - l0;
#endif
        return std::max (buf.getMagnitude (0, 0, B), buf.getMagnitude (1, 0, B));
    };
    for (int i = 0; i < 16; ++i) block (false);
    const uint32_t idle = tap.count();
    for (int i = 0; i < 16; ++i) block (false);
    report ("nothing playing: the tap is not written (count " + juce::String ((int) idle) + " -> " + juce::String ((int) tap.count()) + ")", tap.count() == idle);
    proc->withLock ([&] { proc->player.jamNoteOn (48, ti, 120); });
    for (int i = 0; i < 12; ++i) block (false);
    proc->withLock ([&] { proc->player.jamNoteOff (48); proc->player.stop(); });   // (the note gone, STOP: only the reverb's tail sounds)
    for (int i = 0; i < 40; ++i) block (false);                                    // (0.2 s: every voice has ended)
    // the tail: each block the output is clearly heard (above -80 dBFS), the tap must take it
    int heard = 0, takenWhileHeard = 0, silentFrom = -1, lastWritten = -1, n = 0;
    float tailTop = 0.0f;
    const int maxBlocks = 48000 * 40 / B;   // (40 s at most)
    for (; n < maxBlocks; ++n)
    {
        const uint32_t before = tap.count();
        const float pk = block (true);
        tailTop = std::max (tailTop, pk);
        const bool wrote = tap.count() != before;
        if (wrote) lastWritten = n;
        if (pk > 1.0e-4f) { ++heard; takenWhileHeard += wrote ? 1 : 0; silentFrom = -1; }
        else if (pk <= 1.6e-5f) { if (silentFrom < 0) silentFrom = n; }
        else silentFrom = -1;
        if (silentFrom >= 0 && n - silentFrom > 400) break;   // (2 s of silence after it)
    }
    const double tailSec = silentFrom >= 0 ? (double) silentFrom * B / 48000.0 : -1.0;
    report ("after STOP the reverb tail is heard (" + juce::String (heard) + " blocks above -80 dBFS, its top " + juce::String (juce::Decibels::gainToDecibels (tailTop), 1)
            + " dBFS) and the tap took every one of them (" + juce::String (takenWhileHeard) + ")", heard > 20 && takenWhileHeard == heard);
    const int grace = (int) std::ceil (0.25 * 48000.0 / B) + 1;
    report ("the output silent (-96 dBFS) " + juce::String (tailSec, 2) + " s after the tail began: the tap stopped "
            + juce::String (silentFrom >= 0 && lastWritten >= 0 ? (double) (lastWritten - silentFrom + 1) * B / 48000.0 : -1.0, 3) + " s later (0.25 s and a block at most)",
            silentFrom >= 0 && lastWritten >= silentFrom && lastWritten - silentFrom + 1 <= grace);
    const uint32_t stopped = tap.count();
    for (int i = 0; i < 200; ++i) block (true);
    report ("and stays stopped in silence (1 s more: count unchanged)", tap.count() == stopped);
#if defined(PRV_SANITIZED)
    std::printf ("  NOT TAKEN  allocations and locks on the audio thread (a sanitizer build)\n");
#else
    report ("on the audio thread in the " + juce::String (n + 201) + " tail and silence blocks: " + juce::String (allocs) + " allocations, " + juce::String (locks) + " blocking locks",
            allocs == 0 && locks == 0);
#endif
    // a song load clears both taps: a display's count goes back and it starts again with nothing of the old song
    proc->player.mixer().chTap.source.store (0);
    proc->withLock ([&] { proc->player.jamNoteOn (48, ti, 120); });
    for (int i = 0; i < 12; ++i) block (false);
    const bool hadIns = tap.count() > 0;
    auto fresh = std::make_unique<prv::Song>();
    proc->replaceSong (std::move (*fresh));
    report ("a song load clears the instrument and channel taps (count " + juce::String ((int) tap.count()) + ", " + juce::String ((int) proc->player.mixer().chTap.count()) + ")",
            hadIns && tap.count() == 0 && proc->player.mixer().chTap.count() == 0);
    std::printf ("MF-007 taps: %s\n", bad == 0 ? "ALL PASSED" : "FAILED");
    return bad == 0 ? 0 : 1;
}

int main (int argc, char** argv)
{
    if (argc > 1 && std::string (argv[1]) == "defect-new-022") return defectNew022();
    if (argc > 1 && std::string (argv[1]) == "defect-new-030") return defectNew030();
    if (argc > 1 && std::string (argv[1]) == "new030-lifetime") return new030Lifetime (argc > 2 ? std::max (4, std::atoi (argv[2])) : 24);
    if (argc > 1 && std::string (argv[1]) == "new030-holds") return new030Holds (argc > 2 ? std::max (3, std::atoi (argv[2])) : 30);
    if (argc > 1 && std::string (argv[1]) == "stack-512") return stack512();
    if (argc > 1 && std::string (argv[1]) == "tb6-browse") return tb6BrowseStress (argc > 2 ? std::max (10, std::atoi (argv[2])) : 120);
    if (argc > 1 && std::string (argv[1]) == "monitor") return monitorTest();   // (PW.4 C04: MONITOR)
    if (argc > 1 && std::string (argv[1]) == "mf007-taps") return mf007TapTail();   // (Mac feedback MF-007)
    if (argc > 1 && std::string (argv[1]) == "mf-telemetry") return macTelemetryStress (argc > 2 ? std::max (10, std::atoi (argv[2])) : 160);   // (Mac feedback MF-003 / MF-004)
    if (argc > 1 && std::string (argv[1]) == "table-publish") return tablePublishStress (argc > 2 ? std::max (50, std::atoi (argv[2])) : 1500);
    if (argc > 1 && std::string (argv[1]) == "table-preview") return tablePreviewStress (argc > 2 ? std::max (6, std::atoi (argv[2])) : 120);
    if (argc > 1 && std::string (argv[1]) == "defect-pb-004") return defectPb004();
    if (argc > 1 && std::string (argv[1]) == "pb008-song-replacement") return pb008SongReplacement();
    if (argc > 1 && std::string (argv[1]) == "new029-limiter") return new029Limiter();
    if (argc > 1 && std::string (argv[1]) == "defect-pb-002") return defectPb002();
    if (argc > 1 && std::string (argv[1]) == "aud018-study") return aud018Study (argc > 2 ? std::max (1, std::atoi (argv[2])) : 200, argc > 3 ? std::atoi (argv[3]) : 0);
    if (argc > 1 && std::string (argv[1]) == "lockprofile") return lockProfile (argc > 2 ? std::max (1, std::atoi (argv[2])) : 7);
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
        // (PW.6 corrections, R04) the audio path's own thread: not one call to the allocator, balanced or not. The whole process's heap is still
        // watched: it may only have grown by what other threads are seen asking for (JUCE's timer thread, now and then) - anything else fails
        struct Seen { long made = 0, calls = 0, frees = 0, grew = 0, elsewhere = 0, elsewhereBytes = 0; bool audioClean() const { return made == 0 && calls == 0 && frees == 0; }
                      bool heapExplained() const { return grew <= elsewhereBytes; } };
        auto watch = [] (const std::function<void()>& audioPath, const std::function<void()>& meanwhile = {})
        {
            Seen r;
#if defined(__GLIBC__)
            windowAllocCount = 0; windowFreesElsewhere = 0; windowElsewhere = 0; windowElsewhereBytes = 0;
            const long c0 = cAllocs.load(), f0 = cFrees.load();
            const auto heapBefore = mallinfo2().uordblks;
            heapWindow = true;
#endif
            const long n0 = allocations.load();
            tracking = true; audioPath(); tracking = false;
            r.made = allocations.load() - n0;
            if (meanwhile) meanwhile();
#if defined(__GLIBC__)
            heapWindow = false;
            r.grew = (long) mallinfo2().uordblks - (long) heapBefore;
            r.calls = cAllocs.load() - c0; r.frees = cFrees.load() - f0;
            r.elsewhere = windowElsewhere.load(); r.elsewhereBytes = windowElsewhereBytes.load();
#endif
            return r;
        };
        auto say = [] (const char* what, const Seen& r)
        {
            std::printf ("     %s: the audio path made %ld allocations (operator new %ld, malloc family %ld) and %ld frees; the process's heap grew %ld bytes, other threads asked for at most %ld in %ld calls\n",
                         what, r.made + r.calls, r.made, r.calls, r.frees, r.grew, r.elsewhereBytes, r.elsewhere);
#if defined(__GLIBC__)
            if (! r.audioClean() || ! r.heapExplained() || r.elsewhere > 0)
                for (int k = 0; k < std::min (24, windowAllocCount.load()); ++k)
                {
                    std::printf ("       #%d  %zu bytes  %s\n", k, windowAllocs[k].size, windowAllocs[k].audited ? "AUDITED THREAD" : "another thread");
                    std::fflush (stdout);
                    backtrace_symbols_fd (windowAllocs[k].frames, windowAllocs[k].depth, 1);
                }
#endif
        };
        const auto seen = watch ([&]
        {
            for (int i = 0; i < 1500; ++i) syn.noteOn (24 + i % 72, 100, 10);
            for (int i = 0; i < 1500; ++i) syn.noteOff (24 + i % 72, 20);
            syn.render (L.data(), R.data(), 512);
        });
        say ("1500 notes on and off", seen);
        CHECK (seen.audioClean());
        CHECK (seen.heapExplained());
        const int delivered = mock->lastBlockEvents;
#if defined(PRV_COUNT_LOCKS)
        {
            // planted: one kept on the audio path; one made and given back there (the heap can look the same after, so the heap alone would miss it);
            // one kept by another thread meanwhile (the false failure); and growth nobody is seen asking for
            static void* volatile kept = nullptr; static void* volatile other = nullptr;
            std::atomic<int> go { 0 };
            std::thread t ([&] { while (go.load() == 0) std::this_thread::yield(); other = std::malloc (4096); go = 2; while (go.load() != 3) std::this_thread::yield(); });
            const auto leak = watch ([&] { kept = std::malloc (128); });
            const auto balanced = watch ([&] { void* volatile p = std::malloc (128); std::free (p); });
            const auto timer = watch ([&] { syn.render (L.data(), R.data(), 512); }, [&] { go = 1; while (go.load() != 2) std::this_thread::yield(); });
            void* volatile hidden = nullptr;
            const auto unseen = watch ([] {}, [&] { hidden = __libc_malloc (8192); });
            go = 3; t.join();
            std::printf ("     planted: kept on the audio path %s; made and given back there %s; another thread's %ld bytes not blamed on it %s; growth nobody asked for %s\n",
                         leak.audioClean() ? "MISSED" : "caught", balanced.audioClean() ? "MISSED" : "caught", timer.grew, timer.audioClean() && timer.heapExplained() && timer.grew >= 4096 ? "right" : "WRONG",
                         unseen.heapExplained() ? "MISSED" : "caught");
            CHECK (! leak.audioClean() && ! balanced.audioClean());
            CHECK (timer.audioClean() && timer.heapExplained() && timer.grew >= 4096);
            CHECK (! unseen.heapExplained());
            std::free (kept); std::free (other); __libc_free (hidden);
        }
#endif
        int stuck = 0; for (int k = 0; k < 128; ++k) if (mock->on[k] > mock->off[k]) ++stuck;
        std::printf ("     %d events delivered, %u dropped, %d notes left on\n", delivered, syn.droppedMidi(), stuck);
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
            for (int k = 0; k < prv::kLegacyInserts; ++k)   // (the three each track had when this test was written: its reference unchanged)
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

    // (Private Beta 2, reliability) the crash flag is per build too: one build's crash is offered by that build only, and
    // the other build's session - starting, autosaving, quitting - leaves it where it is
    std::printf ("== COEXIST-RECOVERY: a crashed Beta 2 session is offered by Beta 2 only; Beta 1 running meanwhile leaves it alone\n");
    {
        const auto root = juce::File::createTempFile ("coexist-rec"); root.createDirectory();
        const auto base = root.getChildFile ("Autosave"), b2 = base.getChildFile ("beta.2");
        prv::Song s1, s2; s1.name = "BETA ONE SONG"; s2.name = "BETA TWO SONG";
        CHECK (prv::writeAutosave (s1, "/songs/one.prv", base, "S-ONE", nullptr));            // (Beta 1 closed cleanly: no flag)
        CHECK (prv::writeAutosave (s2, "/songs/two.prv", b2, "S-TWO", nullptr));              // (Beta 2 crashed: its flag stays)
        b2.getChildFile ("running.flag").replaceWithText ("S-TWO");
        {
            prv::Autosave one (*proc, base);
            const bool offered = one.startSession();
            proc->history.markChanged();
            one.tick (true); one.waitForIt();                                                   // (Beta 1 autosaves meanwhile)
            one.endSession();
            CHECK (! offered && one.savesMade() == 1);
        }
        prv::Autosave two (*proc, b2);
        const bool crashed = two.startSession();
        const auto c = two.candidates();
        prv::Song back; juce::String e; juce::StringArray n;
        const bool loads = ! c.empty() && prv::loadSongFile (c[0].file, back, e, n) && back.name == "BETA TWO SONG";
        std::printf ("     Beta 1 started, autosaved and quit: offered nothing; Beta 2 then: crash found %d, %zu offered (\"%s\"), loads %d\n",
                     (int) crashed, c.size(), c.empty() ? "" : prv::recoveryLabel (c[0]).toRawUTF8(), (int) loads);
        CHECK (crashed && c.size() == 1 && c[0].from == "/songs/two.prv" && loads);
        two.endSession();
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

        // (Beta 3.1, PF-019) AUTOSAVE OFF: nothing is written however long it is; what was offered for recovery is still
        // there; switched on again, the next tick writes
        as.enabled = false;
        proc->history.markChanged();
        t += 500000.0;
        CHECK (! as.tick());
        CHECK (as.candidates().size() == offered.size() && dir.getChildFile ("running.flag").existsAsFile());
        as.enabled = true;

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

    // (Private Beta 2, reliability: CHOP-TRANSPORT) CHOPPAGE hosted as the song's instrument while the song's transport and
    // tempo move under it: song tempo commands (Fxx) mid-play, the message thread starting, stopping, jumping (song and
    // block play, mid-block) and changing the tempo and speed as the settings page does, host blocks of varying size.
    // CHOPPAGE follows the song through HostPlayHead (PR-AUD-019 / -022). Pass: no crash, every sample finite, levels
    // bounded, and it plays. Observation only.
    std::printf ("== CHOP-TRANSPORT: CHOPPAGE in a playing song - starts, stops, jumps and tempo changes, from the song and the editor\n");
    {
        std::vector<uint8_t> demo;
        {
            ChoppageProcessor c; c.loadDemo (0);
            for (int k = 0; k < 2000 && c.isBusy(); ++k) juce::Thread::sleep (2);
            juce::MemoryBlock mb; c.getStateInformation (mb);
            demo.assign ((const uint8_t*) mb.getData(), (const uint8_t*) mb.getData() + mb.getSize());
        }
        prv::Song s; s.numTracks = 4; s.tempo = 170; s.speed = 6;
        auto& ch = s.instruments[0]; ch.plugin = true; ch.pluginKey = prv::kChoppageKey; ch.pluginName = "CHOPPAGE"; ch.name = "CHOPPAGE"; ch.pluginState = demo;
        s.blocks.assign (2, prv::Block {});
        for (int b = 0; b < 2; ++b)
        {
            auto& bl = s.blocks[(size_t) b]; bl.lines = 64;
            bl.at (0, 0) = prv::Cell { 37, 1, 0, 0 };
            bl.at (40, 0) = prv::Cell { 37, 1, 0, 0 };
            bl.at (16, 1) = prv::Cell { 0, 0, 0xF, b == 0 ? (uint8_t) 0x5A : (uint8_t) 0x8C };   // (90 / 140 BPM)
            bl.at (48, 1) = prv::Cell { 0, 0, 0xF, b == 0 ? (uint8_t) 0xC8 : (uint8_t) 0xAA };   // (200 / 170 BPM)
        }
        s.sequence = { 0, 1, 0, 1 };
        proc->replaceSong (std::move (s));
        for (int k = 0; k < 40; ++k) juce::Thread::sleep (10);   // (it loads its break on its own thread)
        const bool loaded = proc->pluginLoadedInstrument (0);
        proc->withLock ([&] { proc->player.playSong (0, 0); });
        uint32_t rng = 4242;
        auto rnd = [&] (int n) { rng = rng * 1664525u + 1013904223u; return (int) ((rng >> 8) % (uint32_t) n); };
        bool finite = true; float peak = 0; double energy = 0; int actions = 0;
        juce::AudioBuffer<float> buf (2, 2048); juce::MidiBuffer midi;
        for (int blk = 0; blk < 1600; ++blk)
        {
            if (blk % 25 == 24)
            {
                ++actions;
                const int what = rnd (7);
                proc->withLock ([&]
                {
                    if (what == 0) proc->player.playSong (rnd (4), rnd (64));
                    else if (what == 1) proc->player.playBlock (rnd (2), rnd (64));
                    else if (what == 2) proc->player.stop();
                    else if (what == 3) proc->song.tempo = 60 + rnd (200);    // (the settings page's TEMPO)
                    else if (what == 4) proc->song.speed = 2 + rnd (10);      // (and SPEED)
                    else if (what == 5) proc->player.playSong (0, 48);
                    else proc->player.playSong (rnd (4), 0);
                });
            }
            const int n = 16 + rnd (2000);
            buf.setSize (2, n, false, false, true); buf.clear();
            proc->processBlock (buf, midi);
            for (int c = 0; c < 2; ++c)
                for (int k = 0; k < n; ++k)
                {
                    const float v = buf.getSample (c, k);
                    if (! std::isfinite (v)) finite = false;
                    else { peak = std::max (peak, std::abs (v)); energy += (double) v * v; }
                }
        }
        proc->withLock ([&] { proc->player.stop(); proc->song.tempo = 125; proc->song.speed = 6; });
        std::printf ("     CHOPPAGE loaded %d; %d transport / tempo actions; finite %d, peak %.3f, energy %.1f\n", (int) loaded, actions, (int) finite, peak, energy);
        CHECK (loaded && finite && peak < 4.0f && energy > 1.0);
    }

    // (Private Beta 2, reliability: LAT-HOST) the engine tests line effects up with stand-in Effect objects; this goes
    // through the real host: a plug-in format, the scan list, PluginHost::create / createSynth and their wrappers, whose
    // latency() is the plug-in's own getLatencySamples(), read every block
    std::printf ("== LAT-HOST: plug-in delay compensation through the real plug-in host (reported, followed when it changes)\n");
    {
        prv::PluginHost host;
        addMocks (host);
        const std::string fxKey = prv::PluginHost::keyFor (mockDesc ("MOCKLATEFX", false)), synKey = prv::PluginHost::keyFor (mockDesc ("MOCKLATESYN", true));
        // tracks 1-4; instrument 1 a short click (a one-shot), instrument 2 the late plug-in instrument
        auto makeSong = [&] (bool fxOnTrack1, bool synthLoaded, bool clickNote, bool synthNote)
        {
            prv::Song s; s.numTracks = 4;
            auto& c = s.instruments[0]; c.name = "CLICK"; c.volume = 64; c.data.assign (2000, 0);
            for (int k = 0; k < 300; ++k) c.data[(size_t) k] = 6000;
            for (auto& r : s.mixer.ret) for (auto& x : r.inserts) x.type = prv::FxType::None;   // (no reverb smearing the onset)
            if (fxOnTrack1) { auto& sl = s.mixer.ch[0].inserts[0]; sl.type = prv::FxType::Plugin; sl.pluginKey = fxKey; sl.pluginName = "MOCKLATEFX"; }
            if (synthLoaded) { auto& in = s.instruments[1]; in.plugin = true; in.pluginKey = synKey; in.pluginName = "MOCKLATESYN"; in.name = "LATE"; }
            if (clickNote) s.blocks[0].at (0, 1) = prv::Cell { 37, 1, 0, 0 };   // (track 2: no plug-in of its own)
            if (synthNote) s.blocks[0].at (0, 2) = prv::Cell { 37, 2, 0, 0 };
            s.sequence = { 0 };
            return s;
        };
        struct Run { std::unique_ptr<prv::Song> song; std::unique_ptr<prv::Player> p; };
        auto start = [&] (prv::Song s)
        {
            Run r { std::make_unique<prv::Song> (std::move (s)), std::make_unique<prv::Player>() };
            auto& p = *r.p;
            p.setSampleRate (48000); p.setSong (r.song.get());
            p.options.model = prv::PaulaOptions::Model::Clean;
            p.mixer().pluginFactory = [&host] (int, const prv::FxSlot& sl, double sr) { return host.create (-1, sl, sr); };
            p.synths().factory = [&host] (int i, const prv::Instrument& in, double sr) { return host.createSynth (i, in, sr); };
            p.synths().syncNow (*r.song, 48000);
            p.mixer().syncEffectsNow (r.song->mixer);
            p.playBlock (0);
            return r;
        };
        auto onset = [] (prv::Player& p, int n)
        {
            std::vector<float> L (512), R (512);
            for (int a = 0; a < n; a += 512)
            {
                p.render (L.data(), R.data(), 512);
                for (int i = 0; i < 512; ++i) if (std::abs (L[(size_t) i]) > 1e-3f) return a + i;
            }
            return -1;
        };
        auto plain = start (makeSong (false, false, true, false));
        const int base = onset (*plain.p, 8192);
        auto withFx = start (makeSong (true, false, true, false));
        const int fxAt = onset (*withFx.p, 8192);
        auto* pe = dynamic_cast<prv::PluginEffect*> (withFx.p->mixer().effectAt (prv::trackSlot (0, 0)));
        std::printf ("     click alone at %d; with a 100-sample plug-in on track 1 the click on track 2 at %d; reported %d (track 1 %d); wrapper says %d\n",
                     base, fxAt, withFx.p->latencySamples(), withFx.p->mixer().trackLatency (0), pe != nullptr ? pe->latency() : -1);
        CHECK (pe != nullptr && pe->latency() == 100);
        CHECK (base >= 0 && fxAt - base == 100 && withFx.p->latencySamples() == 100 && withFx.p->mixer().trackLatency (0) == 100);
        // the plug-in changes its latency while the song plays (a lookahead switched on): followed from the next block
        if (pe != nullptr)
        {
            pe->instance().setLatencySamples (300);
            std::vector<float> L (512), R (512);
            for (int k = 0; k < 16; ++k) withFx.p->render (L.data(), R.data(), 512);   // (the first click's tail goes)
            const int reported = withFx.p->latencySamples();
            withFx.p->playBlock (0);
            const int again = onset (*withFx.p, 8192);
            std::printf ("     latency changed to 300 while playing: reported %d; the click on track 2 now at %d\n", reported, again);
            CHECK (reported == 300 && again - base == 300);
            // past what compensation can delay: still clamped, but counted for the DIAGNOSTICS warning (PR-AUD-008)
            pe->instance().setLatencySamples (prv::MixerEngine::kMaxSlotDelay + 1);
            withFx.p->render (L.data(), R.data(), 512);
            std::printf ("     latency %d: over-limit count %d, worst %d\n", prv::MixerEngine::kMaxSlotDelay + 1, withFx.p->latencyOverLimit(), withFx.p->latencyOverLimitWorst());
            CHECK (withFx.p->latencyOverLimit() >= 1 && withFx.p->latencyOverLimitWorst() == prv::MixerEngine::kMaxSlotDelay + 1);
            CHECK (! prv::latencyWarningText (withFx.p->latencyOverLimit(), withFx.p->latencyOverLimitWorst(), 48000).empty());
        }
        // a late plug-in instrument (64): the samples wait for it, and its own sound lines up with them
        auto clickSyn = start (makeSong (false, true, true, false));
        const int clickAt = onset (*clickSyn.p, 8192);
        auto synOnly = start (makeSong (false, true, false, true));
        const int synAt = onset (*synOnly.p, 8192);
        auto* ps = dynamic_cast<prv::PluginSynthImpl*> (clickSyn.p->synths().at (1));
        std::printf ("     a 64-sample plug-in instrument loaded: the click at %d (alone %d), the instrument's own note at %d; wrapper says %d\n",
                     clickAt, base, synAt, ps != nullptr ? ps->latency() : -1);
        CHECK (ps != nullptr && ps->latency() == 64);
        // (the click's own first sample over the threshold is `base` into its note; the instrument's step is at its note-on)
        CHECK (clickAt - base == 64 && synAt == clickAt - base);
    }

    // (Private Beta 2, reliability: UNDO-PLUG) a VST3 / AU instrument's own settings through UNDO and REDO, on the real
    // processor and history: a tweak in its window (the step PluginUndoWatch records), and the instrument replaced by
    // another plug-in (SynthPage::choose: settings captured first) - both undone and redone
    std::printf ("== UNDO-PLUG: a plug-in instrument's own settings come back with UNDO / REDO\n");
    {
        proc->withLock ([&] { proc->player.stop(); });
        addMocks (proc->pluginHost);
        const std::string stateKey = prv::PluginHost::keyFor (mockDesc ("MOCKSTATESYN", true)), lateKey = prv::PluginHost::keyFor (mockDesc ("MOCKLATESYN", true));
        const int i = 5;
        auto mockAt = [&] { auto* s = proc->synthAt (i); return s != nullptr ? dynamic_cast<MockStateSyn*> (&s->instance()) : nullptr; };
        auto choose = [&] (const std::string& key, const char* name)   // (as SynthPage::choose)
        {
            proc->capturePluginStates();
            proc->history.instrument (i, juce::String ("PLUG-IN INSTRUMENT ") + name);
            proc->withLock ([&] { auto& in = proc->song.instruments[(size_t) i]; in = prv::Instrument {}; in.plugin = true; in.pluginKey = key; in.pluginName = name; in.name = name; });
            proc->updateMixerEffects();
        };
        proc->history.clear();
        choose (stateKey, "MOCKSTATESYN");
        CHECK (mockAt() != nullptr && mockAt()->value == 0.25f);
        if (mockAt() != nullptr)
        {
            // 1. a tweak in the plug-in's own window: its settings from before become the undo step
            auto before = proc->synthAt (i)->state();
            mockAt()->value = 0.8f;
            proc->history.pluginState (false, i, std::move (before), "MOCKSTATESYN: PLUG-IN SETTINGS");
            const bool u1 = proc->history.undo(); const float afterUndo = mockAt()->value;
            const bool r1 = proc->history.redo(); const float afterRedo = mockAt()->value;
            std::printf ("     a tweak 0.25 -> 0.80: undo %.2f, redo %.2f\n", afterUndo, afterRedo);
            CHECK (u1 && afterUndo == 0.25f && r1 && afterRedo == 0.8f);
            // 2. replaced by another plug-in instrument, then undone: the same plug-in, with its settings as they were
            choose (lateKey, "MOCKLATESYN");
            const bool replaced = mockAt() == nullptr && proc->synthAt (i) != nullptr;
            const bool u2 = proc->history.undo(); const float back = mockAt() != nullptr ? mockAt()->value : -1.0f;
            const bool r2 = proc->history.redo(); const bool gone = mockAt() == nullptr && proc->synthAt (i) != nullptr;
            const bool u3 = proc->history.undo(); const float backAgain = mockAt() != nullptr ? mockAt()->value : -1.0f;
            std::printf ("     replaced by another plug-in %d; undo -> %.2f; redo -> replaced again %d; undo -> %.2f\n", (int) replaced, back, (int) gone, backAgain);
            CHECK (replaced && u2 && back == 0.8f && r2 && gone && u3 && backAgain == 0.8f);
            // 3. and the earlier tweak's step still applies, to the instance that came back
            const bool u4 = proc->history.undo(); const float first = mockAt() != nullptr ? mockAt()->value : -1.0f;
            std::printf ("     undo once more (the tweak) -> %.2f\n", first);
            CHECK (u4 && first == 0.25f);
            // 4. the song saved now holds what the plug-in holds (capturePluginStates before saving)
            mockAt()->value = 0.4f;
            proc->capturePluginStates();
            const auto& st = proc->song.instruments[(size_t) i].pluginState;
            float saved = -1.0f; if (st.size() == 8) std::memcpy (&saved, st.data() + 4, 4);
            CHECK (saved == 0.4f);
        }
        proc->history.clear();
        proc->withLock ([&] { proc->song.instruments[(size_t) i] = prv::Instrument {}; });
        proc->updateMixerEffects();
    }

    proc->releaseResources();
    std::printf (failures == 0 ? "\nALL PASSED\n" : "\n%d FAILED\n", failures);
    return failures == 0 ? 0 : 1;
}
