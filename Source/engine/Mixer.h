// Paula's Revenge - the mixer: per-track EQ, inserts, sends, returns, master (plain C++)
#pragma once
#include <cstdio>
#include <string>

#include "MixerTypes.h"
#include "Effects.h"
#include "DelayLine.h"
#include "Utility.h"
#include "Modulation.h"
#include <atomic>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace prv
{
class MixerEngine
{
public:
    static constexpr int kMaxBlock = 512;

    MixerEngine();
    void prepare (double sampleRate);   // may allocate (re-prepares existing effects)

    // Make the effect objects match the settings (creates effects for new slot
    // types; may allocate). Replaced effects are moved into `old` so they can be
    // freed outside the audio lock.
    void syncEffects (const MixerSettings&, std::vector<std::unique_ptr<Effect>>& old);
    void syncEffectsNow (const MixerSettings& m) { std::vector<std::unique_ptr<Effect>> old; syncEffects (m, old); }

    // The same in two steps, so slow work (loading plug-ins) happens outside the audio lock:
    // plan() makes and prepares the new effects; apply() (under the lock) swaps them in.
    // (mixer stage 6) line: the slot's delay line (a bypassed effect keeps its delay), made here the first time the slot gets an effect -
    // only slots that have held one carry the memory (128 KB each), never allocated on the audio thread
    struct Pending { int slot; FxType type; std::string key; std::unique_ptr<Effect> fx; std::unique_ptr<DelayLine> line {}; };
    std::vector<Pending> plan (const MixerSettings&, bool reloadAll = false) const;
    void apply (std::vector<Pending>&, std::vector<std::unique_ptr<Effect>>& old);
    void invalidate (int slot) { if (slot >= 0 && slot < kTotalSlots) fxKey[slot] = "\x01"; }   // force a reload

    // makes the effect for a plug-in slot (null = not available: the slot passes audio through)
    std::function<std::unique_ptr<Effect> (int slot, const FxSlot&, double sampleRate)> pluginFactory;
    // automation (audio thread): a slot's parameter to value 0..1. Built-in effects take it
    // in place of the slot's own value until the slot changes; plug-ins get it directly.
    void setAutomation (int slot, int param, float value01);
    void releaseAutomation (int slot, int param);           // a built-in control back to its slider
    // a track's VOLUME (fader travel 0..1) / SEND A / SEND B from AUTOMATION (-1 = its own setting)
    void setStripAutomation (int track, int what, float value01);
    // DUB THROW (!xy): a track sent into SEND B (the dub echo) on top of its own send, pre-fader, until set back to 0
    // (it fades in and out over a few ms: no click). setFeedbackRide: the echo's feedback on return B (< 0 = its own)
    void setThrow (int track, float level01) { if (track >= 0 && track < kMixTracks) { throwTo[track] = std::clamp (level01, 0.0f, 1.0f); if (level01 > 0) dubEver = true; } }
    float throwLevel (int track) const { return track >= 0 && track < kMixTracks ? throwTo[track] : 0.0f; }
    void setFeedbackRide (const MixerSettings&, float value01);
    bool dubEver = false;   // (a throw happened since the last reset: the mixer path stays on for the echoes to ring out)
    void endThrows() { for (auto& t : throwTo) t = 0.0f; }
    void clearAutomation();
    void clearOnOff (int slot = -1);   // on/off automation back to the slot's BYPASS button (-1 = every slot)
    int  onOffOverride (int slot) const { return slot >= 0 && slot < kTotalSlots ? autoOn[slot] : -1; }
    Effect* effectAt (int slot) const { return slot >= 0 && slot < kTotalSlots ? fx[slot].get() : nullptr; }
    double sampleRate() const { return sr; }
    void reset();
    // (PR-AUD-001 rank 2) the same, except the effects in `replaced`'s slots: they are about to be swapped out by apply() for
    // freshly prepared ones, so clearing their buffers (delay / reverb memory: milliseconds, inside the audio lock) is wasted
    void resetExcept (const std::vector<Pending>& replaced);

    // Per-track stereo buffers (n <= kMaxBlock) are processed in place and mixed,
    // with `extraL/R` (preview notes) added to the master bus, into outL/outR.
    void process (const MixerSettings&, float* const* trackL, float* const* trackR, int numTracks,
                  const float* extraL, const float* extraR, float* outL, float* outR, int n, double bpm);
    // an instrument's own inserts, in place (before its audio goes to a track's strip)
    void processInstrument (const MixerSettings& m, int ins, float* L, float* R, int n, double bpm)
    {
        gateAllowed = m.gateOn;   // (Test Build 6, D7)
        smoothAllowed = m.fxSmooth;   // (WP7 / D3)
        morphShapeAllowed = m.morphShapeOn;   // (Mac feedback MF-001)
        if (ins >= 0 && ins < kMixInstruments) runInserts (m.inst[ins], SlotOwner::Instrument, ins, L, R, n, bpm);
    }
    // (v1.01) how late an instrument's own inserts give its sound back (a bypassed plug-in keeps its delay, as on a track)
    int instrumentLatency (const MixerSettings& m, int ins) const
    {
        if (ins < 0 || ins >= kMixInstruments) return 0;
        int lat = 0;
        for (int k = 0; k < kInstInserts; ++k)
            if (m.inst[ins][k].type != FxType::None && slotReady (m.inst[ins][k], instrumentSlot (ins, k))) lat += slotLatency (instrumentSlot (ins, k));
        return lat;
    }

    // the EQ's spectrum display: the channel it shows (source = track), after its EQ;
    // the Player sets tapsLive while the song (or a note) plays and (MF-007) while its tail is heard; the displays then fall to their floor
    AudioTap chTap;
    bool tapsLive = false;

    // meters (peaks since the UI last read them)
    std::atomic<float> trackPeak[kMixTracks] {}, returnPeak[kReturns] {}, masterPeakL { 0 }, masterPeakR { 0 };
    std::atomic<float> groupPeak[kGroups] {};   // (mixer stage 5) after each group's fader
    // (stages 10 / 11) this block's peaks at the same points (the audio thread's; the Player stamps them for the shared meters)
    float blockTrackPeak (int t) const { return t >= 0 && t < kMixTracks ? blkTrack[t] : 0.0f; }
    float blockGroupPeak (int g) const { return g >= 0 && g < kGroups ? blkGroup[g] : 0.0f; }
    float blockReturnPeak (int r) const { return r >= 0 && r < kReturns ? blkReturn[r] : 0.0f; }

    std::atomic<int> uiFxStep[kTotalSlots] {};   // (Test Build 6, WP8) a slot's GATE step for its editor (-1 none): display only
    std::atomic<float> uiFxGr[kTotalSlots] {};   // (Test Build 6, WP7) a COMPRESSOR's most gain reduction since the UI last read it (dB, 0 or less): display only
    // (Mac feedback MF-004) each built-in effect's controls as its last block played them - after automation, modulation, MACROs
    // and the clamp, exactly what the effect was given - and the mixer's block count then (uiBlocks: now). The knobs' live
    // markers read these: display only, relaxed stores from the audio thread, no locks, nothing allocated
    std::atomic<float> uiFxEff[kTotalSlots][kFxParams] {};
    std::atomic<uint32_t> uiFxEffAt[kTotalSlots] {};
    std::atomic<uint32_t> uiBlocks { 0 };
    std::atomic<float> duckLowest { 1.0f };   // (v0.96) the SIDECHAIN DUCK's lowest gain since the UI last read it
    ModEngine mods;   // MODULATION (the player gives it notes and the song position)
    // (Test Build 6, D7) the song position for the effects that follow it (the TREMOLO's GATE) and MODULATION, and the notes
    // each track and instrument started (a GATE's RETRIG / ONE-SHOT) - from the player, on the audio thread
    void setTransport (double ppq, bool playing) { songPpq = ppq; songPlaying = playing; mods.setTransport (ppq, playing); }
    void noteHit (int track, int ins)
    {
        if (track >= 0 && track < kMixTracks) ++trackNotes[track];
        if (ins >= 0 && ins < kMixInstruments) ++instNotes[ins];
    }

    bool hasEffect (int slot) const { return slot >= 0 && slot < kTotalSlots && fx[slot] != nullptr; }

    // ---- plug-in delay compensation. Each track is delayed so all of them line up with the
    // slowest one (its inserts' latencies plus what comes in late, e.g. a plug-in instrument);
    // `extra` delays every track (MIDI-out instruments that play ahead of the audio).
    static constexpr int kMaxTrackDelay = 65535, kMaxSlotDelay = 16383;
    void setInputLatency (int track, int samples) { if (track >= 0 && track < kMixTracks) inputLat[track] = std::max (0, samples); }
    void setExtraDelay (int samples) { extraDelay = std::clamp (samples, 0, kMaxTrackDelay / 2); }
    // (Production Workflow D16 PERFORMANCE, with the owner's consent) high-latency effects taken out of the sound while performing:
    // passed straight through, adding no delay (so the compensation drops), and put back as they were on leaving. Set under the audio lock
    void setPerformanceSkip (const bool* skip) { for (int i = 0; i < kTotalSlots; ++i) perfSkip[i] = skip != nullptr && skip[i]; }
    bool performanceSkipped (int slot) const { return slot >= 0 && slot < kTotalSlots && perfSkip[slot]; }
    int  slotLatency (int slot) const;                          // the effect's latency (0 = none / empty), at most kMaxSlotDelay
    int  slotLatencyReported (int slot) const;                  // (PR-AUD-008) what the effect says, before that limit
    // (PR-AUD-008) effects in use this block whose latency was over what compensation can delay (kMaxSlotDelay a slot,
    // kMaxTrackDelay a track): how many, and the largest latency reported. Read on any thread (atomics)
    int  latencyOverLimit() const { return uiOverLimit.load (std::memory_order_relaxed); }   // (latencyWarningText says it)
    int  latencyOverLimitWorst() const { return uiOverLimitWorst.load (std::memory_order_relaxed); }
    int  trackLatency (int t) const { return t >= 0 && t < kMixTracks ? uiTrackLat[t].load (std::memory_order_relaxed) : 0; }
    int  groupLatency (int g) const { return g >= 0 && g < kGroups ? uiGroupLat[g].load (std::memory_order_relaxed) : 0; }   // (stage 6: its own inserts')
    // (stages 6 / 11) a routed song's compensation, after the tracks' own alignment: when a group's output is ready (its slowest input + its
    // inserts), when everything reaching the master directly is lined up, and when everything reaching the returns is (samples)
    int  groupArrival (int g) const { return g >= 0 && g < kGroups ? uiGroupOut[g].load (std::memory_order_relaxed) : 0; }
    int  routeMasterLatency() const { return uiRouteMaster.load (std::memory_order_relaxed); }
    int  routeSendLatency() const { return uiRouteSends.load (std::memory_order_relaxed); }
    static constexpr int kMaxRouteDelay = 32767;   // the most one routed path is delayed to line up (more is clamped and reported)
    // (planted controls only - Tests/EngineTest.cpp PRV_ONLY=routepdc: the faults the routed paths' compensation exists to prevent -
    // 1: no lining up on routed paths, 2: a routed path started without forgetting what it held. Never set by the app)
    int plantRoute = 0;
    int  totalLatency() const { return uiTotalLat.load (std::memory_order_relaxed); }   // everything, return and master included
    // (PR-AUD-025) where the stems come out relative to the master: a track waits for the slowest return and the
    // master's effects, a return for the master's effects (renders delay the stems by these so all of them line up)
    // (stages 6 / 11: a routed song's tracks wait for its groups too - uiStemTrack is everything after a track's own alignment)
    int  trackStemOffset() const { return uiStemTrack.load (std::memory_order_relaxed); }
    int  returnStemOffset() const { return uiMasterLat.load (std::memory_order_relaxed); }
    // the returns' output (after their faders) from the last process(), for stems
    const float* returnLeft (int r) const { return sendL[r].data(); }
    const float* returnRight (int r) const { return sendR[r].data(); }

private:
    double sr = 48000.0;
    ChannelEqProcessor eq[kMixTracks];
    std::unique_ptr<Effect> fx[kTotalSlots];
    FxType fxType[kTotalSlots] {};
    std::string fxKey[kTotalSlots];   // the plug-in in a plug-in slot
    float autoParam[kTotalSlots][kFxParams];   // automated built-in values (< 0 = not automated)
    float stripMulNow[kMixTracks][kModStripParams];   // the modulated VOLUME / SENDS the last block ended on
    bool  anyModLeft = false;                          // modulation was on last block
    float stripAuto[kMixTracks][kModStripParams];      // automated VOLUME / SENDS (< 0 = not)
    float duckEnv = 0.0f;                     // the SIDECHAIN DUCK's envelope of its triggers
    std::vector<float> duckGain;              // its gain for each sample of the block
    float throwTo[kMixTracks] {}, throwNow[kMixTracks] {};   // DUB THROW: where it's going, where it is
    int   autoOn[kTotalSlots];                 // automated on/off: -1 = follow BYPASS, 0 = off, 1 = on
    std::vector<float> sendL[kReturns], sendR[kReturns];
    std::vector<float> groupL[kGroups], groupR[kGroups];   // (mixer stage 3) what each group hears this block
    std::unique_ptr<DelayLine> slotDelay[kTotalSlots];   // a bypassed plug-in keeps its delay (made with the slot's first effect; none on instruments')
    DelayLine trackAlign[kMixTracks];
    // (PR-AUD-013) the returns' effects can be late too: the dry mix waits for the slowest return, and each faster
    // return for the difference, so a send comes back lined up with its source
    DelayLine dryAlign, returnAlign[kReturns];
    int inputLat[kMixTracks] {};
    int extraDelay = 0;
    std::atomic<int> uiTrackLat[kMixTracks] {}, uiTotalLat { 0 }, uiReturnLat { 0 }, uiMasterLat { 0 };
    std::atomic<int> uiGroupLat[kGroups] {}, uiGroupOut[kGroups] {}, uiRouteMaster { 0 }, uiRouteSends { 0 }, uiStemTrack { 0 };
    // (stages 6 / 11) a routed song's compensation lines: each track into its destination, each group into its destination, each group's
    // sends, and the tracks' sends into the returns. Allocated once here; forget() (instant) when routing starts or the mixer is reset
    CompLine routeTrack[kMixTracks], routeGroupOut[kGroups], routeGroupSend[kGroups], routeRetIn[kReturns];
    std::vector<float> scrL, scrR;
    bool routedLast = false;
    float blkTrack[kMixTracks] {}, blkGroup[kGroups] {}, blkReturn[kReturns] {};
    bool  perfSkip[kTotalSlots] {};   // (D16 PERFORMANCE)
    std::atomic<int> uiOverLimit { 0 }, uiOverLimitWorst { 0 };   // (PR-AUD-008)
public:
    std::atomic<int> instOverLimit { 0 }, instOverWorst { 0 };     // (PR-AUD-008: the Player's instrument chains and synths)
private:
public:
    std::atomic<uint32_t> nonFiniteEvents { 0 };   // (NEW-003) blocks where NaN / Inf was caught and an effect reset (diagnostics, tests)
private:
    bool slotReady (const FxSlot&, int slot) const;
    void forgetRoutes();
    void publishEffective (int slot, const float* p);   // (MF-004)
    uint32_t blockCount = 0;                             // (MF-004: the audio thread's own count)
    // an owner's inserts in order (mixer stage 6: their slot numbers needn't be consecutive - slotNumber gives each one's)
    void runInserts (const FxSlot* slots, SlotOwner who, int index, float* L, float* R, int n, double bpm);
    // (Test Build 6, D7)
    double songPpq = 0.0;
    bool   songPlaying = false, gateAllowed = false, smoothAllowed = false, morphShapeAllowed = false;
    int    trackNotes[kMixTracks] {}, instNotes[kMixInstruments] {}, slotNotesSeen[kTotalSlots] {};
    int    slotNoteCount (int slot) const;   // the notes of the track / instrument a slot is on (-1: a return's or the master's)
};
// (PR-AUD-008) what Diagnostics logs when delay compensation clamps: "" when nothing does
inline std::string latencyWarningText (int count, int worst, double sampleRate)
{
    if (count <= 0) return {};
    const double ms = sampleRate > 0 ? worst * 1000.0 / sampleRate : 0.0;
    char b[256];
    std::snprintf (b, sizeof b, "LATENCY: %d PLUG-IN%s OR TRACK%s LATER THAN DELAY COMPENSATION CAN FOLLOW (%d SAMPLES, %.0f MS; THE LIMIT IS %d A SLOT): "
                   "THOSE TRACKS ARE OUT OF TIME BY THE DIFFERENCE", count, count == 1 ? "" : "S", count == 1 ? "" : "S", worst, ms, MixerEngine::kMaxSlotDelay);
    return b;
}
} // namespace prv
