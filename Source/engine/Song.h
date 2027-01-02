// Paula's Revenge - song data model
// Plain C++ (no JUCE) so the engine can be tested on its own.
#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <vector>
#include <cmath>
#include <algorithm>
#include "SynthStart.h"
#include "MixerTypes.h"
#include "Chords.h"
#include "RomBank.h"
#include <memory>

namespace prv
{
constexpr int kMaxTracks      = 16;   // (v0.94: was 8; a song has numTracks of them, 8 to start with)
constexpr int kLegacyTracks   = 8;    // the tracks songs kept before v0.94 (their part of the file still holds 8)
constexpr int kMaxInstruments = 63;
constexpr int kMaxLines       = 256;
constexpr int kMaxBlocks      = 256;
constexpr int kMaxSequence    = 256;
constexpr int kDefaultLines   = 64;

// Note values: 0 = empty, 1..96 = C-0 .. B-7, kNoteOff = key off
constexpr uint8_t kNoteNone = 0;
constexpr uint8_t kNoteMax  = 96;
constexpr uint8_t kNoteOff  = 127;
// (Production Workflow item 24, option A - owner, 23 Dec 2026) a muted note keeps its pitch with the top bit set (129 .. 224): it plays nothing,
// and nor do its instrument number and effect commands; the editor still shows and edits its pitch. A song holding one is saved at v43 with
// the REQUIRED NMUT chunk (an earlier build refuses it rather than dropping the notes quietly)
constexpr uint8_t kNoteMuted = 128;
constexpr bool noteMuted (uint8_t n) { return n > kNoteMuted && n <= kNoteMuted + kNoteMax; }
constexpr uint8_t pitchOf (uint8_t n) { return noteMuted (n) ? (uint8_t) (n - kNoteMuted) : n; }   // (the note itself, muted or not)

// Amiga PAL Paula clock (Hz). Sample rate of a note = clock / period.
constexpr double kPaulaClock = 3546895.0;
constexpr double kPi = 3.14159265358979323846;

// Rate (Hz) a sample plays at on C-3 in the Amiga convention
constexpr double kAmigaC3Rate = 16574.27;

// Effect commands: 0-F are the ProTracker set; G-Z (16..35) are extended; 36 is # (CHORD), 37 ? (CONDITION).
constexpr int kNumCommands = 42;
constexpr uint8_t kCmdChord = 36;   // #xy: plays chord slot xy from the song's chord table
constexpr uint8_t kCmdCond  = 37;   // ?xy: the step plays only on pass x of every y (?01 FILL, ?02 NOT FILL, ?03 FIRST, ?04 NOT FIRST)
constexpr uint8_t kCmdPhrase = 38;  // @xx: the note plays the instrument's phrase xx (@00: its sample, no phrase)
constexpr uint8_t kCmdDub   = 39;   // !xy: DUB THROW - x (1-F) this track into the dub echo (SEND B), y lines (0 = to the next note); !0y: the echo's feedback ride
constexpr uint8_t kCmdTable = 40;   // (v0.99) $xx: the note plays with instrument xx's TABLE ($00: no table)
constexpr uint8_t kCmdHop   = 41;   // (v0.99) >xy in a TABLE: go to row y - x more times (x 0: for ever)
// (Beta 3.1 Test Build 4, PF-027) &xx: this note plays with TABLE BANK slot xx (&00: no effect). Internal code 44, clear of
// PF-007's 42 (`~`, below) and PF-013's 43 (`%`, below).
// A song that uses it is saved as v40 (SongFile.cpp); a v39 reader would have turned it into 0, so v40 refuses it there.
constexpr uint8_t kCmdBank  = 44;
// (PW.9, PF-007) E3x and EFx in a pattern are FADE OUT (Player::fadeSamples). In a ProTracker module they are glissando and invert loop, which this player
// never played: an imported one, or one in a song from before fades, is held as ~3x / ~Fx - it plays nothing, is written back as the E3x / EFx it was
// (the song's file stays as it is, SAVE MOD too), and can never become a fade. A song with a fade in it is saved with a required FADE chunk (v43)
constexpr uint8_t kCmdPtLegacy = 42;
// (PW.9, PF-013) %xy: REVERB THROW - as DUB THROW, into return A (SEND A): x (1-F) how much, y lines (0 = to the next note); %0y is kept for later and
// does nothing. (Its design asked for `&`, which TABLE BANK has had since.) A song that uses it is saved with a required RTHR chunk (v43)
constexpr uint8_t kCmdVerb = 43;
inline bool isFadeCommand (int c, int p) { return c == 0xE && ((p >> 4) == 0x3 || (p >> 4) == 0xF); }
inline bool commandKnown (int c) { return (c >= 0 && c < kNumCommands) || c == kCmdBank || c == kCmdPtLegacy || c == kCmdVerb; }
inline char commandChar (int c) { return c == kCmdChord ? '#' : c == kCmdCond ? '?' : c == kCmdPhrase ? '@' : c == kCmdDub ? '!' : c == kCmdTable ? '$' : c == kCmdHop ? '>' : c == kCmdBank ? '&' : c == kCmdPtLegacy ? '~' : c == kCmdVerb ? '%' : c < 10 ? (char) ('0' + c) : (char) ('A' + c - 10); }
// ?xy: does the step play on this pass of its block (1 = the first time it plays), with FILL held or not
inline bool conditionPlays (uint8_t p, int passNo, bool fill)
{
    const int x = p >> 4, y = p & 15;
    if (x == 0)
        return y == 1 ? fill : y == 2 ? ! fill : y == 3 ? passNo <= 1 : y == 4 ? passNo > 1 : true;
    const int every = std::max (1, y);
    return (std::max (1, passNo) - 1) % every == (x - 1) % every;
}
inline int  commandFromChar (char ch)
{
    if (ch == '#') return kCmdChord;
    if (ch == '?') return kCmdCond;
    if (ch == '@') return kCmdPhrase;
    if (ch == '!') return kCmdDub;
    if (ch == '$') return kCmdTable;
    if (ch == '>') return kCmdHop;
    if (ch == '&') return kCmdBank;
    if (ch == '%') return kCmdVerb;
    if (ch >= '0' && ch <= '9') return ch - '0';
    if (ch >= 'a' && ch <= 'z') ch = (char) (ch - 'a' + 'A');
    if (ch >= 'A' && ch <= 'Z') return ch - 'A' + 10;
    return -1;
}
constexpr uint8_t cmdLetter (char c) { return (uint8_t) (c - 'A' + 10); }
// (Test Build 6, D1 approved at the TB6 Checkpoint 1 review) the commands a TABLE row runs only when the song's NEW TABLE
// COMMANDS is on (BETA_3_1_TB6_PHASE1_SPECIFICATIONS.md s1 classes B / C): before Test Build 6 a table kept them and did
// nothing with them (NEW-044), so a song from before keeps that unless its owner turns them on
inline bool tableCommandIsNew (int c, uint8_t p)
{
    const int x = p >> 4;
    if (c == 0x0) return p != 0;   // (000 is an empty column)
    if (c == 0x3 || c == 0x4 || c == 0x5 || c == 0x6 || c == 0x7 || c == 0xA) return true;
    if (c == 0xE) return x == 0x4 || x == 0x7 || x == 0xD;
    if (c == cmdLetter ('X')) return x == 0 || x == 3;
    return c == cmdLetter ('G') || c == cmdLetter ('K') || c == cmdLetter ('Y') || c == kCmdDub;
}

struct Cell
{
    uint8_t note   = 0;   // 0 none, 1..96, kNoteOff
    uint8_t instr  = 0;   // 0 none, 1..63
    uint8_t cmd    = 0;   // 0..41 (0-F ProTracker, G-Z extended, # ? @ ! $ >) or 44 (& TABLE BANK): commandKnown()
    uint8_t param  = 0;   // 0x00 .. 0xFF
    uint8_t cmd2   = 0;   // second effect column
    uint8_t param2 = 0;

