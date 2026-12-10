// Twisted Tracker - natural-termination guard study (Beta 3.1 checkpoint 6, PB-008). Measurements, not a test.
//
//   prv_end_guard_study       exit 1 only if an invariant fails
//
// A one-shot that stops while its data is away from zero ends on a step. Player::setEndGuardStudy arms DSP-Lab's round
// 13 proposal inside the engine, study-only: a raised-cosine gain over the last G ms of OUTPUT time, armed at the note's
// first sample when the end's value or slope passes the 'edge' rule, at most a quarter of the note's played length,
// never on a loop, a voice gain after quantisation (the sample data is never touched), heritage models only if asked.
// The app never arms it: with it off nothing changes a sample (heritage.baseline, 152 renders).
//
// What the checkpoint 5 review asked to be investigated (TASK.md section 6): forward and reverse, START and END
// offsets, pitches C-1 to C-5, pitch slides and vibrato, very short samples (and the quarter-length cap's energy
// change), the quantisation order (8-bit A500, 12-bit S950), band-limited step settling (STEPPED models), loops
// untouched, clean endings untouched, drum transients untouched, heritage off by default.
// Invariants: a clean ending, a loop, and every heritage model without heritageToo render bit-identically with the guard
// armed; the attack (the first 5 ms) of every note is bit-identical.

#include <JuceHeader.h>
#include "../Source/engine/Player.h"
#include "../Source/engine/Song.h"
#include <cmath>
#include <cstdio>
#include <memory>

using namespace prv;

