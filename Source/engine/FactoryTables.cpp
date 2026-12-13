// Paula's Revenge - (Test Build 6, WP9) the factory TABLE library (see FactoryTables.h)
#include "FactoryTables.h"
#include <algorithm>

namespace prv
{
namespace
{
constexpr int N = kTableNoNote, V = kTableNoVol;
constexpr uint8_t L (char c) { return cmdLetter (c); }

// a row: NOTE (semitones, N empty), VOL (00-40, V empty), FX 1, FX 2
struct R { int note = N, vol = V; uint8_t c = 0, p = 0, c2 = 0, p2 = 0; };
inline R nt (int note, int vol = V) { return { note, vol }; }
inline R vo (int vol) { return { N, vol }; }
inline R fx (uint8_t c, uint8_t p, int vol = V, int note = N) { return { note, vol, c, p }; }
inline R fx2 (uint8_t c, uint8_t p, uint8_t c2, uint8_t p2, int vol = V, int note = N) { return { note, vol, c, p, c2, p2 }; }
inline R hop (int to = 0, int times = 0) { return { N, V, kCmdHop, (uint8_t) ((times << 4) | to) }; }
inline R e9 (int vol = V, int note = N) { return { note, vol, 0xE, 0x90 }; }   // the note again, on this row

// a glide (G) from the pitch now to `to` over `ticks`, as rows: a row's glide runs only while that row lasts, so one G row a
// table SPEED long each, every one aiming at the same note with the ticks still to go (the step works itself out again each
// row from where the pitch is). `speed`: the table's SPEED (ticks a row)
inline void glideTo (std::vector<R>& rows, int to, int ticks, int speed, int firstVol = V)
{
    for (int left = ticks; left > 0 && rows.size() < (size_t) kTableRows; left -= std::max (1, speed))
        rows.push_back (fx (L ('G'), (uint8_t) std::min (255, left), rows.size() == 1 ? firstVol : V, to));
}
// the table SPEED that fits a glide of `ticks` into at most `maxRows` G rows
inline int glideSpeed (int ticks, int maxRows = 14) { return std::max (1, (ticks + maxRows - 1) / maxRows); }

struct Lib
{
    std::vector<TableFactoryPreset> v;
    void add (const std::string& name, const char* cat, const std::string& desc, const char* suits, int speed, std::vector<R> rows)
    {
        // a loop's HOP goes in the last row's free FX column (not a row of its own): a HOP-only row would take a tick of its
        // own and stop the lane (the 0 / 4 / 7 / A / G commands run only while their row lasts) every time round. Test Build
        // 4's tables are kept exactly as they were
        static const char* const tb4[] = { "MINOR ARP", "MAJOR ARP", "OCTAVE TRILL", "POWER CHORD ARP", "FLAM", "RATCHET x4", "BUZZ ROLL", "STUTTER x3, THEN ON",
                                           "808 ZAP (PITCH DROP)", "FILTER PLUCK", "PAN SWEEP", "GATE (ON, OFF)", "FADE OUT (A LINE A ROW)", "OCTAVE BOUNCE (A LINE A ROW)" };
        bool legacy = false;
        for (const char* n : tb4) legacy |= name == n;
        if (! legacy && rows.size() >= 2)
        {
            auto& h = rows.back();
            auto& prev = rows[rows.size() - 2];
            const bool hopOnly = h.c == kCmdHop && h.c2 == 0 && h.p2 == 0 && h.note == N && h.vol == V;
            if (hopOnly && (h.p & 15) <= (int) rows.size() - 2)
            {
                if (prev.c2 == 0 && prev.p2 == 0) { prev.c2 = kCmdHop; prev.p2 = h.p; rows.pop_back(); }
                else if (prev.c == 0 && prev.p == 0) { prev.c = kCmdHop; prev.p = h.p; rows.pop_back(); }
            }
        }
        TableFactoryPreset t;
        t.name = name; t.category = cat; t.description = desc; t.suits = suits;
        t.table.on = true; t.table.speed = speed;
        for (size_t i = 0; i < rows.size() && i < (size_t) kTableRows; ++i)
        {
            auto& r = t.table.rows[i];
            r.note = rows[i].note; r.vol = rows[i].vol; r.cmd = rows[i].c; r.param = rows[i].p; r.cmd2 = rows[i].c2; r.param2 = rows[i].p2;
        }
        v.push_back (std::move (t));
    }
};

const char* const kCats[] = { "ARPEGGIO", "CHORD SHIMMER", "PITCH", "VIBRATO", "TREMOLO + GATE", "VOLUME", "RETRIGGER", "AMEN EDITS",
                              "APACHE EDITS", "BREAK TRICKS", "GHOST NOTES", "RANDOM", "DUB", "REESE + MACRO", "GARAGE", "TRACKER CLASSIC",
                              "FILTER", "DRUM DESIGN" };

// ------------------------------------------------------------------------------------------------ ARPEGGIO (rows of notes)
void arpeggios (Lib& lib)
{
    // the factory tables Test Build 4 shipped, as they were
    lib.add ("MINOR ARP", "ARPEGGIO", "Root, minor third, fifth, round again - two ticks each", "LEAD, STAB, PAD", 2, { nt (0), nt (3), nt (7), hop() });
    lib.add ("MAJOR ARP", "ARPEGGIO", "Root, major third, fifth, round again - two ticks each", "LEAD, STAB, PAD", 2, { nt (0), nt (4), nt (7), hop() });
    lib.add ("OCTAVE TRILL", "ARPEGGIO", "The note and its octave in turn, three ticks each", "BASS, LEAD", 3, { nt (0), nt (12), hop() });
    lib.add ("POWER CHORD ARP", "ARPEGGIO", "Root, fifth, octave every tick: a buzzing power chord", "LEAD, GUITAR", 1, { nt (0), nt (7), nt (12), hop() });
    struct Chord { const char* name; std::vector<int> iv; const char* suits; };
    const Chord chords[] = {
        { "MAJOR", { 0, 4, 7 }, "LEAD, STAB" }, { "MINOR", { 0, 3, 7 }, "LEAD, STAB" }, { "SUS2", { 0, 2, 7 }, "PAD, STAB" },
        { "SUS4", { 0, 5, 7 }, "PAD, STAB" }, { "MAJ7", { 0, 4, 7, 11 }, "PAD, KEYS" }, { "MIN7", { 0, 3, 7, 10 }, "PAD, KEYS, STAB" },
        { "DOM7", { 0, 4, 7, 10 }, "KEYS, STAB" }, { "MIN9", { 0, 3, 7, 10, 14 }, "PAD, KEYS" }, { "MAJ9", { 0, 4, 7, 11, 14 }, "PAD, KEYS" },
        { "ADD9", { 0, 4, 7, 14 }, "PAD, PLUCK" }, { "MIN11", { 0, 3, 7, 10, 14, 17 }, "PAD, KEYS" }, { "DIM", { 0, 3, 6 }, "STAB, FX" },
        { "AUG", { 0, 4, 8 }, "STAB, FX" }, { "MIN7 FLAT5", { 0, 3, 6, 10 }, "KEYS, PAD" }, { "MIN6", { 0, 3, 7, 9 }, "KEYS, PAD" },
        { "MAJ6", { 0, 4, 7, 9 }, "KEYS, PAD" } };
    for (const auto& c : chords)
    {
        const auto& iv = c.iv;
        std::vector<R> up, down, upDown, octUp;
        for (int s : iv) up.push_back (nt (s));
        for (auto it = iv.rbegin(); it != iv.rend(); ++it) down.push_back (nt (*it));
        for (int s : iv) upDown.push_back (nt (s));
        for (int i = (int) iv.size() - 2; i > 0; --i) upDown.push_back (nt (iv[(size_t) i]));
        for (int s : iv) octUp.push_back (nt (s));
        for (int s : iv) if (octUp.size() < 15) octUp.push_back (nt (s + 12));
        up.push_back (hop()); down.push_back (hop()); upDown.push_back (hop()); octUp.push_back (hop());
        const std::string n (c.name);
        if (n != "MAJOR" && n != "MINOR")   // (MAJOR ARP and MINOR ARP, above, are these)
            lib.add (n + " ARP UP", "ARPEGGIO", n + " chord climbing, two ticks a note, round again", c.suits, 2, up);
        lib.add (n + " ARP DOWN", "ARPEGGIO", n + " chord falling from the top, two ticks a note", c.suits, 2, down);
        lib.add (n + " ARP UP-DOWN", "ARPEGGIO", n + " chord up and back down without repeating the ends", c.suits, 2, upDown);
        lib.add (n + " ARP 2 OCT", "ARPEGGIO", n + " chord up through two octaves, a tick a note", c.suits, 1, octUp);
    }
}

// ------------------------------------------------------------------------------------------------ CHORD SHIMMER (0xy lane)
void shimmer (Lib& lib)
{
    struct S { const char* name; uint8_t xy; const char* what; };
    const S list[] = {
        { "SHIMMER MAJOR", 0x47, "a major chord" }, { "SHIMMER MINOR", 0x37, "a minor chord" }, { "SHIMMER SUS2", 0x27, "a sus2 chord" },
        { "SHIMMER SUS4", 0x57, "a sus4 chord" }, { "SHIMMER POWER", 0x7C, "root, fifth and octave" }, { "SHIMMER OCTAVES", 0xC0, "root and octave" },
        { "SHIMMER MAJ 1ST INV", 0x38, "a major chord, first inversion" }, { "SHIMMER MAJ 2ND INV", 0x59, "a major chord, second inversion" },
        { "SHIMMER MIN 1ST INV", 0x49, "a minor chord, first inversion" }, { "SHIMMER MIN 2ND INV", 0x58, "a minor chord, second inversion" },
        { "SHIMMER DIM", 0x36, "a diminished chord" }, { "SHIMMER AUG", 0x48, "an augmented chord" }, { "SHIMMER MIN9 SHELL", 0x3E, "root, minor third, ninth" },
        { "SHIMMER MAJ9 SHELL", 0x4E, "root, major third, ninth" }, { "SHIMMER DOM7 SHELL", 0x4A, "root, third, flat seventh" },
        { "SHIMMER MIN7 SHELL", 0x3A, "root, minor third, flat seventh" }, { "SHIMMER MAJ7 SHELL", 0x4B, "root, third, major seventh" },
        { "SHIMMER QUARTAL", 0x5A, "stacked fourths" }, { "SHIMMER FIFTH", 0x70, "root and fifth" }, { "SHIMMER MIN 10TH", 0x7F, "root, fifth, minor tenth" } };
    for (const auto& s : list)
        lib.add (s.name, "CHORD SHIMMER", std::string ("The 0 lane plays ") + s.what + " a tick a note while the row lasts (the chip-music chord)",
                 "LEAD, CHIP, STAB", 1, { fx (0x0, s.xy), hop() });
}

// ------------------------------------------------------------------------------------------------ PITCH
void pitch (Lib& lib)
{
    lib.add ("808 ZAP (PITCH DROP)", "PITCH", "An octave down to the note in six ticks: the zap on an 808 or a laser", "BASS, KICK, FX", 1,
             { nt (12), nt (7), nt (4), nt (2), nt (1), nt (0) });
    struct D { const char* name; int from; int rows; const char* desc; };
    const D drops[] = { { "ZAP SHORT", 7, 4, "A fifth down to the note in four ticks: a short click of pitch" },
                        { "ZAP DEEP", 24, 12, "Two octaves down to the note over twelve ticks: a long laser" },
                        { "ZAP FAST OCTAVE", 12, 3, "An octave down in three ticks: the attack of a punchy bass" },
                        { "ZAP TONE", 2, 3, "A tone down into the note: a gentle scoop from above" } };
    for (const auto& d : drops)
    {
        std::vector<R> rows;
        for (int i = 0; i < d.rows; ++i) rows.push_back (nt ((int) std::lround (d.from * (1.0 - (double) i / (d.rows - 1)) * (1.0 - (double) i / (d.rows - 1)))));
        lib.add (d.name, "PITCH", d.desc, "BASS, KICK, FX", 1, rows);
    }
    // glides in with G (NEW TABLE COMMANDS): from an interval to the note over some ticks
    struct G { const char* name; int from; int ticks; const char* desc; };
    const G glides[] = { { "SCOOP UP SEMITONE", -1, 4, "Starts a semitone flat and slides up to the note in four ticks" },
                         { "SCOOP UP TONE", -2, 6, "Starts a tone flat and slides up to the note" },
                         { "BEND IN FROM 4TH", -5, 10, "Starts a fourth below and bends up into the note" },
                         { "BEND IN FROM OCTAVE", -12, 16, "Starts an octave below and rises into the note" },
                         { "SLOW RISE FROM OCTAVE", -12, 48, "An octave below, rising slowly into the note over 48 ticks" },
                         { "FALL IN FROM TONE", 2, 6, "Starts a tone sharp and falls into the note" },
                         { "FALL IN FROM OCTAVE", 12, 16, "Starts an octave above and drops into the note" },
                         { "DIVE IN FROM 2 OCTAVES", 24, 24, "Two octaves above, diving down into the note" } };
    for (const auto& g : glides)
    {
        const int sp = glideSpeed (g.ticks);
        std::vector<R> r { nt (g.from) };
        glideTo (r, 0, g.ticks, sp);
        lib.add (g.name, "PITCH", g.desc, "BASS, LEAD, VOCAL CHOP", sp, r);
    }
    // risers and dives
    {
        std::vector<R> r; for (int i = 0; i <= 12; ++i) r.push_back (nt (i));
        lib.add ("RISER OCTAVE", "PITCH", "Up a semitone every tick for an octave, then holds: a short riser", "LEAD, FX, NOISE", 1, r);
        std::vector<R> r2; for (int i = 0; i < 13; ++i) r2.push_back (nt (2 * i));
        lib.add ("RISER 2 OCTAVES", "PITCH", "Up a tone every tick for two octaves, then holds", "LEAD, FX, NOISE", 1, r2);
        std::vector<R> r3; for (int i = 0; i < 13; ++i) r3.push_back (nt (i));
        lib.add ("RISER SLOW (LINES)", "PITCH", "Up a semitone every line for an octave: a riser over a bar or more", "PAD, FX, NOISE", 0, r3);
    }
    lib.add ("DIVE BOMB SLOW", "PITCH", "The pitch keeps falling a little every tick while the note lasts", "BASS, LEAD, FX", 1, { fx (0x2, 0x04), hop() });
    lib.add ("DIVE BOMB FAST", "PITCH", "The pitch drops fast and keeps dropping", "BASS, FX", 1, { fx (0x2, 0x18), hop() });
    lib.add ("SIREN UP", "PITCH", "The pitch keeps climbing while the note lasts", "LEAD, FX", 1, { fx (0x1, 0x06), hop() });
    lib.add ("SIREN UP-DOWN", "PITCH", "Climbs for eight ticks, falls for eight, round again: a siren", "LEAD, FX", 1,
             { fx (0x1, 0x08), fx (0x1, 0x08), fx (0x1, 0x08), fx (0x1, 0x08), fx (0x1, 0x08), fx (0x1, 0x08), fx (0x1, 0x08), fx (0x1, 0x08),
               fx (0x2, 0x08), fx (0x2, 0x08), fx (0x2, 0x08), fx (0x2, 0x08), fx (0x2, 0x08), fx (0x2, 0x08), fx (0x2, 0x08), fx (0x2, 0x08) });
    lib.add ("OCTAVE DROP ON 4", "PITCH", "Plays the note, then drops an octave on the fourth row and stays", "BASS", 2, { nt (0), nt (0), nt (0), nt (-12) });
    lib.add ("FIFTH DROP ON 4", "PITCH", "Plays the note, then falls a fifth on the fourth row: the garage bass lurch", "BASS", 2, { nt (0), nt (0), nt (0), nt (-7) });
    lib.add ("OCTAVE JUMP ON 4", "PITCH", "Plays the note, then jumps an octave up on the fourth row", "BASS, LEAD", 2, { nt (0), nt (0), nt (0), nt (12) });
    lib.add ("LASER DOWN", "PITCH", "Starts two octaves up and sweeps down fast", "FX, LEAD", 1, { nt (24), fx (0x2, 0x30), fx (0x2, 0x30), fx (0x2, 0x30), fx (0x2, 0x30), fx (0x2, 0x30) });
    lib.add ("LASER UP", "PITCH", "Starts low and sweeps up fast", "FX, LEAD", 1, { nt (-12), fx (0x1, 0x30), fx (0x1, 0x30), fx (0x1, 0x30), fx (0x1, 0x30), fx (0x1, 0x30) });
    lib.add ("TAPE STOP", "PITCH", "Slows to a stop: the pitch falls faster and faster as the level fades", "BREAK, LOOP, ANY SOUND", 2,
             { nt (0), nt (-1, 0x3C), nt (-2, 0x38), nt (-4, 0x32), nt (-7, 0x2A), nt (-11, 0x20), nt (-16, 0x14), nt (-22, 0x08), nt (-30, 0x00) });
    lib.add ("TAPE STOP QUICK", "PITCH", "A short tape stop: two octaves down in eight ticks with the level", "BREAK, LOOP, ANY SOUND", 1,
             { nt (0), nt (-2, 0x3A), nt (-5, 0x32), nt (-9, 0x28), nt (-14, 0x1C), nt (-19, 0x10), nt (-24, 0x04), nt (-24, 0x00) });
    { std::vector<R> r { nt (-24, 0x18) }; glideTo (r, 0, 24, 2, 0x40);
      lib.add ("TAPE START", "PITCH", "From two octaves down up to speed over 24 ticks, as a turntable starting", "BREAK, LOOP, ANY SOUND", 2, r); }
    lib.add ("TRILL SEMITONE", "PITCH", "The note and a semitone up in turn, a tick each: a fast half-step trill", "LEAD, KEYS", 1, { nt (0), nt (1), hop() });
    lib.add ("TRILL TONE", "PITCH", "The note and a tone up in turn, two ticks each", "LEAD, KEYS", 2, { nt (0), nt (2), hop() });
    lib.add ("MORDENT", "PITCH", "A quick flick up a tone and back, then the note holds", "LEAD, KEYS", 1, { nt (0), nt (2), nt (0) });
    lib.add ("GRACE NOTE BELOW", "PITCH", "A semitone below for a tick, then the note", "LEAD, KEYS, BASS", 1, { nt (-1), nt (0) });
    lib.add ("OCTAVE UP AND BACK", "PITCH", "Up an octave for two ticks and back: a yelp", "LEAD, BASS", 1, { nt (0), nt (12), nt (12), nt (0) });
    { std::vector<R> r { nt (-1) }; glideTo (r, 0, 6, 1);
      lib.add ("BLUE NOTE BEND", "PITCH", "Bends up a semitone into the note over six ticks: the blue-note smear", "LEAD, KEYS, GUITAR", 1, r); }
    { std::vector<R> r { nt (0), nt (0) }; glideTo (r, -24, 12, 1);
      lib.add ("DROP TO SUB", "PITCH", "Plays the note, then glides two octaves down over twelve ticks", "BASS, 808", 1, r); }
    lib.add ("PITCH WOBBLE SEMITONE", "PITCH", "The pitch flutters a semitone up and back, every tick", "LEAD, FX", 1, { nt (0), nt (1), nt (0), nt (-1), hop() });
    lib.add ("STEP DOWN FOURTHS", "PITCH", "Falls by fourths, a line each: a descending figure", "LEAD, BASS, PLUCK", 0, { nt (0), nt (-5), nt (-10), nt (-15) });
    lib.add ("STEP UP OCTAVES", "PITCH", "Climbs an octave a line, three times", "LEAD, ARP", 0, { nt (-12), nt (0), nt (12), nt (24) });
    lib.add ("WHOLE-TONE CLIMB", "PITCH", "Up in whole tones, a tick each: a dreamy rise", "LEAD, PAD", 2, { nt (0), nt (2), nt (4), nt (6), nt (8), nt (10), nt (12) });
    lib.add ("PORTA FROM 5TH BELOW", "PITCH", "A fifth below, then a 3xx glide up to the note, two semitones a tick", "LEAD, BASS", 1,
             { nt (-7), fx (0x3, 0x20, V, 0), fx (0x3, 0x20, V, 0), fx (0x3, 0x20, V, 0), fx (0x3, 0x20, V, 0) });
}

// ------------------------------------------------------------------------------------------------ VIBRATO (4xy, E4, 6xy)
void vibrato (Lib& lib)
{
    struct S { int sp; const char* sn; };
    struct D { int d; const char* dn; };
    const S speeds[] = { { 2, "SLOW" }, { 5, "MEDIUM" }, { 9, "FAST" } };
    const D depths[] = { { 2, "LIGHT" }, { 4, "MEDIUM" }, { 8, "DEEP" } };
    for (const auto& s : speeds)
        for (const auto& d : depths)
            lib.add (std::string ("VIBRATO ") + s.sn + " " + d.dn, "VIBRATO",
                     std::string ("A sine vibrato, ") + s.sn + " and " + d.dn + ", from the start of the note (4" + "xy)",
                     "LEAD, PAD, STRINGS", 1, { fx (0x4, (uint8_t) (s.sp << 4 | d.d)), hop() });
    lib.add ("SQUARE TRILL NARROW", "VIBRATO", "A square-wave vibrato: the pitch flips up and down a little", "LEAD, CHIP", 1, { fx2 (0xE, 0x42, 0x4, 0x63), fx2 (0x4, 0x63, kCmdHop, 0x01) });
    lib.add ("SQUARE TRILL WIDE", "VIBRATO", "A square-wave vibrato wide enough to trill", "LEAD, CHIP", 1, { fx2 (0xE, 0x42, 0x4, 0x6C), fx2 (0x4, 0x6C, kCmdHop, 0x01) });
    lib.add ("SQUARE TRILL FAST", "VIBRATO", "A fast square-wave flutter", "LEAD, CHIP", 1, { fx2 (0xE, 0x42, 0x4, 0xC6), fx2 (0x4, 0xC6, kCmdHop, 0x01) });
    lib.add ("RAMP WOBBLE SLOW", "VIBRATO", "A ramp-wave vibrato: a slow saw-shaped wobble", "PAD, BASS", 1, { fx2 (0xE, 0x41, 0x4, 0x36), fx2 (0x4, 0x36, kCmdHop, 0x01) });
    lib.add ("RAMP WOBBLE FAST", "VIBRATO", "A ramp-wave vibrato, fast: a buzzing warble", "LEAD, FX", 1, { fx2 (0xE, 0x41, 0x4, 0xA4), fx2 (0x4, 0xA4, kCmdHop, 0x01) });
    for (int wait : { 4, 8 })
    {
        std::vector<R> r; for (int i = 0; i < wait; ++i) r.push_back (nt (0));
        r.push_back (fx (0x4, 0x54)); r.push_back (hop ((int) r.size() - 1));
        lib.add ("DELAYED VIBRATO " + std::to_string (wait), "VIBRATO", "Holds the note still for " + std::to_string (wait * 2) + " ticks, then a vibrato starts: the singer's way",
                 "LEAD, STRINGS, VOCAL", 2, r);
        std::vector<R> r2; for (int i = 0; i < wait; ++i) r2.push_back (nt (0));
        r2.push_back (fx (0x4, 0x38)); r2.push_back (fx (0x4, 0x3C)); r2.push_back (hop ((int) r2.size() - 1));
        lib.add ("GROWING VIBRATO " + std::to_string (wait), "VIBRATO", "Still at first, then a slow vibrato that deepens",
                 "STRINGS, PAD", 2, r2);
    }
    lib.add ("VIBRATO + FADE", "VIBRATO", "Keeps a vibrato going while the level falls (6xy)", "LEAD, PAD", 1, { fx (0x4, 0x54), fx (0x6, 0x01), hop (1) });
    lib.add ("VIBRATO + SWELL", "VIBRATO", "Starts quiet and swells up with a vibrato on", "PAD, STRINGS", 1, { fx (0x4, 0x44, 0x08), fx (0x6, 0x10), hop (1) });
    lib.add ("VIBRATO + LONG FADE", "VIBRATO", "A slow vibrato under a long fade", "PAD, STRINGS", 2, { fx (0x4, 0x34), fx (0x6, 0x01), hop (1) });
    { std::vector<R> r { nt (-2) }; glideTo (r, 0, 6, 1); r.push_back (fx2 (0x4, 0x64, kCmdHop, (uint8_t) r.size()));
      lib.add ("BEND IN + VIBRATO", "VIBRATO", "Bends up a tone into the note over six ticks, then a vibrato", "LEAD, VOCAL CHOP", 1, r); }
    lib.add ("FALL OFF + VIBRATO", "VIBRATO", "A vibrato, then the note falls away", "LEAD, BRASS", 2, { fx (0x4, 0x64), fx (0x4, 0x64), fx (0x4, 0x64), fx (0x4, 0x64), fx (0x2, 0x10), fx (0x2, 0x18), fx (0x2, 0x20) });
}

// ------------------------------------------------------------------------------------------------ TREMOLO + GATE
void tremolo (Lib& lib)
{
    struct T { const char* name; uint8_t xy; uint8_t wave; const char* desc; };
    const T list[] = { { "TREMOLO SLOW SOFT", 0x34, 0, "A slow, gentle tremolo (7xy, sine)" }, { "TREMOLO SLOW DEEP", 0x3C, 0, "A slow tremolo that nearly closes" },
                       { "TREMOLO MEDIUM", 0x68, 0, "A medium sine tremolo" }, { "TREMOLO FAST SOFT", 0xB4, 0, "A fast shimmer of level" },
                       { "TREMOLO FAST DEEP", 0xBC, 0, "A fast, deep tremolo: a helicopter chop" }, { "TREMOLO SQUARE SLOW", 0x4F, 2, "A slow square-wave tremolo: on, off" },
                       { "TREMOLO SQUARE FAST", 0xAF, 2, "A fast square-wave chop" }, { "TREMOLO RAMP", 0x6C, 1, "A ramp-wave tremolo: each pulse fades" } };
    for (const auto& t : list)
        lib.add (t.name, "TREMOLO + GATE", t.desc, "PAD, KEYS, GUITAR", 1, t.wave ? std::vector<R> { fx2 (0xE, (uint8_t) (0x70 | t.wave), 0x7, t.xy), fx2 (0x7, t.xy, kCmdHop, 0x01) }
                                                                                   : std::vector<R> { fx (0x7, t.xy), hop() });
    lib.add ("GATE (ON, OFF)", "TREMOLO + GATE", "On for three ticks, off for three, round again", "PAD, STAB", 3, { vo (0x40), vo (0x00), hop() });
    // rhythmic gates: 16 steps a line each (open 1, shut 0)
    struct Gp { const char* name; const char* pat; const char* desc; };
    const Gp gates[] = {
        { "GATE 16THS", "1010101010101010", "Every other sixteenth open: a straight chop" },
        { "GATE OFFBEATS", "0011001100110011", "Open on the offbeats only: the house stab gate" },
        { "GATE TRANCE 1", "1101101101101101", "The classic trance-gate rhythm" },
        { "GATE TRANCE 2", "1011011010110110", "A busier trance-gate rhythm" },
        { "GATE 2-STEP", "1001001000100100", "Open on a 2-step garage pattern" },
        { "GATE DOTTED 8THS", "1001001001001001", "Open every three sixteenths: a dotted pulse across the bar" },
        { "GATE GALLOP", "1011101110111011", "One-two-three, rest: a galloping gate" },
        { "GATE STUTTER END", "1111111110101011", "Open, then stutters in the last quarter" },
        { "GATE HALF BAR", "1111111100000000", "Open for half the bar, shut for half" },
        { "GATE QUARTERS", "1100110011001100", "Open on each beat for an eighth" },
        { "GATE SYNCOPATED", "1001010010010100", "A syncopated stab gate" },
        { "GATE JUNGLE PAD", "1000100010100100", "A sparse broken gate for pads under breaks" },
        { "GATE BUILD", "1000100010101111", "Sparse, then every sixteenth: a build into the next bar" },
        { "GATE REVERSE BUILD", "1111101010001000", "Busy at the start, thinning out" },
        { "GATE TRIPLET FEEL", "1101101101101100", "Groups of three: a triplet feel in sixteenths" },
        { "GATE SKIP", "1110111011101110", "Open, but skips every fourth sixteenth" } };
    for (const auto& g : gates)
    {
        std::vector<R> r;
        for (int i = 0; i < 16; ++i) r.push_back (vo (g.pat[i] == '1' ? 0x40 : 0x00));
        lib.add (g.name, "TREMOLO + GATE", std::string (g.desc) + " (a row a line: put it on a long note)", "PAD, STAB, CHORD", 0, r);
    }
    lib.add ("PUMP QUARTERS", "TREMOLO + GATE", "Ducks on every beat and swells back: a sidechain pump in a table", "PAD, BASS, CHORD", 0,
             { vo (0x08), vo (0x20), vo (0x34), vo (0x40), hop() });
    lib.add ("PUMP EIGHTHS", "TREMOLO + GATE", "A faster pump, ducking every eighth", "PAD, BASS", 0, { vo (0x10), vo (0x40), hop() });
    lib.add ("PUMP HARD", "TREMOLO + GATE", "A deep, slow-recovering duck on every beat", "PAD, CHORD", 0, { vo (0x00), vo (0x10), vo (0x28), vo (0x40), hop() });
    lib.add ("CHOP UNEVEN", "TREMOLO + GATE", "Long on, short off, short on, long off: a lopsided chop", "PAD, STAB", 1, { vo (0x40), vo (0x40), vo (0x00), vo (0x40), vo (0x00), vo (0x00), hop() });
}

// ------------------------------------------------------------------------------------------------ VOLUME
void volume (Lib& lib)
{
    lib.add ("FADE OUT (A LINE A ROW)", "VOLUME", "Steps down to silence a line at a time", "PAD, ANY SOUND", 0,
             { vo (0x40), vo (0x30), vo (0x20), vo (0x14), vo (0x0C), vo (0x06), vo (0x00) });
    lib.add ("FADE OUT QUICK", "VOLUME", "Down to silence in eight ticks", "STAB, ANY SOUND", 1, { vo (0x40), vo (0x34), vo (0x28), vo (0x1E), vo (0x14), vo (0x0C), vo (0x06), vo (0x00) });
    for (int y : { 1, 4, 8 })
        lib.add ("FADE SLIDE " + std::to_string (y), "VOLUME", "The table's level slides down " + std::to_string (y) + " a tick until silent (A0" + std::to_string (y) + ")",
                 "PAD, STAB, ANY SOUND", 1, { fx (0xA, (uint8_t) y), hop() });
    for (int x : { 1, 2, 4 })
        lib.add ("SWELL SLIDE " + std::to_string (x), "VOLUME", "Starts silent and the level slides up " + std::to_string (x) + " a tick (A" + std::to_string (x) + "0)",
                 "PAD, STRINGS", 1, { fx (0xA, (uint8_t) (x << 4), 0x00), fx (0xA, (uint8_t) (x << 4)), hop (1) });
    lib.add ("REVERSE SWELL", "VOLUME", "Rises fast from nothing then cuts: the reverse-cymbal shape", "CRASH, PAD, NOISE", 1,
             { vo (0x00), vo (0x04), vo (0x08), vo (0x0E), vo (0x16), vo (0x20), vo (0x2C), vo (0x3A), vo (0x40), fx (0xE, 0xC0) });
    lib.add ("REVERSE SWELL LONG", "VOLUME", "A slow rise from nothing that stops dead", "CRASH, PAD", 0,
             { vo (0x00), vo (0x02), vo (0x04), vo (0x07), vo (0x0B), vo (0x10), vo (0x16), vo (0x1D), vo (0x25), vo (0x2E), vo (0x38), vo (0x40), fx (0xE, 0xC0) });
    lib.add ("ACCENT THEN SOFT", "VOLUME", "Full on the first tick, then sits back at two thirds", "STAB, KEYS, BASS", 1, { vo (0x40), vo (0x2A) });
    lib.add ("ACCENT THEN HALF", "VOLUME", "A sharp accent, then half level", "STAB, PLUCK", 1, { vo (0x40), vo (0x30), vo (0x20) });
    lib.add ("SOFT THEN ACCENT", "VOLUME", "Quiet for a tick, then full: a lazy attack", "PAD, KEYS", 1, { vo (0x18), vo (0x40) });
    lib.add ("DECAY TO SUSTAIN", "VOLUME", "A quick decay from full to a steady half", "KEYS, PLUCK, BASS", 1, { vo (0x40), vo (0x38), vo (0x30), vo (0x28), vo (0x22), vo (0x20) });
    lib.add ("DECAY TO QUIET", "VOLUME", "A longer decay that settles quietly", "PLUCK, KEYS", 2, { vo (0x40), vo (0x34), vo (0x2A), vo (0x20), vo (0x18), vo (0x12), vo (0x10) });
    lib.add ("PLUCK SHAPE", "VOLUME", "Full, then a fast exponential fall to nothing: any sound plucked", "ANY SOUND", 1,
             { vo (0x40), vo (0x2C), vo (0x1E), vo (0x14), vo (0x0D), vo (0x08), vo (0x05), vo (0x03), vo (0x01), vo (0x00) });
    lib.add ("SHORT BLIP", "VOLUME", "Two ticks of sound then silence: turns anything into a blip", "ANY SOUND", 1, { vo (0x40), vo (0x40), vo (0x00) });
    lib.add ("STAB CUT 3", "VOLUME", "Cuts the note after three ticks (EC on the fourth row)", "STAB, CHORD", 1, { nt (0), nt (0), nt (0), fx (0xE, 0xC0) });
    lib.add ("STAB CUT LINE", "VOLUME", "Lets the note play a line, then cuts it", "STAB, CHORD, BREAK", 0, { nt (0), fx (0xE, 0xC0) });
    lib.add ("NOTE LENGTH 2", "VOLUME", "Releases the note after two ticks (N02): short, with its release", "SYNTH, PAD", 1, { fx (L ('N'), 0x02) });
    lib.add ("NOTE LENGTH 6", "VOLUME", "Releases the note after six ticks (N06)", "SYNTH, PAD", 1, { fx (L ('N'), 0x06) });
    lib.add ("FADE IN THEN OUT", "VOLUME", "Swells up for six ticks, then fades away", "PAD, NOISE", 1,
             { vo (0x00), vo (0x10), vo (0x20), vo (0x30), vo (0x3A), vo (0x40), vo (0x36), vo (0x2C), vo (0x22), vo (0x18), vo (0x0E), vo (0x06), vo (0x00) });
    lib.add ("LEVEL STAIRS DOWN", "VOLUME", "Full, three quarters, half, a quarter, a line each: an echo-like step down", "STAB, ANY SOUND", 0, { vo (0x40), vo (0x30), vo (0x20), vo (0x10), vo (0x00) });
}

// ------------------------------------------------------------------------------------------------ RETRIGGER
void retrigger (Lib& lib)
{
    lib.add ("FLAM", "RETRIGGER", "A soft hit then the full one a tick later", "SNARE, CLAP, DRUM HIT", 1, { vo (0x18), fx (0xE, 0x90, 0x40) });
    lib.add ("RATCHET x4", "RETRIGGER", "Four hits, two ticks apart, each quieter", "SNARE, HAT, PERC", 2, { vo (0x40), fx (0xE, 0x90, 0x30), fx (0xE, 0x90, 0x20), fx (0xE, 0x90, 0x10) });
    lib.add ("BUZZ ROLL", "RETRIGGER", "The note again every other tick for as long as it lasts (Test Build 4's, as it was)", "SNARE, HAT", 1, { e9(), hop() });
    lib.add ("STUTTER x3, THEN ON", "RETRIGGER", "Restarts the note three times, then lets it play", "BREAK, VOCAL CHOP, ANY SOUND", 2, { e9(), hop (0, 2) });
    for (int n : { 2, 3, 4, 6, 8 })
    {
        const int gap = n <= 3 ? 3 : n <= 4 ? 2 : 1;
        std::vector<R> flat, fade;
        for (int i = 0; i < n; ++i) { flat.push_back (i ? e9 (0x40) : vo (0x40)); fade.push_back (i ? e9 (0x40 - i * (0x38 / n)) : vo (0x40)); }
        lib.add ("RATCHET x" + std::to_string (n) + " EVEN", "RETRIGGER", std::to_string (n) + " hits " + std::to_string (gap) + " tick(s) apart, all at full level", "SNARE, HAT, PERC", gap, flat);
        if (n != 4) lib.add ("RATCHET x" + std::to_string (n) + " FADING", "RETRIGGER", std::to_string (n) + " hits " + std::to_string (gap) + " tick(s) apart, each quieter", "SNARE, HAT, PERC", gap, fade);
    }
    lib.add ("ROLL ACCELERATING", "RETRIGGER", "Hits that come closer together: 4, 3, 2, then every tick", "SNARE, TOM", 1,
             { vo (0x30), nt (0), nt (0), nt (0), e9 (0x34), nt (0), nt (0), e9 (0x38), nt (0), e9 (0x3C), e9 (0x40), e9 (0x40), e9 (0x40), e9 (0x40) });
    lib.add ("ROLL SLOWING", "RETRIGGER", "Hits every tick at first, spreading out as it goes", "SNARE, TOM", 1,
             { vo (0x40), e9 (0x40), e9 (0x3C), nt (0), e9 (0x38), nt (0), nt (0), e9 (0x30), nt (0), nt (0), nt (0), e9 (0x28) });
    lib.add ("ROLL CRESCENDO", "RETRIGGER", "A roll every two ticks getting louder: the build into a drop", "SNARE", 2,
             { vo (0x10), e9 (0x14), e9 (0x18), e9 (0x1C), e9 (0x20), e9 (0x24), e9 (0x28), e9 (0x2C), e9 (0x30), e9 (0x34), e9 (0x38), e9 (0x3C), e9 (0x40), e9 (0x40), e9 (0x40), e9 (0x40) });
    lib.add ("ROLL DIMINUENDO", "RETRIGGER", "A roll every two ticks fading away", "SNARE, HAT", 2,
             { vo (0x40), e9 (0x38), e9 (0x30), e9 (0x28), e9 (0x20), e9 (0x18), e9 (0x10), e9 (0x08) });
    lib.add ("FLAM WIDE", "RETRIGGER", "A ghost hit two ticks before the main one", "SNARE, CLAP", 2, { vo (0x14), fx (0xE, 0x90, 0x40) });
    lib.add ("FLAM DOUBLE", "RETRIGGER", "Two quick ghosts, then the hit", "SNARE, TOM", 1, { vo (0x10), e9 (0x1C), fx (0xE, 0x90, 0x40) });
    lib.add ("FLAM REVERSE", "RETRIGGER", "The full hit, then a softer one a tick later", "SNARE, CLAP", 1, { vo (0x40), fx (0xE, 0x90, 0x1C) });
    lib.add ("STUTTER x2, THEN ON", "RETRIGGER", "Restarts the note twice, then lets it play", "BREAK, VOCAL CHOP", 2, { e9(), hop (0, 1) });
    lib.add ("STUTTER x4, THEN ON", "RETRIGGER", "Restarts four times, then lets it play", "BREAK, VOCAL CHOP", 2, { e9(), hop (0, 3) });
    lib.add ("STUTTER x8 FAST, ON", "RETRIGGER", "Eight quick restarts a tick apart, then lets it play", "BREAK, VOCAL CHOP", 1, { e9(), hop (0, 7) });
    lib.add ("STUTTER LINE x4, ON", "RETRIGGER", "Restarts on each of four lines, then lets it play", "BREAK, VOCAL CHOP", 0, { e9(), hop (0, 3) });
    lib.add ("MACHINE GUN PANNED", "RETRIGGER", "Two quick hits flicking left and right, a tick's breath, round again", "SNARE, HAT", 1, { fx2 (0xE, 0x90, 0x8, 0x30), fx2 (0xE, 0x90, 0x8, 0xD0), hop() });
    lib.add ("RATCHET UP SEMITONES", "RETRIGGER", "Each hit a semitone higher: a rising ratchet", "TOM, PERC, BASS", 2,
             { nt (0), e9 (V, 1), e9 (V, 2), e9 (V, 3), e9 (V, 4), e9 (V, 5), e9 (V, 6), e9 (V, 7) });
    lib.add ("RATCHET UP OCTAVE", "RETRIGGER", "Four hits climbing to the octave", "PERC, LEAD", 2, { nt (0), e9 (V, 3), e9 (V, 7), e9 (V, 12) });
    lib.add ("RATCHET UP FIFTHS", "RETRIGGER", "Hits climbing in fifths and octaves", "PERC, LEAD, FX", 2, { nt (0), e9 (V, 7), e9 (V, 12), e9 (V, 19), e9 (V, 24) });
    lib.add ("RATCHET DOWN", "RETRIGGER", "Each hit a semitone lower", "TOM, PERC", 2, { nt (0), e9 (V, -1), e9 (V, -2), e9 (V, -3), e9 (V, -4), e9 (V, -5) });
    lib.add ("RATCHET DOWN OCTAVE", "RETRIGGER", "Hits falling an octave in four", "TOM, PERC, BASS", 2, { nt (0), e9 (V, -4), e9 (V, -7), e9 (V, -12) });
    lib.add ("SNARE BUILD", "RETRIGGER", "Eighths, then sixteenths, then every tick, getting louder", "SNARE", 0,
             { vo (0x20), nt (0), e9 (0x24), nt (0), e9 (0x28), nt (0), e9 (0x2C), e9 (0x30), e9 (0x34), e9 (0x38), fx2 (0xE, 0x90, L ('R'), 0x10, 0x3C), fx2 (0xE, 0x90, L ('R'), 0x10, 0x40) });
    lib.add ("ROLL R 2 TICKS", "RETRIGGER", "A ROLL every two ticks at a steady level (R20)", "SNARE, HAT", 1, { fx (L ('R'), 0x20) });
    lib.add ("ROLL R 3 FADING", "RETRIGGER", "A ROLL every three ticks, fading (R33)", "HAT, PERC", 1, { fx (L ('R'), 0x33) });
    lib.add ("ROLL R 2 RISING", "RETRIGGER", "A ROLL every two ticks, rising (R2B)", "SNARE", 1, { fx (L ('R'), 0x2B) });
    lib.add ("ROLL R TICK FADE", "RETRIGGER", "A ROLL every tick, fading fast (R16)", "SNARE, HAT", 1, { fx (L ('R'), 0x16) });
    lib.add ("ROLL R 4 SLOW", "RETRIGGER", "A ROLL every four ticks, gently fading (R41)", "PERC, TOM", 1, { fx (L ('R'), 0x41) });
    lib.add ("TRIPLET RETRIG", "RETRIGGER", "Three hits in the space of two: a triplet flick", "SNARE, HAT, BREAK", 4, { vo (0x40), e9 (0x38), e9 (0x30) });
    lib.add ("REVERSE RETRIG", "RETRIGGER", "Plays backwards, then restarts backwards twice", "SNARE, VOCAL CHOP, CYMBAL", 2, { fx (L ('U'), 0x01), e9(), e9() });
    lib.add ("FORWARD-BACK FLIP", "RETRIGGER", "Forwards, then from the start backwards, in turn", "VOCAL CHOP, FX", 3, { fx (L ('U'), 0x00), fx2 (0xE, 0x90, L ('U'), 0x01), fx2 (0xE, 0x90, L ('U'), 0x00), hop (1) });
}

// ------------------------------------------------------------------------------------------------ AMEN EDITS (S slices)
void amen (Lib& lib)
{
    // 16-slice edits, a row a line (one bar of sixteenths at the song's four lines a beat). Slice numbers count from 0 (S00 =
    // slice 1): the classic Amen (and any 16-slice break) cut across the bar
    struct E { const char* name; int s[16]; const char* desc; };
    const E edits[] = {
        { "AMEN IN ORDER", { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15 }, "The 16 slices in order: the break as cut, each slice started on its line" },
        { "AMEN BEAT 1 STUTTER", { 0, 1, 2, 3, 0, 1, 2, 3, 8, 9, 10, 11, 12, 13, 14, 15 }, "The first beat twice, then the second half: the kick stutters" },
        { "AMEN FIRST HALF x2", { 0, 1, 2, 3, 4, 5, 6, 7, 0, 1, 2, 3, 4, 5, 6, 7 }, "The first half bar twice" },
        { "AMEN SECOND HALF x2", { 8, 9, 10, 11, 12, 13, 14, 15, 8, 9, 10, 11, 12, 13, 14, 15 }, "The second half bar twice: the busy end looped" },
        { "AMEN SNARE ROLL END", { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 4, 4, 4, 4 }, "In order, then the snare slice four times to end the bar" },
        { "AMEN SNARE DOUBLE", { 0, 1, 2, 3, 4, 4, 6, 7, 8, 9, 10, 11, 12, 12, 14, 15 }, "Both snares doubled: a choppy backbeat" },
        { "AMEN REVERSE ORDER", { 15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0 }, "The slices last to first (each still forwards)" },
        { "AMEN HALF-TIME", { 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7 }, "Each slice twice: the first half bar spread over the whole bar" },
        { "AMEN DOUBLE-TIME", { 0, 2, 4, 6, 8, 10, 12, 14, 0, 2, 4, 6, 8, 10, 12, 14 }, "Every other slice: the bar played twice as fast" },
        { "AMEN SHUFFLE", { 0, 1, 4, 5, 2, 3, 6, 7, 8, 9, 12, 13, 10, 11, 14, 15 }, "Eighth-note pairs swapped round: the same hits, a new groove" },
        { "AMEN THINK CHOP", { 0, 3, 6, 9, 12, 15, 2, 5, 8, 11, 14, 1, 4, 7, 10, 13 }, "Every third slice round the bar: an off-kilter cut-up" },
        { "AMEN KICK SNARE", { 0, 1, 0, 1, 4, 5, 4, 5, 0, 1, 0, 1, 4, 5, 4, 5 }, "Only the kick and snare beats: a stripped two-step" },
        { "AMEN BUILD", { 0, 1, 2, 3, 4, 5, 6, 7, 4, 5, 4, 5, 4, 4, 4, 4 }, "Builds by repeating the snare closer and closer" },
        { "AMEN 3-3-2", { 0, 1, 2, 0, 1, 2, 0, 1, 8, 9, 10, 8, 9, 10, 8, 9 }, "Three-slice groups across the bar: a 3-3-2 rhythm" },
        { "AMEN END SPIN", { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 15, 14, 13, 12 }, "In order, the last beat backwards: a spin into the next bar" },
        { "AMEN GHOST SKIP", { 0, 1, 2, 3, 4, 5, 2, 3, 8, 9, 10, 11, 12, 13, 10, 11 }, "The ghost-note slices brought back early: a skippier beat" },
        { "AMEN LAST BEAT LOOP", { 0, 1, 2, 3, 4, 5, 6, 7, 12, 13, 14, 15, 12, 13, 14, 15 }, "The last beat twice to finish" },
        { "AMEN SNARE FIRST", { 4, 5, 6, 7, 0, 1, 2, 3, 12, 13, 14, 15, 8, 9, 10, 11 }, "Beats swapped in pairs: the snare lands first" },
        { "AMEN CHOPPED KICKS", { 0, 0, 2, 2, 4, 5, 6, 7, 8, 8, 10, 10, 12, 13, 14, 15 }, "The kicks doubled up on the off-sixteenths" },
        { "AMEN BROKEN 2-STEP", { 0, 1, 2, 3, 4, 5, 6, 7, 2, 3, 0, 1, 12, 13, 14, 15 }, "A broken two-step: the third beat borrowed from the first" },
        { "AMEN ROLLER", { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 12, 13 }, "Rolls the end: the last eighth twice" },
        { "AMEN STOP-START", { 0, 1, 2, 3, 4, 5, 6, 7, 0, 0, 0, 0, 12, 13, 14, 15 }, "The first slice held on four lines: the beat stalls, then returns" },
        { "AMEN BAR 2 FILL", { 8, 9, 10, 11, 12, 13, 14, 15, 4, 12, 4, 12, 4, 4, 12, 12 }, "The busy half, then snares from both beats in a fill" },
        { "AMEN TRIPLET CUT", { 0, 1, 2, 4, 5, 6, 8, 9, 10, 12, 13, 14, 0, 1, 2, 4 }, "Groups of three slices skipping the fourth: a triplet cut" },
        { "AMEN SNARE ON 3", { 0, 1, 2, 3, 0, 1, 2, 3, 4, 5, 6, 7, 12, 13, 14, 15 }, "Moves the first snare to the third beat: half-time feel" },
        { "AMEN RUSH", { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 14, 12, 14 }, "The last beat hurried: every other slice" },
        { "AMEN CRAZY ORDER", { 6, 1, 10, 3, 4, 13, 0, 7, 8, 15, 2, 11, 12, 5, 14, 9 }, "A fixed scramble of the slices: the same sounds in a strange order" },
        { "AMEN KICK RUN", { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 0, 2, 0, 2 }, "Ends on a run of kick slices" },
        { "AMEN HAT LOOP", { 0, 1, 2, 3, 1, 3, 1, 3, 8, 9, 10, 11, 9, 11, 9, 11 }, "The in-between (hat and ghost) slices looped" },
        { "AMEN LAZY", { 0, 1, 2, 2, 4, 5, 6, 6, 8, 9, 10, 10, 12, 13, 14, 14 }, "Every fourth slice repeated: a lazier, dragging groove" },
        { "AMEN PUSH", { 0, 1, 2, 3, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14 }, "The bar pushed a sixteenth late after the first beat" },
        { "AMEN PULL", { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 15 }, "The whole bar a sixteenth early: everything pulled forward" },
        { "AMEN DOUBLE SNARE FILL", { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 4, 4, 12, 12, 4, 12 }, "Snares from both backbeats traded in the last half: a fill" },
        { "AMEN HALF BAR SPIN", { 0, 1, 2, 3, 7, 6, 5, 4, 8, 9, 10, 11, 15, 14, 13, 12 }, "The second and fourth beats' slices backwards in order" },
        { "AMEN SWING CUT", { 0, 0, 2, 3, 4, 4, 6, 7, 8, 8, 10, 11, 12, 12, 14, 15 }, "Each beat's first slice twice, the second dropped: a swung cut" },
        { "AMEN DRUM AND BASS", { 0, 1, 2, 3, 4, 5, 6, 7, 2, 3, 2, 3, 4, 5, 6, 7 }, "The kick slices doubled in the third beat: a two-step drum and bass roll" } };
    for (const auto& e : edits)
    {
        std::vector<R> r;
        for (int i = 0; i < 16; ++i) r.push_back (fx (L ('S'), (uint8_t) e.s[i]));
        lib.add (e.name, "AMEN EDITS", std::string (e.desc) + " (slice the break into 16 first)", "SLICED BREAK (16)", 0, r);
    }
    // the same kind of edit with ghosts and retriggers mixed in
    lib.add ("AMEN GHOSTED SNARES", "AMEN EDITS", "In order with the ghost slices pulled right down (slice into 16)", "SLICED BREAK (16)", 0,
             { fx (L ('S'), 0, 0x40), fx (L ('S'), 1, 0x14), fx (L ('S'), 2, 0x40), fx (L ('S'), 3, 0x14), fx (L ('S'), 4, 0x40), fx (L ('S'), 5, 0x14), fx (L ('S'), 6, 0x30), fx (L ('S'), 7, 0x14),
               fx (L ('S'), 8, 0x40), fx (L ('S'), 9, 0x14), fx (L ('S'), 10, 0x40), fx (L ('S'), 11, 0x14), fx (L ('S'), 12, 0x40), fx (L ('S'), 13, 0x14), fx (L ('S'), 14, 0x30), fx (L ('S'), 15, 0x14) });
    lib.add ("AMEN SNARE RATCHET", "AMEN EDITS", "In order, with the last snare ratcheted (slice into 16)", "SLICED BREAK (16)", 0,
             { fx (L ('S'), 0), fx (L ('S'), 1), fx (L ('S'), 2), fx (L ('S'), 3), fx (L ('S'), 4), fx (L ('S'), 5), fx (L ('S'), 6), fx (L ('S'), 7),
               fx (L ('S'), 8), fx (L ('S'), 9), fx (L ('S'), 10), fx (L ('S'), 11), fx2 (L ('S'), 12, L ('R'), 0x20), fx2 (L ('S'), 12, L ('R'), 0x10), fx (L ('S'), 14), fx (L ('S'), 15) });
    lib.add ("AMEN REVERSED SNARE", "AMEN EDITS", "In order, the second snare played backwards (slice into 16)", "SLICED BREAK (16)", 0,
             { fx (L ('S'), 0), fx (L ('S'), 1), fx (L ('S'), 2), fx (L ('S'), 3), fx (L ('S'), 4), fx (L ('S'), 5), fx (L ('S'), 6), fx (L ('S'), 7),
               fx (L ('S'), 8), fx (L ('S'), 9), fx (L ('S'), 10), fx (L ('S'), 11), fx2 (L ('S'), 12, L ('U'), 0x01), fx2 (L ('S'), 13, L ('U'), 0x00), fx (L ('S'), 14), fx (L ('S'), 15) });
    lib.add ("AMEN RANDOM SNARES", "AMEN EDITS", "In order, each snare slice only half the time (slice into 16)", "SLICED BREAK (16)", 0,
             { fx (L ('S'), 0), fx (L ('S'), 1), fx (L ('S'), 2), fx (L ('S'), 3), fx2 (L ('S'), 4, L ('K'), 0x80), fx (L ('S'), 5), fx (L ('S'), 6), fx (L ('S'), 7),
               fx (L ('S'), 8), fx (L ('S'), 9), fx (L ('S'), 10), fx (L ('S'), 11), fx2 (L ('S'), 12, L ('K'), 0x80), fx (L ('S'), 13), fx (L ('S'), 14), fx (L ('S'), 15) });
    lib.add ("AMEN PITCH-DOWN END", "AMEN EDITS", "In order, the last beat dropping in pitch (slice into 16)", "SLICED BREAK (16)", 0,
             { fx (L ('S'), 0), fx (L ('S'), 1), fx (L ('S'), 2), fx (L ('S'), 3), fx (L ('S'), 4), fx (L ('S'), 5), fx (L ('S'), 6), fx (L ('S'), 7),
               fx (L ('S'), 8), fx (L ('S'), 9), fx (L ('S'), 10), fx (L ('S'), 11), fx (L ('S'), 12, V, -2), fx (L ('S'), 13, V, -4), fx (L ('S'), 14, V, -7), fx (L ('S'), 15, V, -12) });
    lib.add ("AMEN CRUSHED FILL", "AMEN EDITS", "In order, the last beat bit-crushed harder each line (slice into 16)", "SLICED BREAK (16)", 0,
             { fx (L ('S'), 0), fx (L ('S'), 1), fx (L ('S'), 2), fx (L ('S'), 3), fx (L ('S'), 4), fx (L ('S'), 5), fx (L ('S'), 6), fx (L ('S'), 7),
               fx (L ('S'), 8), fx (L ('S'), 9), fx (L ('S'), 10), fx (L ('S'), 11), fx2 (L ('S'), 12, L ('Z'), 0x08), fx2 (L ('S'), 13, L ('Z'), 0x06), fx2 (L ('S'), 14, L ('Z'), 0x04), fx2 (L ('S'), 15, L ('Z'), 0x03) });
    lib.add ("AMEN FILTER SWEEP", "AMEN EDITS", "In order with the low-pass opening across the bar (slice into 16)", "SLICED BREAK (16)", 0,
             { fx2 (L ('S'), 0, L ('L'), 0x30), fx2 (L ('S'), 1, L ('L'), 0x3C), fx2 (L ('S'), 2, L ('L'), 0x48), fx2 (L ('S'), 3, L ('L'), 0x54), fx2 (L ('S'), 4, L ('L'), 0x60), fx2 (L ('S'), 5, L ('L'), 0x6C),
               fx2 (L ('S'), 6, L ('L'), 0x78), fx2 (L ('S'), 7, L ('L'), 0x84), fx2 (L ('S'), 8, L ('L'), 0x90), fx2 (L ('S'), 9, L ('L'), 0x9C), fx2 (L ('S'), 10, L ('L'), 0xA8), fx2 (L ('S'), 11, L ('L'), 0xB4),
               fx2 (L ('S'), 12, L ('L'), 0xC0), fx2 (L ('S'), 13, L ('L'), 0xD0), fx2 (L ('S'), 14, L ('L'), 0xE0), fx2 (L ('S'), 15, L ('L'), 0xFF) });
    lib.add ("AMEN STUTTER DROPOUT", "AMEN EDITS", "Beat 1 stuttered, a dropout, then the end (slice into 16)", "SLICED BREAK (16)", 0,
             { fx (L ('S'), 0), fx (L ('S'), 1), fx (L ('S'), 0), fx (L ('S'), 1), fx (L ('S'), 0), fx (L ('S'), 0), fx (0xE, 0xC0), fx (0xE, 0xC0),
               fx (L ('S'), 8), fx (L ('S'), 9), fx (L ('S'), 10), fx (L ('S'), 11), fx (L ('S'), 12), fx (L ('S'), 13), fx (L ('S'), 14), fx (L ('S'), 15) });
}

// ------------------------------------------------------------------------------------------------ APACHE EDITS (8 slices)
void apache (Lib& lib)
{
    // 8-slice edits over 16 lines (a slice every other line): an 8-slice cut of Apache (or any 8-slice break)
    struct E { const char* name; int s[8]; const char* desc; };
    const E edits[] = {
        { "APACHE IN ORDER", { 0, 1, 2, 3, 4, 5, 6, 7 }, "The 8 slices in order, every other line" },
        { "APACHE BONGO LOOP", { 1, 3, 1, 3, 5, 7, 5, 7 }, "The off-beat (bongo) slices looped: the percussion without the kick" },
        { "APACHE KICK DOUBLE", { 0, 0, 2, 3, 4, 4, 6, 7 }, "Each half's kick doubled: a heavier front" },
        { "APACHE HALF x2", { 0, 1, 2, 3, 0, 1, 2, 3 }, "The first half twice" },
        { "APACHE BACK HALF x2", { 4, 5, 6, 7, 4, 5, 6, 7 }, "The second half twice" },
        { "APACHE REVERSE ORDER", { 7, 6, 5, 4, 3, 2, 1, 0 }, "The slices last to first" },
        { "APACHE SNARE END", { 0, 1, 2, 3, 4, 5, 2, 2 }, "Ends on the snare slice twice" },
        { "APACHE SWAP PAIRS", { 1, 0, 3, 2, 5, 4, 7, 6 }, "Each pair of slices swapped: the off-beats lead" },
        { "APACHE HALF-TIME", { 0, 0, 1, 1, 2, 2, 3, 3 }, "The first half stretched over the whole bar" },
        { "APACHE DOUBLE-TIME", { 0, 2, 4, 6, 0, 2, 4, 6 }, "Every other slice: twice as fast" },
        { "APACHE 3-3-2", { 0, 1, 2, 0, 1, 2, 6, 7 }, "Three-slice groups then the end: a 3-3-2 push" },
        { "APACHE SPIN END", { 0, 1, 2, 3, 4, 5, 7, 6 }, "The last two slices swapped: a spin into the next bar" },
        { "APACHE STOP-START", { 0, 1, 0, 0, 4, 5, 6, 7 }, "Stalls on the first slice, then carries on" },
        { "APACHE BROKEN", { 0, 3, 2, 1, 4, 7, 6, 5 }, "Each half's middle reversed: a broken groove" },
        { "APACHE ROLLER", { 0, 1, 2, 3, 4, 5, 6, 6 }, "The last slice rolled" },
        { "APACHE SCRAMBLE", { 5, 2, 7, 0, 3, 6, 1, 4 }, "A fixed scramble of the eight slices" } };
    for (const auto& e : edits)
    {
        std::vector<R> r;
        for (int i = 0; i < 8; ++i) { r.push_back (fx (L ('S'), (uint8_t) e.s[i])); r.push_back (R {}); }
        lib.add (e.name, "APACHE EDITS", std::string (e.desc) + " (slice the break into 8 first)", "SLICED BREAK (8)", 0, r);
    }
    lib.add ("APACHE BONGO RATCHET", "APACHE EDITS", "In order, each bongo slice ratcheted on its second line (slice into 8)", "SLICED BREAK (8)", 0,
             { fx (L ('S'), 0), {}, fx (L ('S'), 1), e9 (0x28), fx (L ('S'), 2), {}, fx (L ('S'), 3), e9 (0x28), fx (L ('S'), 4), {}, fx (L ('S'), 5), e9 (0x28), fx (L ('S'), 6), {}, fx (L ('S'), 7), e9 (0x28) });
    lib.add ("APACHE SIXTEENTHS", "APACHE EDITS", "Each slice restarted on its second line: busier sixteenths (slice into 8)", "SLICED BREAK (8)", 0,
             { fx (L ('S'), 0), fx (L ('S'), 0, 0x30), fx (L ('S'), 1), fx (L ('S'), 1, 0x30), fx (L ('S'), 2), fx (L ('S'), 2, 0x30), fx (L ('S'), 3), fx (L ('S'), 3, 0x30),
               fx (L ('S'), 4), fx (L ('S'), 4, 0x30), fx (L ('S'), 5), fx (L ('S'), 5, 0x30), fx (L ('S'), 6), fx (L ('S'), 6, 0x30), fx (L ('S'), 7), fx (L ('S'), 7, 0x30) });
    lib.add ("APACHE CHANCE BONGOS", "APACHE EDITS", "In order, the bongo slices playing 60% of the time (slice into 8)", "SLICED BREAK (8)", 0,
             { fx (L ('S'), 0), {}, fx2 (L ('S'), 1, L ('K'), 0x99), {}, fx (L ('S'), 2), {}, fx2 (L ('S'), 3, L ('K'), 0x99), {}, fx (L ('S'), 4), {}, fx2 (L ('S'), 5, L ('K'), 0x99), {}, fx (L ('S'), 6), {}, fx2 (L ('S'), 7, L ('K'), 0x99), {} });
    lib.add ("APACHE PANNED", "APACHE EDITS", "In order, slices thrown left and right (slice into 8)", "SLICED BREAK (8)", 0,
             { fx2 (L ('S'), 0, 0x8, 0x80), {}, fx2 (L ('S'), 1, 0x8, 0x30), {}, fx2 (L ('S'), 2, 0x8, 0x80), {}, fx2 (L ('S'), 3, 0x8, 0xD0), {},
               fx2 (L ('S'), 4, 0x8, 0x80), {}, fx2 (L ('S'), 5, 0x8, 0x30), {}, fx2 (L ('S'), 6, 0x8, 0x80), {}, fx2 (L ('S'), 7, 0x8, 0xD0), {} });
    lib.add ("APACHE DUSTY", "APACHE EDITS", "In order, low-passed and crushed to 8 bits: an old-sampler Apache (slice into 8)", "SLICED BREAK (8)", 0,
             { fx2 (L ('S'), 0, L ('L'), 0x90), fx (L ('Z'), 0x08), fx (L ('S'), 1), {}, fx (L ('S'), 2), {}, fx (L ('S'), 3), {}, fx (L ('S'), 4), {}, fx (L ('S'), 5), {}, fx (L ('S'), 6), {}, fx (L ('S'), 7), {} });
    lib.add ("APACHE REVERSE BONGOS", "APACHE EDITS", "In order, the bongo slices backwards (slice into 8)", "SLICED BREAK (8)", 0,
             { fx2 (L ('S'), 0, L ('U'), 0x00), {}, fx2 (L ('S'), 1, L ('U'), 0x01), {}, fx2 (L ('S'), 2, L ('U'), 0x00), {}, fx2 (L ('S'), 3, L ('U'), 0x01), {},
               fx2 (L ('S'), 4, L ('U'), 0x00), {}, fx2 (L ('S'), 5, L ('U'), 0x01), {}, fx2 (L ('S'), 6, L ('U'), 0x00), {}, fx2 (L ('S'), 7, L ('U'), 0x01), {} });
    lib.add ("APACHE PITCHED UP", "APACHE EDITS", "In order, the second half up a tone (slice into 8)", "SLICED BREAK (8)", 0,
             { fx (L ('S'), 0, V, 0), {}, fx (L ('S'), 1), {}, fx (L ('S'), 2), {}, fx (L ('S'), 3), {}, fx (L ('S'), 4, V, 2), {}, fx (L ('S'), 5), {}, fx (L ('S'), 6), {}, fx (L ('S'), 7), {} });
    lib.add ("APACHE FILL", "APACHE EDITS", "Half the bar in order, then the kick and snare slices in a fill (slice into 8)", "SLICED BREAK (8)", 0,
             { fx (L ('S'), 0), {}, fx (L ('S'), 1), {}, fx (L ('S'), 2), {}, fx (L ('S'), 3), {}, fx (L ('S'), 0), fx (L ('S'), 2), fx (L ('S'), 0), fx (L ('S'), 2), fx (L ('S'), 2), e9 (0x34), fx (L ('S'), 2), e9 (0x3C) });
}

// ------------------------------------------------------------------------------------------------ BREAK TRICKS (unsliced breaks)
void breakTricks (Lib& lib)
{
    // P xx: the note again, xx/256 of the way in - a whole break (not sliced), re-sequenced by position
    struct E { const char* name; int q[8]; const char* desc; };
    const E edits[] = {
        { "BREAK RESEQ STRAIGHT", { 0, 1, 2, 3, 4, 5, 6, 7 }, "Restarts the break at each eighth of its length, in order: keeps it tight to the song" },
        { "BREAK RESEQ FLIP", { 0, 1, 4, 5, 2, 3, 6, 7 }, "The second and third quarters swapped" },
        { "BREAK RESEQ STUTTER", { 0, 1, 0, 1, 4, 5, 6, 7 }, "The first quarter twice, then the second half" },
        { "BREAK RESEQ BACKWARDS", { 7, 6, 5, 4, 3, 2, 1, 0 }, "The eighths of the break last to first" },
        { "BREAK RESEQ HALF-TIME", { 0, 0, 1, 1, 2, 2, 3, 3 }, "Each eighth twice: the first half over the whole bar" },
        { "BREAK RESEQ END LOOP", { 0, 1, 2, 3, 6, 7, 6, 7 }, "The last quarter looped to end" },
        { "BREAK RESEQ SNARE PUSH", { 0, 1, 2, 2, 4, 5, 6, 6 }, "Repeats the end of each half: a pushed groove" },
        { "BREAK RESEQ SCRAMBLE", { 3, 0, 6, 1, 4, 7, 2, 5 }, "A fixed scramble of the eight parts" },
        { "BREAK RESEQ KICK FIRST", { 0, 0, 2, 3, 0, 0, 6, 7 }, "The opening eighth twice in each half: a heavier kick" },
        { "BREAK RESEQ ROLLOUT", { 0, 1, 2, 3, 4, 5, 7, 7 }, "In order, the last eighth twice" },
        { "BREAK RESEQ SYNCOPATE", { 0, 3, 2, 1, 4, 7, 6, 5 }, "Each half's middle reversed: syncopated" },
        { "BREAK RESEQ STALL", { 0, 1, 1, 1, 4, 5, 6, 7 }, "Stalls on the second eighth, then carries on" } };
    for (const auto& e : edits)
    {
        std::vector<R> r;
        for (int i = 0; i < 8; ++i) { r.push_back (fx (L ('P'), (uint8_t) (e.q[i] * 32))); r.push_back (R {}); }
        lib.add (e.name, "BREAK TRICKS", std::string (e.desc) + " (a whole break that lasts a bar; P restarts it part-way)", "WHOLE BREAK (1 BAR)", 0, r);
    }
    lib.add ("OFFSET STAB 1", "BREAK TRICKS", "Restarts the sample 4096 samples in on every other line (9xx)", "WHOLE BREAK, VOCAL", 0, { fx (0x9, 0x00), {}, fx (0x9, 0x10), {}, hop() });
    lib.add ("OFFSET STAB WALK", "BREAK TRICKS", "Restarts a little further in each line: walking through the sample", "WHOLE BREAK, VOCAL, PAD", 0,
             { fx (0x9, 0x00), fx (0x9, 0x08), fx (0x9, 0x10), fx (0x9, 0x18), fx (0x9, 0x20), fx (0x9, 0x28), fx (0x9, 0x30), fx (0x9, 0x38) });
    lib.add ("OFFSET STAB DOUBLE", "BREAK TRICKS", "Two hits from further in, a line apart, then the start", "WHOLE BREAK, VOCAL", 0, { fx (0x9, 0x20), fx (0x9, 0x20), fx (0x9, 0x00), {}, hop() });
    lib.add ("OFFSET STAB BACKWARDS", "BREAK TRICKS", "Restarts a little earlier each line: walking back through the sample", "WHOLE BREAK, VOCAL", 0,
             { fx (0x9, 0x38), fx (0x9, 0x30), fx (0x9, 0x28), fx (0x9, 0x20), fx (0x9, 0x18), fx (0x9, 0x10), fx (0x9, 0x08), fx (0x9, 0x00) });
    lib.add ("BREAK HALF-TIME (P)", "BREAK TRICKS", "The first half of the break, each eighth held twice as long: half-time", "WHOLE BREAK (1 BAR)", 0,
             { fx (L ('P'), 0x00), {}, {}, {}, fx (L ('P'), 0x20), {}, {}, {}, fx (L ('P'), 0x40), {}, {}, {}, fx (L ('P'), 0x60), {}, {}, {} });
    lib.add ("BREAK DOUBLE-TIME (P)", "BREAK TRICKS", "The whole break twice in the bar: each restart a quarter further", "WHOLE BREAK (1 BAR)", 0,
             { fx (L ('P'), 0x00), fx (L ('P'), 0x40), fx (L ('P'), 0x80), fx (L ('P'), 0xC0), fx (L ('P'), 0x00), fx (L ('P'), 0x40), fx (L ('P'), 0x80), fx (L ('P'), 0xC0), hop() });
    lib.add ("TIMESTRETCH STEP", "BREAK TRICKS", "Restarts a little further in every two ticks: a grainy time-stretch", "WHOLE BREAK, VOCAL, PAD", 2,
             { fx (L ('P'), 0x00), fx (L ('P'), 0x04), fx (L ('P'), 0x08), fx (L ('P'), 0x0C), fx (L ('P'), 0x10), fx (L ('P'), 0x14), fx (L ('P'), 0x18), fx (L ('P'), 0x1C),
               fx (L ('P'), 0x20), fx (L ('P'), 0x24), fx (L ('P'), 0x28), fx (L ('P'), 0x2C), fx (L ('P'), 0x30), fx (L ('P'), 0x34), fx (L ('P'), 0x38), fx (L ('P'), 0x3C) });
    lib.add ("TIMESTRETCH SLOW", "BREAK TRICKS", "Creeps through the start of the sample, a tick at a time", "VOCAL, PAD, BREAK", 1,
             { fx (L ('P'), 0x00), fx (L ('P'), 0x02), fx (L ('P'), 0x04), fx (L ('P'), 0x06), fx (L ('P'), 0x08), fx (L ('P'), 0x0A), fx (L ('P'), 0x0C), fx (L ('P'), 0x0E),
               fx (L ('P'), 0x10), fx (L ('P'), 0x12), fx (L ('P'), 0x14), fx (L ('P'), 0x16), fx (L ('P'), 0x18), fx (L ('P'), 0x1A), fx (L ('P'), 0x1C), fx (L ('P'), 0x1E) });
    lib.add ("FREEZE GRAIN", "BREAK TRICKS", "Restarts the same spot every tick: a frozen buzz of the sound", "VOCAL, PAD, BREAK", 1, { fx (L ('P'), 0x40), hop() });
    lib.add ("REVERSE SNATCH", "BREAK TRICKS", "A line forwards, a line backwards", "WHOLE BREAK, VOCAL", 0, { fx (L ('U'), 0x00), fx2 (L ('P'), 0x80, L ('U'), 0x01), hop() });
    lib.add ("REVERSE TAIL", "BREAK TRICKS", "Forwards, then the last line backwards from the middle", "WHOLE BREAK, CYMBAL", 0, { nt (0), nt (0), nt (0), fx2 (L ('P'), 0x80, L ('U'), 0x01) });
    lib.add ("BACKSPIN", "BREAK TRICKS", "Backwards, slowing down and fading: a DJ backspin", "WHOLE BREAK, LOOP", 1,
             { fx (L ('U'), 0x01), nt (2, 0x3C), nt (0, 0x38), nt (-3, 0x30), nt (-7, 0x26), nt (-12, 0x1A), nt (-18, 0x0E), nt (-24, 0x00) });
    lib.add ("BREAK PITCHED DOWN", "BREAK TRICKS", "The whole break a tone lower, darker", "WHOLE BREAK, SLICED BREAK", 1, { nt (-2) });
    lib.add ("BREAK OCTAVE DOWN", "BREAK TRICKS", "An octave down: the half-speed break", "WHOLE BREAK, SLICED BREAK", 1, { nt (-12) });
    lib.add ("BREAK DETUNED", "BREAK TRICKS", "A touch flat with a micro-tune: the old sampler's not-quite-right pitch", "WHOLE BREAK, SLICED BREAK", 1, { fx (L ('T'), 0x70) });
    lib.add ("BREAK CRUSH 8 BIT", "BREAK TRICKS", "Crushed to 8 bits for the whole note", "WHOLE BREAK, SLICED BREAK", 1, { fx (L ('Z'), 0x08) });
    lib.add ("BREAK CRUSH 12 BIT", "BREAK TRICKS", "Crushed to 12 bits: a vintage-sampler grit", "WHOLE BREAK, SLICED BREAK", 1, { fx (L ('Z'), 0x0C) });
    lib.add ("BREAK DIRTY DRIVE", "BREAK TRICKS", "Overdriven for the whole note", "WHOLE BREAK, SLICED BREAK", 1, { fx (L ('O'), 0x90) });
}

// ------------------------------------------------------------------------------------------------ GHOST NOTES
void ghosts (Lib& lib)
{
    struct G { const char* name; const char* pat; int chance; const char* desc; };
    // 16 lines; X: the hit at full level, g: a ghost (quiet) that plays `chance`/255 of the time, .: nothing
    const G list[] = {
        { "GHOST 16THS 25%", "Xggg Xggg Xggg Xggg", 0x40, "The hit on each beat, quiet ghosts on the sixteenths a quarter of the time" },
        { "GHOST 16THS 50%", "Xggg Xggg Xggg Xggg", 0x80, "The hit on each beat, ghosts on the sixteenths half the time" },
        { "GHOST OFFBEATS", "X.g. X.g. X.g. X.g.", 0xC0, "Ghosts on the off-eighths, mostly there" },
        { "GHOST SNARE DRAG", "....X..g g..X..gg", 0xB0, "Ghost drags before the backbeats" },
        { "GHOST JUNGLE RIDE", "XgXg gXgX XggX gXgg", 0x90, "A busy, broken ride of hits and ghosts" },
        { "GHOST SPARSE", "X... ..g. X... g...", 0x80, "A sparse pattern with the odd ghost" },
        { "GHOST TRIPLETS", "XggX ggXg gXgg Xggg", 0x70, "Ghosts grouped in threes across the bar" },
        { "GHOST BUILD", "X... X.g. XgXg gggg", 0xD0, "Ghosts filling in as the bar goes on" },
        { "GHOST HAT 8THS", "X.g. X.g. XggX X.g.", 0xE0, "Eighth-note hits with ghosts between, nearly always there" },
        { "GHOST SNARE LATE", "X... ...g X... ..gg", 0xC0, "Ghosts landing just after the beats: a lazy drag" },
        { "GHOST KICK DOUBLE", "Xg.. ..X. Xg.. .gX.", 0xA0, "A kick with ghost doubles: the broken kick pattern" },
        { "GHOST JUNGLE SNARE", "..g. X..g ..gg X.g.", 0xB0, "Ghost snares round the backbeat: the jungle snare ride" },
        { "GHOST ROLL INTO 4", "X... X... X... gggg", 0xFF, "Three hits, then a ghost roll into the next bar" },
        { "GHOST SHUFFLE", "X.gX .gX. gX.g X.gg", 0x90, "Shuffled ghosts in groups of three" } };
    for (const auto& g : list)
    {
        std::vector<R> r;
        for (const char* c = g.pat; *c && r.size() < 16; ++c)
        {
            if (*c == ' ') continue;
            if (*c == 'X') r.push_back (e9 (0x40));
            else if (*c == 'g') r.push_back (fx2 (0xE, 0x90, L ('K'), (uint8_t) g.chance, 0x12));
            else r.push_back (R {});
        }
        lib.add (g.name, "GHOST NOTES", std::string (g.desc) + " (a row a line: put it on one long hit)", "SNARE, HAT, PERC", 0, r);
    }
    lib.add ("GHOST FLAM CHANCE", "GHOST NOTES", "A ghost before the hit, there two times in three", "SNARE, CLAP", 1, { fx (L ('K'), 0xAA, 0x14), fx (0xE, 0x90, 0x40) });
    lib.add ("GHOST AFTER HIT", "GHOST NOTES", "The hit, then a quiet echo of it two ticks later", "SNARE, PERC", 2, { vo (0x40), fx (0xE, 0x90, 0x10) });
    lib.add ("GHOST DOUBLE AFTER", "GHOST NOTES", "The hit, then two quiet ghosts", "SNARE, PERC", 2, { vo (0x40), fx (0xE, 0x90, 0x14), fx (0xE, 0x90, 0x0C) });
    lib.add ("GHOST RANDOM ROLL", "GHOST NOTES", "Quiet hits every two ticks, each there half the time", "SNARE, HAT", 2, { fx2 (0xE, 0x90, L ('K'), 0x80, 0x14), hop() });
    lib.add ("GHOST HUMANISE SOFT", "GHOST NOTES", "Each hit's level varies a little (X1y)", "ANY DRUM", 1, { fx (L ('X'), 0x13) });
    lib.add ("GHOST HUMANISE WIDE", "GHOST NOTES", "Each hit's level varies a lot: some nearly ghosts", "ANY DRUM", 1, { fx (L ('X'), 0x18) });
    lib.add ("GHOST SWING LATE", "GHOST NOTES", "Plays two ticks late: a lazy, swung hit (ED)", "HAT, SNARE", 3, { fx (0xE, 0xD2) });
    lib.add ("GHOST SWING SLIGHT", "GHOST NOTES", "Plays a tick late at six ticks a row: a touch of swing", "HAT, SNARE", 6, { fx (0xE, 0xD1) });
    lib.add ("GHOST LATE CHANCE", "GHOST NOTES", "Sometimes a tick late, sometimes on time", "HAT, PERC", 2, { fx2 (0xE, 0xD1, L ('K'), 0x80), fx (0xE, 0x90) });
    lib.add ("GHOST PAN DRIFT", "GHOST NOTES", "Each hit lands somewhere a little different in the stereo (X2y)", "HAT, PERC", 1, { fx (L ('X'), 0x24) });
}

// ------------------------------------------------------------------------------------------------ RANDOM
void randomTables (Lib& lib)
{
    for (int y : { 1, 3, 5, 7, 12 })
        lib.add ("RANDOM PITCH +-" + std::to_string (y), "RANDOM", "Each note moves up or down by as much as " + std::to_string (y) + " semitone(s) (X0" + std::to_string (y < 10 ? y : 0) + ")",
                 "LEAD, PERC, FX", 1, { fx (L ('X'), (uint8_t) std::min (15, y)) });
    lib.add ("RANDOM PITCH WALK", "RANDOM", "The pitch wanders a semitone up or down every two ticks", "LEAD, FX, BLEEPS", 2, { fx (L ('X'), 0x01), hop() });
    lib.add ("RANDOM START SMALL", "RANDOM", "Starts from a random place in the first quarter of the sample (X34)", "BREAK, VOCAL, NOISE", 1, { fx (L ('X'), 0x34) });
    lib.add ("RANDOM START HALF", "RANDOM", "Starts from a random place in the first half (X38)", "BREAK, VOCAL, PAD", 1, { fx (L ('X'), 0x38) });
    lib.add ("RANDOM START ANYWHERE", "RANDOM", "Starts from anywhere in the sample (X3F)", "BREAK, VOCAL, TEXTURE", 1, { fx (L ('X'), 0x3F) });
    lib.add ("RANDOM CHOPS", "RANDOM", "Jumps to a random place every line: a random cut-up", "WHOLE BREAK, VOCAL", 0, { fx (L ('X'), 0x3F), hop() });
    lib.add ("RANDOM CHOPS FAST", "RANDOM", "Jumps somewhere new every two ticks: glitch", "WHOLE BREAK, VOCAL, NOISE", 2, { fx (L ('X'), 0x3F), hop() });
    lib.add ("RANDOM PAN SMALL", "RANDOM", "Each note a little left or right (X22)", "HAT, PERC", 1, { fx (L ('X'), 0x22) });
    lib.add ("RANDOM PAN WIDE", "RANDOM", "Each note anywhere across the stereo (X2F)", "HAT, PERC, FX", 1, { fx (L ('X'), 0x2F) });
    lib.add ("RANDOM PAN MOVING", "RANDOM", "The pan jumps somewhere new every line", "PAD, TEXTURE", 0, { fx (L ('X'), 0x28), hop() });
    lib.add ("CHANCE 50%", "RANDOM", "The note plays half the time (K80 on its first row)", "ANY SOUND", 1, { fx (L ('K'), 0x80, 0x40) });
    lib.add ("CHANCE 75%", "RANDOM", "The note plays three times in four", "ANY SOUND", 1, { fx (L ('K'), 0xC0, 0x40) });
    lib.add ("CHANCE 25%", "RANDOM", "The note plays a quarter of the time", "ANY SOUND", 1, { fx (L ('K'), 0x40, 0x40) });
    lib.add ("CHANCE RETRIG", "RANDOM", "A retrigger every two ticks, each there 40% of the time", "HAT, PERC, BREAK", 2, { fx2 (0xE, 0x90, L ('K'), 0x66), hop() });
    lib.add ("RANDOM OCTAVE UP", "RANDOM", "Sometimes jumps up an octave after two ticks", "LEAD, BASS", 2, { nt (0), fx (L ('K'), 0x80, V, 12) });
    lib.add ("RANDOM OCTAVE DOWN", "RANDOM", "Sometimes drops an octave after two ticks", "BASS", 2, { nt (0), fx (L ('K'), 0x80, V, -12) });
    lib.add ("RANDOM OCTAVE BOUNCE", "RANDOM", "Octave jumps that come and go at random every two ticks", "LEAD, ARP", 2, { fx (L ('K'), 0x80, V, 12), fx (L ('K'), 0x80, V, 0), hop() });
    lib.add ("GLITCH STUTTER", "RANDOM", "Random restarts and random places: a glitchy stutter", "BREAK, VOCAL", 1, { fx (L ('X'), 0x3A), fx2 (0xE, 0x90, L ('K'), 0x80), fx2 (0xE, 0x90, L ('K'), 0x80), fx (L ('X'), 0x34), hop (1) });
    lib.add ("GLITCH CRUSH", "RANDOM", "Random places, crushed: a broken-sampler glitch", "BREAK, VOCAL", 2, { fx2 (L ('X'), 0x3F, L ('Z'), 0x05), fx2 (L ('X'), 0x3F, L ('Z'), 0x07), hop() });
    lib.add ("GLITCH REVERSE", "RANDOM", "Random places, sometimes backwards", "BREAK, VOCAL", 2, { fx2 (L ('X'), 0x3F, L ('U'), 0x01), fx2 (L ('X'), 0x3F, L ('U'), 0x00), hop() });
    lib.add ("RANDOM ARP MINOR", "RANDOM", "A minor arpeggio with each note sometimes left out", "LEAD, BLEEPS", 2, { fx (L ('K'), 0xB0, V, 0), fx (L ('K'), 0xB0, V, 3), fx (L ('K'), 0xB0, V, 7), fx (L ('K'), 0xB0, V, 12), hop() });
    lib.add ("RANDOM BLEEPS", "RANDOM", "A random note within an octave every two ticks", "LEAD, BLEEPS, FM", 2, { fx (L ('X'), 0x0C), hop() });
}

// ------------------------------------------------------------------------------------------------ DUB (! throws, filters)
void dub (Lib& lib)
{
    lib.add ("DUB THROW HIT", "DUB", "Throws the first hit into the dub echo, full amount, to the next note (!F0)", "SNARE, STAB, VOCAL (TRACK)", 1, { fx (kCmdDub, 0xF0) });
    lib.add ("DUB THROW SHORT", "DUB", "A short throw: half amount for four lines (!84)", "SNARE, STAB (TRACK)", 1, { fx (kCmdDub, 0x84) });
    lib.add ("DUB THROW LONG", "DUB", "A long throw: most of the way for a bar (!CF... !C0 held)", "STAB, VOCAL, CHORD (TRACK)", 1, { fx (kCmdDub, 0xC0) });
    lib.add ("DUB THROW TAIL", "DUB", "The note plays dry, then its tail goes into the echo a line later", "STAB, CHORD (TRACK)", 0, { nt (0), fx (kCmdDub, 0xA2) });
    lib.add ("DUB THROW SOFT", "DUB", "A light touch of echo on every note (!42)", "ANY SOUND (TRACK)", 1, { fx (kCmdDub, 0x42) });
    lib.add ("DUB THROW EVERY OTHER", "DUB", "Throws on alternate notes of a held line pattern", "SNARE (TRACK)", 0, { fx (kCmdDub, 0xC1), R {}, fx (kCmdDub, 0x00), R {}, hop() });
    lib.add ("DUB FEEDBACK RIDE", "DUB", "Rides the echo's feedback up for the note (!0C)", "ANY SOUND (TRACK)", 1, { fx (kCmdDub, 0x0C) });
    lib.add ("DUB SIREN", "DUB", "A rising siren thrown into the echo", "SYNTH, SINE (TRACK)", 1, { fx (kCmdDub, 0xE0), fx (0x1, 0x06), hop (1) });
    lib.add ("DUB STAB FILTERED", "DUB", "A stab low-passed and thrown: the chord into the dub space", "CHORD, STAB (TRACK)", 1, { fx2 (kCmdDub, 0xC0, L ('L'), 0x70) });
    lib.add ("DUB SNARE SPACE", "DUB", "High-passed snare thrown long: the echo without the body", "SNARE (TRACK)", 1, { fx2 (kCmdDub, 0xE0, L ('H'), 0x40) });
    lib.add ("DUB FILTER CLOSE", "DUB", "The low-pass closes over a line: a dub fade into darkness", "CHORD, PAD, STAB", 1,
             { fx (L ('L'), 0xF0), fx (L ('L'), 0xC0), fx (L ('L'), 0xA0), fx (L ('L'), 0x80), fx (L ('L'), 0x68), fx (L ('L'), 0x54), fx (L ('L'), 0x44), fx (L ('L'), 0x38) });
    lib.add ("DUB FILTER OPEN", "DUB", "The low-pass opens over a line", "CHORD, PAD, STAB", 1,
             { fx (L ('L'), 0x38), fx (L ('L'), 0x44), fx (L ('L'), 0x54), fx (L ('L'), 0x68), fx (L ('L'), 0x80), fx (L ('L'), 0xA0), fx (L ('L'), 0xC0), fx (L ('L'), 0xF0) });
    lib.add ("DUB HIGH-PASS SWEEP", "DUB", "The high-pass climbs and falls: the classic dub mixer move", "CHORD, BREAK, PAD", 2,
             { fx (L ('H'), 0x10), fx (L ('H'), 0x30), fx (L ('H'), 0x50), fx (L ('H'), 0x70), fx (L ('H'), 0x50), fx (L ('H'), 0x30), hop() });
    lib.add ("DUB DOUBLE THROW", "DUB", "Two throws a line apart: the hit and its echo both into the dub (track notes)", "SNARE, STAB (TRACK)", 0, { fx (kCmdDub, 0xA1), fx2 (0xE, 0x90, kCmdDub, 0xC2, 0x28) });
    lib.add ("DUB RIDE DOWN", "DUB", "Starts the echo's feedback high and lets it fall over three lines (!0y)", "ANY SOUND (TRACK)", 0, { fx (kCmdDub, 0x0E), fx (kCmdDub, 0x0A), fx (kCmdDub, 0x06), fx (kCmdDub, 0x02) });
    lib.add ("DUB SKANK", "DUB", "The offbeat skank: cut short, high-passed, a little echo", "GUITAR, ORGAN, CHORD (TRACK)", 1, { fx2 (L ('H'), 0x30, kCmdDub, 0x31), nt (0), nt (0), fx (0xE, 0xC0) });
}

// ------------------------------------------------------------------------------------------------ REESE + MACRO (V / J, Y, T, 4xy)
void reese (Lib& lib)
{
    struct M { const char* name; std::vector<int> v; int glide; int speed; bool j; const char* desc; };
    const M list[] = {
        { "MACRO SWELL A", { 0x10, 0xF0 }, 0x30, 1, false, "AUTO A (V) glides from low to high over 48 ticks: a filter or drive swell" },
        { "MACRO SWELL B", { 0x10, 0xF0 }, 0x30, 1, true, "AUTO B (J) glides from low to high over 48 ticks" },
        { "MACRO DROP A", { 0xF0, 0x10 }, 0x18, 1, false, "AUTO A falls from high to low over 24 ticks" },
        { "MACRO WOBBLE A 1/4", { 0x20, 0xE0, 0x20, 0xE0 }, 0x06, 0, false, "AUTO A swings low-high every line: a quarter-note wobble at four lines a beat" },
        { "MACRO WOBBLE A 1/8", { 0x20, 0xE0 }, 0x03, 3, false, "AUTO A swings low-high every three ticks: a fast wobble" },
        { "MACRO WOBBLE B 1/4", { 0x30, 0xD0, 0x30, 0xD0 }, 0x06, 0, true, "AUTO B swings every line" },
        { "MACRO SAW A", { 0x10, 0x50, 0x90, 0xD0 }, 0x02, 0, false, "AUTO A climbs in four steps a line each, then drops: a saw" },
        { "MACRO STEPS A", { 0x40, 0xC0, 0x80, 0xF0, 0x20, 0xA0 }, 0x00, 0, false, "AUTO A jumps between six values, a line each: a stepped sequence" },
        { "MACRO RISE AND FALL A", { 0x10, 0xF0, 0x10 }, 0x18, 0, false, "AUTO A glides up over a line, then back down" },
        { "MACRO TRIPLET A", { 0x20, 0xA0, 0xE0 }, 0x04, 4, false, "AUTO A in a three-step pattern, four ticks each: a triplet movement" },
        { "MACRO REESE GROWL", { 0x30, 0xB0, 0x60, 0xE0 }, 0x08, 0, false, "AUTO A moving in an uneven growl, a line a step" },
        { "MACRO BOTH OPEN", { 0x20, 0xE0 }, 0x20, 1, false, "AUTO A opens, then AUTO B follows" } };
    for (const auto& m : list)
    {
        std::vector<R> r;
        for (size_t i = 0; i < m.v.size(); ++i)
        {
            const uint8_t c = L (m.j ? 'J' : 'V');
            r.push_back (m.glide ? fx2 (c, (uint8_t) m.v[i], L ('Y'), (uint8_t) m.glide) : fx (c, (uint8_t) m.v[i]));
        }
        if (std::string (m.name) == "MACRO BOTH OPEN") r.push_back (fx2 (L ('J'), 0xE0, L ('Y'), 0x20));
        if (std::string (m.name).find ("SWELL") == std::string::npos && std::string (m.name).find ("DROP") == std::string::npos && std::string (m.name) != "MACRO BOTH OPEN") r.push_back (hop());
        lib.add (m.name, "REESE + MACRO", std::string (m.desc) + " - learn the track's knob in the mixer first", "BASS, REESE (TRACK)", m.speed, r);
    }
    lib.add ("REESE DETUNE WOBBLE", "REESE + MACRO", "The micro-tune swings a little flat and sharp: a slow beating reese", "REESE, BASS, PAD", 0, { fx (L ('T'), 0x78), fx (L ('T'), 0x88), hop() });
    lib.add ("REESE DETUNE DRIFT", "REESE + MACRO", "Drifts slowly flat and back over four lines", "REESE, BASS, PAD", 0, { fx (L ('T'), 0x80), fx (L ('T'), 0x7A), fx (L ('T'), 0x74), fx (L ('T'), 0x7A), hop() });
    lib.add ("REESE SLOW VIBRATO", "REESE + MACRO", "A very slow, shallow vibrato: movement under a sustained reese", "REESE, BASS", 1, { fx (0x4, 0x12), hop() });
    lib.add ("REESE WARBLE", "REESE + MACRO", "A slow ramp-wave warble", "REESE, BASS", 1, { fx2 (0xE, 0x41, 0x4, 0x23), fx2 (0x4, 0x23, kCmdHop, 0x01) });
    lib.add ("REESE FILTER MOVE", "REESE + MACRO", "The low-pass moves through a four-line shape", "REESE, BASS", 0, { fx (L ('L'), 0x50), fx (L ('L'), 0x90), fx (L ('L'), 0x70), fx (L ('L'), 0xB0), hop() });
    lib.add ("REESE GRIT", "REESE + MACRO", "Overdrive building over four lines, then back", "REESE, BASS", 0, { fx (L ('O'), 0x20), fx (L ('O'), 0x60), fx (L ('O'), 0xA0), fx (L ('O'), 0x60), hop() });
    lib.add ("REESE OCTAVE GROWL", "REESE + MACRO", "Root and octave in turn every line with the filter moving", "REESE, BASS", 0, { fx (L ('L'), 0x60, V, 0), fx (L ('L'), 0xA0, V, 12), hop() });
    lib.add ("REESE TALK FILTER", "REESE + MACRO", "A resonant band-pass hopping between vowels a line each: a talking reese", "REESE, BASS", 0,
             { fx2 (L ('W'), 0x50, L ('Q'), 0xC0), fx (L ('W'), 0x90), fx (L ('W'), 0x60), fx (L ('W'), 0xB0), hop() });
    lib.add ("REESE STAB GATE", "REESE + MACRO", "The reese chopped into eighths with an accent on the first", "REESE, BASS", 0, { vo (0x40), vo (0x00), vo (0x30), vo (0x00), hop() });
    lib.add ("REESE OCTAVE SLIDE", "REESE + MACRO", "Holds three lines, then glides up an octave", "REESE, BASS", 0, { nt (0), nt (0), nt (0), fx (L ('G'), 0x06, V, 12), hop() });
    lib.add ("REESE CRUSH MOVE", "REESE + MACRO", "Bit-crush stepping down over four lines and back: a gritty movement", "REESE, BASS", 0, { fx (L ('Z'), 0x0C), fx (L ('Z'), 0x08), fx (L ('Z'), 0x06), fx (L ('Z'), 0x08), hop() });
    lib.add ("REESE PITCH DIP", "REESE + MACRO", "Dips a semitone on the last line of four: the neuro lurch", "REESE, BASS", 0, { nt (0), nt (0), nt (0), nt (-1), hop() });
}

// ------------------------------------------------------------------------------------------------ GARAGE (speed / UK)
void garage (Lib& lib)
{
    lib.add ("ORGAN STAB CHOP", "GARAGE", "The organ stab cut short and retriggered on the offbeat: speed-garage organ", "ORGAN, STAB", 0, { nt (0), fx (0xE, 0xC0), fx (0xE, 0x90), fx (0xE, 0xC0) });
    lib.add ("ORGAN STAB DOUBLE", "GARAGE", "Two short organ hits a line apart", "ORGAN, STAB", 0, { nt (0), fx (0xE, 0xC0), fx (0xE, 0x90, 0x30), fx (0xE, 0xC0) });
    lib.add ("2-STEP SHUFFLE", "GARAGE", "The note again on the shuffled sixteenth, two ticks late", "HAT, SHAKER, PERC", 0, { nt (0), fx (0xE, 0xD2), hop() });
    lib.add ("2-STEP SKIP HATS", "GARAGE", "Hats with skips and late ghosts: a garage hat groove", "HAT", 0,
             { e9 (0x40), fx2 (0xE, 0xD2, L ('K'), 0xA0, 0x20), e9 (0x30), R {}, e9 (0x40), fx2 (0xE, 0xD2, L ('K'), 0xA0, 0x20), R {}, e9 (0x28) });
    lib.add ("VOCAL CHOP UP 5TH", "GARAGE", "The chop, then a fifth up: a pitched vocal hook", "VOCAL CHOP", 0, { nt (0), nt (7), hop() });
    lib.add ("VOCAL CHOP OCTAVE", "GARAGE", "The chop and its octave in turn", "VOCAL CHOP", 0, { nt (0), nt (12), nt (0), nt (7), hop() });
    lib.add ("VOCAL CHOP STUTTER", "GARAGE", "The chop restarted on the off-sixteenths", "VOCAL CHOP", 0, { nt (0), e9(), nt (0), e9 (0x30), hop() });
    lib.add ("BASS OCTAVE SHORT", "GARAGE", "Root, octave, each cut short: a plucky garage bass", "BASS", 0, { fx (L ('N'), 0x03, V, 0), fx (L ('N'), 0x03, V, 12), hop() });
    lib.add ("BASS WOBBLE FILTER", "GARAGE", "A bass with the low-pass bouncing every line: the speed-garage wobble", "BASS", 0, { fx2 (L ('L'), 0x50, L ('Q'), 0xA0), fx2 (L ('L'), 0xC0, L ('Q'), 0xA0), hop() });
    lib.add ("BASS WOBBLE TRIPLET", "GARAGE", "The low-pass bounces three times a beat", "BASS", 4, { fx2 (L ('L'), 0x40, L ('Q'), 0xB0), fx2 (L ('L'), 0xD0, L ('Q'), 0xB0), fx2 (L ('L'), 0x70, L ('Q'), 0xB0), hop() });
    lib.add ("BASS DROP 5TH LINE", "GARAGE", "Holds a line then falls a fifth: the 4x4 garage bass move", "BASS", 0, { nt (0), nt (0), nt (-5), nt (-5), hop() });
    { std::vector<R> r { nt (0), nt (0), nt (0) }; glideTo (r, 12, 6, 1);
      lib.add ("BASS SLIDE UP", "GARAGE", "Holds three ticks, then slides up an octave over six", "BASS, SUB", 1, r); }
    lib.add ("SHAKER ACCENTS", "GARAGE", "A shaker with accents on the offbeat sixteenths", "SHAKER, HAT", 0, { e9 (0x20), e9 (0x30), e9 (0x40), e9 (0x30), hop() });
    lib.add ("CHORD STAB PUMP", "GARAGE", "A chord ducking every beat: the house / garage pump", "CHORD, STAB, PAD", 0, { vo (0x10), vo (0x30), vo (0x40), vo (0x38), hop() });
    lib.add ("CHORD STAB OFFBEAT", "GARAGE", "The chord only on the offbeats, cut short", "CHORD, STAB", 0, { vo (0x00), vo (0x00), fx (0xE, 0x90, 0x40), fx (0xE, 0xC0), hop() });
    lib.add ("PLUCK STAB DELAY", "GARAGE", "A stab and two quieter repeats a line apart (made with retriggers)", "STAB, PLUCK", 0, { vo (0x40), fx (0xE, 0xC0), fx (0xE, 0x90, 0x24), fx (0xE, 0xC0), fx (0xE, 0x90, 0x10), fx (0xE, 0xC0) });
    lib.add ("DEEP HOUSE CHORD FADE", "GARAGE", "A chord that fades over a beat with the low-pass closing", "CHORD, KEYS", 1,
             { fx (L ('L'), 0xE0, 0x40), fx (L ('L'), 0xC0, 0x38), fx (L ('L'), 0xA0, 0x30), fx (L ('L'), 0x88, 0x28), fx (L ('L'), 0x74, 0x20), fx (L ('L'), 0x64, 0x18) });
    lib.add ("BUMP PERC PITCH", "GARAGE", "A percussion hit with a quick pitch bump up and back", "PERC, TOM", 1, { nt (5), nt (2), nt (0) });
    lib.add ("PIANO STAB CHOP", "GARAGE", "A piano chord hit and cut, then a softer repeat: the garage piano stab", "PIANO, KEYS", 0, { nt (0), fx (0xE, 0xC0), R {}, fx (0xE, 0x90, 0x2C), fx (0xE, 0xC0) });
    lib.add ("MC VOCAL STUTTER", "GARAGE", "A vocal stuttered on the first two lines, then let go: the MC hype stutter", "VOCAL", 0, { nt (0), e9(), e9 (0x34), e9 (0x2C) });
    lib.add ("SPEED GARAGE BASS STEP", "GARAGE", "Root, octave, fifth, octave a line each: a bouncy speed-garage bass", "BASS, REESE", 0, { nt (0), nt (12), nt (7), nt (12), hop() });
    lib.add ("GARAGE STAB SWING", "GARAGE", "A stab on the line and a swung echo two ticks late on the next", "STAB, CHORD", 0, { vo (0x40), fx2 (0xE, 0xD2, 0xE, 0x90, 0x24), hop() });
    lib.add ("DEEP HOUSE ORGAN BOUNCE", "GARAGE", "The organ's octave on the offbeat, short", "ORGAN, KEYS", 0, { fx (L ('N'), 0x02, V, 0), fx (L ('N'), 0x02, V, 12), hop() });
    lib.add ("SUB KICK TAIL", "GARAGE", "Lets the sub ring a line, then cuts it", "SUB, 808", 0, { nt (0), nt (0), fx (0xE, 0xC0) });
}

// ------------------------------------------------------------------------------------------------ TRACKER CLASSIC
void tracker (Lib& lib)
{
    lib.add ("OCTAVE BOUNCE (A LINE A ROW)", "TRACKER CLASSIC", "The note and its octave, a line each", "BASS, LEAD", 0, { nt (0), nt (12), hop() });
    lib.add ("FILTER PLUCK", "TRACKER CLASSIC", "The low-pass closes in six ticks: any sound plucked", "SYNTH, PAD, BASS", 1,
             { fx (L ('L'), 0xF0), fx (L ('L'), 0xC0), fx (L ('L'), 0x98), fx (L ('L'), 0x78), fx (L ('L'), 0x60), fx (L ('L'), 0x50) });
    lib.add ("PAN SWEEP", "TRACKER CLASSIC", "Left to right and back, three ticks a step", "PAD, PERC, FX", 3,
             { fx (0x8, 0x00), fx (0x8, 0x40), fx (0x8, 0x80), fx (0x8, 0xC0), fx (0x8, 0xFF), fx (0x8, 0xC0), fx (0x8, 0x80), fx (0x8, 0x40), hop() });
    lib.add ("CHIP LEAD", "TRACKER CLASSIC", "Straight for six ticks, then a fast narrow vibrato: the chiptune lead", "SQUARE, CHIP LEAD", 1,
             { nt (0), nt (0), nt (0), nt (0), nt (0), nt (0), fx (0x4, 0x83), hop (6) });
    lib.add ("C64 OCTAVE ARP", "TRACKER CLASSIC", "Root, octave, two octaves every tick: the SID arpeggio", "SQUARE, CHIP", 1, { nt (0), nt (12), nt (24), hop() });
    lib.add ("C64 BASS SNAP", "TRACKER CLASSIC", "An octave up for a tick, then the note: the SID bass snap", "SQUARE BASS, CHIP", 1, { nt (12), nt (0) });
    lib.add ("SID DRUM", "TRACKER CLASSIC", "Noise-style pitch drop over a few ticks: the SID drum", "NOISE, SQUARE", 1, { nt (24), nt (12), nt (5), nt (0), nt (-7) });
    lib.add ("AMIGA SNARE RETRIG", "TRACKER CLASSIC", "The snare again on the third tick: the ProTracker E93", "SNARE", 1, { nt (0), nt (0), e9 (0x30) });
    lib.add ("NOTE CUT STAB", "TRACKER CLASSIC", "Cut on the second tick: a tight ProTracker stab (EC1)", "STAB, CHORD, PERC", 1, { nt (0), fx (0xE, 0xC0) });
    lib.add ("NOTE DELAY SWING", "TRACKER CLASSIC", "The note three ticks late (ED3 in a row)", "ANY SOUND", 6, { fx (0xE, 0xD3) });
    lib.add ("FINE BEND UP", "TRACKER CLASSIC", "Nudges the pitch up a little every row (E11): a slow upward drift", "LEAD, PAD", 2, { fx (0xE, 0x12), hop() });
    lib.add ("FINE BEND DOWN", "TRACKER CLASSIC", "Nudges the pitch down a little every row (E22)", "LEAD, PAD", 2, { fx (0xE, 0x22), hop() });
    lib.add ("COARSE PAN ROUND", "TRACKER CLASSIC", "E8 coarse pan steps round the stereo", "PERC, FX", 2, { fx (0xE, 0x80), fx (0xE, 0x84), fx (0xE, 0x88), fx (0xE, 0x8C), fx (0xE, 0x8F), fx (0xE, 0x8C), fx (0xE, 0x88), fx (0xE, 0x84), hop() });
    lib.add ("FINE VOLUME PULSE", "TRACKER CLASSIC", "EA / EB nudges: the level pulses gently", "PAD, KEYS", 2, { fx (0xE, 0xB4), fx (0xE, 0xB4), fx (0xE, 0xA4), fx (0xE, 0xA4), hop() });
    lib.add ("PORTA BASS", "TRACKER CLASSIC", "An octave up, then a 3xx glide down to the note, three semitones a tick", "BASS", 1,
             { nt (12), fx (0x3, 0x30, V, 0), fx (0x3, 0x30, V, 0), fx (0x3, 0x30, V, 0), fx (0x3, 0x30, V, 0) });
    lib.add ("8-BIT STEP DOWN", "TRACKER CLASSIC", "Crushes from 8 to 3 bits over the note", "ANY SOUND", 2, { fx (L ('Z'), 0x08), fx (L ('Z'), 0x07), fx (L ('Z'), 0x06), fx (L ('Z'), 0x05), fx (L ('Z'), 0x04), fx (L ('Z'), 0x03) });
    lib.add ("ECHO BY RETRIGGER", "TRACKER CLASSIC", "A tracker echo: the note again a line later, quieter, twice", "STAB, LEAD", 0, { vo (0x40), fx (0xE, 0x90, 0x20), fx (0xE, 0x90, 0x10) });
    lib.add ("NES PULSE ARP", "TRACKER CLASSIC", "Root, fourth, octave every tick: a bright console arpeggio", "SQUARE, CHIP", 1, { nt (0), nt (5), nt (12), hop() });
    lib.add ("GAMEBOY BLIP", "TRACKER CLASSIC", "Up an octave and a fifth, a tick each, then the note, short", "SQUARE, CHIP", 1, { nt (19), nt (12), nt (0), fx (0xE, 0xC0) });
    lib.add ("SCREAMTRACKER SLIDE", "TRACKER CLASSIC", "A quick slide down then back up: the S3M lead flourish", "LEAD", 1, { fx (0x2, 0x10), fx (0x2, 0x10), fx (0x1, 0x10), fx (0x1, 0x10) });
    lib.add ("AMIGA BASS PLUCK", "TRACKER CLASSIC", "Full then quickly down to half, with a little low-pass: the 8-bit sample bass", "BASS", 1, { fx (L ('L'), 0xD0, 0x40), fx (L ('L'), 0xA0, 0x30), fx (L ('L'), 0x90, 0x20) });
    lib.add ("DEMO SCENE ECHO PAN", "TRACKER CLASSIC", "The note again twice, quieter, left then right: a ping-pong echo by hand", "LEAD, STAB", 0, { fx (0x8, 0x80, 0x40), fx2 (0xE, 0x90, 0x8, 0x20, 0x24), fx2 (0xE, 0x90, 0x8, 0xE0, 0x14) });
    lib.add ("CHIP DRUM SNARE", "TRACKER CLASSIC", "Pitch drop with a crush: a chip-tune snare from noise", "NOISE", 1, { fx2 (L ('Z'), 0x04, 0x0, 0x00, V, 12), nt (5), nt (0), fx (0xE, 0xC0) });
    lib.add ("TRACKER CHORD STAB", "TRACKER CLASSIC", "Root, fifth, octave every tick for a line, then cut", "STAB, CHORD", 1, { nt (0), nt (7), nt (12), nt (0), nt (7), nt (12), fx (0xE, 0xC0) });
}

// ------------------------------------------------------------------------------------------------ FILTER (L / H / W, Q)
void filters (Lib& lib)
{
    struct F { const char* name; uint8_t c; std::vector<int> v; int q; int speed; const char* desc; };
    const F list[] = {
        { "LP PLUCK FAST", 'L', { 0xF0, 0x90, 0x60, 0x48, 0x40 }, 0x40, 1, "The low-pass snaps shut in five ticks" },
        { "LP PLUCK RESONANT", 'L', { 0xF0, 0xB0, 0x80, 0x60, 0x50, 0x48 }, 0xC0, 1, "A resonant low-pass pluck: the acid bloop" },
        { "LP PLUCK SLOW", 'L', { 0xF0, 0xD0, 0xB0, 0x98, 0x84, 0x74, 0x68, 0x60 }, 0x60, 2, "A slower low-pass decay" },
        { "LP OPEN SLOW", 'L', { 0x40, 0x50, 0x60, 0x70, 0x80, 0x90, 0xA0, 0xB0, 0xC0, 0xD0, 0xE0, 0xF0 }, 0x60, 0, "The low-pass opens over twelve lines: a build" },
        { "LP OPEN FAST", 'L', { 0x30, 0x60, 0x90, 0xC0, 0xF0 }, 0x80, 1, "The low-pass opens in five ticks: a soft attack" },
        { "LP ZAP", 'L', { 0xFF, 0x40, 0xFF, 0x40 }, 0xE0, 1, "The resonant low-pass flicks shut twice: a zap" },
        { "LP STEPS ACID", 'L', { 0x50, 0xA0, 0x70, 0xD0 }, 0xD0, 0, "Four cutoffs a line each, resonant: an acid filter sequence" },
        { "LP WAH STEPS", 'L', { 0x60, 0xB0, 0x60, 0xB0 }, 0xA0, 2, "A resonant low-pass rocking every two ticks: auto-wah" },
        { "HP RISE", 'H', { 0x00, 0x20, 0x40, 0x60, 0x80, 0xA0, 0xC0, 0xE0 }, 0x40, 0, "The high-pass climbs over eight lines: thinning out for a drop" },
        { "HP FALL", 'H', { 0xE0, 0xC0, 0xA0, 0x80, 0x60, 0x40, 0x20, 0x00 }, 0x40, 0, "The high-pass falls back over eight lines: the bass returns" },
        { "HP THIN", 'H', { 0x70 }, 0x30, 1, "High-passed for the whole note: no low end" },
        { "HP SNAP", 'H', { 0xA0, 0x60, 0x30, 0x00 }, 0x60, 1, "Starts thin, the low end arrives after four ticks" },
        { "BP TALK", 'W', { 0x40, 0x80, 0x60, 0xA0, 0x50, 0x90 }, 0xC0, 2, "The band-pass hops around: a talking filter" },
        { "BP SWEEP UP", 'W', { 0x20, 0x40, 0x60, 0x80, 0xA0, 0xC0, 0xE0 }, 0xA0, 1, "The band-pass sweeps up" },
        { "BP SWEEP DOWN", 'W', { 0xE0, 0xC0, 0xA0, 0x80, 0x60, 0x40, 0x20 }, 0xA0, 1, "The band-pass sweeps down" },
        { "BP TELEPHONE", 'W', { 0x90 }, 0x60, 1, "A narrow band-pass: the telephone sound" },
        { "BP VOWEL WOBBLE", 'W', { 0x50, 0x90 }, 0xD0, 3, "The band-pass between two vowels every three ticks" },
        { "LP DUCK OPEN", 'L', { 0x50, 0x70, 0x90, 0xB0, 0xD0, 0xF0 }, 0x40, 0, "Starts muffled and opens across six lines, as a filter pump" },
        { "LP DARK HOLD", 'L', { 0x58 }, 0x20, 1, "A dark, gentle low-pass for the whole note" },
        { "LP SCREAM", 'L', { 0x70, 0x78, 0x80, 0x88, 0x90, 0x98 }, 0xFF, 1, "A screaming resonance creeping upwards" } };
    for (const auto& f : list)
    {
        std::vector<R> r;
        for (size_t i = 0; i < f.v.size(); ++i) r.push_back (i == 0 ? fx2 (L (f.c), (uint8_t) f.v[i], L ('Q'), (uint8_t) f.q) : fx (L (f.c), (uint8_t) f.v[i]));
        const std::string n (f.name);
        if (n == "LP WAH STEPS" || n == "BP TALK" || n == "BP VOWEL WOBBLE" || n == "LP STEPS ACID") r.push_back (hop());
        lib.add (f.name, "FILTER", f.desc, "SYNTH, BASS, BREAK", f.speed, r);
    }
}

// ------------------------------------------------------------------------------------------------ DRUM DESIGN
void drums (Lib& lib)
{
    lib.add ("KICK PITCH PUNCH", "DRUM DESIGN", "Two octaves down to the note in four ticks: a punchy kick from any sine or tom", "SINE, TOM, KICK", 1, { nt (24), nt (12), nt (4), nt (0) });
    lib.add ("KICK LONG BOOM", "DRUM DESIGN", "An octave down over eight ticks: a boomy 808 kick", "SINE, 808", 1, { nt (12), nt (9), nt (7), nt (5), nt (3), nt (2), nt (1), nt (0) });
    lib.add ("KICK CLICK", "DRUM DESIGN", "Three octaves up for a tick: the click on top of a kick", "SINE, KICK", 1, { nt (36), nt (12), nt (0) });
    lib.add ("SNARE BODY CUT", "DRUM DESIGN", "Cuts a long snare after two ticks: a tight crack", "SNARE", 1, { nt (0), nt (0), fx (0xE, 0xC0) });
    lib.add ("SNARE TAIL ONLY", "DRUM DESIGN", "Starts the snare a quarter in: just the tail", "SNARE", 1, { fx (L ('P'), 0x40) });
    lib.add ("TOM DROP", "DRUM DESIGN", "A tom falling a fifth: the synth tom", "TOM, SINE", 1, { nt (7), nt (4), nt (2), nt (1), nt (0), nt (-1), nt (-2) });
    lib.add ("CRUSHED HIT", "DRUM DESIGN", "Crushed to 4 bits: a lo-fi hit", "ANY DRUM", 1, { fx (L ('Z'), 0x04) });
    lib.add ("DRIVEN HIT", "DRUM DESIGN", "Hard overdrive: a distorted hit", "KICK, SNARE", 1, { fx (L ('O'), 0xD0) });
    lib.add ("REVERSE HIT", "DRUM DESIGN", "The hit backwards: a swell into the beat", "SNARE, CYMBAL, CLAP", 1, { fx (L ('U'), 0x01) });
    lib.add ("CLAP SPREAD", "DRUM DESIGN", "Three quick hits a tick apart: a spread clap from one hit", "CLAP, SNARE", 1, { vo (0x30), e9 (0x34), e9 (0x40) });
    lib.add ("RIM PITCH UP", "DRUM DESIGN", "A rim an octave up, short", "RIM, CLICK", 1, { nt (12), nt (12), fx (0xE, 0xC0) });
    lib.add ("BELL HIT", "DRUM DESIGN", "Root and fifth a tick apart, held: a cowbell-ish hit from a tone", "SQUARE, TONE", 1, { nt (0), fx (0x0, 0x70) });
    lib.add ("SNARE PITCH DROP", "DRUM DESIGN", "The snare starts a minor third up and drops in three ticks: a tuned, snappy snare", "SNARE", 1, { nt (3), nt (2), nt (1), nt (0) });
    lib.add ("HAT TIGHTEN", "DRUM DESIGN", "The hat high-passed and cut short: a tiny closed hat", "HAT, CYMBAL", 1, { fx (L ('H'), 0x80), fx (0xE, 0xC0) });
    lib.add ("KICK SUB TAIL", "DRUM DESIGN", "The kick low-passed after its attack: a clean sub tail", "KICK, 808", 1, { nt (0), nt (0), fx (L ('L'), 0x40) });
    lib.add ("ZAP TOM", "DRUM DESIGN", "An octave and a half down in six ticks with a resonant filter", "TOM, SINE, SYNTH", 1,
             { fx2 (L ('L'), 0xC0, L ('Q'), 0x90, V, 18), nt (10), nt (5), nt (2), nt (1), nt (0) });
}

std::vector<TableFactoryPreset> build()
{
    Lib lib;
    arpeggios (lib); shimmer (lib); pitch (lib); vibrato (lib); tremolo (lib); volume (lib); retrigger (lib); amen (lib); apache (lib);
    breakTricks (lib); ghosts (lib); randomTables (lib); dub (lib); reese (lib); garage (lib); tracker (lib); filters (lib); drums (lib);
    return std::move (lib.v);
}
} // namespace

bool TableFactoryPreset::usesNewCommands() const
{
    for (const auto& r : table.rows)
        if (tableCommandIsNew (r.cmd, r.param) || tableCommandIsNew (r.cmd2, r.param2)) return true;
    return false;
}

const std::vector<TableFactoryPreset>& tableFactoryPresets()
{
    static const std::vector<TableFactoryPreset> all = build();
    return all;
}

const std::vector<std::string>& tableFactoryCategories()
{
    static const std::vector<std::string> cats (std::begin (kCats), std::end (kCats));
    return cats;
}
} // namespace prv
