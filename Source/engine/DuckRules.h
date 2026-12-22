// Paula's Revenge - (CP18 review s2; PW_DUCK_RULE1_DESIGN.md, owner decision D1 = A) RULE 1 for the sidechain duck with groups as
// destinations: every path from a track to the master that passes a ducked track or group dips EXACTLY ONCE - at the outermost destination
// on it (the one nearest the master), on that destination's way out (its main route or one of its sends, after its inserts) - and no other
// path dips. A configuration where that placement would dip a path twice, or where a trigger's own sound passes a ducked group (the group's
// gain would act on the trigger too), is refused before it is made; a file holding one opens with those group ducks SUSPENDED (kept, shown,
// never discarded).
//
// The routes considered (the design's "active and potential" edges, as the routing's circles count them): each track's and group's
// destination, each return's, a send that is above zero or that an automation lane or a modulator (on or off) can move, and every track's
// way into return B (DUB THROW can send any track there at any moment). The message thread checks every edit against those before applying
// it (check: a send raised from zero, a lane or a modulator put on a send, a destination, the duck itself) and explains a refusal naming the
// parts (explain); the engine plays the placement worked out from the routes it actually has each block (fixed arrays, nothing allocated) -
// always a subset of the checked ones, so a checked configuration can't dip anything twice however the levels move.
//
// Nodes: track t = t, group g = kGroup0 + g, return r = kRet0 + r, the master = kMaster.
#pragma once
#include "MixerTypes.h"
#include <cstdint>
#include <string>

