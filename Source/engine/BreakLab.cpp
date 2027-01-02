// Paula's Revenge - BREAK LAB (see BreakLab.h)
#include "BreakLab.h"
#include "DrumLayers.h"
#include "Slicer.h"
#include "TimeStretch.h"
#include <algorithm>
#include <cmath>

namespace prv
{
namespace
{
    const uint8_t kM = cmdLetter ('M'), kR = cmdLetter ('R'), kC = 0x0C, kE = 0x0E;
    bool isNote (const Cell& c) { return c.note > 0 && c.note <= kNoteMax; }

    // always the same numbers for the same take, whatever else is set: a higher amount keeps the changes of a lower one
    struct Dice
    {
        uint32_t x;
        explicit Dice (uint32_t take) : x ((take + 1) * 2654435761u ^ 40503u * 65537u) { if (x == 0) x = 1; for (int i = 0; i < 4; ++i) next(); }
        uint32_t next() { x ^= x << 13; x ^= x >> 17; x ^= x << 5; return x; }
        int below (int n) { return (int) ((next() >> 8) % (uint32_t) std::max (1, n)); }
    };

    // a command in the column that has it, else in a free one; false: both are taken by others
    bool setCmd (Cell& c, uint8_t cmd, uint8_t param)
    {
        const bool in1 = ! c.fx1Empty() && c.cmd == cmd, in2 = ! c.fx2Empty() && c.cmd2 == cmd;
        if (in1 || (! in2 && c.fx1Empty())) { c.cmd = cmd; c.param = param; return true; }
        if (in2 || c.fx2Empty()) { c.cmd2 = cmd; c.param2 = param; return true; }
        return false;
    }
    void dropCmd (Cell& c, uint8_t cmd) { if (c.cmd == cmd) c.cmd = c.param = 0; if (c.cmd2 == cmd) c.cmd2 = c.param2 = 0; }
    // how late a note is, in 1/128 of a line (Mxx); under 0: early
    int  lateOf (const Cell& c) { uint8_t p = 0; return ! c.has (kM, p) ? 0 : p < 0x80 ? (int) p : -((int) p - 0x80); }
    bool setLate (Cell& c, int v) { v = std::clamp (v, -127, 127); if (v == 0) { dropCmd (c, kM); return true; } return setCmd (c, kM, (uint8_t) (v > 0 ? v : 0x80 - v)); }
    int  volumeOf (const Cell& c) { uint8_t p = 0; return c.has (kC, p) ? std::min ((int) p, 64) : 64; }
    bool setVolume (Cell& c, int v) { v = std::clamp (v, 1, 64); if (v == 64) { dropCmd (c, kC); return true; } return setCmd (c, kC, (uint8_t) v); }
    bool delayed (const Cell& c) { return (c.cmd == kE && (c.param >> 4) == 0xD) || (c.cmd2 == kE && (c.param2 >> 4) == 0xD); }
    bool held (int line, int keep) { return (keep > 0 && line % 16 == 0) || (keep > 1 && (line % 16 == 4 || line % 16 == 12)); }
    int  pcm (double v) { return (int) std::clamp (std::lround (v), -32768L, 32767L); }

    // hits at any place (1/128 of a line) given a line each. Exact: Mxx says how far off the line; else on the nearest line, or the next free one
    struct Hit { double at; Cell cell; };
    LabPlaced placeHits (std::array<Cell, kLabLines>& out, int lines, std::vector<Hit> hits, bool exact)
    {
        LabPlaced r; out.fill (Cell {}); std::stable_sort (hits.begin(), hits.end(), [] (const Hit& a, const Hit& b) { return a.at < b.at; });
        for (const auto& h : hits)
        {
            const int near = (int) std::floor (h.at / 128.0 + 0.5);
            if (near >= lines && ! (exact && near == lines && h.at < lines * 128.0)) { ++r.beyond; continue; }
            int at = -1;
            if (exact)
            {
                // (the nearer line first, then the one on its other side; an early note can't be on the first line - nothing is before it)
                const int other = h.at >= near * 128.0 ? near + 1 : near - 1;
                for (int l : { near, other }) if (at < 0 && l >= 0 && l < lines && ! isNote (out[(size_t) l]) && std::abs (h.at - l * 128.0) <= 127.0 && ! (l == 0 && h.at < 0)) at = l;
            }
            else for (int l = std::max (0, near); l < lines && at < 0; ++l) if (! isNote (out[(size_t) l])) at = l;
            if (at < 0) { ++r.crowded; continue; }
            auto& c = out[(size_t) at]; c = h.cell;
            // (a marker stands a hair before its hit: 1 % of a line either way is on the line)
            if (exact) { const int late = (int) std::lround (h.at - at * 128.0); if (std::abs (late) > 1) setLate (c, late); else setLate (c, 0); }
            ++r.hits;
        }
        return r;
    }

    std::vector<int16_t> monoOf (const Instrument& in)
    {
        if (in.dataR.empty()) return in.data;
        std::vector<int16_t> m (in.data.size()); for (size_t i = 0; i < m.size(); ++i) m[i] = (int16_t) ((in.data[i] + (i < in.dataR.size() ? in.dataR[i] : 0)) / 2);
        return m;
    }

    // ---- which drum a slice is: Jamie's breakDrums.h (fitted there to 8,000 made-up breaks). The drums of a break are told apart by each other
    struct Sound { float level = 0, now[4] {}, before[4] {}, attack = 0; HitKind alone = HitKind::Other; };
    constexpr int kFeatures = 14, kUnits = 8;
    constexpr float kIn[kUnits][kFeatures] = {
        { -0.26f, 1.14f, 0.70f, -1.47f, 1.06f, 0.58f, 0.51f, -0.85f, -0.38f, 0.16f, 0.68f, -0.06f, 0.23f, 0.23f },
        { -0.17f, -0.20f, -1.10f, 0.27f, 0.32f, -0.07f, -0.10f, -0.57f, 1.01f, 0.48f, -0.20f, -1.07f, -0.42f, 0.31f },
        { 1.15f, -0.56f, 1.91f, -1.22f, -0.21f, -0.57f, 0.70f, 0.48f, -0.59f, -0.47f, 0.66f, 0.40f, -0.79f, -1.20f },
        { -0.33f, -1.11f, 1.48f, 1.18f, 0.79f, -0.71f, 0.66f, 0.44f, 0.03f, -0.32f, 1.14f, 0.31f, -0.12f, -0.25f },
        { -0.99f, -0.33f, -0.51f, -0.45f, 0.02f, 0.06f, -0.84f, -1.08f, -0.48f, -0.92f, 1.16f, 0.20f, -0.51f, -0.64f },
        { 0.11f, -0.80f, 1.78f, -0.59f, 0.04f, -0.57f, 2.12f, 0.25f, -0.01f, 0.31f, 0.81f, -0.27f, -0.16f, 1.56f },
        { -0.45f, -0.52f, 1.27f, -0.48f, -0.29f, -0.25f, 0.03f, -0.07f, 0.16f, -0.25f, -0.09f, -3.00f, 0.20f, -1.72f },
        { -0.30f, 0.70f, 0.49f, 0.76f, -0.77f, 0.67f, 0.38f, 0.45f, -0.52f, 0.19f, 0.40f, 0.15f, -0.61f, 0.83f } };
    constexpr float kOut[3][kUnits + 1] = {
        { 1.59f, 0.52f, 0.48f, -2.57f, -0.96f, 2.97f, -2.12f, 2.09f, -0.73f },
        { -2.26f, -1.58f, 2.19f, 2.81f, -1.86f, -2.37f, -1.41f, -1.77f, -1.10f },
        { 0.64f, 1.06f, -2.68f, -0.27f, 2.83f, -0.58f, 3.54f, -0.34f, 1.87f } };

