// Paula's Revenge - bouncing a highlighted part of the pattern to audio
#include <memory>
#include "Bounce.h"
#include "GridOps.h"
#include "MixRouting.h"
#include "MuteSolo.h"
#include "FxIdentity.h"
#include "Modulation.h"
#include <algorithm>
#include <cmath>
#include <set>

namespace prv
{
constexpr uint8_t kNoteC3Bounce = 37;   // C-3

namespace
{
    BounceRange clampRange (const Song& song, BounceRange r)
    {
        r.block = song.safeBlock (r.block);
        const int lines = song.blocks[(size_t) r.block].lines;
        r.line0 = std::clamp (std::min (r.line0, r.line1), 0, lines - 1);
        r.line1 = std::clamp (std::max (r.line0, r.line1), 0, lines - 1);
        const int nt = std::clamp (song.numTracks, 1, kMaxTracks);
        const int t0 = std::min (r.track0, r.track1), t1 = std::max (r.track0, r.track1);
        r.track0 = std::clamp (t0, 0, nt - 1);
        r.track1 = std::clamp (t1, 0, nt - 1);
        return r;
    }

    int instrumentBefore (const Block& b, int line, int track)
    {
        // (a grid's lines: those that have started by that song line)
        for (int k = b.grid (track) != nullptr ? trackLineNear (b, track, line + 0.999) : std::min (line, b.lines - 1); k >= 0; --k)
            if (const auto* c = trackCell (b, track, k); c != nullptr && c->instr > 0 && trackLineAt (b, track, k) < line + 1) return c->instr - 1;
        return -1;
    }

