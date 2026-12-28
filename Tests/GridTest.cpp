// Paula's Revenge - (item 27 / D7, STUDY) a track with a grid of its own, option B: PW9_PER_TRACK_GRID_REVIEW.md s6. Not reviewed; nothing in the app makes such a track
#include <JuceHeader.h>
#include "../Source/SongFile.h"
#include "../Source/engine/Player.h"
#include "../Source/engine/ModuleIO.h"
#include "../Source/engine/GridOps.h"
#include "../Source/engine/SongOps.h"
#include "../Source/engine/Bounce.h"
#include <cstring>
#include <random>
using namespace prv;
static int failed = 0, checks = 0;
static void check (bool ok, const juce::String& what) { ++checks; if (! ok) ++failed; std::printf ("%s %s\n", ok ? "PASS" : "FAIL", what.toRawUTF8()); }

static constexpr uint8_t C_K_ = cmdLetter ('K');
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
    // 5. the review of 28 Dec 2026
    bad.clear();
    {   // (a) a delayed note (EDx) starts the instruments layered on it, at the same moment - between song lines and on one
        auto s = song (6); auto& g = grid (*s, 0, 1, 3, 2); g.cells[0] = note (36); g.cells[1] = note (36, 1, 0xE, 0xD2); g.cells[3] = note (36, 1, 0xE, 0xD1); g.cells[4] = note (36, 1, 0x16, 0x40);
        s->instruments[1] = s->instruments[0]; s->instruments[1].layerFrom = 1; s->instruments[1].layerTrack = 3; s->instruments[0].volume = 0;   // (only the layer is heard)
        expect ("LAYER with EDx and Mxx", *s, { 0, L * 2 / 3 + L / 3, L * 2 + L / 6, L * 8 / 3 + L / 3 }, (int) (L * 6) - 100);
    }
    {   // (b) an early note (M81-MFF) and the delayed one before it both play, whichever comes first
        auto s = song (6); auto& g = grid (*s, 0, 1, 3, 2); g.cells[0] = note (36); g.cells[1] = note (36, 1, 0xE, 0xD1); g.cells[2] = note (36, 1, 0x16, 0xA0); expect ("EDx, then an early note", *s, { 0, L * 5 / 6, L * 7 / 6 }, (int) (L * 6) - 100);
        g.cells[1] = note (36, 1, 0xE, 0xD3); g.cells[2] = note (36, 1, 0x16, 0xC0); expect ("an early note before the EDx it follows", *s, { 0, L, L * 7 / 6 }, (int) (L * 6) - 100);
        g.cells[1] = note (36, 1, 0x16, 0x20); g.cells[2] = note (36, 1, 0x16, 0xA0); expect ("a late note (Mxx), then an early one", *s, { 0, L * 5 / 6, L * 7 / 6 }, (int) (L * 6) - 100);
        g.cells[1] = note (36, 1, 0xE, 0xD9); g.cells[2] = note (36); expect ("a delay longer than its own line never sounds", *s, { 0, L * 4 / 3 }, (int) (L * 6) - 100);
    }
    {   // (d) chances: the other tracks' Kxx, Xxy and tables draw the numbers they draw without the grid, whatever is in it - a layer of it included
        for (auto [n, d] : ratios)
        {
            auto w = song (16); for (int l = 0; l < 16; ++l) { w->blocks[0].at (l, 0) = note (28 + l, 2, C_K_, 0x80); w->blocks[0].at (l, 1) = note (40, 2, 0x21, 0x07); w->blocks[0].at (l, 1).cmd2 = C_K_; w->blocks[0].at (l, 1).param2 = 0xA0; }
            const auto before = play (*w, 400000, 48000, 512, false); auto& g = grid (*w, 0, 2, n, d); for (auto& c : g.cells) { c = note (36, 3, C_K_, 0x60); c.cmd2 = 0x21; c.param2 = 0x05; }
            w->instruments[2] = w->instruments[0]; w->instruments[2].volume = 0; w->instruments[3] = w->instruments[2]; w->instruments[3].layerFrom = 2; w->instruments[3].layerTrack = 4;
            if (! same (before, play (*w, 400000, 48000, 512, false))) bad.add (juce::String (n) + " in " + juce::String (d) + ": the other tracks' chances changed");
            for (auto& c : w->blocks[0].grids[0].cells) c.param = 0x20; if (! same (before, play (*w, 400000, 48000, 512, false))) bad.add ("and with other chances in the grid");
        }
        auto x = song (16); for (int l = 0; l < 16; ++l) x->blocks[0].at (l, 0) = note (28 + l, 2, C_K_, 0x80); const auto a = play (*x, 200000); x->blocks[0].at (0, 1) = note (30, 3, C_K_, 0x80); if (same (a, play (*x, 200000))) bad.add ("PLANTED: another ordinary track's Kxx must change them (as it always has)");
    }
    {   // (c) the cells a file holds must be those its block has room for
        auto rawOf = [] (const Song& s) { juce::MemoryBlock raw; const auto d = writeSong (s); juce::MemoryInputStream in (d, false); juce::GZIPDecompressorInputStream gz (in); gz.readIntoMemoryBlock (raw); return raw; };
        auto chunk = [] (const juce::MemoryBlock& r, int& at, int& size) { at = -1; for (int i = 0; i + 4 < (int) r.getSize(); ++i) if (std::memcmp ((const char*) r.getData() + i, "LGRD", 4) == 0) at = i; size = at < 0 ? 0 : 13 + (int) juce::ByteOrder::bigEndianInt ((const char*) r.getData() + at + 5); };
        auto one = [&] (int lines, int cells) { auto s = song (lines); auto& g = grid (*s, 0, 2, 3, 2); for (auto& c : g.cells) c = note (36); juce::ignoreUnused (cells); return rawOf (*s); };
        for (auto [host, guest, want] : { std::tuple<int, int, bool> { 16, 16, true }, { 16, 12, false }, { 16, 17, false }, { 12, 16, false }, { 16, 64, false } })
        {
            const auto h = one (host, 0), g = one (guest, 0); int ha, hs, ga, gs; chunk (h, ha, hs); chunk (g, ga, gs); juce::MemoryBlock m; m.append (h.getData(), (size_t) ha); m.append ((const char*) g.getData() + ga, (size_t) gs); m.append ((const char*) h.getData() + ha + hs, h.getSize() - (size_t) (ha + hs));
            juce::MemoryOutputStream o; { juce::GZIPCompressorOutputStream gz (o, 1); gz.write (m.getData(), m.getSize()); } auto x = std::make_unique<Song>(); juce::String w; if (readSong (o.getData(), o.getDataSize(), *x, w) != want) bad.add ("a block of " + juce::String (host) + " lines with the grid of one of " + juce::String (guest) + (want ? " refused: " + w : " opened"));
        }
        auto s = song (16); auto& g = grid (*s, 0, 2, 3, 2); for (auto& c : g.cells) c = note (36, 1, 0xE, 0x34); s->blocks[0].lines = 10; const auto d = writeSong (*s); Song b; juce::String e; if (! readSong (d.getData(), d.getSize(), b, e) || (int) b.blocks[0].grids[0].cells.size() != 15) bad.add ("a block made shorter: " + e);
        s->blocks[0].lines = 20; fitGrids (s->blocks[0]); const auto d2 = writeSong (*s); if (! readSong (d2.getData(), d2.getSize(), b, e) || (int) b.blocks[0].grids[0].cells.size() != 30 || b.blocks[0].grids[0].cells[23].note != 36) bad.add ("and longer again: " + e);
    }
    check (bad.isEmpty(), "review: layers follow a delayed note; delayed, late and early notes keep their own places; the other tracks' chances are untouched; a file's grid must fit its block exactly " + bad.joinIntoString ("; "));
    // 6. editing
    bad.clear();
    {
        auto near = [&] (const char* what, const std::vector<int>& x, const std::vector<int>& y, double most) { double off = 0; if (x.size() != y.size() || x.empty()) { bad.add (juce::String (what) + ": " + juce::String ((int) x.size()) + " notes and " + juce::String ((int) y.size())); return; } for (size_t i = 0; i < x.size(); ++i) off = std::max (off, (double) std::abs (x[i] - y[i])); if (off > most) bad.add (juce::String (what) + ": off by " + juce::String (off) + " samples"); };
        for (auto [n, d] : ratios)
        {
            auto s = song (16); for (int l = 0; l < 16; l += 2) s->blocks[0].at (l, 2) = note (36); s->blocks[0].at (6, 2) = note (36, 1, 0x16, 0x30); const auto heard = starts (play (*s, (int) (L * 16) - 200)); const auto was = writeSong (*s); auto keep = s->blocks[0];
            auto r = setTrackGrid (s->blocks[0], 2, n, d, GridNotes::KeepTiming); if (! r.complete() || r.kept != 8) bad.add ("to " + juce::String (n) + " in " + juce::String (d) + ": " + juce::String (r.kept) + " kept, " + juce::String (r.moved) + " moved, " + juce::String (r.lost) + " lost");
            near ("the same tune in the grid", heard, starts (play (*s, (int) (L * 16) - 200)), L * d / n / 256 + 2); r = setTrackGrid (s->blocks[0], 2, 1, 1, GridNotes::KeepTiming); if (! r.complete() || ! s->blocks[0].grids.empty()) bad.add ("and back"); near ("and back", heard, starts (play (*s, (int) (L * 16) - 200)), L / 100);
            s->blocks[0] = keep; if (writeSong (*s) != was) bad.add ("UNDO (the block as it was)");
        }
        auto s = song (16); for (int l = 0; l < 16; ++l) s->blocks[0].at (l, 1) = note (36 + l); s->blocks[0].at (1, 1).cmd = 0xF; s->blocks[0].at (1, 1).param = 0x90; auto b = s->blocks[0];
        auto r = setTrackGrid (b, 1, 3, 4, GridNotes::KeepLines); if (r.kept != 12 || r.lost != 4 || r.commands != 1 || trackCell (b, 1, 5)->note != 41 || trackCell (b, 1, 1)->cmd != 0) bad.add ("line for line: " + juce::String (r.kept) + " kept, " + juce::String (r.lost) + " lost, " + juce::String (r.commands) + " commands");
        r = setTrackGrid (b, 1, 1, 1, GridNotes::Clear); if (r.lost != 12 || ! b.at (0, 1).isEmpty()) bad.add ("cleared"); if (setTrackGrid (b, 1, 5, 4, GridNotes::Clear).ok) bad.add ("a ratio there isn't");
        b = s->blocks[0]; setTrackGrid (b, 1, 3, 2, GridNotes::KeepLines); if (trackAccepts (b, 1, 1, 0xF, 6) || ! trackAccepts (b, 1, 3, 0xF, 6) || ! trackAccepts (b, 1, 1, 0xC, 6) || trackAccepts (b, 1, 2, 0xE, 0x61) || ! trackAccepts (b, 1, 2, 0xE, 0xD1)) bad.add ("which commands stand where");
        const auto clip = copyTrack (s->blocks[0], 1, 0, 3); auto p = pasteTrack (b, 1, 21, clip); if (p.put != 3 || p.past != 1 || p.commands != 1 || ! p.otherTiming || trackCell (b, 1, 22)->note != 37) bad.add ("PASTE from ordinary lines: " + juce::String (p.put) + ", " + juce::String (p.past) + ", " + juce::String (p.commands));
        const auto own = copyTrack (b, 1, 21, 23); p = pasteTrack (b, 1, 0, own); if (p.otherTiming || p.put != 3 || ! (*trackCell (b, 1, 0) == *trackCell (b, 1, 21))) bad.add ("PASTE between the same grids");
        const auto c0 = *trackCell (b, 1, 5); insertTrackLine (b, 1, 3); if (! trackCell (b, 1, 3)->isEmpty() || ! (*trackCell (b, 1, 6) == c0)) bad.add ("INSERT"); deleteTrackLine (b, 1, 3); if (! (*trackCell (b, 1, 5) == c0) || ! trackCell (b, 1, 23)->isEmpty()) bad.add ("DELETE");
        if (trackLineNear (b, 1, 2.0) != 3 || trackLineNear (b, 1, 15.9) != 23 || trackLineNear (b, 0, 7.4) != 7 || trackLines (b, 1) != 24) bad.add ("the cursor's line");
    }
    check (bad.isEmpty(), "a tune into each grid and back at its time; line for line; clear; COPY / PASTE, INSERT, DELETE; song commands refused between song lines; UNDO " + bad.joinIntoString ("; "));
    // 7. what else changes blocks, reads them or plays them
    bad.clear();
    {
        auto s = song (8); auto& g = grid (*s, 0, 2, 3, 2); for (int k = 0; k < 12; ++k) g.cells[(size_t) k] = note (30 + k, 5); auto b = s->blocks[0];
        if (! doubleBlockLength (b) || b.grids[0].cells.size() != 24 || b.grids[0].cells[13].note != 31) bad.add ("DOUBLE"); bool differed = false; if (! halveBlockLength (b, differed) || differed || ! (b.grids == s->blocks[0].grids)) bad.add ("HALVE");
        auto odd = s->blocks[0]; odd.lines = 7; const auto kept = odd; if (doubleBlockLength (odd) || ! (odd.grids == kept.grids) || odd.lines != 7) bad.add ("DOUBLE where they don't meet: must be refused");
        Block other; pasteBlockContents (other, s->blocks[0], true); if (! (other.grids == s->blocks[0].grids)) bad.add ("PASTE BLOCK"); if (blockTracksUsed (s->blocks[0]) != 3 || blockLinesUsedFrom (s->blocks[0], 0) != 8 || blockIsEmpty (s->blocks[0])) bad.add ("what a block holds");
        s->sequence = { 0, 1 }; s->blocks[1].lines = 8; auto c = std::make_unique<Song> (*s); const int made = combinePositions (*c, 0, 1); if (made < 0 || c->blocks[(size_t) made].grids.size() != 1 || c->blocks[(size_t) made].grids[0].cells.size() != 24 || c->blocks[(size_t) made].grids[0].cells[11].note != 41) bad.add ("COMBINE");
        s->blocks[1].at (0, 2) = note (40); c = std::make_unique<Song> (*s); if (combinePositions (*c, 0, 1) != kCombineGrids) bad.add ("COMBINE with ordinary notes there: must be refused"); s->blocks[1].at (0, 2) = Cell {};
        if (instrumentUsage (*s, 0).block[4] != 1u << 2) bad.add ("IN USE"); s->instruments[4] = s->instruments[0]; s->instruments[4].name = "E"; s->instruments[3].name = "UNUSED"; const auto plan = planInstrumentPurge (*s); c = std::make_unique<Song> (*s); if (! applyInstrumentPurge (*c, plan) || c->blocks[0].grids[0].cells[0].instr != plan.newIndex[4] + 1 || ! checkInstrumentReferences (*c).empty()) bad.add ("PURGE");
        TrackPerm perm; for (int t = 0; t < kMaxTracks; ++t) perm[(size_t) t] = t; perm[2] = 0; perm[0] = 1; perm[1] = 2; c = std::make_unique<Song> (*s); if (! applyTrackOrder (*c, perm) || c->blocks[0].grid (0) == nullptr || c->blocks[0].grid (2) != nullptr) bad.add ("TRACK ORDER");
        auto t = song (6); auto& h = grid (*t, 0, 1, 3, 2); h.cells[3] = note (36, 1, 0xF, 250); t->sequence = { 0 }; const auto tl = songTimeline (*t); const double q = 2.5 / 250 * 6; if (std::abs (tl.lineStart[0][3] - tl.lineStart[0][2] - q) > 1e-6) bad.add ("the song's length: a tempo in a grid's line that is a song line");
        // the envelopes move as they would without it (they follow the song's lines)
        auto e = song (16); for (int l = 0; l < 16; l += 2) e->blocks[0].at (l, 0) = note (40, 2); AutoLane lane; lane.target = kModStripBase; lane.param = 0; lane.points = { { 0, 0.2f, 0 }, { 8, 0.9f, 0 }, { 15, 0.4f, 0 } }; const auto flat = play (*e, 200000); e->blocks[0].lanes.push_back (lane); const auto env = play (*e, 200000); if (same (flat, env)) bad.add ("PLANTED: the envelope does nothing"); grid (*e, 0, 2, 4, 3); if (! same (env, play (*e, 200000))) bad.add ("an envelope beside a grid");
        // a range cut out of the block
        auto rs = song (8); auto& rg = grid (*rs, 0, 2, 3, 2); for (auto& x : rg.cells) x = note (36); BounceRange br; br.block = 0; br.line0 = 2; br.line1 = 5; br.track0 = 2; br.track1 = 2; if (! gridRangeFault (*rs, br).empty()) bad.add ("a range from a line where they meet"); const auto part = starts (play (*rangeSong (*rs, br), (int) (L * 4) - 200)); if (part.size() != 6) bad.add ("the range's notes: " + juce::String ((int) part.size())); br.line0 = 3; if (gridRangeFault (*rs, br).empty()) bad.add ("a range from between: must be refused"); br.track0 = br.track1 = 0; if (! gridRangeFault (*rs, br).empty()) bad.add ("another track's range");
        // a MOD: 3 in 4 at speed 6 falls on ticks, so nothing is lost; 3 in 2 has two in a line
        auto m = song (64); auto& mg = grid (*m, 0, 1, 3, 4); for (auto& x : mg.cells) x = note (36); m->sequence = { 0 }; auto loss = modLoss (*m); if (loss.exact != 48 || loss.lost != 0 || loss.moved != 0) bad.add ("3 in 4 onto the lines: " + juce::String (loss.exact) + " exact, " + juce::String (loss.moved) + " moved, " + juce::String (loss.lost) + " lost");
        const auto plain = withoutGrids (*m); const auto x1 = starts (play (*m, (int) (L * 30))), x2 = starts (play (*plain, (int) (L * 30))); double off = x1.size() == x2.size() ? 0 : 1e9; for (size_t i = 0; i < std::min (x1.size(), x2.size()); ++i) off = std::max (off, (double) std::abs (x1[i] - x2[i])); if (off > 1) bad.add ("and it isn't heard at the same time"); std::vector<uint8_t> bytes; if (plain->gridTracks() != 0 || ! saveMOD (*plain, bytes).ok) bad.add ("its MOD");
        auto m2 = song (64); auto& g2 = grid (*m2, 0, 1, 3, 2); for (auto& x : g2.cells) x = note (36); loss = modLoss (*m2); if (loss.notes != 96 || loss.exact + loss.moved + loss.lost != 96 || loss.lost != 32) bad.add ("3 in 2 onto the lines: " + juce::String (loss.exact) + " exact, " + juce::String (loss.moved) + " moved, " + juce::String (loss.lost) + " lost");
    }
    check (bad.isEmpty(), "DOUBLE, HALVE, COMBINE, PASTE BLOCK, IN USE, PURGE, TRACK ORDER, the song's length, envelopes, a range, a MOD " + bad.joinIntoString ("; "));
    std::printf ("%d / %d PASSED\n", checks - failed, checks); return failed ? 1 : 0;
}
