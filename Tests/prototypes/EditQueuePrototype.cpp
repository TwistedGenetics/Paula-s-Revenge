// Twisted Tracker - PR-AUD-001 prototype: how the audio thread could stop waiting for the song. NOT PRODUCTION CODE.
//
//   prv_edit_queue_prototype [SECONDS]      (default 20 per scheme; not in ctest; uses nothing from Source/)
//
// The app today: the message thread changes the song under a spin lock and the audio thread takes the same lock for every
// block. The longest hold measured is about 2 ms, yet one 18 ms wait was recorded in the Beta 3 soak. A spin lock held by an
// ordinary thread that the operating system takes off the processor makes a waiter wait for as long as that thread is away,
// whatever the hold itself costs. This prototype puts three schemes under the same edits and the same processor load, on a
// model of a song (rows of notes, a tempo, one sample), and checks what the review of 9 Dec 2026 asked to be demonstrated:
//
//   A  LOCK       as today: edit under a spin lock, the audio locks per block
//   B  TRY-LOCK   the audio tries the lock; if it is taken, the block is played without the sequencer (it cannot read the song)
//   C  EDIT QUEUE the message thread keeps its own copy of the song and posts small edits to a fixed lock-free queue; the audio
//                 thread applies what has arrived at the start of each block; objects it lets go of travel back on a second queue
//                 and are freed by the message thread
//
// Checked for each: how long the audio waits at the start of a block; that every block plays exactly the next row (none
// skipped, none twice); that what the audio read is what a single-threaded replay of the same edits reads; that the song the
// audio holds ends equal to the message thread's after edits, undo and redo; that no sample was read after it was let go; and
// that the audio thread allocated nothing.
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <new>
#include <random>
#include <thread>
#include <vector>

namespace
{
using Clock = std::chrono::steady_clock;
double msSince (Clock::time_point t) { return std::chrono::duration<double, std::milli> (Clock::now() - t).count(); }

thread_local bool onAudioThread = false;
std::atomic<long> audioAllocations { 0 };
} // namespace
void* operator new (std::size_t n) { if (onAudioThread) ++audioAllocations; if (void* p = std::malloc (n ? n : 1)) return p; throw std::bad_alloc(); }
void operator delete (void* p) noexcept { std::free (p); }
void operator delete (void* p, std::size_t) noexcept { std::free (p); }

