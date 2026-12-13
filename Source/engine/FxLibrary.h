// Paula's Revenge - (Test Build 6, WP10) the factory FX library: 512 presets for the built-in effects, each with a name, a
// category, a line on what it does, every control's value and - where the sound is about movement - the song modulators it
// brings (an LFO, a STEPPER, a FOLLOWER or an ENV with its routes to the effect's controls). It includes every factory preset
// the effects had before (fxFactoryPresets), unchanged.
//
// Loading one (loadFxLibraryPreset) sets the slot's effect and controls as any preset does, then takes FREE modulators for the
// ones it brings - never one in use: when fewer are free than it needs, it loads the controls only and says so, and every
// existing modulator and route is left as it was. What it loads is the song's own copy to edit.
#pragma once

#include "MixerTypes.h"
#include "ModTypes.h"
#include <string>
#include <vector>

namespace prv
{
struct Song;

struct FxLibraryMod
{
    ModSource source = ModSource::Off;
    std::vector<std::pair<int, float>> p;       // the modulator's controls set (index, value); the rest at its defaults
    std::vector<float> steps;                    // a STEPPER's steps (up to 16)
    struct Route { int param = 0; float amount = 0; };
    std::vector<Route> routes;                   // to the effect's controls (-1 .. 1 of each control's range)
};

struct FxLibraryPreset
{
    std::string name, category, description;
    FxType type = FxType::None;
    std::vector<float> p;                        // every control of the effect, in order
    std::vector<FxLibraryMod> mods;              // the modulators it brings (none for most)
    bool legacy = false;                         // one of the factory presets the effects had before Test Build 6
    FxPreset controls() const { return { name, type, p }; }
};

const std::vector<FxLibraryPreset>& fxLibrary();
const std::vector<std::string>& fxLibraryCategories();

struct FxLibraryLoad
{
    int needed = 0, taken = 0;                   // modulators the preset brings / that it took
    bool modsSkipped = false;                    // too few free: the controls only
    std::vector<int> modulators;                 // the ones it took
    std::string notice;                          // what to tell the user ("" when there is nothing to say)
};
// owner: how the slot's routes are named ("TRACK 1"); notesTrack: the track an ENV / LFO follows the notes of (-1 any)
FxLibraryLoad loadFxLibraryPreset (MixerSettings&, int slot, const FxLibraryPreset&, const std::string& owner, int notesTrack = -1);
FxLibraryLoad loadFxLibraryPreset (Song&, int slot, const FxLibraryPreset&, const std::string& owner, int notesTrack = -1);
} // namespace prv
