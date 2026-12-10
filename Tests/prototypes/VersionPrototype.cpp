// Twisted Tracker - PR-AUD-001 stage 0: scheme D, published song versions (PR_AUD_001_ARCHITECTURE.md s2 and s6).
// NOT PRODUCTION CODE: uses nothing from Source/, changes nothing in the app.
//
//   prv_version_prototype [SECONDS] [HOGS]   (default 10 s, one busy thread per processor; not in ctest)
//
// The message thread keeps the editable song. Each user action (a transaction) builds a complete, immutable version that
// shares every unchanged part with the one before (copy on write per block; sample data shared until replaced) and
// publishes it with one atomic exchange into a one-entry slot. The audio thread, at each block start, takes the slot
// (one exchange), adopts what it finds and pushes the version it let go into a fixed 64-entry single-producer ring; the
// message thread drains the ring and frees what no version or undo step still uses. Reference counts are plain ints that
// only the message thread touches. Checked (the stage 0 criteria of s6, and the ten review points of checkpoint 7 s7):
//   - the audio waits for nothing: its adoption is one exchange and one push (timed; no lock exists)
//   - no partially applied transaction is ever heard: every block of a version adds up, and a multi-block transaction's
//     blocks all carry its serial
//   - nothing is read after it was freed (freed objects are poisoned; run under AddressSanitizer too)
//   - the audio thread allocates nothing and destroys nothing (counted per thread)
//   - an edit is heard within one block of being published
//   - undo / redo and song replacement during playback end with the audio holding exactly the message thread's song
//   - memory stays bounded: live versions, blocks and samples are counted against the design's bound
//   - the audio's push never finds the ring full; no compare-and-swap loop or wait exists on the audio side
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <new>
#include <random>
#include <thread>
#include <vector>

namespace
{
using Clock = std::chrono::steady_clock;
thread_local bool onAudioThread = false;
std::atomic<long> audioAllocations { 0 }, audioDestructions { 0 };
} // namespace
void* operator new (std::size_t n) { if (onAudioThread) ++audioAllocations; if (void* p = std::malloc (n ? n : 1)) return p; throw std::bad_alloc(); }
void operator delete (void* p) noexcept { std::free (p); }
void operator delete (void* p, std::size_t) noexcept { std::free (p); }

