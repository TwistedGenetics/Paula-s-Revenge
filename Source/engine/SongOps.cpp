// Paula's Revenge - song structure operations
#include "SongOps.h"
#include "FxIdentity.h"
#include "BuiltinSynths.h"
#include "Modulation.h"
#include <cmath>
#include <cstdio>
#include <algorithm>

namespace prv
{
bool moveSequenceEntry (Song& song, int from, int to)
{
    const int n = (int) song.sequence.size();
    if (from < 0 || from >= n) return false;
    to = std::clamp (to, 0, n - 1);
    if (to == from) return false;
    const int v = song.sequence[(size_t) from];
    song.sequence.erase (song.sequence.begin() + from);
    song.sequence.insert (song.sequence.begin() + to, v);
    return true;
}

bool swapBlockNumbers (Song& song, int a, int b)
{
    const int n = (int) song.blocks.size();
    if (a < 0 || b < 0 || a >= n || b >= n || a == b) return false;
    std::swap (song.blocks[(size_t) a], song.blocks[(size_t) b]);
    for (auto& s : song.sequence)
        if (s == a) s = b;
        else if (s == b) s = a;
    return true;
}

int nextFreeBlock (const Song& song)
{
    for (int b = 0; b < (int) song.blocks.size(); ++b)
    {
        if (std::find (song.sequence.begin(), song.sequence.end(), b) != song.sequence.end()) continue;
        const auto& blk = song.blocks[(size_t) b];
        bool empty = true;
        for (int l = 0; l < kMaxLines && empty; ++l)
            for (int t = 0; t < kMaxTracks && empty; ++t)
            {
                const Cell& c = blk.at (l, t);
                empty = c.note == 0 && c.instr == 0 && c.cmd == 0 && c.param == 0 && c.cmd2 == 0 && c.param2 == 0;
            }
        if (empty) return b;
    }
    return (int) song.blocks.size() < kMaxBlocks ? (int) song.blocks.size() : -1;
}

int cloneInPlace (Song& song, int seqPos)
{
    if (seqPos < 0 || seqPos >= (int) song.sequence.size()) return -1;
    const int b = song.safeBlock (song.sequence[(size_t) seqPos]);
    const int nb = nextFreeBlock (song);
    if (nb < 0) return -1;
    Block copy = song.blocks[(size_t) b];
    if (nb == (int) song.blocks.size()) song.blocks.push_back (std::move (copy));
    else song.blocks[(size_t) nb] = std::move (copy);
    song.sequence[(size_t) seqPos] = nb;   // nothing else is renumbered
    return nb;
}
int cloneRangeInPlace (Song& song, int from, int to, std::vector<int>* made)
{
    const int n = (int) song.sequence.size();
    if (from > to) std::swap (from, to);
    if (from < 0 || to >= n) return -1;
    std::vector<int> ps;
    for (int p = from; p <= to; ++p) ps.push_back (p);
    return cloneSetInPlace (song, std::move (ps), made);
}

int cloneSetInPlace (Song& song, std::vector<int> positions, std::vector<int>* made)
{
    const int n = (int) song.sequence.size();
    std::sort (positions.begin(), positions.end());
    positions.erase (std::unique (positions.begin(), positions.end()), positions.end());
    if (positions.empty() || positions.front() < 0 || positions.back() >= n) return -1;
    // the room first, so a refusal changes nothing: unused empty blocks plus the numbers not made yet (re-pointing a position
    // can only free more)
    int room = kMaxBlocks - (int) song.blocks.size();
    for (int b = 0; b < (int) song.blocks.size(); ++b)
    {
        if (std::find (song.sequence.begin(), song.sequence.end(), b) != song.sequence.end()) continue;
        const auto& blk = song.blocks[(size_t) b];
        bool empty = true;
        for (int l = 0; l < kMaxLines && empty; ++l)
            for (int t = 0; t < kMaxTracks && empty; ++t)
            {
                const Cell& c = blk.at (l, t);
                empty = c.note == 0 && c.instr == 0 && c.cmd == 0 && c.param == 0 && c.cmd2 == 0 && c.param2 == 0;
            }
        if (empty) ++room;
    }
    if (room < (int) positions.size()) return -1;
    if (made != nullptr) made->clear();
    for (int p : positions)
    {
        const int nb = cloneInPlace (song, p);
        if (nb < 0) return -1;   // (not reached: the room was counted)
        if (made != nullptr) made->push_back (nb);
    }
    return (int) positions.size();
}

int combinePositions (Song& song, int from, int to)
{
    const int n = (int) song.sequence.size();
    if (from > to) std::swap (from, to);
    if (from < 0 || to >= n || from == to) return -1;
    int total = 0;
    for (int p = from; p <= to; ++p) total += song.blocks[(size_t) song.safeBlock (song.sequence[(size_t) p])].lines;
    if (total > kMaxLines) return kCombineTooLong;
    const int nb = nextFreeBlock (song);
    if (nb < 0) return -1;
    Block made;
    made.clear();
    made.lines = total;
    made.name = song.blocks[(size_t) song.safeBlock (song.sequence[(size_t) from])].name;
    int at = 0;
    for (int p = from; p <= to; ++p)
    {
        const auto& b = song.blocks[(size_t) song.safeBlock (song.sequence[(size_t) p])];
        for (int l = 0; l < b.lines; ++l) made.rows[(size_t) (at + l)] = b.rows[(size_t) l];
        at += b.lines;
    }
    if (nb == (int) song.blocks.size()) song.blocks.push_back (std::move (made));
    else song.blocks[(size_t) nb] = std::move (made);
    song.sequence[(size_t) from] = nb;
    song.sequence.erase (song.sequence.begin() + from + 1, song.sequence.begin() + to + 1);
    // sections starting inside the combined part go (it's one position now); later ones move up
    auto& secs = song.sections;
    secs.erase (std::remove_if (secs.begin(), secs.end(), [&] (const SongSection& x) { return x.pos > from && x.pos <= to; }), secs.end());
    for (auto& x : secs) if (x.pos > to) x.pos -= to - from;
    tidySections (secs, (int) song.sequence.size());
    return nb;
}

bool doubleBlockLength (Block& b)
{
    const int n = b.lines;
    if (n < 1 || n * 2 > kMaxLines) return false;
    for (int l = 0; l < n; ++l) b.rows[(size_t) (n + l)] = b.rows[(size_t) l];
    for (auto& lane : b.lanes)   // the envelopes repeat too
    {
        const auto first = lane.points;
        for (const auto& p : first) if (p.pos < n) { auto q = p; q.pos += (float) n; lane.points.push_back (q); }
        lane.sort();
    }
    b.lines = n * 2;
    return true;
}

bool halveBlockLength (Block& b, bool& secondHalfDiffered)
{
    secondHalfDiffered = false;
    const int n = b.lines;
    if (n < 2) return false;
    const int keep = (n + 1) / 2;
    for (int l = keep; l < n; ++l)
    {
        const int src = l - keep;
        for (int t = 0; t < kMaxTracks; ++t)
        {
            const Cell& a = b.at (l, t);
            const Cell& c = b.at (src, t);
            if (a.note != c.note || a.instr != c.instr || a.cmd != c.cmd || a.param != c.param || a.cmd2 != c.cmd2 || a.param2 != c.param2)
                secondHalfDiffered = true;
        }
        b.rows[(size_t) l].fill (Cell{});
    }
    for (auto& lane : b.lanes)
        lane.points.erase (std::remove_if (lane.points.begin(), lane.points.end(), [keep] (const AutoPoint& p) { return p.pos >= (float) keep; }), lane.points.end());
    b.lines = keep;
    return true;
}

// ---------------------------------------------------------------- sections
int sectionAt (const std::vector<SongSection>& sections, int pos)
{
    for (int i = 0; i < (int) sections.size(); ++i) if (sections[(size_t) i].pos == pos) return i;
    return -1;
}

void sectionRange (const Song& song, int seqPos, int& from, int& to)
{
    const int n = (int) song.sequence.size();
    seqPos = std::clamp (seqPos, 0, std::max (0, n - 1));
    from = 0; to = n - 1;
    for (const auto& sec : song.sections)
    {
        if (sec.pos <= seqPos) from = std::max (from, sec.pos);
        else { to = std::min (to, sec.pos - 1); }
    }
}

void tidySections (std::vector<SongSection>& s, int length)
{
    s.erase (std::remove_if (s.begin(), s.end(), [length] (const SongSection& x) { return x.pos < 0 || x.pos >= length; }), s.end());
    std::stable_sort (s.begin(), s.end(), [] (const SongSection& a, const SongSection& b) { return a.pos < b.pos; });
    // one per position: keep the last one (the later section's music is what's left there)
    std::vector<SongSection> out;
    for (const auto& x : s)
    {
        if (! out.empty() && out.back().pos == x.pos) out.back() = x;
        else out.push_back (x);
    }
    s.swap (out);
}

void sectionsInserted (std::vector<SongSection>& s, int at, int count, int newLength)
{
    for (auto& x : s) if (x.pos >= at && x.pos > 0) x.pos += count;
    tidySections (s, newLength);
}

void sectionsRemoved (std::vector<SongSection>& s, int at, int count, int newLength)
{
    for (auto& x : s)
    {
        if (x.pos >= at + count) x.pos -= count;
        else if (x.pos >= at) x.pos = at;   // its first positions went: it now starts at what follows
    }
    tidySections (s, newLength);
}

// ---- runs of song positions (PF-001 / PF-002 / PF-014)
SeqClip copyPositions (const std::vector<int>& seq, const std::vector<SongSection>& secs, int from, int to)
{
    SeqClip c;
    const int n = (int) seq.size();
    if (from > to) std::swap (from, to);
    from = std::max (0, from); to = std::min (n - 1, to);
    if (from > to) return c;
    c.blocks.assign (seq.begin() + from, seq.begin() + to + 1);
    for (const auto& s : secs) if (s.pos >= from && s.pos <= to) c.sections.push_back ({ s.pos - from, s.name });
    return c;
}

bool removePositions (std::vector<int>& seq, std::vector<SongSection>& secs, int from, int to)
{
    const int n = (int) seq.size();
    if (from > to) std::swap (from, to);
    if (from < 0 || to >= n || to - from + 1 >= n) return false;
    seq.erase (seq.begin() + from, seq.begin() + to + 1);
    sectionsRemoved (secs, from, to - from + 1, (int) seq.size());
    return true;
}

bool insertPositions (std::vector<int>& seq, std::vector<SongSection>& secs, int at, const SeqClip& clip, int maxLength)
{
    const int count = (int) clip.blocks.size();
    if (count == 0 || (int) seq.size() + count > maxLength) return false;
    at = std::max (0, std::min ((int) seq.size(), at));
    tidySections (secs, (int) seq.size());
    // the section the music at `at` is in, when it doesn't start one itself (found before anything moves)
    std::string carried; bool hasCarried = false, startsOne = false;
    for (const auto& s : secs)
    {
        if (s.pos == at) startsOne = true;
        if (s.pos < at) { carried = s.name; hasCarried = true; }
    }
    const bool clipStartsOne = std::any_of (clip.sections.begin(), clip.sections.end(), [] (const SongSection& s) { return s.pos == 0; });
    seq.insert (seq.begin() + at, clip.blocks.begin(), clip.blocks.end());
    // dividers at or after the place move along with their music. (A divider on position 0 stays when the clip brings no
    // section of its own for that place: positions put in front of the song join its first section, as before.)
    for (auto& s : secs) if (s.pos >= at && (s.pos > 0 || clipStartsOne)) s.pos += count;
    for (const auto& s : clip.sections) if (s.pos >= 0 && s.pos < count) secs.push_back ({ at + s.pos, s.name });
    if (! clip.sections.empty() && hasCarried && ! startsOne && at + count < (int) seq.size())
        secs.push_back ({ at + count, carried });
    tidySections (secs, (int) seq.size());
    return true;
}

int movePositions (std::vector<int>& seq, std::vector<SongSection>& secs, int from, int to, int insertBefore)
{
    const int n = (int) seq.size();
    if (from > to) std::swap (from, to);
    if (from < 0 || to >= n) return -1;
    const int len = to - from + 1;
    if (len >= n || (insertBefore >= from && insertBefore <= to + 1)) return -1;   // (onto itself)
    const auto clip = copyPositions (seq, secs, from, to);
    int target = std::max (0, std::min (n, insertBefore));
    if (target > to) target -= len;
    if (! removePositions (seq, secs, from, to)) return -1;
    insertPositions (seq, secs, target, clip, (int) seq.size() + len);
    return target;
}

void pasteBlockContents (Block& dst, const Block& src, bool takeLength)
{
    const int srcLines = std::max (1, std::min (kMaxLines, src.lines));
    const int lines = takeLength ? srcLines : std::max (1, std::min (kMaxLines, dst.lines));
    const int n = std::min (lines, srcLines);
    for (int l = 0; l < kMaxLines; ++l)
        if (l < n) dst.rows[(size_t) l] = src.rows[(size_t) l];
        else dst.rows[(size_t) l].fill (Cell {});
    dst.lines = lines;
    dst.lanes = src.lanes;
    for (auto& lane : dst.lanes)   // (automation past the end goes with the lines it belonged to)
        lane.points.erase (std::remove_if (lane.points.begin(), lane.points.end(), [lines] (const AutoPoint& p) { return p.pos >= (float) lines; }), lane.points.end());
}

static bool cellUsed (const Cell& c) { return c.note != 0 || c.instr != 0 || c.cmd != 0 || c.param != 0 || c.cmd2 != 0 || c.param2 != 0; }

int blockLinesUsedFrom (const Block& b, int fromLine)
{
    int n = 0;
    for (int l = std::max (0, fromLine); l < std::min (b.lines, kMaxLines); ++l)
        for (int t = 0; t < kMaxTracks; ++t)
            if (cellUsed (b.at (l, t))) { ++n; break; }
    return n;
}

int blockTracksUsed (const Block& b)
{
    int top = 0;
    for (int l = 0; l < std::min (b.lines, kMaxLines); ++l)
        for (int t = kMaxTracks - 1; t >= top; --t)
            if (cellUsed (b.at (l, t))) { top = t + 1; break; }
    return top;
}

// ---- (PF-016) purge unused blocks
bool blockIsEmpty (const Block& b)
{
    if (! b.name.empty()) return false;
    for (const auto& lane : b.lanes) if (! lane.points.empty()) return false;
    return blockLinesUsedFrom (b, 0) == 0;
}

BlockPurgePlan planBlockPurge (const Song& song, bool onlyEmpty)
{
    BlockPurgePlan p;
    const int n = (int) song.blocks.size();
    std::vector<bool> used ((size_t) n, false);
    for (int b : song.sequence) if (n > 0) used[(size_t) song.safeBlock (b)] = true;   // (a position past the end plays the block it is clamped to)
    for (const auto& in : song.instruments)
        for (const auto& ph : in.phrases) if (ph.block >= 0 && ph.block < n) used[(size_t) ph.block] = true;
    p.newNumber.assign ((size_t) n, -1);
    for (int b = 0; b < n; ++b)
    {
        const bool empty = blockIsEmpty (song.blocks[(size_t) b]);
        if (! used[(size_t) b]) { p.unused.push_back (b); if (empty) p.emptyUnused.push_back (b); }
    }
    const auto& going = onlyEmpty ? p.emptyUnused : p.unused;
    int next = 0;
    for (int b = 0; b < n; ++b)
        if (std::find (going.begin(), going.end(), b) == going.end()) p.newNumber[(size_t) b] = next++;
    if (next == 0 && n > 0) { p.newNumber[0] = 0; next = 1; }   // (a song keeps a block)
    p.kept = next;
    if (onlyEmpty) p.unused = p.emptyUnused;
    p.unused.erase (std::remove_if (p.unused.begin(), p.unused.end(), [&] (int b) { return p.newNumber[(size_t) b] >= 0; }), p.unused.end());
    return p;
}

int applyBlockPurge (Song& song, const BlockPurgePlan& plan)
{
    const int n = (int) song.blocks.size();
    if ((int) plan.newNumber.size() != n || plan.kept >= n || plan.kept < 1) return 0;
    // (every reference is checked against the plan before anything moves: a block something still plays can't go)
    for (int b : song.sequence) if (plan.newNumber[(size_t) song.safeBlock (b)] < 0) return 0;
    for (const auto& in : song.instruments)
        for (const auto& ph : in.phrases) if (ph.block >= 0 && ph.block < n && plan.newNumber[(size_t) ph.block] < 0) return 0;
    std::vector<Block> kept ((size_t) plan.kept);
    for (int b = 0; b < n; ++b) if (plan.newNumber[(size_t) b] >= 0) kept[(size_t) plan.newNumber[(size_t) b]] = std::move (song.blocks[(size_t) b]);
    for (int& b : song.sequence) b = plan.newNumber[(size_t) std::clamp (b, 0, n - 1)];
    for (auto& in : song.instruments)
        for (auto& ph : in.phrases) if (ph.block >= 0 && ph.block < n) ph.block = plan.newNumber[(size_t) ph.block];
    song.blocks = std::move (kept);
    return n - plan.kept;
}

std::vector<std::string> checkBlockReferences (const Song& song)
{
    std::vector<std::string> bad;
    const int n = (int) song.blocks.size();
    if (n < 1) bad.push_back ("the song has no block");
    if (song.sequence.empty()) bad.push_back ("the song has no position");
    for (size_t p = 0; p < song.sequence.size(); ++p)
        if (song.sequence[p] < 0 || song.sequence[p] >= n) bad.push_back ("position " + std::to_string (p) + " plays block " + std::to_string (song.sequence[p]) + " of " + std::to_string (n));
    for (size_t i = 0; i < song.instruments.size(); ++i)
        for (const auto& ph : song.instruments[i].phrases)
            if (ph.block < 0 || ph.block >= n) bad.push_back ("instrument " + std::to_string (i + 1) + " has a phrase on block " + std::to_string (ph.block) + " of " + std::to_string (n));
    for (const auto& s : song.sections) if (s.pos < 0 || s.pos >= (int) song.sequence.size()) bad.push_back ("a section starts at position " + std::to_string (s.pos));
    return bad;
}

// ---- (PF-015) purge unused instruments
bool instrumentHoldsSomething (const Instrument& in)
{
    return in.hasData() || in.isPlugin() || ! in.name.empty() || in.hasPhrase() || in.rom != nullptr || in.table.used();
}

namespace
{
    // the instrument a target is about (-1: not an instrument's)
    int targetInstrument (int target)
    {
        if (target >= kInstMacroBase && target < kInstMacroBase + kMixInstruments * kInstMacros) return (target - kInstMacroBase) / kInstMacros;
        if (target >= kAutoInstrumentBase && target < kAutoInstrumentBase + kMaxInstruments) return target - kAutoInstrumentBase;
        if (isInstrumentSlot (target)) return instrumentOfSlot (target);   // (stage 6: its 4th insert too)
        if (isInstStripTarget (target)) return target - kModInstStripBase;   // (Modulation V4, M-11: its VOL / OUT / PAN)
        if (isInstEqTarget (target)) return target - kModEqInstBase;          // (Modulation V4: its EQ's points)
        return -1;
    }
    int movedTarget (int target, const std::vector<int>& to)
    {
        const int i = targetInstrument (target);
        if (i < 0 || to[(size_t) i] < 0) return target;
        const int n = to[(size_t) i];
        if (isInstStripTarget (target)) return kModInstStripBase + n;
        if (isInstEqTarget (target)) return kModEqInstBase + n;
        if (target >= kInstMacroBase) return kInstMacroBase + n * kInstMacros + (target - kInstMacroBase) % kInstMacros;
        if (target >= kAutoInstrumentBase) return kAutoInstrumentBase + n;
        return instrumentSlot (n, insertOfSlot (target));
    }
    int grainSource (const Instrument& in)   // (0-based; -1: not a GRANULAR playing a sample slot)
    {
        if (in.pluginKey != kGrainKey) return -1;
        const auto v = readBuiltinState (in);
        if ((int) v.size() <= grain::SampleSlot) return -1;
        const int s = (int) std::lround (v[(size_t) grain::SampleSlot]) - 1;
        return s >= 0 && s < kMaxInstruments ? s : -1;
    }
    template <typename Fn> void eachTarget (Song& song, Fn&& fn)   // (every target the song holds, with the instrument that owns it or -1)
    {
        for (auto& b : song.blocks) for (auto& lane : b.lanes) fn (lane.target, -1);
        for (auto& tr : song.mixer.trackAuto) for (auto& k : tr) fn (k.target, -1);
        for (auto& m : song.mixer.mods.mod) for (auto& r : m.route) fn (r.target, -1);
        for (int i = 0; i < kMixInstruments; ++i) for (auto& m : song.mixer.instMacro[i]) for (auto& r : m.route) fn (r.target, i);
        for (int i = 0; i < kMaxInstruments; ++i) for (auto& k : song.instruments[(size_t) i].knobs) fn (k.target, i);
        // (Modulation V4) the banks' routes: the mixer's (about anything), each instrument's (about itself). A link inside a bank
        // (kModModBase + source) names a source of that bank, not an instrument
        song.mixer.eachMixerBank ([&] (ModBank& b) { for (auto& m : b.src) for (auto& r : m.route) fn (r.target, -1); });
        for (int i = 0; i < kMaxInstruments; ++i) if (auto* b = song.instruments[(size_t) i].bank.get()) for (auto& m : b->src) for (auto& r : m.route) fn (r.target, i);
    }
}

namespace
{
    int trackOfTarget (int target);
    template <typename Fn> void eachModulator (const Song& songIn, Fn&& fn)
    {
        auto& song = const_cast<Song&> (songIn);   // (only read)
        for (auto& m : song.mixer.mods.mod) fn (m);
        song.mixer.eachMixerBank ([&] (ModBank& b) { for (auto& m : b.src) fn (m); });
        for (auto& in : song.instruments) if (auto* b = in.bank.get()) for (auto& m : b->src) fn (m);
    }
}
uint64_t instrumentsSpokenFor (const Song& song)
{
    static_assert (kMaxInstruments <= 64); uint64_t named = 0; auto number = [&] (int n) { if (n >= 1 && n <= kMaxInstruments) named |= 1ull << (n - 1); };
    auto rows = [&] (const InstrumentTable& t, int own) { for (const auto& r : t.rows) { if (r.cmd == kCmdTable && r.param != own) number (r.param); if (r.cmd2 == kCmdTable && r.param2 != own) number (r.param2); } };
    for (const auto& b : song.blocks) for (const auto& row : b.rows) for (const auto& c : row) { number (c.instr); if (c.cmd == kCmdTable) number (c.param); if (c.cmd2 == kCmdTable) number (c.param2); }
    for (const auto& bt : song.tableBank) rows (bt.table, 0);
    for (int i = 0; i < kMaxInstruments; ++i) { rows (song.instruments[(size_t) i].table, i + 1); if (const int g = grainSource (song.instruments[(size_t) i]); g != i) number (g + 1); }
    eachTarget (const_cast<Song&> (song), [&] (int& target, int owner) { if (const int i = targetInstrument (target); i != owner) number (i + 1); });
    eachModulator (song, [&] (const Modulator& m) { if (m.on()) number (m.x.notesInstr + 1); });
    return named;
}
bool instrumentMovedFromOutside (const Song& song, int index)
{
    bool moved = false; eachTarget (const_cast<Song&> (song), [&] (int& target, int owner) { moved = moved || (owner != index && targetInstrument (target) == index); }); return moved;
}
bool trackListenedTo (const Song& song, int t)
{
    bool heard = false; for (const auto& in : song.instruments) heard = heard || (in.layered() && in.layerFrom == t);
    eachModulator (song, [&] (const Modulator& m)
    {
        if (! m.on()) return; const auto& ps = modParams (m.source);
        for (int i = 0; i < (int) ps.size() && i < kModParams; ++i)
            heard = heard || (ps[(size_t) i].name == "TRACK" && (int) std::lround (m.p[i] * (kMixTracks - 1)) == t) || (ps[(size_t) i].name == "NOTES FROM" && (int) std::lround (m.p[i] * kMixTracks) == t + 1);
    });
    return heard;
}
bool trackSpokenFor (const Song& song, int t)
{
    if (t < 0 || t >= kMaxTracks) return true;
    for (const auto& b : song.blocks) for (const auto& row : b.rows) if (! row[(size_t) t].isEmpty()) return true;
    return trackSetUp (song, t);
}
bool trackSetUp (const Song& song, int t)
{
    if (t < 0 || t >= kMaxTracks) return true;
    if (! song.trackNames[(size_t) t].empty() || song.trackPan[t] >= 0 || trackListenedTo (song, t)) return true;
    const auto& m = song.mixer; const ChannelStrip none {}; const auto& c = m.ch[t];
    if (c.volumeDb != 0.0f || ! (c.eq == none.eq) || m.trackDest[t] != 0 || ((m.duck.from | m.duck.to) >> t & 1u) != 0 || (m.chanBank[t].get() != nullptr && m.chanBank[t].get()->any())) return true;
    for (const auto& f : c.inserts) if (f.type != FxType::None) return true;
    for (int s = 0; s < kSends; ++s) if (c.send[s] != 0.0f || c.sendPre[s]) return true;
    for (const auto& k : m.trackAuto[t]) if (k.target >= 0) return true;
    for (const auto& in : song.instruments) { if ((in.layered() && in.layerTrack == t) || in.pluginOutput == t) return true; for (const auto& ph : in.phrases) if (ph.track == t) return true; }
    for (const auto& cv : song.cvSources) if (cv.track == t) return true;
    bool aimed = false; eachTarget (const_cast<Song&> (song), [&] (int& target, int) { aimed = aimed || trackOfTarget (target) == t; }); return aimed;
}

InstrumentPurgePlan planInstrumentPurge (const Song& songIn)
{
    auto& song = const_cast<Song&> (songIn);   // (eachTarget only reads here)
    std::vector<bool> used ((size_t) kMaxInstruments, false);
    auto mark = [&] (int number) { if (number >= 1 && number <= kMaxInstruments) used[(size_t) number - 1] = true; };
    for (const auto& b : songIn.blocks)
        for (const auto& row : b.rows)
            for (const auto& c : row)
            {
                mark (c.instr);
                if (c.cmd == kCmdTable) mark (c.param);
                if (c.cmd2 == kCmdTable) mark (c.param2);
            }
    // (Test Build 4) a TABLE BANK table's rows: the bank is the song's, so what they name is used
    for (const auto& bt : songIn.tableBank)
        for (const auto& r : bt.table.rows) { if (r.cmd == kCmdTable) mark (r.param); if (r.cmd2 == kCmdTable) mark (r.param2); }
    for (int i = 0; i < kMaxInstruments; ++i)
        if (songIn.instruments[(size_t) i].layerFrom >= 0 && instrumentHoldsSomething (songIn.instruments[(size_t) i])) used[(size_t) i] = true;
    eachTarget (song, [&] (int& target, int owner) { const int i = targetInstrument (target); if (i >= 0 && i != owner) used[(size_t) i] = true; });
    // what a USED instrument itself names is used too - the instrument whose TABLE its own table calls, the one whose
    // sample its GRANULAR plays - and so on down the chain. (What an unused instrument names doesn't count: it is going.)
    for (bool more = true; more;)
    {
        more = false;
        for (int i = 0; i < kMaxInstruments; ++i)
        {
            if (! used[(size_t) i]) continue;
            const auto& in = songIn.instruments[(size_t) i];
            auto chain = [&] (int number) { if (number >= 1 && number <= kMaxInstruments && ! used[(size_t) number - 1]) { used[(size_t) number - 1] = true; more = true; } };
            for (const auto& r : in.table.rows) { if (r.cmd == kCmdTable) chain (r.param); if (r.cmd2 == kCmdTable) chain (r.param2); }
            const int g = grainSource (in);
            if (g >= 0) chain (g + 1);
        }
    }

    InstrumentPurgePlan p;
    p.newIndex.assign ((size_t) kMaxInstruments, -1);
    for (int i = 0; i < kMaxInstruments; ++i)
    {
        if (used[(size_t) i]) { p.newIndex[(size_t) i] = p.kept; if (p.kept != i) ++p.renumbered; ++p.kept; }
        else if (instrumentHoldsSomething (songIn.instruments[(size_t) i])) p.unused.push_back (i);
    }
    return p;
}

int adoptInstrument (Song& song, int index, int from, bool keepShared)
{
    if (index < 0 || index >= kMaxInstruments) return 0;
    auto& in = song.instruments[(size_t) index];
    const bool copy = from >= 0 && from != index; const bool strips = index < kMixInstruments;
    if (strips) for (int k = 0; k < kInstInserts; ++k) { auto& f = song.mixer.inst[index][k]; f.fxId = 0; }
    fxid::ensure (song);   // (every other effect has its own first)
    if (strips) for (int k = 0; k < kInstInserts; ++k) if (auto& f = song.mixer.inst[index][k]; f.type != FxType::None) f.fxId = fxid::fresh (song, instrumentSlot (index, k));
    int left = 0;
    auto itself = [&] (int target) { const int i = targetInstrument (target); return i >= 0 && (from < 0 || i == from || i == index); };
    const std::vector<int> to ((size_t) std::max (kMaxInstruments, kMixInstruments), index);
    auto route = [&] (ModRoute& r)
    {
        if (! r.valid()) return;
        if (itself (r.target))
        {
            r.target = movedTarget (r.target, to);
            if (r.target >= 0 && r.target < kTotalSlots) r.fxId = song.mixer.slot (r.target).fxId;
        }
        else if (copy && ! keepShared && ! (r.target >= kModModBase && r.target < kModModBase + kBankSources)) { r = ModRoute {}; ++left; }   // (a link inside the bank names a source of that bank)
    };
    // (ChatGPT, 28 Dec 2026) TRIGGER: INSTRUMENT set to itself. A file doesn't say which number it was saved from; what it moves of itself does (all of it names that number). One that
    // moves nothing of itself is taken as its own trigger too: another song's number would mean whatever instrument happens to be there
    int was = from;
    if (from < 0)
    {
        auto look = [&] (int target) { if (const int i = target >= 0 ? targetInstrument (target) : -1; was < 0 && i >= 0) was = i; };
        if (auto* b = in.bank.get()) for (auto& m : b->src) for (auto& r : m.route) if (r.valid()) look (r.target);
        if (strips) for (auto& m : song.mixer.instMacro[index]) for (auto& r : m.route) if (r.valid()) look (r.target);
        for (auto& k : in.knobs) look (k.target);
    }
    if (auto* b = in.bank.get()) for (auto& m : b->src) { for (auto& r : m.route) route (r); if (m.x.notesInstr >= 0 && (m.x.notesInstr == was || was < 0)) m.x.notesInstr = index; }
    if (strips) for (auto& m : song.mixer.instMacro[index]) for (auto& r : m.route) route (r);
    for (auto& k : in.knobs) if (k.target >= 0 && itself (k.target)) { k.target = movedTarget (k.target, to); if (k.target < kTotalSlots) k.fxId = song.mixer.slot (k.target).fxId; }
    if (copy)
    {
        if (grainSource (in) == from) { auto v = readBuiltinState (in); v[(size_t) grain::SampleSlot] = (float) (index + 1); writeBuiltinState (in, v); }
        if (! keepShared) in.layerFrom = in.layerTrack = -1;
    }
    return left;
}

bool applyInstrumentPurge (Song& song, const InstrumentPurgePlan& plan)
{
    if ((int) plan.newIndex.size() != kMaxInstruments) return false;
    // the plan must be the one this song gives now (a reference made since would be lost otherwise)
    const auto now = planInstrumentPurge (song);
    if (now.newIndex != plan.newIndex || now.unused != plan.unused) return false;
    if (plan.unused.empty() && plan.renumbered == 0) return false;
    const auto& to = plan.newIndex;
    auto moved = [&] (uint8_t number) -> uint8_t { return number >= 1 && number <= kMaxInstruments && to[(size_t) number - 1] >= 0 ? (uint8_t) (to[(size_t) number - 1] + 1) : number; };
    // 1, 2: cells and $xx
    for (auto& b : song.blocks)
        for (auto& row : b.rows)
            for (auto& c : row)
            {
                c.instr = moved (c.instr);
                if (c.cmd == kCmdTable) c.param = moved (c.param);
                if (c.cmd2 == kCmdTable) c.param2 = moved (c.param2);
            }
    for (auto& bt : song.tableBank)   // (Test Build 4: the TABLE BANK's rows too)
        for (auto& r : bt.table.rows) { if (r.cmd == kCmdTable) r.param = moved (r.param); if (r.cmd2 == kCmdTable) r.param2 = moved (r.param2); }
    // 5: GRANULAR's SAMPLE (before the instruments move: found by their old places)
    for (int i = 0; i < kMaxInstruments; ++i)
    {
        auto& in = song.instruments[(size_t) i];
        const int g = grainSource (in);
        const int dest = g < 0 ? -1 : (g == i ? to[(size_t) i] : to[(size_t) g]);
        if (g >= 0 && dest >= 0 && dest != g) { auto v = readBuiltinState (in); v[(size_t) grain::SampleSlot] = (float) (dest + 1); writeBuiltinState (in, v); }
        for (auto& r : in.table.rows) { if (r.cmd == kCmdTable) r.param = moved (r.param); if (r.cmd2 == kCmdTable) r.param2 = moved (r.param2); }
    }
    // 3: targets
    eachTarget (song, [&] (int& target, int) { target = movedTarget (target, to); });
    // (item 32) the modulators an instrument's notes trigger (AUTO): its new number; an instrument gone - back to NOTES FROM
    for (auto& md : song.mixer.mods.mod)
        if (md.x.notesInstr >= 0) md.x.notesInstr = md.x.notesInstr < kMaxInstruments ? to[(size_t) md.x.notesInstr] : -1;
    auto moveBankTriggers = [&] (ModBank& b)   // (Modulation V4: the banks' sources triggered by an instrument, the same)
    {
        for (auto& md : b.src)
            if (md.x.notesInstr >= 0) md.x.notesInstr = md.x.notesInstr < kMaxInstruments ? to[(size_t) md.x.notesInstr] : -1;
    };
    song.mixer.eachMixerBank (moveBankTriggers);
    for (auto& in : song.instruments) if (auto* b = in.bank.get()) moveBankTriggers (*b);   // (PW.6: TRIGGER: INSTRUMENT)
    // 4: the instruments, their inserts and MACROs, to their new places; the places left are empty
    std::array<Instrument, kMaxInstruments> ins;
    std::vector<std::array<FxSlot, kInstInserts>> fx ((size_t) kMixInstruments);
    std::vector<std::array<InstMacro, kInstMacros>> mac ((size_t) kMixInstruments);
    for (int i = 0; i < kMaxInstruments; ++i)
    {
        const int n = to[(size_t) i];
        if (n < 0) continue;
        ins[(size_t) n] = std::move (song.instruments[(size_t) i]);
        if (i < kMixInstruments && n < kMixInstruments)
        {
            for (int k = 0; k < kInstInserts; ++k) fx[(size_t) n][(size_t) k] = song.mixer.inst[i][k];
            for (int k = 0; k < kInstMacros; ++k) mac[(size_t) n][(size_t) k] = song.mixer.instMacro[i][k];
        }
    }
    song.instruments = std::move (ins);
    for (int i = 0; i < kMixInstruments; ++i)
    {
        for (int k = 0; k < kInstInserts; ++k) song.mixer.inst[i][k] = fx[(size_t) i][(size_t) k];
        for (int k = 0; k < kInstMacros; ++k) song.mixer.instMacro[i][k] = mac[(size_t) i][(size_t) k];
    }
    return true;
}

std::vector<std::string> checkInstrumentReferences (const Song& songIn)
{
    std::vector<std::string> bad;
    auto& song = const_cast<Song&> (songIn);
    for (size_t b = 0; b < songIn.blocks.size() && bad.size() < 20; ++b)
        for (const auto& row : songIn.blocks[b].rows)
            for (const auto& c : row)
            {
                if (c.instr > kMaxInstruments) bad.push_back ("block " + std::to_string (b) + " has instrument number " + std::to_string ((int) c.instr));
                if ((c.cmd == kCmdTable && c.param > kMaxInstruments) || (c.cmd2 == kCmdTable && c.param2 > kMaxInstruments)) bad.push_back ("block " + std::to_string (b) + " has a $ command past instrument 3F");
            }
    eachTarget (song, [&] (int& target, int owner)
    {
        if (target < 0) return;
        const bool known = target < kTotalSlots || targetInstrument (target) >= 0 || (target >= kModStripBase && target < kModStripBase + kMixTracks) || isGroupStripTarget (target) || (target >= kModMacroBase && target < kModMacroBase + kMods) || isModModTarget (target)
                         || isReturnStripTarget (target) || target == kModMasterStrip || isEqTarget (target);   // (Modulation V4)
        if (! known) bad.push_back ("a target of " + std::to_string (target) + " is none the song has");
        // an instrument's own knobs and MACROs are about itself
        if (owner >= 0 && targetInstrument (target) >= 0 && targetInstrument (target) != owner) bad.push_back ("instrument " + std::to_string (owner + 1) + " has a knob or MACRO aimed at instrument " + std::to_string (targetInstrument (target) + 1));
    });
    for (int i = 0; i < kMaxInstruments; ++i)
    {
        const int g = grainSource (songIn.instruments[(size_t) i]);
        if (g >= 0 && g != i && ! songIn.instruments[(size_t) g].hasData()) bad.push_back ("instrument " + std::to_string (i + 1) + " (GRANULAR) plays the sample of instrument " + std::to_string (g + 1) + ", which has none");
    }
    return bad;
}

double blockBars (int lines) { return (double) std::max (0, lines) / 16.0; }

std::string blockBarsText (int lines)
{
    const double bars = blockBars (lines);
    char buf[32];
    std::snprintf (buf, sizeof buf, "%.4f", bars);
    std::string s (buf);
    while (! s.empty() && s.back() == '0') s.pop_back();
    if (! s.empty() && s.back() == '.') s.pop_back();
    return s + (lines == 16 ? " BAR" : " BARS");
}
} // namespace prv

