// Paula's Revenge - LIVE DRUM LAYERS (PW.20; docs/engineering/PW20_LIVE_LAYERS_PLAN.md, Jamie's decisions in docs/tasks/PW19_DELIVERY_AND_PW20_CONTINUATION_2027-01-01.md s5).
// Four one-shots under a break's kicks and snares, each with its own settings, part of the instrument. The hit itself starts them (Player::startLayers): no extra notes, no extra track,
// nothing rendered. Changed by swapping a whole new BreakLayers in, as an instrument's sample is, so the audio thread never sees half of one. Plain C++ (Tests/Pw20Test.cpp).
#pragma once

#include "BreakTools.h"
#include "Player.h"
#include <array>
#include <memory>
#include <vector>

namespace prv
{
constexpr int kLayerSlots = 4;                            // KICK 1, KICK 2, SNARE 1, SNARE 2
const char* layerSlotName (int slot);
inline HitKind layerSlotKind (int slot) { return slot < 2 ? HitKind::Kick : HitKind::Snare; }
constexpr float kLayerEarliest = -10.0f, kLayerLatest = 50.0f, kLayerSilent = -60.0f;   // ALIGN in ms; VOLUME's lowest is silence

struct LayerSlot
{
    std::shared_ptr<const Instrument> sample;             // only its sample, rate, name and where it came from are used
    bool on = true;
    float volume = -14.0f, pan = 0.0f;                    // dB, -60 (silent) .. 6; -100 .. 100
    int coarse = 0; float fine = 0.0f;                    // semitones, cents
    float start = 0.0f, end = 100.0f;                     // % of the sample
    float attack = 0.0f, decay = 120.0f, sustain = 100.0f, release = 8.0f;   // ms, ms, %, ms
    FilterType filter = FilterType::Off; float cutoff = 18000.0f, resonance = 0.0f;   // OFF, LP, HP, BP; Hz; %
    float align = 0.0f;                                   // ms after the hit (+) or before it (-)
    bool invert = false, gated = false, follow = true;    // POLARITY; GATED, else ONE SHOT; VELOCITY: FOLLOW HIT, else FIXED
    bool sounds() const { return on && sample != nullptr && ! sample->data.empty(); }
    void resetSettings (int slot) { auto s = std::move (sample); *this = fresh (slot); sample = std::move (s); }
    static LayerSlot fresh (int slot) { LayerSlot l; l.volume = slot == 0 ? -9.0f : -14.0f; return l; }
    void keepInRange();
    bool operator== (const LayerSlot&) const = default;
};

struct BreakLayers
{
    // what each hit of the break is, by where it starts (a part of the whole sample: 0 .. 1, so stretching the sample to the tempo changes nothing)
    struct Hit { double at = 0.0; HitKind kind = HitKind::Other; bool operator== (const Hit&) const = default; };
    std::array<LayerSlot, kLayerSlots> slot { LayerSlot::fresh (0), LayerSlot::fresh (1), LayerSlot::fresh (2), LayerSlot::fresh (3) };
    float breakDb = 0.0f, trimDb = 0.0f;                  // the break itself beside its layers (-60 silent .. 6), and the two together (-24 .. 6). Only with a layer in a slot
    std::vector<Hit> hits;
    int frames = 0;                                       // the sample they were found in, by its length (before any stretch to the tempo): another one, and no hit is known until they are looked at again
    bool any() const { for (const auto& s : slot) if (s.sample != nullptr) return true; return false; }
    bool sound() const { for (const auto& s : slot) if (s.sounds()) return true; return false; }
    float earliest() const { float e = 0.0f; for (const auto& s : slot) if (s.sounds()) e = std::min (e, s.align); return -e; }   // (ms: how much later everything else of the instrument is)
    const Hit* hitAt (double at, double within) const;    // the nearest one that near, else none
    float breakGain() const; float trimGain() const;
    bool operator== (const BreakLayers&) const = default;
};

// a sample for a slot, taken from an instrument: its START to END, as it was recorded
std::shared_ptr<const Instrument> layerSample (const Instrument&);
std::vector<BreakLayers::Hit> layerHits (const Instrument&, const std::vector<int>& points, const std::vector<HitKind>&);
// the instrument with these layers (none with nothing in any slot). Call it where the instrument may be written
void setLayers (Instrument&, const BreakLayers&);
int  layerFrames (const Instrument&);                     // its sample's length, as BreakLayers::frames means it
// the sample or its slices changed since: the hits are found again, those chosen by hand in BREAK LAB kept. null: nothing to do (cheap to ask)
std::shared_ptr<const BreakLayers> layersLookedAtAgain (const Instrument&);
// ---- made here, by the player itself, so that what is auditioned or baked is what the song plays
struct LabAudio;
void addLayers (LabAudio&, const BreakLayers&, const std::vector<HitKind>&, bool ring, const std::atomic<bool>* stop = nullptr);   // under a rendered break, a hit at each of its points. ring: longer, if a layer rings past its end
bool makeFeed (Song& preview, const Song& song, int track, int instrument, const PaulaOptions&, double rate, int lines, Player::Feed&, const std::atomic<bool>* stop = nullptr);   // MIX: labPreviewSong's pattern going round, ready for the instrument's own chain on that track
std::vector<std::string> samplePaths (const Song&);       // every file the song's samples came from, each once: the instruments' and their layers'
} // namespace prv
