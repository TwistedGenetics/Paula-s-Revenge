// Paula's Revenge - heritage playback reference (HERITAGE_DSP_POLICY.md)
//
//   prv_heritage_test write DIR   render every reference case to DIR (32-bit float WAV, mono, 48 kHz) and a manifest
//   prv_heritage_test check DIR   render again and compare with DIR: exit 1 if any case moved by more than -100 dBFS
//                                 (ctest heritage.baseline, against Tests/data/heritage_reference)
//
// The protected engines - the Amiga Paula models (A500, A1200, A4000, CLEAN) with STEPPED, 8-BIT and 8CH GRIT, the LED
// filter, and the Akai models (S950, S1000) - playing fixed test samples through the real Player. This is the approved sonic
// behaviour as it is today, kept as a regression baseline: the check fails on ANY change to it, including one that would
// measure as "cleaner". It judges nothing about fidelity (the measurements are characterisation only: tools/heritage_measure.py).
// The tolerance (1e-5, -100 dBFS) only absorbs floating-point differences between compilers and processors.
#include <JuceHeader.h>
#include "../Source/engine/Player.h"
#include "../Source/engine/Song.h"
#include <cmath>
#include <cstdio>

using namespace prv;

namespace
{
constexpr double kOut = 48000.0;
constexpr int kLen = 12000;   // 0.25 s of output per case

std::vector<int16_t> signalFor (const juce::String& name)
{
    std::vector<int16_t> d;
    const double pi = juce::MathConstants<double>::pi;
    if (name == "chip32")                                  // a 32-sample single-cycle sine: the classic chip waveform
        for (int i = 0; i < 32; ++i) d.push_back ((int16_t) std::lround (32000.0 * std::sin (2 * pi * i / 32)));
    else if (name == "sine")                               // a full-scale sine, 64 samples a cycle, 8192 samples
        for (int i = 0; i < 8192; ++i) d.push_back ((int16_t) std::lround (30000.0 * std::sin (2 * pi * i / 64.0)));
    else if (name == "quiet")                              // the same at -40 dBFS: quantisation made audible
        for (int i = 0; i < 8192; ++i) d.push_back ((int16_t) std::lround (327.0 * std::sin (2 * pi * i / 64.0)));
    else if (name == "sweep")                              // a log sweep from 1/512 to 1/2.5 of the sample's rate
    {
        double ph = 0;
        const int n = 16384;
        for (int i = 0; i < n; ++i)
        {
            const double f = std::exp (std::log (1.0 / 512) + (std::log (1.0 / 2.5) - std::log (1.0 / 512)) * i / n);
            ph += 2 * pi * f;
            d.push_back ((int16_t) std::lround (28000.0 * std::sin (ph)));
        }
    }
    else if (name == "clicks")                             // single-sample pulses every 256: the reconstruction itself
        for (int i = 0; i < 8192; ++i) d.push_back ((int16_t) (i % 256 == 0 ? 30000 : 0));
    return d;
}

struct Case { const char* name; PaulaOptions::Model model; bool stepped, eightBit, led; };
const Case kCases[] = {
    { "A500_default",     PaulaOptions::Model::A500,  true,  true,  false },   // the app's default: STEPPED + 8-BIT
    { "A500_led",         PaulaOptions::Model::A500,  true,  true,  true  },
    { "A500_16bit",       PaulaOptions::Model::A500,  true,  false, false },
    { "A500_interp",      PaulaOptions::Model::A500,  false, false, false },
    { "A1200_default",    PaulaOptions::Model::A1200, true,  true,  false },
    { "A4000_default",    PaulaOptions::Model::A4000, true,  true,  false },
    { "CLEAN_default",    PaulaOptions::Model::Clean, true,  true,  false },
    { "CLEAN_interp16",   PaulaOptions::Model::Clean, false, false, false },
    { "S950",             PaulaOptions::Model::S950,  true,  true,  false },   // (Akai: its own bit depth and stepping)
    { "S1000",            PaulaOptions::Model::S1000, true,  true,  false },
};
const char* const kSignals[] = { "chip32", "sine", "quiet", "sweep", "clicks" };
const int kNotes[] = { 25, 37, 49 };   // C-2, C-3, C-4

std::vector<float> render (const Case& c, const juce::String& sig, int note, bool grit)
{
    Song s;
    s.numTracks = 8;
    auto& in = s.instruments[0];
    in.data = signalFor (sig); in.loopStart = 0; in.loopLength = (int) in.data.size(); in.volume = 64;
    s.blocks[0].at (0, 0) = { (uint8_t) note, 1, 0xC, 64 };
    if (grit) s.blocks[0].at (0, 4) = { (uint8_t) (note + 7), 1, 0xC, 64 };   // (8CH GRIT: tracks 1 and 5 share a channel)
    s.ledFilterAtStart = c.led;
    Player p; p.setSampleRate (kOut); p.setSong (&s);
    p.options.model = c.model; p.options.zeroOrderHold = c.stepped; p.options.eightBit = c.eightBit;
    p.options.crunch8ch = grit; p.options.stereoSep = 0.0f;
    p.playBlock (0);
    std::vector<float> L ((size_t) kLen), R ((size_t) kLen);
    p.render (L.data(), R.data(), kLen);
    return L;
}

struct Item { juce::String file; std::vector<float> v; };
std::vector<Item> all()
{
    std::vector<Item> out;
    for (const auto& c : kCases)
        for (const auto* sig : kSignals)
            for (int note : kNotes)
                out.push_back ({ juce::String (c.name) + "_" + sig + "_n" + juce::String (note) + ".wav", render (c, sig, note, false) });
    // 8CH GRIT (two tracks mixed the OctaMED 8-channel way), on the default A500
    for (const auto* sig : { "sine", "sweep" })
        out.push_back ({ juce::String ("A500_grit_") + sig + "_n37.wav", render (kCases[0], sig, 37, true) });
    return out;
}

bool writeWav (const juce::File& f, const std::vector<float>& v)
{
    f.deleteFile();
    juce::WavAudioFormat wav;
    std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (new juce::FileOutputStream (f), kOut, 1, 32, {}, 0));
    if (! w) return false;
    juce::AudioBuffer<float> b (1, (int) v.size());
    b.copyFrom (0, 0, v.data(), (int) v.size());
    return w->writeFromAudioSampleBuffer (b, 0, b.getNumSamples());
}

