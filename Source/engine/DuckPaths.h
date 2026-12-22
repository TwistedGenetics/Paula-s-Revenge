// Paula's Revenge - (CP16 review s6) STUDY CODE, used only by the engine tests (PRV_ONLY=duckpaths): nothing in the app includes it and
// it changes no sound. It asks, for a mixer's routing and a set of duck destinations (tracks and groups), whether every audible path
// from a track to the master can be ducked EXACTLY ONCE when the duck gain may sit only on a destination's outgoing edges (its main
// route and its two sends, after its inserts - the duck point proposal C defines). A path that passes a destination must be ducked
// once; a path that passes none, never.
//
//   canonical(): proposal C's rule - each path ducked at the outermost destination on it - and the paths it gets wrong
//   exactSearch(): every assignment of the candidate edges tried (small graphs only) - whether ANY placement works
//   triggerConflicts(): a trigger whose own sound passes a ducked group (the group's common gain can't leave it out)
//
// Nodes: track t = t, group g = kMixTracks + g, return r = kMixTracks + kGroups + r, the master = kNodesAll - 1.
#pragma once
#include "MixerTypes.h"
#include <string>
#include <vector>

namespace prv::duckpaths
{
constexpr int kTrack0 = 0, kGroup0 = kMixTracks, kRet0 = kMixTracks + kGroups, kMaster = kMixTracks + kGroups + kReturns, kNodesAll = kMaster + 1;
enum Out : int { Main = 0, SendA = 1, SendB = 2, kOuts = 3 };
inline int edgeId (int node, int out) { return node * kOuts + out; }

struct Graph
{
    int to[kNodesAll][kOuts];   // -1: no edge
    bool dest[kNodesAll] {};    // a duck destination
    uint32_t triggers = 0;
};

inline std::string nodeName (int n)
{
    if (n < kGroup0) return "T" + std::to_string (n + 1);
    if (n < kRet0) return "G" + std::to_string (n - kGroup0 + 1);
    if (n < kMaster) return n - kRet0 == 0 ? "RA" : "RB";
    return "M";
}

// The graph as the mixer plays it: each track's and group's destination, a send an edge when above zero or when automation / modulation
// can move it (movedTrackSends bit t * kReturns + r, movedGroupSends bit g * kReturns + r - the same rule as the routing's circles)
inline Graph build (const MixerSettings& m, uint32_t destTracks, uint32_t destGroups, uint32_t triggers,
                    uint32_t movedTrackSends = 0, uint32_t movedGroupSends = 0)
{
    Graph g;
    for (auto& n : g.to) for (int& e : n) e = -1;
    for (int t = 0; t < kMixTracks; ++t)
    {
        const int d = m.trackDest[t];
        g.to[t][Main] = d >= 1 && d <= kGroups ? kGroup0 + d - 1 : kMaster;
        for (int r = 0; r < kReturns; ++r)
            if (m.ch[t].send[r] > 0.0f || ((movedTrackSends >> (t * kReturns + r)) & 1u) != 0) g.to[t][SendA + r] = kRet0 + r;
        g.dest[t] = ((destTracks >> t) & 1u) != 0;
    }
    for (int k = 0; k < kGroups; ++k)
    {
        const int d = m.group[k].dest;
        g.to[kGroup0 + k][Main] = d >= 1 && d <= kGroups ? kGroup0 + d - 1 : kMaster;
        for (int r = 0; r < kReturns; ++r)
            if (m.group[k].send[r] > 0.0f || ((movedGroupSends >> (k * kReturns + r)) & 1u) != 0) g.to[kGroup0 + k][SendA + r] = kRet0 + r;
        g.dest[kGroup0 + k] = ((destGroups >> k) & 1u) != 0;
    }
    for (int r = 0; r < kReturns; ++r)
    {
        const int d = m.ret[r].dest;
        g.to[kRet0 + r][Main] = d >= 1 && d <= kGroups ? kGroup0 + d - 1 : kMaster;
    }
    g.triggers = triggers;
    return g;
}

struct Path { int source = 0; std::vector<int> nodes, edges; };   // nodes[0] = the track ... the master; edges[i] leaves nodes[i]

inline void pathsFrom (const Graph& g, int node, Path& cur, std::vector<Path>& out)
{
    if (node == kMaster) { out.push_back (cur); return; }
    if ((int) cur.nodes.size() > kNodesAll) return;   // (a circle - the routing refuses them; never followed)
    for (int o = 0; o < kOuts; ++o)
    {
        const int to = g.to[node][o];
        if (to < 0) continue;
        cur.edges.push_back (edgeId (node, o)); cur.nodes.push_back (to);
        pathsFrom (g, to, cur, out);
        cur.edges.pop_back(); cur.nodes.pop_back();
    }
}

// every path from every sounding track (tracks < numTracks) to the master
inline std::vector<Path> allPaths (const Graph& g, int numTracks)
{
    std::vector<Path> out;
    for (int t = 0; t < numTracks; ++t) { Path p; p.source = t; p.nodes.push_back (t); pathsFrom (g, t, p, out); }
    return out;
}

inline bool needsDuck (const Graph& g, const Path& p)
{
    for (size_t i = 0; i + 1 < p.nodes.size(); ++i) if (g.dest[p.nodes[i]]) return true;
    return false;
}

inline std::string describe (const Path& p)
{
    std::string s;
    for (size_t i = 0; i < p.nodes.size(); ++i) { if (i) s += ">"; s += nodeName (p.nodes[i]); }
    return s;
}

struct Verdict
{
    int paths = 0, ducked = 0, doubled = 0, escaped = 0, wronglyDucked = 0;
    std::vector<std::string> wrong;   // "T1>G1>G2>M: ducked 2 times (needs 1)"
    bool ok() const { return doubled == 0 && escaped == 0 && wronglyDucked == 0; }
};

inline Verdict verify (const Graph& g, const std::vector<Path>& paths, const std::vector<char>& gain)
{
    Verdict v;
    for (const auto& p : paths)
    {
        int n = 0;
        for (int e : p.edges) n += gain[(size_t) e] != 0;
        const int need = needsDuck (g, p) ? 1 : 0;
        ++v.paths; v.ducked += n > 0;
        if (n == need) continue;
        if (need == 1 && n == 0) ++v.escaped; else if (need == 0) ++v.wronglyDucked; else ++v.doubled;
        v.wrong.push_back (describe (p) + ": ducked " + std::to_string (n) + (n == 1 ? " time" : " times") + " (needs " + std::to_string (need) + ")");
    }
    return v;
}

// proposal C: each path ducked at the OUTERMOST destination on it (innermost = true: the inner one - the planted control)
inline std::vector<char> canonical (const Graph& g, const std::vector<Path>& paths, bool innermost = false)
{
    std::vector<char> gain ((size_t) (kNodesAll * kOuts), 0);
    for (const auto& p : paths)
    {
        int at = -1;
        for (size_t i = 0; i + 1 < p.nodes.size(); ++i) if (g.dest[p.nodes[i]]) { at = (int) i; if (innermost) break; }
        if (at >= 0) gain[(size_t) p.edges[(size_t) at]] = 1;
    }
    return gain;
}

// any placement at all? The candidates: every destination's outgoing edges that some path uses. Tried exhaustively (up to maxBits).
struct Search { bool searched = false, feasible = false; int candidates = 0; long long tried = 0; std::vector<char> gain; };
inline Search exactSearch (const Graph& g, const std::vector<Path>& paths, int maxBits = 20)
{
    Search s;
    std::vector<int> cand;
    std::vector<char> used ((size_t) (kNodesAll * kOuts), 0);
    for (const auto& p : paths) for (size_t i = 0; i < p.edges.size(); ++i) if (g.dest[p.nodes[i]]) used[(size_t) p.edges[i]] = 1;
    for (int e = 0; e < kNodesAll * kOuts; ++e) if (used[(size_t) e]) cand.push_back (e);
    s.candidates = (int) cand.size();
    if (s.candidates > maxBits) return s;
    s.searched = true;
    std::vector<char> gain ((size_t) (kNodesAll * kOuts), 0);
    for (long long mask = 0; mask < (1LL << s.candidates); ++mask)
    {
        ++s.tried;
        for (int i = 0; i < s.candidates; ++i) gain[(size_t) cand[(size_t) i]] = (char) ((mask >> i) & 1);
        if (verify (g, paths, gain).ok()) { s.feasible = true; s.gain = gain; return s; }
    }
    return s;
}

// a trigger's own sound through a ducked group: the group's gain acts on the mix, which holds the trigger - it would duck itself
inline std::vector<std::string> triggerConflicts (const Graph& g, const std::vector<Path>& paths)
{
    std::vector<std::string> out;
    for (const auto& p : paths)
    {
        if (((g.triggers >> p.source) & 1u) == 0) continue;
        for (size_t i = 1; i + 1 < p.nodes.size(); ++i)
            if (p.nodes[i] >= kGroup0 && p.nodes[i] < kRet0 && g.dest[p.nodes[i]])
            { out.push_back (describe (p) + ": trigger " + nodeName (p.source) + " passes ducked " + nodeName (p.nodes[i])); break; }
    }
    return out;
}
} // namespace prv::duckpaths
