#include <tuple>
#include <cstdlib>
#include <thread>
#include <limits>
#include <map>
#include <array>
// Engine tests: render, pitch check, MOD round-trip, loader fuzzing.
// Build: c++ -std=c++20 -O1 -g -fsanitize=address,undefined -I Source Tests/EngineTest.cpp Source/engine/*.cpp
#include <filesystem>
#include "engine/Numeric.h"
#include "engine/EventQueue.h"
#include "engine/FxKit.h"
#include <fstream>
#include <chrono>
#include "engine/Player.h"
#include "engine/BuiltinSynths.h"
#include "engine/ReeseSynth.h"
#include "engine/RaveSynth.h"
#include "engine/RomSynth.h"
#include "engine/RomBank.h"
#include "engine/MorphFilter.h"
#include "engine/MorphSynth.h"
#include "engine/AcidSynth.h"
#include "engine/Tg101Synth.h"
#include "engine/HelixSynth.h"
#include "engine/CraftySynth.h"
#include "engine/PadSynth.h"
#include "engine/Crunch.h"
#include "engine/LowEnd.h"
#include "engine/GearMaps.h"
#include "engine/DeviceMods.h"
#include "engine/MuteSolo.h"
#include "engine/FxIdentity.h"
#include "engine/FactoryTables.h"
#include "engine/FxLibrary.h"
#include "engine/AkaiSysex.h"
#include <set>
#include "engine/Capture.h"
#include "engine/ChordDetect.h"
#include "engine/Recorder.h"
#include "engine/SampleTools.h"
#include "engine/CvOut.h"
#include "engine/DuckPaths.h"   // (CP16 review s6: study code, the tests only)
#include "engine/Groove.h"
#include "engine/BreakTools.h"
#include "engine/StretchSync.h"
#include "engine/ModuleIO.h"
#include "engine/SongOps.h"
#include "engine/RoutingGraph.h"
#include "engine/MixRouting.h"
#include "engine/Commands.h"
#include "engine/TimeStretch.h"
#include "engine/Slicer.h"
#include "engine/Mixer.h"
#include "engine/Effects.h"
#include "engine/PluginSynth.h"
#include "engine/MidiOut.h"
#include "engine/Bounce.h"
#include "engine/Commands.h"
#include "AkaizerGolden.h"
#include <cstdio>
#include <cstring>
#include <algorithm>
#include <cmath>
#include <set>
#include <functional>
#include <random>
#include <fstream>
#include <cstdlib>

using namespace prv;

static int failures = 0;
#define CHECK(cond) do { if (! (cond)) { std::printf ("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond); ++failures; } } while (0)

// (mixer stages 6 / 11) every allocation on a thread while it counts (the audio-thread checks: process() must allocate nothing)
static thread_local bool tAllocCount = false;
static std::atomic<long> gTestAllocs { 0 };
void* operator new (std::size_t n)
{
    if (tAllocCount) gTestAllocs.fetch_add (1, std::memory_order_relaxed);
    if (void* p = std::malloc (n == 0 ? 1 : n)) return p;
    throw std::bad_alloc();
}
void* operator new[] (std::size_t n) { return operator new (n); }
void operator delete (void* p) noexcept { std::free (p); }
void operator delete[] (void* p) noexcept { std::free (p); }
void operator delete (void* p, std::size_t) noexcept { std::free (p); }
void operator delete[] (void* p, std::size_t) noexcept { std::free (p); }

static Song makeSong()
{
    auto sHeap = std::make_unique<Song>(); Song& s = *sHeap;
    s.name = "TEST TUNE";
    auto& sq = s.instruments[0];
    sq.name = "SQUARE";
    sq.data.resize (32);
    for (int i = 0; i < 32; ++i) sq.data[(size_t) i] = (int16_t) (i < 16 ? 20000 : -20000);
    sq.loopStart = 0; sq.loopLength = 32; sq.volume = 48;

    auto& nz = s.instruments[1];
    nz.name = "NOISE HAT";
    std::mt19937 rng (1);
    nz.data.resize (2000);
    for (int i = 0; i < 2000; ++i) nz.data[(size_t) i] = (int16_t) ((int) (rng() % 40000) - 20000) * (2000 - i) / 2000;

    s.blocks.assign (2, Block{});
    auto& b = s.blocks[0];
    for (int l = 0; l < 64; l += 4)
    {
        b.at (l, 0) = Cell { 25, 1, 0, 0 };          // C-2
        b.at (l + 2, 1) = Cell { 37, 2, 0xC, 0x20 };  // hat
    }
    b.at (8, 0)  = Cell { 25, 1, 0x0, 0x37 };         // arpeggio
    b.at (16, 0) = Cell { 25, 1, 0x4, 0x46 };         // vibrato
    b.at (20, 0) = Cell { 37, 0, 0x3, 0x08 };         // tone porta to C-3
    b.at (24, 2) = Cell { 0, 0, 0xE, 0x00 };          // LED on
    b.at (28, 2) = Cell { 0, 0, 0xE, 0x01 };          // LED off
    b.at (30, 3) = Cell { kNoteOff, 0, 0, 0 };
    b.at (40, 4) = Cell { 49, 1, 0xA, 0x02 };         // track 5 vol slide
    b.at (48, 5) = Cell { 49, 2, 0xE, 0x93 };         // retrig
    b.at (60, 6) = Cell { 0, 0, 0xF, 0x8C };          // tempo 140
    auto& b2 = s.blocks[1];
    b2.lines = 32;
    b2.at (0, 0) = Cell { 37, 1, 0, 0 };
    b2.at (10, 1) = Cell { 0, 0, 0xD, 0x00 };         // break
    s.sequence = { 0, 1, 0 };
    return s;
}

static void testRender()
{
    auto sHeap = std::make_unique<Song> (makeSong()); Song& s = *sHeap;
    auto pHeap = std::make_unique<Player>(); Player& p = *pHeap; p.setSampleRate (48000); p.setSong (&s);
    for (int mode = 0; mode < 3; ++mode)
    {
        p.options.zeroOrderHold = mode != 2;
        p.options.eightBit = mode != 2;
        p.options.model = mode == 0 ? PaulaOptions::Model::A500 : mode == 1 ? PaulaOptions::Model::A1200 : PaulaOptions::Model::Clean;
        p.playSong();
        std::vector<float> L (48000 * 10), R (L.size());
        p.render (L.data(), R.data(), (int) L.size());
        double sum = 0; float peak = 0; bool finite = true;
        for (size_t i = 0; i < L.size(); ++i)
        {
            finite &= std::isfinite (L[i]) && std::isfinite (R[i]);
            peak = std::max ({ peak, std::abs (L[i]), std::abs (R[i]) });
            sum += L[i] * L[i] + R[i] * R[i];
        }
        const double rms = std::sqrt (sum / (2.0 * L.size()));
        std::printf ("render mode %d: peak %.3f rms %.4f\n", mode, peak, rms);
        CHECK (finite); CHECK (peak <= 1.0f); CHECK (rms > 0.01);
        if (mode == 0)
        {
            if (const char* outPath = std::getenv ("PRV_RENDER_OUT"))
            {
                std::ofstream f (outPath, std::ios::binary);
                f.write ((const char*) L.data(), (std::streamsize) (L.size() * sizeof (float)));
            }
        }
    }
}

// (v0.93) a live note QUANTISEd ahead of playback: that cell doesn't play this time round (it was heard as played),
// and does the next time
// (v0.95) LAYER: an instrument playing another track's notes on its own track - only where that track has none of its own
static void testLayer()
{
    auto sHeap = std::make_unique<Song> (makeSong()); Song& s = *sHeap;
    s.blocks[0].clear();
    s.blocks[0].lines = 16;
    s.blocks[0].at (0, 0) = Cell { 37, 1, 0, 0 };
    s.blocks[0].at (4, 0) = Cell { 49, 1, 0, 0 };
    s.blocks[0].at (8, 0) = Cell { kNoteOff, 0, 0, 0 };
    s.sequence = { 0 };
    s.instruments[0].layerFrom = 0; s.instruments[0].layerTrack = 3;   // instrument 1 (a looped square) plays track 1's notes on track 4
    auto pHeap = std::make_unique<Player>(); Player& p = *pHeap; p.setSampleRate (48000); p.setSong (&s);
    p.options.model = PaulaOptions::Model::Clean;
    p.playBlock (0);
    const int lineLen = (int) (48000 * 2.5 / 125 * 6);
    std::vector<float> L ((size_t) lineLen), R ((size_t) lineLen);
    int notes4[16] {}, on4[16] {};
    for (int l = 0; l < 12; ++l)
    {
        p.render (L.data(), R.data(), lineLen);
        notes4[l] = p.voiceNote (3); on4[l] = p.voiceActive (3) ? 1 : 0;
    }
    std::printf ("layer on track 4: notes %d %d (lines 0, 4), sounding at line 2: %d, after the OFF (line 10): %d\n", notes4[0], notes4[4], on4[2], on4[10]);
    CHECK (on4[2] == 1 && notes4[0] == 37 && notes4[4] == 49);
    CHECK (on4[10] == 0);   // (OFF cuts: no envelope)
}

// ---------------------------------------------------------------- v0.99: TABLES (as on the M8)
static int zeroCrossings (const std::vector<float>& v)
{
    int n = 0;
    for (size_t i = 1; i < v.size(); ++i) if ((v[i - 1] < 0) != (v[i] < 0)) ++n;
    return n;
}

// (Beta 3.1 Test Build 4, PF-027) the TABLE BANK and &xx: per-note bank tables, & over $, empty / missing slots as without &,
// nothing written (an instrument's TABLE ON, the bank), several voices at once, retriggers, HOP, the helpers
static void testTableBank()
{
    std::printf ("\n== TABLE BANK (&xx)\n");
    const int tickLen = (int) (48000 * 2.5 / 125);
    auto mk = [] (Song& s)
    {
        s = makeSong();
        s.blocks[0].clear(); s.blocks[0].lines = 16; s.sequence = { 0 };
        s.instruments[1] = s.instruments[0];   // (two sample instruments, their tables empty and off)
        s.instruments[0].table = InstrumentTable {}; s.instruments[1].table = InstrumentTable {};
        // bank slot 05 (&05): +7 on row 1; slot 0A (&0A): VOL 20 on row 1; instrument 2's table: +12 on row 1
        s.tableBank[4].name = "FIFTH"; s.tableBank[4].table.speed = 1; s.tableBank[4].table.rows[1].note = 7;
        s.tableBank[9].name = "HALF"; s.tableBank[9].table.speed = 1; s.tableBank[9].table.rows[1].vol = 0x20;
        s.tableBank[5].name = "NAME ONLY";   // (&06: a slot with a name and no rows)
        s.instruments[1].table.speed = 1; s.instruments[1].table.rows[1].note = 12;
    };
    CHECK (commandChar (kCmdBank) == '&' && commandFromChar ('&') == kCmdBank && commandKnown (kCmdBank) && ! commandKnown (42) && ! commandKnown (43));
    CHECK (commandName (kCmdBank) == "TABLE BANK" && describeCommand (kCmdBank, 0x07).find ("TABLE BANK TABLE 07") != std::string::npos);
    CHECK (! isProTrackerCommand (kCmdBank));
    bool inList = false; for (const auto& c : commandList()) if (c.cmd == kCmdBank && std::string (c.code) == "&") inList = true;
    CHECK (inList);
    // one note with &05, its instrument's table off: it plays bank table 05; & over $; an empty slot and &00: as without &
    {
        auto sHeap = std::make_unique<Song>(); Song& s = *sHeap; mk (s);
        s.blocks[0].at (0, 0) = Cell { 37, 1, kCmdBank, 0x05 };                  // track 1: &05 -> +7
        s.blocks[0].at (0, 1) = Cell { 37, 1, kCmdBank, 0x05, kCmdTable, 0x02 }; // track 2: &05 and $02 -> & wins, +7
        s.blocks[0].at (0, 2) = Cell { 37, 1, kCmdBank, 0x06, kCmdTable, 0x02 }; // track 3: &06 has no rows -> $02, +12
        s.blocks[0].at (0, 3) = Cell { 37, 1, kCmdBank, 0x00 };                  // track 4: &00 -> no table (1's is off)
        s.blocks[0].at (0, 4) = Cell { 37, 2, kCmdBank, 0x0A };                  // track 5: another instrument, &0A -> level 20
        s.blocks[0].at (0, 5) = Cell { 37, 1, kCmdBank, 0x7F };                  // track 6: &7F, a slot never filled -> no table
        const auto bankBefore = s.tableBank;
        const auto tableBefore = s.instruments[0].table;
        auto pHeap = std::make_unique<Player>(); Player& p = *pHeap; p.setSampleRate (48000); p.setSong (&s); p.options.model = PaulaOptions::Model::Clean;
        p.playBlock (0);
        std::vector<float> L ((size_t) tickLen), R ((size_t) tickLen);
        p.render (L.data(), R.data(), tickLen); p.render (L.data(), R.data(), tickLen);
        std::printf ("&05: %d semitones (source %d); &05+$02: %d; &06(no rows)+$02: %d; &00: row %d; &0A on instrument 2: level %d; &7F: row %d\n",
                     p.tableSemis (0), p.tableInstrument (0), p.tableSemis (1), p.tableSemis (2), p.tableRow (3), p.tableVol (4), p.tableRow (5));
        CHECK (p.tableSemis (0) == 7 && p.tableInstrument (0) == kTableSourceBank + 4);
        CHECK (p.tableSemis (1) == 7 && p.tableInstrument (1) == kTableSourceBank + 4);
        CHECK (p.tableSemis (2) == 12 && p.tableInstrument (2) == 1);
        CHECK (p.tableRow (3) == -1 && p.tableInstrument (3) == -1);
        CHECK (p.tableVol (4) == 0x20 && p.tableInstrument (4) == kTableSourceBank + 9);
        CHECK (p.tableRow (5) == -1);
        // nothing written: the instrument's TABLE ON, its table, the bank
        CHECK (s.instruments[0].table == tableBefore && ! s.instruments[0].table.on && s.tableBank == bankBefore);
    }
    // the next note on the track picks its table again (no & carried on); a retrigger with & starts the table from row 0
    {
        auto sHeap = std::make_unique<Song>(); Song& s = *sHeap; mk (s);
        s.tableBank[4].table.rows[2].note = 3; s.tableBank[4].table.rows[3].note = 5;
        s.blocks[0].at (0, 0) = Cell { 37, 1, kCmdBank, 0x05 };
        s.blocks[0].at (1, 0) = Cell { 37, 1, 0, 0 };                // plain: its own table (off) -> none
        s.blocks[0].at (2, 0) = Cell { 37, 1, kCmdBank, 0x05 };      // again: from row 0
        auto pHeap = std::make_unique<Player>(); Player& p = *pHeap; p.setSampleRate (48000); p.setSong (&s); p.options.model = PaulaOptions::Model::Clean;
        p.playBlock (0);
        std::vector<float> L ((size_t) tickLen), R ((size_t) tickLen);
        p.render (L.data(), R.data(), tickLen - 1);
        int src[18] {}, row[18] {};
        for (int k = 0; k < 18; ++k) { src[k] = p.tableInstrument (0); row[k] = p.tableRow (0); p.render (L.data(), R.data(), tickLen); }
        std::printf ("line 0 source %d, line 1 source %d, line 2 source %d row %d\n", src[0], src[6], src[12], row[12]);
        CHECK (src[0] == kTableSourceBank + 4 && src[6] == -1 && src[12] == kTableSourceBank + 4 && row[12] == 1);
    }
    // HOP and SPEED in a bank table: +0 +4 +7, back to the top for ever, a row every 2 ticks
    {
        auto sHeap = std::make_unique<Song>(); Song& s = *sHeap; mk (s);
        auto& t = s.tableBank[19].table;   // &14
        s.tableBank[19].name = "MAJOR";
        t.speed = 2; t.rows[0].note = 0; t.rows[1].note = 4; t.rows[2].note = 7; t.rows[3].cmd = kCmdHop; t.rows[3].param = 0x00;
        s.blocks[0].at (0, 0) = Cell { 37, 1, kCmdBank, 0x14 };
        auto pHeap = std::make_unique<Player>(); Player& p = *pHeap; p.setSampleRate (48000); p.setSong (&s); p.options.model = PaulaOptions::Model::Clean;
        p.playBlock (0);
        std::vector<float> L ((size_t) tickLen), R ((size_t) tickLen);
        p.render (L.data(), R.data(), tickLen - 1);
        int got[12] {};
        for (int k = 0; k < 12; ++k) { got[k] = p.tableSemis (0); p.render (L.data(), R.data(), tickLen); }
        std::printf ("bank arp by tick: %d %d %d %d %d %d %d %d %d %d\n", got[0], got[1], got[2], got[3], got[4], got[5], got[6], got[7], got[8], got[9]);
        CHECK (got[0] == 0 && got[2] == 4 && got[4] == 7 && got[8] == 0 && got[10] == 4);
    }
    // an instrument with its own table ON: & borrows a bank table for one note, the next plain note has its own again
    {
        auto sHeap = std::make_unique<Song>(); Song& s = *sHeap; mk (s);
        s.instruments[0].table.on = true; s.instruments[0].table.speed = 1; s.instruments[0].table.rows[1].note = -5;
        s.blocks[0].at (0, 0) = Cell { 37, 1, kCmdBank, 0x05 };
        s.blocks[0].at (1, 0) = Cell { 37, 1, 0, 0 };
        auto pHeap = std::make_unique<Player>(); Player& p = *pHeap; p.setSampleRate (48000); p.setSong (&s); p.options.model = PaulaOptions::Model::Clean;
        p.playBlock (0);
        std::vector<float> L ((size_t) tickLen), R ((size_t) tickLen);
        p.render (L.data(), R.data(), tickLen); p.render (L.data(), R.data(), tickLen);
        const int first = p.tableSemis (0);
        for (int k = 0; k < 6; ++k) p.render (L.data(), R.data(), tickLen);
        const int second = p.tableSemis (0);
        std::printf ("own table ON: &05 note %d semitones, the next note %d; TABLE ON still %d\n", first, second, (int) s.instruments[0].table.on);
        CHECK (first == 7 && second == -5 && s.instruments[0].table.on);
    }
    // the bank audition (the TABLE BANK page's HOLD TO PLAY): the preview voice plays bank slot 05 with instrument 1
    {
        auto sHeap = std::make_unique<Song>(); Song& s = *sHeap; mk (s);
        auto pHeap = std::make_unique<Player>(); Player& p = *pHeap; p.setSampleRate (48000); p.setSong (&s); p.options.model = PaulaOptions::Model::Clean;
        p.previewBankTable (4, 0, 37);
        std::vector<float> L ((size_t) tickLen), R ((size_t) tickLen);
        p.render (L.data(), R.data(), tickLen); p.render (L.data(), R.data(), tickLen);
        std::printf ("audition: source %d, row %d\n", p.previewTableSource(), p.previewTableRow());
        CHECK (p.previewTableSource() == kTableSourceBank + 4 && p.previewTableRow() >= 1);
        p.stopTablePreview();
        CHECK (p.previewTableRow() == -1);
        p.previewBankTable (5, 0, 37);   // (a slot with no rows: the plain note, no table)
        p.render (L.data(), R.data(), tickLen);
        CHECK (p.previewTableSource() == -1);
        p.previewBankTable (-1, 0, 37); p.previewBankTable (kBankSlots, 0, 37); p.previewBankTable (0, kMaxInstruments, 37);   // (out of range: nothing)
    }
    // the helpers: first free slot, how many notes use a slot, & pointing at an empty slot
    {
        auto sHeap = std::make_unique<Song>(); Song& s = *sHeap; mk (s);
        CHECK (firstFreeBankSlot (s) == 0);
        s.tableBank[0].name = "A";
        CHECK (firstFreeBankSlot (s) == 1);
        s.blocks[0].at (0, 0) = Cell { 37, 1, kCmdBank, 0x05 };
        s.blocks[0].at (4, 2) = Cell { 37, 1, 0, 0, kCmdBank, 0x05 };
        s.blocks[0].at (5, 2) = Cell { 37, 1, kCmdBank, 0x30 };
        CHECK (bankUses (s, 4) == 2 && bankUses (s, 0x2F) == 1 && bankUses (s, 0) == 0 && bankUses (s, -1) == 0);
        const auto empty = emptyBankReferences (s);
        CHECK (empty.size() == 1 && empty[0] == 0x2F);
        CHECK (s.usesBankCommand() && s.needsV40());
        auto noneHeap = std::make_unique<Song>(); Song& none = *noneHeap; CHECK (! none.needsV40() && ! none.bankUsed() && none.tableAt (kTableSourceBank) == &none.tableBank[0].table && none.tableAt (-1) == nullptr && none.tableAt (kTableSourceBank + kBankSlots) == nullptr);
        for (int i = 0; i < kBankSlots; ++i) s.tableBank[(size_t) i].name = "X";
        CHECK (firstFreeBankSlot (s) == -1);
    }
    // a MOD export leaves & out, like every non-ProTracker command (isProTrackerCommand above); an instrument purge keeps an
    // instrument only a bank table's $xx names, and renumbers it there
    {
        auto sHeap = std::make_unique<Song>(); Song& s = *sHeap; mk (s);
        s.instruments[2] = s.instruments[0]; s.instruments[2].name = "THIRD";
        s.tableBank[0].name = "USES 03"; s.tableBank[0].table.rows[0].cmd = kCmdTable; s.tableBank[0].table.rows[0].param = 0x03;
        s.blocks[0].at (0, 0) = Cell { 37, 1, 0, 0 };
        const auto plan = planInstrumentPurge (s);
        CHECK (plan.newIndex[2] >= 0);
    }
}

static void testTables()
{
    std::printf ("\n== TABLES\n");
    const int tickLen = (int) (48000 * 2.5 / 125);
    auto mk = [] (Song& s)
    {
        s = makeSong();
        s.blocks[0].clear(); s.blocks[0].lines = 16; s.sequence = { 0 };
    };
    // an arpeggio, every tick: +0 +3 +7, then back to the top for ever (a row with only a HOP holds the pitch)
    {
        auto sHeap = std::make_unique<Song>(); Song& s = *sHeap; mk (s);
        auto& t = s.instruments[0].table;
        t.on = true; t.speed = 1;
        t.rows[0].note = 0; t.rows[1].note = 3; t.rows[2].note = 7;
        t.rows[3].cmd = kCmdHop; t.rows[3].param = 0x00;
        CHECK (t.used() && commandChar (kCmdHop) == '>' && commandChar (kCmdTable) == '$' && commandFromChar ('$') == kCmdTable);
        s.blocks[0].at (0, 0) = Cell { 37, 1, 0, 0 };
        auto pHeap = std::make_unique<Player>(); Player& p = *pHeap; p.setSampleRate (48000); p.setSong (&s); p.options.model = PaulaOptions::Model::Clean;
        p.playBlock (0);
        // (the first render's ticks are 0 and 1: tickLen - 1 samples first, then a tick per render)
        std::vector<float> L ((size_t) tickLen), R ((size_t) tickLen);
        p.render (L.data(), R.data(), tickLen - 1);
        int got[8] {};
        for (int k = 0; k < 8; ++k) { got[k] = p.tableSemis (0); p.render (L.data(), R.data(), tickLen); }   // (got[k]: after tick k)
        std::printf ("arp by tick: %d %d %d %d %d %d %d %d\n", got[0], got[1], got[2], got[3], got[4], got[5], got[6], got[7]);
        CHECK (got[0] == 0 && got[1] == 3 && got[2] == 7 && got[3] == 7 && got[4] == 0 && got[5] == 3 && got[6] == 7);
    }
    // VOL, a HOP that loops once more (>1y), and SPEED 2
    {
        auto sHeap = std::make_unique<Song>(); Song& s = *sHeap; mk (s);
        auto& t = s.instruments[0].table;
        t.on = true; t.speed = 2;
        t.rows[0].vol = 0x40; t.rows[1].vol = 0x20;
        t.rows[2].cmd = kCmdHop; t.rows[2].param = 0x10;
        t.rows[3].vol = 0x10;
        s.blocks[0].at (0, 0) = Cell { 37, 1, 0, 0 };
        auto pHeap = std::make_unique<Player>(); Player& p = *pHeap; p.setSampleRate (48000); p.setSong (&s); p.options.model = PaulaOptions::Model::Clean;
        p.playBlock (0);
        std::vector<float> L ((size_t) tickLen), R ((size_t) tickLen);
        p.render (L.data(), R.data(), tickLen - 1);
        int vol[16] {};
        for (int k = 0; k < 16; ++k) { vol[k] = p.tableVol (0); p.render (L.data(), R.data(), tickLen); }
        std::printf ("level by tick: %d %d %d %d %d %d %d %d %d %d %d %d %d\n", vol[0], vol[1], vol[2], vol[3], vol[4], vol[5], vol[6], vol[7], vol[8], vol[9], vol[10], vol[11], vol[12]);
        CHECK (vol[0] == 64 && vol[2] == 32 && vol[6] == 64 && vol[8] == 32 && vol[10] == 32 && vol[12] == 16);
    }
    // $xx: another instrument's table for one note; $00: none; an instrument with its table OFF: none
    {
        auto sHeap = std::make_unique<Song>(); Song& s = *sHeap; mk (s);
        auto& t = s.instruments[0].table;
        t.on = false; t.speed = 1;
        t.rows[1].note = 12;
        s.instruments[1] = s.instruments[0]; s.instruments[1].table = InstrumentTable {};
        s.blocks[0].at (0, 0) = Cell { 37, 2, kCmdTable, 0x01 };   // instrument 2 with instrument 1's table
        s.blocks[0].at (0, 1) = Cell { 37, 1, 0, 0 };              // instrument 1, its table off
        auto pHeap = std::make_unique<Player>(); Player& p = *pHeap; p.setSampleRate (48000); p.setSong (&s); p.options.model = PaulaOptions::Model::Clean;
        p.playBlock (0);
        std::vector<float> L ((size_t) tickLen), R ((size_t) tickLen);
        p.render (L.data(), R.data(), tickLen); p.render (L.data(), R.data(), tickLen);
        std::printf ("$01 on instrument 2: %d semitones; instrument 1 with its table off: row %d\n", p.tableSemis (0), p.tableRow (1));
        CHECK (p.tableSemis (0) == 12 && p.tableRow (1) == -1);
    }
    // the pitch is heard: +12 doubles the zero crossings; and SPEED 0 steps a row a line
    {
        auto crossings = [&] (int semis, int speedRows, int& rowAfter6)
        {
            auto sHeap = std::make_unique<Song>(); Song& s = *sHeap; mk (s);
            auto& t = s.instruments[0].table;
            t.on = true; t.speed = speedRows;
            t.rows[0].note = semis; t.rows[15].vol = 0x40;
            s.blocks[0].at (0, 0) = Cell { 37, 1, 0, 0 };
            auto pHeap = std::make_unique<Player>(); Player& p = *pHeap; p.setSampleRate (48000); p.setSong (&s); p.options.model = PaulaOptions::Model::Clean;
            p.playBlock (0);
            std::vector<float> L ((size_t) tickLen * 6 - 1), R ((size_t) tickLen * 6 - 1);
            p.render (L.data(), R.data(), tickLen * 6 - 1);   // (ticks 0-5)
            rowAfter6 = p.tableRow (0);
            return zeroCrossings (L);
        };
        int r0 = 0, r1 = 0;
        const int plain = crossings (0, 1, r0), up = crossings (12, 0, r1);
        std::printf ("zero crossings: as played %d, table +12 %d; after 6 ticks the row is %d (speed 1), %d (speed 0 = a line)\n", plain, up, r0, r1);
        CHECK (std::abs (up - 2 * plain) <= plain / 10 + 4 && r0 == 6 && r1 == 1);
    }
    // played from the keys / the TABLE page while stopped: it still steps
    {
        auto sHeap = std::make_unique<Song>(); Song& s = *sHeap; mk (s);
        auto& t = s.instruments[0].table;
        t.on = false; t.speed = 1;
        t.rows[2].note = 5;
        auto pHeap = std::make_unique<Player>(); Player& p = *pHeap; p.setSampleRate (48000); p.setSong (&s); p.options.model = PaulaOptions::Model::Clean;
        p.previewTable (0, 37);
        std::vector<float> L ((size_t) tickLen * 4), R ((size_t) tickLen * 4);
        p.render (L.data(), R.data(), tickLen * 4);
        std::printf ("the TABLE page's note, stopped: row %d\n", p.previewTableRow());
        CHECK (p.previewTableRow() >= 3);
        p.stopTablePreview();
        CHECK (p.previewTableRow() == -1);
        // (PR-AUD-001 stage 2 prerequisite) the preview sounds the same whether the table is switched on or not, and the
        // song's switch is never touched
        auto preview = [&] (bool on)
        {
            t.on = on;
            auto qHeap = std::make_unique<Player>(); Player& q = *qHeap; q.setSampleRate (48000); q.setSong (&s); q.options.model = PaulaOptions::Model::Clean;
            q.previewTable (0, 37);
            const bool unchanged = s.instruments[0].table.on == on;
            std::vector<float> l ((size_t) tickLen * 6), r ((size_t) tickLen * 6);
            q.render (l.data(), r.data(), tickLen * 6);
            CHECK (unchanged);
            return l;
        };
        CHECK (preview (false) == preview (true));
    }
}

// (v0.96) the Mega Synth filters: every model and type stays bounded; the classic models' low passes cut the top
// ---------------------------------------------------------------- v0.96: the SIDECHAIN DUCK and the PHAT CRUSHER
static double rmsOf (const std::vector<float>& v, int a, int b);
static void testSidechainDuck()
{
    std::printf ("\n== SIDECHAIN DUCK\n");
    // tracks: 0 a kick (bursts), 1 a steady tone (ducked), 2 a steady tone (not ducked), 3 a second trigger (silent)
    const int n = 256, blocks = 160;
    auto run = [&] (DuckSettings d, std::vector<float>& t1, std::vector<float>& t2)
    {
        MixerEngine mx; mx.prepare (48000);
        MixerSettings m; m.duck = d;
        mx.syncEffectsNow (m);
        t1.clear(); t2.clear();
        for (int b = 0; b < blocks; ++b)
        {
            std::vector<float> l[4], r[4];
            for (int t = 0; t < 4; ++t) { l[t].assign (n, 0.0f); r[t].assign (n, 0.0f); }
            for (int i = 0; i < n; ++i)
            {
                const int at = b * n + i;
                const float kick = (at % 12000) < 2400 ? 0.8f * (float) std::sin (at * 0.02) : 0.0f;   // a hit every 250 ms
                l[0][(size_t) i] = r[0][(size_t) i] = kick;
                l[1][(size_t) i] = r[1][(size_t) i] = 0.3f * (float) std::sin (at * 0.05);
                l[2][(size_t) i] = r[2][(size_t) i] = 0.3f * (float) std::sin (at * 0.05);
            }
            float* tl[4] = { l[0].data(), l[1].data(), l[2].data(), l[3].data() };
            float* tr[4] = { r[0].data(), r[1].data(), r[2].data(), r[3].data() };
            std::vector<float> oL (n), oR (n);
            mx.process (m, tl, tr, 4, nullptr, nullptr, oL.data(), oR.data(), n, 120);
            t1.insert (t1.end(), l[1].begin(), l[1].end());   // (tracks are processed in place: after the duck)
            t2.insert (t2.end(), l[2].begin(), l[2].end());
        }
    };
    std::vector<float> a1, a2;
    DuckSettings d; d.from = 1u << 0; d.to = 1u << 1; d.depth = 0.75f; d.releaseMs = 60.0f;
    CHECK (d.on() && ! DuckSettings {}.on());
    run (d, a1, a2);
    const float under = rmsOf (a1, 600, 2000), between = rmsOf (a1, 9000, 11500), free2 = rmsOf (a2, 600, 2000);
    std::printf ("ducked track under the hit %.4f, between hits %.4f, the other track %.4f\n", under, between, free2);
    CHECK (under < between * 0.35f && between > 0.16f && free2 > 0.19f);
    // a track that's both a trigger and a target only triggers; nothing in TO: nothing happens
    d.to = (1u << 1) | (1u << 0);
    run (d, a1, a2); CHECK (rmsOf (a1, 600, 2000) < 0.1f);
    d.to = 0; CHECK (! d.on());
    run (d, a1, a2); CHECK (rmsOf (a1, 600, 2000) > 0.19f);
    // the second (silent) trigger ducks nothing; the kick still does
    d.from = (1u << 3); d.to = (1u << 1);
    run (d, a1, a2); CHECK (rmsOf (a1, 600, 2000) > 0.19f);
    d.from |= 1u; run (d, a1, a2); CHECK (rmsOf (a1, 600, 2000) < 0.1f);
    MixerSettings m; CHECK (m.isFlat()); m.duck = d; CHECK (! m.isFlat());
}

static void testPhatCrusher()
{
    std::printf ("\n== PHAT CRUSHER\n");
    CHECK (fxName (FxType::PhatCrusher) == "PHAT CRUSHER" && fxShortName (FxType::PhatCrusher) == "PHAT");
    CHECK (fxParams (FxType::PhatCrusher).size() == 8 && fxCategory (FxType::PhatCrusher) == FxCategory::DriveCrush);
    CHECK (fxParamText (FxType::PhatCrusher, 2, std::vector<float> (12, 1.0f).data()) == "OPEN");
    {
        float p[12] {}; p[6] = 0.75f;
        CHECK (fxParamText (FxType::PhatCrusher, 6, p) == "+0.0 DB");
    }
    auto render = [] (const float* params, double hz, float amp, double& rms, double& hfRatio)
    {
        auto fx = makeEffect (FxType::PhatCrusher);
        fx->prepare (48000);
        const int n = 48000;
        std::vector<float> L (n), R (n);
        for (int i = 0; i < n; ++i) L[(size_t) i] = R[(size_t) i] = amp * (float) std::sin (6.283185307 * hz * i / 48000.0);
        for (int at = 0; at < n; at += 256) fx->process (L.data() + at, R.data() + at, std::min (256, n - at), params, 120);
        double e = 0, d = 0;
        for (int i = 24000; i < n; ++i) { e += L[(size_t) i] * L[(size_t) i]; const float df = L[(size_t) i] - L[(size_t) i - 1]; d += df * df; }
        rms = std::sqrt (e / 24000); hfRatio = std::sqrt (d / std::max (1e-12, e));
        bool fin = true; for (float v : L) fin = fin && std::isfinite (v) && std::abs (v) < 8.0f;
        return fin;
    };
    float clean[12] {}, tube[12] {}, mech[12] {}, dark[12] {}, squash[12] {};
    auto def = [] (float* p) { const auto& ps = fxParams (FxType::PhatCrusher); for (size_t i = 0; i < ps.size(); ++i) p[i] = ps[i].def; };
    def (clean); clean[0] = 0; clean[3] = 0; clean[4] = 0;
    def (tube); tube[0] = 0.8f; tube[3] = 0; tube[4] = 0;
    def (mech); mech[0] = 0; mech[1] = 0.8f; mech[3] = 0; mech[4] = 0;
    def (dark); dark[0] = 0; dark[2] = 0.2f; dark[3] = 0; dark[4] = 0;
    def (squash); squash[0] = 0; squash[3] = 0; squash[4] = 1.0f; squash[5] = 1;
    double r0, h0, r1, h1, r2, h2, r3, h3, r4, h4;
    CHECK (render (clean, 220, 0.3f, r0, h0));
    CHECK (render (tube, 220, 0.3f, r1, h1));
    CHECK (render (mech, 220, 0.3f, r2, h2));
    CHECK (render (dark, 3000, 0.3f, r3, h3));
    double rq, hq, rl, hl;
    CHECK (render (squash, 220, 0.5f, rq, hq));
    CHECK (render (squash, 220, 0.05f, rl, hl));
    std::printf ("clean %.3f (hf %.3f), tube %.3f (hf %.3f), mech %.3f (hf %.3f), dark 3k %.4f; squash loud %.3f quiet %.3f\n",
                 r0, h0, r1, h1, r2, h2, r3, rq, rl);
    CHECK (std::abs (r0 - 0.3 / std::sqrt (2.0)) < 0.02);      // (nothing on: it passes clean)
    CHECK (h1 > h0 * 1.3 && h2 > h0 * 2.0 && h2 > h1);           // (both add harmonics; MECH more)
    CHECK (r3 < 0.05);                                           // (CUTOFF down: 3 kHz is gone)
    CHECK (rq / rl < 6.0);                                       // (COMPRESS: 20 dB in is far less out)
    (void) r4; (void) h4; (void) h3;
    // presets exist and all play safely
    CHECK (fxFactoryPresets (FxType::PhatCrusher).size() >= 5);
    for (const auto& pr : fxFactoryPresets (FxType::PhatCrusher))
    {
        float pp[12] {}; for (size_t i = 0; i < pr.p.size() && i < 12; ++i) pp[i] = pr.p[i];
        double a, b; CHECK (render (pp, 110, 0.7f, a, b) && a > 0.02);
    }
}

static void testMegaFilters()
{
    std::printf ("\n== MEGA SYNTH FILTERS\n");
    int bad = 0, lpOk = 0, lpN = 0;
    const FilterType types[] = { FilterType::LowPass, FilterType::HighPass, FilterType::BandPass, FilterType::Notch, FilterType::Peak, FilterType::AllPass };
    uint32_t rng = 1;
    for (int m = 0; m < kFilterModels; ++m)
        for (auto ty : types)
        {
            if (m == 0 && ty <= FilterType::BandPass) continue;   // (Paula's own: the player's code, as before)
            Instrument in; in.filter = ty; in.filterModel = m; in.cutoff = 800; in.resonance = 0.9f; in.filterDrive = 12; in.filterSlope = 3;
            MegaFilter f; f.setup (in, ty, 48000); f.setCutoff (800, 0.9f);
            float pk = 0; bool finite = true;
            for (int i = 0; i < 48000; ++i)
            {
                if ((i & 15) == 0) f.setCutoff (200.0f + 6000.0f * (float) ((i / 4800) % 2), 0.9f);   // (jumping about)
                rng = rng * 1664525u + 1013904223u;
                float l = ((float) (rng >> 9) / 8388608.0f - 1.0f) * 0.8f, r = l;
                f.process (l, r);
                finite = finite && std::isfinite (l) && std::isfinite (r);
                pk = std::max (pk, std::abs (l));
            }
            if (! finite || pk > 8.0f) { ++bad; std::printf ("  %s / %d: peak %.2f finite %d\n", filterModelName (m), (int) ty, pk, (int) finite); }
        }
    for (int m = 1; m <= kFilterClassicModels; ++m)
    {
        Instrument in; in.filter = FilterType::LowPass; in.filterModel = m; in.filterSlope = filterNativeSlope (m); in.cutoff = 500; in.resonance = 0.2f;
        const auto g = megaFilterResponse (in, 48000, { 100.0, 8000.0 });
        ++lpN; if (g[0] > g[1] * 8.0f) ++lpOk; else std::printf ("  %s LP: 100 Hz %.3f, 8 kHz %.3f\n", filterModelName (m), g[0], g[1]);
    }
    std::printf ("%d models x 6 types: %d unbounded; classic low passes cutting the top: %d of %d\n", kFilterModels, bad, lpOk, lpN);
    CHECK (bad == 0 && lpOk == lpN && std::string (filterModelName (13)) == "TB-303" && std::string (filterModelName (18)) == "FORMANT");
    int listed = 0; for (const auto& gr : filterGroups()) listed += (int) gr.models.size();
    CHECK (listed == kFilterModels);
}

static void testSkipOnce()
{
    auto sHeap = std::make_unique<Song> (makeSong()); Song& s = *sHeap;
    s.blocks[0].clear();
    s.blocks[0].lines = 8;
    s.blocks[0].at (4, 0) = Cell { 37, 1, 0, 0 };
    s.sequence = { 0 };
    auto pHeap = std::make_unique<Player>(); Player& p = *pHeap; p.setSampleRate (48000); p.setSong (&s);
    p.options.model = PaulaOptions::Model::Clean;
    p.playBlock (0);
    p.skipOnce (0, 0, 4);
    const int lineLen = (int) (48000 * 2.5 / 125 * 6);   // samples a line at 125 BPM, speed 6
    std::vector<float> L ((size_t) lineLen), R ((size_t) lineLen);
    auto lineEnergy = [&] { p.render (L.data(), R.data(), lineLen); double e = 0; for (float x : L) e += x * x; return e; };
    double first = 0, second = 0;
    for (int l = 0; l < 8; ++l) { const double e = lineEnergy(); if (l >= 4) first += e; }
    for (int l = 0; l < 8; ++l) { const double e = lineEnergy(); if (l >= 4) second += e; }
    std::printf ("skip once: lines 4-7 energy %.3f the first time round, %.3f the second\n", first, second);
    CHECK (first < 1e-6 && second > 0.01);
}

static void testPitch()
{
    // A looped 32-sample square at C-3 (period ~214) should be ~16574/32 = 518 Hz
    auto sHeap = std::make_unique<Song> (makeSong()); Song& s = *sHeap;
    s.blocks[0].clear();
    s.blocks[0].at (0, 0) = Cell { 37, 1, 0, 0 };
    s.sequence = { 0 };
    auto pHeap = std::make_unique<Player>(); Player& p = *pHeap; p.setSampleRate (48000); p.setSong (&s);
    p.options.model = PaulaOptions::Model::Clean; p.options.zeroOrderHold = false;
    p.playBlock (0);
    std::vector<float> L (48000), R (48000);
    p.render (L.data(), R.data(), 48000);
    int crossings = 0;
    for (size_t i = 1; i < L.size(); ++i) if ((L[i - 1] < 0) != (L[i] < 0)) ++crossings;
    const double hz = crossings / 2.0;
    std::printf ("pitch: %.1f Hz (expect ~%.1f)\n", hz, kPaulaClock / periodFor (37, 0) / 32.0);
    CHECK (std::abs (hz - kPaulaClock / periodFor (37, 0) / 32.0) < 3.0);
}

// (v0.94) a song using tracks 9-16 saves as a 16-channel module and loads back with 16 tracks
static void testMod16()
{
    auto sHeap = std::make_unique<Song> (makeSong()); Song& s = *sHeap;
    s.numTracks = 16;
    s.blocks[0].at (5, 13) = Cell { 37, 1, 0, 0 };
    std::vector<uint8_t> bytes;
    auto w = saveMOD (s, bytes);
    CHECK (w.ok && bytes.size() > 1084 && bytes[1080] == '1' && bytes[1081] == '6' && bytes[1082] == 'C' && bytes[1083] == 'H');
    auto tHeap = std::make_unique<Song>(); Song& t = *tHeap;
    auto r = loadModule (bytes, t);
    std::printf ("16-track MOD: saved %d bytes, loaded %d tracks, track 14 line 5 note %d\n", (int) bytes.size(), t.numTracks, (int) t.blocks[0].at (5, 13).note);
    CHECK (r.ok && t.numTracks == 16 && t.blocks[0].at (5, 13).note == 37);
}

static void testModRoundTrip()
{
    auto sHeap = std::make_unique<Song> (makeSong()); Song& s = *sHeap;
    std::vector<uint8_t> bytes;
    auto w = saveMOD (s, bytes);
    CHECK (w.ok);
    for (auto& m : w.warnings) std::printf ("  save warning: %s\n", m.c_str());
    auto tHeap = std::make_unique<Song>(); Song& t = *tHeap;
    auto r = loadModule (bytes, t);
    CHECK (r.ok);
    CHECK (t.numTracks == 8);
    CHECK (t.sequence == s.sequence);
    CHECK (t.name == s.name);
    CHECK (t.instruments[0].name == "SQUARE");
    CHECK (t.instruments[0].isLooped());
    CHECK (t.instruments[0].data.size() == 32);
    CHECK (t.instruments[1].data[5] == (int16_t) ((s.instruments[1].data[5] >> 8) * 256));
    bool same = true;
    for (int l = 0; l < 64; ++l)
        for (int tr = 0; tr < 8; ++tr)
        {
            const Cell a = s.blocks[0].at (l, tr), b = t.blocks[0].at (l, tr);
            Cell expect = a;
            if (a.note == kNoteOff) { expect.note = 0; expect.cmd = 0xC; expect.param = 0; }
            // loading bakes the square's volume (48) into C commands in column 2
            if (a.instr == 1 && expect.cmd != 0xC) { expect.cmd2 = 0xC; expect.param2 = 48; }
            if (! (expect == b)) { same = false; std::printf ("  diff line %d track %d\n", l, tr); }
        }
    CHECK (same);
    CHECK (t.instruments[0].volume == 64);
    CHECK (t.blocks[1].at (31, 0).cmd == 0xD || t.blocks[1].at (31, 2).cmd == 0xD);
}

static void testFuzz()
{
    std::mt19937 rng (42);
    auto sHeap = std::make_unique<Song> (makeSong()); Song& s = *sHeap;
    std::vector<uint8_t> mod;
    saveMOD (s, mod);
    int loaded = 0;
    for (int iter = 0; iter < 3000; ++iter)
    {
        std::vector<uint8_t> d = mod;
        if (iter % 3 == 0) d.resize (rng() % (d.size() + 1));
        const int flips = 1 + (int) (rng() % 50);
        for (int k = 0; k < flips && ! d.empty(); ++k) d[rng() % d.size()] = (uint8_t) rng();
        if (iter % 5 == 0 && d.size() >= 4) { d[0] = 'M'; d[1] = 'M'; d[2] = 'D'; d[3] = (iter % 10 == 0) ? '0' : '1'; }
        auto tHeap = std::make_unique<Song>(); Song& t = *tHeap;
        auto r = loadModule (d, t);
        if (r.ok)
        {
            ++loaded;
            auto pHeap = std::make_unique<Player>(); Player& p = *pHeap; p.setSampleRate (44100); p.setSong (&t);
            p.playSong();
            std::vector<float> L (4410), R (4410);
            p.render (L.data(), R.data(), 4410);
        }
    }
    std::printf ("fuzz: %d/3000 loaded without crashing\n", loaded);
}

static void test8SVX()
{
    std::vector<uint8_t> d = { 'F','O','R','M', 0,0,0,0, '8','S','V','X',
                               'V','H','D','R', 0,0,0,20,  0,0,0,4, 0,0,0,8, 0,0,0,0, 0x20,0xAB, 1, 0, 0,1,0,0,
                               'B','O','D','Y', 0,0,0,12, 1,2,3,4,5,6,7,8,9,10,11,12 };
    Instrument in; double sr = 0;
    CHECK (load8SVX (d, in, sr));
    CHECK (in.data.size() == 12);
    CHECK ((int) sr == 0x20AB);
    CHECK (in.loopStart == 4 && in.loopLength == 8);
}


static void testMED()
{
    // Hand-built MMD0: 1 block (4 tracks, 4 lines), 1 sample
    std::vector<uint8_t> d (2000, 0);
    auto w32 = [&] (size_t o, uint32_t v) { d[o] = (uint8_t) (v >> 24); d[o+1] = (uint8_t) (v >> 16); d[o+2] = (uint8_t) (v >> 8); d[o+3] = (uint8_t) v; };
    auto w16 = [&] (size_t o, uint16_t v) { d[o] = (uint8_t) (v >> 8); d[o+1] = (uint8_t) v; };
    d[0]='M'; d[1]='M'; d[2]='D'; d[3]='0';
    const size_t song = 52, blockArr = 900, blk = 910, smplArr = 1000, smp = 1010;
    w32 (8, song); w32 (16, blockArr); w32 (24, smplArr);
    // sample 0: rep 2 words, replen 4 words, vol 40, transpose 0
    w16 (song + 0, 2); w16 (song + 2, 4); d[song + 6] = 40;
    w16 (song + 504, 1);    // numblocks
    w16 (song + 506, 2);    // songlen
    d[song + 508] = 0; d[song + 509] = 0;
    w16 (song + 764, 33);   // deftempo -> ~125 bpm
    d[song + 767] = 0x10;   // volhex
    d[song + 769] = 3;      // secondary tempo = speed 3
    d[song + 787] = 1;      // numsamples
    w32 (blockArr, blk);
    d[blk] = 4; d[blk + 1] = 3;   // 4 tracks, 4 lines
    // line 0 track 0: note 13 (C-2 in MED), instr 1, cmd C data 0x20
    d[blk + 2] = 13; d[blk + 3] = 0x1C; d[blk + 4] = 0x20;
    // line 1 track 1: instr 33 (bit5 set via b0 bit6), note 1, cmd 0xF data 0xFF (note off)
    d[blk + 2 + (1*4 + 1) * 3] = 0x40 | 1; d[blk + 3 + (1*4 + 1) * 3] = 0x1F; d[blk + 4 + (1*4 + 1) * 3] = 0xFF;
    w32 (smplArr, smp);
    w32 (smp, 16); w16 (smp + 4, 0);
    for (int i = 0; i < 16; ++i) d[smp + 6 + (size_t) i] = (uint8_t) (i * 8);
    auto tHeap = std::make_unique<Song>(); Song& t = *tHeap;
    auto r = loadModule (d, t);
    for (auto& m : r.warnings) std::printf ("  med warning: %s\n", m.c_str());
    if (! r.ok) std::printf ("  med error: %s\n", r.error.c_str());
    CHECK (r.ok);
    CHECK (t.blocks.size() == 1 && t.blocks[0].lines == 4);
    CHECK (t.numTracks == 8);   // (every song has 8 tracks)
    CHECK (t.speed == 3 && t.tempo == 125);
    CHECK (t.sequence.size() == 2);
    const Cell c = t.blocks[0].at (0, 0);
    CHECK (c.note == 25 && c.instr == 1 && c.cmd == 0xC && c.param == 0x20);
    const Cell c2 = t.blocks[0].at (1, 1);
    CHECK (c2.instr == 33 && c2.note == kNoteOff);
    CHECK (t.instruments[0].data.size() == 16 && t.instruments[0].volume == 64);   // its 40 went onto the notes (that one has C20 already)
    CHECK (t.instruments[0].loopStart == 4 && t.instruments[0].loopLength == 8);
}

static void testStereo()
{
    // left = square, right = silence: a stereo sample must stay stereo,
    // even on track 1 (which the Amiga panning would send hard left)
    auto sHeap = std::make_unique<Song>(); Song& s = *sHeap;
    auto& in = s.instruments[0];
    in.data.resize (64); in.dataR.assign (64, 0);
    for (int i = 0; i < 64; ++i) in.data[(size_t) i] = (int16_t) (i < 32 ? 20000 : -20000);
    in.loopStart = 0; in.loopLength = 64; in.volume = 64;
    CHECK (in.isStereo());
    s.numTracks = 4;
    s.blocks[0].at (0, 1) = Cell { 37, 1, 0, 0 };   // track 2 = Amiga right side
    s.sequence = { 0 };
    auto pHeap = std::make_unique<Player>(); Player& p = *pHeap; p.setSampleRate (48000); p.setSong (&s);
    p.options.model = PaulaOptions::Model::Clean;
    p.playBlock (0);
    std::vector<float> L (9600), R (9600);
    p.render (L.data(), R.data(), 9600);
    double eL = 0, eR = 0;
    for (size_t i = 0; i < L.size(); ++i) { eL += L[i] * L[i]; eR += R[i] * R[i]; }
    std::printf ("stereo: left energy %.2f right energy %.4f\n", eL, eR);
    CHECK (eL > 10.0);
    CHECK (eR < eL * 0.001);

    // MOD export mixes stereo down and says so
    std::vector<uint8_t> bytes;
    auto w = saveMOD (s, bytes);
    CHECK (w.ok);
    bool warned = false;
    for (auto& m : w.warnings) warned |= m.find ("Stereo") != std::string::npos;
    CHECK (warned);
}

// mono drum-like sample, looped noise
static Instrument drum()
{
    Instrument in;
    std::mt19937 rng (3);
    in.data.resize (4000);
    for (auto& v : in.data) v = (int16_t) ((int) (rng() % 40000) - 20000);
    in.loopStart = 0; in.loopLength = 4000; in.volume = 64;
    return in;
}

static void energies (Player& p, int n, double& eL, double& eR)
{
    std::vector<float> L ((size_t) n), R ((size_t) n);
    p.render (L.data(), R.data(), n);
    eL = eR = 0;
    for (int i = 0; i < n; ++i) { eL += L[(size_t) i] * L[(size_t) i]; eR += R[(size_t) i] * R[(size_t) i]; }
}

static void testBalance()
{
    // a mono drum on every track at default settings: left and right close in level
    for (int tracks : { 4, 8 })
        for (int crunch = 0; crunch < 2; ++crunch)
        {
            auto sHeap = std::make_unique<Song>(); Song& s = *sHeap; s.numTracks = tracks;
            s.instruments[0] = drum();
            for (int t = 0; t < tracks; ++t) s.blocks[0].at (0, t) = Cell { 37, 1, 0, 0 };
            s.sequence = { 0 };
            auto pHeap = std::make_unique<Player>(); Player& p = *pHeap; p.setSampleRate (48000); p.setSong (&s);
            p.options.crunch8ch = crunch;
            p.playBlock (0);
            double eL, eR; energies (p, 24000, eL, eR);
            const double db = 10.0 * std::log10 (eL / eR);
            std::printf ("balance %d tracks crunch %d: L/R %.2f dB\n", tracks, crunch, db);
            CHECK (std::abs (db) < 1.0);
        }
    // a single drum on track 1: default SEP (20%) must stay in both ears
    {
        auto sHeap = std::make_unique<Song>(); Song& s = *sHeap; s.numTracks = 4; s.instruments[0] = drum();
        s.blocks[0].at (0, 0) = Cell { 37, 1, 0, 0 }; s.sequence = { 0 };
        auto pHeap = std::make_unique<Player>(); Player& p = *pHeap; p.setSampleRate (48000); p.setSong (&s); p.playBlock (0);
        double eL, eR; energies (p, 24000, eL, eR);
        const double db = 10.0 * std::log10 (eL / eR);
        std::printf ("track 1 alone at default SEP: L/R %.2f dB\n", db);
        CHECK (db > 1.0 && db < 6.0);
        // track pan centre overrides the Amiga side
        s.trackPan[0] = 128;
        p.playBlock (0); energies (p, 24000, eL, eR);
        std::printf ("track 1 with track pan centre: L/R %.2f dB\n", 10.0 * std::log10 (eL / eR));
        CHECK (std::abs (10.0 * std::log10 (eL / eR)) < 0.2);
        // instrument pan hard right
        s.trackPan[0] = -1; s.instruments[0].amigaPan = false; s.instruments[0].pan = 255;
        p.playBlock (0); energies (p, 24000, eL, eR);
        CHECK (eL < eR * 0.01);
        // 8xx beats both
        s.trackPan[0] = 0; s.blocks[0].at (0, 0).cmd = 8; s.blocks[0].at (0, 0).param = 128;
        p.playBlock (0); energies (p, 24000, eL, eR);
        CHECK (std::abs (10.0 * std::log10 (eL / eR)) < 0.2);
    }
}

static void testEightTracks()
{
    // a track sounds as loud in an 8-track song as in a 4-track one (no OctaMED halving)
    auto render = [] (int tracks, bool grit, int track, bool mixPath, std::vector<float>& L, std::vector<float>& R, int n = 24000)
    {
        auto sHeap = std::make_unique<Song>(); Song& s = *sHeap; s.numTracks = tracks; s.instruments[0] = drum(); s.instruments[0].volume = 40;
        s.blocks[0].at (0, track) = Cell { 37, 1, 0, 0 }; s.sequence = { 0 };
        auto pHeap = std::make_unique<Player>(); Player& p = *pHeap; p.setSampleRate (48000); p.setSong (&s);
        p.options.crunch8ch = grit; p.forceMixPath = mixPath;
        p.playBlock (0);
        L.assign ((size_t) n, 0); R.assign ((size_t) n, 0);
        p.render (L.data(), R.data(), n);
    };
    auto rms = [] (const std::vector<float>& v) { double e = 0; for (float x : v) e += x * x; return std::sqrt (e / (double) v.size()); };
    std::vector<float> l4, r4, l8, r8, lg, rg, lm, rm, l5, r5;
    render (4, false, 0, false, l4, r4);
    render (8, false, 0, false, l8, r8);
    std::printf ("track 1: 4-track rms %.4f, 8-track rms %.4f\n", rms (l4), rms (l8));
    CHECK (std::abs (rms (l8) / rms (l4) - 1.0) < 0.01);
    // 8CH GRIT: the same level, a little rougher
    render (8, true, 0, false, lg, rg);
    double diff = 0; for (size_t i = 0; i < lg.size(); ++i) diff = std::max (diff, (double) std::abs (lg[i] - l8[i]));
    std::printf ("8CH GRIT: rms %.4f (clean %.4f), biggest change %.4f\n", rms (lg), rms (l8), diff);
    CHECK (std::abs (rms (lg) / rms (l8) - 1.0) < 0.05 && diff > 0.001 && diff < 0.05);
    // the mixer path does the same as the plain one
    render (8, true, 0, true, lm, rm);
    double md = 0; for (size_t i = 0; i < lm.size(); ++i) md = std::max (md, (double) std::abs (lm[i] - lg[i]));
    std::printf ("8CH GRIT mixer path vs plain: biggest difference %.6f\n", md);
    CHECK (md < 0.002);
    // track 5 sits on track 1's side (L-R-R-L, then again)
    render (8, false, 4, false, l5, r5);
    double eL = 0, eR = 0; for (size_t i = 0; i < l5.size(); ++i) { eL += l5[i] * l5[i]; eR += r5[i] * r5[i]; }
    CHECK (eL > eR * 1.2);
    // eight loud tracks: the limiter keeps it from clipping
    {
        auto sHeap = std::make_unique<Song>(); Song& s = *sHeap; s.numTracks = 8; s.instruments[0] = drum();
        for (int t = 0; t < 8; ++t) s.blocks[0].at (0, t) = Cell { 37, 1, 0, 0 };
        s.sequence = { 0 };
        auto pHeap = std::make_unique<Player>(); Player& p = *pHeap; p.setSampleRate (48000); p.setSong (&s); p.options.master = 2.0f;
        p.playBlock (0);
        std::vector<float> L (24000), R (24000);
        p.render (L.data(), R.data(), 24000);
        float pk = 0; for (size_t i = 0; i < L.size(); ++i) pk = std::max ({ pk, std::abs (L[i]), std::abs (R[i]) });
        std::printf ("eight loud tracks at VOL 200%%: peak %.3f\n", pk);
        CHECK (pk <= 1.0f && pk > 0.5f);
    }
}

static void testEnvelopeAndFilter()
{
    auto sHeap = std::make_unique<Song>(); Song& s = *sHeap; s.numTracks = 4; s.instruments[0] = drum();
    s.blocks[0].at (0, 1) = Cell { 37, 1, 0, 0 };
    s.blocks[0].at (4, 1) = Cell { kNoteOff, 0, 0, 0 };
    s.sequence = { 0 };
    auto pHeap = std::make_unique<Player>(); Player& p = *pHeap; p.setSampleRate (48000); p.setSong (&s); p.options.model = PaulaOptions::Model::Clean;
    // without an envelope, OFF cuts dead; at speed 6 / 125 bpm a line is 5760 samples
    const int off = 4 * 5760;
    std::vector<float> L (72000), R (72000);
    p.playBlock (0);
    p.render (L.data(), R.data(), 72000);
    auto rms = [&] (int a, int b) { double e = 0; for (int i = a; i < b; ++i) e += R[(size_t) i] * R[(size_t) i]; return std::sqrt (e / (b - a)); };
    const double cut = rms (off + 400, off + 2000);
    // with a 0.5 s release the note keeps sounding after OFF, then dies away
    s.instruments[0].volEnv = { true, 0.001f, 0.1f, 1.0f, 0.5f };
    p.playBlock (0);
    p.render (L.data(), R.data(), 72000);
    const double held = rms (off + 400, off + 2000);
    const double gone = rms (off + 25000, off + 27000);
    std::printf ("envelope: after OFF no-env %.4f, release %.4f, end of release %.4f\n", cut, held, gone);
    CHECK (cut < 1e-6 && held > 0.05 && gone < 1e-6);
    // attack: starts quiet
    s.instruments[0].volEnv = { true, 0.2f, 0.1f, 1.0f, 0.1f };
    p.playBlock (0);
    p.render (L.data(), R.data(), 48000);
    CHECK (rms (0, 400) < rms (2400, 2800) * 0.3);

    // low-pass at 300 Hz removes most of the noise's energy
    s.instruments[0].volEnv.on = false;
    s.blocks[0].at (4, 1) = Cell{};
    p.playBlock (0); p.render (L.data(), R.data(), 9600);
    const double open = rms (2000, 9600);
    s.instruments[0].filter = FilterType::LowPass; s.instruments[0].cutoff = 300.0f;
    p.playBlock (0); p.render (L.data(), R.data(), 9600);
    const double closed = rms (2000, 9600);
    // filter envelope opening it back up
    s.instruments[0].filterEnv = { true, 0.001f, 5.0f, 1.0f, 0.1f };
    s.instruments[0].filterEnvAmount = 6.0f;
    p.playBlock (0); p.render (L.data(), R.data(), 9600);
    const double envd = rms (2000, 9600);
    std::printf ("filter: open %.4f, LP 300 Hz %.4f, with +6 oct env %.4f\n", open, closed, envd);
    CHECK (closed < open * 0.4 && envd > closed * 1.5);
    bool finite = true; for (float v : R) finite &= std::isfinite (v);
    s.instruments[0].filter = FilterType::HighPass; s.instruments[0].resonance = 1.0f; s.instruments[0].cutoff = 19000.0f;
    p.playBlock (0); p.render (L.data(), R.data(), 48000);
    for (float v : R) finite &= std::isfinite (v) && std::abs (v) < 2.0f;
    s.instruments[0].filter = FilterType::BandPass;
    p.playBlock (0); p.render (L.data(), R.data(), 48000);
    for (float v : R) finite &= std::isfinite (v) && std::abs (v) < 2.0f;
    CHECK (finite);

    // shaping can't go in a MOD: warned
    std::vector<uint8_t> bytes;
    auto w = saveMOD (s, bytes);
    bool warned = false; for (auto& m : w.warnings) warned |= m.find ("Envelopes") != std::string::npos;
    CHECK (warned);
}

static void testSongOps()
{
    auto sHeap = std::make_unique<Song>(); Song& s = *sHeap;
    s.blocks.assign (4, Block{});
    for (int b = 0; b < 4; ++b) s.blocks[(size_t) b].at (0, 0).note = (uint8_t) (10 + b);   // mark each block
    s.sequence = { 0, 1, 2, 1, 3 };
    auto noteAt = [&] (int pos) { return (int) s.blocks[(size_t) s.sequence[(size_t) pos]].at (0, 0).note; };
    std::vector<int> before; for (int i = 0; i < 5; ++i) before.push_back (noteAt (i));

    // clone in place at position 1 (block 1): no free block, so new block 4; nothing renumbered
    CHECK (cloneInPlace (s, 1) == 4);
    CHECK (s.blocks.size() == 5);
    CHECK ((s.sequence == std::vector<int> { 0, 4, 2, 1, 3 }));
    for (int i = 0; i < 5; ++i) CHECK (noteAt (i) == before[(size_t) i]);   // sounds identical
    // an empty block not used in the song is the next free one
    {
        auto tHeap = std::make_unique<Song>(); Song& t = *tHeap;
        t.blocks.assign (4, Block{});
        t.blocks[0].at (0, 0).note = 10; t.blocks[2].at (5, 3).cmd = 0xC;   // block 1 and 3 empty
        t.sequence = { 0, 2, 3 };                                            // 3 is used, 1 is free
        CHECK (nextFreeBlock (t) == 1);
        CHECK (cloneInPlace (t, 1) == 1 && t.blocks.size() == 4 && (t.sequence == std::vector<int> { 0, 1, 3 }));
        CHECK (t.blocks[1].at (5, 3).cmd == 0xC);
    }

    // swap block numbers 0 and 1: music unchanged
    CHECK (swapBlockNumbers (s, 0, 1));
    for (int i = 0; i < 5; ++i) CHECK (noteAt (i) == before[(size_t) i]);
    CHECK (s.sequence[0] == 1);

    // move position 4 to the front
    CHECK (moveSequenceEntry (s, 4, 0));
    CHECK (noteAt (0) == before[4] && noteAt (1) == before[0]);

    // block limit
    auto fullHeap = std::make_unique<Song>(); Song& full = *fullHeap; full.blocks.assign (kMaxBlocks, Block{}); full.sequence = { 0 };
    for (auto& b : full.blocks) b.at (0, 0).note = 1;   // nothing free
    CHECK (cloneInPlace (full, 0) == -1);
}

// ---------------------------------------------------------------- v0.4 tests
static Song oneShot (std::vector<int16_t> data, bool loop = true)
{
    auto sHeap = std::make_unique<Song>(); Song& s = *sHeap; s.numTracks = 4;
    auto& in = s.instruments[0];
    in.data = std::move (data); in.volume = 64;
    if (loop) { in.loopStart = 0; in.loopLength = (int) in.data.size(); }
    s.sequence = { 0 };
    return s;
}

static std::vector<float> renderTrack (Song& s, int n, int sr = 48000)
{
    auto pHeap = std::make_unique<Player>(); Player& p = *pHeap; p.setSampleRate (sr); p.setSong (&s);
    p.options.model = PaulaOptions::Model::Clean; p.options.zeroOrderHold = false; p.options.eightBit = false;
    p.options.stereoSep = 0.0f;
    p.playBlock (0);
    std::vector<float> L ((size_t) n), R ((size_t) n);
    p.render (L.data(), R.data(), n);
    for (int i = 0; i < n; ++i) L[(size_t) i] += R[(size_t) i];
    return L;
}

static int firstSound (const std::vector<float>& v, float thr = 1e-4f)
{
    for (size_t i = 0; i < v.size(); ++i) if (std::abs (v[i]) > thr) return (int) i;
    return -1;
}

static double crossingsHz (const std::vector<float>& v, int a, int b, int sr)
{
    int c = 0;
    for (int i = a + 1; i < b; ++i) if ((v[(size_t) i - 1] < 0) != (v[(size_t) i] < 0)) ++c;
    return c / 2.0 / ((b - a) / (double) sr);
}

static std::vector<int16_t> square (int period, int len)
{
    std::vector<int16_t> d ((size_t) len);
    for (int i = 0; i < len; ++i) d[(size_t) i] = (int16_t) ((i % period) < period / 2 ? 16000 : -16000);
    return d;
}

static void testExtendedCommands()
{
    const int line = 5760;   // speed 6, 125 bpm, 48 kHz
    // describe every command
    for (int c = 0; c < kNumCommands; ++c) CHECK (! describeCommand (c, 0x40).empty());
    CHECK (commandChar (cmdLetter ('L')) == 'L' && commandFromChar ('l') == cmdLetter ('L'));

    // second column: volume in column 1, low-pass in column 2
    {
        auto sHeap = std::make_unique<Song> (oneShot (square (8, 64))); Song& s = *sHeap;
        s.blocks[0].at (0, 0) = { 37, 1, 0xC, 0x40 };
        const auto open = renderTrack (s, 9600);
        s.blocks[0].at (0, 0).cmd2 = cmdLetter ('L'); s.blocks[0].at (0, 0).param2 = 0x30;
        const auto shut = renderTrack (s, 9600);
        double eo = 0, es = 0; for (int i = 2000; i < 9600; ++i) { eo += open[(size_t) i] * open[(size_t) i]; es += shut[(size_t) i] * shut[(size_t) i]; }
        std::printf ("2nd column low-pass: energy %.1f -> %.1f\n", eo, es);
        CHECK (es < eo * 0.2);
    }
    // chance: K00 never, KFF always
    {
        auto sHeap = std::make_unique<Song> (oneShot (square (8, 64))); Song& s = *sHeap;
        s.blocks[0].at (0, 0) = { 37, 1, cmdLetter ('K'), 0x00 };
        CHECK (firstSound (renderTrack (s, 4000)) < 0);
        s.blocks[0].at (0, 0).param = 0xFF;
        CHECK (firstSound (renderTrack (s, 4000)) == 0 || firstSound (renderTrack (s, 4000)) < 5);
    }
    // micro-move: M40 = half a line late; MC0 on line 1 = half a line early
    {
        auto sHeap = std::make_unique<Song> (oneShot (square (8, 64))); Song& s = *sHeap;
        s.blocks[0].at (0, 0) = { 37, 1, cmdLetter ('M'), 0x40 };
        const int late = firstSound (renderTrack (s, 2 * line));
        s.blocks[0].at (0, 0) = Cell{};
        s.blocks[0].at (1, 0) = { 37, 1, cmdLetter ('M'), 0xC0 };
        const int early = firstSound (renderTrack (s, 2 * line));
        std::printf ("micro-move: late onset %d (expect ~%d), early onset %d (expect ~%d)\n", late, line / 2, early, line / 2);
        CHECK (std::abs (late - line / 2) < 50 && std::abs (early - line / 2) < 50);
    }
    // gate: N03 cuts after 3 ticks (no envelope)
    {
        auto sHeap = std::make_unique<Song> (oneShot (square (8, 64))); Song& s = *sHeap;
        s.blocks[0].at (0, 0) = { 37, 1, cmdLetter ('N'), 3 };
        const auto v = renderTrack (s, line);
        double after = 0; for (int i = 3 * 960 + 100; i < line; ++i) after += std::abs (v[(size_t) i]);
        CHECK (after < 1e-3);
    }
    // reverse: a rising ramp played backwards starts high
    {
        std::vector<int16_t> ramp (4000);
        for (int i = 0; i < 4000; ++i) ramp[(size_t) i] = (int16_t) (i * 8);
        auto sHeap = std::make_unique<Song> (oneShot (ramp, false)); Song& s = *sHeap;
        s.blocks[0].at (0, 0) = { 37, 1, cmdLetter ('U'), 1 };
        const auto v = renderTrack (s, 200);
        std::printf ("reverse: first sample %.3f\n", v[2]);
        CHECK (v[2] > 0.5f);
    }
    // slice: 16 flat slices with different levels, S05 plays the 6th
    {
        std::vector<int16_t> d (1600);
        for (int i = 0; i < 1600; ++i) d[(size_t) i] = (int16_t) ((i / 100) * 1000);
        auto sHeap = std::make_unique<Song> (oneShot (d, false)); Song& s = *sHeap;
        s.blocks[0].at (0, 0) = { 37, 1, cmdLetter ('S'), 5 };
        const auto v = renderTrack (s, 6000);
        const float expect = 5000.0f / 32768.0f;
        std::printf ("slice: level %.3f (expect %.3f)\n", v[10], expect);
        CHECK (std::abs (v[10] - expect) < 0.01f);
        // and stops at the end of the slice (100 samples at 16574 Hz ~ 290 output samples)
        CHECK (std::abs (v[1000]) < 1e-6f);
    }
    // micro-tune and per-instrument rate both change the pitch
    {
        auto sHeap = std::make_unique<Song> (oneShot (square (32, 64))); Song& s = *sHeap;
        s.blocks[0].at (0, 0) = { 37, 1, 0, 0 };
        const double base = crossingsHz (renderTrack (s, 48000), 1000, 48000, 48000);
        s.blocks[0].at (0, 0) = { 37, 1, cmdLetter ('T'), (uint8_t) (128 + 100) };   // +100 cents
        const double tuned = crossingsHz (renderTrack (s, 48000), 1000, 48000, 48000);
        s.blocks[0].at (0, 0) = { 37, 1, 0, 0 };
        s.instruments[0].rate = kAmigaC3Rate * 2.0;
        const double fast = crossingsHz (renderTrack (s, 48000), 1000, 48000, 48000);
        std::printf ("pitch: base %.1f, +100c %.1f (expect %.1f), rate x2 %.1f\n", base, tuned, base * std::pow (2.0, 1.0 / 12.0), fast);
        CHECK (std::abs (tuned - base * std::pow (2.0, 1.0 / 12.0)) < 3.0);
        CHECK (std::abs (fast - base * 2.0) < 3.0);
    }
    // roll, glide, overdrive, crush, random: run and stay finite
    {
        auto sHeap = std::make_unique<Song> (oneShot (square (8, 64))); Song& s = *sHeap;
        s.instruments[1] = s.instruments[0];
        s.blocks[0].at (0, 0) = { 37, 1, cmdLetter ('R'), 0x23, cmdLetter ('O'), 0xC0 };
        s.blocks[0].at (2, 0) = { 49, 1, cmdLetter ('G'), 0x06, cmdLetter ('Z'), 4 };
        s.blocks[0].at (4, 0) = { 37, 2, cmdLetter ('X'), 0x05, cmdLetter ('X'), 0x23 };
        s.blocks[0].at (6, 0) = { 37, 1, cmdLetter ('H'), 0x80, cmdLetter ('Q'), 0xF0 };
        s.blocks[0].at (8, 0) = { 37, 1, cmdLetter ('W'), 0x80, cmdLetter ('P'), 0x80 };
        const auto v = renderTrack (s, 12 * line);
        bool ok = true; for (float x : v) ok &= std::isfinite (x) && std::abs (x) < 4.0f;
        CHECK (ok);
    }
    // MOD export drops G-Z and the second column, converts rates, and says so
    {
        auto sHeap = std::make_unique<Song> (oneShot (square (8, 64))); Song& s = *sHeap;
        s.instruments[0].rate = 32000.0;
        s.blocks[0].at (0, 0) = { 37, 1, cmdLetter ('L'), 0x40, 0xC, 0x20 };
        std::vector<uint8_t> bytes;
        auto w = saveMOD (s, bytes);
        bool fx = false, rate = false;
        for (auto& m : w.warnings) { fx |= m.find ("G-Z") != std::string::npos; rate |= m.find ("rate") != std::string::npos; }
        CHECK (fx && rate);
        auto backHeap = std::make_unique<Song>(); Song& back = *backHeap; CHECK (loadModule (bytes, back).ok);
        CHECK (back.blocks[0].at (0, 0).cmd == 0xC && back.blocks[0].at (0, 0).param == 0x20);   // column 2 kept as the one PT command
        CHECK (std::abs ((int) back.instruments[0].data.size() - (int) std::lround (64 / (32000.0 / kAmigaC3Rate))) <= 2);
    }
}

static void testTimeStretch()
{
    const int sr = 44100;
    std::vector<float> sine ((size_t) sr);
    for (int i = 0; i < sr; ++i) sine[(size_t) i] = 0.5f * std::sin (2.0 * kPi * 441.0 * i / sr);
    for (auto mode : { StretchSettings::Mode::Classic, StretchSettings::Mode::Revised, StretchSettings::Mode::Hard })
    {
        StretchSettings st; st.mode = mode; st.cycleLength = 1000; st.sampleRate = sr;
        st.timeFactor = 2.0;
        auto out = cyclicStretch ({ sine }, st)[0];
        CHECK (std::abs ((int) out.size() - 2 * sr) <= 1);
        const double hz = crossingsHz (out, 1000, (int) out.size() - 1000, sr);
        st.timeFactor = 1.0; st.semitones = 12.0;
        auto up = cyclicStretch ({ sine }, st)[0];
        const double hzUp = crossingsHz (up, 1000, (int) up.size() - 2000, sr);
        std::printf ("stretch mode %d: x2 length keeps %.1f Hz (expect 441), +12 st gives %.1f Hz (expect 882)\n", (int) mode, hz, hzUp);
        CHECK (std::abs (hz - 441.0) < 441.0 * 0.05);
        CHECK (std::abs (hzUp - 882.0) < 882.0 * 0.08);
        CHECK (up.size() == sine.size());
    }
    // joins: CLASSIC/REVISED don't click (like the S3000XL recording), HARD does
    for (auto mode : { StretchSettings::Mode::Classic, StretchSettings::Mode::Revised, StretchSettings::Mode::Hard })
    {
        StretchSettings st; st.mode = mode; st.timeFactor = 1.37; st.cycleLength = 500; st.sampleRate = sr;
        auto out = cyclicStretch ({ sine }, st)[0];
        const int C = cycleSamples (st);
        double atJoin = 0, elsewhere = 0; int nj = 0, ne = 0;
        // compare the step across each join with the steps right next to it
        // (a 441 Hz sine and 500-sample cycles always join at the same phase)
        for (size_t i = (size_t) C; i + 2 < out.size(); i += (size_t) C)
        {
            atJoin += std::abs (out[i] - out[i - 1]); ++nj;
            elsewhere += 0.5 * (std::abs (out[i - 1] - out[i - 2]) + std::abs (out[i + 1] - out[i])); ++ne;
        }
        const double ratio = (atJoin / nj) / (elsewhere / ne);
        std::printf ("joins mode %d: step at joins %.2fx a normal step\n", (int) mode, ratio);
        if (mode == StretchSettings::Mode::Hard) CHECK (ratio > 3.0);
        else CHECK (ratio < 1.5);
    }
    // CLASSIC = the measured Akai model: fixed cycles, each starting at output/T,
    // linear crossfade over 2/3 of a cycle from the previous grain's continuation
    {
        std::vector<float> noise (20000); uint32_t r = 1;
        for (auto& v : noise) { r = r * 1664525u + 1013904223u; v = (float) ((r >> 9) & 0xffff) / 32768.0f - 1.0f; }
        StretchSettings st; st.timeFactor = 2.0; st.cycleLength = 300; st.sampleRate = 44100;
        auto out = cyclicStretch ({ noise }, st)[0];
        const int C = 300, X = 200;
        double err = 0;
        for (int j = 0; j < C; ++j)
        {
            const float w = j < X ? (float) (j + 1) / (float) (X + 1) : 1.0f;
            const float expect = noise[(size_t) (C / 2 + j)] * w + noise[(size_t) (C + j)] * (1.0f - w);
            err = std::max (err, (double) std::abs (out[(size_t) (C + j)] - expect));
        }
        CHECK (err < 1e-5);
    }
    // cycle length is in 44.1 kHz samples: 1000 at the Amiga rate is ~376 samples
    {
        StretchSettings st; st.cycleLength = 1000; st.sampleRate = kAmigaC3Rate;
        CHECK (std::abs (cycleSamples (st) - 376) <= 1);
    }
    // stereo channels stay the same length and aligned
    {
        StretchSettings st; st.timeFactor = 0.5; st.sampleRate = sr;
        auto out = cyclicStretch ({ sine, sine }, st);
        CHECK (out.size() == 2 && out[0] == out[1] && std::abs ((int) out[0].size() - sr / 2) <= 1);
    }
}

// ---------------------------------------------------------------- v0.9: plug-in slots
namespace
{
    struct GainFx : Effect
    {
        float g; int* alive;
        GainFx (float gain, int* a) : g (gain), alive (a) { ++*alive; }
        ~GainFx() override { --*alive; }
        void prepare (double) override {}
        void reset() override {}
        void process (float* l, float* r, int n, const float*, double) override { for (int i = 0; i < n; ++i) { l[i] *= g; r[i] *= g; } }
    };
}

static void testPluginSlots()
{
    MixerEngine mx;
    mx.prepare (48000);
    int alive = 0, made = 0;
    mx.pluginFactory = [&] (int, const FxSlot& s, double) -> std::unique_ptr<Effect>
    {
        if (s.pluginKey == "missing") return nullptr;
        ++made;
        return std::make_unique<GainFx> (s.pluginKey == "half" ? 0.5f : 2.0f, &alive);
    };
    MixerSettings m;
    auto& sl = m.ch[0].inserts[0];
    sl.type = FxType::Plugin; sl.pluginKey = "half"; sl.pluginName = "HALF";
    CHECK (! m.isFlat());
    mx.syncEffectsNow (m);
    CHECK (made == 1 && alive == 1);
    // one track, 0.25 in: the plug-in halves it
    std::vector<float> L (64, 0.25f), R (64, 0.25f), oL (64), oR (64);
    float* tl[1] = { L.data() }; float* tr[1] = { R.data() };
    mx.process (m, tl, tr, 1, nullptr, nullptr, oL.data(), oR.data(), 64, 120);
    CHECK (std::abs (oL[10] - 0.125f) < 1e-6f);
    // same plug-in again: not reloaded; a different one: replaced
    auto changes = mx.plan (m);
    CHECK (changes.empty());
    sl.pluginKey = "double";
    std::vector<std::unique_ptr<Effect>> old;
    changes = mx.plan (m);
    CHECK (changes.size() == 1);
    mx.apply (changes, old);
    // (CP11 review A) replaced while playing: the old one fades out as the new one fades in (kEdge samples), then it is handed back to be
    // freed off the audio thread
    CHECK (old.empty() && alive == 2 && ! mx.fadedToCollect());
    std::fill (L.begin(), L.end(), 0.25f); std::fill (R.begin(), R.end(), 0.25f);
    mx.process (m, tl, tr, 1, nullptr, nullptr, oL.data(), oR.data(), 64, 120);
    CHECK (oL[10] > 0.125f && oL[10] < 0.5f);   // (between the two, crossfading)
    for (int b = 0; b < 3; ++b) { std::fill (L.begin(), L.end(), 0.25f); std::fill (R.begin(), R.end(), 0.25f); mx.process (m, tl, tr, 1, nullptr, nullptr, oL.data(), oR.data(), 64, 120); }
    CHECK (mx.fadedToCollect());
    mx.collectFaded (old);
    CHECK (old.size() == 1);
    old.clear();
    CHECK (alive == 1 && ! mx.fadedToCollect());
    std::fill (L.begin(), L.end(), 0.25f); std::fill (R.begin(), R.end(), 0.25f);
    mx.process (m, tl, tr, 1, nullptr, nullptr, oL.data(), oR.data(), 64, 120);
    CHECK (std::abs (oL[10] - 0.5f) < 1e-6f);
    // reloadAll / invalidate make a fresh one (a song replaced: everything at once, no fades)
    mx.invalidate (0);
    changes = mx.plan (m); CHECK (changes.size() == 1); mx.apply (changes, old, false); old.clear();
    changes = mx.plan (m, true); CHECK (changes.size() == 3);   /* + the two returns' effects */ mx.apply (changes, old, false); old.clear();
    CHECK (alive == 1);
    // a missing plug-in: the slot passes audio through, and isn't retried every time
    sl.pluginKey = "missing";
    mx.syncEffectsNow (m);
    CHECK (alive == 1 && mx.effectAt (0) == nullptr);   // (CP11 review A: the one it had fades out first)
    CHECK (mx.plan (m).empty());
    for (int b = 0; b < 4; ++b) { std::fill (L.begin(), L.end(), 0.25f); std::fill (R.begin(), R.end(), 0.25f); mx.process (m, tl, tr, 1, nullptr, nullptr, oL.data(), oR.data(), 64, 120); }
    mx.syncEffectsNow (m);   // (nothing to change: the faded one is freed)
    CHECK (alive == 0 && mx.effectAt (0) == nullptr);
    std::fill (L.begin(), L.end(), 0.25f); std::fill (R.begin(), R.end(), 0.25f);
    mx.process (m, tl, tr, 1, nullptr, nullptr, oL.data(), oR.data(), 64, 120);
    CHECK (std::abs (oL[10] - 0.25f) < 1e-6f);
    // slots compare their plug-in and its state
    FxSlot a, b; a.type = b.type = FxType::Plugin; a.pluginKey = b.pluginKey = "x";
    CHECK (a == b);
    b.pluginState = { 1, 2, 3 };
    CHECK (! (a == b));
    CHECK (fxName (FxType::Plugin) == "PLUG-IN");
    std::printf ("plug-in slots: load, swap, reload, missing pass-through ok\n");
}

// ---------------------------------------------------------------- v0.10: automation + plug-in instruments
namespace
{
    struct Ev { char type; int a, b, offset; long long when; };   // n = note on, f = off, a = all off, b = bend, c = cc, p = param
    struct FakeSynth : PluginSynth
    {
        std::vector<Ev>* log; long long* clock; float level = 0.25f;
        FakeSynth (std::vector<Ev>* l, long long* c) : log (l), clock (c) {}
        void prepare (double, int) override {}
        void noteOn (int n, int v, int o) override { log->push_back ({ 'n', n, v, o, *clock + o }); }
        void noteOff (int n, int o) override { log->push_back ({ 'f', n, 0, o, *clock + o }); }
        void allNotesOff (int o) override { log->push_back ({ 'a', 0, 0, o, *clock + o }); }
        void pitchBend (int v, int o) override { log->push_back ({ 'b', v, 0, o, *clock + o }); }
        void controller (int c, int v, int o) override { log->push_back ({ 'c', c, v, o, *clock + o }); }
        void setParameter (int i, float v) override { log->push_back ({ 'p', i, (int) std::lround (v * 1000), 0, *clock }); }
        void render (float* l, float* r, int n) override { std::fill (l, l + n, level); std::fill (r, r + n, level); }
    };
    struct ParamFx : Effect
    {
        std::vector<std::pair<int, float>>* log;
        explicit ParamFx (std::vector<std::pair<int, float>>* l) : log (l) {}
        void prepare (double) override {}
        void reset() override {}
        void process (float*, float*, int, const float*, double) override {}
        void setParameter (int i, float v) override { log->push_back ({ i, v }); }
    };
}

static void testAutomation()
{
    // ---- V / J / Y on a plug-in effect in track 1's first insert
    {
        auto songHeap = std::make_unique<Song>(); Song& song = *songHeap;
        song.numTracks = 4;
        song.tempo = 125; song.speed = 6;
        auto& sl = song.mixer.ch[0].inserts[0];
        sl.type = FxType::Plugin; sl.pluginKey = "fx"; sl.pluginName = "FX";
        song.mixer.trackAuto[0][0] = { trackSlot (0, 0), 3, "FX: MIX" };
        song.mixer.trackAuto[0][1] = { trackSlot (0, 0), 7, "FX: SIZE" };
        auto& b = song.blocks[0];
        b.at (0, 0) = { 0, 0, cmdLetter ('V'), 0x80 };
        b.at (1, 0) = { 0, 0, cmdLetter ('Y'), 0x06, cmdLetter ('J'), 0xFF };   // glides over 6 ticks
        b.at (3, 0) = { 0, 0, cmdLetter ('V'), 0x00 };                          // jumps (the Y was used up)
        std::vector<std::pair<int, float>> log;
        auto pHeap = std::make_unique<Player>(); Player& p = *pHeap; p.setSampleRate (48000); p.setSong (&song);
        p.mixer().pluginFactory = [&log] (int, const FxSlot&, double) { return std::make_unique<ParamFx> (&log); };
        p.mixer().syncEffectsNow (song.mixer);
        p.playBlock (0);
        std::vector<float> L (48000), R (48000);
        p.render (L.data(), R.data(), (int) (48000 * 0.12 * 4));   // 4 lines
        std::vector<float> mix, size;
        for (auto& e : log) (e.first == 3 ? mix : size).push_back (e.second);
        std::printf ("automation: MIX values %zu (first %.3f, last %.3f), SIZE values %zu (first %.3f, last %.3f)\n",
                     mix.size(), mix.empty() ? -1.f : mix.front(), mix.empty() ? -1.f : mix.back(), size.size(), size.empty() ? -1.f : size.front(), size.empty() ? -1.f : size.back());
        CHECK (mix.size() == 2 && std::abs (mix[0] - 128 / 255.0f) < 1e-4f && mix[1] == 0.0f);
        // J without a value before it: no glide start point, so it jumps to FF
        CHECK (! size.empty() && size.back() == 1.0f);
        // a second J with a glide moves in steps
        song.blocks[0].at (5, 0) = { 0, 0, cmdLetter ('Y'), 0x06, cmdLetter ('J'), 0x00 };
        log.clear();
        p.playBlock (0);
        p.render (L.data(), R.data(), (int) (48000 * 0.12 * 7));
        size.clear();
        for (auto& e : log) if (e.first == 7) size.push_back (e.second);
        std::printf ("glide: %zu SIZE values:", size.size()); for (float v : size) std::printf (" %.2f", v); std::printf ("\n");
        CHECK (size.size() >= 7 && size.back() == 0.0f);
        bool down = true; for (size_t i = 2; i < size.size(); ++i) down = down && size[i] <= size[i - 1] + 1e-6f;
        CHECK (down);
    }
    // ---- a built-in effect is automated through its slot value
    {
        MixerEngine mx; mx.prepare (48000);
        MixerSettings m;
        initFxSlot (m.ch[0].inserts[0], FxType::Drive);
        m.ch[0].inserts[0].p[4] = 1.0f;   // mix
        m.ch[0].inserts[0].p[0] = 0.0f;   // no drive
        mx.syncEffectsNow (m);
        std::vector<float> a (256), b2 (256), o1 (256), o2 (256);
        for (int i = 0; i < 256; ++i) a[(size_t) i] = 0.3f * (float) std::sin (i * 0.1);
        auto run = [&] (std::vector<float>& out)
        {
            std::vector<float> l = a, r = a; float* tl[1] = { l.data() }; float* tr[1] = { r.data() };
            std::vector<float> outR (256);
            mx.process (m, tl, tr, 1, nullptr, nullptr, out.data(), outR.data(), 256, 120);
        };
        run (o1);
        mx.setAutomation (trackSlot (0, 0), 0, 1.0f);   // DRIVE all the way up
        run (o2);
        double d = 0; for (int i = 0; i < 256; ++i) d += std::abs (o1[(size_t) i] - o2[(size_t) i]);
        CHECK (d > 1.0);
        CHECK (m.ch[0].inserts[0].p[0] == 0.0f);   // the song's own value is untouched
    }
}

// (v1.01) CHOPPAGE's own commands on its track: Uxy holds FX pad x for y lines, 9xx that press's setting, Sxx a slice
static void testChoppageCommands()
{
    auto songHeap = std::make_unique<Song>(); Song& song = *songHeap;
    song.numTracks = 2;
    auto& in = song.instruments[0];
    in.plugin = true; in.pluginKey = "BUILTIN:CHOPPAGE"; in.pluginName = "CHOPPAGE";
    auto& b = song.blocks[0];
    b.at (0, 0) = { 37, 1, 0, 0 };                                           // the break
    b.at (1, 0) = { 0, 0, cmdLetter ('U'), 0x23, 0x9, 0x03 };               // ROLL for 3 lines, at 1/64
    b.at (6, 0) = { 0, 0, cmdLetter ('U'), 0x40 };                          // TAPE STOP until the next U
    b.at (9, 0) = { 0, 0, cmdLetter ('U'), 0x00, cmdLetter ('S'), 0x13 };   // let go; slice 20
    std::vector<Ev> log; long long clock = 0;
    auto pHeap = std::make_unique<Player>(); Player& p = *pHeap; p.setSampleRate (48000); p.setSong (&song);
    p.synths().factory = [&] (int, const Instrument&, double) { return std::make_unique<FakeSynth> (&log, &clock); };
    p.synths().syncNow (song, 48000);
    p.playBlock (0);
    const int lineLen = (int) std::lround (48000 * 2.5 / 125) * 6;
    std::vector<float> L (512), R (512);
    for (int done = 0; done < lineLen * 11; done += 512) { p.render (L.data(), R.data(), 512); clock += 512; }
    auto at = [&] (char t, int a, int b) -> const Ev* { for (auto& e : log) if (e.type == t && e.a == a && (b < 0 || e.b == b)) return &e; return nullptr; };
    const Ev* rollOn = at ('n', 45, -1), *rollOff = at ('f', 45, -1), *rate = at ('c', 104, 4);
    CHECK (rollOn && rate && rate->when <= rollOn->when && std::abs ((int) (rollOn->when - lineLen)) <= 2);   // U23 + 903: CC 104 = 4 first
    CHECK (rollOff && std::abs ((int) (rollOff->when - lineLen * 4)) <= 2);                                  // ... let go 3 lines on
    const Ev* tapeOn = at ('n', 47, -1), *tapeOff = at ('f', 47, -1);
    CHECK (tapeOn && tapeOff && std::abs ((int) (tapeOff->when - lineLen * 9)) <= 2);                         // U40: until U00
    CHECK (at ('c', 102, 0x13) != nullptr);                                                                    // S13: slice 20
    // the same commands on a plain plug-in mean nothing to it (no pad notes, no CCs)
    log.clear();
    in.pluginKey = "synth";
    p.synths().invalidate (0); p.synths().syncNow (song, 48000);
    p.playBlock (0);
    for (int done = 0; done < lineLen * 11; done += 512) { p.render (L.data(), R.data(), 512); clock += 512; }
    CHECK (at ('n', 45, -1) == nullptr && at ('c', 102, -1) == nullptr);
    std::printf ("CHOPPAGE commands: roll on %lld off %lld, tape off %lld (line %d)\n", rollOn ? rollOn->when : -1, rollOff ? rollOff->when : -1,
                 tapeOff ? tapeOff->when : -1, lineLen);
}

static void testPluginInstruments()
{
    auto songHeap = std::make_unique<Song>(); Song& song = *songHeap;
    song.numTracks = 4;
    auto& in = song.instruments[0];
    in.plugin = true; in.pluginKey = "synth"; in.pluginName = "SYNTH"; in.bendRange = 2;
    in.knobs[0] = { kAutoInstrumentBase, 11, "SYNTH: CUTOFF" };
    in.pluginOutput = 2;   // into track 3's strip
    auto& b = song.blocks[0];
    b.at (0, 1) = { 37, 1, 0xC, 0x20 };                      // C-3, velocity from C20
    b.at (2, 1) = { kNoteOff, 0, 0, 0 };
    b.at (4, 1) = { 39, 1, 0xE, 0xD2 };                      // delayed 2 ticks
    b.at (5, 1) = { 0, 0, 0x1, 0x01 };                       // slide up: pitch bend
    b.at (6, 1) = { 0, 0, cmdLetter ('L'), 0x80, cmdLetter ('O'), 0x40 };   // knob 1, mod wheel
    b.at (7, 1) = { 41, 1, 0xE, 0x92 };                      // retrigger every 2 ticks
    b.at (8, 1) = { 43, 1, cmdLetter ('S'), 0x03 };          // sample-only command: ignored
    std::vector<Ev> log; long long clock = 0;
    auto pHeap = std::make_unique<Player>(); Player& p = *pHeap; p.setSampleRate (48000); p.setSong (&song);
    p.synths().factory = [&] (int, const Instrument&, double) { return std::make_unique<FakeSynth> (&log, &clock); };
    p.synths().syncNow (song, 48000);
    CHECK (p.synths().any());
    p.playBlock (0);
    const int tickLen = (int) std::lround (48000 * 2.5 / 125);
    std::vector<float> L (512), R (512);
    float trackPeak3 = 0;
    for (int done = 0; done < tickLen * 6 * 10; done += 512)
    {
        p.render (L.data(), R.data(), 512);
        clock += 512;
        trackPeak3 = std::max (trackPeak3, p.uiLevel[2].load());
    }
    p.stop();
    auto first = [&] (char t, int a) { for (auto& e : log) if (e.type == t && (a < 0 || e.a == a)) return &e; return (Ev*) nullptr; };
    auto count = [&] (char t, int a) { int n = 0; for (auto& e : log) if (e.type == t && (a < 0 || e.a == a)) ++n; return n; };
    const Ev* on60 = first ('n', 60);
    std::printf ("synth: %zu events; C-3 on vel %d; off 60 at %lld (line 2 = %d); D-3 on at %lld (line 4 + 2 ticks = %d)\n",
                 log.size(), on60 ? on60->b : -1, first ('f', 60) ? first ('f', 60)->when : -1, tickLen * 12,
                 first ('n', 62) ? first ('n', 62)->when : -1, tickLen * 26);
    CHECK (on60 && on60->b == 64 && on60->when < 4);
    CHECK (first ('f', 60) && std::abs ((int) (first ('f', 60)->when - tickLen * 12)) <= 2);
    CHECK (first ('n', 62) && std::abs ((int) (first ('n', 62)->when - tickLen * 26)) <= 2);
    CHECK (count ('b', -1) >= 4);                                   // the slide bends
    bool up = false; for (auto& e : log) if (e.type == 'b' && e.a > 8192) up = true;
    CHECK (up);
    const Ev* knob = first ('p', 11);
    CHECK (knob && knob->b == 502);                                 // L80 = 128/255
    const Ev* cc = first ('c', 1);
    CHECK (cc && cc->b == 32);                                      // O40 -> mod wheel 32
    CHECK (count ('n', 64) >= 3);                                   // E92 retriggers E-3
    CHECK (count ('n', 66) == 1);                                   // the S03 note still plays
    CHECK (count ('a', -1) >= 1);                                   // stop: all notes off
    std::printf ("synth into track 3: level %.3f, track 2 %.3f\n", trackPeak3, p.uiLevel[1].load());
    CHECK (trackPeak3 > 0.2f);
    // AUTO output: the lowest track that played it
    song.instruments[0].pluginOutput = -1;
    CHECK (p.synthOutputTrack (0) == 1);
    // live notes
    log.clear();
    p.jamNoteOn (37, 0, 100);
    p.jamNoteOff (37);
    CHECK (log.size() == 2 && log[0].type == 'n' && log[0].a == 60 && log[0].b == 100 && log[1].type == 'f');
    // (v1.01) AUTO: a note played on the keys comes out of the track the cursor is on
    p.jamTrack.store (3);
    p.jamNoteOn (37, 0, 100);
    p.jamNoteOff (37);
    CHECK (p.synthOutputTrack (0) == 3);
    p.jamTrack.store (-1);
    // a missing synth: notes are silent, nothing breaks
    p.synths().factory = nullptr;
    p.synths().invalidate (0);
    p.synths().syncNow (song, 48000);
    CHECK (! p.synths().any());
    p.playBlock (0);
    p.render (L.data(), R.data(), 512);
    // command list knows V, J, Y
    int found = 0;
    for (auto& c : commandList()) if (c.cmd == cmdLetter ('V') || c.cmd == cmdLetter ('J') || c.cmd == cmdLetter ('Y')) ++found;
    CHECK (found == 3);
    CHECK (commandName (cmdLetter ('V')) == "AUTO A");
}

// ---------------------------------------------------------------- v0.10.3: switching effects and instruments on / off
static void testOnOff()
{
    // ---- an effect: V00 switches it off, V01-FF on (even when its BYPASS is pressed)
    {
        MixerEngine mx; mx.prepare (48000);
        MixerSettings m;
        initFxSlot (m.ch[0].inserts[0], FxType::Drive);
        m.ch[0].inserts[0].p[0] = 1.0f; m.ch[0].inserts[0].p[4] = 1.0f;   // full drive, all wet
        mx.syncEffectsNow (m);
        std::vector<float> a (256);
        for (int i = 0; i < 256; ++i) a[(size_t) i] = 0.3f * (float) std::sin (i * 0.1);
        auto run = [&]
        {
            std::vector<float> l = a, r = a, out (256), outR (256); float* tl[1] = { l.data() }; float* tr[1] = { r.data() };
            mx.process (m, tl, tr, 1, nullptr, nullptr, out.data(), outR.data(), 256, 120);
            double d = 0; for (int i = 0; i < 256; ++i) d += std::abs (out[(size_t) i] - a[(size_t) i]);
            return d;   // how far from the dry signal
        };
        const int slot = trackSlot (0, 0);
        const double on = run();
        mx.setAutomation (slot, kAutoOnOff, 0.0f);
        const double off = run();
        m.ch[0].inserts[0].bypass = true;
        const double bypassed = run();
        mx.setAutomation (slot, kAutoOnOff, 1.0f / 255.0f);
        const double forcedOn = run();
        mx.clearOnOff();
        const double backToButton = run();
        std::printf ("effect on/off: on %.2f, V00 %.4f, bypassed %.4f, V01 %.2f, cleared %.4f\n", on, off, bypassed, forcedOn, backToButton);
        CHECK (on > 1.0 && off < 1e-4 && bypassed < 1e-4 && forcedOn > 1.0 && backToButton < 1e-4);
        CHECK (mx.onOffOverride (slot) == -1);
    }
    // ---- a plug-in instrument: AUTO A switches it; notes while it's off don't play
    {
        auto songHeap = std::make_unique<Song>(); Song& song = *songHeap;
        song.numTracks = 4;
        auto& in = song.instruments[0];
        in.plugin = true; in.pluginKey = "synth"; in.pluginName = "SYNTH";
        in.knobs[1] = { kAutoInstrumentBase, kAutoOnOff, "SYNTH: ON/OFF" };   // Q
        song.mixer.trackAuto[0][0] = { kAutoInstrumentBase, kAutoOnOff, "SYNTH: ON/OFF" };
        auto& b = song.blocks[0];
        b.at (0, 0) = { 37, 1, 0, 0 };
        b.at (2, 0) = { 0, 0, cmdLetter ('V'), 0x00 };    // off: C-3 stops
        b.at (3, 0) = { 39, 1, 0, 0 };                    // not played
        b.at (5, 0) = { 0, 0, cmdLetter ('V'), 0xFF };    // on again
        b.at (6, 0) = { 41, 1, 0, 0 };                    // plays
        b.at (8, 0) = { 43, 1, cmdLetter ('Q'), 0x00 };   // its own knob Q switches it off on this note
        b.at (10, 0) = { 45, 1, 0, 0 };                   // not played
        std::vector<Ev> log; long long clock = 0;
        auto pHeap = std::make_unique<Player>(); Player& p = *pHeap; p.setSampleRate (48000); p.setSong (&song);
        p.synths().factory = [&] (int, const Instrument&, double) { return std::make_unique<FakeSynth> (&log, &clock); };
        p.synths().syncNow (song, 48000);
        p.playBlock (0);
        const int tickLen = (int) std::lround (48000 * 2.5 / 125);
        std::vector<float> L (512), R (512);
        float levelOff = 0, levelOn = 0;
        for (int done = 0; done < tickLen * 6 * 12; done += 512)
        {
            p.render (L.data(), R.data(), 512);
            clock += 512;
            const int line = p.uiLine.load();
            const float pk = p.uiLevel[0].exchange (0.0f);   // track 1's meter (the synth's DC would be blocked at the output)
            if (line == 3 || line == 4) levelOff = std::max (levelOff, pk);
            if (line == 6 || line == 7) levelOn = std::max (levelOn, pk);
        }
        auto count = [&] (char t, int a) { int n = 0; for (auto& e : log) if (e.type == t && (a < 0 || e.a == a)) ++n; return n; };
        std::printf ("instrument on/off: notes C-3 %d D-3 %d E-3 %d F#3 %d G#3 %d, level while off %.3f, on %.3f, offs %d\n",
                     count ('n', 60), count ('n', 62), count ('n', 64), count ('n', 66), count ('n', 68), levelOff, levelOn, count ('a', -1));
        CHECK (count ('n', 60) == 1 && count ('f', 60) == 1);
        CHECK (count ('n', 62) == 0 && count ('n', 64) == 1);
        CHECK (count ('n', 68) == 0);
        CHECK (levelOff < 1e-6f && levelOn > 0.05f);
        CHECK (! p.instrumentIsOn (0) && p.instrumentOnOverride (0) == 0);
        p.stop();
        CHECK (p.instrumentIsOn (0) && p.instrumentOnOverride (0) == -1);   // stop: back to its ON button
        // its ON button off
        song.instruments[0].switchedOff = true;
        log.clear();
        p.jamNoteOn (37, 0, 100);
        p.render (L.data(), R.data(), 512);
        float pk = 0; for (float x : L) pk = std::max (pk, std::abs (x));
        CHECK (! p.instrumentIsOn (0) && pk < 1e-6f);
        p.jamAllOff();
    }
}


// ---------------------------------------------------------------- v0.11
namespace
{
    // a looped sine for sample-instrument tests
    void sineInstrument (Instrument& in)
    {
        in.clear();
        in.name = "SINE";
        in.data.resize (64);
        for (int i = 0; i < 64; ++i) in.data[(size_t) i] = (int16_t) std::lround (std::sin (i * 2.0 * kPi / 64.0) * 20000.0);
        in.loopStart = 0; in.loopLength = 64; in.volume = 64;
    }
    int tickSamples (int tempo = 125) { return (int) std::lround (48000 * 2.5 / tempo); }
}

static void testChords()
{
    auto songHeap = std::make_unique<Song>(); Song& song = *songHeap;
    song.numTracks = 4;
    auto& in = song.instruments[0];
    in.plugin = true; in.pluginKey = "synth"; in.pluginName = "SYNTH"; in.chord = true;
    song.chords[0x37] = { "MIN", { 0, 3, 7 }, 3 };
    song.chords[0x47] = { "MAJ", { 0, 4, 7 }, 3 };
    auto& b = song.blocks[0];
    b.at (0, 0) = { 37, 1, kCmdChord, 0x37 };                             // C-3 minor chord: C, D#, G
    b.at (2, 0) = { kNoteOff, 0, 0, 0 };
    b.at (4, 0) = { 39, 1, 0xE, 0xD2, kCmdChord, 0x47 };                  // delayed 2 ticks, #xy in FX2: D, F#, A
    b.at (6, 0) = { 0, 0, 0x0, 0x0C };                                    // no note: arpeggio (bends) as before
    b.at (8, 0) = { 41, 1, 0xE, 0xC2 };                                   // ECx cuts the whole chord
    std::vector<Ev> log; long long clock = 0;
    auto pHeap = std::make_unique<Player>(); Player& p = *pHeap; p.setSampleRate (48000); p.setSong (&song);
    p.synths().factory = [&] (int, const Instrument&, double) { return std::make_unique<FakeSynth> (&log, &clock); };
    p.synths().syncNow (song, 48000);
    p.playBlock (0);
    std::vector<float> L (512), R (512);
    const int lineLen = tickSamples() * 6;
    for (int done = 0; done < lineLen * 10; done += 512) { p.render (L.data(), R.data(), 512); clock += 512; }
    p.stop();
    auto on = [&] (int n) { int c = 0; for (auto& e : log) if (e.type == 'n' && e.a == n) ++c; return c; };
    auto off = [&] (int n) { int c = 0; for (auto& e : log) if (e.type == 'f' && e.a == n) ++c; return c; };
    long long chordEnd = -1, arpBends = 0, line0Bends = 0, d3On = -1;
    for (auto& e : log)
    {
        if (e.type == 'f' && e.a == 63 && chordEnd < 0) chordEnd = e.when;
        if (e.type == 'b' && e.a != 8192 && e.when >= lineLen * 6 && e.when < lineLen * 7) ++arpBends;
        if (e.type == 'b' && e.a != 8192 && e.when < lineLen * 2) ++line0Bends;
        if (e.type == 'n' && e.a == 62 && d3On < 0) d3On = e.when;
    }
    std::printf ("chords: C-3 %d D#3 %d G-3 %d, ended at %lld (line 2 = %d); D-3 %d F#3 %d A-3 %d at %lld (expect %d); bends on the chord line %lld, arpeggio bends %lld; F-3 chord offs %d\n",
                 on (60), on (63), on (67), chordEnd, lineLen * 2, on (62), on (66), on (69), d3On, lineLen * 4 + tickSamples() * 2, line0Bends, arpBends, off (64));
    CHECK (on (60) == 1 && on (63) == 1 && on (67) == 1 && off (63) >= 1 && off (67) >= 1);
    CHECK (chordEnd >= 0 && std::abs ((int) (chordEnd - lineLen * 2)) <= 2);
    CHECK (on (62) == 1 && on (66) == 1 && on (69) == 1 && std::abs ((int) (d3On - (lineLen * 4 + tickSamples() * 2))) <= 2);
    CHECK (line0Bends == 0 && arpBends >= 2);
    CHECK (on (64) == 1 && on (68) == 0);   // (F-3 with no 0xy: one note)
    // 0xy is an arpeggio again (whatever the old CHORD flag says), one note
    b.at (0, 0) = { 37, 1, 0x0, 0x37 };
    log.clear(); clock = 0;
    p.playBlock (0);
    for (int done = 0; done < lineLen * 2; done += 512) { p.render (L.data(), R.data(), 512); clock += 512; }
    int bends = 0; for (auto& e : log) if (e.type == 'b' && e.a != 8192) ++bends;
    CHECK (on (60) == 1 && on (63) == 0 && bends >= 2);
}

// the chord table: slots from the song, inversions without the root, old songs' intervals, the database
static void testChordTable()
{
    int n = 0;
    const ChordEntry* db = chordDatabase (n);
    bool sorted = true, cats = true;
    const auto catList = chordCategories();
    for (int i = 0; i < n; ++i)
    {
        for (int k = 1; k < db[i].count; ++k) if (db[i].notes[k] <= db[i].notes[k - 1]) sorted = false;
        if (std::find (catList.begin(), catList.end(), std::string (db[i].category)) == catList.end()) cats = false;
    }
    const int d2 = findChord ("MAJ7", "DROP 2"), inv = findChord ("MIN7", "INV 3");
    std::printf ("chord database: %d voicings; MAJ7 DROP 2 = %s; MIN7 INV 3 = %s; slot 01 = %s %s\n", n,
                 d2 >= 0 ? notesText (chordFrom (db[d2])).c_str() : "?", inv >= 0 ? notesText (chordFrom (db[inv])).c_str() : "?",
                 defaultChordTable()[1].name.c_str(), notesText (defaultChordTable()[1]).c_str());
    CHECK (n >= 600 && sorted && cats);
    CHECK (d2 >= 0 && notesText (chordFrom (db[d2])) == "-5 +0 +4 +11");
    CHECK (inv >= 0 && notesText (chordFrom (db[inv])) == "+10 +12 +15 +19");
    CHECK (defaultChordTable()[1].name == "MIN" && notesText (defaultChordTable()[1]) == "+0 +3 +7");
    int filled = 0; for (int i = 1; i < kChordSlots; ++i) if (! defaultChordTable()[(size_t) i].empty()) ++filled;
    CHECK (filled >= 30 && defaultChordTable()[0].empty());

    auto songHeap = std::make_unique<Song>(); Song& song = *songHeap;
    song.numTracks = 4;
    auto& in = song.instruments[0];
    in.plugin = true; in.pluginKey = "synth"; in.pluginName = "SYNTH"; in.chord = true;
    song.chords[0x05] = { "MAJ INV 2", { 7, 12, 16 }, 3 };                 // no +0: the played note doesn't sound
    song.chords[0x06] = { "BIG", { -12, 0, 3, 7, 10, 14, 17, 21 }, 8 };    // eight notes
    song.chords[0x07] = {};                                               // an empty slot: just the note
    auto& b = song.blocks[0];
    b.at (0, 0) = { 37, 1, kCmdChord, 0x05 };
    b.at (2, 0) = { 37, 1, kCmdChord, 0x06 };
    b.at (4, 0) = { 37, 1, kCmdChord, 0x07 };
    b.at (6, 0) = { 37, 1, kCmdChord, 0x37 };                             // (an empty slot: just the note)
    std::vector<Ev> log; long long clock = 0;
    auto pHeap = std::make_unique<Player>(); Player& p = *pHeap; p.setSampleRate (48000); p.setSong (&song);
    p.synths().factory = [&] (int, const Instrument&, double) { return std::make_unique<FakeSynth> (&log, &clock); };
    p.synths().syncNow (song, 48000);
    const int lineLen = tickSamples() * 6;
    std::vector<float> L (512), R (512);
    auto run = [&] (int lines) { log.clear(); clock = 0; p.playBlock (0); for (int done = 0; done < lineLen * lines; done += 512) { p.render (L.data(), R.data(), 512); clock += 512; } p.stop(); };
    auto onsIn = [&] (int line) { std::vector<int> v; for (auto& e : log) if (e.type == 'n' && e.when >= line * lineLen - 8 && e.when < (line + 1) * lineLen - 8) v.push_back (e.a); std::sort (v.begin(), v.end()); return v; };
    auto text = [] (const std::vector<int>& v) { std::string s; for (int x : v) s += std::to_string (x) + " "; return s; };
    run (8);
    const auto inv2 = onsIn (0), big = onsIn (2), empty = onsIn (4), slot37 = onsIn (6);
    int offs = 0, ons = 0; for (auto& e : log) { if (e.type == 'n') ++ons; if (e.type == 'f') ++offs; }
    std::printf ("chord table: INV 2 on C-3 = %s; eight notes = %s; empty slot = %s; empty slot 37 = %s; %d ons, %d offs\n",
                 text (inv2).c_str(), text (big).c_str(), text (empty).c_str(), text (slot37).c_str(), ons, offs);
    CHECK (inv2 == std::vector<int> ({ 67, 72, 76 }));
    CHECK (big == std::vector<int> ({ 48, 60, 63, 67, 70, 74, 77, 81 }));
    CHECK (empty == std::vector<int> ({ 60 }) && slot37 == std::vector<int> ({ 60 }));
    CHECK (offs >= ons);   // every chord note is let go
    // a v0.11 song: 0xy is still x and y semitones up, whatever the table says
    for (int l = 0; l < 8; l += 2) b.at (l, 0).cmd = 0x0;
    song.chordsLegacy = true;
    run (8);
    const auto legacy = onsIn (6), legacy5 = onsIn (0);
    std::printf ("legacy: 037 = %s; 005 = %s\n", text (legacy).c_str(), text (legacy5).c_str());
    CHECK (legacy == std::vector<int> ({ 60, 63, 67 }) && legacy5 == std::vector<int> ({ 60, 65 }));
    std::vector<std::vector<int>> before;
    for (int l = 0; l < 8; l += 2) before.push_back (onsIn (l));
    // converting it: slots with the same notes (01 MIN and 0F power chord used again), same sound
    song.chords = defaultChordTable();
    const int added = convertLegacyChords (song);
    std::vector<std::vector<int>> after;
    run (8);
    for (int l = 0; l < 8; l += 2) after.push_back (onsIn (l));
    std::printf ("converted: %d new slots; params now %02X %02X %02X %02X; legacy %d; same notes %d\n", added,
                 b.at (0, 0).param, b.at (2, 0).param, b.at (4, 0).param, b.at (6, 0).param, (int) song.chordsLegacy, (int) (before == after));
    CHECK (added == 2 && ! song.chordsLegacy && before == after && ! song.instruments[0].chord);
    CHECK (b.at (6, 0).param == 0x01 && b.at (4, 0).param == 0x0F && song.chords[(size_t) b.at (0, 0).param].name == "OLD 05");
    CHECK (b.at (0, 0).cmd == kCmdChord && b.at (6, 0).cmd == kCmdChord);
    // a v0.13 song: 0xy on a CHORD instrument's notes played slot xy - now #xy, same notes; 0xy elsewhere stays
    for (int l = 0; l < 8; l += 2) b.at (l, 0).cmd = 0x0;
    b.at (7, 1) = { 0, 0, 0x0, 0x37 };                                     // (no note: an arpeggio, left alone)
    song.instruments[0].chord = true;
    const int changedCells = convertChordFlags (song);
    std::vector<std::vector<int>> v13;
    run (8);
    for (int l = 0; l < 8; l += 2) v13.push_back (onsIn (l));
    std::printf ("v0.13 chords: %d cells now #xy, same notes %d\n", changedCells, (int) (v13 == after));
    CHECK (changedCells == 4 && v13 == after && b.at (2, 0).cmd == kCmdChord && b.at (7, 1).cmd == 0x0 && ! song.instruments[0].chord);
    // # in the command list, first, with its description
    CHECK (commandList()[0].cmd == kCmdChord && std::string (commandList()[0].code) == "#" && commandChar (kCmdChord) == '#' && commandFromChar ('#') == kCmdChord);
    std::printf ("# command: %s\n", describeCommand (kCmdChord, 0x03).c_str());
}

static void testSampleOnOff()
{
    auto songHeap = std::make_unique<Song>(); Song& song = *songHeap;
    song.numTracks = 4;
    sineInstrument (song.instruments[0]);
    song.mixer.trackAuto[0][0] = { kAutoInstrumentBase, kAutoOnOff, "SINE: ON/OFF" };
    auto& b = song.blocks[0];
    b.at (0, 0) = { 37, 1, 0, 0 };
    b.at (2, 0) = { 0, 0, cmdLetter ('V'), 0x00 };     // off: fades out
    b.at (3, 0) = { 37, 1, 0, 0 };                     // not played
    b.at (5, 0) = { 0, 0, cmdLetter ('V'), 0x01 };     // on
    b.at (6, 0) = { 37, 1, 0, 0 };                     // plays
    auto pHeap = std::make_unique<Player>(); Player& p = *pHeap; p.setSampleRate (48000); p.setSong (&song);
    p.playBlock (0);
    std::vector<float> L (256), R (256);
    float lvl[8] {};
    float worstStep = 0, prev = 0;
    bool fading = false;
    for (int guard = 0; guard < 4000 && p.uiLine.load() < 7; ++guard)
    {
        const int line = p.uiLine.load();
        p.render (L.data(), R.data(), 256);
        for (int i = 0; i < 256; ++i)
        {
            if (line == 2) { worstStep = std::max (worstStep, std::abs (L[(size_t) i] - prev)); fading = true; }
            prev = L[(size_t) i];
        }
        lvl[line] = std::max (lvl[line], p.uiLevel[0].load());
    }
    std::printf ("sample on/off: line levels"); for (float v : lvl) std::printf (" %.3f", v); std::printf (", biggest step while switching %.3f\n", worstStep);
    CHECK (lvl[1] > 0.1f && lvl[3] < 1e-4f && lvl[4] < 1e-4f && lvl[6] > 0.1f);
    CHECK (fading && worstStep < 0.2f);
    // its ON button off: live notes are silent too
    song.instruments[0].switchedOff = true;
    p.stop();
    for (int k = 0; k < 40; ++k) p.render (L.data(), R.data(), 256);   // (let the output filters settle)
    p.jamNoteOn (37, 0, 127);
    float pk = 0;
    for (int k = 0; k < 4; ++k) { p.render (L.data(), R.data(), 256); for (float x : L) pk = std::max (pk, std::abs (x)); }
    CHECK (pk < 1e-4f && ! p.instrumentIsOn (0));
    song.instruments[0].switchedOff = false;
    p.jamNoteOn (37, 0, 127);
    for (int k = 0; k < 4; ++k) { p.render (L.data(), R.data(), 256); for (float x : L) pk = std::max (pk, std::abs (x)); }
    CHECK (pk > 0.05f);
}

namespace
{
    // an effect that's late by a fixed number of samples, like a lookahead plug-in
    struct LateFx : Effect
    {
        int lat; DelayLine d;
        explicit LateFx (int l) : lat (l) { d.setMax (4096); }
        void prepare (double) override {}
        void reset() override {}
        void process (float* L, float* R, int n, const float*, double) override { d.process (L, R, n, lat); }
        int latency() const override { return lat; }
    };
    struct LateSynth : FakeSynth
    {
        int lat;
        LateSynth (std::vector<Ev>* l, long long* c, int la) : FakeSynth (l, c), lat (la) { level = 0; }
        int latency() const override { return lat; }
    };
    int firstAbove (const std::vector<float>& v, float above = 1e-3f)
    {
        for (size_t i = 0; i < v.size(); ++i) if (std::abs (v[i]) > above) return (int) i;
        return -1;
    }
}

// (PR-AUD-008) a plug-in later than delay compensation can follow is still clamped (the audio path is unchanged) but now
// counted and reported, at the limit, one over it and far over it; on a track insert, a return, and as a synth
static void testLatencyOverLimit()
{
    std::printf ("\n== audit: plug-in latency over what delay compensation can follow is reported (PR-AUD-008)\n");
    struct SaysFx : Effect   // (says it is late; does nothing: the count, not the audio, is under test)
    {
        int lat; explicit SaysFx (int l) : lat (l) {}
        void prepare (double) override {} void reset() override {}
        void process (float*, float*, int, const float*, double) override {}
        int latency() const override { return lat; }
    };
    const int limit = MixerEngine::kMaxSlotDelay;
    for (int said : { limit, limit + 1, 20000 })
        for (int where = 0; where < 2; ++where)
        {
            MixerEngine mx; mx.prepare (48000);
            MixerSettings m;
            for (auto& r : m.ret) for (auto& x : r.inserts) x.type = FxType::None;
            auto& sl = where == 0 ? m.ch[0].inserts[0] : m.ret[0].inserts[0];
            sl.type = FxType::Plugin; sl.pluginKey = "says"; sl.pluginName = "SAYS";
            mx.pluginFactory = [said] (int, const FxSlot&, double) { return std::make_unique<SaysFx> (said); };
            mx.syncEffectsNow (m);
            std::vector<float> a (512, 0.0f), b (512, 0.0f), oL (512), oR (512);
            float* tl[1] = { a.data() }; float* tr[1] = { b.data() };
            mx.process (m, tl, tr, 1, nullptr, nullptr, oL.data(), oR.data(), 512, 120);
            const bool over = said > limit;
            std::printf ("  %s says %d: counted %d, worst %d, compensation %d\n", where == 0 ? "track insert" : "return insert", said,
                         mx.latencyOverLimit(), mx.latencyOverLimitWorst(), mx.slotLatency (where == 0 ? trackSlot (0, 0) : returnSlot (0, 0)));
            CHECK (mx.latencyOverLimit() == (over ? 1 : 0) && mx.latencyOverLimitWorst() == (over ? said : 0));
            CHECK (mx.slotLatency (where == 0 ? trackSlot (0, 0) : returnSlot (0, 0)) == std::min (said, limit));   // (still clamped)
            CHECK (latencyWarningText (mx.latencyOverLimit(), mx.latencyOverLimitWorst(), 48000).empty() == ! over);
        }
    // a synth (instrument) later than the limit, through the Player
    {
        auto songHeap = std::make_unique<Song>(); Song& song = *songHeap; song.numTracks = 1;
        auto& in = song.instruments[0]; in.plugin = true; in.pluginKey = "late"; in.pluginName = "LATE";
        song.blocks[0].at (0, 0) = { 37, 1, 0, 0 };
        std::vector<Ev> log; long long clock = 0;
        auto pHeap = std::make_unique<Player>(); Player& p = *pHeap; p.setSampleRate (48000); p.setSong (&song);
        p.synths().factory = [&] (int, const Instrument&, double) { return std::make_unique<LateSynth> (&log, &clock, 30000); };
        p.synths().syncNow (song, 48000);
        p.playBlock (0);
        std::vector<float> L (512), R (512);
        for (int i = 0; i < 4; ++i) p.render (L.data(), R.data(), 512);
        std::printf ("  a synth saying 30000: counted %d, worst %d -> \"%s\"\n", p.latencyOverLimit(), p.latencyOverLimitWorst(),
                     latencyWarningText (p.latencyOverLimit(), p.latencyOverLimitWorst(), 48000).c_str());
        CHECK (p.latencyOverLimit() >= 1 && p.latencyOverLimitWorst() == 30000);
    }
}

static void testLatency()
{
    // ---- tracks line up with the slowest one; a bypassed plug-in keeps its delay; sends too
    {
        MixerEngine mx; mx.prepare (48000);
        MixerSettings m;
        auto& sl = m.ch[0].inserts[0];
        sl.type = FxType::Plugin; sl.pluginKey = "late"; sl.pluginName = "LATE";
        m.ch[1].send[0] = 1.0f; m.ch[1].sendPre[0] = true;
        for (auto& r : m.ret) for (auto& x : r.inserts) x.type = FxType::None;   // (no reverb smearing the click)
        mx.pluginFactory = [] (int, const FxSlot&, double) { return std::make_unique<LateFx> (100); };
        mx.syncEffectsNow (m);
        auto run = [&] (std::vector<float>& t0, std::vector<float>& t1, std::vector<float>& ret, std::vector<float>& out)
        {
            std::vector<float> a (512, 0.0f), b (512, 0.0f), ar (512, 0.0f), br (512, 0.0f), outR (512);
            a[0] = ar[0] = 1.0f; b[0] = br[0] = 1.0f;     // a click on tracks 1 and 2
            float* tl[2] = { a.data(), b.data() }; float* tr[2] = { ar.data(), br.data() };
            out.assign (512, 0.0f);
            mx.process (m, tl, tr, 2, nullptr, nullptr, out.data(), outR.data(), 512, 120);
            t0 = a; t1 = b; ret.assign (mx.returnLeft (0), mx.returnLeft (0) + 512);
            // flush the delay lines
            std::vector<float> z (512, 0.0f), z2 (512, 0.0f), z3 (512, 0.0f), z4 (512, 0.0f), o1 (512), o2 (512);
            float* zl[2] = { z.data(), z2.data() }; float* zr[2] = { z3.data(), z4.data() };
            mx.process (m, zl, zr, 2, nullptr, nullptr, o1.data(), o2.data(), 512, 120);
        };
        std::vector<float> t0, t1, ret, out;
        run (t0, t1, ret, out);
        std::printf ("latency: track 1 click at %d, track 2 at %d, its send at %d, total %d\n", firstAbove (t0), firstAbove (t1), firstAbove (ret), mx.totalLatency());
        CHECK (firstAbove (t0) == 100 && firstAbove (t1) == 100 && firstAbove (ret) == 100 && mx.totalLatency() == 100);
        CHECK (mx.trackLatency (0) == 100 && mx.trackLatency (1) == 0);
        m.ch[0].inserts[0].bypass = true;
        run (t0, t1, ret, out);
        CHECK (firstAbove (t0) == 100 && firstAbove (t1) == 100 && mx.totalLatency() == 100);
        mx.setAutomation (trackSlot (0, 0), kAutoOnOff, 1.0f);   // V on/off doesn't change it either
        run (t0, t1, ret, out);
        CHECK (firstAbove (t0) == 100 && firstAbove (t1) == 100);
        // a slow return adds to the total (not compensated: it's after the tracks)
        m.ch[0].inserts[0].bypass = false;
        auto& rs = m.ret[0].inserts[0];
        rs.type = FxType::Plugin; rs.pluginKey = "late"; rs.pluginName = "LATE";
        mx.syncEffectsNow (m);
        run (t0, t1, ret, out);
        CHECK (mx.totalLatency() == 200);
    }
    // ---- a plug-in instrument's delay: the samples on its track wait for it
    {
        auto firstOut = [] (int synthLatency)
        {
            auto songHeap = std::make_unique<Song>(); Song& song = *songHeap; song.numTracks = 4;
            sineInstrument (song.instruments[0]);
            auto& in = song.instruments[1];
            in.plugin = true; in.pluginKey = "synth"; in.pluginName = "SYNTH"; in.pluginOutput = 0;
            song.blocks[0].at (0, 0) = { 37, 1, 0, 0 };
            std::vector<Ev> log; long long clock = 0;
            auto pHeap = std::make_unique<Player>(); Player& p = *pHeap; p.setSampleRate (48000); p.setSong (&song);
            p.options.model = PaulaOptions::Model::Clean;
            p.synths().factory = [&] (int, const Instrument&, double) { return std::make_unique<LateSynth> (&log, &clock, synthLatency); };
            p.synths().syncNow (song, 48000);
            p.playBlock (0);
            std::vector<float> L (4096), R (4096);
            p.render (L.data(), R.data(), 4096);
            return firstAbove (L, 1e-4f);
        };
        const int a = firstOut (0), b = firstOut (64);
        std::printf ("latency: samples start at %d, with a 64-sample synth on the track at %d\n", a, b);
        CHECK (a >= 0 && b - a == 64);
    }
    // ---- (v1.01) an instrument's own inserts' delay: what else is on the tracks waits for it
    {
        auto firstOut = [] (int which, bool insert)
        {
            auto songHeap = std::make_unique<Song>(); Song& song = *songHeap; song.numTracks = 4;
            sineInstrument (song.instruments[0]);
            sineInstrument (song.instruments[1]);
            for (auto& t : song.mixer.ret) for (auto& x : t.inserts) x.type = FxType::None;
            if (insert) { auto& sl = song.mixer.inst[1][0]; sl.type = FxType::Plugin; sl.pluginKey = "late"; sl.pluginName = "LATE"; }
            song.blocks[0].at (0, which) = { 37, (uint8_t) (which + 1), 0, 0 };   // (instrument 1 on track 1, 2 on track 2)
            auto pHeap = std::make_unique<Player>(); Player& p = *pHeap; p.setSampleRate (48000); p.setSong (&song);
            p.options.model = PaulaOptions::Model::Clean;
            p.mixer().pluginFactory = [] (int, const FxSlot&, double) { return std::make_unique<LateFx> (100); };
            p.mixer().syncEffectsNow (song.mixer);
            p.playBlock (0);
            std::vector<float> L (4096), R (4096);
            p.render (L.data(), R.data(), 4096);
            return firstAbove (L, 1e-4f);
        };
        const int plain = firstOut (0, false), a = firstOut (0, true), b = firstOut (1, true);
        std::printf ("latency: an instrument's 100-sample insert: the other track's samples at %d (none: %d), its own at %d\n", a, plain, b);
        CHECK (plain >= 0 && a - plain == 100 && b == a);
    }
    // ---- a MIDI-out instrument with a negative delay makes the audio later
    {
        auto songHeap = std::make_unique<Song>(); Song& song = *songHeap; song.numTracks = 4;
        sineInstrument (song.instruments[0]);
        auto& in = song.instruments[1];
        in.plugin = true; in.midiOut = true; in.pluginKey = "MIDI:X"; in.midiDevice = "X"; in.midiDelayMs = -10;
        song.blocks[0].at (0, 0) = { 37, 1, 0, 0 };
        auto pHeap = std::make_unique<Player>(); Player& p = *pHeap; p.setSampleRate (48000); p.setSong (&song);
        p.options.model = PaulaOptions::Model::Clean;
        p.synths().factory = [] (int, const Instrument&, double) { return std::make_unique<MidiOutSynth> (nullptr); };
        p.synths().syncNow (song, 48000);
        p.playBlock (0);
        std::vector<float> L (4096), R (4096);
        p.render (L.data(), R.data(), 4096);
        std::printf ("latency: MIDI out -10 ms: audio starts at %d, total %d\n", firstAbove (L, 1e-4f), p.latencySamples());
        CHECK (firstAbove (L, 1e-4f) >= 480 && firstAbove (L, 1e-4f) < 480 + 8 && p.latencySamples() == 480);
    }
}

namespace
{
    struct MidiEv { std::vector<uint8_t> m; long long when; };
    struct FakeSink : MidiSink
    {
        std::vector<MidiEv>* log; long long pos = 0; double lastDelay = -1;
        explicit FakeSink (std::vector<MidiEv>* l) : log (l) {}
        void send (const uint8_t* d, int n, int offset) override { log->push_back ({ std::vector<uint8_t> (d, d + n), pos + offset }); }
        void flush (int n, double, double delayMs) override { pos += n; lastDelay = delayMs; }
        void sendNow (const uint8_t* d, int n) override { log->push_back ({ std::vector<uint8_t> (d, d + n), -1 }); }
    };
}

static void testMidiOut()
{
    auto songHeap = std::make_unique<Song>(); Song& song = *songHeap;
    song.numTracks = 4;
    auto setMidi = [&] (int i, const char* dev, int chan)
    {
        auto& in = song.instruments[(size_t) i];
        in.clear();
        in.plugin = true; in.midiOut = true; in.midiDevice = dev; in.pluginKey = std::string ("MIDI:") + dev; in.pluginName = dev;
        in.midiChannel = chan; in.chord = true; in.midiDelayMs = 25;
        for (int k = 0; k < kInstrumentKnobs; ++k) in.knobs[k] = { kAutoInstrumentBase + i, k, "CC" };
    };
    setMidi (0, "MPC", 3);
    setMidi (1, "MPC", 4);          // same device: only one sends the clock
    song.instruments[0].midiClock = song.instruments[1].midiClock = true;
    auto& b = song.blocks[0];
    b.at (0, 0) = { 37, 1, 0xC, 0x20, kCmdChord, 0x02 };                   // C-3, velocity 64, chord slot 02 (MAJ): C E G
    b.at (2, 0) = { 0, 0, cmdLetter ('L'), 0x80, cmdLetter ('O'), 0x40 };  // CC 74 = 64, mod wheel 32
    b.at (3, 0) = { 0, 0, 0x1, 0x02 };                                     // slide up: bend
    b.at (4, 0) = { kNoteOff, 0, 0, 0 };
    b.at (5, 1) = { 49, 2, 0, 0 };                                         // C-4 on the other instrument (channel 4)
    std::vector<MidiEv> log;
    std::vector<FakeSink*> sinks;
    auto pHeap = std::make_unique<Player>(); Player& p = *pHeap; p.setSampleRate (48000); p.setSong (&song);
    p.synths().factory = [&] (int, const Instrument&, double) { auto s = std::make_unique<FakeSink> (&log); sinks.push_back (s.get()); return std::make_unique<MidiOutSynth> (std::move (s)); };
    p.synths().syncNow (song, 48000);
    p.playBlock (0);
    std::vector<float> L (512), R (512);
    const int lineLen = tickSamples() * 6;
    for (int done = 0; done < lineLen * 8; done += 512) p.render (L.data(), R.data(), 512);
    p.stop();
    p.render (L.data(), R.data(), 512);   // (the stop's messages go out with the next block)
    auto find = [&] (int status, int d1 = -1) -> const MidiEv* { for (auto& e : log) if (e.m[0] == status && (d1 < 0 || (e.m.size() > 1 && e.m[1] == d1))) return &e; return nullptr; };
    auto count = [&] (int status) { int n = 0; for (auto& e : log) if (e.m[0] == status) ++n; return n; };
    const auto* c3 = find (0x92, 60);
    const auto* e3 = find (0x92, 64);
    const auto* g3 = find (0x92, 67);
    const auto* cc74 = find (0xB2, 74);
    const auto* mod = find (0xB2, 1);
    const auto* off = find (0x82, 60);
    const auto* c4 = find (0x93, 72);
    std::printf ("midi out: C-3 vel %d at %lld, chord %d %d, CC74 %d at %lld (line 2 = %d), mod %d, bends %d, off at %lld (line 4 = %d), ch4 note at %lld (line 5 = %d), delay %.0f ms\n",
                 c3 ? c3->m[2] : -1, c3 ? c3->when : -1, e3 != nullptr, g3 != nullptr, cc74 ? cc74->m[2] : -1, cc74 ? cc74->when : -1, lineLen * 2,
                 mod ? mod->m[2] : -1, count (0xE2), off ? off->when : -1, lineLen * 4, c4 ? c4->when : -1, lineLen * 5, sinks.empty() ? -1.0 : sinks[0]->lastDelay);
    CHECK (c3 && c3->m[2] == 64 && c3->when == 0 && e3 && g3);
    CHECK (cc74 && cc74->m[2] == 64 && std::abs ((int) (cc74->when - lineLen * 2)) <= 1);
    CHECK (mod && mod->m[2] == 32);
    CHECK (count (0xE2) >= 4);
    CHECK (off && std::abs ((int) (off->when - lineLen * 4)) <= 1 && find (0x82, 64) && find (0x82, 67));
    // (the C-4 on track 2 is instrument 2, channel 4, MIDI note 72 - 23 = 49 + 23)
    const auto* c4b = find (0x93, 72);
    CHECK (c4b && std::abs ((int) (c4b->when - lineLen * 5)) <= 1);
    CHECK (find (0xB2, 123) && find (0xB3, 123));                       // stop: all notes off on both channels
    CHECK (! sinks.empty() && sinks[0]->lastDelay == 25.0);
    // clock: start at 0, 24 a beat (a beat = 4 lines = 24 ticks), one device sends it once, stop
    const auto* spp = find (0xF2);
    const auto* start = find (0xFA);
    std::vector<long long> clocks;
    for (auto& e : log) if (e.m[0] == 0xF8) clocks.push_back (e.when);
    bool even = clocks.size() > 2;
    for (size_t i = 1; i < clocks.size(); ++i) even = even && std::abs ((int) (clocks[i] - clocks[i - 1] - tickSamples())) <= 1;
    std::printf ("midi clock: SPP %d, start at %lld, %zu clocks (expect %d), even %d, stop %d\n", spp != nullptr, start ? start->when : -1,
                 clocks.size(), lineLen * 8 / tickSamples() + 1, (int) even, count (0xFC));
    CHECK (spp && spp->m[1] == 0 && start && start->when == 0);
    CHECK (std::abs ((int) clocks.size() - (lineLen * 8 / tickSamples() + 1)) <= 1 && even);
    CHECK (count (0xFC) == 1 && count (0xFA) == 1);
    // playing from line 4 of a later position: Song Position + Continue
    song.sequence = { 0, 0 };
    log.clear();
    p.playSong (1, 4);
    p.render (L.data(), R.data(), 512);
    const auto* spp2 = find (0xF2);
    CHECK (spp2 && (spp2->m[1] | (spp2->m[2] << 7)) == (64 + 4) && find (0xFB) && ! find (0xFA));   // 68 lines = 17 beats = 68 16ths
    p.stop();
    // switched off: no notes; deleting the instrument's synth switches its notes off
    song.instruments[0].switchedOff = true;
    log.clear();
    p.playBlock (0);
    for (int done = 0; done < lineLen * 2; done += 512) p.render (L.data(), R.data(), 512);
    CHECK (! find (0x92, 60));
    p.stop();
    song.instruments[0].switchedOff = false;
    p.jamNoteOn (37, 0, 100);
    p.render (L.data(), R.data(), 512);
    CHECK (find (0x92, 60) != nullptr);
    log.clear();
    p.synths().factory = nullptr;
    song.instruments[0].clear();
    p.synths().syncNow (song, 48000);   // (the old synth is freed: the held note goes off straight away)
    CHECK (find (0x82, 60) && find (0x82, 60)->when == -1);
}


// ---------------------------------------------------------------- v0.12: bounce
static void testBounce()
{
    auto songHeap = std::make_unique<Song>(); Song& song = *songHeap;
    song.numTracks = 4;
    sineInstrument (song.instruments[0]);
    auto& syn = song.instruments[1];
    syn.plugin = true; syn.pluginKey = "synth"; syn.pluginName = "SYNTH";
    auto& b = song.blocks[0];
    b.at (0, 0) = { 0, 1, 0, 0 };                     // the instrument is set before the range...
    b.at (1, 3) = { 0, 0, 0xF, 0x03 };                // ...and so is speed 3 (on a track outside it)
    b.at (4, 0) = { 37, 0, 0, 0 };                    // a note with no instrument number
    b.at (5, 1) = { 37, 2, 0, 0 };                    // the plug-in on track 2
    b.at (6, 0) = { 0, 0, 0xB, 0x00 };                // (a jump: ignored)
    b.at (4, 2) = { 49, 1, 0, 0 };                    // track 3: not highlighted
    std::vector<Ev> log; long long clock = 0;
    BounceResult res; std::string err;
    const bool ok = bounceRange (song, PaulaOptions {}, 48000, { 0, 4, 7, 0, 1 }, res,
                                 [&] (int, const Instrument&, double) { return std::make_unique<LateSynth> (&log, &clock, 0); }, err);
    const int lineLen = tickSamples() * 3;
    int ons = 0; for (auto& e : log) if (e.type == 'n') ++ons;
    std::printf ("bounce: ok %d (%s), %zu samples (4 lines at speed 3 = %d), instruments %zu, synth notes %d, first sound at %d\n",
                 (int) ok, err.c_str(), res.left.size(), lineLen * 4, res.instruments.size(), ons, firstAbove (res.left, 1e-3f));
    CHECK (ok && res.instruments.size() == 2 && res.instruments[0] == 0 && res.instruments[1] == 1 && res.leftOut.empty());
    CHECK (std::abs ((int) res.left.size() - lineLen * 4) < lineLen / 2);   // (the looped sine is let go at the end)
    CHECK (firstAbove (res.left, 1e-3f) >= 0 && firstAbove (res.left, 1e-3f) < 64);
    CHECK (ons == 1);
    // the plug-in's level is in it from line 5 (FakeSynth plays a 0.25 DC)
    CHECK (res.right.size() == res.left.size());
    // nothing highlighted with notes
    BounceResult none;
    CHECK (! bounceRange (song, PaulaOptions {}, 48000, { 0, 10, 20, 0, 1 }, none, nullptr, err) && ! err.empty());
    // instruments in the range
    const auto used = instrumentsInRange (song, { 0, 0, 63, 2, 2 });
    CHECK (used.size() == 1 && used[0] == 0);
    // with FX: the track's strip and its sends are in it (a reverb tail makes it longer)
    {
        auto fxHeap = std::make_unique<Song> (song); Song& fx = *fxHeap;
        initFxSlot (fx.mixer.ch[0].inserts[0], FxType::Drive);
        fx.mixer.ch[0].inserts[0].p[0] = 1.0f; fx.mixer.ch[0].inserts[0].p[4] = 1.0f;
        fx.mixer.ch[0].send[0] = 1.0f;   // SEND A: a reverb
        BounceResult dry, wet;
        CHECK (bounceRange (fx, PaulaOptions {}, 48000, { 0, 4, 7, 0, 1, false }, dry, nullptr, err));
        CHECK (bounceRange (fx, PaulaOptions {}, 48000, { 0, 4, 7, 0, 1, true }, wet, nullptr, err));
        double diff = 0; for (size_t i = 0; i < std::min (dry.left.size(), wet.left.size()); ++i) diff += std::abs (dry.left[i] - wet.left[i]);
        std::printf ("bounce: dry %zu samples, with FX %zu samples, difference %.1f\n", dry.left.size(), wet.left.size(), diff);
        CHECK (wet.left.size() > dry.left.size() + 4800 && diff > 100.0);

        // the four choices: no FX, the instruments' own only, the mixer's only, all
        auto bothHeap = std::make_unique<Song> (fx); Song& both = *bothHeap;
        for (int i = 0; i < 2; ++i) { initFxSlot (both.mixer.inst[i][0], FxType::Drive); both.mixer.inst[i][0].p[0] = 1.0f; both.mixer.inst[i][0].p[4] = 0.3f; }
        BounceResult none, instOnly, mixOnly, all;
        CHECK (bounceRange (both, PaulaOptions {}, 48000, { 0, 4, 7, 0, 1, false, false }, none, nullptr, err));
        CHECK (bounceRange (both, PaulaOptions {}, 48000, { 0, 4, 7, 0, 1, false, true }, instOnly, nullptr, err));
        CHECK (bounceRange (both, PaulaOptions {}, 48000, { 0, 4, 7, 0, 1, true, false }, mixOnly, nullptr, err));
        CHECK (bounceRange (both, PaulaOptions {}, 48000, { 0, 4, 7, 0, 1, true, true }, all, nullptr, err));
        auto same = [] (const BounceResult& a, const BounceResult& b)
        {
            if (a.left.size() != b.left.size()) return false;
            for (size_t i = 0; i < a.left.size(); ++i) if (std::abs (a.left[i] - b.left[i]) > 1e-5f) return false;
            return true;
        };
        std::printf ("bounce choices: none %zu, instrument FX %zu, mixer FX %zu, all %zu samples\n", none.left.size(), instOnly.left.size(), mixOnly.left.size(), all.left.size());
        CHECK (same (none, dry));          // no FX: as if neither had any
        CHECK (same (mixOnly, wet));       // the mixer only: the instruments' drive isn't in it
        CHECK (! same (instOnly, none) && ! same (instOnly, mixOnly) && instOnly.left.size() < mixOnly.left.size());   // (no reverb tail)
        CHECK (! same (all, mixOnly) && ! same (all, instOnly) && all.left.size() > instOnly.left.size() + 4800);
    }
    // a MIDI-out instrument can't be bounced
    song.instruments[1].midiOut = true;
    BounceResult m;
    CHECK (bounceRange (song, PaulaOptions {}, 48000, { 0, 4, 7, 0, 1 }, m, nullptr, err) && m.leftOut.size() == 1 && m.instruments.size() == 1);
}

// ---------------------------------------------------------------- v0.9: AKAIZER
// the same integer-only signal as Tests/tools/akaizer_ref.js makes
static std::vector<int16_t> akaizerTestInput (int words, uint32_t seed, bool loud)
{
    std::vector<int16_t> v ((size_t) words);
    uint32_t s = seed;
    for (int i = 0; i < words; ++i)
    {
        s = s * 1664525u + 1013904223u;
        int x = ((i * 37) % 2000 - 1000) * 20 + (int) ((s >> 16) & 0x3fff) - 8192;
        if (loud && (i % 3000) < 1500) x = x * 3 / 2;
        v[(size_t) i] = (int16_t) std::clamp (x, -32768, 32767);
    }
    return v;
}

static uint32_t fnv16 (const std::vector<int16_t>& a)
{
    uint32_t h = 0x811c9dc5u;
    for (int16_t x : a)
    {
        const uint32_t u = (uint16_t) x;
        h = (h ^ (u & 0xff)) * 16777619u;
        h = (h ^ (u >> 8)) * 16777619u;
    }
    return h;
}

static void testAkaizer()
{
    // rounding: half to even, as VB6
    CHECK (akaizerRound (2.5) == 2 && akaizerRound (3.5) == 4 && akaizerRound (-2.5) == -2 && akaizerRound (2.6) == 3 && akaizerRound (-0.4) == 0);
    CHECK (akaizerLinkedFreq (800) == 51 && akaizerLinkedFreq (1000) == 41);
    // bit-exact against the reference routine (golden values from the JS original)
    int exact = 0;
    for (const auto& g : kAkaizerGolden)
    {
        const auto in = akaizerTestInput (g.frames * g.channels, g.seed, g.loud != 0);
        const int f = g.freq > 0 ? g.freq : akaizerLinkedFreq (g.cycle);
        const auto out = akaizerStretch (in, g.channels, g.rate, g.percent, g.cycle, f);
        const bool ok = (int) out.size() == g.outLength && fnv16 (out) == g.hash && out[out.size() / 2] == g.middle;
        if (! ok) std::printf ("akaizer case %d ch %d %.1f%% cycle %d: length %d (want %d) hash %08x (want %08x)\n",
                               exact, g.channels, g.percent, g.cycle, (int) out.size(), g.outLength, fnv16 (out), g.hash);
        CHECK (ok);
        ++exact;
        int peak = 0; for (auto x : out) peak = std::max (peak, std::abs ((int) x));
        CHECK (peak <= 32768);
    }
    std::printf ("akaizer: %d golden cases checked\n", exact);

    // through the editor's interface: lengths, pitch-then-stretch, stereo both ways
    const int sr = 44100;
    std::vector<float> sine ((size_t) sr);
    for (int i = 0; i < sr; ++i) sine[(size_t) i] = 0.5f * (float) std::sin (2.0 * kPi * 441.0 * i / sr);
    StretchSettings st; st.mode = StretchSettings::Mode::Akaizer; st.sampleRate = sr; st.cycleLength = 800;
    for (double t : { 0.5, 1.0, 2.13, 4.0 })
    {
        st.timeFactor = t;
        auto out = cyclicStretch ({ sine }, st)[0];
        CHECK (std::abs ((int) out.size() - (int) std::lround (sr * t)) <= 2);
        float pk = 0; for (float v : out) pk = std::max (pk, std::abs (v));
        CHECK (pk <= 1.0f && pk > 0.3f);
    }
    // the same as calling the routine directly at 100% / no pitch
    {
        st.timeFactor = 2.13;
        auto out = cyclicStretch ({ sine }, st)[0];
        std::vector<int16_t> in ((size_t) sr);
        for (int i = 0; i < sr; ++i) in[(size_t) i] = (int16_t) std::lround (sine[(size_t) i] * 32768.0f);
        auto ref = akaizerStretch (in, 1, sr, 213.0, 800, 51);
        bool same = ref.size() == out.size();
        for (size_t i = 0; same && i < ref.size(); ++i) same = std::lround (out[i] * 32768.0f) == ref[i];
        CHECK (same);
    }
    // +12 semitones: pitched up an octave, length still as asked
    {
        st.timeFactor = 1.0; st.semitones = 12;
        auto out = cyclicStretch ({ sine }, st)[0];
        const double hz = crossingsHz (out, 2000, (int) out.size() - 2000, sr);
        std::printf ("akaizer +12 st: %.1f Hz (expect 882), length %d\n", hz, (int) out.size());
        CHECK (std::abs (hz - 882.0) < 882.0 * 0.08);
        CHECK (std::abs ((int) out.size() - sr) <= 2);
        st.semitones = 0;
    }
    // stereo: the quirk (interleaved) and separate channels both give two equal-length channels
    {
        std::vector<float> other (sine.size());
        for (size_t i = 0; i < other.size(); ++i) other[i] = -sine[i];
        st.timeFactor = 1.5; st.cycleLength = 333;
        st.stereoQuirk = true;
        auto q = cyclicStretch ({ sine, other }, st);
        st.stereoQuirk = false;
        auto sep = cyclicStretch ({ sine, other }, st);
        CHECK (q.size() == 2 && q[0].size() == q[1].size() && sep[0].size() == sep[1].size());
        // separate: the right is exactly the inverted left
        bool inv = true;
        for (size_t i = 0; inv && i < sep[0].size(); ++i) inv = std::abs (sep[0][i] + sep[1][i]) < 2.0f / 32768.0f;
        CHECK (inv);
        // the quirk swaps sides on odd hops, so it isn't
        double diff = 0;
        for (size_t i = 0; i < q[0].size(); ++i) diff += std::abs (q[0][i] + q[1][i]);
        std::printf ("akaizer stereo quirk: L/R mixing %.1f\n", diff);
        CHECK (diff > 1.0);
    }
    // manual frequency changes the grain spacing
    {
        st.cycleLength = 800; st.timeFactor = 2.0; st.stereoQuirk = true;
        st.cycleFreq = 0;  auto a = cyclicStretch ({ sine }, st)[0];
        st.cycleFreq = 120; auto b = cyclicStretch ({ sine }, st)[0];
        CHECK (a.size() == b.size() && a != b);
    }
}

// ---------------------------------------------------------------- v0.6 tests
static double rmsOf (const std::vector<float>& v, int a, int b)
{
    double e = 0; for (int i = a; i < b; ++i) e += v[(size_t) i] * v[(size_t) i];
    return std::sqrt (e / std::max (1, b - a));
}

// (Test Build 4, NEW-034, correction approved in principle at the Checkpoint 12 review) a note ended on purpose - OFF in the
// pattern, a live key let go, the TABLE page's preview let go - is never started again by a later table row (E9 / 9 / P / S /
// R). Its table's other rows still step (pitch, level, filters) through a release. Before the correction the E90 row on line
// 3 played the note again at full level (rms 0.2745, Checkpoint 12).
// (Test Build 6, WP2 / NEW-044) today's TABLE: every command a table does not run (tableSupports false) leaves the sound
// bit-identical to an empty column - the baseline the D1 decision protects - and the supported ones it runs are heard
static void testTableCommandSupport()
{
    std::printf ("\n== Test Build 6, WP2 / NEW-044: TABLE command support (the registry's tableSupports against the player)\n");
    const int lineLen = (int) (48000 * 2.5 / 125 * 6);
    // v2: the song's NEW TABLE COMMANDS (Test Build 6, D1); note: row 1's NOTE (a glide's target)
    auto render = [&] (uint8_t cmd, uint8_t param, std::vector<float>& out, bool v2 = false, int note = kTableNoNote)
    {
        auto s = std::make_unique<Song>();   // (NEW-036: off the stack)
        *s = makeSong();
        s->tableCommands2 = v2;
        s->blocks[0].clear(); s->blocks[0].lines = 16; s->sequence = { 0 };
        auto& t = s->instruments[0].table;
        t.on = true; t.speed = 0;   // (a row a line)
        t.rows[1].cmd = cmd; t.rows[1].param = param; t.rows[1].note = note;
        s->blocks[0].at (0, 0) = Cell { 37, 1, 0, 0 };
        auto p = std::make_unique<Player>(); p->setSampleRate (48000); p->setSong (s.get()); p->options.model = PaulaOptions::Model::Clean;
        p->playBlock (0);
        out.assign ((size_t) lineLen * 4, 0.0f); std::vector<float> R (out.size());
        for (int k = 0; k < 4; ++k) p->render (out.data() + (size_t) k * lineLen, R.data() + (size_t) k * lineLen, lineLen);
        out.insert (out.end(), R.begin(), R.end());
    };
    std::vector<float> empty; render (0, 0, empty);
    auto maxDiff = [&] (const std::vector<float>& a) { double m = 0; for (size_t i = 0; i < a.size(); ++i) m = std::max (m, (double) std::abs (a[i] - empty[i])); return m; };
    int inert = 0, inertSame = 0;
    std::string changed;
    for (int c = 0; c <= kCmdBank; ++c)
    {
        if (! commandKnown (c) || c == kCmdHop) continue;
        const int subs = c == 0xE ? 16 : c == cmdLetter ('X') ? 4 : 1;
        for (int x = 0; x < subs; ++x)
        {
            const uint8_t prm = subs > 1 ? (uint8_t) ((x << 4) | 0x3) : (uint8_t) 0x37;
            if (tableSupports (c, prm)) continue;
            std::vector<float> o; render ((uint8_t) c, prm, o);
            ++inert;
            if (maxDiff (o) == 0.0) ++inertSame; else changed += " " + describeCommand (c, prm);
        }
    }
    std::printf ("commands a table does not run: %d, bit-identical to an empty column: %d%s%s\n", inert, inertSame, changed.empty() ? "" : "; changed:", changed.c_str());
    CHECK (inert > 0 && inertSame == inert);
    // the ones it runs, with values that are heard on this note
    const std::pair<int, uint8_t> heard[] = { { 0x1, 0x37 }, { 0x2, 0x37 }, { 0x9, 0x37 }, { 0xC, 0x20 }, { 0xE, 0x1F }, { 0xE, 0x2F },
                                              { 0xE, 0x90 }, { 0xE, 0xC0 }, { 0xE, 0xB8 }, { cmdLetter ('L'), 0x37 }, { cmdLetter ('H'), 0xA0 },
                                              { cmdLetter ('W'), 0x37 }, { cmdLetter ('O'), 0xC0 }, { cmdLetter ('T'), 0x37 }, { cmdLetter ('U'), 0x01 },
                                              { cmdLetter ('R'), 0x30 }, { cmdLetter ('P'), 0x80 } };
    int ran = 0, ranHeard = 0;
    std::string silent;
    for (const auto& [c, prm] : heard)
    {
        CHECK (tableSupports (c, prm));
        std::vector<float> o; render ((uint8_t) c, prm, o);
        ++ran;
        if (maxDiff (o) > 1e-4) ++ranHeard; else silent += " " + describeCommand (c, prm);
    }
    std::printf ("commands a table runs, heard on the note: %d / %d%s%s\n", ranHeard, ran, silent.empty() ? "" : "; not heard:", silent.c_str());
    CHECK (ranHeard == ran);
    // the TABLE's command list: HOP first, then only commands a table runs, each under its registry name
    const auto& tl = tableCommandList();
    bool ok = ! tl.empty() && tl[0].cmd == kCmdHop;
    for (const auto& e : tl) ok = ok && tableSupports (e.cmd, e.param) && (e.cmd == kCmdHop || commandName (e.cmd) != "UNUSED");
    std::printf ("tableCommandList: %d entries, all run by a table: %s\n", (int) tl.size(), ok ? "yes" : "NO");
    CHECK (ok);

    // (Test Build 6, D1) NEW TABLE COMMANDS on: every command a table ran before plays exactly as with it off (the lane adds
    // nothing unless a row asks), and an empty column too
    std::vector<float> empty2; render (0, 0, empty2, true);
    int same = 0, both = 0;
    for (const auto& [c, prm] : heard)
    {
        std::vector<float> off, on; render ((uint8_t) c, prm, off, false); render ((uint8_t) c, prm, on, true);
        ++both; if (off == on) ++same;
    }
    std::printf ("NEW TABLE COMMANDS on: the old commands bit-identical to off: %d / %d; empty column: %s\n", same, both, empty2 == empty ? "identical" : "DIFFERENT");
    CHECK (same == both && empty2 == empty);
    // ... and the new ones are heard (a glide or a late row needs a NOTE to go to: row 1's NOTE +7)
    // (the tremolo is 7C8: at full level a tremolo's upper half rests at 64, as the pattern's 7xy does, so it is heard only once
    // it reaches its lower half inside the row; 748 got there only in the next row, and was "heard" only through NEW-048's
    // left-over value - an arpeggio)
    struct NewCase { int c; uint8_t p; int note; const char* what; };
    const NewCase news[] = { { 0x0, 0x37, kTableNoNote, "037 arpeggio" }, { 0x4, 0x48, kTableNoNote, "448 vibrato" }, { 0x7, 0xC8, kTableNoNote, "7C8 tremolo" },
                             { 0xA, 0x04, kTableNoNote, "A04 level down" }, { 0x5, 0x04, kTableNoNote, "504 level down" }, { 0x6, 0x04, kTableNoNote, "604 level down" },
                             { 0x3, 0x10, 7, "310 glide to +7" }, { cmdLetter ('G'), 0x06, 7, "G06 glide to +7" }, { 0xE, 0xD3, 7, "ED3 +7 three ticks late" },
                             { cmdLetter ('X'), 0x3F, kTableNoNote, "X3F again from a random place" } };
    int newHeard = 0;
    std::string quiet;
    for (const auto& n : news)
    {
        CHECK (tableCommandIsNew (n.c, n.p) && tableSupports (n.c, n.p, true) && ! tableSupports (n.c, n.p, false));
        std::vector<float> o, ref;
        render ((uint8_t) n.c, n.p, o, true, n.note);
        render (0, 0, ref, true, n.note);   // (the same row without the command: a glide differs from a jump)
        if (o != ref) ++newHeard; else quiet += std::string (" ") + n.what;
    }
    std::printf ("new table commands heard: %d / %d%s%s\n", newHeard, (int) std::size (news), quiet.empty() ? "" : "; not heard:", quiet.c_str());
    CHECK (newHeard == (int) std::size (news));
    // Kxx: K00 never plays its row (here the +7), KFF always does (bit-identical to the row alone)
    std::vector<float> k0, kff, plain7;
    render (cmdLetter ('K'), 0x00, k0, true, 7); render (cmdLetter ('K'), 0xFF, kff, true, 7); render (0, 0, plain7, true, 7);
    std::printf ("K00 + NOTE +7 is the table without the row: %s; KFF + NOTE +7 is the row alone: %s\n", k0 == empty2 ? "yes" : "NO", kff == plain7 ? "yes" : "NO");
    CHECK (k0 == empty2 && kff == plain7);
    // with the switch off they all stay as they were: nothing (NEW-044)
    int offSame = 0;
    for (const auto& n : news) { std::vector<float> o, ref; render ((uint8_t) n.c, n.p, o, false, n.note); render (0, 0, ref, false, n.note); if (o == ref) ++offSame; }
    std::printf ("with NEW TABLE COMMANDS off, as before Test Build 6: %d / %d unchanged\n", offSame, (int) std::size (news));
    CHECK (offSame == (int) std::size (news));
}

static void testTableAfterOff()
{
    std::printf ("\n== NEW-034: a TABLE after note OFF\n");
    const int lineLen = (int) (48000 * 2.5 / 125 * 6);
    auto mk = [] (Song& s)
    {
        s = makeSong();
        s.blocks[0].clear(); s.blocks[0].lines = 16; s.sequence = { 0 };
        auto& t = s.instruments[0].table;
        t.on = true; t.speed = 0;   // (a row a line)
        t.rows[3].cmd = 0xE; t.rows[3].param = 0x90;   // E90 on row 3
        t.rows[4].cmd = cmdLetter ('R'); t.rows[4].param = 0x30;   // ROLL on row 4
        t.rows[5].cmd = kCmdHop; t.rows[5].param = 0x03;          // back to row 3, for ever
    };
    auto run = [&] (Song& s, int lines, std::vector<float>& L)
    {
        auto pHeap = std::make_unique<Player>(); Player& p = *pHeap; p.setSampleRate (48000); p.setSong (&s); p.options.model = PaulaOptions::Model::Clean;
        p.playBlock (0);
        L.assign ((size_t) lineLen * (size_t) lines, 0.0f); std::vector<float> R (L.size());
        for (int k = 0; k < lines; ++k) p.render (L.data() + (size_t) k * lineLen, R.data() + (size_t) k * lineLen, lineLen);
        for (size_t i = 0; i < L.size(); ++i) L[i] += R[i];   // (both sides: tracks sit left or right)
    };
    // the instrument's own table: track 1 ended by OFF on line 1, track 2 never ended
    {
        auto sHeap = std::make_unique<Song>(); Song& s = *sHeap; mk (s);
        s.blocks[0].at (0, 0) = Cell { 37, 1, 0, 0 };
        s.blocks[0].at (1, 0) = Cell { kNoteOff, 0, 0, 0 };
        std::vector<float> L; run (s, 8, L);
        const double l0 = rmsOf (L, 0, lineLen), l2 = rmsOf (L, lineLen * 2, lineLen * 3), l3 = rmsOf (L, lineLen * 3, lineLen * 8);
        std::printf ("OFF then E90 / ROLL / HOP: rms line 0 %.4f, line 2 %.4f, lines 3-7 %.6f\n", l0, l2, l3);
        CHECK (l0 > 0.01 && l2 < 1e-6 && l3 < 1e-6);
        auto onHeap = std::make_unique<Song>(); Song& on = *onHeap; mk (on);
        on.blocks[0].at (0, 0) = Cell { 37, 1, 0, 0 };
        std::vector<float> L2; run (on, 8, L2);
        const double k3 = rmsOf (L2, lineLen * 3, lineLen * 4);
        std::printf ("no OFF: the E90 row on line 3 plays again, rms %.4f\n", k3);
        CHECK (k3 > 0.25 * l0);   // (a table still retriggers a note that wasn't ended)
    }
    // two voices at once: OFF ends only its own track's note
    {
        auto sHeap = std::make_unique<Song>(); Song& s = *sHeap; mk (s);
        s.blocks[0].at (0, 0) = Cell { 37, 1, 0, 0 };
        s.blocks[0].at (1, 0) = Cell { kNoteOff, 0, 0, 0 };
        s.blocks[0].at (0, 1) = Cell { 37, 1, 0, 0 };
        std::vector<float> L; run (s, 5, L);
        auto soloHeap = std::make_unique<Song>(); Song& solo = *soloHeap; mk (solo); solo.blocks[0].at (0, 1) = Cell { 37, 1, 0, 0 };
        std::vector<float> L1; run (solo, 5, L1);
        const double both = rmsOf (L, lineLen * 2, lineLen * 5), alone = rmsOf (L1, lineLen * 2, lineLen * 5);
        std::printf ("two tracks, OFF on one: lines 2-4 rms %.4f; the other track alone %.4f\n", both, alone);
        CHECK (alone > 0.01 && std::abs (both - alone) < 0.01 * alone);   // (the other track's table still retriggers it)
    }
    // a TABLE BANK table (&01) the same
    {
        auto sHeap = std::make_unique<Song>(); Song& s = *sHeap; mk (s);
        s.tableBank[0].name = "AGAIN"; s.tableBank[0].table = s.instruments[0].table; s.tableBank[0].table.on = false;
        s.instruments[0].table = InstrumentTable {};
        s.blocks[0].at (0, 0) = Cell { 37, 1, kCmdBank, 0x01 };
        s.blocks[0].at (1, 0) = Cell { kNoteOff, 0, 0, 0 };
        std::vector<float> L; run (s, 6, L);
        CHECK (rmsOf (L, 0, lineLen) > 0.01 && rmsOf (L, lineLen * 3, lineLen * 6) < 1e-6);
    }
    // a release (VOL envelope on): the table's other rows still step through it; its E90 doesn't start the note again
    {
        auto sHeap = std::make_unique<Song>(); Song& s = *sHeap; mk (s);
        auto& in = s.instruments[0]; in.volEnv.on = true;
        in.table.rows[2].note = 7;
        s.blocks[0].at (0, 0) = Cell { 37, 1, 0, 0 };
        s.blocks[0].at (1, 0) = Cell { kNoteOff, 0, 0, 0 };
        auto pHeap = std::make_unique<Player>(); Player& p = *pHeap; p.setSampleRate (48000); p.setSong (&s); p.options.model = PaulaOptions::Model::Clean;
        p.playBlock (0);
        std::vector<float> L ((size_t) lineLen), R ((size_t) lineLen);
        for (int k = 0; k < 3; ++k) p.render (L.data(), R.data(), lineLen);
        std::printf ("released note: the table's row 2 still set %d semitones\n", p.tableSemis (0));
        CHECK (p.tableSemis (0) == 7);
    }
    // a live key let go, and the TABLE page's preview let go: the same
    {
        auto sHeap = std::make_unique<Song>(); Song& s = *sHeap; mk (s); s.instruments[0].table.speed = 1;   // (a row a tick: E90 on row 3)
        auto pHeap = std::make_unique<Player>(); Player& p = *pHeap; p.setSampleRate (48000); p.setSong (&s); p.options.model = PaulaOptions::Model::Clean;
        const int tick = (int) (48000 * 2.5 / 125);
        std::vector<float> L ((size_t) tick * 8), R (L.size());
        p.jamNoteOn (37, 0);
        p.render (L.data(), R.data(), tick);
        p.jamNoteOff (37);
        p.render (L.data(), R.data(), tick * 8);
        const double liveAfter = rmsOf (L, tick * 2, tick * 8);
        p.previewTable (0, 37);
        p.render (L.data(), R.data(), tick);
        p.stopTablePreview();
        p.render (L.data(), R.data(), tick * 8);
        const double prevAfter = rmsOf (L, tick * 2, tick * 8);
        std::printf ("live key let go: rms after %.6f; preview let go: rms after %.6f\n", liveAfter, prevAfter);
        CHECK (liveAfter < 1e-6 && prevAfter < 1e-6);
    }
}


static void testDoubleHalve()
{
    Block b; b.lines = 4;
    for (int l = 0; l < 4; ++l) b.at (l, 0) = Cell { (uint8_t) (37 + l), 1, 0xC, (uint8_t) (l * 8), cmdLetter ('L'), (uint8_t) l };
    CHECK (doubleBlockLength (b));
    CHECK (b.lines == 8);
    bool same = true;
    for (int l = 0; l < 4; ++l)
    {
        const auto& a = b.at (l, 0); const auto& c = b.at (l + 4, 0);
        same = same && a.note == c.note && a.instr == c.instr && a.cmd == c.cmd && a.param == c.param && a.cmd2 == c.cmd2 && a.param2 == c.param2;
    }
    CHECK (same);
    CHECK (b.at (0, 0).note == 37 && b.at (3, 0).note == 40);   // first half untouched
    bool differed = true;
    Block h = b;
    CHECK (halveBlockLength (h, differed) && ! differed && h.lines == 4 && h.at (5, 0).note == 0);
    b.at (6, 0).note = 60;
    CHECK (halveBlockLength (b, differed) && differed && b.lines == 4);
    Block big; big.lines = 200;
    CHECK (! doubleBlockLength (big) && big.lines == 200);
    Block one; one.lines = 1;
    CHECK (! halveBlockLength (one, differed));
    Block full; full.lines = 128;
    CHECK (doubleBlockLength (full) && full.lines == 256);
}

static void testLineLoop()
{
    auto sHeap = std::make_unique<Song> (oneShot (square (100, 4800))); Song& s = *sHeap;
    auto& b = s.blocks[0]; b.lines = 16;
    b.at (0, 0) = { 37, 1, 0, 0 };
    b.at (6, 1) = { 0, 0, 0xD, 0x00 };    // a pattern break inside the loop is ignored
    auto pHeap = std::make_unique<Player>(); Player& p = *pHeap; p.setSampleRate (48000); p.setSong (&s);
    p.setLineLoop (0, 4, 7);
    p.playBlock (0, 4);
    std::vector<float> L (960), R (960);
    int minLine = 99, maxLine = -1;
    for (int k = 0; k < 6 * 40; ++k)   // ~40 lines
    {
        p.render (L.data(), R.data(), 960);
        minLine = std::min (minLine, p.uiLine.load()); maxLine = std::max (maxLine, p.uiLine.load());
    }
    std::printf ("line loop 4-7: lines seen %d..%d\n", minLine, maxLine);
    CHECK (minLine == 4 && maxLine == 7);
    // without the loop the break moves on
    p.setLineLoop (-1, 0, 0);
    p.playBlock (0, 4);
    bool left = false;
    for (int k = 0; k < 6 * 10; ++k) { p.render (L.data(), R.data(), 960); left = left || p.uiLine.load() < 4 || p.uiLine.load() > 7; }
    CHECK (left);
    // a loop on another block doesn't affect this one
    s.blocks.push_back (Block{});
    p.setLineLoop (1, 0, 3);
    p.playBlock (0, 0);
    int maxL = 0;
    for (int k = 0; k < 6 * 12; ++k) { p.render (L.data(), R.data(), 960); maxL = std::max (maxL, p.uiLine.load()); }
    CHECK (maxL > 3);
}

static void testPingPong()
{
    // a rising ramp: a forward loop jumps back down, ping-pong turns round smoothly
    std::vector<int16_t> ramp (64);
    for (int i = 0; i < 64; ++i) ramp[(size_t) i] = (int16_t) (i * 400);
    for (bool ping : { false, true })
    {
        auto sHeap = std::make_unique<Song> (oneShot (ramp)); Song& s = *sHeap;
        s.instruments[0].rate = 48000;   // one sample per output sample on C-3
        s.instruments[0].pingPong = ping;
        s.blocks[0].at (0, 0) = { 37, 1, 0, 0 };
        for (bool zoh : { false, true })
        {
            auto pHeap = std::make_unique<Player>(); Player& p = *pHeap; p.setSampleRate (48000); p.setSong (&s);
            p.options.model = PaulaOptions::Model::Clean; p.options.zeroOrderHold = zoh; p.options.eightBit = false; p.options.stereoSep = 0.0f;
            p.playBlock (0);
            std::vector<float> L (2000), R (2000);
            p.render (L.data(), R.data(), 2000);
            float maxStep = 0; int turns = 0, lastDir = 0;
            for (int i = 200; i < 1999; ++i)
            {
                const float d = L[(size_t) i + 1] - L[(size_t) i];
                maxStep = std::max (maxStep, std::abs (d));
                const int dir = d > 1e-6f ? 1 : d < -1e-6f ? -1 : 0;   // (stepped playback repeats a sample at each turn)
                if (dir != 0) { if (lastDir != 0 && dir != lastDir) ++turns; lastDir = dir; }
            }
            std::printf ("ping-pong %d (stepped %d): biggest step %.3f, turns %d\n", (int) ping, (int) zoh, maxStep, turns);
            if (ping) { CHECK (maxStep < 0.05f); CHECK (turns >= 20); }
            else CHECK (maxStep > 0.2f);
        }
    }
}

static void testSlices()
{
    // four flat slices, each louder than the one before
    std::vector<int16_t> d (4000);
    for (int i = 0; i < 4000; ++i) d[(size_t) i] = (int16_t) ((i / 1000 + 1) * 4000);
    auto sHeap = std::make_unique<Song> (oneShot (d, false)); Song& s = *sHeap;
    auto& in = s.instruments[0];
    in.rate = 48000;
    in.slices = { 0, 1000, 2000, 3000 };
    int a = 0, b = 0;
    CHECK (in.sliceRange (3, a, b) && a == 3000 && b == 4000);
    CHECK (! in.sliceRange (4, a, b));
    auto level = [&] (Cell c)
    {
        s.blocks[0].clear();
        s.blocks[0].at (0, 0) = c;
        auto v = renderTrack (s, 3000);
        const int on = firstSound (v);
        if (on < 0) return std::pair<double, int> { 0.0, 0 };
        int len = 0; for (int i = on; i < 3000; ++i) if (std::abs (v[(size_t) i]) > 1e-4f) ++len;
        return std::pair<double, int> { rmsOf (v, on + 10, on + 500), len };
    };
    // slice to keys: D-3 = slice 3
    in.sliceKeys = true;
    const auto s1 = level ({ 37, 1, 0, 0 }), s3 = level ({ 39, 1, 0, 0 }), s5 = level ({ 41, 1, 0, 0 });
    std::printf ("slice keys: slice 1 level %.3f len %d, slice 3 level %.3f len %d, slice 5 %.3f\n", s1.first, s1.second, s3.first, s3.second, s5.first);
    CHECK (std::abs (s3.first / s1.first - 3.0) < 0.1);
    CHECK (std::abs (s1.second - 1000) <= 20);   // stops at the end of the slice
    // (v0.73) no slice 5: it wraps round to slice 1 - and below C-3 too (B-2 = the last slice): any note plays
    const auto sb = level ({ 36, 1, 0, 0 }), sc2 = level ({ 25, 1, 0, 0 });
    std::printf ("wrapped: E-3 (5th) level %.3f, B-2 %.3f, C-2 %.3f\n", s5.first, sb.first, sc2.first);
    CHECK (std::abs (s5.first / s1.first - 1.0) < 0.1);
    CHECK (std::abs (sb.first / s1.first - 4.0) < 0.15);
    CHECK (std::abs (sc2.first / s1.first - 1.0) < 0.1);
    // Sxx uses the slice points (S01 = slice 2)
    in.sliceKeys = false;
    const auto sx = level ({ 37, 1, cmdLetter ('S'), 0x01 });
    CHECK (std::abs (sx.first / s1.first - 2.0) < 0.1 && std::abs (sx.second - 1000) <= 20);
    // (v0.98) PLAY THRU: S01 starts at slice 2 and plays on to the end (3000 samples, not 1000) - SLICE TO KEYS too
    in.sliceThru = true;
    const auto thru = level ({ 37, 1, cmdLetter ('S'), 0x01 });
    in.sliceKeys = true;
    const auto thruKey = level ({ 39, 1, 0, 0 });   // D-3: slice 3, on to the end (2000)
    in.sliceKeys = false;
    in.sliceThru = false;
    std::printf ("PLAY THRU: S01 level %.3f len %d; D-3 len %d\n", thru.first, thru.second, thruKey.second);
    CHECK (std::abs (thru.first / s1.first - 2.0) < 0.1 && thru.second >= 2900 && std::abs (thruKey.second - 2000) <= 25);
    // without slice points S still divides into 16
    in.slices.clear();
    const auto s16 = level ({ 37, 1, cmdLetter ('S'), 0x00 });
    CHECK (std::abs (s16.second - 250) <= 10);
    // (v0.97) SXX PARTS: 64 parts are a quarter as long; S40 goes round to S00; anything else counts as 16
    in.sxxParts = 64;
    const auto s64 = level ({ 37, 1, cmdLetter ('S'), 0x00 }), s64b = level ({ 37, 1, cmdLetter ('S'), 0x21 }), s64w = level ({ 37, 1, cmdLetter ('S'), 0x40 });
    std::printf ("SXX PARTS 64: S00 len %d, S21 len %d level %.3f, S40 len %d level %.3f (S00 %.3f)\n", s64.second, s64b.second, s64b.first, s64w.second, s64w.first, s64.first);
    CHECK (std::abs (s64.second - 62) <= 6 && std::abs (s64b.second - 62) <= 6 && std::abs (s64w.first - s64.first) < 1e-3);
    in.sxxParts = 20; CHECK (in.sxxPartCount() == 16);
    in.sxxParts = 16;
    // keyboard / MIDI notes follow slice to keys too
    in.slices = { 0, 1000, 2000, 3000 }; in.sliceKeys = true;
    {
        auto pHeap = std::make_unique<Player>(); Player& p = *pHeap; p.setSampleRate (48000); p.setSong (&s);
        p.options.model = PaulaOptions::Model::Clean; p.options.zeroOrderHold = false; p.options.eightBit = false; p.options.stereoSep = 0.0f;
        p.jamNoteOn (40, 0);   // D#3 = slice 4
        std::vector<float> L (3000), R (3000);
        p.render (L.data(), R.data(), 3000);
        for (int i = 0; i < 3000; ++i) L[(size_t) i] += R[(size_t) i];
        int len = 0; for (float x : L) if (std::abs (x) > 1e-4f) ++len;
        std::printf ("jam slice 4: len %d\n", len);
        CHECK (std::abs (len - 1000) <= 20);
    }
    // (v0.73) a jam note below C-3 still plays a slice, and HOLD KEYS keeps a note on after its key comes up
    {
        auto pHeap = std::make_unique<Player>(); Player& p = *pHeap; p.setSampleRate (48000); p.setSong (&s);
        p.options.model = PaulaOptions::Model::Clean; p.options.zeroOrderHold = false; p.options.eightBit = false; p.options.stereoSep = 0.0f;
        p.jamNoteOn (13, 0);   // C-1
        std::vector<float> L (3000), R (3000);
        p.render (L.data(), R.data(), 3000);
        int len = 0; for (float x : L) if (std::abs (x) > 1e-4f) ++len;
        std::printf ("jam C-1 (wrapped to slice 1): len %d\n", len);
        CHECK (std::abs (len - 1000) <= 20);
    }
    {
        auto lsHeap = std::make_unique<Song> (oneShot (square (100, 48000))); Song& ls = *lsHeap;
        ls.instruments[0].rate = 48000;
        auto pHeap = std::make_unique<Player>(); Player& p = *pHeap; p.setSampleRate (48000); p.setSong (&ls);
        p.options.model = PaulaOptions::Model::Clean; p.options.zeroOrderHold = false; p.options.eightBit = false; p.options.stereoSep = 0.0f;
        auto loud = [&] { std::vector<float> L (4800), R (4800); p.render (L.data(), R.data(), 4800); float m = 0; for (size_t i = 2400; i < L.size(); ++i) m = std::max (m, std::abs (L[i]) + std::abs (R[i])); return m; };
        p.jamNoteOn (37, 0); loud(); p.jamNoteOff (37);
        const float plain = loud(); loud();
        p.setHoldKeys (true);
        p.jamNoteOn (37, 0); loud(); p.jamNoteOff (37);
        const float held = loud();
        p.jamNoteOn (37, 0);   // (again: lets it go)
        loud(); const float gone = loud();
        p.jamNoteOn (37, 0); loud(); p.setHoldKeys (false);
        loud(); const float off = loud();
        std::printf ("HOLD KEYS: after key up %.3f (without HOLD %.3f), played again %.3f, HOLD switched off %.3f\n", held, plain, gone, off);
        CHECK (plain < 0.001f && held > 0.05f && gone < 0.001f && off < 0.001f);
    }
    // finding hits
    {
        const int sr = 44100;
        std::vector<int16_t> hits ((size_t) sr * 2), none;
        std::mt19937 rng (3);
        const int at[] = { 0, 11025, 22050, 33075, 52000, 70000 };
        for (int h : at)
            for (int i = 0; i < 6000; ++i)
                hits[(size_t) (h + i)] = (int16_t) (((int) (rng() % 30000) - 15000) * std::exp (-i / 1200.0));
        auto found = detectSlices (hits, none, sr, 0.5f);
        std::printf ("detect: %d slices:", (int) found.size());
        for (int f : found) std::printf (" %d", f);
        std::printf ("\n");
        CHECK (found.size() == 6);
        for (size_t k = 0; k < std::min (found.size(), (size_t) 6); ++k) CHECK (std::abs (found[k] - at[k]) < 300);
        CHECK (evenSlices (1000, 4) == std::vector<int> ({ 0, 250, 500, 750 }));
        std::vector<int> t { 900, -5, 300, 300, 1200, 0 };
        tidySlices (t, 1000);
        CHECK (t == std::vector<int> ({ 0, 300, 900 }));
    }
}

static void testNoteTranspose()
{
    auto sHeap = std::make_unique<Song> (oneShot (square (100, 4800))); Song& s = *sHeap;
    s.instruments[0].rate = 48000;   // C-3 plays the square at 480 Hz
    s.blocks[0].at (0, 0) = { 37, 1, 0, 0 };
    const double base = crossingsHz (renderTrack (s, 9600), 1000, 9000, 48000);
    s.blocks[0].at (0, 0) = { 37, 1, cmdLetter ('I'), 0x8C };
    const double up = crossingsHz (renderTrack (s, 9600), 1000, 9000, 48000);
    s.blocks[0].at (0, 0) = { 37, 1, cmdLetter ('I'), 0x7B };
    const double down = crossingsHz (renderTrack (s, 9600), 1000, 9000, 48000);
    std::printf ("I command: %.1f Hz, I8C %.1f Hz (x2), I7B %.1f Hz (-5 st)\n", base, up, down);
    CHECK (std::abs (base - 480) < 10);
    CHECK (std::abs (up / base - 2.0) < 0.03);
    CHECK (std::abs (down / base - std::pow (2.0, -5 / 12.0)) < 0.03);
    CHECK (describeCommand (cmdLetter ('I'), 0x8C).find ("+12") != std::string::npos);
}

static void testInstrumentLevel()
{
    // the instrument's VOL turns everything down, Cxx still sets each note's volume
    std::vector<int16_t> dc (480, 16000);
    auto level = [&] (int instrVol, int cParam)
    {
        auto sHeap = std::make_unique<Song> (oneShot (dc)); Song& s = *sHeap;
        s.instruments[0].volume = instrVol;
        s.blocks[0].at (0, 0) = { 37, 1, (uint8_t) (cParam >= 0 ? 0xC : 0), (uint8_t) std::max (0, cParam) };
        auto v = renderTrack (s, 2000);
        return rmsOf (v, 500, 2000);
    };
    const double full = level (64, -1), half = level (32, -1), c20 = level (64, 0x20), c20half = level (32, 0x20);
    std::printf ("instrument level: full %.3f, VOL 32 %.3f, C20 %.3f, C20 at VOL 32 %.3f\n", full, half, c20, c20half);
    CHECK (std::abs (half / full - 0.5) < 0.02);
    CHECK (std::abs (c20 / full - 0.5) < 0.02);
    CHECK (std::abs (c20half / full - 0.25) < 0.02);
    // MOD export writes C commands as they sound (C20 at VOL 32 = C10 in ProTracker)
    auto sHeap = std::make_unique<Song> (oneShot (dc)); Song& s = *sHeap;
    s.instruments[0].volume = 32;
    s.blocks[0].at (0, 0) = { 37, 1, 0xC, 0x20 };
    std::vector<uint8_t> bytes;
    CHECK (saveMOD (s, bytes).ok);
    auto tHeap = std::make_unique<Song>(); Song& t = *tHeap;
    CHECK (loadModule (bytes, t).ok);
    std::printf ("exported C20 at VOL 32 -> C%02X\n", t.blocks[0].at (0, 0).param);
    CHECK (t.blocks[0].at (0, 0).cmd == 0xC && t.blocks[0].at (0, 0).param == 0x10);
}

static void testBlockSwitchAndSections()
{
    // block play: switching block keeps the line and doesn't restart
    auto sHeap = std::make_unique<Song> (oneShot (square (100, 4800))); Song& s = *sHeap;
    s.blocks.assign (2, Block{});
    s.blocks[1].lines = 32;
    s.sequence = { 0, 1 };
    auto pHeap = std::make_unique<Player>(); Player& p = *pHeap; p.setSampleRate (48000); p.setSong (&s);
    std::vector<float> L (5760), R (5760);   // one line
    p.playBlock (0);
    for (int k = 0; k < 10; ++k) p.render (L.data(), R.data(), 5760);
    const int before = p.uiLine.load();
    CHECK (p.switchBlock (1));
    CHECK (p.uiBlock.load() == 1 && p.uiLine.load() == before);
    p.render (L.data(), R.data(), 5760);
    std::printf ("switch block at line %d -> block %d line %d\n", before, p.uiBlock.load(), p.uiLine.load());
    CHECK (p.uiBlock.load() == 1 && p.uiLine.load() == before + 1);
    CHECK (! p.switchBlock (1));                  // already there
    // a line past the end of a shorter block wraps
    p.playBlock (0, 40); CHECK (p.switchBlock (1) && p.uiLine.load() == 8);
    p.playSong (0); CHECK (! p.switchBlock (0));  // only in block play

    // (v0.79) GO TO A BLOCK in time: block 0 (64 lines) plays to its end, then block 1 from its top
    {
        p.playBlock (0);
        for (int k = 0; k < 10; ++k) p.render (L.data(), R.data(), 5760);
        CHECK (p.cueBlock (1) && p.queuedBlock() == 1);
        for (int k = 0; k < 40; ++k) p.render (L.data(), R.data(), 5760);
        const bool stillOld = p.uiBlock.load() == 0 && p.uiLine.load() >= 49;
        int lines = 0;
        while (p.uiBlock.load() == 0 && lines < 64) { p.render (L.data(), R.data(), 5760); ++lines; }
        std::printf ("cued block 1: block 0 played on %d more lines, then block %d line %d\n", 50 + lines, p.uiBlock.load(), p.uiLine.load());
        CHECK (stillOld && p.uiBlock.load() == 1 && p.uiLine.load() <= 1 && 50 + lines >= 63 && p.queuedBlock() < 0);
        // the block playing: the waiting one is called off
        CHECK (p.cueBlock (0) && p.queuedBlock() == 0);
        CHECK (p.cueBlock (1) && p.queuedBlock() < 0);
        // the song: on its block, it just stays there (block play, nothing restarts)
        p.playSong (0);
        for (int k = 0; k < 5; ++k) p.render (L.data(), R.data(), 5760);
        const int ln = p.uiLine.load();
        CHECK (p.cueBlock (0) && p.getMode() == Player::Mode::Block && p.uiLine.load() == ln);
        p.stop(); CHECK (! p.cueBlock (1));
    }

    // sections
    auto tHeap = std::make_unique<Song>(); Song& t = *tHeap;
    t.blocks.assign (1, Block{}); t.blocks[0].lines = 4;
    t.sequence = { 0, 0, 0, 0, 0, 0, 0, 0 };
    t.sections = { { 2, "DROP" }, { 5, "BREAK" } };
    int a = 0, b = 0;
    sectionRange (t, 3, a, b); CHECK (a == 2 && b == 4);
    sectionRange (t, 0, a, b); CHECK (a == 0 && b == 1);
    sectionRange (t, 7, a, b); CHECK (a == 5 && b == 7);
    CHECK (sectionAt (t.sections, 5) == 1 && sectionAt (t.sections, 4) == -1);
    auto x = t.sections;
    sectionsInserted (x, 3, 2, 10); CHECK (x[0].pos == 2 && x[1].pos == 7);
    x = t.sections; sectionsInserted (x, 2, 1, 9); CHECK (x[0].pos == 3);   // inserted before the divider
    x = t.sections; sectionsRemoved (x, 1, 2, 6); CHECK (x.size() == 2 && x[0].pos == 1 && x[1].pos == 3);
    x = t.sections; sectionsRemoved (x, 2, 3, 5); CHECK (x.size() == 1 && x[0].pos == 2 && x[0].name == "BREAK");
    x = { { 9, "GONE" }, { 1, "B" }, { 1, "C" } }; tidySections (x, 8); CHECK (x.size() == 1 && x[0].name == "C");

    // section loop: song play goes round positions 2..4
    {
        auto qHeap = std::make_unique<Player>(); Player& q = *qHeap; q.setSampleRate (48000); q.setSong (&t);
        q.setSongLoop (2, 4);
        q.playSong (0);
        std::vector<int> seen;
        for (int k = 0; k < 4 * 14; ++k) { q.render (L.data(), R.data(), 5760); if (seen.empty() || seen.back() != q.uiSeqPos.load()) seen.push_back (q.uiSeqPos.load()); }
        std::printf ("section loop 2-4 from 0:");
        for (int v : seen) std::printf (" %d", v);
        std::printf ("\n");
        CHECK ((std::vector<int> (seen.begin(), seen.begin() + 8) == std::vector<int> { 0, 2, 3, 4, 2, 3, 4, 2 }));   // outside the loop: goes there after this block
        // switching the loop to another section while inside one: goes there at the end of the block
        q.setSongLoop (5, 7);
        int at = q.uiSeqPos.load(), next = -1;
        for (int k = 0; k < 8 && next < 0; ++k) { q.render (L.data(), R.data(), 5760); if (q.uiSeqPos.load() != at) next = q.uiSeqPos.load(); }
        CHECK (next == 5);
    }
}

// ---------------------------------------------------------------- v0.8 mixer
static std::vector<float> renderMix (Song& s, int n, bool force, PaulaOptions::Model model = PaulaOptions::Model::Clean, std::vector<float>* right = nullptr)
{
    auto pHeap = std::make_unique<Player>(); Player& p = *pHeap; p.setSampleRate (48000); p.setSong (&s);
    p.options.model = model; p.options.stereoSep = 0.2f;
    p.forceMixPath = force;
    p.mixer().syncEffectsNow (s.mixer);
    p.playBlock (0);
    std::vector<float> L ((size_t) n), R ((size_t) n);
    p.render (L.data(), R.data(), n);
    if (right) *right = R;
    return L;
}

static void testMixer()
{
    // a flat mixer sounds exactly like no mixer (4 and 8 tracks, A500, stereo panning)
    for (int tracks : { 4, 8 })
    {
        auto sHeap = std::make_unique<Song> (makeSong()); Song& s = *sHeap;
        s.numTracks = tracks;
        std::vector<float> ra, rb;
        auto a = renderMix (s, 48000, false, PaulaOptions::Model::A500, &ra);
        auto b = renderMix (s, 48000, true, PaulaOptions::Model::A500, &rb);
        double maxDiff = 0;
        for (size_t i = 0; i < a.size(); ++i) maxDiff = std::max ({ maxDiff, (double) std::abs (a[i] - b[i]), (double) std::abs (ra[i] - rb[i]) });
        std::printf ("flat mixer, %d tracks: biggest difference %.2e\n", tracks, maxDiff);
        CHECK (maxDiff < (tracks == 8 ? 0.02 : 1e-5));   // (8-track CRUNCH squashes each track instead of each pair)
    }
    {
        MixerSettings m;
        CHECK (m.isFlat());
        m.ch[2].send[0] = 0.1f; CHECK (! m.isFlat());
        m = MixerSettings {}; m.ch[0].eq.add (1000.0f, 3.0f); CHECK (! m.isFlat());
        m = MixerSettings {}; initFxSlot (m.ch[1].inserts[2], FxType::Delay); CHECK (! m.isFlat());
        m.ch[1].inserts[2].bypass = true; CHECK (m.isFlat());
        CHECK (m.ret[0].inserts[0].type == FxType::Reverb && m.ret[1].inserts[0].type == FxType::Delay);
    }

    // one quiet square on track 1; the fader, sends and returns act on it
    auto quiet = [] { auto sHeap = std::make_unique<Song> (oneShot (square (100, 4800))); Song& s = *sHeap; s.instruments[0].volume = 16; s.blocks[0].at (0, 0) = { 37, 1, 0, 0 }; return s; };
    {
        auto sHeap = std::make_unique<Song> (quiet()); Song& s = *sHeap;
        const double base = rmsOf (renderMix (s, 9600, true), 2000, 9600);
        s.mixer.ch[0].volumeDb = -6.0206f;
        const double half = rmsOf (renderMix (s, 9600, true), 2000, 9600);
        s.mixer.ch[0].volumeDb = -60.0f;
        const double off = rmsOf (renderMix (s, 9600, true), 2000, 9600);
        std::printf ("fader: 0 dB %.4f, -6 dB %.4f, off %.6f\n", base, half, off);
        CHECK (std::abs (half / base - 0.5) < 0.01 && off < 1e-6);
        // post-fader send into a return with no effects adds a copy; pre-fader send works with the fader down
        s.mixer.ch[0].volumeDb = 0.0f;
        for (auto& r : s.mixer.ret) for (auto& sl : r.inserts) sl = FxSlot {};
        s.mixer.ch[0].send[0] = 0.5f;
        const double withSend = rmsOf (renderMix (s, 9600, true), 2000, 9600);
        s.mixer.ch[0].volumeDb = -60.0f; s.mixer.ch[0].sendPre[0] = true;
        const double preOnly = rmsOf (renderMix (s, 9600, true), 2000, 9600);
        s.mixer.ret[0].mute = true;
        const double muted = rmsOf (renderMix (s, 9600, true), 2000, 9600);
        std::printf ("send: post 50%% %.4f (x%.2f), pre-fader only %.4f (x%.2f), return muted %.6f\n", withSend, withSend / base, preOnly, preOnly / base, muted);
        CHECK (std::abs (withSend / base - 1.5) < 0.02 && std::abs (preOnly / base - 0.5) < 0.02 && muted < 1e-6);
    }
    // EQ curve and processing
    {
        ChannelEq eq;
        eq.band[0] = { true, true, EqType::Bell, 1000.0f, 12.0f, 1.0f };
        eq.band[3] = { true, true, EqType::LowShelf, 120.0f, -6.0f, 0.7f };
        eq.band[5] = { true, true, EqType::HighPass, 40.0f, 0.0f, 0.7f };
        const double at1k = ChannelEqProcessor::responseDb (eq, 1000, 48000), at30 = ChannelEqProcessor::responseDb (eq, 25, 48000),
                     at10k = ChannelEqProcessor::responseDb (eq, 10000, 48000), at80 = ChannelEqProcessor::responseDb (eq, 80, 48000);
        std::printf ("EQ: 1k %.1f dB, 80 Hz %.1f dB, 25 Hz %.1f dB, 10k %.1f dB\n", at1k, at80, at30, at10k);
        CHECK (std::abs (at1k - 12.0) < 0.5 && at80 < -3.5 && at30 < -10 && std::abs (at10k) < 0.5);
        ChannelEqProcessor proc; proc.prepare (48000);
        std::vector<float> L (9600), R (9600);
        for (int i = 0; i < 9600; ++i) L[(size_t) i] = R[(size_t) i] = 0.1f * (float) std::sin (2 * 3.14159265358979 * 1000 * i / 48000.0);
        proc.process (L.data(), R.data(), 9600, eq);
        double e = 0; for (int i = 4800; i < 9600; ++i) e += L[(size_t) i] * L[(size_t) i];
        const double g = std::sqrt (e / 4800) / (0.1 / std::sqrt (2.0));
        std::printf ("EQ on a 1 kHz tone: x%.2f (expect ~3.98)\n", g);
        CHECK (std::abs (g - 3.98) < 0.2);
    }
    // each effect does something sensible
    {
        auto run = [] (FxType t, std::vector<float> in, std::function<void (FxSlot&)> set)
        {
            FxSlot sl; initFxSlot (sl, t); set (sl);
            auto fx = makeEffect (t); fx->prepare (48000);
            std::vector<float> R = in;
            for (int i = 0; i < (int) in.size(); i += 512)
                fx->process (in.data() + i, R.data() + i, std::min (512, (int) in.size() - i), sl.p, 120.0);
            return in;
        };
        std::vector<float> sine5k (24000), imp (48000, 0.0f), loud (24000);
        for (int i = 0; i < 24000; ++i) { sine5k[(size_t) i] = 0.5f * (float) std::sin (2 * 3.14159265358979 * 5000 * i / 48000.0); loud[(size_t) i] = 0.9f * (float) std::sin (2 * 3.14159265358979 * 200 * i / 48000.0); }
        imp[0] = 1.0f;
        const double r5k = rmsOf (sine5k, 4800, 24000);
        const double lp = rmsOf (run (FxType::Filter, sine5k, [] (FxSlot& s) { s.p[0] = 0; s.p[1] = 0.4f; }), 4800, 24000);   // ~316 Hz low-pass
        const double hp = rmsOf (run (FxType::Filter, sine5k, [] (FxSlot& s) { s.p[0] = 1; s.p[1] = 0.4f; }), 4800, 24000);
        std::printf ("filter: 5 kHz through LP 316 Hz x%.3f, HP x%.3f\n", lp / r5k, hp / r5k);
        CHECK (lp / r5k < 0.05 && std::abs (hp / r5k - 1.0) < 0.1);
        auto crushed = run (FxType::Drive, sine5k, [] (FxSlot& s) { s.p[0] = 0; s.p[1] = 0; });   // 2 bits
        std::set<float> levels (crushed.begin() + 100, crushed.end());
        std::printf ("drive at 2 bits: %d distinct levels\n", (int) levels.size());
        CHECK (levels.size() <= 5);
        const double comp = rmsOf (run (FxType::Compressor, loud, [] (FxSlot& s) { s.p[0] = 0.5f; s.p[1] = 1.0f; s.p[4] = 0; }), 4800, 24000);
        std::printf ("compressor -24 dB 20:1: loud tone x%.3f\n", comp / rmsOf (loud, 4800, 24000));
        CHECK (comp / rmsOf (loud, 4800, 24000) < 0.25);
        auto echo = run (FxType::Delay, imp, [] (FxSlot& s) { s.p[0] = (float) (std::log (100.0) / std::log (2000.0)); s.p[1] = 0; s.p[2] = 0; s.p[3] = 1; s.p[5] = 1; });
        int at = (int) (std::max_element (echo.begin() + 10, echo.end()) - echo.begin());
        std::printf ("delay 100 ms: echo at sample %d (expect 4800)\n", at);
        CHECK (std::abs (at - 4800) <= 3);
        auto synced = run (FxType::Delay, imp, [] (FxSlot& s) { s.p[0] = 0.5f; s.p[1] = 1; s.p[2] = 0; s.p[3] = 1; s.p[5] = 1; });   // 1/8 at 120 = 250 ms
        at = (int) (std::max_element (synced.begin() + 10, synced.end()) - synced.begin());
        std::printf ("delay 1/8 at 120 BPM: echo at sample %d (expect 12000)\n", at);
        CHECK (std::abs (at - 12000) <= 3);
        auto verb = run (FxType::Reverb, imp, [] (FxSlot& s) { s.p[4] = 1; });
        const double tail = rmsOf (verb, 9600, 24000);
        std::printf ("reverb tail rms %.5f\n", tail);
        CHECK (tail > 1e-4);
        auto ch = run (FxType::Chorus, sine5k, [] (FxSlot&) {});
        bool finite = true; double diff = 0;
        for (size_t i = 0; i < ch.size(); ++i) { finite &= std::isfinite (ch[i]); diff += std::abs (ch[i] - sine5k[i]); }
        CHECK (finite && diff > 10.0);
        for (int t = 1; t < (int) FxType::Count; ++t)
            for (int k = 0; k < (int) fxParams ((FxType) t).size(); ++k)
            {
                FxSlot sl; initFxSlot (sl, (FxType) t);
                CHECK (! fxParamText ((FxType) t, k, sl.p).empty());
            }
    }
    // an instrument's own inserts: before the strip of the track that played its latest note
    {
        auto sHeap = std::make_unique<Song> (quiet()); Song& s = *sHeap;
        s.blocks[0].at (0, 0) = Cell {};
        s.blocks[0].at (0, 2) = { 37, 1, 0, 0 };            // instrument 01 on track 3
        const double base = rmsOf (renderMix (s, 9600, true), 2000, 9600);
        initFxSlot (s.mixer.inst[0][0], FxType::Drive);
        s.mixer.inst[0][0].p[0] = 1.0f;                      // a lot of drive
        CHECK (! s.mixer.isFlat() && s.mixer.instrumentChain (0) && ! s.mixer.instrumentChain (1));
        CHECK (&s.mixer.slot (instrumentSlot (0, 0)) == &s.mixer.inst[0][0] && isInstrumentSlot (instrumentSlot (62, 2)) && ! isInstrumentSlot (masterSlot (2)));
        const double driven = rmsOf (renderMix (s, 9600, true), 2000, 9600);
        // its sound goes to track 3's strip: track 3 down -> silent; track 1 down -> still there
        s.mixer.ch[2].volumeDb = -60.0f;
        const double t3off = rmsOf (renderMix (s, 9600, true), 2000, 9600);
        s.mixer.ch[2].volumeDb = 0.0f; s.mixer.ch[0].volumeDb = -60.0f;
        const double t1off = rmsOf (renderMix (s, 9600, true), 2000, 9600);
        // bypassed: as without it
        s.mixer.ch[0].volumeDb = 0.0f; s.mixer.inst[0][0].bypass = true;
        const double bypassed = rmsOf (renderMix (s, 9600, true), 2000, 9600);
        std::printf ("instrument inserts: plain %.4f, driven %.4f, track 3 down %.6f, track 1 down %.4f, bypassed %.4f\n", base, driven, t3off, t1off, bypassed);
        CHECK (driven > base * 1.3 && t3off < 1e-6 && std::abs (t1off - driven) < driven * 0.02 && std::abs (bypassed - base) < base * 0.02);
        // a delay on the instrument rings on after the note, through the track
        s.mixer.inst[0][0] = FxSlot {};
        initFxSlot (s.mixer.inst[0][1], FxType::Delay);
        s.mixer.inst[0][1].p[1] = 0; s.mixer.inst[0][1].p[0] = (float) (std::log (100.0) / std::log (2000.0)); s.mixer.inst[0][1].p[2] = 0.5f;
        s.instruments[0].loopLength = 0; s.instruments[0].data.resize (480);
        const double echo = rmsOf (renderMix (s, 24000, false), 4700, 5200);
        std::printf ("instrument delay: echo rms %.5f\n", echo);
        CHECK (echo > 1e-3);
    }
    // a song with a delay insert keeps sounding after the note stops; the mixer runs through the Player
    {
        auto sHeap = std::make_unique<Song> (quiet()); Song& s = *sHeap;
        s.instruments[0].loopLength = 0; s.instruments[0].data.resize (480);
        initFxSlot (s.mixer.ch[0].inserts[0], FxType::Delay);
        s.mixer.ch[0].inserts[0].p[1] = 0; s.mixer.ch[0].inserts[0].p[0] = (float) (std::log (100.0) / std::log (2000.0));
        s.mixer.ch[0].inserts[0].p[2] = 0.5f;
        auto v = renderMix (s, 24000, false);
        const double after = rmsOf (v, 4700, 5200);   // the first echo, well after the 10 ms note
        std::printf ("song with a delay insert: echo rms %.5f\n", after);
        CHECK (after > 1e-3);
    }
}

static void testAkaiModels()
{
    PaulaOptions o;
    o.model = PaulaOptions::Model::S950;
    CHECK (o.stepped() && o.dropBits() == 4 && ! o.crunches());
    o.model = PaulaOptions::Model::S1000;
    CHECK (! o.stepped() && o.dropBits() == 0);
    o.model = PaulaOptions::Model::A500; o.eightBit = true;
    CHECK (o.dropBits() == 8);

    auto play = [] (PaulaOptions::Model m, std::vector<int16_t> data, double rate)
    {
        auto sHeap = std::make_unique<Song> (oneShot (std::move (data))); Song& s = *sHeap;
        s.instruments[0].rate = rate;
        s.blocks[0].at (0, 0) = { 37, 1, 0, 0 };
        auto pHeap = std::make_unique<Player>(); Player& p = *pHeap; p.setSampleRate (48000); p.setSong (&s);
        p.options.model = m; p.options.stereoSep = 0.0f;
        p.options.zeroOrderHold = m != PaulaOptions::Model::Clean;   // (the reference: the samples exactly as they are)
        p.playBlock (0);
        std::vector<float> L (24000), R (24000);
        p.render (L.data(), R.data(), 24000);
        for (int i = 0; i < 24000; ++i) L[(size_t) i] += R[(size_t) i];
        return L;
    };
    // 12-bit: a signal below the S950's smallest step vanishes, the S1000 keeps it
    {
        std::vector<int16_t> tiny (480);
        for (int i = 0; i < 480; ++i) tiny[(size_t) i] = (int16_t) ((i % 48) < 24 ? 12 : 0);
        const double r950 = rmsOf (play (PaulaOptions::Model::S950, tiny, 48000), 4000, 24000);
        const double r1000 = rmsOf (play (PaulaOptions::Model::S1000, tiny, 48000), 4000, 24000);
        std::printf ("tiny signal: S950 rms %.2e, S1000 rms %.2e\n", r950, r1000);
        CHECK (r950 < 1e-6 && r1000 > 1e-5);
    }
    // output filters: 6-pole at 16 kHz (S950), 8-pole at 19.5 kHz (S1000)
    auto tone = [] (double hz)
    {
        std::vector<int16_t> d (4800);   // 0.1 s loop at 48 kHz, whole cycles
        for (int i = 0; i < 4800; ++i) d[(size_t) i] = (int16_t) (12000 * std::sin (2 * 3.14159265358979 * hz * i / 48000.0));
        return d;
    };
    auto gainDb = [&] (PaulaOptions::Model m, double hz)
    {
        const double ref = rmsOf (play (PaulaOptions::Model::Clean, tone (hz), 48000), 4000, 24000);
        return 20 * std::log10 (rmsOf (play (m, tone (hz), 48000), 4000, 24000) / ref);
    };
    const double a1k = gainDb (PaulaOptions::Model::S950, 1000), a10k = gainDb (PaulaOptions::Model::S950, 10000), a20k = gainDb (PaulaOptions::Model::S950, 20000);
    const double b10k = gainDb (PaulaOptions::Model::S1000, 10000), b20k = gainDb (PaulaOptions::Model::S1000, 20000);
    std::printf ("S950: 1k %.1f dB, 10k %.1f dB, 20k %.1f dB   S1000: 10k %.1f dB, 20k %.1f dB\n", a1k, a10k, a20k, b10k, b20k);
    CHECK (std::abs (a1k) < 0.5 && std::abs (a10k) < 1.0 && a20k < -9.0);
    CHECK (std::abs (b10k) < 0.5 && b20k < -3.0 && b20k > a20k);
}


// ---- v0.14: the accurate Paula (band-limited steps, the 55.4 kHz grid, the models' filters)
static std::vector<float> paulaPlay (PaulaOptions::Model m, bool stepped, double sr, const std::vector<int16_t>& data,
                                     int note, int vol, int n, bool led = false)
{
    auto sHeap = std::make_unique<Song>(); Song& s = *sHeap;
    s.numTracks = 4;
    auto& in = s.instruments[0];
    in.data = data; in.loopStart = 0; in.loopLength = (int) data.size(); in.volume = 64;
    s.blocks[0].at (0, 0) = { (uint8_t) note, 1, 0xC, (uint8_t) vol };
    s.ledFilterAtStart = led;
    auto pHeap = std::make_unique<Player>(); Player& p = *pHeap; p.setSampleRate (sr); p.setSong (&s);
    p.options.model = m; p.options.zeroOrderHold = stepped; p.options.eightBit = false; p.options.crunch8ch = false; p.options.stereoSep = 0.0f;
    p.playBlock (0);
    std::vector<float> L ((size_t) n), R ((size_t) n);
    p.render (L.data(), R.data(), n);
    return L;
}

// level (dB) at one frequency, Hann window, from sample a on
static double levelAt (const std::vector<float>& v, double f, double sr, int a = 8192)
{
    const int n = (int) v.size() - a;
    double re = 0, im = 0, wsum = 0;
    for (int i = 0; i < n; ++i)
    {
        const double w = 0.5 - 0.5 * std::cos (2.0 * kPi * i / n);
        const double ph = 2.0 * kPi * f * i / sr;
        re += v[(size_t) (a + i)] * w * std::cos (ph);
        im -= v[(size_t) (a + i)] * w * std::sin (ph);
        wsum += w;
    }
    return 20.0 * std::log10 (std::sqrt (re * re + im * im) * 2.0 / wsum + 1e-12);
}

static std::vector<int16_t> sineCycle (int len, double amp = 30000.0)
{
    std::vector<int16_t> d ((size_t) len);
    for (int i = 0; i < len; ++i) d[(size_t) i] = (int16_t) std::lround (amp * std::sin (2.0 * kPi * i / len));
    return d;
}

static void testBlepSteps()
{
    const auto sine = sineCycle (32);
    const double paulaC2 = kPaulaClock / periodFor (25, 0);   // C-2: the Paula rate (8,287 Hz)
    // 1. a low note: Paula's own staircase image below 20 kHz is kept, at its true level
    {
        const double f0 = paulaC2 / 32.0, img = paulaC2 - f0;
        auto v = paulaPlay (PaulaOptions::Model::Clean, true, 48000, sine, 25, 64, 48000 + 8192);
        const double tone = levelAt (v, f0, 48000), image = levelAt (v, img, 48000);
        const double expect = 20.0 * std::log10 (std::abs (std::sin (kPi * img / paulaC2) / (kPi * img / paulaC2)) / (std::sin (kPi * f0 / paulaC2) / (kPi * f0 / paulaC2)));
        std::printf ("blep: C-2 tone %.1f Hz %.1f dB, staircase image %.0f Hz %.1f dB below it (a real Paula: %.1f)\n", f0, tone, img, tone - image, -expect);
        CHECK (std::abs ((image - tone) - expect) < 1.0);
    }
    // 2. a high note: the images above 24 kHz don't fold back (the old way they came back at 13.8 / 15.9 kHz)
    {
        const double rate = kPaulaClock / periodFor (49, 0), f0 = rate / 32.0;
        const double a1 = 48000.0 - (rate + f0), a2 = 48000.0 - (rate - f0) ;
        auto v = paulaPlay (PaulaOptions::Model::Clean, true, 48000, sine, 49, 64, 48000 + 8192);
        const double tone = levelAt (v, f0, 48000);
        const double al = std::max (levelAt (v, std::abs (a1), 48000), levelAt (v, std::abs (a2), 48000));
        std::printf ("blep: C-4 tone %.0f Hz %.1f dB, fold-back at %.0f / %.0f Hz %.1f dB below it\n", f0, tone, std::abs (a1), std::abs (a2), tone - al);
        CHECK (tone - al > 70.0);
    }
    // 3. the same at 44.1 and 48 kHz below 18 kHz
    {
        const double f0 = paulaC2 / 32.0;
        auto a = paulaPlay (PaulaOptions::Model::Clean, true, 44100, sine, 25, 64, 44100 + 8192);
        auto b = paulaPlay (PaulaOptions::Model::Clean, true, 48000, sine, 25, 64, 48000 + 8192);
        double worst = 0;
        for (int k : { 1, 31, 33, 63, 65 })   // the tone and the staircase images round 8.3 and 16.6 kHz
        {
            const double f = k == 1 ? f0 : (k / 32) * paulaC2 + (k % 32 == 1 ? f0 : -f0);
            worst = std::max (worst, std::abs (levelAt (a, f, 44100) - levelAt (b, f, 48000)));
        }
        std::printf ("blep: 44.1 vs 48 kHz differ by at most %.2f dB\n", worst);
        CHECK (worst < 0.5);
    }
    // 4. a note that stops: no click (the level goes down as a band-limited step too)
    {
        auto sHeap = std::make_unique<Song>(); Song& s = *sHeap; s.numTracks = 4;
        auto& in = s.instruments[0];
        in.data = std::vector<int16_t> (2000, 30000); in.volume = 64;   // a held level, not looped: it ends
        s.blocks[0].at (0, 0) = { 37, 1, 0, 0 };
        auto pHeap = std::make_unique<Player>(); Player& p = *pHeap; p.setSampleRate (48000); p.setSong (&s);
        p.options.model = PaulaOptions::Model::Clean; p.options.eightBit = false; p.options.stereoSep = 0.0f;
        p.playBlock (0);
        std::vector<float> L (12000), R (12000);
        p.render (L.data(), R.data(), 12000);
        float jump = 0;
        for (size_t i = 3000; i + 1 < L.size(); ++i) jump = std::max (jump, std::abs (L[i + 1] - L[i]));
        std::printf ("blep: biggest jump when the sample ends %.3f (level %.3f)\n", jump, L[3000]);
        CHECK (jump < 0.7f * std::abs (L[3000]) && std::abs (L.back()) < 1e-4f);   // (a raw jump would be 100%)
    }
}

static void testVolumeGrid()
{
    // below volume 64 a real Paula moves each change onto its 55.4 kHz grid: extra components appear;
    // at 64 they don't. Measured at 55,420 - 6 x 8,287 Hz +/- the tone (in band, nowhere near a harmonic)
    const auto sine = sineCycle (32);
    const double rate = kPaulaClock / periodFor (25, 0), f0 = rate / 32.0;
    const double im = Player::kPaulaDacRate - 6.0 * rate;
    auto v64 = paulaPlay (PaulaOptions::Model::A1200, true, 48000, sine, 25, 0x40, 96000);
    auto v63 = paulaPlay (PaulaOptions::Model::A1200, true, 48000, sine, 25, 0x3F, 96000);
    auto clean63 = paulaPlay (PaulaOptions::Model::Clean, true, 48000, sine, 25, 0x3F, 96000);
    auto lv = [&] (const std::vector<float>& v) { return std::max (levelAt (v, im - f0, 48000), levelAt (v, im + f0, 48000)) - levelAt (v, f0, 48000); };
    std::printf ("55.4 kHz grid: component at %.0f Hz: volume 63 %.1f dB, volume 64 %.1f dB, CLEAN at 63 %.1f dB (re the tone)\n",
                 im - f0, lv (v63), lv (v64), lv (clean63));
    CHECK (lv (v63) > lv (v64) + 20.0 && lv (v63) < -20.0 && lv (clean63) < lv (v63) - 20.0);
    // and the tone itself is the same apart from the level
    CHECK (std::abs ((levelAt (v63, f0, 48000) - levelAt (v64, f0, 48000)) - 20.0 * std::log10 (63.0 / 64.0)) < 0.2);
}

static void testModelFilters()
{
    // the same noise through each model, divided by CLEAN: the model's output filter
    std::vector<int16_t> noise (8192);
    uint32_t r = 12345;
    for (auto& x : noise) { r = r * 1664525u + 1013904223u; x = (int16_t) ((int) (r >> 16) - 32768) ; }
    const int n = 65536 + 8192;
    auto clean = paulaPlay (PaulaOptions::Model::Clean, true, 48000, noise, 61, 64, n);   // C-5: content up to ~30 kHz
    auto corner = [&] (const std::vector<float>& v, const std::vector<float>& ref)
    {
        const double base = levelAt (v, 300, 48000) - levelAt (ref, 300, 48000);
        for (double f = 500; f < 20000; f += 50)
            if (levelAt (v, f, 48000) - levelAt (ref, f, 48000) < base - 3.0) return f;
        return 20000.0;
    };
    auto a500 = paulaPlay (PaulaOptions::Model::A500, true, 48000, noise, 61, 64, n);
    auto a4000 = paulaPlay (PaulaOptions::Model::A4000, true, 48000, noise, 61, 64, n);
    auto a1200 = paulaPlay (PaulaOptions::Model::A1200, true, 48000, noise, 61, 64, n);
    auto led = paulaPlay (PaulaOptions::Model::A1200, true, 48000, noise, 61, 64, n, true);
    const double c500 = corner (a500, clean), c4000 = corner (a4000, clean), c1200 = corner (a1200, clean), cled = corner (led, a1200);
    const double at20k = (levelAt (a1200, 19000, 48000) - levelAt (clean, 19000, 48000)) - (levelAt (a1200, 300, 48000) - levelAt (clean, 300, 48000));
    std::printf ("filters (-3 dB): A500 %.0f Hz, A4000 %.0f Hz, A1200 %.0f Hz (%.1f dB at 19 kHz), LED %.0f Hz\n", c500, c4000, c1200, at20k, cled);
    CHECK (std::abs (c500 - 4420) < 4420 * 0.03);
    CHECK (std::abs (c4000 - 4520) < 4520 * 0.03);
    CHECK (c1200 > 13000 && c1200 < 16000 && at20k < -3.0 && at20k > -6.0);
    CHECK (std::abs (cled - 3200) < 3200 * 0.03);
}

static void testBlepCpu()
{
    // 8 tracks of high notes, 10 seconds: the band-limited steps against plain interpolation
    auto sHeap = std::make_unique<Song>(); Song& s = *sHeap; s.numTracks = 8;
    auto& in = s.instruments[0];
    in.data = sineCycle (32); in.loopStart = 0; in.loopLength = 32; in.volume = 64;
    for (int t = 0; t < 8; ++t) s.blocks[0].at (0, t) = { (uint8_t) (61 + t), 1, 0xC, 0x30 };   // C-5 up: ~4 Paula samples a host sample
    auto timeIt = [&] (bool stepped)
    {
        auto pHeap = std::make_unique<Player>(); Player& p = *pHeap; p.setSampleRate (48000); p.setSong (&s);
        p.options.model = PaulaOptions::Model::A500; p.options.zeroOrderHold = stepped;
        p.playBlock (0);
        std::vector<float> L (512), R (512);
        const auto t0 = std::chrono::steady_clock::now();
        for (int done = 0; done < 48000 * 10; done += 512) p.render (L.data(), R.data(), 512);
        return std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count();
    };
    const double blep = timeIt (true), lin = timeIt (false);
    std::printf ("cpu: 8 high tracks, 10 s of audio: band-limited steps %.2f s, interpolation %.2f s (this build)\n", blep, lin);
    CHECK (blep < lin * 6.0);   // (relative: the machine may be busy; an optimised build is about 4x faster than real time needs)
}

// CAPTURE: what was played, into pattern lines
static void testCapture()
{
    auto songHeap = std::make_unique<Song>(); Song& song = *songHeap; song.numTracks = 4;
    song.blocks[0].at (6, 0) = { 37, 1, 0, 0 };   // (a note already there: never written over)
    std::vector<bool> offs (kMaxInstruments, false);
    offs[1] = true;                                // instrument 02 is a plug-in: its releases get OFF
    auto on = [] (double t, int note, int ins, bool playing = false, double line = 0, int block = 0)
    { CapturedNote c; c.timeMs = t; c.note = note; c.instrument = ins; c.on = true; c.playing = playing; c.line = line; c.block = block; c.speed = 6; return c; };
    auto off = [] (CapturedNote c, double t, double line) { c.on = false; c.timeMs = t; c.line = line; return c; };

    // stopped: from the cursor (block 0, line 4, track 0) at 125 BPM / speed 6 = 120 ms a line
    std::vector<CapturedNote> log;
    log.push_back (on (500, 25, 0));                 // an old note, before a long gap: not this take
    log.push_back (on (10000, 37, 0));               // line 4
    log.push_back (on (10010, 41, 0));               // same time: a chord -> track 1
    log.push_back (on (10240, 44, 0));               // line 6: track 0 has a note there -> track 1... (41 released?)
    log.push_back (on (10250 + 120, 49, 1));         // line 7.08: 0.5 tick late -> M0B on line 7
    log.push_back (off (on (10370, 49, 1), 10370 + 360, 0));   // released 3 lines later -> OFF on line 10
    auto r = placeCapture (song, log, 0, 4, 0, 125, 6, offs);
    std::string got;
    for (auto& p : r.places) got += std::to_string (p.line) + ":" + std::to_string (p.track) + ":" + std::to_string (p.note) + ":" + std::to_string (p.micro) + " ";
    std::printf ("capture (stopped): %s skipped %d\n", got.c_str(), r.skipped);
    CHECK (! r.played && r.firstLine == 4 && r.skipped == 0);
    CHECK (r.places.size() == 5);
    if (r.places.size() == 5)
    {
        CHECK (r.places[0].line == 4 && r.places[0].track == 0 && r.places[0].note == 37 && r.places[0].micro == 0);
        CHECK (r.places[1].line == 4 && r.places[1].track == 1 && r.places[1].note == 41);
        CHECK (r.places[2].line == 6 && r.places[2].track != 0 && r.places[2].note == 44);
        CHECK (r.places[3].line == 7 && r.places[3].micro == 0x0B && r.places[3].instr == 2);
        CHECK (r.places[4].note == kNoteOff && r.places[4].line == 10 && r.places[4].track == r.places[3].track);
    }
    // while playing: where they were played, early and late
    std::vector<CapturedNote> log2;
    log2.push_back (on (100, 37, 0, true, 8.02, 0));    // on line 8
    log2.push_back (on (200, 40, 0, true, 11.6, 0));    // 0.4 line early of line 12 -> M (0x80 + 51) on line 12
    log2.push_back (on (300, 42, 0, true, 63.7, 0));    // rounds to line 64: past the block's end -> skipped
    auto r2 = placeCapture (song, log2, 0, 0, 2, 125, 6, offs);
    std::string got2;
    for (auto& p : r2.places) got2 += std::to_string (p.line) + ":" + std::to_string (p.track) + ":" + std::to_string (p.micro) + " ";
    std::printf ("capture (playing): %s skipped %d\n", got2.c_str(), r2.skipped);
    CHECK (r2.played && r2.places.size() == 2 && r2.skipped == 1);
    if (r2.places.size() == 2)
    {
        CHECK (r2.places[0].line == 8 && r2.places[0].track == 2 && r2.places[0].micro == 0);
        CHECK (r2.places[1].line == 12 && r2.places[1].micro == 0x80 + 51);
    }
    // QUANTISE: every line - straight onto the nearest line, no micro-moves
    auto rq = placeCapture (song, log2, 0, 0, 2, 125, 6, offs, false, true, 1);
    std::string gq;
    for (auto& p : rq.places) gq += std::to_string (p.line) + ":" + std::to_string (p.micro) + " ";
    std::printf ("capture (quantise 1): %s\n", gq.c_str());
    CHECK (rq.places.size() == 2 && rq.skipped == 1);
    if (rq.places.size() == 2) CHECK (rq.places[0].line == 8 && rq.places[0].micro == 0 && rq.places[1].line == 12 && rq.places[1].micro == 0);
    // every 4 lines: 8.02 -> 8, 11.6 -> 12; 9.9 -> 8 (taken on track 2 -> the next track)
    auto log3 = log2; log3.pop_back(); log3.insert (log3.begin() + 1, on (150, 45, 0, true, 9.9, 0));
    auto r4 = placeCapture (song, log3, 0, 0, 0, 125, 6, offs, false, true, 4);
    std::string g4;
    for (auto& p : r4.places) g4 += std::to_string (p.line) + ":" + std::to_string (p.track) + ":" + std::to_string (p.micro) + " ";
    std::printf ("capture (quantise 4): %s\n", g4.c_str());
    CHECK (r4.places.size() == 3);
    for (auto& p : r4.places) CHECK (p.line % 4 == 0 && p.micro == 0);
}

static void testCvOut()
{
    // 1 V / octave, C-3 (MIDI 60) at 0 V, with no map
    Instrument in; in.cvOut = true; in.plugin = true; in.pluginKey = "CV:";
    CHECK (std::abs (cvVoltsFor (in, 60) - 0.0) < 1e-9 && std::abs (cvVoltsFor (in, 72) - 1.0) < 1e-9 && std::abs (cvVoltsFor (in, 54) + 0.5) < 1e-9);
    in.cvOctave = 1;
    CHECK (std::abs (cvVoltsFor (in, 60) - 1.0) < 1e-9);
    in.cvOctave = 0;
    CHECK (cvSample (5.0, 10.0) == 0.5f && cvSample (15.0, 10.0) == 1.0f && cvSample (-12.0, 10.0) == -1.0f);

    // AUTO-TUNE against an oscillator that isn't 1 V / octave (3% wide, bending sharp up high),
    // with one bad reading (an octave out)
    auto osc = [] (double v) { return 261.63 * std::pow (2.0, 1.03 * v + 0.02 * v * v); };
    std::vector<double> vs, hz;
    for (double v = -2.0; v <= 2.5 + 1e-9; v += 0.25) { vs.push_back (v); hz.push_back (osc (v)); }
    hz[7] *= 2.0;
    std::vector<float> mn, mv;
    CHECK (solveCvMap (vs, hz, mn, mv) && mn.size() == vs.size() - 1);
    in.cvMapNotes = mn; in.cvMapVolts = mv;
    double worst = 0;
    for (int note = 40; note <= 95; ++note)
    {
        const double played = 69.0 + 12.0 * std::log2 (osc (cvVoltsFor (in, note)) / 440.0);
        worst = std::max (worst, std::abs (played - note) * 100.0);
    }
    double plain = 0;
    for (int note = 40; note <= 95; ++note) plain = std::max (plain, std::abs (69.0 + 12.0 * std::log2 (osc ((note - 60) / 12.0) / 440.0) - note) * 100.0);
    std::printf ("AUTO-TUNE: worst %.2f cents off with the map (without it %.0f cents)\n", worst, plain);
    CHECK (worst < 3.0 && plain > 50.0);
    CHECK (! solveCvMap ({ 0.0, 1.0 }, { 100.0, 200.0 }, mn, mv));

    // the CV OUT instrument: pitch, gate (and a short gap for a new note), velocity, bend
    {
        Instrument ci = in; ci.cvMapNotes.clear(); ci.cvMapVolts.clear();
        ci.cvPitchOut = 3; ci.cvGateOut = 4; ci.cvVelOut = 5; ci.bendRange = 12;
        CvOutSynth s; s.prepare (48000, 512); s.update (ci);
        std::vector<float> o3 (512), o4 (512), o5 (512);
        CvBus bus; bus.out[2] = o3.data(); bus.out[3] = o4.data(); bus.out[4] = o5.data();
        s.noteOn (72, 127, 10);
        s.noteOn (76, 64, 200);       // legato over the first: a 2 ms gap in the gate
        s.noteOff (76, 400);          // back to 72, still held
        s.renderCv (bus, 512);
        CHECK (o4[5] == 0.0f && o4[20] == 0.5f && std::abs (o3[20] - 0.1f) < 1e-6f);
        CHECK (o4[201] == 0.0f && o4[300] == 0.5f && std::abs (o3[300] - (16.0 / 12.0) / 10.0) < 1e-5);
        CHECK (std::abs (o3[450] - 0.1f) < 1e-6f && o4[450] == 0.5f && std::abs (o5[300] - 0.5f * 64 / 127) < 1e-5);
        s.pitchBend (16383, 0);       // +12 semitones (almost)
        s.noteOff (72, 100);
        s.renderCv (bus, 512);
        CHECK (std::abs (o3[50] - (1.0 + 16383.0 / 8192.0 - 1.0) * 0.1f * 1.0f) < 0.01f && o4[200] == 0.0f);
        // the tuner: a voltage held, the gate open
        s.setTesting (true, 0.25);
        s.renderCv (bus, 512);
        CHECK (std::abs (o3[10] - 0.025f) < 1e-6f && o4[10] == 0.5f);
    }

    // through the player: a CV OUT instrument in the pattern, and CV SOURCES
    {
        auto songHeap = std::make_unique<Song>(); Song& song = *songHeap; song.numTracks = 8; song.tempo = 125; song.speed = 6;
        auto& ci = song.instruments[0]; ci = in; ci.cvMapNotes.clear(); ci.cvMapVolts.clear(); ci.cvPitchOut = 3; ci.cvGateOut = 4; ci.name = "MODULAR";
        song.blocks[0].at (0, 0) = Cell { 49, 1, 0, 0 };              // C-4 (MIDI 72): 1 V
        song.blocks[0].at (0, 1) = Cell { 0, 0, prv::cmdLetter ('V'), 0x80 };   // track 2's AUTO A to half way
        song.blocks[0].at (2, 2) = Cell { 37, 2, 0, 0 };              // a sample note on track 3: the ENV
        song.instruments[1].data.assign (8000, 1000);
        song.sequence = { 0 };
        auto& clk = song.cvSources[0]; clk.kind = CvKind::Clock; clk.out = 5; clk.ppqn = 4; clk.volts = 5;
        auto& rst = song.cvSources[1]; rst.kind = CvKind::Reset; rst.out = 6;
        auto& run = song.cvSources[2]; run.kind = CvKind::Run; run.out = 7;
        auto& lfo = song.cvSources[3]; lfo.kind = CvKind::Lfo; lfo.out = 8; lfo.shape = 0; lfo.beats = 1; lfo.volts = 2; lfo.low = 0;
        auto& env = song.cvSources[4]; env.kind = CvKind::Env; env.out = 9; env.track = 2; env.volts = 8; env.attack = 0.01f; env.decay = 0.1f; env.sustain = 0.5f;
        auto& kb = song.cvSources[5]; kb.kind = CvKind::Knob; kb.out = 10; kb.track = 1; kb.knob = 0; kb.low = 0; kb.volts = 10;
        auto pHeap = std::make_unique<Player>(); Player& p = *pHeap; p.setSampleRate (48000);
        p.synths().factory = [] (int, const Instrument& x, double) -> std::unique_ptr<PluginSynth> { return x.isCvOut() ? std::make_unique<CvOutSynth>() : nullptr; };
        p.synths().syncNow (song, 48000);
        p.synths().prepare (48000, 1024);
        p.setSong (&song);
        const int n = 48000;   // 1 s = about 2 beats at 125
        std::vector<std::vector<float>> outs (16, std::vector<float> ((size_t) n, 0.0f));
        for (int k = 2; k < 16; ++k) p.cv.out[k] = outs[(size_t) k].data();
        std::vector<float> L ((size_t) n), R ((size_t) n);
        p.playSong (0, 0);
        p.render (L.data(), R.data(), n);
        auto edges = [&] (int out) { int e = 0; for (int i = 1; i < n; ++i) if (outs[(size_t) out - 1][(size_t) i] > 0.1f && outs[(size_t) out - 1][(size_t) i - 1] <= 0.1f) ++e; if (outs[(size_t) out - 1][0] > 0.1f) ++e; return e; };
        const double beats = 125.0 / 60.0;   // a second of 125 BPM
        std::printf ("CV in the player: pitch %.3f (1 V = 0.1), gate %.2f; clock %d pulses (expect ~%.0f), reset %d, run %.2f\n",
                     outs[2][24000], outs[3][24000], edges (5), beats * 4, edges (6), outs[6][24000]);
        CHECK (std::abs (outs[2][24000] - 0.1f) < 1e-5f && outs[3][24000] == 0.5f);
        CHECK (std::abs (edges (5) - beats * 4) <= 1.0 && edges (6) == 1 && outs[6][24000] == 0.5f);
        // the LFO: 1 beat a cycle, +-2 V
        float lmax = -1, lmin = 1; for (int i = 0; i < n; ++i) { lmax = std::max (lmax, outs[7][(size_t) i]); lmin = std::min (lmin, outs[7][(size_t) i]); }
        CHECK (std::abs (lmax - 0.2f) < 0.005f && std::abs (lmin + 0.2f) < 0.005f);
        int zc = 0; for (int i = 1; i < n; ++i) if ((outs[7][(size_t) i - 1] < 0) != (outs[7][(size_t) i] < 0)) ++zc;
        CHECK (std::abs (zc - beats * 2) <= 1.5);
        // the ENV: starts with track 3's note (line 2), up to 8 V, down to the sustain
        const int line2 = (int) (2 * 6 * 48000 * 2.5 / 125);
        float emax = 0; for (int i = 0; i < n; ++i) emax = std::max (emax, outs[8][(size_t) i]);
        std::printf ("ENV: before its note %.3f, peak %.3f, later %.3f\n", outs[8][(size_t) line2 - 100], emax, outs[8][(size_t) n - 1]);
        CHECK (outs[8][(size_t) line2 - 100] == 0.0f && std::abs (emax - 0.8f) < 0.01f && std::abs (outs[8][(size_t) n - 1] - 0.4f) < 0.01f);
        // the KNOB: track 2's V80 = half way, 0..10 V
        std::printf ("KNOB: %.3f\n", outs[9][(size_t) n - 1]);
        CHECK (std::abs (outs[9][(size_t) n - 1] - 128.0f / 255.0f) < 0.01f);   // (10 V of 10 V full scale x 128 / 255)
        // stopped: gates low, RUN low
        p.stop();
        std::fill (outs[3].begin(), outs[3].end(), 1.0f);
        p.render (L.data(), R.data(), 1024);
        CHECK (outs[3][500] == 0.0f && outs[6][500] == 0.0f);
    }
}

static void testSampleTools()
{
    std::vector<int16_t> d (1000, 1000);
    sampleGain (d, 0, 500, 6.0206);
    CHECK (d[0] == 2000 && d[499] == 2000 && d[500] == 1000);
    sampleGain (d, 0, 1000, 40);                       // clipped, not wrapped
    CHECK (d[0] == 32767 && d[999] == 32767);
    std::vector<int16_t> dc (1000);
    for (int i = 0; i < 1000; ++i) dc[(size_t) i] = (int16_t) (3000 + (i % 2 ? 500 : -500));
    removeDc (dc, 0, 1000);
    long sum = 0; for (auto v : dc) sum += v;
    CHECK (std::abs (sum) < 1000 && dc[0] == -500 && dc[1] == 500);

    Instrument in;
    in.data.assign (10000, 0);
    for (int i = 2000; i < 7000; ++i) in.data[(size_t) i] = (int16_t) (8000 * std::sin (i * 0.05));
    int a = 0, b = 0;
    CHECK (findSoundBounds (in, -60, a, b) && a >= 2000 && a < 2010 && b <= 7000 && b > 6990);
    Instrument silent; silent.data.assign (100, 0);
    CHECK (! findSoundBounds (silent, -60, a, b));

    // edits move the loop, START / END and the slices
    in.loopStart = 6000; in.loopLength = 2000; in.playStart = 1000; in.playEnd = 9000; in.slices = { 0, 3000, 8000 };
    removeFrames (in, 2000, 3000);
    CHECK (in.data.size() == 9000 && in.loopStart == 5000 && in.loopLength == 2000 && in.playStart == 1000 && in.playEnd == 8000);
    CHECK (in.slices.size() == 3 && in.slices[1] == 2000 && in.slices[2] == 7000);
    insertSilence (in, 500, 250);
    CHECK (in.data.size() == 9250 && in.data[500] == 0 && in.loopStart == 5250 && in.playStart == 1250 && in.playEnd == 8250 && in.slices[1] == 2250);
    cropTo (in, 1250, 8250);
    CHECK (in.data.size() == 7000 && in.playStart == 0 && in.playEnd == 0 && in.loopStart == 4000);   // (END at the new end: no END)

    // crossfade: the frame before the loop end becomes the frame before the loop start
    Instrument lp; lp.data.resize (4000);
    for (int i = 0; i < 4000; ++i) lp.data[(size_t) i] = (int16_t) (10000 * std::sin (i * 0.013) + (i > 3000 ? 9000 : 0));
    lp.loopStart = 1000; lp.loopLength = 2500;
    const int jumpBefore = std::abs (lp.data[3499] - lp.data[999]);
    CHECK (crossfadeLoop (lp, 400));
    const int jumpAfter = std::abs (lp.data[3499] - lp.data[999]);
    std::printf ("crossfade loop: the step at the jump %d -> %d\n", jumpBefore, jumpAfter);
    CHECK (jumpAfter < 10 && jumpBefore > 5000);
    Instrument nl; nl.data.assign (100, 1);
    CHECK (! crossfadeLoop (nl, 50));

    // pitch: +12 = an octave up, half as long, twice the frequency
    Instrument ps; ps.data.resize (8000);
    for (int i = 0; i < 8000; ++i) ps.data[(size_t) i] = (int16_t) (10000 * std::sin (2 * kPi * i / 100.0));
    ps.loopStart = 2000; ps.loopLength = 4000;
    pitchBy (ps, 12);
    int cross = 0; for (size_t i = 1; i < ps.data.size(); ++i) if ((ps.data[i - 1] < 0) != (ps.data[i] < 0)) ++cross;
    std::printf ("pitch +12: %zu frames, %d zero crossings (was 160)\n", ps.data.size(), cross);
    CHECK (std::abs ((int) ps.data.size() - 4000) <= 2 && std::abs (cross - 160) <= 4 && ps.loopStart == 1000 && ps.loopLength == 2000);
    // pitch detection: a sine and a sawtooth, at two rates
    {
        std::vector<int16_t> sn (44100);
        for (int i = 0; i < 44100; ++i) sn[(size_t) i] = (int16_t) (12000 * std::sin (2 * kPi * 440.0 * i / 44100.0));
        const double p1 = detectPitch (sn, 0, 44100, 44100);
        std::vector<int16_t> sw2 (16574);
        for (int i = 0; i < 16574; ++i) { const double ph = std::fmod (i * 98.0 / 16574.0, 1.0); sw2[(size_t) i] = (int16_t) (16000 * (2 * ph - 1)); }
        const double p2 = detectPitch (sw2, 0, 16574, 16574);
        std::vector<int16_t> none (8000, 0);
        std::printf ("pitch detect: sine %.2f Hz (440), saw %.2f Hz (98), silence %.1f\n", p1, p2, detectPitch (none, 0, 8000, 44100));
        CHECK (std::abs (p1 - 440) < 1.0 && std::abs (p2 - 98) < 0.5 && detectPitch (none, 0, 8000, 44100) == 0);
        int st = 0, ct = 0;
        CHECK (tuneToC (440, st, ct) && st == 3 && ct == 0);           // A -> C: up 3
        CHECK (tuneToC (261.63, st, ct) && st == 0 && std::abs (ct) <= 1);
        CHECK (tuneToC (98, st, ct) && st == 5 && std::abs (ct) <= 1); // G -> C: up 5
        CHECK (tuneToC (450, st, ct) && st == 3 && ct < -30 && ct > -45);
        CHECK (suggestSyncLines (1.92, 0.12) == 16 && suggestSyncLines (2.0, 0.12) == 16 && suggestSyncLines (3.8, 0.12) == 32);
    }
    // swap sides
    Instrument sw; sw.data = { 1, 2 }; sw.dataR = { 3, 4 };
    swapSides (sw);
    CHECK (sw.data[0] == 3 && sw.dataR[1] == 2);
}

static void testRangeCentsSync()
{
    // START / END: what's outside doesn't play; 9xx counts from START; the loop is cut at END
    auto make = [] ()
    {
        Instrument in;
        std::mt19937 rng (5);
        in.data.assign (20000, 0);
        for (int i = 0; i < 5000; ++i) in.data[(size_t) i] = (int16_t) ((int) (rng() % 40000) - 20000);
        for (int i = 15000; i < 16000; ++i) in.data[(size_t) i] = (int16_t) ((int) (rng() % 40000) - 20000);
        in.volume = 64;
        return in;
    };
    auto energy = [] (Song& s, int n = 48000)
    {
        auto pHeap = std::make_unique<Player>(); Player& p = *pHeap; p.setSampleRate (48000); p.setSong (&s); p.playBlock (0);
        std::vector<float> L ((size_t) n), R ((size_t) n);
        p.render (L.data(), R.data(), n);
        double e = 0; for (int i = 0; i < n; ++i) e += L[(size_t) i] * L[(size_t) i];
        return e;
    };
    auto sHeap = std::make_unique<Song>(); Song& s = *sHeap; s.numTracks = 8; s.instruments[0] = make(); s.blocks[0].at (0, 0) = Cell { 37, 1, 0, 0 }; s.sequence = { 0 };
    const double whole = energy (s);
    s.instruments[0].playStart = 5000; s.instruments[0].playEnd = 15000;
    const double inside = energy (s);
    std::printf ("START / END: whole sample %.2f, only the quiet middle %.6f\n", whole, inside);
    CHECK (whole > 10.0 && inside < 1e-6);
    // 9xx from START: 5000 + 0x28 * 256 = 15240 - past END: nothing
    s.blocks[0].at (0, 0) = Cell { 37, 1, 0x9, 0x28 };
    CHECK (energy (s) < 1e-6);
    s.instruments[0].playEnd = 0;           // (END at the end again: 15240 is in the loud part's tail... none, 16000 ends it)
    s.blocks[0].at (0, 0) = Cell { 37, 1, 0x9, 0x27 };   // 5000 + 9984 = 14984: just before the loud part
    CHECK (energy (s) > 1.0);
    // the loop is cut at END: loop 14000-17000 holds the loud part, END at 15000 keeps it out
    s.blocks[0].at (0, 0) = Cell { 37, 1, 0, 0 };
    s.instruments[0].loopStart = 14000; s.instruments[0].loopLength = 3000;
    s.instruments[0].playStart = 5000; s.instruments[0].playEnd = 15000;
    const double cut = energy (s, 96000);
    s.instruments[0].playEnd = 0;
    const double full = energy (s, 96000);
    std::printf ("a loop past END: cut %.6f, without END %.2f\n", cut, full);
    CHECK (cut < 1e-6 && full > 10.0);
    CHECK (s.instruments[0].rangeStart() == 5000 && s.instruments[0].rangeEnd() == 20000 && s.instruments[0].hasRange());
    // (v1.01) SNAP TO HITS: Sxx parts start on the hit nearest their cut, not exactly on it
    {
        Instrument h; h.volume = 64;
        h.data.assign (16000, 0);
        std::mt19937 r2 (9);
        for (int k = 0; k < 16; ++k)
            for (int i = 0; i < 400; ++i) h.data[(size_t) (k * 1000 + 150 + i)] = (int16_t) ((int) (r2() % 30000) - 15000);   // hits 150 late
        h.sxxSnap = false;
        CHECK (h.sxxPoint (5) == 5000);
        h.sxxSnap = true;
        const int p5 = h.sxxPoint (5);
        std::printf ("SNAP TO HITS: part 5 at %d (the hit at 5150)\n", p5);
        CHECK (p5 > 5000 && p5 <= 5150 && 5150 - p5 <= 96);
        CHECK (h.sxxPoint (0) == 0 && h.sxxPoint (16) == 16000);
        // silence near a cut: it stays on the cut
        Instrument q; q.data.assign (16000, 0); q.sxxSnap = true;
        CHECK (q.sxxPoint (7) == 7000);
    }
    // a note played on the keys (the sample editor, MIDI) starts at START too
    {
        auto kHeap = std::make_unique<Song>(); Song& k = *kHeap; k.numTracks = 8; k.instruments[0] = make();
        auto jamEnergy = [&] ()
        {
            auto pHeap = std::make_unique<Player>(); Player& p = *pHeap; p.setSampleRate (48000); p.setSong (&k);
            p.jamNoteOn (37, 0, 127);
            std::vector<float> L (24000), R (24000);
            p.render (L.data(), R.data(), 24000);
            double e = 0; for (float v : L) e += v * v;
            return e;
        };
        const double jamWhole = jamEnergy();
        k.instruments[0].playStart = 5000; k.instruments[0].playEnd = 15000;
        const double jamInside = jamEnergy();
        std::printf ("keys: whole %.2f, START / END %.6f\n", jamWhole, jamInside);
        CHECK (jamWhole > 10.0 && jamInside < 1e-6);
    }

    // FINE in cents, BEAT SYNC
    auto tHeap = std::make_unique<Song>(); Song& t = *tHeap; t.numTracks = 8; t.tempo = 125; t.speed = 6;
    auto& in = t.instruments[0]; in.data.assign (33148, 100); in.rate = 16574;   // 2 seconds at C-3
    t.blocks[0].at (0, 0) = Cell { 37, 1, 0, 0 }; t.sequence = { 0 };
    auto pHeap = std::make_unique<Player>(); Player& p = *pHeap; p.setSampleRate (48000); p.setSong (&t); p.playBlock (0);
    CHECK (std::abs (p.rateFactor (in) - 16574.0 / kAmigaC3Rate) < 1e-9);
    in.cents = 100;
    CHECK (std::abs (p.rateFactor (in) / (16574.0 / kAmigaC3Rate) - std::pow (2.0, 1.0 / 12.0)) < 1e-9);
    in.cents = 0; in.syncLines = 16;          // 16 lines at 125 BPM, speed 6 = 1.92 s
    const double f = p.rateFactor (in) / (16574.0 / kAmigaC3Rate);
    std::printf ("BEAT SYNC 16 lines: %.4f x (expect %.4f)\n", f, 2.0 / 1.92);
    CHECK (std::abs (f - 2.0 / 1.92) < 1e-6);
    // the sync counts START to END: half the sample in 16 lines is half the speed
    in.playEnd = 33148 / 2;
    CHECK (std::abs (p.rateFactor (in) / (16574.0 / kAmigaC3Rate) - 1.0 / 1.92) < 1e-4);
    // and it follows the tempo
    t.tempo = 250; p.playBlock (0);
    CHECK (std::abs (p.rateFactor (in) / (16574.0 / kAmigaC3Rate) - 2.0 / 1.92) < 1e-4);
}

static void testVintageSampling()
{
    // the bits
    CHECK (VintageAdc::quantise (0.3f, 8) == std::round (0.3f * 128) / 128 && VintageAdc::quantise (0.3001f, 12) == std::round (0.3001f * 2048) / 2048);
    CHECK (VintageAdc::quantise (1.0f, 8) == 127.0f / 128.0f && VintageAdc::quantise (-1.0f, 8) == -1.0f);
    // the input stages: the S950's goes soft before the rails, an Amiga sampler's just clips
    CHECK (VintageAdc::inputStage (0.5f, SamplerModel::S950, 1) == 0.5f);
    const float s8 = VintageAdc::inputStage (0.8f, SamplerModel::S950, 1);
    CHECK (s8 > 0.6f && s8 < 0.8f && VintageAdc::inputStage (0.8f, SamplerModel::Amiga, 1) == 0.8f);
    CHECK (VintageAdc::inputStage (3.0f, SamplerModel::S950, 1) <= 1.0f && VintageAdc::inputStage (3.0f, SamplerModel::Amiga, 1) == 1.0f);
    CHECK (VintageAdc::inputStage (0.25f, SamplerModel::Amiga, std::pow (10.0f, 12.0f / 20.0f)) > 0.99f);   // +12 dB: 0.25 -> full scale

    const int n = 48000;
    auto sine = [&] (double hz, float amp) { std::vector<float> v ((size_t) n); for (int i = 0; i < n; ++i) v[(size_t) i] = amp * (float) std::sin (2 * kPi * hz * i / 48000.0); return v; };
    auto run = [&] (const VintageSettings& vs, const std::vector<float>& in, std::vector<float>& mon, std::vector<float>& dec)
    {
        VintageAdc a; a.prepare (48000, 512); a.set (vs);
        mon.assign ((size_t) n, 0); dec.assign ((size_t) a.maxOut (n), 0);
        std::vector<float> monR ((size_t) n), decR (dec.size());
        const int k = a.process (in.data(), in.data(), n, mon.data(), monR.data(), dec.data(), decR.data());
        dec.resize ((size_t) k);
    };
    auto rms = [] (const std::vector<float>& v, size_t from = 0) { double e = 0; for (size_t i = from; i < v.size(); ++i) e += v[i] * v[i]; return std::sqrt (e / std::max<double> (1, (double) (v.size() - from))); };
    std::vector<float> mon, dec;
    // AMIGA at 16726 Hz, 8-bit: that many samples a second, every one on the 8-bit grid, the monitor in steps
    VintageSettings am; am.model = SamplerModel::Amiga; am.bits = 8; am.rate = 16726;
    run (am, sine (440, 0.5f), mon, dec);
    bool onGrid = true; for (float v : dec) onGrid = onGrid && std::abs (v * 128 - std::round (v * 128)) < 1e-4f;
    int changes = 0; for (int i = 1; i < n; ++i) if (mon[(size_t) i] != mon[(size_t) i - 1]) ++changes;
    std::printf ("AMIGA 16726 Hz 8-bit: %zu samples from 1 s, on the grid %d, the monitor changes %d times\n", dec.size(), (int) onGrid, changes);
    CHECK (std::abs ((int) dec.size() - 16726) <= 2 && onGrid && changes <= 16727);
    // 12-bit: on its own (finer) grid
    am.bits = 12; run (am, sine (440, 0.5f), mon, dec);
    onGrid = true; bool coarse = true;
    for (float v : dec) { onGrid = onGrid && std::abs (v * 2048 - std::round (v * 2048)) < 1e-3f; coarse = coarse && std::abs (v * 128 - std::round (v * 128)) < 1e-4f; }
    CHECK (onGrid && ! coarse);
    // aliasing: a 10 kHz tone sampled at 15 kHz - the Amiga sampler lets the 5 kHz alias through, the S950's filter stops it
    VintageSettings a15 = am; a15.bits = 12; a15.rate = 15000;
    VintageSettings s15; s15.model = SamplerModel::S950; s15.bits = 12; s15.rate = 15000;
    std::vector<float> decA, decS;
    run (a15, sine (10000, 0.5f), mon, decA);
    run (s15, sine (10000, 0.5f), mon, decS);
    std::printf ("10 kHz into a 15 kHz sampler: AMIGA rms %.3f, S950 rms %.4f\n", rms (decA, 1000), rms (decS, 1000));
    CHECK (rms (decA, 1000) > 0.25 && rms (decS, 1000) < 0.02);
    // a 1 kHz tone passes the S950's filter
    run (s15, sine (1000, 0.5f), mon, decS);
    CHECK (rms (decS, 1000) > 0.33);
    // INPUT DRIVE: +18 dB on the S950 - loud, saturated, never past full scale, the CLIP level reached
    VintageSettings sd = s15; sd.rate = 32000; sd.driveDb = 18;
    run (sd, sine (200, 0.5f), mon, decS);
    float pk = 0; for (float v : decS) pk = std::max (pk, std::abs (v));
    std::printf ("S950 +18 dB drive: peak %.4f, rms %.3f\n", pk, rms (decS, 1000));
    CHECK (pk <= 1.0f && pk > 0.99f && rms (decS, 1000) > 0.6);
    // CLEAN: untouched
    VintageSettings cl; std::vector<float> in = sine (440, 0.5f);
    run (cl, in, mon, dec);
    CHECK (dec.size() == (size_t) n && mon == in);
    // a vintage take keeps its bits after normalising
    TakeOptions o; o.bits = 12; o.trimSilence = false; o.normalise = true; o.channels = RecChannels::Mono;
    Instrument ins;
    run (am, sine (440, 0.3f), mon, dec);
    CHECK (takeToInstrument (dec, dec, 16726, o, ins) && ins.rate == 16726);
    bool step16 = true; for (auto v : ins.data) step16 = step16 && (v % 16) == 0;
    CHECK (step16);
}

static void testRecorder()
{
    const double sr = 48000;
    auto block = [] (float v, int n) { return std::vector<float> ((size_t) n, v); };

    // MANUAL: records from the start, stops on STOP
    TakeRecorder r;
    r.arm (sr, 2.0, RecTrigger::Manual, 0.1f);
    CHECK (r.state() == TakeRecorder::State::Recording);
    auto a = block (0.25f, 512), b = block (-0.25f, 512);
    for (int i = 0; i < 10; ++i) r.process (a.data(), b.data(), 512, false);
    CHECK (r.frames() == 5120 && std::abs (r.takePeak (0) - 0.25f) < 1e-6f && r.takePeak (0) == 0.0f);
    (void) r.stop();
    CHECK (r.state() == TakeRecorder::State::Done);
    r.process (a.data(), b.data(), 512, false);              // (after STOP: nothing more)
    CHECK (r.frames() == 5120);
    std::vector<float> L, R;
    (void) r.takeAway (L, R);
    CHECK (L.size() == 5120 && R.size() == 5120 && R[100] == -0.25f && r.state() == TakeRecorder::State::Idle);

    // the limit: stops by itself, full
    r.arm (sr, 0.05, RecTrigger::Manual, 0.1f);              // 2400 frames
    for (int i = 0; i < 10; ++i) r.process (a.data(), b.data(), 512, false);
    CHECK (r.state() == TakeRecorder::State::Done && r.hitLimit() && r.frames() == 2400);
    r.reset();

    // THRESHOLD: waits, then starts at the first loud sample with ~20 ms of what came before
    r.arm (sr, 2.0, RecTrigger::Threshold, 0.5f, 0.02);
    auto quiet = block (0.01f, 512);
    for (int i = 0; i < 4; ++i) r.process (quiet.data(), quiet.data(), 512, false);
    CHECK (r.state() == TakeRecorder::State::Armed && r.frames() == 0);
    std::vector<float> hit ((size_t) 512, 0.01f);
    for (int i = 300; i < 512; ++i) hit[(size_t) i] = 0.9f;
    r.process (hit.data(), hit.data(), 512, false);
    std::printf ("threshold: %lld frames after the hit block (pre-roll %d + %d)\n", (long long) r.frames(), 960, 212);
    CHECK (r.state() == TakeRecorder::State::Recording && r.frames() == 960 + 212);
    (void) r.stop(); (void) r.takeAway (L, R);
    CHECK (L.size() == 1172 && L[959] == 0.01f && L[960] == 0.9f);   // the attack right after the pre-roll
    // THRESHOLD armed, STOP before anything: nothing recorded
    r.arm (sr, 2.0, RecTrigger::Threshold, 0.5f);
    (void) r.stop();
    CHECK (r.state() == TakeRecorder::State::Idle);

    // WITH PLAYBACK: from play to stop
    r.arm (sr, 2.0, RecTrigger::WithPlayback, 0.1f);
    r.process (a.data(), b.data(), 512, false);
    CHECK (r.state() == TakeRecorder::State::Armed);
    for (int i = 0; i < 3; ++i) r.process (a.data(), b.data(), 512, true);
    CHECK (r.state() == TakeRecorder::State::Recording && r.frames() == 1536);
    r.process (a.data(), b.data(), 512, false);
    CHECK (r.state() == TakeRecorder::State::Done && r.frames() == 1536);
    r.reset();

    // trim, normalise, channels, an Amiga rate
    std::vector<float> tl (48000, 0.0f), tr (48000, 0.0f);
    for (int i = 12000; i < 36000; ++i) { tl[(size_t) i] = 0.4f * std::sin (i * 0.05f); tr[(size_t) i] = 0.2f * std::sin (i * 0.05f); }
    int64_t s0 = 0, s1 = 0;
    findTrim (tl, tr, 0.001f, 96, s0, s1);
    std::printf ("trim: %lld .. %lld\n", (long long) s0, (long long) s1);
    CHECK (s0 >= 12000 - 96 - 2 && s0 <= 12000 - 96 + 2 && s1 >= 35990 && s1 <= 36000 + 96);
    TakeOptions o;
    Instrument ins;
    CHECK (takeToInstrument (tl, tr, sr, o, ins));
    int16_t mx = 0;
    for (auto v : ins.data) mx = std::max<int16_t> (mx, (int16_t) std::abs (v));
    std::printf ("kept: %zu frames, stereo %d, peak %d, rate %.0f\n", ins.data.size(), (int) ! ins.dataR.empty(), mx, ins.rate);
    CHECK (ins.data.size() > 23900 && ins.data.size() < 24300 && ! ins.dataR.empty() && mx > 32000 && ins.rate == 48000.0 && ins.natRate == 48000.0);
    o.channels = RecChannels::Mono; o.normalise = false; o.trimSilence = false;
    CHECK (takeToInstrument (tl, tr, sr, o, ins) && ins.dataR.empty() && ins.data.size() == 48000);
    CHECK (std::abs (ins.data[20000] - (int) std::lround (0.3f * std::sin (20000 * 0.05f) * 32767)) <= 2);
    o.channels = RecChannels::Right;
    CHECK (takeToInstrument (tl, tr, sr, o, ins) && std::abs (ins.data[20000] - (int) std::lround (0.2f * std::sin (20000 * 0.05f) * 32767)) <= 2);
    o.channels = RecChannels::Stereo; o.amigaRate = 16726;
    CHECK (takeToInstrument (tl, tr, sr, o, ins));
    std::printf ("Amiga rate: %zu frames at %.0f Hz\n", ins.data.size(), ins.rate);
    CHECK (std::abs ((double) ins.data.size() - 48000.0 * 16726.0 / 48000.0) < 3 && ins.rate == 16726.0 && ins.dataR.size() == ins.data.size());
    // a 15 kHz tone at 48k going to 16726 Hz: filtered away, not aliased down
    std::vector<float> hi (48000);
    for (int i = 0; i < 48000; ++i) hi[(size_t) i] = 0.8f * std::sin (2.0 * 3.14159265358979 * 15000.0 * i / 48000.0);
    const auto down = resample (hi, 48000, 16726);
    float rms = 0;
    for (size_t i = 1000; i < down.size(); ++i) rms += down[i] * down[i];
    rms = std::sqrt (rms / (float) (down.size() - 1000));
    std::printf ("15 kHz to 16726 Hz: rms %.4f (was 0.566)\n", rms);
    CHECK (rms < 0.05f);
    // all silence: nothing to keep
    std::vector<float> sil (1000, 0.0f);
    o.trimSilence = true;
    CHECK (! takeToInstrument (sil, sil, sr, o, ins));
}

static void testCapturePasses()
{
    // while playing, a take is one pass round the block: loops don't pile up on each other
    auto songHeap = std::make_unique<Song>(); Song& song = *songHeap; song.numTracks = 4;
    std::vector<bool> offs (kMaxInstruments, false);
    offs[1] = true;   // instrument 02: a plug-in (OFFs)
    auto ev = [] (double t, int note, bool on, double line, int pass, int ins = 0)
    { CapturedNote c; c.timeMs = t; c.note = note; c.on = on; c.instrument = ins; c.playing = true; c.line = line; c.block = 0; c.speed = 6; c.pass = pass; return c; };
    auto lines = [] (const CaptureResult& r) { std::string t; for (auto& p : r.places) t += std::to_string (p.line) + ":" + std::to_string (p.note) + " "; return t; };

    std::vector<CapturedNote> log;
    log.push_back (ev (100, 37, true, 4.0, 1));  log.push_back (ev (150, 37, false, 4.5, 1));   // pass 1: line 4
    log.push_back (ev (900, 41, true, 10.0, 2)); log.push_back (ev (950, 41, false, 10.5, 2));  // pass 2: line 10
    log.push_back (ev (1000, 44, true, 20.0, 2)); log.push_back (ev (1050, 44, false, 20.5, 2)); // pass 2: line 20
    // passes 3, 4, 5... nothing played: CAPTURE still takes pass 2
    auto r = placeCapture (song, log, 0, 0, 0, 125, 6, offs);
    std::printf ("capture passes: %s\n", lines (r).c_str());
    CHECK (r.played && r.places.size() == 2 && r.places[0].line == 10 && r.places[0].note == 41 && r.places[1].line == 20);

    // something played in a later pass: just that pass
    log.push_back (ev (5000, 49, true, 33.0, 6)); log.push_back (ev (5050, 49, false, 33.5, 6));
    r = placeCapture (song, log, 0, 0, 0, 125, 6, offs);
    CHECK (r.places.size() == 1 && r.places[0].line == 33 && r.places[0].note == 49);

    // a plug-in note held over the wrap: the OFF goes where it was let go, early in the block
    std::vector<CapturedNote> log2;
    log2.push_back (ev (100, 37, true, 60.0, 2, 1));
    log2.push_back (ev (400, 37, false, 2.0, 3, 1));
    r = placeCapture (song, log2, 0, 0, 0, 125, 6, offs);
    std::printf ("capture held over the wrap: %s\n", lines (r).c_str());
    CHECK (r.places.size() == 2 && r.places[0].line == 60 && r.places[1].note == kNoteOff && r.places[1].line == 2);

    // legato on a plug-in: let go just after the next note -> same track, no OFF between them
    {
        std::vector<CapturedNote> lg;
        lg.push_back (ev (100, 37, true, 4.0, 5, 1));
        lg.push_back (ev (500, 41, true, 8.0, 5, 1));      // pressed...
        lg.push_back (ev (520, 37, false, 8.2, 5, 1));     // ...then the old one let go
        lg.push_back (ev (900, 41, false, 12.0, 5, 1));
        // and a real gap: let go on line 16, the next note on line 20
        lg.push_back (ev (1300, 44, true, 14.0, 5, 1));
        lg.push_back (ev (1500, 44, false, 16.0, 5, 1));
        lg.push_back (ev (1900, 49, true, 20.0, 5, 1));
        lg.push_back (ev (2000, 49, false, 21.0, 5, 1));
        // let go exactly as the next note comes (same line)
        lg.push_back (ev (2100, 37, true, 24.0, 5, 1));
        lg.push_back (ev (2400, 37, false, 28.0, 5, 1));
        lg.push_back (ev (2401, 41, true, 28.0, 5, 1));
        lg.push_back (ev (2700, 41, false, 31.0, 5, 1));
        auto r = placeCapture (song, lg, 0, 0, 0, 125, 6, offs);
        std::string t;
        for (auto& p : r.places) t += std::to_string (p.line) + "/" + std::to_string (p.track) + ":" + (p.note == kNoteOff ? std::string ("OFF") : std::to_string (p.note)) + " ";
        std::printf ("capture legato: %s\n", t.c_str());
        int tracksUsed = 0, offAt8 = 0, offAt16 = 0, offAt28 = 0, offAt12 = 0;
        for (auto& p : r.places)
        {
            tracksUsed = std::max (tracksUsed, p.track + 1);
            if (p.note == kNoteOff && p.line == 8) ++offAt8;
            if (p.note == kNoteOff && p.line == 9) ++offAt8;
            if (p.note == kNoteOff && p.line == 12) ++offAt12;
            if (p.note == kNoteOff && p.line == 16) ++offAt16;
            if (p.note == kNoteOff && (p.line == 28 || p.line == 27)) ++offAt28;
        }
        CHECK (tracksUsed == 1);            // nothing pushed onto the next track
        CHECK (offAt8 == 0 && offAt28 == 0); // no OFFs that would cut / sit on the next note
        CHECK (offAt12 == 1 && offAt16 == 1); // the real releases keep theirs
        // NOTE-OFFS switched off: none at all
        auto r2 = placeCapture (song, lg, 0, 0, 0, 125, 6, offs, false, false);
        int offs2 = 0; for (auto& p : r2.places) if (p.note == kNoteOff) ++offs2;
        CHECK (offs2 == 0 && r2.places.size() == 6);
        // staccato: let go a line before the next note, well before it -> the OFF stays (a gap)
        std::vector<CapturedNote> st;
        st.push_back (ev (100, 37, true, 4.0, 5, 1));
        st.push_back (ev (520, 37, false, 7.2, 5, 1));
        st.push_back (ev (640, 41, true, 8.0, 5, 1));
        st.push_back (ev (900, 41, false, 10.0, 5, 1));
        auto r3 = placeCapture (song, st, 0, 0, 0, 125, 6, offs);
        int off7 = 0; for (auto& p : r3.places) if (p.note == kNoteOff && p.line == 7) ++off7;
        CHECK (off7 == 1);
        // let go just before the next note, on the line before -> legato, no OFF
        st[1] = ev (590, 37, false, 7.6, 5, 1);
        r3 = placeCapture (song, st, 0, 0, 0, 125, 6, offs);
        int offNear = 0; for (auto& p : r3.places) if (p.note == kNoteOff && (p.line == 7 || p.line == 8)) ++offNear;
        CHECK (offNear == 0);
    }

    // a release alone after the take doesn't start a new one
    std::vector<CapturedNote> log3 = log;
    log3.push_back (ev (9000, 49, false, 1.0, 9));
    r = placeCapture (song, log3, 0, 0, 0, 125, 6, offs);
    CHECK (r.places.size() == 1 && r.places[0].line == 33);
}

static void testChordDetect()
{
    const auto& t = defaultChordTable();
    auto m = [&] (std::vector<int> n, const ChordTable* tab = nullptr) { return matchChord (tab != nullptr ? *tab : t, n); };
    // root position, any octave
    auto a = m ({ 60, 64, 67 });
    CHECK (a.slot == 0x02 && a.root == 60 && a.exact);
    a = m ({ 67, 60, 64 });                       // (pressed in any order)
    CHECK (a.slot == 0x02 && a.root == 60);
    // inversions and spread voicings: their own slots, the root as the slot measures it
    a = m ({ 64, 67, 72 });                       // E G C: MAJ INV 1 on C
    CHECK (a.slot == 0x17 && a.root == 60 && a.exact);
    a = m ({ 55, 60, 63, 70 });                   // G C D# A#: MIN7 DROP 2 on C
    CHECK (a.slot == 0x1B && a.root == 60 && a.exact);
    a = m ({ 48, 55, 60 });                       // 5 OCT
    CHECK (a.slot == 0x1F && a.root == 48);
    a = m ({ 48, 55 });                           // two notes: a power chord
    CHECK (a.slot == 0x0F && a.root == 48);
    // C6 and Am7 are the same notes: C at the bottom -> C6, A at the bottom -> Am7
    a = m ({ 60, 64, 67, 69 });
    CHECK (a.slot == 0x0B && a.root == 60);
    a = m ({ 57, 60, 64, 67 });
    CHECK (a.slot == 0x03 && a.root == 57);
    // no exact voicing: by note names, flagged
    a = m ({ 48, 64, 67, 69 });                   // C low, E G A high: C6 by name
    std::printf ("chord detect by name: slot %02X root %d exact %d\n", a.slot, a.root, (int) a.exact);
    CHECK (a.slot == 0x0B && ! a.exact && a.root % 12 == 0 && std::abs (a.root - 48) <= 6);
    a = m ({ 60, 76, 79 });                       // C, then E G an octave up: MAJ by name
    CHECK (a.slot == 0x02 && ! a.exact && a.root == 60);
    // nothing in the table: no chord
    CHECK (! m ({ 60, 61, 62 }));
    CHECK (! m ({ 60 }));
    CHECK (! m ({ 60, 60 }));                     // (the same note twice is one note)
    // an emptied slot isn't matched
    ChordTable t2 = t;
    t2[0x02] = {};
    a = m ({ 60, 64, 67 }, &t2);
    CHECK (a.slot != 0x02);
    ChordTable none {};
    CHECK (! m ({ 60, 64, 67 }, &none));

    // pass counter: the player counts each time playback goes back to the start
    {
        auto psHeap = std::make_unique<Song>(); Song& ps = *psHeap; ps.numTracks = 4; ps.blocks[0].lines = 4; ps.speed = 1;
        auto plHeap = std::make_unique<Player>(); Player& pl = *plHeap; pl.setSampleRate (48000); pl.setSong (&ps);
        pl.playBlock (0);
        const int p0 = pl.playPos().pass;
        std::vector<float> L (480), R (480);
        int maxPass = p0;
        for (int i = 0; i < 200; ++i) { pl.render (L.data(), R.data(), 480); maxPass = std::max (maxPass, pl.playPos().pass); }
        std::printf ("player passes over 2 s of a 4-line block: %d\n", maxPass - p0);
        CHECK (maxPass - p0 >= 3);
    }

    // RECORD CHORD: a slot from played notes - the database's name and root when it's one of its voicings
    auto notesOf = [] (const ChordDef& d) { std::string t; for (int i = 0; i < d.count; ++i) t += std::to_string (d.notes[(size_t) i]) + " "; return t; };
    auto rc = chordFromNotes ({ 67, 60, 64 });
    std::printf ("record C E G: '%s' %s\n", rc.name.c_str(), notesOf (rc).c_str());
    CHECK (rc.name == "MAJ" && notesOf (rc) == "0 4 7 ");
    rc = chordFromNotes ({ 64, 67, 72 });
    std::printf ("record E G C: '%s' %s\n", rc.name.c_str(), notesOf (rc).c_str());
    CHECK (rc.name == "MAJ INV 1" && notesOf (rc) == "4 7 12 ");
    rc = chordFromNotes ({ 60, 64, 67, 69 });
    CHECK (rc.name == "6" && notesOf (rc) == "0 4 7 9 ");
    rc = chordFromNotes ({ 60, 61, 66 });                       // not in the database
    CHECK (rc.name == "USER" && notesOf (rc) == "0 1 6 ");
    rc = chordFromNotes ({ 50, 60, 61, 66, 50 });               // (a note twice counts once)
    CHECK (rc.name == "USER" && notesOf (rc) == "0 10 11 16 ");
    rc = chordFromNotes ({ 40, 42, 44, 46, 48, 50, 52, 54, 56, 58 });   // ten notes: the lowest eight
    CHECK (rc.count == 8 && rc.notes[7] == 14);
    CHECK (chordFromNotes ({ 60 }).empty() && chordFromNotes ({}).empty());
    // a matched slot works with the matcher: play it back in and it's found
    {
        ChordTable t3 {};
        t3[0x40] = chordFromNotes ({ 48, 55, 58, 63 });          // C G A# D#: USER
        t3[0x40].note = "VERSE PROG 1";
        auto mm = matchChord (t3, { 50, 57, 60, 65 });           // the same shape on D
        CHECK (mm.slot == 0x40 && mm.root == 50 && mm.exact);
    }

    // CAPTURE: notes on a plug-in played together -> one note + #xy, OFF when the last key goes
    auto songHeap = std::make_unique<Song>(); Song& song = *songHeap; song.numTracks = 4;
    std::vector<bool> offs (kMaxInstruments, false);
    offs[1] = true;
    auto on = [] (double tm, int note, int ins) { CapturedNote c; c.timeMs = tm; c.note = note; c.instrument = ins; c.on = true; c.speed = 6; return c; };
    auto off = [] (double tm, int note, int ins) { CapturedNote c; c.timeMs = tm; c.note = note; c.instrument = ins; c.on = false; c.speed = 6; return c; };
    std::vector<CapturedNote> log;
    log.push_back (on (1000, 60, 1)); log.push_back (on (1015, 64, 1)); log.push_back (on (1040, 67, 1));   // C major, 40 ms spread
    log.push_back (on (1240, 72, 1));                                                               // line 2: a single note
    log.push_back (off (1250, 72, 1));
    log.push_back (off (1300, 60, 1)); log.push_back (off (1310, 67, 1)); log.push_back (off (1480, 64, 1));   // last key at line 4
    log.push_back (on (1720, 60, 1)); log.push_back (on (1800, 64, 1)); log.push_back (on (1880, 67, 1));   // rolled, 80 ms apart: notes
    auto r = placeCapture (song, log, 0, 0, 0, 125, 6, offs, true);
    std::string got;
    for (auto& p : r.places) got += std::to_string (p.line) + ":" + std::to_string (p.track) + ":" + std::to_string (p.note) + ":" + std::to_string (p.chordSlot) + " ";
    std::printf ("capture chords: %s (chords %d)\n", got.c_str(), r.chords);
    CHECK (r.chords == 1);
    if (r.places.size() >= 2)
    {
        CHECK (r.places[0].line == 0 && r.places[0].track == 0 && r.places[0].note == 60 && r.places[0].chordSlot == 0x02);
        int chordOff = -1, single = -1, rolled = 0;
        for (auto& p : r.places)
        {
            if (p.note == kNoteOff && p.track == 0) chordOff = p.line;
            if (p.note == 72) single = p.track;
            if (p.line >= 6 && p.note != kNoteOff && p.chordSlot == 0) ++rolled;
        }
        CHECK (chordOff == 4);          // (1480 ms: line 4)
        CHECK (single == 1);            // (track 0 is held by the chord until line 4)
        CHECK (rolled == 3);
    }
    // detection off: the same notes go in one by one
    auto r3 = placeCapture (song, log, 0, 0, 0, 125, 6, offs, false);
    CHECK (r3.chords == 0);
    // a sample instrument: no detection
    for (auto& c : log) c.instrument = 0;
    auto r4 = placeCapture (song, log, 0, 0, 0, 125, 6, offs, true);
    CHECK (r4.chords == 0);
    // no free effect column on the chord's cell: notes one by one
    song.blocks[0].at (0, 0) = { 0, 0, 1, 0x10 };
    song.blocks[0].at (0, 0).cmd2 = 2; song.blocks[0].at (0, 0).param2 = 0x10;
    for (auto& c : log) c.instrument = 1;
    auto r5 = placeCapture (song, log, 0, 0, 0, 125, 6, offs, true);
    std::string got5;
    for (auto& p : r5.places) got5 += std::to_string (p.line) + ":" + std::to_string (p.track) + ":" + std::to_string (p.note) + ":" + std::to_string (p.chordSlot) + " ";
    std::printf ("capture chord, fx full: %s\n", got5.c_str());
    CHECK (r5.chords == 1 && r5.places[0].track == 1 && r5.places[0].chordSlot == 0x02);
}

// v0.25: EQ points (add by place, types, the 8 limit, old songs' bands), UTILITY, spectrum tap and FFT
static void testEqPointsAndUtility()
{
    const double kPiT = 3.14159265358979;
    {
        ChannelEq eq;
        CHECK (eq.points() == 0 && ! eq.anyOn());
        const int a = eq.add (1000.0f, 6.0f), b = eq.add (50.0f, -3.0f), c = eq.add (12000.0f, 4.0f);
        CHECK (a == 0 && b == 1 && c == 2);
        CHECK (eq.band[a].type == EqType::Bell && eq.band[b].type == EqType::LowShelf && eq.band[c].type == EqType::HighShelf);
        CHECK (eq.band[a].freq == 1000.0f && eq.band[a].gain == 6.0f && eq.band[a].q == 1.0f && eq.band[a].active());
        CHECK (eqTypeForFreq (79.0f) == EqType::LowShelf && eqTypeForFreq (80.0f) == EqType::Bell && eqTypeForFreq (10001.0f) == EqType::HighShelf);
        CHECK (std::abs (ChannelEqProcessor::responseDb (eq, 1000, 48000) - 6.0) < 0.6);
        // clamped to the graph
        ChannelEq e2; const int k = e2.add (5.0f, 40.0f);
        CHECK (e2.band[k].freq == kEqMinHz && e2.band[k].gain == kEqMaxDb);
        // 8 at most
        for (int i = 3; i < kEqBands; ++i) CHECK (eq.add (300.0f + i * 100.0f, 1.0f) == i);
        CHECK (eq.points() == 8 && eq.add (500.0f, 1.0f) == -1);
        // remove, and putting it back restores it exactly (what undo does)
        const ChannelEq before = eq;
        eq.remove (4);
        CHECK (eq.points() == 7 && ! eq.band[4].used);
        CHECK (eq.add (777.0f, 2.0f) == 4);   // (the free slot is reused)
        eq.band[4] = before.band[4];
        bool same = true; for (int i = 0; i < kEqBands; ++i) same = same && eq.band[i] == before.band[i];
        CHECK (same);
        // a low-pass cuts above, a high-pass below
        ChannelEq lp; lp.band[0] = { true, true, EqType::LowPass, 1000.0f, 0.0f, 1.0f };
        CHECK (ChannelEqProcessor::responseDb (lp, 100, 48000) > -0.5 && ChannelEqProcessor::responseDb (lp, 10000, 48000) < -35);
        std::printf ("EQ points: 8 max, LP 1k: 100 Hz %.2f dB, 10 kHz %.1f dB\n", ChannelEqProcessor::responseDb (lp, 100, 48000), ChannelEqProcessor::responseDb (lp, 10000, 48000));
    }
    {
        // a v0.24 song's five bands: the ones on become points where they were, and sound the same
        ChannelEq old;
        old.band[0] = eqBandFromOld (0, true, 40.0f, 5.0f, 0.7f);    // HIGH-PASS (gain not used)
        old.band[1] = eqBandFromOld (1, false, 120.0f, 0.0f, 0.7f);  // off: not a point
        old.band[2] = eqBandFromOld (2, true, 500.0f, -4.0f, 2.0f);
        old.band[4] = eqBandFromOld (4, true, 8000.0f, 3.0f, 0.7f);
        CHECK (old.points() == 3 && ! old.band[1].used);
        CHECK (old.band[0].type == EqType::HighPass && old.band[0].gain == 0.0f && old.band[2].type == EqType::Bell && old.band[4].type == EqType::HighShelf);
        // the old high-pass was a 2nd-order Butterworth: -3 dB at its frequency
        const double hp40 = ChannelEqProcessor::responseDb (old, 40, 48000);
        CHECK (hp40 < -2.5 && hp40 > -3.7);
        CHECK (std::abs (ChannelEqProcessor::responseDb (old, 500, 48000) - (-4.0)) < 0.5);
        CHECK (std::abs (ChannelEqProcessor::responseDb (old, 20000, 48000) - 3.0) < 0.5);
    }
    {
        // UTILITY
        const int n = 48000;
        auto tone = [&] (double hz, float l, float r, std::vector<float>& L, std::vector<float>& R)
        {
            L.assign ((size_t) n, 0.0f); R.assign ((size_t) n, 0.0f);
            for (int i = 0; i < n; ++i) { const float v = (float) std::sin (2 * kPiT * hz * i / 48000.0); L[(size_t) i] = v * l; R[(size_t) i] = v * r; }
        };
        auto rms = [&] (const std::vector<float>& v) { double e = 0; for (int i = n / 2; i < n; ++i) e += v[(size_t) i] * v[(size_t) i]; return std::sqrt (e / (n / 2)); };
        std::vector<float> L, R;
        StereoUtility u; u.prepare (48000);
        tone (440, 0.8f, 0.2f, L, R); u.process (L.data(), R.data(), n, 0.0f, 0);
        double diff = 0; for (int i = 0; i < n; ++i) diff = std::max (diff, (double) std::abs (L[(size_t) i] - R[(size_t) i]));
        CHECK (diff < 1e-6);
        tone (440, 0.8f, 0.2f, L, R); u.process (L.data(), R.data(), n, 2.0f, 0);
        // side was 0.3, mid 0.5: at 200% side 0.6 -> L 1.1, R -0.1
        CHECK (std::abs (rms (L) / (1.1 / std::sqrt (2.0)) - 1.0) < 0.01 && std::abs (rms (R) / (0.1 / std::sqrt (2.0)) - 1.0) < 0.02);
        tone (440, 0.8f, 0.2f, L, R); const auto L0 = L; u.process (L.data(), R.data(), n, 1.0f, 0);
        CHECK (L == L0);   // the defaults change nothing
        // MONO BELOW 120 Hz: a 50 Hz tone on the left only comes out on both; a 2 kHz one stays left
        StereoUtility m; m.prepare (48000);
        tone (50, 1.0f, 0.0f, L, R); m.process (L.data(), R.data(), n, 1.0f, 120);
        const double lo = rms (R) / rms (L);
        m.reset();
        tone (2000, 1.0f, 0.0f, L, R); m.process (L.data(), R.data(), n, 1.0f, 120);
        const double hi = rms (R) / rms (L);
        // and the two halves add back flat: a mono 120 Hz tone keeps its level
        m.reset();
        tone (120, 0.5f, 0.5f, L, R); m.process (L.data(), R.data(), n, 1.0f, 120);
        const double flat = rms (L) / (0.5 / std::sqrt (2.0));
        std::printf ("UTILITY: mono below 120 Hz: 50 Hz R/L %.3f, 2 kHz R/L %.4f, 120 Hz mono level x%.3f\n", lo, hi, flat);
        CHECK (lo > 0.9 && hi < 0.01 && std::abs (flat - 1.0) < 0.01);
        // STEEP (LR8, 48 dB/oct): the 50 Hz tone fully mono, the halves still add back flat
        StereoUtility st; st.prepare (48000);
        tone (50, 1.0f, 0.0f, L, R); st.process (L.data(), R.data(), n, 1.0f, 120, true);
        const double lo8 = rms (R) / rms (L);
        st.reset();
        tone (2000, 1.0f, 0.0f, L, R); st.process (L.data(), R.data(), n, 1.0f, 120, true);
        const double hi8 = rms (R) / rms (L);
        st.reset();
        tone (120, 0.5f, 0.5f, L, R); st.process (L.data(), R.data(), n, 1.0f, 120, true);
        const double flat8 = rms (L) / (0.5 / std::sqrt (2.0));
        std::printf ("UTILITY steep: 50 Hz R/L %.4f, 2 kHz R/L %.5f, 120 Hz mono level x%.3f\n", lo8, hi8, flat8);
        CHECK (lo8 > 0.995 && hi8 < 0.001 && std::abs (flat8 - 1.0) < 0.01);
    }
    {
        // UTILITY in the player: WIDTH 0 on a stereo sample makes left = right
        auto sHeap = std::make_unique<Song> (oneShot (square (100, 4800))); Song& s = *sHeap;
        s.instruments[0].dataR = s.instruments[0].data;
        for (auto& v : s.instruments[0].dataR) v = (int16_t) (v / 4);
        s.blocks[0].at (0, 0) = { 37, 1, 0, 0 };
        std::vector<float> R;
        auto L = renderMix (s, 9600, false, PaulaOptions::Model::Clean, &R);
        double d0 = 0; for (int i = 2000; i < 9600; ++i) d0 = std::max (d0, (double) std::abs (L[(size_t) i] - R[(size_t) i]));
        s.instruments[0].utilWidth = 0.0f;
        CHECK (s.instruments[0].hasUtility());
        L = renderMix (s, 9600, false, PaulaOptions::Model::Clean, &R);
        double d1 = 0, e = 0; for (int i = 2000; i < 9600; ++i) { d1 = std::max (d1, (double) std::abs (L[(size_t) i] - R[(size_t) i])); e += std::abs (L[(size_t) i]); }
        std::printf ("UTILITY in the player: L-R %.3f, at width 0 %.2e\n", d0, d1);
        CHECK (d0 > 0.05 && d1 < 1e-5 && e > 10);
        // not on MIDI out / CV out instruments
        s.instruments[0].plugin = s.instruments[0].cvOut = true;
        CHECK (! s.instruments[0].hasUtility());
    }
    {
        // the spectrum: an instrument's tap gets its sound while playing; the FFT finds the tone
        auto sHeap = std::make_unique<Song> (oneShot (square (100, 4800))); Song& s = *sHeap;
        s.blocks[0].at (0, 0) = { 37, 1, 0, 0 };
        auto pp = std::make_unique<Player>();   // (on the heap: a Player is big)
        Player& p = *pp; p.setSampleRate (48000); p.setSong (&s);
        p.insTap.source = 0;
        p.mixer().chTap.source = 0;
        p.forceMixPath = true; p.mixer().syncEffectsNow (s.mixer);
        std::vector<float> L (4096), R (4096);
        p.render (L.data(), R.data(), 4096);   // stopped: nothing
        CHECK (p.insTap.count() == 0 && p.mixer().chTap.count() == 0);
        p.playBlock (0);
        for (int k = 0; k < 4; ++k) p.render (L.data(), R.data(), 4096);
        CHECK (p.insTap.count() >= 8192 && p.mixer().chTap.count() >= 8192);
        std::vector<float> buf (4096);
        CHECK (p.insTap.read (buf.data(), 4096) == 4096);
        float pk = 0; for (float v : buf) pk = std::max (pk, std::abs (v));
        CHECK (pk > 0.05f);
        // another instrument: nothing
        auto qq = std::make_unique<Player>();
        Player& q = *qq; q.setSampleRate (48000); q.setSong (&s); q.insTap.source = 5; q.playBlock (0);
        q.render (L.data(), R.data(), 4096);
        float qpk = 0; const int got = q.insTap.read (buf.data(), 4096);
        for (int i = 0; i < got; ++i) qpk = std::max (qpk, std::abs (buf[(size_t) i]));
        CHECK (got == 4096 && qpk == 0.0f);

        std::vector<float> sine (4096), db;
        for (int i = 0; i < 4096; ++i) sine[(size_t) i] = 0.5f * (float) std::sin (2 * kPiT * 1000.0 * i / 48000.0);
        spectrumDb (sine.data(), 4096, db);
        int best = 0; for (int k = 1; k < (int) db.size(); ++k) if (db[(size_t) k] > db[(size_t) best]) best = k;
        const double hz = best * 48000.0 / 4096;
        std::printf ("spectrum: 1 kHz sine peaks at %.0f Hz, %.1f dB; 5 kHz %.1f dB\n", hz, db[(size_t) best], db[(size_t) (5000 * 4096 / 48000)]);
        CHECK (std::abs (hz - 1000.0) < 12.0 && db[(size_t) best] > -8.0 && db[(size_t) best] < -4.0 && db[(size_t) (5000 * 4096 / 48000)] < -60.0);
    }
}

// v0.26: COMBINE: positions' blocks one after another in a new block, in their place
// (Beta 3: PF-015) PURGE UNUSED INSTRUMENTS against a model: everything that names an instrument - cells, $xx, automation
// lanes, AUTO knobs, modulator routes, MACRO routes, knobs, GRANULAR's SAMPLE - names the same instrument afterwards,
// and each instrument keeps its own inserts and MACROs.
static void testInstrumentPurge()
{
    uint32_t seed = 0xBEEF123u;
    auto rnd = [&] (int n) { seed = seed * 1664525u + 1013904223u; return (int) ((seed >> 8) % (uint32_t) std::max (1, n)); };
    int purged = 0, renumberedOnly = 0;
    for (int round = 0; round < 250; ++round)
    {
        auto sHeap = std::make_unique<Song>(); Song& s = *sHeap;
        const int span = 4 + rnd (58);                       // instruments in 01 .. span
        std::vector<int> loaded;
        for (int i = 0; i < span; ++i)
            if (rnd (3) != 0)
            {
                auto& in = s.instruments[(size_t) i];
                in.name = "I" + std::to_string (i);
                if (rnd (4) != 0) in.data.assign (16, (int16_t) i);
                s.mixer.inst[i][0].type = FxType::Delay; s.mixer.inst[i][0].p[0] = (float) i;      // (its own insert, marked)
                s.mixer.instMacro[i][1].value = (float) i / 100.0f;
                if (rnd (3) == 0) { s.mixer.instMacro[i][0].route[0].target = instrumentSlot (i, 1); s.mixer.instMacro[i][0].route[0].param = 2; }   // (a MACRO on its own insert)
                if (rnd (4) == 0) { in.knobs[0].target = kAutoInstrumentBase + i; in.knobs[0].param = 3; }
                loaded.push_back (i);
            }
        if (loaded.empty()) continue;
        auto pick = [&] { return loaded[(size_t) rnd ((int) loaded.size())]; };
        s.blocks.resize ((size_t) (1 + rnd (5)));
        for (auto& b : s.blocks)
        {
            b.lines = 8 + rnd (56);
            for (int n = 0; n < 12; ++n)
            {
                auto& c = b.at (rnd (kMaxLines), rnd (kMaxTracks));        // (some past the block's length)
                c.note = 30; c.instr = (uint8_t) (rnd (6) == 0 ? 1 + rnd (kMaxInstruments) : pick() + 1);   // (now and then an empty slot's number)
                if (rnd (5) == 0) { c.cmd = kCmdTable; c.param = (uint8_t) (pick() + 1); }
                if (rnd (7) == 0) { c.cmd2 = kCmdTable; c.param2 = (uint8_t) (pick() + 1); }
                if (rnd (9) == 0) { c.cmd = 12; c.param = (uint8_t) (pick() + 1); }   // (a volume command that happens to hold the same number: not a reference)
            }
            for (int n = rnd (3); n > 0; --n)
            {
                AutoLane lane; const int i = pick(), k = rnd (4);
                lane.target = k == 0 ? instrumentSlot (i, rnd (kInstInserts)) : k == 1 ? kAutoInstrumentBase + i : k == 2 ? kInstMacroBase + i * kInstMacros + rnd (kInstMacros) : rnd (kMixerSlots);
                lane.param = rnd (5); lane.points.push_back ({ 1.0f, 0.3f });
                b.lanes.push_back (lane);
            }
        }
        if (rnd (2)) { s.mixer.trackAuto[rnd (kMixTracks)][rnd (2)].target = kAutoInstrumentBase + pick(); }
        if (rnd (2)) { auto& r = s.mixer.mods.mod[rnd (kMods)].route[rnd (kModRoutes)]; r.target = rnd (2) ? instrumentSlot (pick(), 0) : kInstMacroBase + pick() * kInstMacros + 2; r.param = 1; }
        if (rnd (2)) { auto& r = s.mixer.mods.mod[rnd (kMods)].route[rnd (kModRoutes)]; r.target = kModStripBase + rnd (kMixTracks); r.param = 0; }   // (a track's: not an instrument's)
        if (rnd (3) == 0) s.instruments[(size_t) pick()].layerFrom = rnd (4);
        if (rnd (3) == 0) s.instruments[(size_t) pick()].table.rows[0].cmd = kCmdTable, s.instruments[(size_t) loaded.front()].table.rows[0].param = (uint8_t) (pick() + 1);
        int grainAt = -1;
        if (rnd (3) == 0)
        {
            grainAt = pick(); const int src = rnd (3) == 0 ? grainAt : pick();
            auto& g = s.instruments[(size_t) grainAt];
            const auto nm = g.name; makeBuiltin (g, kGrainKey); g.name = nm;
            auto v = readBuiltinState (g); v[(size_t) grain::SampleSlot] = (float) (src + 1); writeBuiltinState (g, v);
            if (src != grainAt) s.instruments[(size_t) src].data.assign (16, 1);
            if (rnd (2)) s.blocks[0].at (0, 0).instr = (uint8_t) (grainAt + 1);   // (sometimes the GRANULAR itself is played)
        }
        // the model: what each reference names (an instrument by its name; "" = an empty slot)
        auto nameOf = [] (const Song& x, int number) { return number >= 1 && number <= kMaxInstruments ? x.instruments[(size_t) number - 1].name : std::string ("-"); };
        auto targetName = [&] (const Song& x, int target) -> std::string
        {
            if (target >= kInstMacroBase && target < kInstMacroBase + kMixInstruments * kInstMacros) return "macro " + std::to_string ((target - kInstMacroBase) % kInstMacros) + " of " + x.instruments[(size_t) ((target - kInstMacroBase) / kInstMacros)].name;
            if (target >= kAutoInstrumentBase && target < kAutoInstrumentBase + kMaxInstruments) return "instrument " + x.instruments[(size_t) (target - kAutoInstrumentBase)].name;
            if (isInstrumentSlot (target)) return "insert " + std::to_string (insertOfSlot (target)) + " of " + x.instruments[(size_t) instrumentOfSlot (target)].name;
            return "other " + std::to_string (target);
        };
        auto model = [&] (const Song& x)
        {
            std::vector<std::string> m;
            for (const auto& b : x.blocks)
            {
                for (const auto& row : b.rows) for (const auto& c : row)
                    if (c.note || c.instr || c.cmd || c.cmd2) m.push_back (nameOf (x, c.instr) + "/" + (c.cmd == kCmdTable ? "$" + nameOf (x, c.param) : std::to_string (c.cmd) + ":" + std::to_string (c.param)) + "/" + (c.cmd2 == kCmdTable ? "$" + nameOf (x, c.param2) : std::to_string (c.cmd2)));
                for (const auto& l : b.lanes) m.push_back ("lane " + targetName (x, l.target) + " p" + std::to_string (l.param));
            }
            for (const auto& tr : x.mixer.trackAuto) for (const auto& k : tr) if (k.target >= 0) m.push_back ("auto " + targetName (x, k.target));
            for (const auto& md : x.mixer.mods.mod) for (const auto& r : md.route) if (r.target >= 0) m.push_back ("mod " + targetName (x, r.target));
            return m;
        };
        // each kept instrument, by name: its sample, insert, MACRO, own routes, layer, table reference, GRANULAR source
        auto own = [&] (const Song& x)
        {
            std::vector<std::string> m;
            for (int i = 0; i < kMaxInstruments; ++i)
            {
                const auto& in = x.instruments[(size_t) i];
                if (in.name.empty()) continue;
                std::string line = in.name + " data " + std::to_string (in.data.size()) + " fx " + std::to_string ((int) x.mixer.inst[i][0].p[0]) + " macro " + std::to_string ((int) std::lround (x.mixer.instMacro[i][1].value * 100.0f))
                                 + " layer " + std::to_string (in.layerFrom);
                if (x.mixer.instMacro[i][0].route[0].target >= 0) line += " own-macro " + targetName (x, x.mixer.instMacro[i][0].route[0].target);
                if (in.knobs[0].target >= 0) line += " knob " + targetName (x, in.knobs[0].target);
                if (in.table.rows[0].cmd == kCmdTable) line += " table $" + nameOf (x, in.table.rows[0].param);
                if (in.pluginKey == kGrainKey) line += " grain " + nameOf (x, (int) std::lround (readBuiltinState (in)[(size_t) grain::SampleSlot]));
                m.push_back (line);
            }
            return m;
        };
        const auto originalHeap = std::make_unique<const Song> (s); const Song& original = *originalHeap;
        const auto plan = planInstrumentPurge (s);
        // the plan lists only instruments nothing names; what is kept closes up in order from 01
        const auto before = model (s);
        int next = 0; bool order = true;
        for (int i = 0; i < kMaxInstruments; ++i) if (plan.newIndex[(size_t) i] >= 0) order = order && plan.newIndex[(size_t) i] == next++;
        CHECK (order && next == plan.kept);
        for (int u : plan.unused) CHECK (plan.newIndex[(size_t) u] == -1 && ! original.instruments[(size_t) u].name.empty());
        const bool changes = ! plan.unused.empty() || plan.renumbered > 0;
        CHECK (applyInstrumentPurge (s, plan) == changes);
        if (! changes) { CHECK (model (s) == before); continue; }
        if (plan.unused.empty()) ++renumberedOnly; else ++purged;
        CHECK (model (s) == before);                              // every reference names what it did
        CHECK (checkInstrumentReferences (s).empty());
        // each kept instrument is whole; each purged one is gone; nothing else appeared
        auto ownBefore = own (original), ownAfter = own (s);
        std::vector<std::string> expect;
        for (const auto& line : ownBefore)
        {
            bool gone = false;
            for (int u : plan.unused) gone = gone || line.rfind (original.instruments[(size_t) u].name + " ", 0) == 0;
            if (! gone) expect.push_back (line);
        }
        CHECK (ownAfter == expect);
        for (int i = plan.kept; i < kMaxInstruments; ++i) CHECK (! instrumentHoldsSomething (s.instruments[(size_t) i]) && s.mixer.inst[i][0].type == FxType::None && s.mixer.instMacro[i][0].route[0].target < 0);
        // done once, nothing more to do; an old plan is refused
        const auto again = planInstrumentPurge (s);
        CHECK (again.unused.empty() && again.renumbered == 0 && ! applyInstrumentPurge (s, again));
        auto otherHeap = std::make_unique<Song> (original); Song& other = *otherHeap; other.blocks[0].at (1, 1).instr = (uint8_t) (plan.unused.empty() ? 63 : plan.unused.front() + 1); other.blocks[0].at (1, 1).note = 30;
        const auto otherBefore = model (other);
        if (! plan.unused.empty()) CHECK (! applyInstrumentPurge (other, plan) && model (other) == otherBefore);   // (it is played now: the old plan would lose it)
    }
    CHECK (purged > 120 && renumberedOnly > 3);
    // the check finds what is wrong
    auto badHeap = std::make_unique<Song>(); Song& bad = *badHeap; bad.blocks[0].at (0, 0).instr = 200; AutoLane l; l.target = 9999; l.param = 0; bad.blocks[0].lanes.push_back (l);
    CHECK (checkInstrumentReferences (bad).size() == 2);
}

// (Beta 3: PF-016) PURGE UNUSED BLOCKS against a model: what every position and every phrase plays is the same before
// and after; nothing the song plays is lost; every number left is a block the song has.
static void testBlockPurge()
{
    uint32_t seed = 0x1234567u;
    auto rnd = [&] (int n) { seed = seed * 1664525u + 1013904223u; return (int) ((seed >> 8) % (uint32_t) std::max (1, n)); };
    int purges = 0;
    for (int round = 0; round < 300; ++round)
    {
        auto sHeap = std::make_unique<Song>(); Song& s = *sHeap;
        const int nb = 1 + rnd (40);
        s.blocks.resize ((size_t) nb);
        for (int b = 0; b < nb; ++b)
        {
            auto& blk = s.blocks[(size_t) b];
            blk.lines = 1 + rnd (64);
            const int kind = rnd (4);   // some empty, some named only, some with notes
            if (kind >= 2) { blk.at (0, 0).note = (uint8_t) (1 + b % 90); blk.at (blk.lines - 1, 3).param = (uint8_t) b; blk.at (0, 5).instr = (uint8_t) (1 + b % 60); }
            if (kind == 1 || kind == 3) blk.name = "N" + std::to_string (b);
        }
        s.sequence.clear();
        const int len = 1 + rnd (30);
        for (int p = 0; p < len; ++p) s.sequence.push_back (rnd (nb) < nb / 2 + 1 ? rnd (std::max (1, nb / 2)) : rnd (nb));
        for (int i = 0; i < 6; ++i)
            if (rnd (3) == 0) { Phrase ph; ph.block = rnd (nb); ph.track = rnd (8); s.instruments[(size_t) rnd (kMaxInstruments)].phrases.push_back (ph); }
        s.sections = { { 0, "A" } };
        // the model: for each position and each phrase, a copy of the block it plays
        auto played = [] (const Song& x)
        {
            std::vector<std::tuple<int, std::string, int, int, int>> out;   // (lines, name, three marker cells)
            auto sig = [&] (const Block& b) { return std::make_tuple (b.lines, b.name, (int) b.at (0, 0).note, (int) b.at (b.lines - 1, 3).param, (int) b.at (0, 5).instr); };
            for (int b : x.sequence) out.push_back (sig (x.blocks[(size_t) x.safeBlock (b)]));
            for (const auto& in : x.instruments) for (const auto& ph : in.phrases) out.push_back (sig (x.blocks[(size_t) ph.block]));
            return out;
        };
        const auto before = played (s);
        const auto originalHeap = std::make_unique<const Song> (s); const Song& original = *originalHeap;
        for (bool onlyEmpty : { true, false })
        {
            auto wHeap = std::make_unique<Song> (original); Song& w = *wHeap;
            const auto plan = planBlockPurge (w, onlyEmpty);
            // the plan: everything listed is unplayed (and empty, when asked); the numbers close up in order
            std::vector<bool> used ((size_t) nb, false);
            for (int b : w.sequence) used[(size_t) b] = true;
            for (const auto& in : w.instruments) for (const auto& ph : in.phrases) used[(size_t) ph.block] = true;
            int expect = 0, next = 0; bool planOk = true;
            for (int b = 0; b < nb; ++b)
            {
                const bool goes = ! used[(size_t) b] && (! onlyEmpty || blockIsEmpty (w.blocks[(size_t) b]));
                if (goes) { ++expect; planOk = planOk && plan.newNumber[(size_t) b] == -1 && std::find (plan.unused.begin(), plan.unused.end(), b) != plan.unused.end(); }
                else planOk = planOk && plan.newNumber[(size_t) b] == next++;
            }
            CHECK (planOk && (int) plan.unused.size() == expect && plan.kept == nb - expect);
            const int gone = applyBlockPurge (w, plan);
            CHECK (gone == expect && (int) w.blocks.size() == nb - expect);
            CHECK (played (w) == before);                       // the music is what it was
            CHECK (checkBlockReferences (w).empty());
            CHECK (w.sequence.size() == original.sequence.size() && w.sections.size() == 1);
            // nothing left to purge the same way; a second go changes nothing
            const auto again = planBlockPurge (w, onlyEmpty);
            CHECK (again.unused.empty() && applyBlockPurge (w, again) == 0 && played (w) == before);
            // kept blocks stay in their order (a kept block's content is found at its new number)
            for (int b = 0; b < nb; ++b)
                if (plan.newNumber[(size_t) b] >= 0) CHECK (w.blocks[(size_t) plan.newNumber[(size_t) b]].lines == original.blocks[(size_t) b].lines && w.blocks[(size_t) plan.newNumber[(size_t) b]].name == original.blocks[(size_t) b].name);
            if (gone > 0) ++purges;
            // a plan made for another song is refused: nothing changes
            auto otherHeap = std::make_unique<Song> (original); Song& other = *otherHeap; other.blocks.push_back (Block {});
            CHECK (applyBlockPurge (other, plan) == 0 && other.blocks.size() == (size_t) nb + 1);
            // a plan that would take a block something plays is refused (the song changed after the plan was made)
            if (! plan.unused.empty())
            {
                auto changedHeap = std::make_unique<Song> (original); Song& changed = *changedHeap; changed.sequence.push_back (plan.unused.front());
                CHECK (applyBlockPurge (changed, plan) == 0 && (int) changed.blocks.size() == nb);
            }
        }
    }
    CHECK (purges > 200);
    // the reference check finds what is wrong
    auto badHeap = std::make_unique<Song>(); Song& bad = *badHeap; bad.blocks.resize (2); bad.sequence = { 0, 5 }; Phrase ph; ph.block = 9; bad.instruments[3].phrases.push_back (ph);
    CHECK (checkBlockReferences (bad).size() == 2);
    // a song whose only block is unplayed-by-nothing keeps it
    auto oneHeap = std::make_unique<Song>(); Song& one = *oneHeap; one.blocks.resize (1); one.sequence = { 0 };
    CHECK (planBlockPurge (one).unused.empty());
}

// (Beta 3: PF-001 / PF-002 / PF-014, PG-001) runs of song positions: cut / copy / paste / move with their section
// dividers, against a model in which every position carries the name of the section it is in.
static void testPositionRuns()
{
    using Secs = std::vector<SongSection>;
    // the model: each position's (block, section name)
    auto label = [] (const std::vector<int>& seq, const Secs& secs)
    {
        std::vector<std::pair<int, std::string>> out;
        for (int p = 0; p < (int) seq.size(); ++p)
        {
            std::string name;
            for (const auto& s : secs) if (s.pos <= p) name = s.name;
            out.push_back ({ seq[(size_t) p], name });
        }
        return out;
    };
    const std::vector<int> seq0 { 0, 1, 2, 3, 4, 5, 6, 7 };
    const Secs secs0 { { 0, "INTRO" }, { 2, "VERSE" }, { 5, "CHORUS" } };
    // copy: the blocks and the dividers inside, counted from the run's start
    {
        const auto c = copyPositions (seq0, secs0, 2, 5);
        CHECK ((c.blocks == std::vector<int> { 2, 3, 4, 5 }));
        CHECK (c.sections.size() == 2 && c.sections[0].pos == 0 && c.sections[0].name == "VERSE" && c.sections[1].pos == 3 && c.sections[1].name == "CHORUS");
        CHECK (copyPositions (seq0, secs0, 5, 2).blocks == c.blocks);   // (either way round)
        CHECK (copyPositions (seq0, secs0, 9, 12).empty());
    }
    // cut a whole section, paste it back: the song is what it was
    {
        auto seq = seq0; auto secs = secs0;
        const auto c = copyPositions (seq, secs, 2, 4);
        CHECK (removePositions (seq, secs, 2, 4));
        CHECK ((seq == std::vector<int> { 0, 1, 5, 6, 7 }));
        CHECK (secs.size() == 2 && secs[1].pos == 2 && secs[1].name == "CHORUS");   // (VERSE went with its music)
        CHECK (insertPositions (seq, secs, 2, c, 999));
        CHECK (label (seq, secs) == label (seq0, secs0));
    }
    // every position stays in its section when a marked run is pasted into the middle of another section
    {
        auto seq = seq0; auto secs = secs0;
        const auto c = copyPositions (seq, secs, 5, 6);     // CHORUS x2
        CHECK (insertPositions (seq, secs, 3, c, 999));     // into the middle of VERSE
        const auto got = label (seq, secs);
        CHECK ((seq == std::vector<int> { 0, 1, 2, 5, 6, 3, 4, 5, 6, 7 }));
        CHECK (got[2].second == "VERSE" && got[3].second == "CHORUS" && got[4].second == "CHORUS");
        CHECK (got[5].second == "VERSE" && got[6].second == "VERSE" && got[7].second == "CHORUS");   // (the rest of VERSE is still VERSE)
    }
    // a run with no divider of its own joins the section it is put into; nothing else changes section
    {
        auto seq = seq0; auto secs = secs0;
        const auto c = copyPositions (seq, secs, 3, 4);     // (inside VERSE: no divider)
        CHECK (c.sections.empty());
        CHECK (insertPositions (seq, secs, 6, c, 999));
        const auto got = label (seq, secs);
        CHECK (got[6].first == 3 && got[6].second == "CHORUS" && got[8].first == 6 && got[8].second == "CHORUS" && secs.size() == 3);
    }
    // in front of the song: a marked run becomes the first section, and the old first section keeps its name
    {
        auto seq = seq0; auto secs = secs0;
        const auto c = copyPositions (seq, secs, 5, 5);
        CHECK (insertPositions (seq, secs, 0, c, 999));
        const auto got = label (seq, secs);
        CHECK (got[0].second == "CHORUS" && got[1].second == "INTRO" && got[2].second == "INTRO" && got[3].second == "VERSE");
        // ... and an unmarked one joins the first section
        auto seq2 = seq0; auto secs2 = secs0;
        CHECK (insertPositions (seq2, secs2, 0, copyPositions (seq0, secs0, 3, 3), 999));
        CHECK (label (seq2, secs2)[0].second == "INTRO" && label (seq2, secs2)[1].second == "INTRO" && secs2.size() == 3);
    }
    // at the end; the limit; a song keeps one position
    {
        auto seq = seq0; auto secs = secs0;
        CHECK (insertPositions (seq, secs, (int) seq.size(), copyPositions (seq0, secs0, 0, 1), 999));
        CHECK (seq.size() == 10 && label (seq, secs)[8].second == "INTRO" && label (seq, secs)[7].second == "CHORUS");
        auto seq2 = seq0; auto secs2 = secs0;
        CHECK (! insertPositions (seq2, secs2, 0, copyPositions (seq0, secs0, 0, 1), 9) && seq2 == seq0);
        CHECK (! removePositions (seq2, secs2, 0, 7) && seq2 == seq0 && secs2.size() == 3);
        CHECK (! removePositions (seq2, secs2, 3, 12) && seq2 == seq0);
    }
    // move: every way of moving every run keeps each position in its section when the run is whole sections, and never
    // changes which blocks play (only their order); moving a run back restores the song
    {
        for (int from = 0; from < 8; ++from)
            for (int to = from; to < 8; ++to)
                for (int before = 0; before <= 8; ++before)
                {
                    auto seq = seq0; auto secs = secs0;
                    const int at = movePositions (seq, secs, from, to, before);
                    const int len = to - from + 1;
                    if (before >= from && before <= to + 1) { CHECK (at == -1 && seq == seq0); continue; }
                    if (len == 8) { CHECK (at == -1); continue; }
                    CHECK (at >= 0 && seq.size() == 8);
                    auto sorted = seq; std::sort (sorted.begin(), sorted.end());
                    CHECK (sorted == seq0);
                    for (int k = 0; k < len; ++k) CHECK (seq[(size_t) (at + k)] == seq0[(size_t) (from + k)]);
                    for (size_t i = 1; i < secs.size(); ++i) CHECK (secs[i].pos > secs[i - 1].pos);
                    for (const auto& s : secs) CHECK (s.pos >= 0 && s.pos < 8);
                    // a run that starts with a divider keeps its sections' names on its own positions
                    const bool marked = from == 0 || from == 2 || from == 5;
                    if (marked)
                    {
                        const auto was = label (seq0, secs0), now = label (seq, secs);
                        for (int k = 0; k < len; ++k) CHECK (now[(size_t) (at + k)].second == was[(size_t) (from + k)].second);
                    }
                }
        auto seq = seq0; auto secs = secs0;
        const int at = movePositions (seq, secs, 2, 4, 8);   // VERSE to the end
        CHECK (at == 5 && (seq == std::vector<int> { 0, 1, 5, 6, 7, 2, 3, 4 }));
        CHECK (label (seq, secs)[2].second == "CHORUS" && label (seq, secs)[5].second == "VERSE");
        CHECK (movePositions (seq, secs, 5, 7, 2) == 2 && label (seq, secs) == label (seq0, secs0));
    }
    // PASTE TO BLOCK (as corrected): the copied block's contents into an existing block, which keeps its name
    {
        auto fill = [] (Block& b, int lines, int tracks, int seed)
        {
            b.clear(); b.lines = lines;
            for (int l = 0; l < lines; ++l) for (int t = 0; t < tracks; ++t)
            { auto& c = b.at (l, t); c.note = (uint8_t) (1 + (l * 7 + t * 3 + seed) % 90); c.instr = (uint8_t) (1 + (l + t + seed) % 60); c.cmd = 12; c.param = (uint8_t) ((l * 5 + seed) & 63); c.cmd2 = 10; c.param2 = (uint8_t) (t + seed); }
        };
        auto same = [] (const Block& a, const Block& b, int lines)
        {
            for (int l = 0; l < lines; ++l) for (int t = 0; t < kMaxTracks; ++t)
            { const auto& x = a.at (l, t); const auto& y = b.at (l, t); if (x.note != y.note || x.instr != y.instr || x.cmd != y.cmd || x.param != y.param || x.cmd2 != y.cmd2 || x.param2 != y.param2) return false; }
            return true;
        };
        auto emptyFrom = [] (const Block& b, int from) { for (int l = from; l < kMaxLines; ++l) for (int t = 0; t < kMaxTracks; ++t) { const auto& c = b.at (l, t); if (c.note || c.instr || c.cmd || c.param || c.cmd2 || c.param2) return false; } return true; };
        Block src, dst;
        fill (src, 32, 8, 1); src.name = "SOURCE";
        AutoLane lane; lane.target = 0; lane.param = 1; lane.points.push_back ({ 4.0f, 0.2f }); lane.points.push_back ({ 20.0f, 0.9f }); src.lanes.push_back (lane);
        // the same length: every cell (note, instrument, both effect columns), the automation; the name stays
        fill (dst, 32, 8, 9); dst.name = "DEST";
        pasteBlockContents (dst, src, true);
        CHECK (dst.name == "DEST" && dst.lines == 32 && same (dst, src, 32) && dst.lanes.size() == 1 && dst.lanes[0].points.size() == 2);
        // a longer destination, taking the copy's length: 32 lines, nothing of the old block left behind
        fill (dst, 64, 8, 9); dst.name = "DEST";
        pasteBlockContents (dst, src, true);
        CHECK (dst.lines == 32 && same (dst, src, 32) && emptyFrom (dst, 32) && dst.name == "DEST");
        // ... keeping its own length: the copy, then empty lines
        fill (dst, 64, 8, 9);
        pasteBlockContents (dst, src, false);
        CHECK (dst.lines == 64 && same (dst, src, 32) && emptyFrom (dst, 32));
        // a shorter destination keeping its length: the first lines of the copy, and what is left out can be counted first
        fill (dst, 16, 8, 9);
        CHECK (blockLinesUsedFrom (src, 16) == 16 && blockLinesUsedFrom (src, 32) == 0 && blockLinesUsedFrom (src, 0) == 32);
        pasteBlockContents (dst, src, false);
        CHECK (dst.lines == 16 && same (dst, src, 16) && emptyFrom (dst, 16) && dst.lanes[0].points.size() == 1);
        // ... taking the copy's length: all of it
        fill (dst, 16, 8, 9);
        pasteBlockContents (dst, src, true);
        CHECK (dst.lines == 32 && same (dst, src, 32));
        // tracks: every track's cells come across, used or not shown; the count of tracks used is known
        Block wide; fill (wide, 8, 12, 3);
        CHECK (blockTracksUsed (wide) == 12 && blockTracksUsed (src) == 8 && blockTracksUsed (Block {}) == 0);
        fill (dst, 8, 4, 9);
        pasteBlockContents (dst, wide, true);
        CHECK (same (dst, wide, 8) && dst.at (3, 11).note == wide.at (3, 11).note && blockTracksUsed (dst) == 12);
        // the source is not changed
        Block ref; fill (ref, 32, 8, 1);
        CHECK (same (src, ref, 32) && src.name == "SOURCE" && src.lines == 32);
    }
    // PG-001: bars
    CHECK (blockBarsText (64) == "4 BARS" && blockBarsText (16) == "1 BAR" && blockBarsText (24) == "1.5 BARS" && blockBarsText (20) == "1.25 BARS");
    CHECK (blockBarsText (256) == "16 BARS" && blockBarsText (1) == "0.0625 BARS" && blockBarsText (8) == "0.5 BARS" && blockBars (48) == 3.0);
}

static void testCombine()
{
    auto sHeap = std::make_unique<Song>(); Song& s = *sHeap;
    s.blocks.resize (4);
    for (int b = 0; b < 4; ++b) { s.blocks[(size_t) b] = Block {}; s.blocks[(size_t) b].lines = 16 * (b + 1); s.blocks[(size_t) b].at (0, 0) = { (uint8_t) (10 + b), 1, 0, 0 }; }
    s.blocks[1].name = "VERSE";
    s.sequence = { 0, 1, 2, 1, 3 };
    s.sections = { { 0, "INTRO" }, { 2, "DROP" }, { 4, "OUTRO" } };
    const int nb = combinePositions (s, 1, 3);   // blocks 1, 2, 1: 32 + 48 + 32 lines
    std::printf ("combine: new block %d, %d lines, sequence size %zu, sections %zu\n", nb, nb >= 0 ? s.blocks[(size_t) nb].lines : -1, s.sequence.size(), s.sections.size());
    CHECK (nb == 4 && s.blocks[4].lines == 112 && s.blocks[4].name == "VERSE");
    CHECK ((s.sequence == std::vector<int> { 0, 4, 3 }));
    CHECK (s.blocks[4].at (0, 0).note == 11 && s.blocks[4].at (32, 0).note == 12 && s.blocks[4].at (80, 0).note == 11 && s.blocks[4].at (111, 0).note == 0);
    // DROP started inside: gone; OUTRO moved up
    CHECK (s.sections.size() == 2 && s.sections[0].name == "INTRO" && s.sections[1].name == "OUTRO" && s.sections[1].pos == 2);
    // the old blocks are untouched
    CHECK (s.blocks[1].lines == 32 && s.blocks[2].lines == 48);
    // too long: nothing changes
    auto tHeap = std::make_unique<Song> (s); Song& t = *tHeap;
    t.blocks[0].lines = 200;
    CHECK (combinePositions (t, 0, 1) == kCombineTooLong && t.sequence == s.sequence);
    CHECK (combinePositions (t, 1, 1) == -1);
}

// v0.28: GROOVE and the break tools
static void testGrooveAndBreakTools()
{
    // groove offsets
    CHECK (grooveOffset (GrooveKind::Off, 100, 1, 0) == 0.0);
    CHECK (grooveOffset (GrooveKind::Swing16, 100, 0, 0) == 0.0 && std::abs (grooveOffset (GrooveKind::Swing16, 100, 1, 0) - 0.667) < 1e-9);
    CHECK (std::abs (grooveOffset (GrooveKind::Swing16, 50, 3, 2) - 0.3335) < 1e-9 && grooveOffset (GrooveKind::Swing16, 0, 3, 2) == 0.0);
    CHECK (grooveOffset (GrooveKind::Swing8, 100, 2, 0) > 0.6 && grooveOffset (GrooveKind::Swing8, 100, 1, 0) == 0.0);
    CHECK (grooveOffset (GrooveKind::Humanise, 100, 5, 3) == grooveOffset (GrooveKind::Humanise, 100, 5, 3) && grooveOffset (GrooveKind::Humanise, 100, 5, 3) < 0.19);
    // played: swing 16ths at 100% puts line 1's note 2/3 of a line late
    {
        auto onsetOf = [] (int kind, int amount)
        {
            auto sHeap = std::make_unique<Song> (oneShot (square (100, 4800), false)); Song& s = *sHeap;
            s.blocks[0].at (1, 0) = { 37, 1, 0, 0 };
            s.grooveKind = (uint8_t) kind; s.grooveAmount = amount;
            auto L = renderTrack (s, 48000);
            return firstSound (L);
        };
        const int straight = onsetOf (0, 0), swung = onsetOf ((int) GrooveKind::Swing16, 100);
        auto pHeap = std::make_unique<Player>(); Player& p = *pHeap; auto sHeap = std::make_unique<Song>(); Song& s = *sHeap; s.tempo = 125; s.speed = 6; p.setSampleRate (48000); p.setSong (&s);
        const double lineSamples = 48000.0 * 2.5 / 125.0 * 6;   // (6 ticks of 2.5/BPM s)
        std::printf ("groove: line 1 straight at %d, swung at %d (%.0f later; 2/3 of a line = %.0f)\n", straight, swung, (double) (swung - straight), lineSamples * 0.667);
        CHECK (straight > 0 && std::abs ((swung - straight) - lineSamples * 0.667) < 200);
    }
    // CHOP TO PATTERN
    {
        auto sHeap = std::make_unique<Song>(); Song& s = *sHeap;
        auto& in = s.instruments[2];
        in.data.assign (16000, 1000);
        in.slices = { 0, 2000, 4000, 8000, 12000 };
        s.blocks[0].lines = 64;
        s.blocks[0].at (5, 1) = { 50, 1, 0, 0 };   // (a note there goes)
        const int n = chopToPattern (s, 2, 0, 1, 16);
        std::printf ("chop: %d slices at lines", n);
        for (int l = 0; l < 16; ++l) if (s.blocks[0].at (l, 1).note) std::printf (" %d=%d", l, s.blocks[0].at (l, 1).note - kSliceC3 + 1);
        std::printf ("\n");
        CHECK (n == 5 && in.sliceKeys);
        CHECK (s.blocks[0].at (0, 1).note == kSliceC3 && s.blocks[0].at (2, 1).note == kSliceC3 + 1 && s.blocks[0].at (4, 1).note == kSliceC3 + 2
               && s.blocks[0].at (8, 1).note == kSliceC3 + 3 && s.blocks[0].at (12, 1).note == kSliceC3 + 4 && s.blocks[0].at (5, 1).note == 0);
        CHECK (s.blocks[0].at (0, 1).instr == 3);
        // RE-SEQUENCE: the rhythm stays, the order changes; slice 1 on the downbeat stays
        Block b = s.blocks[0];
        const int changed = resequenceSlices (b, 0, 15, 1, 1, 12345);
        std::vector<int> before, after;
        for (int l = 0; l < 16; ++l) { if (s.blocks[0].at (l, 1).note) before.push_back (s.blocks[0].at (l, 1).note); if (b.at (l, 1).note) after.push_back (b.at (l, 1).note); }
        auto sb = before, sa = after; std::sort (sb.begin(), sb.end()); std::sort (sa.begin(), sa.end());
        CHECK (changed > 0 && sb == sa && after != before && b.at (0, 1).note == kSliceC3);
        for (int l = 0; l < 16; ++l) CHECK ((b.at (l, 1).note != 0) == (s.blocks[0].at (l, 1).note != 0));
    }
    // REVERSE, STUTTER, RATCHET
    {
        Block b; b.lines = 16;
        for (int l = 0; l < 8; ++l) b.at (l, 0) = { (uint8_t) (37 + l), 1, 0, 0 };
        Block r = b; reverseLines (r, 0, 7, 0, 0);
        CHECK (r.at (0, 0).note == 44 && r.at (7, 0).note == 37 && r.at (8, 0).note == 0);
        Block st = b; stutterLines (st, 0, 7, 0, 0);   // (the first 2 lines, over and over)
        CHECK (st.at (2, 0).note == 37 && st.at (3, 0).note == 38 && st.at (6, 0).note == 37 && st.at (7, 0).note == 38);
        Block ra = b; ra.at (3, 0).cmd = 0xC; ra.at (3, 0).param = 0x20;
        const int k = ratchetNotes (ra, 0, 7, 0, 0);
        const uint8_t R = cmdLetter ('R');
        CHECK (k == 8 && ra.at (0, 0).cmd == R && ra.at (0, 0).param == 0x40 && ra.at (7, 0).param == 0x10);
        CHECK (ra.at (3, 0).cmd == 0xC && ra.at (3, 0).cmd2 == R);   // (the volume command kept)
    }
}

// v0.29: each instrument's own EQ; a VST3 / AU instrument's filter and envelopes
static void testInstrumentEqAndSynthShape()
{
    {
        // a sample instrument's EQ: a high-pass at 2 kHz takes most of a 100 Hz square away
        auto sHeap = std::make_unique<Song> (oneShot (square (100, 9600))); Song& s = *sHeap;
        s.blocks[0].at (0, 0) = { 37, 1, 0, 0 };
        auto peak = [] (const std::vector<float>& v) { float m = 0; for (size_t i = 2000; i < v.size(); ++i) m = std::max (m, std::abs (v[i])); return m; };
        double e0 = 0, e1 = 0;
        auto L = renderMix (s, 9600, false);
        for (size_t i = 2000; i < L.size(); ++i) e0 += L[i] * L[i];
        CHECK (! s.instruments[0].hasEq());
        s.instruments[0].eq.band[0] = { true, true, EqType::HighPass, 2000.0f, 0.0f, 0.7f };
        CHECK (s.instruments[0].hasEq());
        L = renderMix (s, 9600, false);
        for (size_t i = 2000; i < L.size(); ++i) e1 += L[i] * L[i];
        std::printf ("instrument EQ: high-pass 2 kHz on a 100 Hz square: energy x%.3f (peak %.3f)\n", e1 / e0, peak (L));
        CHECK (e0 > 1 && e1 / e0 < 0.2);
        s.instruments[0].eq.band[0].on = false;   // (switched off: as before)
        L = renderMix (s, 9600, false);
        double e2 = 0; for (size_t i = 2000; i < L.size(); ++i) e2 += L[i] * L[i];
        CHECK (std::abs (e2 / e0 - 1.0) < 1e-3);
        s.instruments[0].eq.band[0].on = true;
        s.instruments[0].plugin = s.instruments[0].midiOut = true;
        CHECK (! s.instruments[0].hasEq());   // (not on MIDI out)
    }
    // a plug-in instrument that always plays a 1 kHz sine: the envelope shapes it from its notes
    struct SineSynth : PluginSynth
    {
        double ph = 0;
        void prepare (double, int) override {}
        void noteOn (int, int, int) override {}
        void noteOff (int, int) override {}
        void allNotesOff (int) override {}
        void pitchBend (int, int) override {}
        void controller (int, int, int) override {}
        void setParameter (int, float) override {}
        void render (float* l, float* r, int n) override
        { for (int i = 0; i < n; ++i) { l[i] = r[i] = 0.25f * (float) std::sin (ph); ph += 2 * 3.14159265358979 * 1000.0 / 48000.0; } }
    };
    auto run = [&] (Song& song, std::vector<float>& out, int n)
    {
        auto pp = std::make_unique<Player>(); Player& p = *pp;
        p.setSampleRate (48000); p.setSong (&song);
        p.synths().factory = [&] (int, const Instrument&, double) { return std::make_unique<SineSynth>(); };
        p.synths().syncNow (song, 48000);
        p.playBlock (0);
        out.assign ((size_t) n, 0.0f);
        std::vector<float> R ((size_t) n);
        for (int done = 0; done < n; done += 480) p.render (out.data() + done, R.data() + done, 480);
    };
    auto lvl = [] (const std::vector<float>& v, int at) { double e = 0; for (int i = at; i < at + 480; ++i) e += v[(size_t) i] * v[(size_t) i]; return (float) std::sqrt (e / 480); };
    auto songHeap = std::make_unique<Song>(); Song& song = *songHeap;
    song.numTracks = 4;
    auto& in = song.instruments[0];
    in.plugin = true; in.pluginKey = "synth"; in.pluginName = "SYNTH";
    const int line = (int) std::lround (48000 * 2.5 / 125) * 6;
    song.blocks[0].at (2, 0) = { 37, 1, 0, 0 };
    song.blocks[0].at (6, 0) = { kNoteOff, 0, 0, 0 };
    song.blocks[0].at (10, 0) = { 49, 1, 0, 0 };
    const int n = line * 14;
    std::vector<float> flat, env;
    run (song, flat, n);
    const float ref = lvl (flat, line * 4);
    CHECK (! in.shapesSynth() && ref > 0.05f && lvl (flat, line / 2) > 0.05f);   // (unshaped: always on)
    in.volEnv = { true, 0.01f, 0.0f, 1.0f, 0.05f };
    CHECK (in.shapesSynth());
    run (song, env, n);
    const float before = lvl (env, line / 2), held = lvl (env, line * 4);
    const float rel = lvl (env, line * 6 + 960), gone = lvl (env, line * 8), again = lvl (env, line * 12);
    std::printf ("synth envelope: before %.4f, held %.3f (unshaped %.3f), 20-30 ms into release %.3f, after %.4f, next note %.3f\n",
                 before, held, ref, rel, gone, again);
    CHECK (before < 1e-4f && std::abs (held - ref) < 0.01f * ref);
    CHECK (rel > 0.2f * ref && rel < 0.8f * ref && gone < 1e-4f && std::abs (again - ref) < 0.01f * ref);
    // the filter: a high-pass at 8 kHz leaves little of the 1 kHz tone; a low-pass at 20 kHz keeps it
    in.volEnv.on = false;
    in.filter = FilterType::HighPass; in.cutoff = 8000.0f; in.resonance = 0.0f;
    CHECK (in.shapesSynth());
    run (song, env, n);
    const float hp = lvl (env, line * 4);
    in.filter = FilterType::LowPass; in.cutoff = 20000.0f;
    run (song, env, n);
    const float lp = lvl (env, line * 4);
    // a low-pass at 250 Hz with the filter envelope opening it 4 octaves on each note: louder just after a note
    in.cutoff = 250.0f; in.filterEnvAmount = 4.0f; in.filterEnv = { true, 0.001f, 0.15f, 0.0f, 0.1f };
    run (song, env, n);
    const float open = lvl (env, line * 2 + 240), shut = lvl (env, line * 5);
    std::printf ("synth filter: high-pass 8k x%.3f, low-pass 20k x%.3f; 250 Hz + envelope: opened %.3f, closed %.3f\n", hp / ref, lp / ref, open, shut);
    CHECK (hp < 0.1f * ref && std::abs (lp / ref - 1.0f) < 0.05f && open > 2.0f * shut);
    // and its own EQ: a high-pass point at 8 kHz does the same after it
    in.filter = FilterType::Off;
    in.eq.band[0] = { true, true, EqType::HighPass, 8000.0f, 0.0f, 0.7f };
    CHECK (in.hasEq());
    run (song, env, n);
    std::printf ("synth EQ: high-pass 8k x%.3f\n", lvl (env, line * 4) / ref);
    CHECK (lvl (env, line * 4) < 0.1f * ref);
    // MIDI out / CV out: never shaped
    in.eq = {}; in.volEnv.on = true; in.midiOut = true;
    CHECK (! in.shapesSynth() && ! in.hasEq());
}

// v0.30: internet radio (the parts with no network: metadata, playlists, MP3, rate, FIFO, GRAB)
#include "engine/Radio.h"
#include "data/tone_mp3.h"
static void testRadio()
{
    using namespace prv::radio;
    {
        // ICY: every 16 audio bytes a length byte and the text; any chunk sizes
        std::vector<uint8_t> audio, stream;
        auto block = [] (const std::string& m) { std::string b = m; while (b.size() % 16) b += '\0'; return b; };
        const std::string m1 = block ("StreamTitle='Artist - Song';"), m2 = block ("StreamTitle='Rock 'n' Roll';StreamUrl='';");
        for (int k = 0; k < 10; ++k)
        {
            for (int i = 0; i < 16; ++i) { const uint8_t v = (uint8_t) (k * 16 + i); audio.push_back (v); stream.push_back (v); }
            const std::string m = k == 2 ? m1 : k == 6 ? m2 : std::string();
            stream.push_back ((uint8_t) (m.size() / 16));
            stream.insert (stream.end(), m.begin(), m.end());
        }
        for (int chunk : { 1, 3, 7, 16, 17, 1000 })
        {
            IcyParser p; p.reset (16);
            std::vector<uint8_t> out; int changes = 0; std::string first;
            for (size_t i = 0; i < stream.size(); i += (size_t) chunk)
                if (p.feed (stream.data() + i, std::min ((size_t) chunk, stream.size() - i), out)) { if (++changes == 1) first = p.title(); }
            if (out != audio) std::printf ("ICY chunk %d: %zu/%zu bytes, %d titles, '%s'\n", chunk, out.size(), audio.size(), changes, p.title().c_str());
            // (one big read holding both: only the latest title is told)
            CHECK (out == audio && changes == (chunk >= 1000 ? 1 : 2) && (chunk >= 1000 || first == "Artist - Song") && p.title() == "Rock 'n' Roll");
        }
        IcyParser none; none.reset (0); std::vector<uint8_t> o;
        CHECK (! none.feed (stream.data(), stream.size(), o) && o == stream);
        CHECK (IcyParser::titleFrom ("StreamUrl='x';") == "" && IcyParser::titleFrom ("StreamTitle='  Spaced  ';") == "Spaced");
    }
    {
        const auto pls = parsePlaylist ("[playlist]\r\nNumberOfEntries=2\r\nFile1=http://a.example:8000/live\r\nTitle1=A\r\nFile2=https://b.example/stream.mp3\r\nVersion=2\r\n");
        CHECK (pls.size() == 2 && pls[0] == "http://a.example:8000/live" && pls[1] == "https://b.example/stream.mp3");
        const auto m3u = parsePlaylist ("#EXTM3U\n#EXTINF:-1,Radio\nhttp://c.example/x\n\nhttp://c.example/x\nnot a url\n");
        CHECK (m3u.size() == 1 && m3u[0] == "http://c.example/x");
        CHECK (isPlaylist ("http://x/listen.pls", "") && isPlaylist ("http://x/a.M3U?x=1", "") && isPlaylist ("http://x/a", "audio/x-scpls")
               && ! isPlaylist ("http://x/a.m3u8", "") && ! isPlaylist ("http://x/live", "audio/mpeg"));
        int total = 0; for (int a = 1; retryDelayMs (a) > 0; ++a) total += retryDelayMs (a);
        CHECK (retryDelayMs (1) == 1000 && retryDelayMs (2) == 2000 && retryDelayMs (3) == 4000 && retryDelayMs (kMaxRetries) == 8000
               && retryDelayMs (kMaxRetries + 1) == -1 && retryDelayMs (0) == -1 && total == 23000);
    }
    // MP3: 440 Hz left, 660 Hz right, fed as a stream in odd chunks
    std::vector<float> L, R;
    {
        Mp3Decoder d;
        for (size_t i = 0; i < sizeof (kToneMp3); i += 777) d.feed (kToneMp3 + i, std::min<size_t> (777, sizeof (kToneMp3) - i), L, R, i + 777 >= sizeof (kToneMp3));
        auto hz = [] (const std::vector<float>& v, double rate)
        {
            int z = 0; const size_t a = v.size() / 4, b = v.size() * 3 / 4;
            for (size_t i = a + 1; i < b; ++i) if ((v[i - 1] < 0) != (v[i] < 0)) ++z;
            return z / 2.0 / ((double) (b - a) / rate);
        };
        float pk = 0; for (float v : L) pk = std::max (pk, std::abs (v));
        std::printf ("radio MP3: %d Hz, %d ch, %zu frames (2 s = 88200), left %.1f Hz, right %.1f Hz, peak %.2f, skipped %lld bytes\n",
                     d.sampleRate(), d.channels(), L.size(), hz (L, 44100), hz (R, 44100), pk, (long long) d.badBytes());
        CHECK (d.sampleRate() == 44100 && d.channels() == 2 && L.size() > 80000 && L.size() < 92000 && L.size() == R.size());
        CHECK (std::abs (hz (L, 44100) - 440) < 2 && std::abs (hz (R, 44100) - 660) < 2 && pk > 0.1f);
        // junk in front (as a stream joined in the middle): it finds its feet
        Mp3Decoder j; std::vector<float> jl, jr; std::vector<uint8_t> junk (5000, 0x55);
        junk.insert (junk.end(), kToneMp3 + 3000, kToneMp3 + sizeof (kToneMp3));
        j.feed (junk.data(), junk.size(), jl, jr, true);
        CHECK (j.sampleRate() == 44100 && jl.size() > 70000);
        // 44.1 -> 48 kHz: the right length and the same pitch
        Resampler rs; rs.setRates (44100, 48000);
        std::vector<float> ol, orr;
        for (size_t i = 0; i < L.size(); i += 1000) { const int k = (int) std::min<size_t> (1000, L.size() - i); rs.process (L.data() + i, R.data() + i, k, ol, orr); }
        const double expect = L.size() * 48000.0 / 44100.0;
        std::printf ("radio rate: %zu -> %zu frames (expect %.0f), left %.1f Hz at 48 kHz\n", L.size(), ol.size(), expect, hz (ol, 48000));
        CHECK (std::abs ((double) ol.size() - expect) < 4 && std::abs (hz (ol, 48000) - 440) < 2);
        // the same rate: the same samples (3 later)
        Resampler same; same.setRates (48000, 48000); std::vector<float> sl, sr2;
        same.process (L.data(), R.data(), 4000, sl, sr2);
        bool eq = sl.size() >= 3990; for (size_t i = 0; eq && i + 2 < sl.size(); ++i) eq = std::abs (sl[i + 2] - L[i]) < 1e-6f;
        CHECK (eq);
    }
    {
        // FIFO: full stops pushing, empty stops popping
        Fifo f; f.setSize (1000);
        std::vector<float> a (1500, 0.5f), b (1500, 0.0f), c (1500, 0.0f);
        CHECK (f.push (a.data(), a.data(), 1500) == 1000 && f.available() == 1000 && f.space() == 0);
        CHECK (f.pop (b.data(), c.data(), 600) == 600 && f.available() == 400 && b[599] == 0.5f);
        for (int i = 0; i < 1500; ++i) a[(size_t) i] = (float) i;
        CHECK (f.push (a.data(), a.data(), 1500) == 600);
        CHECK (f.pop (b.data(), c.data(), 1500) == 1000 && b[400] == 0.0f && b[999] == 599.0f && f.available() == 0);
        CHECK (f.pop (b.data(), c.data(), 10) == 0);
        f.push (a.data(), a.data(), 10); f.clear(); CHECK (f.available() == 0);
    }
    {
        // GRAB: 5 / 10 / 20 / 30 seconds, part-filled and full, newest kept, length changes keep what fits
        const double sr = 1000;
        for (int secs : GrabBuffer::kChoices)
        {
            GrabBuffer g; g.setLength (secs, sr);
            std::vector<float> ramp (100000); for (size_t i = 0; i < ramp.size(); ++i) ramp[i] = (float) i;
            g.write (ramp.data(), ramp.data(), 3000);   // 3 s
            std::vector<float> l, r; g.copy (l, r);
            CHECK (g.held() == 3000 && l.size() == 3000 && l.front() == 0.0f && l.back() == 2999.0f);
            for (int k = 0; k < 40; ++k) g.write (ramp.data() + 3000 + k * 1000, ramp.data() + 3000 + k * 1000, 1000);   // 43 s in all
            g.copy (l, r);
            CHECK (g.held() == secs * 1000 && (int) l.size() == secs * 1000 && l.back() == 42999.0f && l.front() == (float) (43000 - secs * 1000));
            CHECK (std::abs (g.heldSeconds() - secs) < 1e-9);
        }
        GrabBuffer g; g.setLength (10, sr);
        std::vector<float> ramp (20000); for (size_t i = 0; i < ramp.size(); ++i) ramp[i] = (float) i;
        g.write (ramp.data(), ramp.data(), 20000);
        g.setLength (5, sr);   // shrink: the newest 5 s
        std::vector<float> l, r; g.copy (l, r);
        CHECK (l.size() == 5000 && l.front() == 15000.0f && l.back() == 19999.0f);
        g.setLength (30, sr);   // grow: still those 5 s, then more after them
        g.copy (l, r);
        CHECK (l.size() == 5000 && l.back() == 19999.0f);
        g.write (ramp.data(), ramp.data(), 1000);
        g.copy (l, r);
        CHECK (l.size() == 6000 && l[4999] == 19999.0f && l[5000] == 0.0f);
        g.setLength (30, 2000);   // a new rate: starts again
        CHECK (g.held() == 0);
    }
}

// v0.31: AAC / AAC+, transport streams, fMP4 and HLS (the AAC decoding itself where the computer has one)
#include "engine/RadioFormats.h"
#include "data/radio_formats.h"
static void testRadioFormats()
{
    using namespace prv::radio;
    auto hz = [] (const std::vector<float>& v, double rate)
    {
        int z = 0; const size_t a = v.size() / 4, b = v.size() * 3 / 4;
        for (size_t i = a + 1; i < b; ++i) if ((v[i - 1] < 0) != (v[i] < 0)) ++z;
        return z / 2.0 / ((double) (b - a) / rate);
    };
    // ADTS: whole frames out of any chunks; an ID3 tag and junk in front are skipped
    std::vector<std::vector<uint8_t>> frames;
    {
        AdtsSplitter sp;
        for (size_t i = 0; i < sizeof (kToneAac); i += 333) sp.feed (kToneAac + i, std::min<size_t> (333, sizeof (kToneAac) - i), frames);
        std::vector<uint8_t> joined; for (auto& f : frames) joined.insert (joined.end(), f.begin(), f.end());
        AdtsHeader h;
        CHECK (frames.size() >= 40 && frames.size() <= 50 && parseAdts (frames[0].data(), frames[0].size(), h) && h.sampleRate() == 44100 && h.channels == 2 && h.profile == 1);
        CHECK (joined.size() + 2000 > sizeof (kToneAac) && sp.skipped() == 0);
        std::vector<uint8_t> junk { 'I', 'D', '3', 4, 0, 0, 0, 0, 0, 10 };
        for (int i = 0; i < 10; ++i) junk.push_back (0);
        for (int i = 0; i < 50; ++i) junk.push_back ((uint8_t) (i * 7));
        junk.insert (junk.end(), kToneAac, kToneAac + sizeof (kToneAac));
        AdtsSplitter s2; std::vector<std::vector<uint8_t>> f2;
        s2.feed (junk.data(), junk.size(), f2);
        std::printf ("ADTS: %zu frames, with junk in front %zu (skipped %lld bytes)\n", frames.size(), f2.size(), (long long) s2.skipped());
        CHECK (f2.size() + 1 >= frames.size() && s2.skipped() >= 50);
        const auto made = makeAdts (2, 4, 2, frames[0].size() - 7);
        CHECK (std::equal (made.begin(), made.end(), frames[0].begin()));   // (the same header ffmpeg wrote)
        CHECK (rateIndexFor (48000) == 3 && rateIndexFor (12345) == -1 && id3Size ((const uint8_t*) "ID3\4\0\0\0\0\0\12", 10) == 20);
    }
    // a transport stream: the AAC comes out as the same ADTS frames; MP3 too
    {
        TsDemux d; std::vector<uint8_t> es;
        for (size_t i = 0; i < sizeof (kToneAacTs); i += 1000) d.feed (kToneAacTs + i, std::min<size_t> (1000, sizeof (kToneAacTs) - i), es);
        AdtsSplitter sp; std::vector<std::vector<uint8_t>> f;
        sp.feed (es.data(), es.size(), f);
        bool same = f.size() + 1 >= frames.size();
        for (size_t i = 0; same && i < f.size() && i < frames.size(); ++i) same = f[i] == frames[i];
        std::printf ("TS: stream type 0x%02X, %zu ADTS frames (same as the file: %d)\n", d.streamType(), f.size(), (int) same);
        CHECK (d.audio() == TsDemux::Audio::Aac && d.streamType() == 0x0F && same);
        TsDemux m; std::vector<uint8_t> mp3;
        m.feed (kToneMp3Ts, sizeof (kToneMp3Ts), mp3);
        Mp3Decoder dec; std::vector<float> L, R;
        dec.feed (mp3.data(), mp3.size(), L, R, true);
        std::printf ("TS MP3: type 0x%02X, %zu frames at %d Hz, left %.1f Hz, right %.1f Hz\n", m.streamType(), L.size(), dec.sampleRate(), hz (L, 44100), hz (R, 44100));
        CHECK (m.audio() == TsDemux::Audio::Mp3 && dec.sampleRate() == 44100 && L.size() > 40000 && std::abs (hz (L, 44100) - 440) < 3 && std::abs (hz (R, 44100) - 660) < 3);
    }
    // fMP4 (HLS): the init segment's track, and the media segment's frames as ADTS
    {
        Mp4Track t;
        CHECK (parseMp4Init (kToneInit, sizeof (kToneInit), t) && t.objectType == 2 && t.rateIndex == 4 && t.channels == 2 && ! t.mp3);
        std::vector<uint8_t> es;
        CHECK (parseMp4Segment (kToneM4s, sizeof (kToneM4s), t, es));
        AdtsSplitter sp; std::vector<std::vector<uint8_t>> f;
        sp.feed (es.data(), es.size(), f);
        bool same = f.size() + 1 >= frames.size() && ! f.empty();
        for (size_t i = 0; same && i < f.size() && i < frames.size(); ++i) same = f[i] == frames[i];
        std::printf ("fMP4: object type %d, %zu frames (same as the ADTS file: %d)\n", t.objectType, f.size(), (int) same);
        CHECK (same);
        Mp4Track he; const uint8_t asc[] = { 0x2B, 0x11, 0x88, 0x00 };   // explicit HE-AAC: 48 kHz out, SBR over a 24 kHz AAC LC core
        CHECK (parseAudioSpecificConfig (asc, sizeof (asc), he) && he.objectType == 2 && he.rateIndex == 6 && he.channels == 2);
    }
    // HLS playlists
    {
        const std::string master =
            "#EXTM3U\n#EXT-X-VERSION:3\n"
            "#EXT-X-STREAM-INF:BANDWIDTH=2000000,CODECS=\"avc1.4d401f,mp4a.40.2\"\nvideo.m3u8\n"
            "#EXT-X-STREAM-INF:BANDWIDTH=96000,CODECS=\"mp4a.40.5\"\nlow/audio.m3u8\n"
            "#EXT-X-STREAM-INF:BANDWIDTH=320000,CODECS=\"mp4a.40.2\"\nhigh/audio.m3u8?token=1\n";
        const auto m = parseHls (master);
        CHECK (m.valid && m.master && m.variants.size() == 3 && chooseVariant (m) == 2 && m.variants[2].uri == "high/audio.m3u8?token=1");
        const std::string media =
            "#EXTM3U\n#EXT-X-VERSION:3\n#EXT-X-TARGETDURATION:6\n#EXT-X-MEDIA-SEQUENCE:1200\n"
            "#EXT-X-PROGRAM-DATE-TIME:2026-11-01T20:00:00Z\n#EXTINF:6.0,\nseg1200.aac\n#EXTINF:6.0,\nseg1201.aac\n#EXTINF:5.5,title\nhttps://cdn.example/seg1202.aac\n";
        const auto p = parseHls (media);
        CHECK (p.valid && ! p.master && ! p.ended && p.segments.size() == 3 && p.targetDuration == 6 && p.mediaSequence == 1200
               && p.segments[2].sequence == 1202 && p.segments[2].duration == 5.5 && p.segments[2].uri == "https://cdn.example/seg1202.aac");
        const auto alt = parseHls ("#EXTM3U\n#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"a\",NAME=\"x\",DEFAULT=NO,URI=\"a1.m3u8\"\n"
                                   "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"a\",NAME=\"y, z\",DEFAULT=YES,URI=\"a2.m3u8\"\n"
                                   "#EXT-X-STREAM-INF:BANDWIDTH=800000,CODECS=\"avc1.4d401f,mp4a.40.2\",AUDIO=\"a\"\nv.m3u8\n");
        CHECK (alt.master && alt.audioUri == "a2.m3u8");
        const auto enc = parseHls ("#EXTM3U\n#EXT-X-TARGETDURATION:4\n#EXT-X-KEY:METHOD=AES-128,URI=\"k\"\n#EXT-X-MAP:URI=\"init.mp4\"\n#EXTINF:4,\ns.m4s\n#EXT-X-ENDLIST\n");
        CHECK (enc.keyMethod == "AES-128" && enc.mapUri == "init.mp4" && enc.ended);
        CHECK (looksLikeHls (media) && ! looksLikeHls ("#EXTM3U\n#EXTINF:-1,Radio\nhttp://x/a.mp3\n") && ! parseHls ("<html>").valid);
        CHECK (resolveUrl ("https://a.example/live/x/master.m3u8?t=9", "seg1.ts") == "https://a.example/live/x/seg1.ts");
        CHECK (resolveUrl ("https://a.example/live/x/master.m3u8", "/abs/seg.ts") == "https://a.example/abs/seg.ts");
        CHECK (resolveUrl ("https://a.example/live/x/master.m3u8", "../y/seg.ts") == "https://a.example/live/y/seg.ts");
        CHECK (resolveUrl ("https://a.example/live/master.m3u8", "//cdn.example/s.ts") == "https://cdn.example/s.ts");
        CHECK (resolveUrl ("http://a.example/m.m3u8", "http://b.example/s.ts") == "http://b.example/s.ts");
    }
    // what a stream is
    {
        CHECK (StreamDecoder::sniff (kToneAacTs, sizeof (kToneAacTs)) == StreamDecoder::Kind::Ts);
        CHECK (StreamDecoder::sniff (kToneAac, sizeof (kToneAac)) == StreamDecoder::Kind::Aac);
        CHECK (StreamDecoder::sniff (kToneMp3, 8192) == StreamDecoder::Kind::Mp3);
        CHECK (StreamDecoder::sniff (kToneAac, 100) == StreamDecoder::Kind::Unknown);
        StreamDecoder sd; std::vector<float> L, R;
        for (size_t i = 0; i < sizeof (kToneMp3Ts); i += 500) sd.feed (kToneMp3Ts + i, std::min<size_t> (500, sizeof (kToneMp3Ts) - i), L, R, i + 500 >= sizeof (kToneMp3Ts));
        CHECK (sd.kind() == StreamDecoder::Kind::Ts && sd.sampleRate() == 44100 && L.size() > 40000 && std::abs (hz (L, 44100) - 440) < 3);
    }
    // AAC itself: the computer's decoder (the Mac and Windows builds)
    if (aacAvailable())
    {
        auto check = [&] (const char* what, std::vector<float>& L, std::vector<float>& R, int rate)
        {
            std::printf ("AAC %s: %d Hz, %zu frames, left %.1f Hz, right %.1f Hz\n", what, rate, L.size(), L.empty() ? 0.0 : hz (L, rate), R.empty() ? 0.0 : hz (R, rate));
            float pk = 0; for (float v : L) pk = std::max (pk, std::abs (v));
            CHECK (rate == 44100 && L.size() > 35000 && L.size() < 50000 && std::abs (hz (L, 44100) - 440) < 4 && std::abs (hz (R, 44100) - 660) < 4 && pk > 0.05f);
        };
        {
            AacDecoder d; std::vector<float> L, R;
            for (size_t i = 0; i < sizeof (kToneAac); i += 700) d.feed (kToneAac + i, std::min<size_t> (700, sizeof (kToneAac) - i), L, R);
            check ("ADTS", L, R, d.sampleRate());
            CHECK (d.badFrames() == 0);
        }
        {
            StreamDecoder sd; std::vector<float> L, R;
            for (size_t i = 0; i < sizeof (kToneAacTs); i += 900) sd.feed (kToneAacTs + i, std::min<size_t> (900, sizeof (kToneAacTs) - i), L, R);
            check ("in a TS", L, R, sd.sampleRate());
        }
        {
            StreamDecoder sd; std::vector<float> L, R;
            CHECK (sd.setInit (kToneInit, sizeof (kToneInit)));
            sd.feedMp4Segment (kToneM4s, sizeof (kToneM4s), L, R);
            check ("in fMP4", L, R, sd.sampleRate());
        }
    }
    else
    {
        std::printf ("AAC: no decoder on this system (the Mac and Windows builds test it)\n");
        StreamDecoder sd; std::vector<float> L, R;
        sd.feed (kToneAac, sizeof (kToneAac), L, R);
        CHECK (sd.kind() == StreamDecoder::Kind::Aac && L.empty() && sd.problem().find ("AAC") != std::string::npos);
    }
}

// v0.33: STEMS - the spectrogram, the pieces and their cross-fades, the rate change (a stand-in
// network here; the real Demucs where ONNX Runtime is built in and the models are given)
#include "engine/stems/Stems.h"
#include <fstream>
namespace
{
    // a stand-in for Demucs: source s = the mix x gain[s], through the spectrogram branch (or the time one)
    struct GainModel : prv::stems::DemucsModel
    {
        float gain[4] = { 0.1f, 0.2f, 0.3f, 0.4f };
        bool timeBranch = false;
        int sources() const override { return 4; }
        bool run (const float* xt, const float* x, float* xOut, float* xtOut, std::string&) override
        {
            using namespace prv::stems;
            const size_t sx = (size_t) 4 * kBins * kFrames, st = (size_t) 2 * kSegment;
            for (int s = 0; s < 4; ++s)
            {
                for (size_t i = 0; i < sx; ++i) xOut[(size_t) s * sx + i] = timeBranch ? 0.0f : x[i] * gain[s];
                for (size_t i = 0; i < st; ++i) xtOut[(size_t) s * st + i] = timeBranch ? xt[i] * gain[s] : 0.0f;
            }
            return true;
        }
    };
}
static void testStems()
{
    using namespace prv::stems;
    const Fft fft;
    {
        // torch.stft / istft round trip
        std::vector<float> x (50000);
        uint32_t seed = 7;
        for (auto& v : x) { seed = seed * 1664525u + 1013904223u; v = (float) ((seed >> 8) / 8388608.0 - 1.0); }
        std::vector<std::complex<float>> spec; int frames = 0;
        stft (fft, x.data(), (int) x.size(), spec, frames);
        std::vector<float> y (x.size());
        istft (fft, spec.data(), frames, (int) x.size(), y.data());
        const int framesX = frames;
        double err = 0; for (size_t i = 0; i < x.size(); ++i) err = std::max (err, (double) std::abs (x[i] - y[i]));
        // a 1 kHz sine's peak bin, and torch's normalisation (sqrt of the window length)
        std::vector<float> sine (kFft * 4);
        for (size_t i = 0; i < sine.size(); ++i) sine[i] = (float) std::sin (2 * 3.14159265358979 * 1000.0 * (double) i / kRate);
        stft (fft, sine.data(), (int) sine.size(), spec, frames);
        int best = 0; float bm = 0;
        for (int b = 0; b <= kBins; ++b) { const float m = std::abs (spec[(size_t) 2 * (kBins + 1) + (size_t) b]); if (m > bm) { bm = m; best = b; } }
        std::printf ("stems STFT: %d frames, round trip error %.2e; 1 kHz in bin %d (expect %.1f), peak %.1f (expect %.1f)\n",
                     frames, err, best, 1000.0 * kFft / kRate, bm, 0.25 * kFft / std::sqrt ((double) kFft));
        CHECK (framesX == 1 + 50000 / kHop && err < 1e-4 && std::abs (best - 1000.0 * kFft / kRate) < 1.0 && std::abs (bm / (0.25 * kFft / std::sqrt ((double) kFft)) - 1.0) < 0.05);
        const float r[5] = { 1, 2, 3, 4, 5 };
        const auto p = reflectPad (r, 5, 3, 2);
        CHECK ((p == std::vector<float> { 4, 3, 2, 1, 2, 3, 4, 5, 4, 3 }));
    }
    {
        // the rate change: 48 kHz -> 44.1 kHz keeps a 1 kHz tone's pitch and level
        std::vector<float> in (48000);
        for (size_t i = 0; i < in.size(); ++i) in[i] = 0.5f * (float) std::sin (2 * 3.14159265358979 * 1000.0 * (double) i / 48000.0);
        const auto out = prv::stems::resample (in, 48000, kRate);
        int z = 0; float pk = 0;
        for (size_t i = 11025 + 1; i < 33075; ++i) { if ((out[i - 1] < 0) != (out[i] < 0)) ++z; pk = std::max (pk, std::abs (out[i])); }
        const double hz = z / 2.0 / (22050.0 / kRate);
        std::printf ("stems rate: %zu -> %zu samples, %.1f Hz, peak %.3f\n", in.size(), out.size(), hz, pk);
        CHECK (out.size() == 44100 && std::abs (hz - 1000) < 1.5 && std::abs (pk - 0.5f) < 0.005f);
    }
    for (int branch = 0; branch < 2; ++branch)
    {
        // the whole thing with the stand-in: each stem is the mix x its gain, all the way along,
        // over the pieces' joins and both ends (12 s: 3 pieces)
        GainModel m; m.timeBranch = branch == 1;
        const size_t n = (size_t) (kRate * 12.3);
        std::vector<float> L (n), R (n);
        for (size_t i = 0; i < n; ++i)
        {
            const double t = (double) i / kRate;
            L[i] = (float) (0.3 * std::sin (2 * 3.14159 * 110 * t) + 0.2 * std::sin (2 * 3.14159 * 1730 * t) * std::sin (2 * 3.14159 * 0.7 * t) + 0.05);
            R[i] = (float) (0.25 * std::sin (2 * 3.14159 * 220 * t + 1.0) + 0.05);
        }
        std::vector<std::vector<float>> oL, oR;
        Progress pr; int reports = 0; pr.report = [&] (double) { ++reports; };
        std::string err;
        CHECK (separate (m, L, R, oL, oR, pr, err));
        double worst = 0, sum = 0, worstEdge = 0;
        double meanMono = 0; for (size_t i = 0; i < n; ++i) meanMono += 0.5 * (L[i] + R[i]);
        meanMono /= (double) n;
        for (int s = 0; s < 4; ++s)
            for (size_t i = 0; i < n; ++i)
            {
                // (the level's mean comes back on every stem: gain x (mix - mean) + mean)
                const double eL = std::abs (oL[(size_t) s][i] - (m.gain[s] * (L[i] - meanMono) + meanMono));
                const double eR = std::abs (oR[(size_t) s][i] - (m.gain[s] * (R[i] - meanMono) + meanMono));
                // (the very first and last 2048 samples: Demucs' own spectrogram loses a little there
                // too - its time branch makes up for it)
                if (i < 2048 || i + 2048 >= n) worstEdge = std::max ({ worstEdge, eL, eR });
                else worst = std::max ({ worst, eL, eR });
                sum += eL;
            }
        std::printf ("stems pipeline (%s branch): %d pieces, worst error %.2e (at the ends %.2e), mean %.2e\n", branch ? "time" : "spectrogram", reports, worst, worstEdge, sum / (4.0 * n));
        CHECK (reports == 3 && worst < 2e-3 && oL[3].size() == n);
        std::atomic<bool> stop { true };
        Progress pc; pc.cancel = &stop;
        CHECK (! separate (m, L, R, oL, oR, pc, err) && err == "CANCELLED");
    }
    // the real thing: Demucs in ONNX Runtime, against PyTorch's own separation of the same mix
    const char* dir = std::getenv ("PRV_STEM_MODELS");
    if (! onnxAvailable() || dir == nullptr)
    {
        std::printf ("stems: the real model isn't tested here (ONNX Runtime %s, PRV_STEM_MODELS %s)\n", onnxAvailable() ? "in" : "not built in", dir ? dir : "not set");
        return;
    }
    std::ifstream f (std::string (dir) + "/reference.bin", std::ios::binary);
    int32_t head[4] = {};
    f.read ((char*) head, sizeof (head));
    const int n = head[1], ns = head[3];
    CHECK (f.good() && head[0] == kRate && head[2] == 2 && ns == 4);
    if (! f.good()) return;
    std::vector<float> mix ((size_t) 2 * n), ref ((size_t) ns * 2 * n);
    f.read ((char*) mix.data(), (std::streamsize) (mix.size() * 4));
    f.read ((char*) ref.data(), (std::streamsize) (ref.size() * 4));
    std::vector<float> L (mix.begin(), mix.begin() + n), R (mix.begin() + n, mix.end());
    StemResult res; Progress pr; std::string err;
    const auto t0 = std::chrono::steady_clock::now();
    const bool ok = separateSample (Quality::Fast, [&] (const std::string& name) { return std::string (dir) + "/" + name; }, L, R, kRate, res, pr, err);
    const double secs = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count();
    std::printf ("stems (htdemucs, ONNX): %s in %.1f s for %.1f s of audio\n", ok ? "done" : err.c_str(), secs, n / (double) kRate);
    CHECK (ok);
    if (! ok) return;
    for (int s = 0; s < ns; ++s)
    {
        // how close to PyTorch's: the signal-to-difference ratio
        double sig = 0, diff = 0;
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < n; ++i)
            {
                const double r = ref[((size_t) s * 2 + (size_t) c) * n + (size_t) i];
                const double o = (c == 0 ? res.left[s] : res.right[s])[(size_t) i];
                sig += r * r; diff += (r - o) * (r - o);
            }
        const double sdr = 10 * std::log10 ((sig + 1e-12) / (diff + 1e-12));
        std::printf ("  %s: %.1f dB from PyTorch's\n", sourceName (s), sdr);
        CHECK (sdr > 35.0);
    }
}

// ---- the studio effects: VAST, SPACE, TAPE ECHO, ENSEMBLE
namespace
{
    struct Stereo { std::vector<float> L, R; };
    Stereo runFx (FxType t, Stereo in, const float* p, int block = 480, double sr = 48000)
    {
        auto fx = makeEffect (t); fx->prepare (sr);
        for (int i = 0; i < (int) in.L.size(); i += block)
            fx->process (in.L.data() + i, in.R.data() + i, std::min (block, (int) in.L.size() - i), p, 120.0);
        return in;
    }
    Stereo impulse (int n) { Stereo s { std::vector<float> ((size_t) n), std::vector<float> ((size_t) n) }; s.L[0] = 1.0f; return s; }
    Stereo noiseBurst (int n, int burst, float level = 0.5f)
    {
        Stereo s { std::vector<float> ((size_t) n), std::vector<float> ((size_t) n) };
        std::mt19937 g (7); std::uniform_real_distribution<float> u (-level, level);
        for (int i = 0; i < burst; ++i) { s.L[(size_t) i] = u (g); s.R[(size_t) i] = u (g); }
        return s;
    }
    double peakOf (const Stereo& s) { double m = 0; for (size_t i = 0; i < s.L.size(); ++i) m = std::max ({ m, (double) std::abs (s.L[i]), (double) std::abs (s.R[i]) }); return m; }
    bool finiteAll (const Stereo& s) { for (size_t i = 0; i < s.L.size(); ++i) if (! std::isfinite (s.L[i]) || ! std::isfinite (s.R[i])) return false; return true; }
    double rms2 (const Stereo& s, int a, int b) { return std::sqrt (0.5 * (rmsOf (s.L, a, b) * rmsOf (s.L, a, b) + rmsOf (s.R, a, b) * rmsOf (s.R, a, b))); }
    // the level of one frequency (Goertzel)
    double toneLevel (const std::vector<float>& v, int a, int b, double hz, double sr = 48000)
    {
        const double w = 2 * 3.14159265358979 * hz / sr, c = 2 * std::cos (w);
        double s1 = 0, s2 = 0;
        for (int i = a; i < b; ++i) { const double s0 = v[(size_t) i] + c * s1 - s2; s2 = s1; s1 = s0; }
        return std::sqrt (s1 * s1 + s2 * s2 - c * s1 * s2) / (b - a);
    }
    std::vector<float> paramsOf (FxType t, std::initializer_list<std::pair<int, float>> set)
    {
        FxSlot sl; initFxSlot (sl, t);
        for (auto& [i, v] : set) sl.p[i] = v;
        return std::vector<float> (sl.p, sl.p + kFxParams);
    }
    int peakAfter (const std::vector<float>& v, int from, int to)
    {
        int at = from; for (int i = from; i < to; ++i) if (std::abs (v[(size_t) i]) > std::abs (v[(size_t) at])) at = i;
        return at;
    }
}

static void testStudioFx()
{
    std::printf ("\n== studio effects\n");
    std::vector<FxType> types;
    for (int t = (int) FxType::Vast; t < (int) FxType::Count; ++t) types.push_back ((FxType) t);
    // the descriptions: every built-in effect in one group of the menu, presets that fit
    for (int t = 1; t < (int) FxType::Count; ++t)
    {
        const auto ft = (FxType) t;
        int groups = 0;
        for (int c = 0; c < (int) FxCategory::Count; ++c) for (auto x : fxTypesIn ((FxCategory) c)) groups += x == ft;
        CHECK (groups == (isBuiltinFx (ft) ? 1 : 0));
        CHECK ((int) fxParams (ft).size() <= kFxParams);
        for (const auto& pr : fxFactoryPresets (ft)) { CHECK (pr.type == ft && pr.p.size() == fxParams (ft).size() && ! pr.name.empty()); }
    }
    CHECK (fxParams (FxType::Vast).size() == 12 && fxParams (FxType::Space).size() == 12 && fxParams (FxType::TapeEcho).size() == 11 && fxParams (FxType::Ensemble).size() == 7);
    CHECK (fxCategoryName (fxCategory (FxType::Vast)) == "REVERB" && fxCategory (FxType::TapeEcho) == FxCategory::Delay && fxCategory (FxType::Plugin) == FxCategory::Count);
    {
        FxSlot sl; sl.bypass = true;
        applyFxPreset (sl, fxFactoryPresets (FxType::Space)[2]);
        CHECK (sl.type == FxType::Space && sl.bypass && sl.p[1] == 0.80f);
        CHECK (fxParamText (FxType::Vast, 10, sl.p) == "NEBULA");   // (PR-QA-004: was "|| true")
        float vp[kFxParams] {}; vp[10] = 1.0f; vp[2] = 1; vp[1] = 0.75f;
        CHECK (fxParamText (FxType::Vast, 10, vp) == "DRIFT" && fxParamText (FxType::Vast, 1, vp) == "1/4");
        float tp[kFxParams] {}; tp[3] = 1.0f;
        CHECK (fxParamText (FxType::TapeEcho, 3, tp) == "1+2+3");
    }
    // every preset (and the defaults), at 44.1 and 96 kHz: no blow-ups, no NaNs, sound comes out
    for (auto t : types)
    {
        std::vector<std::vector<float>> sets { paramsOf (t, {}) };
        for (const auto& pr : fxFactoryPresets (t)) { auto v = pr.p; v.resize (kFxParams, 0.0f); sets.push_back (v); }
        for (double sr : { 44100.0, 96000.0 })
            for (size_t k = 0; k < sets.size(); ++k)
            {
                const int n = (int) (sr * 3);
                auto out = runFx (t, noiseBurst (n, (int) (sr * 0.5)), sets[k].data(), 512, sr);
                const double pk = peakOf (out), body = rms2 (out, (int) (sr * 0.1), (int) (sr * 0.5));
                if (! finiteAll (out) || pk > 3.0 || body < 0.02)
                    std::printf ("  %s set %d at %.0f: peak %.2f body %.3f\n", fxName (t).c_str(), (int) k, sr, pk, body);
                CHECK (finiteAll (out) && pk < 3.0 && body > 0.02);
            }
    }
    // VAST with DENSITY and WARP at 0: clean repeats on the beat (1/8 at 120 BPM = 12000 samples)
    {
        const auto p = paramsOf (FxType::Vast, { { 0, 1.0f }, { 1, 0.5f }, { 2, 1 }, { 3, 0.5f }, { 4, 0 }, { 5, 0 }, { 7, 0 }, { 8, 0 }, { 9, 1 } });
        auto out = runFx (FxType::Vast, impulse (40000), p.data());
        const int a = peakAfter (out.L, 10, 18000), b = peakAfter (out.L, 18000, 30000);
        const double ratio = std::abs (out.L[(size_t) b] / out.L[(size_t) a]);
        std::printf ("VAST clean: repeats at %d and %d (expect 12000, 24000), second x%.2f, first %.2f, right %.4f\n", a, b, ratio, out.L[(size_t) a], rmsOf (out.R, 0, 30000));
        CHECK (std::abs (a - 12000) <= 2 && std::abs (b - 24000) <= 3 && ratio > 0.4 && ratio < 0.6 && std::abs (out.L[(size_t) a]) > 0.8);
    }
    // VAST at full feedback, warp and density: a cloud that goes on (and stays in bounds)
    {
        const auto p = paramsOf (FxType::Vast, { { 0, 1.0f }, { 3, 1.0f }, { 4, 1.0f }, { 5, 1.0f }, { 8, 0 }, { 9, 1 } });
        auto out = runFx (FxType::Vast, noiseBurst (48000 * 8, 48000), p.data());
        const double early = rms2 (out, 48000 * 2, 48000 * 3), late = rms2 (out, 48000 * 7, 48000 * 8);
        std::printf ("VAST infinite: %.3f after 2 s, %.3f after 7 s, peak %.2f\n", early, late, peakOf (out));
        CHECK (late > 0.25 * early && peakOf (out) < 2.0 && finiteAll (out));
        // ... and the cloud is smeared: no single sample sticks out
        CHECK (peakOf (out) < 12 * early);
    }
    // SPACE: the tail falls about as fast as DECAY says (a 2 s decay: 30 dB in a second)
    {
        float v = (float) (std::log (2.0 / 0.3) / std::log (40.0 / 0.3));
        const auto p = paramsOf (FxType::Space, { { 0, 1.0f }, { 2, v }, { 3, 0 }, { 5, 0 }, { 6, 0 }, { 7, 0 } });
        CHECK (fxParamText (FxType::Space, 2, p.data()) == "2.0 S");
        auto out = runFx (FxType::Space, noiseBurst (48000 * 3, 4800), p.data());
        const double a = rms2 (out, 24000, 28800), b = rms2 (out, 72000, 76800);
        const double db = 20 * std::log10 (a / b);
        std::printf ("SPACE 2 s decay: fell %.1f dB in a second (expect ~30)\n", db);
        CHECK (db > 22 && db < 38);
        // FREEZE holds it
        auto fz = paramsOf (FxType::Space, { { 0, 1.0f }, { 10, 1.0f } });
        auto noise = noiseBurst (48000 * 5, 48000 * 5);
        // (the input is ignored while frozen: freeze after half a second of noise)
        auto fx = makeEffect (FxType::Space); fx->prepare (48000);
        auto open = paramsOf (FxType::Space, { { 0, 1.0f } });
        for (int i = 0; i < 48000 * 5; i += 480)
            fx->process (noise.L.data() + i, noise.R.data() + i, 480, i < 24000 ? open.data() : fz.data(), 120.0);
        const double f1 = rms2 (noise, 48000, 52800), f4 = rms2 (noise, 48000 * 4, 48000 * 4 + 4800);
        std::printf ("SPACE frozen: %.3f after 1 s, %.3f after 4 s\n", f1, f4);
        CHECK (f4 > 0.6 * f1 && f1 > 0.01 && finiteAll (noise));
    }
    // SPACE SHIMMER: an octave up appears in the tail
    {
        Stereo tone { std::vector<float> (48000 * 3), std::vector<float> (48000 * 3) };
        for (int i = 0; i < 48000; ++i) tone.L[(size_t) i] = tone.R[(size_t) i] = 0.3f * (float) std::sin (2 * 3.14159265358979 * 440 * i / 48000.0);
        const auto plain = runFx (FxType::Space, tone, paramsOf (FxType::Space, { { 0, 1.0f }, { 2, 0.7f }, { 9, 0 } }).data());
        const auto shim = runFx (FxType::Space, tone, paramsOf (FxType::Space, { { 0, 1.0f }, { 2, 0.7f }, { 9, 1.0f } }).data());
        const double p880 = toneLevel (plain.L, 60000, 100000, 880), s880 = toneLevel (shim.L, 60000, 100000, 880);
        std::printf ("SPACE shimmer: 880 Hz in the tail %.5f without, %.5f with\n", p880, s880);
        CHECK (s880 > 4 * p880);
    }
    // TAPE ECHO: the heads at 1x, 2x and 3x the time (1/8 at 120 BPM), and runaway feedback stays bounded
    {
        const auto p = paramsOf (FxType::TapeEcho, { { 0, 0.5f }, { 1, 1 }, { 2, 0 }, { 3, 1.0f }, { 4, 0 }, { 5, 0 }, { 6, 0 }, { 7, 1 }, { 8, 0 }, { 9, 0 }, { 10, 1.0f } });
        auto in = impulse (40000); in.R[0] = 1.0f;
        auto out = runFx (FxType::TapeEcho, in, p.data());
        const int a = peakAfter (out.L, 10, 18000), b = peakAfter (out.L, 18000, 30000), c = peakAfter (out.L, 30000, 40000);
        std::printf ("TAPE ECHO heads at %d, %d, %d (expect 12000, 24000, 36000)\n", a, b, c);
        CHECK (std::abs (a - 12000) <= 3 && std::abs (b - 24000) <= 3 && std::abs (c - 36000) <= 3);
        const auto run = paramsOf (FxType::TapeEcho, { { 2, 1.0f }, { 6, 0.8f }, { 10, 1.0f } });
        auto loud = runFx (FxType::TapeEcho, noiseBurst (48000 * 6, 4800, 0.9f), run.data());
        const double late = rms2 (loud, 48000 * 5, 48000 * 6);
        std::printf ("TAPE ECHO at 115%% feedback: still %.3f after 5 s, peak %.2f\n", late, peakOf (loud));
        CHECK (late > 0.01 && peakOf (loud) < 1.5 && finiteAll (loud));
        // wow and flutter: the pitch moves (a steady tone comes back smeared)
        Stereo tone { std::vector<float> (48000 * 2), std::vector<float> (48000 * 2) };
        for (int i = 0; i < 48000 * 2; ++i) tone.L[(size_t) i] = tone.R[(size_t) i] = 0.3f * (float) std::sin (2 * 3.14159265358979 * 1000 * i / 48000.0);
        const auto steady = runFx (FxType::TapeEcho, tone, paramsOf (FxType::TapeEcho, { { 2, 0 }, { 4, 0 }, { 5, 0 }, { 8, 0 }, { 10, 1 } }).data());
        const auto wobbly = runFx (FxType::TapeEcho, tone, paramsOf (FxType::TapeEcho, { { 2, 0 }, { 4, 1 }, { 5, 1 }, { 8, 0 }, { 10, 1 } }).data());
        const double s1k = toneLevel (steady.L, 48000, 96000, 1000), w1k = toneLevel (wobbly.L, 48000, 96000, 1000);
        std::printf ("TAPE ECHO 1 kHz: %.4f steady, %.4f with wow and flutter\n", s1k, w1k);
        CHECK (w1k < 0.8 * s1k);
    }
    // ENSEMBLE: wide (left and right differ), about as loud as it went in
    for (int mode = 0; mode < 4; ++mode)
    {
        Stereo tone { std::vector<float> (48000), std::vector<float> (48000) };
        for (int i = 0; i < 48000; ++i) tone.L[(size_t) i] = tone.R[(size_t) i] = 0.4f * (float) std::sin (2 * 3.14159265358979 * 330 * i / 48000.0);
        const auto out = runFx (FxType::Ensemble, tone, paramsOf (FxType::Ensemble, { { 0, mode / 3.0f } }).data());
        double diff = 0; for (int i = 4800; i < 48000; ++i) diff += std::abs (out.L[(size_t) i] - out.R[(size_t) i]);
        const double ratio = rms2 (out, 4800, 48000) / rmsOf (tone.L, 4800, 48000);
        std::printf ("ENSEMBLE %s: level x%.2f, L-R %.1f\n", fxParamText (FxType::Ensemble, 0, paramsOf (FxType::Ensemble, { { 0, mode / 3.0f } }).data()).c_str(), ratio, diff);
        CHECK (ratio > 0.6 && ratio < 1.6 && diff > 50);
    }
    auto sine = [] (int n, double hz, float amp = 0.3f)
    {
        Stereo t { std::vector<float> ((size_t) n), std::vector<float> ((size_t) n) };
        for (int i = 0; i < n; ++i) t.L[(size_t) i] = t.R[(size_t) i] = amp * (float) std::sin (2 * 3.14159265358979 * hz * i / 48000.0);
        return t;
    };
    // ROOMS: the tail lasts about as long as DECAY says, the types differ
    {
        const float v = (float) (std::log (2.0 / 0.3) / std::log (40.0 / 0.3));
        const auto p = paramsOf (FxType::Rooms, { { 0, 1.0f }, { 3, v }, { 4, 0 }, { 6, 0 }, { 7, 0 }, { 8, 1 }, { 9, 0 } });
        auto out = runFx (FxType::Rooms, noiseBurst (48000 * 3, 4800), p.data());
        const double db = 20 * std::log10 (rms2 (out, 24000, 28800) / rms2 (out, 72000, 76800));
        std::printf ("ROOMS 2 s decay: fell %.1f dB in a second (expect ~30)\n", db);
        CHECK (db > 20 && db < 40);
    }
    // DUB DELAY: repeats on the beat, and HOLD keeps the loop going with nothing new coming in
    {
        auto out = runFx (FxType::DubDelay, impulse (30000), paramsOf (FxType::DubDelay, { { 0, 0.5f }, { 2, 0 }, { 3, 0.4f }, { 4, 0 }, { 5, 0 }, { 7, 0 }, { 8, 0 }, { 9, 1 } }).data());
        const int a = peakAfter (out.L, 10, 20000);
        std::printf ("DUB DELAY 1/8: repeat at %d (expect ~12000)\n", a);
        CHECK (std::abs (a - 12000) < 40);
        auto fx = makeEffect (FxType::DubDelay); fx->prepare (48000);
        auto open = paramsOf (FxType::DubDelay, { { 2, 0.5f }, { 9, 1.0f } }), held = open;
        held[6] = 1.0f;
        auto noise = noiseBurst (48000 * 5, 48000 * 5);
        for (int i = 0; i < 48000 * 5; i += 480) fx->process (noise.L.data() + i, noise.R.data() + i, 480, i < 24000 ? open.data() : held.data(), 120.0);
        const double h1 = rms2 (noise, 48000, 52800), h4 = rms2 (noise, 48000 * 4, 48000 * 4 + 4800);
        std::printf ("DUB DELAY held: %.3f after 1 s, %.3f after 4 s\n", h1, h4);
        CHECK (h1 > 0.02 && h4 > 0.7 * h1 && h4 < 1.3 * h1);
    }
    // BBD: a longer delay is darker
    {
        const auto shortP = paramsOf (FxType::BbdDelay, { { 0, (float) (std::log (100.0) / std::log (2000.0)) }, { 2, 0 }, { 4, 0 }, { 5, 0 }, { 8, 1 } });
        const auto longP = paramsOf (FxType::BbdDelay, { { 0, (float) (std::log (800.0) / std::log (2000.0)) }, { 2, 0 }, { 4, 0 }, { 5, 0 }, { 8, 1 } });
        auto a = runFx (FxType::BbdDelay, impulse (48000), shortP.data()), b = runFx (FxType::BbdDelay, impulse (48000), longP.data());
        const int at = peakAfter (a.L, 10, 20000);
        std::printf ("BBD 100 ms: repeat at %d; peak %.3f vs %.3f at 800 ms\n", at, a.L[(size_t) at], b.L[(size_t) peakAfter (b.L, 20000, 48000)]);
        CHECK (std::abs (at - 4800) < 30 && std::abs (b.L[(size_t) peakAfter (b.L, 20000, 48000)]) < std::abs (a.L[(size_t) at]));
    }
    // GRAIN DELAY: the pitch goes where PITCH says, in both modes
    for (int mode = 0; mode < 2; ++mode)
    {
        const auto up = runFx (FxType::Grain, sine (48000 * 2, 440), paramsOf (FxType::Grain, { { 0, (float) mode }, { 1, 0.5f }, { 3, 0 }, { 4, 1.0f }, { 5, 0 }, { 8, 1 } }).data());
        const auto same = runFx (FxType::Grain, sine (48000 * 2, 440), paramsOf (FxType::Grain, { { 0, (float) mode }, { 1, 0.5f }, { 3, 0 }, { 4, 0.5f }, { 5, 0 }, { 8, 1 } }).data());
        const double u880 = toneLevel (up.L, 48000, 96000, 880), u440 = toneLevel (up.L, 48000, 96000, 440);
        const double s440 = toneLevel (same.L, 48000, 96000, 440), s880 = toneLevel (same.L, 48000, 96000, 880);
        std::printf ("GRAIN %s: +12 -> 880 %.4f / 440 %.4f;  0 -> 440 %.4f / 880 %.4f\n", mode ? "GRAINS" : "REVERSE", u880, u440, s440, s880);
        CHECK (u880 > 4 * u440 && s440 > 4 * s880);
    }
    // GRAIN REVERSE plays backwards: a rising ramp comes back falling
    {
        Stereo ramp { std::vector<float> (48000 * 2), std::vector<float> (48000 * 2) };
        for (int i = 0; i < 48000 * 2; ++i) ramp.L[(size_t) i] = ramp.R[(size_t) i] = 0.5f * (float) ((i % 24000) / 24000.0) * (float) std::sin (2 * 3.14159265358979 * 1000 * i / 48000.0);
        const auto out = runFx (FxType::Grain, ramp, paramsOf (FxType::Grain, { { 0, 0 }, { 1, 0.5f }, { 3, 0 }, { 5, 0 }, { 8, 1 } }).data());   // 1/8 = 12000
        // within a reversed stretch the level falls: compare early and late quarters of stretches
        double early = 0, late = 0;
        for (int st = 4; st < 7; ++st) { early += rmsOf (out.L, st * 12000 + 1500, st * 12000 + 4500); late += rmsOf (out.L, st * 12000 + 7500, st * 12000 + 10500); }
        std::printf ("GRAIN REVERSE on a rising ramp: early %.3f, late %.3f in each stretch\n", early, late);
        CHECK (std::abs (early - late) > 0.05);
    }
    // MULTI-TAP: 4 straight taps, left and right in turn
    {
        auto out = runFx (FxType::MultiTap, impulse (60000), paramsOf (FxType::MultiTap, { { 0, 0.5f }, { 2, 0 }, { 3, 3.0f / 7 }, { 4, 0 }, { 5, 0 }, { 6, 1 }, { 7, 1 }, { 8, 1 } }).data());
        const int t1 = peakAfter (out.L, 10, 18000), t2 = peakAfter (out.R, 18000, 30000), t3 = peakAfter (out.L, 30000, 42000), t4 = peakAfter (out.R, 42000, 54000);
        std::printf ("MULTI-TAP: L %d, R %d, L %d, R %d (expect 12000 24000 36000 48000); R at the first %.3f\n", t1, t2, t3, t4, out.R[(size_t) t1]);
        CHECK (std::abs (t1 - 12000) <= 3 && std::abs (t2 - 24000) <= 3 && std::abs (t3 - 36000) <= 3 && std::abs (t4 - 48000) <= 3 && std::abs (out.R[(size_t) t1]) < 0.05);
    }
    // FLANGER: a comb with a notch at 1 / (2 x delay); through-zero at the centre is flat
    {
        const float man = (float) std::sqrt ((1.0 - 0.3) / 7.7);   // 1 ms
        auto comb = runFx (FxType::Flanger, noiseBurst (48000, 48000), paramsOf (FxType::Flanger, { { 1, 0 }, { 2, man }, { 3, 0.5f }, { 6, 0.5f } }).data());
        auto flat = runFx (FxType::Flanger, noiseBurst (48000, 48000), paramsOf (FxType::Flanger, { { 1, 0 }, { 2, man }, { 3, 0.5f }, { 4, 1 }, { 6, 0.5f } }).data());
        const double n500 = toneLevel (comb.L, 4800, 48000, 500), p1k = toneLevel (comb.L, 4800, 48000, 1000);
        const double f500 = toneLevel (flat.L, 4800, 48000, 500), f1k = toneLevel (flat.L, 4800, 48000, 1000);
        std::printf ("FLANGER 1 ms: 500 Hz %.5f vs 1 kHz %.5f; through-zero centred: %.5f vs %.5f\n", n500, p1k, f500, f1k);
        CHECK (n500 < 0.2 * p1k && f500 > 0.4 * f1k);
    }
    // TREMOLO synced to 1/4 at 120 BPM: two dips a second, down to nothing at full depth
    {
        auto out = runFx (FxType::Tremolo, sine (48000 * 2, 1000), paramsOf (FxType::Tremolo, { { 1, 0.75f }, { 2, 1 }, { 3, 1.0f } }).data());
        double lo = 1, hi = 0;
        for (int w = 48000; w < 96000; w += 480) { const double r = rmsOf (out.L, w, w + 480); lo = std::min (lo, r); hi = std::max (hi, r); }
        std::printf ("TREMOLO: level from %.4f to %.4f\n", lo, hi);
        CHECK (lo < 0.03 * hi && hi > 0.15);
        auto pan = runFx (FxType::Tremolo, sine (48000, 1000), paramsOf (FxType::Tremolo, { { 0, 0.5f }, { 1, 0.75f }, { 2, 1 }, { 3, 1.0f } }).data());
        double maxDiff = 0; for (int w = 4800; w < 48000; w += 480) maxDiff = std::max (maxDiff, std::abs (rmsOf (pan.L, w, w + 480) - rmsOf (pan.R, w, w + 480)));
        CHECK (maxDiff > 0.2);
    }
    // FREQ SHIFTER: +100 Hz moves a 1 kHz tone to 1.1 kHz; RING MOD makes 900 and 1100
    {
        const float f100 = (float) ((std::cbrt (0.1) + 1.0) / 2.0);
        auto sh = runFx (FxType::FreqShift, sine (48000, 1000), paramsOf (FxType::FreqShift, { { 0, 0 }, { 1, f100 }, { 2, 0.5f }, { 5, 1 } }).data());
        const double a1100 = toneLevel (sh.L, 4800, 48000, 1100), a900 = toneLevel (sh.L, 4800, 48000, 900), a1000 = toneLevel (sh.L, 4800, 48000, 1000);
        std::printf ("FREQ SHIFT +100: 1100 %.4f, 900 %.4f, 1000 %.4f\n", a1100, a900, a1000);
        CHECK (a1100 > 20 * a900 && a1100 > 20 * a1000);
        const float r100 = (float) (std::log (100.0) / std::log (2000.0));
        auto rm = runFx (FxType::FreqShift, sine (48000, 1000), paramsOf (FxType::FreqShift, { { 0, 1 }, { 1, r100 }, { 2, 0.5f }, { 5, 1 } }).data());
        const double r1100 = toneLevel (rm.L, 4800, 48000, 1100), r900 = toneLevel (rm.L, 4800, 48000, 900), r1000 = toneLevel (rm.L, 4800, 48000, 1000);
        std::printf ("RING MOD 100: 1100 %.4f, 900 %.4f, 1000 %.4f\n", r1100, r900, r1000);
        CHECK (r1100 > 10 * r1000 && r900 > 10 * r1000 && std::abs (r1100 - r900) < 0.3 * r1100);
    }
    // AUTO-FILTER: the envelope opens it (loud is brighter than quiet, relatively)
    {
        const auto p = paramsOf (FxType::AutoFilter, { { 1, 0.3f }, { 5, 0 }, { 6, 1.0f }, { 7, 0.2f } });
        auto quiet = runFx (FxType::AutoFilter, sine (24000, 3000, 0.01f), p.data()), loud = runFx (FxType::AutoFilter, sine (24000, 3000, 0.5f), p.data());
        const double gq = rmsOf (quiet.L, 4800, 24000) / 0.00707, gl = rmsOf (loud.L, 4800, 24000) / 0.3536;
        std::printf ("AUTO-FILTER 3 kHz through: quiet x%.3f, loud x%.3f\n", gq, gl);
        CHECK (gl > 3 * gq);
    }
    // DIMENSION: wide, but the two sides add up to (nearly) the dry sound
    {
        Stereo n = noiseBurst (48000, 48000);
        for (size_t i = 0; i < n.R.size(); ++i) n.R[i] = n.L[i];
        auto out = runFx (FxType::Dimension, n, paramsOf (FxType::Dimension, { { 0, 1 } }).data());
        double diff = 0, sumErr = 0, ref = 0;
        for (int i = 4800; i < 48000; ++i)
        {
            diff += std::abs (out.L[(size_t) i] - out.R[(size_t) i]);
            const double m = 0.5 * (out.L[(size_t) i] + out.R[(size_t) i]);
            sumErr += (m - n.L[(size_t) i]) * (m - n.L[(size_t) i]); ref += n.L[(size_t) i] * n.L[(size_t) i];
        }
        std::printf ("DIMENSION: L-R %.1f, mono sum off by %.1f dB\n", diff, 10 * std::log10 (sumErr / ref));
        CHECK (diff > 100 && sumErr / ref < 0.1);
    }
    // ROTARY: FAST spins the horn up to about 6.7 Hz (the level of a high tone pulses at that rate)
    {
        auto out = runFx (FxType::Rotary, sine (48000 * 6, 3000), paramsOf (FxType::Rotary, { { 0, 1 }, { 1, 0 }, { 2, 1.0f } }).data());
        // its level, 5 ms at a time, less its average
        std::vector<float> envl (out.L.size());
        for (size_t i = 0; i + 240 <= out.L.size(); i += 240) { const float r = (float) rmsOf (out.L, (int) i, (int) i + 240); for (size_t j = i; j < i + 240; ++j) envl[j] = r; }
        double mean = 0; for (int i = 48000 * 3; i < 48000 * 6; ++i) mean += envl[(size_t) i]; mean /= 48000 * 3;
        for (auto& e : envl) e -= (float) mean;
        const double fastA = toneLevel (envl, 48000 * 3, 48000 * 6, 6.7), slowA = toneLevel (envl, 48000 * 3, 48000 * 6, 0.8);
        std::printf ("ROTARY fast: envelope at 6.7 Hz %.4f, at 0.8 Hz %.4f\n", fastA, slowA);
        CHECK (fastA > 3 * slowA);
    }
    // no zipper noise: MIX and DELAY jumping between blocks don't click
    for (auto t : types)
    {
        Stereo tone { std::vector<float> (48000), std::vector<float> (48000) };
        for (int i = 0; i < 48000; ++i) tone.L[(size_t) i] = tone.R[(size_t) i] = 0.5f * (float) std::sin (2 * 3.14159265358979 * 100 * i / 48000.0);
        auto fx = makeEffect (t); fx->prepare (48000);
        auto a = paramsOf (t, {}), b = a;
        int mixAt = -1;
        for (int i = 0; i < (int) fxParams (t).size(); ++i) if (fxParams (t)[(size_t) i].name == "MIX") mixAt = i;
        if (mixAt < 0) for (int i = 0; i < (int) fxParams (t).size(); ++i) if (fxParams (t)[(size_t) i].name == "DEPTH") mixAt = i;
        CHECK (mixAt >= 0);
        a[(size_t) mixAt] = 0; b[(size_t) mixAt] = 1;
        if (t == FxType::Vast) { b[1] = 0.1f; }
        for (int i = 0; i < 48000; i += 480) fx->process (tone.L.data() + i, tone.R.data() + i, 480, (i / 4800) % 2 ? b.data() : a.data(), 120.0);
        double jump = 0;
        for (int i = 1; i < 48000; ++i) jump = std::max (jump, (double) std::abs (tone.L[(size_t) i] - tone.L[(size_t) i - 1]));
        std::printf ("%s: biggest step between samples %.4f\n", fxName (t).c_str(), jump);
        CHECK (jump < 0.06);
    }
    // how hard they work: 10 s of stereo at 48 kHz
    for (auto t : types)
    {
        auto in = noiseBurst (480000, 480000, 0.3f);
        const auto p = paramsOf (t, {});
        const auto t0 = std::chrono::steady_clock::now();
        runFx (t, in, p.data(), 256);
        const double secs = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count();
        std::printf ("%s: 10 s of audio in %.3f s\n", fxName (t).c_str(), secs);
    }
}

// ---- (Test Build 6, D7; TB6 CP2 review s6) the TREMOLO's rhythmic GATE
static void testTremoloGate()
{
    std::printf ("\n== TREMOLO: the rhythmic GATE (Test Build 6, D7)\n");
    const double sr = 48000, bpm = 120;   // a 1/16 step: 0.125 s, 6000 samples
    auto params = [] {
        std::array<float, kFxParams> p {};
        const auto& d = fxParams (FxType::Tremolo);
        for (size_t i = 0; i < d.size(); ++i) p[i] = d[i].def;
        return p;
    };
    CHECK (fxParams (FxType::Tremolo).size() == 12 && fxParams (FxType::Tremolo)[10].hidden && fxParams (FxType::Tremolo)[11].hidden && ! fxParams (FxType::Tremolo)[6].hidden);
    // 1. the GATE OFF: parameters 7-12 change nothing - the TREMOLO is as it was, in every mode
    {
        bool same = true;
        for (int mode = 0; mode < 3; ++mode)
        {
            auto a = params(), b = params();
            a[0] = b[0] = mode / 2.0f; a[2] = b[2] = 1.0f;
            for (int i = 6; i < 12; ++i) a[(size_t) i] = 0.0f;
            b[7] = 1.0f; b[8] = 0.7f; b[9] = 0.9f; b[10] = 0.3f; b[11] = 0.6f;   // (anything, with the GATE OFF)
            auto fa = makeEffect (FxType::Tremolo), fb = makeEffect (FxType::Tremolo);
            fa->prepare (sr); fb->prepare (sr);
            std::vector<float> L1 (512), R1 (512), L2 (512), R2 (512);
            for (int blk = 0; blk < 200; ++blk)
            {
                for (int i = 0; i < 512; ++i) L1[(size_t) i] = L2[(size_t) i] = (float) std::sin (0.03 * (blk * 512 + i)), R1[(size_t) i] = R2[(size_t) i] = (float) std::cos (0.021 * (blk * 512 + i));
                fb->setTransport (blk * 0.02, true, blk % 9 == 0);   // (positions and notes: ignored with the GATE OFF)
                fa->process (L1.data(), R1.data(), 512, a.data(), bpm);
                fb->process (L2.data(), R2.data(), 512, b.data(), bpm);
                same &= L1 == L2 && R1 == R2;
            }
        }
        std::printf ("GATE OFF: TREMOLO / AUTO-PAN / HARMONIC bit-identical whatever parameters 7-12 hold: %s\n", same ? "yes" : "NO");
        CHECK (same);
    }
    // the gain of each step, the song playing from `startPpq`: DC through it, the middle of each step measured
    auto stepGains = [&] (std::array<float, kFxParams> p, double startPpq, int steps, bool hitAtStart)
    {
        auto fx = makeEffect (FxType::Tremolo); fx->prepare (sr);
        std::vector<float> g;
        std::vector<float> L (400), R (400);
        double ppq = startPpq;
        const int blocksPerStep = 6000 / 400;   // (15 blocks a step exactly)
        for (int st = 0; st < steps; ++st)
            for (int b = 0; b < blocksPerStep; ++b)
            {
                std::fill (L.begin(), L.end(), 1.0f); std::fill (R.begin(), R.end(), 1.0f);
                fx->setTransport (ppq, true, hitAtStart && st == 0 && b == 0);
                fx->process (L.data(), R.data(), 400, p.data(), bpm);
                if (b == blocksPerStep / 2) g.push_back (L[200]);   // (the middle of the step)
                ppq += 400.0 / sr * bpm / 60.0;
            }
        return g;
    };
    // 2. LOOP, synced to 1/16, DEPTH 100 %: the steps of the pattern, on the beat
    {
        auto p = params();
        p[2] = 1.0f; p[1] = 1.0f / 11.0f; p[3] = 1.0f; p[kGateMode] = 1.0f / 3.0f; p[kGateSteps] = 0.5f; p[kGateSmooth] = 0.0f;
        CHECK (divisionName (p[1]) == "1/16" && fxParamText (FxType::Tremolo, kGateMode, p.data()) == "LOOP" && fxParamText (FxType::Tremolo, kGateSteps, p.data()) == "16");
        setGatePattern (p.data(), 0x0000B6B5u);
        CHECK (gatePattern (p.data()) == 0x0000B6B5u && gateStepCount (p.data()) == 16);
        const auto g = stepGains (p, 0.0, 32, false);
        bool ok = true;
        for (int st = 0; st < 32; ++st) ok &= std::abs (g[(size_t) st] - (((0xB6B5u >> (st % 16)) & 1u) ? 1.0f : 0.0f)) < 1e-3f;
        // started at beat 2 (ppq 1): the song's step 4 comes first - locked to the song, not to when it started
        const auto g2 = stepGains (p, 1.0, 8, false);
        bool lock = true;
        for (int st = 0; st < 8; ++st) lock &= std::abs (g2[(size_t) st] - (((0xB6B5u >> ((st + 4) % 16)) & 1u) ? 1.0f : 0.0f)) < 1e-3f;
        std::printf ("GATE LOOP 1/16 x 16: the pattern step by step %s; started at beat 2, on the beat %s\n", ok ? "yes" : "NO", lock ? "yes" : "NO");
        CHECK (ok && lock);
        // DEPTH 50 %: a closed step at half
        p[3] = 0.5f;
        const auto g3 = stepGains (p, 0.0, 2, false);
        CHECK (std::abs (g3[1] - 0.5f) < 1e-3f && std::abs (g3[0] - 1.0f) < 1e-3f);
        // 8 and 32 steps; the second word is steps 17-32
        p[3] = 1.0f; p[kGateSteps] = 1.0f; setGatePattern (p.data(), 0x80000001u);
        const auto g32 = stepGains (p, 0.0, 33, false);
        CHECK (g32[0] > 0.999f && g32[1] < 1e-3f && g32[30] < 1e-3f && g32[31] > 0.999f && g32[32] > 0.999f);
        p[kGateSteps] = 0.0f; setGatePattern (p.data(), 0x00000081u);
        const auto g8 = stepGains (p, 0.0, 9, false);
        CHECK (g8[0] > 0.999f && g8[7] > 0.999f && g8[8] > 0.999f && g8[1] < 1e-3f);
    }
    // 3. the edges never click: SMOOTH at its least (0.5 ms) - the largest change from one sample to the next
    {
        auto p = params();
        p[2] = 1.0f; p[1] = 1.0f / 11.0f; p[3] = 1.0f; p[kGateMode] = 1.0f / 3.0f; p[kGateSmooth] = 0.0f; setGatePattern (p.data(), 0x55555555u);
        auto fx = makeEffect (FxType::Tremolo); fx->prepare (sr);
        std::vector<float> L (480), R (480);
        float prev = 1.0f, worst = 0.0f;
        double ppq = 0.0;
        for (int b = 0; b < 400; ++b)
        {
            std::fill (L.begin(), L.end(), 1.0f); std::fill (R.begin(), R.end(), 1.0f);
            fx->setTransport (ppq, true, false); fx->process (L.data(), R.data(), 480, p.data(), bpm);
            for (float v : L) { worst = std::max (worst, std::abs (v - prev)); prev = v; }
            ppq += 0.02;
        }
        std::printf ("GATE edges, SMOOTH 0.5 ms: largest change in one sample %.4f (a hard gate: 1.0)\n", worst);
        CHECK (worst < 0.05f && worst > 0.01f);
        CHECK (fxParamText (FxType::Tremolo, kGateSmooth, p.data()) == "0.5 MS");
    }
    // 4. SWING at its longest: the first of each pair 1.5 steps, the second 0.5
    {
        auto p = params();
        p[2] = 1.0f; p[1] = 1.0f / 11.0f; p[3] = 1.0f; p[kGateMode] = 1.0f / 3.0f; p[kGateSmooth] = 0.0f; p[kGateSwing] = 1.0f;
        setGatePattern (p.data(), 0x5555u);   // open, closed, open, closed ...
        auto fx = makeEffect (FxType::Tremolo); fx->prepare (sr);
        std::vector<float> L (60), R (60);
        auto at = [&] (double steps) {
            std::fill (L.begin(), L.end(), 1.0f); std::fill (R.begin(), R.end(), 1.0f);
            for (int w = 0; w < 30; ++w) { std::fill (L.begin(), L.end(), 1.0f); fx->setTransport (steps * 0.25, true, false); fx->process (L.data(), R.data(), 60, p.data(), bpm); }
            return L[0];
        };
        const float a = at (1.2), b = at (1.6), c = at (2.2);
        CHECK (a > 0.999f && b < 1e-3f && c > 0.999f);
    }
    // 5. RETRIG and ONE-SHOT, through the mixer: an instrument's insert, its notes from MixerEngine::noteHit
    {
        auto m = std::make_unique<MixerSettings>();
        m->gateOn = true;   // (the song has switched a GATE on)
        auto& sl = m->inst[2][0];
        sl.type = FxType::Tremolo;
        const auto d = params(); std::copy (d.begin(), d.end(), sl.p);
        sl.p[2] = 1.0f; sl.p[1] = 1.0f / 11.0f; sl.p[3] = 1.0f; sl.p[kGateSmooth] = 0.0f;
        setGatePattern (sl.p, 0xFFF0u);   // closed 4 steps, then open
        auto mx = std::make_unique<MixerEngine>(); mx->prepare (sr); mx->syncEffectsNow (*m);
        std::vector<float> L (480), R (480);
        double ppq = 0.0;
        auto block = [&] { std::fill (L.begin(), L.end(), 1.0f); std::fill (R.begin(), R.end(), 1.0f); mx->setTransport (ppq, true); mx->processInstrument (*m, 2, L.data(), R.data(), 480, bpm); ppq += 0.02; return L[479]; };
        // RETRIG: a note mid-step - closed again from there, for 4 steps
        sl.p[kGateMode] = 2.0f / 3.0f;
        for (int b = 0; b < 80; ++b) block();   // (6.4 steps in: open)
        const float before = block();
        mx->noteHit (5, 2);                     // (instrument 3 on track 6)
        const float after = block();
        for (int b = 0; b < 12 * 5; ++b) block();   // (12.5 blocks a step: 4.9 steps on)
        const float later = block();
        std::printf ("GATE RETRIG on an instrument's insert: %.3f before its note, %.3f after, %.3f four steps on\n", before, after, later);
        CHECK (before > 0.999f && after < 1e-3f && later > 0.999f);
        // a note on another instrument doesn't retrigger it
        mx->noteHit (5, 7); CHECK (block() > 0.999f);
        // ONE-SHOT: open until its note, the pattern once (its last step closed), then open - where a LOOP would close again
        sl.p[kGateMode] = 1.0f; setGatePattern (sl.p, 0x7FF0u);
        mx->syncEffectsNow (*m);
        float open1 = 1.0f; for (int b = 0; b < 30; ++b) open1 = std::min (open1, block());
        mx->noteHit (0, 2);
        const float shut = block();
        float last = 1.0f; for (int b = 0; b < 200; ++b) { const float v = block(); if (b > 190) last = std::min (last, v); }   // (step 15: closed)
        float rest = 1.0f; for (int b = 0; b < 40; ++b) rest = std::min (rest, block());                                     // (done: open)
        std::printf ("GATE ONE-SHOT: %.3f before its note, %.3f after, %.3f at its last step, %.3f once done\n", open1, shut, last, rest);
        CHECK (open1 > 0.999f && shut < 1e-3f && last < 1e-3f && rest > 0.999f);
        // against a plain TREMOLO (its GATE OFF) in a second mixer: the same output, sample for sample
        auto sameAsPlain = [&] (MixerSettings& test, bool automate)
        {
            auto ref = std::make_unique<MixerSettings> (test);
            ref->inst[2][0].p[kGateMode] = 0.0f; ref->gateOn = false;
            auto a = std::make_unique<MixerEngine>(), b = std::make_unique<MixerEngine>();
            a->prepare (sr); b->prepare (sr); a->syncEffectsNow (test); b->syncEffectsNow (*ref);
            if (automate) a->setAutomation (instrumentSlot (2, 0), kGateMode, 1.0f / 3.0f);
            std::vector<float> La (480), Ra (480), Lb (480), Rb (480);
            bool same = true; double q = 0.0;
            for (int blk = 0; blk < 200; ++blk)
            {
                for (int i = 0; i < 480; ++i) La[(size_t) i] = Lb[(size_t) i] = Ra[(size_t) i] = Rb[(size_t) i] = (float) std::sin (0.01 * (blk * 480 + i));
                a->setTransport (q, true); b->setTransport (q, true);
                if (blk % 13 == 0) { a->noteHit (0, 2); b->noteHit (0, 2); }
                a->processInstrument (test, 2, La.data(), Ra.data(), 480, bpm); b->processInstrument (*ref, 2, Lb.data(), Rb.data(), 480, bpm);
                same &= La == Lb && Ra == Rb; q += 0.02;
            }
            return same;
        };
        // a song that hasn't switched a GATE on (one from before, holding leftovers in a TREMOLO's unused parameters): inert
        m->gateOn = false; sl.p[kGateMode] = 1.0f / 3.0f;
        const bool inert = sameAsPlain (*m, false);
        // and the mode is the slot's own setting: automation can't switch it on
        m->gateOn = true; sl.p[kGateMode] = 0.0f;
        const bool notAutomated = sameAsPlain (*m, true);
        std::printf ("GATE in a song that hasn't switched it on: a plain TREMOLO %s; automating the mode changes nothing %s\n", inert ? "yes" : "NO", notAutomated ? "yes" : "NO");
        CHECK (inert && notAutomated && ! fxParams (FxType::Tremolo)[kGateMode].target() && fxParams (FxType::Tremolo)[kGateSteps].target());
    }
    // 6. a song with a GATE on is v41 (an earlier build refuses it); with it OFF, as before
    {
        auto s = std::make_unique<Song> (makeSong());
        auto& sl = s->mixer.ch[0].inserts[1];
        sl.type = FxType::Tremolo;
        const auto d = params(); std::copy (d.begin(), d.end(), sl.p);
        CHECK (! tremoloGateOn (sl) && ! s->usesTremoloGate() && ! s->needsV41());
        sl.p[kGateMode] = 1.0f / 3.0f;
        CHECK (tremoloGateOn (sl) && ! s->needsV41());   // (set, but the song hasn't switched GATEs on: an older song's leftover)
        s->mixer.gateOn = true;
        CHECK (s->usesTremoloGate() && s->needsV41());
    }
}

// ---- (Test Build 6, ModEngine extension) the legacy modulators' outputs over a scripted run. Tests/data/mod_legacy_trace.f32
// was written by the engine as it was before the extension (d48253f, PRV_WRITE_MODTRACE=<file>); this uses only what that
// engine had, so the same run on the extended engine must give the same numbers (a modulator that leaves the new settings
// alone runs exactly as before)
static std::string engineTestData (const char* name)
{
    std::string f = __FILE__;
    const auto cut = f.find_last_of ("/\\");
    return (cut == std::string::npos ? std::string() : f.substr (0, cut + 1)) + "data/" + name;
}

static std::vector<float> modLegacyTrace()
{
    std::vector<float> out;
    auto ms = std::make_unique<ModSettings>();
    int k = 0;
    for (int sh = 0; sh < 6; ++sh, ++k)
    {
        auto& m = ms->mod[k];
        initModulator (m, ModSource::Lfo);
        m.p[0] = sh / 5.0f; m.p[1] = 0.3f + 0.1f * sh; m.p[2] = (sh % 2) ? 1.0f : 0.0f; m.p[3] = (sh == 2 || sh == 5) ? 1.0f : 0.0f;
        m.p[4] = 0.13f * sh; m.p[5] = sh == 2 ? 2.0f / (float) kMixTracks : 0.0f;
        m.route[0] = { k % 4, 1, 0.3f + 0.05f * sh, 0.5f, "R" };
    }
    for (int i = 0; i < 2; ++i, ++k)
    {
        auto& m = ms->mod[k];
        initModulator (m, ModSource::Stepper);
        m.p[0] = (2.0f + 3.0f * i) / 11.0f; m.p[1] = (5.0f + 9.0f * i) / 15.0f; m.p[2] = i == 0 ? 0.0f : 0.35f; m.p[3] = i == 1 ? 1.0f : 0.0f;
        for (int st = 0; st < kModSteps; ++st) m.steps[st] = (float) ((st * 7 + i * 3) % 16) / 15.0f;
        m.route[0] = { 2, 3, -0.4f, 0.5f, "S" };
    }
    for (int i = 0; i < 2; ++i, ++k)
    {
        auto& m = ms->mod[k];
        initModulator (m, ModSource::Random);
        m.p[0] = 0.4f + 0.2f * i; m.p[1] = i == 0 ? 1.0f : 0.0f; m.p[2] = i == 1 ? 0.6f : 0.0f;
        m.route[0] = { kModStripBase + i, 0, -0.5f, 0.5f, "V" };
    }
    for (int i = 0; i < 2; ++i, ++k)
    {
        auto& m = ms->mod[k];
        initModulator (m, ModSource::Follower);
        m.p[0] = (float) i / (float) (kMixTracks - 1); m.p[1] = 0.1f + 0.3f * i; m.p[2] = 0.5f - 0.2f * i; m.p[3] = 0.25f;
        m.route[0] = { kModStripBase + 2, i, -1.0f, 0.5f, "D" };
    }
    initModulator (ms->mod[k], ModSource::Key); ms->mod[k].p[0] = 0.1f; ms->mod[k].p[1] = 0.6f; ms->mod[k].route[0] = { 1, 0, 0.5f, 0.5f, "K" }; ++k;
    initModulator (ms->mod[k], ModSource::Velocity); ms->mod[k].p[0] = 1.0f / (float) kMixTracks; ++k;
    initModulator (ms->mod[k], ModSource::Macro); ms->mod[k].p[0] = 0.3f; ms->mod[k].route[0] = { 3, 2, 0.8f, 0.5f, "M" }; ++k;
    initModulator (ms->mod[k], ModSource::Macro); ms->mod[k].p[0] = 0.7f; ++k;

    auto me = std::make_unique<ModEngine>();
    me->prepare (48000);
    const int sizes[] = { 480, 64, 1, 256, 512, 37 };
    double ppq = 0.0;
    bool playing = false;
    std::vector<float> sig (512);
    for (int b = 0; b < 600; ++b)
    {
        const int n = sizes[b % 6];
        const double bpm = b < 300 ? 120.0 : 174.0;
        if (b == 50) { playing = true; ppq = 0.0; }
        if (b == 400) playing = false;
        if (b == 450) { playing = true; ppq = 3.3; }
        if (b % 23 == 0) me->noteOn ((b / 23) % 3, 30 + b % 40, (float) (b % 7) / 7.0f);
        if (b == 300) me->setMacro (14, 0.8f);
        if (b == 350) me->setMacro (14, -1.0f);
        for (int t = 0; t < 3; ++t)
        {
            const float lvl = (float) (0.5 + 0.5 * std::sin (0.07 * b + t));
            for (int i = 0; i < n; ++i) sig[(size_t) i] = lvl * (float) ((i % 9) - 4) / 4.0f;
            me->listen (t, sig.data(), sig.data(), n);
        }
        me->setTransport (ppq, playing);
        me->run (*ms, n, bpm);
        // (D8, 32 modulators) the trace holds the 16 the engine had when it was written; 17-32 are off here and must stay silent
        for (int m = 0; m < kModsLegacy; ++m) out.push_back (me->output (m));
        for (int m = kModsLegacy; m < kMods; ++m) if (me->output (m) != 0.0f) out.push_back (std::numeric_limits<float>::quiet_NaN());
        for (int sl = 0; sl < 4; ++sl) for (int pr = 0; pr < 4; ++pr) out.push_back (me->slotOffset[sl][pr]);
        for (int t = 0; t < 3; ++t) for (int pr = 0; pr < kModStripParams; ++pr) out.push_back (me->stripMul[t][pr]);
        if (playing) ppq += (double) n / 48000.0 * bpm / 60.0;
    }
    return out;
}

// ---- (Test Build 6, TB6 CP2 review s2) the ModEngine extension: ENV (ADSR), MSEG, LFO OFFSET / DELAY / FADE / UNIPOLAR /
// ONE-SHOT / DRAWN, STEPPER 32 steps / SWING / ONE-SHOT - and every legacy modulator exactly as before
static void testModExtension()
{
    std::printf ("\n== modulation: the ModEngine extension (Test Build 6)\n");
    // (sanitizer controls, CLAUDE.md: a check that can't fail proves nothing) PRV_PLANT_MODEXT=asan reads one point past a
    // drawn shape's points on the heap - ASan must report it; =ubsan overflows a signed int - UBSan must report it
    if (const char* plant = std::getenv ("PRV_PLANT_MODEXT"))
    {
        if (std::string (plant) == "asan")
        {
            auto* pts = new ModPoint[kModPoints];
            volatile float past = pts[kModPoints].v;   // (planted: a heap-buffer-overflow)
            std::printf ("planted ASan control read %f\n", (double) past);
            delete[] pts;
        }
        if (std::string (plant) == "ubsan")
        {
            volatile int big = 2147483647;
            const int over = big + (int) std::strlen (plant);   // (planted: signed overflow)
            std::printf ("planted UBSan control %d\n", over);
        }
    }
    // 1. legacy: the scripted run against the engine before the extension
    {
        const auto now = modLegacyTrace();
        std::vector<float> gold;
        if (FILE* f = std::fopen (engineTestData ("mod_legacy_trace.f32").c_str(), "rb"))
        {
            uint8_t b[4];
            while (std::fread (b, 1, 4, f) == 4) { const uint32_t u = (uint32_t) b[0] | ((uint32_t) b[1] << 8) | ((uint32_t) b[2] << 16) | ((uint32_t) b[3] << 24); float v; std::memcpy (&v, &u, 4); gold.push_back (v); }
            std::fclose (f);
        }
        int exact = 0; double worst = 0;
        for (size_t i = 0; i < std::min (now.size(), gold.size()); ++i) { exact += now[i] == gold[i]; worst = std::max (worst, (double) std::abs (now[i] - gold[i])); }
        std::printf ("legacy modulators: %d / %d values identical to the engine before the extension, largest difference %.3g\n", exact, (int) gold.size(), worst);
        CHECK (gold.size() == now.size() && ! gold.empty());
        CHECK (worst <= 1e-5);   // (exactly 0 on the platform that wrote the file; other maths libraries may differ in the last bits)
    }
    auto ms = std::make_unique<ModSettings>();
    auto me = std::make_unique<ModEngine>();
    me->prepare (48000);
    const int blk = 48;   // 1 ms blocks
    auto runMs = [&] (double ms_) { const int b = (int) std::lround (ms_); for (int i = 0; i < b; ++i) me->run (*ms, blk, 120); };
    // 2. ENV, GATE: attack 10 ms, decay 100 ms to 0.6, release 100 ms
    {
        auto& e = ms->mod[0];
        initModulator (e, ModSource::Env);
        e.p[0] = 0.25f; e.p[1] = 0.5f; e.p[2] = 0.6f; e.p[3] = 0.5f;
        e.route[0] = { 0, 1, 1.0f, 0.5f, "E" };
        CHECK (std::abs (modEnvSeconds (0.25f) - 0.01) < 1e-9 && std::abs (modEnvSeconds (0.5f) - 0.1) < 1e-9 && modEnvSeconds (0.0f) == 0.0);
        CHECK (modParamText (ModSource::Env, 0, e.p) == "10 MS" && modParamText (ModSource::Env, 5, e.p) == "OFF" && modSourceName (ModSource::Env) == "ENV");
        e.source = ModSource::Off; me->noteOn (5, 37, 1.0f); me->run (*ms, blk, 120); e.source = ModSource::Env;   // (a note, a block before the ENV is on)
        runMs (5); CHECK (me->output (0) == 0.0f);   // idle until a note - one played before it was switched on is not its trigger
        me->noteOff (5);   // (with NOTES FROM ANY TRACK, a note held on any track keeps the gate open)
        me->noteOn (2, 37, 1.0f);
        runMs (5); const float a5 = me->output (0);
        runMs (5); const float a10 = me->output (0);
        runMs (100); const float d = me->output (0);
        runMs (200); const float sus = me->output (0);
        me->noteOff (2);
        runMs (50); const float r50 = me->output (0);
        runMs (50); const float r100 = me->output (0);
        std::printf ("ENV GATE: 5 ms %.3f, 10 ms %.3f, +100 ms %.3f, held %.3f; released: 50 ms %.4f, 100 ms %.4f; cutoff offset %.3f\n", a5, a10, d, sus, r50, r100, me->slotOffset[0][1]);
        CHECK (std::abs (a5 - 0.5f) < 0.01f && a10 == 1.0f && d == 0.6f && sus == 0.6f && std::abs (r50 - 0.6f * std::exp (-3.5f)) < 1e-3f && r100 == 0.0f);
        // a retrigger starts from where it is (no jump), a short note (on and OFF in one block) still reaches the top
        me->noteOn (2, 37, 1.0f); runMs (3); const float mid = me->output (0);
        me->noteOff (2); me->noteOn (2, 40, 1.0f); me->run (*ms, blk, 120); const float again = me->output (0);
        CHECK (again >= mid && again - mid < 0.11f);
        runMs (400); me->noteOff (2); runMs (200);
        me->noteOn (2, 37, 1.0f); me->noteOff (2);
        float top = 0; for (int i = 0; i < 40; ++i) { me->run (*ms, blk, 120); top = std::max (top, me->output (0)); }
        CHECK (top > 0.9f && me->output (0) < 0.2f);   // (the attack ends inside a block and the release starts there: the block's end shows just under the top)
        // NOTES FROM TRACK 2: track 4's notes don't start it
        e.p[4] = 2.0f / (float) kMixTracks; runMs (300);
        CHECK (me->output (0) == 0.0f);
        me->noteOn (3, 37, 1.0f); runMs (20); CHECK (me->output (0) == 0.0f);
        me->noteOn (1, 37, 1.0f); runMs (20); CHECK (me->output (0) > 0.6f);
        // STOP lets go of the tracks' notes
        me->setTransport (0, true); runMs (2); me->setTransport (0, false); runMs (150);
        CHECK (me->output (0) == 0.0f);
        // ONE-SHOT: attack, decay, release with the note still held
        e.p[4] = 0.0f; e.p[5] = 1.0f;
        me->noteOn (0, 37, 1.0f); runMs (10); const float o10 = me->output (0);
        runMs (100); runMs (100);
        CHECK (o10 == 1.0f && me->output (0) == 0.0f);
        me->noteOff (0);
        CHECK (modSummary (e) == "ENV ONE-SHOT");
        e = Modulator {};
    }
    // 3. MSEG: the default rise and fall over 1 BAR (2 s at 120), once; LOOP; a SUSTAIN point; bends
    {
        auto& g = ms->mod[1];
        initModulator (g, ModSource::Mseg);
        CHECK (g.x.numPts == 3 && modParamText (ModSource::Mseg, 0, g.p) == "1 BAR" && g.usesV41());
        CHECK (std::abs (modShapeAt (g.x, 0.05) - 0.5) < 1e-6 && modShapeAt (g.x, 0.1f) == 1.0 && modShapeAt (g.x, 1.0) == 0.0 && modShapeAt (g.x, 2.0) == 0.0);
        ModExt lin; lin.numPts = 2; lin.pts[0] = { 0, 0, 0 }; lin.pts[1] = { 1, 1, 0 };
        CHECK (std::abs (modShapeAt (lin, 0.5) - 0.5) < 1e-9);
        lin.pts[0].curve = 1.0f;  CHECK (modShapeAt (lin, 0.5) < 0.1);
        lin.pts[0].curve = -1.0f; CHECK (modShapeAt (lin, 0.5) > 0.9);
        runMs (5); CHECK (me->output (1) == 0.0f);   // idle: at its end
        me->noteOn (4, 37, 1.0f);
        runMs (100); const float up = me->output (1);
        runMs (100); const float peak = me->output (1);
        runMs (1750); const float late = me->output (1);
        runMs (100); const float end = me->output (1);
        std::printf ("MSEG 1 BAR once: 100 ms %.3f, 200 ms %.3f, 1.95 s %.4f, after %.3f\n", up, peak, late, end);
        CHECK (std::abs (up - 0.5f) < 0.01f && peak == 1.0f && late > 0.0f && late < 0.05f && end == 0.0f);
        // LOOP, synced, not retriggered: locked to the song (the peak at 0.4 beats)
        g.p[2] = 1.0f; g.p[3] = 0.0f;
        me->setTransport (0.4, true); me->run (*ms, 1, 120); const float lk = me->output (1);
        me->setTransport (4.4, true); me->run (*ms, 1, 120); const float lk2 = me->output (1);
        CHECK (lk == 1.0f && lk2 == 1.0f);
        me->setTransport (0, false); me->run (*ms, 1, 120);
        // a SUSTAIN point (the top) holds while the note is held
        g.p[2] = 0.0f; g.p[3] = 1.0f; g.x.sustainPt = 1;
        me->noteOn (4, 37, 1.0f); runMs (1500); const float held = me->output (1);
        me->noteOff (4); runMs (900); const float rel = me->output (1);
        runMs (1000); const float relEnd = me->output (1);
        const double want = modShapeAt (g.x, 0.1f + 0.45);   // (900 ms of its 2 s on from the top)
        std::printf ("MSEG SUSTAIN at its top: held %.3f, 900 ms after OFF %.3f (the shape there %.3f), then %.3f\n", held, rel, want, relEnd);
        CHECK (held == 1.0f && std::abs (rel - want) < 0.01 && relEnd == 0.0f);
        g = Modulator {};
    }
    // 4. LFO: UNIPOLAR, OFFSET, DELAY / FADE, ONE-SHOT, DRAWN
    {
        auto& l = ms->mod[2];
        initModulator (l, ModSource::Lfo);
        l.p[2] = 0.0f; l.p[1] = 0.6f;   // free, ~1.26 Hz
        CHECK (! l.usesV41() && modBipolar (l));
        l.x.unipolar = true;
        CHECK (l.usesV41() && ! modBipolar (l));
        float lo = 9, hi = -9;
        for (int i = 0; i < 2000; ++i) { me->run (*ms, blk, 120); lo = std::min (lo, me->output (2)); hi = std::max (hi, me->output (2)); }
        CHECK (lo >= 0.0f && lo < 0.01f && hi > 0.99f && hi <= 1.0f);
        l.x.unipolar = false; l.x.offset = 0.5f;
        lo = 9; hi = -9;
        for (int i = 0; i < 2000; ++i) { me->run (*ms, blk, 120); lo = std::min (lo, me->output (2)); hi = std::max (hi, me->output (2)); }
        CHECK (std::abs (lo + 0.5f) < 0.01f && hi == 1.0f);   // (moved up, held at the top)
        l.x.offset = 0.0f;
        // DELAY 100 ms then FADE 100 ms from a note (RETRIG)
        l.p[3] = 1.0f; l.p[0] = 0.8f;   // square
        l.x.delay = 0.5f; l.x.fade = 0.5f;
        CHECK (modLfoTimeText (0.5f, false) == "100 MS" && modLfoTimeText (0.0f, false) == "OFF" && modLfoTimeText (6.0f / 11.0f, true) == "1/4");
        me->noteOn (0, 37, 1.0f); me->run (*ms, blk, 120);
        runMs (90); const float dly = me->output (2);
        runMs (60); const float half = std::abs (me->output (2));
        runMs (100); const float full = std::abs (me->output (2));
        std::printf ("LFO DELAY 100 ms / FADE 100 ms: 91 ms %.3f, 151 ms |%.3f|, 251 ms |%.3f|\n", dly, half, full);
        CHECK (dly == 0.0f && half > 0.45f && half < 0.56f && full == 1.0f);
        l.x.delay = l.x.fade = 0.0f;
        // ONE-SHOT: a SAW UP once from its trigger, then held at its top
        l.p[0] = 0.4f; l.x.oneShot = true;
        CHECK (modParamText (ModSource::Lfo, 0, l.p) == "SAW UP");
        me->noteOn (0, 37, 1.0f); me->run (*ms, 1, 120);
        const float st = me->output (2);
        runMs (2000); const float hold = me->output (2);
        runMs (500); const float hold2 = me->output (2);
        CHECK (st < -0.99f && hold == 1.0f && hold2 == 1.0f);
        l.x.oneShot = false;
        // DRAWN: the triangle drawn, as a wave from -1 to 1
        modDefaultShape (l.x, ModSource::Lfo); l.x.drawn = true; l.p[3] = 0.0f; l.p[4] = 0.0f;
        lo = 9; hi = -9;
        for (int i = 0; i < 2000; ++i) { me->run (*ms, blk, 120); lo = std::min (lo, me->output (2)); hi = std::max (hi, me->output (2)); }
        CHECK (lo < -0.98f && hi > 0.98f);
        l = Modulator {};
    }
    // 5. STEPPER: 32 steps, SWING, ONE-SHOT
    {
        auto& p = ms->mod[3];
        initModulator (p, ModSource::Stepper);
        p.p[0] = 1.0f / 11.0f;   // 1/16
        p.x.stepCount = 32;
        for (int i = 0; i < kModStepsMax - kModSteps; ++i) p.x.steps2[i] = 0.5f + i / 64.0f;
        CHECK (modStepCount (p) == 32 && modStepValue (p, 20) == p.x.steps2[4] && modSummary (p) == "STEPPER 32 X 1/16");
        bool ok = true;
        for (int q = 0; q < 64; ++q) { me->setTransport (q * 0.25 + 0.05, true); me->run (*ms, 1, 120); ok &= me->output (3) == modStepValue (p, q % 32); }
        CHECK (ok);
        // SWING at its longest: the first of each pair 1.5 steps long, the second 0.5
        p.x.swing = 1.0f;
        me->setTransport (1.2 * 0.25, true); me->run (*ms, 1, 120); const float s12 = me->output (3);
        me->setTransport (1.6 * 0.25, true); me->run (*ms, 1, 120); const float s16 = me->output (3);
        me->setTransport (2.2 * 0.25, true); me->run (*ms, 1, 120); const float s22 = me->output (3);
        CHECK (s12 == modStepValue (p, 0) && s16 == modStepValue (p, 1) && s22 == modStepValue (p, 2));
        p.x.swing = 0.0f;
        // ONE-SHOT: through its 32 steps from PLAY, then the last one
        p.x.oneShot = true;
        me->setTransport (0, false); me->run (*ms, 1, 120);
        me->setTransport (0, true);
        for (int i = 0; i < 4500; ++i) me->run (*ms, blk, 120);   // 4.5 s: 32 x 1/16 at 120 is 4 s
        CHECK (me->output (3) == modStepValue (p, 31));
        me->setTransport (0, false); me->run (*ms, 1, 120);
        p = Modulator {};
    }
    // 6. determinism and the audio thread: every modulator an ENV / MSEG / extended LFO; the same run twice gives the same
    //    numbers, nothing allocates (run() keeps pluginSets in its reserve)
    {
        for (int m = 0; m < kMods; ++m)
        {
            auto& md = ms->mod[m];
            initModulator (md, m % 3 == 0 ? ModSource::Env : m % 3 == 1 ? ModSource::Mseg : ModSource::Lfo);
            if (md.source == ModSource::Lfo) { md.x.unipolar = true; md.x.delay = 0.3f; md.x.fade = 0.4f; md.x.offset = 0.1f; modDefaultShape (md.x, ModSource::Lfo); md.x.drawn = (m % 2) == 0; }
            for (int r = 0; r < kModRoutes; ++r) md.route[r] = { (m + r) % 8, r % kFxParams, 0.1f, 0.5f, "X" };
        }
        auto once = [&] {
            auto e = std::make_unique<ModEngine>(); e->prepare (44100);
            std::vector<float> o;
            const auto cap = e->pluginSets.capacity();
            bool kept = true;
            for (int b = 0; b < 3000; ++b)
            {
                if (b % 37 == 0) e->noteOn (b % 5, 40, 1.0f);
                if (b % 37 == 20) e->noteOff (b % 5);
                e->setTransport (b * 0.01, b > 100 && b < 2500);
                e->run (*ms, 128, 140);
                kept &= e->pluginSets.capacity() == cap;
                for (int m = 0; m < kMods; ++m) o.push_back (e->output (m));
            }
            CHECK (kept);
            return o;
        };
        const auto a = once(), b = once();
        bool finite = true; for (float v : a) finite &= std::isfinite (v) && v >= -1.0f && v <= 1.0f;
        CHECK (a == b && finite);
        std::printf ("%d extended modulators x 8 routes, 3000 blocks: deterministic %s, in range %s\n", kMods, a == b ? "yes" : "NO", finite ? "yes" : "NO");
    }
    // 7. through the player: a note on track 1 opens an ENV's gate, the pattern's OFF closes it (125 BPM, speed 6: 120 ms a line)
    {
        auto s = std::make_unique<Song> (makeSong());
        for (int l = 0; l < 64; ++l) s->blocks[0].at (l, 0) = Cell {};
        s->blocks[0].at (0, 0) = Cell { 37, 1, 0, 0 };
        s->blocks[0].at (8, 0) = Cell { kNoteOff, 0, 0, 0 };
        auto& e = s->mixer.mods.mod[0];
        initModulator (e, ModSource::Env);
        e.p[0] = 0.25f; e.p[1] = 0.5f; e.p[2] = 0.6f; e.p[3] = 0.4247f; e.p[4] = 1.0f / (float) kMixTracks;   // (release ~50 ms; NOTES FROM TRACK 1)
        e.route[0] = { kModStripBase, 0, -0.5f, 0.5f, "TRACK 1: VOLUME" };
        CHECK (modNotesFrom (e) == 0 && s->needsV41());
        auto p = std::make_unique<Player>(); p->setSampleRate (48000); p->setSong (s.get());
        p->mixer().syncEffectsNow (s->mixer);
        p->playSong();
        std::vector<float> L (480), R (480);
        auto to = [&] (int ms_) { static int at = 0; (void) at; for (int i = 0; i < ms_ / 10; ++i) p->render (L.data(), R.data(), 480); };
        to (600); const float held = p->mixer().mods.output (0);
        to (420); const float released = p->mixer().mods.output (0);   // (1020 ms: 60 ms after the OFF)
        std::printf ("player: ENV on track 1 - %.3f while the note is held, %.4f 60 ms after its OFF\n", held, released);
        CHECK (held == 0.6f && released < 0.01f);
    }
}

// ---- (Test Build 6, WP7 / D3) the filters as they were: FILTER, AUTO-FILTER and MORPH rendered with their controls moving block by
// block (as modulation and automation move them) and standing still, at several block sizes. Tests/data/fx_legacy_hashes.txt holds
// a 64-bit hash of each render's every output bit, written by the effects before WP7 (PRV_WRITE_FXTRACE=<file>): with enhanced
// smoothing off, the upgraded effects must give exactly these; standing still, exactly these with it on as well
static void setEffectEnhancedForTest (Effect& e, bool on) { e.setEnhanced (on); }   // (WP7 / D3: SMOOTH FX MOVES)
struct FxTraceCase { const char* name; FxType type; bool moving; int block; };
static const FxTraceCase kFxTraceCases[] = {
    { "filter-moving-64", FxType::Filter, true, 64 },     { "filter-moving-512", FxType::Filter, true, 512 },
    { "filter-still-256", FxType::Filter, false, 256 },   { "autofilter-moving-64", FxType::AutoFilter, true, 64 },
    { "autofilter-moving-480", FxType::AutoFilter, true, 480 }, { "autofilter-still-256", FxType::AutoFilter, false, 256 },
    { "morph-moving-64", FxType::Morph, true, 64 },       { "morph-moving-333", FxType::Morph, true, 333 },
    { "morph-still-256", FxType::Morph, false, 256 },
    // (WP7 delays: written by the delays before their D3 change)
    { "delay-moving-64", FxType::Delay, true, 64 },       { "delay-moving-500", FxType::Delay, true, 500 },
    { "delay-still-256", FxType::Delay, false, 256 },     { "dub-moving-64", FxType::DubDelay, true, 64 },
    { "dub-moving-500", FxType::DubDelay, true, 500 },    { "dub-still-256", FxType::DubDelay, false, 256 },
    { "bbd-moving-64", FxType::BbdDelay, true, 64 },      { "bbd-moving-500", FxType::BbdDelay, true, 500 },
    { "bbd-still-256", FxType::BbdDelay, false, 256 },    { "multitap-moving-64", FxType::MultiTap, true, 64 },
    { "multitap-moving-500", FxType::MultiTap, true, 500 }, { "multitap-still-256", FxType::MultiTap, false, 256 },
    { "tape-moving-64", FxType::TapeEcho, true, 64 },     { "tape-moving-500", FxType::TapeEcho, true, 500 },
    { "tape-still-256", FxType::TapeEcho, false, 256 },
    // (WP7 drive / crush: written by DRIVE and PHAT CRUSHER before their D3 change; DRIVE's BITS and RATE move too - they must step
    // exactly as they did)
    { "drive-moving-64", FxType::Drive, true, 64 },       { "drive-moving-500", FxType::Drive, true, 500 },
    { "drive-still-256", FxType::Drive, false, 256 },     { "phat-moving-64", FxType::PhatCrusher, true, 64 },
    { "phat-moving-500", FxType::PhatCrusher, true, 500 }, { "phat-still-256", FxType::PhatCrusher, false, 256 },
    // (WP7 reverbs, modulation effects, FREQ SHIFTER / RING, COMPRESSOR: written before their D3 change; every continuous control moves)
    { "reverb-moving-64", FxType::Reverb, true, 64 }, { "reverb-moving-500", FxType::Reverb, true, 500 }, { "reverb-still-256", FxType::Reverb, false, 256 },
    { "chorus-moving-64", FxType::Chorus, true, 64 }, { "chorus-moving-500", FxType::Chorus, true, 500 }, { "chorus-still-256", FxType::Chorus, false, 256 },
    { "compressor-moving-64", FxType::Compressor, true, 64 }, { "compressor-moving-500", FxType::Compressor, true, 500 }, { "compressor-still-256", FxType::Compressor, false, 256 },
    { "vast-moving-64", FxType::Vast, true, 64 }, { "vast-moving-500", FxType::Vast, true, 500 }, { "vast-still-256", FxType::Vast, false, 256 },
    { "space-moving-64", FxType::Space, true, 64 }, { "space-moving-500", FxType::Space, true, 500 }, { "space-still-256", FxType::Space, false, 256 },
    { "rooms-moving-64", FxType::Rooms, true, 64 }, { "rooms-moving-500", FxType::Rooms, true, 500 }, { "rooms-still-256", FxType::Rooms, false, 256 },
    { "spring-moving-64", FxType::Spring, true, 64 }, { "spring-moving-500", FxType::Spring, true, 500 }, { "spring-still-256", FxType::Spring, false, 256 },
    { "flanger-moving-64", FxType::Flanger, true, 64 }, { "flanger-moving-500", FxType::Flanger, true, 500 }, { "flanger-still-256", FxType::Flanger, false, 256 },
    { "phaser-moving-64", FxType::Phaser, true, 64 }, { "phaser-moving-500", FxType::Phaser, true, 500 }, { "phaser-still-256", FxType::Phaser, false, 256 },
    { "ensemble-moving-64", FxType::Ensemble, true, 64 }, { "ensemble-moving-500", FxType::Ensemble, true, 500 }, { "ensemble-still-256", FxType::Ensemble, false, 256 },
    { "dimension-moving-64", FxType::Dimension, true, 64 }, { "dimension-moving-500", FxType::Dimension, true, 500 }, { "dimension-still-256", FxType::Dimension, false, 256 },
    { "freqshift-moving-64", FxType::FreqShift, true, 64 }, { "freqshift-moving-500", FxType::FreqShift, true, 500 }, { "freqshift-still-256", FxType::FreqShift, false, 256 },
    { "ring-moving-256", FxType::FreqShift, true, 256 },   // (FREQ SHIFTER in its RING mode)
};
// (the generic movers: every control that is a target, isn't a toggle and isn't a model / mode choice)
static bool traceMoves (FxType t, int i)
{
    // (only the controls the effect had when the legacy renders were written: controls added later stay at 0, their neutral value)
    int legacy = 0;
    switch (t)
    {
        case FxType::Reverb: case FxType::Chorus: legacy = 5; break;
        case FxType::Compressor: case FxType::FreqShift: legacy = 6; break;
        case FxType::Flanger: case FxType::Phaser: case FxType::Ensemble: legacy = 7; break;
        case FxType::Spring: legacy = 8; break;
        case FxType::Rooms: legacy = 11; break;
        case FxType::Vast: case FxType::Space: legacy = 12; break;
        case FxType::Dimension: legacy = 3; break;
        default: break;
    }
    const auto& ps = fxParams (t);
    if (i >= legacy || i >= (int) ps.size() || ! ps[(size_t) i].target() || ps[(size_t) i].toggle) return false;
    const auto& nm = ps[(size_t) i].name;
    for (const char* skip : { "MODE", "MODEL", "TYPE", "SPRINGS", "TAPS", "ALGO" }) if (nm.find (skip) != std::string::npos) return false;
    return true;
}
static bool traceGeneric (FxType t)
{
    switch (t)
    {
        case FxType::Reverb: case FxType::Chorus: case FxType::Compressor: case FxType::Vast: case FxType::Space: case FxType::Rooms:
        case FxType::Spring: case FxType::Flanger: case FxType::Phaser: case FxType::Ensemble: case FxType::Dimension: case FxType::FreqShift:
            return true;
        default: return false;
    }
}
// (the delays' FEEDBACK and MIX; TIME is control 0 on all five)
static int traceFbIdx (FxType t) { return t == FxType::MultiTap ? 5 : 2; }
static int traceMixIdx (FxType t) { return t == FxType::Delay ? 5 : t == FxType::DubDelay ? 9 : t == FxType::BbdDelay ? 8 : t == FxType::MultiTap ? 8 : 10; }

// renders a case (enhanced: the effect's D3 smoothing on - ignored by effects before WP7); returns the hash of every output bit and
// fills `out` (left channel) when given
static uint64_t renderFxCase (const FxTraceCase& c, bool enhanced, std::vector<float>* out = nullptr, double sr = 48000.0)
{
    auto fx = makeEffect (c.type);
    fx->prepare (sr);
    setEffectEnhancedForTest (*fx, enhanced);
    FxSlot slot; initFxSlot (slot, c.type);
    float p[kFxParams];
    std::copy (slot.p, slot.p + kFxParams, p);
    const int total = (int) (sr * 0.25);
    const bool isDelay = c.type == FxType::Delay || c.type == FxType::DubDelay || c.type == FxType::BbdDelay || c.type == FxType::MultiTap || c.type == FxType::TapeEcho;
    if (isDelay && ! c.moving) { p[0] = 0.25f; p[traceFbIdx (c.type)] = 0.5f; p[traceMixIdx (c.type)] = 0.6f; }   // (echoes inside the 0.25 s)
    if (c.type == FxType::Drive && ! c.moving) { p[0] = 0.6f; p[1] = 0.6f; p[2] = 0.15f; p[3] = 0.6f; }   // (crushing, held, toned)
    if (c.type == FxType::PhatCrusher && ! c.moving) { p[0] = 0.6f; p[1] = 0.3f; p[2] = 0.6f; p[3] = 0.4f; }
    if (std::string (c.name).rfind ("ring", 0) == 0) p[0] = 1.0f;   // (FREQ SHIFTER's MODE at RING)
    if (! c.moving && traceGeneric (c.type))
        for (int i = 0; i < kFxParams; ++i) if (traceMoves (c.type, i)) p[i] = 0.35f + 0.03f * (float) (i % 5);   // (still, off the defaults)
    std::vector<float> L ((size_t) c.block), R ((size_t) c.block);
    uint64_t h = 1469598103934665603ull;
    uint32_t rng = 12345u;
    int done = 0, blk = 0;
    while (done < total)
    {
        const int n = std::min (c.block, total - done);
        if (c.moving)
        {
            // the moving controls, a new value each block (a 3 Hz sweep and a stepped pattern), as ModEngine / lanes move them
            const double t = (double) done / sr;
            const float sweep = (float) (0.5 + 0.45 * std::sin (2.0 * 3.141592653589793 * 3.0 * t));
            const float step = (blk / 3) % 4 == 0 ? 0.9f : (blk / 3) % 4 == 2 ? 0.2f : 0.55f;
            if (c.type == FxType::Filter) { p[1] = sweep; p[2] = step * 0.9f; p[3] = 0.6f + 0.4f * sweep; }
            if (c.type == FxType::AutoFilter) { p[1] = sweep; p[2] = step; p[8] = 0.3f * step; p[9] = 0.7f + 0.3f * sweep; }
            if (c.type == FxType::Morph) { p[1] = sweep; p[2] = step; p[9] = 0.3f * sweep; }
            if (traceGeneric (c.type))
                for (int i = 0; i < kFxParams; ++i)
                    if (traceMoves (c.type, i)) p[i] = (i % 2 == 0) ? 0.25f + 0.5f * sweep : 0.2f + 0.6f * step;
            if (c.type == FxType::Drive) { p[0] = sweep; p[1] = 0.4f + 0.5f * step; p[2] = 0.2f * step; p[3] = 0.5f + 0.4f * sweep; p[4] = 0.5f + 0.5f * step; }
            if (c.type == FxType::PhatCrusher) { p[0] = sweep; p[1] = 0.3f * step; p[2] = 0.4f + 0.5f * sweep; p[3] = step * 0.6f; p[7] = 0.5f + 0.5f * step; }
            if (isDelay)
            {
                p[0] = 0.2f + 0.1f * sweep;   // (TIME too: its glide - the pitch movement - must stay exactly as it was)
                p[traceFbIdx (c.type)] = 0.8f * step; p[traceMixIdx (c.type)] = 0.4f + 0.4f * sweep;
                if (c.type == FxType::DubDelay) p[3] = sweep;   // (its FILTER)
            }
        }
        for (int i = 0; i < n; ++i)
        {
            rng = rng * 1664525u + 1013904223u;
            const float noise = ((float) (rng >> 8) / 16777216.0f - 0.5f) * 0.3f;
            const float tone = 0.4f * (float) std::sin (2.0 * 3.141592653589793 * 110.0 * (done + i) / sr);
            L[(size_t) i] = tone + noise; R[(size_t) i] = tone - noise;
        }
        fx->process (L.data(), R.data(), n, p, 140.0);
        for (int i = 0; i < n; ++i)
        {
            uint32_t a, b; std::memcpy (&a, &L[(size_t) i], 4); std::memcpy (&b, &R[(size_t) i], 4);
            h = (h ^ a) * 1099511628211ull; h = (h ^ b) * 1099511628211ull;
            if (out) out->push_back (L[(size_t) i]);
        }
        done += n; ++blk;
    }
    return h;
}

// (Test Build 6 native run 49187500847, macOS: 65 of 67 hashes differed - NEW-052) the hashes were written on Linux x86-64 by GCC,
// from the effects before WP7; another compiler or CPU rounds floating point differently, so a bit-exact hash can judge only
// where it was written. Elsewhere that comparison is NOT JUDGED (never a pass), and what every platform can still prove runs:
// standing still, SMOOTH FX MOVES on and off give bit-identical output on this machine
#if defined(__linux__) && defined(__x86_64__) && defined(__GNUC__) && ! defined(__clang__)
static constexpr bool kFxHashesWrittenHere = true;
#else
static constexpr bool kFxHashesWrittenHere = false;
#endif
// (Windows candidate, owner 14 Dec 2026: "cross-platform DSP reference differences, justified numerical tolerances, the Linux
// bit-exact tests not weakened") the same legacy proof on every platform, within a tolerance. Tests/data/fx_legacy_renders.f32 holds
// each case's render (left channel, enhanced off) written on the reference platform (Linux x86-64, GCC) only while all 67 hashes
// matched the effects before WP7 - so those samples ARE the effects before WP7, bit for bit. Elsewhere each render is compared with
// its reference sample by sample. The bit-exact hash check is unchanged and still judges only where it was written.
//
// The tolerance, in three tiers (docs/engineering/WINDOWS_CANDIDATE.md s5: measured here with clang + FMA and GCC + FMA builds,
// which differ from the reference build the way Apple clang (FMA) and MSVC (another maths library) do):
//  (a) |difference| <= 1e-5 (-100 dBFS) on every sample - the heritage baseline's approved bound for compiler and processor
//      rounding (HeritageTest.cpp), about 170 float steps at full scale;
//  (b) rounding noise: the difference's energy at least 90 dB below the reference's and no sample past 1e-4 (-80 dBFS) - a
//      filter whose moving coefficients round differently (MORPH, measured -99.5 dB);
//  (c) only for the effects whose output depends chaotically on rounding while their controls move - modulated delay lines
//      in feedback (REVERB, ROOMS, FLANGER, ENSEMBLE) and free-running oscillators (FREQ SHIFTER / RING): there the samples
//      drift apart (measured: up to 0.005, -44 dB), so what is heard is compared - every 10 ms window's RMS within 0.5 dB
//      wherever the reference is above -60 dBFS, four bands' energies (below 200 Hz, to 1 kHz, to 5 kHz, above) within
//      0.5 dB, the best alignment at 0 samples, and the difference at least 30 dB down (measured worst 0.065 dB, 0.011 dB,
//      0, -43.7 dB). A gain change, a moved echo, a different filter or a delay fails it.
// A case outside its tiers is reported with its numbers: a finding to classify, never re-recorded to pass.
struct FxRenderDiff { double maxAbs = 0, energyDb = -400, envDb = 0, bandDb = 0; int over = 0, n = 0, lag = 0; bool sameLength = false; };
static bool fxChaoticWhenMoving (const FxTraceCase& c)
{
    return c.moving && (c.type == FxType::Reverb || c.type == FxType::Rooms || c.type == FxType::Flanger || c.type == FxType::Ensemble
                        || c.type == FxType::FreqShift);
}
static FxRenderDiff compareFxRender (const std::vector<float>& now, const std::vector<float>& ref)
{
    FxRenderDiff d;
    d.n = (int) ref.size();
    d.sameLength = now.size() == ref.size() && ref.size() >= 4800;
    if (! d.sameLength) return d;
    double e = 0, er = 0;
    for (size_t i = 0; i < ref.size(); ++i)
    {
        const double x = (double) now[i] - (double) ref[i];
        if (! std::isfinite (x)) { d.maxAbs = 1e9; d.over = d.n; d.envDb = d.bandDb = 1e9; return d; }
        d.maxAbs = std::max (d.maxAbs, std::abs (x));
        d.over += std::abs (x) > 1e-5;
        e += x * x; er += (double) ref[i] * ref[i];
    }
    d.energyDb = e > 0 ? 10.0 * std::log10 (e / std::max (er, 1e-30)) : -400.0;
    // what is heard: 10 ms RMS windows (where the reference is above -60 dBFS)
    const size_t W = 480;
    for (size_t w = 0; w + W <= ref.size(); w += W)
    {
        double a = 0, b = 0;
        for (size_t i = w; i < w + W; ++i) { a += (double) now[i] * now[i]; b += (double) ref[i] * ref[i]; }
        a = std::sqrt (a / (double) W); b = std::sqrt (b / (double) W);
        if (b > 0.001) d.envDb = std::max (d.envDb, std::abs (20.0 * std::log10 (std::max (a, 1e-30) / b)));
    }
    // four bands (one-pole splits at 200 Hz, 1 kHz and 5 kHz): each band's energy
    auto bandsOf = [] (const std::vector<float>& x)
    {
        std::array<double, 4> en {};
        std::array<double, 3> lp {}, k {};
        const double cuts[3] = { 200.0, 1000.0, 5000.0 };
        for (size_t j = 0; j < 3; ++j) k[j] = 1.0 - std::exp (-2.0 * 3.141592653589793 * cuts[j] / 48000.0);
        for (float v : x)
        {
            double prev = 0;
            for (size_t j = 0; j < 3; ++j) { lp[j] += k[j] * ((double) v - lp[j]); const double band = lp[j] - prev; en[j] += band * band; prev = lp[j]; }
            const double top = (double) v - prev; en[3] += top * top;
        }
        return en;
    };
    const auto bn = bandsOf (now), br = bandsOf (ref);
    double most = 0;
    for (double v : br) most = std::max (most, v);
    for (size_t j = 0; j < 4; ++j)
        if (br[j] > most * 1e-6) d.bandDb = std::max (d.bandDb, std::abs (10.0 * std::log10 (std::max (bn[j], 1e-30) / br[j])));
    // the best alignment over the first 0.1 s (lags -8..8)
    double best = -1e300;
    for (int lag = -8; lag <= 8; ++lag)
    {
        double c = 0;
        for (int i = 8; i < 4800 - 8; ++i) c += (double) now[(size_t) (i + lag)] * ref[(size_t) i];
        if (c > best) { best = c; d.lag = lag; }
    }
    return d;
}
static char fxRenderTier (const FxRenderDiff& d, bool chaotic)
{
    if (! d.sameLength) return 0;
    if (d.maxAbs <= 1e-5) return 'a';
    if (d.energyDb <= -90.0 && d.maxAbs <= 1e-4) return 'b';
    if (chaotic && d.envDb <= 0.5 && d.bandDb <= 0.5 && d.lag == 0 && d.energyDb <= -30.0) return 'c';
    return 0;
}
static std::map<std::string, std::vector<float>> readFxRenders (const std::string& path)
{
    std::map<std::string, std::vector<float>> m;
    std::ifstream f (path, std::ios::binary);
    char magic[8] = {};
    if (! f.read (magic, 8) || std::string (magic, 8) != "PRVFXR1\n") return m;
    auto u32 = [&f] { uint8_t b[4] = {}; f.read ((char*) b, 4); return (uint32_t) b[0] | ((uint32_t) b[1] << 8) | ((uint32_t) b[2] << 16) | ((uint32_t) b[3] << 24); };
    while (f.peek() != EOF)
    {
        const uint32_t nl = u32();
        if (! f || nl == 0 || nl > 200) break;
        std::string name (nl, ' ');
        f.read (name.data(), nl);
        const uint32_t n = u32();
        if (! f || n > 10000000) break;
        std::vector<float> v (n);
        for (auto& x : v) { const uint32_t u = u32(); std::memcpy (&x, &u, 4); }
        if (! f) break;
        m[name] = std::move (v);
    }
    return m;
}
static void writeFxRenders (const std::string& path)
{
    std::ofstream f (path, std::ios::binary);
    f.write ("PRVFXR1\n", 8);
    auto u32 = [&f] (uint32_t u) { const uint8_t b[4] = { (uint8_t) u, (uint8_t) (u >> 8), (uint8_t) (u >> 16), (uint8_t) (u >> 24) }; f.write ((const char*) b, 4); };
    for (const auto& c : kFxTraceCases)
    {
        std::vector<float> v;
        renderFxCase (c, false, &v);
        u32 ((uint32_t) std::strlen (c.name)); f.write (c.name, (std::streamsize) std::strlen (c.name));
        u32 ((uint32_t) v.size());
        for (float x : v) { uint32_t u; std::memcpy (&u, &x, 4); u32 (u); }
    }
}
static void testFxLegacyCrossPlatform()
{
    std::printf ("\n== WP7 / D3 across platforms: the renders within tolerance of the effects before WP7 (reference: Linux x86-64, GCC)\n");
    auto ref = readFxRenders (engineTestData ("fx_legacy_renders.f32"));
    if (const char* plantEnv = std::getenv ("PRV_PLANT_FXTOL"))   // (planted controls, "kind" or "kind:case": the check must be able to fail)
    {
        const std::string spec (plantEnv);
        const auto colon = spec.find (':');
        const std::string kind = spec.substr (0, colon), where = colon == std::string::npos ? std::string() : spec.substr (colon + 1);
        auto it = where.empty() ? ref.begin() : ref.find (where);
        if (it != ref.end())
        {
            auto& v = it->second;
            if (kind == "step")   v[v.size() / 2] += 2e-5f;                                                    // one sample past 1e-5: (b) passes it
            if (kind == "drift")  for (auto& x : v) x *= 1.0001f;                                               // -80 dB everywhere: fails
            if (kind == "shift")  std::rotate (v.begin(), v.begin() + 1, v.end());                              // one sample late: fails
            if (kind == "gain")   for (auto& x : v) x *= 1.122f;                                                // +1 dB: fails (c) too
            if (kind == "gap")    std::fill (v.begin() + 6000, v.begin() + 6480, 0.0f);                         // 10 ms missing: fails (c) too
            std::printf ("planted %s in %s\n", kind.c_str(), it->first.c_str());
        }
    }
    CHECK (ref.size() == std::size (kFxTraceCases));
    int within = 0, exact = 0, tier[3] = {};
    double worstMax = 0, worstDb = -400, worstEnv = 0, worstBand = 0;
    for (const auto& c : kFxTraceCases)
    {
        std::vector<float> now;
        renderFxCase (c, false, &now);
        const auto it = ref.find (c.name);
        const auto d = it != ref.end() ? compareFxRender (now, it->second) : FxRenderDiff {};
        const char t = fxRenderTier (d, fxChaoticWhenMoving (c));
        within += t != 0; exact += t != 0 && d.maxAbs == 0;
        if (t != 0 && d.maxAbs > 0) ++tier[t - 'a'];
        worstMax = std::max (worstMax, d.maxAbs); worstDb = std::max (worstDb, d.energyDb);
        worstEnv = std::max (worstEnv, d.envDb); worstBand = std::max (worstBand, d.bandDb);
        if (t == 0 || d.maxAbs > 0)
            std::printf ("  %s %-24s largest %.3g, %d / %d samples past 1e-5, difference %.1f dB; heard: windows %.3f dB, bands %.3f dB, lag %d%s%s\n",
                         t == 0 ? "FAIL     " : t == 'a' ? "within(a)" : t == 'b' ? "within(b)" : "within(c)", c.name, d.maxAbs, d.over, d.n, d.energyDb,
                         d.envDb, d.bandDb, d.lag, fxChaoticWhenMoving (c) ? " [tier c allowed]" : "", d.sameLength ? "" : " (no reference of this length)");
    }
    std::printf ("%d / %d renders within tolerance (%d bit-identical; past that, %d by (a) |d| <= 1e-5, %d by (b) rounding noise, %d by (c) heard the same); "
                 "largest %.3g, difference %.1f dB, windows %.3f dB, bands %.3f dB\n",
                 within, (int) std::size (kFxTraceCases), exact, tier[0], tier[1], tier[2], worstMax, worstDb, worstEnv, worstBand);
    CHECK (within == (int) std::size (kFxTraceCases));
}
static void testFxLegacyTrace()
{
    std::printf ("\n== WP7 / D3: the filters bit-identical to before (enhanced smoothing off; standing still: on too)\n");
    if (const char* w = std::getenv ("PRV_WRITE_FXTRACE"))
    {
        std::ofstream f (w);
        for (const auto& c : kFxTraceCases) f << c.name << " " << renderFxCase (c, false) << "\n";
        std::printf ("wrote %s\n", w);
        return;
    }
    if (const char* w = std::getenv ("PRV_WRITE_FXRENDERS"))
    {
        // (the cross-platform references: only on the reference platform, and only while every hash still matches - they then are
        // the effects before WP7 bit for bit; anywhere else the renders are written for measurement only, marked so)
        std::ifstream f (engineTestData ("fx_legacy_hashes.txt"));
        std::map<std::string, uint64_t> want; std::string name; uint64_t hv;
        while (f >> name >> hv) want[name] = hv;
        int same = 0;
        for (const auto& c : kFxTraceCases) same += want.count (c.name) && want[c.name] == renderFxCase (c, false);
        const bool reference = kFxHashesWrittenHere && same == (int) std::size (kFxTraceCases);
        writeFxRenders (w);
        std::printf ("wrote %s (%s: %d / %d hashes as before WP7)\n", w, reference ? "REFERENCE" : "measurement only, not a reference", same, (int) std::size (kFxTraceCases));
        return;
    }
    {
        int stills = 0, stillSame = 0;
        for (const auto& c : kFxTraceCases)
            if (! c.moving) { ++stills; stillSame += renderFxCase (c, false) == renderFxCase (c, true); }   // (every output bit, both sides)
        std::printf ("standing still, SMOOTH FX MOVES on and off bit-identical on this machine: %d / %d\n", stillSame, stills);
        CHECK (stillSame == stills);
    }
    if (! kFxHashesWrittenHere)
    {
        std::printf ("  NOT JUDGED  the renders against the effects before WP7: their hashes were written on Linux x86-64 (GCC) and this\n"
                     "              platform rounds floating point differently - the proof is the Linux run's (NEW-052); not a pass\n");
        return;
    }
    std::ifstream f (engineTestData ("fx_legacy_hashes.txt"));
    CHECK (f.good());
    std::map<std::string, uint64_t> want;
    std::string name; uint64_t hv;
    while (f >> name >> hv) want[name] = hv;
    int same = 0, stillOn = 0, stills = 0;
    for (const auto& c : kFxTraceCases)
    {
        const bool ok = want.count (c.name) && want[c.name] == renderFxCase (c, false);
        same += ok;
        if (! ok) std::printf ("FAIL %s: not as before\n", c.name);
        if (! c.moving) { ++stills; stillOn += want[c.name] == renderFxCase (c, true); }
    }
    CHECK (same == (int) std::size (kFxTraceCases) && stillOn == stills);
    std::printf ("%d / %d renders identical to the effects before WP7 (enhanced off); standing still with enhanced on: %d / %d\n",
                 same, (int) std::size (kFxTraceCases), stillOn, stills);
}

// ---- (Test Build 6, WP7 / D3) SMOOTH FX MOVES: what it does to moving filter controls - the block-rate steps (zipper) gone,
// stable under the hardest modulation - and that the song's switch reaches the effects through the player
static double hfEnergy (const std::vector<float>& x, double sr)
{
    // the energy above ~6 kHz (a one-pole high-pass, twice): where a block-rate step's click lands for a 110 Hz tone through a filter
    const double a = std::exp (-2.0 * 3.141592653589793 * 6000.0 / sr);
    double h1 = 0, h2 = 0, p1 = 0, p2 = 0, e = 0;
    for (float v : x)
    {
        h1 = a * (h1 + v - p1); p1 = v;
        h2 = a * (h2 + h1 - p2); p2 = h1;
        e += h2 * h2;
    }
    return e;
}

static void testFxSmoothing()
{
    std::printf ("\n== WP7 / D3: SMOOTH FX MOVES on the filters and the delays\n");
    // a pure tone (no noise) through each filter, off against on: (a) the cutoff stepping to a new value each 256-sample block -
    // FILTER had no smoothing at all, so this is its zipper; (b) a smooth 3 Hz sweep given once a block (as an LFO through
    // ModEngine): no more high-frequency energy than before on any of them; (c) rhythmic modulation - the cutoff switching
    // between low and high every 62.5 ms (1/16 at 120 BPM): how far the sound follows (loud in the high half, quiet in the low)
    auto run = [] (FxType type, bool on, int pattern, std::vector<float>& out, int blk = 256)
    {
        auto fx = makeEffect (type); fx->prepare (48000); fx->setEnhanced (on);
        FxSlot sl; initFxSlot (sl, type);
        float p[kFxParams]; std::copy (sl.p, sl.p + kFxParams, p);
        if (type == FxType::AutoFilter) { p[5] = 0.0f; p[6] = 0.5f; }   // (its own LFO and follower still)
        if (type == FxType::Morph) { p[6] = 0.0f; p[7] = 0.5f; }
        const int cutIdx = type == FxType::Morph ? 2 : 1;
        std::vector<float> L ((size_t) blk), R ((size_t) blk);
        bool finite = true;
        for (int d = 0; d < 400 * 256; d += blk)
        {
            const int b = d / 256;
            float c;
            if (pattern == 0) c = 0.35f + 0.3f * (float) ((b * 7) % 11) / 10.0f;
            else if (pattern == 1) c = 0.5f + 0.25f * (float) std::sin (2.0 * 3.141592653589793 * 3.0 * d / 48000.0);
            else c = (d / 3000) % 2 == 0 ? 0.85f : 0.25f;
            p[cutIdx] = c;
            if (type != FxType::Morph) p[2] = pattern == 2 ? 0.2f : 0.6f;
            const double hz = pattern == 2 ? 1000.0 : 110.0;
            for (int i = 0; i < blk; ++i) L[(size_t) i] = R[(size_t) i] = 0.5f * (float) std::sin (2.0 * 3.141592653589793 * hz * (d + i) / 48000.0);
            fx->process (L.data(), R.data(), blk, p, 140.0);
            for (float v : L) { out.push_back (v); finite &= std::isfinite (v); }
        }
        return finite;
    };
    for (auto type : { FxType::Filter, FxType::AutoFilter, FxType::Morph })
    {
        std::vector<float> o[3][2], ideal;
        bool finite = true;
        for (int pat = 0; pat < 3; ++pat) for (int on = 0; on < 2; ++on) finite &= run (type, on == 1, pat, o[pat][on]);
        finite &= run (type, true, 1, ideal, 1);   // (the sweep given every sample: no block steps at all)
        const double stepRatio = hfEnergy (o[0][1], 48000.0) / std::max (1e-30, hfEnergy (o[0][0], 48000.0));
        // the block rate's own zipper on the smooth sweep: blocks of 256 against the same sweep given every sample (with it on);
        // and off against on at 256 (what the old block steps or the old 30 ms lag add)
        const double ideal1 = hfEnergy (ideal, 48000.0);
        const double sweepZip = hfEnergy (o[1][1], 48000.0) / std::max (1e-30, ideal1);
        const double sweepRatio = hfEnergy (o[1][0], 48000.0) / std::max (1e-30, ideal1);
        auto contrast = [] (const std::vector<float>& x)
        {
            // the last 1000 samples of each 3000-sample half: RMS high over RMS low, averaged over the run
            double hi = 0, lo = 0; int nh = 0, nl = 0;
            for (size_t i = 0; i < x.size(); ++i)
            {
                const int seg = (int) (i / 3000), pos = (int) (i % 3000);
                if (pos < 2000 || seg < 2) continue;
                (seg % 2 == 0 ? hi : lo) += (double) x[i] * x[i]; (seg % 2 == 0 ? nh : nl)++;
            }
            return std::sqrt ((hi / std::max (1, nh)) / std::max (1e-30, lo / std::max (1, nl)));
        };
        const double cOff = contrast (o[2][0]), cOn = contrast (o[2][1]);
        CHECK (finite && sweepZip < 1.02);
        if (type == FxType::Filter) CHECK (stepRatio < 0.5 && sweepRatio > 1.02);   // (FILTER: the old block steps were zipper)
        if (type == FxType::AutoFilter) CHECK (cOn > cOff);                          // (follows rhythmic moves further)
        std::printf ("%s: steps each block - high-frequency energy on %.3f x off; smooth sweep in blocks of 256 against every sample - on %.3f, off %.3f;"
                     " rhythmic 1/16, high / low - on %.2f, off %.2f\n", fxName (type).c_str(), stepRatio, sweepZip, sweepRatio, cOn, cOff);
    }
    // the delays (FEEDBACK / MIX ramp; TIME keeps its own glide - TAPE's and DUB's pitch movement - and DUB's HOLD throw is untouched):
    // (a) MIX stepping each 256-sample block: block steps' high-frequency energy, on against off, and the smooth MIX sweep in blocks
    // of 256 against the same sweep given every sample (on); (b) only TIME (or HOLD) moving: on and off bit-identical
    const FxType delays[] = { FxType::Delay, FxType::DubDelay, FxType::BbdDelay, FxType::MultiTap, FxType::TapeEcho };
    auto runDelay = [] (FxType type, bool on, int pattern, int blk, std::vector<float>& out)
    {
        auto fx = makeEffect (type); fx->prepare (48000); fx->setEnhanced (on);
        FxSlot sl; initFxSlot (sl, type);
        float p[kFxParams]; std::copy (sl.p, sl.p + kFxParams, p);
        p[0] = 0.25f; p[traceFbIdx (type)] = 0.5f;
        std::vector<float> L ((size_t) blk), R ((size_t) blk);
        bool finite = true;
        for (int d = 0; d < 400 * 256; d += blk)
        {
            const int b = d / 256;
            if (pattern == 0) p[traceMixIdx (type)] = (b % 2) ? 0.8f : 0.2f;
            if (pattern == 1) p[traceMixIdx (type)] = 0.5f + 0.3f * (float) std::sin (2.0 * 3.141592653589793 * 3.0 * d / 48000.0);
            if (pattern == 2) p[0] = 0.2f + 0.1f * (float) std::sin (2.0 * 3.141592653589793 * 0.7 * d / 48000.0);   // (TIME only)
            if (pattern == 3) p[6] = (b / 40) % 2 ? 1.0f : 0.0f;                                                       // (DUB: HOLD only)
            for (int i = 0; i < blk; ++i) L[(size_t) i] = R[(size_t) i] = 0.5f * (float) std::sin (2.0 * 3.141592653589793 * 110.0 * (d + i) / 48000.0);
            fx->process (L.data(), R.data(), blk, p, 140.0);
            for (float v : L) { out.push_back (v); finite &= std::isfinite (v); }
        }
        return finite;
    };
    for (auto type : delays)
    {
        std::vector<float> stepOff, stepOn, sweepOn, sweepIdeal, timeOff, timeOn;
        bool finite = runDelay (type, false, 0, 256, stepOff) && runDelay (type, true, 0, 256, stepOn)
                   && runDelay (type, true, 1, 256, sweepOn) && runDelay (type, true, 1, 1, sweepIdeal)
                   && runDelay (type, false, 2, 256, timeOff) && runDelay (type, true, 2, 256, timeOn);
        const double stepRatio = hfEnergy (stepOn, 48000.0) / std::max (1e-30, hfEnergy (stepOff, 48000.0));
        const double zip = hfEnergy (sweepOn, 48000.0) / std::max (1e-30, hfEnergy (sweepIdeal, 48000.0));
        bool hold = true;
        if (type == FxType::DubDelay)
        {
            std::vector<float> hOff, hOn;
            finite &= runDelay (type, false, 3, 256, hOff) && runDelay (type, true, 3, 256, hOn);
            hold = hOff == hOn;
        }
        CHECK (finite && zip < 1.02 && timeOff == timeOn && hold);
        if (type == FxType::Delay) CHECK (stepRatio < 0.5);   // (DELAY's MIX stepped each block before)
        std::printf ("%s: MIX stepping each block - high-frequency energy on %.3f x off; smooth MIX sweep in blocks of 256 against every sample %.3f;"
                     " TIME moving only - on and off identical %s%s\n", fxName (type).c_str(), stepRatio, zip, timeOff == timeOn ? "yes" : "NO",
                     type == FxType::DubDelay ? (hold ? "; HOLD throws identical yes" : "; HOLD throws identical NO") : "");
    }
    // DRIVE and PHAT CRUSHER: DRIVE stepping each block (its gain), a smooth DRIVE sweep in blocks against every sample, and DRIVE's
    // BITS / RATE moving alone - on and off bit-identical (the crush keeps stepping: character)
    for (auto type : { FxType::Drive, FxType::PhatCrusher })
    {
        auto runD = [type] (bool on, int pattern, int blk, std::vector<float>& out)
        {
            auto fx = makeEffect (type); fx->prepare (48000); fx->setEnhanced (on);
            FxSlot sl; initFxSlot (sl, type);
            float p[kFxParams]; std::copy (sl.p, sl.p + kFxParams, p);
            std::vector<float> L ((size_t) blk), R ((size_t) blk);
            bool finite = true;
            for (int d = 0; d < 400 * 256; d += blk)
            {
                const int b = d / 256;
                if (pattern == 0) p[0] = (b % 2) ? 0.7f : 0.2f;
                if (pattern == 1) p[0] = 0.45f + 0.3f * (float) std::sin (2.0 * 3.141592653589793 * 3.0 * d / 48000.0);
                if (pattern == 2) { p[1] = (b % 5) / 4.0f; p[2] = (b % 3) / 6.0f; }   // (DRIVE: BITS and RATE only)
                for (int i = 0; i < blk; ++i) L[(size_t) i] = R[(size_t) i] = 0.5f * (float) std::sin (2.0 * 3.141592653589793 * 110.0 * (d + i) / 48000.0);
                fx->process (L.data(), R.data(), blk, p, 140.0);
                for (float v : L) { out.push_back (v); finite &= std::isfinite (v); }
            }
            return finite;
        };
        std::vector<float> stepOff, stepOn, sweepOn, ideal, crushOff, crushOn;
        bool finite = runD (false, 0, 256, stepOff) && runD (true, 0, 256, stepOn) && runD (true, 1, 256, sweepOn) && runD (true, 1, 1, ideal);
        bool crushSame = true;
        if (type == FxType::Drive) { finite &= runD (false, 2, 256, crushOff) && runD (true, 2, 256, crushOn); crushSame = crushOff == crushOn; }
        const double stepRatio = hfEnergy (stepOn, 48000.0) / std::max (1e-30, hfEnergy (stepOff, 48000.0));
        const double zip = hfEnergy (sweepOn, 48000.0) / std::max (1e-30, hfEnergy (ideal, 48000.0));
        CHECK (finite && zip < 1.02 && crushSame);
        if (type == FxType::Drive) CHECK (stepRatio < 0.9);   // (DRIVE's gain stepped each block before)
        std::printf ("%s: DRIVE stepping each block - high-frequency energy on %.3f x off; smooth DRIVE sweep in blocks of 256 against every sample %.3f%s\n",
                     fxName (type).c_str(), stepRatio, zip, type == FxType::Drive ? (crushSame ? "; BITS / RATE moving only - on and off identical yes" : "; BITS / RATE moving only - on and off identical NO") : "");
    }
    // NEW-046 (measured, not corrected): DRIVE's RATE holds every Nth sample (N = 1 + 31 x RATE), so the rate it holds at is the
    // host's rate / N - the same knob crushes less at 96 / 192 kHz. Counted from the output: how often the held value changes in 1 s
    {
        std::printf ("NEW-046: DRIVE RATE - the rate it holds at (Hz), counted from its output: RATE / 44.1 kHz / 48 kHz / 96 kHz / 192 kHz\n");
        bool asFormula = true;
        for (float rate : { 0.0f, 0.1f, 0.25f, 0.5f, 1.0f })
        {
            std::printf ("     %.2f", (double) rate);
            for (double sr : { 44100.0, 48000.0, 96000.0, 192000.0 })
            {
                auto fx = makeEffect (FxType::Drive); fx->prepare (sr);
                float p[kFxParams] {}; p[0] = 0.0f; p[1] = 1.0f; p[2] = rate; p[3] = 1.0f; p[4] = 1.0f;   // (no gain, 16 bits, TONE off, all wet)
                const int total = (int) sr;
                std::vector<float> L ((size_t) total), R ((size_t) total);
                for (int i = 0; i < total; ++i) L[(size_t) i] = R[(size_t) i] = 0.3f * (float) std::sin (2.0 * 3.141592653589793 * 37.0 * i / sr) + 0.01f * (float) (i % 7);
                fx->process (L.data(), R.data(), total, p, 120.0);
                int changes = 0;
                for (int i = 1; i < total; ++i) changes += std::abs (L[(size_t) i] - L[(size_t) i - 1]) > 1e-5f;   // (MIX's dry share at 100 % is ~1e-8, not 0)
                const int every = 1 + (int) std::lround (31.0 * rate);
                asFormula &= std::abs (changes + 1 - (int) std::ceil (sr / every)) <= 1;
                std::printf (" / %d", changes + 1);
            }
            std::printf ("\n");
        }
        CHECK (asFormula);
    }
    // the delays' hardest moves: FEEDBACK 0 <-> full and MIX 0 <-> 1 every 32 samples, loud noise, 44.1 / 192 kHz
    {
        bool ok = true; float peak = 0;
        for (double sr : { 44100.0, 192000.0 })
            for (auto type : delays)
            {
                auto fx = makeEffect (type); fx->prepare (sr); fx->setEnhanced (true);
                FxSlot sl; initFxSlot (sl, type);
                float p[kFxParams]; std::copy (sl.p, sl.p + kFxParams, p);
                p[0] = 0.15f;
                std::vector<float> L (32), R (32);
                uint32_t rng = 11u;
                for (int b = 0; b < 6000; ++b)
                {
                    p[traceFbIdx (type)] = (b & 1) ? 1.0f : 0.0f; p[traceMixIdx (type)] = (b & 2) ? 1.0f : 0.0f;
                    for (int i = 0; i < 32; ++i) { rng = rng * 1664525u + 1013904223u; L[(size_t) i] = R[(size_t) i] = ((float) (rng >> 8) / 16777216.0f - 0.5f) * 2.0f; }
                    fx->process (L.data(), R.data(), 32, p, 140.0);
                    for (float x : L) { ok &= std::isfinite (x); peak = std::max (peak, std::abs (x)); }
                }
            }
        CHECK (ok && peak < 50.0f);
        std::printf ("the delays' hardest moves (FEEDBACK and MIX end to end every 32 samples, 44.1 / 192 kHz): finite %s, peak %.2f\n", ok ? "yes" : "NO", (double) peak);
    }
    // stability: the hardest moves (cutoff 0 <-> 1 and RESO 0 <-> 1 every block, 32 samples, 44.1 and 192 kHz), loud input
    {
        bool ok = true; float peak = 0;
        for (double sr : { 44100.0, 192000.0 })
            for (auto type : { FxType::Filter, FxType::AutoFilter, FxType::Morph })
            {
                auto fx = makeEffect (type); fx->prepare (sr); fx->setEnhanced (true);
                FxSlot sl; initFxSlot (sl, type);
                float p[kFxParams]; std::copy (sl.p, sl.p + kFxParams, p);
                std::vector<float> L (32), R (32);
                uint32_t rng = 7u;
                for (int b = 0; b < 6000; ++b)
                {
                    const float v = (b & 1) ? 1.0f : 0.0f;
                    p[1] = v; p[2] = 1.0f - v;
                    for (int i = 0; i < 32; ++i) { rng = rng * 1664525u + 1013904223u; L[(size_t) i] = R[(size_t) i] = ((float) (rng >> 8) / 16777216.0f - 0.5f) * 2.0f; }
                    fx->process (L.data(), R.data(), 32, p, 140.0);
                    for (float x : L) { ok &= std::isfinite (x); peak = std::max (peak, std::abs (x)); }
                }
            }
        CHECK (ok && peak < 50.0f);
        std::printf ("hardest moves (cutoff and RESO end to end every 32 samples, 44.1 / 192 kHz): finite %s, peak %.2f\n", ok ? "yes" : "NO", (double) peak);
    }
    // through the player: an LFO on track 1's FILTER CUTOFF - the song's switch changes the sound; with nothing moving, it doesn't
    {
        auto render = [] (bool smooth, bool modulated)
        {
            auto s = std::make_unique<Song> (makeSong());
            initFxSlot (s->mixer.ch[0].inserts[0], FxType::Filter);
            if (modulated)
            {
                auto& l = s->mixer.mods.mod[0];
                initModulator (l, ModSource::Lfo); l.p[2] = 0.0f; l.p[1] = 0.9f;   // (free, fast)
                l.route[0] = { trackSlot (0, 0), 1, 0.4f, 0.5f, "TRACK 1 FILTER: CUTOFF" };
            }
            s->mixer.fxSmooth = smooth;
            auto p = std::make_unique<Player>(); p->setSampleRate (48000); p->setSong (s.get());
            p->mixer().syncEffectsNow (s->mixer);
            p->playSong();
            std::vector<float> L (480), R (480), all;
            for (int i = 0; i < 100; ++i) { p->render (L.data(), R.data(), 480); all.insert (all.end(), L.begin(), L.end()); }
            return all;
        };
        const auto a = render (false, true), b = render (true, true), c = render (false, false), d = render (true, false);
        CHECK (a != b && c == d);
        std::printf ("through the player: an LFO on FILTER CUTOFF sounds different with SMOOTH FX MOVES %s; nothing moving, identical %s\n", a != b ? "yes" : "NO", c == d ? "yes" : "NO");
    }
}

// ---- (Test Build 6, WP9) the factory TABLE library: 512 tables, every row checked against the command registry, the metadata,
// no duplicates or all-but-duplicates, Test Build 4's 14 kept exactly, and every table played through the engine
static void testTableFactoryLibrary()
{
    std::printf ("\n-- WP9: the factory TABLE library --\n");
    const auto& lib = tableFactoryPresets();
    const auto& cats = tableFactoryCategories();
    CHECK (lib.size() == 512);
    std::map<std::string, int> perCat;
    std::set<std::string> names;
    bool meta = true, rowsOk = true, hopsOk = true, catsOk = true, lanesOk = true;
    std::string laneBad;
    int newCmds = 0;
    std::string firstBad;
    for (const auto& p : lib)
    {
        const bool tb4 = p.name == "OCTAVE BOUNCE (A LINE A ROW)";   // (Test Build 4's name, kept: a bank copy cuts it to 24, as before)
        const bool m = ! p.name.empty() && ((int) p.name.size() <= kBankNameMax || tb4) && ! p.description.empty() && ! p.suits.empty()
                       && (int) p.category.size() <= kBankCategoryMax && names.insert (p.name).second && p.table.on && p.table.used()
                       && p.table.speed >= 0 && p.table.speed <= 15;
        if (! m && firstBad.empty()) firstBad = "metadata: " + p.name;
        meta &= m;
        catsOk &= std::find (cats.begin(), cats.end(), p.category) != cats.end();
        perCat[p.category]++;
        int last = -1;
        for (int i = 0; i < kTableRows; ++i) if (! p.table.rows[i].isEmpty()) last = i;
        for (int i = 0; i < kTableRows; ++i)
        {
            const auto& r = p.table.rows[i];
            bool ok = (r.note == kTableNoNote || (r.note >= -48 && r.note <= 48)) && (r.vol == kTableNoVol || (r.vol >= 0 && r.vol <= 0x40));
            ok &= r.fx1Empty() || tableSupports (r.cmd, r.param, true);
            ok &= r.fx2Empty() || tableSupports (r.cmd2, r.param2, true);
            if (! ok && firstBad.empty()) firstBad = "row " + std::to_string (i) + ": " + p.name;
            rowsOk &= ok;
            for (auto [c, q] : { std::pair<int, int> { r.cmd, r.param }, { r.cmd2, r.param2 } })
                if (c == kCmdHop)
                {
                    const bool h = (q & 15) <= last && (q & 15) <= i && i == last;   // (a HOP is the table's last row and goes back)
                    if (! h && firstBad.empty()) firstBad = "hop: " + p.name;
                    hopsOk &= h;
                }
        }
        newCmds += p.usesNewCommands();
        // lanes keep running: the 0 / 3 / 4 / 5 / 6 / 7 / A / G commands run only while their row lasts, so (beside Test Build
        // 4's own tables) no HOP-only row in a table that uses one, and every glide either lasts its ticks in its row or is
        // carried on by the next row (aiming at the same note)
        const bool tb4Kept = p.name == "MINOR ARP" || p.name == "MAJOR ARP" || p.name == "OCTAVE TRILL" || p.name == "POWER CHORD ARP" || p.name == "BUZZ ROLL"
                             || p.name == "STUTTER x3, THEN ON" || p.name == "PAN SWEEP" || p.name == "GATE (ON, OFF)" || p.name == "OCTAVE BOUNCE (A LINE A ROW)";
        auto isLane = [] (int c, int q) { return (c == 0x0 && q != 0) || c == 0x3 || c == 0x4 || c == 0x5 || c == 0x6 || c == 0x7 || c == 0xA || c == cmdLetter ('G'); };
        bool usesLane = false;
        for (const auto& r : p.table.rows) usesLane |= isLane (r.cmd, r.param) || isLane (r.cmd2, r.param2);
        const int rowTicks = p.table.speed > 0 ? p.table.speed : 6;
        int prevNote = 0;
        for (int i = 0; i < kTableRows; ++i)
        {
            const auto& r = p.table.rows[i];
            const bool hopOnly = r.cmd == kCmdHop && r.fx2Empty() && r.note == kTableNoNote && r.vol == kTableNoVol;
            if (usesLane && hopOnly && ! tb4Kept) { lanesOk = false; if (laneBad.empty()) laneBad = "HOP-only row: " + p.name; }
            for (auto [c, q] : { std::pair<int, int> { r.cmd, r.param }, { r.cmd2, r.param2 } })
            {
                const bool g = c == cmdLetter ('G'), three = c == 0x3;
                if ((! g && ! three) || r.note == kTableNoNote) continue;
                const auto& nx = p.table.rows[std::min (i + 1, kTableRows - 1)];
                const bool carried = i + 1 < kTableRows && nx.note == r.note && (nx.cmd == c || nx.cmd2 == c);
                const int need = g ? q : (int) std::ceil (std::abs (r.note - prevNote) * 16.0 / std::max (1, q));
                if (! carried && need > rowTicks) { lanesOk = false; if (laneBad.empty()) laneBad = "glide cut short: " + p.name; }
            }
            if (r.note != kTableNoNote) prevNote = r.note;
        }
    }
    // no two the same; none all but the same (every row equal but one value one step apart, at the same SPEED); none the same rows
    // at another tick SPEED (a SPEED the user sets is not a new table)
    int dup = 0, near = 0, speedOnly = 0;
    std::string dupNames;
    for (size_t a = 0; a < lib.size(); ++a)
        for (size_t b = a + 1; b < lib.size(); ++b)
        {
            const auto& ta = lib[a].table; const auto& tb = lib[b].table;
            int diffs = 0, big = 0;
            for (int i = 0; i < kTableRows; ++i)
            {
                const auto& x = ta.rows[i]; const auto& y = tb.rows[i];
                const int f[6][2] = { { x.note, y.note }, { x.vol, y.vol }, { x.cmd, y.cmd }, { x.param, y.param }, { x.cmd2, y.cmd2 }, { x.param2, y.param2 } };
                // (a different NOTE or command is never trivial, nor a value that picks something - a slice, an arpeggio's
                // intervals, a HOP's row; a VOL or an amount one step apart is)
                auto amount = [] (int c) { for (char ch : { 'L', 'H', 'W', 'Q', 'T', 'O', 'V', 'J', 'P', 'K', 'G', 'Y', 'N', 'Z' }) if (c == cmdLetter (ch)) return true;
                                           return c == 0x8 || c == 0xC || c == 0x9 || c == 0x1 || c == 0x2; };
                for (int k = 0; k < 6; ++k)
                    if (f[k][0] != f[k][1])
                    {
                        ++diffs;
                        const bool trivialField = (k == 1) || (k == 3 && amount (x.cmd) && x.cmd == y.cmd) || (k == 5 && amount (x.cmd2) && x.cmd2 == y.cmd2);
                        big |= std::abs (f[k][0] - f[k][1]) > 1 || ! trivialField;
                    }
            }
            if (diffs == 0 && ta.speed == tb.speed) { ++dup; dupNames += " [" + lib[a].name + " = " + lib[b].name + "]"; }
            else if (diffs == 0 && ta.speed > 0 && tb.speed > 0) { ++speedOnly; dupNames += " [" + lib[a].name + " ~speed " + lib[b].name + "]"; }
            else if (diffs == 1 && ! big && ta.speed == tb.speed) { ++near; dupNames += " [" + lib[a].name + " ~ " + lib[b].name + "]"; }
        }
    // Test Build 4's 14 factory tables, as they were
    struct Old { const char* name; int speed; std::vector<std::array<int, 4>> rows; };
    const int N = kTableNoNote, V = kTableNoVol;
    const Old old[] = {
        { "MINOR ARP", 2, { { 0, V, 0, 0 }, { 3, V, 0, 0 }, { 7, V, 0, 0 }, { N, V, kCmdHop, 0x00 } } },
        { "MAJOR ARP", 2, { { 0, V, 0, 0 }, { 4, V, 0, 0 }, { 7, V, 0, 0 }, { N, V, kCmdHop, 0x00 } } },
        { "OCTAVE TRILL", 3, { { 0, V, 0, 0 }, { 12, V, 0, 0 }, { N, V, kCmdHop, 0x00 } } },
        { "POWER CHORD ARP", 1, { { 0, V, 0, 0 }, { 7, V, 0, 0 }, { 12, V, 0, 0 }, { N, V, kCmdHop, 0x00 } } },
        { "FLAM", 1, { { N, 0x18, 0, 0 }, { N, 0x40, 0xE, 0x90 } } },
        { "RATCHET x4", 2, { { N, 0x40, 0, 0 }, { N, 0x30, 0xE, 0x90 }, { N, 0x20, 0xE, 0x90 }, { N, 0x10, 0xE, 0x90 } } },
        { "BUZZ ROLL", 1, { { N, V, 0xE, 0x90 }, { N, V, kCmdHop, 0x00 } } },
        { "STUTTER x3, THEN ON", 2, { { N, V, 0xE, 0x90 }, { N, V, kCmdHop, 0x20 } } },
        { "808 ZAP (PITCH DROP)", 1, { { 12, V, 0, 0 }, { 7, V, 0, 0 }, { 4, V, 0, 0 }, { 2, V, 0, 0 }, { 1, V, 0, 0 }, { 0, V, 0, 0 } } },
        { "FILTER PLUCK", 1, { { N, V, cmdLetter ('L'), 0xF0 }, { N, V, cmdLetter ('L'), 0xC0 }, { N, V, cmdLetter ('L'), 0x98 }, { N, V, cmdLetter ('L'), 0x78 }, { N, V, cmdLetter ('L'), 0x60 }, { N, V, cmdLetter ('L'), 0x50 } } },
        { "PAN SWEEP", 3, { { N, V, 0x8, 0x00 }, { N, V, 0x8, 0x40 }, { N, V, 0x8, 0x80 }, { N, V, 0x8, 0xC0 }, { N, V, 0x8, 0xFF }, { N, V, 0x8, 0xC0 }, { N, V, 0x8, 0x80 }, { N, V, 0x8, 0x40 }, { N, V, kCmdHop, 0x00 } } },
        { "GATE (ON, OFF)", 3, { { N, 0x40, 0, 0 }, { N, 0x00, 0, 0 }, { N, V, kCmdHop, 0x00 } } },
        { "FADE OUT (A LINE A ROW)", 0, { { N, 0x40, 0, 0 }, { N, 0x30, 0, 0 }, { N, 0x20, 0, 0 }, { N, 0x14, 0, 0 }, { N, 0x0C, 0, 0 }, { N, 0x06, 0, 0 }, { N, 0x00, 0, 0 } } },
        { "OCTAVE BOUNCE (A LINE A ROW)", 0, { { 0, V, 0, 0 }, { 12, V, 0, 0 }, { N, V, kCmdHop, 0x00 } } } };
    int kept = 0;
    for (const auto& o : old)
        for (const auto& p : lib)
            if (p.name == o.name)
            {
                InstrumentTable t; t.on = true; t.speed = o.speed;
                for (size_t i = 0; i < o.rows.size(); ++i) { auto& r = t.rows[i]; r.note = o.rows[i][0]; r.vol = o.rows[i][1]; r.cmd = (uint8_t) o.rows[i][2]; r.param = (uint8_t) o.rows[i][3]; }
                kept += p.table == t;
            }
    // every table played: a held square note and a 16-slice "break" through each, NEW TABLE COMMANDS on
    bool finite = true; float peak = 0; int played = 0;
    {
        auto s = std::make_unique<Song> (makeSong());
        s->tableCommands2 = true;
        auto& br = s->instruments[2];
        br.name = "BREAK"; br.data.resize (32000);
        for (int i = 0; i < 32000; ++i) br.data[(size_t) i] = (int16_t) (((i * 7919) % 20000 - 10000) * (2000 - i % 2000) / 2000);
        for (int k = 0; k < 16; ++k) br.slices.push_back (k * 2000);
        for (auto& b : s->blocks) for (int l = 0; l < b.lines; ++l) for (int t = 0; t < s->numTracks; ++t) b.at (l, t) = Cell {};
        s->blocks[0].at (0, 0) = Cell { 25, 1, 0, 0 };
        s->blocks[0].at (0, 1) = Cell { 25, 3, 0, 0 };
        auto p = std::make_unique<Player>(); p->setSampleRate (48000); p->setSong (s.get());
        std::vector<float> L (480), R (480);
        for (const auto& pr : lib)
        {
            applyTableFactoryPreset (s->instruments[0].table, pr);
            applyTableFactoryPreset (s->instruments[2].table, pr);
            p->setSong (s.get());
            p->playSong();
            for (int i = 0; i < 40; ++i)
            {
                p->render (L.data(), R.data(), 480);
                for (int k = 0; k < 480; ++k) { finite &= std::isfinite (L[(size_t) k]) && std::isfinite (R[(size_t) k]); peak = std::max (peak, std::max (std::abs (L[(size_t) k]), std::abs (R[(size_t) k]))); }
            }
            p->stop();
            ++played;
        }
    }
    CHECK (meta && rowsOk && hopsOk && catsOk && lanesOk && dup == 0 && near == 0 && speedOnly == 0 && kept == 14 && finite && played == 512 && peak < 4.0f);
    std::printf ("  lanes keep running (no HOP-only row where a lane runs; glides last their ticks or are carried on): %s%s\n", lanesOk ? "yes" : "NO - ", laneBad.c_str());
    std::printf ("factory TABLE library: %zu tables in %zu categories; names, categories, descriptions and what they suit %s; every row a command the TABLE runs"
                 " (NEW TABLE COMMANDS on) and in range %s; HOPs %s; %d use NEW TABLE COMMANDS\n", lib.size(), perCat.size(), meta && catsOk ? "yes" : "NO",
                 rowsOk ? "yes" : "NO", hopsOk ? "yes" : "NO", newCmds);
    std::printf ("  duplicates %d, all-but-duplicates %d, the same rows at another SPEED %d%s\n", dup, near, speedOnly, dupNames.empty() ? "" : dupNames.c_str());
    std::printf ("  Test Build 4's 14 kept exactly: %d / 14; all 512 played on a held note and a sliced break: finite %s, peak %.2f%s%s\n", kept, finite ? "yes" : "NO", (double) peak,
                 firstBad.empty() ? "" : "; first problem: ", firstBad.c_str());
    for (const auto& c : cats) std::printf ("    %-16s %d\n", c.c_str(), perCat[c]);
}

// ---- (Test Build 6, CP6 / CP7 review: DSP-Lab's headroom assessment) the delays at their extremes: FEEDBACK at full, MIX at full,
// DRIVE / SATURATE / RESO at full, short and long times, at four sample rates - a loud 0.5 s noise burst, then 10 s of silence: the
// peak, and the level of the last second (what self-oscillation settles at). Measured and reported, nothing changed
static void testDelayHeadroom()
{
    std::printf ("\n-- delays at their extremes (for DSP-Lab's headroom assessment) --\n");
    struct C { const char* name; FxType t; std::vector<std::pair<int, float>> set; };
    const C cases[] = {
        { "DELAY fb max, mix max, 1/16", FxType::Delay, { { 0, 1.0f / 8 }, { 1, 1 }, { 2, 1.0f }, { 3, 1.0f }, { 5, 1.0f } } },
        { "DELAY fb max, mix max, ping, 1/2", FxType::Delay, { { 0, 1.0f }, { 1, 1 }, { 2, 1.0f }, { 4, 1 }, { 5, 1.0f } } },
        { "DUB DELAY fb 110%, drive, reso max, 1/16", FxType::DubDelay, { { 0, 1.0f / 8 }, { 1, 1 }, { 2, 1.0f }, { 4, 1.0f }, { 5, 1.0f }, { 9, 1.0f } } },
        { "DUB DELAY fb 110%, HOLD, 1/4", FxType::DubDelay, { { 0, 6.0f / 8 }, { 1, 1 }, { 2, 1.0f }, { 5, 1.0f }, { 6, 1 }, { 9, 1.0f } } },
        { "BBD fb 105%, drive max, short", FxType::BbdDelay, { { 0, 0.3f }, { 1, 0 }, { 2, 1.0f }, { 6, 1.0f }, { 8, 1.0f } } },
        { "TAPE ECHO fb 115%, saturate max", FxType::TapeEcho, { { 0, 2.0f / 8 }, { 1, 1 }, { 2, 1.0f }, { 6, 1.0f }, { 10, 1.0f } } },
        { "MULTI-TAP fb max, 8 taps, decay 0", FxType::MultiTap, { { 0, 1.0f / 8 }, { 1, 1 }, { 3, 1.0f }, { 4, 1.0f }, { 5, 1.0f }, { 8, 1.0f } } },
        { "VAST fb max, mix max", FxType::Vast, { { 0, 1.0f }, { 3, 1.0f }, { 4, 1.0f }, { 5, 1.0f } } },
        { "GRAIN fb max, mix max", FxType::Grain, { { 3, 1.0f }, { 8, 1.0f } } } };
    bool finite = true;
    float worst = 0;
    for (const auto& c : cases)
    {
        std::printf ("  %-42s", c.name);
        for (double sr : { 44100.0, 48000.0, 96000.0, 192000.0 })
        {
            auto fx = makeEffect (c.t); fx->prepare (sr); fx->setEnhanced (true);
            FxSlot sl; initFxSlot (sl, c.t);
            for (const auto& [i, v] : c.set) sl.p[i] = v;
            std::vector<float> L (512), R (512);
            uint32_t rng = 9u;
            float peak = 0, last = 0;
            const int total = (int) (sr * 10.5), burst = (int) (sr * 0.5);
            for (int d = 0; d < total; d += 512)
            {
                for (int i = 0; i < 512; ++i) { rng = rng * 1664525u + 1013904223u; L[(size_t) i] = R[(size_t) i] = d + i < burst ? ((float) (rng >> 8) / 16777216.0f - 0.5f) : 0.0f; }
                fx->process (L.data(), R.data(), 512, sl.p, 140.0);
                for (int i = 0; i < 512; ++i)
                {
                    const float a = std::max (std::abs (L[(size_t) i]), std::abs (R[(size_t) i]));
                    finite &= std::isfinite (a);
                    peak = std::max (peak, a);
                    if (d + i >= total - (int) sr) last = std::max (last, a);
                }
            }
            worst = std::max (worst, peak);
            std::printf (" | %.0fk %+.1f dB, last s %+.1f dB", sr / 1000.0, 20.0 * std::log10 (std::max (1e-9f, peak) / 0.5f), 20.0 * std::log10 (std::max (1e-9f, last) / 0.5f));
        }
        std::printf ("\n");
    }
    CHECK (finite && worst < 64.0f);
    std::printf ("  (input peak 0.5 = 0 dB; finite %s; the loudest peak %.2f)\n", finite ? "yes" : "NO", (double) worst);
}

// ---- (Test Build 6, WP12 and the CP2 review s1) TABLE, pattern commands, the TABLE BANK, $ / &, modulation and the built-in
// effects together: who wins, deterministically; tables on overlapping voices, retriggered, ended by a note OFF, ended and looped;
// every new TABLE command's effect measured (not only "it does something"); and the same song saved, read and played again
static void testTableIntegration()
{
    std::printf ("\n-- WP12: TABLE, pattern, bank, $ / &, modulation and effects together --\n");
    const int line = (int) (48000 * 2.5 / 125 * 6), tick = line / 6;
    auto base = [] () {
        auto s = std::make_unique<Song> (makeSong());
        s->tableCommands2 = true;
        for (auto& b : s->blocks) { b.clear(); b.lines = 16; }
        s->sequence = { 0 };
        return s;
    };
    // play a song n lines; read the table's semitones on track `tr` after each line (Player::tableSemis), keep the audio. (After a
    // render the player has already worked out the next line's first tick - its audio comes with the next render - so the
    // value read after line i is the row starting line i + 1)
    auto play = [&] (Song& s, int lines, int tr, std::vector<int>* semis, std::vector<float>* audio)
    {
        auto p = std::make_unique<Player>(); p->setSampleRate (48000); p->setSong (&s); p->options.model = PaulaOptions::Model::Clean;
        p->playBlock (0);
        std::vector<float> L ((size_t) line), R ((size_t) line);
        for (int i = 0; i < lines; ++i)
        {
            p->render (L.data(), R.data(), line);
            if (semis) semis->push_back (p->tableSemis (tr));
            if (audio) audio->insert (audio->end(), L.begin(), L.end());
        }
    };
    auto rms = [] (const std::vector<float>& a, size_t from, size_t n) { double e = 0; for (size_t i = from; i < from + n && i < a.size(); ++i) e += a[i] * a[i]; return std::sqrt (e / (double) std::max<size_t> (1, n)); };
    // (zero crossings with a little hysteresis: the edges of the square, not ripple round zero)
    auto crossings = [] (const std::vector<float>& a, size_t from, size_t n)
    {
        int c = 0, side = 0;
        for (size_t i = from; i < from + n && i < a.size(); ++i)
        {
            const int s = a[i] > 0.05f ? 1 : a[i] < -0.05f ? -1 : 0;
            if (s != 0 && side != 0 && s != side) ++c;
            if (s != 0) side = s;
        }
        return c;
    };
    auto tableAt = [] (InstrumentTable& t, std::initializer_list<int> notes, int speed = 0) { t = InstrumentTable {}; t.on = true; t.speed = speed; int i = 0; for (int n : notes) t.rows[i++].note = n; };
    int fails = 0;
    auto ok = [&] (bool c, const char* what) { CHECK (c); fails += ! c; std::printf ("  %s %s\n", c ? "yes" : "NO ", what); };

    // ---- precedence: & over $ over the instrument's own; &00 / an empty slot and $00
    {
        auto s = base();
        tableAt (s->instruments[0].table, { 5 });                    // instrument 1's own: +5
        tableAt (s->instruments[1].table, { 7 });                    // $02: +7
        s->instruments[1].table.on = false;                          // ($ plays a table whether its ON is set or not)
        auto& bk = s->tableBank[0]; bk.name = "UP 12"; tableAt (bk.table, { 12 }); bk.table.on = false;
        s->blocks[0].at (0, 0) = Cell { 37, 1, 0, 0 };                                          // own table
        s->blocks[0].at (2, 0) = Cell { 37, 1, kCmdTable, 0x02 };                               // $02
        s->blocks[0].at (4, 0) = Cell { 37, 1, kCmdTable, 0x02, kCmdBank, 0x01 };               // $02 and &01: & wins
        s->blocks[0].at (6, 0) = Cell { 37, 1, kCmdBank, 0x00 };                                // &00: as without
        s->blocks[0].at (8, 0) = Cell { 37, 1, kCmdBank, 0x09 };                                // &09 empty: as without
        s->blocks[0].at (10, 0) = Cell { 37, 1, kCmdTable, 0x00 };                              // $00: no table
        std::vector<int> sm; play (*s, 12, 0, &sm, nullptr);
        ok (sm[0] == 5 && sm[2] == 7 && sm[4] == 12 && sm[6] == 5 && sm[8] == 5 && sm[10] == 0,
            "precedence: & (bank) over $ over the instrument's own; &00 and an empty slot leave it as without; $00 plays none");
        std::vector<int> again; play (*s, 12, 0, &again, nullptr);
        ok (sm == again, "the same song plays the same tables every time (deterministic)");
    }
    // ---- voices: two tracks on the same instrument step their own tables; a new note starts the table again; a note OFF ends it
    {
        auto s = base();
        tableAt (s->instruments[0].table, { 0, 3, 7, 12 }, 0);   // a row a line, no HOP: holds +12 at the end
        s->blocks[0].at (0, 0) = Cell { 37, 1, 0, 0 };
        s->blocks[0].at (2, 1) = Cell { 37, 1, 0, 0 };           // track 2, two lines later
        s->blocks[0].at (6, 0) = Cell { 37, 1, 0, 0 };           // track 1 again: from row 0
        std::vector<int> a, b; play (*s, 9, 0, &a, nullptr); play (*s, 9, 1, &b, nullptr);
        if (std::getenv ("PRV_WP12_DIAG")) { std::printf ("    a:"); for (int v : a) std::printf (" %d", v); std::printf ("  b:"); for (int v : b) std::printf (" %d", v); std::printf ("\n"); }
        ok (a[0] == 3 && a[1] == 7 && a[2] == 12 && a[4] == 12 && b[0] == 0 && b[1] == 0 && b[2] == 3 && b[3] == 7 && b[4] == 12,
            "two tracks on one instrument each step their own table; a table without a HOP holds its last row");
        ok (a[5] == 0 && a[6] == 3, "a new note starts its table again from row 1");
        auto off = base();
        tableAt (off->instruments[0].table, { 0, 3, 7, 12 }, 0);
        off->instruments[0].table.rows[4].cmd = kCmdHop; off->instruments[0].table.rows[4].param = 0x00;   // (loops for ever)
        off->blocks[0].at (0, 0) = Cell { 37, 1, 0, 0 };
        off->blocks[0].at (3, 0) = Cell { kNoteOff, 0, 0, 0 };
        std::vector<int> c; std::vector<float> au; play (*off, 8, 0, &c, &au);
        if (std::getenv ("PRV_WP12_DIAG")) { std::printf ("    off:"); for (int v : c) std::printf (" %d", v); std::printf ("  rms0 %.4f rms5 %.4f\n", rms (au, 0, (size_t) line), rms (au, (size_t) line * 5, (size_t) line)); }
        ok (c[0] == 3 && c[1] == 7 && rms (au, (size_t) line * 5, (size_t) line) < 0.02 * rms (au, 0, (size_t) line), "a looping table ends with the note OFF");
    }
    // ---- the new TABLE commands, measured
    {
        // 0xy: the lane plays note, +x, +y a tick each - three pitches inside one line
        auto s = base();
        tableAt (s->instruments[0].table, {}, 0);
        s->instruments[0].table.rows[0].cmd = 0x0; s->instruments[0].table.rows[0].param = 0xC0;   // (note, +12, note)
        s->instruments[0].table.rows[0].cmd2 = kCmdHop;   // (the HOP in the row's other column: a HOP row of its own would stop the lane for its time)
        s->blocks[0].at (0, 0) = Cell { 37, 1, 0, 0 };
        std::vector<float> au; play (*s, 2, 0, nullptr, &au);
        const int c0 = crossings (au, (size_t) line + 0, (size_t) tick), c1 = crossings (au, (size_t) line + tick, (size_t) tick), c2 = crossings (au, (size_t) line + 2 * tick, (size_t) tick);
        ok (std::abs (c1 - 2 * c0) <= 3 && std::abs (c2 - c0) <= 2, "0xy (NEW TABLE COMMANDS): note, +12, note a tick each (the second tick's frequency twice the first's)");
    }
    {
        // G: glides to the row's note over xx ticks - the semitones climb, not jump. A row's glide runs while that row lasts, so
        // a 12-tick glide at a row a line is two G rows aiming at the same note (12 ticks to go, then 6)
        auto s = base();
        tableAt (s->instruments[0].table, { -12 }, 0);
        s->instruments[0].table.rows[1].note = 0; s->instruments[0].table.rows[1].cmd = cmdLetter ('G'); s->instruments[0].table.rows[1].param = 0x0C;
        s->instruments[0].table.rows[2].note = 0; s->instruments[0].table.rows[2].cmd = cmdLetter ('G'); s->instruments[0].table.rows[2].param = 0x06;
        s->blocks[0].at (0, 0) = Cell { 37, 1, 0, 0 };
        std::vector<float> au; play (*s, 4, 0, nullptr, &au);
        // (each line's second half, past the note's start: its frequency, in crossings)
        const auto half = [&] (int l) { return crossings (au, (size_t) line * (size_t) l + (size_t) line / 2, (size_t) line / 2); };
        const int a = half (0), b = half (1), c = half (2), d = half (3);
        if (std::getenv ("PRV_WP12_DIAG"))
        {
            std::printf ("    G crossings %d %d %d %d; per tick:", a, b, c, d); for (int k = 0; k < 24; ++k) std::printf (" %d", crossings (au, (size_t) k * tick, (size_t) tick)); std::printf ("\n");
            auto t2 = base();
            tableAt (t2->instruments[0].table, { 0, 12 }, 0);
            t2->blocks[0].at (0, 0) = Cell { 37, 1, 0, 0 };
            std::vector<float> a2; play (*t2, 2, 0, nullptr, &a2);
            std::printf ("    {0, 12} per tick:"); for (int k = 0; k < 12; ++k) std::printf (" %d", crossings (a2, (size_t) k * tick, (size_t) tick)); std::printf ("\n");
            auto t3 = base();
            tableAt (t3->instruments[0].table, { -12, 0 }, 0);
            t3->blocks[0].at (0, 0) = Cell { 37, 1, 0, 0 };
            std::vector<float> a3; play (*t3, 6, 0, nullptr, &a3);
            std::printf ("    {-12, 0} per tick:"); for (int k = 0; k < 36; ++k) std::printf (" %d", crossings (a3, (size_t) k * tick, (size_t) tick)); std::printf ("\n");
            std::vector<float> a4; play (*s, 6, 0, nullptr, &a4);
            std::printf ("    chain lines 0-5 per tick:"); for (int k = 0; k < 36; ++k) std::printf (" %d", crossings (a4, (size_t) k * tick, (size_t) tick)); std::printf ("\n");
        }
        ok (a < b && b < c && c <= d + 1 && std::abs (d - 2 * a) <= 2 + d / 30, "G: from an octave down up to the note over 12 ticks (higher line by line, the end an octave above the start)");
        // one G row shorter than its ticks: the glide stops where it got when its row ends (the TABLE's rule: a row's lane runs while it lasts)
        auto cut = base();
        tableAt (cut->instruments[0].table, { -12 }, 0);
        cut->instruments[0].table.rows[1].note = 0; cut->instruments[0].table.rows[1].cmd = cmdLetter ('G'); cut->instruments[0].table.rows[1].param = 0x0C;
        cut->blocks[0].at (0, 0) = Cell { 37, 1, 0, 0 };
        std::vector<float> ac; play (*cut, 4, 0, nullptr, &ac);
        const int dc = crossings (ac, (size_t) line * 3 + (size_t) line / 2, (size_t) line / 2);
        ok (dc < d - 1, "a single G row a line long with 12 ticks to go stops short of the note (the next row ends its lane)");
        // NEW-048: after the glide, the rows without a lane leave the pitch alone (no tick jumping: the G's value left behind
        // played as an arpeggio before)
        int lo = 1 << 30, hi = 0;
        for (int k = 18; k < 24; ++k) { const int c = crossings (au, (size_t) k * tick, (size_t) tick); lo = std::min (lo, c); hi = std::max (hi, c); }
        ok (hi - lo <= 1, "NEW-048: after a G (or 4 / 7 ...) row, the next rows leave the pitch steady (no arpeggio from a value left behind)");
    }
    {
        // A: the table's level slides down every tick; 7xy: the level wobbles inside a line; 4xy: the pitch wobbles inside a line
        auto slide = base();
        tableAt (slide->instruments[0].table, {}, 0);
        slide->instruments[0].table.rows[0].cmd = 0xA; slide->instruments[0].table.rows[0].param = 0x04;
        slide->instruments[0].table.rows[0].cmd2 = kCmdHop;
        slide->blocks[0].at (0, 0) = Cell { 37, 1, 0, 0 };
        std::vector<float> au; play (*slide, 4, 0, nullptr, &au);
        ok (rms (au, 0, (size_t) line) > rms (au, (size_t) line, (size_t) line) && rms (au, (size_t) line, (size_t) line) > rms (au, (size_t) line * 2, (size_t) line) * 1.05,
            "A0y: the table's level falls line by line");
        auto trem = base();
        tableAt (trem->instruments[0].table, {}, 0);
        trem->instruments[0].table.rows[0].cmd = 0x7; trem->instruments[0].table.rows[0].param = 0x8F;
        trem->instruments[0].table.rows[0].cmd2 = kCmdHop;
        trem->blocks[0].at (0, 0) = Cell { 37, 1, 0, 0 };
        std::vector<float> at; play (*trem, 3, 0, nullptr, &at);
        double lo = 1e9, hi = 0; for (int k = 0; k < 18; ++k) { const double r = rms (at, (size_t) k * tick, (size_t) tick); lo = std::min (lo, r); hi = std::max (hi, r); }
        if (std::getenv ("PRV_WP12_DIAG")) { std::printf ("    7xy lo %.4f hi %.4f; per tick:", lo, hi); for (int k = 0; k < 18; ++k) std::printf (" %.3f", rms (at, (size_t) k * tick, (size_t) tick)); std::printf (" speed %d\n", trem->speed); }
        ok (hi > 2.0 * lo, "7xy: the level wobbles from tick to tick (over three lines: full at the top, dips where the wave goes under)");
        auto vib = base();
        tableAt (vib->instruments[0].table, {}, 0);
        vib->instruments[0].table.rows[0].cmd = 0x4; vib->instruments[0].table.rows[0].param = 0x8F;
        vib->instruments[0].table.rows[0].cmd2 = kCmdHop;
        vib->blocks[0].at (0, 0) = Cell { 37, 1, 0, 0 };
        std::vector<float> av; play (*vib, 3, 0, nullptr, &av);
        int cmin = 1 << 30, cmax = 0; for (int k = 0; k < 6; ++k) { const int c = crossings (av, (size_t) line + (size_t) k * tick, (size_t) tick); cmin = std::min (cmin, c); cmax = std::max (cmax, c); }
        ok (cmax > cmin + 1, "4xy: the pitch wobbles inside a line");
        auto vib2 = base();
        tableAt (vib2->instruments[0].table, {}, 0);
        vib2->instruments[0].table.rows[0].cmd = 0x4; vib2->instruments[0].table.rows[0].param = 0x8F;
        vib2->instruments[0].table.rows[1].cmd = kCmdHop;   // (a HOP row of its own)
        vib2->blocks[0].at (0, 0) = Cell { 37, 1, 0, 0 };
        std::vector<float> av2; play (*vib2, 3, 0, nullptr, &av2);
        int c2min = 1 << 30, c2max = 0; for (int k = 0; k < 6; ++k) { const int c = crossings (av2, (size_t) line + (size_t) k * tick, (size_t) tick); c2min = std::min (c2min, c); c2max = std::max (c2max, c); }
        ok (c2max <= c2min + 1, "a HOP row of its own is a row: the lane rests for its time (the factory tables put the HOP beside the lane command)");
    }
    {
        // ED: the row's NOTE comes y ticks into the row; K: K00 never, KFF always
        auto s = base();
        tableAt (s->instruments[0].table, { 0 }, 0);
        s->instruments[0].table.rows[1].note = 12; s->instruments[0].table.rows[1].cmd = 0xE; s->instruments[0].table.rows[1].param = 0xD3;
        s->blocks[0].at (0, 0) = Cell { 37, 1, 0, 0 };
        std::vector<float> au; play (*s, 3, 0, nullptr, &au);
        const int early = crossings (au, (size_t) line, (size_t) tick * 2), late = crossings (au, (size_t) line + 4 * tick, (size_t) tick * 2);
        ok (std::abs (late - 2 * early) <= 4, "ED3: the row's octave comes three ticks into the line (the first ticks still at the note)");
        auto k0 = base(), kf = base();
        for (auto* sp : { k0.get(), kf.get() })
        {
            tableAt (sp->instruments[0].table, { 0 }, 0);
            sp->instruments[0].table.rows[1].note = 12; sp->instruments[0].table.rows[1].cmd = cmdLetter ('K'); sp->instruments[0].table.rows[1].param = sp == k0.get() ? 0x00 : 0xFF;
            for (int l = 0; l < 16; l += 2) sp->blocks[0].at (l, 0) = Cell { 37, 1, 0, 0 };
        }
        std::vector<int> a, b; play (*k0, 16, 0, &a, nullptr); play (*kf, 16, 0, &b, nullptr);
        if (std::getenv ("PRV_WP12_DIAG")) { std::printf ("    k0:"); for (int v : a) std::printf (" %d", v); std::printf ("  kf:"); for (int v : b) std::printf (" %d", v); std::printf ("\n"); }
        bool never = true, always = true; for (int l = 0; l < 16; l += 2) { never &= a[(size_t) l] == 0; always &= b[(size_t) l] == 12; }
        ok (never && always, "K: K00 never plays its row, KFF always does");
    }
    {
        // X0y: random NOTE within +-y, the same each time the song plays; X3y: from a random place, the same each time
        auto s = base();
        tableAt (s->instruments[0].table, {}, 0);
        s->instruments[0].table.rows[0].cmd = cmdLetter ('X'); s->instruments[0].table.rows[0].param = 0x05;
        for (int l = 0; l < 16; ++l) s->blocks[0].at (l, 0) = Cell { 37, 1, 0, 0 };
        std::vector<int> a, b; play (*s, 16, 0, &a, nullptr); play (*s, 16, 0, &b, nullptr);
        bool inRange = true, moved = false; for (int v : a) { inRange &= v >= -5 && v <= 5; moved |= v != 0; }
        ok (a == b && inRange && moved, "X0y: each note within +-5 semitones, and the same notes every time the song plays");
    }
    // ---- a TABLE note and the built-in effects' modulation and automation: deterministic, and saved / read / played the same
    {
        auto s = base();
        tableAt (s->instruments[0].table, { 0, 7, 12 }, 1);
        s->instruments[0].table.rows[3].cmd = kCmdHop;
        auto& bk = s->tableBank[2]; bk.name = "SLICES"; tableAt (bk.table, { 0, -12 }, 2); bk.table.rows[2].cmd = kCmdHop;
        initFxSlot (s->mixer.ch[0].inserts[0], FxType::Filter);
        auto& l = s->mixer.mods.mod[0]; initModulator (l, ModSource::Lfo); l.route[0] = { trackSlot (0, 0), 1, 0.4f, 0.5f, "TRACK 1 FILTER: CUTOFF" };
        auto& f = s->mixer.mods.mod[1]; initModulator (f, ModSource::Follower); f.route[0] = { trackSlot (0, 0), 3, -0.3f, 0.5f, "TRACK 1 FILTER: MIX" };
        auto& st = s->mixer.mods.mod[2]; initModulator (st, ModSource::Stepper); for (int i = 0; i < kModSteps; ++i) st.steps[i] = (float) (i % 4) / 3.0f;
        st.route[0] = { trackSlot (0, 0), 2, 0.3f, 0.5f, "TRACK 1 FILTER: RESO" };
        AutoLane lane; lane.target = trackSlot (0, 0); lane.param = 1; lane.name = "TRACK 1 FILTER: CUTOFF"; lane.points = { AutoPoint { 0.0f, 0.2f, 0.0f }, AutoPoint { 15.0f, 0.9f, 0.0f } };
        s->blocks[0].lanes.push_back (lane);
        for (int ln = 0; ln < 16; ln += 4) s->blocks[0].at (ln, 0) = Cell { 37, 1, 0x0C, 0x30 };
        s->blocks[0].at (8, 0) = Cell { 37, 1, kCmdBank, 0x03 };
        auto render = [&] (Song& song) { std::vector<float> au; auto p = std::make_unique<Player>(); p->setSampleRate (48000); p->setSong (&song); p->mixer().syncEffectsNow (song.mixer); p->playBlock (0);
                                         std::vector<float> L (480), R (480); for (int i = 0; i < 200; ++i) { p->render (L.data(), R.data(), 480); au.insert (au.end(), L.begin(), L.end()); } return au; };
        const auto a = render (*s), b = render (*s);
        ok (a == b, "a TABLE, a bank table, pattern volume, an LFO, a FOLLOWER, a STEPPER and a lane on one FILTER: the same output every time"
                    " (saved, read and played again: FileTest WP12-PERSIST)");
    }
    std::printf ("  WP12: %d of the checks above failed\n", fails);
}

// ---- (Test Build 6, WP10) the factory FX library: 512 presets with valid controls and modulation, the 116 from before kept,
// no near-duplicates, safe loading (free modulators only, capacity full refused with the controls loaded), and every preset
// played through the engine for finite output, its level and its tail
static void testFxLibrary()
{
    std::printf ("\n-- WP10: the factory FX library --\n");
    const auto& lib = fxLibrary();
    const auto& cats = fxLibraryCategories();
    CHECK (lib.size() == 512);
    std::set<std::string> names;
    std::map<std::string, int> perCat;
    std::map<FxType, int> perType;
    bool meta = true, values = true, mods = true;
    int withMods = 0, legacyCount = 0, legacySame = 0, modCount = 0;
    std::string firstBad;
    for (const auto& pr : lib)
    {
        const auto& ps = fxParams (pr.type);
        const bool m = isBuiltinFx (pr.type) && ! pr.name.empty() && pr.name.size() <= 24 && names.insert (pr.name + "|" + std::to_string ((int) pr.type)).second
                       && ! pr.description.empty() && std::find (cats.begin(), cats.end(), pr.category) != cats.end();
        if (! m) firstBad += " [metadata: " + pr.name + "]";
        meta &= m;
        bool v = pr.p.size() == ps.size();
        for (size_t i = 0; i < pr.p.size() && v; ++i)
        {
            v &= pr.p[i] >= 0.0f && pr.p[i] <= 1.0f;
            if (ps[i].toggle && ! pr.legacy) v &= pr.p[i] == 0.0f || pr.p[i] == 1.0f;
        }
        if (! v) firstBad += " [values: " + pr.name + "]";
        values &= v;
        bool mo = pr.mods.size() <= 2;
        for (const auto& md : pr.mods)
        {
            mo &= md.source != ModSource::Off && ! md.routes.empty() && md.routes.size() <= (size_t) kModRoutes && md.steps.size() <= (size_t) kModSteps;
            for (const auto& r : md.routes) mo &= r.param >= 0 && r.param < (int) ps.size() && ps[(size_t) r.param].target() && r.amount >= -1.0f && r.amount <= 1.0f && r.amount != 0.0f;
            for (const auto& [i, x] : md.p) mo &= i >= 0 && i < kModParams && x >= 0.0f && x <= 1.0f;
            for (float x : md.steps) mo &= x >= 0.0f && x <= 1.0f;
            ++modCount;
        }
        if (! mo) firstBad += " [modulation: " + pr.name + "]";
        mods &= mo;
        withMods += ! pr.mods.empty();
        perCat[pr.category]++; perType[pr.type]++;
        if (pr.legacy)
        {
            ++legacyCount;
            for (const auto& old : fxFactoryPresets (pr.type)) if (old.name == pr.name && old.p == pr.p) { ++legacySame; break; }
        }
    }
    int legacyAll = 0; for (int t = 1; t < (int) FxType::Count; ++t) legacyAll += (int) fxFactoryPresets ((FxType) t).size();
    // near-duplicates: the same effect, every control within 0.03 and the same modulators
    int near = 0; std::string nearNames;
    for (size_t a = 0; a < lib.size(); ++a)
        for (size_t b = a + 1; b < lib.size(); ++b)
        {
            const auto& x = lib[a]; const auto& y = lib[b];
            if (x.type != y.type || x.mods.size() != y.mods.size() || x.p.size() != y.p.size()) continue;
            // (an editor's own data - the GATE's steps - counts only when exactly the same; a modulator only with the same
            // settings and routes, near enough)
            const auto& ps = fxParams (x.type);
            bool same = true;
            for (size_t i = 0; i < x.p.size() && same; ++i) same &= ps[i].hidden ? x.p[i] == y.p[i] : std::abs (x.p[i] - y.p[i]) <= 0.03f;
            for (size_t k = 0; k < x.mods.size() && same; ++k)
            {
                const auto& ma = x.mods[k]; const auto& mb = y.mods[k];
                same &= ma.source == mb.source && ma.routes.size() == mb.routes.size() && ma.p.size() == mb.p.size() && ma.steps == mb.steps;
                for (size_t i = 0; i < ma.p.size() && same; ++i) same &= ma.p[i].first == mb.p[i].first && std::abs (ma.p[i].second - mb.p[i].second) <= 0.03f;
                for (size_t i = 0; i < ma.routes.size() && same; ++i) same &= ma.routes[i].param == mb.routes[i].param && std::abs (ma.routes[i].amount - mb.routes[i].amount) <= 0.03f;
            }
            if (same) { ++near; nearNames += " [" + x.name + " ~ " + y.name + "]"; }
        }
    // safe loading: an empty song takes free modulators; a song with too few free gets the controls only and keeps its own
    bool loadOk = true;
    {
        const FxLibraryPreset* two = nullptr;
        for (const auto& pr : lib) if (pr.mods.size() == 1) { two = &pr; break; }
        auto s = std::make_unique<Song> (makeSong());
        const int slot = trackSlot (0, 0);
        const auto r = loadFxLibraryPreset (*s, slot, *two, "TRACK 1", 0);
        loadOk &= r.taken == 1 && ! r.modsSkipped && r.notice.empty() && s->mixer.slot (slot).type == two->type && s->mixer.mods.mod[(size_t) r.modulators[0]].source == two->mods[0].source
                  && s->mixer.mods.mod[(size_t) r.modulators[0]].route[0].target == slot;
        // all 32 in use: refused, the controls loaded, every modulator as it was
        auto full = std::make_unique<Song> (makeSong());
        for (int m = 0; m < kMods; ++m) { initModulator (full->mixer.mods.mod[(size_t) m], ModSource::Lfo); full->mixer.mods.mod[(size_t) m].route[0] = { trackSlot (1, 0), 0, 0.2f, 0.5f, "X" }; }
        const auto before = full->mixer.mods;
        const auto r2 = loadFxLibraryPreset (*full, slot, *two, "TRACK 1", 0);
        loadOk &= r2.modsSkipped && r2.taken == 0 && ! r2.notice.empty() && full->mixer.mods == before && full->mixer.slot (slot).type == two->type
                  && std::equal (two->p.begin(), two->p.end(), full->mixer.slot (slot).p);
        // exactly one free: taken (the 32nd)
        auto one = std::make_unique<Song> (makeSong());
        for (int m = 0; m < kMods - 1; ++m) { initModulator (one->mixer.mods.mod[(size_t) m], ModSource::Lfo); one->mixer.mods.mod[(size_t) m].route[0] = { trackSlot (1, 0), 0, 0.2f, 0.5f, "X" }; }
        const auto r3 = loadFxLibraryPreset (*one, slot, *two, "TRACK 1", 0);
        loadOk &= r3.taken == 1 && r3.modulators[0] == kMods - 1;
        std::printf ("loading: free modulators only %s; all 32 in use - the controls loaded, the movement refused, every modulator as it was: \"%s\"\n",
                     loadOk ? "yes" : "NO", r2.notice.c_str());
    }
    // every preset played: the test song on track 1 with the preset on its insert, 2 s, then 2 s with the notes stopped
    bool finite = true;
    std::vector<std::pair<float, std::string>> loudest;
    float worstTail = 0; std::string worstTailName;
    int played = 0;
    {
        auto base = std::make_unique<Song> (makeSong());
        for (const auto& pr : lib)
        {
            auto s = std::make_unique<Song> (*base);
            loadFxLibraryPreset (*s, trackSlot (0, 0), pr, "TRACK 1", 0);
            auto p = std::make_unique<Player>(); p->setSampleRate (48000); p->setSong (s.get());
            p->mixer().syncEffectsNow (s->mixer);
            p->playSong();
            std::vector<float> L (480), R (480);
            float peak = 0, inPlay = 0, tail = 0;
            for (int i = 0; i < 400; ++i)
            {
                if (i == 200) p->stop();
                p->render (L.data(), R.data(), 480);
                for (int k = 0; k < 480; ++k)
                {
                    const float a = std::max (std::abs (L[(size_t) k]), std::abs (R[(size_t) k]));
                    finite &= std::isfinite (L[(size_t) k]) && std::isfinite (R[(size_t) k]);
                    peak = std::max (peak, a);
                    if (i < 200) inPlay = std::max (inPlay, a); else if (i >= 350) tail = std::max (tail, a);
                }
            }
            loudest.push_back ({ peak, pr.name + " (" + fxName (pr.type) + ")" });
            const float tr = inPlay > 1e-6f ? tail / inPlay : 0.0f;
            if (tr > worstTail) { worstTail = tr; worstTailName = pr.name; }
            ++played;
        }
    }
    std::sort (loudest.begin(), loudest.end(), [] (const auto& a, const auto& b) { return a.first > b.first; });
    // the effect's own output (the master's safety limiter not in the way): 1 s of a loud tone and noise, then 3 s of silence,
    // at 48 kHz - the levels and tails DSP-Lab's headroom assessment asks for (extreme delay settings included)
    std::vector<std::pair<float, std::string>> raw;
    bool rawFinite = true;
    float rawTail = 0; std::string rawTailName;
    for (const auto& pr : lib)
    {
        auto fx = makeEffect (pr.type); fx->prepare (48000); fx->setEnhanced (true);
        std::vector<float> L (256), R (256);
        uint32_t rng = 3u;
        float peak = 0, tail = 0;
        for (int d = 0; d < 48000 * 4; d += 256)
        {
            for (int i = 0; i < 256; ++i)
            {
                rng = rng * 1664525u + 1013904223u;
                const bool on = d + i < 48000;
                const float x = on ? 0.35f * (float) std::sin (2.0 * 3.141592653589793 * 110.0 * (d + i) / 48000.0) + 0.15f * ((float) (rng >> 8) / 16777216.0f - 0.5f) : 0.0f;
                L[(size_t) i] = R[(size_t) i] = x;
            }
            fx->process (L.data(), R.data(), 256, pr.p.data(), 140.0);
            for (int i = 0; i < 256; ++i)
            {
                const float a = std::max (std::abs (L[(size_t) i]), std::abs (R[(size_t) i]));
                rawFinite &= std::isfinite (a);
                peak = std::max (peak, a);
                if (d >= 48000 * 3) tail = std::max (tail, a);
            }
        }
        raw.push_back ({ peak, pr.name + " (" + fxName (pr.type) + ")" });
        if (tail > rawTail) { rawTail = tail; rawTailName = pr.name + " (" + fxName (pr.type) + ")"; }
    }
    std::sort (raw.begin(), raw.end(), [] (const auto& a, const auto& b) { return a.first > b.first; });
    CHECK (rawFinite && raw[0].first < 32.0f);
    std::printf ("  each effect's own output (input peak 0.43; no master limiter): finite %s; the loudest:", rawFinite ? "yes" : "NO");
    for (int i = 0; i < 8; ++i) std::printf (" %s %.2f (%+.1f dB);", raw[(size_t) i].second.c_str(), (double) raw[(size_t) i].first, 20.0 * std::log10 (std::max (1e-9, (double) raw[(size_t) i].first / 0.43)));
    std::printf ("\n  the loudest 2-3 s after the input stops: %s %.2f\n", rawTailName.c_str(), (double) rawTail);
    CHECK (meta && values && mods && legacyCount == legacyAll && legacySame == legacyAll && near == 0 && loadOk && finite && played == 512 && loudest[0].first < 16.0f);
    std::printf ("factory FX library: %zu presets for %zu effects in %zu categories; metadata %s, values %s, modulation %s; %d bring %d modulators;"
                 " the %d from before kept exactly: %d%s\n", lib.size(), perType.size(), perCat.size(), meta ? "yes" : "NO", values ? "yes" : "NO", mods ? "yes" : "NO",
                 withMods, modCount, legacyAll, legacySame, firstBad.empty() ? "" : (" - first problem: " + firstBad).c_str());
    std::printf ("  near-duplicates %d%s\n", near, nearNames.c_str());
    std::printf ("  all 512 played (2 s of the test song, then 2 s stopped): finite %s; the loudest peaks (for DSP-Lab's headroom assessment):", finite ? "yes" : "NO");
    for (int i = 0; i < 6 && i < (int) loudest.size(); ++i) std::printf (" %s %.2f;", loudest[(size_t) i].second.c_str(), (double) loudest[(size_t) i].first);
    std::printf ("\n  the longest tail (peak 1.5-2 s after stopping / peak while playing): %s %.2f\n", worstTailName.c_str(), (double) worstTail);
    for (const auto& c : cats) std::printf ("    %-14s %d\n", c.c_str(), perCat[c]);
}

// ---- (Test Build 6, WP7 / D3) the reverbs, the modulation effects, FREQ SHIFTER / RING and COMPRESSOR: their moving controls
// with SMOOTH FX MOVES, the switch-like ones unchanged, stability, the new controls (SYNC, CARRIER, DETECT / KNEE / SC FILTER, the
// gain reduction meter) and the modulators that duck and gate a reverb
struct FxMover { FxType type; std::vector<int> moved; int stepIdx; bool blockStepped; };
static void testFxSmoothing2()
{
    std::printf ("\n-- WP7 / D3: reverbs, modulation effects, FREQ SHIFTER / RING, COMPRESSOR --\n");
    // (moved: the controls the sweep moves; stepIdx: the one stepped each block; blockStepped: it stepped each block before -
    // the classic effects - rather than gliding over 50 ms)
    const FxMover movers[] = {
        { FxType::Reverb, { 0, 1, 4 }, 4, true }, { FxType::Vast, { 0, 3, 9 }, 0, false }, { FxType::Space, { 0, 2, 5 }, 0, false },
        { FxType::Rooms, { 0, 3, 6 }, 0, false }, { FxType::Spring, { 0, 1, 2 }, 0, false },
        { FxType::Chorus, { 1, 3, 4 }, 4, true }, { FxType::Flanger, { 2, 3, 6 }, 6, false }, { FxType::Phaser, { 3, 4, 6 }, 6, false },
        { FxType::Ensemble, { 2, 4, 6 }, 6, false }, { FxType::Dimension, { 1, 2 }, 2, false },
        { FxType::FreqShift, { 1, 5 }, 5, false }, { FxType::Compressor, { 0, 4, 5 }, 4, true } };
    // (pattern 1 against every sample - blk 1 - follows the sweep one block (255 samples) later, lagged: a glide ramps from the last
    // block's value to this one's, so the blocks hear the path a block late; without the lag the comparison also measures where a
    // FREQ or a THRESH has got to, not the steps)
    auto run = [] (const FxMover& m, bool on, int pattern, int blk, std::vector<float>& out, double sr = 48000.0, int lag = 0)
    {
        auto fx = makeEffect (m.type); fx->prepare (sr); fx->setEnhanced (on);
        FxSlot sl; initFxSlot (sl, m.type);
        float p[kFxParams]; std::copy (sl.p, sl.p + kFxParams, p);
        if (m.type == FxType::Compressor) p[1] = 0.5f;   // (compressing the tone)
        std::vector<float> L ((size_t) blk), R ((size_t) blk);
        bool finite = true;
        const int total = (int) (sr * 2.0);
        for (int d = 0; d < total; d += blk)
        {
            const int b = (int) ((double) d / sr * 48000.0) / 256;
            const double t = (double) d / sr;
            if (pattern == 0) p[m.stepIdx] = (b % 2) ? 0.8f : 0.2f;
            if (pattern == 1) for (int i : m.moved) p[i] = 0.5f + 0.3f * (float) std::sin (2.0 * 3.141592653589793 * 3.0 * (t - lag / sr) + i);
            if (pattern == 2)   // (the switch-like controls only: each keeps its own timing)
            {
                const bool flip = (b / 40) % 2 != 0;
                if (m.type == FxType::Space) p[10] = flip ? 1.0f : 0.0f;          // FREEZE
                if (m.type == FxType::Flanger) p[4] = flip ? 1.0f : 0.0f;        // THRU-ZERO
                if (m.type == FxType::Spring) p[3] = flip ? 1.0f : 0.0f;         // SPRINGS
                if (m.type == FxType::Phaser) p[0] = flip ? 1.0f : 0.0f;         // STAGES
                if (m.type == FxType::Chorus) p[0] = flip ? 0.6f : 0.2f;         // RATE (the sweep's speed)
            }
            for (int i = 0; i < blk; ++i)
                L[(size_t) i] = R[(size_t) i] = 0.5f * (float) std::sin (2.0 * 3.141592653589793 * 110.0 * (d + i) / sr)
                                                 * (((d + i) / (int) (sr * 0.25)) % 2 == 0 ? 1.0f : 0.3f);
            fx->process (L.data(), R.data(), std::min (blk, total - d), p, 140.0);
            for (int i = 0; i < std::min (blk, total - d); ++i) { out.push_back (L[(size_t) i]); finite &= std::isfinite (L[(size_t) i]); }
        }
        return finite;
    };
    bool allFinite = true;
    for (const auto& m : movers)
    {
        std::vector<float> stepOff, stepOn, sweepOn, ideal, unlagged, swOff, swOn;
        bool finite = run (m, false, 0, 256, stepOff) && run (m, true, 0, 256, stepOn) && run (m, true, 1, 256, sweepOn) && run (m, true, 1, 1, ideal, 48000.0, 255)
                   && run (m, true, 1, 1, unlagged) && run (m, false, 2, 256, swOff) && run (m, true, 2, 256, swOn);
        allFinite &= finite;
        const double stepRatio = hfEnergy (stepOn, 48000.0) / std::max (1e-30, hfEnergy (stepOff, 48000.0));
        const double zip = hfEnergy (sweepOn, 48000.0) / std::max (1e-30, hfEnergy (ideal, 48000.0));
        const double zipUnlagged = hfEnergy (sweepOn, 48000.0) / std::max (1e-30, hfEnergy (unlagged, 48000.0));
        const bool sw = swOff == swOn;
        if (std::getenv ("PRV_FX_DIAG"))
        {
            std::vector<float> sweepOff, idealOff, d1, d2;
            run (m, false, 1, 256, sweepOff); run (m, false, 1, 1, idealOff);
            for (size_t i = 0; i < ideal.size(); ++i) { d1.push_back (sweepOn[i] - ideal[i]); d2.push_back (sweepOff[i] - idealOff[i]); }
            std::printf ("   diag: off blocks/every %.3f; HF of (on blocks - on every) %.3g, (off blocks - off every) %.3g, HF ideal %.3g\n",
                         hfEnergy (sweepOff, 48000.0) / std::max (1e-30, hfEnergy (idealOff, 48000.0)), hfEnergy (d1, 48000.0), hfEnergy (d2, 48000.0), hfEnergy (ideal, 48000.0));
        }
        CHECK (finite && zip < 1.02 && sw);
        if (m.blockStepped) CHECK (stepRatio < 0.5);
        std::printf ("%s: %s stepping each block - high-frequency energy on %.3f x off; smooth sweep in blocks of 256 against every sample"
                     " (a block later) %.3f (not lagged %.3f); switch-like controls only - on and off identical %s\n", fxName (m.type).c_str(),
                     fxParams (m.type)[(size_t) m.stepIdx].name.c_str(), stepRatio, zip, zipUnlagged, sw ? "yes" : "NO");
    }
    // stability: every moving control end to end every 32 samples (decays and FEEDBACK at full included), loud noise, 44.1 / 192 kHz
    {
        bool ok = true; float peak = 0;
        for (double sr : { 44100.0, 192000.0 })
            for (const auto& m : movers)
            {
                auto fx = makeEffect (m.type); fx->prepare (sr); fx->setEnhanced (true);
                FxSlot sl; initFxSlot (sl, m.type);
                float p[kFxParams]; std::copy (sl.p, sl.p + kFxParams, p);
                std::vector<float> L (32), R (32);
                uint32_t rng = 5u;
                for (int b = 0; b < 6000; ++b)
                {
                    for (size_t j = 0; j < m.moved.size(); ++j) p[m.moved[j]] = ((b >> j) & 1) ? 1.0f : 0.0f;
                    for (int i = 0; i < 32; ++i) { rng = rng * 1664525u + 1013904223u; L[(size_t) i] = R[(size_t) i] = ((float) (rng >> 8) / 16777216.0f - 0.5f) * 2.0f; }
                    fx->process (L.data(), R.data(), 32, p, 140.0);
                    for (float x : L) { ok &= std::isfinite (x); peak = std::max (peak, std::abs (x)); }
                }
            }
        CHECK (ok && peak < 50.0f && allFinite);
        std::printf ("hardest moves (every moving control end to end every 32 samples, 44.1 / 192 kHz): finite %s, peak %.2f\n", ok ? "yes" : "NO", (double) peak);
    }
    // SYNC (CHORUS, FLANGER, PHASER): off, the tempo changes nothing; on, the RATE is a note length - at the tempo that makes that
    // note length the free RATE's speed, the two sound the same
    {
        struct S { FxType t; int rateIdx, syncIdx; double (*free) (float); };
        const S cases[] = { { FxType::Chorus, 0, 5, [] (float v) { return 0.05 * std::pow (100.0, (double) v); } },
                            { FxType::Flanger, 0, 7, lfoHz }, { FxType::Phaser, 1, 7, lfoHz } };
        for (const auto& c : cases)
        {
            auto render = [&] (bool sync, float rate, double bpm)
            {
                auto fx = makeEffect (c.t); fx->prepare (48000);
                FxSlot sl; initFxSlot (sl, c.t);
                float p[kFxParams]; std::copy (sl.p, sl.p + kFxParams, p);
                p[c.rateIdx] = rate; p[c.syncIdx] = sync ? 1.0f : 0.0f;
                std::vector<float> L (256), R (256), out;
                for (int b = 0; b < 400; ++b)
                {
                    for (int i = 0; i < 256; ++i) L[(size_t) i] = R[(size_t) i] = 0.4f * (float) std::sin (2.0 * 3.141592653589793 * 220.0 * (b * 256 + i) / 48000.0);
                    fx->process (L.data(), R.data(), 256, p, bpm);
                    out.insert (out.end(), L.begin(), L.end());
                }
                return out;
            };
            // (a free RATE and a note length whose matching tempo is an ordinary one)
            const float freeV = 0.7f;
            const double target = c.free (freeV);
            float v = 0.0f; double bpm = 0.0;
            for (float t = 0.0f; t <= 1.0f; t += 0.01f) { const double b = 60.0 * target / syncedHz (t, 60.0); if (b >= 70.0 && b <= 200.0) { v = t; bpm = b; break; } }
            const auto offA = render (false, freeV, 90.0), offB = render (false, freeV, 160.0);
            const auto onA = render (true, v, 90.0), onB = render (true, v, 160.0);
            const auto onMatch = render (true, v, bpm), freeMatch = render (false, freeV, bpm);
            float diff = 0; for (size_t i = 0; i < onMatch.size(); ++i) diff = std::max (diff, std::abs (onMatch[i] - freeMatch[i]));
            const bool ok = offA == offB && onA != onB && diff < 1e-3f && bpm >= 70.0;
            CHECK (ok);
            float pv[kFxParams] {}; pv[c.rateIdx] = v; pv[c.syncIdx] = 1.0f;
            std::printf ("%s SYNC: off - the tempo changes nothing %s; on - it does %s; RATE %s at %.2f BPM sounds as the free %.3f HZ (largest difference %.2g)\n",
                         fxName (c.t).c_str(), offA == offB ? "yes" : "NO", onA != onB ? "yes" : "NO", fxParamText (c.t, c.rateIdx, pv).c_str(), bpm, target, (double) diff);
        }
    }
    // the RING's CARRIER: a 1 kHz tone ringed by 1.5 kHz - the energy away from the products it should make (aliasing), against a
    // plain (not band-limited) square and triangle worked out here
    {
        std::printf ("RING CARRIER - aliased share of the output (dB below it), 1 kHz tone x 1.37 kHz carrier: rate / SINE / TRIANGLE / SQUARE / plain square\n");
        bool better = true, sineClean = true;
        for (double sr : { 44100.0, 48000.0, 96000.0 })
        {
            const int N = (int) std::lround (sr / 10.0);   // (10 Hz bins: every product lands on one)
            auto aliasDb = [&] (const std::vector<float>& y, double fc)
            {
                // the products: 1000 +/- k x 1500 for the carrier's harmonics k (odd for TRIANGLE and SQUARE; all of them is harmless)
                std::vector<char> wanted ((size_t) N / 2 + 1, 0);
                for (int k = 1; k * fc - 1000.0 < sr; ++k)
                    for (double f : { 1000.0 + k * fc, std::abs (1000.0 - k * fc) })
                        if (f <= sr / 2) wanted[(size_t) std::lround (f / 10.0)] = 1;
                double inBand = 0, alias = 0;
                for (int bin = 1; bin <= N / 2; ++bin)
                {
                    double re = 0, im = 0;
                    for (int i = 0; i < N; ++i) { const double a = 2.0 * 3.141592653589793 * bin * i / N; re += y[(size_t) i] * std::cos (a); im -= y[(size_t) i] * std::sin (a); }
                    const double e = re * re + im * im;
                    if (wanted[(size_t) bin] || (bin > 0 && wanted[(size_t) bin - 1]) || (bin < N / 2 && wanted[(size_t) bin + 1])) inBand += e; else alias += e;
                }
                return 10.0 * std::log10 (std::max (1e-30, alias) / std::max (1e-30, inBand + alias));
            };
            double dbs[4];
            for (int carrier = 0; carrier < 3; ++carrier)
            {
                auto fx = makeEffect (FxType::FreqShift); fx->prepare (sr);
                float p[kFxParams] {}; p[0] = 1.0f; p[2] = 0.5f; p[5] = 1.0f; p[6] = carrier / 2.0f;
                // (FREQ for 1.37 kHz - no whole number of samples a cycle, so its aliases land between the products - by bisection)
                float lo = 0, hi = 1;
                for (int it = 0; it < 40; ++it) { const float mid = 0.5f * (lo + hi); (ringHz (mid) < 1370.0 ? lo : hi) = mid; }
                p[1] = 0.5f * (lo + hi);
                std::vector<float> L ((size_t) N * 2), R ((size_t) N * 2);
                for (int i = 0; i < N * 2; ++i) L[(size_t) i] = R[(size_t) i] = 0.5f * (float) std::sin (2.0 * 3.141592653589793 * 1000.0 * i / sr);
                for (int d = 0; d < N * 2; d += 256) fx->process (L.data() + d, R.data() + d, std::min (256, N * 2 - d), p, 120.0);
                std::vector<float> y (L.begin() + N, L.end());   // (the second second-tenth: the smoothers settled)
                dbs[carrier] = aliasDb (y, ringHz (p[1]));
            }
            {
                // a plain square at the same frequency, for comparison
                std::vector<float> y ((size_t) N);
                double ph = 0; const double fc = 1370.0;
                for (int i = 0; i < N * 2; ++i)
                {
                    const float sq = (ph - std::floor (ph)) < 0.5 ? 1.0f : -1.0f;
                    if (i >= N) y[(size_t) (i - N)] = 0.5f * (float) std::sin (2.0 * 3.141592653589793 * 1000.0 * i / sr) * sq;
                    ph += fc / sr;
                }
                dbs[3] = aliasDb (y, fc);
            }
            better &= dbs[2] < dbs[3] - 6.0;
            sineClean &= dbs[0] < -60.0;
            std::printf ("     %.1f kHz / %.1f / %.1f / %.1f / %.1f\n", sr / 1000.0, dbs[0], dbs[1], dbs[2], dbs[3]);
        }
        CHECK (better && sineClean);
    }
    // COMPRESSOR: DETECT, KNEE, SC FILTER and the gain reduction meter
    {
        auto comp = [] (float detect, float knee, float sc, const std::vector<float>& in, float& grMost, float thresh = 0.5f)
        {
            auto fx = makeEffect (FxType::Compressor); fx->prepare (48000);
            FxSlot sl; initFxSlot (sl, FxType::Compressor);
            float p[kFxParams]; std::copy (sl.p, sl.p + kFxParams, p);
            p[0] = thresh; p[1] = 0.6f; p[2] = 0.1f; p[3] = 0.3f; p[4] = 0.0f; p[5] = 1.0f; p[6] = detect; p[7] = knee; p[8] = sc;
            std::vector<float> L = in, R = in;
            grMost = 0;
            for (size_t d = 0; d < in.size(); d += 256)
            {
                const int n = (int) std::min<size_t> (256, in.size() - d);
                fx->process (L.data() + d, R.data() + d, n, p, 120.0);
                grMost = std::min (grMost, fx->gainReductionDb());
            }
            return L;
        };
        auto tone = [] (double hz, float a) { std::vector<float> x (48000); for (int i = 0; i < 48000; ++i) x[(size_t) i] = a * (float) std::sin (2.0 * 3.141592653589793 * hz * i / 48000.0); return x; };
        float gPeak, gRms, gHard, gSoft, gOff, gSc, gQuiet;
        comp (0.0f, 0.0f, 0.0f, tone (1000.0, 0.5f), gPeak);
        comp (1.0f, 0.0f, 0.0f, tone (1000.0, 0.5f), gRms);
        // a spiky signal: RMS hears less of it than PEAK
        std::vector<float> clicks (48000, 0.0f); for (int i = 0; i < 48000; i += 2400) for (int j = 0; j < 24; ++j) clicks[(size_t) (i + j)] = 0.9f;
        float cPeak, cRms;
        comp (0.0f, 0.0f, 0.0f, clicks, cPeak); comp (1.0f, 0.0f, 0.0f, clicks, cRms);
        // at the threshold (-24 dB): the hard knee does nothing, the soft one starts gently
        const float atThresh = (float) std::pow (10.0, -24.0 / 20.0);
        comp (0.0f, 0.0f, 0.0f, tone (1000.0, atThresh), gHard); comp (0.0f, 0.5f, 0.0f, tone (1000.0, atThresh), gSoft);
        // a loud 50 Hz bass under a quiet 1 kHz: SC FILTER at 500 Hz stops the bass pumping it
        std::vector<float> mixd (48000);
        for (int i = 0; i < 48000; ++i) mixd[(size_t) i] = 0.6f * (float) std::sin (2.0 * 3.141592653589793 * 50.0 * i / 48000.0) + 0.05f * (float) std::sin (2.0 * 3.141592653589793 * 1000.0 * i / 48000.0);
        comp (0.0f, 0.0f, 0.0f, mixd, gOff); comp (0.0f, 0.0f, 1.0f, mixd, gSc);
        comp (0.0f, 0.0f, 0.0f, tone (1000.0, 0.01f), gQuiet);
        const bool ok = std::abs (gPeak - gRms) < 1.5f && cRms > cPeak + 3.0f && gHard > -0.01f && gSoft < -0.3f && gSc > gOff + 6.0f && gQuiet == 0.0f && gPeak < -3.0f;
        CHECK (ok);
        std::printf ("COMPRESSOR: a -6 dB tone - PEAK %.1f dB / RMS %.1f dB; clicks - PEAK %.1f / RMS %.1f; at the threshold - HARD %.2f / SOFT 12 dB %.2f;"
                     " 50 Hz bass + quiet 1 kHz - SC FILTER OFF %.1f / 500 HZ %.1f; quiet - meter %.1f\n",
                     (double) gPeak, (double) gRms, (double) cPeak, (double) cRms, (double) gHard, (double) gSoft, (double) gOff, (double) gSc, (double) gQuiet);
    }
    // through the player: a COMPRESSOR with a low THRESH on track 1 leaves its gain reduction for the meter (uiFxGr)
    {
        auto s = std::make_unique<Song> (makeSong());
        initFxSlot (s->mixer.ch[0].inserts[0], FxType::Compressor);
        s->mixer.ch[0].inserts[0].p[0] = 0.2f; s->mixer.ch[0].inserts[0].p[1] = 0.8f;
        auto p = std::make_unique<Player>(); p->setSampleRate (48000); p->setSong (s.get());
        p->mixer().syncEffectsNow (s->mixer);
        p->playSong();
        std::vector<float> L (480), R (480);
        float most = 0.0f;
        for (int i = 0; i < 100; ++i) { p->render (L.data(), R.data(), 480); most = std::min (most, p->mixer().uiFxGr[trackSlot (0, 0)].exchange (0.0f)); }
        const float other = p->mixer().uiFxGr[trackSlot (1, 0)].load();
        CHECK (most < -3.0f && other == 0.0f);
        std::printf ("through the player: a COMPRESSOR on track 1 leaves %.1f dB of gain reduction for its meter (another slot 0 dB)\n", (double) most);
    }
    // a reverb ducked by a FOLLOWER and gated by a STEP modulator (the song's modulators: no second envelope inside the effect)
    {
        auto render = [] (int how)   // 0 dry (MIX 0), 1 wet, 2 ducked, 3 gated
        {
            auto s = std::make_unique<Song> (makeSong());
            initFxSlot (s->mixer.ch[0].inserts[0], FxType::Rooms);
            s->mixer.ch[0].inserts[0].p[0] = how == 0 || how == 3 ? 0.0f : 0.8f;
            if (how == 2)
            {
                auto& f = s->mixer.mods.mod[0];
                initModulator (f, ModSource::Follower); f.p[0] = 0.0f; f.p[3] = 1.0f;   // (track 1, loud)
                f.route[0] = { trackSlot (0, 0), 0, -0.8f, 0.5f, "TRACK 1 ROOMS: MIX" };
            }
            if (how == 3)
            {
                auto& g = s->mixer.mods.mod[0];
                initModulator (g, ModSource::Stepper);
                for (int i = 0; i < kModSteps; ++i) g.steps[i] = (i % 2) ? 0.0f : 1.0f;
                g.route[0] = { trackSlot (0, 0), 0, 0.8f, 0.5f, "TRACK 1 ROOMS: MIX" };
            }
            auto p = std::make_unique<Player>(); p->setSampleRate (48000); p->setSong (s.get());
            p->mixer().syncEffectsNow (s->mixer);
            p->playSong();
            std::vector<float> L (480), R (480), all;
            for (int i = 0; i < 300; ++i) { p->render (L.data(), R.data(), 480); all.insert (all.end(), L.begin(), L.end()); }
            return all;
        };
        const auto dry = render (0), wet = render (1), ducked = render (2), gated = render (3);
        auto dist = [&] (const std::vector<float>& a) { double e = 0; for (size_t i = 0; i < a.size(); ++i) e += (a[i] - dry[i]) * (a[i] - dry[i]); return e; };
        // the gate: the wet's energy in 25 ms pieces swings between open and shut
        double lo = 1e30, hi = 0;
        for (size_t at = 48000; at + 1200 <= gated.size(); at += 1200)
        {
            double e = 0; for (size_t i = at; i < at + 1200; ++i) e += (gated[i] - dry[i]) * (gated[i] - dry[i]);
            lo = std::min (lo, e); hi = std::max (hi, e);
        }
        const bool ok = dist (ducked) < 0.5 * dist (wet) && hi > 10.0 * std::max (1e-12, lo) && dist (gated) > 0.0;
        CHECK (ok);
        std::printf ("ROOMS ducked by a FOLLOWER: wet energy %.0f%% of unducked; gated by a STEP modulator: loudest 25 ms piece %.0f x the quietest\n",
                     100.0 * dist (ducked) / std::max (1e-30, dist (wet)), hi / std::max (1e-12, lo));
    }
    // (WP15, the FX capability matrix's per-control measurement) the last three continuous controls D3 had left stepping: TAPE ECHO
    // and MULTI-TAP TONE (their tone filters' coefficients ramp across the block; TAPE ECHO's WEAR, dulling the same filters,
    // keeps stepping) and the COMPRESSOR's KNEE (it glides with THRESH / RATIO). Off: bit-identical to before; standing still: on
    // and off identical; stepping each block: smoothed, finite, and less energy above ~6 kHz than off
    {
        struct C { const char* name; FxType t; int idx; float other0; };
        const C cs[] = { { "TAPE ECHO TONE", FxType::TapeEcho, 7, 0.08f }, { "MULTI-TAP TONE", FxType::MultiTap, 7, 0.08f }, { "COMPRESSOR KNEE", FxType::Compressor, 7, -1.0f },
                         { "TAPE ECHO WEAR (character: steps as before)", FxType::TapeEcho, 8, 0.08f } };
        for (const auto& c : cs)
        {
            auto render = [&] (bool enhanced, bool moving)
            {
                auto fx = makeEffect (c.t); fx->prepare (48000.0); fx->setEnhanced (enhanced);
                FxSlot slot; initFxSlot (slot, c.t);
                float p[kFxParams]; std::copy (slot.p, slot.p + kFxParams, p);
                if (c.other0 >= 0.0f) p[0] = c.other0;   // (a delay: a short TIME, so the echoes come inside the render)
                if (c.t == FxType::Compressor) { p[0] = 0.83f; p[1] = 0.8f; }   // (THRESH at the tone's level, -8 dB: it sits in the knee)
                std::vector<float> out, L (256), R (256);
                double ph = 0;
                for (int b = 0; b < 188; ++b)
                {
                    p[c.idx] = moving ? ((b % 2) ? 0.85f : 0.15f) : 0.5f;
                    for (int k = 0; k < 256; ++k) { L[(size_t) k] = 0.4f * (float) std::sin (ph); R[(size_t) k] = L[(size_t) k]; ph += 2.0 * 3.141592653589793 * 110.0 / 48000.0; }
                    fx->process (L.data(), R.data(), 256, p, 120.0);
                    out.insert (out.end(), L.begin(), L.end());
                }
                return out;
            };
            const auto offM = render (false, true), onM = render (true, true), offS = render (false, false), onS = render (true, false);
            bool fin = true; for (float v : onM) fin = fin && std::isfinite (v);
            const double ratio = hfEnergy (onM, 48000.0) / std::max (1e-30, hfEnergy (offM, 48000.0));
            const bool wear = c.idx == 8;
            std::printf ("%s: stepping each block - on %s off, energy above ~6 kHz on %.3f x off; still - on and off identical %s\n", c.name,
                         onM == offM ? "identical to" : "differs from", ratio, onS == offS ? "yes" : "NO");
            CHECK (fin && onS == offS);
            CHECK (wear ? onM == offM : (onM != offM && ratio < 1.0));
        }
    }
}

// ---- (Test Build 6, WP8) device modulation as views of the song's modulators (engine/DeviceMods.h), BYPASS, the graph's shared
// LFO wave and ENV preview, the GATE's step for its editor
static double lfoHzForTest (float v) { return 0.02 * std::pow (1000.0, (double) v); }   // (Modulation.cpp freeHz: 0.02 .. 20 Hz)
static void testDeviceMods()
{
    std::printf ("\n== modulation: device panels, BYPASS, graphs (Test Build 6, WP8)\n");
    auto ms = std::make_unique<ModSettings>();
    FxSlot filter; initFxSlot (filter, FxType::Filter);
    FxSlot plug; plug.type = FxType::Plugin;
    const int ins = instrumentSlot (0, 0), trk = trackSlot (2, 1), ret = returnSlot (0, 0);
    // which tabs: none for an empty slot or a plug-in; ENV only where notes reach (an instrument's or a track's inserts)
    CHECK (deviceTabs (FxSlot {}, trk).empty() && deviceTabs (plug, trk).empty());
    CHECK (deviceTabs (filter, ins).size() == 6 && deviceTabs (filter, trk).size() == 6 && deviceTabs (filter, ret).size() == 4);
    const auto targets = deviceTargets (FxType::Filter);
    CHECK (! targets.empty());
    FxSlot trem; initFxSlot (trem, FxType::Tremolo);
    const auto tt = deviceTargets (FxType::Tremolo);
    CHECK (std::find (tt.begin(), tt.end(), kGateMode) == tt.end() && std::find (tt.begin(), tt.end(), kGatePatA) == tt.end());   // (the GATE's mode and steps: never)
    // adding: the first free modulator, its tab's source, one route to the control; a track's insert follows that track's notes
    ms->mod[0].source = ModSource::Random;   // (in use elsewhere: never taken)
    const int a = addDeviceModulator (*ms, filter, trk, DeviceTab::Lfo1, targets[0], 0.4f, -1, "TRACK 3 FILTER: X");
    CHECK (a == 1 && ms->mod[1].source == ModSource::Lfo && ms->mod[1].routes() == 1 && ms->mod[1].route[0].target == trk && ms->mod[1].route[0].param == targets[0]);
    CHECK (modNotesFrom (ms->mod[1]) == 2 && ms->mod[0].source == ModSource::Random && ms->mod[0].routes() == 0);
    CHECK (deviceModulator (*ms, trk, DeviceTab::Lfo1) == 1 && deviceModulator (*ms, trk, DeviceTab::Lfo2) == -1);
    // LFO 2 after LFO 1; the same tab twice: refused; ENV not on a return
    CHECK (addDeviceModulator (*ms, filter, trk, DeviceTab::Lfo1, targets[0], 0.4f, -1, "X") == -1);
    CHECK (addDeviceModulator (*ms, filter, ret, DeviceTab::Lfo2, targets[0], 0.4f, -1, "X") == -1);   // (no LFO 1 there)
    CHECK (addDeviceModulator (*ms, filter, ret, DeviceTab::Env1, targets[0], 0.4f, -1, "X") == -1);
    const int b = addDeviceModulator (*ms, filter, trk, DeviceTab::Lfo2, targets.back(), -0.3f, -1, "X");
    CHECK (b == 2 && deviceModulator (*ms, trk, DeviceTab::Lfo2) == 2);
    const int e = addDeviceModulator (*ms, filter, ins, DeviceTab::Env1, targets[0], 0.5f, -1, "X");
    CHECK (e == 3 && ms->mod[3].source == ModSource::Env && modNotesFrom (ms->mod[3]) == -1);   // (an instrument's: any track)
    // an MSEG counts as an ENV tab's; a RANDOM routed here is "on the MODULATION page"
    ms->mod[3].source = ModSource::Mseg;
    CHECK (deviceModulator (*ms, ins, DeviceTab::Env1) == 3);
    ms->mod[0].route[0] = { trk, targets[0], 0.2f, 0.5f, "R" };
    CHECK (deviceOthers (*ms, trk) == 1);
    // routes: one per control, at most 8
    CHECK (addDeviceRoute (ms->mod[1], trk, targets[0], 0.5f, "X") == -2);
    // removing from this device: a modulator still moving something else is kept (only this device's routes go)
    ms->mod[1].route[1] = { kModStripBase + 4, 0, -0.5f, 0.5f, "TRACK 5: VOLUME" };
    const auto otherRoute = ms->mod[1].route[1];
    CHECK (! removeDeviceModulator (*ms, 1, trk) && ms->mod[1].on() && ms->mod[1].routes() == 1 && ms->mod[1].route[0] == otherRoute);
    CHECK (deviceModulator (*ms, trk, DeviceTab::Lfo1) == 2);   // (the next LFO moving it is LFO 1 now)
    CHECK (removeDeviceModulator (*ms, 2, trk) && ! ms->mod[2].on() && ms->mod[2].routes() == 0 && ms->firstFree() == 2);
    // full: nothing added, nothing changed
    for (int m = 0; m < kMods; ++m) if (! ms->mod[m].on() && ms->mod[m].routes() == 0) initModulator (ms->mod[m], ModSource::Macro);
    const auto before = *ms;
    CHECK (ms->firstFree() < 0 && addDeviceModulator (*ms, filter, ret, DeviceTab::Follower, targets[0], 0.5f, -1, "X") == -1 && *ms == before);

    // BYPASS: it puts out nothing and moves nothing; its settings and routes are kept; switched on, it moves again
    {
        auto bs = std::make_unique<ModSettings>();
        initModulator (bs->mod[5], ModSource::Macro); bs->mod[5].p[0] = 0.8f;
        bs->mod[5].route[0] = { 4, 2, 0.5f, 0.5f, "B" };
        bs->mod[5].x.bypass = true;
        CHECK (bs->usesV41() && bs->mod[5].x.any());   // (saved in v41's extension record: flags bit 3)
        auto me = std::make_unique<ModEngine>(); me->prepare (48000);
        me->run (*bs, 64, 120);
        CHECK (me->output (5) == 0.0f && me->slotOffset[4][2] == 0.0f && ! me->slotModded[4]);
        bs->mod[5].x.bypass = false;
        me->run (*bs, 64, 120);
        CHECK (me->output (5) == 0.8f && std::abs (me->slotOffset[4][2] - 0.4f) < 1e-6f);
    }
    // the graph's LFO wave is the engine's: a free LFO from its trigger, one sample a block, against modLfoWave / modLfoFinish
    {
        auto ls = std::make_unique<ModSettings>();
        auto& l = ls->mod[0];
        initModulator (l, ModSource::Lfo);
        l.p[2] = 0.0f; l.p[3] = 1.0f; l.p[1] = 0.5f; l.p[4] = 0.25f;   // (free, RETRIG, PHASE 90 degrees)
        l.x.unipolar = true; l.x.offset = 0.1f;
        double worst = 0.0;
        for (int shape = 0; shape < 5; ++shape)
        {
            l.p[0] = shape / 5.0f;
            auto me = std::make_unique<ModEngine>(); me->prepare (1000);
            me->noteOn (0, 60, 1.0f);
            double ph = 0.0;
            for (int k = 0; k < 400; ++k)
            {
                me->run (*ls, 1, 120);
                // the engine's phase: 0 at the note's block, then + Hz x 1 ms a block
                double p2 = ph + l.p[4]; p2 -= std::floor (p2);
                const float want = modLfoFinish (l.x, modLfoWave (l, p2, 0.5f), 1.0f);
                worst = std::max (worst, (double) std::abs (want - me->output (0)));
                ph += lfoHzForTest (l.p[1]) * 0.001; if (ph >= 1.0) ph -= std::floor (ph);
            }
        }
        CHECK (worst < 1e-4);
        std::printf ("the graph's LFO wave against the engine (5 shapes, UNIPOLAR, OFFSET, PHASE): largest difference %.2e\n", worst);
    }
    // the ENV preview (what its graph draws) is ModEngine's own run: up to 1 over ATTACK, down to SUSTAIN over DECAY, held,
    // then down after the note; a note shorter than the attack: the attack finishes (to 1), then the release (documented)
    {
        Modulator en; initModulator (en, ModSource::Env);
        en.p[0] = 0.5f; en.p[1] = 0.5f; en.p[2] = 0.5f; en.p[3] = 0.5f;
        const double att = modEnvSeconds (en.p[0]), dec = modEnvSeconds (en.p[1]), rel = modEnvSeconds (en.p[3]);
        const double gate = att + dec + 0.5, total = gate + rel * 1.1;
        const auto pv = modPreview (en, total, 2001, gate, 120);
        auto at = [&] (double t) { return pv[(size_t) std::lround (t / total * 2000.0)]; };
        const float peak = *std::max_element (pv.begin(), pv.end());
        CHECK (pv.size() == 2001 && peak > 0.99f && std::abs (at (att + dec + 0.25) - 0.5f) < 0.01f && at (total) < 0.01f);
        const auto shortNote = modPreview (en, att * 3.0, 3001, att * 0.25, 120);
        const float shortPeak = *std::max_element (shortNote.begin(), shortNote.end());
        const size_t peakAt = (size_t) (std::max_element (shortNote.begin(), shortNote.end()) - shortNote.begin());
        CHECK (shortPeak > 0.99f && std::abs ((double) peakAt / 3000.0 * att * 3.0 - att) < att * 0.02);
        std::printf ("ENV preview: peak %.3f, sustain %.3f, end %.4f; a note a quarter of the attack long still peaks at %.3f (at the attack's end)\n",
                     (double) peak, (double) at (att + dec + 0.25), (double) at (total), (double) shortPeak);
    }
    // the GATE's step for its editor: -1 with the GATE off; the step it is on with it on (display only)
    {
        auto fx = makeEffect (FxType::Tremolo);
        fx->prepare (48000);
        FxSlot t; initFxSlot (t, FxType::Tremolo);
        std::vector<float> L (256, 0.5f), R (256, 0.5f);
        fx->setTransport (0.0, true, false);
        fx->process (L.data(), R.data(), 256, t.p, 120);
        CHECK (fx->position() == -1);
        t.p[kGateMode] = 1.0f / 3.0f;   // LOOP
        int seen = 0, last = -2; bool inRange = true;
        for (int blk = 0; blk < 4000; ++blk)   // (21 s at 120 BPM: the default RATE's steps go by several times)
        {
            fx->setTransport (blk * 256.0 / 48000.0 * 2.0, true, false);
            fx->process (L.data(), R.data(), 256, t.p, 120);
            const int p = fx->position();
            inRange &= p >= 0 && p < gateStepCount (t.p);
            if (p != last) { ++seen; last = p; }

        }
        CHECK (inRange && seen > 4);
        std::printf ("the GATE's step for its editor: -1 off; LOOP, 21 s: always a step (0 .. %d), %d changes\n", gateStepCount (t.p) - 1, seen);
    }
}

// ---- (Test Build 6, D8: 32 modulators, owner, 13 Dec 2026) the product's capacity: 32 modulators x 8 routes = 256, every one
// usable at once, several on one control, at the supported rates and buffers, deterministic and without the audio thread
// allocating (the same engine source the capacity study measured at 32: Tests/ModCapacityStudy.cpp, PRV_MOD_CAPACITY 32)
static void testModCapacity32()
{
    std::printf ("\n== modulation: 32 modulators, 256 routes (Test Build 6, D8)\n");
    static_assert (kMods == 32 && kModsLegacy == 16 && kMods * kModRoutes == 256, "D8: 32 modulators of 8 routes");
    auto ms = std::make_unique<ModSettings>();
    CHECK (ms->used() == 0 && ms->firstFree() == 0 && ! ms->usesBeyondLegacy());
    // slots 1, 16, 17, 31 and 32: each holds its own modulator and is told apart from the rest
    for (int i : { 0, 15, 16, 30, 31 })
    {
        initModulator (ms->mod[i], ModSource::Macro);
        ms->mod[i].p[0] = 0.1f + 0.02f * (float) i;
        ms->mod[i].route[0] = { 5, 3, 1.0f, 0.5f, "SLOT" };
    }
    CHECK (ms->used() == 5 && ms->firstFree() == 1 && ms->usesBeyondLegacy() && ms->usesV41());
    {
        auto me = std::make_unique<ModEngine>(); me->prepare (48000);
        me->run (*ms, 64, 120);
        bool each = true;
        for (int i = 0; i < kMods; ++i)
        {
            const bool on = i == 0 || i == 15 || i == 16 || i == 30 || i == 31;
            each &= on ? me->output (i) == ms->mod[i].p[0] : me->output (i) == 0.0f;
        }
        CHECK (each);
        // several routes on one control: their amounts add (5 macros, amount 1 each, on slot 5's parameter 3)
        float want = 0.0f; for (int i : { 0, 15, 16, 30, 31 }) want += ms->mod[i].p[0];
        CHECK (std::abs (me->slotOffset[5][3] - want) < 1e-6f && me->slotModded[5]);
        // the MACRO of modulator 32 turned by V / J (and back to its knob)
        me->setMacro (31, 0.9f); me->run (*ms, 64, 120); CHECK (me->output (31) == 0.9f);
        me->setMacro (31, -1.0f); me->run (*ms, 64, 120); CHECK (me->output (31) == ms->mod[31].p[0]);
        me->setMacro (kMods, 0.5f);   // (past the last: ignored, nothing written out of bounds)
    }
    // all 32 on, all 256 routes assigned (to effect parameters, plug-in-sized parameters and the tracks' strips), every kind of
    // source; at 44.1 / 48 / 96 / 192 kHz and 32 .. 2048 samples: finite, in range, the same twice, no allocation
    const ModSource kinds[] = { ModSource::Lfo, ModSource::Stepper, ModSource::Random, ModSource::Follower, ModSource::Env, ModSource::Mseg, ModSource::Key, ModSource::Velocity, ModSource::Macro };
    for (int m = 0; m < kMods; ++m)
    {
        auto& md = ms->mod[m];
        initModulator (md, kinds[m % 9]);
        if (md.source == ModSource::Lfo && m % 2 == 0) { modDefaultShape (md.x, ModSource::Lfo); md.x.drawn = true; md.x.fade = 0.3f; }
        if (md.source == ModSource::Stepper) { md.x.stepCount = 32; md.x.swing = 0.25f; }
        for (int r = 0; r < kModRoutes; ++r)
            md.route[r] = r < 6 ? ModRoute { (m * 3 + r) % 16, r % kFxParams, 0.05f, 0.5f, "R" } : ModRoute { kModStripBase + (m + r) % kMixTracks, r % kModStripParams, -0.05f, 0.5f, "S" };
    }
    int routes = 0; for (const auto& md : ms->mod) routes += md.routes();
    CHECK (ms->used() == kMods && ms->firstFree() < 0 && routes == 256);
    std::printf ("all %d on, %d routes: firstFree %d (none free)\n", ms->used(), routes, ms->firstFree());
    const double rates[] = { 44100, 48000, 96000, 192000 };
    const int blocks[] = { 32, 64, 128, 256, 512, 1024, 2048 };
    bool ok = true, same = true, kept = true;
    for (double sr : rates)
        for (int n : blocks)
        {
            auto once = [&] (std::vector<float>& o)
            {
                auto e = std::make_unique<ModEngine>(); e->prepare (sr);
                const auto cap = e->pluginSets.capacity();
                std::vector<float> sig ((size_t) n);
                const int count = (int) std::ceil (sr * 0.5 / n);   // half a second
                for (int b = 0; b < count; ++b)
                {
                    if (b % 11 == 0) e->noteOn (b % 4, 36 + b % 24, 0.8f);
                    if (b % 11 == 6) e->noteOff (b % 4);
                    for (int t = 0; t < 4; ++t) { for (int i = 0; i < n; ++i) sig[(size_t) i] = (float) std::sin (0.01 * (i + b * n) * (t + 1)); e->listen (t, sig.data(), sig.data(), n); }
                    e->setTransport (b * (double) n / sr * 2.0, true);
                    e->run (*ms, n, 140);
                    kept &= e->pluginSets.capacity() == cap;
                    for (int m = 0; m < kMods; ++m) o.push_back (e->output (m));
                    for (int sl = 0; sl < 16; ++sl) for (int pr = 0; pr < kFxParams; ++pr) o.push_back (e->slotOffset[sl][pr]);
                }
            };
            std::vector<float> a, b; once (a); once (b);
            same &= a == b;
            for (size_t i = 0; i < a.size(); ++i) ok &= std::isfinite (a[i]) && (i % (kMods + 16 * kFxParams) >= (size_t) kMods || (a[i] >= -1.0f && a[i] <= 1.0f));
        }
    CHECK (ok && same && kept);
    std::printf ("4 rates x 7 buffers at full capacity: finite and in range %s, deterministic %s, no allocation %s\n", ok ? "yes" : "NO", same ? "yes" : "NO", kept ? "yes" : "NO");
    // the settings the capacity study measured at 32
    std::printf ("MODULATION %.1f KB, the mixer's settings %.1f KB, ModEngine %.1f KB\n", sizeof (ModSettings) / 1000.0, sizeof (MixerSettings) / 1000.0, sizeof (ModEngine) / 1000.0);
    // a full set never takes a modulator over: the duck helper (the one place that picks a slot by itself) finds none free
    auto mx = std::make_unique<MixerSettings>();
    mx->mods = *ms;
    const auto before = mx->mods;
    CHECK (mx->setUpDuck (0, 0x6u, 0.5f, 100.0f) == -1 && mx->mods == before);
    // freeing one (CLEAR) makes exactly that one the free one, and the rest stay as they were
    mx->mods.mod[20] = Modulator {};
    CHECK (mx->mods.firstFree() == 20 && mx->mods.used() == kMods - 1);
    const int got = mx->setUpDuck (0, 0x6u, 0.5f, 100.0f);
    bool rest = true; for (int m = 0; m < kMods; ++m) if (m != 20) rest &= mx->mods.mod[m] == before.mod[m];
    CHECK (got == 20 && rest);
}

// ---- MODULATION
static void testModulation()
{
    std::printf ("\n== modulation\n");
    ModSettings ms;
    ModEngine me; me.prepare (48000);
    // an LFO, sine, synced to 1/4: locked to the song position
    initModulator (ms.mod[0], ModSource::Lfo);
    CHECK (modParamText (ModSource::Lfo, 1, ms.mod[0].p) == "1/4" && modParamText (ModSource::Lfo, 0, ms.mod[0].p) == "SINE");
    ms.mod[0].route[0] = { 0, 1, 0.5f, 0.5f, "TRACK 1 FILTER: CUTOFF" };
    me.setTransport (0.25, true); me.run (ms, 480, 120);
    const float top = me.output (0);
    me.setTransport (0.75, true); me.run (ms, 480, 120);
    const float bottom = me.output (0);
    std::printf ("LFO 1/4 at beat 0.25: %.3f, at 0.75: %.3f; cutoff offset %.3f\n", top, bottom, me.slotOffset[0][1]);
    CHECK (std::abs (top - 1.0f) < 0.01f && std::abs (bottom + 1.0f) < 0.01f && me.slotModded[0] && std::abs (me.slotOffset[0][1] + 0.5f) < 0.01f);
    // free-running, with RETRIG from track 2's notes
    ms.mod[0].p[2] = 0; ms.mod[0].p[3] = 1; ms.mod[0].p[5] = 2.0f / (float) kMixTracks;   // NOTES FROM TRACK 2
    CHECK (modNotesFrom (ms.mod[0]) == 1 && modParamText (ModSource::Lfo, 5, ms.mod[0].p) == "TRACK 2");
    me.setTransport (0, false);
    for (int k = 0; k < 10; ++k) me.run (ms, 480, 120);
    me.noteOn (1, 37, 1.0f); me.run (ms, 1, 120);
    CHECK (std::abs (me.output (0)) < 0.01f);   // back to the start of the sine
    // shapes
    for (int sh = 0; sh < 6; ++sh)
    {
        ms.mod[0].p[0] = sh / 5.0f;
        double lo = 9, hi = -9;
        for (int k = 0; k < 400; ++k) { me.run (ms, 480, 120); lo = std::min (lo, (double) me.output (0)); hi = std::max (hi, (double) me.output (0)); }
        std::printf ("  %s: %.2f .. %.2f\n", modParamText (ModSource::Lfo, 0, ms.mod[0].p).c_str(), lo, hi);
        CHECK (lo < -0.4 && hi > 0.4 && lo >= -1.0001 && hi <= 1.0001);
    }

    // a FOLLOWER on track 1 ducking track 2's VOLUME
    ModSettings duck;
    initModulator (duck.mod[3], ModSource::Follower);
    duck.mod[3].p[3] = 0.0f;   // no extra gain
    duck.mod[3].route[0] = { kModStripBase + 1, 0, -1.0f, 0.5f, "TRACK 2: VOLUME" };
    std::vector<float> loud (480, 0.9f), quiet (480, 0.0f);
    me.listen (0, loud.data(), loud.data(), 480);
    for (int k = 0; k < 20; ++k) me.run (duck, 480, 120);
    const float ducked = me.stripMul[1][0];
    me.listen (0, quiet.data(), quiet.data(), 480);
    for (int k = 0; k < 200; ++k) me.run (duck, 480, 120);
    std::printf ("FOLLOWER ducking: track 2 volume x%.2f while track 1 plays, x%.2f after\n", ducked, me.stripMul[1][0]);
    CHECK (ducked < 0.2f && me.stripMul[1][0] > 0.95f && me.stripMul[0][0] == 1.0f);

    // a STEPPER: 4 steps of 1/16 at the song position
    ModSettings st;
    initModulator (st.mod[1], ModSource::Stepper);
    st.mod[1].p[1] = 3.0f / 15.0f;   // 4 steps
    const float vals[4] = { 0.1f, 0.9f, 0.4f, 0.7f };
    for (int i = 0; i < 4; ++i) st.mod[1].steps[i] = vals[i];
    CHECK (modParamText (ModSource::Stepper, 0, st.mod[1].p) == "1/16" && modParamText (ModSource::Stepper, 1, st.mod[1].p) == "4");
    bool stepsOk = true;
    for (int q = 0; q < 8; ++q) { me.setTransport (q * 0.25 + 0.1, true); me.run (st, 480, 120); stepsOk &= std::abs (me.output (1) - vals[q % 4]) < 1e-5f; }
    CHECK (stepsOk);
    // RANDOM: a new value each 1/4, the same within it
    ModSettings rn;
    initModulator (rn.mod[2], ModSource::Random);
    me.setTransport (0.1, true); me.run (rn, 480, 120); const float r1 = me.output (2);
    me.setTransport (0.6, true); me.run (rn, 480, 120); const float r2 = me.output (2);
    me.setTransport (1.1, true); me.run (rn, 480, 120); const float r3 = me.output (2);
    std::printf ("RANDOM 1/4: %.3f %.3f %.3f\n", r1, r2, r3);
    CHECK (r1 == r2 && r3 != r2 && r3 >= -1 && r3 <= 1);
    // KEY and VELOCITY from the notes; a MACRO, and V / J taking it over
    ModSettings kv;
    initModulator (kv.mod[4], ModSource::Key); initModulator (kv.mod[5], ModSource::Velocity); initModulator (kv.mod[6], ModSource::Macro);
    kv.mod[4].p[0] = 0; kv.mod[4].p[1] = 1;   // the whole keyboard
    me.noteOn (3, kNoteMax, 0.25f); me.run (kv, 480, 120);
    CHECK (std::abs (me.output (4) - 1.0f) < 1e-5f && std::abs (me.output (5) - 0.25f) < 1e-5f && std::abs (me.output (6) - 0.5f) < 1e-5f);
    me.setMacro (6, 0.9f); me.run (kv, 480, 120);
    CHECK (std::abs (me.output (6) - 0.9f) < 1e-5f);
    me.setMacro (6, -1); me.run (kv, 480, 120);
    CHECK (std::abs (me.output (6) - 0.5f) < 1e-5f);
    // one MACRO, many targets (each its own amount), a plug-in's parameter from where it was
    kv.mod[6].p[0] = 1.0f;
    kv.mod[6].route[0] = { trackSlot (0, 0), 0, 0.3f, 0.5f, "A" };
    kv.mod[6].route[1] = { trackSlot (0, 0), 3, -0.5f, 0.5f, "B" };
    kv.mod[6].route[2] = { masterSlot (1), 7, 0.25f, 0.4f, "PLUG" };
    me.run (kv, 480, 120);
    bool plug = false; for (auto& ps : me.pluginSets) plug |= ps.slot == masterSlot (1) && ps.param == 7 && std::abs (ps.value - 0.65f) < 1e-5f;
    CHECK (std::abs (me.slotOffset[trackSlot (0, 0)][0] - 0.3f) < 1e-5f && std::abs (me.slotOffset[trackSlot (0, 0)][3] + 0.5f) < 1e-5f && plug);

    // in the mixer: a FOLLOWER on track 1 ducks track 2 (sidechain), smoothly
    {
        MixerSettings m;
        initModulator (m.mods.mod[0], ModSource::Follower);
        m.mods.mod[0].p[1] = 0; m.mods.mod[0].p[3] = 0;
        m.mods.mod[0].route[0] = { kModStripBase + 1, 0, -1.0f, 0.5f, "TRACK 2: VOLUME" };
        CHECK (! m.isFlat());
        MixerEngine mx; mx.prepare (48000);
        std::vector<float> a ((size_t) 512), b ((size_t) 512), c ((size_t) 512), d ((size_t) 512), oL (512), oR (512);
        double withKick = 0, without = 0, maxStep = 0; float prev = 0;
        for (int blk = 0; blk < 200; ++blk)
        {
            const bool kick = (blk / 25) % 2 == 0;
            for (int i = 0; i < 512; ++i)
            {
                a[(size_t) i] = c[(size_t) i] = kick ? 0.8f : 0.0f;
                b[(size_t) i] = d[(size_t) i] = 0.5f * (float) std::sin (2 * 3.14159265358979 * 200 * (blk * 512 + i) / 48000.0);
            }
            float* tl[2] = { a.data(), b.data() }; float* tr[2] = { c.data(), d.data() };
            mx.process (m, tl, tr, 2, nullptr, nullptr, oL.data(), oR.data(), 512, 120);
            double e = 0; for (int i = 0; i < 512; ++i) e += b[(size_t) i] * b[(size_t) i];
            if (blk % 25 > 5) (kick ? withKick : without) += e;
            for (int i = 0; i < 512; ++i) { maxStep = std::max (maxStep, (double) std::abs (b[(size_t) i] - prev)); prev = b[(size_t) i]; }
        }
        std::printf ("mixer sidechain: track 2 energy %.2f with track 1 playing, %.2f without; biggest step %.4f\n", withKick, without, maxStep);
        CHECK (withKick < 0.1 * without && maxStep < 0.05);   // (an 0.8 kick, no extra GAIN: down to 20%)
        // and an LFO moving a built-in effect's control: the effect gets the moved value, the song keeps its own
        MixerSettings m2;
        initFxSlot (m2.ch[0].inserts[0], FxType::Filter);
        m2.ch[0].inserts[0].p[1] = 0.5f;
        initModulator (m2.mods.mod[2], ModSource::Macro);
        m2.mods.mod[2].p[0] = 1.0f;
        m2.mods.mod[2].route[0] = { trackSlot (0, 0), 1, -0.4f, 0.5f, "CUTOFF" };
        MixerEngine mx2; mx2.prepare (48000); mx2.syncEffectsNow (m2);
        std::vector<float> n1 (512), n2 (512);
        std::mt19937 g (3); std::uniform_real_distribution<float> u (-0.5f, 0.5f);
        double hiE = 0;
        for (int blk = 0; blk < 40; ++blk)
        {
            for (int i = 0; i < 512; ++i) n1[(size_t) i] = n2[(size_t) i] = u (g);
            float* tl[1] = { n1.data() }; float* tr[1] = { n2.data() };
            mx2.process (m2, tl, tr, 1, nullptr, nullptr, oL.data(), oR.data(), 512, 120);
            if (blk > 20) for (int i = 1; i < 512; ++i) { const double dd = n1[(size_t) i] - n1[(size_t) i - 1]; hiE += dd * dd; }
        }
        MixerSettings m3 = m2; m3.mods = ModSettings {};
        MixerEngine mx3; mx3.prepare (48000); mx3.syncEffectsNow (m3);
        std::mt19937 g2 (3);
        double hiE3 = 0;
        for (int blk = 0; blk < 40; ++blk)
        {
            for (int i = 0; i < 512; ++i) n1[(size_t) i] = n2[(size_t) i] = u (g2);
            float* tl[1] = { n1.data() }; float* tr[1] = { n2.data() };
            mx3.process (m3, tl, tr, 1, nullptr, nullptr, oL.data(), oR.data(), 512, 120);
            if (blk > 20) for (int i = 1; i < 512; ++i) { const double dd = n1[(size_t) i] - n1[(size_t) i - 1]; hiE3 += dd * dd; }
        }
        std::printf ("MACRO -40%% on a filter's cutoff: highs %.2f vs %.2f unmodulated\n", hiE, hiE3);
        CHECK (hiE < 0.3 * hiE3 && m2.ch[0].inserts[0].p[1] == 0.5f);
    }
    // the player passes notes (VELOCITY) and the song position (a synced LFO moves)
    {
        auto sHeap = std::make_unique<Song> (makeSong()); Song& s = *sHeap;
        initModulator (s.mixer.mods.mod[0], ModSource::Velocity);
        s.mixer.mods.mod[0].route[0] = { kModStripBase, 0, 0.5f, 0.5f, "TRACK 1: VOLUME" };
        initModulator (s.mixer.mods.mod[1], ModSource::Lfo);
        s.mixer.mods.mod[1].route[0] = { kModStripBase + 1, 0, 0.5f, 0.5f, "TRACK 2: VOLUME" };
        auto pHeap = std::make_unique<Player>(); Player& p = *pHeap; p.setSampleRate (48000); p.setSong (&s);
        p.mixer().syncEffectsNow (s.mixer);
        p.playSong();
        std::vector<float> L (4800), R (4800);
        float lo = 9, hi = -9;
        for (int k = 0; k < 20; ++k) { p.render (L.data(), R.data(), 4800); lo = std::min (lo, p.mixer().mods.output (1)); hi = std::max (hi, p.mixer().mods.output (1)); }
        std::printf ("player: velocity %.2f, synced LFO %.2f .. %.2f\n", p.mixer().mods.output (0), lo, hi);
        CHECK (p.mixer().mods.output (0) > 0.0f && hi - lo > 1.0f);
    }
}

// ---- graphical AUTOMATION (envelopes in the blocks)
static void testEnvelopes()
{
    std::printf ("\n== automation envelopes\n");
    AutoLane l; l.target = kModStripBase; l.param = 0;
    l.points = { { 0, 0.0f, 0 }, { 8, 1.0f, 0 }, { 16, 0.5f, 0 } };
    l.shape = AutoShape::Lines;
    CHECK (std::abs (l.valueAt (4) - 0.5f) < 1e-5f && std::abs (l.valueAt (12) - 0.75f) < 1e-5f && l.valueAt (-1) == 0.0f && l.valueAt (40) == 0.5f);
    l.shape = AutoShape::Points;
    CHECK (l.valueAt (7.9) == 0.0f && l.valueAt (8) == 1.0f && l.valueAt (15) == 1.0f);
    l.shape = AutoShape::Curves; l.points[0].curve = 1.0f;
    const float bent = l.valueAt (4);
    l.points[0].curve = -1.0f;
    const float other = l.valueAt (4);
    std::printf ("curves at the middle: %.3f (bent up) %.3f (bent down), straight 0.5\n", bent, other);
    CHECK (bent > 0.6f && other < 0.4f);
    // DOUBLE / HALVE take the envelopes along
    {
        Block b; b.lines = 16;
        AutoLane a; a.target = 3; a.param = 1; a.points = { { 0, 0.1f, 0 }, { 10, 0.9f, 0 } };
        b.lanes.push_back (a);
        CHECK (doubleBlockLength (b) && b.lanes[0].points.size() == 4 && b.lanes[0].points[2].pos == 16.0f && b.lanes[0].points[3].pos == 26.0f);
        bool diff = false;
        CHECK (halveBlockLength (b, diff) && b.lanes[0].points.size() == 2);
        CHECK (b.lane (3, 1) != nullptr && b.lane (3, 2) == nullptr);
    }
    // playing: every track's VOLUME fades out over the block
    {
        auto sHeap = std::make_unique<Song> (makeSong()); Song& s = *sHeap;
        s.sequence = { 0 };
        for (int t = 0; t < s.numTracks; ++t)
        {
            AutoLane v; v.target = kModStripBase + t; v.param = 0; v.name = "VOLUME";
            v.points = { { 0, faderDbToPos (0), 0 }, { 32, 0.0f, 0 } };
            s.blocks[0].lanes.push_back (v);
        }
        CHECK (s.mixer.isFlat());   // (the mixer itself is untouched: the envelopes switch its path on)
        auto pHeap = std::make_unique<Player>(); Player& p = *pHeap; p.setSampleRate (48000); p.setSong (&s);
        p.playBlock (0);
        const int lineLen = (int) (48000 * 2.5 / 125 * 6);   // 6 ticks a line at 125
        std::vector<float> L ((size_t) lineLen * 40), R (L.size());
        double early = 0, late = 0, posMid = -1;
        for (int k = 0; k < 40; ++k)
        {
            p.render (L.data() + (size_t) k * lineLen, R.data() + (size_t) k * lineLen, lineLen);
            if (k == 15) posMid = p.uiEnvPos.load();
        }
        early = rmsOf (L, lineLen * 1, lineLen * 6);
        late = rmsOf (L, lineLen * 28, lineLen * 31);
        const double after = rmsOf (L, lineLen * 34, lineLen * 39);
        std::printf ("envelope fade: rms %.4f early, %.4f near the end, %.4f after (silent); position at line 16: %.2f\n", early, late, after, posMid);
        CHECK (early > 0.02 && late < 0.25 * early && after < 0.01 * early + 1e-6 && posMid > 15.0 && posMid < 16.5);
        p.stop();
        p.render (L.data(), R.data(), 512);
        CHECK (p.uiEnvBlock.load() == -1);
        // (Test Build 4, PF-025) the same envelopes BYPASSED: kept, not played - the tracks stay at their own level to the end
        for (auto& v : s.blocks[0].lanes) v.bypass = true;
        auto qHeap = std::make_unique<Player>(); Player& q = *qHeap; q.setSampleRate (48000); q.setSong (&s);
        q.playBlock (0);
        std::vector<float> L2 (L.size()), R2 (L.size());
        for (int k = 0; k < 40; ++k) q.render (L2.data() + (size_t) k * lineLen, R2.data() + (size_t) k * lineLen, lineLen);
        // ... exactly as the song with no envelopes at all plays
        auto noneHeap = std::make_unique<Song> (s); Song& none = *noneHeap; for (auto& b : none.blocks) b.lanes.clear();
        auto nHeap = std::make_unique<Player>(); Player& n = *nHeap; n.setSampleRate (48000); n.setSong (&none);
        n.playBlock (0);
        std::vector<float> L3 (L.size()), R3 (L.size());
        for (int k = 0; k < 40; ++k) n.render (L3.data() + (size_t) k * lineLen, R3.data() + (size_t) k * lineLen, lineLen);
        float diff = 0; for (size_t i = 0; i < L2.size(); ++i) diff = std::max (diff, std::max (std::abs (L2[i] - L3[i]), std::abs (R2[i] - R3[i])));
        const double early2 = rmsOf (L2, lineLen * 1, lineLen * 6);
        std::printf ("bypassed: rms %.4f early; largest difference from the song with no envelopes %.3g\n", early2, (double) diff);
        CHECK (early2 > 0.02 && diff < 1e-6f && s.blocks[0].lanes.size() == (size_t) s.numTracks && s.blocks[0].lanes[0].points.size() == 2);
    }
}

// ---- following a MIDI clock
#include "engine/ClockSync.h"
#include "engine/DrumSynth.h"
#include "engine/MegaFilter.h"
static void testClockSync()
{
    std::printf ("\n== midi clock\n");
    ClockFollower f;
    std::mt19937 g (5); std::uniform_real_distribution<double> jit (-0.001, 0.001);
    double t = 10.0;
    const double gap = 60.0 / (122.0 * 24.0);
    for (int i = 0; i < 24 * 8; ++i) { f.tick (t + jit (g)); t += gap; }
    std::printf ("clock at 122 BPM (1 ms jitter): %.2f BPM, locked %d\n", f.bpm(), (int) f.locked (t));
    CHECK (std::abs (f.bpm() - 122.0) < 0.6 && f.locked (t) && ! f.locked (t + 1.0));
    // a tempo change is followed within a couple of beats
    const double gap2 = 60.0 / (90.0 * 24.0);
    for (int i = 0; i < 24 * 4; ++i) { f.tick (t); t += gap2; }
    std::printf ("then 90 BPM: %.2f\n", f.bpm());
    CHECK (std::abs (f.bpm() - 90.0) < 1.0);
    // a stopped clock starts again cleanly
    t += 2.0;
    f.tick (t);
    CHECK (! f.locked (t));
    // the Player at the clock's tempo: lines last 1/4 beat
    auto sHeap = std::make_unique<Song> (makeSong()); Song& s = *sHeap;
    auto pHeap = std::make_unique<Player>(); Player& p = *pHeap; p.setSampleRate (48000); p.setSong (&s);
    p.setBeatTempo (150.0);
    CHECK (std::abs (p.beatTempo() - 150.0) < 1e-6);
    p.setBeatTempo (0);
    CHECK (std::abs (p.beatTempo() - s.tempo * 6.0 / s.speed) < 1e-6);
    // song position pointers
    int pos = -1, line = -1;
    CHECK (songPositionAt (s, 0, pos, line) && pos == 0 && line == 0);
    CHECK (songPositionAt (s, 70, pos, line) && pos == 1 && line == 6);   // block 0 is 64 lines, block 1 32
    CHECK (! songPositionAt (s, 64 + 32 + 64 + 5, pos, line));
}

// ---- PHRASEs: a note plays a track of another block
static void testPhrases()
{
    std::printf ("\n== phrases\n");
    auto sHeap = std::make_unique<Song> (makeSong()); Song& s = *sHeap;
    s.blocks.resize (3);
    s.blocks[0] = Block {}; s.blocks[0].lines = 16;
    s.blocks[0].at (0, 0) = Cell { 39, 1, 0, 0 };           // D-3 on the phrase instrument
    s.blocks[0].at (9, 0) = Cell { kNoteOff, 0, 0, 0 };
    s.blocks[2] = Block {}; s.blocks[2].lines = 8;
    s.blocks[2].at (0, 1) = Cell { 37, 0, 0, 0 };           // C-3, E-3, G-3 on its track 2
    s.blocks[2].at (2, 1) = Cell { 41, 0, 0, 0 };
    s.blocks[2].at (4, 1) = Cell { 44, 0, 0xC, 0x20 };
    s.sequence = { 0 };
    { Phrase ph; ph.block = 2; ph.track = 1; ph.loop = true; s.instruments[0].phrases = { ph }; s.instruments[0].phrases.reserve (kMaxPhrases); }   // (reserved: P0 stays put)
    auto& P0 = s.instruments[0].phrases[0];
    auto pHeap = std::make_unique<Player>(); Player& p = *pHeap; p.setSampleRate (48000); p.setSong (&s);
    p.playSong (0);
    const int lineLen = (int) std::lround (48000 * 2.5 / s.tempo * s.speed);
    std::vector<float> L ((size_t) lineLen), R (L.size());
    std::vector<int> lines;
    for (int k = 0; k < 12; ++k) { p.render (L.data(), R.data(), lineLen); lines.push_back (p.phraseLine (0)); }
    std::printf ("phrase line after each song line:");
    for (int v : lines) std::printf (" %d", v);
    std::printf ("\n");
    CHECK (lines[0] >= 1 && lines[0] <= 2 && lines[5] >= 6 && lines[7] >= 0 && lines[7] <= 2);   // loops after 8
    CHECK (lines[10] == -1);   // OFF at line 9 ends it
    // RATE x2: twice as fast; not looped: it ends
    P0.lpb = 8; P0.loop = false;
    p.playSong (0);
    std::vector<int> fast;
    for (int k = 0; k < 6; ++k) { p.render (L.data(), R.data(), lineLen); fast.push_back (p.phraseLine (0)); }
    std::printf ("double rate:");
    for (int v : fast) std::printf (" %d", v);
    std::printf ("\n");
    CHECK (fast[1] >= 3 && fast[5] == -1);
    // it makes sound (the sample plays through the phrase)
    P0.lpb = 4; P0.loop = true;
    p.playSong (0);
    std::vector<float> big ((size_t) lineLen * 8), bigR (big.size());
    p.render (big.data(), bigR.data(), (int) big.size());
    CHECK (rmsOf (big, 0, (int) big.size()) > 0.01);

    // ---- v0.52: many phrases, their keys, @xx, speed, the loop's START / END, TRANSPOSE
    std::printf ("\n== phrases: many, keys, @xx, speed, loop range, transpose\n");
    s.blocks.resize (4);
    s.blocks[3] = Block {}; s.blocks[3].lines = 8;
    s.blocks[3].at (0, 0) = Cell { 49, 0, 0, 0 };           // C-4 as written
    Phrase two; two.block = 3; two.track = 0; two.keyLo = 49; two.keyHi = 96; two.transpose = false;
    P0.keyLo = 1; P0.keyHi = 48; P0.loop = false;
    s.instruments[0].phrases.push_back (two);
    CHECK (s.instruments[0].phraseFor (39, -1) == 0 && s.instruments[0].phraseFor (49, -1) == 1);
    CHECK (s.instruments[0].phraseFor (39, 2) == 1 && s.instruments[0].phraseFor (39, 0) == -1 && s.instruments[0].phraseFor (39, 9) == -1);
    auto playFirstLines = [&] (Cell c, int n)
    {
        s.blocks[0].at (0, 0) = c;
        p.playSong (0);
        std::vector<int> idx;
        for (int k = 0; k < n; ++k) { p.render (L.data(), R.data(), lineLen); idx.push_back (p.phraseIndex (0)); }
        return idx;
    };
    // keys: D-3 plays phrase 1, D-4 phrase 2
    CHECK (playFirstLines (Cell { 39, 1, 0, 0 }, 1)[0] == 0);
    CHECK (playFirstLines (Cell { 51, 1, 0, 0 }, 1)[0] == 1);
    // TRANSPOSE off: phrase 2's C-4 plays as C-4, whatever was played
    std::printf ("phrase 2 from D-4 plays note %d (C-4 = 49)\n", p.trackNote (0));
    CHECK (p.trackNote (0) == 49);
    // TRANSPOSE on: phrase 1's C-3 from D-3 plays D-3
    playFirstLines (Cell { 39, 1, 0, 0 }, 1);
    CHECK (p.trackNote (0) == 39);
    // @02 picks phrase 2 for a low note; @00 plays the sample
    CHECK (playFirstLines (Cell { 39, 1, kCmdPhrase, 0x02 }, 1)[0] == 1);
    CHECK (playFirstLines (Cell { 39, 1, kCmdPhrase, 0x00 }, 1)[0] == -1);
    // no phrase holds the note (keys narrowed): the sample plays
    s.instruments[0].phrases[1].keyLo = 60;
    CHECK (playFirstLines (Cell { 51, 1, 0, 0 }, 1)[0] == -1);
    s.instruments[0].phrases[1].keyLo = 49;
    // the loop's START / END: lines 2-4 over and over
    P0.loop = true; P0.loopStart = 2; P0.loopEnd = 4;
    s.blocks[0].at (9, 0) = Cell {};
    s.blocks[0].at (0, 0) = Cell { 39, 1, 0, 0 };
    p.playSong (0);
    std::vector<int> lr;
    for (int k = 0; k < 10; ++k) { p.render (L.data(), R.data(), lineLen); lr.push_back (p.phraseLine (0)); }
    std::printf ("loop 2-4:");
    for (int v : lr) std::printf (" %d", v);
    std::printf ("\n");
    bool inRange = true;
    for (int k = 4; k < 10; ++k) inRange = inRange && lr[(size_t) k] >= 2 && lr[(size_t) k] <= 5;
    CHECK (inRange);
    // speed: 2 lines a beat - half as fast; 16 - four times as fast
    P0.loop = false; P0.loopStart = 0; P0.loopEnd = -1; P0.lpb = 2;
    p.playSong (0);
    std::vector<int> slow;
    for (int k = 0; k < 6; ++k) { p.render (L.data(), R.data(), lineLen); slow.push_back (p.phraseLine (0)); }
    P0.lpb = 16;
    p.playSong (0);
    p.render (L.data(), R.data(), lineLen);
    const int quick = p.phraseLine (0);
    std::printf ("2 a beat after 6 lines: %d; 16 a beat after 1 line: %d\n", slow[5], quick);
    CHECK (slow[5] >= 3 && slow[5] <= 4 && quick >= 4 && quick <= 5);
    // a phrase heard from its editor: runs with the song stopped, and makes sound
    p.stop();
    P0.lpb = 4;
    p.previewPhrase (0, 0, 37);
    std::vector<float> pv ((size_t) lineLen * 3), pvR (pv.size());
    p.render (pv.data(), pvR.data(), (int) pv.size());
    std::printf ("preview: phrase %d at line %d, rms %.4f\n", p.previewPhraseIndex(), p.previewPhraseLine(), rmsOf (pv, 0, (int) pv.size()));
    CHECK (p.previewPhraseIndex() == 0 && p.previewPhraseLine() >= 2 && rmsOf (pv, 0, (int) pv.size()) > 0.005);
    p.stopPhrasePreview();
    CHECK (p.previewPhraseIndex() == -1);
    // ---- CHOP TO PHRASE: 16 equal slices into a new phrase, one hit a line, TRANSPOSE off
    {
        auto cHeap = std::make_unique<Song> (makeSong()); Song& c = *cHeap;
        auto& in = c.instruments[3];
        in = Instrument {}; in.rate = 16574; in.data.assign (16574 * 2, 1000);   // two seconds
        const double lineSec = 2.5 / 125 * 6;                                    // (a bar = 16 lines = 1.92 s: one bar)
        const int k = chopToPhrase (c, 3, 16, lineSec);
        CHECK (k == 0 && in.phrases.size() == 1 && in.numSlices() == 16 && in.sliceKeys && ! in.phrases[0].transpose);
        const auto& pb = c.blocks[(size_t) in.phrases[0].block];
        int notes = 0; bool inOrder = true; int prev = 0;
        for (int l = 0; l < pb.lines; ++l) if (pb.at (l, 0).note > 0) { ++notes; inOrder = inOrder && pb.at (l, 0).note > prev; prev = pb.at (l, 0).note; }
        std::printf ("chop to phrase: %d lines, lpb %d, %d notes\n", pb.lines, in.phrases[0].lpb, notes);
        CHECK (pb.lines == 16 && in.phrases[0].lpb == 4 && notes == 16 && inOrder && pb.at (0, 0).note == 37 && pb.at (15, 0).note == 52);
        // 32 slices: twice the lines a beat, so each has a line
        const int k2 = chopToPhrase (c, 3, 32, lineSec);
        CHECK (k2 == 1 && in.phrases[1].lpb == 8 && c.blocks[(size_t) in.phrases[1].block].lines == 32);
        // it plays: a note on the instrument runs the chopped phrase
        c.blocks[0] = Block {}; c.blocks[0].lines = 16; c.blocks[0].at (0, 0) = Cell { 37, 4, kCmdPhrase, 0x01 }; c.sequence = { 0 };
        auto cpHeap = std::make_unique<Player>(); Player& cp = *cpHeap; cp.setSampleRate (48000); cp.setSong (&c); cp.playSong (0);
        std::vector<float> cl ((size_t) lineLen * 4), cr (cl.size());
        cp.render (cl.data(), cr.data(), (int) cl.size());
        CHECK (cp.phraseIndex (0) == 0 && cp.phraseLine (0) >= 3);
        // no sample: nothing
        CHECK (chopToPhrase (c, 9, 16, lineSec) == -1);
    }
    // @ is named and described
    CHECK (commandChar (kCmdPhrase) == '@' && commandFromChar ('@') == kCmdPhrase && commandName (kCmdPhrase) == "PHRASE");
    CHECK (describeCommand (kCmdPhrase, 0x02).find ("PHRASE 02") != std::string::npos);
}


// ---- SUB: no clicks - legato, tracker-style note-off then note-on, retrigger, poly stealing; glide; the 808 drop
static float maxJump (const std::vector<float>& v, int from = 1)
{
    float m = 0;
    for (size_t i = (size_t) std::max (1, from); i < v.size(); ++i) m = std::max (m, std::abs (v[i] - v[i - 1]));
    return m;
}
static void testSubSynth()
{
    std::printf ("\n== SUB\n");
    const double sr = 48000;
    auto run = [&] (SubSynth& s, int n) { std::vector<float> L ((size_t) n), R ((size_t) n); s.render (L.data(), R.data(), n); return L; };
    auto setMode = [] (SubSynth& s, int mode, float glideMs)
    {
        auto v = builtinDefaults (kSubKey);
        v[sub::Mode] = (float) mode; v[sub::Glide] = glideMs; v[sub::Attack] = 2; v[sub::Release] = 30;
        s.setValues (v);
    };
    // the slope a clean sine of this level can have at most: a click jumps far more than that in one sample
    auto limit = [&] (double hz) { return (float) (0.8 * 0.6 * 6.283 * hz / sr * 1.6 + 0.004); };

    // LEGATO: an overlapping note slides there; the level doesn't dip; no click anywhere
    {
        SubSynth s; s.prepare (sr, 512); setMode (s, sub::Legato, 100);
        std::vector<float> all;
        s.noteOn (36, 100, 0);                       // C2 (65 Hz)
        auto a = run (s, 9600); all.insert (all.end(), a.begin(), a.end());
        const float envBefore = s.levelNow();
        s.noteOn (43, 100, 100); s.noteOff (36, 200);   // G2, overlapping
        auto b = run (s, 2400); all.insert (all.end(), b.begin(), b.end());
        const float mid = s.pitchNow();
        auto c = run (s, 9600); all.insert (all.end(), c.begin(), c.end());
        std::printf ("legato: pitch mid-glide %.2f (36 -> 43), at the end %.2f; level %.3f then %.3f; biggest step %.4f (limit %.4f)\n",
                     mid, s.pitchNow(), envBefore, s.levelNow(), maxJump (all), limit (98));
        CHECK (mid > 36.5f && mid < 42.5f && std::abs (s.pitchNow() - 43.0f) < 0.01f);
        CHECK (std::abs (s.levelNow() - envBefore) < 0.05f);
        CHECK (maxJump (all, 200) < limit (98));
    }
    // the tracker's way: the old note's OFF and the new note at the same moment - still legato, still no click
    {
        SubSynth s; s.prepare (sr, 512); setMode (s, sub::Legato, 60);
        std::vector<float> all;
        s.noteOn (36, 100, 0);
        auto a = run (s, 4800); all.insert (all.end(), a.begin(), a.end());
        const float envBefore = s.levelNow();
        s.noteOff (36, 10); s.noteOn (31, 100, 10);
        auto b = run (s, 4800); all.insert (all.end(), b.begin(), b.end());
        std::printf ("off + on together: level %.3f then %.3f, pitch %.2f, biggest step %.4f\n", envBefore, s.levelNow(), s.pitchNow(), maxJump (all, 200));
        CHECK (s.levelNow() > envBefore * 0.9f && std::abs (s.pitchNow() - 31.0f) < 0.01f && maxJump (all, 200) < limit (65));
    }
    // OFF (retrigger) mode, notes cut short and restarted over and over, with a hard square SHAPE: no click
    {
        SubSynth s; s.prepare (sr, 512); setMode (s, sub::Retrigger, 1);
        auto v = builtinDefaults (kSubKey); v[sub::Mode] = sub::Retrigger; v[sub::Shape] = 60; v[sub::Attack] = 1; v[sub::Release] = 20; s.setValues (v);
        std::vector<float> all;
        for (int k = 0; k < 12; ++k)
        {
            s.noteOn (36 + (k % 3) * 5, 110, 0);
            auto a = run (s, 1500 + 37 * k); all.insert (all.end(), a.begin(), a.end());
            if (k % 2 == 0) s.noteOff (36 + (k % 3) * 5, 0);
        }
        std::printf ("retriggered 12 times: biggest step %.4f\n", maxJump (all, 50));
        CHECK (maxJump (all, 50) < 0.06f);
    }
    // ALWAYS: separate notes slide too
    {
        SubSynth s; s.prepare (sr, 512); setMode (s, sub::Always, 200);
        s.noteOn (36, 100, 0); run (s, 4800); s.noteOff (36, 0); run (s, 48);
        s.noteOn (48, 100, 0); run (s, 2400);
        std::printf ("ALWAYS: after 50 ms of a 200 ms glide, pitch %.2f\n", s.pitchNow());
        CHECK (s.pitchNow() > 37.0f && s.pitchNow() < 47.0f);
    }
    // the 808 drop: starts up, falls to the note
    {
        SubSynth s; s.prepare (sr, 512); auto v = builtinDefaults (kSubKey); v[sub::DropAmount] = 24; v[sub::DropTime] = 80; s.setValues (v);
        s.noteOn (36, 127, 0); run (s, 1);
        const float startP = s.pitchNow();
        auto a = run (s, 48000);
        std::printf ("808 drop: the voice's note %.1f; biggest step %.4f\n", startP, maxJump (a, 100));
        CHECK (maxJump (a, 100) < 0.08f);
    }
    // POLY: a chord sounds; the eighth note steals the oldest, fading it (no click)
    {
        SubSynth s; s.prepare (sr, 512); setMode (s, sub::Poly, 1);
        std::vector<float> all;
        for (int k = 0; k < 9; ++k) { s.noteOn (36 + k * 3, 90, 0); auto a = run (s, 2000); all.insert (all.end(), a.begin(), a.end()); }
        std::printf ("POLY: 9 notes, biggest step %.4f, rms %.3f\n", maxJump (all, 50), rmsOf (all, 0, (int) all.size()));
        CHECK (rmsOf (all, 0, (int) all.size()) > 0.05f && maxJump (all, 50) < 0.12f);
    }
    // its settings: saved in the instrument, read back; knobs set controls as 0..1
    {
        Instrument in; makeBuiltin (in, kSubKey);
        CHECK (in.isPlugin() && in.pluginKey == kSubKey && in.name == "SUB");
        auto v = readBuiltinState (in); v[sub::Glide] = 333; v[sub::Mode] = sub::Poly; writeBuiltinState (in, v);
        const auto back = readBuiltinState (in);
        CHECK (std::abs (back[sub::Glide] - 333) < 0.01f && back[sub::Mode] == sub::Poly && back.size() == (size_t) sub::Count);
        const auto& ps = builtinParams (kSubKey);
        CHECK (ps[sub::Glide].text (333) == "333MS" && ps[sub::Mode].text (3) == "POLY" && std::abs (ps[sub::Glide].toValue (ps[sub::Glide].to01 (333)) - 333) < 0.5f);
        auto synth = createBuiltinSynth (in);
        CHECK (synth != nullptr);
        // made at the song's rate: at 44.1 kHz C-3 is still 261.6 Hz
        auto at44 = createBuiltinSynth (in, 44100);
        std::vector<float> L (44100), R (L.size());
        at44->noteOn (60, 127, 0);
        at44->render (L.data(), R.data(), (int) L.size());
        int cross = 0, first = -1, last = -1;
        for (size_t i = 4410; i < L.size(); ++i) if (L[i - 1] < 0 && L[i] >= 0) { ++cross; if (first < 0) first = (int) i; last = (int) i; }
        const double hz = cross > 1 ? (cross - 1) * 44100.0 / (last - first) : 0;
        std::printf ("SUB made at 44.1 kHz: C-3 = %.2f Hz\n", hz);
        CHECK (std::abs (hz - 261.63) < 1.0);
    }
    // in the song: a SUB instrument plays through the player (as a plug-in instrument does)
    {
        auto sHeap = std::make_unique<Song> (makeSong()); Song& s = *sHeap;
        makeBuiltin (s.instruments[4], kSubKey);
        s.blocks[0] = Block {}; s.blocks[0].lines = 16; s.blocks[0].at (0, 0) = Cell { 13, 5, 0, 0 }; s.sequence = { 0 };
        auto pHeap = std::make_unique<Player>(); Player& p = *pHeap; p.setSampleRate (48000); p.setSong (&s);
        p.synths().factory = [] (int, const Instrument& in, double sr) { return createBuiltinSynth (in, sr); };
        p.synths().syncNow (s, 48000);
        p.playSong (0);
        std::vector<float> L (24000), R (L.size());
        p.render (L.data(), R.data(), (int) L.size());
        std::printf ("SUB in the song: rms %.3f\n", rmsOf (L, 0, (int) L.size()));
        CHECK (rmsOf (L, 0, (int) L.size()) > 0.02f);
    }
}

// ---- SUB's BEAT: a copy of the oscillator RATE Hz higher - the level swells and dips RATE times a second on any note
static void testSubBeat()
{
    std::printf ("\n== SUB BEAT\n");
    const double sr = 48000;
    auto wobble = [&] (int note, float rate, float depth, float& lowHigh, double& perSec)
    {
        SubSynth s; s.prepare (sr, 512);
        auto v = builtinDefaults (kSubKey);
        v[sub::Drive] = 0; v[sub::BeatOn] = 1; v[sub::BeatRate] = rate; v[sub::BeatDepth] = depth;
        s.setValues (v);
        std::vector<float> L ((size_t) sr * 4), R (L.size());
        s.noteOn (note, 127, 0);
        s.render (L.data(), R.data(), (int) L.size());
        // the level, 20 ms at a time, over the last 3 seconds: how low it dips against how high it swells, and how often
        std::vector<float> lv;
        for (size_t a = (size_t) sr; a + 960 <= L.size(); a += 480) { float m = 0; for (size_t i = a; i < a + 960; ++i) m = std::max (m, std::abs (L[i])); lv.push_back (m); }
        const float hi = *std::max_element (lv.begin(), lv.end()), lo = *std::min_element (lv.begin(), lv.end());
        lowHigh = lo / hi;
        const float mid = 0.5f * (hi + lo);
        int dips = 0;
        for (size_t i = 1; i < lv.size(); ++i) if (lv[i - 1] >= mid && lv[i] < mid) ++dips;
        perSec = dips / 3.0;
    };
    float lh; double ps;
    wobble (36, 2.0f, 100, lh, ps);
    std::printf ("C-1, RATE 2 HZ: dips to %.2f of its peak, %.2f times a second\n", lh, ps);
    CHECK (lh < 0.2f && std::abs (ps - 2.0) < 0.4);
    wobble (60, 2.0f, 100, lh, ps);
    std::printf ("C-3, RATE 2 HZ: dips to %.2f, %.2f times a second (the same on any note)\n", lh, ps);
    CHECK (lh < 0.2f && std::abs (ps - 2.0) < 0.4);
    wobble (36, 0.5f, 100, lh, ps);
    std::printf ("C-1, RATE 0.5 HZ: %.2f times a second\n", ps);
    CHECK (std::abs (ps - 0.5) < 0.2);
    wobble (36, 2.0f, 40, lh, ps);
    std::printf ("DEPTH 40%%: dips only to %.2f\n", lh);
    CHECK (lh > 0.35f && lh < 0.8f);
    // switching it on and off in the middle of a note: no click
    {
        SubSynth s; s.prepare (sr, 512);
        auto v = builtinDefaults (kSubKey); v[sub::Drive] = 0; v[sub::BeatRate] = 3;
        s.setValues (v);
        std::vector<float> L (96000), R (L.size());
        s.noteOn (36, 127, 0);
        s.render (L.data(), R.data(), 24000);
        v[sub::BeatOn] = 1; s.setValues (v);
        s.render (L.data() + 24000, R.data() + 24000, 36000);
        v[sub::BeatOn] = 0; s.setValues (v);
        s.render (L.data() + 60000, R.data() + 60000, 36000);
        float step = 0;
        for (size_t i = 1; i < L.size(); ++i) step = std::max (step, std::abs (L[i] - L[i - 1]));
        std::printf ("BEAT switched on and off mid-note: biggest step %.4f\n", step);
        CHECK (step < 0.0139f);
    }
    // in LEGATO, gliding between overlapping notes with BEAT on: still no click
    {
        SubSynth s; s.prepare (sr, 512);
        auto v = builtinDefaults (kSubKey); v[sub::Drive] = 0; v[sub::BeatOn] = 1; v[sub::BeatRate] = 1.5f;
        s.setValues (v);
        std::vector<float> L (96000), R (L.size());
        s.noteOn (36, 127, 0); s.render (L.data(), R.data(), 24000);
        s.noteOn (43, 127, 0); s.render (L.data() + 24000, R.data() + 24000, 24000);
        s.noteOff (36, 0); s.noteOn (39, 127, 0); s.noteOff (43, 0); s.render (L.data() + 48000, R.data() + 48000, 48000);
        float step = 0;
        for (size_t i = 1; i < L.size(); ++i) step = std::max (step, std::abs (L[i] - L[i - 1]));
        std::printf ("LEGATO with BEAT: biggest step %.4f\n", step);
        CHECK (step < 0.0139f);
    }
    // a song saved before BEAT: BEAT off
    {
        Instrument in; makeBuiltin (in, kSubKey);
        auto v = readBuiltinState (in);
        v.resize (sub::BeatOn);   // (the 20 values v0.57 - v0.59 saved)
        v[sub::Glide] = 222;
        writeBuiltinState (in, v);
        const auto back = readBuiltinState (in);
        CHECK ((int) back.size() == sub::Count && back[sub::BeatOn] == 0 && std::abs (back[sub::BeatRate] - 1) < 0.001f && back[sub::Glide] == 222);
    }
    // BEAT BY SEMITONES: one key with BEAT ST +1 is the same sound as two keys a semitone apart held together
    for (int mode : { (int) sub::Poly, (int) sub::Legato })
        for (float drive : { 0.0f, 40.0f })
        {
            auto v = builtinDefaults (kSubKey);
            v[sub::Mode] = (float) sub::Poly; v[sub::Drive] = drive; v[sub::Osc2Level] = 30; v[sub::Shape] = 40;
            SubSynth two; two.prepare (sr, 512); two.setValues (v);
            std::vector<float> A (96000), AR (A.size()), B (A.size()), BR (A.size());
            two.noteOn (36, 100, 0); two.noteOn (37, 100, 0);
            two.render (A.data(), AR.data(), (int) A.size());
            v[sub::Mode] = (float) mode; v[sub::BeatOn] = 2; v[sub::BeatSemis] = 1; v[sub::BeatDepth] = 100;
            SubSynth one; one.prepare (sr, 512); one.setValues (v);
            one.noteOn (36, 100, 0);
            one.render (B.data(), BR.data(), (int) B.size());
            float diff = 0, peak = 0;
            for (size_t k = 2000; k < A.size(); ++k) { diff = std::max (diff, std::abs (A[k] - B[k])); peak = std::max (peak, std::abs (A[k])); }
            std::printf ("two keys (POLY) against one key + BEAT ST +1 (%s, drive %d): peak %.3f, biggest difference %.4f\n",
                         mode == sub::Poly ? "POLY" : "LEGATO", (int) drive, peak, diff);
            CHECK (peak > 0.1f && diff < peak * 0.02f);
        }
    // BEAT DELAY: plain for that long, then BEAT comes in - and again from each new attack
    {
        auto v = builtinDefaults (kSubKey);
        v[sub::Drive] = 0; v[sub::BeatOn] = 1; v[sub::BeatRate] = 4; v[sub::BeatDepth] = 100; v[sub::BeatDelay] = 1000;
        SubSynth s; s.prepare (sr, 512); s.setValues (v);
        std::vector<float> L ((size_t) sr * 3), R (L.size());
        s.noteOn (36, 127, 0);
        s.render (L.data(), R.data(), (int) L.size());
        auto dip = [&] (double from, double to)
        {
            float hi = 0, lo = 9;
            for (size_t a = (size_t) (from * sr); a + 960 <= (size_t) (to * sr); a += 480)
            { float m = 0; for (size_t i = a; i < a + 960; ++i) m = std::max (m, std::abs (L[i])); hi = std::max (hi, m); lo = std::min (lo, m); }
            return lo / hi;
        };
        const float before = dip (0.1, 0.95), after = dip (1.8, 2.9);
        std::printf ("BEAT DELAY 1 S: before it, the level dips to %.2f of its peak (steady); after, to %.2f (beating)\n", before, after);
        CHECK (before > 0.9f && after < 0.3f);
        float step = 0;
        for (size_t i = 1; i < L.size(); ++i) step = std::max (step, std::abs (L[i] - L[i - 1]));
        CHECK (step < 0.0139f);
        Instrument in; makeBuiltin (in, kSubKey);
        auto old = readBuiltinState (in); old.resize (sub::BeatDelay); writeBuiltinState (in, old);
        CHECK (readBuiltinState (in)[sub::BeatDelay] == 0);   // (a v0.72 song: no delay)
    }
}

// ---- MORPH FILTER (v0.78)
static void testMorphFilter()
{
    std::printf ("\n== MORPH FILTER\n");
    const double sr = 48000;
    // white noise through a model at a MORPH: the energy in a band (a 2-pole band-pass around hz)
    auto bandAt = [&] (int model, float m, double hz, float oct = 0)
    {
        MorphFilter f; f.set (model, m, oct, 0.5f, sr);
        uint32_t seed = 9;
        double e = 0, total = 0;
        float s1 = 0, s2 = 0;
        const float g = (float) std::tan (3.14159265 * hz / sr), k = 1.0f / 12.0f;
        const float a1 = 1.0f / (1.0f + g * (g + k)), a2 = g * a1, a3 = g * a2;
        for (int i = 0; i < 96000; ++i)
        {
            seed = seed * 1664525u + 1013904223u;
            const float x = ((int) (seed >> 9) - 4194304) / 4194304.0f * 0.3f;
            const float y = f.process (x);
            const float v3 = y - s2, v1 = a1 * s1 + a2 * v3, v2 = s2 + a2 * s1 + a3 * v3;
            s1 = 2 * v1 - s1; s2 = 2 * v2 - s2;
            if (i > 4800) { e += (double) v1 * v1; total += (double) y * y; }
        }
        return std::make_pair (10.0 * std::log10 (e + 1e-12), 10.0 * std::log10 (total / 91200.0 + 1e-12) - 10.0 * std::log10 (0.03));
    };
    // AH > EE: the first formant moves from 730 Hz (AH) down to 270 (EE), the second from 1090 up to 2290
    const auto ah730 = bandAt (0, 0.0f, 730).first, ah270 = bandAt (0, 0.0f, 270).first, ee730 = bandAt (0, 1.0f, 730).first, ee270 = bandAt (0, 1.0f, 270).first;
    const auto ah2290 = bandAt (0, 0.0f, 2290).first, ee2290 = bandAt (0, 1.0f, 2290).first;
    std::printf ("AH > EE: at AH 730 Hz %.1f / 270 Hz %.1f dB; at EE 730 %.1f / 270 %.1f; 2290 Hz AH %.1f, EE %.1f\n", ah730, ah270, ee730, ee270, ah2290, ee2290);
    CHECK (ah730 > ah270 + 6 && ee270 > ee730 + 6 && ee2290 > ah2290 + 4);
    // FREQ moves the whole shape: an octave up, AH's 730 peak is at 1460
    const auto up1460 = bandAt (0, 0.0f, 1460, 1.0f).first, up730 = bandAt (0, 0.0f, 730, 1.0f).first;
    CHECK (up1460 > up730 + 3);
    // PHASER: its notch at 480 Hz moves up to 2000
    const auto n0 = bandAt (4, 0.0f, 480).first, n1 = bandAt (4, 1.0f, 480).first;
    std::printf ("PHASER: 480 Hz with the notch there %.1f dB, moved away %.1f dB\n", n0, n1);
    CHECK (n1 > n0 + 10);
    // every model, at every MORPH: about as loud as what goes in (within 9 dB), and never runaway
    double lo = 99, hi = -99;
    for (int mdl = 0; mdl < morph::kModels; ++mdl)
        for (float m : { 0.0f, 0.5f, 1.0f })
        {
            const double lev = bandAt (mdl, m, 1000).second;
            // (the peak models: about the dry level; a low-pass's level is however much it lets through)
            const bool peaks = mdl <= 5 || mdl == 9 || mdl == 10;
            if (peaks) lo = std::min (lo, lev);
            hi = std::max (hi, lev);
            if ((peaks && lev < -9.0) || lev > 9.0) std::printf ("  %s at %.1f: %.1f dB\n", morph::modelName (mdl), m, lev);
        }
    std::printf ("all 12 models: the peak ones from %.1f dB, none above %.1f dB, against the dry sound\n", lo, hi);
    CHECK (lo > -9.0 && hi < 9.0);
    // the effect: a model swept by the LFO, nothing broken
    {
        auto fx = makeEffect (FxType::Morph);
        CHECK (fx != nullptr);
        fx->prepare (sr);
        FxSlot sl; initFxSlot (sl, FxType::Morph);
        std::vector<float> L (48000), R (48000);
        uint32_t seed = 3;
        for (size_t i = 0; i < L.size(); ++i) { seed = seed * 1664525u + 1013904223u; L[i] = R[i] = ((int) (seed >> 9) - 4194304) / 4194304.0f * 0.3f; }
        for (int a = 0; a < 48000; a += 512) fx->process (L.data() + a, R.data() + a, std::min (512, 48000 - a), sl.p, 125.0);
        bool ok = true; float pk = 0;
        for (float x : L) { ok = ok && std::isfinite (x); pk = std::max (pk, std::abs (x)); }
        std::printf ("MORPH FILTER effect on noise: peak %.3f, presets %d\n", pk, (int) fxFactoryPresets (FxType::Morph).size());
        CHECK (ok && pk > 0.05f && pk < 2.0f && fxFactoryPresets (FxType::Morph).size() == 6);
        CHECK (fxName (FxType::Morph) == "MORPH FILTER" && fxParamText (FxType::Morph, 0, sl.p) == "AH > EE");
    }
}

// ---- MORPH (v0.78): the morphing-filter synth
// (v0.80) ACID: a 303 bass line with the Devil Fish mods - accent, slide (overlap and tied), the sweep, release
static void testAcidSynth()
{
    std::printf ("\n== ACID (303 + DEVIL FISH)\n");
    using namespace acid;
    const double sr = 48000.0;
    std::vector<float> L (480), R (480);
    auto run = [&] (AcidSynth& a, int blocks, float* peak = nullptr, bool* ok = nullptr)
    {
        for (int b = 0; b < blocks; ++b)
        {
            a.render (L.data(), R.data(), 480);
            for (float x : L) { if (peak) *peak = std::max (*peak, std::abs (x)); if (ok) *ok = *ok && std::isfinite (x); }
        }
    };
    auto fresh = [&] (std::vector<float> v) { auto a = std::make_unique<AcidSynth>(); a->prepare (sr, 512); a->setValues (v); return a; };
    const auto def = acidPreset (0);
    // a plain note, and an accented one: brighter and louder
    {
        auto a = fresh (def); float pk = 0; bool ok = true;
        float cut = 0, cutA = 0;
        a->noteOn (36, 95, 0);
        for (int k = 0; k < 6; ++k) { a->render (L.data(), R.data(), 480); cut = std::max (cut, a->cutoffNow()); }
        run (*a, 20, &pk, &ok);
        auto b = fresh (def); float pkA = 0;
        b->noteOn (36, 127, 0);
        for (int k = 0; k < 6; ++k) { b->render (L.data(), R.data(), 480); cutA = std::max (cutA, b->cutoffNow()); }
        run (*b, 20, &pkA, &ok);
        std::printf ("plain note: cutoff %.0f Hz, peak %.3f; accented: %.0f Hz, %.3f\n", cut, pk, cutA, pkA);
        CHECK (ok && pk > 0.05f && pk < 2.0f && cutA > cut * 1.3f && pkA > pk);
        // let go: it stops
        a->noteOff (36, 0); run (*a, 50);
        float tail = 0; run (*a, 5, &tail);
        CHECK (! a->sounding() && tail < 1.0e-3f);
    }
    // (v0.92) ATTACK up to 2 s: a long one fades the note in - quiet at first, full later
    {
        auto v = def; v[SoftAttack] = 500;
        auto a = fresh (v);
        a->noteOn (36, 95, 0);
        float early = 0, late = 0;
        run (*a, 5, &early);           // the first 50 ms
        run (*a, 60);                  // to 650 ms
        run (*a, 10, &late);
        auto b = fresh (def); float snap = 0;
        b->noteOn (36, 95, 0); run (*b, 5, &snap);
        std::printf ("ATTACK 500 MS: first 50 ms peak %.3f, at 650 ms %.3f (ATTACK 3 MS: %.3f)\n", early, late, snap);
        CHECK (acidSynthParams()[SoftAttack].max >= 2000.0f && early < snap * 0.35f && late > early * 2.0f);
    }
    // SLIDE by overlap: one attack, the pitch glides (not jumps) to the new note
    {
        auto a = fresh (def);
        a->noteOn (36, 95, 0); run (*a, 10);
        a->noteOn (48, 95, 0); a->render (L.data(), R.data(), 48);
        const float mid = a->pitchNow();
        run (*a, 30);
        std::printf ("overlap slide 36 > 48: %.2f after 1 ms, %.2f after 300 ms, %d attack(s)\n", mid, a->pitchNow(), a->attacks());
        CHECK (a->attacks() == 1 && mid > 36.0f && mid < 47.0f && std::abs (a->pitchNow() - 48.0f) < 0.05f);
        // the second key up: back to the first, still sliding, still one attack
        a->noteOff (48, 0); run (*a, 30);
        CHECK (a->attacks() == 1 && std::abs (a->pitchNow() - 36.0f) < 0.05f);
    }
    // SLIDE: TIED NOTES - a note-off and a note-on at the same moment (a pattern's back-to-back notes) slide;
    // in OVERLAP mode the same notes play fresh; and a gap (an OFF earlier) plays fresh in either
    {
        auto v = def; v[SlideMode] = Tied;
        auto a = fresh (v);
        a->noteOn (36, 95, 0); run (*a, 10);
        a->noteOff (36, 100); a->noteOn (43, 95, 100); run (*a, 10);
        auto b = fresh (def);
        b->noteOn (36, 95, 0); run (*b, 10);
        b->noteOff (36, 100); b->noteOn (43, 95, 100); run (*b, 10);
        a->noteOff (43, 0); run (*a, 2); a->noteOn (45, 95, 0); run (*a, 2);
        std::printf ("tied: %d attacks (2 expected: the slide, then a fresh note after a gap); overlap mode: %d\n", a->attacks(), b->attacks());
        CHECK (a->attacks() == 2 && b->attacks() == 2);
    }
    // the accent SWEEP: a run of accents builds it up when it's slow
    {
        auto v = def; v[SweepSpeed] = 0; v[AccentDecay] = 200;
        auto a = fresh (v);
        float first = 0, last = 0;
        for (int n = 0; n < 6; ++n)
        {
            a->noteOn (36, 127, 0);
            float top = 0;
            for (int b = 0; b < 12; ++b) { a->render (L.data(), R.data(), 480); top = std::max (top, a->sweepNow()); }
            a->noteOff (36, 0);
            if (n == 0) first = top;
            last = top;
        }
        std::printf ("accent sweep (slow): %.3f after one accent, %.3f after six\n", first, last);
        CHECK (last > first * 1.5f);
    }
    // every preset plays, finite and in range; the extremes too (self-oscillating, muffler hard, FM)
    {
        int bad = 0;
        for (int i = 0; i < kAcidPresets; ++i)
        {
            auto a = fresh (acidPreset (i)); float pk = 0; bool ok = true;
            for (int n : { 36, 39, 43, 48 }) { a->noteOn (n, n == 43 ? 127 : 95, 0); run (*a, 12, &pk, &ok); a->noteOff (n, 0); run (*a, 3, &pk, &ok); }
            if (! ok || pk < 0.02f || pk > 2.0f) { ++bad; std::printf ("  %s: peak %.3f %s\n", acidPresetName (i), pk, ok ? "" : "NOT FINITE"); }
        }
        auto v = def; v[Resonance] = 100; v[FilterFm] = 100; v[Muffler] = 2; v[Drive] = 100; v[Cutoff] = 8000; v[EnvMod] = 100; v[Accent] = 100;
        auto a = fresh (v); float pk = 0; bool ok = true;
        a->noteOn (24, 127, 0); run (*a, 100, &pk, &ok);
        std::printf ("presets out of range: %d; flat out: peak %.3f\n", bad, pk);
        CHECK (bad == 0 && ok && pk < 2.0f);
    }
    // a song's ACID instrument starts at VOL 30 (its level); the accent itself comes from a Cxx on the note's line (below)
    {
        Instrument in; makeBuiltin (in, kAcidKey);
        CHECK (in.pluginName == "ACID" && in.volume == 0x30 && builtinDefaults (kAcidKey).size() == (size_t) Count);
        const int vel = (int) std::lround (0x30 * 127.0 / 64.0);
        const int at = (int) std::lround (def[AccentAt] * 127.0f / 64.0f);
        CHECK (vel < at && 127 >= at);
    }
    // (v0.86) in the song: C40 beside a note accents it - one note after another (no OFF between), either SLIDE mode,
    // C40 in either command column
    for (int mode = 0; mode < 2; ++mode)
        for (int col = 0; col < 2; ++col)
        {
            auto sHeap = std::make_unique<Song> (makeSong()); Song& s = *sHeap;
            makeBuiltin (s.instruments[4], kAcidKey);
            auto v = readBuiltinState (s.instruments[4]); v[SlideMode] = (float) mode; writeBuiltinState (s.instruments[4], v);
            s.blocks[0] = Block {}; s.blocks[0].lines = 16;
            for (int l = 0; l < 16; l += 2) s.blocks[0].at (l, 0) = Cell { (uint8_t) (13 + (l % 4)), 5, 0, 0 };
            for (int l : { 4, 10 })
            {
                auto& c = s.blocks[0].at (l, 0);
                if (col == 0) { c.cmd = 0xC; c.param = 0x40; } else { c.cmd2 = 0xC; c.param2 = 0x40; }
            }
            s.sequence = { 0 };
            auto plHeap = std::make_unique<Player>(); Player& pl = *plHeap; pl.setSampleRate (48000); pl.setSong (&s);
            pl.synths().factory = [] (int, const Instrument& in, double sr) { return createBuiltinSynth (in, sr); };
            pl.synths().syncNow (s, 48000);
            pl.playSong (0);
            std::vector<float> L (48000 * 2), R (L.size());
            for (size_t a0 = 0; a0 < L.size(); a0 += 480) pl.render (L.data() + a0, R.data() + a0, 480);
            auto* ac = dynamic_cast<AcidSynth*> (pl.synths().at (4));
            std::printf ("in the song, SLIDE %s, C40 in column %d: %d notes started, %d accented\n", mode == 0 ? "OVERLAP" : "TIED", col + 1,
                         ac ? ac->attacks() : -1, ac ? ac->accents() : -1);
            CHECK (ac != nullptr && ac->accents() == 2);
        }
}

// (v1.00) TG 101: the SH-101-style monosynth - RANGE and the sub's octaves, the filter's KYBD and ENV, the TRIGGER modes,
// VCA GATE, PORTAMENTO (ON / AUTO), the ARPEGGIO at the song's tempo, the presets
// (v1.01) HELIX and CRAFTY: Jamie's own synths, built in
template <class S>
static void runNewSynth (const char* title, const char* key, int presets, const char* (*nameOf) (int), std::vector<float> (*preset) (int))
{
    std::printf ("\n== %s\n", title);
    const double sr = 48000;
    {
        Instrument in; makeBuiltin (in, key);
        CHECK (! builtinParams (key).empty() && builtinDefaults (key).size() == builtinParams (key).size());
        CHECK (std::string (builtinParams (key)[0].name) == "PRESET");
        auto s = createBuiltinSynth (in, sr);
        CHECK (dynamic_cast<S*> (s.get()) != nullptr);
    }
    auto play = [&] (const std::vector<float>& v, float& onPk, float& tailPk, bool& ok)
    {
        auto a = std::make_unique<S>(); a->prepare (sr, 512); a->setValues (v);
        if constexpr (std::is_same_v<S, HelixSynth>) a->waitTables();
        std::vector<float> L (480), R (480);
        onPk = 0; tailPk = 0; ok = true;
        a->noteOn (48, 100, 0); a->noteOn (55, 100, 0);
        for (int b = 0; b < 100; ++b)   // 1 s held
        {
            a->render (L.data(), R.data(), 480);
            for (int i = 0; i < 480; ++i) { if (! std::isfinite (L[i]) || ! std::isfinite (R[i])) ok = false; onPk = std::max ({ onPk, std::abs (L[i]), std::abs (R[i]) }); }
        }
        a->noteOff (48, 0); a->noteOff (55, 0);
        for (int b = 0; b < 1500; ++b)   // 15 s to let go (echoes, reverbs)
        {
            a->render (L.data(), R.data(), 480);
            if (b >= 1400) for (int i = 0; i < 480; ++i) tailPk = std::max ({ tailPk, std::abs (L[i]), std::abs (R[i]) });
        }
    };
    int bad = 0;
    for (int i = 0; i < presets; ++i)
    {
        float pk, tail; bool ok;
        play (preset (i), pk, tail, ok);
        const bool drone = std::string (nameOf (i)).find ("DRONE") != std::string::npos;   // (CRAFTY: AMP EG at 0 drones, as the CRAFTsynth)
        if (! ok || pk < 0.01f || pk > 2.0f || (tail > 0.001f && ! drone)) { ++bad; std::printf ("  %s: peak %.3f tail %.4f %s\n", nameOf (i), pk, tail, ok ? "" : "NOT FINITE"); }
    }
    std::printf ("presets: %d, bad %d\n", presets, bad);
    CHECK (bad == 0);
    // any settings: never anything but numbers, never far past full scale
    std::mt19937 rng (101);
    std::uniform_real_distribution<float> u (0, 1);
    const auto& ps = builtinParams (key);
    int wild = 0;
    for (int trial = 0; trial < 24; ++trial)
    {
        auto v = preset (trial % presets);
        for (size_t i = 1; i < ps.size(); ++i) if (u (rng) < 0.4f) v[i] = ps[i].toValue (u (rng));
        float pk, tail; bool ok;
        play (v, pk, tail, ok);
        if (! ok || pk > 4.0f) { ++wild; std::printf ("  try %d: peak %.3f %s\n", trial, pk, ok ? "" : "NOT FINITE"); }
    }
    CHECK (wild == 0);
    // PRESET brings its sound: the page shows that preset's values
    {
        Instrument in; makeBuiltin (in, key);
        auto v = preset (presets - 1);
        writeBuiltinState (in, v);
        CHECK (readBuiltinState (in) == v);
        CHECK ((int) std::lround (v[0]) == presets - 1);
    }
}

static void testHelixOwnTables()
{
    // (v1.01) a table of your own: a 16-frame Serum-style WAV, by its path, on OSC A - kept beside the values, and played
    const std::string path = (std::filesystem::temp_directory_path() / "prv_helix_test.wav").string();
    {
        const int frames = 16, n = 2048 * frames;
        std::ofstream o (path, std::ios::binary);
        auto u32 = [&] (uint32_t v) { o.write ((const char*) &v, 4); };
        auto u16 = [&] (uint16_t v) { o.write ((const char*) &v, 2); };
        const std::string clm = "<!>2048 10000000 wavetable test.";   // (an even length: no pad byte)
        o.write ("RIFF", 4); u32 (4 + 24 + 8 + (uint32_t) clm.size() + 8 + (uint32_t) n * 4); o.write ("WAVE", 4);
        o.write ("fmt ", 4); u32 (16); u16 (3); u16 (1); u32 (44100); u32 (44100 * 4); u16 (4); u16 (32);
        o.write ("clm ", 4); u32 ((uint32_t) clm.size()); o.write (clm.data(), (std::streamsize) clm.size());
        o.write ("data", 4); u32 ((uint32_t) n * 4);
        for (int f = 0; f < frames; ++f)
            for (int i = 0; i < 2048; ++i)
            {
                const float x = (float) i / 2048.0f;
                const float v = (float) std::sin (6.2831853 * x + (f / 15.0) * 6.0 * std::sin (6.2831853 * 3 * x));
                o.write ((const char*) &v, 4);
            }
    }
    Instrument in;
    makeBuiltin (in, kHelixKey);
    setBuiltinText (in, kHelixTableA, "path:" + path);
    auto v = readBuiltinState (in);
    v[1] = v[1];   // (a value written again keeps the words)
    writeBuiltinState (in, v);
    CHECK (builtinText (in, kHelixTableA) == "path:" + path);
    CHECK (builtinText (in, kHelixTableB).empty());
    CHECK (readBuiltinState (in) == v);
    auto render = [] (const Instrument& ins)
    {
        HelixSynth s;
        s.prepare (48000, 512);
        s.update (ins);
        s.waitTables();
        std::vector<float> L (512), R (512), all;
        for (int k = 0; k < 4; ++k) s.render (L.data(), R.data(), 512);
        s.noteOn (48, 100, 0);
        for (int k = 0; k < 40; ++k) { s.render (L.data(), R.data(), 512); all.insert (all.end(), L.begin(), L.end()); }
        return all;
    };
    const auto own = render (in);
    Instrument plain = in;
    setBuiltinText (plain, kHelixTableA, {});
    CHECK (builtinText (plain, kHelixTableA).empty() && readBuiltinState (plain) == v);
    const auto builtin = render (plain);
    double diff = 0, e = 0;
    for (size_t i = 0; i < own.size(); ++i) { diff += std::abs (own[i] - builtin[i]); e += own[i] * own[i]; }
    std::printf ("HELIX own table: rms %.3f, differs from the built-in by %.1f\n", std::sqrt (e / (double) own.size()), diff);
    CHECK (e > 1.0 && diff > 10.0);
    const auto pv = helixTablePreview ("path:" + path, 8, 64);
    CHECK (pv.totalFrames == 16 && pv.frames.size() == 8 && pv.frames[0].size() == 64);
    std::filesystem::remove (path);
}

static void testHelix()  { runNewSynth<HelixSynth>  ("HELIX (built in)",  kHelixKey,  helixPresetCount(),  helixPresetName,  helixPreset); testHelixOwnTables(); }
static void testCrafty() { runNewSynth<CraftySynth> ("CRAFTY (built in)", kCraftyKey, craftyPresetCount(), craftyPresetName, craftyPreset); }

static void testTg101()
{
    std::printf ("\n== TG 101\n");
    using namespace tg101;
    const double sr = 48000.0;
    std::vector<float> L (480), R (480);
    auto fresh = [&] (std::vector<float> v) { auto a = std::make_unique<Tg101Synth>(); a->prepare (sr, 512); a->setValues (v); a->setBpm (120); return a; };
    auto run = [&] (Tg101Synth& a, int blocks, float* peak = nullptr, bool* ok = nullptr)
    {
        for (int b = 0; b < blocks; ++b)
        {
            a.render (L.data(), R.data(), 480);
            for (float x : L) { if (peak) *peak = std::max (*peak, std::abs (x)); if (ok) *ok = *ok && std::isfinite (x); }
        }
    };
    // the frequency of what plays (rising zero crossings over a second, after 100 ms)
    auto freqOf = [&] (std::vector<float> v, int note)
    {
        auto a = fresh (v); a->noteOn (note, 100, 0); run (*a, 10);
        int ups = 0; float prev = 0;
        for (int b = 0; b < 100; ++b) { a->render (L.data(), R.data(), 480); for (float x : L) { if (prev <= 0 && x > 0) ++ups; prev = x; } }
        return ups;
    };
    auto clean = tg101Preset (0);
    clean[SawLvl] = 0; clean[PulseLvl] = 0; clean[SubLvl] = 0; clean[NoiseLvl] = 0;
    clean[Freq] = 18000; clean[Res] = 0; clean[EnvAmt] = 0; clean[Kybd] = 0; clean[Sustain] = 100; clean[Range] = 1; clean[Drive] = 0;
    {
        auto sq = clean; sq[PulseLvl] = 100; sq[PwmSource] = PwmManual; sq[Pw] = 0;
        const int f8 = freqOf (sq, 57);
        auto r16 = sq; r16[Range] = 0; const int f16 = freqOf (r16, 57);
        auto r2 = sq; r2[Range] = 3; const int f2 = freqOf (r2, 57);
        auto s1 = clean; s1[SubLvl] = 100; s1[SubType] = SubOct1; const int fs1 = freqOf (s1, 57);
        auto s2 = clean; s2[SubLvl] = 100; s2[SubType] = SubOct2; const int fs2 = freqOf (s2, 57);
        auto s3 = clean; s3[SubLvl] = 100; s3[SubType] = SubPulse2; const int fs3 = freqOf (s3, 57);
        std::printf ("A3 (220 Hz): 8' %d Hz, 16' %d, 2' %d; SUB -1 OCT %d, -2 OCT %d, -2 PULSE %d\n", f8, f16, f2, fs1, fs2, fs3);
        CHECK (std::abs (f8 - 220) <= 2 && std::abs (f16 - 110) <= 2 && std::abs (f2 - 880) <= 4);
        CHECK (std::abs (fs1 - 110) <= 2 && std::abs (fs2 - 55) <= 2 && std::abs (fs3 - 55) <= 2);
    }
    // the filter: KYBD 100 follows the keys (two octaves up: four times the cutoff); ENV opens it at the attack
    {
        auto v = tg101Preset (0); v[Kybd] = 100; v[EnvAmt] = 0; v[VcfMod] = 0;
        auto a = fresh (v); a->noteOn (48, 100, 0); run (*a, 4); const float lo = a->cutoffNow();
        auto b = fresh (v); b->noteOn (72, 100, 0); run (*b, 4); const float hi = b->cutoffNow();
        auto e = tg101Preset (0); e[EnvAmt] = 80; e[Decay] = 300; e[Sustain] = 0;
        auto c = fresh (e); c->noteOn (48, 100, 0); a->render (L.data(), R.data(), 48); c->render (L.data(), R.data(), 96);
        const float open = c->cutoffNow(); run (*c, 100); const float shut = c->cutoffNow();
        std::printf ("KYBD 100: cutoff %.0f Hz at C3, %.0f at C5; ENV 80: %.0f at the attack, %.0f a second on\n", lo, hi, open, shut);
        CHECK (hi / lo > 3.6f && hi / lo < 4.4f && open > shut * 20.0f);
    }
    // TRIGGER: GATE+TRIG starts the envelope on every note, GATE only when no key was down; LFO re-fires it each cycle
    {
        auto v = tg101Preset (0);
        auto a = fresh (v); a->noteOn (48, 100, 0); run (*a, 5); a->noteOn (50, 100, 0); run (*a, 5);
        v[EnvTrig] = TrigGate;
        auto b = fresh (v); b->noteOn (48, 100, 0); run (*b, 5); b->noteOn (50, 100, 0); run (*b, 5);
        b->noteOff (48, 0); b->noteOff (50, 0); run (*b, 5); b->noteOn (52, 100, 0); run (*b, 2);
        v[EnvTrig] = TrigLfo; v[LfoRate] = 10;
        auto c = fresh (v); c->noteOn (48, 100, 0); run (*c, 100);
        std::printf ("envelope starts - GATE+TRIG legato: %d, GATE legato then a fresh note: %d, LFO 10 HZ for a second: %d\n",
                     a->envStarts(), b->envStarts(), c->envStarts());
        CHECK (a->envStarts() == 2 && b->envStarts() == 2 && c->envStarts() >= 9 && c->envStarts() <= 12);
    }
    // VCA GATE: full level at once, quiet a few ms after the key is up (whatever the envelope does)
    {
        auto v = tg101Preset (0); v[VcaMode] = VcaGate; v[Release] = 5000;
        auto a = fresh (v); a->noteOn (48, 100, 0); float pk = 0; run (*a, 1, &pk); run (*a, 20);
        a->noteOff (48, 0); run (*a, 2); float tail = 0; run (*a, 2, &tail);
        std::printf ("VCA GATE: first 10 ms peak %.3f; after the key's up (RELEASE 5 S) %.5f\n", pk, tail);
        CHECK (pk > 0.05f && tail < 0.002f);
    }
    // PORTAMENTO: AUTO glides only legato; ON glides between separate notes too; OFF jumps
    {
        auto v = tg101Preset (0); v[PortaMode] = PortaAuto; v[PortaTime] = 200;
        auto a = fresh (v); a->noteOn (36, 100, 0); run (*a, 5); a->noteOn (48, 100, 0); run (*a, 2); const float legatoMid = a->pitchNow();
        a->noteOff (36, 0); a->noteOff (48, 0); run (*a, 5); a->noteOn (60, 100, 0); a->render (L.data(), R.data(), 10); const float sepAuto = a->pitchNow();
        v[PortaMode] = PortaOn;
        auto b = fresh (v); b->noteOn (36, 100, 0); run (*b, 5); b->noteOff (36, 0); run (*b, 2); b->noteOn (48, 100, 0); run (*b, 2); const float sepOn = b->pitchNow();
        run (*b, 60); const float landed = b->pitchNow();
        v[PortaMode] = PortaOff;
        auto c = fresh (v); c->noteOn (36, 100, 0); run (*c, 5); c->noteOn (48, 100, 0); c->render (L.data(), R.data(), 10);
        std::printf ("AUTO: legato 36 > 48 at 20 ms %.2f, a separate note %.2f; ON: separate at 20 ms %.2f, then %.2f; OFF %.2f\n",
                     legatoMid, sepAuto, sepOn, landed, c->pitchNow());
        CHECK (legatoMid > 37 && legatoMid < 47 && std::abs (sepAuto - 60) < 0.01f && sepOn > 37 && sepOn < 47
               && std::abs (landed - 48) < 0.05f && std::abs (c->pitchNow() - 48) < 0.01f);
    }
    // the ARPEGGIO: UP over two octaves at 120 BPM in 1/16s - 8 steps a second, low to high, then round again
    {
        auto v = tg101Preset (0); v[ArpMode] = ArpUp; v[ArpRate] = 2; v[ArpOct] = 1; v[ArpGate] = 50;
        auto a = fresh (v); a->noteOn (48, 100, 0); a->noteOn (55, 100, 0);
        std::vector<int> seq; int last = -2;
        for (int b = 0; b < 100; ++b) { a->render (L.data(), R.data(), 480); if (a->arpSteps() != last) { last = a->arpSteps(); seq.push_back (a->keyNow()); } }
        std::printf ("ARP UP, 2 OCTAVES, 1/16 AT 120: %d steps in a second:", a->arpSteps());
        for (int n : seq) std::printf (" %d", n);
        std::printf ("\n");
        CHECK (a->arpSteps() >= 8 && a->arpSteps() <= 9 && seq.size() >= 6 && seq[0] == 48 && seq[1] == 55 && seq[2] == 60 && seq[3] == 67 && seq[4] == 48);
        // DOWN, and the keys up: it stops
        v[ArpMode] = ArpDown; v[ArpOct] = 0;
        auto b = fresh (v); b->noteOn (48, 100, 0); b->noteOn (52, 100, 0); b->noteOn (55, 100, 0);
        std::vector<int> dn; last = -2;
        for (int k = 0; k < 40; ++k) { b->render (L.data(), R.data(), 480); if (b->arpSteps() != last) { last = b->arpSteps(); dn.push_back (b->keyNow()); } }
        b->noteOff (48, 0); b->noteOff (52, 0); b->noteOff (55, 0); run (*b, 100);
        float tail = 0; run (*b, 5, &tail);
        CHECK (dn.size() >= 3 && dn[0] == 55 && dn[1] == 52 && dn[2] == 48 && tail < 1.0e-3f);
        // HOLD: it keeps going with the keys up; all notes off stops it
        v[ArpHold] = 1; v[ArpMode] = ArpUpDown;
        auto c = fresh (v); c->noteOn (48, 100, 0); c->noteOn (55, 100, 0); run (*c, 5); c->noteOff (48, 0); c->noteOff (55, 0);
        const int before = c->arpSteps(); run (*c, 50); const int after = c->arpSteps();
        c->allNotesOff (0); run (*c, 100); float t2 = 0; run (*c, 5, &t2);
        std::printf ("HOLD: %d steps with the keys up; after all notes off %.5f\n", after - before, t2);
        CHECK (after - before >= 3 && t2 < 1.0e-3f);
    }
    // every preset plays (and its arpeggio, if it has one), finite and in range; flat out too
    {
        int bad = 0;
        for (int i = 0; i < kTg101Presets; ++i)
        {
            auto a = fresh (tg101Preset (i)); float pk = 0; bool ok = true;
            for (int n : { 36, 43, 48, 60 }) { a->noteOn (n, 100, 0); run (*a, 15, &pk, &ok); a->noteOff (n, 0); run (*a, 5, &pk, &ok); }
            if (! ok || pk < 0.02f || pk > 2.0f) { ++bad; std::printf ("  %s: peak %.3f %s\n", tg101PresetName (i), pk, ok ? "" : "NOT FINITE"); }
        }
        auto v = tg101Preset (0);
        v[Res] = 100; v[Drive] = 100; v[Freq] = 18000; v[EnvAmt] = 100; v[SawLvl] = v[PulseLvl] = v[SubLvl] = v[NoiseLvl] = 100; v[Level] = 100;
        auto a = fresh (v); float pk = 0; bool ok = true;
        a->noteOn (24, 127, 0); run (*a, 100, &pk, &ok); a->noteOn (96, 127, 0); run (*a, 100, &pk, &ok);
        std::printf ("presets out of range: %d; flat out: peak %.3f\n", bad, pk);
        CHECK (bad == 0 && ok && pk < 2.0f);
    }
    // in a song: the instrument is "TG 101"; a line of notes plays it, the arpeggio follows the song's tempo
    {
        Instrument in; makeBuiltin (in, kTg101Key);
        CHECK (in.pluginName == "TG 101" && builtinDefaults (kTg101Key).size() == (size_t) Count);
        auto sHeap = std::make_unique<Song> (makeSong()); Song& s = *sHeap;
        makeBuiltin (s.instruments[4], kTg101Key);
        auto v = readBuiltinState (s.instruments[4]); v[ArpMode] = ArpUp; v[ArpRate] = 2; writeBuiltinState (s.instruments[4], v);
        s.tempo = 125; s.speed = 6;
        s.blocks[0] = Block {}; s.blocks[0].lines = 64;
        s.blocks[0].at (0, 0) = Cell { 13, 5, 0, 0 };
        s.sequence = { 0 };
        auto plHeap = std::make_unique<Player>(); Player& pl = *plHeap; pl.setSampleRate (48000); pl.setSong (&s);
        pl.synths().factory = [] (int, const Instrument& in, double sr) { return createBuiltinSynth (in, sr); };
        pl.synths().syncNow (s, 48000);
        pl.playSong (0);
        std::vector<float> L2 (48000 * 2), R2 (L2.size());
        for (size_t a0 = 0; a0 < L2.size(); a0 += 480) pl.render (L2.data() + a0, R2.data() + a0, 480);
        float pk = 0; for (float x : L2) pk = std::max (pk, std::abs (x));
        auto* tg = dynamic_cast<Tg101Synth*> (pl.synths().at (4));
        std::printf ("in the song at 125 BPM: peak %.3f, %d arpeggio steps in 2 s (16 expected)\n", pk, tg ? tg->arpSteps() : -1);
        CHECK (tg != nullptr && pk > 0.02f && tg->arpSteps() >= 15 && tg->arpSteps() <= 18);
    }
}

// (v0.81) PAD: four layers - each with its own keys, velocity zone, start delay - unison, the main filter, SPACE
// (v0.85) PAD's SAMPLE wave: a layer plays a sample - at ROOT its own pitch, an octave up twice as fast; LOOP AUTO / WHOLE
// keep it going with a crossfade over the join; ONE SHOT plays it once; START; old PAD settings untouched
static void testPadSample()
{
    std::printf ("\n== PAD: SAMPLE LAYERS\n");
    using namespace pad;
    const double sr = 48000.0;
    // a 200 Hz sine, 0.25 s, at 48000
    std::vector<int16_t> sine (12030);   // (not a whole number of cycles: a plain jump at the join would click)
    for (size_t i = 0; i < sine.size(); ++i) sine[i] = (int16_t) std::lround (20000.0 * std::sin (2.0 * 3.14159265358979 * 200.0 * (double) i / 48000.0));
    auto setup = [&] (int loopMode, float fade = 25)
    {
        auto v = builtinDefaults (kPadKey);
        v[(size_t) pad::p (0, Wave)] = (float) Sample; v[(size_t) pad::p (0, Unison)] = 1; v[(size_t) pad::p (0, pad::FilterType)] = 0;
        v[(size_t) pad::p (0, Attack)] = 0.5f; v[(size_t) pad::p (0, Sustain)] = 100; v[(size_t) pad::p (0, Release)] = 5;
        v[(size_t) pad::p (1, On)] = 0;
        v[MainType] = 0; v[Chorus] = 0; v[Echo] = 0; v[Reverb] = 0; v[Lfo1Depth] = 0; v[Lfo2Depth] = 0;
        v[(size_t) pad::s (0, SmpLoop)] = (float) loopMode; v[(size_t) pad::s (0, SmpFade)] = fade;
        auto a = std::make_unique<PadSynth>(); a->prepare (sr, 512); a->setValues (v);
        a->setTestSample (sine, 48000.0);
        return a;
    };
    auto pitchOf = [&] (PadSynth& a, int note)
    {
        a.noteOn (note, 127, 0);
        std::vector<float> L (4800), R (4800);
        a.render (L.data(), R.data(), 4800);   // (settle)
        a.render (L.data(), R.data(), 4800);
        int cross = 0;
        for (size_t i = 1; i < L.size(); ++i) if (L[i - 1] < 0 && L[i] >= 0) ++cross;
        a.allNotesOff (0);
        return cross * 10.0;   // (0.1 s)
    };
    {
        auto a = setup (0);
        const double atRoot = pitchOf (*a, 60);
        auto b = setup (0);
        const double up = pitchOf (*b, 72);
        std::printf ("sample at ROOT C-3: %.0f Hz (expect 200); C-4: %.0f Hz (expect 400)\n", atRoot, up);
        CHECK (std::abs (atRoot - 200) <= 20 && std::abs (up - 400) <= 20);
    }
    // LOOP: AUTO (no loop points: the whole) goes on past the end; ONE SHOT stops; a smooth join
    auto tailLevel = [&] (int mode, float* jump)
    {
        auto a = setup (mode);
        a->noteOn (60, 127, 0);
        std::vector<float> L (480), R (480);
        float last = 0, maxStep = 0, late = 0;
        for (int b = 0; b < 200; ++b)   // (2 s - eight times the sample)
        {
            a->render (L.data(), R.data(), 480);
            for (int i = 0; i < 480; ++i)
            {
                if (b > 2) maxStep = std::max (maxStep, std::abs (L[(size_t) i] - last));
                last = L[(size_t) i];
                if (b > 150) late = std::max (late, std::abs (L[(size_t) i]));
            }
        }
        if (jump) *jump = maxStep;
        return late;
    };
    float jumpAuto = 0, jumpWhole = 0;
    const float lAuto = tailLevel (0, &jumpAuto), lWhole = tailLevel (1, &jumpWhole), lOnce = tailLevel (2, nullptr);
    std::printf ("after 1.5 s: AUTO %.3f, WHOLE %.3f, ONE SHOT %.3f; biggest step AUTO %.3f WHOLE %.3f\n", lAuto, lWhole, lOnce, jumpAuto, jumpWhole);
    CHECK (lAuto > 0.03f && lWhole > 0.03f && lOnce == 0.0f);
    CHECK (jumpAuto < 0.01f && jumpWhole < 0.01f);   // (at this level a 200 Hz sine moves at most ~0.002 a sample: no click at the join)
    // its own loop points (AUTO): a loop of whole cycles plays on without a crossfade's dip
    {
        auto a = setup (0, 0);
        a->setTestSample (sine, 48000.0, 2400, 4800);   // (20 cycles)
        a->noteOn (60, 127, 0);
        std::vector<float> L (480), R (480);
        float late = 0, last = 0, step = 0;
        for (int b = 0; b < 100; ++b)
        {
            a->render (L.data(), R.data(), 480);
            for (int i = 0; i < 480; ++i) { if (b > 2) step = std::max (step, std::abs (L[(size_t) i] - last)); last = L[(size_t) i]; if (b > 60) late = std::max (late, std::abs (L[(size_t) i])); }
        }
        std::printf ("its own loop: still playing %.3f, biggest step %.3f\n", late, step);
        CHECK (late > 0.03f && step < 0.01f);
    }
    // nothing loaded: silent, no crash; old PAD settings (WAVE 0-9) don't touch the sample
    {
        auto v = builtinDefaults (kPadKey);
        v[(size_t) pad::p (0, Wave)] = (float) Sample;
        auto a = std::make_unique<PadSynth>(); a->prepare (sr, 512); a->setValues (v);
        a->noteOn (60, 100, 0);
        std::vector<float> L (480), R (480); bool ok = true;
        for (int b = 0; b < 20; ++b) { a->render (L.data(), R.data(), 480); for (float x : L) ok = ok && std::isfinite (x); }
        CHECK (ok);
        const auto& ps = padSynthParams();
        CHECK ((int) ps.size() == pad::Count && std::string (ps[(size_t) pad::s (0, SmpSlot)].text (0)) == "OWN" && std::string (ps[(size_t) pad::s (0, SmpRoot)].text (60)) == "C-3");
    }
}

static void testPadSynth()
{
    std::printf ("\n== PAD (FOUR LAYERS)\n");
    using namespace pad;
    const double sr = 48000.0;
    std::vector<float> L (480), R (480);
    auto fresh = [&] (std::vector<float> v) { auto a = std::make_unique<PadSynth>(); a->prepare (sr, 512); a->setValues (v); return a; };
    auto run = [&] (PadSynth& a, int blocks, float* peak = nullptr, bool* ok = nullptr, float* side = nullptr)
    {
        for (int b = 0; b < blocks; ++b)
        {
            a.render (L.data(), R.data(), 480);
            for (int i = 0; i < 480; ++i)
            {
                if (peak) *peak = std::max (*peak, std::abs (L[(size_t) i]));
                if (ok) *ok = *ok && std::isfinite (L[(size_t) i]) && std::isfinite (R[(size_t) i]);
                if (side) *side = std::max (*side, std::abs (L[(size_t) i] - R[(size_t) i]));
            }
        }
    };
    // the default: two layers, plays, in stereo
    {
        auto a = fresh (padPreset (0)); float pk = 0, side = 0; bool ok = true;
        a->noteOn (60, 100, 0); run (*a, 200, &pk, &ok, &side);
        std::printf ("WARM ANALOG: peak %.3f, stereo difference %.3f, layers A %.2f B %.2f C %.2f\n", pk, side, a->layerLevel (0), a->layerLevel (1), a->layerLevel (2));
        CHECK (ok && pk > 0.05f && pk < 1.5f && side > 0.01f && a->layerLevel (0) > 0.1f && a->layerLevel (1) > 0.1f && a->layerLevel (2) == 0.0f);
    }
    // KEY ranges: SPLIT BASS / PAD - below C-3 layer B, from C-3 up layer A
    {
        auto a = fresh (padPreset (8));
        a->noteOn (48, 100, 0); run (*a, 20);
        const float lowA = a->layerLevel (0), lowB = a->layerLevel (1);
        a->allNotesOff (0); run (*a, 400);
        a->noteOn (72, 100, 0); run (*a, 100);
        std::printf ("split: C-2 plays A %.2f B %.2f; C-4 plays A %.2f B %.2f\n", lowA, lowB, a->layerLevel (0), a->layerLevel (1));
        CHECK (lowA == 0.0f && lowB > 0.1f && a->layerLevel (0) > 0.1f && a->layerLevel (1) == 0.0f);
    }
    // VELOCITY zones: SOFT / HARD
    {
        auto a = fresh (padPreset (9));
        a->noteOn (60, 40, 0); run (*a, 60);
        const float softA = a->layerLevel (0), softB = a->layerLevel (1);
        auto b = fresh (padPreset (9));
        b->noteOn (60, 120, 0); run (*b, 60);
        std::printf ("velocity: soft plays A %.2f B %.2f; hard plays A %.2f B %.2f\n", softA, softB, b->layerLevel (0), b->layerLevel (1));
        CHECK (softA == 0.0f && softB > 0.05f && b->layerLevel (0) > 0.05f && b->layerLevel (1) == 0.0f);
    }
    // DELAY: BELL + PAD - the bell at once, the pad layer only after its 250 ms
    {
        auto a = fresh (padPreset (7));
        a->noteOn (60, 100, 0); run (*a, 10);
        const float bell = a->layerLevel (2), early = a->layerLevel (0);
        run (*a, 100);
        std::printf ("delay: at 100 ms bell %.2f pad %.2f; at 1.1 s pad %.2f\n", bell, early, a->layerLevel (0));
        CHECK (bell > 0.2f && early == 0.0f && a->layerLevel (0) > 0.05f);
    }
    // let go: it fades and stops (no reverb or echo to wait for here)
    {
        auto v = padPreset (0); v[Reverb] = 0; v[Echo] = 0; v[Chorus] = 0;
        auto a = fresh (v);
        a->noteOn (60, 100, 0); run (*a, 100);
        a->noteOff (60, 0); run (*a, 600);
        float tail = 0; run (*a, 10, &tail);
        CHECK (a->voicesPlaying() == 0 && tail < 1.0e-3f);
    }
    // every preset, a six-note chord: finite and in range; twenty notes: still 12 voices at most; and fast enough
    {
        int bad = 0;
        for (int i = 0; i < kPadPresets; ++i)
        {
            auto a = fresh (padPreset (i)); float pk = 0; bool ok = true;
            for (int n : { 48, 55, 60, 63, 67, 72 }) a->noteOn (n, 100, 0);
            run (*a, 150, &pk, &ok);
            if (! ok || pk < 0.02f || pk > 2.0f) { ++bad; std::printf ("  %s: peak %.3f %s\n", padPresetName (i), pk, ok ? "" : "NOT FINITE"); }
        }
        auto v = padPreset (0);
        for (int l = 0; l < kLayers; ++l) { v[(size_t) pad::p (l, On)] = 1; v[(size_t) pad::p (l, Unison)] = 7; }
        auto a = fresh (v);
        for (int n = 0; n < 20; ++n) a->noteOn (40 + n * 2, 100, 0);
        const auto t0 = std::chrono::steady_clock::now();
        run (*a, 100);
        const double ms = std::chrono::duration<double, std::milli> (std::chrono::steady_clock::now() - t0).count();
        std::printf ("presets out of range: %d; 12 notes x 4 layers x 7 voices: %d playing, 1 s rendered in %.0f ms\n", bad, a->voicesPlaying(), ms);
        CHECK (bad == 0 && a->voicesPlaying() <= 12);
    }
    // its tabs: LAYER A..D, FILTER + LFOS, SPACE (the page's own tabs come from the sections)
    {
        std::vector<std::string> tabs;
        for (const auto& q : padSynthParams())
        {
            const std::string sec = q.section;
            const auto t = sec.substr (0, sec.find ('>'));
            if (sec.find ('>') != std::string::npos && std::find (tabs.begin(), tabs.end(), t) == tabs.end()) tabs.push_back (t);
        }
        CHECK (tabs.size() == 8 && padSynthParams().size() == (size_t) Count && builtinDefaults (kPadKey).size() == (size_t) Count);
        const SynthParam key { "K", "", 24, 119, 60, 2, "NOTE", "" };
        CHECK (key.text (60) == "C-3");
    }
}

// (v0.82) REESE, deeper: presets, the wobble locked to the tempo and restarting with each note, every filter and drive
// type, the phaser and flanger, MONO BASS
static void testReeseDeep()
{
    std::printf ("\n== REESE (v0.82: MORE TO TWIST)\n");
    using namespace reese;
    const double sr = 48000.0;
    std::vector<float> L (480), R (480);
    auto fresh = [&] (std::vector<float> v) { auto a = std::make_unique<ReeseSynth>(); a->prepare (sr, 512); a->setValues (v); return a; };
    auto run = [&] (ReeseSynth& a, int blocks, float* peak = nullptr, bool* ok = nullptr)
    {
        for (int b = 0; b < blocks; ++b)
        {
            a.render (L.data(), R.data(), 480);
            for (int i = 0; i < 480; ++i)
            {
                if (peak) *peak = std::max (*peak, std::abs (L[(size_t) i]));
                if (ok) *ok = *ok && std::isfinite (L[(size_t) i]) && std::isfinite (R[(size_t) i]);
            }
        }
    };
    // every preset plays, finite, in range
    {
        int bad = 0;
        for (int i = 0; i < kReesePresets; ++i)
        {
            auto a = fresh (reesePreset (i)); float pk = 0; bool ok = true;
            for (int nn : { 36, 41, 43 }) { a->noteOn (nn, 110, 0); run (*a, 40, &pk, &ok); a->noteOff (nn, 0); run (*a, 5, &pk, &ok); }
            if (! ok || pk < 0.02f || pk > 2.0f) { ++bad; std::printf ("  %s: peak %.3f %s\n", reesePresetName (i), pk, ok ? "" : "NOT FINITE"); }
        }
        std::printf ("presets out of range: %d of %d\n", bad, kReesePresets);
        CHECK (bad == 0 && reeseParams().size() == (size_t) Count);
    }
    // the WOBBLE synced: 1/4 at 120 BPM is 2 cycles a second - count the cutoff's peaks over 2 s
    {
        auto v = reesePreset (0); v[WobbleDepth] = 80; v[WobSync] = 3; v[EnvAmount] = 0; v[WobShape] = 0;
        auto a = fresh (v);
        auto songHeap = std::make_unique<Song>(); Song& song = *songHeap; song.tempo = 120; song.speed = 6; a->updateSong (song);
        a->noteOn (36, 100, 0);
        int peaks = 0; float prev2 = 0, prev1 = 0;
        for (int b = 0; b < 200; ++b)
        {
            a->render (L.data(), R.data(), 480);
            const float c = a->cutoffNow();
            if (b > 1 && prev1 > prev2 && prev1 > c) ++peaks;
            prev2 = prev1; prev1 = c;
        }
        std::printf ("wobble 1/4 at 120 BPM: %d peaks in 2 s\n", peaks);
        CHECK (peaks >= 3 && peaks <= 5);
    }
    // RESTART: EACH NOTE - every note's wobble starts at the same place
    {
        auto v = reesePreset (0); v[WobbleDepth] = 80; v[WobbleRate] = 1.3f; v[WobRetrig] = 1; v[EnvAmount] = 0; v[Mode] = Retrigger;
        auto a = fresh (v);
        a->noteOn (36, 100, 0); a->render (L.data(), R.data(), 32); const float c1 = a->cutoffNow();
        run (*a, 37); a->noteOff (36, 0); run (*a, 3);
        a->noteOn (38, 100, 0); a->render (L.data(), R.data(), 32); const float c2 = a->cutoffNow();
        std::printf ("wobble restarts with each note: cutoff %.0f / %.0f Hz\n", c1, c2);
        CHECK (std::abs (c1 - c2) < c1 * 0.05f);
    }
    // every filter type, drive type, the phaser and flanger: finite and in range
    {
        int bad = 0;
        for (int f = 0; f < 5; ++f)
            for (int d = 0; d < 5; ++d)
            {
                auto v = reesePreset (0); v[FilterMode] = (float) f; v[DriveType] = (float) d; v[Drive] = 80; v[Resonance] = 90; v[FilterDrive] = 80;
                v[PhaserMix] = d == 1 ? 100.0f : 0.0f; v[FlangeMix] = d == 2 ? 100.0f : 0.0f; v[FlangeFb] = 95; v[PhaserFb] = 95; v[Squash] = 100;
                auto a = fresh (v); float pk = 0; bool ok = true;
                a->noteOn (36, 127, 0); run (*a, 60, &pk, &ok);
                if (! ok || pk > 2.0f || pk < 0.005f) { ++bad; std::printf ("  filter %d drive %d: peak %.3f\n", f, d, pk); }
            }
        std::printf ("filter x drive types out of range: %d of 25\n", bad);
        CHECK (bad == 0);
    }
    // MONO BASS: the low end the same in both sides
    {
        auto side = [&] (float hz)
        {
            auto v = reesePreset (0); v[Spread] = 100; v[Voices] = 7; v[Detune] = 40; v[MonoBass] = hz; v[Cutoff] = 400;
            auto a = fresh (v);
            a->noteOn (31, 100, 0); run (*a, 20);
            float lp = 0, e = 0;
            for (int b = 0; b < 50; ++b) { a->render (L.data(), R.data(), 480); for (int i = 0; i < 480; ++i) { lp += ((L[(size_t) i] - R[(size_t) i]) - lp) * 0.01f; e += lp * lp; } }
            return e;
        };
        const float off = side (0), on = side (250);
        std::printf ("low side energy: MONO BASS off %.4f, at 250 Hz %.4f\n", off, on);
        CHECK (on < off * 0.2f);
    }
}

// (v0.83) SUB, deeper: presets, the filter's envelope, the CLICK, the LFO synced, every drive type, the high-pass
static void testSubDeep()
{
    std::printf ("\n== SUB (v0.83: DEEPER)\n");
    using namespace sub;
    const double sr = 48000.0;
    std::vector<float> L (480), R (480);
    auto fresh = [&] (std::vector<float> v) { auto a = std::make_unique<SubSynth>(); a->prepare (sr, 512); a->setValues (v); return a; };
    auto run = [&] (SubSynth& a, int blocks, float* peak = nullptr, bool* ok = nullptr)
    {
        for (int b = 0; b < blocks; ++b)
        {
            a.render (L.data(), R.data(), 480);
            for (float x : L) { if (peak) *peak = std::max (*peak, std::abs (x)); if (ok) *ok = *ok && std::isfinite (x); }
        }
    };
    {
        int bad = 0;
        for (int i = 0; i < kSubPresets; ++i)
        {
            auto a = fresh (subPreset (i)); float pk = 0; bool ok = true;
            for (int nn : { 33, 36, 40 }) { a->noteOn (nn, 110, 0); run (*a, 30, &pk, &ok); a->noteOff (nn, 0); run (*a, 10, &pk, &ok); }
            if (! ok || pk < 0.05f || pk > 1.5f) { ++bad; std::printf ("  %s: peak %.3f\n", subPresetName (i), pk); }
        }
        for (int d = 0; d < 5; ++d)
        {
            auto v = subPreset (0); v[Drive] = 90; v[DriveType] = (float) d; v[Resonance] = 100; v[ToneEnv] = 100; v[Tone] = 300;
            auto a = fresh (v); float pk = 0; bool ok = true;
            a->noteOn (36, 127, 0); run (*a, 40, &pk, &ok);
            if (! ok || pk > 1.5f || pk < 0.02f) { ++bad; std::printf ("  drive %d: peak %.3f\n", d, pk); }
        }
        std::printf ("presets and drive types out of range: %d\n", bad);
        CHECK (bad == 0 && builtinParams (kSubKey).size() == (size_t) Count);
    }
    // the filter's envelope: open at the attack, closing over ENV DECAY
    {
        auto v = subPreset (0); v[Tone] = 200; v[ToneEnv] = 80; v[ToneDecay] = 150;
        auto a = fresh (v);
        a->noteOn (36, 100, 0); a->render (L.data(), R.data(), 32);
        const float early = a->toneNow();
        run (*a, 60);
        std::printf ("filter envelope: %.0f Hz at the attack, %.0f Hz after 0.6 s\n", early, a->toneNow());
        CHECK (early > 1500.0f && a->toneNow() < 260.0f);
    }
    // the CLICK: brighter right at the attack (more change sample to sample)
    {
        auto edge = [&] (float click)
        {
            auto v = subPreset (0); v[Click] = click; v[ClickTone] = 2000;
            auto a = fresh (v); a->noteOn (36, 100, 0); a->render (L.data(), R.data(), 240);
            float d = 0; for (int i = 1; i < 240; ++i) d += std::abs (L[(size_t) i] - L[(size_t) i - 1]);
            return d;
        };
        const float plain = edge (0), clicked = edge (80);
        std::printf ("attack's first 5 ms, sample-to-sample change: %.3f plain, %.3f with CLICK\n", plain, clicked);
        CHECK (clicked > plain * 3.0f);
    }
    // the LFO synced to 1/4 at 120 BPM on the level: two dips a second
    {
        auto v = subPreset (0); v[LfoTarget] = LLevel; v[LfoDepth] = 100; v[LfoSync] = 3;
        auto a = fresh (v); auto songHeap = std::make_unique<Song>(); Song& song = *songHeap; song.tempo = 120; song.speed = 6; a->updateSong (song);
        a->noteOn (45, 100, 0); run (*a, 10);
        int dips = 0; bool low = false;
        for (int b = 0; b < 200; ++b)
        {
            a->render (L.data(), R.data(), 480);
            float pk = 0; for (float x : L) pk = std::max (pk, std::abs (x));
            if (! low && pk < 0.05f) { ++dips; low = true; }
            if (pk > 0.2f) low = false;
        }
        std::printf ("LFO 1/4 at 120 BPM on the level: %d dips in 2 s\n", dips);
        CHECK (dips >= 3 && dips <= 5);
    }
}

// (v0.83) RAVE, deeper: the layered presets, a LAYER under the sound, STRUM, every new control at its extreme
static void testRaveDeep()
{
    std::printf ("\n== RAVE (v0.83: DEEPER)\n");
    using namespace rave;
    const double sr = 48000.0;
    std::vector<float> L (480), R (480);
    auto fresh = [&] (std::vector<float> v) { auto a = std::make_unique<RaveSynth>(); a->prepare (sr, 512); a->setValues (v); return a; };
    auto run = [&] (RaveSynth& a, int blocks, float* peak = nullptr, bool* ok = nullptr)
    {
        for (int b = 0; b < blocks; ++b)
        {
            a.render (L.data(), R.data(), 480);
            for (int i = 0; i < 480; ++i) { if (peak) *peak = std::max (*peak, std::abs (L[(size_t) i])); if (ok) *ok = *ok && std::isfinite (L[(size_t) i]) && std::isfinite (R[(size_t) i]); }
        }
    };
    {
        int bad = 0;
        for (int i = 0; i < kRaveLayered; ++i)
        {
            auto a = fresh (raveLayered (i)); float pk = 0; bool ok = true;
            for (int nn : { 60, 63, 67 }) { a->noteOn (nn, 110, 0); run (*a, 30, &pk, &ok); a->noteOff (nn, 0); run (*a, 10, &pk, &ok); }
            if (! ok || pk < 0.02f || pk > 1.6f) { ++bad; std::printf ("  %s: peak %.3f\n", raveLayeredName (i), pk); }
        }
        // every control at its far end
        auto v = ravePreset (Stab);
        v[Layer] = 1 + Mentasm; v[LayerLevel] = 100; v[LayerOctave] = 2; v[Inversion] = 3; v[ChordSpread] = 100; v[Strum] = 200;
        v[rave::FilterType] = 1; v[KeyTrack] = 100; v[PitchAmount] = 24; v[Glide] = 1000; v[VibDepth] = 100; v[Drive] = 100; v[Crush] = 100;
        v[EchoFeedback] = 95; v[Width] = 150; v[Resonance] = 100;
        auto a = fresh (v); float pk = 0; bool ok = true;
        for (int nn : { 48, 72 }) { a->noteOn (nn, 127, 0); run (*a, 40, &pk, &ok); }
        std::printf ("layered presets out of range: %d; everything flat out: peak %.3f\n", bad, pk);
        CHECK (bad == 0 && ok && pk < 1.6f && raveParams().size() == (size_t) Count);
    }
    // a LAYER under the sound: louder, the same voices
    {
        auto plain = fresh (ravePreset (Bleep)); float a1 = 0;
        plain->noteOn (60, 100, 0); run (*plain, 10, &a1);
        auto v = ravePreset (Bleep); v[Layer] = 1 + Organ; v[LayerLevel] = 100;
        auto lay = fresh (v); float a2 = 0;
        lay->noteOn (60, 100, 0); run (*lay, 10, &a2);
        std::printf ("BLEEP %.3f; with an ORGAN layer %.3f (voices %d / %d)\n", a1, a2, plain->voicesPlaying(), lay->voicesPlaying());
        CHECK (a2 > a1 * 1.2f && plain->voicesPlaying() == lay->voicesPlaying());
    }
    // STRUM: a chord's notes one after another - the first 10 ms quieter than with no strum
    {
        auto early = [&] (float strum)
        {
            auto v = ravePreset (Stab); v[Strum] = strum; v[Chord] = 3;
            auto a = fresh (v); a->noteOn (60, 100, 0);
            float pk = 0; run (*a, 1, &pk); return pk;
        };
        const float all = early (0), strummed = early (150);
        std::printf ("first 10 ms of a MIN 7: %.3f at once, %.3f strummed\n", all, strummed);
        CHECK (strummed < all * 0.85f);
    }
}

// (v0.84) MORPH, deeper: its presets, FILTER 2 in series and parallel, the LFO synced, RANDOM, everything flat out
static void testMorphDeep()
{
    std::printf ("\n== MORPH (v0.84: DEEPER)\n");
    using namespace msyn;
    std::vector<float> L (480), R (480);
    auto fresh = [&] (std::vector<float> v) { auto a = std::make_unique<MorphSynth>(); a->prepare (48000, 512); a->setValues (v); return a; };
    auto run = [&] (MorphSynth& a, int blocks, float* peak = nullptr, bool* ok = nullptr)
    {
        for (int b = 0; b < blocks; ++b)
        {
            a.render (L.data(), R.data(), 480);
            for (int i = 0; i < 480; ++i) { if (peak) *peak = std::max (*peak, std::abs (L[(size_t) i])); if (ok) *ok = *ok && std::isfinite (L[(size_t) i]) && std::isfinite (R[(size_t) i]); }
        }
    };
    int bad = 0;
    for (int i = 0; i < kMorphPresets; ++i)
    {
        auto a = fresh (morphPreset (i)); float pk = 0; bool ok = true;
        for (int nn : { 48, 55, 60 }) { a->noteOn (nn, 110, 0); run (*a, 30, &pk, &ok); a->noteOff (nn, 0); run (*a, 10, &pk, &ok); }
        if (! ok || pk < 0.02f || pk > 1.6f) { ++bad; std::printf ("  %s: peak %.3f\n", morphPresetName (i), pk); }
    }
    for (int route = 0; route < 3; ++route)
    {
        auto v = morphPreset (0); v[Route2] = (float) route; v[Model2] = 10; v[Emphasis] = 100; v[Drive] = 100; v[SubLevel] = 100; v[NoiseLevel] = 100;
        v[PitchEnv] = 24; v[Glide] = 1000; v[MorphRandom] = 100; v[EchoFeedback] = 95; v[Width] = 150; v[LfoSync] = 5; v[LfoShape] = 4; v[LfoDepth] = 100;
        auto a = fresh (v); float pk = 0; bool ok = true;
        for (int nn : { 36, 72 }) { a->noteOn (nn, 127, 0); run (*a, 40, &pk, &ok); }
        if (! ok || pk > 1.6f || pk < 0.01f) { ++bad; std::printf ("  route %d flat out: peak %.3f\n", route, pk); }
    }
    // RANDOM: two notes of the same key sit at different morphs
    {
        auto v = morphPreset (0); v[MorphRandom] = 100; v[EnvAmount] = 0; v[LfoDepth] = 0; v[Morph] = 50; v[VelMorph] = 0;
        auto a = fresh (v);
        a->noteOn (60, 100, 0); run (*a, 2); const float m1 = a->morphOf (0);
        a->noteOn (64, 100, 0); run (*a, 2);
        float m2 = -1; for (int k = 1; k < 16; ++k) if (a->morphOf (k) > 0) m2 = a->morphOf (k);
        std::printf ("RANDOM: one note at %.2f, the next at %.2f\n", m1, m2);
        CHECK (std::abs (m1 - m2) > 0.01f);
    }
    std::printf ("presets and flat-out settings out of range: %d\n", bad);
    CHECK (bad == 0 && morphSynthParams().size() == (size_t) Count);
}

// (v0.84) GRANULAR, deeper: presets, every window, the scale, shimmer, synced S&H, echo - finite and in range
// (NEW-006: the peak >= 0.01 check is what caught GRANULAR falling silent in the -O1 sanitizer builds)
static void testGrainDeep()
{
    std::printf ("\n== GRANULAR (v0.84: DEEPER)\n");
    using namespace grain;
    std::vector<float> L (480), R (480);
    int bad = 0;
    for (int i = 0; i < kGrainPresets + 5; ++i)
    {
        auto v = grainPreset (std::min (i, kGrainPresets - 1));
        if (i >= kGrainPresets) { v[Window] = (float) (i - kGrainPresets); v[Shimmer] = 100; v[Scale] = 3; v[PitchSpread] = 24; v[Echo] = 100; v[EchoFeedback] = 95; v[Width] = 150; v[Lfo1Shape] = 4; v[Lfo1Sync] = 5; v[Lfo1Depth] = 100; v[Density] = 120; }
        GrainSynth a; a.prepare (48000, 512); a.setValues (v);
        float pk = 0; bool ok = true;
        for (int nn : { 48, 60, 67 }) a.noteOn (nn, 110, 0);
        for (int b = 0; b < 150; ++b) { a.render (L.data(), R.data(), 480); for (int k = 0; k < 480; ++k) { pk = std::max (pk, std::abs (L[(size_t) k])); ok = ok && std::isfinite (L[(size_t) k]) && std::isfinite (R[(size_t) k]); } }
        if (! ok || pk < 0.01f || pk >= 2.0f) { ++bad; std::printf ("  %s%s: peak %.3f\n", grainPresetName (std::min (i, kGrainPresets - 1)), i >= kGrainPresets ? " (flat out)" : "", pk); }
    }
    std::printf ("presets and extremes out of range: %d\n", bad);
    CHECK (bad == 0 && builtinParams (kGrainKey).size() == (size_t) Count);
}

// (v0.92) 808 and 909: every key a drum that sounds and dies away; the closed hat chokes the open one
static void testDrumSynth()
{
    std::printf ("\n== 808 / 909 DRUMS\n");
    const double sr = 48000.0;
    for (int m = 0; m < 2; ++m)
    {
        const bool n9 = m == 1;
        CHECK (drumParams (n9).size() == (size_t) (drumSlots (n9) * drums::PerDrum + drums::OutCount));
        CHECK (builtinParams (n9 ? kDrum909Key : kDrum808Key).size() == drumParams (n9).size());
        Instrument in; makeBuiltin (in, n9 ? kDrum909Key : kDrum808Key);
        CHECK (in.pluginName == (n9 ? "909" : "808"));
        auto syn = createBuiltinSynth (in, sr);
        CHECK (syn != nullptr);
        int sounded = 0;
        for (int s = 0; s < 12; ++s)
        {
            DrumSynth d (n9); d.prepare (sr, 512);
            std::vector<float> L (480), R (480);
            d.noteOn (36 + s, 127, 0);
            float pk = 0; bool ok = true;
            for (int b = 0; b < 100; ++b) { d.render (L.data(), R.data(), 480); for (int i = 0; i < 480; ++i) { pk = std::max (pk, std::abs (L[i]) + std::abs (R[i])); ok = ok && std::isfinite (L[i]); } }
            if (pk > 0.05f && ok) ++sounded;
            for (int b = 0; b < 500; ++b) d.render (L.data(), R.data(), 480);   // (5 s more)
            bool any = false; for (int k = 0; k < 12; ++k) any = any || d.sounding (k);
            CHECK (! any);
        }
        std::printf ("%s: %d of 12 keys sound\n", n9 ? "909" : "808", sounded);
        CHECK (sounded == 12);   // (the 909's B: its kick)
        // the choke, and a soft note quieter than a hard one (ACCENT)
        DrumSynth d (n9); d.prepare (sr, 512);
        std::vector<float> L (480), R (480);
        d.noteOn (55, 127, 0); d.render (L.data(), R.data(), 480);   // G: open hat
        CHECK (d.sounding (7));
        d.noteOn (53, 127, 0); for (int b = 0; b < 3; ++b) d.render (L.data(), R.data(), 480);   // F: closed hat
        CHECK (! d.sounding (7));
        auto peakOf = [&] (int vel) { DrumSynth e (n9); e.prepare (sr, 512); e.noteOn (38, vel, 0); float pk = 0;
                                      for (int b = 0; b < 20; ++b) { e.render (L.data(), R.data(), 480); for (float x : L) pk = std::max (pk, std::abs (x)); } return pk; };
        const float hard = peakOf (127), soft = peakOf (40);
        std::printf ("snare: hard %.3f, soft %.3f\n", hard, soft);
        CHECK (soft < hard * 0.75f && soft > 0.0f);
    }
}

// (v0.79) every built-in synth, any settings, notes on and off in any order (as keys and the pattern give them): once
// every key is up, it goes quiet - no envelope left hanging
static void testNoStuckNotes()
{
    std::printf ("\n== NO STUCK NOTES\n");
    const char* keys[] = { kSubKey, kReeseKey, kRaveKey, kRomKey, kMorphKey, kGrainKey, kAcidKey, kPadKey, kDrum808Key, kDrum909Key, kTg101Key };
    std::mt19937 rng (79);
    std::uniform_real_distribution<float> u (0, 1);
    int stuck = 0;
    for (auto* key : keys)
        for (int trial = 0; trial < 4; ++trial)
        {
            Instrument in; makeBuiltin (in, key);
            auto vals = builtinDefaults (key);
            const auto& ps = builtinParams (key);
            for (size_t i = 0; i < ps.size(); ++i)
            {
                const std::string n = ps[i].name;
                const bool tail = n == "RELEASE" || n == "HOLD" || n.find ("ECHO") != std::string::npos || n == "REVERB" || n == "SIZE" || n == "FEEDBACK";
                if (! tail && u (rng) < 0.5f) vals[i] = ps[i].toValue (u (rng));
            }
            writeBuiltinState (in, vals);
            auto s = createBuiltinSynth (in, 48000);
            std::vector<float> L (512), R (512);
            std::vector<int> down;
            for (int blk = 0; blk < 200; ++blk)
            {
                int last = 0;
                for (int e = (int) (u (rng) * 4); e > 0; --e)
                {
                    const int off = last + (int) (u (rng) * (float) (511 - last)); last = off;
                    if (down.empty() || u (rng) < 0.5f) { const int n = 36 + (int) (u (rng) * 36); s->noteOn (n, 1 + (int) (u (rng) * 126), off); down.push_back (n); }
                    else { const size_t k = (size_t) (u (rng) * (float) down.size()) % down.size(); s->noteOff (down[k], off); down.erase (down.begin() + (long) k); }
                }
                s->render (L.data(), R.data(), 512);
            }
            for (int n : down) s->noteOff (n, 0);
            for (int blk = 0; blk < 48000 * 15 / 512; ++blk) s->render (L.data(), R.data(), 512);
            float tail = 0;
            for (int blk = 0; blk < 10; ++blk) { std::fill (L.begin(), L.end(), 0.0f); s->render (L.data(), R.data(), 512); for (float x : L) tail = std::max (tail, std::abs (x)); }
            if (! (tail < 0.001f)) { ++stuck; std::printf ("%s (try %d): still sounding %.4f\n", key, trial, tail); }
        }
    std::printf ("stuck: %d of %d\n", stuck, (int) std::size (keys) * 4);
    CHECK (stuck == 0);
}

// (v0.88) OVERSAMPLING: a drive on a high note made harmonics past 24 kHz that folded back down as a whistle (a 15 kHz
// tone through a hard drive: its 3rd harmonic, 45 kHz, lands at 3 kHz). At 4x it's taken off first; plain tones pass
static void testOversampling()
{
    std::printf ("\n== OVERSAMPLING (no whistle from the drives)\n");
    auto goertzel = [] (const std::vector<float>& x, double hz)
    {
        const double w = 2.0 * 3.14159265358979 * hz / 48000.0, c = 2.0 * std::cos (w);
        double s1 = 0, s2 = 0;
        for (float v : x) { const double s0 = v + c * s1 - s2; s2 = s1; s1 = s0; }
        return std::sqrt (s1 * s1 + s2 * s2 - c * s1 * s2) / (double) x.size() * 2.0;
    };
    const int n = 48000;
    std::vector<float> plain ((size_t) n), over ((size_t) n), pass ((size_t) n);
    Oversampler os, os2;
    for (int i = 0; i < n; ++i)
    {
        const float x = 0.9f * (float) std::sin (2.0 * 3.14159265358979 * 15000.0 * i / 48000.0);
        plain[(size_t) i] = std::tanh (4.0f * x);
        over[(size_t) i] = os.process (x, [] (float v) { return std::tanh (4.0f * v); });
        pass[(size_t) i] = os2.process ((float) std::sin (2.0 * 3.14159265358979 * 1000.0 * i / 48000.0), [] (float v) { return v; });
    }
    const double aPlain = goertzel (plain, 3000.0), aOver = goertzel (over, 3000.0);
    const double keep = goertzel (over, 15000.0), thru = goertzel (pass, 1000.0);
    std::printf ("the fold-back at 3 kHz: %.1f dB plain, %.1f dB at 4x; the 15 kHz tone %.2f; a 1 kHz tone through %.3f\n",
                 20 * std::log10 (aPlain + 1e-12), 20 * std::log10 (aOver + 1e-12), keep, thru);
    CHECK (aOver < aPlain * 0.03 && keep > 0.8 && std::abs (thru - 1.0) < 0.01);
}

// (v0.88) RINGING: every built-in synth, any settings (resonance, drive, filters at their extremes), played by the song -
// notes, OFFs, chords, retriggers, note cuts, the same instrument on several tracks - then OFF on every track: within
// 20 seconds it's quiet. When one isn't, the control that does it is found (each setting put back in turn)
static float ringTail (const char* key, const std::vector<float>& vals, uint32_t seed, bool stopIt)
{
    auto sHeap = std::make_unique<Song> (makeSong()); Song& s = *sHeap;
    makeBuiltin (s.instruments[4], key);
    writeBuiltinState (s.instruments[4], vals);
    s.blocks[0] = Block {}; s.blocks[0].lines = 64;
    std::mt19937 rng (seed);
    std::uniform_real_distribution<float> u (0, 1);
    for (int l = 0; l < 56; ++l)
        for (int tr = 0; tr < 3; ++tr)
        {
            if (u (rng) < 0.35f)
            {
                Cell c { (uint8_t) (u (rng) < 0.2f ? kNoteOff : 13 + (int) (u (rng) * 36)), 5, 0, 0 };
                const float r = u (rng);
                if (r < 0.1f) { c.cmd = 0xC; c.param = (uint8_t) (u (rng) * 64); }
                else if (r < 0.15f) { c.cmd = 0xE; c.param = (uint8_t) (0xC0 + (int) (u (rng) * 5)); }   // (note cut)
                else if (r < 0.2f) { c.cmd = 0xE; c.param = (uint8_t) (0x90 + 1 + (int) (u (rng) * 3)); }  // (retrigger)
                else if (r < 0.25f) { c.cmd = 0xE; c.param = (uint8_t) (0xD0 + (int) (u (rng) * 5)); }   // (note delay)
                s.blocks[0].at (l, tr) = c;
            }
        }
    for (int tr = 0; tr < 3; ++tr) s.blocks[0].at (57, tr) = Cell { kNoteOff, 0, 0, 0 };
    s.sequence = { 0 };
    auto pHeap = std::make_unique<Player>(); Player& p = *pHeap; p.setSampleRate (48000); p.setSong (&s);
    p.synths().factory = [] (int, const Instrument& in, double sr) { return createBuiltinSynth (in, sr); };
    p.synths().syncNow (s, 48000);
    p.playBlock (0);
    std::vector<float> L (480), R (480);
    // to line 60 (64 lines at speed 6, 125 BPM: 7.68 s), then stop or let it loop round to the top (no: block mode loops)
    for (int b = 0; b < 48000 * 7 / 480 + 30; ++b) p.render (L.data(), R.data(), 480);
    if (stopIt) p.stop();
    else
    {
        // the last lines are empty after the OFFs: keep playing those, then stop the clock (as at the song's end)
        p.stop();
    }
    for (int b = 0; b < 48000 * 20 / 480; ++b) p.render (L.data(), R.data(), 480);
    float tail = 0;
    for (int b = 0; b < 20; ++b) { p.render (L.data(), R.data(), 480); for (size_t i = 0; i < 480; ++i) tail = std::max ({ tail, std::abs (L[i]), std::abs (R[i]) }); }
    return tail;
}

static void testNoRinging()
{
    std::printf ("\n== NO RINGING (the song, any settings)\n");
    const char* keys[] = { kSubKey, kReeseKey, kRaveKey, kRomKey, kMorphKey, kGrainKey, kAcidKey, kPadKey, kTg101Key };
    std::mt19937 rng (88);
    std::uniform_real_distribution<float> u (0, 1);
    int ringing = 0, runs = 0;
    for (auto* key : keys)
        for (int trial = 0; trial < 12; ++trial)
        {
            const auto def = builtinDefaults (key);
            const auto& ps = builtinParams (key);
            auto vals = def;
            for (size_t i = 0; i < ps.size(); ++i)
            {
                // (an echo at 95% feedback or an 8-second release is meant to go on: those stay as they are)
                const std::string n = ps[i].name;
                if (n == "RELEASE" || n == "HOLD" || n.find ("ECHO") != std::string::npos || n == "REVERB" || n == "SIZE" || n == "FEEDBACK") continue;
                if (u (rng) < 0.5f) vals[i] = ps[i].toValue (u (rng));
                if (trial % 3 == 0 && u (rng) < 0.3f) vals[i] = ps[i].toValue (u (rng) < 0.5f ? 0.0f : 1.0f);   // (extremes)
            }
            ++runs;
            const float tail = ringTail (key, vals, (uint32_t) (trial * 31 + 7), trial % 2 == 0);
            if (tail < 0.0005f) continue;
            ++ringing;
            // which control: put each changed one back to its default; the one that stops it is it
            std::string who;
            for (size_t i = 0; i < ps.size(); ++i)
            {
                if (vals[i] == def[i]) continue;
                auto v2 = vals; v2[i] = def[i];
                if (ringTail (key, v2, (uint32_t) (trial * 31 + 7), trial % 2 == 0) < 0.0005f)
                {
                    char buf[96]; std::snprintf (buf, sizeof (buf), " %s=%s", ps[i].name, ps[i].text (vals[i]).c_str());
                    who += buf;
                }
            }
            std::printf ("%s (try %d): still sounding %.4f after 20 s - %s\n", key, trial, tail, who.empty() ? "(no one control)" : who.c_str());
            if (who.empty())
                for (size_t i = 0; i < ps.size(); ++i)
                    if (vals[i] != def[i]) std::printf ("    %s %s = %s\n", ps[i].section, ps[i].name, ps[i].text (vals[i]).c_str());
        }
    std::printf ("ringing: %d of %d\n", ringing, runs);
    CHECK (ringing == 0);
}

static void testMorphSynth()
{
    std::printf ("\n== MORPH SYNTH\n");
    const double sr = 48000;
    for (int i = 0; i < kMorphPresets; ++i)
    {
        MorphSynth s; s.prepare (sr, 512); s.setValues (morphPreset (i));
        std::vector<float> L ((size_t) sr * 6), R (L.size());
        s.noteOn (48, 110, 0);
        s.render (L.data(), R.data(), 48000);
        s.noteOff (48, 0);
        s.render (L.data() + 48000, R.data() + 48000, (int) L.size() - 48000);
        float pk = 0, tail = 0, first = 0; bool ok = true;
        for (size_t k = 0; k < L.size(); ++k) { ok = ok && std::isfinite (L[k]); pk = std::max (pk, std::abs (L[k])); }
        for (size_t k = 0; k < 4; ++k) first = std::max (first, std::abs (L[k]));
        for (size_t k = L.size() - 4800; k < L.size(); ++k) tail = std::max (tail, std::abs (L[k]));
        std::printf ("%-13s peak %.3f, first samples %.4f, after release %.4f, voices %d\n", morphPresetName (i), pk, first, tail, s.voicesPlaying());
        CHECK (ok && pk > 0.03f && pk < 1.5f && first < 0.05f && tail < 0.01f);
    }
    // the MORPH envelope moves the filter: VOWEL PAD's MORPH opens over its attack
    {
        MorphSynth s; s.prepare (sr, 512); s.setValues (morphPreset (0));
        std::vector<float> L (480), R (480);
        s.noteOn (60, 64, 0); s.render (L.data(), R.data(), 480);
        const float early = s.morphOf (0);
        for (int k = 0; k < 60; ++k) s.render (L.data(), R.data(), 480);
        const float later = s.morphOf (0);
        std::printf ("MORPH ENV: at 10 ms %.2f, at 0.6 s %.2f\n", early, later);
        CHECK (early < 0.1f && later > 0.5f);
    }
    // CHORD and POLY
    {
        auto v = morphPreset (0); v[msyn::Chord] = 3;
        MorphSynth s; s.prepare (sr, 512); s.setValues (v);
        std::vector<float> L (480), R (480);
        s.noteOn (60, 100, 0); s.noteOn (67, 100, 0); s.render (L.data(), R.data(), 480);
        CHECK (s.voicesPlaying() == 8);
    }
    Instrument in; makeBuiltin (in, kMorphKey);
    CHECK (in.pluginName == "MORPH" && readBuiltinState (in).size() == (size_t) msyn::Count);
}

// ---- ROM (v0.77): multisamples from WAVs (with their smpl root and loop), four tones
namespace
{
    // a WAV in memory: 16-bit mono, with a smpl chunk (root, one loop) if root >= 0
    std::vector<uint8_t> makeWav (const std::vector<int16_t>& d, int rate, int root, int ls, int le, int bits = 16, int ch = 1)
    {
        std::vector<uint8_t> w;
        auto u32 = [&] (uint32_t v) { for (int i = 0; i < 4; ++i) w.push_back ((uint8_t) (v >> (8 * i))); };
        auto u16 = [&] (uint16_t v) { w.push_back ((uint8_t) v); w.push_back ((uint8_t) (v >> 8)); };
        auto tag = [&] (const char* t) { for (int i = 0; i < 4; ++i) w.push_back ((uint8_t) t[i]); };
        tag ("RIFF"); u32 (0); tag ("WAVE");
        tag ("fmt "); u32 (16); u16 (1); u16 ((uint16_t) ch); u32 ((uint32_t) rate); u32 ((uint32_t) (rate * ch * bits / 8)); u16 ((uint16_t) (ch * bits / 8)); u16 ((uint16_t) bits);
        if (root >= 0)
        {
            tag ("smpl"); u32 (60);
            u32 (0); u32 (0); u32 (1000000000u / (uint32_t) rate); u32 ((uint32_t) root); u32 (0); u32 (0); u32 (0); u32 (ls >= 0 ? 1 : 0); u32 (0);
            u32 (0); u32 (0); u32 ((uint32_t) std::max (0, ls)); u32 ((uint32_t) std::max (0, le)); u32 (0); u32 (0);
        }
        tag ("data"); u32 ((uint32_t) (d.size() * (size_t) ch * (size_t) bits / 8));
        for (int16_t x : d)
            for (int c = 0; c < ch; ++c)
            {
                if (bits == 16) u16 ((uint16_t) x);
                else { w.push_back (0); w.push_back ((uint8_t) x); w.push_back ((uint8_t) (x >> 8)); }   // (24-bit)
            }
        const uint32_t sz = (uint32_t) w.size() - 8;
        for (int i = 0; i < 4; ++i) w[(size_t) (4 + i)] = (uint8_t) (sz >> (8 * i));
        return w;
    }
    // a looped sine at `hz` (whole cycles in the loop)
    RomZone sineZone (double hz, int rate, int root, std::string name)
    {
        RomZone z; z.name = name; z.rate = rate; z.root = root;
        const int per = (int) std::lround (rate / hz), cycles = 40;
        for (int i = 0; i < per * cycles; ++i) z.data.push_back ((int16_t) (16000 * std::sin (6.283185307179586 * i / per)));
        z.loopStart = per * 10; z.loopEnd = per * cycles - 1;
        return z;
    }
}

static void testRom()
{
    std::printf ("\n== ROM\n");
    const double sr = 48000;
    // a WAV with its root note and loop
    {
        std::vector<int16_t> d (5000); for (int i = 0; i < 5000; ++i) d[(size_t) i] = (int16_t) (i * 7 - 16000);
        const auto w = makeWav (d, 30000, 69, 1200, 4800);
        RomZone z; std::string err;
        CHECK (romReadWav (w.data(), w.size(), z, err) && z.root == 69 && z.loopStart == 1200 && z.loopEnd == 4800 && z.rate == 30000 && z.data == d);
        const auto w24 = makeWav (d, 44100, -1, -1, -1, 24, 2);
        RomZone z2;
        CHECK (romReadWav (w24.data(), w24.size(), z2, err) && z2.root == 60 && ! z2.loops() && z2.data.size() == 5000 && std::abs (z2.data[100] - d[100]) <= 1);
        int root = 0, ls = 0, le = 0;
        CHECK (romReadSmpl (w.data(), w.size(), root, ls, le) && root == 69 && ls == 1200 && ! romReadSmpl (w24.data(), w24.size(), root, ls, le));
        std::vector<uint8_t> junk { 'h', 'e', 'l', 'l', 'o' };
        CHECK (! romReadWav (junk.data(), junk.size(), z, err));
        std::printf ("WAV: root %d, loop %d-%d, %.0f Hz; 24-bit stereo read as mono\n", z.root, z.loopStart, z.loopEnd, z.rate);
    }
    // names: the library's groups
    CHECK (romGroupOf ("WND_XACORD0A") == "WND ACORD" && romGroupOf ("WND_XBIRDY_4") == "WND BIRDY" && romGroupOf ("VOX_XDO_BH0U") == "VOX DO_BH");
    CHECK (romCategoryOf ("WND_XPICLO02") == "WND" && romGroupOf ("Piano C3") == "PIANO" && romGroupOf ("strings_048") == "STRINGS");
    // a multisample: three roots, spread across the keys
    std::vector<RomZone> zones { sineZone (220.0, 44100, 57, "A2"), sineZone (440.0, 44100, 69, "A3"), sineZone (880.0, 44100, 81, "A4") };
    auto bank = romWithTone (nullptr, 0, zones, "SINES");
    std::printf ("zones: %d-%d, %d-%d, %d-%d\n", bank->zones[0].lo, bank->zones[0].hi, bank->zones[1].lo, bank->zones[1].hi, bank->zones[2].lo, bank->zones[2].hi);
    CHECK (bank->zones[0].lo == 0 && bank->zones[0].hi == 63 && bank->zones[1].lo == 64 && bank->zones[1].hi == 75 && bank->zones[2].lo == 76 && bank->zones[2].hi == 127);
    CHECK (romZoneFor (*bank, 0, 69)->name == "A3" && romZoneFor (*bank, 0, 30)->name == "A2" && romZoneFor (*bank, 1, 60) == nullptr);
    auto play = [&] (const std::vector<float>& vals, int note, int len, int offAt = -1)
    {
        RomSynth s; s.prepare (sr, 512); s.setValues (vals); s.setBank (bank);
        std::vector<float> L ((size_t) len), R ((size_t) len);
        s.noteOn (note, 127, 0);
        if (offAt < 0) s.render (L.data(), R.data(), len);
        else { s.render (L.data(), R.data(), offAt); s.noteOff (note, 0); s.render (L.data() + offAt, R.data() + offAt, len - offAt); }
        return std::make_pair (L, R);
    };
    auto v = builtinDefaults (kRomKey);
    v[rom::Chorus] = 0;
    for (int t = 1; t < kRomTones; ++t) v[(size_t) (t * rom::kPerTone)] = 100;
    // pitch: A-4 (69) from the A3 sample, C-5 (72) from it a little faster, E-4 (64) from the A3 zone too
    {
        const auto [L, R] = play (v, 69, 48000);
        const auto [L2, R2] = play (v, 72, 48000);
        const auto [L3, R3] = play (v, 45, 48000);
        const double h1 = crossingsHz (L, 4800, 47000, 48000), h2 = crossingsHz (L2, 4800, 47000, 48000), h3 = crossingsHz (L3, 4800, 47000, 48000);
        std::printf ("ROM pitches: note 69 %.1f Hz, 72 %.1f Hz, 45 %.1f Hz\n", h1, h2, h3);
        CHECK (std::abs (h1 - 440) < 2 && std::abs (h2 - 523.25) < 3 && std::abs (h3 - 110) < 1.5);
        // the loop keeps it going (2 s on, from a sample of 0.09 s)
        const auto [Lh, Rh] = play (v, 69, 96000);
        float late = 0; for (size_t i = 90000; i < 96000; ++i) late = std::max (late, std::abs (Lh[i]));
        std::printf ("  held 2 s on a 0.09 s looped sample: %.3f\n", late);
        CHECK (late > 0.1f);
        // released: gone after RELEASE
        const auto [Lr, Rr] = play (v, 69, 96000, 24000);
        float tail = 0; for (size_t i = 80000; i < 96000; ++i) tail = std::max (tail, std::abs (Lr[i]));
        CHECK (tail < 0.001f);
    }
    // (v0.79) FILTER: MORPH - the MORPH FILTER on every note, its MORPH moved by the filter envelope
    {
        auto m = v; m[rom::FilterType] = rom::MorphKind; m[rom::MorphModel] = 7; m[rom::Morph] = 0; m[rom::MorphEnv] = 100; m[rom::FilterDecay] = 400;
        RomSynth s; s.prepare (sr, 512); s.setValues (m); s.setBank (bank);
        std::vector<float> L (480), R (480);
        s.noteOn (69, 127, 0); s.render (L.data(), R.data(), 480);
        const float early = s.morphOf (0);
        for (int k = 0; k < 100; ++k) s.render (L.data(), R.data(), 480);
        const float later = s.morphOf (0);
        float pk = 0; bool ok = true; for (float x : L) { ok = ok && std::isfinite (x); pk = std::max (pk, std::abs (x)); }
        std::printf ("ROM MORPH (ACID, ENV>MORPH 100): morph %.2f at 10 ms, %.2f at 1 s; level %.3f\n", early, later, pk);
        CHECK (ok && early > 0.9f && later < 0.2f && pk > 0.01f && pk < 2.0f);
        // and the low-pass - the old songs' sound - is still the default
        CHECK (builtinDefaults (kRomKey)[rom::FilterType] == rom::LowPass && builtinDefaults (kRomKey).size() == (size_t) rom::Count);
    }
    // a sample without a loop plays once and stops
    {
        auto z = sineZone (440.0, 44100, 69, "ONCE"); z.loopStart = z.loopEnd = -1;
        bank = romWithTone (nullptr, 0, { z }, "ONCE");
        RomSynth s; s.prepare (sr, 512); s.setValues (v); s.setBank (bank);
        std::vector<float> L (48000), R (48000);
        s.noteOn (69, 127, 0); s.render (L.data(), R.data(), 48000);
        float late = 0; for (size_t i = 20000; i < 48000; ++i) late = std::max (late, std::abs (L[i]));
        std::printf ("  no loop: after the sample %.4f, voices %d\n", late, s.voicesPlaying());
        CHECK (late < 0.0001f && s.voicesPlaying() == 0);
    }
    // two tones: TONE 2 an octave up and panned right; TONE 1 left
    {
        bank = romWithTone (nullptr, 0, zones, "SINES");
        bank = romWithTone (bank, 1, { sineZone (440.0, 44100, 69, "B") }, "B");
        CHECK (bank->zonesOf (0) == 3 && bank->zonesOf (1) == 1 && bank->toneName[1] == "B");
        auto w = v; w[rom::Pan1] = -100; w[rom::Pan2] = 100; w[rom::Tune2] = 12;
        const auto [L, R] = play (w, 57, 48000);
        const double hl = crossingsHz (L, 4800, 47000, 48000), hr = crossingsHz (R, 4800, 47000, 48000);
        std::printf ("TONE 1 left %.1f Hz, TONE 2 (+12, right) %.1f Hz\n", hl, hr);
        CHECK (std::abs (hl - 220) < 2 && std::abs (hr - 440) < 3);
        // emptied: back to one tone
        auto b2 = romWithTone (bank, 1, {}, "");
        CHECK (b2->zonesOf (1) == 0 && b2->toneName[1].empty() && b2->zonesOf (0) == 3 && bank->zonesOf (1) == 1);
    }
    // CHORD: three voices from one key
    {
        auto w = v; w[rom::Chord] = 1;
        RomSynth s; s.prepare (sr, 512); s.setValues (w); s.setBank (bank);
        std::vector<float> L (4800), R (4800);
        s.noteOn (60, 100, 0); s.render (L.data(), R.data(), 4800);
        CHECK (s.voicesPlaying() == 3);
    }
}

// ---- REESE's SUB: one or two octaves down, its shape (v0.76)
static void testReeseSub()
{
    std::printf ("\n== REESE SUB OCT / SUB SHAPE\n");
    const double sr = 48000;
    // the saws filtered right away (CUTOFF 40 Hz, no envelope): what's left is the sub, which comes after the filter
    auto run = [&] (int oct, int shape, int type = reese::Reese)
    {
        auto v = builtinDefaults (kReeseKey);
        v[reese::Type] = (float) type; v[reese::Octave] = 0; v[reese::Cutoff] = 40; v[reese::EnvAmount] = 0; v[reese::Resonance] = 0;
        v[reese::Drive] = 0; v[reese::Chorus] = 0; v[reese::SubLevel] = 100; v[reese::SubOctave] = (float) oct; v[reese::SubShape] = (float) shape;
        v[reese::MoveDepth] = 0; v[reese::Bend] = 0;
        ReeseSynth s; s.prepare (sr, 512); s.setValues (v);
        std::vector<float> L ((size_t) sr), R (L.size());
        s.noteOn (57, 127, 0); s.render (L.data(), R.data(), (int) L.size());
        double pk = 0, rms = 0;
        for (size_t i = 12000; i < L.size(); ++i) { pk = std::max (pk, (double) std::abs (L[i])); rms += (double) L[i] * L[i]; }
        rms = std::sqrt (rms / (L.size() - 12000));
        return std::array<double, 3> { crossingsHz (L, 12000, 47000, 48000), pk, pk / std::max (1e-9, rms) };
    };
    const auto s1 = run (0, 1), s2 = run (1, 1), tri = run (0, 2), sq = run (0, 3), autoR = run (0, 0), autoH = run (0, 0, reese::Hoover);
    std::printf ("A-3 (220 Hz): SUB -1 OCT %.1f Hz, -2 OCT %.1f Hz; crest sine %.2f, triangle %.2f; level sine %.3f, square (through the 40 Hz filter) %.3f; AUTO on REESE %.3f, on HOOVER %.3f\n",
                 s1[0], s2[0], s1[2], tri[2], s1[1], sq[1], autoR[1], autoH[1]);
    CHECK (std::abs (s1[0] - 110) < 2 && std::abs (s2[0] - 55) < 2);
    CHECK (std::abs (s1[2] - 1.414) < 0.05 && std::abs (tri[2] - 1.732) < 0.06);
    CHECK (sq[1] < s1[1] * 0.5 && std::abs (autoR[1] - s1[1]) < 0.01 && autoH[1] < s1[1] * 0.5);
    // a song from before: AUTO, an octave down
    Instrument in; makeBuiltin (in, kReeseKey);
    auto old = readBuiltinState (in); old.resize (reese::SubOctave); writeBuiltinState (in, old);
    const auto back = readBuiltinState (in);
    CHECK (back[reese::SubOctave] == 0 && back[reese::SubShape] == 0);
}

// ---- RAVE (v0.73): the jungle keys
static void testRaveSynth()
{
    std::printf ("\n== RAVE\n");
    const double sr = 48000;
    for (int t = 0; t < rave::Types; ++t)
    {
        RaveSynth s; s.prepare (sr, 512); s.setValues (ravePreset (t));
        std::vector<float> L ((size_t) sr * 5), R (L.size());   // (PAD's release is 2.5 s, and the echo after it)
        s.noteOn (60, 110, 0);
        s.render (L.data(), R.data(), 24000);
        const int playing = s.voicesPlaying();
        s.noteOff (60, 0);
        s.render (L.data() + 24000, R.data() + 24000, (int) L.size() - 24000);
        float peak = 0, step = 0, early = 0, tail = 0;
        for (size_t i = 0; i < L.size(); ++i) { peak = std::max (peak, std::max (std::abs (L[i]), std::abs (R[i]))); if (i) step = std::max (step, std::abs (L[i] - L[i - 1])); }
        for (size_t i = 0; i < 4; ++i) early = std::max (early, std::abs (L[i]));   // (the attack ramps from 0)
        for (size_t i = L.size() - 4800; i < L.size(); ++i) tail = std::max (tail, std::abs (L[i]));
        std::printf ("%-5s: %d voices for one key, peak %.3f, first 4 samples %.3f, biggest step %.3f, last 0.1 s of 5 %.4f\n", raveTypeName (t), playing, peak, early, step, tail);
        CHECK (peak > 0.05f && peak < 0.95f);
        CHECK (early < 0.05f);                        // (no click at the front)
        CHECK (playing == (t == rave::Stab || t == rave::Belgian ? 3 : 1));   // (STAB's MINOR chord, BELGIAN's 5TH: three notes)
        CHECK (tail < 0.01f);                          // (it ends - the echo too)
        Instrument in; makeRave (in, t);
        CHECK (in.pluginKey == kRaveKey && in.name == std::string ("RAVE ") + raveTypeName (t) && (int) readBuiltinState (in)[rave::Type] == t);
    }
    // BLEEP plays the note's pitch (A-4 = 440 Hz)
    {
        RaveSynth s; s.prepare (sr, 512); auto v = ravePreset (rave::Bleep); v[rave::Sustain] = 100; v[rave::Echo] = 0; s.setValues (v);
        std::vector<float> L (48000), R (L.size());
        s.noteOn (69, 100, 0); s.render (L.data(), R.data(), (int) L.size());
        const double hz = crossingsHz (L, 4800, 47000, 48000);
        std::printf ("BLEEP A-4: %.1f Hz\n", hz);
        CHECK (std::abs (hz - 440.0) < 3.0);
    }
    // 16 voices: a run of chords never stops dead (the oldest fade) and nothing blows up
    {
        RaveSynth s; s.prepare (sr, 512); auto v = ravePreset (rave::Pad); v[rave::Chord] = 3; s.setValues (v);
        std::vector<float> L (96000), R (L.size());
        for (int k = 0; k < 12; ++k) { s.noteOn (48 + k * 2, 100, 0); s.render (L.data() + k * 8000, R.data() + k * 8000, 8000); }
        float peak = 0; bool ok = true;
        for (float x : L) { ok = ok && std::isfinite (x); peak = std::max (peak, std::abs (x)); }
        std::printf ("12 MIN 7 chords held on PAD: %d voices, peak %.3f\n", s.voicesPlaying(), peak);
        CHECK (ok && s.voicesPlaying() <= 16 && peak < 1.0f);
    }
}

// ---- REESE: detuned saws / HOOVER, click-free like SUB
static void testReeseSynth()
{
    std::printf ("\n== REESE\n");
    const double sr = 48000;
    auto defs = [] { std::vector<float> v; for (auto& q : reeseParams()) v.push_back (q.def); return v; };
    CHECK ((int) reeseParams().size() == reese::Count && builtinParams (kReeseKey).size() == (size_t) reese::Count);
    auto freq = [&] (const std::vector<float>& x, int from)
    {
        int c = 0, f = -1, l = -1;
        for (size_t i = (size_t) from + 1; i < x.size(); ++i) if (x[i - 1] < 0 && x[i] >= 0) { ++c; if (f < 0) f = (int) i; l = (int) i; }
        return c > 1 ? (c - 1) * sr / (l - f) : 0.0;
    };
    // one saw, the filter open: C-3 an octave down is 130.8 Hz
    {
        ReeseSynth s; s.prepare (sr, 512);
        auto v = defs(); v[reese::Voices] = 1; v[reese::Detune] = 0; v[reese::Cutoff] = 18000; v[reese::EnvAmount] = 0; v[reese::SubLevel] = 0; v[reese::Drive] = 0;
        s.setValues (v); s.noteOn (60, 127, 0);
        std::vector<float> L (24000), R (L.size()); s.render (L.data(), R.data(), (int) L.size());
        const double f = freq (L, 4800);
        std::printf ("1 saw, C-3, OCTAVE -1: %.2f Hz (130.81)\n", f);
        CHECK (std::abs (f - 130.81) < 0.5);
    }
    // no clicks: a note sliding to another (overlapping), a note-off and the next note at once, fast retriggers.
    // A saw jumps every cycle anyway, so: the biggest step around each change no bigger than the steady sound's
    for (int type : { reese::Reese, reese::Hoover })
        for (int mode : { reese::Legato, reese::Retrigger, reese::Poly })
        {
            ReeseSynth s; s.prepare (sr, 512);
            // (the filter low and still, no drive or chorus: the sound itself smooth, so a click would stand out)
            auto v = defs(); v[reese::Type] = (float) type; v[reese::Mode] = (float) mode; v[reese::Bend] = type ? 7.0f : 0.0f;
            v[reese::Cutoff] = 300; v[reese::Resonance] = 0; v[reese::EnvAmount] = 0; v[reese::Drive] = 0; v[reese::Chorus] = 0;
            s.setValues (v);
            std::vector<float> L (96000), R (L.size());
            s.noteOn (36, 110, 0); s.render (L.data(), R.data(), 24000);
            s.noteOn (39, 110, 0); s.noteOff (36, 0); s.render (L.data() + 24000, R.data() + 24000, 24000);
            s.noteOff (39, 0); s.noteOn (36, 110, 0); s.render (L.data() + 48000, R.data() + 48000, 24000);
            for (int k = 0; k < 8; ++k) { s.noteOff (36, 0); s.noteOn (36, 110, 0); s.render (L.data() + 72000 + k * 3000, R.data() + 72000 + k * 3000, 3000); }
            float steady = 0, around = 0; bool fin = true;
            for (int i = 12001; i < 23900; ++i) steady = std::max (steady, std::abs (L[(size_t) i] - L[(size_t) i - 1]));
            for (int at : { 24000, 48000, 72000, 75000, 78000 })
                for (int i = at - 2; i < at + 96; ++i) around = std::max (around, std::abs (L[(size_t) i] - L[(size_t) i - 1]));
            for (float x : L) fin = fin && std::isfinite (x);
            std::printf ("%s %s: steady step %.4f, at the changes %.4f\n", type ? "HOOVER" : "REESE ", mode == reese::Legato ? "LEGATO" : mode == reese::Poly ? "POLY  " : "OFF   ", steady, around);
            CHECK (fin && around <= steady * (mode == reese::Poly ? 2.2f : 1.35f) + 0.002f);   // (POLY: two notes sound at once)
        }
    // LEGATO: the second note glides there, without a new attack (the level never dips)
    {
        ReeseSynth s; s.prepare (sr, 512);
        auto v = defs(); v[reese::Glide] = 200; s.setValues (v);
        std::vector<float> L (4800), R (L.size());
        s.noteOn (36, 110, 0); for (int k = 0; k < 5; ++k) s.render (L.data(), R.data(), 4800);
        const float lv = s.levelNow();
        s.noteOn (43, 110, 0); s.noteOff (36, 0); s.render (L.data(), R.data(), 2400);
        const float mid = s.pitchNow();
        std::printf ("LEGATO: level %.3f -> %.3f, half way through the glide at %.2f (36 -> 43)\n", lv, s.levelNow(), mid);
        CHECK (s.levelNow() >= lv * 0.98f && mid > 37 && mid < 42);
    }
    // HOOVER: each note swoops up from BEND below; the filter opens with its envelope then closes
    {
        ReeseSynth s; s.prepare (sr, 512);
        auto v = defs(); v[reese::Type] = reese::Hoover; v[reese::Bend] = 12; v[reese::BendTime] = 200; v[reese::EnvAmount] = 60; v[reese::Mode] = reese::Retrigger;
        s.setValues (v);
        std::vector<float> L (480), R (L.size());
        s.noteOn (48, 110, 0); s.render (L.data(), R.data(), 48);
        const float p0 = s.pitchNow(), c0 = s.cutoffNow();
        for (int k = 0; k < 100; ++k) s.render (L.data(), R.data(), 480);
        std::printf ("HOOVER: pitch %.2f -> %.2f (48), cutoff %.0f -> %.0f Hz\n", p0, s.pitchNow(), c0, s.cutoffNow());
        CHECK (p0 < 37.5f && std::abs (s.pitchNow() - 48) < 0.1f && c0 > s.cutoffNow() * 3.0f);
    }
    // more VOICES and DETUNE: wider (left and right differ), still not clipping; WOBBLE moves the cutoff
    {
        ReeseSynth s; s.prepare (sr, 512);
        auto v = defs(); v[reese::Voices] = 7; v[reese::Detune] = 60; v[reese::Spread] = 100; v[reese::WobbleDepth] = 80; v[reese::WobbleRate] = 4;
        v[reese::Chorus] = 70; v[reese::Drive] = 80; v[reese::Resonance] = 90; v[reese::Mode] = reese::Poly;
        s.setValues (v);
        s.noteOn (36, 127, 0); s.noteOn (43, 127, 0); s.noteOn (48, 127, 0);
        std::vector<float> L (48000), R (L.size());
        float lo = 1e9f, hi = 0;
        for (int k = 0; k < 10; ++k) { s.render (L.data() + k * 4800, R.data() + k * 4800, 4800); lo = std::min (lo, s.cutoffNow()); hi = std::max (hi, s.cutoffNow()); }
        float pk = 0, diff = 0; bool fin = true;
        for (size_t i = 0; i < L.size(); ++i) { pk = std::max ({ pk, std::abs (L[i]), std::abs (R[i]) }); diff = std::max (diff, std::abs (L[i] - R[i])); fin = fin && std::isfinite (L[i]) && std::isfinite (R[i]); }
        std::printf ("7 voices, a chord, everything up: peak %.3f, L/R differ by %.3f, WOBBLE cutoff %.0f .. %.0f Hz\n", pk, diff, lo, hi);
        CHECK (fin && pk < 1.5f && diff > 0.05f && hi > lo * 3.0f);
    }
    // made, saved and played in a song
    {
        auto sHeap = std::make_unique<Song> (makeSong()); Song& s = *sHeap;
        makeBuiltin (s.instruments[4], kReeseKey);
        CHECK (s.instruments[4].name == "REESE" && s.instruments[4].isBuiltin());
        auto v = readBuiltinState (s.instruments[4]);
        CHECK ((int) v.size() == reese::Count);
        v[reese::Type] = reese::Hoover; writeBuiltinState (s.instruments[4], v);
        CHECK (readBuiltinState (s.instruments[4])[reese::Type] == reese::Hoover);
        s.blocks[0] = Block {}; s.blocks[0].lines = 16; s.blocks[0].at (0, 0) = Cell { 13, 5, 0, 0 }; s.sequence = { 0 };
        auto pHeap = std::make_unique<Player>(); Player& p = *pHeap; p.setSampleRate (48000); p.setSong (&s);
        p.synths().factory = [] (int, const Instrument& in, double r) { return createBuiltinSynth (in, r); };
        p.synths().syncNow (s, 48000);
        p.playSong (0);
        std::vector<float> L (24000), R (L.size());
        p.render (L.data(), R.data(), (int) L.size());
        std::printf ("REESE in the song: rms %.3f\n", rmsOf (L, 0, (int) L.size()));
        CHECK (rmsOf (L, 0, (int) L.size()) > 0.02f);
    }
}

// ---- DUB THROWS: !xy sends a hit into the dub echo on SEND B; !0y rides its feedback
static void testDubThrows()
{
    std::printf ("\n== DUB THROWS\n");
    CHECK (commandFromChar ('!') == kCmdDub && commandChar (kCmdDub) == '!');
    CHECK (commandName (kCmdDub) == "DUB THROW");
    std::printf ("%s\n%s\n", describeCommand (kCmdDub, 0xC0).c_str(), describeCommand (kCmdDub, 0x08).c_str());
    // SEND B as a new song has it becomes DUB DELAY + SPRING; a B you've changed is left alone
    {
        MixerSettings m;
        CHECK (m.dubReady() && m.setUpDub() && m.ret[1].inserts[0].type == FxType::DubDelay && m.ret[1].inserts[1].type == FxType::Spring && m.dubReady());
        CHECK (! m.setUpDub());   // (now it's not as it came)
        MixerSettings c; c.ret[1].inserts[0].type = FxType::Reverb; c.ret[1].inserts[0].p[0] = 0.3f;
        CHECK (! c.setUpDub() && c.ret[1].inserts[0].type == FxType::Reverb);
    }
    // a hat (a short noise burst) on line 0: with !F0 its echoes carry on after it; without, silence
    auto render = [] (uint8_t cmd, uint8_t param, Cell second, float& throwAt4, float& throwAt12)
    {
        auto sHeap = std::make_unique<Song> (makeSong()); Song& s = *sHeap;
        s.blocks[0] = Block {}; s.blocks[0].lines = 32;
        s.blocks[0].at (0, 0) = Cell { 37, 2, cmd, param };
        s.blocks[0].at (8, 0) = second;
        s.sequence = { 0 };
        s.mixer.setUpDub();
        auto pHeap = std::make_unique<Player>(); Player& p = *pHeap; p.setSampleRate (48000); p.setSong (&s);
        p.mixer().syncEffectsNow (s.mixer);
        p.playSong (0);
        const int line = (int) (48000 * 2.5 / 125.0 * 6 / 6.0 * 1.0);   // (a line at 125 BPM, speed 6: 0.12 s)
        std::vector<float> L ((size_t) 48000 * 3), R (L.size());
        const int perLine = (int) std::lround (48000 * 0.12);
        p.render (L.data(), R.data(), perLine * 4); throwAt4 = p.mixer().throwLevel (0);
        p.render (L.data() + perLine * 4, R.data() + perLine * 4, perLine * 8); throwAt12 = p.mixer().throwLevel (0);
        p.render (L.data() + perLine * 12, R.data() + perLine * 12, (int) L.size() - perLine * 12);
        (void) line;
        return L;
    };
    float a4, a12, b4, b12;
    const auto dry = render (0, 0, Cell {}, b4, b12);
    const auto wet = render (kCmdDub, 0xF0, Cell {}, a4, a12);
    const int from = (int) (48000 * 0.12 * 2), to = (int) (48000 * 0.12 * 7);   // (after the hat, before line 8)
    std::printf ("after the hat: dry rms %.5f, thrown rms %.5f\n", rmsOf (dry, from, to), rmsOf (wet, from, to));
    CHECK (rmsOf (dry, from, to) < 0.002f && rmsOf (wet, from, to) > rmsOf (dry, from, to) * 10 + 0.003f);
    CHECK (a4 > 0.9f && a12 > 0.9f);   // open to the next note (there isn't one)
    // the next note on the track (without !) closes it; !C2 is open for two lines only
    {
        float x4, x12;
        render (kCmdDub, 0xF0, Cell { 37, 2, 0, 0 }, x4, x12);
        std::printf ("throw to the next note: open at line 4 %.2f, at line 12 %.2f\n", x4, x12);
        CHECK (x4 > 0.9f && x12 == 0.0f);
        render (kCmdDub, 0xC2, Cell {}, x4, x12);
        std::printf ("!C2: at line 4 %.2f\n", x4);
        CHECK (x4 == 0.0f);
    }
    // !0F rides the feedback up: longer echoes
    {
        auto sHeap = std::make_unique<Song> (makeSong()); Song& s = *sHeap;
        s.blocks[0] = Block {}; s.blocks[0].lines = 64;
        s.blocks[0].at (0, 0) = Cell { 37, 2, kCmdDub, 0xF0 };
        s.sequence = { 0 };
        s.mixer.setUpDub();
        auto s2Heap = std::make_unique<Song> (s); Song& s2 = *s2Heap;
        s2.blocks[0].at (0, 1) = Cell { 0, 0, kCmdDub, 0x0F };
        auto tail = [] (Song& song)
        {
            auto pHeap = std::make_unique<Player>(); Player& p = *pHeap; p.setSampleRate (48000); p.setSong (&song); p.mixer().syncEffectsNow (song.mixer); p.playSong (0);
            std::vector<float> L ((size_t) 48000 * 4), R (L.size());
            p.render (L.data(), R.data(), (int) L.size());
            return rmsOf (L, 48000 * 3, 48000 * 4);
        };
        const float plain = tail (s), ridden = tail (s2);
        std::printf ("echo tail 3-4 s after: feedback as set %.5f, ridden up %.5f\n", plain, ridden);
        CHECK (ridden > plain * 2.0f);
    }
}

// ---- LIVE MODE: blocks launched in time; the held effects on the mix
static void testLiveMode()
{
    std::printf ("\n== LIVE MODE\n");
    const double sr = 48000;
    // the effects: no clicks going in or out, they change the sound while held, and it's all gone after
    auto mix = [&] (int i) { const double t = i / sr; return (float) (0.5 * std::sin (6.2831853 * 220 * t) * (0.6 + 0.4 * std::sin (6.2831853 * 3 * t))); };
    for (int k = LiveFx::Repeat4; k < LiveFx::Count; ++k)
    {
        LiveFx fx; fx.prepare (sr);
        std::vector<float> L (192000), R (L.size());
        for (int i = 0; i < (int) L.size(); ++i) L[(size_t) i] = R[(size_t) i] = mix (i);
        const auto dry = L;
        for (int b = 0; b < (int) L.size() / 256; ++b)
        {
            if (b == 100) fx.hold ((LiveFx::Kind) k);
            if (b == 400) { CHECK (fx.holding() == (LiveFx::Kind) k); fx.release(); }
            fx.process (L.data() + b * 256, R.data() + b * 256, 256, 137.0);
        }
        float step = 0, base = 0; double held = 0, after = 0;
        for (size_t i = 1; i < L.size(); ++i) { step = std::max (step, std::abs (L[i] - L[i - 1])); base = std::max (base, std::abs (dry[i] - dry[i - 1])); }
        for (int i = 60000; i < 100000; ++i) held += std::abs (L[(size_t) i] - dry[(size_t) i]);
        for (int i = 170000; i < 192000; ++i) after += std::abs (L[(size_t) i] - dry[(size_t) i]);
        std::printf ("%-13s biggest step %.4f (the mix's own %.4f), changed while held %.3f, after %.6f\n", LiveFx::name ((LiveFx::Kind) k), step, base, held / 40000, after / 22000);
        CHECK (step <= base * 1.6f + 0.002f && held / 40000 > 0.01 && after / 22000 < 1e-5 && ! fx.busy());
    }
    // a launched block starts on the line it's due: the next multiple of 4 lines (a beat) here
    {
        auto sHeap = std::make_unique<Song> (makeSong()); Song& s = *sHeap;
        s.blocks.assign (3, Block {});
        for (auto& b : s.blocks) b.lines = 16;
        s.blocks[1].at (0, 0) = Cell { 25, 1, 0, 0 };
        auto pHeap = std::make_unique<Player>(); Player& p = *pHeap; p.setSampleRate (48000); p.setSong (&s);
        p.playBlock (0, 0);
        const int perLine = (int) std::lround (48000 * 2.5 / s.tempo * s.speed);
        std::vector<float> L ((size_t) perLine * 2), R (L.size());
        p.render (L.data(), R.data(), perLine + perLine / 2);   // into line 1
        p.queueBlock (1, 4);
        CHECK (p.queuedBlock() == 1);
        int before = -1, switchedAt = -1;
        for (int k = 0; k < 20 && switchedAt < 0; ++k)
        {
            before = p.uiLine.load();
            p.render (L.data(), R.data(), perLine);
            if (p.uiBlock.load() == 1) switchedAt = before;
        }
        std::printf ("queued at line 1 (a beat = 4 lines): block 1 started after line %d, at line %d\n", switchedAt, p.uiLine.load());
        CHECK (switchedAt == 3 && p.uiLine.load() == 0 && p.queuedBlock() == -1);
        // it loops: 16 lines on, still block 1
        for (int k = 0; k < 17; ++k) p.render (L.data(), R.data(), perLine);
        CHECK (p.uiBlock.load() == 1);
        // AT ONCE: the next line
        p.queueBlock (2, 0);
        p.render (L.data(), R.data(), perLine);
        CHECK (p.uiBlock.load() == 2);
        // stopping forgets a launch
        p.queueBlock (0, 16); p.stop();
        CHECK (p.queuedBlock() == -1);
    }
}

// ---- CRUNCH: a sample through an old sampler for good
static void testGear()
{
    std::printf ("\n== GEAR\n");
    CHECK (gearCount() == 11 && gearName (8) == "DREADBOX TYPHON" && gearName (11) == "ROLAND JV-1080" && gearName (6) == "AKAI S1000" && gearName (7) == "AKAI S950" && gearHasEditor (6) && gearHasEditor (7) && ! gearHasEditor (5) && gearName (4) == "DREADBOX ARTEMIS" && gearName (5) == "ACCESS VIRUS TI" && gearName (0) == "NONE" && gearName (1) == "MICROKORG 2" && gearName (2) == "NTS-1 MKII" && gearMap (12) == nullptr);
    auto find = [] (int id, const std::string& label) { const auto* m = gearMap (id); for (size_t i = 0; i < m->params.size(); ++i) if (m->params[i].label() == label) return (int) i; return -1; };
    // the microKORG 2: plain CCs as its manual lists them
    {
        const auto* m = gearMap (1);
        const auto& cut = m->params[(size_t) find (1, "FILTER: CUTOFF")];
        CHECK (cut.how == GearSend::Cc && cut.num == 74 && m->params[(size_t) find (1, "AMP EG: ATTACK")].num == 73 && m->params[(size_t) find (1, "OSC 3: WAVE")].num == 48);
        std::set<int> seen; bool dup = false;
        for (const auto& p : m->params) { dup = dup || ! seen.insert (p.num).second; }
        CHECK (! dup && m->params.size() >= 60);   // (no CC twice)
        uint8_t out[4][3];
        CHECK (gearMessages (cut, 1.0f, 2, out) == 1 && out[0][0] == 0xB2 && out[0][1] == 74 && out[0][2] == 127);
    }
    // the NTS-1 mkII: 14-bit pairs, MSB then LSB; the TYPE switches land on the chart's values
    {
        const auto& cut = gearMap (2)->params[(size_t) find (2, "FILTER: CUTOFF")];
        uint8_t out[4][3];
        CHECK (gearMessages (cut, 0.5f, 0, out) == 2 && out[0][1] == 43 && out[1][1] == 107);
        const int x = out[0][2] * 128 + out[1][2];
        CHECK (std::abs (x - 8192) <= 1);
        const auto& ft = gearMap (2)->params[(size_t) find (2, "FILTER: TYPE")];
        int vals[7];
        for (int i = 0; i < 7; ++i) { gearMessages (ft, i / 6.0f, 0, out); vals[i] = out[0][2]; }
        CHECK (vals[0] == 0 && vals[1] == 18 && vals[5] == 90 && vals[6] == 127);   // (0, 18, 36, 54, 72, 90, 127)
        CHECK (gearStepValue (2, 5) == 50 && gearStepValue (4, 5) == 127 && gearStepValue (8, 9) == 127 && gearStepValue (1, 9) == 14);
        CHECK (gearStepValue (3, 10) == 36 && gearStepValue (1, 6) == 21);   // (ARP PATTERN 0,12,24,36..; INTERVALS 0,21,42..)
    }
    // + ROLLERS: BLEND / DETUNE on OSC A / B, the rest as NRPN 0:0 - 0:7 (LSB of the value first, then its MSB)
    {
        const auto* m = gearMap (3);
        CHECK (m->params[0].label() == "ROLLERS: BLEND" && m->params[0].num == 54 && m->params[1].label() == "ROLLERS: DETUNE" && m->params[1].num == 55);
        const auto& drop = m->params[(size_t) find (3, "ROLLERS: PITCH DROP")];
        uint8_t out[4][3];
        CHECK (gearMessages (drop, 1.0f, 1, out) == 4);
        CHECK (out[0][0] == 0xB1 && out[0][1] == 99 && out[0][2] == 0 && out[1][1] == 98 && out[1][2] == 1 && out[2][1] == 38 && out[2][2] == 127 && out[3][1] == 6 && out[3][2] == 127);
        const auto& mode = m->params[(size_t) find (3, "ROLLERS 2: MODE")];
        gearMessages (mode, 0.4f, 0, out);   // (4 positions: 0.4 is the second)
        CHECK (out[1][2] == 7 && out[2][2] + out[3][2] * 128 == 5461);
    }
    // the Artemis and the Virus TI: plain CCs, none twice; the Virus's switches go as their position
    for (int id : { 4, 5 })
    {
        std::set<int> seen; bool dup = false;
        for (const auto& p : gearMap (id)->params) dup = dup || p.how != GearSend::Cc || ! seen.insert (p.num).second;
        std::printf ("%s: %d controls in %d parts\n", gearName (id).c_str(), (int) gearMap (id)->params.size(), (int) gearMap (id)->groups().size());
        CHECK (! dup);
    }
    {
        uint8_t out[4][3];
        CHECK (gearMap (4)->params[(size_t) find (4, "LPF: CUTOFF")].num == 75 && gearMap (4)->params[(size_t) find (4, "VCA EG: RELEASE")].num == 72);
        const auto& f1 = gearMap (5)->params[(size_t) find (5, "FILTER 1: MODE")];
        gearMessages (f1, 1.0f, 0, out);
        CHECK (f1.num == 51 && out[0][2] == 7);
        gearMessages (gearMap (5)->params[(size_t) find (5, "OSC 1: WAVE")], 0.5f, 0, out);
        CHECK (out[0][1] == 19 && (out[0][2] == 49 || out[0][2] == 50));
        CHECK (gearMap (5)->params[(size_t) find (5, "FILTER 1: CUTOFF")].num == 40 && gearMap (5)->params[(size_t) find (5, "MASTER: VOLUME")].num == 91);
    }
    // the Typhon (CCs, none twice; 64 left for the sustain pedal)
    {
        std::set<int> seen; bool dup = false, sixtyFour = false;
        for (const auto& p : gearMap (8)->params) { dup = dup || ! seen.insert (p.num).second; sixtyFour = sixtyFour || p.num == 64; }
        CHECK (! dup && ! sixtyFour && gearMap (8)->params[(size_t) find (8, "FILTER: CUTOFF")].num == 4 && gearMap (8)->params[(size_t) find (8, "MOD 2 TO: VCA")].num == 65);
        CHECK (gearMap (8)->params[(size_t) find (8, "MOD 3 CUSTOM: CUSTOM 3")].num == 88 && gearMap (8)->params[(size_t) find (8, "SEQ: SWING")].num == 92);
    }
    // the M1: PARAMETER CHANGE, page and position as Korg's Table 5 has them (SINGLE and DOUBLE differ)
    {
        const auto& cutS = gearMap (9)->params[(size_t) find (9, "VDF 1: CUTOFF")];
        const auto& cutD = gearMap (10)->params[(size_t) find (10, "VDF 1: CUTOFF")];
        const auto& cut2 = gearMap (10)->params[(size_t) find (10, "VDF 2: CUTOFF")];
        CHECK (cutS.num == 3 && cutS.lsb == 8 && cutD.num == 5 && cut2.num == 9 && find (9, "VDF 2: CUTOFF") < 0 && find (9, "OSC 2: DETUNE") < 0);
        const auto m = gearSysex (cutS, 1.0f, 2);
        CHECK ((m == std::vector<uint8_t> { 0xF0, 0x42, 0x32, 0x19, 0x41, 3, 8, 99, 0, 0xF7 }));
        const auto neg = gearSysex (gearMap (9)->params[(size_t) find (9, "VDF 1 EG: SUSTAIN")], 0.0f, 0);   // (-99: 3F9D)
        CHECK (neg[7] == 0x1D && neg[8] == 0x7F);
        CHECK (gearMap (10)->params[(size_t) find (10, "VDA 2 EG: RELEASE")].num == 16 && gearMap (9)->params[(size_t) find (9, "PITCH MG: INTENSITY")].num == 10
               && gearMap (10)->params[(size_t) find (10, "PITCH MG: INTENSITY")].num == 19);
    }
    // the JV-1080: DT1 to the temporary patch, Roland's checksum; all four tones, or one
    {
        const auto& lvl = gearMap (11)->params[(size_t) find (11, "PATCH: LEVEL")];
        auto m = gearSysex (lvl, 1.0f, 0);   // 03 00 00 2E = 127: sum 03+2E+7F = B0 -> checksum 50
        CHECK ((m == std::vector<uint8_t> { 0xF0, 0x41, 0x10, 0x6A, 0x12, 0x03, 0x00, 0x00, 0x2E, 0x7F, 0x50, 0xF7 }));
        const auto& cut = gearMap (11)->params[(size_t) find (11, "FILTER: CUTOFF")];
        m = gearSysex (cut, 0.0f, 0);
        CHECK (m.size() == 48 && m[7] == 0x10 && m[8] == 0x51 && m[19] == 0x12 && m[31] == 0x14 && m[43] == 0x16 && m[44] == 0x51);
        const auto& rev = gearMap (11)->params[(size_t) find (11, "LEVEL + PAN: REVERB SEND")];   // (offset 128: 01 00 on)
        m = gearSysex (rev, 0.0f, 0);
        CHECK (m[6] == 0x00 && m[7] == 0x11 && m[8] == 0x00 && m[19] == 0x13 && m[20] == 0x00);
        const auto& wave = gearMap (11)->params[(size_t) find (11, "TONE 3: WAVE")];       // (two nibbles, tone 3 = 03 00 14 03)
        m = gearSysex (wave, 1.0f, 0);
        CHECK (m.size() == 13 && m[7] == 0x14 && m[8] == 0x03 && m[9] == 0x0F && m[10] == 0x0E && wave.text (1.0f) == "255");
        CHECK (gearMap (11)->params[(size_t) find (11, "PITCH: COARSE")].text (0.0f) == "-48" && cut.where() == "TONES 1-4 51");
    }
    // an automation lane on a GEAR control: setParameterAt (kGearAutoBase + n) sends it (once per value)
    {
        std::vector<MidiEv> log;
        MidiOutSynth synth (std::make_unique<FakeSink> (&log));
        synth.prepare (48000, 512);
        Instrument in; in.plugin = in.midiOut = true; in.midiChannel = 1; in.midiGear = 11;
        synth.update (in);
        synth.setParameterAt (kGearAutoBase + find (11, "PATCH: LEVEL"), 1.0f, 0);
        synth.setParameterAt (kGearAutoBase + find (11, "PATCH: LEVEL"), 1.0f, 0);
        std::printf ("JV-1080 lane: %d messages, first %d bytes\n", (int) log.size(), log.empty() ? 0 : (int) log[0].m.size());
        CHECK (log.size() == 1 && log[0].m.size() == 12);
        in.midiGear = 8; synth.update (in); log.clear();
        synth.setParameterAt (kGearAutoBase + find (8, "FILTER: CUTOFF"), 0.5f, 0);
        CHECK (log.size() == 1 && log[0].m[1] == 4 && log[0].m[2] == 64);
    }
    // a MIDI-out instrument: a knob on a GEAR parameter sends that parameter's messages
    {
        std::vector<MidiEv> log;
        MidiOutSynth synth (std::make_unique<FakeSink> (&log));
        synth.prepare (48000, 512);
        Instrument in; in.plugin = in.midiOut = true; in.midiChannel = 5; in.midiGear = 2;
        in.midiCC[0] = kGearKnobBase + find (2, "FILTER: CUTOFF");
        in.midiCC[1] = 71;
        synth.update (in);
        synth.setParameterAt (0, 0.25f, 0);
        synth.setParameterAt (1, 0.5f, 0);
        synth.setParameterAt (0, 0.25f, 0);   // (the same again: nothing)
        CHECK (log.size() == 3 && log[0].m[0] == 0xB4 && log[0].m[1] == 43 && log[1].m[1] == 107 && log[2].m[1] == 71 && log[2].m[2] == 64);
        synth.sendGear (find (2, "EG: TYPE"), 1.0f, 0);
        CHECK (log.size() == 4 && log[3].m[1] == 14 && log[3].m[2] == 127);
        // no GEAR: a knob on 128+ sends nothing
        in.midiGear = 0; synth.update (in);
        synth.setParameterAt (0, 0.8f, 0);
        CHECK (log.size() == 4);
    }
}

static void testAkaiS1000()
{
    std::printf ("\n== AKAI S1000 SYSEX\n");
    using namespace akai;
    // names in Akai's character set
    const auto codes = toAkai ("Amen 1+");
    CHECK (codes.size() == 12 && codes[0] == 11 && codes[4] == 10 && codes[5] == 1 && codes[6] == 38 && fromAkai (codes.data(), 12) == "AMEN 1+");
    // requests, as the spec has them
    CHECK ((requestPrograms (0) == std::vector<uint8_t> { 0xF0, 0x47, 0x00, 0x02, 0x48, 0xF7 }));
    CHECK ((requestProgram (1, 130) == std::vector<uint8_t> { 0xF0, 0x47, 0x01, 0x06, 0x48, 2, 1, 0xF7 }));
    CHECK ((requestKeygroup (0, 3, 5) == std::vector<uint8_t> { 0xF0, 0x47, 0x00, 0x08, 0x48, 3, 0, 5, 0xF7 }));
    // a block goes as nibbles (low first) and comes back the same
    std::vector<uint8_t> blk (kKeygroupBytes, 0);
    for (int i = 0; i < kKeygroupBytes; ++i) blk[(size_t) i] = (uint8_t) (i * 37);
    const auto msg = keygroupMessage (0, 2, 7, blk);
    CHECK ((int) msg.size() == 9 + kKeygroupBytes * 2 && msg[8] == (blk[0] & 15) && msg[10] == (blk[1] & 15) && msg[11] == (blk[1] >> 4));
    Reply r;
    CHECK (parse (msg.data(), (int) msg.size(), r) && r.op == KDATA && r.program == 2 && r.keygroup == 7 && r.block == blk);
    // the fields: signed values as two's complement, ranges clamped, text
    {
        std::vector<uint8_t> k (kKeygroupBytes, 0);
        const auto& fs = keygroupFields();
        auto field = [&] (const std::string& g, const std::string& n) { for (const auto& x : fs) if (x.group == g && x.name == n) return x; return Field {}; };
        const auto cut = field ("FILTER", "CUTOFF"), kf = field ("FILTER", "KEY > FREQ"), lo = field ("KEYS", "LOW NOTE"), play = field ("ZONE 2", "PLAY");
        set (k, cut, 150); set (k, kf, -12); set (k, lo, 60); set (k, play, 3);
        CHECK (k[7] == 99 && get (k, cut) == 99 && k[8] == 244 && get (k, kf) == -12 && lo.text (60) == "C-3" && lo.text (24) == "C-0");
        CHECK (k[34 + 24 + 19] == 3 && play.text (3) == "NO LOOP" && kf.text (-12) == "-12");
        std::set<int> offs; bool dup = false;
        for (const auto& x : fs) dup = dup || ! offs.insert (x.offset).second || x.offset >= kKeygroupBytes;
        for (const auto& x : programFields()) dup = dup || x.offset >= kProgramBytes;
        CHECK (! dup);
        std::printf ("program: %d controls in %d parts; keygroup: %d in %d\n", (int) programFields().size(), (int) groupsOf (programFields()).size(),
                     (int) fs.size(), (int) groupsOf (fs).size());
    }
    // a pretend S1000: the names, a program, a keygroup; an edit sent back is kept
    {
        FakeS1000 s1k;
        s1k.addProgram ("AMEN", 2); s1k.addProgram ("REESE BASS", 1);
        auto ask = [&] (const std::vector<uint8_t>& m) { auto a = s1k.receive (m.data(), (int) m.size()); Reply rr; if (! a.empty()) parse (a[0].data(), (int) a[0].size(), rr); return rr; };
        auto list = ask (requestPrograms (0));
        CHECK (list.op == PLIST && list.names.size() == 2 && list.names[1] == "REESE BASS");
        auto prog = ask (requestProgram (0, 0));
        CHECK (prog.op == PDATA && prog.program == 0 && fromAkai (prog.block.data() + 3, 12) == "AMEN" && prog.block[42] == 2);
        auto kg = ask (requestKeygroup (0, 0, 1));
        CHECK (kg.op == KDATA && kg.keygroup == 1 && fromAkai (kg.block.data() + 34, 12) == "AMEN-2");
        kg.block[7] = 40;
        auto ok = ask (keygroupMessage (0, 0, 1, kg.block));
        CHECK (ok.op == REPLY && ok.replyCode == 0 && s1k.keygroups[0][1][7] == 40);
        CHECK (ask (requestKeygroup (0, 1, 5)).replyCode == 1);
    }
}

// ---- samples over MIDI to / from the S1000 and S950 (v0.74)
static void testAkaiSamples()
{
    std::printf ("\n== AKAI SAMPLES OVER MIDI\n");
    using namespace prv::akai;
    // SDS packets: 16-bit words, there and back exactly (the ends of the range too)
    {
        std::vector<int16_t> w { -32768, -1, 0, 1, 32767, 12345, -12345 };
        auto pk = sds::packet (0, 5, w.data(), (int) w.size());
        std::vector<int16_t> back; int num = -1;
        CHECK (pk.size() == 127 && sds::parsePacket (pk.data(), (int) pk.size(), 16, num, back) && num == 5);
        CHECK (back.size() == 40 && std::equal (w.begin(), w.end(), back.begin()) && back[39] == 0);
        pk[20] ^= 1;
        CHECK (! sds::parsePacket (pk.data(), (int) pk.size(), 16, num, back));   // (a damaged one is turned down)
    }
    Sample smp;
    smp.name = "amen loop"; smp.rate = 32000;
    for (int i = 0; i < 1234; ++i) smp.data.push_back ((int16_t) (20000 * std::sin (i * 0.05) + (i % 7) * 30));
    smp.loopStart = 300; smp.loopLength = 600;
    // run a transfer against a fake sampler: what it sends goes in, what it answers comes back
    auto run = [] (Transfer& t, auto& fake, double& now, int& sent, bool deaf = false)
    {
        for (int step = 0; step < 200000 && t.state == Transfer::State::Working; ++step)
        {
            for (auto& m : t.poll (now))
            {
                ++sent;
                if (deaf) continue;
                for (auto& a : fake.receive (m.data(), (int) m.size())) t.received (a.data(), (int) a.size(), now);
            }
            now += 5;
        }
    };
    // S1000: send (SLIST, SDATA, ASPACK, packets each ACKed - the first NAKed once and sent again)
    {
        FakeS1000 fake; Sample other; other.name = "AMEN LOOP"; other.data.assign (100, 0); fake.samples.push_back (other);
        fake.nakNext = 1;
        Transfer t; double now = 0; int sent = 0;
        t.sendS1000 (0, smp, now);
        run (t, fake, now, sent);
        std::printf ("S1000 send: %s | %d messages, %d sent again, %.1f s\n", t.status.c_str(), sent, t.resent, now / 1000.0);
        CHECK (t.state == Transfer::State::Done && fake.samples.size() == 2 && t.handshaking && t.resent == 1);
        const auto& got = fake.samples[1];
        std::printf ("  in the S1000: %s, %d words at %d Hz, loop %d + %d\n", got.name.c_str(), (int) got.data.size(), got.rate, got.loopStart, got.loopLength);
        CHECK (got.name == "AMEN LOOP-2" && got.data == smp.data && got.rate == 32000 && got.loopStart == 300 && got.loopLength == 600);
        // and back: RSDATA, RSPACK, every packet ACKed
        Transfer g; int sent2 = 0;
        g.getS1000 (0, 1, now);
        run (g, fake, now, sent2);
        std::printf ("S1000 get: %s | %d words, loop %d + %d\n", g.status.c_str(), (int) g.result.data.size(), g.result.loopStart, g.result.loopLength);
        CHECK (g.state == Transfer::State::Done && g.result.data == smp.data && g.result.rate == 32000 && g.result.loopStart == 300 && g.result.name == "AMEN LOOP-2");
        // a sample it doesn't have
        Transfer bad; int sent3 = 0;
        bad.getS1000 (0, 9, now);
        run (bad, fake, now, sent3);
        CHECK (bad.state == Transfer::State::Failed);
    }
    // an S1000 that never answers: no list, so it stops and says why
    {
        FakeS1000 fake; Transfer t; double now = 0; int sent = 0;
        t.sendS1000 (0, smp, now);
        run (t, fake, now, sent, true);
        std::printf ("S1000 deaf: %s\n", t.status.c_str());
        CHECK (t.state == Transfer::State::Failed && t.status.find ("NO ANSWER") != std::string::npos);
    }
    // S950: SECRE, the catalogue, the dump (one message), SPRM, the catalogue again
    {
        s900::FakeS950 fake; fake.addProgram (0, "BREAKS", 1);
        Sample hat; hat.name = "HAT"; hat.data.assign (300, 0); fake.sampleData.push_back (hat); fake.samples.push_back ("HAT");
        Transfer t; double now = 0; int sent = 0;
        t.sendS950 (0, smp, now);
        run (t, fake, now, sent);
        std::printf ("S950 send: %s | %d messages, %.1f s (about %.1f s on the wire)\n", t.status.c_str(), sent, now / 1000.0, secondsOnTheWire (true, 1234));
        CHECK (t.state == Transfer::State::Done && t.status.find ("IS IN THE S950") != std::string::npos);
        CHECK (fake.sampleData.size() == 2);
        const auto& got = fake.sampleData[1];
        int worst = 0;
        for (size_t i = 0; i < smp.data.size(); ++i) worst = std::max (worst, std::abs ((smp.data[i] >> 4 << 4) - got.data[i]));
        std::printf ("  in the S950: %s, %d words at %d Hz, loop %d + %d, worst 12-bit error %d\n", got.name.c_str(), (int) got.data.size(), got.rate, got.loopStart, got.loopLength, worst);
        CHECK (got.name == "AMEN LOOP" && got.data.size() == smp.data.size() && worst == 0 && std::abs (got.rate - 32000) <= 1);
        CHECK (got.loopStart == 300 && got.loopLength == 600);
        // the dump itself: header and loop as the spec has them
        const auto d = s900::sampleDump (1, smp);
        CHECK (d[0] == 0xF0 && d[1] == 0x7E && d[2] == 0x01 && d[3] == 1 && d[5] == 12 && d.back() == 0xF7);
        CHECK (d.size() == 19 + (size_t) ((1234 + 59) / 60) * 122 + 1);
        // and back: RSD (with ACKs going out while it waits)
        Transfer g; int sent2 = 0;
        g.getS950 (0, 1, "AMEN LOOP", now);
        run (g, fake, now, sent2);
        std::printf ("S950 get: %s | %d words, loop %d + %d\n", g.status.c_str(), (int) g.result.data.size(), g.result.loopStart, g.result.loopLength);
        CHECK (g.state == Transfer::State::Done && g.result.data == got.data && g.result.loopStart == 300 && g.result.name == "AMEN LOOP");
        // a damaged dump: counted
        auto broken = s900::sampleDump (1, smp); broken[40] ^= 1;
        Sample x; int k = 0, badBlocks = 0;
        CHECK (s900::parseDump (broken.data(), (int) broken.size(), x, k, badBlocks) && badBlocks == 1);
        // one-shot: no loop comes back
        Sample shot = smp; shot.loopLength = 0;
        const auto d2 = s900::sampleDump (2, shot);
        CHECK (s900::parseDump (d2.data(), (int) d2.size(), x, k, badBlocks) && x.loopLength == 0 && k == 2);
    }
}

static void testAkaiS950()
{
    std::printf ("\n== AKAI S900 / S950 SYSEX\n");
    using namespace akai;
    // requests, as Akai's S900 document has them: F0 47 ch gg 40 nn 00 F7
    CHECK ((s900::requestCatalog (2) == std::vector<uint8_t> { 0xF0, 0x47, 0x02, 0x03, 0x40, 0x00, 0x00, 0xF7 }));
    CHECK ((s900::requestProgram (0, 5) == std::vector<uint8_t> { 0xF0, 0x47, 0x00, 0x02, 0x40, 0x05, 0x00, 0xF7 }));
    // DB, DW and bits, in place in the MIDI bytes
    {
        std::vector<uint8_t> k (s900::kKeygroupBytes, 0);
        const auto& fs = s900::keygroupFields();
        auto field = [&] (const std::string& g, const std::string& n) { for (const auto& x : fs) if (x.group == g && x.name == n) return x; return Field {}; };
        set (k, field ("KEYS", "VEL SWITCH"), 128);
        CHECK (k[4] == 0 && k[5] == 1 && get (k, field ("KEYS", "VEL SWITCH")) == 128);
        set (k, field ("VELOCITY", "VEL > RELEASE"), -20);           // (two's complement 236 = EC: 6C, 01)
        CHECK (k[20] == 0x6C && k[21] == 1 && get (k, field ("VELOCITY", "VEL > RELEASE")) == -20);
        set (k, field ("SOFT SAMPLE", "TUNE"), -16);                  // (DW FFF0: 70 01 7F 01)
        CHECK (k[84] == 0x70 && k[85] == 1 && k[86] == 0x7F && k[87] == 1 && get (k, field ("SOFT SAMPLE", "TUNE")) == -16);
        CHECK (field ("SOFT SAMPLE", "TUNE").text (-16) == "-1.00");
        const auto trd = field ("KEYS", "TRANSPOSE"), shot = field ("KEYS", "ONE SHOT");
        CHECK (get (k, trd) == 1);                                    // (bit 0 clear: transpose on)
        set (k, shot, 1); set (k, trd, 0);
        CHECK ((k[36] & 0x09) == 0x09 && get (k, shot) == 1 && get (k, trd) == 0);
        bool over = false;
        for (const auto& x : fs) over = over || x.offset + (x.enc == 2 ? 4 : 2) > s900::kKeygroupBytes;
        for (const auto& x : s900::programFields()) over = over || x.offset + (x.enc == 2 ? 4 : 2) > s900::kProgramBytes;
        CHECK (! over);
    }
    // a pretend S950: its catalogue (programs only), a program with its keygroups, the checksum, an edit sent back
    {
        s900::FakeS950 s;
        s.addProgram (0, "JUNGLE KIT", 3); s.addProgram (4, "PADS", 1); s.samples = { "AMEN", "SNARE" };
        auto ask = [&] (const std::vector<uint8_t>& m) { auto a = s.receive (m.data(), (int) m.size()); Reply r; if (! a.empty()) s900::parse (a[0].data(), (int) a[0].size(), r); return r; };
        auto cat = ask (s900::requestCatalog (0));
        CHECK (cat.op == s900::CAT && cat.names.size() == 2 && cat.names[1] == "PADS" && cat.numbers[1] == 4);
        auto prog = ask (s900::requestProgram (0, 4));
        CHECK (prog.op == s900::PRGM && prog.program == 4 && prog.keygroups.size() == 1 && s900::name (prog.block, s900::kProgramName) == "PADS");
        CHECK (s900::name (prog.keygroups[0], s900::kSoftName) == "PADS S1");
        auto msg = s900::programMessage (0, 4, prog.block, prog.keygroups);
        msg[20] ^= 1;   // (damaged: the checksum catches it)
        Reply bad; CHECK (! s900::parse (msg.data(), (int) msg.size(), bad));
        Field cut; for (const auto& x : s900::keygroupFields()) if (x.group == "SOFT SAMPLE" && x.name == "FILTER") cut = x;
        set (prog.keygroups[0], cut, 40);
        const auto edit = s900::programMessage (0, 4, prog.block, prog.keygroups);
        s.receive (edit.data(), (int) edit.size());
        CHECK (get (s.programs[1].keygroups[0], cut) == 40);
        std::printf ("S950: program %d controls, keygroup %d in %d parts; a 3-keygroup program is %d MIDI bytes\n",
                     (int) s900::programFields().size(), (int) s900::keygroupFields().size(), (int) groupsOf (s900::keygroupFields()).size(),
                     (int) s900::programMessage (0, 0, s.programs[0].block, s.programs[0].keygroups).size());
    }
}

static void testDuckAndLowEnd()
{
    std::printf ("\n== DUCK + LOW-END CHECK\n");
    // DUCK: a follower on the kick's track, every other chosen track's VOLUME down
    {
        MixerSettings m;
        const int d = m.setUpDuck (0, 0xFFu, 0.7f, 150.0f);
        CHECK (d == 0 && m.mods.mod[0].source == ModSource::Follower && m.mods.mod[0].routes() == 7);
        CHECK (m.mods.mod[0].route[0].target == kModStripBase + 1 && m.mods.mod[0].route[0].amount < -0.69f);
        CHECK (m.duckFrom (0) == 0 && m.duckFrom (1) == -1);
        CHECK (m.setUpDuck (0, 0x2u, 0.4f, 100.0f) == 0 && m.mods.mod[0].routes() == 1);   // (the same duck, changed)
        CHECK (m.setUpDuck (2, 0x1u, 0.4f, 100.0f) == 1);
    }
    // in the mix: the square (track 2) is quieter just after the hit on track 1 when it ducks
    auto render = [] (bool duck, bool square)
    {
        auto sHeap = std::make_unique<Song> (makeSong()); Song& s = *sHeap;
        s.blocks[0] = Block {}; s.blocks[0].lines = 16;
        s.blocks[0].at (0, 0) = Cell { 37, 2, 0, 0 };
        if (square) s.blocks[0].at (0, 1) = Cell { 25, 1, 0, 0 };
        s.sequence = { 0 };
        if (duck) s.mixer.setUpDuck (0, 0xFFu, 0.8f, 150.0f);
        auto pHeap = std::make_unique<Player>(); Player& p = *pHeap; p.setSampleRate (48000); p.setSong (&s);
        p.mixer().syncEffectsNow (s.mixer);
        p.playSong (0);
        std::vector<float> L (48000), R (L.size());
        p.render (L.data(), R.data(), (int) L.size());
        return L;
    };
    auto diff = [] (const std::vector<float>& a, const std::vector<float>& b) { std::vector<float> d (a.size()); for (size_t i = 0; i < a.size(); ++i) d[i] = a[i] - b[i]; return d; };
    const auto ducked = diff (render (true, true), render (true, false)), plain = diff (render (false, true), render (false, false));
    const int from = 480, to = 4800;   // (10 - 100 ms: the hit is on)
    std::printf ("square under the hit: plain %.4f, ducked %.4f; later (0.8 s): plain %.4f ducked %.4f\n",
                 rmsOf (plain, from, to), rmsOf (ducked, from, to), rmsOf (plain, 38000, 40000), rmsOf (ducked, 38000, 40000));
    CHECK (rmsOf (plain, from, to) > 0.01f && rmsOf (ducked, from, to) < rmsOf (plain, from, to) * 0.6f);
    CHECK (rmsOf (ducked, 38000, 40000) > rmsOf (plain, 38000, 40000) * 0.85f);   // (back up after it)

    // LOW-END CHECK
    auto check = [] (std::function<void (int, float&, float&)> gen, double secs = 4.0)
    {
        LowEndCheck c; c.prepare (48000);
        std::vector<float> L (480), R (480);
        for (int at = 0; at < (int) (48000 * secs); at += 480)
        {
            for (int i = 0; i < 480; ++i) gen (at + i, L[(size_t) i], R[(size_t) i]);
            c.process (L.data(), R.data(), 480);
        }
        return c.report();
    };
    const double w = 6.283185307179586 / 48000.0;
    {
        const auto r = check ([] (int, float& l, float& r) { l = r = 0; });
        CHECK (! r.signal && lowEndAdvice (r).size() == 1 && lowEndAdvice (r)[0].title == "PLAY THE SONG");
    }
    {   // a mono 50 Hz sub with a little 2 kHz: mono, the sub OK-to-big, clean
        const auto r = check ([w] (int i, float& l, float& r) { l = r = (float) (0.4 * std::sin (w * 50 * i) + 0.15 * std::sin (w * 2000 * i)); });
        std::printf ("mono sub: corr %.2f sub %.1f dB mud %.1f dB peak %.1f clips %d\n", r.lowCorr, r.subDb, r.mudDb, r.peakDb, r.clips);
        CHECK (r.signal && r.lowCorr > 0.99f && r.clips == 0 && r.subDb > -3 && r.mudDb < -20);
        const auto a = lowEndAdvice (r);
        CHECK (a.size() == 4 && a[0].level == 0 && a[3].level == 0);
    }
    {   // the sub out of phase between the sides
        const auto r = check ([w] (int i, float& l, float& r) { l = (float) (0.4 * std::sin (w * 50 * i)); r = -l; });
        std::printf ("out of phase: corr %.2f\n", r.lowCorr);
        CHECK (r.lowCorr < -0.9f && lowEndAdvice (r)[0].level == 2 && lowEndAdvice (r)[0].title == "BASS OUT OF PHASE");
    }
    {   // wide (unrelated) bass
        const auto r = check ([w] (int i, float& l, float& r) { l = (float) (0.4 * std::sin (w * 50 * i)); r = (float) (0.4 * std::sin (w * 71 * i)); });
        std::printf ("wide: corr %.2f\n", r.lowCorr);
        CHECK (r.lowCorr > -0.5f && r.lowCorr < 0.5f && lowEndAdvice (r)[0].level == 1);
    }
    {   // all mud, and clipping
        const auto r = check ([w] (int i, float& l, float& r) { l = r = (float) (1.1 * std::sin (w * 300 * i)); });
        std::printf ("mud: %.1f dB, sub %.1f dB, clips %d, peak %.1f\n", r.mudDb, r.subDb, r.clips, r.peakDb);
        const auto a = lowEndAdvice (r);
        CHECK (r.clips > 0 && a[3].level == 2 && a[2].title == "MUDDY" && a[1].title == "NOT MUCH SUB");
    }
}

static void testCrunch()
{
    std::printf ("\n== CRUNCH\n");
    for (int st = 0; st < 3; ++st)
    {
        Instrument in; in.rate = 44100; in.natRate = 44100;
        in.data.resize (44100);
        for (int i = 0; i < 44100; ++i) in.data[(size_t) i] = (int16_t) (16000 * std::sin (6.2831853 * 440.0 * i / 44100.0));
        in.slices = { 0, 11025, 22050, 33075 }; in.loopStart = 22050; in.loopLength = 11025; in.playEnd = 40000;
        CHECK (crunchInstrument (in, (CrunchStyle) st));
        const double ratio = in.rate / 44100.0;
        // the pitch: still 440 Hz at its new rate
        int c = 0, f = -1, l = -1;
        for (size_t i = 1; i < in.data.size(); ++i) if (in.data[i - 1] < 0 && in.data[i] >= 0) { ++c; if (f < 0) f = (int) i; l = (int) i; }
        const double hz = (c - 1) * in.rate / (l - f);
        // the bits: an 8-bit sample uses at most 256 levels
        std::set<int> levels; for (auto v : in.data) levels.insert (v);
        std::printf ("%-12s rate %.0f, %d samples, %.1f Hz, %d levels, slice 2 at %d, loop %d+%d\n", crunchName ((CrunchStyle) st), in.rate, (int) in.data.size(), hz, (int) levels.size(), in.slices[1], in.loopStart, in.loopLength);
        CHECK (std::abs (hz - 440) < 2 && std::abs ((int) in.data.size() - (int) std::lround (44100 * ratio)) <= 1);
        CHECK (std::abs (in.slices[1] - (int) std::lround (11025 * ratio)) <= 1 && std::abs (in.loopStart - (int) std::lround (22050 * ratio)) <= 1 && in.playEnd > 0);
        if (st == 0) CHECK (levels.size() <= 256);
        if (st == 2) CHECK (levels.size() > 256);
        CHECK (std::abs (in.pitchShift()) < 0.01);
    }
    Instrument empty;
    CHECK (! crunchInstrument (empty, CrunchStyle::Amiga8));
}

// ---- GRANULAR
static void testGrainSynth()
{
    std::printf ("\n== GRANULAR\n");
    const double sr = 48000;
    auto run = [&] (GrainSynth& g, int n, std::vector<float>* right = nullptr)
    {
        std::vector<float> L ((size_t) n), R ((size_t) n);
        g.render (L.data(), R.data(), n);
        if (right) *right = R;
        return L;
    };
    auto freqOf = [&] (const std::vector<float>& x, int from)
    {
        int crossings = 0, first = -1, last = -1;
        for (size_t i = (size_t) from + 1; i < x.size(); ++i)
            if (x[i - 1] < 0 && x[i] >= 0) { ++crossings; if (first < 0) first = (int) i; last = (int) i; }
        return crossings > 1 ? (double) (crossings - 1) * sr / (double) (last - first) : 0.0;
    };
    auto peakOf = [] (const std::vector<float>& x) { float m = 0; for (float v : x) m = std::max (m, std::abs (v)); return m; };
    auto finite = [] (const std::vector<float>& x) { for (float v : x) if (! std::isfinite (v)) return false; return true; };
    auto base = []
    {
        auto v = builtinDefaults (kGrainKey);
        v[grain::Spray] = 0; v[grain::Attack] = 5; v[grain::Release] = 50;
        return v;
    };

    // the built-in tables: all eight there, sounding, not clipping
    for (int t = 0; t < 8; ++t)
    {
        const auto& tb = GrainSynth::table (t);
        float m = 0; double e = 0;
        for (float x : tb) { m = std::max (m, std::abs (x)); e += x * x; }
        CHECK (tb.size() > 48000 && m > 0.5f && m < 0.95f && e / (double) tb.size() > 0.001);
    }
    // a note on the SINE table plays its pitch (C-4 here: 523 Hz) as overlapping grains
    {
        GrainSynth g; g.prepare (sr, 512);
        auto v = base(); v[grain::Size] = 200; v[grain::Density] = 30; v[grain::Stereo] = 0;
        g.setValues (v);
        g.noteOn (72, 127, 0);
        auto x = run (g, 48000);
        const double f = freqOf (x, 12000);
        std::printf ("SINE at C-4: %.1f Hz (523.3), grains %d, peak %.3f, rms %.3f\n", f, g.activeGrains(), peakOf (x), rmsOf (x, 12000, 48000));
        CHECK (std::abs (f - 523.25) < 523.25 * 0.03);
        CHECK (g.activeGrains() > 2 && rmsOf (x, 12000, 48000) > 0.05f && peakOf (x) < 1.2f && finite (x));
        // PITCH +12: an octave up
        v[grain::Pitch] = 12; g.setValues (v);
        auto y = run (g, 24000);
        const double f2 = freqOf (y, 12000);
        std::printf ("PITCH +12: %.1f Hz\n", f2);
        CHECK (std::abs (f2 - 1046.5) < 1046.5 * 0.03);
        // let go: it dies away, then nothing plays
        g.noteOff (72, 0);
        run (g, 48000);
        auto z = run (g, 4800);
        std::printf ("after the release: grains %d, peak %.5f\n", g.activeGrains(), peakOf (z));
        CHECK (g.activeGrains() == 0 && peakOf (z) < 1e-4f);
    }
    // every table, every control at its far end and the modulation on everything: sound, never NaN or wild
    for (int t = 0; t < 8; ++t)
    {
        GrainSynth g; g.prepare (sr, 512);
        auto v = builtinDefaults (kGrainKey);
        v[grain::Table] = (float) t; v[grain::Density] = 120; v[grain::Size] = 30; v[grain::Spray] = 100; v[grain::PitchSpread] = 24;
        v[grain::Reverse] = 50; v[grain::Stereo] = 100; v[grain::Scan] = -100;
        v[grain::Lfo1Depth] = 100; v[grain::Lfo1Target] = (float) (t % 8); v[grain::Lfo1Rate] = 7;
        v[grain::Lfo2Depth] = 100; v[grain::Lfo2Target] = 6; v[grain::EnvDepth] = 100; v[grain::EnvTarget] = (float) ((t + 3) % 8);
        v[grain::Cutoff] = 800; v[grain::Resonance] = 90; v[grain::Diffuse] = 100;
        g.setValues (v);
        g.noteOn (48, 100, 0); g.noteOn (55, 100, 10); g.noteOn (60, 100, 20); g.noteOn (64, 100, 30);
        std::vector<float> R;
        auto x = run (g, 24000, &R);
        float diff = 0; for (size_t i = 0; i < x.size(); ++i) diff = std::max (diff, std::abs (x[i] - R[i]));
        CHECK (finite (x) && finite (R) && peakOf (x) < 2.5f && rmsOf (x, 4800, 24000) > 0.005f && diff > 0.001f);
        if (t == 3) std::printf ("everything on (VOCAL): peak %.3f, rms %.3f, left / right differ by up to %.3f\n", peakOf (x), rmsOf (x, 4800, 24000), diff);
    }
    // SCAN moves the reading position; FREEZE holds it
    {
        GrainSynth g; g.prepare (sr, 512);
        auto v = base(); v[grain::Scan] = 100; v[grain::Position] = 10;
        g.setValues (v);
        g.noteOn (60, 100, 0);
        run (g, 4800); const float a = g.positionNow();
        run (g, 24000); const float b = g.positionNow();
        v[grain::Freeze] = 1; g.setValues (v);
        run (g, 4800); const float c = g.positionNow();
        run (g, 24000); const float d = g.positionNow();
        std::printf ("SCAN: position %.3f -> %.3f; FREEZE: %.3f -> %.3f\n", a, b, c, d);
        CHECK (b - a > 0.2f && std::abs (d - c) < 0.01f);
    }
    // SAMPLE (here without a song): grains of a 300 Hz tone at C-3 play 300 Hz
    {
        GrainSynth g; g.prepare (sr, 512);
        std::vector<float> tone (44100);
        for (size_t i = 0; i < tone.size(); ++i) tone[i] = 0.7f * (float) std::sin (6.283185307 * 300.0 * i / 44100.0);
        g.setTestSource (tone, 44100);
        auto v = base(); v[grain::Source] = 1; v[grain::Size] = 150; v[grain::Stereo] = 0;
        g.setValues (v);
        g.noteOn (60, 127, 0);
        auto x = run (g, 36000);
        const double f = freqOf (x, 9600);
        std::vector<float> peaks;
        const bool shown = g.sourceOverview (peaks, 50);
        std::printf ("SAMPLE: %.1f Hz (300); overview %d, peak %.2f\n", f, (int) shown, peaks.empty() ? 0.0f : peaks[10]);
        CHECK (std::abs (f - 300) < 9 && shown && peaks[10] > 0.6f);
    }
    // RECORDING: what comes in is what the grains are made of; FREEZE keeps it when the input stops
    {
        GrainSynth g; g.prepare (sr, 512);
        auto v = base(); v[grain::Source] = 2; v[grain::Size] = 120; v[grain::Position] = 50; v[grain::Stereo] = 0;
        g.setValues (v);
        std::vector<float> in (512), out;
        uint64_t t = 0;
        for (int b = 0; b < 94; ++b)   // a second of 440 Hz
        {
            for (auto& x : in) x = 0.5f * (float) std::sin (6.283185307 * 440.0 * (double) t++ / sr);
            g.liveInput (in.data(), in.data(), 512);
            if (b == 40) g.noteOn (60, 127, 0);
            auto x = run (g, 512); if (b > 60) out.insert (out.end(), x.begin(), x.end());
        }
        const double f = freqOf (out, 0);
        v[grain::Freeze] = 1; g.setValues (v);
        std::vector<float> quiet (512, 0.0f), held;
        for (int b = 0; b < 200; ++b) { g.liveInput (quiet.data(), quiet.data(), 512); auto x = run (g, 512); if (b > 180) held.insert (held.end(), x.begin(), x.end()); }
        std::printf ("RECORDING: %.1f Hz (440), rms %.3f; frozen after 2 s of silence in: rms %.3f\n", f, rmsOf (out, 0, (int) out.size()), rmsOf (held, 0, (int) held.size()));
        CHECK (std::abs (f - 440) < 13 && rmsOf (out, 0, (int) out.size()) > 0.05f && rmsOf (held, 0, (int) held.size()) > 0.05f);
        v[grain::Freeze] = 0; g.setValues (v);
        for (int b = 0; b < 200; ++b) { g.liveInput (quiet.data(), quiet.data(), 512); run (g, 512); }
        auto after = run (g, 4800);
        std::printf ("not frozen, 2 s more of silence in: rms %.4f\n", rmsOf (after, 0, 4800));
        CHECK (rmsOf (after, 0, 4800) < 0.01f);
    }
    // its settings round the instrument's state; in a song it takes its grains from another instrument's sample
    {
        auto sHeap = std::make_unique<Song> (makeSong()); Song& s = *sHeap;
        makeBuiltin (s.instruments[4], kGrainKey);
        CHECK (s.instruments[4].name == "GRANULAR" && s.instruments[4].isBuiltin());
        auto v = readBuiltinState (s.instruments[4]);
        CHECK ((int) v.size() == grain::Count);
        v[grain::Source] = 1; v[grain::SampleSlot] = 1; v[grain::Stereo] = 0;
        writeBuiltinState (s.instruments[4], v);
        CHECK (readBuiltinState (s.instruments[4])[grain::SampleSlot] == 1);
        s.blocks[0] = Block {}; s.blocks[0].lines = 16; s.blocks[0].at (0, 0) = Cell { 25, 5, 0, 0 }; s.sequence = { 0 };
        auto pHeap = std::make_unique<Player>(); Player& p = *pHeap; p.setSampleRate (48000); p.setSong (&s);
        p.synths().factory = [] (int, const Instrument& in, double sr) { return createBuiltinSynth (in, sr); };
        p.synths().syncNow (s, 48000);
        p.playSong (0);
        std::vector<float> L (24000), R (L.size());
        p.render (L.data(), R.data(), (int) L.size());
        std::printf ("GRANULAR in the song, from instrument 01's sample (%d samples): rms %.3f\n", (int) s.instruments[0].data.size(), rmsOf (L, 0, (int) L.size()));
        CHECK (! s.instruments[0].data.empty() && rmsOf (L, 0, (int) L.size()) > 0.01f);
        // an empty slot: silence, no crash
        v[grain::SampleSlot] = 40; writeBuiltinState (s.instruments[4], v);
        p.playSong (0);
        p.render (L.data(), R.data(), (int) L.size());
        CHECK (finite (L));
    }
}

// ---- an instrument's MACRO knobs
static void testInstMacros()
{
    std::printf ("\n== instrument macros\n");
    MixerSettings m;
    initFxSlot (m.inst[2][0], FxType::Filter);
    CHECK (m.isFlat() == false);   // (NEW-002: was "|| true")
    auto& im = m.instMacro[2][1];
    im.value = 0.5f;
    im.route[0] = { instrumentSlot (2, 0), 1, -0.6f, 0.5f, "CUTOFF" };
    im.route[1] = { instrumentSlot (2, 0), 2, 0.4f, 0.5f, "RESO" };
    CHECK (m.anyInstMacro() && ! m.isFlat());
    ModEngine me; me.prepare (48000);
    me.run (m.mods, 480, 120, m.instMacro);
    const int sl = instrumentSlot (2, 0);
    std::printf ("macro at 50%%: cutoff %+.2f, reso %+.2f\n", me.slotOffset[sl][1], me.slotOffset[sl][2]);
    CHECK (std::abs (me.slotOffset[sl][1] + 0.3f) < 1e-5f && std::abs (me.slotOffset[sl][2] - 0.2f) < 1e-5f && me.slotModded[sl]);
    me.setInstMacro (2, 1, 1.0f);   // V / J / an envelope turn it
    me.run (m.mods, 480, 120, m.instMacro);
    CHECK (std::abs (me.slotOffset[sl][1] + 0.6f) < 1e-5f);
    me.setInstMacro (2, 1, -1.0f);
    me.run (m.mods, 480, 120, m.instMacro);
    CHECK (std::abs (me.slotOffset[sl][1] + 0.3f) < 1e-5f);
    // an envelope on it, in a block
    auto sHeap = std::make_unique<Song> (makeSong()); Song& s = *sHeap;
    s.mixer = m;
    AutoLane l; l.target = kInstMacroBase + 2 * kInstMacros + 1; l.param = 0; l.points = { { 0, 1.0f, 0 } };
    s.blocks[0].lanes.push_back (l);
    auto pHeap = std::make_unique<Player>(); Player& p = *pHeap; p.setSampleRate (48000); p.setSong (&s); p.mixer().syncEffectsNow (s.mixer);
    p.playBlock (0);
    std::vector<float> L (4800), R (4800);
    p.render (L.data(), R.data(), 4800);
    CHECK (std::abs (p.mixer().mods.slotOffset[sl][1] + 0.6f) < 1e-5f);
}

// ---- live feedback: each track's scope and note count
static void testScopes()
{
    std::printf ("\n== scopes\n");
    auto sHeap = std::make_unique<Song> (makeSong()); Song& s = *sHeap;
    s.blocks[0] = Block {}; s.blocks[0].lines = 16;
    s.blocks[0].at (0, 1) = Cell { 37, 1, 0, 0 };            // C-3 on track 2 only
    s.blocks[0].at (4, 1) = Cell { 39, 1, 0, 0 };
    s.sequence = { 0 };
    auto pHeap = std::make_unique<Player>(); Player& p = *pHeap; p.setSampleRate (48000); p.setSong (&s);
    p.playSong (0);
    const int lineLen = (int) std::lround (48000 * 2.5 / s.tempo * s.speed);
    std::vector<float> L ((size_t) lineLen * 6), R (L.size());
    const uint32_t w0 = p.uiScopeWrite.load();
    p.render (L.data(), R.data(), (int) L.size());
    const uint32_t w1 = p.uiScopeWrite.load();
    float pk[kMaxTracks] {};
    for (int t = 0; t < kMaxTracks; ++t) for (float v : p.uiScope[t]) pk[t] = std::max (pk[t], std::abs (v));
    std::printf ("scope peaks: track 1 %.3f, track 2 %.3f; written %u; notes on track 2: %d\n", pk[0], pk[1], w1 - w0, p.uiNotes[1].load());
    CHECK (w1 - w0 == (uint32_t) L.size());
    CHECK (pk[1] > 0.05f && pk[0] == 0.0f);
    CHECK (p.uiNotes[1].load() == 2 && p.uiNotes[0].load() == 0);
    // muted: a flat line
    p.mute[1].store (true);
    p.render (L.data(), R.data(), Player::kScopeLen);
    float m = 0; for (float v : p.uiScope[1]) m = std::max (m, std::abs (v));
    CHECK (m == 0.0f);
    p.mute[1].store (false);
}

// ---- the BREAK page: which slices are kicks, snares, hats; the re-edits
// ---- BREAK LAB: edits written for you
static void testBreakLab()
{
    std::printf ("\n== BREAK LAB\n");
    std::vector<HitKind> kinds;
    for (char c : std::string ("KHSHKKSHKHSHKHSS")) kinds.push_back (c == 'K' ? HitKind::Kick : c == 'S' ? HitKind::Snare : HitKind::Hat);
    auto same = [] (const Block& a, const Block& b, int track, int lines)
    {
        int d = 0;
        for (int l = 0; l < lines; ++l) if (! (const_cast<Block&> (a).at (l, track) == const_cast<Block&> (b).at (l, track))) ++d;
        return d;
    };
    auto valid = [&] (Block& b, int track, int lines, int ins)
    {
        for (int l = 0; l < lines; ++l)
        {
            const auto& c = b.at (l, track);
            if (c.note == 0) { if (c.instr != 0) return false; continue; }
            const int sl = (int) c.note - kSliceC3;
            if (sl < 0 || sl >= (int) kinds.size() || c.instr != ins + 1) return false;
            if (c.cmd == 0x0C && c.param > 0x40) return false;
        }
        for (int l = lines; l < b.lines; ++l) if (! b.at (l, track).isEmpty()) return false;
        return true;
    };
    for (int style = 0; style < kLabStyles; ++style)
    {
        int rolls = 0, revs = 0, drops = 0, ghosts = 0, stut = 0;
        for (uint32_t seed = 1; seed <= 12; ++seed)
        {
            Block b; b.lines = 64;
            const auto r = breakLab (b, 1, 2, kinds, 64, 2, style, 100, seed);
            CHECK (valid (b, 1, 64, 2) && r.notes >= 5);
            CHECK (b.at (0, 1).note == kSliceC3 + 0 || kinds[(size_t) (b.at (0, 1).note - kSliceC3)] == HitKind::Kick);   // it starts on a kick
            for (int t = 0; t < kMaxTracks; ++t) if (t != 1) for (int l = 0; l < 64; ++l) CHECK (b.at (l, t).isEmpty());   // (its own track only)
            rolls += r.rolls; revs += r.reverses; drops += r.drops; ghosts += r.ghosts; stut += r.stutters;
            if (seed == 1) std::printf ("%-13s WILD 100: %s\n", labStyleName (style), r.text().c_str());
        }
        std::printf ("  12 edits: %d rolls, %d reverses, %d drops, %d ghosts, %d stutters\n", rolls, revs, drops, ghosts, stut);
        if (style == 6) CHECK (rolls + revs + drops > 0 && rolls + revs + drops + ghosts + stut >= 10);   // (LIQUID: smooth, few edits)
        else CHECK (rolls > 0 && revs > 0 && drops > 0 && rolls + revs + drops + ghosts + stut >= 30);
        // WILD 0: the groove alone, no frills
        Block z; z.lines = 64;
        const auto r0 = breakLab (z, 1, 2, kinds, 64, 2, style, 0, 5);
        CHECK (r0.rolls == 0 && r0.reverses == 0 && r0.drops == 0 && r0.ghosts == 0 && r0.stutters == 0 && r0.halfBars == 0 && r0.notes >= 6);
    }
    // (v0.74) '93 HARDCORE pitches hits UP more often than down; LIQUID hardly touches them
    {
        int up = 0, down = 0, liquidEdits = 0, rollersEdits = 0;
        for (uint32_t seed = 1; seed <= 30; ++seed)
        {
            Block b; b.lines = 64;
            breakLab (b, 0, 0, kinds, 64, 4, 4, 100, seed);
            for (int l = 0; l < 64; ++l) { uint8_t pv = 0; if (b.at (l, 0).has (cmdLetter ('I'), pv)) (pv > 0x80 ? up : down)++; }
            Block q; q.lines = 64; const auto rq = breakLab (q, 0, 0, kinds, 64, 4, 6, 100, seed);
            Block o; o.lines = 64; const auto ro = breakLab (o, 0, 0, kinds, 64, 4, 0, 100, seed);
            liquidEdits += rq.rolls + rq.reverses + rq.drops + rq.stutters; rollersEdits += ro.rolls + ro.reverses + ro.drops + ro.stutters;
        }
        std::printf ("'93 HARDCORE: %d pitched up, %d down; edits LIQUID %d vs '94 ROLLERS %d\n", up, down, liquidEdits, rollersEdits);
        CHECK (up > down * 2 && liquidEdits * 3 < rollersEdits);
    }
    // RE-ROLL BAR: that bar written again, the others untouched
    {
        Block b; b.lines = 64;
        breakLab (b, 1, 2, kinds, 64, 4, 0, 60, 3);
        const Block before = b;
        int changed = 0, others = 0;
        for (uint32_t seed = 1; seed <= 8; ++seed)
        {
            Block x = before;
            const auto r = rerollBar (x, 1, 2, kinds, 64, 4, 2, 2, 80, seed);
            CHECK (valid (x, 1, 64, 2) && r.notes >= 3);
            bool diff = false;
            for (int l = 0; l < 64; ++l)
            {
                const bool same = std::memcmp (&x.at (l, 1), &before.at (l, 1), sizeof (Cell)) == 0;
                if (l >= 32 && l < 48) diff |= ! same; else others += same ? 0 : 1;
            }
            changed += diff ? 1 : 0;
        }
        std::printf ("RE-ROLL BAR 3: changed %d of 8 times, other bars touched %d\n", changed, others);
        CHECK (changed >= 7 && others == 0);
    }
    // the same seed, the same edit; another seed, another edit
    {
        Block a, b, c; a.lines = b.lines = c.lines = 64;
        breakLab (a, 0, 0, kinds, 64, 2, 0, 60, 77);
        breakLab (b, 0, 0, kinds, 64, 2, 0, 60, 77);
        breakLab (c, 0, 0, kinds, 64, 2, 0, 60, 78);
        CHECK (same (a, b, 0, 64) == 0 && same (a, c, 0, 64) > 0);
    }
    // the drill'n'bass style is wilder than techstep (more edits a bar, on average)
    {
        int tech = 0, drill = 0;
        for (uint32_t seed = 1; seed <= 20; ++seed)
        {
            Block a, b; a.lines = b.lines = 64;
            const auto x = breakLab (a, 0, 0, kinds, 64, 2, 1, 70, seed), y = breakLab (b, 0, 0, kinds, 64, 2, 3, 70, seed);
            tech += x.rolls + x.stutters + x.reverses; drill += y.rolls + y.stutters + y.reverses;
        }
        std::printf ("rolls + stutters + reverses over 20: TECHSTEP %d, DRILL'N'BASS %d\n", tech, drill);
        CHECK (drill > tech * 2);
    }
    // MUTATE: a few changes, the rest kept; wilder, more changes
    {
        int calm = 0, wild = 0;
        for (uint32_t seed = 1; seed <= 10; ++seed)
        {
            Block a; a.lines = 64;
            breakLab (a, 0, 0, kinds, 64, 2, 0, 50, seed);
            Block m = a;
            const auto r = mutateBreak (m, 0, 0, kinds, 64, 2, 0, 20, seed + 100);
            const int d = same (a, m, 0, 64);
            CHECK (r.changes >= 1 && d >= 1 && d <= r.changes * 6 && valid (m, 0, 64, 0));
            calm += r.changes;
            Block m2 = a;
            wild += mutateBreak (m2, 0, 0, kinds, 64, 2, 0, 100, seed + 100).changes;
            if (seed == 1) std::printf ("MUTATE (WILD 20): %s - %d lines differ\n", r.text().c_str(), d);
        }
        std::printf ("MUTATE changes over 10: WILD 20 %d, WILD 100 %d\n", calm, wild);
        CHECK (wild > calm);
        // on an empty track it writes a whole edit
        Block e; e.lines = 32;
        CHECK (mutateBreak (e, 0, 0, kinds, 32, 1, 2, 50, 3).notes > 4);
    }
    // a break with no hats or snares found (all OTHER): still an edit, from stand-in slices
    {
        std::vector<HitKind> other (8, HitKind::Other);
        Block b; b.lines = 16;
        const auto r = breakLab (b, 0, 0, other, 16, 1, 2, 80, 9);
        bool ok = r.notes > 3;
        for (int l = 0; l < 16; ++l) if (b.at (l, 0).note > 0) ok = ok && b.at (l, 0).note - kSliceC3 < 8;
        CHECK (ok);
    }
}

static void testBreakTools()
{
    std::printf ("\n== break tools\n");
    Instrument in;
    in.rate = 44100; in.natRate = 44100;
    const char* pat = "KHSHKKSHKHSHKHSS";
    const int sliceLen = 5512;   // (a 16th at 120 BPM)
    uint32_t seed = 12345;
    auto noise = [&] { seed = seed * 1664525u + 1013904223u; return ((seed >> 9) / 4194304.0f) * 2 - 1; };
    in.data.assign ((size_t) sliceLen * 16, 0);
    for (int i = 0; i < 16; ++i)
    {
        in.slices.push_back (i * sliceLen);
        float prevN = 0;
        for (int k = 0; k < sliceLen; ++k)
        {
            const double t = k / 44100.0;
            float v = 0;
            if (pat[i] == 'K') v = (float) (0.9 * std::sin (2 * 3.14159 * (55 + 60 * std::exp (-t * 30)) * t) * std::exp (-t * 12));
            if (pat[i] == 'S') v = (float) ((0.55 * noise() + 0.4 * std::sin (2 * 3.14159 * 190 * t)) * std::exp (-t * 14));
            if (pat[i] == 'H') { const float nn = noise(); v = (float) (0.35 * (nn - prevN) * std::exp (-t * 40)); prevN = nn; }
            in.data[(size_t) (i * sliceLen + k)] = (int16_t) std::clamp (v * 32767.0f, -32767.0f, 32767.0f);
        }
    }
    const auto kinds = classifySlices (in);
    std::string got;
    for (auto k : kinds) got += hitLetter (k);
    std::printf ("kinds: %s (made %s)\n", got.c_str(), pat);
    CHECK (got == pat);
    CHECK (sliceOfKind (kinds, HitKind::Snare) == 2 && sliceOfKind (kinds, HitKind::Snare, 1) == 6 && sliceOfKind (kinds, HitKind::Kick, 2) == 5);

    Block b; b.lines = 64;
    // CLASSIC '94 over one bar: kick on line 0, snare on the 5th 16th (line 16), a quiet ghost (C14) on line 28
    int n = rebuild (b, 0, 3, kinds, 64, 1, rebuildTemplate (0), 0);
    std::printf ("CLASSIC '94: %d notes\n", n);
    CHECK (n == 11);
    CHECK (b.at (0, 0).note == kSliceC3 + 0 && b.at (0, 0).instr == 4);
    CHECK (b.at (16, 0).note == kSliceC3 + 2);
    CHECK (b.at (28, 0).cmd == 0x0C && b.at (28, 0).param == 0x14);
    CHECK (b.at (4, 0).isEmpty());
    // two bars over 64 lines: the second bar's kick a different one
    rebuild (b, 0, 3, kinds, 64, 2, rebuildTemplate (0), 0);
    CHECK (b.at (0, 0).note == kSliceC3 + 0 && b.at (32, 0).note == kSliceC3 + 4);
    // GHOST ROLL: the last 16 lines, kick then snares getting louder
    n = ghostRoll (b, 0, 3, kinds, 64);
    CHECK (n == 16 && b.at (48, 0).note == kSliceC3 + 0);
    CHECK (b.at (49, 0).cmd == 0x0C && b.at (49, 0).param < b.at (63, 0).param && b.at (63, 0).param == 0x40);
    // HALF-TIME / DOUBLE-TIME
    Block h; h.lines = 16;
    for (int l = 0; l < 16; l += 2) h.at (l, 1) = Cell { (uint8_t) (kSliceC3 + l / 2), 1, 0, 0 };
    Block d = h;
    n = halfTime (h, 1, 16);
    CHECK (n == 4 && h.at (0, 1).note == kSliceC3 && h.at (4, 1).note == kSliceC3 + 1 && h.at (2, 1).isEmpty() && h.at (12, 1).note == kSliceC3 + 3);
    n = doubleTime (d, 1, 16);
    CHECK (n == 16 && d.at (1, 1).note == kSliceC3 + 1 && d.at (8, 1).note == kSliceC3 && d.at (15, 1).note == kSliceC3 + 7);
    // no kinds found: stand-ins, nothing crashes
    std::vector<HitKind> none (8, HitKind::Other);
    CHECK (rebuild (b, 2, 0, none, 64, 1, rebuildTemplate (1), 3) > 0);
}

// ---- STRETCH: BEAT SYNC that keeps the pitch
static void testStretchSync()
{
    std::printf ("\n== stretch sync\n");
    Instrument in;
    in.rate = 44100; in.natRate = 44100;
    in.data.resize (88200);   // 2 s of a 441 Hz tone
    for (size_t i = 0; i < in.data.size(); ++i) in.data[i] = (int16_t) (12000 * std::sin (2 * 3.14159265 * 441.0 * i / 44100.0));
    in.slices = { 0, 22050, 44100, 66150 };
    in.loopStart = 0; in.loopLength = 0;
    in.syncLines = 16;
    const auto orig = in.data;
    CHECK (! stretch::wanted (in));
    in.stretchMode = 1;
    CHECK (stretch::wanted (in) && ! stretch::active (in));
    stretch::begin (in);
    CHECK (stretch::needsRender (in, 125, 6));
    // 125 BPM, speed 6: a line is 0.12 s, 16 lines 1.92 s: the 2 s break squeezed to 0.96
    const double f = stretch::factorFor (in, 125, 6);
    std::printf ("factor at 125: %.4f\n", f);
    CHECK (std::abs (f - 0.96) < 1e-6);
    auto r = stretch::make (in, 125, 6);
    CHECK (r.has_value());
    stretch::apply (in, std::move (*r));
    std::printf ("rendered %d samples (source %d), slices %d %d %d %d\n", (int) in.data.size(), (int) orig.size(), in.slices[0], in.slices[1], in.slices[2], in.slices[3]);
    CHECK (stretch::active (in) && ! stretch::needsRender (in, 125, 6) && ! stretch::edited (in));
    CHECK (std::abs ((int) in.data.size() - 84672) < 1500);
    CHECK (in.slices.size() == 4 && std::abs (in.slices[2] - (int) in.data.size() / 2) < 400);
    // the pitch stays: count zero crossings in the middle - 441 Hz still
    {
        int zc = 0;
        for (size_t i = 20001; i < 64101; ++i) if ((in.data[i - 1] < 0) != (in.data[i] < 0)) ++zc;
        const double hz = zc / 2.0 / (44100.0 / 44100.0);
        std::printf ("pitch after the stretch: %.0f Hz\n", hz);
        CHECK (std::abs (hz - 441) < 30);   // (the cycle joins add a crossing now and then)
    }
    // a faster tempo: needs a new render, shorter
    CHECK (stretch::needsRender (in, 170, 6) && ! stretch::needsRender (in, 125.2, 6));
    r = stretch::make (in, 170, 6);
    stretch::apply (in, std::move (*r));
    CHECK (std::abs ((int) in.data.size() - (int) (88200 * 0.70588)) < 1500);
    // PITCH +12: a new render, the same length, an octave up
    in.stretchSemis = 12;
    CHECK (stretch::needsRender (in, 170, 6));
    stretch::apply (in, std::move (*stretch::make (in, 170, 6)));
    {
        int zc = 0;
        for (size_t i = 10001; i < 50001; ++i) if ((in.data[i - 1] < 0) != (in.data[i] < 0)) ++zc;
        std::printf ("pitch +12: %.0f Hz\n", zc / 2.0 / (40000.0 / 44100.0));
        CHECK (std::abs (zc / 2.0 / (40000.0 / 44100.0) - 882) < 30);
    }
    // the original, for saving; and back, untouched
    CHECK (stretch::original (in).data == orig && stretch::original (in).slices == std::vector<int> ({ 0, 22050, 44100, 66150 }));
    // an edit to what plays shows
    in.data[100] ^= 0x1234; in.data[in.data.size() / 64] ^= 0x777;
    CHECK (stretch::edited (in));
    stretch::restore (in);
    CHECK (in.data == orig && in.stretchSrc.empty() && ! stretch::active (in));
}

// ---- CONDITIONS: ?xy plays on pass x of every y; FILL; FIRST
static void testConditions()
{
    std::printf ("\n== conditions\n");
    // the rule itself
    CHECK (conditionPlays (0x12, 1, false) && ! conditionPlays (0x12, 2, false) && conditionPlays (0x12, 3, false));
    CHECK (! conditionPlays (0x24, 1, false) && conditionPlays (0x24, 2, false) && conditionPlays (0x24, 6, false) && ! conditionPlays (0x24, 7, false));
    CHECK (conditionPlays (0x01, 3, true) && ! conditionPlays (0x01, 3, false));
    CHECK (! conditionPlays (0x02, 3, true) && conditionPlays (0x02, 3, false));
    CHECK (conditionPlays (0x03, 1, false) && ! conditionPlays (0x03, 2, false) && ! conditionPlays (0x04, 1, false) && conditionPlays (0x04, 5, false));
    CHECK (commandChar (kCmdCond) == '?' && commandFromChar ('?') == kCmdCond);
    // in the player: a looping block, a note on track 1 with ?24 (plays the 2nd of every 4), one on track 2 with ?01 (FILL)
    auto sHeap = std::make_unique<Song> (makeSong()); Song& s = *sHeap;
    s.blocks[0] = Block {}; s.blocks[0].lines = 4;
    s.blocks[0].at (0, 0) = Cell { 37, 1, kCmdCond, 0x24 };
    s.blocks[0].at (0, 1) = Cell { 37, 1, kCmdCond, 0x01 };
    s.blocks[0].at (1, 2) = Cell { 37, 1, 0x0E, 0xE1 };   // (EE1: line 1 again - not a new pass)
    s.sequence = { 0 };
    auto pHeap = std::make_unique<Player>(); Player& p = *pHeap; p.setSampleRate (48000); p.setSong (&s);
    p.playBlock (0);
    const int lineLen = (int) std::lround (48000 * 2.5 / s.tempo * s.speed);
    std::vector<float> L ((size_t) lineLen), R (L.size());
    std::vector<int> played1, played2;
    // (the windows start half a line in, so each holds one pass's line 0)
    std::vector<int> firstNotes { p.uiNotes[0].load(), p.uiNotes[1].load() };
    p.render (L.data(), R.data(), lineLen / 2);
    if (p.uiNotes[0].load() > firstNotes[0]) played1.push_back (1);
    if (p.uiNotes[1].load() > firstNotes[1]) played2.push_back (1);
    for (int passNo = 2; passNo <= 8; ++passNo)
    {
        if (passNo == 7) p.fill.store (true);
        const int n1 = p.uiNotes[0].load(), n2 = p.uiNotes[1].load();
        for (int k = 0; k < 5; ++k) p.render (L.data(), R.data(), lineLen);   // 4 lines + the repeated one
        if (p.uiNotes[0].load() > n1) played1.push_back (passNo);
        if (p.uiNotes[1].load() > n2) played2.push_back (passNo);
    }
    std::string a, b;
    for (int x : played1) a += std::to_string (x) + " ";
    for (int x : played2) b += std::to_string (x) + " ";
    std::printf ("?24 played on passes: %s / ?01 (FILL from pass 7): %s / block 0 passes %d\n", a.c_str(), b.c_str(), p.blockPassOf (0));
    CHECK (played1 == std::vector<int> ({ 2, 6 }));
    CHECK (played2 == std::vector<int> ({ 7, 8 }));
    CHECK (p.blockPassOf (0) >= 8 && p.blockPassOf (0) <= 9);
}

// ---- (engineering audit) G2 regressions: event queues, numerical containment
static void testAuditEventQueues()
{
    std::printf ("\n== audit: event queues (PR-AUD-004/005/006/010/030/031)\n");
    // the queue itself: stable order for equal offsets, release priority when full, no loss below capacity
    {
        struct Ev { int offset; int type; int note; int vel; };
        EventQueue<Ev, 8> q;
        q.push_back ({ 5, 0, 1, 0 }); q.push_back ({ 2, 0, 2, 0 }); q.push_back ({ 5, 1, 3, 0 }); q.push_back ({ 2, 3, 4, 0 });
        q.sortByOffset();
        CHECK (q.size() == 4 && q[0].note == 2 && q[1].note == 4 && q[2].note == 1 && q[3].note == 3);   // (2,2 then 5,5 in queued order)
        for (int i = 0; i < 4; ++i) q.push_back ({ 9, 0, 10 + i, 0 });
        CHECK (q.size() == 8 && q.dropped() == 0);
        CHECK (! q.push_back ({ 9, 0, 99, 0 }) && q.dropped() == 1);              // a note-on into a full queue: dropped
        CHECK (q.push_back ({ 9, 1, 13, 0 }) && q.size() == 8 && q.dropped() == 2); // a note-off: kept, the newest note-on goes
        CHECK (q[7].type == 1 && q[7].note == 13 && q[6].note == 12);
        q.erase (q.begin(), q.begin() + 3);
        CHECK (q.size() == 5 && q[0].note == 3);
        NoteStack h; for (int k = 0; k < 140; ++k) { h.remove (k % 128); h.push_back (k % 128); }
        CHECK (h.size() == 128 && h.back() == 11);
        h.remove (11); CHECK (h.size() == 127 && h.back() == 10);
    }
    // every built-in synth: 1500 note-ons and their note-offs in one block leave nothing sounding (they used to: the
    // note-offs past 1024 were dropped)
    for (const char* key : { kSubKey, kAcidKey, kReeseKey, kRaveKey, kTg101Key, kPadKey, kMorphKey, kRomKey, kCraftyKey, kHelixKey, kGrainKey })
    {
        Instrument in; makeBuiltin (in, key);
        auto s = createBuiltinSynth (in, 48000); s->update (in);
        if (auto* h = dynamic_cast<HelixSynth*> (s.get())) h->waitTables();
        std::vector<float> L (512), R (512);
        for (int i = 0; i < 1500; ++i) s->noteOn (24 + i % 72, 100, 10);
        for (int i = 0; i < 1500; ++i) s->noteOff (24 + i % 72, 20);
        s->render (L.data(), R.data(), 512);
        double tail = 0;
        for (int b = 0; b < 375; ++b) { s->render (L.data(), R.data(), 512); if (b >= 355) for (int i = 0; i < 512; ++i) tail = std::max (tail, (double) std::abs (L[(size_t) i])); }
        if (tail > 1.0e-4) std::printf ("  %s still sounding: %g\n", key, tail);
        CHECK (tail <= 1.0e-4);
    }
    // the drums: a panic at an offset silences what started before it, not what starts after (PR-AUD-031)
    {
        Instrument in; makeBuiltin (in, kDrum808Key);
        auto s = createBuiltinSynth (in, 48000); s->update (in);
        std::vector<float> L (4800), R (4800);
        s->noteOn (36, 127, 0); s->allNotesOff (2400); s->noteOn (36, 127, 3600);
        s->render (L.data(), R.data(), 4800);
        double before = 0, gap = 0, after = 0;
        for (int i = 0; i < 2400; ++i) before = std::max (before, (double) std::abs (L[(size_t) i]));
        for (int i = 2700; i < 3600; ++i) gap = std::max (gap, (double) std::abs (L[(size_t) i]));
        for (int i = 3600; i < 4800; ++i) after = std::max (after, (double) std::abs (L[(size_t) i]));
        CHECK (before > 0.05 && gap < 0.01 && after > 0.05);
        // out-of-order queueing plays in time order (PR-AUD-030): the same hits queued backwards sound the same
        auto a = createBuiltinSynth (in, 48000), b = createBuiltinSynth (in, 48000);
        a->update (in); b->update (in);
        std::vector<float> aL (2048), aR (2048), bL (2048), bR (2048);
        a->noteOn (36, 127, 100); a->noteOn (38, 127, 900);
        b->noteOn (38, 127, 900); b->noteOn (36, 127, 100);
        a->render (aL.data(), aR.data(), 2048); b->render (bL.data(), bR.data(), 2048);
        CHECK (aL == bL);
    }
}

static void testAuditNonFinite()
{
    std::printf ("\n== audit: NaN / Inf containment (PR-AUD-015, NEW-003)\n");
    // every built-in effect on a track insert: one NaN, then one Inf, in the track's input. The mixer's output stays
    // finite, and the effect works again afterwards (it used to output NaN for good)
    for (int t = 1; t < (int) FxType::Count; ++t)
    {
        const auto type = (FxType) t;
        if (! isBuiltinFx (type)) continue;
        MixerEngine mx; mx.prepare (48000);
        MixerSettings m; initFxSlot (m.ch[0].inserts[0], type);
        mx.syncEffectsNow (m);
        const int n = 256;
        bool allFinite = true; double lateEnergy = 0;
        uint32_t seed = 99;
        for (int blk = 0; blk < 400; ++blk)
        {
            std::vector<float> l (n), r (n);
            for (int i = 0; i < n; ++i) { seed = seed * 1664525u + 1013904223u; l[(size_t) i] = r[(size_t) i] = ((int) (seed >> 9) - (1 << 22)) / (float) (1 << 23) * 0.25f; }
            if (blk == 20) l[7] = std::numeric_limits<float>::quiet_NaN();
            if (blk == 60) r[9] = std::numeric_limits<float>::infinity();
            float* tl[1] = { l.data() }; float* tr[1] = { r.data() };
            std::vector<float> oL (n), oR (n);
            mx.process (m, tl, tr, 1, nullptr, nullptr, oL.data(), oR.data(), n, 125);
            for (int i = 0; i < n; ++i) { allFinite &= std::isfinite (oL[(size_t) i]) && std::isfinite (oR[(size_t) i]); if (blk >= 300) lateEnergy += (double) oL[(size_t) i] * oL[(size_t) i]; }
        }
        if (! allFinite || lateEnergy <= 0) std::printf ("  %s: finite %d, late energy %g\n", fxName (type).c_str(), (int) allFinite, lateEnergy);
        CHECK (allFinite);
        CHECK (lateEnergy > 0);   // (still making sound - not muted for good)
        CHECK (mx.nonFiniteEvents.load() >= 2);
    }
    CHECK (isFiniteBits (1.0f) && ! isFiniteBits (std::numeric_limits<float>::quiet_NaN()) && ! isFiniteBits (-std::numeric_limits<float>::infinity()) && isFiniteBits (1.0e-40f));
}

// (G3) PHAT CRUSHER says how late it is, and the mixer lines the other tracks up with it (PR-AUD-012)
static void testAuditLatency()
{
    std::printf ("\n== audit: effect latency is reported and compensated (PR-AUD-012)\n");
    MixerEngine mx; mx.prepare (48000);
    MixerSettings m; initFxSlot (m.ch[0].inserts[0], FxType::PhatCrusher);
    const auto& ps = fxParams (FxType::PhatCrusher);
    for (size_t i = 0; i < ps.size(); ++i) if (ps[i].name == "MIX") m.ch[0].inserts[0].p[i] = 0.0f;   // (the dry path alone: an exact copy, late)
    mx.syncEffectsNow (m);
    const int n = 256;
    std::vector<float> out;
    for (int b = 0; b < 6; ++b)
    {
        std::vector<float> l0 (n), r0 (n), l1 (n), r1 (n);
        if (b == 1) { l0[100] = r0[100] = 0.5f; l1[100] = r1[100] = 0.5f; }   // the same click on both tracks
        float* tl[2] = { l0.data(), l1.data() }; float* tr[2] = { r0.data(), r1.data() };
        std::vector<float> oL (n), oR (n);
        mx.process (m, tl, tr, 2, nullptr, nullptr, oL.data(), oR.data(), n, 125);
        out.insert (out.end(), oL.begin(), oL.end());
    }
    int peaks = 0, at = -1; float top = 0;
    for (int i = 0; i < (int) out.size(); ++i) { if (std::abs (out[(size_t) i]) > 0.2f) ++peaks; if (std::abs (out[(size_t) i]) > top) { top = std::abs (out[(size_t) i]); at = i; } }
    std::printf ("  latency() %d, mixer total %d; the two clicks: %d sample(s) above 0.2, peak %.3f at %d\n", makeEffect (FxType::PhatCrusher)->latency(), mx.totalLatency(), peaks, top, at);
    CHECK (makeEffect (FxType::PhatCrusher)->latency() == fxkit::Oversampler2x::kLatency);
    CHECK (peaks == 1 && top > 0.8f);   // (one click, both tracks together - it used to be two clicks 15 samples apart)
}

// (G3) a send comes back lined up with its source when the return's effect is late (PR-AUD-013)
static void testAuditReturnAlign()
{
    std::printf ("\n== audit: returns lined up with the dry mix (PR-AUD-013)\n");
    MixerEngine mx; mx.prepare (48000);
    MixerSettings m;
    initFxSlot (m.ret[0].inserts[0], FxType::PhatCrusher);   // 15 samples late
    const auto& ps = fxParams (FxType::PhatCrusher);
    for (size_t i = 0; i < ps.size(); ++i) if (ps[i].name == "MIX") m.ret[0].inserts[0].p[i] = 0.0f;   // (a late, exact copy)
    m.ch[0].send[0] = 1.0f;
    mx.syncEffectsNow (m);
    const int n = 256;
    std::vector<float> out;
    for (int b = 0; b < 6; ++b)
    {
        std::vector<float> l (n), r (n);
        if (b == 1) l[100] = r[100] = 0.4f;
        float* tl[1] = { l.data() }; float* tr[1] = { r.data() };
        std::vector<float> oL (n), oR (n);
        mx.process (m, tl, tr, 1, nullptr, nullptr, oL.data(), oR.data(), n, 125);
        out.insert (out.end(), oL.begin(), oL.end());
    }
    int peaks = 0, at = -1; float top = 0;
    for (int i = 0; i < (int) out.size(); ++i) { if (std::abs (out[(size_t) i]) > 0.1f) ++peaks; if (std::abs (out[(size_t) i]) > top) { top = std::abs (out[(size_t) i]); at = i; } }
    std::printf ("  mixer total latency %d; dry + return: %d sample(s) above 0.1, peak %.3f at %d\n", mx.totalLatency(), peaks, top, at);
    CHECK (peaks == 1 && top > 0.6f);   // (one click: the dry waited for the return - it used to be two, 15 samples apart)
    CHECK (mx.totalLatency() == 15);
}

// (G3) a bounce with FX: the tracks, a late return and a late master all line up, with the whole delay cut off the
// start (PR-AUD-025); the tail waits for a quiet second (PR-AUD-024)
static void testAuditBounceAlign()
{
    std::printf ("\n== audit: bounce with FX lined up, tail kept (PR-AUD-024 / -025)\n");
    auto songHeap = std::make_unique<Song>(); Song& song = *songHeap;
    song.numTracks = 4;
    auto& in = song.instruments[0];
    in.clear(); in.name = "CLICK"; in.volume = 64;
    in.data.assign (4000, 0); in.data[1] = 30000;   // (a single click, no loop)
    song.blocks[0].at (0, 0) = { 37, 1, 0, 0 };
    const auto& ps = fxParams (FxType::PhatCrusher);
    auto dryOnly = [&] (FxSlot& sl) { initFxSlot (sl, FxType::PhatCrusher); for (size_t i = 0; i < ps.size(); ++i) if (ps[i].name == "MIX") sl.p[i] = 0.0f; };
    dryOnly (song.mixer.ret[0].inserts[0]);      // the return: 15 samples late
    dryOnly (song.mixer.master.inserts[0]);      // the master: 15 more
    song.mixer.ch[0].send[0] = 1.0f;
    BounceResult res; std::string err;
    const bool ok = bounceRange (song, PaulaOptions {}, 48000, { 0, 0, 3, 0, 0, true }, res, nullptr, err);
    // the clicks: groups of samples above 40 % of the loudest, more than 4 samples apart
    float top = 0; for (float v : res.left) top = std::max (top, std::abs (v));
    int groups = 0, firstAt = -1, last = -100;
    for (int i = 0; i < (int) res.left.size(); ++i)
        if (std::abs (res.left[(size_t) i]) > 0.4f * top) { if (i - last > 4) { ++groups; if (firstAt < 0) firstAt = i; } last = i; }
    std::printf ("  ok %d (%s): %zu samples, %d click(s), the first at %d, cut short: range %d tail %d\n",
                 (int) ok, err.c_str(), res.left.size(), groups, firstAt, (int) res.rangeCut, (int) res.tailCut);
    CHECK (ok && groups == 1);            // (the dry and the return together: they used to come out 15 samples apart)
    CHECK (firstAt >= 0 && firstAt < 8);  // (and the whole 30-sample delay taken off the start)
    CHECK (! res.rangeCut && ! res.tailCut);

    // an echo 700 ms after the click (DELAY, unsynced) - longer than the quarter-second gap the tail used to allow
    auto echoHeap = std::make_unique<Song> (song); Song& echo = *echoHeap;
    echo.mixer = MixerSettings {};
    auto& d = echo.mixer.ch[0].inserts[0];
    initFxSlot (d, FxType::Delay);
    d.p[0] = (float) (std::log (700.0) / std::log (2000.0)); d.p[1] = 0.0f; d.p[2] = 0.6f; d.p[5] = 0.5f;   // (TIME 700 ms, SYNC off, FEEDBACK, MIX)
    BounceResult er; std::string e2;
    CHECK (bounceRange (echo, PaulaOptions {}, 48000, { 0, 0, 3, 0, 0, true }, er, nullptr, e2));
    double late = 0; for (size_t i = (size_t) (48000 * 0.6); i < er.left.size(); ++i) late = std::max (late, (double) std::abs (er.left[i]));
    std::printf ("  echo bounce: %.2f s long, loudest after 0.6 s %.3f\n", er.left.size() / 48000.0, late);
    CHECK (er.left.size() > (size_t) (48000 * 1.5) && late > 0.05);   // (the echoes are in it - it used to stop before the first)
}

// (G3) one musical timeline: instruments and the hosted plug-ins' play head get the song's own beat position at the start
// of each chunk - continuous through a tempo change, right when starting mid-song, and "stopped" when stopped
// (PR-AUD-019 / -022 / -028, PR-DSP-027)
static void testAuditTimeline()
{
    std::printf ("\n== audit: one musical timeline (PR-AUD-019 / -022 / -028, PR-DSP-027)\n");
    struct Spy : FakeSynth
    {
        std::vector<std::tuple<double, double, bool>> seen;
        Spy (std::vector<Ev>* l, long long* c) : FakeSynth (l, c) { level = 0; }
        void transport (double q, double b, bool pl) override { seen.emplace_back (q, b, pl); }
    };
    struct Listener : Player::TransportListener
    {
        std::vector<double> q;
        void chunkTransport (double beats, double, bool, double) override { q.push_back (beats); }
    };
    auto songHeap = std::make_unique<Song>(); Song& song = *songHeap;
    song.numTracks = 4;
    auto& in = song.instruments[0];
    in.plugin = true; in.pluginKey = "spy"; in.pluginName = "SPY";
    song.blocks[0].at (16, 1) = { 0, 0, 0xF, 0xFA };   // tempo 125 -> 250 at line 16
    std::vector<Ev> log; long long clk = 0;
    Spy* spy = nullptr;
    auto heldPlayer = std::make_unique<Player>();
    Player& p = *heldPlayer;
    p.setSampleRate (48000);
    p.synths().factory = [&] (int, const Instrument&, double) { auto s = std::make_unique<Spy> (&log, &clk); spy = s.get(); return s; };
    p.synths().syncNow (song, 48000);
    p.synths().prepare (48000, MixerEngine::kMaxBlock);
    p.setSong (&song);
    Listener host; p.transportListener = &host;
    std::vector<float> L (512), R (512);
    p.playSong (0, 8);   // (from line 8: two beats in)
    for (int c = 0; c < 120; ++c) p.render (L.data(), R.data(), 512);
    CHECK (spy != nullptr && ! spy->seen.empty());
    if (spy == nullptr || spy->seen.empty()) return;
    // continuity: each chunk's position = the last one + that chunk's length at its tempo
    double worstGap = 0, oldWorst = 0; bool tempoChanged = false;
    long long samples = 0;
    for (size_t k = 1; k < spy->seen.size(); ++k)
    {
        const auto [q0, b0, p0] = spy->seen[k - 1];
        const auto [q1, b1, p1] = spy->seen[k];
        tempoChanged = tempoChanged || b1 != b0;
        // (a tempo change mid-chunk: the chunk's own steps give a bound of one chunk at the faster tempo)
        worstGap = std::max (worstGap, std::abs ((q1 - q0) - b0 * 512.0 / 60.0 / 48000.0));
        samples += 512;
        // what the old play head said: samples since start, scaled by the tempo now
        const double oldQ = (double) samples / 48000.0 * b1 / 60.0;
        oldWorst = std::max (oldWorst, std::abs ((oldQ - (q1 - std::get<0> (spy->seen[0])))));
    }
    std::printf ("  first chunk at %.3f beats (started at line 8 = 2 beats); tempo changed %d; worst step error %.4f beats;"
                 " the old play head was off by up to %.2f beats\n", std::get<0> (spy->seen[0]), (int) tempoChanged, worstGap, oldWorst);
    CHECK (std::abs (std::get<0> (spy->seen[0]) - 2.0) < 1e-9);       // (it used to start at 0 whatever the start)
    CHECK (tempoChanged && worstGap < 512.0 * (250.0 - 125.0) / 60.0 / 48000.0 + 1e-9);   // (no jump at the tempo change)
    CHECK (std::get<2> (spy->seen.back()));
    CHECK (host.q.size() == spy->seen.size() && host.q.back() == std::get<0> (spy->seen.back()));
    p.stop();
    p.render (L.data(), R.data(), 512);
    CHECK (! std::get<2> (spy->seen.back()));                           // (stopped: Helix used to be told "playing" for ever)
}

// (G3) the synths run at 4x report the delay that brings: measured on their own filters, and the samples on the other
// tracks wait for it (PR-AUD-032)
static void testAuditSynthLatency()
{
    std::printf ("\n== audit: the 4x synths report their delay, and the other tracks line up with them (PR-AUD-032)\n");
    // the decimator alone, an impulse where a synth starts an event (offset * kOs); the whole oversampler, an impulse in
    int decAt = 0, osAt = 0; float top = 0;
    {
        Decimator d; d.reset();
        for (int m = 0; m < 200; ++m) { float hi[kOs] {}; if (m == 100) hi[0] = 1.0f; const float y = std::abs (d.push (hi)); if (y > top) { top = y; decAt = m - 100; } }
        Oversampler o; o.reset(); top = 0;
        for (int m = 0; m < 200; ++m) { const float y = std::abs (o.process (m == 100 ? 1.0f : 0.0f, [] (float v) { return v; })); if (y > top) { top = y; osAt = m - 100; } }
    }
    AcidSynth acid; Tg101Synth tg; DrumSynth drum (false); SubSynth sub; ReeseSynth reese;
    std::printf ("  measured: decimator %d, oversampler %d; reported: ACID %d TG101 %d DRUM %d SUB %d REESE %d\n",
                 decAt, osAt, acid.latency(), tg.latency(), drum.latency(), sub.latency(), reese.latency());
    CHECK (decAt == kDecimatorLatency && osAt == kOversamplerLatency);
    CHECK (acid.latency() == decAt && tg.latency() == decAt && drum.latency() == decAt);
    CHECK (sub.latency() == osAt && reese.latency() == osAt);

    // a click on track 0; an ACID in the song (on another track): the click comes out the ACID's delay later than it
    // does with no ACID - before, the ACID's notes were 11 samples behind the samples
    auto clickAt = [] (bool withAcid)
    {
        auto songHeap = std::make_unique<Song>(); Song& song = *songHeap; song.numTracks = 4;
        auto& in = song.instruments[0];
        in.clear(); in.name = "CLICK"; in.volume = 64; in.data.assign (4000, 0); in.data[1] = 30000;
        song.blocks[0].at (0, 0) = { 37, 1, 0, 0 };
        if (withAcid) { auto& a = song.instruments[1]; a.plugin = true; a.pluginKey = kAcidKey; a.pluginName = "ACID"; }
        auto held = std::make_unique<Player>(); Player& p = *held;
        p.setSampleRate (48000);
        p.synths().factory = [] (int, const Instrument& i, double) -> std::unique_ptr<PluginSynth> { if (i.pluginKey == kAcidKey) return std::make_unique<AcidSynth>(); return nullptr; };
        p.synths().syncNow (song, 48000);
        p.synths().prepare (48000, MixerEngine::kMaxBlock);
        p.setSong (&song);
        p.playSong (0, 0);
        std::vector<float> L (512), R (512);
        for (int c = 0; c < 8; ++c)
        {
            p.render (L.data(), R.data(), 512);
            for (int i = 0; i < 512; ++i) if (std::abs (L[(size_t) i]) > 0.05f) return c * 512 + i;
        }
        return -1;
    };
    const int plain = clickAt (false), lined = clickAt (true);
    std::printf ("  the click: at %d alone, at %d with an ACID in the song (%+d)\n", plain, lined, lined - plain);
    CHECK (plain >= 0 && lined - plain == kDecimatorLatency);
}

// (G3) CRAFTY's notes land where they were played: the offset swept across the core's old 128-frame chunk (PR-AUD-026)
static void testAuditCraftyTiming()
{
    std::printf ("\n== audit: CRAFTY's notes on time, wherever they fall in a block (PR-AUD-026)\n");
    int lo = 1 << 30, hi = -1;
    std::string row;
    for (int o = 0; o < 512; o += 23)
    {
        CraftySynth c; c.prepare (48000, 512);
        std::vector<float> L (512), R (512), all;
        for (int b = 0; b < 4; ++b)
        {
            if (b == 1) c.noteOn (60, 127, o);
            c.render (L.data(), R.data(), 512);
            all.insert (all.end(), L.begin(), L.end());
        }
        int on = -1;
        for (int i = 0; i < (int) all.size() && on < 0; ++i) if (std::abs (all[(size_t) i]) > 1.0e-4f) on = i;
        const int late = on - (512 + o);
        lo = std::min (lo, late); hi = std::max (hi, late);
        row += " " + std::to_string (late);
    }
    std::printf ("  onset after the note's offset (samples), offsets 0..511 step 23:%s\n  spread %d (lo %d, hi %d)\n", row.c_str(), hi - lo, lo, hi);
    CHECK (lo >= 0 && hi - lo <= 5);   // (the 4-frame control step: 4.35 samples at 48 kHz; it used to be up to 139)
    // the sound itself is the same however the core's chunks fall: a held chord rendered in blocks of 512 and of 37
    auto take = [] (int block)
    {
        CraftySynth c; c.prepare (48000, 512);
        c.noteOn (48, 110, 0); c.noteOn (55, 90, 0); c.noteOn (63, 100, 0);
        std::vector<float> out, L ((size_t) block), R ((size_t) block);
        for (int done = 0; done < 96000; done += block) { c.render (L.data(), R.data(), block); out.insert (out.end(), L.begin(), L.end()); }
        out.resize (96000);
        return out;
    };
    const auto a = take (512), b = take (37);
    double diff = 0, peak = 0; for (size_t i = 0; i < a.size(); ++i) { diff = std::max (diff, (double) std::abs (a[i] - b[i])); peak = std::max (peak, (double) std::abs (a[i])); }
    std::printf ("  a 2 s chord in blocks of 512 and of 37: largest difference %.3g (peak %.3f)\n", diff, peak);
    CHECK (peak > 0.01 && diff == 0.0);
}

// (PR-QA-005) the analysis modes' raw float output: the folder must exist and every byte must be written, or the run fails
static int exportFailures = 0;
static const char* exportDir()
{
    const char* d = std::getenv ("PRV_DIR");
    std::error_code ec;
    if (d == nullptr || ! std::filesystem::is_directory (d, ec)) { std::printf ("FAIL PRV_DIR is not a folder: %s\n", d ? d : "(unset)"); ++exportFailures; return nullptr; }
    return d;
}
static bool writeF32 (const std::string& path, const float* data, size_t n)
{
    FILE* fp = std::fopen (path.c_str(), "wb");
    if (fp == nullptr) { std::printf ("FAIL can't open %s\n", path.c_str()); ++exportFailures; return false; }
    const size_t w = std::fwrite (data, sizeof (float), n, fp);
    const bool closed = std::fclose (fp) == 0;
    if (w != n || ! closed) { std::printf ("FAIL wrote %zu of %zu floats to %s\n", w, n, path.c_str()); ++exportFailures; return false; }
    return true;
}

// ---------------------------------------------------------------- (Private Beta 2, reliability) observation only
// Sample playback at its edges, in every playback model: empty and one-frame samples, loops at the very end, loops that
// don't fit, 9xx offsets at and past the end, reverse (Uxx) at the edges, START / END at the edges, the smallest
// ping-pong loop, a right side of another length, the highest note on the smallest loop. Nothing here changes sound:
// each case is played and checked for finite, bounded output and for sounding / falling silent where it must.
// (Production Workflow item 56, D15) the song's timeline against the Player: every line's start time in one pass, worked out from the
// tempo, speed and the timing commands, equals where the Player starts that line (its stamps on the sample clock) (PRV_ONLY=timeline)
static void testSongTimeline()
{
    std::printf ("\n== item 56: the song's timeline (CURRENT / TOTAL) against the Player\n");
    auto check1 = [] (Song& s, const char* name, SongTimeline::End wantEnd)
    {
        const auto tl = songTimeline (s);
        auto pHeap = std::make_unique<Player>(); Player& p = *pHeap; p.setSampleRate (48000); p.setSong (&s);
        p.playSong (0, 0);
        std::vector<float> L (480), R (480);
        const long total = (long) std::ceil (tl.total * 48000.0) + 48000;
        int checked = 0, worst = 0;
        std::set<std::pair<int, int>> seen;
        for (long done = 0; done < total && p.isPlaying(); done += 480)
        {
            p.render (L.data(), R.data(), 480);
            for (int64_t c = p.sampleClock() - 480; c < p.sampleClock(); ++c)
            {
                const auto a = p.shownAt (c);
                if (! a.valid || ! a.playing || a.clock != c) continue;
                if (! seen.insert ({ a.seqPos, a.line }).second) continue;   // (the first time each line starts)
                const double want = tl.at (a.seqPos, a.line);
                if (want < 0) continue;
                worst = std::max (worst, (int) std::llabs ((long long) std::llround (want * 48000.0) - c));
                ++checked;
            }
        }
        std::printf ("  %s: %d lines checked, worst %d samples apart; total %.3f s, end %d\n", name, checked, worst, tl.total, (int) tl.end);
        CHECK (checked > 10 && worst <= 2 && tl.end == wantEnd);
        return tl;
    };
    // plain: 2 blocks of 64 lines at 125 BPM, speed 6: 128 x 0.12 s
    auto sHeap = std::make_unique<Song>(); Song& s = *sHeap;
    s.tempo = 125; s.speed = 6; s.numTracks = 4;
    s.blocks.assign (2, Block {}); s.blocks[0].lines = 64; s.blocks[1].lines = 64; s.sequence = { 0, 1 };
    const auto t0 = check1 (s, "plain", SongTimeline::End::Finished);
    CHECK (std::abs (t0.total - 15.36) < 1e-9 && std::abs (t0.at (1, 0) - 7.68) < 1e-9);
    // tempo 250 from line 32, speed 3 from block 1, a row delay (EE2) at line 40, a line loop (E60 at 8, E62 at 11), a break (D10) in block 1
    s.blocks[0].at (32, 1) = Cell { 0, 0, 0xF, 0xFA };
    s.blocks[0].at (40, 2) = Cell { 0, 0, 0xE, 0xE2 };
    s.blocks[0].at (8, 3) = Cell { 0, 0, 0xE, 0x60 }; s.blocks[0].at (11, 3) = Cell { 0, 0, 0xE, 0x62 };
    s.blocks[1].at (0, 0) = Cell { 0, 0, 0xF, 0x03 };
    s.blocks[1].at (20, 0) = Cell { 0, 0, 0xD, 0x10 };
    s.blocks.push_back (Block {}); s.blocks[2].lines = 32; s.sequence = { 0, 1, 2 };
    check1 (s, "tempo, speed, row delay, line loop, break", SongTimeline::End::Finished);
    // a jump back (B01 at the end of position 2): loops from position 1 for ever
    s.blocks[2].at (31, 0) = Cell { 0, 0, 0xB, 0x01 };
    const auto tj = check1 (s, "jump back", SongTimeline::End::JumpedBack);
    CHECK (tj.jumpBackTo == 1);
    // F00 stops it
    s.blocks[2].at (31, 0) = Cell { 0, 0, 0xF, 0x00 };
    check1 (s, "F00", SongTimeline::End::Stopped);
    // a block on its own (BLOCK play)
    const auto tb = songTimeline (s, 0);
    CHECK (tb.lineStart.size() == 1 && tb.total > 0 && tb.at (0, 63) > tb.at (0, 0));
}

// (Production Workflow items 22 + 54, PW CP2 review s9) the five states kept apart: the song's and the block's usage (tracks) from
// instrumentUsage; TRIGGERED and SOUNDING from the Player's activity on the VDC clock - a volume-0 note and a muted track's note are
// triggered but not sounding, a looped note sounds until its OFF, a one-shot stops sounding when it ends, a plug-in instrument sounds
// by its output (PRV_ONLY=activity; PRV_PLANT_ACTIVITY=counter takes SOUNDING from the note-ons and must fail)
static void testInstrumentActivity()
{
    std::printf ("\n== items 22 + 54: instrument usage and activity (selected / song / block / triggered / sounding)\n");
    const bool plant = std::getenv ("PRV_PLANT_ACTIVITY") != nullptr && std::string (std::getenv ("PRV_PLANT_ACTIVITY")) == "counter";
    auto sHeap = std::make_unique<Song>(); Song& s = *sHeap;
    s.tempo = 125; s.speed = 6; s.numTracks = 4;
    auto& lp = s.instruments[0]; lp.name = "LOOP"; lp.data.resize (32);
    for (int i = 0; i < 32; ++i) lp.data[(size_t) i] = (int16_t) (i < 16 ? 20000 : -20000);
    lp.loopStart = 0; lp.loopLength = 32;
    for (int k : { 1, 2, 3 })
    {
        auto& in = s.instruments[(size_t) k]; in.name = "ONE"; in.data.assign (480, (int16_t) 20000); in.loopLength = 0;
    }
    makeBuiltin (s.instruments[5], kSubKey);
    s.instruments[6] = s.instruments[1]; s.instruments[6].layerFrom = 0; s.instruments[6].layerTrack = 3;   // (07 layers track 1 on 4)
    s.blocks.assign (2, Block {}); s.blocks[0].lines = 16; s.blocks[1].lines = 16;
    auto& b = s.blocks[0];
    b.at (0, 0) = Cell { 25, 1, 0, 0 };   b.at (8, 0) = Cell { kNoteOff, 0, 0, 0 };   // 01 LOOP, track 1: lines 0-7
    b.at (2, 1) = Cell { 25, 2, 0, 0 };                                              // 02 one-shot, track 2
    b.at (4, 2) = Cell { 25, 3, 0xC, 0x00 };                                         // 03 at volume 0, track 3
    b.at (6, 3) = Cell { 25, 4, 0, 0 };                                              // 04 on track 4 (muted)
    b.at (10, 1) = Cell { 37, 6, 0, 0 };                                             // 06 SUB (a plug-in instrument), track 2
    // 08: looped, with a 0.25 s release - played on track 3 at line 12, OFF at line 13: it sounds through its release tail, then stops
    s.instruments[7] = s.instruments[0]; s.instruments[7].name = "TAIL"; s.instruments[7].volEnv.on = true; s.instruments[7].volEnv.release = 0.25f;
    b.at (12, 2) = Cell { 25, 8, 0, 0 };  b.at (13, 2) = Cell { kNoteOff, 0, 0, 0 };
    s.blocks[1].at (0, 2) = Cell { 25, 2, 0, 0 };                                    // 02 again, in block 1 only on track 3
    s.blocks[1].at (1, 2) = Cell { 0, 0, kCmdTable, 0x05 };                          // a TABLE command naming 05, track 3
    s.sequence = { 0, 1 };

    // usage: the song's and the block's tracks, kept apart
    const auto u0 = instrumentUsage (s, 0), u1 = instrumentUsage (s, 1);
    std::printf ("  usage: 01 %x/%x, 02 %x/%x/%x, 03 %x, 05 %x/%x, 07 %x, 08 %x, 09 %x\n", u0.song[0], u0.block[0], u0.song[1], u0.block[1], u1.block[1],
                 u0.song[2], u0.song[4], u0.block[4], u0.song[6], u0.song[7], u0.song[8]);
    CHECK (u0.song[0] == 0x1 && u0.block[0] == 0x1 && u1.block[0] == 0);
    CHECK (u0.song[1] == 0x6 && u0.block[1] == 0x2 && u1.block[1] == 0x4);    // (song: tracks 2 and 3; block 0: 2; block 1: 3)
    CHECK (u0.song[2] == 0x4 && u0.song[3] == 0x8 && u0.song[5] == 0x2 && u0.song[7] == 0x4 && u0.song[8] == 0);
    CHECK (u0.song[4] == 0x4 && u0.block[4] == 0 && u1.block[4] == 0x4);      // (a TABLE command counts where it is)
    CHECK (u0.song[6] == 0x8 && u0.block[6] == 0x8 && u1.block[6] == 0);      // (LAYER: on track 4 where track 1 has notes - block 0 only)
    CHECK (instrumentUsage (s, -1).block[1] == 0);

    // activity
    auto pHeap = std::make_unique<Player>(); Player& p = *pHeap; p.setSampleRate (48000); p.setSong (&s);
    p.synths().factory = [] (int, const Instrument& in, double sr) { return createBuiltinSynth (in, sr); };
    p.synths().syncNow (s, 48000);
    p.actPlantCounter = plant;
    p.mute[3].store (true);
    const int64_t line = 5760;   // (125 BPM, speed 6: 0.12 s)
    std::vector<float> L (480), R (480);
    CHECK (! p.activityAt (0, 2400).valid);                                    // (nothing rendered: no answer)
    p.playSong (0, 0);
    for (int k = 0; k < 16 * 12 + 24; ++k) p.render (L.data(), R.data(), 480);
    auto at = [&] (int64_t c) { return p.activityAt (c, 2400); };   // (a 50 ms flash)
    auto bit = [] (uint64_t m, int i) { return ((m >> i) & 1) != 0; };
    const auto a0 = at (500), a6 = at (6 * line + 1000), a9 = at (9 * line + 500);
    const auto a2 = at (2 * line + 1000), a2e = at (2 * line + 5000), a4 = at (4 * line + 500), a6m = at (6 * line + 500), a10 = at (10 * line + 2000);
    const auto t12 = at (12 * line + 3000), tTail = at (13 * line + 4800), tDone = at (13 * line + 21600);   // (08: held, 0.1 s into its release, 0.45 s: done)
    std::printf ("  01 LOOP: line 0 trig %d snd %d, line 6 trig %d snd %d, after OFF snd %d\n", bit (a0.triggered, 0), bit (a0.sounding, 0), bit (a6.triggered, 0), bit (a6.sounding, 0), bit (a9.sounding, 0));
    std::printf ("  02 one-shot: +20 ms trig %d snd %d, +104 ms trig %d snd %d\n", bit (a2.triggered, 1), bit (a2.sounding, 1), bit (a2e.triggered, 1), bit (a2e.sounding, 1));
    std::printf ("  03 volume 0: trig %d snd %d; 04 muted track: trig %d snd %d; 06 SUB: trig %d snd %d; 09 never: %d\n", bit (a4.triggered, 2), bit (a4.sounding, 2),
                 bit (a6m.triggered, 3), bit (a6m.sounding, 3), bit (a10.triggered, 5), bit (a10.sounding, 5), bit (a10.sounding | a10.triggered, 8));
    std::printf ("  08 release tail: held %d, 0.1 s after OFF %d, 0.45 s after %d\n", bit (t12.sounding, 7), bit (tTail.sounding, 7), bit (tDone.sounding, 7));
    CHECK (a0.valid && bit (a0.triggered, 0) && bit (a0.sounding, 0));
    CHECK (bit (a6.sounding, 0) && ! bit (a6.triggered, 0));                  // (sounding, not just started)
    CHECK (! bit (a9.sounding, 0));                                            // (its OFF)
    CHECK (bit (a2.triggered, 1) && bit (a2.sounding, 1) && ! bit (a2e.triggered, 1) && ! bit (a2e.sounding, 1));   // (a one-shot ends)
    CHECK (bit (a4.triggered, 2) && ! bit (a4.sounding, 2));                  // (volume 0: played, not heard)
    CHECK (bit (a6m.triggered, 3) && ! bit (a6m.sounding, 3));                // (a muted track: played, not heard)
    CHECK (bit (a10.triggered, 5) && bit (a10.sounding, 5) && ! bit (at (9 * line + 500).sounding, 5));   // (a plug-in instrument, by its output)
    CHECK (! bit (a10.sounding | a10.triggered | a2.sounding | a2.triggered, 8));
    CHECK (bit (t12.sounding, 7) && bit (tTail.sounding, 7) && ! bit (tDone.sounding, 7));   // (a release tail is the instrument sounding; then it stops)
    CHECK (at (p.sampleClock() + 100000).valid);                               // (a clock not rendered yet: the newest heard)
    // the keys (stopped): triggered and sounding
    p.stop();
    for (int k = 0; k < 4; ++k) p.render (L.data(), R.data(), 480);
    p.jamNoteOn (25, 0);
    for (int k = 0; k < 4; ++k) p.render (L.data(), R.data(), 480);
    const auto ak = at (p.sampleClock() - 100);
    std::printf ("  keys (stopped): 01 trig %d snd %d\n", bit (ak.triggered, 0), bit (ak.sounding, 0));
    CHECK (bit (ak.triggered, 0) && bit (ak.sounding, 0));
    p.jamAllOff();
    // read while it renders (the display's thread against the audio thread): run under TSan / ASan too
    {
        p.playSong (0, 0);
        std::atomic<bool> done { false };
        std::thread audio ([&] { std::vector<float> l (480), r (480); for (int k = 0; k < 3000; ++k) p.render (l.data(), r.data(), 480); done = true; });
        long reads = 0, valid = 0;
        while (! done.load()) { const auto a = p.activityAt (p.sampleClock(), 2400); ++reads; valid += a.valid ? 1 : 0; }
        audio.join();
        std::printf ("  concurrent: %ld reads while 3000 chunks rendered, %ld answered\n", reads, valid);
        CHECK (reads > 0 && valid > 0);
    }
    if (plant) std::printf ("  (PLANTED: SOUNDING from the note-ons - the volume-0 and muted checks above must fail)\n");
}

// (Production Workflow PW05, PW CP2 review s5) the isolated routing prototype (Source/engine/RoutingGraph.h): one destination per
// channel, groups, sends pre / post, loops refused, delay compensation at every summing point, the compiled graph's lifetime across
// threads (PRV_ONLY=routing; run under ASan / TSan for the lifetime part)
// (CP7 review, mixer stages 3-5) a song with no routing plays bit-identically: a mixer-heavy render (EQ, inserts on tracks, pre / post
// sends, returns with effects, a master effect, duck, pan, volume) hashed with the mixer BEFORE the routing work (commit 324e54b, Linux
// x86-64 GCC - judged only there, NOT JUDGED elsewhere, NEW-052); on every machine: the same song with groups set up but no track
// routed to them renders identically to it (PRV_ONLY=routinglegacy)
static std::unique_ptr<Song> mixerLegacySong()
{
    auto s = std::make_unique<Song> (makeSong());
    auto& m = s->mixer;
    m.ch[0].eq.band[1].used = true; m.ch[0].eq.band[1].on = true; m.ch[0].eq.band[1].gain = 6.0f;
    initFxSlot (m.ch[0].inserts[0], FxType::Filter); m.ch[0].inserts[0].p[0] = 0.4f;
    initFxSlot (m.ch[1].inserts[1], FxType::Drive);
    initFxSlot (m.ch[4].inserts[0], FxType::Chorus);
    m.ch[0].send[0] = 0.5f; m.ch[1].send[1] = 0.4f; m.ch[1].sendPre[1] = true; m.ch[4].send[0] = 0.3f;
    m.ch[0].volumeDb = -3.0f; m.ch[1].volumeDb = -6.0f; m.ch[4].volumeDb = 2.0f;
    initFxSlot (m.ret[0].inserts[0], FxType::Reverb);
    initFxSlot (m.ret[1].inserts[0], FxType::Delay);
    m.ret[1].pan = 90;
    initFxSlot (m.master.inserts[0], FxType::Compressor);
    m.master.volumeDb = -1.5f;
    m.duck.from = 1u << 1; m.duck.to = 1u << 0; m.duck.depth = 0.5f;
    return s;
}
static float dbToGainT (float db) { return std::pow (10.0f, db / 20.0f); }
static uint64_t renderMixerHash (Song& song, std::vector<float>* keep = nullptr)
{
    auto p = std::make_unique<Player>(); p->setSampleRate (48000); p->setSong (&song); p->mixer().syncEffectsNow (song.mixer); p->playBlock (0);
    std::vector<float> L (480), R (480);
    uint64_t h = 1469598103934665603ull;
    for (int i = 0; i < 300; ++i)
    {
        p->render (L.data(), R.data(), 480);
        for (int k = 0; k < 480; ++k)
            for (float v : { L[(size_t) k], R[(size_t) k] })
            {
                uint32_t b; std::memcpy (&b, &v, 4);
                for (int j = 0; j < 4; ++j) { h ^= (b >> (8 * j)) & 0xFFu; h *= 1099511628211ull; }
                if (keep) keep->push_back (v);
            }
    }
    return h;
}
static void testMixerRoutingLegacy()
{
    std::printf ("== mixer routing (CP7 review stages 3-5): a song with no routing plays bit-identically; groups, nesting, mute, sends, loops\n");
    auto s = mixerLegacySong();
    std::vector<float> a;
    const uint64_t h = renderMixerHash (*s, &a);
    double peak = 0; for (float v : a) peak = std::max (peak, (double) std::abs (v));
    CHECK (peak > 0.01);
    constexpr uint64_t kBefore = 0x3c4c1b36663f5659ull;   // (written 21 Dec 2026 with the mixer at commit 324e54b - before the routing work; Linux x86-64 GCC)
    if (kFxHashesWrittenHere) CHECK (h == kBefore);   // (bit-identical to the mixer before the routing work)
    else std::printf ("  NOT JUDGED  the mixer render against the one before the routing work: its hash was written on Linux x86-64 (GCC)\n");
    std::printf ("  render hash %016llx (before: %016llx), peak %.3f\n", (unsigned long long) h, (unsigned long long) kBefore, peak);

    // on every machine: groups set up (names, levels, sends, nesting) but no track routed - identical (they stay silent)
    auto unrouted = mixerLegacySong();
    for (int g = 0; g < kGroups; ++g) { unrouted->mixer.group[g].name = "G" + std::to_string (g + 1); unrouted->mixer.group[g].volumeDb = -4.0f; unrouted->mixer.group[g].send[0] = 0.5f; }
    CHECK (mixroute::setGroupDest (unrouted->mixer, 1, 1));
    CHECK (renderMixerHash (*unrouted) == h && unrouted->mixer.routingUsed() && ! unrouted->mixer.routed());

    // routed: within float rounding of the same sound made without groups
    auto maxDiff = [] (const std::vector<float>& x, const std::vector<float>& y) { double d = x.size() == y.size() ? 0.0 : 1e9; for (size_t i = 0; i < x.size() && i < y.size(); ++i) d = std::max (d, (double) std::abs (x[i] - y[i])); return d; };
    auto renderOf = [] (Song& song) { std::vector<float> v; renderMixerHash (song, &v); return v; };
    // a) track 1 -> group 1 (0 dB, centre) -> master: the same as straight to the master
    auto r1 = mixerLegacySong(); CHECK (mixroute::setTrackDest (r1->mixer, 0, 1));
    const double dUnity = maxDiff (renderOf (*r1), a);
    CHECK (dUnity < 1e-5);
    // b) group 1 at -6 dB = track 1's fader 6 dB lower (its sends are its own, taken before the group - so they are moved back up
    //    by the same 6 dB on the reference: a post-fader send follows the track's fader)
    auto r2 = mixerLegacySong(); CHECK (mixroute::setTrackDest (r2->mixer, 0, 1)); r2->mixer.group[0].volumeDb = -6.0f;
    auto ref2 = mixerLegacySong(); ref2->mixer.ch[0].volumeDb -= 6.0f; ref2->mixer.ch[0].send[0] *= dbToGainT (6.0f);
    const double dGain = maxDiff (renderOf (*r2), renderOf (*ref2));
    CHECK (dGain < 1e-4);
    // c) nested: track 1 -> group 2 -> group 1 -> master, each -6 dB = -12 dB on track 1
    auto r3 = mixerLegacySong(); CHECK (mixroute::setTrackDest (r3->mixer, 0, 2)); CHECK (mixroute::setGroupDest (r3->mixer, 1, 1));
    r3->mixer.group[0].volumeDb = -6.0f; r3->mixer.group[1].volumeDb = -6.0f;
    auto ref3 = mixerLegacySong(); ref3->mixer.ch[0].volumeDb -= 12.0f; ref3->mixer.ch[0].send[0] *= dbToGainT (12.0f);
    const double dNest = maxDiff (renderOf (*r3), renderOf (*ref3));
    CHECK (dNest < 1e-4);
    // d) a muted group silences what goes through it (the tracks' own sends stay theirs)
    auto r4 = mixerLegacySong(); CHECK (mixroute::setTrackDest (r4->mixer, 0, 1)); r4->mixer.group[0].mute = true;
    auto ref4 = mixerLegacySong(); ref4->mixer.ch[0].volumeDb = -60.0f; ref4->mixer.ch[0].sendPre[0] = true; ref4->mixer.ch[0].send[0] *= dbToGainT (-3.0f);
    const double dMute = maxDiff (renderOf (*r4), renderOf (*ref4));
    CHECK (dMute < 1e-4);
    // e) a group's post-fader send = its tracks sending the same amount (track 1's own send off on both)
    auto r5 = mixerLegacySong(); r5->mixer.ch[0].send[0] = 0.0f; CHECK (mixroute::setTrackDest (r5->mixer, 0, 1)); r5->mixer.group[0].send[0] = 0.5f;
    auto ref5 = mixerLegacySong(); ref5->mixer.ch[0].send[0] = 0.5f;
    const double dSend = maxDiff (renderOf (*r5), renderOf (*ref5));
    CHECK (dSend < 1e-4);
    // control: a group at -6 dB is NOT the same as straight to the master (the comparison sees a level change)
    const double dControl = maxDiff (renderOf (*r2), a);
    CHECK (dControl > 1e-3);
    // loops refused with the reason; a damaged one is caught by valid()
    auto lp = mixerLegacySong(); std::string why;
    CHECK (mixroute::setGroupDest (lp->mixer, 0, 2) && ! mixroute::setGroupDest (lp->mixer, 1, 1, &why) && why.find ("BACK INTO ITSELF") != std::string::npos);
    CHECK (! mixroute::setGroupDest (lp->mixer, 2, 3, &why) && why.find ("ITSELF") != std::string::npos);
    CHECK (! mixroute::setTrackDest (lp->mixer, 0, 9, &why));
    lp->mixer.group[1].dest = 1;   // (forced past the setter: a damaged song)
    CHECK (! mixroute::valid (lp->mixer, &why));
    int ord[kGroups]; const int nOrd = mixroute::order (r3->mixer, ord);
    CHECK (nOrd == kGroups && ord[0] == 1);
    std::printf ("  groups set up, none routed: identical; routed (Linux float rounding): unity %.2g, -6 dB %.2g, nested %.2g, muted %.2g, group send %.2g "
                 "(control, -6 dB vs none: %.3f); loops refused (%s)\n", dUnity, dGain, dNest, dMute, dSend, dControl, why.c_str());
}

static void testRoutingPrototype()
{
    using namespace prv::routing;
    std::printf ("\n== PW05 routing prototype (isolated: nothing in the app uses it)\n");
    Graph g;
    std::string why;
    auto orderOk = [] (const Graph& gr, const Compiled& c)
    {
        std::array<int, kNodes> at {};
        for (int i = 0; i < kNodes; ++i) at[(size_t) c.order[(size_t) i]] = i;
        bool ok = true;
        for (int n = 0; n < kNodes; ++n) gr.forEachEdge (n, [&] (int to, int) { ok = ok && at[(size_t) n] < at[(size_t) to]; });
        return ok;
    };
    // the default: every channel straight to the master, nothing late
    auto c0 = g.compile (1);
    CHECK (orderOk (g, c0) && c0.total == 0 && c0.order[kNodes - 1] == kMaster);
    // one destination: a track to group 1, group 1 to group 2, group 2 to the master
    CHECK (g.setDestination (0, kGroupBase + 0) && g.setDestination (kGroupBase + 0, kGroupBase + 1));
    CHECK (! g.setDestination (kGroupBase + 1, kGroupBase + 0, &why) && why.find ("BACK INTO ITSELF") != std::string::npos);   // (a loop)
    CHECK (! g.setDestination (kGroupBase + 2, kGroupBase + 2, &why));                                                   // (itself)
    CHECK (! g.setDestination (kMaster, kGroupBase + 0) && ! g.setDestination (1, 3));                                   // (master; a track)
    CHECK (g.node (kGroupBase + 1).dest == kMaster);                                                                     // (refused: unchanged)
    // sends: pre / post per send; a loop through a return refused (group 3 -> return 1 -> group 3)
    CHECK (g.setSend (1, 0, true, true, 0.5f) && g.node (1).send[0].pre && g.setSend (2, 1, true, false, 0.7f) && ! g.node (2).send[1].pre);
    CHECK (g.setDestination (kReturnBase + 0, kGroupBase + 3));
    CHECK (! g.setSend (kGroupBase + 3, 0, true, false, 0.5f, &why));
    CHECK (! g.hasCycle());
    // delay compensation: track 1 (100) -> group 1 (50) -> group 2 -> master; track 3 (0) -> master; return 2 (300) from track 3's send
    Graph p;
    p.setLatency (0, 100); p.setDestination (0, kGroupBase + 0);
    p.setLatency (kGroupBase + 0, 50); p.setDestination (kGroupBase + 0, kGroupBase + 1);
    p.setSend (2, 1, true, false, 1.0f); p.setLatency (kReturnBase + 1, 300);
    const auto c = p.compile (2);
    std::printf ("  arrivals: track 1 %d, group 1 %d, group 2 %d, return 2 %d, master %d; delays: track 3 -> master %d, group 2 -> master %d, track 3 -> return 2 %d\n",
                 c.arrival[0], c.arrival[kGroupBase], c.arrival[kGroupBase + 1], c.arrival[kReturnBase + 1], c.total, c.destDelay[2], c.destDelay[kGroupBase + 1], c.sendDelay[2][1]);
    CHECK (orderOk (p, c));
    CHECK (c.arrival[0] == 100 && c.arrival[kGroupBase] == 150 && c.arrival[kGroupBase + 1] == 150 && c.arrival[kReturnBase + 1] == 300 && c.total == 300);
    CHECK (c.destDelay[2] == 300 && c.destDelay[kGroupBase + 1] == 150 && c.destDelay[kReturnBase + 1] == 0 && c.sendDelay[2][1] == 0);
    // every input of every summing point lines up: arrival + edge delay is the same for all of a node's inputs
    bool aligned = true;
    for (int to = 0; to < kNodes; ++to)
    {
        int want = -1;
        for (int n = 0; n < kNodes; ++n)
            p.forEachEdge (n, [&] (int t2, int s) { if (t2 != to) return; const int at = c.arrival[(size_t) n] + (s < 0 ? c.destDelay[(size_t) n] : c.sendDelay[(size_t) n][(size_t) s]);
                                                      if (want < 0) want = at; else aligned = aligned && at == want; });
    }
    CHECK (aligned);
    // the compiled graph across threads: the audio thread reads the newest while the message thread publishes and frees old ones
    Publisher pub;
    std::atomic<bool> stopFlag { false };
    std::atomic<long> reads { 0 };
    std::thread audio ([&]
    {
        long sum = 0;
        while (! stopFlag.load())
        {
            if (const auto* cc = pub.acquire()) { for (int i = 0; i < kNodes; ++i) sum += cc->order[(size_t) i] + cc->arrival[(size_t) i]; reads.fetch_add (1); }
            pub.release();
        }
        if (sum == 42) std::printf (" ");
    });
    const bool plantUaf = std::getenv ("PRV_PLANT_ROUTING") != nullptr && std::string (std::getenv ("PRV_PLANT_ROUTING")) == "uaf";
    for (uint64_t v = 1; v <= 20000; ++v)
    {
        auto cg = std::make_unique<Compiled> (p.compile (v)); pub.publish (std::move (cg));
        if (plantUaf) pub.collectIgnoringAcknowledgement();   // (planted control: ASan must see the audio thread read a freed graph)
    }
    stopFlag.store (true); audio.join();
    pub.collect();
    std::printf ("  20000 graphs published while the audio thread read %ld times; %zu still kept\n", reads.load(), pub.keptCount());
    CHECK (pub.keptCount() >= 1 && pub.keptCount() < 20000);
    // (PW CP3 review s4) lifecycle: published while stopped / with the device gone (no block running, no acknowledgement): only the
    // newest kept; versions only rise; a restart takes the newest; nothing freed while a block holds it
    Publisher quiet;
    for (uint64_t v = 1; v <= 5000; ++v) quiet.publish (std::make_unique<Compiled> (p.compile (v)));
    CHECK (quiet.keptCount() == 1 && quiet.newestVersion() == 5000);                     // (bounded with no audio thread)
    CHECK (! quiet.publish (std::make_unique<Compiled> (p.compile (4999))) && ! quiet.publish (std::make_unique<Compiled> (p.compile (5000))));
    const auto* held = quiet.acquire();                                                   // (a block starts: the device back)
    for (uint64_t v = 5001; v <= 5100; ++v) quiet.publish (std::make_unique<Compiled> (p.compile (v)));
    CHECK (held != nullptr && held->version == 5000 && quiet.keptCount() == 101);          // (the held one and the newer, while it runs)
    quiet.release();
    quiet.collect();
    CHECK (quiet.keptCount() == 1);                                                       // (block over: back to the newest)
    const auto* again = quiet.acquire(); quiet.release();
    CHECK (again != nullptr && again->version == 5100);
}

// (Production Workflow item 55, VDC - PW CP2 review s2) the heard position: every row's first sample on the sample clock; stop, seek,
// loop, a tempo change, the history wrapping, a start not heard yet (PRV_ONLY=vdc)
static void testVisualDelayCompensation()
{
    std::printf ("\n== item 55: the heard position (rows stamped on the sample clock)\n");
    auto sHeap = std::make_unique<Song>(); Song& s = *sHeap;
    s.tempo = 125; s.speed = 6; s.numTracks = 4;
    s.blocks.assign (2, Block {}); s.blocks[0].lines = 64; s.blocks[1].lines = 16;
    s.blocks[0].at (32, 1) = Cell { 0, 0, 0xF, 0xFA };   // tempo 125 -> 250 at line 32
    s.sequence = { 0, 1 };
    auto pHeap = std::make_unique<Player>(); Player& p = *pHeap; p.setSampleRate (48000); p.setSong (&s);
    std::vector<float> L (480), R (480);
    CHECK (! p.shownAt (0).valid);                        // (nothing played: nothing to show)
    // the rows' clocks: every row's first sample, read back on the clock it was stamped at
    struct Row { int64_t clock; int block, line; };
    std::vector<Row> rows;
    p.playSong (0, 0);
    for (int k = 0; k < 400; ++k)
    {
        p.render (L.data(), R.data(), 480);
        const int64_t end = p.sampleClock();
        // the newest stamps of this block, found by asking for the row heard at each sample of it
        for (int64_t c = end - 480; c < end; ++c)
        {
            const auto a = p.shownAt (c);
            if (a.valid && (rows.empty() || a.clock != rows.back().clock)) rows.push_back ({ a.clock, a.block, a.line });
        }
    }
    // at 125 BPM speed 6, 48 kHz: a row is 6 x 960 = 5,760 samples; from line 32 at 250 BPM: 2,880
    bool spacing = rows.size() > 30, order = true;
    for (size_t i = 1; i < rows.size() && i < 64; ++i)
    {
        const int64_t d = rows[i].clock - rows[i - 1].clock;
        const int64_t want = rows[i - 1].line < 32 && rows[i - 1].block == 0 ? 5760 : 2880;
        spacing = spacing && std::llabs (d - want) <= 1;
        order = order && (rows[i].line == rows[i - 1].line + 1 || (rows[i].line == 0 && rows[i].block != rows[i - 1].block));
    }
    std::printf ("  %d rows read back; first at clock %lld (line %d)\n", (int) rows.size(), rows.empty() ? -1LL : (long long) rows[0].clock, rows.empty() ? -1 : rows[0].line);
    CHECK (! rows.empty() && rows[0].clock == 0 && rows[0].line == 0);   // (the first row: the first sample rendered)
    CHECK (spacing);                                     // (each row where its first sample is; the tempo change moves the spacing)
    CHECK (order);                                       // (line after line, the next block from 0)
    // a row boundary: one sample before it, the row before
    if (rows.size() > 5)
    {
        CHECK (p.shownAt (rows[5].clock).line == rows[5].line);
        CHECK (p.shownAt (rows[5].clock - 1).line == rows[4].line);
    }
    // stop: heard until the stop's clock, then stopped
    const int64_t stopAt = p.sampleClock();
    p.stop();
    p.render (L.data(), R.data(), 480);
    CHECK (! p.shownAt (stopAt).playing);
    CHECK (p.shownAt (stopAt - 1).playing);
    // a start not heard yet (the delay compensation still holding it): its first row, not the stop
    const int64_t before = p.sampleClock();
    p.playSong (0, 40);                                  // (a seek: from line 40)
    p.render (L.data(), R.data(), 480);
    const auto early = p.shownAt (before - 100);         // (before the start's first sample: stopped, a start waiting - its row shown)
    const auto start = p.shownAt (before + 10);
    CHECK (start.valid && start.playing && start.line == 40 && start.clock == before);
    CHECK (early.valid && early.playing && early.line == 40);
    // a block that loops: line 0 again where it starts again
    p.stop(); p.playBlock (1, 0);
    for (int k = 0; k < 400; ++k) p.render (L.data(), R.data(), 480);
    int wraps = 0, last = -1;
    for (int64_t c = p.sampleClock() - 400 * 480; c < p.sampleClock(); c += 480) { const int l = p.shownAt (c).line; if (last >= 0 && l < last) ++wraps; last = l; }
    std::printf ("  a 16-line block looped %d times in the last 400 blocks\n", wraps);
    CHECK (wraps >= 2);
    // the history wrapping: more than kPosRing rows (speed 1, 255 BPM: a row each 470 samples)
    s.speed = 1; s.tempo = 255;
    p.stop(); p.playBlock (0, 0);
    const uint64_t n0 = p.positionStamps();
    std::vector<float> L2 (4800), R2 (4800);
    while (p.positionStamps() - n0 < (uint64_t) Player::kPosRing + 500) p.render (L2.data(), R2.data(), 4800);
    const int64_t end = p.sampleClock();
    const auto now = p.shownAt (end), old = p.shownAt (end - 48000);   // (a second ago: far inside the history)
    const auto ancient = p.shownAt (0);                // (before the history: the oldest row still kept, never a torn one)
    std::printf ("  %llu rows stamped; now line %d, a second ago line %d (clock %lld), the oldest kept at clock %lld\n",
                 (unsigned long long) p.positionStamps(), now.line, old.line, (long long) old.clock, (long long) ancient.clock);
    CHECK (now.valid && old.valid && ancient.valid && old.clock <= end - 48000 && end - 48000 - old.clock < 480 && ancient.clock > 0);
}

// (Production Workflow item 17, PB-011; CP1 review: "no active-voice lifetime, memory or audio-thread safety regressions") a sample
// replaced while voices play it - a track note and a key - long by short, mono by stereo and back, a looped one, a sliced one with
// slice keys, every playback model; the old sample's data freed straight after the swap, as the app frees it after the lock. Run it
// under ASan / UBSan (PRV_ONLY=samplereplace): a voice that kept a pointer into the old data reads freed memory
static void testSampleReplaceWhilePlaying()
{
    std::printf ("\n== item 17: a sample replaced while it plays (voices, keys, loops, slices, mono / stereo)\n");
    auto mk = [] (int n, bool stereo, int seed)
    {
        Instrument in; in.name = "REPL"; in.volume = 64; in.rate = 22050; in.data.resize ((size_t) n);
        uint32_t r = (uint32_t) seed;
        for (int i = 0; i < n; ++i) { r = r * 1664525u + 1013904223u; in.data[(size_t) i] = (int16_t) ((int) (r >> 18) - 8192); }
        if (stereo) { in.dataR = in.data; for (auto& v : in.dataR) v = (int16_t) (v / 2); }
        return in;
    };
    struct Case { const char* name; int oldN; bool oldStereo; int newN; bool newStereo; bool loop; bool sliced; };
    const Case cases[] = { { "long mono by short mono", 60000, false, 300, false, false, false },
                           { "long mono by short stereo", 60000, false, 300, true, false, false },
                           { "long stereo by short mono", 60000, true, 300, false, false, false },
                           { "looped by short (the loop cleared)", 60000, false, 200, false, true, false },
                           { "sliced, slice keys, by short", 60000, false, 400, true, false, true },
                           { "short by long", 400, true, 60000, false, true, false } };
    const PaulaOptions::Model models[] = { PaulaOptions::Model::A500, PaulaOptions::Model::Clean, PaulaOptions::Model::S1000 };
    int runs = 0;
    for (const auto& c : cases)
        for (auto model : models)
        {
            auto sHeap = std::make_unique<Song>(); Song& s = *sHeap;
            s.tempo = 125; s.speed = 6; s.numTracks = 4;
            s.instruments[0] = mk (c.oldN, c.oldStereo, 7);
            auto& a = s.instruments[0];
            if (c.loop) { a.loopStart = 1000 % std::max (1, c.oldN / 2); a.loopLength = std::max (2, c.oldN / 2); }
            if (c.sliced) { a.slices = { 0, 15000, 30000, 45000 }; a.sliceKeys = true; }
            a.playStart = c.oldN > 2000 ? 1000 : 0; a.playEnd = c.oldN > 2000 ? c.oldN - 1000 : 0;
            s.blocks.assign (1, Block {}); s.blocks[0].lines = 64;
            for (int l = 0; l < 64; l += 16) for (int t = 0; t < 3; ++t) s.blocks[0].at (l + t, t) = Cell { (uint8_t) (25 + t), 1, 0, 0 };
            s.sequence = { 0 };
            auto pHeap = std::make_unique<Player>(); Player& p = *pHeap; p.setSampleRate (48000); p.setSong (&s); p.options.model = model;
            p.playSong (0, 0);
            std::vector<float> L (256), R (256);
            bool finite = true;
            for (int k = 0; k < 40; ++k) { p.render (L.data(), R.data(), 256); for (int i = 0; i < 256; ++i) finite &= std::isfinite (L[(size_t) i]) && std::isfinite (R[(size_t) i]); }
            p.jamNoteOn (c.sliced ? 27 : 37, 0);   // (a key on it too: a slice key on the sliced one)
            for (int k = 0; k < 4; ++k) p.render (L.data(), R.data(), 256);
            {
                // the app: jamAllOff and the swap under the lock, the old data freed after it - here straight away
                auto incoming = std::make_unique<Instrument> (mk (c.newN, c.newStereo, 11));
                if (c.newN > 2000) { incoming->loopStart = 500; incoming->loopLength = 1500; }
                p.jamAllOff();
                const int16_t* oldData = s.instruments[0].data.data();
                loadSampleInto (s.instruments[0], *incoming);
                incoming.reset();   // (the old sample's buffers: gone)
                // (planted control, PRV_PLANT_SAMPLEREPLACE=uaf: read the old sample after it is freed - what a voice that kept a
                // pointer into it would do; ASan must report a heap-use-after-free here, or this check can't see the bug it's for)
                if (const char* pl = std::getenv ("PRV_PLANT_SAMPLEREPLACE"); pl != nullptr && std::string (pl) == "uaf" && oldData != nullptr)
                    std::printf ("  planted read: %d\n", (int) *(volatile const int16_t*) oldData);
            }
            const auto& b = s.instruments[0];
            const bool kept = b.name == "REPL" && b.slices.empty() && b.playStart == 0 && b.playEnd == 0 && (int) b.data.size() == c.newN
                              && b.isStereo() == c.newStereo && (c.newN > 2000 ? b.loopStart == 500 : b.loopLength <= 2 || ! b.isLooped());
            for (int k = 0; k < 400; ++k)
            {
                if (k == 50) p.jamNoteOn (37, 0);
                p.render (L.data(), R.data(), 256);
                for (int i = 0; i < 256; ++i) finite &= std::isfinite (L[(size_t) i]) && std::isfinite (R[(size_t) i]);
            }
            if (! (finite && kept)) std::printf ("  item 17: %s (model %d): finite %d, settings %d\n", c.name, (int) model, (int) finite, (int) kept);
            CHECK (finite && kept);   // (plays on, finite; the new sample's own loop; START / END and slices cleared)
            ++runs;
        }
    std::printf ("  %d replacements while playing\n", runs);
}

static void testSampleBoundaries()
{
    std::printf ("\n== reliability: sample playback boundaries, every playback model\n");
    struct Model { const char* name; PaulaOptions o; };
    std::vector<Model> models;
    auto add = [&] (const char* n, PaulaOptions::Model m, bool zoh = true, bool eight = true)
    { PaulaOptions o; o.model = m; o.zeroOrderHold = zoh; o.eightBit = eight; models.push_back ({ n, o }); };
    add ("A500", PaulaOptions::Model::A500); add ("A1200", PaulaOptions::Model::A1200); add ("A4000", PaulaOptions::Model::A4000);
    add ("CLEAN stepped", PaulaOptions::Model::Clean); add ("CLEAN interp", PaulaOptions::Model::Clean, false, false);
    add ("S950", PaulaOptions::Model::S950); add ("S1000", PaulaOptions::Model::S1000);

    auto squareData = [] (int n, int period) { std::vector<int16_t> d ((size_t) n); for (int i = 0; i < n; ++i) d[(size_t) i] = (int16_t) ((i % period) < period / 2 ? 20000 : -20000); return d; };
    const uint8_t U = cmdLetter ('U'), S = cmdLetter ('S');
    enum class Want { Silent, SoundsThenSilent, Sustains, Finite };
    struct Case { const char* name; Instrument in; Cell cell; Want want; };
    std::vector<Case> cases;
    auto inst = [] (std::vector<int16_t> d) { Instrument in; in.name = "EDGE"; in.volume = 64; in.data = std::move (d); return in; };
    {   Instrument in = inst ({}); in.loopStart = 0; in.loopLength = 8; in.playStart = 5; in.playEnd = 9;
        cases.push_back ({ "empty sample (loop / START / END set)", in, Cell { 37, 1, 0, 0 }, Want::Silent });
        cases.push_back ({ "empty sample, 9xx + Uxx", in, Cell { 37, 1, 0x9, 0x10, U, 0x01 }, Want::Silent });
        cases.push_back ({ "empty sample, Sxx", in, Cell { 37, 1, S, 0x0F }, Want::Silent }); }
    cases.push_back ({ "one frame", inst ({ 20000 }), Cell { 37, 1, 0, 0 }, Want::SoundsThenSilent });
    cases.push_back ({ "one frame, reversed", inst ({ 20000 }), Cell { 37, 1, U, 0x01 }, Want::SoundsThenSilent });
    cases.push_back ({ "one frame, 9x01 (past the end)", inst ({ 20000 }), Cell { 37, 1, 0x9, 0x01 }, Want::Silent });
    cases.push_back ({ "one frame, S0F", inst ({ 20000 }), Cell { 37, 1, S, 0x0F }, Want::Finite });
    {   Instrument in = inst ({ 20000 }); in.loopStart = 0; in.loopLength = 1;   // (shorter than a loop can be: plays once)
        cases.push_back ({ "one frame, loop of 1", in, Cell { 37, 1, 0, 0 }, Want::SoundsThenSilent }); }
    {   // (NEW-024, recorded, not changed - heritage playback: a loop of exactly 4 frames ending at END is a loop for the
        //  instrument (isLooped) but the voice takes it as one only when it starts more than 4 frames before END, so it
        //  plays once. Observed here as it is today; a 5-frame loop there sustains.)
        Instrument in = inst (squareData (1000, 4)); in.loopStart = 996; in.loopLength = 4;
        cases.push_back ({ "4-frame loop ending at END (NEW-024: plays once today)", in, Cell { 37, 1, 0, 0 }, Want::SoundsThenSilent });
        cases.push_back ({ "4-frame loop ending at END, reversed (NEW-024)", in, Cell { 37, 1, U, 0x01 }, Want::SoundsThenSilent });
        in.loopStart = 995; in.loopLength = 5;
        cases.push_back ({ "5-frame loop ending at END", in, Cell { 37, 1, 0, 0 }, Want::Sustains });
        in.loopStart = 996; in.loopLength = 4; in.playEnd = 1000 - 1;   // (and one frame of END cut off it: not a loop)
        cases.push_back ({ "4-frame loop cut by END", in, Cell { 37, 1, 0, 0 }, Want::SoundsThenSilent }); }
    {   Instrument in = inst (squareData (1000, 4)); in.loopStart = 992; in.loopLength = 8;
        cases.push_back ({ "8-frame loop at the very end", in, Cell { 37, 1, 0, 0 }, Want::Sustains });
        cases.push_back ({ "8-frame loop at the end, reversed", in, Cell { 37, 1, U, 0x01 }, Want::Sustains });
        cases.push_back ({ "8-frame loop at the end, highest note", in, Cell { kNoteMax, 1, 0, 0 }, Want::Sustains });
        in.pingPong = true;
        cases.push_back ({ "8-frame ping-pong loop at the end", in, Cell { 37, 1, 0, 0 }, Want::Sustains });
        cases.push_back ({ "8-frame ping-pong loop at the end, reversed", in, Cell { 37, 1, U, 0x01 }, Want::Sustains }); }
    {   Instrument in = inst (squareData (1000, 8)); in.loopStart = 0; in.loopLength = 1000;
        cases.push_back ({ "loop of the whole sample", in, Cell { 37, 1, 0, 0 }, Want::Sustains });
        in.pingPong = true;
        cases.push_back ({ "ping-pong loop of the whole sample", in, Cell { 37, 1, 0, 0 }, Want::Sustains }); }
    {   Instrument in = inst (squareData (1000, 8)); in.loopStart = 990; in.loopLength = 20;   // (past the end: not a loop)
        cases.push_back ({ "loop past the end of the data", in, Cell { 37, 1, 0, 0 }, Want::SoundsThenSilent }); }
    {   Instrument in = inst (squareData (257, 8)); in.data[256] = 20000;
        cases.push_back ({ "9x01 onto the last frame", in, Cell { 37, 1, 0x9, 0x01 }, Want::SoundsThenSilent });
        cases.push_back ({ "9x02 past the end (one-shot)", in, Cell { 37, 1, 0x9, 0x02 }, Want::Silent });
        cases.push_back ({ "9xFF past the end (one-shot)", in, Cell { 37, 1, 0x9, 0xFF }, Want::Silent });
        cases.push_back ({ "9x02 past the end, reversed", in, Cell { 37, 1, 0x9, 0x02, U, 0x01 }, Want::Silent });
        cases.push_back ({ "9x01 onto the last frame, reversed", in, Cell { 37, 1, 0x9, 0x01, U, 0x01 }, Want::SoundsThenSilent }); }
    {   Instrument in = inst (squareData (300, 8)); in.loopStart = 100; in.loopLength = 200;
        cases.push_back ({ "9xFF past the end of a looped sample (into the loop)", in, Cell { 37, 1, 0x9, 0xFF }, Want::Sustains });
        cases.push_back ({ "9xFF past the end of a looped sample, reversed", in, Cell { 37, 1, 0x9, 0xFF, U, 0x01 }, Want::Sustains }); }
    {   Instrument in = inst (squareData (1000, 8)); in.playStart = 999;
        cases.push_back ({ "START on the last frame", in, Cell { 37, 1, 0, 0 }, Want::SoundsThenSilent });
        cases.push_back ({ "START on the last frame, reversed", in, Cell { 37, 1, U, 0x01 }, Want::SoundsThenSilent });
        in.playStart = 5000; in.playEnd = 3;   // (START past the data, END before START)
        cases.push_back ({ "START past the data, END before START", in, Cell { 37, 1, 0, 0 }, Want::SoundsThenSilent });
        cases.push_back ({ "START past the data, END before START, reversed + 9xx", in, Cell { 37, 1, 0x9, 0x03, U, 0x01 }, Want::Finite }); }
    {   Instrument in = inst (squareData (1000, 8)); in.dataR.assign (10, 30000);   // (a right side of another length: played mono)
        cases.push_back ({ "right side shorter than the left", in, Cell { 37, 1, 0, 0 }, Want::SoundsThenSilent });
        in.loopStart = 992; in.loopLength = 8;
        cases.push_back ({ "right side shorter, looped at the end, reversed", in, Cell { 37, 1, U, 0x01 }, Want::Sustains }); }

    const int n = 48000, blk = 256;
    int bad = 0, runs = 0;
    for (const auto& c : cases)
        for (const auto& m : models)
        {
            auto sHeap = std::make_unique<Song>(); Song& s = *sHeap; s.numTracks = 4; s.instruments[0] = c.in; s.blocks[0].at (0, 0) = c.cell; s.sequence = { 0 };
            for (auto& r : s.mixer.ret) for (auto& x : r.inserts) x.type = FxType::None;
            auto p = std::make_unique<Player>();
            p->setSampleRate (48000); p->options = m.o; p->setSong (&s); p->playBlock (0);
            std::vector<float> L (blk), R (blk);
            bool finite = true; float peak = 0; double early = 0, late = 0;
            for (int a = 0; a < n; a += blk)
            {
                p->render (L.data(), R.data(), blk);
                for (int i = 0; i < blk; ++i)
                {
                    const float l = L[(size_t) i], r = R[(size_t) i];
                    finite &= std::isfinite (l) && std::isfinite (r);
                    peak = std::max ({ peak, std::abs (l), std::abs (r) });
                    const double e = (double) l * l + (double) r * r;
                    if (a + i < 4800) early += e; else if (a + i >= n - 9600) late += e;
                }
            }
            bool ok = finite && peak < 4.0f;
            switch (c.want)
            {
                case Want::Silent:           ok &= early < 1e-12 && late < 1e-12; break;
                case Want::SoundsThenSilent: ok &= early > 1e-6 && late < 1e-9; break;
                case Want::Sustains:         ok &= late > 1e-5; break;   // (the highest note on a tiny loop is mostly above the A500 / A4000 output filters: ~8e-4)
                case Want::Finite:           ok &= late < 1e-9; break;   // (whatever it plays, it ends)
            }
            ++runs;
            if (! ok)
            {
                ++bad;
                std::printf ("FAIL  %-58s %-13s finite %d, peak %.3f, energy first 0.1 s %.3g, last 0.2 s %.3g\n", c.name, m.name, (int) finite, peak, early, late);
            }
        }
    std::printf ("sample boundaries: %zu cases x %zu models = %d runs, %d outside expectation\n", cases.size(), models.size(), runs, bad);
    CHECK (bad == 0);
}

// Offline rendering doesn't depend on how it is cut into blocks: the same song through the same engine with blocks of
// 4096 (RENDER WAV), 512, 64, 1 and random sizes, and twice in fresh players - sample instruments in every command used
// here, built-in synths, built-in effects on the tracks and the master, sends, tempo changes. Observed and compared.
static void testRenderBlockSizes()
{
    std::printf ("\n== reliability: offline render - the same song cut into different blocks\n");
    auto make = []
    {
        auto sHeap = std::make_unique<Song>(); Song& s = *sHeap; s.numTracks = 6; s.tempo = 140; s.speed = 6;
        auto& a = s.instruments[0]; a.name = "SQ"; a.volume = 50; a.data.resize (4000);
        for (int i = 0; i < 4000; ++i) a.data[(size_t) i] = (int16_t) ((i % 37) < 18 ? 12000 : -12000);
        a.loopStart = 2000; a.loopLength = 2000;
        auto& b = s.instruments[1]; b.name = "NOISE"; b.volume = 40; b.data.resize (6000); b.dataR.resize (6000);
        uint32_t r = 7; for (int i = 0; i < 6000; ++i) { r = r * 1664525u + 1013904223u; b.data[(size_t) i] = (int16_t) ((int) (r >> 18) - 8192); b.dataR[(size_t) i] = (int16_t) (b.data[(size_t) i] / 2); }
        makeBuiltin (s.instruments[2], "SYN:SUB"); makeBuiltin (s.instruments[3], "SYN:REESE"); makeBuiltin (s.instruments[4], "SYN:CRAFTY");
        s.blocks.assign (2, Block {});
        for (int k = 0; k < 2; ++k)
        {
            auto& bl = s.blocks[(size_t) k]; bl.lines = 32;
            for (int l = 0; l < 32; l += 4) bl.at (l, 0) = Cell { (uint8_t) (25 + l % 12), 1, 0, 0 };
            bl.at (2, 1) = Cell { 37, 2, 0x9, 0x08 }; bl.at (10, 1) = Cell { 37, 2, cmdLetter ('U'), 0x01 }; bl.at (18, 1) = Cell { 37, 2, 0xE, 0x93 };
            bl.at (0, 2) = Cell { 25, 3, 0, 0 }; bl.at (12, 2) = Cell { kNoteOff, 0, 0, 0 };
            bl.at (16, 3) = Cell { 37, 4, 0, 0 }; bl.at (28, 3) = Cell { kNoteOff, 0, 0, 0 };
            bl.at (4, 4) = Cell { 49, 5, 0, 0 }; bl.at (20, 4) = Cell { 52, 5, 0, 0 };
            bl.at (8, 5) = Cell { 0, 0, 0x4, 0x46 };
            bl.at (24, 5) = Cell { 0, 0, 0xF, k == 0 ? (uint8_t) 0xA0 : (uint8_t) 0x8C };   // (tempo changes)
        }
        s.sequence = { 0, 1, 0 };
        int fx = 1;
        for (int t = 0; t < 6; ++t)
        {
            s.mixer.ch[t].send[0] = 0.2f;
            auto type = (FxType) fx;
            while (! isBuiltinFx (type)) type = (FxType) (++fx < (int) FxType::Count ? fx : (fx = 1));
            auto& sl = s.mixer.ch[t].inserts[0]; sl.type = type;
            for (int q = 0; q < kFxParams; ++q) sl.p[q] = 0.2f + 0.05f * (float) ((q + t) % 8);
            fx = fx + 3 < (int) FxType::Count ? fx + 3 : 1;
        }
        return s;
    };
    const auto songHeap = std::make_unique<const Song> (make()); const Song& song = *songHeap;
    auto render = [&] (std::function<int (int)> nextBlock, const PaulaOptions& o)
    {
        auto p = std::make_unique<Player>();
        p->options = o; p->setSampleRate (48000);
        p->synths().factory = [] (int, const Instrument& in, double sr) { return createBuiltinSynth (in, sr); };
        p->synths().syncNow (song, 48000);
        p->synths().prepare (48000, MixerEngine::kMaxBlock);
        p->setSong (&song);
        p->mixer().syncEffectsNow (song.mixer);
        std::vector<float> L (MixerEngine::kMaxBlock), R (MixerEngine::kMaxBlock);
        p->render (L.data(), R.data(), MixerEngine::kMaxBlock);   // (as renderSongToWav: once round, then play)
        p->playSong();
        const int total = 6 * 48000;
        std::vector<float> out; out.reserve ((size_t) total * 2);
        std::vector<float> bl (4096), br (4096);
        int done = 0, k = 0;
        while (done < total)
        {
            const int n = std::min (nextBlock (k++), total - done);
            p->render (bl.data(), br.data(), n);
            for (int i = 0; i < n; ++i) { out.push_back (bl[(size_t) i]); out.push_back (br[(size_t) i]); }
            done += n;
        }
        return out;
    };
    auto diff = [] (const std::vector<float>& a, const std::vector<float>& b)
    {
        double d = 0; for (size_t i = 0; i < std::min (a.size(), b.size()); ++i) d = std::max (d, (double) std::abs (a[i] - b[i]));
        return a.size() == b.size() ? d : 1e9;
    };
    struct Cfg { const char* name; PaulaOptions o; };
    std::vector<Cfg> cfgs;
    { PaulaOptions o; cfgs.push_back ({ "A500 (default)", o }); }
    { PaulaOptions o; o.model = PaulaOptions::Model::Clean; o.zeroOrderHold = false; o.eightBit = false; cfgs.push_back ({ "CLEAN interp", o }); }
    { PaulaOptions o; o.model = PaulaOptions::Model::S1000; cfgs.push_back ({ "S1000", o }); }
    for (const auto& c : cfgs)
    {
        const auto ref = render ([] (int) { return 4096; }, c.o);
        const auto again = render ([] (int) { return 4096; }, c.o);
        double e = 0; for (float v : ref) e += (double) v * v;
        uint32_t rng = 99;
        const double d512 = diff (ref, render ([] (int) { return 512; }, c.o));
        const double d64 = diff (ref, render ([] (int) { return 64; }, c.o));
        const double d1 = diff (ref, render ([] (int) { return 1; }, c.o));
        const double dr = diff (ref, render ([&] (int) { rng = rng * 1664525u + 1013904223u; return 1 + (int) ((rng >> 8) % 4096); }, c.o));
        std::printf ("%-15s energy %.1f; twice at 4096: %g; against 4096: 512 %g, 64 %g, 1 %g, random 1..4096 %g\n",
                     c.name, e, diff (ref, again), d512, d64, d1, dr);
        CHECK (e > 1.0 && diff (ref, again) == 0.0);
        CHECK (d512 == 0.0 && d64 == 0.0 && d1 == 0.0 && dr == 0.0);
    }
}

// ---- (Mac feedback MF-001) the MORPH FILTER's LFO SHAPE. SINE (0) is the LFO exactly as before - testFxLegacyTrace's MORPH hashes,
// written before the change, prove it. The other five: they play, stay finite and bounded, differ from SINE and from each other,
// repeat exactly after a reset (S&H's sequence too), keep the LFO's phase across a change of shape (the planted control: a render
// in another shape stays far apart), follow SYNC, and the stepped ones pass their 1 ms corner (their output's largest step is
// measured against SINE's at the same settings)
static void testMorphLfoShapes()
{
    std::printf ("== (Mac feedback MF-001) MORPH FILTER: LFO SHAPE\n");
    const double sr = 48000.0;
    const int block = 256, total = (int) (sr * 0.5);
    // render: `shapeAt` gives the shape for each block; out: the left channel
    auto render = [&] (std::function<int (int blk)> shapeAt, std::vector<float>& out, bool sync = false)
    {
        auto fx = makeEffect (FxType::Morph);
        fx->prepare (sr);
        FxSlot slot; initFxSlot (slot, FxType::Morph);
        float p[kFxParams];
        std::copy (slot.p, slot.p + kFxParams, p);
        p[1] = 0.5f; p[4] = 0.72f; p[6] = 0.8f; p[7] = 0.5f;   // (MORPH in the middle, a quick LFO, deep; no envelope)
        if (sync) { p[5] = 1.0f; p[4] = 0.5f; } else p[5] = 0.0f;
        std::vector<float> L ((size_t) block), R ((size_t) block);
        uint32_t rng = 12345u;
        uint64_t h = 1469598103934665603ull;
        out.clear();
        for (int done = 0, blk = 0; done < total; done += block, ++blk)
        {
            p[kMorphLfoShape] = (float) shapeAt (blk) / (float) (kMorphLfoShapes - 1);
            for (int i = 0; i < block; ++i)
            {
                rng = rng * 1664525u + 1013904223u;
                const float noise = ((float) (rng >> 8) / 16777216.0f - 0.5f) * 0.3f;
                const float tone = 0.4f * (float) std::sin (2.0 * 3.141592653589793 * 110.0 * (done + i) / sr);
                L[(size_t) i] = tone + noise; R[(size_t) i] = tone - noise;
            }
            fx->process (L.data(), R.data(), block, p, 140.0);
            for (int i = 0; i < block; ++i)
            {
                uint32_t a, b; std::memcpy (&a, &L[(size_t) i], 4); std::memcpy (&b, &R[(size_t) i], 4);
                h = (h ^ a) * 1099511628211ull; h = (h ^ b) * 1099511628211ull;
                out.push_back (L[(size_t) i]);
            }
        }
        return h;
    };
    auto finiteAndPeak = [] (const std::vector<float>& v, float& peak) { peak = 0; for (float x : v) { if (! std::isfinite (x)) return false; peak = std::max (peak, std::abs (x)); } return true; };
    auto maxStep = [] (const std::vector<float>& v) { float m = 0; for (size_t i = 1; i < v.size(); ++i) m = std::max (m, std::abs (v[i] - v[i - 1])); return m; };
    std::vector<float> outs[kMorphLfoShapes];
    uint64_t hs[kMorphLfoShapes];
    bool fine = true;
    for (int sh = 0; sh < kMorphLfoShapes; ++sh)
    {
        hs[sh] = render ([sh] (int) { return sh; }, outs[sh]);
        float pk = 0;
        const bool ok = finiteAndPeak (outs[sh], pk);
        fine &= ok && pk < 4.0f;
        std::printf ("  %-10s finite %s, peak %.3f, largest step %.4f\n", modWaveShapeName (sh), ok ? "yes" : "NO", (double) pk, (double) maxStep (outs[sh]));
    }
    CHECK (fine);
    bool distinct = true;
    for (int a = 0; a < kMorphLfoShapes; ++a) for (int b = a + 1; b < kMorphLfoShapes; ++b) distinct &= hs[a] != hs[b];
    CHECK (distinct);
    // SINE: the slot's default (control 12 at 0) - a MORPH as it always was
    {
        FxSlot d; initFxSlot (d, FxType::Morph);
        CHECK (d.p[kMorphLfoShape] == 0.0f && fxChoice (d.p[kMorphLfoShape], kMorphLfoShapes) == 0 && fxParams (FxType::Morph).size() == 12
               && fxParams (FxType::Morph)[(size_t) kMorphLfoShape].name == "LFO SHAPE" && fxParamText (FxType::Morph, kMorphLfoShape, d.p) == "SINE");
    }
    // repeatable after a reset: S&H's sequence the same each time
    {
        std::vector<float> again;
        CHECK (render ([] (int) { return 5; }, again) == hs[5]);
    }
    // phase continuity: SINE for the first half then TRIANGLE ends as TRIANGLE all along does (the filter's memory fades; the LFO's
    // phase carried on); the control: SAW UP all along stays far from TRIANGLE
    {
        std::vector<float> tri, switched;
        render ([] (int) { return 1; }, tri);
        const int half = (int) (total / block) / 2;
        render ([half] (int blk) { return blk < half ? 0 : 1; }, switched);
        auto tailDiff = [&] (const std::vector<float>& a, const std::vector<float>& b)
        {
            float m = 0;
            for (size_t i = a.size() * 4 / 5; i < a.size(); ++i) m = std::max (m, std::abs (a[i] - b[i]));
            return m;
        };
        const float same = tailDiff (tri, switched), control = tailDiff (tri, outs[2]);
        std::printf ("  phase across a change of shape: SINE then TRIANGLE vs TRIANGLE, last fifth differs by %.6f (SAW UP vs TRIANGLE: %.4f)\n", (double) same, (double) control);
        CHECK (same < 1e-3f && control > 0.05f);
    }
    // SYNC: the shapes follow the tempo's division as SINE does
    {
        std::vector<float> s0, s4;
        const auto h0 = render ([] (int) { return 0; }, s0, true), h4 = render ([] (int) { return 4; }, s4, true);
        float p0 = 0, p4 = 0;
        CHECK (h0 != h4 && h0 != hs[0] && finiteAndPeak (s0, p0) && finiteAndPeak (s4, p4) && p4 < 4.0f);
    }
    // the stepped shapes' 1 ms corner: their largest output step against SINE's at the same settings (no jump of the filter)
    {
        const float ref = maxStep (outs[0]);
        bool calm = true;
        for (int sh : { 2, 3, 4, 5 }) calm &= maxStep (outs[sh]) <= ref * 1.5f;
        std::printf ("  stepped shapes' largest output step within 1.5 x SINE's (%.4f): %s\n", (double) ref, calm ? "yes" : "NO");
        CHECK (calm);
    }
    // the song's switch (as D7's GATE): a MORPH whose twelfth place holds a shape plays SINE until the song has switched LFO SHAPEs
    // on - an older song's leftover is inert; switched on, it plays the shape. Played through the mixer, as a song plays it
    {
        auto play = [] (float shapeValue, bool on)
        {
            auto s = std::make_unique<Song> (makeSong());
            for (auto& b : s->blocks) b.lanes.clear();
            initFxSlot (s->mixer.ch[0].inserts[0], FxType::Morph);
            auto& sl = s->mixer.ch[0].inserts[0];
            sl.p[4] = 0.72f; sl.p[6] = 0.8f; sl.p[kMorphLfoShape] = shapeValue;
            s->mixer.morphShapeOn = on;
            auto p = std::make_unique<Player>(); p->setSampleRate (48000); p->setSong (s.get()); p->mixer().syncEffectsNow (s->mixer); p->playSong (0);
            std::vector<float> L (480), R (480), all;
            for (int i = 0; i < 150; ++i) { p->render (L.data(), R.data(), 480); all.insert (all.end(), L.begin(), L.end()); }
            return all;
        };
        const auto sine = play (0.0f, false), leftover = play (0.4f, false), sineOn = play (0.0f, true), shaped = play (0.4f, true);
        double e = 0; for (float x : sine) e += (double) x * x;
        std::printf ("  the song's switch: a leftover shape in a song not switched on plays SINE %s; switched on, SINE as before %s, SAW UP differs %s (energy %.2f)\n",
                     leftover == sine ? "yes" : "NO", sineOn == sine ? "yes" : "NO", shaped != sine ? "yes" : "NO", e);
        CHECK (e > 1.0 && leftover == sine && sineOn == sine && shaped != sine);
    }
    // the shared waveforms: the ModEngine's LFO and the MORPH FILTER's give the same numbers (one implementation)
    {
        bool same = true;
        for (int sh = 0; sh < kModWaveShapes; ++sh)
            for (double ph : { 0.0, 0.1, 0.25, 0.49, 0.5, 0.75, 0.99 })
            {
                Modulator m; initModulator (m, ModSource::Lfo); m.p[0] = (float) sh / (float) (kModWaveShapes - 1);
                same &= modLfoWave (m, ph, 0.3f) == modWaveShape (sh, ph, 0.3f);
            }
        CHECK (same && std::string (modWaveShapeName (2)) == "SAW UP" && std::string (modWaveShapeName (5)) == "RANDOM S&H");
    }
}

// ---- (Mac feedback MF-004, ChatGPT's review) the knobs' live markers read MixerEngine::uiFxEff: each block it must hold exactly what the
// engine gave the effect - the knob's value, plus every route's modulator output times its amount (in the engine's own order), clamped
// to 0..1, a switch flipped past the middle, an automated control the lane's value - stamped with the block. Checked block by block
// against that rule worked out here from the engine's published modulator outputs, through a clamp (the knob near the top, so the
// clamp is reached) and a switch; the planted control: the same rule without the clamp must disagree in some blocks
static void testLiveModTelemetry()
{
    std::printf ("== (Mac feedback MF-004) LIVE MODULATION TELEMETRY: the published values equal the engine's own, block by block\n");
    auto s = std::make_unique<Song> (makeSong());
    for (auto& b : s->blocks) b.lanes.clear();
    const int slot = trackSlot (0, 0);
    initFxSlot (s->mixer.ch[0].inserts[0], FxType::Morph);
    auto& sl = s->mixer.ch[0].inserts[0];
    sl.p[1] = 0.9f;                       // MORPH near the top: the routes push it past 1 (the clamp)
    sl.p[5] = 0.0f;                       // SYNC off: a route flips it past the middle
    auto& m = s->mixer.mods;
    initModulator (m.mod[0], ModSource::Lfo);       m.mod[0].p[1] = 0.7f;   // a quick LFO
    initModulator (m.mod[1], ModSource::Stepper);   for (int i = 0; i < kModSteps; ++i) m.mod[1].steps[i] = (float) (i % 4) / 3.0f;
    m.mod[0].route[0] = { slot, 1, 0.4f, 0.5f, "TRACK 1 MORPH FILTER: MORPH" };
    m.mod[1].route[0] = { slot, 1, -0.25f, 0.5f, "TRACK 1 MORPH FILTER: MORPH" };
    m.mod[0].route[1] = { slot, 5, 0.6f, 0.5f, "TRACK 1 MORPH FILTER: SYNC" };
    auto p = std::make_unique<Player>(); p->setSampleRate (48000); p->setSong (s.get()); p->mixer().syncEffectsNow (s->mixer); p->playSong (0);
    p->mixer().setAutomation (slot, 2, 0.8f);       // FREQ automated
    std::vector<float> L (480), R (480);
    int blocks = 0, exact = 0, fresh = 0, clamped = 0, unclampedWrong = 0, toggles = 0, automated = 0;
    for (int k = 0; k < 400; ++k)
    {
        p->render (L.data(), R.data(), 480);
        auto& me = p->mixer();
        const float o0 = me.mods.uiOut[0].load(), o1 = me.mods.uiOut[1].load();
        float off = 0.0f; off += o0 * 0.4f; off += o1 * -0.25f;          // (the engine's order: modulator 0, then 1)
        const float want = std::clamp (sl.p[1] + off, 0.0f, 1.0f), raw = sl.p[1] + off;
        const float got = me.uiFxEff[slot][1].load();
        float sw = std::clamp (sl.p[5] + o0 * 0.6f, 0.0f, 1.0f); sw = sw > 0.5f ? 1.0f : 0.0f;
        ++blocks;
        exact += got == want;
        clamped += raw > 1.0f || raw < 0.0f;
        unclampedWrong += got != raw;
        toggles += me.uiFxEff[slot][5].load() == sw;
        automated += me.uiFxEff[slot][2].load() == 0.8f;
        fresh += me.uiFxEffAt[slot].load() == me.uiBlocks.load() && me.uiBlocks.load() != 0;
    }
    std::printf ("  %d blocks: MORPH equal to the engine's rule %d, clamped %d times (the rule without the clamp wrong in %d: the control), SYNC %d, FREQ (automated) %d, stamped this block %d\n",
                 blocks, exact, clamped, unclampedWrong, toggles, automated, fresh);
    CHECK (exact == blocks && clamped > 0 && unclampedWrong > 0 && toggles == blocks && automated == blocks && fresh == blocks);
    // bypassed: no longer stamped (the knob shows no live marker); back on: stamped again
    s->mixer.ch[0].inserts[0].bypass = true;
    p->mixer().syncEffectsNow (s->mixer);
    for (int k = 0; k < 20; ++k) p->render (L.data(), R.data(), 480);
    const uint32_t gap = p->mixer().uiBlocks.load() - p->mixer().uiFxEffAt[slot].load();
    s->mixer.ch[0].inserts[0].bypass = false;
    p->mixer().syncEffectsNow (s->mixer);
    p->render (L.data(), R.data(), 480);
    const bool again = p->mixer().uiFxEffAt[slot].load() == p->mixer().uiBlocks.load();
    std::printf ("  bypassed: %u blocks without a stamp; on again: stamped %s\n", gap, again ? "yes" : "NO");
    CHECK (gap >= 16 && again);
    // the published values are lock-free atomics (no lock, nothing allocated on the audio thread)
    CHECK (std::atomic<float>::is_always_lock_free && std::atomic<uint32_t>::is_always_lock_free && std::atomic<int>::is_always_lock_free);
}


// ---- (Production Workflow mixer stage 6; CP7 review decision 3; CP10 review s2) 8 inserts on every mixer channel - tracks, returns, groups,
// the master - and 4 on every instrument: the slot numbers (old ones unchanged, new ones after them, each slot once), every built-in effect and
// a plug-in in every new kind of slot, the order 1..8, nothing allocated on the audio thread (PRV_ONLY=inserts8)
static void testMixerInserts8()
{
    std::printf ("\n== mixer stage 6: 8 inserts per mixer channel (tracks, returns, groups, master), 4 per instrument\n");
    // a) numbering
    std::set<int> seen;
    bool unique = true, inverse = true;
    auto cover = [&] (SlotOwner o, int count)
    {
        for (int i = 0; i < count; ++i)
            for (int k = 0; k < insertCount (o); ++k)
            {
                const int sn = slotNumber (o, i, k);
                unique = unique && sn >= 0 && sn < kTotalSlots && seen.insert (sn).second;
                const auto p = slotPlace (sn);
                const bool ok = p.owner == o && p.index == i && p.k == k && isLegacySlot (sn) == (o != SlotOwner::Group && k < kLegacyInserts);   // (a group's are all new)
                if (! ok && inverse) std::printf ("  slot %d: owner %d/%d index %d/%d insert %d/%d\n", sn, (int) p.owner, (int) o, p.index, i, p.k, k);
                inverse = inverse && ok;
            }
    };
    cover (SlotOwner::Track, kMixTracks); cover (SlotOwner::Return, kReturns); cover (SlotOwner::Master, 1); cover (SlotOwner::Group, kGroups); cover (SlotOwner::Instrument, kMixInstruments);
    bool legacy = true;   // (the numbers every song before stage 6 holds: as they were)
    for (int t = 0; t < kMixTracks; ++t) for (int k = 0; k < 3; ++k) legacy = legacy && trackSlot (t, k) == (t < 8 ? t * 3 + k : 222 + (t - 8) * 3 + k);
    for (int r = 0; r < kReturns; ++r) for (int k = 0; k < 3; ++k) legacy = legacy && returnSlot (r, k) == 24 + r * 3 + k;
    for (int k = 0; k < 3; ++k) legacy = legacy && masterSlot (k) == 30 + k;
    for (int i = 0; i < kMixInstruments; ++i) for (int k = 0; k < 3; ++k) legacy = legacy && instrumentSlot (i, k) == 33 + i * 3 + k;
    std::printf ("  slots: %d (old %d, new %d), each once: %s, each knows its owner: %s, old numbers unchanged: %s\n", kTotalSlots, kLegacySlots,
                 kTotalSlots - kLegacySlots, unique ? "yes" : "NO", inverse ? "yes" : "NO", legacy ? "yes" : "NO");
    CHECK (unique && inverse && legacy && (int) seen.size() == kTotalSlots && kTotalSlots == 468 && kLegacySlots == 246);
    CHECK (slotPlace (-1).owner == SlotOwner::None && slotPlace (kTotalSlots).owner == SlotOwner::None && slotNumber (SlotOwner::Instrument, 0, 4) == -1 && slotNumber (SlotOwner::Group, 8, 0) == -1);

    // b) every built-in effect runs in every new kind of slot (stamped by its live marker): a track's 8th, a return's 4th, the master's 8th,
    // a group's 1st and 8th (a track routed through it), an instrument's 4th
    auto noise = [] (std::vector<float>& v, uint32_t& seed) { for (auto& x : v) { seed = seed * 1664525u + 1013904223u; x = ((seed >> 9) / 4194304.0f - 1.0f) * 0.3f; } };
    struct Pos { const char* name; int slot; bool group, inst; };
    const Pos pos[] = { { "track 1 insert 8", trackSlot (0, 7), false, false }, { "track 12 insert 6", trackSlot (11, 5), false, false },
                        { "return A insert 4", returnSlot (0, 3), false, false }, { "master insert 8", masterSlot (7), false, false },
                        { "group 1 insert 1", groupSlot (0, 0), true, false }, { "group 8 insert 8", groupSlot (7, 7), true, false },
                        { "instrument 05 insert 4", instrumentSlot (4, 3), false, true } };
    int ran = 0, tried = 0; std::string missed;
    for (int ti = 1; ti < (int) FxType::Count; ++ti)
    {
        const auto type = (FxType) ti;
        if (! isBuiltinFx (type)) continue;
        for (const auto& ps : pos)
        {
            MixerEngine mx; mx.prepare (48000);
            MixerSettings m;
            initFxSlot (m.slot (ps.slot), type);
            if (ps.group) { const int g = slotPlace (ps.slot).index; CHECK (mixroute::setTrackDest (m, 0, g + 1)); }
            if (slotPlace (ps.slot).owner == SlotOwner::Return) m.ch[0].send[0] = 0.5f;
            mx.syncEffectsNow (m);
            std::vector<std::vector<float>> TL (kMixTracks, std::vector<float> (512)), TR (kMixTracks, std::vector<float> (512));
            std::vector<float> oL (512), oR (512);
            float* pl[kMixTracks]; float* pr[kMixTracks];
            for (int t = 0; t < kMixTracks; ++t) { pl[t] = TL[(size_t) t].data(); pr[t] = TR[(size_t) t].data(); }
            uint32_t seed = 7;
            for (int blk = 0; blk < 4; ++blk)
            {
                for (int t = 0; t < kMixTracks; ++t) { noise (TL[(size_t) t], seed); noise (TR[(size_t) t], seed); }
                if (ps.inst) mx.processInstrument (m, 4, pl[0], pr[0], 512, 120.0);
                else mx.process (m, pl, pr, kMixTracks, nullptr, nullptr, oL.data(), oR.data(), 512, 120.0);
            }
            ++tried;
            if (mx.uiFxEffAt[ps.slot].load() > 0 || (ps.inst && mx.hasEffect (ps.slot))) ++ran; else missed += std::string (" ") + fxName (type) + "@" + ps.name;
        }
    }
    // (an instrument's chain has no block stamp of its own: its effect exists and the instrument path ran it - checked by sound below)
    std::printf ("  every built-in effect in every new kind of slot: %d of %d ran%s\n", ran, tried, missed.c_str());
    CHECK (ran == tried && tried > 100);

    // c) a plug-in in every new kind of slot: made by the factory, its sound in the output (it halves the level)
    struct HalfFx : Effect
    {
        void prepare (double) override {} void reset() override {}
        void process (float* L, float* R, int n, const float*, double) override { for (int i = 0; i < n; ++i) { L[i] *= 0.5f; R[i] *= 0.5f; } }
    };
    int plugOk = 0;
    for (const auto& ps : pos)
    {
        MixerEngine mx; mx.prepare (48000);
        MixerSettings m;
        for (auto& r : m.ret) for (auto& x : r.inserts) x = FxSlot {};   // (no reverb / delay: the level is the plug-in's)
        auto& sl = m.slot (ps.slot); sl.type = FxType::Plugin; sl.pluginKey = "half"; sl.pluginName = "HALF";
        if (ps.group) CHECK (mixroute::setTrackDest (m, 0, slotPlace (ps.slot).index + 1));
        if (slotPlace (ps.slot).owner == SlotOwner::Return) { m.ch[0].send[0] = 1.0f; m.ch[0].sendPre[0] = true; m.ch[0].volumeDb = -60.0f; }   // (only the return heard)
        int made = 0;
        mx.pluginFactory = [&made] (int, const FxSlot&, double) { ++made; return std::make_unique<HalfFx>(); };
        mx.syncEffectsNow (m);
        std::vector<float> a (512, 0.4f), b (512, 0.4f), oL (512), oR (512);
        float lvl = 0.0f;
        if (ps.inst) { mx.processInstrument (m, 4, a.data(), b.data(), 512, 120.0); lvl = a[100]; }
        else
        {
            const int track = slotPlace (ps.slot).owner == SlotOwner::Track ? slotPlace (ps.slot).index : 0;
            std::vector<std::vector<float>> TL (kMixTracks, std::vector<float> (512, 0.0f)), TR (kMixTracks, std::vector<float> (512, 0.0f));
            TL[(size_t) track].assign (512, 0.4f); TR[(size_t) track].assign (512, 0.4f);
            float* pl[kMixTracks]; float* pr[kMixTracks];
            for (int t = 0; t < kMixTracks; ++t) { pl[t] = TL[(size_t) t].data(); pr[t] = TR[(size_t) t].data(); }
            mx.process (m, pl, pr, kMixTracks, nullptr, nullptr, oL.data(), oR.data(), 512, 120.0);
            lvl = oL[100];
        }
        const bool ok = made == 1 && std::abs (lvl - 0.2f) < 1e-4f;
        plugOk += ok;
        if (! ok) std::printf ("  plug-in at %s: made %d, level %.5f (want 0.2)\n", ps.name, made, lvl);
    }
    std::printf ("  a plug-in in every new kind of slot: %d of %d made and heard\n", plugOk, (int) std::size (pos));
    CHECK (plugOk == (int) std::size (pos));

    // d) the order is 1..8: insert 3 doubles, insert 7 clips at 0.5 -> clip (2x); the other way round would be 2 x clip (x)
    {
        struct DoubleFx : Effect { void prepare (double) override {} void reset() override {} void process (float* L, float* R, int n, const float*, double) override { for (int i = 0; i < n; ++i) { L[i] *= 2; R[i] *= 2; } } };
        struct ClipFx : Effect { void prepare (double) override {} void reset() override {} void process (float* L, float* R, int n, const float*, double) override { for (int i = 0; i < n; ++i) { L[i] = std::clamp (L[i], -0.5f, 0.5f); R[i] = std::clamp (R[i], -0.5f, 0.5f); } } };
        MixerEngine mx; mx.prepare (48000);
        MixerSettings m;
        for (auto& r : m.ret) for (auto& x : r.inserts) x = FxSlot {};
        for (int k : { 2, 6 }) { auto& sl = m.ch[0].inserts[k]; sl.type = FxType::Plugin; sl.pluginKey = k == 2 ? "double" : "clip"; sl.pluginName = sl.pluginKey; }
        mx.pluginFactory = [] (int, const FxSlot& s, double) -> std::unique_ptr<Effect> { if (s.pluginKey == "double") return std::make_unique<DoubleFx>(); return std::make_unique<ClipFx>(); };
        mx.syncEffectsNow (m);
        std::vector<float> a (512, 0.4f), b (512, 0.4f), oL (512), oR (512);
        float* tl[1] = { a.data() }; float* tr[1] = { b.data() };
        mx.process (m, tl, tr, 1, nullptr, nullptr, oL.data(), oR.data(), 512, 120.0);
        std::printf ("  order: insert 3 (x2) then insert 7 (clip 0.5) on 0.4 -> %.3f (want 0.5; the other order would give 0.8)\n", oL[10]);
        CHECK (std::abs (oL[10] - 0.5f) < 1e-6f);
    }

    // e) nothing allocated on the audio thread: every channel's 8 inserts filled, groups nested, the instruments' 4th
    {
        MixerEngine mx; mx.prepare (48000);
        MixerSettings m;
        const FxType kinds[] = { FxType::Filter, FxType::Drive, FxType::Compressor, FxType::Chorus, FxType::Phaser, FxType::Delay, FxType::Space, FxType::Tremolo };
        for (int t = 0; t < kMixTracks; ++t) for (int k = 0; k < kChannelInserts; ++k) initFxSlot (m.ch[t].inserts[k], kinds[(t + k) % 8]);
        for (int g = 0; g < kGroups; ++g) for (int k = 0; k < kChannelInserts; ++k) initFxSlot (m.group[g].inserts[k], kinds[(g + k) % 8]);
        for (int r = 0; r < kReturns; ++r) for (int k = 0; k < kChannelInserts; ++k) initFxSlot (m.ret[r].inserts[k], kinds[(r + k + 3) % 8]);
        for (int k = 0; k < kChannelInserts; ++k) initFxSlot (m.master.inserts[k], kinds[k]);
        for (int t = 0; t < kMixTracks; ++t) CHECK (mixroute::setTrackDest (m, t, 1 + t % 4));
        CHECK (mixroute::setGroupDest (m, 0, 5) && mixroute::setGroupDest (m, 4, 6));
        for (int t = 0; t < kMixTracks; ++t) m.ch[t].send[t % 2] = 0.3f;
        for (int i = 0; i < kMixInstruments; ++i) initFxSlot (m.inst[i][3], FxType::Drive);
        mx.syncEffectsNow (m);
        std::vector<std::vector<float>> TL (kMixTracks, std::vector<float> (512)), TR (kMixTracks, std::vector<float> (512));
        std::vector<float> oL (512), oR (512), iL (512), iR (512);
        float* pl[kMixTracks]; float* pr[kMixTracks];
        for (int t = 0; t < kMixTracks; ++t) { pl[t] = TL[(size_t) t].data(); pr[t] = TR[(size_t) t].data(); }
        uint32_t seed = 3;
        auto block = [&]
        {
            for (int t = 0; t < kMixTracks; ++t) { noise (TL[(size_t) t], seed); noise (TR[(size_t) t], seed); }
            noise (iL, seed); noise (iR, seed);
            mx.processInstrument (m, 9, iL.data(), iR.data(), 512, 120.0);
            mx.process (m, pl, pr, kMixTracks, nullptr, nullptr, oL.data(), oR.data(), 512, 120.0);
        };
        for (int k = 0; k < 4; ++k) block();   // (warmed up)
        gTestAllocs = 0; tAllocCount = true;
        const auto t0 = std::chrono::steady_clock::now();
        for (int k = 0; k < 50; ++k) block();
        const double ms = std::chrono::duration<double, std::milli> (std::chrono::steady_clock::now() - t0).count() / 50.0;
        tAllocCount = false;
        bool finite = true; for (float v : oL) finite = finite && std::isfinite (v);
        std::printf ("  a full mixer (16 x 8 track inserts, 8 x 8 group, 2 x 8 return, 8 master, 63 instrument 4ths; nested groups): %ld allocations in 50 blocks,"
                     " %.3f ms a 512-sample block (Linux, this machine: a measurement, not a limit), output finite %s\n", gTestAllocs.load(), ms, finite ? "yes" : "NO");
        CHECK (gTestAllocs.load() == 0 && finite);
        // the planted control: the counter sees an allocation made where it counts
        gTestAllocs = 0; tAllocCount = true; { auto* v = new std::vector<float> (16); delete v; } tAllocCount = false;
        CHECK (gTestAllocs.load() >= 1);
    }
}

// ---- (mixer stages 6 / 11; CP10 review s3) a routed song's delay compensation: lined up at every summing point - a group's input, the master,
// the returns - through nested groups, parallel groups, sends and returns, track and master inserts; following a latency change during
// playback; a path starting afresh (routing switched on, the mixer reset) never plays old audio; reported per group; nothing allocated.
// Planted controls (MixerEngine::plantRoute): no lining up, and no forgetting - each must fail the check it stands for (PRV_ONLY=routepdc)
static void testRoutePdc()
{
    std::printf ("\n== mixer stages 6 / 11: delay compensation through groups, nested and parallel, sends and returns\n");
    constexpr int n = 512;
    auto latePlug = [] (FxSlot& sl, int lat) { sl = FxSlot {}; sl.type = FxType::Plugin; sl.pluginKey = "late" + std::to_string (lat); sl.pluginName = "LATE"; };
    auto factory = [] (int, const FxSlot& s, double) -> std::unique_ptr<Effect> { return std::make_unique<LateFx> (std::stoi (s.pluginKey.substr (4))); };
    // clicks at sample 0 on the tracks given; the output's nonzero samples (index -> value) over two blocks
    auto clicks = [&] (MixerEngine& mx, const MixerSettings& m, std::vector<int> on, int blocks = 2)
    {
        std::map<int, float> got;
        for (int b = 0; b < blocks; ++b)
        {
            std::vector<std::vector<float>> TL (kMixTracks, std::vector<float> (n, 0.0f)), TR (kMixTracks, std::vector<float> (n, 0.0f));
            if (b == 0) for (int t : on) { TL[(size_t) t][0] = 1.0f; TR[(size_t) t][0] = 1.0f; }
            float* pl[kMixTracks]; float* pr[kMixTracks];
            for (int t = 0; t < kMixTracks; ++t) { pl[t] = TL[(size_t) t].data(); pr[t] = TR[(size_t) t].data(); }
            std::vector<float> oL (n), oR (n);
            mx.process (m, pl, pr, kMixTracks, nullptr, nullptr, oL.data(), oR.data(), n, 120.0);
            for (int i = 0; i < n; ++i) if (std::abs (oL[(size_t) i]) > 1e-6f) got[b * n + i] = oL[(size_t) i];
        }
        return got;
    };
    auto show = [] (const std::map<int, float>& g) { std::string o; for (auto& [i, v] : g) o += " " + std::to_string (i) + ":" + std::to_string (v).substr (0, 4); return o.empty() ? std::string (" (silence)") : o; };
    auto one = [] (const std::map<int, float>& g, int at, float sum) { return g.size() == 1 && g.count (at) == 1 && std::abs (g.at (at) - sum) < 1e-5f; };
    auto fresh = [&] (MixerEngine& mx, MixerSettings& m) { mx.prepare (48000); mx.pluginFactory = factory; for (auto& r : m.ret) for (auto& x : r.inserts) x = FxSlot {}; };

    // 1. a track through a group with a plug-in 100 late, another straight to the master: one click, at 100
    {
        MixerEngine mx; MixerSettings m; fresh (mx, m);
        CHECK (mixroute::setTrackDest (m, 0, 1));
        latePlug (m.group[0].inserts[4], 100);
        mx.syncEffectsNow (m);
        auto g = clicks (mx, m, { 0, 1 });
        std::printf ("  1. track 1 -> group 1 (100 late), track 2 -> master:%s; group 1 latency %d, ready at %d, the master's merge %d, total %d\n",
                     show (g).c_str(), mx.groupLatency (0), mx.groupArrival (0), mx.routeMasterLatency(), mx.totalLatency());
        CHECK (one (g, 100, 2.0f) && mx.groupLatency (0) == 100 && mx.groupArrival (0) == 100 && mx.routeMasterLatency() == 100 && mx.totalLatency() == 100);
        // planted control 1: nothing lined up - the two clicks apart (the check above must fail)
        MixerEngine bad; MixerSettings m2 = m; fresh (bad, m2); bad.plantRoute = 1; bad.syncEffectsNow (m2);
        auto gb = clicks (bad, m2, { 0, 1 });
        std::printf ("     planted control (no lining up):%s - %s\n", show (gb).c_str(), one (gb, 100, 2.0f) ? "NOT CAUGHT" : "caught");
        CHECK (! one (gb, 100, 2.0f));
    }
    // 2. nested: track 1 -> group 2 (50) -> group 1 (70) -> master; track 2 -> group 1; track 3 -> master: all at 120
    {
        MixerEngine mx; MixerSettings m; fresh (mx, m);
        CHECK (mixroute::setTrackDest (m, 0, 2) && mixroute::setGroupDest (m, 1, 1) && mixroute::setTrackDest (m, 1, 1));
        latePlug (m.group[1].inserts[0], 50); latePlug (m.group[0].inserts[7], 70);
        mx.syncEffectsNow (m);
        auto g = clicks (mx, m, { 0, 1, 2 });
        std::printf ("  2. nested (track 1 -> G2 50 -> G1 70 -> master, track 2 -> G1, track 3 -> master):%s\n", show (g).c_str());
        CHECK (one (g, 120, 3.0f) && mx.groupArrival (1) == 50 && mx.groupArrival (0) == 120);
    }
    // 3. parallel: track 1 -> group 1 (100), track 2 -> group 2 (300), both groups -> master: at 300
    {
        MixerEngine mx; MixerSettings m; fresh (mx, m);
        CHECK (mixroute::setTrackDest (m, 0, 1) && mixroute::setTrackDest (m, 1, 2));
        latePlug (m.group[0].inserts[2], 100); latePlug (m.group[1].inserts[5], 300);
        mx.syncEffectsNow (m);
        auto g = clicks (mx, m, { 0, 1 });
        std::printf ("  3. parallel (G1 100, G2 300):%s\n", show (g).c_str());
        CHECK (one (g, 300, 2.0f));
    }
    // 4. sends: group 1 (200 late, track 1 in it) sends all of it pre-fader to return A; track 2 sends to return A and goes to the master;
    //    return A 30 late. Everything - dry and returned - at 230
    {
        MixerEngine mx; MixerSettings m; fresh (mx, m);
        CHECK (mixroute::setTrackDest (m, 0, 1));
        latePlug (m.group[0].inserts[1], 200);
        m.group[0].send[0] = 1.0f; m.group[0].sendPre[0] = true;
        m.ch[1].send[0] = 1.0f; m.ch[1].sendPre[0] = true;
        latePlug (m.ret[0].inserts[6], 30);
        mx.syncEffectsNow (m);
        auto g = clicks (mx, m, { 0, 1 });
        std::printf ("  4. sends (G1 200 -> return A, track 2 -> return A; return A 30):%s; the returns' merge %d, total %d\n", show (g).c_str(), mx.routeSendLatency(), mx.totalLatency());
        CHECK (one (g, 230, 4.0f) && mx.routeSendLatency() == 200 && mx.totalLatency() == 230);
    }
    // 5. a track insert's latency (insert 8, 40) and a group's (100), a master insert's (insert 8, 25): at 165
    {
        MixerEngine mx; MixerSettings m; fresh (mx, m);
        CHECK (mixroute::setTrackDest (m, 0, 1));
        latePlug (m.ch[0].inserts[7], 40); latePlug (m.group[0].inserts[0], 100); latePlug (m.master.inserts[7], 25);
        mx.syncEffectsNow (m);
        auto g = clicks (mx, m, { 0, 1, 5 });
        std::printf ("  5. track 1 insert 8 (40) -> G1 (100); tracks 2 and 6 -> master; master insert 8 (25):%s; total %d\n", show (g).c_str(), mx.totalLatency());
        CHECK (one (g, 165, 3.0f) && mx.totalLatency() == 165);
    }
    // 6. a latency change while it plays (the group's plug-in replaced by one 250 late): the clicks after it line up again, one at a time
    {
        MixerEngine mx; MixerSettings m; fresh (mx, m);
        CHECK (mixroute::setTrackDest (m, 0, 1));
        latePlug (m.group[0].inserts[3], 100);
        mx.syncEffectsNow (m);
        auto g1 = clicks (mx, m, { 0, 1 });
        latePlug (m.group[0].inserts[3], 250);
        mx.syncEffectsNow (m);
        clicks (mx, m, {}, 2);   // (what was in flight comes out)
        auto g2 = clicks (mx, m, { 0, 1 });
        std::printf ("  6. latency 100 -> 250 while playing: before%s; after%s\n", show (g1).c_str(), show (g2).c_str());
        CHECK (one (g1, 100, 2.0f) && one (g2, 250, 2.0f));
    }
    // 7. (CP11 review A) the routed path stopped at once with audio in its lines (routing made invalid - a loop - so it can't drain), then
    // running again: it starts afresh - nothing it held from before comes out (planted control: it does). (Switched off normally, the
    // routed path drains first: PRV_ONLY=transitions, case 12)
    for (int plant : { 0, 2 })
    {
        MixerEngine mx; MixerSettings m; fresh (mx, m); mx.plantRoute = plant;
        CHECK (mixroute::setTrackDest (m, 0, 1));
        latePlug (m.group[0].inserts[0], 300);
        mx.syncEffectsNow (m);
        // a click late in the block on track 2 (to the master, waiting 300 for group 1): still in its line when routing goes off
        {
            std::vector<std::vector<float>> TL (kMixTracks, std::vector<float> (n, 0.0f)), TR (kMixTracks, std::vector<float> (n, 0.0f));
            TL[1][(size_t) n - 10] = 1.0f; TR[1][(size_t) n - 10] = 1.0f;
            float* pl[kMixTracks]; float* pr[kMixTracks];
            for (int t = 0; t < kMixTracks; ++t) { pl[t] = TL[(size_t) t].data(); pr[t] = TR[(size_t) t].data(); }
            std::vector<float> oL (n), oR (n);
            mx.process (m, pl, pr, kMixTracks, nullptr, nullptr, oL.data(), oR.data(), n, 120.0);
        }
        auto off = m; off.group[1].dest = 1; off.group[0].dest = 2;   // (a loop: the routing can't run - the direct path at once)
        clicks (mx, off, {}, 2);   // (the old click stays in the idle line)
        auto g = clicks (mx, m, {}, 2);   // (running again: silence in, so silence out)
        std::printf ("  7. routed path stopped with audio in it, then running again%s:%s - %s\n", plant ? " (planted control: not forgotten)" : "", show (g).c_str(),
                     g.empty() ? "nothing old played" : (plant ? "caught" : "OLD AUDIO PLAYED"));
        if (plant == 0) CHECK (g.empty()); else CHECK (! g.empty());
    }
    // 8. the mixer reset (the transport stopped / a jump): nothing old afterwards
    {
        MixerEngine mx; MixerSettings m; fresh (mx, m);
        CHECK (mixroute::setTrackDest (m, 0, 1));
        latePlug (m.group[0].inserts[0], 300);
        mx.syncEffectsNow (m);
        {
            std::vector<std::vector<float>> TL (kMixTracks, std::vector<float> (n, 0.0f)), TR (kMixTracks, std::vector<float> (n, 0.0f));
            TL[1][(size_t) n - 10] = 1.0f;   // (track 2 to the master: waits 300 in its line)
            float* pl[kMixTracks]; float* pr[kMixTracks];
            for (int t = 0; t < kMixTracks; ++t) { pl[t] = TL[(size_t) t].data(); pr[t] = TR[(size_t) t].data(); }
            std::vector<float> oL (n), oR (n);
            mx.process (m, pl, pr, kMixTracks, nullptr, nullptr, oL.data(), oR.data(), n, 120.0);
        }
        mx.reset();
        // (the group's plug-in keeps its own memory - a plug-in's; the mixer's lines are what's under test: the plug-in reset too here)
        auto g = clicks (mx, m, {}, 2);
        std::printf ("  8. after a reset:%s\n", show (g).c_str());
        CHECK (g.empty());
    }
    // 9. nothing allocated while routed paths line up
    {
        MixerEngine mx; MixerSettings m; fresh (mx, m);
        CHECK (mixroute::setTrackDest (m, 0, 2) && mixroute::setGroupDest (m, 1, 1) && mixroute::setTrackDest (m, 1, 3));
        latePlug (m.group[1].inserts[0], 50); latePlug (m.group[0].inserts[7], 70); latePlug (m.group[2].inserts[3], 400);
        m.group[0].send[1] = 0.5f; m.ch[3].send[0] = 0.5f;
        mx.syncEffectsNow (m);
        clicks (mx, m, { 0 });
        std::vector<std::vector<float>> TL (kMixTracks, std::vector<float> (n, 0.1f)), TR (kMixTracks, std::vector<float> (n, 0.1f));
        float* pl[kMixTracks]; float* pr[kMixTracks];
        for (int t = 0; t < kMixTracks; ++t) { pl[t] = TL[(size_t) t].data(); pr[t] = TR[(size_t) t].data(); }
        std::vector<float> oL (n), oR (n);
        gTestAllocs = 0; tAllocCount = true;
        for (int k = 0; k < 40; ++k) mx.process (m, pl, pr, kMixTracks, nullptr, nullptr, oL.data(), oR.data(), n, 120.0);
        tAllocCount = false;
        std::printf ("  9. routed and lining up for 40 blocks: %ld allocations\n", gTestAllocs.load());
        CHECK (gTestAllocs.load() == 0);
    }
    // 10. a song with no routing: none of this - its paths as before (the hash check in routinglegacy), its reported figures unchanged
    {
        MixerEngine mx; MixerSettings m; fresh (mx, m);
        latePlug (m.group[0].inserts[0], 300);   // (an effect on a group nothing reaches: silent, and delays nothing)
        mx.syncEffectsNow (m);
        auto g = clicks (mx, m, { 0 });
        std::printf ("  10. no routing, an effect on an unused group:%s, total %d\n", show (g).c_str(), mx.totalLatency());
        CHECK (one (g, 0, 1.0f) && mx.totalLatency() == 0 && mx.routeMasterLatency() == 0);
    }
}


// ---- (mixer stage 9; CP7 review decision 2; CP10 review s2) MUTE and SOLO through the groups, DAW-style: the whole table
// (docs/engineering/MIXER_MUTE_SOLO.md) - each case's heard tracks from the model, and the same heard at the output through the mixer
// (each track a click of its own size, so the sum names them; return A hears track 6's send) (PRV_ONLY=mutesolo)
static void testMuteSolo()
{
    std::printf ("\n== mixer stage 9: MUTE and SOLO through groups (DAW-style) - the interaction table\n");
    MixerSettings m;
    for (auto& r : m.ret) for (auto& x : r.inserts) x = FxSlot {};   // (returns pass what they hear, unchanged)
    // t1 -> G1, t2 -> G1, t3 -> G2 -> G1 (nested), t4 -> master, t5 -> G3 (muted), t6 -> master and 100% pre to return A
    CHECK (mixroute::setTrackDest (m, 0, 1) && mixroute::setTrackDest (m, 1, 1) && mixroute::setTrackDest (m, 2, 2) && mixroute::setGroupDest (m, 1, 1)
           && mixroute::setTrackDest (m, 4, 3));
    m.group[2].mute = true;
    m.ch[5].send[0] = 1.0f; m.ch[5].sendPre[0] = true;
    struct Case { const char* name; std::function<void (MuteSolo&, MixerSettings&)> act; std::vector<int> heard; float out; };
    const std::vector<Case> cases = {
        { "no solo, no MUTE (track 5 silenced by its group's MUTE)", [] (MuteSolo&, MixerSettings&) {}, { 0, 1, 2, 3, 4, 5 }, 1 + 2 + 4 + 8 + 0 + 32 + 32 },
        { "solo track 1 (into G1)", [] (MuteSolo& s, MixerSettings&) { s.toggleTrackSolo (0, false); }, { 0 }, 1 },
        { "solo track 3 (G2 -> G1 -> master kept)", [] (MuteSolo& s, MixerSettings&) { s.toggleTrackSolo (2, false); }, { 2 }, 4 },
        { "solo G1 (tracks 1, 2 and 3 through G2)", [] (MuteSolo& s, MixerSettings&) { s.toggleGroupSolo (0, false); }, { 0, 1, 2 }, 7 },
        { "solo G2 (nested: track 3)", [] (MuteSolo& s, MixerSettings&) { s.toggleGroupSolo (1, false); }, { 2 }, 4 },
        { "solo G3 (muted group: its track heard by SOLO, silenced by the group's MUTE)", [] (MuteSolo& s, MixerSettings&) { s.toggleGroupSolo (2, false); }, { 4 }, 0 },
        { "solo track 4 + CMD solo G2", [] (MuteSolo& s, MixerSettings&) { s.toggleTrackSolo (3, false); s.toggleGroupSolo (1, true); }, { 2, 3 }, 12 },
        { "mute track 2 + solo G1", [] (MuteSolo& s, MixerSettings&) { s.toggleMute (1); s.toggleGroupSolo (0, false); }, { 0, 2 }, 5 },
        { "mute track 1 + solo track 1 (MUTE wins)", [] (MuteSolo& s, MixerSettings&) { s.toggleMute (0); s.toggleTrackSolo (0, false); }, {}, 0 },
        { "solo track 6 (its send's return stays heard)", [] (MuteSolo& s, MixerSettings&) { s.toggleTrackSolo (5, false); }, { 5 }, 64 },
        { "solo track 1, then solo track 4 (exclusive)", [] (MuteSolo& s, MixerSettings&) { s.toggleTrackSolo (0, false); s.toggleTrackSolo (3, false); }, { 3 }, 8 },
        { "mute track 2, solo track 4, solo track 4 again (no solo: the MUTE back)", [] (MuteSolo& s, MixerSettings&) { s.toggleMute (1); s.toggleTrackSolo (3, false); s.toggleTrackSolo (3, false); }, { 0, 2, 3, 4, 5 }, 77 },
        { "solo track 1, CMD solo track 2, CMD solo track 1 (additive)", [] (MuteSolo& s, MixerSettings&) { s.toggleTrackSolo (0, false); s.toggleTrackSolo (1, true); s.toggleTrackSolo (0, true); }, { 1 }, 2 },
        { "solo G1, then track 4 routed into G1", [] (MuteSolo& s, MixerSettings& mm) { s.toggleGroupSolo (0, false); mixroute::setTrackDest (mm, 3, 1); }, { 0, 1, 2, 3 }, 15 },
        { "solo G2, then G2 sent to the master (track 3 still heard, G1 not needed)", [] (MuteSolo& s, MixerSettings& mm) { s.toggleGroupSolo (1, false); mixroute::setGroupDest (mm, 1, 0); }, { 2 }, 4 },
    };
    int ok = 0;
    for (const auto& c : cases)
    {
        MixerSettings mm = m;
        MuteSolo ms;
        c.act (ms, mm);
        std::vector<int> heard;
        for (int t = 0; t < 6; ++t) if (! ms.silent (mm, t)) heard.push_back (t);
        MixerEngine mx; mx.prepare (48000); mx.syncEffectsNow (mm);
        std::vector<std::vector<float>> TL (kMixTracks, std::vector<float> (64, 0.0f)), TR (kMixTracks, std::vector<float> (64, 0.0f));
        for (int t : heard) { TL[(size_t) t][0] = (float) (1 << t); TR[(size_t) t][0] = (float) (1 << t); }   // (a muted track plays nothing - the Player's part)
        float* pl[kMixTracks]; float* pr[kMixTracks];
        for (int t = 0; t < kMixTracks; ++t) { pl[t] = TL[(size_t) t].data(); pr[t] = TR[(size_t) t].data(); }
        std::vector<float> oL (64), oR (64);
        mx.process (mm, pl, pr, kMixTracks, nullptr, nullptr, oL.data(), oR.data(), 64, 120.0);
        const bool right = heard == c.heard && std::abs (oL[0] - c.out) < 1e-4f;
        ok += right;
        std::string hs; for (int t : heard) hs += " " + std::to_string (t + 1);
        std::printf ("  %-78s heard:%-12s out %5.1f (want %5.1f) %s\n", c.name, hs.empty() ? " none" : hs.c_str(), oL[0], c.out, right ? "ok" : "WRONG");
    }
    std::printf ("  %d of %d cases right\n", ok, (int) cases.size());
    CHECK (ok == (int) cases.size());
    // the planted control: a rule that doesn't follow the routing (only soloed tracks heard - a group's SOLO reaching nothing) must fail the table
    {
        int oldRight = 0;
        for (const auto& c : cases)
        {
            MixerSettings mm = m; MuteSolo ms; c.act (ms, mm);
            std::vector<int> heard;
            for (int t = 0; t < 6; ++t) if (! ms.trackMute[t] && (! ms.anySolo() || ms.trackSolo[t])) heard.push_back (t);
            oldRight += heard == c.heard;
        }
        std::printf ("  planted control (SOLO not following the groups): %d of %d cases right - %s\n", oldRight, (int) cases.size(), oldRight < (int) cases.size() ? "caught" : "NOT CAUGHT");
        CHECK (oldRight < (int) cases.size());
    }
}


// ---- (mixer stages 10 / 11; item 39; CP10 review s2-3) ONE set of meters for every view, heard when it's shown: each channel at one
// point (a track after its strip, a group / return after its fader, the output); a track's input kept apart (an overload inside a channel
// shown, not mistaken for one at its output); each value placed on the output's clock - a meter lights with the sound it measures, not
// ahead of it by the delay compensation still to come (planted control: the old per-block meter leads the sound) (PRV_ONLY=meters)
static void testSharedMeters()
{
    std::printf ("\n== mixer stages 10 / 11: shared meters - one point per channel, an input overload apart, lined up with what's heard\n");
    struct GainFx : Effect
    {
        float g; explicit GainFx (float x) : g (x) {}
        void prepare (double) override {} void reset() override {}
        void process (float* L, float* R, int n, const float*, double) override { for (int i = 0; i < n; ++i) { L[i] *= g; R[i] *= g; } }
    };
    auto song = std::make_unique<Song> (makeSong());
    for (auto& b : song->blocks) for (int l = 0; l < b.lines; ++l) for (int t = 0; t < kMaxTracks; ++t) b.at (l, t) = Cell {};
    song->blocks[0].at (4, 0) = Cell { 25, 1, 0, 0 };   // (one held note on track 1, from line 4)
    auto& m = song->mixer;
    for (auto& r : m.ret) for (auto& x : r.inserts) x = FxSlot {};
    // track 1: instrument 1's own insert x4 (the track's input over 0 dBFS), its strip's insert x0.1 (its output well under), -6 dB fader;
    // the master's insert 8 a plug-in 2400 samples late
    auto plug = [] (FxSlot& sl, const char* key) { sl = FxSlot {}; sl.type = FxType::Plugin; sl.pluginKey = key; sl.pluginName = key; };
    plug (m.inst[0][3], "x4"); plug (m.ch[0].inserts[7], "x0.1"); plug (m.master.inserts[7], "late");
    m.ch[0].volumeDb = -6.0f;
    auto p = std::make_unique<Player>(); p->setSampleRate (48000); p->setSong (song.get());
    p->mixer().pluginFactory = [] (int, const FxSlot& s, double) -> std::unique_ptr<Effect>
    {
        if (s.pluginKey == "late") return std::make_unique<LateFx> (2400);
        return std::make_unique<GainFx> (s.pluginKey == "x4" ? 4.0f : 0.1f);
    };
    p->mixer().syncEffectsNow (song->mixer);
    p->playBlock (0);
    const int n = 256;
    std::vector<float> L (n), R (n);
    int64_t prev = 0;
    int firstMeter = -1, firstOut = -1, firstOldMeter = -1;
    float maxTrack = 0, maxStripPeak = 0, maxIn = 0;
    for (int b = 0; b < 200; ++b)
    {
        p->render (L.data(), R.data(), n);
        const int64_t now = p->sampleClock();
        const auto hm = p->meterSpan (prev, now);   // (offline: the output's clock is the sample clock)
        prev = now;
        float out = 0; for (int i = 0; i < n; ++i) out = std::max (out, std::abs (L[(size_t) i]));
        if (firstOut < 0 && out > 1e-3f) firstOut = b;
        if (firstMeter < 0 && hm.track[0] > 1e-3f) firstMeter = b;
        if (firstOldMeter < 0 && p->mixer().trackPeak[0].load() > 1e-3f) firstOldMeter = b;   // (the old meter: this block's peak as it is rendered)
        maxStripPeak = std::max (maxStripPeak, p->mixer().trackPeak[0].exchange (0.0f));
        maxTrack = std::max (maxTrack, hm.track[0]); maxIn = std::max (maxIn, hm.trackIn[0]);
    }
    // (the tail of the last blocks: what's still to be heard)
    for (int b = 0; b < 20; ++b) { p->render (L.data(), R.data(), n); const int64_t now = p->sampleClock(); const auto hm = p->meterSpan (prev, now); prev = now; maxTrack = std::max (maxTrack, hm.track[0]); maxIn = std::max (maxIn, hm.trackIn[0]); }
    std::printf ("  track 1: input peak %.2f (over 0 dBFS: shown apart), output after its strip %.3f; the mixer strip's own peak %.3f (the same point: %s)\n",
                 maxIn, maxTrack, maxStripPeak, std::abs (maxTrack - maxStripPeak) < 1e-6f ? "yes" : "NO");
    CHECK (maxIn > 1.0f && maxTrack < 0.5f && maxTrack > 0.01f && std::abs (maxTrack - maxStripPeak) < 1e-6f);
    std::printf ("  the master 2400 samples late: the sound first heard in block %d, the shared track meter lit in block %d, the old meter in block %d\n", firstOut, firstMeter, firstOldMeter);
    CHECK (firstOut >= 0 && firstMeter == firstOut);
    // planted control: the old meter (lit as rendered) leads the sound by the master's 2400 samples (~9 blocks of 256) - the check above would fail
    CHECK (firstOldMeter >= 0 && firstOut - firstOldMeter >= 8);
    std::printf ("  planted control (the old meter): %d blocks ahead of the sound - %s\n", firstOut - firstOldMeter, firstOut - firstOldMeter >= 8 ? "caught" : "NOT CAUGHT");
    // a group's meter after its fader, a muted track reads nothing, meters stamped every chunk
    {
        auto sg = std::make_unique<Song> (makeSong());
        for (auto& r : sg->mixer.ret) for (auto& x : r.inserts) x = FxSlot {};
        CHECK (mixroute::setTrackDest (sg->mixer, 0, 1) && mixroute::setTrackDest (sg->mixer, 1, 1));
        sg->mixer.group[0].volumeDb = -60.0f;   // (the group's fader down: its meter, after it, silent)
        auto q = std::make_unique<Player>(); q->setSampleRate (48000); q->setSong (sg.get()); q->mixer().syncEffectsNow (sg->mixer); q->playBlock (0);
        q->mute[1] = true;
        int64_t pv = 0; float g0 = 0, t0 = 0, t1 = 0;
        const uint64_t before = q->meterStamps();
        for (int b = 0; b < 100; ++b) { q->render (L.data(), R.data(), n); const auto hm = q->meterSpan (pv, q->sampleClock()); pv = q->sampleClock(); g0 = std::max (g0, hm.group[0]); t0 = std::max (t0, hm.track[0]); t1 = std::max (t1, hm.track[1]); }
        const uint64_t stamps = q->meterStamps() - before;
        std::printf ("  group 1 (fader -60 dB) meter %.4f; track 1 %.3f; track 2 (muted) %.4f; chunks stamped %llu of 100\n", g0, t0, t1, (unsigned long long) stamps);
        CHECK (g0 == 0.0f && t0 > 0.01f && t1 == 0.0f && stamps == 100);
    }
}


// ---- (mixer stages 12 / 13; CP10 review s2) automation and modulation reach the new slots - a group's insert, a track's 8th, the master's
// 8th, an instrument's 4th - and stay with their effect (FX ids) through a move into a new slot (PRV_ONLY=stage12; the full song saved and
// reopened: FileTest COMPAT-016)
static void testNewSlotTargets()
{
    std::printf ("\n== mixer stages 12 / 13: automation and modulation on the new slots, following their effect\n");
    struct Pos { const char* name; int slot; bool group; };
    const Pos pos[] = { { "group 3 insert 8", groupSlot (2, 7), true }, { "track 1 insert 8", trackSlot (0, 7), false }, { "master insert 8", masterSlot (7), false } };
    int autoOk = 0, modOk = 0;
    for (const auto& ps : pos)
    {
        MixerEngine mx; mx.prepare (48000);
        MixerSettings m;
        initFxSlot (m.slot (ps.slot), FxType::Filter);
        if (ps.group) CHECK (mixroute::setTrackDest (m, 0, slotPlace (ps.slot).index + 1));
        mx.syncEffectsNow (m);
        std::vector<float> a (256, 0.1f), b (256, 0.1f), oL (256), oR (256);
        float* tl[1] = { a.data() }; float* tr[1] = { b.data() };
        // automation: the control as the lane sets it
        mx.setAutomation (ps.slot, 0, 0.123f);
        mx.process (m, tl, tr, 1, nullptr, nullptr, oL.data(), oR.data(), 256, 120.0);
        autoOk += std::abs (mx.uiFxEff[ps.slot][0].load() - 0.123f) < 1e-6f;
        // modulation: an LFO routed there moves it from its setting
        MixerEngine mx2; mx2.prepare (48000);
        MixerSettings m2 = m;
        initModulator (m2.mods.mod[0], ModSource::Lfo);
        m2.mods.mod[0].route[0] = { ps.slot, 0, 0.8f, 0.5f, "X" };
        mx2.syncEffectsNow (m2);
        float lo = 1.0f, hi = 0.0f;
        for (int k = 0; k < 200; ++k)
        {
            std::fill (a.begin(), a.end(), 0.1f); std::fill (b.begin(), b.end(), 0.1f);
            mx2.process (m2, tl, tr, 1, nullptr, nullptr, oL.data(), oR.data(), 256, 120.0);
            const float v = mx2.uiFxEff[ps.slot][0].load(); lo = std::min (lo, v); hi = std::max (hi, v);
        }
        modOk += hi - lo > 0.1f;
        std::printf ("  %s: automated to %.3f (want 0.123); modulated %.3f .. %.3f\n", ps.name, mx.uiFxEff[ps.slot][0].load(), lo, hi);
    }
    CHECK (autoOk == 3 && modOk == 3);
    // an instrument's 4th insert automated (the instrument's chain)
    {
        MixerEngine mx; mx.prepare (48000);
        MixerSettings m; initFxSlot (m.inst[2][3], FxType::Filter);
        mx.syncEffectsNow (m);
        std::vector<float> a (256, 0.1f), b (256, 0.1f);
        mx.setAutomation (instrumentSlot (2, 3), 0, 0.321f);
        mx.processInstrument (m, 2, a.data(), b.data(), 256, 120.0);
        std::printf ("  instrument 03 insert 4: automated to %.3f\n", mx.uiFxEff[instrumentSlot (2, 3)][0].load());
        CHECK (std::abs (mx.uiFxEff[instrumentSlot (2, 3)][0].load() - 0.321f) < 1e-6f);
    }
    // a lane and a route follow their effect moved from an old slot into a new one (ids), and stay away from a new effect put where it was
    {
        Song sg;
        initFxSlot (sg.mixer.slot (trackSlot (1, 0)), FxType::Delay);
        AutoLane l; l.target = trackSlot (1, 0); l.param = 2; l.points = { AutoPoint { 0.0f, 0.5f, 0.0f } };
        sg.blocks[0].lanes.push_back (l);
        initModulator (sg.mixer.mods.mod[1], ModSource::Lfo);
        sg.mixer.mods.mod[1].route[0] = { trackSlot (1, 0), 1, 0.4f, 0.5f, "D" };
        fxid::ensure (sg);
        const uint32_t id = sg.mixer.slot (trackSlot (1, 0)).fxId;
        fxid::move (sg, trackSlot (1, 0), trackSlot (1, 6));
        initFxSlot (sg.mixer.slot (trackSlot (1, 0)), FxType::Chorus);
        fxid::ensure (sg);
        const bool follows = sg.blocks[0].lanes[0].target == trackSlot (1, 6) && sg.blocks[0].lanes[0].fxId == id && sg.mixer.mods.mod[1].route[0].target == trackSlot (1, 6)
                             && fxid::live (sg.mixer, trackSlot (1, 6), id) && sg.mixer.slot (trackSlot (1, 0)).fxId != id;
        std::printf ("  an effect moved from track 2 insert 1 to its insert 7: its lane and route with it, the new effect at insert 1 free of them: %s\n", follows ? "yes" : "NO");
        CHECK (follows);
    }
}


// ---- (CP11 review A) routing and latency CHANGED WHILE PLAYING, the whole transition captured (no sample discarded): tracks moving between
// groups and to the master, a group between parents, nested restructuring, a plug-in's latency rising and falling, a plug-in inserted,
// replaced and removed, PERFORMANCE in and out, undo / redo of routing, routing switched off with audio in flight, a latent effect
// bypassed and back, a group left with its tail. Every case runs
//  - once per impulse (each run holds that one uniquely sized impulse - a quiet one before, during and after each change, some in flight in
//    the compensation lines and plug-ins when it happens): it comes out in total weight exactly once (never more - no duplication; never
//    less - nothing missing - except where the change shortens the mix, which skips; defined), within its transition, and exactly on time
//    with nothing else when no change is near it (no stale audio);
//  - with a continuous tone on every track it uses: no step between samples larger than the tones' own plus what the fades allow;
//  - planted controls: everything switching at once (the pre-review hard switch: a click), and a latent effect's BYPASS line and pipeline
//    not kept current (stale audio). The defined behaviour: docs/engineering/MIXER_TRANSITIONS.md (PRV_ONLY=transitions)
namespace
{
    struct VarLateFx : Effect   // (a plug-in whose latency can change while it plays: its own pipeline pauses / skips, crossfaded)
    {
        int* lat; XLine d;
        explicit VarLateFx (int* l) : lat (l) { d.setMax (8192); }
        void prepare (double) override {} void reset() override { d.clear(); }
        void process (float* L, float* R, int n, const float*, double) override { d.process (L, R, n, *lat); }
        int latency() const override { return *lat; }
    };
    struct TailFx : Effect   // (a feedback echo: a tail that rings on after its input stops)
    {
        std::vector<float> hist = std::vector<float> (4096, 0.0f), histR = std::vector<float> (4096, 0.0f);
        int hw = 0;
        void prepare (double) override {} void reset() override { std::fill (hist.begin(), hist.end(), 0.0f); std::fill (histR.begin(), histR.end(), 0.0f); }
        void process (float* L, float* R, int n, const float*, double) override
        {
            for (int i = 0; i < n; ++i)   // y = x + 0.6 * y[n - 300]
            {
                L[i] += 0.6f * hist[(size_t) ((hw - 300) & 4095)]; R[i] += 0.6f * histR[(size_t) ((hw - 300) & 4095)];
                hist[(size_t) hw] = L[i]; histR[(size_t) hw] = R[i]; hw = (hw + 1) & 4095;
            }
        }
    };
}
static void testRoutingTransitions()
{
    std::printf ("\n== CP11 review A: routing and latency changed while playing - the whole transition, impulse by impulse and on a tone\n");
    constexpr int n = 256, kBlocks = 160;
    int latA = 100, latB = 400;   // (the variable plug-ins' latencies: the cases change them)
    struct Change { int block; std::function<void (MixerEngine&, MixerSettings&)> fn; };
    struct Case { const char* name; std::function<void (MixerSettings&)> setup; std::vector<Change> changes; std::vector<int> tracks; bool mayLose; };
    auto plugA = [] (FxSlot& sl) { sl = FxSlot {}; sl.type = FxType::Plugin; sl.pluginKey = "A"; sl.pluginName = "A"; };
    auto plugB = [] (FxSlot& sl) { sl = FxSlot {}; sl.type = FxType::Plugin; sl.pluginKey = "B"; sl.pluginName = "B"; };
    auto sync = [] (MixerEngine& mx, MixerSettings& mm) { mx.syncEffectsNow (mm); };
    const std::vector<Case> cases = {
        { "1 a track moves G1 (100) -> G2 (400) -> G1", [&] (MixerSettings& m) { mixroute::setTrackDest (m, 0, 1); plugA (m.group[0].inserts[0]); plugB (m.group[1].inserts[0]); mixroute::setTrackDest (m, 2, 2); },
          { { 40, [] (MixerEngine&, MixerSettings& m) { mixroute::setTrackDest (m, 0, 2); } }, { 100, [] (MixerEngine&, MixerSettings& m) { mixroute::setTrackDest (m, 0, 1); } } }, { 0, 1, 2 }, false },
        { "2 a track moves G1 (100) -> the master -> G1", [&] (MixerSettings& m) { mixroute::setTrackDest (m, 0, 1); plugA (m.group[0].inserts[0]); mixroute::setTrackDest (m, 2, 1); },
          { { 40, [] (MixerEngine&, MixerSettings& m) { mixroute::setTrackDest (m, 0, 0); } }, { 100, [] (MixerEngine&, MixerSettings& m) { mixroute::setTrackDest (m, 0, 1); } } }, { 0, 1, 2 }, false },
        { "3 a group moves between parents G1 (100) -> G2 (400) -> G1", [&] (MixerSettings& m) { mixroute::setTrackDest (m, 0, 3); mixroute::setGroupDest (m, 2, 1); plugA (m.group[0].inserts[0]); plugB (m.group[1].inserts[0]); mixroute::setTrackDest (m, 1, 1); },
          { { 40, [] (MixerEngine&, MixerSettings& m) { mixroute::setGroupDest (m, 2, 2); } }, { 100, [] (MixerEngine&, MixerSettings& m) { mixroute::setGroupDest (m, 2, 1); } } }, { 0, 1, 3 }, true },
        { "4 nested restructured (G2 -> G1 becomes G1 -> G2, and back)", [&] (MixerSettings& m) { mixroute::setTrackDest (m, 0, 2); mixroute::setGroupDest (m, 1, 1); plugA (m.group[0].inserts[0]); plugB (m.group[1].inserts[0]); mixroute::setTrackDest (m, 1, 1); },
          { { 40, [] (MixerEngine&, MixerSettings& m) { mixroute::setGroupDest (m, 1, 0); mixroute::setGroupDest (m, 0, 2); } }, { 100, [] (MixerEngine&, MixerSettings& m) { mixroute::setGroupDest (m, 0, 0); mixroute::setGroupDest (m, 1, 1); } } }, { 0, 1, 2 }, false },
        { "5 a plug-in's latency rises (G1: 100 -> 700)", [&] (MixerSettings& m) { mixroute::setTrackDest (m, 0, 1); plugA (m.group[0].inserts[0]); },
          { { 40, [&] (MixerEngine&, MixerSettings&) { latA = 700; } } }, { 0, 1 }, false },
        { "6 a plug-in's latency falls (G1: 700 -> 100)", [&] (MixerSettings& m) { latA = 700; mixroute::setTrackDest (m, 0, 1); plugA (m.group[0].inserts[0]); },
          { { 40, [&] (MixerEngine&, MixerSettings&) { latA = 100; } } }, { 0, 1 }, true },
        { "7 a plug-in inserted (track 1, 400), replaced (100), removed", [&] (MixerSettings&) {},
          { { 40, [plugB] (MixerEngine&, MixerSettings& m) { plugB (m.ch[0].inserts[7]); } }, { 80, [plugA] (MixerEngine&, MixerSettings& m) { plugA (m.ch[0].inserts[7]); } },
            { 120, [] (MixerEngine&, MixerSettings& m) { m.ch[0].inserts[7] = FxSlot {}; } } }, { 0, 1 }, true },
        { "8 PERFORMANCE: G1's 400 taken out, put back", [&] (MixerSettings& m) { mixroute::setTrackDest (m, 0, 1); plugB (m.group[0].inserts[2]); },
          { { 40, [] (MixerEngine& mx, MixerSettings&) { bool sk[kTotalSlots] {}; sk[groupSlot (0, 2)] = true; mx.setPerformanceSkip (sk); } },
            { 100, [] (MixerEngine& mx, MixerSettings&) { mx.setPerformanceSkip (nullptr); } } }, { 0, 1 }, true },
        { "9 undo / redo of a move (G1 (100) <-> G2 (400), four times)", [&] (MixerSettings& m) { mixroute::setTrackDest (m, 0, 1); plugA (m.group[0].inserts[0]); plugB (m.group[1].inserts[0]); mixroute::setTrackDest (m, 2, 2); },
          { { 30, [] (MixerEngine&, MixerSettings& m) { mixroute::setTrackDest (m, 0, 2); } }, { 60, [] (MixerEngine&, MixerSettings& m) { mixroute::setTrackDest (m, 0, 1); } },
            { 90, [] (MixerEngine&, MixerSettings& m) { mixroute::setTrackDest (m, 0, 2); } }, { 120, [] (MixerEngine&, MixerSettings& m) { mixroute::setTrackDest (m, 0, 1); } } }, { 0, 1, 2 }, false },
        { "10 routing switched off with audio in flight (G1 400), then on", [&] (MixerSettings& m) { mixroute::setTrackDest (m, 0, 1); plugB (m.group[0].inserts[0]); },
          { { 40, [] (MixerEngine&, MixerSettings& m) { mixroute::setTrackDest (m, 0, 0); } }, { 100, [] (MixerEngine&, MixerSettings& m) { mixroute::setTrackDest (m, 0, 1); } } }, { 0, 1 }, true },
        { "11 a latent effect bypassed and back (track 2, 400)", [&] (MixerSettings& m) { plugB (m.ch[1].inserts[0]); },
          { { 40, [] (MixerEngine&, MixerSettings& m) { m.ch[1].inserts[0].bypass = true; } }, { 70, [] (MixerEngine&, MixerSettings& m) { m.ch[1].inserts[0].bypass = false; } },
            { 100, [] (MixerEngine&, MixerSettings& m) { m.ch[1].inserts[0].bypass = true; } } }, { 0, 1 }, false },
    };
    // one run: the output (left), the total latency per block; plants: 1 everything at once, 2 the BYPASS line / pipeline stale
    auto run = [&] (const Case& c, int plant, int impTrack, int impAt, float amp, bool tone, std::vector<float>& out, std::vector<int>& totalAt, long& allocs)
    {
        latA = 100; latB = 400;
        MixerEngine mx; mx.prepare (48000);
        mx.pluginFactory = [&] (int, const FxSlot& sl, double) -> std::unique_ptr<Effect> { return std::make_unique<VarLateFx> (sl.pluginKey == "A" ? &latA : &latB); };
        mx.plantRoute = plant == 1 ? 3 : 0; mx.plantSlotFade = plant == 1; mx.plantBypassFeed = plant == 2;
        MixerSettings m;
        for (auto& r : m.ret) for (auto& x : r.inserts) x = FxSlot {};
        c.setup (m);
        sync (mx, m);
        out.clear(); totalAt.clear();
        std::vector<std::vector<float>> TL (kMixTracks, std::vector<float> (n)), TR (kMixTracks, std::vector<float> (n));
        float* pl[kMixTracks]; float* pr[kMixTracks];
        for (int t = 0; t < kMixTracks; ++t) { pl[t] = TL[(size_t) t].data(); pr[t] = TR[(size_t) t].data(); }
        std::vector<float> oL (n), oR (n);
        for (int b = 0; b < kBlocks; ++b)
        {
            for (const auto& ch : c.changes) if (ch.block == b) { ch.fn (mx, m); sync (mx, m); }
            for (int t = 0; t < kMixTracks; ++t) { std::fill (TL[(size_t) t].begin(), TL[(size_t) t].end(), 0.0f); std::fill (TR[(size_t) t].begin(), TR[(size_t) t].end(), 0.0f); }
            for (int i = 0; i < n; ++i)
            {
                const int at = b * n + i;
                if (! tone && at == impAt) { TL[(size_t) impTrack][(size_t) i] = amp; TR[(size_t) impTrack][(size_t) i] = amp; }
                if (tone) for (int t : c.tracks) { const float v = 0.25f * (float) std::sin (2.0 * 3.14159265358979 * 220.0 * at / 48000.0); TL[(size_t) t][(size_t) i] = v; TR[(size_t) t][(size_t) i] = v; }
            }
            gTestAllocs = 0; tAllocCount = true;
            mx.process (m, pl, pr, kMixTracks, nullptr, nullptr, oL.data(), oR.data(), n, 120.0);
            tAllocCount = false; allocs += gTestAllocs.load();
            out.insert (out.end(), oL.begin(), oL.end());
            totalAt.push_back (mx.totalLatency());
        }
    };
    int casesOk = 0, plantsCaught = 0, plants = 0, impulsesAll = 0;
    long allocs = 0;
    std::vector<float> out, ref; std::vector<int> totalAt;
    for (const auto& c : cases)
    {
        // the impulses: one every 2400 samples (walking phase, the tracks in turn), and around each change - some in flight when it happens
        std::vector<int> ats;
        for (int k = 0; k * 2400 + 211 < kBlocks * n - 4000; ++k) ats.push_back (k * 2400 + (k * 37) % 211);
        for (const auto& ch : c.changes) for (int d : { -650, -300, -100, -1, 0, 50, 200, 300, 600 }) ats.push_back (ch.block * n + d);
        int whole = 0, split = 0, skipped = 0, steadyOk = 0, steady = 0, dup = 0, stale = 0, missing = 0, plantFeedBad = 0;
        for (size_t e = 0; e < ats.size(); ++e)
        {
            const int s0 = ats[e], track = c.tracks[e % c.tracks.size()];
            const float a = 0.3f + 0.001f * (float) e;   // (each its own size)
            for (int plant : { 0, 2 })
            {
                run (c, plant, track, s0, a, false, out, totalAt, allocs);
                double sum = 0; int spikes = 0, firstAt = -1, lastAt = -1;
                for (int q = 0; q < (int) out.size(); ++q) if (std::abs (out[(size_t) q]) > 1e-7f) { sum += std::abs (out[(size_t) q]); ++spikes; if (firstAt < 0) firstAt = q; lastAt = q; }
                bool near = false; int maxT = 0;
                for (const auto& ch : c.changes) near = near || (s0 >= ch.block * n - 1200 && s0 <= ch.block * n + XLine::kEdge + 1200);
                for (int T : totalAt) maxT = std::max (maxT, T);
                const int T0 = totalAt[(size_t) (s0 / n)];
                const bool wholeSum = std::abs (sum - a) < a * 2e-4;
                const bool wrongTime = firstAt >= 0 && (firstAt < s0 || lastAt > s0 + maxT + 2 * XLine::kEdge + 1000);
                bool good;
                if (! near) good = spikes == 1 && firstAt == s0 + T0 && wholeSum;
                else good = ! wrongTime && sum <= a * 1.0002 && (wholeSum || c.mayLose);
                if (plant == 2) { plantFeedBad += ! good; continue; }
                ++impulsesAll;
                if (! near) { ++steady; steadyOk += good; if (! good) { if (sum > a * 1.0002) ++dup; else if (sum < a * 0.9998) ++missing; else ++stale; } }
                if (near && plant == 0 && std::getenv ("PRV_TRANS_SPIKES")) { std::printf ("    (%s: impulse at %d (T %d -> %d):", c.name, s0, T0, totalAt.back()); for (int q = 0; q < (int) out.size(); ++q) if (std::abs (out[(size_t) q]) > 1e-7f) std::printf (" %+d:%.3f", q - s0, out[(size_t) q] / a); std::printf (")\n"); }
                if (! good && std::getenv ("PRV_TRANS_DEBUG")) std::printf ("    (impulse at %d on track %d: %d spikes from %d to %d, total %.5f of %.5f, expected at %d)\n", s0, track + 1, spikes, firstAt, lastAt, sum, a, s0 + T0);
                else
                {
                    if (sum > a * 1.0002) ++dup; else if (wrongTime) ++stale; else if (wholeSum) ++(spikes == 1 ? whole : split); else if (c.mayLose) ++skipped; else ++missing;
                }
            }
        }
        const bool impOk = steadyOk == steady && dup == 0 && stale == 0 && missing == 0;
        const bool bypassCase = std::string (c.name).rfind ("11", 0) == 0;
        if (bypassCase) { ++plants; plantsCaught += plantFeedBad > 0; }
        std::printf ("  %-62s %2d impulses: steady %2d/%2d exact; at a change whole %d, split by its fades %d, skipped (%s) %d; duplicated %d, stale %d, missing %d%s\n",
                     c.name, (int) ats.size(), steadyOk, steady, whole, split, c.mayLose ? "a shorter mix" : "none allowed", skipped, dup, stale, missing,
                     bypassCase ? (plantFeedBad > 0 ? " | planted stale BYPASS line: caught" : " | planted stale BYPASS line: NOT CAUGHT") : "");
        // the tone: the largest step between samples; each track's tone can reach the output through two paths at once in a transition,
        // each fading at most pi / kEdge per sample - so the bound: tracks x (2 x its own step + its level x pi / kEdge)
        const double own = 0.25 * 2.0 * 3.14159265358979 * 220.0 / 48000.0;
        const double bound = (double) c.tracks.size() * (2.0 * own + 0.25 * 3.14159265358979 / XLine::kEdge);
        double worst[2] = { 0, 0 }; bool differs = false;
        for (int plant : { 0, 1 })
        {
            run (c, plant, 0, -1, 0, true, out, totalAt, allocs);
            for (size_t q = 1; q < out.size(); ++q) worst[plant] = std::max (worst[plant], (double) std::abs (out[q] - out[q - 1]));
            if (plant == 0) ref = out;
            else for (size_t q = 0; q < out.size(); ++q) differs = differs || std::abs (out[q] - ref[q]) > 1e-3f;
        }
        if (std::getenv ("PRV_TRANS_DEBUG"))
        {
            run (c, 0, 0, -1, 0, true, out, totalAt, allocs);
            size_t wq = 1; for (size_t q = 1; q < out.size(); ++q) if (std::abs (out[q] - out[q - 1]) > std::abs (out[wq] - out[wq - 1])) wq = q;
            std::printf ("    (largest step at sample %d: block %d + %d)\n", (int) wq, (int) wq / n, (int) wq % n);
        }
        const bool toneOk = worst[0] <= bound;
        if (differs) { ++plants; plantsCaught += worst[1] > bound; }
        std::printf ("  %-62s tone: largest step %.4f (allowed %.4f)%s; planted hard switch %.4f%s\n", "", worst[0], bound, toneOk ? "" : " - CLICK",
                     worst[1], differs ? (worst[1] > bound ? " - caught" : " - NOT CAUGHT") : " (the same here: nothing to switch)");
        casesOk += impOk && toneOk;
    }
    std::printf ("  %d of %d cases right (%d impulse runs, each analysed whole); planted controls caught %d of %d; allocations while processing %ld\n",
                 casesOk, (int) cases.size(), impulsesAll, plantsCaught, plants, allocs);
    CHECK (casesOk == (int) cases.size());
    CHECK (plants >= 6 && plantsCaught == plants);
    CHECK (allocs == 0);

    // 12. a group left with its tail: G1 (a feedback echo) fed by track 1; track 1 moved to the master - G1's echoes ring on and die away
    {
        MixerEngine mx; mx.prepare (48000);
        mx.pluginFactory = [] (int, const FxSlot&, double) -> std::unique_ptr<Effect> { return std::make_unique<TailFx>(); };
        MixerSettings m; for (auto& r : m.ret) for (auto& x : r.inserts) x = FxSlot {};
        CHECK (mixroute::setTrackDest (m, 0, 1));
        auto& sl = m.group[0].inserts[0]; sl.type = FxType::Plugin; sl.pluginKey = "tail"; sl.pluginName = "TAIL";
        mx.syncEffectsNow (m);
        std::vector<std::vector<float>> TL (kMixTracks, std::vector<float> (n, 0.0f)), TR (kMixTracks, std::vector<float> (n, 0.0f));
        float* pl[kMixTracks]; float* pr[kMixTracks];
        for (int t = 0; t < kMixTracks; ++t) { pl[t] = TL[(size_t) t].data(); pr[t] = TR[(size_t) t].data(); }
        std::vector<float> oL (n), oR (n), echoes;
        TL[0][10] = 1.0f; TR[0][10] = 1.0f;
        mx.process (m, pl, pr, kMixTracks, nullptr, nullptr, oL.data(), oR.data(), n, 120.0);
        TL[0][10] = 0.0f; TR[0][10] = 0.0f;
        mixroute::setTrackDest (m, 0, 0);   // (G1 fed by nothing now)
        for (int b = 0; b < 20; ++b) { mx.process (m, pl, pr, kMixTracks, nullptr, nullptr, oL.data(), oR.data(), n, 120.0); echoes.insert (echoes.end(), oL.begin(), oL.end()); }
        std::vector<float> peaks;
        for (size_t q = 0; q < echoes.size(); ++q) if (std::abs (echoes[q]) > 1e-4f) peaks.push_back (std::abs (echoes[q]));
        std::printf ("  12. a group left with its tail: after the track moved its echoes ring on -");
        for (size_t k = 0; k < peaks.size() && k < 6; ++k) std::printf (" %.4f", peaks[k]);
        std::printf (" (0.6, 0.36, 0.216, ... : they die away as they would have)\n");
        CHECK (peaks.size() >= 6 && std::abs (peaks[0] - 0.6f) < 1e-4f && std::abs (peaks[1] - 0.36f) < 1e-4f && std::abs (peaks[2] - 0.216f) < 1e-4f);
    }
}

// ---- (CP12 review A) RAPID changes while playing: routing every block, undo / redo bursts every 64 samples, plug-in latencies changing every
// block, several groups re-parented at once, PERFORMANCE in and out every block, everything together - each change arriving before the
// last one's crossfade has finished, high-latency plug-ins with audio still in flight. The lines' 8 taps run out: changes then wait (never a
// tap dropped). Per impulse (one run each): never more than once (no duplication), nowhere outside its transition (no stale audio), whole
// unless a latency fell (a defined skip), exactly on time once the storm is over; per tone: no click (second difference within what the
// fades allow); every run twice - identical (deterministic); capacity actually reached (deferrals counted); no allocation. Planted control:
// the old capacity rule (the oldest tap dropped) - caught (PRV_ONLY=transitionstress)
static void testTransitionStress()
{
    std::printf ("\n== CP12 review A: rapid routing and latency changes - transition capacity, deterministic waiting, no stale / doubled / dropped audio\n");
    int latA = 2000, latB = 700;
    struct Case { const char* name; int n; std::function<void (MixerSettings&)> setup; std::function<void (int, MixerEngine&, MixerSettings&)> each; std::vector<int> tracks; bool mayLose; };
    auto plug = [] (FxSlot& sl, const char* k) { sl = FxSlot {}; sl.type = FxType::Plugin; sl.pluginKey = k; sl.pluginName = k; };
    constexpr int kStorm = 48;   // (blocks of changes; then quiet)
    const std::vector<Case> cases = {
        { "S1 a track re-routed every block (G1 2000 / G2 700 / master)", 256,
          [&] (MixerSettings& m) { mixroute::setTrackDest (m, 0, 1); plug (m.group[0].inserts[0], "A"); plug (m.group[1].inserts[0], "B"); mixroute::setTrackDest (m, 2, 1); mixroute::setTrackDest (m, 3, 2); },
          [] (int b, MixerEngine&, MixerSettings& m) { if (b >= 8 && b < 8 + kStorm) mixroute::setTrackDest (m, 0, (b % 3)); }, { 0, 1, 2, 3 }, false },
        { "S2 undo / redo burst every 64 samples (G1 <-> G2)", 64,
          [&] (MixerSettings& m) { mixroute::setTrackDest (m, 0, 1); plug (m.group[0].inserts[0], "A"); plug (m.group[1].inserts[0], "B"); mixroute::setTrackDest (m, 2, 1); mixroute::setTrackDest (m, 3, 2); },
          [] (int b, MixerEngine&, MixerSettings& m) { if (b >= 32 && b < 32 + 4 * kStorm) mixroute::setTrackDest (m, 0, 1 + (b & 1)); }, { 0, 1, 2 }, false },
        { "S3 a plug-in's latency changed every block (2000 / 100 / 1500 / 50)", 256,
          [&] (MixerSettings& m) { mixroute::setTrackDest (m, 0, 1); plug (m.group[0].inserts[0], "A"); },
          [&] (int b, MixerEngine&, MixerSettings&) { static const int l[] = { 2000, 100, 1500, 50 }; if (b >= 8 && b < 8 + kStorm) latA = l[b % 4]; }, { 0, 1 }, true },
        { "S4 three groups re-parented at once, every block", 256,
          [&] (MixerSettings& m) { mixroute::setTrackDest (m, 0, 3); mixroute::setTrackDest (m, 1, 4); mixroute::setGroupDest (m, 2, 1); mixroute::setGroupDest (m, 3, 2);
                                   plug (m.group[0].inserts[0], "A"); plug (m.group[1].inserts[0], "B"); mixroute::setTrackDest (m, 2, 1); mixroute::setTrackDest (m, 3, 2); },
          [] (int b, MixerEngine&, MixerSettings& m)
          {
              if (b < 8 || b >= 8 + kStorm) return;
              const int k = b % 4;
              mixroute::setGroupDest (m, 2, k == 0 ? 1 : k == 1 ? 2 : k == 2 ? 0 : 1);
              mixroute::setGroupDest (m, 3, k == 0 ? 2 : k == 1 ? 0 : k == 2 ? 1 : 2);
              mixroute::setTrackDest (m, 0, 3 + (k & 1));
          }, { 0, 1, 2, 3 }, false },
        { "S7 a 2000-sample group re-parented every block (master / G5)", 256,
          [&] (MixerSettings& m) { mixroute::setTrackDest (m, 0, 1); plug (m.group[0].inserts[0], "A"); mixroute::setTrackDest (m, 1, 5); mixroute::setTrackDest (m, 2, 2); plug (m.group[1].inserts[0], "B"); },
          [] (int b, MixerEngine&, MixerSettings& m) { if (b >= 8 && b < 8 + kStorm) mixroute::setGroupDest (m, 0, (b & 1) ? 5 : 0); }, { 0, 1, 2 }, false },
        { "S8 a track's plug-in replaced every block (2000 <-> 700), re-synced each block", 256,
          [&] (MixerSettings& m) { plug (m.ch[0].inserts[0], "A"); },
          [&] (int b, MixerEngine& mx, MixerSettings& m) { if (b >= 8 && b < 8 + kStorm) { plug (m.ch[0].inserts[0], (b & 1) ? "B" : "A"); } mx.syncEffectsNow (m); }, { 0, 1 }, true },
        { "S5 PERFORMANCE in and out every block (two latent effects)", 256,
          [&] (MixerSettings& m) { mixroute::setTrackDest (m, 0, 1); plug (m.group[0].inserts[0], "A"); plug (m.ch[1].inserts[0], "B"); },
          [] (int b, MixerEngine& mx, MixerSettings&)
          {
              if (b < 8 || b >= 8 + kStorm) return;
              bool sk[kTotalSlots] {}; sk[groupSlot (0, 0)] = (b & 1) != 0; sk[trackSlot (1, 0)] = (b % 3) == 0; mx.setPerformanceSkip (sk);
          }, { 0, 1, 2 }, true },
        { "S6 everything at once (routing, latency, groups, PERFORMANCE)", 256,
          [&] (MixerSettings& m) { mixroute::setTrackDest (m, 0, 1); mixroute::setTrackDest (m, 1, 3); mixroute::setGroupDest (m, 2, 2);
                                   plug (m.group[0].inserts[0], "A"); plug (m.group[1].inserts[0], "B"); mixroute::setTrackDest (m, 2, 2); },
          [&] (int b, MixerEngine& mx, MixerSettings& m)
          {
              if (b < 8 || b >= 8 + kStorm) return;
              mixroute::setTrackDest (m, 0, b % 3);
              mixroute::setGroupDest (m, 2, 1 + (b & 1));
              mixroute::setGroupDest (m, 0, (b % 4) == 2 ? 5 : 0);   // (G1, 2000 late at first, re-parented too)
              static const int l[] = { 2000, 300, 900 }; latA = l[b % 3];
              bool sk[kTotalSlots] {}; sk[groupSlot (1, 0)] = (b % 4) == 1; mx.setPerformanceSkip (sk);
          }, { 0, 1, 2 }, true },
    };
    struct Out { std::vector<float> L; std::vector<int> T; long allocs = 0; MixerEngine::TransitionStats st; int drops = 0; };
    auto run = [&] (const Case& c, bool plant, int impTrack, int impAt, float amp, bool tone) -> Out
    {
        latA = 2000; latB = 700;
        Out o;
        MixerEngine mx; mx.prepare (48000);
        mx.pluginFactory = [&] (int, const FxSlot& sl, double) -> std::unique_ptr<Effect> { return std::make_unique<VarLateFx> (sl.pluginKey == "A" ? &latA : &latB); };
        mx.plantDropOldest = plant; mx.plantCutFades = plant;
        MixerSettings m;
        for (auto& r : m.ret) for (auto& x : r.inserts) x = FxSlot {};
        c.setup (m);
        mx.syncEffectsNow (m);
        const int n = c.n, blocks = (c.n == 64 ? 4 : 1) * (8 + kStorm + 60);
        std::vector<std::vector<float>> TL (kMixTracks, std::vector<float> ((size_t) n)), TR (kMixTracks, std::vector<float> ((size_t) n));
        float* pl[kMixTracks]; float* pr[kMixTracks];
        for (int t = 0; t < kMixTracks; ++t) { pl[t] = TL[(size_t) t].data(); pr[t] = TR[(size_t) t].data(); }
        std::vector<float> oL ((size_t) n), oR ((size_t) n);
        for (int b = 0; b < blocks; ++b)
        {
            c.each (b, mx, m);
            for (int t = 0; t < kMixTracks; ++t) { std::fill (TL[(size_t) t].begin(), TL[(size_t) t].end(), 0.0f); std::fill (TR[(size_t) t].begin(), TR[(size_t) t].end(), 0.0f); }
            for (int i = 0; i < n; ++i)
            {
                const int at = b * n + i;
                if (! tone && at == impAt) { TL[(size_t) impTrack][(size_t) i] = amp; TR[(size_t) impTrack][(size_t) i] = amp; }
                // (the tone fades in over its first 1024 samples: its own start is no click to find)
                if (tone) for (int t : c.tracks) { const float v = 0.25f * (float) std::sin (2.0 * 3.14159265358979 * 220.0 * at / 48000.0) * (at < 1024 ? 0.5f - 0.5f * (float) std::cos (3.14159265358979 * at / 1024.0) : 1.0f); TL[(size_t) t][(size_t) i] = v; TR[(size_t) t][(size_t) i] = v; }
            }
            gTestAllocs = 0; tAllocCount = true;
            mx.process (m, pl, pr, kMixTracks, nullptr, nullptr, oL.data(), oR.data(), n, 120.0);
            tAllocCount = false; o.allocs += gTestAllocs.load();
            o.L.insert (o.L.end(), oL.begin(), oL.end());
            o.T.push_back (mx.totalLatency());
            if (std::getenv ("PRV_STRESS_TRACE") && tone && ! plant && std::string (c.name).rfind ("S8", 0) == 0 && b >= 7 && b <= 16)
                std::printf ("    [block %d: setting %s, effect latency %d, total %d, first %.4f last %.4f]\n", b, m.ch[0].inserts[0].pluginKey.c_str(),
                             mx.effectAt (trackSlot (0, 0)) ? mx.effectAt (trackSlot (0, 0))->latency() : -1, mx.totalLatency(), oL[0], oL[(size_t) n - 1]);
        }
        o.st = mx.transitionStats();
        return o;
    };
    int casesOk = 0, plantCaught = 0, plantsApplicable = 0, reached = 0; long allocs = 0;
    for (const auto& c : cases)
    {
        const int stormFrom = 8 * 256, stormTo = (8 + kStorm) * 256, end = (8 + kStorm + 60) * 256;
        std::vector<int> ats;
        for (int a = 1000; a < end - 6000; a += 997) ats.push_back (a);   // (through the storm and after, phases walking)
        int dup = 0, stale = 0, missing = 0, skipped = 0, lateOk = 0, late = 0, plantBad = 0, runs = 0;
        int64_t wait = 0; int deferrals = 0;
        for (size_t e = 0; e < ats.size(); ++e)
        {
            const int s0 = ats[e], track = c.tracks[e % c.tracks.size()];
            const float a = 0.3f + 0.001f * (float) e;
            for (int plant : { 0, 1 })
            {
                const auto o = run (c, plant == 1, track, s0, a, false);
                if (plant == 0) { allocs += o.allocs; wait = std::max (wait, o.st.longestWait); deferrals = std::max (deferrals, o.st.lineDeferrals + o.st.slotDeferrals); }
                double sum = 0; int spikes = 0, firstAt = -1, lastAt = -1;
                for (int q = 0; q < (int) o.L.size(); ++q) if (std::abs (o.L[(size_t) q]) > 1e-7f) { sum += std::abs (o.L[(size_t) q]); ++spikes; if (firstAt < 0) firstAt = q; lastAt = q; }
                const bool quiet = s0 > stormTo + 4000 + 2 * XLine::kEdge;   // (well after the storm: lines settled)
                const int T = o.T[(size_t) std::min ((int) o.T.size() - 1, s0 / c.n)];
                const bool wholeSum = std::abs (sum - a) < a * 2e-4;
                const bool wrongTime = firstAt >= 0 && (firstAt < s0 || lastAt > s0 + 2 * 2600 + (int) wait + 4 * XLine::kEdge + 1024);
                bool good = sum <= a * 1.0002 && ! wrongTime && (wholeSum || (c.mayLose && ! quiet));
                if (quiet) good = good && spikes == 1 && firstAt == s0 + T && wholeSum;
                if (plant == 1) { plantBad += ! good; continue; }
                ++runs;
                if (sum > a * 1.0002) ++dup; else if (wrongTime) ++stale; else if (! wholeSum && ! (c.mayLose && ! quiet)) ++missing; else if (! wholeSum) ++skipped;
                if (quiet) { ++late; lateOk += good; }
            }
        }
        // the tone: second differences (a click is a step) - within what every tap's tone and fades together allow
        const auto t1 = run (c, false, 0, -1, 0, true), t2 = run (c, false, 0, -1, 0, true), tp = run (c, true, 0, -1, 0, true);
        auto worst2 = [] (const std::vector<float>& y) { double w = 0; for (size_t q = 2; q < y.size(); ++q) w = std::max (w, (double) std::abs (y[q] - 2.0f * y[q - 1] + y[q - 2])); return w; };
        const double om = 2.0 * 3.14159265358979 * 220.0 / 48000.0, fe = 3.14159265358979 / XLine::kEdge;
        const double per = 0.25 * (om * om + fe * fe / 2.0 + 2.0 * om * fe / 2.0);   // (one copy: its curvature, its fade's, the cross term)
        const double bound = (double) c.tracks.size() * XLine::kTaps * per;
        const double w1 = worst2 (t1.L), wp = worst2 (tp.L);
        if (std::getenv ("PRV_STRESS_DEBUG"))
        {
            size_t wq = 2; for (size_t q = 2; q < t1.L.size(); ++q) if (std::abs (t1.L[q] - 2.0f * t1.L[q - 1] + t1.L[q - 2]) > std::abs (t1.L[wq] - 2.0f * t1.L[wq - 1] + t1.L[wq - 2])) wq = q;
            std::printf ("    (%s: worst at %d = block %d + %d:", c.name, (int) wq, (int) wq / c.n, (int) wq % c.n);
            for (size_t q = wq - 3; q <= wq + 2; ++q) std::printf (" %.5f", t1.L[q]);
            std::printf (")\n");
        }
        const bool same = t1.L == t2.L;
        const bool ok = dup == 0 && stale == 0 && missing == 0 && lateOk == late && late > 0 && w1 <= bound && same;
        casesOk += ok;
        const bool full = deferrals > 0;   // (the capacity reached: only there does the planted capacity rule differ)
        const bool caught = plantBad > 0 || wp > bound;
        if (full) { ++plantsApplicable; plantCaught += caught; reached += 1; }
        std::printf ("  %-62s %d runs: duplicated %d, stale %d, missing %d, skipped (%s) %d; after the storm exact %d/%d; changes that waited %d, longest wait %.1f ms;"
                     " tone: largest 2nd difference %.5f (allowed %.5f), twice identical %s%s | planted drop-oldest: %d runs wrong, 2nd difference %.4f - %s\n",
                     c.name, runs, dup, stale, missing, c.mayLose ? "a latency fell" : "none allowed", skipped, lateOk, late, deferrals, 1000.0 * (double) wait / 48000.0,
                     w1, bound, same ? "yes" : "NO", ok ? "" : " - WRONG", plantBad, wp, ! full ? "(capacity not reached here: the same)" : caught ? "caught" : "NOT CAUGHT");
    }
    std::printf ("  %d of %d cases right; capacity reached in %d cases, planted controls (the old rules) caught %d of %d there; allocations while processing %ld\n",
                 casesOk, (int) cases.size(), reached, plantCaught, plantsApplicable, allocs);
    CHECK (casesOk == (int) cases.size());
    CHECK (reached >= 3 && plantCaught == plantsApplicable);
    CHECK (allocs == 0);
}

// ---- (CP11 review B) the shared meters' history while the delays change: a track whose notes stop just as its route or latency changes -
// its sound still on its way is heard after the change, and its meter must show it then (the scan once ended at a newer chunk's smaller
// delay and missed it). Track 1's notes (two lines on, two off) through group 1's plug-in; at the changes: moved to the master and back
// (handovers), the plug-in's latency down and up, PERFORMANCE in and out, a second latent effect inserted, the transport stopped and
// started again, a jump back; render sizes 64 / 256 / 480 / 512 in turn. Every render: the meter over exactly that output (one screen
// frame) against the output itself - lit while heard, dark while silent; a meter chunk's own length of lit after the sound ends is its
// granularity. Around the latency changes alone (a pause / skip) a chunk on its way is shown at the delay it was measured with: allowed
// there, counted (MIXER_TRANSITIONS.md). Planted control: the old scan (PRV_ONLY=meterhistory)
// (CP15 review s4 / s5 / s8) THE ONE GRAPH, GROUP EQ, THE RETURNS' AND MASTER'S EQ (PRV_ONLY=graph):
//  - the rules: a circle refused wherever it would close - a group into itself, nested, through return A, through return B, through both
//    returns, a send raised, a group moved; a send moved by automation / modulation counts at zero; an unused zero send doesn't; valid()
//    refuses a planted circle
//  - a return into a group at unity sounds as it does into the master; the group's fader acts on it; mute on the return and on the group
//  - longest-path compensation at every merge: four latencies (a group, a return, the group the return goes into, the other return fed by
//    the first group's send) - one impulse arrives through all its paths at the same sample, with the track that goes straight out
//  - routing changes while playing: a return moved master -> group -> master under a tone (no step beyond the fades' bound, no allocation);
//    a send raised while the return's line still hands over into its group - held until it has, so nothing feeds back (planted: not held -
//    the impulse comes round again: caught)
//  - group EQ before the group's inserts (= the same EQ on the track feeding it; planted: after - differs); a return's and the master's EQ
//    heard; a song without any of it never takes the graph
static void testRoutingGraph()
{
    std::printf ("\n== CP15 review s4 / s5 / s8: the one graph (groups + returns), group EQ, the returns' and master's EQ\n");
    // ---- the rules
    {
        int refused = 0, tried = 0; std::string fails;
        auto expectRefused = [&] (const char* what, bool ok, const std::string& why)
        {
            ++tried;
            if (! ok && ! why.empty()) ++refused; else fails += std::string (" - ") + what + (ok ? ": ALLOWED" : ": no reason");
        };
        std::string why;
        { MixerSettings m; m.group[0].send[0] = 0.5f; why.clear(); expectRefused ("return A into group 1, which sends to it", mixroute::setReturnDest (m, 0, 1, &why), why); }
        { MixerSettings m; CHECK (mixroute::setGroupDest (m, 1, 1)); m.group[0].send[0] = 0.5f; why.clear();
          expectRefused ("nested: return A into group 2 (-> group 1 -> send A)", mixroute::setReturnDest (m, 0, 2, &why), why); }
        { MixerSettings m; m.group[2].send[1] = 0.4f; why.clear(); expectRefused ("return B into group 3, which sends to it", mixroute::setReturnDest (m, 1, 3, &why), why); }
        { MixerSettings m; m.group[0].send[0] = 0.5f; CHECK (mixroute::setReturnDest (m, 0, 2)); m.group[1].send[1] = 0.5f; why.clear();
          expectRefused ("both returns: G1 -> A -> G2 -> B -> G1", mixroute::setReturnDest (m, 1, 1, &why), why); }
        { MixerSettings m; CHECK (mixroute::setReturnDest (m, 0, 1)); why.clear();
          expectRefused ("group 1's send A raised while A goes into group 1", mixroute::setGroupSend (m, 0, 0, 0.5f, &why), why);
          CHECK (mixroute::setGroupSend (m, 0, 1, 0.5f));   // (its send B: return B goes to the master - allowed)
          CHECK (m.group[0].send[0] == 0.0f); }
        { MixerSettings m; m.group[0].send[0] = 0.5f; CHECK (mixroute::setReturnDest (m, 0, 2)); why.clear();
          expectRefused ("group 2 moved into group 1 (G1 -> A -> G2)", mixroute::setGroupDest (m, 1, 1, &why), why); }
        // a send at zero that automation / modulation can move is an edge; a genuinely unused one is not
        { MixerSettings m; const uint32_t moved = 1u << (0 * kReturns + 0);
          CHECK (mixroute::wouldLoopReturn (m, 0, 1, moved) && ! mixroute::wouldLoopReturn (m, 0, 1, 0)); CHECK (mixroute::setReturnDest (m, 0, 1)); }
        // a planted circle (fields set directly) is caught by valid() - as a file would be
        { MixerSettings m; m.group[0].send[0] = 0.5f; m.ret[0].dest = 1; std::string w; CHECK (! mixroute::valid (m, &w) && w.find ("returns") != std::string::npos); }
        std::printf ("  circles refused %d / %d (direct, nested, via A, via B, both returns, a send raised, a group moved)%s; moved zero send an edge: yes\n", refused, tried, fails.c_str());
        CHECK (refused == tried && tried == 6);
    }
    // ---- engine runs
    constexpr int n = 256;
    std::map<std::string, int> lat { { "G1", 100 }, { "RA", 400 }, { "G2", 250 }, { "RB", 50 } };
    auto plug = [] (FxSlot& sl, const char* key) { sl = FxSlot {}; sl.type = FxType::Plugin; sl.pluginKey = key; sl.pluginName = key; };
    struct Run { std::vector<float> out; std::vector<int> total; long allocs = 0; int held = 0; bool graph = false; };
    auto run = [&] (std::function<void (MixerSettings&)> setup, std::function<void (int, const MixerSettings&, std::vector<float>*, std::vector<float>*)> feed, int blocks,
                    std::vector<std::pair<int, std::function<void (MixerSettings&)>>> changes = {}, bool plantNoHold = false)
    {
        Run res;
        MixerEngine mx; mx.prepare (48000);
        mx.pluginFactory = [&] (int, const FxSlot& sl, double) -> std::unique_ptr<Effect> { return std::make_unique<VarLateFx> (&lat[sl.pluginKey]); };
        mx.plantNoSendHold = plantNoHold;
        auto m = std::make_unique<MixerSettings>();
        for (auto& r : m->ret) for (auto& x : r.inserts) x = FxSlot {};
        setup (*m);
        mx.syncEffectsNow (*m);
        std::vector<std::vector<float>> TL (kMixTracks, std::vector<float> (n)), TR (kMixTracks, std::vector<float> (n));
        float* pl[kMixTracks]; float* pr[kMixTracks];
        for (int t = 0; t < kMixTracks; ++t) { pl[t] = TL[(size_t) t].data(); pr[t] = TR[(size_t) t].data(); }
        std::vector<float> oL (n), oR (n);
        for (int b = 0; b < blocks; ++b)
        {
            for (auto& c : changes) if (c.first == b) { c.second (*m); mx.syncEffectsNow (*m); }
            for (int t = 0; t < kMixTracks; ++t) { std::fill (TL[(size_t) t].begin(), TL[(size_t) t].end(), 0.0f); std::fill (TR[(size_t) t].begin(), TR[(size_t) t].end(), 0.0f); }
            feed (b, *m, TL.data(), TR.data());
            gTestAllocs = 0; tAllocCount = true;
            mx.process (*m, pl, pr, kMixTracks, nullptr, nullptr, oL.data(), oR.data(), n, 120.0);
            tAllocCount = false; if (b > 2) res.allocs += gTestAllocs.load();
            res.out.insert (res.out.end(), oL.begin(), oL.end());
            res.total.push_back (mx.totalLatency());
            res.graph = res.graph || mx.graphRan();
        }
        res.held = mx.sendsHeld();
        return res;
    };
    auto tone = [] (int t, double hz, float amp) { return [t, hz, amp] (int b, const MixerSettings&, std::vector<float>* TL, std::vector<float>* TR) {
        for (int i = 0; i < n; ++i) { const float v = amp * (float) std::sin (2.0 * 3.14159265358979 * hz * (b * n + i) / 48000.0); TL[t][(size_t) i] = v; TR[t][(size_t) i] = v; } }; };
    auto maxDiff = [] (const std::vector<float>& a, const std::vector<float>& b) { double d = a.size() == b.size() ? 0.0 : 1e9; for (size_t i = 0; i < a.size() && i < b.size(); ++i) d = std::max (d, (double) std::abs (a[i] - b[i])); return d; };
    auto peakOf = [] (const std::vector<float>& a, size_t from = 0) { double p = 0; for (size_t i = from; i < a.size(); ++i) p = std::max (p, (double) std::abs (a[i])); return p; };
    // a) a return into a group at unity = into the master; the group's fader acts on it; mutes
    {
        auto base = [] (MixerSettings& m) { m.ch[0].send[0] = 0.7f; m.ch[0].sendPre[0] = true; m.ch[0].volumeDb = -60.0f; };
        const auto toMaster = run (base, tone (0, 440.0, 0.3f), 40);
        const auto toGroup = run ([&] (MixerSettings& m) { base (m); CHECK (mixroute::setReturnDest (m, 0, 1)); }, tone (0, 440.0, 0.3f), 40);
        const auto groupDown = run ([&] (MixerSettings& m) { base (m); CHECK (mixroute::setReturnDest (m, 0, 1)); m.group[0].volumeDb = -6.0f; }, tone (0, 440.0, 0.3f), 40);
        const auto retDown = run ([&] (MixerSettings& m) { base (m); m.ret[0].volumeDb = -6.0f; }, tone (0, 440.0, 0.3f), 40);
        const auto retMuted = run ([&] (MixerSettings& m) { base (m); CHECK (mixroute::setReturnDest (m, 0, 1)); m.ret[0].mute = true; }, tone (0, 440.0, 0.3f), 40);
        const auto grpMuted = run ([&] (MixerSettings& m) { base (m); CHECK (mixroute::setReturnDest (m, 0, 1)); m.group[0].mute = true; }, tone (0, 440.0, 0.3f), 40);
        const double dU = maxDiff (toMaster.out, toGroup.out), dF = maxDiff (groupDown.out, retDown.out), dC = maxDiff (groupDown.out, toMaster.out);
        std::printf ("  return A into group 1 at unity vs into the master: %.1e (graph %s / %s); group 1 at -6 dB vs return A at -6 dB: %.1e (control vs unity %.3f); muted return %.1e, muted group %.1e (peak %.3f)\n",
                     dU, toGroup.graph ? "on" : "OFF", toMaster.graph ? "ON" : "off", dF, dC, peakOf (retMuted.out), peakOf (grpMuted.out), peakOf (toMaster.out));
        CHECK (toGroup.graph && ! toMaster.graph && dU < 1e-6 && dF < 1e-5 && dC > 0.01 && peakOf (retMuted.out) < 1e-7 && peakOf (grpMuted.out) < 1e-7 && peakOf (toMaster.out) > 0.05);
    }
    // b) longest path at every merge: one impulse on track 1 through G1 (100) -> master, its send A (pre, full) -> A (400) -> G2 (250) ->
    //    master, and G1's send B (post, 0.5) -> B (50) -> master; track 2 straight out. All at the same sample
    {
        auto setup = [&] (MixerSettings& m)
        {
            CHECK (mixroute::setTrackDest (m, 0, 1)); plug (m.group[0].inserts[0], "G1");
            m.ch[0].send[0] = 1.0f; m.ch[0].sendPre[0] = true;
            plug (m.ret[0].inserts[0], "RA"); CHECK (mixroute::setReturnDest (m, 0, 2)); plug (m.group[1].inserts[0], "G2");
            CHECK (mixroute::setGroupSend (m, 0, 1, 0.5f)); plug (m.ret[1].inserts[0], "RB");
        };
        bool allOk = true; std::string why;
        for (int imp : { 3000, 5123, 7777 })
            for (int trk : { 0, 1 })
            {
                const float a = 0.25f;
                const auto r = run (setup, [&] (int b, const MixerSettings&, std::vector<float>* TL, std::vector<float>* TR) { const int i = imp - b * n; if (i >= 0 && i < n) { TL[trk][(size_t) i] = a; TR[trk][(size_t) i] = a; } }, 60);
                int spikes = 0, at = -1; double sum = 0;
                for (size_t q = 0; q < r.out.size(); ++q) if (std::abs (r.out[q]) > 1e-7f) { ++spikes; at = (int) q; sum += r.out[q]; }
                const int T = r.total[(size_t) (imp / n)];
                const double want = trk == 0 ? a * (1.0 + 1.0 + 0.5) : a;
                const bool ok = spikes == 1 && at == imp + T && std::abs (sum - want) < 1e-5 && r.graph;
                if (! ok) { allOk = false; char b2[200]; std::snprintf (b2, sizeof b2, " [track %d at %d: %d spikes, last at %d (want %d), sum %.6f of %.6f]", trk + 1, imp, spikes, at, imp + T, sum, want); why += b2; }
            }
        // the arrivals: return B waits for group 1's output (100), return A for nothing (0) - each its own input time
        MixerEngine mx; mx.prepare (48000);
        mx.pluginFactory = [&] (int, const FxSlot& sl, double) -> std::unique_ptr<Effect> { return std::make_unique<VarLateFx> (&lat[sl.pluginKey]); };
        auto m = std::make_unique<MixerSettings>(); for (auto& rr : m->ret) for (auto& x : rr.inserts) x = FxSlot {};
        setup (*m); mx.syncEffectsNow (*m);
        std::vector<float> z (n), oL (n), oR (n); float* pz[kMixTracks]; for (auto& q : pz) q = z.data();
        for (int b = 0; b < 4; ++b) mx.process (*m, pz, pz, kMixTracks, nullptr, nullptr, oL.data(), oR.data(), n, 120.0);
        const int arrA = mx.returnArrival (0), arrB = mx.returnArrival (1);
        std::printf ("  one impulse through 4 latencies and 4 paths (+ a track straight out): all at one sample, in full %s%s; return A out at %d (400), B at %d (100 + 50); total %d\n",
                     allOk ? "yes" : "NO", why.c_str(), arrA, arrB, mx.totalLatency());
        CHECK (allOk && arrA == 400 && arrB == 150);
    }
    // c) changes while playing: return A (an echo's tail on it) master -> group 1 -> master under a tone - no step beyond the fades' bound,
    //    no allocation after the start
    {
        auto setup = [&] (MixerSettings& m) { m.ch[0].send[0] = 0.6f; plug (m.ret[0].inserts[0], "RA"); plug (m.group[0].inserts[0], "G1"); CHECK (mixroute::setTrackDest (m, 1, 1)); };
        const auto r = run (setup, [&] (int b, const MixerSettings& mm, std::vector<float>* TL, std::vector<float>* TR) { tone (0, 220.0, 0.25f) (b, mm, TL, TR); tone (1, 330.0, 0.25f) (b, mm, TL, TR); }, 200,
                            { { 60, [] (MixerSettings& m) { CHECK (mixroute::setReturnDest (m, 0, 1)); } }, { 130, [] (MixerSettings& m) { CHECK (mixroute::setReturnDest (m, 0, 0)); } } });
        double step = 0; for (size_t q = 1; q < r.out.size(); ++q) step = std::max (step, (double) std::abs (r.out[q] - r.out[q - 1]));
        const double own = 0.25 * 2.0 * 3.14159265358979 * 330.0 / 48000.0;
        const double bound = 3.0 * (2.0 * own + 0.6 * 0.25 * 3.14159265358979 / XLine::kEdge) + 2.0 * own;
        std::printf ("  return A moved master -> group 1 -> master under tones: largest step %.4f (bound %.4f); allocations after the start %ld\n", step, bound, r.allocs);
        CHECK (step < bound && r.allocs == 0);
    }
    // d) a send raised while return A's line still hands over into group 1 (A just moved back to the master): held until it has - the
    //    impulse never comes round again. Planted: not held - it does (caught)
    {
        lat["G1"] = 0; lat["RA"] = 0;
        auto setup = [&] (MixerSettings& m) { CHECK (mixroute::setTrackDest (m, 0, 1)); m.ch[1].send[0] = 1.0f; CHECK (mixroute::setReturnDest (m, 0, 1)); };
        auto feed = [&] (int b, const MixerSettings&, std::vector<float>* TL, std::vector<float>* TR) { for (int i = 0; i < n; ++i) { const float v = 0.2f * (float) std::sin (0.07 * (b * n + i)); TL[1][(size_t) i] = v; TR[1][(size_t) i] = v; } };
        std::vector<std::pair<int, std::function<void (MixerSettings&)>>> ch = { { 40, [] (MixerSettings& m) { CHECK (mixroute::setReturnDest (m, 0, 0)); CHECK (mixroute::setGroupSend (m, 0, 0, 0.9f)); } } };
        const auto held = run (setup, feed, 90, ch, false);
        const auto planted = run (setup, feed, 90, ch, true);
        const double pk = peakOf (held.out, 45 * n), pkP = peakOf (planted.out, 41 * n);
        // the steady state after the change: track 2 -> A -> master, plus nothing coming back; the planted run feeds A back into itself while A's line still delivers into G1
        const double dP = maxDiff (held.out, planted.out);
        std::printf ("  a send raised into a return still handing over into its group: held %d time(s), output peak %.3f; planted (not held): differs by %.3f (peak %.3f) - %s\n",
                     held.held, pk, dP, pkP, dP > 1e-3 ? "caught" : "NOT CAUGHT");
        CHECK (held.held > 0 && planted.held == 0 && dP > 1e-3 && pk < 0.5);
        lat["G1"] = 100; lat["RA"] = 400;
    }
    // e) group EQ before the group's inserts: = the same EQ on the track feeding it (inserts none) with a DRIVE on the group; planted: the
    //    EQ after the DRIVE (on a group behind it) - differs. A song without group EQ, return or master EQ, or return routing never takes the graph
    {
        auto bell = [] (ChannelEq& q) { q.band[0].used = q.band[0].on = true; q.band[0].type = EqType::Bell; q.band[0].freq = 900.0f; q.band[0].gain = 12.0f; q.band[0].q = 1.0f; };
        auto drive = [] (FxSlot& sl) { initFxSlot (sl, FxType::Drive); sl.p[0] = 0.8f; };
        const auto onTrack = run ([&] (MixerSettings& m) { bell (m.ch[0].eq); CHECK (mixroute::setTrackDest (m, 0, 1)); drive (m.group[0].inserts[0]); }, tone (0, 900.0, 0.2f), 40);
        const auto onGroup = run ([&] (MixerSettings& m) { bell (m.group[0].eq); CHECK (mixroute::setTrackDest (m, 0, 1)); drive (m.group[0].inserts[0]); }, tone (0, 900.0, 0.2f), 40);
        const auto after = run ([&] (MixerSettings& m) { CHECK (mixroute::setTrackDest (m, 0, 1)); drive (m.group[0].inserts[0]); CHECK (mixroute::setGroupDest (m, 0, 2)); bell (m.group[1].eq); }, tone (0, 900.0, 0.2f), 40);
        const auto flat = run ([&] (MixerSettings& m) { CHECK (mixroute::setTrackDest (m, 0, 1)); drive (m.group[0].inserts[0]); }, tone (0, 900.0, 0.2f), 40);
        const double dSame = maxDiff (onTrack.out, onGroup.out), dAfter = maxDiff (onGroup.out, after.out), dFlat = maxDiff (onGroup.out, flat.out);
        // the returns' and master's EQ heard (+12 dB at 900 Hz)
        auto retBase = [] (MixerSettings& m) { m.ch[0].send[1] = 0.5f; m.ch[0].sendPre[1] = true; m.ch[0].volumeDb = -60.0f; };
        const auto rFlat = run (retBase, tone (0, 900.0, 0.1f), 40);
        const auto rEq = run ([&] (MixerSettings& m) { retBase (m); bell (m.ret[1].eq); }, tone (0, 900.0, 0.1f), 40);
        const auto mFlat = run ([] (MixerSettings&) {}, tone (2, 900.0, 0.05f), 40);
        const auto mEq = run ([&] (MixerSettings& m) { bell (m.master.eq); }, tone (2, 900.0, 0.05f), 40);
        const double rGain = 20.0 * std::log10 (peakOf (rEq.out, 20 * n) / std::max (1e-9, peakOf (rFlat.out, 20 * n)));
        const double mGain = 20.0 * std::log10 (peakOf (mEq.out, 20 * n) / std::max (1e-9, peakOf (mFlat.out, 20 * n)));
        // (item 40) BYPASS: heard flat, its points kept; A / B: B (flat) heard flat, back to A heard as before; copy A to B: B the same as A
        const auto mByp = run ([&] (MixerSettings& m) { bell (m.master.eq); m.master.eq.bypass = true; }, tone (2, 900.0, 0.05f), 40);
        const auto mB = run ([&] (MixerSettings& m) { bell (m.master.eq); m.master.eq.selectAB (true); }, tone (2, 900.0, 0.05f), 40);
        const auto mBA = run ([&] (MixerSettings& m) { bell (m.master.eq); m.master.eq.selectAB (true); m.master.eq.selectAB (false); }, tone (2, 900.0, 0.05f), 40);
        const auto mCopy = run ([&] (MixerSettings& m) { bell (m.master.eq); m.master.eq.copyAToB(); m.master.eq.selectAB (true); }, tone (2, 900.0, 0.05f), 40);
        const bool abOk = maxDiff (mByp.out, mFlat.out) == 0.0 && maxDiff (mB.out, mFlat.out) == 0.0 && maxDiff (mBA.out, mEq.out) == 0.0 && maxDiff (mCopy.out, mEq.out) == 0.0;
        std::printf ("  item 40: BYPASS heard flat, B (empty) flat, back to A as before, A copied to B as A: %s\n", abOk ? "yes" : "NO");
        CHECK (abOk);
        std::printf ("  group EQ before its DRIVE = the track's EQ: %.1e; planted after the DRIVE: %.3f; flat: %.3f | return B's EQ +%.1f dB, the master's +%.1f dB at 900 Hz; graph without return routing: %s\n",
                     dSame, dAfter, dFlat, rGain, mGain, (onGroup.graph || rEq.graph || mEq.graph) ? "TAKEN" : "never");
        CHECK (dSame < 1e-5 && dAfter > 1e-3 && dFlat > 1e-3 && std::abs (rGain - 12.0) < 0.5 && std::abs (mGain - 12.0) < 0.5 && ! onGroup.graph && ! rEq.graph && ! mEq.graph);
    }
}

// (item 39, CP15 review s10) THE DIAGNOSTIC METERING POINTS, heard when their sound is: a track before its fader, a group's and a return's
// input (before EQ and inserts) and before its fader. Through latent inserts on the track (700), the group (1200) and the return (300): every
// point lights first in the same screen frame as the output it feeds (within a meter chunk), in STUDIO and in PERFORMANCE (the group's
// plug-in taken out); before its fader each is its post-fader level + its fader's 6 dB; not asked for: nothing measured. Planted: the same
// points read as they are measured (not lined up) - lit a latency early (caught) (PRV_ONLY=meterpoints)
static void testMeterPoints()
{
    std::printf ("\n== item 39: the diagnostic metering points - lined up with what is heard, through latent inserts, STUDIO and PERFORMANCE\n");
    std::map<std::string, int> lat { { "T", 700 }, { "G", 1200 }, { "R", 300 } };
    struct Res { int firstOut = -1; int first[6] { -1, -1, -1, -1, -1, -1 }; int firstRaw = -1; float ratio[3] {}; bool none = true; };
    auto run = [&] (bool want, bool perf)
    {
        Res res;
        auto song = std::make_unique<Song> (makeSong());
        for (auto& b : song->blocks) for (int l = 0; l < b.lines; ++l) for (int t = 0; t < kMaxTracks; ++t) b.at (l, t) = Cell {};
        song->blocks[0].at (4, 0) = Cell { 25, 1, 0, 0 };
        auto& m = song->mixer;
        for (auto& r : m.ret) for (auto& x : r.inserts) x = FxSlot {};
        auto plug = [] (FxSlot& sl, const char* key) { sl = FxSlot {}; sl.type = FxType::Plugin; sl.pluginKey = key; sl.pluginName = key; };
        plug (m.ch[0].inserts[0], "T"); CHECK (mixroute::setTrackDest (m, 0, 1)); plug (m.group[0].inserts[0], "G");
        m.group[0].send[0] = 0.6f; plug (m.ret[0].inserts[0], "R");
        m.ch[0].volumeDb = -6.0f; m.group[0].volumeDb = -6.0f; m.ret[0].volumeDb = -6.0f;
        auto p = std::make_unique<Player>(); p->setSampleRate (48000); p->setSong (song.get());
        p->options.model = PaulaOptions::Model::Clean; song->ledFilterAtStart = false;
        p->mixer().pluginFactory = [&] (int, const FxSlot& sl, double) -> std::unique_ptr<Effect> { return std::make_unique<VarLateFx> (&lat[sl.pluginKey]); };
        p->mixer().syncEffectsNow (m);
        if (perf) { bool sk[kTotalSlots] {}; sk[groupSlot (0, 0)] = true; p->mixer().setPerformanceSkip (sk); }
        p->meterPointsWanted = want;
        p->playBlock (0);
        std::vector<float> L (512), R (512);
        const int64_t start = p->sampleClock();
        int64_t prev = start;
        float pk[6] {}, pkPost[3] {};
        for (int k = 0; prev - start < 6 * 5760 + 6000; ++k)
        {
            const int n = k % 2 ? 480 : 256;
            p->render (L.data(), R.data(), n);
            const int64_t now = p->sampleClock();
            const int at = (int) (prev - start);
            const auto hm = p->meterSpan (prev, now);
            float out = 0; for (int i = 0; i < n; ++i) out = std::max (out, std::abs (L[(size_t) i]));
            if (res.firstOut < 0 && out > 1e-3f) res.firstOut = at;
            const float pts[6] { hm.trackIn[0], hm.trackPre[0], hm.groupIn[0], hm.groupPre[0], hm.retIn[0], hm.retPre[0] };
            for (int q = 0; q < 6; ++q) { if (res.first[q] < 0 && pts[q] > 1e-4f) res.first[q] = at; pk[q] = std::max (pk[q], pts[q]); }
            for (int q = 1; q < 6; ++q) res.none = res.none && pts[q] == 0.0f;
            pkPost[0] = std::max (pkPost[0], hm.track[0]); pkPost[1] = std::max (pkPost[1], hm.group[0]); pkPost[2] = std::max (pkPost[2], hm.ret[0]);
            if (res.firstRaw < 0 && p->mixer().blockGroupInPeak (0) > 1e-4f) res.firstRaw = at;   // (planted: as measured, not lined up)
            prev = now;
        }
        res.ratio[0] = pk[1] / std::max (1e-9f, pkPost[0]); res.ratio[1] = pk[3] / std::max (1e-9f, pkPost[1]); res.ratio[2] = pk[5] / std::max (1e-9f, pkPost[2]);
        return res;
    };
    bool ok = true;
    for (bool perf : { false, true })
    {
        const auto r = run (true, perf);
        bool aligned = r.firstOut > 0;
        for (int q = 0; q < 6; ++q) aligned = aligned && r.first[q] >= 0 && std::abs (r.first[q] - r.firstOut) <= 512 + XLine::kEdge;
        const bool sixDb = std::abs (r.ratio[0] - 2.0f) < 0.05f && std::abs (r.ratio[1] - 2.0f) < 0.05f && std::abs (r.ratio[2] - 2.0f) < 0.05f;
        const bool plantCaught = r.firstRaw >= 0 && r.firstOut - r.firstRaw >= (perf ? 200 : 1000);   // (the group input heard 1500 after it is measured in STUDIO, 300 in PERFORMANCE)
        std::printf ("  %s: first heard at %d; first lit - input %d, track pre-fader %d, group input %d, group pre-fader %d, return input %d, return pre-fader %d (%s); "
                     "pre / post %.3f %.3f %.3f (6 dB: %s); planted (as measured) lit at %d - %s\n",
                     perf ? "PERFORMANCE" : "STUDIO", r.firstOut, r.first[0], r.first[1], r.first[2], r.first[3], r.first[4], r.first[5], aligned ? "together" : "NOT TOGETHER",
                     r.ratio[0], r.ratio[1], r.ratio[2], sixDb ? "yes" : "NO", r.firstRaw, plantCaught ? "caught" : "NOT CAUGHT");
        ok = ok && aligned && sixDb && plantCaught;
    }
    const auto off = run (false, false);
    std::printf ("  not asked for: nothing measured %s\n", off.none ? "yes" : "NO");
    CHECK (ok && off.none);
}

// (CP15 review s6) DUCK TIMING, MEASURED (PRV_ONLY=ducktiming; evidence for the revised proposal C - nothing here changes the sound). A
// trigger track's burst ducks a steady tone on another track; the trigger's own output is off (-60 dB: the duck listens to its input), so
// the output is the ducked tone alone. Where its dip starts is compared with where the trigger is heard (a second run: the trigger alone).
// Through latent inserts on the trigger, the ducked track, a third track, groups (nested), a return into a group, pre / post sends. The
// arrival of a group's output (where a group's duck would be applied, after its inserts) is measured too
static void testDuckTiming()
{
    std::printf ("\n== CP15 review s6: ducking timing measured - the dip against the trigger as heard\n");
    constexpr int n = 256, kBlocks = 80, kBurst = 6000;
    std::map<std::string, int> lat { { "T", 400 }, { "D", 400 }, { "X", 700 }, { "G", 300 }, { "H", 500 }, { "R", 250 } };
    auto plug = [] (FxSlot& sl, const char* key) { sl = FxSlot {}; sl.type = FxType::Plugin; sl.pluginKey = key; sl.pluginName = key; };
    struct Out { std::vector<float> o; std::vector<float> ret; int total = 0; };
    auto run = [&] (std::function<void (MixerSettings&)> setup, bool triggerAudible, bool duckedAudible)
    {
        Out res;
        MixerEngine mx; mx.prepare (48000);
        mx.pluginFactory = [&] (int, const FxSlot& sl, double) -> std::unique_ptr<Effect> { return std::make_unique<VarLateFx> (&lat[sl.pluginKey]); };
        auto m = std::make_unique<MixerSettings>();
        for (auto& r : m->ret) for (auto& x : r.inserts) x = FxSlot {};
        m->duck.from = 1u << 0; m->duck.to = 1u << 1; m->duck.depth = 0.8f; m->duck.releaseMs = 80.0f;
        setup (*m);
        if (! triggerAudible) m->ch[0].volumeDb = -60.0f;
        if (! duckedAudible) m->ch[1].volumeDb = -60.0f;
        mx.syncEffectsNow (*m);
        std::vector<std::vector<float>> TL (kMixTracks, std::vector<float> (n)), TR (kMixTracks, std::vector<float> (n));
        float* pl[kMixTracks]; float* pr[kMixTracks];
        for (int t = 0; t < kMixTracks; ++t) { pl[t] = TL[(size_t) t].data(); pr[t] = TR[(size_t) t].data(); }
        std::vector<float> oL (n), oR (n);
        for (int b = 0; b < kBlocks; ++b)
        {
            for (int t = 0; t < kMixTracks; ++t) { std::fill (TL[(size_t) t].begin(), TL[(size_t) t].end(), 0.0f); std::fill (TR[(size_t) t].begin(), TR[(size_t) t].end(), 0.0f); }
            for (int i = 0; i < n; ++i)
            {
                const int at = b * n + i;
                if (at >= kBurst && at < kBurst + 64) TL[0][(size_t) i] = TR[0][(size_t) i] = 0.9f;                     // (the trigger: a burst)
                TL[1][(size_t) i] = TR[1][(size_t) i] = 0.5f * (float) std::sin (2.0 * 3.14159265358979 * 3000.0 * at / 48000.0);   // (the ducked tone)
            }
            mx.process (*m, pl, pr, kMixTracks, nullptr, nullptr, oL.data(), oR.data(), n, 120.0);
            res.o.insert (res.o.end(), oL.begin(), oL.end());
            res.ret.insert (res.ret.end(), mx.returnLeft (0), mx.returnLeft (0) + n);
            res.total = mx.totalLatency();
        }
        return res;
    };
    // where the dip starts: the tone's local peak (over a 16-sample window) first below 85 % of its level before
    auto dipAt = [] (const std::vector<float>& v)
    {
        auto peakAround = [&] (int i) { float p = 0; for (int k = std::max (0, i - 8); k < std::min ((int) v.size(), i + 8); ++k) p = std::max (p, std::abs (v[(size_t) k])); return p; };
        float ref = 0; for (int i = 1000; i < 3000; ++i) ref = std::max (ref, std::abs (v[(size_t) i]));
        for (int i = 3000; i < (int) v.size(); ++i) if (peakAround (i) < ref * 0.85f) return i;
        return -1;
    };
    auto firstLoud = [] (const std::vector<float>& v) { for (int i = 0; i < (int) v.size(); ++i) if (std::abs (v[(size_t) i]) > 0.1f) return i; return -1; };
    struct Case { const char* name; std::function<void (MixerSettings&)> setup; bool viaReturn; };
    const std::vector<Case> cases = {
        { "A no latency anywhere", [] (MixerSettings&) {}, false },
        { "B the trigger's insert latent (400)", [&] (MixerSettings& m) { plug (m.ch[0].inserts[0], "T"); }, false },
        { "C the ducked track's insert latent (400)", [&] (MixerSettings& m) { plug (m.ch[1].inserts[0], "D"); }, false },
        { "D a third track's insert latent (700)", [&] (MixerSettings& m) { plug (m.ch[2].inserts[0], "X"); }, false },
        { "E the ducked track into a latent group (300)", [&] (MixerSettings& m) { CHECK (mixroute::setTrackDest (m, 1, 1)); plug (m.group[0].inserts[0], "G"); }, false },
        { "F the trigger into a latent group (500)", [&] (MixerSettings& m) { CHECK (mixroute::setTrackDest (m, 0, 2)); plug (m.group[1].inserts[0], "H"); }, false },
        { "G nested: ducked -> G1 (300) -> G2 (500)", [&] (MixerSettings& m) { CHECK (mixroute::setTrackDest (m, 1, 1)); plug (m.group[0].inserts[0], "G"); CHECK (mixroute::setGroupDest (m, 0, 2)); plug (m.group[1].inserts[0], "H"); }, false },
        { "H the ducked track's post-fader send -> return A", [&] (MixerSettings& m) { m.ch[1].send[0] = 1.0f; }, true },
        { "I the ducked track's pre-fader send -> return A", [&] (MixerSettings& m) { m.ch[1].send[0] = 1.0f; m.ch[1].sendPre[0] = true; }, true },
        { "J pre-fader send -> return A (250) into G1 (300)", [&] (MixerSettings& m) { m.ch[1].send[0] = 1.0f; m.ch[1].sendPre[0] = true; m.ch[1].volumeDb = -60.0f; plug (m.ret[0].inserts[0], "R"); CHECK (mixroute::setReturnDest (m, 0, 1)); plug (m.group[0].inserts[0], "G"); }, false },
    };
    std::string table;
    int measured = 0;
    for (const auto& c : cases)
    {
        const bool ret = c.viaReturn;
        // the ducked run: the tone heard (H, I: the return's own output, measured apart); the trigger run: the tone silent, its sends too
        const auto ducked = run (c.setup, false, true);
        const auto trigger = run ([&] (MixerSettings& m) { c.setup (m); m.ch[1].send[0] = 0.0f; }, true, false);
        const int heard = firstLoud (trigger.o);
        const int dip = dipAt (ret ? ducked.ret : ducked.o);
        const int offset = heard >= 0 && dip >= 0 ? dip - heard : 99999;
        char line[300];
        std::snprintf (line, sizeof line, "  %-52s total latency %4d: trigger heard at %5d, dip at %5d - %s %d samples\n", c.name, trigger.total, heard, dip,
                       offset < -48 ? "EARLY by" : offset > 96 ? "LATE by" : "on time (attack)", std::abs (offset));
        table += line;
        measured += heard >= 0 && dip >= 0;
    }
    std::printf ("%s", table.c_str());
    // where a group's duck would act (after its inserts): its output's arrival, against the tracks lined up - per group and nested
    {
        MixerEngine mx; mx.prepare (48000);
        mx.pluginFactory = [&] (int, const FxSlot& sl, double) -> std::unique_ptr<Effect> { return std::make_unique<VarLateFx> (&lat[sl.pluginKey]); };
        auto m = std::make_unique<MixerSettings>(); for (auto& r : m->ret) for (auto& x : r.inserts) x = FxSlot {};
        CHECK (mixroute::setTrackDest (*m, 1, 1)); plug (m->group[0].inserts[0], "G"); CHECK (mixroute::setGroupDest (*m, 0, 2)); plug (m->group[1].inserts[0], "H");
        mx.syncEffectsNow (*m);
        std::vector<float> z (n), oL (n), oR (n); float* pz[kMixTracks]; for (auto& q : pz) q = z.data();
        for (int b = 0; b < 4; ++b) mx.process (*m, pz, pz, kMixTracks, nullptr, nullptr, oL.data(), oR.data(), n, 120.0);
        std::printf ("  a group's duck point (its output, after its inserts): G1 out at %d (its input at 0, its inserts 300), G2 out at %d (its input at %d) - "
                     "a trigger lined up at the tracks needs that much more delay to meet it; the group's INPUT time (gIn) is not where its gain acts\n",
                     mx.groupArrival (0), mx.groupArrival (1), mx.groupArrival (0));
        CHECK (mx.groupArrival (0) == 300 && mx.groupArrival (1) == 800);
    }
    CHECK (measured == (int) cases.size());
    // (CP17 review s5) LINED UP - the same table with the dip read at the duck point's own time: every case meets the trigger as heard
    {
        std::string t2; int onTime = 0;
        for (const auto& c : cases)
        {
            auto lined = [&] (MixerSettings& m) { c.setup (m); m.duck.aligned = true; };
            const auto ducked = run (lined, false, true);
            const auto trigger = run ([&] (MixerSettings& m) { lined (m); m.ch[1].send[0] = 0.0f; }, true, false);
            const int heard = firstLoud (trigger.o), dip = dipAt (c.viaReturn ? ducked.ret : ducked.o);
            const int offset = heard >= 0 && dip >= 0 ? dip - heard : 99999;
            const bool ok = offset >= -48 && offset <= 96;
            onTime += ok;
            char line[300];
            std::snprintf (line, sizeof line, "  LINED UP %-43s total latency %4d: trigger heard at %5d, dip at %5d - %s %d samples\n", c.name, trigger.total, heard, dip,
                           offset < -48 ? "EARLY by" : offset > 96 ? "LATE by" : "on time (attack)", std::abs (offset));
            t2 += line;
        }
        std::printf ("%s", t2.c_str());
        CHECK (onTime == (int) cases.size());
    }
    // a latency change while it ducks, LINED UP: the read moves from 0 to 400 samples back (the trigger's insert becomes latent) under a
    // rising envelope - crossfaded over the block, so the gain moves no faster than the envelope; planted: the read jumps (a step)
    {
        auto steps = [&] (bool plant)
        {
            int trig = 0;
            std::map<std::string, int> one { { "T", 0 } };
            MixerEngine mx; mx.prepare (48000);
            mx.plantDuckNoCrossfade = plant;
            mx.pluginFactory = [&] (int, const FxSlot&, double) -> std::unique_ptr<Effect> { return std::make_unique<VarLateFx> (&one["T"]); };
            auto m = std::make_unique<MixerSettings>(); for (auto& r : m->ret) for (auto& x : r.inserts) x = FxSlot {};
            m->duck.from = 1u << 0; m->duck.to = 1u << 1; m->duck.depth = 0.8f; m->duck.releaseMs = 80.0f; m->duck.aligned = true;
            plug (m->ch[0].inserts[0], "T");
            mx.syncEffectsNow (*m);
            std::vector<std::vector<float>> TL (kMixTracks, std::vector<float> (n)), TR (kMixTracks, std::vector<float> (n));
            float* pl[kMixTracks]; float* pr[kMixTracks];
            for (int t = 0; t < kMixTracks; ++t) { pl[t] = TL[(size_t) t].data(); pr[t] = TR[(size_t) t].data(); }
            std::vector<float> oL (n), oR (n);
            float worst = 0, prev = 1.0f, worstBefore = 0;
            long allocs = 0;
            for (int b = 0; b < 60; ++b)
            {
                if (b == 2) { gTestAllocs = 0; tAllocCount = true; }   // (CP17 review s5: the lined-up read allocates nothing, the change included)
                if (b == 30) one["T"] = 400;   // (the trigger's insert becomes 400 samples late)
                for (int t = 0; t < kMixTracks; ++t) { std::fill (TL[(size_t) t].begin(), TL[(size_t) t].end(), 0.0f); std::fill (TR[(size_t) t].begin(), TR[(size_t) t].end(), 0.0f); }
                for (int i = 0; i < n; ++i, ++trig) TL[0][(size_t) i] = TR[0][(size_t) i] = std::min (0.25f, 0.25f * (float) trig / 12000.0f);   // (a rising trigger)
                mx.process (*m, pl, pr, kMixTracks, nullptr, nullptr, oL.data(), oR.data(), n, 120.0);
                for (int i = 0; i < n; ++i)
                {
                    const float g = mx.duckAlignedGain (i), d = std::abs (g - prev);
                    if (b < 30) worstBefore = std::max (worstBefore, d); else worst = std::max (worst, d);
                    prev = g;
                }
            }
            tAllocCount = false; allocs = gTestAllocs.load();
            return std::tuple<float, float, long> { worstBefore, worst, allocs };
        };
        const auto good = steps (false), bad = steps (true);
        std::printf ("  LINED UP, a latency change while ducking (0 -> 400 samples): largest gain step per sample %.5f (before the change %.5f); planted (no crossfade) %.5f - %s; allocations while processing %ld\n",
                     std::get<1> (good), std::get<0> (good), std::get<1> (bad), std::get<1> (bad) > std::get<1> (good) * 4.0f ? "caught" : "NOT CAUGHT", std::get<2> (good));
        CHECK (std::get<1> (good) <= std::max (std::get<0> (good) * 4.0f, 0.002f) && std::get<1> (bad) > std::get<1> (good) * 4.0f && std::get<2> (good) == 0);
    }
}

static void testMeterHistory()
{
    std::printf ("\n== CP11 review B: the shared meters while delays change - the meter against the rendered output, every screen frame\n");
    int latA = 3000, latB = 1500;
    struct Run { int darkHeard = 0, litSilent = 0, tolDark = 0, tolLit = 0, frames = 0, heardFrames = 0; };
    auto runOnce = [&] (bool plantOld) -> Run
    {
        latA = 3000;
        auto song = std::make_unique<Song> (makeSong());
        for (auto& b : song->blocks) for (int l = 0; l < b.lines; ++l) for (int t = 0; t < kMaxTracks; ++t) b.at (l, t) = Cell {};
        for (int l = 0; l < 64; l += 4) { song->blocks[0].at (l, 0) = Cell { 25, 1, 0, 0 }; song->blocks[0].at (l + 2, 0) = Cell { kNoteOff, 0, 0, 0 }; }
        auto& m = song->mixer;
        for (auto& r : m.ret) for (auto& x : r.inserts) x = FxSlot {};
        CHECK (mixroute::setTrackDest (m, 0, 1));
        auto plug = [] (FxSlot& sl, const char* key) { sl = FxSlot {}; sl.type = FxType::Plugin; sl.pluginKey = key; sl.pluginName = key; };
        plug (m.group[0].inserts[0], "A");
        auto p = std::make_unique<Player>(); p->setSampleRate (48000); p->setSong (song.get());
        p->options.model = PaulaOptions::Model::Clean;   // (the output is the mixer's: no hardware model's filters ringing on after it)
        song->ledFilterAtStart = false;
        p->meterPlantOldScan = plantOld;
        p->mixer().pluginFactory = [&] (int, const FxSlot& sl, double) -> std::unique_ptr<Effect> { return std::make_unique<VarLateFx> (sl.pluginKey == "A" ? &latA : &latB); };
        p->mixer().syncEffectsNow (m);
        p->playBlock (0);
        constexpr int kLine = 5760;   // (125 BPM, speed 6, 48 kHz)
        struct Ev { int at; bool latencyOnly; std::function<void()> fn; };
        const std::vector<Ev> evs = {
            { 2 * kLine,  false, [&] { mixroute::setTrackDest (m, 0, 0); } },                                          // (note off: to the master - 3000 still on its way)
            { 4 * kLine,  false, [&] { mixroute::setTrackDest (m, 0, 1); } },                                          // (back into group 1)
            { 6 * kLine,  true,  [&] { latA = 500; } },                                                                // (note off: the latency falls)
            { 8 * kLine,  true,  [&] { latA = 2500; } },                                                               // (and rises)
            { 10 * kLine, true,  [&] { bool sk[kTotalSlots] {}; sk[groupSlot (0, 0)] = true; p->mixer().setPerformanceSkip (sk); } },
            { 12 * kLine, true,  [&] { p->mixer().setPerformanceSkip (nullptr); } },
            { 14 * kLine, true,  [&] { plug (m.group[0].inserts[1], "B"); p->mixer().syncEffectsNow (m); } },        // (note off: a second latent effect)
            { 18 * kLine, false, [&] { p->stop(); } },                                                                 // (the transport stopped: tails on their way)
            { 19 * kLine, false, [&] { p->playBlock (0, 8); } },                                                       // (started again further on)
            { 21 * kLine, false, [&] { mixroute::setTrackDest (m, 0, 0); } },
        };
        const int sizes[] = { 64, 256, 480, 512 };
        std::vector<float> L (512), R (512);
        int64_t prev = p->sampleClock();
        const int64_t start = prev;
        size_t next = 0;
        struct Frame { int at, n; bool heard, shown; float out, meter; int firstLoud, lastLoud; };
        std::vector<Frame> frames;
        for (int k = 0; prev - start < 24 * kLine; ++k)
        {
            const int at = (int) (prev - start);
            while (next < evs.size() && evs[next].at <= at) evs[next++].fn();
            const int n = sizes[k % 4];
            p->render (L.data(), R.data(), n);
            const int64_t now = p->sampleClock();
            const auto hm = p->meterSpan (prev, now);
            float out = 0; int firstLoud = -1, lastLoud = -1;
            for (int i = 0; i < n; ++i) { const float v = std::abs (L[(size_t) i]); out = std::max (out, v); if (v > 1e-4f) { if (firstLoud < 0) firstLoud = at + i; lastLoud = at + i; } }
            frames.push_back ({ at, n, out > 1e-4f, hm.track[0] > 1e-4f, out, hm.track[0], firstLoud, lastLoud });
            prev = now;
        }
        // tolerances: a meter chunk is up to 512 samples long, its loudest placed over all of it - lit up to that far from the sound, either
        // side. A routing change's handover crossfades kEdge samples heard partly the old way while shown the new (the change lands at the
        // next frame, up to 512 later). A latency change alone pauses / skips: a chunk on its way is shown at the delay it was measured with
        Run r;
        for (size_t f = 0; f < frames.size(); ++f)
        {
            const auto& fr = frames[f];
            bool tolLat = false, tolRoute = false;
            for (const auto& e : evs)
            {
                if (e.latencyOnly && fr.at >= e.at && fr.at < e.at + 3000 + 2500 + XLine::kEdge + 1024) tolLat = true;
                if (! e.latencyOnly && fr.at >= e.at && fr.at < e.at + XLine::kEdge + 1024) tolRoute = true;
            }
            ++r.frames; r.heardFrames += fr.heard;
            bool nearSound = false;
            for (const auto& g : frames) if (g.heard && g.lastLoud >= fr.at - 512 && g.firstLoud < fr.at + fr.n + 512) nearSound = true;
            if (fr.heard && ! fr.shown) ++(tolLat || tolRoute ? r.tolDark : r.darkHeard);
            if (fr.shown && ! fr.heard && ! nearSound) ++(tolLat ? r.tolLit : r.litSilent);
            if (std::getenv ("PRV_METER_DEBUG") && ! plantOld && fr.heard != fr.shown)
                std::printf ("    (at %d +%d: out %.5f, meter %.5f%s)\n", fr.at, fr.n, fr.out, fr.meter, tolLat ? ", in a latency transition" : tolRoute ? ", in a handover" : "");
        }
        return r;
    };
    const Run a = runOnce (false), b = runOnce (true);
    std::printf ("  %d screen frames (%d with sound): heard but dark %d, lit in silence %d; within a handover or a latency change's transition (allowed, defined): dark %d, lit %d\n",
                 a.frames, a.heardFrames, a.darkHeard, a.litSilent, a.tolDark, a.tolLit);
    std::printf ("  planted control (the scan ending at a newer chunk's delay): heard but dark %d - %s\n", b.darkHeard, b.darkHeard > 0 ? "caught" : "NOT CAUGHT");
    CHECK (a.heardFrames > 100 && a.darkHeard == 0 && a.litSilent == 0);
    CHECK (b.darkHeard > 0);

    // the history read against a straightforward reference (every entry, no early end): stamps written with delays falling and rising
    {
        auto song = std::make_unique<Song> (makeSong());
        for (auto& r : song->mixer.ret) for (auto& x : r.inserts) x = FxSlot {};
        auto& sl = song->mixer.ch[0].inserts[7]; sl.type = FxType::Plugin; sl.pluginKey = "A"; sl.pluginName = "A";   // (track 1: a latency that keeps changing)
        int lat = 3000;
        auto p = std::make_unique<Player>(); p->setSampleRate (48000); p->setSong (song.get());
        p->mixer().pluginFactory = [&] (int, const FxSlot&, double) -> std::unique_ptr<Effect> { return std::make_unique<VarLateFx> (&lat); };
        p->mixer().syncEffectsNow (song->mixer);
        std::mt19937 rng (7);
        int mism = 0, mismOld = 0, checks = 0;
        std::vector<float> L (512), R (512);
        p->playBlock (0);
        const int lats[] = { 3000, 0, 2000, 500, 4000, 100 };
        for (int k = 0; k < 600; ++k)
        {
            if (k % 37 == 0) lat = lats[(k / 37) % 6];
            if (k % 53 == 0) CHECK (mixroute::setTrackDest (song->mixer, 1, (k / 53) % 2));   // (and track 2 in and out of group 1)
            const int n = 64 + (int) (rng() % 449);
            p->render (L.data(), R.data(), n);
            if (k < 40) continue;
            const int64_t now = p->sampleClock();
            for (int q = 0; q < 4; ++q)
            {
                const int64_t to = now - (int64_t) (rng() % 4000), from = to - 1 - (int64_t) (rng() % 1500);
                p->meterPlantOldScan = false; const auto x = p->meterSpan (from, to);
                p->meterPlantOldScan = true; const auto y = p->meterSpan (from, to);
                p->meterPlantOldScan = false;
                const auto ref = p->meterSpanReference (from, to);
                ++checks;
                auto same = [] (const Player::Meters& u, const Player::Meters& v)
                {
                    bool eq = u.outL == v.outL && u.outR == v.outR && u.valid == v.valid;
                    for (int t = 0; t < kMaxTracks; ++t) eq = eq && u.track[t] == v.track[t] && u.trackIn[t] == v.trackIn[t];
                    for (int g = 0; g < kGroups; ++g) eq = eq && u.group[g] == v.group[g];
                    for (int r = 0; r < kReturns; ++r) eq = eq && u.ret[r] == v.ret[r];
                    return eq;
                };
                mism += ! same (x, ref);
                mismOld += ! same (y, ref);
            }
        }
        std::printf ("  against the reference read (every entry, delays rising and falling): %d of %d spans differ (planted control, the old scan: %d - %s)\n",
                     mism, checks, mismOld, mismOld > 0 ? "caught" : "NOT CAUGHT");
        CHECK (mism == 0 && mismOld > 0);
    }
}

// ---- (Production Workflow D8) modulators moving modulators: every modulator runs after the ones moving it (whatever their numbers), a
// link into a circle is refused when editing and ignored when playing, links move continuous controls and route AMOUNTs, automation moves
// them too; nothing changes for a song without links (the legacy renders' hashes elsewhere: routinglegacy, mod-ext legacy) (PRV_ONLY=modlinks)
static void testModLinks()
{
    std::printf ("\n== D8: modulator links - order, controls and AMOUNTs moved, circles refused / ignored, automation\n");
    auto fresh = [] { auto e = std::make_unique<ModEngine>(); e->prepare (48000); e->reset(); return e; };
    const int slot = trackSlot (0, 0);
    auto macro = [] (Modulator& md, float v) { md.source = ModSource::Macro; md.p[0] = v; };
    auto toSlot = [&] (Modulator& md, int k, int param, float amt) { ModRoute r; r.target = slot; r.param = param; r.amount = amt; md.route[k] = r; };
    auto link = [] (Modulator& md, int k, int to, int param, float amt) { ModRoute r; r.target = kModModBase + to; r.param = param; r.amount = amt; md.route[k] = r; };
    // 1. mod 6 (MACRO 0.6) moves mod 3's route AMOUNT (0.1) by 0.25: 0.1 + 2 x 0.6 x 0.25 = 0.4 - though mod 3 comes first by number
    {
        ModSettings s;
        macro (s.mod[2], 1.0f); toSlot (s.mod[2], 0, 0, 0.1f);
        macro (s.mod[5], 0.6f); link (s.mod[5], 0, 2, kModParams + 0, 0.25f);
        auto e = fresh(); e->run (s, 256, 120.0);
        const float got = e->slotOffset[slot][0];
        std::printf ("  1. a route's AMOUNT moved by a modulator numbered after it: offset %.4f (0.4000: run after the one moving it)\n", got);
        CHECK (std::abs (got - 0.4f) < 1e-5f);
    }
    // 2. mod 1 (MACRO 0.5) moves mod 2's VALUE (0.2) by 0.5: 0.45 reaches its target
    {
        ModSettings s;
        macro (s.mod[0], 0.5f); link (s.mod[0], 0, 1, 0, 0.5f);
        macro (s.mod[1], 0.2f); toSlot (s.mod[1], 0, 1, 1.0f);
        auto e = fresh(); e->run (s, 256, 120.0);
        std::printf ("  2. a control (VALUE) moved: offset %.4f (0.4500)\n", e->slotOffset[slot][1]);
        CHECK (std::abs (e->slotOffset[slot][1] - 0.45f) < 1e-5f);
    }
    // 3. a chain of three, numbered backwards (mod 9 moves mod 5 moves mod 2): each in turn
    {
        ModSettings s;
        macro (s.mod[8], 1.0f); link (s.mod[8], 0, 4, 0, 0.2f);
        macro (s.mod[4], 0.1f); link (s.mod[4], 0, 1, 0, 1.0f);
        macro (s.mod[1], 0.0f); toSlot (s.mod[1], 0, 2, 1.0f);
        auto e = fresh(); e->run (s, 256, 120.0);
        std::printf ("  3. a chain backwards (9 -> 5 -> 2): offset %.4f (0.3000)\n", e->slotOffset[slot][2]);
        CHECK (std::abs (e->slotOffset[slot][2] - 0.3f) < 1e-5f);
    }
    // 4. circles: refused when editing (linkWouldCycle); in a song that has one anyway (a damaged file), one link of it ignored, counted
    {
        ModSettings s;
        macro (s.mod[0], 0.5f); macro (s.mod[1], 0.5f);
        link (s.mod[0], 0, 1, 0, 0.5f);
        const bool refused = s.linkWouldCycle (1, 0) && s.linkWouldCycle (0, 0) && ! s.linkWouldCycle (0, 1);
        link (s.mod[1], 0, 0, 0, 0.5f);   // (as a damaged file might hold it)
        toSlot (s.mod[1], 1, 3, 1.0f);
        auto e = fresh(); e->run (s, 256, 120.0);
        const float a = e->slotOffset[slot][3];
        auto e2 = fresh(); e2->run (s, 256, 120.0);
        std::printf ("  4. a circle: refused when editing %s; played anyway: %d link ignored, the result the same every time %s (%.4f)\n",
                     refused ? "yes" : "NO", e->uiLinksIgnored.load(), a == e2->slotOffset[slot][3] ? "yes" : "NO", a);
        CHECK (refused && e->uiLinksIgnored.load() == 1 && a == e2->slotOffset[slot][3]);
    }
    // 5. an LFO's RATE moved by a constant equals that RATE set (the same wave), and automation on it equals the knob there
    {
        ModSettings a, b, c;
        a.mod[3].source = ModSource::Lfo; a.mod[3].p[1] = 0.3f; toSlot (a.mod[3], 0, 0, 1.0f);
        b = a; b.mod[3].p[1] = 0.5f;
        macro (a.mod[0], 0.5f); link (a.mod[0], 0, 3, 1, 0.4f);   // (0.3 + 0.5 x 0.4 = 0.5)
        auto ea = fresh(), eb = fresh(), ec = fresh();
        c = a; c.mod[0] = Modulator {};   // (no link: its RATE automated to 0.5 instead)
        ec->setParamAuto (3, 1, 0.5f);
        float worstAB = 0, worstAC = 0;
        for (int k = 0; k < 400; ++k)
        {
            ea->run (a, 128, 120.0); eb->run (b, 128, 120.0); ec->run (c, 128, 120.0);
            worstAB = std::max (worstAB, std::abs (ea->slotOffset[slot][0] - eb->slotOffset[slot][0]));
            worstAC = std::max (worstAC, std::abs (ec->slotOffset[slot][0] - eb->slotOffset[slot][0]));
        }
        std::printf ("  5. an LFO's RATE moved to 0.5 / automated to 0.5 / set to 0.5: largest difference %.6f / %.6f (the same wave)\n", worstAB, worstAC);
        CHECK (worstAB < 1e-5f && worstAC < 1e-5f);
    }
    // 6. a route AMOUNT automated: 0.75 of the lane = +0.5
    {
        ModSettings s; macro (s.mod[7], 1.0f); toSlot (s.mod[7], 2, 4, -0.8f);
        auto e = fresh(); e->setParamAuto (7, kModParams + 2, 0.75f); e->run (s, 256, 120.0);
        const float on = e->slotOffset[slot][4];
        e->setParamAuto (7, kModParams + 2, -1.0f); e->run (s, 256, 120.0);
        std::printf ("  6. a route's AMOUNT automated: %.4f (0.5000), released: %.4f (-0.8000)\n", on, e->slotOffset[slot][4]);
        CHECK (std::abs (on - 0.5f) < 1e-5f && std::abs (e->slotOffset[slot][4] + 0.8f) < 1e-6f);
    }
    // 7. no links, no automation: exactly the engine's old path - one step a block, never ahead of it (its output against the trace recorded
    // before: mod_legacy_trace.f32, PRV_ONLY=modext; and the legacy render hashes) - whatever the block sizes; and once a link has come and
    // gone, the steps' run-ahead is used up, never run twice
    {
        ModSettings s; s.mod[0].source = ModSource::Lfo; s.mod[0].p[1] = 0.45f; toSlot (s.mod[0], 0, 0, 0.7f);
        s.mod[9].source = ModSource::Random; s.mod[9].p[0] = 0.6f; toSlot (s.mod[9], 0, 1, 0.3f);
        auto e1 = fresh();
        std::mt19937 rng (3);
        bool never = true;
        for (int k = 0; k < 300; ++k) { e1->run (s, 1 + (int) (rng() % 700), 128.0); never = never && e1->aheadSamples() == 0; }
        ModSettings withLink = s; macro (withLink.mod[20], 0.0f); link (withLink.mod[20], 0, 9, 0, 0.0f);
        auto e2 = fresh(), e3 = fresh();
        for (int k = 0; k < 40; ++k)
        {
            e2->run (k == 10 ? withLink : s, 200, 128.0);
            e3->run (k == 10 ? withLink : s, 200, 128.0);
        }
        const bool ahead = e2->aheadSamples() == 0;   // (used up once the link went)
        // the LFO's phase after the link came and went: the same as one that never had it, to within rounding (the steps sum the same time)
        auto e4 = fresh(); for (int k = 0; k < 40; ++k) e4->run (s, 200, 128.0);
        const float d = std::abs (e2->slotOffset[slot][0] - e4->slotOffset[slot][0]);
        std::printf ("  7. no links: one step a block, never ahead (any block sizes) %s; a link come and gone: run-ahead used up %s, the wave where it would be (difference %.2e)\n",
                     never ? "yes" : "NO", ahead ? "yes" : "NO", d);
        CHECK (never && ahead && d < 1e-5f);
    }
    // 8. no allocation while running with links
    {
        ModSettings s; macro (s.mod[1], 0.3f); link (s.mod[1], 0, 0, 0, 0.5f); macro (s.mod[0], 0.1f); toSlot (s.mod[0], 0, 0, 1.0f);
        auto e = fresh(); e->run (s, 64, 120.0);
        gTestAllocs = 0; tAllocCount = true;
        for (int k = 0; k < 100; ++k) e->run (s, 64, 120.0);
        tAllocCount = false;
        std::printf ("  8. allocations while running with links: %ld\n", gTestAllocs.load());
        CHECK (gTestAllocs.load() == 0);
    }
    // 10. (CP5 / CP6 review C) consistency across buffer sizes: an LFO whose RATE another LFO moves, run 4 s at 64 / 128 / 256 / 480 / 512,
    // sampled every 7680 samples (a multiple of every size) against 64. With links the modulators work in 32-sample steps whatever the
    // buffer (every size here a multiple of 32): the same wave exactly. Planted control: once a block, as without links - it drifts
    {
        ModSettings s;
        s.mod[0].source = ModSource::Lfo; s.mod[0].p[1] = 0.62f; link (s.mod[0], 0, 1, 1, 0.3f);
        s.mod[1].source = ModSource::Lfo; s.mod[1].p[1] = 0.55f; toSlot (s.mod[1], 0, 5, 1.0f);
        auto trace = [&] (int n, bool plant)
        {
            auto e = fresh(); e->plantBlockRate = plant; std::vector<float> v;
            for (int t = 0; t < 192000; t += n) { e->run (s, n, 120.0); if ((t + n) % 7680 == 0) v.push_back (e->slotOffset[slot][5]); }
            return v;
        };
        float worst[2] = { 0, 0 }; int compared = 0;
        for (int plant : { 0, 1 })
        {
            const auto ref = trace (64, plant);
            for (int n : { 128, 256, 480, 512 })
            {
                const auto v = trace (n, plant);
                for (size_t i = 0; i < std::min (v.size(), ref.size()); ++i) { worst[plant] = std::max (worst[plant], std::abs (v[i] - ref[i])); compared += plant == 0; }
            }
        }
        std::printf ("  10. a RATE moved by another LFO, at 128 / 256 / 480 / 512 against 64: largest difference %.6f over %d points (the same wave); "
                     "planted control (once a block): %.4f - %s\n", worst[0], compared, worst[1], worst[1] > 0.01f ? "caught" : "NOT CAUGHT");
        CHECK (compared > 80 && worst[0] < 1e-5f && worst[1] > 0.01f);
    }
    // 11. (CP12 review D3) only continuous controls can be moved: every switch, mode, choice and note choice refused - and a link to one
    // in a file (a damaged or older file) moves nothing
    {
        std::vector<std::string> moved, refused;
        auto addOnce = [] (std::vector<std::string>& v, const std::string& x) { if (std::find (v.begin(), v.end(), x) == v.end()) v.push_back (x); };
        auto join = [] (const std::vector<std::string>& v) { std::string o; for (const auto& x : v) o += (o.empty() ? "" : ", ") + x; return o; };
        bool right = true;
        for (auto src : { ModSource::Lfo, ModSource::Follower, ModSource::Stepper, ModSource::Random, ModSource::Key, ModSource::Velocity,
                          ModSource::Macro, ModSource::Env, ModSource::Mseg })
        {
            const auto& ps = modParams (src);
            for (int i = 0; i < (int) ps.size(); ++i)
            {
                const auto& nm = ps[(size_t) i].name;
                const bool discrete = ps[(size_t) i].toggle || nm == "SHAPE" || nm == "NOTES FROM" || nm == "TRACK" || nm == "STEPS" || nm == "LOW NOTE" || nm == "HIGH NOTE";
                const bool can = modLinkable (src, i);
                right = right && modModulatable (src, i) == ! (ps[(size_t) i].toggle || nm == "SHAPE" || nm == "NOTES FROM" || nm == "TRACK" || nm == "STEPS");   // (automation: notes too)
                right = right && can == ! discrete;
                addOnce (can ? moved : refused, nm);
            }
            for (int k = 0; k < kModRoutes; ++k) right = right && modLinkable (src, kModParams + k);   // (route AMOUNTs: continuous)
        }
        // a link to LFO 1's SYNC (a switch) from a file: the LFO keeps its own setting
        ModSettings s; s.mod[0].source = ModSource::Lfo; s.mod[0].p[1] = 0.4f; s.mod[0].p[2] = 0.0f; toSlot (s.mod[0], 0, 0, 1.0f);
        macro (s.mod[5], 1.0f); link (s.mod[5], 0, 0, 2, 1.0f);
        ModSettings plain = s; plain.mod[5].route[0] = ModRoute {};
        auto a = fresh(), b = fresh();
        float d = 0;
        for (int k = 0; k < 50; ++k) { a->run (s, 256, 128.0); b->run (plain, 256, 128.0); d = std::max (d, std::abs (a->slotOffset[slot][0] - b->slotOffset[slot][0])); }
        std::printf ("  11. D3: links move continuous controls only - moved: %s; refused: %s (%s; automation also sets LOW / HIGH NOTE); a link to SYNC in a file moves nothing (difference %.6f)\n",
                     join (moved).c_str(), join (refused).c_str(), right ? "right" : "WRONG", d);
        CHECK (right && d == 0.0f);
    }
    // 9. an AUTOMATION lane and a track's V knob on modulators' controls reach them while playing (and are let go of when the lane goes)
    {
        auto song = std::make_unique<Song> (makeSong());
        auto& mods = song->mixer.mods;
        mods.mod[0].source = ModSource::Lfo; mods.mod[0].p[1] = 0.2f;
        initFxSlot (song->mixer.slot (slot), FxType::Filter);
        { ModRoute r; r.target = slot; r.param = 0; r.amount = 0.5f; mods.mod[0].route[0] = r; }
        AutoLane ln; ln.target = kModModBase + 0; ln.param = 1; ln.points = { AutoPoint { 0.0f, 0.65f, 0.0f } };
        song->blocks[0].lanes = { ln };
        auto p = std::make_unique<Player>(); p->setSampleRate (48000); p->setSong (song.get());
        p->mixer().syncEffectsNow (song->mixer); p->playBlock (0);
        std::vector<float> L (256), R (256);
        for (int k = 0; k < 8; ++k) p->render (L.data(), R.data(), 256);
        const float laneVal = p->mixer().mods.paramAutomation (0, 1);
        std::printf ("  9. an AUTOMATION lane on MOD 1's RATE while playing: %.3f (0.650)\n", laneVal);
        CHECK (std::abs (laneVal - 0.65f) < 1e-4f);
    }
}

// ---- (CP12 review B) linked modulation and how the audio is split into blocks: irregular lengths, the tracker's ticks, variable host
// buffers, 44.1 / 48 / 96 kHz, automation arriving inside blocks; linked LFOs, an envelope and route AMOUNTs. (1) The modulators
// themselves: every value at every step of the grid identical whatever the partition (bit for bit). (2) The rendered audio of a song
// whose tracks' volumes they move: against the same song rendered at 64, within the control-rate tolerance documented in
// MIXER_TRANSITIONS.md s7 (a block's modulated volume ramps between block ends; the steps run up to 31 samples ahead). Planted control:
// once a block, as before the grid (PRV_ONLY=modbuffers)
static void testModBuffers()
{
    std::printf ("\n== CP12 review B: linked modulation whatever the block partition - irregular blocks, ticks, host buffers, 44.1 / 48 / 96 kHz, automation in blocks\n");
    const int slot = trackSlot (0, 0);
    auto build = [&] (ModSettings& s)
    {
        auto lnk = [] (Modulator& md, int k, int to, int param, float amt) { ModRoute r; r.target = kModModBase + to; r.param = param; r.amount = amt; md.route[k] = r; };
        auto toS = [&] (Modulator& md, int k, int param, float amt) { ModRoute r; r.target = slot; r.param = param; r.amount = amt; md.route[k] = r; };
        s.mod[0].source = ModSource::Lfo; s.mod[0].p[1] = 0.62f; lnk (s.mod[0], 0, 1, 1, 0.3f); lnk (s.mod[0], 1, 2, 0, 0.4f);   // (LFO A: B's RATE, C's ATTACK)
        s.mod[1].source = ModSource::Lfo; s.mod[1].p[1] = 0.5f; toS (s.mod[1], 0, 0, 0.8f);                                   // (LFO B)
        s.mod[2].source = ModSource::Env; s.mod[2].p[0] = 0.3f; s.mod[2].p[1] = 0.4f; s.mod[2].p[2] = 0.5f; s.mod[2].p[3] = 0.4f; toS (s.mod[2], 0, 1, 0.6f);   // (ENV C)
        s.mod[3].source = ModSource::Lfo; s.mod[3].p[1] = 0.7f; s.mod[3].p[2] = 1.0f; lnk (s.mod[3], 0, 2, kModParams + 0, 0.5f);   // (LFO D, synced: C's AMOUNT)
    };
    // (1) the engine alone. Notes and an automation move at fixed times - each partition split there too, as the tracker's ticks split it
    int exactRuns = 0, exactAll = 0; long compared = 0, appliedPoints = 0; float plantWorst = 0, appliedWorst = 0, leadWorst = 0;
    for (double rate : { 44100.0, 48000.0, 96000.0 })
    {
        ModSettings s; build (s);
        const int total = (int) (rate * 3.0);
        const std::vector<int> events = { (int) (rate * 0.25), (int) (rate * 0.9), (int) (rate * 1.37) + 7, (int) (rate * 2.1) + 13 };   // (notes on / off, an automation)
        auto runPart = [&] (std::function<int (int)> nextLen, bool plant, bool lead = false)
        {
            auto ep = std::make_unique<ModEngine>(); ModEngine& e = *ep;   // (off the stack)
            e.prepare (rate); e.reset(); e.plantBlockRate = plant; e.plantLead = lead;
            std::map<int64_t, std::array<float, 4>> at;   // (grid time -> the four modulators' own values at that step)
            std::map<int64_t, std::array<float, 2>> applied;   // (a block's last sample -> what its routes apply there)
            int t = 0, k = 0;
            while (t < total)
            {
                int len = std::max (1, nextLen (k++));
                for (int ev : events) if (ev > t && ev < t + len) len = ev - t;   // (split where an event is, as at a tick)
                len = std::min (len, total - t);
                for (size_t i = 0; i < events.size(); ++i)
                    if (events[i] == t)
                    {
                        if (i == 0 || i == 2) e.noteOn (0, 37, 0.8f);
                        if (i == 1) e.noteOff (0);
                        if (i == 3) e.setParamAuto (1, 1, 0.8f);   // (LFO B's RATE automated, mid-block for the grid)
                    }
                e.run (s, len, 120.0);
                t += len;
                at[(int64_t) t + e.aheadSamples()] = { e.uiOut[0].load(), e.uiOut[1].load(), e.uiOut[2].load(), e.uiOut[3].load() };
                applied[(int64_t) t] = { e.slotOffset[slot][0], e.slotOffset[slot][1] };
            }
            return std::make_pair (at, applied);
        };
        std::mt19937 rng (11);
        const auto refBoth = runPart ([] (int) { return ModEngine::kLinkStep; }, false);   // (every step of the grid)
        const auto& ref = refBoth.first;
        const auto& refApplied = refBoth.second;
        const std::vector<std::pair<const char*, std::function<int (int)>>> parts = {
            { "1", [] (int) { return 1; } }, { "64", [] (int) { return 64; } }, { "37", [] (int) { return 37; } }, { "441", [] (int) { return 441; } }, { "1000", [] (int) { return 1000; } },
            { "random 1-1024", [&rng] (int) { return 1 + (int) (rng() % 1024); } }, { "64 / 480 / 17 / 512", [] (int k) { static const int z[] = { 64, 480, 17, 512 }; return z[k % 4]; } } };
        for (const auto& pp : parts)
        {
            const auto gotBoth = runPart (pp.second, false);
            const auto& got = gotBoth.first;
            const auto leadApplied = runPart (pp.second, false, true).second;
            bool exact = true; int common = 0;
            for (const auto& [gt, v] : got) if (auto it = ref.find (gt); it != ref.end()) { ++common; exact = exact && it->second == v; }
            // what a block applies at its last sample: the grid's steps either side of it, in proportion (to rounding) - not a step ahead
            for (int pl = 0; pl < 2; ++pl)
                for (const auto& [bt, v] : pl == 0 ? gotBoth.second : leadApplied)
                {
                    const int64_t g0 = bt / ModEngine::kLinkStep * ModEngine::kLinkStep, g1 = g0 + ModEngine::kLinkStep;
                    const auto a = refApplied.find (g0), b = refApplied.find (g1);
                    if (a == refApplied.end() || b == refApplied.end() || bt < ModEngine::kLinkStep) continue;
                    const float f = (float) (bt - g0) / (float) ModEngine::kLinkStep;
                    float& w = pl == 0 ? appliedWorst : leadWorst;
                    for (int q = 0; q < 2; ++q) w = std::max (w, std::abs (v[(size_t) q] - (a->second[(size_t) q] + (b->second[(size_t) q] - a->second[(size_t) q]) * f)));
                    appliedPoints += pl == 0;
                }
            ++exactAll; exactRuns += exact && common > 50; compared += common;
            if (! exact || common <= 50) std::printf ("     %s at %.0f Hz: %s over %d grid points\n", pp.first, rate, exact ? "identical" : "DIFFERENT", common);
            const auto pl = runPart (pp.second, true).first;
            for (const auto& [gt, v] : pl) if (auto it = ref.find (gt); it != ref.end()) for (int q = 0; q < 4; ++q) plantWorst = std::max (plantWorst, std::abs (it->second[(size_t) q] - v[(size_t) q]));
        }
    }
    std::printf ("  (1) the modulators (LFO A -> B's RATE and C's ATTACK, LFO B, ENV C, LFO D synced -> C's route AMOUNT): %d of %d partitions bit-identical to the grid's own steps at every point they share (%ld points; 3 rates x 7 partitions, notes, automation inside blocks); planted once-a-block: %.4f apart - %s\n",
                 exactRuns, exactAll, compared, plantWorst, plantWorst > 0.01f ? "caught" : "NOT CAUGHT");
    std::printf ("      what each block applies at its last sample: the grid's two steps either side in proportion, at %ld block ends - largest difference %.1e (rounding; allowed 1e-5);\n"
                 "      planted (the step ahead applied as it is): %.4f - %s\n",
                 appliedPoints, appliedWorst, leadWorst, leadWorst > 1e-3f ? "caught" : "NOT CAUGHT");
    CHECK (exactRuns == exactAll && compared > 10000 && plantWorst > 0.01f && appliedPoints > 10000 && appliedWorst < 1e-5f && leadWorst > 1e-3f);

    // (2) the rendered audio: a song whose two tracks' VOLUMEs the linked modulators move (LFO B track 1, ENV C track 2), each track alone,
    // through the Player (its ticks inside the blocks, its mixer chunks of at most MixerEngine::kMaxBlock). The reference: blocks of one
    // grid step. Every other partition must be exactly the reference with each mixer chunk's volume glide drawn straight between the
    // values at the chunk's ends (MIXER_TRANSITIONS.md s7: the control-rate rule every modulation has always had) - to rounding. What that
    // glide itself makes (largest difference from the reference) is reported, not judged: it is the documented control-rate tolerance.
    // Planted control: once a block (the partition renders only)
    float modelWorst[3] = { 0, 0, 0 }, glide = 0, peak = 0, laneWorst = -1.0f, laneSeen = 0; long modelPoints = 0;
    for (int lanes : { 0, 1 })
    for (double rate : { 44100.0, 48000.0, 96000.0 })
        for (int solo : { 0, 1 })
        {
            if (lanes && solo == 0) continue;   // (the lane moves ENV C's AMOUNT - track 2)
            const int total = (int) (rate * 2.0);
            std::vector<float> G;   // (the volume the routes apply at each grid point - from the reference)
            auto render = [&] (std::function<int (int)> nextLen, int plant, std::vector<int>* chunks, bool recordG, bool lanes)
            {
                auto song = std::make_unique<Song> (makeSong());
                for (auto& blk : song->blocks) for (int l = 0; l < 64; ++l) for (int t = 0; t < kMixTracks; ++t) if (t != solo) blk.at (l, t) = Cell {};
                for (auto& r : song->mixer.ret) for (auto& x : r.inserts) x = FxSlot {};
                ModSettings& s = song->mixer.mods; build (s);
                for (auto& md : s.mod) for (auto& r : md.route) if (r.valid() && r.target == slot) { r.target = kModStripBase + (r.param == 0 ? 0 : 1); r.param = 0; }
                if (lanes)
                {
                    // (3) an automation lane moving LFO D's route AMOUNT (into ENV C's AMOUNT) through the blocks: 0.9 to 0.2 over 48 lines
                    AutoLane lb; lb.target = kModModBase + 3; lb.param = kModParams + 0; lb.points = { AutoPoint { 0.0f, 0.9f, 0.0f }, AutoPoint { 48.0f, 0.2f, 0.0f } };
                    song->blocks[0].lanes = { lb };
                }
                auto p = std::make_unique<Player>(); p->setSampleRate (rate); p->setSong (song.get()); p->options.model = PaulaOptions::Model::Clean;
                p->mixer().mods.plantBlockRate = plant == 1; p->mixer().mods.plantNoteAtBlock = plant == 2;
                p->mixer().syncEffectsNow (song->mixer); p->playBlock (0);
                std::vector<float> L (2048), R (2048), out;
                if (recordG) G.assign (1, 1.0f);
                int k = 0;
                while ((int) out.size() < total)
                {
                    const int n = std::min (nextLen (k++), total - (int) out.size());
                    p->render (L.data(), R.data(), n);
                    out.insert (out.end(), L.begin(), L.begin() + n);
                    if (chunks) for (int d = 0; d < n; d += MixerEngine::kMaxBlock) chunks->push_back (std::min (n - d, (int) MixerEngine::kMaxBlock));
                    if (recordG) G.push_back (p->mixer().mods.stripMul[solo][0]);
                }
                return out;
            };
            const int step = ModEngine::kLinkStep;
            const auto ref = render ([step] (int) { return step; }, 0, nullptr, true, lanes == 1);
            // (3) the lane is read at the start of each mixer chunk, as every automation lane always has been - and its position holds
            // through the last tick of each line (NEW-062, existing, not changed here): between the reference's chunks (32) and these (up to
            // MixerEngine::kMaxBlock) a reading is at most kMaxBlock + one tick apart in time; through D (at most 1) into C's AMOUNT (x 2, the
            // -1 .. 1 range, and x 2 again, the link) onto ENV C (at most 1) the volume moves at most 4x the lane's slope over that
            const double tickSamples = 2.5 / 125.0 * rate, lineSamples = 6.0 * tickSamples;   // (the test song: speed 6, 125 BPM)
            const float laneBound = (float) (4.0 * 0.7 / (48.0 * lineSamples) * (MixerEngine::kMaxBlock + tickSamples));
            auto Gl = [&] (int64_t t) { const size_t k = (size_t) (t / step); const float f = (float) (t % step) / (float) step; return k + 1 < G.size() ? G[k] + (G[k + 1] - G[k]) * f : G.back(); };
            std::mt19937 rng (5);
            for (auto part : std::vector<std::function<int (int)>> { [] (int) { return 1; }, [] (int) { return 441; }, [] (int) { return 1000; },
                                                                     [&rng] (int) { return 1 + (int) (rng() % 1024); } })
                for (int plant : { 0, 1, 2 })
                {
                    if (lanes && plant) continue;
                    std::vector<int> chunks;
                    const auto got = render (part, plant, &chunks, false, lanes == 1);
                    int64_t t0 = 0;
                    for (int n : chunks)
                    {
                        const float g0 = Gl (t0), g1 = Gl (t0 + n);
                        for (int i = 0; i < n; ++i)
                        {
                            const int64_t j = t0 + i;
                            const float gp = g0 + (g1 - g0) * ((float) (i + 1) / (float) n), gr = Gl (j + 1);
                            const float predicted = ref[(size_t) j] * gp / gr;
                            if (lanes)
                            {
                                const float pre = std::abs (ref[(size_t) j] / gr);
                                laneWorst = std::max (laneWorst, std::abs (got[(size_t) j] - predicted) - pre * laneBound);
                                laneSeen = std::max (laneSeen, std::abs (got[(size_t) j] - predicted));
                                continue;
                            }
                            modelWorst[plant] = std::max (modelWorst[plant], std::abs (got[(size_t) j] - predicted));
                            if (plant == 0) { glide = std::max (glide, std::abs (got[(size_t) j] - ref[(size_t) j])); peak = std::max (peak, std::abs (ref[(size_t) j])); ++modelPoints; }
                        }
                        t0 += n;
                    }
                }
        }
    std::printf ("  (2) the rendered audio (each modulated track alone; blocks 1 / 441 / 1000 / random 1-1024 at 44.1 / 48 / 96 kHz, %ld samples):\n"
                 "      the reference with each"
                 " mixer chunk's volume glide drawn between its ends - largest difference %.1e (rounding; allowed 1e-4);\n      planted once-a-block: %.4f - %s;"
                 " planted notes seen by the block's step: %.4f - %s\n"
                 "      (the glide itself, the control-rate tolerance - reported: largest difference from the reference %.4f at a peak of %.2f)\n",
                 modelPoints, modelWorst[0], modelWorst[1], modelWorst[1] > 1e-3f ? "caught" : "NOT CAUGHT",
                 modelWorst[2], modelWorst[2] > 1e-3f ? "caught" : "NOT CAUGHT", glide, peak);
    CHECK (modelPoints > 1000000 && modelWorst[0] < 1e-4f && modelWorst[1] > 1e-3f && modelWorst[2] > 1e-3f);
    std::printf ("  (3) with an automation lane moving a link's AMOUNT (read at each mixer chunk's start, as all automation): the model above off by at most\n"
                 "      %.4f, within the lane's own reading tolerance everywhere (%s; its slope x (%d samples + a tick), x 4 through the links)\n",
                 laneSeen, laneWorst <= 1e-4f ? "yes" : "NO", (int) MixerEngine::kMaxBlock);
    CHECK (laneWorst <= 1e-4f && laneSeen > 0.0f);
}

// ---- (Production Workflow item 9, CP12 review priority 1) TRACK ORDER in the engine: a drag's order, refusals; the player and its mixer
// moving what they hold for each track with it (the same effect instances; nothing to make afterwards; echoes still ringing after STOP
// carry on from their new places); no allocation; the 8CH GRIT model measured (PRV_ONLY=trackorder)
static void testTrackOrder()
{
    std::printf ("\n== item 9: track order - the drag's order, refusals, the engine's own state moved with its track, nothing allocated\n");
    // the drag: track 2 to place 6 (3..6 move up one); back; refusals
    const auto p = trackMovePerm (1, 5, 8);
    const bool drag = p[1] == 5 && p[2] == 1 && p[5] == 4 && p[0] == 0 && p[6] == 6 && p[12] == 12 && isTrackPerm (p)
                      && inverseTrackPerm (p)[5] == 1 && trackMovePerm (5, 1, 8)[5] == 1 && trackMovePerm (5, 1, 8)[1] == 2;
    auto song = std::make_unique<Song> (makeSong());
    song->numTracks = 6;
    TrackPerm bad = p; bad[3] = bad[4];
    const bool refused = ! applyTrackOrder (*song, bad) && ! applyTrackOrder (*song, trackMovePerm (2, 2, 6))
                         && ! applyTrackOrder (*song, trackMovePerm (1, 7, 16));   // (not a permutation; nothing moves; past the song's tracks)
    std::printf ("  a drag's order (2 to 6, those between up one; and back) %s; refused: two tracks to one place, nothing moving, a track past the song's %s\n",
                 drag ? "right" : "WRONG", refused ? "yes" : "NO");
    CHECK (drag && refused);

    // the engine: an echo on track 1's insert, a filter on track 2's; played, stopped (the echo rings on); the tracks moved in the player
    // (track 1 to place 4) against the same song moved before playing it - the ringing tail the same, from its new place
    auto make = [] ()
    {
        auto s = std::make_unique<Song> (makeSong());
        s->numTracks = 8;
        for (auto& r : s->mixer.ret) for (auto& x : r.inserts) x = FxSlot {};
        initFxSlot (s->mixer.slot (trackSlot (0, 0)), FxType::Delay);
        initFxSlot (s->mixer.slot (trackSlot (1, 2)), FxType::Filter);
        fxid::ensure (*s);
        return s;
    };
    auto run = [] (Song& sg, bool moveAfterStop, const TrackPerm& perm, Effect** echoBefore, Effect** echoAfter, bool* nothingToMake, long* allocs)
    {
        auto pl = std::make_unique<Player>(); pl->setSampleRate (48000); pl->setSong (&sg); pl->options.model = PaulaOptions::Model::Clean;
        pl->mixer().syncEffectsNow (sg.mixer); pl->playBlock (0);
        std::vector<float> L (480), R (480), tail;
        for (int i = 0; i < 60; ++i) pl->render (L.data(), R.data(), 480);
        pl->stop();
        if (moveAfterStop)
        {
            if (echoBefore) *echoBefore = pl->mixer().effectAt (trackSlot (0, 0));
            auto moved = std::make_unique<Song> (sg);
            applyTrackOrder (*moved, perm);
            std::swap (sg, *moved);   // (as the app: the song swapped, the engine's state moved - under its lock)
            gTestAllocs = 0; tAllocCount = true;
            pl->permuteTracks (perm);
            tAllocCount = false;
            if (allocs) *allocs = gTestAllocs.load();
            if (echoAfter) *echoAfter = pl->mixer().effectAt (trackSlot (perm[0], 0));
            if (nothingToMake) *nothingToMake = pl->mixer().plan (sg.mixer).empty();
        }
        for (int i = 0; i < 100; ++i) { pl->render (L.data(), R.data(), 480); tail.insert (tail.end(), L.begin(), L.end()); tail.insert (tail.end(), R.begin(), R.end()); }
        return tail;
    };
    const auto perm = trackMovePerm (0, 3, 8);
    // reference: the moved song played from the start, stopped at the same place (each track's echo, filter and sound where it now is)
    auto ref = make(); applyTrackOrder (*ref, perm);
    const auto tRef = run (*ref, false, perm, nullptr, nullptr, nullptr, nullptr);
    auto live = make();
    Effect* before = nullptr; Effect* after = nullptr; bool nothing = false; long allocs = -1;
    const auto tLive = run (*live, true, perm, &before, &after, &nothing, &allocs);
    float d = 0, pk = 0;
    for (size_t i = 0; i < tRef.size() && i < tLive.size(); ++i) { d = std::max (d, std::abs (tRef[i] - tLive[i])); pk = std::max (pk, std::abs (tRef[i])); }
    // planted: the player's state left where it was (the song moved, the engine not)
    auto plantSong = make();
    auto tPlant = [&]
    {
        auto pl = std::make_unique<Player>(); pl->setSampleRate (48000); pl->setSong (plantSong.get()); pl->options.model = PaulaOptions::Model::Clean;
        pl->mixer().syncEffectsNow (plantSong->mixer); pl->playBlock (0);
        std::vector<float> L (480), R (480), tail;
        for (int i = 0; i < 60; ++i) pl->render (L.data(), R.data(), 480);
        pl->stop();
        auto moved = std::make_unique<Song> (*plantSong); applyTrackOrder (*moved, perm); std::swap (*plantSong, *moved);
        pl->mixer().syncEffectsNow (plantSong->mixer);   // (the effects made again where they now are: the echo's tail lost)
        for (int i = 0; i < 100; ++i) { pl->render (L.data(), R.data(), 480); tail.insert (tail.end(), L.begin(), L.end()); tail.insert (tail.end(), R.begin(), R.end()); }
        return tail;
    }();
    float dp = 0; for (size_t i = 0; i < tRef.size() && i < tPlant.size(); ++i) dp = std::max (dp, std::abs (tRef[i] - tPlant[i]));
    std::printf ("  moved after STOP with an echo ringing: the same effect instance at the new place %s; nothing to make afterwards %s; allocations %ld;\n"
                 "  the tail against the song moved before playing: largest difference %.2e at a peak of %.3f (allowed 1e-5); planted (effects made again): %.3f - %s\n",
                 before != nullptr && before == after ? "yes" : "NO", nothing ? "yes" : "NO", allocs, d, pk, dp, dp > 1e-3f ? "caught" : "NOT CAUGHT");
    CHECK (before != nullptr && before == after && nothing && allocs == 0 && d < 1e-5f && pk > 1e-3f && dp > 1e-3f);

    // the 8CH GRIT model (Amiga, 8-bit, tracks 1 + 5, 2 + 6, ... mixed together into 8 bits by their places): measured, not changed
    auto grit = [&] (bool moved)
    {
        auto s = std::make_unique<Song> (makeSong()); s->numTracks = 8;
        for (int l = 0; l < 64; l += 4) s->blocks[0].at (l, 4) = Cell { 30, 1, 0, 0 };   // (tracks 1 and 5 sound together: one Paula channel)
        if (moved) applyTrackOrder (*s, trackMovePerm (4, 6, 8));
        auto pl = std::make_unique<Player>(); pl->setSampleRate (48000); pl->setSong (s.get());
        pl->options.model = PaulaOptions::Model::A500; pl->options.eightBit = true; pl->options.crunch8ch = true;
        pl->playSong (0);
        std::vector<float> L (480), R (480), out;
        for (int i = 0; i < 200; ++i) { pl->render (L.data(), R.data(), 480); out.insert (out.end(), L.begin(), L.end()); }
        return out;
    };
    const auto g0 = grit (false), g1 = grit (true);
    double e = 0, sig = 0;
    for (size_t i = 0; i < g0.size(); ++i) { e += (double) (g0[i] - g1[i]) * (g0[i] - g1[i]); sig += (double) g0[i] * g0[i]; }
    const double db = sig > 0 && e > 0 ? 10.0 * std::log10 (e / sig) : -200.0;
    // planted: the moved tracks on their places' channels (as the hardware would pair them)
    auto gritPlant = [&]
    {
        auto s = std::make_unique<Song> (makeSong()); s->numTracks = 8;
        for (int l = 0; l < 64; l += 4) s->blocks[0].at (l, 4) = Cell { 30, 1, 0, 0 };
        applyTrackOrder (*s, trackMovePerm (4, 6, 8));
        for (auto& c : s->trackChannel) c = -1;
        auto pl = std::make_unique<Player>(); pl->setSampleRate (48000); pl->setSong (s.get());
        pl->options.model = PaulaOptions::Model::A500; pl->options.eightBit = true; pl->options.crunch8ch = true;
        pl->playSong (0);
        std::vector<float> L (480), R (480), out;
        for (int i = 0; i < 200; ++i) { pl->render (L.data(), R.data(), 480); out.insert (out.end(), L.begin(), L.end()); }
        return out;
    }();
    float gd = 0, gp = 0;
    for (size_t i = 0; i < g0.size(); ++i) { gd = std::max (gd, std::abs (g0[i] - g1[i])); gp = std::max (gp, std::abs (g0[i] - gritPlant[i])); }
    std::printf ("  8CH GRIT (each Paula channel's tracks mixed into 8 bits together): track 5 (on track 1's channel) moved to 7, keeping its channel - largest difference %.2e\n"
                 "  (%.1f dB; allowed 1e-5, the sum in another order); planted (the places' channels, as the hardware would pair them): %.4f - %s\n",
                 gd, db, gp, gp > 1e-3f ? "caught" : "NOT CAUGHT");
    CHECK (gd < 1e-5f && gp > 1e-3f);
}

// ---- (Production Workflow PW08, CP12 review priority 2) a bounce against live playback: the highlighted lines of two tracks with the
// mixer (a 300-sample latent plug-in on one track's insert, an echo on the other's, a send into return B's filter); and the same tracks
// routed into groups (one nested) with a 700-sample latent plug-in and a fader on the group the master hears. The bounce must be the
// live output with the other tracks muted, lined up by the latency the live output has, from the range's first note to the end of the
// tails, within the rounding of summing the parts in another order. Planted: no latency trim; the routed tracks taken before their
// groups (PRV_ONLY=bouncelive)
static void testBounceLive()
{
    std::printf ("\n== PW08: a bounce against live playback - the mixer, latent plug-ins, an echo's tail, a return, groups (nested), lined up\n");
    struct Late : Effect
    {
        int lat; DelayLine d;
        explicit Late (int l) : lat (l) { d.setMax (4096); }
        void prepare (double) override {}
        void reset() override { d.clear(); }
        void process (float* L, float* R, int n, const float*, double) override { d.process (L, R, n, lat); }
        int latency() const override { return lat; }
    };
    auto factory = [] (int, const FxSlot& sl, double) -> std::unique_ptr<Effect> { return std::make_unique<Late> (sl.pluginKey == "late700" ? 700 : 300); };
    auto build = [] (int routed)
    {
        auto s = std::make_unique<Song> (makeSong());
        s->numTracks = 8;
        for (auto& b : s->blocks) b.clear();
        // one-shot sounds (a bounce lets go of looped ones at its end; live would hold them)
        auto shot = [] (Instrument& in, double hz, int len)
        {
            in.clear(); in.name = "SHOT"; in.data.resize ((size_t) len);
            for (int i = 0; i < len; ++i) in.data[(size_t) i] = (int16_t) std::lround (std::sin (i * 2.0 * kPi * hz / 16726.0) * 18000.0 * (1.0 - (double) i / len));
            in.volume = 64;
        };
        shot (s->instruments[0], 220.0, 6000); shot (s->instruments[1], 330.0, 4000);
        for (int l = 0; l < 16; l += 4) { s->blocks[0].at (l, 0) = Cell { 25, 1, 0, 0 }; s->blocks[0].at (l + 2, 1) = Cell { 30, 2, 0, 0 }; }
        for (int l = 0; l < 64; l += 8) s->blocks[0].at (l, 2) = Cell { 37, 1, 0, 0 };   // (another track: out of the range, muted)
        for (auto& r : s->mixer.ret) for (auto& x : r.inserts) x = FxSlot {};
        auto& m = s->mixer;
        { auto& sl = m.slot (trackSlot (0, 0)); sl.type = FxType::Plugin; sl.pluginKey = "late300"; sl.pluginName = "LATE"; }
        initFxSlot (m.slot (trackSlot (1, 1)), FxType::Delay);
        m.ch[1].send[1] = 0.4f;
        initFxSlot (m.slot (returnSlot (1, 0)), FxType::Filter);
        if (routed)
        {
            m.trackDest[0] = 1; m.trackDest[1] = 2; m.group[1].dest = 1;   // (track 1 into group 1; track 2 into group 2, which goes into group 1)
            auto& gs = m.group[0].inserts[0]; gs.type = FxType::Plugin; gs.pluginKey = "late700"; gs.pluginName = "LATE";
            m.group[0].volumeDb = -3.0f;
        }
        if (routed == 2)   // (CP15 review s5 / s4 / s8: return B into group 2, group 1's EQ, return B's EQ - all in the bounce as live)
        {
            m.ret[1].dest = 2;
            auto& b = m.group[0].eq.band[0]; b.used = b.on = true; b.type = EqType::Bell; b.freq = 400.0f; b.gain = 6.0f; b.q = 1.0f;
            auto& c = m.ret[1].eq.band[1]; c.used = c.on = true; c.type = EqType::HighShelf; c.freq = 3000.0f; c.gain = -6.0f; c.q = 1.0f;
        }
        fxid::ensure (*s);
        return s;
    };
    PaulaOptions opt; opt.model = PaulaOptions::Model::Clean;
    int casesRight = 0, planted = 0;
    for (int routed : { 0, 1, 2 })
    {
        auto song = build (routed);
        // live: the song played, the tracks outside the range muted
        auto pl = std::make_unique<Player>(); pl->options = opt; pl->setSampleRate (48000); pl->setSong (song.get());
        pl->mixer().pluginFactory = factory; pl->mixer().syncEffectsNow (song->mixer);
        for (int t = 0; t < kMaxTracks; ++t) pl->mute[t] = t > 1;
        pl->playBlock (0);
        std::vector<float> L (512), R (512), live;
        const int liveN = 48000 * 6;
        while ((int) live.size() < 2 * liveN) { pl->render (L.data(), R.data(), 512); for (int i = 0; i < 512; ++i) { live.push_back (L[(size_t) i]); live.push_back (R[(size_t) i]); } }
        const int lat = pl->latencySamples();
        // the bounce: lines 0-15 of tracks 1-2, with the mixer and the instruments' effects
        BounceRange br; br.block = 0; br.line0 = 0; br.line1 = 15; br.track0 = 0; br.track1 = 1; br.withFx = true; br.instrumentFx = true;
        BounceResult res; std::string err;
        const bool ok = bounceRange (*song, opt, 48000, br, res, nullptr, err, factory);
        float d = 0, pk = 0, dNoTrim = 0;
        size_t n = std::min (res.left.size(), (size_t) (liveN - lat));
        for (size_t i = 0; ok && i < n; ++i)
        {
            const float a = live[(size_t) (2 * ((int) i + lat))], b = live[(size_t) (2 * ((int) i + lat)) + 1];
            d = std::max ({ d, std::abs (res.left[i] - a), std::abs (res.right[i] - b) });
            pk = std::max (pk, std::abs (a));
            dNoTrim = std::max (dNoTrim, std::abs (res.left[i] - live[2 * i]));
        }
        // boundaries: the first sound together; after the bounce's end the live output quiet (the tails are in the bounce)
        auto firstAbove = [] (const std::vector<float>& v, size_t step, float th) { for (size_t i = 0; i < v.size(); i += step) if (std::abs (v[i]) > th) return (long) (i / step); return -1L; };
        const long fb = firstAbove (res.left, 1, 1e-4f), fl = firstAbove (live, 2, 1e-4f);
        float after = 0;
        for (size_t i = res.left.size() + (size_t) lat; i < (size_t) liveN && i < res.left.size() + (size_t) lat + 24000; ++i) after = std::max (after, std::abs (live[2 * i]));
        // planted (routed): the tracks taken before their groups - the bounce of the same song with the groups' effects and faders left out
        float dGroups = 0;
        if (routed)
        {
            auto flat = std::make_unique<Song> (*song);
            flat->mixer.group[0].inserts[0] = FxSlot {}; flat->mixer.group[0].volumeDb = 0.0f;
            BounceResult r2; std::string e2;
            if (bounceRange (*flat, opt, 48000, br, r2, nullptr, e2, factory))
                for (size_t i = 0; i < std::min (r2.left.size(), n); ++i) dGroups = std::max (dGroups, std::abs (r2.left[i] - live[(size_t) (2 * ((int) i + lat))]));
        }
        // planted (the graph): return B left going to the master - the bounce no longer matches live
        float dRet = 0;
        if (routed == 2)
        {
            auto plain = std::make_unique<Song> (*song);
            plain->mixer.ret[1].dest = 0;
            BounceResult r3; std::string e3;
            if (bounceRange (*plain, opt, 48000, br, r3, nullptr, e3, factory))
                for (size_t i = 0; i < std::min (r3.left.size(), n); ++i) dRet = std::max (dRet, std::abs (r3.left[i] - live[(size_t) (2 * ((int) i + lat))]));
        }
        const bool right = ok && d < 1e-5f && pk > 0.05f && fb >= 0 && fl - lat == fb && after < 1e-4f && n > 48000;
        casesRight += right;
        planted += (dNoTrim > 0.01f) + (routed ? dGroups > 0.01f : 0) + (routed == 2 ? dRet > 0.01f : 0);
        std::printf ("  %s: latency %d; bounce %.2f s against live: largest difference %.2e (allowed 1e-5) at a peak of %.3f; first sound bounce %ld = live %ld - %d %s;\n"
                     "    live after the bounce's end %.1e (its tails in the bounce); planted no trim %.3f%s\n",
                     routed == 2 ? "the graph: + return B into group 2, group 1's EQ, return B's EQ" : routed ? "routed through groups (nested; 700-sample plug-in, -3 dB)" : "tracks with the mixer (300-sample plug-in, echo, return)", lat,
                     (double) res.left.size() / 48000.0, d, pk, fb, fl, lat, fl - lat == fb ? "yes" : "NO", after, dNoTrim,
                     routed ? ("; planted before the groups " + std::to_string (dGroups) + (routed == 2 ? "; planted return B to the master " + std::to_string (dRet) : std::string())).c_str() : "");
    }
    std::printf ("  %d of 3 cases right; planted controls caught %d of 6\n", casesRight, planted);
    CHECK (casesRight == 3 && planted == 6);
}

// ---- (Production Workflow PW08, D4; CP13 review priority 1) the bounce modes, engine side: one instrument's performance alone; its raw
// sound (no EQ / UTILITY / inserts); modes A (processed, nothing copied), B (raw + the source's processing copied), C (replaced in its slot,
// the scope's notes -> one note) - each, played back in the whole song, against the original song; AS RECORDED (no sides / voice model
// twice) with its planted control; the one note's place and the notes after the scope keeping their instrument; the scope check; a group's
// bounce; NORMALISE; IREC saved, read back, refused damaged (PRV_ONLY=bouncemodes)
static void testBounceModes()
{
    std::printf ("\n== PW08 modes: one instrument alone, raw, A / B / C in the whole song against the original, AS RECORDED, the scope check, a group, NORMALISE\n");
    const double rate = 48000.0;
    auto shot = [] (Instrument& in, double hz, int len, const char* name)
    {
        in.clear(); in.name = name; in.data.resize ((size_t) len);
        for (int i = 0; i < len; ++i) in.data[(size_t) i] = (int16_t) std::lround (std::sin (i * 2.0 * kPi * hz / 16726.0) * 16000.0 * (1.0 - (double) i / len));
        in.volume = 64;
    };
    // mixed: track 1 LOW, HIGH, LOW, HIGH; track 2 HIGH. playable: LOW alone on track 1 (0, 6, 12 - the later two with no instrument
    // number) and on track 3 at 3, cut by HIGH at 9; HIGH on track 2; a LOW note after the scope (line 20, no number) when `after`
    auto make = [&] (bool mixed, bool after)
    {
        auto s = std::make_unique<Song> (makeSong());
        s->numTracks = 4;
        for (auto& b : s->blocks) b.clear();
        for (auto& r : s->mixer.ret) for (auto& x : r.inserts) x = FxSlot {};
        shot (s->instruments[0], 220.0, 7000, "LOW"); shot (s->instruments[1], 660.0, 3000, "HIGH");
        auto& b = s->blocks[0];
        if (mixed) for (int l = 0; l < 16; l += 4) { b.at (l, 0) = Cell { 25, (uint8_t) (l % 8 == 0 ? 1 : 2), 0, 0 }; b.at (l + 2, 1) = Cell { 30, 2, 0, 0 }; }
        else
        {
            b.at (0, 0) = Cell { 25, 1, 0, 0 }; b.at (6, 0) = Cell { 27, 0, 0, 0 }; b.at (12, 0) = Cell { 22, 0, 0, 0 };
            b.at (3, 2) = Cell { 32, 1, 0, 0 }; b.at (9, 2) = Cell { 30, 2, 0, 0 };
            b.at (2, 1) = Cell { 30, 2, 0, 0 }; b.at (10, 1) = Cell { 34, 2, 0, 0 };
            if (after) b.at (20, 0) = Cell { 29, 0, 0, 0 };
        }
        s->instruments[0].eq.add (800.0f, 9.0f);   // LOW's own processing: an EQ boost and a DRIVE insert
        initFxSlot (s->mixer.inst[0][0], FxType::Drive);
        fxid::ensure (*s);
        return s;
    };
    auto maxDiff = [] (const std::vector<float>& a, const std::vector<float>& b) { float d = 0; for (size_t i = 0; i < std::min (a.size(), b.size()); ++i) d = std::max (d, std::abs (a[i] - b[i])); return d; };
    auto peakOf = [] (const std::vector<float>& a) { float p = 0; for (float v : a) p = std::max (p, std::abs (v)); return p; };
    int failures0 = failures;
    for (int heritage = 0; heritage < 2; ++heritage)
    {
        PaulaOptions opt; if (! heritage) { opt.model = PaulaOptions::Model::Clean; opt.eightBit = false; }
        auto live = [&] (Song& sg, int frames)   // the whole song from line 0, both sides
        {
            auto pl = std::make_unique<Player>(); pl->options = opt; pl->setSampleRate (rate); pl->setSong (&sg);
            pl->mixer().syncEffectsNow (sg.mixer); pl->playBlock (0);
            std::vector<float> L (512), R (512), out;
            while ((int) out.size() < 2 * frames) { pl->render (L.data(), R.data(), 512); for (int i = 0; i < 512; ++i) { out.push_back (L[(size_t) i]); out.push_back (R[(size_t) i]); } }
            out.resize ((size_t) 2 * frames);
            return out;
        };
        BounceRange br; br.block = 0; br.line0 = 0; br.line1 = 15; br.track0 = 0; br.track1 = 2;
        std::string err;
        // (1) LOW alone on a mixed track = the song with HIGH's notes ending it there; (2) raw = LOW without its EQ / DRIVE
        auto mixedSong = make (true, false);
        BounceRange a1 = br; a1.onlyInstrument = 0; a1.instrumentFx = true;
        BounceResult r1; const bool ok1 = bounceRange (*mixedSong, opt, rate, a1, r1, nullptr, err);
        auto manual = make (true, false);
        for (int t = 0; t < 3; ++t) for (int l = 0; l < 16; ++l) { auto& c = manual->blocks[0].at (l, t); if (c.note != 0 && c.instr == 2) { c.note = kNoteOff; c.instr = 0; } }
        BounceRange m1 = br; m1.instrumentFx = true;
        BounceResult rm; bounceRange (*manual, opt, rate, m1, rm, nullptr, err);
        const float dFilter = maxDiff (r1.left, rm.left);
        BounceRange b1 = a1; b1.instrumentFx = false; b1.instrumentEq = false;
        BounceResult rRaw1; bounceRange (*mixedSong, opt, rate, b1, rRaw1, nullptr, err);
        auto plain = make (true, false); plain->instruments[0].eq = ChannelEq {}; plain->mixer.inst[0][0] = FxSlot {};
        BounceResult rPlain; bounceRange (*plain, opt, rate, a1, rPlain, nullptr, err);
        const float dRaw = maxDiff (rRaw1.left, rPlain.left), rawVsProcessed = maxDiff (rRaw1.left, r1.left);
        const auto mixedPlace = oneNotePlace (*mixedSong, 0, br);
        // the playable song: where the one note goes, the renders from there
        auto song = make (false, false);
        const auto pl = oneNotePlace (*song, 0, br);
        BounceRange pa = pl.renderRange; pa.instrumentFx = true;
        BounceRange pb = pl.renderRange; pb.instrumentFx = false; pb.instrumentEq = false;
        BounceResult rA, rB;
        const bool okA = bounceRange (*song, opt, rate, pa, rA, nullptr, err), okB = bounceRange (*song, opt, rate, pb, rB, nullptr, err);
        const int frames = (int) rA.left.size() + (int) (rate * 0.5);
        const auto orig = live (*song, frames);
        const float pk = peakOf (orig);
        // (3) mode A: the processed bounce as a new instrument (slot 5), nothing copied, placed where the scope's LOW notes were
        auto sa = make (false, false); sa->instruments[4] = instrumentFromBounce (rA, rate, "BOUNCE A");
        const bool placedA = replaceScopeWithOneNote (*sa, 0, 4, br);
        const float dA = maxDiff (live (*sa, frames), orig);
        const bool aNothingCopied = ! sa->instruments[4].eq.anyOn() && sa->mixer.inst[4][0].type == FxType::None && sa->instruments[4].asRecorded;
        // a LOW note after the scope with no instrument number: still LOW afterwards (written out); its DRIVE starts afresh there instead of
        // carrying on from the scope's sound (a shared effect's state at the boundary - measured, informative)
        auto saf = make (false, true); saf->instruments[4] = instrumentFromBounce (rA, rate, "BOUNCE A");
        replaceScopeWithOneNote (*saf, 0, 4, br);
        auto origAfter = make (false, true);
        const float dAfter = maxDiff (live (*saf, frames), live (*origAfter, frames));
        const bool kept20 = saf->blocks[0].at (20, 0).instr == 1 && saf->blocks[0].at (0, 0).instr == 5 && saf->blocks[0].at (6, 0).note == 0
                            && saf->blocks[0].at (3, 2).note == kNoteOff && saf->blocks[0].at (9, 2).instr == 2 && saf->blocks[0].at (2, 1).instr == 2;
        // planted: the same played as an ordinary sample (the Amiga sides / 0.7 stereo law / voice model a second time)
        auto sx = make (false, false); sx->instruments[4] = instrumentFromBounce (rA, rate, "PLAIN"); sx->instruments[4].asRecorded = false;
        replaceScopeWithOneNote (*sx, 0, 4, br);
        const float dPlain = maxDiff (live (*sx, frames), orig);
        // (4) mode B: the raw bounce as a new instrument with LOW's processing copied (EQ, DRIVE with a new id)
        auto sb = make (false, false); sb->instruments[4] = instrumentFromBounce (rB, rate, "BOUNCE B");
        copyInstrumentProcessing (*sb, 0, 4);
        replaceScopeWithOneNote (*sb, 0, 4, br);
        const float dB = maxDiff (live (*sb, frames), orig);
        const bool bCopied = sb->instruments[4].eq.anyOn() && sb->mixer.inst[4][0].type == FxType::Drive && sb->mixer.inst[4][0].fxId != 0
                             && sb->mixer.inst[4][0].fxId != sb->mixer.inst[0][0].fxId;
        // planted: B with the processing applied twice (the processed bounce and the copied processing)
        auto sp = make (false, false); sp->instruments[4] = instrumentFromBounce (rA, rate, "TWICE"); copyInstrumentProcessing (*sp, 0, 4); replaceScopeWithOneNote (*sp, 0, 4, br);
        const float dTwice = maxDiff (live (*sp, frames), orig);
        // (5) mode C: LOW replaced in its own slot by the raw bounce, keeping its EQ and DRIVE; the notes after the scope still LOW (= it)
        auto sc = make (false, false);
        const auto repSafe = instrumentOutsideScope (*sc, 0, br);
        auto sc2 = make (false, true);
        const auto repAfter = instrumentOutsideScope (*sc2, 0, br);
        {
            Instrument madeC = instrumentFromBounce (rB, rate, "LOW");
            madeC.eq = sc->instruments[0].eq;
            sc->instruments[0] = madeC;
        }
        const bool placedC = replaceScopeWithOneNote (*sc, 0, 0, br);
        auto origC = make (false, false);
        const float dC = maxDiff (live (*sc, frames), live (*origC, frames));
        // the scope check: another block, a later line, a LAYER - each reported
        auto so = make (false, false); so->blocks.resize (2); so->blocks[1].at (0, 3) = Cell { 25, 1, 0, 0 }; so->blocks[0].at (20, 0) = Cell { 25, 1, 0, 0 };
        so->sequence = { 0, 1, 0 };
        const auto rep2 = instrumentOutsideScope (*so, 0, br);
        auto sl = make (false, false); sl->instruments[0].layerFrom = 2; sl->instruments[0].layerTrack = 3;
        const auto rep3 = instrumentOutsideScope (*sl, 0, br);
        const bool scope = repSafe.safe() && repAfter.outside.size() == 1 && rep2.outside.size() == 2 && rep2.blockPositions == 2 && ! rep3.safe();
        std::printf ("  [%s] (1) LOW alone on a mixed track = HIGH's notes ending it: %.1e; (2) raw = without its EQ / DRIVE: %.1e (processed differs by %.3f); one note's place there: %s\n"
                     "  whole song against the original (peak %.3f; allowed 2e-3 - 16-bit sample): A %.1e (nothing copied, AS RECORDED %s; one note at line %d track %d; a note after it kept LOW %s - its DRIVE afresh there: %.1e),\n"
                     "  B %.1e (EQ and DRIVE copied, new id %s), C %.1e (in its slot %s); planted: as an ordinary sample %.3f, B processing twice %.3f - %s\n"
                     "  scope check: safe %s; the note after it reported %s; another block + a later line (%zu, the block at %d positions) %s; a LAYER %s\n",
                     heritage ? "HERITAGE (default model, 8-bit)" : "CLEAN", dFilter, dRaw, rawVsProcessed, mixedPlace.track < 0 ? "none (HIGH plays there) - C refused" : "FOUND (WRONG)",
                     pk, dA, aNothingCopied ? "yes" : "NO", pl.line, pl.track + 1, kept20 ? "yes" : "NO", dAfter, dB, bCopied ? "yes" : "NO", dC, placedC ? "yes" : "NO",
                     dPlain, dTwice, dPlain > 0.02f && dTwice > 0.02f ? "both caught" : "NOT CAUGHT",
                     repSafe.safe() ? "yes" : "NO", repAfter.outside.size() == 1 ? "yes" : "NO", rep2.outside.size(), rep2.blockPositions, rep2.outside.size() == 2 ? "yes" : "NO", ! rep3.safe() ? "yes" : "NO");
        CHECK (ok1 && okA && okB && dFilter == 0.0f && dRaw == 0.0f && rawVsProcessed > 0.01f && pk > 0.05f && mixedPlace.track < 0);
        CHECK (placedA && pl.line == 0 && pl.track == 0 && kept20 && aNothingCopied && bCopied && placedC);
        CHECK (dA < 2e-3f && dB < 2e-3f && dC < 2e-3f && dPlain > 0.02f && dTwice > 0.02f);
        CHECK (scope);
    }
    // (6) a group's bounce and NORMALISE: tracks 1 and 2 routed into group 2 with a -6 dB fader; its bounce has the fader; the peak at -0.3 dBFS
    {
        PaulaOptions opt; opt.model = PaulaOptions::Model::Clean; opt.eightBit = false;
        BounceRange br; br.block = 0; br.line0 = 0; br.line1 = 15; br.track0 = 0; br.track1 = 1;
        std::string err;
        auto sg = make (true, false); sg->mixer.trackDest[0] = 2; sg->mixer.trackDest[1] = 2; sg->mixer.group[1].volumeDb = -6.0f; fxid::ensure (*sg);
        BounceRange gr = br; gr.group = 1; gr.instrumentFx = true;
        BounceResult rg; const bool okg = bounceRange (*sg, opt, rate, gr, rg, nullptr, err);
        BounceRange gn = gr; gn.normaliseDb = -0.3f;
        BounceResult rn; bounceRange (*sg, opt, rate, gn, rn, nullptr, err);
        auto flatG = make (true, false); BounceRange fb = br; fb.withFx = true; fb.instrumentFx = true;
        BounceResult rf; bounceRange (*flatG, opt, rate, fb, rf, nullptr, err);
        const float gRatio = peakOf (rf.left) > 0 ? peakOf (rg.left) / peakOf (rf.left) : 0.0f;
        const float nPeak = std::max (peakOf (rn.left), peakOf (rn.right));
        std::printf ("  group 2's bounce %s, its -6 dB fader in it (%.3f of the tracks' peak, 0.501 expected); NORMALISE to -0.3 dBFS: peak %.4f (0.9661), gain %+.1f dB\n",
                     okg ? "made" : err.c_str(), gRatio, nPeak, rn.gainDb);
        CHECK (okg && std::abs (gRatio - 0.501f) < 0.01f && std::abs (nPeak - 0.9661f) < 1e-3f);
        // what moves LOW's effects: a free LFO (listed; C keeps it live), an envelope started by notes (C in place: a change), a lane
        auto sm = make (false, false);
        auto& mm = sm->mixer.mods;
        initModulator (mm.mod[0], ModSource::Lfo); { ModRoute rt; rt.target = instrumentSlot (0, 0); rt.param = 0; rt.amount = 0.3f; rt.name = "LOW DRIVE"; mm.mod[0].route[0] = rt; }
        BounceRange b3 = br; b3.track1 = 2;   // (LOW's notes: tracks 1 and 3)
        const auto moves1 = instrumentProcessingMoves (*sm, 0, b3);
        const auto scope1 = instrumentOutsideScope (*sm, 0, b3);
        initModulator (mm.mod[1], ModSource::Env); { ModRoute rt; rt.target = instrumentSlot (0, 0); rt.param = 1; rt.amount = 0.5f; rt.name = "LOW DRIVE"; mm.mod[1].route[0] = rt; }
        AutoLane ln; ln.target = instrumentSlot (0, 0); ln.param = 0; ln.points = { AutoPoint { 0.0f, 0.3f, 0.0f } }; ln.name = "LOW DRIVE: DRIVE"; sm->blocks[0].lanes = { ln };
        const auto moves2 = instrumentProcessingMoves (*sm, 0, b3);
        const auto scope2 = instrumentOutsideScope (*sm, 0, b3);
        const bool movesOk = moves1.modulators.size() == 1 && moves1.noteStarted.empty() && scope1.safe()
                             && moves2.modulators.size() == 2 && moves2.noteStarted.size() == 1 && moves2.automation.size() == 1 && ! scope2.safe() && scope2.changes.size() == 1;
        std::printf ("  what moves its effects: a free LFO listed, C still safe %s; an ENV started by its notes - C reported (\"%s\") %s; a lane listed %s\n",
                     moves1.modulators.size() == 1 && scope1.safe() ? "yes" : "NO", scope2.changes.empty() ? "" : scope2.changes[0].c_str(),
                     scope2.changes.size() == 1 ? "yes" : "NO", moves2.automation.size() == 1 ? "yes" : "NO");
        if (! movesOk) std::printf ("  [moves1 mods %zu noteStarted %zu auto %zu; scope1 outside %zu changes %zu: %s]\n", moves1.modulators.size(), moves1.noteStarted.size(), moves1.automation.size(),
                                    scope1.outside.size(), scope1.changes.size(), scope1.outside.empty() ? (scope1.changes.empty() ? "" : scope1.changes[0].c_str()) : scope1.outside[0].c_str());
        CHECK (movesOk);
        // progress (rising, ending at 1) and CANCEL (half way: nothing made, said so)
        std::vector<double> seen;
        BounceRange pr = br; pr.progress = [&] (double f) { seen.push_back (f); return true; };
        BounceResult rp; const bool okp = bounceRange (*flatG, opt, rate, pr, rp, nullptr, err);
        bool rising = seen.size() > 5; for (size_t k = 1; k < seen.size(); ++k) rising = rising && seen[k] >= seen[k - 1];
        int calls = 0;
        BounceRange pc = br; pc.progress = [&] (double f) { ++calls; return f < 0.45; };
        BounceResult rc; std::string errC;
        const bool okc = bounceRange (*flatG, opt, rate, pc, rc, nullptr, errC);
        std::printf ("  progress: %zu reports, rising %s, last %.2f; cancelled half way: %s (\"%s\", nothing made %s)\n",
                     seen.size(), rising ? "yes" : "NO", seen.empty() ? 0.0 : seen.back(), ! okc ? "stopped" : "NOT STOPPED", errC.c_str(), rc.left.empty() ? "yes" : "NO");
        CHECK (okp && rising && ! seen.empty() && seen.back() == 1.0 && ! okc && errC == "CANCELLED" && rc.left.empty() && calls < (int) seen.size());
    }
    std::printf ("  %s\n", failures == failures0 ? "all passed" : "FAILED");
}

// ---- (NEW-062 Option B, CP13 review priority 2) automation lane timing: the lanes' position against the heard position (playPos) at every
// chunk - across ticks, rows, a speed change, a tempo change, a block boundary, a break (transport jump) and a jump back - in the song's
// LEGACY mode (as saved before: a tick early, held through each line's last tick) and CORRECTED; legacy playback bit-identical to the code
// before the change (golden hash), corrected audibly different (planted); offline (a bounce) the same as live (PRV_ONLY=autotiming)
static std::unique_ptr<Song> autoTimingSong()
{
    auto s = std::make_unique<Song> (makeSong());
    s->numTracks = 4;
    s->blocks.assign (2, Block {});
    s->blocks[0].lines = 16; s->blocks[1].lines = 8;
    auto& in = s->instruments[0];
    in.clear(); in.name = "SAW"; in.data.resize (4000);
    for (int i = 0; i < 4000; ++i) in.data[(size_t) i] = (int16_t) ((i % 100) * 300 - 15000);
    in.loopStart = 0; in.loopLength = 4000; in.volume = 64;
    s->blocks[0].at (0, 0) = Cell { 25, 1, 0, 0 };
    s->blocks[0].at (6, 1) = Cell { 0, 0, 0xF, 3 };      // (speed 3 from line 6)
    s->blocks[0].at (12, 1) = Cell { 0, 0, 0xD, 0 };     // (a break: the next position from line 0 - lines 13-15 never play)
    s->blocks[1].at (0, 0) = Cell { 25, 1, 0, 0 };
    s->blocks[1].at (0, 1) = Cell { 0, 0, 0xF, 6 };      // (speed 6 again)
    s->blocks[1].at (4, 1) = Cell { 0, 0, 0xF, 150 };    // (tempo 150 from line 4)
    s->sequence = { 0, 1, 0 };
    s->tempo = 125; s->speed = 6;
    for (auto& r : s->mixer.ret) for (auto& x : r.inserts) x = FxSlot {};
    initFxSlot (s->mixer.slot (trackSlot (0, 0)), FxType::Filter);
    AutoLane ln; ln.target = trackSlot (0, 0); ln.param = 0; ln.name = "TRACK 1 FILTER: CUTOFF";
    ln.points = { AutoPoint { 0.0f, 0.1f, 0.0f }, AutoPoint { 16.0f, 0.9f, 0.0f } };
    s->blocks[0].lanes = { ln };
    ln.points = { AutoPoint { 0.0f, 0.9f, 0.0f }, AutoPoint { 8.0f, 0.2f, 0.0f } };
    s->blocks[1].lanes = { ln };
    fxid::ensure (*s);
    return s;
}
static uint64_t autoTimingHash (Song& s, std::vector<float>* keep, int chunk)
{
    auto p = std::make_unique<Player>(); p->setSampleRate (48000); p->setSong (&s); p->mixer().syncEffectsNow (s.mixer); p->playSong (0);
    std::vector<float> L ((size_t) chunk), R ((size_t) chunk);
    uint64_t h = 1469598103934665603ull;
    for (int done = 0; done < 48000 * 5; done += chunk)
    {
        p->render (L.data(), R.data(), chunk);
        for (int k = 0; k < chunk; ++k)
            for (float v : { L[(size_t) k], R[(size_t) k] })
            {
                uint32_t b; std::memcpy (&b, &v, 4);
                for (int j = 0; j < 4; ++j) { h ^= (b >> (8 * j)) & 0xFFu; h *= 1099511628211ull; }
                if (keep) keep->push_back (v);
            }
    }
    return h;
}
static void testAutomationTiming()
{
    std::printf ("\n== NEW-062 Option B: automation lane timing - legacy (as saved) and corrected, against the heard position\n");
    // (1) legacy playback: bit-identical to the code before the change
    // (a bit-exact comparison judges only on the compiler and CPU that wrote its reference: elsewhere NOT JUDGED - NEW-052)
    constexpr uint64_t kLegacyBefore = 0xe53431477af8893bull;   // (written 22 Dec 2026 with the code before NEW-062's correction, pw/programme f8e1f4e - Linux x86-64 GCC)
#if defined (__x86_64__) && defined (__GNUC__) && ! defined (__clang__) && defined (__linux__)
    const bool judged = true;
#else
    const bool judged = false;
#endif
    auto legacy = autoTimingSong(); legacy->automationLegacy = true;
    std::vector<float> aLegacy, aCorrected, aNoLanes;
    const uint64_t hLegacy = autoTimingHash (*legacy, &aLegacy, 480);
    auto corrected = autoTimingSong();
    const uint64_t hCorrected = autoTimingHash (*corrected, &aCorrected, 480);
    auto noLanes = autoTimingSong(); for (auto& b : noLanes->blocks) b.lanes.clear();
    autoTimingHash (*noLanes, &aNoLanes, 480);
    float dCorr = 0, dLanes = 0;
    for (size_t i = 0; i < aLegacy.size(); ++i) { dCorr = std::max (dCorr, std::abs (aLegacy[i] - aCorrected[i])); dLanes = std::max (dLanes, std::abs (aLegacy[i] - aNoLanes[i])); }
    std::printf ("  legacy render hash %016llx (before: %016llx) - %s; corrected differs (the tick): %.3f; the lanes are heard (without: %.3f)\n",
                 (unsigned long long) hLegacy, (unsigned long long) kLegacyBefore, judged ? (hLegacy == kLegacyBefore ? "bit-identical" : "CHANGED") : "NOT JUDGED (another compiler / CPU)",
                 dCorr, dLanes);
    CHECK ((! judged || hLegacy == kLegacyBefore) && hCorrected != hLegacy && dCorr > 1e-3f && dLanes > 1e-2f);
    // (2) the lanes' position at every chunk (32 samples) against the heard position: ticks, rows, speed 6 / 3, a break, a block
    // boundary, a tempo change, the jump back to the first position
    auto trace = [] (Song& sg, double& worst, double& worstLegacyGap, int& chunks, int& blocksSeen, int& speedsSeen, bool& jumpedBack)
    {
        auto p = std::make_unique<Player>(); p->setSampleRate (48000); p->setSong (&sg); p->mixer().syncEffectsNow (sg.mixer); p->playSong (0);
        std::vector<float> L (32), R (32);
        worst = 0; worstLegacyGap = 0; chunks = 0; blocksSeen = 0; speedsSeen = 0; jumpedBack = false;
        int lastBlock = -1, lastSeq = -1; std::set<int> speeds;
        for (int done = 0; done < 48000 * 6; done += 32)
        {
            const auto pp = p->playPos();
            p->render (L.data(), R.data(), 32);
            const int eb = p->uiEnvBlock.load();
            if (! pp.playing || eb != pp.block) continue;
            const double pos = p->uiEnvPos.load();
            // (the heard line, held below the next line as the lanes are)
            const double heard = std::min (pp.line, std::floor (pp.line) + 0.9999);
            worst = std::max (worst, std::abs (pos - heard));
            worstLegacyGap = std::max (worstLegacyGap, pos - heard);
            ++chunks;
            if (pp.block != lastBlock) { ++blocksSeen; lastBlock = pp.block; }
            if (pp.seqPos < lastSeq) jumpedBack = true;
            lastSeq = pp.seqPos;
            speeds.insert (pp.speed);
        }
        speedsSeen = (int) speeds.size();
    };
    double wC, gC, wL, gL; int nC, nL, bC, bL, sC, sL; bool jC, jL;
    auto tc = autoTimingSong(); trace (*tc, wC, gC, nC, bC, sC, jC);
    auto tl = autoTimingSong(); tl->automationLegacy = true; trace (*tl, wL, gL, nL, bL, sL, jL);
    std::printf ("  lane position against the heard one (%d chunks of 32 samples; %d block changes, speeds 6 and 3 (%d), jumped back %s):\n"
                 "  corrected: worst %.2e lines (float rounding; allowed 2e-5); legacy: up to %.3f lines ahead (a tick at speed 3 = 0.333, at 6 = 0.167)\n",
                 nC, bC, sC, jC ? "yes" : "NO", wC, gL);
    CHECK (nC > 1000 && bC >= 3 && sC == 2 && jC && wC < 2e-5 && gL > 0.3 && gL < 0.34);
    // (3) offline - a bounce of the block (as the song plays it) - reads the lanes the same way: its audio is the live audio
    {
        PaulaOptions opt; opt.model = PaulaOptions::Model::Clean; opt.eightBit = false;   // (the bounce is before the machine's output stage: Clean has none)
        BounceRange br; br.block = 0; br.line0 = 0; br.line1 = 12; br.track0 = 0; br.track1 = 0; br.withFx = true;   // (to the break: a speed change in it)
        auto one = [&] (bool legacyMode)
        {
            auto sg = autoTimingSong(); sg->automationLegacy = legacyMode;
            BounceResult res; std::string err;
            bounceRange (*sg, opt, 48000.0, br, res, nullptr, err);
            // (live in the bounce's pieces - 1024 samples: the lanes are read once a piece, live or offline)
            auto p = std::make_unique<Player>(); p->options = opt; p->setSampleRate (48000); p->setSong (sg.get()); p->mixer().syncEffectsNow (sg->mixer); p->playSong (0);
            std::vector<float> L (1024), R (1024), live;
            while (live.size() < res.left.size()) { p->render (L.data(), R.data(), 1024); live.insert (live.end(), L.begin(), L.end()); }
            // (lines 0-12: 6 at speed 6, 7 at speed 3 - 1.14 s; after them live goes on to the next block, the bounce records its tail)
            float d = 0; for (size_t i = 0; i < res.left.size() && i < 54000; ++i) d = std::max (d, std::abs (res.left[i] - live[i]));
            return std::make_pair (d, res.left);
        };
        const auto [dOffC, bounceC] = one (false);
        const auto [dOffL, bounceL] = one (true);
        float dModes = 0; for (size_t i = 0; i < std::min (bounceC.size(), bounceL.size()); ++i) dModes = std::max (dModes, std::abs (bounceC[i] - bounceL[i]));
        std::printf ("  offline (a bounce of the block) against live, block 0 to its break with a speed change (both in 1024-sample pieces):\n"
                     "  corrected %.1e, legacy %.1e; the two modes' bounces differ by %.3f (each mode kept offline)\n", dOffC, dOffL, dModes);
        // (the range ends at line 12 while its lane goes on to line 16: before NEW-063's correction the bounce held the lane from its
        // last point inside - 0.39 against live, measured 22 Dec 2026)
        CHECK (dModes > 1e-3f && dOffC < 1e-6f && dOffL < 1e-6f);
    }
}

// (CP16 review s6) SUBGROUP DUCKING - CAN EVERY PATH BE DUCKED EXACTLY ONCE? Study code (engine/DuckPaths.h), nothing in the app uses it
// and no sound changes. For each routing: proposal C's rule (the outermost destination on each path) checked path by path, an exhaustive
// search of every placement on the destinations' outgoing edges (after their inserts - the only duck points the proposal allows), and the
// triggers whose own sound passes a ducked group. Then the shared nonlinear processing: a dip put in before a DRIVE or a COMPRESSOR
// measured against the same dip after it (PRV_ONLY=duckpaths)
static void testDuckPaths()
{
    namespace dp = prv::duckpaths;
    std::printf ("\n-- subgroup ducking: exactly once on every path? (study; nothing in the app changes)\n");
    struct Case { const char* name; std::function<void (MixerSettings&)> set; uint32_t dTracks, dGroups, trig, movedG; int expectCanonical, expectFeasible, expectTrig; };
    // tracks T1..T4 (T1 the kick - the trigger), groups G1..G3, returns RA / RB; expect: 1 yes, 0 no, -1 don't care
    auto toG = [] (MixerSettings& m, int t, int g) { m.trackDest[t] = g + 1; };
    const Case cases[] = {
        { "A  T2 ducked, its send A to RA > master (today)",                [&] (MixerSettings& m) { m.ch[1].send[0] = 0.5f; }, 1u << 1, 0, 1u, 0, 1, 1, 0 },
        { "B  ducked T2 inside ducked G1, T3 too; T2 send A > RA > master",  [&] (MixerSettings& m) { toG (m, 1, 0); toG (m, 2, 0); m.ch[1].send[0] = 0.5f; }, 1u << 1, 1u, 1u, 0, 1, 1, 0 },
        { "C  ducked T2 > unducked G1 > ducked G2; G1 send A > RA > master; T3 (unducked) in G1 (the review's case)",
          [&] (MixerSettings& m) { toG (m, 1, 0); toG (m, 2, 0); m.group[0].dest = 2; m.group[0].send[0] = 0.5f; }, 1u << 1, 1u << 1, 1u, 0, 0, 0, 0 },
        { "D1 as C without T3, nothing else in G2",                         [&] (MixerSettings& m) { toG (m, 1, 0); m.group[0].dest = 2; m.group[0].send[0] = 0.5f; }, 1u << 1, 1u << 1, 1u, 0, 0, 1, 0 },
        { "D2 as D1 with T4 (unducked) straight into G2",                   [&] (MixerSettings& m) { toG (m, 1, 0); toG (m, 3, 1); m.group[0].dest = 2; m.group[0].send[0] = 0.5f; }, 1u << 1, 1u << 1, 1u, 0, 0, 0, 0 },
        { "E  as C without G1's send",                                      [&] (MixerSettings& m) { toG (m, 1, 0); toG (m, 2, 0); m.group[0].dest = 2; }, 1u << 1, 1u << 1, 1u, 0, 1, 1, 0 },
        { "F  as C with RA routed into G2 (the parallel path passes G2 too)", [&] (MixerSettings& m) { toG (m, 1, 0); toG (m, 2, 0); m.group[0].dest = 2; m.group[0].send[0] = 0.5f; m.ret[0].dest = 2; }, 1u << 1, 1u << 1, 1u, 0, 1, 1, 0 },
        { "G  nested ducked groups: T2 > G1 (ducked) > G2 (ducked); T3 > G2", [&] (MixerSettings& m) { toG (m, 1, 0); toG (m, 2, 1); m.group[0].dest = 2; }, 0, 3u, 1u, 0, 1, 1, 0 },
        { "H  as C, G1's send A at zero but automated (an edge even at zero)", [&] (MixerSettings& m) { toG (m, 1, 0); toG (m, 2, 0); m.group[0].dest = 2; }, 1u << 1, 1u << 1, 1u, 1u, 0, 0, 0 },
        { "I  as H, the send at zero and not moved (no edge)",              [&] (MixerSettings& m) { toG (m, 1, 0); toG (m, 2, 0); m.group[0].dest = 2; }, 1u << 1, 1u << 1, 1u, 0, 1, 1, 0 },
        { "J  the kick T1 inside ducked G1 with T2",                        [&] (MixerSettings& m) { toG (m, 0, 0); toG (m, 1, 0); }, 0, 1u, 1u, 0, 1, 1, 1 },
        { "K  the kick's send A > RA > ducked G2",                          [&] (MixerSettings& m) { m.ch[0].send[0] = 0.3f; m.ret[0].dest = 2; toG (m, 1, 1); }, 0, 1u << 1, 1u, 0, 1, 1, 1 },
        { "L  the kick in unducked G3 > master; ducked G1 holds T2",        [&] (MixerSettings& m) { toG (m, 0, 2); toG (m, 1, 0); }, 0, 1u, 1u, 0, 1, 1, 0 },
        { "M  ducked T2 > ducked G1 > unducked G2 > master; G2 send A > RA > master", [&] (MixerSettings& m) { toG (m, 1, 0); m.group[0].dest = 2; m.group[1].send[0] = 0.5f; }, 1u << 1, 1u, 1u, 0, 1, 1, 0 },
    };
    std::printf ("  %-82s %6s %10s %10s %8s\n", "case", "paths", "outermost", "any", "trigger");
    for (const auto& c : cases)
    {
        auto mHeld = std::make_unique<MixerSettings>(); auto& m = *mHeld;
        c.set (m);
        const auto g = dp::build (m, c.dTracks, c.dGroups, c.trig, 0, c.movedG);
        const auto paths = dp::allPaths (g, 4);
        const auto v = dp::verify (g, paths, dp::canonical (g, paths));
        const auto s = dp::exactSearch (g, paths);
        const auto tc = dp::triggerConflicts (g, paths);
        std::printf ("  %-82s %6d %10s %10s %8s\n", c.name, v.paths, v.ok() ? "once" : (v.doubled ? "TWICE" : "MISSED"),
                     ! s.searched ? "(not run)" : s.feasible ? "exists" : "NONE", tc.empty() ? "-" : "CONFLICT");
        for (const auto& w : v.wrong) std::printf ("      outermost rule: %s\n", w.c_str());
        if (s.searched && s.feasible && ! v.ok())
        {
            std::string at; for (int e = 0; e < dp::kNodesAll * dp::kOuts; ++e) if (s.gain[(size_t) e]) at += " " + dp::nodeName (e / dp::kOuts) + (e % dp::kOuts == 0 ? ".main" : e % dp::kOuts == 1 ? ".sendA" : ".sendB");
            std::printf ("      a placement that works:%s\n", at.c_str());
        }
        if (s.searched && ! s.feasible) std::printf ("      no placement on the destinations' edges works (%d candidates, %lld tried)\n", s.candidates, s.tried);
        for (const auto& t : tc) std::printf ("      %s\n", t.c_str());
        if (c.expectCanonical >= 0) CHECK (v.ok() == (c.expectCanonical == 1));
        if (c.expectFeasible >= 0) CHECK (s.searched && s.feasible == (c.expectFeasible == 1));
        CHECK (((int) ! tc.empty()) == c.expectTrig);
        CHECK (v.wronglyDucked == 0 && v.escaped == 0);   // (the outermost rule never misses a path and never ducks one that passes no destination)
    }
    // planted control: the INNER destination instead of the outer one - B ducks T2's path through G1 twice; must be caught
    {
        auto mHeld = std::make_unique<MixerSettings>(); auto& m = *mHeld;
        m.trackDest[1] = 1; m.trackDest[2] = 1; m.ch[1].send[0] = 0.5f;
        const auto g = dp::build (m, 1u << 1, 1u, 1u);
        const auto paths = dp::allPaths (g, 4);
        const auto bad = dp::verify (g, paths, dp::canonical (g, paths, true));
        std::printf ("  planted (innermost instead of outermost, case B): %d paths ducked twice - %s\n", bad.doubled, bad.doubled > 0 ? "caught" : "NOT CAUGHT");
        CHECK (bad.doubled > 0);
    }
    // the shared nonlinear processing: a -12 dB dip put in BEFORE an insert against the same dip AFTER it (a group's duck point)
    {
        const int sr = 48000, n = sr;
        auto level = [&] (FxType t, std::initializer_list<std::pair<int, float>> set, float pre, float post, double& outDb)
        {
            auto fx = makeEffect (t); fx->prepare (sr);
            FxSlot sl; initFxSlot (sl, t);
            for (auto& [i, v] : set) sl.p[i] = v;
            std::vector<float> L ((size_t) n), R ((size_t) n);
            for (int i = 0; i < n; ++i) L[(size_t) i] = R[(size_t) i] = pre * 0.5f * (float) std::sin (2 * 3.14159265358979 * 110.0 * i / sr);
            for (int i = 0; i < n; i += 480) fx->process (L.data() + i, R.data() + i, 480, sl.p, 120.0);
            double e = 0; for (int i = n / 2; i < n; ++i) e += (double) L[(size_t) i] * L[(size_t) i] * post * post;
            outDb = 10.0 * std::log10 (std::max (1e-20, e / (n / 2)));
        };
        const float d = 0.25119f;   // -12 dB
        struct Fx { const char* name; FxType t; std::initializer_list<std::pair<int, float>> set; };
        const Fx fxs[] = { { "DRIVE 70 %", FxType::Drive, { { 0, 0.7f } } }, { "COMPRESSOR (its defaults)", FxType::Compressor, {} } };
        for (const auto& f : fxs)
        {
            double ref, before, after;
            level (f.t, f.set, 1.0f, 1.0f, ref); level (f.t, f.set, d, 1.0f, before); level (f.t, f.set, 1.0f, d, after);
            std::printf ("  a -12.0 dB dip and %s: before it the output drops %.1f dB, after it %.1f dB\n", f.name, ref - before, ref - after);
            CHECK (std::abs ((ref - after) - 12.0) < 0.05);
            CHECK (ref - before < 11.0);   // (the insert answers a dip in front of it - where the gain sits is part of the sound, not just how many)
        }
    }
}

// (CP16 review s7) A GROUP'S STRIP AS A TARGET: automation of its VOLUME (fader travel), SEND A / B and BALANCE matches the same settings
// made by hand; modulation moves them; no allocation on the audio thread; a group send automation or modulation can move is an edge of
// the graph even at zero - the loop refused where it is made, the edge in the engine's order (PRV_ONLY=groupstrips)
static void testGroupStrips()
{
    std::printf ("\n== CP16 review s7: group VOLUME / SENDS / BALANCE as automation and modulation targets\n");
    constexpr int n = 256;
    struct Out { std::vector<float> L, R; long allocs = 0; };
    int g1Lat = 300;
    auto run = [&] (std::function<void (MixerSettings&)> setup, std::function<void (MixerEngine&)> autom, int blocks, bool plantIgnore = false)
    {
        Out o;
        MixerEngine mx; mx.prepare (48000);
        mx.plantIgnoreMovedSends = plantIgnore;
        mx.pluginFactory = [&] (int, const FxSlot&, double) -> std::unique_ptr<Effect> { return std::make_unique<VarLateFx> (&g1Lat); };
        auto m = std::make_unique<MixerSettings>();
        for (auto& r : m->ret) for (auto& x : r.inserts) x = FxSlot {};
        setup (*m);
        mx.syncEffectsNow (*m);
        std::vector<std::vector<float>> TL (kMixTracks, std::vector<float> (n)), TR (kMixTracks, std::vector<float> (n));
        float* pl[kMixTracks]; float* pr[kMixTracks];
        for (int t = 0; t < kMixTracks; ++t) { pl[t] = TL[(size_t) t].data(); pr[t] = TR[(size_t) t].data(); }
        std::vector<float> oL (n), oR (n);
        for (int b = 0; b < blocks; ++b)
        {
            for (int t = 0; t < kMixTracks; ++t) { std::fill (TL[(size_t) t].begin(), TL[(size_t) t].end(), 0.0f); std::fill (TR[(size_t) t].begin(), TR[(size_t) t].end(), 0.0f); }
            for (int i = 0; i < n; ++i) TL[0][(size_t) i] = TR[0][(size_t) i] = 0.5f * (float) std::sin (2 * 3.14159265358979 * 220.0 * (b * n + i) / 48000.0);
            autom (mx);
            gTestAllocs = 0; tAllocCount = true;
            mx.process (*m, pl, pr, kMixTracks, nullptr, nullptr, oL.data(), oR.data(), n, 120.0);
            tAllocCount = false; if (b > 2) o.allocs += gTestAllocs.load();
            o.L.insert (o.L.end(), oL.begin(), oL.end()); o.R.insert (o.R.end(), oR.begin(), oR.end());
        }
        return o;
    };
    auto diff = [] (const Out& a, const Out& b) { float d = 0; for (size_t i = 0; i < a.L.size() && i < b.L.size(); ++i) d = std::max ({ d, std::abs (a.L[i] - b.L[i]), std::abs (a.R[i] - b.R[i]) }); return d; };
    auto peak = [] (const std::vector<float>& v, size_t a, size_t b) { float p = 0; for (size_t i = a; i < b && i < v.size(); ++i) p = std::max (p, std::abs (v[i])); return p; };
    auto toG1 = [] (MixerSettings& m) { m.trackDest[0] = 1; };
    const int G = kModGroupStripBase;
    // VOLUME: -6 dB by hand against its automation at -6 dB's travel
    const auto vHand = run ([&] (MixerSettings& m) { toG1 (m); m.group[0].volumeDb = -6.0f; }, [] (MixerEngine&) {}, 40);
    const auto vAuto = run (toG1, [] (MixerEngine& mx) { mx.setGroupStripAutomation (0, 0, faderDbToPos (-6.0f)); }, 40);
    const auto v0 = run (toG1, [] (MixerEngine&) {}, 40);
    // SEND A: 0.5 by hand against automated 0.5 from zero (return A to the master); and in the graph (return B into group 2), automated
    const auto sHand = run ([&] (MixerSettings& m) { toG1 (m); m.group[0].send[0] = 0.5f; }, [] (MixerEngine&) {}, 40);
    const auto sAuto = run (toG1, [] (MixerEngine& mx) { mx.setGroupStripAutomation (0, 1, 0.5f); }, 40);
    auto graphSet = [&] (MixerSettings& m) { toG1 (m); m.ret[1].dest = 2; };
    const auto gHand = run ([&] (MixerSettings& m) { graphSet (m); m.group[0].send[0] = 0.5f; }, [] (MixerEngine&) {}, 40);
    const auto gAuto = run (graphSet, [] (MixerEngine& mx) { mx.setGroupStripAutomation (0, 1, 0.5f); }, 40);
    const auto gNone = run (graphSet, [] (MixerEngine&) {}, 40);
    // the same with a 300-sample insert on group 1 and track 2 sending to return A too: the return lines group 1's send up only when that
    // send is an edge - automated from zero it is one (planted: not counted - group 1's send arrives early)
    auto latSet = [&] (MixerSettings& m) { graphSet (m); auto& sl = m.group[0].inserts[0]; sl = FxSlot {}; sl.type = FxType::Plugin; sl.pluginKey = "LATE"; sl.pluginName = "LATE";
                                           m.ch[1].send[0] = 0.5f; };
    const auto lHand = run ([&] (MixerSettings& m) { latSet (m); m.group[0].send[0] = 0.5f; }, [] (MixerEngine&) {}, 60);
    const auto lAuto = run (latSet, [] (MixerEngine& mx) { mx.setGroupStripAutomation (0, 1, 0.5f); }, 60);
    const auto lPlant = run (latSet, [] (MixerEngine& mx) { mx.setGroupStripAutomation (0, 1, 0.5f); }, 60, true);
    // BALANCE: automated hard right
    const auto bRight = run (toG1, [] (MixerEngine& mx) { mx.setGroupStripAutomation (0, 3, 1.0f); }, 40);
    const float bL = peak (bRight.L, 20 * n, 40 * n), bR = peak (bRight.R, 20 * n, 40 * n);
    // modulation: an LFO on group 1's VOLUME, then on its BALANCE; a route with amount 0 changes nothing
    auto lfo = [&] (int param, float amount) { return [=] (MixerSettings& m) { toG1 (m); initModulator (m.mods.mod[0], ModSource::Lfo); m.mods.mod[0].p[0] = 0.9f;
                                                                                    m.mods.mod[0].route[0].target = G; m.mods.mod[0].route[0].param = param; m.mods.mod[0].route[0].amount = amount; }; };
    const auto mVol = run (lfo (0, 0.8f), [] (MixerEngine&) {}, 400);
    const auto mBal = run (lfo (3, 0.8f), [] (MixerEngine&) {}, 400);
    const auto mZero = run (lfo (0, 0.0f), [] (MixerEngine&) {}, 40);
    float lo = 1e9f, hi = 0; for (int b = 40; b < 400; ++b) { const float p = peak (mVol.L, (size_t) b * n, (size_t) (b + 1) * n); lo = std::min (lo, p); hi = std::max (hi, p); }
    float lrMax = 0; for (int b = 40; b < 400; ++b) lrMax = std::max (lrMax, std::abs (peak (mBal.L, (size_t) b * n, (size_t) (b + 1) * n) - peak (mBal.R, (size_t) b * n, (size_t) (b + 1) * n)));
    std::printf ("  VOLUME automated vs by hand (-6 dB): %.1e (control: unity vs -6 dB %.3f); SEND A automated vs by hand: %.1e, in the graph %.1e (control: no send %.3f)\n",
                 diff (vAuto, vHand), diff (v0, vHand), diff (sAuto, sHand), diff (gAuto, gHand), diff (gNone, gHand));
    std::printf ("  BALANCE automated hard right: L %.4f, R %.3f; LFO on VOLUME: block peaks %.3f .. %.3f; on BALANCE: L-R up to %.3f; amount 0: %.1e; allocations %ld\n",
                 bL, bR, lo, hi, lrMax, diff (mZero, v0), vAuto.allocs + sAuto.allocs + gAuto.allocs + bRight.allocs + mVol.allocs + mBal.allocs);
    CHECK (diff (vAuto, vHand) < 1e-6f && diff (v0, vHand) > 0.05f);
    CHECK (diff (sAuto, sHand) < 1e-6f && diff (gAuto, gHand) < 1e-6f && diff (gNone, gHand) > 0.05f);
    std::printf ("  with group 1 300 samples late: SEND A automated vs by hand %.1e; planted (not an edge) %.3f - %s\n", diff (lAuto, lHand), diff (lPlant, lHand), diff (lPlant, lHand) > 0.01f ? "caught" : "NOT CAUGHT");
    CHECK (diff (lAuto, lHand) < 1e-6f && diff (lPlant, lHand) > 0.01f);
    CHECK (bL < 1e-6f && bR > 0.3f);
    CHECK (hi > lo * 1.5f && lo > 0.0f && lrMax > 0.1f && diff (mZero, v0) == 0.0f);
    CHECK (vAuto.allocs + sAuto.allocs + gAuto.allocs + bRight.allocs + mVol.allocs + mBal.allocs == 0);
    // the loop rules: return A goes into group 1 - group 1's send A can't start moving (a route even at zero); its send B can (B goes to the
    // master); with a lane on send A already, return A can't go into group 1; planted: the moving send ignored - the loop is allowed
    {
        MixerSettings m; m.ret[0].dest = 1;
        std::string why;
        const bool refusedA = mixroute::movingSendRefused (m, 0, G, 1, &why), allowedB = ! mixroute::movingSendRefused (m, 0, G, 2);
        const bool volOk = ! mixroute::movingSendRefused (m, 0, G, 0) && ! mixroute::movingSendRefused (m, 0, G, 3);
        MixerSettings m2; const uint32_t moved = 1u << (0 * kReturns + 0);
        std::string why2;
        const bool retRefused = ! mixroute::setReturnDest (m2, 0, 1, &why2, moved);
        MixerSettings m3; const bool plantedAllowed = mixroute::setReturnDest (m3, 0, 1, nullptr, 0);   // (planted: the lane not counted)
        MixerSettings m4; m4.ret[0].dest = 1; const bool fileCaught = ! mixroute::valid (m4, nullptr, moved) && mixroute::valid (m4, nullptr, 0);
        // modulation's routes count as well as lanes
        MixerSettings m5; initModulator (m5.mods.mod[2], ModSource::Lfo); m5.mods.mod[2].route[0].target = G + 3; m5.mods.mod[2].route[0].param = 2;
        const bool modCounted = mixroute::modMovedSends (m5) == 1u << (3 * kReturns + 1);
        std::printf ("  loops: a send that would close one can't start moving %s (\"%s\"); send B / VOLUME / BALANCE free %s; with a lane on the send the return can't go in %s; "
                     "planted (lane ignored): allowed %s; a file with it refused %s; a modulator's route counted %s\n",
                     refusedA ? "yes" : "NO", why.c_str(), allowedB && volOk ? "yes" : "NO", retRefused ? "yes" : "NO", plantedAllowed ? "yes (caught)" : "NO", fileCaught ? "yes" : "NO", modCounted ? "yes" : "NO");
        CHECK (refusedA && ! why.empty() && allowedB && volOk && retRefused && ! why2.empty() && plantedAllowed && fileCaught && modCounted);
    }
}

int main()
{
    if (const char* only = std::getenv ("PRV_ONLY"); only && std::string (only) == "timeline") { testSongTimeline(); std::printf ("\n%d checks failed\n", failures); return failures == 0 ? 0 : 1; }
    if (const char* only = std::getenv ("PRV_ONLY"); only && std::string (only) == "activity") { testInstrumentActivity(); std::printf ("\n%d checks failed\n", failures); return failures == 0 ? 0 : 1; }
    if (const char* only = std::getenv ("PRV_ONLY"); only && std::string (only) == "transitions") { testRoutingTransitions(); std::printf ("\n%d checks failed\n", failures); return failures == 0 ? 0 : 1; }
    if (const char* only = std::getenv ("PRV_ONLY"); only && std::string (only) == "transitionstress") { testTransitionStress(); std::printf ("\n%d checks failed\n", failures); return failures == 0 ? 0 : 1; }
    if (const char* only = std::getenv ("PRV_ONLY"); only && std::string (only) == "autotiming") { testAutomationTiming(); std::printf ("\n%d checks failed\n", failures); return failures == 0 ? 0 : 1; }
    if (const char* only = std::getenv ("PRV_ONLY"); only && std::string (only) == "meterpoints") { testMeterPoints(); std::printf ("\n%d checks failed\n", failures); return failures == 0 ? 0 : 1; }
    if (const char* only = std::getenv ("PRV_ONLY"); only && std::string (only) == "ducktiming") { testDuckTiming(); std::printf ("\n%d checks failed\n", failures); return failures == 0 ? 0 : 1; }
    if (const char* only = std::getenv ("PRV_ONLY"); only && std::string (only) == "groupstrips") { testGroupStrips(); std::printf ("\n%d checks failed\n", failures); return failures == 0 ? 0 : 1; }
    if (const char* only = std::getenv ("PRV_ONLY"); only && std::string (only) == "duckpaths") { testDuckPaths(); std::printf ("\n%d checks failed\n", failures); return failures == 0 ? 0 : 1; }
    if (const char* only = std::getenv ("PRV_ONLY"); only && std::string (only) == "graph") { testRoutingGraph(); std::printf ("\n%d checks failed\n", failures); return failures == 0 ? 0 : 1; }
    if (const char* only = std::getenv ("PRV_ONLY"); only && std::string (only) == "bouncemodes") { testBounceModes(); std::printf ("\n%d checks failed\n", failures); return failures == 0 ? 0 : 1; }
    if (const char* only = std::getenv ("PRV_ONLY"); only && std::string (only) == "bouncelive") { testBounceLive(); std::printf ("\n%d checks failed\n", failures); return failures == 0 ? 0 : 1; }
    if (const char* only = std::getenv ("PRV_ONLY"); only && std::string (only) == "trackorder") { testTrackOrder(); std::printf ("\n%d checks failed\n", failures); return failures == 0 ? 0 : 1; }
    if (const char* only = std::getenv ("PRV_ONLY"); only && std::string (only) == "modbuffers") { testModBuffers(); std::printf ("\n%d checks failed\n", failures); return failures == 0 ? 0 : 1; }
    if (const char* only = std::getenv ("PRV_ONLY"); only && std::string (only) == "modlinks") { testModLinks(); std::printf ("\n%d checks failed\n", failures); return failures == 0 ? 0 : 1; }
    if (const char* only = std::getenv ("PRV_ONLY"); only && std::string (only) == "meterhistory") { testMeterHistory(); std::printf ("\n%d checks failed\n", failures); return failures == 0 ? 0 : 1; }
    if (const char* only = std::getenv ("PRV_ONLY"); only && std::string (only) == "stage12") { testNewSlotTargets(); std::printf ("\n%d checks failed\n", failures); return failures == 0 ? 0 : 1; }
    if (const char* only = std::getenv ("PRV_ONLY"); only && std::string (only) == "meters") { testSharedMeters(); std::printf ("\n%d checks failed\n", failures); return failures == 0 ? 0 : 1; }
    if (const char* only = std::getenv ("PRV_ONLY"); only && std::string (only) == "mutesolo") { testMuteSolo(); std::printf ("\n%d checks failed\n", failures); return failures == 0 ? 0 : 1; }
    if (const char* only = std::getenv ("PRV_ONLY"); only && std::string (only) == "inserts8") { testMixerInserts8(); std::printf ("\n%d checks failed\n", failures); return failures == 0 ? 0 : 1; }
    if (const char* only = std::getenv ("PRV_ONLY"); only && std::string (only) == "routepdc") { testRoutePdc(); std::printf ("\n%d checks failed\n", failures); return failures == 0 ? 0 : 1; }
    if (const char* only = std::getenv ("PRV_ONLY"); only && std::string (only) == "routinglegacy") { testMixerRoutingLegacy(); std::printf ("\n%d checks failed\n", failures); return failures == 0 ? 0 : 1; }
    if (const char* only = std::getenv ("PRV_ONLY"); only && std::string (only) == "routing") { testRoutingPrototype(); std::printf ("\n%d checks failed\n", failures); return failures == 0 ? 0 : 1; }
    if (const char* only = std::getenv ("PRV_ONLY"); only && std::string (only) == "vdc") { testVisualDelayCompensation(); std::printf ("\n%d checks failed\n", failures); return failures == 0 ? 0 : 1; }
    if (const char* only = std::getenv ("PRV_ONLY"); only && std::string (only) == "samplereplace") { testSampleReplaceWhilePlaying(); std::printf ("\n%d checks failed\n", failures); return failures == 0 ? 0 : 1; }
    if (const char* only = std::getenv ("PRV_ONLY"); only && std::string (only) == "reliability") { testSampleBoundaries(); testRenderBlockSizes(); std::printf ("\n%d checks failed\n", failures); return failures ? 1 : 0; }
    if (const char* only = std::getenv ("PRV_ONLY"); only && std::string (only) == "helix") { testHelix(); testCrafty(); std::printf (failures == 0 ? "\nALL PASSED\n" : "\nFAILED\n"); return failures == 0 ? 0 : 1; }
    if (const char* only = std::getenv ("PRV_ONLY"); only && std::string (only) == "tg101") { testTg101(); std::printf (failures == 0 ? "\nALL PASSED\n" : "\nFAILED\n"); return failures == 0 ? 0 : 1; }
    if (const char* only = std::getenv ("PRV_ONLY"); only && std::string (only) == "renderwav")
    {
        // (analysis) RENDER WAV, as the app does it, with the default options (A500, 8-BIT, 8CH GRIT): SUB, ACID, REESE
        const char* dir = exportDir(); if (dir == nullptr) return 1;
        const char* keys[] = { kSubKey, kAcidKey, kReeseKey };
        const char* names[] = { "SUB", "ACID", "REESE" };
        for (int k = 0; k < 3; ++k)
        {
            auto sHeap = std::make_unique<Song>(); Song& s = *sHeap;   // (a new song, as NEW makes it)
            makeBuiltin (s.instruments[0], keys[k]);
            s.blocks[0].lines = 32;
            s.blocks[0].at (0, 0) = Cell { 13, 1, 0, 0 };    // C-2 (MIDI 36)
            s.blocks[0].at (16, 0) = Cell { 25, 1, 0, 0 };   // C-3
            // (as renderSongToWav: the default options, 4096-sample blocks)
            auto held = std::make_unique<Player>();
            Player& p = *held;
            p.options = PaulaOptions {};
            if (std::getenv ("PRV_CLEAN")) p.options.model = PaulaOptions::Model::Clean;
            if (std::getenv ("PRV_MIX")) p.forceMixPath = true;   // (a song using the mixer: each track through its strip)
            p.setSampleRate (48000);
            p.synths().factory = [] (int, const Instrument& in, double r) { return createBuiltinSynth (in, r); };
            p.synths().syncNow (s, 48000);
            p.synths().prepare (48000, MixerEngine::kMaxBlock);
            p.setSong (&s);
            p.mixer().syncEffectsNow (s.mixer);
            std::vector<float> L (4096), R (4096), out;
            p.render (L.data(), R.data(), MixerEngine::kMaxBlock);
            p.playSong();
            for (int b = 0; b < 48000 * 4 / 4096; ++b) { p.render (L.data(), R.data(), 4096); out.insert (out.end(), L.begin(), L.end()); }
            const std::string f = std::string (dir) + "/" + names[k] + "_render.f32";
            writeF32 (f, out.data(), out.size());
            std::printf ("%s rendered\n", names[k]);
        }
        return exportFailures ? 1 : 0;
    }
    if (const char* only = std::getenv ("PRV_ONLY"); only && std::string (only) == "chain")
    {
        // (analysis) a held note on SUB, ACID and REESE at their defaults: straight from the synth, and through the player
        const char* dir = exportDir(); if (dir == nullptr) return 1;
        const char* keys[] = { kSubKey, kAcidKey, kReeseKey };
        const char* names[] = { "SUB", "ACID", "REESE" };
        const int sr = std::getenv ("PRV_SR") ? std::atoi (std::getenv ("PRV_SR")) : 48000;
        for (int k = 0; k < 3; ++k)
            for (int note : { 36, 48 })
            {
                const int len = (sr * 2 / 480) * 480;
                std::vector<float> L ((size_t) len), R ((size_t) len);
                {
                    Instrument in; makeBuiltin (in, keys[k]);
                    auto s = createBuiltinSynth (in, sr); s->update (in);
                    s->noteOn (note, 100, 0);
                    for (int a0 = 0; a0 < len; a0 += 480) s->render (L.data() + a0, R.data() + a0, 480);
                    const std::string f = std::string (dir) + "/" + names[k] + "_" + std::to_string (note) + "_synth.f32";
                    writeF32 (f, L.data(), L.size());
                }
                {
                    auto sHeap = std::make_unique<Song> (makeSong()); Song& s = *sHeap;
                    makeBuiltin (s.instruments[4], keys[k]);
                    s.blocks[0] = Block {}; s.blocks[0].lines = 64;
                    s.blocks[0].at (0, 0) = Cell { (uint8_t) (note - 23), 5, 0, 0 };   // (tracker note: C-1 = 1 ... MIDI 36 = C-1?)
                    s.sequence = { 0 };
                    auto pHeap = std::make_unique<Player>(); Player& p = *pHeap; p.setSampleRate (sr); p.setSong (&s);
                    p.synths().factory = [] (int, const Instrument& in, double r) { return createBuiltinSynth (in, r); };
                    p.synths().syncNow (s, sr);
                    p.playBlock (0);
                    for (int a0 = 0; a0 < len; a0 += 480) p.render (L.data() + a0, R.data() + a0, 480);
                    const std::string f = std::string (dir) + "/" + names[k] + "_" + std::to_string (note) + "_player.f32";
                    writeF32 (f, L.data(), L.size());
                }
            }
        return exportFailures ? 1 : 0;
    }
    if (const char* only = std::getenv ("PRV_ONLY"); only && std::string (only) == "alias")
    {
        // (analysis) every SUB, REESE and ACID preset, notes held: raw floats for a spectrum
        const char* dir = exportDir(); if (dir == nullptr) return 1;
        auto dumpOne = [&] (const char* key, const std::vector<float>& v, const std::string& name, int note)
        {
            // at 48 kHz and at 192 kHz (no aliasing to speak of): what the 48 kHz one has more of up high is aliasing
            for (int sr : { 48000, 192000 })
            {
                Instrument in; makeBuiltin (in, key); writeBuiltinState (in, v);
                auto s = createBuiltinSynth (in, sr);
                s->update (in);
                s->noteOn (note, 127, 0);
                const int len = std::getenv ("PRV_STEADY") ? sr * 2 : sr * 4 / 10;   // (0.4 s; steady: 2 s)
                std::vector<float> L ((size_t) len), R ((size_t) len);
                s->render (L.data(), R.data(), len);
                const std::string f = std::string (dir) + "/" + name + "_" + std::to_string (note) + "_" + std::to_string (sr) + ".f32";
                writeF32 (f, L.data(), L.size());
            }
        };
        if (std::getenv ("PRV_STEADY"))
        {
            // steady notes (no sweeps): what isn't a harmonic of the note is aliasing - ACID's filter high and singing, the drives
            for (int note : { 36, 48, 60 })
            {
                for (float res : { 60.0f, 85.0f, 95.0f })
                    for (float cut : { 1500.0f, 4000.0f })
                        for (int muff = 0; muff < 3; ++muff)
                        {
                            auto v = acidPreset (0);
                            v[acid::EnvMod] = 0; v[acid::Accent] = 0; v[acid::Resonance] = res; v[acid::Cutoff] = cut; v[acid::Muffler] = (float) muff; v[acid::Drive] = muff ? 70.0f : 0.0f;
                            char nm[64]; std::snprintf (nm, sizeof (nm), "ACID_res%d_cut%d_m%d", (int) res, (int) cut, muff);
                            dumpOne (kAcidKey, v, nm, note);
                        }
                for (int dt = 0; dt < 5; ++dt)
                {
                    auto v = subPreset (0); v[sub::Drive] = 80; v[sub::DriveType] = (float) dt;
                    dumpOne (kSubKey, v, std::string ("SUB_drive") + std::to_string (dt), note);
                    auto r = reesePreset (0); r[reese::Drive] = 80; r[reese::DriveType] = (float) dt; r[reese::Voices] = 1; r[reese::MoveDepth] = 0; r[reese::Detune] = 0; r[reese::WobbleDepth] = 0; r[reese::Chorus] = 0; r[reese::Drift] = 0; r[reese::Stack] = 0; r[reese::Noise] = 0; r[reese::SubLevel] = 0; r[reese::Octave] = 0;
                    dumpOne (kReeseKey, r, std::string ("REESE_drive") + std::to_string (dt), note);
                }
            }
            return exportFailures ? 1 : 0;
        }
        for (int note : { 36, 48, 60 })
        {
            for (int i = 0; i < kSubPresets; ++i)   dumpOne (kSubKey,   subPreset (i),   std::string ("SUB_") + subPresetName (i), note);
            for (int i = 0; i < kReesePresets; ++i) dumpOne (kReeseKey, reesePreset (i), std::string ("REESE_") + reesePresetName (i), note);
            for (int i = 0; i < kAcidPresets; ++i)  dumpOne (kAcidKey,  acidPreset (i),  std::string ("ACID_") + acidPresetName (i), note);
        }
        return exportFailures ? 1 : 0;
    }
    if (const char* path = std::getenv ("PRV_WRITE_MODTRACE"))
    {
        // (Test Build 6) the legacy modulation trace, from this build's engine (see modLegacyTrace)
        const auto tr = modLegacyTrace();
        FILE* f = std::fopen (path, "wb");
        if (f == nullptr) return 1;
        for (float v : tr) { uint8_t b[4]; uint32_t u; std::memcpy (&u, &v, 4); for (int i = 0; i < 4; ++i) b[i] = (uint8_t) (u >> (8 * i)); std::fwrite (b, 1, 4, f); }
        std::fclose (f);
        std::printf ("wrote %d values to %s\n", (int) tr.size(), path);
        return 0;
    }
    if (const char* only = std::getenv ("PRV_ONLY"); only && std::string (only) == "fxtol") { testFxLegacyTrace(); testFxLegacyCrossPlatform(); std::printf ("\n%d checks failed\n", failures); return failures ? 1 : 0; }   // (Windows candidate)
    if (const char* only = std::getenv ("PRV_ONLY"); only && std::string (only) == "modext") { testModulation(); testModExtension(); testModCapacity32(); testDeviceMods(); testTremoloGate(); testFxLegacyTrace(); testFxLegacyCrossPlatform(); testFxSmoothing(); testFxSmoothing2(); testTableFactoryLibrary(); testFxLibrary(); testTableIntegration(); testDelayHeadroom(); std::printf ("\n%d checks failed\n", failures); return failures ? 1 : 0; }
    if (const char* only = std::getenv ("PRV_ONLY"); only && std::string (only) == "audit") { testAuditEventQueues(); testAuditNonFinite(); testAuditLatency(); testAuditReturnAlign(); testAuditBounceAlign(); testAuditTimeline(); testAuditSynthLatency(); testLatencyOverLimit(); testAuditCraftyTiming(); std::printf ("\n%d checks failed\n", failures); return failures ? 1 : 0; }
    if (const char* only = std::getenv ("PRV_ONLY"); only && std::string (only) == "macfb") { testMorphLfoShapes(); testLiveModTelemetry(); testFxLegacyTrace(); std::printf ("\n%d checks failed\n", failures); return failures ? 1 : 0; }   // (Mac feedback)
    if (const char* only = std::getenv ("PRV_ONLY"); only && std::string (only) == "ring") { testNoRinging(); std::printf ("\n%d checks failed\n", failures); return failures ? 1 : 0; }
    if (const char* only = std::getenv ("PRV_ONLY"); only && std::string (only) == "studio") { testStudioFx(); testModulation(); testModExtension(); testTremoloGate(); testEnvelopes(); testClockSync(); testPhrases(); testInstMacros(); testScopes(); testBreakTools(); testStretchSync(); testConditions(); std::printf ("\n%d checks failed\n", failures); return failures ? 1 : 0; }
    testAuditEventQueues();
    testAuditNonFinite();
    testAuditLatency();
    testAuditReturnAlign();
    testAuditBounceAlign();
    testAuditTimeline();
    testAuditSynthLatency();
    testLatencyOverLimit();            // (CP13 review s4: in engine.all too, so the native build runs it - it was only in PRV_ONLY=audit / engine.audit)
    testAuditCraftyTiming();
    testDoubleHalve();
    testScopes();
    testBreakTools();
    testBreakLab();
    testStretchSync();
    testConditions();
    testLineLoop();
    testPingPong();
    testSlices();
    testNoteTranspose();
    testAkaiModels();
    testInstrumentLevel();
    testBlockSwitchAndSections();
    testMixer();
    testExtendedCommands();
    testTimeStretch();
    testAkaizer();
    testPluginSlots();
    testAutomation();
    testPluginInstruments();
    testChoppageCommands();
    testOnOff();
    testChords();
    testChordTable();
    testCapture();
    testChordDetect();
    testCapturePasses();
    testRecorder();
    testVintageSampling();
    testRangeCentsSync();
    testSampleTools();
    testCvOut();
    testEqPointsAndUtility();
    testCombine();
    testPositionRuns();
    testBlockPurge();
    testInstrumentPurge();
    testGrooveAndBreakTools();
    testInstrumentEqAndSynthShape();
    testRadio();
    testRadioFormats();
    testStems();
    testStudioFx();
    testModulation();
    testModExtension();
    testModCapacity32();
    testDeviceMods();
    testFxLegacyTrace();
    testFxLegacyCrossPlatform();
    testMorphLfoShapes();   // (Mac feedback MF-001)
    testLiveModTelemetry();   // (Mac feedback MF-004)
    testFxSmoothing();
    testFxSmoothing2();
    testTableFactoryLibrary();
    testFxLibrary();
    testTableIntegration();
    testDelayHeadroom();
    testTremoloGate();
    testEnvelopes();
    testClockSync();
    testPhrases();
    testSubSynth();
    testGrainSynth();
    testSubBeat();
    testRaveSynth();
    testReeseSub();
    testRom();
    testMorphFilter();
    testMorphSynth();
    testNoStuckNotes();
    testNoRinging();
    testOversampling();
    testAcidSynth();
    testTg101();
    testHelix();
    testCrafty();
    testDrumSynth();
    testPadSynth();
    testPadSample();
    testReeseDeep();
    testSubDeep();
    testRaveDeep();
    testMorphDeep();
    testGrainDeep();
    testReeseSynth();
    testDubThrows();
    testLiveMode();
    testCrunch();
    testDuckAndLowEnd();
    testGear();
    testAkaiS1000();
    testAkaiS950();
    testAkaiSamples();
    testInstMacros();
    testBlepSteps();
    testVolumeGrid();
    testModelFilters();
    testBlepCpu();
    testSampleOnOff();
    testLatency();
    testMidiOut();
    testBounce();
    testBalance();
    testEightTracks();
    testEnvelopeAndFilter();
    testSongOps();
    testStereo();
    testMED();
    testRender();
    testPitch();
    testMod16();
    testSkipOnce();
    testMegaFilters();
    testSidechainDuck();
    testTables();
    testTableBank();
    testTableAfterOff();
    testTableCommandSupport();
    testPhatCrusher();
    testLayer();
    testModRoundTrip();
    test8SVX();
    testFuzz();
    testSampleReplaceWhilePlaying();   // (Production Workflow item 17)
    testVisualDelayCompensation();     // (Production Workflow item 55, VDC)
    testRoutingPrototype();            // (PW05 isolated routing prototype)
    testMixerRoutingLegacy();          // (CP7 review mixer stages 3-5: legacy bit-identical, groups, nesting, loops)
    testMixerInserts8();               // (mixer stage 6: 8 / 4 inserts)
    testRoutePdc();                    // (mixer stages 6 / 11: compensation through groups)
    testMuteSolo();                    // (mixer stage 9: MUTE / SOLO through groups)
    testSharedMeters();                // (mixer stages 10 / 11: shared, heard meters)
    testNewSlotTargets();              // (mixer stages 12 / 13: automation / modulation on the new slots; a full song saved and reopened)
    testRoutingTransitions();          // (CP11 review A: changes while playing)
    testRoutingGraph();                // (CP15 review s4 / s5 / s8: the one graph, group EQ, return and master EQ)
    testMeterPoints();                 // (item 39: the diagnostic metering points, lined up with what is heard)
    testDuckTiming();                  // (CP15 review s6: ducking timing measured - evidence, nothing changed)
    testDuckPaths();                   // (CP16 review s6: exactly-once ducking on every path - study, nothing changed)
    testGroupStrips();                 // (CP16 review s7: group VOLUME / SENDS / BALANCE automation and modulation)
    testTransitionStress();            // (CP12 review A: rapid changes, transition capacity)
    testMeterHistory();                // (CP11 review B: the meters while delays change)
    testModLinks();                    // (D8: modulators moving modulators)
    testModBuffers();                  // (CP12 review B: linked modulation whatever the block partition)
    testTrackOrder();                  // (Production Workflow item 9: track order in the engine)
    testBounceLive();                  // (PW08: a bounce against live playback)
    testBounceModes();                 // (PW08: the bounce modes A / B / C, engine side)
    testSongTimeline();                // (Production Workflow item 56)
    testInstrumentActivity();          // (Production Workflow items 22 + 54)
    testSampleBoundaries();
    testRenderBlockSizes();
    std::printf (failures ? "%d FAILURES\n" : "ALL PASSED\n", failures);
    return failures ? 1 : 0;
}
