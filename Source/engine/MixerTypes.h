// Paula's Revenge - mixer settings stored in the song (plain C++)
//
// Signal flow: instrument -> its 4 inserts -> the track it plays on: EQ -> 8 inserts -> pre-fader sends -> fader -> post-fader sends -> its
// destination (the master, or one of 8 groups: 8 inserts, sends, fader, destination). Two return buses (SEND A / B) with 8 inserts each, and a
// master bus with 8 inserts (3 of each before mixer stage 6),
// followed by the machine's output stage (Amiga / Akai) in the Player.
#pragma once

#include <algorithm>
#include <cstdint>
#include <string>
#include <vector>
#include "ModTypes.h"

namespace prv
{
constexpr int kMixTracks = 16;     // = kMaxTracks
constexpr int kOldMixTracks = 8;   // (the slot numbers of tracks 1-8 come first; tracks 9-16's after the instruments')
// (Production Workflow item 10, mixer stage 6; CP7 review decision 3) 8 inserts on every mixer channel - tracks, returns, groups, master -
// and 4 on every instrument. The first 3 of each are the inserts every song before stage 6 has: their slot numbers and their records
// in the song are the old ones. The rest have new numbers after all of those (nothing saved is renumbered) and are saved in the
// REQUIRED chunk INS8, written only when one of them holds an effect
constexpr int kLegacyInserts  = 3;
constexpr int kChannelInserts = 8;
constexpr int kInstInserts    = 4;
constexpr int kMoreInserts    = kChannelInserts - kLegacyInserts;   // a channel's inserts 4-8
constexpr int kSends     = 2;
constexpr int kReturns   = 2;
constexpr int kGroups    = 8;      // (mixer stage 5) the subgroups
inline bool isGroupStripTarget (int target) { return target >= kModGroupStripBase && target < kModGroupStripBase + kGroups; }   // (CP16 review s7)
inline bool isGroupSendTarget (int target, int param) { return isGroupStripTarget (target) && (param == 1 || param == 2); }
static_assert (kModStripBase + kMixTracks <= kModGroupStripBase && kModGroupStripBase + kGroups <= kModMacroBase, "group strip targets overlap");
// (Modulation V4) a return's strip: target = kModReturnStripBase + return; param 0 VOLUME (x0 .. x2, as a track's), 1 BALANCE (added, -1 .. 1);
// and the master's: target kModMasterStrip, param 0 VOLUME. Both ramp across each block from the last block's values, after the fader.
// Bank routes only (IBNK / MBNK, REQUIRED): the pool's record never held them, and an earlier build refuses a song with a bank
constexpr int kModReturnStripBase = 2200, kModReturnStripParams = 2, kModMasterStrip = 2210;
inline bool isReturnStripTarget (int target) { return target >= kModReturnStripBase && target < kModReturnStripBase + kReturns; }
static_assert (kModGroupStripBase + kGroups <= kModReturnStripBase && kModReturnStripBase + kReturns <= kModMasterStrip && kModMasterStrip < kModInstStripBase, "strip targets overlap");
constexpr int kFxParams  = 12;     // (a slot's own record in the song keeps the first 6; v24 adds the rest)
constexpr int kFxSavedParams = 6;
// slot numbering across the whole mixer: tracks 1-8, then returns, then master, then the instruments', then tracks 9-16
// (the numbers are in songs - automation, modulation - so the ones from before 16 tracks stay where they were)
constexpr int kTrackSlots  = kOldMixTracks * kLegacyInserts;   // tracks 1-8's
constexpr int kReturnSlots = kReturns * kLegacyInserts;
constexpr int kMixerSlots  = kTrackSlots + kReturnSlots + kLegacyInserts;   // the mixer's own slots
// each instrument has its own inserts too, before the strip of the track it plays on
constexpr int kMixInstruments  = 63;   // = kMaxInstruments
constexpr int kInstrumentSlots = kMixInstruments * kLegacyInserts;
constexpr int kExtraTrackSlots = kMixerSlots + kInstrumentSlots;   // where tracks 9-16's start
constexpr int kLegacySlots = kExtraTrackSlots + (kMixTracks - kOldMixTracks) * kLegacyInserts;   // every slot number before stage 6 (246)
// (stage 6) the new slots, after those: every track's inserts 4-8, the returns' 4-8, the master's 4-8, the groups' 1-8, the instruments' 4th
constexpr int kXTrackBase  = kLegacySlots;
constexpr int kXReturnBase = kXTrackBase + kMixTracks * kMoreInserts;
constexpr int kXMasterBase = kXReturnBase + kReturns * kMoreInserts;
constexpr int kGroupSlotBase   = kXMasterBase + kMoreInserts;
constexpr int kXInstBase   = kGroupSlotBase + kGroups * kChannelInserts;
constexpr int kTotalSlots  = kXInstBase + kMixInstruments * (kInstInserts - kLegacyInserts);   // (468; targets of other kinds start at 1000)
static_assert (kTotalSlots < 1000, "slot numbers must stay below kAutoInstrumentBase");

enum class SlotOwner : uint8_t { None = 0, Track, Return, Master, Group, Instrument };
struct SlotPlace { SlotOwner owner = SlotOwner::None; int index = 0, k = 0; };   // whose slot, which one of them (track / return / group / instrument number), which insert
inline int insertCount (SlotOwner o) { return o == SlotOwner::Instrument ? kInstInserts : o == SlotOwner::None ? 0 : kChannelInserts; }
// the slot number of an owner's insert k (-1: none)
inline int slotNumber (SlotOwner o, int i, int k)
{
    if (k < 0 || k >= insertCount (o)) return -1;
    switch (o)
    {
        case SlotOwner::Track:
            if (i < 0 || i >= kMixTracks) return -1;
            if (k >= kLegacyInserts) return kXTrackBase + i * kMoreInserts + k - kLegacyInserts;
            return i < kOldMixTracks ? i * kLegacyInserts + k : kExtraTrackSlots + (i - kOldMixTracks) * kLegacyInserts + k;
        case SlotOwner::Return:
            if (i < 0 || i >= kReturns) return -1;
            return k < kLegacyInserts ? kTrackSlots + i * kLegacyInserts + k : kXReturnBase + i * kMoreInserts + k - kLegacyInserts;
        case SlotOwner::Master:
            return k < kLegacyInserts ? kTrackSlots + kReturnSlots + k : kXMasterBase + k - kLegacyInserts;
        case SlotOwner::Group:
            return i < 0 || i >= kGroups ? -1 : kGroupSlotBase + i * kChannelInserts + k;
        case SlotOwner::Instrument:
            if (i < 0 || i >= kMixInstruments) return -1;
            return k < kLegacyInserts ? kMixerSlots + i * kLegacyInserts + k : kXInstBase + i * (kInstInserts - kLegacyInserts) + k - kLegacyInserts;
        default: return -1;
    }
}
// whose a slot number is (owner None: not a slot)
inline SlotPlace slotPlace (int s)
{
    SlotPlace p;
    if (s < 0 || s >= kTotalSlots) return p;
    if (s < kTrackSlots) return { SlotOwner::Track, s / kLegacyInserts, s % kLegacyInserts };
    if (s < kTrackSlots + kReturnSlots) return { SlotOwner::Return, (s - kTrackSlots) / kLegacyInserts, (s - kTrackSlots) % kLegacyInserts };
    if (s < kMixerSlots) return { SlotOwner::Master, 0, s - kTrackSlots - kReturnSlots };
    if (s < kExtraTrackSlots) return { SlotOwner::Instrument, (s - kMixerSlots) / kLegacyInserts, (s - kMixerSlots) % kLegacyInserts };
    if (s < kLegacySlots) return { SlotOwner::Track, kOldMixTracks + (s - kExtraTrackSlots) / kLegacyInserts, (s - kExtraTrackSlots) % kLegacyInserts };
    if (s < kXReturnBase) return { SlotOwner::Track, (s - kXTrackBase) / kMoreInserts, kLegacyInserts + (s - kXTrackBase) % kMoreInserts };
    if (s < kXMasterBase) return { SlotOwner::Return, (s - kXReturnBase) / kMoreInserts, kLegacyInserts + (s - kXReturnBase) % kMoreInserts };
    if (s < kGroupSlotBase) return { SlotOwner::Master, 0, kLegacyInserts + s - kXMasterBase };
    if (s < kXInstBase) return { SlotOwner::Group, (s - kGroupSlotBase) / kChannelInserts, (s - kGroupSlotBase) % kChannelInserts };
    return { SlotOwner::Instrument, s - kXInstBase, kLegacyInserts };
}
inline bool isLegacySlot (int slot)      { return slot >= 0 && slot < kLegacySlots; }   // (its record is in the song's mixer section)
inline int trackSlot (int track, int k)  { return slotNumber (SlotOwner::Track, track, k); }
inline bool isTrackSlot (int slot)       { return slotPlace (slot).owner == SlotOwner::Track; }
inline int trackOfSlot (int slot)        { return slotPlace (slot).index; }   // (a track slot)
inline int returnSlot (int ret, int k)   { return slotNumber (SlotOwner::Return, ret, k); }
inline int masterSlot (int k)            { return slotNumber (SlotOwner::Master, 0, k); }
inline int groupSlot (int g, int k)      { return slotNumber (SlotOwner::Group, g, k); }
inline int instrumentSlot (int ins, int k) { return slotNumber (SlotOwner::Instrument, ins, k); }
inline bool isInstrumentSlot (int slot)  { return slotPlace (slot).owner == SlotOwner::Instrument; }
inline int instrumentOfSlot (int slot)   { return slotPlace (slot).index; }   // (an instrument slot)
inline int insertOfSlot (int slot)       { return slotPlace (slot).k; }

// (new types go at the end: the numbers are in the songs)
enum class FxType : uint8_t { None = 0, Filter, Drive, Compressor, Delay, Reverb, Chorus, Plugin,
                              Vast, Space, TapeEcho, Ensemble,
                              Rooms, Spring, DubDelay, BbdDelay, Grain, MultiTap, Flanger, Phaser, Rotary, Tremolo,
                              FreqShift, AutoFilter, Dimension, Morph, PhatCrusher, Count };
inline bool isBuiltinFx (FxType t) { return t != FxType::None && t != FxType::Plugin && t < FxType::Count; }
// (Test Build 6, WP7 / D3) the built-in effects whose moving controls SMOOTH FX MOVES changes (Effect::setEnhanced): only a song
// moving one of these can sound different with it. The list grows as WP7 upgrades effects
// (Test Build 6, WP7) the first control an effect gained in Test Build 6 (kFxParams: none): the COMPRESSOR's DETECT / KNEE /
// SC FILTER, the CHORUS / FLANGER / PHASER's SYNC, the FREQ SHIFTER's CARRIER. Their 0 is the effect as before: a song that
// turns one on (fxNewControlActive) or moves one is v41
// (Mac feedback MF-001) the MORPH FILTER's LFO SHAPE: its control 12 (index 11) - SINE (0: the LFO as before), TRIANGLE, SAW UP,
// SAW DOWN, SQUARE, RANDOM S&H (modWaveShape's waveforms). A setting (never automated or modulated), and - as D7's TREMOLO GATE - it
// works only in a song that has switched it on (MixerSettings::morphShapeOn): an older song's twelfth place stays inert, kept as saved.
// A song playing a shape other than SINE is v42 (older builds refuse it)
constexpr int kMorphLfoShape = 11, kMorphLfoShapes = 6;
inline int fxFirstNewParam (FxType t)
{
    switch (t)
    {
        case FxType::Compressor: return 6;
        case FxType::Chorus:     return 5;
        case FxType::Flanger: case FxType::Phaser: return 7;
        case FxType::FreqShift:  return 6;
        default: return 12;   // (kFxParams)
    }
}
// (Test Build 6, WP7) whether control i - one fxFirstNewParam gave the effect - changes its sound at this value (SYNC past the
// middle, a DETECT / CARRIER choice other than the first, any KNEE, the SC FILTER on); places beyond the effect's controls never do
bool fxNewControlActive (FxType t, int i, const float* p);
inline bool fxSmoothsMoves (FxType t)
{
    switch (t)
    {
        case FxType::Filter: case FxType::AutoFilter: case FxType::Morph:   // (WP7 filters, Checkpoint 5)
        case FxType::Delay: case FxType::DubDelay: case FxType::BbdDelay: case FxType::MultiTap: case FxType::TapeEcho:   // (WP7 delays)
        case FxType::Drive: case FxType::PhatCrusher:   // (WP7 drive / crush)
        case FxType::Reverb: case FxType::Vast: case FxType::Space: case FxType::Rooms: case FxType::Spring:   // (WP7 reverbs)
        case FxType::Chorus: case FxType::Flanger: case FxType::Phaser: case FxType::Ensemble: case FxType::Dimension:   // (modulation)
        case FxType::FreqShift: case FxType::Compressor:   // (WP7 FREQ SHIFTER / RING, COMPRESSOR)
            return true;
        default: return false;
    }
}

// the EFFECT menu's groups
enum class FxCategory : uint8_t { Reverb = 0, Delay, Modulation, DriveCrush, FilterDynamics, Count };
std::string fxCategoryName (FxCategory);                 // "REVERB", "DRIVE & CRUSH"...
FxCategory fxCategory (FxType);
std::vector<FxType> fxTypesIn (FxCategory);              // the built-in effects in a group, menu order

// An insert slot: the effect and its parameters (all 0..1; each effect maps them).
// A plug-in slot (VST3 / AU) keeps which plug-in it is and the plug-in's own saved state.
// (PW.6) a hosted plug-in's five dials: the parameter each one turns, by its ID (index: where it was last found)
constexpr int kHostDials = 5;
struct HostDial { std::string id; int index = -1; bool operator== (const HostDial& o) const { return id == o.id && index == o.index; } bool used() const { return index >= 0 || ! id.empty(); } };
struct FxSlot
{
    std::vector<HostDial> dials;   // (empty: none learned; else kHostDials; saved in the optional chunk HDIA - never part of the sound)
    FxType type = FxType::None;
    bool   bypass = false;
    float  p[kFxParams] {};
    std::string pluginKey;              // identifies the plug-in on this computer (format + file + id)
    std::string pluginName;             // shown in the mixer, and when the plug-in is missing
    std::vector<uint8_t> pluginState;   // the plug-in's own settings
    // (Production Workflow, mixer stage 1 - CP7 review decision 1) this effect's identity in the song: given when it is put in a slot,
    // kept when it moves, new for a copy, 0 for an empty slot. Automation, AUTO knobs and modulation hold it too, so they stay with their
    // effect and never pass to another one put in its place (prv::fxid, FxIdentity.h). Not part of ==: it is who, not what
    uint32_t fxId = 0;
    bool active() const { return type != FxType::None && ! bypass; }
    bool operator== (const FxSlot& o) const
    {
        if (type != o.type || bypass != o.bypass) return false;
        for (int i = 0; i < kFxParams; ++i) if (p[i] != o.p[i]) return false;
        return pluginKey == o.pluginKey && pluginName == o.pluginName && pluginState == o.pluginState;
    }
};

// The channel EQ: up to 8 points, each a bell, a shelf or a pass filter, added where you double-click
// the graph. A new channel's EQ is empty (flat).
constexpr int kEqBands = 8;
constexpr int kEqOldBands = 5;   // songs before v20: HIGH-PASS, LOW SHELF, MID 1, MID 2, HIGH SHELF
enum class EqType : uint8_t { Bell = 0, LowShelf, HighShelf, HighPass, LowPass, Count };
constexpr float kEqMinHz = 20.0f, kEqMaxHz = 20000.0f, kEqMaxDb = 18.0f;

struct EqBand
{
    bool   used = false;            // a point on the graph
    bool   on = false;              // (a used point can be switched off and keep its settings)
    EqType type = EqType::Bell;
    float  freq = 1000.0f;          // Hz
    float  gain = 0.0f;             // dB (not used by the pass filters)
    float  q = 1.0f;                // bells only
    bool active() const { return used && on; }
    bool hasGain() const { return type != EqType::HighPass && type != EqType::LowPass; }
    bool hasQ() const { return type == EqType::Bell; }
    bool operator== (const EqBand& o) const { return used == o.used && on == o.on && type == o.type && freq == o.freq && gain == o.gain && q == o.q; }
};

std::string eqTypeName (EqType);          // "BELL", "LOW SHELF"...
EqType eqTypeForFreq (float hz);
// an EQ band from a song before v20 (fixed band k: HIGH-PASS, LOW SHELF, MID 1, MID 2, HIGH SHELF);
// in use only if it was on
EqBand eqBandFromOld (int k, bool on, float freq, float gain, float q);          // what a point added there is: a low shelf below 80 Hz, a high shelf above 10 kHz, else a bell

struct ChannelEq
{
    EqBand band[kEqBands];          // the points heard (of A / B: the one selected)
    // (item 40, CP15 review s8) one EQ for every owner - an instrument's, a track's, a group's, a return's, the master's: BYPASS (heard flat,
    // every point kept), A / B (the other set waits in `alt`; onB: B is the one in band[]) - saved in EQAB when used
    bool   bypass = false;
    bool   onB = false;
    EqBand alt[kEqBands];
    bool anyOn() const { for (const auto& b : band) if (b.active()) return true; return false; }   // (a point switched on - drawn)
    bool heard() const { return ! bypass && anyOn(); }                                             // (what the audio goes through)
    bool bandsUsed() const { for (const auto& b : band) if (b.used) return true; return false; }
    bool altUsed() const { for (const auto& b : alt) if (b.used) return true; return false; }
    bool abUsed() const { return bypass || onB || altUsed(); }                                    // (EQAB)
    void selectAB (bool b) { if (b == onB) return; for (int i = 0; i < kEqBands; ++i) std::swap (band[i], alt[i]); onB = b; }
    void copyAToB() { if (onB) { for (int i = 0; i < kEqBands; ++i) band[i] = alt[i]; } else { for (int i = 0; i < kEqBands; ++i) alt[i] = band[i]; } }
    void copyBToA() { if (onB) { for (int i = 0; i < kEqBands; ++i) alt[i] = band[i]; } else { for (int i = 0; i < kEqBands; ++i) band[i] = alt[i]; } }
    int  points() const { int n = 0; for (const auto& b : band) if (b.used) ++n; return n; }
    // a new point there (switched on); -1 when all 8 are in use
    int  add (float hz, float db)
    {
        for (int i = 0; i < kEqBands; ++i)
            if (! band[i].used)
            {
                EqBand& b = band[i];
                b = {};
                b.used = b.on = true;
                b.type = eqTypeForFreq (hz);
                b.freq = hz < kEqMinHz ? kEqMinHz : (hz > kEqMaxHz ? kEqMaxHz : hz);
                b.gain = b.hasGain() ? (db < -kEqMaxDb ? -kEqMaxDb : (db > kEqMaxDb ? kEqMaxDb : db)) : 0.0f;
                b.q = 1.0f;
                return i;
            }
        return -1;
    }
    void remove (int i) { if (i >= 0 && i < kEqBands) band[i] = {}; }
    // (CP15 review s4) nothing set at all - every band as new (a switched-off point keeps its settings: not default)
    bool isDefault() const { return ! bandsUsed() && ! abUsed(); }   // (a band not in use is saved and read as new)
    bool operator== (const ChannelEq& o) const
    {
        if (bypass != o.bypass || onB != o.onB) return false;
        for (int i = 0; i < kEqBands; ++i) if (! (band[i] == o.band[i]) || ! (alt[i] == o.alt[i])) return false;
        return true;
    }
};

struct ChannelStrip
{
    float     volumeDb = 0.0f;          // fader, -60 (off) .. +6 dB
    ChannelEq eq;
    FxSlot    inserts[kChannelInserts];
    float     send[kSends] {};          // 0..1
    bool      sendPre[kSends] {};       // pre-fader sends
};

struct ReturnStrip
{
    float  volumeDb = 0.0f;
    int    pan = 128;                   // 0..255, 128 = centre (balance)
    bool   mute = false;
    int    dest = 0;                    // (CP15 review s5) 0 = the master (as always), g + 1 = group g; saved in RDST when not the master
    FxSlot inserts[kChannelInserts];
    ChannelEq eq;                       // (item 40, CP15 review s8) before its inserts; saved in RMEQ when set
};

struct MasterStrip
{
    float  volumeDb = 0.0f;
    FxSlot inserts[kChannelInserts];
    ChannelEq eq;                       // (item 40, CP15 review s8) before its inserts; saved in RMEQ when set
};

// What an automation knob moves: a parameter of a mixer slot's effect, or of a
// plug-in instrument. `param` is the effect's parameter number (built-in effects:
// 0..5; plug-ins: the plug-in's own numbering); the name is kept for display.
constexpr int kAutoInstrumentBase = 1000;   // target = kAutoInstrumentBase + instrument index
struct AutoTarget
{
    int target = -1;          // mixer slot 0..kTotalSlots-1, or kAutoInstrumentBase + instrument
    int param = -1;
    std::string name;         // e.g. "VALHALLA ROOM: MIX"
    uint32_t fxId = 0;        // (mixer stage 1) a slot target: the effect it was set to (0: not bound - whatever is there)
    bool valid() const { return target >= 0 && param >= 0; }
    bool operator== (const AutoTarget& o) const { return target == o.target && param == o.param && name == o.name; }
};
// param = kAutoOnOff: the knob switches the effect / plug-in instrument itself on and off
// (00 = off, 01-FF = on), learned by clicking its BYPASS / ON button while LEARN is armed
constexpr int kAutoOnOff = 1 << 30;
inline bool autoValueOn (float v01) { return v01 > 0.5f / 255.0f; }
constexpr int kTrackKnobs = 2;        // V = A, J = B
constexpr int kInstrumentKnobs = 4;   // L, Q, H, W on a plug-in instrument's notes

// (v0.96) SIDECHAIN DUCK: the tracks in `from` (the kick, the break...) turn the tracks in `to` down on every hit,
// by depth (0..1), letting them back up over releaseMs. Bit t = track t. A track in both is only a trigger.
struct DuckSettings
{
    uint32_t from = 0, to = 0;
    float depth = 0.6f, releaseMs = 150.0f;
    // (CP17 review s5; owner decision D2 = A) LINE UP: the tracks' dip read at their own processing time (the tracks' alignment), so it
    // meets the trigger as heard even with latent inserts. Off: as every build before (the dip early by that alignment) - a song saved
    // before keeps that unless LINE UP is turned on; a new song lines up. Saved in DKGR when it matters (SongFile)
    bool aligned = false;
    // (CP18 review s2; owner decision D1 = A) the groups that dip (bit g), each after its inserts and always lined up (DuckRules.h: every
    // path exactly once). Saved in DKGR. `suspended`: groups a file asked for that can't be applied exactly once - kept and saved as they
    // are, shown, not played (never saved, worked out when the song opens)
    uint8_t toGroups = 0, suspended = 0;
    uint8_t groupsNow() const { return (uint8_t) (toGroups & ~suspended); }
    bool on() const { return from != 0 && (to != 0 || groupsNow() != 0) && depth > 0.0f; }
    bool operator== (const DuckSettings& o) const
    {
        return from == o.from && to == o.to && depth == o.depth && releaseMs == o.releaseMs && aligned == o.aligned && toGroups == o.toGroups && suspended == o.suspended;
    }
};

// (Production Workflow items 10 / 13; CP7 review decisions 2 and 4; mixer stages 3-5) SUBGROUPS: 8 groups, each a mixer channel with
// fader, balance, mute, two sends (pre / post) and one destination - the master or another group (nested; loops refused, MixRouting.h).
// Every track has one destination (trackDest: 0 = the master, g + 1 = group g). A song whose tracks all go to the master and whose
// groups are untouched plays and is saved exactly as before; its groups are silent.
struct GroupStrip
{
    std::string name;
    float volumeDb = 0.0f;
    int   pan = 128;                     // balance (0..255, 128 = centre), as the returns
    bool  mute = false;
    int   dest = 0;                      // 0 = the master, g + 1 = group g
    float send[kReturns] { 0.0f, 0.0f };
    bool  sendPre[kReturns] { false, false };
    FxSlot inserts[kChannelInserts];     // (mixer stage 6) - not part of isDefault: they are saved in INS8, not ROUT
    ChannelEq eq;                        // (CP15 review s4, proposal A) before its inserts, as a track's; saved in GREQ - not part of isDefault
    bool anyInsert() const { for (const auto& s : inserts) if (s.type != FxType::None) return true; return false; }
    bool isDefault() const { return name.empty() && volumeDb == 0.0f && pan == 128 && ! mute && dest == 0 && send[0] == 0.0f && send[1] == 0.0f && ! sendPre[0] && ! sendPre[1]; }
    bool operator== (const GroupStrip& o) const
    {
        return name == o.name && volumeDb == o.volumeDb && pan == o.pan && mute == o.mute && dest == o.dest && send[0] == o.send[0] && send[1] == o.send[1]
               && sendPre[0] == o.sendPre[0] && sendPre[1] == o.sendPre[1] && std::equal (std::begin (inserts), std::end (inserts), std::begin (o.inserts)) && eq == o.eq;
    }
};

// (CP15 review s4 / s7 / s8) an EQ page's channel: a track's (0-15), a group's, a return's, the master's - one EQ, one page for all
constexpr int kEqChannelGroup0 = 16, kEqChannelReturn0 = kEqChannelGroup0 + kGroups, kEqChannelMaster = kEqChannelReturn0 + kReturns, kEqChannels = kEqChannelMaster + 1;
static_assert (kEqChannelGroup0 == kMixTracks, "the tracks' EQ pages come first");
// (Modulation V4) an EQ point moved by modulation: target = kModEqBase + channel - the EQ pages' channels (kEqChannels), then each instrument's
// own EQ (kModEqInstBase + instrument). param = point * 3 + 0 FREQ / 1 GAIN / 2 Q, each moved as a 0 .. 1 control added to where it's set
// (FREQ on its log scale 20 Hz .. 20 kHz, GAIN -18 .. +18 dB, Q on its log scale 0.1 .. 10; GAIN only on the points that have one, Q only on
// bells). A point not in use or switched off, or an EQ on BYPASS, hears nothing of it: modulation never adds a point or switches one on.
// The points glide from the last block's values across each block (redesigned every kEqGlideStep samples). Bank routes only (as the strips above)
constexpr int kModEqBase = 2500, kModEqInstBase = kModEqBase + kEqChannels, kModEqOwners = kEqChannels + kMixInstruments;
constexpr int kModEqPointParams = 3, kModEqParams = kEqBands * kModEqPointParams;
inline bool isEqTarget (int target) { return target >= kModEqBase && target < kModEqBase + kModEqOwners; }
inline bool isInstEqTarget (int target) { return target >= kModEqInstBase && target < kModEqBase + kModEqOwners; }
static_assert (kModInstStripBase + kModInstStripCount <= kModEqBase && kModEqBase + kModEqOwners <= kModMacroBase, "EQ targets overlap");

// (PW.6) the mixer channels' modulation banks, in this order: the tracks, the groups, the returns, the master
constexpr int kChanBankGroup = kMixTracks, kChanBankReturn = kChanBankGroup + kGroups, kChanBankMaster = kChanBankReturn + kReturns;
constexpr int kChanBanks = kChanBankMaster + 1;
// every bank by number: 0 .. 62 an instrument's, kMixerWideBank PW.5's one bank for the whole mixer, then the channels'
constexpr int kMixerWideBank = kMixInstruments, kChanBank0 = kMixerWideBank + 1, kAllBanks = kChanBank0 + kChanBanks;

struct MixerSettings
{
    ChannelStrip ch[kMixTracks];
    int          trackDest[kMixTracks] {};   // (mixer stage 3) each track's destination: 0 = the master, g + 1 = group g
    GroupStrip   group[kGroups];             // (mixer stage 5) the subgroups
    bool routed() const { for (int d : trackDest) if (d != 0) return true; return false; }   // anything going through a group?
    bool routingUsed() const { if (routed()) return true; for (const auto& g : group) if (! g.isDefault()) return true; return false; }   // anything to save
    // (mixer stage 6) an effect in a slot numbered after the old ones (a channel's inserts 4-8, a group's, an instrument's 4th): saved in INS8
    // (CP15 review s4 / s8) a group's EQ, a return's or the master's set (any band not as new, a switched-off one included): GREQ / RMEQ
    // (CP15 review s4 / s7 / s8) the EQ of an EQ page's channel (out of range: the master's)
    ChannelEq& eqOfChannel (int c)
    {
        if (c >= 0 && c < kMixTracks) return ch[c].eq;
        if (c >= kEqChannelGroup0 && c < kEqChannelReturn0) return group[c - kEqChannelGroup0].eq;
        if (c >= kEqChannelReturn0 && c < kEqChannelMaster) return ret[c - kEqChannelReturn0].eq;
        return master.eq;
    }
    const ChannelEq& eqOfChannel (int c) const { return const_cast<MixerSettings*> (this)->eqOfChannel (c); }
    std::string eqChannelName (int c) const
    {
        if (c >= 0 && c < kMixTracks) return "TRACK " + std::to_string (c + 1);
        if (c >= kEqChannelGroup0 && c < kEqChannelReturn0) { const auto& nm = group[c - kEqChannelGroup0].name; return "GROUP " + std::to_string (c - kEqChannelGroup0 + 1) + (nm.empty() ? std::string() : ": " + nm); }
        if (c >= kEqChannelReturn0 && c < kEqChannelMaster) return c == kEqChannelReturn0 ? "SEND A RETURN" : "SEND B RETURN";
        return "MASTER";
    }
    bool returnsRouted() const { for (const auto& r : ret) if (r.dest != 0) return true; return false; }   // (CP15 review s5: RDST)
    bool usesGroupEq() const { for (const auto& g : group) if (g.eq.bandsUsed()) return true; return false; }
    bool usesBusEq() const { for (const auto& r : ret) if (r.eq.bandsUsed()) return true; return master.eq.bandsUsed(); }
    bool usesNewInserts() const { for (int i = kLegacySlots; i < kTotalSlots; ++i) if (slot (i).type != FxType::None) return true; return false; }
    ReturnStrip  ret[kReturns];
    MasterStrip  master;
    AutoTarget   trackAuto[kMixTracks][kTrackKnobs];   // each track's AUTO A (V) and AUTO B (J)
    FxSlot       inst[kMixInstruments][kInstInserts];  // each instrument's own inserts (4 since stage 6)
    ModSettings  mods;                                  // MODULATION: 32 modulators (D8) and their routes
    BankRef      bank;                                  // (Modulation V4) PW.5's one bank for the whole mixer: kept as it was, played and edited (REQUIRED chunk MBNK)
    BankRef      chanBank[kChanBanks];                  // (PW.6) every mixer channel's own: tracks, G1-G8, returns A / B, the master (REQUIRED chunk MCBK)
    bool usesChanBanks() const { for (const auto& b : chanBank) if (b) return true; return false; }
    template <class F> void eachMixerBank (F&& f) { if (auto* b = bank.get()) f (*b); for (auto& c : chanBank) if (auto* b = c.get()) f (*b); }
    InstMacro    instMacro[kMixInstruments][kInstMacros];   // each instrument's 4 MACRO knobs
    DuckSettings duck;                                  // (v0.96) the SIDECHAIN DUCK
    // (Test Build 6, D7) the song's TREMOLO GATEs work: on once one is switched on here, and in a v41 song that has one. A
    // song from before keeps whatever its TREMOLOs' unused parameters 7-12 hold inert - it plays as it did (D1's rule)
    bool         gateOn = false;
    // (Mac feedback MF-001) the song's MORPH FILTERs play their LFO SHAPE: on once a shape is picked here, and in a v42 song that
    // uses one (switches bit 4). A song from before keeps whatever its MORPHs' twelfth place holds inert - it plays as it did
    bool         morphShapeOn = false;
    // (Test Build 6, WP7 / D3) SMOOTH FX MOVES: the built-in effects that have their own smoothing for moving controls (FILTER,
    // AUTO-FILTER, MORPH ...) glide between the values modulation and automation give them each block, by a rule made for each
    // control, instead of stepping. A new song has it on; a song from before v41 has it on only when nothing moves those effects'
    // controls (nothing can sound different) - else it opens off and plays as before until its owner turns it on (the
    // MODULATION page). A song that has it on and moves one of them is v41 (switches bit 3); every other song is saved as before
    bool         fxSmooth = true;
    bool anyInstMacro() const { for (const auto& in : instMacro) for (const auto& m : in) if (m.routes() > 0) return true; return false; }
    bool instrumentChain (int ins) const               // anything in an instrument's inserts?
    {
        if (ins < 0 || ins >= kMixInstruments) return false;
        for (const auto& s : inst[ins]) if (s.type != FxType::None) return true;
        return false;
    }

