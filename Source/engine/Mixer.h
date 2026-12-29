// Paula's Revenge - the mixer: per-track EQ, inserts, sends, returns, master (plain C++)
#pragma once
#include <array>
#include <cstdio>
#include <string>

#include "MixerTypes.h"
#include "DuckRules.h"
#include "Effects.h"
#include "DelayLine.h"
#include "Utility.h"
#include "Modulation.h"
#include "MixRouting.h"
#include "GainGlide.h"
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
    // `fade` (CP11 review A): an effect inserted, removed or replaced while playing crossfades (its old output fading out as the new
    // fades in, a pause or a skip by the latency it changes) - false where everything changes at once (a song replaced: reset follows)
    void apply (std::vector<Pending>&, std::vector<std::unique_ptr<Effect>>& old, bool fade = true);
    // (CP11 review A) effects removed or replaced that finished fading out, handed over to be freed (the message thread, under the lock)
    void collectFaded (std::vector<std::unique_ptr<Effect>>& old);
    uint32_t resetCount() const { return resets.load (std::memory_order_relaxed); }   // (CP11 review B: the shared meters' history cut)
    // (CP11 review A) audio still on its way or ringing inside the mixer - routed audio in flight, a transition, a slot's fade, a group's or
    // return's tail: the Player keeps running the mixer until it has all come out, even once the settings alone need no mixer (the audio
    // thread's, read between its own blocks)
    bool holdsAudio() const;
    bool fadedToCollect() const { return fadedDone.load (std::memory_order_relaxed) > 0; }
    bool changesDeferred() const { return deferredChanges; }   // (CP12 review A: changes that waited for a slot's fade - sync again)
    void clearDeferred() { deferredChanges = false; }
    // (CP12 review A) transitions that had to wait for capacity, and how long; links ignored in a circle; deliveries carried a block -
    // the DIAGNOSTIC page (published by the audio thread each block)
    struct TransitionStats { int lineDeferrals = 0, slotDeferrals = 0, carries = 0, linksIgnored = 0, waitingNow = 0; int64_t longestWait = 0;
                             int pauses = 0, skips = 0; int64_t pausedSamples = 0, skippedSamples = 0; };   // (PW.4 C01: the compensation lines' latency changes while playing - how many, the longest)
    TransitionStats transitionStats() const
    {
        TransitionStats t;
        t.lineDeferrals = uiLineDeferrals.load (std::memory_order_relaxed); t.slotDeferrals = uiSlotDeferrals.load (std::memory_order_relaxed);
        t.carries = uiCarries.load (std::memory_order_relaxed); t.linksIgnored = mods.uiLinksIgnored.load (std::memory_order_relaxed);
        t.waitingNow = uiWaitingNow.load (std::memory_order_relaxed); t.longestWait = uiLongestWait.load (std::memory_order_relaxed);
        t.pauses = uiPauses.load (std::memory_order_relaxed); t.skips = uiSkips.load (std::memory_order_relaxed);
        t.pausedSamples = uiPaused.load (std::memory_order_relaxed); t.skippedSamples = uiSkipped.load (std::memory_order_relaxed);
        return t;
    }
    void invalidate (int slot) { if (slot >= 0 && slot < kTotalSlots) fxKey[slot] = "\x01"; }   // force a reload

    // makes the effect for a plug-in slot (null = not available: the slot passes audio through)
    std::function<std::unique_ptr<Effect> (int slot, const FxSlot&, double sampleRate)> pluginFactory;
    // automation (audio thread): a slot's parameter to value 0..1. Built-in effects take it
    // in place of the slot's own value until the slot changes; plug-ins get it directly.
    void setAutomation (int slot, int param, float value01);
    void releaseAutomation (int slot, int param);           // a built-in control back to its slider
    // a track's VOLUME (fader travel 0..1) / SEND A / SEND B from AUTOMATION (-1 = its own setting)
    void setStripAutomation (int track, int what, float value01);
    // (CP16 review s7) a group's VOLUME (fader travel 0..1) / SEND A / SEND B / BALANCE (0 left .. 1 right) from AUTOMATION (-1 = its own)
    void setGroupStripAutomation (int group, int what, float value01);
    // the group sends that can move now (an automation lane on them, or a modulator's route): edges of the graph even at zero
    uint32_t groupSendsMoved (const MixerSettings& m) const;
    // DUB THROW (!xy): a track sent into SEND B (the dub echo) on top of its own send, pre-fader, until set back to 0
    // (it fades in and out over a few ms: no click). setFeedbackRide: the echo's feedback on return B (< 0 = its own)
    // (PF-013) REVERB THROW (%xy): the same, into SEND A
    void setThrow (int track, float level01, bool reverb = false) { if (track >= 0 && track < kMixTracks) { (reverb ? verbTo : throwTo)[track] = std::clamp (level01, 0.0f, 1.0f); if (level01 > 0) dubEver = true; } }
    float throwLevel (int track) const { return track >= 0 && track < kMixTracks ? throwTo[track] : 0.0f; }
    float verbThrowLevel (int track) const { return track >= 0 && track < kMixTracks ? verbTo[track] : 0.0f; }
    void setFeedbackRide (const MixerSettings&, float value01);
    bool dubEver = false;   // (a throw happened since the last reset: the mixer path stays on for the echoes to ring out)
    void endThrows() { for (auto& t : throwTo) t = 0.0f; for (auto& t : verbTo) t = 0.0f; }
    void clearAutomation();
    void clearOnOff (int slot = -1);   // on/off automation back to the slot's BYPASS button (-1 = every slot)
    int  onOffOverride (int slot) const { return slot >= 0 && slot < kTotalSlots ? autoOn[slot] : -1; }
    Effect* effectAt (int slot) const { return slot >= 0 && slot < kTotalSlots ? fx[slot].get() : nullptr; }
    double sampleRate() const { return sr; }
    void reset();
    void snapGlides();   // (PW.4: the hand-set levels start at rest on their values - a new song, a reset)
    void restGlides (const MixerSettings& m);   // (PW.4: while the mixer is flat (not run), its levels rest on the settings - the first move glides)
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
    // (item 39, CP15 review s10) the diagnostic metering points, this block: a track's before its fader; a group's and a return's as it
    // arrives (before its EQ and inserts) and before its fader. Measured only while asked for (meterPoints); the input offsets: how long
    // after the point it is heard
    bool  meterPoints = false;
    float blockTrackPrePeak (int t) const { return t >= 0 && t < kMixTracks ? blkTrackPre[t] : 0.0f; }
    float blockGroupInPeak (int g) const { return g >= 0 && g < kGroups ? blkGroupIn[g] : 0.0f; }
    float blockGroupPrePeak (int g) const { return g >= 0 && g < kGroups ? blkGroupPre[g] : 0.0f; }
    float blockReturnInPeak (int r) const { return r >= 0 && r < kReturns ? blkRetIn[r] : 0.0f; }
    float blockReturnPrePeak (int r) const { return r >= 0 && r < kReturns ? blkRetPre[r] : 0.0f; }
    int   returnInputOffset (int r) const { return r >= 0 && r < kReturns ? uiRetInOff[r].load (std::memory_order_relaxed) : 0; }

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
    // (Modulation V4, MOD-V4 A) the banks: every instrument's and the mixer's, run by the same code after the pool, their offsets added to the
    // pool's (made in prepare). bankOf is set by the player before each block: each instrument's bank (null: none), then the mixer's
    std::unique_ptr<BankEngine> bankMods;
    const ModBank* bankOf[kAllBanks] {};                    // (PW.6: + every mixer channel's; numbered as MixerTypes.h says)
    bool anyBankLeft = false;
    // (PW.6, MOD-01) the hosted plug-in effects' parameters modulation moved last block, and what automation last set on one: a parameter
    // no longer moved goes back - to automation's value if it has one, else to the value its route swung from - as an instrument's does.
    // Before, it stayed wherever the last block left it. (Room made in prepare: nothing allocated on the audio thread)
    struct PlugMoved { int slot, param; float base; const void* fx; };
    std::vector<PlugMoved> plugMoved, plugMovedNow;
    struct PlugAuto { int slot = -1, param = -1; float v = 0.0f; };
    static constexpr int kPlugAutoMax = 256;
    PlugAuto plugAuto[kPlugAutoMax]; int plugAutoN = 0;
    void settlePluginParams();
    const Modulator* bankView[kModBankSlots] {};           // (the block's view of the banks - kept here, off the audio thread's stack)
    int bankInstrOf[kModBankSlots] {}, bankLinkBase[kModBankSlots] {};   // (fixed: set in prepare)
    template <class F> void allMods (F&& f) { f (mods); if (bankMods) f (*bankMods); }   // (notes, keys, the transport: to both)
    // (Test Build 6, D7) the song position for the effects that follow it (the TREMOLO's GATE) and MODULATION, and the notes
    // each track and instrument started (a GATE's RETRIG / ONE-SHOT) - from the player, on the audio thread
    void setTransport (double ppq, bool playing) { songPpq = ppq; songPlaying = playing; mods.setTransport (ppq, playing); if (bankMods) bankMods->setTransport (ppq, playing); }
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
    void setPerformanceSkip (const bool* skip) { for (int i = 0; i < kTotalSlots; ++i) perfSkip[i] = skip != nullptr && skip[i]; perfSkipChanged = true; }
    bool performanceSkipped (int slot) const { return slot >= 0 && slot < kTotalSlots && perfSkip[slot]; }
    // (Production Workflow item 9) TRACK ORDER: what the engine holds for each track - its effects (the same instances: a plug-in keeps
    // its state), their slots' bookkeeping, fades and waits, its EQ, its lines (audio on its way with them), its modulation - moved
    // with its track: perm[t] = where track t goes. Under the audio lock; nothing allocated (swaps only)
    void permuteTracks (const std::array<int, kMixTracks>& perm);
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
    int  sendsHeld() const { return uiSendsHeld.load (std::memory_order_relaxed); }   // (CP15 review s5; tests)
    int  returnArrival (int r) const { return r >= 0 && r < kReturns ? uiRetOut[r].load (std::memory_order_relaxed) : 0; }   // (CP15 review s5: its output, routed time)
    bool graphRan() const { return graphLast; }   // (tests)
    bool plantIgnoreMovedSends = false;   // (planted control only - PRV_ONLY=groupstrips: a send automation moves is no edge - its return mistimed)
    bool plantNoSendHold = false;   // (planted control only - Tests/EngineTest.cpp PRV_ONLY=graph: a send closing a circle with a line still handing over is not held)
    int  groupArrival (int g) const { return g >= 0 && g < kGroups ? uiGroupOut[g].load (std::memory_order_relaxed) : 0; }
    int  routeMasterLatency() const { return uiRouteMaster.load (std::memory_order_relaxed); }
    int  routeSendLatency() const { return uiRouteSends.load (std::memory_order_relaxed); }
    static constexpr int kMaxRouteDelay = 32767;   // the most one routed path is delayed to line up (more is clamped and reported)
    // (CP18 review s3) the duck's gain history: long enough for the longest read - a track's whole alignment plus a group's whole way -
    // with a block to spare, so a required delay is never wrapped or cut short
    static constexpr int kDuckRing = 1 << 17;
    // (planted controls only - Tests/EngineTest.cpp PRV_ONLY=routepdc: the faults the routed paths' compensation exists to prevent -
    // 1: no lining up on routed paths, 2: a routed path started without forgetting what it held. Never set by the app)
    int plantRoute = 0;              // (3: every compensation line switches its delay at once - the hard switch XLine replaces)
    bool plantHardSet = false, plantDropSet = false;
    bool plantDropOldest = false;    // (planted control only - PRV_ONLY=transitionstress: lines drop their oldest tap when full, as before CP12 review A)
    bool plantCutFades = false;      // (planted control only - PRV_ONLY=transitionstress: a slot's new change cuts its fade short, as before CP12 review A)
    bool plantBypassFeed = false;    // (planted control only - PRV_ONLY=transitions: a latent effect's BYPASS line and its own pipeline left stale)
    int  totalLatency() const { return uiTotalLat.load (std::memory_order_relaxed); }   // everything, return and master included
    // (PR-AUD-025) where the stems come out relative to the master: a track waits for the slowest return and the
    // master's effects, a return for the master's effects (renders delay the stems by these so all of them line up)
    // (stages 6 / 11: a routed song's tracks wait for its groups too - uiStemTrack is everything after a track's own alignment)
    int  trackStemOffset() const { return uiStemTrack.load (std::memory_order_relaxed); }
    int  returnStemOffset() const { return uiMasterLat.load (std::memory_order_relaxed); }
    int  returnStemOffsetOf (int r) const { return r >= 0 && r < kReturns ? uiRetStem[r].load (std::memory_order_relaxed) : returnStemOffset(); }   // (CP15 review s5: a return through its line)
    // the returns' output (after their faders) from the last process(), for stems
    const float* returnLeft (int r) const { return sendL[r].data(); }
    const float* returnRight (int r) const { return sendR[r].data(); }
    // (Production Workflow PW08) each group's output (after its inserts and fader) from the last process(), for stems, and how much it
    // waits to line up with the master; whether the groups ran
    const float* groupLeft (int g) const { return groupL[g].data(); }
    const float* groupRight (int g) const { return groupR[g].data(); }
    int  groupStemOffset (int g) const { return g >= 0 && g < kGroups ? uiGroupStem[g].load (std::memory_order_relaxed) : 0; }
    bool groupsRan() const { return groupsLiveLast; }   // (the groups ran in the last process(): their outputs are this block's)

