// Paula's Revenge - the mixer
#include "Numeric.h"
#include "Mixer.h"
#include "MixRouting.h"
#include <algorithm>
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
}

MixerEngine::MixerEngine()
{
    clearAutomation();
    for (int r = 0; r < kReturns; ++r) { sendL[r].assign (kMaxBlock, 0.0f); sendR[r].assign (kMaxBlock, 0.0f); }
    for (int g = 0; g < kGroups; ++g) { groupL[g].assign (kMaxBlock, 0.0f); groupR[g].assign (kMaxBlock, 0.0f); }
    duckGain.assign (kMaxBlock, 1.0f);
    for (auto& d : trackAlign) d.setMax (kMaxTrackDelay);
    dryAlign.setMax (kMaxTrackDelay);
    for (auto& d : returnAlign) d.setMax (kMaxTrackDelay);
    for (auto& d : routeTrack) d.setMax (kMaxRouteDelay);
    for (auto& d : routeGroupOut) d.setMax (kMaxRouteDelay);
    for (auto& d : routeGroupSend) d.setMax (kMaxRouteDelay);
    for (auto& d : routeRetIn) d.setMax (kMaxRouteDelay);
    scrL.assign (kMaxBlock, 0.0f); scrR.assign (kMaxBlock, 0.0f);
}

int MixerEngine::slotLatency (int slot) const
{
    if (slot < 0 || slot >= kTotalSlots || fx[slot] == nullptr || perfSkip[slot]) return 0;   // (D16: a skipped effect adds no delay)
    return std::clamp (fx[slot]->latency(), 0, kMaxSlotDelay);
}

int MixerEngine::slotLatencyReported (int slot) const
{
    if (slot < 0 || slot >= kTotalSlots || fx[slot] == nullptr || perfSkip[slot]) return 0;
    return std::max (0, fx[slot]->latency());
}

bool MixerEngine::slotReady (const FxSlot& s, int slot) const
{
    return fx[slot] && fxType[slot] == s.type && (s.type != FxType::Plugin || fxKey[slot] == s.pluginKey);
}

