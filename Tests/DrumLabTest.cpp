// Paula's Revenge - (item 34) TWISTED DRUM LAB: the instrument against the same drums written out on ordinary tracks, its timing against the arithmetic, its patterns' changes
#include "engine/Player.h"
#include "engine/DrumLab.h"
#include "engine/DrumLabOps.h"
#include "engine/BuiltinSynths.h"
#include "engine/Groove.h"
#include <cstdio>
#include <cstring>
#include <functional>
#include <random>
#include <string>
using namespace prv;
static int failed = 0, checks = 0; static std::string bad;
static void add (const std::string& s) { bad += (bad.empty() ? "" : "; ") + s; }
static void check (const char* what) { ++checks; if (! bad.empty()) ++failed; std::printf ("%s %s%s%s\n", bad.empty() ? "PASS" : "FAIL", what, bad.empty() ? "" : " - WRONG: ", bad.c_str()); bad.clear(); }
constexpr int LAB = 20;
static Instrument drum (int k) { Instrument in; const int len = 900 + 700 * k; std::mt19937 g ((unsigned) k); for (int i = 0; i < len; ++i) in.data.push_back ((int16_t) (15000 * std::sin (i * (0.03 + 0.02 * k)) * std::exp (-i / (300.0 + 100 * k)) + (k % 3 == 1 ? (int) (g() % 6000) - 3000 : 0))); in.volume = 50 - k; in.amigaPan = false; in.pan = 128 + (k % 2 ? 30 : -30) * (k > 0); in.name = "D" + std::to_string (k); return in; }
static std::unique_ptr<Song> song (int lines = 32) { auto s = std::make_unique<Song>(); s->numTracks = 16; s->blocks.assign (2, Block {}); for (auto& b : s->blocks) b.lines = lines; s->sequence = { 0, 0, 1 }; s->tempo = 174; makeDrumLab (s->instruments[LAB]); return s; }
static DrumKit& kit (Song& s) { return *s.instruments[LAB].kit.get(); }
static Cell trig (int pattern) { Cell c; c.note = (uint8_t) (37 + pattern); c.instr = LAB + 1; return c; }
static PaulaOptions clean() { PaulaOptions o; o.model = PaulaOptions::Model::Clean; return o; }   // (the A500's own high-pass leaves a tail after each hit)
struct Out { std::vector<float> l, r; };
// (a plug-in for a lane: its parameter 7 is a level, full until something says otherwise)
struct Level : Effect { float g = 1; int* sets; explicit Level (int* n) : sets (n) {} void prepare (double) override {} void reset() override {} void process (float* l, float* r, int n, const float*, double) override { for (int i = 0; i < n; ++i) { l[i] *= g; r[i] *= g; } } void setParameter (int i, float v) override { if (i == 7) { g = v; ++*sets; } else *sets += 1000000; } };
static std::function<std::unique_ptr<Effect> (int, const FxSlot&, double)> laneFx;
static Out play (Song& s, int samples, int chunk = 512, std::function<void (Player&, int)> at = {}, bool asSong = false, double rate = 48000, PaulaOptions o = clean(), bool start = true)
{
    auto p = std::make_unique<Player>(); p->options = o; p->setSampleRate (rate); p->synths().factory = [] (int, const Instrument& in, double sr) { return createBuiltinSynth (in, sr, laneFx); };
    p->setSong (&s); p->synths().syncNow (s, rate); p->mixer().syncEffectsNow (s.mixer); p->forceMixPath = true; if (start) { if (asSong) p->playSong(); else p->playBlock (0); }
    Out x; x.l.resize ((size_t) samples); x.r = x.l; std::mt19937 g (7);
    for (int d = 0; d < samples;) { const int n = std::min (samples - d, chunk > 0 ? chunk : 1 + (int) (g() % 900)); if (at) at (*p, d); p->render (x.l.data() + d, x.r.data() + d, n); d += n; }
    return x;
}
// (PW.14) what the marker shows at a sample; -2 before the first and after the last: a check may look past either end of a run
static int stepAt (const std::vector<int>& steps, int at) { return at < 0 || at >= (int) steps.size() ? -2 : steps[(size_t) at]; }
static double apart (const Out& a, const Out& b) { if (a.l.size() != b.l.size() || a.r.size() != b.r.size() || a.l.size() != a.r.size()) return 1e9; double w = 0; for (size_t i = 0; i < a.l.size(); ++i) w = std::max ({ w, (double) std::abs (a.l[i] - b.l[i]), (double) std::abs (a.r[i] - b.r[i]) }); return w; }
static double peak (const Out& a) { double w = 0; for (float v : a.l) w = std::max (w, (double) std::abs (v)); return w; }
static Instrument tick() { Instrument in; in.data.assign (60, 20000); in.volume = 64; in.amigaPan = false; return in; }
static std::vector<int> starts (const Out& o) { std::vector<int> v; int quiet = 1000; for (size_t i = 0; i < o.l.size(); ++i) { const bool on = std::abs (o.l[i]) + std::abs (o.r[i]) > 0.004f; if (on && quiet > 60) v.push_back ((int) i); quiet = on ? 0 : quiet + 1; } return v; }
static int parameterCount() { return (int) builtinParams (kDrumLabKey).size(); }

