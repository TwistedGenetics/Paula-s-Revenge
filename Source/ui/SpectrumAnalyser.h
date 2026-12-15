// Paula's Revenge - (Mac feedback MF-005; POLAR's EQ page) the high-resolution spectrum analyser behind the EQ curve.
//  - The latest N samples (N = 4096, 8192 or 16384), Hann-windowed, one real FFT each display frame (~30 a second: frames overlap
//    by N minus the frame's hop - at 48 kHz and N = 8192, ~80 %); 0 dB = a full-scale sine (amplitude x 2 / the window's sum, as
//    the old analyser).
//  - Time: each bin's power averaged across frames (exponential; up quickly, down more slowly) - a noise floor that doesn't
//    flicker; the columns then rise at once and fall calmly as before, with the peak hold.
//  - Frequency: one display column per pixel on the log axis (20 Hz - 20 kHz). A column spanning several bins shows the highest of
//    them (peak-preserving: a narrow tone is never averaged away); a column narrower than a bin - the low end - takes the curve
//    through the bins round it (a cubic through their dB values: the analyser's own resolution, not invented detail - finer
//    detail there needs a bigger N, which is what the choice of N is for). Then the +4.5 dB / octave tilt round 1 kHz, as before.
//  - The FFT size: chosen from the sample rate so the window is ~170 ms (44.1 / 48 kHz: 8192; 88.2 / 96 kHz and up: 16384) - the
//    measured balance of low-frequency resolution, refresh latency and CPU (MAC_FEEDBACK_CANDIDATE.md, MF-005); setOrder() for tests.
// Display only, on the message thread: the samples come from the AudioTap (lock-free); nothing here touches the audio path.
// (MF-007) Shared by every spectrum display - the EQ pages, PARAMS' filter spectrum, an instrument's effect page and the main strip:
// SpectrumSource (what is analysed: leak-free, moving on into silence), SpectrumBallistics (how the columns and the peak hold move)
// and paintSpectrumTrace (the continuous trace, its fill and the peak hold), so they all respond and decay alike.
#pragma once

#include <JuceHeader.h>
#include <vector>
#include <cmath>
#include <algorithm>
#include "../engine/Utility.h"   // (AudioTap)

namespace prv::ui
{
class SpectrumAnalyser
{
public:
    // the order whose window is closest to ~170 ms at this rate (12..14: 4096..16384)
    static int orderFor (double sampleRate)
    {
        int best = 13; double bestErr = 1e9;
        for (int o = 12; o <= 14; ++o)
        {
            const double ms = 1000.0 * (double) (1 << o) / std::max (8000.0, sampleRate);
            const double err = std::abs (std::log (ms / 170.0));
            if (err < bestErr - 1e-9) { bestErr = err; best = o; }
        }
        return best;
    }
    void setOrder (int order)
    {
        order = juce::jlimit (12, 14, order);
        if (fft != nullptr && order == fftOrder) return;
        fftOrder = order;
        fft = std::make_unique<juce::dsp::FFT> (order);
        const int n = 1 << order;
        window.assign ((size_t) n, 0.0f);
        double sum = 0;
        for (int i = 0; i < n; ++i) { window[(size_t) i] = (float) (0.5 - 0.5 * std::cos (2.0 * juce::MathConstants<double>::pi * i / n)); sum += window[(size_t) i]; }
        norm = (float) (2.0 / sum);
        work.assign ((size_t) (2 * n), 0.0f);
        power.assign ((size_t) (n / 2 + 1), 0.0f);
        primed = false;
    }
    int order() const { return fftOrder; }
    int size() const { return 1 << fftOrder; }
    double binHz (double sampleRate) const { return sampleRate / (double) size(); }
    void reset() { std::fill (power.begin(), power.end(), 0.0f); primed = false; }