    bool fx1Empty() const { return cmd == 0 && param == 0; }
    bool fx2Empty() const { return cmd2 == 0 && param2 == 0; }
    bool isEmpty() const { return note == 0 && instr == 0 && fx1Empty() && fx2Empty(); }
    bool muted() const { return noteMuted (note); }   // (item 24) the whole cell plays nothing
    bool operator== (const Cell& o) const { return note == o.note && instr == o.instr && cmd == o.cmd && param == o.param && cmd2 == o.cmd2 && param2 == o.param2; }
    // looks for a command in either column
    bool has (uint8_t c, uint8_t& p) const
    {
        if (cmd == c && ! (c == 0 && param == 0)) { p = param; return true; }
        if (cmd2 == c && ! (c == 0 && param2 == 0)) { p = param2; return true; }
        return false;
    }
};

// ---- graphical AUTOMATION: a block's envelopes. Each moves one control while the block plays:
// a mixer slot's effect parameter (target = slot), a track's strip (kModStripBase + track: 0
// VOLUME as the fader's travel, 1 SEND A, 2 SEND B), a MACRO (kModMacroBase + mod) or a plug-in
// instrument's parameter (kAutoInstrumentBase + instrument).
enum class AutoShape : uint8_t { Points = 0, Lines, Curves, Count };   // hold / straight / bent
struct AutoPoint
{
    float pos = 0;          // in lines from the top of the block (fractions allowed)
    float value = 0.5f;     // 0..1
    float curve = 0;        // CURVES: how the way to the next point bends (-1..1)
    bool operator== (const AutoPoint& o) const { return pos == o.pos && value == o.value && curve == o.curve; }
};
struct AutoLane
{
    int target = -1, param = -1;
    AutoShape shape = AutoShape::Lines;
    std::vector<AutoPoint> points;      // in order of pos
    std::string name;                   // "TRACK 1 TAPE ECHO: FEEDBACK"
    bool bypass = false;                // (Test Build 4, PF-025) kept but not played (a grey star); a song with one is saved as v40
    uint32_t fxId = 0;                  // (mixer stage 1) a slot target: the effect it was drawn for (0: not bound - whatever is there)
    std::string paramId;                // (Modulation V4, MOD-V4 C) a hosted plug-in's parameter: its ID, which finds it again when its index moves
    bool missing = false;               // (not saved) that ID isn't in the plug-in loaded now: kept, but not played
    bool valid() const { return target >= 0 && param >= 0; }
    bool operator== (const AutoLane& o) const { return target == o.target && param == o.param && shape == o.shape && points == o.points && name == o.name && bypass == o.bypass && paramId == o.paramId; }
    // the value at a position (before the first point: the first's; after the last: the last's)
    float valueAt (double pos) const
    {
        if (points.empty()) return 0.5f;
        if (pos <= points.front().pos) return points.front().value;
        if (pos >= points.back().pos) return points.back().value;
        size_t i = 1;
        while (i < points.size() && points[i].pos <= pos) ++i;
        const auto& a = points[i - 1];
        const auto& b = points[i];
        if (shape == AutoShape::Points || b.pos <= a.pos) return a.value;
        double t = (pos - a.pos) / (b.pos - a.pos);
        if (shape == AutoShape::Curves && a.curve != 0.0f)
        {
            // bent: fast then slow (curve > 0) or slow then fast (curve < 0)
            const double k = std::pow (2.0, -3.0 * a.curve);
            t = std::pow (t, k);
        }
        return (float) (a.value + (b.value - a.value) * t);
    }
    void sort() { std::stable_sort (points.begin(), points.end(), [] (const AutoPoint& x, const AutoPoint& y) { return x.pos < y.pos; }); }
};

struct Block
{
    int lines = kDefaultLines;
    std::string name;                  // shown in the sequence list (empty = none)
    std::vector<std::array<Cell, kMaxTracks>> rows = std::vector<std::array<Cell, kMaxTracks>> (kMaxLines);
    std::vector<AutoLane> lanes;       // AUTOMATION envelopes
    AutoLane* lane (int target, int param) { for (auto& l : lanes) if (l.target == target && l.param == param) return &l; return nullptr; }
    const AutoLane* lane (int target, int param) const { for (auto& l : lanes) if (l.target == target && l.param == param) return &l; return nullptr; }

    Cell&       at (int line, int track)       { return rows[(size_t) line][(size_t) track]; }
    const Cell& at (int line, int track) const { return rows[(size_t) line][(size_t) track]; }
    void clear() { for (auto& r : rows) r.fill (Cell{}); }
};

// Times in seconds, sustain 0..1
struct Envelope
{
    bool  on = false;
    float attack = 0.005f, decay = 0.3f, sustain = 1.0f, release = 0.2f;
    bool operator== (const Envelope& o) const { return on == o.on && attack == o.attack && decay == o.decay && sustain == o.sustain && release == o.release; }
};

enum class FilterType : uint8_t { Off = 0, LowPass, HighPass, BandPass, Notch, Peak, AllPass };   // (v0.96: + NOTCH, PEAK, ALL PASS)

// Tracker note -> MIDI note (C-3 = 60)
inline int midiNoteFor (int note) { return std::clamp (note + 23, 0, 127); }

static_assert (kMaxInstruments == kMixInstruments, "each instrument has its own mixer inserts");

// a PHRASE: a little pattern an instrument's note plays instead of its sample - one track of a
// block (made for it, not in the song's sequence). Its notes are moved by how far the note played
// is from C-3 (TRANSPOSE off: played as written).
constexpr int kMaxPhrases = 16;

// (v0.99) a TABLE, as on the M8: 16 rows that step along with every note the instrument plays, one row every SPEED
// ticks - each row can move the note (semitones from the note played), set its level (00-40, 40 = as it is) and
// carry two commands (`>xy` loops back). It runs alongside the note, so one note can arpeggiate, ratchet, flam,
// pan or open its filter in steps.
constexpr int kTableRows = 16;
constexpr int kTableNoNote = -128;   // (an empty NOTE: the row leaves the pitch as it is)
constexpr int kTableNoVol = 255;     // (an empty VOL)
struct TableRow
{
    int note = kTableNoNote;   // semitones from the note played (-48..+48), or empty
    int vol = kTableNoVol;     // 00-40, or empty
    uint8_t cmd = 0, param = 0, cmd2 = 0, param2 = 0;
    bool fx1Empty() const { return cmd == 0 && param == 0; }
    bool fx2Empty() const { return cmd2 == 0 && param2 == 0; }
    bool isEmpty() const { return note == kTableNoNote && vol == kTableNoVol && fx1Empty() && fx2Empty(); }
    bool operator== (const TableRow& o) const { return note == o.note && vol == o.vol && cmd == o.cmd && param == o.param && cmd2 == o.cmd2 && param2 == o.param2; }
};
struct InstrumentTable
{
    bool on = false;
    int  speed = 1;                       // ticks a row (1 = every tick; 0 = a row a LINE, at the song's speed)
    TableRow rows[kTableRows];
    bool used() const { for (const auto& r : rows) if (! r.isEmpty()) return true; return false; }
    bool operator== (const InstrumentTable& o) const
    {
        if (on != o.on || speed != o.speed) return false;
        for (int i = 0; i < kTableRows; ++i) if (! (rows[i] == o.rows[i])) return false;
        return true;
    }
};
// (Beta 3.1 Test Build 4, PF-027) the TABLE BANK: 255 tables the whole song shares, slots 01-FF, picked for a note by &xx.
// A bank table is an instrument TABLE's SPEED and 16 rows (its ON is not used: & is the switch, for that note only) with a
// name and a category. The slots are part of the song (no allocation when a note picks one; the audio thread never reads
// the names). A slot's index never changes by itself: ADD fills the first empty one, DELETE empties a slot in place.
constexpr int kBankSlots = 255;
constexpr int kBankNameMax = 24, kBankCategoryMax = 16;   // (characters kept: names and categories as typed, cut to these)
constexpr int kTableSourceBank = kMaxInstruments;   // (a voice's table source: 0-62 an instrument's TABLE, 63 + n: bank slot n)
struct BankTable
{
    std::string name, category;
    InstrumentTable table;
    bool present() const { return ! name.empty() || ! category.empty() || table.used() || table.speed != 1; }
    bool operator== (const BankTable& o) const { return name == o.name && category == o.category && table == o.table; }
};

struct Phrase
{
    int  block = -1, track = 0;
    int  keyLo = 1, keyHi = 96;             // the notes that play it (C-0..B-7: all of them)
    int  lpb = 4;                           // its lines a beat (4 = the song's own, 2 = half, 8 = double)
    bool loop = false;
    int  loopStart = 0, loopEnd = -1;       // lines (loopEnd -1 = its last line)
    bool transpose = true;
    bool operator== (const Phrase& o) const
    {
        return block == o.block && track == o.track && keyLo == o.keyLo && keyHi == o.keyHi && lpb == o.lpb
            && loop == o.loop && loopStart == o.loopStart && loopEnd == o.loopEnd && transpose == o.transpose;
    }
};

// (item 34) an instrument's Drum Lab kit, copied with it as its sample is. Defined in DrumLab.cpp: a kit holds a Song
struct DrumKit;
struct BreakLabState;   // (BreakLab.h)
struct BreakLayers;     // (DrumLayers.h)
struct KitRef
{
    KitRef() noexcept; ~KitRef(); KitRef (const KitRef&); KitRef& operator= (const KitRef&); KitRef (KitRef&&) noexcept; KitRef& operator= (KitRef&&) noexcept;
    DrumKit* get() const { return p; }
    void reset (DrumKit* k);                             // (takes it over)
    explicit operator bool() const { return p != nullptr; }
private:
    DrumKit* p = nullptr;
};

struct Instrument
{
    std::string name;
    // (Production Workflow item 30, v43 - owner 21 Dec 2026) where its sample was loaded from: the file's full path ('/' between folders)
    // and, written when the song is saved inside that folder's tree, its path from the song's folder (found first when the song and its
    // samples move together - COLLECT ALL & SAVE). Only a hint for the sample browser: the sample itself is always kept in the song,
    // so a song never depends on the file. Empty: not known (an embedded, recorded or imported-from-disk-image sample)
    std::string sourcePath, sourceRel;
    std::vector<int16_t> data;   // left (or mono), nominally 16574 Hz at C-3 (Amiga convention)
    std::vector<int16_t> dataR;  // right channel; empty for mono samples
    int loopStart  = 0;          // in samples
    int loopLength = 0;          // in samples, < 4 = no loop
    int playStart  = 0;          // START / END: the part of the sample that plays (not destructive);
    int playEnd    = 0;          //   playEnd 0 = to the end. The loop is cut at END.
    bool pingPong  = false;      // loop back and forth instead of jumping to the start
    int volume     = 64;         // 0..64
    int finetune   = 0;          // -8..7 (1/8 semitone steps)
    int transpose  = 0;          // semitones
    int cents      = 0;          // FINE on PARAMS: -100..+100 cents (on top of finetune)
    int syncLines  = 0;          // BEAT SYNC: the sample (START to END) lasts this many lines at C-3, repitched (0 = off)
    // STRETCH: BEAT SYNC that keeps the pitch - the sample is time-stretched (Akai CLASSIC or AKAIZER) to the
    // length BEAT SYNC wants, again whenever the tempo changes; the original is kept in stretchSrc
    int stretchMode  = 0;          // 0 = off (BEAT SYNC repitches), 1 = CLASSIC, 2 = AKAIZER
    int stretchSemis = 0;          // pitch, -24..+24 semitones, without changing the length
    struct StretchSource
    {
        std::vector<int16_t> data, dataR;
        std::vector<int> slices;
        int playStart = 0, playEnd = 0, loopStart = 0, loopLength = 0;
        double factor = 0;         // the stretch rendered now (0 = none yet)
        int semis = 0, mode = 0;   // (and what it was rendered with)
        uint64_t mark = 0;         // a fingerprint of the rendered data: an edit to it shows
        bool empty() const { return data.empty(); }
    } stretchSrc;
    double rate    = kAmigaC3Rate; // Hz the sample plays at on C-3
    double natRate = 0;            // rate at which it sounds as recorded (0 = same as rate); RATE changes move away from it
    double pitchShift() const { return natRate > 0 ? 12.0 * std::log2 (rate / natRate) : 0.0; }   // semitones

