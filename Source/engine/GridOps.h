// Paula's Revenge - (item 27 / D7, STUDY: not reviewed, nothing in the app offers it) editing a track with a grid of its own (LineGrid, option B).
// Everything that puts notes into such a track, takes them out or changes its block goes through here, so nothing is lost without being counted
#pragma once
#include "Song.h"
#include <memory>
#include <string>

namespace prv
{
// ---- the lines of a track as it is edited: its own where it has a grid, the song's elsewhere
int trackLines (const Block&, int track);
Cell* trackCell (Block&, int track, int k);
const Cell* trackCell (const Block&, int track, int k);
double trackLineAt (const Block&, int track, int k);                 // where that line starts, in song lines
int trackLineNear (const Block&, int track, double songLine);        // the one nearest to a place (the cursor going from track to track)
// may this command stand on that line? (a song command only where the line starts with one of the song's)
bool trackAccepts (const Block&, int track, int k, uint8_t cmd, uint8_t param);

// ---- giving a track a grid and taking it back
enum class GridNotes { KeepTiming, KeepLines, Clear };                // each note as near to its time as it goes (Mxx finds the rest) | line n becomes line n: it plays faster or slower | start empty
struct GridChange
{
    bool ok = false; std::string why;                                 // (nothing was changed when not ok)
    int kept = 0, moved = 0, lost = 0, commands = 0;                  // cells kept where they were heard; not exactly (no free effect column for Mxx); without a place; song commands that can't stand there
    bool complete() const { return ok && moved == 0 && lost == 0 && commands == 0; }
};
GridChange setTrackGrid (Block&, int track, int num, int den, GridNotes);   // (num 1, den 1: an ordinary track again)

// ---- copy and paste, cell for cell (its own lines; the ratio is kept beside them to say when the timing will differ)
struct TrackClip { int num = 1, den = 1; std::vector<Cell> cells; };
TrackClip copyTrack (const Block&, int track, int from, int to);
struct TrackPaste { int put = 0, past = 0, commands = 0; bool otherTiming = false; };   // cells put; past the block's end; song commands left out; the lines are of another length there
TrackPaste pasteTrack (Block&, int track, int at, const TrackClip&);
void insertTrackLine (Block&, int track, int k);                      // what follows moves down, the last goes
void deleteTrackLine (Block&, int track, int k);

// ---- the block changes
void fitGrids (Block&);                                               // after its length changed: every grid has the cells it needs
bool gridsMeet (const Block&, int line);                              // do all its grids have a line that starts with this song line?
// the lines [from, to] as a block of their own; the tracks whose grid has no line starting at `from` are named in `bad` (their notes are left out)
std::vector<LineGrid> sliceGrids (const Block&, int from, int to, std::vector<int>* bad = nullptr);

// ---- a MOD: no grids there. How the notes of one can still go, and what each way costs
struct ModLoss { int tracks = 0, notes = 0, exact = 0, moved = 0, lost = 0; };   // (exact, moved, lost: with ONTO THE SONG'S LINES)
ModLoss modLoss (const Song&);
// a copy without grids: their notes on the song's lines with a note delay (EDx) where that hits or comes near their time; two in one line: the first stays
std::unique_ptr<Song> withoutGrids (const Song&, ModLoss* = nullptr);
}
