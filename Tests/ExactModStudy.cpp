// Paula's Revenge - (PW.10, STUDY) EXACT MODULATION: does the sound depend on the buffer, and what does cutting the engine into short pieces change? Measurements only
#define main studio_main
#include "StudioLoadStudy.cpp"
#undef main
#include <cstring>
#include <random>
static std::vector<float> take (const Song& song, int step, int block, int total)
{
    auto p = std::make_unique<Player>(); p->setSampleRate (48000); p->exactStep = step;
    p->synths().factory = [] (int, const Instrument& in, double r) -> std::unique_ptr<PluginSynth> { if (in.isBuiltin()) return createBuiltinSynth (in, r); return std::make_unique<HostedSynth>(); };
    p->mixer().pluginFactory = [] (int, const FxSlot&, double) { return std::make_unique<HostedFx>(); };
    p->setSong (&song); p->synths().syncNow (song, 48000); p->mixer().syncEffectsNow (song.mixer); p->playBlock (0);
    std::vector<float> l ((size_t) total), r ((size_t) total); std::mt19937 g (3);
    for (int d = 0; d < total;) { const int n = std::min (total - d, block > 0 ? block : 1 + (int) (g() % 700)); p->render (l.data() + d, r.data() + d, n); d += n; }
    return l;
}
static double worst (const std::vector<float>& a, const std::vector<float>& b) { double w = 0; for (size_t i = 0; i < a.size(); ++i) w = std::max (w, (double) std::abs (a[i] - b[i])); return w; }
int main()
{
    auto square = [] { auto s = std::make_unique<Song>(); s->numTracks = 8; s->tempo = 125; auto& in = s->instruments[0]; for (int i = 0; i < 480; ++i) in.data.push_back ((int16_t) (14000 * std::sin (i * 6.283185 / 48))); in.loopStart = 0; in.loopLength = 480; in.volume = 48;
                       s->blocks[0].at (0, 0).note = 37; s->blocks[0].at (0, 0).instr = 1; auto& m = s->mixer.mods.mod[0]; m.source = ModSource::Lfo; m.p[0] = 0.5f; m.p[1] = 0.7f; m.p[3] = 1.0f; m.route[0].target = kModStripBase; m.route[0].param = 0; m.route[0].amount = 0.9f; return s; };
    const int total = 48000 * 6; const auto moved = studioSong (true), plain = studioSong (false); auto sq = square(); for (int shape = 0; shape < kLfoShapes; ++shape) if (std::string (lfoShapeName (shape)).find ("SQUARE") != std::string::npos) sq->mixer.mods.mod[0].p[0] = (float) shape / (float) (kLfoShapes - 1);
    struct S { const char* n; const Song* s; }; for (const auto& x : { S { "LFO on a track's volume", sq.get() }, S { "studio song, no modulation", plain.get() }, S { "studio song, modulated", moved.get() } })
        for (int step : { 0, 32, 64, 128 })
        {
            const auto a = take (*x.s, step, 256, total); double w = 0; std::string bits; for (int b : { 64, 128, 333, 512, 0 }) { const auto c = take (*x.s, step, b, total); w = std::max (w, worst (a, c)); bits += std::memcmp (a.data(), c.data(), a.size() * 4) == 0 ? "=" : "x"; }
            const auto now = take (*x.s, 0, 256, total);
            std::printf ("%-28s step %-4d buffers 64 128 333 512 irregular against 256: %s, furthest apart %.6f; against today's at 256: %.6f\n", x.n, step, bits.c_str(), w, worst (a, now));
        }
}
