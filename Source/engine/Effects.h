// Paula's Revenge - mixer effects and EQ (plain C++)
#pragma once

#include "MixerTypes.h"
#include <memory>
#include <vector>

namespace prv
{
// A stereo effect for an insert slot. Parameters are the slot's 0..1 values.
class Effect
{
public:
    virtual ~Effect() = default;
    virtual void prepare (double sampleRate) = 0;   // may allocate
    virtual void reset() = 0;
    virtual void process (float* left, float* right, int numSamples, const float* params, double bpm) = 0;
    // automation of a plug-in's own parameter (built-in effects are automated through their slot values)
    virtual void setParameter (int /*index*/, float /*value01*/) {}
    virtual int  latency() const { return 0; }   // samples its output is late by (plug-ins)
    // (Test Build 6, D7) before each block: the song position (in beats, at the block's start), whether the song plays, and
    // whether a note started this block on the track / instrument the effect is on (never on returns or the master).
    // Only the TREMOLO's GATE listens; for every other effect it does nothing
    virtual void setTransport (double /*ppq*/, bool /*playing*/, bool /*noteHit*/) {}
    // (Test Build 6, WP8) the step a stepped effect is on after its last block (the TREMOLO's GATE), -1 none: for its editor
    virtual int position() const { return -1; }
    // (Test Build 6, WP7 / D3) before each block: whether the song smooths its built-in effects' moving controls (SMOOTH FX
    // MOVES, MixerSettings::fxSmooth). An effect with its own smoothing for moving controls listens; off - and for a control
    // that stands still - it runs exactly as before
    virtual void setEnhanced (bool) {}
    // (Test Build 6, WP7) the most gain reduction in the last block, in dB (0 or less): the COMPRESSOR's meter
    virtual float gainReductionDb() const { return 0.0f; }
};

std::unique_ptr<Effect> makeEffect (FxType);

// (Modulation V4) an EQ with its points moved: off = kModEqParams offsets (point * 3 + FREQ / GAIN / Q, each on its 0 .. 1 control scale - see
// kModEqBase), added to where each is set and kept in range. Only the points heard move; nothing is added or switched on
void modulatedEq (const ChannelEq& base, const float* off, ChannelEq& out);

// The channel EQ: up to 8 points (bells, shelves, high- and low-pass), stereo
class ChannelEqProcessor
{
public:
    void prepare (double sampleRate) { sr = sampleRate; dirty = true; }
    void reset();
    void process (float* left, float* right, int numSamples, const ChannelEq& eq);
    // (Modulation V4) the same, its points that only moved (in use and on before and now, the same type) gliding from the last block's
    // FREQ / GAIN / Q to these across the block - redesigned every kEqGlideStep samples. Anything else (a point added, switched, retyped; the
    // first block) as process() above. For an EQ modulation moves, and the block after it lets go
    void processGliding (float* left, float* right, int numSamples, const ChannelEq& eq);
    static constexpr int kEqGlideStep = 32;
    // the EQ's gain in dB at a frequency (for drawing the curve)
    static double responseDb (const ChannelEq& eq, double freq, double sampleRate);

private:
    void run (float* const* ch, int i0, int i1, const ChannelEq& eq);   // (the points heard, samples i0 .. i1, with the coefficients as they are)
    struct Coeffs { double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0; };
    struct State { double z1 = 0, z2 = 0; };
    static Coeffs design (const EqBand& b, double sampleRate);
    double sr = 48000.0;
    ChannelEq last;
    bool dirty = true;
    Coeffs c[kEqBands];
    State s[kEqBands][2];
};
} // namespace prv
