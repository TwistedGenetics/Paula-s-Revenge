// Paula's Revenge - (Production Workflow items 5 + 36, PF-029 / PF-047) one right-click menu for an effect slot, wherever the slot
// is shown: the mixer strips' inserts and an instrument's own FX row. One clipboard for both. Every change is one undo step; removing
// an effect never touches its automation or modulation (they have their own lines), so "clear the effect" and "clear its automation"
// are never the same click.
#pragma once
#include <JuceHeader.h>
#include "../PluginProcessor.h"
#include "ChoiceBox.h"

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

// the slots that belong with this one (the same track, send, master or instrument), in order
inline std::vector<int> fxSlotSiblings (int slot)
{
    std::vector<int> out;
    for (int k = 0; k < kInserts; ++k)
    {
        if (isTrackSlot (slot)) out.push_back (trackSlot (trackOfSlot (slot), k));
        else if (isInstrumentSlot (slot)) out.push_back (instrumentSlot ((slot - kMixerSlots) / kInserts, k));
        else if (slot >= kTrackSlots && slot < kTrackSlots + kReturnSlots) out.push_back (returnSlot ((slot - kTrackSlots) / kInserts, k));
        else out.push_back (masterSlot (k));
    }
    return out;
}

// what aims at the slot: automation lanes (every block), AUTO A / B knobs, modulator routes
struct FxSlotRefs { int lanes = 0, knobs = 0, routes = 0; };
inline FxSlotRefs fxSlotRefs (const Song& song, int slot)
{
    FxSlotRefs r;
    for (const auto& b : song.blocks) for (const auto& l : b.lanes) if (l.target == slot) ++r.lanes;
    for (const auto& t : song.mixer.trackAuto) for (const auto& k : t) if (k.target == slot) ++r.knobs;
    for (const auto& m : song.mixer.mods.mod) for (const auto& rt : m.route) if (rt.target == slot) ++r.routes;
    return r;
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
            { proc.capturePluginStates(); fxSlotClip() = proc.song.mixer.slot (slot); fxSlotClipHeld() = true; say (who + " COPIED"); } });
        items.push_back ({ "CUT EFFECT", [&proc, slot, who, change]
            { proc.capturePluginStates(); fxSlotClip() = proc.song.mixer.slot (slot); fxSlotClipHeld() = true;
              change ("CUT " + who + " (UNDO PUTS IT BACK)", [slot] (MixerSettings& m) { m.slot (slot) = FxSlot {}; }); } });
    }
    items.push_back ({ fxSlotClipHeld() ? "PASTE EFFECT (" + (fxSlotClip().type == FxType::Plugin ? juce::String (fxSlotClip().pluginName).toUpperCase() : juce::String (fxName (fxSlotClip().type))) + ")"
                                        : juce::String ("PASTE EFFECT (NOTHING COPIED)"),
        [&proc, slot, who, change, say]
        {
            if (! fxSlotClipHeld() || fxSlotClip().type == FxType::None) { say ("NOTHING COPIED YET - COPY AN EFFECT FIRST"); return; }
            const FxSlot c = fxSlotClip();
            const bool missing = c.type == FxType::Plugin && ! fxPluginKnown (proc, c.pluginKey);
            change ("PASTE INTO " + who + (missing ? " - THE PLUG-IN ISN'T ON THIS COMPUTER (IT SHOWS !)" : juce::String()), [slot, c] (MixerSettings& m) { m.slot (slot) = c; });
        } });
    if (! empty)
    {
        items.push_back ({ "DUPLICATE TO THE NEXT FREE SLOT", [&proc, slot, who, change, say]
            {
                int to = -1;
                for (int other : fxSlotSiblings (slot)) if (other != slot && proc.song.mixer.slot (other).type == FxType::None && to < 0) to = other;
                if (to < 0) { say ("NO FREE SLOT BESIDE " + who + " - ALL " + juce::String (kInserts) + " ARE IN USE"); return; }
                proc.capturePluginStates();
                const FxSlot c = proc.song.mixer.slot (slot);
                change (who + " DUPLICATED INTO SLOT " + juce::String (to % kInserts + 1), [to, c] (MixerSettings& m) { m.slot (to) = c; });
            } });
        if (isBuiltinFx (s.type))
            items.push_back ({ "RESET ITS SETTINGS", [slot, who, change]
                { change (who + " SETTINGS RESET (UNDO BRINGS THEM BACK)", [slot] (MixerSettings& m) { const bool by = m.slot (slot).bypass; const auto t = m.slot (slot).type; initFxSlot (m.slot (slot), t); m.slot (slot).bypass = by; }); } });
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
                proc.withLock ([&]
                {
                    for (auto& b : proc.song.blocks) b.lanes.erase (std::remove_if (b.lanes.begin(), b.lanes.end(), [slot] (const AutoLane& l) { return l.target == slot; }), b.lanes.end());
                    for (auto& t : proc.song.mixer.trackAuto) for (auto& k : t) if (k.target == slot) k = AutoTarget {};
                });
                if (hk->changed) hk->changed();
                if (hk->status) hk->status (who + ": ITS AUTOMATION CLEARED - THE EFFECT STAYS (UNDO BRINGS IT BACK)");
            } });
    if (refs.routes > 0)
        items.push_back ({ "CLEAR ITS MODULATION (" + juce::String (refs.routes) + (refs.routes == 1 ? " ROUTE" : " ROUTES") + ") - THE EFFECT STAYS",
            [slot, who, change]
            { change (who + ": ITS MODULATION ROUTES CLEARED - THE EFFECT STAYS", [slot] (MixerSettings& m) { for (auto& mo : m.mods.mod) for (auto& r : mo.route) if (r.target == slot) r = ModRoute {}; }); } });
    if (! empty)
    {
        const juce::String kept = refs.lanes + refs.knobs + refs.routes > 0
            ? " - ITS AUTOMATION / MODULATION STAY (" + juce::String (refs.lanes + refs.knobs + refs.routes) + "), UNUSED UNTIL AN EFFECT IS BACK: CLEAR THEM FROM THIS MENU"
            : juce::String();
        items.push_back ({ (plugin ? "REMOVE THE PLUG-IN" : "REMOVE THE EFFECT") + juce::String (" (EMPTY SLOT)"), [slot, who, what, kept, change]
            { change ("REMOVED " + what + " FROM " + who + " (UNDO PUTS IT BACK)" + kept, [slot] (MixerSettings& m) { m.slot (slot) = FxSlot {}; }); } });
    }
    return items;
}
} // namespace prv::ui
