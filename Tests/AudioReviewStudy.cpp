// Paula's Revenge - (PW.14) the listening files and figures for two audio reviews: PB-008 anti-click and NEW-065 (8CH GRIT through a closed track). Measurements, not a test.
//   prv_audio_review_study [DIR]      DIR: before / after WAVs (16-bit, mono, 48 kHz, faded at the file's own ends)
// Through the real Player. "before" is the app as it is; "after" is Player::setAntiClickProposal, which in the app only a song's ANTI-CLICK sets. All material is made here: no recordings.
#include "engine/Player.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>
#include <random>
#include <string>
#include <vector>
using namespace prv;
namespace
{
constexpr double kRate = 48000; constexpr double kTau = 6.283185307179586;
using Buf = std::vector<float>;
Instrument made (const std::string& w)
{
    Instrument in; in.volume = 64; in.amigaPan = false; std::mt19937 g (5); auto noise = [&] { return (double) g() / 2147483648.0 - 1; }; const double r = 16574.0;   // (C-3's own rate)
    const int n = w == "kick" ? 5000 : w == "snare" ? 4200 : w == "hat" ? 1500 : w == "cut" ? 4000 : 26000; const int loopFrom = 4 * 302, loopLen = 40 * 302;
    for (int i = 0; i < n; ++i)
    {
        const double t = i / r; double v = 0;
        if (w == "kick") v = std::sin (kTau * (48 * t + 9 * (1 - std::exp (-t * 38)))) * std::exp (-t * 11);
        if (w == "snare") v = (0.55 * noise() + 0.6 * std::sin (kTau * 185 * t)) * std::exp (-t * 17);
        if (w == "hat") v = noise() * std::exp (-t * 60) * 0.8;
        if (w == "sub" || w == "loop") v = std::sin (kTau * (r / 302) * t) * 0.9 * std::min (1.0, t * 200);                                      // 54.9 Hz, whole cycles in the loop
        if (w == "reese") v = 0.34 * (std::fmod (55.0 * t, 1.0) * 2 - 1) + 0.34 * (std::fmod (55.45 * t, 1.0) * 2 - 1);
        if (w == "pad") v = 0.3 * (std::sin (kTau * 220 * t) + std::sin (kTau * 277.2 * t) + std::sin (kTau * 329.6 * t)) * std::min (1.0, t * 20);
        if (w == "cut") v = std::sin (kTau * 110 * t + 1.2) * 0.8;                                                                              // a chop that stops away from zero
        if (w == "break") { const double b = std::fmod (t, 0.176); const int k = (int) (t / 0.176); v = k % 4 == 2 ? (0.6 * noise() + 0.4 * std::sin (kTau * 190 * b)) * std::exp (-b * 16) : k % 2 ? noise() * 0.45 * std::exp (-b * 45) : std::sin (kTau * (50 * b + 6 * (1 - std::exp (-b * 40)))) * std::exp (-b * 12); }
        if (w == "kick" || w == "snare" || w == "hat" || w == "break") v *= std::min (1.0, (n - 1 - i) / 400.0);   // (a drum recorded to its end)
        in.data.push_back ((int16_t) std::lround (std::clamp (v, -1.0, 1.0) * 26000));
    }
    if (w == "loop") { in.loopStart = loopFrom; in.loopLength = loopLen; }
    return in;
}
enum { Kick = 1, Snare, Hat, Sub, Loop, Reese, Pad, Cut, Break };
std::unique_ptr<Song> base()
{
    auto s = std::make_unique<Song>(); s->numTracks = 4; s->tempo = 170; const char* w[] = { "kick", "snare", "hat", "sub", "loop", "reese", "pad", "cut", "break" }; for (int i = 0; i < 9; ++i) { s->instruments[(size_t) i] = made (w[i]); s->instruments[(size_t) i].name = w[i]; } return s;
}
constexpr double kLine = kRate * 2.5 / 170 * 6;
struct Run { Buf x; int tails = 0; double ns = 0, worst = 0; };
Run play (Song& s, double seconds, bool on, PaulaOptions::Model model = PaulaOptions::Model::Clean, const std::function<void (Player&, int)>& at = {}, int block = 64, bool start = true, double replaceMs = 0)
{
    auto p = std::make_unique<Player>(); p->options.model = model; if (model == PaulaOptions::Model::Clean) p->options.crunch8ch = false; p->setSampleRate (kRate); p->setSong (&s); p->setAntiClickProposal (on, 2.0); if (on && replaceMs > 0) p->setTailStudy (replaceMs, true, true); if (start) p->playSong (0);
    Run r; const int n = (int) (seconds * kRate); Buf a ((size_t) block), b = a;
    for (int d = 0; d < n; d += block) { if (at) at (*p, d); const auto t = std::chrono::steady_clock::now(); p->render (a.data(), b.data(), block); const double e = std::chrono::duration<double, std::nano> (std::chrono::steady_clock::now() - t).count(); r.ns += e; r.worst = std::max (r.worst, e); r.x.insert (r.x.end(), a.begin(), a.end()); r.tails = std::max (r.tails, p->tailsActive()); }
    r.ns /= n; return r;
}
double peak (const Buf& x) { double w = 1e-9; for (float v : x) w = std::max (w, (double) std::abs (v)); return 20 * std::log10 (w); }
// the loudest corner (second difference) over the file in dB re full scale: a hard step in a smooth sound stands out by tens of dB
double corner (const Buf& x, size_t a = 2, size_t b = 0) { double w = 1e-9; if (b == 0) b = x.size(); for (size_t i = std::max<size_t> (2, a); i < std::min (b, x.size()); ++i) w = std::max (w, (double) std::abs (x[i] - 2 * x[i - 1] + x[i - 2])); return 20 * std::log10 (w); }
// how each note ends when the next one takes its track: from the cut on, the new note on its own is taken away, so what is left is the old sound's ending. Its sharpest bend, re that sound's own just before: the worst of the notes
struct Ends { double worst = -200, own = -200; };
Ends endings (const std::function<void (Song&)>& fill, double seconds, bool on, double ms = 0)
{
    auto s = base(); fill (*s); const auto x = play (*s, seconds, on, PaulaOptions::Model::Clean, {}, 64, true, ms).x; Ends e; std::vector<int> lines; for (int l = 0; l < 64; ++l) if (s->blocks[0].at (l, 0).note != 0) lines.push_back (l);
    for (size_t k = 1; k < lines.size(); ++k)
    {
        const int at = (int) std::lround (kLine * lines[k]); if (at + 600 > (int) x.size()) break; auto o = base(); const auto c = s->blocks[0].at (lines[k], 0); if (c.note != kNoteOff) o->blocks[0].at (lines[k], 0) = c; const auto alone = play (*o, (at + 640) / kRate, false).x;
        Buf q (x.begin() + at - 480, x.begin() + at + 480); for (int i = -4; i < 480; ++i) q[(size_t) (480 + i)] -= alone[(size_t) (at + i)];
        e.own = std::max (e.own, corner (q, 2, 470)); e.worst = std::max (e.worst, corner (q, 470));
    }
    return e;
}
std::string dir;
void save (const std::string& name, Buf x)
{
    if (dir.empty()) return; const size_t in = 480, out = 2400; for (size_t i = 0; i < std::min (in, x.size()); ++i) x[i] *= (float) i / in; for (size_t i = 0; i < std::min (out, x.size()); ++i) x[x.size() - 1 - i] *= (float) i / out;
    std::FILE* f = std::fopen ((dir + "/" + name + ".wav").c_str(), "wb"); if (f == nullptr) { std::printf ("can't write %s\n", name.c_str()); return; } auto u32 = [f] (uint32_t v) { std::fwrite (&v, 4, 1, f); }; auto u16 = [f] (uint16_t v) { std::fwrite (&v, 2, 1, f); };
    std::fwrite ("RIFF", 4, 1, f); u32 (36 + (uint32_t) x.size() * 2); std::fwrite ("WAVEfmt ", 8, 1, f); u32 (16); u16 (1); u16 (1); u32 (48000); u32 (96000); u16 (2); u16 (16); std::fwrite ("data", 4, 1, f); u32 ((uint32_t) x.size() * 2);
    for (float v : x) u16 ((uint16_t) (int16_t) std::lround (std::clamp (v * 0.8f, -1.0f, 1.0f) * 32767)); std::fclose (f);
}
void put (Song& s, int line, int note, int ins, int track = 0) { s.blocks[0].at (line, track) = { (uint8_t) note, (uint8_t) ins, 0, 0 }; }
}