void MixerEngine::prepare (double sampleRate)
{
    sr = sampleRate;
    mods.prepare (sr);
    for (auto& t : stripMulNow) for (auto& v : t) v = 1.0f;
    for (auto& e : eq) e.prepare (sr);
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

void MixerEngine::resetExcept (const std::vector<Pending>& replaced)
{
    bool skip[kTotalSlots] = {};
    for (const auto& p : replaced) if (p.slot >= 0 && p.slot < kTotalSlots) skip[p.slot] = true;
    mods.reset();
    for (auto& t : throwTo) t = 0.0f;
    for (auto& t : throwNow) t = 0.0f;
    duckEnv = 0.0f;
    dubEver = false;
    for (auto& t : stripMulNow) for (auto& v : t) v = 1.0f;
    for (auto& e : eq) e.reset();
    for (int i = 0; i < kTotalSlots; ++i) if (fx[i] && ! skip[i]) fx[i]->reset();
    dryAlign.clear();
    for (auto& d : returnAlign) d.clear();
    forgetRoutes();
}

void MixerEngine::forgetRoutes()
{
    for (auto& d : routeTrack) d.forget();
    for (auto& d : routeGroupOut) d.forget();
    for (auto& d : routeGroupSend) d.forget();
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

void MixerEngine::apply (std::vector<Pending>& changes, std::vector<std::unique_ptr<Effect>>& old)
{
    for (auto& p : changes)
    {
        if (fx[p.slot]) old.push_back (std::move (fx[p.slot]));
        fx[p.slot] = std::move (p.fx);
        if (p.line != nullptr && slotDelay[p.slot] == nullptr) slotDelay[p.slot] = std::move (p.line);   // (a pointer moved: nothing allocated here)
        fxType[p.slot] = p.type;
        fxKey[p.slot] = p.key;
        for (auto& a : autoParam[p.slot]) a = -1.0f;
        autoOn[p.slot] = -1;
    }
    changes.clear();
}

void MixerEngine::syncEffects (const MixerSettings& m, std::vector<std::unique_ptr<Effect>>& old)
{
    auto changes = plan (m);
    apply (changes, old);
}

void MixerEngine::releaseAutomation (int slot, int param)
{
    if (slot >= 0 && slot < kTotalSlots && param >= 0 && param < kFxParams) autoParam[slot][param] = -1.0f;
}

void MixerEngine::setStripAutomation (int track, int what, float v)
{
    if (track >= 0 && track < kMixTracks && what >= 0 && what < kModStripParams) stripAuto[track][what] = v < 0 ? -1.0f : std::clamp (v, 0.0f, 1.0f);
}

void MixerEngine::clearAutomation()
{
    for (auto& s : stripAuto) for (auto& a : s) a = -1.0f;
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
    if (fxType[slot] == FxType::Plugin) { if (fx[slot]) fx[slot]->setParameter (param, v); }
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
        if (perfSkip[sn]) continue;   // (D16 PERFORMANCE, with consent: straight through, no delay - back when performing ends)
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
            // switched off or bypassed: the audio still waits as long as the effect would make it
            const int lat = slotLatency (sn);
            if (lat > 0 && slotDelay[sn] != nullptr) slotDelay[sn]->process (L, R, n, lat);
        }
        if (on && ready)
        {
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
                fx[sn]->process (L, R, n, p, bpm);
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
    }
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
    gateAllowed = m.gateOn;   // (Test Build 6, D7)
    smoothAllowed = m.fxSmooth;   // (WP7 / D3)
    morphShapeAllowed = m.morphShapeOn;   // (Mac feedback MF-001)
    n = std::min (n, kMaxBlock);
    for (auto& v : blkTrack) v = 0.0f;
    for (auto& v : blkGroup) v = 0.0f;
    for (auto& v : blkReturn) v = 0.0f;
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
            if (m.ch[t].inserts[k].type != FxType::None && slotReady (m.ch[t].inserts[k], trackSlot (t, k))) { lat[t] += slotLatency (trackSlot (t, k)); note (trackSlot (t, k)); }
        if (lat[t] + extraDelay > kMaxTrackDelay) { ++overLimit; overWorst = std::max (overWorst, lat[t] + extraDelay); }
        maxLat = std::max (maxLat, lat[t]);
        uiTrackLat[t].store (lat[t], std::memory_order_relaxed);
    }
    // (mixer stages 6 / 11) a routed song: groups have inserts, so paths reach their summing points at different times. Every track is
    // already lined up with the slowest (above, as always); from there each group's output is ready at its slowest input plus its own
    // inserts, everything reaching the master directly waits for the slowest of those (routeM), and everything reaching the returns for the
    // slowest group (routeS) - so tracks, groups and returns arrive together at every merge. A song with no routing never takes this path:
    // routeM = routeS = 0 and the sum below is the one it always had
    const bool validRoutes = mixroute::valid (m);
    const bool routed = m.routed() && validRoutes;
    // (a group with an effect keeps playing while nothing reaches it - its tail dies away as a bus's does, and it never resumes with
    // sound it held from before; a song with no group effects and no routing never processes a group: the sum it always had)
    bool anyGroupFx = false;
    for (const auto& gs : m.group) anyGroupFx = anyGroupFx || gs.anyInsert();
    const bool groupsLive = (routed || anyGroupFx) && validRoutes;
    if (routed && ! routedLast && plantRoute != 2) forgetRoutes();   // (a path starting afresh plays nothing old)
    routedLast = routed;
    int gLat[kGroups] {}, gIn[kGroups] {}, gOut[kGroups] {}, routeM = 0, routeS = 0;
    bool gFed[kGroups] {};
    int gOrd[kGroups] {}, gCount = 0;
    if (groupsLive)
    {
        gCount = mixroute::order (m, gOrd);   // (every group after the groups feeding it)
        for (int g = 0; g < kGroups; ++g)
        {
            gFed[g] = mixroute::fed (m, g);
            for (int k = 0; k < kChannelInserts; ++k)
                if (m.group[g].inserts[k].type != FxType::None && slotReady (m.group[g].inserts[k], groupSlot (g, k))) { gLat[g] += slotLatency (groupSlot (g, k)); note (groupSlot (g, k)); }
        }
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
        if (plantRoute == 1) { routeM = routeS = 0; for (int g = 0; g < kGroups; ++g) gIn[g] = gOut[g] = 0; }   // (planted control: nothing lined up)
    }
    for (int g = 0; g < kGroups; ++g) { uiGroupLat[g].store (gLat[g], std::memory_order_relaxed); uiGroupOut[g].store (gOut[g], std::memory_order_relaxed); }
    uiRouteMaster.store (routeM, std::memory_order_relaxed);
    uiRouteSends.store (routeS, std::memory_order_relaxed);

    int retLat[kReturns] {}, retMax = 0, finalAt = 0;
    {
        int after = 0;   // the slowest return, plus the master's inserts
        for (int r = 0; r < kReturns; ++r)
        {
            int rl = 0;
            for (int k = 0; k < kChannelInserts; ++k) if (m.ret[r].inserts[k].type != FxType::None && slotReady (m.ret[r].inserts[k], returnSlot (r, k))) { rl += slotLatency (returnSlot (r, k)); note (returnSlot (r, k)); }
            retLat[r] = rl;
            after = std::max (after, rl);
        }
        retMax = after;
        finalAt = std::max (routeM, routeS + retMax);   // (no routing: retMax, as always)
        after = finalAt;
        if (finalAt > kMaxTrackDelay) { ++overLimit; overWorst = std::max (overWorst, finalAt); }   // (the dry mix and the returns can't wait longer than that)
        int ml = 0;
        for (int k = 0; k < kChannelInserts; ++k) if (m.master.inserts[k].type != FxType::None && slotReady (m.master.inserts[k], masterSlot (k))) { ml += slotLatency (masterSlot (k)); note (masterSlot (k)); }
        after += ml;
        uiReturnLat.store (retMax, std::memory_order_relaxed);
        uiMasterLat.store (ml, std::memory_order_relaxed);
        uiStemTrack.store (after, std::memory_order_relaxed);   // (no routing: the slowest return + the master's, as always)
        uiTotalLat.store (std::min (maxLat + extraDelay, kMaxTrackDelay) + after, std::memory_order_relaxed);
    }
    uiOverLimit.store (overLimit + instOverLimit.load (std::memory_order_relaxed), std::memory_order_relaxed);
    uiOverLimitWorst.store (std::max (overWorst, instOverWorst.load (std::memory_order_relaxed)), std::memory_order_relaxed);

    // MODULATION: it hears every track first (for the followers), then works out this block
    const bool modsOn = m.mods.any() || m.anyInstMacro();
    if (modsOn || anyModLeft)
    {
        if (modsOn) for (int t = 0; t < numTracks && t < kMixTracks; ++t) mods.listen (t, tL[t], tR[t], n);
        mods.fxIdsFrom = &m;   // (mixer stage 1: routes stay with their effect)
        mods.fxIdAt = [] (const void* mx, int slot) { return static_cast<const MixerSettings*> (mx)->slot (slot).fxId; };
        mods.run (m.mods, n, bpm, m.instMacro);   // (with none left on: everything goes back to where it's set)
        for (const auto& ps : mods.pluginSets)
            if (ps.slot >= 0 && ps.slot < kTotalSlots && fxType[ps.slot] == FxType::Plugin && fx[ps.slot])
                fx[ps.slot]->setParameter (ps.param, ps.value);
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

    // (mixer stage 3) where each track goes: the master as always, or a group (a song with no routing never takes this path)
    if (groupsLive) for (int gi = 0; gi < kGroups; ++gi) { std::fill (groupL[gi].begin(), groupL[gi].begin() + n, 0.0f); std::fill (groupR[gi].begin(), groupR[gi].begin() + n, 0.0f); }
    for (int t = 0; t < numTracks && t < kMixTracks; ++t)
    {
        const auto& c = m.ch[t];
        float* L = tL[t];
        float* R = tR[t];
        float* toL = outL;
        float* toR = outR;
        if (routed && m.trackDest[t] != 0) { toL = groupL[m.trackDest[t] - 1].data(); toR = groupR[m.trackDest[t] - 1].data(); }
        if (c.eq.anyOn()) eq[t].process (L, R, n, c.eq);
        if (tapsLive && chTap.source.load (std::memory_order_relaxed) == t) chTap.push (L, R, n);
        runInserts (c.inserts, SlotOwner::Track, t, L, R, n, bpm);
        trackAlign[t].process (L, R, n, maxLat - lat[t] + extraDelay);
        if (duckOn && ((dk.to >> t) & 1u) && ! ((dk.from >> t) & 1u))
            for (int i = 0; i < n; ++i) { L[i] *= duckGain[(size_t) i]; R[i] *= duckGain[(size_t) i]; }
        const float* sa = stripAuto[t];
        const float g = dbToGain (sa[0] >= 0 ? faderPosToDb (sa[0]) : c.volumeDb);
        // modulated VOLUME / SENDS glide across the block from where the last one ended
        const float* mulNew = mods.stripMul[t];
        float* mulOld = stripMulNow[t];
        const bool ramp = mulNew[0] != mulOld[0] || mulNew[1] != mulOld[1] || mulNew[2] != mulOld[2] || mulNew[0] != 1.0f || mulNew[1] != 1.0f || mulNew[2] != 1.0f;
        const float inv = 1.0f / (float) std::max (1, n);
        for (int r = 0; r < kReturns; ++r)
        {
            const float s = (sa[1 + r] >= 0 ? sa[1 + r] : c.send[r]) * (c.sendPre[r] ? 1.0f : g);
            if (s <= 0.0f) continue;
            if (! ramp) { for (int i = 0; i < n; ++i) { sendL[r][(size_t) i] += L[i] * s; sendR[r][(size_t) i] += R[i] * s; } continue; }
            const float a = mulOld[1 + r], b = mulNew[1 + r];
            const float va = mulOld[0], vb = mulNew[0];
            for (int i = 0; i < n; ++i)
            {
                const float f = (i + 1) * inv;
                const float sg = s * (a + (b - a) * f) * (c.sendPre[r] ? 1.0f : (va + (vb - va) * f));
                sendL[r][(size_t) i] += L[i] * sg; sendR[r][(size_t) i] += R[i] * sg;
            }
        }
        // DUB THROW: into return B, pre-fader, easing to where it's going (about 4 ms) so it never clicks
        if (throwTo[t] > 0.0f || throwNow[t] > 0.0f)
        {
            const float k = 1.0f - std::exp (-1.0f / (0.004f * (float) sr));
            float tn = throwNow[t];
            for (int i = 0; i < n; ++i)
            {
                tn += (throwTo[t] - tn) * k;
                sendL[1][(size_t) i] += L[i] * tn; sendR[1][(size_t) i] += R[i] * tn;
            }
            throwNow[t] = tn < 0.0001f && throwTo[t] == 0.0f ? 0.0f : tn;
        }
        if (! routed)
        {
            if (! ramp) for (int i = 0; i < n; ++i) { L[i] *= g; R[i] *= g; toL[i] += L[i]; toR[i] += R[i]; }
            else
            {
                const float a = mulOld[0], b = mulNew[0];
                for (int i = 0; i < n; ++i)
                {
                    const float gg = g * (a + (b - a) * (i + 1) * inv);
                    L[i] *= gg; R[i] *= gg; toL[i] += L[i]; toR[i] += R[i];
                }
            }
        }
        else
        {
            // (stages 6 / 11) into its destination, lined up there: the master's merge (routeM) or the group's slowest input
            if (! ramp) for (int i = 0; i < n; ++i) { L[i] *= g; R[i] *= g; }
            else
            {
                const float a = mulOld[0], b = mulNew[0];
                for (int i = 0; i < n; ++i) { const float gg = g * (a + (b - a) * (i + 1) * inv); L[i] *= gg; R[i] *= gg; }
            }
            std::copy (L, L + n, scrL.begin()); std::copy (R, R + n, scrR.begin());
            routeTrack[t].process (scrL.data(), scrR.data(), n, m.trackDest[t] == 0 ? routeM : gIn[m.trackDest[t] - 1]);
            for (int i = 0; i < n; ++i) { toL[i] += scrL[(size_t) i]; toR[i] += scrR[(size_t) i]; }
        }
        for (int k = 0; k < kModStripParams; ++k) mulOld[k] = mulNew[k];
        blkTrack[t] = peakInto (trackPeak[t], L, R, n);
    }

    // (mixer stages 3-6) the groups, each after every group that feeds it: its inserts, sends (pre / post its fader), fader, balance, mute,
    // then into its destination. The tracks' sends wait for the slowest group first (routeS), each group's sends for the difference, and each
    // group's output for its destination's slowest input - so everything lines up wherever it meets (stages 6 / 11)
    if (groupsLive)
    {
        if (routed) for (int r = 0; r < kReturns; ++r) routeRetIn[r].process (sendL[r].data(), sendR[r].data(), n, routeS);
        for (int oi = 0; oi < gCount; ++oi)
        {
            const int gi = gOrd[oi];
            const auto& gs = m.group[gi];
            float* L = groupL[gi].data();
            float* R = groupR[gi].data();
            runInserts (gs.inserts, SlotOwner::Group, gi, L, R, n, bpm);
            const float gv = gs.mute ? 0.0f : dbToGain (gs.volumeDb);
            std::copy (L, L + n, scrL.begin()); std::copy (R, R + n, scrR.begin());
            routeGroupSend[gi].process (scrL.data(), scrR.data(), n, routeS - gOut[gi]);
            for (int r = 0; r < kReturns; ++r)
            {
                const float sv = gs.send[r] * (gs.sendPre[r] ? (gs.mute ? 0.0f : 1.0f) : gv);
                if (sv <= 0.0f) continue;
                for (int i = 0; i < n; ++i) { sendL[r][(size_t) i] += scrL[(size_t) i] * sv; sendR[r][(size_t) i] += scrR[(size_t) i] * sv; }
            }
            const float pan = (std::clamp (gs.pan, 0, 255) - 128) / 127.0f;
            const float gl = gv * std::min (1.0f, 1.0f - pan), gr = gv * std::min (1.0f, 1.0f + pan);
            for (int i = 0; i < n; ++i) { L[i] *= gl; R[i] *= gr; }
            blkGroup[gi] = peakInto (groupPeak[gi], L, R, n);
            const int destIn = gs.dest == 0 ? routeM : gIn[gs.dest - 1];
            routeGroupOut[gi].process (L, R, n, destIn - gOut[gi]);
            float* dL = gs.dest == 0 ? outL : groupL[gs.dest - 1].data();
            float* dR = gs.dest == 0 ? outR : groupR[gs.dest - 1].data();
            for (int i = 0; i < n; ++i) { dL[i] += L[i]; dR[i] += R[i]; }
        }
    }

    // (PR-AUD-013) the dry mix (and what comes in from outside the mixer) waits for the slowest return
    if (exL != nullptr) for (int i = 0; i < n; ++i) { outL[i] += exL[i]; outR[i] += exR[i]; }
    dryAlign.process (outL, outR, n, finalAt - routeM);   // (no routing: retMax, as always)
    for (int r = 0; r < kReturns; ++r)
    {
        const auto& rs = m.ret[r];
        float* L = sendL[r].data();
        float* R = sendR[r].data();
        runInserts (rs.inserts, SlotOwner::Return, r, L, R, n, bpm);
        returnAlign[r].process (L, R, n, finalAt - routeS - retLat[r]);   // (a faster return waits for the slowest; no routing: retMax - its own)
        const float g = rs.mute ? 0.0f : dbToGain (rs.volumeDb);
        const float pan = (std::clamp (rs.pan, 0, 255) - 128) / 127.0f;   // balance
        const float gl = g * std::min (1.0f, 1.0f - pan), gr = g * std::min (1.0f, 1.0f + pan);
        for (int i = 0; i < n; ++i) { L[i] *= gl; R[i] *= gr; outL[i] += L[i]; outR[i] += R[i]; }
        blkReturn[r] = peakInto (returnPeak[r], L, R, n);
    }

    runInserts (m.master.inserts, SlotOwner::Master, 0, outL, outR, n, bpm);
    const float g = dbToGain (m.master.volumeDb);
    for (int i = 0; i < n; ++i) { outL[i] *= g; outR[i] *= g; }
    float pl = 0, pr = 0;
    for (int i = 0; i < n; ++i) { pl = std::max (pl, std::abs (outL[i])); pr = std::max (pr, std::abs (outR[i])); }
    if (pl > masterPeakL.load (std::memory_order_relaxed)) masterPeakL.store (pl, std::memory_order_relaxed);
    if (pr > masterPeakR.load (std::memory_order_relaxed)) masterPeakR.store (pr, std::memory_order_relaxed);
}
} // namespace prv