bool readWav (const juce::File& f, std::vector<float>& v)
{
    juce::WavAudioFormat wav;
    std::unique_ptr<juce::AudioFormatReader> r (wav.createReaderFor (new juce::FileInputStream (f), true));
    if (! r) return false;
    juce::AudioBuffer<float> b (1, (int) r->lengthInSamples);
    r->read (&b, 0, (int) r->lengthInSamples, 0, true, false);
    v.assign (b.getReadPointer (0), b.getReadPointer (0) + b.getNumSamples());
    return true;
}
} // namespace

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    if (argc < 3) { std::printf ("usage: prv_heritage_test write|check DIR\n"); return 2; }
    const juce::String mode (argv[1]);
    const juce::File dir (argv[2]);
    const auto items = all();
    if (mode == "write")
    {
        dir.createDirectory();
        juce::String manifest = "# heritage playback reference: case, max |x|, rms\n";
        for (const auto& it : items)
        {
            if (! writeWav (dir.getChildFile (it.file), it.v)) { std::printf ("can't write %s\n", it.file.toRawUTF8()); return 1; }
            double pk = 0, ss = 0; for (float x : it.v) { pk = std::max (pk, (double) std::abs (x)); ss += (double) x * x; }
            manifest << it.file << " " << juce::String (pk, 6) << " " << juce::String (std::sqrt (ss / (double) it.v.size()), 6) << "\n";
        }
        dir.getChildFile ("MANIFEST.txt").replaceWithText (manifest);
        std::printf ("wrote %d reference cases to %s\n", (int) items.size(), dir.getFullPathName().toRawUTF8());
        return 0;
    }
    int bad = 0, missing = 0;
    double worst = 0;
    for (const auto& it : items)
    {
        std::vector<float> ref;
        if (! readWav (dir.getChildFile (it.file), ref)) { ++missing; std::printf ("MISSING %s\n", it.file.toRawUTF8()); continue; }
        double d = ref.size() == it.v.size() ? 0.0 : 1.0;
        for (size_t i = 0; i < std::min (ref.size(), it.v.size()); ++i) d = std::max (d, (double) std::abs (ref[i] - it.v[i]));
        worst = std::max (worst, d);
        if (d > 1e-5) { ++bad; std::printf ("CHANGED %s: largest difference %.3g (%.1f dBFS)\n", it.file.toRawUTF8(), d, 20 * std::log10 (d)); }
    }
    std::printf ("heritage baseline: %d cases, %d changed, %d missing; largest difference %.3g\n", (int) items.size(), bad, missing, worst);
    std::printf ("%s\n", bad == 0 && missing == 0 ? "HERITAGE BASELINE UNCHANGED" : "HERITAGE BASELINE CHANGED - an intentional characteristic may have been altered: owner approval needed (HERITAGE_DSP_POLICY.md)");
    return bad == 0 && missing == 0 ? 0 : 1;
}