    struct Collect : Player::StemTap
    {
        bool want[Player::kStems] {};   // (the stems that make the bounce: tracks, returns, groups - PW08)
        std::vector<float>* L = nullptr;
        std::vector<float>* R = nullptr;
        size_t base = 0;   // where this render() call starts
        size_t fill[Player::kStems] {};
        void add (int stem, const float* l, const float* r, int n) override
        {
            if (stem < 0 || stem >= Player::kStems || ! want[stem]) return;
            const size_t at = base + fill[stem];
            if (L->size() < at + (size_t) n) { L->resize (at + (size_t) n, 0.0f); R->resize (at + (size_t) n, 0.0f); }
            for (int i = 0; i < n; ++i) { (*L)[at + (size_t) i] += l[i]; (*R)[at + (size_t) i] += r[i]; }
            fill[stem] += (size_t) n;
        }
    };
}

std::string gridRangeFault (const Song& song, const BounceRange& in)
{
    const auto r = clampRange (song, in); std::vector<int> bad; sliceGrids (song.blocks[(size_t) r.block], r.line0, r.line1, &bad);
    for (int t : bad) if (t >= r.track0 && t <= r.track1) return "TRACK " + std::to_string (t + 1) + " HAS A GRID OF ITS OWN, AND NONE OF ITS LINES STARTS WITH LINE " + std::to_string (r.line0) + ": START THE RANGE WHERE THEY MEET";
    return {};
}

std::vector<int> instrumentsInRange (const Song& song, const BounceRange& in)
{
    const auto r = clampRange (song, in);
    const auto& b = song.blocks[(size_t) r.block];
    std::set<int> used;
    for (int t = r.track0; t <= r.track1; ++t)
        for (int l = b.grid (t) != nullptr ? 0 : r.line0; l < trackLines (b, t); ++l)
        {
            const double at = trackLineAt (b, t, l); if (at < r.line0) continue; if (at >= r.line1 + 1) break;
            const auto* cell = trackCell (b, t, l); if (cell == nullptr) break; const auto& c = *cell;
            if (c.note == 0 || c.note == kNoteOff || c.muted()) continue;   // (item 24: a muted note plays nothing)
            int i = c.instr - 1; for (int q = l - 1; i < 0 && q >= 0; --q) i = trackCell (b, t, q)->instr - 1;
            if (i >= 0 && i < kMaxInstruments) used.insert (i);
        }
    return std::vector<int> (used.begin(), used.end());
}

namespace
{
// the range's lines as one block (no jumps or stops), its envelopes from the first line (and moving to its end), the first note on each
// track knowing its instrument; the tempo and speed in force at its first line into speed / tempo (shared by bounceRange and rangeSong)
Block rangeBlock (const Song& song, const BounceRange& r, int& speed, int& tempo)
{
    const auto& src = song.blocks[(size_t) r.block];
    Block part;
    part.lines = r.line1 - r.line0 + 1;
    for (int l = 0; l < part.lines; ++l)
        for (int t = 0; t < kMaxTracks; ++t)
        {
            Cell c = src.at (r.line0 + l, t);
            // (no jumping away, or stopping)
            auto drop = [] (uint8_t& cmd, uint8_t& p) { if (cmd == 0xB || cmd == 0xD || (cmd == 0xF && p == 0)) { cmd = 0; p = 0; } };
            drop (c.cmd, c.param); drop (c.cmd2, c.param2);
            part.at (l, t) = c;
        }
    // (item 27) the tracks with a grid of their own: gridRangeFault has said so where one has no line that starts with the range
    part.grids = sliceGrids (src, r.line0, r.line1);
    for (auto& g : part.grids) for (auto& c : g.cells) { auto drop = [] (uint8_t& cmd, uint8_t& p) { if (cmd == 0xB || cmd == 0xD || (cmd == 0xF && p == 0)) { cmd = 0; p = 0; } }; drop (c.cmd, c.param); drop (c.cmd2, c.param2); }
    // (and the block's envelopes, from the first line)
    for (const auto& lane : src.lanes)
    {
        AutoLane cut = lane;
        cut.points.clear();
        if (! lane.points.empty()) cut.points.push_back ({ 0.0f, lane.valueAt (r.line0), 0.0f });
        for (const auto& p : lane.points)
            if (p.pos > r.line0 && p.pos <= r.line1 + 1) { auto q = p; q.pos -= (float) r.line0; cut.points.push_back (q); }
        // (PW08, NEW-063) and where it is at the range's end: a lane still moving there (its next point after the range) kept moving to
        // the last line's end, not held from its last point inside
        if (! lane.points.empty() && lane.points.back().pos > r.line1 + 1 && cut.points.back().pos < (float) (r.line1 + 1 - r.line0))
            cut.points.push_back ({ (float) (r.line1 + 1 - r.line0), lane.valueAt (r.line1 + 1), 0.0f });
        if (! cut.points.empty()) part.lanes.push_back (cut);
    }
    // the first note on each track knows its instrument
    for (int t = r.track0; t <= r.track1; ++t)
        for (int l = 0; l < trackLines (part, t); ++l)
        {
            auto& c = *trackCell (part, t, l);
            if (c.note == 0 || c.note == kNoteOff || c.muted()) continue;   // (item 24: a muted note plays nothing)
            if (c.instr == 0) { const int i = instrumentBefore (src, r.line0 + (int) trackLineAt (part, t, l), t); if (i >= 0) c.instr = (uint8_t) (i + 1); }
            break;
        }
    // the tempo and speed in force at the first line
    for (int l = 0; l < r.line0; ++l)
        for (int t = 0; t < kMaxTracks; ++t)
        {
            const auto& c = src.startsWith (l, t);
            for (auto [cmd, p] : { std::pair<uint8_t, uint8_t> { c.cmd, c.param }, { c.cmd2, c.param2 } })
                if (cmd == 0xF && p > 0) { if (p < 0x20) speed = p; else tempo = p; }
        }
    return part;
}
} // namespace

bool bounceRange (const Song& song, const PaulaOptions& options, double sampleRate, const BounceRange& in, BounceResult& out,
                  std::function<std::unique_ptr<PluginSynth> (int, const Instrument&, double)> synthFactory, std::string& error,
                  std::function<std::unique_ptr<Effect> (int, const FxSlot&, double)> pluginFactory)
{
    out = BounceResult {};
    auto r = clampRange (song, in);
    // (PW08) a group's output: every track routed into it (nested groups' too), whatever the range's tracks; with the mixer by nature
    const bool groupBounce = in.group >= 0 && in.group < kGroups;
    if (groupBounce)
    {
        if (! mixroute::valid (song.mixer)) { error = "THE ROUTING ISN'T VALID: NO GROUP CAN BE BOUNCED"; return false; }
        int lo = -1, hi = -1;
        for (int t = 0; t < std::clamp (song.numTracks, 1, kMaxTracks); ++t) if (MuteSolo::reaches (song.mixer, t, in.group)) { if (lo < 0) lo = t; hi = t; }
        if (lo < 0) { error = "NOTHING IS ROUTED INTO GROUP " + std::to_string (in.group + 1); return false; }
        r.track0 = lo; r.track1 = hi; r.withFx = true;
    }
    if (error = gridRangeFault (song, r); ! error.empty()) return false;
    const auto used = instrumentsInRange (song, r);
    for (int i : used) (song.instruments[(size_t) i].isMidiOut() ? out.leftOut : out.instruments).push_back (i);
    if (out.instruments.empty())
    {
        error = out.leftOut.empty() ? "THERE ARE NO NOTES IN THE HIGHLIGHTED AREA" : "MIDI OUT PLAYS HARDWARE: IT CAN'T BE BOUNCED";
        return false;
    }

    // a song of just those lines: one block, then an empty one for the tail
    auto sHeld = std::make_unique<Song> (song); auto& s = *sHeld;   // (TB4: a Song is ~265 KB with the TABLE BANK - kept off the stack; macOS gives a thread 512 KB)
    const auto& src = song.blocks[(size_t) r.block];
    Block part = rangeBlock (song, r, s.speed, s.tempo);
    // (PW08) one instrument's performance alone: another instrument's note on its tracks ends it there, as it does live (an OFF in its place)
    if (r.onlyInstrument >= 0)
        for (int t = r.track0; t <= r.track1; ++t)
        {
            int cur = r.line0 > 0 ? instrumentBefore (src, r.line0 - 1, t) : -1;
            for (int l = 0; l < trackLines (part, t); ++l)
            {
                auto& c = *trackCell (part, t, l);
                if (c.instr > 0 && ! c.muted()) cur = c.instr - 1;
                if (c.note == 0 || c.note == kNoteOff || c.muted()) continue;   // (item 24: a muted note plays nothing)
                if (cur != r.onlyInstrument) { c.note = kNoteOff; c.instr = 0; }
            }
        }
    out.secondsPerLine = std::max (1, s.speed) * 2.5 / std::max (32, s.tempo);
    Block tail;
    tail.lines = kMaxLines;
    s.blocks = { part, tail };
    s.sequence = { 0, 1 };
    s.sections.clear();

    // (PW08 modes B / C) the instruments' raw sound: their own EQ and UTILITY left out too (their inserts by skipInstrumentFx below)
    if (! r.instrumentEq)
        for (int i : out.instruments) { auto& ins = s.instruments[(size_t) i]; ins.eq = ChannelEq {}; ins.utilWidth = 1.0f; ins.utilMonoHz = 0; ins.outDb = 0.0f; }   // (item 29: OUT too)
    auto heldPlayer = std::make_unique<Player>();   // (on the heap: a Player is ~470 KB)
    Player& p = *heldPlayer;
    p.options = options;
    p.setSampleRate (sampleRate);
    p.synths().factory = [f = std::move (synthFactory)] (int i, const Instrument& ins, double sr) -> std::unique_ptr<PluginSynth>
    {
        return ins.isMidiOut() || ! f ? nullptr : f (i, ins, sr);
    };
    p.synths().syncNow (s, sampleRate);
    p.synths().prepare (sampleRate, MixerEngine::kMaxBlock);
    p.synths().readyForRender (s);
    p.setSong (&s);
    p.forceMixPath = true;
    p.stemsBeforeMixer = ! r.withFx;
    p.skipInstrumentFx = ! r.instrumentFx;
    if (r.withFx || r.instrumentFx)
    {
        p.mixer().pluginFactory = std::move (pluginFactory);
        p.mixer().syncEffectsNow (s.mixer);
    }
    for (int t = 0; t < kMaxTracks; ++t) p.mute[t] = groupBounce ? ! MuteSolo::reaches (s.mixer, t, in.group) : (t < r.track0 || t > r.track1);

    Collect tap;
    // (Production Workflow PW08, CP12 review priority 2) with the mixer: a track routed into a group is heard through it - the bounce takes
    // the output of the group that reaches the master (its effects and fader, nested groups' too) instead of the track before it; the
    // other tracks are muted, so the group carries only the range's. Dry, or with the routing not valid: the tracks themselves
    const bool routed = r.withFx && s.mixer.routed() && mixroute::valid (s.mixer);
    if (groupBounce) tap.want[Player::kGroupStem0 + in.group] = true;   // (the group's own output alone: its sends are in the returns)
    else for (int t = r.track0; t <= r.track1; ++t)
    {
        int g = routed ? s.mixer.trackDest[t] : 0, hops = 0;
        while (g > 0 && g <= kGroups && s.mixer.group[g - 1].dest != 0 && hops++ <= kGroups) g = s.mixer.group[g - 1].dest;
        if (g > 0 && g <= kGroups) tap.want[Player::kGroupStem0 + g - 1] = true; else tap.want[t] = true;
    }
    // (CP15 review s5) a return going into a group is heard through it: the group that reaches the master, as a track's (never both - it would double)
    const bool retRouted = r.withFx && s.mixer.returnsRouted() && mixroute::valid (s.mixer);
    if (r.withFx && ! groupBounce)
        for (int k = 0; k < kReturns; ++k)
        {
            int g = retRouted ? s.mixer.ret[k].dest : 0, hops = 0;
            while (g > 0 && g <= kGroups && s.mixer.group[g - 1].dest != 0 && hops++ <= kGroups) g = s.mixer.group[g - 1].dest;
            if (g > 0 && g <= kGroups) tap.want[Player::kGroupStem0 + g - 1] = true; else tap.want[kMaxTracks + k] = true;
        }
    tap.L = &out.left; tap.R = &out.right;
    p.stemTap = &tap;
    const int block = 1024;
    std::vector<float> scratchL ((size_t) block), scratchR ((size_t) block);
    auto renderBlock = [&]
    {
        tap.base = out.left.size();
        for (auto& f : tap.fill) f = 0;
        p.render (scratchL.data(), scratchR.data(), block);
        float pk = 0;
        for (size_t i = tap.base; i < out.left.size(); ++i) pk = std::max ({ pk, std::abs (out.left[i]), std::abs (out.right[i]) });
        return pk;
    };

    p.playSong (0, 0);
    const auto maxRange = (size_t) (sampleRate * 60.0 * 5.0);   // (5 minutes is plenty)
    // (PW08) progress: the lines by the tempo at the start (90 %), then the tail; a cancel stops at once
    const double expected = std::max (1.0, out.secondsPerLine * (r.line1 - r.line0 + 1) * sampleRate);
    auto goOn = [&] (double f) { return ! in.progress || in.progress (std::clamp (f, 0.0, 1.0)); };
    while (p.isPlaying() && p.uiSeqPos.load() == 0 && p.songWraps.load() == 0 && out.left.size() < maxRange)
    {
        renderBlock();
        if (! goOn (0.9 * std::min (1.0, (double) out.left.size() / expected))) { p.stemTap = nullptr; out = BounceResult {}; error = "CANCELLED"; return false; }
    }
    out.rangeCut = out.left.size() >= maxRange;
    p.releaseForTail();
    // (PR-AUD-024) the tail: until everything has been quiet (below -90 dB) for a whole second, at most 20 s - as the
    // song render does. It used to stop after a quarter of a second below -80 dB, cutting off echoes with longer gaps
    const float quiet = std::pow (10.0f, -90.0f / 20.0f);
    size_t tailDone = 0, silent = 0;
    const size_t tailMax = (size_t) (sampleRate * 20.0);
    while (silent < (size_t) sampleRate && tailDone < tailMax && p.isPlaying())
    {
        silent = renderBlock() < quiet ? silent + (size_t) block : 0;
        tailDone += (size_t) block;
        if (! goOn (0.9 + 0.1 * std::max ((double) silent / sampleRate, (double) tailDone / (double) tailMax))) { p.stemTap = nullptr; out = BounceResult {}; error = "CANCELLED"; return false; }
    }
    out.tailCut = tailDone >= tailMax && silent < (size_t) sampleRate;
    p.stemTap = nullptr;
    // cut the quiet end (keeping a few ms), and the plug-in instruments' delay at the start
    size_t end = out.left.size();
    while (end > 0 && std::abs (out.left[end - 1]) < quiet && std::abs (out.right[end - 1]) < quiet) --end;
    end = std::min (out.left.size(), end + (size_t) (sampleRate * 0.005));
    // dry: the plug-in instruments' delay on those tracks; with FX: the tracks are lined up with the slowest
    // (PR-AUD-025) with FX the stems are lined up with the master (Player::stemAlign), so the whole mixer's delay -
    // returns and master included - comes off the start; dry, the plug-in instruments' delay on those tracks
    int lead = 0;
    if (r.withFx) lead = p.latencySamples();
    else for (int t = r.track0; t <= r.track1; ++t) lead = std::max (lead, p.mixer().trackLatency (t));
    const size_t from = std::min ((size_t) lead, end);
    out.left.assign (out.left.begin() + (long) from, out.left.begin() + (long) end);
    out.right.assign (out.right.begin() + (long) from, out.right.begin() + (long) end);
    if (out.left.empty()) { error = "THE HIGHLIGHTED AREA IS SILENT"; return false; }
    goOn (1.0);
    // (PW08) NORMALISE: the peak brought to normaliseDb dBFS
    if (r.normaliseDb <= 0.0f)
    {
        float pk = 0.0f;
        for (size_t i = 0; i < out.left.size(); ++i) pk = std::max ({ pk, std::abs (out.left[i]), std::abs (out.right[i]) });
        if (pk > 0.0f)
        {
            const float g = std::pow (10.0f, r.normaliseDb / 20.0f) / pk;
            for (auto& v : out.left) v *= g;
            for (auto& v : out.right) v *= g;
            out.gainDb = 20.0f * std::log10 (g);
        }
    }
    return true;
}

// ---- (PW08) the modes' song operations
std::unique_ptr<Song> rangeSong (const Song& song, const BounceRange& in)
{
    const auto r = clampRange (song, in);
    auto s = std::make_unique<Song> (song);
    Block part = rangeBlock (song, r, s->speed, s->tempo);
    for (int l = 0; l < part.lines; ++l)   // (the other tracks silent - their strips still run, so the returns and groups carry only these)
        for (int t = 0; t < kMaxTracks; ++t)
            if (t < r.track0 || t > r.track1) part.at (l, t) = Cell {};
    part.grids.erase (std::remove_if (part.grids.begin(), part.grids.end(), [&] (const LineGrid& g) { return g.track < r.track0 || g.track > r.track1; }), part.grids.end());
    s->blocks = { part };
    s->sequence = { 0 };   // (played once: the render's tail follows it)
    s->sections.clear();
    return s;
}

int firstFreeInstrument (const Song& song)
{
    for (int i = 0; i < kMaxInstruments; ++i)
    {
        const auto& in = song.instruments[(size_t) i];
        if (! in.hasData() && ! in.isPlugin() && ! in.isBuiltin()) return i;
    }
    return -1;
}

bool applyBounce (Song& song, BounceApply how, int instrument, const BounceRange& scope, const BounceResult& res, double rate, const std::string& name,
                  int& slot, std::string& error)
{
    slot = -1;
    if (res.left.empty()) { error = "NOTHING WAS RENDERED"; return false; }
    const bool replace = how == BounceApply::ReplaceInPlace || how == BounceApply::CloneAndRemap;
    if ((how != BounceApply::NewInstrument || replace) && (instrument < 0 || instrument >= kMaxInstruments)) { error = "NO SUCH INSTRUMENT"; return false; }
    if (replace && oneNotePlace (song, instrument, scope).track < 0) { error = "ANOTHER INSTRUMENT PLAYS ON EVERY TRACK IT USES HERE - C CAN'T KEEP THE PERFORMANCE"; return false; }
    if (how == BounceApply::ReplaceInPlace)
    {
        const auto& old = song.instruments[(size_t) instrument];
        Instrument made = instrumentFromBounce (res, rate, old.name);
        made.eq = old.eq; made.utilWidth = old.utilWidth; made.utilMonoHz = old.utilMonoHz; made.utilSteep = old.utilSteep;
        made.outDb = old.outDb; made.mono = old.mono;   // (items 28 / 29: its OUT and MONO stay with it, as its EQ does)
        song.instruments[(size_t) instrument] = std::move (made);   // (its inserts, MACROs, modulators and automation are the slot's: kept)
        replaceScopeWithOneNote (song, instrument, instrument, scope);
        slot = instrument;
        return true;
    }
    const int to = firstFreeInstrument (song);
    if (to < 0) { error = "ALL 63 INSTRUMENTS ARE IN USE"; return false; }
    song.instruments[(size_t) to] = instrumentFromBounce (res, rate, name);
    if (how == BounceApply::NewWithProcessing || how == BounceApply::CloneAndRemap) copyInstrumentProcessing (song, instrument, to);
    if (how == BounceApply::CloneAndRemap) replaceScopeWithOneNote (song, instrument, to, scope);
    slot = to;
    return true;
}

void copyInstrumentProcessing (Song& song, int from, int to)
{
    if (from < 0 || from >= kMaxInstruments || to < 0 || to >= kMaxInstruments || from == to) return;
    const auto& src = song.instruments[(size_t) from];
    auto& dst = song.instruments[(size_t) to];
    dst.eq = src.eq; dst.utilWidth = src.utilWidth; dst.utilMonoHz = src.utilMonoHz; dst.utilSteep = src.utilSteep;
    dst.outDb = src.outDb;   // (item 29: OUT is part of its processing)
    for (int k = 0; k < kInstInserts; ++k)
    {
        song.mixer.inst[to][k] = song.mixer.inst[from][k];
        song.mixer.inst[to][k].fxId = 0;   // (a copy: its own id, given below)
    }
    fxid::ensure (song);
    // its MACRO knobs - the routes aimed at its own inserts, now at the copy's (a route elsewhere would move the same thing twice: left out)
    for (int k = 0; k < kInstMacros; ++k)
    {
        InstMacro mc = song.mixer.instMacro[from][k];
        for (auto& rt : mc.route)
        {
            if (! rt.valid()) continue;
            const auto pl = slotPlace (rt.target);
            if (rt.target < kTotalSlots && pl.owner == SlotOwner::Instrument && pl.index == from)
            {
                rt.target = instrumentSlot (to, pl.k);
                rt.fxId = song.mixer.slot (rt.target).fxId;
            }
            else rt = ModRoute {};
        }
        song.mixer.instMacro[to][k] = mc;
    }
}

ProcessingMoves instrumentProcessingMoves (const Song& song, int ins, const BounceRange& in)
{
    ProcessingMoves pm;
    if (ins < 0 || ins >= kMaxInstruments) return pm;
    auto mine = [&] (int target) { const auto pl = slotPlace (target); return target < kTotalSlots && pl.owner == SlotOwner::Instrument && pl.index == ins; };
    const auto place = oneNotePlace (song, ins, in);
    for (int k = 0; k < kMods; ++k)
    {
        const auto& m = song.mixer.mods.mod[k];
        if (! m.on()) continue;
        bool moves = false;
        for (const auto& rt : m.route) moves = moves || (rt.valid() && mine (rt.target));
        if (! moves) continue;
        const std::string name = "MOD " + std::to_string (k + 1) + " (" + modSourceName (m.source) + ")";
        pm.modulators.push_back (name);
        // started by notes: an envelope, an MSEG, KEY, VELOCITY - or a RETRIG one; from notes of a track it plays on (or any track)
        bool byNotes = m.source == ModSource::Env || m.source == ModSource::Mseg || m.source == ModSource::Key || m.source == ModSource::Velocity;
        const auto& ps = modParams (m.source);
        for (size_t i = 0; i < ps.size() && i < (size_t) kModParams; ++i) if (std::string (ps[i].name) == "RETRIG" && m.p[i] >= 0.5f) byNotes = true;
        const int from = modNotesFrom (m);
        const bool itsNotes = from < 0 || std::find (place.tracks.begin(), place.tracks.end(), from) != place.tracks.end();
        if (byNotes && itsNotes) pm.noteStarted.push_back (name);
    }
    for (int b = 0; b < (int) song.blocks.size(); ++b)
        for (const auto& ln : song.blocks[(size_t) b].lanes)
            if (mine (ln.target)) pm.automation.push_back ("BLOCK " + std::to_string (b) + " LANE: " + ln.name);
    for (int t = 0; t < kMixTracks; ++t)
        for (const auto& a : song.mixer.trackAuto[t])
            if (mine (a.target)) pm.automation.push_back ("TRACK " + std::to_string (t + 1) + " AUTOMATION: " + a.name);
    return pm;
}

ScopeReport instrumentOutsideScope (const Song& song, int ins, const BounceRange& in)
{
    ScopeReport rep;
    const auto r = clampRange (song, in);
    const int nt = std::clamp (song.numTracks, 1, kMaxTracks);
    int elsewhere = 0, otherBlocks = 0;
    for (int b = 0; b < (int) song.blocks.size(); ++b)
    {
        const auto& blk = song.blocks[(size_t) b];
        for (int t = 0; t < nt; ++t)
        {
            int cur = -1;
            for (int k = 0; k < trackLines (blk, t); ++k)
            {
                const auto* cell = trackCell (blk, t, k); if (cell == nullptr) break; const auto& c = *cell; const int l = (int) trackLineAt (blk, t, k);
                if (c.instr > 0 && ! c.muted()) cur = c.instr - 1;
                const bool tbl = (c.cmd == kCmdTable && c.param == ins + 1) || (c.cmd2 == kCmdTable && c.param2 == ins + 1);
                const bool note = c.note != 0 && c.note != kNoteOff && ! c.muted() && cur == ins;
                if (! note && ! tbl) continue;
                const bool inside = b == r.block && l >= r.line0 && l <= r.line1 && t >= r.track0 && t <= r.track1 && ! tbl;
                if (inside) continue;
                (b == r.block ? elsewhere : otherBlocks)++;
            }
        }
    }
    if (otherBlocks > 0) rep.outside.push_back ("NOTES IN OTHER BLOCKS (" + std::to_string (otherBlocks) + ")");
    if (elsewhere > 0) rep.outside.push_back ("NOTES ELSEWHERE IN THIS BLOCK (" + std::to_string (elsewhere) + ")");
    const auto& me = song.instruments[(size_t) ins];
    if (me.layered()) rep.outside.push_back ("IT LAYERS TRACK " + std::to_string (me.layerFrom + 1));
    if (me.hasPhrase()) rep.outside.push_back ("ITS NOTES PLAY PHRASES");
    for (int i = 0; i < kMaxInstruments; ++i)
    {
        if (i == ins) continue;
        const auto& o = song.instruments[(size_t) i];
        for (const auto& row : o.table.rows)
            if ((row.cmd == kCmdTable && row.param == ins + 1) || (row.cmd2 == kCmdTable && row.param2 == ins + 1))
            { rep.outside.push_back ("INSTRUMENT " + std::to_string (i + 1) + "'S TABLE PLAYS IT"); break; }
    }
    for (const int pos : song.sequence) if (pos == r.block) ++rep.blockPositions;
    for (const auto& n : instrumentProcessingMoves (song, ins, in).noteStarted) rep.changes.push_back (n + " IS STARTED BY ITS NOTES: ONE NOTE WOULD START IT ONCE");
    return rep;
}

Instrument instrumentFromBounce (const BounceResult& res, double rate, const std::string& name)
{
    Instrument made;
    made.name = name.substr (0, 22);
    made.rate = rate;
    made.volume = 64;
    made.asRecorded = true;
    made.data.resize (res.left.size());
    made.dataR.resize (res.right.size());
    bool stereo = false;
    for (size_t k = 0; k < res.left.size(); ++k)
    {
        made.data[k]  = (int16_t) std::clamp ((int) std::lround (res.left[k] * 32767.0f), -32768, 32767);
        made.dataR[k] = (int16_t) std::clamp ((int) std::lround ((k < res.right.size() ? res.right[k] : res.left[k]) * 32767.0f), -32768, 32767);
        stereo = stereo || made.data[k] != made.dataR[k];
    }
    if (! stereo) made.dataR.clear();   // (the same both sides: AS RECORDED plays a mono sample on both)
    return made;
}

OneNotePlace oneNotePlace (const Song& song, int ins, const BounceRange& in)
{
    OneNotePlace pl;
    const auto r = clampRange (song, in);
    const auto& blk = song.blocks[(size_t) r.block];
    int firstLine[kMaxTracks]; bool other[kMaxTracks] = {};
    for (int t = r.track0; t <= r.track1; ++t)
    {
        firstLine[t] = -1;
        int cur = r.line0 > 0 ? instrumentBefore (blk, r.line0 - 1, t) : -1;
        for (int l = r.line0; l <= r.line1; ++l)
        {
            const auto& c = blk.at (l, t);
            if (c.instr > 0 && ! c.muted()) cur = c.instr - 1;
            if (c.note == 0 || c.note == kNoteOff || c.muted()) continue;   // (item 24: a muted note plays nothing)
            if (cur == ins) { if (firstLine[t] < 0) firstLine[t] = l; }
            else other[t] = true;
        }
        if (firstLine[t] >= 0) { pl.tracks.push_back (t); pl.line = pl.line < 0 ? firstLine[t] : std::min (pl.line, firstLine[t]); }
    }
    for (int t = r.track0; t <= r.track1; ++t) if (blk.grid (t) != nullptr) { pl.tracks.clear(); pl.line = -1; }   // (item 27: C writes one note on a song line - offered for ordinary tracks only)
    for (int t : pl.tracks) if (firstLine[t] == pl.line && ! other[t]) { pl.track = t; break; }
    pl.renderRange = r;
    if (pl.line >= 0) pl.renderRange.line0 = pl.line;
    pl.renderRange.onlyInstrument = ins;
    return pl;
}

bool replaceScopeWithOneNote (Song& song, int ins, int target, const BounceRange& in)
{
    const auto pl = oneNotePlace (song, ins, in);
    if (pl.track < 0) return false;
    const auto r = clampRange (song, in);
    auto& blk = song.blocks[(size_t) r.block];
    // every note's instrument on those tracks, before: a note after the scope that took its instrument from one taken out keeps it
    std::vector<int> before ((size_t) blk.lines * kMaxTracks, -1);
    auto effective = [&] (std::vector<int>& into)
    {
        for (int t : pl.tracks)
        {
            int cur = -1;
            for (int l = 0; l < blk.lines; ++l) { const auto& c = blk.at (l, t); if (c.instr > 0 && ! c.muted()) cur = c.instr - 1; into[(size_t) l * kMaxTracks + (size_t) t] = cur; }
        }
    };
    effective (before);
    std::vector<bool> edited ((size_t) blk.lines * kMaxTracks, false);
    for (int t : pl.tracks)
        for (int l = r.line0; l <= r.line1; ++l)
        {
            auto& c = blk.at (l, t);
            if (c.note == 0 || c.note == kNoteOff || c.muted() || before[(size_t) l * kMaxTracks + (size_t) t] != ins) continue;
            c.note = t == pl.track ? 0 : kNoteOff;
            c.instr = 0;   // (its commands stay)
            edited[(size_t) l * kMaxTracks + (size_t) t] = true;
        }
    auto& one = blk.at (pl.line, pl.track);
    one.note = kNoteC3Bounce; one.instr = (uint8_t) (target + 1);   // (C-3: the bounce plays as recorded)
    edited[(size_t) pl.line * kMaxTracks + (size_t) pl.track] = true;
    std::vector<int> after ((size_t) blk.lines * kMaxTracks, -1);
    effective (after);
    for (int t : pl.tracks)
        for (int l = 0; l < blk.lines; ++l)
        {
            const size_t k = (size_t) l * kMaxTracks + (size_t) t;
            auto& c = blk.at (l, t);
            if (edited[k] || c.note == 0 || c.note == kNoteOff || c.muted() || after[k] == before[k] || before[k] < 0) continue;
            c.instr = (uint8_t) (before[k] + 1);   // (its own instrument, written out)
        }
    return true;
}
Instrument bouncedInstrument (const BounceResult& res, double rate, const std::string& name)
{
    Instrument made;
    made.name = name.substr (0, 22);
    made.rate = rate;
    made.volume = 64;
    made.data.resize (res.left.size());
    made.dataR.resize (res.right.size());
    bool stereo = false;
    for (size_t k = 0; k < res.left.size(); ++k)
    {
        made.data[k]  = (int16_t) std::clamp ((int) std::lround (res.left[k] * 32767.0f), -32768, 32767);
        made.dataR[k] = (int16_t) std::clamp ((int) std::lround ((k < res.right.size() ? res.right[k] : res.left[k]) * 32767.0f), -32768, 32767);
        stereo = stereo || made.data[k] != made.dataR[k];
    }
    if (! stereo) made.dataR.clear();
    return made;
}

Instrument resampledInstrument (const BounceResult& in, double rate, int lines, const std::string& name)
{
    const size_t len = (size_t) std::lround (lines * in.secondsPerLine * rate);   // (exactly its lines: silence where it went quiet)
    const int per = lines >= 8 ? 4 : 1;
    Instrument made;
    made.name = name;
    made.rate = rate;
    made.volume = 64;
    made.data.resize (len); made.dataR.resize (len);
    bool stereo = false;
    for (size_t k = 0; k < len; ++k)
    {
        // (a 2 ms fade at the end: no click where it's cut)
        const float g = std::min (1.0f, (float) (len - k) / (float) (rate * 0.002));
        const float l = k < in.left.size() ? in.left[k] : 0.0f, r = k < in.right.size() ? in.right[k] : 0.0f;
        made.data[k]  = (int16_t) std::clamp ((int) std::lround (l * g * 32767.0f), -32768, 32767);
        made.dataR[k] = (int16_t) std::clamp ((int) std::lround (r * g * 32767.0f), -32768, 32767);
        stereo = stereo || made.data[k] != made.dataR[k];
    }
    if (! stereo) made.dataR.clear();
    for (int l = 0; l < lines; l += per) made.slices.push_back ((int) std::lround (l * in.secondsPerLine * rate));
    made.sliceKeys = true;
    made.syncLines = lines;
    return made;
}

bool renderAudioValid (const BounceResult& res, float* peak)
{
    float pk = 0.0f;
    for (const auto* v : { &res.left, &res.right })
        for (float x : *v)
        {
            if (! std::isfinite (x)) { if (peak != nullptr) *peak = 0.0f; return false; }
            pk = std::max (pk, std::abs (x));
        }
    if (peak != nullptr) *peak = pk;
    return true;
}

RenderNeeds renderNeeds (const Song& song, const BounceRange& r)
{
    RenderNeeds out;
    std::set<int> slots, synths;
    auto plugSlot = [&] (int s) { if (s >= 0 && s < kTotalSlots && song.mixer.slot (s).type == FxType::Plugin) slots.insert (s); };
    auto ins = instrumentsInRange (song, r);
    if (r.onlyInstrument >= 0) ins.erase (std::remove_if (ins.begin(), ins.end(), [&] (int i) { return i != r.onlyInstrument; }), ins.end());
    for (int i : ins)
    {
        const auto& in = song.instruments[(size_t) i];
        if (in.isPlugin() && ! in.isBuiltin() && ! in.isMidiOut() && ! in.isCvOut()) synths.insert (i);
        if (r.instrumentFx && i < kMixInstruments) for (int k = 0; k < kInstInserts; ++k) plugSlot (instrumentSlot (i, k));
    }
    const bool mixer = r.withFx || r.group >= 0;
    if (mixer)
    {
        const auto& m = song.mixer;
        std::set<int> groups;
        for (int t = r.track0; t <= r.track1 && t < kMixTracks; ++t)
        {
            if (t < 0) continue;
            for (int k = 0; k < kChannelInserts; ++k) plugSlot (trackSlot (t, k));
            for (int g = 0; g < kGroups; ++g) if (mixroute::valid (m) && MuteSolo::reaches (m, t, g)) groups.insert (g);
        }
        if (r.group >= 0 && r.group < kGroups) groups.insert (r.group);
        for (int g : groups) for (int k = 0; k < kChannelInserts; ++k) plugSlot (groupSlot (g, k));
        if (r.withFx)
        {
            for (int rr = 0; rr < kReturns; ++rr) for (int k = 0; k < kChannelInserts; ++k) plugSlot (returnSlot (rr, k));
            for (int k = 0; k < kChannelInserts; ++k) plugSlot (masterSlot (k));
        }
    }
    out.slots.assign (slots.begin(), slots.end());
    out.synths.assign (synths.begin(), synths.end());
    return out;
}
} // namespace prv