private:
    double sr = 48000.0;
    ChannelEqProcessor eq[kMixTracks];
    ChannelEqProcessor groupEq[kGroups], retEq[kReturns], masterEq;   // (CP15 review s4 / s8) the groups', returns' and master's EQ
    std::unique_ptr<Effect> fx[kTotalSlots];
    FxType fxType[kTotalSlots] {};
    std::string fxKey[kTotalSlots];   // the plug-in in a plug-in slot
    float autoParam[kTotalSlots][kFxParams];   // automated built-in values (< 0 = not automated)
    float stripMulNow[kMixTracks][kModStripParams];   // the modulated VOLUME / SENDS the last block ended on
    bool  anyModLeft = false;                          // modulation was on last block
    float stripAuto[kMixTracks][kModStripParams];      // automated VOLUME / SENDS (< 0 = not)
    float groupAuto[kGroups][kModGroupStripParams];    // (CP16 review s7) a group's automated VOLUME / SENDS / BALANCE (< 0 = not)
    float groupMulNow[kGroups][kModGroupStripParams];  // its modulated VOLUME / SENDS multipliers and BALANCE offset the last block ended on
    // (MOD-V4) a return's modulated VOLUME multiplier and BALANCE, and the master's VOLUME, the last block ended on (ramped from there)
    float retModNow[kReturns][2] {};
    float masterModNow = 1.0f;
    // (MOD-V4) an EQ page's channel whose points modulation moved last block (it glides back once let go), and the copy moved this block
    bool  eqModWas[kEqChannels] {};
    ChannelEq eqModScratch;
    void  runEq (ChannelEqProcessor&, int channel, const ChannelEq&, float* L, float* R, int n);
    void  resetModNow();
    // (PW.4 owner testing: volume zipper noise) the levels set by hand glide (GainGlide.h): each track's fader and sends, each group's fader,
    // MUTE and sends, each return's fader and MUTE, the master's fader. Automated values are held, not glided. glideLen: kGainGlideMs here
    GainGlide trkGl[kMixTracks], trkSendGl[kMixTracks][kReturns];
    GainGlide grpGl[kGroups], grpMuteGl[kGroups], grpSendGl[kGroups][kReturns];
    GainGlide retGl[kReturns], retMuteGl[kReturns], masterGl;
    int glideLen = 720;
    float glG[kMaxBlock] {}, glM[kMaxBlock] {}, glS[kReturns][kMaxBlock] {};   // a moving glide's gains for this block
    float duckEnv = 0.0f;                     // the SIDECHAIN DUCK's envelope of its triggers
    std::vector<float> duckGain;              // its gain for each sample of the block
    // (CP17 review s5) the duck's gains kept for the longest track alignment, read back at the duck point's own time when LINED UP; a
    // change in that time crossfades between the two reads over the block (allocated once, here)
    std::vector<float> duckRing, duckAligned;
    int duckRingPos = 0, duckReadDelay = -1;
