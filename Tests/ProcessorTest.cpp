// Paula's Revenge - the audio processor's real-time contract (engineering audit PR-AUD-002, PR-AUD-016)
//
// Runs the real PaulaProcessor (no window): an oversized host block, and saving the state while the audio lock is held.
// Exit status 1 on any failure.
#include <JuceHeader.h>
#include "../Source/PluginProcessor.h"
#include "../Source/PluginHost.h"
#include "../Source/RadioHost.h"
#include "../Source/SongFile.h"
#include <cstdlib>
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
    proc->releaseResources();
    std::printf (failures == 0 ? "\nALL PASSED\n" : "\n%d FAILED\n", failures);
    return failures == 0 ? 0 : 1;
}
