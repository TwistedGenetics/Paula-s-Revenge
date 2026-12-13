// Paula's Revenge - (Test Build 6, WP8) a built-in effect's device modulation: its LFO 1 / LFO 2 / ENV 1 / ENV 2 / FOLLOWER /
// STEP tabs are views of the song's own modulators (D8: 32 of them) - never a second framework, never a hidden copy. A tab
// shows the modulator of its kind that has a route to the device's slot (LFO 1 the first such LFO by number, LFO 2 the
// second; ENV 1 / 2 an ENV or an MSEG); the MODULATION page lists the same modulators, so both edit the same settings.
// Adding takes a free modulator only (none overwritten or taken over; none free: refused, the caller says why). Removing
// from a device takes away only its routes to that slot: a modulator that still moves something else is kept.
#pragma once

#include "ModTypes.h"
#include "MixerTypes.h"
#include <string>
#include <vector>

namespace prv
{
enum class DeviceTab : uint8_t { Lfo1 = 0, Lfo2, Env1, Env2, Follower, Step, Count };

const char* deviceTabName (DeviceTab);                    // "LFO 1", "ENV 2", "FOLLOWER", "STEP"
ModSource   deviceTabSource (DeviceTab);                  // what a new one on that tab is: LFO, ENV, FOLLOWER, STEPPER
bool        deviceTabHolds (DeviceTab, ModSource);        // LFO 1 / 2: an LFO; ENV 1 / 2: an ENV or an MSEG; ...
// the tabs a slot's device offers: none for an empty slot or a plug-in (its own editor is never redesigned) or an effect with
// nothing to move; ENV 1 / 2 only where notes reach it - an instrument's or a track's inserts, never a return or the master
// (TB6 Phase 1 s4.2)
std::vector<DeviceTab> deviceTabs (const FxSlot&, int slot);
bool deviceNotesReach (int slot);
// the effect's controls a modulator can move (FxParamInfo::target(): not the GATE's steps or mode)
std::vector<int> deviceTargets (FxType);

// the modulator on a tab of this slot's device, or -1
int deviceModulator (const ModSettings&, int slot, DeviceTab);
// modulators moving this slot that are on none of its tabs (a third LFO, a RANDOM, a MACRO ...): on the MODULATION page
int deviceOthers (const ModSettings&, int slot);
// a modulator's routes to this slot (their numbers 0 .. 7 into out; how many)
int deviceRoutes (const Modulator&, int slot, int out[kModRoutes]);
// how many of a modulator's routes go elsewhere (another effect, an instrument's insert, a track's strip, a plug-in)
int routesElsewhere (const Modulator&, int slot);

// a new modulator for a tab: the first free one (no source, no routes) with that tab's source and its defaults, one route to
// (slot, param) by `amount`; an ENV / LFO / STEPPER follows `notesTrack`'s notes (-1 any). -1 when all 32 are in use (or the
// tab can't take one here) - nothing changed then
int addDeviceModulator (ModSettings&, const FxSlot&, int slot, DeviceTab, int param, float amount, int notesTrack, const std::string& routeName);
// another route from modulator m to (slot, param): its number, -1 when it has 8, -2 when it moves that control already
int addDeviceRoute (Modulator&, int slot, int param, float amount, const std::string& routeName);
// take modulator m off this device: its routes to the slot go (the rest move up); with none left anywhere it is cleared and
// free again. Returns true when it was cleared, false when it is kept for its other routes
bool removeDeviceModulator (ModSettings&, int m, int slot);
// a route's name as the MODULATION page shows it: "TRACK 1 FILTER: CUTOFF" (owner + effect + control)
std::string deviceRouteName (const std::string& owner, FxType, int param);
// the NOTES FROM value for a track (-1 = ANY TRACK), as the knob stores it
float notesFromValue (int track);
} // namespace prv