public:
    bool plantDuckNoCrossfade = false;        // (planted control only - PRV_ONLY=ducktiming: a latency change jumps the read)
    // (CP18 review s2 / s3; DuckRules.h) the groups' duck: each ducked group's gains read back at its own output time (alignNow + its gOut),
    // crossfaded when that changes; each node's ways out (main, send A, send B) dip or not as the plan says, moving between the two over one
    // block when the plan changes (a routing or duck edit while playing) - all of it allocated here, nothing in process()
    std::vector<float> duckGroupGain;         // kGroups x kMaxBlock
    int duckGroupRead[kGroups] {};            // -1: not read last block
    float duckW[duckrules::kNodes][duckrules::kOuts] {};   // each way out's share of the dip now (0 none .. 1 all)
    bool duckFresh = true;                    // (the first block after a reset, or the duck switching on: the plan as it is, no glide)
    std::vector<float> duckNodeBuf, duckEdgeBuf;   // a node's gains this block: its own (all ways out alike) or one per way out
    uint8_t duckPlanNow[duckrules::kNodes] {};     // (tests / UI) the placement played this block
    std::atomic<int> uiDuckConflicts { 0 };   // blocks the engine met a configuration rule 1 refuses (should stay 0: the edits refuse them)
    bool plantDuckInnermost = false;          // (planted control only: each path dipped at its INNERMOST destination - doubles)
    bool plantDuckGroupAtTracks = false;      // (planted control only: a group's dip read at the tracks' time, not its own - early)
    bool plantDuckNoGlide = false;            // (planted control only: a plan change steps instead of gliding over the block)
    int plantDuckReadCap = 0;                 // (planted control only: a group's read cut short to this many samples - a too-short history)
    uint8_t duckPlan (int node) const { return node >= 0 && node < duckrules::kNodes ? duckPlanNow[node] : 0; }   // (tests)
    float duckAlignedGain (int i) const { return i >= 0 && i < (int) duckAligned.size() ? duckAligned[(size_t) i] : 1.0f; }   // (tests)
