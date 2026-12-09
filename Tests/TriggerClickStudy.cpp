// Twisted Tracker - sample trigger study (Beta 3.1, Phase B: "clicking at the beginning of triggered samples")
//
//   prv_trigger_study [DIR]     measurements, not pass / fail. With DIR: every render as a 32-bit float WAV, and a CSV.
//
// What the sample engine itself does when a sample is triggered, through the real Player, for each playback model:
//   start     a sample triggered from silence. The largest step between two output samples in the first millisecond,
//             against the largest step once the sample is running. A sample that starts at zero should start with no step
//             larger than its own running steps; if it does, the engine adds a click. A sample that starts at its peak
//             carries its own step - that is the sample, and the hardware played it the same way.
//   retrigger the same note again on the same track while the first still sounds. Paula (and this engine) starts the new
//             note at once: the old one is cut where it is. The step there is measured against the running steps.
// Nothing here changes the product. It is evidence for DSP-Lab and the owner (PHASE_B_AUDIO_EVIDENCE.md).
#include <JuceHeader.h>
#include "../Source/engine/Player.h"
#include "../Source/engine/Song.h"
#include <cmath>
#include <cstdio>

using namespace prv;

namespace
{
constexpr double kOut = 48000.0;
constexpr int kLen = 24000;   // 0.5 s

std::vector<int16_t> signalFor (const juce::String& name)
{
    std::vector<int16_t> d;
    const double pi = juce::MathConstants<double>::pi;
    const int n = 16000;
    for (int i = 0; i < n; ++i)
    {
        const double ph = 2 * pi * i / 80.0;   // (80 samples a cycle: about 104 Hz at C-3 on an Amiga)
        double v = 0;
        if (name == "sine_from_zero") v = std::sin (ph);
        else if (name == "sine_from_peak") v = std::cos (ph);
        else if (name == "kick_from_zero") v = std::sin (2 * pi * 40.0 * (1.0 - std::exp (-i / 600.0))) * std::exp (-i / 4000.0);   // (a swept, decaying sine)
        else if (name == "dc_offset") v = 0.25 + 0.6 * std::sin (ph);   // (a recording with a DC offset: it starts off zero)
        d.push_back ((int16_t) std::lround (24000.0 * v));
    }
    return d;
}

struct Case { const char* name; PaulaOptions::Model model; bool stepped, eightBit; };
const Case kCases[] = {
    { "A500 (STEPPED, 8-BIT: the default)", PaulaOptions::Model::A500,  true,  true  },
    { "A1200 (STEPPED, 8-BIT)",             PaulaOptions::Model::A1200, true,  true  },
    { "A500 16-bit, interpolated",          PaulaOptions::Model::A500,  false, false },
    { "CLEAN 16-bit, interpolated",         PaulaOptions::Model::Clean, false, false },
    { "S950",                               PaulaOptions::Model::S950,  true,  true  },
    { "S1000",                              PaulaOptions::Model::S1000, true,  true  },
};

std::vector<float> render (const Case& c, const juce::String& sig, int retrigLine)
{
    Song s;
    s.numTracks = 8;
    auto& in = s.instruments[0];
    in.data = signalFor (sig); in.loopStart = 0; in.loopLength = 0; in.volume = 64;
    s.blocks[0].at (0, 0) = { 37, 1, 0xC, 64 };
    if (retrigLine > 0) s.blocks[0].at (retrigLine, 0) = { 37, 1, 0xC, 64 };
    Player p; p.setSampleRate (kOut); p.setSong (&s);
    p.options.model = c.model; p.options.zeroOrderHold = c.stepped; p.options.eightBit = c.eightBit;
    p.options.crunch8ch = false; p.options.stereoSep = 0.0f;
    p.playBlock (0);
    std::vector<float> L ((size_t) kLen), R ((size_t) kLen);
    p.render (L.data(), R.data(), kLen);
    return L;
}

float maxStep (const std::vector<float>& v, int from, int to)
{
    float m = 0;
    for (int i = std::max (1, from); i < std::min ((int) v.size(), to); ++i) m = std::max (m, std::abs (v[(size_t) i] - v[(size_t) i - 1]));
    return m;
}
float peak (const std::vector<float>& v) { float m = 0; for (float x : v) m = std::max (m, std::abs (x)); return m; }
int onset (const std::vector<float>& v, int from = 0) { for (int i = from; i < (int) v.size(); ++i) if (std::abs (v[(size_t) i]) > 1e-7f) return i; return -1; }

void writeWav (const juce::File& f, const std::vector<float>& v)
{
    f.deleteFile();
    juce::WavAudioFormat wav;
    std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (new juce::FileOutputStream (f), kOut, 1, 32, {}, 0));
    if (! w) return;
    juce::AudioBuffer<float> b (1, (int) v.size());
    b.copyFrom (0, 0, v.data(), (int) v.size());
    w->writeFromAudioSampleBuffer (b, 0, b.getNumSamples());
}
} // namespace

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    const juce::File dir = argc > 1 ? juce::File::getCurrentWorkingDirectory().getChildFile (argv[1]) : juce::File();
    if (dir != juce::File()) dir.createDirectory();
    juce::String csv = "model,sample,case,peak,first_sample,step_at_event,running_step,ratio,ratio_dB\n";
    const int ms = (int) (kOut / 1000.0);
    const int kRetrig = 2;   // (line 2: 240 ms at speed 6, 125 BPM)
    std::printf ("Sample trigger study: the largest step between two output samples at the event, against the largest while the\nsample is simply running (50-200 ms). 48 kHz, one track, C-3, full volume. Ratio 1.0 = no more than the sample's own.\n\n");
    std::printf ("%-36s %-16s %-10s %8s %10s %10s %10s %7s\n", "model", "sample", "case", "peak", "first", "step", "running", "ratio");
    for (const auto& c : kCases)
        for (const auto* sig : { "sine_from_zero", "kick_from_zero", "sine_from_peak", "dc_offset" })
        {
            const auto one = render (c, sig, 0);
            const int on = onset (one);
            const float run = maxStep (one, on + 50 * ms, on + 200 * ms);
            const float st = maxStep (one, std::max (1, on), on + ms);   // (the step INTO the first sample included)
            const float first = on >= 0 ? one[(size_t) on] : 0.0f;
            const float into = std::max (st, std::abs (first));
            auto line = [&] (const char* what, float pk, float fs, float step, float running)
            {
                const float ratio = running > 0 ? step / running : 0.0f;
                std::printf ("%-36s %-16s %-10s %8.4f %10.5f %10.5f %10.5f %7.2f\n", c.name, sig, what, (double) pk, (double) fs, (double) step, (double) running, (double) ratio);
                csv << juce::String (c.name).replace (",", ";") << "," << sig << "," << what << "," << pk << "," << fs << "," << step << "," << running << "," << ratio << "," << (ratio > 0 ? 20.0 * std::log10 ((double) ratio) : 0.0) << "\n";
            };
            line ("start", peak (one), first, into, run);
            const auto two = render (c, sig, kRetrig);
            // where the two renders part company is the retrigger
            int at = -1;
            for (int i = 0; i < kLen; ++i) if (std::abs (one[(size_t) i] - two[(size_t) i]) > 1e-7f) { at = i; break; }
            if (at > 0) line ("retrigger", peak (two), two[(size_t) at], maxStep (two, at, at + ms), run);
            if (dir != juce::File())
            {
                const auto base = juce::String (c.name).retainCharacters ("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789") + "_" + sig;
                writeWav (dir.getChildFile (base + "_start.wav"), one);
                writeWav (dir.getChildFile (base + "_retrigger.wav"), two);
            }
        }
    if (dir != juce::File()) dir.getChildFile ("trigger_study.csv").replaceWithText (csv);
    return 0;
}