    HitKind drumAlone (const int16_t* x, int length, float rate, float& level)
    {
        const int n = std::min (length, (int) (rate * 0.08f));
        const float bass = 1.0f - std::exp (-6.2831853f * 130.0f / rate), body = 1.0f - std::exp (-6.2831853f * 1100.0f / rate);
        float a = 0, b = 0, c = 0, d = 0, low = 0, mid = 0, high = 0, all = 0;
        for (int i = 0; i < n; ++i)
        {
            const float v = x[i] / 32768.0f; a += bass * (v - a); b += bass * (a - b); c += body * (v - c); d += body * (c - d);
            low += b * b; mid += d * d; high += (v - d) * (v - d); all += v * v;
        }
        level = n > 0 ? std::sqrt (all / (float) n) : 0.0f;
        if (n < 200 || level < 0.0008f) return HitKind::Other;
        return low > 0.27f * mid && low > 0.06f * all ? HitKind::Kick : mid < 0.16f * (mid + high) ? HitKind::Hat : HitKind::Snare;
    }
    Sound hear (const int16_t* x, int length, int history, float rate)
    {
        const int n = std::min (length, (int) (rate * 0.08f)), first = (int) (rate * 0.02f), early = std::min (history, first);
        Sound r; if (n < 200) return r;
        float hold[3], a[3] {}, b[3] {}, all = 0; const float edge[3] = { 130.0f, 600.0f, 3000.0f };
        for (int k = 0; k < 3; ++k) hold[k] = 1.0f - std::exp (-6.2831853f * edge[k] / rate);
        for (int i = -early; i < n; ++i)
        {
            const float v = x[i] / 32768.0f; float under = 0, power[4];
            for (int k = 0; k < 3; ++k) { a[k] += hold[k] * (v - a[k]); b[k] += hold[k] * (a[k] - b[k]); power[k] = (b[k] - under) * (b[k] - under); under = b[k]; }
            power[3] = (v - under) * (v - under);
            for (int k = 0; k < 4; ++k) (i < 0 ? r.before : r.now)[k] += power[k];
            if (i >= 0) { all += v * v; if (i < first) r.attack += power[0] + power[1] + power[2] + power[3]; }
        }
        for (int k = 0; k < 4; ++k) { r.now[k] /= (float) n; r.before[k] = early > 0 ? r.before[k] / (float) early : 0.0f; }
        r.attack /= (float) std::max (1, first); r.alone = drumAlone (x, length, rate, r.level); r.level = std::sqrt (all / (float) n);
        return r;
    }
}

int noteForSlice (int slice, int slices) { const int n = kSliceC3 + slice; return n <= (int) kNoteMax ? n : std::max (1, n - std::max (1, slices)); }
int sliceForNote (int note, int slices) { if (note < 1 || note > (int) kNoteMax || slices < 1) return -1; return (((note - kSliceC3) % slices) + slices) % slices; }

const LabLength& labLength (int i)
{
    static const LabLength l[kLabLengths] = { { "SOURCE", 0 }, { "1/32", 0.5 }, { "1/16", 1 }, { "1/8", 2 }, { "1/4", 4 }, { "1/2", 8 }, { "1 BAR", 16 }, { "2 BARS", 32 },
        { "1/32T", 1.0 / 3 }, { "1/16T", 2.0 / 3 }, { "1/8T", 4.0 / 3 }, { "1/4T", 8.0 / 3 }, { "1/2T", 16.0 / 3 }, { "1/32D", 0.75 }, { "1/16D", 1.5 }, { "1/8D", 3 }, { "1/4D", 6 }, { "1/2D", 12 } };
    return l[std::clamp (i, 0, kLabLengths - 1)];
}
const std::array<int, kLabLengths>& labLengthOrder() { static const std::array<int, kLabLengths> o { 0, 1, 8, 13, 2, 9, 14, 3, 10, 15, 4, 11, 16, 5, 12, 17, 6, 7 }; return o; }
int labCycleSamples (float percent) { return (int) std::lround (20.0 + (std::clamp (percent, 1.0f, 100.0f) - 1.0f) / 99.0 * 1980.0); }

// ---------------------------------------------------------------- grooves (Jamie's PatternTools.cpp: in 1/48 of a step there)
namespace
{
    struct Ready { const char* name; int late[4]; int accent[4]; int back, backAccent; };
    const Ready kReady[kReadyGrooves] = {
        { "SWING 54", { 0, 4, 0, 4 }, { 100, 100, 100, 100 }, 0, 100 }, { "SWING 58", { 0, 8, 0, 8 }, { 100, 100, 100, 100 }, 0, 100 },
        { "SWING 62", { 0, 12, 0, 12 }, { 100, 100, 100, 100 }, 0, 100 }, { "SWING 66", { 0, 15, 0, 15 }, { 100, 100, 100, 100 }, 0, 100 },
        { "2-STEP", { 0, 11, 2, 13 }, { 100, 75, 90, 85 }, 0, 110 }, { "LAZY SNARE", { 0, 3, 0, 3 }, { 100, 80, 95, 80 }, 7, 105 },
        { "ROLLER", { 0, 5, 1, 4 }, { 100, 60, 85, 70 }, 0, 110 }, { "DRAG", { 2, 9, 6, 12 }, { 100, 80, 90, 80 }, 9, 100 },
        { "BOUNCE", { 0, 7, 3, 10 }, { 110, 65, 100, 75 }, 2, 115 } };
}
const char* readyGrooveName (int i) { return kReady[std::clamp (i, 0, kReadyGrooves - 1)].name; }
LabGroove readyGroove (int i)
{
    const auto& r = kReady[std::clamp (i, 0, kReadyGrooves - 1)]; LabGroove g; g.heard = 0xFFFF;
    for (int k = 0; k < 16; ++k) { const bool back = k == 4 || k == 12; g.late[(size_t) k] = (uint8_t) std::lround ((back ? r.back : r.late[k % 4]) * 100.0 / 48.0); g.accent[(size_t) k] = (uint8_t) (back ? r.backAccent : r.accent[k % 4]); }
    return g;
}

// ---------------------------------------------------------------- names
const char* labToolName (int t)
{
    static const char* n[kLabTools] = { "CUT UP", "GHOST NOTES", "RANDOM SLICES", "RATCHETS", "SHUFFLE", "GHOST ROLL", "HALF-TIME", "DOUBLE-TIME", "ROTATE", "HUMANISE", "MORPH", "SHIFT TIME" };
    return n[std::clamp (t, 0, kLabTools - 1)];
}
const LabToolAsk& labToolAsk (int t)
{
    static const std::vector<const char*> keep { "NOTHING", "BEAT 1", "BEATS 1, 2 AND 4" }, block { "1 STEP", "2 STEPS", "4 STEPS", "8 STEPS" }, yes { "OFF", "ON" };
    static const LabToolAsk a[kLabTools] = {
        { { "AMOUNT", "REPEATS", "BLOCK SIZE", "KEEP" }, { 0, 0 }, { 100, 100 }, { 60, 20, 1, 1 }, { "%", "%" }, { block, keep } },
        { { "AMOUNT", "LEVEL", "DRAG", "" }, { 0, 5 }, { 100, 100 }, { 40, 35, 0, 0 }, { "%", "%" }, { { "NONE", "A LITTLE", "MORE", "A LOT" }, {} } },
        { { "AMOUNT", "", "CHOOSE", "KEEP" }, { 0, 0 }, { 100, 0 }, { 50, 0, 0, 1 }, { "%", "" }, { { "ANY", "AS PLAYED", "NEAR", "SAME DRUM" }, keep } },
        { { "AMOUNT", "", "MOST HITS", "WHERE" }, { 0, 0 }, { 100, 0 }, { 30, 0, 1, 0 }, { "%", "" }, { { "2", "3", "4", "6" }, { "ALL NOTES", "OFF THE BEAT", "LAST BEAT OF A BAR" } } },
        { { "AMOUNT", "", "KEEP", "" }, { 0, 0 }, { 100, 0 }, { 100, 0, 1, 0 }, { "%", "" }, { keep, {} } },
        { { "FROM", "", "LENGTH", "" }, { 5, 0 }, { 100, 0 }, { 12, 0, 1, 0 }, { "%", "" }, { { "1/2 A BAR", "A QUARTER OF IT", "1 BAR" }, {} } },
        { { "", "", "", "" }, { 0, 0 }, { 0, 0 }, { 0, 0, 0, 0 }, { "", "" }, { {}, {} } },
        { { "", "", "", "" }, { 0, 0 }, { 0, 0 }, { 0, 0, 0, 0 }, { "", "" }, { {}, {} } },
        { { "STEPS", "", "WHAT", "" }, { -16, 0 }, { 16, 0 }, { 2, 0, 0, 0 }, { "", "" }, { { "EVERYTHING", "THE SLICES ONLY", "THE EFFECTS ONLY" }, {} } },
        { { "AMOUNT", "", "TIMING", "VOLUME" }, { 0, 0 }, { 100, 0 }, { 40, 0, 1, 1 }, { "%", "" }, { yes, yes } },
        { { "AMOUNT", "", "INTO", "BLOCK SIZE" }, { 0, 0 }, { 100, 0 }, { 50, 0, 0, 1 }, { "%", "" }, { { "THE BREAK AS PLAYED", "THE TRACK AS IT IS", "A NEW BEAT (STYLE)" }, block } },
        { { "BY", "", "", "" }, { -100, 0 }, { 100, 0 }, { 25, 0, 0, 0 }, { "% OF A STEP", "" }, { {}, {} } } };
    return a[std::clamp (t, 0, kLabTools - 1)];
}
const char* beatStyleName (int i) { i = std::clamp (i, 0, kBeatStyles - 1); return i < kLabStyles ? labStyleName (i) : i < kLabStyles + kRebuilds ? rebuildName (i - kLabStyles) : "GARAGE"; }

// ---------------------------------------------------------------- the state
double labRate (const Instrument& in) { return in.natRate > 0 ? in.natRate : in.rate > 0 ? in.rate : kAmigaC3Rate; }
double labBpm (const Instrument& in, const BreakLabState& s) { return s.bpm > 0 ? s.bpm : s.bars * 240.0 * labRate (in) / std::max<double> (1.0, (double) in.data.size()); }

int labLines (const Instrument& in, const BreakLabState& s) { return std::clamp ((int) std::lround ((double) in.data.size() / labRate (in) * labBpm (in, s) / 15.0), 1, 512); }
BreakLabState labFor (const Instrument& in)
{
    const int len = (int) in.data.size();
    if (in.lab != nullptr && in.lab->length == len && ! in.lab->slices.empty())
    {
        auto s = *in.lab; if (s.kept == in.slices) return s;
        // (sliced somewhere else since: those slices, each with what was done to the one that stood there)
        std::vector<LabSlice> was; was.swap (s.slices);
        for (int p : in.slices) if ((int) s.slices.size() < kLabSlices) { LabSlice n; for (const auto& w : was) if (w.at == p) n = w; n.at = p; s.slices.push_back (n); }
        if (s.slices.empty()) s.slices.push_back ({}); s.slices[0].at = 0; s.kept = in.slices; return s;
    }
    BreakLabState s; s.length = len; s.kept = in.slices;
    for (int t = 0; t < kLabTools; ++t) for (int k = 0; k < 4; ++k) s.ask[(size_t) t][(size_t) k] = labToolAsk (t).start[k];
    s.keepPitch = in.stretchMode > 0;
    // (its bars: as BEAT SYNC has them, else what gives a tempo a break is played at)
    if (in.syncLines == 16 || in.syncLines == 32 || in.syncLines == 64) s.bars = in.syncLines / 16;
    else if (len > 0) { double best = 1e9; for (int b : { 1, 2, 4 }) { const double off = std::abs (std::log2 (b * 240.0 * labRate (in) / len / 160.0)); if (off < best) { best = off; s.bars = b; } } }
    s.patternBars = std::max (2, s.bars);
    if (in.numSlices() > 0) { for (int p : in.slices) if ((int) s.slices.size() < kLabSlices) { LabSlice n; n.at = p; s.slices.push_back (n); } s.slices[0].at = 0; }
    else labDetect (in, s);
    return s;
}

// ---------------------------------------------------------------- slices
std::vector<HitKind> hearHits (const Instrument& in, const std::vector<int>& points)
{
    std::vector<HitKind> out; if (points.empty() || in.data.empty()) return out;
    const auto x = monoOf (in); const int len = (int) x.size(); const float rate = (float) labRate (in); std::vector<Sound> s;
    for (size_t i = 0; i < points.size(); ++i) { const int a = std::clamp (points[i], 0, len), b = i + 1 < points.size() ? std::clamp (points[i + 1], a, len) : len; s.push_back (hear (x.data() + a, b - a, a, rate)); }
    float most[4] {}; for (const auto& d : s) for (int b = 0; b < 4; ++b) most[b] = std::max (most[b], d.now[b]);
    for (const auto& d : s)
    {
        if (d.level < 0.0008f) { out.push_back (HitKind::Other); continue; }
        if (s.size() < 4) { out.push_back (d.alone); continue; }   // (nothing to compare with)
        auto db = [] (float a, float b) { return std::clamp (10.0f * std::log10 ((a + 1e-9f) / (b + 1e-9f)), -30.0f, 30.0f) * 0.1f; };
        const float all = d.now[0] + d.now[1] + d.now[2] + d.now[3]; float f[kFeatures]; f[0] = 1.0f;
        for (int b = 0; b < 4; ++b) { f[1 + b] = db (d.now[b], all); f[5 + b] = db (d.now[b], most[b]); f[9 + b] = std::min (1.5f, db (d.now[b], d.before[b])); }
        f[13] = db (d.attack, all);
        float unit[kUnits] {}, best = 0; int kind = 0;
        for (int u = 0; u < kUnits; ++u) { for (int j = 0; j < kFeatures; ++j) unit[u] += kIn[u][j] * f[j]; unit[u] = std::tanh (unit[u]); }
        for (int k = 0; k < 3; ++k) { float sum = kOut[k][kUnits]; for (int j = 0; j < kUnits; ++j) sum += kOut[k][j] * unit[j]; if (k == 0 || sum > best) { best = sum; kind = k; } }
        out.push_back (kind == 0 ? HitKind::Kick : kind == 1 ? HitKind::Snare : HitKind::Hat);
    }
    return out;
}
std::vector<HitKind> labKinds (const Instrument& in, const BreakLabState& s)
{
    auto k = hearHits (in, s.points()); k.resize (s.slices.size(), HitKind::Other);
    for (size_t i = 0; i < k.size(); ++i) if (s.slices[i].kind >= 0) k[i] = (HitKind) std::min (s.slices[i].kind, 3);
    return k;
}

int labZero (const Instrument& in, int at, int reach)
{
    const auto& d = in.data; const int n = (int) d.size(); at = std::clamp (at, 0, std::max (0, n - 1)); if (n < 3) return at;
    if (reach <= 0) reach = std::max (4, (int) (labRate (in) * 0.005));
    auto cross = [&] (int i) { return i > 0 && i < n && (d[(size_t) i] >= 0) != (d[(size_t) i - 1] >= 0); };
    for (int k = 0; k <= reach; ++k) { if (cross (at - k)) return at - k; if (cross (at + k)) return at + k; }
    return at;
}

namespace
{
    // the preview's notes go on playing the slices they played: `to` says where each went (-1: gone, its notes with it)
    void renumber (BreakLabState& s, int was, const std::vector<int>& to)
    {
        const int now = (int) s.slices.size();
        for (auto* p : { &s.pattern, &s.before }) for (auto& c : *p) if (const int k = isNote (c) ? sliceForNote (c.note, was) : -1; k >= 0 && k < (int) to.size()) { if (to[(size_t) k] < 0) c = Cell {}; else c.note = (uint8_t) noteForSlice (to[(size_t) k], now); }
    }
}

LabCut labDetect (const Instrument& in, BreakLabState& s)
{
    LabCut r; const int len = (int) in.data.size(); if (len < 2) return r;
    std::vector<int> found = s.cut > 0 ? evenSlices (len, std::clamp (s.cut, 2, kLabSlices)) : detectSlices (in.data, in.dataR, in.rate > 0 ? in.rate : kAmigaC3Rate, (float) std::clamp (s.sens, 1, 100) / 100.0f, kLabSlices);
    if (found.size() < 2 && s.cut == 0) found = evenSlices (len, 16);
    const auto was = s.slices; std::vector<LabSlice> now; const int gap = s.cut > 0 ? len / std::max (2, s.cut) / 2 : std::max (8, (int) (labRate (in) * 0.015));
    for (const auto& w : was) if (w.lock) { now.push_back (w); ++r.locked; }
    for (int p : found)
    {
        bool near = false; for (const auto& l : now) near = near || (l.lock && std::abs (l.at - p) < gap && p != 0);
        if (near || (int) now.size() >= kLabSlices) { ++r.leftOut; continue; }
        if (p == 0 && std::any_of (now.begin(), now.end(), [] (const LabSlice& l) { return l.at == 0; })) continue;
        LabSlice n; for (const auto& w : was) if (w.at == p) n = w; n.at = p; now.push_back (n);   // (the same place as before keeps what was done to it)
    }
    std::sort (now.begin(), now.end(), [] (const LabSlice& a, const LabSlice& b) { return a.at < b.at; });
    if (now.empty() || now[0].at != 0) now.insert (now.begin(), LabSlice {}); if ((int) now.size() > kLabSlices) now.resize (kLabSlices);
    std::vector<int> to; for (const auto& w : was) { int at = 0; for (size_t k = 0; k < now.size(); ++k) if (std::abs (now[k].at - w.at) < std::abs (now[(size_t) at].at - w.at)) at = (int) k; to.push_back (at); }
    s.slices = now; if (! was.empty()) renumber (s, (int) was.size(), to); r.slices = (int) now.size(); return r;
}
int labAdd (const Instrument& in, BreakLabState& s, int at)
{
    const int len = (int) in.data.size(), least = std::max (8, (int) (labRate (in) * 0.002)); if ((int) s.slices.size() >= kLabSlices || len < 2) return -1;
    at = labZero (in, at); int k = 0; while (k < (int) s.slices.size() && s.slices[(size_t) k].at < at) ++k;
    if (k == 0 || at - s.slices[(size_t) k - 1].at < least || (k < (int) s.slices.size() ? s.slices[(size_t) k].at : len) - at < least) return -1;
    std::vector<int> to; for (int i = 0; i < (int) s.slices.size(); ++i) to.push_back (i < k ? i : i + 1);
    LabSlice n; n.at = at; s.slices.insert (s.slices.begin() + k, n); renumber (s, (int) to.size(), to); return k;
}
bool labRemove (const Instrument&, BreakLabState& s, int i)
{
    if (i <= 0 || i >= (int) s.slices.size() || s.slices[(size_t) i].lock) return false;
    std::vector<int> to; for (int k = 0; k < (int) s.slices.size(); ++k) to.push_back (k < i ? k : k - 1);   // (its notes play the slice it is part of again)
    s.slices.erase (s.slices.begin() + i); renumber (s, (int) to.size(), to); return true;
}
bool labMove (const Instrument& in, BreakLabState& s, int i, int at)
{
    if (i <= 0 || i >= (int) s.slices.size() || s.slices[(size_t) i].lock) return false;
    const int least = std::max (8, (int) (labRate (in) * 0.002)), lo = s.slices[(size_t) i - 1].at + least, hi = (i + 1 < (int) s.slices.size() ? s.slices[(size_t) i + 1].at : (int) in.data.size()) - least;
    if (lo > hi) return false; at = std::clamp (at, lo, hi); if (at == s.slices[(size_t) i].at) return false; s.slices[(size_t) i].at = at; return true;
}

// ---------------------------------------------------------------- the sound
namespace
{
    using Chan = std::vector<std::vector<float>>;
    LabStretch labStretch (const LabSlice& h, int samples, double rate, double bpm)
    {
        LabStretch r; r.asked = h.length > 0 && bpm > 0 ? 100.0 * labLength (h.length).steps * 15.0 * rate / (bpm * (double) std::max (1, samples)) : (double) h.stretch; r.used = std::clamp (r.asked, 25.0, 2000.0); return r;
    }
    // one hit, as its settings have it: stretch or pitch, backwards, filter, bits, decay, attack, level. In 16-bit steps, as the samplers
    // most: only that much of it from its start is wanted (0: all), and only that much is made. Returns how long the whole would be
    size_t shape (Chan& x, const LabSlice& h, const BreakLabState& s, double rate, double bpm, size_t most)
    {
        const size_t n = x[0].size(); if (n < 2) return n; size_t whole = n; auto part = [&] { return most > 0 ? std::min (most, whole) : whole; }; auto from = [&] { return h.reverse ? whole - part() : (size_t) 0; };   // (backwards: its end comes first)
        const double percent = labStretch (h, (int) n, rate, bpm).used;
        const bool grains = (h.length > 0 && bpm > 0) || h.stretch != 100.0f; (void) s;
        if (grains && n >= 32)
        {
            StretchSettings set; set.mode = StretchSettings::Mode::Akaizer; set.timeFactor = percent / 100.0; set.semitones = h.pitch; set.cycleLength = labCycleSamples (h.cycle); set.sampleRate = rate; set.stereoQuirk = false;
            whole = std::max<size_t> (1, (size_t) std::llround ((double) n * percent / 100.0)); set.first = from(); set.count = part(); x = cyclicStretch (x, set); for (auto& c : x) c.resize (part(), 0.0f);
        }
        else if (h.pitch != 0)
        {
            const double r = std::pow (2.0, h.pitch / 12.0); whole = std::max<size_t> (1, (size_t) std::llround ((double) n / r)); const size_t want = part(), at0 = from();
            for (auto& c : x)
            {
                std::vector<float> y (want); auto at = [&] (int64_t k) { return c[(size_t) std::clamp<int64_t> (k, 0, (int64_t) n - 1)]; };
                for (size_t i = 0; i < want; ++i) { const double p = (double) (i + at0) * r; const auto k = (int64_t) p; const float f = (float) (p - (double) k), a = at (k - 1), b = at (k), d = at (k + 1), e = at (k + 2); y[i] = ((0.5f * (e - a) + 1.5f * (b - d)) * f + (a - 2.5f * b + 2.0f * d - 0.5f * e)) * f * f + 0.5f * (d - a) * f + b; }
                c.swap (y);
            }
        }
        else if (part() < whole) for (auto& c : x) c = std::vector<float> (c.begin() + (std::ptrdiff_t) from(), c.begin() + (std::ptrdiff_t) (from() + part()));
        const size_t m = x[0].size(); const float level = std::pow (10.0f, h.gain * 0.05f), attack = h.attack * 0.001f * (float) rate, falling = h.decay >= 100.0f ? 1.0f : std::exp (-0.09f * (100.0f - h.decay) / (float) whole);
        const float fc = h.filter < 0 ? 18000.0f * std::pow (80.0f / 18000.0f, -(float) h.filter * 0.01f) : 30.0f * std::pow (8000.0f / 30.0f, (float) h.filter * 0.01f);
        const float g = std::tan (3.14159265f * std::min (fc, (float) rate * 0.45f) / (float) rate), k = 1.2f, a1 = 1.0f / (1.0f + g * (g + k)), grid = (float) (1 << (16 - std::clamp (h.bits, 1, 16))) / 32768.0f;
        for (auto& c : x)
        {
            if (h.reverse) std::reverse (c.begin(), c.end());
            float low = 0, band = 0, fall = 1;
            for (size_t i = 0; i < m; ++i)
            {
                float v = c[i];
                if (h.filter != 0) { const float v1 = a1 * (band + g * (v - low)), v2 = low + g * v1; band = 2 * v1 - band; low = 2 * v2 - low; v = h.filter < 0 ? v2 : v - k * v1 - v2; }   // (12 dB an octave)
                if (h.bits < 16) v = std::floor (v / grid + 0.5f) * grid;
                v *= level * fall; fall *= falling; if ((float) i < attack) v *= ((float) i + 1.0f) / (attack + 1.0f);
                c[i] = v;
            }
        }
        return whole;
    }
    void fadeEnd (Chan& x, size_t n, size_t fade) { fade = std::min (fade, n / 2); for (auto& c : x) for (size_t i = 0; i < fade; ++i) c[n - fade + i] *= (float) (fade - i) / (float) (fade + 1); }

