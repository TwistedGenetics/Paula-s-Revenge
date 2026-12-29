// Paula's Revenge - TWISTED DRUM LAB in the song (see DrumLabOps.h)
#include "DrumLabOps.h"
#include "SongOps.h"
#include "FxIdentity.h"
#include <algorithm>
#include <cmath>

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

DrumCell drumStepCell (const DrumStep& st, int lane, const Instrument& in, double lineSamples, int speed, Cell& c, std::string& why, bool legacyTiming)
{
    c = DrumKit::cellFor (st, lane); if (! st.on()) return DrumCell::Exact;
    const bool own = st.cmd != 0 || st.param != 0, full = c.param >= 64; DrumCell how = DrumCell::Exact;
    auto close = [&] (const char* w) { how = DrumCell::Close; why = w; };
    std::vector<std::pair<uint8_t, uint8_t>> want; bool volume = ! full;   // (full: what a note has without Cxx)
    if (st.hits > 1)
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

DrumExportPlan planDrumExport (const Song& s, const DrumExportAsk& a)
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
    for (int i = 0; i < kMaxInstruments; ++i) if (instrumentFree (s, i)) { if (named >> i & 1) { ++p.setUpInstruments; continue; } ++p.freeInstruments; if ((int) p.instruments.size() < need) p.instruments.push_back (i); }
    if (p.freeInstruments < need) { p.needsInstruments = true; no (std::to_string (need) + " INSTRUMENTS NEEDED, " + std::to_string (p.freeInstruments) + " FREE" + (p.setUpInstruments > 0 ? " (" + std::to_string (p.setUpInstruments) + " MORE LOOK EMPTY, BUT THE SONG USES THEIR NUMBERS)" : "")); }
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
    // what each step says as a cell
    auto rolledBank = [&] (int lane) { const auto* b = kit.song.instruments[(size_t) lane].bank.get(); if (b != nullptr) for (const auto& m : b->src) { bool used = false; for (const auto& r : m.route) used = used || r.valid(); if (used && (m.source == ModSource::Env || m.x.trig == ModTrig::Track || m.x.trig == ModTrig::Instrument)) return true; } return false; };
    p.cells.assign ((size_t) (p.lines * need), { 0, Cell {} }); std::vector<std::string> odd;
    auto unfaithful = [&] (const std::string& w) { p.notFaithful = true; if (std::find (odd.begin(), odd.end(), w) == odd.end() && odd.size() < 6) { odd.push_back (w); no (w); } };
    const double lineSeconds = 2.5 / std::clamp (s.tempo, 32, 255) * speed; int lastLane = -1, lastLine = 0, firstLane = -1, firstLine = 0; double until = 0;
    for (int l = 0; l < p.lines; ++l)
    {
        int here = 0;
        for (int k = 0; k < need; ++k)
        {
            const auto& st = pt.at (p.lanes[(size_t) k], l); Cell c; std::string why; const std::string at = "STEP " + std::to_string (l + 1) + ", " + p.names[(size_t) k];
            const auto how = drumStepCell (st, p.lanes[(size_t) k], kit.song.instruments[(size_t) p.lanes[(size_t) k]], lineSeconds * 48000.0, speed, c, why, s.noteTimingLegacy);
            if (how == DrumCell::No) { unfaithful (at + ": " + why); continue; }
            if (how == DrumCell::Close && a.how == DrumExport::SingleTrack) { unfaithful (at + ": " + why); continue; }
            if (how == DrumCell::Close) { ++p.close; if (std::find (p.notes.begin(), p.notes.end(), why) == p.notes.end()) p.notes.push_back (why); }
            if (! st.on()) continue;
            if (st.hits > 1 && how == DrumCell::Exact && rolledBank (p.lanes[(size_t) k])) { ++p.close; const std::string w = "A ROLL (E9x) DOESN'T START THE LANE'S MODULATION AGAIN"; if (std::find (p.notes.begin(), p.notes.end(), w) == p.notes.end()) p.notes.push_back (w); }
            c.instr = (size_t) k < p.instruments.size() ? (uint8_t) (p.instruments[(size_t) k] + 1) : c.instr; p.cells[(size_t) (l * need + k)] = { k, c };
            if (a.how != DrumExport::SingleTrack) continue;
            if (++here > 1) unfaithful ("STEP " + std::to_string (l + 1) + ": HITS AT THE SAME MOMENT");
            const double start = (l + (double) st.late / speed) * lineSeconds;
            if (lastLane >= 0 && lastLane != k && until > start + 1e-4) unfaithful ("STEP " + std::to_string (l + 1) + ": " + p.names[(size_t) k] + " WOULD CUT " + p.names[(size_t) lastLane] + " SHORT");
            if (firstLane < 0) { firstLane = k; firstLine = l; }
            lastLane = k; lastLine = l; until = (l + (st.hits > 1 ? (st.hits - 1.0) / st.hits : (double) st.late / speed)) * lineSeconds + drumSoundSeconds (kit.song.instruments[(size_t) p.lanes[(size_t) k]], st.pitch);
            if (ringsOn (kit.song, p.lanes[(size_t) k])) until = 1e9;
            if (need > 1 && (st.cmd != 0 || st.param != 0) && ! staysOnItsHit (st.cmd)) unfaithful (at + ": ITS COMMAND WOULD REACH THE NEXT DRUM ON THE TRACK");
        }
    }
    (void) lastLine;
    if (a.how == DrumExport::SingleTrack && firstLane >= 0 && lastLane != firstLane && until > (p.lines + firstLine) * lineSeconds + 1e-4) unfaithful ("ROUND AGAIN: " + p.names[(size_t) firstLane] + " WOULD CUT " + p.names[(size_t) lastLane] + " SHORT");
    // (the instrument the kit is in has a strip and modulation of its own, over all of it: that isn't in any lane)
    {
        const auto& lab = s.instruments[(size_t) a.instrument]; bool own = lab.volume != 64 || lab.outGain() != 1.0f || lab.layered() || instrumentMovedFromOutside (s, a.instrument) || lab.eq.heard() || lab.hasUtility() || (a.instrument < kMixInstruments && s.mixer.instrumentChain (a.instrument));
        if (const auto* b = lab.bank.get()) for (const auto& m : b->src) for (const auto& r : m.route) own = own || (m.on() && r.valid());
        if (own) { p.close += need; p.notes.push_back ("THE LAB'S OWN VOLUME, EQ, EFFECTS AND MODULATION STAY IN THE LAB"); }
    }
    if (a.how == DrumExport::SingleTrack)
    {
        // (its last sound against the next note already on the track; and nothing "nearly the same" on one track, agreed to or not)
        if (a.track >= 0 && a.track < nt && a.line >= 0) for (int l = a.line + p.lines; l < blk.lines; ++l) if (! blk.at (l, a.track).isEmpty()) { if (until > (l - a.line) * lineSeconds + 1e-4) unfaithful ("LINE " + std::to_string (l) + ": THE NEXT NOTE ON THE TRACK WOULD CUT THE LAST DRUM SHORT"); break; }
        if (p.close > 0) for (const auto& w : p.notes) unfaithful (w);
    }
    else if (p.close > 0 && ! a.allowClose) no (std::to_string (p.close) + (p.close == 1 ? " HIT WOULD" : " HITS WOULD") + " SOUND A LITTLE DIFFERENT");
    p.ok = p.why.empty(); return p;
}