int main (int argc, char** argv)
{
    if (argc > 1) dir = argv[1]; int broken = 0; auto must = [&] (bool ok, const char* what) { if (! ok) ++broken; std::printf ("   %s %s\n", ok ? "holds:" : "BROKEN:", what); };
    std::printf ("PB-008 ANTI-CLICK, the proposal against the app as it is. CLEAN, 48 kHz. Corner: the sharpest bend in the sound, dB re full scale (a click is a corner)\n\n");
    struct Case { const char* name; std::function<void (Song&)> fill; double seconds; std::function<void (Player&, int)> at; bool start; };
    const int stopAt = 64 * (int) (kLine * 5.37 / 64);
    std::unique_ptr<Song> next = base(); for (int l = 0; l < 64; l += 4) put (*next, l, 49, Pad);
    const Case cases[] = {
        { "01 sub bass retriggered every beat", [] (Song& s) { for (int l = 0; l < 64; l += 4) put (s, l, 37, Sub); }, 4, {}, true },
        { "02 kick and snare over a sub on one track", [] (Song& s) { for (int l = 0; l < 64; l += 8) { put (s, l, 37, Sub); put (s, l + 3, 37, Kick); put (s, l + 4, 40, Sub); put (s, l + 7, 37, Snare); } }, 4, {}, true },
        { "03 chops that end away from zero", [] (Song& s) { for (int l = 0; l < 64; l += 6) put (s, l, 37 + l % 5, Cut); }, 4, {}, true },
        { "04 notes ended with OFF", [] (Song& s) { for (int l = 0; l < 64; l += 4) { put (s, l, 37 + (l % 8 ? 3 : 0), Sub); put (s, l + 2, kNoteOff, 0); } }, 4, {}, true },
        { "05 keys tried quickly", [] (Song&) {}, 4, [] (Player& p, int d) { const int k = d / 64; if (k % 60 == 0) { if (k > 0) p.jamNoteOff (37 + ((k / 60 - 1) * 5) % 17); p.jamNoteOn (37 + (k / 60 * 5) % 17, k / 60 % 2 ? Pad - 1 : Sub - 1); } }, false },
        { "06 looped sub bassline", [] (Song& s) { const int n[] = { 37, 37, 40, 35, 37, 42, 40, 32 }; for (int l = 0; l < 64; l += 3) put (s, l, n[l / 3 % 8], Loop); }, 5, {}, true },
        { "07 STOP while a sub sounds", [] (Song& s) { put (s, 0, 37, Sub); put (s, 0, 49, Pad, 1); }, 1.5, [stopAt] (Player& p, int d) { if (d == stopAt) p.stop(); }, true },
        { "08 STOP then another song 10 ms later", [] (Song& s) { for (int l = 0; l < 64; l += 8) put (s, l, 37, Sub); }, 2.5, [&next, stopAt] (Player& p, int d) { if (d == stopAt) p.stop(); if (d == stopAt + 64 * 8) { p.setSong (next.get()); p.songReplaced(); p.playSong (0); } }, true },
        { "09 break chopped and rolled", [] (Song& s) { for (int l = 0; l < 64; ++l) if (l % 16 < 12 ? l % 2 == 0 : true) { auto& c = s.blocks[0].at (l, 0); c = { 37, Break, 0x9, (uint8_t) (l * 5 % 60) }; } }, 5, {}, true },
        { "10 drums alone nothing to fade", [] (Song& s) { for (int l = 0; l < 64; l += 4) put (s, l, 37, l % 8 ? Snare : Kick, l % 8 ? 1 : 0); for (int l = 2; l < 64; l += 4) put (s, l, 37, Hat, 2); }, 4, {}, true },
    };
    std::printf ("%-46s %9s %9s %9s %9s %6s   the old notes' endings: own corner, before, after\n", "whole file, dB", "before", "after", "peak bef", "peak aft", "fades");
    for (const auto& c : cases)
    {
        auto s = base(); c.fill (*s); const auto a = play (*s, c.seconds, false, PaulaOptions::Model::Clean, c.at, 64, c.start), b = play (*s, c.seconds, true, PaulaOptions::Model::Clean, c.at, 64, c.start), b2 = play (*s, c.seconds, true, PaulaOptions::Model::Clean, c.at, 64, c.start);
        std::printf ("%-46s %+8.1f  %+8.1f  %+8.1f  %+8.1f  %5d\n", c.name, corner (a.x), corner (b.x), peak (a.x), peak (b.x), b.tails); if (const char k = c.name[1]; c.name[0] == '0' && (k == '1' || k == '2' || k == '4' || k == '6' || k == '9')) { const auto e = endings (c.fill, c.seconds, false), f = endings (c.fill, c.seconds, true); std::printf ("%46s %+6.1f  %+6.1f  %+6.1f\n", "", e.own, e.worst, f.worst); } if (b.x != b2.x) must (false, "the same twice");
        save (std::string (c.name) + " - BEFORE", a.x); save (std::string (c.name) + " - AFTER 2 ms", b.x); if (c.name[0] == '0' && (c.name[1] == '1' || c.name[1] == '2')) save (std::string (c.name) + " - AFTER 1 ms", play (*s, c.seconds, true, PaulaOptions::Model::Clean, c.at, 64, c.start, 1).x);
        if (c.name[0] == '1') must (a.x == b.x, "drums on their own tracks, each heard to its end at zero: the same bits, before and after");
    }
    std::printf ("\nThe length of the fade under a new note: the worst ending's corner / how much louder the loudest moment gets, dB\n%-46s", ""); const double lens[] = { 0.5, 1, 2, 3 }; for (double ms : lens) std::printf ("   %4.1f ms        ", ms); std::printf ("\n");
    for (int k : { 0, 1, 5, 8 }) { const auto& c = cases[k]; auto s = base(); c.fill (*s); const double was = peak (play (*s, c.seconds, false).x), now = endings (c.fill, c.seconds, false).worst; std::printf ("%-40s%+6.1f", c.name, now); for (double ms : lens) std::printf ("   %+6.1f / %+4.1f ", endings (c.fill, c.seconds, true, ms).worst, peak (play (*s, c.seconds, true, PaulaOptions::Model::Clean, {}, 64, true, ms).x) - was); std::printf ("\n"); }
    // the incoming note: what the proposal adds is the old sound going down, and nothing after its 2 ms; the new sound's own first samples are today's
    std::printf ("\nThe new note's attack. After minus before must be the old sound alone x a falling gain, over 2 ms\n");
    for (int ins : { Kick, Snare, Hat, Pad })
    {
        auto s = base(), o = base(), n = base(); put (*s, 0, 37, Sub); put (*s, 4, 37, ins); put (*o, 0, 37, Sub); put (*n, 4, 37, ins); const auto a = play (*s, 1, false), b = play (*s, 1, true), old = play (*o, 1, false), alone = play (*n, 1, false);
        const size_t at = (size_t) std::lround (kLine * 4); size_t from = 0, to = 0; double off = 1e9; for (size_t i = 0; i < a.x.size(); ++i) if (std::abs (a.x[i] - b.x[i]) > 1e-4f) { if (from == 0) from = i; to = i; }
        for (int late = 0; late < 7; ++late) { double w = 0; for (size_t i = at + 14; i < at + 96; ++i) { const double t = std::max (0.0, (double) i - (double) at - late) / 96; w = std::max (w, std::abs (b.x[i] - a.x[i] - old.x[i] * (0.5 + 0.5 * std::cos (kTau / 2 * std::min (1.0, t))))); } off = std::min (off, w); }   // (the resampler's own few samples allowed for)
        double pa = 0, pb = 0; for (size_t i = at; i < at + 480; ++i) { pa = std::max (pa, (double) std::max (std::abs (alone.x[i]), std::abs (old.x[i]))); pb = std::max (pb, (double) std::abs (b.x[i])); }
        std::printf ("   %-6s differs from sample %+d to %+d of the note, off that by at most %.5f, peak over the louder of the two %+.2f dB\n", ins == Kick ? "kick" : ins == Snare ? "snare" : ins == Hat ? "hat" : "pad", (int) from - (int) at, (int) to - (int) at, off, 20 * std::log10 (pb / pa));
        must (from + 2 >= at && to <= at + 104 && off < 0.01, "the old sound x its fade, within 2 ms of the cut, and nothing else");
    }
    // the machines: never touched
    std::printf ("\nHeritage: every other machine with the proposal on\n");
    { auto s = base(); for (int l = 0; l < 64; ++l) { put (*s, l, 37 + l % 7, 1 + l % 9); if (l % 5 == 3) put (*s, l, kNoteOff, 0); put (*s, l, 40, 1 + (l * 5) % 9, 1); } bool same = true; int n = 0; auto end = [] (Player& p, int d) { if (d == 64 * 1200) p.stop(); };
      for (int m = 0; m < 6; ++m) { const auto model = (PaulaOptions::Model) m; if (model == PaulaOptions::Model::Clean) continue; const auto a = play (*s, 3, false, model, end); if (peak (a.x) < -60) continue; ++n; same = same && a.x == play (*s, 3, true, model, end).x; } std::printf ("   %d machines\n", n); must (same && n >= 5, "bit for bit the same on all of them"); }
    // blocks
    { auto s = base(); cases[1].fill (*s); const auto a = play (*s, 3, true, PaulaOptions::Model::Clean, {}, 64); bool same = true; for (int bl : { 32, 256, 480, 1024 }) { const auto b = play (*s, 3, true, PaulaOptions::Model::Clean, {}, bl); for (size_t i = 0; i < std::min (a.x.size(), b.x.size()); ++i) same = same && std::abs (a.x[i] - b.x[i]) < 1e-6f; } must (same, "the same at buffers of 32, 64, 256, 480 and 1024"); }
    // cost: 16 tracks, a new note on each at every line, all over sounding ones
    std::printf ("\nCost, 16 tracks each replacing a sounding note at every line (170 BPM, SPD 6), this computer, 48 kHz, buffers of 64\n");
    for (int spd : { 6, 1 })
    {
        auto s = base(); s->numTracks = 16; s->speed = spd; for (int l = 0; l < 64; ++l) for (int t = 0; t < 16; ++t) put (*s, l, 37 + (l + t) % 12, l % 2 ? Reese : Pad, t); double a = 1e9, b = 1e9, wa = 1e9, wb = 1e9; int tails = 0;
        for (int k = 0; k < 5; ++k) { const auto x = play (*s, 4, false), y = play (*s, 4, true); a = std::min (a, x.ns); b = std::min (b, y.ns); wa = std::min (wa, x.worst); wb = std::min (wb, y.worst); tails = std::max (tails, y.tails); }
        std::printf ("   SPD %d: mean %.0f -> %.0f ns a sample (%.2f %% -> %.2f %% of real time), worst buffer %.0f -> %.0f us of 1333, at most %d fades at once\n", spd, a, b, a * kRate / 1e7, b * kRate / 1e7, wa / 1000, wb / 1000, tails);
    }
    std::printf ("   Memory: none added. The voices it uses are in every Player already (%d places); nothing is allocated, locked or freed while it plays\n", Player::kTailPool + Player::kQuickTails);

    // ---------------------------------------------------------------- NEW-065
    std::printf ("\nNEW-065: 8CH GRIT, a closed track or group and its partner. Tracks 1 + 5 share a Paula channel. A500. Peak left, dB re full scale\n");
    auto grit = [] (int what, bool partner, bool study) { auto s = base(); s->numTracks = 8; for (int l = 0; l < 64; l += 4) put (*s, l, 37, Pad, 0); if (partner) for (int l = 0; l < 64; l += 8) put (*s, l, 37, Break, 4); auto& m = s->mixer; m.group[7].volumeDb = 0;
        if (what == 1) { m.trackDest[0] = 1; m.group[0].mute = true; } if (what == 2) m.ch[0].volumeDb = -60; if (what == 3) { m.trackDest[0] = 1; m.group[0].volumeDb = -60; } if (what == 4) { m.ch[0].volumeDb = -60; m.ch[0].send[0] = 0.5f; m.ch[0].sendPre[0] = true; } if (what == 0) m.ch[3].volumeDb = -1;
        auto p = std::make_unique<Player>(); p->options.model = PaulaOptions::Model::A500; p->setSampleRate (kRate); p->setSong (s.get()); p->mixer().syncEffectsNow (m); p->setGritClosedStudy (study); p->playSong (0); Buf o, a (480), b (480); for (int d = 0; d < 48000 * 3; d += 480) { p->render (a.data(), b.data(), 480); o.insert (o.end(), a.begin(), a.end()); } return o; };
    const char* names[] = { "both heard", "its group MUTEd", "its fader shut", "its group's fader shut", "its fader shut, a pre-fader send open" };
    for (int w = 0; w < 5; ++w)
    {
        const auto a = grit (w, false, false), b = grit (w, false, true), c = grit (w, true, false), d = grit (w, true, true); std::printf ("   track 1 plays, %-38s now %+7.1f, closed left out %+7.1f; with track 5 playing the two differ by at most %+7.1f\n", names[w], peak (a), peak (b), [&] { Buf e (c.size()); for (size_t i = 0; i < c.size(); ++i) e[i] = c[i] - d[i]; return peak (e); }());
        if (w == 0 || w == 4) must (a == b && c == d, "a track that is heard somewhere: the same bits"); else must (peak (b) < -170, "closed: silence");
        if (w == 1) { auto up = a; for (auto& v : up) v *= 30; save ("NEW-065 the leak alone, 30 times louder", up); save ("NEW-065 with track 5 - BEFORE", c); save ("NEW-065 with track 5 - AFTER", d); }
    }
    std::printf ("\n%s\n", broken ? "SOMETHING THAT MUST HOLD DOESN'T" : "Everything that must hold does."); return broken ? 1 : 0;
}
