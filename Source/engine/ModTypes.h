// Paula's Revenge - MODULATION settings (in the song): 32 modulators (Test Build 6, D8; 16 before), each a source (LFO, a track's
// level, a 16-step sequence, random, the key or velocity of notes, or a MACRO knob) sending to up
// to 8 targets: any built-in effect control, a plug-in effect's parameter, or a track's VOLUME and
// SENDS, each by its own amount (negative turns it down, for ducking).
#pragma once

#include <cstdint>
#include <memory>
#include <string>

namespace prv
{
// (Test Build 6, D8: 32 modulators, owner, 13 Dec 2026; GOVERNANCE.md) the product has 32 modulators of 8 routes each (256
// routes). Modulators 1-16 are the ones every earlier build holds: a song using any of 17-32 (or a MACRO of one) is saved as
// v41 (Song::needsV41), which earlier builds refuse, so none of them can drop it. PRV_MOD_CAPACITY is otherwise for the
// capacity study only (Tests/ModCapacityStudy.cpp builds the engine alone at 16, 32 and 64)
#ifndef PRV_MOD_CAPACITY
 #define PRV_MOD_CAPACITY 32
#endif
constexpr int kMods = PRV_MOD_CAPACITY, kModRoutes = 8, kModSteps = 16, kModParams = 6;
constexpr int kModsLegacy = 16;
// (PW.6, unified modulation) every bank - an instrument's, a mixer channel's - holds LFO 1-8, DRAW 1-4 (LFOs with a wave you draw) and
// ENV 1-8, in that order. Up to PW.5 a bank held LFO 1-5 and ENV 1-4: bankSourceFromPw5 says where each of those nine is now
constexpr int kBankLfos = 8, kBankDraws = 4, kBankEnvs = 8, kBankSources = kBankLfos + kBankDraws + kBankEnvs;
constexpr int kBankDraw0 = kBankLfos, kBankEnv0 = kBankLfos + kBankDraws;   // (DRAW 1's and ENV 1's places)
constexpr int kPw5BankLfos = 5, kPw5BankSources = 9;
constexpr int bankSourceFromPw5 (int k) { return k < kPw5BankLfos ? k : kBankEnv0 + (k - kPw5BankLfos); }
// (Test Build 6, ModEngine extension: ENV an ADSR envelope, MSEG a multi-stage envelope you draw - both new sources, so a
// song with one is saved as v41 (D2) and earlier builds refuse it)
enum class ModSource : uint8_t { Off = 0, Lfo, Follower, Stepper, Random, Key, Velocity, Macro, Env, Mseg, Count };
constexpr int kModStepsMax = 32;     // (Test Build 6) a STEPPER with its own step count: up to 32
constexpr int kModPoints = 64;       // a drawn shape's points (PW.6: a bank's DRAW 1-4, drawn freehand)
constexpr int kModPointsPool = 16;   // (Test Build 6) ... of the song's 32 modulators (MSEG, an LFO's DRAWN wave): what v41 and the PW.5 banks hold
// (PW.6) what starts a bank's LFO or ENV again. AsBefore: the source's own switches, exactly as up to PW.5 (an LFO: SYNC without RETRIG is
// locked to the song's position, RETRIG follows NOTES FROM or the bank's instrument). FREE: never restarted - in Hz, or at a rate from the
// song's tempo with its phase its own. SONG: its phase is the song's position. TRACK: the notes of NOTES FROM's track. INSTRUMENT: the notes
// of notesInstr (none set: the bank's own instrument; a mixer channel's: nothing). MANUAL: the TRIGGER key only
enum class ModTrig : uint8_t { AsBefore = 0, Free, Song, Track, Instrument, Manual, Count };

// (Test Build 6) a point of a drawn shape: where (0 .. 1 of its length), how high (0 .. 1), and how the line from it to
// the next one bends (-1 .. 1; 0 straight, + slow then fast, - fast then slow)
struct ModPoint
{
    float t = 0.0f, v = 0.0f, curve = 0.0f;
    bool operator== (const ModPoint& o) const { return t == o.t && v == o.v && curve == o.curve; }
};

// (Test Build 6, D2) what the modulators gained - saved as v41, only by a song that uses some of it. Every default means
// "as before", so a modulator that leaves them alone runs exactly as it did (bit-identical; EngineTest "mod-ext legacy")
struct ModExt
{
    float offset = 0.0f;                          // LFO: added to its wave (-1 .. 1)
    float delay = 0.0f, fade = 0.0f;              // LFO: from its trigger, still for DELAY, then up to full depth over FADE (0 = none)
    bool  unipolar = false;                       // LFO: 0 .. 1 instead of -1 .. 1
    bool  oneShot = false;                        // LFO / STEPPER: one cycle from its trigger, then holds where it ended
    bool  drawn = false;                          // LFO: its DRAWN wave (pts) instead of SHAPE
    int   stepCount = 0;                          // STEPPER: 0 = the STEPS knob (1 .. 16, as before), else 1 .. 32 steps
    float steps2[kModStepsMax - kModSteps] {};    // STEPPER: steps 17 .. 32
    float swing = 0.0f;                           // STEPPER: 0 straight .. 1 the longest (a pair of steps split 75 : 25)
    int   numPts = 0;                             // MSEG / DRAWN: the points in use (0, or 2 .. 16)
    ModPoint pts[kModPoints];
    int   sustainPt = -1;                         // MSEG (not looping): the point it holds at while the note is held (-1 none)
    bool  bypass = false;                         // (WP8) BYPASS: it moves nothing (its routes kept) until switched on again
    // (Production Workflow item 32, PB-013) AUTO: the notes of this instrument (index 0 = 01) trigger it - on whichever tracks it plays,
    // and from the keys (MIDI or the computer keyboard) while it is the one played - in place of NOTES FROM (kept, used again when AUTO
    // goes). -1: NOTES FROM, as before. A song with one is saved with the REQUIRED chunk MNIN (v43)
    int   notesInstr = -1;
    // (PW.6) banks only (IBNK / MBNK layout 3, MCBK); every default "as before"
    ModTrig trig = ModTrig::AsBefore;             // LFO / ENV: what starts it again
    bool  smooth = false;                         // DRAWN: a smooth line through its points (else straight, or as each point's curve bends it)
    bool  fullDivs = false;                       // LFO, synced: RATE picks from the full list (1/32 T .. 8 BARS), not the twelve of up to PW.5
    float envDelay = 0.0f, envHold = 0.0f;        // ENV: DELAY before its attack, HOLD at its top (as ATTACK: 0 none, else 1 ms .. 10 s)
    float envCurve[3] {};                         // ENV: ATTACK, DECAY, RELEASE bent (-1 .. 1; 0 as before: a straight attack, exponential falls)
    bool usesPw6() const { return envCurve[0] != 0.0f || envCurve[1] != 0.0f || envCurve[2] != 0.0f || trig != ModTrig::AsBefore || smooth || fullDivs || envDelay != 0.0f || envHold != 0.0f || numPts > kModPointsPool; }

