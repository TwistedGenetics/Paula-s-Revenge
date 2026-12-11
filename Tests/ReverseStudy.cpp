// Twisted Tracker - NEW-027 measurement: reverse against forward playback, per playback model. Measurements, not a test.
//
//   prv_reverse_study        exit 1 only if an invariant of the measurement itself fails (both directions sound, at the
//                            same frequency; the level difference is reported, not judged: linear interpolation
//                            dulls high frequencies and the nearest frame does not)
//
// NEW-027 (checkpoint 7 review s12; the Test Build 3 review: "prioritise NEW-027 measurement"): outside the band-limited-step
// path, renderVoice reads the nearest frame when playing backwards (d[floor(pos)]) but interpolates linearly forwards (and
// S950 integrates its stepped wave forwards). On the band-limited-step path (STEPPED on, not Akai) forwards places every
// change of level at its exact time, while backwards sets one level per output sample, at its start (checkpoint 11, by
// reading and by this study). This measures what both differences do to the sound and changes nothing:
// the engine is used as the app uses it, with no study switch, so every figure is today's playback.
//
// Material: a looped sine (a whole number of cycles in 1 s at the C-3 rate, so the loop is seamless both ways) at two
// frequencies, played at five pitches. Each render is analysed over 32768 output samples at 48 kHz (Blackman-Harris window):
//   fundamental: the power within 8 bins of the peak; residual: everything else above 20 Hz (images, aliasing, the
//   nearest-frame 'zipper', quantisation). Residual re the fundamental (dB) and the largest single spur (dBc).
// A sine played backwards is still a sine at the same frequency, so forward and reverse are compared directly: the reverse
// residual minus the forward residual is what the reverse branch adds (positive = reverse is dirtier).
//
// Not here (for the review): listening; whether nearest-frame reverse is intended on any model (S950's character) - an owner
// decision under the heritage policy; project compatibility of any change; cost.

#include <JuceHeader.h>
#include "../Source/engine/Player.h"
#include "../Source/engine/Song.h"
#include <algorithm>
#include <cmath>
#include <complex>
#include <cstdio>
#include <memory>
#include <vector>

using namespace prv;

namespace
{
constexpr double kOut = 48000.0, kRate = 16574.0;   // (made at the C-3 rate: C-3 plays the sample as written)
constexpr int kN = 32768;                           // analysis length (0.68 s at 48 kHz)
int failures = 0;
void check (bool ok, const char* what) { if (! ok) { ++failures; std::printf ("  ** INVARIANT FAILED: %s\n", what); } }
double db (double x) { return 10.0 * std::log10 (std::max (1e-30, x)); }   // (of a power ratio)

std::vector<int16_t> loopedSine (int hz)
{
    const int n = (int) kRate;   // 1 s: hz whole cycles, so the loop joins without a step
    std::vector<int16_t> d ((size_t) n);
    for (int i = 0; i < n; ++i) d[(size_t) i] = (int16_t) std::lround (30000.0 * 0.7 * std::sin (2.0 * prv::kPi * hz * i / kRate));
    return d;
}

struct Model { const char* name; PaulaOptions::Model model; bool stepped, eightBit; };
const Model kModels[] = {
    { "CLEAN, STEPPED off (linear)",   PaulaOptions::Model::Clean, false, false },
    { "A500, STEPPED off, 8-bit",      PaulaOptions::Model::A500,  false, true  },
    { "A1200, STEPPED off, 8-bit",     PaulaOptions::Model::A1200, false, true  },
    { "A4000, STEPPED off, 8-bit",     PaulaOptions::Model::A4000, false, true  },
    { "S950 (12-bit, stepped)",        PaulaOptions::Model::S950,  false, false },
    { "S1000 (16-bit)",                PaulaOptions::Model::S1000, false, false },
    { "CLEAN, STEPPED on (blep path)", PaulaOptions::Model::Clean, true,  false },
    { "A500, STEPPED on, 8-bit (blep)",PaulaOptions::Model::A500,  true,  true  },   // (the A500's default)
    { "A1200, STEPPED on, 8-bit (blep)",PaulaOptions::Model::A1200, true, true  },
};
struct Pitch { const char* name; int note; };
const Pitch kPitches[] = { { "C-1", 13 }, { "C-2", 25 }, { "C-3", 37 }, { "G-3", 44 }, { "C-4", 49 } };

std::vector<float> render (const std::vector<int16_t>& data, const Model& m, int note, bool reverse, int len)
{
    auto s = std::make_unique<Song>();
    s->numTracks = 4; s->tempo = 125; s->speed = 6;
    auto& in = s->instruments[0];
    in.data = data; in.volume = 64; in.volEnv.on = false;
    in.loopStart = 0; in.loopLength = (int) data.size();
    auto& c = s->blocks[0].at (0, 0);
    c = { (uint8_t) note, 1, 0, 0 };
    if (reverse) { c.cmd2 = cmdLetter ('U'); c.param2 = 1; }
    auto p = std::make_unique<Player>();
    p->setSampleRate (kOut); p->setSong (s.get());
    p->options.model = m.model; p->options.zeroOrderHold = m.stepped; p->options.eightBit = m.eightBit;
    p->options.crunch8ch = false; p->options.stereoSep = 0.0f;
    p->playBlock (0);
    std::vector<float> L ((size_t) len), R ((size_t) len);
    for (int at = 0; at < len; at += 256) p->render (L.data() + at, R.data() + at, std::min (256, len - at));
    return L;
}

void fft (std::vector<std::complex<double>>& a)
{
    const size_t n = a.size();
    for (size_t i = 1, j = 0; i < n; ++i)
    {
        size_t bit = n >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) std::swap (a[i], a[j]);
    }
    for (size_t len = 2; len <= n; len <<= 1)
    {
        const std::complex<double> w (std::cos (-2.0 * prv::kPi / (double) len), std::sin (-2.0 * prv::kPi / (double) len));
        for (size_t i = 0; i < n; i += len)
        {
            std::complex<double> wn (1.0, 0.0);
            for (size_t k = 0; k < len / 2; ++k, wn *= w)
            {
                const auto u = a[i + k], v = a[i + k + len / 2] * wn;
                a[i + k] = u + v; a[i + k + len / 2] = u - v;
            }
        }
    }
}