    // sound shaping (all neutral by default, so MOD/MED/old songs sound as before)
    Envelope   volEnv;                      // when off, notes play at full level and OFF cuts
    FilterType filter      = FilterType::Off;
    float      cutoff      = 20000.0f;      // Hz
    float      resonance   = 0.0f;          // 0..1
    Envelope   filterEnv { true, 0.005f, 0.3f, 0.0f, 0.2f };
    float      filterEnvAmount = 0.0f;      // octaves, -8..+8
    float      keyTrack    = 0.0f;          // 0..1 (1 = cutoff follows the note fully)
    // (v0.96) the Mega Synth filters: MODEL 0 = Paula's own state-variable filter (as before); 1-17 the classic
    // analogue models; 18-35 the character models (see MegaFilter.h). SLOPE 0-3 = 6 / 12 / 18 / 24 dB.
    int        filterModel = 0;
    int        filterSlope = 1;
    float      filterDrive = 0.0f;          // dB, 0..24 (0 = clean)
    float      filterMix   = 1.0f;          // 0..1 (parallel dry / filtered)
    float      filterChar  = 0.5f;          // 0..1, the character models' CHARACTER knob
    // PHRASES: a note plays a little pattern instead of the sample (see Phrase). Which one: @xx on
    // the note picks it (@00 = the sample), otherwise the first whose keys hold the note; none = the sample
    std::vector<Phrase> phrases;
    bool hasPhrase() const { return ! phrases.empty(); }
    int  phraseFor (int note, int pick) const   // pick: the note's @xx (-1 = none); the phrase's index, -1 = the sample
    {
        if (pick == 0) return -1;
        if (pick > 0) return pick <= (int) phrases.size() ? pick - 1 : -1;
        for (int i = 0; i < (int) phrases.size(); ++i)
            if (note >= phrases[(size_t) i].keyLo && note <= phrases[(size_t) i].keyHi) return i;
        return -1;
    }
    bool       amigaPan    = true;          // follow the Amiga L/R track layout
    int        pan         = 128;           // 0..255 when amigaPan is off
    // (Production Workflow PW08) AS RECORDED: a bounce made by mode A / B / C - its sample is the instrument's sound as recorded (each
    // track's side, the machine's voice character already in it), so it plays straight: full level, centred, no Amiga side, no 8-bit /
    // stepped / band-limited voice model, no 0.7 stereo law. Never set on anything else (a song with one: the REQUIRED chunk IREC, v43)
    bool       asRecorded  = false;

    // slicing: start points of each slice (sorted, first is 0). Empty = no slices.
    std::vector<int> slices;
    bool       sliceKeys   = false;         // notes play slices: C-3 = slice 1, C#3 = slice 2...
    int  numSlices() const { return (int) slices.size(); }
    // start/end of slice i (end exclusive); false if there's no such slice
    bool sliceRange (int i, int& start, int& end) const
    {
        if (i < 0 || i >= (int) slices.size()) return false;
        start = std::clamp (slices[(size_t) i], 0, (int) data.size());
        end = i + 1 < (int) slices.size() ? std::clamp (slices[(size_t) i + 1], start, (int) data.size()) : (int) data.size();
        return end > start;
    }

    bool hasShaping() const { return volEnv.on || filter != FilterType::Off || ! amigaPan; }