namespace prv::duckrules
{
constexpr int kTrack0 = 0, kGroup0 = kMixTracks, kRet0 = kMixTracks + kGroups, kMaster = kRet0 + kReturns, kNodes = kMaster + 1;
static_assert (kNodes <= 32, "nodes are bits of a 32-bit mask");
enum Out : int { Main = 0, SendA = 1, SendB = 2, kOuts = 3 };

struct Net
{
    int8_t to[kNodes][kOuts];   // -1: no route
    uint32_t dest = 0;          // bit n: node n is ducked
    uint32_t triggers = 0;      // bit t: track t triggers the duck
};

inline int destNode (int d) { return d >= 1 && d <= kGroups ? kGroup0 + d - 1 : kMaster; }

// the track sends a modulator's route can move (bit t * kReturns + r), on or off - with the lanes' (Song::movedTrackSends) the full set
inline uint32_t modMovedTrackSends (const MixerSettings& m)
{
    uint32_t bits = 0;
    for (const auto& md : m.mods.mod)
        for (const auto& r : md.route)
            if (r.valid() && r.target >= kModStripBase && r.target < kModStripBase + kMixTracks && (r.param == 1 || r.param == 2))
                bits |= 1u << ((r.target - kModStripBase) * kReturns + r.param - 1);
    return bits;
}

// the routes as above (movedTrack / movedGroup: bit x * kReturns + r - sends that can move; throwAll: every track's way into return B, as
// DUB THROW can take it; throwNow: the tracks throwing now - the engine); the ducked tracks are those in `to` that don't trigger (a trigger
// never ducks itself); the ducked groups `groups`
inline Net build (const MixerSettings& m, uint32_t groups, uint32_t movedTrack, uint32_t movedGroup, bool throwAll = true, uint32_t throwNow = 0)
{
    Net n;
    for (auto& row : n.to) for (auto& e : row) e = -1;
    const uint32_t trackMask = (1u << kMixTracks) - 1u;
    for (int t = 0; t < kMixTracks; ++t)
    {
        n.to[t][Main] = (int8_t) destNode (m.trackDest[t]);
        for (int r = 0; r < kReturns; ++r)
            if (m.ch[t].send[r] > 0.0f || ((movedTrack >> (t * kReturns + r)) & 1u) || (r == 1 && (throwAll || ((throwNow >> t) & 1u))))
                n.to[t][SendA + r] = (int8_t) (kRet0 + r);
    }
    for (int g = 0; g < kGroups; ++g)
    {
        n.to[kGroup0 + g][Main] = (int8_t) destNode (m.group[g].dest);
        for (int r = 0; r < kReturns; ++r)
            if (m.group[g].send[r] > 0.0f || ((movedGroup >> (g * kReturns + r)) & 1u)) n.to[kGroup0 + g][SendA + r] = (int8_t) (kRet0 + r);
    }
    for (int r = 0; r < kReturns; ++r) n.to[kRet0 + r][Main] = (int8_t) destNode (m.ret[r].dest);
    n.triggers = m.duck.from & trackMask;
    n.dest = (m.duck.to & ~m.duck.from & trackMask) | ((groups & ((1u << kGroups) - 1u)) << kGroup0);
    return n;
}

struct Conflict
{
    enum Kind : int { None = 0, Twice = 1, Trigger = 2 };
    int kind = None;
    int node = -1, out = -1;    // Twice: the destination whose way out would dip as well, and which way out
    int reached = -1;           // Twice: the ducked group that path reaches next; Trigger: the ducked group the trigger reaches
    int trigger = -1;           // Trigger: the track
    int path[kNodes + 1] {};    // the path that shows it (Twice: node, then on to `reached`; Trigger: the trigger ... `reached`)
    int pathOut[kNodes + 1] {}; // the way out taken from path[i] to path[i + 1]
    int pathLen = 0;
};

struct Plan
{
    uint8_t duck[kNodes] {};    // bit o: node n's way out o dips (a way out it doesn't have follows its main one - nothing goes there, and a
                                // node whose ways out agree dips as one, before its fader, exactly as a ducked track always did)
    uint8_t exists[kNodes] {};  // bit o: node n has that way out
    Conflict conflict;
    bool ok() const { return conflict.kind == Conflict::None; }
};

// the shortest path from `from` to `goal` (breadth first; fixed arrays); false when there is none
inline bool findPath (const Net& n, int from, int goal, Conflict& c, int startAt)
{
    int prev[kNodes], prevOut[kNodes], queue[kNodes];
    for (int i = 0; i < kNodes; ++i) prev[i] = -2;
    int head = 0, tail = 0;
    queue[tail++] = from; prev[from] = -1;
    while (head < tail)
    {
        const int a = queue[head++];
        if (a == goal) break;
        for (int o = 0; o < kOuts; ++o)
        {
            const int b = n.to[a][o];
            if (b < 0 || prev[b] != -2) continue;
            prev[b] = a; prevOut[b] = o;
            if (tail < kNodes) queue[tail++] = b;
        }
    }
    if (prev[goal] == -2) return false;
    int rev[kNodes + 1], revOut[kNodes + 1], len = 0;
    for (int x = goal; x != -1 && len <= kNodes; x = prev[x]) { rev[len] = x; revOut[len] = x == from ? -1 : prevOut[x]; ++len; }
    for (int i = 0; i < len && startAt + i <= kNodes; ++i)
    {
        c.path[startAt + i] = rev[len - 1 - i];
        if (i > 0) c.pathOut[startAt + i - 1] = revOut[len - 1 - i];   // (the way out taken into this node; `from`'s own is the caller's)
    }
    c.pathLen = startAt + len;
    return true;
}

// the placement and whether it is exact (no allocation: called by the engine each block)
inline void analyse (const Net& n, Plan& p)
{
    p = Plan {};
    uint32_t succ[kNodes] {}, reach[kNodes] {};
    for (int a = 0; a < kNodes; ++a) for (int o = 0; o < kOuts; ++o) if (n.to[a][o] >= 0) { succ[a] |= 1u << n.to[a][o]; p.exists[a] |= (uint8_t) (1u << o); }
    for (int a = 0; a < kNodes; ++a) reach[a] = succ[a];
    for (int it = 0; it < kNodes; ++it)   // (a closure: the routing has no circles, so this settles within kNodes rounds)
    {
        bool changed = false;
        for (int a = 0; a < kNodes; ++a)
        {
            uint32_t r = reach[a];
            for (int b = 0; b < kNodes; ++b) if ((succ[a] >> b) & 1u) r |= reach[b];
            if (r != reach[a]) { reach[a] = r; changed = true; }
        }
        if (! changed) break;
    }
    // clean: a way on to the master that passes no ducked node
    bool clean[kNodes] {};
    clean[kMaster] = true;
    for (int it = 0; it < kNodes; ++it)
    {
        bool changed = false;
        for (int a = 0; a < kNodes; ++a)
        {
            if (clean[a] || a == kMaster || ((n.dest >> a) & 1u)) continue;
            for (int o = 0; o < kOuts; ++o) if (n.to[a][o] >= 0 && clean[n.to[a][o]]) { clean[a] = true; changed = true; break; }
        }
        if (! changed) break;
    }
    uint32_t heard = 0;   // the nodes some track's sound reaches
    for (int t = 0; t < kMixTracks; ++t) heard |= (1u << t) | reach[t];
    const uint32_t destGroups = n.dest & (((1u << kGroups) - 1u) << kGroup0);
    // a trigger's own sound through a ducked group
    for (int t = 0; t < kMixTracks && p.ok(); ++t)
    {
        if (! ((n.triggers >> t) & 1u) || ! (reach[t] & destGroups)) continue;
        int g = kGroup0; while (! ((reach[t] & destGroups) >> g & 1u)) ++g;
        p.conflict.kind = Conflict::Trigger; p.conflict.trigger = t; p.conflict.reached = g;
        findPath (n, t, g, p.conflict, 0);
    }
    // the outermost destination's way out dips: a ducked node's way out whose next node has a clean way on
    for (int a = 0; a < kNodes; ++a)
    {
        if (! ((n.dest >> a) & 1u) || ! ((heard >> a) & 1u)) continue;
        for (int o = 0; o < kOuts; ++o)
        {
            const int b = n.to[a][o];
            if (b < 0 || ! clean[b]) continue;
            p.duck[a] |= (uint8_t) (1u << o);
            // ... and twice when that next node can ALSO go on through another ducked node (its way out dips too)
            if (p.ok() && (reach[b] & n.dest))
            {
                int d = 0; while (! (((reach[b] & n.dest) >> d) & 1u)) ++d;
                p.conflict.kind = Conflict::Twice; p.conflict.node = a; p.conflict.out = o; p.conflict.reached = d;
                p.conflict.path[0] = a; p.conflict.pathOut[0] = o;
                findPath (n, b, d, p.conflict, 1);
            }
        }
        for (int o = 1; o < kOuts; ++o)
            if (! ((p.exists[a] >> o) & 1u) && (p.duck[a] & 1u)) p.duck[a] |= (uint8_t) (1u << o);
    }
}

inline std::string explain (const MixerSettings& m, const Conflict& c);

inline Plan planFor (const MixerSettings& m, uint32_t groups, uint32_t movedTrack, uint32_t movedGroup) { Plan p; analyse (build (m, groups, movedTrack, movedGroup), p); return p; }

// the settings as they are (the suspended group ducks left out): would they dip every path exactly once, with no trigger in a ducked group?
// movedTrack / movedGroup: Song::movedTrackSends() / movedGroupSends()
inline bool check (const MixerSettings& m, uint32_t movedTrack, uint32_t movedGroup, Conflict* why = nullptr)
{
    const auto p = planFor (m, m.duck.groupsNow(), movedTrack, movedGroup);
    if (why != nullptr) *why = p.conflict;
    return p.ok();
}

// a lane or a modulator's route about to be put on a track's or group's send (target / param as a modulation route's): would the send it
// can then move break rule 1? (an edge even at zero - as the routing's circles count it)
inline bool movingSendRefused (const MixerSettings& m, uint32_t movedTrack, uint32_t movedGroup, int target, int param, std::string* why = nullptr, Conflict* out = nullptr)
{
    if (param != 1 && param != 2) return false;
    if (target >= kModStripBase && target < kModStripBase + kMixTracks) movedTrack |= 1u << ((target - kModStripBase) * kReturns + param - 1);
    else if (target >= kModGroupStripBase && target < kModGroupStripBase + kGroups) movedGroup |= 1u << ((target - kModGroupStripBase) * kReturns + param - 1);
    else return false;
    Conflict c;
    if (check (m, movedTrack, movedGroup, &c)) return false;
    if (why != nullptr) *why = explain (m, c);
    if (out != nullptr) *out = c;
    return true;
}

// ---- words (message thread only) ----
inline std::string nodeName (const MixerSettings& m, int a)
{
    if (a < kGroup0) return "TRACK " + std::to_string (a + 1);
    if (a < kRet0)
    {
        const int g = a - kGroup0;
        return "GROUP " + std::to_string (g + 1) + (m.group[g].name.empty() ? std::string() : " (" + m.group[g].name + ")");
    }
    if (a < kMaster) return std::string ("RETURN ") + (char) ('A' + (a - kRet0));
    return "THE MASTER";
}

inline std::string stepText (const MixerSettings& m, int a, int out, int b)
{
    if (out == SendA || out == SendB)
        return nodeName (m, a) + "'S SEND " + (char) ('A' + out - SendA) + (a < kGroup0 && out == SendB ? " (AND DUB THROW)" : "") + " GOES TO " + nodeName (m, b);
    return nodeName (m, a) + " GOES INTO " + nodeName (m, b);
}

inline std::string pathText (const MixerSettings& m, const Conflict& c, int from = 0)
{
    std::string s;
    for (int i = from; i + 1 < c.pathLen; ++i) { if (! s.empty()) s += ", "; s += stepText (m, c.path[i], c.pathOut[i], c.path[i + 1]); }
    return s;
}

// whether the path uses a send (every send counts whatever its level - say so, or the user wonders about a send at 0)
inline bool viaSend (const Conflict& c) { for (int i = 0; i + 1 < c.pathLen; ++i) if (c.pathOut[i] == SendA || c.pathOut[i] == SendB) return true; return false; }

// what is wrong and how to put it right, naming the tracks, groups and returns (no prefix: the caller says what wasn't done)
inline std::string explain (const MixerSettings& m, const Conflict& c)
{
    // (a send counts above zero or when automation / a modulator can move it; every track can throw into return B)
    const std::string sends = viaSend (c) ? " (A SEND COUNTS WHEN IT IS UP, OR AUTOMATION OR A MODULATOR CAN MOVE IT; DUB THROW CAN SEND ANY TRACK INTO RETURN B)" : "";
    if (c.kind == Conflict::Trigger)
    {
        const std::string t = nodeName (m, c.trigger), g = nodeName (m, c.reached);
        const std::string last = c.pathLen >= 2 ? nodeName (m, c.path[c.pathLen - 2]) : t;
        return t + " TRIGGERS THE DUCK, BUT ITS SOUND REACHES " + g + ", WHICH IS DUCKED: " + pathText (m, c) + sends
             + " - THE GROUP WOULD DUCK ITS OWN TRIGGER. ROUTE " + last + " ELSEWHERE, OR DUCK THE TRACKS IN " + g + " INSTEAD OF THE GROUP";
    }
    if (c.kind == Conflict::Twice)
    {
        const std::string u = nodeName (m, c.node), d = nodeName (m, c.reached);
        const std::string last = c.pathLen >= 2 ? nodeName (m, c.path[c.pathLen - 2]) : u;
        return u + " IS DUCKED, AND FROM IT THE SOUND ALSO REACHES " + d + ", WHICH IS DUCKED TOO: " + pathText (m, c) + sends
             + " - THAT PART WOULD DIP TWICE. TAKE " + u + " OUT OF THE DUCK (" + d + " STILL DIPS IT THERE), TAKE " + d + " OUT, OR ROUTE " + last + " ELSEWHERE";
    }
    return {};
}

// the short form for a status line (the DUCK panel shows explain() whole)
inline std::string headline (const MixerSettings& m, const Conflict& c)
{
    if (c.kind == Conflict::Trigger) return nodeName (m, c.trigger) + " (A TRIGGER) WOULD DUCK ITSELF THROUGH " + nodeName (m, c.reached);
    if (c.kind == Conflict::Twice) return "PART OF " + nodeName (m, c.node) + " WOULD DIP TWICE (ALSO THROUGH " + nodeName (m, c.reached) + ")";
    return {};
}

// a file (or anything restored whole) holding group ducks that can't be applied exactly once: those groups are SUSPENDED - kept in the
// song, saved as they are, shown, never silently discarded - until the user resolves it. Returns the groups newly suspended; `notes` gets
// a line for each, naming why
inline uint32_t suspendConflicts (MixerSettings& m, uint32_t movedTrack, uint32_t movedGroup, std::string* notes = nullptr)
{
    uint32_t newly = 0;
    for (int guard = 0; guard <= kGroups; ++guard)
    {
        Conflict c;
        if (check (m, movedTrack, movedGroup, &c)) break;
        int g = c.reached - kGroup0;
        if (g < 0 || g >= kGroups || ! ((m.duck.groupsNow() >> g) & 1u))
        {
            // (only ducked groups can conflict; should the reached node be a track, suspend the first ducked group on the path)
            g = -1;
            for (int i = 0; i < c.pathLen && g < 0; ++i) if (c.path[i] >= kGroup0 && c.path[i] < kRet0 && ((m.duck.groupsNow() >> (c.path[i] - kGroup0)) & 1u)) g = c.path[i] - kGroup0;
            if (g < 0) break;
        }
        m.duck.suspended = (uint8_t) (m.duck.suspended | (1u << g));
        newly |= 1u << g;
        if (notes != nullptr)
        {
            if (! notes->empty()) *notes += "\n";
            *notes += nodeName (m, kGroup0 + g) + "'S DUCK IS SUSPENDED (KEPT IN THE SONG, NOT PLAYED): " + explain (m, c);
        }
    }
    return newly;
}
} // namespace prv::duckrules
