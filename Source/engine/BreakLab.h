// Paula's Revenge - BREAK LAB (PW.19, Jamie 1 Jan 2027; docs/tasks/PW19_BREAK_LAB_AND_TRACKER_2027-01-01.md): what is done to a break without touching it. Its markers, each slice's own
// processing, a groove taken from it, a layer under it and the pattern preview, all kept beside the sample. Nothing is heard in the song, and nothing in the song changes, until the owner
// keeps the slices, saves a new instrument or writes the preview into a block. Plain C++, unit tested (Tests/Pw19Test.cpp).
// The drums, the slice processing, the layer and the pattern tools follow Jamie's own Break Lab for the Twisted PolyEnd Tracker (breakCore.h, breakDrums.h, sliceShape.h, breakLayer.h,
// PatternTools.cpp at v1.24.0), without that machine's limits. The stretch, the styles and the re-edits are Paula's own, as they were.
#pragma once

#include "BreakTools.h"
#include "Groove.h"
#include <array>
#include <atomic>
#include <cmath>
#include <memory>
#include <string>
#include <vector>

namespace prv
{
constexpr int kLabSlices = 64, kLabLines = 64;        // (every slice has a note: C-3 upwards, the last four of 64 the notes under it, as the keys wrap)
int noteForSlice (int slice, int slices);
int sliceForNote (int note, int slices);

// one slice: as recorded unless told otherwise
struct LabSlice
{
    int at = 0;                       // where it starts in the sample
    float gain = 0.0f;                // dB, -24 .. 12
    int pitch = 0;                    // semitones, -24 .. 24. Alone it is a sampler's: higher is shorter. With STRETCH or LENGTH the length stays
    float stretch = 100.0f;           // %, 25 .. 2000: the Akaizer's
    int filter = 0;                   // under 0 a low-pass, over 0 a high-pass, to 100
    int bits = 16;                    // 16 .. 4
    float attack = 0.0f;              // ms, 0 .. 20
    float decay = 100.0f;             // %: 100 rings on as recorded, less dies away sooner
    float cycle = 35.0f;              // %: the stretch's grains, small buzzes to large stutters
    int length = 0;                   // kLabLengths: 0 as recorded, else a note value at the break's tempo
    bool reverse = false, lock = false;
    int kind = -1;                    // -1: as it is heard; else HitKind, chosen by hand
    bool plain() const { return gain == 0.0f && pitch == 0 && stretch == 100.0f && filter == 0 && bits == 16 && attack == 0.0f && decay == 100.0f && length == 0 && ! reverse; }
    void reset() { const int a = at, k = kind; const bool l = lock; *this = {}; at = a; kind = k; lock = l; }
    void takeProcessing (const LabSlice& o) { const int a = at, k = kind; const bool l = lock; *this = o; at = a; kind = k; lock = l; }
    bool operator== (const LabSlice&) const = default;
};
struct LabLength { const char* name; double steps; };   // (in 1/16 notes)
constexpr int kLabLengths = 18;                           // (the number is saved: new ones go on the end)
const LabLength& labLength (int i);                       // SOURCE, 1/32, 1/16, 1/8, 1/4, 1/2, 1 BAR, 2 BARS, then 1/32T to 1/2T and 1/32D to 1/2D
const std::array<int, kLabLengths>& labLengthOrder();     // ... as a list shows them: each value, its triplet, its dotted
int labCycleSamples (float percent);                      // 1 .. 100 % to 20 .. 2000 samples

struct LabGroove
{
    std::array<uint8_t, 16> late {};                      // % of a line later, for each 1/16 of a bar: the earliest is on the line
    std::array<uint8_t, 16> accent { 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100 };   // % of a note's own volume
    uint16_t heard = 0;                                   // a bit for each 1/16 a hit was on; the others go by their kind (on or off the 1/8)
    bool operator== (const LabGroove&) const = default;
};
constexpr int kReadyGrooves = 9;
const char* readyGrooveName (int i);                      // SWING 54 .. 66, 2-STEP, LAZY SNARE, ROLLER, DRAG, BOUNCE
LabGroove readyGroove (int i);

enum class LabTool : uint8_t { CutUp, GhostNotes, RandomSlices, Ratchets, Shuffle, GhostRoll, HalfTime, DoubleTime, Rotate, Humanise, Morph, ShiftTime, Count };
constexpr int kLabTools = (int) LabTool::Count;
const char* labToolName (int t);
// what a tool asks for: up to two amounts and two choices. An empty name: it has none
struct LabToolAsk { const char* name[4]; int lo[2], hi[2], start[4]; const char* unit[2]; std::vector<const char*> choice[2]; };
const LabToolAsk& labToolAsk (int t);

constexpr int kBeatStyles = 12;                           // the seven LAB styles, the four rebuilds, GARAGE
const char* beatStyleName (int i);

struct BreakLabState
{
    int length = 0;                                       // the sample it belongs to: another one, and it isn't used
    std::vector<LabSlice> slices;
    std::vector<int> kept;                                // the instrument's own slices when they were last the same: changed elsewhere since, they are taken over
    int cut = 0, sens = 50;                               // 0 AUTO, else that many equal parts
    int bars = 1;                                         // of the source
    double bpm = 0.0;                                     // 0: what its BARS make it
    bool fit = true, keepPitch = false, keepTime = true;   // (fit: as many lines as it has beats, whatever the tempo; keepPitch: stretched to them, not played faster)
    float crossfade = 1.0f;                               // ms, 0 .. 20
    // GROOVE
    LabGroove groove; bool grooveTaken = false, grooveTiming = true, grooveVolume = false, grooveAll = false; int grooveAmount = 65;
    // LAYER
    int layer = -1; float layerLevel = -8.0f; std::array<bool, 4> layerKinds { true, true, false, false };
    // the preview: notes of slices (instrument number 1 stands for this one), ordinary commands beside them
    int patternBars = 2, style = 0, wild = 50; bool exact = true, patternMade = false;
    std::array<Cell, kLabLines> pattern {}, before {};    // (before: as it was when the last tool was applied - REVERT)
    bool canRevert = false;
    int tool = 0; std::array<std::array<int, 4>, kLabTools> ask {};
    bool edited() const { for (const auto& s : slices) if (! s.plain()) return true; return false; }
    bool layered() const { return layer >= 0; }
    int  patternLines() const { return patternBars * 16; }
    std::vector<int> points() const { std::vector<int> p; for (const auto& s : slices) p.push_back (s.at); return p; }
    bool operator== (const BreakLabState&) const = default;
};
// for this instrument: its own state when it is for this very sample, else a fresh one with the instrument's slices (or the hits found in it)
BreakLabState labFor (const Instrument&);
double labRate (const Instrument&);                       // Hz it sounds at as recorded
double labBpm (const Instrument&, const BreakLabState&);
int labLines (const Instrument&, const BreakLabState&);   // how many lines it lasts when it is fitted to the tempo

// ---- the slices. All keep them in order, the first at 0, at most 64
std::vector<HitKind> hearHits (const Instrument&, const std::vector<int>& points);   // each against the others of the same break
std::vector<HitKind> labKinds (const Instrument&, const BreakLabState&);              // ... and those chosen by hand
struct LabCut { int slices = 0, locked = 0, leftOut = 0; };                           // (leftOut: too near a locked one, or past 64)
LabCut labDetect (const Instrument&, BreakLabState&);     // by CUT and SENS. A locked slice stays where it is, with its processing
int  labZero (const Instrument&, int at, int reach = 0);  // the nearest zero crossing (reach 0: 5 ms)
int  labAdd (const Instrument&, BreakLabState&, int at);  // its number, -1: none added. The preview's notes go on playing what they played
bool labRemove (const Instrument&, BreakLabState&, int slice);    // (the first and a locked one stay)
bool labMove (const Instrument&, BreakLabState&, int slice, int at);

// ---- the sound
struct LabStretch { double asked = 100.0, used = 100.0; bool can() const { return std::abs (asked - used) < 0.01; } };   // %: what its LENGTH or STRETCH asks for, and what it gets (25 .. 2000)
LabStretch labStretch (const Instrument&, const BreakLabState&, int slice);
double labSeconds (const Instrument&, const BreakLabState&);   // how long the whole break would be
double labMostSeconds (const Instrument&);                // ... and may be: 10 minutes, or the sample's own length when it is longer
struct LabAudio { std::vector<float> left, right; double rate = 44100.0; std::vector<int> points; float peak = 0.0f; bool tooLong = false; };   // (1.0: full scale; tooLong: nothing was made)
LabAudio labRender (const Instrument&, const BreakLabState&, int only = -1, const Instrument* layer = nullptr, const std::atomic<bool>* stop = nullptr);           // the whole break, or one slice; `layer` under it
Instrument labInstrument (const Instrument&, const BreakLabState&, const Instrument* layer, float& loweredDb, const std::atomic<bool>* stop = nullptr, const BreakLayers* bake = nullptr);            // SAVE NEW: a break of its own, turned down only as far as it would clip. bake (PW.20): these live layers made part of its sample; else its own stay live, with its new slices

// ---- the pattern
struct LabPlaced { int hits = 0, crowded = 0, beyond = 0; };   // crowded: hits that have no line of their own at 16 to a bar; beyond: past the preview's end
LabPlaced labAsPlayed (const Instrument&, BreakLabState&);    // the break as it is, where its slices fall (EXACT: Mxx; else on the line)
LabReport labWriteBeat (BreakLabState&, const std::vector<HitKind>&, uint32_t seed);
LabReport labMutate (BreakLabState&, const std::vector<HitKind>&, uint32_t seed);
LabReport labRerollBar (BreakLabState&, const std::vector<HitKind>&, int bar, uint32_t seed);
struct LabChange { int notes = 0, noRoom = 0, timed = 0; bool refused = false; };   // refused: nothing was changed, two hits would meet.   // noRoom: both effect columns are full; timed: notes whose own timing was replaced
LabChange labApplyTool (BreakLabState&, const std::vector<HitKind>&, int ticks, uint32_t take, const std::array<Cell, kLabLines>* other = nullptr);   // (other: what MORPH goes to)
bool labTakeGroove (const Instrument&, BreakLabState&);       // false: under four hits
// on any cells, a line apart: notes moved and turned up or down as the groove has it. Notes with EDx or a note-off are left
LabChange labApplyGroove (Cell* first, int stride, int lines, const LabGroove&, int amount, bool timing, bool volume);

// into the song: what is there is looked at first
struct LabWrite { int lines = 0, hits = 0, others = 0, own = 0, left = 0; };   // others / own: lines there now of another instrument (or a command alone) / of this one; left: hits that had no empty line
LabWrite labPlanWrite (const Song&, const BreakLabState&, int instrument, int block, int track);
LabWrite labWriteInto (Song&, const BreakLabState&, int instrument, int slices, int block, int track, bool replace);   // replace false: only where a line is empty
std::unique_ptr<Song> labPreviewSong (const Song&, const Instrument&, const BreakLabState&, const Instrument* layer, const std::atomic<bool>* stop = nullptr, const BreakLayers* live = nullptr);  // live (PW.20): these layers, not the instrument's own. null: stopped, or too long. What PREVIEW plays: one block, one track, this instrument processed
} // namespace prv