    // the layer's hits: one without slices is one drum, for any hit
    struct LayerHits
    {
        std::vector<std::pair<int, int>> range; std::vector<HitKind> kind; bool any = false;
        explicit LayerHits (const Instrument& in)
        {
            if (in.numSlices() < 2) { range.push_back ({ 0, (int) in.data.size() }); kind.push_back (HitKind::Other); any = true; return; }
            std::vector<int> p = in.slices; const bool own = in.lab != nullptr && in.lab->length == (int) in.data.size() && in.lab->points() == p; kind = own ? labKinds (in, *in.lab) : hearHits (in, p);
            for (int i = 0; i < in.numSlices(); ++i) { int a = 0, b = 0; if (! in.sliceRange (i, a, b)) { a = b = 0; } range.push_back ({ a, b }); }
        }
        int pick (HitKind k, int nth) const { std::vector<int> f; for (size_t i = 0; i < range.size(); ++i) if ((any || kind[i] == k) && range[i].second > range[i].first) f.push_back ((int) i); return f.empty() ? -1 : f[(size_t) nth % f.size()]; }
    };
}

LabStretch labStretch (const Instrument& in, const BreakLabState& s, int i)
{
    if (i < 0 || i >= (int) s.slices.size()) return {}; const int b = i + 1 < (int) s.slices.size() ? s.slices[(size_t) i + 1].at : (int) in.data.size(); return labStretch (s.slices[(size_t) i], b - s.slices[(size_t) i].at, labRate (in), labBpm (in, s));
}
double labSeconds (const Instrument& in, const BreakLabState& s)
{
    double n = 0; for (int i = 0; i < (int) s.slices.size(); ++i)
    {
        const auto& h = s.slices[(size_t) i]; const double room = (i + 1 < (int) s.slices.size() ? s.slices[(size_t) i + 1].at : (int) in.data.size()) - h.at;
        n += s.keepTime ? room : h.length > 0 || h.stretch != 100.0f ? room * labStretch (in, s, i).used / 100.0 : room / std::pow (2.0, h.pitch / 12.0);
    }
    return n / labRate (in);
}
double labMostSeconds (const Instrument& in) { return std::max (600.0, (double) in.data.size() / labRate (in)); }
LabAudio labRender (const Instrument& in, const BreakLabState& s, int only, const Instrument* layer, const std::atomic<bool>* stop)
{
    LabAudio out; out.rate = labRate (in); if (only < 0 && labSeconds (in, s) > labMostSeconds (in) * 1.001) { out.tooLong = true; return out; } const int len = (int) in.data.size(), n = (int) s.slices.size(); if (len < 1 || n < 1) return out;
    // (one slice by itself is held to the same limit: it was not, until 2 Jan 2027)
    if (only >= 0 && only < n) { const double own = (double) ((only + 1 < n ? s.slices[(size_t) only + 1].at : len) - s.slices[(size_t) only].at) * labStretch (in, s, only).used / 100.0 / out.rate; if (own > labMostSeconds (in) * 1.001) { out.tooLong = true; return out; } }
    const size_t chans = in.dataR.empty() ? 1 : 2; const double bpm = labBpm (in, s); const size_t fade = (size_t) std::max (0.0, s.crossfade * 0.001 * out.rate);
    std::unique_ptr<LayerHits> lay; std::vector<HitKind> kinds; if (layer != nullptr && layer->hasData()) { lay = std::make_unique<LayerHits> (*layer); kinds = labKinds (in, s); }
    const bool stereo = chans == 2 || (layer != nullptr && ! layer->dataR.empty()); Chan all (stereo ? 2 : 1); int seen[4] {};
    for (int i = 0; i < n; ++i)
    {
        const int a = std::clamp (s.slices[(size_t) i].at, 0, len), b = i + 1 < n ? std::clamp (s.slices[(size_t) i + 1].at, a, len) : len; const auto& h = s.slices[(size_t) i];
        const int nth = lay != nullptr ? seen[(int) kinds[(size_t) i]]++ : 0; if (only >= 0 && i != only) continue; if (stop != nullptr && stop->load()) return {};
        Chan x (chans); for (size_t c = 0; c < chans; ++c) { const auto& d = c ? in.dataR : in.data; for (int k = a; k < b; ++k) x[c].push_back (k < (int) d.size() ? d[(size_t) k] / 32768.0f : 0.0f); }
        const size_t room = (size_t) (b - a);
        if (! h.plain())
        {
            const bool longer = shape (x, h, s, out.rate, bpm, s.keepTime && only < 0 ? room : 0) > room;
            if (s.keepTime && only < 0) { for (auto& c : x) c.resize (room, 0.0f); if (longer && fade == 0) fadeEnd (x, room, (size_t) (out.rate * 0.0005)); }   // (cut off: never a bare step)
            if (! x[0].empty()) fadeEnd (x, x[0].size(), fade);
        }
        else if (i + 1 < n && ! s.slices[(size_t) i + 1].plain()) fadeEnd (x, room, fade);   // (where neither side of a join was changed the break is as recorded, sample for sample)
        if (stereo && x.size() == 1) x.push_back (x[0]);
        if (lay != nullptr && s.layerKinds[(size_t) kinds[(size_t) i]]) if (const int pick = lay->pick (kinds[(size_t) i], nth); pick >= 0)
        {
            const auto [la, lb] = lay->range[(size_t) pick]; const double speed = labRate (*layer) / out.rate; const float gain = std::pow (10.0f, s.layerLevel * 0.05f);
            size_t frames = (size_t) ((lb - la) / speed); if (only < 0 || ! h.plain()) frames = std::min (frames, x[0].size()); else { frames = std::min<size_t> (frames, (size_t) (out.rate * 4)); for (auto& c : x) c.resize (std::max (c.size(), frames), 0.0f); }
            const size_t in8 = std::min<size_t> (8, frames / 2), outN = std::min<size_t> ((size_t) (out.rate * 0.003), frames / 2);
            for (size_t c = 0; c < x.size(); ++c)
            {
                const auto& d = c == 1 && ! layer->dataR.empty() ? layer->dataR : layer->data; auto at = [&] (int64_t k) { return k < la || k >= lb || k >= (int64_t) d.size() ? 0.0f : d[(size_t) k] / 32768.0f; };
                for (size_t k = 0; k < frames; ++k)
                {
                    const double p = la + (double) k * speed; const auto q = (int64_t) p; const float f = (float) (p - (double) q), a0 = at (q - 1), b0 = at (q), c0 = at (q + 1), d0 = at (q + 2);
                    float v = b0 + 0.5f * f * (c0 - a0 + f * (2 * a0 - 5 * b0 + 4 * c0 - d0 + f * (3 * (b0 - c0) + d0 - a0))), g = gain;
                    if (k < in8) g *= (float) (k + 1) / (float) (in8 + 1); if (frames - k <= outN) g *= (float) (frames - k) / (float) (outN + 1); x[c][k] += v * g;
                }
            }
        }
        out.points.push_back ((int) all[0].size()); for (size_t c = 0; c < all.size(); ++c) all[c].insert (all[c].end(), x[c].begin(), x[c].end());
    }
    for (const auto& c : all) for (float v : c) out.peak = std::max (out.peak, std::abs (v));
    out.left = std::move (all[0]); if (stereo) out.right = std::move (all[1]); return out;
}

Instrument labInstrument (const Instrument& in, const BreakLabState& s, const Instrument* layer, float& loweredDb, const std::atomic<bool>* stop, const BreakLayers* bake)
{
    auto a = labRender (in, s, -1, layer, stop); if (a.left.empty()) return {}; if (bake != nullptr) { addLayers (a, *bake, labKinds (in, s), false, stop); if (stop != nullptr && stop->load()) return {}; } Instrument m = in; m.lab.reset(); m.layers.reset(); const float most = 32767.0f / 32768.0f, turn = a.peak > most ? most / a.peak : 1.0f; loweredDb = turn < 1.0f ? 20.0f * std::log10 (turn) : 0.0f;
    auto to16 = [&] (const std::vector<float>& x) { std::vector<int16_t> d (x.size()); for (size_t i = 0; i < x.size(); ++i) d[i] = (int16_t) pcm ((double) x[i] * turn * 32768.0); return d; };
    m.data = to16 (a.left); m.dataR = a.right.empty() ? std::vector<int16_t> {} : to16 (a.right); m.slices = a.points; m.sliceKeys = true; m.sliceThru = false;
    m.playStart = m.playEnd = m.loopStart = m.loopLength = 0; m.pingPong = false; m.stretchMode = 0; m.stretchSemis = 0; m.stretchSrc = {}; m.phrases.clear(); m.sourcePath.clear(); m.sourceRel.clear(); m.layerFrom = m.layerTrack = -1;
    m.rate = m.natRate = a.rate;
    m.syncLines = s.fit ? std::clamp ((int) std::lround ((double) a.left.size() / a.rate * labBpm (in, s) / 15.0), 1, 512) : 0; m.stretchMode = s.fit && s.keepPitch ? 1 : 0;
    if (bake == nullptr && in.layers != nullptr) { auto l = *in.layers; l.hits = layerHits (m, m.slices, labKinds (in, s)); setLayers (m, l); }
    return m;
}

// ---------------------------------------------------------------- the pattern
LabPlaced labAsPlayed (const Instrument& in, BreakLabState& s)
{
    s.patternBars = std::max (s.patternBars, s.bars); const int lines = s.patternLines(), n = (int) s.slices.size(); const double perSample = labBpm (in, s) / (15.0 * labRate (in)) * 128.0;
    const int source = std::max (1, (int) std::lround ((double) in.data.size() * perSample / 128.0)); std::vector<Hit> hits;
    for (int from = 0; from < lines; from += source) for (int i = 0; i < n; ++i) { Cell c; c.note = (uint8_t) noteForSlice (i, n); c.instr = 1; hits.push_back ({ from * 128.0 + s.slices[(size_t) i].at * perSample, c }); }
    const auto r = placeHits (s.pattern, lines, hits, s.exact); s.patternMade = true; return r;
}

namespace
{
    void intoBlock (Block& b, const BreakLabState& s) { b.lines = s.patternLines(); for (int l = 0; l < kLabLines; ++l) b.at (l, 0) = s.pattern[(size_t) l]; }
    void fromBlock (BreakLabState& s, const Block& b, int from = 0, int to = kLabLines) { for (int l = from; l < std::min (to, s.patternLines()); ++l) s.pattern[(size_t) l] = b.at (l, 0); s.patternMade = true; }
    // GARAGE: two bars of Jamie's breakDrums.h
    LabReport beat (Block& b, const BreakLabState& s, const std::vector<HitKind>& kinds, uint32_t seed)
    {
        const int lines = s.patternLines();
        if (s.style < kLabStyles) return breakLab (b, 0, 0, kinds, lines, s.patternBars, s.style, s.wild, seed);
        LabReport rep;
        if (s.style < kLabStyles + kRebuilds) rep.notes = rebuild (b, 0, 0, kinds, lines, s.patternBars, rebuildTemplate (s.style - kLabStyles), (int) (seed % 4));
        else
        {
            static const char* two[2] = { "K..HS.GH.HK.S.HG", "K.GHS..HK.KGS.HG" }; Block odd; odd.lines = lines;
            rep.notes = rebuild (b, 0, 0, kinds, lines, s.patternBars, two[0], (int) (seed % 4)); rebuild (odd, 0, 0, kinds, lines, s.patternBars, two[1], (int) (seed / 4 % 4));
            for (int l = 0; l < lines; ++l) if (l / 16 % 2 == 1) b.at (l, 0) = odd.at (l, 0);
            rep.notes = 0; for (int l = 0; l < lines; ++l) rep.notes += isNote (b.at (l, 0));
        }
        return rep;
    }
}
LabReport labWriteBeat (BreakLabState& s, const std::vector<HitKind>& k, uint32_t seed) { Block b; b.lines = s.patternLines(); const auto r = beat (b, s, k, seed); fromBlock (s, b); return r; }
LabReport labMutate (BreakLabState& s, const std::vector<HitKind>& k, uint32_t seed) { Block b; intoBlock (b, s); const auto r = mutateBreak (b, 0, 0, k, b.lines, s.patternBars, s.style < kLabStyles ? s.style : 0, s.wild, seed); fromBlock (s, b); return r; }
LabReport labRerollBar (BreakLabState& s, const std::vector<HitKind>& k, int bar, uint32_t seed)
{
    bar = std::clamp (bar, 0, s.patternBars - 1); Block b; intoBlock (b, s); LabReport r;
    if (s.style < kLabStyles) r = rerollBar (b, 0, 0, k, b.lines, s.patternBars, bar, s.style, s.wild, seed);
    else { Block f; f.lines = b.lines; beat (f, s, k, seed); for (int l = bar * 16; l < bar * 16 + 16; ++l) { b.at (l, 0) = f.at (l, 0); r.notes += isNote (b.at (l, 0)); } }
    fromBlock (s, b); return r;
}

LabChange labApplyGroove (Cell* first, int stride, int lines, const LabGroove& g, int amount, bool timing, bool volume)
{
    LabChange r; if (amount <= 0 || (! timing && ! volume)) return r;
    for (int l = 0; l < lines; ++l)
    {
        Cell& c = first[(size_t) l * (size_t) stride]; if (! isNote (c) || delayed (c)) continue; const Cell was = c; bool room = true;
        if (timing)
        {
            const int now = lateOf (c), want = (int) std::lround (now + (g.late[(size_t) l % 16] * 1.28 - now) * amount / 100.0);
            if (want != now) { if (now != 0) ++r.timed; room = setLate (c, want) && room; }
        }
        if (volume && g.accent[(size_t) l % 16] != 100) { const int now = volumeOf (c), want = (int) std::lround (now * (1.0 + (g.accent[(size_t) l % 16] - 100) * amount / 10000.0)); if (want != now) room = setVolume (c, want) && room; }
        if (! room) ++r.noRoom; if (! (c == was)) ++r.notes;
    }
    return r;
}

bool labTakeGroove (const Instrument& in, BreakLabState& s)
{
    // how much later than the grid each 1/16 of a bar is played, and how loud, as a mean over its bars. The whole groove stands on its earliest 1/16: the feel is in the differences
    const auto hits = detectSlices (in.data, in.dataR, in.rate > 0 ? in.rate : kAmigaC3Rate, (float) std::clamp (s.sens, 1, 100) / 100.0f, 256); const auto x = monoOf (in);
    const double perSample = labBpm (in, s) / (15.0 * labRate (in)); double sum[16] {}, weight[16] {}, loud[16] {}, allLoud = 0; int count = 0; const int look = std::max (16, (int) (labRate (in) * 0.03)); if (perSample <= 0) return false;
    for (int p : hits)
    {
        int peak = 0; for (int k = p; k < std::min ((int) x.size(), p + look); ++k) peak = std::max (peak, std::abs ((int) x[(size_t) k])); if (peak < 300) continue;
        const double at = p * perSample; const int line = (int) std::floor (at + 0.5); const double off = at - line; if (std::abs (off) > 0.4) continue;   // (further away it is a 1/32 or a triplet, not feel)
        const double w = peak / 32768.0; sum[line % 16] += off * w; weight[line % 16] += w; loud[line % 16] += 1; allLoud += w; ++count;
    }
    if (count < 4) return false;
    LabGroove g; double kind[2] {}, kinds[2] {}, earliest = 1.0, kindLoud[2] {}; int heardN = 0; double meanLoud = 0; g.heard = 0;
    for (int k = 0; k < 16; ++k) if (weight[k] > 0) { g.heard |= (uint16_t) (1u << k); sum[k] /= weight[k]; loud[k] = weight[k] / loud[k]; kind[k & 1] += sum[k]; kindLoud[k & 1] += loud[k]; kinds[k & 1] += 1; earliest = std::min (earliest, sum[k]); meanLoud += loud[k]; ++heardN; }
    meanLoud /= heardN;
    for (int k = 0; k < 16; ++k)
    {
        const bool h = (g.heard >> k) & 1; const double late = (h ? sum[k] : kinds[k & 1] > 0 ? kind[k & 1] / kinds[k & 1] : earliest) - earliest, l = h ? loud[k] : kinds[k & 1] > 0 ? kindLoud[k & 1] / kinds[k & 1] : meanLoud;
        const int pc = (int) std::lround (late * 100); g.late[(size_t) k] = (uint8_t) (pc <= 2 ? 0 : std::min (pc, 99)); g.accent[(size_t) k] = (uint8_t) std::clamp ((int) std::lround (l / meanLoud * 100), 20, 160);   // (2 %: the finder's own step)
    }
    s.groove = g; s.grooveTaken = true; return true;
}

LabChange labApplyTool (BreakLabState& s, const std::vector<HitKind>& kinds, int ticks, uint32_t take, const std::array<Cell, kLabLines>* other)
{
    LabChange r; const int L = s.patternLines(), ns = (int) s.slices.size(); const auto from = s.pattern; auto to = from; const auto& ask = s.ask[(size_t) std::clamp (s.tool, 0, kLabTools - 1)]; const int amount = ask[0]; Dice dice (take);
    auto viaBlock = [&] (auto&& f) { Block b; intoBlock (b, s); f (b); for (int l = 0; l < L; ++l) to[(size_t) l] = b.at (l, 0); };
    auto sliceAt = [&] (const Cell& c) { return sliceForNote (c.note, ns); };
    switch ((LabTool) std::clamp (s.tool, 0, kLabTools - 1))
    {
        case LabTool::CutUp:   // blocks change places; now and then one says again what was just played
        {
            const int block = 1 << std::clamp (ask[2], 0, 3), blocks = L / block; int before = 0;
            for (int k = 0; k < blocks; ++k)
            {
                const int chance = dice.below (100), pick = dice.below (blocks - 1), again = dice.below (100), a = k * block; bool stays = chance >= amount; for (int i = a; i < a + block && ! stays; ++i) stays = held (i, ask[3]);
                const int source = stays ? k : k > 0 && again < ask[1] ? before : pick + (pick >= k ? 1 : 0); before = source; if (source != k) for (int i = 0; i < block; ++i) to[(size_t) (a + i)] = from[(size_t) (source * block + i)];
            }
            break;
        }
        case LabTool::GhostNotes:   // quiet copies of a hit beside it, mostly between the 1/8s, hardly ever on the beat
            for (int i = 0; i < L; ++i)
            {
                const int chance = dice.below (100), side = dice.below (3), softer = dice.below (26), drag = dice.below (ask[2] * 13 + 1); if (! from[(size_t) i].isEmpty() || chance * 100 >= amount * (i % 2 ? 100 : i % 4 ? 45 : 12)) continue;
                const Cell* hit = nullptr; for (int k = 0; k < 4 && hit == nullptr; ++k) { const int at = i + ((k % 2 == 0) == (side < 2) ? -1 : 1) * (1 + k / 2); if (at >= 0 && at < L && isNote (from[(size_t) at])) hit = &from[(size_t) at]; }
                if (hit == nullptr) continue; Cell c; c.note = hit->note; c.instr = hit->instr; setVolume (c, std::max (1, volumeOf (*hit) * ask[1] * (100 - softer) / 10000)); setLate (c, drag); to[(size_t) i] = c;
            }
            break;
        case LabTool::RandomSlices:
        {
            std::vector<int> played; for (int i = 0; i < L; ++i) if (isNote (from[(size_t) i])) played.push_back (sliceAt (from[(size_t) i]));
            for (int i = 0; i < L; ++i)
            {
                const int chance = dice.below (100), any = dice.below (5040), one = dice.below (5), two = dice.below (5); auto& c = to[(size_t) i]; if (! isNote (c) || chance >= amount || held (i, ask[3]) || ns < 2) continue;
                int k = any % ns; const int now = sliceAt (c);
                if (ask[2] == 1) k = played[(size_t) any % played.size()];   // (the more often it is played, the likelier)
                else if (ask[2] == 2) { const int by = one + two == 4 ? (any & 1 ? 1 : -1) : one + two - 4; k = ((now + by) % ns + ns) % ns; }
                else if (ask[2] == 3 && now < (int) kinds.size()) { std::vector<int> same; for (int q = 0; q < (int) kinds.size(); ++q) if (kinds[(size_t) q] == kinds[(size_t) now]) same.push_back (q); if (! same.empty()) k = same[(size_t) any % same.size()]; }
                c.note = (uint8_t) noteForSlice (k, ns);
            }
            break;
        }
        case LabTool::Ratchets:   // single notes become rolls of a line
        {
            static const int hits[] = { 2, 3, 4, 6 };
            for (int i = 0; i < L; ++i)
            {
                const int chance = dice.below (100), rate = dice.below (60) % (std::clamp (ask[2], 0, 3) + 1); auto& c = to[(size_t) i]; uint8_t p = 0;
                if (! isNote (c) || chance >= amount || ! (ask[3] == 0 || (ask[3] == 1 ? i % 4 != 0 : i % 16 >= 12)) || c.has (kR, p)) continue;
                if (! setCmd (c, kR, (uint8_t) (std::clamp ((int) std::lround ((double) ticks / hits[rate]), 1, 15) << 4))) ++r.noRoom;
            }
            break;
        }
        case LabTool::Shuffle:   // the rhythm stays, which slice plays changes
        {
            std::vector<int> at; for (int i = 0; i < L; ++i) { const int chance = dice.below (100); if (isNote (from[(size_t) i]) && chance < amount && ! held (i, ask[2])) at.push_back (i); }
            for (int k = (int) at.size() - 1; k > 0; --k) std::swap (to[(size_t) at[(size_t) k]].note, to[(size_t) at[(size_t) dice.below (k + 1)]].note);
            break;
        }
        case LabTool::GhostRoll:
        {
            const int n = ask[2] == 0 ? 8 : ask[2] == 1 ? std::max (2, L / 4) : 16, a = L - n; auto of = [&] (HitKind k) { const int q = sliceOfKind (kinds, k, 0); return q >= 0 ? q : 0; };
            for (int i = a; i < L; ++i) { Cell c; c.instr = 1; c.note = (uint8_t) noteForSlice (of (i == a ? HitKind::Kick : HitKind::Snare), ns); if (i > a) setVolume (c, (int) std::lround (64.0 * (amount + (100.0 - amount) * (i - a) / std::max (1, n - 1)) / 100.0)); to[(size_t) i] = c; }
            break;
        }
        case LabTool::HalfTime:   viaBlock ([&] (Block& b) { halfTime (b, 0, L); }); break;
        case LabTool::DoubleTime: viaBlock ([&] (Block& b) { doubleTime (b, 0, L); }); break;
        case LabTool::Rotate:
            for (int i = 0; i < L; ++i)
            {
                const Cell& a = from[(size_t) i]; Cell& d = to[(size_t) (((i + amount) % L + L) % L)];
                if (ask[2] != 2) { d.note = a.note; d.instr = a.instr; } if (ask[2] != 1) { d.cmd = a.cmd; d.param = a.param; d.cmd2 = a.cmd2; d.param2 = a.param2; }
            }
            break;
        case LabTool::Humanise:
            for (int i = 0; i < L; ++i)
            {
                const int time = dice.below (2001) - 1000, loud = dice.below (2001) - 1000; auto& c = to[(size_t) i]; if (! isNote (c) || delayed (c)) continue; bool room = true;
                if (ask[2] != 0) { const int now = lateOf (c), by = time * amount * 24 / 100000; if (by != 0) room = setLate (c, i == 0 ? std::abs (now + by) : now + by); }   // (a fifth of a line at most; nothing is earlier than the first line)
                if (ask[3] != 0) { const int now = volumeOf (c), by = (now == 64 ? -std::abs (loud) : loud) * amount * 20 / 100000; if (by != 0) room = setVolume (c, now + by) && room; }
                if (! room) ++r.noRoom;
            }
            break;
        case LabTool::Morph:
            if (other != nullptr) { const int block = 1 << std::clamp (ask[3], 0, 3); for (int a = 0; a < L; a += block) if (dice.below (100) < amount) for (int i = a; i < std::min (L, a + block); ++i) to[(size_t) i] = (*other)[(size_t) i]; }
            break;
        default:   // SHIFT TIME: every note as far; past the end it comes round to the beginning
        {
            std::vector<Hit> hits; const double by = amount * 1.28; for (int i = 0; i < L; ++i) if (isNote (from[(size_t) i]) && ! delayed (from[(size_t) i])) { Cell c = from[(size_t) i]; double at = i * 128.0 + lateOf (c) + by; dropCmd (c, kM); at = std::fmod (at + L * 128.0 * 2, L * 128.0); hits.push_back ({ at, c }); } else if (! from[(size_t) i].isEmpty()) hits.push_back ({ i * 128.0, from[(size_t) i] });
            for (const auto& h : hits) { Cell c = h.cell; if (! setLate (c, 5)) ++r.noRoom; }
            if (r.noRoom > 0) { r.refused = true; return r; }
            const auto p = placeHits (to, L, hits, true); if (p.crowded + p.beyond > 0) { r.refused = true; return r; }
            break;
        }
    }
    for (int i = 0; i < L; ++i) if (! (to[(size_t) i] == from[(size_t) i])) ++r.notes;
    s.before = from; s.canRevert = true; s.pattern = to; return r;
}

// ---------------------------------------------------------------- into the song
namespace
{
    Cell songCell (const Cell& c, int instrument) { Cell o = c; if (o.instr != 0) o.instr = (uint8_t) (instrument + 1); return o; }
}
LabWrite labPlanWrite (const Song& song, const BreakLabState& s, int instrument, int block, int track)
{
    LabWrite w; if (block < 0 || block >= (int) song.blocks.size() || track < 0 || track >= kMaxTracks) return w; const auto& b = song.blocks[(size_t) block]; w.lines = b.lines; const int L = s.patternLines(); int sounding = 0;
    for (int l = 0; l < b.lines; ++l)
    {
        const auto& c = b.at (l, track); if (c.instr != 0) sounding = c.instr; const bool note = isNote (s.pattern[(size_t) (l % L)]); w.hits += note;
        if (c.isEmpty()) continue; ((c.instr != 0 ? c.instr : sounding) == instrument + 1 ? w.own : w.others)++; if (note) ++w.left;
    }
    return w;
}
LabWrite labWriteInto (Song& song, const BreakLabState& s, int instrument, int slices, int block, int track, bool replace)
{
    auto w = labPlanWrite (song, s, instrument, block, track); if (w.lines == 0) return w; auto& b = song.blocks[(size_t) block]; const int L = s.patternLines(), ns = (int) s.slices.size(); w.hits = w.left = 0;
    for (int l = 0; l < b.lines; ++l)
    {
        Cell c = songCell (s.pattern[(size_t) (l % L)], instrument); if (isNote (c) && slices != ns) c.note = (uint8_t) noteForSlice (sliceForNote (c.note, ns), slices);
        auto& d = b.at (l, track); if (! replace && ! d.isEmpty()) { if (isNote (c)) ++w.left; continue; }
        if (replace || ! c.isEmpty()) d = c; w.hits += isNote (c);
    }
    return w;
}
std::unique_ptr<Song> labPreviewSong (const Song& song, const Instrument& in, const BreakLabState& s, const Instrument* layer, const std::atomic<bool>* stop, const BreakLayers* live)
{
    auto p = std::make_unique<Song>(); auto& t = *p; t.numTracks = 1; t.tempo = song.tempo; t.speed = song.speed; t.antiClick = song.antiClick; t.noteRelease = song.noteRelease; t.noteTimingLegacy = song.noteTimingLegacy; t.lateLevelLegacy = song.lateLevelLegacy; t.grooveKind = song.grooveKind; t.grooveAmount = song.grooveAmount;
    float db = 0; auto& i = t.instruments[0];
    if (s.edited() || layer != nullptr) { i = labInstrument (in, s, layer, db, stop); if (! i.hasData()) return nullptr; }
    else { i = in; i.slices = s.points(); i.sliceKeys = true; i.stretchMode = 0; i.stretchSemis = 0; i.stretchSrc = {}; if (s.fit) i.syncLines = labLines (in, s); else i.syncLines = 0; i.stretchMode = s.fit && s.keepPitch ? 1 : 0; }
    if (const auto* l = live != nullptr ? live : in.layers.get()) { auto q = *l; i.layers.reset(); q.hits = layerHits (i, i.slices, labKinds (in, s)); setLayers (i, q); }
    i.phrases.clear(); i.layerFrom = i.layerTrack = -1; i.switchedOff = false;
    if (t.blocks.empty()) t.blocks.emplace_back(); auto& b = t.blocks[0]; b.clear(); b.lanes.clear(); b.lines = s.patternLines(); for (int l = 0; l < b.lines; ++l) b.at (l, 0) = songCell (s.pattern[(size_t) l], 0);
    t.sequence = { 0 }; return p;
}
} // namespace prv
