// the same songs played by the engine it is built with: random cells with every command of before PW.9 (E3x / EFx too, as an old file gives them), 6 models,
// envelopes, tables, inserts, throws. Prints one hash a song
#include "engine/Player.h"
#include "engine/Song.h"
#include "engine/Commands.h"
#include <cstdio>
#include <cstring>
#include <cmath>
#include <memory>
#include <random>
using namespace prv;
int main()
{
    for (int seed = 0; seed < 300; ++seed)
    {
        std::mt19937 g ((unsigned) seed); auto rnd = [&] (int n) { return (int) (g() % (unsigned) n); };
        auto sp = std::make_unique<Song>(); Song& s = *sp; [] (auto& x) { if constexpr (requires { x.noteTimingLegacy; }) x.noteTimingLegacy = true; if constexpr (requires { x.lateLevelLegacy; }) x.lateLevelLegacy = true; } (s); s.numTracks = 4 + rnd (13); if (rnd (3) == 0) { s.grooveKind = 1 + rnd (3); s.grooveAmount = 60; }
        for (int k = 0; k < 6; ++k)
        {
            auto& in = s.instruments[(size_t) k]; const int len = 800 + rnd (20000); for (int i = 0; i < len; ++i) { const double v = 14000 * std::sin (i * (0.02 + 0.03 * k)) * std::exp (-i / 9000.0) + rnd (2000) - 1000; in.data.push_back ((int16_t) v); if (k == 3) in.dataR.push_back ((int16_t) (v * 0.5)); }
            if (k & 1) { in.loopStart = len / 4; in.loopLength = len / 2; } in.volEnv.on = k == 2 || k == 5; in.mono = k == 4; if (k == 1) in.slices = { 0, len / 4, len / 2 }; if (k == 5) { in.table.on = true; in.table.rows[1].note = 7; in.table.rows[2].cmd = 0xE; in.table.rows[2].param = 0x90; }
        }
        for (auto& b : s.blocks) for (int l = 0; l < b.lines; ++l) for (int t = 0; t < s.numTracks; ++t)
        {
            auto& c = b.at (l, t); if (rnd (3) == 0) { c.note = rnd (12) == 0 ? kNoteOff : (uint8_t) (10 + rnd (50)); c.instr = (uint8_t) (rnd (4) ? 1 + rnd (6) : 0); } else if (rnd (15) == 0) c.instr = (uint8_t) (1 + rnd (6));
            for (int col = 0; col < 2; ++col) if (rnd (4) == 0)
            {
                int cm = rnd (42), pa = rnd (256); if (cm == 0xF && (pa == 0 || pa < 2)) pa = 6; if (cm == 0xB || cm == kCmdHop) cm = 0xC; if (cm == 0xE && rnd (2)) pa = (rnd (2) ? 0x30 : 0xF0) | rnd (16);
#ifdef NEW_ENGINE
                if (cm == 0xE && isFadeCommand (cm, pa)) cm = kCmdPtLegacy;
#endif
                (col ? c.cmd2 : c.cmd) = (uint8_t) cm; (col ? c.param2 : c.param) = (uint8_t) pa;
            }
        }
        if (seed & 1) { s.mixer.setUpDub(); initFxSlot (s.mixer.slot (trackSlot (0, 0)), FxType::Drive); initFxSlot (s.mixer.inst[2][0], FxType::Filter); s.mixer.ch[1].send[0] = 0.4f; }
        auto pp = std::make_unique<Player>(); Player& p = *pp; p.options.model = (PaulaOptions::Model) (seed % 6); p.setSampleRate (seed % 4 == 3 ? 44100 : 48000); p.setSong (&s); p.mixer().syncEffectsNow (s.mixer); p.playSong();
        unsigned long long h = 1469598103934665603ull; float pk = 0; float L[700], R[700]; auto eat = [&] (int n) { p.render (L, R, n); for (int i = 0; i < n; ++i) for (float v : { L[i], R[i] }) { unsigned u; std::memcpy (&u, &v, 4); h = (h ^ u) * 1099511628211ull; pk = std::max (pk, std::abs (v)); } };
        for (int k = 0; k < 500; ++k) eat (100 + rnd (600)); p.stop(); for (int k = 0; k < 40; ++k) eat (512);
        std::printf ("%d %016llx %.3f\n", seed, h, pk);
    }
}