    // a VST3 / AU instrument instead of a sample
    bool plugin = false;
    std::string pluginKey, pluginName;
    std::vector<uint8_t> pluginState;
    int  pluginOutput = -1;                 // the track whose mixer strip it plays into; -1 = AUTO
    // (v0.95) LAYER: it plays every note (and OFF) of track layerFrom, on track layerTrack - a SUB under a bassline, say.
    // A note of its own on layerTrack plays instead; a note of layerFrom's that doesn't play (Kxx, ?xy) isn't layered
    int  layerFrom = -1, layerTrack = -1;   // -1 = off
    // (v0.97) SXX PARTS: with no slice points, Sxx plays one of this many equal parts of START..END - 16 (a bar of 16ths
    // on a one-bar break), 32, 48 or 64 (four bars of 16ths: S00..S3F). Sxx past the last part goes round again.
    int  sxxParts = 16;
    // (v0.98) PLAY THRU: a slice (SLICE TO KEYS, Sxx) or an Sxx part starts at its point but plays on to END - and round
    // the loop if there is one - instead of stopping at the slice's end
    bool sliceThru = false;
    InstrumentTable table;   // (v0.99) its TABLE
    int  sxxPartCount() const { return sxxParts == 32 || sxxParts == 48 || sxxParts == 64 ? sxxParts : 16; }
    // (v1.01) SNAP TO HITS: each Sxx part starts on the drum hit nearest its equal-cut point (within a quarter of a part),
    // not exactly on the cut - a break that isn't on the grid plays its hits whole. Part 0 stays at START.
    bool sxxSnap = true;
    // where Sxx part k (0..parts) starts: k = 0 START, k = parts END
    int sxxPoint (int k) const
    {
        const int parts = sxxPartCount();
        const double lo = rangeStart(), hi = rangeEnd();
        if (k <= 0) return (int) lo;
        if (k >= parts) return (int) hi;
        const double part = (hi - lo) / parts;
        const int grid = (int) (lo + std::floor (k * part));
        if (! sxxSnap || data.empty()) return grid;
        // a short-block loudness, and the biggest rise in it near the cut: that's the hit
        const int blk = 64;
        const int from = std::max ((int) lo + blk, grid - (int) (part * 0.25)), to = std::min ((int) hi - blk, grid + (int) (part * 0.25));
        if (to - from < blk * 2) return grid;
        auto level = [&] (int at)
        {
            float s = 0.0f;
            for (int i = at; i < at + blk; ++i)
            {
                float v = std::abs ((float) data[(size_t) i]);
                if (! dataR.empty()) v = std::max (v, std::abs ((float) dataR[(size_t) i]));
                s += v;
            }
            return s;
        };
        float prev = level (from - blk), best = 0.0f, peak = prev;
        int bestAt = -1;
        for (int at = from; at + blk <= to; at += blk / 2)
        {
            const float e = level (at);
            peak = std::max (peak, e);
            const float rise = e - prev;
            if (rise > best) { best = rise; bestAt = at; }
            prev = e;
        }
        // only a real hit (a clear jump); and start just before it, so its attack isn't cut
        if (bestAt < 0 || best < peak * 0.35f) return grid;
        return std::max ((int) lo, bestAt - blk / 2);
    }
    bool layered() const { return layerFrom >= 0 && layerTrack >= 0 && layerFrom != layerTrack; }
    int  bendRange = 2;                     // semitones, to match the synth's pitch bend range
    AutoTarget knobs[kInstrumentKnobs];     // its own knobs (L, Q, H, W); target is this instrument
    bool chord = false;                     // (v0.13 songs: 0xy played chords; converted to #xy on loading)
    bool isPlugin() const { return plugin; }   // (also true for MIDI out: both play through the synth rack)
    bool isBuiltin() const { return plugin && pluginKey.rfind ("SYN:", 0) == 0; }   // a built-in synth (SUB, GRANULAR)
    bool isDrumLab() const { return plugin && kit && pluginKey == "SYN:DRUMLAB"; }
    bool isChoppage() const { return plugin && pluginKey == "BUILTIN:CHOPPAGE"; }   // (its own Uxy / Sxx / 9xx)

    // MIDI out to hardware instead of a sample (plugin is true as well; pluginKey = "MIDI:" + device)
    bool midiOut = false;
    std::string midiDevice;                 // the MIDI output's name
    int  midiChannel = 1;                   // 1..16
    int  midiDelayMs = 0;                   // -50..+200: later MIDI, or (negative) later audio
    int  midiCC[kInstrumentKnobs] { 74, 71, 73, 10 };   // the CCs knobs L, Q, H, W send (128 + n: the GEAR's parameter n)
    int  midiGear = 0;                      // GEAR (GearMaps.h): the synth on the other end, its controls by name; 0 = NONE
    std::shared_ptr<const BreakLayers> layers;  // (PW.20) its LIVE DRUM LAYERS: one-shots its hits start with them (DrumLayers.h). Never changed in place. Saved with the song (BLYR, REQUIRED: an earlier build would play it without them)
    std::shared_ptr<const BreakLabState> lab;   // (PW.19) what BREAK LAB keeps beside its sample: never heard by itself, never changed in place (a change makes a new one). Saved with the song (BLAB, optional: an earlier build passes it over)
    std::shared_ptr<const RomBank> rom;     // ROM (v0.77): its tones' samples - shared, never changed in place (a change makes a new bank)
    bool midiClock = false;                 // send MIDI clock and start / stop to the device
    bool isMidiOut() const { return plugin && midiOut; }

    // CV OUT to a modular (a DC-coupled interface like the Expert Sleepers ES-9): pitch (1 V/oct,
    // through the calibration map when there is one), gate, velocity and a mod voltage on the
    // interface's outputs (1-16; 1-2 are the music). plugin is true as well; pluginKey = "CV:"
    bool cvOut = false;
    int  cvPitchOut = 3, cvGateOut = 4, cvVelOut = 0, cvModOut = 0;   // 0 = not used
    float cvFullScale = 10.0f;              // the volts the interface puts out at full scale (ES-9: 10)
    float cvGateVolts = 5.0f;               // a gate's (and a trigger's) level
    int  cvOctave = 0;                      // -4..+4: the notes an octave or more up / down
    std::vector<float> cvMapNotes, cvMapVolts;   // AUTO-TUNE: measured (pitch as a MIDI note, volts), sorted; empty = 1 V/oct, C-3 = 0 V
    std::string cvMapName;                  // the synth it was measured on
    bool isCvOut() const { return plugin && cvOut; }

    // UTILITY (samples and VST3 / AU instruments): stereo WIDTH and MONO BELOW, before the instrument's
    // inserts. Its VOLUME is the instrument's VOL itself. At the defaults it does nothing.
    float utilWidth = 1.0f;                 // 0 (mono) .. 2 (200%)
    int   utilMonoHz = 0;                   // 0 = off, else 20..500: everything below it mono
    bool  utilSteep = false;                // MONO BELOW at 48 dB/oct (LR8) instead of 24 (LR4): the lows fully mono sooner
    bool  hasUtility() const { return ! isMidiOut() && ! isCvOut() && (utilWidth != 1.0f || utilMonoHz > 0); }
    // the instrument's own EQ (up to 8 points, as a mixer channel's), after the UTILITY, before its inserts
    ChannelEq eq;
    bool  hasEq() const { return ! isMidiOut() && ! isCvOut() && eq.heard(); }   // (item 40: BYPASS heard flat)
    // a VST3 / AU instrument's filter and envelopes work on its output: the envelopes start with each
    // note of it and release when its last note ends
    bool  shapesSynth() const { return isPlugin() && ! isMidiOut() && ! isCvOut() && (volEnv.on || filter != FilterType::Off); }

    // any instrument can be switched off (the ON button): its notes are silent
    bool switchedOff = false;
    // (Production Workflow item 28) MONO: one note at a time - a new note of it, on any track or from the keys, takes over from every
    // other note of it still sounding (a sample's fades out in 5 ms; a synth's gets its note-off), so tails never overlap. false = POLY,
    // as every instrument always played. A song with one: the REQUIRED chunk IMNO (v43)
    bool mono = false;
    // (after RC1, Jamie 1 Jan 2027) ANTI-CLICK for this instrument alone: 0 as the song (every instrument until its owner chooses), 1 OFF, 2 on at 1 ms, 3 on at 2 ms. It is the sound that is CUT that
    // goes by it, whatever cuts it: a bass can fade while the drums stop dead. A song with one: the REQUIRED chunk IACK
    uint8_t antiClick = 0;
    // (Production Workflow item 29) OUT: the level leaving the instrument, after its EQ and effects - what VOL can't be, as VOL sets how hard
    // its sound goes into them (drive, compression). dB, -60 (the bottom: silent) .. +12; 0 = unity, every instrument's to start with, so
    // a song from before plays exactly as it did. A song with one off 0 dB: the REQUIRED chunk IOUT (v43)
    float outDb = 0.0f;
    static constexpr float kOutMinDb = -60.0f, kOutMaxDb = 12.0f;
    float outGain() const { return outDb <= kOutMinDb ? 0.0f : outDb == 0.0f ? 1.0f : std::pow (10.0f, std::min (outDb, kOutMaxDb) / 20.0f); }
    // (Modulation V4) its modulation bank (LFO 1-8, DRAW 1-4, ENV 1-8) - none until something is mapped. A song with one: the REQUIRED chunk IBNK (v43)
    BankRef bank;
    KitRef kit;   // (item 34) a TWISTED DRUM LAB's kit - its lanes, their samples and its patterns (DrumLab.h); none for any other instrument. A song with one: the REQUIRED chunk DLAB
    std::vector<HostDial> dials;   // (PW.6) a plug-in instrument's five dials (HDIA)

