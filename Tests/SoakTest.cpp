// Paula's Revenge - real-time and long-duration soak (Private Beta 1, sections 9 and 14; PR-AUD-001)
//
//   prv_soak_test MINUTES [OUT_DIR]   (not in ctest: it runs in real time)
//
// The JUNGLE 170 beta fixture (Tests/data/beta_fixtures) plays through the real audio processor on an audio thread paced in
// real time (128-sample blocks at 48 kHz: 2.667 ms each), while the "message thread" edits it the way a person does -
// pattern cells, instrument and mixer settings, undo steps, transport jumps, plug-in state capture - and the autosave
// writes every 30 s (its own thread, as in the app). Each minute it records, from DIAGNOSTICS (the app's own
// measurement in processBlock) and from the process:
//   blocks, deadline misses (a block took longer than its budget), close calls (> 80 %), processing time p50 / p99 / max,
//   lock-wait histogram and the longest wait, the longest message-thread lock holds (where from), non-finite output,
//   resident memory, autosaves written / failed, edits made.
// Exit 1 on: non-finite output, a failed autosave, a crash (by not finishing), or resident memory growing by more than
// 64 MB after the first minute (a leak at this edit rate would show far beyond that).
#include <JuceHeader.h>
#include "../Source/PluginProcessor.h"
#include "../Source/SongFile.h"
#include "../Source/AutosaveFile.h"
#include "../Source/Diagnostics.h"
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <random>
#include <mutex>
#include <thread>
#if JUCE_LINUX || JUCE_MAC
 #include <time.h>
#endif
#if JUCE_LINUX
 #include <unistd.h>
#elif JUCE_MAC
 #include <mach/mach.h>
#endif

#if JUCE_LINUX
 #include <csignal>
 #include <execinfo.h>
 #include <sys/resource.h>
 #include <sys/syscall.h>
// ---------------------------------------------------------------------------- (PRV_SOAK_PROFILE=1, Linux) where a slow block's time goes
// A high-resolution timer aimed at the audio thread fires every 100 µs (wall clock) and records the call stack into a
// preallocated ring; after each block the stacks taken during it are kept only if the block went over budget (plus a 1-in-2000
// sample of ordinary blocks, as the baseline). getrusage per block adds page faults and context switches. Nothing in the
// application changes; the harness only observes.
namespace soakprof
{
    constexpr int kDepth = 20, kRing = 4096;
    struct Sample { long block; int n; void* pc[kDepth]; };
    static Sample ring[kRing];
    static std::atomic<int> head { 0 };
    static std::atomic<long> currentBlock { -1 };
    static void onTick (int)
    {
        const int i = head.fetch_add (1) % kRing;
        ring[i].block = currentBlock.load (std::memory_order_relaxed);
        ring[i].n = backtrace (ring[i].pc, kDepth);
    }
    static timer_t timer;
    static void startOnThisThread()
    {
        void* warm[4]; backtrace (warm, 4);   // (loads the unwinder before the first signal: no allocation inside the handler)
        struct sigaction sa {}; sa.sa_handler = onTick; sa.sa_flags = SA_RESTART; sigaction (SIGPROF, &sa, nullptr);
        sigevent ev {}; ev.sigev_notify = SIGEV_THREAD_ID; ev.sigev_signo = SIGPROF;
        ev._sigev_un._tid = (pid_t) syscall (SYS_gettid);
        timer_create (CLOCK_MONOTONIC, &ev, &timer);   // (a CPU-time timer only fires at the scheduler tick: too coarse)
        itimerspec it {}; it.it_interval.tv_nsec = 100000; it.it_value.tv_nsec = 100000;
        timer_settime (timer, 0, &it, nullptr);
    }
    static void stop() { itimerspec it {}; timer_settime (timer, 0, &it, nullptr); }
    struct Kept { long block; double cpu, wall; long minflt, majflt, nivcsw, nvcsw; bool slow; std::vector<std::vector<void*>> stacks; double calBefore = 0, calAfter = 0; };
    // a fixed piece of arithmetic (the same instructions every time), timed just before and just after each block: if a slow
    // block's neighbours are slow too, the processor itself was slower then; if they are normal, the block had more work
    static double calibrate()
    {
        const auto t0 = std::chrono::steady_clock::now();
        volatile double x = 1.0;
        for (int i = 0; i < 4000; ++i) x = x * 1.0000001 + 0.5;
        return std::chrono::duration<double, std::micro> (std::chrono::steady_clock::now() - t0).count();
    }
    static std::vector<float> calAll;   // every block's "before" figure (for the median)
    static std::vector<Kept> kept;
    static int scan = 0;   // ring index already looked at
    static void endBlock (long block, double cpu, double wall, const rusage& r0, const rusage& r1, bool slow, bool baseline, double calB, double calA)
    {
        const int h = head.load();
        if (calAll.size() < calAll.capacity()) calAll.push_back ((float) calB);
        if (slow || baseline)
        {
            Kept k { block, cpu, wall, r1.ru_minflt - r0.ru_minflt, r1.ru_majflt - r0.ru_majflt, r1.ru_nivcsw - r0.ru_nivcsw, r1.ru_nvcsw - r0.ru_nvcsw, slow, {}, calB, calA };
            for (int i = std::max (scan, h - kRing); i < h; ++i)
                if (ring[i % kRing].block == block) k.stacks.emplace_back (ring[i % kRing].pc, ring[i % kRing].pc + ring[i % kRing].n);
            if (kept.size() < 4000) kept.push_back (std::move (k));
        }
        scan = h;
    }
}
#endif

