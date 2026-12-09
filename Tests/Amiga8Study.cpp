// Twisted Tracker - Amiga 8-bit playback study (Beta 3.1, PB-009). Not a test: it changes nothing and judges nothing.
//
//   prv_amiga8_study [DIR]     print the measurements; with DIR also write amiga8_study.csv there
//
// The owner reported a "suspected deterioration in Amiga 8-bit playback". The player source is byte-identical to Private
// Beta 1 and the 152 heritage reference renders are unchanged, so this looks at what those renders do NOT cover:
//   1. the audio device's sample rate (the references are all 48 kHz): 44.1 / 48 / 88.2 / 96 / 192 kHz
//   2. the settings on the bottom row and how they combine: model, STEPPED, 8-BIT, LED, 8CH GRIT
//   3. instrument settings that change the path: volume below 64 (Paula's volume grid), the envelope
//   4. live (the app's audio callback, several block sizes) against offline (the player alone, one call)
// Measured per render: level (RMS), the share of the energy in three bands, and the 8-bit residue (the render minus the same
// render with 8-BIT off) relative to the signal. A setting or a rate that "deteriorates" 8-bit playback would show as a level,
// band share or residue that moves with it when it should not.
#include <JuceHeader.h>
#include "../Source/PluginProcessor.h"
#include "../Source/engine/Player.h"
#include "../Source/engine/Song.h"
#include <cmath>
#include <complex>
#include <cstdio>

using namespace prv;

