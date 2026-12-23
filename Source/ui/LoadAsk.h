// Paula's Revenge - loading a new sound into an instrument that has one (PW.4 C06, the owner's failed test 14)
//
// A sample, a built-in synth or a VST3 / AU loaded into an occupied instrument asks first: KEEP SETTINGS & LOAD (the instrument's
// level, envelopes, EQ, effects and compatible assignments kept - REPLACE - KEEP SETTINGS's rules, SongOps planReplaceKeep),
// CLEAR SETTINGS & LOAD (a new instrument, as LOAD always made for a synth), or CANCEL (nothing changes). An empty instrument loads
// at once. The sound is made (the file read, the synth chosen) before the question, so a failed load never touches the instrument;
// either answer is one undo step.
#pragma once

#include <JuceHeader.h>
#include <functional>
#include "../engine/Song.h"
#include "ChoiceBox.h"

namespace prv::ui
{
inline bool instrumentOccupied (const Instrument& in) { return in.hasData() || in.isPlugin(); }

inline juce::String instrumentHolds (const Instrument& in)
{
    if (in.isMidiOut()) return "A MIDI OUT";
    if (in.isCvOut()) return "A CV OUT";
    if (in.isPlugin()) return "THE " + juce::String (in.pluginName).toUpperCase();
    return "A SAMPLE" + (in.name.empty() ? juce::String() : " (" + juce::String (in.name).toUpperCase() + ")");
}

// keep / clear do the loading; cancelled is told the answer was CANCEL; normal is the load as it always was, for an empty instrument
// (and with no window to ask in - a test without one)
inline void askLoadInto (const Instrument& current, int instrument, const juce::String& what,
                         std::function<void()> keep, std::function<void()> clear, std::function<void()> cancelled, std::function<void()> normal)
{
    if (! instrumentOccupied (current) || ! menuHook()) { if (normal) normal(); return; }
    const auto hex = juce::String::toHexString (instrument + 1).toUpperCase().paddedLeft ('0', 2);
    std::vector<MenuItem> items;
    // (MIDI OUT and CV OUT have no sound for settings to shape: REPLACE - KEEP SETTINGS doesn't offer them, nor does this)
    if (! current.isMidiOut() && ! current.isCvOut())
        items.push_back ({ "KEEP SETTINGS & LOAD - VOL, OUT, ENVELOPES, EQ, EFFECTS AND WHAT STILL FITS KEPT; WHAT CAN'T BE IS SAID", std::move (keep) });
    items.push_back ({ "CLEAR SETTINGS & LOAD - A NEW INSTRUMENT", std::move (clear) });
    items.push_back ({ "CANCEL - NOTHING LOADED, INSTRUMENT " + hex + " AS IT IS", std::move (cancelled) });
    showMenu ("INSTRUMENT " + hex + " HOLDS " + instrumentHolds (current) + ": LOAD " + what.toUpperCase() + " INTO IT?", std::move (items));
}
} // namespace prv::ui
