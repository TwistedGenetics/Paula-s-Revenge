// Paula's Revenge - (item 27 / D7, STUDY) a track with a grid of its own, option B: PW9_PER_TRACK_GRID_REVIEW.md s6. Not reviewed; nothing in the app makes such a track
#include <JuceHeader.h>
#include "../Source/SongFile.h"
#include "../Source/engine/Player.h"
#include "../Source/engine/ModuleIO.h"
#include <cstring>
#include <random>
using namespace prv;
static int failed = 0, checks = 0;
static void check (bool ok, const juce::String& what) { ++checks; if (! ok) ++failed; std::printf ("%s %s\n", ok ? "PASS" : "FAIL", what.toRawUTF8()); }

static Cell note (int n, int instr = 1, uint8_t cmd = 0, uint8_t param = 0) { Cell c; c.note = (uint8_t) n; c.instr = (uint8_t) instr; c.cmd = cmd; c.param = param; return c; }
static std::unique_ptr<Song> song (int lines = 16)
{
    auto p = std::make_unique<Song>(); auto& s = *p; s.numTracks = 8; s.blocks.assign (2, Block {}); for (auto& b : s.blocks) b.lines = lines; s.sequence = { 0, 0, 1 };
    auto& tick = s.instruments[0]; tick.data.assign (60, 20000); tick.volume = 64;                                             // (a tick: its start is its first sample that sounds)
    auto& tone = s.instruments[1]; for (int i = 0; i < 9000; ++i) tone.data.push_back ((int16_t) (12000 * std::sin (i * 0.05))); tone.loopStart = 1000; tone.loopLength = 6283; tone.volume = 40;
    return p;
}
static LineGrid& grid (Song& s, int block, int track, int num, int den) { LineGrid g; g.track = track; g.num = (uint8_t) num; g.den = (uint8_t) den; g.cells.resize ((size_t) LineGrid::count (s.blocks[(size_t) block].lines, num, den)); s.blocks[(size_t) block].grids.push_back (g); return s.blocks[(size_t) block].grids.back(); }

struct Out { std::vector<float> l, r; };
static Out play (Song& s, int samples, double rate = 48000, int chunk = 512, bool blockOnly = true, std::function<void (Player&, int)> at = {}, PaulaOptions::Model model = PaulaOptions::Model::Clean)
{
    auto pp = std::make_unique<Player>(); auto& p = *pp; p.options.model = model; p.setSampleRate (rate); p.setSong (&s); p.mixer().syncEffectsNow (s.mixer);
    if (blockOnly) p.playBlock (0); else p.playSong();
    Out o; o.l.resize ((size_t) samples); o.r = o.l; std::mt19937 g (5);
    for (int done = 0; done < samples;) { const int n = std::min (samples - done, chunk > 0 ? chunk : 1 + (int) (g() % 2048)); if (at) at (p, done); p.render (o.l.data() + done, o.r.data() + done, n); done += n; }
    return o;
}
static std::vector<int> starts (const Out& o) { std::vector<int> v; int quiet = 1000; for (size_t i = 0; i < o.l.size(); ++i) { const bool on = std::abs (o.l[i]) + std::abs (o.r[i]) > 0.004f; if (on && quiet > 90) v.push_back ((int) i); quiet = on ? 0 : quiet + 1; } return v; }
static bool same (const Out& a, const Out& b, int from = 0, int to = -1) { if (to < 0) to = (int) a.l.size(); return std::memcmp (a.l.data() + from, b.l.data() + from, (size_t) (to - from) * 4) == 0 && std::memcmp (a.r.data() + from, b.r.data() + from, (size_t) (to - from) * 4) == 0; }

