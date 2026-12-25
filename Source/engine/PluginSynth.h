// Paula's Revenge - a plug-in instrument as the player sees it (plain C++)
#pragma once

#include "Song.h"
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace prv
{
struct CvBus;
// Events are timed by a sample offset into the next render() call.
class PluginSynth
{
public:
    virtual ~PluginSynth() = default;
    virtual void prepare (double sampleRate, int maxBlock) = 0;   // may allocate
    virtual void noteOn (int midiNote, int velocity, int offset) = 0;
    virtual void noteOff (int midiNote, int offset) = 0;
    virtual void allNotesOff (int offset) = 0;
    virtual void pitchBend (int value14, int offset) = 0;          // 0..16383, 8192 = centre
    virtual void controller (int cc, int value, int offset) = 0;
    virtual void setParameter (int index, float value01) = 0;
    // the same at a sample offset (MIDI out sends a CC there); plug-ins just set it
    virtual void setParameterAt (int index, float value01, int /*offset*/) { setParameter (index, value01); }
    virtual void render (float* left, float* right, int numSamples) = 0;   // replaces the buffers
    virtual int  latency() const { return 0; }                     // samples its output is late by
    virtual void update (const Instrument&) {}                     // the instrument's settings (each block)
    virtual void restoreParameter (int /*index*/) {}                // (v0.86) an envelope let go: back to its own setting
    virtual float parameterBase (int /*index*/) const { return -1.0f; }   // (Modulation V4) its own setting (0 .. 1) - what modulation swings
                                                                         // from; -1: not known here (a hosted plug-in's: by parameter ID, MOD-V4 C)
    // (NEW-077) a render is about to start (never the audio thread): anything loaded in the background is waited for here, so the first
    // notes have it and the same song renders the same every time
    virtual void readyForRender (const Instrument&) {}
    virtual void lineVolume (int /*cxx*/) {}                       // (v0.86) the next notes: 1 their line has a Cxx, 0 it hasn't, -1 played live
    virtual void updateSong (const Song&) {}                       // the song it plays in (each block, after update)
    // the audio input (GRANULAR's live recording; each block, before render)
    virtual void liveInput (const float* /*left*/, const float* /*right*/, int /*numSamples*/) {}
    // MIDI clock (MIDI-out instruments): kind 0 = one clock (24 a beat), 1 = start at `ppq` beats, 2 = stop
    virtual void clock (int /*kind*/, double /*ppq*/, int /*offset*/) {}
    // (PR-AUD-028 / PR-DSP-027) where the song is at the start of this render: its position in beats (it follows
    // jumps, loops and tempo changes), the beat tempo, and whether it's playing
    virtual void transport (double /*ppq*/, double /*bpm*/, bool /*playing*/) {}
    // CV OUT instruments: their voltages into the interface's outputs (after render, the same block)
    virtual void renderCv (struct CvBus&, int /*numSamples*/) {}
};

// The plug-in instruments of a song, one per instrument slot (made outside the audio lock)
class SynthRack
{
public:
    std::function<std::unique_ptr<PluginSynth> (int instrument, const Instrument&, double sampleRate)> factory;

    struct Pending { int instrument; std::string key; std::unique_ptr<PluginSynth> synth; };
    std::vector<Pending> plan (const Song&, double sampleRate, bool reloadAll = false) const;
    void apply (std::vector<Pending>&, std::vector<std::unique_ptr<PluginSynth>>& old);
    void syncNow (const Song& s, double sr) { std::vector<std::unique_ptr<PluginSynth>> old; auto p = plan (s, sr); apply (p, old); }
    void readyForRender (const Song& s) { for (int i = 0; i < kMaxInstruments; ++i) if (synths[i]) synths[i]->readyForRender (s.instruments[(size_t) i]); }   // (NEW-077)
    void invalidate (int i) { if (i >= 0 && i < kMaxInstruments) keys[i] = "\x01"; }

    void feedInput (const float* l, const float* r, int n) { for (auto& s : synths) if (s) s->liveInput (l, r, n); }
    PluginSynth* at (int i) const { return i >= 0 && i < kMaxInstruments ? synths[i].get() : nullptr; }
    bool any() const { return count > 0; }
    void prepare (double sampleRate, int maxBlock) { for (auto& s : synths) if (s) s->prepare (sampleRate, maxBlock); }

private:
    std::unique_ptr<PluginSynth> synths[kMaxInstruments];
    std::string keys[kMaxInstruments];
    bool tried[kMaxInstruments] {};
    int count = 0;
};
} // namespace prv