int main()
{
    // 1. a full kit through one channel is what the same drums on their own tracks are, sample for sample: simultaneous hits, velocity, pitch, pan, envelopes, filters, FX commands, delays, rolls SPD can hold
    const PaulaOptions::Model models[] = { PaulaOptions::Model::A500, PaulaOptions::Model::Clean, PaulaOptions::Model::S950 };
    for (auto model : models) for (int shaped = 0; shaped < 2; ++shaped)
    {
        PaulaOptions o; o.model = model; o.crunch8ch = false; auto a = song(), b = song(); auto& k = kit (*a); std::mt19937 g (11);
        for (int l = 0; l < 16; ++l) { auto in = drum (l); if (shaped) { if (l % 3 == 0) { in.volEnv = { true, 0.001f, 0.05f, 0.4f, 0.05f }; } if (l % 4 == 1) { in.filter = FilterType::LowPass; in.cutoff = 3000; in.filterEnvAmount = 2; } if (l == 5) { in.eq.band[0].on = true; in.eq.band[0].gain = 6; } } k.setLane (l, in, in.name); b->instruments[(size_t) l] = in; }
        for (int s = 0; s < 32; ++s) for (int l = 0; l < 16; ++l) if (g() % 3 == 0)
        {
            DrumStep st; st.vel = (uint8_t) (20 + g() % 108); st.pitch = (int8_t) ((int) (g() % 13) - 6); if (g() % 5 == 0) { st.cmd = 0xA; st.param = 0x04; } k.pattern[0].at (l, s) = st; b->blocks[0].at (s, l) = DrumKit::cellFor (st, l);
        }
        k.compile (0); a->blocks[0].at (0, 0) = trig (0); const int len = 48000 * 5; const auto x = play (*a, len, 512, {}, false, 48000, o), y = play (*b, len, 512, {}, false, 48000, o);
        if (peak (y) < 0.1) add ("nothing plays"); if (const double w = apart (x, y); w > 1e-5) add ("model " + std::to_string ((int) model) + (shaped ? ", shaped" : "") + ": furthest apart " + std::to_string (w) + " of " + std::to_string (peak (y)));
        auto c = song(); c->instruments[LAB] = a->instruments[LAB]; c->blocks[0].at (0, 0) = trig (0); if (apart (x, play (*c, len, 512, {}, false, 48000, o)) != 0) add ("a copy of the kit plays differently");
    }
    check ("16 lanes through one channel are the same drums on 16 tracks, sample for sample (3 machines; with envelopes, filters and EQ)");
    // 2. where hits start: rolls, delays, tempo and SPD changes, any buffer, long runs
    const double L = 48000 * 2.5 / 174 * 6;
    auto expect = [&] (const char* what, Song& s, const std::vector<double>& want, int len, std::function<void (Player&, int)> f = {}, bool asSong = false, bool begin = true)
    {
        for (int chunk : { 512, 1, 100, 0 }) { if (chunk == 1 && f) continue; const auto got = starts (play (s, len, chunk, f, asSong, 48000, clean(), begin)); double off = got.size() == want.size() ? 0 : 1e9; for (size_t i = 0; i < std::min (got.size(), want.size()); ++i) off = std::max (off, std::abs (got[i] - got[0] - (want[i] - want[0]))); if (off > 1.5) { std::string g; for (size_t i = 0; i < std::min<size_t> (got.size(), 14); ++i) g += std::to_string ((got[i] - (got.empty() ? 0 : got[0])) / L).substr (0, 5) + " "; add (std::string (what) + " in pieces of " + std::to_string (chunk) + ": " + g); break; } }
    };
    auto four = [&] (Song& s, int p, int every, int off = 0) { auto& k = kit (s); k.setLane (0, tick(), "T"); for (int l = off; l < k.pattern[(size_t) p].lines(); l += every) k.pattern[(size_t) p].at (0, l).vel = 127; k.compile (p); };
    { auto s = song(); four (*s, 0, 32); auto& k = kit (*s); for (int h = 2; h <= 6; ++h) { auto& st = k.pattern[0].at (0, 4 * (h - 1)); st.vel = 120; st.hits = (uint8_t) h; } k.pattern[0].at (0, 28).vel = 100; k.pattern[0].at (0, 28).late = 3; k.pattern[0].at (0, 30) = { 100, 0, 2, 2, 0, 0 }; k.compile (0); s->blocks[0].at (0, 3) = trig (0);
      std::vector<double> w { 0 }; for (int h = 2; h <= 6; ++h) for (int q = 0; q < h; ++q) w.push_back (L * (4 * (h - 1) + (double) q / h)); w.push_back (L * 28.5); w.push_back (L * (30 + 1.0 / 3)); w.push_back (L * (30 + 2.0 / 3)); expect ("rolls of 2 to 6 and delays", *s, w, (int) (L * 32) - 50); }
    { auto s = song(); four (*s, 0, 4); s->blocks[0].at (0, 0) = trig (0); s->blocks[0].at (6, 5).cmd = 0xF; s->blocks[0].at (6, 5).param = 87; s->blocks[0].at (18, 5).cmd = 0xF; s->blocks[0].at (18, 5).param = 3; s->blocks[0].at (25, 5).cmd = 0xE; s->blocks[0].at (25, 5).param = 0xE1; s->blocks[0].at (31, 5).cmd = 0xF; s->blocks[0].at (31, 5).param = 174;
      std::vector<double> w; double t = 0; for (int l = 0; l < 32; ++l) { const double len = l < 6 ? 1 : l < 18 ? 2 : 1; if (l % 4 == 0 && l < 25) w.push_back (t * L); t += len; } w.push_back (0); w.pop_back();
      const auto got = starts (play (*s, (int) (L * 41))); bool ok = got.size() >= w.size(); for (size_t i = 0; ok && i < w.size(); ++i) ok = std::abs (got[i] - got[0] - w[i]) < 1.5; if (! ok) { std::string g; for (int v : got) g += std::to_string ((v - got[0]) / L).substr (0, 5) + " "; add ("tempo and SPD changed on the way: " + g); } }
    { auto s = song(); four (*s, 0, 8); s->blocks[0].at (0, 0) = trig (0); auto t = song(); t->instruments[0] = tick(); for (int l = 0; l < 32; l += 8) t->blocks[0].at (l, 0) = { 37, 1, 0xC, 64 }; const int len = 48000 * 60; const auto x = starts (play (*s, len)), y = starts (play (*t, len)); if (x != y) add ("a minute of it leaves the tracker's own beat: " + std::to_string (x.size()) + " / " + std::to_string (y.size())); }
    { auto s = song(); four (*s, 0, 4); auto c = trig (0); c.cmd = 0xE; c.param = 0xD2; s->blocks[0].at (4, 0) = c; std::vector<double> w; for (int l = 0; l < 27; l += 4) w.push_back (L * (l + 4 + 1.0 / 3)); expect ("started two ticks into a line (EDx)", *s, w, (int) (L * 31)); }
    { auto s = song(); four (*s, 0, 4); auto c = trig (0); c.cmd = cmdLetter ('M'); c.param = 0x20; s->blocks[0].at (4, 0) = c; std::vector<double> w; for (int l = 0; l < 27; l += 4) w.push_back (L * (l + 4.25)); expect ("started between two ticks (Mxx)", *s, w, (int) (L * 31)); }
    check ("rolls and delays at their exact samples; a tempo, SPD or line delay on the way; a minute without drift; a start between ticks; buffers of 1 to 900");
    // 3. patterns change as asked; the block's loop, OFF, jumps, STOP
    for (auto how : { DrumChange::Now, DrumChange::NextBar, DrumChange::PatternEnd })
    {
        auto s = song (64); four (*s, 0, 4); four (*s, 1, 4, 2); kit (*s).change = how; s->blocks[0].at (0, 0) = trig (0); s->blocks[0].at (7, 0) = trig (1);
        const int from = how == DrumChange::Now ? 7 : how == DrumChange::NextBar ? 16 : 32; std::vector<double> w; for (int l = 0; l < from; l += 4) w.push_back (L * l); for (int l = from + 2; l < 63; l += 4) w.push_back (L * l); expect (how == DrumChange::Now ? "AT ONCE" : how == DrumChange::NextBar ? "AT THE NEXT BAR" : "AT THE PATTERN'S END", *s, w, (int) (L * 63));
    }
    { auto s = song (32); four (*s, 0, 4); for (auto how : { DrumChange::Now, DrumChange::NextBar, DrumChange::PatternEnd }) { kit (*s).change = how; s->blocks[0].at (0, 0) = trig (0); std::vector<double> w; for (int l = 0; l < 95; l += 4) w.push_back (L * l); expect ("started again by each pass of its block", *s, w, (int) (L * 95)); } }
    { auto s = song (32); four (*s, 0, 4); s->blocks[0].at (0, 0) = trig (0); s->blocks[0].at (9, 0).note = kNoteOff; expect ("OFF", *s, { 0, L * 4, L * 8 }, (int) (L * 31)); }
    { auto s = song (32); four (*s, 0, 4); s->blocks[0].at (0, 0) = trig (0); s->instruments[0].data.assign (50, 0); s->blocks[0].at (9, 0) = { 37, 1, 0, 0 }; expect ("another instrument's note on its track", *s, { 0, L * 4, L * 8 }, (int) (L * 31)); }
    { auto s = song (32); four (*s, 0, 4); s->blocks[0].at (0, 0) = trig (0); s->blocks[0].at (5, 3).cmd = 0xD; s->sequence = { 0, 1 }; s->blocks[1].at (6, 2) = { kNoteOff, 0, 0, 0 }; std::vector<double> w; for (int l = 0; l < 30; l += 4) w.push_back (L * l); expect ("a jump: it plays on until told otherwise", *s, w, (int) (L * 29), {}, true); }
    { auto s = song (32); four (*s, 0, 4); s->blocks[0].at (0, 0) = trig (0); int n = 0; for (int chunk : { 512 }) { const auto got = starts (play (*s, (int) (L * 30), chunk, [&] (Player& p, int d) { if (d > L * 9 && n++ == 0) p.stop(); })); if (got.size() != 3) add ("STOP: " + std::to_string (got.size()) + " hits"); } }
    // from the keys: with the song stopped it keeps the song's tempo; while it plays it comes in with the next line; the key up ends it
    { auto s = song (32); four (*s, 0, 4); int n = 0; std::vector<double> w; for (int l = 0; l < 20; l += 4) w.push_back (L * l); const auto got = starts (play (*s, (int) (L * 30), 512, [&] (Player& p, int d) { if (n == 0) { p.jamNoteOn (37, LAB, 127); ++n; } if (n == 1 && d > L * 17) { p.jamNoteOff (37); ++n; } }, false, 48000, clean(), false)); bool ok = got.size() == w.size(); for (size_t i = 0; ok && i < w.size(); ++i) ok = std::abs (got[i] - got[0] - w[i]) < 1.5; if (! ok) add ("a key with the song stopped: " + std::to_string (got.size()) + " hits"); }
    { auto s = song (32); four (*s, 0, 4); s->instruments[0] = tick(); s->blocks[0].at (0, 1) = { 37, 1, 0, 0 }; int n = 0; const auto got = starts (play (*s, (int) (L * 14), 512, [&] (Player& p, int d) { if (n == 0 && d > L * 2.3) { p.jamNoteOn (37, LAB, 127); ++n; } })); if (got.size() != 4 || std::abs (got[1] - got[0] - L * 3) > 2 || std::abs (got[2] - got[0] - L * 7) > 2) add ("a key while the song plays: not with the next line"); }
    check ("a pattern asked for comes at once, at the next bar or at the end; its block's loop, OFF, another note, a jump, STOP; the keys, stopped and playing");
    // 4. mute, solo, velocity of the trigger, a lane's own effect and modulation, the tails after OFF; other instruments' output untouched
    {
        auto s = song(); auto& k = kit (*s); k.setLane (0, tick(), "A"); k.setLane (1, tick(), "B"); for (int l = 0; l < 32; l += 8) { k.pattern[0].at (0, l).vel = 127; k.pattern[0].at (1, l + 4).vel = 127; } k.compile (0); s->blocks[0].at (0, 0) = trig (0); const int len = (int) (L * 31);
        auto n = [&] { return starts (play (*s, len)).size(); }; if (n() != 8) add ("both"); k.mute = 1; if (n() != 4) add ("MUTE"); k.mute = 0; k.solo = 2; if (n() != 4) add ("SOLO"); k.solo = 0; const double full = peak (play (*s, len)); s->blocks[0].at (0, 0).cmd = 0xC; s->blocks[0].at (0, 0).param = 32; if (const double h = peak (play (*s, len)); std::abs (h / full - 64.0 / 127) > 0.02) add ("the trigger's Cxx"); s->blocks[0].at (0, 0).cmd = s->blocks[0].at (0, 0).param = 0;
        const auto dry = play (*s, len); initFxSlot (k.song.mixer.inst[1][0], FxType::Delay); const auto wet = play (*s, len); if (apart (dry, wet) < 0.01) add ("a lane's effect"); s->blocks[0].at (6, 0).note = kNoteOff; const auto cut = play (*s, len); double tail = 0; for (int i = (int) (L * 7); i < (int) (L * 12); ++i) tail = std::max (tail, (double) std::abs (cut.l[(size_t) i])); if (tail < 0.003) add ("its echo is cut by OFF"); s->blocks[0].at (6, 0) = Cell {};
        k.song.mixer.inst[1][0] = FxSlot {}; auto& in = k.song.instruments[0]; in.bank.p = std::make_unique<ModBank>(); auto& m = in.bank.p->src[0]; m.source = ModSource::Lfo; m.route[0].target = kModInstStripBase; m.route[0].param = 0; m.route[0].amount = -1.0f; if (apart (dry, play (*s, len)) < 0.01) add ("a lane's modulation");
    }
    check ("MUTE, SOLO, the trigger's volume, a lane's effect with its tail, a lane's modulation");
    // 5. the lanes' knobs moved from the song (modulation, automation): each sounds as the knob itself set there does; let go, it is back exactly
    {
        auto lab = [&] { auto s = song(); auto& k = kit (*s); for (int l = 0; l < 2; ++l) { auto in = drum (6); in.filter = FilterType::LowPass; in.cutoff = 4000; in.resonance = 0.2f; in.volEnv = { true, 0.01f, 0.08f, 0.5f, 0.05f }; in.filterEnv = { true, 0.002f, 0.05f, 0.3f, 0.05f }; in.filterEnvAmount = 1; k.setLane (l, in, "D"); } for (int l = 8; l < 32; l += 4) k.pattern[0].at (0, l).vel = 110; k.compile (0); s->blocks[0].at (0, 0) = trig (0); return s; };
        const int len = 48000 * 2; auto s = lab(); const auto plain = play (*s, len); const float to[kDrumParams] = { 0.6f, 0.9f, 0.5f, 0.2f, 0.25f, 0.3f, 0.4f, 0.7f, 0.8f, 0.0f, 0.5f, 0.3f, 0.2f, 0.4f };
        for (int k = 0; k < kDrumParams; ++k)
        {
            if (k == dpDrive) continue;   // (Paula's own filter has none)
            auto t = lab(); auto& x = kit (*t).song.instruments[0]; setDrumParam (x, k, to[k]); const float v = drumParam01 (x, k); const auto want = play (*t, len);
            const auto got = play (*s, len, 512, [&] (Player& p, int) { p.synths().at (LAB)->setParameter (k, v); }), back = play (*s, len, 512, [&] (Player& p, int d) { if (d < 4000) p.synths().at (LAB)->setParameter (k, v); else p.synths().at (LAB)->restoreParameter (k); });
            const double w = apart (got, want), m = apart (got, plain), r = apart (back, plain); if (k == dpPan) { double lw = 0, rw = 0; for (size_t i = 0; i < got.l.size(); ++i) { lw += std::abs (got.l[i]); rw += std::abs (got.r[i]); } if (lw < rw * 1.5) add ("PAN to the left"); } else if (w > 0.004) add (std::string (kDrumParamNames[k]) + " as the knob: " + std::to_string (w) + " (moved " + std::to_string (m) + ")"); if (m < 0.005 && k != dpRelease) add (std::string (kDrumParamNames[k]) + " moves nothing"); if (r != 0) add (std::string (kDrumParamNames[k]) + " not back: " + std::to_string (r));
        }
        // ... its loop, its EQ's three points and its effects' knobs, the same way
        auto lab2 = [&] { auto s2 = lab(); auto& k = kit (*s2); for (int l = 0; l < 2; ++l) { auto& x = k.song.instruments[(size_t) l]; x.loopStart = 1000; x.loopLength = 1500; x.volEnv.sustain = 0.8f; x.volEnv.release = 0.2f; startDrumEq (x.eq); x.eq.band[0].gain = 3; x.eq.band[1].gain = 6; x.eq.band[2].gain = -4; }
                          initFxSlot (k.song.mixer.inst[0][0], FxType::Filter); initFxSlot (k.song.mixer.inst[0][2], FxType::Drive); return s2; };
        auto s2 = lab2(); const auto plain2 = play (*s2, len); int tried = 0;
        for (int k = dpLoopStart; k < kDrumLaneParams; ++k)
        {
            if (! drumParamMoves (kit (*s2), 0, k)) continue; if (k >= dpFx && fxParams (kit (*s2).song.mixer.inst[0][(k - dpFx) / kFxParams].type)[(size_t) ((k - dpFx) % kFxParams)].toggle) continue;
            auto t = lab2(); const float was = drumParam01 (kit (*t), 0, k); setDrumParam (kit (*t), 0, k, was > 0.5f ? was - 0.25f : was + 0.25f); const float v = drumParam01 (kit (*t), 0, k); const auto want = play (*t, len);
            const auto got = play (*s2, len, 512, [&] (Player& p, int) { p.synths().at (LAB)->setParameter (k, v); }), back = play (*s2, len, 512, [&] (Player& p, int d) { if (d < 4000) p.synths().at (LAB)->setParameter (k, v); else p.synths().at (LAB)->restoreParameter (k); });
            const double w = apart (got, want), m = apart (got, plain2), r = apart (back, plain2); ++tried; const auto n = drumParamName (kit (*s2), 0, k);
            // (a sample-rate reducer's clock starts where the modulation does, a buffer later than the knob's: its energy is compared, not its samples)
            if (n.find (" RATE") != std::string::npos) { double e1 = 0, e2 = 0; for (size_t i = 0; i < got.l.size(); ++i) { e1 += got.l[i] * got.l[i]; e2 += want.l[i] * want.l[i]; } if (std::abs (e1 / e2 - 1) > 0.02) add (n + " energy " + std::to_string (e1 / e2)); }
            else if (w > 0.01) add (n + " as the knob: " + std::to_string (w) + " (moved " + std::to_string (m) + ")"); if (m < 0.0005 && k < dpFx) add (n + " moves nothing"); if (r > 0.001) add (n + " not back: " + std::to_string (r));
        }
        if (tried < 16) add ("only " + std::to_string (tried) + " tried");
        auto t = lab(); auto& in = t->instruments[LAB]; in.bank.p = std::make_unique<ModBank>(); auto& m = in.bank.p->src[0]; m.source = ModSource::Lfo; m.route[0].target = kAutoInstrumentBase + LAB; m.route[0].param = dpCutoff; m.route[0].amount = -0.4f; if (apart (play (*t, len), plain) < 0.01) add ("the instrument's own LFO on a lane's CUTOFF"); if (parameterCount() != kDrumLanes * kDrumLaneParams) add ("the list of knobs");
    }
    check ("every lane knob moved by the song's modulation or automation sounds as the knob set there; let go, exactly as before; the instrument's LFO reaches a lane");
    // 10. a plug-in on a lane: a learned dial is moved by automation and by modulation - from the value it had, and back to it; no other parameter is touched
    {
        int sets = 0; laneFx = [&] (int, const FxSlot& f, double) -> std::unique_ptr<Effect> { return f.type == FxType::Plugin ? std::make_unique<Level> (&sets) : nullptr; };
        auto one = [&] (bool dial) { auto s = song(); auto& k = kit (*s); k.setLane (0, drum (6), "D"); for (int i = 0; i < 32; i += 4) { auto& t = k.pattern[0].at (0, i); t = DrumStep {}; t.vel = 100; } k.compile (0); s->blocks[0].at (0, 0) = trig (0);
                                      auto& f = k.song.mixer.inst[0][1]; f.type = FxType::Plugin; f.pluginKey = "x"; f.pluginName = "LEVEL"; f.dials.resize ((size_t) kHostDials); if (dial) f.dials[2] = { "lvl", 7 }; return s; };
        const int par = dpFx + 1 * kFxParams + 2, len = 40000; auto s = one (true); const auto plain = play (*s, len); auto off = one (true); kit (*off).song.mixer.inst[0][1] = FxSlot {}; const auto bare = play (*off, len);
        if (peak (plain) < 0.01) add ("silent"); if (apart (plain, bare) > 1e-5 || sets != 0) add ("untouched, it changes the sound"); if (! drumParamMoves (kit (*s), 0, par) || drumParamMoves (kit (*s), 0, par + 1)) add ("which dials move"); if (drumParamName (kit (*s), 0, par).find ("LEVEL PARAM 3") == std::string::npos) add ("its name: " + drumParamName (kit (*s), 0, par));
        AutoLane a; a.target = kAutoInstrumentBase + LAB; a.param = par; a.points = { { 0, 0.25f } }; auto t = one (true); t->blocks[0].lanes.push_back (a); auto got = play (*t, len); if (sets == 0 || sets > 999999) add ("automation: " + std::to_string (sets)); { double w = 0; for (size_t i = 2000; i < got.l.size(); ++i) w = std::max (w, (double) std::abs (got.l[i] - 0.25f * plain.l[i])); if (w > 1e-4) add ("automation at 25%: " + std::to_string (w)); }
        sets = 0; auto u = one (true); { auto& in = u->instruments[LAB]; in.bank.p = std::make_unique<ModBank>(); auto& m = in.bank.p->src[0]; m.source = ModSource::Lfo; m.p[0] = 0.8f; auto& r = m.route[0]; r.target = kAutoInstrumentBase + LAB; r.param = par; r.amount = -0.5f; r.base = 1.0f; } got = play (*u, len); if (sets == 0 || sets > 999999 || apart (got, plain) < 0.01) add ("modulation: " + std::to_string (sets) + ", " + std::to_string (apart (got, plain)) + " of " + std::to_string (peak (plain)));
        got = play (*u, len, 512, [&] (Player& p, int d) { if (d >= 8000) u->instruments[LAB].bank.p->src[0].route[0] = {}; (void) p; }); { double w = 0; for (size_t i = 12000; i < got.l.size(); ++i) w = std::max (w, (double) std::abs (got.l[i] - plain.l[i])); if (w > 1e-4) add ("let go, not back at its own value: " + std::to_string (w)); }
        sets = 0; auto v = one (false); v->blocks[0].lanes.push_back (a); got = play (*v, len); if (sets != 0 || apart (got, plain) > 1e-6) add ("a dial with nothing learned moves something"); laneFx = nullptr;
    }
    check ("a plug-in on a lane: its learned dials are moved by the song's automation and modulation, from their own value and back; nothing else of it is touched");
    // 11. a lane whose VOLUME is set to 0, raised by modulation or automation: as the knob there; let go: silent again, no step either way; a lane with a volume is as before
    {
        auto one = [&] (int vol) { auto s = song(); auto& k = kit (*s); Instrument in; for (int i = 0; i < 4000; ++i) in.data.push_back ((int16_t) (16000 * std::sin (i * 0.02))); in.loopStart = 0; in.loopLength = 3770; in.volume = vol; in.amigaPan = false; in.pan = 128; k.setLane (0, in, "L"); for (int i = 0; i < 32; i += 8) { auto& t = k.pattern[0].at (0, i); t.vel = 127; } k.compile (0); s->blocks[0].at (0, 0) = trig (0); return s; };
        const int len = 48000; auto zero = one (0); const auto want = play (*one (32), len), none = play (*zero, len), full = play (*one (64), len); if (peak (none) > 1e-6 || peak (want) < 0.05) add ("the starting point");
        const auto up = play (*zero, len, 512, [&] (Player& p, int) { p.synths().at (LAB)->setParameter (dpVolume, 0.5f); }); { double w = 0; for (size_t i = 2000; i < up.l.size(); ++i) w = std::max (w, (double) std::abs (up.l[i] - want.l[i])); if (w > 1e-4) add ("raised to half: " + std::to_string (w)); }
        const auto part = play (*zero, len, 512, [&] (Player& p, int d) { if (d >= 12000 && d < 30000) p.synths().at (LAB)->setParameter (dpVolume, 1.0f); else p.synths().at (LAB)->restoreParameter (dpVolume); }); double before = 0, most = 0, after = 0, step = 0, fair = 0; for (size_t i = 1; i < part.l.size(); ++i) { const double a = std::abs (part.l[i]); if (i < 11000) before = std::max (before, a); if (i > 14000 && i < 29000) most = std::max (most, a); if (i > 33000) after = std::max (after, a); step = std::max (step, (double) std::abs (part.l[i] - part.l[i - 1])); fair = std::max (fair, (double) std::abs (full.l[i] - full.l[i - 1])); }
        if (before > 1e-6 || after > 1e-6 || most < 0.9 * peak (full)) add ("raised for a while: " + std::to_string (before) + " / " + std::to_string (most) + " / " + std::to_string (after)); if (step > fair * 1.2) add ("a step of " + std::to_string (step) + " against " + std::to_string (fair));
        auto lfo = one (0); { auto& in = lfo->instruments[LAB]; in.bank.p = std::make_unique<ModBank>(); auto& m = in.bank.p->src[0]; m.source = ModSource::Lfo; m.p[0] = 0.8f; m.route[0].target = kAutoInstrumentBase + LAB; m.route[0].param = dpVolume; m.route[0].amount = 1.0f; } if (peak (play (*lfo, len)) < 0.05) add ("an LFO can't raise it"); AutoLane a; a.target = kAutoInstrumentBase + LAB; a.param = dpVolume; a.points = { { 0, 0.5f } }; auto au = one (0); au->blocks[0].lanes.push_back (a); if (peak (play (*au, len)) < 0.05) add ("automation can't raise it");
    }
    check ("a lane's VOLUME set to 0 is raised by modulation and automation, to the level asked for, and goes back to silence without a step");
    // 12. (PW.12) one bar; a roll over 2 or 4 steps: its hits at their places in the sound, cut short by the lane's next step and by the pattern's end
    { auto s = song (); four (*s, 0, 4); auto& k = kit (*s); k.pattern[0].setBars (1); k.compile (0); s->blocks[0].at (0, 0) = trig (0); std::vector<double> w; for (int l = 0; l < 95; l += 4) w.push_back (L * l); expect ("a one-bar pattern round and round", *s, w, (int) (L * 95)); }
    { auto s = song(); auto& k = kit (*s); k.setLane (0, tick(), "T"); std::vector<double> w; int at = 0;
      for (int over : { 2, 4 }) for (int h : { 2, 3, 4, 6 }) { if (at >= 28) break; auto& st = k.pattern[0].at (0, at); st.vel = 120; st.hits = (uint8_t) h; st.over = (uint8_t) over; for (int q = 0; q < h; ++q) w.push_back (L * (at + (double) q * over / h)); at += over; }
      { auto& st = k.pattern[0].at (0, 24); if (at > 24) { std::vector<double> x; for (double v : w) if (v < L * 24 - 1) x.push_back (v); w = x; } st = {}; st.vel = 120; st.hits = 4; st.over = 4; for (int q = 0; q < 2; ++q) w.push_back (L * (24 + q)); auto& cut = k.pattern[0].at (0, 26); cut = {}; cut.vel = 90; w.push_back (L * 26); for (int l = 27; l < 32; ++l) k.pattern[0].at (0, l) = {}; auto& e = k.pattern[0].at (0, 30); e.vel = 120; e.hits = 4; e.over = 4; w.push_back (L * 30); w.push_back (L * 31); }
      k.compile (0); s->blocks[0].at (0, 0) = trig (0); expect ("rolls over 2 and 4 steps", *s, w, (int) (L * 32) - 50); }
    // ... each hit the whole drum again: as so many separate notes, with its envelope and from its START; the last one rings out
    {
        auto one = [&] (bool roll) { auto s = song(); auto& k = kit (*s); auto in = drum (6); in.volEnv = { true, 0.002f, 0.09f, 0.3f, 0.05f }; in.playStart = 200; in.playEnd = (int) in.data.size(); in.filter = FilterType::LowPass; in.cutoff = 3000; in.filterEnvAmount = 2; k.setLane (0, in, "D"); if (roll) { auto& t = k.pattern[0].at (0, 4); t.vel = 127; t.hits = 4; t.over = 4; } else for (int q = 0; q < 4; ++q) k.pattern[0].at (0, 4 + q).vel = 127; k.compile (0); s->blocks[0].at (0, 0) = trig (0); return s; };
        if (const double w = apart (play (*one (true), 96000), play (*one (false), 96000)); w != 0) add ("a roll of 4 over 4 steps isn't four whole notes: " + std::to_string (w));
        auto last = [&] (int hits, int over) { auto s = one (true); auto& k = kit (*s); k.pattern[0].at (0, 4).hits = (uint8_t) hits; k.pattern[0].at (0, 4).over = (uint8_t) over; k.compile (0); const auto x = play (*s, 96000); int e = 0; for (int i = 0; i < (int) x.l.size(); ++i) if (std::abs (x.l[(size_t) i]) > 0.001f) e = i; return e; };
        const int a1 = last (1, 1), a4 = last (4, 1), b4 = last (4, 4); if (std::abs (a4 - a1 - L * 0.75) > L * 0.1 || std::abs (b4 - a1 - L * 3) > L * 0.1) add ("how long it sounds: " + std::to_string ((a4 - a1) / L) + " and " + std::to_string ((b4 - a1) / L) + " lines more than one hit");
    }
    check ("one bar; rolls over 2 and 4 steps at their exact places, every hit the whole drum (START, envelopes), the last ringing out; cut short by the next step");
    // 13. played live, bounced, and written out on tracks: the same sound. KICK + SNARE on the track picked, the rest on as few as they fit on
    {
        auto blip = [] (int n, double f) { Instrument in; for (int i = 0; i < n; ++i) in.data.push_back ((int16_t) (18000 * std::exp (-i / (n * 0.2)) * std::sin (i * f))); in.amigaPan = false; in.pan = 128; in.rate = 22050; return in; };
        auto beat = [&] (bool clash) { auto s = song(); s->numTracks = 12; auto& k = kit (*s); const char* n[] = { "Kick 1", "Snare", "Hat", "Open Hat", "Rim", "Ride" }; for (int l = 0; l < 6; ++l) k.setLane (l, blip (l == 3 || l == 5 ? 6000 : 1200, 0.05 * (l + 1)), n[l]);
            auto put = [&] (int l, int at, int v, int h = 1, int o = 1) { auto& t = k.pattern[0].at (l, at); t = {}; t.vel = (uint8_t) v; t.hits = (uint8_t) h; t.over = (uint8_t) o; }; for (int b = 0; b < 2; ++b) { put (0, b * 16, 127); put (0, b * 16 + 10, 100); put (1, b * 16 + 4, 127); put (1, b * 16 + 12, 90); for (int h = 0; h < 16; h += 4) put (2, b * 16 + h, 80); put (3, b * 16 + 2, 90); put (4, b * 16 + 7, 60); put (5, b * 16 + 1, 70); } put (1, 28, 120, 4, 4); if (clash) put (1, 0, 100);
            k.compile (0); s->blocks[0].at (0, 0) = trig (0); s->noteTimingLegacy = false; return s; };
        const int len = (int) (L * 32) - 64;
        for (auto how : { DrumExport::SeparateTracks, DrumExport::KickSnare })
        {
            auto s = beat (false); const auto live = play (*s, len); DrumExportAsk a; a.instrument = LAB; a.how = how; a.track = 3; const auto p = planDrumExport (*s, a); const std::string h = how == DrumExport::KickSnare ? "KICK + SNARE: " : "each its own: ";
            if (! p.ok) { std::string w; for (auto& y : p.why) w += y + " / "; add (h + w); continue; }
            if (! applyDrumExport (*s, a, p)) { add (h + "not written"); continue; } s->blocks[0].at (0, 0) = Cell {}; if (const double w = apart (live, play (*s, len)); w > 1e-5) add (h + "written out it differs by " + std::to_string (w) + " of " + std::to_string (peak (live)));
            if (how == DrumExport::KickSnare)
            {
                if (p.tracks[0] != 3 || p.tracks[1] != 3 || p.instruments[0] == p.instruments[1]) add ("kick and snare aren't on track 4 with an instrument each");
                std::string t; for (int x : p.tracks) t += std::to_string (x) + " "; if (p.tracksUsed >= 6 || p.tracksUsed < 3) add ("tracks used: " + std::to_string (p.tracksUsed) + " (" + t + ")"); for (size_t k = 2; k < p.tracks.size(); ++k) if (p.tracks[k] <= 3) add ("percussion on or before the picked track: " + t);
                if (p.roles[0] != DrumRole::Kick || p.roles[1] != DrumRole::Snare || p.roles[2] != DrumRole::Percussion || ! p.guessed[0]) add ("the roles taken from the names");
            }
        }
        { auto s = beat (false); const auto live = play (*s, len); auto b = drumBounceSong (*s, LAB, 0); if (const double w = apart (live, play (*b.song, len)); w > 1e-5) add ("bounced it differs by " + std::to_string (w)); }
        // kick and snare at once: refused and said, nothing written, nothing left out; said to be percussion, the snare goes to another track
        { auto s = beat (true); DrumExportAsk a; a.instrument = LAB; a.how = DrumExport::KickSnare; a.track = 3; auto p = planDrumExport (*s, a); std::string w; for (auto& y : p.why) w += y + " / "; if (p.ok || ! p.notFaithful || w.find ("SAME MOMENT") == std::string::npos) add ("kick and snare at once: " + w); if (applyDrumExport (*s, a, p)) add ("... written all the same");
          const auto live = play (*s, len); kit (*s).role[1] = DrumRole::Percussion; p = planDrumExport (*s, a); if (! p.ok || p.guessed[1] || p.tracks[1] == 3) add ("the snare said to be percussion"); else { applyDrumExport (*s, a, p); s->blocks[0].at (0, 0) = Cell {}; if (const double d = apart (live, play (*s, len)); d > 1e-5) add ("... it differs by " + std::to_string (d)); } }
        // a kick still ringing when the snare comes: said; a busy track after the picked one is passed over; no room: more tracks offered, and only then made
        { auto s = beat (false); kit (*s).setLane (0, blip (40000, 0.05), "Kick long"); DrumExportAsk a; a.instrument = LAB; a.how = DrumExport::KickSnare; a.track = 3; const auto p = planDrumExport (*s, a); std::string w; for (auto& y : p.why) w += y + " / "; if (p.ok || w.find ("WOULD CUT") == std::string::npos) add ("a long kick: " + w); }
        { auto s = beat (false); s->blocks[0].at (9, 4) = { 40, 1, 0, 0 }; DrumExportAsk a; a.instrument = LAB; a.how = DrumExport::KickSnare; a.track = 3; const auto p = planDrumExport (*s, a); if (! p.ok) add ("a busy track after it"); for (int t : p.tracks) if (t == 4) add ("notes already there are written over"); }
        { auto s = beat (false); s->numTracks = 4; DrumExportAsk a; a.instrument = LAB; a.how = DrumExport::KickSnare; a.track = 3; auto p = planDrumExport (*s, a); if (p.ok || ! p.needsTracks || p.newTracks != 0) add ("no room: not said"); a.addTracks = true; p = planDrumExport (*s, a); if (! p.ok || p.newTracks <= 4) add ("ADD TRACKS"); }
    }
    check ("live, bounced and written out: the same sound; KICK + SNARE on one track, percussion on as few more as it fits on; what clashes is said and nothing is written");
    // 14. (PW.12) a longer pattern repeats what is there, every setting of every step in all 16 lanes; bars copied and cleared alone; heard, bounced and written out as if put in by hand
    {
        std::mt19937 g (5); auto any = [&] { DrumStep s; if (g() % 3) return s; s.vel = (uint8_t) (1 + g() % 127); s.pitch = (int8_t) ((int) (g() % 49) - 24); s.hits = (uint8_t) (1 + g() % 6); s.over = (uint8_t) (1 << g() % 3); s.late = (uint8_t) (g() % 6); s.cmd = (uint8_t) (g() % 2 ? 0xA : 0); s.param = (uint8_t) (s.cmd ? 3 : 0); return s; };
        for (int from : { 1, 2, 4 }) for (int to : { 2, 4, 8 }) if (to > from)
        {
            DrumPattern p; p.setBars (from); for (auto& s : p.steps) s = any(); const auto was = p; p.repeatTo (to); if (p.bars != to || (int) p.steps.size() != to * 16 * 16) add ("its size"); for (int b = 0; b < to; ++b) if (p.bar (b) != was.bar (b % from)) add (std::to_string (from) + " to " + std::to_string (to) + ": bar " + std::to_string (b + 1));
            const auto full = p; p.at (15, to * 16 - 1) = { 77, 1, 1, 0, 0, 0 }; for (int b = 0; b + 1 < to; ++b) if (p.bar (b) != full.bar (b)) add ("bars aren't their own"); auto e = was; e.setBars (to); for (int b = from; b < to; ++b) if (e.hitsInBar (b) != 0) add ("empty bars aren't empty");
            auto q = full; q.setBar (1, was.bar (0)); q.setBar (0, std::vector<DrumStep> ((size_t) DrumPattern::kBarSteps)); if (q.hitsInBar (0) != 0 || q.bar (1) != was.bar (0)) add ("a bar set"); for (int b = 2; b < to; ++b) if (q.bar (b) != full.bar (b)) add ("another bar changed");
        }
        auto lab = [&] (bool hand) { auto s = song (32); s->numTracks = 12; s->noteTimingLegacy = false; auto& k = kit (*s); for (int l = 0; l < 3; ++l) { auto in = drum (l); in.data.resize (500); k.setLane (l, in, "D" + std::to_string (l)); } auto& p = k.pattern[0]; p.setBars (1); auto put = [&] (int bar) { p.at (0, bar * 16).vel = 120; p.at (0, bar * 16 + 8).vel = 90; p.at (1, bar * 16 + 4) = { 100, 2, 2, 0, 0, 0 }; p.at (2, bar * 16 + 6) = { 80, 0, 1, 2, 0, 0 }; }; put (0); if (hand) { p.setBars (2); put (1); } else p.repeatTo (2); k.compile (0); s->blocks[0].at (0, 0) = trig (0); return s; };
        const int len = (int) (L * 32) - 64; const auto a = lab (false), b = lab (true); const auto x = play (*a, len); if (peak (x) < 0.05 || apart (x, play (*b, len)) != 0) add ("repeated, it isn't the same as put in by hand"); auto bn = drumBounceSong (*a, LAB, 0); if (apart (x, play (*bn.song, len)) > 1e-5) add ("bounced"); DrumExportAsk ask; ask.instrument = LAB; ask.track = 3; const auto pl = planDrumExport (*a, ask); if (! pl.ok || pl.lines != 32 || ! applyDrumExport (*a, ask, pl)) add ("written out"); else { a->blocks[0].at (0, 0) = Cell {}; if (apart (x, play (*a, len)) > 1e-5) add ("written out it differs"); }
    }
    check ("a longer pattern repeats its bars, all lanes and settings, each bar its own; a bar set or cleared leaves the others; live, bounced and written out alike");
    // 11. (PW.13) in a song whose effects are late: in time with the tracker wherever they are; tried out with the song stopped, at once; the page's marker is what is heard
    {
        struct Late : Effect { std::vector<float> a, b; size_t w = 0; explicit Late (int k) : a ((size_t) k), b ((size_t) k) {} void prepare (double) override {} void reset() override { std::fill (a.begin(), a.end(), 0.0f); std::fill (b.begin(), b.end(), 0.0f); } int latency() const override { return (int) a.size(); }
                               void process (float* l, float* r, int n, const float*, double) override { for (int i = 0; i < n; ++i) { std::swap (l[i], a[w]); std::swap (r[i], b[w]); if (++w >= a.size()) w = 0; } } };
        static constexpr int kLate = 4000; auto late = [] (FxSlot& f) { f.type = FxType::Plugin; f.pluginKey = f.pluginName = "LATE"; };
        for (int where = 0; where < 8; ++where) for (bool direct : { false, true }) for (int how = 0; how < 5; ++how)
        {
            auto s = song(); auto& k = kit (*s); k.setLane (0, tick(), "T"); for (int l = 0; l < 32; l += 4) k.pattern[0].at (0, l).vel = 127; k.compile (0); auto& m = s->mixer;
            if (where == 1) late (m.slot (trackSlot (0, 0))); if (where == 2) late (m.slot (trackSlot (4, 0))); if (where == 3) { late (m.ret[0].inserts[0]); m.ch[8].send[0] = 0.5f; } if (where == 4) { m.trackDest[1] = 1; late (m.group[0].inserts[0]); } if (where == 5) late (m.inst[1][0]); if (where == 6) late (m.master.inserts[0]); if (where == 7) { late (m.slot (trackSlot (4, 0))); late (m.master.inserts[0]); late (m.inst[1][0]); }
            // how - 0: the song has the pattern; 1: PLAY on the page while the song plays; 2: the same, the track you are on muted; 3: PLAY with the song stopped; 4: one drum tried out
            if (how == 0) s->blocks[0].at (0, 4) = trig (0);
            auto p = std::make_unique<Player>(); p->options = clean(); p->setSampleRate (48000); p->synths().factory = [] (int, const Instrument& in, double sr) { return createBuiltinSynth (in, sr, {}); }; p->mixer().pluginFactory = [] (int, const FxSlot&, double) { return std::make_unique<Late> (kLate); };
            p->setSong (s.get()); p->synths().syncNow (*s, 48000); p->mixer().syncEffectsNow (m); p->jamTrack = 4; p->directAudition = direct; if (how == 2) p->mute[4] = true; if (how < 3) p->playBlock (0);
            auto* lab = dynamic_cast<DrumLabSynth*> (p->synths().at (LAB)); const int total = 256 * 500, press = 256 * 80; std::vector<float> l ((size_t) total), r = l; std::vector<int> steps;
            for (int d = 0; d < total; d += 256)
            {
                if (d == press && (how == 1 || how == 2 || how == 3)) { lab->joinSong(); p->jamNoteOn (37, LAB); } if (d == press && how == 4) { p->routeLab (LAB, false); lab->hearLane (0, 127, 0); }
                p->render (l.data() + d, r.data() + d, 256); for (int i = 0; i < 256; ++i) steps.push_back (lab->shownAt (d + i - p->labLatency (LAB)).step);
            }
            Out o { l, r }; const auto got = starts (o); const int whole = p->latencySamples(), rest = p->mixer().returnStemOffset(); const std::string at = " (late effect " + std::to_string (where) + (direct ? ", direct" : "") + ", way " + std::to_string (how) + ")";
            if (where > 0 && whole < kLate) add ("the test's own effect isn't late" + at); if (got.empty()) { add ("nothing heard" + at); continue; }
            if (how < 3) { for (int g : got) { const double line = (g - whole) / L; if (std::abs (line - std::round (line)) * L > 2 || (int) std::lround (line) % 4 != 0) { add ("a hit at " + std::to_string (g - whole) + ": line " + std::to_string (line) + ", not on the song's beat" + at); break; } } }
            else { const int waited = got[0] - press; if (waited > std::max (240 + rest, 0) + (whole - rest <= 240 ? whole - rest : 0) + 30) add ("heard " + std::to_string (waited) + " samples after the key, " + std::to_string (rest) + " of them the master's" + at); }
            if (how < 4) for (size_t n = 0; n < got.size() && n < 6; ++n) if (const int st = stepAt (steps, got[n] + 3), was = stepAt (steps, got[n] - 40); st < 0 || st % 4 != 0 || was == st) { add ("the marker is on step " + std::to_string (st) + " when hit " + std::to_string (n) + " is heard" + at); break; }
        }
        check ("in a song with late effects (track, its own track, return, group, instrument, master): in time with the song, at once when it is stopped, the marker with the sound");
    }
    // 16. (PW.13) rolls of 2 to 16 hits over 1 to 16 steps, flat and fading: every hit struck, at its place and its level; bounced and written out alike, or refused with the reason
    {
        for (int over : { 1, 2, 3, 4, 6, 8, 12, 16 }) for (int h = 2; h <= 16; ++h)
        {
            auto s = song(); auto& k = kit (*s); auto in = tick(); in.data.resize (30); k.setLane (0, in, "T"); auto& t = k.pattern[0].at (0, 4); t.vel = 127; t.hits = (uint8_t) h; t.over = (uint8_t) over; if (h % 3 == 1) t.shape (30, 120); else if (h % 3 == 2) t.shape (120, 30); k.compile (0); s->blocks[0].at (0, 0) = trig (0); const auto x = play (*s, (int) (L * 30)); const auto got = starts (x); const std::string at = std::to_string (h) + " over " + std::to_string (over);
            if ((int) got.size() != h) { add (at + ": " + std::to_string (got.size()) + " hits heard"); continue; }
            double off = 0, wrong = 0, one = 0; for (int q = 0; q < h; ++q) { off = std::max (off, std::abs (got[(size_t) q] - 1 - L * (4 + (double) q * over / h))); double pk = 0; for (int n = got[(size_t) q]; n < std::min (got[(size_t) q] + 50, (int) x.l.size()); ++n) pk = std::max (pk, (double) std::abs (x.l[(size_t) n])); const double lv = DrumKit::levelOf (t.hitVel (q)); if (q == 0) one = pk / lv; wrong = std::max (wrong, std::abs (pk / lv / one - 1)); }
            if (off > 2) add (at + ": " + std::to_string (off) + " samples off"); if (wrong > 0.01) add (at + ": a hit's level is " + std::to_string (wrong * 100) + "% off");
        }
        // eight hits over eight steps, fading: as eight notes with those velocities, the whole drum each time; played, bounced, copied to another bar, written out
        auto two = [&] (bool roll, bool inside = false) { auto s = song(); auto& k = kit (*s); auto in = drum (6); in.volEnv = { true, 0.002f, 0.09f, 0.3f, 0.05f }; in.filter = FilterType::LowPass; in.cutoff = 3000; in.filterEnvAmount = 2; k.setLane (0, in, "D"); DrumStep r; r.vel = 120; r.hits = (uint8_t) (inside ? 3 : 8); r.over = (uint8_t) (inside ? 1 : 8); r.shape (20, 120); if (roll) k.pattern[0].at (0, 4) = r; else for (int q = 0; q < 8; ++q) k.pattern[0].at (0, 4 + q).vel = (uint8_t) r.hitVel (q); k.pattern[0].setBar (1, k.pattern[0].bar (0)); k.compile (0); s->blocks[0].at (0, 0) = trig (0); return s; };
        const int len = (int) (L * 32) - 64; const auto a = two (true), b = two (false); const auto x = play (*a, len); if (peak (x) < 0.05 || apart (x, play (*b, len)) != 0) add ("a fading roll isn't its notes one by one");
        auto bn = drumBounceSong (*a, LAB, 0); if (apart (x, play (*bn.song, len)) > 1e-5) add ("bounced it differs");
        DrumExportAsk q; q.instrument = LAB; q.block = 1; q.addTracks = true; { auto w = two (true); const auto pl = planDrumExport (*w, q); if (! pl.ok || ! applyDrumExport (*w, q, pl)) add ("written out: " + (pl.why.empty() ? std::string ("no") : pl.why[0])); else { w->sequence = { 1 }; const auto y = play (*w, len, 512, {}, true); if (apart (x, y) > 1e-5) add ("written out it differs by " + std::to_string (apart (x, y))); } }
        { auto w = two (true, true); const auto pl = planDrumExport (*w, q); if (pl.ok || pl.why.empty() || pl.why[0].find ("FADES INSIDE ONE LINE") == std::string::npos) add ("a fade inside one line isn't refused"); }
    }
    check ("rolls of 2 to 16 hits over 1 to 16 steps, flat, up and down: every hit at its place and level, the whole drum; bounced and written out alike, or refused with the reason");
    // 17. (PW.13) FOLLOW SONG GROOVE: off, straight as ever whatever the song's GROOVE; on, each step where a note of the tracker would be on that line and track, once; bounced and written out alike
    {
        for (int g = 1; g < kGrooveKinds; ++g) for (int amount : { 50, 100 }) for (int pos : { 0, 4 })
        {
            const std::string at = std::string (grooveName ((GrooveKind) g)) + " " + std::to_string (amount) + "% from line " + std::to_string (pos); PaulaOptions o = clean(); o.crunch8ch = false; const int len = (int) (L * 32) - 64;
            auto lab = song (32), notes = song (32); auto& k = kit (*lab); std::mt19937 rnd ((unsigned) g); for (int l = 0; l < 16; ++l) { auto in = drum (l % 5); in.data.resize (1500); if (l % 3 == 0) in.volEnv = { true, 0.001f, 0.03f, 0.4f, 0.02f }; k.setLane (l, in, "D" + std::to_string (l)); notes->instruments[(size_t) l] = k.song.instruments[(size_t) l]; }
            for (int s = 0; s < 32; ++s) for (int l = 0; l < 16; ++l) if (rnd() % 3 == 0) { DrumStep st; st.vel = (uint8_t) (30 + rnd() % 98); if (rnd() % 6 == 0) st.late = (uint8_t) (1 + rnd() % 4); k.pattern[0].at (l, s) = st; auto c = DrumKit::cellFor (st, l); if (st.late > 0) { c.cmd2 = 0xE; c.param2 = (uint8_t) (0xD0 | st.late); } if (s + pos < 32) notes->blocks[0].at (s + pos, l) = c; }
            k.compile (0); lab->blocks[0].at (pos, 0) = trig (0); for (auto* s : { lab.get(), notes.get() }) { s->grooveKind = (uint8_t) g; s->grooveAmount = amount; }
            notes->noteTimingLegacy = lab->noteTimingLegacy = false; lab->drumLabGroove = true; const auto x = play (*lab, len, 512, {}, false, 48000, o), y = play (*notes, len, 512, {}, false, 48000, o); if (peak (y) < 0.05 || apart (x, y) > 1e-5) add (at + ": not where the tracker's notes are, " + std::to_string (apart (x, y)));
            for (int chunk : { 100, 0 }) if (apart (x, play (*lab, len, chunk, {}, false, 48000, o)) > 1e-5) add (at + ": buffers of " + std::to_string (chunk));
            lab->drumLabGroove = false; if (pos == 0 && g != (int) GrooveKind::Humanise) { const auto off = play (*lab, len, 512, {}, false, 48000, o); lab->grooveKind = 0; if (apart (off, play (*lab, len, 512, {}, false, 48000, o)) != 0) add (at + ": OFF isn't straight"); lab->grooveKind = (uint8_t) g; }
            if (pos == 0) { lab->drumLabGroove = true; auto bn = drumBounceSong (*lab, LAB, 0); const auto live = play (*lab, len, 512, {}, false, 48000, o); if (const double w = apart (live, play (*bn.song, len, 512, {}, false, 48000, o)); w > 1e-5) add (at + ": bounced it differs by " + std::to_string (w)); }
        }
        // written out: four lanes with rolls over several steps; the groove on every kind; followed or not, what is heard stays (within what the plan says is close)
        for (int g = 1; g < kGrooveKinds; ++g) for (bool on : { true, false }) for (auto how : { DrumExport::SeparateTracks, DrumExport::KickSnare })
        {
            const std::string at = std::string ("written out, ") + grooveName ((GrooveKind) g) + (on ? ", followed" : ", straight") + (how == DrumExport::KickSnare ? ", KICK + SNARE" : ""); auto s = song (32); s->numTracks = 12; s->noteTimingLegacy = false; s->grooveKind = (uint8_t) g; s->grooveAmount = 100; s->drumLabGroove = on; auto& k = kit (*s); const char* nm[] = { "Kick", "Snare", "Hat", "Ride" };
            for (int l = 0; l < 4; ++l) { auto in = tick(); in.data.resize (40); k.setLane (l, in, nm[l]); } for (int i = 0; i < 32; ++i) { if (i % 8 == 1) k.pattern[0].at (0, i).vel = 127; if (i % 8 == 4) k.pattern[0].at (1, i).vel = 100; if (i % 4 == 3) k.pattern[0].at (2, i).vel = 90; } k.pattern[0].at (3, 10).vel = 120; k.pattern[0].at (3, 10).hits = 4; k.pattern[0].at (3, 10).over = 4; k.compile (0); s->blocks[1].at (0, 0) = trig (0);
            auto live = std::make_unique<Song> (*s); live->sequence = { 1 }; s->blocks[1].at (0, 0) = Cell {}; DrumExportAsk q; q.instrument = LAB; q.block = 1; q.track = 2; q.how = how; q.addTracks = q.allowClose = true; const auto pl = planDrumExport (*s, q); if (how == DrumExport::KickSnare && ! pl.ok && ! pl.why.empty() && pl.why[0].find ("1/128") != std::string::npos) continue; if (! pl.ok || ! applyDrumExport (*s, q, pl)) { add (at + ": " + (pl.why.empty() ? std::string ("no") : pl.why[0])); continue; } s->sequence = { 1 };
            const int len = (int) (L * 32) - 64; const auto a = starts (play (*live, len, 512, {}, true)), b = starts (play (*s, len, 512, {}, true)); const int note = on ? 0 : (int) (L * grooveOffset ((GrooveKind) g, 100, 0, 0));   // (straight: the pattern's own note goes with the groove, as it always did, and the pattern with it)
            double off = a.size() == b.size() ? 0 : 1e9; for (size_t i = 0; i < std::min (a.size(), b.size()); ++i) off = std::max (off, (double) std::abs (a[i] - note - b[i]));
            const double may = pl.close > 0 ? L / 128 + 2 : 2; if (off > may) add (at + ": " + std::to_string (a.size()) + " hits live, " + std::to_string (b.size()) + " written, " + std::to_string (off) + " samples apart"); if (on && how == DrumExport::SeparateTracks && (g == 1 || g == 2 || g == 3) && pl.close > 0) add (at + ": said to be only close: " + pl.notes[0]);
        }
        { auto s = song (32); s->grooveKind = 1; s->grooveAmount = 100; s->drumLabGroove = true; auto& k = kit (*s); k.setLane (0, tick(), "T"); auto& t = k.pattern[0].at (0, 1); t.vel = 120; t.hits = 3; k.compile (0); DrumExportAsk q; q.instrument = LAB; q.block = 1; q.addTracks = true; const auto pl = planDrumExport (*s, q); if (pl.ok || pl.why.empty() || pl.why[0].find ("GROOVE MOVES") == std::string::npos) add ("a roll on a swung line isn't refused"); s->blocks[0].at (0, 0) = trig (0); const auto got = starts (play (*s, (int) (L * 4))); if (got.size() != 3 || std::abs (got[0] - L * 1.667) > 3 || std::abs (got[2] - got[0] - L * 0.333 * 2 / 3) > 3) add ("a roll on a swung line: " + std::to_string (got.size())); }
    }
    check ("FOLLOW SONG GROOVE: off, straight; on, every step where the tracker's own note would be, never twice, any buffer; delays keep their place; bounced and written out alike, in every GROOVE");
    // 18. (PW.14) the marker check's own reach: a hit on the first samples and on the last ones of a run is judged, and nothing outside the run is read
    {
        const std::vector<int> run { 0, 0, 4, 4 }; if (stepAt (run, -1) != -2 || stepAt (run, -39) != -2 || stepAt (run, 0) != 0 || stepAt (run, 3) != 4 || stepAt (run, 4) != -2 || stepAt (run, 1 << 30) != -2) add ("stepAt");
        for (int blocks : { 1, 2 }) for (int size : { 1, 40, 256 })   // (a pattern whose first drum is at the song's first sample; the lab asked before it has played, and far past what it has)
        {
            auto s = song(); auto& k = kit (*s); k.setLane (0, tick(), "T"); k.pattern[0].at (0, 0).vel = 127; k.compile (0); s->blocks[0].at (0, 0) = trig (0); auto p = std::make_unique<Player>(); p->options = clean(); p->setSampleRate (48000); p->synths().factory = [] (int, const Instrument& in, double sr) { return createBuiltinSynth (in, sr, {}); }; p->setSong (s.get()); p->synths().syncNow (*s, 48000); p->playBlock (0);
            auto* lab = dynamic_cast<DrumLabSynth*> (p->synths().at (LAB)); if (lab == nullptr) { add ("no lab"); continue; } std::vector<float> l ((size_t) size), r = l; std::vector<int> seen; for (int b = 0; b < blocks; ++b) { p->render (l.data(), r.data(), size); for (int i = 0; i < size; ++i) seen.push_back (lab->shownAt (b * size + i).step); }
            for (int at : { -100000, -40, -1, 0, size * blocks - 1, size * blocks, size * blocks + 100000 }) if (const int st = lab->shownAt (at).step; st < -1 || st > 31) add ("the marker at " + std::to_string (at) + " is step " + std::to_string (st));
            if (stepAt (seen, -40) != -2 || stepAt (seen, (int) seen.size()) != -2 || stepAt (seen, (int) seen.size() - 1) != 0) add ("the first and last samples of a run of " + std::to_string (seen.size()) + ": step " + std::to_string (stepAt (seen, (int) seen.size() - 1)));
        }
    }
    check ("the marker at the very first and last samples of a run, and asked about samples before and after it");
    // 19. (PW.14) the way a tried drum goes (straight out, past the track's effects) never reaches the song: the same samples with DIRECT on or off, with a drum tried just before PLAY, and in a bounce
    {
        struct Late : Effect { std::vector<float> a; size_t w = 0; Late() : a (4000) {} void prepare (double) override {} void reset() override {} int latency() const override { return 4000; } void process (float* l, float* r, int n, const float*, double) override { for (int i = 0; i < n; ++i) { std::swap (l[i], a[w]); r[i] = l[i] * 0.5f; if (++w >= a.size()) w = 0; } } };
        auto make = [] { auto s = song(); auto& k = kit (*s); for (int l = 0; l < 16; ++l) k.setLane (l, drum (l), "D"); for (int l = 0; l < 16; ++l) for (int q = l % 3; q < 32; q += 3 + l % 4) k.pattern[0].at (l, q).vel = (uint8_t) (60 + l * 4); k.compile (0); auto& m = s->mixer; initFxSlot (m.slot (trackSlot (0, 0)), FxType::Delay); auto& f = m.slot (trackSlot (0, 1)); f.type = FxType::Plugin; f.pluginKey = f.pluginName = "LATE"; m.ch[4].send[0] = 0.5f; m.ch[0].send[0] = 0.4f; s->blocks[0].at (0, 0) = trig (0); return s; };
        auto run = [&] (bool direct, int tried) { auto s = make(); auto p = std::make_unique<Player>(); p->options = clean(); p->setSampleRate (48000); p->synths().factory = [] (int, const Instrument& in, double sr) { return createBuiltinSynth (in, sr, {}); }; p->mixer().pluginFactory = [] (int, const FxSlot&, double) { return std::make_unique<Late>(); }; p->setSong (s.get()); p->synths().syncNow (*s, 48000); p->mixer().syncEffectsNow (s->mixer); p->jamTrack = 0; p->directAudition = direct;
            const int n = 256, blocks = 400; Out o; std::vector<float> a ((size_t) n), b = a; auto* lab = dynamic_cast<DrumLabSynth*> (p->synths().at (LAB)); if (tried > 0) { p->routeLab (LAB, false); lab->hearLane (3, 120, 0); } for (int q = 0; q < std::abs (tried); ++q) p->render (a.data(), b.data(), n);
            p->playBlock (0); for (int q = 0; q < blocks; ++q) { p->render (a.data(), b.data(), n); o.l.insert (o.l.end(), a.begin(), a.end()); o.r.insert (o.r.end(), b.begin(), b.end()); } return o; };
        const auto x = run (false, 0); if (peak (x) < 0.05) add ("nothing plays"); if (apart (x, run (true, 0)) != 0) add ("DIRECT changes the song"); const auto still = run (false, -1500), t = run (false, 1500), u = run (true, 1500);   // (the control: as long with nothing tried - a chorus in a return turns meanwhile)
        if (apart (t, u) > 1e-6) add ("a drum tried before PLAY changes the song with DIRECT"); if (const double w = apart (still, t); w > 1e-6) add ("a drum tried before PLAY changes the song by " + std::to_string (w));
        auto s1 = make(); const auto b1 = drumBounceSong (*s1, LAB, 0), b2 = drumBounceSong (*s1, LAB, 0); if (apart (play (*b1.song, 96000), play (*b2.song, 96000)) != 0) add ("a bounce isn't the same twice");
    }
    check ("a tried drum's way straight out never reaches the song: DIRECT on or off, tried just before PLAY or not, the same samples");
    std::printf ("%d / %d PASSED\n", checks - failed, checks); return failed ? 1 : 0;
}
