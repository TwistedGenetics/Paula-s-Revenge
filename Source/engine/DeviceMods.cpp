// Paula's Revenge - (Test Build 6, WP8) a built-in effect's device modulation as views of the song's modulators (DeviceMods.h)
#include "DeviceMods.h"
#include "Modulation.h"
#include <algorithm>

namespace prv
{
namespace
{
    // the track whose inserts a slot is (-1: an instrument's, a return's, the master's)
    int slotTrack (int slot)
    {
        if (slot >= 0 && slot < kTrackSlots) return slot / kInserts;
        if (slot >= kExtraTrackSlots && slot < kTotalSlots) return kOldMixTracks + (slot - kExtraTrackSlots) / kInserts;
        return -1;
    }
    bool movesSlot (const Modulator& md, int slot)
    {
        for (const auto& r : md.route) if (r.valid() && r.target == slot) return true;
        return false;
    }
}

const char* deviceTabName (DeviceTab t)
{
    switch (t)
    {
        case DeviceTab::Lfo1:     return "LFO 1";
        case DeviceTab::Lfo2:     return "LFO 2";
        case DeviceTab::Env1:     return "ENV 1";
        case DeviceTab::Env2:     return "ENV 2";
        case DeviceTab::Follower: return "FOLLOWER";
        case DeviceTab::Step:     return "STEP";
        default:                  return "";
    }
}

ModSource deviceTabSource (DeviceTab t)
{
    switch (t)
    {
        case DeviceTab::Lfo1: case DeviceTab::Lfo2: return ModSource::Lfo;
        case DeviceTab::Env1: case DeviceTab::Env2: return ModSource::Env;
        case DeviceTab::Follower:                   return ModSource::Follower;
        case DeviceTab::Step:                       return ModSource::Stepper;
        default:                                    return ModSource::Off;
    }
}

bool deviceTabHolds (DeviceTab t, ModSource s)
{
    switch (t)
    {
        case DeviceTab::Lfo1: case DeviceTab::Lfo2: return s == ModSource::Lfo;
        case DeviceTab::Env1: case DeviceTab::Env2: return s == ModSource::Env || s == ModSource::Mseg;
        case DeviceTab::Follower:                   return s == ModSource::Follower;
        case DeviceTab::Step:                       return s == ModSource::Stepper;
        default:                                    return false;
    }
}

bool deviceNotesReach (int slot) { return isInstrumentSlot (slot) || isTrackSlot (slot); }

std::vector<int> deviceTargets (FxType t)
{
    std::vector<int> out;
    if (t == FxType::None || t == FxType::Plugin) return out;
    const auto& ps = fxParams (t);
    for (int i = 0; i < (int) ps.size() && i < kFxParams; ++i) if (ps[(size_t) i].target()) out.push_back (i);
    return out;
}

std::vector<DeviceTab> deviceTabs (const FxSlot& s, int slot)
{
    std::vector<DeviceTab> out;
    if (deviceTargets (s.type).empty()) return out;
    const bool notes = deviceNotesReach (slot);
    for (int i = 0; i < (int) DeviceTab::Count; ++i)
    {
        const auto t = (DeviceTab) i;
        if ((t == DeviceTab::Env1 || t == DeviceTab::Env2) && ! notes) continue;
        out.push_back (t);
    }
    return out;
}

int deviceModulator (const ModSettings& ms, int slot, DeviceTab t)
{
    const int want = (t == DeviceTab::Lfo2 || t == DeviceTab::Env2) ? 1 : 0;   // (the second of its kind)
    int seen = 0;
    for (int m = 0; m < kMods; ++m)
    {
        const auto& md = ms.mod[m];
        if (! md.on() || ! deviceTabHolds (t, md.source) || ! movesSlot (md, slot)) continue;
        if (seen++ == want) return m;
    }
    return -1;
}

int deviceOthers (const ModSettings& ms, int slot)
{
    int n = 0;
    for (int m = 0; m < kMods; ++m)
    {
        const auto& md = ms.mod[m];
        if (! md.on() || ! movesSlot (md, slot)) continue;
        bool shown = false;
        for (int i = 0; i < (int) DeviceTab::Count && ! shown; ++i) shown = deviceModulator (ms, slot, (DeviceTab) i) == m;
        n += ! shown;
    }
    return n;
}

int deviceRoutes (const Modulator& md, int slot, int out[kModRoutes])
{
    int n = 0;
    for (int k = 0; k < kModRoutes; ++k) if (md.route[k].valid() && md.route[k].target == slot) out[n++] = k;
    return n;
}

int routesElsewhere (const Modulator& md, int slot)
{
    int n = 0;
    for (const auto& r : md.route) n += r.valid() && r.target != slot;
    return n;
}

float notesFromValue (int track)
{
    return track < 0 || track >= kMixTracks ? 0.0f : (float) (track + 1) / (float) kMixTracks;
}

std::string deviceRouteName (const std::string& owner, FxType t, int param)
{
    const auto& ps = fxParams (t);
    const std::string p = param >= 0 && param < (int) ps.size() ? ps[(size_t) param].name : std::string ("?");
    return owner + " " + fxName (t) + ": " + p;
}

int addDeviceRoute (Modulator& md, int slot, int param, float amount, const std::string& routeName)
{
    int free = -1;
    for (int k = 0; k < kModRoutes; ++k)
    {
        if (md.route[k].valid() && md.route[k].target == slot && md.route[k].param == param) return -2;
        if (free < 0 && ! md.route[k].valid()) free = k;
    }
    if (free < 0) return -1;
    auto& r = md.route[free];
    r = ModRoute {};
    r.target = slot; r.param = param; r.amount = std::clamp (amount, -1.0f, 1.0f); r.base = 0.5f; r.name = routeName;
    return free;
}

int addDeviceModulator (ModSettings& ms, const FxSlot& s, int slot, DeviceTab t, int param, float amount, int notesTrack, const std::string& routeName)
{
    const auto tabs = deviceTabs (s, slot);
    if (std::find (tabs.begin(), tabs.end(), t) == tabs.end()) return -1;
    const auto targets = deviceTargets (s.type);
    if (std::find (targets.begin(), targets.end(), param) == targets.end()) return -1;
    // LFO 2 / ENV 2 come after LFO 1 / ENV 1: a second of its kind only once there is a first
    if (t == DeviceTab::Lfo2 && deviceModulator (ms, slot, DeviceTab::Lfo1) < 0) return -1;
    if (t == DeviceTab::Env2 && deviceModulator (ms, slot, DeviceTab::Env1) < 0) return -1;
    if (deviceModulator (ms, slot, t) >= 0) return -1;   // (the tab has one already)
    const int m = ms.firstFree();
    if (m < 0) return -1;
    auto& md = ms.mod[m];
    md = Modulator {};
    initModulator (md, deviceTabSource (t));
    // the notes it follows: the track the device is on, else what the caller says (an instrument's: any track)
    const int track = slotTrack (slot) >= 0 ? slotTrack (slot) : notesTrack;
    const auto& ps = modParams (md.source);
    for (size_t i = 0; i < ps.size() && i < (size_t) kModParams; ++i)
        if (ps[i].name == "NOTES FROM") md.p[i] = notesFromValue (track);
    if (md.source == ModSource::Follower && track >= 0) md.p[0] = (float) track / (float) (kMixTracks - 1);   // (its TRACK: the device's)
    addDeviceRoute (md, slot, param, amount, routeName);
    return m;
}

bool removeDeviceModulator (ModSettings& ms, int m, int slot)
{
    if (m < 0 || m >= kMods) return false;
    auto& md = ms.mod[m];
    ModRoute kept[kModRoutes];
    int n = 0;
    for (const auto& r : md.route) if (r.valid() && r.target != slot) kept[n++] = r;
    if (n == 0) { md = Modulator {}; return true; }
    for (int k = 0; k < kModRoutes; ++k) md.route[k] = k < n ? kept[k] : ModRoute {};
    return false;
}
} // namespace prv
