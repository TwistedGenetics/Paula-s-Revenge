// Paula's Revenge - (NEW-102, NEW-103) late, early and delayed notes: as written in a corrected song, as every build before in a legacy one
#include <cmath>
#include <cstdio>
#include <memory>
#include <vector>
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
    std::printf ("%d / %d PASSED\n", checks - failed, checks); return failed == 0 ? 0 : 1;
}
