// Paula's Revenge - song structure operations (plain C++, unit tested)
#pragma once

#include "Song.h"
#include <array>

namespace prv
{
// Move one sequence entry from `from` to `to`. Returns false if nothing moved.
bool moveSequenceEntry (Song& song, int from, int to);

// Swap the contents of blocks a and b and update the sequence, so the song
// sounds exactly the same; only the block numbers change.
bool swapBlockNumbers (Song& song, int a, int b);

// The lowest-numbered block that is empty and not used in the sequence, or a
// new block number at the end. -1 if the song already has 256 blocks.
int nextFreeBlock (const Song& song);

// Give sequence position `seqPos` its own copy of its block, in the next free
// block (see above). No other block numbers change. Returns the new block
// number, or -1 if there's no room.
int cloneInPlace (Song& song, int seqPos);

// (Production Workflow item 42) CLONE IN PLACE over the highlighted positions from..to (inclusive): each one gets its own
// copy of the block it plays (two positions that played one block get a copy each). All or nothing: when the free blocks
// can't cover every position nothing changes and -1 comes back; otherwise how many were cloned. `made`, when given, gets
// the new block numbers in position order.
int cloneRangeInPlace (Song& song, int from, int to, std::vector<int>* made = nullptr);
// (PW.4 C07) the same for any set of positions, not only a run of them (Cmd-click in the SEQUENCE list): each its own copy, in song
// order; the room counted first, so a refusal (-1) changes nothing. How many were cloned
int cloneSetInPlace (Song& song, std::vector<int> positions, std::vector<int>* made = nullptr);

// COMBINE: the blocks at song positions from..to (inclusive) one after another in a new block, which
// takes their place in the song (one position). Sections inside the range go; the first one stays.
// Returns the new block, or -1: kTooLong (over 256 lines), or no room for a block.
constexpr int kCombineTooLong = -2;
int combinePositions (Song& song, int from, int to);

// Double the block's length; the new second half is an exact copy of the
// first (notes and both effect columns). False if it would pass 256 lines.
bool doubleBlockLength (Block& b);

// Halve the block's length, keeping the first half. `secondHalfDiffered` says
// whether the removed half was different from the first (so data was lost).
// False if the block has fewer than 2 lines.
bool halveBlockLength (Block& b, bool& secondHalfDiffered);

// ---- song sections (labelled dividers in the sequence)
// Index of the section starting exactly at `pos`, or -1
int sectionAt (const std::vector<SongSection>& sections, int pos);
// The positions [from, to] of the section containing seqPos (the part before
// the first divider counts as a section too)
void sectionRange (const Song& song, int seqPos, int& from, int& to);
// Keep sections sorted, one per position, inside a sequence of `length`
void tidySections (std::vector<SongSection>& sections, int length);
// Positions were inserted at `at` / removed from `at`: move the dividers with the music
void sectionsInserted (std::vector<SongSection>& sections, int at, int count, int newLength);
void sectionsRemoved (std::vector<SongSection>& sections, int at, int count, int newLength);

// ---- (Beta 3: PF-001 / PF-002 / PF-014) a run of song positions as something to cut, copy, paste and move: the block
// each one plays, and the section dividers that start inside the run (their `pos` counted from the run's first position).
// A position is an INSTANCE of a block: none of these touch the blocks themselves, and positions that share a block
// still share it afterwards.
struct SeqClip
{
    std::vector<int> blocks;
    std::vector<SongSection> sections;
    bool empty() const { return blocks.empty(); }
};
SeqClip copyPositions (const std::vector<int>& sequence, const std::vector<SongSection>& sections, int from, int to);
// Take positions from..to out. Dividers move with the music; one whose first positions went starts at what follows.
// A song keeps at least one position: false (nothing changed) if the range is the whole sequence.
bool removePositions (std::vector<int>& sequence, std::vector<SongSection>& sections, int from, int to);
// Put the clip in before position `at` (at = the length: at the end). Its dividers come with it; when it brings any, the
// music it was put in front of keeps the section it was in (a divider of that name is added after the clip).
// False (nothing changed) if the song would pass `maxLength` positions.
bool insertPositions (std::vector<int>& sequence, std::vector<SongSection>& sections, int at, const SeqClip& clip, int maxLength);
// Move positions from..to so that they sit before `insertBefore` (a position in the sequence as it is now; the length = to
// the end). Returns where the run now starts, or -1 if it would land where it is.
int movePositions (std::vector<int>& sequence, std::vector<SongSection>& sections, int from, int to, int insertBefore);
// PASTE TO BLOCK (PF-014, as corrected at checkpoint 2): the contents of `src` - every cell of every track (note,
// instrument, both effect columns, so volume commands too) and its automation - into `dst`, an existing block. `dst`
// keeps its name; nothing else about the song changes (its number, the positions that play it). takeLength: `dst`
// becomes as long as `src` (nothing of the copy is left out). Otherwise `dst` keeps its length: a longer copy is cut at
// the end, a shorter one leaves the rest of `dst` empty.
void pasteBlockContents (Block& dst, const Block& src, bool takeLength);
// How many of the block's lines from `fromLine` on hold anything (what keeping a shorter length would leave out)
int blockLinesUsedFrom (const Block& b, int fromLine);
// The number of tracks the block uses: the highest track with anything on it, plus one (0 = empty)
int blockTracksUsed (const Block& b);

// ---- (PF-016) PURGE UNUSED BLOCKS. What points at a block by its number: the song's positions (`sequence`) and the
// instruments' PHRASES. (Nothing else in a song does: sections count positions, automation lives inside its block.)
// A block neither of those plays is unused. The plan lists them and gives every block its new number; applying it
// takes the unused ones out, closes the numbers up and changes every reference in one go. At least one block stays.
struct BlockPurgePlan
{
    std::vector<int> unused;       // the blocks that would go, in order
    std::vector<int> emptyUnused;  // those of them that hold nothing at all (no cell, no automation, no name)
    std::vector<int> newNumber;    // for every block now: its number afterwards, or -1 if it goes
    int kept = 0;
};
// onlyEmpty: only the unused blocks that hold nothing go (the others keep their place in the plan as kept)
BlockPurgePlan planBlockPurge (const Song& song, bool onlyEmpty = false);
// Returns how many blocks went (0: nothing to do, nothing changed). The plan must be for this song as it is.
int applyBlockPurge (Song& song, const BlockPurgePlan& plan);
// Every block number the song holds is a block it has: an empty list, or what is wrong (one line each)
std::vector<std::string> checkBlockReferences (const Song& song);
bool blockIsEmpty (const Block& b);

// ---- (PF-015) PURGE UNUSED INSTRUMENTS. An instrument's number (1-63, shown in hex 01-3F) is held in:
//   1. every cell's instrument column, in every block (all 16 tracks, every line - also lines past a block's length);
//   2. $xx TABLE commands (either effect column of a cell; either command of a row of any instrument's TABLE);
//   3. automation and modulation targets - a block's automation lanes, the tracks' AUTO A / B, the modulators' routes,
//      the instruments' MACRO routes and own knobs - in three forms: one of the instrument's insert slots, the instrument
//      itself (kAutoInstrumentBase + n), one of its MACROs (kInstMacroBase + n * 4 + knob);
//   4. the arrays kept per instrument: the instruments, their inserts, their MACROs;
//   5. GRANULAR's SAMPLE control (the number of the instrument whose sample it plays).
// (Tracks, blocks, chords, CV sources and the sidechain hold no instrument number. The hosted plug-ins are made again
// from the song by the caller.)
// USED: named by a cell or a $xx; aimed at by an automation lane, an AUTO knob or a modulator; played from by another
// used instrument's GRANULAR or TABLE (and so on down the chain); or a LAYER (it plays another track's notes). Its own
// knobs and MACROs don't make it used, and nor does anything an unused instrument names.
// The plan: instruments that hold something and aren't used go; those used keep their order and close up from 01.
struct InstrumentPurgePlan
{
    std::vector<int> unused;       // (0-based) the instruments that hold something and would go
    std::vector<int> newIndex;     // for each of the 63: its place afterwards (0-based), or -1 (it goes, or was empty)
    int kept = 0;                  // how many are used (they become 01 .. kept)
    int renumbered = 0;            // how many of those change number
};
InstrumentPurgePlan planInstrumentPurge (const Song& song);
// (PW.10 review s4D, NEW-101) an instrument has just been put at `index` with its effects and MACROs - a copy of instrument `from`, or read from a file (from = -1): what in it names
// itself (its modulation bank, knobs, macros, TRIGGER, a GRANULAR's own sample) now names it where it is, never the instrument it came from; its effects get identities of their
// own. A copy's routes to something shared - a track's volume - and its LAYER stay with the original, or both would move it: returns how many routes that left out
// (keepShared: written to a file, where nothing is moved twice - all of it goes)
int adoptInstrument (Song& song, int index, int from, bool keepShared = false);
// Does it, on this song: false (nothing changed) if the plan isn't for the song as it is.
bool applyInstrumentPurge (Song& song, const InstrumentPurgePlan& plan);
// Every instrument number the song holds is 1-63 (or none), and every target is one the song can have: an empty list,
// or what is wrong.
std::vector<std::string> checkInstrumentReferences (const Song& song);
bool instrumentHoldsSomething (const Instrument& in);
// is a track (or are instruments' numbers) named by anything in the song - set up, moved, listened to, played, by a leftover note, knob, route or table - although it looks empty?
bool trackSpokenFor (const Song& song, int track);
bool trackSetUp (const Song& song, int track);   // (the same, its notes apart: a fader, an effect, a name, something that moves or follows it)
uint64_t instrumentsSpokenFor (const Song& song);   // (a bit each)
bool instrumentMovedFromOutside (const Song& song, int index);   // (an envelope, a knob or a modulator of the song's moves something of it)
// something plays along with a track's notes (a LAYER, a modulator's NOTES FROM / TRACK): more notes there would be more of it
bool trackListenedTo (const Song& song, int track);

// ---- (Production Workflow item 9; CP12 review priority 1) TRACK ORDER: tracks moved to other places, every reference with them.
// perm[t] = the place track t goes to (a permutation of 0 .. kMaxTracks - 1). What follows its track:
//   1. its column in every block (all lines, also past a block's length) - the phrases' blocks too - and each phrase's track;
//   2. its name, its pan and the Paula channel it plays on - its automatic L / R side and its 8CH GRIT partner (trackChannel: set
//      where the new place's channel differs, cleared where it is the place's own - so moving it back gives the song as it was);
//   3. its mixer channel (EQ, the eight inserts with their effects' ids, sends, fader), its destination, its AUTO A / B knobs;
//   4. every target aimed at it - one of its insert slots, or its strip (kModStripBase + t) - in the automation lanes, the AUTO
//      knobs, the modulators' routes and the instruments' MACRO routes, and a target's label naming it as "TRACK n";
//   5. the modulators' TRACK (FOLLOWER) and NOTES FROM; the SIDECHAIN DUCK's tracks; the instruments' OUTPUT and LAYER tracks;
//      the CV sources' tracks.
// (Groups, returns, the master, instruments, blocks, the sequence and the tables hold no track number. No command names a track.)
// False - nothing changed - if perm isn't a permutation, moves a track at or past numTracks, or changes nothing.
using TrackPerm = std::array<int, kMaxTracks>;
bool applyTrackOrder (Song& song, const TrackPerm& perm);
TrackPerm trackMovePerm (int from, int to, int numTracks);   // a drag: track `from` to place `to`, those between move up or down one
TrackPerm inverseTrackPerm (const TrackPerm& perm);
bool isTrackPerm (const TrackPerm& perm);
int remapTrackTarget (int target, const TrackPerm& perm);   // a slot or strip target of a track, moved; anything else as it is

// (PG-001) a block's length in bars: 16 lines to the bar (4 lines a beat, 4 beats). 64 -> "4", 24 -> "1.5", 20 -> "1.25".
double blockBars (int lines);
std::string blockBarsText (int lines);   // "4 BARS", "1 BAR", "1.5 BARS"
} // namespace prv

