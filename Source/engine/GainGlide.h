// Paula's Revenge - a level set by hand gliding to its new value (plain C++)
//
// (PW.4 owner testing: volume zipper noise) A fader, a send, a return's or the master's level, the MASTER dial and an
// instrument's VOL used to take a new value at once (the mixer's at the next block's edge, VOL in steps of 1/64): dragging
// one stepped the gain and was heard as zipper noise. Each now glides to the value set, linearly over kGainGlideMs.
//
// While it rests it is exactly the value set (the same float), so a song nobody moves plays sample for sample as before;
// it starts at rest on its first value (snap), and starts again from rest after a reset or a new song. Automation keeps
// its own values and timing (hold): only a value set by hand glides.
#pragma once

#include <algorithm>

namespace prv
{
// 15 ms: long enough that a fader dragged at the interface's ~60 Hz moves as a line, short enough to follow the hand
// (a gain stage's own choice, not a universal smoothing constant: TB6 D3)
constexpr double kGainGlideMs = 15.0;

struct GainGlide
{
    float cur = 0.0f, tgt = 0.0f, step = 0.0f;
    int left = 0;
    bool fresh = true;

    // a new value by hand: glides over len samples from where it is (the first value after a snap is taken as it is)
    void set (float v, int len)
    {
        if (fresh) { cur = tgt = v; left = 0; fresh = false; return; }
        if (v == tgt) return;
        tgt = v;
        left = std::max (1, len);
        step = (tgt - cur) / (float) left;
    }
    // a value that isn't the hand's (automation): taken as it is, and where any glide starts from afterwards
    void hold (float v) { cur = tgt = v; left = 0; step = 0.0f; fresh = false; }
    void snap() { fresh = true; left = 0; }
    bool moving() const { return left > 0; }
    float value() const { return tgt; }
    // the next sample's gain (exactly the value set once at rest)
    float next()
    {
        if (left <= 0) return tgt;
        if (--left == 0) { cur = tgt; return tgt; }
        cur += step;
        return cur;
    }
    // the next n samples' gains
    void fill (float* out, int n) { for (int i = 0; i < n; ++i) out[i] = next(); }
};

// The same glide read by sample index within a block (for gains read in more than one place in a block - an instrument's VOL in each
// of its voices): at (i) for the block's sample i, then advance (n) once the block is done
struct BlockGlide
{
    float start = 0.0f, tgt = 0.0f, step = 0.0f;
    int left = 0;
    bool fresh = true;

    void set (float v, int len)
    {
        if (fresh) { start = tgt = v; left = 0; fresh = false; return; }
        if (v == tgt) return;
        tgt = v;
        left = std::max (1, len);
        step = (tgt - start) / (float) left;
    }
    void snap() { fresh = true; left = 0; }
    bool moving() const { return left > 0; }
    float value() const { return tgt; }
    float at (int i) const { return i < left - 1 ? start + step * (float) (i + 1) : tgt; }
    void advance (int n)
    {
        if (left <= 0) return;
        if (n >= left) { start = tgt; left = 0; return; }
        start += step * (float) n;
        left -= n;
    }
};

inline int gainGlideLength (double sampleRate) { return std::max (1, (int) (sampleRate * kGainGlideMs / 1000.0 + 0.5)); }
} // namespace prv