bool applyDrumExport (Song& s, const DrumExportAsk& a, const DrumExportPlan& plan)
{
    const auto p = planDrumExport (s, a);
    if (! p.ok || p.tracks != plan.tracks || p.instruments != plan.instruments || p.lanes != plan.lanes || p.lines != plan.lines) return false;
    const auto kit = std::make_unique<DrumKit> (*s.instruments[(size_t) a.instrument].kit.get()); auto& b = s.blocks[(size_t) a.block];
    for (size_t k = 0; k < p.lanes.size(); ++k) takeInstrument (s, p.instruments[k], kit->song, p.lanes[k]);
    if (p.newTracks > 0) s.numTracks = p.newTracks;
    if (p.newLines > 0) b.lines = p.newLines;
    for (int l = 0; l < p.lines; ++l) for (int k = 0; k < (int) p.lanes.size(); ++k) if (const auto* c = p.cellAt (k, l)) b.at (a.line + l, p.tracks[(size_t) k]) = *c;
    return true;
}

DrumBounce drumBounceSong (const Song& s, int instrument, int pattern, uint16_t lanes)
{
    DrumBounce b; if (! drumLabAt (s, instrument) || pattern < 0 || pattern >= kDrumPatterns) return b;
    b.song = std::make_unique<Song>(); auto& t = *b.song; t.numTracks = 1; t.tempo = s.tempo; t.speed = s.speed; t.instruments[(size_t) instrument] = s.instruments[(size_t) instrument];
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
