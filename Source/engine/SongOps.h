// Paula's Revenge - song structure operations (plain C++, unit tested)
#pragma once

#include "Song.h"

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
} // namespace prv
