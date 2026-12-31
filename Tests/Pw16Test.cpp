// Paula's Revenge - (PW.16, 31 Dec 2026) NEW-014: a song file written by the code of each of the formats 1 to 42 says today what it said to the build that wrote it, plays, and is saved again without loss. And PR-DSP-021:
// the LOW-END CHECK's peak slips away by the time gone, whatever the block. Tests/data/frozen/old: the files, and beside each what its own build read back from it (Tests/FrozenDump.h)
#define main studio_load_main
#include "StudioLoadStudy.cpp"
#undef main
#include <JuceHeader.h>
#include "../Source/SongFile.h"
#include "../Source/engine/LowEnd.h"
#include "FrozenDump.h"
namespace
{
int bad = 0, count = 0; juce::StringArray wrong;
void check (const char* what) { ++count; if (! wrong.isEmpty()) ++bad; std::printf ("%s %s%s\n", wrong.isEmpty() ? "PASS" : "FAIL", what, wrong.isEmpty() ? "" : (" - WRONG: " + wrong.joinIntoString ("; ")).toRawUTF8()); wrong.clear(); }
juce::StringArray lines (const Song& s) { juce::StringArray a; for (const auto& l : frozen::dump (s)) a.add (juce::String (l)); return a; }
juce::String keyOf (const juce::String& l) { return l.upToFirstOccurrenceOf ("=", false, false); }
juce::String valueOf (const juce::StringArray& a, const juce::String& key) { for (const auto& l : a) if (keyOf (l) == key) return l.fromFirstOccurrenceOf ("=", false, false); return "(NONE)"; }

void old()
{
    const auto dir = juce::File (__FILE__).getParentDirectory().getChildFile ("data/frozen/old"); int files = 0, values = 0, played = 0; juce::StringArray again, silent;
    for (int v = 1; v <= 42; ++v)
    {
        if (v == 37) continue;   // (golden_v37.prv: prv_file_test)
        const auto n = "v" + juce::String (v).paddedLeft ('0', 2); juce::MemoryBlock m; if (! dir.getChildFile (n + ".prv").loadFileAsData (m)) { wrong.add (n + " isn't there"); continue; }
        const int says = songFileVersion (m.getData(), m.getSize()); if (says != v) wrong.add (n + " says format " + juce::String (says));
        auto s = std::make_unique<Song>(); juce::String e; if (! readSong (m.getData(), m.getSize(), *s, e)) { wrong.add (n + " not opened: " + e); continue; }
        ++files; const auto now = lines (*s); juce::StringArray then; then.addLines (dir.getChildFile (n + ".txt").loadFileAsString());
        for (const auto& l : then) if (l.isNotEmpty()) { const auto k = keyOf (l), is = valueOf (now, k), was = l.fromFirstOccurrenceOf ("=", false, false); ++values; if (is != was) wrong.add (n + " " + k + " " + was + " -> " + is); }
        for (const auto& l : now) if (l.startsWith ("block") && ! then.contains (l) && valueOf (then, keyOf (l)) == "(NONE)" && ! keyOf (l).endsWith (".name")) wrong.add (n + " new: " + l);
        // written by today's code, and read again: the same song
        const auto w = writeSong (*s); auto t = std::make_unique<Song>(); if (! readSong (w.getData(), w.getSize(), *t, e) || lines (*t) != now) again.add (n);
        // and it plays
        auto p = std::make_unique<Player>(); p->setSampleRate (48000); p->synths().prepare (48000, MixerEngine::kMaxBlock); p->synths().readyForRender (*s); p->setSong (s.get()); p->mixer().syncEffectsNow (s->mixer); std::vector<float> l (64), r (64); p->render (l.data(), r.data(), 64); p->playSong(); float top = 0; bool finite = true; for (int k = 0; k < 1500; ++k) { p->render (l.data(), r.data(), 64); for (float x : l) { finite = finite && std::isfinite (x); top = std::max (top, std::abs (x)); } }
        if (top > 0.01f && finite) ++played; else silent.add (n);
    }
    std::printf ("     %d files, %d values compared, %d played\n", files, values, played);
    check ("a song written by each of the formats 1 to 42 (37 in prv_file_test): opened today, every value as the build that wrote it read it");
    if (! again.isEmpty()) wrong.add (again.joinIntoString (" ")); check ("... saved by today's app and opened again: the same song");
    if (! silent.isEmpty()) wrong.add (silent.joinIntoString (" ")); check ("... and each one plays");
}
void meter()
{
    // 0.5 once, then quiet noise: what the peak says 3.05 s later, in five block sizes and two rates
    for (double r : { 48000.0, 96000.0 })
    {
        std::vector<float> said; for (int block : { 32, 64, 256, 512, 2048 }) { LowEndCheck c; c.prepare (r); std::vector<float> b ((size_t) block); const int n = (int) (3.2 * r); juce::Random q (1); for (int d = 0; d < n; d += block) { for (auto& x : b) x = 0.001f * q.nextFloat(); if (d == 0) b[0] = 0.5f; c.process (b.data(), b.data(), block); } said.push_back (c.report().peakDb); }
        const float lo = *std::min_element (said.begin(), said.end()), hi = *std::max_element (said.begin(), said.end()); std::printf ("     %.0f Hz: %.1f %.1f %.1f %.1f %.1f dB\n", r, said[0], said[1], said[2], said[3], said[4]); if (hi - lo > 4.5f || hi > -12 || lo < -40) wrong.add (juce::String (r) + ": " + juce::String (lo, 1) + " to " + juce::String (hi, 1));
    }
    check ("PR-DSP-021: the LOW-END CHECK's peak slips away at one speed for blocks of 32 to 2048, at 48 and 96 kHz");
}
}
int main() { std::setvbuf (stdout, nullptr, _IOLBF, 0); old(); meter(); std::printf ("%d / %d PASSED%s\n", count - bad, count, bad ? " - FAILED" : ""); return bad ? 1 : 0; }