    bool hasData() const { return ! data.empty(); }
    int  rangeStart() const { return std::clamp (playStart, 0, std::max (0, (int) data.size() - 1)); }
    int  rangeEnd() const   { const int n = (int) data.size(); return playEnd > rangeStart() && playEnd < n ? playEnd : n; }
    bool hasRange() const   { return rangeStart() > 0 || rangeEnd() < (int) data.size(); }
    bool isStereo() const { return ! dataR.empty() && dataR.size() == data.size(); }
    bool isLooped() const { return loopLength >= 4 && loopStart >= 0 && (int64_t) loopStart + loopLength <= (int64_t) data.size(); }   // (NEW-017: no int overflow)
    void clear() { *this = Instrument{}; }
};

// CV SOURCES: voltages the song sends to a modular on the interface's outputs (ES-9 style)
constexpr int kCvSources = 8;
constexpr int kCvOutputs = 16;   // the interface's outputs (1-2 are the music)
enum class CvKind : uint8_t { Off = 0, Clock, Reset, Run, Lfo, Env, Knob, Count };
struct CvSource
{
    CvKind kind = CvKind::Off;
    int   out = 0;                 // the output, 1..16 (0 = none)
    float volts = 5.0f;            // CLOCK / RESET / RUN: the level; LFO: depth; ENV: the peak; KNOB: the top
    float low = 0.0f;              // LFO: centre; KNOB: the bottom
    int   ppqn = 4;                // CLOCK: pulses a beat (1-24)
    int   shape = 0;               // LFO: 0 sine, 1 triangle, 2 saw, 3 square, 4 random
    float beats = 4.0f;            // LFO: beats a cycle (0.25-64)
    int   track = 0;               // ENV: the track whose notes trigger it; KNOB: the track whose AUTO A / B sets it
    int   knob = 0;                // KNOB: 0 = AUTO A (Vxx), 1 = AUTO B (Jxx)
    float attack = 0.01f, decay = 0.2f, sustain = 0.5f, release = 0.3f;   // ENV (seconds; sustain 0..1)
    bool operator== (const CvSource& o) const
    {
        return kind == o.kind && out == o.out && volts == o.volts && low == o.low && ppqn == o.ppqn && shape == o.shape && beats == o.beats
            && track == o.track && knob == o.knob && attack == o.attack && decay == o.decay && sustain == o.sustain && release == o.release;
    }
};

// A labelled divider in the song order: the section starts at sequence position `pos`
struct SongSection
{
    int pos = 0;
    std::string name;
};

// (PB-008) ANTI-CLICK in new songs: 0 until Jamie has approved it by ear in the studio; then 1 (ms). Heard in CLEAN only, whatever it says
constexpr uint8_t kAntiClickInNewSongs = 0;
struct Song
{
    std::string name = "UNTITLED";
    int numTracks = 8;                 // 1..16 (8 to start with; TRACKS + / - in the BLOCK panel)
    int tempo     = 125;               // BPM (32..255)
    int speed     = 6;                 // ticks per line (1..31)
    bool ledFilterAtStart = false;
    // (Beta 3) a name for each track (empty: "TRACK n"). A song with any is saved as file version 38; without, as 37.
    std::array<std::string, kMaxTracks> trackNames;
    bool hasTrackNames() const { for (const auto& n : trackNames) if (! n.empty()) return true; return false; }
    // (Beta 3.1, PF-021) notes about the song, typed on the NOTES page. A song with any is saved as file version 39.
    std::string notes;
    bool hasNotes() const { return ! notes.empty(); }
    int  trackPan[kMaxTracks] = { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 };  // -1 = automatic, else 0..255 (128 = centre)
    // (Production Workflow item 9) the Paula channel a track plays on: -1 its place's (tracks 1 + 5 channel 0, 2 + 6 channel 1 ... 9 + 13
    // channel 4 ...), else 0 .. 7. The channel gives its automatic side (channels 0 and 3 of each four left: tracks 1, 4, 5, 8 ... as
    // always) and, under 8CH GRIT, the track it is mixed with. Set only by moving tracks (SongOps applyTrackOrder): a moved track keeps
    // its channel, so it plays exactly as before. A song with any is saved with the REQUIRED chunk TCHN (v43)
    int8_t trackChannel[kMaxTracks] = { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 };
    static constexpr int kPaulaChannels = 8;
    static int placeChannel (int t) { return (t / 8) * 4 + t % 4; }
    int  channelOf (int t) const { return t >= 0 && t < kMaxTracks && trackChannel[t] >= 0 ? trackChannel[t] : placeChannel (t); }
    int  autoSide (int t) const { const int c = channelOf (t) % 4; return c == 0 || c == 3 ? 0 : 1; }   // 0 left, 1 right
    bool usesTrackChannels() const { for (auto c : trackChannel) if (c >= 0) return true; return false; }
    std::vector<Block> blocks;
    std::vector<int> sequence;         // block indices
    std::vector<SongSection> sections; // sorted by pos, at most one per position
    MixerSettings mixer;               // flat by default: plays exactly as without a mixer
    CvSource cvSources[kCvSources];    // CV SOURCES (all off by default)
    float cvFullScale = 10.0f;         // the volts at full scale for the CV SOURCES (ES-9: 10)
    int   cvDelayMs = 0;               // CV DELAY: -100..+100 ms. Positive: the voltages later; negative: the music (outputs 1-2) later
    bool    drumLabGroove = false;     // (PW.13, owner 30 Dec 2026) FOLLOW SONG GROOVE: every step inside a DRUM LAB is as late as a note on that line would be. Off: straight, as before
    uint8_t grooveKind = 0;            // GROOVE: a GrooveKind (0 = off): some lines' notes a little late, as it plays
    int   grooveAmount = 50;           // 0..100 %
    std::array<Instrument, kMaxInstruments> instruments;
    ChordTable chords;                 // 0xy on a CHORD instrument's note plays slot xy; saved in the song
    std::array<BankTable, kBankSlots> tableBank;   // (Test Build 4, PF-027) the TABLE BANK, &01-&FF (a song with any: v40)
    bool bankUsed() const { for (const auto& b : tableBank) if (b.present()) return true; return false; }
    // (Test Build 4) what needs song format v40 (BETA_3_1_TB4_PLAN.md s3.1): the bank, the & command anywhere (cells, an
    // instrument's or a bank's TABLE rows) or a bypassed AUTOMATION lane. Every other song is saved as it was (v37-v39).
    bool usesBankCommand() const
    {
        for (const auto& b : blocks) for (const auto& r : b.rows) for (const auto& c : r) if (c.cmd == kCmdBank || c.cmd2 == kCmdBank) return true;
        auto rowsUse = [] (const InstrumentTable& t) { for (const auto& r : t.rows) if (r.cmd == kCmdBank || r.cmd2 == kCmdBank) return true; return false; };
        for (const auto& in : instruments) if (rowsUse (in.table)) return true;
        for (const auto& bt : tableBank) if (rowsUse (bt.table)) return true;
        return false;
    }
    bool hasBypassedLane() const { for (const auto& b : blocks) for (const auto& l : b.lanes) if (l.bypass) return true; return false; }
    bool needsV40() const { return bankUsed() || usesBankCommand() || hasBypassedLane(); }
    // (Test Build 6, D1) NEW TABLE COMMANDS: the song's tables also run tableCommandIsNew's commands. A new song has it on; a
    // song from before v41 has it on only when none of its tables holds one (none can sound different) - else it opens off and
    // plays as before until its owner turns it on (the TABLE page, undoable). Written (v41, D2) only by a song that has it on
    // and uses one: every other song is saved as before.
    bool tableCommands2 = true;
    // (NEW-062 Option B, CP13 review priority 2) AUTOMATION LANE TIMING. Corrected (false): a lane is read at the tick being heard - a new
    // song. Legacy (true): as every build before played them - a tick early, held through each line's last tick; a song from before that
    // has lanes opens legacy and plays as it did until its owner corrects it (right-click SONG, undoable). Written (REQUIRED chunk ATIM,
    // v43) only by a corrected song that has lanes: every other song is saved as before
    bool automationLegacy = false;
    // (NEW-102, NEW-103; owner, 29 Dec 2026) NOTE TIMING. Corrected (false): a late note (Mxx 01-7F, GROOVE) isn't lost to an early one (M81-FF) on the
    // next line, and a delayed note (EDx) takes its own Cxx. Legacy (true): as every build before played them. A song from before that holds such
    // notes opens legacy and plays as it did until its owner corrects it (right-click SONG, undoable). Written (REQUIRED chunk NTIM, v43) only
    // by a corrected song that holds such notes: every other song is saved as before
    bool noteTimingLegacy = false;
    // (NEW-105, 30 Dec 2026) a note that GROOVE or Mxx makes late lost its Cxx: it played at full. Corrected (false): at the level written, and the sound before it keeps its own. A saved song that has such
    // notes and doesn't say it is corrected plays as it always did (true), until its owner corrects it
    bool lateLevelLegacy = false;
    // (PB-008; ChatGPT's review of 30 Dec 2026) ANTI-CLICK: a sound that is cut fades out over a moment instead. CLEAN only. Off in every saved song until its owner turns it on, saved with it (PLAY): 0 off, else how many ms a sound has
    // under the note that takes its track: 1 or 2. New songs: kAntiClickInNewSongs
    uint8_t antiClick = 0;
    // (NEW-065) 8CH GRIT: a track nothing can be heard of (its fader or its group shut, no send open) isn't on its Paula channel, as a MUTEd one never was. Off in every song saved before it: as every build before. On in new songs (Jamie, 30 Dec 2026)
    bool gritShut = false;
    // (PW.15, 30 Dec 2026) NOTE RELEASE: a new note on a track lets the one before it into its instrument's own amp release (MONO: it gives way over 5 ms) instead of cutting it dead, as the keys always
    // have. Off in every song saved before it, which plays as it did until its owner turns it on; on in new songs. Saved with it (RELS)
    bool noteRelease = false;
    bool usesNoteRelease() const { if (noteRelease) for (const auto& in : instruments) if (in.hasData() && ! in.isPlugin() && (in.volEnv.on || in.mono)) return true; return false; }   // (an earlier build would play it another way)
    // can a track be shut at all as the song is (its fader, a group, automation or a knob that moves one)? When in doubt, yes. If none can, earlier builds play it the very same
    bool gritCanMatter() const;
    bool usesPlayChoices() const { return antiClick != 0 || (gritShut && gritCanMatter()); }   // (an earlier build would play it another way)
    int  antiClickOf (int i) const { const int own = i >= 0 && i < (int) instruments.size() ? (int) instruments[(size_t) i].antiClick : 0; return own == 0 ? (int) antiClick : std::min (own - 1, 2); }   // (ms; 0 off)
    int  antiClickMost() const { int m = antiClick; for (const auto& in : instruments) m = std::max (m, std::min ((int) in.antiClick - 1, 2)); return m; }
    bool usesInstrumentAntiClick() const { for (const auto& in : instruments) if (in.antiClick != 0) return true; return false; }   // (an earlier build would play it another way)
    void newSongChoices();   // a new song's: called where one is made, never for one that is opened
    bool usesLateLevel() const;
    bool usesNoteTiming() const
    {
        const uint8_t M = cmdLetter ('M');
        for (const auto& b : blocks)
            for (int t = 0; t < numTracks; ++t)
                for (int l = 0; l < b.lines; ++l)
                {
                    const Cell& c = b.at (l, t); uint8_t p = 0;
                    if (c.note == 0 || c.note > kNoteMax) continue;
                    const bool ed = (c.cmd == 0xE && (c.param >> 4) == 0xD && (c.param & 15) > 0) || (c.cmd2 == 0xE && (c.param2 >> 4) == 0xD && (c.param2 & 15) > 0);
                    if (ed && c.has (0xC, p)) return true;
                    // (the line before an early note: the block's, or a line loop's last - any line may be that one)
                    if (! c.has (M, p) || p <= 0x80) continue;
                    if (grooveKind != 0) return true;
                    for (int k = 0; k < b.lines; ++k) if (uint8_t q = 0; b.at (k, t).note > 0 && b.at (k, t).note <= kNoteMax && b.at (k, t).has (M, q) && q > 0 && q < 0x80 && (k == l - 1 || k > l)) return true;
                }
        return false;
    }
    bool usesLanes() const { for (const auto& b : blocks) if (! b.lanes.empty()) return true; return false; }
    bool usesNewTableCommands() const
    {
        auto rowsUse = [] (const InstrumentTable& t)
        { for (const auto& r : t.rows) if (tableCommandIsNew (r.cmd, r.param) || tableCommandIsNew (r.cmd2, r.param2)) return true; return false; };
        for (const auto& in : instruments) if (rowsUse (in.table)) return true;
        for (const auto& bt : tableBank) if (rowsUse (bt.table)) return true;
        return false;
    }
    // (Test Build 6, D1 / D2 / D7) v41: NEW TABLE COMMANDS on in a song whose tables use them, a modulator using the ModEngine
    // extension (ENV, MSEG, or an LFO / STEPPER setting moved from "as before"), or a TREMOLO with its GATE on
    bool usesTremoloGate() const
    {
        if (! mixer.gateOn) return false;
        for (int i = 0; i < kTotalSlots; ++i) if (tremoloGateOn (mixer.slot (i))) return true;
        return false;
    }
    // (Mac feedback MF-001) a MORPH FILTER playing an LFO SHAPE other than SINE (the song has switched them on): v42 (the switches byte's
    // bit 4) - every earlier build, Test Build 6 included, refuses the file rather than playing its MORPHs with SINE
    bool usesMorphShape() const
    {
        if (! mixer.morphShapeOn) return false;
        for (int i = 0; i < kTotalSlots; ++i) if (morphShapeSet (mixer.slot (i))) return true;
        return false;
    }
    // (D8) a MACRO of modulator 17-32 turned by a track's V / J knob or an AUTOMATION lane: an earlier build would read the
    // target as unknown and forget it, so such a song is v41 too
    bool usesModMacroBeyondLegacy() const
    {
        auto beyond = [] (int t) { return t >= kModMacroBase + kModsLegacy && t < kModMacroBase + kMods; };
        for (const auto& tr : mixer.trackAuto) for (const auto& t : tr) if (beyond (t.target)) return true;
        for (const auto& b : blocks) for (const auto& l : b.lanes) if (beyond (l.target)) return true;
        return false;
    }
    // (WP7 / D3) does anything move a control of an effect SMOOTH FX MOVES changes (fxSmoothsMoves: FILTER, AUTO-FILTER, MORPH) -
    // a modulator's route, an instrument MACRO, a track's V / J knob or an AUTOMATION lane: only such a song can sound different
    bool movesSmoothedFx() const
    {
        auto fx = [this] (int t) { return t >= 0 && t < kTotalSlots && fxSmoothsMoves (mixer.slot (t).type); };
        for (const auto& m : mixer.mods.mod) if (m.on()) for (const auto& r : m.route) if (r.valid() && fx (r.target)) return true;
        for (const auto& in : mixer.instMacro) for (const auto& im : in) for (const auto& r : im.route) if (r.valid() && fx (r.target)) return true;
        for (const auto& tr : mixer.trackAuto) for (const auto& t : tr) if (fx (t.target) && t.param >= 0) return true;
        for (const auto& b : blocks) for (const auto& l : b.lanes) if (fx (l.target) && l.param >= 0) return true;
        return false;
    }
    // (Test Build 6, WP7) a control an effect gained in Test Build 6 (fxFirstNewParam) turned on (fxNewControlActive), or moved by
    // a modulator, a MACRO, a knob or a lane: an earlier build would ignore it (or forget the route), so such a song is v41
    bool usesNewFxControls() const
    {
        static_assert (kFxParams == 12, "fxFirstNewParam's 'none' is kFxParams");
        for (int i = 0; i < kTotalSlots; ++i)
        {
            const auto& sl = mixer.slot (i);
            for (int k = fxFirstNewParam (sl.type); k < kFxParams; ++k) if (fxNewControlActive (sl.type, k, sl.p)) return true;
        }
        auto fresh = [this] (int t, int prm)
        {
            if (t < 0 || t >= kTotalSlots) return false;
            const auto type = mixer.slot (t).type;
            return prm >= fxFirstNewParam (type) && prm < (int) fxParams (type).size();
        };
        for (const auto& m : mixer.mods.mod) if (m.on()) for (const auto& r : m.route) if (r.valid() && fresh (r.target, r.param)) return true;
        for (const auto& in : mixer.instMacro) for (const auto& im : in) for (const auto& r : im.route) if (r.valid() && fresh (r.target, r.param)) return true;
        for (const auto& tr : mixer.trackAuto) for (const auto& t : tr) if (fresh (t.target, t.param)) return true;
        for (const auto& b : blocks) for (const auto& l : b.lanes) if (fresh (l.target, l.param)) return true;
        return false;
    }
    bool needsV41() const { return (tableCommands2 && usesNewTableCommands()) || mixer.mods.usesV41() || usesTremoloGate() || usesModMacroBeyondLegacy()
                                   || (mixer.fxSmooth && movesSmoothedFx()) || usesNewFxControls(); }
    bool needsV42() const { return usesMorphShape(); }   // (Mac feedback MF-001)
    // (Production Workflow item 30) v43: an instrument remembers where its sample came from - written only by such a song
    // (item 24) a muted note anywhere in the song (the REQUIRED NMUT chunk; v43)
    // (PF-007) the pattern's fades and the kept ProTracker marks: how many of each
    std::pair<int, int> fades() const
    {
        std::pair<int, int> n { 0, 0 };
        for (const auto& b : blocks) for (int l = 0; l < b.lines; ++l) for (int t = 0; t < kMaxTracks; ++t) { const auto& c = b.at (l, t); n.first += isFadeCommand (c.cmd, c.param) + isFadeCommand (c.cmd2, c.param2); n.second += (c.cmd == kCmdPtLegacy) + (c.cmd2 == kCmdPtLegacy); }
        return n;
    }
    int reverbThrows() const { int n = 0; for (const auto& b : blocks) for (int l = 0; l < b.lines; ++l) for (int t = 0; t < kMaxTracks; ++t) { const auto& c = b.at (l, t); n += (c.cmd == kCmdVerb) + (c.cmd2 == kCmdVerb); } return n; }   // (PF-013)
    // what a module or a song from before fades holds as E3x / EFx never was a fade: kept, and silent
    void keepProTrackerFades()
    {
        for (auto& b : blocks) for (auto& r : b.rows) for (auto& c : r) { if (isFadeCommand (c.cmd, c.param)) c.cmd = kCmdPtLegacy; if (isFadeCommand (c.cmd2, c.param2)) c.cmd2 = kCmdPtLegacy; }
    }
    int mutedNotes() const { int n = 0; for (const auto& b : blocks) for (int l = 0; l < b.lines; ++l) for (int t = 0; t < kMaxTracks; ++t) n += b.at (l, t).muted(); return n; }
    bool usesMutedNotes() const { for (const auto& b : blocks) for (int l = 0; l < b.lines; ++l) for (int t = 0; t < kMaxTracks; ++t) if (b.at (l, t).muted()) return true; return false; }
    // (MOD-V4 C) a lane on a hosted plug-in's parameter that knows its ID (the optional LPID chunk; v43)
    bool usesLaneParamIds() const { for (const auto& b : blocks) for (const auto& l : b.lanes) if (! l.paramId.empty()) return true; return false; }
    bool usesLayers() const { for (const auto& in : instruments) if (in.layers != nullptr && in.hasData()) return true; return false; }   // (PW.20, BLYR: an earlier build would play it without them)
    bool usesBreakLab() const { for (const auto& in : instruments) if (in.lab != nullptr && in.hasData()) return true; return false; }   // (BLAB)
    // (PW.21: ENV START, OSC PHASE: an earlier build would play it another way) instrument i's are set, or something saved in the song can set them: an AUTOMATION lane, a track's V / J, its own L Q H W
    bool setsSynthStart (int i) const
    {
        const auto& in = instruments[(size_t) i]; if (synthstart::whereFor (in.pluginKey.c_str()) == nullptr) return false; if (synthstart::used (in.pluginKey, in.pluginState)) return true;
        auto its = [&] (int target, int param) { return target == kAutoInstrumentBase + i && synthstart::isSwitch (in.pluginKey, param); };
        for (const auto& k : in.knobs) if (its (k.target, k.param)) return true;
        for (const auto& tr : mixer.trackAuto) for (const auto& k : tr) if (its (k.target, k.param)) return true;
        for (const auto& b : blocks) for (const auto& l : b.lanes) if (its (l.target, l.param)) return true;
        return false;
    }
    bool usesSynthStart() const { for (int i = 0; i < kMaxInstruments; ++i) if (setsSynthStart (i)) return true; return false; }
    bool needsV43() const { for (const auto& in : instruments) if (! in.sourcePath.empty()) return true; return ! fxIdsLegacy() || usesDrumLab() || antiClick != 0 || usesInstrumentAntiClick() || usesLayers() || usesSynthStart() || usesBreakLab() || gritShut || noteRelease || (! lateLevelLegacy && usesLateLevel()) || fades().first > 0 || reverbThrows() > 0 || mixer.routingUsed() || mixer.usesNewInserts() || usesModLinkTargets() || usesTrackChannels() || usesAsRecorded() || (! noteTimingLegacy && usesNoteTiming()) || (! automationLegacy && usesLanes()) || mixer.usesGroupEq() || mixer.usesBusEq() || mixer.returnsRouted() || usesEqAB() || usesGroupStripTargets() || usesDuckGroupsData() || usesMonoInstruments() || usesInstrumentOut() || usesModNotesByInstrument() || usesInstrumentBanks() || usesMixerBank() || usesChannelBanks() || usesHostDials() || usesLaneParamIds() || usesMutedNotes(); }
    // (item 40) an EQ (an instrument's, a track's, a group's, a return's, the master's) using BYPASS or A / B: EQAB
    bool usesEqAB() const
    {
        for (const auto& in : instruments) if (in.eq.abUsed()) return true;
        for (const auto& c : mixer.ch) if (c.eq.abUsed()) return true;
        for (const auto& g : mixer.group) if (g.eq.abUsed()) return true;
        for (const auto& r : mixer.ret) if (r.eq.abUsed()) return true;
        return mixer.master.eq.abUsed();
    }
    bool usesAsRecorded() const { for (const auto& in : instruments) if (in.asRecorded) return true; return false; }   // (PW08: IREC)
    bool usesDrumLabPw12() const;
    bool usesDrumLabPw13() const;                        // (rolls PW.12 can't read)   // (... with something PW.11's lab hasn't: DrumLab.cpp)
    bool usesDrumLab() const { for (const auto& in : instruments) if (in.isDrumLab()) return true; return false; }   // (item 34: DLAB)
    bool usesMonoInstruments() const { for (const auto& in : instruments) if (in.mono) return true; return false; }   // (item 28: IMNO)
    bool usesModNotesByInstrument() const { for (const auto& m : mixer.mods.mod) if (m.on() && m.x.notesInstr >= 0) return true; return false; }   // (item 32: MNIN)
    bool usesInstrumentBanks() const { for (const auto& in : instruments) if (in.bank) return true; return false; }   // (MOD-V4: IBNK)
    bool usesHostDials() const
    {
        for (const auto& in : instruments) for (const auto& d : in.dials) if (d.used()) return true;
        for (int i = 0; i < kTotalSlots; ++i) for (const auto& d : mixer.slot (i).dials) if (d.used()) return true;
        return false;
    }
    bool usesChannelBanks() const { return mixer.usesChanBanks(); }                                                   // (PW.6: MCBK)
    bool usesMixerBank() const { return (bool) mixer.bank; }                                                          // (MOD-V4: MBNK)
    bool usesInstrumentOut() const { for (const auto& in : instruments) if (std::lround (in.outDb * 100.0f) != 0) return true; return false; }   // (item 29: IOUT, as written)
    // (Production Workflow D8) modulators moving each other, or a V / J knob or AUTOMATION lane on a modulator's control: the REQUIRED
    // chunk MODM (v43) - an earlier build refuses such a song rather than play it without them
    bool usesModLinkTargets() const
    {
        if (mixer.mods.usesModLinks()) return true;
        for (const auto& tr : mixer.trackAuto) for (const auto& t : tr) if (isModModTarget (t.target)) return true;
        for (const auto& b : blocks) for (const auto& l : b.lanes) if (isModModTarget (l.target)) return true;
        return false;
    }
    // (CP16 review s7) an automation lane or a modulator's route on a group's strip (VOLUME, SENDS, BALANCE): the REQUIRED chunk GSTR (v43)
    bool usesGroupStripTargets() const
    {
        for (const auto& md : mixer.mods.mod) for (const auto& r : md.route) if (r.valid() && isGroupStripTarget (r.target)) return true;
        for (const auto& b : blocks) for (const auto& l : b.lanes) if (isGroupStripTarget (l.target)) return true;
        return false;
    }
    // the group sends an automation lane (any block, bypassed or not) or a modulator's route can move (bit g * kReturns + r): edges of the
    // routing graph even while they are at zero - what every routing edit is checked against, so moving one never closes a circle
    uint32_t movedGroupSends() const
    {
        uint32_t bits = laneMovedGroupSends();
        for (const auto& md : mixer.mods.mod)   // (CP17 review s3: every modulator, on or off - switching one on never closes a circle)
            for (const auto& r : md.route) if (r.valid() && isGroupSendTarget (r.target, r.param)) bits |= 1u << ((r.target - kModGroupStripBase) * kReturns + r.param - 1);
        return bits;
    }
    // (CP18 review s2) the TRACK sends an automation lane or a modulator's route (on or off) can move (bit t * kReturns + r): routes of the
    // duck's rule 1 even at zero (DuckRules.h) - a trigger's send into a return that goes into a ducked group, say
    uint32_t movedTrackSends() const
    {
        uint32_t bits = laneMovedTrackSends();
        for (const auto& md : mixer.mods.mod)
            for (const auto& r : md.route) if (r.valid() && r.target >= kModStripBase && r.target < kModStripBase + kMixTracks && (r.param == 1 || r.param == 2)) bits |= 1u << ((r.target - kModStripBase) * kReturns + r.param - 1);
        return bits;
    }
    uint32_t laneMovedTrackSends() const   // (the automation lanes' part)
    {
        uint32_t bits = 0;
        for (const auto& b : blocks)
            for (const auto& l : b.lanes) if (l.target >= kModStripBase && l.target < kModStripBase + kMixTracks && (l.param == 1 || l.param == 2)) bits |= 1u << ((l.target - kModStripBase) * kReturns + l.param - 1);
        return bits;
    }
    // (CP18 review s3, D1 / D2 = A) DKGR (REQUIRED): groups that dip, or a song with a track duck that lines up - an earlier build would leave
    // the groups still or play the dip early. A legacy song (LINE UP off) with track ducks only, or a song without any duck, needs none
    bool trackDuckSet() const { return mixer.duck.from != 0 || mixer.duck.to != 0; }
    bool usesDuckGroupsData() const { return mixer.duck.toGroups != 0 || (mixer.duck.aligned && trackDuckSet()); }
    uint32_t laneMovedGroupSends() const   // (the automation lanes' part)
    {
        uint32_t bits = 0;
        for (const auto& b : blocks) for (const auto& l : b.lanes) if (isGroupSendTarget (l.target, l.param)) bits |= 1u << ((l.target - kModGroupStripBase) * kReturns + l.param - 1);
        return bits;
    }
    bool fxIdsLegacy() const;   // (mixer stage 1: prv::fxid::legacyOnly - every effect's id the legacy one, so no FXID chunk is needed)
    // a table by voice source (0-62 an instrument's, kTableSourceBank + n bank slot n), or nullptr
    const InstrumentTable* tableAt (int src) const
    {
        if (src >= 0 && src < kMaxInstruments) return &instruments[(size_t) src].table;
        if (src >= kTableSourceBank && src < kTableSourceBank + kBankSlots) return &tableBank[(size_t) (src - kTableSourceBank)].table;
        return nullptr;
    }
    bool chordsLegacy = false;         // (a v0.11 song: 0xy = two intervals, x and y semitones up)
    bool chordsSaved = true;           // (loading: false when the file had no chord table - it gets the global set)
    bool incompleteFile = false;       // (NEW-020, loading only, never saved) the file ended before its packed data did: cut off,
                                       // or still being copied / synced. What could be read is there; the file must not be saved over.
    std::string loadNote;              // (v43, loading only, never saved) optional data the file held that couldn't be read (said when it opens)