private:
    float throwTo[kMixTracks] {}, throwNow[kMixTracks] {}, verbTo[kMixTracks] {}, verbNow[kMixTracks] {};   // DUB THROW (verb: REVERB THROW): where it's going, where it is
    int   autoOn[kTotalSlots];                 // automated on/off: -1 = follow BYPASS, 0 = off, 1 = on
    std::vector<float> sendL[kReturns], sendR[kReturns];
    std::vector<float> groupL[kGroups], groupR[kGroups];   // (mixer stage 3) what each group hears this block
    std::unique_ptr<DelayLine> slotDelay[kTotalSlots];   // a bypassed plug-in keeps its delay (made with the slot's first effect; none on instruments')
    XLine trackAlign[kMixTracks];   // (CP11 review A: delay changes while playing are defined transitions - DelayLine.h, XLine)
    // (PR-AUD-013) the returns' effects can be late too: the dry mix waits for the slowest return, and each faster
    // return for the difference, so a send comes back lined up with its source
    XLine dryAlign, returnAlign[kReturns];
    int inputLat[kMixTracks] {};
    int extraDelay = 0;
    std::atomic<int> uiTrackLat[kMixTracks] {}, uiTotalLat { 0 }, uiReturnLat { 0 }, uiMasterLat { 0 };
    std::atomic<int> uiGroupLat[kGroups] {}, uiGroupOut[kGroups] {}, uiRouteMaster { 0 }, uiRouteSends { 0 }, uiStemTrack { 0 };
    std::atomic<int> uiGroupStem[kGroups] {};   // (PW08: a group's stem offset)
    // (stages 6 / 11) a routed song's compensation lines: each track into its destination, each group into its destination, each group's
    // sends, and the tracks' sends into the returns. Allocated once here; forget() (instant) when routing starts or the mixer is reset
    XLine routeTrack[kMixTracks], routeGroupOut[kGroups], routeGroupSend[kGroups], routeRetIn[kReturns];
    // (CP15 review s5) a group's send to return B on its own line - kept warm at return A's delay while the returns share one input time
    // (the routing as it always was), so the one graph can give each return its own without a gap
    XLine routeGroupSendB[kGroups];
    bool  graphLast = false;                    // (the one graph ran last block: a return went into a group, or its line still delivers there)
    int   lastRetDest[kReturns] {}, lastRetOut[kReturns] {};
    std::vector<float> retMasterL, retMasterR;   // (the graph: the returns' way to the master, added after the dry mix lines up)
    std::atomic<int> uiSendsHeld { 0 };          // (sends held at zero for a block: raising them would have closed a circle with a line still handing over)
    std::atomic<int> uiRetLat[kReturns] {}, uiRetOut[kReturns] {}, uiRetStem[kReturns] {}, uiRetInOff[kReturns] {};
    int retLatOf (int r) const { return r >= 0 && r < kReturns ? retLatNow[r] : 0; }
    int retLatNow[kReturns] {};
    int  sendsHeldTotal = 0;
    void orderNodesForHandovers (int n, int (&ord)[mixroute::kNodes], int count, const bool (&sendOn)[kGroups][kReturns]);
    std::vector<float> scrL, scrR, scr2L, scr2R;
    bool routePathLast = false;   // (the routed path ran last block: its lines hold audio still on its way)
    float blkTrack[kMixTracks] {}, blkGroup[kGroups] {}, blkReturn[kReturns] {};
    float blkTrackPre[kMixTracks] {}, blkGroupIn[kGroups] {}, blkGroupPre[kGroups] {}, blkRetIn[kReturns] {}, blkRetPre[kReturns] {};   // (item 39)
    float fxScrL[kMaxBlock] {}, fxScrR[kMaxBlock] {};   // (CP11 review A: a switched-off latent effect runs on a copy)
    bool  perfSkip[kTotalSlots] {};   // (D16 PERFORMANCE)
    // (CP11 review A) a slot's effect changed while playing (inserted, removed, replaced, PERFORMANCE out / back): its old output -
    // straight through (0), its effect (1), or its BYPASS line (2), at its old latency - fades out as the new one fades in
    struct SlotFade
    {
        int slot = -1;                   // (-1: free)
        std::unique_ptr<Effect> old;     // (an effect removed or replaced, kept until it has faded out - then freed off the audio thread)
        bool self = false;               // (the slot's own effect: PERFORMANCE)
        int oldMode = 0, oldLat = 0, k = 0;
        float p[kFxParams] {};           // (what the old effect was given)
        bool done = false;               // (faded out: `old` waits to be collected)
    };
    static constexpr int kSlotFades = 16;
    bool deferredChanges = false, perfSkipChanged = false;
    int  slotFadeDeferrals = 0;
    std::atomic<int> uiLineDeferrals { 0 }, uiSlotDeferrals { 0 }, uiCarries { 0 }, uiWaitingNow { 0 };
    std::atomic<int> uiPauses { 0 }, uiSkips { 0 };
    std::atomic<int64_t> uiPaused { 0 }, uiSkipped { 0 };