using Clock = std::chrono::steady_clock;
static long rssKb()   // resident memory (0 where not measured: Windows)
{
#if JUCE_LINUX
    std::ifstream f ("/proc/self/statm"); long pages = 0, rss = 0; f >> pages >> rss;
    return rss * (long) (sysconf (_SC_PAGESIZE) / 1024);
#elif JUCE_MAC
    mach_task_basic_info info {}; mach_msg_type_number_t n = MACH_TASK_BASIC_INFO_COUNT;
    return task_info (mach_task_self(), MACH_TASK_BASIC_INFO, (task_info_t) &info, &n) == KERN_SUCCESS ? (long) (info.resident_size / 1024) : 0;
#else
    return 0;
#endif
}
// this thread's CPU time in µs (Windows: wall time - the CPU / pre-emption split is not made there)
static double threadCpuUs()
{
#if JUCE_LINUX || JUCE_MAC
    timespec t; clock_gettime (CLOCK_THREAD_CPUTIME_ID, &t); return (double) t.tv_sec * 1e6 + (double) t.tv_nsec / 1e3;
#else
    return juce::Time::getMillisecondCounterHiRes() * 1e3;
#endif
}
// the message loop for a while (where JUCE allows running it; otherwise just the wait)
static void pumpMessages (int ms)
{
#if JUCE_MODAL_LOOPS_PERMITTED
    juce::MessageManager::getInstance()->runDispatchLoopUntil (ms);
#else
    juce::Thread::sleep (ms);
#endif
}