    MixerSettings()
    {
        // ready-made returns: A = reverb, B = delay (silent until something is sent there)
        initReturns();
    }
    void initReturns();

    FxSlot&       slot (int index);
    const FxSlot& slot (int index) const;

    // true when the mixer changes nothing: the song plays exactly as without a mixer
    bool isFlat() const;
    // DUB: return B as a dub echo (DUB DELAY, then SPRING) - only if it's still as a new song has it (or empty);
    // true if it changed it. dubReady: return B has an echo of some kind (anything with FEEDBACK)
    bool setUpDub();
    // DUCK: a FOLLOWER listening to the kick's track turns the tracks in trackMask (bit t = track t) down on every
    // hit by depth (0..1) and lets them back up over releaseMs. A duck already following that track is reused
    // (its targets replaced). Returns the modulator (-1: all 16 are in use).
    int setUpDuck (int kickTrack, unsigned trackMask, float depth, float releaseMs);
    int duckFrom (int kickTrack) const;   // the modulator ducking from that track (-1: none)
    bool dubReady() const;
};

// ---- effect descriptions (names, parameter labels, defaults, value text)
struct FxParamInfo
{
    std::string name;     // short label, e.g. "CUTOFF"
    float def = 0.5f;     // default (0..1)
    bool  toggle = false; // shown as OFF / ON
    bool  hidden = false; // (Test Build 6) set by its own editor (the GATE's steps): never a knob, an automation or a modulation target
    bool  setting = false; // (Test Build 6) a knob, but the slot's own setting: never automated or modulated (the GATE's mode)
    bool  target() const { return ! hidden && ! setting; }   // offered as an automation / modulation / MACRO target
};

// (Test Build 6, D7) the TREMOLO's rhythmic GATE: its parameters 7-12 - GATE (OFF, LOOP, RETRIG, ONE-SHOT), STEPS (8, 16,
// 32), SWING, SMOOTH, and the 32 steps as two words of 16 (open = 1; step 1 the lowest bit)
constexpr int kGateMode = 6, kGateSteps = 7, kGateSwing = 8, kGateSmooth = 9, kGatePatA = 10, kGatePatB = 11;
uint32_t gatePattern (const float* p);             // the 32 steps
void     setGatePattern (float* p, uint32_t bits);
int      gateMode (const float* p);                // 0 OFF, 1 LOOP, 2 RETRIG, 3 ONE-SHOT
int      gateStepCount (const float* p);           // 8, 16, 32
bool     tremoloGateOn (const FxSlot&);            // a TREMOLO with its GATE set (it works when the song's gateOn is too)
bool     morphShapeSet (const FxSlot&);            // (MF-001) a MORPH FILTER with an LFO SHAPE other than SINE (it plays when morphShapeOn)
constexpr uint32_t kGateDefaultPattern = 0xB6B5B6B5u;   // x.xx.xx.x.xx.x.x (16, twice): a rolling DnB chop

std::string fxName (FxType);         // "REVERB"
std::string fxShortName (FxType);    // "VERB" (fits a mixer slot)
const std::vector<FxParamInfo>& fxParams (FxType);
// value text for parameter i of a slot's parameters, e.g. "1200 HZ", "1/8 D", "35%"
std::string fxParamText (FxType, int i, const float* params);
void initFxSlot (FxSlot&, FxType);   // the type with its default parameters

// the mappings the effects and their value text share
int    fxChoice (float v, int n);          // a 0..1 value as one of n choices
double phatCutoffHz (float v);             // PHAT CRUSHER: 150 HZ .. 20 KHZ
double phatVolumeDb (float v);             // PHAT CRUSHER: -24 .. +8 DB
double vastModRateHz (float v);            // 0.02 .. 8 HZ
double spaceDecaySeconds (float v);        // 0.3 .. 40 S
double tapeToneHz (float v);               // 1.2 .. 16 KHZ
double ensembleRateScale (float v);        // X0.25 .. X4
double lfoHz (float v);                    // 0.02 .. 8 HZ (the modulation effects' RATE)
double tremoloHz (float v);                // 0.1 .. 20 HZ
double syncedHz (float v, double bpm);     // a note length (as SYNC'd delays) as a rate
double compKneeDb (float v);               // (Test Build 6) the COMPRESSOR's KNEE: 0 (hard, as before) .. 24 DB
double compScFilterHz (float v);           // (Test Build 6) its SC FILTER (detector high-pass): 0 = OFF (as before), 30 .. 500 HZ
double grainPitch (float v);               // -12 .. +12 semitones
double freqShiftHz (float v);              // -1000 .. +1000 HZ (finer near 0)
double ringHz (float v);                   // 1 .. 2000 HZ
std::string divisionName (float v);        // "1/8 D" ...

// a fader's travel (0 = off, 1 = +6 dB, 0 dB at 0.875) in dB, as the mixer's faders
inline float faderPosToDb (float pos)
{
    pos = pos < 0 ? 0 : (pos > 1 ? 1 : pos);
    if (pos <= 0.003f) return -60.0f;
    if (pos < 0.25f) return -60.0f + 30.0f * pos / 0.25f;
    return -30.0f + 36.0f * (pos - 0.25f) / 0.75f;
}
inline float faderDbToPos (float db)
{
    if (db <= -59.9f) return 0.0f;
    if (db < -30.0f) return 0.25f * (db + 60.0f) / 30.0f;
    const float p = 0.25f + 0.75f * (db + 30.0f) / 36.0f;
    return p > 1 ? 1 : p;
}

// Delay time in seconds for parameters p (time, sync) at a song tempo (BPM)
double delaySeconds (const float* p, double bpm);
// the same for a time and a SYNC switch anywhere: free 1 ms .. 2 s, or a note length
double delaySeconds (float time, bool sync, double bpm);

// ---- presets: the factory's for each effect (the user's own are kept by the app)
struct FxPreset
{
    std::string name;
    FxType type = FxType::None;
    std::vector<float> p;            // all the effect's parameters, in order
};
const std::vector<FxPreset>& fxFactoryPresets (FxType);
void applyFxPreset (FxSlot&, const FxPreset&);   // the type and its values (bypass kept)
} // namespace prv
