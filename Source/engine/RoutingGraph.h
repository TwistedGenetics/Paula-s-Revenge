// Paula's Revenge - (Production Workflow PW05, items 10 / 13 / 39; PW CP2 review s5) an ISOLATED PROTOTYPE of the mixer's routing:
// 16 tracks, 8 subgroups, 2 returns and the master; one primary destination per channel; sends pre / post fader to the returns;
// circular routing refused; delay compensation (PDC) at every summing point; a compiled graph handed to the audio thread without a
// lock and freed only after the audio thread has let go of it. Nothing in the app uses this yet: it is tested on its own
// (Tests/EngineTest.cpp, PRV_ONLY=routing) and goes to independent review before production integration. Node numbers here are
// the prototype's own; the song's slot numbers are untouched (PW_ARCHITECTURE_PROPOSALS_CP2.md s0: the identity rule)
#pragma once
#include <array>
#include <atomic>
#include <memory>
#include <string>
#include <vector>
#include <algorithm>
#include <functional>

namespace prv::routing
{
constexpr int kTracks = 16, kGroups = 8, kReturns = 2;
constexpr int kGroupBase = kTracks, kReturnBase = kGroupBase + kGroups, kMaster = kReturnBase + kReturns, kNodes = kMaster + 1;
constexpr int kSends = 2;
inline bool isTrack (int n)  { return n >= 0 && n < kGroupBase; }
inline bool isGroup (int n)  { return n >= kGroupBase && n < kReturnBase; }
inline bool isReturn (int n) { return n >= kReturnBase && n < kMaster; }

struct Send { bool on = false, pre = false; float level = 0.0f; };   // send k goes to return k

struct Node
{
    int dest = kMaster;                 // the one primary destination (the master or a group; the master has none)
    std::array<Send, kSends> send {};   // tracks and groups only
    int latency = 0;                    // its inserts' reported latency (samples)
};

// what the audio thread runs: an order (every node after everything feeding it) and the delay each edge needs so that everything
// arriving at a summing point lines up with its slowest input
struct Compiled
{
    std::array<int, kNodes> order {};               // nodes in processing order
    std::array<int, kNodes> arrival {};             // when a node's output is ready: the longest path into it + its own latency
    std::array<int, kNodes> destDelay {};           // the delay on a node's edge to its destination
    std::array<std::array<int, kSends>, kNodes> sendDelay {};   // the delay on each send edge
    int total = 0;                                  // the master's output latency (what the whole mix is late by)
    uint64_t version = 0;
};

class Graph
{
public:
    Graph() { for (int r = 0; r < kReturns; ++r) nodes[(size_t) (kReturnBase + r)].dest = kMaster; nodes[kMaster].dest = -1; }
    const Node& node (int n) const { return nodes[(size_t) n]; }
    void setLatency (int n, int samples) { nodes[(size_t) n].latency = std::max (0, samples); }

    // one destination per channel: refused (with the reason) when it can't be one, or when it would close a loop
    bool setDestination (int n, int dest, std::string* why = nullptr)
    {
        auto no = [why] (const char* w) { if (why != nullptr) *why = w; return false; };
        if (n < 0 || n >= kMaster) return no ("THE MASTER HAS NO DESTINATION");
        if (dest != kMaster && ! isGroup (dest)) return no ("A CHANNEL GOES TO THE MASTER OR TO A GROUP");
        if (dest == n) return no ("A GROUP CAN'T GO TO ITSELF");
        Node keep = nodes[(size_t) n];
        nodes[(size_t) n].dest = dest;
        if (hasCycle()) { nodes[(size_t) n] = keep; return no ("THAT WOULD ROUTE THE SIGNAL BACK INTO ITSELF"); }
        return true;
    }
    bool setSend (int n, int k, bool on, bool pre, float level, std::string* why = nullptr)
    {
        auto no = [why] (const char* w) { if (why != nullptr) *why = w; return false; };
        if (! (isTrack (n) || isGroup (n)) || k < 0 || k >= kSends) return no ("ONLY TRACKS AND GROUPS SEND");
        Node keep = nodes[(size_t) n];
        nodes[(size_t) n].send[(size_t) k] = { on, pre, level };
        if (hasCycle()) { nodes[(size_t) n] = keep; return no ("THAT WOULD ROUTE THE SIGNAL BACK INTO ITSELF"); }
        return true;
    }

    // every edge: a node's destination, and its sends that are on
    template <typename F> void forEachEdge (int n, F&& f) const
    {
        const auto& nd = nodes[(size_t) n];
        if (nd.dest >= 0) f (nd.dest, -1);
        if (isTrack (n) || isGroup (n))
            for (int k = 0; k < kSends; ++k) if (nd.send[(size_t) k].on) f (kReturnBase + k, k);
    }

    bool hasCycle() const
    {
        std::array<int, kNodes> state {};   // 0 unseen, 1 on the path, 2 done
        bool cyc = false;
        std::function<void (int)> visit;
        visit = [&] (int n)
        {
            state[(size_t) n] = 1;
            forEachEdge (n, [&] (int to, int) { if (cyc) return; if (state[(size_t) to] == 1) cyc = true; else if (state[(size_t) to] == 0) visit (to); });
            state[(size_t) n] = 2;
        };
        for (int n = 0; n < kNodes && ! cyc; ++n) if (state[(size_t) n] == 0) visit (n);
        return cyc;
    }

