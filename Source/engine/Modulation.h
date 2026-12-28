// Paula's Revenge - MODULATION: the sources' descriptions and the engine that runs them (plain C++).
// The engine works a block at a time inside the mixer: it hears every track (for the followers),
// gets the notes from the player (retrigger, KEY, VELOCITY) and the song position (synced rates),
// and says what each route adds to its target.
#pragma once
#include <array>

#include "MixerTypes.h"
#include <atomic>
#include <vector>

namespace prv
{
std::string modSourceName (ModSource);                    // "LFO", "FOLLOWER" ...
const std::vector<FxParamInfo>& modParams (ModSource);
// (D8) can a modulator link (or an automation lane) move this control: its continuous knobs, not its switches or choices
bool modModulatable (ModSource, int param);              // (D8) automation can set it: not a switch, mode or choice
bool modLinkable (ModSource, int param);                 // (D8, CP12 review D3) another modulator can move it: continuous controls only
std::string modLinkParamName (const ModSettings&, int mod, int param);   // "RATE", "ROUTE 2 AMOUNT"
std::string modParamText (ModSource, int i, const float* p);
std::string modParamText (const Modulator&, int i);       // (PW.6) the same, its RATE from the full list when it uses that
double modLfoBeats (const Modulator&);                    // (PW.6) a synced LFO's length in beats, from its own list
void initModulator (Modulator&, ModSource);               // the source with its defaults (routes kept)
ModBank makeModBank();                                    // (MOD-V4) a new bank: every source with its defaults, no routes
// (MOD-V4) where bank b's sources run in the BankEngine (b: MixerTypes.h - an instrument, kMixerWideBank, kChanBank0 + a channel)
constexpr int modBankSlot (int bank, int source) { return bank * kBankSources + source; }
bool modBipolar (ModSource);                              // swings both ways (LFO, RANDOM)
bool modBipolar (const Modulator&);                       // (Test Build 6) the same, with an LFO's UNIPOLAR
// (Test Build 6, ModEngine extension)
double modShapeAt (const ModExt&, double pos);           // a drawn shape (MSEG, an LFO's DRAWN wave) at 0 .. 1 of its length: 0 .. 1
void   modDefaultShape (ModExt&, ModSource);              // MSEG: a rise and a fall; LFO DRAWN: a triangle
double modEnvSeconds (float v);                           // ENV ATTACK / DECAY / RELEASE: 0 = none, else 1 ms .. 10 s
double modMsegSeconds (float v);                          // MSEG LENGTH, free: 10 ms .. 30 s
double modLfoTime (float v, bool sync, double bps);       // an LFO's DELAY / FADE in seconds (0 = none; synced: a division)
std::string modLfoTimeText (float v, bool sync);          // "OFF", "250 MS", "1/4" ...
// (Test Build 6, WP8) an LFO's wave at a point of its cycle (0 .. 1, PHASE already added; sh01: its S&H value this cycle):
// -1 .. 1 - and then what UNIPOLAR, DELAY / FADE (depth 0 .. 1) and OFFSET do to it. The engine and the device panel's graph
// both use these, so the graph is the engine's wave
float  modLfoWave (const Modulator&, double phase, float sh01);
// (Mac feedback MF-001) the LFO waveforms by number - SINE, TRIANGLE, SAW UP (rising ramp), SAW DOWN (falling ramp), SQUARE,
// RANDOM S&H - at phase ph (0..1), -1..1; S&H gives sh01 (0..1, the cycle's held value). One implementation, used by the
// ModEngine's LFOs (modLfoWave) and by the MORPH FILTER's own LFO; modWaveShapeName: the names, as the LFO's SHAPE shows them
constexpr int kModWaveShapes = 6;
float  modWaveShape (int shape, double ph, float sh01);
const char* modWaveShapeName (int shape);
float  modLfoFinish (const ModExt&, float wave, float depth);
// (WP8) what a modulator puts out over `seconds` (`points` values, evenly spaced), run by a ModEngine of its own: a note on at
// the start, let go after gateSeconds, the song playing at bpm from its start. For the device panel's ENV graph
std::vector<float> modPreview (const Modulator&, double seconds, int points, double gateSeconds, double bpm);
int    modStepCount (const Modulator&);                   // a STEPPER's steps (its own count, else the STEPS knob)
float  modStepValue (const Modulator&, int step);         // a STEPPER's step 0 .. 31
void migrateModTracks (Modulator&);                      // (a song from before 16 tracks: its TRACK choices kept)
int  modNotesFrom (const Modulator&);                     // the track whose notes it follows (-1 = any)
// (item 32) where the engine finds a modulator's notes: a track 0..15, kMixTracks (ANY TRACK and the keys), or kNoteInstrBase + an
// instrument (AUTO: that instrument's notes, on any track and from the keys)
constexpr int kNoteInstrBase = kMixTracks + 1, kNoteSources = kNoteInstrBase + kMixInstruments;
int  modNoteSource (const Modulator&);
bool modFollowsNotes (ModSource);                         // (it has NOTES FROM: AUTO can stand in for it)
std::string modSummary (const Modulator&);               // "LFO SINE 1/4", "FOLLOWER TRACK 1" ...
double modBeats (float v);                                // a synced rate's length in beats (1/32 .. 4 BARS)
// (PW.6) the full list (ModExt::fullDivs): 1/32 T .. 8 BARS, dotted and triplet
int    modFullDivisions();
double modFullBeats (float v);
std::string modFullDivisionName (float v);
float  modFullDivisionAt (double beats);                   // where the length nearest to `beats` is on RATE
std::string modDivisionName (float v);

// (Modulation V4, MOD-V4 A) the engine is one class for any number of modulators: ModEngine runs the song's pool (N, exactly as
// before - the goldens), BankEngine the instruments' and the mixer's banks (kModBankSlots) through the same per-modulator code
template <int N>
class ModEngineT
{
public:
    void prepare (double sampleRate);
    void reset();

