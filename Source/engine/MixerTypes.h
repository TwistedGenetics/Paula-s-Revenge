// Paula's Revenge - mixer settings stored in the song (plain C++)
//
// Signal flow: instrument -> its 3 inserts -> the track it plays on: EQ -> 3 inserts -> pre-fader sends -> fader -> post-fader sends -> master
// Two return buses (SEND A / B) with 3 inserts each, and a master bus with 3 inserts,
// followed by the machine's output stage (Amiga / Akai) in the Player.
#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include "ModTypes.h"

namespace prv
{
constexpr int kMixTracks = 16;     // = kMaxTracks
constexpr int kOldMixTracks = 8;   // (the slot numbers of tracks 1-8 come first; tracks 9-16's after the instruments')
constexpr int kInserts   = 3;
constexpr int kSends     = 2;
constexpr int kReturns   = 2;
constexpr int kFxParams  = 12;     // (a slot's own record in the song keeps the first 6; v24 adds the rest)
constexpr int kFxSavedParams = 6;
// slot numbering across the whole mixer: tracks 1-8, then returns, then master, then the instruments', then tracks 9-16
// (the numbers are in songs - automation, modulation - so the ones from before 16 tracks stay where they were)
constexpr int kTrackSlots  = kOldMixTracks * kInserts;   // tracks 1-8's
constexpr int kReturnSlots = kReturns * kInserts;
constexpr int kMixerSlots  = kTrackSlots + kReturnSlots + kInserts;   // the mixer's own slots
// each instrument has its own inserts too, before the strip of the track it plays on
constexpr int kMixInstruments  = 63;   // = kMaxInstruments
constexpr int kInstrumentSlots = kMixInstruments * kInserts;
constexpr int kExtraTrackSlots = kMixerSlots + kInstrumentSlots;   // where tracks 9-16's start
constexpr int kTotalSlots  = kExtraTrackSlots + (kMixTracks - kOldMixTracks) * kInserts;
inline int trackSlot (int track, int k)  { return track < kOldMixTracks ? track * kInserts + k : kExtraTrackSlots + (track - kOldMixTracks) * kInserts + k; }
inline bool isTrackSlot (int slot)       { return (slot >= 0 && slot < kTrackSlots) || (slot >= kExtraTrackSlots && slot < kTotalSlots); }
inline int trackOfSlot (int slot)        { return slot < kTrackSlots ? slot / kInserts : kOldMixTracks + (slot - kExtraTrackSlots) / kInserts; }   // (a track slot)
inline int returnSlot (int ret, int k)   { return kTrackSlots + ret * kInserts + k; }
inline int masterSlot (int k)            { return kTrackSlots + kReturnSlots + k; }
inline int instrumentSlot (int ins, int k) { return kMixerSlots + ins * kInserts + k; }
inline bool isInstrumentSlot (int slot)  { return slot >= kMixerSlots && slot < kExtraTrackSlots; }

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
struct FxSlot
{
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
    EqBand band[kEqBands];
    bool anyOn() const { for (const auto& b : band) if (b.active()) return true; return false; }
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
};

struct ChannelStrip
{
    float     volumeDb = 0.0f;          // fader, -60 (off) .. +6 dB
    ChannelEq eq;
    FxSlot    inserts[kInserts];
    float     send[kSends] {};          // 0..1
    bool      sendPre[kSends] {};       // pre-fader sends
};

struct ReturnStrip
{
    float  volumeDb = 0.0f;
    int    pan = 128;                   // 0..255, 128 = centre (balance)
    bool   mute = false;
    FxSlot inserts[kInserts];
};

struct MasterStrip
{
    float  volumeDb = 0.0f;
    FxSlot inserts[kInserts];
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
    bool on() const { return from != 0 && to != 0 && depth > 0.0f; }
    bool operator== (const DuckSettings& o) const { return from == o.from && to == o.to && depth == o.depth && releaseMs == o.releaseMs; }
};

// (Production Workflow items 10 / 13; CP7 review decisions 2 and 4; mixer stages 3-5) SUBGROUPS: 8 groups, each a mixer channel with
// fader, balance, mute, two sends (pre / post) and one destination - the master or another group (nested; loops refused, MixRouting.h).
// Every track has one destination (trackDest: 0 = the master, g + 1 = group g). A song whose tracks all go to the master and whose
// groups are untouched plays and is saved exactly as before; its groups are silent.
constexpr int kGroups = 8;
struct GroupStrip
{
    std::string name;
    float volumeDb = 0.0f;
    int   pan = 128;                     // balance (0..255, 128 = centre), as the returns
    bool  mute = false;
    int   dest = 0;                      // 0 = the master, g + 1 = group g
    float send[kReturns] { 0.0f, 0.0f };
    bool  sendPre[kReturns] { false, false };
    bool isDefault() const { return name.empty() && volumeDb == 0.0f && pan == 128 && ! mute && dest == 0 && send[0] == 0.0f && send[1] == 0.0f && ! sendPre[0] && ! sendPre[1]; }
    bool operator== (const GroupStrip& o) const
    {
        return name == o.name && volumeDb == o.volumeDb && pan == o.pan && mute == o.mute && dest == o.dest && send[0] == o.send[0] && send[1] == o.send[1]
               && sendPre[0] == o.sendPre[0] && sendPre[1] == o.sendPre[1];
    }
};

struct MixerSettings
{
    ChannelStrip ch[kMixTracks];
    int          trackDest[kMixTracks] {};   // (mixer stage 3) each track's destination: 0 = the master, g + 1 = group g
    GroupStrip   group[kGroups];             // (mixer stage 5) the subgroups
    bool routed() const { for (int d : trackDest) if (d != 0) return true; return false; }   // anything going through a group?
    bool routingUsed() const { if (routed()) return true; for (const auto& g : group) if (! g.isDefault()) return true; return false; }   // anything to save
    ReturnStrip  ret[kReturns];
    MasterStrip  master;
    AutoTarget   trackAuto[kMixTracks][kTrackKnobs];   // each track's AUTO A (V) and AUTO B (J)
    FxSlot       inst[kMixInstruments][kInserts];      // each instrument's own inserts
    ModSettings  mods;                                  // MODULATION: 32 modulators (D8) and their routes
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