public:
    // (PW.4 C01) the player's own compensation lines (samples waiting for a plug-in instrument, instruments lined up) add theirs here
    int extPauses = 0, extSkips = 0; int64_t extPaused = 0, extSkipped = 0;
private:
    std::atomic<int64_t> uiLongestWait { 0 };
    int  freeFade() const;
    bool slotCounts (const FxSlot& s, int slot) const;
    bool    slotWaiting[kTotalSlots] {};          // (CP12 review A: a change to it waits - it plays on as it was)
    int64_t mixSamples = 0;                       // (CP12 review A: samples processed - how long changes waited)
    int64_t slotWaitFrom[kTotalSlots] {};         // (when a slot's change began waiting, + 1; 0: not waiting)
    int64_t perfWaitFrom = 0, longestSlotWait = 0;
    uint8_t waitOn[kTotalSlots] {};
    float   waitP[kTotalSlots][kFxParams] {};
    void takePerformanceSkips();
    void publishTransitionStats();
    SlotFade slotFades[kSlotFades];
    int8_t   fadeOf[kTotalSlots];        // (which fade a slot has, -1 none)
    uint8_t  slotWasMode[kTotalSlots] {};
    int      slotWasLat[kTotalSlots] {};
    bool     perfSkipWas[kTotalSlots] {};
    uint64_t slotSeenAt[kTotalSlots];   // (the block a slot last played in)
    bool     groupsLiveLast = false;
    bool     freshStart = true;
    std::atomic<int> fadedDone { 0 };
    std::atomic<uint32_t> resets { 0 };
    float fadeInL[kMaxBlock] {}, fadeInR[kMaxBlock] {}, fadeOldL[kMaxBlock] {}, fadeOldR[kMaxBlock] {};
    float* busL[1 + kGroups] {}; float* busR[1 + kGroups] {};
    void startFade (int slot, std::unique_ptr<Effect> old, bool self, int oldMode, int oldLat, std::vector<std::unique_ptr<Effect>>* freeNow);
    // (CP11 review A) routing changes while playing: what the last block had, and what a handover delivers to a group that has already run
    int  lastTrackDest[kMixTracks] {}, lastGroupDest[kGroups] {}, lastGOut[kGroups] {}, lastAlign = 0;
    float carryL[kGroups][kMaxBlock] {}, carryR[kGroups][kMaxBlock] {};
    bool carried[kGroups] {};
    void orderForHandovers (int n, int (&ord)[kGroups], int count);