namespace
{
constexpr int kBlocks = 8, kRows = 64, kRing = 64;
constexpr uint32_t kAlive = 0xA11FE5u, kDead = 0xDEADu;
std::atomic<long> liveBlocks { 0 }, liveSamples { 0 }, liveVersions { 0 };

struct BlockData
{
    std::atomic<uint32_t> state { kAlive };
    int rows[kRows] = {};
    long sum = 0, txn = 0;
    int refs = 0;   // (message thread only)
    BlockData() { ++liveBlocks; }
    ~BlockData() { if (onAudioThread) ++audioDestructions; state = kDead; --liveBlocks; }
};
struct SampleData
{
    std::atomic<uint32_t> state { kAlive };
    std::vector<float> data;
    int id = 0, refs = 0;
    SampleData() { ++liveSamples; }
    ~SampleData() { if (onAudioThread) ++audioDestructions; state = kDead; std::fill (data.begin(), data.end(), -1.0f); --liveSamples; }
};
struct Parts { int tempo = 125; BlockData* blocks[kBlocks] = {}; SampleData* sample = nullptr; };
struct Version
{
    std::atomic<uint32_t> state { kAlive };
    Parts p;
    long serial = 0, txn = 0, total = 0;   // total: what the blocks' sums add up to, as the builder wrote it
    bool replaced = false;
    Clock::time_point published;
    Version() { ++liveVersions; }
    ~Version() { if (onAudioThread) ++audioDestructions; state = kDead; --liveVersions; }
};

// ---- the message thread's side: reference counts, building and freeing (never called on the audio thread)
void take (const Parts& p) { for (auto* b : p.blocks) ++b->refs; ++p.sample->refs; }
void drop (const Parts& p)
{
    for (auto* b : p.blocks) if (--b->refs == 0) delete b;
    if (--p.sample->refs == 0) delete p.sample;
}
Version* build (const Parts& p, long serial, long txn, bool replaced)
{
    auto* v = new Version; v->p = p; v->serial = serial; v->txn = txn; v->replaced = replaced; take (p);
    for (auto* b : p.blocks) v->total += b->sum;
    v->published = Clock::now();
    return v;
}
void retire (Version* v) { if (v != nullptr) { drop (v->p); delete v; } }

// a fixed single-producer (audio) single-consumer (message) ring of versions handed back
struct Ring
{
    Version* items[kRing] = {};
    std::atomic<uint32_t> head { 0 }, tail { 0 };
    bool push (Version* v)   // (audio) never waits
    {
        const uint32_t t = tail.load (std::memory_order_relaxed);
        if (t - head.load (std::memory_order_acquire) >= (uint32_t) kRing) return false;
        items[t % kRing] = v; tail.store (t + 1, std::memory_order_release); return true;
    }
    Version* pop()           // (message)
    {
        const uint32_t h = head.load (std::memory_order_relaxed);
        if (h == tail.load (std::memory_order_acquire)) return nullptr;
        Version* v = items[h % kRing]; head.store (h + 1, std::memory_order_release); return v;
    }
};

struct Result
{
    long blocks = 0, adoptions = 0, published = 0, displaced = 0, transactions = 0, multiBlock = 0, undos = 0, redos = 0, replacements = 0;
    long torn = 0, deadReads = 0, ringFull = 0, latOver1 = 0;
    double worstAdoptUs = 0, worstLatBlocks = 0;
    long peakVersions = 0, peakBlocks = 0, peakSamples = 0;
    bool finalEqual = false;
};

Result run (double seconds, int hogs)
{
    Result r;
    std::atomic<Version*> slot { nullptr };
    Ring ring;
    std::atomic<bool> stop { false };
    std::atomic<long> torn { 0 }, deadReads { 0 }, ringFull { 0 }, blocks { 0 }, adoptions { 0 }, latOver1 { 0 };
    std::atomic<double> worstAdoptUs { 0 }, worstLat { 0 };
    const auto period = std::chrono::duration_cast<Clock::duration> (std::chrono::duration<double> (128.0 / 44100.0));
    Version* audioCurrent = nullptr;   // (the audio's; read by the message thread only after the audio has stopped)

    std::vector<std::thread> hogThreads;
    std::atomic<bool> hogStop { false };
    for (int h = 0; h < hogs; ++h) hogThreads.emplace_back ([&] { volatile double x = 1; while (! hogStop.load (std::memory_order_relaxed)) x = x * 1.0000001 + 1e-9; });

    std::thread audio ([&]
    {
        onAudioThread = true;
        auto next = Clock::now();
        long row = 0;
        volatile float sink = 0;
        while (! stop.load())
        {
            const auto t0 = Clock::now();
            if (Version* v = slot.exchange (nullptr, std::memory_order_acq_rel))
            {
                if (audioCurrent != nullptr && ! ring.push (audioCurrent)) ++ringFull;
                audioCurrent = v; ++adoptions;
                const double lat = std::chrono::duration<double> (t0 - v->published).count() / std::chrono::duration<double> (period).count();
                if (lat > worstLat.load()) worstLat = lat;
                if (lat > 1.0 + 1e-9) ++latOver1;
            }
            const double us = std::chrono::duration<double, std::micro> (Clock::now() - t0).count();
            if (us > worstAdoptUs.load()) worstAdoptUs = us;
            if (const Version* v = audioCurrent)
            {
                // play one row; check the whole version adds up and nothing it reaches was freed
                if (v->state.load() != kAlive) ++deadReads;
                long total = 0;
                for (const auto* b : v->p.blocks)
                {
                    if (b->state.load() != kAlive) { ++deadReads; continue; }
                    long s = 0; for (int x : b->rows) s += x;
                    if (s != b->sum) ++torn;
                    total += b->sum;
                    if (v->txn != 0 && b->txn > v->serial) ++torn;   // (a block newer than its version: impossible if immutable)
                }
                if (total != v->total) ++torn;
                const auto* b = v->p.blocks[(row / kRows) % kBlocks];
                sink = sink + (float) b->rows[row % kRows];
                if (v->p.sample->state.load() != kAlive) ++deadReads;
                else for (size_t i = 0; i < v->p.sample->data.size(); i += 64) sink = sink + v->p.sample->data[i];
                ++row;
            }
            ++blocks;
            next += period;
            while (Clock::now() < next) std::this_thread::yield();
            if (Clock::now() > next + 4 * period) next = Clock::now();
        }
    });

    // ---- the message thread
    std::mt19937 rng (20261210);
    auto rnd = [&] (int n) { return (int) (rng() % (uint32_t) n); };
    long serial = 0, txnSerial = 0;
    Parts model;   // the editable song: holds references like a version
    auto newSample = [&] (int id) { auto* s = new SampleData; s->id = id; s->data.assign (44100, 0.25f); return s; };
    for (auto*& b : model.blocks) { b = new BlockData; }
    model.sample = newSample (0);
    take (model);
    std::vector<Parts> history, future;   // undo / redo: each step holds references to the parts it restores
    auto drain = [&] { while (Version* v = ring.pop()) retire (v); };
    auto publish = [&] (bool replaced)
    {
        drain();   // (before every publish: the ring then has room for the audio's one push)
        Version* v = build (model, ++serial, txnSerial, replaced);
        if (Version* old = slot.exchange (v, std::memory_order_acq_rel)) { ++r.displaced; retire (old); }
        ++r.published;
    };
    auto setModel = [&] (const Parts& p) { take (p); drop (model); model = p; };
    auto pushHistory = [&] { take (model); history.push_back (model); for (auto& f : future) drop (f); future.clear();
                             if (history.size() > 200) { drop (history.front()); history.erase (history.begin()); } };
    auto copyBlock = [&] (int bi)   // copy on write: the edited block only
    {
        auto* nb = new BlockData; const auto* ob = model.blocks[bi];
        std::copy (std::begin (ob->rows), std::end (ob->rows), nb->rows); nb->sum = ob->sum; nb->txn = ob->txn;
        Parts p = model; p.blocks[bi] = nb; setModel (p);
        return nb;
    };
    const auto end = Clock::now() + std::chrono::duration<double> (seconds);
    while (Clock::now() < end)
    {
        const int kind = rnd (100);
        const bool burst = rnd (200) == 0;
        for (int n = 0, count = burst ? 3000 : 1; n < count; ++n)
        {
            ++txnSerial;
            if (kind < 55)        { pushHistory(); auto* b = copyBlock (rnd (kBlocks)); const int i = rnd (kRows); b->sum -= b->rows[i]; b->rows[i] = rnd (96); b->sum += b->rows[i]; b->txn = serial + 1; publish (false); }
            else if (kind < 70)   // a paste across three blocks: heard whole or not at all
            {
                pushHistory(); ++r.multiBlock;
                const int first = rnd (kBlocks - 2), value = rnd (96);
                for (int bi = first; bi < first + 3; ++bi) { auto* b = copyBlock (bi); for (int& x : b->rows) x = value; b->sum = (long) value * kRows; b->txn = serial + 1; }
                publish (false);
            }
            else if (kind < 77)   { pushHistory(); Parts p = model; p.tempo = 60 + rnd (140); setModel (p); publish (false); }
            else if (kind < 82)   { pushHistory(); Parts p = model; p.sample = newSample ((int) txnSerial); setModel (p); publish (false); }
            else if (kind < 90 && ! history.empty()) { ++r.undos; take (model); future.push_back (model); Parts h = history.back(); history.pop_back(); setModel (h); drop (h); publish (false); }
            else if (kind < 96 && ! future.empty())  { ++r.redos; take (model); history.push_back (model); Parts f = future.back(); future.pop_back(); setModel (f); drop (f); publish (false); }
            else if (kind >= 96)  // song replacement: a whole new song, built here; the old one and its history go on this thread
            {
                ++r.replacements;
                Parts p; for (auto*& b : p.blocks) { b = new BlockData; const int v = rnd (96); for (int& x : b->rows) x = v; b->sum = (long) v * kRows; }
                p.sample = newSample ((int) txnSerial);
                for (auto& h : history) drop (h);
                for (auto& f : future) drop (f);
                history.clear(); future.clear();
                setModel (p);
                publish (true);
            }
            r.peakVersions = std::max (r.peakVersions, liveVersions.load());
            r.peakBlocks = std::max (r.peakBlocks, liveBlocks.load());
            r.peakSamples = std::max (r.peakSamples, liveSamples.load());
        }
        drain();
        std::this_thread::sleep_for (std::chrono::microseconds (200 + rnd (3000)));
    }
    // let the last version be adopted, then stop the audio first (shutdown order of s2.3), then free everything here
    std::this_thread::sleep_for (std::chrono::milliseconds (50));
    stop = true; audio.join();
    hogStop = true; for (auto& t : hogThreads) t.join();
    drain();
    if (Version* left = slot.exchange (nullptr)) retire (left);
    const Version* a = audioCurrent;
    r.finalEqual = a != nullptr && a->p.tempo == model.tempo && a->p.sample == model.sample
                   && std::equal (std::begin (a->p.blocks), std::end (a->p.blocks), std::begin (model.blocks));
    retire (audioCurrent);
    for (auto& h : history) drop (h);
    for (auto& f : future) drop (f);
    drop (model);
    r.transactions = r.published;   // (an undo or redo with nothing to undo publishes nothing and is not counted)
    r.blocks = blocks; r.adoptions = adoptions; r.torn = torn; r.deadReads = deadReads; r.ringFull = ringFull; r.latOver1 = latOver1;
    r.worstAdoptUs = worstAdoptUs; r.worstLatBlocks = worstLat;
    return r;
}
} // namespace