namespace
{
const double kPiD = juce::MathConstants<double>::pi;

// 8-bit material held as 16-bit (every value a multiple of 256), as a sample loaded from an Amiga module is
std::vector<int16_t> material (int which)
{
    std::vector<int16_t> d;
    juce::Random rng (1234);
    const int n = 16384;
    for (int i = 0; i < n; ++i)
    {
        double v = 0;
        if (which == 0 || which == 3)       // a drum-like hit: a falling tone under a noise burst, repeating four times
        {
            const int k = i % 4096;
            const double t = k / 4096.0;
            v = 0.75 * std::sin (2 * kPiD * (40.0 * t + 6.0 * std::exp (-t * 12.0))) * std::exp (-t * 5.0)
              + 0.35 * (rng.nextDouble() * 2 - 1) * std::exp (-t * 18.0);
        }
        else if (which == 1)  // a bass note with harmonics (a looped waveform)
            v = 0.5 * std::sin (2 * kPiD * i / 128.0) + 0.25 * std::sin (2 * kPiD * i / 64.0) + 0.12 * std::sin (2 * kPiD * i / 32.0);
        else                  // a quiet tail (-30 dBFS): where 8 bits are heard most
            v = 0.0316 * std::sin (2 * kPiD * i / 64.0);
        const int q = (int) std::lround (std::clamp (v, -1.0, 1.0) * 127.0);
        if (which == 3) d.push_back ((int16_t) std::lround (std::clamp (v, -1.0, 1.0) * 32512.0));   // the same hit as a 16-bit sample
        else d.push_back ((int16_t) (q * 256));
    }
    return d;
}
const char* const kMaterial[] = { "drum hits (8-bit sample)", "bass loop (8-bit sample)", "quiet tone (8-bit sample)", "drum hits (16-bit sample: 8-BIT has bits to drop)" };

struct Setup { const char* name; PaulaOptions::Model model; bool stepped, eightBit, led, grit; int volume; bool env; };
const Setup kSetups[] = {
    { "A500 STEPPED 8-BIT (default)", PaulaOptions::Model::A500,  true,  true,  false, false, 64, false },
    { "A500 STEPPED 8-BIT LED",       PaulaOptions::Model::A500,  true,  true,  true,  false, 64, false },
    { "A500 smooth 8-BIT",            PaulaOptions::Model::A500,  false, true,  false, false, 64, false },
    { "A500 STEPPED 8-BIT 8CH GRIT",  PaulaOptions::Model::A500,  true,  true,  false, true,  64, false },
    { "A500 STEPPED 8-BIT volume 32", PaulaOptions::Model::A500,  true,  true,  false, false, 32, false },
    { "A500 STEPPED 8-BIT envelope",  PaulaOptions::Model::A500,  true,  true,  false, false, 64, true  },
    { "A1200 STEPPED 8-BIT",          PaulaOptions::Model::A1200, true,  true,  false, false, 64, false },
    { "A4000 STEPPED 8-BIT",          PaulaOptions::Model::A4000, true,  true,  false, false, 64, false },
    { "CLEAN STEPPED 8-BIT",          PaulaOptions::Model::Clean, true,  true,  false, false, 64, false },
};
const double kRates[] = { 44100.0, 48000.0, 88200.0, 96000.0, 192000.0 };

Song songFor (const Setup& s, int mat, bool eightBitSong)
{
    juce::ignoreUnused (eightBitSong);
    Song song;
    song.numTracks = 8;
    auto& in = song.instruments[0];
    in.data = material (mat); in.loopStart = 0; in.loopLength = (int) in.data.size(); in.volume = 64;
    if (s.env) { in.volEnv.on = true; in.volEnv.attack = 0.0f; in.volEnv.decay = 0.3f; in.volEnv.sustain = 1.0f; in.volEnv.release = 0.2f; }
    song.blocks[0].at (0, 0) = { (uint8_t) 37, 1, 0xC, (uint8_t) s.volume };
    if (s.grit) song.blocks[0].at (0, 4) = { (uint8_t) 44, 1, 0xC, (uint8_t) s.volume };
    song.ledFilterAtStart = s.led;
    return song;
}

void setOptions (Player& p, const Setup& s, bool eightBit)
{
    p.options.model = s.model; p.options.zeroOrderHold = s.stepped; p.options.eightBit = eightBit;
    p.options.crunch8ch = s.grit; p.options.stereoSep = 0.0f;
}

// the player alone, in one call: what RENDER WAV does
std::vector<float> offline (const Setup& s, int mat, double rate, bool eightBit)
{
    Song song = songFor (s, mat, eightBit);
    auto p = std::make_unique<Player>(); p->setSampleRate (rate); p->setSong (&song);
    setOptions (*p, s, eightBit);
    p->playBlock (0);
    const int len = (int) (rate * 0.5);
    std::vector<float> L ((size_t) len), R ((size_t) len);
    p->render (L.data(), R.data(), len);
    return L;
}

// the app's audio callback, block by block
std::vector<float> live (const Setup& s, int mat, double rate, int block)
{
    auto proc = std::make_unique<PaulaProcessor>();
    proc->prepareToPlay (rate, block);
    proc->replaceSong (songFor (s, mat, true));
    proc->withLock ([&] { setOptions (proc->player, s, true); proc->player.playBlock (0); });
    const int len = (int) (rate * 0.5);
    std::vector<float> out;
    juce::MidiBuffer midi;
    while ((int) out.size() < len)
    {
        juce::AudioBuffer<float> buf (2, block); buf.clear();
        proc->processBlock (buf, midi);
        out.insert (out.end(), buf.getReadPointer (0), buf.getReadPointer (0) + block);
    }
    out.resize ((size_t) len);
    return out;
}

double rmsDb (const std::vector<float>& v)
{
    double e = 0; for (float x : v) e += (double) x * x;
    return 10.0 * std::log10 (std::max (1e-30, e / (double) std::max<size_t> (1, v.size())));
}

void fft (std::vector<std::complex<double>>& a)
{
    const size_t n = a.size();
    for (size_t i = 1, j = 0; i < n; ++i) { size_t bit = n >> 1; for (; j & bit; bit >>= 1) j ^= bit; j ^= bit; if (i < j) std::swap (a[i], a[j]); }
    for (size_t len = 2; len <= n; len <<= 1)
    {
        const std::complex<double> wl = std::polar (1.0, -2 * kPiD / (double) len);
        for (size_t i = 0; i < n; i += len)
        {
            std::complex<double> w (1.0);
            for (size_t k = 0; k < len / 2; ++k) { const auto u = a[i + k], t = a[i + k + len / 2] * w; a[i + k] = u + t; a[i + k + len / 2] = u - t; w *= wl; }
        }
    }
}

// share of the energy below 4 kHz, 4-10 kHz and 10-20 kHz (dB relative to the whole 0-20 kHz)
struct Bands { double low, mid, high; };
Bands bands (const std::vector<float>& v, double rate)
{
    size_t n = 1; while (n * 2 <= v.size()) n *= 2;
    std::vector<std::complex<double>> a (n);
    for (size_t i = 0; i < n; ++i) a[i] = (double) v[i] * (0.5 - 0.5 * std::cos (2 * kPiD * (double) i / (double) n));
    fft (a);
    double e[3] = { 0, 0, 0 };
    for (size_t k = 1; k < n / 2; ++k)
    {
        const double f = (double) k * rate / (double) n;
        if (f >= 20000.0) break;
        e[f < 4000.0 ? 0 : f < 10000.0 ? 1 : 2] += std::norm (a[k]);
    }
    const double tot = std::max (1e-30, e[0] + e[1] + e[2]);
    return { 10 * std::log10 (std::max (1e-30, e[0]) / tot), 10 * std::log10 (std::max (1e-30, e[1]) / tot), 10 * std::log10 (std::max (1e-30, e[2]) / tot) };
}
} // namespace

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    const juce::File dir = argc > 1 ? juce::File::getCurrentWorkingDirectory().getChildFile (argv[1]) : juce::File();
    if (dir != juce::File()) dir.createDirectory();
    juce::String csv = "material,setup,rate,level dB,below 4k dB,4-10k dB,10-20k dB,8-bit residue dB\n";

    std::printf ("AMIGA 8-BIT PLAYBACK STUDY (PB-009). Nothing here is a pass or a fail.\n");
    std::printf ("level = RMS; bands = share of the 0-20 kHz energy; residue = (8-BIT on) minus (8-BIT off), relative to the signal.\n");

    // ---- 1 to 3: every setup at every device rate
    double worstLevel = 0, worstBand = 0, worstResidue = 0;
    for (int mat = 0; mat < 4; ++mat)
    {
        std::printf ("\n=== %s\n", kMaterial[mat]);
        std::printf ("  %-30s %8s  %8s %8s %8s %8s  %8s\n", "setup", "rate", "level", "<4k", "4-10k", "10-20k", "residue");
        for (const auto& s : kSetups)
        {
            double lv[5], hi[5], rs[5];
            for (int r = 0; r < 5; ++r)
            {
                const auto on = offline (s, mat, kRates[r], true);
                const auto off = offline (s, mat, kRates[r], false);
                std::vector<float> d (on.size()); for (size_t i = 0; i < on.size(); ++i) d[i] = on[i] - off[i];
                const auto b = bands (on, kRates[r]);
                lv[r] = rmsDb (on); hi[r] = b.mid; rs[r] = rmsDb (d) - rmsDb (off);
                std::printf ("  %-30s %8.0f  %8.2f %8.2f %8.2f %8.2f  %8.2f\n", r == 0 ? s.name : "", kRates[r], lv[r], b.low, b.mid, b.high, rs[r]);
                csv << kMaterial[mat] << "," << s.name << "," << kRates[r] << "," << lv[r] << "," << b.low << "," << b.mid << "," << b.high << "," << rs[r] << "\n";
            }
            auto spread = [] (const double* x) { double lo = x[0], h = x[0]; for (int i = 1; i < 5; ++i) { lo = std::min (lo, x[i]); h = std::max (h, x[i]); } return h - lo; };
            std::printf ("  %-30s across the rates: level %.2f dB, 4-10k share %.2f dB, residue %.2f dB\n", "", spread (lv), spread (hi), spread (rs));
            worstLevel = std::max (worstLevel, spread (lv)); worstBand = std::max (worstBand, spread (hi)); worstResidue = std::max (worstResidue, spread (rs));
        }
    }
    std::printf ("\nLargest movement with the device rate, any setup, any material: level %.2f dB, 4-10 kHz share %.2f dB, 8-bit residue %.2f dB\n",
                 worstLevel, worstBand, worstResidue);

    // ---- 4: live against offline
    std::printf ("\n=== LIVE (the app's audio callback) AGAINST OFFLINE (the player in one call)\n");
    int differing = 0, compared = 0;
    double worstDiff = -400.0, quietestLive = 0.0;
    for (const auto& s : kSetups)
        for (double rate : { 44100.0, 48000.0, 96000.0 })
        {
            const auto ref = offline (s, 0, rate, true);
            for (int block : { 64, 256, 1024 })
            {
                const auto lv = live (s, 0, rate, block);
                double e = 0; const size_t n = std::min (ref.size(), lv.size());
                for (size_t i = 0; i < n; ++i) { const double x = (double) lv[i] - (double) ref[i]; e = std::max (e, std::abs (x)); }
                const double db = 20.0 * std::log10 (std::max (1e-20, e));
                ++compared; if (db > -100.0) ++differing;
                quietestLive = std::min (quietestLive, rmsDb (lv));
                worstDiff = std::max (worstDiff, db);
                if (db > -100.0) std::printf ("  %-30s %6.0f Hz block %4d: largest difference %7.1f dBFS   (live level %.2f dB, offline %.2f dB)\n", s.name, rate, block, db, rmsDb (lv), rmsDb (ref));
                csv << "live vs offline," << s.name << "," << rate << "," << block << "," << db << ",,,\n";
            }
        }
    std::printf ("  %d comparisons (9 setups x 3 rates x 3 block sizes): %d differ by more than -100 dBFS; largest difference %.1f dBFS (-400 = not one sample differs); quietest live render %.2f dB RMS (so it did play)\n", compared, differing, worstDiff, quietestLive);

    if (dir != juce::File()) dir.getChildFile ("amiga8_study.csv").replaceWithText (csv);
    return 0;
}