    Song() { reset(); }

    void reset()
    {
        name = "UNTITLED";
        numTracks = 8; tempo = 125; speed = 6; ledFilterAtStart = false;
        for (auto& p : trackPan) p = -1;
        for (auto& c : trackChannel) c = -1;
        for (auto& n : trackNames) n.clear();
        notes.clear();
        blocks.assign (1, Block{});
        sequence.assign (1, 0);
        sections.clear();
        mixer = MixerSettings {};
        mixer.duck.aligned = true;   // (CP18 review s3, owner decision D2 = A: a new song's duck lines up with the trigger as heard)
        for (auto& c : cvSources) c = CvSource {};
        cvFullScale = 10.0f;
        cvDelayMs = 0;
        grooveKind = 0; grooveAmount = 50; drumLabGroove = false;
        for (auto& i : instruments) i.clear();
        chords = defaultChordTable();
        for (auto& b : tableBank) b = BankTable {};
        tableCommands2 = true;
        noteTimingLegacy = false; lateLevelLegacy = false; antiClick = 0; gritShut = false; noteRelease = false;
        automationLegacy = false;   // (NEW-062: a new song's lanes at the heard tick)
        chordsLegacy = false;
        chordsSaved = true;
        incompleteFile = false;
        loadNote.clear();
    }