    // the latest size() samples of x (n of them; fewer: nothing), at sampleRate, into dB per column (columns across the log axis
    // fLo .. fHi - 20 Hz .. 20 kHz unless told - tilt applied). Returns false when there weren't enough samples
    bool analyse (const float* x, int n, double sampleRate, int columns, std::vector<float>& outDb, double fLo = 20.0, double fHi = 20000.0)
    {
        if (fft == nullptr) setOrder (orderFor (sampleRate));
        const int N = size();
        if (n < N || columns < 1) return false;
        const double t0 = juce::Time::getMillisecondCounterHiRes();
        const float* src = x + (n - N);
        for (int i = 0; i < N; ++i) work[(size_t) i] = src[i] * window[(size_t) i];
        std::fill (work.begin() + N, work.end(), 0.0f);
        fft->performFrequencyOnlyForwardTransform (work.data(), true);   // (magnitudes of bins 0 .. N/2)
        const int bins = N / 2 + 1;
        for (int k = 0; k < bins; ++k)
        {
            const float m = work[(size_t) k] * norm;
            const float pw = m * m;
            float& p = power[(size_t) k];
            if (! primed) p = pw;
            else p += (pw > p ? kAttack : kRelease) * (pw - p);   // (up quickly, down more slowly)
        }
        primed = true;
        // the bins in dB, then the columns
        dbBins.resize ((size_t) bins);
        for (int k = 0; k < bins; ++k) dbBins[(size_t) k] = 10.0f * std::log10 (std::max (1e-18f, power[(size_t) k]));
        const double bw = sampleRate / N;
        outDb.resize ((size_t) columns);
        for (int c = 0; c < columns; ++c)
        {
            const double f0 = fLo * std::pow (fHi / fLo, (double) c / columns), f1 = fLo * std::pow (fHi / fLo, (double) (c + 1) / columns);
            const double fc = std::sqrt (f0 * f1);
            const double k0 = f0 / bw, k1 = f1 / bw;
            float v;
            if (k1 - k0 >= 1.0)
            {
                // several bins in the column: the highest (peak-preserving)
                const int i0 = juce::jlimit (1, bins - 1, (int) std::ceil (k0)), i1 = juce::jlimit (i0, bins - 1, (int) std::floor (k1));
                v = dbBins[(size_t) i0];
                for (int i = i0 + 1; i <= i1; ++i) v = std::max (v, dbBins[(size_t) i]);
            }
            else
            {
                // narrower than a bin: the cubic (Catmull-Rom) through the bins round the column's centre
                const double kc = fc / bw;
                const int i = juce::jlimit (1, bins - 3, (int) std::floor (kc));
                const float t = (float) juce::jlimit (0.0, 1.0, kc - i);
                const float p0 = dbBins[(size_t) std::max (1, i - 1)], p1 = dbBins[(size_t) i], p2 = dbBins[(size_t) (i + 1)], p3 = dbBins[(size_t) (i + 2)];
                v = 0.5f * ((2 * p1) + (-p0 + p2) * t + (2 * p0 - 5 * p1 + 4 * p2 - p3) * t * t + (-p0 + 3 * p1 - 3 * p2 + p3) * t * t * t);
                v = juce::jlimit (std::min (p1, p2) - 6.0f, std::max (p1, p2), v);   // (no overshoot above the bins round it)
            }
            outDb[(size_t) c] = v + 4.5f * (float) std::log2 (fc / 1000.0);
        }
        lastMs = juce::Time::getMillisecondCounterHiRes() - t0;
        ++runs;
        return true;
    }
    double lastAnalysisMs() const { return lastMs; }   // (the last analyse(): FFT, averaging and the columns, measured)
    uint64_t analyses() const { return runs; }          // (MF-007 tests: how many were run - none while silent at the floor)
    // the averaged power's level at a frequency (dB, no tilt; tests)
    float binDbAt (double hz, double sampleRate) const
    {
        if (dbBins.empty()) return -180.0f;
        const int k = juce::jlimit (0, (int) dbBins.size() - 1, (int) std::lround (hz / binHz (sampleRate)));
        return dbBins[(size_t) k];
    }

private:
    static constexpr float kAttack = 0.7f, kRelease = 0.3f;   // per frame (~30 a second): ~0.1 s up, ~0.1 s down to -10 dB
    int fftOrder = 13;
    std::unique_ptr<juce::dsp::FFT> fft;
    std::vector<float> window, work, power, dbBins;
    float norm = 1.0f;
    bool primed = false;
    double lastMs = 0;
    uint64_t runs = 0;
};

// (MF-007) what a spectrum display analyses each frame: a continuous history of its source's samples, oldest first.
//  - From an AudioTap: only what was written after the source was chosen (restart()) - and not the first block after it, which may
//    have been on its way for the source before - so no instrument's or track's sound shows in another's display. A tap whose count
//    went back was cleared (a song loaded): the history starts again empty.
//  - From a FIFO (the main strip: the output): what came.
//  - Nothing coming (the player silent: its taps stop once nothing sounds, after every tail; or no audio running): silence(), so the
//    history moves on into silence at the real rate and the display falls to its floor instead of holding the last frame. Never
//    cleared on a note-off: a release, delay or reverb tail is sound and keeps coming through the tap.
class SpectrumSource
{
public:
    static constexpr int kHistory = 16384;   // (the largest analyser window: SpectrumAnalyser's order 14)
    void restart (uint32_t tapCount)
    {
        std::fill (hist.begin(), hist.end(), 0.0f);
        last = tapCount; skipFirst = true; silentSamples = kHistory;   // (empty: as much silence as it holds)
    }
    // the tap's samples since the last frame; true when there were any (false: nothing new - call silence())
    bool fromTap (const AudioTap& tap)
    {
        const uint32_t c = tap.count();
        if (c < last) { restart (c); skipFirst = false; return false; }   // (cleared: a song loaded)
        if (c == last) return false;
        uint32_t fresh = c - last;
        last = c;
        if (skipFirst) { skipFirst = false; return false; }               // (the block that was on its way when the source changed)
        fresh = std::min<uint32_t> (fresh, (uint32_t) kHistory);
        scratch.resize ((size_t) fresh);
        const int n = tap.read (scratch.data(), (int) fresh);
        push (scratch.data(), n);
        return n > 0;
    }
    void push (const float* x, int n)
    {
        if (n <= 0) return;
        n = std::min (n, kHistory);
        std::memmove (hist.data(), hist.data() + n, sizeof (float) * (size_t) (kHistory - n));
        std::copy (x, x + n, hist.data() + (kHistory - n));
        // (silence that arrives as samples - the output while nothing plays - counts as silence: below -140 dBFS, under every floor)
        int quiet = 0;
        while (quiet < n && std::abs (x[n - 1 - quiet]) < 1.0e-7f) ++quiet;
        silentSamples = quiet == n ? std::min (silentSamples + n, 1 << 30) : quiet;
    }
    void silence (int n)
    {
        if (n <= 0) return;
        n = std::min (n, kHistory);
        std::memmove (hist.data(), hist.data() + n, sizeof (float) * (size_t) (kHistory - n));
        std::fill (hist.data() + (kHistory - n), hist.data() + kHistory, 0.0f);
        silentSamples = std::min (silentSamples + n, 1 << 30);
    }
    // a frame with nothing new: silence for the time since the last frame (a quarter of a second at most)
    void silenceFor (double seconds, double sampleRate) { silence ((int) std::round (juce::jlimit (0.0, 0.25, seconds) * std::max (8000.0, sampleRate))); }
    const float* data() const { return hist.data(); }
    int  size() const { return kHistory; }
    bool allSilent() const { return silentSamples >= kHistory; }   // (the whole history is silence)
private:
    std::vector<float> hist = std::vector<float> ((size_t) kHistory, 0.0f), scratch;
    uint32_t last = 0;
    bool skipFirst = true;
    int silentSamples = kHistory;
};

// (MF-005 / MF-007) how a display's columns move, the same on every spectrum: up at once, down calmly - 1.2 dB a frame (~36 dB a
// second at ~30 frames a second) - and the peak hold 45 frames (1.5 s), then down 0.6 dB a frame; never under the display's floor.
// Every display reaches its floor once the analysed sound is silent: the columns within (top - floor) / 1.2 frames, the peak hold
// 45 frames later plus (top - floor) / 0.6
struct SpectrumBallistics
{
    std::vector<float> cols, peaks;
    std::vector<int> holds;
    static constexpr float kFall = 1.2f, kPeakFall = 0.6f;
    static constexpr int kHold = 45;
    void resize (int n, float floorDb)
    {
        if ((int) cols.size() == n) return;
        cols.assign ((size_t) n, floorDb); peaks.assign ((size_t) n, floorDb); holds.assign ((size_t) n, 0);
    }
    void clear (float floorDb)
    {
        std::fill (cols.begin(), cols.end(), floorDb); std::fill (peaks.begin(), peaks.end(), floorDb); std::fill (holds.begin(), holds.end(), 0);
    }
    void step (const float* db, float floorDb)
    {
        for (size_t x = 0; x < cols.size(); ++x)
        {
            const float m = std::max (db[x], floorDb);
            auto& c = cols[x];
            c = m > c ? m : std::max (m, c - kFall);
            auto& pk = peaks[x];
            if (c >= pk) { pk = c; holds[x] = kHold; }
            else if (--holds[x] < 0) pk = std::max (c, pk - kPeakFall);
        }
    }
    bool atFloor (float floorDb) const
    {
        for (size_t x = 0; x < cols.size(); ++x) if (cols[x] > floorDb + 0.01f || peaks[x] > floorDb + 0.01f) return false;
        return true;
    }
    float highest() const { float h = -1000.0f; for (float v : cols) h = std::max (h, v); return h; }
    float highestPeak() const { float h = -1000.0f; for (float v : peaks) h = std::max (h, v); return h; }
};

// (MF-005 / MF-007; POLAR) the high-resolution spectrum's look, shared by the EQ page and the instruments' filter spectrum: a
// continuous trace through every column (a point per column), a restrained translucent fill fading down under it, the peak hold faint
// above; lowDb at the foot of the area, highDb at its top
inline void paintSpectrumTrace (juce::Graphics& g, juce::Rectangle<float> in, const std::vector<float>& cols, const std::vector<float>& peaks,
                                double lowDb, double highDb, juce::Colour sc, bool dark, float px)
{
    if (cols.empty() || in.isEmpty()) return;
    auto yOf = [&] (float dbv) { return in.getBottom() - (float) juce::jlimit (0.0, 1.0, (dbv - lowDb) / (highDb - lowDb)) * in.getHeight(); };
    const int nc = (int) cols.size();
    const float dx = in.getWidth() / (float) nc;
    juce::Path trace, hold;
    for (int x = 0; x < nc; ++x)
    {
        const float xx = in.getX() + ((float) x + 0.5f) * dx;
        if (x == 0) { trace.startNewSubPath (in.getX(), yOf (cols[0])); hold.startNewSubPath (in.getX(), yOf (peaks[0])); }
        trace.lineTo (xx, yOf (cols[(size_t) x])); hold.lineTo (xx, yOf (peaks[(size_t) x]));
    }
    trace.lineTo (in.getRight(), yOf (cols.back())); hold.lineTo (in.getRight(), yOf (peaks.back()));
    auto fill = trace;
    fill.lineTo (in.getRight(), in.getBottom()); fill.lineTo (in.getX(), in.getBottom()); fill.closeSubPath();
    g.saveState();
    g.reduceClipRegion (in.toNearestInt());
    g.setGradientFill (juce::ColourGradient (sc.withAlpha (dark ? 0.30f : 0.22f), 0.0f, in.getY(), sc.withAlpha (0.04f), 0.0f, in.getBottom(), false));
    g.fillPath (fill);
    g.setColour (sc.withAlpha (0.28f));
    g.strokePath (hold, juce::PathStrokeType (std::max (1.0f, px * 0.3f)));
    g.setColour (sc.withAlpha (0.9f));
    g.strokePath (trace, juce::PathStrokeType (std::max (1.0f, px * 0.42f), juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.restoreState();
}
} // namespace prv::ui