public:
    int  orderCarries = 0;   // (blocks a handover had to carry to the next block - test / DIAGNOSTIC)
private:
    void finishFade (SlotFade* f, int slot, const FxSlot& s, int mode, int modeLat, bool lineFed, float* L, float* R, int n, double bpm);
public:
    bool plantSlotFade = false;          // (planted control only - PRV_ONLY=transitions: changes switch at once, as before the review)
private:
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
public:
    // (EXACT MODULATION, STUDY only) DESTINATION LEVEL: the engine and the hosted plug-ins keep their full buffers; the modulators are worked out every `fineStep` samples of
    // the song's own clock (cut there, not at the buffer's edges), and only what a route moves follows: a built-in insert runs in those pieces, a track's VOLUME and SENDS
    // go in straight lines between them. 0: off, as every build
    int fineStep = 0;   // (only through setFineStep)
    void setFineStep (int samples);   // (the message thread: everything it needs is made here, nothing on the audio thread)
    static constexpr int kFineSlots = 64;   // (slots a route moves at once; one past them moves once a buffer, as now)
private:
    int64_t fineClock = 0; int finePieces = 0; int fineEnd[kMaxBlock + 1] {};
    static constexpr int kFineEqs = 16; int fineEqRow[kModEqOwners] {}, fineEqRows = 0; std::vector<float> fineEq;   // (a channel's, group's, return's and the master's EQ: an instrument's plays before the mixer)
    int fineRow[kTotalSlots] {}, fineRows = 0; std::vector<float> fineOff;                 // the slots a route moves this block; each piece's offsets, slot by slot
    float fineMul[kMaxBlock][kMixTracks][kModStripParams] {}; bool fineStrip[kMixTracks] {};
    float fineGain[kModStripParams][kMaxBlock] {};
    // (PW.13) a group's VOLUME, SENDS and BALANCE, a return's VOLUME and BALANCE, the master's VOLUME: each piece's, and the line drawn through them this block
    float fineGroup[kMaxBlock][kGroups][4] {}, fineRet[kMaxBlock][kReturns][2] {}, fineMaster[kMaxBlock] {}, fineAux[4][kMaxBlock] {};
    template <typename At> bool fineLine (int k, float was, float rest, int n, At at)   // (false: at rest all through the block, as set)
    {
        bool moved = was != rest; int from = 0;
        for (int j = 0; j < finePieces; ++j) { const float to = at (j); moved |= to != rest; const int end = fineEnd[j]; const float step = (to - was) / (float) std::max (1, end - from); for (int i = from; i < end && i < n; ++i) fineAux[k][i] = was + step * (float) (i - from + 1); was = to; from = end; }
        return moved;
    }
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