    // ---- from the player (audio thread)
    // (item 32) instrument: the note's instrument (index; -1 unknown) - AUTO modulators follow it. track -1: a played key
    void noteOn (int track, int note, float velocity01, int instrument = -1);
    void noteOff (int track);                              // (Test Build 6: an ENV's / MSEG's gate) a track's note ends (OFF, a cut); -1 a played key
    void keyOff (int note);                                // (item 32) a played key let go: its instrument's AUTO gate (with noteOff (-1) for ANY)
    void keysOff();                                        // (Test Build 6) no played key held
    int  notePos = 0;                                      // (CP12 review B) where in the coming block the notes now arriving are (set by the player)
    void setTransport (double ppq, bool playing) { songPpq = ppq; isPlaying = playing; }
    void permuteTracks (const std::array<int, kMixTracks>& perm);   // (Production Workflow item 9) what it heard of each track, moved with it
    void setMacro (int mod, float v01);                    // V / J on a MACRO (-1 = back to its knob)
    // (D8) automation on a modulator's control (param < kModParams: its knob, 0 .. 1; else a route's AMOUNT, 0 .. 1 = -1 .. 1; -1 = back)
    void setParamAuto (int mod, int param, float v01);
    std::atomic<int> uiLinksIgnored { 0 };                 // (D8) links in a circle, ignored this block (a damaged file; never by editing)
    float paramAutomation (int mod, int param) const { return mod >= 0 && mod < N && param >= 0 && param < kModModParams ? paramAuto[mod][param] : -1.0f; }   // (tests)
    // (PW.6) a MANUAL source's TRIGGER key: down starts it, up lets its ENV go (any thread; heard at the next block)
    void manualTrigger (int m, bool down) { if (m >= 0 && m < N) { if (down) manualReq[m].fetch_add (1, std::memory_order_relaxed); manualDown[m].store (down, std::memory_order_relaxed); } }
    // ---- from the mixer: each track's sound this block (before its EQ), then run
    void listen (int track, const float* L, const float* R, int n);
    void run (const ModSettings&, int n, double bpm, const InstMacro (*instMacros)[kInstMacros] = nullptr);   // (the pool: N == kMods)
    // (MOD-V4 A) the same run over N modulators given one by one (never null - an unused slot points at an Off modulator). instrOf (may be
    // null): an instrument whose notes trigger slot m (a bank's - its owner, the AUTO path; -1 the modulator's own NOTES FROM / AUTO).
    // linkBase (may be null): what a link's target (kModModBase + k) is counted from - a bank's links stay inside it
    void runView (const Modulator* const* mods, const int* instrOf, const int* linkBase, int n, double bpm, const InstMacro (*instMacros)[kInstMacros] = nullptr);
    // (mixer stage 1) the mixer whose effects the routes aim at: a route bound to an effect (fxId) that isn't in its slot does nothing
    // (set by the mixer as a plain function, so this file needs nothing more of the mixer's)
    const void* fxIdsFrom = nullptr;
    uint32_t (*fxIdAt) (const void* mixer, int slot) = nullptr;
    bool fxGone (int slot, uint32_t id) const { return id != 0 && fxIdsFrom != nullptr && fxIdAt != nullptr && fxIdAt (fxIdsFrom, slot) != id; }
    void setInstMacro (int ins, int knob, float v01);      // V / J / an envelope on an instrument's MACRO (-1 = its knob)