// PRV_SOAK_REPLAY=EDITS: one thread, no pacing - an edit, then 19 blocks (50 ms), measured in thread CPU time. A block over its
// budget is reported with where the song was and the notes on that line (what started in it) - to find what costs the time.
static int replay (PaulaProcessor& proc, int edits, double rate, int block)
{
    std::mt19937 rng (1234);
    juce::AudioBuffer<float> buf (2, block); juce::MidiBuffer midi;
    const double budget = 1e6 * block / rate;
    int slow = 0; long n = 0;
    auto cpuNow = [] { return threadCpuUs(); };
    for (int e = 0; e < edits; ++e)
    {
        const int kind = (int) (rng() % 10);
        const int blk = (int) (rng() % proc.song.blocks.size()), line = (int) (rng() % 64), trk = (int) (rng() % 8);
        std::string what;
        if (kind < 5)
        {
            proc.history.block (blk, "EDIT", true);
            int nn = 0, ins = 0;
            proc.withLock ([&] { auto& c = proc.song.blocks[(size_t) blk].at (line, trk); c.note = (uint8_t) (rng() % 3 ? 25 + rng() % 36 : 0); c.instr = (uint8_t) (1 + rng() % 4); nn = c.note; ins = c.instr; });
            what = "cell b" + std::to_string (blk) + " l" + std::to_string (line) + " t" + std::to_string (trk) + " note " + std::to_string (nn) + " ins " + std::to_string (ins);
        }
        else if (kind < 7)
        {
            proc.history.mixer ("MIXER", true);
            proc.withLock ([&] { auto& sl = proc.song.mixer.ch[trk].inserts[0]; if (sl.type != prv::FxType::None) sl.p[rng() % 6] = (float) (rng() % 100) / 100.0f; proc.song.mixer.ch[trk].volumeDb = -(float) (rng() % 12); });
            what = "mixer t" + std::to_string (trk);
        }
        else if (kind < 8)
        {
            proc.history.instrument (0, "VOLUME", true);
            proc.withLock ([&] { proc.song.instruments[0].volume = 32 + (int) (rng() % 32); });
            what = "instrument volume";
        }
        else if (kind < 9 && rng() % 20 == 0) { proc.withLock ([&] { proc.player.playSong ((int) (rng() % proc.song.sequence.size()), 0); }); what = "jump"; }
        else if (rng() % 50 == 0) { proc.history.undo(); what = "undo"; }
        pumpMessages (1);
        for (int k = 0; k < 19; ++k, ++n)
        {
            buf.clear();
            const double c0 = cpuNow();
            proc.processBlock (buf, midi);
            const double c = cpuNow() - c0;
            if (c > budget)
            {
                ++slow;
                const int sb = proc.player.uiBlock.load(), ln = proc.player.uiLine.load();
                std::string cells;
                if (sb >= 0 && sb < (int) proc.song.blocks.size())
                    for (int t = 0; t < 8; ++t) { const auto& cc = proc.song.blocks[(size_t) sb].at (std::min (ln, proc.song.blocks[(size_t) sb].lines - 1), t);
                        if (cc.note) cells += " t" + std::to_string (t) + ":" + std::to_string (cc.note) + "/i" + std::to_string (cc.instr) + (cc.cmd ? "/c" + std::to_string (cc.cmd) + "." + std::to_string (cc.param) : ""); }
                std::printf ("block %ld (edit %d, %d blocks after it: %s): %.0f us CPU; at block %d line %d:%s\n", n, e, k, what.c_str(), c, sb, ln, cells.c_str());
            }
        }
    }
    std::printf ("replay: %d edits, %ld blocks, %d over %.0f us in CPU time\n", edits, n, slow, budget);
    return 0;
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    const int minutes = argc > 1 ? std::max (1, std::atoi (argv[1])) : 60;
    const juce::File out (argc > 2 ? argv[2] : "/tmp/prv-soak");
    out.createDirectory();
    const juce::File fixture = juce::File (__FILE__).getParentDirectory().getChildFile ("data/beta_fixtures/JUNGLE 170.prv");
    prv::Song song; juce::String err; juce::StringArray notes;
    if (! prv::loadSongFile (fixture, song, err, notes)) { std::printf ("can't load %s: %s\n", fixture.getFullPathName().toRawUTF8(), err.toRawUTF8()); return 2; }

    const double rate = 48000; const int block = 128;
    PaulaProcessor proc;
    proc.setRateAndBufferSizeDetails (rate, block);
    proc.prepareToPlay (rate, block);
    proc.replaceSong (std::move (song));
    juce::Thread::sleep (500);
    proc.withLock ([&] { proc.player.playSong (0, 0); proc.player.setLineLoop (-1, 0, 0); });

    // PRV_SOAK_MIDI=N: N MIDI note events into every block as well (a keyboard / controller hammering the jam input)
    const int midiLoad = std::getenv ("PRV_SOAK_MIDI") ? std::max (0, std::atoi (std::getenv ("PRV_SOAK_MIDI"))) : 0;
    if (const char* r = std::getenv ("PRV_SOAK_REPLAY")) return replay (proc, std::atoi (r), rate, block);
    std::atomic<bool> stop { false }, nonFinite { false };
    // (what the person last did, for blocks that took longer than their budget in CPU time - engine cost, not pre-emption)
    std::atomic<int> lastEdit { -1 }; std::atomic<long> lastEditBlock { 0 };
    struct Slow { long block; double wall, cpu; int edit; long sinceEdit; };
    Slow slow[256]; std::atomic<int> nSlow { 0 };
    std::atomic<long> blocks { 0 };
    std::vector<double> took, cpuTook; took.reserve (1 << 24); cpuTook.reserve (1 << 24);   // (reserved up front: 4 h at 375 blocks/s fits; no reallocation under the reader)   // (the audio thread's own processing times, µs; read only after it stops)
    std::vector<int> minuteMark;
    std::thread audio ([&]
    {
        juce::AudioBuffer<float> buf (2, block); juce::MidiBuffer midi;
        const auto period = std::chrono::nanoseconds ((long long) (1e9 * block / rate));
        auto next = Clock::now();
       #if JUCE_LINUX
        const bool profile = std::getenv ("PRV_SOAK_PROFILE") != nullptr;
        if (profile) { soakprof::calAll.reserve (1 << 23); soakprof::startOnThisThread(); }
        double calB = 0;
       #endif
        while (! stop.load())
        {
            buf.clear(); midi.clear();
            for (int e = 0; e < midiLoad; ++e)
            {
                const int nn = 36 + (int) ((blocks.load() * 7 + e * 5) % 32);
                midi.addEvent (e % 2 ? juce::MidiMessage::noteOff (1, nn) : juce::MidiMessage::noteOn (1, nn, (juce::uint8) 100), (e * block) / std::max (1, midiLoad));
            }
           #if JUCE_LINUX
            rusage r0 {}, r1 {};
            if (profile) { calB = soakprof::calibrate(); getrusage (RUSAGE_THREAD, &r0); soakprof::currentBlock = blocks.load(); }
           #endif
            const double c0 = threadCpuUs();
            const auto t0 = Clock::now();
            proc.processBlock (buf, midi);
            const double wall = std::chrono::duration<double, std::micro> (Clock::now() - t0).count();
            const double cpu = threadCpuUs() - c0;
           #if JUCE_LINUX
            if (profile)
            {
                soakprof::currentBlock = -1;
                getrusage (RUSAGE_THREAD, &r1);
                const double calA = soakprof::calibrate();
                soakprof::endBlock (blocks.load(), cpu, wall, r0, r1, cpu > 1e6 * block / rate, blocks.load() % 2000 == 0, calB, calA);
            }
           #endif
            took.push_back (wall); cpuTook.push_back (cpu);
            if (cpu > 1e6 * block / rate && nSlow.load() < 256)
            { const int k = nSlow.load(); slow[k] = { blocks.load(), wall, cpu, lastEdit.load(), blocks.load() - lastEditBlock.load() }; nSlow = k + 1; }
            for (int c = 0; c < 2; ++c) for (int i = 0; i < block; ++i) if (! std::isfinite (buf.getSample (c, i))) nonFinite = true;
            ++blocks;
            next += period;
            std::this_thread::sleep_until (next);   // (real time: as a sound card would ask)
            if (Clock::now() > next + period * 8) next = Clock::now();   // (after a long stall, don't race to catch up)
        }
    });

    // the autosave: every 30 s, on its own thread, from a copy taken without the lock (as Autosave.h does)
    std::atomic<int> autosaves { 0 }, autosaveFails { 0 };
    const auto asDir = out.getChildFile ("autosave");
    // (the copy is taken on this thread - the message thread, which owns the song - when one is due, and written on the saver's)
    std::mutex copyLock; std::shared_ptr<prv::Song> pending; std::atomic<bool> due { false };
    std::thread saver ([&]
    {
        int waited = 0;
        while (! stop.load())
        {
            std::this_thread::sleep_for (std::chrono::milliseconds (250));
            std::shared_ptr<prv::Song> copy;
            { std::lock_guard<std::mutex> g (copyLock); copy.swap (pending); }
            if (copy) { if (prv::writeAutosave (*copy, "soak.prv", asDir, "SOAK", nullptr)) ++autosaves; else ++autosaveFails; }
            if ((waited += 250) >= 30000) { waited = 0; due = true; }
        }
    });
    auto takeCopyIfDue = [&]
    {
        if (! due.exchange (false)) return;
        proc.capturePluginStates();
        auto c = std::make_shared<prv::Song> (proc.song);
        std::lock_guard<std::mutex> g (copyLock); pending = std::move (c);
    };

    // the person: edits at about 20 a second, the way the GUI makes them (withLock, then an undo step)
    std::mt19937 rng (1234);
    const bool noEdit = std::getenv ("PRV_SOAK_NOEDIT") != nullptr;
    long edits = 0;
    std::ofstream csv (out.getChildFile ("soak_minutes.csv").getFullPathName().toStdString());
    csv << "minute,blocks,deadline_misses,close_calls,p50_us,p99_us,max_us,cpu_p99_us,cpu_max_us,over_budget_wall,over_budget_cpu,lock_waits_over_1ms,max_lock_wait_ms,cum_wait_lt_0.01ms,cum_wait_0.01_0.05,cum_wait_0.05_0.1,cum_wait_0.1_0.25,cum_wait_0.25_0.5,cum_wait_0.5_1,cum_wait_1_5,cum_wait_over_5,rss_mb,autosaves,autosave_fails,edits\n";
    const long rss0 = rssKb();
    long rssAfter1 = 0, rssMax = 0;
    size_t tookFrom = 0, cpuFrom = 0;
    const auto start = Clock::now();
    for (int m = 1; m <= minutes; ++m)
    {
        prv::Diagnostics::get().resetCounts();
        const auto until = start + std::chrono::minutes (m);
        while (Clock::now() < until)
        {
            // PRV_SOAK_NOEDIT=1: the same paced playback and autosave with no edits (a control: what the host alone does)
            const int kind = noEdit ? 99 : (int) (rng() % 10);
            const int blk = (int) (rng() % proc.song.blocks.size()), line = (int) (rng() % 64), trk = (int) (rng() % 8);
            auto mark = [&] (int what) { lastEdit = what; lastEditBlock = blocks.load(); };
            if (kind < 5)
            {
                mark (0);
                proc.history.block (blk, "EDIT", true);
                proc.withLock ([&] { auto& c = proc.song.blocks[(size_t) blk].at (line, trk); c.note = (uint8_t) (rng() % 3 ? 25 + rng() % 36 : 0); c.instr = (uint8_t) (1 + rng() % 4); });
            }
            else if (kind < 7)
            {
                mark (1);
                proc.history.mixer ("MIXER", true);
                proc.withLock ([&] { auto& s = proc.song.mixer.ch[trk].inserts[0]; if (s.type != prv::FxType::None) s.p[rng() % 6] = (float) (rng() % 100) / 100.0f; proc.song.mixer.ch[trk].volumeDb = -(float) (rng() % 12); });
            }
            else if (kind < 8)
            {
                mark (2);
                proc.history.instrument (0, "VOLUME", true);
                proc.withLock ([&] { proc.song.instruments[0].volume = 32 + (int) (rng() % 32); });
            }
            else if (kind < 9 && rng() % 20 == 0)
                mark (3), proc.withLock ([&] { proc.player.playSong ((int) (rng() % proc.song.sequence.size()), 0); });
            else if (! noEdit && rng() % 50 == 0)
                mark (4), proc.history.undo();
            ++edits;
            takeCopyIfDue();
            pumpMessages (50);   // (~20 edits a second; the message loop runs where JUCE allows it)
        }
        // the minute's figures (processing times from the audio thread's record up to now: read racily but only appended)
        const auto c = prv::Diagnostics::get().counts();
        const size_t upto = took.size();
        std::vector<double> t (took.begin() + (long) tookFrom, took.begin() + (long) upto); tookFrom = upto;
        std::vector<double> ct (cpuTook.begin() + (long) cpuFrom, cpuTook.begin() + (long) upto); cpuFrom = upto;
        const double budget = 1e6 * block / rate;
        int wallOver = 0, cpuOver = 0; for (size_t i = 0; i < t.size(); ++i) { wallOver += t[i] > budget; cpuOver += ct[i] > budget; }
        std::sort (t.begin(), t.end()); std::sort (ct.begin(), ct.end());
        auto pct = [&] (double q) { return t.empty() ? 0.0 : t[(size_t) std::min ((double) t.size() - 1, q * (double) t.size())]; };
        const long rss = rssKb(); if (m == 1) rssAfter1 = rss; rssMax = std::max (rssMax, rss);
        auto& d = prv::Diagnostics::get();
        csv << m << "," << c.blocks << "," << c.overruns << "," << c.close << "," << pct (0.5) << "," << pct (0.99) << "," << (t.empty() ? 0 : t.back()) << ","
            << (ct.empty() ? 0 : ct[(size_t) (0.99 * (double) ct.size())]) << "," << (ct.empty() ? 0 : ct.back()) << "," << wallOver << "," << cpuOver << ","
            << c.lockWaits << "," << c.maxLockMs;
        for (int b = 0; b < prv::Diagnostics::kWaitBuckets; ++b) csv << "," << d.waitCount (b);
        csv << "," << rss / 1024.0 << "," << autosaves.load() << "," << autosaveFails.load() << "," << edits << "\n";
        csv.flush();
        std::printf ("minute %d: %lld blocks, %lld deadline misses (%d over on CPU time), p99 %.0f us, max %.0f us (CPU max %.0f), max lock wait %.2f ms, rss %.1f MB, autosaves %d (%d failed), %ld edits\n",
                     m, (long long) c.blocks, (long long) c.overruns, cpuOver, pct (0.99), t.empty() ? 0.0 : t.back(), ct.empty() ? 0.0 : ct.back(), c.maxLockMs, rss / 1024.0, autosaves.load(), autosaveFails.load(), edits);
        std::fflush (stdout);
    }
    stop = true;
    audio.join(); saver.join();
   #if JUCE_LINUX
    if (std::getenv ("PRV_SOAK_PROFILE") != nullptr)
    {
        soakprof::stop();
        // raw stacks as "module(+offset) [address]" (symbolised afterwards with addr2line: tools/soak_symbolise.py)
        std::ofstream pf (out.getChildFile ("soak_profile.txt").getFullPathName().toStdString());
        std::vector<float> c = soakprof::calAll; std::sort (c.begin(), c.end());
        pf << "# calibration loop: median " << (c.empty() ? 0.0f : c[c.size() / 2]) << " us, p99 " << (c.empty() ? 0.0f : c[(size_t) (0.99 * (double) c.size())]) << " us over " << c.size() << " blocks\n";
        pf << "# block cpu_us wall_us minflt majflt nivcsw nvcsw slow samples cal_before_us cal_after_us\n";
        for (auto& k : soakprof::kept)
        {
            pf << "BLOCK " << k.block << " " << k.cpu << " " << k.wall << " " << k.minflt << " " << k.majflt << " " << k.nivcsw << " " << k.nvcsw << " " << (k.slow ? 1 : 0) << " " << k.stacks.size() << " " << k.calBefore << " " << k.calAfter << "\n";
            for (auto& st : k.stacks)
            {
                char** names = backtrace_symbols (st.data(), (int) st.size());
                pf << "STACK";
                for (size_t i = 0; i < st.size(); ++i) pf << " " << (names ? names[i] : "?");
                pf << "\n";
                std::free (names);
            }
        }
    }
   #endif
    // the blocks over budget in CPU time, with the last edit before them (0 pattern cell, 1 mixer, 2 instrument, 3 transport jump, 4 undo)
    {
        std::ofstream sl (out.getChildFile ("soak_slow_blocks.txt").getFullPathName().toStdString());
        sl << "block,wall_us,cpu_us,last_edit_kind,blocks_since_edit\n";
        for (int i = 0; i < nSlow.load(); ++i) sl << slow[i].block << "," << slow[i].wall << "," << slow[i].cpu << "," << slow[i].edit << "," << slow[i].sinceEdit << "\n";
        std::printf ("blocks over budget in CPU time: %d (soak_slow_blocks.txt)\n", nSlow.load());
    }
    // the longest message-thread lock holds of the whole run (where from)
    std::ofstream h (out.getChildFile ("soak_lock_holders.txt").getFullPathName().toStdString());
    h << "message-thread lock holds longer than " << prv::Diagnostics::kHoldReportMs << " ms (each with where it was taken):\n";
    if (prv::Diagnostics::get().holders().empty()) h << "none\n";
    for (const auto& x : prv::Diagnostics::get().holders()) h << x.file << ":" << x.line << " count " << x.count << " max " << x.maxMs << " ms total " << x.totalMs << " ms\n";
    // (the harness's own record of block times grows by 16 bytes a block - not the application's memory: taken off)
    const double harnessMb = (double) (took.size() + cpuTook.size()) * sizeof (double) / (1024.0 * 1024.0);
    const double growth = (rssMax - rssAfter1) / 1024.0 - harnessMb;
    uint32_t droppedMidi = 0;
    for (int i = 0; i < prv::kMaxInstruments; ++i) if (auto* sy = proc.synthAt (i)) droppedMidi += sy->droppedMidi();
    std::printf ("MIDI: %d events a block in; plug-in instrument queues dropped %u events (PR-AUD-009 queues)\n", midiLoad, droppedMidi);
    std::printf ("(harness timing record: %.1f MB, excluded from the growth figure)\n", harnessMb);
    std::printf ("\nsoak %d min: %ld blocks, %ld edits, %d autosaves (%d failed), non-finite %d, rss %.1f MB at start, %.1f after 1 min, max %.1f (growth %.1f MB)\n",
                 minutes, blocks.load(), edits, autosaves.load(), autosaveFails.load(), (int) nonFinite.load(), rss0 / 1024.0, rssAfter1 / 1024.0, rssMax / 1024.0, growth);
    const bool ok = ! nonFinite.load() && autosaveFails.load() == 0 && growth < 64.0 && (minutes < 1 || autosaves.load() > 0 || minutes == 0);
    std::printf ("%s\n", ok ? "SOAK PASSED" : "SOAK FAILED");
    return ok ? 0 : 1;
}
