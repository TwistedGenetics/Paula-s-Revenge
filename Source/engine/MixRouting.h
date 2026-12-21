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

// would group g going to dest (0 = master, h + 1 = group h) route the signal back into g?
inline bool wouldLoop (const MixerSettings& m, int g, int dest)
{
    for (int hop = 0, d = dest; d != 0 && hop <= kGroups; ++hop)
    {
        if (d - 1 == g) return true;
        if (! validDest (d)) return true;
        d = m.group[d - 1].dest;
        if (hop == kGroups) return true;   // (a loop elsewhere in the chain)
    }
    return false;
}

inline bool setTrackDest (MixerSettings& m, int t, int dest, std::string* why = nullptr)
{
    if (t < 0 || t >= kMixTracks) { if (why) *why = "NO SUCH TRACK"; return false; }
    if (! validDest (dest)) { if (why) *why = "A TRACK GOES TO THE MASTER OR TO ONE OF THE 8 GROUPS"; return false; }
    m.trackDest[t] = dest;
    return true;
}

inline bool setGroupDest (MixerSettings& m, int g, int dest, std::string* why = nullptr)
{
    if (g < 0 || g >= kGroups) { if (why) *why = "NO SUCH GROUP"; return false; }
    if (! validDest (dest)) { if (why) *why = "A GROUP GOES TO THE MASTER OR TO ANOTHER GROUP"; return false; }
    if (dest == g + 1) { if (why) *why = "A GROUP CAN'T GO TO ITSELF"; return false; }
    if (wouldLoop (m, g, dest)) { if (why) *why = "THAT WOULD ROUTE THE SIGNAL BACK INTO ITSELF"; return false; }
    m.group[g].dest = dest;
    return true;
}

// the whole routing: every destination in range, no group into itself, no loop
inline bool valid (const MixerSettings& m, std::string* why = nullptr)
{
    for (int t = 0; t < kMixTracks; ++t) if (! validDest (m.trackDest[t])) { if (why) *why = "a track's destination is out of range"; return false; }
    for (int g = 0; g < kGroups; ++g)
    {
        const int d = m.group[g].dest;
        if (! validDest (d)) { if (why) *why = "a group's destination is out of range"; return false; }
        if (d == g + 1 || wouldLoop (m, g, d)) { if (why) *why = "its groups route the signal back into themselves"; return false; }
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

// does anything reach group g (a track, or a group that something reaches)?
inline bool fed (const MixerSettings& m, int g)
{
    for (int t = 0; t < kMixTracks; ++t) if (m.trackDest[t] == g + 1) return true;
    for (int h = 0; h < kGroups; ++h) if (h != g && m.group[h].dest == g + 1 && fed (m, h)) return true;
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