namespace prv
{
// ---- chords
// A v0.11 song played 0xy on a CHORD instrument's note as two intervals (x and y semitones up).
// This gives each different 0xy used that way a chord slot with those notes and writes the slot
// numbers into the pattern as #xy, so the song sounds the same with the chord table. Returns the number
// of slots used, or -1 if the table had no room (nothing is changed then).
int convertLegacyChords (Song& song);
// A v0.13 song played 0xy on a CHORD instrument's note as chord slot xy. Chords are #xy now:
// this turns those cells into #xy (0xy is an arpeggio again) and clears the CHORD flags.
// Returns the number of cells changed.
int convertChordFlags (Song& song);
// (Beta 3.1 Test Build 4, PF-027) the TABLE BANK: the first empty slot (-1: all 255 filled); how many pattern notes use &xx
// for a slot (0-254); the slots the pattern names with & that have no rows (those notes play as if there were no &)
int firstFreeBankSlot (const Song& song);
int bankUses (const Song& song, int slot);
std::vector<int> emptyBankReferences (const Song& song);

// (Production Workflow item 17, PB-011; owner 20 Dec 2026) a loaded sample into an instrument. A sample instrument that
// already has a sample keeps every setting (AMP ENV, AMIGA L/R and pan, filter and its envelope, volume, tuning, BEAT SYNC /
// STRETCH settings, TABLE, its EQ and UTILITY, knobs, phrases, slice settings ...): only the sample itself changes - its data,
// rate and name, and the new file's own loop. What belonged to the old sample is cleared: START / END, the old loop, the slices
// and the rendered stretch (STRETCH fits the new sample again). An empty slot, a synth or a plug-in instrument gets the new
// instrument whole, as before. Call under the audio lock: it only moves and swaps (nothing is allocated or freed there) - the
// old sample's data leaves in `in`, to be freed after the lock
void loadSampleInto (Instrument& target, Instrument& in);

// (Production Workflow item 57, PF-057) REPLACE - KEEP SETTINGS: an instrument's sound source (a sample, a built-in synth or a VST / AU
// synth) replaced by another - of the same kind or not - keeping every setting that isn't the source's own: VOL, OUT, MONO, tuning, pan
// and AMIGA L/R, the AMP and FILTER envelopes and filter, EQ and UTILITY, its inserts with their automation and modulation, MACROs,
// TABLE, phrases, LAYER, BEAT SYNC / STRETCH and slice settings, ON / OFF. The pattern's notes keep naming it (it stays in its slot).
// What belongs to the old source goes with it: a sample's data, loop, START / END, slices and rendered stretch; a synth's or plug-in's
// own settings. When the new source numbers its parameters differently (another kind, another plug-in), what was learned on the old
// one's parameters can't carry over: its own knobs (L / Q / H / W) and the track knobs (V / J) on them are cleared, and automation
// lanes on them are BYPASSED - kept with their points, not played; ON / OFF targets stay. A MIDI OUT or CV OUT has no sound for these
// settings to shape: it isn't offered as the new source (an empty instrument has nothing to keep). With a sample replacing a sample it
// is exactly loadSampleInto (item 17).
struct ReplaceKeep
{
    Instrument merged;                              // what the instrument becomes (made outside the lock); after apply: the old one
    bool sameParams = false;                        // old and new number their own parameters the same way: everything carries over
    std::vector<std::pair<int, int>> lanes;         // (block, lane) on the old source's own parameters: bypassed
    std::vector<std::pair<int, int>> trackKnobs;    // (track, knob) on them: cleared
    std::vector<AutoTarget> spare;                  // (empty targets to swap in: nothing is freed under the lock)
    int knobsCleared = 0;                           // its own knobs learned on the old source's parameters
    // (Modulation V4) modulation routes on the old source's own parameters: its own bank's (cleared in `merged`), the mixer's banks' (bank - 0
    // PW.5's, 1 + c channel c's - source, route: cleared by apply, swapped with spareRoutes - nothing freed under the lock)
    int bankRoutesCleared = 0;
    struct MixerBankRoute { int bank, source, route; };
    std::vector<MixerBankRoute> mixerBankRoutes;
    std::vector<ModRoute> spareRoutes;
    std::string from, to, cleared;                  // "A SAMPLE", "THE TG 101"; what didn't carry over (for the message)
};
std::string sourceParamSpace (const Instrument&);   // what its own parameter numbers mean: "SAMPLE", the plug-in's key, "" (empty)
// (message thread) false + why when it can't be done; it allocates
bool planReplaceKeep (const Song&, int instrument, const Instrument& made, ReplaceKeep& out, std::string* why = nullptr);
void applyReplaceKeep (Song&, int instrument, ReplaceKeep&);   // (under the audio lock: swaps and flags only)

// (Production Workflow items 22 + 54) which tracks play each instrument: bit t = track t + 1, for each instrument (index 0 = 01).
// song: every block (as PURGE UNUSED INSTRUMENTS counts them); block: the one given (-1: none). A note's instrument column and a
// TABLE command naming it count on that track; a LAYER instrument counts on its layer track where its source track has notes.
struct InstrumentUsage
{
    std::array<uint32_t, kMaxInstruments> song {}, block {};
};
InstrumentUsage instrumentUsage (const Song& song, int block);

// (Production Workflow item 56, D15) the song's timeline: when each line starts in one pass of the song (or of a block played on its
// own) and how long that pass lasts - from the song's tempo / speed and what the patterns do to them (Fxx speed / tempo, F00 stop,
// Bxx jump, Dxx break, E6x line loops, EEx row delay), as the Player plays them. A pass ends where the Player wraps (the end of the
// sequence, or a jump back) or stops (F00). Computed on the message thread from a song copy or under no lock (it only reads).
struct SongTimeline
{
    enum class End { Finished, Wrapped, JumpedBack, Stopped, TooLong };
    double total = 0.0;                                   // seconds, one pass
    End end = End::Finished;
    int jumpBackTo = -1;                                  // (JumpedBack) the position it goes back to: it loops from there for ever
    std::vector<std::vector<double>> lineStart;           // [position][line] the first time the line starts (-1: not reached)
    double at (int seqPos, int line) const
    {
        if (seqPos < 0 || seqPos >= (int) lineStart.size() || line < 0 || line >= (int) lineStart[(size_t) seqPos].size()) return -1.0;
        return lineStart[(size_t) seqPos][(size_t) line];
    }
};
SongTimeline songTimeline (const Song& song, int onlyBlock = -1);   // onlyBlock >= 0: that block looping on its own (BLOCK play)
// ... and, called before it (outside the lock: it builds a string), what that load will clear, for the status line ("" = nothing)
std::string sampleLoadClears (const Instrument& target);
} // namespace prv