namespace
{
constexpr int kRows = 64;
constexpr uint32_t kAlive = 0xA11FE5u, kDead = 0xDEADu;
struct Sample { std::atomic<uint32_t> state { kAlive }; int id = 0; int held = 0; std::vector<float> data; };   // held: times given to the audio and not yet handed back (message thread only)
// (checkpoint 4) a whole block of rows as one object, for an edit that changes many rows at once (a paste, a block undo):
// built by the message thread and handed over as one pointer, so the audio hears all of it or none of it. `sum` is the
// rows' total as the builder wrote it; the audio adds its rows up each block - a half-applied block would not add up.
struct Block { std::atomic<uint32_t> state { kAlive }; int rows[kRows] = {}; long sum = 0; };
struct Model { int rows[kRows] = {}; long sum = 0; int tempo = 125; Sample* sample = nullptr; };
bool same (const Model& a, const Model& b) { return std::memcmp (a.rows, b.rows, sizeof (a.rows)) == 0 && a.tempo == b.tempo && a.sample == b.sample; }

struct Edit { enum Type : int { SetRow, SetTempo, SetSample, SetBlock } type = SetRow; int index = 0, value = 0; Sample* sample = nullptr; Block* block = nullptr; long serial = 0; };
// what undoes it, given the model before it
Edit inverseOf (const Edit& e, const Model& before)
{
    Edit u = e;
    if (e.type == Edit::SetRow) u.value = before.rows[e.index];
    else if (e.type == Edit::SetTempo) u.value = before.tempo;
    else if (e.type == Edit::SetSample) u.sample = before.sample;
    else { u.block = nullptr; }   // (SetBlock: the rows before are kept by the history step itself - see Step)
    return u;
}
// returns the sample let go of (if any)
Sample* apply (Model& m, const Edit& e)
{
    if (e.type == Edit::SetRow) { m.sum += e.value - m.rows[e.index]; m.rows[e.index] = e.value; return nullptr; }
    if (e.type == Edit::SetTempo) { m.tempo = e.value; return nullptr; }
    if (e.type == Edit::SetBlock) { std::memcpy (m.rows, e.block->rows, sizeof (m.rows)); m.sum = e.block->sum; return nullptr; }   // (64 ints: a bounded copy; the Block goes back)
    Sample* old = m.sample; m.sample = e.sample; return old;
}

// one writer, one reader, fixed size, no locks, no allocation after construction
template <typename T, int N> struct Ring
{
    T slot[N]; std::atomic<unsigned> head { 0 }, tail { 0 };
    bool push (const T& v) { const unsigned t = tail.load (std::memory_order_relaxed); if (t - head.load (std::memory_order_acquire) == (unsigned) N) return false; slot[t % N] = v; tail.store (t + 1, std::memory_order_release); return true; }
    bool pop (T& v) { const unsigned h = head.load (std::memory_order_relaxed); if (h == tail.load (std::memory_order_acquire)) return false; v = slot[h % N]; head.store (h + 1, std::memory_order_release); return true; }
};

struct Spin
{
    std::atomic<bool> taken { false };
    bool tryEnter() { bool f = false; return taken.compare_exchange_strong (f, true, std::memory_order_acquire); }
    void enter() { for (;;) { for (int i = 0; i < 20; ++i) if (tryEnter()) return; std::this_thread::yield(); } }   // (as juce::SpinLock)
    void exit() { taken.store (false, std::memory_order_release); }
};

struct Event { int row, value, tempo, sampleId; bool ran, deadRead, torn; };
// a step of the undo history: the edit, and for a block edit the rows it puts back (the message thread's own copy - the
// history never points at an object the audio thread holds)
struct Step { Edit e; std::shared_ptr<std::vector<int>> rows; };
struct Applied { long serial; int block; };

struct Result
{
    const char* name = "";
    int blocks = 0, notRun = 0, wrongRow = 0, deadReads = 0, replayDiffers = 0, queueFull = 0, tornBlocks = 0, blockEdits = 0, burstBlocks = 0, mostEditsInABlock = 0;
    long burstEdits = 0, blocksFreed = 0, blocksMade = 0;
    double maxWorkMs = 0, longestStallMs = 0, latP50 = 0, latP99 = 0, latMax = 0;   // (stall: the message thread waiting for queue room; latency: an ordinary edit, made to heard, in blocks)
    long edits = 0, undos = 0, redos = 0, allocations = 0, samplesMade = 0, samplesFreed = 0, freedWhileHeld = 0, keptByHistory = 0;
    double maxWaitMs = 0, p999WaitMs = 0, over1ms = 0, maxEditDelayBlocks = 0;
    bool endEqual = false;
};

void burn (double ms) { const auto t = Clock::now(); volatile double x = 0; while (msSince (t) < ms) x = x + 1.0; }

Result run (int scheme, double seconds, int hogs)
{
    Result r; r.name = scheme == 0 ? "A  LOCK (as today)" : scheme == 1 ? "B  TRY-LOCK (REJECTED by the review of 9 Dec 2026: it skips the sequencer - kept as the comparison only)" : "C  EDIT QUEUE";
    const double blockMs = 128.0 / 44100.0 * 1000.0;   // 2.9 ms: a 128-sample device buffer
    const int blocks = (int) (seconds * 1000.0 / blockMs);
    r.blocks = blocks;

    Model audioModel, shadow;               // (A and B: both threads use audioModel under the lock; shadow is the message thread's)
    auto first = new Sample(); first->id = 0; first->held = 1; first->data.assign (4096, 0.25f);
    audioModel.sample = shadow.sample = first;
    Spin lock;
    auto edits = std::make_unique<Ring<Edit, 1024>>();
    auto returned = std::make_unique<Ring<Sample*, 1024>>();
    auto returnedBlocks = std::make_unique<Ring<Block*, 1024>>();
    std::atomic<int> mostEdits { 0 };
    std::vector<Event> log ((size_t) blocks);
    std::vector<double> waits ((size_t) blocks);
    std::vector<Applied> applied; applied.reserve (2000000);
    std::vector<Edit> posted; posted.reserve (2000000);          // every edit in the order the message thread made it
    std::vector<int> postedAtBlock; postedAtBlock.reserve (2000000);
    std::vector<char> inBurst; inBurst.reserve (2000000);   // (an edit made inside a burst)
    bool bursting = false;
    std::vector<Sample*> graveyard;                              // let go of: marked dead, deleted at the very end (so a late read is seen, not a crash)
    std::atomic<bool> stop { false }, audioDone { false };
    std::atomic<int> blockNow { 0 };

    std::vector<std::thread> hog;
    for (int i = 0; i < hogs; ++i) hog.emplace_back ([&] { volatile double x = 0; while (! stop.load()) x = x + 1.0; });

    std::thread audio ([&]
    {
        onAudioThread = true;
        int row = 0;
        auto next = Clock::now();
        for (int b = 0; b < blocks; ++b)
        {
            next += std::chrono::duration_cast<Clock::duration> (std::chrono::duration<double, std::milli> (blockMs));
            std::this_thread::sleep_until (next);
            blockNow.store (b, std::memory_order_relaxed);
            const auto t0 = Clock::now();
            bool have = true;
            if (scheme == 0) lock.enter();
            else if (scheme == 1) have = lock.tryEnter();
            else
            {
                Edit e; int n = 0;
                while (n < 64 && edits->pop (e))        // (bounded: at most 64 edits a block, the rest next block)
                {
                    if (Sample* old = apply (audioModel, e)) returned->push (old);
                    if (e.type == Edit::SetBlock) returnedBlocks->push (e.block);
                    if (applied.size() < applied.capacity()) applied.push_back ({ e.serial, b });
                    ++n;
                }
                if (n > mostEdits.load (std::memory_order_relaxed)) mostEdits.store (n, std::memory_order_relaxed);
            }
            waits[(size_t) b] = msSince (t0);
            if (have)
            {
                const Sample* s = audioModel.sample;
                const bool dead = s->state.load (std::memory_order_relaxed) != kAlive;
                long sum = 0; for (int i = 0; i < kRows; ++i) sum += audioModel.rows[i];
                log[(size_t) b] = { row, audioModel.rows[row], audioModel.tempo, s->id, true, dead, sum != audioModel.sum };
                row = (row + 1) % kRows;
                burn (0.3);                               // (the block's rendering)
                if (scheme != 2) lock.exit();
            }
            else log[(size_t) b] = { row, 0, 0, 0, false, false, false };   // (B: nothing to read the song with - the sequencer does not run)
        }
        onAudioThread = false;
        audioDone = true;
    });

    // ---- the message thread: edits, undo and redo, at random, each with some work under the lock (A and B)
    std::mt19937 rng (42);
    std::vector<Step> undoStack, redoStack;
    // a sample is freed only when (1) the audio has handed back every use of it it was given and (2) nothing can bring it
    // back: not the song, not an undo or redo step (the history owns what it can restore, as the app's does). Until then
    // it is parked, alive. (Rule 1 was found by this prototype crashing without it: an edit undone and overwritten before
    // the audio had even taken it out of the queue left the audio about to receive a freed sample.)
    std::vector<Sample*> parked { first };
    auto referenced = [&] (const Sample* s)
    {
        if (shadow.sample == s) return true;
        for (const auto& st : undoStack) if (st.e.sample == s) return true;
        for (const auto& st : redoStack) if (st.e.sample == s) return true;
        return false;
    };
    auto sweep = [&]
    {
        for (size_t i = 0; i < parked.size();)
            if (parked[i]->held == 0 && ! referenced (parked[i])) { parked[i]->state = kDead; graveyard.push_back (parked[i]); ++r.samplesFreed; parked[i] = parked.back(); parked.pop_back(); }
            else ++i;
    };
    auto letGo = [&] (Sample* s) { --s->held; if (std::find (parked.begin(), parked.end(), s) == parked.end()) parked.push_back (s); };
    std::vector<Block*> deadBlocks;
    auto freeReturned = [&]
    {
        Sample* s; while (returned->pop (s)) letGo (s);
        Block* b; while (returnedBlocks->pop (b)) { b->state = kDead; deadBlocks.push_back (b); ++r.blocksFreed; }   // (a Block is only ever the audio's: once handed back nothing points at it)
        sweep();
    };
    long serial = 0;
    int nextSampleId = 1;
    auto rowsOf = [] (const Model& m) { return std::make_shared<std::vector<int>> (m.rows, m.rows + kRows); };
    auto perform = [&] (Step step)
    {
        Edit e = step.e;
        e.serial = ++serial;
        if (e.type == Edit::SetSample) ++e.sample->held;
        if (e.type == Edit::SetBlock)
        {
            // the object the audio will be given: built here, from the step's rows, outside any lock
            auto* blk = new Block(); ++r.blocksMade; ++r.blockEdits;
            for (int i = 0; i < kRows; ++i) { blk->rows[i] = (*step.rows)[(size_t) i]; blk->sum += blk->rows[i]; }
            e.block = blk;
        }
        if (scheme == 2)
        {
            apply (shadow, e);
            const auto stall0 = Clock::now(); bool waited = false;
            while (! edits->push (e)) { waited = true; ++r.queueFull; freeReturned(); std::this_thread::sleep_for (std::chrono::microseconds (300)); }   // (the message thread waits; the audio never does)
            if (waited) r.longestStallMs = std::max (r.longestStallMs, msSince (stall0));
        }
        else
        {
            lock.enter();
            Sample* old = apply (audioModel, e);
            burn (0.05 + (double) (rng() % 100) * 0.02);       // 0.05 to 2 ms inside the lock: what the app's holds measure
            lock.exit();
            apply (shadow, e);
            if (old != nullptr) { letGo (old); }   // (after the lock: the audio no longer has it)
            if (e.block != nullptr) { e.block->state = kDead; deadBlocks.push_back (e.block); ++r.blocksFreed; }
            sweep();
        }
        posted.push_back (e); postedAtBlock.push_back (blockNow.load (std::memory_order_relaxed)); inBurst.push_back (bursting ? 1 : 0);
    };
    auto fresh = [&] () -> Step
    {
        Step st;
        const int k = (int) (rng() % 24);
        if (k < 16) { st.e.type = Edit::SetRow; st.e.index = (int) (rng() % kRows); st.e.value = 1 + (int) (rng() % 96); }
        else if (k < 19) { st.e.type = Edit::SetTempo; st.e.value = 60 + (int) (rng() % 180); }
        else if (k < 20) { st.e.type = Edit::SetSample; auto s = new Sample(); s->id = nextSampleId++; s->data.assign (4096, 0.5f); st.e.sample = s; ++r.samplesMade; parked.push_back (s); }   // (built here, outside any lock)
        else { st.e.type = Edit::SetBlock; st.rows = std::make_shared<std::vector<int>> ((size_t) kRows); for (auto& v : *st.rows) v = 1 + (int) (rng() % 96); }   // (a paste: all 64 rows at once)
        return st;
    };
    auto inverse = [&] (const Step& st) { Step u; u.e = inverseOf (st.e, shadow); if (st.e.type == Edit::SetBlock) u.rows = rowsOf (shadow); return u; };
    int round = 0;
    while (! audioDone.load())
    {
        // (C only) every 400th round a burst: 3 000 single-row edits as fast as they can be made - more than the queue holds
        // and far more than a block applies. They must arrive complete and in order, a few blocks late, with no audio wait.
        if (scheme == 2 && ++round % 400 == 0)
        {
            const int b0 = blockNow.load();
            bursting = true;
            for (int i = 0; i < 3000; ++i) { Step st; st.e.type = Edit::SetRow; st.e.index = i % kRows; st.e.value = 1 + (i % 96); undoStack.push_back (inverse (st)); perform (st); }
            redoStack.clear(); r.burstEdits += 3000; r.edits += 3000;
            bursting = false;
            while (edits->head.load() != edits->tail.load() && ! audioDone.load()) { freeReturned(); std::this_thread::sleep_for (std::chrono::microseconds (200)); }
            r.burstBlocks = std::max (r.burstBlocks, blockNow.load() - b0);
        }
        const int what = (int) (rng() % 10);
        if (what < 6 || (what < 8 && undoStack.empty()) || (what >= 8 && redoStack.empty() && undoStack.empty()))
        {
            const Step st = fresh();
            undoStack.push_back (inverse (st)); redoStack.clear();
            perform (st); ++r.edits;
        }
        else if (what < 8 && ! undoStack.empty())
        {
            const Step u = undoStack.back(); undoStack.pop_back();
            redoStack.push_back (inverse (u));
            perform (u); ++r.undos;
        }
        else if (! redoStack.empty())
        {
            const Step d = redoStack.back(); redoStack.pop_back();
            undoStack.push_back (inverse (d));
            perform (d); ++r.redos;
        }
        if (scheme == 2) freeReturned();
        std::this_thread::sleep_for (std::chrono::microseconds (500 + rng() % 4000));
    }
    audio.join();
    stop = true; for (auto& h : hog) h.join();

    // (C) the audio has stopped: apply what is still queued, as its next block would
    if (scheme == 2) { Edit e; while (edits->pop (e)) { if (Sample* old = apply (audioModel, e)) returned->push (old); if (e.type == Edit::SetBlock) returnedBlocks->push (e.block); applied.push_back ({ e.serial, blocks }); freeReturned(); } freeReturned(); }
    r.mostEditsInABlock = mostEdits.load();
    r.keptByHistory = (long) parked.size();
    r.endEqual = same (audioModel, shadow);

    // ---- the checks
    std::vector<double> sorted = waits; std::sort (sorted.begin(), sorted.end());
    r.maxWaitMs = sorted.back(); r.p999WaitMs = sorted[(size_t) ((double) sorted.size() * 0.999)];
    for (double w : waits) if (w > 1.0) r.over1ms += 1;
    int expectRow = 0;
    for (int b = 0; b < blocks; ++b)
    {
        const auto& e = log[(size_t) b];
        if (! e.ran) { ++r.notRun; continue; }
        if (e.row != expectRow) ++r.wrongRow;
        expectRow = (e.row + 1) % kRows;
        if (e.deadRead) ++r.deadReads;
        if (e.torn) ++r.tornBlocks;
    }
    if (scheme == 2)
    {
        // a single-threaded replay: the same edits, applied at the blocks the audio says it applied them at, must read the same
        Model m; m.sample = first;
        size_t a = 0; int row = 0;
        for (int b = 0; b < blocks; ++b)
        {
            while (a < applied.size() && applied[a].block == b)
            {
                if (applied[a].serial != posted[a].serial) ++r.replayDiffers;   // (order: applied in the order made)
                apply (m, posted[a]); ++a;
            }
            const auto& e = log[(size_t) b];
            if (e.value != m.rows[row] || e.tempo != m.tempo || e.sampleId != m.sample->id) ++r.replayDiffers;
            row = (row + 1) % kRows;
        }
        std::vector<int> lat;
        for (size_t i = 0; i < applied.size() && i < postedAtBlock.size(); ++i)
        {
            r.maxEditDelayBlocks = std::max (r.maxEditDelayBlocks, (double) (applied[i].block - postedAtBlock[i]));
            if (! inBurst[i]) lat.push_back (applied[i].block - postedAtBlock[i]);
        }
        if (! lat.empty()) { std::sort (lat.begin(), lat.end()); r.latP50 = lat[lat.size() / 2]; r.latP99 = lat[(size_t) ((double) lat.size() * 0.99)]; r.latMax = lat.back(); }
    }
    r.allocations = audioAllocations.exchange (0);
    for (auto* s : graveyard) delete s;
    for (auto* s : parked) delete s;
    for (auto* b : deadBlocks) delete b;
    return r;
}
} // namespace