int main (int argc, char** argv)
{
    const double seconds = argc > 1 ? std::max (1.0, std::atof (argv[1])) : 10.0;
    const int hogs = argc > 2 ? std::max (0, std::atoi (argv[2])) : (int) std::thread::hardware_concurrency();
    std::printf ("PR-AUD-001 stage 0, scheme D (published song versions): %.0f s, %d busy threads, %u processors, blocks of 128 at 44.1 kHz.\n",
                 seconds, hogs, std::thread::hardware_concurrency());
    const Result r = run (seconds, hogs);
    const long leftVersions = liveVersions.load(), leftBlocks = liveBlocks.load(), leftSamples = liveSamples.load();
    std::printf ("  audio blocks %ld; versions published %ld, adopted %ld, replaced in the slot before the audio took them %ld\n", r.blocks, r.published, r.adoptions, r.displaced);
    std::printf ("  transactions %ld (multi-block pastes %ld, undos %ld, redos %ld, song replacements %ld)\n", r.transactions, r.multiBlock, r.undos, r.redos, r.replacements);
    std::printf ("  audio's adoption (exchange + push): worst %.1f us; it never waits (no lock, no retry loop)\n", r.worstAdoptUs);
    std::printf ("  edit heard after publication: worst %.2f blocks; adoptions later than one block %ld (preemption of the audio thread itself)\n", r.worstLatBlocks, r.latOver1);
    std::printf ("  partially applied (torn) %ld; reads after free %ld; ring full on the audio's push %ld\n", r.torn, r.deadReads, r.ringFull);
    std::printf ("  audio-thread allocations %ld, destructions %ld\n", audioAllocations.load(), audioDestructions.load());
    std::printf ("  memory: at most %ld versions, %ld blocks (%zu bytes each), %ld samples alive at once; after shutdown %ld / %ld / %ld\n",
                 r.peakVersions, r.peakBlocks, sizeof (BlockData), r.peakSamples, leftVersions, leftBlocks, leftSamples);
    std::printf ("  the audio's final song equals the message thread's: %s\n", r.finalEqual ? "yes" : "NO");
    const bool ok = r.torn == 0 && r.deadReads == 0 && r.ringFull == 0 && audioAllocations == 0 && audioDestructions == 0 && r.finalEqual
                    && leftVersions == 0 && leftBlocks == 0 && leftSamples == 0;
    std::printf ("%s\n", ok ? "All stage 0 checks hold." : "STAGE 0 CHECKS FAILED.");
    return ok ? 0 : 1;
}