    // what the routes add, after run()
    bool  slotModded[kTotalSlots] {};
    float slotOffset[kTotalSlots][kFxParams] {};
    float stripMul[kMixTracks][kModStripParams] {};        // VOLUME, SEND A, SEND B multipliers
    // (CP16 review s7) a group's strip: VOLUME, SEND A, SEND B multipliers and what BALANCE moves by (0..1 of its range); the group sends
    // a route aims at (bit g * kReturns + r) - an edge of the routing graph even at zero
    float groupMul[kGroups][3] {};
    float groupBal[kGroups] {};
    float stripPan[kMixTracks] {};                         // (MOD-V4) each track's PAN (added)
    bool  stripPanModded[kMixTracks] {};
    float instMul[kMixInstruments][2] {};                  // (MOD-V4, M-11) each instrument's VOL and OUT multipliers
    float instPan[kMixInstruments] {};                     //   ... and its PAN (added)
    bool  instModded[kMixInstruments] {};                  //   ... any of them routed this block
    // (PW.6 corrections, R01) its PARAMS knobs (kShapeCutoff up): which are routed this block (bit = param - kModInstStripGains) and what they
    // move by (a part of the knob's travel; a row is only meaningful where its bit is set)
    uint32_t instShapeOn[kMixInstruments] {};
    float instShape[kMixInstruments][kModInstShapes] {};
    static_assert (kReturns == 2, "retMul starts at unity");
    float retMul[kReturns] { 1.0f, 1.0f };                 // (MOD-V4) each return's VOLUME multiplier
    float retBal[kReturns] {};                             //   ... and its BALANCE (added)
    float masterMul = 1.0f;                                // (MOD-V4) the master's VOLUME multiplier
    bool  eqModded[kModEqOwners] {};                       // (MOD-V4) an EQ with a point moved this block (the EQ pages' channels, then the instruments')
    float eqOff[kModEqOwners][kModEqParams] {};            //   ... what its points move by (a row is only meaningful where eqModded)
    uint32_t groupSendRouted = 0;
    struct PluginSet { int slot, param; float value; float base = 0.0f, off = 0.0f; };   // (MOD-V4: base and offset kept, so the banks' offsets add to the pool's)
    // (MOD-V4) an instrument's own parameter: the offset; base: the route's value when it was picked - what a hosted plug-in instrument's
    // parameter swings from (it can't say its own setting; a built-in synth's own setting is used instead)
    struct InstSet { int ins, param; float v; float base = -1.0f; };
    std::vector<InstSet> instSets;                         //   ... routes add up; the player sets base + offset (one block later)
    std::vector<PluginSet> pluginSets;                     // plug-in parameters to set this block