    int safeBlock (int b) const { return std::clamp (b, 0, (int) blocks.size() - 1); }
};

// ---- Pitch helpers -------------------------------------------------------
// Period of C-1 (finetune 0) is 856, the classic Amiga value. Notes are
// spaced on an equal-tempered grid; finetune is in 1/8 semitone steps.
inline double periodFor (int note, int finetune)
{
    const double semis = (double) (note - 13) + finetune / 8.0;
    return 856.0 * std::pow (2.0, -semis / 12.0);
}

inline int periodForInt (int note, int finetune)
{
    return (int) std::lround (periodFor (note, finetune));
}

inline int noteForPeriod (int period)
{
    if (period <= 0) return 0;
    int best = 0; double bestDiff = 1e9;
    for (int n = 1; n <= kNoteMax; ++n)
    {
        const double d = std::abs (periodFor (n, 0) - period);
        if (d < bestDiff) { bestDiff = d; best = n; }
    }
    return best;
}

inline std::string noteName (uint8_t note)
{
    note = pitchOf (note);   // (item 24: a muted note shows its pitch - the pattern draws it dimmed and struck through)
    if (note == kNoteNone) return "---";
    if (note == kNoteOff)  return "OFF";
    static const char* names[] = { "C-", "C#", "D-", "D#", "E-", "F-", "F#", "G-", "G#", "A-", "A#", "B-" };
    const int n = note - 1;
    return std::string (names[n % 12]) + std::to_string (n / 12);
}

} // namespace prv
