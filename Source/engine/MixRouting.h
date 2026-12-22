// Paula's Revenge - (Production Workflow items 10 / 13; CP7 review decision 4; mixer stages 3-5) the mixer's destinations: each track
// goes to the master or one group; each group to the master or another group (nested); a loop or a group into itself is refused
// with the reason, where it is made and in a file (a damaged file is refused, never changed silently). The processing order (a group
// after every group feeding it) needs no allocation, so the audio thread works it out each block from the song's settings.
#pragma once
#include "MixerTypes.h"
#include <string>

namespace prv::mixroute
{
inline bool validDest (int d) { return d >= 0 && d <= kGroups; }

// (CP15 review s5, proposal B) ONE GRAPH: the 8 groups and the 2 returns are its nodes (group g = node g, return r = node kGroups + r). A
// node delivers to its destination (a group's: the master or another group; a return's: the master or a group), and a group delivers to
// a return through a send that is an edge: above zero, or one that automation or modulation can move even while it is at zero (the
// `moved` bits, g * kReturns + r - nothing can move a group's send in this version, so the mixer passes none; the rule is here for when
// something can). A genuinely unused send (zero, unmoved) is no edge. Any change that would close a circle is refused, with the reason.
constexpr int kNodes = kGroups + kReturns;
inline int retNode (int r) { return kGroups + r; }
inline bool sendEdge (const MixerSettings& m, int g, int r, uint32_t moved = 0)
{
    return m.group[g].send[r] > 0.0f || ((moved >> (g * kReturns + r)) & 1u) != 0;
}
// (CP16 review s7; CP17 review s3) the group sends a modulator's route can move (bit g * kReturns + r): every route on every modulator -
// on or off, bypassed or not (switching one on must never close a circle) - an edge whatever it outputs now. With the automation lanes
// (Song::movedGroupSends) the full `moved` set
inline uint32_t modMovedSends (const MixerSettings& m)
{
    uint32_t bits = 0;
    for (const auto& md : m.mods.mod)
        for (const auto& r : md.route)
            if (r.valid() && isGroupSendTarget (r.target, r.param)) bits |= 1u << ((r.target - kModGroupStripBase) * kReturns + r.param - 1);
    return bits;
}
// every node's deliveries (bit b: node b) - a destination out of range delivers nowhere (valid() refuses it)
inline void edges (const MixerSettings& m, uint32_t (&adj)[kNodes], uint32_t moved = 0)
{
    for (int g = 0; g < kGroups; ++g)
    {
        adj[g] = 0;
        const int d = m.group[g].dest;
        if (d >= 1 && d <= kGroups) adj[g] |= 1u << (d - 1);
        for (int r = 0; r < kReturns; ++r) if (sendEdge (m, g, r, moved)) adj[g] |= 1u << retNode (r);
    }
    for (int r = 0; r < kReturns; ++r)
    {
        adj[retNode (r)] = 0;
        const int d = m.ret[r].dest;
        if (d >= 1 && d <= kGroups) adj[retNode (r)] |= 1u << (d - 1);
    }
}
// can `from` reach `to` along the deliveries?
inline bool reaches (const uint32_t (&adj)[kNodes], int from, int to)
{
    uint32_t seen = 1u << from, todo = 1u << from;
    while (todo != 0)
    {
        int a = 0; while (((todo >> a) & 1u) == 0) ++a;
        todo &= ~(1u << a);
        if (a == to && a != from) return true;
        const uint32_t nx = adj[a] & ~seen;
        if (((adj[a] >> to) & 1u) != 0) return true;
        seen |= nx; todo |= nx;
    }
    return false;
}
inline bool cyclic (const uint32_t (&adj)[kNodes])
{
    for (int a = 0; a < kNodes; ++a) if (((adj[a] >> a) & 1u) != 0 || reaches (adj, a, a)) return true;
    return false;
}
// would group g going to dest (0 = master, h + 1 = group h) route the signal back into g - along groups, or through a return?
inline bool wouldLoop (const MixerSettings& m, int g, int dest, uint32_t moved = 0)
{
    if (! validDest (dest)) return true;
    if (dest == g + 1) return true;
    uint32_t adj[kNodes]; edges (m, adj, moved);
    adj[g] &= ~((1u << kGroups) - 1u);
    if (dest > 0) adj[g] |= 1u << (dest - 1);
    return cyclic (adj);
}
// would return r going to dest (0 = master, h + 1 = group h) feed itself (that group sending back to r, directly or further on)?
inline bool wouldLoopReturn (const MixerSettings& m, int r, int dest, uint32_t moved = 0)
{
    if (! validDest (dest)) return true;
    uint32_t adj[kNodes]; edges (m, adj, moved);
    adj[retNode (r)] = dest > 0 ? 1u << (dest - 1) : 0u;
    return cyclic (adj);
}
// would group g's send to return r becoming an edge (raised above zero) close a circle?
inline bool wouldLoopSend (const MixerSettings& m, int g, int r, uint32_t moved = 0)
{
    uint32_t adj[kNodes]; edges (m, adj, moved);
    adj[g] |= 1u << retNode (r);
    return cyclic (adj);
}
inline bool setTrackDest (MixerSettings& m, int t, int dest, std::string* why = nullptr)
{
    if (t < 0 || t >= kMixTracks) { if (why) *why = "NO SUCH TRACK"; return false; }
    if (! validDest (dest)) { if (why) *why = "A TRACK GOES TO THE MASTER OR TO ONE OF THE 8 GROUPS"; return false; }
    m.trackDest[t] = dest;
    return true;
}
inline bool setGroupDest (MixerSettings& m, int g, int dest, std::string* why = nullptr, uint32_t moved = 0)
{
    if (g < 0 || g >= kGroups) { if (why) *why = "NO SUCH GROUP"; return false; }
    if (! validDest (dest)) { if (why) *why = "A GROUP GOES TO THE MASTER OR TO ANOTHER GROUP"; return false; }
    if (dest == g + 1) { if (why) *why = "A GROUP CAN'T GO TO ITSELF"; return false; }
    if (wouldLoop (m, g, dest, moved)) { if (why) *why = "THAT WOULD ROUTE THE SIGNAL BACK INTO ITSELF"; return false; }
    m.group[g].dest = dest;
    return true;
}
// (CP15 review s5) a return to the master (as it always went) or into a group
inline bool setReturnDest (MixerSettings& m, int r, int dest, std::string* why = nullptr, uint32_t moved = 0)
{
    if (r < 0 || r >= kReturns) { if (why) *why = "NO SUCH RETURN"; return false; }
    if (! validDest (dest)) { if (why) *why = "A RETURN GOES TO THE MASTER OR TO ONE OF THE 8 GROUPS"; return false; }
    if (wouldLoopReturn (m, r, dest, moved))
    {
        if (why) *why = "THAT WOULD FEED THE RETURN BACK INTO ITSELF (GROUP " + std::to_string (dest) + " SENDS TO IT" + (sendEdge (m, dest - 1, r, moved) ? "" : ", FURTHER ON") + ")";
        return false;
    }
    m.ret[r].dest = dest;
    return true;
}
// (CP15 review s5) a group's send set: refused if raising it would close a circle (a return that comes back into the group)
inline bool setGroupSend (MixerSettings& m, int g, int r, float v, std::string* why = nullptr, uint32_t moved = 0)
{
    if (g < 0 || g >= kGroups || r < 0 || r >= kReturns) { if (why) *why = "NO SUCH SEND"; return false; }
    v = v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v);
    if (v > 0.0f && ! sendEdge (m, g, r, moved) && wouldLoopSend (m, g, r, moved))
    {
        if (why) *why = std::string ("THAT WOULD FEED RETURN ") + (r == 0 ? "A" : "B") + " BACK INTO GROUP " + std::to_string (g + 1) + " (IT GOES THERE)";
        return false;
    }
    m.group[g].send[r] = v;
    return true;
}
// (CP16 review s7) may automation or modulation start moving group g's send r (target, param)? Not where it isn't an edge yet and becoming
// one would close a circle: a send that can move is a route even at zero, so the loop would be there the moment it moved
inline bool movingSendRefused (const MixerSettings& m, uint32_t moved, int target, int param, std::string* why = nullptr)
{
    if (! isGroupSendTarget (target, param)) return false;
    const int g = target - kModGroupStripBase, r = param - 1;
    if (sendEdge (m, g, r, moved) || ! wouldLoopSend (m, g, r, moved)) return false;
    if (why) *why = std::string ("RETURN ") + (r == 0 ? "A" : "B") + " GOES INTO GROUP " + std::to_string (g + 1)
                  + " (OR FURTHER ON INTO IT) - A SEND THAT CAN MOVE IS A ROUTE EVEN AT ZERO, SO MOVING THIS ONE WOULD MAKE A LOOP";
    return true;
}
// the whole routing: every destination in range, no group into itself, no circle anywhere (groups, sends, returns)
inline bool valid (const MixerSettings& m, std::string* why = nullptr, uint32_t moved = 0)
{
    for (int t = 0; t < kMixTracks; ++t) if (! validDest (m.trackDest[t])) { if (why) *why = "a track's destination is out of range"; return false; }
    for (int g = 0; g < kGroups; ++g)
    {
        const int d = m.group[g].dest;
        if (! validDest (d)) { if (why) *why = "a group's destination is out of range"; return false; }
        if (d == g + 1) { if (why) *why = "its groups route the signal back into themselves"; return false; }
    }
    for (int r = 0; r < kReturns; ++r) if (! validDest (m.ret[r].dest)) { if (why) *why = "a return's destination is out of range"; return false; }
    uint32_t adj[kNodes]; edges (m, adj, moved);
    if (cyclic (adj))
    {
        if (why)
        {
            bool viaReturn = false;
            for (int r = 0; r < kReturns; ++r) viaReturn = viaReturn || m.ret[r].dest != 0;
            *why = viaReturn ? "its groups and returns route the signal back into themselves" : "its groups route the signal back into themselves";
        }
        return false;
    }
    return true;
}
// how many groups lie between a group and the master (1 = straight to the master); 0 for a loop (never processed)
inline int depth (const MixerSettings& m, int g)
{
    int n = 1;
    for (int d = m.group[g].dest; d != 0; d = m.group[d - 1].dest) { if (! validDest (d) || ++n > kGroups) return 0; }
    return n;
}
// the groups in processing order: deepest first, so a group comes after every group that feeds it; returns how many
inline int order (const MixerSettings& m, int (&out)[kGroups])
{
    int n = 0;
    for (int dep = kGroups; dep >= 1; --dep)
        for (int g = 0; g < kGroups; ++g) if (depth (m, g) == dep) out[n++] = g;
    return n;
}
// (CP15 review s5) every node in one topological order: each after every node delivering to it. The groups' own order (deepest first)
// then the returns is the preference - with no return going into a group that is exactly the order the mixer always used. Returns
// how many (all 10 for a valid routing; fewer for a circle)
inline int orderAll (const MixerSettings& m, int (&out)[kNodes], uint32_t moved = 0)
{
    int pref[kNodes] {}, np = 0;
    { int go[kGroups] {}; const int ng = order (m, go); for (int i = 0; i < ng; ++i) pref[np++] = go[i]; }
    for (int g = 0; g < kGroups; ++g) { bool in = false; for (int i = 0; i < np; ++i) in = in || pref[i] == g; if (! in) pref[np++] = g; }
    for (int r = 0; r < kReturns; ++r) pref[np++] = retNode (r);
    uint32_t adj[kNodes]; edges (m, adj, moved);
    uint32_t placed = 0; int n = 0;
    while (n < kNodes)
    {
        int pick = -1;
        for (int i = 0; i < kNodes && pick < 0; ++i)
        {
            const int a = pref[i];
            if (((placed >> a) & 1u) != 0) continue;
            bool free = true;
            for (int b = 0; b < kNodes && free; ++b) if (((placed >> b) & 1u) == 0 && b != a && ((adj[b] >> a) & 1u) != 0) free = false;
            if (free) pick = a;
        }
        if (pick < 0) break;
        placed |= 1u << pick; out[n++] = pick;
    }
    return n;
}
// does anything reach group g (a track, a group something reaches, or a return going into it)?
inline bool fed (const MixerSettings& m, int g, int depthLeft = kNodes)
{
    if (depthLeft <= 0) return false;
    for (int t = 0; t < kMixTracks; ++t) if (m.trackDest[t] == g + 1) return true;
    for (int r = 0; r < kReturns; ++r) if (m.ret[r].dest == g + 1) return true;   // (a return's tail reaches it whatever feeds the return)
    for (int h = 0; h < kGroups; ++h) if (h != g && m.group[h].dest == g + 1 && fed (m, h, depthLeft - 1)) return true;
    return false;
}
inline std::string destName (const MixerSettings& m, int d)
{
    if (d == 0) return "MASTER";
    if (! validDest (d)) return "?";
    const auto& nm = m.group[d - 1].name;
    return "GROUP " + std::to_string (d) + (nm.empty() ? std::string() : ": " + nm);
}
} // namespace prv::mixroute