    bool operator== (const ModExt& o) const
    {
        if (offset != o.offset || delay != o.delay || fade != o.fade || unipolar != o.unipolar || oneShot != o.oneShot
            || drawn != o.drawn || stepCount != o.stepCount || swing != o.swing || numPts != o.numPts || sustainPt != o.sustainPt
            || bypass != o.bypass || notesInstr != o.notesInstr || trig != o.trig || smooth != o.smooth || fullDivs != o.fullDivs
            || envDelay != o.envDelay || envHold != o.envHold || envCurve[0] != o.envCurve[0] || envCurve[1] != o.envCurve[1] || envCurve[2] != o.envCurve[2]) return false;
        for (int i = 0; i < kModStepsMax - kModSteps; ++i) if (steps2[i] != o.steps2[i]) return false;
        for (int i = 0; i < kModPoints; ++i) if (! (pts[i] == o.pts[i])) return false;
        return true;
    }
    bool any() const { return ! (*this == ModExt {}); }   // differs from "as before"
};

// what a route moves: a mixer slot's effect (target = slot, param = its parameter), or a track's
// strip (target = kModStripBase + track; param 0 VOLUME, 1 SEND A, 2 SEND B)
constexpr int kModStripBase = 2000;
constexpr int kModStripParams = 3;
constexpr int kModStripPan = 3;   // (Modulation V4) a track's PAN: param 3 of its strip - added (-1 .. 1), a balance on the track before the mixer
// (CP16 review s7) a GROUP's strip: target = kModGroupStripBase + group; param 0 VOLUME (its fader's travel), 1 SEND A, 2 SEND B,
// 3 BALANCE. Automation lanes and modulators reach it as they reach a track's strip. A group's send that either can move is an edge of
// the routing graph even while it is at zero (MixRouting.h): moving it can never feed a return back into itself. A song with any is
// saved with the REQUIRED chunk GSTR (v43) - an earlier build refuses it rather than play the group still
constexpr int kModGroupStripBase = 2100;
constexpr int kModGroupStripParams = 4;
// (Modulation V4, M-11) an instrument's own strip: target = kModInstStripBase + instrument; param 0 VOL (x0 .. x2, as a track's VOLUME:
// how hard it goes into its effects), 1 OUT (x0 .. x2, after its EQ and effects), 2 PAN (added: -1 .. 1, a balance after OUT). A modulated
// one runs through its instrument bus (as an instrument with inserts does), its gains ramped across each block from the last block's values
// (PW.6 corrections, R01) params 3 up: the instrument's own PARAMS knobs - its filter, its two envelopes and WIDTH. What moves one is a part of
// that knob's whole travel (so CUTOFF and the times move by ratio, as the knobs do), added to where the knob - or a pattern command - has it,
// clamped to the knob's range, ramped across each block, and heard one block after the sources (as VOL / OUT / PAN). A song with a route on
// one is written at layout 3 (bankNeedsPw6): PW.5 refuses it rather than play it still
constexpr int kModInstStripBase = 2400, kModInstStripGains = 3, kModInstStripCount = 64;
enum ModInstShape { kShapeCutoff = 3, kShapeReso, kShapeEnvAmt, kShapeKeyTrack, kShapeDrive, kShapeMix, kShapeChar,
                    kShapeFltA, kShapeFltD, kShapeFltS, kShapeFltR, kShapeVolA, kShapeVolD, kShapeVolS, kShapeVolR, kShapeWidth, kShapeEnd };
constexpr int kModInstStripParams = kShapeEnd, kModInstShapes = kShapeEnd - kModInstStripGains;
inline bool isInstStripTarget (int target) { return target >= kModInstStripBase && target < kModInstStripBase + kModInstStripCount; }
// an automation knob (V / J) can turn a MACRO: AutoTarget { kModMacroBase + mod, 0 }
constexpr int kModMacroBase = 3000;

// (Production Workflow D8) a modulator moving another modulator: target = kModModBase + the modulator moved; param 0 .. 5 its knobs
// (the continuous ones: modModulatable), 6 .. 13 the AMOUNTS of its 8 routes. The engine runs every modulator after the ones moving
// it; a link that would close a circle is refused when editing (linkWouldCycle) and, should a file hold one, ignored when playing.
// A song with any (or an automation lane / knob on a modulator's control) is saved with the REQUIRED chunk MODM (v43): earlier builds
// refuse it rather than play it without them
constexpr int kModModBase = 5000;
constexpr int kModModParams = kModParams + kModRoutes;
inline bool isModModTarget (int target) { return target >= kModModBase && target < kModModBase + kMods; }

struct ModRoute
{
    int   target = -1, param = -1;
    float amount = 0.5f;          // -1 .. 1 of the control's whole range (VOLUME / SENDS: x0 .. x2)
    float base = 0.5f;            // a plug-in parameter's value when it was picked (it swings from there)
    std::string name;             // "TRACK 1 TAPE ECHO: FEEDBACK"
    uint32_t fxId = 0;            // (mixer stage 1) a slot target: the effect it was set to (0: not bound - whatever is there)
    // (Modulation V4, MOD-V4 C) a hosted plug-in's parameter is named by its parameter ID (VST3 / AU); `param` is where that ID was last
    // found (the index - a diagnostic, never a silent fallback). missing: the plug-in is there but has no such ID - the route moves nothing,
    // is kept, and is reported (not saved: worked out again whenever the plug-in loads). Bank routes only (IBNK / MBNK, layout 2)
    std::string paramId;
    bool missing = false;
    bool off = false;             // (PW.6) switched off: kept, listed, moving nothing (banks only: layout 3)
    bool valid() const { return target >= 0 && param >= 0; }
    bool operator== (const ModRoute& o) const { return target == o.target && param == o.param && amount == o.amount && base == o.base && name == o.name && paramId == o.paramId && off == o.off; }
};

struct Modulator
{
    ModSource source = ModSource::Off;
    float p[kModParams] {};
    float steps[kModSteps] {};
    ModRoute route[kModRoutes];
    ModExt x;                     // (Test Build 6) the new settings (v41 when used)
    bool on() const { return source != ModSource::Off; }
    // (Test Build 6, D2) does it need v41: a new source, or a new setting moved from "as before"
    bool usesV41() const { return on() && (source == ModSource::Env || source == ModSource::Mseg || x.any()); }
    int routes() const { int n = 0; for (const auto& r : route) n += r.valid(); return n; }
    bool operator== (const Modulator& o) const
    {
        if (source != o.source) return false;
        for (int i = 0; i < kModParams; ++i) if (p[i] != o.p[i]) return false;
        for (int i = 0; i < kModSteps; ++i) if (steps[i] != o.steps[i]) return false;
        for (int i = 0; i < kModRoutes; ++i) if (! (route[i] == o.route[i])) return false;
        return x == o.x;
    }
};

// an instrument's 4 MACRO knobs: each turns up to 4 controls of the instrument's own inserts,
// each by its own amount (V / J and envelopes can turn them: kInstMacroBase + instrument * 4 + knob)
constexpr int kInstMacros = 4, kInstMacroRoutes = 4;
constexpr int kInstMacroBase = 4000;
struct InstMacro
{
    float value = 0.0f;
    ModRoute route[kInstMacroRoutes];
    int routes() const { int n = 0; for (const auto& r : route) n += r.valid(); return n; }
    bool operator== (const InstMacro& o) const { if (value != o.value) return false; for (int i = 0; i < kInstMacroRoutes; ++i) if (! (route[i] == o.route[i])) return false; return true; }
};

struct ModSettings
{
    Modulator mod[kMods];
    bool any() const { for (const auto& m : mod) if (m.on() && m.routes() > 0) return true; return false; }
    // (D8) v41 also for a modulator past the 16 an earlier build holds
    bool usesBeyondLegacy() const { for (int i = kModsLegacy; i < kMods; ++i) if (mod[i].on()) return true; return false; }
    bool usesV41() const { for (const auto& m : mod) if (m.usesV41()) return true; return usesBeyondLegacy(); }
    // (D8) the modulators in use (a source picked), and the first free one (no source, no routes) or -1 when all are in use:
    // a new modulator only ever goes into a free one - nothing is overwritten or taken over (TB6 CP3 review s2)
    int used() const { int n = 0; for (const auto& m : mod) n += m.on(); return n; }
    int firstFree() const { for (int i = 0; i < kMods; ++i) if (! mod[i].on() && mod[i].routes() == 0) return i; return -1; }
    bool operator== (const ModSettings& o) const { for (int i = 0; i < kMods; ++i) if (! (mod[i] == o.mod[i])) return false; return true; }
    // (D8) modulator links: any at all; and would a link from modulator `from` to modulator `to` close a circle (`to` already moving
    // `from`, directly or through others - or the same one)
    bool usesModLinks() const { for (const auto& m : mod) for (const auto& r : m.route) if (r.valid() && isModModTarget (r.target)) return true; return false; }
    bool linkWouldCycle (int from, int to) const
    {
        if (from == to) return true;
        bool seen[kMods] {};
        int stack[kMods], n = 0;
        stack[n++] = to; seen[to] = true;
        while (n > 0)
        {
            const int m = stack[--n];
            for (const auto& r : mod[m].route)
            {
                if (! r.valid() || ! isModModTarget (r.target)) continue;
                const int t = r.target - kModModBase;
                if (t == from) return true;
                if (! seen[t]) { seen[t] = true; stack[n++] = t; }
            }
        }
        return false;
    }
};
// (Modulation V4, MOD-V4 A) an instrument's - or the mixer's - modulation bank: LFO 1-8, DRAW 1-4 and ENV 1-8, shared by its EDIT page and all its
// FX slots (it follows the instrument's identity: reorder, duplicate, purge, REPLACE - KEEP SETTINGS). Each source's routes are its
// destinations (the modulator's own 8, so D8 links, route-amount automation and the 32-sample grid apply unchanged); a bank holds at most
// kBankRouteCap in all. A bank's link (kModModBase + k) means its own source k. Sources are made with their defaults by makeModBank
// (Modulation.h); a bank with no routes moves nothing. A song with one is saved with the REQUIRED chunk IBNK / MBNK (v43)
constexpr int kPw5BankRouteCap = 64;                       // (what a PW.5 file's bank may hold)
constexpr int kBankRouteCap = kBankSources * kModRoutes;   // (PW.6: every source's own eight)
struct ModBank
{
    Modulator src[kBankSources];
    int routes() const { int n = 0; for (const auto& m : src) n += m.routes(); return n; }
    bool any() const { return routes() > 0; }
    bool operator== (const ModBank& o) const { for (int i = 0; i < kBankSources; ++i) if (! (src[i] == o.src[i])) return false; return true; }
    // would a link from source `from` to source `to` close a circle (to already moving from, directly or through others)
    bool linkWouldCycle (int from, int to) const
    {
        if (from == to) return true;
        bool seen[kBankSources] {};
        int stack[kBankSources], n = 0;
        stack[n++] = to; seen[to] = true;
        while (n > 0)
        {
            const int m = stack[--n];
            for (const auto& r : src[m].route)
            {
                if (! r.valid() || r.target < kModModBase || r.target >= kModModBase + kBankSources) continue;
                const int t = r.target - kModModBase;
                if (t == from) return true;
                if (! seen[t]) { seen[t] = true; stack[n++] = t; }
            }
        }
        return false;
    }
};
// a bank held only by what has one (63 fixed banks would grow a song from ~349 KB to ~825 KB): copies are deep, so an undo step or a
// duplicated instrument has its own
struct BankRef
{
    std::unique_ptr<ModBank> p;
    BankRef() = default;
    BankRef (const BankRef& o) : p (o.p ? std::make_unique<ModBank> (*o.p) : nullptr) {}
    BankRef& operator= (const BankRef& o) { if (this != &o) p = o.p ? std::make_unique<ModBank> (*o.p) : nullptr; return *this; }
    BankRef (BankRef&&) noexcept = default;
    BankRef& operator= (BankRef&&) noexcept = default;
    bool operator== (const BankRef& o) const { return (! p && ! o.p) || (p && o.p && *p == *o.p); }
    explicit operator bool() const { return p != nullptr; }
    const ModBank* get() const { return p.get(); }
    ModBank* get() { return p.get(); }
};
} // namespace prv
