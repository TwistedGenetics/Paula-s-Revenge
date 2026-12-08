// PB-005 / PB-006 (unwanted clicking in the 808 / 909): measurements, and the regression check.
//   prv_drum_click_test            one table per machine; exit 1 if a re-hit makes a jump the drum's own attack doesn't
//   prv_drum_click_test wav DIR    also writes each drum's first hit and worst re-hit (for listening)
// For each drum: one hit (its own attack: the largest sample-to-sample step in the first 3 ms - the sound the drum is meant
// to make), then the same drum hit again while it still rings, at several moments (so the re-hit lands on different parts of
// the wave). A re-hit's step is read in the 1 ms around it. "Added" is the step the re-hit makes beyond the drum's own
// attack: an edge that isn't part of the sound.
#include <JuceHeader.h>
#include "engine/DrumSynth.h"
#include <cstdio>
#include <vector>
#include <cmath>

using namespace prv;

static std::vector<float> render (bool is909, int slot, const std::vector<double>& hitsSec, double seconds, int vel = 127)
{
    DrumSynth d (is909);
    const double sr = 48000.0; const int block = 128;
    d.prepare (sr, block);
    d.setValues (drumPreset (is909, 0));
    const int total = (int) (seconds * sr);
    std::vector<float> out, l ((size_t) block), r ((size_t) block);
    for (int pos = 0; pos < total; pos += block)
    {
        for (double h : hitsSec) { const int at = (int) std::llround (h * sr); if (at >= pos && at < pos + block) d.noteOn (60 + slot, vel, at - pos); }
        std::fill (l.begin(), l.end(), 0.0f); std::fill (r.begin(), r.end(), 0.0f);
        d.render (l.data(), r.data(), block);
        for (int i = 0; i < block; ++i) out.push_back (0.5f * (l[(size_t) i] + r[(size_t) i]));
    }
    return out;
}
static float stepIn (const std::vector<float>& y, int from, int to)
{
    float m = 0;
    for (int i = std::max (1, from); i < std::min ((int) y.size(), to); ++i) m = std::max (m, std::abs (y[(size_t) i] - y[(size_t) i - 1]));
    return m;
}
static void wav (const juce::File& f, const std::vector<float>& y)
{
    f.deleteFile();
    if (auto os = f.createOutputStream())
        if (auto w = std::unique_ptr<juce::AudioFormatWriter> (juce::WavAudioFormat().createWriterFor (os.release(), 48000.0, 1, 24, {}, 0)))
        { const float* p = y.data(); w->writeFromFloatArrays (&p, 1, (int) y.size()); }
}

int main (int argc, char** argv)
{
    const bool wavs = argc > 2 && std::string (argv[1]) == "wav";
    const juce::File dir = wavs ? juce::File (argv[2]) : juce::File();
    if (wavs) dir.createDirectory();
    const int lat = kDecimatorLatency;
    const double gaps[] = { 0.0313, 0.0471, 0.0622, 0.0817, 0.1033, 0.1409 };
    int bad = 0;
    juce::MemoryBlock single;   // (every drum hit once, both machines: its hash shows a single hit is bit-for-bit what it was)
    for (bool is909 : { false, true })
    {
        std::printf ("%s   (steps as a fraction of full scale; drum's own attack = largest step in its first 3 ms)\n", is909 ? "909" : "808");
        std::printf ("  %-10s %10s %12s %10s %8s  %s\n", "drum", "own attack", "worst re-hit", "added", "at (ms)", "");
        for (int slot = 0; slot < drumSlots (is909); ++slot)
        {
            const auto one = render (is909, slot, { 0.01 }, 1.0);
            single.append (one.data(), one.size() * sizeof (float));
            const int h0 = (int) (0.01 * 48000) + lat;
            const float attack = stepIn (one, h0 - 8, h0 + 144);
            float worst = 0; double worstGap = 0; std::vector<float> worstY;
            for (double g : gaps)
            {
                const auto two = render (is909, slot, { 0.01, 0.01 + g }, 1.0);
                const int h1 = (int) std::llround ((0.01 + g) * 48000) + lat;
                const float s = stepIn (two, h1 - 24, h1 + 24);
                if (s > worst) { worst = s; worstGap = g; worstY = two; }
            }
            const float added = std::max (0.0f, worst - attack);
            // an edge of 2 % of full scale or more that the drum's own attack doesn't have. Checked for the ringing drums (kick,
            // toms, rim shot); the noise drums' figures differ from run to run of the noise and are shown for the record
            const auto kind = drumKind (is909, slot);
            const bool ringing = kind == drums::Kick || kind == drums::LowTom || kind == drums::MidTom || kind == drums::HiTom || kind == drums::Rim;
            const bool click = added > 0.02f && worst > attack * 1.5f;
            bad += (click && ringing) ? 1 : 0;
            std::printf ("  %-10s %10.4f %12.4f %10.4f %8.1f  %s\n", drumName (is909, slot), attack, worst, added, worstGap * 1000.0, click ? (ringing ? "RE-HIT CLICK" : "(noise drum: not checked)") : "");
            if (wavs) { wav (dir.getChildFile (juce::String (is909 ? "909_" : "808_") + drumName (is909, slot) + "_one.wav"), one);
                        wav (dir.getChildFile (juce::String (is909 ? "909_" : "808_") + drumName (is909, slot) + "_rehit.wav"), worstY); }
        }
    }
    std::printf ("single hits, every drum, both machines: SHA-256 %s\n", juce::SHA256 (single.getData(), single.getSize()).toHexString().substring (0, 16).toRawUTF8());
    std::printf (bad == 0 ? "no ringing drum's re-hit adds an edge beyond its own attack\n" : "%d ringing drums click when hit again\n", bad);
    return bad == 0 ? 0 : 1;
}