struct Result { double peakHz = 0, residualDb = 0, spurDbc = 0, rms = 0; };

Result analyse (const std::vector<float>& x, int from)
{
    std::vector<std::complex<double>> a ((size_t) kN);
    double rms = 0;
    for (int i = 0; i < kN; ++i)
    {
        const double t = 2.0 * prv::kPi * i / (kN - 1);
        const double w = 0.35875 - 0.48829 * std::cos (t) + 0.14128 * std::cos (2 * t) - 0.01168 * std::cos (3 * t);
        const double v = x[(size_t) (from + i)];
        rms += v * v;
        a[(size_t) i] = { v * w, 0.0 };
    }
    fft (a);
    const int half = kN / 2, lo = (int) std::ceil (20.0 * kN / kOut);
    std::vector<double> p ((size_t) half);
    for (int k = 0; k < half; ++k) p[(size_t) k] = std::norm (a[(size_t) k]);
    int pk = lo;
    for (int k = lo; k < half; ++k) if (p[(size_t) k] > p[(size_t) pk]) pk = k;
    double fund = 0, rest = 0, spur = 0;
    for (int k = lo; k < half; ++k)
    {
        if (std::abs (k - pk) <= 8) { fund += p[(size_t) k]; continue; }
        rest += p[(size_t) k];
    }
    // the largest spur: the highest local peak outside the fundamental, summed over its own main lobe (+-4 bins)
    for (int k = lo + 4; k < half - 4; ++k)
    {
        if (std::abs (k - pk) <= 12) continue;
        bool isPeak = true;
        for (int j = -4; j <= 4 && isPeak; ++j) if (j != 0 && p[(size_t) (k + j)] > p[(size_t) k]) isPeak = false;
        if (! isPeak) continue;
        double s = 0; for (int j = -4; j <= 4; ++j) s += p[(size_t) (k + j)];
        spur = std::max (spur, s);
    }
    Result r;
    r.peakHz = pk * kOut / kN;
    r.residualDb = db (rest / std::max (1e-30, fund));
    r.spurDbc = db (spur / std::max (1e-30, fund));
    r.rms = std::sqrt (rms / kN);
    return r;
}
} // namespace

int main()
{
    juce::ScopedJuceInitialiser_GUI juce;
    const int from = 4800, len = from + kN + 256;   // (from 100 ms in: past the attack)

    std::printf ("Twisted Tracker NEW-027: reverse against forward playback per model (measurements; nothing is switched or changed).\n");
    std::printf ("A looped sine, 32768 samples at 48 kHz from 100 ms in. 'res' = all non-fundamental power re the fundamental;\n");
    std::printf ("'spur' = the largest single spur re the fundamental; 'rev-fwd' = how much more residual the reverse branch has (dB);\n");
    std::printf ("'level' = the reverse render's RMS re the forward one (dB).\n\n");

    for (int hz : { 1000, 3500 })
    {
        const auto data = loopedSine (hz);
        std::printf ("%d Hz sine (as written; at C-3 it plays at %d Hz)\n", hz, hz);
        std::printf ("  %-31s %-4s %9s  %8s %8s  %8s %8s  %8s %7s\n", "model", "note", "out Hz", "fwd res", "fwd spur", "rev res", "rev spur", "rev-fwd", "level");
        for (const auto& m : kModels)
        {
            for (const auto& pt : kPitches)
            {
                const auto f = render (data, m, pt.note, false, len);
                const auto r = render (data, m, pt.note, true, len);
                const auto af = analyse (f, from), ar = analyse (r, from);
                const double diff = ar.residualDb - af.residualDb;
                const double level = 20.0 * std::log10 (ar.rms / af.rms);
                std::printf ("  %-31s %-4s %9.1f  %8.1f %8.1f  %8.1f %8.1f  %+8.1f %+7.2f\n", m.name, pt.name, af.peakHz, af.residualDb, af.spurDbc, ar.residualDb, ar.spurDbc, diff, level);
                // the measurement's own invariants: both directions sound, at the same frequency (the level is reported above)
                check (af.rms > 0.01 && ar.rms > 0.01, "both directions sound");
                check (std::abs (af.peakHz - ar.peakHz) <= 2.0 * kOut / kN, "forward and reverse at the same frequency");
            }
        }
        std::printf ("\n");
    }
    std::printf ("%s\n", failures == 0 ? "measurement invariants: all hold" : "measurement invariants: FAILED (see above)");
    return failures == 0 ? 0 : 1;
}
