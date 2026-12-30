// Paula's Revenge - (NEW-102, NEW-103) late, early and delayed notes: as written in a corrected song, as every build before in a legacy one
#include <cmath>
#include <cstdio>
#include <memory>
#include <vector>
#include <functional>
#include "engine/BuiltinSynths.h"
#include "engine/Player.h"
using namespace prv;
static int failed = 0, checks = 0;
static void check (bool ok, const char* what) { ++checks; if (! ok) ++failed; std::printf ("%s %s\n", ok ? "PASS" : "FAIL", what); }
static constexpr int M = cmdLetter ('M');
static std::unique_ptr<Song> song()
{
    auto s = std::make_unique<Song>(); s->numTracks = 1; s->ledFilterAtStart = false; auto& in = s->instruments[0]; in.amigaPan = false; in.pan = 128; in.volume = 64; in.rate = in.natRate = 16574;
    for (int i = 0; i < 300; ++i) in.data.push_back ((int16_t) (i < 200 ? 16000 : 0)); return s;   // (a click with a level)
}
struct Hit { int at; float level; };
static std::vector<Hit> play (const Song& s, int len, int block = 512)
{
    auto p = std::make_unique<Player>(); p->options.model = PaulaOptions::PaulaOptions::Model::Clean; p->setSampleRate (48000); p->setSong (&s); p->playBlock (0);
    std::vector<float> l ((size_t) len), r ((size_t) len); for (int d = 0; d < len; d += block) p->render (l.data() + d, r.data() + d, std::min (block, len - d));
    std::vector<Hit> h; int quiet = 1000; for (int i = 0; i < len; ++i) { const float a = std::abs (l[(size_t) i]); if (a > 0.01f && quiet > 200) h.push_back ({ i, 0 }); quiet = a > 0.01f ? 0 : quiet + 1; if (! h.empty()) h.back().level = std::max (h.back().level, a); } return h;
}
static void put (Song& s, int line, int cmd = 0, int param = 0, int cmd2 = 0, int param2 = 0) { auto& c = s.blocks[0].at (line, 0); c.note = 37; c.instr = 1; c.cmd = (uint8_t) cmd; c.param = (uint8_t) param; c.cmd2 = (uint8_t) cmd2; c.param2 = (uint8_t) param2; }
// an instrument that is a synth, as the app's hosted ones are to the player: what it is told, and when
struct Heard : PluginSynth { struct N { int at, vel; }; std::vector<N>* n; int at = 0; explicit Heard (std::vector<N>* x) : n (x) {} void prepare (double, int) override {} void noteOn (int, int v, int o) override { n->push_back ({ at + o, v }); } void noteOff (int, int) override {} void allNotesOff (int) override {} void pitchBend (int, int) override {} void controller (int, int, int) override {} void setParameter (int, float) override {} void render (float* l, float* r, int k) override { at += k; std::fill (l, l + k, 0.0f); std::fill (r, r + k, 0.0f); } };
int main()
{
    const double line = 48000 * 2.5 / 125 * 6; auto near = [] (int a, double b) { return std::abs (a - b) < 12; };
    {
        auto s = song(); put (*s, 0); put (*s, 1, M, 0x20); put (*s, 2, M, 0xA0); put (*s, 4); const auto h = play (*s, 48000); s->noteTimingLegacy = true; const auto o = play (*s, 48000);
        check (h.size() == 4 && near (h[1].at - h[0].at, line * 1.25) && near (h[2].at - h[0].at, line * 1.75) && near (h[3].at - h[0].at, line * 4) && o.size() == 3 && s->usesNoteTiming(), "M20 then MA0: both sound, each at its own time; legacy: the late one is lost, as before");
        s->noteTimingLegacy = false; bool same = true; for (int b : { 1, 33, 480 }) { const auto k = play (*s, 48000, b); same = same && k.size() == h.size(); for (size_t i = 0; same && i < h.size(); ++i) same = k[i].at == h[i].at; } check (same, "the same samples whatever the buffer");
    }
    { auto s = song(); put (*s, 0); put (*s, 1, M, 0x70); put (*s, 2, M, 0xE0); const auto h = play (*s, 48000); check (h.size() == 3 && near (h[1].at - h[0].at, line * 1.25) && near (h[2].at - h[0].at, line * 1.875), "a very late note and a very early one: both, in the order of their times"); }
    { auto s = song(); s->grooveKind = 1; s->grooveAmount = 100; for (int l = 0; l < 8; ++l) put (*s, l); const auto g = play (*s, 60000).size(); s->blocks[0].at (2, 0).cmd = (uint8_t) M; s->blocks[0].at (2, 0).param = 0x90; const auto h = play (*s, 60000).size(); s->noteTimingLegacy = true; const auto o = play (*s, 60000).size(); check (g == h && o < h && s->usesNoteTiming(), "GROOVE's late note before an early one: none lost; legacy: lost, as before"); }
    for (int swap = 0; swap < 2; ++swap)
    {
        auto s = song(); put (*s, 0); if (swap) put (*s, 2, 0xC, 0x20, 0xE, 0xD2); else put (*s, 2, 0xE, 0xD2, 0xC, 0x20); const auto h = play (*s, 48000); s->noteTimingLegacy = true; const auto o = play (*s, 48000);
        check (h.size() == 2 && o.size() == 2 && std::abs (h[1].at - o[1].at) < 3 && near (h[1].at - h[0].at, line * 2 + line / 3) && std::abs (h[1].level / h[0].level - 0.5f) < 0.03f && std::abs (o[1].level / o[0].level - 1) < 0.03f && s->usesNoteTiming(), swap ? "C20 in the first column, ED2 in the second: half as loud, on its tick; legacy: full, as before" : "ED2, C20: half as loud, on its tick; legacy: full, as before");
    }
    { auto s = song(); s->instruments[0].loopStart = 0; s->instruments[0].loopLength = 200; put (*s, 0); put (*s, 1, 0xE, 0xD5, 0xC, 0); auto level = [&] { auto p = std::make_unique<Player>(); p->options.model = PaulaOptions::PaulaOptions::Model::Clean; p->setSampleRate (48000); p->setSong (s.get()); p->playBlock (0); std::vector<float> l (12000), r (12000); p->render (l.data(), r.data(), (int) (line * 1.4)); std::fill (l.begin(), l.end(), 0.0f); p->render (l.data(), r.data(), 480); float m = 0; for (float v : l) m = std::max (m, std::abs (v)); return m; }; const float now = level(); s->noteTimingLegacy = true; check (now > 0.05f && level() < 0.01f, "the note before a delayed one keeps its level until then; legacy: it took the Cxx, as before"); }
    { auto s = song(); put (*s, 0, M, 0x20); put (*s, 3, 0xE, 0xD2); put (*s, 5, M, 0xA0); put (*s, 8, 0xC, 0x20); check (! s->usesNoteTiming(), "a song with none of these isn't touched"); }
    // the same for synths: a hosted one is given the velocity; a built-in one is heard at it
    for (int swap = 0; swap < 2; ++swap)
    {
        auto s = song(); auto& in = s->instruments[0]; in.data.clear(); in.plugin = true; in.pluginKey = "VST3:x"; auto fill = [&] (Song& q) { put (q, 0); if (swap) put (q, 2, 0xC, 0x20, 0xE, 0xD2); else put (q, 2, 0xE, 0xD2, 0xC, 0x20); put (q, 4, M, 0x20); put (q, 5, M, 0xA0); }; fill (*s);
        std::vector<Heard::N> n; auto run = [&] (const Song& q, std::function<std::unique_ptr<PluginSynth> (int, const Instrument&, double)> f) { auto p = std::make_unique<Player>(); p->options.model = PaulaOptions::PaulaOptions::Model::Clean; p->setSampleRate (48000); p->synths().factory = f; p->setSong (&q); p->synths().syncNow (q, 48000); p->playBlock (0); std::vector<float> l (60000), r (60000); for (int d = 0; d < 60000; d += 480) p->render (l.data() + d, r.data() + d, 480); return l; };
        run (*s, [&] (int, const Instrument&, double) { return std::make_unique<Heard> (&n); });
        check (n.size() == 4 && n[0].vel == 127 && std::abs (n[1].vel - 64) <= 1 && near (n[1].at - n[0].at, line * 2 + line / 3) && n[2].vel == 127 && near (n[2].at - n[0].at, line * 4.25) && near (n[3].at - n[0].at, line * 4.75), swap ? "a hosted synth, C20 then ED2: the velocity, the tick, and a late note before an early one" : "a hosted synth, ED2 then C20: the velocity, the tick, and a late note before an early one");
        auto b = song(); makeBuiltin (b->instruments[0], kSubKey); auto level = [&] (bool quiet) { auto q = std::make_unique<Song> (*b); for (int l : { 2, 8 }) { put (*q, l, 0xE, 0xD2); if (quiet && l == 2) { auto& c = q->blocks[0].at (l, 0); if (swap) { c.cmd2 = 0xE; c.param2 = 0xD2; c.cmd = 0xC; c.param = 0x10; } else { c.cmd2 = 0xC; c.param2 = 0x10; } } } const auto x = run (*q, [] (int, const Instrument& i, double sr) { return createBuiltinSynth (i, sr); }); float m = 0; for (size_t i = (size_t) (line * 2.4); i < (size_t) (line * 3.4); ++i) m = std::max (m, std::abs (x[i])); return m; }; const float loud = level (false), soft = level (true); check (loud > 0.02f && soft < loud * 0.7f && soft > 0.0f, swap ? "a built-in synth, C10 then ED2: quieter" : "a built-in synth, ED2 then C10: quieter"); std::printf ("     built-in: %.4f, C10 %.4f\n", loud, soft);
    }
    // NEW-105: a note GROOVE or Mxx makes late keeps its Cxx, and the sound before it its own; a legacy song as every build before
    for (int kind = 0; kind < 3; ++kind) for (bool swap : { false, true })
    {
        auto s = std::make_unique<Song>(); s->numTracks = 1; auto& in = s->instruments[0]; in.amigaPan = false; in.pan = 128; in.volume = 64; for (int i = 0; i < 40000; ++i) in.data.push_back ((int16_t) (i % 40 < 20 ? 12000 : -12000)); put (*s, 0);
        std::pair<int, int> a { 0xC, 0x20 }, b { kind == 0 ? M : 0, kind == 0 ? 0x40 : 0 }; if (kind == 1) { s->grooveKind = 1; s->grooveAmount = 100; } if (kind == 2) b = { M, 0xC0 }; if (swap) std::swap (a, b); put (*s, 3, a.first, a.second, b.first, b.second);
        auto at = [&] (double l) { auto p = std::make_unique<Player>(); p->options.model = PaulaOptions::PaulaOptions::Model::Clean; p->setSampleRate (48000); p->setSong (s.get()); p->playBlock (0); std::vector<float> x (40000), y (40000); for (int d = 0; d < 40000; d += 500) p->render (x.data() + d, y.data() + d, 500); float m = 0; for (int i = (int) (line * l); i < (int) (line * l) + 200; ++i) m = std::max (m, std::abs (x[(size_t) i])); return m; };
        const float full = at (1.5), before = kind == 2 ? full : at (3.2), first = at (kind == 0 ? 3.55 : kind == 1 ? 3.72 : 2.6), later = at (4.5); s->lateLevelLegacy = true; const float old = at (4.5), oldBefore = kind == 2 ? full : at (3.2);
        const bool ok = std::abs (before / full - 1) < 0.1 && std::abs (first / full - 0.5) < 0.1 && std::abs (later / full - 0.5) < 0.1 && (kind == 2 || (old / full > 0.9 && oldBefore / full < 0.6)); check (ok && s->usesLateLevel(), kind == 0 ? "M40 with C20: at its level, the note before it at its own; legacy: as before" : kind == 1 ? "GROOVE with C20: the same" : "an early note with C20: at its level from its start");
        if (! ok) std::printf ("     full %.3f before %.3f first %.3f later %.3f; legacy before %.3f later %.3f\n", full, before, first, later, oldBefore, old);
    }
    std::printf ("%d / %d PASSED\n", checks - failed, checks); return failed == 0 ? 0 : 1;
}
