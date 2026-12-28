// Paula's Revenge - MODULATION (see Modulation.h)
#include "Modulation.h"
#include "Song.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace prv
{
namespace
{
    constexpr double kTwoPiM = 6.283185307179586;
    std::string fmtM (const char* f, double v) { char b[48]; std::snprintf (b, sizeof b, f, v); return b; }
    int choice (float v, int n) { return std::clamp ((int) std::lround (v * (n - 1)), 0, n - 1); }

    struct Div { const char* name; double beats; };
    const Div kDivs[] = { { "1/32", 0.125 }, { "1/16", 0.25 }, { "1/8 T", 1.0 / 3.0 }, { "1/8", 0.5 }, { "1/4 T", 2.0 / 3.0 }, { "1/8 D", 0.75 },
                          { "1/4", 1.0 }, { "1/4 D", 1.5 }, { "1/2", 2.0 }, { "1 BAR", 4.0 }, { "2 BARS", 8.0 }, { "4 BARS", 16.0 } };
    constexpr int kNumDivs = (int) (sizeof kDivs / sizeof kDivs[0]);
    const char* const kShapes[] = { "SINE", "TRIANGLE", "SAW UP", "SAW DOWN", "SQUARE", "RANDOM S&H" };
    constexpr int kNumShapes = 6;
    double freeHz (float v) { return 0.02 * std::pow (1000.0, (double) v); }
    std::string notesFrom (float v) { const int c = choice (v, kMixTracks + 1); return c == 0 ? std::string ("ANY TRACK") : fmtM ("TRACK %.0f", (double) c); }
    int noteOf (float v) { return 1 + (int) std::lround (v * (kNoteMax - 1)); }
}

namespace
{
    const Div kFullDivs[] = { { "1/32 T", 1.0 / 12.0 }, { "1/32", 0.125 }, { "1/16 T", 1.0 / 6.0 }, { "1/32 D", 0.1875 }, { "1/16", 0.25 }, { "1/8 T", 1.0 / 3.0 },
                              { "1/16 D", 0.375 }, { "1/8", 0.5 }, { "1/4 T", 2.0 / 3.0 }, { "1/8 D", 0.75 }, { "1/4", 1.0 }, { "1/2 T", 4.0 / 3.0 },
                              { "1/4 D", 1.5 }, { "1/2", 2.0 }, { "1 BAR T", 8.0 / 3.0 }, { "1/2 D", 3.0 }, { "1 BAR", 4.0 }, { "1 BAR D", 6.0 },
                              { "2 BARS", 8.0 }, { "3 BARS", 12.0 }, { "4 BARS", 16.0 }, { "8 BARS", 32.0 } };
    constexpr int kNumFullDivs = (int) (sizeof kFullDivs / sizeof kFullDivs[0]);
}
int modFullDivisions() { return kNumFullDivs; }
double modFullBeats (float v) { return kFullDivs[choice (v, kNumFullDivs)].beats; }
std::string modFullDivisionName (float v) { return kFullDivs[choice (v, kNumFullDivs)].name; }
float modFullDivisionAt (double beats)
{
    int best = 0;
    for (int i = 1; i < kNumFullDivs; ++i) if (std::abs (kFullDivs[i].beats - beats) < std::abs (kFullDivs[best].beats - beats)) best = i;
    return (float) best / (float) (kNumFullDivs - 1);
}

double modBeats (float v) { return kDivs[choice (v, kNumDivs)].beats; }
std::string modDivisionName (float v) { return kDivs[choice (v, kNumDivs)].name; }

std::string modSourceName (ModSource s)
{
    switch (s)
    {
        case ModSource::Lfo:      return "LFO";
        case ModSource::Follower: return "FOLLOWER";
        case ModSource::Stepper:  return "STEPPER";
        case ModSource::Random:   return "RANDOM";
        case ModSource::Key:      return "KEY";
        case ModSource::Velocity: return "VELOCITY";
        case ModSource::Macro:    return "MACRO";
        case ModSource::Env:      return "ENV";
        case ModSource::Mseg:     return "MSEG";
        default:                  return "OFF";
    }
}

const std::vector<FxParamInfo>& modParams (ModSource s)
{
    static const std::vector<FxParamInfo> none;
    static const std::vector<FxParamInfo> lfo { { "SHAPE", 0.0f }, { "RATE", 6.0f / 11.0f }, { "SYNC", 1.0f, true }, { "RETRIG", 0.0f, true },
                                                { "PHASE", 0.0f }, { "NOTES FROM", 0.0f } };
    static const std::vector<FxParamInfo> follower { { "TRACK", 0.0f }, { "ATTACK", 0.2f }, { "RELEASE", 0.4f }, { "GAIN", 0.5f } };
    static const std::vector<FxParamInfo> stepper { { "RATE", 1.0f / 11.0f }, { "STEPS", 1.0f }, { "GLIDE", 0.0f }, { "RETRIG", 0.0f, true }, { "NOTES FROM", 0.0f } };
    static const std::vector<FxParamInfo> random { { "RATE", 6.0f / 11.0f }, { "SYNC", 1.0f, true }, { "SMOOTH", 0.0f } };
    static const std::vector<FxParamInfo> key { { "LOW NOTE", 12.0f / 95.0f }, { "HIGH NOTE", 72.0f / 95.0f }, { "NOTES FROM", 0.0f } };
    static const std::vector<FxParamInfo> velocity { { "NOTES FROM", 0.0f } };
    static const std::vector<FxParamInfo> macro { { "VALUE", 0.5f } };
    // (Test Build 6) ENV: an ADSR from the notes (GATE: sustains while the note is held; ONE-SHOT: attack, decay, release)
    static const std::vector<FxParamInfo> env { { "ATTACK", 0.1f }, { "DECAY", 0.5f }, { "SUSTAIN", 0.6f }, { "RELEASE", 0.45f },
                                                { "NOTES FROM", 0.0f }, { "ONE-SHOT", 0.0f, true } };
    // (Test Build 6) MSEG: the shape you draw, once from its trigger (or LOOPed), its LENGTH in time with the song or free
    static const std::vector<FxParamInfo> mseg { { "LENGTH", 9.0f / 11.0f }, { "SYNC", 1.0f, true }, { "LOOP", 0.0f, true },
                                                 { "RETRIG", 1.0f, true }, { "NOTES FROM", 0.0f } };
    switch (s)
    {
        case ModSource::Lfo:      return lfo;
        case ModSource::Follower: return follower;
        case ModSource::Stepper:  return stepper;
        case ModSource::Random:   return random;
        case ModSource::Key:      return key;
        case ModSource::Velocity: return velocity;
        case ModSource::Macro:    return macro;
        case ModSource::Env:      return env;
        case ModSource::Mseg:     return mseg;
        default:                  return none;
    }
}

namespace
{
bool modModulatableByName (ModSource s, int i)
{
    if (i >= kModParams && i < kModModParams) return s != ModSource::Off;   // (a route's AMOUNT)
    const auto& ps = modParams (s);
    if (i < 0 || i >= (int) ps.size()) return false;
    const auto& nm = ps[(size_t) i].name;
    return ! ps[(size_t) i].toggle && nm != "NOTES FROM" && nm != "TRACK" && nm != "STEPS" && nm != "SHAPE";
}
// (CP12 review A / D3) the two rules as a table, built when the program starts - never on the audio thread, no names compared there
struct ModRules
{
    bool autoOk[(int) ModSource::Count][kModModParams] {}, linkOk[(int) ModSource::Count][kModModParams] {};
    ModRules()
    {
        for (int s = 0; s < (int) ModSource::Count; ++s)
            for (int i = 0; i < kModModParams; ++i)
            {
                const auto src = (ModSource) s;
                autoOk[s][i] = modModulatableByName (src, i);
                // (CP12 review D3) another modulator moves continuous controls only: never a switch (SYNC, RETRIG, LOOP, ONE-SHOT), a
                // mode or a choice (SHAPE, NOTES FROM, TRACK, STEPS - as for automation), nor a note choice (KEY's LOW / HIGH NOTE,
                // which automation can set)
                const auto& ps = modParams (src);
                const bool note = i < (int) ps.size() && (ps[(size_t) i].name == "LOW NOTE" || ps[(size_t) i].name == "HIGH NOTE");
                linkOk[s][i] = autoOk[s][i] && ! note;
            }
    }
};
const ModRules modRules;
} // namespace

bool modModulatable (ModSource s, int i)
{
    return (int) s >= 0 && (int) s < (int) ModSource::Count && i >= 0 && i < kModModParams && modRules.autoOk[(int) s][i];
}

bool modLinkable (ModSource s, int i)
{
    return (int) s >= 0 && (int) s < (int) ModSource::Count && i >= 0 && i < kModModParams && modRules.linkOk[(int) s][i];
}

std::string modLinkParamName (const ModSettings& s, int mod, int i)
{
    if (mod < 0 || mod >= kMods) return {};
    if (i >= kModParams && i < kModModParams) return "ROUTE " + std::to_string (i - kModParams + 1) + " AMOUNT";
    const auto& ps = modParams (s.mod[mod].source);
    return i >= 0 && i < (int) ps.size() ? ps[(size_t) i].name : std::string();
}

std::string modParamText (ModSource s, int i, const float* p)
{
    const auto& ps = modParams (s);
    if (i < 0 || i >= (int) ps.size()) return {};
    const float v = p[i];
    if (ps[(size_t) i].toggle) return v > 0.5f ? "ON" : "OFF";
    if (ps[(size_t) i].name == "NOTES FROM") return notesFrom (v);
    switch (s)
    {
        case ModSource::Lfo:
            if (i == 0) return kShapes[choice (v, kNumShapes)];
            if (i == 1) return p[2] > 0.5f ? modDivisionName (v) : fmtM (freeHz (v) < 1 ? "%.2f HZ" : "%.1f HZ", freeHz (v));
            if (i == 4) return fmtM ("%.0f DEG", 360.0 * v);
            break;
        case ModSource::Follower:
            if (i == 0) return fmtM ("TRACK %.0f", 1.0 + choice (v, kMixTracks));
            if (i == 1) return fmtM ("%.0f MS", std::pow (100.0, (double) v));
            if (i == 2) return fmtM ("%.0f MS", 20.0 * std::pow (100.0, (double) v));
            if (i == 3) return fmtM ("+%.1f DB", 24.0 * v);
            break;
        case ModSource::Stepper:
            if (i == 0) return modDivisionName (v);
            if (i == 1) return fmtM ("%.0f", 1.0 + choice (v, kModSteps));
            break;
        case ModSource::Random:
            if (i == 0) return p[1] > 0.5f ? modDivisionName (v) : fmtM (freeHz (v) < 1 ? "%.2f HZ" : "%.1f HZ", freeHz (v));
            break;
        case ModSource::Key:
            if (i <= 1) return noteName ((uint8_t) noteOf (v));
            break;
        case ModSource::Env:
            if (i == 0 || i == 1 || i == 3)
            {
                const double t = modEnvSeconds (v);
                return t <= 0 ? std::string ("0 MS") : t < 1 ? fmtM ("%.0f MS", t * 1000) : fmtM ("%.2f S", t);
            }
            break;
        case ModSource::Mseg:
            if (i == 0)
            {
                if (p[1] > 0.5f) return modDivisionName (v);
                const double t = modMsegSeconds (v);
                return t < 1 ? fmtM ("%.0f MS", t * 1000) : fmtM ("%.2f S", t);
            }
            break;
        default: break;
    }
    return fmtM ("%.0f%%", v * 100.0);
}

void initModulator (Modulator& m, ModSource s)
{
    m.source = s;
    std::fill (std::begin (m.p), std::end (m.p), 0.0f);
    const auto& ps = modParams (s);
    for (size_t i = 0; i < ps.size() && i < (size_t) kModParams; ++i) m.p[i] = ps[i].def;
    // a stepper starts as a rising ramp of 16 steps
    for (int i = 0; i < kModSteps; ++i) m.steps[i] = (float) i / (kModSteps - 1);
    m.x = ModExt {};   // (Test Build 6: every new setting as before)
    if (s == ModSource::Mseg) modDefaultShape (m.x, s);
}

ModBank makeModBank()
{
    ModBank b;
    for (int i = 0; i < kBankSources; ++i) initModulator (b.src[i], i < kBankEnv0 ? ModSource::Lfo : ModSource::Env);
    for (int i = kBankDraw0; i < kBankEnv0; ++i) { b.src[i].x.drawn = true; modDefaultShape (b.src[i].x, ModSource::Lfo); }
    return b;
}

bool modBipolar (ModSource s) { return s == ModSource::Lfo || s == ModSource::Random; }
bool modBipolar (const Modulator& m) { return modBipolar (m.source) && ! (m.source == ModSource::Lfo && m.x.unipolar); }

// ---------------------------------------------------------------- (Test Build 6) the ModEngine extension's helpers
double modEnvSeconds (float v)  { return v <= 0.0f ? 0.0 : 0.001 * std::pow (10000.0, (double) std::min (v, 1.0f)); }
double modMsegSeconds (float v) { return 0.01 * std::pow (3000.0, (double) std::clamp (v, 0.0f, 1.0f)); }
double modLfoTime (float v, bool sync, double bps)
{
    if (v <= 0.0f) return 0.0;
    return sync ? modBeats (v) / std::max (bps, 1e-6) : 0.001 * std::pow (10000.0, (double) std::min (v, 1.0f));
}
std::string modLfoTimeText (float v, bool sync)
{
    if (v <= 0.0f) return "OFF";
    if (sync) return modDivisionName (v);
    const double t = modLfoTime (v, false, 1.0);
    return t < 1 ? fmtM ("%.0f MS", t * 1000) : fmtM ("%.2f S", t);
}
int modStepCount (const Modulator& m)
{
    return m.x.stepCount > 0 ? std::clamp (m.x.stepCount, 1, kModStepsMax) : 1 + choice (m.p[1], kModSteps);
}
float modStepValue (const Modulator& m, int i)
{
    if (i < 0) return 0.0f;
    return i < kModSteps ? m.steps[i] : i < kModStepsMax ? m.x.steps2[i - kModSteps] : 0.0f;
}

float modWaveShape (int shape, double ph, float sh01)
{
    switch (shape)
    {
        case 0:  return (float) std::sin (kTwoPiM * ph);
        case 1:  return (float) (ph < 0.5 ? 4 * ph - 1 : 3 - 4 * ph);
        case 2:  return (float) (2 * ph - 1);
        case 3:  return (float) (1 - 2 * ph);
        case 4:  return ph < 0.5 ? 1.0f : -1.0f;
        default: return sh01 * 2.0f - 1.0f;
    }
}
const char* modWaveShapeName (int shape) { return kShapes[std::clamp (shape, 0, kNumShapes - 1)]; }
static_assert (kModWaveShapes == kNumShapes, "one list of waveforms");

float modLfoWave (const Modulator& md, double ph, float sh01)
{
    const auto& x = md.x;
    if (x.drawn && x.numPts >= 2) return (float) (2.0 * modShapeAt (x, ph) - 1.0);   // (Test Build 6: its DRAWN wave)
    return modWaveShape (choice (md.p[0], kNumShapes), ph, sh01);   // (Mac feedback MF-001: the same waveforms, shared)
}

float modLfoFinish (const ModExt& x, float v, float depth)
{
    if (x.unipolar) v = 0.5f * (v + 1.0f);
    if (x.delay > 0.0f || x.fade > 0.0f) v *= depth;   // (only then, as before: an untouched LFO's numbers never pass through it)
    if (x.offset != 0.0f) v = std::clamp (v + x.offset, x.unipolar ? 0.0f : -1.0f, 1.0f);
    return v;
}

std::vector<float> modPreview (const Modulator& md, double seconds, int points, double gateSeconds, double bpm)
{
    std::vector<float> out;
    if (points < 2 || seconds <= 0.0) return out;
    out.reserve ((size_t) points);
    auto ms = std::make_unique<ModSettings>();
    ms->mod[0] = md;
    for (auto& r : ms->mod[0].route) r = ModRoute {};   // (it moves nothing here)
    ms->mod[0].x.bypass = false;
    if (ms->mod[0].x.trig != ModTrig::AsBefore) { ms->mod[0].x.trig = ModTrig::AsBefore; ms->mod[0].x.notesInstr = -1; }   // (PW.6: the note below strikes it, whatever does in the song)
    auto me = std::make_unique<ModEngine>();
    // one engine block a point: the rate is chosen so `points` blocks of one sample span `seconds`
    const double rate = (double) (points - 1) / seconds;
    me->prepare (rate);
    const int from = modNotesFrom (md);
    const int track = from >= 0 ? from : 0;
    const double bps = std::max (20.0, bpm) / 60.0;
    me->noteOn (track, 60, 1.0f, ms->mod[0].x.notesInstr);   // (item 32: an AUTO one hears its instrument's note)
    me->setTransport (0.0, true);
    me->run (*ms, 1, bpm);   // (the note's own block: the trigger)
    bool held = true;
    out.push_back (me->output (0));
    for (int i = 1; i < points; ++i)
    {
        const double t = (double) i / rate;
        if (held && t >= gateSeconds) { me->noteOff (track); held = false; }
        me->setTransport (t * bps, true);
        me->run (*ms, 1, bpm);
        out.push_back (me->output (0));
    }
    return out;
}

double modShapeAt (const ModExt& x, double pos)
{
    const int n = std::clamp (x.numPts, 0, kModPoints);
    if (n == 0) return 0.0;
    if (n == 1 || pos <= x.pts[0].t) return x.pts[0].v;
    if (pos >= x.pts[n - 1].t) return x.pts[n - 1].v;
    int i = 0;
    while (i < n - 2 && pos >= x.pts[i + 1].t) ++i;
    const auto& a = x.pts[i];
    const auto& b = x.pts[i + 1];
    const double span = (double) b.t - (double) a.t;
    if (span <= 1e-9) return b.v;
    double f = (pos - a.t) / span;
    const double c = std::clamp ((double) a.curve, -1.0, 1.0);
    if (std::abs (c) > 1e-4) { const double k = 6.0 * c; f = (std::exp (k * f) - 1.0) / (std::exp (k) - 1.0); }
    if (x.smooth) f = f * f * (3.0 - 2.0 * f);   // (PW.6: flat at each point - never past them)
    return (double) a.v + ((double) b.v - (double) a.v) * f;
}

void modDefaultShape (ModExt& x, ModSource s)
{
    for (auto& p : x.pts) p = ModPoint {};
    if (s == ModSource::Mseg)
    {
        // a quick rise and a long fall (a pluck on a filter, a swell on a send)
        x.numPts = 3;
        x.pts[0] = { 0.0f, 0.0f, 0.0f };
        x.pts[1] = { 0.1f, 1.0f, -0.5f };
        x.pts[2] = { 1.0f, 0.0f, 0.0f };
    }
    else
    {
        // a triangle, to draw from
        x.numPts = 3;
        x.pts[0] = { 0.0f, 0.0f, 0.0f };
        x.pts[1] = { 0.5f, 1.0f, 0.0f };
        x.pts[2] = { 1.0f, 0.0f, 0.0f };
    }
}

// (v0.94) a song from before 16 tracks: its track choices were made among 8 (NOTES FROM: ANY + 8; a FOLLOWER's
// TRACK: 8) - the same tracks among 16
void migrateModTracks (Modulator& m)
{
    const auto& ps = modParams (m.source);
    for (size_t i = 0; i < ps.size() && i < (size_t) kModParams; ++i)
        if (ps[i].name == "NOTES FROM") m.p[i] = (float) choice (m.p[i], 9) / (float) kMixTracks;
    if (m.source == ModSource::Follower) m.p[0] = (float) choice (m.p[0], 8) / (float) (kMixTracks - 1);
}

int modNoteSource (const Modulator& m)
{
    if (m.x.notesInstr >= 0 && m.x.notesInstr < kMixInstruments && modFollowsNotes (m.source)) return kNoteInstrBase + m.x.notesInstr;
    const int from = modNotesFrom (m);
    return from < 0 ? kMixTracks : from;
}

bool modFollowsNotes (ModSource s)
{
    for (const auto& p : modParams (s)) if (p.name == "NOTES FROM") return true;
    return false;
}

int modNotesFrom (const Modulator& m)
{
    const auto& ps = modParams (m.source);
    for (size_t i = 0; i < ps.size(); ++i)
        if (ps[i].name == "NOTES FROM") { const int c = choice (m.p[i], kMixTracks + 1); return c - 1; }
    return -1;
}

std::string modParamText (const Modulator& m, int i)
{
    if (m.source == ModSource::Lfo && i == 1 && m.p[2] > 0.5f && m.x.fullDivs) return modFullDivisionName (m.p[1]);
    return modParamText (m.source, i, m.p);
}
double modLfoBeats (const Modulator& m) { return m.x.fullDivs ? modFullBeats (m.p[1]) : modBeats (m.p[1]); }

static std::string modSummaryOf (const Modulator& m);
std::string modSummary (const Modulator& m)
{
    // (item 32) AUTO: whose notes trigger it, said - its NOTES FROM is set aside while AUTO is on
    if (m.x.notesInstr >= 0 && modFollowsNotes (m.source))
    {
        char b[8];
        std::snprintf (b, sizeof b, "%02X", (m.x.notesInstr + 1) & 0xFF);
        return modSummaryOf (m) + " AUTO " + b;
    }
    return modSummaryOf (m);
}
static std::string modSummaryOf (const Modulator& m)
{
    switch (m.source)
    {
        case ModSource::Lfo:      return "LFO " + modParamText (m.source, 0, m.p) + " " + modParamText (m.source, 1, m.p);
        case ModSource::Follower: return "FOLLOW " + modParamText (m.source, 0, m.p);
        case ModSource::Stepper:  return "STEPPER " + fmtM ("%.0f", (double) modStepCount (m)) + " X " + modParamText (m.source, 0, m.p);
        case ModSource::Random:   return "RANDOM " + modParamText (m.source, 0, m.p);
        case ModSource::Key:      return "KEY " + modParamText (m.source, 0, m.p) + "-" + modParamText (m.source, 1, m.p);
        case ModSource::Velocity: return "VELOCITY";
        case ModSource::Macro:    return "MACRO " + modParamText (m.source, 0, m.p);
        case ModSource::Env:      return std::string ("ENV ") + (m.p[5] > 0.5f ? "ONE-SHOT" : "ADSR");
        case ModSource::Mseg:     return "MSEG " + modParamText (m.source, 0, m.p) + (m.p[2] > 0.5f ? " LOOP" : "");
        default:                  return "OFF";
    }
}

// (PW.6) how much of a DECAY / RELEASE is left after `step` more seconds of its `len` (from `age`): CURVE 0 the exponential it always was;
// + towards a straight line, - steeper still. A bent one ends exactly at its end
static float envFall (float curve, double age, double step, double len)
{
    if (curve == 0.0f) return (float) std::exp (-7.0 * step / len);
    const double k = curve > 0.0f ? std::max (0.05, 7.0 * (1.0 - curve)) : 7.0 * (1.0 - 2.0 * curve), end = std::exp (-k);
    auto left = [&] (double t) { return std::max (0.0, std::exp (-k * std::min (1.0, t / len)) - end); };
    const double was = left (age);
    return was <= 0.0 ? 0.0f : (float) (left (age + step) / was);
}

// ---------------------------------------------------------------- the engine
template <int N>
void ModEngineT<N>::prepare (double sampleRate)
{
    sr = sampleRate;
    // (RT-001) run() reads modParams() for every modulator that is on; its tables are function statics, built on their
    // first call - which allocated on the audio thread when nothing had shown a modulator yet. Build them here.
    for (int s = 0; s < (int) ModSource::Count; ++s) (void) modParams ((ModSource) s);
    pluginSets.reserve (N * kModRoutes + kMixInstruments * kInstMacros * kInstMacroRoutes);
    instSets.reserve (N * kModRoutes);
    reset();
}

template <int N>
void ModEngineT<N>::reset()
{
    for (int m = 0; m < N; ++m)
    {
        out[m] = 0; phase[m] = 0; holdPpq[m] = -1; sh[m] = 0.5f; target[m] = 0; env[m] = 0; glideOut[m] = 0;
        lastStep[m] = -1; retrigged[m] = false; seenSerial[m] = 0; macroAuto[m] = -1.0f;
        for (auto& a : paramAuto[m]) a = -1.0f;
        for (auto& a : paramPrev[m]) a = -1.0f;
        for (auto& a : paramAt[m]) a = 0;
        macroPrev[m] = -1.0f; macroAt[m] = 0;
        for (auto& o : linkOff[m]) o = 0.0f;
        modClock = gridDone = 0; startPending = false;
        uiOut[m].store (0.0f, std::memory_order_relaxed);
        // (Test Build 6) idle until triggered: envelopes at rest, one-shots and MSEGs at their ends
        lastSrc[m] = ModSource::Off; trigAge[m] = 0; stageAge[m] = 0; msegPos[m] = 1.0; shotDone[m] = true; relPending[m] = false; envStage[m] = 0; envVal[m] = 0;
    }
    for (int t = 0; t < kNoteSources; ++t)
    {
        noteOfTrack[t] = 37; velOfTrack[t] = 1.0f; noteSerial[t] = 0; held[t] = 0; prevSerial[t] = 0;
        noteAt[t] = gateAt[t] = 0; notePrev[t] = 37; velPrev[t] = 1.0f; heldPrev[t] = 0;
    }
    for (auto& m : instTracks) m = 0;
    for (auto& k : instKeys) k = 0;
    for (auto& i : trackInstr) i = -1;
    for (auto& k : keyInstrs) k = 0;
    notePos = 0;
    for (auto& in : instMacroAuto) for (auto& v : in) v = -1.0f;
    for (auto& l : level) l = 0;
    autoEver = false; numLive = 0; lastPpq = 0;
    for (int m = 0; m < N; ++m) manualSeen[m] = manualReq[m].load (std::memory_order_relaxed);
    std::memset (slotModded, 0, sizeof slotModded);
    std::memset (slotOffset, 0, sizeof slotOffset);
    for (auto& s : stripMul) for (auto& v : s) v = 1.0f;
    for (auto& s : groupMul) for (auto& v : s) v = 1.0f;
    for (auto& b : groupBal) b = 0.0f;
    for (auto& sp : stripPan) sp = 0.0f;
    for (auto& f : stripPanModded) f = false;
    for (auto& im : instMul) im[0] = im[1] = 1.0f;
    for (auto& ip : instPan) ip = 0.0f;
    for (auto& f : instModded) f = false;
    for (auto& f : instShapeOn) f = 0;
    for (int r = 0; r < kReturns; ++r) { retMul[r] = 1.0f; retBal[r] = 0.0f; }
    masterMul = 1.0f;
    std::memset (eqModded, 0, sizeof eqModded);
    groupSendRouted = 0;
    pluginSets.clear();
    instSets.clear();
}

template <int N>
void ModEngineT<N>::instGate (int i)
{
    if (i < 0 || i >= kMixInstruments) return;
    const int s = kNoteInstrBase + i;
    int n = instKeys[i];
    for (uint32_t m = instTracks[i]; m != 0; m &= m - 1) ++n;
    markGate (s);
    held[s] = n;
}

template <int N>
void ModEngineT<N>::keyOff (int note)
{
    if (note < 0 || note >= 128) return;
    // (CP21 review) every instrument the key plays: each one's gate counted again (the defect: only the last was)
    for (uint64_t m = keyInstrs[note]; m != 0; m &= m - 1)
    {
        int i = 0; while (((m >> i) & 1) == 0) ++i;
        instKeys[i] = std::max (instKeys[i] - 1, 0);
        instGate (i);
    }
    keyInstrs[note] = 0;
}

template <int N>
void ModEngineT<N>::keysOff()
{
    markGate (kMixTracks); held[kMixTracks] = 0;
    for (auto& k : keyInstrs) k = 0;
    for (int i = 0; i < kMixInstruments; ++i) if (instKeys[i] != 0) { instKeys[i] = 0; instGate (i); }
}

template <int N>
void ModEngineT<N>::rebuildInstTracks()
{
    for (auto& m : instTracks) m = 0;
    for (int t = 0; t < kMixTracks; ++t) if (trackInstr[t] >= 0 && trackInstr[t] < kMixInstruments) instTracks[trackInstr[t]] |= 1u << t;
}

template <int N>
void ModEngineT<N>::noteOn (int track, int note, float vel, int instrument)
{
    // (item 32) the instrument's own notes (AUTO), counted apart - nothing below changes for NOTES FROM
    if (instrument >= 0 && instrument < kMixInstruments)
    {
        const int s = kNoteInstrBase + instrument;
        markNote (s);
        noteOfTrack[s] = note; velOfTrack[s] = std::clamp (vel, 0.0f, 1.0f); ++noteSerial[s];
        if (track >= 0 && track < kMixTracks)
        {
            const int was = trackInstr[track];
            if (was >= 0 && was != instrument) { instTracks[was] &= ~(1u << track); instGate (was); }   // (the track's note before it ends)
            trackInstr[track] = instrument;
            instTracks[instrument] |= 1u << track;
        }
        else if (note >= 0 && note < 128)
        {
            // a key: counted once per instrument it plays (the same key on the same instrument again retriggers, the count stays; the same
            // key on another instrument adds that one - both held until the key is let go). A key outside 0 .. 127 can't be let go: not held
            const uint64_t bit = (uint64_t) 1 << instrument;
            if ((keyInstrs[note] & bit) == 0) { keyInstrs[note] |= bit; ++instKeys[instrument]; }
        }
        instGate (instrument);
    }
    else if (track >= 0 && track < kMixTracks && trackInstr[track] >= 0)
    {
        const int was = trackInstr[track];
        trackInstr[track] = -1; instTracks[was] &= ~(1u << track); instGate (was);
    }
    // the track's own (if it's one), and ANY TRACK
    for (int t : { track >= 0 && track < kMixTracks ? track : (int) kMixTracks, (int) kMixTracks })
    {
        markNote (t);
        noteOfTrack[t] = note; velOfTrack[t] = std::clamp (vel, 0.0f, 1.0f); ++noteSerial[t];
        if (t == kMixTracks) break;
    }
    // (Test Build 6) the gate: a track holds one note at a time; the played keys are counted
    const int g = track >= 0 && track < kMixTracks ? track : (int) kMixTracks;
    markGate (g);
    if (g < kMixTracks) held[g] = 1;
    else held[kMixTracks] = std::min (held[kMixTracks] + 1, 1 << 16);
}

template <int N>
void ModEngineT<N>::permuteTracks (const std::array<int, kMixTracks>& perm)
{
    // the tracks only (index kMixTracks - ANY TRACK, the played keys - stays)
    bool done[kMixTracks] {};
    for (int s = 0; s < kMixTracks; ++s)
    {
        if (done[s]) continue;
        done[s] = true;
        for (int j = perm[(size_t) s]; j != s; j = perm[(size_t) j])
        {
            using std::swap;
            swap (noteOfTrack[s], noteOfTrack[j]); swap (velOfTrack[s], velOfTrack[j]); swap (noteSerial[s], noteSerial[j]);
            swap (prevSerial[s], prevSerial[j]); swap (held[s], held[j]); swap (level[s], level[j]);
            swap (noteAt[s], noteAt[j]); swap (gateAt[s], gateAt[j]); swap (notePrev[s], notePrev[j]); swap (heldPrev[s], heldPrev[j]);
            swap (velPrev[s], velPrev[j]); swap (trackInstr[s], trackInstr[j]);
            done[j] = true;
        }
    }
    rebuildInstTracks();   // (CP21 review: the instruments' track bits follow their tracks - the counts, and so the gates, don't change)
}

template <int N>
void ModEngineT<N>::noteOff (int track)
{
    markGate (track >= 0 && track < kMixTracks ? track : (int) kMixTracks);
    if (track >= 0 && track < kMixTracks) held[track] = 0;
    else held[kMixTracks] = std::max (held[kMixTracks] - 1, 0);
    if (track >= 0 && track < kMixTracks && trackInstr[track] >= 0)   // (item 32: its instrument's AUTO gate)
    {
        const int was = trackInstr[track];
        trackInstr[track] = -1; instTracks[was] &= ~(1u << track); instGate (was);
    }
}

template <int N>
bool ModEngineT<N>::gateOpenAt (int from, int64_t at) const
{
    auto h = [&] (int t) { return at < gateAt[t] ? heldPrev[t] : held[t]; };
    if ((from >= 0 && from < kMixTracks) || (from >= kNoteInstrBase && from < kNoteSources)) return h (from) > 0;
    for (int t = 0; t <= kMixTracks; ++t) if (h (t) > 0) return true;
    return false;
}

template <int N>
bool ModEngineT<N>::gateOpen (int from) const
{
    if ((from >= 0 && from < kMixTracks) || (from >= kNoteInstrBase && from < kNoteSources)) return held[from] > 0;
    for (int t = 0; t <= kMixTracks; ++t) if (held[t] > 0) return true;
    return false;
}

template <int N>
void ModEngineT<N>::setInstMacro (int ins, int k, float v)
{
    if (ins >= 0 && ins < kMixInstruments && k >= 0 && k < kInstMacros) instMacroAuto[ins][k] = v < 0 ? -1.0f : std::clamp (v, 0.0f, 1.0f);
}

template <int N>
void ModEngineT<N>::setMacro (int m, float v)
{
    if (m >= 0 && m < N)
    {
        const int64_t now = modClock + notePos;
        if (macroAt[m] != now) macroPrev[m] = macroAuto[m];
        macroAt[m] = now;
        macroAuto[m] = v < 0 ? -1.0f : std::clamp (v, 0.0f, 1.0f);
    }
}

template <int N>
void ModEngineT<N>::setParamAuto (int m, int param, float v)
{
    if (m >= 0 && m < N && param >= 0 && param < kModModParams)
    {
        const int64_t now = modClock + notePos;
        if (paramAt[m][param] != now) paramPrev[m][param] = paramAuto[m][param];
        paramAt[m][param] = now;
        paramAuto[m][param] = v < 0 ? -1.0f : std::clamp (v, 0.0f, 1.0f);
        autoEver = autoEver || v >= 0;
    }
}

template <int N>
void ModEngineT<N>::listen (int track, const float* L, const float* R, int n)
{
    if (track < 0 || track >= kMixTracks) return;
    float pk = 0;
    for (int i = 0; i < n; ++i) pk = std::max (pk, std::max (std::abs (L[i]), std::abs (R[i])));
    level[track] = pk;
}

template <int N>
void ModEngineT<N>::run (const ModSettings& s, int n, double bpm, const InstMacro (*instMacros)[kInstMacros])
{
    static_assert (N == kMods || true, "");
    const Modulator* view[N];
    if constexpr (N == kMods) { for (int m = 0; m < N; ++m) view[m] = &s.mod[m]; }
    else { static const Modulator off {}; for (int m = 0; m < N; ++m) view[m] = m < kMods ? &s.mod[m] : &off; }
    runView (view, nullptr, nullptr, n, bpm, instMacros);
}

template <int N>
void ModEngineT<N>::runView (const Modulator* const* mods, const int* instrOf, const int* linkBase, int n, double bpm, const InstMacro (*instMacros)[kInstMacros])
{
    constexpr bool whole = N <= 64;   // (the song's pool: its rows cleared and copied whole, exactly as before)
    auto M = [mods] (int m) -> const Modulator& { return *mods[m]; };
    auto linkTo = [linkBase] (int m, int target) { return target - kModModBase + (linkBase != nullptr ? linkBase[m] : 0); };
    auto isLink = [linkBase] (int m, int target) { return isModModTarget (target) && target - kModModBase + (linkBase != nullptr ? linkBase[m] : 0) < N; };
    const double bps = std::max (20.0, bpm) / 60.0;
    double dt = (double) n / sr;
    bool started = isPlaying && ! wasPlaying;
    if (! isPlaying && wasPlaying)
    {
        for (int t = 0; t < kMixTracks; ++t) { notePos = 0; markGate (t); held[t] = 0; }   // (Test Build 6: STOP lets go of the tracks' notes)
        for (int t = 0; t < kMixTracks; ++t) trackInstr[t] = -1;                           // (item 32: and the instruments' gates from them)
        for (int i = 0; i < kMixInstruments; ++i) if (instTracks[i] != 0) { instTracks[i] = 0; instGate (i); }
    }
    // (D8) modulator links: every modulator runs after the ones moving it (index order otherwise - a song with no links runs exactly as
    // before); its controls move by what those added this block (and by their automation). A link into a circle is ignored
    bool links = false, autos = false;
    // (PW.6) only the modulators that are on; one just switched off is put at rest here
    numLive = 0;
    // (PW.6, brief s27: unused modulators cost nothing) in the banks a source that moves nothing doesn't run at all - but the one the dock is
    // showing, and PW.5's five LFOs, which always drew on the random numbers S&H shares: leaving those out would change its songs' S&H
    const int watched = whole ? -1 : uiWatch.load (std::memory_order_relaxed);
    auto runs = [&] (int m)
    {
        const auto& md = M (m);
        if (! md.on()) return false;
        if (whole || m == watched || (m < kChanBank0 * kBankSources && m % kBankSources < kPw5BankLfos)) return true;
        for (const auto& r : md.route) if (r.valid()) return true;
        return false;
    };
    for (int m = 0; m < N; ++m)
    {
        if (runs (m))
        {
            live[numLive++] = m;
            if (! whole && lastSrc[m] == ModSource::Off) { std::memset (linkOff[m], 0, sizeof linkOff[m]); out[m] = 0; }   // (nothing left from when it was last on)
        }
        else if (lastSrc[m] != ModSource::Off || out[m] != 0) { out[m] = 0; lastSrc[m] = ModSource::Off; uiOut[m].store (0.0f, std::memory_order_relaxed); }
    }
    for (int li = 0; li < numLive && ! links; ++li)
        if (const int m = live[li]; true) for (const auto& r : M (m).route) if (r.valid() && isLink (m, r.target)) { links = true; break; }
    if (autoEver) for (int m = 0; m < N && ! autos; ++m) for (float a : paramAuto[m]) if (a >= 0.0f) { autos = true; break; }
    for (int i = 0; i < numLive; ++i) order[i] = live[i];
    int ignored = 0;
    bool stepped = false;
    // (D8; CP5 / CP6 and CP12 review B) with links, the modulators work in whole steps of kLinkStep samples on one fixed grid of the
    // engine's own sample count - computed when the block reaches a step, so up to kLinkStep - 1 samples ahead of the block's end - and
    // nothing about them depends on how the host or the tracker's ticks split the audio into blocks: a rate one moves advances the same,
    // a note triggers at the first step at or after it. Without links: once a block, exactly as before
    const bool grid = (links || onTimeline) && ! plantBlockRate;
    modClock += n;
    startPending = startPending || started;
    const int stepLen = grid ? kLinkStep : n;
    if (links)
    {
        for (int i = 0; i < numLive; ++i) { indeg[live[i]] = 0; placed[live[i]] = false; }
        for (int i = 0; i < numLive; ++i)
            if (const int m = live[i]; ! M (m).x.bypass)
                for (const auto& r : M (m).route)
                    if (r.valid() && isLink (m, r.target) && linkTo (m, r.target) != m) ++indeg[linkTo (m, r.target)];   // (one that doesn't run: its count is never read)
        int k = 0, first = 0;   // (first: every one before it is placed)
        while (k < numLive)
        {
            int pick = -1;
            while (first < numLive && placed[live[first]]) ++first;
            for (int i = first; i < numLive && pick < 0; ++i) if (! placed[live[i]] && indeg[live[i]] == 0) pick = live[i];
            if (pick < 0) break;   // (what is left is in a circle)
            placed[pick] = true; order[k++] = pick;
            if (! M (pick).x.bypass)
                for (const auto& r : M (pick).route)
                    if (r.valid() && isLink (pick, r.target) && linkTo (pick, r.target) != pick) --indeg[linkTo (pick, r.target)];
        }
        for (int i = 0; i < numLive; ++i) if (! placed[live[i]]) order[k++] = live[i];
    }
    for (int i = 0; i < numLive; ++i) orderPos[order[i]] = i;
    // (no grid: once a block - over what the grid hadn't already run ahead into, when links were just removed)
    const int64_t blockFrom = std::max (gridDone, modClock - n);
    bool firstStep = true;
    for (int done = 0; grid ? gridDone < modClock : firstStep; done += stepLen)
    {
    dt = (double) (grid ? kLinkStep : (int) std::max<int64_t> (0, modClock - blockFrom)) / sr;
    // (CP12 review B) with the grid, this step: from stepAt to stepAt + kLinkStep, its value the one at its end - notes and gates as they
    // were at its start, the song's position at its end (from where the block ends, at the song's tempo)
    const int64_t stepAt = grid && ! plantNoteAtBlock ? gridDone : INT64_MAX;
    const double ppqNow = grid ? songPpq + (double) (gridDone + kLinkStep - modClock) * std::max (0.0, bpm) / 60.0 / sr : songPpq;
    started = startPending; startPending = false;   // (a start counts once, at the first step computed after it)
    // (what the links add is a step's own: cleared for each step computed, and kept as it was by a block that computes none)
    if constexpr (whole)
    {
        if (grid) { std::memcpy (outPrev, out, sizeof out); std::memcpy (linkPrev, linkOff, sizeof linkOff); }
        if (links || autos) std::memset (linkOff, 0, sizeof linkOff);
    }
    else
        for (int i = 0; i < numLive; ++i)   // (the banks: the rows in use, not all 1820)
        {
            const int m = live[i];
            if (grid) { outPrev[m] = out[m]; std::memcpy (linkPrev[m], linkOff[m], sizeof linkOff[m]); }
            if (links || autos) std::memset (linkOff[m], 0, sizeof linkOff[m]);
        }
    const bool songJumped = started || std::abs (ppqNow - (lastPpq + dt * bps)) > 0.1;   // (PW.6: a start, a seek, a loop - for SONG in Hz)
    lastPpq = ppqNow;
    ignored = 0;
    firstStep = false; stepped = true;
    if (grid) gridDone += kLinkStep;
    for (int oi = 0; oi < numLive; ++oi)
    {
        const int m = order[oi];
        const auto& md = M (m);
        if (md.x.bypass) { out[m] = 0; uiOut[m].store (0.0f, std::memory_order_relaxed); continue; }   // (WP8: BYPASS - nothing moved, routes kept)
        // (Test Build 6) an ENV / MSEG just switched on starts idle: only a note in this block is its trigger, not one
        // played before it was on (the legacy sources keep their first-block behaviour)
        const bool freshNew = lastSrc[m] != md.source && (md.source == ModSource::Env || md.source == ModSource::Mseg);
        lastSrc[m] = md.source;
        float pe[kModParams];
        const float* p = md.p;
        if (links || autos)
        {
            for (int i = 0; i < kModParams; ++i)
            {
                pe[i] = md.p[i];
                if (! modModulatable (md.source, i)) continue;
                const float pa = autoAt (m, i, stepAt);
                const float base = pa >= 0.0f ? pa : md.p[i];
                pe[i] = std::clamp (base + (modLinkable (md.source, i) ? linkOff[m][i] : 0.0f), 0.0f, 1.0f);
            }
            p = pe;
        }
        const int owner = instrOf != nullptr && instrOf[m] >= 0 && instrOf[m] < kMixInstruments ? instrOf[m] : -1;
        const ModTrig tm = md.x.trig;
        const int byInstr = md.x.notesInstr >= 0 && md.x.notesInstr < kMixInstruments ? md.x.notesInstr : owner;
        const int nt = tm == ModTrig::Track ? (modNotesFrom (md) < 0 ? (int) kMixTracks : modNotesFrom (md))
                     : tm == ModTrig::Instrument ? (byInstr >= 0 ? kNoteInstrBase + byInstr : (int) kMixTracks)
                     : owner >= 0 && modFollowsNotes (md.source) ? kNoteInstrBase + owner : modNoteSource (md);   // (item 32: AUTO - an instrument's notes; MOD-V4: a bank's owner)
        // (PW.6) no notes start it: FREE, SONG, MANUAL, or INSTRUMENT with none to follow (its instrument deleted: never "any note" instead)
        const bool noNotes = tm == ModTrig::Free || tm == ModTrig::Song || tm == ModTrig::Manual || (tm == ModTrig::Instrument && byInstr < 0);
        bool byHand = false;
        if (const uint32_t rq = manualReq[m].load (std::memory_order_relaxed); rq != manualSeen[m]) { manualSeen[m] = rq; byHand = tm == ModTrig::Manual; }
        const int from = nt == kMixTracks ? -1 : nt;
        const bool due = noteAt[nt] <= stepAt;   // (without the grid always: as before)
        const bool gotNote = byHand || (! noNotes && due && (freshNew ? noteSerial[nt] != prevSerial[nt] : noteSerial[nt] != seenSerial[m]));
        if (due) seenSerial[m] = noteSerial[nt];
        float v = 0;
        switch (md.source)
        {
            case ModSource::Lfo:
            {
                const auto& x = md.x;
                const bool sync = p[2] > 0.5f, retrig = p[3] > 0.5f;
                const double beats = x.fullDivs ? modFullBeats (p[1]) : modBeats (p[1]);
                const double hz = sync ? bps / beats : freeHz (p[1]);
                bool wrapped = false;
                const bool struck = tm == ModTrig::Track || tm == ModTrig::Instrument || tm == ModTrig::Manual;   // (PW.6)
                const bool trig = tm == ModTrig::AsBefore ? (retrig ? gotNote : started) : struck ? gotNote : started;   // (Test Build 6: what DELAY / FADE and ONE-SHOT count from)
                if (x.oneShot)
                {
                    // (Test Build 6) one cycle from its trigger, then it holds where the cycle ended
                    if (trig) { phase[m] = 0; shotDone[m] = false; wrapped = true; }
                    else if (! shotDone[m]) { phase[m] += hz * dt; if (phase[m] >= 1.0) { phase[m] = 1.0; shotDone[m] = true; } }
                    else phase[m] = 1.0;
                }
                else if (tm != ModTrig::AsBefore && tm != ModTrig::Song)
                {
                    // (PW.6) FREE: round and round at its rate (Hz, or the tempo's), whatever the song or the notes do; TRACK, INSTRUMENT and
                    // MANUAL the same, from the start again at each trigger (several notes in one block: one restart)
                    if (struck && gotNote) { phase[m] = 0; wrapped = true; }
                    else { phase[m] += hz * dt; if (phase[m] >= 1.0) { phase[m] -= std::floor (phase[m]); wrapped = true; } }
                }
                else if (tm == ModTrig::Song && ! sync)
                {
                    // (PW.6) SONG in Hz: the phase the song's position gives (its beats at the tempo now) at a start, a seek or a loop, then on
                    // at its rate - so a tempo change bends nothing already running
                    if (isPlaying && songJumped) { const double c = ppqNow / bps * hz; phase[m] = c - std::floor (c); wrapped = true; }
                    else { phase[m] += hz * dt; if (phase[m] >= 1.0) { phase[m] -= std::floor (phase[m]); wrapped = true; } }
                }
                else if (sync && isPlaying && (! retrig || tm == ModTrig::Song))
                {
                    // locked to the song position
                    const double cyc = ppqNow / beats;
                    wrapped = std::floor (cyc) != holdPpq[m];
                    holdPpq[m] = std::floor (cyc);
                    phase[m] = cyc - std::floor (cyc);
                }
                else
                {
                    if (retrig && gotNote && tm == ModTrig::AsBefore) { phase[m] = 0; wrapped = true; }
                    else { phase[m] += hz * dt; if (phase[m] >= 1.0) { phase[m] -= std::floor (phase[m]); wrapped = true; } }
                }
                if (wrapped || (started && (tm == ModTrig::AsBefore || tm == ModTrig::Song))) sh[m] = random01();
                double ph = phase[m] + p[4];
                if (x.oneShot) { if (ph > 1.0) ph -= 1.0; }   // (the end of its one cycle is 1, not 0)
                else ph -= std::floor (ph);
                uiPos[m].store ((float) ph, std::memory_order_relaxed);
                v = modLfoWave (md, ph, sh[m]);   // (WP8: shared with the device panel's graph)
                // (Test Build 6) DELAY / FADE scale the wave from its trigger, UNIPOLAR lifts it to 0 .. 1, OFFSET moves it
                if (trig) trigAge[m] = 0.0; else trigAge[m] += dt;
                float depth = 1.0f;
                if (x.delay > 0.0f || x.fade > 0.0f)
                {
                    const double d = modLfoTime (x.delay, sync, bps), f = modLfoTime (x.fade, sync, bps);
                    const double age = trigAge[m];
                    depth = age < d ? 0.0f : f > 0.0 ? (float) std::min (1.0, (age - d) / f) : 1.0f;
                }
                v = modLfoFinish (x, v, depth);
                break;
            }
            case ModSource::Follower:
            {
                const float lvl = level[choice (p[0], kMixTracks)];
                const double att = std::pow (100.0, (double) p[1]) * 0.001, rel = 20.0 * std::pow (100.0, (double) p[2]) * 0.001;
                const float c = (float) std::exp (-dt / (lvl > env[m] ? att : rel));
                env[m] = lvl + (env[m] - lvl) * c;
                v = std::clamp (env[m] * (float) std::pow (10.0, 24.0 * p[3] / 20.0), 0.0f, 1.0f);
                break;
            }
            case ModSource::Stepper:
            {
                const auto& x = md.x;
                const double beats = modBeats (p[0]);
                const int steps = modStepCount (md);   // (Test Build 6: 1 .. 32 with its own count, else the STEPS knob as before)
                const bool retrig = p[3] > 0.5f;
                double pos;
                if (x.oneShot)
                {
                    // (Test Build 6) once through its steps from its trigger (a note with RETRIG, else PLAY), then it holds the last
                    if (retrig ? gotNote : started) { phase[m] = 0; shotDone[m] = false; }
                    else if (! shotDone[m]) { phase[m] += bps / beats * dt; if (phase[m] >= steps) shotDone[m] = true; }
                    pos = shotDone[m] ? (double) (steps - 1) : phase[m];
                }
                else if (isPlaying && ! retrig) pos = ppqNow / beats;
                else
                {
                    if (retrig && gotNote) phase[m] = 0;
                    else phase[m] += bps / beats * dt;
                    pos = phase[m];
                }
                int idx;
                if (x.swing > 0.0f && ! (x.oneShot && shotDone[m]))
                {
                    // (Test Build 6) SWING: each pair of steps split (1 + s) : (1 - s), s up to 0.5 (75 : 25)
                    const double sw = 0.5 * std::clamp ((double) x.swing, 0.0, 1.0);
                    const double pair = std::floor (pos * 0.5), fr = pos - 2.0 * pair;
                    idx = (int) (2.0 * pair) + (fr < 1.0 + sw ? 0 : 1);
                }
                else idx = (int) std::floor (pos);
                idx = (idx % steps + steps) % steps;
                lastStep[m] = idx;
                uiStep[m].store (idx, std::memory_order_relaxed);
                const float tgt = modStepValue (md, idx);
                if (p[2] <= 0.001f) glideOut[m] = tgt;
                else
                {
                    const double tau = p[2] * beats / bps;
                    glideOut[m] = tgt + (glideOut[m] - tgt) * (float) std::exp (-dt / tau);
                }
                v = glideOut[m];
                break;
            }
            case ModSource::Random:
            {
                const bool sync = p[1] > 0.5f;
                const double beats = modBeats (p[0]);
                const double hz = sync ? bps / beats : freeHz (p[0]);
                bool wrapped = false;
                if (sync && isPlaying)
                {
                    const double cyc = std::floor (ppqNow / beats);
                    wrapped = cyc != holdPpq[m];
                    holdPpq[m] = cyc;
                }
                else { phase[m] += hz * dt; if (phase[m] >= 1.0) { phase[m] -= std::floor (phase[m]); wrapped = true; } }
                if (wrapped || started) target[m] = random01() * 2.0f - 1.0f;
                if (p[2] <= 0.001f) glideOut[m] = target[m];
                else
                {
                    const double tau = p[2] / hz;
                    glideOut[m] = target[m] + (glideOut[m] - target[m]) * (float) std::exp (-dt / tau);
                }
                v = glideOut[m];
                break;
            }
            case ModSource::Key:
            {
                const int lo = noteOf (p[0]), hi = noteOf (p[1]);
                const int note = due ? noteOfTrack[nt] : notePrev[nt];
                v = hi == lo ? (note >= lo ? 1.0f : 0.0f) : std::clamp ((float) (note - lo) / (float) (hi - lo), 0.0f, 1.0f);
                break;
            }
            case ModSource::Velocity: v = due ? velOfTrack[nt] : velPrev[nt]; break;
            case ModSource::Macro:    { const float ma = stepAt < macroAt[m] ? macroPrev[m] : macroAuto[m]; v = ma >= 0 ? ma : p[0]; break; }
            case ModSource::Env:
            {
                // (Test Build 6) ADSR: attack (a straight rise from where it is, so a retrigger never jumps), decay and
                // release exponential (each done in its time), sustain while the note is held (GATE) - ONE-SHOT goes on to
                // its release after the decay. A note that ends during the attack finishes the attack first.
                const bool oneShot = p[5] > 0.5f;
                const bool gate = tm == ModTrig::Manual ? manualDown[m].load (std::memory_order_relaxed) : ! noNotes && gateOpenAt (from, stepAt);
                if (freshNew) { envStage[m] = 0; envVal[m] = 0.0f; stageAge[m] = 0; relPending[m] = false; }
                // (PW.6) DELAY (stage 5: where it is, until its time) and HOLD (stage 6: at its top); let go in DELAY or ATTACK, the attack ends first
                if (gotNote) { envStage[m] = md.x.envDelay > 0.0f ? 5 : 1; stageAge[m] = 0; relPending[m] = false; }
                if (! oneShot && ! gate)
                {
                    if (envStage[m] == 1 || envStage[m] == 5) relPending[m] = true;
                    else if (envStage[m] == 2 || envStage[m] == 3 || envStage[m] == 6) { envStage[m] = 4; stageAge[m] = 0; }
                }
                const float sus = std::clamp (p[2], 0.0f, 1.0f);
                double t = dt;
                for (int guard = 0; t > 0.0 && guard < 8; ++guard)
                {
                    if (envStage[m] == 1)
                    {
                        const double a = modEnvSeconds (p[0]);
                        const double need = a <= 0.0 ? 0.0 : (1.0 - envVal[m]) * a;
                        if (const float cv = md.x.envCurve[0]; cv != 0.0f && a > 0.0)
                        {
                            // (PW.6) bent: where it is on the curve, moved on in time (+ slow then fast, - fast then slow)
                            const double k = 5.0 * cv, ek = std::exp (k) - 1.0;
                            const double u = std::log1p (std::clamp ((double) envVal[m], 0.0, 1.0) * ek) / k, left = (1.0 - u) * a;
                            if (left > t) { envVal[m] = (float) ((std::exp (k * (u + t / a)) - 1.0) / ek); t = 0; continue; }
                            t -= left; envVal[m] = 1.0f; envStage[m] = relPending[m] ? 4 : md.x.envHold > 0.0f ? 6 : 2; relPending[m] = false; stageAge[m] = 0;
                            continue;
                        }
                        if (need <= t) { t -= need; envVal[m] = 1.0f; envStage[m] = relPending[m] ? 4 : md.x.envHold > 0.0f ? 6 : 2; relPending[m] = false; stageAge[m] = 0; }
                        else { envVal[m] += (float) (t / a); t = 0; }
                    }
                    else if (envStage[m] == 2)
                    {
                        const double d = modEnvSeconds (p[1]);
                        const double step = std::min (t, std::max (0.0, d - stageAge[m]));
                        if (d > 0.0) envVal[m] = sus + (envVal[m] - sus) * envFall (md.x.envCurve[1], stageAge[m], step, d);
                        stageAge[m] += step; t -= step;
                        if (stageAge[m] >= d) { envVal[m] = sus; envStage[m] = oneShot || ! gate ? 4 : 3; stageAge[m] = 0; }
                    }
                    else if (envStage[m] == 5 || envStage[m] == 6)
                    {
                        const double d = modEnvSeconds (envStage[m] == 5 ? md.x.envDelay : md.x.envHold);
                        const double step = std::min (t, std::max (0.0, d - stageAge[m]));
                        stageAge[m] += step; t -= step;
                        if (stageAge[m] >= d) { envStage[m] = envStage[m] == 5 ? 1 : 2; stageAge[m] = 0; }
                    }
                    else if (envStage[m] == 3) { envVal[m] = sus; t = 0; }
                    else if (envStage[m] == 4)
                    {
                        const double r = modEnvSeconds (p[3]);
                        const double step = std::min (t, std::max (0.0, r - stageAge[m]));
                        if (r > 0.0) envVal[m] *= envFall (md.x.envCurve[2], stageAge[m], step, r);
                        stageAge[m] += step; t -= step;
                        if (stageAge[m] >= r) { envVal[m] = 0.0f; envStage[m] = 0; stageAge[m] = 0; }
                    }
                    else t = 0;   // idle
                }
                v = envVal[m];
                break;
            }
            case ModSource::Mseg:
            {
                // (Test Build 6) the drawn shape over LENGTH: once from its trigger (a note with RETRIG, else PLAY) and then
                // its last point; LOOP round and round (synced and not retriggered: locked to the song, as an LFO); a
                // SUSTAIN point holds it while the note is held
                const auto& x = md.x;
                const bool sync = p[1] > 0.5f, loop = p[2] > 0.5f, retrig = p[3] > 0.5f;
                const double beats = modBeats (p[0]);
                const double len = std::max (1e-4, sync ? beats / bps : modMsegSeconds (p[0]));
                if (freshNew) msegPos[m] = 1.0;
                if (retrig ? gotNote : started) msegPos[m] = 0.0;
                if (loop && sync && isPlaying && ! retrig) { const double c = ppqNow / beats; msegPos[m] = c - std::floor (c); }
                else
                {
                    const double adv = dt / len;
                    const bool hold = ! loop && x.sustainPt >= 0 && x.sustainPt < x.numPts && gateOpenAt (from, stepAt);
                    const double ts = hold ? (double) x.pts[x.sustainPt].t : 2.0;
                    if (hold && msegPos[m] <= ts) msegPos[m] = std::min (msegPos[m] + adv, ts);
                    else msegPos[m] += adv;
                    if (loop) msegPos[m] -= std::floor (msegPos[m]);
                    else msegPos[m] = std::min (msegPos[m], 1.0);
                }
                v = (float) modShapeAt (x, msegPos[m]);
                break;
            }
            default: break;
        }
        out[m] = v;
        uiOut[m].store (v, std::memory_order_relaxed);
        // (D8) its links: added to the controls of the modulators after it (one before it - only in a circle - is not moved)
        if (links)
            for (const auto& r : md.route)
            {
                if (! r.valid() || r.off || ! isLink (m, r.target) || r.param < 0 || r.param >= kModModParams) continue;
                const int t = linkTo (m, r.target);
                if (! M (t).on() || (! whole && ! runs (t))) continue;   // (nothing of it runs)
                if (orderPos[t] <= orderPos[m]) { ++ignored; continue; }
                linkOff[t][r.param] += v * effAmount (m, (int) (&r - md.route), r.amount, links || autos, nullptr, stepAt);
            }
    }
    }   // (the steps)
    if (! grid) gridDone = modClock;
    if (stepped) uiLinksIgnored.store (ignored, std::memory_order_relaxed);
    notePos = 0;   // (the next notes: from where the next block starts)
    wasPlaying = isPlaying;
    for (int t = 0; t < kNoteSources; ++t) prevSerial[t] = noteSerial[t];

    // what the routes add. (CP12 review B) With the grid: at the block's last sample - between the step before and the last step computed
    // (that one up to kLinkStep - 1 samples ahead), so what is applied doesn't lead by however far the steps ran ahead of this block
    const float frac = grid && ! plantLead ? 1.0f - (float) (gridDone - modClock) / (float) kLinkStep : 1.0f;
    std::memset (slotModded, 0, sizeof slotModded);
    std::memset (slotOffset, 0, sizeof slotOffset);
    for (auto& st : stripMul) for (auto& x : st) x = 1.0f;
    for (auto& st : groupMul) for (auto& x : st) x = 1.0f;
    for (auto& b : groupBal) b = 0.0f;
    for (auto& sp : stripPan) sp = 0.0f;
    for (auto& f : stripPanModded) f = false;
    for (auto& im : instMul) im[0] = im[1] = 1.0f;
    for (auto& ip : instPan) ip = 0.0f;
    for (auto& f : instModded) f = false;
    for (auto& f : instShapeOn) f = 0;
    for (int r = 0; r < kReturns; ++r) { retMul[r] = 1.0f; retBal[r] = 0.0f; }
    masterMul = 1.0f;
    std::memset (eqModded, 0, sizeof eqModded);
    groupSendRouted = 0;
    pluginSets.clear();
    instSets.clear();
    for (int li = 0; li < numLive; ++li)
    {
        const int m = live[li];
        const auto& md = M (m);
        if (md.x.bypass) continue;
        for (const auto& r : md.route)
        {
            if (! r.valid() || r.missing || r.off) continue;   // (MOD-V4 C: a hosted parameter not found by its ID moves nothing)
            if (r.target < kTotalSlots && fxGone (r.target, r.fxId)) continue;   // (its effect gone: not redirected)
            const int rk = (int) (&r - md.route);
            const int64_t lastAt = grid && ! plantNoteAtBlock ? gridDone - kLinkStep : INT64_MAX;   // (the last step's start)
            float v = out[m] * effAmount (m, rk, r.amount, links || autos, nullptr, lastAt);
            if (grid && frac < 1.0f)
            {
                const float vp = outPrev[m] * effAmount (m, rk, r.amount, true, linkPrev, lastAt == INT64_MAX ? lastAt : lastAt - kLinkStep);
                v = vp + (v - vp) * frac;
            }
            if (r.target < kTotalSlots)
            {
                if (r.param < kFxParams) { slotOffset[r.target][r.param] += v; slotModded[r.target] = true; }
                if (pluginSets.size() < pluginSets.capacity()) pluginSets.push_back ({ r.target, r.param, std::clamp (r.base + v, 0.0f, 1.0f), r.base, v });
            }
            else if (r.target >= kModStripBase && r.target < kModStripBase + kMixTracks && r.param < kModStripParams)
                stripMul[r.target - kModStripBase][r.param] *= std::max (0.0f, 1.0f + v);
            else if (r.target >= kModStripBase && r.target < kModStripBase + kMixTracks && r.param == kModStripPan)   // (MOD-V4: a track's PAN)
            {
                stripPan[r.target - kModStripBase] += v;
                stripPanModded[r.target - kModStripBase] = true;
            }
            else if (isGroupStripTarget (r.target) && r.param >= 0 && r.param < kModGroupStripParams)   // (CP16 review s7)
            {
                const int g = r.target - kModGroupStripBase;
                if (r.param < 3) groupMul[g][r.param] *= std::max (0.0f, 1.0f + v);
                else groupBal[g] += v;
                if (r.param == 1 || r.param == 2) groupSendRouted |= 1u << (g * kReturns + r.param - 1);
            }
            else if (r.target >= kAutoInstrumentBase && r.target < kAutoInstrumentBase + kMixInstruments && r.param >= 0 && r.param < (1 << 20))   // (MOD-V4: its own parameter)
            {
                if (instSets.size() < instSets.capacity()) instSets.push_back ({ r.target - kAutoInstrumentBase, r.param, v, r.base });
            }
            else if (isInstStripTarget (r.target) && r.target - kModInstStripBase < kMixInstruments && r.param >= 0 && r.param < kModInstStripParams)   // (MOD-V4, M-11)
            {
                const int i = r.target - kModInstStripBase;
                if (r.param >= kModInstStripGains)   // (PW.6 corrections, R01: its filter, envelopes, WIDTH)
                {
                    const int k = r.param - kModInstStripGains;
                    if ((instShapeOn[i] >> k & 1u) == 0) { instShape[i][k] = 0.0f; instShapeOn[i] |= 1u << k; }
                    instShape[i][k] += v;
                    continue;
                }
                if (r.param < 2) instMul[i][r.param] *= std::max (0.0f, 1.0f + v);
                else instPan[i] += v;
                instModded[i] = true;
            }
            else if (isReturnStripTarget (r.target) && r.param >= 0 && r.param < kModReturnStripParams)   // (MOD-V4: a return's VOLUME / BALANCE)
            {
                const int k = r.target - kModReturnStripBase;
                if (r.param == 0) retMul[k] *= std::max (0.0f, 1.0f + v); else retBal[k] += v;
            }
            else if (r.target == kModMasterStrip && r.param == 0) masterMul *= std::max (0.0f, 1.0f + v);   // (MOD-V4: the master's VOLUME)
            else if (isEqTarget (r.target) && r.param >= 0 && r.param < kModEqParams)   // (MOD-V4: an EQ point's FREQ / GAIN / Q)
            {
                const int c = r.target - kModEqBase;
                if (! eqModded[c]) { std::fill (eqOff[c], eqOff[c] + kModEqParams, 0.0f); eqModded[c] = true; }
                eqOff[c][r.param] += v;
            }
        }
    }
    // the instruments' MACRO knobs, the same way
    if (instMacros != nullptr)
        for (int ins = 0; ins < kMixInstruments; ++ins)
            for (int k = 0; k < kInstMacros; ++k)
            {
                const auto& im = instMacros[ins][k];
                if (im.routes() == 0) continue;
                const float val = instMacroAuto[ins][k] >= 0 ? instMacroAuto[ins][k] : im.value;
                for (const auto& r : im.route)
                {
                    if (! r.valid() || r.target >= kTotalSlots) continue;
                    if (fxGone (r.target, r.fxId)) continue;   // (mixer stage 1)
                    const float v = val * r.amount;
                    if (r.param < kFxParams) { slotOffset[r.target][r.param] += v; slotModded[r.target] = true; }
                    if (pluginSets.size() < pluginSets.capacity()) pluginSets.push_back ({ r.target, r.param, std::clamp (r.base + v, 0.0f, 1.0f), r.base, v });
                }
            }
}
// (MOD-V4 A) the two engines: the song's pool, and the banks
template class ModEngineT<kMods>;
template class ModEngineT<kModBankSlots>;
} // namespace prv