int main (int argc, char** argv)
{
    const double seconds = argc > 1 ? std::atof (argv[1]) : 20.0;
    const int cores = (int) std::max (1u, std::thread::hardware_concurrency());
    std::printf ("PR-AUD-001 PROTOTYPE (not production code). %d processor threads here; %.0f s per run; device buffer 128 samples at 44.1 kHz (2.9 ms).\n", cores, seconds);
    std::printf ("No thread here has real-time priority (this machine does not give it), so the waits are larger than a Mac's would be;\nthe comparison between the schemes under the same load is the point.\n");
    for (int hogs : { 0, cores })
    {
        std::printf ("\n=== %s\n", hogs == 0 ? "QUIET MACHINE" : "LOADED MACHINE (one busy thread per processor thread, as when other software is working)");
        for (int scheme = 0; scheme < 3; ++scheme)
        {
            const Result r = run (scheme, seconds, hogs);
            std::printf ("%s\n", r.name);
            std::printf ("    audio wait at the start of a block: longest %.3f ms, 99.9%% within %.3f ms, over 1 ms in %.0f of %d blocks\n", r.maxWaitMs, r.p999WaitMs, r.over1ms, r.blocks);
            std::printf ("    blocks where the sequencer did not run: %d    rows out of order (skipped or twice): %d\n", r.notRun, r.wrongRow);
            std::printf ("    edits %ld, undo %ld, redo %ld; the audio's song equals the message thread's at the end: %s\n", r.edits, r.undos, r.redos, r.endEqual ? "yes" : "NO");
            std::printf ("    samples made %ld, freed %ld, still kept for undo / redo %ld; read by the audio after being freed: %d\n", r.samplesMade, r.samplesFreed, r.keptByHistory, r.deadReads);
            std::printf ("    allocations on the audio thread: %ld\n", r.allocations);
            std::printf ("    whole-block edits (a paste, its undo) %d: blocks heard half-applied %d; block objects made %ld, freed %ld\n", r.blockEdits, r.tornBlocks, r.blocksMade, r.blocksFreed);
            if (scheme == 2) std::printf ("    bursts of 3000 edits at once: %ld edits; the longest took %d audio blocks to arrive (at most %d applied in one block)\n", r.burstEdits, r.burstBlocks, r.mostEditsInABlock);
            if (scheme == 2) std::printf ("    ordinary edits (not in a burst), made to heard: median %.0f blocks, 99%% within %.0f, longest %.0f (a block is 2.9 ms)\n", r.latP50, r.latP99, r.latMax);
            if (scheme == 2) std::printf ("    queue full: the message thread's longest wait for room %.1f ms (the audio never waits)\n", r.longestStallMs);
            if (scheme == 2) std::printf ("    replay of the same edits differs in %d places; edit heard at most %.0f blocks after it was made; queue full %d times\n", r.replayDiffers, r.maxEditDelayBlocks, r.queueFull);
        }
    }
    return 0;
}
