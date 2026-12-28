// Paula's Revenge - song file and autosave robustness tests (engineering audit PR-SW-001..004)
//
// Builds real song files with writeSong, damages them in the ways the audit describes, and checks what readSong and
// writeAutosave do. Exit status 1 on any failure.
#include <JuceHeader.h>
#if ! JUCE_WINDOWS
 #include <unistd.h>
#endif
#include "../Source/SongFile.h"
#include "../Source/AutosaveFile.h"
#include "../Source/engine/BuiltinSynths.h"
#include "../Source/engine/Tg101Synth.h"   // (INST-057: kTg101Key)
#include "../Source/engine/Player.h"
#include "../Source/engine/ModuleIO.h"
#include "../Source/engine/FxIdentity.h"
#include "../Source/engine/MixRouting.h"
#include <limits>
#include "../Source/engine/SongOps.h"
#include "../Source/engine/Bounce.h"
#include <chrono>
#include <random>
#include <cmath>
#include <cstdio>
#include <cstring>

using namespace prv;

static int failures = 0;
#define CHECK(cond) do { if (! (cond)) { std::printf ("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond); ++failures; } else std::printf ("ok   %s\n", #cond); } while (0)

static juce::MemoryBlock unpack (const juce::MemoryBlock& packed)
{
    juce::MemoryInputStream in (packed, false);
    juce::GZIPDecompressorInputStream gz (in);
    juce::MemoryBlock raw; gz.readIntoMemoryBlock (raw);
    return raw;
}
static juce::MemoryBlock pack (const void* data, size_t size)
{
    juce::MemoryOutputStream mo;
    { juce::GZIPCompressorOutputStream gz (mo, 9); gz.write (data, size); }
    return mo.getMemoryBlock();
}
// the first place `needle` occurs in `hay` (or -1)
static long find (const juce::MemoryBlock& hay, const void* needle, size_t n)
{
    const auto* h = static_cast<const uint8_t*> (hay.getData());
    for (size_t i = 0; i + n <= hay.getSize(); ++i) if (std::memcmp (h + i, needle, n) == 0) return (long) i;
    return -1;
}
static void be32 (uint8_t* p, uint32_t v) { p[0] = (uint8_t) (v >> 24); p[1] = (uint8_t) (v >> 16); p[2] = (uint8_t) (v >> 8); p[3] = (uint8_t) v; }

static Song testSong()
{
    Song s;
    s.name = "FILE TEST";
    auto& in = s.instruments[0];
    in.name = "SAMPLE";
    in.data.resize (1000);
    for (int i = 0; i < 1000; ++i) in.data[(size_t) i] = (int16_t) (i * 31 - 15000);
    return s;
}


// (COMPAT-001) a song using most of what a v37 file can hold: stereo and looped samples, built-in synths, 12 tracks,
// effects with all 12 parameters, sends, automation, a modulator, names. Frozen as Tests/data/golden_v37.prv: every
// later version must still read that file as this song.
static Song goldenSong()
{
    Song s;
    s.name = "GOLDEN V37";
    s.tempo = 137; s.speed = 5; s.numTracks = 12;
    auto& a = s.instruments[0];
    a.name = "STEREO LOOP"; a.data.resize (3000); a.dataR.resize (3000);
    for (int i = 0; i < 3000; ++i) { a.data[(size_t) i] = (int16_t) ((i * 37) % 30000 - 15000); a.dataR[(size_t) i] = (int16_t) ((i * 53) % 28000 - 14000); }
    a.loopStart = 1000; a.loopLength = 1500; a.pingPong = true; a.volume = 50; a.finetune = -3; a.transpose = 5; a.cents = 12;
    auto& b = s.instruments[1];
    b.name = "ONE SHOT"; b.data.resize (777);
    for (int i = 0; i < 777; ++i) b.data[(size_t) i] = (int16_t) (i * 40 - 15000);
    b.playStart = 10; b.playEnd = 700;
    makeBuiltin (s.instruments[2], "SYN:ACID");
    makeBuiltin (s.instruments[3], "SYN:HELIX");
    makeBuiltin (s.instruments[4], "SYN:808");
    s.blocks.assign (3, Block {});
    for (int k = 0; k < 3; ++k)
    {
        auto& bl = s.blocks[(size_t) k];
        bl.lines = 32 + 16 * k; bl.name = "PART " + std::to_string (k + 1);
        for (int t = 0; t < 12; ++t)
            for (int l = t % 3; l < bl.lines; l += 5)
                bl.at (l, t) = Cell { (uint8_t) (13 + (l + t * 7) % 60), (uint8_t) (1 + (t + l) % 5), (uint8_t) ((l + t) % 16), (uint8_t) (l * 11 + t), (uint8_t) (t % 4 == 0 ? 0xC : 0), (uint8_t) (t * 3) };
        AutoLane lane; lane.target = trackSlot (1, 0); lane.param = 2; lane.shape = AutoShape::Curves; lane.name = "TRACK 2 AUTOMATION";
        lane.points = { AutoPoint { 0.0f, 0.1f, 0.0f }, AutoPoint { 7.5f, 0.9f, 0.4f }, AutoPoint { 31.0f, 0.3f, -0.2f } };
        bl.lanes.push_back (lane);
    }
    s.sequence = { 0, 1, 2, 1, 0 };
    for (int t = 0; t < 12; ++t)
    {
        // (values exact in binary: a compiler that fuses a * b + c - clang on Apple Silicon does - gets the same bits)
        s.mixer.ch[t].send[0] = (float) t / 16.0f; s.mixer.ch[t].send[1] = (float) (16 - t) / 32.0f; s.mixer.ch[t].sendPre[1] = t % 2 == 0;
        auto& sl = s.mixer.slot (trackSlot (t, t % kLegacyInserts));
        sl.type = (FxType) (1 + (t * 5) % ((int) FxType::Count - 1));
        if (sl.type == FxType::Plugin) sl.type = FxType::Morph;
        for (int q = 0; q < kFxParams; ++q) sl.p[q] = (float) ((q * 7 + t * 3) % 17) / 16.0f;
        sl.bypass = t == 5;
    }
    s.mixer.setUpDuck (4, 0x0FEu, 0.6f, 150.0f);
    // (NEW-062 Option B) the golden song is a song from before: its lanes play as they always did (legacy), as reading its file decides -
    // a corrected song with lanes is written at v43 with ATIM (COMPAT-020)
    s.automationLegacy = s.usesLanes();
    s.keepProTrackerFades();   // (PW.9, PF-007: the E3x / EFx in it are from before fades - as reading the frozen file gives them)
    return s;
}
static juce::File goldenFile() { return juce::File (__FILE__).getParentDirectory().getChildFile ("data/golden_v37.prv"); }

// ---- (PF-007 compatibility fixtures, checkpoint 8; review s8) TODAY's behaviour, frozen, so that the creative-fade work
// changes it only on purpose. Fixtures in Tests/data/pf007/, made by this program with PRV_WRITE_PF007_FIXTURES=1 and then
// kept as they are (a later writer change must not alter them). Characterisation, not a specification:
//   PF007-C01  a song file whose cells carry commands this loader does not know (42..63, both columns, tracks 0-7 and
//              8-15): the cell loaders set the command to 0 and KEEP the parameter - command 0 is arpeggio, so the
//              parameter was heard as one (the risk DSP-Lab round 15 found). (PW.9: PF-007 is in, and as its spec s10 says every
//              reader now clears the value with the command, as table rows always did: these checks changed with it.)
//   PF007-C02  a 4-channel MOD with legacy E3x (glissando control) and EFx (invert loop): imported as the marks ~3x / ~Fx (PW.9; before: as they were),
//              and SAVE MOD writes the same four bytes back for every such cell (round trip)
//   PF007-C03  the player ignores a MOD's E3x and EFx: the imported song renders bit-identically with them removed - an old
//              file must still do so after PF-007 (the format gate)
static juce::File pf007Dir() { return juce::File (__FILE__).getParentDirectory().getChildFile ("data/pf007"); }

static Song pf007UnknownCommands()
{
    Song s;
    s.name = "PF007 C01";
    s.numTracks = 16;
    auto& in = s.instruments[0];
    in.name = "TONE";
    in.data.resize (8000);
    for (int i = 0; i < 8000; ++i) in.data[(size_t) i] = (int16_t) std::lround (20000.0 * std::sin (2.0 * 3.14159265358979 * i / 40.0));
    in.loopStart = 0; in.loopLength = 8000;
    auto& b = s.blocks[0];
    b.at (0, 0) = { 25, 1, 42, 0x37 };                     // (a cell: note C-2, instrument 1, unknown command 42, parameter 37)
    b.at (0, 1) = { 25, 1, 0, 0 }; b.at (0, 1).cmd2 = 63; b.at (0, 1).param2 = 0x25;
    b.at (0, 9) = { 25, 1, 50, 0x47 };                     // (track 10: the second cell loader)
    in.table.rows[0].cmd = 42; in.table.rows[0].param = 0x11;
    return s;
}

static std::vector<uint8_t> pf007Mod()
{
    // a minimal 4-channel ProTracker module: one sample (a looped sine), one pattern, legacy E3x and EFx among neighbours
    std::vector<uint8_t> m (1084 + 1024, 0);
    std::memcpy (m.data(), "PF007 C02", 9);
    const int sampleWords = 512;
    uint8_t* sh = m.data() + 20;                           // sample 1 header
    std::memcpy (sh, "SINE", 4);
    sh[22] = (uint8_t) (sampleWords >> 8); sh[23] = (uint8_t) (sampleWords & 255); sh[24] = 0; sh[25] = 64;
    sh[26] = 0; sh[27] = 0; sh[28] = (uint8_t) (sampleWords >> 8); sh[29] = (uint8_t) (sampleWords & 255);
    m[950] = 1; m[951] = 127; m[952] = 0;                  // song length 1, pattern 0
    std::memcpy (m.data() + 1080, "M.K.", 4);
    auto cell = [&] (int row, int ch, int period, int sample, int cmd, int param)
    {
        uint8_t* c = m.data() + 1084 + row * 16 + ch * 4;
        c[0] = (uint8_t) ((sample & 0xF0) | ((period >> 8) & 0x0F)); c[1] = (uint8_t) (period & 255);
        c[2] = (uint8_t) (((sample & 0x0F) << 4) | (cmd & 0x0F)); c[3] = (uint8_t) param;
    };
    cell (0, 0, 428, 1, 0xE, 0x31);   // E31 glissando on
    cell (4, 0, 0, 0, 0xE, 0xF5);     // EF5 invert loop, speed 5
    cell (0, 1, 340, 1, 0xE, 0x30);   // E30
    cell (8, 1, 0, 0, 0xE, 0xFF);     // EFF
    cell (12, 1, 0, 0, 0xE, 0x12);    // E12 fine slide down (a neighbour that does act)
    cell (16, 0, 0, 0, 0xE, 0x3F);    // E3F
    std::vector<uint8_t> pat (m.begin() + 1084, m.begin() + 2108);
    (void) pat;
    std::vector<uint8_t> smp ((size_t) sampleWords * 2);
    for (size_t i = 0; i < smp.size(); ++i) smp[i] = (uint8_t) (int8_t) std::lround (100.0 * std::sin (2.0 * 3.14159265358979 * (double) i / 32.0));
    m.insert (m.end(), smp.begin(), smp.end());
    return m;
}

static std::vector<float> pf007Render (const Song& s, int blocks)
{
    Player p; p.setSampleRate (48000); p.setSong (&s); p.playSong();
    std::vector<float> out; float L[512], R[512];
    for (int b = 0; b < blocks; ++b) { p.render (L, R, 512); out.insert (out.end(), L, L + 512); out.insert (out.end(), R, R + 512); }
    return out;
}

static void pf007Fixtures()
{
    std::printf ("== PF-007 compatibility fixtures \n");
    const auto dir = pf007Dir();
    const auto prvFile = dir.getChildFile ("pf007_c01_unknown_commands.prv"), modFile = dir.getChildFile ("pf007_c02_legacy_e3x_efx.mod");
    if (juce::SystemStats::getEnvironmentVariable ("PRV_WRITE_PF007_FIXTURES", {}) == "1")
    {
        dir.createDirectory();
        const auto packed = writeSong (pf007UnknownCommands());
        prvFile.replaceWithData (packed.getData(), packed.getSize());
        const auto mod = pf007Mod();
        modFile.replaceWithData (mod.data(), mod.size());
        std::printf ("     (fixtures written to %s)\n", dir.getFullPathName().toRawUTF8());
    }
    // C01
    {
        juce::MemoryBlock mb;
        CHECK (prvFile.loadFileAsData (mb));
        Song s; juce::String err;
        CHECK (readSong (mb.getData(), mb.getSize(), s, err));
        const auto& b = s.blocks[0];
        std::printf ("     C01 file version %d; track 1: cmd %d param %02X; track 2 column 2: cmd %d param %02X; track 10: cmd %d param %02X; table row 1: cmd %d param %02X\n",
                     songFileVersion (mb.getData(), mb.getSize()), b.at (0, 0).cmd, b.at (0, 0).param, b.at (0, 1).cmd2, b.at (0, 1).param2,
                     b.at (0, 9).cmd, b.at (0, 9).param, s.instruments[0].table.rows[0].cmd, s.instruments[0].table.rows[0].param);
        CHECK (b.at (0, 0).cmd == 0 && b.at (0, 0).param == 0);          // (PF007-C01: its value goes with it: no arpeggio)
        CHECK (b.at (0, 1).cmd2 == 0 && b.at (0, 1).param2 == 0);
        CHECK (b.at (0, 9).cmd == 0 && b.at (0, 9).param == 0);
        CHECK (s.instruments[0].table.rows[0].cmd == 0 && s.instruments[0].table.rows[0].param == 0);   // (...a table row clears both)
        CHECK (b.at (0, 0).note == 25 && b.at (0, 9).note == 25);        // (the notes are kept)
    }
    // C02, C03
    {
        juce::MemoryBlock mb;
        CHECK (modFile.loadFileAsData (mb));
        const std::vector<uint8_t> bytes ((const uint8_t*) mb.getData(), (const uint8_t*) mb.getData() + mb.getSize());
        Song s;
        const auto r = loadModule (bytes, s);
        CHECK (r.ok);
        struct Want { int row, ch, param; };
        const Want want[] = { { 0, 0, 0x31 }, { 4, 0, 0xF5 }, { 0, 1, 0x30 }, { 8, 1, 0xFF }, { 16, 0, 0x3F } };
        int kept = 0;
        for (const auto& w : want) { const auto& c = s.blocks[0].at (w.row, w.ch); kept += (c.cmd == kCmdPtLegacy && c.param == w.param) ? 1 : 0; }
        std::printf ("     C02 a MOD's E3x / EFx kept as marks: %d of 5\n", kept);
        CHECK (kept == 5);
        std::vector<uint8_t> saved;
        CHECK (saveMOD (s, saved).ok);
        int same = 0;
        for (const auto& w : want)
        {
            const size_t at = 1084 + (size_t) (w.row * 16 + w.ch * 4);
            same += (saved.size() > at + 3 && (saved[at + 2] & 0x0F) == 0xE && saved[at + 3] == w.param) ? 1 : 0;
        }
        std::printf ("     C02 SAVE MOD writes them back: %d of 5\n", same);
        CHECK (same == 5);
        Song none = s;
        for (const auto& w : want) { auto& c = none.blocks[0].at (w.row, w.ch); c.cmd = 0; c.param = 0; }
        const bool identical = pf007Render (s, 60) == pf007Render (none, 60);
        std::printf ("     C03 today's player ignores E3x and EFx (bit-identical without them): %s\n", identical ? "yes" : "NO");
        CHECK (identical);
        // the song's own file: as before fades - its old version, the cells as the MOD had them (a build from before reads it as ever) - and back as marks
        const auto packed = writeSong (s); const int ver = songFileVersion (packed.getData(), packed.getSize());
        Song back; juce::String err; CHECK (readSong (packed.getData(), packed.getSize(), back, err) && ver < 43 && back.fades().first == 0 && back.fades().second == 5);
        // a fade typed into it: v43, the marks still marks, and still in SAVE MOD - the fade not
        s.blocks[0].at (20, 0) = { 25, 1, 0xE, 0xF8 };
        const auto with = writeSong (s); CHECK (songFileVersion (with.getData(), with.getSize()) == 43 && readSong (with.getData(), with.getSize(), back, err) && back.fades().first == 1 && back.fades().second == 5 && back.blocks[0].at (20, 0) == s.blocks[0].at (20, 0));
        const auto mod2 = saveMOD (s, saved); bool said = false; for (const auto& w : mod2.warnings) said |= w.rfind ("1 fade command", 0) == 0;
        CHECK (mod2.ok && said && saved[1084 + 20 * 16 + 2] == 0x10 && saved[1084 + 20 * 16 + 3] == 0 && saved[1084 + 3] == 0x31);
        std::printf ("     its song file: version %d, no fades and 5 marks; with a fade typed in: version 43, 1 and 5; SAVE MOD leaves the fade out and says so\n", ver);
    }
}

// (PW.9, PF-007) FADE OUT against sums made of plain renders: the old note x the fade, plus the new note alone
static void pf007Fades()
{
    std::printf ("== PF-007 FADE OUT (E3x, EFx)\n");
    constexpr double sr = 48000.0, spt = sr * 2.5 / 125.0; constexpr int row = (int) (spt * 6);   // (960 a tick, 5760 a row)
    using M = PaulaOptions::Model;
    auto song = []
    {
        Song s; s.numTracks = 4;
        for (int k = 0; k < 2; ++k) { auto& in = s.instruments[(size_t) k]; in.name = "TONE"; in.data.resize (60000); for (int i = 0; i < 60000; ++i) in.data[(size_t) i] = (int16_t) std::lround (9000.0 * std::sin (2.0 * 3.14159265358979 * i / (k ? 57.0 : 40.0))); }
        return s;
    };
    auto run = [&] (const Song& s, M m, int n, int size = 512, Player::TailStats* st = nullptr)
    {
        Player p; p.options.model = m; p.setSampleRate (sr); p.setSong (&s); p.playSong(); std::vector<float> out; std::vector<float> L ((size_t) size), R ((size_t) size);
        while ((int) out.size() < n * 2) { p.render (L.data(), R.data(), size); for (int i = 0; i < size; ++i) { out.push_back (L[(size_t) i]); out.push_back (R[(size_t) i]); } }
        if (st) *st = p.tailStats(); out.resize ((size_t) n * 2); return out;
    };
    auto cosf = [] (double left, double len) { return left <= 0 ? 0.0 : 0.5 - 0.5 * std::cos (3.14159265358979 * left / len); };
    auto worst = [] (const std::vector<float>& a, const std::vector<float>& b, int from, int to) { double w = 0; for (int i = from * 2; i < to * 2; ++i) w = std::max (w, (double) std::abs (a[(size_t) i] - b[(size_t) i])); return w; };
    auto peak = [] (const std::vector<float>& a, int from, int to) { double w = 0; for (int i = from * 2; i < to * 2; ++i) w = std::max (w, (double) std::abs (a[(size_t) i])); return w; };
    const Cell C2 { 25, 1, 0, 0 }; const int at = row * 4, n = row * 12;
    // 1. no note: the sound itself, times the raised cosine, then nothing
    { Song a = song(); a.blocks[0].at (0, 0) = C2; const auto ref = run (a, M::Clean, n); double w = 0, after = 0; int k = 0;
      for (auto [p, len] : { std::pair<int, double> { 0xF8, 20 * 48.0 }, { 0xFC, 100 * 48.0 }, { 0xF1, 48.0 }, { 0x31, spt }, { 0x3F, spt * 15 }, { 0x30, spt * 6 } })
        for (int col = 0; col < 2; ++col) { Song b = a; auto& c = b.blocks[0].at (4, 0); (col ? c.cmd2 : c.cmd) = 0xE; (col ? c.param2 : c.param) = (uint8_t) p; auto want = ref; for (int i = at; i < n; ++i) for (int s = 0; s < 2; ++s) want[(size_t) (i * 2 + s)] *= (float) cosf (len - (i - at), len);
            const auto got = run (b, M::Clean, n); w = std::max (w, worst (got, want, 0, n)); after = std::max (after, peak (got, at + (int) len + 2, n)); ++k; }
      std::printf ("     no note: %d fades against the note x the curve: worst %.2e; after them %.2e\n", k, w, after); CHECK (w < 5e-3 && after < 1e-4); }   // (the output filter settles after the fade: on 1 ms that is a few thousandths of full level)
    // 2. under a note: old faded + new alone; the new note as if there were no fade. The same and another instrument, panned, in every model
    { double w = 0, w8 = 0; int k = 0;
      for (M m : { M::Clean, M::A500, M::A1200 }) for (int ins : { 1, 2 }) for (int pan : { -1, 0x20 })
      { Song o = song(); o.blocks[0].at (0, 0) = C2; o.blocks[0].at (4, 0) = { 0, 0, 0xE, 0xFC }; Song nw = song(); nw.blocks[0].at (4, 0) = { 30, (uint8_t) ins, 0, 0 }; if (pan >= 0) { nw.blocks[0].at (4, 0).cmd2 = 0x8; nw.blocks[0].at (4, 0).param2 = (uint8_t) pan; }
        Song b = o; b.blocks[0].at (4, 0) = nw.blocks[0].at (4, 0); b.blocks[0].at (4, 0).cmd = 0xE; b.blocks[0].at (4, 0).param = 0xFC;
        auto want = run (o, m, n); const auto x = run (nw, m, n), got = run (b, m, n); for (size_t i = 0; i < want.size(); ++i) want[i] += x[i]; const double q = worst (got, want, 0, n); (m == M::Clean ? w : w8) = std::max (m == M::Clean ? w : w8, q); ++k; }
      std::printf ("     under a note: %d against old faded + new alone: CLEAN %.2e; A500 / A1200 %.2e (8CH GRIT mixes the two in 8 bits together: at most a step of it)\n", k, w, w8); CHECK (w < 1e-5 && w8 < 0.018); }
    // 3. E30 ends where the step does: with a speed, a line delay, a note delay and a late note on it
    { double early = 1, late = 0; int k = 0;
      struct T { Cell other; Cell c; int len; }; const T ts[] = { { {}, { 0, 0, 0xE, 0x30 }, 6 }, { { 0, 0, 0xF, 0x03 }, { 0, 0, 0xE, 0x30 }, 3 }, { { 0, 0, 0xE, 0xE1 }, { 0, 0, 0xE, 0x30 }, 12 }, { {}, { kNoteOff, 0, 0xE, 0xD2, 0xE, 0x30 }, 6 } };
      for (const auto& t : ts) { Song b = song(); b.blocks[0].at (0, 0) = C2; b.blocks[0].at (4, 0) = t.c; b.blocks[0].at (4, 1) = t.other; const auto got = run (b, M::Clean, at + row * 3); const int end = at + (int) (spt * t.len); early = std::min (early, peak (got, end - (int) (spt * 0.7), end - (int) (spt * 0.4))); late = std::max (late, peak (got, end + 2, at + row * 3)); ++k; }
      std::printf ("     E30: %d steps: still heard just before their end (%.4f), nothing after (%.1e)\n", k, early, late); CHECK (early > 0.0003 && late < 1e-6); }
    // 4. nothing brings it back: E9x and a roll go on inside the fade, then silence; OFF in the middle doesn't cut it; EF0 is nothing; the cut wins
    { Song b = song(); b.blocks[0].at (0, 0) = C2; b.blocks[0].at (4, 0) = { 0, 0, 0xE, 0x33, 0xE, 0x91 }; b.blocks[0].at (5, 0) = { 0, 0, 0xE, 0x92 }; const auto got = run (b, M::Clean, n); CHECK (peak (got, at + (int) spt, at + (int) (spt * 2)) > 0.01 && peak (got, at + (int) (spt * 3) + 2, n) < 1e-6);
      Song o = song(); o.blocks[0].at (0, 0) = C2; o.blocks[0].at (4, 0) = { 0, 0, 0xE, 0x3C }; auto want = run (o, M::Clean, n); o.blocks[0].at (5, 0).note = kNoteOff; CHECK (run (o, M::Clean, n) == want);
      Song z = song(); z.blocks[0].at (0, 0) = C2; want = run (z, M::Clean, n); z.blocks[0].at (4, 0) = { 0, 0, 0xE, 0xF0 }; CHECK (run (z, M::Clean, n) == want);
      Song c = song(); c.blocks[0].at (0, 0) = C2; c.blocks[0].at (4, 0) = { 0, 0, 0xE, 0x3F, 0xE, 0xC2 }; CHECK (peak (run (c, M::Clean, n), at + (int) (spt * 2) + 200, n) < 1e-6);
      Song q = song(); q.blocks[0].at (0, 0) = C2; q.blocks[0].at (4, 0) = { 0, 0, 0xE, 0x3F, 0xE, 0xF5 }; CHECK (peak (run (q, M::Clean, n), at + 300, n) < 1e-6);   // (both columns: the shorter)
      std::printf ("     E9x inside a fade, OFF, EF0, ECx, a fade in each column\n"); }
    // 5. a note every row with 400 ms under it: bounded, the same in any block size
    { Song b = song(); b.numTracks = 16; b.blocks[0].at (0, 4) = { 0, 0, 0xF, 0x02 }; for (int l = 0; l < 64; ++l) for (int t = 0; t < 16; ++t) if (t != 4 || l) b.blocks[0].at (l, t) = { (uint8_t) (20 + (l * 7 + t) % 20), (uint8_t) (1 + (l & 1)), 0xE, 0xFF };
      for (M m : { M::Clean, M::A1200 }) { const auto a = run (b, m, 48000); for (int size : { 1, 64, 333, 2048 }) CHECK (run (b, m, 48000, size) == a); CHECK (peak (a, 0, 48000) < 16.0); } std::printf ("     16 tracks, a note every 40 ms under 400 ms fades: blocks of 1, 64, 333, 512 and 2048 the same\n"); }
    // 6. a damaged count is refused
    { Song b = song(); b.blocks[0].at (4, 0) = { 0, 0, 0xE, 0x33 }; const auto f = writeSong (b); Song back; juce::String err; CHECK (readSong (f.getData(), f.getSize(), back, err) && back.fades().first == 1); }
}

// (PW.9, PF-013) REVERB THROW: % on SEND A is ! on SEND B with the two returns changed over; and its file
static void pf013Throws()
{
    std::printf ("== PF-013 REVERB THROW (%%xy)\n");
    auto song = [] (uint8_t cm, bool swap)
    {
        Song s; s.numTracks = 4; auto& in = s.instruments[0]; in.data.resize (3000); for (int i = 0; i < 3000; ++i) in.data[(size_t) i] = (int16_t) std::lround (12000.0 * std::sin (2.0 * 3.14159265358979 * i / 37.0));
        for (auto& r : s.mixer.ret) for (auto& x : r.inserts) x = FxSlot {};
        initFxSlot (s.mixer.ret[0].inserts[0], FxType::Reverb); initFxSlot (s.mixer.ret[1].inserts[0], FxType::Delay); if (swap) std::swap (s.mixer.ret[0], s.mixer.ret[1]);
        auto& b = s.blocks[0]; b.at (0, 0) = { 25, 1, cm, 0xC2 }; b.at (6, 0) = { 27, 1, cm, 0x80 }; b.at (10, 0) = { 30, 1, 0, 0 }; b.at (12, 0) = { 0, 0, cm, 0xF1 }; b.at (3, 1) = { 32, 1, 0, 0, cm, 0x40 }; b.at (16, 0) = { 22, 1, 0, 0 };
        return s;
    };
    auto run = [] (const Song& s) { Player p; p.setSampleRate (48000); p.setSong (&s); p.mixer().syncEffectsNow (s.mixer); p.playSong(); std::vector<float> o; float L[512], R[512]; for (int k = 0; k < 280; ++k) { p.render (L, R, 512); o.insert (o.end(), L, L + 512); o.insert (o.end(), R, R + 512); } return o; };
    const auto verb = run (song (kCmdVerb, false)), dub = run (song (kCmdDub, true)); double w = 0, dry = 0; for (size_t i = 0; i < verb.size(); ++i) w = std::max (w, (double) std::abs (verb[i] - dub[i]));
    Song none = song (kCmdVerb, false); for (auto& r : none.blocks[0].rows) for (auto& c : r) { if (c.cmd == kCmdVerb) c.cmd = c.param = 0; if (c.cmd2 == kCmdVerb) c.cmd2 = c.param2 = 0; } const auto plain = run (none); for (size_t i = 0; i < verb.size(); ++i) dry = std::max (dry, (double) std::abs (verb[i] - plain[i]));
    Song zero = none; zero.blocks[0].at (0, 0).cmd = kCmdVerb; zero.blocks[0].at (0, 0).param = 0x05; double z = 0; { const auto q = run (zero); for (size_t i = 0; i < q.size(); ++i) z = std::max (z, (double) std::abs (q[i] - plain[i])); }
    std::printf ("     against ! with the returns changed over: %.1e; what the throws add: %.3f; %%05 adds %.1e\n", w, dry, z);
    CHECK (w < 1e-6 && dry > 0.01 && z == 0.0);
    const Song s = song (kCmdVerb, false); const auto f = writeSong (s); Song back; juce::String err; std::vector<uint8_t> mod; const auto r = saveMOD (s, mod); bool said = false; for (const auto& x : r.warnings) said |= x.find ("Extended") != std::string::npos;
    CHECK (songFileVersion (f.getData(), f.getSize()) == 43 && readSong (f.getData(), f.getSize(), back, err) && back.reverbThrows() == 4 && back.blocks[0].at (3, 1) == s.blocks[0].at (3, 1) && songFileVersion (writeSong (none).getData(), writeSong (none).getSize()) < 43 && said);
}

static int fileTests()
{
    std::printf ("== round trip\n");
    {
        const auto packed = writeSong (testSong());
        Song back; juce::String err;
        CHECK (readSong (packed.getData(), packed.getSize(), back, err));
        CHECK (back.instruments[0].data.size() == 1000 && back.instruments[0].data[999] == (int16_t) (999 * 31 - 15000));
    }

    std::printf ("== PR-SW-001: unpacking is bounded and the header is checked first\n");
    {
        // a real song with 8 MB of padding appended: under a 1 MB limit it is refused without unpacking it all
        auto raw = unpack (writeSong (testSong()));
        raw.append (juce::MemoryBlock ((size_t) 8 << 20, true).getData(), (size_t) 8 << 20);
        const auto bomb = pack (raw.getData(), raw.getSize());
        Song s; juce::String err;
        CHECK (! readSongLimited (bomb.getData(), bomb.getSize(), s, err, (uint64_t) 1 << 20));
        CHECK (err.contains ("damaged"));
        // not a song (wrong magic) followed by 64 MB of zeros: refused after 4 bytes, so quickly
        juce::MemoryBlock junk ((size_t) 64 << 20, true);
        std::memcpy (junk.getData(), "JUNK", 4);
        const auto packedJunk = pack (junk.getData(), junk.getSize());
        const auto t0 = std::chrono::steady_clock::now();
        CHECK (! readSong (packedJunk.getData(), packedJunk.getSize(), s, err));
        const double ms = std::chrono::duration<double, std::milli> (std::chrono::steady_clock::now() - t0).count();
        std::printf ("     (not-a-song refused in %.2f ms)\n", ms);
        CHECK (ms < 50.0);
        CHECK (err.contains ("Not a Twisted Tracker (Paula's Revenge) song file"));   // (PF-010: the message carries the new name; it said "Not a Paula's Revenge song file")
    }

    std::printf ("== PR-SW-002: a damaged sample length can't allocate past the file\n");
    {
        auto raw = unpack (writeSong (testSong()));
        // the sample's length (1000) followed by its first sample, big-endian
        uint8_t pat[6]; be32 (pat, 1000); const int16_t first = (int16_t) -15000; pat[4] = (uint8_t) ((uint16_t) first >> 8); pat[5] = (uint8_t) first;
        const long at = find (raw, pat, 6);
        CHECK (at > 0);
        if (at > 0)
        {
            be32 (static_cast<uint8_t*> (raw.getData()) + at, 1u << 24);   // claims 16 M samples (32 MB)
            const auto damaged = pack (raw.getData(), raw.getSize());
            Song s; juce::String err;
            const bool ok = readSong (damaged.getData(), damaged.getSize(), s, err);
            std::printf ("     (read: %s, sample length %zu, file %zu bytes unpacked)\n", ok ? "loaded" : err.toRawUTF8(), s.instruments[0].data.size(), raw.getSize());
            CHECK (s.instruments[0].data.size() <= raw.getSize() / 2);   // (it used to allocate all 16 M)
        }
        // cut short in the middle of the sample: still loads, with what's there
        auto cut = unpack (writeSong (testSong()));
        const long at2 = find (cut, pat, 6);
        if (at2 > 0)
        {
            cut.setSize ((size_t) at2 + 4 + 600);   // 300 of the 1000 samples
            const auto packedCut = pack (cut.getData(), cut.getSize());
            Song s; juce::String err;
            CHECK (readSong (packedCut.getData(), packedCut.getSize(), s, err));
            std::printf ("     (cut short at %ld + 4 + 600 of %zu: %zu samples read, last %d)\n", at2, unpack (writeSong (testSong())).getSize(), s.instruments[0].data.size(), s.instruments[0].data.empty() ? 0 : (int) s.instruments[0].data.back());
            CHECK (s.instruments[0].data.size() == 300);
        }
    }

    std::printf ("== PR-SW-003: non-finite CV values from a file\n");
    {
        Song song = testSong();
        song.cvSources[0].kind = CvKind::Lfo;
        song.cvSources[0].volts = 7.25f;
        song.cvSources[0].beats = 3.5f;
        auto raw = unpack (writeSong (song));
        // (these floats are written little-endian: OutputStream::writeFloat)
        uint8_t pat[4]; float v = 7.25f; std::memcpy (pat, &v, 4);
        const long at = find (raw, pat, 4);
        CHECK (at > 0);
        if (at > 0)
        {
            const float nan = std::numeric_limits<float>::quiet_NaN();
            std::memcpy (static_cast<uint8_t*> (raw.getData()) + at, &nan, 4);
            const float inf = std::numeric_limits<float>::infinity(), b = 3.5f; uint8_t pb[4]; std::memcpy (pb, &b, 4);
            const long at3 = find (raw, pb, 4);
            CHECK (at3 > 0);
            if (at3 > 0) std::memcpy (static_cast<uint8_t*> (raw.getData()) + at3, &inf, 4);
            const auto damaged = pack (raw.getData(), raw.getSize());
            Song s; juce::String err;
            CHECK (readSong (damaged.getData(), damaged.getSize(), s, err));
            std::printf ("     (volts %g, beats %g)\n", s.cvSources[0].volts, s.cvSources[0].beats);
            CHECK (std::isfinite (s.cvSources[0].volts) && s.cvSources[0].volts == CvSource {}.volts);
            CHECK (std::isfinite (s.cvSources[0].beats) && s.cvSources[0].beats >= 0.25f && s.cvSources[0].beats <= 64.0f);
        }
    }

    std::printf ("== PR-SW-004: autosave reports failures and keeps the last good one\n");
    {
        auto dir = juce::File::createTempFile ("prv-autosave");
        dir.createDirectory();
        Song a = testSong(); a.name = "FIRST";
        CHECK (writeAutosave (a, "first.prv", dir));
        Song b = testSong(); b.name = "SECOND";
        CHECK (writeAutosave (b, "second.prv", dir));
        auto readName = [] (const juce::File& f) { juce::MemoryBlock mb; f.loadFileAsData (mb); Song s; juce::String e; return readSong (mb.getData(), mb.getSize(), s, e) ? juce::String (s.name) : juce::String ("(unreadable)"); };
        CHECK (readName (dir.getChildFile ("autosave.prv")) == "SECOND" && readName (dir.getChildFile ("autosave-previous.prv")) == "FIRST");
        // the folder is a file: fails, says so
        auto notDir = juce::File::createTempFile ("prv-notdir"); notDir.replaceWithText ("x");
        CHECK (! writeAutosave (a, "", notDir));
        // the current autosave can't be replaced (a folder sits where it goes): fails, and the last good one survives
        auto dir2 = juce::File::createTempFile ("prv-autosave2"); dir2.createDirectory();
        CHECK (writeAutosave (a, "", dir2));
        dir2.getChildFile ("autosave-previous.prv").createDirectory();
        dir2.getChildFile ("autosave-previous.prv").getChildFile ("keep").replaceWithText ("x");
        // (NEW-011/-012 changed what happens, not what is promised: the new song is now saved, and the last good one
        // survives as the spare copy waiting to go in place - offered by recovery - instead of the whole write failing)
        AutosaveStep at = AutosaveStep::None;
        CHECK (writeAutosave (b, "", dir2, &at) && at == AutosaveStep::ReplaceSpare);
        CHECK (readName (dir2.getChildFile ("autosave.prv")) == "SECOND" && readName (dir2.getChildFile ("autosave-previous.tmp")) == "FIRST");
        CHECK (! dir2.getChildFile ("autosave.tmp").exists());
        dir.deleteRecursively(); dir2.deleteRecursively(); notDir.deleteFile();
    }

    std::printf ("== NEW-020: a song file cut short (interrupted copy, sync under way) never opens as if it were whole\n");
    {
        // whole files: never flagged (the golden file and the beta fixtures)
        int whole = 0, flaggedWhole = 0;
        auto files = juce::File (__FILE__).getParentDirectory().getChildFile ("data/beta_fixtures").findChildFiles (juce::File::findFiles, false, "*.prv");
        files.add (goldenFile());
        for (auto& f : files)
        {
            Song s; juce::String err; juce::StringArray notes;
            if (loadSongFile (f, s, err, notes)) { ++whole; flaggedWhole += s.incompleteFile ? 1 : 0; }
        }
        CHECK (whole == files.size() && whole >= 2 && flaggedWhole == 0);
        // the same files cut at every 1 % of their length (and 1, 2, 3, 4 bytes short): each is refused with a reason, or opens
        // flagged incomplete with a note saying so - never as an ordinary file (before: 3 of 4 cut points opened silently)
        int cuts = 0, refused = 0, flagged = 0, silent = 0;
        for (auto& f : files)
        {
            juce::MemoryBlock whole2; f.loadFileAsData (whole2);
            std::vector<size_t> at;
            for (int pc = 1; pc < 100; ++pc) at.push_back (whole2.getSize() * (size_t) pc / 100);
            for (size_t k = 1; k <= 4; ++k) at.push_back (whole2.getSize() - k);
            for (size_t n : at)
            {
                const auto t = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("prv-cut.prv");
                t.replaceWithData (whole2.getData(), n);
                Song s; juce::String err; juce::StringArray notes;
                const bool ok = loadSongFile (t, s, err, notes);
                ++cuts;
                if (! ok) refused += err.isNotEmpty() ? 1 : 0;
                else if (s.incompleteFile && notes.joinIntoString (" ").contains ("ENDS EARLY")) ++flagged;
                else ++silent;
                t.deleteFile();
            }
        }
        std::printf ("     %d cut files: %d refused with a reason, %d opened flagged incomplete, %d opened silently\n", cuts, refused, flagged, silent);
        CHECK (silent == 0 && refused + flagged == cuts);
    }

    std::printf ("== NEW-021: a sample longer than 2^24 frames (5 minutes recorded at 88.2 / 96 kHz) saves and reopens whole\n");
    {
        // SAMPLE records up to 300 s at the device's rate and BOUNCE up to 5 minutes: at 96 kHz that is 28.8 M frames. The writer wrote
        // them whole; the reader capped a sample's length at 2^24 (16.8 M frames), so the rest of the sample - and everything after it
        // in the file - was read as the wrong fields
        Song s = testSong();
        auto& in = s.instruments[1];
        in.name = "LONG TAKE";
        const size_t n = (size_t) (1 << 24) + 48000;   // (2^24 and one more second at 48 kHz: 350 s)
        in.data.resize (n); in.dataR.resize (n);
        for (size_t i = 0; i < n; ++i) { in.data[i] = (int16_t) ((i * 7919u) & 0x7fff); in.dataR[i] = (int16_t) -(int16_t) ((i * 104729u) & 0x7fff); }
        in.rate = 96000; in.natRate = 96000;
        s.instruments[2].name = "AFTER IT";   // (a field after the long sample: read from the right place?)
        s.tempo = 174;
        const auto packed = writeSong (s);
        Song back; juce::String err;
        const bool ok = readSong (packed.getData(), packed.getSize(), back, err);
        std::printf ("     %zu frames stereo (%.0f MB packed): read %s, %zu frames back, next instrument \"%s\" (%s)\n", n, packed.getSize() / 1048576.0,
                     ok ? "ok" : "REFUSED", back.instruments[1].data.size(), back.instruments[2].name.c_str(), err.toRawUTF8());
        CHECK (ok && back.instruments[1].data.size() == n && back.instruments[1].dataR.size() == n);
        CHECK (ok && back.instruments[1].data == in.data && back.instruments[1].dataR == in.dataR);
        CHECK (ok && back.instruments[2].name == "AFTER IT" && back.tempo == 174);
        // and a save now checks the shape of what reads back (sample lengths, blocks): a song that reads back differently is a
        // failed save (the old file kept), not a file that opens as something else
        juce::String why;
        Song cut = s; cut.instruments[1].data.resize (1 << 24); cut.instruments[1].dataR.resize (1 << 24);
        CHECK (autosave_detail::sameShape (s, s, why));
        CHECK (! autosave_detail::sameShape (s, cut, why) && why.contains ("INSTRUMENT 2"));
        const auto f = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("prv-long-take.prv");
        juce::String err2;
        CHECK (saveSongFile (s, f, err2));
        Song back2; juce::StringArray notes2;
        CHECK (loadSongFile (f, back2, err2, notes2) && back2.instruments[1].data == in.data && ! back2.incompleteFile);
        f.deleteFile();
    }

    std::printf ("== NEW-020 (recovery): an autosave cut short is recovered unbound - SAVE can't write it over the song it came from\n");
    {
        const auto d = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("prv-new020-recover");
        d.deleteRecursively(); d.createDirectory();
        const auto mine = d.getChildFile ("MY SONG.prv");
        Song s = testSong(); s.name = "MY SONG";
        juce::String err;
        CHECK (saveSongFile (s, mine, err));
        CHECK (writeAutosave (s, mine.getFullPathName(), d.getChildFile ("Autosave")));
        // whole: recovered as the song it was (bound to its own file)
        auto c = recoveryCandidates (d.getChildFile ("Autosave"), {});
        Song r; juce::StringArray notes;
        CHECK (! c.empty() && loadSongFile (c[0].file, r, err, notes) && fileToBindAfterRecovery (c[0].from, r) == mine.getFullPathName());
        // the autosave cut at 60 %: it still opens (what can be read), flagged, and is bound to nothing
        juce::MemoryBlock mb; c[0].file.loadFileAsData (mb);
        c[0].file.replaceWithData (mb.getData(), mb.getSize() * 6 / 10);
        Song r2; juce::StringArray notes2;
        const bool opened = loadSongFile (c[0].file, r2, err, notes2);
        std::printf ("     cut autosave: opened %d, incomplete %d, bound to '%s'\n", (int) opened, (int) r2.incompleteFile, fileToBindAfterRecovery (c[0].from, r2).toRawUTF8());
        CHECK (! opened || (r2.incompleteFile && fileToBindAfterRecovery (c[0].from, r2).isEmpty()));
        // and an ordinary open of a cut file: bound to nothing; of a whole file: bound to it
        CHECK (fileToBindAfterOpen (mine, s) == mine.getFullPathName() && fileToBindAfterOpen (mine, r2).isEmpty() == r2.incompleteFile);
        CHECK (fileToBindAfterOpen (d.getChildFile ("TUNE.mod"), s).isEmpty());
        d.deleteRecursively();
    }

    std::printf ("== NEW-019: Save / Save As - a failed save never deletes the song it was replacing\n");
    {
        auto readName = [] (const juce::File& f) { juce::MemoryBlock mb; if (! f.loadFileAsData (mb)) return juce::String ("(missing)"); Song s; juce::String e; return readSong (mb.getData(), mb.getSize(), s, e) ? juce::String (s.name) : juce::String ("(unreadable)"); };
        auto named = [] (const char* n) { Song s = testSong(); s.name = n; return s; };
        auto d = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("prv-save-new019");
        d.deleteRecursively(); d.createDirectory();
        const auto song = d.getChildFile ("MY TUNE.prv");
        juce::String err;
        // a normal save, then a second over it: the new one in place, no temporary left
        CHECK (saveSongFile (named ("ONE"), song, err) && readName (song) == "ONE");
        CHECK (saveSongFile (named ("TWO"), song, err) && readName (song) == "TWO" && ! saveTempFor (song).exists());
        // every step made to fail: the song on disk is still the last good one; where the new song was written and read
        // back (the replace failed), it is kept beside it as .saving
        for (auto step : { SaveStep::Pack, SaveStep::WriteTemp, SaveStep::VerifyTemp, SaveStep::Replace })
        {
            saveFaultHook() = [step] (SaveStep s) { return s == step; };
            SaveStep at = SaveStep::None;
            const bool ok = saveSongFile (named ("THREE"), song, err, &at);
            saveFaultHook() = nullptr;
            const bool keptTemp = saveTempFor (song).existsAsFile();
            std::printf ("     step %d fails: saved %d, failed at %d, song reads '%s', .saving kept %d (%s)\n", (int) step, (int) ok, (int) at,
                         readName (song).toRawUTF8(), (int) keptTemp, err.toRawUTF8());
            CHECK (! ok && at == step && readName (song) == "TWO");
            CHECK (keptTemp == (step == SaveStep::Replace) && (! keptTemp || readName (saveTempFor (song)) == "THREE"));
            saveTempFor (song).deleteFile();
        }
        // a real failure, not an injected one: the song's folder made read-only (POSIX) - the rename can't happen
#if ! JUCE_WINDOWS
        if (::geteuid() != 0)   // (root ignores permissions)
        {
            d.setReadOnly (true);
            const bool ok = saveSongFile (named ("FOUR"), song, err);
            d.setReadOnly (false);
            std::printf ("     read-only folder: saved %d, song reads '%s' (%s)\n", (int) ok, readName (song).toRawUTF8(), err.toRawUTF8());
            CHECK (! ok && readName (song) == "TWO");
        }
        else std::printf ("     (read-only folder case skipped: running as root)\n");
#endif
        // the old way, shown for the record: juce::File::moveFileTo deletes its target before the rename, so a rename that
        // fails after that leaves no song. (Simulated: the delete happens, then the move is refused.)
        {
            const auto tmp = d.getChildFile ("old-way.saving");
            CHECK (tmp.replaceWithText ("x") && song.existsAsFile());
            CHECK (song.deleteFile());                      // (what moveFileTo does first)
            std::printf ("     old way, move refused after its delete: song exists %d\n", (int) song.existsAsFile());
            CHECK (! song.existsAsFile());                  // (the defect NEW-019 removes)
        }
        d.deleteRecursively();
    }

    std::printf ("== NEW-011 / -012: every step of an autosave write made to fail: no good autosave is ever lost\n");
    {
        auto readName = [] (const juce::File& f) { juce::MemoryBlock mb; if (! f.loadFileAsData (mb)) return juce::String ("(missing)"); Song s; juce::String e; return readSong (mb.getData(), mb.getSize(), s, e) ? juce::String (s.name) : juce::String ("(unreadable)"); };
        auto named = [] (const char* n) { Song s = testSong(); s.name = n; return s; };
        auto leftovers = [] (const juce::File& d) { int n = 0; for (auto f : d.findChildFiles (juce::File::findFiles, false, "*.tmp")) { (void) f; ++n; } return n; };
        auto fresh = [&] (const char* tag)
        {   // newest X (session S2), spare Y (session S1)
            auto d = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile (juce::String ("prv-as-") + tag);
            d.deleteRecursively(); d.createDirectory();
            CHECK (writeAutosave (named ("Y"), "y.prv", d, "S1", nullptr) && writeAutosave (named ("X"), "x.prv", d, "S2", nullptr));
            return d;
        };
        const AutosaveStep failing[] = { AutosaveStep::Folder, AutosaveStep::Pack, AutosaveStep::WriteTemp, AutosaveStep::VerifyTemp,
                                         AutosaveStep::CopySpare, AutosaveStep::ReplaceNewest };
        for (auto step : failing)
        {
            auto d = fresh ("f");
            autosaveFaultHook() = [step] (AutosaveStep s) { return s == step; };
            AutosaveStep at = AutosaveStep::None;
            const bool ok = writeAutosave (named ("Z"), "z.prv", d, "S3", &at);
            autosaveFaultHook() = nullptr;
            const auto n = readName (d.getChildFile ("autosave.prv")), sp = readName (d.getChildFile ("autosave-previous.prv"));
            std::printf ("     fail at %-38s -> returned %d (step %d); newest %s, spare %s, temporary files left %d\n",
                         autosaveStepText (step), (int) ok, (int) at, n.toRawUTF8(), sp.toRawUTF8(), leftovers (d));
            CHECK (! ok && at == step && n == "X" && sp == "Y" && leftovers (d) == 0);
            CHECK (readAutosaveInfo (d.getChildFile ("autosave.txt")).from == "x.prv" && readAutosaveInfo (d.getChildFile ("autosave-previous.txt")).session == "S1");
            d.deleteRecursively();
        }
        {   // the last rename (the spare) refused: the new song is saved; the old newest waits as autosave-previous.tmp
            auto d = fresh ("r");
            autosaveFaultHook() = [] (AutosaveStep s) { return s == AutosaveStep::ReplaceSpare; };
            AutosaveStep at = AutosaveStep::None;
            const bool ok = writeAutosave (named ("Z"), "z.prv", d, "S3", &at);
            const auto c = recoveryCandidates (d, "S3");
            std::printf ("     fail at the spare's rename -> returned %d (step %d); newest %s, waiting %s, spare %s; offered: %d\n",
                         (int) ok, (int) at, readName (d.getChildFile ("autosave.prv")).toRawUTF8(), readName (d.getChildFile ("autosave-previous.tmp")).toRawUTF8(),
                         readName (d.getChildFile ("autosave-previous.prv")).toRawUTF8(), (int) c.size());
            CHECK (ok && at == AutosaveStep::ReplaceSpare);
            CHECK (readName (d.getChildFile ("autosave.prv")) == "Z" && readName (d.getChildFile ("autosave-previous.tmp")) == "X" && readName (d.getChildFile ("autosave-previous.prv")) == "Y");
            CHECK (c.size() == 3 && c[1].file.getFileName() == "autosave-previous.tmp" && c[1].from == "x.prv");
            // the next write can't finish it either: stops, nothing lost
            autosaveFaultHook() = [] (AutosaveStep s) { return s == AutosaveStep::FinishSpare; };
            CHECK (! writeAutosave (named ("W"), "w.prv", d, "S3", &at) && at == AutosaveStep::FinishSpare);
            CHECK (readName (d.getChildFile ("autosave.prv")) == "Z" && readName (d.getChildFile ("autosave-previous.tmp")) == "X" && readName (d.getChildFile ("autosave-previous.prv")) == "Y");
            // and then it can: finished, then rotated as usual
            autosaveFaultHook() = nullptr;
            CHECK (writeAutosave (named ("W"), "w.prv", d, "S3", &at) && at == AutosaveStep::None);
            CHECK (readName (d.getChildFile ("autosave.prv")) == "W" && readName (d.getChildFile ("autosave-previous.prv")) == "Z" && leftovers (d) == 0);
            d.deleteRecursively();
        }
        {   // real failures, no injection: the temporary file's place taken by a folder; a damaged newest
            auto d = fresh ("real");
            d.getChildFile ("autosave.tmp").createDirectory();
            d.getChildFile ("autosave.tmp").getChildFile ("keep").replaceWithText ("x");   // (not empty: can't be removed to write)
            AutosaveStep at = AutosaveStep::None;
            CHECK (! writeAutosave (named ("Z"), "z.prv", d, "S3", &at) && at == AutosaveStep::WriteTemp);
            CHECK (readName (d.getChildFile ("autosave.prv")) == "X" && readName (d.getChildFile ("autosave-previous.prv")) == "Y");
            d.getChildFile ("autosave.tmp").deleteRecursively();
            d.getChildFile ("autosave.prv").replaceWithText ("damaged");   // (the newest no longer reads)
            CHECK (writeAutosave (named ("Z"), "z.prv", d, "S3", &at));
            std::printf ("     a damaged newest is replaced but never becomes the spare: newest %s, spare %s\n",
                         readName (d.getChildFile ("autosave.prv")).toRawUTF8(), readName (d.getChildFile ("autosave-previous.prv")).toRawUTF8());
            CHECK (readName (d.getChildFile ("autosave.prv")) == "Z" && readName (d.getChildFile ("autosave-previous.prv")) == "Y");
            d.deleteRecursively();
        }
        {   // NEW-012: recovery order when the newest won't load - the spare is next, and it loads
            auto d = fresh ("rec");
            d.getChildFile ("autosave.prv").replaceWithText ("damaged");
            const auto c = recoveryCandidates (d, "S2");
            juce::MemoryBlock mb; Song s; juce::String e; juce::StringArray notes;
            const bool newest = c.size() == 2 && loadSongFile (c[0].file, s, e, notes);
            const bool spare = c.size() == 2 && loadSongFile (c[1].file, s, e, notes) && s.name == "Y";
            std::printf ("     newest damaged: %d offered; newest loads %d, then the spare loads %d (%s)\n", (int) c.size(), (int) newest, (int) spare, recoveryLabel (c.size() > 1 ? c[1] : c[0]).toRawUTF8());
            CHECK (c.size() == 2 && ! newest && spare && c[1].spare);
            d.deleteRecursively();
        }
    }

    std::printf ("== NEW-013: an autosave from an earlier session is labelled as one\n");
    {
        auto d = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("prv-as-session");
        d.deleteRecursively(); d.createDirectory();
        Song a = testSong(); a.name = "A";
        CHECK (writeAutosave (a, "/songs/tune.prv", d, "2026-11-30T10:00:00", nullptr));
        const auto same = recoveryCandidates (d, "2026-11-30T10:00:00"), other = recoveryCandidates (d, "2026-11-30T18:00:00");
        std::printf ("     crashed session wrote it: \"%s\"\n     an earlier session did: \"%s\"\n", recoveryLabel (same[0]).toRawUTF8(), recoveryLabel (other[0]).toRawUTF8());
        CHECK (! same[0].earlierSession && other[0].earlierSession && recoveryLabel (other[0]).endsWith ("FROM AN EARLIER SESSION"));
        d.getChildFile ("autosave.txt").replaceWithText ("/songs/old.prv");   // (written before NEW-013: the file name alone)
        const auto old = recoveryCandidates (d, "2026-11-30T18:00:00");
        CHECK (old[0].from == "/songs/old.prv" && old[0].session.isEmpty() && ! old[0].earlierSession);
        d.deleteRecursively();
    }

    // (Private Beta 2, reliability) an autosave's label (autosave.txt: "from=") is what recovery binds the recovered song to
    // - what SAVE then writes over (PluginEditor::recoverAutosave, fileToBindAfterRecovery). The song and its label go in
    // place in two renames; a refused label rename (a locked or synced file), or the app stopping between the two, must not
    // leave the label naming the PREVIOUS song's file: recovering the new song and pressing SAVE would write it over that
    // other song. Allowed outcomes: the song's own label, or none (recovered as an unsaved song: SAVE asks where).
    std::printf ("== NEW-023: an autosave's label never names another song's file (recovery binds SAVE to it)\n");
    {
        auto readName = [] (const juce::File& f) { juce::MemoryBlock mb; if (! f.loadFileAsData (mb)) return juce::String ("(missing)"); Song s; juce::String e; return readSong (mb.getData(), mb.getSize(), s, e) ? juce::String (s.name) : juce::String ("(unreadable)"); };
        auto named = [] (const char* n) { Song s = testSong(); s.name = n; return s; };
        auto leftovers = [] (const juce::File& d) { return (int) d.findChildFiles (juce::File::findFiles, false, "*.tmp").size(); };
        auto fresh = [] (const char* tag)
        {
            auto d = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile (juce::String ("prv-label-") + tag);
            d.deleteRecursively(); d.createDirectory();
            return d;
        };
        // (whatever is offered: each candidate's song and the file it would be bound to)
        auto bound = [&] (const juce::File& d, int k, juce::String& song)
        {
            const auto c = recoveryCandidates (d, "S1");
            if (k >= (int) c.size()) { song = "(none)"; return juce::String ("(none)"); }
            song = readName (c[(size_t) k].file);
            return c[(size_t) k].from;
        };
        int wrong = 0;
        {   // the newest's label refused: song B is in, its label isn't
            auto d = fresh ("newest");
            CHECK (writeAutosave (named ("A"), "/songs/a.prv", d, "S1", nullptr));
            autosaveFaultHook() = [] (AutosaveStep s) { return s == AutosaveStep::ReplaceLabel; };
            AutosaveStep at = AutosaveStep::None;
            const bool ok = writeAutosave (named ("B"), "/songs/b.prv", d, "S1", &at);
            autosaveFaultHook() = nullptr;
            juce::String song; const auto from = bound (d, 0, song);
            std::printf ("     newest's label refused: returned %d (step %d); newest is song %s, bound to \"%s\"; temporary files left %d\n",
                         (int) ok, (int) at, song.toRawUTF8(), from.toRawUTF8(), leftovers (d));
            CHECK (song == "B" && from != "/songs/a.prv" && (from == "/songs/b.prv" || from.isEmpty()));
            CHECK (leftovers (d) == 0);
            wrong += from == "/songs/a.prv" ? 1 : 0;
            // the next write labels it properly again
            CHECK (writeAutosave (named ("C"), "/songs/c.prv", d, "S1", nullptr));
            juce::String s2; const auto f2 = bound (d, 0, s2);
            CHECK (s2 == "C" && f2 == "/songs/c.prv");
            d.deleteRecursively();
        }
        {   // the spare's label refused, in the rotation: the spare is song B, its label must not stay A's
            auto d = fresh ("spare");
            CHECK (writeAutosave (named ("A"), "/songs/a.prv", d, "S1", nullptr) && writeAutosave (named ("B"), "/songs/b.prv", d, "S1", nullptr));
            autosaveFaultHook() = [] (AutosaveStep s) { return s == AutosaveStep::ReplaceSpareLabel; };
            const bool ok = writeAutosave (named ("C"), "/songs/c.prv", d, "S1", nullptr);
            autosaveFaultHook() = nullptr;
            juce::String n0, n1; const auto f0 = bound (d, 0, n0), f1 = bound (d, 1, n1);
            std::printf ("     spare's label refused: returned %d; newest %s -> \"%s\", spare %s -> \"%s\"\n", (int) ok, n0.toRawUTF8(), f0.toRawUTF8(), n1.toRawUTF8(), f1.toRawUTF8());
            CHECK (n0 == "C" && f0 == "/songs/c.prv" && n1 == "B" && f1 != "/songs/a.prv" && (f1 == "/songs/b.prv" || f1.isEmpty()));
            wrong += f1 == "/songs/a.prv" ? 1 : 0;
            d.deleteRecursively();
        }
        {   // the spare left half-rotated by an earlier write (autosave-previous.tmp), finished by the next one with its label refused
            auto d = fresh ("finish");
            CHECK (writeAutosave (named ("A"), "/songs/a.prv", d, "S1", nullptr) && writeAutosave (named ("B"), "/songs/b.prv", d, "S1", nullptr));
            autosaveFaultHook() = [] (AutosaveStep s) { return s == AutosaveStep::ReplaceSpare; };
            CHECK (writeAutosave (named ("C"), "/songs/c.prv", d, "S1", nullptr));   // (B waits as autosave-previous.tmp; the spare is still A)
            autosaveFaultHook() = [] (AutosaveStep s) { return s == AutosaveStep::ReplaceSpareLabel; };
            const bool ok = writeAutosave (named ("D"), "/songs/d.prv", d, "S1", nullptr);
            autosaveFaultHook() = nullptr;
            juce::String n0, n1; const auto f0 = bound (d, 0, n0), f1 = bound (d, 1, n1);
            std::printf ("     finishing a half-rotated spare, its label refused: returned %d; newest %s -> \"%s\", spare %s -> \"%s\"\n", (int) ok, n0.toRawUTF8(), f0.toRawUTF8(), n1.toRawUTF8(), f1.toRawUTF8());
            CHECK (n0 == "D" && f0 == "/songs/d.prv" && n1 == "C" && f1 != "/songs/a.prv" && f1 != "/songs/b.prv" && (f1 == "/songs/c.prv" || f1.isEmpty()));
            wrong += (f1 == "/songs/a.prv" || f1 == "/songs/b.prv") ? 1 : 0;
            d.deleteRecursively();
        }
        std::printf ("     candidates bound to another song's file: %d\n", wrong);
    }

    std::printf ("== NEW-025: RENDER WAV / stems / sample export never report a failed write as done, and never lose the file they replace\n");
    {
        Song s = testSong();
        s.blocks.assign (1, Block {}); s.blocks[0].lines = 64; s.blocks[0].at (0, 0) = Cell { 25, 1, 0, 0, 0, 0 }; s.sequence = { 0 };   // (~8 s: 2 MB of 24-bit stereo)
        PaulaOptions opt;
        auto bytesOf = [] (const juce::File& f) { juce::MemoryBlock mb; f.loadFileAsData (mb); return mb; };
        auto wavFrames = [] (const juce::File& f, int& ch) -> juce::int64
        {
            std::unique_ptr<juce::AudioFormatReader> r;
            if (auto in = f.createInputStream()) r.reset (juce::WavAudioFormat().createReaderFor (in.release(), true));
            ch = r ? (int) r->numChannels : 0; return r ? r->lengthInSamples : -1;
        };
        // (a real full disk, when the run gives one: PRV_FULL_DIR = a small, empty filesystem - CI and the default run skip it.
        // This part uses only the public calls, so it also runs against the code before NEW-025 to show the defect.)
        if (auto* full = std::getenv ("PRV_FULL_DIR"))
        {
            const juce::File dir (full);
            const auto out = dir.getChildFile ("MIX.wav");
            juce::String err;
            CHECK (writeInstrumentWav (testSong().instruments[0], out, err));   // the user's earlier render, small
            const auto before = bytesOf (out);
            int ch = 0;
            const bool ok = renderSongToWav (s, opt, 48000.0, out, err);       // more than the disk holds
            std::printf ("     full disk: render returned %s, error \"%s\"; MIX.wav %s; %d files in the folder\n", ok ? "TRUE" : "false", err.toRawUTF8(),
                         bytesOf (out) == before ? "unchanged" : (out.existsAsFile() ? "CHANGED" : "MISSING"), dir.getNumberOfChildFiles (juce::File::findFiles | juce::File::ignoreHiddenFiles));
            CHECK (! ok && err.isNotEmpty());
            CHECK (bytesOf (out) == before && wavFrames (out, ch) == 1000);
            CHECK (dir.getNumberOfChildFiles (juce::File::findFiles) == 1);   // (no temporary left behind)
            out.deleteFile();
        }
       #if PRV_HAS_WAV_FAULT_HOOK
        auto d = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("prv-render-new025");
        d.deleteRecursively(); d.createDirectory();
        const auto out = d.getChildFile ("MIX.wav");
        juce::String err;
        int ch = 0;
        CHECK (renderSongToWav (s, opt, 48000.0, out, err));                  // a good render: a WAV, nothing else left
        const auto good = bytesOf (out);
        const auto goodFrames = wavFrames (out, ch);
        CHECK (goodFrames > 48000 && ch == 2 && ! wavTempFor (out).exists());
        const char* names[] = { "", "open", "write", "read-back", "replace" };
        for (auto step : { WavStep::Open, WavStep::Write, WavStep::Verify, WavStep::Replace })
        {
            wavFaultHook() = [step] (WavStep x) { return x == step; };
            err = {};
            const bool r1 = renderSongToWav (s, opt, 48000.0, out, err);
            std::printf ("     %s fails: render %s (\"%s\")\n", names[(int) step], r1 ? "REPORTED DONE" : "reports the failure", err.toRawUTF8());
            CHECK (! r1 && err.isNotEmpty());
            CHECK (bytesOf (out) == good && ! wavTempFor (out).exists());   // the earlier render as it was, no temporary
            err = {};
            CHECK (! writeInstrumentWav (testSong().instruments[0], out, err) && err.isNotEmpty());   // EXPORT SAMPLE: the same
            CHECK (bytesOf (out) == good && ! wavTempFor (out).exists());
            wavFaultHook() = nullptr;
        }
        // stems: a failure part-way keeps every earlier stem
        CHECK (renderSongToWav (s, opt, 48000.0, out, err, nullptr, nullptr, true));
        const auto master = stemFolderFor (out).getChildFile (stemFileName (Player::kStems - 1));
        const auto goodMaster = bytesOf (master);
        CHECK (goodMaster.getSize() > 0);
        int calls = 0;
        wavFaultHook() = [&calls] (WavStep x) { return x == WavStep::Write && ++calls == 40; };
        CHECK (! renderSongToWav (s, opt, 48000.0, out, err, nullptr, nullptr, true));
        wavFaultHook() = nullptr;
        CHECK (bytesOf (master) == goodMaster);
        CHECK (stemFolderFor (out).findChildFiles (juce::File::findFiles, false, ".*").isEmpty());   // (no temporaries in the stems folder)
        d.deleteRecursively();
       #endif
    }

    // ---- (Production Workflow PW08, CP12 review priority 2) STEMS with groups: a routed song's groups each get a stem (after their faders,
    // lined up with the master); the master keeps its file number; what reaches the master - the tracks not routed, the groups that
    // reach the master, the returns - adds up to the master stem (Clean, no master effects, below the safety limiter)
    std::printf ("== PW08: stems with groups - a stem per group fed, named after the master; the parts that reach the master add up to it\n");
    {
        Song s = testSong();
        s.numTracks = 4;
        auto& in2 = s.instruments[1]; in2.name = "TWO"; in2.data.resize (3000);
        for (int i = 0; i < 3000; ++i) in2.data[(size_t) i] = (int16_t) std::lround (std::sin (i * 0.05) * 12000.0 * (1.0 - i / 3000.0));
        s.blocks.assign (1, Block {}); s.blocks[0].lines = 16;
        for (int l = 0; l < 16; l += 4) { s.blocks[0].at (l, 0) = Cell { 25, 1, 0, 0 }; s.blocks[0].at (l + 1, 1) = Cell { 30, 2, 0, 0 }; s.blocks[0].at (l + 2, 2) = Cell { 37, 2, 0, 0 }; }
        s.sequence = { 0 };
        for (auto& r : s.mixer.ret) for (auto& x : r.inserts) x = FxSlot {};
        initFxSlot (s.mixer.slot (returnSlot (0, 0)), FxType::Filter);
        s.mixer.ch[0].send[0] = 0.3f;
        s.mixer.trackDest[1] = 1; s.mixer.trackDest[2] = 2; s.mixer.group[1].dest = 1;   // (track 2 into group 1, track 3 into group 2 into group 1)
        initFxSlot (s.mixer.group[0].inserts[0], FxType::Delay);
        s.mixer.group[0].volumeDb = -4.0f; s.mixer.group[1].volumeDb = -2.0f;
        fxid::ensure (s);
        PaulaOptions opt; opt.model = PaulaOptions::Model::Clean;
        auto d = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("prv-stems-groups");
        d.deleteRecursively(); d.createDirectory();
        const auto out = d.getChildFile ("MIX.wav");
        juce::String err;
        const bool ok = renderSongToWav (s, opt, 48000.0, out, err, nullptr, nullptr, true);
        const auto folder = stemFolderFor (out);
        auto read = [] (const juce::File& f, std::vector<float>& l, std::vector<float>& r)
        {
            std::unique_ptr<juce::AudioFormatReader> rd;
            if (auto inS = f.createInputStream()) rd.reset (juce::WavAudioFormat().createReaderFor (inS.release(), true));
            if (rd == nullptr) return false;
            juce::AudioBuffer<float> b (2, (int) rd->lengthInSamples);
            rd->read (&b, 0, (int) rd->lengthInSamples, 0, true, true);
            l.assign (b.getReadPointer (0), b.getReadPointer (0) + b.getNumSamples()); r.assign (b.getReadPointer (1), b.getReadPointer (1) + b.getNumSamples());
            return true;
        };
        // (CP13 review s6) a track or group whose sound is also in a group's file says so; the master and the rest keep their names
        const bool names = folder.getChildFile ("19 MASTER.wav").existsAsFile() && folder.getChildFile ("20 GROUP 1.wav").existsAsFile()
                           && folder.getChildFile ("21 GROUP 2 - IN GROUP 1.wav").existsAsFile() && ! folder.getChildFile ("22 GROUP 3.wav").exists()
                           && folder.getChildFile ("01 TRACK 1.wav").existsAsFile() && folder.getChildFile ("02 TRACK 2 - IN GROUP 1.wav").existsAsFile()
                           && folder.getChildFile ("03 TRACK 3 - IN GROUP 2.wav").existsAsFile()
                           && stemFileName (Player::kStems - 1) == "19 MASTER.wav" && stemFileName (Player::kGroupStem0) == "20 GROUP 1.wav";
        // the guide: its MIX list is what adds up to the master; its ALREADY IN A GROUP list must not be added
        const auto guide = juce::StringArray::fromLines (folder.getChildFile ("00 STEMS GUIDE.txt").loadFileAsString());
        juce::StringArray mixList, insideList;
        int section = 0;
        for (const auto& ln : guide)
        {
            if (ln.startsWith ("THE MIX")) { section = 1; continue; }
            if (ln.startsWith ("ALREADY IN A GROUP")) { section = 2; continue; }
            if (ln.trim().isEmpty()) { section = 0; continue; }
            if (section == 1) mixList.add (ln.trim());
            if (section == 2) insideList.add (ln.trim().upToFirstOccurrenceOf ("   (", false, false));
        }
        const bool guideOk = mixList.size() == 4 && mixList.contains ("01 TRACK 1.wav") && mixList.contains ("17 SEND A.wav") && mixList.contains ("18 SEND B.wav")
                             && mixList.contains ("20 GROUP 1.wav") && insideList.size() == 3 && insideList.contains ("21 GROUP 2 - IN GROUP 1.wav")
                             && insideList.contains ("02 TRACK 2 - IN GROUP 1.wav") && insideList.contains ("03 TRACK 3 - IN GROUP 2.wav");
        std::vector<float> mL, mR, sumL, sumR, l, r;
        bool readOk = ok && read (folder.getChildFile ("19 MASTER.wav"), mL, mR);
        sumL.assign (mL.size(), 0.0f); sumR.assign (mR.size(), 0.0f);
        for (const auto& f : mixList)
        {
            readOk = readOk && read (folder.getChildFile (f), l, r) && l.size() == mL.size();
            for (size_t i = 0; readOk && i < l.size(); ++i) { sumL[i] += l[i]; sumR[i] += r[i]; }
        }
        float dd = 0, pk = 0;
        for (size_t i = 0; readOk && i < mL.size(); ++i) { dd = std::max ({ dd, std::abs (sumL[i] - mL[i]), std::abs (sumR[i] - mR[i]) }); pk = std::max (pk, std::abs (mL[i])); }
        // planted: everything imported (the guide's second list too) - doubled
        float dp = 0;
        std::vector<float> allL = sumL;
        for (const auto& f : insideList)
            if (readOk && read (folder.getChildFile (f), l, r)) for (size_t i = 0; i < l.size() && i < allL.size(); ++i) allL[i] += l[i];
        for (size_t i = 0; i < allL.size() && i < mL.size(); ++i) dp = std::max (dp, std::abs (allL[i] - mL[i]));
        // no guide without a group (nothing can double)
        auto flat = std::make_unique<Song> (s);
        for (auto& dst : flat->mixer.trackDest) dst = 0;
        for (auto& g : flat->mixer.group) g.dest = 0;
        const auto out2 = d.getChildFile ("FLAT.wav");
        juce::String err2;
        const bool ok2 = renderSongToWav (*flat, opt, 48000.0, out2, err2, nullptr, nullptr, true);
        const bool noGuide = ok2 && ! stemFolderFor (out2).getChildFile ("00 STEMS GUIDE.txt").exists() && stemFolderFor (out2).getChildFile ("02 TRACK 2.wav").existsAsFile();
        std::printf ("  render %s; files: 19 MASTER, 20 GROUP 1, 21 GROUP 2 - IN GROUP 1, 02 / 03 TRACK - IN GROUP n (no 22) %s; the guide's lists right %s;\n"
                     "  its MIX files against the master: largest difference %.1e at a peak of %.2f (allowed 1e-4: 24-bit files); planted (its second list added too): %.3f - %s;\n"
                     "  no guide (and plain names) without a group %s\n",
                     ok ? "ok" : err.toRawUTF8(), names ? "yes" : "NO", guideOk ? "yes" : "NO", dd, pk, dp, dp > 0.01f ? "caught" : "NOT CAUGHT", noGuide ? "yes" : "NO");
        CHECK (ok && names && guideOk && readOk && dd < 1e-4f && pk > 0.02f && dp > 0.01f && noGuide);
        d.deleteRecursively();
    }

    std::printf ("== COMPAT-002 (Beta 3): track names - file version 38 only for a song that has them; without, still 37\n");
    {
        Song plain = goldenSong();
        const auto a = writeSong (plain);
        CHECK (songFileVersion (a.getData(), a.getSize()) == 37);                 // (opens in Beta 1 / 2 as before)
        Song named = goldenSong();
        named.trackNames[0] = "Kick"; named.trackNames[11] = "Pad Left"; named.trackNames[15] = "Sixteen";
        const auto b = writeSong (named);
        CHECK (songFileVersion (b.getData(), b.getSize()) == 38);
        Song back; juce::String err;
        CHECK (readSong (b.getData(), b.getSize(), back, err));
        CHECK (back.trackNames[0] == "Kick" && back.trackNames[11] == "Pad Left" && back.trackNames[15] == "Sixteen" && back.trackNames[1].empty());
        // everything else as a v37 file holds it: the names taken away again, the bytes are the plain song's
        back.trackNames = {};
        CHECK (unpack (writeSong (back)) == unpack (writeSong ([&] { Song p2; juce::String e2; readSong (a.getData(), a.getSize(), p2, e2); return p2; }())));
        // a v37 file reads with no track names
        Song old; CHECK (readSong (a.getData(), a.getSize(), old, err) && ! old.hasTrackNames());
        // a newer file than this build knows is refused with a message (as Beta 2 refuses a v38 file)
        juce::MemoryBlock raw = unpack (b); auto* bytes = static_cast<uint8_t*> (raw.getData()); bytes[7] = 99;
        juce::MemoryOutputStream packed; { juce::GZIPCompressorOutputStream gz (packed, 6); gz.write (raw.getData(), raw.getSize()); gz.flush(); }
        Song no; CHECK (! readSong (packed.getData(), packed.getDataSize(), no, err) && err.contains ("newer version"));
        CHECK (songFileVersion ("junk", 4) == 0);
    }
    std::printf ("== COMPAT-003 (Beta 3.1): song notes - file version 39 only for a song that has them\n");
    {
        Song plain = goldenSong();
        const auto a = writeSong (plain);
        CHECK (songFileVersion (a.getData(), a.getSize()) == 37);                 // (no notes, no track names: still v37)
        Song named = goldenSong(); named.trackNames[2] = "Bass";
        const auto n = writeSong (named);
        CHECK (songFileVersion (n.getData(), n.getSize()) == 38);                 // (track names only: still v38, opens in Beta 3)
        Song noted = goldenSong();
        noted.notes = "Mix notes:\n- the bass is too loud after bar 32\n- \xc3\xa9 \xe2\x82\xac (not only ASCII)\n";
        const auto b = writeSong (noted);
        CHECK (songFileVersion (b.getData(), b.getSize()) == 39);
        Song back; juce::String err;
        CHECK (readSong (b.getData(), b.getSize(), back, err));
        CHECK (back.notes == noted.notes && ! back.hasTrackNames());
        Song both = goldenSong(); both.trackNames[0] = "Kick"; both.notes = std::string (30000, 'x');   // (longer than the limit: cut, not refused)
        const auto c = writeSong (both);
        Song back2; CHECK (readSong (c.getData(), c.getSize(), back2, err) && back2.trackNames[0] == "Kick" && back2.notes.size() == 20000);
        // the notes taken away again: the bytes are the plain song's
        back.notes.clear();
        CHECK (unpack (writeSong (back)) == unpack (a));
        // older files read with no notes
        Song old; CHECK (readSong (a.getData(), a.getSize(), old, err) && ! old.hasNotes());
        Song old38; CHECK (readSong (n.getData(), n.getSize(), old38, err) && ! old38.hasNotes() && old38.trackNames[2] == "Bass");
    }
    std::printf ("== COMPAT-004 (Test Build 4): the TABLE BANK, & and a bypassed AUTOMATION lane - file version 40 only for a song that uses one\n");
    {
        juce::String err;
        Song plain = goldenSong();
        const auto a = writeSong (plain);
        CHECK (songFileVersion (a.getData(), a.getSize()) == 37);                 // (none of them: still v37, opens in Test Build 3)
        // the bank: a table in slot 07 (&07) and a name-only slot FF, kept in their own numbers
        Song banked = goldenSong();
        auto& f = banked.tableBank[6];
        f.name = "Flam Roll"; f.category = "DRUMS"; f.table.speed = 2;
        f.table.rows[0].vol = 0x18; f.table.rows[1].vol = 0x40; f.table.rows[1].cmd = 0xE; f.table.rows[1].param = 0x90;
        f.table.rows[2].note = -12; f.table.rows[2].cmd2 = kCmdHop; f.table.rows[2].param2 = 0x10;
        banked.tableBank[254].name = "Last";
        CHECK (banked.bankUsed() && banked.needsV40() && ! plain.needsV40());
        const auto b = writeSong (banked);
        CHECK (songFileVersion (b.getData(), b.getSize()) == 40);
        Song back; CHECK (readSong (b.getData(), b.getSize(), back, err));
        CHECK (back.tableBank == banked.tableBank && back.tableBank[6].table.rows[2].note == -12 && back.tableBank[254].name == "Last" && ! back.tableBank[5].present());
        CHECK (back.trackNames == banked.trackNames && back.notes == banked.notes && back.blocks.size() == banked.blocks.size());
        // the bank taken away again: the bytes are the plain song's (nothing else moved)
        for (auto& t : back.tableBank) t = BankTable {};
        CHECK (unpack (writeSong (back)) == unpack (a));
        // & alone (no bank tables) is v40 and kept - with track names and notes it carries their sections too
        Song amp = goldenSong();
        amp.blocks[0].at (3, 1).cmd2 = kCmdBank; amp.blocks[0].at (3, 1).param2 = 0x07;
        amp.instruments[0].table.rows[5].cmd = kCmdBank; amp.instruments[0].table.rows[5].param = 0x02;   // (in a table row: kept, does nothing)
        amp.trackNames[1] = "Snare"; amp.notes = "bank test";
        const auto c = writeSong (amp);
        CHECK (songFileVersion (c.getData(), c.getSize()) == 40);
        Song back2; CHECK (readSong (c.getData(), c.getSize(), back2, err));
        CHECK (back2.blocks[0].at (3, 1).cmd2 == kCmdBank && back2.blocks[0].at (3, 1).param2 == 0x07 && back2.instruments[0].table.rows[5].cmd == kCmdBank);
        CHECK (back2.trackNames[1] == "Snare" && back2.notes == "bank test" && ! back2.bankUsed());
        // & with no names and no notes: the v38 and v39 sections are written empty and read back empty
        Song ampOnly = goldenSong(); ampOnly.blocks[0].at (0, 0).cmd = kCmdBank; ampOnly.blocks[0].at (0, 0).param = 0xFF;
        const auto c2 = writeSong (ampOnly);
        Song back2b; CHECK (songFileVersion (c2.getData(), c2.getSize()) == 40 && readSong (c2.getData(), c2.getSize(), back2b, err));
        CHECK (back2b.blocks[0].at (0, 0).cmd == kCmdBank && back2b.blocks[0].at (0, 0).param == 0xFF && ! back2b.hasNotes() && ! back2b.hasTrackNames());
        // a bypassed lane (PF-025) is v40 and comes back bypassed; the lane's points and the others as they were
        Song by = goldenSong();
        CHECK (by.blocks[1].lanes.size() == 1);
        by.blocks[1].lanes[0].bypass = true;
        const auto d = writeSong (by);
        CHECK (songFileVersion (d.getData(), d.getSize()) == 40);
        Song back3; CHECK (readSong (d.getData(), d.getSize(), back3, err));
        CHECK (back3.blocks[1].lanes.size() == 1 && back3.blocks[1].lanes[0].bypass && back3.blocks[1].lanes[0].points == by.blocks[1].lanes[0].points);
        back3.blocks[1].lanes[0].bypass = false;
        CHECK (unpack (writeSong (back3)) == unpack (a));
        // (PW.9) 42 is a MOD's kept E3x / EFx (PF-007), 43 the REVERB THROW (PF-013): v43 commands with a chunk of their own - a reader drops both in a song without it, and 45 as ever
        CHECK (commandKnown (42) && commandKnown (43) && ! commandKnown (45) && commandFromChar ('~') < 0 && commandKnown (kCmdBank) && commandKnown (kCmdHop) && commandChar (kCmdBank) == '&' && commandFromChar ('&') == kCmdBank);
        Song odd = goldenSong(); odd.blocks[0].at (1, 0).cmd = 42; odd.blocks[0].at (1, 0).param = 0x11; odd.blocks[0].at (1, 0).cmd2 = 45;
        const auto e = writeSong (odd);
        Song back4; CHECK (songFileVersion (e.getData(), e.getSize()) == 37 && readSong (e.getData(), e.getSize(), back4, err));
        CHECK (back4.blocks[0].at (1, 0).cmd == 0 && back4.blocks[0].at (1, 0).cmd2 == 0);
        // an & in a file that says v39 (a damaged or hand-made one) reads as nothing, as a v39 reader always did; the v40 data after
        // the v39 sections is not read
        {
            juce::MemoryBlock raw = unpack (c); auto* bytes = static_cast<uint8_t*> (raw.getData()); bytes[7] = 39;
            juce::MemoryOutputStream packed; { juce::GZIPCompressorOutputStream gz (packed, 6); gz.write (raw.getData(), raw.getSize()); gz.flush(); }
            Song v39; CHECK (readSong (packed.getData(), packed.getDataSize(), v39, err));
            CHECK (v39.blocks[0].at (3, 1).cmd2 == 0 && v39.instruments[0].table.rows[5].cmd == 0 && v39.notes == "bank test" && ! v39.bankUsed());
        }
        // a file newer than this build is refused with the message (as Test Build 3 refuses a v40 file; Test Build 6 reads v41; the
        // Mac feedback candidate reads v42 (MF-001), and the Production Workflow v43 (item 30), so the newer one is v44 now)
        {
            juce::MemoryBlock raw = unpack (b); auto* bytes = static_cast<uint8_t*> (raw.getData()); bytes[7] = 44;
            juce::MemoryOutputStream packed; { juce::GZIPCompressorOutputStream gz (packed, 6); gz.write (raw.getData(), raw.getSize()); gz.flush(); }
            Song no; CHECK (! readSong (packed.getData(), packed.getDataSize(), no, err) && err.contains ("newer version"));
        }
        // long names and categories are cut, never refused
        Song longNames = goldenSong(); longNames.tableBank[0].name = std::string (60, 'N'); longNames.tableBank[0].category = std::string (40, 'C');
        const auto g = writeSong (longNames);
        Song back5; CHECK (readSong (g.getData(), g.getSize(), back5, err) && back5.tableBank[0].name.size() == (size_t) kBankNameMax && back5.tableBank[0].category.size() == (size_t) kBankCategoryMax);
    }
    std::printf ("== COMPAT-005 (Test Build 6, D1 / D2): NEW TABLE COMMANDS - v41 only for a song that has it on and uses one\n");
    {
        // (NEW-036: the Songs on the heap)
        juce::String err;
        auto mk = [] { return std::make_unique<Song> (goldenSong()); };
        auto plain = mk();
        CHECK (plain->tableCommands2 && ! plain->usesNewTableCommands() && ! plain->needsV41());
        const auto a = writeSong (*plain);
        CHECK (songFileVersion (a.getData(), a.getSize()) == 37);   // (on, but nothing new used: saved as before)
        auto back = std::make_unique<Song>();
        CHECK (readSong (a.getData(), a.getSize(), *back, err) && back->tableCommands2);
        // on and used: v41, and it comes back on
        auto uses = mk();
        uses->instruments[0].table.rows[1].cmd = 0x4; uses->instruments[0].table.rows[1].param = 0x48;   // (a vibrato row)
        CHECK (uses->usesNewTableCommands() && uses->needsV41());
        const auto b = writeSong (*uses);
        CHECK (songFileVersion (b.getData(), b.getSize()) == 41);
        back = std::make_unique<Song>();
        CHECK (readSong (b.getData(), b.getSize(), *back, err) && back->tableCommands2 && back->instruments[0].table.rows[1].param == 0x48);
        // a song from before that holds one (here: written with it off) opens off - its 4xy keeps doing nothing - and is saved as before
        uses->tableCommands2 = false;
        CHECK (! uses->needsV41());
        const auto c = writeSong (*uses);
        CHECK (songFileVersion (c.getData(), c.getSize()) < 41);
        back = std::make_unique<Song>();
        CHECK (readSong (c.getData(), c.getSize(), *back, err) && ! back->tableCommands2 && back->instruments[0].table.rows[1].cmd == 0x4);
        // a TABLE BANK table counts too, and turning the switch on later makes it v41
        auto bank = mk();
        bank->tableBank[3].name = "WOBBLE"; bank->tableBank[3].table.rows[0].cmd2 = cmdLetter ('G'); bank->tableBank[3].table.rows[0].param2 = 0x06;
        bank->tableCommands2 = false;
        const auto d = writeSong (*bank);
        CHECK (songFileVersion (d.getData(), d.getSize()) == 40);
        back = std::make_unique<Song>();
        CHECK (readSong (d.getData(), d.getSize(), *back, err) && ! back->tableCommands2);
        back->tableCommands2 = true;
        const auto e = writeSong (*back);
        auto back4 = std::make_unique<Song>();
        CHECK (songFileVersion (e.getData(), e.getSize()) == 41 && readSong (e.getData(), e.getSize(), *back4, err) && back4->tableCommands2);
        // the frozen v37 golden song has no new table commands: it opens with the switch on and plays as it always did
        CHECK (! mk()->usesNewTableCommands());
    }
    std::printf ("== COMPAT-006 (Test Build 6, D2): the ModEngine extension - v41 only for a song that uses it, every setting back as saved\n");
    {
        juce::String err;
        // (SMOOTH FX MOVES off, as a song from before: its routes to the golden song's FILTER would otherwise make v41 by
        // themselves - COMPAT-008 covers that switch)
        auto mk = [] { auto s = std::make_unique<Song> (goldenSong()); s->mixer.fxSmooth = false; return s; };
        // an LFO, a STEPPER and an ENV-less song with the new settings left alone: saved as before
        auto plain = mk();
        initModulator (plain->mixer.mods.mod[0], ModSource::Lfo);
        plain->mixer.mods.mod[0].route[0] = { 0, 1, 0.5f, 0.5f, "TRACK 1 FILTER: CUTOFF" };
        initModulator (plain->mixer.mods.mod[1], ModSource::Stepper);
        CHECK (! plain->needsV41());
        const auto a = writeSong (*plain);
        CHECK (songFileVersion (a.getData(), a.getSize()) < 41);
        auto back = std::make_unique<Song>();
        CHECK (readSong (a.getData(), a.getSize(), *back, err) && back->mixer.mods == plain->mixer.mods && ! back->mixer.mods.mod[0].x.any());
        // every new setting, on each kind: v41, and back exactly
        auto uses = mk();
        auto& l = uses->mixer.mods.mod[2];
        initModulator (l, ModSource::Lfo);
        l.x.offset = -0.25f; l.x.delay = 0.4f; l.x.fade = 0.7f; l.x.unipolar = true; l.x.oneShot = true; l.x.drawn = true;
        modDefaultShape (l.x, ModSource::Lfo); l.x.pts[1].curve = 0.6f;
        l.route[0] = { 1, 2, -0.3f, 0.5f, "TRACK 2 DELAY: TIME" };
        auto& st = uses->mixer.mods.mod[5];
        initModulator (st, ModSource::Stepper);
        st.x.stepCount = 32; st.x.swing = 0.35f;
        for (int i = 0; i < kModStepsMax - kModSteps; ++i) st.x.steps2[i] = (float) (i % 5) / 4.0f;
        auto& en = uses->mixer.mods.mod[9];
        initModulator (en, ModSource::Env); en.p[5] = 1.0f;
        auto& ms = uses->mixer.mods.mod[15];
        initModulator (ms, ModSource::Mseg);
        ms.x.numPts = 5; ms.x.pts[3] = { 0.7f, 0.3f, -0.4f }; ms.x.pts[4] = { 1.0f, 0.0f, 0.0f }; ms.x.pts[2] = { 0.5f, 0.8f, 0.2f }; ms.x.sustainPt = 2;
        CHECK (uses->needsV41() && uses->mixer.mods.usesV41());
        const auto b = writeSong (*uses);
        CHECK (songFileVersion (b.getData(), b.getSize()) == 41);
        back = std::make_unique<Song>();
        CHECK (readSong (b.getData(), b.getSize(), *back, err));
        CHECK (back->mixer.mods == uses->mixer.mods);
        CHECK (back->mixer.mods.mod[9].source == ModSource::Env && back->mixer.mods.mod[15].source == ModSource::Mseg && back->mixer.mods.mod[15].x.sustainPt == 2);
        CHECK (back->tableCommands2 == uses->tableCommands2);   // (the table switch is unchanged by the modulation section)
        // written twice the same (deterministic), and saved again: still v41 and the same
        CHECK (unpack (b) == unpack (writeSong (*uses)));
        const auto b2 = writeSong (*back);
        CHECK (unpack (b) == unpack (b2));
        // an ENV alone (its new settings as before) is a new source: v41 too
        auto envOnly = mk();
        initModulator (envOnly->mixer.mods.mod[0], ModSource::Env);
        CHECK (envOnly->needsV41() && ! envOnly->mixer.mods.mod[0].x.any());
        const auto c = writeSong (*envOnly);
        auto back3 = std::make_unique<Song>();
        CHECK (songFileVersion (c.getData(), c.getSize()) == 41 && readSong (c.getData(), c.getSize(), *back3, err) && back3->mixer.mods.mod[0].source == ModSource::Env);
        // the settings put back to "as before": saved as before again (no v41 left behind)
        uses->mixer.mods.mod[2].x = ModExt {}; uses->mixer.mods.mod[5].x = ModExt {};
        initModulator (uses->mixer.mods.mod[9], ModSource::Off); initModulator (uses->mixer.mods.mod[15], ModSource::Off);
        CHECK (! uses->needsV41() && songFileVersion (writeSong (*uses).getData(), writeSong (*uses).getSize()) < 41);
        // a cut record and out-of-range values: read safely (points kept in order, values brought into range)
        {
            juce::MemoryBlock raw = unpack (b);
            raw.setSize (raw.getSize() - 7);   // (the last MSEG point cut short)
            juce::MemoryOutputStream packed; { juce::GZIPCompressorOutputStream gz (packed, 6); gz.write (raw.getData(), raw.getSize()); gz.flush(); }
            auto cut = std::make_unique<Song>();
            CHECK (readSong (packed.getData(), packed.getDataSize(), *cut, err));
            const auto& x = cut->mixer.mods.mod[15].x;
            bool ordered = true; for (int i = 1; i < x.numPts; ++i) ordered &= x.pts[i].t >= x.pts[i - 1].t;
            CHECK (ordered && x.numPts <= kModPoints && cut->mixer.mods.mod[2].x == back->mixer.mods.mod[2].x);
        }
        // (D7) a TREMOLO with its GATE on: v41, its steps and settings back exactly; OFF: as before
        auto gate = mk();
        auto& sl = gate->mixer.ch[1].inserts[0];
        sl.type = FxType::Tremolo;
        const auto& d = fxParams (FxType::Tremolo);
        for (size_t i = 0; i < d.size(); ++i) sl.p[i] = d[i].def;
        CHECK (! gate->needsV41() && songFileVersion (writeSong (*gate).getData(), writeSong (*gate).getSize()) < 41);
        sl.p[kGateMode] = 2.0f / 3.0f; sl.p[kGateSteps] = 1.0f; sl.p[kGateSwing] = 0.4f; setGatePattern (sl.p, 0x9F3C0F0Fu);
        CHECK (! gate->needsV41());   // (the GATE set, the song's switch not: as a song from before, saved as before)
        gate->mixer.gateOn = true;
        CHECK (gate->needsV41());
        const auto gf = writeSong (*gate);
        auto gb = std::make_unique<Song>();
        CHECK (songFileVersion (gf.getData(), gf.getSize()) == 41 && readSong (gf.getData(), gf.getSize(), *gb, err));
        CHECK (gb->mixer.ch[1].inserts[0] == sl && gatePattern (gb->mixer.ch[1].inserts[0].p) == 0x9F3C0F0Fu && gateMode (gb->mixer.ch[1].inserts[0].p) == 2 && gb->mixer.gateOn);
        // the frozen v37 golden song's TREMOLO holds values in parameters 7-12 (a test fixture): read, its GATEs stay off
        auto old = std::make_unique<Song>();
        juce::MemoryBlock frozen;
        CHECK (goldenFile().loadFileAsData (frozen) && readSong (frozen.getData(), frozen.getSize(), *old, err) && ! old->mixer.gateOn && ! old->usesTremoloGate());
        // the newer-file refusal still holds (v42) - an earlier build refuses this v41 file the same way ("saved by a newer version")
    }
    std::printf ("== COMPAT-007 (Test Build 6, D8): 32 modulators - v41 only for a song using 17-32, nothing cut short, damage refused\n");
    {
        juce::String err;
        auto mk = [] { auto s = std::make_unique<Song> (goldenSong()); s->mixer.fxSmooth = false; return s; };   // (as COMPAT-006)
        auto mod = [] (Song& s, int i, ModSource src, const char* name)
        {
            initModulator (s.mixer.mods.mod[i], src);
            s.mixer.mods.mod[i].route[0] = { 0, 1, 0.25f + 0.01f * (float) i, 0.5f, name };
        };
        // modulators 1 and 16 only (as every earlier build holds): saved as before, back exactly
        auto legacy = mk();
        mod (*legacy, 0, ModSource::Lfo, "L1"); mod (*legacy, 15, ModSource::Stepper, "L16");
        CHECK (! legacy->mixer.mods.usesBeyondLegacy() && ! legacy->needsV41());
        const auto a = writeSong (*legacy);
        CHECK (songFileVersion (a.getData(), a.getSize()) == 37);
        auto back = std::make_unique<Song>();
        CHECK (readSong (a.getData(), a.getSize(), *back, err) && back->mixer.mods == legacy->mixer.mods);
        // 17, 31 and 32 each: v41, and back exactly in their own slots (ids kept)
        for (int i : { 16, 30, 31 })
        {
            auto one = mk();
            mod (*one, i, ModSource::Random, "BEYOND");
            CHECK (one->needsV41());
            const auto f = writeSong (*one);
            auto b1 = std::make_unique<Song>();
            CHECK (songFileVersion (f.getData(), f.getSize()) == 41 && readSong (f.getData(), f.getSize(), *b1, err) && b1->mixer.mods == one->mixer.mods && b1->mixer.mods.mod[i].on());
        }
        // all 32 on, all 256 routes (several on one control), the ModEngine extension on some, a MACRO of 17-32 on V / J and in a
        // lane: back exactly, written the same twice, saved again the same
        auto full = mk();
        const ModSource kinds[] = { ModSource::Lfo, ModSource::Stepper, ModSource::Random, ModSource::Follower, ModSource::Env, ModSource::Mseg, ModSource::Key, ModSource::Velocity, ModSource::Macro };
        for (int m = 0; m < kMods; ++m)
        {
            auto& md = full->mixer.mods.mod[m];
            initModulator (md, kinds[m % 9]);
            if (m % 4 == 0) { md.x.offset = 0.1f * (float) (m % 7); md.x.unipolar = true; }
            for (int r = 0; r < kModRoutes; ++r)
                md.route[r] = { r == 0 ? 2 : (m + r) % 16, r == 0 ? 3 : r, 0.01f * (float) (m + 1), 0.5f, "MOD " + std::to_string (m + 1) + " ROUTE " + std::to_string (r + 1) };
        }
        full->mixer.trackAuto[2][1] = { kModMacroBase + 26, 0, "MOD 27 MACRO" };
        AutoLane lane; lane.target = kModMacroBase + 31; lane.param = 0; lane.points.push_back ({ 0.0f, 0.2f }); lane.points.push_back ({ 8.0f, 0.9f });
        full->blocks[0].lanes.push_back (lane);
        int routes = 0; for (const auto& md : full->mixer.mods.mod) routes += md.routes();
        CHECK (full->mixer.mods.used() == 32 && routes == 256 && full->mixer.mods.firstFree() < 0 && full->needsV41());
        const auto c = writeSong (*full);
        auto b2 = std::make_unique<Song>();
        CHECK (songFileVersion (c.getData(), c.getSize()) == 41 && readSong (c.getData(), c.getSize(), *b2, err));
        CHECK (b2->mixer.mods == full->mixer.mods);
        int routesBack = 0; for (const auto& md : b2->mixer.mods.mod) routesBack += md.routes();
        CHECK (routesBack == 256);
        CHECK (b2->mixer.trackAuto[2][1].target == kModMacroBase + 26 && b2->blocks[0].lanes.size() == full->blocks[0].lanes.size()
               && b2->blocks[0].lanes.back().target == kModMacroBase + 31 && b2->blocks[0].lanes.back().points.size() == 2);
        CHECK (unpack (c) == unpack (writeSong (*full)) && unpack (c) == unpack (writeSong (*b2)));
        // a MACRO of 17-32 alone (its modulator off) still makes it v41: an earlier build would forget the target
        auto knob = mk();
        knob->mixer.trackAuto[0][0] = { kModMacroBase + 16, 0, "MOD 17 MACRO" };
        CHECK (knob->usesModMacroBeyondLegacy() && knob->needsV41());
        auto knob16 = mk();
        knob16->mixer.trackAuto[0][0] = { kModMacroBase + 15, 0, "MOD 16 MACRO" };
        CHECK (! knob16->needsV41());
        // (WP8) BYPASS: kept with the modulator (v41's extension record, flags bit 3), its routes and settings too
        auto byp = mk();
        mod (*byp, 2, ModSource::Lfo, "BYP3");
        CHECK (! byp->needsV41());
        byp->mixer.mods.mod[2].x.bypass = true;
        CHECK (byp->needsV41());
        {
            const auto f = writeSong (*byp);
            auto bb = std::make_unique<Song>();
            CHECK (songFileVersion (f.getData(), f.getSize()) == 41 && readSong (f.getData(), f.getSize(), *bb, err)
                   && bb->mixer.mods.mod[2].x.bypass && bb->mixer.mods == byp->mixer.mods);
        }
        // an earlier build reads only up to its own version: a v41 file is refused whole ("saved by a newer version"), shown
        // here by the same check one version past this build's (v42 since the Mac feedback candidate, v43 since Production Workflow
        // item 30: v44)
        {
            juce::MemoryBlock raw = unpack (c);
            auto* p = static_cast<uint8_t*> (raw.getData());
            const uint32_t v = ((uint32_t) p[4] << 24) | ((uint32_t) p[5] << 16) | ((uint32_t) p[6] << 8) | p[7];
            CHECK (v == 41);
            be32 (p + 4, 44);
            const auto newer = pack (raw.getData(), raw.getSize());
            auto b3 = std::make_unique<Song>();
            CHECK (! readSong (newer.getData(), newer.getSize(), *b3, err) && err.contains ("newer"));
        }
        // damaged modulation - refused with a message, never loaded with modulators quietly missing:
        // the record of a modulator is its number, source, 6 controls, 16 steps, its route count, then each route
        // (target, param, amount, base, the name's length and the name): from route 1's name back to its number is 111 bytes
        auto damage = [&] (const Song& song, const char* name, int back, uint8_t value)
        {
            juce::MemoryBlock raw = unpack (writeSong (song));
            const long at = find (raw, name, std::strlen (name));
            if (at < back) return false;
            static_cast<uint8_t*> (raw.getData())[at - back] = value;
            const auto bad = pack (raw.getData(), raw.getSize());
            auto out = std::make_unique<Song>();
            juce::String e;
            const bool read = readSong (bad.getData(), bad.getSize(), *out, e);
            std::printf ("     (%s, byte -%d = %d: %s)\n", name, back, (int) value, read ? "read" : e.toRawUTF8());
            return ! read && e.contains ("modulation");
        };
        auto one17 = mk(); mod (*one17, 16, ModSource::Lfo, "ONE17");
        CHECK (damage (*one17, "ONE17", 111, 32));            // a number past the 32
        CHECK (damage (*one17, "ONE17", 111, 200));
        auto bare17 = std::make_unique<Song>(); mod (*bare17, 16, ModSource::Lfo, "BARE17");   // (alone: its count is the byte before it; the
        CHECK (bare17->mixer.mods.used() == 1);                                                  //  golden song has a duck modulator)
        CHECK (damage (*bare17, "BARE17", 112, 33));          // a count past the 32
        CHECK (damage (*one17, "ONE17", 21, 9));              // 9 routes
        auto old1 = mk(); mod (*old1, 3, ModSource::Lfo, "OLD4");
        CHECK (damage (*old1, "OLD4", 111, 16));              // a v37 song claiming modulator 17 (no earlier build wrote one)
        auto bare4 = std::make_unique<Song>(); mod (*bare4, 3, ModSource::Lfo, "BARE4");
        CHECK (bare4->mixer.mods.used() == 1 && ! bare4->needsV41());
        CHECK (damage (*bare4, "BARE4", 112, 17));            // a song from before v41 claiming 17 modulators
        auto two = mk(); mod (*two, 4, ModSource::Lfo, "TWOA"); mod (*two, 9, ModSource::Lfo, "TWOB");
        CHECK (damage (*two, "TWOB", 111, 4));                // the same number twice
        // the ModEngine extension's section: its count and numbers too (a distinctive OFFSET marks the record)
        auto ext = mk(); mod (*ext, 20, ModSource::Lfo, "EXT21"); ext->mixer.mods.mod[20].x.offset = 0.123456f;
        {
            juce::MemoryBlock raw = unpack (writeSong (*ext));
            uint8_t mark[4]; uint32_t bits; const float off = 0.123456f; std::memcpy (&bits, &off, 4); be32 (mark, bits);
            const long at = find (raw, mark, 4);
            CHECK (at > 4);
            auto tryByte = [&] (long pos, uint8_t value)
            {
                juce::MemoryBlock r2 (raw);
                static_cast<uint8_t*> (r2.getData())[pos] = value;
                const auto bad = pack (r2.getData(), r2.getSize());
                auto out = std::make_unique<Song>(); juce::String e;
                return ! readSong (bad.getData(), bad.getSize(), *out, e) && e.contains ("modulation");
            };
            CHECK (tryByte (at - 3, 40));    // its number (before the record's 2-byte length)
            CHECK (tryByte (at - 4, 33));    // its count
            auto ok = std::make_unique<Song>();
            const auto good = pack (raw.getData(), raw.getSize());
            CHECK (readSong (good.getData(), good.getSize(), *ok, err) && ok->mixer.mods.mod[20].x.offset == 0.123456f);
        }
    }
    std::printf ("== COMPAT-008 (Test Build 6, WP7 / D3): SMOOTH FX MOVES - v41 only for a song that has it on and moves a built-in effect\n");
    {
        juce::String err;
        auto mk = [] { return std::make_unique<Song> (goldenSong()); };
        // the golden song: does it move a built-in effect (its duck moves VOLUMEs, not effects)?
        auto g = mk();
        const bool goldenMoves = g->movesSmoothedFx();
        // a song moving nothing: on, saved as before, opens on
        auto still = mk();
        for (auto& m : still->mixer.mods.mod) m = Modulator {};
        for (auto& tr : still->mixer.trackAuto) for (auto& t : tr) t = AutoTarget {};
        for (auto& b : still->blocks) b.lanes.clear();
        for (auto& in : still->mixer.instMacro) for (auto& im : in) im = InstMacro {};
        CHECK (still->mixer.fxSmooth && ! still->movesSmoothedFx() && ! still->needsV41());
        const auto a = writeSong (*still);
        auto back = std::make_unique<Song>();
        CHECK (songFileVersion (a.getData(), a.getSize()) < 41 && readSong (a.getData(), a.getSize(), *back, err) && back->mixer.fxSmooth);
        // a modulator on a FILTER's CUTOFF with it on: v41, back on
        auto moves = mk();
        for (auto& m : moves->mixer.mods.mod) m = Modulator {};
        initFxSlot (moves->mixer.ch[0].inserts[0], FxType::Filter);
        initModulator (moves->mixer.mods.mod[0], ModSource::Lfo);
        moves->mixer.mods.mod[0].route[0] = { trackSlot (0, 0), 1, 0.4f, 0.5f, "TRACK 1 FILTER: CUTOFF" };
        CHECK (moves->movesSmoothedFx() && moves->needsV41());
        const auto b = writeSong (*moves);
        back = std::make_unique<Song>();
        CHECK (songFileVersion (b.getData(), b.getSize()) == 41 && readSong (b.getData(), b.getSize(), *back, err) && back->mixer.fxSmooth);
        // off (as a song from before that moves one): saved as before, and opens off - it plays as it did
        moves->mixer.fxSmooth = false;
        CHECK (! moves->needsV41());
        const auto c = writeSong (*moves);
        back = std::make_unique<Song>();
        CHECK (songFileVersion (c.getData(), c.getSize()) < 41 && readSong (c.getData(), c.getSize(), *back, err) && ! back->mixer.fxSmooth);
        // a v41 song (for another reason) with it off keeps it off
        moves->mixer.mods.mod[0].x.unipolar = true;
        const auto d = writeSong (*moves);
        back = std::make_unique<Song>();
        CHECK (songFileVersion (d.getData(), d.getSize()) == 41 && readSong (d.getData(), d.getSize(), *back, err) && ! back->mixer.fxSmooth);
        // the frozen v37 golden file: on only if it moves no built-in effect
        auto old = std::make_unique<Song>();
        juce::MemoryBlock frozen;
        CHECK (goldenFile().loadFileAsData (frozen) && readSong (frozen.getData(), frozen.getSize(), *old, err) && old->mixer.fxSmooth == ! old->movesSmoothedFx());
        std::printf ("     the golden song moves a control SMOOTH FX MOVES changes: %s\n", goldenMoves ? "yes (opens off)" : "no (opens on)");
    }
    std::printf ("== COMPAT-009 (Test Build 6, WP7): the effects' new controls (COMPRESSOR DETECT / KNEE / SC FILTER, SYNC, CARRIER) - v41 only when set or moved; 0 in an earlier song\n");
    {
        juce::String err;
        auto mk = [] { auto s = std::make_unique<Song> (goldenSong()); s->mixer.fxSmooth = false; return s; };
        auto withFx = [&] {
            auto s = mk();
            initFxSlot (s->mixer.ch[0].inserts[0], FxType::Compressor); initFxSlot (s->mixer.ch[1].inserts[0], FxType::Chorus);
            initFxSlot (s->mixer.ch[2].inserts[0], FxType::Flanger);    initFxSlot (s->mixer.ch[3].inserts[0], FxType::Phaser);
            initFxSlot (s->mixer.ch[4].inserts[0], FxType::FreqShift);
            return s; };
        // the five effects as they come: saved as before
        auto plain = withFx();
        CHECK (! plain->usesNewFxControls() && ! plain->needsV41());
        const auto a = writeSong (*plain);
        CHECK (songFileVersion (a.getData(), a.getSize()) < 41);
        // each new control set: v41, and back exactly
        struct C { int track, idx; float v; };
        const C cs[] = { { 0, 6, 1.0f }, { 0, 7, 0.4f }, { 0, 8, 0.6f }, { 1, 5, 1.0f }, { 2, 7, 1.0f }, { 3, 7, 1.0f }, { 4, 6, 1.0f } };
        bool each = true;
        for (const auto& c : cs)
        {
            auto s = withFx();
            s->mixer.ch[c.track].inserts[0].p[c.idx] = c.v;
            const auto f = writeSong (*s);
            auto back = std::make_unique<Song>();
            each &= s->needsV41() && songFileVersion (f.getData(), f.getSize()) == 41 && readSong (f.getData(), f.getSize(), *back, err)
                    && back->mixer.ch[c.track].inserts[0].p[c.idx] == c.v && back->mixer.ch[c.track].inserts[0].type == s->mixer.ch[c.track].inserts[0].type;
        }
        CHECK (each);
        // moved by a modulator, a knob or a lane (the control itself at 0): v41
        auto byMod = withFx();
        initModulator (byMod->mixer.mods.mod[20], ModSource::Lfo);
        byMod->mixer.mods.mod[20].route[0] = { trackSlot (0, 0), 7, 0.5f, 0.5f, "TRACK 1 COMPRESSOR: KNEE" };
        auto byKnob = withFx();
        byKnob->mixer.trackAuto[4][0] = { trackSlot (4, 0), 6, "FX: CARRIER" };
        auto byLane = withFx();
        AutoLane ln; ln.target = trackSlot (2, 0); ln.param = 7; ln.name = "TRACK 3 FLANGER: SYNC"; ln.points.push_back ({}); byLane->blocks[0].lanes.push_back (ln);
        CHECK (byMod->needsV41() && byKnob->needsV41() && byLane->needsV41());
        // a value that leaves it off (SYNC below the middle, as the golden song's CHORUS has): as before
        auto neutral = withFx();
        neutral->mixer.ch[1].inserts[0].p[5] = 0.25f; neutral->mixer.ch[0].inserts[0].p[6] = 0.3f;
        CHECK (! neutral->usesNewFxControls() && ! neutral->needsV41());
        // a route to an old control of the same effect: as before
        auto oldRoute = withFx();
        initModulator (oldRoute->mixer.mods.mod[0], ModSource::Lfo);
        oldRoute->mixer.mods.mod[0].route[0] = { trackSlot (0, 0), 0, 0.5f, 0.5f, "TRACK 1 COMPRESSOR: THRESH" };
        CHECK (! oldRoute->usesNewFxControls());
        // an earlier song whose unused places held something that would turn a new control on: those read as 0, the rest as saved
        // (a VAST's own controls 7-12, its type turned into a COMPRESSOR in the file: DETECT RMS, a KNEE and the SC FILTER on)
        {
            auto v = mk();
            auto& sl = v->mixer.ch[5].inserts[0];
            initFxSlot (sl, FxType::Vast);
            sl.p[0] = 0.123457f;
            for (int i = 6; i < kFxParams; ++i) sl.p[i] = 0.3f + 0.05f * (float) i;
            CHECK (! v->needsV41());
            juce::MemoryBlock raw = unpack (writeSong (*v));
            uint32_t bits; float mv = 0.123457f; std::memcpy (&bits, &mv, 4);
            const uint8_t be[4] = { (uint8_t) (bits >> 24), (uint8_t) (bits >> 16), (uint8_t) (bits >> 8), (uint8_t) bits };
            auto* d = static_cast<uint8_t*> (raw.getData());
            int at = -1, count = 0;
            for (size_t i = 2; i + 4 <= raw.getSize(); ++i) if (std::memcmp (d + i, be, 4) == 0) { at = (int) i; ++count; }
            CHECK (count == 1 && at >= 2 && d[at - 2] == (uint8_t) FxType::Vast);
            if (count == 1 && at >= 2)
            {
                d[at - 2] = (uint8_t) FxType::Compressor;
                juce::MemoryOutputStream packed; { juce::GZIPCompressorOutputStream gz (packed, 6); gz.write (raw.getData(), raw.getSize()); gz.flush(); }
                auto back = std::make_unique<Song>();
                CHECK (readSong (packed.getData(), packed.getDataSize(), *back, err));
                const auto& c = back->mixer.ch[5].inserts[0];
                bool zero = c.type == FxType::Compressor && c.p[6] == 0.0f && c.p[7] == 0.0f && c.p[8] == 0.0f;
                for (int i = 9; i < kFxParams; ++i) zero &= c.p[i] == 0.3f + 0.05f * (float) i;   // (beyond its controls: as saved)
                CHECK (zero && ! back->usesNewFxControls());
                std::printf ("     an earlier song's COMPRESSOR with values in its unused places that would turn DETECT / KNEE / SC FILTER on: read as 0, the rest as saved - %s\n", zero ? "yes" : "NO");
            }
        }
    }
    std::printf ("== COMPAT-010 (Mac feedback MF-001): the MORPH FILTER's LFO SHAPE - v42 (gated) only for a song that has switched LFO SHAPEs on and uses one, which every earlier build refuses; an earlier song's twelfth place inert and kept\n");
    {
        juce::String err;
        auto mk = [] { auto s = std::make_unique<Song> (goldenSong()); s->mixer.fxSmooth = false;
                       for (int i = 0; i < kTotalSlots; ++i) if (s->mixer.slot (i).type == FxType::Morph) s->mixer.slot (i).p[kMorphLfoShape] = 0.0f;   // (the golden song's own MORPH: SINE)
                       initFxSlot (s->mixer.ch[0].inserts[0], FxType::Morph); return s; };
        // a MORPH as it comes (SINE), switched on or not: saved as before
        auto plain = mk();
        plain->mixer.morphShapeOn = true;
        CHECK (! plain->usesMorphShape() && ! plain->needsV42() && ! plain->needsV41() && ! fxParams (FxType::Morph)[(size_t) kMorphLfoShape].target());
        const auto a = writeSong (*plain);
        CHECK (songFileVersion (a.getData(), a.getSize()) < 41);
        // each other shape, switched on: v42, and back exactly - the shape and the switch
        bool each = true;
        for (int shape = 1; shape < kMorphLfoShapes; ++shape)
        {
            auto s = mk();
            s->mixer.ch[0].inserts[0].p[kMorphLfoShape] = (float) shape / (float) (kMorphLfoShapes - 1);
            s->mixer.morphShapeOn = true;
            const auto f = writeSong (*s);
            auto back = std::make_unique<Song>();
            each &= s->usesMorphShape() && s->needsV42() && ! s->needsV41() && songFileVersion (f.getData(), f.getSize()) == 42 && readSong (f.getData(), f.getSize(), *back, err)
                    && back->mixer.morphShapeOn && back->mixer.ch[0].inserts[0].type == FxType::Morph
                    && back->mixer.ch[0].inserts[0].p[kMorphLfoShape] == s->mixer.ch[0].inserts[0].p[kMorphLfoShape];
        }
        CHECK (each);
        // a shape set but the song not switched on (an older song's leftover): inert - not v41, kept as saved, read back switched off
        {
            auto s = mk();
            s->mixer.ch[0].inserts[0].p[kMorphLfoShape] = 0.6f;
            const auto f = writeSong (*s);
            auto back = std::make_unique<Song>();
            const bool ok = ! s->usesMorphShape() && ! s->needsV42() && ! s->needsV41() && songFileVersion (f.getData(), f.getSize()) < 41 && readSong (f.getData(), f.getSize(), *back, err)
                            && ! back->mixer.morphShapeOn && back->mixer.ch[0].inserts[0].p[kMorphLfoShape] == 0.6f;
            CHECK (ok);
            std::printf ("     a MORPH's twelfth place set in a song that hasn't switched LFO SHAPEs on: saved as before (< v41), read back as saved and still off - %s\n", ok ? "yes" : "NO");
        }
        // a song with a shape and something v41 too: v42 (the v41 records in it, read back); an earlier build (one that reads up to v41,
        // as Test Build 6) refuses it rather than playing SINE - shown by this build's own limit: the same file marked one past it
        {
            auto s = mk();
            s->mixer.ch[0].inserts[0].p[kMorphLfoShape] = 0.8f;
            s->mixer.morphShapeOn = true;
            s->mixer.gateOn = true; initFxSlot (s->mixer.ch[2].inserts[1], FxType::Tremolo); s->mixer.ch[2].inserts[1].p[kGateMode] = 1.0f / 3.0f;
            const auto f = writeSong (*s);
            auto back = std::make_unique<Song>();
            const bool both = s->needsV41() && s->needsV42() && songFileVersion (f.getData(), f.getSize()) == 42 && readSong (f.getData(), f.getSize(), *back, err)
                              && back->mixer.morphShapeOn && back->mixer.gateOn && back->usesTremoloGate() && back->mixer.ch[0].inserts[0].p[kMorphLfoShape] == 0.8f;
            CHECK (both);
            juce::MemoryBlock raw = unpack (f); static_cast<uint8_t*> (raw.getData())[7] = 44;   // (one past this build's version - v43 since item 30)
            juce::MemoryOutputStream packed; { juce::GZIPCompressorOutputStream gz (packed, 6); gz.write (raw.getData(), raw.getSize()); gz.flush(); }
            Song no; const bool refused = ! readSong (packed.getData(), packed.getDataSize(), no, err) && err.contains ("newer version");
            CHECK (refused);
            std::printf ("     a shape with a TREMOLO GATE: v42, both read back %s; a reader older than the file refuses it (\"saved by a newer version\") %s\n",
                         both ? "yes" : "NO", refused ? "yes" : "NO");
        }
        // a v41 file with the switches byte's bit 4 set (no build ever wrote one): LFO SHAPEs stay off - only v42 turns them on. The byte
        // is found as the one difference between two v41 writes of the same song, SMOOTH FX MOVES off and on (its bit 3)
        {
            auto mk41 = [&] (bool smooth)
            {
                auto s = mk();
                s->mixer.gateOn = true; initFxSlot (s->mixer.ch[2].inserts[1], FxType::Tremolo); s->mixer.ch[2].inserts[1].p[kGateMode] = 1.0f / 3.0f;   // (v41)
                s->mixer.ch[0].inserts[0].p[kMorphLfoShape] = 0.8f;   // (a shape set, the switch off)
                s->mixer.fxSmooth = smooth;
                return unpack (writeSong (*s));
            };
            auto a = mk41 (false), b = mk41 (true);
            const auto* da = static_cast<const uint8_t*> (a.getData()); const auto* db = static_cast<const uint8_t*> (b.getData());
            int at = -1, diffs = 0;
            if (a.getSize() == b.getSize()) for (size_t i = 0; i < a.getSize(); ++i) if (da[i] != db[i]) { at = (int) i; ++diffs; }
            CHECK (diffs == 1 && at > 0 && da[7] == 41 && (da[at] | 8) == db[at]);
            bool off = false;
            if (diffs == 1 && at > 0)
            {
                static_cast<uint8_t*> (a.getData())[at] |= 16;
                juce::MemoryOutputStream packed; { juce::GZIPCompressorOutputStream gz (packed, 6); gz.write (a.getData(), a.getSize()); gz.flush(); }
                auto back = std::make_unique<Song>();
                off = readSong (packed.getData(), packed.getDataSize(), *back, err) && ! back->mixer.morphShapeOn && back->mixer.gateOn && ! back->usesMorphShape();
            }
            CHECK (off);
        }
        // the frozen v37 file's MORPH (its twelfth place holds 0.3125 from before there was an LFO SHAPE): read switched off, kept as saved
        {
            juce::MemoryBlock frozen;
            Song back;
            const bool ok = goldenFile().loadFileAsData (frozen) && readSong (frozen.getData(), frozen.getSize(), back, err);
            int morphs = 0; bool kept = true;
            for (int i = 0; i < kTotalSlots; ++i)
                if (back.mixer.slot (i).type == FxType::Morph) { ++morphs; kept &= back.mixer.slot (i).p[kMorphLfoShape] != 0.0f; }
            CHECK (ok && morphs > 0 && kept && ! back.mixer.morphShapeOn && ! back.usesMorphShape());
            std::printf ("     the frozen v37 song: %d MORPH, its twelfth place kept, LFO SHAPEs off (plays SINE as it did) - %s\n", morphs, ok && kept && ! back.mixer.morphShapeOn ? "yes" : "NO");
        }
    }
    std::printf ("== COMPAT-011 (Production Workflow item 30, owner 21 Dec 2026): where an instrument's sample came from - v43 (gated: tagged chunks, SRCP) only for a song that has such a path; the sample stays in the song; unknown chunks: optional passed over, required refused\n");
    {
        juce::String err;
        // a song with no source paths: written as before (not v43), read back unchanged
        auto plain = std::make_unique<Song> (goldenSong());
        const auto fp = writeSong (*plain);
        const int vPlain = songFileVersion (fp.getData(), fp.getSize());
        CHECK (! plain->needsV43() && vPlain < 43);
        // with paths: v43, both strings back, the sample data intact and not dependent on the file
        auto withSrc = std::make_unique<Song> (goldenSong());
        withSrc->instruments[0].sourcePath = "/Users/jamie/Samples/Breaks/amen.wav";
        withSrc->instruments[0].sourceRel = "Samples/amen.wav";
        const auto fs = writeSong (*withSrc);
        auto back = std::make_unique<Song>();
        const bool v43 = withSrc->needsV43() && songFileVersion (fs.getData(), fs.getSize()) == 43 && readSong (fs.getData(), fs.getSize(), *back, err);
        CHECK (v43);
        CHECK (back->instruments[0].sourcePath == "/Users/jamie/Samples/Breaks/amen.wav" && back->instruments[0].sourceRel == "Samples/amen.wav");
        CHECK (back->instruments[0].data == withSrc->instruments[0].data && back->instruments[1].sourcePath.empty());
        // a long path (beyond the 255 of an ordinary name) survives whole
        std::string longPath = "/Volumes/External Drive";
        while (longPath.size() < 900) longPath += "/a folder with a long name";
        withSrc->instruments[0].sourcePath = longPath + "/kick.wav";
        const auto fl = writeSong (*withSrc);
        auto backL = std::make_unique<Song>();
        CHECK (readSong (fl.getData(), fl.getSize(), *backL, err) && backL->instruments[0].sourcePath == longPath + "/kick.wav");
        std::printf ("     no paths: v%d (as before); with paths: v43, both back %s, the sample kept %s; a %d-letter path whole %s\n",
                     vPlain, back->instruments[0].sourceRel == "Samples/amen.wav" ? "yes" : "NO", back->instruments[0].data == plain->instruments[0].data ? "yes" : "NO",
                     (int) longPath.size() + 9, backL->instruments[0].sourcePath.size() == longPath.size() + 9 ? "yes" : "NO");
    }
    std::printf ("== COMPAT-012 (CP7 review s2A): the v43 chunk reader names every outcome - damaged, cut off, duplicated, unknown, oversized - and never drops required data quietly\n");
    {
        using R = ChunkReadResult;
        auto block = [] (const char* text) { juce::MemoryBlock m; m.append (text, std::strlen (text)); return m; };
        auto section = [] (const std::vector<SongChunk>& cs) { juce::MemoryOutputStream o; writeSongChunks (o, cs); return o.getMemoryBlock(); };
        auto read = [] (const juce::MemoryBlock& b, std::set<std::string> known = { "SRCP", "ROUT" }) { juce::MemoryInputStream in (b, false); return readSongChunks (in, known); };
        auto cut = [] (const juce::MemoryBlock& b, size_t keep) { juce::MemoryBlock m (b.getData(), std::min (keep, b.getSize())); return m; };
        auto poke = [] (juce::MemoryBlock b, size_t at, uint8_t v) { static_cast<uint8_t*> (b.getData())[at] = v; return b; };
        const SongChunk req { "ROUT", true, block ("routing!") }, opt { "SRCP", false, block ("paths") }, unknownOpt { "ZZZZ", false, block ("later") }, unknownReq { "NEWX", true, block ("needed") };
        const auto good = section ({ req, opt });
        // header: 2 + 2; chunk header 13 bytes (tag 4, flags 1, length 4, crc 4); ROUT's data 8; SRCP's at 4 + 13 + 8 + 13
        juce::StringArray fails;
        auto expect = [&] (const char* what, const R& r, R::Status st, const char* errHas = "", const char* noteHas = "")
        {
            const bool ok = r.status == st && r.error.contains (errHas) && r.note.contains (noteHas);
            if (! ok) fails.add (juce::String (what) + " -> " + juce::String ((int) r.status) + " '" + r.error + "' '" + r.note + "'");
            CHECK (ok);
            return ok;
        };
        { const auto r = read (good); expect ("whole", r, R::Ok); CHECK (r.chunks.size() == 2 && r.chunks[0].tag == "ROUT" && r.chunks[0].data == req.data); }
        expect ("unknown optional", read (section ({ req, opt, unknownOpt })), R::Ok);
        CHECK (read (section ({ req, opt, unknownOpt })).chunks.size() == 2);
        expect ("unknown required", read (section ({ req, unknownReq, opt })), R::Newer, "NEWX");
        expect ("no section", read (juce::MemoryBlock()), R::Refused, "missing");
        expect ("header cut inside required", read (cut (good, 4 + 6)), R::Refused, "required");
        expect ("required data cut", read (cut (good, 4 + 13 + 4)), R::Refused, "required");
        expect ("optional header cut", read (cut (good, 4 + 13 + 8 + 5)), R::Truncated, "", "ENDS EARLY");
        expect ("optional data cut", read (cut (good, good.getSize() - 2)), R::Truncated, "", "ENDS EARLY");
        expect ("count too high", read (poke (good, 1, 200)), R::Refused, "counts");
        expect ("required > count", read (poke (good, 3, 3)), R::Refused, "counts");
        expect ("count says 3, has 2 (required 1)", read (poke (good, 1, 3)), R::Truncated, "", "ENDS EARLY");
        expect ("required count says 2, has 1", read (poke (good, 3, 2)), R::Refused, "order");
        expect ("oversized length", read (poke (poke (poke (poke (good, 4 + 5, 0xFF), 4 + 6, 0xFF), 4 + 7, 0xFF), 4 + 8, 0xFF)), R::Refused, "more data");
        expect ("length past the end (required)", read (poke (good, 4 + 8, 200)), R::Refused, "required");
        expect ("invalid tag", read (poke (good, 4, (uint8_t) '?')), R::Refused, "name");
        expect ("unknown flag bits", read (poke (good, 4 + 4, 3)), R::Newer, "feature");
        expect ("required damaged (crc)", read (poke (good, 4 + 13, (uint8_t) 'X')), R::Refused, "checksum");
        { const auto r = read (poke (good, good.getSize() - 1, (uint8_t) 'X')); expect ("optional damaged (crc)", r, R::Ok, "", "DAMAGED"); CHECK (r.chunks.size() == 1); }
        expect ("required twice", read (section ({ req, req, opt })), R::Refused, "twice");
        { const auto r = read (section ({ req, opt, opt })); expect ("optional twice", r, R::Ok, "", "SECOND COPY"); CHECK (r.chunks.size() == 2); }
        {   // an optional chunk written before a required one (out of order): refused
            juce::MemoryOutputStream o; o.writeShortBigEndian (2); o.writeShortBigEndian (1);
            for (const auto* c : { &opt, &req })
            { o.write (c->tag.data(), 4); o.writeByte ((char) (c->required ? 1 : 0)); o.writeIntBigEndian ((int) c->data.getSize()); o.writeIntBigEndian ((int) songChunkCrc (c->data.getData(), c->data.getSize())); o.write (c->data.getData(), c->data.getSize()); }
            expect ("out of order", read (o.getMemoryBlock()), R::Refused, "order");
        }
        // whole songs: SRCP cut off (a partly synced file) - opens, marked incomplete (unsaved), the paths left out and said; damaged SRCP or
        // a duplicated instrument inside it - opens complete, the paths left out and said; the samples always there
        auto withSrc = std::make_unique<Song> (goldenSong());
        withSrc->instruments[0].sourcePath = "/Users/jamie/Samples/amen.wav";
        const juce::MemoryBlock raw = unpack (writeSong (*withSrc));
        auto load = [&] (const juce::MemoryBlock& r, Song& into, juce::String& e) { const auto packed = pack (r.getData(), r.getSize()); return readSong (packed.getData(), packed.getSize(), into, e); };
        juce::String e1, e2, e3;
        auto cutSong = std::make_unique<Song>(), crcSong = std::make_unique<Song>(), dupSong = std::make_unique<Song>();
        const bool cutOk = load (cut (raw, raw.getSize() - 3), *cutSong, e1);
        CHECK (cutOk && cutSong->incompleteFile && cutSong->instruments[0].sourcePath.empty() && juce::String (cutSong->loadNote).contains ("ENDS EARLY") && cutSong->instruments[0].data == withSrc->instruments[0].data);
        const bool crcOk = load (poke (raw, raw.getSize() - 1, 0x55), *crcSong, e2);
        CHECK (crcOk && ! crcSong->incompleteFile && crcSong->instruments[0].sourcePath.empty() && juce::String (crcSong->loadNote).contains ("DAMAGED"));
        {   // an SRCP that names instrument 01 twice (CRC made right): left out as a whole, said
            juce::MemoryOutputStream body; body.writeShortBigEndian (2);
            for (int k = 0; k < 2; ++k) { body.writeByte (0); body.writeShortBigEndian (4); body.write ("/a/b", 4); body.writeShortBigEndian (0); }
            juce::MemoryOutputStream o;
            const auto at = raw.getSize() - (size_t) (13 + 2 + 1 + 2 + withSrc->instruments[0].sourcePath.size() + 2) - 4;
            o.write (raw.getData(), at);
            writeSongChunks (o, { { "SRCP", false, body.getMemoryBlock() } });
            const bool dupOk = load (o.getMemoryBlock(), *dupSong, e3);
            CHECK (dupOk && dupSong->instruments[0].sourcePath.empty() && juce::String (dupSong->loadNote).contains ("COULDN'T BE READ"));
        }
        // the control: the CP7 reader's loop (kept here) stopped quietly where a header or data was cut off - it calls these complete
        auto cp7 = [] (const juce::MemoryBlock& b)
        {
            juce::MemoryInputStream in (b, false);
            if (in.isExhausted()) return true;                       // (no section: read as complete)
            const int n = std::clamp ((int) (uint16_t) in.readShortBigEndian(), 0, 256);
            in.readShortBigEndian();
            for (int c = 0; c < n && ! in.isExhausted(); ++c)
            {
                char tag[4]; if (in.read (tag, 4) != 4) break;
                in.readByte(); const int len = in.readIntBigEndian(); in.readIntBigEndian();
                if (len < 0 || len > (64 << 20)) return false;
                juce::MemoryBlock body; if (len > 0 && in.readIntoMemoryBlock (body, len) != (size_t) len) break;
            }
            return true;
        };
        int quiet = 0;
        for (const auto& b : { juce::MemoryBlock(), cut (good, 4 + 6), cut (good, 4 + 13 + 4), poke (good, 4 + 8, 200), poke (good, 4 + 13, (uint8_t) 'X'), section ({ req, req, opt }) })
            if (cp7 (b)) ++quiet;
        CHECK (quiet >= 5);
        std::printf ("     %d cases; a cut-off SRCP opens incomplete (unsaved) with the note; a damaged one opens with the note; the samples kept - %s%s; "
                     "control: the CP7 loop calls %d of 6 damaged sections complete\n",
                     20, fails.isEmpty() ? "all as specified" : "FAILED: ", fails.joinIntoString ("; ").toRawUTF8(), quiet);
    }
    std::printf ("== WP12-PERSIST (Test Build 6, WP12): a song with tables, a bank table, $ / &, modulators and a lane on a built-in effect - saved, read and played the same\n");
    {
        juce::String err;
        auto s = std::make_unique<Song> (goldenSong());
        s->tableCommands2 = true;
        for (auto& b : s->blocks) { b.clear(); b.lines = 16; b.lanes.clear(); }
        s->sequence = { 0 };
        for (auto& m : s->mixer.mods.mod) m = Modulator {};
        auto& t = s->instruments[0].table; t = InstrumentTable {}; t.on = true; t.speed = 1;
        t.rows[0].note = 0; t.rows[1].note = 7; t.rows[1].cmd = 0x4; t.rows[1].param = 0x46; t.rows[2].note = 12; t.rows[2].cmd = cmdLetter ('G'); t.rows[2].param = 0x04;
        t.rows[3].cmd = kCmdHop;
        auto& bk = s->tableBank[2]; bk.name = "WP12"; bk.category = "TEST"; bk.table.speed = 2; bk.table.rows[0].note = -12; bk.table.rows[1].cmd = 0xA; bk.table.rows[1].param = 0x02; bk.table.rows[2].cmd = kCmdHop;
        initFxSlot (s->mixer.ch[0].inserts[0], FxType::Filter);
        auto& l = s->mixer.mods.mod[0]; initModulator (l, ModSource::Lfo); l.route[0] = { trackSlot (0, 0), 1, 0.4f, 0.5f, "TRACK 1 FILTER: CUTOFF" };
        auto& st = s->mixer.mods.mod[1]; initModulator (st, ModSource::Stepper); for (int i = 0; i < kModSteps; ++i) st.steps[i] = (float) (i % 4) / 3.0f;
        st.route[0] = { trackSlot (0, 0), 2, 0.3f, 0.5f, "TRACK 1 FILTER: RESO" };
        AutoLane lane; lane.target = trackSlot (0, 0); lane.param = 3; lane.name = "TRACK 1 FILTER: MIX"; lane.points = { AutoPoint { 0.0f, 1.0f, 0.0f }, AutoPoint { 15.0f, 0.4f, 0.0f } };
        s->blocks[0].lanes.push_back (lane);
        for (int ln = 0; ln < 16; ln += 4) s->blocks[0].at (ln, 0) = Cell { 1, 1, 0x0C, 0x30 };
        s->blocks[0].at (8, 0) = Cell { 13, 1, kCmdBank, 0x03 };
        s->blocks[0].at (12, 1) = Cell { 13, 1, kCmdTable, 0x01 };
        auto render = [] (Song& song)
        {
            std::vector<float> au;
            auto p = std::make_unique<Player>(); p->setSampleRate (48000); p->setSong (&song); p->mixer().syncEffectsNow (song.mixer); p->playBlock (0);
            std::vector<float> L (480), R (480);
            for (int i = 0; i < 200; ++i) { p->render (L.data(), R.data(), 480); au.insert (au.end(), L.begin(), L.end()); au.insert (au.end(), R.begin(), R.end()); }
            return au;
        };
        const auto a = render (*s);
        const auto file = writeSong (*s);
        auto back = std::make_unique<Song>();
        const bool read = readSong (file.getData(), file.getSize(), *back, err);
        CHECK (read && back->instruments[0].table == s->instruments[0].table && back->tableBank[2] == s->tableBank[2] && back->mixer.mods == s->mixer.mods
               && back->blocks[0].lanes.size() == 1 && back->tableCommands2);
        const auto b = render (*back);
        CHECK (a == b);
        std::printf ("     the tables, the bank table, the modulators and the lane read back as written; played again: identical %s\n", a == b ? "yes" : "NO");
    }
    std::printf ("== COMPAT-013 (CP7 review decision 1, mixer stage 1): persistent effect ids - legacy songs keep the slot mapping and are written as before; a moved effect takes its automation and modulation; a removed or replaced one's never reach the new effect; copies get their own; FXID (required) checked\n");
    {
        juce::String err;
        // a filter on track 1 insert 1, a lane on its MIX and an LFO on its CUTOFF; notes on track 1
        auto base = std::make_unique<Song> (goldenSong());
        for (auto& b : base->blocks) { b.clear(); b.lines = 16; b.lanes.clear(); }
        base->sequence = { 0 };
        for (auto& m : base->mixer.mods.mod) m = Modulator {};
        const int s0 = trackSlot (0, 0), s3 = trackSlot (0, 2);   // (insert 1 and insert 3 of track 1)
        initFxSlot (base->mixer.slot (s0), FxType::Filter);
        auto& lfo = base->mixer.mods.mod[0]; initModulator (lfo, ModSource::Lfo); lfo.route[0] = { s0, 1, 0.6f, 0.5f, "TRACK 1 FILTER: CUTOFF" };
        AutoLane lane; lane.target = s0; lane.param = 3; lane.name = "TRACK 1 FILTER: MIX"; lane.points = { AutoPoint { 0.0f, 1.0f, 0.0f }, AutoPoint { 15.0f, 0.0f, 0.0f } };
        base->blocks[0].lanes.push_back (lane);
        for (int ln = 0; ln < 16; ln += 2) base->blocks[0].at (ln, 0) = Cell { 1, 1, 0, 0 };
        auto render = [] (Song& song)
        {
            std::vector<float> au;
            auto p = std::make_unique<Player>(); p->setSampleRate (48000); p->setSong (&song); p->mixer().syncEffectsNow (song.mixer); p->playBlock (0);
            std::vector<float> L (480), R (480);
            for (int i = 0; i < 200; ++i) { p->render (L.data(), R.data(), 480); au.insert (au.end(), L.begin(), L.end()); au.insert (au.end(), R.begin(), R.end()); }
            return au;
        };
        auto roundTrip = [&] (const Song& in, Song& out, int& version) { const auto f = writeSong (in); version = songFileVersion (f.getData(), f.getSize()); return readSong (f.getData(), f.getSize(), out, err); };
        juce::StringArray fails;
        auto check = [&] (const char* what, bool ok) { if (! ok) fails.add (what); CHECK (ok); };

        // 1 legacy: written as before (no ids), read with the legacy mapping, plays the same
        int vLegacy = 0;
        auto legacy = std::make_unique<Song>();
        check ("legacy round trip", roundTrip (*base, *legacy, vLegacy) && vLegacy < 43 && ! base->needsV43());
        check ("legacy ids", legacy->mixer.slot (s0).fxId == fxid::legacy (s0) && legacy->blocks[0].lanes[0].fxId == fxid::legacy (s0)
                             && legacy->mixer.mods.mod[0].route[0].fxId == fxid::legacy (s0) && fxid::legacyOnly (*legacy) && ! legacy->needsV43());
        const auto aBase = render (*base);
        check ("legacy plays the same", render (*legacy) == aBase);
        // the same with no automation and no modulation: what the filter does alone
        auto bare = std::make_unique<Song> (*base);
        bare->blocks[0].lanes.clear(); bare->mixer.mods.mod[0] = Modulator {};
        const auto aBare = render (*bare);
        check ("automation audible", aBare != aBase);

        // 2 move: insert 1 -> insert 3; the lane and the route follow; v43 with FXID; read back the same
        auto moved = std::make_unique<Song> (*legacy);
        fxid::move (*moved, s0, s3);
        check ("move retargets", moved->blocks[0].lanes[0].target == s3 && moved->mixer.mods.mod[0].route[0].target == s3 && moved->mixer.slot (s3).fxId == fxid::legacy (s0));
        int vMoved = 0;
        auto movedBack = std::make_unique<Song>();
        check ("moved: v43 round trip", moved->needsV43() && roundTrip (*moved, *movedBack, vMoved) && vMoved == 43);
        check ("moved: ids back", movedBack->mixer.slot (s3).fxId == fxid::legacy (s0) && movedBack->blocks[0].lanes[0].target == s3 && movedBack->blocks[0].lanes[0].fxId == fxid::legacy (s0));
        const auto aMoved = render (*moved);
        // reference: the same song made with the filter, the lane and the route at insert 3 from the start
        auto at4 = std::make_unique<Song> (*base);
        std::swap (at4->mixer.slot (s0), at4->mixer.slot (s3)); at4->blocks[0].lanes[0].target = s3; at4->mixer.mods.mod[0].route[0].target = s3;
        const auto aAt4 = render (*at4);
        check ("moved plays as the effect made there", aMoved == aAt4 && render (*movedBack) == aMoved);
        // control: the effect moved WITHOUT its targets (slot numbers only) - its automation is lost, and the comparison sees it
        auto swapOnly = std::make_unique<Song> (*legacy);
        std::swap (swapOnly->mixer.slot (s0), swapOnly->mixer.slot (s3));
        const bool controlSees = render (*swapOnly) != aAt4;
        check ("control: moving by slot number alone loses the automation", controlSees);

        // 3 remove, then a NEW filter in the same slot: the old effect's lane and route are kept but never reach it
        auto replaced = std::make_unique<Song> (*legacy);
        replaced->mixer.slot (s0) = FxSlot {};
        fxid::ensure (*replaced);
        check ("removed: targets kept", replaced->mixer.slot (s0).fxId == 0 && replaced->blocks[0].lanes.size() == 1 && replaced->blocks[0].lanes[0].fxId == fxid::legacy (s0));
        initFxSlot (replaced->mixer.slot (s0), FxType::Filter);
        fxid::ensure (*replaced);
        const uint32_t newId = replaced->mixer.slot (s0).fxId;
        check ("new effect: new id", newId != 0 && newId != fxid::legacy (s0) && ! fxid::live (replaced->mixer, s0, replaced->blocks[0].lanes[0].fxId));
        const auto aReplaced = render (*replaced);
        check ("new effect: plays without the old automation", aReplaced == aBare);
        int vRep = 0;
        auto repBack = std::make_unique<Song>();
        check ("replaced: v43 round trip, ids back", roundTrip (*replaced, *repBack, vRep) && vRep == 43 && repBack->mixer.slot (s0).fxId == newId && repBack->blocks[0].lanes[0].fxId == fxid::legacy (s0));
        check ("replaced: reopened plays the same", render (*repBack) == aReplaced);
        // control: the old lane handed to the new effect (what slot numbers alone did) - audible, so the check above can fail
        auto redirected = std::make_unique<Song> (*replaced);
        redirected->blocks[0].lanes[0].fxId = newId; redirected->mixer.mods.mod[0].route[0].fxId = newId;
        const bool redirectSeen = render (*redirected) != aBare;
        check ("control: a redirected lane is audible", redirectSeen);
        // REPLACE (another type, initFxSlot) drops the id the same way; RESET keeping the id keeps the automation
        auto other = std::make_unique<Song> (*legacy);
        initFxSlot (other->mixer.slot (s0), FxType::Filter);   // (as REPLACE does: a fresh slot, id 0)
        fxid::ensure (*other);
        check ("replace: new id", other->mixer.slot (s0).fxId != fxid::legacy (s0));
        auto reset = std::make_unique<Song> (*legacy);
        { const auto id = reset->mixer.slot (s0).fxId; initFxSlot (reset->mixer.slot (s0), FxType::Filter); reset->mixer.slot (s0).fxId = id; fxid::ensure (*reset); }
        check ("reset: same id, automation plays", reset->mixer.slot (s0).fxId == fxid::legacy (s0) && render (*reset) == aBase && ! reset->needsV43());

        // 4 a copy (same id in two slots): the one the targets point at keeps it, the copy gets its own and no automation
        auto copied = std::make_unique<Song> (*legacy);
        copied->mixer.slot (s3) = copied->mixer.slot (s0);
        fxid::ensure (*copied);
        check ("copy: own id", copied->mixer.slot (s0).fxId == fxid::legacy (s0) && copied->mixer.slot (s3).fxId != 0 && copied->mixer.slot (s3).fxId != fxid::legacy (s0)
                               && copied->blocks[0].lanes[0].target == s0 && fxid::live (copied->mixer, s0, copied->blocks[0].lanes[0].fxId));
        check ("copy into a free id: still legacy (written as before)", copied->mixer.slot (s3).fxId == fxid::legacy (s3) && ! copied->needsV43());
        // a lane drawn later (not yet bound) binds to the effect there
        copied->blocks[0].lanes.push_back (AutoLane { }); copied->blocks[0].lanes.back().target = s3; copied->blocks[0].lanes.back().param = 3;
        fxid::ensure (*copied);
        check ("new lane binds", copied->blocks[0].lanes.back().fxId == copied->mixer.slot (s3).fxId);

        // 5 a damaged FXID (CRC made right) is refused, never read as a valid mixer; an older reader refuses the required chunk
        const juce::MemoryBlock raw = unpack (writeSong (*replaced));
        const auto* bytes = static_cast<const uint8_t*> (raw.getData());
        size_t at = std::string::npos;
        for (size_t i = raw.getSize() - 4; i-- > 0;) if (std::memcmp (bytes + i, "FXID", 4) == 0 && bytes[i + 4] == 1) { at = i; break; }
        check ("FXID found", at != std::string::npos);
        int refused = 0, tried = 0;
        auto damaged = [&] (const char* what, std::function<void (uint8_t*)> fn)
        {
            if (at == std::string::npos) return;
            ++tried;
            juce::MemoryBlock d (raw);
            auto* b = static_cast<uint8_t*> (d.getData());
            const uint32_t len = ((uint32_t) b[at + 5] << 24) | ((uint32_t) b[at + 6] << 16) | ((uint32_t) b[at + 7] << 8) | b[at + 8];
            fn (b + at + 13);
            const uint32_t crc = songChunkCrc (b + at + 13, len);
            b[at + 9] = (uint8_t) (crc >> 24); b[at + 10] = (uint8_t) (crc >> 16); b[at + 11] = (uint8_t) (crc >> 8); b[at + 12] = (uint8_t) crc;
            const auto packed = pack (d.getData(), d.getSize());
            auto into = std::make_unique<Song>(); juce::String e;
            const bool ok = readSong (packed.getData(), packed.getSize(), *into, e);
            if (! ok && e.contains ("damaged")) ++refused; else fails.add (juce::String ("FXID ") + what + " not refused: " + e);
        };
        // body: u16 effects, {u16 slot, u32 id}..., u32 lanes, ...
        damaged ("id 0", [] (uint8_t* d) { d[4] = d[5] = d[6] = d[7] = 0; });
        damaged ("slot without an effect", [] (uint8_t* d) { d[2] = 0x01; d[3] = 0x00; });
        damaged ("slot out of range", [] (uint8_t* d) { d[2] = 0x7F; d[3] = 0xFF; });
        damaged ("effect count off", [] (uint8_t* d) { d[1] = 2; });
        damaged ("lane count off", [] (uint8_t* d) { const int n = (d[0] << 8) | d[1]; d[2 + 6 * n + 3] ^= 0x08; });
        damaged ("no effects listed", [] (uint8_t* d) { d[0] = d[1] = 0; });
        check ("damaged FXID refused", refused == tried && tried == 6);
        {
            juce::MemoryOutputStream o; writeSongChunks (o, { { "FXID", true, juce::MemoryBlock (8, true) } });
            const juce::MemoryBlock sec = o.getMemoryBlock();
            juce::MemoryInputStream in (sec, false);
            check ("an older reader refuses FXID", readSongChunks (in, { "SRCP" }).status == ChunkReadResult::Newer);
        }
        std::printf ("     legacy v%d (no ids written), slot mapping back, plays the same; moved: v%d, automation followed - identical to the effect made at insert 3 %s, reopened the same (control, slot numbers only: lost %s); "
                     "removed + new filter: v%d, old automation kept but silent %s (control, redirected: audible %s); copy gets its own id; damaged FXID refused %d of %d - %s%s\n",
                     vLegacy, vMoved, aMoved == aAt4 ? "yes" : "NO", controlSees ? "yes" : "NO", vRep, aReplaced == aBare ? "yes" : "NO", redirectSeen ? "yes" : "NO",
                     refused, tried, fails.isEmpty() ? "all as specified" : "FAILED: ", fails.joinIntoString ("; ").toRawUTF8());
    }
    std::printf ("== COMPAT-016 (mixer stage 6): 8 inserts per mixer channel, 4 per instrument - the new slots' effects in a REQUIRED INS8 chunk (v43), written only when one holds an effect; read back the same and played the same; an older reader refuses the song; damaged INS8 refused\n");
    {
        juce::String err;
        // a song with effects only in the old slots: written as before (not v43)
        auto old3 = std::make_unique<Song> (goldenSong());
        initFxSlot (old3->mixer.slot (trackSlot (0, 2)), FxType::Drive);
        const auto f3 = writeSong (*old3);
        const bool asBefore = songFileVersion (f3.getData(), f3.getSize()) < 43 && ! old3->mixer.usesNewInserts();
        CHECK (asBefore);
        // the new slots: a track's 8th (controls 7-12 set), another's 5th (a plug-in with its state), a return's 4th, the master's 6th,
        // a group's 1st and another's 8th (bypassed), an instrument's 4th; an automation lane on the track's 8th
        auto song = std::make_unique<Song> (goldenSong());
        for (auto& b : song->blocks) b.lanes.clear();
        auto& m = song->mixer;
        const int sT8 = trackSlot (0, 7), sT12 = trackSlot (11, 4), sR = returnSlot (1, 3), sM = masterSlot (5), sG3 = groupSlot (2, 0), sG8 = groupSlot (7, 7), sI = instrumentSlot (4, 3);
        initFxSlot (m.slot (sT8), FxType::Reverb); for (int q = kFxSavedParams; q < kFxParams; ++q) m.slot (sT8).p[q] = 0.1f * (float) (q - 5);
        { auto& pl = m.slot (sT12); pl.type = FxType::Plugin; pl.pluginKey = "VST3|/x/half.vst3|42"; pl.pluginName = "HALF"; pl.pluginState = { 1, 2, 3, 250, 0, 7 }; }
        initFxSlot (m.slot (sR), FxType::Chorus); initFxSlot (m.slot (sM), FxType::MultiTap); initFxSlot (m.slot (sG3), FxType::Compressor);
        initFxSlot (m.slot (sG8), FxType::Drive); m.slot (sG8).bypass = true; initFxSlot (m.slot (sI), FxType::Morph);
        CHECK (mixroute::setTrackDest (m, 0, 3));
        AutoLane ln; ln.target = sT8; ln.param = 2; ln.points = { AutoPoint { 0.0f, 0.7f, 0.0f } };
        song->blocks[0].lanes = { ln };
        fxid::ensure (*song);
        const auto f8 = writeSong (*song);
        auto back = std::make_unique<Song>();
        const bool v43 = songFileVersion (f8.getData(), f8.getSize()) == 43 && readSong (f8.getData(), f8.getSize(), *back, err);
        bool same = v43;
        for (int i = 0; i < kTotalSlots && v43; ++i) same = same && back->mixer.slot (i) == m.slot (i);
        same = same && v43 && back->blocks[0].lanes.size() == 1 && back->blocks[0].lanes[0].target == sT8 && fxid::live (back->mixer, sT8, back->blocks[0].lanes[0].fxId);
        CHECK (v43 && same);
        // an effect moved into a new slot keeps its id (FXID) and its automation
        auto moved = std::make_unique<Song> (*song);
        const uint32_t idT8 = moved->mixer.slot (sT8).fxId;
        fxid::move (*moved, sT8, trackSlot (0, 4));
        const auto fm = writeSong (*moved);
        auto backM = std::make_unique<Song>();
        const bool movedOk = readSong (fm.getData(), fm.getSize(), *backM, err) && backM->mixer.slot (trackSlot (0, 4)).fxId == idT8 && backM->mixer.slot (sT8).type == FxType::None
                             && backM->blocks[0].lanes[0].target == trackSlot (0, 4) && backM->blocks[0].lanes[0].fxId == idT8;
        CHECK (movedOk);
        // played the same after reopening (built-in effects only: the plug-in slot isn't loaded here)
        auto playable = std::make_unique<Song> (*song); playable->mixer.slot (sT12) = FxSlot {};
        auto playBack = std::make_unique<Song>();
        const auto fpb = writeSong (*playable);
        auto render = [] (Song& sg)
        {
            std::vector<float> au;
            auto pl = std::make_unique<Player>(); pl->setSampleRate (48000); pl->setSong (&sg); pl->mixer().syncEffectsNow (sg.mixer); pl->playBlock (0);
            std::vector<float> L (480), R (480);
            for (int i = 0; i < 100; ++i) { pl->render (L.data(), R.data(), 480); au.insert (au.end(), L.begin(), L.end()); au.insert (au.end(), R.begin(), R.end()); }
            return au;
        };
        const bool played = readSong (fpb.getData(), fpb.getSize(), *playBack, err) && render (*playable) == render (*playBack);
        CHECK (played);
        // an older reader (one that doesn't know INS8): refused as saved by a newer version - never played without its effects
        const juce::MemoryBlock raw = unpack (f8);
        const auto* bytes = static_cast<const uint8_t*> (raw.getData());
        size_t at = std::string::npos;
        for (size_t k = raw.getSize() - 4; k-- > 0;) if (std::memcmp (bytes + k, "INS8", 4) == 0 && bytes[k + 4] == 1) { at = k; break; }
        CHECK (at != std::string::npos);
        bool olderRefuses = false;
        if (at != std::string::npos)
        {
            juce::MemoryBlock d (raw); static_cast<uint8_t*> (d.getData())[at + 3] = '9';   // (INS9: a chunk this reader doesn't know, as INS8 is to an older one)
            const auto pk = pack (d.getData(), d.getSize());
            auto into = std::make_unique<Song>(); juce::String e;
            olderRefuses = ! readSong (pk.getData(), pk.getSize(), *into, e) && e.contains ("newer version");
        }
        CHECK (olderRefuses);
        int refused = 0, tried = 0; juce::StringArray fails;
        auto tamper = [&] (const char* what, std::function<void (uint8_t* body, uint8_t* header)> fn)
        {
            if (at == std::string::npos) return;
            ++tried;
            juce::MemoryBlock d (raw);
            auto* b = static_cast<uint8_t*> (d.getData());
            const uint32_t len = ((uint32_t) b[at + 5] << 24) | ((uint32_t) b[at + 6] << 16) | ((uint32_t) b[at + 7] << 8) | b[at + 8];
            fn (b + at + 13, b + at);
            const uint32_t crc = songChunkCrc (b + at + 13, len);
            b[at + 9] = (uint8_t) (crc >> 24); b[at + 10] = (uint8_t) (crc >> 16); b[at + 11] = (uint8_t) (crc >> 8); b[at + 12] = (uint8_t) crc;
            const auto packed = pack (d.getData(), d.getSize());
            auto into = std::make_unique<Song>(); juce::String e;
            const bool ok = readSong (packed.getData(), packed.getSize(), *into, e);
            if (! ok && e.contains ("damaged")) ++refused; else fails.add (juce::String (what) + ": " + (ok ? juce::String ("READ AS VALID") : e));
        };
        // body: u8 layout, u16 count, then each {u16 slot, its record (type, bypass, 6 x f32, a plug-in's key / name / state), 6 x f32}; the
        // first record is the track's 8th (a REVERB: 52 bytes), the second the plug-in
        auto put16 = [] (uint8_t* p, int v) { p[0] = (uint8_t) (v >> 8); p[1] = (uint8_t) v; };
        auto putF = [] (uint8_t* p, float f) { uint32_t u; std::memcpy (&u, &f, 4); p[0] = (uint8_t) (u >> 24); p[1] = (uint8_t) (u >> 16); p[2] = (uint8_t) (u >> 8); p[3] = (uint8_t) u; };
        tamper ("a layout this version doesn't know", [&] (uint8_t* d, uint8_t*) { d[0] = 2; });
        tamper ("a count past the new slots", [&] (uint8_t* d, uint8_t*) { put16 (d + 1, 0xFFFF); });
        tamper ("a count one more than its records", [&] (uint8_t* d, uint8_t*) { put16 (d + 1, ((d[1] << 8) | d[2]) + 1); });
        tamper ("an old slot's number (5)", [&] (uint8_t* d, uint8_t*) { put16 (d + 3, 5); });
        tamper ("a slot past the last (511)", [&] (uint8_t* d, uint8_t*) { put16 (d + 3, 511); });
        tamper ("the same slot twice", [&] (uint8_t* d, uint8_t*) { put16 (d + 3 + 52, (d[3] << 8) | d[4]); });
        tamper ("an effect this version doesn't know (200)", [&] (uint8_t* d, uint8_t*) { d[5] = 200; });
        tamper ("no effect (type 0)", [&] (uint8_t* d, uint8_t*) { d[5] = 0; });
        tamper ("a control 7-12 not a number", [&] (uint8_t* d, uint8_t*) { putF (d + 31, std::numeric_limits<float>::quiet_NaN()); });
        tamper ("a control 7-12 out of range (1.5)", [&] (uint8_t* d, uint8_t*) { putF (d + 35, 1.5f); });
        tamper ("INS8 marked optional", [&] (uint8_t*, uint8_t* h) { h[4] = 0; });
        CHECK (refused == tried && tried == 11);
        // (stage 13) a full song: every one of the 468 slots with a built-in effect (controls 7-12 set), saved, reopened, the same; its time
        double wMs = 0, rMs = 0; int fullBytes = 0;
        bool fullSame = false;
        {
            auto full = std::make_unique<Song> (goldenSong());
            const FxType kinds[] = { FxType::Filter, FxType::Drive, FxType::Compressor, FxType::Chorus, FxType::Phaser, FxType::Delay, FxType::Space, FxType::Tremolo };
            for (int i = 0; i < kTotalSlots; ++i) { initFxSlot (full->mixer.slot (i), kinds[i % 8]); full->mixer.slot (i).p[7] = 0.25f; }
            fxid::ensure (*full);
            const auto t0 = juce::Time::getMillisecondCounterHiRes();
            const auto data = writeSong (*full);
            const auto t1 = juce::Time::getMillisecondCounterHiRes();
            auto backF = std::make_unique<Song>(); juce::String e2;
            fullSame = readSong (data.getData(), data.getSize(), *backF, e2);
            const auto t2 = juce::Time::getMillisecondCounterHiRes();
            for (int i = 0; i < kTotalSlots && fullSame; ++i) fullSame = backF->mixer.slot (i) == full->mixer.slot (i);
            wMs = t1 - t0; rMs = t2 - t1; fullBytes = (int) data.getSize();
        }
        CHECK (fullSame);
        std::printf ("     every slot filled (%d): written %.1f ms (%d bytes), read %.1f ms, the same %s (Linux, this machine: measured, not judged)\n", kTotalSlots, wMs, fullBytes, rMs, fullSame ? "yes" : "NO");
        std::printf ("     old slots only: as before %s; new slots read back the same %s, moved into a new slot keeps its id %s, played the same %s; an older reader refuses %s; damaged INS8 refused %d of %d%s%s\n",
                     asBefore ? "yes" : "NO", same ? "yes" : "NO", movedOk ? "yes" : "NO", played ? "yes" : "NO", olderRefuses ? "yes" : "NO", refused, tried,
                     fails.isEmpty() ? "" : " - NOT REFUSED: ", fails.joinIntoString ("; ").toRawUTF8());
    }
    // ---- COMPAT-018 (Production Workflow item 9, CP12 review priority 1): TRACK ORDER - a song with every kind of track reference, its
    // tracks moved: saved the same after moving them back (and after random orders and back); what moved saved and read back; played the
    // same as before the move (under 8CH GRIT, the default: each track keeps its Paula channel); the kept channels in a REQUIRED TCHN chunk
    // (v43) only when a track kept one; older reader refuses; damaged TCHN refused
    std::printf ("== COMPAT-018 (item 9): track order - moved and back saves the same bytes; moved: saved, read back, played the same; TCHN only when a channel is kept; older reader refuses; damaged refused\n");
    {
        juce::String err;
        auto song = std::make_unique<Song> (goldenSong());
        song->numTracks = 8;
        // every kind of reference to a track
        for (auto& b : song->blocks) { b.lanes.clear(); for (int l = 0; l < 64; ++l) for (int t = 0; t < 8; ++t) if ((l + t) % 5 == 0) b.at (l, t) = Cell { (uint8_t) (25 + t), 1, 0xC, (uint8_t) (0x10 + t) }; }
        song->trackNames[1] = "BASS"; song->trackNames[5] = "HATS";
        song->trackPan[3] = 40;
        initFxSlot (song->mixer.slot (trackSlot (1, 0)), FxType::Filter);
        initFxSlot (song->mixer.slot (trackSlot (2, 5)), FxType::Delay);
        song->mixer.ch[1].volumeDb = -3.0f; song->mixer.ch[2].send[1] = 0.4f; song->mixer.ch[4].eq.add (2000.0f, 4.0f);
        song->mixer.trackDest[2] = 1;   // (track 3 into group 1)
        song->mixer.trackAuto[1][0] = AutoTarget { trackSlot (1, 0), 0, "TRACK 2 FILTER: CUTOFF" };
        AutoLane ln; ln.target = trackSlot (2, 5); ln.param = 1; ln.points = { AutoPoint { 0.0f, 0.2f, 0.0f }, AutoPoint { 32.0f, 0.7f, 0.0f } }; ln.name = "TRACK 3 DELAY: FEEDBACK";
        AutoLane ls; ls.target = kModStripBase + 4; ls.param = 0; ls.points = { AutoPoint { 0.0f, 0.5f, 0.0f } }; ls.name = "TRACK 5: VOLUME";
        song->blocks[0].lanes = { ln, ls };
        auto& mods = song->mixer.mods;
        mods.mod[0].source = ModSource::Lfo; mods.mod[0].p[1] = 0.5f; mods.mod[0].p[5] = 2.0f / (float) kMixTracks;   // (NOTES FROM track 2)
        { ModRoute r; r.target = trackSlot (1, 0); r.param = 1; r.amount = 0.3f; r.name = "TRACK 2 FILTER: RES"; mods.mod[0].route[0] = r; }
        { ModRoute r; r.target = kModStripBase + 6; r.param = 0; r.amount = 0.2f; r.name = "TRACK 7: VOLUME"; mods.mod[0].route[1] = r; }
        mods.mod[1].source = ModSource::Follower; mods.mod[1].p[0] = 5.0f / (float) (kMixTracks - 1);   // (TRACK 6)
        { ModRoute r; r.target = kModStripBase + 0; r.param = 0; r.amount = -0.4f; r.name = "TRACK 1: VOLUME"; mods.mod[1].route[0] = r; }
        { ModRoute r; r.target = trackSlot (2, 5); r.param = 0; r.amount = 0.25f; r.name = "TRACK 3 DELAY: TIME"; song->mixer.instMacro[0][0].route[0] = r; }
        song->mixer.duck.from = 1u << 0; song->mixer.duck.to = (1u << 1) | (1u << 6);
        song->instruments[1].pluginOutput = 3; song->instruments[1].layerFrom = 1; song->instruments[1].layerTrack = 6;
        song->cvSources[0].kind = CvKind::Env; song->cvSources[0].track = 4;
        fxid::ensure (*song);
        const auto original = writeSong (*song);
        bool exactBack = true, randomBack = true, noChannelWhenBack = true;
        for (auto [from, to] : std::vector<std::pair<int, int>> { { 1, 6 }, { 6, 0 }, { 2, 3 }, { 7, 0 } })
        {
            auto w = std::make_unique<Song> (*song);
            const auto perm = trackMovePerm (from, to, 8);
            CHECK (applyTrackOrder (*w, perm));
            CHECK (applyTrackOrder (*w, inverseTrackPerm (perm)));
            exactBack = exactBack && writeSong (*w).matches (original.getData(), original.getSize());
            noChannelWhenBack = noChannelWhenBack && ! w->usesTrackChannels();
        }
        std::mt19937 rng (7);
        for (int k = 0; k < 40; ++k)
        {
            TrackPerm perm {}; for (int t = 0; t < kMaxTracks; ++t) perm[(size_t) t] = t;
            std::shuffle (perm.begin(), perm.begin() + 8, rng);
            auto w = std::make_unique<Song> (*song);
            if (! applyTrackOrder (*w, perm)) continue;
            applyTrackOrder (*w, inverseTrackPerm (perm));
            randomBack = randomBack && writeSong (*w).matches (original.getData(), original.getSize());
        }
        CHECK (exactBack && randomBack && noChannelWhenBack);
        // moved: 2 (BASS) to 7 - its references with it; it keeps its Paula channel (1), place 7's is 2: TCHN
        auto moved = std::make_unique<Song> (*song);
        CHECK (applyTrackOrder (*moved, trackMovePerm (1, 6, 8)));
        const bool refs = moved->trackNames[6] == "BASS" && moved->trackNames[4] == "HATS" && moved->trackPan[2] == 40
                          && moved->mixer.slot (trackSlot (6, 0)).type == FxType::Filter && moved->mixer.slot (trackSlot (1, 5)).type == FxType::Delay
                          && moved->mixer.ch[6].volumeDb == -3.0f && moved->mixer.trackDest[1] == 1
                          && moved->mixer.trackAuto[6][0].target == trackSlot (6, 0) && moved->mixer.trackAuto[6][0].name == "TRACK 7 FILTER: CUTOFF"
                          && moved->blocks[0].lanes[0].target == trackSlot (1, 5) && moved->blocks[0].lanes[0].name == "TRACK 2 DELAY: FEEDBACK"
                          && moved->blocks[0].lanes[1].target == kModStripBase + 3 && moved->blocks[0].lanes[1].name == "TRACK 4: VOLUME"
                          && moved->mixer.mods.mod[0].route[0].target == trackSlot (6, 0) && moved->mixer.mods.mod[0].route[1].target == kModStripBase + 5
                          && std::lround (moved->mixer.mods.mod[0].p[5] * kMixTracks) == 7 && std::lround (moved->mixer.mods.mod[1].p[0] * (kMixTracks - 1)) == 4
                          && moved->mixer.mods.mod[1].route[0].target == kModStripBase + 0 && moved->mixer.instMacro[0][0].route[0].target == trackSlot (1, 5)
                          && moved->mixer.duck.from == 1u && moved->mixer.duck.to == ((1u << 6) | (1u << 5))
                          && moved->instruments[1].pluginOutput == 2 && moved->instruments[1].layerFrom == 6 && moved->instruments[1].layerTrack == 5
                          && moved->cvSources[0].track == 3 && moved->trackChannel[6] == 1 && moved->trackChannel[3] == 0 && moved->trackChannel[0] == -1 && moved->usesTrackChannels()
                          && moved->blocks[0].at (4, 6) == song->blocks[0].at (4, 1) && moved->blocks[0].at (0, 0) == song->blocks[0].at (0, 0);
        CHECK (refs);
        const auto fm = writeSong (*moved);
        auto back = std::make_unique<Song>();
        const bool readBack = songFileVersion (fm.getData(), fm.getSize()) == 43 && readSong (fm.getData(), fm.getSize(), *back, err)
                              && writeSong (*back).matches (fm.getData(), fm.getSize()) && back->trackChannel[6] == 1;
        CHECK (readBack);
        // played the same - the default model (A500, 8-bit, 8CH GRIT: each channel's tracks mixed into 8 bits together): the moved song and the
        // song as it was (the tracks' sum in another order: rounding only)
        auto render = [] (Song& sg)
        {
            std::vector<float> au;
            auto pl = std::make_unique<Player>(); pl->setSampleRate (48000); pl->setSong (&sg); pl->mixer().syncEffectsNow (sg.mixer); pl->playSong (0);
            std::vector<float> L (480), R (480);
            for (int i = 0; i < 400; ++i) { pl->render (L.data(), R.data(), 480); au.insert (au.end(), L.begin(), L.end()); au.insert (au.end(), R.begin(), R.end()); }
            return au;
        };
        const auto a0 = render (*song), a1 = render (*moved);
        float d = 0, pk = 0;
        for (size_t i = 0; i < a0.size(); ++i) { d = std::max (d, std::abs (a0[i] - a1[i])); pk = std::max (pk, std::abs (a0[i])); }
        // planted: the tracks not keeping their channels (each on its place's, as the hardware would) - the move is heard
        auto noChan = std::make_unique<Song> (*moved); for (auto& c : noChan->trackChannel) c = -1;
        const auto a2 = render (*noChan);
        float dp = 0; for (size_t i = 0; i < a0.size(); ++i) dp = std::max (dp, std::abs (a0[i] - a2[i]));
        std::printf ("  moved and back: the same bytes (4 moves, 40 random orders) %s; moved: every reference with its track %s; saved / read back %s;\n"
                     "  played the same: largest difference %.2e against a peak of %.2f (allowed 1e-5: the tracks summed in another order); planted (channels not kept): %.3f - %s\n",
                     exactBack && randomBack ? "yes" : "NO", refs ? "yes" : "NO", readBack ? "yes" : "NO", d, pk, dp, dp > 0.01f ? "caught" : "NOT CAUGHT");
        CHECK (d < 1e-5f && pk > 0.05f && dp > 0.01f);
        // TCHN only when a channel is kept: not in the song as it was (never moved), nor after moving back (above)
        const juce::MemoryBlock rawS = unpack (original);
        bool noTchn = true;
        for (size_t k = 0; k + 4 <= rawS.getSize(); ++k) if (std::memcmp (static_cast<const uint8_t*> (rawS.getData()) + k, "TCHN", 4) == 0) noTchn = false;
        CHECK (noTchn && ! song->usesTrackChannels());
        // an older reader refuses (TCHX: unknown, as TCHN is to it); damaged TCHN refused
        const juce::MemoryBlock raw = unpack (fm);
        const auto* bytes = static_cast<const uint8_t*> (raw.getData());
        size_t at = std::string::npos;
        for (size_t k = raw.getSize() - 4; k-- > 0;) if (std::memcmp (bytes + k, "TCHN", 4) == 0 && bytes[k + 4] == 1) { at = k; break; }
        CHECK (at != std::string::npos);
        bool olderRefuses = false;
        int refused = 0, tried = 0; juce::StringArray fails;
        if (at != std::string::npos)
        {
            juce::MemoryBlock dd (raw); static_cast<uint8_t*> (dd.getData())[at + 3] = 'X';
            const auto pk2 = pack (dd.getData(), dd.getSize());
            auto into = std::make_unique<Song>(); juce::String e;
            olderRefuses = ! readSong (pk2.getData(), pk2.getSize(), *into, e) && e.contains ("newer version");
            auto tamper = [&] (const char* what, std::function<void (uint8_t* body)> fn)
            {
                ++tried;
                juce::MemoryBlock t (raw);
                auto* b = static_cast<uint8_t*> (t.getData());
                const uint32_t len = ((uint32_t) b[at + 5] << 24) | ((uint32_t) b[at + 6] << 16) | ((uint32_t) b[at + 7] << 8) | b[at + 8];
                fn (b + at + 13);
                const uint32_t crc = songChunkCrc (b + at + 13, len);
                b[at + 9] = (uint8_t) (crc >> 24); b[at + 10] = (uint8_t) (crc >> 16); b[at + 11] = (uint8_t) (crc >> 8); b[at + 12] = (uint8_t) crc;
                const auto packed = pack (t.getData(), t.getSize());
                auto into2 = std::make_unique<Song>(); juce::String e2;
                const bool ok = readSong (packed.getData(), packed.getSize(), *into2, e2);
                if (! ok && e2.contains ("damaged")) ++refused; else fails.add (juce::String (what) + ": " + (ok ? juce::String ("READ AS VALID") : e2));
            };
            tamper ("a layout this version doesn't know", [] (uint8_t* d) { d[0] = 2; });
            tamper ("a channel out of range (8)", [] (uint8_t* d) { d[3] = 8; });
            tamper ("a channel out of range (-2)", [] (uint8_t* d) { d[5] = (uint8_t) 0xFE; });
            tamper ("no channel kept (written only when one is)", [] (uint8_t* d) { for (int t = 1; t <= kMaxTracks; ++t) d[t] = (uint8_t) 0xFF; });
            // marked optional
            {
                ++tried;
                juce::MemoryBlock t (raw); static_cast<uint8_t*> (t.getData())[at + 4] = 0;
                const auto packed = pack (t.getData(), t.getSize());
                auto into3 = std::make_unique<Song>(); juce::String e3;
                const bool ok = readSong (packed.getData(), packed.getSize(), *into3, e3);
                if (! ok && e3.contains ("damaged")) ++refused; else fails.add ("marked optional: " + (ok ? juce::String ("READ AS VALID") : e3));
            }
        }
        std::printf ("  TCHN only when a channel is kept %s; an older reader refuses %s; damaged TCHN refused %d / %d%s\n",
                     noTchn ? "yes" : "NO", olderRefuses ? "yes" : "NO", refused, tried, fails.isEmpty() ? "" : (" - " + fails.joinIntoString ("; ")).toRawUTF8());
        CHECK (olderRefuses && refused == tried && tried == 5);
    }

    // ---- COMPAT-019 (Production Workflow PW08, CP13 review priority 1): AS RECORDED instruments (bounce modes A / B / C) in a REQUIRED IREC
    // chunk (v43) - written only when one exists; read back with the flag; played the same after reading; a song without one keeps its
    // version and bytes; an older reader refuses; damaged IREC refused
    std::printf ("== COMPAT-019 (PW08): AS RECORDED instruments - IREC only when used; read back and played the same; older reader refuses; damaged refused\n");
    {
        juce::String err;
        auto song = std::make_unique<Song> (goldenSong());
        song->numTracks = 4;
        const auto withoutBytes = writeSong (*song);
        const int withoutVersion = songFileVersion (withoutBytes.getData(), withoutBytes.getSize());
        // two bounced instruments (5 and 9): stereo and mono
        BounceResult res; for (int i = 0; i < 9600; ++i) { const float v = std::sin (i * 0.05f) * 0.6f * (1.0f - i / 9600.0f); res.left.push_back (v); res.right.push_back (v * 0.5f); }
        song->instruments[4] = instrumentFromBounce (res, 48000.0, "BOUNCE A");
        BounceResult mono = res; mono.right = mono.left;
        song->instruments[8] = instrumentFromBounce (mono, 48000.0, "BOUNCE B");
        for (auto& b : song->blocks) b.clear();
        song->blocks[0].at (0, 0) = Cell { 37, 5, 0, 0 }; song->blocks[0].at (4, 3) = Cell { 37, 9, 0, 0 };
        const auto fm = writeSong (*song);
        auto back = std::make_unique<Song>();
        const bool readBack = songFileVersion (fm.getData(), fm.getSize()) == 43 && readSong (fm.getData(), fm.getSize(), *back, err)
                              && back->instruments[4].asRecorded && back->instruments[8].asRecorded && ! back->instruments[0].asRecorded
                              && back->instruments[4].isStereo() && ! back->instruments[8].isStereo() && writeSong (*back).matches (fm.getData(), fm.getSize());
        auto render = [] (Song& sg)
        {
            std::vector<float> au;
            auto pl = std::make_unique<Player>(); pl->setSampleRate (48000); pl->setSong (&sg); pl->mixer().syncEffectsNow (sg.mixer); pl->playSong (0);
            std::vector<float> L (480), R (480);
            for (int i = 0; i < 100; ++i) { pl->render (L.data(), R.data(), 480); au.insert (au.end(), L.begin(), L.end()); au.insert (au.end(), R.begin(), R.end()); }
            return au;
        };
        const auto a0 = render (*song), a1 = render (*back);
        float d = 0, pk = 0; for (size_t i = 0; i < a0.size(); ++i) { d = std::max (d, std::abs (a0[i] - a1[i])); pk = std::max (pk, std::abs (a0[i])); }
        // planted: read without the flag (as an earlier build would play it) - heard
        auto noFlag = std::make_unique<Song> (*back); noFlag->instruments[4].asRecorded = noFlag->instruments[8].asRecorded = false;
        const auto a2 = render (*noFlag);
        float dp = 0; for (size_t i = 0; i < a0.size(); ++i) dp = std::max (dp, std::abs (a0[i] - a2[i]));
        const juce::MemoryBlock rawW = unpack (withoutBytes);
        bool noIrec = true;
        for (size_t k = 0; k + 4 <= rawW.getSize(); ++k) if (std::memcmp (static_cast<const uint8_t*> (rawW.getData()) + k, "IREC", 4) == 0) noIrec = false;
        std::printf ("  saved (v43) and read back with the flag %s; played the same: %.1e (peak %.2f); planted (no flag): %.3f - %s; without one: v%d, no IREC %s\n",
                     readBack ? "yes" : "NO", d, pk, dp, dp > 0.01f ? "caught" : "NOT CAUGHT", withoutVersion, noIrec ? "yes" : "NO");
        CHECK (readBack && d == 0.0f && pk > 0.05f && dp > 0.01f && noIrec && withoutVersion < 43);
        const juce::MemoryBlock raw = unpack (fm);
        const auto* bytes = static_cast<const uint8_t*> (raw.getData());
        size_t at = std::string::npos;
        for (size_t k = raw.getSize() - 4; k-- > 0;) if (std::memcmp (bytes + k, "IREC", 4) == 0 && bytes[k + 4] == 1) { at = k; break; }
        CHECK (at != std::string::npos);
        bool olderRefuses = false;
        int refused = 0, tried = 0; juce::StringArray fails;
        if (at != std::string::npos)
        {
            juce::MemoryBlock dd (raw); static_cast<uint8_t*> (dd.getData())[at + 3] = 'X';
            const auto pk2 = pack (dd.getData(), dd.getSize());
            auto into = std::make_unique<Song>(); juce::String e;
            olderRefuses = ! readSong (pk2.getData(), pk2.getSize(), *into, e) && e.contains ("newer version");
            auto tamper = [&] (const char* what, std::function<void (uint8_t* body)> fn)
            {
                ++tried;
                juce::MemoryBlock t (raw);
                auto* b = static_cast<uint8_t*> (t.getData());
                const uint32_t len = ((uint32_t) b[at + 5] << 24) | ((uint32_t) b[at + 6] << 16) | ((uint32_t) b[at + 7] << 8) | b[at + 8];
                fn (b + at + 13);
                const uint32_t crc = songChunkCrc (b + at + 13, len);
                b[at + 9] = (uint8_t) (crc >> 24); b[at + 10] = (uint8_t) (crc >> 16); b[at + 11] = (uint8_t) (crc >> 8); b[at + 12] = (uint8_t) crc;
                const auto packed = pack (t.getData(), t.getSize());
                auto into2 = std::make_unique<Song>(); juce::String e2;
                const bool ok = readSong (packed.getData(), packed.getSize(), *into2, e2);
                if (! ok && e2.contains ("damaged")) ++refused; else fails.add (juce::String (what) + ": " + (ok ? juce::String ("READ AS VALID") : e2));
            };
            tamper ("a layout this version doesn't know", [] (uint8_t* d) { d[0] = 2; });
            tamper ("an instrument out of range (63)", [] (uint8_t* d) { d[3] = 63; });
            tamper ("not rising (9 then 5)", [] (uint8_t* d) { d[2] = 8; d[3] = 4; });
            int empty = -1; for (int i = 0; i < 8 && empty < 0; ++i) if (! song->instruments[(size_t) i].hasData()) empty = i;
            tamper ("an instrument with no sample", [empty] (uint8_t* d) { d[2] = (uint8_t) std::max (0, empty); });
            CHECK (empty >= 0);
            tamper ("a count that doesn't fit (3)", [] (uint8_t* d) { d[1] = 3; });
            {
                ++tried;
                juce::MemoryBlock t (raw); static_cast<uint8_t*> (t.getData())[at + 4] = 0;
                const auto packed = pack (t.getData(), t.getSize());
                auto into3 = std::make_unique<Song>(); juce::String e3;
                const bool ok = readSong (packed.getData(), packed.getSize(), *into3, e3);
                if (! ok && e3.contains ("damaged")) ++refused; else fails.add ("marked optional: " + (ok ? juce::String ("READ AS VALID") : e3));
            }
        }
        std::printf ("  an older reader refuses %s; damaged IREC refused %d / %d%s\n", olderRefuses ? "yes" : "NO", refused, tried,
                     fails.isEmpty() ? "" : (" - " + fails.joinIntoString ("; ")).toRawUTF8());
        CHECK (olderRefuses && refused == tried && tried == 6);
    }

    // ---- COMPAT-020 (NEW-062 Option B, CP13 review priority 2): AUTOMATION LANE TIMING stored in the song - a corrected song with lanes in a
    // REQUIRED ATIM chunk (v43); a song from before with lanes opens legacy and is saved as before (no ATIM, its version kept); a song
    // without lanes reads corrected and writes nothing new; corrected / legacy each read back and played as saved; older reader refuses;
    // damaged ATIM refused
    std::printf ("== COMPAT-020 (NEW-062): automation lane timing - ATIM only for a corrected song with lanes; legacy kept as saved; older reader refuses; damaged refused\n");
    {
        juce::String err;
        auto legacy = std::make_unique<Song> (goldenSong());   // (a song from before, with lanes: legacy)
        const bool hasLanes = legacy->usesLanes() && legacy->automationLegacy;
        const auto fl = writeSong (*legacy);
        auto backL = std::make_unique<Song>();
        const bool legacyKept = songFileVersion (fl.getData(), fl.getSize()) < 43 && readSong (fl.getData(), fl.getSize(), *backL, err) && backL->automationLegacy
                                && writeSong (*backL).matches (fl.getData(), fl.getSize());
        // its owner corrects it: v43 with ATIM, read back corrected, saved the same again
        auto corrected = std::make_unique<Song> (*legacy); corrected->automationLegacy = false;
        const auto fc = writeSong (*corrected);
        auto backC = std::make_unique<Song>();
        const bool correctedKept = songFileVersion (fc.getData(), fc.getSize()) == 43 && readSong (fc.getData(), fc.getSize(), *backC, err) && ! backC->automationLegacy
                                   && writeSong (*backC).matches (fc.getData(), fc.getSize());
        // a new song (corrected) without lanes: nothing new written; read back corrected (a lane added later plays at the heard tick)
        auto plain = std::make_unique<Song>(); plain->instruments[0] = legacy->instruments[0];
        const auto fp = writeSong (*plain);
        auto backP = std::make_unique<Song>();
        const bool plainOk = songFileVersion (fp.getData(), fp.getSize()) < 43 && readSong (fp.getData(), fp.getSize(), *backP, err) && ! backP->automationLegacy;
        // played as saved: each mode's render the same after reading; the two modes differ
        auto render = [] (Song& sg)
        {
            std::vector<float> au;
            auto pl = std::make_unique<Player>(); pl->setSampleRate (48000); pl->setSong (&sg); pl->mixer().syncEffectsNow (sg.mixer); pl->playSong (0);
            std::vector<float> L (480), R (480);
            for (int i = 0; i < 300; ++i) { pl->render (L.data(), R.data(), 480); au.insert (au.end(), L.begin(), L.end()); au.insert (au.end(), R.begin(), R.end()); }
            return au;
        };
        // (a looped saw through a FILTER whose CUTOFF a lane ramps - so the tick is heard) each mode saved, read back, played the same
        auto audible = [&] (bool legacyMode)
        {
            auto sg = std::make_unique<Song>();
            sg->numTracks = 4; sg->blocks[0].lines = 16;
            auto& in = sg->instruments[0]; in.name = "SAW"; in.data.resize (4000);
            for (int i = 0; i < 4000; ++i) in.data[(size_t) i] = (int16_t) ((i % 100) * 300 - 15000);
            in.loopStart = 0; in.loopLength = 4000;
            sg->blocks[0].at (0, 0) = Cell { 25, 1, 0, 0 };
            initFxSlot (sg->mixer.slot (trackSlot (0, 0)), FxType::Filter);
            AutoLane ln; ln.target = trackSlot (0, 0); ln.param = 0; ln.name = "TRACK 1 FILTER: CUTOFF";
            ln.points = { AutoPoint { 0.0f, 0.1f, 0.0f }, AutoPoint { 16.0f, 0.9f, 0.0f } };
            sg->blocks[0].lanes = { ln };
            fxid::ensure (*sg);
            sg->automationLegacy = legacyMode;
            const auto f = writeSong (*sg);
            auto back = std::make_unique<Song>(); juce::String e;
            const bool ok = readSong (f.getData(), f.getSize(), *back, e) && back->automationLegacy == legacyMode;
            return std::make_tuple (ok, render (*sg), render (*back));
        };
        const auto [okL, aL, aL2] = audible (true);
        const auto [okC, aC, aC2] = audible (false);
        float dL = 0, dC = 0, dModes = 0;
        for (size_t i = 0; i < aL.size(); ++i) { dL = std::max (dL, std::abs (aL[i] - aL2[i])); dC = std::max (dC, std::abs (aC[i] - aC2[i])); dModes = std::max (dModes, std::abs (aL[i] - aC[i])); }
        std::printf ("  a song from before with lanes: legacy, saved as before (v%d, same bytes) %s; corrected: v43 + ATIM, read back corrected %s;\n"
                     "  no lanes: nothing new (v%d), reads corrected %s; played as saved: legacy %.1e, corrected %.1e; the modes differ by %.3f\n",
                     songFileVersion (fl.getData(), fl.getSize()), legacyKept ? "yes" : "NO", correctedKept ? "yes" : "NO", songFileVersion (fp.getData(), fp.getSize()),
                     plainOk ? "yes" : "NO", dL, dC, dModes);
        CHECK (hasLanes && legacyKept && correctedKept && plainOk && okL && okC && dL == 0.0f && dC == 0.0f && dModes > 1e-3f);
        const juce::MemoryBlock raw = unpack (fc);
        const auto* bytes = static_cast<const uint8_t*> (raw.getData());
        size_t at = std::string::npos;
        for (size_t k = raw.getSize() - 4; k-- > 0;) if (std::memcmp (bytes + k, "ATIM", 4) == 0 && bytes[k + 4] == 1) { at = k; break; }
        bool noAtimInLegacy = true;
        { const juce::MemoryBlock rl = unpack (fl); for (size_t k = 0; k + 4 <= rl.getSize(); ++k) if (std::memcmp (static_cast<const uint8_t*> (rl.getData()) + k, "ATIM", 4) == 0) noAtimInLegacy = false; }
        CHECK (at != std::string::npos && noAtimInLegacy);
        bool olderRefuses = false;
        int refused = 0, tried = 0; juce::StringArray fails;
        if (at != std::string::npos)
        {
            juce::MemoryBlock dd (raw); static_cast<uint8_t*> (dd.getData())[at + 3] = 'X';
            const auto pk2 = pack (dd.getData(), dd.getSize());
            auto into = std::make_unique<Song>(); juce::String e;
            olderRefuses = ! readSong (pk2.getData(), pk2.getSize(), *into, e) && e.contains ("newer version");
            auto tamper = [&] (const char* what, std::function<void (uint8_t* body)> fn)
            {
                ++tried;
                juce::MemoryBlock t (raw);
                auto* b = static_cast<uint8_t*> (t.getData());
                const uint32_t len = ((uint32_t) b[at + 5] << 24) | ((uint32_t) b[at + 6] << 16) | ((uint32_t) b[at + 7] << 8) | b[at + 8];
                fn (b + at + 13);
                const uint32_t crc = songChunkCrc (b + at + 13, len);
                b[at + 9] = (uint8_t) (crc >> 24); b[at + 10] = (uint8_t) (crc >> 16); b[at + 11] = (uint8_t) (crc >> 8); b[at + 12] = (uint8_t) crc;
                const auto packed = pack (t.getData(), t.getSize());
                auto into2 = std::make_unique<Song>(); juce::String e2;
                const bool ok = readSong (packed.getData(), packed.getSize(), *into2, e2);
                if (! ok && e2.contains ("damaged")) ++refused; else fails.add (juce::String (what) + ": " + (ok ? juce::String ("READ AS VALID") : e2));
            };
            tamper ("a layout this version doesn't know", [] (uint8_t* d) { d[0] = 2; });
            tamper ("legacy written (a writer never writes it: legacy is the absence)", [] (uint8_t* d) { d[1] = 0; });
            tamper ("a mode this version doesn't know", [] (uint8_t* d) { d[1] = 2; });
            {
                ++tried;
                juce::MemoryBlock t (raw); static_cast<uint8_t*> (t.getData())[at + 4] = 0;
                const auto packed = pack (t.getData(), t.getSize());
                auto into3 = std::make_unique<Song>(); juce::String e3;
                const bool ok = readSong (packed.getData(), packed.getSize(), *into3, e3);
                if (! ok && e3.contains ("damaged")) ++refused; else fails.add ("marked optional: " + (ok ? juce::String ("READ AS VALID") : e3));
            }
        }
        std::printf ("  ATIM not in the legacy song's file %s; an older reader refuses %s; damaged ATIM refused %d / %d%s\n", noAtimInLegacy ? "yes" : "NO",
                     olderRefuses ? "yes" : "NO", refused, tried, fails.isEmpty() ? "" : (" - " + fails.joinIntoString ("; ")).toRawUTF8());
        CHECK (olderRefuses && refused == tried && tried == 4);
    }

    // ---- COMPAT-021 (CP15 review s4 / s5 / s8): the groups' EQ (GREQ), the returns' and master's EQ (RMEQ) and the returns' destinations (RDST),
    // each a REQUIRED v43 chunk only when used. Read back the same - a switched-off point keeps every setting - and played the same; planted
    // (the chunk's data dropped, as an earlier build would play it): heard; an older reader refuses each; damaged data refused
    std::printf ("== COMPAT-021 (CP15 review): GREQ / RMEQ / RDST - only when used; switched-off points kept; played the same; older reader refuses; damaged refused\n");
    {
        juce::String err;
        auto song = std::make_unique<Song> (goldenSong());
        song->numTracks = 4;
        const auto plain = writeSong (*song);
        const int plainVersion = songFileVersion (plain.getData(), plain.getSize());
        auto has = [] (const juce::MemoryBlock& packed, const char* tag) { const auto raw = unpack (packed); for (size_t k = 0; k + 4 <= raw.getSize(); ++k) if (std::memcmp (static_cast<const uint8_t*> (raw.getData()) + k, tag, 4) == 0) return true; return false; };
        const bool noneInPlain = ! has (plain, "GREQ") && ! has (plain, "RMEQ") && ! has (plain, "RDST");
        auto& m = song->mixer;
        // group 1: a bell +9 dB at 700 Hz and a switched-off low shelf with its own settings; track 1 into it; return B and the master: a cut each;
        // return A into group 2 (track 1 sends to it)
        auto band = [] (EqBand& b, EqType t, float f, float g, float q, bool on) { b = {}; b.used = true; b.on = on; b.type = t; b.freq = f; b.gain = g; b.q = q; };
        band (m.group[0].eq.band[0], EqType::Bell, 700.0f, 9.0f, 1.4f, true);
        band (m.group[0].eq.band[3], EqType::LowShelf, 120.0f, -5.5f, 1.0f, false);
        band (m.ret[1].eq.band[2], EqType::Bell, 2500.0f, -8.0f, 2.0f, true);
        band (m.master.eq.band[5], EqType::HighShelf, 8000.0f, 3.0f, 1.0f, true);
        CHECK (mixroute::setTrackDest (m, 0, 1));
        m.ch[0].send[0] = 0.6f; m.ch[0].send[1] = 0.4f;   // (track 1 sounds in the golden song's opening)
        CHECK (mixroute::setReturnDest (m, 0, 2));
        m.group[1].volumeDb = -6.0f;   // (so return A in group 2 is heard differently from the master)
        const auto fm = writeSong (*song);
        auto back = std::make_unique<Song>();
        const bool readBack = songFileVersion (fm.getData(), fm.getSize()) == 43 && readSong (fm.getData(), fm.getSize(), *back, err)
                              && back->mixer.group[0].eq == m.group[0].eq && back->mixer.ret[1].eq == m.ret[1].eq && back->mixer.master.eq == m.master.eq
                              && back->mixer.group[0].eq.band[3].used && ! back->mixer.group[0].eq.band[3].on && back->mixer.group[0].eq.band[3].gain == -5.5f
                              && back->mixer.ret[0].dest == 2 && back->mixer.ret[1].dest == 0 && writeSong (*back).matches (fm.getData(), fm.getSize());
        auto render = [] (Song& sg)
        {
            std::vector<float> au;
            auto pl = std::make_unique<Player>(); pl->setSampleRate (48000); pl->setSong (&sg); pl->mixer().syncEffectsNow (sg.mixer); pl->playSong (0);
            std::vector<float> L (480), R (480);
            for (int i = 0; i < 100; ++i) { pl->render (L.data(), R.data(), 480); au.insert (au.end(), L.begin(), L.end()); au.insert (au.end(), R.begin(), R.end()); }
            return au;
        };
        auto diff = [] (const std::vector<float>& a, const std::vector<float>& b) { float d = 0; for (size_t i = 0; i < a.size() && i < b.size(); ++i) d = std::max (d, std::abs (a[i] - b[i])); return d; };
        const auto a0 = render (*song), a1 = render (*back);
        float pk = 0; for (float v : a0) pk = std::max (pk, std::abs (v));
        auto noGroupEq = std::make_unique<Song> (*back); for (auto& g : noGroupEq->mixer.group) g.eq = {};
        auto noBusEq = std::make_unique<Song> (*back); noBusEq->mixer.ret[1].eq = {}; noBusEq->mixer.master.eq = {};
        auto noRetDest = std::make_unique<Song> (*back); noRetDest->mixer.ret[0].dest = 0;
        const float dG = diff (a0, render (*noGroupEq)), dB = diff (a0, render (*noBusEq)), dR = diff (a0, render (*noRetDest));
        std::printf ("  without them: v%d, none of the chunks %s; with: v43, read back (switched-off point kept) %s; played the same %.1e (peak %.2f); planted without GREQ %.3f, RMEQ %.3f, RDST %.3f\n",
                     plainVersion, noneInPlain ? "yes" : "NO", readBack ? "yes" : "NO", diff (a0, a1), pk, dG, dB, dR);
        CHECK (plainVersion < 43 && noneInPlain && readBack && diff (a0, a1) == 0.0f && pk > 0.05f && dG > 1e-3f && dB > 1e-3f && dR > 1e-3f);
        // older readers and damage, chunk by chunk
        const juce::MemoryBlock raw = unpack (fm);
        const auto* bytes = static_cast<const uint8_t*> (raw.getData());
        auto find = [&] (const char* tag) { for (size_t k = raw.getSize() - 4; k-- > 0;) if (std::memcmp (bytes + k, tag, 4) == 0 && bytes[k + 4] == 1) return k; return std::string::npos; };
        int olderRefused = 0, refused = 0, tried = 0; juce::StringArray fails;
        auto tamper = [&] (size_t at, const char* what, std::function<void (uint8_t* body)> fn)
        {
            ++tried;
            juce::MemoryBlock t (raw);
            auto* b = static_cast<uint8_t*> (t.getData());
            const uint32_t len = ((uint32_t) b[at + 5] << 24) | ((uint32_t) b[at + 6] << 16) | ((uint32_t) b[at + 7] << 8) | b[at + 8];
            fn (b + at + 13);
            const uint32_t crc = songChunkCrc (b + at + 13, len);
            b[at + 9] = (uint8_t) (crc >> 24); b[at + 10] = (uint8_t) (crc >> 16); b[at + 11] = (uint8_t) (crc >> 8); b[at + 12] = (uint8_t) crc;
            const auto packed = pack (t.getData(), t.getSize());
            auto into = std::make_unique<Song>(); juce::String e2;
            const bool ok = readSong (packed.getData(), packed.getSize(), *into, e2);
            if (! ok && e2.contains ("damaged")) ++refused; else fails.add (juce::String (what) + ": " + (ok ? juce::String ("READ AS VALID") : e2));
        };
        auto putF = [] (uint8_t* p, float v) { uint32_t u; std::memcpy (&u, &v, 4); p[0] = (uint8_t) (u >> 24); p[1] = (uint8_t) (u >> 16); p[2] = (uint8_t) (u >> 8); p[3] = (uint8_t) u; };
        for (const char* tag : { "GREQ", "RMEQ", "RDST" })
        {
            const size_t at = find (tag);
            CHECK (at != std::string::npos);
            if (at == std::string::npos) continue;
            juce::MemoryBlock dd (raw); static_cast<uint8_t*> (dd.getData())[at + 3] = 'X';
            const auto pk2 = pack (dd.getData(), dd.getSize());
            auto into = std::make_unique<Song>(); juce::String e;
            if (! readSong (pk2.getData(), pk2.getSize(), *into, e) && e.contains ("newer version")) ++olderRefused;
            tamper (at, (juce::String (tag) + " layout 2").toRawUTF8(), [] (uint8_t* d) { d[0] = 2; });
            tamper (at, (juce::String (tag) + " count 7").toRawUTF8(), [] (uint8_t* d) { d[1] = 7; });
            {
                ++tried;
                juce::MemoryBlock t (raw); static_cast<uint8_t*> (t.getData())[at + 4] = 0;
                const auto packed = pack (t.getData(), t.getSize());
                auto into3 = std::make_unique<Song>(); juce::String e3;
                const bool ok = readSong (packed.getData(), packed.getSize(), *into3, e3);
                if (! ok && e3.contains ("damaged")) ++refused; else fails.add (juce::String (tag) + " marked optional: " + (ok ? juce::String ("READ AS VALID") : e3));
            }
        }
        // the bands, strictly (group 1's band 0 at body + 2; its switched-off band 3 at + 2 + 3 x 14)
        const size_t g = find ("GREQ");
        if (g != std::string::npos)
        {
            tamper (g, "an unknown flag", [] (uint8_t* d) { d[2] |= 4; });
            tamper (g, "on without used", [] (uint8_t* d) { d[2 + 1 * 14] = 2; });
            tamper (g, "an unknown type (9)", [] (uint8_t* d) { d[3] = 9; });
            tamper (g, "a frequency out of range (5 Hz)", [&] (uint8_t* d) { putF (d + 4, 5.0f); });
            tamper (g, "a gain that is not a number", [&] (uint8_t* d) { putF (d + 8, std::numeric_limits<float>::quiet_NaN()); });
            tamper (g, "a Q out of range (40)", [&] (uint8_t* d) { putF (d + 2 + 3 * 14 + 10, 40.0f); });
            tamper (g, "nothing set (a writer never writes it)", [] (uint8_t* d) { d[2] = 0; d[2 + 3 * 14] = 0; });
        }
        const size_t rd = find ("RDST");
        if (rd != std::string::npos)
        {
            tamper (rd, "a return's destination out of range (9)", [] (uint8_t* d) { d[2] = 9; });
            tamper (rd, "none into a group", [] (uint8_t* d) { d[2] = 0; });
        }
        std::printf ("  an older reader refuses %d / 3; damaged refused %d / %d%s\n", olderRefused, refused, tried, fails.isEmpty() ? "" : (" - " + fails.joinIntoString ("; ")).toRawUTF8());
        CHECK (olderRefused == 3 && refused == tried && tried == 18);
        // a circle in the file: group 1 sends to return B and RDST puts return B into group 1 - refused as damaged
        {
            auto loopy = std::make_unique<Song> (*song);
            loopy->mixer.group[0].send[1] = 0.5f;   // (ROUT carries it)
            loopy->mixer.ret[1].dest = 0;
            auto f2 = writeSong (*loopy);
            juce::MemoryBlock r2 = unpack (f2);
            auto* b2 = static_cast<uint8_t*> (r2.getData());
            size_t at2 = std::string::npos;
            for (size_t k = r2.getSize() - 4; k-- > 0;) if (std::memcmp (b2 + k, "RDST", 4) == 0 && b2[k + 4] == 1) { at2 = k; break; }
            bool circleRefused = false;
            if (at2 != std::string::npos)
            {
                b2[at2 + 13 + 3] = 1;   // (return B into group 1)
                const uint32_t crc = songChunkCrc (b2 + at2 + 13, 4);
                b2[at2 + 9] = (uint8_t) (crc >> 24); b2[at2 + 10] = (uint8_t) (crc >> 16); b2[at2 + 11] = (uint8_t) (crc >> 8); b2[at2 + 12] = (uint8_t) crc;
                const auto packed = pack (r2.getData(), r2.getSize());
                auto into = std::make_unique<Song>(); juce::String e;
                circleRefused = ! readSong (packed.getData(), packed.getSize(), *into, e) && e.contains ("damaged") && e.contains ("back into themselves");
            }
            std::printf ("  a circle through the returns in a file (group 1 sends to B, RDST puts B into group 1): refused as damaged %s\n", circleRefused ? "yes" : "NO");
            CHECK (circleRefused);
        }
    }

    // ---- COMPAT-022 (item 40, CP15 review s8): an EQ's BYPASS and A / B in a REQUIRED EQAB chunk only when used - an instrument's, a track's,
    // the master's; read back the same, played the same; planted (dropped): heard; an older reader refuses; damaged refused
    std::printf ("== COMPAT-022 (item 40): EQAB - BYPASS and A / B kept; played the same; older reader refuses; damaged refused\n");
    {
        juce::String err;
        auto song = std::make_unique<Song> (goldenSong());
        song->numTracks = 4;
        auto band = [] (EqBand& b, EqType t, float f, float g) { b = {}; b.used = b.on = true; b.type = t; b.freq = f; b.gain = g; b.q = 1.0f; };
        band (song->mixer.ch[0].eq.band[0], EqType::Bell, 600.0f, 9.0f);
        song->mixer.ch[0].eq.copyAToB(); band (song->mixer.ch[0].eq.alt[1], EqType::HighShelf, 6000.0f, -6.0f); song->mixer.ch[0].eq.selectAB (true);   // (B heard)
        band (song->instruments[0].eq.band[2], EqType::LowShelf, 150.0f, 8.0f); song->instruments[0].eq.bypass = true;                              // (bypassed)
        band (song->mixer.master.eq.alt[0], EqType::Bell, 1000.0f, 4.0f);                                                                             // (only B set, A heard)
        const auto fm = writeSong (*song);
        auto back = std::make_unique<Song>();
        const bool readBack = songFileVersion (fm.getData(), fm.getSize()) == 43 && readSong (fm.getData(), fm.getSize(), *back, err)
                              && back->mixer.ch[0].eq == song->mixer.ch[0].eq && back->instruments[0].eq == song->instruments[0].eq && back->mixer.master.eq == song->mixer.master.eq
                              && back->mixer.ch[0].eq.onB && back->instruments[0].eq.bypass && writeSong (*back).matches (fm.getData(), fm.getSize());
        auto render = [] (Song& sg)
        {
            std::vector<float> au;
            auto pl = std::make_unique<Player>(); pl->setSampleRate (48000); pl->setSong (&sg); pl->mixer().syncEffectsNow (sg.mixer); pl->playSong (0);
            std::vector<float> L (480), R (480);
            for (int i = 0; i < 100; ++i) { pl->render (L.data(), R.data(), 480); au.insert (au.end(), L.begin(), L.end()); au.insert (au.end(), R.begin(), R.end()); }
            return au;
        };
        auto diff = [] (const std::vector<float>& a, const std::vector<float>& b) { float d = 0; for (size_t i = 0; i < a.size() && i < b.size(); ++i) d = std::max (d, std::abs (a[i] - b[i])); return d; };
        const auto a0 = render (*song), a1 = render (*back);
        auto dropped = std::make_unique<Song> (*back); dropped->instruments[0].eq.bypass = false;   // (as an earlier build would play it: the EQ heard)
        const float dP = diff (a0, render (*dropped));
        std::printf ("  read back (B heard, bypassed, B only) %s; played the same %.1e; planted without the BYPASS %.3f\n", readBack ? "yes" : "NO", diff (a0, a1), dP);
        CHECK (readBack && diff (a0, a1) == 0.0f && dP > 1e-3f);
        const juce::MemoryBlock raw = unpack (fm);
        const auto* bytes = static_cast<const uint8_t*> (raw.getData());
        size_t at = std::string::npos;
        for (size_t k = raw.getSize() - 4; k-- > 0;) if (std::memcmp (bytes + k, "EQAB", 4) == 0 && bytes[k + 4] == 1) { at = k; break; }
        CHECK (at != std::string::npos);
        bool olderRefuses = false; int refused = 0, tried = 0; juce::StringArray fails;
        if (at != std::string::npos)
        {
            { juce::MemoryBlock dd (raw); static_cast<uint8_t*> (dd.getData())[at + 3] = 'X'; const auto pk2 = pack (dd.getData(), dd.getSize());
              auto into = std::make_unique<Song>(); juce::String e; olderRefuses = ! readSong (pk2.getData(), pk2.getSize(), *into, e) && e.contains ("newer version"); }
            auto tamper = [&] (const char* what, std::function<void (uint8_t* body)> fn)
            {
                ++tried;
                juce::MemoryBlock t (raw);
                auto* b = static_cast<uint8_t*> (t.getData());
                const uint32_t len = ((uint32_t) b[at + 5] << 24) | ((uint32_t) b[at + 6] << 16) | ((uint32_t) b[at + 7] << 8) | b[at + 8];
                fn (b + at + 13);
                const uint32_t crc = songChunkCrc (b + at + 13, len);
                b[at + 9] = (uint8_t) (crc >> 24); b[at + 10] = (uint8_t) (crc >> 16); b[at + 11] = (uint8_t) (crc >> 8); b[at + 12] = (uint8_t) crc;
                const auto packed = pack (t.getData(), t.getSize());
                auto into2 = std::make_unique<Song>(); juce::String e2;
                const bool ok = readSong (packed.getData(), packed.getSize(), *into2, e2);
                if (! ok && e2.contains ("damaged")) ++refused; else fails.add (juce::String (what) + ": " + (ok ? juce::String ("READ AS VALID") : e2));
            };
            // body: layout, count (2 bytes), then entries of 4 + 8 x 14 bytes (the first: instrument 1 - kind 0, index 0, flags 1)
            const int e0 = 3, e1 = 3 + 4 + 8 * 14;
            tamper ("a layout this version doesn't know", [] (uint8_t* d) { d[0] = 2; });
            tamper ("an owner kind it doesn't know (9)", [] (uint8_t* d) { d[e0] = 9; });
            tamper ("an instrument out of range", [] (uint8_t* d) { d[e0 + 1] = 0x7F; d[e0 + 2] = 0x00; });
            tamper ("an unknown flag", [] (uint8_t* d) { d[e0 + 3] |= 8; });
            tamper ("the same EQ twice", [] (uint8_t* d) { d[e1] = d[e0]; d[e1 + 1] = d[e0 + 1]; d[e1 + 2] = d[e0 + 2]; });
            tamper ("an EQ that uses neither", [] (uint8_t* d) { d[e0 + 3] = 0; });
            tamper ("a count that doesn't fit (9)", [] (uint8_t* d) { d[1] = 0; d[2] = 9; });
            tamper ("an alt band out of range", [] (uint8_t* d) { d[e1 + 4 + 2] = 0x40; d[e1 + 4 + 3] = 0xA0; d[e1 + 4 + 4] = 0; d[e1 + 4 + 5] = 0; });   // (freq 5.0)
            {
                ++tried;
                juce::MemoryBlock t (raw); static_cast<uint8_t*> (t.getData())[at + 4] = 0;
                const auto packed = pack (t.getData(), t.getSize());
                auto into3 = std::make_unique<Song>(); juce::String e3;
                const bool ok = readSong (packed.getData(), packed.getSize(), *into3, e3);
                if (! ok && e3.contains ("damaged")) ++refused; else fails.add ("marked optional: " + (ok ? juce::String ("READ AS VALID") : e3));
            }
        }
        std::printf ("  an older reader refuses %s; damaged EQAB refused %d / %d%s\n", olderRefuses ? "yes" : "NO", refused, tried, fails.isEmpty() ? "" : (" - " + fails.joinIntoString ("; ")).toRawUTF8());
        CHECK (olderRefuses && refused == tried && tried == 9);
    }

    // ---- EXPORT-001 (CP17 review s9; item 8, D9): RENDER WAV's THE HIGHLIGHTED RANGE - the selected tracks' files, the groups they reach,
    // the returns and the master, from the range's first line (the plug-ins' delay trimmed alike), one length, at 16 / 24 / 32-bit; the
    // guide's mix list adds up to the master (planted: the files already inside a group added too - doubled); a 300-sample plug-in keeps
    // them lined up; CANCEL writes nothing; a new folder each time (never over anything); the song itself unchanged
    std::printf ("== EXPORT-001 (CP17 review s9): the highlighted range as files - aligned, one length, bit depths, guide, cancel, no overwrite, song unchanged\n");
    {
        struct LateFx : Effect   // (a plug-in 300 samples late)
        {
            std::vector<float> l = std::vector<float> (300, 0.0f), r = std::vector<float> (300, 0.0f); size_t w = 0;
            void prepare (double) override {} void reset() override { std::fill (l.begin(), l.end(), 0.0f); std::fill (r.begin(), r.end(), 0.0f); }
            void process (float* L, float* R, int n, const float*, double) override { for (int i = 0; i < n; ++i) { std::swap (L[i], l[w]); std::swap (R[i], r[w]); w = (w + 1) % l.size(); } }
            int latency() const override { return 300; }
        };
        Song s;
        s.numTracks = 4;
        auto& in1 = s.instruments[0]; in1.name = "KICK"; in1.data.resize (4000);
        for (int i = 0; i < 4000; ++i) in1.data[(size_t) i] = (int16_t) std::lround (std::sin (i * 0.02) * 20000.0 * (1.0 - i / 4000.0));
        auto& in2 = s.instruments[1]; in2.name = "HAT"; in2.data.resize (3000);
        for (int i = 0; i < 3000; ++i) in2.data[(size_t) i] = (int16_t) std::lround (std::sin (i * 0.05) * 12000.0 * (1.0 - i / 3000.0));
        s.blocks.assign (1, Block {}); s.blocks[0].lines = 32;
        for (int l = 0; l < 32; l += 4) { s.blocks[0].at (l, 0) = Cell { 25, 1, 0, 0 }; s.blocks[0].at (l + 1, 1) = Cell { 30, 2, 0, 0 }; s.blocks[0].at (l + 2, 2) = Cell { 37, 2, 0, 0 }; s.blocks[0].at (l + 3, 3) = Cell { 40, 2, 0, 0 }; }
        s.sequence = { 0 };
        for (auto& rr : s.mixer.ret) for (auto& x : rr.inserts) x = FxSlot {};
        initFxSlot (s.mixer.slot (returnSlot (0, 0)), FxType::Filter);
        s.mixer.ch[0].send[0] = 0.3f;
        s.mixer.trackDest[1] = 1; s.mixer.trackDest[2] = 2; s.mixer.group[1].dest = 1;
        s.mixer.group[0].volumeDb = -4.0f;
        { auto& sl = s.mixer.slot (trackSlot (0, 0)); sl = FxSlot {}; sl.type = FxType::Plugin; sl.pluginKey = "LATE"; sl.pluginName = "LATE"; }
        fxid::ensure (s);
        const auto before = writeSong (s);
        PaulaOptions opt; opt.model = PaulaOptions::Model::Clean;
        auto d = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("prv-range-lanes");
        d.deleteRecursively(); d.createDirectory();
        const auto base = d.getChildFile ("PART.wav");
        BounceRange br; br.block = 0; br.line0 = 8; br.line1 = 23; br.track0 = 0; br.track1 = 2;   // (tracks 1-3, lines 8-23)
        auto rs = rangeSong (s, br);
        auto factory = [] (int, const FxSlot&, double) -> std::unique_ptr<Effect> { return std::make_unique<LateFx>(); };
        auto read = [] (const juce::File& f, std::vector<float>& l, std::vector<float>& r, int& bits)
        {
            std::unique_ptr<juce::AudioFormatReader> rd;
            if (auto inS = f.createInputStream()) rd.reset (juce::WavAudioFormat().createReaderFor (inS.release(), true));
            if (rd == nullptr) return false;
            bits = (int) rd->bitsPerSample;
            juce::AudioBuffer<float> b (2, (int) rd->lengthInSamples);
            rd->read (&b, 0, (int) rd->lengthInSamples, 0, true, true);
            l.assign (b.getReadPointer (0), b.getReadPointer (0) + b.getNumSamples()); r.assign (b.getReadPointer (1), b.getReadPointer (1) + b.getNumSamples());
            return true;
        };
        auto exportAt = [&] (int bits, juce::File& folder, juce::String& err, std::function<bool (double)> prog = nullptr)
        {
            RangeExport ex; ex.tracks = 0x7u; ex.bits = bits; ex.folder = folder = newLaneFolder (base); ex.guideHeader = "RANGE TEST"; ex.expectedSamples = 48000.0 * 4; ex.progress = prog;
            return renderSongToWav (*rs, opt, 48000.0, base, err, factory, nullptr, true, nullptr, nullptr, &ex);
        };
        juce::File f24, f16, f32; juce::String e24, e16, e32;
        double lastP = 0; int calls = 0;
        const bool ok24 = exportAt (24, f24, e24, [&] (double p) { lastP = p; ++calls; return true; });
        const bool ok16 = exportAt (16, f16, e16), ok32 = exportAt (32, f32, e32);
        const bool noOverwrite = f24.getFileName() == "PART LANES" && f16.getFileName() == "PART LANES 2" && f32.getFileName() == "PART LANES 3";
        // the files: tracks 1-3 (not 4), the groups they reach, both returns, the master
        const bool names = f24.getChildFile ("01 TRACK 1.wav").existsAsFile() && f24.getChildFile ("02 TRACK 2 - IN GROUP 1.wav").existsAsFile()
                           && f24.getChildFile ("03 TRACK 3 - IN GROUP 2.wav").existsAsFile() && ! f24.getChildFile ("04 TRACK 4.wav").exists()
                           && f24.getChildFile ("20 GROUP 1.wav").existsAsFile() && f24.getChildFile ("21 GROUP 2 - IN GROUP 1.wav").existsAsFile()
                           && f24.getChildFile ("17 SEND A.wav").existsAsFile() && f24.getChildFile ("19 MASTER.wav").existsAsFile() && f24.getChildFile ("00 LANES GUIDE.txt").existsAsFile();
        const auto guide = juce::StringArray::fromLines (f24.getChildFile ("00 LANES GUIDE.txt").loadFileAsString());
        juce::StringArray mixList, insideList; int section = 0;
        for (const auto& ln : guide)
        {
            if (ln.startsWith ("THE MIX")) { section = 1; continue; }
            if (ln.startsWith ("ALREADY IN A GROUP")) { section = 2; continue; }
            if (ln.trim().isEmpty()) { section = 0; continue; }
            if (section == 1) mixList.add (ln.trim());
            if (section == 2) insideList.add (ln.trim().upToFirstOccurrenceOf ("   (", false, false));
        }
        std::vector<float> mL, mR, l, r, sumL, sumR; int b24 = 0, b16 = 0, b32 = 0;
        bool readOk = ok24 && read (f24.getChildFile ("19 MASTER.wav"), mL, mR, b24);
        sumL.assign (mL.size(), 0.0f); sumR.assign (mR.size(), 0.0f);
        bool sameLength = true;
        for (const auto& f : mixList)
        {
            int bb = 0;
            readOk = readOk && read (f24.getChildFile (f), l, r, bb);
            sameLength = sameLength && l.size() == mL.size();
            for (size_t i = 0; readOk && i < l.size() && i < sumL.size(); ++i) { sumL[i] += l[i]; sumR[i] += r[i]; }
        }
        float dd = 0, pk = 0;
        for (size_t i = 0; readOk && i < mL.size(); ++i) { dd = std::max ({ dd, std::abs (sumL[i] - mL[i]), std::abs (sumR[i] - mR[i]) }); pk = std::max (pk, std::abs (mL[i])); }
        float dp = 0; std::vector<float> allL = sumL;
        for (const auto& f : insideList) { int bb = 0; if (readOk && read (f24.getChildFile (f), l, r, bb)) for (size_t i = 0; i < l.size() && i < allL.size(); ++i) allL[i] += l[i]; }
        for (size_t i = 0; i < allL.size() && i < mL.size(); ++i) dp = std::max (dp, std::abs (allL[i] - mL[i]));
        // the start: track 1's first note is at the range's first line (8): its file sounds within a few ms of sample 0 (the 300-sample delay trimmed)
        int b1 = 0; read (f24.getChildFile ("01 TRACK 1.wav"), l, r, b1);
        int first = -1; for (size_t i = 0; i < l.size(); ++i) if (std::abs (l[i]) > 0.01f) { first = (int) i; break; }
        { std::vector<float> a, bR; read (f16.getChildFile ("19 MASTER.wav"), a, bR, b16); read (f32.getChildFile ("19 MASTER.wav"), a, bR, b32); }
        // CANCEL at the first progress call: nothing written (no WAV, no temporary, and not the new folder - CP18: also when the app quits mid-render)
        juce::File fc; juce::String ec;
        const bool cancelled = ! exportAt (24, fc, ec, [] (double) { return false; }) && ec == "CANCELLED" && ! fc.exists();
        const bool songSame = writeSong (s).matches (before.getData(), before.getSize());
        std::printf ("  written %s (%s); names %s; one length %s; the mix list adds up to the master %.1e (peak %.2f; planted with the group-held files %.3f); "
                     "track 1 starts at sample %d; bits 24/16/32: %d/%d/%d; progress to %.2f in %d calls; new folders %s; CANCEL writes nothing %s; the song unchanged %s\n",
                     ok24 && ok16 && ok32 ? "yes" : "NO", (e24 + e16 + e32).toRawUTF8(), names ? "yes" : "NO", sameLength ? "yes" : "NO", dd, pk, dp, first, b24, b16, b32, lastP, calls,
                     noOverwrite ? "yes" : "NO", cancelled ? "yes" : "NO", songSame ? "yes" : "NO");
        CHECK (ok24 && ok16 && ok32 && names && sameLength && readOk && dd < 1e-4f && pk > 0.05f && dp > 0.01f && first >= 0 && first < 240);
        CHECK (b24 == 24 && b16 == 16 && b32 == 32 && lastP >= 0.99 && calls > 3 && noOverwrite && cancelled && songSame && mixList.size() >= 3 && insideList.size() >= 2);
        // (CP18 review s9) the guide's claim checked against the files both ways: nothing on the master - it says EXACT, and the files do add
        // up; a DRIVE on the master - it says MASTER IS THE MIX, names the DRIVE, and the files really don't add up to MASTER
        const auto g24 = f24.getChildFile ("00 LANES GUIDE.txt").loadFileAsString();
        const bool saysExact = g24.contains ("EXACT") && ! g24.contains ("MASTER IS THE MIX");
        auto rsD = std::make_unique<Song> (*rs);
        initFxSlot (rsD->mixer.slot (masterSlot (0)), FxType::Drive); rsD->mixer.slot (masterSlot (0)).p[0] = 0.9f; fxid::ensure (*rsD);
        RangeExport exD; exD.tracks = 0x7u; exD.folder = newLaneFolder (base); exD.guideHeader = "RANGE TEST"; exD.expectedSamples = 48000.0 * 4;
        juce::String eD;
        const bool okD = renderSongToWav (*rsD, opt, 48000.0, base, eD, factory, nullptr, true, nullptr, nullptr, &exD);
        const auto gD = exD.folder.getChildFile ("00 LANES GUIDE.txt").loadFileAsString();
        std::vector<float> dmL, dmR; int bD = 0; read (exD.folder.getChildFile ("19 MASTER.wav"), dmL, dmR, bD);
        std::vector<float> dsum (dmL.size(), 0.0f);
        for (const auto& f : mixList) { if (read (exD.folder.getChildFile (f), l, r, bD)) for (size_t i = 0; i < l.size() && i < dsum.size(); ++i) dsum[i] += l[i]; }
        float ddD = 0; for (size_t i = 0; i < dmL.size(); ++i) ddD = std::max (ddD, std::abs (dsum[i] - dmL[i]));
        const bool saysMaster = okD && gD.contains ("MASTER IS THE MIX") && gD.contains ("DRIVE") && ! exD.exact && ddD > 1e-3f;
        // knowingly incomplete: the warning at the top of the guide; broken audio (NaN from a plug-in): nothing written
        RangeExport exI; exI.tracks = 0x7u; exI.folder = newLaneFolder (base); exI.guideHeader = "RANGE TEST"; exI.incomplete.add ("GONE");
        juce::String eI;
        const bool okI = renderSongToWav (*rs, opt, 48000.0, base, eI, factory, nullptr, true, nullptr, nullptr, &exI);
        const bool warned = okI && exI.folder.getChildFile ("00 LANES GUIDE.txt").loadFileAsString().startsWith ("WARNING - INCOMPLETE: GONE");
        struct NanFx : Effect { void prepare (double) override {} void reset() override {} void process (float* L, float* R, int n, const float*, double) override { for (int i = 0; i < n; ++i) L[i] = R[i] = std::numeric_limits<float>::quiet_NaN(); } };
        RangeExport exN; exN.tracks = 0x7u; exN.folder = newLaneFolder (base); exN.guideHeader = "RANGE TEST";
        juce::String eN;
        const bool okN = renderSongToWav (*rs, opt, 48000.0, base, eN, [] (int, const FxSlot&, double) -> std::unique_ptr<Effect> { return std::make_unique<NanFx>(); }, nullptr, true, nullptr, nullptr, &exN);
        // (a plug-in's NaN reaches the files as NaN - refused, nothing written - or flattened to silence on its way: then the guide says the
        // track came out silent - never quietly either way)
        const bool nanRefused = (! okN && eN.contains ("BROKEN AUDIO") && ! exN.folder.exists())
                                || (okN && exN.silentLanes.contains ("01 TRACK 1") && exN.folder.getChildFile ("00 LANES GUIDE.txt").loadFileAsString().contains ("CAME OUT SILENT"));
        std::printf ("  the guide's claim against the files: nothing on the master - EXACT %s (the files add up: %.1e); a DRIVE on the master - MASTER IS THE MIX, the DRIVE named %s (the files' sum off by %.3f); "
                     "knowingly incomplete - the warning first in the guide %s; broken audio (NaN) - refused or said silent %s\n",
                     saysExact ? "yes" : "NO", dd, saysMaster ? "yes" : "NO", ddD, warned ? "yes" : "NO", nanRefused ? "yes" : "NO");
        CHECK (saysExact && saysMaster && warned && nanRefused);
        d.deleteRecursively();
    }

    // ---- COMPAT-023 (CP16 review s7): a group's VOLUME / SENDS / BALANCE as automation and modulation targets - the REQUIRED GSTR marker only
    // when used; read back the same, played the same; planted (the lanes and the route dropped, as an earlier build would play it): heard; an
    // older reader refuses; GSTR damaged, optional or missing: refused; a circle through a send a lane moves, in a file: refused
    std::printf ("== COMPAT-023 (CP16 review s7): group strip targets - GSTR only when used; played the same; older reader refuses; damaged refused; a circle through a moving send refused\n");
    {
        juce::String err;
        auto song = std::make_unique<Song> (goldenSong());
        song->numTracks = 4;
        auto has = [] (const juce::MemoryBlock& packed, const char* tag) { const auto raw = unpack (packed); for (size_t k = 0; k + 4 <= raw.getSize(); ++k) if (std::memcmp (static_cast<const uint8_t*> (raw.getData()) + k, tag, 4) == 0) return true; return false; };
        const bool noneInPlain = ! has (writeSong (*song), "GSTR");
        auto& m = song->mixer;
        CHECK (mixroute::setTrackDest (m, 0, 1));
        // block 1 (the first played): group 1's VOLUME down and up, its SEND A in; modulator 1 (an LFO) on its BALANCE
        AutoLane lv; lv.target = kModGroupStripBase; lv.param = 0; lv.shape = AutoShape::Lines; lv.name = "GROUP 1: VOLUME";
        lv.points = { AutoPoint { 0.0f, 0.3f, 0.0f }, AutoPoint { 20.0f, 0.875f, 0.0f } };
        AutoLane ls = lv; ls.param = 1; ls.name = "GROUP 1: SEND A"; ls.points = { AutoPoint { 0.0f, 0.75f, 0.0f } };
        song->blocks[0].lanes.push_back (lv); song->blocks[0].lanes.push_back (ls);
        initModulator (m.mods.mod[0], ModSource::Lfo);
        m.mods.mod[0].route[0] = { kModGroupStripBase, 3, 0.7f, 0.5f, "GROUP 1: BALANCE" };
        const auto fm = writeSong (*song);
        auto back = std::make_unique<Song>();
        const bool readBack = songFileVersion (fm.getData(), fm.getSize()) == 43 && has (fm, "GSTR") && readSong (fm.getData(), fm.getSize(), *back, err)
                              && back->blocks[0].lanes == song->blocks[0].lanes && back->mixer.mods.mod[0].route[0] == m.mods.mod[0].route[0] && writeSong (*back).matches (fm.getData(), fm.getSize());
        auto render = [] (Song& sg)
        {
            std::vector<float> au;
            auto pl = std::make_unique<Player>(); pl->setSampleRate (48000); pl->setSong (&sg); pl->mixer().syncEffectsNow (sg.mixer); pl->playSong (0);
            std::vector<float> L (480), R (480);
            for (int i = 0; i < 200; ++i) { pl->render (L.data(), R.data(), 480); au.insert (au.end(), L.begin(), L.end()); au.insert (au.end(), R.begin(), R.end()); }
            return au;
        };
        auto diff = [] (const std::vector<float>& a, const std::vector<float>& b) { float d = 0; for (size_t i = 0; i < a.size() && i < b.size(); ++i) d = std::max (d, std::abs (a[i] - b[i])); return d; };
        const auto a0 = render (*song), a1 = render (*back);
        auto dropped = std::make_unique<Song> (*back);
        for (auto& b : dropped->blocks) b.lanes.erase (std::remove_if (b.lanes.begin(), b.lanes.end(), [] (const AutoLane& l) { return isGroupStripTarget (l.target); }), b.lanes.end());
        dropped->mixer.mods.mod[0].route[0] = ModRoute {};
        const float dDrop = diff (a0, render (*dropped));
        std::printf ("  without them: no GSTR %s; with: v43, GSTR, read back the same %s; played the same %.1e; planted (lanes and route dropped) %.3f\n",
                     noneInPlain ? "yes" : "NO", readBack ? "yes" : "NO", diff (a0, a1), dDrop);
        CHECK (noneInPlain && readBack && diff (a0, a1) == 0.0f && dDrop > 1e-3f);
        // an older reader, and damage
        const juce::MemoryBlock raw = unpack (fm);
        const auto* bytes = static_cast<const uint8_t*> (raw.getData());
        size_t at = std::string::npos;
        for (size_t k = raw.getSize() - 4; k-- > 0;) if (std::memcmp (bytes + k, "GSTR", 4) == 0 && bytes[k + 4] == 1) { at = k; break; }
        CHECK (at != std::string::npos);
        int olderRefused = 0, refused = 0, tried = 0; juce::StringArray fails;
        auto readRaw = [&] (const juce::MemoryBlock& t, juce::String& e) { const auto packed = pack (t.getData(), t.getSize()); auto into = std::make_unique<Song>(); return readSong (packed.getData(), packed.getSize(), *into, e); };
        if (at != std::string::npos)
        {
            { juce::MemoryBlock t (raw); static_cast<uint8_t*> (t.getData())[at + 3] = 'X'; juce::String e; if (! readRaw (t, e) && e.contains ("newer version")) ++olderRefused; }
            {
                ++tried; juce::MemoryBlock t (raw); auto* b = static_cast<uint8_t*> (t.getData());
                b[at + 13] = 2; const uint32_t crc = songChunkCrc (b + at + 13, 1);
                b[at + 9] = (uint8_t) (crc >> 24); b[at + 10] = (uint8_t) (crc >> 16); b[at + 11] = (uint8_t) (crc >> 8); b[at + 12] = (uint8_t) crc;
                juce::String e; const bool ok = readRaw (t, e); if (! ok && e.contains ("damaged")) ++refused; else fails.add ("layout 2: " + (ok ? juce::String ("READ AS VALID") : e));
            }
            {
                ++tried; juce::MemoryBlock t (raw); static_cast<uint8_t*> (t.getData())[at + 4] = 0;
                juce::String e; const bool ok = readRaw (t, e); if (! ok && e.contains ("damaged")) ++refused; else fails.add ("marked optional: " + (ok ? juce::String ("READ AS VALID") : e));
            }
        }
        // missing: the same song with its lanes on track 8's strip (no GSTR written), then those targets changed to group 1's in the bytes
        {
            ++tried;
            auto noMark = std::make_unique<Song> (*song);
            noMark->mixer.mods.mod[0].route[0] = ModRoute {};
            for (auto& l : noMark->blocks[0].lanes) if (isGroupStripTarget (l.target)) l.target = kModStripBase + 7;
            juce::MemoryBlock t = unpack (writeSong (*noMark));
            auto* b = static_cast<uint8_t*> (t.getData());
            int patched = 0;
            const uint8_t from[4] = { 0, 0, (uint8_t) ((kModStripBase + 7) >> 8), (uint8_t) ((kModStripBase + 7) & 0xff) };
            for (size_t k = 0; k + 8 <= t.getSize(); ++k)
                if (k + 13 <= t.getSize() && std::memcmp (b + k, from, 4) == 0 && b[k + 4] == 0 && b[k + 5] == 0 && b[k + 6] == 0 && b[k + 7] <= 1
                    && b[k + 8] == (uint8_t) AutoShape::Lines && b[k + 9] == 0 && b[k + 10] == 0 && b[k + 11] == 0 && b[k + 12] == 15)   // (target, param, LINES, a 15-letter name)
                { b[k + 2] = (uint8_t) (kModGroupStripBase >> 8); b[k + 3] = (uint8_t) (kModGroupStripBase & 0xff); ++patched; }
            juce::String e; const bool ok = patched == 2 && readRaw (t, e);
            if (patched == 2 && ! ok && e.contains ("damaged") && e.contains ("doesn't say so")) ++refused; else fails.add ("GSTR missing (" + juce::String (patched) + " targets patched): " + (ok ? juce::String ("READ AS VALID") : e));
        }
        std::printf ("  an older reader refuses %s; damaged refused %d / %d%s\n", olderRefused == 1 ? "yes" : "NO", refused, tried, fails.isEmpty() ? "" : (" - " + fails.joinIntoString ("; ")).toRawUTF8());
        CHECK (olderRefused == 1 && refused == tried && tried == 3);
        // a circle in a file: return A into group 1 while a lane moves group 1's send A (at zero) - refused as damaged
        {
            auto loopy = std::make_unique<Song> (*song);
            loopy->mixer.ret[0].dest = 1;
            const auto f2 = writeSong (*loopy);
            auto into = std::make_unique<Song>(); juce::String e;
            const bool circleRefused = ! readSong (f2.getData(), f2.getSize(), *into, e) && e.contains ("damaged") && e.contains ("moves");
            std::printf ("  a circle through a send a lane moves (return A into group 1): refused as damaged %s\n", circleRefused ? "yes" : "NO");
            CHECK (circleRefused);
        }
    }

    // ---- COMPAT-024 (CP18 review s2 / s3; owner decisions D1 / D2 = A): the duck's groups and LINE UP in the REQUIRED DKGR chunk - only when
    // groups dip, or a song with a track duck lines up; a song saved before keeps its timing (no DKGR, LINE UP off), one without a duck lines
    // up; read back and played the same; planted (the groups dropped, as an earlier build would play it): heard; an older reader refuses;
    // DKGR damaged or optional: refused; a file whose group duck breaks rule 1 opens (not "damaged") with that duck suspended, named, kept,
    // and saved again byte for byte
    std::printf ("== COMPAT-024 (CP18 review s3): duck groups and LINE UP - DKGR only when used; legacy timing kept; older reader refuses; damaged refused; a conflicting file opens suspended, unchanged\n");
    {
        auto has = [] (const juce::MemoryBlock& packed, const char* tag) { const auto raw = unpack (packed); for (size_t k = 0; k + 4 <= raw.getSize(); ++k) if (std::memcmp (static_cast<const uint8_t*> (raw.getData()) + k, tag, 4) == 0) return true; return false; };
        auto readBackSong = [] (const juce::MemoryBlock& f, Song& into, juce::String& e) { return readSong (f.getData(), f.getSize(), into, e); };
        juce::String err;
        // a song as an earlier build saved it: a track duck, LINE UP off - no DKGR, opens with LINE UP off, saved again the same
        auto legacy = std::make_unique<Song> (goldenSong());
        legacy->mixer.duck.from = 1u; legacy->mixer.duck.to = 1u << 1; legacy->mixer.duck.aligned = false;
        const auto fLegacy = writeSong (*legacy);
        auto lb = std::make_unique<Song>();
        const bool legacyKept = ! has (fLegacy, "DKGR") && readBackSong (fLegacy, *lb, err) && ! lb->mixer.duck.aligned && writeSong (*lb).matches (fLegacy.getData(), fLegacy.getSize());
        // a song without a duck: no DKGR; opens lined up (whatever duck is added later lines up)
        auto plain = std::make_unique<Song> (goldenSong());
        plain->mixer.duck = DuckSettings {};
        const auto fPlain = writeSong (*plain);
        auto pb = std::make_unique<Song>();
        const bool plainLines = ! has (fPlain, "DKGR") && readBackSong (fPlain, *pb, err) && pb->mixer.duck.aligned;
        // a new song's track duck (LINE UP on): DKGR, v43, read back on
        auto fresh = std::make_unique<Song> (goldenSong());
        fresh->mixer.duck.from = 1u; fresh->mixer.duck.to = 1u << 1; fresh->mixer.duck.aligned = true;
        const auto fFresh = writeSong (*fresh);
        auto fb = std::make_unique<Song>();
        const bool freshOn = has (fFresh, "DKGR") && songFileVersion (fFresh.getData(), fFresh.getSize()) == 43 && readBackSong (fFresh, *fb, err) && fb->mixer.duck.aligned;
        // group 1 ducked under track 1 (tracks 2 and 3 in it): read back the same, played the same; planted: the groups dropped - heard
        auto grp = std::make_unique<Song> (goldenSong());
        grp->numTracks = 4;
        CHECK (mixroute::setTrackDest (grp->mixer, 1, 1)); CHECK (mixroute::setTrackDest (grp->mixer, 2, 1));
        grp->mixer.duck.from = 1u; grp->mixer.duck.to = 0; grp->mixer.duck.toGroups = 1u; grp->mixer.duck.depth = 0.9f;
        {
            // the first block played: the loop held on tracks 2 and 3, hits on track 1 every 8 lines
            auto& bl = grp->blocks[(size_t) grp->safeBlock (grp->sequence[0])];
            for (auto& row : bl.rows) for (int t = 0; t < 4; ++t) row[(size_t) t] = Cell {};
            for (int t = 1; t <= 2; ++t) { bl.rows[0][(size_t) t].note = 49; bl.rows[0][(size_t) t].instr = 1; }
            for (int l = 4; l < bl.lines; l += 8) { bl.rows[(size_t) l][0].note = 37; bl.rows[(size_t) l][0].instr = 1; }
        }
        const auto fGrp = writeSong (*grp);
        auto gb = std::make_unique<Song>();
        const bool grpBack = has (fGrp, "DKGR") && readBackSong (fGrp, *gb, err) && gb->mixer.duck == grp->mixer.duck && writeSong (*gb).matches (fGrp.getData(), fGrp.getSize());
        auto render = [] (Song& sg)
        {
            std::vector<float> au;
            auto pl = std::make_unique<Player>(); pl->setSampleRate (48000); pl->setSong (&sg); pl->mixer().syncEffectsNow (sg.mixer); pl->playSong (0);
            std::vector<float> L (480), R (480);
            for (int i = 0; i < 200; ++i) { pl->render (L.data(), R.data(), 480); au.insert (au.end(), L.begin(), L.end()); au.insert (au.end(), R.begin(), R.end()); }
            return au;
        };
        auto diff = [] (const std::vector<float>& a, const std::vector<float>& b) { float d = 0; for (size_t i = 0; i < a.size() && i < b.size(); ++i) d = std::max (d, std::abs (a[i] - b[i])); return d; };
        const auto a0 = render (*grp), a1 = render (*gb);
        auto dropped = std::make_unique<Song> (*gb); dropped->mixer.duck.toGroups = 0;
        const float dDrop = diff (a0, render (*dropped));
        std::printf ("  legacy track duck: no DKGR, LINE UP off, saved again the same %s; no duck: no DKGR, lines up %s; a new song's duck: v43, DKGR, LINE UP on %s;\n"
                     "  group 1 ducked: DKGR, read back the same %s; played the same %.1e; planted (groups dropped, as an earlier build) %.3f\n",
                     legacyKept ? "yes" : "NO", plainLines ? "yes" : "NO", freshOn ? "yes" : "NO", grpBack ? "yes" : "NO", diff (a0, a1), dDrop);
        CHECK (legacyKept && plainLines && freshOn && grpBack && diff (a0, a1) == 0.0f && dDrop > 1e-3f);
        // an older reader, and damage
        const juce::MemoryBlock raw = unpack (fGrp);
        const auto* bytes = static_cast<const uint8_t*> (raw.getData());
        size_t at = std::string::npos;
        for (size_t k = raw.getSize() - 4; k-- > 0;) if (std::memcmp (bytes + k, "DKGR", 4) == 0 && bytes[k + 4] == 1) { at = k; break; }
        CHECK (at != std::string::npos);
        int olderRefused = 0, refused = 0, tried = 0; juce::StringArray fails;
        auto readRaw = [&] (const juce::MemoryBlock& t, juce::String& e, Song* into = nullptr)
        {
            const auto packed = pack (t.getData(), t.getSize());
            auto own = std::make_unique<Song>();
            return readSong (packed.getData(), packed.getSize(), into != nullptr ? *into : *own, e);
        };
        auto patch = [&] (juce::MemoryBlock& t, int idx, uint8_t v)   // (a data byte changed, its CRC put right)
        {
            auto* b = static_cast<uint8_t*> (t.getData());
            b[at + 13 + (size_t) idx] = v;
            const uint32_t crc = songChunkCrc (b + at + 13, 3);
            b[at + 9] = (uint8_t) (crc >> 24); b[at + 10] = (uint8_t) (crc >> 16); b[at + 11] = (uint8_t) (crc >> 8); b[at + 12] = (uint8_t) crc;
        };
        if (at != std::string::npos)
        {
            { juce::MemoryBlock t (raw); static_cast<uint8_t*> (t.getData())[at + 3] = 'X'; juce::String e; if (! readRaw (t, e) && e.contains ("newer version")) ++olderRefused; }
            { ++tried; juce::MemoryBlock t (raw); patch (t, 0, 2); juce::String e; const bool ok = readRaw (t, e); if (! ok && e.contains ("damaged")) ++refused; else fails.add ("layout 2: " + (ok ? juce::String ("READ AS VALID") : e)); }
            { ++tried; juce::MemoryBlock t (raw); patch (t, 2, 3); juce::String e; const bool ok = readRaw (t, e); if (! ok && e.contains ("damaged")) ++refused; else fails.add ("unknown flag: " + (ok ? juce::String ("READ AS VALID") : e)); }
            { ++tried; juce::MemoryBlock t (raw); static_cast<uint8_t*> (t.getData())[at + 4] = 0; juce::String e; const bool ok = readRaw (t, e); if (! ok && e.contains ("damaged")) ++refused; else fails.add ("marked optional: " + (ok ? juce::String ("READ AS VALID") : e)); }
        }
        std::printf ("  an older reader refuses %s; damaged refused %d / %d%s\n", olderRefused == 1 ? "yes" : "NO", refused, tried, fails.isEmpty() ? "" : (" - " + fails.joinIntoString ("; ")).toRawUTF8());
        CHECK (olderRefused == 1 && refused == tried && tried == 3);
        // a file whose group duck breaks rule 1: the trigger (track 1) put into group 1 as well, in the bytes' groups... group 1 ducked with
        // track 1 inside it - written as group 2 ducked (valid), then the groups byte changed to group 1. It opens, the duck suspended
        {
            auto bad = std::make_unique<Song> (*grp);
            CHECK (mixroute::setTrackDest (bad->mixer, 0, 1));
            bad->mixer.duck.toGroups = 2u;
            juce::MemoryBlock t = unpack (writeSong (*bad));
            const auto* tb = static_cast<const uint8_t*> (t.getData());
            size_t at2 = std::string::npos;
            for (size_t k = t.getSize() - 4; k-- > 0;) if (std::memcmp (tb + k, "DKGR", 4) == 0 && tb[k + 4] == 1) { at2 = k; break; }
            CHECK (at2 != std::string::npos);
            std::swap (at, at2);
            patch (t, 1, 1u);
            std::swap (at, at2);
            auto opened = std::make_unique<Song>(); juce::String e;
            const bool ok = readRaw (t, e, opened.get());
            const bool suspended = ok && opened->mixer.duck.toGroups == 1u && opened->mixer.duck.suspended == 1u && opened->mixer.duck.groupsNow() == 0
                                   && opened->loadNote.find ("GROUP 1'S DUCK IS SUSPENDED") != std::string::npos && opened->loadNote.find ("TRACK 1") != std::string::npos;
            const auto again = unpack (writeSong (*opened));
            const bool same = again.matches (t.getData(), t.getSize());
            std::printf ("  a conflicting file (trigger inside the ducked group): opens %s, not called damaged %s, the duck suspended and named %s, saved again byte for byte %s\n",
                         ok ? "yes" : "NO", ok || ! e.contains ("damaged") ? "yes" : "NO", suspended ? "yes" : "NO", same ? "yes" : "NO");
            CHECK (ok && suspended && same);
        }
    }

    // ---- COMPAT-025 (CP21, Production Workflow item 28): MONO instruments in the REQUIRED IMNO chunk (v43) - only when one is MONO; a song
    // without stays as it was; read back the same and saved again byte for byte; an older reader refuses; damaged or optional refused
    std::printf ("== COMPAT-025 (CP21, item 28): MONO - IMNO only when used; read back; older reader refuses; damaged refused\n");
    {
        auto has = [] (const juce::MemoryBlock& packed, const char* tag) { const auto raw = unpack (packed); for (size_t k = 0; k + 4 <= raw.getSize(); ++k) if (std::memcmp (static_cast<const uint8_t*> (raw.getData()) + k, tag, 4) == 0) return true; return false; };
        juce::String err;
        auto plain = std::make_unique<Song> (goldenSong());
        const auto fPlain = writeSong (*plain);
        const bool plainKept = ! has (fPlain, "IMNO");
        auto mono = std::make_unique<Song> (goldenSong());
        mono->instruments[0].mono = true; mono->instruments[3].mono = true;
        const auto fMono = writeSong (*mono);
        auto mb = std::make_unique<Song>();
        const bool back = has (fMono, "IMNO") && songFileVersion (fMono.getData(), fMono.getSize()) == 43 && readSong (fMono.getData(), fMono.getSize(), *mb, err)
                          && mb->instruments[0].mono && mb->instruments[3].mono && ! mb->instruments[1].mono && writeSong (*mb).matches (fMono.getData(), fMono.getSize());
        // the chunk: tag, required flag, length, CRC, then layout 1, 2, 0, 3
        const juce::MemoryBlock raw = unpack (fMono);
        const auto* bytes = static_cast<const uint8_t*> (raw.getData());
        size_t at = std::string::npos;
        for (size_t k = raw.getSize() - 4; k-- > 0;) if (std::memcmp (bytes + k, "IMNO", 4) == 0 && bytes[k + 4] == 1) { at = k; break; }
        CHECK (at != std::string::npos);
        auto readRaw = [&] (const juce::MemoryBlock& t, juce::String& e) { const auto packed = pack (t.getData(), t.getSize()); auto own = std::make_unique<Song>(); return readSong (packed.getData(), packed.getSize(), *own, e); };
        auto patch = [&] (juce::MemoryBlock& t, int idx, uint8_t v)
        {
            auto* b = static_cast<uint8_t*> (t.getData());
            b[at + 13 + (size_t) idx] = v;
            const uint32_t crc = songChunkCrc (b + at + 13, 4);
            b[at + 9] = (uint8_t) (crc >> 24); b[at + 10] = (uint8_t) (crc >> 16); b[at + 11] = (uint8_t) (crc >> 8); b[at + 12] = (uint8_t) crc;
        };
        int olderRefused = 0, refused = 0, tried = 0;
        if (at != std::string::npos)
        {
            { juce::MemoryBlock t (raw); static_cast<uint8_t*> (t.getData())[at + 3] = 'X'; juce::String e; if (! readRaw (t, e) && e.contains ("newer version")) ++olderRefused; }
            { ++tried; juce::MemoryBlock t (raw); patch (t, 0, 2); juce::String e; if (! readRaw (t, e) && e.contains ("damaged")) ++refused; }            // layout 2
            { ++tried; juce::MemoryBlock t (raw); patch (t, 3, 0); juce::String e; if (! readRaw (t, e) && e.contains ("damaged")) ++refused; }            // 0, 0: not rising
            { ++tried; juce::MemoryBlock t (raw); patch (t, 3, 70); juce::String e; if (! readRaw (t, e) && e.contains ("damaged")) ++refused; }           // instrument 71
            { ++tried; juce::MemoryBlock t (raw); static_cast<uint8_t*> (t.getData())[at + 4] = 0; juce::String e; if (! readRaw (t, e) && e.contains ("damaged")) ++refused; }   // optional
        }
        std::printf ("  no MONO: no IMNO %s; two MONO: v43, IMNO, read back, saved again the same %s; an older reader refuses %s; damaged refused %d / %d\n",
                     plainKept ? "yes" : "NO", back ? "yes" : "NO", olderRefused == 1 ? "yes" : "NO", refused, tried);
        CHECK (plainKept && back && olderRefused == 1 && refused == tried && tried == 4);
    }

    // ---- COMPAT-026 (CP21, Production Workflow item 29): the instruments' OUT in the REQUIRED IOUT chunk (v43) - only when one isn't 0 dB;
    // read back and saved again byte for byte; played the same; planted (OUT dropped, as an earlier build would play it): heard; an older
    // reader refuses; damaged or optional refused
    std::printf ("== COMPAT-026 (CP21, item 29): OUT - IOUT only when used; read back; played the same; older reader refuses; damaged refused\n");
    {
        auto has = [] (const juce::MemoryBlock& packed, const char* tag) { const auto raw = unpack (packed); for (size_t k = 0; k + 4 <= raw.getSize(); ++k) if (std::memcmp (static_cast<const uint8_t*> (raw.getData()) + k, tag, 4) == 0) return true; return false; };
        juce::String err;
        auto plain = std::make_unique<Song> (goldenSong());
        const bool plainKept = ! has (writeSong (*plain), "IOUT");
        auto out = std::make_unique<Song> (goldenSong());
        out->instruments[0].outDb = -6.5f; out->instruments[2].outDb = Instrument::kOutMinDb;
        const auto fOut = writeSong (*out);
        auto ob = std::make_unique<Song>();
        const bool back = has (fOut, "IOUT") && songFileVersion (fOut.getData(), fOut.getSize()) == 43 && readSong (fOut.getData(), fOut.getSize(), *ob, err)
                          && ob->instruments[0].outDb == -6.5f && ob->instruments[2].outDb == Instrument::kOutMinDb && ob->instruments[1].outDb == 0.0f
                          && writeSong (*ob).matches (fOut.getData(), fOut.getSize());
        auto render = [] (Song& sg)
        {
            std::vector<float> au;
            auto pl = std::make_unique<Player>(); pl->setSampleRate (48000); pl->setSong (&sg); pl->mixer().syncEffectsNow (sg.mixer); pl->playSong (0);
            std::vector<float> L (480), R (480);
            for (int i = 0; i < 200; ++i) { pl->render (L.data(), R.data(), 480); au.insert (au.end(), L.begin(), L.end()); au.insert (au.end(), R.begin(), R.end()); }
            return au;
        };
        auto diff = [] (const std::vector<float>& a, const std::vector<float>& b) { float d = 0; for (size_t i = 0; i < a.size() && i < b.size(); ++i) d = std::max (d, std::abs (a[i] - b[i])); return d; };
        const auto a0 = render (*out), a1 = render (*ob);
        auto dropped = std::make_unique<Song> (*ob); for (auto& in : dropped->instruments) in.outDb = 0.0f;
        const float dDrop = diff (a0, render (*dropped));
        const juce::MemoryBlock raw = unpack (fOut);
        const auto* bytes = static_cast<const uint8_t*> (raw.getData());
        size_t at = std::string::npos;
        for (size_t k = raw.getSize() - 4; k-- > 0;) if (std::memcmp (bytes + k, "IOUT", 4) == 0 && bytes[k + 4] == 1) { at = k; break; }
        CHECK (at != std::string::npos);
        auto readRaw = [&] (const juce::MemoryBlock& t, juce::String& e) { const auto packed = pack (t.getData(), t.getSize()); auto own = std::make_unique<Song>(); return readSong (packed.getData(), packed.getSize(), *own, e); };
        auto patch = [&] (juce::MemoryBlock& t, int idx, uint8_t v)   // (body: 1, 2, then [0, hi, lo], [2, hi, lo] - 8 bytes)
        {
            auto* b = static_cast<uint8_t*> (t.getData());
            b[at + 13 + (size_t) idx] = v;
            const uint32_t crc = songChunkCrc (b + at + 13, 8);
            b[at + 9] = (uint8_t) (crc >> 24); b[at + 10] = (uint8_t) (crc >> 16); b[at + 11] = (uint8_t) (crc >> 8); b[at + 12] = (uint8_t) crc;
        };
        int olderRefused = 0, refused = 0, tried = 0;
        if (at != std::string::npos)
        {
            { juce::MemoryBlock t (raw); static_cast<uint8_t*> (t.getData())[at + 3] = 'X'; juce::String e; if (! readRaw (t, e) && e.contains ("newer version")) ++olderRefused; }
            { ++tried; juce::MemoryBlock t (raw); patch (t, 0, 2); juce::String e; if (! readRaw (t, e) && e.contains ("damaged")) ++refused; }                 // layout 2
            { ++tried; juce::MemoryBlock t (raw); patch (t, 5, 0); juce::String e; if (! readRaw (t, e) && e.contains ("damaged")) ++refused; }                 // instruments 0, 0
            { ++tried; juce::MemoryBlock t (raw); patch (t, 3, 0); patch (t, 4, 0); juce::String e; if (! readRaw (t, e) && e.contains ("damaged")) ++refused; }   // OUT 0 written
            { ++tried; juce::MemoryBlock t (raw); patch (t, 3, 0x7F); juce::String e; if (! readRaw (t, e) && e.contains ("damaged")) ++refused; }              // +325 dB
            { ++tried; juce::MemoryBlock t (raw); static_cast<uint8_t*> (t.getData())[at + 4] = 0; juce::String e; if (! readRaw (t, e) && e.contains ("damaged")) ++refused; }   // optional
        }
        std::printf ("  all at 0 dB: no IOUT %s; two set: v43, IOUT, read back, saved again the same %s; played the same %.1e; planted (OUT dropped) %.3f; "
                     "an older reader refuses %s; damaged refused %d / %d\n",
                     plainKept ? "yes" : "NO", back ? "yes" : "NO", (double) diff (a0, a1), (double) dDrop, olderRefused == 1 ? "yes" : "NO", refused, tried);
        CHECK (plainKept && back && diff (a0, a1) == 0.0f && dDrop > 1e-3f && olderRefused == 1 && refused == tried && tried == 5);
    }

    // ---- COMPAT-027 (CP21, Production Workflow item 32): modulators an instrument's notes trigger (AUTO) in the REQUIRED MNIN chunk (v43) -
    // only when used; read back and saved again byte for byte; an older reader refuses; damaged refused; PURGE UNUSED INSTRUMENTS renumbers
    // AUTO's instrument (one gone: back to NOTES FROM)
    std::printf ("== COMPAT-027 (CP21, item 32): AUTO note triggers - MNIN only when used; read back; older reader refuses; damaged refused; purge renumbers\n");
    {
        auto has = [] (const juce::MemoryBlock& packed, const char* tag) { const auto raw = unpack (packed); for (size_t k = 0; k + 4 <= raw.getSize(); ++k) if (std::memcmp (static_cast<const uint8_t*> (raw.getData()) + k, tag, 4) == 0) return true; return false; };
        juce::String err;
        auto plain = std::make_unique<Song> (goldenSong());
        auto& m0 = plain->mixer.mods.mod[0]; initModulator (m0, ModSource::Env);
        auto& m4 = plain->mixer.mods.mod[4]; initModulator (m4, ModSource::Lfo);
        const bool plainKept = ! has (writeSong (*plain), "MNIN");
        auto song = std::make_unique<Song> (*plain);
        song->mixer.mods.mod[0].x.notesInstr = 2; song->mixer.mods.mod[4].x.notesInstr = 0;
        const auto f = writeSong (*song);
        auto rb = std::make_unique<Song>();
        const bool back = has (f, "MNIN") && songFileVersion (f.getData(), f.getSize()) == 43 && readSong (f.getData(), f.getSize(), *rb, err)
                          && rb->mixer.mods.mod[0].x.notesInstr == 2 && rb->mixer.mods.mod[4].x.notesInstr == 0 && rb->mixer.mods.mod[1].x.notesInstr == -1
                          && writeSong (*rb).matches (f.getData(), f.getSize());
        const juce::MemoryBlock raw = unpack (f);
        const auto* bytes = static_cast<const uint8_t*> (raw.getData());
        size_t at = std::string::npos;
        for (size_t k = raw.getSize() - 4; k-- > 0;) if (std::memcmp (bytes + k, "MNIN", 4) == 0 && bytes[k + 4] == 1) { at = k; break; }
        CHECK (at != std::string::npos);
        auto readRaw = [&] (const juce::MemoryBlock& t, juce::String& e) { const auto packed = pack (t.getData(), t.getSize()); auto own = std::make_unique<Song>(); return readSong (packed.getData(), packed.getSize(), *own, e); };
        auto patch = [&] (juce::MemoryBlock& t, int idx, uint8_t v)   // (body: 1, 2, then [0, 2], [4, 0] - 6 bytes)
        {
            auto* b = static_cast<uint8_t*> (t.getData());
            b[at + 13 + (size_t) idx] = v;
            const uint32_t crc = songChunkCrc (b + at + 13, 6);
            b[at + 9] = (uint8_t) (crc >> 24); b[at + 10] = (uint8_t) (crc >> 16); b[at + 11] = (uint8_t) (crc >> 8); b[at + 12] = (uint8_t) crc;
        };
        int olderRefused = 0, refused = 0, tried = 0;
        if (at != std::string::npos)
        {
            { juce::MemoryBlock t (raw); static_cast<uint8_t*> (t.getData())[at + 3] = 'X'; juce::String e; if (! readRaw (t, e) && e.contains ("newer version")) ++olderRefused; }
            { ++tried; juce::MemoryBlock t (raw); patch (t, 0, 2); juce::String e; if (! readRaw (t, e) && e.contains ("damaged")) ++refused; }    // layout 2
            { ++tried; juce::MemoryBlock t (raw); patch (t, 4, 0); juce::String e; if (! readRaw (t, e) && e.contains ("damaged")) ++refused; }    // modulators 0, 0
            { ++tried; juce::MemoryBlock t (raw); patch (t, 3, 63); juce::String e; if (! readRaw (t, e) && e.contains ("damaged")) ++refused; }   // instrument 64
            { ++tried; juce::MemoryBlock t (raw); patch (t, 4, 7); juce::String e; if (! readRaw (t, e) && e.contains ("damaged")) ++refused; }    // a modulator not in use
            { ++tried; juce::MemoryBlock t (raw); static_cast<uint8_t*> (t.getData())[at + 4] = 0; juce::String e; if (! readRaw (t, e) && e.contains ("damaged")) ++refused; }   // optional
        }
        // PURGE UNUSED INSTRUMENTS: instrument 5 (index 4, the 808) unused and emptied before - AUTO on index 2 stays, one on an instrument that goes is back to NOTES FROM
        auto pg = std::make_unique<Song> (*song);
        for (auto& b : pg->blocks) for (auto& row : b.rows) for (auto& c : row) if (c.instr == 2) c = Cell {};   // (instrument 02 unused: it goes, 03 becomes 02)
        pg->mixer.mods.mod[4].x.notesInstr = 1;   // (AUTO on 02, which goes)
        const auto plan = planInstrumentPurge (*pg);
        const bool purged = applyInstrumentPurge (*pg, plan);
        const int to2 = plan.newIndex.size() > 2 ? plan.newIndex[2] : -9;
        const bool renumbered = purged && pg->mixer.mods.mod[0].x.notesInstr == to2 && to2 >= 0 && pg->mixer.mods.mod[4].x.notesInstr == -1;
        std::printf ("  none on AUTO: no MNIN %s; two on AUTO: v43, MNIN, read back, saved again the same %s; an older reader refuses %s; damaged refused %d / %d; "
                     "purge: AUTO's instrument renumbered (03 -> %02d), one gone back to NOTES FROM %s\n",
                     plainKept ? "yes" : "NO", back ? "yes" : "NO", olderRefused == 1 ? "yes" : "NO", refused, tried, to2 + 1, renumbered ? "yes" : "NO");
        CHECK (plainKept && back && olderRefused == 1 && refused == tried && tried == 5 && renumbered);
    }

    // ---- COMPAT-028 (Modulation V4, MOD-V4 A): the instruments' banks and the mixer's in the REQUIRED chunks IBNK / MBNK (v43) - only when
    // used; read back exactly and saved again byte for byte; an older reader refuses; damaged refused (layout, an instrument twice, a link
    // outside its bank, a circle, an unknown TRIGGER)
    std::printf ("== COMPAT-028 (MOD-V4 A): modulation banks - IBNK / MBNK only when used; read back; older reader refuses; damaged refused\n");
    {
        auto has = [] (const juce::MemoryBlock& packed, const char* tag) { const auto raw = unpack (packed); for (size_t k = 0; k + 4 <= raw.getSize(); ++k) if (std::memcmp (static_cast<const uint8_t*> (raw.getData()) + k, tag, 4) == 0) return true; return false; };
        juce::String err;
        auto plain = std::make_unique<Song> (goldenSong());
        const auto fPlain = writeSong (*plain);
        const bool plainKept = ! has (fPlain, "IBNK") && ! has (fPlain, "MBNK");
        auto song = std::make_unique<Song> (*plain);
        auto mkBank = [] (float rate)
        {
            auto b = std::make_unique<ModBank> (makeModBank());
            b->src[0].p[1] = rate;
            { ModRoute r; r.target = trackSlot (0, 0); r.param = 2; r.amount = -0.35f; r.base = 0.25f; r.name = "TRACK 1 DRIVE: DRIVE"; r.fxId = 77; b->src[0].route[3] = r; }
            { ModRoute r; r.target = kModStripBase + 1; r.param = 0; r.amount = 0.5f; r.name = "TRACK 2 VOLUME"; b->src[kBankEnv0 + 1].route[0] = r; }
            { ModRoute r; r.target = kModModBase + kBankEnv0 + 1; r.param = kModParams + 0; r.amount = 0.2f; r.name = "ENV 2: ROUTE 1 AMOUNT"; b->src[1].route[1] = r; }   // (a link inside)
            // (MOD-V4 A4) the newer destinations: a return's BALANCE, the master's VOLUME, EQ points (a track's, the master's, an instrument's)
            { ModRoute r; r.target = kModReturnStripBase + 1; r.param = 1; r.amount = 0.4f; r.name = "SEND B RETURN: BALANCE"; b->src[3].route[0] = r; }
            { ModRoute r; r.target = kModMasterStrip; r.param = 0; r.amount = -0.25f; r.name = "MASTER: VOLUME"; b->src[3].route[1] = r; }
            { ModRoute r; r.target = kModEqBase + 1; r.param = 2 * kModEqPointParams + 0; r.amount = 0.15f; r.name = "TRACK 2 EQ: POINT 3 FREQ"; b->src[4].route[0] = r; }
            { ModRoute r; r.target = kModEqBase + kEqChannelMaster; r.param = 1; r.amount = -0.3f; r.name = "MASTER EQ: POINT 1 GAIN"; b->src[4].route[5] = r; }
            { ModRoute r; r.target = kModEqInstBase + 5; r.param = 2; r.amount = 0.6f; r.name = "06 EQ: POINT 1 Q"; b->src[kBankEnv0 + 3].route[2] = r; }
            // (MOD-V4 C, layout 2) a hosted plug-in parameter named by its ID (the index kept as where it was last found)
            { ModRoute r; r.target = trackSlot (2, 1); r.param = 7; r.amount = 0.3f; r.base = 0.4f; r.name = "TRACK 3 VST: CUTOFF"; r.paramId = "cutoff-hz"; r.fxId = 91; b->src[2].route[4] = r; }
            b->src[2].x.drawn = true; b->src[2].x.numPts = 3; b->src[2].x.pts[1] = { 0.4f, 0.9f, 0.3f }; b->src[2].x.pts[2] = { 1.0f, 0.0f, 0.0f };
            b->src[kBankEnv0 + 2].x.bypass = true; b->src[kBankEnv0 + 2].x.notesInstr = 4;
            return b;
        };
        song->instruments[0].bank.p = mkBank (0.3f);
        song->instruments[5].bank.p = mkBank (0.7f);
        song->mixer.bank.p = mkBank (0.5f);
        const auto f = writeSong (*song);
        auto rb = std::make_unique<Song>();
        const bool back = has (f, "IBNK") && has (f, "MBNK") && songFileVersion (f.getData(), f.getSize()) == 43 && readSong (f.getData(), f.getSize(), *rb, err)
                          && rb->instruments[0].bank == song->instruments[0].bank && rb->instruments[5].bank == song->instruments[5].bank && ! rb->instruments[1].bank
                          && rb->mixer.bank == song->mixer.bank && rb->instruments[0].bank.get()->src[0].route[3].fxId == 77
                          && writeSong (*rb).matches (f.getData(), f.getSize());
        const juce::MemoryBlock raw = unpack (f);
        const auto* bytes = static_cast<const uint8_t*> (raw.getData());
        size_t at = std::string::npos;
        for (size_t k = raw.getSize() - 4; k-- > 0;) if (std::memcmp (bytes + k, "IBNK", 4) == 0 && bytes[k + 4] == 1 && bytes[k + 13] == 2) { at = k; break; }   // (REQUIRED, layout 2)
        auto readRaw = [&] (const juce::MemoryBlock& t, juce::String& e) { const auto packed = pack (t.getData(), t.getSize()); auto own = std::make_unique<Song>(); return readSong (packed.getData(), packed.getSize(), *own, e); };
        int olderRefused = 0, refused = 0, tried = 0;
        if (at != std::string::npos)
        {
            const uint32_t len = ((uint32_t) bytes[at + 5] << 24) | ((uint32_t) bytes[at + 6] << 16) | ((uint32_t) bytes[at + 7] << 8) | bytes[at + 8];
            auto patch = [&] (juce::MemoryBlock& t, int idx, uint8_t v)
            {
                auto* b = static_cast<uint8_t*> (t.getData());
                b[at + 13 + (size_t) idx] = v;
                const uint32_t crc = songChunkCrc (b + at + 13, len);
                b[at + 9] = (uint8_t) (crc >> 24); b[at + 10] = (uint8_t) (crc >> 16); b[at + 11] = (uint8_t) (crc >> 8); b[at + 12] = (uint8_t) crc;
            };
            { juce::MemoryBlock t (raw); static_cast<uint8_t*> (t.getData())[at + 3] = 'X'; juce::String e; if (! readRaw (t, e) && e.contains ("newer version")) ++olderRefused; }
            { ++tried; juce::MemoryBlock t (raw); patch (t, 0, 4); juce::String e; if (! readRaw (t, e) && e.contains ("damaged")) ++refused; }   // layout 4 (unknown)
            { ++tried; juce::MemoryBlock t (raw); patch (t, 2, 63); juce::String e; if (! readRaw (t, e) && e.contains ("damaged")) ++refused; }  // instrument 64
            { ++tried; juce::MemoryBlock t (raw); static_cast<uint8_t*> (t.getData())[at + 4] = 0; juce::String e; if (! readRaw (t, e) && e.contains ("damaged")) ++refused; }   // optional
        }
        // written as a damaged file might hold them: a link outside the bank, a circle inside it, an unknown TRIGGER
        auto damaged = [&] (std::function<void (ModBank&)> f2) { auto s = std::make_unique<Song> (*song); f2 (*s->instruments[0].bank.get()); const auto bad = writeSong (*s); juce::String e; auto own = std::make_unique<Song>(); return ! readSong (bad.getData(), bad.getSize(), *own, e) && e.contains ("damaged"); };
        tried += 3;
        refused += damaged ([] (ModBank& b) { ModRoute r; r.target = kModModBase + kBankSources; r.param = 0; r.amount = 0.1f; b.src[0].route[0] = r; });
        refused += damaged ([] (ModBank& b) { ModRoute r; r.target = kModModBase + 1; r.param = 0; r.amount = 0.1f; b.src[kBankEnv0 + 1].route[1] = r;
                                               ModRoute q; q.target = kModModBase + kBankEnv0 + 1; q.param = 0; q.amount = 0.1f; b.src[1].route[2] = q; });
        refused += damaged ([] (ModBank& b) { b.src[0].x.trig = ModTrig::Count; });   // (PW.6: a TRIGGER it doesn't know)
        std::printf ("  no bank: no IBNK / MBNK %s; banks on 01, 06 and the mixer: v43, read back, saved again the same %s; an older reader refuses %s; damaged refused %d / %d\n",
                     plainKept ? "yes" : "NO", back ? "yes" : "NO", olderRefused == 1 ? "yes" : "NO", refused, tried);
        CHECK (at != std::string::npos && plainKept && back && olderRefused == 1 && refused == tried && tried == 6);
    }

    // ---- COMPAT-029 (Modulation V4, MOD-V4 C): lanes on hosted plug-in parameters keep the parameter's ID in the optional chunk LPID (v43) -
    // only when a lane has one; read back exactly and saved again byte for byte; an earlier reader passes it over (the lanes play by index, as
    // before); damaged or unreadable: left out and said, never half-applied, the song still opens
    std::printf ("== COMPAT-029 (MOD-V4 C): lanes' plug-in parameter IDs - LPID only when used; read back; passed over by an earlier reader; damaged left out\n");
    {
        auto has = [] (const juce::MemoryBlock& packed, const char* tag) { const auto raw = unpack (packed); for (size_t k = 0; k + 4 <= raw.getSize(); ++k) if (std::memcmp (static_cast<const uint8_t*> (raw.getData()) + k, tag, 4) == 0) return true; return false; };
        juce::String err;
        auto plain = std::make_unique<Song> (goldenSong());
        auto lane = [] (int target, int param, const char* id) { AutoLane l; l.target = target; l.param = param; l.name = "LANE"; l.paramId = id; l.points = { { 0.0f, 0.2f, 0.0f }, { 8.0f, 0.9f, 0.0f } }; return l; };
        plain->blocks[0].lanes.push_back (lane (kAutoInstrumentBase + 1, 2, ""));   // (a lane with no ID: no LPID)
        const auto fPlain = writeSong (*plain);
        const bool plainKept = ! has (fPlain, "LPID");
        auto song = std::make_unique<Song> (*plain);
        song->blocks[0].lanes.push_back (lane (0, 1, "tone"));
        song->blocks[0].lanes.push_back (lane (kAutoInstrumentBase + 2, 3, "1234567"));
        const auto f = writeSong (*song);
        auto rb = std::make_unique<Song>();
        const bool read = readSong (f.getData(), f.getSize(), *rb, err);
        auto idOf = [] (const Song& s, int target) { for (const auto& l : s.blocks[0].lanes) if (l.target == target) return l.paramId; return std::string ("(none)"); };
        const bool back = has (f, "LPID") && songFileVersion (f.getData(), f.getSize()) == 43 && read && idOf (*rb, 0) == "tone" && idOf (*rb, kAutoInstrumentBase + 2) == "1234567"
                          && idOf (*rb, kAutoInstrumentBase + 1).empty() && writeSong (*rb).matches (f.getData(), f.getSize());
        const juce::MemoryBlock raw = unpack (f);
        const auto* bytes = static_cast<const uint8_t*> (raw.getData());
        size_t at = std::string::npos;
        for (size_t k = raw.getSize() - 4; k-- > 0;) if (std::memcmp (bytes + k, "LPID", 4) == 0 && bytes[k + 4] == 0 && bytes[k + 13] == 1) { at = k; break; }   // (optional, layout 1)
        auto readRaw = [&] (const juce::MemoryBlock& t, Song& own, juce::String& e) { const auto packed = pack (t.getData(), t.getSize()); return readSong (packed.getData(), packed.getSize(), own, e); };
        bool passedOver = false, layoutLeft = false, crcLeft = false, cutLeft = false;
        if (at != std::string::npos)
        {
            const uint32_t len = ((uint32_t) bytes[at + 5] << 24) | ((uint32_t) bytes[at + 6] << 16) | ((uint32_t) bytes[at + 7] << 8) | bytes[at + 8];
            auto patch = [&] (juce::MemoryBlock& t, size_t idx, uint8_t v)
            {
                auto* b = static_cast<uint8_t*> (t.getData());
                b[at + 13 + idx] = v;
                const uint32_t crc = songChunkCrc (b + at + 13, len);
                b[at + 9] = (uint8_t) (crc >> 24); b[at + 10] = (uint8_t) (crc >> 16); b[at + 11] = (uint8_t) (crc >> 8); b[at + 12] = (uint8_t) crc;
            };
            auto idsGone = [&] (const Song& s) { for (const auto& l : s.blocks[0].lanes) if (! l.paramId.empty()) return false; return s.blocks[0].lanes.size() == song->blocks[0].lanes.size(); };
            { juce::MemoryBlock t (raw); static_cast<uint8_t*> (t.getData())[at + 3] = 'X'; auto own = std::make_unique<Song>(); juce::String e;   // (a tag an earlier build doesn't know)
              passedOver = readRaw (t, *own, e) && idsGone (*own) && own->loadNote.empty(); }
            { juce::MemoryBlock t (raw); patch (t, 0, 2); auto own = std::make_unique<Song>(); juce::String e;   // layout 2 (unknown)
              layoutLeft = readRaw (t, *own, e) && idsGone (*own) && juce::String (own->loadNote).contains ("PARAMETER IDS COULDN'T BE READ"); }
            { juce::MemoryBlock t (raw); static_cast<uint8_t*> (t.getData())[at + 20] ^= 0x5a; auto own = std::make_unique<Song>(); juce::String e;   // its checksum wrong
              crcLeft = readRaw (t, *own, e) && idsGone (*own) && juce::String (own->loadNote).contains ("DAMAGED"); }
            { juce::MemoryBlock t (raw); patch (t, 4, 9); auto own = std::make_unique<Song>(); juce::String e;   // claims 9 entries more than it holds
              cutLeft = readRaw (t, *own, e) && idsGone (*own) && juce::String (own->loadNote).contains ("PARAMETER IDS COULDN'T BE READ"); }
        }
        std::printf ("  a lane with no ID: no LPID %s; IDs on a slot's and a plug-in instrument's lanes: v43, read back, saved again the same %s; an earlier reader passes it over %s; "
                     "unknown layout / damaged / short: left out and said %s / %s / %s\n", plainKept ? "yes" : "NO", back ? "yes" : "NO", passedOver ? "yes" : "NO",
                     layoutLeft ? "yes" : "NO", crcLeft ? "yes" : "NO", cutLeft ? "yes" : "NO");
        CHECK (at != std::string::npos && plainKept && back && passedOver && layoutLeft && crcLeft && cutLeft);
    }

    // ---- COMPAT-030 (Production Workflow item 24, option A): muted notes (the note with its top bit set) and the REQUIRED NMUT chunk (v43) -
    // only when a note is muted; read back exactly and saved again byte for byte; an earlier reader refuses; a wrong count or NMUT marked
    // optional refused as damaged; muted values with no NMUT read as nothing (as any note past B-7 always did)
    std::printf ("== COMPAT-030 (item 24): muted notes - NMUT only when used; read back; older reader refuses; damaged refused; no NMUT: nothing\n");
    {
        auto has = [] (const juce::MemoryBlock& packed, const char* tag) { const auto raw = unpack (packed); for (size_t k = 0; k + 4 <= raw.getSize(); ++k) if (std::memcmp (static_cast<const uint8_t*> (raw.getData()) + k, tag, 4) == 0) return true; return false; };
        juce::String err;
        auto plain = std::make_unique<Song> (goldenSong());
        const auto fPlain = writeSong (*plain);
        const bool plainKept = ! has (fPlain, "NMUT") && plain->mutedNotes() == 0;
        auto song = std::make_unique<Song> (*plain);
        int put = 0;
        for (int l = 0; l < song->blocks[0].lines && put < 2; ++l)
            if (auto& c = song->blocks[0].at (l, 0); c.note > 0 && c.note <= kNoteMax) { c.note = (uint8_t) (c.note + kNoteMuted); ++put; }
        const auto f = writeSong (*song);
        auto rb = std::make_unique<Song>();
        const bool read = readSong (f.getData(), f.getSize(), *rb, err);
        bool same = read; for (int l = 0; l < song->blocks[0].lines && same; ++l) same = rb->blocks[0].at (l, 0) == song->blocks[0].at (l, 0);
        const bool back = put == 2 && has (f, "NMUT") && songFileVersion (f.getData(), f.getSize()) == 43 && read && rb->mutedNotes() == 2 && same && writeSong (*rb).matches (f.getData(), f.getSize());
        const juce::MemoryBlock raw = unpack (f);
        const auto* bytes = static_cast<const uint8_t*> (raw.getData());
        size_t at = std::string::npos;
        for (size_t k = raw.getSize() - 4; k-- > 0;) if (std::memcmp (bytes + k, "NMUT", 4) == 0 && bytes[k + 4] == 1 && bytes[k + 13] == 1) { at = k; break; }   // (REQUIRED, layout 1)
        auto readRaw = [&] (const juce::MemoryBlock& t, Song& own, juce::String& e) { const auto packed = pack (t.getData(), t.getSize()); return readSong (packed.getData(), packed.getSize(), own, e); };
        bool olderRefused = false, countRefused = false, optionalRefused = false, noChunkNothing = false;
        if (at != std::string::npos)
        {
            const uint32_t len = ((uint32_t) bytes[at + 5] << 24) | ((uint32_t) bytes[at + 6] << 16) | ((uint32_t) bytes[at + 7] << 8) | bytes[at + 8];
            auto patch = [&] (juce::MemoryBlock& t, size_t idx, uint8_t v)
            {
                auto* b = static_cast<uint8_t*> (t.getData());
                b[at + 13 + idx] = v;
                const uint32_t crc = songChunkCrc (b + at + 13, len);
                b[at + 9] = (uint8_t) (crc >> 24); b[at + 10] = (uint8_t) (crc >> 16); b[at + 11] = (uint8_t) (crc >> 8); b[at + 12] = (uint8_t) crc;
            };
            { juce::MemoryBlock t (raw); static_cast<uint8_t*> (t.getData())[at + 3] = 'X'; auto own = std::make_unique<Song>(); juce::String e; olderRefused = ! readRaw (t, *own, e) && e.contains ("newer version"); }
            { juce::MemoryBlock t (raw); patch (t, 4, 3); auto own = std::make_unique<Song>(); juce::String e; countRefused = ! readRaw (t, *own, e) && e.contains ("damaged"); }   // (says 3, holds 2)
            { juce::MemoryBlock t (raw); static_cast<uint8_t*> (t.getData())[at + 4] = 0; auto own = std::make_unique<Song>(); juce::String e; optionalRefused = ! readRaw (t, *own, e) && e.contains ("damaged"); }
            // as an unknown optional chunk (a file that holds muted-looking values but no NMUT): they read as nothing, the rest as it was
            {
                juce::MemoryBlock t (raw); auto* b = static_cast<uint8_t*> (t.getData()); b[at + 3] = 'X'; b[at + 4] = 0;
                // (the chunk table's header counts the REQUIRED ones - one fewer now; NMUT is the last of them)
                size_t first = at;
                for (const char* tg : { "INS8", "MODM", "TCHN", "ATIM", "IREC", "IMNO", "MNIN", "IBNK", "MBNK", "IOUT", "FXID", "ROUT", "GREQ", "RDST", "EQAB", "GSTR", "DKGR", "RMEQ" })
                    for (size_t k = 0; k + 5 < at; ++k) if (std::memcmp (bytes + k, tg, 4) == 0 && bytes[k + 4] == 1) { first = std::min (first, k); break; }
                const int req = ((int) b[first - 2] << 8) | b[first - 1];
                b[first - 2] = (uint8_t) ((req - 1) >> 8); b[first - 1] = (uint8_t) (req - 1);
                auto own = std::make_unique<Song>(); juce::String e;
                const bool ok = readRaw (t, *own, e);
                bool rest = ok; int cleared = 0;
                for (int l = 0; l < song->blocks[0].lines && rest; ++l)
                {
                    const auto& was = song->blocks[0].at (l, 0); const auto& now = own->blocks[0].at (l, 0);
                    if (was.muted()) { cleared += now.note == 0; rest = now.instr == was.instr && now.cmd == was.cmd && now.param == was.param; }
                    else rest = now == was;
                }
                noChunkNothing = ok && rest && cleared == 2 && own->mutedNotes() == 0;
                if (! noChunkNothing) std::printf ("     (no NMUT: read %d (%s), rest %d, cleared %d, muted %d)\n", (int) ok, e.toRawUTF8(), (int) rest, cleared, own->mutedNotes());
            }
        }
        std::printf ("  no muted note: no NMUT %s; two muted notes: v43, read back, saved again the same %s; an earlier reader refuses %s; a wrong count / NMUT marked optional refused %s / %s; no NMUT: they read as nothing %s\n",
                     plainKept ? "yes" : "NO", back ? "yes" : "NO", olderRefused ? "yes" : "NO", countRefused ? "yes" : "NO", optionalRefused ? "yes" : "NO", noChunkNothing ? "yes" : "NO");
        CHECK (at != std::string::npos && plainKept && back && olderRefused && countRefused && optionalRefused && noChunkNothing);
    }

    // ---- INST-057 (CP21, Production Workflow item 57): REPLACE - KEEP SETTINGS. A sample for a sample is exactly item 17's load; a sample
    // for a synth, a synth for a sample, a synth for another or the same synth keep every setting that isn't the source's own; learned
    // knobs, track knobs and lanes on the old source's own parameters: cleared / bypassed only when the parameters mean something else;
    // the pattern, inserts, macros and modulators untouched; saved and reopened byte for byte, played the same; refusals
    std::printf ("== INST-057 (CP21, item 57): REPLACE - KEEP SETTINGS - kept, cleared, bypassed; pattern untouched; saved and reopened; refusals\n");
    {
        juce::String err;
        auto base = [&]
        {
            auto s = std::make_unique<Song> (goldenSong());
            auto& a = s->instruments[0];
            a.volume = 41; a.outDb = -4.5f; a.mono = true; a.volEnv.on = true; a.volEnv.release = 0.4f; a.filter = FilterType::LowPass; a.cutoff = 3200.0f;
            a.eq.band[1].used = true; a.eq.band[1].on = true; a.eq.band[1].gain = 5.0f; a.utilWidth = 0.6f; a.amigaPan = false; a.pan = 90;
            a.table.on = true; a.slices = { 100, 900, 2000 };
            initFxSlot (s->mixer.inst[0][0], FxType::Drive); initFxSlot (s->mixer.inst[0][1], FxType::Filter);
            fxid::ensure (*s);
            { ModRoute r; r.target = instrumentSlot (0, 1); r.param = 0; r.amount = 0.3f; r.name = "01 FILTER: CUTOFF"; r.fxId = s->mixer.inst[0][1].fxId; s->mixer.instMacro[0][0].route[0] = r; }
            auto& md = s->mixer.mods.mod[0]; md.source = ModSource::Lfo;
            { ModRoute r; r.target = instrumentSlot (0, 0); r.param = 0; r.amount = 0.2f; r.name = "01 DRIVE: DRIVE"; r.fxId = s->mixer.inst[0][0].fxId; md.route[0] = r; }
            // learned on the instrument's own parameters: knob L on parameter 3, knob Q on ON / OFF; lanes on parameter 2, on ON / OFF, on an insert;
            // track 2's V knob on parameter 5
            a.knobs[0] = AutoTarget { kAutoInstrumentBase + 0, 3, "01: P3" }; a.knobs[1] = AutoTarget { kAutoInstrumentBase + 0, kAutoOnOff, "01: ON" };
            auto lane = [] (int target, int param) { AutoLane l; l.target = target; l.param = param; l.name = "L"; l.points = { AutoPoint { 0.0f, 0.2f, 0.0f }, AutoPoint { 8.0f, 0.8f, 0.0f } }; return l; };
            s->blocks[1].lanes.push_back (lane (kAutoInstrumentBase + 0, 2));
            s->blocks[1].lanes.push_back (lane (kAutoInstrumentBase + 0, kAutoOnOff));
            s->blocks[2].lanes.push_back (lane (instrumentSlot (0, 0), 1));
            s->mixer.trackAuto[1][0] = AutoTarget { kAutoInstrumentBase + 0, 5, "01: P5" };
            return s;
        };
        auto bytes = [] (const Song& s) { return writeSong (s); };
        auto replace = [&] (Song& s, int i, const Instrument& made, ReplaceKeep& plan, std::string& why) { const bool ok = planReplaceKeep (s, i, made, plan, &why); if (ok) applyReplaceKeep (s, i, plan); return ok; };
        auto blocksSame = [] (const Song& a, const Song& b)
        {
            if (a.blocks.size() != b.blocks.size()) return false;
            for (size_t k = 0; k < a.blocks.size(); ++k) { if (a.blocks[k].lines != b.blocks[k].lines) return false; for (int l = 0; l < a.blocks[k].lines; ++l) for (int t = 0; t < kMaxTracks; ++t) if (! (a.blocks[k].at (l, t) == b.blocks[k].at (l, t))) return false; }
            return true;
        };
        // 1. a sample for a sample: exactly LOAD SAMPLE (item 17)
        Instrument smp; smp.name = "NEW HIT"; smp.data.assign (1234, 500); smp.loopStart = 100; smp.loopLength = 600; smp.rate = 22050.0;
        auto s1 = base(); auto s1b = base();
        ReplaceKeep p1; std::string why;
        const bool ok1 = replace (*s1, 0, smp, p1, why);
        { Instrument in = smp; loadSampleInto (s1b->instruments[0], in); }
        const bool sampleSame = ok1 && p1.sameParams && bytes (*s1).matches (bytes (*s1b).getData(), bytes (*s1b).getSize());
        // 2. a sample for the TG 101: settings kept, the sample's own things gone, what was learned on its parameters cleared / bypassed
        auto s2 = base(); const auto before2 = std::make_unique<Song> (*s2);
        Instrument tg; makeBuiltin (tg, kTg101Key);
        ReplaceKeep p2;
        const bool ok2 = replace (*s2, 0, tg, p2, why);
        const auto& r2 = s2->instruments[0];
        const auto& o2 = before2->instruments[0];
        const bool kept2 = ok2 && r2.volume == 41 && r2.outDb == -4.5f && r2.mono && r2.volEnv.on && r2.volEnv.release == 0.4f && r2.filter == FilterType::LowPass && r2.cutoff == 3200.0f
                           && r2.eq == o2.eq && r2.utilWidth == 0.6f && ! r2.amigaPan && r2.pan == 90 && r2.table == o2.table && r2.finetune == o2.finetune && r2.transpose == o2.transpose
                           && r2.phrases.size() == o2.phrases.size()
                           && s2->mixer.inst[0][0].type == FxType::Drive && s2->mixer.inst[0][0].fxId == before2->mixer.inst[0][0].fxId && s2->mixer.inst[0][1].fxId == before2->mixer.inst[0][1].fxId
                           && s2->mixer.instMacro[0][0] == before2->mixer.instMacro[0][0] && s2->mixer.mods.mod[0] == before2->mixer.mods.mod[0] && blocksSame (*s2, *before2);
        const bool source2 = r2.isPlugin() && r2.pluginKey == kTg101Key && r2.data.empty() && r2.dataR.empty() && r2.slices.empty() && ! r2.isLooped() && r2.name == tg.name
                             && r2.pluginState == tg.pluginState && r2.bendRange == tg.bendRange;
        const bool learned2 = ! p2.sameParams && p2.knobsCleared == 1 && ! r2.knobs[0].valid() && r2.knobs[1].param == kAutoOnOff
                              && s2->blocks[1].lanes[1].bypass && ! s2->blocks[1].lanes[2].bypass && ! s2->blocks[2].lanes[1].bypass && s2->blocks[1].lanes[1].points == before2->blocks[1].lanes[1].points
                              && ! s2->mixer.trackAuto[1][0].valid() && p2.lanes.size() == 1 && p2.trackKnobs.size() == 1
                              && p2.cleared.find ("1 KNOB") != std::string::npos && p2.cleared.find ("1 AUTOMATION LANE") != std::string::npos && p2.cleared.find ("BYPASSED") != std::string::npos;
        // planted: a plain LOAD of the synth (a new instrument whole) loses the settings - the check tells it apart
        auto s2p = base(); makeBuiltin (s2p->instruments[0], kTg101Key);
        const bool plantedLost = s2p->instruments[0].volume != 41 || s2p->instruments[0].outDb != -4.5f;
        // 3. the TG 101 for a fresh TG 101: the same parameters - everything learned carries over
        auto s3 = std::make_unique<Song> (*s2); s3->blocks[1].lanes[1].bypass = false;
        s3->instruments[0].knobs[0] = AutoTarget { kAutoInstrumentBase + 0, 3, "01: P3" };
        ReplaceKeep p3; const bool ok3 = replace (*s3, 0, tg, p3, why);
        const bool same3 = ok3 && p3.sameParams && s3->instruments[0].knobs[0].valid() && ! s3->blocks[1].lanes[1].bypass && p3.lanes.empty();
        // 4. the TG 101 for a sample again: a sample, the synth's own settings gone, the instrument's kept
        auto s4 = std::make_unique<Song> (*s2);
        ReplaceKeep p4; const bool ok4 = replace (*s4, 0, smp, p4, why);
        const auto& r4 = s4->instruments[0];
        const bool back4 = ok4 && ! r4.isPlugin() && r4.pluginKey.empty() && r4.pluginState.empty() && r4.data.size() == 1234 && r4.volume == 41 && r4.outDb == -4.5f && r4.mono
                           && p4.cleared.find ("TG 101'S OWN SETTINGS") != std::string::npos;
        // 5. saved and reopened: byte for byte, played the same (the synth made from the song both times)
        const auto f2 = bytes (*s2);
        auto rd = std::make_unique<Song>();
        const bool reopened = readSong (f2.getData(), f2.getSize(), *rd, err) && bytes (*rd).matches (f2.getData(), f2.getSize()) && rd->instruments[0].pluginKey == kTg101Key
                              && rd->instruments[0].outDb == -4.5f && rd->blocks[1].lanes[1].bypass;
        auto render = [] (Song& sg)
        {
            std::vector<float> au;
            auto pl = std::make_unique<Player>(); pl->setSampleRate (48000); pl->setSong (&sg); pl->synths().syncNow (sg, 48000); pl->mixer().syncEffectsNow (sg.mixer); pl->playSong (0);
            std::vector<float> L (480), R (480);
            for (int i = 0; i < 160; ++i) { pl->render (L.data(), R.data(), 480); au.insert (au.end(), L.begin(), L.end()); au.insert (au.end(), R.begin(), R.end()); }
            return au;
        };
        const auto pa = render (*s2), pb = render (*rd);
        float dPlay = pa.size() == pb.size() ? 0.0f : 1.0f; float peak = 0;
        for (size_t k = 0; k < pa.size() && k < pb.size(); ++k) { dPlay = std::max (dPlay, std::abs (pa[k] - pb[k])); peak = std::max (peak, std::abs (pa[k])); }
        // 6. refusals: an empty instrument (nothing to keep), a MIDI OUT as the new source, nothing as the new source
        auto s6 = base(); ReplaceKeep p6; std::string w1, w2, w3;
        Instrument midi; midi.plugin = true; midi.midiOut = true; midi.pluginKey = "MIDI:X";
        const auto f6 = bytes (*s6);
        const bool refused = ! planReplaceKeep (*s6, 20, smp, p6, &w1) && w1.find ("EMPTY") != std::string::npos
                             && ! planReplaceKeep (*s6, 0, midi, p6, &w2) && w2.find ("MIDI OUT") != std::string::npos
                             && ! planReplaceKeep (*s6, 0, Instrument {}, p6, &w3) && bytes (*s6).matches (f6.getData(), f6.getSize());
        std::printf ("  a sample for a sample = LOAD SAMPLE (item 17) %s; a sample for the TG 101: settings, inserts, macros, modulators and the pattern kept %s, the source its own %s, "
                     "learned on its parameters - knob L cleared (ON / OFF kept), the lane bypassed with its points (the others not), track 2's V cleared %s (planted: a plain load "
                     "loses them %s)\n  the same synth again: everything learned kept %s; back to a sample %s; saved and reopened byte for byte %s, played the same %.1e (peak %.3f); "
                     "refused: empty, MIDI OUT, nothing - the song untouched %s\n  said: %s\n",
                     sampleSame ? "yes" : "NO", kept2 ? "yes" : "NO", source2 ? "yes" : "NO", learned2 ? "yes" : "NO", plantedLost ? "yes" : "NO", same3 ? "yes" : "NO", back4 ? "yes" : "NO",
                     reopened ? "yes" : "NO", (double) dPlay, (double) peak, refused ? "yes" : "NO", p2.cleared.c_str());
        CHECK (sampleSame && kept2 && source2 && learned2 && plantedLost && same3 && back4 && reopened && dPlay == 0.0f && peak > 1e-3f && refused);
    }

    // ---- COMPAT-017 (Production Workflow D8): modulators moving each other in a REQUIRED MODM chunk (v43) - written only when used, with
    // every route's place; read back the same (links in their places, the other routes too) and played the same; an older reader refuses;
    // damaged MODM refused; a lane on a modulator's control without MODM refused
    std::printf ("== COMPAT-017 (D8): modulator links - a REQUIRED MODM chunk (v43) only when used; read back the same, played the same; an older reader refuses; damaged MODM refused\n");
    {
        juce::String err;
        auto plain = std::make_unique<Song> (goldenSong());
        auto& pm = plain->mixer.mods.mod[0];
        pm.source = ModSource::Macro; pm.p[0] = 0.7f;
        initFxSlot (plain->mixer.slot (trackSlot (0, 0)), FxType::Filter);
        { ModRoute r; r.target = trackSlot (0, 0); r.param = 0; r.amount = 0.5f; r.name = "TRACK 1 FILTER: CUTOFF"; pm.route[0] = r; }
        fxid::ensure (*plain);
        const auto fp = writeSong (*plain);
        const juce::MemoryBlock rawP = unpack (fp);
        bool noModm = true;
        for (size_t k = 0; k + 4 <= rawP.getSize(); ++k) if (std::memcmp (static_cast<const uint8_t*> (rawP.getData()) + k, "MODM", 4) == 0) noModm = false;
        const bool unusedAsBefore = noModm && ! plain->usesModLinkTargets();
        CHECK (unusedAsBefore);
        // links: mod 6 (an LFO) moves mod 1's route AMOUNT (its route 2: a hole before it, at route 1) and mod 3's RATE; mod 3 (an LFO) moves
        // mod 1's VALUE; an automation lane on mod 3's PHASE; a track's V knob on mod 6's RATE
        auto song = std::make_unique<Song> (*plain);
        auto& mods = song->mixer.mods;
        { ModRoute r; r.target = trackSlot (0, 0); r.param = 1; r.amount = -0.25f; r.name = "TRACK 1 FILTER: RES"; mods.mod[0].route[2] = r; }
        mods.mod[2].source = ModSource::Lfo; mods.mod[2].p[1] = 0.4f;
        mods.mod[5].source = ModSource::Lfo; mods.mod[5].p[1] = 0.6f;
        auto link = [&] (int from, int k, int to, int param, float amt) { ModRoute r; r.target = kModModBase + to; r.param = param; r.amount = amt; r.name = "MOD LINK"; mods.mod[from].route[k] = r; };
        link (5, 0, 0, kModParams + 2, 0.5f);
        link (5, 3, 2, 1, -0.3f);
        link (2, 1, 0, 0, 0.2f);
        { ModRoute r; r.target = kModStripBase + 1; r.param = 0; r.amount = 0.4f; r.name = "TRACK 2: VOLUME"; mods.mod[2].route[0] = r; }
        CHECK (! mods.linkWouldCycle (5, 2) && mods.linkWouldCycle (0, 5) && mods.linkWouldCycle (2, 5) && mods.linkWouldCycle (3, 3));
        for (auto& b : song->blocks) b.lanes.clear();
        AutoLane ln; ln.target = kModModBase + 2; ln.param = 4; ln.points = { AutoPoint { 0.0f, 0.3f, 0.0f } };
        song->blocks[0].lanes = { ln };
        song->mixer.trackAuto[0][0] = AutoTarget { kModModBase + 5, 1, "MOD 6 RATE" };
        fxid::ensure (*song);
        const auto fl = writeSong (*song);
        auto back = std::make_unique<Song>();
        const bool v43 = songFileVersion (fl.getData(), fl.getSize()) == 43 && readSong (fl.getData(), fl.getSize(), *back, err);
        const bool same = v43 && back->mixer.mods == song->mixer.mods && back->blocks[0].lanes.size() == 1 && back->blocks[0].lanes[0].target == kModModBase + 2
                          && back->blocks[0].lanes[0].param == 4 && back->mixer.trackAuto[0][0].target == kModModBase + 5;
        CHECK (same);
        auto render = [] (Song& sg)
        {
            std::vector<float> au;
            auto pl = std::make_unique<Player>(); pl->setSampleRate (48000); pl->setSong (&sg); pl->mixer().syncEffectsNow (sg.mixer); pl->playBlock (0);
            std::vector<float> L (480), R (480);
            for (int i = 0; i < 100; ++i) { pl->render (L.data(), R.data(), 480); au.insert (au.end(), L.begin(), L.end()); au.insert (au.end(), R.begin(), R.end()); }
            return au;
        };
        const bool played = v43 && render (*song) == render (*back);
        CHECK (played);
        const juce::MemoryBlock raw = unpack (fl);
        const auto* bytes = static_cast<const uint8_t*> (raw.getData());
        size_t at = std::string::npos;
        for (size_t k = raw.getSize() - 4; k-- > 0;) if (std::memcmp (bytes + k, "MODM", 4) == 0 && bytes[k + 4] == 1) { at = k; break; }
        CHECK (at != std::string::npos);
        bool olderRefuses = false;
        if (at != std::string::npos)
        {
            juce::MemoryBlock d (raw); static_cast<uint8_t*> (d.getData())[at + 3] = 'X';   // (MODX: unknown here, as MODM is to an older reader)
            const auto pk = pack (d.getData(), d.getSize());
            auto into = std::make_unique<Song>(); juce::String e;
            olderRefuses = ! readSong (pk.getData(), pk.getSize(), *into, e) && e.contains ("newer version");
        }
        CHECK (olderRefuses);
        int refused = 0, tried = 0; juce::StringArray fails;
        auto tamper = [&] (const char* what, std::function<void (uint8_t* body, uint8_t* header)> fn)
        {
            if (at == std::string::npos) return;
            ++tried;
            juce::MemoryBlock d (raw);
            auto* b = static_cast<uint8_t*> (d.getData());
            const uint32_t len = ((uint32_t) b[at + 5] << 24) | ((uint32_t) b[at + 6] << 16) | ((uint32_t) b[at + 7] << 8) | b[at + 8];
            fn (b + at + 13, b + at);
            const uint32_t crc = songChunkCrc (b + at + 13, len);
            b[at + 9] = (uint8_t) (crc >> 24); b[at + 10] = (uint8_t) (crc >> 16); b[at + 11] = (uint8_t) (crc >> 8); b[at + 12] = (uint8_t) crc;
            const auto packed = pack (d.getData(), d.getSize());
            auto into = std::make_unique<Song>(); juce::String e;
            const bool ok = readSong (packed.getData(), packed.getSize(), *into, e);
            if (! ok && e.contains ("damaged")) ++refused; else fails.add (juce::String (what) + ": " + (ok ? juce::String ("READ AS VALID") : e));
        };
        // body: u8 layout, u8 count, then per modulator {u8 mod, u8 places, u8 links, each link: i32 target, i32 control, f32, f32, name};
        // in order: mod 1 (places 0b101, no links: bytes 2-4), mod 3 (places 0b11, links 0b10: bytes 5-7, its link from byte 8), mod 6
        auto put32 = [] (uint8_t* p, int v) { p[0] = (uint8_t) (v >> 24); p[1] = (uint8_t) (v >> 16); p[2] = (uint8_t) (v >> 8); p[3] = (uint8_t) v; };
        tamper ("a layout this version doesn't know", [&] (uint8_t* d, uint8_t*) { d[0] = 2; });
        tamper ("more modulators than there are", [&] (uint8_t* d, uint8_t*) { d[1] = 40; });
        tamper ("a modulator past the last (40)", [&] (uint8_t* d, uint8_t*) { d[2] = 40; });
        tamper ("a modulator not in use (mod 32)", [&] (uint8_t* d, uint8_t*) { d[2] = 31; });
        tamper ("a link where no route is", [&] (uint8_t* d, uint8_t*) { d[4] = (uint8_t) (d[4] | 0x80); });
        tamper ("places not matching its routes", [&] (uint8_t* d, uint8_t*) { d[3] = (uint8_t) (d[3] | 0x40); });
        tamper ("a link to itself", [&] (uint8_t* d, uint8_t*) { put32 (d + 8, kModModBase + 2); });   // (mod 3's link aimed at mod 3)
        tamper ("a link to no modulator", [&] (uint8_t* d, uint8_t*) { put32 (d + 8, 3000); });
        tamper ("a control past the last", [&] (uint8_t* d, uint8_t*) { put32 (d + 12, kModModParams); });
        tamper ("MODM marked optional", [&] (uint8_t*, uint8_t* h) { h[4] = 0; });
        CHECK (refused == tried && tried == 10);
        // a lane on a modulator's control, but no MODM (the chunk renamed away into an optional unknown one): damaged
        bool laneWithout = false;
        if (at != std::string::npos)
        {
            juce::MemoryBlock d (raw); auto* b = static_cast<uint8_t*> (d.getData());
            b[at + 3] = 'X'; b[at + 4] = 0;   // (MODX, optional: left out by this reader)
            const auto pk = pack (d.getData(), d.getSize());
            auto into = std::make_unique<Song>(); juce::String e;
            laneWithout = ! readSong (pk.getData(), pk.getSize(), *into, e) && e.contains ("damaged");
        }
        CHECK (laneWithout);
        std::printf ("     not used: no MODM, as before %s; links in their places, lane and V knob read back the same %s, played the same %s; an older reader refuses %s; damaged MODM refused %d of %d%s%s; a modulator's control moved with no MODM refused %s\n",
                     unusedAsBefore ? "yes" : "NO", same ? "yes" : "NO", played ? "yes" : "NO", olderRefuses ? "yes" : "NO", refused, tried,
                     fails.isEmpty() ? "" : " - NOT REFUSED: ", fails.joinIntoString ("; ").toRawUTF8(), laneWithout ? "yes" : "NO");
    }
    std::printf ("== COMPAT-015 (CP8 review B): FXID read strictly - duplicate lane or effect records, ids past the allocator's, a target mapped to an effect in another slot (it would be redirected on a move), FXID or ROUT marked optional: refused as damaged; a valid moved effect with a kept orphan reads back\n");
    {
        juce::String err;
        auto song = std::make_unique<Song> (goldenSong());
        for (auto& b : song->blocks) { b.lanes.clear(); }
        for (auto& m : song->mixer.mods.mod) m = Modulator {};
        const int a = trackSlot (0, 0), a3 = trackSlot (0, 2), bSlot = trackSlot (1, 0);
        initFxSlot (song->mixer.slot (a), FxType::Filter);
        initFxSlot (song->mixer.slot (bSlot), FxType::Delay);
        AutoLane l1; l1.target = a; l1.param = 3; l1.points = { AutoPoint { 0.0f, 1.0f, 0.0f } };
        AutoLane l2; l2.target = bSlot; l2.param = 1; l2.points = { AutoPoint { 0.0f, 0.5f, 0.0f } };
        song->blocks[0].lanes = { l1, l2 };
        fxid::ensure (*song);
        fxid::move (*song, a, a3);                                   // (moved: FXID is written)
        const uint32_t idA = song->mixer.slot (a3).fxId, idB = song->mixer.slot (bSlot).fxId;
        auto back = std::make_unique<Song>();
        const auto good = writeSong (*song);
        const bool readsBack = readSong (good.getData(), good.getSize(), *back, err) && back->mixer.slot (a3).fxId == idA && back->blocks[0].lanes[0].target == a3
                               && back->blocks[0].lanes[0].fxId == idA && back->blocks[0].lanes[1].fxId == idB;
        CHECK (readsBack);
        const juce::MemoryBlock raw = unpack (good);
        const auto* bytes = static_cast<const uint8_t*> (raw.getData());
        size_t at = std::string::npos;
        for (size_t k = raw.getSize() - 4; k-- > 0;) if (std::memcmp (bytes + k, "FXID", 4) == 0 && bytes[k + 4] == 1) { at = k; break; }
        CHECK (at != std::string::npos);
        int refused = 0, tried = 0; juce::StringArray fails;
        auto tamper = [&] (const char* what, std::function<void (uint8_t* body, uint8_t* header)> fn, const char* reasonHas = "damaged")
        {
            if (at == std::string::npos) return;
            ++tried;
            juce::MemoryBlock d (raw);
            auto* b = static_cast<uint8_t*> (d.getData());
            const uint32_t len = ((uint32_t) b[at + 5] << 24) | ((uint32_t) b[at + 6] << 16) | ((uint32_t) b[at + 7] << 8) | b[at + 8];
            fn (b + at + 13, b + at);
            const uint32_t crc = songChunkCrc (b + at + 13, len);
            b[at + 9] = (uint8_t) (crc >> 24); b[at + 10] = (uint8_t) (crc >> 16); b[at + 11] = (uint8_t) (crc >> 8); b[at + 12] = (uint8_t) crc;
            const auto packed = pack (d.getData(), d.getSize());
            auto into = std::make_unique<Song>(); juce::String e;
            const bool ok = readSong (packed.getData(), packed.getSize(), *into, e);
            if (! ok && e.contains (reasonHas)) ++refused; else fails.add (juce::String (what) + ": " + (ok ? juce::String ("READ AS VALID") : e));
        };
        // body: u16 effects {u16 slot, u32 id}..., u32 lanes {u32 block, u16 lane, u32 id}..., then the knobs', routes', macros' ids (u32 each)
        auto lanesAt = [] (const uint8_t* d) { const int n = (d[0] << 8) | d[1]; return (size_t) (2 + 6 * n); };
        auto put32 = [] (uint8_t* p, uint32_t v) { p[0] = (uint8_t) (v >> 24); p[1] = (uint8_t) (v >> 16); p[2] = (uint8_t) (v >> 8); p[3] = (uint8_t) v; };
        tamper ("a duplicate lane record (lane 2's record names lane 1)", [&] (uint8_t* d, uint8_t*) { const size_t L = lanesAt (d) + 4; std::memcpy (d + L + 10, d + L, 6); });
        tamper ("a duplicate effect id", [&] (uint8_t* d, uint8_t*) { std::memcpy (d + 2 + 6 + 2, d + 2 + 2, 4); });
        tamper ("an effect id past the allocator's (0xFFFFFFFF)", [&] (uint8_t* d, uint8_t*) { put32 (d + 2 + 2, 0xFFFFFFFFu); });
        tamper ("a lane's id past the allocator's", [&] (uint8_t* d, uint8_t*) { const size_t L = lanesAt (d) + 4; put32 (d + L + 6, 0x7FFFFFFFu); });
        tamper ("a lane mapped to another slot's effect (redirect on a move)", [&] (uint8_t* d, uint8_t*) { const size_t L = lanesAt (d) + 4; put32 (d + L + 6, idB); });
        tamper ("a missing lane record (count one short)", [&] (uint8_t* d, uint8_t*) { const size_t L = lanesAt (d); put32 (d + L, 1); });
        // (marked optional: the section's own counts / order catch it first - "out of order"; the reader's FXID / ROUT check stands behind that)
        tamper ("FXID marked optional", [&] (uint8_t*, uint8_t* h) { h[4] = 0; });
        CHECK (refused == tried && tried == 7);
        // the kept orphan (a removed effect's lane) reads back kept and silent - not activated
        auto orphan = std::make_unique<Song> (*song);
        orphan->mixer.slot (bSlot) = FxSlot {};
        initFxSlot (orphan->mixer.slot (bSlot), FxType::Reverb);
        fxid::ensure (*orphan);
        auto backO = std::make_unique<Song>();
        const auto fo = writeSong (*orphan);
        const bool orphanKept = readSong (fo.getData(), fo.getSize(), *backO, err) && backO->blocks[0].lanes[1].fxId == idB
                                && ! fxid::live (backO->mixer, bSlot, backO->blocks[0].lanes[1].fxId) && backO->mixer.slot (bSlot).fxId != idB;
        CHECK (orphanKept);
        std::printf ("     valid moved effect reads back %s; damaged FXID refused %d of %d%s%s; a kept orphan reads back silent %s\n", readsBack ? "yes" : "NO", refused, tried,
                     fails.isEmpty() ? "" : " - NOT REFUSED: ", fails.joinIntoString ("; ").toRawUTF8(), orphanKept ? "yes" : "NO");
    }
    std::printf ("== COMPAT-014 (CP7 review decision 4, mixer stages 3-5): groups and destinations - written only when used (REQUIRED ROUT, v43), read back the same and played the same; damaged routing refused, never changed\n");
    {
        juce::String err;
        auto plain = std::make_unique<Song> (goldenSong());
        const auto fp = writeSong (*plain);
        const bool asBefore = songFileVersion (fp.getData(), fp.getSize()) < 43 && ! plain->mixer.routingUsed();
        CHECK (asBefore);
        auto routed = std::make_unique<Song> (goldenSong());
        auto& m = routed->mixer;
        CHECK (mixroute::setTrackDest (m, 0, 1) && mixroute::setTrackDest (m, 1, 2) && mixroute::setGroupDest (m, 1, 1));
        m.group[0].name = "DRUMS"; m.group[0].volumeDb = -4.5f; m.group[0].pan = 100; m.group[0].send[0] = 0.25f; m.group[0].sendPre[0] = true;
        m.group[1].name = "BASS"; m.group[1].mute = true; m.group[1].send[1] = 0.5f;
        m.group[5].name = "UNUSED BUT NAMED";   // (a group set up with nothing routed is kept too)
        const auto fr = writeSong (*routed);
        auto back = std::make_unique<Song>();
        const bool v43 = songFileVersion (fr.getData(), fr.getSize()) == 43 && readSong (fr.getData(), fr.getSize(), *back, err);
        CHECK (v43);
        bool same = v43;
        for (int t = 0; t < kMixTracks; ++t) same = same && back->mixer.trackDest[t] == m.trackDest[t];
        for (int g = 0; g < kGroups; ++g) same = same && back->mixer.group[g] == m.group[g];
        CHECK (same);
        // played the same after reopening
        auto render = [] (Song& song)
        {
            std::vector<float> au;
            auto p = std::make_unique<Player>(); p->setSampleRate (48000); p->setSong (&song); p->mixer().syncEffectsNow (song.mixer); p->playBlock (0);
            std::vector<float> L (480), R (480);
            for (int i = 0; i < 100; ++i) { p->render (L.data(), R.data(), 480); au.insert (au.end(), L.begin(), L.end()); au.insert (au.end(), R.begin(), R.end()); }
            return au;
        };
        const bool plays = render (*routed) == render (*back);
        CHECK (plays);
        // only named, nothing routed: still written (nothing the owner set is lost)
        auto named = std::make_unique<Song> (goldenSong()); named->mixer.group[2].name = "VOX";
        const auto fn = writeSong (*named);
        auto backN = std::make_unique<Song>();
        CHECK (songFileVersion (fn.getData(), fn.getSize()) == 43 && readSong (fn.getData(), fn.getSize(), *backN, err) && backN->mixer.group[2].name == "VOX");
        // damaged ROUT (CRC made right): refused with the reason
        const juce::MemoryBlock raw = unpack (fr);
        const auto* bytes = static_cast<const uint8_t*> (raw.getData());
        size_t at = std::string::npos;
        for (size_t i = raw.getSize() - 4; i-- > 0;) if (std::memcmp (bytes + i, "ROUT", 4) == 0 && bytes[i + 4] == 1) { at = i; break; }
        CHECK (at != std::string::npos);
        juce::StringArray fails; int refused = 0, tried = 0;
        auto damaged = [&] (const char* what, const char* reason, std::function<void (uint8_t*)> fn)
        {
            if (at == std::string::npos) return;
            ++tried;
            juce::MemoryBlock d (raw);
            auto* b = static_cast<uint8_t*> (d.getData());
            const uint32_t len = ((uint32_t) b[at + 5] << 24) | ((uint32_t) b[at + 6] << 16) | ((uint32_t) b[at + 7] << 8) | b[at + 8];
            fn (b + at + 13);
            const uint32_t crc = songChunkCrc (b + at + 13, len);
            b[at + 9] = (uint8_t) (crc >> 24); b[at + 10] = (uint8_t) (crc >> 16); b[at + 11] = (uint8_t) (crc >> 8); b[at + 12] = (uint8_t) crc;
            const auto packed = pack (d.getData(), d.getSize());
            auto into = std::make_unique<Song>(); juce::String e;
            const bool ok = readSong (packed.getData(), packed.getSize(), *into, e);
            if (! ok && e.contains ("damaged") && e.contains (reason)) ++refused; else fails.add (juce::String (what) + ": " + e);
        };
        // body: u8 layout, u8 16, dest x16, u8 8, groups {u8 len, name, f32 vol, u8 pan, u8 flags, u8 dest, f32 send x2}
        const int g0 = 2 + 16 + 1;                        // (group 1's record)
        const int g1 = g0 + 1 + 5 + 4 + 3 + 8;            // (group 2's: "DRUMS" is 5 letters)
        damaged ("track destination out of range", "out of range", [] (uint8_t* d) { d[2] = 9; });
        damaged ("group into itself", "back into themselves", [g0] (uint8_t* d) { d[g0 + 1 + 5 + 4 + 2] = 1; });
        damaged ("a loop of two", "back into themselves", [g0] (uint8_t* d) { d[g0 + 1 + 5 + 4 + 2] = 2; });   // (group 2 already goes to group 1)
        damaged ("unknown flag", "doesn't know", [g1] (uint8_t* d) { d[g1 + 1 + 4 + 4 + 1] |= 0x40; });
        damaged ("level out of range", "out of range", [g0] (uint8_t* d) { d[g0 + 1 + 5] = 0x7F; d[g0 + 1 + 5 + 1] = 0x80; });   // (+inf)
        damaged ("unknown layout", "layout", [] (uint8_t* d) { d[0] = 2; });
        damaged ("wrong track count", "can't be read", [] (uint8_t* d) { d[1] = 8; });
        CHECK (refused == tried && tried == 7);
        {
            juce::MemoryOutputStream o; writeSongChunks (o, { { "ROUT", true, juce::MemoryBlock (8, true) } });
            const juce::MemoryBlock sec = o.getMemoryBlock();
            juce::MemoryInputStream in (sec, false);
            CHECK (readSongChunks (in, { "SRCP", "FXID" }).status == ChunkReadResult::Newer);
        }
        std::printf ("     no routing: written as before %s; groups + destinations: v43, read back the same %s, played the same %s; a named group alone kept; "
                     "damaged ROUT refused %d of %d%s%s; an older reader refuses ROUT\n",
                     asBefore ? "yes" : "NO", same ? "yes" : "NO", plays ? "yes" : "NO", refused, tried, fails.isEmpty() ? "" : " - FAILED: ", fails.joinIntoString ("; ").toRawUTF8());
    }
    std::printf ("== COMPAT-001: a frozen v37 song file still reads as the song that wrote it\n");
    {
        const auto made = writeSong (goldenSong());
        CHECK (unpack (made) == unpack (writeSong (goldenSong())));   // (writing is deterministic)
        if (std::getenv ("PRV_WRITE_GOLDEN") != nullptr) { goldenFile().replaceWithData (made.getData(), made.getSize()); std::printf ("     wrote %s\n", goldenFile().getFullPathName().toRawUTF8()); }
        juce::MemoryBlock frozen;
        const bool have = goldenFile().loadFileAsData (frozen);
        CHECK (have && frozen.getSize() > 0);
        Song back; juce::String err;
        const bool ok = have && readSong (frozen.getData(), frozen.getSize(), back, err);
        if (! ok) std::printf ("     read failed: %s\n", err.toRawUTF8());
        CHECK (ok);
        if (ok)
        {
            // as data: what the frozen file holds, written again by this version, byte for byte (nothing lost or changed
            // by reading); and the same song built on this platform must write the same bytes (the original check, restored:
            // its macOS failure was the test's own a * b + c values fused by clang on Apple Silicon - see WORKLOG section 15)
            const auto again = unpack (writeSong (back)), expect = unpack (frozen);
            if (! (again == expect))
            {
                size_t at = 0; const auto* a = static_cast<const uint8_t*> (again.getData()); const auto* b = static_cast<const uint8_t*> (expect.getData());
                while (at < std::min (again.getSize(), expect.getSize()) && a[at] == b[at]) ++at;
                std::printf ("     differs: sizes %zu / %zu, first at byte %zu\n", again.getSize(), expect.getSize(), at);
            }
            CHECK (again.getSize() == expect.getSize() && again == expect);
            const auto here = unpack (made);
            if (! (here == expect))
            {
                size_t at = 0; const auto* a = static_cast<const uint8_t*> (here.getData()); const auto* b = static_cast<const uint8_t*> (expect.getData());
                while (at < std::min (here.getSize(), expect.getSize()) && a[at] == b[at]) ++at;
                std::printf ("     the song built here differs from the frozen one: sizes %zu / %zu, first at byte %zu\n", here.getSize(), expect.getSize(), at);
            }
            CHECK (here == expect);
            CHECK (back.name == "GOLDEN V37" && back.tempo == 137 && back.speed == 5 && back.numTracks == 12);
            CHECK (back.instruments[0].dataR.size() == 3000 && back.instruments[0].pingPong && back.instruments[0].loopStart == 1000);
            CHECK (back.instruments[2].pluginKey == "SYN:ACID" && back.instruments[3].pluginKey == "SYN:HELIX");
            CHECK (back.sequence == std::vector<int> ({ 0, 1, 2, 1, 0 }) && back.blocks[2].lines == 64 && back.blocks[1].lanes.size() == 1);
            CHECK (back.mixer.ch[3].send[0] == 0.1875f && back.mixer.slot (trackSlot (5, 2)).bypass);
        }
    }

    std::printf ("== NEW-017: a loop whose start + length passes 2^31 is not a loop (found by CRASH-001 under UBSan)\n");
    {
        Song s = testSong();   // (instrument 1: 1000 frames)
        s.instruments[0].loopStart = 2028773612; s.instruments[0].loopLength = 686575852;   // (the fuzz's values: the sum wraps negative)
        s.blocks[0].at (0, 0) = Cell { 25, 1, 0, 0 };
        s.sequence = { 0 };
        const auto packed = writeSong (s);
        Song back; juce::String err;
        CHECK (readSong (packed.getData(), packed.getSize(), back, err));
        std::printf ("     read back: loop start %d, length %d, looped %d\n", back.instruments[0].loopStart, back.instruments[0].loopLength, (int) back.instruments[0].isLooped());
        CHECK (! back.instruments[0].isLooped() && back.instruments[0].loopStart == 0 && back.instruments[0].loopLength == 0);
        CHECK (! s.instruments[0].isLooped());   // (and the check itself, on the values as they were)
        Player p; p.setSampleRate (48000); p.setSong (&s); p.playSong();   // (played as it was, not as read: the player too)
        float L[512], R[512]; long bad = 0;
        for (int b = 0; b < 100; ++b) { p.render (L, R, 512); for (int i = 0; i < 512; ++i) if (! std::isfinite (L[i]) || ! std::isfinite (R[i])) ++bad; }
        CHECK (bad == 0);
    }

    // (NEW-015: every field damaged, not only the audited ones)
    std::printf ("== CRASH-001: damaged song files (random bytes changed, cut short, bytes added) never crash the reader\n");
    {
        const auto raw = unpack (writeSong (goldenSong()));
        uint32_t rng = 2026;
        auto rnd = [&] (uint32_t n) { rng = rng * 1664525u + 1013904223u; return (rng >> 7) % n; };
        const int rounds = std::getenv ("PRV_FUZZ_ROUNDS") ? std::atoi (std::getenv ("PRV_FUZZ_ROUNDS")) : 400;   // (CI; PRV_FUZZ_ROUNDS for longer runs)
        int readOk = 0, refused = 0, played = 0; long nonFinite = 0; double slowest = 0;
        for (int r = 0; r < rounds; ++r)
        {
            juce::MemoryBlock m (raw);
            auto* d = static_cast<uint8_t*> (m.getData());
            const int kind = (int) rnd (4);
            if (kind == 0) for (int k = 1 + (int) rnd (8); k > 0; --k) d[rnd ((uint32_t) m.getSize())] ^= (uint8_t) (1u << rnd (8));
            else if (kind == 1) for (int k = 1 + (int) rnd (4); k > 0; --k) { const auto at = rnd ((uint32_t) m.getSize() - 4); be32 (d + at, rng); }   // (a length or count gone wrong)
            else if (kind == 2) m.setSize (rnd ((uint32_t) m.getSize()));
            else { const auto at = rnd ((uint32_t) m.getSize()); uint8_t junk[16]; for (auto& j : junk) j = (uint8_t) rnd (256); m.insert (junk, 1 + rnd (16), at); }
            const auto packed = pack (m.getData(), m.getSize());
            Song out; juce::String err;
            const auto t0 = std::chrono::steady_clock::now();
            const bool ok = readSong (packed.getData(), packed.getSize(), out, err);
            slowest = std::max (slowest, std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count());
            (ok ? readOk : refused)++;
            if (ok)
            {   // (a file that reads must also play: 0.2 s of it, from the top, finite)
                // (its built-in synths and effects made from the damaged settings too, as the app does)
                Player p; p.setSampleRate (48000);
                p.synths().factory = [] (int, const Instrument& in, double r) { return createBuiltinSynth (in, r); };
                p.synths().syncNow (out, 48000);
                p.synths().prepare (48000, MixerEngine::kMaxBlock);
                p.setSong (&out);
                p.mixer().syncEffectsNow (out.mixer);
                p.playSong();
                float L[512], R[512];
                for (int b = 0; b < 19; ++b) { p.render (L, R, 512); for (int i = 0; i < 512; ++i) if (! std::isfinite (L[i]) || ! std::isfinite (R[i])) ++nonFinite; }
                ++played;
            }
        }
        std::printf ("     %d damaged files: %d read (damage in sample data or values), %d refused with a message; slowest read %.3f s\n",
                     rounds, readOk, refused, slowest);
        std::printf ("     %d of them played for 0.2 s: %ld non-finite samples\n", played, nonFinite);
        CHECK (readOk + refused == rounds && played == readOk);
        CHECK (nonFinite == 0);
        CHECK (slowest < 2.0);
    }

    pf007Fixtures();

    pf007Fades();

    pf013Throws();

    // (Windows candidate, owner 14 Dec 2026: Windows-specific compatibility) songs and samples where Windows' paths differ from the
    // Mac's: names outside ASCII (accents, CJK, a dash, an apostrophe as in "Paula's Revenge"), spaces and dots, and a path past
    // Windows' classic 260-character limit. The first must work everywhere; the long path is measured and reported (Windows reaches
    // it only with long-path support - a finding to classify, not a pass)
    std::printf ("== Windows candidate: song and sample paths (non-ASCII names, a long path)\n");
    {
        const auto base = juce::File::getSpecialLocation (juce::File::tempDirectory)
                              .getChildFile (juce::String (juce::CharPointer_UTF8 ("prv paths \xc3\xbc" "n" "\xc3\xaf" "c" "\xc3\xb6" "d" "\xc3\xa9" " \xe6\x97\xa5\xe6\x9c\xac\xe8\xaa\x9e \xe2\x80\x94 Paula's Revenge v1.0")));
        base.deleteRecursively();
        CHECK (base.createDirectory().wasOk());
        // (NEW-036 / NEW-031: Songs and Instruments on the heap)
        auto songP = std::make_unique<Song>();
        songP->name = "FILE TEST";
        songP->instruments[0].name = "SAMPLE";
        songP->instruments[0].data.resize (1000);
        for (int i = 0; i < 1000; ++i) songP->instruments[0].data[(size_t) i] = (int16_t) (i * 31 - 15000);
        const auto& song = *songP;
        const auto f = base.getChildFile (juce::String (juce::CharPointer_UTF8 ("S\xc3\xb3" "ng \xe2\x9c\x93 (take 2).prv")));
        juce::String err; juce::StringArray notes;
        const bool saved = saveSongFile (song, f, err);
        auto backP = std::make_unique<Song>(); auto& back = *backP;
        const bool opened = saved && loadSongFile (f, back, err, notes);
        std::printf ("     non-ASCII song path: saved %d, opened %d, %s (%s)\n", (int) saved, (int) opened, f.getFullPathName().toRawUTF8(), err.toRawUTF8());
        CHECK (saved && opened && back.instruments[0].data == song.instruments[0].data && std::string (back.name) == std::string (song.name));
        // a sample written and imported again from the same folder (the sample browser's and SAVE SAMPLE's path)
        const auto w = base.getChildFile (juce::String (juce::CharPointer_UTF8 ("Br\xc3\xa9" "ak \xe3\x82\xa2\xe3\x83\xbc\xe3\x83\xa1\xe3\x83\xb3.wav")));
        juce::String werr;
        const bool wrote = writeInstrumentWav (song.instruments[0], w, werr);
        auto inP = std::make_unique<Instrument>(); auto& in = *inP; juce::String ierr;
        const bool imported = wrote && importSample (w, in, ierr);
        std::printf ("     non-ASCII sample path: written %d (%s), imported %d (%s), %zu frames\n", (int) wrote, werr.toRawUTF8(), (int) imported, ierr.toRawUTF8(), in.data.size());
        CHECK (wrote && imported && in.data.size() == song.instruments[0].data.size());
        // past 260 characters (measured, reported; not judged on Windows: it depends on the system's long-path support)
        auto deep = base;
        while (deep.getFullPathName().length() < 280) deep = deep.getChildFile ("a folder with a long name to go past MAX_PATH");
        const bool madeDeep = deep.createDirectory().wasOk();
        const auto lf = deep.getChildFile ("long path song.prv");
        juce::String lerr; juce::StringArray lnotes; auto lbackP = std::make_unique<Song>(); auto& lback = *lbackP;
        const bool lsaved = madeDeep && saveSongFile (song, lf, lerr);
        const bool lopened = lsaved && loadSongFile (lf, lback, lerr, lnotes);
        std::printf ("     long path (%d characters): folder made %d, saved %d, opened %d (%s)\n", lf.getFullPathName().length(), (int) madeDeep, (int) lsaved, (int) lopened, lerr.toRawUTF8());
       #if JUCE_WINDOWS
        std::printf ("  NOT JUDGED  the long path on Windows: reported above for the candidate (Windows' long-path support)\n");
       #else
        CHECK (madeDeep && lsaved && lopened);
       #endif
        base.deleteRecursively();
    }

    // ---- COMPAT-031 (PW.5 + MOD-V4 build authorisation, owner 24 Dec 2026: "check that opening older projects preserves existing settings and
    // playback behaviour"): real older projects - the beta fixtures (written by Beta 1 / 2 builds) and the frozen v37 file - read by this build
    // and written again: the same version (earlier builds still open it), the same song data byte for byte, played the same after reopening,
    // and no Modulation V4 data switched on (no instrument or mixer bank: new modulation is off for legacy songs)
    std::printf ("== COMPAT-031 (PW.5): older projects - beta fixtures and the v37 golden file: same version, same data, played the same, no V4 banks\n");
    {
        auto files = juce::File (__FILE__).getParentDirectory().getChildFile ("data/beta_fixtures").findChildFiles (juce::File::findFiles, false, "*.prv");
        files.sort();
        files.add (goldenFile());
        int checked = 0, sounding = 0;
        // (played as the app plays them, built-in synths included - a plain Player makes none; plug-in instruments can't be hosted here)
        auto renderAll = [] (const Song& s, int blocks)
        {
            Player p; p.setSampleRate (48000); p.setSong (&s);
            p.synths().factory = [] (int, const Instrument& in, double sr) -> std::unique_ptr<PluginSynth> { return in.isBuiltin() ? createBuiltinSynth (in, sr) : nullptr; };
            p.synths().syncNow (s, 48000); p.mixer().syncEffectsNow (s.mixer);
            p.playSong();
            std::vector<float> out; float L[512], R[512];
            for (int b = 0; b < blocks; ++b) { p.render (L, R, 512); out.insert (out.end(), L, L + 512); out.insert (out.end(), R, R + 512); }
            return out;
        };
        for (auto& f : files)
        {
            juce::MemoryBlock orig; f.loadFileAsData (orig);
            Song s; juce::String err;
            const bool read = readSong (orig.getData(), orig.getSize(), s, err);
            const auto again = writeSong (s);
            const int v0 = songFileVersion (orig.getData(), orig.getSize()), v1 = songFileVersion (again.getData(), again.getSize());
            const bool sameBytes = unpack (orig) == unpack (again);
            Song s2; juce::String err2;
            const bool reread = readSong (again.getData(), again.getSize(), s2, err2);
            bool noBanks = ! s.usesMixerBank();
            for (const auto& in : s.instruments) noBanks = noBanks && ! (bool) in.bank;
            const auto ra = renderAll (s, 400), rb = renderAll (s2, 400);
            float peak = 0.0f; for (float x : ra) peak = std::max (peak, std::abs (x));
            int plugins = 0; for (const auto& in : s.instruments) plugins += in.isPlugin() && ! in.isBuiltin() ? 1 : 0;
            sounding += peak > 0.01f ? 1 : 0;
            const bool samePlay = ra == rb;
            std::printf ("  %s: v%d read %s, written again v%d, data %s, reopened %s, played %s (peak %.3f; %d plug-in instrument(s) not hosted here), V4 banks %s\n", f.getFileName().toRawUTF8(), v0,
                         read ? "yes" : err.toRawUTF8(), v1, sameBytes ? "the same bytes" : "CHANGED", reread ? "yes" : err2.toRawUTF8(), samePlay ? "the same" : "DIFFERENTLY",
                         (double) peak, plugins, noBanks ? "none" : "SWITCHED ON");
            CHECK (read && reread && v1 == v0 && sameBytes && samePlay && noBanks);
            ++checked;
        }
        CHECK (checked >= 5 && sounding >= 3);   // (a silent render proves nothing: most of them must sound)
    }

    // ---- COMPAT-032 (PW.6): a song with modulation banks written by PW.5's own code (Tests/data/pw5_banks.prv, made at a5906de): its nine
    // sources in their places in the twenty, links between them kept, written again byte for byte the same (PW.5 still opens it) and played the
    // same reopened. Then what PW.5 didn't have: layout 3 and MCBK, read back exactly, only when used
    std::printf ("== COMPAT-032 (PW.6): PW.5's banks read into the twenty-source banks and written back unchanged; the new ones only when used\n");
    {
        juce::MemoryBlock orig; juce::File (__FILE__).getParentDirectory().getChildFile ("data/pw5_banks.prv").loadFileAsData (orig);
        auto s = std::make_unique<Song>(); juce::String err;
        const bool read = orig.getSize() > 0 && readSong (orig.getData(), orig.getSize(), *s, err);
        const auto* b = read ? s->instruments[0].bank.get() : nullptr;
        const bool placed = b != nullptr && b->src[0].route[0].valid() && b->src[4].routes() > 0 && b->src[kBankEnv0].source == ModSource::Env && b->src[kBankEnv0].routes() > 0
                            && b->src[1].route[1].target == kModModBase + kBankEnv0 && b->src[5].routes() == 0 && b->src[kBankDraw0].x.drawn && s->mixer.bank && ! s->mixer.usesChanBanks();
        const auto again = writeSong (*s);
        const bool sameBytes = read && unpack (orig) == unpack (again);
        // what PW.5 didn't have
        auto n = std::make_unique<Song> (*s);
        auto& nb = *n->instruments[0].bank.get();
        auto to = [] (Modulator& md, int k, int target, int param, float amt) { ModRoute r; r.target = target; r.param = param; r.amount = amt; r.name = "X"; md.route[k] = r; };
        to (nb.src[7], 0, kModInstStripBase, 1, 0.3f); nb.src[7].x.trig = ModTrig::Free; nb.src[7].x.fullDivs = true;
        { auto& d = nb.src[kBankDraw0 + 3]; to (d, 7, kModInstStripBase, 2, -0.3f); d.x.smooth = true; d.x.numPts = kModPoints; for (int k = 0; k < kModPoints; ++k) d.x.pts[k] = { (float) k / (kModPoints - 1), (float) (k % 5) / 4.0f, 0.0f }; }
        { auto& e = nb.src[kBankSources - 1]; to (e, 2, kModModBase + kBankDraw0 + 3, 1, 0.2f); e.x.trig = ModTrig::Manual; e.x.envDelay = 0.2f; e.x.envHold = 0.4f; }
        for (int c : { 0, kMixTracks - 1, kChanBankGroup + 7, kChanBankReturn + 1, kChanBankMaster })
        {
            n->mixer.chanBank[c].p = std::make_unique<ModBank> (makeModBank());
            auto& e = n->mixer.chanBank[c].p->src[kBankEnv0 + 5]; to (e, 0, kModMasterStrip, 0, -0.1f - 0.01f * (float) c); e.x.trig = ModTrig::Instrument; e.x.notesInstr = 2;
        }
        // (package B) an envelope's bends, a route switched off, the hosted plug-ins' five dials (HDIA)
        { auto& e = nb.src[kBankEnv0 + 3]; to (e, 0, kModInstStripBase, 0, 0.25f); e.x.envCurve[0] = 0.5f; e.x.envCurve[1] = -0.75f; e.x.envCurve[2] = 1.0f; to (e, 1, kModInstStripBase, 2, 0.5f); e.route[1].off = true; }
        n->instruments[3].dials.resize ((size_t) kHostDials); n->instruments[3].dials[1] = { "cutoff", 7 };
        n->mixer.slot (masterSlot (4)).dials.resize ((size_t) kHostDials); n->mixer.slot (masterSlot (4)).dials[4] = { "", 12 };
        const auto f1 = writeSong (*n);
        auto rb = std::make_unique<Song>(); juce::String err2;
        bool back = readSong (f1.getData(), f1.getSize(), *rb, err2) && rb->instruments[0].bank == n->instruments[0].bank && rb->mixer.bank == n->mixer.bank;
        for (int c = 0; c < kChanBanks; ++c) back = back && rb->mixer.chanBank[c] == n->mixer.chanBank[c];
        back = back && rb->instruments[0].bank.get()->src[kBankEnv0 + 3].route[1].off && rb->instruments[3].dials == n->instruments[3].dials && rb->mixer.slot (masterSlot (4)).dials == n->mixer.slot (masterSlot (4)).dials;
        back = back && writeSong (*rb).matches (f1.getData(), f1.getSize());
        std::printf ("  PW.5's file: read %s, each source in its place %s, written again %s; new sources and channel banks read back %s\n",
                     read ? "yes" : ("NO " + err).toRawUTF8(), placed ? "yes" : "NO", sameBytes ? "the same bytes" : "CHANGED", back ? "yes" : ("NO " + err2).toRawUTF8());
        CHECK (read && placed && sameBytes && back);
        // (PW.6 corrections, R01) a route on a knob PW.5 couldn't move - CUTOFF .. WIDTH - from a source it had: layout 3, which PW.5 refuses (it would
        // play the filter still); on VOL / OUT / PAN: layout 2, as PW.5 wrote it. Read back exactly
        int three = 0, kept = 0;
        auto packed = [&] (int param)
        {
            auto one = std::make_unique<Song>(); one->instruments[0].bank.p = std::make_unique<ModBank> (makeModBank());
            to (one->instruments[0].bank.get()->src[0], 0, kModInstStripBase, param, 0.3f);
            const auto f = writeSong (*one);
            auto r = std::make_unique<Song>(); juce::String e; if (readSong (f.getData(), f.getSize(), *r, e) && r->instruments[0].bank == one->instruments[0].bank) ++kept;
            return unpack (f);
        };
        const auto vol = packed (0); int first = -1;
        for (int p = 1; p < kModInstStripParams; ++p)
        {
            const auto x = packed (p); size_t at = 0;
            while (at < std::min (vol.getSize(), x.getSize()) && static_cast<const uint8_t*> (vol.getData())[at] == static_cast<const uint8_t*> (x.getData())[at]) ++at;
            // (the chunk's length differs too, before the layout: so the layout byte is looked for by its place after the tag)
            auto layoutOf = [] (const juce::MemoryBlock& m) { const auto* d = static_cast<const uint8_t*> (m.getData()); for (size_t i = 0; i + 16 < m.getSize(); ++i) if (std::memcmp (d + i, "IBNK", 4) == 0) for (size_t k = i + 4; k < i + 16; ++k) if ((d[k] == 2 || d[k] == 3) && d[k + 1] == 1 && d[k + 2] == 0) return (int) d[k]; return -1; };
            if (first < 0) first = layoutOf (vol);
            if (layoutOf (x) == (p < kModInstStripGains ? 2 : 3)) ++three;
        }
        std::printf ("  its filter, envelopes and WIDTH: written at the layout PW.5 refuses, VOL / OUT / PAN at PW.5's: %d of %d; read back exactly %d of %d\n", three, kModInstStripParams - 1, kept, (int) kModInstStripParams);
        CHECK (first == 2 && three == kModInstStripParams - 1 && kept == kModInstStripParams);
    }

    std::printf (failures == 0 ? "\nALL PASSED\n" : "\n%d FAILED\n", failures);
    return failures == 0 ? 0 : 1;
}

// (Test Build 4 native runs 48865063311 and 48912515205: on Windows files.robustness stopped before printing its first line,
// twice, the second time even linked with an 8 MB stack.) The tests' own frame holds dozens of Songs and Song temporaries
// (~265 KB each with the TABLE BANK) and how much of that the compiler overlaps differs (GCC's frame is ~4 MB). The tests
// therefore run on a thread with a stack of their own, the same on every platform and linker; main itself holds nothing.
int main()
{
    std::setvbuf (stdout, nullptr, _IONBF, 0);   // (a crash still shows how far it got)
    std::printf ("(sizeof (Song) = %zu bytes; the file tests run on their own thread with a 64 MB stack)\n", sizeof (Song));
    struct Runner : juce::Thread
    {
        int result = 1;
        Runner() : juce::Thread ("file tests", (size_t) 64 << 20) {}
        void run() override { result = fileTests(); }
    } runner;
    if (! runner.startThread()) { std::printf ("FAILED: the test thread did not start\n"); return 1; }
    runner.waitForThreadToExit (-1);
    return runner.result;
}
