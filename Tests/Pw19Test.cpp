// Paula's Revenge - (PW.19, 1 January 2027) BREAK LAB: its slices, sound, grooves, layers, patterns, what it writes into a song and what it keeps in the file
#define main studio_load_main
#include "StudioLoadStudy.cpp"
#undef main
#include <JuceHeader.h>
#include "../Source/SongFile.h"
#include "../Source/engine/Bounce.h"
#include "../Source/engine/BreakLab.h"
#include "../Source/DropoutLedger.h"
#include "../Source/engine/Commands.h"
#include <random>
#include <functional>
namespace
{
int bad = 0, count = 0; juce::StringArray wrong;
void check (const char* what) { ++count; if (! wrong.isEmpty()) ++bad; std::printf ("%s %s%s\n", wrong.isEmpty() ? "PASS" : "FAIL", what, wrong.isEmpty() ? "" : (" - WRONG: " + wrong.joinIntoString ("; ")).toRawUTF8()); std::fflush (stdout); wrong.clear(); }
void say (bool ok, const juce::String& what) { if (! ok) wrong.add (what); }
constexpr double kHz = 44100.0;
// a made-up break: K H S H K K S H a bar of 1/8s, each hit `late` of a 1/16 behind its place
struct Made { Instrument in; std::vector<int> at; std::vector<HitKind> kind; };
Made make (int bars, double bpm, const std::vector<double>& late = {}, bool stereo = false, const char* plan = "K.H.S.H.K.K.S.H.", float level = 0.7f)
{
    Made m; const double step = kHz * 15.0 / bpm; const int len = (int) std::lround (step * 16 * bars); std::vector<double> x ((size_t) len); std::mt19937 g (7); auto noise = [&] { return (double) g() / 2147483648.0 - 1.0; };
    for (int s = 0; s < 16 * bars; ++s)
    {
        const char c = plan[s % 16]; if (c == '.') continue; const double l = late.empty() ? 0.0 : late[(size_t) s % late.size()]; const int a = (int) std::lround ((s + l) * step); m.at.push_back (a); m.kind.push_back (c == 'K' ? HitKind::Kick : c == 'S' ? HitKind::Snare : HitKind::Hat); double last = 0;
        for (int i = 0; i < (int) (kHz * 0.14) && a + i < len; ++i) { const double t = i / kHz, n = noise(), hp = n - last; last = n; x[(size_t) (a + i)] += c == 'K' ? 0.95 * std::sin (6.2832 * (55 * t + 6 * (1 - std::exp (-t * 30)))) * std::exp (-t * 22) : c == 'S' ? (0.45 * std::sin (6.2832 * 190 * t) * std::exp (-t * 30) + 0.45 * n * std::exp (-t * 24)) : 0.3 * hp * std::exp (-t * 60); }
    }
    for (double v : x) { m.in.data.push_back ((int16_t) std::lround (std::clamp (v * level, -1.0, 1.0) * 32767)); if (stereo) m.in.dataR.push_back ((int16_t) std::lround (std::clamp (v * level * 0.5, -1.0, 1.0) * 32767)); }
    m.in.rate = m.in.natRate = kHz; m.in.name = "MADE"; return m;
}
double rms (const std::vector<float>& x, size_t a, size_t b) { double s = 0; size_t n = 0; for (size_t i = a; i < std::min (b, x.size()); ++i, ++n) s += x[i] * x[i]; return std::sqrt (s / std::max<size_t> (1, n)); }
double where (const Cell& c, int line) { uint8_t p = 0; return line + (c.has (cmdLetter ('M'), p) ? (p < 0x80 ? p : -(p - 0x80)) / 128.0 : 0.0); }
int hits (const BreakLabState& s) { int n = 0; for (int l = 0; l < s.patternLines(); ++l) n += s.pattern[(size_t) l].note > 0; return n; }
}
int main()
{
    // ---- (PW.19 review) LENGTH: straight, triplet, dotted; the old numbers as they were; what can't be reached is known. Long renders: the same samples, only as many as are wanted, bounded, stopped
    {
        const char* names[kLabLengths] = { "SOURCE", "1/32", "1/16", "1/8", "1/4", "1/2", "1 BAR", "2 BARS", "1/32T", "1/16T", "1/8T", "1/4T", "1/2T", "1/32D", "1/16D", "1/8D", "1/4D", "1/2D" }; const double steps[8] { 0, 0.5, 1, 2, 4, 8, 16, 32 };
        for (int k = 0; k < kLabLengths; ++k) say (juce::String (labLength (k).name) == names[k], "length " + juce::String (k)); for (int k = 0; k < 8; ++k) say (labLength (k).steps == steps[k], "an old length's meaning");
        for (int k = 0; k < 5; ++k) say (std::abs (labLength (8 + k).steps * 3 - labLength (1 + k).steps * 2) < 1e-12 && std::abs (labLength (13 + k).steps - labLength (1 + k).steps * 1.5) < 1e-12, "a triplet or dotted one"); auto o = labLengthOrder(); for (int k = 1; k < 16; k += 3) { const juce::String n (labLength (o[(size_t) k]).name); say (n + "T" == labLength (o[(size_t) k + 1]).name && n + "D" == labLength (o[(size_t) k + 2]).name, "the list's order"); } std::sort (o.begin(), o.end()); for (int k = 0; k < kLabLengths; ++k) say (o[(size_t) k] == k, "one isn't in the list");
        const auto m = make (1, 170); auto s = labFor (m.in); const double line = kHz * 15 / 170; for (int k = 1; k < kLabLengths; ++k) { auto t = s; t.slices[2].length = k; t.keepTime = false; const auto r = labStretch (m.in, t, 2); const auto a = labRender (m.in, t); const double got = a.points[3] - a.points[2], want = labLength (k).steps * line; say (r.can() == (std::abs (got - want) < 2), juce::String (names[k]) + ": " + juce::String (got / line, 3) + " lines, said " + (r.can() ? "yes" : "no")); }
        { auto t = s; t.slices[2].length = 1; say (! labStretch (m.in, t, 2).can() == (labLength (1).steps * line / (t.slices[3].at - t.slices[2].at) < 0.25), "1/32 of a slice that long"); auto shortOne = m.in; shortOne.data.resize (3000); auto q = labFor (shortOne); q.slices.resize (1); q.length = 3000; q.bpm = 60; q.slices[0].length = 7; say (! labStretch (shortOne, q, 0).can() && labStretch (shortOne, q, 0).asked > 2000, "2 BARS of 3000 samples"); }
        Instrument big; big.rate = big.natRate = kHz; big.data.assign ((size_t) (kHz * 40), 0); std::mt19937 g (5); for (size_t i = 0; i < big.data.size(); ++i) big.data[i] = (int16_t) (((int) (g() % 30000) - 15000) * std::exp (-(double) (i % 20000) / 3000)); auto b = labFor (big); for (auto& h : b.slices) h.stretch = 2000;
        b.keepTime = true; const auto t0 = juce::Time::getMillisecondCounterHiRes(); const auto kept = labRender (big, b); const double took = juce::Time::getMillisecondCounterHiRes() - t0; say (kept.left.size() == big.data.size(), "KEEP TIME's length"); std::printf ("     40 s at 2000%%, KEEP TIME: %.0f ms\n", took);
        b.keepTime = false; const auto no = labRender (big, b); say (no.tooLong && no.left.empty() && labSeconds (big, b) > labMostSeconds (big), "13 minutes weren't refused"); float db = 0; say (! labInstrument (big, b, nullptr, db).hasData(), "an instrument of it"); const auto one = labRender (big, b, 0); say (! one.left.empty(), "one slice of it can be heard");
        for (auto& h : b.slices) h.stretch = 100; std::atomic<bool> stop { true }; say (labRender (big, b, -1, nullptr, &stop).left.empty() && ! labInstrument (big, b, nullptr, db, &stop).hasData(), "stopped, it made something"); say (! labRender (big, b).left.empty(), "a long sample as recorded");
        // from any place, backwards too: what KEEP TIME keeps is the start of the whole
        for (bool back : { false, true }) { auto t = s; t.crossfade = 0; for (auto& h : t.slices) { h.stretch = 370; h.reverse = back; h.decay = 60; } t.keepTime = false; const auto whole = labRender (m.in, t); t.keepTime = true; const auto cut = labRender (m.in, t); for (size_t i = 0; i < t.slices.size(); ++i) { const int a = cut.points[i], n = (i + 1 < t.slices.size() ? cut.points[i + 1] : (int) cut.left.size()) - a - 60; bool same = true; for (int k = 0; k < n && same; ++k) same = cut.left[(size_t) (a + k)] == whole.left[(size_t) (whole.points[i] + k)]; say (same, juce::String (back ? "backwards " : "") + "slice " + juce::String ((int) i)); } }
        check ("LENGTH's eighteen, and what can't be reached; long renders are quick, bounded and can be stopped, sample for sample the same");
    }
    // ---- the driver's dropouts: every one counted, and which came round a change of the device
    {
        DropoutLedger d; d.count (0, 0); say (d.count (3, 1000) == 3 && d.total == 3 && d.near == 0, "three of its own"); d.device (false, 2500); say (d.near == 3, "1.5 s before a change"); d.count (5, 4400); say (d.near == 5, "1.9 s after it"); d.count (6, 9000); say (d.total == 6 && d.near == 5, "far from it"); d.device (true, 20000); say (d.near == 5, "an old one moved");
        say (d.count (2, 20100) == 2 && d.total == 8 && d.near == 7, "the count from 0 again: both are new"); d.count (-1, 21000); say (d.total == 8, "no device"); say (d.count (1, 30000) == 1 && d.total == 9 && d.near == 7 && d.changes == 2 && d.restarts == 1, "after it"); check ("the driver's dropouts: none left out, those round a device change told apart");
    }
    // ---- slices
    {
        const auto m = make (2, 170); auto s = labFor (m.in); say (s.bars == 2 && std::abs (labBpm (m.in, s) - 170) < 0.01, "bars " + juce::String (s.bars) + ", " + juce::String (labBpm (m.in, s), 2) + " BPM");
        int near = 0; for (int a : m.at) for (const auto& h : s.slices) if (std::abs (h.at - a) < kHz * 0.006) { ++near; break; } say (near == (int) m.at.size() && s.slices.size() == m.at.size(), juce::String (near) + " of " + juce::String ((int) m.at.size()) + " hits found, " + juce::String ((int) s.slices.size()) + " slices");
        const auto k = labKinds (m.in, s); int right = 0; for (size_t i = 0; i < std::min (k.size(), m.kind.size()); ++i) right += k[i] == m.kind[i]; std::printf ("     drums named: %d of %d\n", right, (int) m.kind.size()); say (right >= (int) m.kind.size() - 1, "drums " + juce::String (right));
        s.slices[3].kind = (int) HitKind::Other; say (labKinds (m.in, s)[3] == HitKind::Other, "a kind by hand");
        // a locked one stays, with what was done to it, whatever is cut again
        say (labMove (m.in, s, 2, s.slices[2].at + 700), "move"); const int at = s.slices[2].at; s.slices[2].lock = true; s.slices[2].gain = -6; say (! labMove (m.in, s, 2, at + 50) && ! labRemove (m.in, s, 2), "a locked one moved or went");
        for (int cut : { 4, 8, 16, 32, 64, 0 }) { s.cut = cut; const auto c = labDetect (m.in, s); int found = -1; bool order = s.slices[0].at == 0; for (size_t i = 0; i < s.slices.size(); ++i) { if (s.slices[i].at == at) found = (int) i; if (i > 0 && s.slices[i].at <= s.slices[i - 1].at) order = false; } say (found > 0 && s.slices[(size_t) found].lock && s.slices[(size_t) found].gain == -6 && order && c.slices <= 64 && (cut == 0 || c.slices >= cut - 1), "cut " + juce::String (cut) + ": " + juce::String (c.slices)); }
        // adding and removing: on a zero crossing, in order; the preview goes on playing the same places
        s = labFor (m.in); labAsPlayed (m.in, s); auto places = [&] { std::vector<int> p; for (int l = 0; l < s.patternLines(); ++l) if (s.pattern[(size_t) l].note) p.push_back (s.slices[(size_t) sliceForNote (s.pattern[(size_t) l].note, (int) s.slices.size())].at); return p; }; const auto was = places(); const int added = labAdd (m.in, s, (s.slices[4].at + s.slices[5].at) / 2);
        say (added == 5 && places() == was, "a slice added moves the preview's"); say (labRemove (m.in, s, 5) && places() == was, "and removed"); say (! labRemove (m.in, s, 0), "the first went");
        for (int ns : { 1, 16, 60, 61, 64 }) for (int i = 0; i < ns; ++i) say (sliceForNote (noteForSlice (i, ns), ns) == i, "note of slice " + juce::String (i) + " of " + juce::String (ns));
        check ("slices: found, named, locked, cut 4 to 64, moved, added, removed; every one of 64 has its note; the preview follows");
    }
    // ---- the sound
    for (bool stereo : { false, true })
    {
        const auto m = make (1, 170, {}, stereo); auto s = labFor (m.in); auto a = labRender (m.in, s); bool same = a.left.size() == m.in.data.size() && a.points == s.points() && a.right.empty() != stereo; for (size_t i = 0; same && i < a.left.size(); ++i) same = a.left[i] * 32768.0f == (float) m.in.data[i]; say (same, "untouched, it isn't the sample");
        auto one = [&] (const std::function<void (LabSlice&)>& f, int i = 2) { auto t = s; f (t.slices[(size_t) i]); return std::pair { t, labRender (m.in, t) }; }; const size_t p2 = (size_t) s.slices[2].at, p3 = (size_t) s.slices[3].at, p5 = (size_t) s.slices[5].at;
        auto [g, ga] = one ([] (LabSlice& h) { h.gain = -6; }); say (std::abs (20 * std::log10 (rms (ga.left, p2 + 200, p3 - 400) / rms (a.left, p2 + 200, p3 - 400)) + 6) < 0.05, "gain"); say (std::equal (ga.left.begin() + (long) p3, ga.left.end(), a.left.begin() + (long) p3) && std::equal (ga.left.begin(), ga.left.begin() + (long) s.slices[1].at, a.left.begin()), "other slices changed");
        auto [r, ra] = one ([] (LabSlice& h) { h.reverse = true; }); say (rms (ra.left, p3 - 2500, p3 - 200) > 4 * rms (ra.left, p2, p2 + 1000), "reverse");
        auto [t, ta] = one ([] (LabSlice& h) { h.stretch = 200; }); say (ta.left.size() == a.left.size() && ta.points == a.points, "KEEP TIME moved a hit"); t.keepTime = false; ta = labRender (m.in, t); say (std::abs ((int) ta.left.size() - (int) a.left.size() - (int) (p3 - p2)) <= 2 && ta.points[3] - ta.points[2] >= (int) (2 * (p3 - p2)) - 2, "STRETCH 200 %, KEEP TIME off: " + juce::String ((int) ta.left.size() - (int) a.left.size()) + " longer, not " + juce::String ((int) (p3 - p2)));
        auto [l, la] = one ([] (LabSlice& h) { h.length = 4; }); l.keepTime = false; la = labRender (m.in, l); say (std::abs (la.points[3] - la.points[2] - kHz * 60 / 170) < 3, "LENGTH 1/4: " + juce::String (la.points[3] - la.points[2]));
        auto [u, ua] = one ([] (LabSlice& h) { h.pitch = 12; }); u.keepTime = false; ua = labRender (m.in, u); say (std::abs (ua.points[3] - ua.points[2] - (int) (p3 - p2) / 2) <= 1, "PITCH +12 alone: half as long");
        auto [b, ba] = one ([] (LabSlice& h) { h.bits = 4; }); int steps = 0; for (size_t i = p2; i < p3 - 400; ++i) steps += std::abs (std::remainder (ba.left[i], 1.0 / 8.0)) > 1e-5; say (steps == 0, "BITS 4: " + juce::String (steps) + " off the steps");
        const size_t p1 = (size_t) s.slices[1].at; auto [f, fa] = one ([] (LabSlice& h) { h.filter = -70; }, 1);   // (a hat through a low-pass, a kick through a high-pass)
        auto [h, ha] = one ([] (LabSlice& q) { q.filter = 60; }, 0); say (rms (fa.left, p1, p1 + 1500) < 0.2 * rms (a.left, p1, p1 + 1500) && rms (ha.left, 200, 3000) < 0.35 * rms (a.left, 200, 3000), "FILTER");
        auto [d, da] = one ([] (LabSlice& q) { q.decay = 0; }); say (rms (da.left, (p2 + p3) / 2, p3) < 0.05 * rms (a.left, (p2 + p3) / 2, p3) + 1e-5, "DECAY"); auto [at, aa] = one ([] (LabSlice& q) { q.attack = 20; }, 0); say (rms (aa.left, 0, 60) < 0.15 * rms (a.left, 0, 60), "ATTACK");
        say (std::abs (ga.left[p3 - 1]) < std::abs (a.left[p3 - 1]) + 1e-4f && p5 > p3, "no fade at a changed end"); const auto single = labRender (m.in, t, 2); say (single.points.size() == 1 && (int) single.left.size() == (int) (2 * (p3 - p2)), "a slice by itself");
        // SAVE NEW: the source untouched; turned down only as far as it would clip
        auto loud = s; for (auto& q : loud.slices) q.gain = 12; float db = 0; const auto before = m.in.data; const auto n = labInstrument (m.in, loud, nullptr, db); int top = 0; for (auto v : n.data) top = std::max (top, std::abs ((int) v)); say (db < -1 && top >= 32760 && m.in.data == before && n.slices == loud.points() && n.sliceKeys && n.lab == nullptr && n.syncLines == 16, "SAVE NEW: " + juce::String (db, 1) + " dB, top " + juce::String (top)); float none = 1; labInstrument (m.in, s, nullptr, none); say (none == 0.0f, "turned down for nothing");
        check (stereo ? "the sound, stereo" : "the sound: untouched it is the sample itself; every dial does its own, to its own slice; KEEP TIME; SAVE NEW");
    }
    // ---- layer
    {
        const auto m = make (1, 170); auto s = labFor (m.in); auto kick = make (1, 170, {}, false, "K...............").in; kick.data.resize (6000); s.layer = 1; s.layerLevel = 0; const auto a = labRender (m.in, s), b = labRender (m.in, s, -1, &kick); const auto k = labKinds (m.in, s); say (b.left.size() == a.left.size(), "its length");
        for (size_t i = 0; i < k.size(); ++i) { double d = 0; const size_t p = (size_t) s.slices[i].at; for (size_t q = p; q < p + 800; ++q) d = std::max (d, (double) std::abs (a.left[q] - b.left[q])); say ((d > 0.05) == (k[i] == HitKind::Kick || k[i] == HitKind::Snare), juce::String ("a layer under a ") + hitName (k[i])); }
        auto other = make (1, 140, {}, true); other.in.slices = other.at; other.in.slices[0] = 0; other.in.sliceKeys = true; s.layerKinds = { false, false, true, false }; const auto c = labRender (m.in, s, -1, &other.in); say (! c.right.empty() && c.left.size() == a.left.size(), "a stereo layer"); double d = 0; for (size_t q = 0; q < 800; ++q) d = std::max (d, (double) std::abs (a.left[q] - c.left[q])); say (d == 0, "hats only, and the kick has one");
        check ("LAYER: one drum under the hits asked for, or a break's own matching hits; nothing under the others; the length stays");
    }
    // ---- as played: where its slices are, to 1/128 of a line; heard, it is the break
    {
        std::vector<double> late { 0, 0, 0.12, 0, 0.2, 0, 0.3, 0, -0.1, 0, 0.45, 0, 0.1, 0, 0.55, 0 }; const auto m = make (1, 170, late); auto s = labFor (m.in); s.slices.clear(); for (int a : m.at) { LabSlice h; h.at = a; s.slices.push_back (h); } s.patternBars = 2; const auto p = labAsPlayed (m.in, s); say (p.hits == 16 && p.crowded == 0, juce::String (p.hits) + " hits"); double worst = 0;
        for (int l = 0; l < 32; ++l) if (const auto& c = s.pattern[(size_t) l]; c.note) { const int i = sliceForNote (c.note, (int) s.slices.size()); const double want = s.slices[(size_t) i].at / (kHz * 15 / 170) + (l >= 15 && where (c, l) > 15.9 ? 16 : 0); worst = std::max (worst, std::abs (want - where (c, l))); } say (worst < 0.011, "off by " + juce::String (worst, 4) + " of a line");
        s.exact = false; labAsPlayed (m.in, s); uint8_t q = 0; for (const auto& c : s.pattern) say (! c.has (cmdLetter ('M'), q), "on the grid, and timed"); s.exact = true;
        // more hits than lines: said, never dropped in silence
        auto dense = labFor (m.in); dense.cut = 64; labDetect (m.in, dense); const auto d = labAsPlayed (m.in, dense); say (d.hits + d.crowded + d.beyond == 64 * 2 && d.crowded > 0, "64 slices in a bar: " + juce::String (d.hits) + " + " + juce::String (d.crowded) + " + " + juce::String (d.beyond));
        // heard
        labAsPlayed (m.in, s); Song song; song.tempo = 170; song.speed = 6; auto ps = labPreviewSong (song, m.in, s, nullptr); BounceRange r; r.line1 = 31; BounceResult out; std::string e; PaulaOptions o; o.model = PaulaOptions::Model::Clean; o.crunch8ch = false; say (bounceRange (*ps, o, kHz, r, out, [] (int, const Instrument&, double) { return std::unique_ptr<PluginSynth>(); }, e), "not heard: " + e);
        int found = 0; for (size_t i = 1; i < m.at.size(); ++i) { const double want = m.at[i]; size_t best = 0; double top = 0; for (size_t k = (size_t) want - 300; k < (size_t) want + 300 && k + 40 < out.left.size(); ++k) { const double v = rms (out.left, k, k + 40) - rms (out.left, k - 40, k); if (v > top) { top = v; best = k; } } found += std::abs ((double) best - want) < 90; } std::printf ("     heard where it was played: %d of %d\n", found, (int) m.at.size() - 1); say (found >= (int) m.at.size() - 2, "heard " + juce::String (found));
        check ("the break as played: each hit where it was, on its own line with Mxx; too many for the lines is said; heard, they come when they did");
    }
    // ---- groove
    {
        std::vector<double> late { 0, 0, 0.15, 0, 0.1, 0, 0.15, 0, 0, 0, 0.15, 0, 0.1, 0, 0.15, 0 }; const auto m = make (4, 165, late); auto s = labFor (m.in); say (labTakeGroove (m.in, s), "none taken"); for (int k : { 0, 2, 4, 6, 8, 10, 12, 14 }) say (std::abs (s.groove.late[(size_t) k] - late[(size_t) k] * 100) <= 3, "1/16 " + juce::String (k + 1) + ": " + juce::String (s.groove.late[(size_t) k]) + " %"); say (s.groove.accent[2] < 90 && s.groove.accent[4] > s.groove.accent[2], "accents");
        Block b; b.lines = 64; for (int l = 0; l < 64; l += 2) for (int t : { 0, 3 }) b.at (l, t) = { 40, 2, 0, 0 }; b.at (2, 0).cmd = 0xE; b.at (2, 0).param = 0xD2; b.at (4, 0).cmd = 0xA; b.at (4, 0).param = 1; b.at (4, 0).cmd2 = 0x9; b.at (4, 0).param2 = 3; b.at (6, 0).cmd = cmdLetter ('M'); b.at (6, 0).param = 0xA0; const auto orig = b;
        const auto r = labApplyGroove (&b.at (0, 0), (int) kMaxTracks, 64, s.groove, 100, true, false); say (r.noRoom == 1 && r.timed == 1, "no room " + juce::String (r.noRoom) + ", replaced " + juce::String (r.timed)); say (b.at (2, 0) == orig.at (2, 0) && b.at (4, 0) == orig.at (4, 0), "a delayed or a full one changed"); for (int l = 8; l < 64; l += 2) say (std::abs (where (b.at (l, 0), l) - l - s.groove.late[(size_t) l % 16] / 100.0) < 0.01, "line " + juce::String (l)); for (int l = 0; l < 64; ++l) say (b.at (l, 3) == orig.at (l, 3), "another track changed");
        auto half = orig; labApplyGroove (&half.at (0, 0), (int) kMaxTracks, 64, s.groove, 0, true, true); bool same = true; for (int l = 0; l < 64; ++l) same = same && half.at (l, 0) == orig.at (l, 0); say (same, "AMOUNT 0 changed something"); labApplyGroove (&half.at (0, 3), (int) kMaxTracks, 64, s.groove, 100, false, true); uint8_t p = 0; say (half.at (2, 3).has (0xC, p) && p < 64 && ! half.at (2, 3).has (cmdLetter ('M'), p), "VOLUME alone");
        for (int i = 0; i < kReadyGrooves; ++i) say (readyGroove (i).heard == 0xFFFF && juce::String (readyGrooveName (i)).isNotEmpty(), "ready groove"); auto quiet = make (1, 170, {}, false, "K..............."); auto q = labFor (quiet.in); say (! labTakeGroove (quiet.in, q), "a groove from one hit");
        check ("GROOVE: taken to 3 % of a 1/16, laid on the notes asked for; notes with EDx or no room are left and counted");
    }
    // ---- patterns
    {
        const auto m = make (1, 170); auto s = labFor (m.in); const auto k = labKinds (m.in, s); const int ns = (int) s.slices.size(); auto fine = [&] (const BreakLabState& x, const juce::String& what) { for (int l = 0; l < kLabLines; ++l) { const auto& c = x.pattern[(size_t) l]; say (c.note == 0 || (sliceForNote (c.note, ns) >= 0 && c.instr == 1), what + ": line " + juce::String (l)); say (l < x.patternLines() || c.isEmpty() || &x != &s, what + ": past its end"); say (commandKnown (c.cmd) && commandKnown (c.cmd2), what + ": a command"); } };
        for (int bars : { 1, 2, 4 }) for (int st = 0; st < kBeatStyles; ++st) { s.patternBars = bars; s.style = st; s.pattern.fill ({}); const auto r = labWriteBeat (s, k, 11u + (uint32_t) st); say (r.notes > bars * 3 && hits (s) == r.notes, juce::String (beatStyleName (st)) + ": " + juce::String (r.notes) + " notes"); fine (s, beatStyleName (st)); auto t = s; labMutate (t, k, 5); fine (t, "MUTATE"); auto u = s; labRerollBar (u, k, bars - 1, 9); for (int l = 0; l < (bars - 1) * 16; ++l) say (u.pattern[(size_t) l] == s.pattern[(size_t) l], "RE-ROLL BAR touched another"); }
        s.patternBars = 2; s.style = 0; labAsPlayed (m.in, s); const auto base = s; std::array<Cell, kLabLines> other = base.pattern; std::reverse (other.begin(), other.begin() + 32);
        for (int t = 0; t < kLabTools; ++t) for (uint32_t take = 0; take < 12; ++take)
        {
            auto x = base; x.tool = t; const auto r = labApplyTool (x, k, 6, take, &other); fine (x, labToolName (t)); say (r.refused || (x.before == base.pattern && x.canRevert), juce::String (labToolName (t)) + ": REVERT"); if (take == 3) say (r.notes > 0, juce::String (labToolName (t)) + " did nothing"); auto y = base; y.tool = t; labApplyTool (y, k, 6, take, &other); say (y.pattern == x.pattern, "the same take, another result");
            if (t == (int) LabTool::Shuffle || t == (int) LabTool::RandomSlices || t == (int) LabTool::Humanise || t == (int) LabTool::Ratchets) for (int l = 0; l < 32; ++l) say ((x.pattern[(size_t) l].note > 0) == (base.pattern[(size_t) l].note > 0), juce::String (labToolName (t)) + ": the rhythm");
            if (t == (int) LabTool::Rotate || t == (int) LabTool::ShiftTime || t == (int) LabTool::GhostNotes) say (hits (x) >= hits (base), juce::String (labToolName (t)) + ": a hit was lost");
            if (t != (int) LabTool::HalfTime && t != (int) LabTool::DoubleTime && t != (int) LabTool::Rotate) { auto z = base; z.tool = t; z.ask[(size_t) t][0] = 0; if (t != (int) LabTool::GhostRoll) { labApplyTool (z, k, 6, take, &other); say (z.pattern == base.pattern, juce::String (labToolName (t)) + ": AMOUNT 0 changed something"); } }
        }
        auto sh = base; sh.exact = false; labAsPlayed (m.in, sh); sh.tool = (int) LabTool::ShiftTime; sh.ask[(size_t) sh.tool][0] = 50; labApplyTool (sh, k, 6, 0); double off = 0; for (int l = 0; l < 32; ++l) if (sh.pattern[(size_t) l].note) off = std::max (off, std::abs (std::fmod (where (sh.pattern[(size_t) l], l) - 0.5 + 32.25, 1.0) - 0.25)); say (off < 0.02, "SHIFT TIME by half a step: off by " + juce::String (off, 3));
        check ("patterns: twelve styles, MUTATE, RE-ROLL BAR and twelve tools at 1, 2 and 4 bars: notes of the break and known commands only, nothing lost, REVERT, AMOUNT 0 changes nothing");
    }
    // ---- into a song
    {
        const auto m = make (1, 170); auto s = labFor (m.in); labAsPlayed (m.in, s); auto song = std::make_unique<Song>(); auto& b = song->blocks[0]; b.lines = 64; b.at (0, 2) = { 30, 9, 0, 0 }; b.at (1, 2) = { 31, 9, 0xC, 0x20 }; b.at (40, 2) = { 0, 0, 0xA, 2 }; b.at (5, 1) = { 30, 9, 0, 0 }; const auto was = b; const auto plan = labPlanWrite (*song, s, 4, 0, 2); say (plan.others == 3 && plan.own == 0 && plan.left == 2 && plan.hits == 32, "the plan: " + juce::String (plan.others) + " others, " + juce::String (plan.left) + " in the way, " + juce::String (plan.hits) + " hits");
        const auto w = labWriteInto (*song, s, 4, (int) s.slices.size(), 0, 2, false); say (w.left == 2 && w.hits == 30 && b.at (0, 2) == was.at (0, 2) && b.at (1, 2) == was.at (1, 2) && b.at (40, 2) == was.at (40, 2), "occupied lines weren't left"); for (int l = 0; l < 64; ++l) for (int t = 0; t < kMaxTracks; ++t) if (t != 2) say (b.at (l, t) == was.at (l, t), "another track changed"); say (b.at (4, 2).instr == 5 && b.at (36, 2).note == b.at (4, 2).note, "its notes, and again to the block's end");
        const auto r = labWriteInto (*song, s, 4, (int) s.slices.size(), 0, 2, true); say (r.hits == 32 && b.at (0, 2).instr == 5 && b.at (1, 2).isEmpty(), "replace"); check ("CHOP HERE: what is there is counted first, and kept unless it is to be replaced; other tracks never touched");
    }
    // ---- the file
    {
        const auto m = make (1, 170); auto song = std::make_unique<Song>(); song->instruments[3] = m.in; song->newSongChoices(); const auto plain = writeSong (*song); auto s = labFor (m.in); labAsPlayed (m.in, s); s.slices[2].gain = 3.5f; s.slices[3].reverse = s.slices[3].lock = true; s.slices[4].kind = 1; s.tool = 8; s.ask[8][0] = -5; s.layer = 7; s.bpm = 171.5; labTakeGroove (m.in, s); labWriteBeat (s, labKinds (m.in, s), 3); song->instruments[3].lab = std::make_shared<BreakLabState> (s);
        const auto f = writeSong (*song); auto t = std::make_unique<Song>(); juce::String e; say (readSong (f.getData(), f.getSize(), *t, e) && t->instruments[3].lab != nullptr && *t->instruments[3].lab == s && writeSong (*t) == f, "written and read: " + e); say (songLevel (*song) == songLevel (*t) && songLevel (*song) <= 43, "asks for a newer build"); auto back = std::make_unique<Song> (*song); back->instruments[3].lab.reset(); say (writeSong (*back) == plain, "without it, the file isn't as it was");
        say (labFor (t->instruments[3]) == s, "taken up again"); auto cut = t->instruments[3]; cut.data.resize (cut.data.size() - 1000); say (labFor (cut).slices.size() > 0 && ! (labFor (cut) == s), "another sample, and the old state used"); auto re = t->instruments[3]; re.slices = { 0, s.slices[3].at, 9000 }; const auto rs = labFor (re); say (rs.slices.size() == 3 && rs.slices[1].reverse && rs.slices[1].lock, "sliced elsewhere: not taken over");
        InstrumentFile i; const auto one = writeInstrument (*song, 3); say (readInstrument (one.getData(), one.getSize(), i, e) && i.instrument.lab != nullptr && i.instrument.lab->layer == -1 && i.instrument.lab->slices == s.slices, "a saved instrument: " + e);
        // broken in every place: the song always opens, the sample and its slices as they were
        juce::MemoryInputStream in (f, false); juce::GZIPDecompressorInputStream gz (in); juce::MemoryBlock raw; gz.readIntoMemoryBlock (raw); size_t at = 0; const auto* d = static_cast<const char*> (raw.getData()); for (size_t k = raw.getSize() - 4; k-- > 0;) if (std::memcmp (d + k, "BLAB", 4) == 0) { at = k; break; } say (at > 0, "no BLAB"); std::mt19937 g (3); int opened = 0, tried = 0;
        for (int k = 0; k < 400; ++k) { juce::MemoryBlock x (raw); auto* q = static_cast<char*> (x.getData()); q[at + 12 + g() % 900] = (char) g(); juce::MemoryOutputStream z; { juce::GZIPCompressorOutputStream gzo (z, 1); gzo.write (x.getData(), x.getSize()); } auto u = std::make_unique<Song>(); juce::String why; ++tried; if (readSong (z.getData(), z.getDataSize(), *u, why)) { ++opened; say (u->instruments[3].data == m.in.data, "the sample changed"); if (u->instruments[3].lab != nullptr) { auto l = labFor (u->instruments[3]); labRender (u->instruments[3], l); labKinds (u->instruments[3], l); } } } std::printf ("     broken 400 ways: %d open\n", opened); say (opened > tried * 9 / 10, "only " + juce::String (opened) + " opened");
        check ("the file: BLAB kept and read back to the bit, a song without one as it was, the format no newer; damaged, the song still opens");
    }
    std::printf ("%d of %d passed\n", count - bad, count); return bad ? 1 : 0;
}
