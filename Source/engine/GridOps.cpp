// Paula's Revenge - (item 27 / D7, STUDY) see GridOps.h
#include "GridOps.h"
#include "Commands.h"
#include <algorithm>
#include <cmath>

namespace prv
{
static bool usedCell (const Cell& c) { return ! c.isEmpty(); }
static bool inTracks (int t) { return t >= 0 && t < kMaxTracks; }

int trackLines (const Block& b, int track) { const auto* g = b.grid (track); return g != nullptr ? LineGrid::count (b.lines, g->num, g->den) : b.lines; }
const Cell* trackCell (const Block& b, int track, int k)
{
    if (! inTracks (track) || k < 0 || k >= trackLines (b, track)) return nullptr;
    if (const auto* g = b.grid (track)) return k < (int) g->cells.size() ? &g->cells[(size_t) k] : nullptr;
    return &b.at (k, track);
}
Cell* trackCell (Block& b, int track, int k) { return const_cast<Cell*> (trackCell ((const Block&) b, track, k)); }
double trackLineAt (const Block& b, int track, int k) { const auto* g = b.grid (track); return g != nullptr ? (double) k * g->den / g->num : k; }
int trackLineNear (const Block& b, int track, double at)
{
    const auto* g = b.grid (track); const double k = g != nullptr ? at * g->num / g->den : at;
    return std::clamp ((int) std::floor (k + 0.5), 0, std::max (0, trackLines (b, track) - 1));
}
static bool meets (int k, int num, int den) { return (k * den) % num == 0; }   // (does own line k start with a song line?)
bool trackAccepts (const Block& b, int track, int k, uint8_t cmd, uint8_t param)
{
    const auto* g = b.grid (track); return g == nullptr || ! isSongCommand (cmd, param) || meets (k, g->num, g->den);
}
// what can't stand on that line goes; how many
static int fitCommands (Cell& c, int k, int num, int den)
{
    if (meets (k, num, den)) return 0;
    int n = 0;
    if (isSongCommand (c.cmd, c.param)) { c.cmd = c.param = 0; ++n; }
    if (isSongCommand (c.cmd2, c.param2)) { c.cmd2 = c.param2 = 0; ++n; }
    return n;
}
// how far a cell's note starts from its line, in lines (Mxx), and the cell without it
static double takeMicro (Cell& c)
{
    const uint8_t M = cmdLetter ('M'); double by = 0;
    auto take = [&] (uint8_t& cm, uint8_t& pa) { if (cm != M) return; by = pa == 0 ? 0.0 : pa < 0x80 ? pa / 128.0 : pa == 0x80 ? 0.0 : -(pa - 0x80) / 128.0; cm = pa = 0; };
    if (c.note > 0 && c.note <= kNoteMax) { take (c.cmd, c.param); take (c.cmd2, c.param2); }
    return by;
}
static bool putMicro (Cell& c, double by)   // (false: no free effect column, or nothing to say it with)
{
    const int m = (int) std::lround (by * 128.0); if (m == 0) return true;
    if (c.note == 0 || c.note > kNoteMax || std::abs (m) > 0x7f) return false;
    const uint8_t p = (uint8_t) (m > 0 ? m : 0x80 - m), M = cmdLetter ('M');
    if (c.fx1Empty()) { c.cmd = M; c.param = p; return true; }
    if (c.fx2Empty()) { c.cmd2 = M; c.param2 = p; return true; }
    return false;
}

GridChange setTrackGrid (Block& b, int track, int num, int den, GridNotes how)
{
    GridChange r; const bool plain = num == den;
    if (! inTracks (track)) { r.why = "NO SUCH TRACK"; return r; }
    if (! plain && ! LineGrid::known (num, den)) { r.why = "NOT A GRID THERE IS"; return r; }
    if (plain) num = den = 1;
    const auto* was = b.grid (track); const int n0 = was != nullptr ? was->num : 1, d0 = was != nullptr ? was->den : 1;
    if (n0 == num && d0 == den) { r.ok = true; for (int k = 0; k < trackLines (b, track); ++k) if (const auto* c = trackCell (b, track, k)) r.kept += usedCell (*c); return r; }
    const int lines = LineGrid::count (b.lines, num, den);
    std::vector<Cell> made ((size_t) lines); std::vector<double> off ((size_t) lines, 0.0);
    for (int k = 0; k < trackLines (b, track); ++k)
    {
        const auto* from = trackCell (b, track, k); if (from == nullptr || ! usedCell (*from)) continue;
        if (how == GridNotes::Clear) { ++r.lost; continue; }
        Cell c = *from;
        if (how == GridNotes::KeepLines)
        {
            if (k >= lines) { ++r.lost; continue; }
            r.commands += fitCommands (c, k, num, den); made[(size_t) k] = c; ++r.kept; continue;
        }
        // its time in the new lines, its own Mxx taken in; the nearest free line, Mxx for what is left
        const double by = takeMicro (c), at = (k + by) * d0 / n0 * num / den; int to = std::clamp ((int) std::floor (at + 0.5), 0, lines - 1);
        if (usedCell (made[(size_t) to]))   // (taken: the line on its other side, when it is free)
        {
            const int other = at < to ? to - 1 : to + 1;
            if (other < 0 || other >= lines || usedCell (made[(size_t) other]) || std::abs (at - other) >= 1.0) { ++r.lost; continue; }
            to = other;
        }
        r.commands += fitCommands (c, to, num, den);
        const bool said = putMicro (c, at - to); if (! usedCell (c)) continue;   // (nothing but a song command that couldn't stay)
        made[(size_t) to] = c; if (said) ++r.kept; else ++r.moved;
    }
    b.grids.erase (std::remove_if (b.grids.begin(), b.grids.end(), [track] (const LineGrid& g) { return g.track == track; }), b.grids.end());
    for (auto& row : b.rows) row[(size_t) track] = Cell {};
    if (plain) for (int l = 0; l < lines; ++l) b.at (l, track) = made[(size_t) l];
    else
    {
        LineGrid g; g.track = track; g.num = (uint8_t) num; g.den = (uint8_t) den; g.cells = std::move (made);
        b.grids.insert (std::upper_bound (b.grids.begin(), b.grids.end(), track, [] (int t, const LineGrid& x) { return t < x.track; }), std::move (g));
    }
    r.ok = true; return r;
}

TrackClip copyTrack (const Block& b, int track, int from, int to)
{
    TrackClip c; if (! inTracks (track)) return c;
    if (const auto* g = b.grid (track)) { c.num = g->num; c.den = g->den; }
    for (int k = std::max (0, from); k <= std::min (to, trackLines (b, track) - 1); ++k) { const auto* x = trackCell (b, track, k); c.cells.push_back (x != nullptr ? *x : Cell {}); }
    return c;
}
TrackPaste pasteTrack (Block& b, int track, int at, const TrackClip& clip)
{
    TrackPaste r; if (! inTracks (track) || at < 0) return r;
    const auto* g = b.grid (track); const int n = g != nullptr ? g->num : 1, d = g != nullptr ? g->den : 1; r.otherTiming = n != clip.num || d != clip.den;
    for (int i = 0; i < (int) clip.cells.size(); ++i)
    {
        auto* to = trackCell (b, track, at + i); if (to == nullptr) { r.past += usedCell (clip.cells[(size_t) i]); continue; }
        Cell c = clip.cells[(size_t) i]; if (g != nullptr) r.commands += fitCommands (c, at + i, n, d);
        *to = c; ++r.put;
    }
    return r;
}
void insertTrackLine (Block& b, int track, int k)
{
    const auto* g = b.grid (track); if (trackCell (b, track, k) == nullptr) return;
    for (int i = trackLines (b, track) - 1; i > k; --i) { Cell c = *trackCell (b, track, i - 1); if (g != nullptr) fitCommands (c, i, g->num, g->den); *trackCell (b, track, i) = c; }
    *trackCell (b, track, k) = Cell {};
}
void deleteTrackLine (Block& b, int track, int k)
{
    const auto* g = b.grid (track); const int n = trackLines (b, track); if (trackCell (b, track, k) == nullptr) return;
    for (int i = k; i + 1 < n; ++i) { Cell c = *trackCell (b, track, i + 1); if (g != nullptr) fitCommands (c, i, g->num, g->den); *trackCell (b, track, i) = c; }
    *trackCell (b, track, n - 1) = Cell {};
}

void fitGrids (Block& b) { for (auto& g : b.grids) if (const auto n = (size_t) LineGrid::count (b.lines, g.num, g.den); g.cells.size() < n) g.cells.resize (n); }
bool gridsMeet (const Block& b, int line) { for (const auto& g : b.grids) if (g.startsOn (line) < 0) return false; return true; }
std::vector<LineGrid> sliceGrids (const Block& b, int from, int to, std::vector<int>* bad)
{
    std::vector<LineGrid> out;
    for (const auto& g : b.grids)
    {
        const int k0 = g.startsOn (from); if (k0 < 0) { if (bad != nullptr) bad->push_back (g.track); continue; }
        LineGrid s = g; s.cells.assign ((size_t) LineGrid::count (to - from + 1, g.num, g.den), Cell {});
        for (int k = 0; k < (int) s.cells.size() && k0 + k < g.held (b.lines); ++k) s.cells[(size_t) k] = g.cells[(size_t) (k0 + k)];
        out.push_back (std::move (s));
    }
    return out;
}

// ---- a MOD
static void ontoLines (Block& b, int speed, ModLoss& m)
{
    for (const auto& g : b.grids)
    {
        for (auto& row : b.rows) row[(size_t) g.track] = Cell {};
        for (int k = 0; k < g.held (b.lines); ++k)
        {
            Cell c = g.cells[(size_t) k]; if (! usedCell (c)) continue;
            const bool note = c.note != 0; const double by = takeMicro (c);
            double held = 0; auto ed = [&] (uint8_t& cm, uint8_t& pa) { if (note && cm == 0xE && (pa >> 4) == 0xD) { held = pa & 15; cm = pa = 0; } }; ed (c.cmd, c.param); ed (c.cmd2, c.param2);   // (its own note delay counts in)
            const double at = std::max (0.0, (k + by) * g.den / g.num + held / speed); int line = (int) std::floor (at + 1e-9); double ticks = (at - line) * speed; int tick = (int) std::lround (ticks);
            if (tick >= speed) { ++line; tick = 0; ticks = 0; }
            if (line >= b.lines) { m.lost += note; continue; }
            auto& to = b.at (line, g.track); if (usedCell (to)) { m.lost += note; continue; }
            fitCommands (c, k, g.num, g.den);
            if (tick > 0 && note) { if (! c.fx1Empty() && c.fx2Empty()) { c.cmd2 = c.cmd; c.param2 = c.param; } c.cmd = 0xE; c.param = (uint8_t) (0xD0 | std::min (tick, 15)); }   // (a MOD has one effect a note: its time first)
            to = c; if (note) { if (std::abs (ticks - tick) < 1e-6) ++m.exact; else ++m.moved; }
        }
    }
    b.grids.clear();
}
std::unique_ptr<Song> withoutGrids (const Song& song, ModLoss* loss)
{
    ModLoss m; m.tracks = song.gridTracks(); m.notes = song.gridNotes(); auto s = std::make_unique<Song> (song);
    for (auto& b : s->blocks) ontoLines (b, std::max (1, song.speed), m);
    if (loss != nullptr) *loss = m; return s;
}
ModLoss modLoss (const Song& song) { ModLoss m; m.tracks = song.gridTracks(); m.notes = song.gridNotes(); for (auto b : song.blocks) if (! b.grids.empty()) ontoLines (b, std::max (1, song.speed), m); return m; }
}