namespace prv
{
namespace
{
    // the cells where a v0.11 / v0.13 song played a chord: 0xy (not 000) on a note line of an
    // instrument with CHORD on (following the instrument down each track, along the song)
    struct ChordHit { int block, line, track, column; uint8_t param; };
    std::vector<ChordHit> oldChordCells (const Song& song)
    {
        std::vector<ChordHit> hits;
        std::vector<bool> done (song.blocks.size(), false);
        int carried[kMaxTracks];
        for (int& c : carried) c = -1;
        auto visit = [&] (int bi)
        {
            const auto& b = song.blocks[(size_t) bi];
            for (int t = 0; t < kMaxTracks; ++t)
            {
                int ins = carried[t];
                for (int l = 0; l < b.lines; ++l)
                {
                    const auto& c = b.at (l, t);
                    if (c.instr > 0) ins = c.instr - 1;
                    const bool note = c.note > 0 && c.note <= kNoteMax;
                    if (! done[(size_t) bi] && note && ins >= 0 && ins < kMaxInstruments && song.instruments[(size_t) ins].chord)
                    {
                        if (c.cmd == 0 && c.param != 0) hits.push_back ({ bi, l, t, 1, c.param });
                        else if (c.cmd2 == 0 && c.param2 != 0) hits.push_back ({ bi, l, t, 2, c.param2 });
                    }
                }
                carried[t] = ins;
            }
            done[(size_t) bi] = true;
        };
        for (int sq : song.sequence) if (sq >= 0 && sq < (int) song.blocks.size()) visit (sq);
        for (int bi = 0; bi < (int) song.blocks.size(); ++bi) if (! done[(size_t) bi]) { for (int& c : carried) c = -1; visit (bi); }
        return hits;
    }
}

int convertLegacyChords (Song& song)
{
    const auto hits = oldChordCells (song);
    // a slot for each different 0xy (one already holding the same notes is used again)
    ChordTable table = song.chords;
    int slotFor[256];
    for (int& sl : slotFor) sl = -1;
    int added = 0;
    for (const auto& h : hits)
    {
        if (slotFor[h.param] >= 0) continue;
        ChordDef d;
        std::vector<int> notes { 0 };
        for (int iv : { h.param >> 4, h.param & 15 }) if (iv > 0 && std::find (notes.begin(), notes.end(), iv) == notes.end()) notes.push_back (iv);
        std::sort (notes.begin(), notes.end());
        d.count = (int) notes.size();
        for (int i = 0; i < d.count; ++i) d.notes[(size_t) i] = (int8_t) notes[(size_t) i];
        d.name = "OLD " + std::string (1, "0123456789ABCDEF"[h.param >> 4]) + std::string (1, "0123456789ABCDEF"[h.param & 15]);
        int slot = -1;
        for (int i = 1; i < kChordSlots && slot < 0; ++i) if (table[(size_t) i].sameNotes (d)) slot = i;
        for (int i = 1; i < kChordSlots && slot < 0; ++i) if (table[(size_t) i].empty()) { slot = i; table[(size_t) i] = d; ++added; }
        if (slot < 0) return -1;
        slotFor[h.param] = slot;
    }
    for (const auto& h : hits)
    {
        auto& c = song.blocks[(size_t) h.block].at (h.line, h.track);
        if (h.column == 1) { c.cmd = kCmdChord; c.param = (uint8_t) slotFor[h.param]; }
        else               { c.cmd2 = kCmdChord; c.param2 = (uint8_t) slotFor[h.param]; }
    }
    song.chords = table;
    song.chordsLegacy = false;
    for (auto& in : song.instruments) in.chord = false;
    return added;
}

int convertChordFlags (Song& song)
{
    const auto hits = oldChordCells (song);
    for (const auto& h : hits)
    {
        auto& c = song.blocks[(size_t) h.block].at (h.line, h.track);
        if (h.column == 1) c.cmd = kCmdChord; else c.cmd2 = kCmdChord;
    }
    for (auto& in : song.instruments) in.chord = false;
    return (int) hits.size();
}
// ---- (Beta 3.1 Test Build 4, PF-027) the TABLE BANK
int firstFreeBankSlot (const Song& song)
{
    for (int i = 0; i < kBankSlots; ++i) if (! song.tableBank[(size_t) i].present()) return i;
    return -1;
}

int bankUses (const Song& song, int slot)
{
    if (slot < 0 || slot >= kBankSlots) return 0;
    const auto p = (uint8_t) (slot + 1);
    int n = 0;
    for (const auto& b : song.blocks)
        for (const auto& row : b.rows)
            for (const auto& c : row) { if (c.cmd == kCmdBank && c.param == p) ++n; if (c.cmd2 == kCmdBank && c.param2 == p) ++n; }
    return n;
}

std::vector<int> emptyBankReferences (const Song& song)
{
    std::vector<bool> named ((size_t) kBankSlots, false);
    for (const auto& b : song.blocks)
        for (const auto& row : b.rows)
            for (const auto& c : row)
            {
                if (c.cmd == kCmdBank && c.param > 0) named[(size_t) c.param - 1] = true;
                if (c.cmd2 == kCmdBank && c.param2 > 0) named[(size_t) c.param2 - 1] = true;
            }
    std::vector<int> out;
    for (int i = 0; i < kBankSlots; ++i) if (named[(size_t) i] && ! song.tableBank[(size_t) i].table.used()) out.push_back (i);
    return out;
}

std::string sampleLoadClears (const Instrument& target)
{
    if (! target.hasData() || target.isPlugin()) return {};   // (a new instrument: nothing of the old one is "cleared")
    std::string gone;
    auto say = [&gone] (const std::string& w) { gone += (gone.empty() ? "" : ", ") + w; };
    if (target.hasRange()) say ("START / END");
    if (target.isLooped()) say ("LOOP");
    if (! target.slices.empty()) say (std::to_string (target.slices.size()) + (target.slices.size() == 1 ? " SLICE" : " SLICES"));
    return gone;
}

void loadSampleInto (Instrument& target, Instrument& in)
{
    if (! target.hasData() || target.isPlugin()) { std::swap (target, in); return; }   // (a new instrument)
    std::swap (target.data, in.data);
    std::swap (target.dataR, in.dataR);
    std::swap (target.name, in.name);
    target.rate = in.rate;
    target.natRate = in.natRate;
    target.playStart = 0; target.playEnd = 0;
    target.loopStart = in.loopStart; target.loopLength = in.loopLength;   // (the new file's own loop, if it has one)
    std::swap (target.slices, in.slices);                                  // (`in` has none: the old ones leave with it)
    std::swap (target.stretchSrc, in.stretchSrc);                          // (the old source and render leave; STRETCH refits)
    target.sourcePath.clear(); target.sourceRel.clear();                   // (item 30: the old sample's origin goes; a loader notes the new one)
}

std::string sourceParamSpace (const Instrument& in)
{
    if (in.isPlugin()) return in.pluginKey.empty() ? std::string ("PLUGIN") : in.pluginKey;
    return in.hasData() ? std::string ("SAMPLE") : std::string();
}

bool planReplaceKeep (const Song& song, int i, const Instrument& made, ReplaceKeep& out, std::string* why)
{
    auto no = [why] (const char* w) { if (why) *why = w; return false; };
    if (i < 0 || i >= kMaxInstruments) return no ("NO SUCH INSTRUMENT");
    const auto& old = song.instruments[(size_t) i];
    if (! old.hasData() && ! old.isPlugin()) return no ("AN EMPTY INSTRUMENT HAS NO SETTINGS TO KEEP - LOAD INTO IT AS USUAL");
    if (made.isMidiOut() || made.isCvOut()) return no ("A MIDI OUT OR CV OUT HAS NO SOUND FOR ITS EQ, EFFECTS AND ENVELOPES TO SHAPE - NOT OFFERED HERE");
    if (! made.hasData() && ! made.isPlugin()) return no ("NOTHING TO PUT IN ITS PLACE");
    out = ReplaceKeep {};
    auto what = [] (const Instrument& in) { return in.isPlugin() ? (in.isMidiOut() ? std::string ("A MIDI OUT") : in.isCvOut() ? std::string ("A CV OUT") : "THE " + in.pluginName) : std::string ("A SAMPLE"); };
    out.from = what (old); out.to = what (made);
    Instrument m = old;   // (every setting)
    // the sound source: the new one's
    m.name = made.name;
    m.sourcePath = made.sourcePath; m.sourceRel = made.sourceRel;
    m.data = made.data; m.dataR = made.dataR;
    m.rate = made.rate; m.natRate = made.natRate;
    m.playStart = made.playStart; m.playEnd = made.playEnd;
    m.loopStart = made.loopStart; m.loopLength = made.loopLength;
    m.slices = made.slices;
    m.stretchSrc = made.stretchSrc;   // (none: STRETCH fits the new sample again)
    m.plugin = made.plugin; m.pluginKey = made.pluginKey; m.pluginName = made.pluginName; m.pluginState = made.pluginState;
    m.dials = made.dials;   // (PW.6: the five dials are the plug-in's)
    m.midiOut = made.midiOut; m.midiDevice = made.midiDevice; m.midiChannel = made.midiChannel; m.midiDelayMs = made.midiDelayMs;
    // (PW.4 C06) the knobs' MIDI CCs (what a MIDI OUT sends for them) stay with the instrument, as item 17 keeps them when a sample is loaded
    // over a sample: only a MIDI OUT source brings its own (MIDI OUT isn't offered here, so in practice they are always kept)
    if (made.isMidiOut()) for (int k = 0; k < kInstrumentKnobs; ++k) m.midiCC[k] = made.midiCC[k];
    m.midiGear = made.midiGear; m.midiClock = made.midiClock;
    m.cvOut = made.cvOut; m.cvPitchOut = made.cvPitchOut; m.cvGateOut = made.cvGateOut; m.cvVelOut = made.cvVelOut; m.cvModOut = made.cvModOut;
    m.cvFullScale = made.cvFullScale; m.cvGateVolts = made.cvGateVolts; m.cvOctave = made.cvOctave;
    m.cvMapNotes = made.cvMapNotes; m.cvMapVolts = made.cvMapVolts; m.cvMapName = made.cvMapName;
    if (made.isPlugin()) m.bendRange = made.bendRange;   // (a synth's own bend range; a sample keeps the instrument's)
    // what was learned on the old source's own parameters
    out.sameParams = sourceParamSpace (old) == sourceParamSpace (made);
    std::string cleared;
    auto say = [&cleared] (const std::string& w) { cleared += (cleared.empty() ? "" : ", ") + w; };
    if (! old.isPlugin() && made.isPlugin() == false)
    {
        // (a sample for a sample: item 17's message)
        const std::string g = sampleLoadClears (old);
        if (! g.empty()) say ("THE OLD SAMPLE'S " + g);
    }
    else if (! old.isPlugin()) say ("THE SAMPLE'S DATA, LOOP, START / END AND SLICES");
    else say (old.pluginName + "'S OWN SETTINGS");
    if (! out.sameParams)
    {
        const int me = kAutoInstrumentBase + i;
        for (int k = 0; k < kInstrumentKnobs; ++k)
            if (m.knobs[k].valid() && m.knobs[k].target == me && m.knobs[k].param != kAutoOnOff) { m.knobs[k] = AutoTarget {}; ++out.knobsCleared; }
        for (int b = 0; b < (int) song.blocks.size(); ++b)
            for (int l = 0; l < (int) song.blocks[(size_t) b].lanes.size(); ++l)
            {
                const auto& ln = song.blocks[(size_t) b].lanes[(size_t) l];
                if (ln.target == me && ln.param != kAutoOnOff && ! ln.bypass) out.lanes.push_back ({ b, l });
            }
        for (int t = 0; t < kMixTracks; ++t)
            for (int k = 0; k < kTrackKnobs; ++k)
                if (const auto& a = song.mixer.trackAuto[t][k]; a.target == me && a.param != kAutoOnOff) out.trackKnobs.push_back ({ t, k });
        out.spare.resize (out.trackKnobs.size());
        // (Modulation V4) the banks' routes on them: its own bank's go with the knobs; the mixer bank's are cleared as the song changes
        if (auto* b = m.bank.get())
            for (auto& md : b->src)
                for (auto& r : md.route)
                    if (r.valid() && r.target == me) { r = ModRoute {}; ++out.bankRoutesCleared; }
        for (int n = 0; n <= kChanBanks; ++n)
            if (const auto* mb = n == 0 ? song.mixer.bank.get() : song.mixer.chanBank[n - 1].get())
                for (int sIdx = 0; sIdx < kBankSources; ++sIdx)
                    for (int k = 0; k < kModRoutes; ++k)
                        if (const auto& r = mb->src[sIdx].route[k]; r.valid() && r.target == me) out.mixerBankRoutes.push_back ({ n, sIdx, k });
        out.spareRoutes.resize (out.mixerBankRoutes.size());
        if (const int nb = out.bankRoutesCleared + (int) out.mixerBankRoutes.size(); nb > 0)
            say (std::to_string (nb) + " MODULATION " + (nb == 1 ? "ROUTE" : "ROUTES") + " ON ITS CONTROLS (ITS BANK, THE MIXER BANK)");
        if (out.knobsCleared > 0) say (std::to_string (out.knobsCleared) + (out.knobsCleared == 1 ? " KNOB" : " KNOBS") + " LEARNED ON IT (L / Q / H / W)");
        if (! out.trackKnobs.empty()) say (std::to_string (out.trackKnobs.size()) + " TRACK " + (out.trackKnobs.size() == 1 ? "KNOB" : "KNOBS") + " (V / J) ON ITS CONTROLS");
        if (! out.lanes.empty()) say (std::to_string (out.lanes.size()) + " AUTOMATION " + (out.lanes.size() == 1 ? "LANE" : "LANES") + " ON ITS CONTROLS (BYPASSED - KEPT, NOT PLAYED)");
    }
    out.cleared = cleared;
    out.merged = std::move (m);
    return true;
}

void applyReplaceKeep (Song& song, int i, ReplaceKeep& r)
{
    if (i < 0 || i >= kMaxInstruments) return;
    std::swap (song.instruments[(size_t) i], r.merged);   // (the old instrument leaves in r.merged: freed after the lock)
    for (const auto& [b, l] : r.lanes)
        if (b >= 0 && b < (int) song.blocks.size() && l >= 0 && l < (int) song.blocks[(size_t) b].lanes.size()) song.blocks[(size_t) b].lanes[(size_t) l].bypass = true;
    for (size_t n = 0; n < r.trackKnobs.size() && n < r.spare.size(); ++n)
        std::swap (song.mixer.trackAuto[r.trackKnobs[n].first][r.trackKnobs[n].second], r.spare[n]);
    for (size_t n = 0; n < r.mixerBankRoutes.size() && n < r.spareRoutes.size(); ++n)
        {
            const auto [bk, sIdx, k] = r.mixerBankRoutes[n];
            auto* mb = bk == 0 ? song.mixer.bank.get() : bk > 0 && bk <= kChanBanks ? song.mixer.chanBank[bk - 1].get() : nullptr;
            if (mb != nullptr && sIdx >= 0 && sIdx < kBankSources && k >= 0 && k < kModRoutes) std::swap (mb->src[sIdx].route[k], r.spareRoutes[n]);
        }
}

InstrumentUsage instrumentUsage (const Song& song, int block)
{
    InstrumentUsage u;
    const int nt = std::clamp (song.numTracks, 1, kMaxTracks);
    uint32_t songNotes = 0, blockNotes = 0;
    std::array<uint32_t, kMaxInstruments> one {};
    for (size_t bi = 0; bi < song.blocks.size(); ++bi)
    {
        const auto& b = song.blocks[bi];
        one.fill (0);
        uint32_t notes = 0;
        const int lines = std::clamp (b.lines, 0, (int) b.rows.size());
        for (int l = 0; l < lines; ++l)
            for (int t = 0; t < nt; ++t)
            {
                const auto& c = b.rows[(size_t) l][(size_t) t];
                auto mark = [&] (int number) { if (number >= 1 && number <= kMaxInstruments) one[(size_t) number - 1] |= 1u << t; };
                mark (c.instr);
                if (c.cmd == kCmdTable) mark (c.param);
                if (c.cmd2 == kCmdTable) mark (c.param2);
                if (c.note != 0 && c.note != kNoteOff) notes |= 1u << t;
            }
        for (int i = 0; i < kMaxInstruments; ++i) u.song[(size_t) i] |= one[(size_t) i];
        songNotes |= notes;
        if ((int) bi == block) { u.block = one; blockNotes = notes; }
    }
    for (int i = 0; i < kMaxInstruments; ++i)
    {
        const auto& in = song.instruments[(size_t) i];
        if (! in.layered() || in.layerTrack >= nt || in.layerFrom >= nt) continue;
        if ((songNotes >> in.layerFrom) & 1u) u.song[(size_t) i] |= 1u << in.layerTrack;
        if ((blockNotes >> in.layerFrom) & 1u) u.block[(size_t) i] |= 1u << in.layerTrack;
    }
    return u;
}

SongTimeline songTimeline (const Song& song, int onlyBlock)
{
    SongTimeline tl;
    const bool blockOnly = onlyBlock >= 0;
    const int seqLen = blockOnly ? 1 : (int) song.sequence.size();
    if (seqLen == 0 || song.blocks.empty()) return tl;
    auto blockAt = [&] (int pos) { return song.safeBlock (blockOnly ? onlyBlock : song.sequence[(size_t) pos]); };
    tl.lineStart.resize ((size_t) seqLen);
    for (int p = 0; p < seqLen; ++p) tl.lineStart[(size_t) p].assign ((size_t) song.blocks[(size_t) blockAt (p)].lines, -1.0);
    const int nt = std::clamp (song.numTracks, 1, kMaxTracks);
    double t = 0.0;
    int tempo = std::max (1, song.tempo), speed = std::max (1, song.speed);
    int seqPos = 0, line = 0;
    int loopRow[kMaxTracks] = {}, loopCount[kMaxTracks] = {};
    for (long rows = 0; ; ++rows)
    {
        if (rows > 2000000) { tl.end = SongTimeline::End::TooLong; break; }   // (a guard: no real song plays two million lines)
        const auto& blk = song.blocks[(size_t) blockAt (seqPos)];
        const int lines = std::max (1, blk.lines);
        line = std::clamp (line, 0, lines - 1);
        auto& ls = tl.lineStart[(size_t) seqPos];
        if (line < (int) ls.size() && ls[(size_t) line] < 0) ls[(size_t) line] = t;
        int jumpPos = -1, breakLine = -1, loopJump = -1, rowDelay = 0;
        bool stop = false;
        for (int ch = 0; ch < nt; ++ch)
        {
            const auto& cell = blk.at (line, ch);
            if (cell.muted()) continue;   // (item 24: a muted note's commands don't play - the Player skips the cell too)
            for (int k = 0; k < 2; ++k)
            {
                const int cmd = k == 0 ? cell.cmd : cell.cmd2, param = k == 0 ? cell.param : cell.param2;
                const int x = param >> 4, y = param & 15;
                switch (cmd)
                {
                    case 0xB: jumpPos = param; break;
                    case 0xD: breakLine = x * 10 + y; break;
                    case 0xE:
                        if (x == 0x6)
                        {
                            if (y == 0) loopRow[ch] = line;
                            else if (loopCount[ch] == 0) { loopCount[ch] = y; loopJump = loopRow[ch]; }
                            else if (--loopCount[ch] > 0) loopJump = loopRow[ch];
                        }
                        else if (x == 0xE) rowDelay = y;
                        break;
                    case 0xF:
                        if (param == 0) stop = true;
                        else if (param < 0x20) speed = param; else tempo = param;
                        break;
                    default: break;
                }
            }
        }
        if (stop) { tl.end = SongTimeline::End::Stopped; break; }   // (F00: the Player stops at once, at the start of this line)
        t += (double) speed * (1 + rowDelay) * 2.5 / (double) std::max (1, tempo);
        // the next line, as Player::advanceLine
        if (loopJump >= 0) { line = std::clamp (loopJump, 0, lines - 1); continue; }
        if (jumpPos >= 0 || breakLine >= 0)
        {
            const int prev = seqPos;
            int next = blockOnly ? 0 : (jumpPos >= 0 ? jumpPos : seqPos + 1);
            if (next >= seqLen || next < 0) next = 0;
            line = breakLine >= 0 ? std::clamp (breakLine, 0, song.blocks[(size_t) blockAt (next)].lines - 1) : 0;
            if (blockOnly || next <= prev)
            {
                tl.end = next == 0 && line == 0 ? SongTimeline::End::Wrapped : SongTimeline::End::JumpedBack;
                if (tl.end == SongTimeline::End::JumpedBack) tl.jumpBackTo = next;
                break;
            }
            seqPos = next;
            continue;
        }
        if (++line >= lines)
        {
            line = 0;
            if (++seqPos >= seqLen) { tl.end = SongTimeline::End::Finished; break; }
        }
    }
    tl.total = t;
    return tl;
}
} // namespace prv

