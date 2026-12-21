// Paula's Revenge - (Production Workflow, mixer stage 1; CP7 review decision 1) persistent effect identities.
//
// Every effect in a slot has an id (FxSlot::fxId); every slot target - an automation lane, an AUTO A / B knob, a modulator route -
// holds the id of the effect it was set to. The rules:
//  * an effect put in an empty slot, a REPLACE (another effect), a paste or a copy: a NEW id - the old effect's automation is never
//    passed to it; RESET keeps the id (the same effect); a MOVE keeps the id and its targets follow it to the new slot;
//  * removing an effect keeps its targets (unused while no effect with that id is anywhere) - UNDO brings the effect, and so its id, back;
//  * a target whose id is no effect's is not played (never redirected to whatever is in the slot now); a target with id 0 (not bound)
//    plays on whatever is in its slot, as every target did before;
//  * the legacy mapping: id = slot + 1. A song read without ids gets it, so it plays exactly as before. A new effect takes slot + 1 when
//    nothing uses that id, so a song that never moves or orphans anything keeps the legacy mapping and is written exactly as before -
//    only a song whose ids differ from it is written with the REQUIRED "FXID" chunk (v43).
// Message thread only (the audio thread only compares ids).
#pragma once
#include "Song.h"
#include <set>
#include <map>