    // for the page (any thread): each modulator's output now
    std::atomic<float> uiOut[N] {};
    std::atomic<float> uiPos[N] {};                   // (PW.6) an LFO's place in its cycle, PHASE added (0 .. 1): the graph's marker
    std::atomic<int> uiWatch { -1 };   // (the banks, PW.6) the source the dock shows: it runs for its picture though it moves nothing
    std::atomic<int>   uiStep[N] {};                  // a STEPPER's step now
    float output (int m) const { return out[m]; }

private:
    double sr = 48000, songPpq = 0;
    bool isPlaying = false, wasPlaying = false;
    float out[N] {};
    double phase[N] {}, holdPpq[N] {};
    float sh[N] {}, target[N] {}, env[N] {}, glideOut[N] {};
    int   lastStep[N] {};
    bool  retrigged[N] {};
    // notes heard: per track, the latest from any (kMixTracks), and (item 32) per instrument (kNoteInstrBase + instrument)
    int   noteOfTrack[kNoteSources] {};
    float velOfTrack[kNoteSources] {};
    int   noteSerial[kNoteSources] {}, seenSerial[N] {};
    // (item 32) an instrument's gate: the tracks holding a note of it, and the keys held of it
    uint32_t instTracks[kMixInstruments] {};
    int   instKeys[kMixInstruments] {};
    int   trackInstr[kMixTracks] {};                       // the instrument of the note each track holds (-1 none)
    // (CP21 review) the instruments each held key plays - a key can play more than one (pressed again with another instrument, or two
    // MIDI notes clamped to one key): the player lets go of every voice of a key together, so its release ends them all
    uint64_t keyInstrs[128] {};
    static_assert (kMixInstruments <= 64, "one bit per instrument");
    void  instGate (int instrument);                       // its held count again, from the two above
    void  rebuildInstTracks();                             // (CP21 review) instTracks from trackInstr (after a track reorder)
    float level[kMixTracks] {};                            // each track's peak this block
    float macroAuto[N] {};
public:
    bool onTimeline = false;                               // (EXACT MODULATION, STUDY) the 32-sample steps links already use (D8), for every source
    int64_t clock() const { return modClock; }
    bool plantBlockRate = false;                           // (planted control only - PRV_ONLY=modlinks: links once a block, the buffer-size drift)
    bool plantLead = false, plantNoteAtBlock = false;      // (planted controls only - PRV_ONLY=modbuffers: the last step applied as it is, up to
                                                           // 31 samples early; notes seen by whatever step the block computes)
    static constexpr int kLinkStep = 32;                   // (D8) with links: the modulators' step (0.7 ms at 48 kHz), any buffer size
private:
    int64_t modClock = 0, gridDone = 0;                    // (D8, CP12 review B) samples run, and how far the steps have been computed
    bool    startPending = false;
public:
    int64_t aheadSamples() const { return gridDone - modClock; }   // (tests: how far the steps run ahead of the last block - 0 without links)
private:
    float paramAuto[N][kModModParams];                 // (D8) -1: none
    // (D8) a route's AMOUNT this block: as set, or its automation, moved by the links to it (-1 .. 1)
    float effAmount (int m, int k, float amount, bool any, const float (*lo)[kModModParams] = nullptr, int64_t at = INT64_MAX) const
    {
        if (! any) return amount;
        const int i = kModParams + k;
        const float pa = autoAt (m, i, at);
        const float base = pa >= 0.0f ? pa * 2.0f - 1.0f : amount;
        const float off = (lo != nullptr ? lo : linkOff)[m][i];
        return off == 0.0f && pa < 0.0f ? amount : std::clamp (base + 2.0f * off, -1.0f, 1.0f);
    }
    // (CP12 review B) automation on a modulator's control, as it was at a step's start (with links; INT64_MAX: as it is now)
    float   paramPrev[N][kModModParams];
    int64_t paramAt[N][kModModParams];
    float   macroPrev[N] {};
    int64_t macroAt[N] {};
    float autoAt (int m, int i, int64_t at) const { return at < paramAt[m][i] ? paramPrev[m][i] : paramAuto[m][i]; }
    float linkOff[N][kModModParams] {};                // (D8) what the modulators before it add to its controls this block
    float outPrev[N] {}, linkPrev[N][kModModParams] {};   // (CP12 review B) the step before the last one computed: what the routes
                                                               // apply is between the two, at the block's own last sample
    int   order[N] {}, orderPos[N] {};
    // (PW.6) the modulators that are on, in order: everything per modulator runs over these only (1820 bank slots, most of them never on)
    int   live[N] {}, numLive = 0, indeg[N] {};
    bool  placed[N] {};
    bool  autoEver = false;                                // (a modulator's control was ever automated: else nothing to look for)
    std::atomic<uint32_t> manualReq[N] {};
    std::atomic<bool> manualDown[N] {};
    uint32_t manualSeen[N] {};
    double lastPpq = 0;                                    // (SONG in Hz: where the song was, to know a jump)
    float instMacroAuto[kMixInstruments][kInstMacros];
    // (Test Build 6, ModEngine extension) ENV / MSEG / one-shots / LFO DELAY and FADE
    double trigAge[N] {}, stageAge[N] {}, msegPos[N] {};
    bool   shotDone[N] {}, relPending[N] {};
    int    envStage[N] {};                             // 0 idle, 1 attack, 2 decay, 3 sustain, 4 release
    float  envVal[N] {};
    ModSource lastSrc[N] {};                           // the source each one had last block (a new ENV / MSEG ignores notes from before it)
    int    prevSerial[kNoteSources] {};                    // the notes counted at the end of the last block (what "this block's notes" are)
    int    held[kNoteSources] {};                          // each track's note held (OFF lets go); [kMixTracks] the played keys held; then each instrument's
    // (CP12 review B) when the latest note / gate change came (the engine's sample count), and what was there before it: with links the
    // steps see a note, its KEY / VELOCITY and its gate from the first step starting at or after it - not from the block it came in
    int64_t noteAt[kNoteSources] {}, gateAt[kNoteSources] {};
    int     notePrev[kNoteSources] {}, heldPrev[kNoteSources] {};
    float   velPrev[kNoteSources] {};
    void    markNote (int t) { const int64_t now = modClock + notePos; if (noteAt[t] != now) { notePrev[t] = noteOfTrack[t]; velPrev[t] = velOfTrack[t]; } noteAt[t] = now; }
    void    markGate (int t) { const int64_t now = modClock + notePos; if (gateAt[t] != now) heldPrev[t] = held[t]; gateAt[t] = now; }
    bool    gateOpenAt (int from, int64_t at) const;
    bool   gateOpen (int from) const;
    uint32_t rng = 0x2545F491u;
    float random01() { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return (rng >> 8) * (1.0f / 16777216.0f); }
};
constexpr int kModBankSlots = kAllBanks * kBankSources;   // (MOD-V4 A, PW.6) every instrument's bank, PW.5's mixer bank and every mixer channel's
extern template class ModEngineT<kMods>;
extern template class ModEngineT<kModBankSlots>;
using ModEngine = ModEngineT<kMods>;
using BankEngine = ModEngineT<kModBankSlots>;
} // namespace prv
