// Paula's Revenge - the mixer
#include "Numeric.h"
#include "Mixer.h"
#include "MixRouting.h"
#include <algorithm>
#include <bit>
#include <cmath>

namespace prv
{
namespace
{
    inline float dbToGain (float db) { return db <= -59.9f ? 0.0f : std::pow (10.0f, db / 20.0f); }
    float peakInto (std::atomic<float>& meter, const float* a, const float* b, int n)
    {
        float pk = 0;
        for (int i = 0; i < n; ++i) pk = std::max ({ pk, std::abs (a[i]), std::abs (b[i]) });
        if (pk > meter.load (std::memory_order_relaxed)) meter.store (pk, std::memory_order_relaxed);
        return pk;
    }
    float peakOf (const float* a, const float* b, int n)   // (item 39: a diagnostic metering point - no meter of its own)
    {
        float pk = 0;
        for (int i = 0; i < n; ++i) pk = std::max ({ pk, std::abs (a[i]), std::abs (b[i]) });
        return pk;
    }
}

static_assert (MixerEngine::kDuckRing >= MixerEngine::kMaxTrackDelay + MixerEngine::kMaxRouteDelay + MixerEngine::kMaxBlock
               && (MixerEngine::kDuckRing & (MixerEngine::kDuckRing - 1)) == 0, "the duck's history must hold the longest read (CP18 review s3)");

void MixerEngine::resetModNow()
{
    for (auto& t : stripMulNow) for (auto& v : t) v = 1.0f;
    for (auto& t : groupMulNow) { t[0] = t[1] = t[2] = 1.0f; t[3] = 0.0f; }
    for (auto& r : retModNow) { r[0] = 1.0f; r[1] = 0.0f; }
    masterModNow = 1.0f;
    for (auto& w : eqModWas) w = false;
}

void MixerEngine::runEq (ChannelEqProcessor& p, int c, const ChannelEq& eq, float* L, float* R, int n)
{
    // (MOD-V4) as set - exactly as before - or with its points moved by modulation, gliding from the last block's (and back, once let go)
    if (! eq.heard()) { eqModWas[c] = false; return; }
    if (fineStep > 0 && finePieces > 1 && fineEqRow[c] >= 0)
    {
        int from = 0;
        for (int j = 0; j < finePieces && from < n; ++j) { const int to = j == finePieces - 1 ? n : std::min (n, fineEnd[j]); modulatedEq (eq, fineEq.data() + ((size_t) j * kFineEqs + (size_t) fineEqRow[c]) * kModEqParams, eqModScratch); p.processGliding (L + from, R + from, to - from, eqModScratch); from = to; }
        eqModWas[c] = true; return;
    }
    const bool now = mods.eqModded[c];
    if (! now && ! eqModWas[c]) { p.process (L, R, n, eq); return; }
    eqModWas[c] = now;
    if (now) { modulatedEq (eq, mods.eqOff[c], eqModScratch); p.processGliding (L, R, n, eqModScratch); }
    else p.processGliding (L, R, n, eq);
}

MixerEngine::MixerEngine()
{
    clearAutomation();
    resetModNow();
    for (int r = 0; r < kReturns; ++r) { sendL[r].assign (kMaxBlock, 0.0f); sendR[r].assign (kMaxBlock, 0.0f); }
    for (int g = 0; g < kGroups; ++g) { groupL[g].assign (kMaxBlock, 0.0f); groupR[g].assign (kMaxBlock, 0.0f); }
    duckGain.assign (kMaxBlock, 1.0f);
    duckRing.assign (kDuckRing, 1.0f);   // (CP18 review s3: >= the longest read - a track's alignment plus a group's way, plus a block)
    duckAligned.assign (kMaxBlock, 1.0f);
    duckGroupGain.assign ((size_t) kGroups * kMaxBlock, 1.0f);
    duckNodeBuf.assign (kMaxBlock, 1.0f);
    duckEdgeBuf.assign ((size_t) duckrules::kOuts * kMaxBlock, 1.0f);
    for (auto& r : duckGroupRead) r = -1;
    std::fill (std::begin (fadeOf), std::end (fadeOf), (int8_t) -1);
    std::fill (std::begin (slotSeenAt), std::end (slotSeenAt), ~(uint64_t) 0);
    for (auto& d : trackAlign) d.setMax (kMaxTrackDelay);
    dryAlign.setMax (kMaxTrackDelay);
    for (auto& d : returnAlign) d.setMax (kMaxTrackDelay);
    for (auto& d : routeTrack) d.setMax (kMaxRouteDelay);
    for (auto& d : routeGroupOut) d.setMax (kMaxRouteDelay);
    for (auto& d : routeGroupSend) d.setMax (kMaxRouteDelay);
    for (auto& d : routeGroupSendB) d.setMax (kMaxRouteDelay);
    for (auto& d : routeRetIn) d.setMax (kMaxRouteDelay);
    scrL.assign (kMaxBlock, 0.0f); scrR.assign (kMaxBlock, 0.0f);
    retMasterL.assign (kMaxBlock, 0.0f); retMasterR.assign (kMaxBlock, 0.0f);
    scr2L.assign (kMaxBlock, 0.0f); scr2R.assign (kMaxBlock, 0.0f);
}

int MixerEngine::slotLatency (int slot) const
{
    if (slot < 0 || slot >= kTotalSlots || fx[slot] == nullptr || perfSkipWas[slot]) return 0;   // (D16: a skipped effect adds no delay - as in effect)
    return std::clamp (fx[slot]->latency(), 0, kMaxSlotDelay);
}

int MixerEngine::slotLatencyReported (int slot) const
{
    if (slot < 0 || slot >= kTotalSlots || fx[slot] == nullptr || perfSkipWas[slot]) return 0;
    return std::max (0, fx[slot]->latency());
}

bool MixerEngine::slotReady (const FxSlot& s, int slot) const
{
    return fx[slot] && fxType[slot] == s.type && (s.type != FxType::Plugin || fxKey[slot] == s.pluginKey);
}

// (CP12 review A) does a slot's effect count (its latency, its processing): as set - or, while a change to it waits, the one it has
bool MixerEngine::slotCounts (const FxSlot& s, int slot) const
{
    if (slotWaiting[slot]) return fx[slot] != nullptr;
    return s.type != FxType::None && slotReady (s, slot);
}

void MixerEngine::prepare (double sampleRate)
{
    sr = sampleRate;
    glideLen = gainGlideLength (sr);
    snapGlides();
    mods.prepare (sr);
    if (bankMods == nullptr) bankMods = std::make_unique<BankEngine>();   // (MOD-V4: off the audio thread, once)
    bankMods->prepare (sr);
    mods.pluginSets.reserve (mods.pluginSets.capacity() + kModBankSlots * kModRoutes);   // (the banks' plug-in parameters join the pool's)
    mods.instSets.reserve (mods.instSets.capacity() + kModBankSlots * kModRoutes);
    plugMoved.reserve (mods.pluginSets.capacity()); plugMovedNow.reserve (mods.pluginSets.capacity());
    plugMoved.clear();
    for (int b = 0; b < kAllBanks; ++b)
        for (int k = 0; k < kBankSources; ++k)
        {
            bankInstrOf[modBankSlot (b, k)] = b < kMixInstruments ? b : -1;   // (an instrument's notes trigger its bank; the mixer's: its own NOTES FROM / AUTO)
            bankLinkBase[modBankSlot (b, k)] = modBankSlot (b, 0);
        }
    resetModNow();
    for (auto& e : eq) e.prepare (sr);
    for (auto& e : groupEq) e.prepare (sr);
    for (auto& e : retEq) e.prepare (sr);
    masterEq.prepare (sr);
    for (auto& f : fx) if (f) f->prepare (sr);
}

void MixerEngine::setFeedbackRide (const MixerSettings& m, float v)
{
    // the first echo on return B with a FEEDBACK control: ridden to v (< 0: back to its own setting)
    for (int k = 0; k < kChannelInserts; ++k)
    {
        const auto& s = m.ret[1].inserts[k];
        if (! s.active()) continue;
        const auto& ps = fxParams (s.type);
        for (int i = 0; i < (int) ps.size(); ++i)
            if (ps[(size_t) i].name == "FEEDBACK")
            {
                if (v < 0) releaseAutomation (returnSlot (1, k), i); else setAutomation (returnSlot (1, k), i, v);
                return;
            }
    }
}

void MixerEngine::reset()
{
    resetExcept ({});
}

void MixerEngine::snapGlides()
{
    for (int t = 0; t < kMixTracks; ++t) { trkGl[t].snap(); for (auto& s : trkSendGl[t]) s.snap(); }
    for (int g = 0; g < kGroups; ++g) { grpGl[g].snap(); grpMuteGl[g].snap(); for (auto& s : grpSendGl[g]) s.snap(); }
    for (int r = 0; r < kReturns; ++r) { retGl[r].snap(); retMuteGl[r].snap(); }
    masterGl.snap();
}

void MixerEngine::restGlides (const MixerSettings& m)
{
    for (int t = 0; t < kMixTracks; ++t)
    {
        trkGl[t].hold (dbToGain (m.ch[t].volumeDb));
        for (int r = 0; r < kReturns; ++r) trkSendGl[t][r].hold (m.ch[t].send[r]);
    }
    for (int g = 0; g < kGroups; ++g)
    {
        grpGl[g].hold (dbToGain (m.group[g].volumeDb)); grpMuteGl[g].hold (m.group[g].mute ? 0.0f : 1.0f);
        for (int r = 0; r < kReturns; ++r) grpSendGl[g][r].hold (m.group[g].send[r]);
    }
    for (int r = 0; r < kReturns; ++r) { retGl[r].hold (dbToGain (m.ret[r].volumeDb)); retMuteGl[r].hold (m.ret[r].mute ? 0.0f : 1.0f); }
    masterGl.hold (dbToGain (m.master.volumeDb));
}

void MixerEngine::resetExcept (const std::vector<Pending>& replaced)
{
    bool skip[kTotalSlots] = {};
    for (const auto& p : replaced) if (p.slot >= 0 && p.slot < kTotalSlots) skip[p.slot] = true;
    mods.reset();
    if (bankMods) bankMods->reset();
    for (auto& t : throwTo) t = 0.0f;
    for (auto& t : throwNow) t = 0.0f;
    for (auto& t : verbTo) t = 0.0f;
    for (auto& t : verbNow) t = 0.0f;
    duckEnv = 0.0f;
    std::fill (duckRing.begin(), duckRing.end(), 1.0f); duckRingPos = 0; duckReadDelay = -1;
    for (auto& r : duckGroupRead) r = -1;
    for (auto& w : duckW) for (auto& x : w) x = 0.0f;
    duckFresh = true;
    dubEver = false;
    resetModNow();
    snapGlides();
    for (auto& e : eq) e.reset();
    for (auto& e : groupEq) e.reset();
    for (auto& e : retEq) e.reset();
    masterEq.reset();
    for (int i = 0; i < kTotalSlots; ++i) if (fx[i] && ! skip[i]) fx[i]->reset();
    for (auto& w : slotWaitFrom) w = 0;   // (CP12 review A: a change still waiting starts its wait again from here)
    perfWaitFrom = 0;
    for (auto& f : slotFades)   // (CP11 review A: a reset ends every fade - nothing of before plays after it)
        if (f.slot >= 0)
        {
            fadeOf[f.slot] = -1; f.slot = -1;
            if (f.old) { f.done = true; fadedDone.fetch_add (1, std::memory_order_relaxed); }
        }
    dryAlign.clear();
    for (auto& d : returnAlign) d.clear();
    forgetRoutes();
    freshStart = true;
    resets.fetch_add (1, std::memory_order_relaxed);   // (CP11 review A: the next block starts from nothing - no transition from what was before)
}

void MixerEngine::forgetRoutes()
{
    for (auto& d : routeTrack) d.forget();
    for (auto& d : routeGroupOut) d.forget();
    for (auto& d : routeGroupSend) d.forget();
    for (auto& d : routeGroupSendB) d.forget();
    for (auto& d : routeRetIn) d.forget();
}

std::vector<MixerEngine::Pending> MixerEngine::plan (const MixerSettings& m, bool reloadAll) const
{
    std::vector<Pending> out;
    for (int i = 0; i < kTotalSlots; ++i)
    {
        const auto& s = m.slot (i);
        const FxType want = s.type;
        const std::string key = want == FxType::Plugin ? s.pluginKey : std::string();
        const bool have = fx[i] != nullptr || (want == FxType::Plugin && fxType[i] == FxType::Plugin);
        if (want == fxType[i] && key == fxKey[i] && (want == FxType::None || have) && ! (reloadAll && want != FxType::None)) continue;
        Pending p { i, want, key, nullptr };
        if (want == FxType::Plugin) { if (pluginFactory) p.fx = pluginFactory (i, s, sr); }
        else p.fx = makeEffect (want);
        if (p.fx && want != FxType::Plugin) p.fx->prepare (sr);   // (the factory prepares plug-ins)
        if (want != FxType::None && slotDelay[i] == nullptr && slotPlace (i).owner != SlotOwner::Instrument)   // (instrument inserts: no delay kept)
        {
            p.line = std::make_unique<DelayLine>();
            p.line->setMax (kMaxSlotDelay);
        }
        out.push_back (std::move (p));
    }
    return out;
}

void MixerEngine::apply (std::vector<Pending>& changes, std::vector<std::unique_ptr<Effect>>& old, bool fade)
{
    collectFaded (old);
    deferredChanges = false;
    std::fill (std::begin (slotWaiting), std::end (slotWaiting), false);
    std::vector<Pending> waiting;
    for (auto& p : changes)
    {
        // (CP11 review A) a strip's effect changed while playing: what it played fades out as the new one fades in
        const auto owner = slotPlace (p.slot).owner;
        // (only a slot that played in the last block: one that hasn't played since it was last changed - nothing playing, a song just
        // set up - simply takes the new effect)
        const bool fading = fade && ! plantSlotFade && owner != SlotOwner::Instrument && owner != SlotOwner::None && slotSeenAt[p.slot] == blockCount;
        // (CP12 review A) a slot still fading from its last change, or no fade free: this change waits (made at the next sync - the
        // editor's timer asks: changesDeferred) - never forced, never cutting a fade short
        if (fading && ! plantCutFades && (fadeOf[p.slot] >= 0 || freeFade() < 0))
        {
            // (meanwhile the slot plays on exactly as it is: its effect, on or bypassed as it was, with the controls it last had)
            slotWaiting[p.slot] = true;
            waitOn[p.slot] = slotWasMode[p.slot];
            for (int i = 0; i < kFxParams; ++i) waitP[p.slot][i] = uiFxEff[p.slot][i].load (std::memory_order_relaxed);
            if (slotWaitFrom[p.slot] == 0) slotWaitFrom[p.slot] = mixSamples + 1;
            waiting.push_back (std::move (p)); ++slotFadeDeferrals; deferredChanges = true;
            continue;
        }
        if (slotWaitFrom[p.slot] != 0) { longestSlotWait = std::max (longestSlotWait, mixSamples + 1 - slotWaitFrom[p.slot]); slotWaitFrom[p.slot] = 0; }
        std::unique_ptr<Effect> was = std::move (fx[p.slot]);
        if (fading)
            startFade (p.slot, slotWasMode[p.slot] == 1 ? std::move (was) : nullptr, false, slotWasMode[p.slot], slotWasLat[p.slot], &old);
        if (was) old.push_back (std::move (was));
        fx[p.slot] = std::move (p.fx);
        if (p.line != nullptr && slotDelay[p.slot] == nullptr) slotDelay[p.slot] = std::move (p.line);   // (a pointer moved: nothing allocated here)
        fxType[p.slot] = p.type;
        fxKey[p.slot] = p.key;
        for (auto& a : autoParam[p.slot]) a = -1.0f;
        autoOn[p.slot] = -1;
    }
    changes = std::move (waiting);   // (what waits goes back to the caller - freed off the audio thread; planned again next sync)
}

int MixerEngine::freeFade() const
{
    for (int i = 0; i < kSlotFades; ++i) if (slotFades[i].slot < 0 && ! slotFades[i].old) return i;
    return -1;
}

// (CP12 review A) PERFORMANCE taking effects out / putting them back: made at the start of a block (before the latencies are added up), a
// slot at a time - one still fading from an earlier change waits for it to finish, never cut short
void MixerEngine::publishTransitionStats()
{
    int deferrals = 0, waiting = 0; int64_t longest = 0;
    int pauses = extPauses, skips = extSkips; int64_t paused = extPaused, skipped = extSkipped;
    auto add = [&] (const XLine& d) { deferrals += d.deferrals; waiting += d.waiting() ? 1 : 0; longest = std::max (longest, d.maxDeferral);
                                      pauses += d.pauses; skips += d.skips; paused = std::max (paused, d.pausedSamples); skipped = std::max (skipped, d.skippedSamples); };
    for (bool w : slotWaiting) waiting += w ? 1 : 0;   // (and the slots: effects changes, PERFORMANCE)
    waiting += perfSkipChanged ? 1 : 0;
    for (const auto& d : trackAlign) add (d);
    add (dryAlign);
    for (const auto& d : returnAlign) add (d);
    for (const auto& d : routeTrack) add (d);
    for (const auto& d : routeGroupOut) add (d);
    for (const auto& d : routeGroupSend) add (d);
    for (const auto& d : routeGroupSendB) add (d);
    for (const auto& d : routeRetIn) add (d);
    uiLineDeferrals.store (deferrals, std::memory_order_relaxed);
    uiWaitingNow.store (waiting, std::memory_order_relaxed);
    uiLongestWait.store (std::max (longest, longestSlotWait), std::memory_order_relaxed);   // (lines and slots: the longest any change waited)
    uiSlotDeferrals.store (slotFadeDeferrals, std::memory_order_relaxed);
    uiCarries.store (orderCarries, std::memory_order_relaxed);
    uiPauses.store (pauses, std::memory_order_relaxed); uiSkips.store (skips, std::memory_order_relaxed);
    uiPaused.store (paused, std::memory_order_relaxed); uiSkipped.store (skipped, std::memory_order_relaxed);
}

// (Production Workflow item 9) TRACK ORDER - see Mixer.h
void MixerEngine::permuteTracks (const std::array<int, kMixTracks>& perm)
{
    // where each slot goes: a track's insert k to the same insert of its new place; every other slot stays
    int to[kTotalSlots];
    for (int s = 0; s < kTotalSlots; ++s)
    {
        const auto p = slotPlace (s);
        to[s] = p.owner == SlotOwner::Track && p.index >= 0 && p.index < kMixTracks ? trackSlot (perm[(size_t) p.index], p.k) : s;
    }
    // new[to[i]] = old[i], following each cycle with swaps
    auto cycles = [] (const int* dest, int count, auto&& swapAt)
    {
        bool done[kTotalSlots] {};
        for (int s = 0; s < count; ++s)
        {
            if (done[s]) continue;
            done[s] = true;
            for (int j = dest[s]; j != s; j = dest[j]) { swapAt (s, j); done[j] = true; }
        }
    };
    auto swapAtomic = [] (auto& a, auto& b) { const auto x = a.load (std::memory_order_relaxed); a.store (b.load (std::memory_order_relaxed), std::memory_order_relaxed); b.store (x, std::memory_order_relaxed); };
    cycles (to, kTotalSlots, [&] (int a, int b)
    {
        using std::swap;
        swap (fx[a], fx[b]); swap (fxType[a], fxType[b]); swap (fxKey[a], fxKey[b]); swap (autoParam[a], autoParam[b]); swap (autoOn[a], autoOn[b]);
        swap (slotDelay[a], slotDelay[b]); swap (perfSkip[a], perfSkip[b]); swap (perfSkipWas[a], perfSkipWas[b]);
        swap (slotWaiting[a], slotWaiting[b]); swap (slotWaitFrom[a], slotWaitFrom[b]); swap (waitOn[a], waitOn[b]); swap (waitP[a], waitP[b]);
        swap (fadeOf[a], fadeOf[b]); swap (slotWasMode[a], slotWasMode[b]); swap (slotWasLat[a], slotWasLat[b]); swap (slotSeenAt[a], slotSeenAt[b]);
        swap (slotNotesSeen[a], slotNotesSeen[b]);
        swapAtomic (uiFxStep[a], uiFxStep[b]); swapAtomic (uiFxGr[a], uiFxGr[b]); swapAtomic (uiFxEffAt[a], uiFxEffAt[b]);
        for (int i = 0; i < kFxParams; ++i) swapAtomic (uiFxEff[a][i], uiFxEff[b][i]);
    });
    for (auto& f : slotFades) if (f.slot >= 0 && f.slot < kTotalSlots) f.slot = to[f.slot];
    // each track's own
    int tt[kMixTracks];
    for (int t = 0; t < kMixTracks; ++t) tt[t] = perm[(size_t) t];
    cycles (tt, kMixTracks, [&] (int a, int b)
    {
        using std::swap;
        swap (eq[a], eq[b]); swap (stripMulNow[a], stripMulNow[b]); swap (stripAuto[a], stripAuto[b]); swap (eqModWas[a], eqModWas[b]);
        swap (trkGl[a], trkGl[b]); swap (trkSendGl[a], trkSendGl[b]);   // (PW.4: a track's glides follow it)
        swap (throwTo[a], throwTo[b]); swap (throwNow[a], throwNow[b]); swap (verbTo[a], verbTo[b]); swap (verbNow[a], verbNow[b]);
        swap (trackAlign[a], trackAlign[b]); swap (routeTrack[a], routeTrack[b]);
        swap (inputLat[a], inputLat[b]); swap (blkTrack[a], blkTrack[b]); swap (lastTrackDest[a], lastTrackDest[b]); swap (trackNotes[a], trackNotes[b]);
        swapAtomic (trackPeak[a], trackPeak[b]); swapAtomic (uiTrackLat[a], uiTrackLat[b]);
    });
    mods.permuteTracks (perm);
    if (bankMods) bankMods->permuteTracks (perm);
}

void MixerEngine::takePerformanceSkips()
{
    if (! perfSkipChanged) return;
    bool still = false;
    for (int sn = 0; sn < kTotalSlots; ++sn)
    {
        if (perfSkip[sn] == perfSkipWas[sn]) continue;
        if (! plantCutFades && (fadeOf[sn] >= 0 || (! plantSlotFade && slotSeenAt[sn] + 1 == blockCount && freeFade() < 0))) { still = true; ++slotFadeDeferrals; continue; }
        if (! perfSkip[sn] && fx[sn]) fx[sn]->reset();   // (put back: it starts afresh)
        if (! plantSlotFade && slotSeenAt[sn] + 1 == blockCount) startFade (sn, nullptr, true, slotWasMode[sn], slotWasLat[sn], nullptr);
        perfSkipWas[sn] = perfSkip[sn];
    }
    perfSkipChanged = still;
    if (still && perfWaitFrom == 0) perfWaitFrom = mixSamples + 1;
    if (! still && perfWaitFrom != 0) { longestSlotWait = std::max (longestSlotWait, mixSamples + 1 - perfWaitFrom); perfWaitFrom = 0; }
}

void MixerEngine::startFade (int slot, std::unique_ptr<Effect> was, bool self, int oldMode, int oldLat, std::vector<std::unique_ptr<Effect>>* freeNow)
{
    auto end = [&] (SlotFade& f)
    {
        if (f.slot >= 0) fadeOf[f.slot] = -1;
        f.slot = -1;
        if (! f.old) return;
        if (freeNow != nullptr) freeNow->push_back (std::move (f.old));
        else { f.done = true; fadedDone.fetch_add (1, std::memory_order_relaxed); }   // (the audio thread frees nothing: collected later)
    };
    if (fadeOf[slot] >= 0) end (slotFades[fadeOf[slot]]);   // (a fade still running: it ends here)
    int fi = -1;
    for (int i = 0; i < kSlotFades && fi < 0; ++i) if (slotFades[i].slot < 0 && ! slotFades[i].old) fi = i;
    if (fi < 0) { if (was && freeNow != nullptr) freeNow->push_back (std::move (was)); return; }   // (all busy: this one switches at once)
    auto& f = slotFades[fi];
    f.slot = slot; f.old = std::move (was); f.self = self; f.oldMode = oldMode; f.oldLat = oldLat; f.k = 0; f.done = false;
    for (int i = 0; i < kFxParams; ++i) f.p[i] = uiFxEff[slot][i].load (std::memory_order_relaxed);
    fadeOf[slot] = (int8_t) fi;
}

bool MixerEngine::holdsAudio() const
{
    if (routePathLast) return true;
    for (const auto& f : slotFades) if (f.slot >= 0) return true;
    for (const auto& d : trackAlign) if (d.delay() != 0 || d.inTransition()) return true;
    if (dryAlign.delay() != 0 || dryAlign.inTransition()) return true;
    for (const auto& d : returnAlign) if (d.delay() != 0 || d.inTransition()) return true;
    for (float v : blkGroup) if (v > 1.0e-6f) return true;    // (-120 dB: a tail still dying away)
    for (float v : blkReturn) if (v > 1.0e-6f) return true;
    return false;
}

void MixerEngine::collectFaded (std::vector<std::unique_ptr<Effect>>& old)
{
    for (auto& f : slotFades) if (f.slot < 0 && f.old) { old.push_back (std::move (f.old)); f.done = false; }
    fadedDone.store (0, std::memory_order_relaxed);
}

void MixerEngine::syncEffects (const MixerSettings& m, std::vector<std::unique_ptr<Effect>>& old)
{
    auto changes = plan (m);
    apply (changes, old);
}

void MixerEngine::releaseAutomation (int slot, int param)
{
    for (int k = 0; k < plugAutoN; ++k) if (plugAuto[k].slot == slot && plugAuto[k].param == param) { plugAuto[k] = plugAuto[--plugAutoN]; break; }
    if (slot >= 0 && slot < kTotalSlots && param >= 0 && param < kFxParams) autoParam[slot][param] = -1.0f;
}

void MixerEngine::setStripAutomation (int track, int what, float v)
{
    if (track >= 0 && track < kMixTracks && what >= 0 && what < kModStripParams) stripAuto[track][what] = v < 0 ? -1.0f : std::clamp (v, 0.0f, 1.0f);
}

void MixerEngine::setGroupStripAutomation (int g, int what, float v)
{
    if (g >= 0 && g < kGroups && what >= 0 && what < kModGroupStripParams) groupAuto[g][what] = v < 0 ? -1.0f : std::clamp (v, 0.0f, 1.0f);
}

uint32_t MixerEngine::groupSendsMoved (const MixerSettings& m) const
{
    if (plantIgnoreMovedSends) return 0;
    uint32_t bits = mixroute::modMovedSends (m);
    for (int g = 0; g < kGroups; ++g) for (int r = 0; r < kReturns; ++r) if (groupAuto[g][1 + r] >= 0.0f) bits |= 1u << (g * kReturns + r);
    return bits;
}

void MixerEngine::settlePluginParams()
{
    plugMovedNow.clear();
    for (const auto& ps : mods.pluginSets)
        if (ps.slot >= 0 && ps.slot < kTotalSlots && fxType[ps.slot] == FxType::Plugin && fx[ps.slot] && plugMovedNow.size() < plugMovedNow.capacity())
            plugMovedNow.push_back ({ ps.slot, ps.param, ps.base, fx[ps.slot].get() });
    // (the same ones as last block, in the same order - nearly always: nothing to look for)
    bool same = plugMoved.size() == plugMovedNow.size();
    for (size_t k = 0; same && k < plugMoved.size(); ++k) same = plugMoved[k].slot == plugMovedNow[k].slot && plugMoved[k].param == plugMovedNow[k].param;
    if (! same)
        for (const auto& w : plugMoved)
        {
            bool still = false;
            for (const auto& q : plugMovedNow) if (q.slot == w.slot && q.param == w.param) { still = true; break; }
            if (still || fxType[w.slot] != FxType::Plugin || fx[w.slot] == nullptr || fx[w.slot].get() != w.fx) continue;   // (another plug-in there now: not its value)
            float v = w.base;
            for (int k = 0; k < plugAutoN; ++k) if (plugAuto[k].slot == w.slot && plugAuto[k].param == w.param) { v = plugAuto[k].v; break; }
            fx[w.slot]->setParameter (w.param, std::clamp (v, 0.0f, 1.0f));
        }
    std::swap (plugMoved, plugMovedNow);
}

void MixerEngine::clearAutomation()
{
    plugAutoN = 0;
    for (auto& s : stripAuto) for (auto& a : s) a = -1.0f;
    for (auto& s : groupAuto) for (auto& a : s) a = -1.0f;
    for (auto& s : autoParam) for (auto& a : s) a = -1.0f;
    for (int m = 0; m < kMods; ++m) mods.setMacro (m, -1.0f);   // (MACROs back to their knobs)
    for (int i = 0; i < kMixInstruments; ++i) for (int k = 0; k < kInstMacros; ++k) mods.setInstMacro (i, k, -1.0f);
    clearOnOff();
}

void MixerEngine::clearOnOff (int slot)
{
    for (int i = 0; i < kTotalSlots; ++i) if (slot < 0 || i == slot) autoOn[i] = -1;
}

void MixerEngine::setAutomation (int slot, int param, float v)
{
    if (slot < 0 || slot >= kTotalSlots || param < 0) return;
    v = std::clamp (v, 0.0f, 1.0f);
    if (param == kAutoOnOff) { autoOn[slot] = autoValueOn (v) ? 1 : 0; return; }
    if (fxType[slot] == FxType::Plugin)
    {
        if (fx[slot]) fx[slot]->setParameter (param, v);
        int k = 0;
        while (k < plugAutoN && ! (plugAuto[k].slot == slot && plugAuto[k].param == param)) ++k;
        if (k < kPlugAutoMax) { plugAuto[k] = { slot, param, v }; plugAutoN = std::max (plugAutoN, k + 1); }
    }
    else if (param < kFxParams) autoParam[slot][param] = v;
}

// (Test Build 6, D7) which notes retrigger a slot's effect: its track's, its instrument's; none on returns and the master
int MixerEngine::slotNoteCount (int slot) const
{
    const auto p = slotPlace (slot);
    if (p.owner == SlotOwner::Track) return trackNotes[p.index];
    if (p.owner == SlotOwner::Instrument) return instNotes[p.index];
    return -1;   // (a return's, a group's, the master's)
}

void MixerEngine::runInserts (const FxSlot* slots, SlotOwner who, int index, float* L, float* R, int n, double bpm)
{
    // (NEW-003 / PR-AUD-015) nothing non-finite goes into an effect; an effect that makes it is reset (its state is lost
    // anyway) and its output silenced for that block
    if (containNonFinite (L, R, n) > 0) nonFiniteEvents.fetch_add (1, std::memory_order_relaxed);
    const int count = insertCount (who);
    for (int k = 0; k < count; ++k)
    {
        const FxSlot& s = slots[k];
        const int sn = slotNumber (who, index, k);
        // (D16 PERFORMANCE, with consent: straight through, no delay - back when performing ends). (CP11 review A) taken out or put back
        // while playing, it crossfades; put back, it starts afresh (nothing it held from before it was taken out plays)
        const bool skipNow = perfSkipWas[sn];   // (CP12 review A: the state in effect - takePerformanceSkips makes the change)
        SlotFade* fade = fadeOf[sn] >= 0 ? &slotFades[fadeOf[sn]] : nullptr;
        if (fade != nullptr && fade->k < XLine::kEdge) { std::copy (L, L + n, fadeInL); std::copy (R, R + n, fadeInR); }
        int mode = 0, modeLat = 0;
        bool lineFed = false;
        if (skipNow) { finishFade (fade, sn, s, mode, modeLat, lineFed, L, R, n, bpm); continue; }
        if (slotWaiting[sn] && fx[sn])
        {
            // (CP12 review A) a change to this slot waits for its fade: it plays on as it was
            const int lat = slotLatency (sn);
            if (waitOn[sn] == 1)
            {
                if (slotDelay[sn] != nullptr && lat > 0) { slotDelay[sn]->write (L, R, n); lineFed = true; }
                fx[sn]->process (L, R, n, waitP[sn], bpm);
                mode = 1; modeLat = lat;
            }
            else if (waitOn[sn] == 2 && lat > 0 && slotDelay[sn] != nullptr)
            {
                std::copy (L, L + n, fxScrL); std::copy (R, R + n, fxScrR);
                fx[sn]->process (fxScrL, fxScrR, n, waitP[sn], bpm);
                slotDelay[sn]->process (L, R, n, lat); lineFed = true; mode = 2; modeLat = lat;
            }
            finishFade (fade, sn, s, mode, modeLat, lineFed, L, R, n, bpm);
            continue;
        }
        // (an effect that hasn't been created yet for a new type is skipped)
        const int ov = autoOn[sn];
        const bool on = ov >= 0 ? (ov == 1 && s.type != FxType::None) : s.active();
        const bool ready = slotReady (s, sn);
        // (Test Build 6, D7) the song position and this block's notes, for the effect that follows them
        const int notes = slotNoteCount (sn);
        const bool noteHit = notes >= 0 && notes != slotNotesSeen[sn];
        if (notes >= 0) slotNotesSeen[sn] = notes;
        if (on && ready && s.type != FxType::Plugin) { fx[sn]->setTransport (songPpq, songPlaying, noteHit); fx[sn]->setEnhanced (smoothAllowed); }
        if (! on && ready)
        {
            // switched off or bypassed: the audio still waits as long as the effect would make it.
            // (CP11 review A) a latent effect keeps running on a copy of its input (its output unused), so switched on again it carries on
            // from the audio just played - never from what it held when it was switched off; its BYPASS line likewise hears it all
            const int lat = slotLatency (sn);
            if (lat > 0 && ! plantBypassFeed && s.type != FxType::None)
            {
                std::copy (L, L + n, fxScrL); std::copy (R, R + n, fxScrR);
                fx[sn]->process (fxScrL, fxScrR, n, s.p, bpm);
            }
            if (lat > 0 && slotDelay[sn] != nullptr) { slotDelay[sn]->process (L, R, n, lat); lineFed = true; mode = 2; modeLat = lat; }
        }
        if (on && ready)
        {
            // (CP11 review A) a latent effect's bypass line hears what the effect hears: switched to BYPASS it carries on from the audio
            // just played, never from what it held from an earlier bypass
            if (slotDelay[sn] != nullptr && slotLatency (sn) > 0 && ! plantBypassFeed) { slotDelay[sn]->write (L, R, n); lineFed = true; }
            mode = 1; modeLat = slotLatency (sn);
            const float* a = autoParam[sn];
            bool automated = false;
            if (s.type != FxType::Plugin) for (int i = 0; i < kFxParams; ++i) automated |= a[i] >= 0;
            const bool modded = s.type != FxType::Plugin && mods.slotModded[sn];
            const bool morphInert = s.type == FxType::Morph && ! morphShapeAllowed;   // (MF-001: a song that hasn't switched LFO SHAPEs on)
            if (automated || modded || s.type == FxType::Tremolo || morphInert)
            {
                float p[kFxParams];
                for (int i = 0; i < kFxParams; ++i) p[i] = a[i] >= 0 ? a[i] : s.p[i];
                if (modded)
                {
                    // MODULATION moves it from there (a switch flips past the middle)
                    const auto& info = fxParams (s.type);
                    for (int i = 0; i < kFxParams; ++i)
                    {
                        const float o = mods.slotOffset[sn][i];
                        if (o == 0.0f) continue;
                        p[i] = std::clamp (p[i] + o, 0.0f, 1.0f);
                        if (i < (int) info.size() && info[(size_t) i].toggle) p[i] = p[i] > 0.5f ? 1.0f : 0.0f;
                    }
                }
                // (Test Build 6, D7) the GATE's mode is the slot's own setting (never automated or modulated), and works only
                // in a song that has switched a GATE on (an older song's leftovers stay inert)
                if (s.type == FxType::Tremolo) p[kGateMode] = gateAllowed ? s.p[kGateMode] : 0.0f;
                if (morphInert) p[kMorphLfoShape] = 0.0f;   // (its twelfth place inert: SINE, as it played)
                const int fineAt = fineStep > 0 && modded && finePieces > 1 ? fineRow[sn] : -1;
                if (fineAt >= 0)
                {
                    const auto& info = fxParams (s.type); int from = 0; uint32_t moves = 0;   // (what a route moves in any piece: in the others it is where it is set - never what the piece before left)
                    for (int j = 0; j < finePieces; ++j) { const float* off = fineOff.data() + ((size_t) j * kFineSlots + (size_t) fineAt) * kFxParams; for (int i = 0; i < kFxParams; ++i) if (off[i] != 0.0f) moves |= 1u << i; }
                    for (int j = 0; j < finePieces; ++j)
                    {
                        const float* off = fineOff.data() + ((size_t) j * kFineSlots + (size_t) fineAt) * kFxParams;
                        for (int i = 0; i < kFxParams; ++i) { if ((moves >> i & 1u) == 0) continue; p[i] = std::clamp ((a[i] >= 0 ? a[i] : s.p[i]) + off[i], 0.0f, 1.0f); if (i < (int) info.size() && info[(size_t) i].toggle) p[i] = p[i] > 0.5f ? 1.0f : 0.0f; }
                        fx[sn]->process (L + from, R + from, fineEnd[j] - from, p, bpm); from = fineEnd[j];
                    }
                }
                else fx[sn]->process (L, R, n, p, bpm);
                publishEffective (sn, p);
            }
            else { fx[sn]->process (L, R, n, s.p, bpm); publishEffective (sn, s.p); }
            if (containNonFinite (L, R, n) > 0)
            {
                fx[sn]->reset();
                nonFiniteEvents.fetch_add (1, std::memory_order_relaxed);
            }
        }
        // (Test Build 6, WP8) where the GATE is, for its editor (display only)
        if (s.type == FxType::Tremolo) uiFxStep[sn].store (on && ready ? fx[sn]->position() : -1, std::memory_order_relaxed);
        if (s.type == FxType::Compressor && on && ready)
        {
            const float gr = fx[sn]->gainReductionDb();
            if (gr < uiFxGr[sn].load (std::memory_order_relaxed)) uiFxGr[sn].store (gr, std::memory_order_relaxed);
        }
        finishFade (fade, sn, s, mode, modeLat, lineFed, L, R, n, bpm);
    }
}

void MixerEngine::setFineStep (int samples) { fineStep = std::clamp (samples, 0, kMaxBlock); if (fineStep > 0) { fineOff.assign ((size_t) (kMaxBlock / fineStep + 2) * kFineSlots * kFxParams, 0.0f); fineEq.assign ((size_t) (kMaxBlock / fineStep + 2) * kFineEqs * kModEqParams, 0.0f); } }

// (CP11 review A) a slot whose effect changed while playing: its old output (straight through, its old effect, or its BYPASS line at the
// old latency - from this block's input) fades out over kEdge samples as the new one fades in; a longer latency pauses (the new output
// waits the difference, then fades in), a shorter one skips. Afterwards the slot is exactly as it would be without the change
void MixerEngine::finishFade (SlotFade* f, int sn, const FxSlot&, int mode, int modeLat, bool lineFed, float* L, float* R, int n, double bpm)
{
    slotWasMode[sn] = (uint8_t) mode;
    slotWasLat[sn] = modeLat;
    slotSeenAt[sn] = blockCount;
    if (f == nullptr) return;
    // the new effect starts empty: its output means something after its latency (newStart); the old one plays what it already holds up to
    // then (or all of it, if the new one is slower: a pause by the difference), then they crossfade - a skip by the difference if shorter
    constexpr int E = XLine::kEdge;
    const int newStart = mode == 0 ? 0 : modeLat;
    const int oldEnd = std::min (f->oldLat, newStart);
    if (f->k < oldEnd + E)
    {
        Effect* oldFx = f->oldMode != 1 ? nullptr : (f->self ? fx[sn].get() : f->old.get());
        if (f->oldMode == 2 && slotDelay[sn] != nullptr)
        {
            if (! lineFed) slotDelay[sn]->write (fadeInL, fadeInR, n);
            slotDelay[sn]->readBack (fadeOldL, fadeOldR, n, f->oldLat);
        }
        else
        {
            std::copy (fadeInL, fadeInL + n, fadeOldL); std::copy (fadeInR, fadeInR + n, fadeOldR);
            if (oldFx != nullptr) oldFx->process (fadeOldL, fadeOldR, n, f->p, bpm);
        }
    }
    for (int i = 0; i < n; ++i)
    {
        const int kk = f->k + i;
        const float go = kk < oldEnd ? 1.0f : (kk < oldEnd + E ? 1.0f - XLine::edgeIn (kk - oldEnd) : 0.0f);
        const float gn = kk < newStart ? 0.0f : (kk < newStart + E ? XLine::edgeIn (kk - newStart) : 1.0f);
        L[i] = gn * L[i] + (go > 0.0f ? go * fadeOldL[i] : 0.0f);
        R[i] = gn * R[i] + (go > 0.0f ? go * fadeOldR[i] : 0.0f);
    }
    f->k += n;
    if (f->k >= std::max (oldEnd, newStart) + E)
    {
        fadeOf[sn] = -1; f->slot = -1;
        if (f->old) { f->done = true; fadedDone.fetch_add (1, std::memory_order_relaxed); }   // (freed off the audio thread: collectFaded)
    }
}

// (CP11 review A) the order the groups run in: the routing's (every group after the groups feeding it), unless a route line delivers this
// block to a group that order runs earlier (a handover still delivering to an old destination) - then an order that has every group after
// everything delivering to it, keeping the routing's order otherwise. Where none exists (two groups that swapped places, both delivering to
// each other in the same block), the routing's order stays and what reaches a group that has already run arrives at the start of the
// next block (carried; defined in MIXER_TRANSITIONS.md)
void MixerEngine::orderForHandovers (int n, int (&ord)[kGroups], int count)
{
    // two groups that swapped places, one still delivering to the other as the other starts delivering to it: the new delivery waits
    // (its handover put off a block at a time, what it takes over from carrying on meanwhile) until the old one has finished
    for (int pass = 0; pass < kGroups; ++pass)
    {
        bool moved = false;
        for (int g = 0; g < kGroups; ++g)
        {
            const int d = routeGroupOut[g].startingDest (n);
            if (d < 1 || d - 1 == g) continue;
            if ((routeGroupOut[d - 1].activeDests (n) >> (g + 1)) & 1u) { routeGroupOut[g].postpone (n); moved = true; }
        }
        if (! moved) break;
    }
    bool before[kGroups][kGroups] {};   // (before[a][b]: a delivers to b this block)
    for (int g = 0; g < kGroups; ++g)
    {
        const unsigned d = routeGroupOut[g].activeDests (n);
        for (int x = 1; x <= kGroups; ++x) if (((d >> x) & 1u) && x - 1 != g) before[g][x - 1] = true;
    }
    int pos[kGroups] {};
    for (int i = 0; i < count; ++i) pos[ord[i]] = i;
    bool fine = true;
    for (int a = 0; a < kGroups; ++a) for (int b = 0; b < kGroups; ++b) if (before[a][b] && pos[a] > pos[b]) fine = false;
    if (fine) return;
    int out[kGroups] {}, k = 0;
    bool placed[kGroups] {};
    while (k < count)
    {
        int pick = -1;
        for (int i = 0; i < count && pick < 0; ++i)
        {
            const int g = ord[i];
            if (placed[g]) continue;
            bool free = true;
            for (int a = 0; a < kGroups && free; ++a) if (before[a][g] && ! placed[a]) free = false;
            if (free) pick = g;
        }
        if (pick < 0) { ++orderCarries; return; }   // (a circle: the routing's order, carried)
        placed[pick] = true; out[k++] = pick;
    }
    for (int i = 0; i < count; ++i) ord[i] = out[i];
}

void MixerEngine::orderNodesForHandovers (int n, int (&ord)[mixroute::kNodes], int count, const bool (&sendOn)[kGroups][kReturns])
{
    // (CP15 review s5) the graph's version: a group's or a return's new delivery that would close a circle with deliveries still finishing
    // (any length, through the sends too) waits a block at a time - what it takes over from carrying on meanwhile - so no routing change
    // ever feeds anything back into itself, not even for a moment; then every node runs after every node delivering to it this block
    using mixroute::kNodes;
    auto lineOf = [this] (int a) -> XLine& { return a < kGroups ? routeGroupOut[a] : returnAlign[a - kGroups]; };
    auto deliveries = [&] (uint32_t (&adj)[kNodes])
    {
        for (int a = 0; a < kNodes; ++a)
        {
            adj[a] = 0;
            const unsigned d = lineOf (a).activeDests (n);
            for (int x = 1; x <= kGroups; ++x) if (((d >> x) & 1u) && x - 1 != a) adj[a] |= 1u << (x - 1);
        }
        for (int g = 0; g < kGroups; ++g) for (int r = 0; r < kReturns; ++r) if (sendOn[g][r]) adj[g] |= 1u << mixroute::retNode (r);
    };
    for (int pass = 0; pass < kNodes; ++pass)
    {
        bool moved = false;
        for (int a = 0; a < kNodes; ++a)
        {
            const int d = lineOf (a).startingDest (n);
            if (d < 1 || d - 1 == a) continue;
            uint32_t adj[kNodes]; deliveries (adj);
            adj[a] &= ~(1u << (d - 1));   // (without the delivery starting: can where it goes reach back to it?)
            if (mixroute::reaches (adj, d - 1, a)) { lineOf (a).postpone (n); moved = true; }
        }
        if (! moved) break;
    }
    uint32_t adj[kNodes]; deliveries (adj);
    int pos[kNodes] {};
    for (int i = 0; i < count; ++i) pos[ord[i]] = i;
    bool fine = true;
    for (int a = 0; a < count; ++a)
        for (int b = 0; b < count; ++b)
            if (((adj[ord[a]] >> ord[b]) & 1u) && a > b) fine = false;
    if (fine) return;
    int out[kNodes] {}, k = 0;
    uint32_t placed = 0;
    while (k < count)
    {
        int pick = -1;
        for (int i = 0; i < count && pick < 0; ++i)
        {
            const int x = ord[i];
            if (((placed >> x) & 1u) != 0) continue;
            bool free = true;
            for (int y = 0; y < kNodes && free; ++y) if (((adj[y] >> x) & 1u) && ((placed >> y) & 1u) == 0 && y != x) free = false;
            if (free) pick = x;
        }
        if (pick < 0) { ++orderCarries; return; }   // (a circle: the routing's order, carried)
        placed |= 1u << pick; out[k++] = pick;
    }
    for (int i = 0; i < count; ++i) ord[i] = out[i];
}

void MixerEngine::publishEffective (int slot, const float* p)
{
    // (Mac feedback MF-004) what this block's effect was given, for the knobs' live markers (display only)
    for (int i = 0; i < kFxParams; ++i) uiFxEff[slot][i].store (p[i], std::memory_order_relaxed);
    uiFxEffAt[slot].store (blockCount, std::memory_order_relaxed);
}

void MixerEngine::process (const MixerSettings& m, float* const* tL, float* const* tR, int numTracks,
                           const float* exL, const float* exR, float* outL, float* outR, int n, double bpm)
{
    uiBlocks.store (++blockCount, std::memory_order_relaxed);   // (MF-004: the block the live markers are stamped with)
    struct FineClock { int64_t& c; int n; ~FineClock() { c += n; } } fineTick { fineClock, n };   // (STUDY)
    takePerformanceSkips();   // (CP12 review A: before the latencies are added up)
    mixSamples += n;
    gateAllowed = m.gateOn;   // (Test Build 6, D7)
    smoothAllowed = m.fxSmooth;   // (WP7 / D3)
    morphShapeAllowed = m.morphShapeOn;   // (Mac feedback MF-001)
    n = std::min (n, kMaxBlock);
    for (auto& v : blkTrack) v = 0.0f;
    for (auto& v : blkGroup) v = 0.0f;
    for (auto& v : blkReturn) v = 0.0f;
    for (auto& v : blkTrackPre) v = 0.0f;
    for (auto& v : blkGroupIn) v = 0.0f;
    for (auto& v : blkGroupPre) v = 0.0f;
    for (auto& v : blkRetIn) v = 0.0f;
    for (auto& v : blkRetPre) v = 0.0f;
    std::fill (outL, outL + n, 0.0f);
    std::fill (outR, outR + n, 0.0f);
    for (int r = 0; r < kReturns; ++r) { std::fill (sendL[r].begin(), sendL[r].begin() + n, 0.0f); std::fill (sendR[r].begin(), sendR[r].begin() + n, 0.0f); }

    // delay compensation: how late each track comes out of its inserts
    // (PR-AUD-008) an effect later than one slot's delay line can hold (kMaxSlotDelay), or a track later than its alignment
    // can delay (kMaxTrackDelay), is still clamped - the audio path is unchanged - but it is counted, so the clamp is reported
    // (Diagnostics) instead of misaligning silently
    int overLimit = 0, overWorst = 0;
    auto note = [&] (int slot)
    {
        const int r = slotLatencyReported (slot);
        if (r > kMaxSlotDelay) { ++overLimit; overWorst = std::max (overWorst, r); }
    };
    int lat[kMixTracks] {}, maxLat = 0;
    for (int t = 0; t < numTracks && t < kMixTracks; ++t)
    {
        lat[t] = inputLat[t];
        for (int k = 0; k < kChannelInserts; ++k)
            if (slotCounts (m.ch[t].inserts[k], trackSlot (t, k))) { lat[t] += slotLatency (trackSlot (t, k)); note (trackSlot (t, k)); }
        if (lat[t] + extraDelay > kMaxTrackDelay) { ++overLimit; overWorst = std::max (overWorst, lat[t] + extraDelay); }
        maxLat = std::max (maxLat, lat[t]);
        uiTrackLat[t].store (lat[t], std::memory_order_relaxed);
    }
    // (mixer stages 6 / 11) a routed song: groups have inserts, so paths reach their summing points at different times. Every track is
    // already lined up with the slowest (above, as always); from there each group's output is ready at its slowest input plus its own
    // inserts, everything reaching the master directly waits for the slowest of those (routeM), and everything reaching the returns for the
    // slowest group (routeS) - so tracks, groups and returns arrive together at every merge. A song with no routing never takes this path:
    // routeM = routeS = 0 and the sum below is the one it always had
    if (plantRoute == 3 || plantHardSet)   // (planted control: the hard switch, on every compensation line)
    {
        plantHardSet = plantRoute == 3;
        for (auto* d : { &dryAlign, &returnAlign[0], &returnAlign[1] }) d->plantHardSwitch = plantHardSet;
        for (auto& d : trackAlign) d.plantHardSwitch = plantHardSet;
        for (auto& d : routeTrack) d.plantHardSwitch = plantHardSet;
        for (auto& d : routeGroupOut) d.plantHardSwitch = plantHardSet;
        for (auto& d : routeGroupSend) d.plantHardSwitch = plantHardSet;
        for (auto& d : routeGroupSendB) d.plantHardSwitch = plantHardSet;
        for (auto& d : routeRetIn) d.plantHardSwitch = plantHardSet;
    }
    if (plantDropOldest != plantDropSet)   // (planted control: the capacity rule before CP12 review A)
    {
        plantDropSet = plantDropOldest;
        for (auto* d : { &dryAlign, &returnAlign[0], &returnAlign[1] }) d->plantDropOldest = plantDropSet;
        for (auto& d : trackAlign) d.plantDropOldest = plantDropSet;
        for (auto& d : routeTrack) d.plantDropOldest = plantDropSet;
        for (auto& d : routeGroupOut) d.plantDropOldest = plantDropSet;
        for (auto& d : routeGroupSend) d.plantDropOldest = plantDropSet;
        for (auto& d : routeGroupSendB) d.plantDropOldest = plantDropSet;
        for (auto& d : routeRetIn) d.plantDropOldest = plantDropSet;
    }
    const uint32_t movedSends = groupSendsMoved (m);   // (CP16 review s7: a send automation or modulation can move - an edge even at zero)
    const bool validRoutes = mixroute::valid (m, nullptr, movedSends);
    // (CP15 review s5, proposal B) THE ONE GRAPH: while a return goes into a group (or its line still delivers there, or is handing over
    // after it came back), the groups and the returns run in one topological order, each return with its own input time and its own way
    // out. Without that, everything runs as it always did - a song that never routes a return plays exactly as before
    const bool retRouted = validRoutes && m.returnsRouted();
    bool retLinesBusy = false;
    if (graphLast) for (const auto& d : returnAlign) retLinesBusy = retLinesBusy || d.dest() != 0 || d.inTransition();
    const bool graph = validRoutes && (retRouted || retLinesBusy);
    const bool routed = (m.routed() || graph) && validRoutes;
    // (CP11 review A) the routed path runs while anything is routed, and after routing is switched off until every one of its lines has
    // come down to no delay (its transitions done): audio on its way is never dropped. At no delay the routed path and the direct one
    // are the same sum, so the switch back is seamless; a song that never routes never takes it (the sum it always had)
    bool linesBusy = false;
    if (! routed && routePathLast)
    {
        for (const auto& d : routeTrack) linesBusy = linesBusy || d.delay() != 0 || d.dest() != 0 || d.inTransition();
        for (const auto& d : routeGroupOut) linesBusy = linesBusy || d.delay() != 0 || d.inTransition();
        for (const auto& d : routeGroupSend) linesBusy = linesBusy || d.delay() != 0 || d.inTransition();
        for (const auto& d : routeRetIn) linesBusy = linesBusy || d.delay() != 0 || d.inTransition();
    }
    const bool routePath = validRoutes && (routed || linesBusy);
    // (a group with an effect keeps playing while nothing reaches it - its tail dies away as a bus's does, and it never resumes with
    // sound it held from before; a song with no group effects and no routing never processes a group: the sum it always had)
    bool anyGroupFx = false;
    for (const auto& gs : m.group) anyGroupFx = anyGroupFx || gs.anyInsert();
    const bool groupsLive = (routePath || anyGroupFx) && validRoutes;
    // (CP11 review A) the routed path starting (again): its track and send lines start afresh - nothing they held from before plays - from
    // where the direct path was (no delay, to the master), so the change to the routing's own delays below pauses / hands over like any
    // other. The groups' lines start afresh only if the groups weren't running
    if (routePath && ! routePathLast && plantRoute != 2)
    {
        for (auto& d : routeTrack) { d.forget(); if (! freshStart) d.set (0, 0, -1); }
        for (auto& d : routeRetIn) { d.forget(); if (! freshStart) d.set (0, 0, -1); }
        if (! groupsLiveLast) { for (auto& d : routeGroupOut) d.forget(); for (auto& d : routeGroupSend) d.forget(); }
    }
    if (groupsLive && ! groupsLiveLast) for (auto& e : groupEq) e.reset();   // (the groups starting (again): their EQ from nothing)
    groupsLiveLast = groupsLive;
    routePathLast = routePath;
    int gLat[kGroups] {}, gIn[kGroups] {}, gOut[kGroups] {}, routeM = 0, routeS = 0;
    bool gFed[kGroups] {};
    int gOrd[kGroups] {}, gCount = 0;
    int nOrd[mixroute::kNodes] {}, nCount = 0;                                      // (the graph's order)
    int retIn[kReturns] {}, retOut[kReturns] {}, retLatG[kReturns] {}, routeRet = 0;
    bool sendOn[kGroups][kReturns] {};
    if (groupsLive)
    {
        gCount = mixroute::order (m, gOrd);   // (every group after the groups feeding it)
        for (int g = 0; g < kGroups; ++g)
        {
            gFed[g] = mixroute::fed (m, g);
            for (int k = 0; k < kChannelInserts; ++k)
                if (slotCounts (m.group[g].inserts[k], groupSlot (g, k))) { gLat[g] += slotLatency (groupSlot (g, k)); note (groupSlot (g, k)); }
        }
        if (! graph)
            for (int oi = 0; oi < gCount; ++oi)
            {
                const int g = gOrd[oi];
                gOut[g] = gIn[g] + gLat[g];
                if (gOut[g] > kMaxRouteDelay) { ++overLimit; overWorst = std::max (overWorst, gOut[g]); gOut[g] = kMaxRouteDelay; }
                if (! gFed[g]) continue;   // (a group nothing reaches is silent: it delays nothing)
                const int d = m.group[g].dest;
                if (d == 0) routeM = std::max (routeM, gOut[g]); else gIn[d - 1] = std::max (gIn[d - 1], gOut[g]);
                routeS = std::max (routeS, gOut[g]);
            }
        else
        {
            // (CP15 review s5) longest path at every merge: each node's input waits for the latest thing arriving at it - a group for its
            // tracks, the groups going into it and the returns going into it; a return for the tracks' sends (time 0) and the groups whose
            // sends to it are edges; the master for the groups and returns going there
            for (int r = 0; r < kReturns; ++r)
                for (int k = 0; k < kChannelInserts; ++k) if (slotCounts (m.ret[r].inserts[k], returnSlot (r, k))) retLatG[r] += slotLatency (returnSlot (r, k));
            // a send that would close a circle with a line still delivering where it went before waits at zero (held) until that finishes
            uint32_t live[mixroute::kNodes] {};
            for (int a = 0; a < mixroute::kNodes; ++a)
            {
                const unsigned d = (a < kGroups ? routeGroupOut[a] : returnAlign[a - kGroups]).activeDests (n);
                for (int x = 1; x <= kGroups; ++x) if (((d >> x) & 1u) && x - 1 != a) live[a] |= 1u << (x - 1);
                const int sd = a < kGroups ? m.group[a].dest : m.ret[a - kGroups].dest;
                if (sd >= 1 && sd <= kGroups) live[a] |= 1u << (sd - 1);
            }
            for (int g = 0; g < kGroups; ++g) for (int r = 0; r < kReturns; ++r) if (mixroute::sendEdge (m, g, r, movedSends)) live[g] |= 1u << mixroute::retNode (r);
            int held = 0;
            for (int g = 0; g < kGroups; ++g)
                for (int r = 0; r < kReturns; ++r)
                {
                    if (! mixroute::sendEdge (m, g, r, movedSends)) continue;
                    uint32_t without[mixroute::kNodes]; std::copy (std::begin (live), std::end (live), std::begin (without));
                    without[g] &= ~(1u << mixroute::retNode (r));
                    sendOn[g][r] = plantNoSendHold || ! mixroute::reaches (without, mixroute::retNode (r), g);
                    if (! sendOn[g][r]) { ++held; live[g] &= ~(1u << mixroute::retNode (r)); }
                }
            sendsHeldTotal += held;
            uiSendsHeld.store (sendsHeldTotal, std::memory_order_relaxed);
            nCount = mixroute::orderAll (m, nOrd, movedSends);
            for (int oi = 0; oi < nCount; ++oi)
            {
                const int a = nOrd[oi];
                if (a < kGroups)
                {
                    const int g = a;
                    gOut[g] = gIn[g] + gLat[g];
                    if (gOut[g] > kMaxRouteDelay) { ++overLimit; overWorst = std::max (overWorst, gOut[g]); gOut[g] = kMaxRouteDelay; }
                    if (! gFed[g]) continue;
                    const int d = m.group[g].dest;
                    if (d == 0) routeM = std::max (routeM, gOut[g]); else gIn[d - 1] = std::max (gIn[d - 1], gOut[g]);
                    for (int r = 0; r < kReturns; ++r) if (sendOn[g][r]) retIn[r] = std::max (retIn[r], gOut[g]);
                }
                else
                {
                    const int r = a - kGroups;
                    retOut[r] = retIn[r] + retLatG[r];
                    if (retOut[r] > kMaxRouteDelay) { ++overLimit; overWorst = std::max (overWorst, retOut[r]); retOut[r] = kMaxRouteDelay; }
                    const int d = m.ret[r].dest;
                    if (d == 0) routeRet = std::max (routeRet, retOut[r]); else gIn[d - 1] = std::max (gIn[d - 1], retOut[r]);
                }
            }
            routeS = std::max (retIn[0], retIn[1]);
        }
        if (plantRoute == 1)   // (planted control: nothing lined up)
        {
            routeM = routeS = routeRet = 0;
            for (int g = 0; g < kGroups; ++g) gIn[g] = gOut[g] = 0;
            for (int r = 0; r < kReturns; ++r) retIn[r] = retOut[r] = 0;
        }
    }
    const int graphFinal = std::max (routeM, routeRet);   // (the graph: where the dry mix and the returns meet at the master)
    // (CP11 review A) the routing changed this block: every route line hands over where the audio already on its way has passed it (the
    // tracks' alignment, then each group's own arrival), so what was played before the change finishes the way it was going and what is
    // played from now takes the new way, crossfaded. A change of latency alone pauses / skips instead (XLine)
    bool routingChanged = false;
    for (int t = 0; t < kMixTracks; ++t) routingChanged = routingChanged || m.trackDest[t] != lastTrackDest[t];
    for (int g = 0; g < kGroups; ++g) routingChanged = routingChanged || m.group[g].dest != lastGroupDest[g];
    for (int r = 0; r < kReturns; ++r) routingChanged = routingChanged || m.ret[r].dest != lastRetDest[r];   // (CP15 review s5)
    if (freshStart) routingChanged = false;   // (playing from nothing: the routing as it is)
    freshStart = false;
    const int alignNow = std::min (maxLat + extraDelay, kMaxTrackDelay);
    const int hoTrack = routingChanged && plantRoute != 3 ? lastAlign : -1;
    int pOrd[kGroups] {};   // (the order the groups run in: the routing's, unless a handover needs another)
    for (int i = 0; i < gCount; ++i) pOrd[i] = gOrd[i];
    int pOrdN[mixroute::kNodes] {};   // (the graph: groups and returns)
    for (int i = 0; i < nCount; ++i) pOrdN[i] = nOrd[i];
    if (groupsLive && routePath)
    {
        for (int g = 0; g < kGroups; ++g)
        {
            const auto& gs = m.group[g];
            const int destIn = gs.dest == 0 ? routeM : gIn[std::clamp (gs.dest, 1, kGroups) - 1];
            const int ho = routingChanged && plantRoute != 3 ? lastAlign + lastGOut[g] : -1;
            routeGroupOut[g].set (destIn - gOut[g], std::clamp (gs.dest, 0, kGroups), ho);
            routeGroupSend[g].set ((graph ? retIn[0] : routeS) - gOut[g], 0, ho);
            routeGroupSendB[g].set ((graph ? retIn[1] : routeS) - gOut[g], 0, ho);   // (the routing as it always was: return A's delay, kept warm)
        }
        if (! graph) orderForHandovers (n, pOrd, gCount);
        else
        {
            // (CP15 review s5) each return's way out: to the master (where the dry mix meets the returns) or into a group (its slowest input)
            for (int r = 0; r < kReturns; ++r)
            {
                const int d = std::clamp (m.ret[r].dest, 0, kGroups);
                const int to = d == 0 ? graphFinal : gIn[d - 1];
                const int ho = routingChanged && plantRoute != 3 ? lastAlign + lastRetOut[r] : -1;
                returnAlign[r].set (to - retOut[r], d, ho);
            }
            orderNodesForHandovers (n, pOrdN, nCount, sendOn);
        }
    }
    for (int t = 0; t < kMixTracks; ++t) lastTrackDest[t] = m.trackDest[t];
    for (int g = 0; g < kGroups; ++g) { lastGroupDest[g] = m.group[g].dest; lastGOut[g] = gOut[g]; }
    for (int r = 0; r < kReturns; ++r)
    {
        lastRetDest[r] = m.ret[r].dest;
        uiRetOut[r].store (retOut[r], std::memory_order_relaxed); uiRetLat[r].store (retLatG[r], std::memory_order_relaxed);
    }
    graphLast = graph;
    lastAlign = alignNow;
    for (int g = 0; g < kGroups; ++g) { uiGroupLat[g].store (gLat[g], std::memory_order_relaxed); uiGroupOut[g].store (gOut[g], std::memory_order_relaxed); }
    uiRouteMaster.store (routeM, std::memory_order_relaxed);
    uiRouteSends.store (routeS, std::memory_order_relaxed);

    int retLat[kReturns] {}, retMax = 0, finalAt = 0;
    {
        int after = 0;   // the slowest return, plus the master's inserts
        for (int r = 0; r < kReturns; ++r)
        {
            int rl = 0;
            for (int k = 0; k < kChannelInserts; ++k) if (slotCounts (m.ret[r].inserts[k], returnSlot (r, k))) { rl += slotLatency (returnSlot (r, k)); note (returnSlot (r, k)); }
            retLat[r] = rl; retLatNow[r] = rl;
            after = std::max (after, rl);
        }
        retMax = after;
        finalAt = graph ? graphFinal : std::max (routeM, routeS + retMax);   // (no routing: retMax, as always; the graph: its own merge)
        for (int r = 0; r < kReturns; ++r) lastRetOut[r] = graph ? retOut[r] : routeS + retLat[r];   // (where its line's input is: for a handover)
        after = finalAt;
        if (finalAt > kMaxTrackDelay) { ++overLimit; overWorst = std::max (overWorst, finalAt); }   // (the dry mix and the returns can't wait longer than that)
        int ml = 0;
        for (int k = 0; k < kChannelInserts; ++k) if (slotCounts (m.master.inserts[k], masterSlot (k))) { ml += slotLatency (masterSlot (k)); note (masterSlot (k)); }
        after += ml;
        uiReturnLat.store (retMax, std::memory_order_relaxed);
        uiMasterLat.store (ml, std::memory_order_relaxed);
        uiStemTrack.store (after, std::memory_order_relaxed);   // (no routing: the slowest return + the master's, as always)
        // (Production Workflow PW08, CP12 review priority 2) a group's stem - its output after its fader - lined up with the master: what
        // comes after it (its way to the master, the slowest return, the master's inserts); 0 for a group not running
        for (int g = 0; g < kGroups; ++g) uiGroupStem[g].store (groupsLive ? std::max (0, finalAt - gOut[g]) + ml : 0, std::memory_order_relaxed);
        uiTotalLat.store (std::min (maxLat + extraDelay, kMaxTrackDelay) + after, std::memory_order_relaxed);
    }
    uiOverLimit.store (overLimit + instOverLimit.load (std::memory_order_relaxed), std::memory_order_relaxed);
    uiOverLimitWorst.store (std::max (overWorst, instOverWorst.load (std::memory_order_relaxed)), std::memory_order_relaxed);

    // MODULATION: it hears every track first (for the followers), then works out this block
    const bool modsOn = m.mods.any() || m.anyInstMacro();
    bool banksOn = false;   // (MOD-V4) any bank with a route
    for (const auto* b : bankOf) if (b != nullptr && b->any()) { banksOn = true; break; }
    if (modsOn || anyModLeft || banksOn || anyBankLeft)
    {
        const bool fine = fineStep > 0; finePieces = 0; mods.onTimeline = fine; if (bankMods) bankMods->onTimeline = fine; if (fine) { fineRows = fineEqRows = 0; for (auto& f : fineEqRow) f = -1; for (auto& f : fineRow) f = -1; for (auto& f : fineStrip) f = false; }
        const double ppqWas = songPpq; const int nWhole = n;
        auto runOnce = [&] (int at, int n) {
        if (modsOn) for (int t = 0; t < numTracks && t < kMixTracks; ++t) mods.listen (t, tL[t] + at, tR[t] + at, n);
        mods.fxIdsFrom = &m;   // (mixer stage 1: routes stay with their effect)
        mods.fxIdAt = [] (const void* mx, int slot) { return static_cast<const MixerSettings*> (mx)->slot (slot).fxId; };
        mods.run (m.mods, n, bpm, m.instMacro);   // (with none left on: everything goes back to where it's set)
        if ((banksOn || anyBankLeft) && bankMods)
        {
            // (MOD-V4 A) the banks, through the same code: each instrument's sources triggered by its notes (AUTO), each bank's links inside it;
            // what they add joins the pool's - offsets add, multipliers multiply, as two routes of the pool would
            static const Modulator off {};
            for (int b = 0; b < kAllBanks; ++b)
            {
                const auto* bk = bankOf[b];
                const bool live = bk != nullptr && bk->any();
                for (int k = 0; k < kBankSources; ++k) bankView[modBankSlot (b, k)] = live ? &bk->src[k] : &off;
            }
            bankMods->fxIdsFrom = &m;
            bankMods->fxIdAt = mods.fxIdAt;
            bankMods->runView (bankView, bankInstrOf, bankLinkBase, n, bpm, nullptr);
            const auto& bm = *bankMods;
            for (int t = 0; t < kTotalSlots; ++t)
                if (bm.slotModded[t]) { mods.slotModded[t] = true; for (int p = 0; p < kFxParams; ++p) mods.slotOffset[t][p] += bm.slotOffset[t][p]; }
            for (int t = 0; t < kMixTracks; ++t) for (int p = 0; p < kModStripParams; ++p) mods.stripMul[t][p] *= bm.stripMul[t][p];
            for (int t = 0; t < kMixTracks; ++t) { mods.stripPan[t] += bm.stripPan[t]; mods.stripPanModded[t] = mods.stripPanModded[t] || bm.stripPanModded[t]; }
            for (int g = 0; g < kGroups; ++g) { for (int p = 0; p < 3; ++p) mods.groupMul[g][p] *= bm.groupMul[g][p]; mods.groupBal[g] += bm.groupBal[g]; }
            mods.groupSendRouted |= bm.groupSendRouted;
            for (int i = 0; i < kMixInstruments; ++i)
            {
                mods.instMul[i][0] *= bm.instMul[i][0]; mods.instMul[i][1] *= bm.instMul[i][1]; mods.instPan[i] += bm.instPan[i];
                mods.instModded[i] = mods.instModded[i] || bm.instModded[i];
                for (uint32_t w = bm.instShapeOn[i]; w != 0; w &= w - 1)   // (PW.6 corrections, R01)
                {
                    const int k = std::countr_zero (w);
                    mods.instShape[i][k] = bm.instShape[i][k] + ((mods.instShapeOn[i] >> k & 1u) != 0 ? mods.instShape[i][k] : 0.0f);
                }
                mods.instShapeOn[i] |= bm.instShapeOn[i];
            }
            for (int r = 0; r < kReturns; ++r) { mods.retMul[r] *= bm.retMul[r]; mods.retBal[r] += bm.retBal[r]; }
            mods.masterMul *= bm.masterMul;
            for (int c = 0; c < kModEqOwners; ++c)
            {
                if (! bm.eqModded[c]) continue;
                if (! mods.eqModded[c]) { std::fill (mods.eqOff[c], mods.eqOff[c] + kModEqParams, 0.0f); mods.eqModded[c] = true; }
                for (int p = 0; p < kModEqParams; ++p) mods.eqOff[c][p] += bm.eqOff[c][p];
            }
            // a plug-in parameter: the banks' routes on it add up (from the first one's base), and add to the pool's - its last set on it, the
            // one heard (the pool on its own: as before, its last route wins)
            const size_t poolSets = mods.pluginSets.size();
            for (size_t k = 0; k < bm.pluginSets.size(); ++k)
            {
                const auto& ps = bm.pluginSets[k];
                bool seen = false;   // (an earlier bank route on it: already added in)
                for (size_t j = 0; j < k && ! seen; ++j) seen = bm.pluginSets[j].slot == ps.slot && bm.pluginSets[j].param == ps.param;
                if (seen) continue;
                float off = ps.off;
                for (size_t j = k + 1; j < bm.pluginSets.size(); ++j) if (bm.pluginSets[j].slot == ps.slot && bm.pluginSets[j].param == ps.param) off += bm.pluginSets[j].off;
                int last = -1;
                for (size_t j = 0; j < poolSets; ++j) if (mods.pluginSets[j].slot == ps.slot && mods.pluginSets[j].param == ps.param) last = (int) j;
                if (last >= 0) { auto& q = mods.pluginSets[(size_t) last]; q.off += off; q.value = std::clamp (q.base + q.off, 0.0f, 1.0f); continue; }
                if (mods.pluginSets.size() < mods.pluginSets.capacity()) mods.pluginSets.push_back ({ ps.slot, ps.param, std::clamp (ps.base + off, 0.0f, 1.0f), ps.base, off });
            }
            for (const auto& is : bm.instSets) if (mods.instSets.size() < mods.instSets.capacity()) mods.instSets.push_back ({ is.ins, is.param, is.v, is.base });
            anyBankLeft = banksOn;
        }
        };
        if (! fine) runOnce (0, n);
        else
        {
            for (int at = 0; at < nWhole;)
            {
                const int len = std::min (nWhole - at, fineStep - (int) (mods.clock() % fineStep));
                const double here = ppqWas + (songPlaying ? at * bpm / 60.0 / sr : 0.0); mods.setTransport (here, songPlaying); if (bankMods) bankMods->setTransport (here, songPlaying);
                runOnce (at, len);
                // (a slot first moved in a later piece: not moved in the ones before)
                for (int t = 0; t < kTotalSlots; ++t) if (mods.slotModded[t] && fineRow[t] < 0 && fineRows < kFineSlots) { fineRow[t] = fineRows++; for (int j = 0; j < finePieces; ++j) std::fill_n (fineOff.data() + ((size_t) j * kFineSlots + (size_t) fineRow[t]) * kFxParams, kFxParams, 0.0f); }
                for (int t = 0; t < kTotalSlots; ++t) if (fineRow[t] >= 0) { float* to = fineOff.data() + ((size_t) finePieces * kFineSlots + (size_t) fineRow[t]) * kFxParams; if (mods.slotModded[t]) std::copy (mods.slotOffset[t], mods.slotOffset[t] + kFxParams, to); else std::fill_n (to, kFxParams, 0.0f); }
                auto eqAt = [&] (int piece, int c) { return fineEq.data() + ((size_t) piece * kFineEqs + (size_t) fineEqRow[c]) * kModEqParams; };
                for (int c = 0; c < kEqChannels; ++c)
                {
                    if (mods.eqModded[c] && fineEqRow[c] < 0 && fineEqRows < kFineEqs) { fineEqRow[c] = fineEqRows++; for (int j = 0; j < finePieces; ++j) std::fill_n (eqAt (j, c), kModEqParams, 0.0f); }
                    if (fineEqRow[c] >= 0) { if (mods.eqModded[c]) std::copy (mods.eqOff[c], mods.eqOff[c] + kModEqParams, eqAt (finePieces, c)); else std::fill_n (eqAt (finePieces, c), kModEqParams, 0.0f); }
                }
                std::memcpy (fineMul[finePieces], mods.stripMul, sizeof mods.stripMul);
                for (int g = 0; g < kGroups; ++g) { for (int k = 0; k < 3; ++k) fineGroup[finePieces][g][k] = mods.groupMul[g][k]; fineGroup[finePieces][g][3] = mods.groupBal[g]; }
                for (int q = 0; q < kReturns; ++q) { fineRet[finePieces][q][0] = mods.retMul[q]; fineRet[finePieces][q][1] = std::clamp (mods.retBal[q], -1.0f, 1.0f); }
                fineMaster[finePieces] = mods.masterMul; at += len; fineEnd[finePieces++] = at;
            }
            for (int t = 0; t < kMixTracks; ++t) for (int k = 0; k < kModStripParams; ++k) { for (int j = 0; j < finePieces; ++j) fineStrip[t] |= fineMul[j][t][k] != 1.0f; fineStrip[t] |= stripMulNow[t][k] != 1.0f; }
        }
        for (const auto& ps : mods.pluginSets)
            if (ps.slot >= 0 && ps.slot < kTotalSlots && fxType[ps.slot] == FxType::Plugin && fx[ps.slot])
                fx[ps.slot]->setParameter (ps.param, ps.value);
        settlePluginParams();   // (PW.6, MOD-01)
        anyModLeft = modsOn;
    }

    // SIDECHAIN DUCK: the triggers' level as they come in (before anything) sets how far the ducked tracks dip.
    // It reaches full depth with the triggers at -12 dB, attacks in a millisecond and lets go over RELEASE.
    const auto& dk = m.duck;
    const bool duckOn = dk.on();
    if (duckOn)
    {
        const float att = 1.0f - std::exp (-1.0f / (0.001f * (float) sr));
        const float rel = 1.0f - std::exp (-1.0f / (std::clamp (dk.releaseMs, 5.0f, 5000.0f) * 0.001f * (float) sr));
        const float depth = std::clamp (dk.depth, 0.0f, 1.0f);
        float env = duckEnv, lowest = 1.0f;
        for (int i = 0; i < n; ++i)
        {
            float pk = 0.0f;
            for (int t = 0; t < numTracks && t < kMixTracks; ++t)
                if ((dk.from >> t) & 1u) pk = std::max (pk, std::max (std::abs (tL[t][i]), std::abs (tR[t][i])));
            env += (pk - env) * (pk > env ? att : rel);
            const float gg = 1.0f - depth * std::min (1.0f, env * 4.0f);
            duckGain[(size_t) i] = gg;
            lowest = std::min (lowest, gg);
        }
        duckEnv = env < 1.0e-6f ? 0.0f : env;
        if (lowest < duckLowest.load (std::memory_order_relaxed)) duckLowest.store (lowest, std::memory_order_relaxed);
    }
    else duckEnv = 0.0f;
    // (CP17 review s5) LINED UP: the ducked tracks are processed alignNow samples behind their inputs (their inserts and lining up), so
    // their dip is the envelope from that long ago - the trigger as heard. The gains go into the ring every block (1 when off), and are
    // read back that far; a change of alignNow crossfades between the old and the new read over the block. Off: exactly as before
    const bool duckLinedUp = duckOn && dk.aligned;
    {
        const int mask = (int) duckRing.size() - 1;
        for (int i = 0; i < n; ++i) duckRing[(size_t) ((duckRingPos + i) & mask)] = duckOn ? duckGain[(size_t) i] : 1.0f;
        if (duckLinedUp)
        {
            const int A = alignNow;
            auto at = [&] (int delay, int i) { return duckRing[(size_t) ((duckRingPos + i - delay) & mask)]; };
            if (duckReadDelay < 0 || duckReadDelay == A || plantDuckNoCrossfade) for (int i = 0; i < n; ++i) duckAligned[(size_t) i] = at (A, i);
            else
                for (int i = 0; i < n; ++i)
                {
                    const float w = (float) (i + 1) / (float) n;
                    duckAligned[(size_t) i] = (1.0f - w) * at (duckReadDelay, i) + w * at (A, i);
                }
            duckReadDelay = A;
        }
        else duckReadDelay = -1;
        // (CP18 review s3) each ducked group's gains, always lined up: read at its own output time - the tracks' alignment plus the way to
        // its inserts' output (gOut: through nested groups and returns routed into it) - and crossfaded over the block when that changes
        for (int g = 0; g < kGroups; ++g)
        {
            float* out = duckGroupGain.data() + (size_t) g * kMaxBlock;
            if (! duckOn || ! ((dk.groupsNow() >> g) & 1u)) { duckGroupRead[g] = -1; continue; }
            int A = std::min (alignNow + (plantDuckGroupAtTracks ? 0 : gOut[g]), kDuckRing - kMaxBlock);   // (never more than the ring holds - static_assert above)
            if (plantDuckReadCap > 0) A = std::min (A, plantDuckReadCap);
            auto at = [&] (int delay, int i) { return duckRing[(size_t) ((duckRingPos + i - delay) & mask)]; };
            const int was = duckGroupRead[g];
            if (was < 0 || was == A || plantDuckNoCrossfade) for (int i = 0; i < n; ++i) out[i] = at (A, i);
            else for (int i = 0; i < n; ++i) { const float w = (float) (i + 1) / (float) n; out[i] = (1.0f - w) * at (was, i) + w * at (A, i); }
            duckGroupRead[g] = A;
        }
        duckRingPos = (duckRingPos + n) & mask;
    }
    // (CP18 review s2, DuckRules.h) the placement: which ways out of which ducked track or group dip, so every path dips exactly once. The
    // edits refuse anything else; should the engine meet one anyway (it never should), the groups' ducks are left out - never a double
    duckrules::Plan dplan;
    if (duckOn)
    {
        // the routes it has now: the sends that are up, automated now or modulated (on or off), DUB THROW where it throws - a subset of
        // what every edit was checked against, so a checked configuration plays exactly once however the levels move
        uint32_t movedT = duckrules::modMovedTrackSends (m), throwing = 0;
        for (int t = 0; t < kMixTracks; ++t)
        {
            for (int r = 0; r < kReturns; ++r) if (stripAuto[t][1 + r] >= 0.0f) movedT |= 1u << (t * kReturns + r);
            if (throwTo[t] > 0.0f || throwNow[t] > 0.0f) throwing |= 1u << t;
            if (verbTo[t] > 0.0f || verbNow[t] > 0.0f) movedT |= 1u << (t * kReturns);   // (REVERB THROW: its send A is up)
        }
        const uint32_t movedG = movedSends;
        duckrules::Net dnet = duckrules::build (m, dk.groupsNow(), movedT, movedG, false, throwing);
        duckrules::analyse (dnet, dplan);
        if (! dplan.ok() && ! plantDuckInnermost)
        {
            uiDuckConflicts.fetch_add (1, std::memory_order_relaxed);
            dnet = duckrules::build (m, 0, movedT, movedG, false, throwing);
            duckrules::analyse (dnet, dplan);
        }
        if (plantDuckInnermost)   // (planted: every ducked node's every way out dips - the innermost placement, which doubles)
            for (int a = 0; a < duckrules::kNodes; ++a) dplan.duck[a] = ((dnet.dest >> a) & 1u) ? (uint8_t) 7 : (uint8_t) 0;
    }
    const bool duckSnap = duckFresh || ! duckOn || plantDuckNoGlide;
    duckFresh = ! duckOn;   // (switching on: as it is, as every build did - the envelope starts from nothing, so no step)
    for (int a = 0; a < duckrules::kNodes; ++a) duckPlanNow[a] = dplan.duck[a];
    // a node's gains for this block: its own (one array for every way out - the dip before its fader, as tracks always had) when its ways
    // out agree, else one per way out; nothing when it doesn't dip. D: the dip at its duck point's time
    auto duckGains = [&] (int node, const float* D, const float*& nodeG, const float* (&edgeG)[duckrules::kOuts])
    {
        nodeG = nullptr; for (auto& e : edgeG) e = nullptr;
        float* w = duckW[node];
        float tgt[duckrules::kOuts];
        for (int o = 0; o < duckrules::kOuts; ++o) tgt[o] = ((dplan.duck[node] >> o) & 1u) ? 1.0f : 0.0f;
        if (duckSnap) for (int o = 0; o < duckrules::kOuts; ++o) w[o] = tgt[o];
        const bool same = w[0] == w[1] && w[0] == w[2] && tgt[0] == tgt[1] && tgt[0] == tgt[2];
        if (same && w[0] == tgt[0])
        {
            if (tgt[0] == 1.0f && D != nullptr) nodeG = D;   // (all of it, steady: the dip itself, exactly as before)
            return;
        }
        auto fill = [&] (float* dst, float w0, float w1)
        {
            for (int i = 0; i < n; ++i)
            {
                const float k = w0 + (w1 - w0) * (float) (i + 1) / (float) n;
                dst[i] = D != nullptr ? 1.0f - k * (1.0f - D[i]) : 1.0f;
            }
        };
        if (same) { fill (duckNodeBuf.data(), w[0], tgt[0]); nodeG = duckNodeBuf.data(); }
        else
            for (int o = 0; o < duckrules::kOuts; ++o)
            {
                if (w[o] == 0.0f && tgt[o] == 0.0f) continue;
                float* dst = duckEdgeBuf.data() + (size_t) o * kMaxBlock;
                if (w[o] == 1.0f && tgt[o] == 1.0f && D != nullptr) std::copy (D, D + n, dst); else fill (dst, w[o], tgt[o]);
                edgeG[o] = dst;
            }
        for (int o = 0; o < duckrules::kOuts; ++o) w[o] = tgt[o];
    };

    // (mixer stage 3) where each track goes: the master as always, or a group (a song with no routing never takes this path)
    if (groupsLive) for (int gi = 0; gi < kGroups; ++gi) { std::fill (groupL[gi].begin(), groupL[gi].begin() + n, 0.0f); std::fill (groupR[gi].begin(), groupR[gi].begin() + n, 0.0f); }
    busL[0] = outL; busR[0] = outR;
    for (int gi = 0; gi < kGroups; ++gi) { busL[1 + gi] = groupL[gi].data(); busR[1 + gi] = groupR[gi].data(); }
    // (CP11 review A) what a handover delivered after its group had already run last block arrives now (see orderForHandovers)
    if (groupsLive)
        for (int gi = 0; gi < kGroups; ++gi)
            if (carried[gi])
            {
                for (int i = 0; i < n; ++i) { groupL[gi][(size_t) i] += carryL[gi][i]; groupR[gi][(size_t) i] += carryR[gi][i]; }
                std::fill (carryL[gi], carryL[gi] + kMaxBlock, 0.0f); std::fill (carryR[gi], carryR[gi] + kMaxBlock, 0.0f);
                carried[gi] = false;
            }
    for (int t = 0; t < numTracks && t < kMixTracks; ++t)
    {
        const auto& c = m.ch[t];
        float* L = tL[t];
        float* R = tR[t];
        float* toL = outL;
        float* toR = outR;
        if (routePath && m.trackDest[t] != 0) { toL = groupL[m.trackDest[t] - 1].data(); toR = groupR[m.trackDest[t] - 1].data(); }
        runEq (eq[t], t, c.eq, L, R, n);
        if (tapsLive && chTap.source.load (std::memory_order_relaxed) == t) chTap.push (L, R, n);
        runInserts (c.inserts, SlotOwner::Track, t, L, R, n, bpm);
        trackAlign[t].process (L, R, n, maxLat - lat[t] + extraDelay);
        const float* dNode = nullptr;
        const float* dEdge[duckrules::kOuts] {};
        duckGains (t, duckOn ? (duckLinedUp ? duckAligned.data() : duckGain.data()) : nullptr, dNode, dEdge);
        if (dNode != nullptr) for (int i = 0; i < n; ++i) { L[i] *= dNode[(size_t) i]; R[i] *= dNode[(size_t) i]; }
        if (meterPoints) blkTrackPre[t] = peakOf (L, R, n);   // (item 39: before its fader - lined up, as its output)
        const float* sa = stripAuto[t];
        // (PW.4 owner testing: volume zipper noise) the fader set by hand glides to its value; automation's is held as it comes
        auto& fg = trkGl[t];
        if (sa[0] >= 0) fg.hold (dbToGain (faderPosToDb (sa[0]))); else fg.set (dbToGain (c.volumeDb), glideLen);
        const float* gv = nullptr;
        if (fg.moving()) { fg.fill (glG, n); gv = glG; }
        const float g = fg.value();
        // modulated VOLUME / SENDS glide across the block from where the last one ended
        const float* mulNew = mods.stripMul[t];
        float* mulOld = stripMulNow[t];
        const bool ramp = (fineStep > 0 && finePieces > 0 && fineStrip[t]) || mulNew[0] != mulOld[0] || mulNew[1] != mulOld[1] || mulNew[2] != mulOld[2] || mulNew[0] != 1.0f || mulNew[1] != 1.0f || mulNew[2] != 1.0f;
        const float inv = 1.0f / (float) std::max (1, n);
        const bool fineT = fineStep > 0 && finePieces > 0 && fineStrip[t];
        if (fineT) for (int k = 0; k < kModStripParams; ++k) { float was = mulOld[k]; int from = 0; for (int j = 0; j < finePieces; ++j) { const float to = fineMul[j][t][k], step = (to - was) / (float) (fineEnd[j] - from); for (int i = from; i < fineEnd[j]; ++i) fineGain[k][i] = was + step * (float) (i - from + 1); was = to; from = fineEnd[j]; } }
        auto volAt = [&] (int i) { return fineT ? fineGain[0][i] : mulOld[0] + (mulNew[0] - mulOld[0]) * (float) (i + 1) * inv; };
        auto sendAt = [&] (int r, int i) { return fineT ? fineGain[1 + r][i] : mulOld[1 + r] + (mulNew[1 + r] - mulOld[1 + r]) * (float) (i + 1) * inv; };
        for (int r = 0; r < kReturns; ++r)
        {
            auto& sgl = trkSendGl[t][r];
            if (sa[1 + r] >= 0) sgl.hold (sa[1 + r]); else sgl.set (c.send[r], glideLen);
            const float* sv = nullptr;
            if (sgl.moving()) { sgl.fill (glS[r], n); sv = glS[r]; }
            const float* gvs = c.sendPre[r] ? nullptr : gv;   // (a post-fader send follows the fader's glide)
            const float s = sgl.value() * (c.sendPre[r] ? 1.0f : g);
            if (s <= 0.0f && sv == nullptr && gvs == nullptr) continue;
            const float* eg = dEdge[1 + r];   // (CP18 review s2: this send's own dip, when its ways out differ)
            if (sv != nullptr || gvs != nullptr)
            {
                // a send or its fader gliding (by hand): per sample, then as below
                const float a = mulOld[1 + r], b = mulNew[1 + r];
                const float va = mulOld[0], vb = mulNew[0];
                for (int i = 0; i < n; ++i)
                {
                    const float si = (sv != nullptr ? sv[i] : sgl.value()) * (c.sendPre[r] ? 1.0f : (gvs != nullptr ? gvs[i] : g));
                    const float f = (i + 1) * inv;
                    const float sg = ramp ? si * sendAt (r, i) * (c.sendPre[r] ? 1.0f : volAt (i)) * (eg != nullptr ? eg[i] : 1.0f)
                                          : (eg != nullptr ? si * eg[i] : si);
                    sendL[r][(size_t) i] += L[i] * sg; sendR[r][(size_t) i] += R[i] * sg;
                }
                continue;
            }
            if (! ramp && eg == nullptr) { for (int i = 0; i < n; ++i) { sendL[r][(size_t) i] += L[i] * s; sendR[r][(size_t) i] += R[i] * s; } continue; }
            if (! ramp) { for (int i = 0; i < n; ++i) { sendL[r][(size_t) i] += L[i] * s * eg[i]; sendR[r][(size_t) i] += R[i] * s * eg[i]; } continue; }
            const float a = mulOld[1 + r], b = mulNew[1 + r];
            const float va = mulOld[0], vb = mulNew[0];
            for (int i = 0; i < n; ++i)
            {
                const float f = (i + 1) * inv;
                const float sg = s * sendAt (r, i) * (c.sendPre[r] ? 1.0f : volAt (i)) * (eg != nullptr ? eg[i] : 1.0f);
                sendL[r][(size_t) i] += L[i] * sg; sendR[r][(size_t) i] += R[i] * sg;
            }
        }
        // DUB THROW: into return B, pre-fader, easing to where it's going (about 4 ms) so it never clicks. REVERB THROW: into return A, the same way
        auto thrown = [&] (float to, float& now, int r, const float* eg)
        {
            if (! (to > 0.0f || now > 0.0f)) return;
            const float k = 1.0f - std::exp (-1.0f / (0.004f * (float) sr));
            float tn = now;
            for (int i = 0; i < n; ++i)
            {
                tn += (to - tn) * k;
                const float v = eg != nullptr ? tn * eg[i] : tn;
                sendL[r][(size_t) i] += L[i] * v; sendR[r][(size_t) i] += R[i] * v;
            }
            now = tn < 0.0001f && to == 0.0f ? 0.0f : tn;
        };
        thrown (throwTo[t], throwNow[t], 1, dEdge[duckrules::SendB]);   // (each by its send's way out)
        thrown (verbTo[t], verbNow[t], 0, dEdge[duckrules::SendA]);
        if (dEdge[duckrules::Main] != nullptr) { const float* eg = dEdge[duckrules::Main]; for (int i = 0; i < n; ++i) { L[i] *= eg[i]; R[i] *= eg[i]; } }   // (its main way out's own dip)
        if (! routePath)
        {
            if (gv != nullptr)
            {
                const float a = mulOld[0], b = mulNew[0];
                for (int i = 0; i < n; ++i)
                {
                    const float gg = ramp ? gv[i] * volAt (i) : gv[i];
                    L[i] *= gg; R[i] *= gg; toL[i] += L[i]; toR[i] += R[i];
                }
            }
            else if (! ramp) for (int i = 0; i < n; ++i) { L[i] *= g; R[i] *= g; toL[i] += L[i]; toR[i] += R[i]; }
            else
            {
                const float a = mulOld[0], b = mulNew[0];
                for (int i = 0; i < n; ++i)
                {
                    const float gg = g * volAt (i);
                    L[i] *= gg; R[i] *= gg; toL[i] += L[i]; toR[i] += R[i];
                }
            }
        }
        else
        {
            // (stages 6 / 11) into its destination, lined up there: the master's merge (routeM) or the group's slowest input
            if (gv != nullptr)
            {
                const float a = mulOld[0], b = mulNew[0];
                for (int i = 0; i < n; ++i) { const float gg = ramp ? gv[i] * volAt (i) : gv[i]; L[i] *= gg; R[i] *= gg; }
            }
            else if (! ramp) for (int i = 0; i < n; ++i) { L[i] *= g; R[i] *= g; }
            else
            {
                const float a = mulOld[0], b = mulNew[0];
                for (int i = 0; i < n; ++i) { const float gg = g * volAt (i); L[i] *= gg; R[i] *= gg; }
            }
            // (CP11 review A) moved to another destination: what its line holds still reaches where it was going; from now, the new one
            routeTrack[t].set (m.trackDest[t] == 0 ? routeM : gIn[std::clamp (m.trackDest[t], 1, kGroups) - 1], std::clamp (m.trackDest[t], 0, kGroups), hoTrack);
            routeTrack[t].route (L, R, n, busL, busR);
        }
        for (int k = 0; k < kModStripParams; ++k) mulOld[k] = mulNew[k];
        blkTrack[t] = peakInto (trackPeak[t], L, R, n);
    }

    // (mixer stages 3-6) the groups, each after every group that feeds it: its inserts, sends (pre / post its fader), fader, balance, mute,
    // then into its destination. The tracks' sends wait for the slowest group first (routeS), each group's sends for the difference, and each
    // group's output for its destination's slowest input - so everything lines up wherever it meets (stages 6 / 11)
    // one group: its EQ, inserts, sends (pre / post its fader - each send on its own line when the returns have their own input times),
    // fader, balance, mute, then into its destination
    auto runGroup = [&] (int gi)
    {
        const auto& gs = m.group[gi];
        float* L = groupL[gi].data();
        float* R = groupR[gi].data();
        if (meterPoints) blkGroupIn[gi] = peakOf (L, R, n);   // (item 39: what arrives, before its EQ and inserts)
        runEq (groupEq[gi], kEqChannelGroup0 + gi, gs.eq, L, R, n);   // (CP15 review s4: before its inserts, as a track's)
        if (tapsLive && chTap.source.load (std::memory_order_relaxed) == kEqChannelGroup0 + gi) chTap.push (L, R, n);   // (its EQ page's spectrum)
        runInserts (gs.inserts, SlotOwner::Group, gi, L, R, n, bpm);
        // (CP18 review s2 / s3) a ducked group dips here, after its inserts and before its fader and sends, lined up at its own output time
        const float* gNode = nullptr;
        const float* gEdge[duckrules::kOuts] {};
        duckGains (duckrules::kGroup0 + gi, duckOn && ((dk.groupsNow() >> gi) & 1u) ? duckGroupGain.data() + (size_t) gi * kMaxBlock : nullptr, gNode, gEdge);
        if (gNode != nullptr) for (int i = 0; i < n; ++i) { L[i] *= gNode[i]; R[i] *= gNode[i]; }
        if (meterPoints) blkGroupPre[gi] = peakOf (L, R, n);   // (item 39: before its fader)
        // (CP16 review s7) its VOLUME / SENDS / BALANCE from automation in place of its settings, and modulation gliding across the block
        // from where the last one ended - with neither, exactly as before
        const float* ga = groupAuto[gi];
        const float* mn = mods.groupMul[gi];
        float* mo = groupMulNow[gi];
        const float balNew = mods.groupBal[gi];
        const bool fineG = fineStep > 0 && finePieces > 0; bool gFine = false;
        if (fineG) for (int k = 0; k < 4; ++k) gFine |= fineLine (k, mo[k], k == 3 ? 0.0f : 1.0f, n, [&] (int j) { return fineGroup[j][gi][k]; });
        const bool gRamp = gFine || mn[0] != mo[0] || mn[1] != mo[1] || mn[2] != mo[2] || balNew != mo[3] || mn[0] != 1.0f || mn[1] != 1.0f || mn[2] != 1.0f || balNew != 0.0f;
        const float gInv = 1.0f / (float) std::max (1, n);
        // (PW.4 owner testing: volume zipper noise) its fader and MUTE set by hand glide; automation's VOLUME is held as it comes
        auto& gvg = grpGl[gi];
        auto& gmg = grpMuteGl[gi];
        if (ga[0] >= 0) gvg.hold (dbToGain (faderPosToDb (ga[0]))); else gvg.set (dbToGain (gs.volumeDb), glideLen);
        gmg.set (gs.mute ? 0.0f : 1.0f, glideLen);
        const float* gvv = nullptr;   // (the fader and MUTE's gain per sample while either moves)
        const float* gmv = nullptr;   // (MUTE alone: a pre-fader send's)
        if (gvg.moving() || gmg.moving())
        {
            if (gmg.moving()) { gmg.fill (glM, n); gmv = glM; }
            if (gvg.moving()) gvg.fill (glG, n); else std::fill (glG, glG + n, gvg.value());
            for (int i = 0; i < n; ++i) glG[i] *= gmv != nullptr ? gmv[i] : gmg.value();
            gvv = glG;
        }
        const float gv = gmg.value() * gvg.value();   // (at rest: MUTE 0 or 1 times the fader - exactly as before)
        std::copy (L, L + n, scrL.begin()); std::copy (R, R + n, scrR.begin());
        std::copy (L, L + n, scr2L.begin()); std::copy (R, R + n, scr2R.begin());
        // ways out that dip differently: each send's copy and the main signal take their own, before their lines (the gains are at this time)
        const bool splitB = graph || gEdge[duckrules::SendA] != gEdge[duckrules::SendB];   // (without the graph both sends share copy A, unless their dips differ)
        if (const float* eg = gEdge[duckrules::SendA]) for (int i = 0; i < n; ++i) { scrL[(size_t) i] *= eg[i]; scrR[(size_t) i] *= eg[i]; }
        if (const float* eg = gEdge[duckrules::SendB]) for (int i = 0; i < n; ++i) { scr2L[(size_t) i] *= eg[i]; scr2R[(size_t) i] *= eg[i]; }
        if (const float* eg = gEdge[duckrules::Main]) for (int i = 0; i < n; ++i) { L[i] *= eg[i]; R[i] *= eg[i]; }
        routeGroupSend[gi].process (scrL.data(), scrR.data(), n, (graph ? retIn[0] : routeS) - gOut[gi]);
        routeGroupSendB[gi].process (scr2L.data(), scr2R.data(), n, (graph ? retIn[1] : routeS) - gOut[gi]);   // (kept warm: return A's delay as always)
        for (int r = 0; r < kReturns; ++r)
        {
            auto& sgl = grpSendGl[gi][r];
            if (ga[1 + r] >= 0) sgl.hold (ga[1 + r]); else sgl.set (gs.send[r], glideLen);
            const float* ssv = nullptr;
            if (sgl.moving()) { sgl.fill (glS[r], n); ssv = glS[r]; }
            const float* lv = gs.sendPre[r] ? gmv : gvv;   // (what it follows: MUTE alone before the fader, the fader and MUTE after it)
            const float sv = sgl.value() * (gs.sendPre[r] ? gmg.value() : gv);
            if (graph && ! sendOn[gi][r]) continue;   // (the graph: a held send waits at zero)
            if (sv <= 0.0f && ssv == nullptr && lv == nullptr) continue;
            const float* sl = splitB && r == 1 ? scr2L.data() : scrL.data();
            const float* sr2 = splitB && r == 1 ? scr2R.data() : scrR.data();
            if (ssv != nullptr || lv != nullptr)
            {
                const float a0 = mo[1 + r], b0 = mn[1 + r], va = mo[0], vb = mn[0];
                for (int i = 0; i < n; ++i)
                {
                    const float si = (ssv != nullptr ? ssv[i] : sgl.value()) * (lv != nullptr ? lv[i] : (gs.sendPre[r] ? gmg.value() : gv));
                    const float f = (i + 1) * gInv;
                    const float sg = gRamp ? si * (gFine ? fineAux[1 + r][i] : a0 + (b0 - a0) * f) * (gs.sendPre[r] ? 1.0f : (gFine ? fineAux[0][i] : va + (vb - va) * f)) : si;
                    sendL[r][(size_t) i] += sl[i] * sg; sendR[r][(size_t) i] += sr2[i] * sg;
                }
                continue;
            }
            if (! gRamp) { for (int i = 0; i < n; ++i) { sendL[r][(size_t) i] += sl[i] * sv; sendR[r][(size_t) i] += sr2[i] * sv; } continue; }
            const float a0 = mo[1 + r], b0 = mn[1 + r], va = mo[0], vb = mn[0];
            for (int i = 0; i < n; ++i)
            {
                const float f = (i + 1) * gInv;
                const float sg = sv * (gFine ? fineAux[1 + r][i] : a0 + (b0 - a0) * f) * (gs.sendPre[r] ? 1.0f : (gFine ? fineAux[0][i] : va + (vb - va) * f));
                sendL[r][(size_t) i] += sl[i] * sg; sendR[r][(size_t) i] += sr2[i] * sg;
            }
        }
        if (! gRamp && ga[3] < 0)
        {
            const float pan = (std::clamp (gs.pan, 0, 255) - 128) / 127.0f;
            if (gvv != nullptr)
            {
                const float pl = std::min (1.0f, 1.0f - pan), pr = std::min (1.0f, 1.0f + pan);
                for (int i = 0; i < n; ++i) { L[i] *= gvv[i] * pl; R[i] *= gvv[i] * pr; }
            }
            else
            {
                const float gl = gv * std::min (1.0f, 1.0f - pan), gr = gv * std::min (1.0f, 1.0f + pan);
                for (int i = 0; i < n; ++i) { L[i] *= gl; R[i] *= gr; }
            }
        }
        else
        {
            // BALANCE 0..1 (0.5 the middle, as the setting's 128 of 255); automated in place of the setting; modulation adds to it
            const float base = ga[3] >= 0 ? ga[3] : (float) std::clamp (gs.pan, 0, 255) / 255.0f;
            for (int i = 0; i < n; ++i)
            {
                const float f = (i + 1) * gInv;
                const float pan = std::clamp (((base + (gFine ? fineAux[3][i] : mo[3] + (balNew - mo[3]) * f)) * 255.0f - 128.0f) / 127.0f, -1.0f, 1.0f);
                const float gg = (gvv != nullptr ? gvv[i] : gv) * (gFine ? fineAux[0][i] : mo[0] + (mn[0] - mo[0]) * f);
                L[i] *= gg * std::min (1.0f, 1.0f - pan); R[i] *= gg * std::min (1.0f, 1.0f + pan);
            }
        }
        for (int k = 0; k < 3; ++k) mo[k] = mn[k];
        mo[3] = balNew;
        blkGroup[gi] = peakInto (groupPeak[gi], L, R, n);
        const int destIn = gs.dest == 0 ? routeM : gIn[gs.dest - 1];
        if (! routePath) routeGroupOut[gi].set (destIn - gOut[gi], std::clamp (gs.dest, 0, kGroups), -1);   // (groups with effects, nothing routed)
        const unsigned ad = routeGroupOut[gi].activeDests (n);
        for (int x = 0; x < kGroups; ++x) if (((ad >> (x + 1)) & 1u) && busL[1 + x] == carryL[x]) carried[x] = true;
        routeGroupOut[gi].route (L, R, n, busL, busR);
        busL[1 + gi] = carryL[gi]; busR[1 + gi] = carryR[gi];   // (it has run: anything for it from here arrives next block)
    };
    // one return: its EQ, inserts, fader, balance, mute, then its way out - lined up in place where it goes to the master steadily (as it
    // always did; the graph: into the returns' own bus, added once the dry mix has lined up), else after its fader along its line, into
    // a group or handing over between there and the master
    float* rbusL[1 + kGroups] {};
    float* rbusR[1 + kGroups] {};
    auto runReturn = [&] (int r, int toMaster)
    {
        const auto& rs = m.ret[r];
        float* L = sendL[r].data();
        float* R = sendR[r].data();
        if (meterPoints) blkRetIn[r] = peakOf (L, R, n);   // (item 39: what is sent to it, before its EQ and inserts)
        runEq (retEq[r], kEqChannelReturn0 + r, rs.eq, L, R, n);   // (item 40: before its inserts)
        if (tapsLive && chTap.source.load (std::memory_order_relaxed) == kEqChannelReturn0 + r) chTap.push (L, R, n);
        runInserts (rs.inserts, SlotOwner::Return, r, L, R, n, bpm);
        // (PW.4 owner testing: volume zipper noise) its fader and MUTE glide (both are set by hand)
        retGl[r].set (dbToGain (rs.volumeDb), glideLen);
        retMuteGl[r].set (rs.mute ? 0.0f : 1.0f, glideLen);
        const float g = retMuteGl[r].value() * retGl[r].value();   // (at rest: exactly as before)
        const float pan = (std::clamp (rs.pan, 0, 255) - 128) / 127.0f;   // balance
        const float gl = g * std::min (1.0f, 1.0f - pan), gr = g * std::min (1.0f, 1.0f + pan);
        const float* rgv = nullptr;
        if (retGl[r].moving() || retMuteGl[r].moving())
        {
            retGl[r].fill (glG, n);
            for (int i = 0; i < n; ++i) glG[i] *= retMuteGl[r].next();
            rgv = glG;
        }
        const float pl = std::min (1.0f, 1.0f - pan), pr = std::min (1.0f, 1.0f + pan);
        // (MOD-V4) VOLUME / BALANCE moved by modulation: ramped across the block from where the last one ended (BALANCE added to its own);
        // unmoved, exactly as before
        const float vm0 = retModNow[r][0], vm1 = mods.retMul[r], bm0 = retModNow[r][1], bm1 = std::clamp (mods.retBal[r], -1.0f, 1.0f);
        retModNow[r][0] = vm1; retModNow[r][1] = bm1;
        bool rFine = false; if (fineStep > 0 && finePieces > 0) { rFine |= fineLine (0, vm0, 1.0f, n, [&] (int j) { return fineRet[j][r][0]; }); rFine |= fineLine (1, bm0, 0.0f, n, [&] (int j) { return fineRet[j][r][1]; }); }
        const bool rMod = rFine || vm0 != 1.0f || vm1 != 1.0f || bm0 != 0.0f || bm1 != 0.0f;
        auto applyFader = [&]
        {
            if (rMod)
            {
                const float inv = 1.0f / (float) std::max (1, n);
                for (int i = 0; i < n; ++i)
                {
                    const float f = (float) (i + 1) * inv;
                    const float gi = (rgv != nullptr ? rgv[i] : g) * (rFine ? fineAux[0][i] : vm0 + (vm1 - vm0) * f);
                    const float p = std::clamp (pan + (rFine ? fineAux[1][i] : bm0 + (bm1 - bm0) * f), -1.0f, 1.0f);
                    L[i] *= gi * std::min (1.0f, 1.0f - p); R[i] *= gi * std::min (1.0f, 1.0f + p);
                }
                return;
            }
            if (rgv != nullptr) for (int i = 0; i < n; ++i) { L[i] *= rgv[i] * pl; R[i] *= rgv[i] * pr; }
            else for (int i = 0; i < n; ++i) { L[i] *= gl; R[i] *= gr; }
        };
        auto& line = returnAlign[r];
        float* mL = graph ? retMasterL.data() : outL;
        float* mR = graph ? retMasterR.data() : outR;
        if (! graph || (rs.dest == 0 && line.dest() == 0 && ! line.inTransition()))
        {
            line.process (L, R, n, toMaster);   // (a faster return waits for the slowest; no routing: retMax - its own)
            if (meterPoints) blkRetPre[r] = peakOf (L, R, n);   // (item 39: before its fader - lined up, as its output)
            uiRetInOff[r].store (toMaster + retLatOf (r) + uiMasterLat.load (std::memory_order_relaxed), std::memory_order_relaxed);
            applyFader();
            for (int i = 0; i < n; ++i) { mL[i] += L[i]; mR[i] += R[i]; }
            blkReturn[r] = peakInto (returnPeak[r], L, R, n);
            uiRetStem[r].store (uiMasterLat.load (std::memory_order_relaxed), std::memory_order_relaxed);   // (lined up already: the master's inserts after it)
            return;
        }
        // (its stem: its output before its line, lined up with the master - where the dry mix and the returns meet, then the master's inserts)
        uiRetStem[r].store (std::max (0, graphFinal - retOut[r]) + uiMasterLat.load (std::memory_order_relaxed), std::memory_order_relaxed);
        uiRetInOff[r].store (std::max (0, graphFinal - retOut[r]) + retLatG[r] + uiMasterLat.load (std::memory_order_relaxed), std::memory_order_relaxed);
        if (meterPoints) blkRetPre[r] = peakOf (L, R, n);   // (item 39: before its fader - measured before its line, as its output)
        applyFader();
        blkReturn[r] = peakInto (returnPeak[r], L, R, n);   // (measured before its line: as a group's)
        rbusL[0] = mL; rbusR[0] = mR;
        for (int x = 0; x < kGroups; ++x) { rbusL[1 + x] = busL[1 + x]; rbusR[1 + x] = busR[1 + x]; }
        const unsigned ad = line.activeDests (n);
        for (int x = 0; x < kGroups; ++x) if (((ad >> (x + 1)) & 1u) && rbusL[1 + x] == carryL[x]) carried[x] = true;
        line.route (L, R, n, rbusL, rbusR);
    };

    // (mixer stages 3-6) the groups, each after every group that feeds it: its inserts, sends (pre / post its fader), fader, balance, mute,
    // then into its destination. The tracks' sends wait for the slowest group first (routeS), each group's sends for the difference, and each
    // group's output for its destination's slowest input - so everything lines up wherever it meets (stages 6 / 11). (CP15 review s5) The
    // graph: the groups and the returns together in one order, each return's input waiting for its own latest arrival
    if (graph) { std::fill (retMasterL.begin(), retMasterL.begin() + n, 0.0f); std::fill (retMasterR.begin(), retMasterR.begin() + n, 0.0f); }
    if (groupsLive && ! graph)
    {
        if (routePath) for (int r = 0; r < kReturns; ++r) { routeRetIn[r].set (routeS, 0, hoTrack); routeRetIn[r].process (sendL[r].data(), sendR[r].data(), n, routeS); }
        for (int oi = 0; oi < gCount; ++oi) runGroup (pOrd[oi]);
    }
    if (graph)
    {
        for (int r = 0; r < kReturns; ++r) { routeRetIn[r].set (retIn[r], 0, hoTrack); routeRetIn[r].process (sendL[r].data(), sendR[r].data(), n, retIn[r]); }
        for (int oi = 0; oi < nCount; ++oi)
        {
            const int a = pOrdN[oi];
            if (a < kGroups) runGroup (a);
            else runReturn (a - kGroups, graphFinal - retOut[a - kGroups]);
        }
    }

    // (PR-AUD-013) the dry mix waits for the slowest return, so a track's sends and its dry sound come out together
    dryAlign.process (outL, outR, n, finalAt - routeM);   // (no routing: retMax, as always)
    // (PW.4 C02, PB-018) what comes in from outside the mixer - the keys played DIRECT (and DIRECT AUDITION's previews) - joins after that
    // wait: it sends nothing to the returns, so waiting for them only made a key late (by the slowest return's delay: measured 3000 samples
    // with a return insert late by 3000, where D16 says a DIRECT key waits only for its instrument). Nothing else changes: a render has none
    if (exL != nullptr) for (int i = 0; i < n; ++i) { outL[i] += exL[i]; outR[i] += exR[i]; }
    if (! graph) for (int r = 0; r < kReturns; ++r) runReturn (r, finalAt - routeS - retLat[r]);
    else for (int i = 0; i < n; ++i) { outL[i] += retMasterL[(size_t) i]; outR[i] += retMasterR[(size_t) i]; }

    runEq (masterEq, kEqChannelMaster, m.master.eq, outL, outR, n);   // (item 40: before its inserts)
    if (tapsLive && chTap.source.load (std::memory_order_relaxed) == kEqChannelMaster) chTap.push (outL, outR, n);
    runInserts (m.master.inserts, SlotOwner::Master, 0, outL, outR, n, bpm);
    publishTransitionStats();
    masterGl.set (dbToGain (m.master.volumeDb), glideLen);   // (PW.4 owner testing: volume zipper noise - the master's fader glides)
    if (masterGl.moving()) for (int i = 0; i < n; ++i) { const float gi = masterGl.next(); outL[i] *= gi; outR[i] *= gi; }
    else { const float g = masterGl.value(); for (int i = 0; i < n; ++i) { outL[i] *= g; outR[i] *= g; } }
    {
        // (MOD-V4) the master's VOLUME moved by modulation, ramped across the block from where the last one ended; unmoved, nothing
        const float m0 = masterModNow, m1 = mods.masterMul;
        masterModNow = m1;
        const bool mFine = fineStep > 0 && finePieces > 0 && fineLine (0, m0, 1.0f, n, [&] (int j) { return fineMaster[j]; });
        if (mFine) for (int i = 0; i < n; ++i) { outL[i] *= fineAux[0][i]; outR[i] *= fineAux[0][i]; }
        else if (m0 != 1.0f || m1 != 1.0f)
            for (int i = 0; i < n; ++i) { const float gi = m0 + (m1 - m0) * (float) (i + 1) / (float) n; outL[i] *= gi; outR[i] *= gi; }
    }
    float pl = 0, pr = 0;
    for (int i = 0; i < n; ++i) { pl = std::max (pl, std::abs (outL[i])); pr = std::max (pr, std::abs (outR[i])); }
    if (pl > masterPeakL.load (std::memory_order_relaxed)) masterPeakL.store (pl, std::memory_order_relaxed);
    if (pr > masterPeakR.load (std::memory_order_relaxed)) masterPeakR.store (pr, std::memory_order_relaxed);
}
} // namespace prv
