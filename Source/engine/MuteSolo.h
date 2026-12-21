// Paula's Revenge - (Production Workflow mixer stage 9; CP7 review decision 2; CP10 review s2) MUTE and SOLO through the groups, DAW-style.
// The user's MUTEs and SOLOs are kept apart - a track's own MUTE, its SOLO, a group's SOLO - and what each track plays is worked out from
// them (the Player's mute flags, which the audio thread reads as it always has). Runtime state, as the track mutes always were: not saved.
//
// The rules (the tests' table, docs/engineering/MIXER_MUTE_SOLO.md):
//  1. No SOLO anywhere: a track is heard unless its own MUTE is on.
//  2. Any SOLO on: a track is heard only if it is soloed itself, or it reaches a soloed group - straight in, or through groups (nested).
//  3. A track's own MUTE always wins: a muted track stays silent, soloed or not.
//  4. A group's MUTE (in the song, on the GROUPS page) silences what passes through it, soloed or not - the mixer applies it.
//  5. SOLO never mutes a group, a return or the master: a soloed track keeps every group it passes through and the master (its
//     downstream path); the returns hear the sends of whatever is heard (solo-safe), and nothing else.
//  6. SOLO never adds a path: a track goes only where its one destination takes it.
//  7. A click on SOLO is exclusive (that one alone; again: no solo); with CMD / CTRL it adds or removes that one (several at once).
//     Leaving SOLO restores the MUTEs as they were.
#pragma once
#include "MixerTypes.h"
#include "MixRouting.h"

namespace prv
{
struct MuteSolo
{
    bool trackMute[kMixTracks] {}, trackSolo[kMixTracks] {}, groupSolo[kGroups] {};

    bool anySolo() const
    {
        for (bool b : trackSolo) if (b) return true;
        for (bool b : groupSolo) if (b) return true;
        return false;
    }
    bool anyGroupSolo() const { for (bool b : groupSolo) if (b) return true; return false; }
    int  solos() const { int n = 0; for (bool b : trackSolo) n += b; for (bool b : groupSolo) n += b; return n; }

    // does track t reach group g - straight in, or through the groups after it (nested)?
    static bool reaches (const MixerSettings& m, int t, int g)
    {
        if (t < 0 || t >= kMixTracks || g < 0 || g >= kGroups || ! mixroute::valid (m)) return false;
        for (int d = m.trackDest[t], hop = 0; d > 0 && d <= kGroups && hop <= kGroups; d = m.group[d - 1].dest, ++hop)
            if (d - 1 == g) return true;
        return false;
    }
    // what track t plays: true = silent (rules 1-3)
    bool silent (const MixerSettings& m, int t) const
    {
        if (t < 0 || t >= kMixTracks) return true;
        if (trackMute[t]) return true;
        if (! anySolo()) return false;
        if (trackSolo[t]) return false;
        for (int g = 0; g < kGroups; ++g) if (groupSolo[g] && reaches (m, t, g)) return false;
        return true;
    }

    void toggleMute (int t) { if (t >= 0 && t < kMixTracks) trackMute[t] = ! trackMute[t]; }
    void clearSolos() { for (auto& b : trackSolo) b = false; for (auto& b : groupSolo) b = false; }
    // rule 7: exclusive (that one alone, or none if it was the only one) unless additive
    void toggleTrackSolo (int t, bool additive)
    {
        if (t < 0 || t >= kMixTracks) return;
        if (additive) { trackSolo[t] = ! trackSolo[t]; return; }
        const bool onlyThis = trackSolo[t] && solos() == 1;
        clearSolos();
        if (! onlyThis) trackSolo[t] = true;
    }
    void toggleGroupSolo (int g, bool additive)
    {
        if (g < 0 || g >= kGroups) return;
        if (additive) { groupSolo[g] = ! groupSolo[g]; return; }
        const bool onlyThis = groupSolo[g] && solos() == 1;
        clearSolos();
        if (! onlyThis) groupSolo[g] = true;
    }
    // tracks a song no longer has: nothing of theirs kept
    void dropTracksFrom (int n) { for (int t = std::max (0, n); t < kMixTracks; ++t) { trackMute[t] = trackSolo[t] = false; } }
};
} // namespace prv