namespace
{
constexpr double kOut = 48000.0, kRate = 16574.0;   // (the samples are made at the C-3 rate, so C-3 plays them as written)
using prv::kPi;
int failures = 0;
int gShortRule = 0;   // (R16 s3.6: 0 = checkpoint 6's quarter-length cap, 1 = round 14's 'no guard under 4 G')
void check (bool ok, const char* what) { if (! ok) { ++failures; std::printf ("  ** INVARIANT FAILED: %s\n", what); } }
double db (double x) { return 20.0 * std::log10 (std::max (1e-12, x)); }

struct Material { const char* name; std::vector<int16_t> data; bool loop; bool clean; };   // clean: its end is already clean

std::vector<int16_t> tone (double hz, double seconds, double endPhase, double amp = 0.8)
{
    // a tone whose LAST frame is at endPhase of its cycle (0.25: a crest; 0: a zero crossing, rising steeply)
    const int n = (int) std::lround (seconds * kRate);
    std::vector<int16_t> d ((size_t) n);
    for (int i = 0; i < n; ++i) d[(size_t) i] = (int16_t) std::lround (30000.0 * amp * std::sin (2 * kPi * (endPhase + hz * (i - (n - 1)) / kRate)));
    return d;
}

std::vector<Material> materials()
{
    std::vector<Material> m;
    m.push_back ({ "sub 55 Hz ending at a crest",        tone (55.0, 0.4, 0.25), false, false });
    m.push_back ({ "1 kHz ending at zero, steep",         tone (1000.0, 0.2, 0.0), false, false });
    {
        auto d = tone (30.0, 0.4, 0.0);   // (a 30 Hz sub ending at zero: gentle - its last step is under the edge rule's -40 dBFS)
        m.push_back ({ "sub 30 Hz ending at zero (gentle)", d, false, true });
    }
    {
        // a hit that has died away: a kick to silence
        std::vector<int16_t> d;
        for (int i = 0; i < (int) (0.5 * kRate); ++i) { const double t = i / kRate; d.push_back ((int16_t) std::lround (30000.0 * 0.95 * std::sin (2 * kPi * (50.0 * t + 170.0 * 0.012 * (1.0 - std::exp (-t / 0.012)))) * std::exp (-t / 0.04))); }
        m.push_back ({ "kick, died away", d, false, true });
    }
    {
        // a break whose END falls inside a hit: noise and a body, cut mid-sound
        juce::Random rnd (5);
        std::vector<int16_t> d;
        for (int i = 0; i < (int) (0.25 * kRate); ++i) { const double t = i / kRate; d.push_back ((int16_t) std::lround (30000.0 * (0.5 * (rnd.nextFloat() * 2.0f - 1.0f) + 0.4 * std::sin (2 * kPi * 70.0 * t)) * std::exp (-t / 0.4))); }
        m.push_back ({ "break, END inside a hit", d, false, false });
    }
    m.push_back ({ "short: 1 ms at a crest",  tone (250.0, 0.001, 0.25), false, false });
    m.push_back ({ "short: 3 ms at a crest",  tone (250.0, 0.003, 0.25), false, false });
    m.push_back ({ "short: 10 ms at a crest", tone (250.0, 0.010, 0.25), false, false });
    m.push_back ({ "sub 55 Hz, LOOPED",       tone (55.0, 0.4, 0.25), true, true });
    return m;
}

struct Model { const char* name; PaulaOptions::Model model; bool stepped, eightBit, heritage; };
const Model kModels[] = {
    { "CLEAN linear",       PaulaOptions::Model::Clean, false, false, false },
    { "CLEAN stepped",      PaulaOptions::Model::Clean, true,  false, false },
    { "A500 8-bit stepped", PaulaOptions::Model::A500,  true,  true,  true  },
    { "S950 (12-bit)",      PaulaOptions::Model::S950,  true,  false, true  },
};

struct Play { int note = 37; bool reverse = false; int start = 0, end = 0; uint8_t cmd = 0, param = 0; };

std::vector<float> render (const Material& mat, const Model& m, const Play& pl, double guardMs, bool heritageToo, int len, int* armed = nullptr)
{
    auto s = std::make_unique<Song>();
    s->numTracks = 4; s->tempo = 125; s->speed = 6;
    auto& in = s->instruments[0];
    in.data = mat.data; in.volume = 64; in.volEnv.on = false;
    in.loopStart = 0; in.loopLength = mat.loop ? (int) mat.data.size() : 0;
    in.playStart = pl.start; in.playEnd = pl.end;
    auto& c = s->blocks[0].at (0, 0);
    c = { (uint8_t) pl.note, 1, pl.cmd, pl.param };
    if (pl.reverse) { c.cmd2 = cmdLetter ('U'); c.param2 = 1; }
    if (pl.cmd != 0) for (int l = 1; l < 16; ++l) { auto& k = s->blocks[0].at (l, 0); k.cmd = pl.cmd; k.param = pl.param; }   // (the slide goes on into the end)
    auto p = std::make_unique<Player>();
    p->setSampleRate (kOut); p->setSong (s.get());
    p->options.model = m.model; p->options.zeroOrderHold = m.stepped; p->options.eightBit = m.eightBit;
    p->options.crunch8ch = false; p->options.stereoSep = 0.0f;
    p->setEndGuardStudy (guardMs, heritageToo);
    p->setEndGuardStudyOptions (false, gShortRule);
    p->playBlock (0);
    std::vector<float> L ((size_t) len), R ((size_t) len);
    for (int at = 0; at < len; at += 256) p->render (L.data() + at, R.data() + at, std::min (256, len - at));
    if (armed != nullptr) *armed = p->endGuardsArmed;
    return L;
}

int lastSound (const std::vector<float>& v) { for (int i = (int) v.size() - 1; i >= 0; --i) if (std::abs (v[(size_t) i]) > 1e-7f) return i; return 0; }
float peak (const std::vector<float>& v) { float m = 0; for (float x : v) m = std::max (m, std::abs (x)); return m; }
// the click at the end: the largest second difference around where the note stops (a step of size a shows as a)
float endCorner (const std::vector<float>& v, int e)
{
    float m = 0;
    for (int i = std::max (2, e - 48); i < std::min ((int) v.size(), e + 48); ++i) m = std::max (m, std::abs (v[(size_t) i] - 2.0f * v[(size_t) i - 1] + v[(size_t) i - 2]));
    return m;
}
// the note's own corners, in the middle half of it: the floor the end click is compared with (a tone has corners of its own)
float contentCorner (const std::vector<float>& v, int e)
{
    float m = 0;
    for (int i = std::max (2, e / 4); i < std::min ((int) v.size(), 3 * e / 4); ++i) m = std::max (m, std::abs (v[(size_t) i] - 2.0f * v[(size_t) i - 1] + v[(size_t) i - 2]));
    return std::max (m, 1e-7f);
}
double energy (const std::vector<float>& v) { double e = 0; for (float x : v) e += (double) x * x; return e; }
// the guard acts only inside the note's last quarter: everything before it, and at most the first 5 ms, must be identical
bool attackSame (const std::vector<float>& a, const std::vector<float>& b, int end)
{
    const int n = std::min (240, (int) (0.75 * end) - 2);
    for (int i = 0; i < n; ++i) if (a[(size_t) i] != b[(size_t) i]) return false;
    return true;
}
} // namespace

