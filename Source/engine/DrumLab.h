// Paula's Revenge - TWISTED DRUM LAB (Production Workflow item 34; owner's approval of 28 Dec 2026, docs/tasks/PW10_FINAL_DECISIONS_2026-12-28.md s3-s13)
//
// One instrument that plays whole drum patterns: up to 16 sample lanes and eight patterns of 1, 2, 4 or 8 bars, all heard through the one tracker channel its note is on.
// A kit holds a small song of its own - each lane an ordinary Paula instrument with its own track, each pattern a block - and a second Player plays it, so samples,
// envelopes, filters, EQ, insert effects, modulation and the tracker's commands are the app's own, not another version of them. It has no clock: the song's Player tells
// it every tick, at its exact sample. The notes C-3 to G-3 start patterns 1 to 8.
#pragma once
#include "Song.h"
#include "PluginSynth.h"
#include <array>
#include <atomic>
#include <algorithm>
#include <cmath>
#include <functional>
#include <memory>

namespace prv
{
constexpr const char* kDrumLabKey = "SYN:DRUMLAB";
constexpr int kDrumLanes = 16, kDrumPatterns = 8, kDrumStepsPerBar = 16, kDrumMaxBars = 8, kDrumMaxHits = 16, kDrumMaxOver = 16, kDrumMaxLate = 5;
constexpr int kDrumFirstNote = 60;                       // MIDI: C-3, pattern 1

struct DrumStep
{
    uint8_t vel = 0;                                     // 1 .. 127; 0: no hit
    int8_t  pitch = 0;                                   // semitones, -24 .. 24
    uint8_t hits = 1;                                    // a roll: this many, evenly over what is left of the step
    uint8_t late = 0;                                    // ticks after the step's start, 0 .. 5
    uint8_t cmd = 0, param = 0;                          // one tracker command
    uint8_t over = 1;                                    // (PW.12) the roll's hits evenly over this many steps: 1, 2 or 4, since PW.13 up to 16 (cut short by the lane's next step, or the pattern's end)
    uint8_t from = 0, to = 0;                            // (PW.13) a roll whose hits go from one velocity to another in even steps, 1 .. 127 (vel: the louder of the two); 0: every hit at vel
    bool on() const { return vel > 0; }
    bool shaped() const { return hits > 1 && from > 0 && to > 0; }
    int  hitVel (int k) const { return ! shaped() ? vel : std::clamp ((int) std::lround (from + ((double) to - from) * k / (hits - 1)), 1, 127); }
    void shape (int a, int b) { from = (uint8_t) a; to = (uint8_t) b; if (a > 0) vel = (uint8_t) std::max (a, b); }
    bool operator== (const DrumStep& o) const { return vel == o.vel && pitch == o.pitch && hits == o.hits && late == o.late && cmd == o.cmd && param == o.param && over == o.over && from == o.from && to == o.to; }
};
struct DrumPattern
{
    int bars = 2;                                        // 1, 2, 4 or 8
    std::vector<DrumStep> steps = std::vector<DrumStep> ((size_t) (kDrumLanes * kDrumStepsPerBar * 2));   // step by step, 16 lanes each
    int lines() const { return bars * kDrumStepsPerBar; }
    DrumStep& at (int lane, int step) { return steps[(size_t) (step * kDrumLanes + lane)]; }
    const DrumStep& at (int lane, int step) const { return steps[(size_t) (step * kDrumLanes + lane)]; }
    bool needsPw13() const;
    int hitsIn (int lane) const { int n = 0; for (int s = 0; s < lines(); ++s) n += at (lane, s).on(); return n; }
    bool empty() const { for (const auto& s : steps) if (s.on()) return false; return true; }
    // shorter: the steps past the end go (how many: asked about first); longer: the new bars are empty
    int  lostBy (int newBars) const;
    void setBars (int newBars);
    void repeatTo (int newBars);                         // (PW.12) longer: what is there again and again to its end, every lane, every step's settings
    static constexpr int kBarSteps = kDrumStepsPerBar * kDrumLanes;
    std::vector<DrumStep> bar (int b) const;             // one bar, all 16 lanes
    void setBar (int b, const std::vector<DrumStep>&);
    int  hitsInBar (int b) const;
    bool operator== (const DrumPattern& o) const { return bars == o.bars && steps == o.steps; }
};
enum class DrumChange { Now, NextBar, PatternEnd };      // when a pattern asked for while one plays takes over

// what the Player that plays a kit needs beside its cells: a roll's hits and a delay for each step
// (first and gap: a roll over several steps, in lines - gap 0: evenly over what is left of its own line)
// (level: 0, or - a roll that fades - this line's hits' own Cxx values, 1 .. 64)
struct StepTiming { uint8_t hits = 1, late = 0; float first = 0, gap = 0; std::array<uint8_t, kDrumMaxHits> level {}; };
// (PW.12, brief s11) what a lane is, for the KICK + SNARE export. FromName: not said - taken from its sample's name, and shown as a guess
enum class DrumRole : uint8_t { FromName, Kick, Snare, Percussion };
struct StepSource { virtual ~StepSource() = default; virtual const StepTiming* row (int block, int line) const = 0; };   // (one for each track)

struct DrumKit : StepSource
{
    DrumKit();
    DrumKit (const DrumKit&) = default;
    DrumKit& operator= (const DrumKit&) = default;
    Song song;                                           // instruments 1-16 on tracks 1-16; blocks 1-8, made from the patterns (compile)
    std::array<DrumPattern, kDrumPatterns> pattern;
    DrumChange change = DrumChange::NextBar;
    uint16_t mute = 0, solo = 0;                         // a bit a lane
    std::array<DrumRole, kDrumLanes> role {};
    DrumRole roleOf (int lane) const;                    // (never FromName: said, or guessed)
    bool needsPw12() const;                              // one-bar patterns, rolls over several steps or roles: a PW.11 can't read them
    bool heard (int lane) const { return solo != 0 ? (solo >> lane) & 1 : ! ((mute >> lane) & 1); }
    bool needsPw13() const;                              // rolls of more than 6 hits, over other lengths than 1, 2 and 4 steps, or that fade
    void compile (int p);                                // the pattern into its block; after any change to it
    void compileAll() { for (int p = 0; p < kDrumPatterns; ++p) compile (p); }
    // the hits of a lane that fall in one line, a roll over several steps' included: whose step they are (-1: none)
    static int hitsInLine (const DrumPattern&, int lane, int line, StepTiming&);
    static uint8_t levelOf (int vel);                    // a velocity as the Cxx it is
    static Cell cellFor (const DrumStep&, int lane);     // the step as the tracker would write it (its roll and delay apart)
    const StepTiming* row (int block, int line) const override;
    std::array<std::vector<StepTiming>, kDrumPatterns> timing;
    // a sample into a lane, or another instrument's sound (a copy: the original is never touched). Its pan becomes the lane's own
    void setLane (int lane, const Instrument& from, const std::string& name);
    bool laneUsed (int lane) const { return song.instruments[(size_t) lane].hasData(); }
};

// an instrument slot becomes a Drum Lab: an empty kit
void makeDrumLab (Instrument&);

std::unique_ptr<PluginSynth> createDrumLabSynth (double sampleRate);

// a lane's knobs, as the page shows them and as the song's modulation and automation move them: 0 .. 1 of their travel. The instrument's own settings; no copy
enum DrumParam { dpPitch, dpFine, dpVolume, dpPan, dpStart, dpEnd, dpCutoff, dpReso, dpFilterEnv, dpDrive, dpAttack, dpDecay, dpSustain, dpRelease, kDrumParams,
                 dpLoopStart = kDrumParams, dpLoopLength, dpEq, dpFx = dpEq + 9, kDrumLaneParams = dpFx + kInstInserts * kFxParams };   // (EQ: LOW / MID / HIGH, each FREQ GAIN Q; then the four effects' own)
extern const char* const kDrumParamNames[kDrumParams];
// (a plug-in in a lane's effect slot: its knobs are its five learned dials - the parameter each one turns; nullptr: not one of those)
const HostDial* drumLaneDial (const struct DrumKit&, int lane, int param);
float drumParam01 (const Instrument& lane, int param);
float drumParam01 (const struct DrumKit&, int lane, int param);   // (all of them, the effects' too)
void  setDrumParam (struct DrumKit&, int lane, int param, float v01);
bool  drumParamThere (const struct DrumKit&, int lane, int param);        // the lane has a sound, the effect is there and has that knob
bool  drumParamMoves (const struct DrumKit&, int lane, int param);        // ... and modulation / automation may move it
std::string drumParamName (const struct DrumKit&, int lane, int param);   // "LANE 2 DELAY TIME"
void  startDrumEq (ChannelEq&);                                     // the three points, where they aren't set yet
void  setDrumParam (Instrument& lane, int param, float v01);
const std::vector<struct SynthParam>& drumLabParams();   // (builtinParams of the lab: param = lane * kDrumLaneParams + the knob)

// the playing kit, for its page (any thread reads the atomics; the calls under the processor's lock)
class DrumLabSynth : public PluginSynth
{
public:
    DrumLabSynth(); ~DrumLabSynth() override;
    void prepare (double sampleRate, int maxBlock) override;
    void noteOn (int midiNote, int velocity, int offset) override;
    void noteOff (int midiNote, int offset) override;
    void allNotesOff (int offset) override;
    void pitchBend (int, int) override {}
    void controller (int, int, int) override {}
    void setParameter (int, float) override;             // (modulation, automation: beside the kit's own setting, never written into it)
    void restoreParameter (int) override;
    float parameterBase (int) const override;
    void render (float* left, float* right, int numSamples) override;
    int  latency() const override;
    void update (const Instrument&) override;
    void updateSong (const Song&) override;
    void lineVolume (int cxx) override { live = cxx < 0; }
    void transport (double, double, bool playing) override { songPlays = playing; }
    void songTick (const SongTick&) override;
    void blockClock (int64_t c) override;
    void playerOptions (const PaulaOptions&) override;
    // a lane heard once, with its own settings (HEAR, a step put in)
    void hearLane (int lane, int velocity, int pitch);
    class MixerEngine& mixer();                          // (its effects: made outside the lock, as the song's are)
    std::function<std::unique_ptr<class Effect> (int, const FxSlot&, double)> pluginFactory;
    std::atomic<int> uiPattern { -1 }, uiStep { -1 }, uiQueued { -1 };   // (what is being worked out now)
    // (PW.13) what is HEARD at that place of the player's sample clock: the steps are worked out ahead of the sound by the song's delay compensation and the device
    struct Shown { int pattern = -1, step = -1; };
    Shown shownAt (int64_t clock) const;
    // (PW.13; under the lock, before its note) the page's PLAY while the song plays: from the step that belongs to the song's line, so its bars are the song's bars
    void joinSong() { join = true; }
    std::atomic<float> uiLane[kDrumLanes] {};            // each lane's level
private:
    struct Impl; std::unique_ptr<Impl> d;
    bool live = false, songPlays = false, join = false;
    static constexpr int kSteps = 1024; std::atomic<uint64_t> stepRing[kSteps] {}, stepClock[kSteps] {}; std::atomic<uint64_t> stepCount { 0 };   // (one writer, the audio thread)
    void stampStep (int64_t clock, int pattern, int step);
};
} // namespace prv
