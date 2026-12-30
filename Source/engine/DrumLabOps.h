// Paula's Revenge - TWISTED DRUM LAB in the song (item 34, s7-s10, s13): a pattern put into a tracker channel, written out as ordinary instruments and notes, bounced.
// Everything is planned first - what it needs, where it goes, what can't be done - and nothing is changed unless all of it can be. Nothing is left out without being said
#pragma once
#include "DrumLab.h"
#include "Bounce.h"
#include <functional>
#include <string>
#include <vector>

namespace prv
{
bool drumLabAt (const Song&, int instrument);
// ---- live: the pattern's note on one channel
struct DrumInsert { bool ok = false, occupied = false; std::string why; };   // (occupied: a note is there - asked about first)
// a lane's insert among the app's plug-in places (past every insert of the song's own mixer, before the instruments')
constexpr int kLanePluginBase = 20000;
constexpr int lanePluginPlace (int instrument, int innerSlot) { return kLanePluginBase + instrument * kTotalSlots + innerSlot; }
// a lane's effect goes or becomes another: what moved the old one's knobs from the song (modulation routes, automation envelopes). How many; taken out when `take`
int laneEffectMoves (Song&, int instrument, int lane, int insert, bool take);
DrumInsert canInsertDrumPattern (const Song&, int instrument, int pattern, int block, int line, int track, bool replace = false);   // (nothing changed)
DrumInsert insertDrumPattern (Song&, int instrument, int pattern, int block, int line, int track, bool replace = false);

// ---- written out
enum class DrumExport { SeparateTracks, SingleTrack, KickSnare };   // (KickSnare, PW.12: kick and snare on the track picked, the other drums on the tracks after it - as few as they fit on without cutting each other)
struct DrumExportAsk { int instrument = 0, pattern = 0, block = 0, line = 0, track = 0; DrumExport how = DrumExport::SeparateTracks; bool addTracks = false, lengthenBlock = false, allowClose = false; };   // (allowClose: the owner has seen `notes` and agreed)
struct DrumExportPlan
{
    bool ok = false; std::vector<std::string> why;       // why not, each in words
    bool needsTracks = false, needsLines = false, needsInstruments = false, notFaithful = false;   // (what would help: more tracks, a longer block; or it can't be: play it live, bounce it)
    std::vector<int> lanes, tracks, instruments;         // lane k goes to tracks[k] with instruments[k] (a single track: the same one for all)
    int close = 0; std::vector<std::string> notes;       // hits the tracker can only play nearly the same, and how they differ: never written without allowClose, and never to a single track (that one is faithful or it isn't written)
    std::vector<std::string> names; std::vector<int> muted;   // muted lanes stay in the lab: said
    std::vector<DrumRole> roles; std::vector<char> guessed;   // (KickSnare: what each lane was taken for, and whether from its name alone)
    std::vector<int> twin; int reused = 0;                                      // (lanes whose very same instrument the song has already: no second copy)
    int tracksUsed = 0;                                  // (how many different ones)
    int setUpTracks = 0, setUpInstruments = 0;           // look empty, but the song names them (a strip, a knob, a leftover note...): left alone
    int lines = 0, freeTracks = 0, freeInstruments = 0, newTracks = 0, newLines = 0;   // (0: as they are)
    std::vector<std::pair<int, Cell>> cells;             // (lane index k, its cell), step by step: row = position / lanes of the pattern - see cellAt
    const Cell* cellAt (int k, int line) const { const size_t i = (size_t) (line * (int) lanes.size() + k); return i < cells.size() && ! cells[i].second.isEmpty() ? &cells[i].second : nullptr; }
};
// is the song's instrument `slot` exactly what lane `lane` of the kit would become? (its settings compared by the song file's writer: setDrumInstrumentTwin; not set: never)
std::function<bool (const Song&, int slot, const Song& asLane)>& drumInstrumentTwin();
DrumExportPlan planDrumExport (const Song&, const DrumExportAsk&);
bool applyDrumExport (Song&, const DrumExportAsk&, const DrumExportPlan&);   // (planned again and compared: false, nothing changed, when the song isn't the one planned for)
// a step as tracker commands: Exact (the same samples), Close (why: what differs), No (one cell can't say it: why)
enum class DrumCell { Exact, Close, No };
DrumCell drumStepCell (const DrumStep&, int lane, const Instrument&, double lineSamples, int speed, Cell&, std::string& why, bool legacyTiming = false, const StepTiming* part = nullptr, double labGroove = 0, double noteGroove = 0, bool lateLegacy = false);   // (part: one line's share of a roll over several steps)
                                                                                                                                                 // (legacyTiming: a song on the old note timing, whose EDx ignores Cxx)
// (labGroove: how late, in lines, the lab plays this line's steps - FOLLOW SONG GROOVE; noteGroove: how late the song's GROOVE makes a plain note there. The cell is written so that what is heard stays: a note
// GROOVE already moves is left plain, any other says its own place - Mxx and EDx aren't moved by GROOVE)
// how long a lane's sound lasts after a hit, in seconds (its sample and envelope; a loop without an end: forever)
double drumSoundSeconds (const Instrument&, int pitch);

// ---- a sample for a lane out of the song's own instruments: a copy with its effects and modulation; the original isn't touched
bool copyInstrumentToLane (const Song&, int instrument, DrumKit&, int lane);

// ---- audio: a song that plays the pattern once, only the lanes asked for (a bit each; 0: as heard), for bounceRange
struct DrumBounce { std::unique_ptr<Song> song; BounceRange range; };
DrumBounce drumBounceSong (const Song&, int instrument, int pattern, uint16_t lanes = 0);
// exactly the pattern's length (a loop), or on to the end of its tails; every stem of one pattern as long as the others
void trimDrumBounce (BounceResult&, double sampleRate, int lines, bool keepTails);
void levelDrumStems (std::vector<BounceResult>&);
}