int main()
{
    juce::ScopedJuceInitialiser_GUI juce;
    const auto mats = materials();
    const int len = 4 * 48000;   // (a 0.5 s sample at C-1 lasts 2 s)

    std::printf ("Twisted Tracker natural-termination guard study (in-engine, study-only). Click at the end = the largest second\n");
    std::printf ("difference within 1 ms of where the note stops, over the largest one in the middle half of the note (its own\n");
    std::printf ("corners), in dB: above 0 the end adds a corner the sound doesn't have. Energy = the whole note against no guard.\n\n");

    // ---- 1. every material, forward and reverse, five pitches, CLEAN linear, guard 1 and 2 ms
    std::printf ("1  CLEAN linear: forward / reverse, C-1 .. C-5\n");
    for (const auto& mat : mats)
        for (bool rev : { false, true })
        {
            std::printf ("   %-36s %s\n", mat.name, rev ? "REVERSE" : "forward");
            for (int note : { 13, 25, 37, 49, 61 })
            {
                Play pl; pl.note = note; pl.reverse = rev;
                const auto off = render (mat, kModels[0], pl, 0.0, false, len);
                const int e = lastSound (off);
                const float floor = contentCorner (off, e);
                std::printf ("     C-%d  none %+6.1f", (note - 1) / 12, db (endCorner (off, e) / floor));
                for (double g : { 1.0, 2.0 })
                {
                    int armed = 0;
                    const auto on = render (mat, kModels[0], pl, g, false, len, &armed);
                    std::printf (" | %.0f ms %+6.1f  energy %+5.1f dB%s", g, db (endCorner (on, e) / floor), 10.0 * std::log10 (std::max (1e-30, energy (on)) / std::max (1e-30, energy (off))), armed ? "" : " (not armed)");
                    // (a clean ending stays untouched: forward only - played in reverse, a decayed sound ends at its attack)
                    if ((mat.clean && ! rev) || mat.loop) check (on == off, "a clean ending or a loop is left bit-identical");
                    check (attackSame (on, off, e), "the attack (first 5 ms) is untouched");
                }
                std::printf ("\n");
            }
        }

    // ---- 2. START / END offsets inside the break, at C-3
    {
        std::printf ("\n2  START / END inside the break (C-3, CLEAN linear)\n");
        const auto& brk = mats[4];
        const int n = (int) brk.data.size();
        for (const auto& se : { std::pair<int, int> { n / 4, n / 2 }, std::pair<int, int> { n / 3, 3 * n / 4 }, std::pair<int, int> { 100, n / 5 } })
        {
            Play pl; pl.start = se.first; pl.end = se.second;
            const auto off = render (brk, kModels[0], pl, 0.0, false, len);
            const int e = lastSound (off);
            const float floor = contentCorner (off, e);
            const auto on = render (brk, kModels[0], pl, 2.0, false, len);
            std::printf ("   START %5d END %5d: none %+6.1f dB | 2 ms %+6.1f dB\n", se.first, se.second, db (endCorner (off, e) / floor), db (endCorner (on, e) / floor));
            check (attackSame (on, off, e), "the attack is untouched (START/END)");
        }
    }

    // ---- 3. pitch moving during the guard: portamento up / down and vibrato on the note's own line, at C-3
    {
        std::printf ("\n3  pitch moving into the end (sub ending at a crest; 1xx / 2xx portamento, 4xy vibrato)\n");
        for (const auto& pc : { std::pair<uint8_t, uint8_t> { 1, 0x08 }, std::pair<uint8_t, uint8_t> { 2, 0x08 }, std::pair<uint8_t, uint8_t> { 4, 0x8F } })
        {
            Play pl; pl.cmd = pc.first; pl.param = pc.second;
            const auto off = render (mats[0], kModels[0], pl, 0.0, false, len);
            const int e = lastSound (off);
            const float floor = contentCorner (off, e);
            const auto on = render (mats[0], kModels[0], pl, 2.0, false, len);
            std::printf ("   %X%02X: ends at %.3f s (no slide: %.3f s)  none %+6.1f dB | 2 ms %+6.1f dB\n", pc.first, pc.second, e / kOut,
                         lastSound (render (mats[0], kModels[0], Play {}, 0.0, false, len)) / kOut, db (endCorner (off, e) / floor), db (endCorner (on, e) / floor));
        }
    }

    // ---- 4. the models: quantisation order and band-limited steps; heritage off unless asked
    {
        std::printf ("\n4  models (sub ending at a crest, C-3, 2 ms): heritage models change only with heritageToo\n");
        const int e = lastSound (render (mats[0], kModels[0], Play {}, 0.0, false, len));   // (where the note stops: an output filter rings on after it)
        for (const auto& m : kModels)
        {
            Play pl;
            const auto off = render (mats[0], m, pl, 0.0, false, len);
            const float floor = contentCorner (off, e);
            const auto on = render (mats[0], m, pl, 2.0, false, len);
            const auto her = render (mats[0], m, pl, 2.0, true, len);
            std::printf ("   %-20s none %+6.1f dB | guard %+6.1f dB%s | with heritageToo %+6.1f dB\n", m.name, db (endCorner (off, e) / floor),
                         db (endCorner (on, e) / floor), on == off ? " (unchanged)" : "", db (endCorner (her, e) / floor));
            if (m.heritage) check (on == off, "a heritage model is untouched unless heritageToo");
        }
    }

    // ---- 5. (checkpoint 9, DSP-Lab R16 s3.6) the short-note rule: shortRule 0 (the guard at most a quarter of the note) against
    //         1 (no guard on a note shorter than 4 G), on very short percussion and high pitches, where the two differ
    {
        std::printf ("\n5  R16 s3.6: shortRule 0 (quarter cap) against 1 (no guard under 4 G), CLEAN linear, forward\n");
        std::vector<Material> shorts;
        {
            std::vector<int16_t> d; uint32_t r = 5;   // (a 6 ms noise hat, cut off at full level)
            for (int i = 0; i < (int) (0.006 * kRate); ++i) { r = r * 1664525u + 1013904223u; d.push_back ((int16_t) ((int) (r >> 17) - 16384)); }
            shorts.push_back ({ "hat 6 ms, cut off (noise)", d, false, false });
        }
        shorts.push_back ({ "blip 20 ms, 1 kHz ending at a crest", tone (1000.0, 0.020, 0.25), false, false });
        shorts.push_back (mats[0]);
        for (const auto& mat : shorts)
        {
            std::printf ("   %-36s\n", mat.name);
            for (int note : { 37, 49, 61 })
            {
                Play pl; pl.note = note;
                gShortRule = 0;
                const auto off = render (mat, kModels[0], pl, 0.0, false, len);
                const int e = lastSound (off);
                const float floor = contentCorner (off, e);
                std::printf ("     C-%d (%5.1f ms)  none %+6.1f", (note - 1) / 12, 1000.0 * e / kOut, db (endCorner (off, e) / floor));
                for (double g : { 1.0, 2.0 })
                    for (int rule : { 0, 1 })
                    {
                        gShortRule = rule; int armed = 0;
                        const auto on = render (mat, kModels[0], pl, g, false, len, &armed);
                        std::printf (" | %.0f ms r%d %+6.1f %+5.1f dB%s", g, rule, db (endCorner (on, e) / floor),
                                     10.0 * std::log10 (std::max (1e-30, energy (on)) / std::max (1e-30, energy (off))), armed ? "" : " (off)");
                        if (e > (int) (0.010 * kOut)) check (attackSame (on, off, e), "the attack is untouched (shortRule)");   // (a note under 10 ms is all attack)
                    }
                std::printf ("\n");
            }
        }
        gShortRule = 0;
        std::printf ("   (columns: guard length, rule, end corner against the note's own, energy against no guard; '(off)': not armed)\n");
        std::printf ("   Round 14's end-guard table (DSP-Lab product test 08 s3) and round 13's 1e-5 check are DSP-Lab's reference runs:\n");
        std::printf ("   not reproduced here (their definitions are not in the handovers the product holds; asked of DSP-Lab).\n");
    }

    std::printf ("\n%s\n", failures == 0 ? "All invariants hold." : "INVARIANTS FAILED.");
    return failures == 0 ? 0 : 1;
}