namespace prv::fxid
{
inline uint32_t legacy (int slot) { return (uint32_t) slot + 1; }
// (CP8 review B) the largest id a song may hold - a file with a larger one is damaged; the allocator never goes past it
constexpr uint32_t kMaxFxId = 0x3FFFFFFFu;

template <typename Fn> void eachTarget (Song& s, Fn&& fn)   // fn (int& slot, uint32_t& id) for every target that names an effect slot
{
    for (auto& b : s.blocks) for (auto& l : b.lanes) if (l.target >= 0 && l.target < kTotalSlots) fn (l.target, l.fxId);
    for (auto& t : s.mixer.trackAuto) for (auto& k : t) if (k.target >= 0 && k.target < kTotalSlots) fn (k.target, k.fxId);
    for (auto& m : s.mixer.mods.mod) for (auto& r : m.route) if (r.target >= 0 && r.target < kTotalSlots) fn (r.target, r.fxId);
    for (auto& in : s.mixer.instMacro) for (auto& k : in) for (auto& r : k.route) if (r.target >= 0 && r.target < kTotalSlots) fn (r.target, r.fxId);
}
template <typename Fn> void eachTarget (const Song& s, Fn&& fn)
{
    eachTarget (const_cast<Song&> (s), [&] (int& slot, uint32_t& id) { fn ((int) slot, (uint32_t) id); });
}

// the ids in use: by effects and by targets (an orphan target keeps its id taken)
inline std::set<uint32_t> used (const Song& s)
{
    std::set<uint32_t> u;
    for (int i = 0; i < kTotalSlots; ++i) if (s.mixer.slot (i).fxId != 0) u.insert (s.mixer.slot (i).fxId);
    eachTarget (s, [&] (int, uint32_t id) { if (id != 0) u.insert (id); });
    return u;
}

inline uint32_t fresh (const Song& s, int slot)
{
    const auto u = used (s);
    if (u.count (legacy (slot)) == 0) return legacy (slot);
    uint32_t top = (uint32_t) kTotalSlots;
    for (auto id : u) top = std::max (top, id);
    if (top < kMaxFxId) return top + 1;
    // (CP8 review B: never past kMaxFxId - the lowest id above the legacy range nobody holds; a song holds far fewer ids than that range)
    for (uint32_t id = (uint32_t) kTotalSlots + 1; id <= kMaxFxId; ++id) if (u.count (id) == 0) return id;
    return 0;
}

// a song read without ids: the legacy mapping - every effect slot + 1, every target bound to its slot's id
inline void assignLegacy (Song& s)
{
    for (int i = 0; i < kTotalSlots; ++i) { auto& fx = s.mixer.slot (i); fx.fxId = fx.type != FxType::None ? legacy (i) : 0u; }
    eachTarget (s, [] (int& slot, uint32_t& id) { id = legacy (slot); });
}

// after a change in the mixer: an empty slot has no id; an effect without one (just put in) gets a fresh one; two effects with the same
// id (a copy) - the later slot's gets a fresh one; a target not yet bound is bound to its slot's effect
inline void ensure (Song& s)
{
    // (two effects with one id - a copy made outside the FX-slot menu: the one its targets point at keeps it, the other gets a fresh one)
    std::map<uint32_t, int> owner;
    eachTarget (s, [&] (int slot, uint32_t id) { if (id != 0 && s.mixer.slot (slot).fxId == id) owner.emplace (id, slot); });
    std::set<uint32_t> seen;
    for (int pass = 0; pass < 2; ++pass)   // (pass 0: owners first)
        for (int i = 0; i < kTotalSlots; ++i)
        {
            auto& fx = s.mixer.slot (i);
            if (fx.type == FxType::None) { fx.fxId = 0; continue; }
            const auto o = owner.find (fx.fxId);
            const bool isOwner = fx.fxId != 0 && o != owner.end() && o->second == i;
            if (pass == 0) { if (isOwner) seen.insert (fx.fxId); continue; }
            if (isOwner) continue;
            if (fx.fxId != 0 && seen.count (fx.fxId) == 0) { seen.insert (fx.fxId); continue; }
            fx.fxId = 0;
            fx.fxId = fresh (s, i);
            seen.insert (fx.fxId);
        }
    eachTarget (s, [&s] (int& slot, uint32_t& id) { if (id == 0) id = s.mixer.slot (slot).fxId; });
}

// every effect with an id of its own and no empty slot with one (as ensure leaves it)?
inline bool consistent (const Song& s)
{
    std::set<uint32_t> seen;
    for (int i = 0; i < kTotalSlots; ++i)
    {
        const auto& fx = s.mixer.slot (i);
        if (fx.type == FxType::None) { if (fx.fxId != 0) return false; continue; }
        if (fx.fxId == 0 || ! seen.insert (fx.fxId).second) return false;
    }
    return true;
}

// (CP8 review B) a target the user points at an effect now: bound at once to that effect (given its id now if it has none yet), so a
// later REPLACE or REMOVE can never pass the target on to another effect. 0: the slot holds no effect (or isn't an effect slot)
inline uint32_t bindNow (Song& s, int slot)
{
    if (slot < 0 || slot >= kTotalSlots || s.mixer.slot (slot).type == FxType::None) return 0;
    auto& fx = s.mixer.slot (slot);
    if (fx.fxId == 0) fx.fxId = fresh (s, slot);
    return fx.fxId;
}

// does a target on this slot belong to the effect there now (or to none in particular)? - else it is a removed / replaced effect's
inline bool ofCurrent (const MixerSettings& m, int slot, uint32_t id) { return id == 0 || m.slot (slot).fxId == id; }

// does a target still have its effect (in its slot)?
inline bool live (const MixerSettings& m, int slot, uint32_t id) { return id == 0 || (slot >= 0 && slot < kTotalSlots && m.slot (slot).fxId == id); }

// is every id the legacy mapping's (so nothing needs writing)?
inline bool legacyOnly (const Song& s)
{
    for (int i = 0; i < kTotalSlots; ++i)
    {
        const auto& fx = s.mixer.slot (i);
        if (fx.type != FxType::None && fx.fxId != 0 && fx.fxId != legacy (i)) return false;
    }
    bool ok = true;
    // (a target left by its removed effect, on an empty slot, with the legacy id: read back the same without ids)
    eachTarget (s, [&] (int slot, uint32_t id)
    {
        const auto& fx = s.mixer.slot (slot);
        if (id != 0 && (id != legacy (slot) || (fx.type != FxType::None && fx.fxId != id))) ok = false;
    });
    return ok;
}

// move an effect to another slot (swapping with what is there): its id goes with it, and every target with that id follows
inline void move (Song& s, int from, int to)
{
    if (from == to || from < 0 || to < 0 || from >= kTotalSlots || to >= kTotalSlots) return;
    const uint32_t a = s.mixer.slot (from).fxId, b = s.mixer.slot (to).fxId;
    std::swap (s.mixer.slot (from), s.mixer.slot (to));
    eachTarget (s, [&] (int& slot, uint32_t& id)
    {
        if (id == 0) return;
        if (a != 0 && id == a) slot = to;
        else if (b != 0 && id == b) slot = from;
    });
}
} // namespace prv::fxid
