// Paula's Revenge - (PW.20, 1 January 2027) LIVE DRUM LAYERS: when they start, how they follow their hit, ALIGN, what they go through, and what they leave alone
#include <JuceHeader.h>
#include "../Source/SongFile.h"
#include "../Source/engine/BreakLab.h"
#include "../Source/engine/Commands.h"
#include "../Source/engine/DrumLayers.h"
#include <random>
namespace
{
using namespace prv;
int bad = 0, count = 0; juce::StringArray wrong;
void check (const char* what) { ++count; if (! wrong.isEmpty()) ++bad; std::printf ("%s %s%s\n", wrong.isEmpty() ? "PASS" : "FAIL", what, wrong.isEmpty() ? "" : (" - WRONG: " + wrong.joinIntoString ("; ")).toRawUTF8()); wrong.clear(); }
void say (bool ok, const juce::String& what) { if (! ok) wrong.add (what); }
constexpr int kRate = 44100, kSlice = 6000, kSlices = 8;
const HitKind kKinds[kSlices] = { HitKind::Kick, HitKind::Hat, HitKind::Snare, HitKind::Hat, HitKind::Kick, HitKind::Kick, HitKind::Snare, HitKind::Hat };
std::shared_ptr<Instrument> shot (int frames, int level, double rate = kRate) { auto s = std::make_shared<Instrument>(); s->data.assign ((size_t) frames, (int16_t) level); s->rate = s->natRate = rate; s->name = "SHOT"; return s; }
// a break of 8 slices, C-3 upwards. tick: a single full sample at each slice's start (the hit as the break itself would sound it)
Instrument breakOf (int tick) { Instrument in; in.name = "BREAK"; in.data.assign (kSlice * kSlices, 0); in.rate = in.natRate = kRate; for (int i = 0; i < kSlices; ++i) { in.slices.push_back (i * kSlice); if (tick != 0) for (int k = 0; k < 4; ++k) in.data[(size_t) (i * kSlice + k)] = (int16_t) tick; } in.sliceKeys = true; in.amigaPan = false; in.pan = 128; return in; }
BreakLayers layersOf (std::shared_ptr<Instrument> s, std::initializer_list<int> slots) { BreakLayers l; for (int k : slots) { l.slot[(size_t) k].sample = s; l.slot[(size_t) k].volume = 0.0f; } for (int i = 0; i < kSlices; ++i) l.hits.push_back ({ (double) i / kSlices, kKinds[i] }); return l; }
std::unique_ptr<Song> songOf (Instrument in) { auto s = std::make_unique<Song>(); s->instruments[0] = std::move (in); s->numTracks = 4; s->speed = 6; s->tempo = 125; s->blocks.resize (1); s->blocks[0] = Block {}; s->blocks[0].lines = 64; s->sequence = { 0 }; s->noteTimingLegacy = false; return s; }
struct Out { std::vector<float> l, r; };
std::unique_ptr<Player> playerOf (const Song& s, PaulaOptions::Model m = PaulaOptions::Model::Clean, bool raw = true, int rate = kRate) { auto p = std::make_unique<Player>(); p->options.model = m; if (raw) { p->options.zeroOrderHold = false; p->options.eightBit = false; } p->setSampleRate (rate); p->setSong (&s); return p; }
void more (Player& p, Out& o, int n, int block = 256) { const size_t at = o.l.size(); o.l.resize (at + (size_t) n); o.r.resize (at + (size_t) n); for (int i = 0; i < n; i += block) p.render (o.l.data() + at + i, o.r.data() + at + i, std::min (block, n - i)); }
Out play (const Song& s, int n, int block = 256, PaulaOptions::Model m = PaulaOptions::Model::Clean, bool raw = true) { auto p = playerOf (s, m, raw); p->playBlock (0, 0); Out o; more (*p, o, n, block); return o; }
std::vector<int> onsets (const std::vector<float>& x, float over = 0.02f) { std::vector<int> v; for (int i = 0; i < (int) x.size(); ++i) if (std::abs (x[(size_t) i]) > over && (i == 0 || std::abs (x[(size_t) i - 1]) <= over)) v.push_back (i); return v; }
juce::String list (const std::vector<int>& v) { juce::String s; for (size_t i = 0; i < v.size() && i < 12; ++i) s << v[i] << " "; return s; }
void note (Song& s, int line, int slice, uint8_t c = 0, uint8_t p = 0, uint8_t c2 = 0, uint8_t p2 = 0) { auto& x = s.blocks[0].at (line, 0); x.note = (uint8_t) noteForSlice (slice, kSlices); x.instr = 1; x.cmd = c; x.param = p; x.cmd2 = c2; x.param2 = p2; }
double peakIn (const std::vector<float>& x, int a, int b) { double m = 0; for (int i = std::max (0, a); i < std::min (b, (int) x.size()); ++i) m = std::max (m, (double) std::abs (x[(size_t) i])); return m; }
}
int main()
{
    std::setvbuf (stdout, nullptr, _IONBF, 0);
    const auto E = [] (int x, int y) { return (uint8_t) (x << 4 | y); };
    // every way a hit can start: the layer starts on the very sample the break's own first sample is heard on
    {
        struct Case { const char* name; std::function<void (Song&)> set; }; const std::vector<Case> cases {
            { "notes", [] (Song& s) { for (int l = 0; l < 16; l += 2) note (s, l, l % 8 == 0 ? 0 : l % 8 == 4 ? 2 : 5); } },
            { "Mxx later and earlier", [] (Song& s) { for (int l = 1; l < 16; l += 2) note (s, l, 0, cmdLetter ('M'), (uint8_t) (l % 4 == 1 ? 0x25 : 0xA3)); } },
            { "EDx and E9x", [&] (Song& s) { note (s, 0, 0, 0xE, E (13, 3)); note (s, 2, 2, 0xE, E (9, 2)); note (s, 4, 4, 0xE, E (9, 1)); note (s, 6, 6); } },
            { "Rxy rolls", [] (Song& s) { note (s, 0, 2, cmdLetter ('R'), 0x02); note (s, 4, 0, cmdLetter ('R'), 0x01); } },
            { "Sxx", [] (Song& s) { s.instruments[0].sliceKeys = false; for (int l = 0; l < 16; l += 4) { note (s, l, 0, cmdLetter ('S'), (uint8_t) (l / 2)); } } },
            { "tempo and speed", [] (Song& s) { note (s, 0, 0, 0xF, 0xA3); note (s, 3, 2, 0xF, 0x05); note (s, 5, 4); note (s, 9, 6); } } };
        for (const auto& c : cases)
        {
            auto a = songOf (breakOf (20000)), b = songOf (breakOf (0)); setLayers (b->instruments[0], layersOf (shot (4, 20000), { 0, 2 })); c.set (*a); c.set (*b);
            // only kicks and snares have a layer: in `a` the others are silent
            for (int i = 0; i < kSlices; ++i) if (kKinds[i] == HitKind::Hat) for (int k = 0; k < 4; ++k) a->instruments[0].data[(size_t) (i * kSlice + k)] = 0;
            for (int blk : { 256, 37 }) { const auto x = onsets (play (*a, 130000, blk).l), y = onsets (play (*b, 130000, blk).l); say (x.size() >= 4 && x == y, juce::String (c.name) + " (" + juce::String (blk) + "): break " + list (x) + " layer " + list (y)); }
        }
        check ("a layer starts on the same sample as its hit: notes, Mxx, EDx, E9x, Rxy, Sxx, tempo changes, any buffer");
        // a key
        auto b = songOf (breakOf (0)); setLayers (b->instruments[0], layersOf (shot (4, 20000), { 0, 2 })); auto a = songOf (breakOf (20000)); for (int kk = 0; kk < 2; ++kk) { std::vector<int> v[2]; int w = 0; for (auto* s : { a.get(), b.get() }) { auto p = playerOf (*s); Out o; more (*p, o, 500); p->jamNoteOn (noteForSlice (kk == 0 ? 0 : 2, 8), 0, 127, -1, -1, false); more (*p, o, 2000); v[w++] = onsets (o.l, 0.01f); } say (v[0].size() == 1 && v[0] == v[1], "key: " + list (v[0]) + "/ " + list (v[1])); }
        check ("... and from the keys");
    }
    // kicks under kicks, snares under snares, nothing under a hat; both of a pair; ON; a hit that is none of the slices
    {
        auto s = songOf (breakOf (0)); auto l = layersOf (shot (4, 16000), { 0, 1, 2, 3 }); l.slot[1].sample = shot (4, 8000); l.slot[3].on = false; setLayers (s->instruments[0], l); for (int i = 0; i < 8; ++i) note (*s, i, i); const auto o = play (*s, 8 * 5292); std::vector<double> p; for (int i = 0; i < 8; ++i) p.push_back (peakIn (o.l, i * 5292, i * 5292 + 40));
        const double one = p[2]; say (one > 0.05 && std::abs (p[0] / one - 1.5) < 0.01 && std::abs (p[4] / one - 1.5) < 0.01 && std::abs (p[6] / one - 1.0) < 0.01 && p[1] + p[3] + p[7] < 1e-9, "levels " + juce::String (p[0]) + " " + juce::String (p[1]) + " " + juce::String (p[2])); check ("KICK 1 and 2 under the kicks, SNARE 1 and 2 under the snares, a slot that is off silent, hats alone");
    }
    // the sum is exact: with no machine and no clipping, break + layers = the break alone + the layers alone
    {
        std::mt19937 g (3); auto noisy = [&] (int n, int amp) { std::vector<int16_t> v; for (int i = 0; i < n; ++i) v.push_back ((int16_t) ((int) (g() % (unsigned) (2 * amp)) - amp)); return v; }; auto sh = shot (3000, 0); sh->data = noisy (3000, 9000); auto br = breakOf (0); br.data = noisy (kSlice * kSlices, 6000); const auto quiet = breakOf (0);
        for (int st = 0; st < 2; ++st) { if (st == 1) { br.dataR = noisy (kSlice * kSlices, 6000); } auto q = quiet; if (st == 1) q.dataR.assign (q.data.size(), 0); auto both = songOf (br), alone = songOf (br), layers = songOf (q); for (auto* s : { both.get(), alone.get(), layers.get() }) { for (int i = 0; i < 12; ++i) note (*s, i, (i * 5) % 8, 0xC, (uint8_t) (20 + i * 3)); if (s != alone.get()) { auto l = layersOf (sh, { 0, 2 }); l.slot[0].pan = -30; l.slot[2].coarse = 3; setLayers (s->instruments[0], l); } }
            const auto a = play (*both, 70000), b = play (*alone, 70000), c = play (*layers, 70000); double worst = 0; for (size_t i = 0; i < a.l.size(); ++i) worst = std::max ({ worst, (double) std::abs (a.l[i] - b.l[i] - c.l[i]), (double) std::abs (a.r[i] - b.r[i] - c.r[i]) }); say (worst < 1e-6, "apart by " + juce::String (worst)); }
        check ("the break itself is untouched: with layers it is the break plus the layers, to the sample, mono and stereo");
    }
    // FOLLOW HIT and FIXED; pitch commands leave the layer's tuning
    {
        auto lev = [&] (bool follow, uint8_t vol) { auto s = songOf (breakOf (0)); auto l = layersOf (shot (3000, 20000), { 0 }); l.slot[0].follow = follow; setLayers (s->instruments[0], l); note (*s, 0, 0, 0xC, vol); return peakIn (play (*s, 2000).l, 0, 900); };
        say (std::abs (lev (true, 32) / lev (true, 64) - 0.5) < 0.001, "FOLLOW HIT"); say (std::abs (lev (false, 32) / lev (false, 64) - 1.0) < 0.001, "FIXED");
        auto length = [&] (uint8_t c, uint8_t p) { auto s = songOf (breakOf (0)); setLayers (s->instruments[0], layersOf (shot (3000, 20000), { 0 })); note (*s, 0, 0, c, p); const auto o = play (*s, 6000); int n = 0; for (float x : o.l) n += std::abs (x) > 0.02f; return n; }; const int n0 = length (0, 0); say (n0 > 2990 && n0 < 3010, "length " + juce::String (n0)); say (length (1, 0x20) == n0 && length (0x0, 0x37) == n0 && length (4, 0x8F) == n0 && length (cmdLetter ('I'), 0x8C) == n0, "a pitch command moved the layer");
        auto tuned = songOf (breakOf (0)); auto l = layersOf (shot (3000, 20000), { 0 }); l.slot[0].coarse = 12; setLayers (tuned->instruments[0], l); note (*tuned, 0, 0); int n = 0; for (float x : play (*tuned, 6000).l) n += std::abs (x) > 0.02f; say (std::abs (n - n0 / 2) < 4, "COARSE +12: " + juce::String (n)); check ("volume commands move a layer that follows its hit, never one that is FIXED; pitch commands never do; COARSE and FINE are its own");
    }
    // ONE SHOT, GATED, the next hit of its own slot, another instrument, OFF, STOP
    {
        auto run = [&] (bool gated, std::function<void (Song&)> set, int n = 30000) { auto s = songOf (breakOf (0)); auto l = layersOf (shot (20000, 20000), { 0, 2 }); for (auto& k : l.slot) { k.gated = gated; k.release = 10; } setLayers (s->instruments[0], l); s->instruments[1] = breakOf (0); note (*s, 0, 0); if (set) set (*s); return play (*s, n); };
        auto lasts = [] (const Out& o) { int e = 0; for (int i = 0; i < (int) o.l.size(); ++i) if (std::abs (o.l[(size_t) i]) > 1e-5f) e = i; return e; };
        say (std::abs (lasts (run (false, {})) - 20000) < 20, "ONE SHOT doesn't play through"); say (std::abs (lasts (run (true, {})) - (kSlice + 441)) < 20, "GATED doesn't end with its slice: " + juce::String (lasts (run (true, {}))));
        auto hat = [] (Song& s) { note (s, 1, 1); }; say (std::abs (lasts (run (false, hat)) - 20000) < 20, "a hat ended a kick's tail"); say (std::abs (lasts (run (true, hat)) - (5292 + 441)) < 20, "GATED goes on under the next hit");
        auto off = [] (Song& s) { s.blocks[0].at (0, 0).note = s.blocks[0].at (0, 0).note; s.blocks[0].at (1, 0).note = kNoteOff; }; say (std::abs (lasts (run (true, off)) - (5292 + 441)) < 20, "GATED after OFF"); say (std::abs (lasts (run (false, off)) - 20000) < 20, "ONE SHOT after OFF");
        auto other = [] (Song& s) { auto& c = s.blocks[0].at (1, 0); c.note = 37; c.instr = 2; }; say (std::abs (lasts (run (false, other)) - (5292 + 441)) < 20, "another instrument took the track: " + juce::String (lasts (run (false, other))));
        // its own slot again: one at a time, the old one let go under the new
        const auto twice = run (false, [] (Song& s) { note (s, 1, 4); }); say (peakIn (twice.l, 5292 + 600, 20000) < 1.01 * peakIn (twice.l, 100, 5000), "two kicks of one slot ring together"); say (peakIn (twice.l, 5292, 5292 + 200) > 1.5 * peakIn (twice.l, 100, 5000), "the old kick was cut, not let go");
        { auto s = songOf (breakOf (0)); setLayers (s->instruments[0], layersOf (shot (20000, 20000), { 0 })); note (*s, 0, 0); auto p = playerOf (*s); p->playBlock (0, 0); Out o; more (*p, o, 3000); p->stop(); more (*p, o, 3000); say (p->layersSounding() == 0 && lasts (o) > 3000 && lasts (o) < 3000 + 260, "STOP: " + juce::String (lasts (o))); }
        check ("ONE SHOT rings on through OFF and other hits, GATED goes with its hit; its own slot, another instrument and STOP let it go");
    }
    // START, END, ATTACK, DECAY, SUSTAIN, POLARITY, filter; no fade-in
    {
        auto one = [&] (std::function<void (LayerSlot&)> set, int n = 9000) { auto s = songOf (breakOf (0)); auto l = layersOf (shot (8000, 20000), { 0 }); set (l.slot[0]); setLayers (s->instruments[0], l); note (*s, 0, 0); return play (*s, n).l; }; const auto plain = one ([] (LayerSlot&) {}); const float full = plain[10];
        say (std::abs (plain[0] - full) < 1e-6f && full > 0.1f, "its first sample isn't at full level"); { const auto x = one ([] (LayerSlot& l) { l.attack = 10; }); say (x[0] < 0.01f * full && std::abs (x[220] - 0.5f * full) < 0.02f * full && std::abs (x[460] - full) < 0.001f, "ATTACK"); }
        { const auto x = one ([] (LayerSlot& l) { l.decay = 50; l.sustain = 25; }); say (std::abs (x[1102] - 0.625f * full) < 0.02f * full && std::abs (x[4000] - 0.25f * full) < 0.001f, "DECAY and SUSTAIN"); } { const auto x = one ([] (LayerSlot& l) { l.invert = true; }); bool ok = true; for (size_t i = 0; i < x.size(); ++i) ok = ok && std::abs (x[i] + plain[i]) < 1e-6f; say (ok, "POLARITY"); }
        { const auto x = one ([] (LayerSlot& l) { l.start = 25; l.end = 75; l.release = 5; }); int e = 0; for (int i = 0; i < (int) x.size(); ++i) if (std::abs (x[(size_t) i]) > 1e-5f) e = i; double jump = 0; for (size_t i = 1; i < x.size(); ++i) jump = std::max (jump, (double) std::abs (x[i] - x[i - 1])); say (e > 3900 && e < 4001 && jump < 0.02 * full, "START / END: ends at " + juce::String (e) + ", jump " + juce::String (jump / full)); }
        { const auto x = one ([] (LayerSlot& l) { l.filter = FilterType::HighPass; l.cutoff = 500; }), y = one ([] (LayerSlot& l) { l.filter = FilterType::LowPass; l.cutoff = 500; }); say (std::abs (x[3000]) < 0.01f * full && std::abs (y[3000] - full) < 0.01f * full && y[3] < 0.3f * full, "FILTER"); } { const auto x = one ([] (LayerSlot& l) { l.volume = -60; }); say (peakIn (x, 0, 9000) == 0.0, "-60 DB isn't silent"); } { const auto x = one ([] (LayerSlot& l) { l.volume = -6.0206f; }); say (std::abs (x[10] / full - 0.5f) < 0.001f, "VOLUME"); }
        check ("START, END, the envelope, POLARITY, filter and VOLUME; no fade-in of its own");
    }
    // ALIGN: later, earlier; starts, loops, other tracks, nothing late without it
    {
        auto make = [&] (float k, bool layers, std::function<void (Song&)> extra = {}) { auto s = songOf (breakOf (20000)); if (layers) { auto l = layersOf (shot (4, 20000), { 0 }); l.slot[0].align = k; l.slot[0].pan = 100; setLayers (s->instruments[0], l); } s->instruments[1] = breakOf (20000); for (int i = 0; i < 64; i += 4) { note (*s, i, 0); auto& c = s->blocks[0].at (i, 1); c.note = 37; c.instr = 2; } s->trackPan[0] = 0; s->trackPan[1] = 0; if (extra) extra (*s); return s; };
        // (break left, track 2 left, the layer's pan brings it to the middle: both sides)
        auto apart = [] (const Out& o) { auto l = onsets (o.r, 0.05f); std::vector<int> b; for (int x : onsets (o.l, 0.05f)) if (std::find (l.begin(), l.end(), x) == l.end()) b.push_back (x); return std::pair (b, l); };
        auto places = [&] (float al, int n) { auto s = make (al, true); const auto o = play (*s, n); return apart (o); };
        { const auto [b, l] = places (0, 90000); say (b.empty() && l.size() >= 4, "ALIGN 0: " + list (b) + "/ " + list (l)); } { const auto [b, l] = places (20, 90000); bool ok = l.size() >= 4 && b.size() >= 4; for (size_t i = 0; i < l.size() && i < b.size(); ++i) ok = ok && l[i] - b[i] == 882; say (ok, "ALIGN +20: " + list (b) + "/ " + list (l)); }
        { const auto [b, l] = places (-10, 400000); bool ok = l.size() >= 18 && b.size() >= 18; for (size_t i = 0; i < std::min (l.size(), b.size()); ++i) ok = ok && b[i] - l[i] == 441; say (ok, "ALIGN -10: " + list (b) + "/ " + list (l)); }   // (over the block's loop too: 64 lines are 338,688 samples)
        // with -10 the whole song is 441 later and otherwise the same: the break against another instrument's hits on another track
        { auto a = make (0, true), c = make (-10, true); for (auto* s : { a.get(), c.get() }) { auto l = *s->instruments[0].layers; l.slot[0].volume = -60; setLayers (s->instruments[0], l); } const auto x = play (*a, 380000), y = play (*c, 380000); double worst = 0; for (size_t i = 0; i + 441 < x.l.size(); ++i) worst = std::max (worst, (double) std::abs (x.l[i] - y.l[i + 441])); say (worst < 1e-6, "the break and the rest of the song aren't lined up with ALIGN -10: " + juce::String (worst)); }
        // a start in the middle, and a seek while it plays
        { auto s = make (-10, true); auto p = playerOf (*s); p->playBlock (0, 8); Out o; more (*p, o, 50000); p->playBlock (0, 4); more (*p, o, 50000); const auto [b, l] = apart (o); bool ok = b.size() == l.size() && b.size() >= 4; for (size_t i = 0; i < std::min (b.size(), l.size()); ++i) ok = ok && b[i] - l[i] == 441; say (ok, "start and seek: " + list (b) + "/ " + list (l)); }
        // a key
        { auto s = make (-5, true); auto p = playerOf (*s); Out o; more (*p, o, 1000); p->jamNoteOn (noteForSlice (0, 8), 0, 127, -1, -1, false); more (*p, o, 3000); const auto l = onsets (o.r, 0.05f); say (l.size() == 2 && l[0] == 1000 && l[1] - l[0] == 221, "a key's early layer: " + list (l)); }
        check ("ALIGN: to the sample later and earlier, at starts, seeks and loops, with the other tracks in place");
    }
    // instrument processing: one instrument, one chain, one channel
    {
        auto s = songOf (breakOf (0)); setLayers (s->instruments[0], layersOf (shot (3000, 20000), { 0 })); note (*s, 0, 0); const double a = peakIn (play (*s, 2000).l, 0, 2000); s->instruments[0].volume = 32; const double b = peakIn (play (*s, 2000).l, 0, 2000); say (std::abs (b / a - 0.5) < 0.001, "the instrument's VOL"); s->instruments[0].volume = 64; s->trackPan[0] = 255; say (peakIn (play (*s, 2000).l, 0, 2000) < 0.01 * a, "the track's pan"); s->trackPan[0] = -1; s->instruments[0].utilWidth = 0.5f; say (std::abs (peakIn (play (*s, 2000).l, 0, 2000) / a - 1) < 0.01, "through its UTILITY");
        auto p = playerOf (*s); p->mute[0] = true; p->playBlock (0, 0); Out o; more (*p, o, 2000); say (peakIn (o.l, 0, 2000) == 0.0, "a muted track's layers are heard"); check ("the layers go with the break: VOL, track pan, its own effects' way, MUTE");
    }
    // every machine, ANTI-CLICK, NOTE RELEASE, many at once; changed while it plays
    {
        for (auto m : { PaulaOptions::Model::A500, PaulaOptions::Model::A1200, PaulaOptions::Model::A4000, PaulaOptions::Model::S950, PaulaOptions::Model::S1000, PaulaOptions::Model::Clean }) { auto s = songOf (breakOf (0)); setLayers (s->instruments[0], layersOf (shot (3000, 20000), { 0 })); note (*s, 0, 0); const auto o = play (*s, 9000, 256, m, false); say (peakIn (o.l, 0, 3000) > 0.05 && peakIn (o.l, 8500, 9000) < 0.02, "machine " + juce::String ((int) m)); }
        auto s = songOf (breakOf (3000)); s->numTracks = 16; auto l = layersOf (shot (30000, 6000), { 0, 1, 2, 3 }); setLayers (s->instruments[0], l); for (int ln = 0; ln < 64; ++ln) for (int t = 0; t < 16; ++t) { auto& c = s->blocks[0].at (ln, t); c.note = (uint8_t) noteForSlice ((ln + t) % 8, 8); c.instr = 1; }
        for (int mode = 0; mode < 3; ++mode) { s->antiClick = mode == 0 ? 0 : 2; s->noteRelease = mode == 2; auto p = playerOf (*s); p->playBlock (0, 0); Out o; std::mt19937 g (5); for (int i = 0; i < 900; ++i) { if (i % 7 == 3 && s->instruments[0].layers != nullptr) { auto n = *s->instruments[0].layers; auto& k = n.slot[g() % 4]; switch (g() % 6) { case 0: k.on = ! k.on; break; case 1: k.align = (float) ((int) (g() % 60) - 10); break; case 2: k.sample = shot (1 + (int) (g() % 40000), 5000); break; case 3: k.gated = ! k.gated; break; case 4: k.release = (float) (g() % 500); break; default: k.volume = -(float) (g() % 30); } setLayers (s->instruments[0], n); } if (i % 101 == 50) { s->instruments[0].layers.reset(); } if (i % 101 == 60) setLayers (s->instruments[0], l); more (*p, o, 128, 128); }
            bool ok = true; for (float x : o.l) ok = ok && std::isfinite (x) && std::abs (x) < 4; say (ok && p->layersPeak > 30, "under changes, mode " + juce::String (mode) + ", most " + juce::String (p->layersPeak)); p->stop(); s->instruments[0].layers.reset(); more (*p, o, 2000); say (p->layersSounding() == 0, "layers left behind"); setLayers (s->instruments[0], l); }
        check ("every machine; 16 tracks at once; changed, taken out and put back while it plays");
    }
    // the file, the instrument file, copies, other samples and slices, where samples came from
    {
        auto s = songOf (breakOf (2000)); const auto bare = writeSong (*s); auto sh = shot (3000, 7000, 48000); for (size_t i = 0; i < sh->data.size(); ++i) sh->data[i] = (int16_t) (i * 7 - 9000); sh->dataR = sh->data; sh->sourcePath = "/Samples/KICK 9.wav"; auto l = layersOf (sh, { 0, 2, 3 });
        l.slot[0].align = -3.5f; l.slot[0].invert = true; l.slot[2].gated = true; l.slot[2].filter = FilterType::BandPass; l.slot[2].coarse = -7; l.slot[3].on = false; l.slot[3].follow = false; l.slot[3].end = 40; setLayers (s->instruments[0], l); setLayers (s->instruments[4] = breakOf (0), layersOf (sh, { 1 }));
        const auto mb = writeSong (*s); auto t = std::make_unique<Song>(); juce::String e; const bool ok = readSong (mb.getData(), mb.getSize(), *t, e); say (ok, e); say (songLevel (*s) == kSongLevelPw20, "the file's level");
        if (ok) { const auto* g = t->instruments[0].layers.get(); say (g != nullptr && t->instruments[4].layers != nullptr, "no layers came back"); if (g != nullptr) { bool same = g->hits == s->instruments[0].layers->hits; for (int k = 0; k < 4; ++k) { auto x = g->slot[(size_t) k], y = s->instruments[0].layers->slot[(size_t) k]; same = same && (x.sample == nullptr) == (y.sample == nullptr) && (x.sample == nullptr || (x.sample->data == y.sample->data && x.sample->dataR == y.sample->dataR && x.sample->rate == y.sample->rate && x.sample->name == y.sample->name && x.sample->sourcePath == y.sample->sourcePath)); x.sample = y.sample = nullptr; same = same && x == y; } say (same, "layers came back changed"); say (g->slot[0].sample == g->slot[2].sample && t->instruments[4].layers->slot[1].sample == g->slot[0].sample, "one sample kept as several"); } say (writeSong (*t) == mb, "saved again, another file"); const auto x = play (*s, 30000), y = play (*t, 30000); say (x.l == y.l, "sounds different"); }
        say (samplePaths (*s) == std::vector<std::string> { "/Samples/KICK 9.wav" }, "where its samples came from"); { const auto im = writeInstrument (*s, 4); InstrumentFile f; say (readInstrument (im.getData(), im.getSize(), f, e) && f.instrument.layers != nullptr && f.instrument.layers->slot[1].sample != nullptr, "an instrument file loses them"); }
        int opened = 0, refused = 0; std::mt19937 g (9); for (int k = 0; k < 600; ++k) { auto d = mb; auto* b = static_cast<uint8_t*> (d.getData()); for (int q = 0; q < 1 + k % 4; ++q) b[g() % d.getSize()] = (uint8_t) g(); if (k % 5 == 0) d.setSize (g() % d.getSize()); auto u = std::make_unique<Song>(); if (readSong (d.getData(), d.getSize(), *u, e)) { ++opened; play (*u, 3000); } else ++refused; } std::printf ("  damaged files: %d opened, %d refused\n", opened, refused);
        for (auto& in : s->instruments) in.layers.reset(); s->instruments[4] = Instrument {}; say (writeSong (*s) == bare, "without layers the file isn't what it was"); check ("saved and opened the same, one copy of each sample; an instrument file; damaged files; a song without layers is the file it always was");
        // another sample, another slice; stretched to the tempo
        auto& in = s->instruments[0]; setLayers (in, layersOf (shot (4, 20000), { 0, 2 })); say (layersLookedAtAgain (in) == nullptr, "looked at again for nothing"); in.slices.insert (in.slices.begin() + 1, 3000); const auto n = layersLookedAtAgain (in); say (n != nullptr && n->hits.size() == 9 && n->slot == in.layers->slot, "a new slice"); in.data.resize (30000); in.slices = { 0, 9000 }; note (*s, 0, 0); { const auto x = play (*s, 2000); say (peakIn (x.l, 0, 2000) < 0.1, "another sample still has the old one's hits"); } const auto m = layersLookedAtAgain (in); say (m != nullptr && m->hits.size() == 2 && m->frames == 30000, "another sample");
        auto q = songOf (breakOf (20000)); setLayers (q->instruments[0], layersOf (shot (4, 20000), { 0, 2 })); q->instruments[0].syncLines = 16; for (int i = 0; i < 16; i += 2) note (*q, i, i / 2); auto bareQ = std::make_unique<Song> (*q); bareQ->instruments[0].layers.reset(); { auto z = std::make_unique<Song> (*q); for (auto& v : z->instruments[0].data) v = 0; const auto b = onsets (play (*bareQ, 80000).l), y = onsets (play (*z, 80000).l); bool all = y.size() >= 4; for (int k : y) all = all && std::find (b.begin(), b.end(), k) != b.end(); say (all, "FIT TO TEMPO: " + list (b) + "/ " + list (y)); }
        check ("another sample or other slices: the hits are looked at again, never guessed; FIT TO TEMPO moves the break only");
    }
    // MIX: the preview in place of the track's notes is what its notes on that track sound like; gone without a trace
    {
        std::mt19937 g (11); auto br = breakOf (0); for (auto& v : br.data) v = (int16_t) ((int) (g() % 12000u) - 6000); auto sh = shot (2500, 9000); auto l = layersOf (sh, { 0, 2 }); l.breakDb = -3; l.trimDb = -2; l.slot[2].align = 4; l.slot[0].decay = 30; l.slot[0].sustain = 0;
        for (int how = 0; how < 6; ++how)
        {
            auto in = br; in.volume = 40; if (how == 4) in.amigaPan = true; auto ll = l; if (how == 3) ll.slot[0].align = -6; setLayers (in, ll); auto lab = labFor (in); lab.fit = false; lab.patternBars = 2; lab.pattern = {}; for (int i = 0; i < kSlices; ++i) lab.slices[(size_t) i].kind = (int) kKinds[i]; for (int i = 0; i < 32; i += 2) { auto& c = lab.pattern[(size_t) i]; c.note = (uint8_t) noteForSlice ((i * 3 / 2) % 8, 8); c.instr = 1; if (i % 8 == 6) { c.cmd = 0xC; c.param = 30; } if (i == 12) { c.cmd2 = cmdLetter ('M'); c.param2 = 0x30; } if (i == 20) { c.cmd2 = 0xE; c.param2 = 0x92; } } lab.patternMade = true;
            auto with = songOf (in); auto& s = *with; s.instruments[1] = breakOf (9000); s.trackPan[1] = how == 4 ? -1 : 60; for (int i = 0; i < 64; i += 4) { auto& c = s.blocks[0].at (i, 2); c.note = 37; c.instr = 2; } if (how >= 1) s.mixer.ch[1].volumeDb = -4; if (how == 2 || how == 3) s.instruments[0].utilWidth = 0.4f; if (how == 5) s.instruments[0].eq.band[0] = { true, true, EqType::HighPass, 300, 0, 0.7f };
            auto asked = std::make_unique<Song> (s); labWriteInto (*asked, lab, 0, 8, 0, 1, true); for (int i = 0; i < 32; ++i) asked->blocks[0].at (i + 32, 1) = asked->blocks[0].at (i, 1); for (int i = 0; i < 64; i += 3) { auto& c = s.blocks[0].at (i, 1); c.note = (uint8_t) noteForSlice (i % 8, 8); c.instr = 1; } const auto was = writeSong (s);
            auto one = labPreviewSong (s, s.instruments[0], lab, nullptr); Player::Feed f; PaulaOptions o; o.model = PaulaOptions::Model::Clean; o.zeroOrderHold = o.eightBit = false; say (one != nullptr && makeFeed (*one, s, 1, 0, o, kRate, 32, f), "no feed"); auto p = playerOf (s), q = playerOf (*asked); p->setFeed (&f); p->playBlock (0, 0); q->playBlock (0, 0); Out a, b; const int pass = 32 * 5292; more (*p, a, pass * 3); more (*q, b, pass * 3);
            double worst = 0, most = 0; for (int i = pass * 2 - 20000; i < pass * 3; ++i) { worst = std::max ({ worst, (double) std::abs (a.l[(size_t) i] - b.l[(size_t) i]), (double) std::abs (a.r[(size_t) i] - b.r[(size_t) i]) }); most = std::max (most, (double) std::abs (b.l[(size_t) i])); } say (worst < 0.001 * most && most > 0.02, "way " + juce::String (how) + ": apart by " + juce::String (worst, 6) + " of " + juce::String (most, 3));
            // gone: the track's own notes from the next one on; and the song file is as it was
            p->setFeed (nullptr); Out after; more (*p, after, 40000); say (peakIn (after.l, 20000, 40000) > 0.01 && p->uiFeedPos.load() < 0 && writeSong (s) == was, "after it"); p->setFeed (&f); more (*p, after, 3000); p->stop(); say (p->uiFeedPos.load() < 0, "STOP"); p->setFeed (&f); more (*p, after, 3000); say (p->uiFeedPos.load() > 0 && (p->setFeed (&f, true), p->uiFeedPos.load() > 0), "stopped, it doesn't play"); p->setSong (&s); say (p->uiFeedPos.load() < 0, "another song"); p->mute[1] = true; p->setFeed (&f); Out m; more (*p, m, 5000); say (peakIn (m.l, 600, 5000) < 1e-6, "a muted track's preview is heard");
        }
        check ("MIX: the preview through the track sounds as its notes there do - VOL, pan, effects, mixer, ALIGN - and leaves nothing behind");
        // seeks, tempo changes: always on the song's line
        auto in = breakOf (20000); auto s = songOf (in); auto lab = labFor (in); lab.fit = false; lab.patternBars = 1; lab.pattern = {}; for (int i = 0; i < 16; i += 4) { lab.pattern[(size_t) i].note = (uint8_t) noteForSlice (i / 4, 8); lab.pattern[(size_t) i].instr = 1; } lab.patternMade = true; for (int i = 0; i < 64; i += 4) { auto& c = s->blocks[0].at (i, 2); c.note = 37; c.instr = 2; } s->instruments[1] = breakOf (20000); s->trackPan[0] = 0; s->trackPan[2] = 255; s->blocks[0].at (20, 3) = { 0, 0, 0xF, 0x90, 0, 0 };
        auto one = labPreviewSong (*s, in, lab, nullptr); Player::Feed f; PaulaOptions o; o.model = PaulaOptions::Model::Clean; o.zeroOrderHold = o.eightBit = false; makeFeed (*one, *s, 0, 0, o, kRate, 16, f); auto p = playerOf (*s); p->playBlock (0, 6); Out x; more (*p, x, 3000); p->setFeed (&f); more (*p, x, 200000); p->playBlock (0, 4); more (*p, x, 60000); auto a = onsets (x.l, 0.05f), b = onsets (x.r, 0.05f); int off = 0, seen = 0; for (int k : b) if (k > 20000) { ++seen; int near = 1 << 30; for (int q : a) near = std::min (near, std::abs (q - k)); if (near > 70) ++off; } say (seen > 6 && off == 0, juce::String (off) + " of " + juce::String (seen) + " hits off their line");
        check ("... in step with the song: joined in the middle, sought, at another tempo");
    }
    // BAKE: the layers in the sample are the layers live
    {
        std::mt19937 g (12); auto br = breakOf (0); for (auto& v : br.data) v = (int16_t) ((int) (g() % 8000u) - 4000); br.dataR = br.data; br.amigaPan = true; auto l = layersOf (shot (3000, 5000), { 0, 2 }); l.slot[0].pan = 40; l.slot[0].align = 3; l.breakDb = -2; setLayers (br, l); auto lab = labFor (br); lab.fit = false; lab.crossfade = 0; for (int i = 0; i < kSlices; ++i) lab.slices[(size_t) i].kind = (int) kKinds[i]; float db = 0; auto baked = labInstrument (br, lab, nullptr, db, nullptr, br.layers.get()), live = labInstrument (br, lab, nullptr, db); say (baked.layers == nullptr && live.layers != nullptr && live.layers->hits.size() == 8 && live.layers->slot == br.layers->slot, "what stays live");
        auto a = songOf (baked), b = songOf (live); for (int i = 0; i < 8; ++i) { note (*a, i * 2, i); note (*b, i * 2, i); } const auto x = play (*a, 90000), y = play (*b, 90000); double worst = 0; for (size_t i = 0; i < x.l.size(); ++i) worst = std::max ({ worst, (double) std::abs (x.l[i] - y.l[i]), (double) std::abs (x.r[i] - y.r[i]) }); say (worst < 2e-4, "apart by " + juce::String (worst, 6)); check ("SAVE NEW's bake sounds as the live layers do; kept live, they go with the new instrument and its slices");
    }
    // load: 16 tracks of a layered break against the same without
    {
        auto s = songOf (breakOf (3000)); s->numTracks = 16; for (int ln = 0; ln < 64; ++ln) for (int t = 0; t < 16; ++t) { auto& c = s->blocks[0].at (ln, t); c.note = (uint8_t) noteForSlice ((ln + t) % 8, 8); c.instr = 1; } double ms[2]; int most = 0, cut = 0;
        for (int w = 0; w < 2; ++w) { if (w == 1) setLayers (s->instruments[0], layersOf (shot (30000, 3000), { 0, 1, 2, 3 })); auto p = playerOf (*s, PaulaOptions::Model::Clean, false); p->playBlock (0, 0); Out o; const double t = juce::Time::getMillisecondCounterHiRes(); more (*p, o, kRate * 5); ms[w] = (juce::Time::getMillisecondCounterHiRes() - t) / 50.0; most = p->layersPeak; cut = p->layersCut; }
        std::printf ("  load, 16 tracks of breaks: %.1f%% of a core alone, %.1f%% with four layers each (%d voices at most, %d cut); a Player is %d KB\n", ms[0], ms[1], most, cut, (int) (sizeof (Player) / 1024));
    }
    std::printf ("%d of %d\n", count - bad, count); return bad;
}
