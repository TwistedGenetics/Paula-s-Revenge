// Paula's Revenge - (PW.13, PR-AUD-001) the first time: every built-in instrument and effect, each in a process of its own, made as the app makes it and then
// played. Does the first note or the first block ask for memory or build a table on the audio thread, and how long does making one hold the message thread?
// Times are this machine's; the only pass / fail is that nothing allocates while it plays
#define main studio_main
#include "StudioLoadStudy.cpp"
#undef main
#include <sys/wait.h>
#include <unistd.h>
#include "engine/AcidSynth.h"
#include "engine/CraftySynth.h"
#include "engine/DrumLab.h"
#include "engine/DrumSynth.h"
#include "engine/HelixSynth.h"
#include "engine/MorphSynth.h"
#include "engine/PadSynth.h"
#include "engine/RaveSynth.h"
#include "engine/ReeseSynth.h"
#include "engine/RomSynth.h"
#include "engine/Tg101Synth.h"
using Clk = std::chrono::steady_clock;
static double ms (Clk::time_point a, Clk::time_point b) { return std::chrono::duration<double, std::milli> (b - a).count(); }
static int one (const char* key, int fx, bool jam)
{
    auto song = std::make_unique<Song>(); song->numTracks = 8; auto& in = song->instruments[0];
    if (key != nullptr) { if (std::string (key) == kDrumLabKey) makeDrumLab (in); in.plugin = true; in.pluginKey = key; }
    else { for (int i = 0; i < 48000; ++i) in.data.push_back ((int16_t) (9000 * std::sin (i * 0.06))); in.loopStart = 0; in.loopLength = 48000; }
    in.volume = 48; if (! jam) for (int l = 4; l < 16; l += 4) { song->blocks[0].at (l, 0).note = 37; song->blocks[0].at (l, 0).instr = 1; }
    if (fx > 0) initFxSlot (song->mixer.slot (trackSlot (0, 0)), (FxType) fx);
    auto p = std::make_unique<Player>(); p->setSampleRate (48000);
    p->synths().factory = [] (int, const Instrument& i, double r) { return createBuiltinSynth (i, r); };
    const auto t0 = Clk::now(); p->setSong (song.get()); p->synths().syncNow (*song, 48000); p->mixer().syncEffectsNow (song->mixer); const auto t1 = Clk::now();
    if (! jam) p->playBlock (0);
    std::vector<float> l (256), r (256); std::vector<double> t; double peak = 0; long firstAlloc = -1;
    for (int b = 0; b < 750; ++b)
    {
        counting = true; const long was = allocs; const auto a = Clk::now();
        if (jam && b % 150 == 20) p->jamNoteOn (37 + b / 150, 0); if (jam && b % 150 == 100) p->jamNoteOff (37 + b / 150);
        p->render (l.data(), r.data(), 256); const auto e = Clk::now(); counting = false; t.push_back (ms (a, e));
        if (allocs != was && firstAlloc < 0) firstAlloc = b;
        for (float x : l) peak = std::max (peak, (double) std::abs (x));
    }
    auto s = t; std::sort (s.begin(), s.end()); const auto w = std::max_element (t.begin(), t.end());
    std::printf ("%-13s %-3s made in %8.2f ms   blocks (5.33 ms each): middle %.3f, longest %.3f ms at block %-4d  memory asked for %ld%s%s\n", key != nullptr ? key : ("FX " + std::to_string (fx)).c_str(), jam ? "key" : "row", ms (t0, t1), s[s.size() / 2], *w,
                 (int) (w - t.begin()), allocs.load(), firstAlloc >= 0 ? (", first at block " + std::to_string (firstAlloc)).c_str() : "", peak < 1e-5 ? "  SILENT" : "");
    return allocs == 0 ? 0 : 1;
}
int main()
{
    int bad = 0; auto apart = [&] (const char* k, int fx, bool jam) { std::fflush (stdout); const pid_t c = fork(); if (c == 0) { const int e = one (k, fx, jam); std::fflush (stdout); _exit (e); } int st = 0; waitpid (c, &st, 0); bad += ! (WIFEXITED (st) && WEXITSTATUS (st) == 0); };
    for (const char* k : { kSubKey, kGrainKey, kAcidKey, kCraftyKey, kDrumLabKey, kDrum808Key, kDrum909Key, kHelixKey, kMorphKey, kPadKey, kRaveKey, kReeseKey, kRomKey, kTg101Key }) for (bool jam : { false, true }) apart (k, 0, jam);
    apart (nullptr, 0, false); apart (nullptr, 0, true);
    for (int f = 1; f < (int) FxType::Count; ++f) if (isBuiltinFx ((FxType) f)) apart (nullptr, f, false);
    std::printf ("%s nothing asks for memory while it plays, the first time included (%d do)\n", bad == 0 ? "PASS" : "FAIL", bad); return bad != 0;
}
