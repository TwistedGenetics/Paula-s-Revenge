// Paula's Revenge - (PW.10, STUDY) EXACT MODULATION: does the sound depend on the buffer, and what does cutting the engine into short pieces change? Measurements only
#define main studio_main
#include "StudioLoadStudy.cpp"
#undef main
#include <cstring>
#include <random>
static std::vector<float> take (const Song& song, int step, int block, int total)
{
    auto p = std::make_unique<Player>(); p->setSampleRate (48000); if (std::getenv ("FINE") != nullptr) p->mixer().setFineStep (step); else p->exactStep = step;
    p->synths().factory = [] (int, const Instrument& in, double r) -> std::unique_ptr<PluginSynth> { if (in.isBuiltin()) return createBuiltinSynth (in, r); return std::make_unique<HostedSynth>(); };
    p->mixer().pluginFactory = [] (int, const FxSlot&, double) { return std::make_unique<HostedFx>(); };
    p->setSong (&song); p->synths().syncNow (song, 48000); p->mixer().syncEffectsNow (song.mixer); p->playBlock (0);
    std::vector<float> l ((size_t) total), r ((size_t) total); std::mt19937 g (3);
    for (int d = 0; d < total;) { const int n = std::min (total - d, block > 0 ? block : 1 + (int) (g() % 700)); counting = true; p->render (l.data() + d, r.data() + d, n); counting = false; d += n; }
    return l;
}
static double worst (const std::vector<float>& a, const std::vector<float>& b) { double w = 0; for (size_t i = 0; i < a.size(); ++i) w = std::max (w, (double) std::abs (a[i] - b[i])); return w; }
int main()
{
    auto square = [] { auto s = std::make_unique<Song>(); s->numTracks = 8; s->tempo = 125; auto& in = s->instruments[0]; for (int i = 0; i < 480; ++i) in.data.push_back ((int16_t) (14000 * std::sin (i * 6.283185 / 48))); in.loopStart = 0; in.loopLength = 480; in.volume = 48;
                       s->blocks[0].at (0, 0).note = 37; s->blocks[0].at (0, 0).instr = 1; auto& m = s->mixer.mods.mod[0]; m.source = ModSource::Lfo; m.p[0] = 0.5f; m.p[1] = 0.7f; m.p[3] = 1.0f; m.route[0].target = kModStripBase; m.route[0].param = 0; m.route[0].amount = 0.9f; return s; };
    const int total = 48000 * 6; const auto moved = studioSong (true), plain = studioSong (false); auto sq = square(); sq->mixer.mods.mod[0].p[0] = 0.8000f;   // (SQUARE)
    // one destination at a time
    auto fx = square(); fx->mixer.mods.mod[0].route[0] = ModRoute {}; { auto& r = fx->mixer.mods.mod[0].route[0]; initFxSlot (fx->mixer.slot (trackSlot (0, 0)), FxType::Filter); r.target = trackSlot (0, 0); r.param = 1; r.amount = -0.6f; }
    auto fxSq = std::make_unique<Song> (*fx); fxSq->mixer.mods.mod[0].p[0] = 0.8f;
    auto send = square(); { send->mixer.mods.mod[0].p[0] = 0.8f; send->mixer.mods.mod[0].route[0].param = 1; send->mixer.ch[0].send[0] = 0.8f; initFxSlot (send->mixer.ret[0].inserts[0], FxType::Filter); }
    auto env = square(); { auto& m = env->mixer.mods.mod[0]; m.source = ModSource::Env; for (int l = 1; l < 16; l += 3) { env->blocks[0].at (l, 0).note = 37; env->blocks[0].at (l, 0).instr = 1; env->blocks[0].at (l, 0).cmd = cmdLetter ('M'); env->blocks[0].at (l, 0).param = 0x31; } }
    auto still = square(); still->mixer.mods.mod[0].route[0] = ModRoute {};
    // a hard-edged LFO that only opens: half of the time its offset is nothing, and the control must be exactly where it is set
    auto rest = std::make_unique<Song> (*fxSq); { auto& m = rest->mixer.mods.mod[0]; m.x.unipolar = true; m.route[0].amount = -0.6f; }
    auto eq = square(); { auto& b = eq->mixer.ch[0].eq.band[0]; b.used = b.on = true; b.type = EqType::Bell; b.freq = 800; b.gain = 9; b.q = 1.2f; auto& r = eq->mixer.mods.mod[0].route[0]; r.target = kModEqBase; r.param = 0; r.amount = 0.5f; }
    auto eqSq = std::make_unique<Song> (*eq); eqSq->mixer.mods.mod[0].p[0] = 0.8f;
    // (PW.13) a group's, a return's and the master's levels, each on a square LFO; the group has a send so its way out is the routing graph's too
    auto strip = [&] (int target, int param, bool back) { auto s2 = square(); auto& mx = s2->mixer; mx.mods.mod[0].p[0] = 0.8f; mx.trackDest[0] = 1; mx.ch[0].send[0] = 0.6f; if (back) mx.group[0].send[1] = 0.7f; initFxSlot (mx.ret[0].inserts[0], FxType::Filter); auto& r = mx.mods.mod[0].route[0]; r.target = target; r.param = param; r.amount = 0.6f; return s2; };
    auto gv = strip (kModGroupStripBase, 0, false), gs = strip (kModGroupStripBase, 2, true), gb = strip (kModGroupStripBase, 3, false), rv = strip (kModReturnStripBase, 0, false), rb = strip (kModReturnStripBase, 1, false), mv = strip (kModMasterStrip, 0, false);
    struct S { const char* n; const Song* s; }; for (const auto& x : { S { "LFO on a track's volume", sq.get() }, S { "nothing moves", still.get() }, S { "LFO (sine) on FILTER's cutoff", fx.get() }, S { "LFO (square) on it", fxSq.get() }, S { "LFO (square, one way) on it", rest.get() }, S { "LFO (sine) on a track EQ's FREQ", eq.get() }, S { "LFO (square) on it", eqSq.get() }, S { "LFO (square) on a send", send.get() }, S { "ENV from notes on volume", env.get() }, S { "LFO (square) on a group's volume", gv.get() }, S { "  ... its SEND B", gs.get() }, S { "  ... its BALANCE", gb.get() }, S { "  ... a return's volume", rv.get() }, S { "  ... its BALANCE", rb.get() }, S { "  ... the master's volume", mv.get() }, S { "studio song, no modulation", plain.get() }, S { "studio song, modulated", moved.get() } })
        for (int step : { 0, 32 })
        {
            const auto a = take (*x.s, step, 256, total); double w = 0; std::string bits; for (int b : { 64, 128, 333, 512, 0 }) { const auto c = take (*x.s, step, b, total); w = std::max (w, worst (a, c)); bits += std::memcmp (a.data(), c.data(), a.size() * 4) == 0 ? "=" : "x"; }
            const auto now = take (*x.s, 0, 256, total);
            std::printf ("%-32s step %-4d buffers 64 128 333 512 irregular against 256: %s, furthest apart %.6f; against today's at 256: %.6f\n", x.n, step, bits.c_str(), w, worst (a, now));
        }
    // against the same song in buffers of one step: nothing to restore there
    { const auto a = take (*rest, 32, 32, total); double w = 0; for (int b : { 64, 128, 256, 512 }) w = std::max (w, worst (a, take (*rest, 32, b, total))); std::printf ("%s a control back where it is set when its offset is nothing: furthest from buffers of one step %.6f\n", w < 1e-5 ? "PASS" : "FAIL", w); }
    std::printf ("%s %ld allocations while rendering\n", allocs == 0 ? "PASS" : "FAIL", allocs.load());
}
