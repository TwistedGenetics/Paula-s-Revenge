// Paula's Revenge - (Production Workflow items 5 + 36, PF-029 / PF-047) one right-click menu for an effect slot, wherever the slot
// is shown: the mixer strips' inserts and an instrument's own FX row. One clipboard for both. Every change is one undo step; removing
// an effect never touches its automation or modulation (they have their own lines), so "clear the effect" and "clear its automation"
// are never the same click.
#pragma once
#include <JuceHeader.h>
#include "../PluginProcessor.h"
#include "ChoiceBox.h"
#include "BankEdit.h"
#include "../engine/FxIdentity.h"

namespace prv::ui
{
struct FxSlotMenuHooks
{
    std::function<void (int slot)> open;        // OPEN: its page
    std::function<void (int slot)> replace;     // REPLACE...: the effect list for this slot
    std::function<void (int slot)> presets;     // PRESETS...: its page's preset menu
    std::function<void (int slot)> modulation;  // MODULATION...: its page's modulation (built-in effects)
    std::function<void (const juce::String&)> status;
    std::function<void()> changed;              // the caller shows the slot again
};

inline FxSlot& fxSlotClip()     { static FxSlot c; return c; }
inline bool&   fxSlotClipHeld() { static bool h = false; return h; }
inline bool&   fxSlotClipCut()  { static bool c = false; return c; }   // (mixer stage 1: the clipboard's effect was CUT - pasting it once moves it)
inline uint64_t& fxSlotClipSong() { static uint64_t s = 0; return s; }   // (CP8 review A: the song it was cut or copied from - PaulaProcessor::songInstance)

// the slots that belong with this one (the same track, send, group, master or instrument), in order - 8 on a mixer channel, 4 on an
// instrument (mixer stage 6)
inline std::vector<int> fxSlotSiblings (int slot)
{
    std::vector<int> out;
    const auto p = slotPlace (slot);
    for (int k = 0; k < insertCount (p.owner); ++k) out.push_back (slotNumber (p.owner, p.index, k));
    return out;
}

// what aims at the slot: automation lanes (every block), AUTO A / B knobs, modulator routes - (mixer stage 1) those of the effect there
// now, or with leftOver those a removed or replaced effect left on the slot (kept for UNDO, never played on another effect)
struct FxSlotRefs { int lanes = 0, knobs = 0, routes = 0; int total() const { return lanes + knobs + routes; } };
inline bool fxSlotRefMatches (const MixerSettings& m, int slot, int target, uint32_t id, bool leftOver)
{
    return target == slot && (leftOver ? ! fxid::ofCurrent (m, slot, id) : fxid::ofCurrent (m, slot, id));
}
inline FxSlotRefs fxSlotRefs (const Song& song, int slot, bool leftOver = false)
{
    FxSlotRefs r;
    const auto& mx = song.mixer;
    for (const auto& b : song.blocks) for (const auto& l : b.lanes) if (fxSlotRefMatches (mx, slot, l.target, l.fxId, leftOver)) ++r.lanes;
    for (const auto& t : mx.trackAuto) for (const auto& k : t) if (fxSlotRefMatches (mx, slot, k.target, k.fxId, leftOver)) ++r.knobs;
    for (const auto& m : mx.mods.mod) for (const auto& rt : m.route) if (fxSlotRefMatches (mx, slot, rt.target, rt.fxId, leftOver)) ++r.routes;
    for (const auto& in : mx.instMacro) for (const auto& k : in) for (const auto& rt : k.route) if (fxSlotRefMatches (mx, slot, rt.target, rt.fxId, leftOver)) ++r.routes;
    return r;
}
// (PW.8 A) its own modulation bank - or PW.5's mixer-wide one - moves something in it (the routes themselves: BankEdit.h)
inline bool fxSlotBankModulated (const Song& song, int slot)
{
    for (int b : { bankFor (slot), kMixerBank })
        if (const auto* bank = b >= 0 && (b != kMixerBank || ! isInstrumentSlot (slot)) ? bankOf (song, b) : nullptr)
            for (const auto& src : bank->src) for (const auto& r : src.route) if (r.valid() && ! r.off && fxSlotRefMatches (song.mixer, slot, r.target, r.fxId, false)) return true;
    return false;
}
// (mixer stage 6) the slot key's mark: A = its effect is automated (a lane or an AUTO knob), M = modulated (a modulator or MACRO route)
inline juce::String fxSlotBadge (const Song& song, int slot)
{
    if (slot < 0 || slot >= kTotalSlots || song.mixer.slot (slot).type == FxType::None) return {};
    const auto r = fxSlotRefs (song, slot);
    juce::String b;
    if (r.lanes + r.knobs > 0) b << "A";
    if (r.routes > 0 || fxSlotBankModulated (song, slot)) b << "M";
    return b;
}
inline void setSlotBadge (juce::Component& key, const juce::String& badge)
{
    if (key.getProperties()["prvBadge"].toString() == badge) return;
    if (badge.isEmpty()) key.getProperties().remove ("prvBadge"); else key.getProperties().set ("prvBadge", badge);
    key.repaint();
}
// clear them (the lanes go; knobs and routes are emptied)
inline void clearFxSlotRefs (Song& song, int slot, bool leftOver, bool automation, bool modulation)
{
    auto& mx = song.mixer;
    if (automation)
    {
        for (auto& b : song.blocks)
            b.lanes.erase (std::remove_if (b.lanes.begin(), b.lanes.end(), [&] (const AutoLane& l) { return fxSlotRefMatches (mx, slot, l.target, l.fxId, leftOver); }), b.lanes.end());
        for (auto& t : mx.trackAuto) for (auto& k : t) if (fxSlotRefMatches (mx, slot, k.target, k.fxId, leftOver)) k = AutoTarget {};
    }
    if (modulation)
    {
        for (auto& m : mx.mods.mod) for (auto& rt : m.route) if (fxSlotRefMatches (mx, slot, rt.target, rt.fxId, leftOver)) rt = ModRoute {};
        for (auto& in : mx.instMacro) for (auto& k : in) for (auto& rt : k.route) if (fxSlotRefMatches (mx, slot, rt.target, rt.fxId, leftOver)) rt = ModRoute {};
    }
}

inline bool fxPluginKnown (PaulaProcessor& proc, const std::string& key)
{
    for (const auto& d : proc.pluginHost.known.getTypes()) if (PluginHost::keyFor (d) == key) return true;
    return false;
}

inline std::vector<MenuItem> fxSlotMenuItems (PaulaProcessor& proc, int slot, const juce::String& who, FxSlotMenuHooks h)
{
    auto hk = std::make_shared<FxSlotMenuHooks> (std::move (h));
    auto say = [hk] (const juce::String& m) { if (hk->status) hk->status (m); };
    // one undo step, the change under the lock, the effects rebuilt (a plug-in taken out is released there)
    auto change = [&proc, hk] (const juce::String& what, std::function<void (MixerSettings&)> fn)
    {
        proc.history.mixer (what);
        proc.withLock ([&] { fn (proc.song.mixer); });
        proc.updateMixerEffects();
        if (hk->changed) hk->changed();
        if (hk->status) hk->status (what);
    };
    const auto& s = proc.song.mixer.slot (slot);
    const bool empty = s.type == FxType::None;
    const bool plugin = s.type == FxType::Plugin;
    const juce::String what = plugin ? "PLUG-IN " + juce::String (s.pluginName).toUpperCase() : juce::String (fxName (s.type));
    const auto refs = fxSlotRefs (proc.song, slot);
    std::vector<MenuItem> items;
    items.push_back ({ empty ? "PICK AN EFFECT..." : "OPEN", [hk, slot] { if (hk->open) hk->open (slot); } });
    if (! empty)
    {
        items.push_back ({ "REPLACE...", [hk, slot] { if (hk->replace) hk->replace (slot); } });
        items.push_back ({ s.bypass ? "BYPASS OFF (ON AGAIN)" : "BYPASS ON", [&proc, slot, who, change]
            { const bool b = ! proc.song.mixer.slot (slot).bypass; change (who + (b ? " BYPASSED" : " ON"), [slot, b] (MixerSettings& m) { m.slot (slot).bypass = b; }); } });
        items.push_back ({ "COPY EFFECT", [&proc, slot, who, say]
            { proc.capturePluginStates(); fxSlotClip() = proc.song.mixer.slot (slot); fxSlotClipHeld() = true; fxSlotClipCut() = false; fxSlotClipSong() = proc.songInstance; say (who + " COPIED"); } });
        items.push_back ({ "CUT EFFECT", [&proc, slot, who, change]
            { proc.withLock ([&] { fxid::ensure (proc.song); });   // (mixer stage 1: every target bound before it goes, so they follow its paste)
              proc.capturePluginStates(); fxSlotClip() = proc.song.mixer.slot (slot); fxSlotClipHeld() = true; fxSlotClipCut() = true; fxSlotClipSong() = proc.songInstance;
              change ("CUT " + who + " (UNDO PUTS IT BACK)", [slot] (MixerSettings& m) { m.slot (slot) = FxSlot {}; }); } });
    }
    items.push_back ({ fxSlotClipHeld() ? "PASTE EFFECT (" + (fxSlotClip().type == FxType::Plugin ? juce::String (fxSlotClip().pluginName).toUpperCase() : juce::String (fxName (fxSlotClip().type))) + ")"
                                        : juce::String ("PASTE EFFECT (NOTHING COPIED)"),
        [&proc, slot, who, say, hk]
        {
            if (! fxSlotClipHeld() || fxSlotClip().type == FxType::None) { say ("NOTHING COPIED YET - COPY AN EFFECT FIRST"); return; }
            FxSlot c = fxSlotClip();
            const bool missing = c.type == FxType::Plugin && ! fxPluginKnown (proc, c.pluginKey);
            // (mixer stage 1) a CUT effect pasted while no effect has its id: it MOVED - its id kept, its automation and modulation follow it
            // here; otherwise (a copy, or pasted twice) a new effect: a new id, the original's automation stays with the original.
            // (CP8 review A) only into the SAME song it was cut from: ids are a song's own, so in another song (another file, NEW SONG, the
            // same file opened again) the paste is always a new effect - never joined to that song's targets that happen to hold the number
            bool moved = false;
            if (c.fxId != 0 && fxSlotClipCut() && fxSlotClipSong() == proc.songInstance)
            { for (int i = 0; i < kTotalSlots && ! moved; ++i) moved = proc.song.mixer.slot (i).fxId == c.fxId; moved = ! moved; }
            if (! moved) c.fxId = 0;
            proc.history.wholeSong ("PASTE INTO " + who);
            proc.withLock ([&]
            {
                proc.song.mixer.slot (slot) = c;
                if (moved) fxid::eachTarget (proc.song, [&] (int& tslot, uint32_t& id) { if (id == c.fxId) tslot = slot; });
            });
            fxSlotClipCut() = false;   // (pasted once as itself; again: a copy)
            proc.updateMixerEffects();
            say ("PASTE INTO " + who + (moved ? " - ITS AUTOMATION AND MODULATION CAME WITH IT" : juce::String())
                 + (missing ? " - THE PLUG-IN ISN'T ON THIS COMPUTER (IT SHOWS !)" : juce::String()));
            if (hk->changed) hk->changed();
        } });
    if (! empty)
    {
        items.push_back ({ "DUPLICATE TO THE NEXT FREE SLOT", [&proc, slot, who, change, say]
            {
                int to = -1;
                for (int other : fxSlotSiblings (slot)) if (other != slot && proc.song.mixer.slot (other).type == FxType::None && to < 0) to = other;
                if (to < 0) { say ("NO FREE SLOT BESIDE " + who + " - ALL " + juce::String (insertCount (slotPlace (slot).owner)) + " ARE IN USE"); return; }
                proc.capturePluginStates();
                FxSlot c = proc.song.mixer.slot (slot);
                c.fxId = 0;   // (mixer stage 1: a copy - a new effect with its own id; the automation stays with the original)
                change (who + " DUPLICATED INTO SLOT " + juce::String (insertOfSlot (to) + 1), [to, c] (MixerSettings& m) { m.slot (to) = c; });
            } });
        if (isBuiltinFx (s.type))
            items.push_back ({ "RESET ITS SETTINGS", [slot, who, change]
                { change (who + " SETTINGS RESET (UNDO BRINGS THEM BACK)", [slot] (MixerSettings& m)
                  { const bool by = m.slot (slot).bypass; const auto t = m.slot (slot).type; const auto id = m.slot (slot).fxId; initFxSlot (m.slot (slot), t); m.slot (slot).bypass = by; m.slot (slot).fxId = id; }); } });   // (the same effect: its id kept)
        items.push_back ({ "PRESETS (SAVE / LOAD)...", [hk, slot] { if (hk->presets) hk->presets (slot); } });
        if (isBuiltinFx (s.type))
            items.push_back ({ "MODULATION...", [hk, slot] { if (hk->modulation) hk->modulation (slot); } });
    }
    if (refs.lanes + refs.knobs > 0)
        items.push_back ({ "CLEAR ITS AUTOMATION (" + juce::String (refs.lanes) + (refs.lanes == 1 ? " LANE" : " LANES") + (refs.knobs > 0 ? ", " + juce::String (refs.knobs) + " AUTO KNOB" + (refs.knobs == 1 ? "" : "S") : juce::String())
                           + ") - THE EFFECT STAYS",
            [&proc, slot, who, hk]
            {
                proc.history.wholeSong ("CLEAR " + who + " AUTOMATION");
                proc.withLock ([&] { clearFxSlotRefs (proc.song, slot, false, true, false); });
                if (hk->changed) hk->changed();
                if (hk->status) hk->status (who + ": ITS AUTOMATION CLEARED - THE EFFECT STAYS (UNDO BRINGS IT BACK)");
            } });
    if (refs.routes > 0)
        items.push_back ({ "CLEAR ITS MODULATION (" + juce::String (refs.routes) + (refs.routes == 1 ? " ROUTE" : " ROUTES") + ") - THE EFFECT STAYS",
            [&proc, slot, who, hk]
            {
                proc.history.wholeSong (who + ": ITS MODULATION ROUTES CLEARED");
                proc.withLock ([&] { clearFxSlotRefs (proc.song, slot, false, false, true); });
                if (hk->changed) hk->changed();
                if (hk->status) hk->status (who + ": ITS MODULATION ROUTES CLEARED - THE EFFECT STAYS");
            } });
    // (mixer stage 1) what a removed or replaced effect left here: kept (UNDO brings the effect back with it), never played on another effect
    const auto left = fxSlotRefs (proc.song, slot, true);
    if (left.total() > 0)
        items.push_back ({ "CLEAR WHAT A REMOVED EFFECT LEFT HERE (" + juce::String (left.total()) + ") - NOT PLAYED",
            [&proc, slot, who, hk]
            {
                proc.history.wholeSong ("CLEAR " + who + " LEFT-OVER AUTOMATION");
                proc.withLock ([&] { clearFxSlotRefs (proc.song, slot, true, true, true); });
                if (hk->changed) hk->changed();
                if (hk->status) hk->status (who + ": A REMOVED EFFECT'S AUTOMATION AND MODULATION CLEARED (UNDO BRINGS THEM BACK)");
            } });
    if (! empty)
    {
        const juce::String kept = refs.total() > 0
            ? " - ITS AUTOMATION / MODULATION (" + juce::String (refs.total()) + ") STAY WITH IT, NEVER GIVEN TO A NEW EFFECT HERE: CLEAR THEM FROM THIS MENU"
            : juce::String();
        items.push_back ({ (plugin ? "REMOVE THE PLUG-IN" : "REMOVE THE EFFECT") + juce::String (" (EMPTY SLOT)"), [slot, who, what, kept, change]
            { change ("REMOVED " + what + " FROM " + who + " (UNDO PUTS IT BACK)" + kept, [slot] (MixerSettings& m) { m.slot (slot) = FxSlot {}; }); } });
    }
    return items;
}
} // namespace prv::ui