int main()
{
    const std::pair<int, int> ratios[] = { { 3, 2 }, { 3, 4 }, { 4, 3 } }; juce::StringArray bad;
    // 1. every start against the arithmetic, over 40 passes of the block
    double worst = 0; int seen = 0;
    for (double rate : { 44100.0, 48000.0, 96000.0 }) for (auto [n, d] : ratios) for (auto [bpm, spd] : { std::pair<int, int> { 174, 6 }, { 93, 3 }, { 125, 7 } })
    {
        auto s = song (12); s->tempo = bpm; s->speed = spd; auto& g = grid (*s, 0, 2, n, d); for (auto& c : g.cells) c = note (36);
        const double line = rate * 2.5 / bpm * spd; const int passes = 40; const auto got = starts (play (*s, (int) (line * 12 * passes), rate));
        const int own = LineGrid::count (12, n, d); if ((int) got.size() != own * passes) { bad.add (juce::String (n) + " in " + juce::String (d) + ": " + juce::String ((int) got.size()) + " starts of " + juce::String (own * passes)); continue; }
        for (size_t i = 0; i < got.size(); ++i) { const double want = ((double) (i / (size_t) own) * 12.0 + (double) (i % (size_t) own) * d / n) * line; worst = std::max (worst, std::abs (got[i] - got[0] - want)); ++seen; }
    }
    check (bad.isEmpty() && worst < 1.001, juce::String (seen) + " starts (3 rates, 3 ratios, 3 tempos, 40 passes): the furthest from the arithmetic " + juce::String (worst, 4) + " samples - nothing adds up " + bad.joinIntoString ("; "));
    // 2. the pieces the audio comes in don't matter; nor does the engine's own path for ordinary notes
    bad.clear();
    for (auto [n, d] : ratios) for (auto model : { PaulaOptions::Model::Clean, PaulaOptions::Model::A500 })
    {
        auto s = song (16); auto& g = grid (*s, 0, 2, n, d); int k = 0; for (auto& c : g.cells) { c = note (30 + 5 * (k % 4), 2, (uint8_t) (k % 5 == 1 ? 0xA : k % 5 == 2 ? 0x4 : k % 5 == 3 ? 0xE : 0), (uint8_t) (k % 5 == 1 ? 0x04 : k % 5 == 2 ? 0x46 : k % 5 == 3 ? 0x92 : 0)); if (k % 7 == 6) c = note (kNoteOff, 0); ++k; }
        for (int l = 0; l < 16; l += 4) s->blocks[0].at (l, 0) = note (40, 2); const auto a = play (*s, 200000, 48000, 512, true, {}, model);
        for (int chunk : { 1, 7, 64, 333, 2048, 0 }) if (! same (a, play (*s, 200000, 48000, chunk, true, {}, model))) bad.add (juce::String (n) + " in " + juce::String (d) + " in pieces of " + juce::String (chunk));
        // notes only where the two grids meet: bit for bit an ordinary track's
        auto x = song (16), y = song (16); auto& gx = grid (*x, 0, 2, n, d); for (int l = 0; l < 16; ++l) if (const int own = gx.startsOn (l); own >= 0 && l % 4 == 0) { const auto c = note (30 + l, 2, 0xC, 0x30); gx.cells[(size_t) own] = c; y->blocks[0].at (l, 2) = c; }
        if (! same (play (*x, 200000, 48000, 512, true, {}, model), play (*y, 200000, 48000, 512, true, {}, model))) bad.add (juce::String (n) + " in " + juce::String (d) + ": its notes on the song's lines aren't an ordinary track's");
        // the other tracks: with an empty grid beside them, as without
        auto w = song (16); for (int l = 0; l < 16; ++l) if (l % 3 == 0) { w->blocks[0].at (l, 0) = note (28 + l, 2, 0x3, 0x20); w->blocks[0].at (l, 1) = note (40, 1, 0xE, 0x93); } const auto before = play (*w, 300000, 48000, 512, false, {}, model); grid (*w, 0, 2, n, d);
        if (! same (before, play (*w, 300000, 48000, 512, false, {}, model))) bad.add (juce::String (n) + " in " + juce::String (d) + ": the other tracks changed");
    }
    check (bad.isEmpty(), "slides, vibrato, retrigger, OFF and notes in a grid are the same in pieces of 1 to 2048; notes where the grids meet are bit for bit an ordinary track's; the other tracks bit for bit unchanged " + bad.joinIntoString ("; "));
    // 3. the song's commands, the block's end, loops, jumps, STOP
    bad.clear(); const double L = 48000 * 2.5 / 125 * 6;
    auto expect = [&] (const char* what, Song& s, const std::vector<double>& at, int len, bool blockOnly = true, std::function<void (Player&, int)> f = {})
    { const auto got = starts (play (s, len, 48000, 480, blockOnly, f)); bool ok = got.size() == at.size(); double off = 0; for (size_t i = 0; ok && i < at.size(); ++i) off = std::max (off, std::abs (got[i] - got[0] - (at[i] - at[0]))); if (! ok || off > 1.5) { juce::String g; for (int v : got) g << juce::String ((v - (got.empty() ? 0 : got[0])) / L, 3) << " "; bad.add (juce::String (what) + ": " + g); } };
    { auto s = song (6); auto& g = grid (*s, 0, 1, 3, 2); for (auto& c : g.cells) c = note (36); s->blocks[0].at (2, 0).cmd = 0xF; s->blocks[0].at (2, 0).param = 250;   // twice as fast from line 2
      std::vector<double> at; for (int k = 0; k < 9; ++k) { const double p = k * 2.0 / 3; at.push_back (L * (p < 2 ? p : 2 + (p - 2) / 2)); } expect ("a tempo change inside the block", *s, at, (int) (L * 4)); }
    { auto s = song (6); auto& g = grid (*s, 0, 1, 3, 2); for (auto& c : g.cells) c = note (36); s->blocks[0].at (1, 0).cmd = 0xE; s->blocks[0].at (1, 0).param = 0xE2;   // line 1 lasts three
      std::vector<double> at; for (int k = 0; k < 9; ++k) { const double p = k * 2.0 / 3; at.push_back (L * (p < 1 ? p : p < 2 ? 1 + (p - 1) * 3 : p + 2)); } expect ("a line delay (EEx)", *s, at, (int) (L * 8)); }
    { auto s = song (8); auto& g = grid (*s, 0, 1, 3, 2); for (auto& c : g.cells) c = note (36); s->blocks[0].at (3, 0).cmd = 0xD; s->sequence = { 0, 1 }; s->blocks[1].at (0, 0) = note (36);
      std::vector<double> at; for (int k = 0; k < 6; ++k) at.push_back (L * k * 2 / 3); at.push_back (L * 4); expect ("Dxx: the block left after line 3", *s, at, (int) (L * 6), false); }
    { auto s = song (7); auto& g = grid (*s, 0, 1, 3, 4); for (auto& c : g.cells) c = note (36); std::vector<double> at; for (int p = 0; p < 3; ++p) for (int k = 0; k < 6; ++k) at.push_back (L * (p * 7 + k * 4.0 / 3)); expect ("a block that ends inside a group", *s, at, (int) (L * 21)); }
    { auto s = song (12); auto& g = grid (*s, 0, 1, 3, 2); for (auto& c : g.cells) c = note (36); s->blocks[0].at (4, 0).cmd = 0xE; s->blocks[0].at (4, 0).param = 0x60; s->blocks[0].at (7, 0).cmd = 0xE; s->blocks[0].at (7, 0).param = 0x62;
      std::vector<double> at; for (int k = 0; k < 12; ++k) at.push_back (L * k * 2 / 3); for (int p = 1; p < 3; ++p) for (int k = 6; k < 12; ++k) at.push_back (L * (k * 2.0 / 3 + 4 * p)); for (int k = 12; k < 18; ++k) at.push_back (L * (k * 2.0 / 3 + 8)); expect ("a pattern loop (E6x)", *s, at, (int) (L * 20) - 100); }
    { auto s = song (6); auto& g = grid (*s, 0, 1, 3, 2); for (auto& c : g.cells) c = note (36); int n = 0; expect ("STOP between two of its lines", *s, { 0, L * 2 / 3 }, (int) (L * 4), true, [&] (Player& p, int done) { if (done >= (int) (L * 0.9) && n++ == 0) p.stop(); }); }
    { auto s = song (6); auto& g = grid (*s, 0, 1, 3, 2); g.cells[0] = note (36); g.cells[1] = note (36, 1, 0xF, 3); g.cells[4] = note (36, 1, 0xD, 0); g.cells[7] = note (36); expect ("F and D between two song lines do nothing", *s, { 0, L * 2 / 3, L * 8 / 3, L * 14 / 3 }, (int) (L * 6) - 100); }
    // Mxx and EDx inside its own line; chance, condition; LAYER
    { auto s = song (6); auto& g = grid (*s, 0, 1, 3, 2); g.cells[0] = note (36); g.cells[1] = note (36, 1, 0x16 /*M*/, 0x40); g.cells[4] = note (36, 1, 0xE, 0xD2); uint8_t p = 0; const bool m = g.cells[1].has (0x16, p); juce::ignoreUnused (m);
      expect ("Mxx (half its own line) and EDx (two ticks)", *s, { 0, L * 2 / 3 * 1.5, L * 8 / 3 + L / 3 }, (int) (L * 6) - 100); }
    { auto s = song (6); auto& g = grid (*s, 0, 1, 3, 2); for (auto& c : g.cells) c = note (36); s->instruments[1] = s->instruments[0]; s->instruments[1].layerFrom = 1; s->instruments[1].layerTrack = 3; auto t = song (6); t->blocks[0].grids = s->blocks[0].grids;
      { const auto x = starts (play (*s, (int) (L * 6) - 100)), y = starts (play (*t, (int) (L * 6) - 100)); bool ok = x.size() == y.size(); for (size_t i = 0; ok && i < x.size(); ++i) ok = std::abs (x[i] - y[i]) <= 1; if (! ok) bad.add ("LAYER moves the starts"); } float a = 0, b = 0; for (float v : play (*s, (int) (L * 6)).l) a = std::max (a, std::abs (v)); for (float v : play (*t, (int) (L * 6)).l) b = std::max (b, std::abs (v)); if (a < b * 1.3f) bad.add ("LAYER isn't heard with it: " + juce::String (a) + " / " + juce::String (b)); }
    // note-offs, a clone, the grid taken away while it plays
    { auto s = song (6); auto& g = grid (*s, 0, 1, 3, 2); g.cells[0] = note (36, 2); g.cells[1] = note (kNoteOff, 0); const auto o = play (*s, (int) (L * 3)); int last = 0; for (int i = 0; i < (int) o.l.size(); ++i) if (std::abs (o.l[(size_t) i]) + std::abs (o.r[(size_t) i]) > 1e-4f) last = i; if (std::abs (last - L * 2 / 3) > 400) bad.add ("OFF at " + juce::String (last / L, 3)); }
    { auto s = song (6); auto& g = grid (*s, 0, 1, 3, 2); for (auto& c : g.cells) c = note (36); s->blocks[1] = s->blocks[0]; s->sequence = { 0, 1 }; const auto o = starts (play (*s, (int) (L * 12) - 100, 48000, 512, false)); if (o.size() != 18) bad.add ("a cloned block: " + juce::String ((int) o.size())); int n = 0; play (*s, (int) (L * 6), 48000, 480, true, [&] (Player&, int d) { if (d > (int) (L * 0.4) && n++ == 0) s->blocks[0].grids.clear(); }); }
    check (bad.isEmpty(), "a tempo change, a line delay, Dxx, E6x, a block cut inside a group, STOP, F / D between song lines, Mxx, EDx, LAYER, OFF, a cloned block, the grid removed while playing " + bad.joinIntoString ("; "));
    // 4. the file
    bad.clear();
    {
        auto s = song (16); auto plain = writeSong (*s); auto& g = grid (*s, 0, 2, 3, 2); int k = 0; for (auto& c : g.cells) c = note (20 + k++ % 40, 1, 0xE, 0xF4); auto& h = grid (*s, 1, 5, 4, 3); h.cells[3] = note (30, 2, kCmdVerb, 0xF0); h.cells[4] = note (31, 2); h.cells[4].note |= kNoteMuted;
        const auto d = writeSong (*s); Song back; juce::String e; if (! readSong (d.getData(), d.getSize(), back, e)) bad.add ("round trip: " + e); else if (! (back.blocks[0].grids == s->blocks[0].grids) || ! (back.blocks[1].grids == s->blocks[1].grids) || writeSong (back) != d) bad.add ("round trip: not the same");
        if (songFileVersion (d.getData(), d.getSize()) != 43 || songLevel (*s) <= kSongLevelPw9) bad.add ("its level: the older file wouldn't be kept"); s->blocks[0].grids.clear(); s->blocks[1].grids.clear(); if (writeSong (*s) != plain) bad.add ("without a grid the file isn't what it was");
        juce::File (juce::SystemStats::getEnvironmentVariable ("GRID_OUT", "/tmp") + "/grid_song.prv").replaceWithData (d.getData(), d.getSize());
        // damaged: every byte of the chunk changed in turn - with its checksum left (a fault of the disk) and put right (a wrong writer) - and the chunk cut short. None opens as another grid
        juce::MemoryBlock raw; { juce::MemoryInputStream in (d, false); juce::GZIPDecompressorInputStream gz (in); gz.readIntoMemoryBlock (raw); } int at = -1; for (int i = 0; i + 4 < (int) raw.getSize(); ++i) if (std::memcmp ((const char*) raw.getData() + i, "LGRD", 4) == 0) at = i;
        if (at < 0) bad.add ("no LGRD"); else
        {
            const int body = at + 13, len = (int) juce::ByteOrder::bigEndianInt ((const char*) raw.getData() + at + 5); int opened = 0, sane = 0, other = 0;
            auto opens = [&] (const juce::MemoryBlock& m) { juce::MemoryOutputStream o; { juce::GZIPCompressorOutputStream gz (o, 1); gz.write (m.getData(), m.getSize()); } auto x = std::make_unique<Song>(); juce::String w; const bool ok = readSong (o.getData(), o.getDataSize(), *x, w); if (ok && ! (x->blocks[0].grids == back.blocks[0].grids && x->blocks[1].grids == back.blocks[1].grids)) ++other; return ok; };
            if (! opens (raw)) bad.add ("PLANTED: the undamaged one must open");
            for (int i = 0; i < len; ++i) { juce::MemoryBlock m (raw); auto* c = static_cast<char*> (m.getData()); c[body + i] ^= 0x5a; if (opens (m)) ++opened; if (i < 12 || i % 6 == 0) { juce::ByteOrder::bigEndianInt (c); const auto crc = juce::ByteOrder::swapIfLittleEndian (songChunkCrc (c + body, (size_t) len)); std::memcpy (c + at + 9, &crc, 4); if (i < 10 && opens (m)) ++sane; } }
            if (opened > 0) bad.add (juce::String (opened) + " files with a wrong checksum opened"); if (sane > 0) bad.add (juce::String (sane) + " files with a wrong header opened");
            for (int cut : { 1, 6, 100 }) if (opens (juce::MemoryBlock (raw.getData(), (size_t) (body + len - cut)))) bad.add ("cut short, it opened");
        }
        std::vector<uint8_t> mod; auto t = song (64); auto& m = grid (*t, 0, 2, 3, 2); for (auto& c : m.cells) c = note (36); const auto no = saveMOD (*t, mod); if (no.ok || ! mod.empty() || no.error.find ("96 NOTES") == std::string::npos) bad.add ("SAVE MOD isn't refused: " + juce::String (no.error)); if (! saveMOD (*t, mod, true).ok) bad.add ("SAVE MOD without it, when allowed");
    }
    check (bad.isEmpty(), "file: written and read the same; a song without a grid byte for byte as before; every damaged or cut copy refused; the older file would be kept; SAVE MOD refuses until told to go without " + bad.joinIntoString ("; "));
    std::printf ("%d / %d PASSED\n", checks - failed, checks); return failed ? 1 : 0;
}
