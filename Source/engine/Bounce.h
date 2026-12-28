// Paula's Revenge - bouncing a highlighted part of the pattern to audio (plain C++)
#pragma once

#include "Player.h"
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace prv
{
// withFx: the mixer (the tracks' strips: EQ, inserts, fader, sends and their returns);
// instrumentFx: the instruments' own inserts
struct BounceRange
{
    int block = 0, line0 = 0, line1 = 0, track0 = 0, track1 = 0; bool withFx = false; bool instrumentFx = false;
    // (Production Workflow PW08, D4; CP13 review priority 1)
    int  onlyInstrument = -1;   // >= 0: that instrument's performance alone - another instrument's note on its tracks ends it (as live)
    bool instrumentEq = true;   // false: the instruments' own EQ and UTILITY left out too (mode B / C: their raw sound)
    int  group = -1;            // >= 0: that group's output (after its effects and fader) - the tracks routed into it, whatever the range's tracks
    float normaliseDb = 1.0f;   // <= 0: the peak brought to that many dBFS (e.g. -0.3); above 0: left as rendered
    // (PW08) progress (0..1) after each piece rendered, on the rendering thread; false cancels (error "CANCELLED", nothing made)
    std::function<bool (double)> progress;
};

struct BounceResult
{
    std::vector<float> left, right;   // the audio (at the sample rate asked for)
    std::vector<int> instruments;     // the instruments played in the range (0-based) that are in the audio
    std::vector<int> leftOut;         // MIDI-out instruments in the range: hardware, so not in the audio
    double secondsPerLine = 0;        // how long a line lasted at the start (the tempo and speed there)
    bool rangeCut = false, tailCut = false;   // (PR-AUD-024) the 5-minute range or the 20 s tail limit cut it short
    float gainDb = 0.0f;                      // (PW08) what normalising applied (0: none)
};

// the instruments whose notes are in the range (a note without an instrument number counts
// as the one last set on its track, earlier in the block)
std::vector<int> instrumentsInRange (const Song&, const BounceRange&);

// Plays just those lines of those tracks (from the range's first line, at the tempo and speed
// set there) and records them. Without the mixer: the tracks before their mixer strips. With it: after their
// strips (EQ, inserts, fader) plus what they send to SEND A / B through the returns (the master's
// inserts and the machine's output stage aren't in it); a track routed into a group through that group (its inserts and fader,
// nested groups' too - PW08), lined up with the master as the live mix is. After the last line, plug-in notes and
// looped samples are let go and it records on until quiet (-80 dB for 0.25 s, at most 10 s).
bool bounceRange (const Song&, const PaulaOptions&, double sampleRate, const BounceRange&, BounceResult&,
                  std::function<std::unique_ptr<PluginSynth> (int, const Instrument&, double)> synthFactory,
                  std::string& error,
                  std::function<std::unique_ptr<Effect> (int, const FxSlot&, double)> pluginFactory = nullptr);

// ---- (Production Workflow PW08, D4) the bounce modes' song operations - plain C++, unit tested
// B / C: the new (or replaced) instrument keeps the source's own processing: its EQ and UTILITY, its inserts (plug-ins with their states;
// the copies get new effect ids) and its MACRO knobs (routes aimed at its own inserts follow to the copy's)
void copyInstrumentProcessing (Song&, int from, int to);
// C: where an instrument is used outside a scope (the range's lines and tracks of its block): every other place - notes in other blocks
// (phrases' blocks too) or elsewhere in this block, LAYERs, $xx tables, GRANULAR - and how many song positions play the block
// changes: what C in its slot would play differently - a modulator started by its notes that moves its effects (one note starts it once)
struct ScopeReport { std::vector<std::string> outside, changes; int blockPositions = 0; bool safe() const { return outside.empty() && changes.empty(); } };
// what moves the instrument's own effects while it plays: modulators ("MOD 3 (ENV)"; those its notes start, again in noteStarted) and
// automation ("BLOCK 2 LANE: ..." / "TRACK 1 AUTOMATION: ..."). A prints them into the sound; B doesn't copy them - they stay with the
// source, and the copy's effects stay where they're set; C keeps them live on its slot, but its one note starts a note-started one once
struct ProcessingMoves
{
    std::vector<std::string> modulators, noteStarted, automation;
    bool any() const { return ! modulators.empty() || ! automation.empty(); }
};
ProcessingMoves instrumentProcessingMoves (const Song&, int instrument, const BounceRange&);
ScopeReport instrumentOutsideScope (const Song&, int instrument, const BounceRange&);
// A / B / C: the bounce as a sample instrument played AS RECORDED (full level, centred, straight - so the sides and the voice character
// it was recorded with aren't applied twice); C-3 plays it as recorded
Instrument instrumentFromBounce (const BounceResult&, double sampleRate, const std::string& name);
// C: where the one note goes - the line of the instrument's first note in the scope, on a track it plays on at that line where no other
// instrument has a note in the scope (that track: nothing else cuts the bounce off). track -1: none - C can't keep the performance
// (A or B, placed by hand, instead). The render for C starts at that line (renderRange)
struct OneNotePlace { int line = -1, track = -1; std::vector<int> tracks; BounceRange renderRange; };
OneNotePlace oneNotePlace (const Song&, int instrument, const BounceRange&);
// C: the instrument's notes in the scope become one note: `target`'s C-3 at the place; its other notes on that track go, and on its other
// tracks become OFFs (they cut whatever rang there, as its notes did). Every other instrument's note and every command stay.
// False (nothing changed) if there's no place
bool replaceScopeWithOneNote (Song&, int instrument, int target, const BounceRange&);

// ---- (CP17 review s9; item 8, D9) RENDER WAV's THE HIGHLIGHTED RANGE: a song of just the range's lines (the selected tracks; the others
// silent, their strips still running), the tempo and speed in force at its first line, its envelopes from there - played once
std::unique_ptr<Song> rangeSong (const Song&, const BounceRange&);
// (item 27) why a range can't be cut out: a track of it has a grid of its own with no line starting where the range does ("": it can)
std::string gridRangeFault (const Song&, const BounceRange&);

// ---- (CP16 review s8) a finished bounce into the song, as the BOUNCE dialog chooses it - one call, so it is tested as the app uses it.
// NewInstrument: the first free slot (A, the highlighted notes, a group); NewWithProcessing: the same plus the source's processing (B);
// ReplaceInPlace: the source's slot becomes the bounce keeping its EQ / UTILITY / inserts / MACROs / modulators / automation, its notes
// in the scope one C-3 (C - safe, or REPLACE EVERYWHERE chosen); CloneAndRemap: a new instrument with the processing, the scope's notes
// one C-3 of it, the source and every other part untouched (C). The notes change only for the C choices (D4). Nothing changes on failure.
enum class BounceApply { NewInstrument, NewWithProcessing, ReplaceInPlace, CloneAndRemap };
int  firstFreeInstrument (const Song&);   // -1: all 63 in use
bool applyBounce (Song&, BounceApply, int instrument, const BounceRange& scope, const BounceResult&, double sampleRate, const std::string& name,
                  int& slot, std::string& error);
// (CP18 review s6) the highlighted notes' bounce as BOUNCE always made it (16-bit, mono when both sides are the same), and RESAMPLE's
// (cut to exactly its lines with a 2 ms fade at the end, a slice a beat - a line when fewer than 8 lines, in time at any tempo): built on
// the message thread from a render made on its own thread
Instrument bouncedInstrument (const BounceResult&, double sampleRate, const std::string& name);
Instrument resampledInstrument (const BounceResult&, double sampleRate, int lines, const std::string& name);

// (CP18 review s7) a render's audio usable at all: no NaN or infinity anywhere (a plug-in that failed while processing); peak: its loudest
bool renderAudioValid (const BounceResult&, float* peak = nullptr);

// (CP18 review s7) the hosted plug-ins a render of this range needs - the instruments' synths that play in it, their inserts (instrument
// effects in), the tracks' inserts, the groups they reach, the returns and the master (mixer effects in), a group's own (a group's bounce).
// A plug-in elsewhere in the song isn't needed: it can't stop this render being complete
struct RenderNeeds { std::vector<int> slots, synths; };
RenderNeeds renderNeeds (const Song&, const BounceRange&);
} // namespace prv
