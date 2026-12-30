// Paula's Revenge - TWISTED DRUM LAB in the song (see DrumLabOps.h)
#include "DrumLabOps.h"
#include "SongOps.h"
#include "FxIdentity.h"
#include "Groove.h"
#include <algorithm>
#include <cmath>
#include <functional>

namespace prv
{
bool drumLabAt (const Song& s, int i) { return i >= 0 && i < kMaxInstruments && s.instruments[(size_t) i].isDrumLab(); }

int laneEffectMoves (Song& s, int ins, int lane, int k, bool take)
{
    const int t = kAutoInstrumentBase + ins, lo = lane * kDrumLaneParams + dpFx + k * kFxParams, hi = lo + kFxParams; int n = 0; auto mine = [&] (int target, int param) { return target == t && param >= lo && param < hi; };
    auto routes = [&] (Modulator& m) { for (auto& r : m.route) if (mine (r.target, r.param)) { ++n; if (take) r = {}; } };
    for (auto& m : s.mixer.mods.mod) routes (m);
    for (auto& in : s.instruments) if (auto* b = in.bank.p.get()) for (auto& m : b->src) routes (m);
    for (auto& b : s.blocks) { for (const auto& l : b.lanes) n += mine (l.target, l.param); if (take) std::erase_if (b.lanes, [&] (const AutoLane& l) { return mine (l.target, l.param); }); }
    return n;
}
DrumInsert canInsertDrumPattern (const Song& s, int instrument, int pattern, int block, int line, int track, bool replace)
{
    DrumInsert r;
    if (! drumLabAt (s, instrument) || pattern < 0 || pattern >= kDrumPatterns) { r.why = "NO SUCH PATTERN"; return r; }
    if (block < 0 || block >= (int) s.blocks.size() || line < 0 || line >= s.blocks[(size_t) block].lines || track < 0 || track >= std::min (s.numTracks, kMaxTracks)) { r.why = "NOT A PLACE IN THE PATTERN"; return r; }
    const auto& c = s.blocks[(size_t) block].at (line, track);
    if ((c.note != 0 || c.instr != 0) && ! replace) { r.occupied = true; r.why = "THERE IS A NOTE ALREADY"; return r; }
    r.ok = true; return r;
}
DrumInsert insertDrumPattern (Song& s, int instrument, int pattern, int block, int line, int track, bool replace)
{
    const auto r = canInsertDrumPattern (s, instrument, pattern, block, line, track, replace); if (! r.ok) return r;
    auto& c = s.blocks[(size_t) block].at (line, track); c.note = (uint8_t) (37 + pattern); c.instr = (uint8_t) (instrument + 1); return r;   // (its commands stay)
}

DrumCell drumStepCell (const DrumStep& st, int lane, const Instrument& in, double lineSamples, int speed, Cell& c, std::string& why, bool legacyTiming, const StepTiming* part, double labGroove, double noteGroove, bool lateLegacy)
{
    c = DrumKit::cellFor (st, lane); if (! st.on()) return DrumCell::Exact;
    if (st.shaped() && part != nullptr)
    {
        // (PW.13) a roll that fades: a line with one of its hits says that hit's level; one with several can't - E9x repeats a note at the level it has, and Rxy's steps are its own
        c.param = part->level[0]; for (int k = 1; k < part->hits; ++k) if (part->level[(size_t) k] != part->level[0]) { why = "A ROLL THAT FADES INSIDE ONE LINE: NO COMMAND CAN SAY EACH HIT'S LEVEL. SPREAD IT OVER MORE STEPS, OR EXPORT IT AS AUDIO"; return DrumCell::No; }
    }
    const bool own = st.cmd != 0 || st.param != 0, full = c.param >= 64; DrumCell how = DrumCell::Exact;
    auto close = [&] (const char* w) { how = DrumCell::Close; why = w; };
    std::vector<std::pair<uint8_t, uint8_t>> want; bool volume = ! full;   // (full: what a note has without Cxx)
    const bool grooves = labGroove > 0 || noteGroove > 0; const int struck = part != nullptr ? part->hits : st.hits;
    if (grooves && struck > 1) { why = "A ROLL ON A LINE THE SONG'S GROOVE MOVES: E9x STAYS ON THE TICKS. EXPORT IT AS AUDIO"; return DrumCell::No; }
    if (grooves && ! (st.late > 0 && ! (part != nullptr && part->gap > 0)))
    {
        // (PW.13) one hit, and the song's GROOVE on this line
        const double at = labGroove + (part != nullptr && part->gap > 0 ? part->first : 0.0) * (1.0 - labGroove), ticks = at * speed; const int t = (int) std::lround (ticks);
        if (std::abs (at - noteGroove) * lineSamples > 0.5)
        {
            if (std::abs (ticks - t) < 1e-3 && t >= 1 && t <= 15 && t < speed && (full || ! legacyTiming)) want.push_back ({ 0xE, (uint8_t) (0xD0 | t) });
            else
            {
                const int m = std::clamp ((int) std::lround (at * 128.0), 1, 0x7f); want.push_back ({ cmdLetter ('M'), (uint8_t) m });
                if (std::abs (at - m / 128.0) * lineSamples > 0.5) close (labGroove > 0 ? "A HIT BETWEEN THE GROOVE'S PLACES IS UP TO 1/128 OF A LINE OFF (Mxx)" : "STRAIGHT STEPS IN A SONG WITH A GROOVE ARE UP TO 1/128 OF A LINE LATE (M01, SO THE GROOVE LEAVES THEM)");
            }
            if (own) close ("A DELAYED NOTE'S COMMAND STARTS WITH ITS LINE");
        }
    }
    else if (part != nullptr && part->gap > 0)
    {
        // (PW.12) this line's hits of a roll over several steps: each a note struck again at its own place
        const double first = part->first * speed, gap = part->gap * speed; const int f = (int) std::lround (first), g = (int) std::lround (gap), n = part->hits;
        if (std::abs (first - f) > 1e-3 || (n > 1 && std::abs (gap - g) > 1e-3)) { why = "A ROLL OF " + std::to_string ((int) st.hits) + " OVER " + std::to_string ((int) st.over) + " STEPS FALLS BETWEEN THE TICKS OF SPD " + std::to_string (speed); return DrumCell::No; }
        if (n > 1 && (f > 0 || g > 15 || (speed + g - 1) / g != n)) { why = "A ROLL OVER SEVERAL STEPS THAT NO COMMAND CAN SAY"; return DrumCell::No; }
        if (n > 1)
        {
            want.push_back ({ 0xE, (uint8_t) (0x90 | g) }); if (own) close ("A ROLL'S COMMAND RUNS THROUGH ALL ITS HITS");
            if (in.volEnv.on || (in.filter != FilterType::Off && in.filterEnvAmount != 0.0f)) close ("A ROLL (E9x) DOESN'T START THE ENVELOPES AGAIN");
            if (in.rangeStart() > 0) { why = "A ROLL (E9x) WOULD PLAY FROM BEFORE THE SAMPLE'S START"; return DrumCell::No; }
        }
        else if (f > 0)
        {
            if (! full && legacyTiming) { why = "A LATE HIT WITH A VOLUME NEEDS THE CORRECTED NOTE TIMING"; return DrumCell::No; }
            want.push_back ({ 0xE, (uint8_t) (0xD0 | f) }); if (own) close ("A DELAYED NOTE'S COMMAND STARTS WITH ITS LINE");
        }
    }
    else if (st.hits > 1)
    {
        if (st.late > 0) { why = "A ROLL WITH A DELAY"; return DrumCell::No; }
        if (speed % st.hits != 0 || speed / st.hits > 15) { why = "A ROLL OF " + std::to_string ((int) st.hits) + " DOESN'T DIVIDE SPD " + std::to_string (speed); return DrumCell::No; }
        // E9x starts the sample again from its very beginning and leaves the envelopes running; the lab's roll strikes the drum again
        want.push_back ({ 0xE, (uint8_t) (0x90 | (speed / st.hits)) });
        if (in.volEnv.on || (in.filter != FilterType::Off && in.filterEnvAmount != 0.0f)) close ("A ROLL (E9x) DOESN'T START THE ENVELOPES AGAIN");
        if (in.rangeStart() > 0) { why = "A ROLL (E9x) WOULD PLAY FROM BEFORE THE SAMPLE'S START"; return DrumCell::No; }
        if (own) close ("A ROLL'S COMMAND RUNS THROUGH ALL ITS HITS");
    }
    else if (st.late > 0)
    {
        if (st.late >= speed) { why = "A DELAY PAST ITS OWN LINE"; return DrumCell::No; }
        if (full || ! legacyTiming) { want.push_back ({ 0xE, (uint8_t) (0xD0 | st.late) }); if (own) close ("A DELAYED NOTE'S COMMAND STARTS WITH ITS LINE"); }
        else
        {
            // (NEW-103, a song on the old timing: EDx plays the note at full, whatever its Cxx says. Mxx keeps the volume, in 1/128ths of a line)
            const double at = 128.0 * st.late / speed; const int m = std::clamp ((int) std::lround (at), 1, 0x7f); want.push_back ({ cmdLetter ('M'), (uint8_t) m });
            if (std::abs (at - m) / 128.0 * lineSamples > 0.5) close ("A DELAY WITH A VOLUME IS UP TO 1/256 OF A LINE OFF (Mxx)");
        }
    }
    if (volume) want.push_back ({ 0xC, c.param });
    if (volume && lateLegacy) for (const auto& w : want) if (w.first == cmdLetter ('M') || noteGroove > 0) { why = "THIS SONG PLAYS LATE NOTES AT FULL VOLUME, AS IT WAS SAVED: CORRECT ITS NOTES FIRST (RIGHT-CLICK SONG)"; return DrumCell::No; }
    if (own) want.push_back ({ st.cmd, st.param });
    if (want.size() > 2) { why = "MORE THAN TWO COMMANDS ON ONE STEP"; return DrumCell::No; }
    c.cmd = c.param = c.cmd2 = c.param2 = 0; if (want.size() > 0) { c.cmd = want[0].first; c.param = want[0].second; } if (want.size() > 1) { c.cmd2 = want[1].first; c.param2 = want[1].second; }
    return how;
}

double drumSoundSeconds (const Instrument& in, int pitch)
{
    if (! in.hasData()) return 0;
    const double ratio = std::pow (2.0, (pitch + in.transpose + in.finetune / 8.0) / 12.0), rate = std::max (1.0, in.rate * ratio);
    double len = in.isLooped() ? 1e9 : (double) std::max (0, in.rangeEnd() - in.rangeStart()) / rate;
    if (in.volEnv.on && in.volEnv.sustain <= 0.0f) len = std::min (len, (double) in.volEnv.attack + in.volEnv.decay);
    return len;
}

namespace
{
    bool instrumentFree (const Song& s, int i) { return ! instrumentHoldsSomething (s.instruments[(size_t) i]) && ! (i < kMixInstruments && s.mixer.instrumentChain (i)); }
    // is its pitch moved as it plays (its TABLE, modulation)? then how long the sample lasts can't be told
    bool ringsOn (const Song& k, int lane)
    {
        const auto& in = k.instruments[(size_t) lane]; if (in.table.used()) return true; bool moved = false;
        auto pitch = [&] (const ModRoute& r) { moved = moved || (r.valid() && ! (r.target == kModInstStripBase + lane && (r.param < kModInstStripGains || ! in.volEnv.on)) && r.target != kModEqInstBase + lane && ! (r.target >= 0 && r.target < kTotalSlots)); };
        if (const auto* b = in.bank.get()) for (const auto& m : b->src) if (m.on()) for (const auto& r : m.route) pitch (r);
        return moved;
    }
    // no note on it anywhere, in the lines past a block's end neither
    bool columnEmpty (const Song& s, int t) { for (const auto& b : s.blocks) for (const auto& r : b.rows) if (! r[(size_t) t].isEmpty()) return false; return true; }
    // commands that act on their own hit alone and leave the next drum on the track as it would be; and whether the hit may ring longer than its sample says
    bool staysOnItsHit (uint8_t cmd) { return cmd == 0xC || cmd == 0x9; }
    // instrument `from` of another song, with its inserts and MACROs, into `slot` of this one: a copy that moves only itself
    void takeInstrument (Song& to, int slot, const Song& src, int from)
    {
        to.instruments[(size_t) slot] = src.instruments[(size_t) from];
        if (slot < kMixInstruments && from < kMixInstruments)
        {
            for (int k = 0; k < kInstInserts; ++k) to.mixer.inst[slot][k] = src.mixer.inst[from][k];
            for (int k = 0; k < kInstMacros; ++k) to.mixer.instMacro[slot][k] = src.mixer.instMacro[from][k];
        }
        // (the same number on both sides: as if it came from another, so what it moved outside itself doesn't come along)
        auto& in = to.instruments[(size_t) slot]; adoptInstrument (to, slot, from != slot ? from : -1);
        if (from == slot)
        {
            auto own = [&] (int t) { return t == kModInstStripBase + slot || t == kModEqInstBase + slot || t == kAutoInstrumentBase + slot || (t >= 0 && t < kTotalSlots && isInstrumentSlot (t) && instrumentOfSlot (t) == slot) || (t >= kModModBase && t < kModModBase + kBankSources) || (t >= kInstMacroBase + slot * kInstMacros && t < kInstMacroBase + (slot + 1) * kInstMacros); };
            if (auto* b = in.bank.get()) for (auto& m : b->src) for (auto& r : m.route) if (r.valid() && ! own (r.target)) r = ModRoute {};
            if (slot < kMixInstruments) for (auto& m : to.mixer.instMacro[slot]) for (auto& r : m.route) if (r.valid() && ! own (r.target)) r = ModRoute {};
            in.layerFrom = in.layerTrack = -1;
        }
    }
}

bool copyInstrumentToLane (const Song& s, int instrument, DrumKit& k, int lane)
{
    if (instrument < 0 || instrument >= kMaxInstruments || lane < 0 || lane >= kDrumLanes) return false;
    const auto& from = s.instruments[(size_t) instrument]; if (! from.hasData() || from.isPlugin()) return false;
    takeInstrument (k.song, lane, s, instrument); const auto made = k.song.instruments[(size_t) lane]; k.setLane (lane, made, from.name); return true;
}

std::function<bool (const Song&, int, const Song&)>& drumInstrumentTwin() { static std::function<bool (const Song&, int, const Song&)> f; return f; }

static DrumExportPlan planOn (const Song& s, const DrumExportAsk& a, const std::vector<int>* known)
{
    DrumExportPlan p; auto no = [&] (std::string w) { p.why.push_back (std::move (w)); };
    if (! drumLabAt (s, a.instrument) || a.pattern < 0 || a.pattern >= kDrumPatterns || a.block < 0 || a.block >= (int) s.blocks.size()) { no ("NO SUCH PATTERN"); return p; }
    const auto& kit = *s.instruments[(size_t) a.instrument].kit.get(); const auto& pt = kit.pattern[(size_t) a.pattern]; const auto& blk = s.blocks[(size_t) a.block];
    p.lines = pt.lines(); const int speed = std::max (1, s.speed);
    for (int l = 0; l < kDrumLanes; ++l) if (pt.hitsIn (l) > 0)
    {
        if (! kit.laneUsed (l)) continue;                // (steps without a sample make no sound)
        if (! kit.heard (l)) { p.muted.push_back (l); continue; }
        p.lanes.push_back (l); p.names.push_back (kit.song.instruments[(size_t) l].name);
    }
    const int need = (int) p.lanes.size(); if (need == 0) { no (p.muted.empty() ? "THE PATTERN HAS NO HITS WITH A SAMPLE" : "EVERY LANE WITH HITS IS MUTED"); return p; }
    // where: room for all of it, or nothing
    const auto named = instrumentsSpokenFor (s);
    // (PW.12) exported before, and neither changed since: that instrument again, not another copy. Never one that something outside it moves, or with a plug-in in it (its state isn't known here)
    std::vector<int> twin ((size_t) need, -1);
    if (const auto& same = drumInstrumentTwin(); same) for (int k = 0; k < need; ++k)
    {
        const int lane = p.lanes[(size_t) k]; const auto& li = kit.song.instruments[(size_t) lane]; std::unique_ptr<Song> as; bool plug = false; for (const auto& f : kit.song.mixer.inst[lane]) plug = plug || f.type == FxType::Plugin; if (plug) continue;
        for (int i = 0; i < kMaxInstruments && twin[(size_t) k] < 0; ++i)
        {
            const auto& x = s.instruments[(size_t) i]; if (x.isPlugin() || x.name != li.name || x.rate != li.rate || x.data.size() != li.data.size() || x.data != li.data || x.dataR != li.dataR || std::find (twin.begin(), twin.end(), i) != twin.end() || instrumentMovedFromOutside (s, i)) continue;
            as = std::make_unique<Song>(); takeInstrument (*as, i, kit.song, lane);
            if (same (s, i, *as)) twin[(size_t) k] = i;
        }
        p.reused += twin[(size_t) k] >= 0;
    }
    std::vector<int> fresh0; const int wanted = need - p.reused;
    for (int i = 0; i < kMaxInstruments; ++i) if (instrumentFree (s, i)) { if (named >> i & 1) { ++p.setUpInstruments; continue; } ++p.freeInstruments; if ((int) fresh0.size() < wanted) fresh0.push_back (i); }
    if (p.freeInstruments >= wanted) for (int k = 0, f = 0; k < need; ++k) p.instruments.push_back (twin[(size_t) k] >= 0 ? twin[(size_t) k] : fresh0[(size_t) f++]);
    p.twin = twin;
    if (p.freeInstruments < wanted) { p.needsInstruments = true; no (std::to_string (wanted) + " INSTRUMENTS NEEDED, " + std::to_string (p.freeInstruments) + " FREE" + (p.setUpInstruments > 0 ? " (" + std::to_string (p.setUpInstruments) + " MORE LOOK EMPTY, BUT THE SONG USES THEIR NUMBERS)" : "")); }
    if (a.line < 0 || a.line + p.lines > blk.lines)
    {
        if (a.lengthenBlock && a.line >= 0 && a.line + p.lines <= kMaxLines) { p.newLines = a.line + p.lines; bool old = false; for (int l = blk.lines; l < std::min (p.newLines, (int) blk.rows.size()); ++l) for (const auto& c : blk.rows[(size_t) l]) old = old || ! c.isEmpty(); if (old) no ("BLOCK " + std::to_string (a.block) + " HAS OLD NOTES PAST ITS END, WHICH A LONGER BLOCK WOULD PLAY"); }
        else { p.needsLines = a.line >= 0 && a.line + p.lines <= kMaxLines; no ("THE PATTERN IS " + std::to_string (p.lines) + " LINES LONG; BLOCK " + std::to_string (a.block) + " HAS " + std::to_string (std::max (0, blk.lines - a.line)) + " FROM THERE"); }
    }
    const int nt = std::clamp (s.numTracks, 1, kMaxTracks);
    auto clear = [&] (int t) { for (int l = a.line; l < std::min (a.line + p.lines, kMaxLines); ++l) if (l >= 0 && ! blk.at (l, t).isEmpty()) return false; return true; };
    if (a.how == DrumExport::SeparateTracks)
    {
        for (int t = 0; t < nt; ++t) if (columnEmpty (s, t)) { if (trackSpokenFor (s, t)) { ++p.setUpTracks; continue; } ++p.freeTracks; if ((int) p.tracks.size() < need) p.tracks.push_back (t); }
        if (p.freeTracks < need)
        {
            // (tracks past the last: one with settings left on it is passed over; one with old notes stops there - they would sound)
            const int more = need - p.freeTracks; std::vector<int> fresh; for (int t = nt; t < kMaxTracks && (int) fresh.size() < more && columnEmpty (s, t); ++t) if (! trackSpokenFor (s, t)) fresh.push_back (t);
            const bool room = (int) fresh.size() == more; const std::string kept = p.setUpTracks > 0 ? " (" + std::to_string (p.setUpTracks) + " MORE HAVE NO NOTES, BUT ARE SET UP OR USED: LEFT ALONE)" : "";
            if (a.addTracks && room) { p.tracks.insert (p.tracks.end(), fresh.begin(), fresh.end()); p.newTracks = fresh.back() + 1; }
            else { p.needsTracks = room; no (std::to_string (need) + " TRACKS NEEDED, " + std::to_string (p.freeTracks) + " FREE" + (room ? "" : " AND ROOM FOR " + std::to_string (fresh.size()) + " MORE") + kept); }
        }
    }
    else
    {
        if (a.track < 0 || a.track >= nt) no ("NO SUCH TRACK"); else if (! clear (a.track)) no ("TRACK " + std::to_string (a.track + 1) + " HAS NOTES OR COMMANDS THERE");
        else if (trackListenedTo (s, a.track)) { p.notFaithful = true; no ("SOMETHING FOLLOWS TRACK " + std::to_string (a.track + 1) + "'S NOTES (A LAYER OR A MODULATOR): IT WOULD ANSWER EVERY HIT, NOT THE PATTERN'S ONE NOTE"); }
        p.freeTracks = 1; p.tracks.assign ((size_t) need, a.track);
    }
    // what each line says as a cell
    auto rolledBank = [&] (int lane) { const auto* b = kit.song.instruments[(size_t) lane].bank.get(); if (b != nullptr) for (const auto& m : b->src) { bool used = false; for (const auto& r : m.route) used = used || r.valid(); if (used && (m.source == ModSource::Env || m.x.trig == ModTrig::Track || m.x.trig == ModTrig::Instrument)) return true; } return false; };
    p.cells.assign ((size_t) (p.lines * need), { 0, Cell {} }); std::vector<std::string> odd;
    auto unfaithful = [&] (const std::string& w) { p.notFaithful = true; if (std::find (odd.begin(), odd.end(), w) == odd.end() && odd.size() < 6) { odd.push_back (w); no (w); } };
    const double lineSeconds = 2.5 / std::clamp (s.tempo, 32, 255) * speed;
    struct Hit { bool on = false, own = false, safe = true; double start = 0, until = 0; std::string close; }; std::vector<Hit> hit ((size_t) (p.lines * need));
    for (int l = 0; l < p.lines; ++l) for (int k = 0; k < need; ++k)
    {
        const int lane = p.lanes[(size_t) k]; StepTiming t; const int from = DrumKit::hitsInLine (pt, lane, l, t); if (from < 0) continue;
        const auto& st = pt.at (lane, from); const auto& ins = kit.song.instruments[(size_t) lane]; Cell c; std::string why; const std::string at = "STEP " + std::to_string (l + 1) + ", " + p.names[(size_t) k];
        // (the song's GROOVE there: for a step of the lab, and for a note on the track it goes to)
        auto late = [&] (int track) { const double g = s.grooveKind != 0 && track >= 0 ? grooveOffset ((GrooveKind) s.grooveKind, s.grooveAmount, a.line + l, track) : 0.0; return g > 0.004 ? g : 0.0; };
        const bool own = t.late > 0 && ! (t.gap > 0); const double gl = s.drumLabGroove && ! own ? late (lane) : 0.0, gt = own ? 0.0 : late (known != nullptr ? (*known)[(size_t) k] : (size_t) k < p.tracks.size() ? p.tracks[(size_t) k] : a.track);
        const auto how = drumStepCell (st, lane, ins, lineSeconds * 48000.0, speed, c, why, s.noteTimingLegacy, &t, gl, gt, s.lateLevelLegacy);
        if (how == DrumCell::No) { unfaithful (at + ": " + why); continue; }
        c.instr = (size_t) k < p.instruments.size() ? (uint8_t) (p.instruments[(size_t) k] + 1) : c.instr; p.cells[(size_t) (l * need + k)] = { k, c };
        auto& h = hit[(size_t) (l * need + k)]; h.on = true; h.own = st.cmd != 0 || st.param != 0; h.safe = staysOnItsHit (st.cmd);
        const double first = gl > 0 ? gl + (t.gap > 0 ? t.first : 0.0) * (1.0 - gl) : t.gap > 0 ? t.first : (double) t.late / speed, last = t.gap > 0 ? t.first + (t.hits - 1) * t.gap : t.hits > 1 ? first + (1.0 - first) * (t.hits - 1.0) / t.hits : first;
        h.start = (l + first) * lineSeconds; h.until = ringsOn (kit.song, lane) ? 1e9 : (l + last) * lineSeconds + drumSoundSeconds (ins, st.pitch);
        if (how == DrumCell::Close) h.close = why; else if (t.hits > 1 && rolledBank (lane)) h.close = "A ROLL (E9x) DOESN'T START THE LANE'S MODULATION AGAIN";
        if (h.close.empty()) continue;
        ++p.close; if (std::find (p.notes.begin(), p.notes.end(), h.close) == p.notes.end()) p.notes.push_back (h.close);
    }
    // may these lanes (as many as there are) share one track and sound just as they do now? Each reason why not is said; false at the first when nobody listens
    auto shares = [&] (const std::vector<int>& ks, int track, const std::function<void (const std::string&)>& say)
    {
        bool ok = true; auto bad = [&] (const std::string& w) { ok = false; if (say) say (w); }; int lastLane = -1, firstLane = -1; double until = 0, firstStart = 0;
        for (int l = 0; l < p.lines && (ok || say); ++l)
        {
            int here = 0;
            for (int k : ks)
            {
                const auto& h = hit[(size_t) (l * need + k)]; if (! h.on) continue; const std::string step = "STEP " + std::to_string (l + 1);
                if (++here > 1) bad (step + ": HITS AT THE SAME MOMENT (" + p.names[(size_t) lastLane] + " AND " + p.names[(size_t) k] + ")");
                if (lastLane >= 0 && lastLane != k && until > h.start + 1e-4) bad (step + ": " + p.names[(size_t) k] + " WOULD CUT " + p.names[(size_t) lastLane] + " SHORT");
                if (firstLane < 0) { firstLane = k; firstStart = h.start; }
                lastLane = k; until = h.until;
                if (ks.size() > 1 && h.own && ! h.safe) bad (step + ", " + p.names[(size_t) k] + ": ITS COMMAND WOULD REACH THE NEXT DRUM ON THE TRACK");
                if (! h.close.empty() && (ks.size() > 1 || a.how == DrumExport::SingleTrack)) bad (step + ", " + p.names[(size_t) k] + ": " + h.close);
            }
        }
        if (firstLane >= 0 && lastLane != firstLane && until > p.lines * lineSeconds + firstStart + 1e-4) bad ("ROUND AGAIN: " + p.names[(size_t) firstLane] + " WOULD CUT " + p.names[(size_t) lastLane] + " SHORT");
        // (its last sound against the next note already on the track)
        if (track >= 0 && track < nt && a.line >= 0) for (int l = a.line + p.lines; l < blk.lines; ++l) if (! blk.at (l, track).isEmpty()) { if (until > (l - a.line) * lineSeconds + 1e-4) bad ("LINE " + std::to_string (l) + ": THE NEXT NOTE ON THE TRACK WOULD CUT THE LAST DRUM SHORT"); break; }
        return ok;
    };
    std::vector<int> every ((size_t) need); for (int k = 0; k < need; ++k) every[(size_t) k] = k;
    if (a.how == DrumExport::SingleTrack) shares (every, a.track, unfaithful);
    if (a.how == DrumExport::KickSnare)
    {
        // kick and snare: the track picked, or nothing. The rest: first on a track of theirs that they share without a sound changed, else on another
        std::vector<int> main; std::vector<std::vector<int>> group; std::vector<int> at;
        for (int k = 0; k < need; ++k) { const int lane = p.lanes[(size_t) k]; p.roles.push_back (kit.roleOf (lane)); p.guessed.push_back (kit.role[(size_t) lane] == DrumRole::FromName); if (p.roles.back() != DrumRole::Percussion) main.push_back (k); }
        if (main.empty()) no ("NO LANE WITH HITS IS A KICK OR A SNARE: SAY WHICH IS WHICH WITH THE LANE'S ROLE KEY");
        shares (main, a.track, unfaithful);
        // (the tracks after the picked one with nothing there and nothing set up on them; then new ones)
        const auto usable = [&] (int t) { return t < nt ? clear (t) && ! trackSetUp (s, t) : columnEmpty (s, t) && ! trackSetUp (s, t); };
        std::vector<int> next; int passed = 0; for (int t = std::max (0, a.track + 1); t < kMaxTracks; ++t) { if (usable (t)) next.push_back (t); else if (t >= nt && ! columnEmpty (s, t)) break; else ++passed; }
        for (int k = 0; k < need; ++k)
        {
            if (p.roles[(size_t) k] != DrumRole::Percussion) continue; bool put = false;
            for (size_t g = 0; g < group.size() && ! put; ++g) { auto with = group[g]; with.push_back (k); std::sort (with.begin(), with.end()); if (shares (with, at[g], {})) { group[g] = with; put = true; } }
            for (size_t n = group.size(); n < next.size() && ! put; ++n) { if (! shares ({ k }, next[n], {})) { next.erase (next.begin() + (long) n); --n; ++passed; continue; } group.push_back ({ k }); at.push_back (next[n]); put = true; }
            if (! put) { group.push_back ({ k }); at.push_back (-1); }
        }
        int lacking = 0, most = nt; for (size_t g = 0; g < group.size(); ++g) { if (at[g] < 0) { ++lacking; continue; } most = std::max (most, at[g] + 1); for (int k : group[g]) p.tracks[(size_t) k] = at[g]; }
        if (lacking > 0) no ("NO ROOM: " + std::to_string (lacking) + (lacking == 1 ? " MORE TRACK" : " MORE TRACKS") + " NEEDED AFTER TRACK " + std::to_string (a.track + 1));
        else if (most > nt) { if (a.addTracks) p.newTracks = most; else { p.needsTracks = true; no ("THE OTHER DRUMS NEED " + std::to_string (group.size()) + (group.size() == 1 ? " TRACK" : " TRACKS") + " AFTER TRACK " + std::to_string (a.track + 1) + ": THE SONG WOULD GO TO " + std::to_string (most) + " TRACKS" + (passed > 0 ? " (TRACKS WITH NOTES THERE OR SET UP ARE LEFT ALONE)" : "")); } }
        p.freeTracks = (int) next.size() + 1;
    }
    { auto t = p.tracks; std::sort (t.begin(), t.end()); p.tracksUsed = (int) (std::unique (t.begin(), t.end()) - t.begin()); }
    // (the instrument the kit is in has a strip and modulation of its own, over all of it: that isn't in any lane)
    {
        const auto& lab = s.instruments[(size_t) a.instrument]; bool own = lab.volume != 64 || lab.outGain() != 1.0f || lab.layered() || instrumentMovedFromOutside (s, a.instrument) || lab.eq.heard() || lab.hasUtility() || (a.instrument < kMixInstruments && s.mixer.instrumentChain (a.instrument));
        if (const auto* b = lab.bank.get()) for (const auto& m : b->src) for (const auto& r : m.route) own = own || (m.on() && r.valid());
        if (own) { p.close += need; p.notes.push_back ("THE LAB'S OWN VOLUME, EQ, EFFECTS AND MODULATION STAY IN THE LAB"); }
    }
    if (a.how == DrumExport::SingleTrack) { if (p.close > 0) for (const auto& w : p.notes) unfaithful (w); }   // (nothing "nearly the same" on one track, agreed to or not)
    else if (p.close > 0 && ! a.allowClose) no (std::to_string (p.close) + (p.close == 1 ? " HIT WOULD" : " HITS WOULD") + " SOUND A LITTLE DIFFERENT");
    p.ok = p.why.empty(); return p;
}

DrumExportPlan planDrumExport (const Song& s, const DrumExportAsk& a)
{
    auto p = planOn (s, a, nullptr);
    // (KICK + SNARE finds the percussion's tracks last, and some GROOVEs are different on each track: planned again for the tracks it found)
    if (a.how == DrumExport::KickSnare && s.grooveKind != 0 && ! p.tracks.empty())
    {
        const auto at = p.tracks; p = planOn (s, a, &at);
        if (p.ok && p.tracks != at) { p.ok = false; p.notFaithful = true; p.why.push_back ("THE SONG'S GROOVE IS DIFFERENT ON EACH TRACK: USE EACH LANE ITS OWN TRACK"); }
    }
    return p;
}

bool applyDrumExport (Song& s, const DrumExportAsk& a, const DrumExportPlan& plan)
{
    const auto p = planDrumExport (s, a);
    if (! p.ok || p.tracks != plan.tracks || p.instruments != plan.instruments || p.lanes != plan.lanes || p.lines != plan.lines) return false;
    const auto kit = std::make_unique<DrumKit> (*s.instruments[(size_t) a.instrument].kit.get()); auto& b = s.blocks[(size_t) a.block];
    for (size_t k = 0; k < p.lanes.size(); ++k) if (p.twin[k] < 0) takeInstrument (s, p.instruments[k], kit->song, p.lanes[k]);
    if (p.newTracks > 0) s.numTracks = p.newTracks;
    if (p.newLines > 0) b.lines = p.newLines;
    for (int l = 0; l < p.lines; ++l) for (int k = 0; k < (int) p.lanes.size(); ++k) if (const auto* c = p.cellAt (k, l)) b.at (a.line + l, p.tracks[(size_t) k]) = *c;
    return true;
}

DrumBounce drumBounceSong (const Song& s, int instrument, int pattern, uint16_t lanes)
{
    DrumBounce b; if (! drumLabAt (s, instrument) || pattern < 0 || pattern >= kDrumPatterns) return b;
    b.song = std::make_unique<Song>(); auto& t = *b.song; t.numTracks = 1; t.tempo = s.tempo; t.speed = s.speed; t.drumLabGroove = s.drumLabGroove; if (s.drumLabGroove) { t.grooveKind = s.grooveKind; t.grooveAmount = s.grooveAmount; } t.instruments[(size_t) instrument] = s.instruments[(size_t) instrument];
    if (instrument < kMixInstruments) for (int k = 0; k < kInstInserts; ++k) t.mixer.inst[instrument][k] = s.mixer.inst[instrument][k];
    auto& kit = *t.instruments[(size_t) instrument].kit.get(); if (lanes != 0) { kit.solo = lanes; kit.mute = 0; }
    t.blocks.assign (1, Block {}); auto& blk = t.blocks[0]; blk.lines = kit.pattern[(size_t) pattern].lines(); blk.at (0, 0).note = (uint8_t) (37 + pattern); blk.at (0, 0).instr = (uint8_t) (instrument + 1); t.sequence = { 0 };
    b.range.block = 0; b.range.line0 = 0; b.range.line1 = blk.lines - 1; b.range.track0 = b.range.track1 = 0; b.range.withFx = false; b.range.instrumentFx = true; return b;
}
void trimDrumBounce (BounceResult& r, double rate, int lines, bool keepTails)
{
    const size_t whole = (size_t) std::lround (lines * r.secondsPerLine * rate);
    if (! keepTails || r.left.size() < whole) { r.left.resize (whole, 0.0f); r.right.resize (whole, 0.0f); }
}
void levelDrumStems (std::vector<BounceResult>& v) { size_t n = 0; for (const auto& r : v) n = std::max (n, r.left.size()); for (auto& r : v) { r.left.resize (n, 0.0f); r.right.resize (n, 0.0f); } }
}
