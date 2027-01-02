// Paula's Revenge - (PW.21, 2 January 2027) HOW A NEW NOTE STARTS A BUILT-IN SYNTH: what each does by itself (measured), ENV START, OSC PHASE, clicks, saving. No Paula / Akai playback in it
#include <JuceHeader.h>
#include "../Source/SongFile.h"
#include "../Source/AutosaveFile.h"
#include "../Source/engine/StretchSync.h"
#include "../Source/engine/AcidSynth.h"
#include "../Source/engine/BuiltinSynths.h"
#include "../Source/engine/CraftySynth.h"
#include "../Source/engine/DrumSynth.h"
#include "../Source/engine/DrumLab.h"
#include "../Source/engine/HelixSynth.h"
#include "../Source/engine/MorphSynth.h"
#include "../Source/engine/PadSynth.h"
#include "../Source/engine/Player.h"
#include "../Source/engine/RaveSynth.h"
#include "../Source/engine/ReeseSynth.h"
#include "../Source/engine/RomSynth.h"
#include "../Source/engine/RomBank.h"
#include "../Source/engine/Tg101Synth.h"
#include <functional>
namespace
{
using namespace prv; using synthstart::Env; using synthstart::Phase;
int bad = 0, count = 0; juce::StringArray wrong;
void check (const char* what) { ++count; if (! wrong.isEmpty()) ++bad; std::printf ("%s %s%s\n", wrong.isEmpty() ? "PASS" : "FAIL", what, wrong.isEmpty() ? "" : (" - WRONG: " + wrong.joinIntoString ("; ")).toRawUTF8()); wrong.clear(); }
void say (bool ok, const juce::String& what) { if (! ok) wrong.add (what); }
constexpr int kRate = 48000;
const char* const kKeys[] = { kSubKey, kReeseKey, kAcidKey, kTg101Key, kRaveKey, kMorphKey, kPadKey, kRomKey, kGrainKey, kHelixKey, kCraftyKey };
// a control by its section and name
int idx (const std::string& key, const char* name, const char* section = "") { const auto& ps = builtinParams (key); for (size_t i = 0; i < ps.size(); ++i) if (std::string (ps[i].name) == name && std::string (ps[i].section).find (section) != std::string::npos) return (int) i; return -1; }
std::shared_ptr<const RomBank> bank() { static const auto b = [] { RomZone z; z.name = "SINE"; z.root = 60; z.rate = kRate; z.data.resize (48000); for (int i = 0; i < 48000; ++i) z.data[(size_t) i] = (int16_t) (16000 * std::sin (6.283185307179586 * i * 262.0 / 48000.0)); z.loopStart = 0; z.loopEnd = 47999; return romWithTone (nullptr, 0, { z }, "SINE"); }(); return b; }
// a plain, lasting sound: every level up, no LFO, no filter sweep, no effects, a short attack
std::vector<float> plain (const std::string& key)
{
    auto v = builtinDefaults (key); const auto& ps = builtinParams (key);
    for (size_t i = 0; i < ps.size(); ++i)
    {
        const std::string n = ps[i].name, sec = ps[i].section; const bool amp = sec.find ("ENV") != std::string::npos || sec.find ("ENVELOPE") != std::string::npos;
        if (n == "SUSTAIN") v[i] = 100; if (n == "ATTACK" && amp) v[i] = 2; if (n == "CHORUS" || n == "ECHO" || n == "REVERB" || n == "DRIFT" || n == "MOVE" || n == "LFO1 AMT" || n == "DEPTH" || n == "WOBBLE" || n == "VIBRATO" || n == "SPRAY") v[i] = 0;
        if (n == "CHORD") v[i] = 0; if (n == "VEL>MORPH") v[i] = 0;
    }
    return v;
}
struct Out { std::vector<float> l; };
struct Key { int at, note; bool on; int vel = 127; };
std::unique_ptr<PluginSynth> synth (const std::string& key, const std::vector<float>& v) { auto s = std::make_unique<Song>(); auto& in = s->instruments[0]; makeBuiltin (in, key); writeBuiltinState (in, v); in.rom = bank(); auto p = createBuiltinSynth (in, kRate); p->update (in); p->updateSong (*s); return p; }
std::vector<float> play (PluginSynth& s, const std::vector<Key>& keys, int n, int block = 256) { std::vector<float> l ((size_t) n), r ((size_t) n); for (int i = 0; i < n; i += block) { const int m = std::min (block, n - i); for (const auto& k : keys) if (k.at >= i && k.at < i + m) { if (k.on) s.noteOn (k.note, k.vel, k.at - i); else s.noteOff (k.note, k.at - i); } s.render (l.data() + i, r.data() + i, m); } return l; }
std::vector<float> run (const std::string& key, const std::vector<float>& v, const std::vector<Key>& keys, int n, int block = 256) { auto s = synth (key, v); return play (*s, keys, n, block); }
double rms (const std::vector<float>& x, int a, int b) { double e = 0; a = std::max (0, a); b = std::min (b, (int) x.size()); for (int i = a; i < b; ++i) e += x[(size_t) i] * x[(size_t) i]; return std::sqrt (e / std::max (1, b - a)); }
double peak (const std::vector<float>& x, int a, int b) { double m = 0; for (int i = std::max (0, a); i < std::min (b, (int) x.size()); ++i) m = std::max (m, (double) std::abs (x[(size_t) i])); return m; }
double step (const std::vector<float>& x, int a, int b) { double m = 0; for (int i = std::max (1, a); i < std::min (b, (int) x.size()); ++i) m = std::max (m, (double) std::abs (x[(size_t) i] - x[(size_t) i - 1])); return m; }
bool same (const std::vector<float>& x, int a, int b, int n, double tol) { double d = 0, m = 0; for (int i = 0; i < n; ++i) { d = std::max (d, (double) std::abs (x[(size_t) (a + i)] - x[(size_t) (b + i)])); m = std::max (m, (double) std::abs (x[(size_t) (b + i)])); } return m > 1e-3 && d <= tol * m; }
std::vector<float> with (const std::string& key, Env e, Phase ph, std::function<void (std::vector<float>&)> set = {})
{
    auto v = plain (key); const auto* w = synthstart::whereFor (key.c_str()); if (w != nullptr) { for (int c = 0; c < 3; ++c) { if (synthstart::envOf (*w, (float) c) == e) { v[(size_t) w->env] = (float) c; break; } } if (w->phase >= 0) for (int c = 0; c < 3; ++c) if (synthstart::phaseOf (*w, (float) c) == ph) { v[(size_t) w->phase] = (float) c; break; } }
    if (set) set (v); return v;
}
}
int main()
{
    std::setvbuf (stdout, nullptr, _IONBF, 0); constexpr int T = 36000, ms = kRate / 1000, N = T + 24000;
    auto name = [] (const std::string& k) { return juce::String (k).fromFirstOccurrenceOf (":", false, false); };
    auto attack = [] (const std::string& key, std::vector<float>& v, float t) { const auto& ps = builtinParams (key); for (size_t i = 0; i < ps.size(); ++i) if (std::string (ps[i].name) == "ATTACK" && std::string (ps[i].section).find ("FILTER ENV") == std::string::npos && std::string (ps[i].section).find ("MORPH ENV") == std::string::npos) v[i] = std::clamp (t, ps[i].min, ps[i].max); };
    auto let = [] (const std::string& key, std::vector<float>& v, float t) { const auto& ps = builtinParams (key); for (size_t i = 0; i < ps.size(); ++i) if (std::string (ps[i].name) == "RELEASE" && ps[i].unit[0] == 'M') v[i] = std::clamp (t, ps[i].min, ps[i].max); };
    const std::vector<Key> tied { { 0, 48, true }, { T, 48, false }, { T, 55, true } }, over { { 0, 48, true }, { T, 55, true }, { T + 30 * ms, 48, false } };
    // what each does by itself: the table of docs/engineering/PW21_SYNTH_STARTS.md. Level: 10 to 25 ms into the new note, with a 400 ms attack, against the 20 ms before it. Waves: is a note the same as one played elsewhere
    {
        struct Is { const char* key; int mode; bool tied, over, alike; }; const std::vector<Is> is {   // (true: the envelope goes on from where it is; the waves are the same every time)
            { kSubKey, 0, true, true, false }, { kSubKey, 1, true, true, false }, { kSubKey, 2, true, true, false }, { kSubKey, 3, false, true, true }, { kReeseKey, 0, true, true, false }, { kReeseKey, 1, true, true, false }, { kReeseKey, 2, true, true, false }, { kReeseKey, 3, false, true, false }, { kAcidKey, -1, true, true, false }, { kTg101Key, -1, true, true, false },
            { kRaveKey, -1, false, true, false }, { kMorphKey, -1, false, true, false }, { kPadKey, -1, false, true, false }, { kRomKey, -1, false, true, true }, { kGrainKey, -1, false, true, false }, { kHelixKey, 0, false, true, false }, { kHelixKey, 1, false, true, false }, { kHelixKey, 2, false, true, false }, { kCraftyKey, -1, true, true, false } };
        for (const auto& e : is)
        {
            const std::string key (e.key); auto set = [&] (float a) { auto v = plain (key); attack (key, v, a); let (key, v, 5); if (key == kCraftyKey) { v[(size_t) idx (key, "ATTACK", "AMP EG")] = a > 10 ? 90.0f : 0.0f; v[(size_t) idx (key, "RELEASE", "AMP EG")] = 5; } if (e.mode >= 0) v[key == kHelixKey ? (size_t) idx (key, "MODE", "VOICE") : 0] = (float) e.mode; return v; };
            double lv[2]; int k = 0; for (const auto* how : { &tied, &over }) { const auto x = run (key, set (400), *how, N); lv[k++] = rms (x, T + 10 * ms, T + 25 * ms) / std::max (1e-9, rms (x, T - 20 * ms, T)); }
            auto s = synth (key, set (2)); const int gap = 71003; const auto x = play (*s, { { 0, 48, true }, { 9000, 48, false }, { gap, 48, true }, { gap + 9000, 48, false } }, gap + 20000); const bool alike = same (x, 0, gap, 6000, 0.02);
            std::printf ("  %-7s %-7s tied %3.0f%%, overlapping %3.0f%%, every note's waves %s\n", name (key).toRawUTF8(), e.mode < 0 ? "" : ("MODE " + juce::String (e.mode)).toRawUTF8(), lv[0] * 100, lv[1] * 100, alike ? "the same" : "different");
            say ((lv[0] > 0.5) == e.tied && (lv[1] > 0.5) == e.over && alike == e.alike, name (key) + " MODE " + juce::String (e.mode) + " isn't as written down");
        }
        check ("measured: how each synth starts a note by itself, as PW21_SYNTH_STARTS.md says");
    }
    // AS NOW is what it always was: settings without the two controls play the same to the bit, whatever is played
    for (const auto& w : synthstart::kWhere)
    {
        auto song = std::make_unique<Song>(); auto& in = song->instruments[0]; makeBuiltin (in, w.key); auto v = plain (w.key); auto older = v; older.resize ((size_t) w.env); std::vector<uint8_t> st; { const uint32_t n = (uint32_t) w.env; st.resize (8 + n * 4); std::memcpy (st.data(), "SYN1", 4); std::memcpy (st.data() + 4, &n, 4); std::memcpy (st.data() + 8, v.data(), n * 4); auto one = in; writeBuiltinState (one, v); say (one.pluginState == st, name (w.key) + ": its settings aren't written as before"); }
        const std::vector<Key> keys { { 0, 40, true }, { 3000, 47, true }, { 3500, 40, false }, { 6000, 47, false }, { 6000, 47, true }, { 7000, 52, true }, { 9000, 47, false }, { 12000, 52, false } };
        std::vector<float> x[2]; for (int k = 0; k < 2; ++k) { auto one = in; one.rom = bank(); if (k == 0) writeBuiltinState (one, v); else one.pluginState = st; auto p = createBuiltinSynth (one, kRate); p->update (one); x[k] = play (*p, keys, 20000); say (! synthstart::used (one.pluginKey, one.pluginState), name (w.key) + " says they are used"); } say (x[0] == x[1] && peak (x[0], 0, 20000) > 0.01, name (w.key));
    }
    check ("AS NOW is the default: a song from before them reads it and plays the same to the bit");
    // FROM ZERO
    for (const char* key : { kSubKey, kReeseKey, kAcidKey, kTg101Key, kGrainKey }) for (int mode = 0; mode < (key == std::string (kSubKey) || key == std::string (kReeseKey) ? 4 : 1); ++mode) for (auto ph : { Phase::AsNow, Phase::Restart }) for (const auto* how : { &tied, &over })
    {
        const std::string k (key); const bool slide = k == kAcidKey && how == &over; const bool many = k == kGrainKey || mode == 3; const auto at = name (key) + " MODE " + juce::String (mode) + (ph == Phase::Restart ? " RESTART" : "") + (how == &over ? " overlapping" : ""); if (many && how == &over) continue;   // (many voices: the note still held sounds on)
        auto keys = *how; if (many) keys = { { 0, 48, true }, { T, 48, false }, { T, 48, true } };
        auto set = [&] (float a) { return [&, a] (std::vector<float>& v) { attack (k, v, a); if (mode > 0) v[0] = (float) mode; }; };
        const auto slow = run (k, with (k, Env::FromZero, ph, set (300)), keys, N); const double was = rms (slow, T - 20 * ms, T), now = rms (slow, T + 12 * ms, T + 22 * ms), then = rms (slow, T + 420 * ms, T + 470 * ms);
        if (slide) say (now > was * 0.6, at + ": a slide isn't a new attack"); else say (now < was * 0.35 && then > was * 0.5, at + ": " + juce::String (now / was, 2) + " of the level, then " + juce::String (then / was, 2));
        const auto fast = run (k, with (k, Env::FromZero, ph, set (0.5f)), keys, N); if (k != kGrainKey) say (rms (fast, T + 2 * ms, T + 12 * ms) > rms (fast, T + 100 * ms, T + 150 * ms) * 0.5, at + ": a short attack is held back: " + juce::String (rms (fast, T + 2 * ms, T + 12 * ms) / rms (fast, T + 100 * ms, T + 150 * ms), 2));
    }
    check ("FROM ZERO: every new note's envelope starts at nothing, in every MODE, tied or overlapping; a short attack stays short; ACID's slides stay slides");
    // LEGATO
    for (const char* key : { kSubKey, kReeseKey, kTg101Key, kRaveKey, kMorphKey, kPadKey, kRomKey, kGrainKey }) for (int mode = 0; mode < (key == std::string (kSubKey) || key == std::string (kReeseKey) ? 4 : 1); ++mode)
    {
        const std::string k (key); const auto at = name (key) + " MODE " + juce::String (mode); auto set = [&] (std::vector<float>& v) { attack (k, v, 300); const int rel = idx (k, "RELEASE"); const auto& ps = builtinParams (k); for (size_t i = 0; i < ps.size(); ++i) if (std::string (ps[i].name) == "RELEASE") v[i] = std::max (ps[i].min, 20.0f); (void) rel; if (mode > 0) v[0] = (float) mode; };
        const auto x = run (k, with (k, Env::Legato, Phase::AsNow, set), tied, N); const double was = rms (x, T - 20 * ms, T), now = rms (x, T + 15 * ms, T + 35 * ms) / std::max (1e-9, rms (x, T + 350 * ms, T + 400 * ms)) * was; say (now > was * 0.6, at + ": " + juce::String (now / was, 2) + " of the level");
        const auto gap = run (k, with (k, Env::Legato, Phase::AsNow, set), { { 0, 48, true }, { T - 9600, 48, false }, { T, 55, true } }, N); say (rms (gap, T + 5 * ms, T + 15 * ms) < was * 0.35, at + ": after a rest it must start afresh, " + juce::String (rms (gap, T + 5 * ms, T + 15 * ms) / was, 2));
        const auto two = run (k, with (k, Env::Legato, Phase::AsNow, set), { { T, 48, true }, { T, 55, true } }, N); say (rms (two, T + 5 * ms, T + 15 * ms) < was * 0.5, at + ": notes that start together aren't legato");
    }
    check ("LEGATO: a note that overlaps or follows at once goes on with the envelope; after a rest, and in a chord struck together, it starts afresh");
    // OSC PHASE
    for (const auto& w : synthstart::kWhere) if (w.phase >= 0)
    {
        const std::string k (w.key); const auto at = name (k); auto two = [&] (Phase ph, bool tie) { auto s = synth (k, with (k, Env::AsNow, ph, [&] (std::vector<float>& v) { if (tie) { attack (k, v, 1); } })); const int gap = 71003; const int vel = k == kAcidKey ? 60 : 127; return play (*s, { { 0, 48, true, vel }, { 9000, 48, false }, { gap, 48, true, vel }, { gap + 9000, 48, false } }, gap + 20000); };   // (ACID: no accent - a run of accents builds up, as it should)
        const auto re = two (Phase::Restart, false), on = two (w.runOn ? Phase::RunOn : Phase::AsNow, false); say (same (re, 0, 71003, 6000, 0.02), at + ": RESTART isn't the same each time"); say (! same (on, 0, 71003, 6000, 0.05) || k == kPadKey, at + ": RUN ON starts again");
        // in the middle of a line: 10 ms after a retrigger the restarted note is the note from silence (its envelope at the top by then)
        const auto line = run (k, with (k, Env::AsNow, Phase::Restart, [&] (std::vector<float>& v) { attack (k, v, 0.5f); if (k == kSubKey || k == kReeseKey) v[0] = 2; }), { { 0, 48, true }, { T, 48, false }, { T, 48, true } }, N); if (k == kSubKey) say (same (line, 20 * ms, T + 20 * ms, 4000, 0.05), at + ": in a line it isn't the same note");
        for (int blk : { 64, 512 }) say (run (k, with (k, Env::FromZero, Phase::Restart), tied, N, blk) == run (k, with (k, Env::FromZero, Phase::Restart), tied, N, 256), at + ": the buffer's size changes it");
    }
    check ("OSC PHASE: RESTART makes every note's waves the same, RUN ON doesn't; the same at any buffer size");
    // LEGATO with RUN ON, the same key again: nothing to hear at all but the join
    for (const char* key : { kSubKey, kRaveKey, kMorphKey, kPadKey })
    {
        const std::string k (key); auto v = with (k, Env::Legato, Phase::RunOn, [&] (std::vector<float>& z) { if (k == kSubKey) z[0] = 3; if (k == kRaveKey) z[(size_t) rave::Type] = rave::Organ; if (k == kMorphKey) { z[(size_t) msyn::Wave1] = z[(size_t) msyn::Wave2] = (float) msyn::Sine; z[(size_t) msyn::MorphRandom] = 0; } if (k == kPadKey) for (int l = 0; l < 4; ++l) z[(size_t) pad::p (l, pad::Wave)] = (float) pad::Sine; });
        const auto a = run (k, v, { { 0, 48, true }, { T, 48, false }, { T, 48, true } }, N), b = run (k, v, { { 0, 48, true } }, N); double d = 0; for (int i = T + 20 * ms; i < T + 120 * ms; ++i) d = std::max (d, (double) std::abs (a[(size_t) i] - b[(size_t) i])); say (d < peak (b, T, N) * 0.05, name (k) + ": apart by " + juce::String (d / peak (b, T, N), 3));
    }
    check ("LEGATO with RUN ON: the same key again is as if it had been held");
    // clicks: a dark, low sound; no step at the new note beyond the waves' own
    for (const auto& w : synthstart::kWhere) for (auto e : { Env::AsNow, Env::FromZero, Env::Legato }) for (auto ph : { Phase::AsNow, Phase::RunOn, Phase::Restart })
    {
        const std::string k (w.key); if ((e == Env::FromZero && ! w.zero) || (e == Env::Legato && ! w.legato) || (ph == Phase::RunOn && ! w.runOn) || (ph != Phase::AsNow && w.phase < 0)) continue;
        auto dark = [&] (std::vector<float>& v) { attack (k, v, 2); const auto& ps = builtinParams (k); for (size_t i = 0; i < ps.size(); ++i) { const std::string n = ps[i].name; if (n == "CUTOFF" || n == "FREQ") v[i] = std::clamp (400.0f, ps[i].min, ps[i].max); if (n == "RES" || n == "RESONANCE" || n == "ENV AMT" || n == "ENV MOD" || n == "ENV" || n == "ENV>CUT" || n == "DRIVE") v[i] = std::max (0.0f, ps[i].min); } if (k == kMorphKey) { v[(size_t) msyn::Wave1] = v[(size_t) msyn::Wave2] = (float) msyn::Sine; } };
        std::vector<Key> keys { { 0, 41, true } }; int hits = 0; for (int t = T; t < T + (k == kPadKey ? 16000 : 24000); t += 1777)   /* (PAD: no more than its 12 voices; past them, STEAL: below) */ { keys.push_back ({ t, 41, false }); keys.push_back ({ t, 41, true }); ++hits; }
        auto sharp = [&] (Env a, Phase b, const std::vector<Key>& ks, int from, int to) { const auto x = run (k, with (k, a, b, dark), ks, T + 30000); return step (x, from, to) / std::max (1e-9, peak (x, from, to)); };
        const double usual = sharp (e, ph, { { 0, 41, true } }, T - 12000, T), got = sharp (e, ph, keys, T, T + 24000), before = sharp (Env::AsNow, Phase::AsNow, keys, T, T + 24000);
        say (got < std::max (usual * 2.0, before * 1.1), name (k) + " " + juce::String ((int) e) + "/" + juce::String ((int) ph) + ": steps of " + juce::String (got, 4) + " of the level; held " + juce::String (usual, 4) + ", as now " + juce::String (before, 4));
    }
    check ("no clicks: retriggers every 37 ms on a dark sound make no step larger than the waves' own, or than these synths make today, in every pair of choices");
    // fast rolls and everything let go: nothing stuck, nothing wild
    for (const auto& w : synthstart::kWhere) for (auto e : { Env::FromZero, Env::Legato }) for (auto ph : { Phase::RunOn, Phase::Restart }) for (int mode = 0; mode < (w.env == 40 || w.env == 55 ? 4 : 1); ++mode)
    {
        const std::string k (w.key); auto v = with (k, e, ph, [&] (std::vector<float>& z) { if (mode > 0) z[0] = (float) mode; const auto& ps = builtinParams (k); for (size_t i = 0; i < ps.size(); ++i) if (std::string (ps[i].name) == "RELEASE") z[i] = std::max (ps[i].min, 5.0f); }); auto s = synth (k, v); std::vector<Key> keys; int was = -1;
        for (int i = 0; i < 400; ++i) { const int t = i * 97, n = 36 + (i * 7) % 25; if (was >= 0 && i % 3 != 0) keys.push_back ({ t, was, false }); keys.push_back ({ t, n, true }); if (i % 3 == 0 && was >= 0) keys.push_back ({ t + 20, was, false }); was = n; } for (int n = 36; n < 61; ++n) keys.push_back ({ 40000, n, false });
        const auto x = play (*s, keys, 140000); bool fine = true; for (float q : x) fine = fine && std::isfinite (q) && std::abs (q) < 4.0f; say (fine && peak (x, 0, 40000) > 0.01 && peak (x, 130000, 140000) < 1e-3, name (k) + " " + juce::String ((int) e) + "/" + juce::String ((int) ph) + " MODE " + juce::String (mode) + ": " + juce::String (peak (x, 130000, 140000), 5) + " left");
    }
    check ("a note every 2 ms, tied and overlapping: no stuck voice, nothing wild");
    // in the tracker: notes one after another, Rxy, E9x; NOTE RELEASE on
    for (const char* key : { kSubKey, kReeseKey, kAcidKey, kTg101Key }) for (bool release : { false, true })
    {
        const std::string k (key); double dip[2]; for (int how = 0; how < 2; ++how)
        {
            auto s = std::make_unique<Song>(); s->numTracks = 4; s->speed = 6; s->tempo = 125; s->blocks.resize (1); s->blocks[0] = Block {}; s->noteRelease = release; auto& in = s->instruments[0]; makeBuiltin (in, k); writeBuiltinState (in, with (k, how ? Env::FromZero : Env::AsNow, how ? Phase::Restart : Phase::AsNow, [&] (std::vector<float>& v) { attack (k, v, 60); }));
            s->blocks[0].at (0, 0) = { 37, 1, 0, 0, 0, 0 }; s->blocks[0].at (4, 0) = { 44, 1, 0, 0, 0, 0 }; auto p = std::make_unique<Player>(); p->synths().factory = [] (int, const Instrument& i, double sr) { return createBuiltinSynth (i, sr); }; p->setSampleRate (kRate); p->setSong (s.get()); p->synths().syncNow (*s, kRate); p->playBlock (0, 0); std::vector<float> l (60000), r (60000); for (int i = 0; i < 60000; i += 480) p->render (l.data() + i, r.data() + i, 480);
            const int at = 4 * 6 * 960; dip[how] = rms (l, at + 7 * ms, at + 16 * ms) / std::max (1e-9, rms (l, at - 20 * ms, at));
        }
        say (dip[1] < 0.45 && dip[0] > dip[1] * 1.5, name (k) + (release ? ", NOTE RELEASE" : "") + ": " + juce::String (dip[0], 2) + " as now, " + juce::String (dip[1], 2) + " from zero");
    }
    check ("in the tracker: the next note on a track starts from zero when asked, with NOTE RELEASE on or off");
    // the song file
    {
        auto s = std::make_unique<Song>(); s->blocks.resize (1); auto& in = s->instruments[2]; makeBuiltin (in, kSubKey); auto v = builtinDefaults (kSubKey); writeBuiltinState (in, v); const auto plainFile = writeSong (*s); say (! s->usesSynthStart() && songLevel (*s) < kSongLevelPw21, "used without being set");
        v[(size_t) sub::EnvStart] = 1; v[(size_t) sub::OscPhase] = 2; writeBuiltinState (in, v); const auto f = writeSong (*s); auto raw = [] (const juce::MemoryBlock& b) { juce::MemoryInputStream i (b, false); juce::GZIPDecompressorInputStream gz (i); juce::MemoryBlock o; gz.readIntoMemoryBlock (o); return o; }; auto has = [&] (const juce::MemoryBlock& b) { const auto o = raw (b); return std::string_view (static_cast<const char*> (o.getData()), o.getSize()).find ("SYST") != std::string_view::npos; };
        say (songLevel (*s) == kSongLevelPw21 && has (f) && ! has (plainFile), "SYST only when it is used"); auto t = std::make_unique<Song>(); juce::String e; say (readSong (f.getData(), f.getSize(), *t, e) && readBuiltinState (t->instruments[2])[(size_t) sub::EnvStart] == 1 && readBuiltinState (t->instruments[2])[(size_t) sub::OscPhase] == 2 && writeSong (*t) == f, "read back: " + e);
        v[(size_t) sub::EnvStart] = v[(size_t) sub::OscPhase] = 0; writeBuiltinState (in, v); say (writeSong (*s) == plainFile, "set back, the file isn't as it was");
        for (const auto& w : synthstart::kWhere) for (int i : { w.env, w.phase }) if (i >= 0) { Instrument x; makeBuiltin (x, w.key); auto z = builtinDefaults (w.key); z[(size_t) i] = 1; writeBuiltinState (x, z); say (synthstart::used (x.pluginKey, x.pluginState) && std::string (builtinParams (w.key)[(size_t) i].name) == (i == w.env ? "ENV START" : "OSC PHASE"), name (w.key)); }
        for (const char* key : { kHelixKey, kCraftyKey, kDrum808Key, kDrum909Key, kDrumLabKey }) say (idx (key, "ENV START") < 0 && idx (key, "OSC PHASE") < 0, name (key) + " has them");
        check ("the song file: SYST only when one is set (level 52), read back; set to AS NOW again it is the file it was; the protected synths have neither");
    }
    // automation of the two: kept from earlier builds, a switch that steps, read as a note starts, never moved by modulation
    {
        auto raw = [] (const juce::MemoryBlock& b) { juce::MemoryInputStream i (b, false); juce::GZIPDecompressorInputStream gz (i); juce::MemoryBlock o; gz.readIntoMemoryBlock (o); return o; }; auto has = [&] (const juce::MemoryBlock& b) { const auto o = raw (b); return std::string_view (static_cast<const char*> (o.getData()), o.getSize()).find ("SYST") != std::string_view::npos; };
        auto base = [&] (float env) { auto s = std::make_unique<Song>(); s->numTracks = 4; s->speed = 6; s->tempo = 125; s->blocks.resize (1); s->blocks[0] = Block {}; auto& in = s->instruments[0]; makeBuiltin (in, kSubKey); auto v = plain (kSubKey); attack (kSubKey, v, 60); v[(size_t) sub::EnvStart] = env; writeBuiltinState (in, v); for (int l : { 0, 4, 8, 12 }) s->blocks[0].at (l, 0) = { (uint8_t) (37 + l), 1, 0, 0, 0, 0 }; return s; };
        auto sound = [&] (Song& s) { auto p = std::make_unique<Player>(); p->synths().factory = [] (int, const Instrument& i, double sr) { return createBuiltinSynth (i, sr); }; p->setSampleRate (kRate); p->setSong (&s); p->synths().syncNow (s, kRate); p->playBlock (0, 0); std::vector<float> l (92160), r (92160); for (int i = 0; i < 92160; i += 480) p->render (l.data() + i, r.data() + i, 480); return l; };
        const int line4 = 4 * 6 * 960; auto dip = [&] (const std::vector<float>& x, int line) { const int at = line / 4 * line4; return rms (x, at + 7 * ms, at + 16 * ms) / std::max (1e-9, rms (x, at - 20 * ms, at)); }; auto lane = [] (std::vector<AutoPoint> pts, AutoShape sh, int param = (int) sub::EnvStart) { AutoLane l; l.target = kAutoInstrumentBase; l.param = param; l.shape = sh; l.points = std::move (pts); l.name = "SUB: ENV START"; return l; };
        auto plainSong = base (0), set = base (1); const auto none = sound (*plainSong), zero = sound (*set); say (! plainSong->usesSynthStart() && dip (none, 4) > 0.6 && dip (zero, 4) < 0.45 && dip (zero, 8) < 0.45, "the song isn't what the check needs: " + juce::String (dip (none, 4), 2) + " " + juce::String (dip (zero, 4), 2));
        struct Case { const char* what; std::function<void (Song&)> put; bool at4, at8; }; const std::vector<Case> cases {
            { "a lane of points", [&] (Song& s) { s.blocks[0].lanes.push_back (lane ({ { 0, 0 }, { 6, 0.5f } }, AutoShape::Points)); }, false, true },
            { "a ramp", [&] (Song& s) { s.blocks[0].lanes.push_back (lane ({ { 0, 0 }, { 16, 1.0f } }, AutoShape::Lines)); }, false, true },   // (0.25 up: the nearest choice is FROM ZERO)
            { "a step in the middle of a note", [&] (Song& s) { s.blocks[0].lanes.push_back (lane ({ { 0, 0 }, { 5, 0.5f }, { 7, 0 } }, AutoShape::Points)); }, false, false },
            { "knob V", [&] (Song& s) { s.mixer.trackAuto[0][0] = { kAutoInstrumentBase, (int) sub::EnvStart, "SUB: ENV START" }; s.blocks[0].at (6, 0) = { 0, 0, cmdLetter ('V'), 0x80, 0, 0 }; }, false, true },
            { "its own knob L", [&] (Song& s) { s.instruments[0].knobs[0] = { kAutoInstrumentBase, (int) sub::EnvStart, "SUB: ENV START" }; s.blocks[0].at (8, 0).cmd = cmdLetter ('L'); s.blocks[0].at (8, 0).param = 0x80; }, false, true } };
        for (const auto& c : cases)
        {
            auto s = base (0); c.put (*s); const auto x = sound (*s); const bool four = dip (x, 4) < 0.45, eight = dip (x, 8) < 0.45; say (four == c.at4 && eight == c.at8, juce::String (c.what) + ": from zero at line 4 " + (four ? "yes" : "no") + ", at 8 " + (eight ? "yes" : "no"));
            say (s->usesSynthStart() && songLevel (*s) == kSongLevelPw21, juce::String (c.what) + " isn't seen"); const auto f = writeSong (*s); say (has (f), juce::String (c.what) + ": no SYST"); auto t = std::make_unique<Song>(); juce::String e; say (readSong (f.getData(), f.getSize(), *t, e) && writeSong (*t) == f && sound (*t) == x, juce::String (c.what) + ": not the same song again, " + e);
        }
        { auto s = base (0); s->blocks[0].lanes.push_back (lane ({ { 0, 0.2f }, { 6, 0.5f } }, AutoShape::Lines, (int) sub::Shape)); say (! s->usesSynthStart() && ! has (writeSong (*s)), "another control's lane asks for PW.21"); }
        // an LFO pointed at it by a file: nothing moves, with a lane under it or without
        for (bool withLane : { false, true })
        {
            auto s = base (0), q = base (0); for (auto* z : { s.get(), q.get() }) if (withLane) z->blocks[0].lanes.push_back (lane ({ { 0, 0 } }, AutoShape::Points)); auto& md = s->mixer.mods.mod[0]; initModulator (md, ModSource::Lfo); md.route[0].target = kAutoInstrumentBase; md.route[0].param = (int) sub::EnvStart; md.route[0].amount = 1.0f; md.route[0].base = 0.5f; say (sound (*s) == sound (*q), juce::String ("modulation moved it") + (withLane ? " off its lane" : ""));
        }
        check ("automated ENV START: a lane, a ramp, V and L step it, read as a note starts; such a song is marked for PW.21 and comes back the same; modulation never moves it");
    }
    // (NEW-126) PAD's 13th note: cut as always, or STEAL: FADE
    {
        auto pads = [&] (float steal, int every, int n) { auto v = plain (kPadKey); attack (kPadKey, v, 20); const auto& ps = builtinParams (kPadKey); for (size_t i = 0; i < ps.size(); ++i) { const std::string q = ps[i].name; if (q == "RELEASE") v[i] = 1800; if (q == "CUTOFF") v[i] = 300; } for (int l = 0; l < 4; ++l) v[(size_t) pad::p (l, pad::Wave)] = (float) pad::Sine; v[(size_t) pad::Steal] = steal; std::vector<Key> k; for (int i = 0; i < n; ++i) { k.push_back ({ i * every, 36 + (i * 5) % 12, true }); k.push_back ({ i * every + every / 2, 36 + (i * 5) % 12, false }); } return run (kPadKey, v, k, n * every + 200000); };
        const int every = 1999; const auto cut = pads (0, every, 30), fade = pads (1, every, 30); double worstCut = 0, worstFade = 0, own = 0; for (int i = 13; i < 30; ++i) { worstCut = std::max (worstCut, step (cut, i * every - 1, i * every + 3)); worstFade = std::max (worstFade, step (fade, i * every - 1, i * every + 3)); own = std::max (own, step (fade, i * every + 400, (i + 1) * every - 2)); }
        say (worstCut > own * 2, "nothing was cut: " + juce::String (worstCut, 4) + " against " + juce::String (own, 4)); say (worstFade <= own * 1.05, "still a step: " + juce::String (worstFade, 4) + " against " + juce::String (own, 4)); say (std::equal (cut.begin(), cut.begin() + 12 * every, fade.begin()), "the first twelve notes changed");
        // the new note isn't touched: what differs from the cut one is the old note's last 4 ms, nothing later
        { auto a = pads (0, every, 13), b = pads (1, every, 13); const int at = 12 * every; double late = 0, early = 0; for (int i = at; i < at + 200; ++i) early = std::max (early, (double) std::abs (a[(size_t) i] - b[(size_t) i])); for (int i = at + 1200; i < (int) a.size(); ++i) late = std::max (late, (double) std::abs (a[(size_t) i] - b[(size_t) i])); say (early > 1e-4 && late < early * 0.02, "the new note changed: " + juce::String (late, 6) + " after, " + juce::String (early, 6) + " in the fade"); }
        const auto roll = pads (1, 97, 300); bool fine = true; for (float x : roll) fine = fine && std::isfinite (x) && std::abs (x) < 4; say (fine && peak (roll, (int) roll.size() - 2000, (int) roll.size()) < 1e-3, "a roll every 2 ms leaves something"); { Instrument x; makeBuiltin (x, kPadKey); auto z = builtinDefaults (kPadKey); say (z[(size_t) pad::Steal] == 0, "it isn't off to start with"); z[(size_t) pad::Steal] = 1; writeBuiltinState (x, z); say (synthstart::used (x.pluginKey, x.pluginState), "it isn't marked"); }
        check ("(NEW-126) PAD's 13th note: STEAL FADE takes the old one down without a step, the new one untouched; AS NOW as it always was");
    }
    // (NEW-128) a song with a stretched sample: SAVE, SAVE AS and the autosave refused it ("IT READS BACK DIFFERENTLY"): the file rightly holds the original, and was compared with what plays
    {
        const auto dir = juce::File::createTempFile ("stretch"); dir.createDirectory(); auto fit = [] (Song& s) { for (auto& in : s.instruments) if (stretch::wanted (in)) { if (in.stretchSrc.empty()) stretch::begin (in); if (auto r = stretch::make (in, s.tempo, s.speed)) stretch::apply (in, std::move (*r)); } };
        for (int mode : { 1, 2 }) for (bool stereo : { false, true }) for (int semis : { 0, -5 })
        {
            const auto at = juce::String (stretch::modeName (mode)) + (stereo ? " stereo " : " mono ") + juce::String (semis); auto s = std::make_unique<Song>(); s->blocks.resize (1); s->sequence = { 0 }; s->tempo = 137; auto& in = s->instruments[4]; in.name = "BREAK"; in.rate = 44100;
            for (int i = 0; i < 30000; ++i) { in.data.push_back ((int16_t) (12000 * std::sin (i * 0.05) * ((i / 3000) % 2 ? 1 : 0.3))); if (stereo) in.dataR.push_back ((int16_t) (9000 * std::sin (i * 0.031))); } in.slices = { 3000, 9000, 15000, 24000 }; in.playStart = 300; in.playEnd = 29000; in.loopStart = 6000; in.loopLength = 9000; in.syncLines = 24; in.volume = 51; in.cutoff = 3000;
            in.stretchMode = mode; in.stretchSemis = semis; s->mixer.inst[4][0].type = FxType::Delay; s->blocks[0].at (0, 0) = { 37, 5, 0, 0, 0, 0 };
            const auto was = in; const auto plainFile = writeSong (*s); fit (*s); const auto played = s->instruments[4].data; say (played.size() != was.data.size(), at + ": not stretched at all"); const auto f = dir.getChildFile (at + ".prv"); juce::String e; SaveStep step {};
            const bool kept = saveSongFile (*s, f, e, &step); say (kept, at + ": SAVE AS refused, step " + juce::String ((int) step) + ", " + e); AutosaveStep as {}; const bool autod = writeAutosave (*s, f.getFullPathName(), dir.getChildFile ("auto " + at), &as); say (autod, at + ": the autosave refused, " + autosaveStepText (as));
            juce::MemoryBlock first; f.loadFileAsData (first); say (first == plainFile, at + ": not the file of the song before it was stretched");
            for (int round = 0; round < 4; ++round)
            {
                auto t = std::make_unique<Song>(); juce::StringArray notes; if (! loadSongFile (f, *t, e, notes)) { say (false, at + ": doesn't open, " + e); break; } auto& o = t->instruments[4];
                say (o.data == was.data && o.dataR == was.dataR && o.slices == was.slices && o.playStart == was.playStart && o.playEnd == was.playEnd && o.loopStart == was.loopStart && o.loopLength == was.loopLength && o.stretchMode == mode && o.stretchSemis == semis && o.syncLines == 24 && o.volume == 51 && o.cutoff == was.cutoff && t->mixer.inst[4][0].type == FxType::Delay, at + ": the original or its settings changed, round " + juce::String (round));
                fit (*t); say (o.data == played, at + ": it plays another stretch, round " + juce::String (round)); const bool again = saveSongFile (*t, f, e); say (again, at + ": SAVE refused, round " + juce::String (round) + ", " + e); juce::MemoryBlock now; f.loadFileAsData (now); say (now == first, at + ": the file changed, round " + juce::String (round));
            }
            // a save that fails, at every step, leaves the last good file
            auto x = std::make_unique<Song> (*s); x->tempo = 90; fit (*x); for (auto fault : { SaveStep::Pack, SaveStep::WriteTemp, SaveStep::VerifyTemp, SaveStep::Replace }) { saveFaultHook() = [fault] (SaveStep q) { return q == fault; }; const bool ok = saveSongFile (*x, f, e); saveFaultHook() = {}; juce::MemoryBlock now; f.loadFileAsData (now); say (! ok && now == first, at + ": a failed save touched it"); }
            // the check still does its work: a stretched sample whose original isn't what the file holds
            { Song& w = *x; auto back = std::make_unique<Song>(); readSong (first.getData(), first.getSize(), *back, e); juce::String why; say (autosave_detail::sameShape (w, *back, why), at + ": the same shape refused, " + why); back->instruments[4].data.pop_back(); say (! autosave_detail::sameShape (w, *back, why), at + ": a sample cut short isn't seen"); }
            // edited since it was stretched, and saved at once: the edit is what is kept
            { auto y = std::make_unique<Song> (*s); auto& q = y->instruments[4]; for (int i = 0; i < 500; ++i) q.data[(size_t) i] = 0; const auto cut = q.data; const auto g = dir.getChildFile (at + " edited.prv"); say (saveSongFile (*y, g, e), at + ": an edited one refused, " + e); auto t = std::make_unique<Song>(); juce::StringArray n; say (loadSongFile (g, *t, e, n) && t->instruments[4].data == cut && t->instruments[4].stretchMode == 0, at + ": the edit was lost"); }
        }
        dir.deleteRecursively(); check ("(NEW-128) a song with stretched samples: SAVE, SAVE AS and the autosave, the original and every setting back, the same stretch, five times over; a failed save leaves the last good file; an edit is kept");
    }
    std::printf ("%d of %d\n", count - bad, count); return bad == 0 ? 0 : 1;
}
