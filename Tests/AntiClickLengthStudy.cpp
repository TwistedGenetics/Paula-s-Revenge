// Paula's Revenge - (PB-008, the owner's brief of 31 Dec 2026, 11:46) which fade under a replaced note: OFF, 0.2, 0.5, 1 and 2 ms, straight and raised cosine. Measurements and listening files, not a test; nothing in the app is changed.
//   prv_anticlick_lengths DIR        writes DIR/*.f32 with DIR/index.txt for tools/dsplab/anticlick.py, and DIR/wav for ears
// Through the real Player's own study switch (Player::setTailStudy). CLEAN, 44.1 kHz, buffers of 256: the owner's set-up. Every sound is made here.
#include "engine/Player.h"
#include "engine/DrumLab.h"
#include "engine/Commands.h"
#include "engine/BuiltinSynths.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <functional>
#include <memory>
#include <random>
#include <string>
#include <vector>
using namespace prv;
namespace
{
using Buf = std::vector<float>; constexpr double kTau = 6.283185307179586, kData = 16574.0;
struct Fade { const char* name; double ms; bool cosine; };
const Fade kFades[] = { { "OFF", 0, true }, { "0.2 straight", 0.2, false }, { "0.2 cosine", 0.2, true }, { "0.5 straight", 0.5, false }, { "0.5 cosine", 0.5, true }, { "1 straight", 1, false }, { "1 cosine", 1, true }, { "2 straight", 2, false }, { "2 cosine", 2, true } };
const char* const kOld[] = { "sub 41 Hz", "sub 55 Hz", "reese bass", "driven bass", "pad", "kick", "snare", "hat", "perc", "break" };
const char* const kNew[] = { "kick", "kick, trimmed tight", "snare", "snare, trimmed tight", "hat", "perc", "break", "sub 55 Hz", "bass starting away from zero" };
// `skip`: samples left out at the start, so that a cut a fixed time later falls elsewhere in the wave
Instrument made (const std::string& w, int skip = 0, bool stereo = false)
{
    Instrument in; in.volume = 64; in.amigaPan = false; std::mt19937 g (5); auto noise = [&] { return (double) g() / 2147483648.0 - 1; }; const bool tight = w.find ("tight") != std::string::npos; double lp = 0;
    const bool kick = w.rfind ("kick", 0) == 0, snare = w.rfind ("snare", 0) == 0; const int n = kick ? 5200 : snare ? 4200 : w == "hat" ? 2600 : w == "perc" ? 3000 : 42000;
    for (int i = 0; i < n + skip; ++i)
    {
        const double t = i / kData, on = tight ? 1.0 : std::min (1.0, i / 12.0); double v = 0;
        if (kick) v = std::sin (kTau * (48 * t + 9 * (1 - std::exp (-t * 38))) + (tight ? 1.2 : 0)) * std::exp (-t * 9) * 0.95 + (tight ? 0.25 * noise() * std::exp (-t * 900) : 0);
        if (snare) v = (0.55 * noise() + 0.6 * std::sin (kTau * 185 * t + (tight ? 1.0 : 0))) * std::exp (-t * 15);
        if (w == "hat") v = noise() * std::exp (-t * 28) * 0.7;
        if (w == "perc") v = std::sin (kTau * 820 * t) * std::exp (-t * 22) * 0.8 + 0.1 * noise() * std::exp (-t * 200);
        if (w == "sub 41 Hz") v = std::sin (kTau * 41.2 * t) * 0.9 * std::min (1.0, t * 200);
        if (w == "sub 55 Hz") v = std::sin (kTau * 55 * t) * 0.9 * std::min (1.0, t * 200);
        if (w == "reese bass") { const double x = 0.4 * (std::fmod (55.0 * t, 1.0) * 2 - 1) + 0.4 * (std::fmod (55.6 * t, 1.0) * 2 - 1); lp += (x - lp) * 0.2; v = lp * 1.1 * std::min (1.0, t * 200); }
        if (w == "driven bass") v = std::tanh (2.6 * std::sin (kTau * 65.4 * t)) * 0.8 * std::min (1.0, t * 200);
        if (w == "pad") v = 0.28 * (std::sin (kTau * 220 * t) + std::sin (kTau * 277.2 * t) + std::sin (kTau * 329.6 * t)) * std::min (1.0, t * 40);
        if (w == "bass starting away from zero") v = std::sin (kTau * 55 * t + 1.2) * 0.85;
        if (w == "break") { const double b = std::fmod (t, 0.176); const int k = (int) (t / 0.176); v = k % 4 == 2 ? (0.6 * noise() + 0.4 * std::sin (kTau * 190 * b)) * std::exp (-b * 16) : k % 2 ? noise() * 0.45 * std::exp (-b * 45) : std::sin (kTau * (50 * b + 8 * (1 - std::exp (-b * 40)))) * std::exp (-b * 12); v = v * 0.9 + 0.05 * noise(); }
        if (kick || snare || w == "hat" || w == "perc") v *= on * std::min (1.0, (n - 1 - std::min (i, n - 1)) / 400.0);
        if (i >= skip) in.data.push_back ((int16_t) std::lround (std::clamp (v, -1.0, 1.0) * 24000));
    }
    if (stereo) { in.dataR.assign (in.data.size(), 0); for (size_t i = 0; i < in.data.size(); ++i) in.dataR[i] = i >= 75 ? in.data[i - 75] : (int16_t) 0; }   // (the right a quarter of a 55 Hz cycle late: when the left crosses zero, the right is at its top)
    return in;
}
struct Run { Buf l, r; int fades = 0; double ns = 0, worst = 0; };
using At = std::function<void (Player&, int)>;
Run play (Song& s, double rate, int samples, const Fade& f, int block = 256, const At& at = {}, bool start = true, bool repeats = false)
{
    auto p = std::make_unique<Player>(); p->options.model = PaulaOptions::Model::Clean; p->options.crunch8ch = false; p->setSampleRate (rate); p->synths().factory = [] (int, const Instrument& in, double sr) { return createBuiltinSynth (in, sr); };
    p->setSong (&s); p->synths().syncNow (s, rate); p->mixer().syncEffectsNow (s.mixer); if (f.ms > 0) { p->setAntiClickProposal (true); p->setTailStudy (f.ms, f.cosine, true); p->setStopReleaseStudy (0, false); p->setEndGuardStudy (0, false); p->setTailStudyRepeats (repeats); }   // (the fade under a new note, and the reviewed 5 ms at an OFF)
    if (start) p->playSong (0); Run r; r.l.resize ((size_t) samples); r.r = r.l; double all = 0;
    for (int d = 0; d < samples;) { const int n = std::min (block, samples - d); if (at) at (*p, d); const auto t = std::chrono::steady_clock::now(); p->render (r.l.data() + d, r.r.data() + d, n); const double e = std::chrono::duration<double, std::micro> (std::chrono::steady_clock::now() - t).count(); all += e; if (d > 4096) r.worst = std::max (r.worst, e); r.fades = std::max (r.fades, p->tailStats().tailPeak); d += n; }
    r.ns = all / samples * 1000; return r;
}
std::unique_ptr<Song> blank (int tracks = 1) { auto s = std::make_unique<Song>(); s->numTracks = tracks; s->tempo = 170; return s; }
void put (Song& s, int line, int note, int ins, int track = 0, int cmd = 0, int param = 0) { s.blocks[0].at (line, track) = { (uint8_t) note, (uint8_t) ins, (uint8_t) cmd, (uint8_t) param }; }
double lineOf (double rate) { return rate * 2.5 / 170 * 6; }
std::string dir; std::FILE* index_ = nullptr;
struct Out { std::FILE* f; explicit Out (const std::string& n) : f (std::fopen ((dir + "/" + n + ".f32").c_str(), "wb")) {} ~Out() { if (f) std::fclose (f); } void add (const Buf& b, size_t from, size_t n) { for (size_t i = 0; i < n; ++i) { const float v = from + i < b.size() ? b[from + i] : 0.0f; std::fwrite (&v, 4, 1, f); } } };
void wav (const std::string& name, const Run& r, double rate)
{
    std::FILE* f = std::fopen ((dir + "/wav/" + name + ".wav").c_str(), "wb"); if (! f) return; const uint32_t n = (uint32_t) r.l.size(); auto u32 = [f] (uint32_t v) { std::fwrite (&v, 4, 1, f); }; auto u16 = [f] (uint16_t v) { std::fwrite (&v, 2, 1, f); };
    std::fwrite ("RIFF", 4, 1, f); u32 (36 + n * 6); std::fwrite ("WAVEfmt ", 8, 1, f); u32 (16); u16 (1); u16 (2); u32 ((uint32_t) rate); u32 ((uint32_t) rate * 6); u16 (6); u16 (24); std::fwrite ("data", 4, 1, f); u32 (n * 6);
    for (uint32_t i = 0; i < n; ++i) for (float v : { r.l[i], r.r[i] }) { const double edge = std::min (1.0, (n - 1 - i) / 2000.0); const int32_t q = (int32_t) std::lround (std::clamp ((double) v * 0.7 * edge, -1.0, 1.0) * 8388607); const uint8_t b[3] = { (uint8_t) q, (uint8_t) (q >> 8), (uint8_t) (q >> 16) }; std::fwrite (b, 3, 1, f); }
    std::fclose (f);
}
// 1. every old sound cut by every new one at 16 places in its wave: the new alone, the old alone, and the two with each fade
void pairs (double rate, const std::string& name, int olds, int news, int places, bool stereo)
{
    const int at = (int) std::lround (lineOf (rate)), pre = (int) (rate * 0.010), win = (int) (rate * 0.040), len = at + win; Out o (name); int bad = 0;
    for (int a = 0; a < olds; ++a) for (int k = 0; k < places; ++k)
    {
        const std::string w = kOld[a]; const double period = w == "sub 41 Hz" ? kData / 41.2 : w == "driven bass" ? kData / 65.4 : w == "pad" ? kData / 220 : kData / 55; const int skip = (int) std::lround (period * k / places) + (a > 4 ? k * 11 : 0); const auto was = made (w, skip, stereo);
        auto so = blank(); so->instruments[0] = was; put (*so, 0, 37, 1); const auto old = play (*so, rate, len, kFades[0]);
        for (int b = 0; b < news; ++b)
        {
            auto sn = blank(); sn->instruments[1] = made (kNew[b], 0, stereo); put (*sn, 1, 37, 2); const auto fresh = play (*sn, rate, len, kFades[0]); auto s = blank(); s->instruments[0] = was; s->instruments[1] = sn->instruments[1]; put (*s, 0, 37, 1); put (*s, 1, 37, 2);
            for (int ch = 0; ch < (stereo ? 2 : 1); ++ch) { o.add (ch ? fresh.r : fresh.l, (size_t) (at - pre), (size_t) win); o.add (ch ? old.r : old.l, (size_t) (at - pre), (size_t) win); }
            for (const auto& f : kFades) { const auto x = play (*s, rate, len, f); if ((x.fades > 0) != (f.ms > 0)) ++bad; for (int ch = 0; ch < (stereo ? 2 : 1); ++ch) o.add (ch ? x.r : x.l, (size_t) (at - pre), (size_t) win); }
        }
    }
    std::fprintf (index_, "pairs %s %.0f %d %d %d %d %d %d\n", name.c_str(), rate, olds, news, places, stereo ? 2 : 1, pre, win); if (bad) std::printf ("%s: %d renders without the fade they should have, or with one they shouldn't\n", name.c_str(), bad);
}
struct Case { std::string name; double seconds; std::function<void (Song&)> fill; At at; bool start = true; };
}
int main (int argc, char** argv)
{
    if (argc < 2) return 2; dir = argv[1]; index_ = std::fopen ((dir + "/index.txt").c_str(), "w"); if (! index_) return 2;
    std::fprintf (index_, "old"); for (auto* n : kOld) std::fprintf (index_, "|%s", n); std::fprintf (index_, "\nnew"); for (auto* n : kNew) std::fprintf (index_, "|%s", n); std::fprintf (index_, "\nfades"); for (auto& f : kFades) std::fprintf (index_, "|%s", f.name); std::fprintf (index_, "\n");
    constexpr double R = 44100; const bool cost = argc > 2;
    if (! cost)
    {
        pairs (R, "pairs44", 10, 9, 16, false); pairs (48000, "pairs48", 3, 3, 8, false); pairs (96000, "pairs96", 3, 3, 8, false); pairs (R, "stereo44", 2, 2, 16, true);
        // 2. each way a note is interrupted. Bass with soft starts, so that what is left above 2 kHz is the click
        auto sub = [] (Song& s, bool mono = false, bool env = false, bool release = false) { s.instruments[0] = made ("sub 55 Hz"); s.instruments[0].mono = mono; if (env) s.instruments[0].volEnv = { true, 0.002f, 0.1f, 0.9f, 0.05f }; s.noteRelease = release; };
        auto lines = [] (Song& s, int every, int tracks = 1) { for (int l = 0; l < 64; l += every) put (s, l, 37 + (l / every % 3) * 3, 1, l / every % tracks); };
        const Case cases[] = {
            { "POLY, no VOL ENVELOPE: the next note on the track", 3, [&] (Song& s) { sub (s); lines (s, 3); }, {} },
            { "POLY, VOL ENVELOPE on, NOTE RELEASE off (saved projects)", 3, [&] (Song& s) { sub (s, false, true); lines (s, 3); }, {} },
            { "POLY, VOL ENVELOPE on, NOTE RELEASE on (new projects)", 3, [&] (Song& s) { sub (s, false, true, true); lines (s, 3); }, {} },
            { "MONO, one track, NOTE RELEASE off", 3, [&] (Song& s) { sub (s, true); lines (s, 3); }, {} },
            { "MONO, one track, NOTE RELEASE on", 3, [&] (Song& s) { sub (s, true, false, true); lines (s, 3); }, {} },
            { "MONO, two tracks in turn", 3, [&] (Song& s) { s.numTracks = 2; sub (s, true); lines (s, 3, 2); }, {} },
            { "E9x: the note again every 3 ticks", 3, [&] (Song& s) { sub (s); for (int l = 0; l < 64; l += 2) put (s, l, 37, 1, 0, 0xE, 0x93); }, {} },
            { "9xx: from further in", 3, [&] (Song& s) { sub (s); for (int l = 0; l < 64; l += 3) put (s, l, 37, 1, 0, 0x9, 4 + l % 7); }, {} },
            { "OFF, no VOL ENVELOPE", 3, [&] (Song& s) { sub (s); for (int l = 0; l < 64; l += 4) { put (s, l, 37, 1); put (s, l + 3, kNoteOff, 0); } }, {} },
            { "ECx: cut inside the line", 3, [&] (Song& s) { sub (s); for (int l = 0; l < 64; l += 3) { put (s, l, 37, 1); put (s, l + 2, 0, 0, 0, 0xE, 0xC2); } }, {} },
            { "a loop whose ends don't meet (nothing is interrupted)", 3, [&] (Song& s) { sub (s); s.instruments[0].loopStart = 3000; s.instruments[0].loopLength = 2093; put (s, 0, 37, 1); }, {} },
            { "keys: a fifth note takes a voice", 3, [&] (Song& s) { sub (s); }, [] (Player& p, int d) { if (d / 256 % 14 == 0) p.jamNoteOn (37 + d / 256 / 14 * 5 % 13, 0); }, false },
            { "keys: the same key again, POLY", 3, [&] (Song& s) { sub (s); }, [] (Player& p, int d) { const int k = d / 256 % 14; if (k == 0) p.jamNoteOn (37, 0); if (k == 13) p.jamNoteOff (37); }, false },
        };
        Out o ("cases"); int c = 0; for (const auto& k : cases) { for (const auto& f : kFades) { auto s = blank(); k.fill (*s); const auto x = play (*s, R, (int) (R * k.seconds), f, 256, k.at, k.start); o.add (x.l, 0, x.l.size()); if (&f == &kFades[8]) std::fprintf (index_, "case %d %d %d %s\n", c++, (int) x.l.size(), x.fades, k.name.c_str()); } }
        // 2b. the repeats inside a line, with the study's switch for them, and the Drum Lab by the song's own setting (its lanes have 1 or 2 ms only)
        {
            const int rollCmd = cmdLetter ('R'); const Case again[] = {
                { "sub, E93", 3, [&] (Song& s) { sub (s); for (int l = 0; l < 64; l += 2) put (s, l, 37, 1, 0, 0xE, 0x93); }, {} },
                { "sub, R roll every 2 ticks", 3, [&] (Song& s) { sub (s); for (int l = 0; l < 64; l += 2) put (s, l, 37, 1, 0, rollCmd, 0x20); }, {} },
                { "kick, E91", 2, [] (Song& s) { s.instruments[0] = made ("kick"); for (int l = 0; l < 64; ++l) put (s, l, 37, 1, 0, 0xE, 0x91); }, {} },
                { "snare, E92", 2, [] (Song& s) { s.instruments[0] = made ("snare"); for (int l = 0; l < 64; ++l) put (s, l, 37, 1, 0, 0xE, 0x92); }, {} },
                { "break, E92", 2, [] (Song& s) { s.instruments[0] = made ("break"); for (int l = 0; l < 64; ++l) put (s, l, 37, 1, 0, 0xE, 0x92); }, {} },
            };
            Out g ("again"); int n = 0; for (const auto& k : again) for (const auto& f : kFades) { auto s = blank(); k.fill (*s); const auto x = play (*s, R, (int) (R * k.seconds), f, 256, {}, true, true); g.add (x.l, 0, x.l.size()); if (&f == &kFades[8]) std::fprintf (index_, "again %d %d %d %s\n", n++, (int) x.l.size(), x.fades, k.name.c_str()); }
            Out m ("lab"); n = 0; for (const char* w : { "sub 55 Hz", "snare", "break" })
            {
                for (int ms : { 0, 1, 2 }) { auto s = blank(); makeDrumLab (s->instruments[20]); auto& k = *s->instruments[20].kit.get(); k.setLane (0, made (w), "T"); for (int l = 0; l < k.pattern[0].lines(); l += 2) { auto& st = k.pattern[0].at (0, l); st.vel = 127; st.hits = (uint8_t) (l % 4 ? 3 : 2); } k.compile (0); for (int l = 0; l < 64; l += k.pattern[0].lines()) put (*s, l, 37, 21); s->antiClick = (uint8_t) ms; const auto x = play (*s, R, 88200, kFades[0]); m.add (x.l, 0, x.l.size()); }
                std::fprintf (index_, "lab %d 88200 0 Drum Lab roll, %s\n", n++, w);
            }
        }
        // 3. fast rolls: level and how many fades at once
        const Case rolls[] = {
            { "kick roll, every tick (E91)", 2, [] (Song& s) { s.instruments[0] = made ("kick"); for (int l = 0; l < 64; ++l) put (s, l, 37, 1, 0, 0xE, 0x91); }, {} },
            { "snare roll, every 2 ticks (E92)", 2, [] (Song& s) { s.instruments[0] = made ("snare"); for (int l = 0; l < 64; ++l) put (s, l, 37, 1, 0, 0xE, 0x92); }, {} },
            { "hats, every line", 2, [] (Song& s) { s.instruments[0] = made ("hat"); for (int l = 0; l < 64; ++l) put (s, l, 37, 1); }, {} },
            { "break, chopped with 9xx", 3, [] (Song& s) { s.instruments[0] = made ("break"); for (int l = 0; l < 64; ++l) if (l % 16 < 12 ? l % 2 == 0 : true) put (s, l, 37, 1, 0, 0x9, l * 5 % 60); }, {} },
            { "driven bass, every line", 2, [] (Song& s) { s.instruments[0] = made ("driven bass"); for (int l = 0; l < 64; ++l) put (s, l, 37, 1); }, {} },
            { "kick over a sub on one track", 3, [] (Song& s) { s.instruments[0] = made ("sub 55 Hz"); s.instruments[1] = made ("kick, trimmed tight"); for (int l = 0; l < 64; l += 4) { put (s, l, 37, 2); put (s, l + 2, 37 + l % 5, 1); } }, {} },
        };
        Out q ("rolls"); c = 0; for (const auto& k : rolls) for (const auto& f : kFades) { auto s = blank(); k.fill (*s); const auto x = play (*s, R, (int) (R * k.seconds), f); q.add (x.l, 0, x.l.size()); if (&f == &kFades[8]) std::fprintf (index_, "roll %d %d %d %s\n", c++, (int) x.l.size(), x.fades, k.name.c_str()); }
        // 4. the same in buffers of 64 to 1024 (live and export are this same Player)
        for (const auto& f : kFades) { double w = 0; auto s = blank(); rolls[5].fill (*s); const auto a = play (*s, R, 88200, f); for (int b : { 64, 128, 1024 }) { const auto x = play (*s, R, 88200, f, b); for (size_t i = 0; i < a.l.size(); ++i) w = std::max (w, (double) std::abs (a.l[i] - x.l[i])); } std::fprintf (index_, "buffers %s|%.8f\n", f.name, w); }
        // 5. for ears: the raised cosine at each length, the same notes and level
        auto kit = [] (Song& s) { s.numTracks = 4; const char* w[] = { "kick, trimmed tight", "snare, trimmed tight", "hat", "perc", "break", "sub 55 Hz", "driven bass", "reese bass", "sub 41 Hz" }; for (int i = 0; i < 9; ++i) s.instruments[(size_t) i] = made (w[i]); };
        const Case ears[] = {
            { "1 percussion", 6, [&] (Song& s) { kit (s); for (int l = 0; l < 64; ++l) { const int b = l % 16; if (b == 0 || b == 10) put (s, l, 37, 1); if (b == 4 || b == 12) put (s, l, 37, 2); if (b == 7 || b == 9) put (s, l, 37, 2, 0, 0xC, 24); if (b == 14) put (s, l, 40, 2, 0, 0xE, 0x92); if (b == 15) put (s, l, 43, 2, 0, 0xE, 0x91); if (l % 2 == 0) put (s, l, 37 + l % 3, 3, 1); if (b == 3 || b == 6 || b == 11) put (s, l, 37 + b, 4, 1); if (l >= 32 && l % 2 == 0) put (s, l, 37, 5, 2, 0x9, l * 5 % 60); } }, {} },
            { "2 bass retriggered", 6, [&] (Song& s) { kit (s); const int n[] = { 37, 37, 40, 35, 37, 42, 40, 32 }; for (int l = 0; l < 64; l += 3) put (s, l, n[l / 3 % 8], l < 22 ? 6 : l < 43 ? 9 : 7); }, {} },
            { "3 drums and bass together", 6, [&] (Song& s) { kit (s); for (int l = 0; l < 64; ++l) { const int b = l % 16; if (b == 0 || b == 10) put (s, l, 37, 1); else if (b == 4 || b == 12) put (s, l, 37, 2); else if (b == 2 || b == 6 || b == 11 || b == 14) put (s, l, b == 14 ? 32 : 37 + b % 4, l < 32 ? 6 : 8); if (l % 2 == 0) put (s, l, 37, 3, 1); if (b == 1 || b == 5 || b == 8 || b == 13) put (s, l, 37 + (b == 8 ? 3 : 0), 7, 2); } for (int t : { 0, 1, 2 }) s.mixer.ch[t].volumeDb = -4; }, {} },
        };
        Out e ("ears"); c = 0; for (const auto& k : ears) for (int f : { 0, 2, 4, 6, 8 }) { auto s = blank(); k.fill (*s); const auto x = play (*s, R, (int) (R * k.seconds), kFades[f]); const char* l[] = { "a OFF", "", "b 0.2 ms", "", "c 0.5 ms", "", "d 1 ms", "", "e 2 ms" }; wav (k.name + " - " + l[f], x, R); e.add (x.l, 0, x.l.size()); if (f == 8) std::fprintf (index_, "ears %d %d %d %s\n", c++, (int) x.l.size(), x.fades, k.name.c_str()); }
    }
    else for (int spd : { 6, 1 }) for (int fi : { 0, 2, 4, 6, 8 })   // (alone: nothing else running) 16 tracks, a new note on each at every line
    {
        auto s = blank (16); s->speed = spd; for (int i = 0; i < 4; ++i) s->instruments[(size_t) i] = made (kOld[1 + i]); for (int l = 0; l < 64; ++l) for (int t = 0; t < 16; ++t) put (*s, l, 37 + (l + t) % 12, 1 + (l + t) % 4, t); double ns = 1e9, w = 1e9; int fades = 0;
        for (int k = 0; k < 7; ++k) { const auto x = play (*s, R, 176400, kFades[fi]); ns = std::min (ns, x.ns); w = std::min (w, x.worst); fades = x.fades; } std::printf ("SPD %d  %-12s %6.0f ns a sample = %.2f %% of a core; the longest buffer of 256: %.0f us of 5805; %d fades at once\n", spd, kFades[fi].name, ns, ns * R / 1e7, w, fades);
    }
    std::fclose (index_); return 0;
}
