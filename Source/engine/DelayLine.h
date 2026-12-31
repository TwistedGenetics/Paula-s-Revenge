// Paula's Revenge - a stereo delay line (plug-in delay compensation)
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace prv
{
struct DelayLine
{
    // allocates (call outside the audio thread): delays up to maxDelay samples
    void setMax (int maxDelay)
    {
        int size = 1;
        while (size < maxDelay + 1) size <<= 1;
        l.assign ((size_t) size, 0.0f);
        r.assign ((size_t) size, 0.0f);
        mask = size - 1;
        w = 0; held = mask + 1;   // (all of it silence)
    }
    int maxDelay() const { return mask; }
    void clear() { std::fill (l.begin(), l.end(), 0.0f); std::fill (r.begin(), r.end(), 0.0f); }
    void forget() { held = 0; }   // (PW.15) nothing written before plays again (no memory cleared: under the audio lock)

    // delays L/R in place by `delay` samples (clamped to the maximum)
    void process (float* L, float* R, int n, int delay)
    {
        if (l.empty()) return;
        delay = std::clamp (delay, 0, mask);
        if (delay == 0) { write (L, R, n); return; }   // (PW.17, PR-PERF-008: what comes out is what went in; only the history is kept)
        for (int i = 0; i < n; ++i)
        {
            l[(size_t) w] = L[i];
            r[(size_t) w] = R[i];
            const int rd = (w - delay) & mask;
            if (held > mask || delay <= held) { L[i] = l[(size_t) rd]; R[i] = r[(size_t) rd]; } else L[i] = R[i] = 0.0f;
            if (held <= mask) ++held;
            w = (w + 1) & mask;
        }
    }

    // (CP11 review A) history kept current without reading it: a bypassed effect's line is written while the effect plays, so switching
    // it to BYPASS continues with the audio just played, never with what the line held from long before
    void write (const float* L, const float* R, int n)
    {
        if (l.empty()) return;
        for (int i = 0; i < n;)
        {
            const int m = std::min (n - i, mask + 1 - w);
            std::copy (L + i, L + i + m, l.begin() + w); std::copy (R + i, R + i + m, r.begin() + w); w = (w + m) & mask; i += m;
        }
        held = std::min (mask + 1, held + n);
    }
    // (CP11 review A) the last n samples written (this block), read `delay` behind - for a crossfade from an old latency
    void readBack (float* L, float* R, int n, int delay) const
    {
        if (l.empty()) { std::fill (L, L + n, 0.0f); std::fill (R, R + n, 0.0f); return; }
        delay = std::clamp (delay, 0, mask);
        for (int i = 0; i < n; ++i) { const int rd = (w - n + i - delay) & mask; const bool ok = held > mask || n - i + delay <= held; L[i] = ok ? l[(size_t) rd] : 0.0f; R[i] = ok ? r[(size_t) rd] : 0.0f; }
    }

private:
    std::vector<float> l, r;
    int mask = 0, w = 0, held = 0;   // (held: samples written since forget(), at most the whole line)
};

// (CP11 review A) a compensation line whose delay - and, for a route line, whose destination - can change while it plays.
// Steady, it is exactly a DelayLine (bit for bit). It reads its history through up to kTaps taps, each covering a stretch of its input
// (by input sample number) with raised-cosine edges, so every change is a crossfade over kEdge samples and every input sample comes out
// once in total weight - never twice, never stale - however quickly the changes follow one another (a tap's gain is the difference of its
// two edges, so neighbouring taps always add up to one). Two kinds of change:
//  - a LATENCY change (set (delay, dest, -1)): longer by D - the output PAUSES: the old read position fades out, D samples later the new one
//    fades in from exactly where the old one stopped (edge samples come out in two parts summing to the original); shorter by D - it SKIPS
//    D samples, the old read position crossfading into the new. (A change of destination this way takes the whole content along.)
//  - a ROUTING change (set (delay, dest, at)): a HANDOVER `at` input samples from now (where the audio already on its way when the routing
//    changed has passed): everything before that point still goes where it was going at its old delay, everything after goes to the new
//    destination at the new delay, crossfaded over the kEdge samples after the point
//  - forget(): nothing written before plays again (the route lines when routing starts afresh); the first delay after it is taken as is
//  - (CP12 review A) capacity: kTaps taps. A change arriving while every tap is still busy is never forced in (no tap is ever dropped): it
//    WAITS, and the line keeps doing what it was doing. Changes arriving meanwhile fold into the one waiting (the latest delay and place;
//    a routing change's handover from the earliest point asked, but never before what the line has already read - so nothing twice). It
//    is made, as an ordinary change, the first block a tap is free (each finishes within its delay plus kEdge). Counted: deferrals, the
//    longest wait (maxDeferral, samples) - the DIAGNOSTIC page shows the mixer's totals
// the raised-cosine table, made when the program starts (never on the audio thread)
struct XEdgeTable
{
    static constexpr int kEdge = 256;
    float v[kEdge];
    XEdgeTable() { for (int i = 0; i < kEdge; ++i) v[i] = (float) (0.5 - 0.5 * std::cos (3.14159265358979323846 * (i + 0.5) / kEdge)); }
};
inline const XEdgeTable xEdgeTable {};

struct XLine
{
    static constexpr int kEdge = XEdgeTable::kEdge;   // (5.3 ms at 48 kHz)
    static constexpr int kTaps = 8;
    static float edgeIn (int k)          // a raised cosine, 0 .. 1 over kEdge; edgeIn (k) + (1 - edgeIn (k)) = 1 at every k
    {
        return xEdgeTable.v[std::clamp (k, 0, kEdge - 1)];
    }
    void setMax (int maxDelay)   // allocates: outside the audio thread
    {
        int size = 1;
        while (size < maxDelay + 1) size <<= 1;
        l.assign ((size_t) size, 0.0f); r.assign ((size_t) size, 0.0f);
        mask = size - 1; w = 0;
        forget();
    }
    int maxDelay() const { return mask; }
    void clear() { std::fill (l.begin(), l.end(), 0.0f); std::fill (r.begin(), r.end(), 0.0f); forget(); }
    void forget() { pos = 0; nTaps = 0; fresh = true; pendingOn = false; }
    int  delay() const { return cur; }
    int  dest() const { return curDest; }
    // still crossfading (or handing over), or a tap still to start
    bool inTransition() const { return pendingOn || nTaps > 1 || (nTaps == 1 && (taps[0].to != kOpen || taps[0].from + kEdge > pos - taps[0].delay)); }
    int  busyTaps() const { return nTaps; }
    bool waiting() const { return pendingOn; }               // (a change waiting for a free tap)
    int  deferrals = 0;                                      // (changes that had to wait)
    int64_t maxDeferral = 0;                                 // (the longest wait, samples)
    int  drops = 0;                                          // (planted control only: taps dropped)
    // (PW.4 C01) latency changes made while it plays: a longer delay is a PAUSE (the output waits), a shorter one a SKIP - how many and
    // how much (samples), for the DIAGNOSTIC page: a dropout heard while plug-ins load or change their delay shows here
    int  pauses = 0, skips = 0;
    int64_t pausedSamples = 0, skippedSamples = 0;   // (the longest one of each, samples)
    // (planted controls only - Tests/EngineTest.cpp PRV_ONLY=transitions / transitionstress: the hard switch this line exists to replace;
    // the pre-CP12-review capacity rule, dropping the oldest tap when all are busy)
    bool plantHardSwitch = false;
    bool plantDropOldest = false;

    // the delay (and destination) from now; `at` < 0: a latency change (pause / skip), else a routing change handing over `at` samples on
    void set (int delay, int dst, int at)
    {
        if (l.empty()) return;
        delay = std::clamp (delay, 0, mask);
        if (fresh || nTaps == 0) { nTaps = 0; add ({ delay, dst, kAll, kOpen }); cur = delay; curDest = dst; fresh = false; pendingOn = false; return; }
        if (pendingOn)
        {
            // (a change already waiting: this one folds into it - the latest delay and place, the earliest handover)
            pDelay = delay; pDest = dst;
            if (at >= 0) pAt = pAt < 0 ? pos + at : std::min (pAt, pos + at);
            if (pDelay == cur && pDest == curDest) { pendingOn = false; maxDeferral = std::max (maxDeferral, pos - pSince); }   // (back where it is: nothing to change - its wait counted)
            else tryPending();
            return;
        }
        if (delay == cur && dst == curDest) return;
        if (plantHardSwitch) { nTaps = 0; add ({ delay, dst, kAll, kOpen }); cur = delay; curDest = dst; return; }
        if (nTaps >= kTaps && ! plantDropOldest)
        {
            pendingOn = true; pDelay = delay; pDest = dst; pAt = at >= 0 ? pos + at : -1; pSince = pos; ++deferrals;
            return;
        }
        change (delay, dst, at >= 0 ? pos + at : -1);
    }

private:
    void tryPending()
    {
        if (! pendingOn || nTaps >= kTaps) return;
        pendingOn = false;
        maxDeferral = std::max (maxDeferral, pos - pSince);
        // (a handover from the earliest point asked - but never before what has been read already: nothing plays twice)
        change (pDelay, pDest, pAt < 0 ? -1 : std::max (pAt, pos));
    }
    void change (int delay, int dst, int64_t bAbs)
    {
        if (bAbs < 0 && delay != cur)
        {
            if (delay > cur) { ++pauses; pausedSamples = std::max<int64_t> (pausedSamples, delay - cur); }
            else { ++skips; skippedSamples = std::max<int64_t> (skippedSamples, cur - delay); }
        }
        if (bAbs >= 0)
        {
            // everything from input sample b on: to the new place at the new delay (what comes before it: as it was going)
            const int64_t b = bAbs;
            int k = 0;
            for (int i = 0; i < nTaps; ++i)
            {
                if (taps[i].from >= b && taps[i].from != kAll) continue;   // (it would only have started after the point: gone)
                if (taps[i].to > b) taps[i].to = b;
                taps[k++] = taps[i];
            }
            nTaps = k;
            add ({ delay, dst, b, kOpen });
        }
        else
        {
            if (dst != curDest) for (int i = 0; i < nTaps; ++i) taps[i].dest = dst;
            Tap* m = nullptr;
            for (int i = 0; i < nTaps; ++i) if (taps[i].to == kOpen) m = &taps[i];
            if (m == nullptr) { add ({ delay, dst, pos - delay, kOpen }); cur = delay; curDest = dst; return; }
            const int64_t stop = pos - m->delay;           // (the next sample the old read position would play)
            const int64_t from = std::max (m->from, pos - std::min (m->delay, delay));
            if (stop < m->from && m->from != kAll) { *m = taps[nTaps - 1]; --nTaps; }   // (it hadn't started: gone)
            else m->to = stop;
            add ({ delay, dst, from, kOpen });
        }
        cur = delay; curDest = dst;
    }
    bool pendingOn = false;
    int  pDelay = 0, pDest = 0;
    int64_t pAt = -1, pSince = 0;

public:

    // in place, one destination: L / R delayed by `delay` (a latency change if it differs)
    void process (float* L, float* R, int n, int delay)
    {
        if (l.empty()) return;
        set (delay, curDest, -1);
        tryPending();
        if (steady())
        {
            const int d = taps[0].delay;
            for (int i = 0; i < n; ++i)
            {
                l[(size_t) w] = L[i]; r[(size_t) w] = R[i];
                if (pos >= d) { L[i] = l[(size_t) ((w - d) & mask)]; R[i] = r[(size_t) ((w - d) & mask)]; }
                else { L[i] = 0.0f; R[i] = 0.0f; }
                w = (w + 1) & mask; ++pos;
            }
            return;
        }
        for (int i = 0; i < n; ++i)
        {
            l[(size_t) w] = L[i]; r[(size_t) w] = R[i];
            float ol = 0.0f, orr = 0.0f;
            for (int k = 0; k < nTaps; ++k) { float g; const int at = read (taps[k], g); if (at >= 0) { ol += g * l[(size_t) at]; orr += g * r[(size_t) at]; } }
            L[i] = ol; R[i] = orr;
            w = (w + 1) & mask; ++pos;
        }
        retire();
    }

    // to its destinations (busL / busR [dest], added into), as set()
    void route (const float* L, const float* R, int n, float* const* busL, float* const* busR)
    {
        if (l.empty() || nTaps == 0) return;
        tryPending();
        if (steady())
        {
            const int d = taps[0].delay;
            float* oL = busL[taps[0].dest];
            float* oR = busR[taps[0].dest];
            for (int i = 0; i < n; ++i)
            {
                l[(size_t) w] = L[i]; r[(size_t) w] = R[i];
                if (pos >= d) { oL[i] += l[(size_t) ((w - d) & mask)]; oR[i] += r[(size_t) ((w - d) & mask)]; }
                w = (w + 1) & mask; ++pos;
            }
            return;
        }
        for (int i = 0; i < n; ++i)
        {
            l[(size_t) w] = L[i]; r[(size_t) w] = R[i];
            for (int k = 0; k < nTaps; ++k)
            {
                float g; const int at = read (taps[k], g);
                if (at >= 0) { busL[taps[k].dest][i] += g * l[(size_t) at]; busR[taps[k].dest][i] += g * r[(size_t) at]; }
            }
            w = (w + 1) & mask; ++pos;
        }
        retire();
    }
    // the destinations it delivers to in the next n samples (bit d: destination d) - for the order the groups run in
    unsigned activeDests (int n) const
    {
        unsigned b = 0;
        for (int k = 0; k < nTaps; ++k)
        {
            const int64_t u0 = pos - taps[k].delay, u1 = u0 + n;   // (reads [u0, u1))
            const int64_t lo = std::max<int64_t> (taps[k].from == kAll ? 0 : taps[k].from, 0), hi = taps[k].to == kOpen ? kOpen : taps[k].to + kEdge;
            if (u1 > lo && u0 < hi) b |= 1u << taps[k].dest;
        }
        return b;
    }

    // the destination its newest tap would start delivering to within the next n samples (-1: none) - and putting that start off by n
    // (with the end of what it takes over from), so a handover that would close a circle of deliveries between two groups waits a block
    int startingDest (int n) const
    {
        const Tap* m = open();
        if (m == nullptr || m->from == kAll) return -1;
        const int64_t u0 = pos - m->delay;
        return m->from >= u0 && m->from < u0 + n ? m->dest : -1;
    }
    void postpone (int by)
    {
        Tap* m = open();
        if (m == nullptr || m->from == kAll) return;
        for (int i = 0; i < nTaps; ++i) if (&taps[i] != m && taps[i].to == m->from) taps[i].to += by;
        m->from += by;
    }

private:
    static constexpr int64_t kOpen = INT64_MAX / 4, kAll = INT64_MIN / 4;

    struct Tap { int delay = 0, dest = 0; int64_t from = kAll, to = kOpen; };   // reads input samples [from, to + kEdge), raised-cosine edges
    Tap* open() { for (int i = 0; i < nTaps; ++i) if (taps[i].to == kOpen) return &taps[i]; return nullptr; }
    const Tap* open() const { for (int i = 0; i < nTaps; ++i) if (taps[i].to == kOpen) return &taps[i]; return nullptr; }
    bool steady() const { return nTaps == 1 && taps[0].to == kOpen && (taps[0].from == kAll || taps[0].from + kEdge <= pos - taps[0].delay); }
    // where tap t reads now (-1: nothing), and with what gain
    int read (const Tap& t, float& g) const
    {
        // (CP12 review A) the gain is the difference of two edges, F (u - from) - F (u - to): consecutive taps share their boundary, so
        // their gains add up to exactly 1 however close the changes come - even closer than kEdge, where a product of the two edges
        // would not (and the same as that product wherever the boundaries are at least kEdge apart)
        const int64_t u = pos - t.delay;
        if (u < 0 || u < t.from || u >= t.to + kEdge) return -1;
        const float in = t.from == kAll || u >= t.from + kEdge ? 1.0f : edgeIn ((int) (u - t.from));
        const float out = u < t.to ? 0.0f : edgeIn ((int) (u - t.to));
        g = in - out;
        if (g <= 0.0f) return -1;
        return (w - t.delay) & mask;
    }
    void retire()
    {
        int k = 0;
        for (int i = 0; i < nTaps; ++i) if (! (taps[i].to != kOpen && pos - taps[i].delay >= taps[i].to + kEdge)) taps[k++] = taps[i];
        nTaps = k;
    }
    void add (const Tap& t)
    {
        if (nTaps == kTaps) { for (int i = 1; i < kTaps; ++i) taps[i - 1] = taps[i]; --nTaps; ++drops; }   // (only the planted control gets here)
        taps[nTaps++] = t;
    }
    std::vector<float> l, r;
    int mask = 0, w = 0;
    int64_t pos = 0;   // (input samples written since forget)
    Tap taps[kTaps];
    int nTaps = 0, cur = 0, curDest = 0;
    bool fresh = true;
};
} // namespace prv