    // (message thread) the order and the delays; never called on the audio thread (it allocates nothing, but needn't be quick)
    Compiled compile (uint64_t version) const
    {
        Compiled c; c.version = version;
        // Kahn's order over the edges
        std::array<int, kNodes> indeg {};
        for (int n = 0; n < kNodes; ++n) forEachEdge (n, [&] (int to, int) { ++indeg[(size_t) to]; });
        std::array<int, kNodes> queue {}; int qh = 0, qt = 0, k = 0;
        for (int n = 0; n < kNodes; ++n) if (indeg[(size_t) n] == 0) queue[(size_t) qt++] = n;
        while (qh < qt)
        {
            const int n = queue[(size_t) qh++];
            c.order[(size_t) k++] = n;
            forEachEdge (n, [&] (int to, int) { if (--indeg[(size_t) to] == 0) queue[(size_t) qt++] = to; });
        }
        // arrival: a node's inputs line up with the slowest; its output is that plus its own latency
        std::array<int, kNodes> inMax {};
        for (int i = 0; i < kNodes; ++i)
        {
            const int n = c.order[(size_t) i];
            c.arrival[(size_t) n] = inMax[(size_t) n] + nodes[(size_t) n].latency;
            forEachEdge (n, [&] (int to, int) { inMax[(size_t) to] = std::max (inMax[(size_t) to], c.arrival[(size_t) n]); });
        }
        for (int n = 0; n < kNodes; ++n)
            forEachEdge (n, [&] (int to, int s)
            {
                const int d = inMax[(size_t) to] - c.arrival[(size_t) n];
                if (s < 0) c.destDelay[(size_t) n] = d; else c.sendDelay[(size_t) n][(size_t) s] = d;
            });
        c.total = c.arrival[kMaster];
        return c;
    }

private:
    std::array<Node, kNodes> nodes {};
};

// (audio-thread ownership) the message thread publishes a compiled graph; the audio thread takes the newest at the start of a block
// (acquire) and lets go at its end (release). A graph the audio thread may hold is never freed:
//  - while a block is running, only graphs older than the one it acknowledged (the one it took) are freed;
//  - while no block is running (stopped, the device gone, between blocks), every graph but the newest is freed - the next block can
//    only take the newest (a Dekker-style handshake: the audio thread marks the block before it reads the pointer; the message thread
//    publishes before it reads the mark; both sequentially consistent).
// So the memory kept is bounded even with no acknowledgement at all (stopped, the device disconnected): the newest, plus those published
// during one running block. Versions must rise; an older or equal one is refused. No lock, no allocation and no freeing on the audio
// thread. Shutdown: the owner stops the audio (no block running) before destroying the publisher, which frees what is left.
class Publisher
{
public:
    // (message thread)
    bool publish (std::unique_ptr<Compiled> c)
    {
        if (c == nullptr || c->version <= lastVersion) return false;   // (versions only rise)
        lastVersion = c->version;
        Compiled* raw = c.get();
        kept.push_back (std::move (c));
        latest.store (raw, std::memory_order_seq_cst);
        collect();
        return true;
    }
    void collect()
    {
        const Compiled* newest = latest.load (std::memory_order_seq_cst);
        const bool running = inBlock.load (std::memory_order_seq_cst);
        const uint64_t held = acknowledged.load (std::memory_order_seq_cst);
        kept.erase (std::remove_if (kept.begin(), kept.end(), [&] (const std::unique_ptr<Compiled>& p)
                    { return p.get() != newest && (! running || p->version < held); }), kept.end());
    }
    size_t keptCount() const { return kept.size(); }
    uint64_t newestVersion() const { return lastVersion; }
    // (planted control only - Tests/EngineTest.cpp PRV_PLANT_ROUTING=uaf: the bug this class exists to prevent, freeing a graph the
    // audio thread may still hold; ASan must report it)
    void collectIgnoringAcknowledgement()
    {
        const Compiled* newest = latest.load (std::memory_order_acquire);
        kept.erase (std::remove_if (kept.begin(), kept.end(), [&] (const std::unique_ptr<Compiled>& p) { return p.get() != newest; }), kept.end());
    }
    // (audio thread) the graph for this block, then let go at its end
    const Compiled* acquire()
    {
        inBlock.store (true, std::memory_order_seq_cst);
        const Compiled* c = latest.load (std::memory_order_seq_cst);
        if (c != nullptr) acknowledged.store (c->version, std::memory_order_seq_cst);
        return c;
    }
    void release() { inBlock.store (false, std::memory_order_seq_cst); }
private:
    std::vector<std::unique_ptr<Compiled>> kept;
    uint64_t lastVersion = 0;
    std::atomic<const Compiled*> latest { nullptr };
    std::atomic<uint64_t> acknowledged { 0 };
    std::atomic<bool> inBlock { false };
};
} // namespace prv::routing