namespace prv
{
// ---- (Production Workflow item 9) TRACK ORDER
bool isTrackPerm (const TrackPerm& perm)
{
    bool seen[kMaxTracks] {};
    for (int t = 0; t < kMaxTracks; ++t)
    {
        if (perm[(size_t) t] < 0 || perm[(size_t) t] >= kMaxTracks || seen[perm[(size_t) t]]) return false;
        seen[perm[(size_t) t]] = true;
    }
    return true;
}

TrackPerm inverseTrackPerm (const TrackPerm& perm)
{
    TrackPerm inv {};
    for (int t = 0; t < kMaxTracks; ++t) inv[(size_t) perm[(size_t) t]] = t;
    return inv;
}

TrackPerm trackMovePerm (int from, int to, int numTracks)
{
    TrackPerm perm {};
    for (int t = 0; t < kMaxTracks; ++t) perm[(size_t) t] = t;
    const int nt = std::clamp (numTracks, 1, kMaxTracks);
    if (from < 0 || from >= nt || to < 0 || to >= nt || from == to) return perm;
    perm[(size_t) from] = to;
    if (from < to) for (int t = from + 1; t <= to; ++t) perm[(size_t) t] = t - 1;
    else           for (int t = to; t < from; ++t) perm[(size_t) t] = t + 1;
    return perm;
}

int remapTrackTarget (int target, const TrackPerm& perm)
{
    if (target >= 0 && target < kTotalSlots)
    {
        const auto p = slotPlace (target);
        if (p.owner == SlotOwner::Track && p.index >= 0 && p.index < kMaxTracks) return trackSlot (perm[(size_t) p.index], p.k);
        return target;
    }
    if (target >= kModStripBase && target < kModStripBase + kMixTracks) return kModStripBase + perm[(size_t) (target - kModStripBase)];
    if (isEqTarget (target) && target - kModEqBase < kMixTracks) return kModEqBase + perm[(size_t) (target - kModEqBase)];   // (MOD-V4: its EQ)
    return target;
}

namespace
{
// the track a target is aimed at (a slot of its, its strip), or -1
int trackOfTarget (int target)
{
    if (target >= 0 && target < kTotalSlots) { const auto p = slotPlace (target); return p.owner == SlotOwner::Track ? p.index : -1; }
    if (target >= kModStripBase && target < kModStripBase + kMixTracks) return target - kModStripBase;
    if (isEqTarget (target) && target - kModEqBase < kMixTracks) return target - kModEqBase;   // (MOD-V4: its EQ's points)
    return -1;
}
// a label that names the track by its number ("TRACK 1 TAPE ECHO: FEEDBACK", "TRACK 1: VOLUME"): the new number
void relabel (std::string& name, int from, int to)
{
    if (from == to) return;
    const std::string old = "TRACK " + std::to_string (from + 1);
    if (name.compare (0, old.size(), old) != 0) return;
    if (name.size() > old.size() && name[old.size()] != ' ' && name[old.size()] != ':') return;   // ("TRACK 1" is not "TRACK 12")
    name = "TRACK " + std::to_string (to + 1) + name.substr (old.size());
}
template <typename T> void retarget (T& x, const TrackPerm& perm)
{
    if (! x.valid()) return;
    const int t = trackOfTarget (x.target);
    if (t < 0) return;
    x.target = remapTrackTarget (x.target, perm);
    relabel (x.name, t, perm[(size_t) t]);
}
// new[perm[t]] = old[t], by following each cycle with swaps (C arrays, std::arrays; nothing copied)
template <typename A> void permuteInPlace (A& arr, const TrackPerm& perm)
{
    bool done[kMaxTracks] {};
    for (int s = 0; s < kMaxTracks; ++s)
    {
        if (done[s]) continue;
        done[s] = true;
        for (int j = perm[(size_t) s]; j != s; j = perm[(size_t) j]) { using std::swap; swap (arr[s], arr[j]); done[j] = true; }
    }
}
} // namespace

bool applyTrackOrder (Song& song, const TrackPerm& perm)
{
    if (! isTrackPerm (perm)) return false;
    bool any = false;
    const int nt = std::clamp (song.numTracks, 1, kMaxTracks);
    for (int t = 0; t < kMaxTracks; ++t)
    {
        if (perm[(size_t) t] == t) continue;
        any = true;
        if (t >= nt || perm[(size_t) t] >= nt) return false;   // (only the song's own tracks move)
    }
    if (! any) return false;
    auto moveArray = [&] (auto& arr) { permuteInPlace (arr, perm); };
    // 1. the blocks' columns, the phrases' tracks
    for (auto& b : song.blocks) for (auto& row : b.rows) moveArray (row);
    for (auto& in : song.instruments)
        for (auto& ph : in.phrases)
            if (ph.track >= 0 && ph.track < kMaxTracks) ph.track = perm[(size_t) ph.track];
    // 2. names, pans, the Paula channel (each track keeps the channel it played on - its automatic side, its 8CH GRIT partner; none
    //    stored where it is the place's own)
    {
        int chan[kMaxTracks];
        for (int t = 0; t < kMaxTracks; ++t) chan[t] = song.channelOf (t);
        moveArray (song.trackNames);
        moveArray (song.trackPan);
        for (int t = 0; t < kMaxTracks; ++t)
        {
            const int to = perm[(size_t) t];
            song.trackChannel[to] = (int8_t) (chan[t] == Song::placeChannel (to) ? -1 : chan[t]);
        }
    }
    // 3. the mixer channels, destinations, AUTO knobs
    auto& m = song.mixer;
    moveArray (m.ch);
    moveArray (m.trackDest);
    moveArray (m.trackAuto);
    {
        // (PW.6) each track's modulation bank goes with it (the groups', the returns' and the master's stay)
        static_assert (kMaxTracks <= kMixTracks);
        BankRef was[kMaxTracks];
        for (int t = 0; t < kMaxTracks; ++t) was[t] = std::move (m.chanBank[t]);
        for (int t = 0; t < kMaxTracks; ++t) m.chanBank[perm[(size_t) t]] = std::move (was[t]);
    }
    // 4. every target aimed at a track, and its label
    for (auto& tr : m.trackAuto) for (auto& a : tr) retarget (a, perm);
    for (auto& b : song.blocks) for (auto& l : b.lanes) retarget (l, perm);
    for (auto& md : m.mods.mod) for (auto& r : md.route) retarget (r, perm);
    for (auto& im : m.instMacro) for (auto& k : im) for (auto& r : k.route) retarget (r, perm);
    // (Modulation V4) the banks' routes too - the mixer bank's reach the tracks' strips, PAN and EQ
    auto eachBankSource = [&] (auto&& fn)
    {
        m.eachMixerBank ([&] (ModBank& b) { for (auto& md : b.src) fn (md); });
        for (auto& in : song.instruments) if (auto* b = in.bank.get()) for (auto& md : b->src) fn (md);
    };
    eachBankSource ([&] (Modulator& md) { for (auto& r : md.route) retarget (r, perm); });
    // 5. the track settings of modulators (the pool's and the banks'), the duck, the instruments, the CV sources
    auto moveModTracks = [&] (Modulator& md)
    {
        if (! md.on()) return;
        const auto& ps = modParams (md.source);
        for (int i = 0; i < (int) ps.size() && i < kModParams; ++i)
        {
            if (ps[(size_t) i].name == "TRACK")
            {
                const int c = std::clamp ((int) std::lround (md.p[i] * (kMixTracks - 1)), 0, kMixTracks - 1);
                if (perm[(size_t) c] != c) md.p[i] = (float) perm[(size_t) c] / (float) (kMixTracks - 1);
            }
            else if (ps[(size_t) i].name == "NOTES FROM")
            {
                const int c = std::clamp ((int) std::lround (md.p[i] * kMixTracks), 0, kMixTracks);   // (0: any track, c: track c - 1)
                if (c > 0 && perm[(size_t) (c - 1)] != c - 1) md.p[i] = (float) (perm[(size_t) (c - 1)] + 1) / (float) kMixTracks;
            }
        }
    };
    for (auto& md : m.mods.mod) moveModTracks (md);
    eachBankSource (moveModTracks);
    auto moveMask = [&] (uint32_t mask)
    {
        uint32_t out = 0;
        for (int t = 0; t < kMaxTracks; ++t) if ((mask >> t) & 1u) out |= 1u << perm[(size_t) t];
        return out | (mask & ~((1u << kMaxTracks) - 1u));
    };
    m.duck.from = moveMask (m.duck.from);
    m.duck.to = moveMask (m.duck.to);
    auto moveTrack = [&] (int& t) { if (t >= 0 && t < kMaxTracks) t = perm[(size_t) t]; };
    for (auto& in : song.instruments) { moveTrack (in.pluginOutput); moveTrack (in.layerFrom); moveTrack (in.layerTrack); }
    for (auto& cv : song.cvSources) moveTrack (cv.track);
    return true;
}
} // namespace prv
