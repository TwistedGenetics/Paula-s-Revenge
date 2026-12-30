// Paula's Revenge - (item 34) TWISTED DRUM LAB: its file, kits and patterns on disk, exports to the tracker heard against the live instrument, room and refusals, the bounce
#include <JuceHeader.h>
#include "../Source/SongFile.h"
#include "../Source/engine/DrumLabOps.h"
#include "../Source/engine/BuiltinSynths.h"
#include "../Source/engine/SongOps.h"
#include "../Source/engine/ModuleIO.h"
#include <cstring>
#include <random>
using namespace prv;
static int failed = 0, checks = 0; static juce::StringArray bad;
static void check (const char* what) { ++checks; if (! bad.isEmpty()) ++failed; std::printf ("%s %s%s\n", bad.isEmpty() ? "PASS" : "FAIL", what, bad.isEmpty() ? "" : (" - WRONG: " + bad.joinIntoString ("; ")).toRawUTF8()); bad.clear(); }
constexpr int LAB = 20;
static Instrument drum (int k) { Instrument in; const int len = 700 + 300 * k; std::mt19937 g ((unsigned) k); for (int i = 0; i < len; ++i) in.data.push_back ((int16_t) (15000 * std::sin (i * (0.03 + 0.02 * k)) * std::exp (-i / (200.0 + 60 * k)) + (k % 3 == 1 ? (int) (g() % 6000) - 3000 : 0))); in.volume = 50 - k; in.amigaPan = false; in.name = "DRUM " + std::to_string (k); return in; }
static DrumKit& kit (Song& s) { return *s.instruments[LAB].kit.get(); }
static std::unique_ptr<Song> song (int lanes = 6)
{
    auto s = std::make_unique<Song>(); s->numTracks = 8; s->blocks.assign (2, Block {}); for (auto& b : s->blocks) b.lines = 32; s->sequence = { 0, 1 }; s->tempo = 174; makeDrumLab (s->instruments[LAB]); auto& k = kit (*s); std::mt19937 g (3);
    for (int l = 0; l < lanes; ++l)
    {
        auto in = drum (l); if (l == 1) { in.volEnv = { true, 0.001f, 0.06f, 0.0f, 0.02f }; in.filter = FilterType::LowPass; in.cutoff = 2500; in.filterEnvAmount = 3; } k.setLane (l, in, in.name);
        if (l == 2) { auto& me = k.song.instruments[2]; initFxSlot (k.song.mixer.inst[2][0], FxType::Filter); me.bank.p = std::make_unique<ModBank>(); auto& m = me.bank.p->src[0]; m.source = ModSource::Lfo; m.route[0].target = kModInstStripBase + 2; m.route[0].param = 0; m.route[0].amount = -0.7f; }
        for (int t = 0; t < 32; ++t) if (g() % 4 == 0) { DrumStep st; st.vel = (uint8_t) (30 + g() % 98); st.pitch = (int8_t) ((int) (g() % 9) - 4); const int w = (int) (g() % 6); if (w == 0 && l != 1) { st.hits = 3; } else if (w == 1) { st.late = g() % 2 ? 3 : 2; st.vel = 127; } else if (w == 2) { st.cmd = 0xA; st.param = 3; } k.pattern[0].at (l, t) = st; }
    }
    k.compileAll(); return s;
}
static std::vector<float> play (const Song& s, int samples)
{
    auto p = std::make_unique<Player>(); p->options.crunch8ch = false; p->setSampleRate (48000); p->synths().factory = [] (int, const Instrument& in, double sr) { return createBuiltinSynth (in, sr); }; p->setSong (&s); p->synths().syncNow (s, 48000); p->mixer().syncEffectsNow (s.mixer); p->forceMixPath = true; p->playBlock (0);
    std::vector<float> l ((size_t) samples), r ((size_t) samples); for (int d = 0; d < samples; d += 512) p->render (l.data() + d, r.data() + d, std::min (512, samples - d)); l.insert (l.end(), r.begin(), r.end()); return l;
}
static double apart (const std::vector<float>& a, const std::vector<float>& b) { double w = 0; for (size_t i = 0; i < std::min (a.size(), b.size()); ++i) w = std::max (w, (double) std::abs (a[i] - b[i])); return w; }
static double peak (const std::vector<float>& a) { double w = 0; for (float v : a) w = std::max (w, (double) std::abs (v)); return w; }

int main()
{
    const int second = 48000;
    // 1. the song file
    {
        auto s = song(); auto& k = kit (*s); k.change = DrumChange::PatternEnd; k.mute = 0x8001; k.solo = 0; k.pattern[7].setBars (8); k.pattern[7].at (15, 127).vel = 1; k.compileAll(); s->blocks[0].at (0, 0) = { 37, LAB + 1, 0, 0 };
        const auto d = writeSong (*s); auto b = std::make_unique<Song>(); juce::String e; if (! readSong (d.getData(), d.getSize(), *b, e)) bad.add ("round trip: " + e); else { if (writeSong (*b) != d) bad.add ("written again it differs"); auto& q = kit (*b); if (! (q.pattern == k.pattern) || q.change != k.change || q.mute != k.mute || q.song.instruments[3].data != k.song.instruments[3].data) bad.add ("what came back"); if (apart (play (*s, second * 3), play (*b, second * 3)) != 0) bad.add ("it plays differently"); }
        if (songLevel (*s) != kSongLevelDrumLab || songFileVersion (d.getData(), d.getSize()) != 43) bad.add ("its level");
        auto plain = std::make_unique<Song>(); plain->instruments[0] = drum (0); const auto was = writeSong (*plain); makeDrumLab (plain->instruments[5]); plain->instruments[5] = Instrument {}; if (writeSong (*plain) != was) bad.add ("a song without a lab isn't what it was");
        // damaged: each byte of the chunk's head and patterns, with the checksum put right; and cut short. None opens as another kit
        juce::MemoryBlock raw; { juce::MemoryInputStream in (d, false); juce::GZIPDecompressorInputStream gz (in); gz.readIntoMemoryBlock (raw); } int at = -1; for (int i = 0; i + 4 < (int) raw.getSize() && at < 0; ++i) if (std::memcmp ((const char*) raw.getData() + i, "DLAB", 4) == 0) at = i;
        if (at < 0) bad.add ("no DLAB"); else
        {
            const int body = at + 13, len = (int) juce::ByteOrder::bigEndianInt ((const char*) raw.getData() + at + 5); auto opens = [&] (juce::MemoryBlock m, bool crc) { if (crc) { auto* c = static_cast<char*> (m.getData()); const auto v = juce::ByteOrder::swapIfLittleEndian (songChunkCrc (c + body, (size_t) len)); std::memcpy (c + at + 9, &v, 4); } juce::MemoryOutputStream o; { juce::GZIPCompressorOutputStream gz (o, 1); gz.write (m.getData(), m.getSize()); } auto x = std::make_unique<Song>(); juce::String w; return readSong (o.getData(), o.getDataSize(), *x, w); };
            if (! opens (raw, true)) bad.add ("PLANTED: the undamaged one must open"); int n = 0; for (int i = 0; i < len; i += i < 40 ? 1 : len / 60 + 1) { juce::MemoryBlock m (raw); static_cast<char*> (m.getData())[body + i] ^= 0x5a; n += opens (m, false); } if (n > 0) bad.add (juce::String (n) + " damaged ones opened");
            for (int i : { 0, 1, 2, 3, 8 }) { juce::MemoryBlock m (raw); static_cast<char*> (m.getData())[body + i] ^= 0x5a; if (opens (m, true)) bad.add ("a wrong head opened: byte " + juce::String (i)); }
        }
        const auto f = juce::File::createTempFile (".prvkit"), p = juce::File::createTempFile (".prvpat"); DrumKit got; DrumPattern pat; if (! saveKitFile (k, f, e) || ! loadKitFile (f, got, e) || ! (got.pattern == k.pattern) || got.song.instruments[1].data != k.song.instruments[1].data || got.song.mixer.inst[2][0].type != FxType::Filter || ! got.song.instruments[2].bank) bad.add ("a kit file: " + e);
        if (! savePatternFile (k.pattern[0], p, e) || ! loadPatternFile (p, pat, e) || ! (pat == k.pattern[0])) bad.add ("a pattern file: " + e); if (loadKitFile (p, got, e) || loadPatternFile (f, pat, e)) bad.add ("one opened as the other");
        // a saved instrument, a copy, an older build's MOD
        if (! saveInstrumentFile (*s, LAB, f, e)) bad.add ("saved as an instrument"); InstrumentFile inf; if (! loadInstrumentFile (f, inf, e) || ! inf.instrument.isDrumLab() || ! (inf.instrument.kit.get()->pattern == k.pattern)) bad.add ("and opened: " + e); f.deleteFile(); p.deleteFile();
    }
    // (PW.13) FOLLOW SONG GROOVE (DLGR) and late notes at their level (NVOL, NEW-105): written only when on or used, back as saved; a file without them is straight, and legacy where it has such notes
    {
        juce::String e; auto s = song(); const auto was = writeSong (*s); s->drumLabGroove = true; const auto d = writeSong (*s); auto b = std::make_unique<Song>(); if (d == was || ! readSong (d.getData(), d.getSize(), *b, e) || ! b->drumLabGroove || writeSong (*b) != d || songLevel (*s) != kSongLevelPw13) bad.add ("the groove switch: " + e); if (! readSong (was.getData(), was.getSize(), *b, e) || b->drumLabGroove) bad.add ("an older song follows the groove");
        s = std::make_unique<Song>(); const auto plain = writeSong (*s); s->drumLabGroove = true; if (writeSong (*s) != plain) bad.add ("a song without a lab is saved with its groove switch"); s->drumLabGroove = false;
        s->grooveKind = 1; s->blocks[0].at (3, 0) = { 37, 1, 0xC, 0x20 }; s->lateLevelLegacy = true; const auto old = writeSong (*s); if (! readSong (old.getData(), old.getSize(), *b, e) || ! b->lateLevelLegacy || writeSong (*b) != old || songLevel (*s) != 43) bad.add ("a song saved before keeps its late notes' level: " + e);
        s->lateLevelLegacy = false; const auto now = writeSong (*s); if (now == old || ! readSong (now.getData(), now.getSize(), *b, e) || b->lateLevelLegacy || writeSong (*b) != now || songLevel (*s) != kSongLevelPw13) bad.add ("a corrected one: " + e);
    }
    // (PW.13) a roll of more hits, of another length, or that fades: layout 3, only then
    for (int what = 0; what < 3; ++what)
    {
        auto s = song(); auto& k = kit (*s); const auto was = writeSong (*s); const auto keep = k.pattern[0]; auto& t = k.pattern[0].at (0, 0); t = {}; t.vel = 99; t.hits = (uint8_t) (what == 0 ? 7 : 4); if (what == 1) t.over = 3; if (what == 2) t.shape (99, 12); k.compileAll(); juce::String e; const auto at = "PW.13 data " + juce::String (what);
        const auto d = writeSong (*s); auto b = std::make_unique<Song>(); if (! readSong (d.getData(), d.getSize(), *b, e) || writeSong (*b) != d || ! (kit (*b).pattern == k.pattern) || songLevel (*s) != kSongLevelPw13) bad.add (at + ": " + e);
        const auto f = juce::File::createTempFile (".prvkit"); DrumKit got; if (! saveKitFile (k, f, e) || ! loadKitFile (f, got, e) || ! (got.pattern == k.pattern)) bad.add (at + " as a kit: " + e); DrumPattern p; if (! savePatternFile (k.pattern[0], f, e) || ! loadPatternFile (f, p, e) || ! (p == k.pattern[0])) bad.add (at + " as a pattern: " + e); f.deleteFile();
        k.pattern[0] = keep; k.compileAll(); if (writeSong (*s) != was) bad.add (at + " taken out again, it isn't the file it was");
        juce::MemoryBlock raw; { juce::MemoryInputStream in (d, false); juce::GZIPDecompressorInputStream gz (in); gz.readIntoMemoryBlock (raw); } bool three = false; for (int i = 0; i + 4 < (int) raw.getSize(); ++i) three = three || std::memcmp ((const char*) raw.getData() + i, "DLB3", 4) == 0; if (! three) bad.add (at + ": no DLB3, so PW.12 would call it damaged");
    }
    // (PW.12) a one-bar pattern, a roll over steps, a role: only then the new layout, back as saved; an earlier build refuses the song as newer, never as damaged
    {
        for (int what = 0; what < 3; ++what)
        {
            auto s = song(); auto& k = kit (*s); const auto was = writeSong (*s); if (songLevel (*s) != kSongLevelDrumLab) bad.add ("an ordinary lab needs PW.12"); if (what == 0) k.pattern[3].setBars (1); else if (what == 1) { auto& t = k.pattern[0].at (0, 0); t = {}; t.vel = 99; t.hits = 4; t.over = 2; } else k.role[1] = DrumRole::Snare; k.compileAll(); juce::String e;
            const auto d = writeSong (*s); auto b = std::make_unique<Song>(); if (! readSong (d.getData(), d.getSize(), *b, e) || writeSong (*b) != d || ! (kit (*b).pattern == k.pattern) || kit (*b).role != k.role || songLevel (*s) != kSongLevelPw12) bad.add ("PW.12 data " + juce::String (what) + ": " + e);
            const auto f = juce::File::createTempFile (".prvkit"); DrumKit got; if (! saveKitFile (k, f, e) || ! loadKitFile (f, got, e) || ! (got.pattern == k.pattern) || got.role != k.role) bad.add ("... as a kit file: " + e); DrumPattern p; if (! savePatternFile (k.pattern[what == 0 ? 3 : 0], f, e) || ! loadPatternFile (f, p, e) || ! (p == k.pattern[what == 0 ? 3 : 0])) bad.add ("... as a pattern file: " + e); f.deleteFile();
            if (what == 0) k.pattern[3].setBars (2); else if (what == 1) k.pattern[0] = kit (*song()).pattern[0]; else k.role[1] = DrumRole::FromName; k.compileAll(); if (writeSong (*s) != was) bad.add ("taken out again, it isn't the file it was");
            juce::MemoryBlock raw; { juce::MemoryInputStream in (d, false); juce::GZIPDecompressorInputStream gz (in); gz.readIntoMemoryBlock (raw); } int at = -1; for (int i = 0; i + 4 < (int) raw.getSize() && at < 0; ++i) if (std::memcmp ((const char*) raw.getData() + i, "DLB2", 4) == 0) at = i; if (at < 0) { bad.add ("no DLB2"); continue; } static_cast<char*> (raw.getData())[at + 3] = 'X';
            juce::MemoryOutputStream o; { juce::GZIPCompressorOutputStream gz (o, 1); gz.write (raw.getData(), raw.getSize()); } if (readSong (o.getData(), o.getDataSize(), *b, e) || ! e.contains ("newer version")) bad.add ("a build that doesn't know it: " + e);
        }
    }
    check ("a song with a lab reads back the same and plays the same; one without is byte for byte as before; damaged ones refused; kits, patterns and saved instruments on disk");
    // 1b. a lab without its kit, a lab in a lab: refused, and the second before anything of it is read; and the two new chunks of this level together
    {
        auto e = [] (const Song& q) { const auto d = writeSong (q); auto b = std::make_unique<Song>(); juce::String w; return readSong (d.getData(), d.getSize(), *b, w) ? juce::String ("OPENED") : w; };
        auto s = song(); if (e (*s) != "OPENED") bad.add ("PLANTED: a whole one must open"); s->instruments[LAB].kit = KitRef {}; if (const auto w = e (*s); ! w.contains ("its kit isn't in it") || ! w.contains ("15")) bad.add ("no kit at all: " + w);
        s = song(); makeDrumLab (kit (*s).song.instruments[9]); if (const auto w = e (*s); ! w.contains ("inside")) bad.add ("a lab in a lab: " + w); const auto f = juce::File::createTempFile (".prvkit"); juce::String w; DrumKit got; if (! saveKitFile (kit (*s), f, w) || loadKitFile (f, got, w) || ! w.contains ("inside")) bad.add ("the same as a kit file: " + w); f.deleteFile();
        if (e (*song()) != "OPENED") bad.add ("a good one after a refused one");
        for (int lab = 0; lab < 2; ++lab) for (int old = 0; old < 2; ++old) for (int notes = 0; notes < 2; ++notes)
        {
            auto q = song(); q->instruments[0] = drum (0); const int M = cmdLetter ('M'); if (lab) { q->blocks[0].at (0, 0) = { 37, LAB + 1, 0, 0 }; auto& p = kit (*q).pattern[0]; p.at (3, 8) = { 127, 0, 1, 0, (uint8_t) M, 0x20 }; p.at (3, 9) = { 127, 0, 1, 0, (uint8_t) M, 0xA0 }; kit (*q).compile (0); } else q->instruments[LAB] = Instrument {};
            if (notes) { q->blocks[0].at (4, 1) = { 37, 1, (uint8_t) M, 0x20 }; q->blocks[0].at (5, 1) = { 37, 1, (uint8_t) M, 0xA0 }; q->blocks[0].at (12, 1) = { 37, 1, 0xE, 0xD2, 0xC, 0x10 }; } q->noteTimingLegacy = q->lateLevelLegacy = old != 0;
            const auto d = writeSong (*q); auto b = std::make_unique<Song>(); const juce::String at = juce::String (lab ? "lab " : "no lab ") + (old ? "legacy " : "corrected ") + (notes ? "notes" : "no notes"); if (! readSong (d.getData(), d.getSize(), *b, w)) { bad.add (at + ": " + w); continue; }
            if (notes && b->noteTimingLegacy != (old != 0)) bad.add (at + ": the timing it was saved with"); if (writeSong (*b) != d) bad.add (at + ": written again it differs"); if (b->lateLevelLegacy != (lab && old)) bad.add (at + ": its late steps' level as saved"); if (songLevel (*q) != (lab && ! old ? kSongLevelPw13 : lab || (notes && ! old) ? kSongLevelPw11 : 43))   // (NEW-105: a late step's level, corrected)
                bad.add (at + ": level " + juce::String (songLevel (*q))); if (lab && kit (*b).song.noteTimingLegacy) bad.add (at + ": the lab on the old timing"); if (notes && apart (play (*q, 96000), play (*b, 96000)) != 0) bad.add (at + ": it plays differently");
        }
        // the lab's own late step before an early one: both heard, whatever its song's timing
        auto q = song (0); auto& k = kit (*q); k.setLane (0, drum (0), "D"); q->blocks[0].at (0, 0) = { 37, LAB + 1, 0, 0 }; const int M = cmdLetter ('M'); k.pattern[0].at (0, 4) = { 127, 0, 1, 0, (uint8_t) M, 0x20 }; k.compile (0); const auto a = play (*q, 60000); k.pattern[0].at (0, 5) = { 127, 0, 1, 0, (uint8_t) M, 0xA0 }; k.compile (0); const auto both = play (*q, 60000); k.pattern[0].at (0, 4) = {}; k.compile (0); const auto z = play (*q, 60000); double first = 0; const size_t line = (size_t) (48000 * 2.5 / 174 * 6); for (size_t i = 0; i < line * 47 / 10; ++i) first = std::max (first, (double) std::abs (a[i] - both[i])); if (first > 1e-6 || apart (both, z) < 0.05 || apart (both, a) < 0.05) bad.add ("the lab's late step before an early one: " + juce::String (first, 6));
    }
    check ("a lab without its kit and a lab in a lab are refused; with and without a lab, corrected and legacy, the note timing comes back as saved and plays the same; the lab itself on the corrected timing");
    // 2. written out on tracks of their own it is the live lab, heard
    for (int moved = 0; moved < 2; ++moved)   // (with a lane's LFO: the modulators step with the buffer, and the lab's buffers are cut at the song's ticks - -79 dB apart, as playing at another buffer size)
    {
        const double most = moved ? 5e-4 : 1e-5; auto live = song(), out = song(), far = song(); if (! moved) for (auto* q : { live.get(), out.get(), far.get() }) kit (*q).song.instruments[2].bank.p.reset(); live->blocks[0].at (0, 0) = { 37, LAB + 1, 0, 0 }; DrumExportAsk a; a.instrument = LAB; const auto plan = planDrumExport (*out, a); if (! plan.ok || plan.lanes.size() != 6 || plan.tracks.size() != 6 || plan.instruments[0] != 0) bad.add ("the plan: " + juce::String (plan.why.empty() ? "" : plan.why[0]));
        const auto before = writeSong (*out); if (! applyDrumExport (*out, a, plan)) bad.add ("not written"); if (! (kit (*out).pattern == kit (*live).pattern)) bad.add ("the lab itself changed"); const int one = (int) (32 * 48000 * 2.5 / 174 * 6) - 10; const auto x = play (*live, one), y = play (*out, one); const double w = apart (x, y); std::printf ("     live against 6 tracks: furthest apart %.6f of %.3f\n", w, peak (x)); if (w > most || peak (y) < 0.1) bad.add ("heard: apart " + juce::String (w, 5));
        if (moved) if (out->instruments[2].bank.get() == nullptr || out->instruments[2].bank.get()->src[0].route[0].target != kModInstStripBase + 2 || out->mixer.inst[2][0].type != FxType::Filter) bad.add ("its effect and modulation"); if (applyDrumExport (*out, a, plan)) bad.add ("an old plan written over a changed song"); juce::ignoreUnused (before);
        // the same with other numbers: what it moves is itself
        for (int i = 0; i < 9; ++i) far->instruments[(size_t) i] = drum (0); const auto pf = planDrumExport (*far, a); if (! applyDrumExport (*far, a, pf) || (moved && far->instruments[11].bank.get()->src[0].route[0].target != kModInstStripBase + 11) || apart (x, play (*far, one)) > most) bad.add ("into other slots");
    }
    check ("exported to separate tracks, a pattern sounds as the live lab does, sample for sample: hits together, velocity, pitch, rolls, delays, commands, filter, effect, modulation");
    // 3. a single track only when it can say it all
    {
        auto s = song (0); auto& k = kit (*s); Instrument t; for (int i = 0; i < 700; ++i) t.data.push_back ((int16_t) (12000 * std::sin (i * 0.3))); t.volume = 64; t.amigaPan = false; for (int l = 0; l < 3; ++l) { t.name = "T" + std::to_string (l); k.setLane (l, t, t.name); } auto& p = k.pattern[0]; p.at (0, 0).vel = 127; p.at (1, 4).vel = 90; p.at (2, 8).vel = 60; p.at (0, 12) = { 127, 0, 2, 0, 0, 0 }; p.at (1, 16) = { 127, 3, 1, 3, 0, 0 }; k.compile (0);
        DrumExportAsk a; a.instrument = LAB; a.how = DrumExport::SingleTrack; a.track = 3; auto live = std::make_unique<Song> (*s); live->blocks[0].at (0, 3) = { 37, LAB + 1, 0, 0 }; const auto plan = planDrumExport (*s, a); if (! plan.ok) bad.add ("refused: " + juce::String (plan.why[0]));
        auto o = std::make_unique<Song> (*s); if (! applyDrumExport (*o, a, plan)) bad.add ("not written"); const int one = (int) (32 * 48000 * 2.5 / 174 * 6) - 10; if (const double w = apart (play (*live, one), play (*o, one)); w > 1e-5) bad.add ("heard: apart " + juce::String (w, 5));
        auto refuse = [&] (const char* what, const char* word, std::function<void()> f) { const auto sv = std::make_unique<Song> (*s); f(); kit (*s).compile (0); const auto was = writeSong (*s); const auto q = planDrumExport (*s, a); auto c = std::make_unique<Song> (*s); juce::String all; for (auto& x : q.why) all << x << ". "; if (q.ok || ! all.contains (word) || applyDrumExport (*c, a, q) || writeSong (*c) != was) bad.add (juce::String (what) + ": " + all); *s = *sv; };   // (a kit moves when its song is copied over: looked up each time)
        refuse ("two at once", "SAME MOMENT", [&] { kit (*s).pattern[0].at (1, 0).vel = 90; }); refuse ("a tail cut", "SHORT", [&] { kit (*s).song.instruments[0].data.resize (3000); kit (*s).pattern[0].at (1, 1).vel = 90; }); refuse ("a roll of 4", "DIVIDE", [&] { kit (*s).pattern[0].at (0, 12).hits = 4; }); refuse ("three commands", "TWO COMMANDS", [&] { kit (*s).pattern[0].at (1, 16).vel = 80; kit (*s).pattern[0].at (1, 16).cmd = 0xA; kit (*s).pattern[0].at (1, 16).param = 1; });
        a.allowClose = true;   // (agreed to or not, one track is never nearly the same)
        refuse ("a delay with a volume on the old timing", "1/256", [&] { s->noteTimingLegacy = true; kit (*s).pattern[0].at (1, 16).late = 2; kit (*s).pattern[0].at (1, 16).vel = 80; }); refuse ("a roll with an envelope", "ENVELOPES", [&] { kit (*s).song.instruments[0].volEnv.on = true; });
        {   // (on the corrected timing EDx says it exactly; on tracks of their own the old one may still be agreed to)
            auto c = std::make_unique<Song> (*s); kit (*c).pattern[0].at (1, 16).late = 2; kit (*c).pattern[0].at (1, 16).vel = 80; kit (*c).compile (0); auto lv = std::make_unique<Song> (*c); lv->blocks[0].at (0, 3) = { 37, LAB + 1, 0, 0 }; auto b = a; b.allowClose = false; const auto q = planDrumExport (*c, b); if (! q.ok || q.close != 0 || ! applyDrumExport (*c, b, q)) bad.add ("a delay with a volume"); else if (const double w = apart (play (*lv, one), play (*c, one)); w > 1e-5) bad.add ("a delay with a volume, heard: " + juce::String (w, 5));
            auto o2 = std::make_unique<Song> (*s); o2->noteTimingLegacy = true; kit (*o2).pattern[0].at (1, 16).late = 2; kit (*o2).pattern[0].at (1, 16).vel = 80; kit (*o2).compile (0); b.how = DrumExport::SeparateTracks; auto q2 = planDrumExport (*o2, b); if (q2.ok || q2.close != 1) bad.add ("separate tracks, unasked"); b.allowClose = true; q2 = planDrumExport (*o2, b); if (! q2.ok || ! applyDrumExport (*o2, b, q2)) bad.add ("separate tracks, agreed to");
        }
        refuse ("the lab's own volume", "STAY IN THE LAB", [&] { s->instruments[LAB].volume = 40; }); refuse ("an envelope on a lane's knob", "STAY IN THE LAB", [&] { AutoLane l; l.target = kAutoInstrumentBase + LAB; l.param = dpCutoff; l.points = { { 0, 0.5f } }; s->blocks[0].lanes.push_back (l); }); refuse ("a layer on the track", "FOLLOWS TRACK", [&] { s->instruments[40] = t; s->instruments[40].layerFrom = 3; s->instruments[40].layerTrack = 6; }); refuse ("a TABLE", "SHORT", [&] { kit (*s).song.instruments[0].table.rows[1].cmd = 1; kit (*s).song.instruments[0].table.rows[1].param = 4; });
        refuse ("the next note on the track", "LAST DRUM SHORT", [&] { s->blocks[0].lines = 64; kit (*s).song.instruments[0].data.resize (6000); kit (*s).pattern[0].at (0, 31).vel = 127; s->blocks[0].at (32, 3).note = 40; });
        // every command there is, on one hit among other drums: written only where it sounds as the live lab
        int written = 0; for (int cmd = 0; cmd < 44; ++cmd) for (int par : { 0x02, 0x18, 0x47, 0x80, 0xC4 })
        {
            auto c = std::make_unique<Song> (*s); auto& st = kit (*c).pattern[0].at (1, 4); st.vel = 127; st.cmd = (uint8_t) cmd; st.param = (uint8_t) par; kit (*c).compile (0); const auto q = planDrumExport (*c, a); if (! q.ok) continue; ++written; auto lv = std::make_unique<Song> (*c); lv->blocks[0].at (0, 3) = { 37, LAB + 1, 0, 0 }; if (! applyDrumExport (*c, a, q)) bad.add ("command not written"); else if (const double w = apart (play (*lv, one), play (*c, one)); w > 1e-5) bad.add ("command " + juce::String (cmd) + " " + juce::String::toHexString (par) + " apart " + juce::String (w, 5));
        }
        if (written < 5) bad.add ("PLANTED: too few commands written: " + juce::String (written));
        refuse ("a note in the way", "HAS NOTES", [&] { s->blocks[0].at (31, 3).note = 40; }); refuse ("a command in the way", "HAS NOTES", [&] { s->blocks[0].at (30, 3).cmd = 0xC; }); refuse ("a short block", "LINES LONG", [&] { s->blocks[0].lines = 16; });
    }
    check ("a single track: written when it is faithful, and then the same sound; else refused with the reason and nothing changed");
    // 4. room: all of it or nothing
    {
        auto s = song(); DrumExportAsk a; a.instrument = LAB; for (int t = 0; t < 4; ++t) s->blocks[1].at (3, t).note = 40; auto p = planDrumExport (*s, a); if (p.ok || ! p.needsTracks || p.freeTracks != 4) bad.add ("4 tracks for 6"); const auto was = writeSong (*s); if (applyDrumExport (*s, a, p) || writeSong (*s) != was) bad.add ("it wrote part of it"); a.addTracks = true; p = planDrumExport (*s, a); if (! p.ok || p.newTracks != 10 || p.tracks.back() != 9) bad.add ("tracks added"); if (! applyDrumExport (*s, a, p) || s->numTracks != 10 || s->blocks[1].at (3, 0).note != 40) bad.add ("and written");
        auto f = song(); a.addTracks = false; for (int i = 0; i < kMaxInstruments; ++i) if (i != LAB && i > 3) f->instruments[(size_t) i].name = "TAKEN"; p = planDrumExport (*f, a); if (p.ok || ! p.needsInstruments || p.freeInstruments != 4) bad.add ("4 instruments for 6"); auto m = song(); kit (*m).mute = 3; p = planDrumExport (*m, a); if (! p.ok || p.lanes.size() != 4 || p.muted.size() != 2) bad.add ("muted lanes"); 
        auto b = song(); b->blocks[0].lines = 16; p = planDrumExport (*b, a); if (p.ok || ! p.needsLines) bad.add ("a short block"); a.lengthenBlock = true; p = planDrumExport (*b, a); if (! p.ok || p.newLines != 32 || ! applyDrumExport (*b, a, p) || b->blocks[0].lines != 32) bad.add ("made longer");
        // what only looks empty is left alone: a track set up, used or listened to; an instrument's number the song still names
        auto taken = [&] (const char* what, bool track, std::function<void (Song&)> set) { auto q = song(); DrumExportAsk x; x.instrument = LAB; set (*q); const auto pl = planDrumExport (*q, x); const auto& v = track ? pl.tracks : pl.instruments; if (std::find (v.begin(), v.end(), 0) != v.end() || v.size() != 6) bad.add (juce::String (what) + (track ? ": track 1 taken" : ": instrument 01 taken")); };
        taken ("a fader", true, [] (Song& q) { q.mixer.ch[0].volumeDb = -6; }); taken ("an insert", true, [] (Song& q) { initFxSlot (q.mixer.ch[0].inserts[5], FxType::Delay); }); taken ("a send", true, [] (Song& q) { q.mixer.ch[0].send[1] = 0.4f; }); taken ("an EQ", true, [] (Song& q) { auto& b = q.mixer.ch[0].eq.band[0]; b.used = b.on = true; b.gain = 6; }); taken ("a group", true, [] (Song& q) { q.mixer.trackDest[0] = 2; }); taken ("a name", true, [] (Song& q) { q.trackNames[0] = "BASS"; }); taken ("a pan", true, [] (Song& q) { q.trackPan[0] = 200; }); taken ("the duck", true, [] (Song& q) { q.mixer.duck.to |= 1; });
        taken ("an AUTO knob", true, [] (Song& q) { q.mixer.trackAuto[0][0].target = kAutoInstrumentBase + 50; q.mixer.trackAuto[0][0].param = 1; }); taken ("an envelope", true, [] (Song& q) { AutoLane l; l.target = kModStripBase; l.param = 0; l.points = { { 0, 0.5f } }; q.blocks[1].lanes.push_back (l); }); taken ("a modulator's route", true, [] (Song& q) { auto& m = q.mixer.mods.mod[0]; m.source = ModSource::Lfo; m.route[0].target = kModStripBase; m.route[0].param = 0; m.route[0].amount = 0.5f; }); taken ("a layer", true, [] (Song& q) { q.instruments[50] = drum (1); q.instruments[50].layerFrom = 7; q.instruments[50].layerTrack = 0; }); taken ("a note past a block's end", true, [] (Song& q) { q.blocks[1].at (40, 0).note = 40; q.numTracks = 8; });
        taken ("a leftover note", false, [] (Song& q) { q.blocks[1].at (3, 7) = { 40, 1, 0, 0 }; }); taken ("an envelope", false, [] (Song& q) { AutoLane l; l.target = kAutoInstrumentBase; l.param = 0; l.points = { { 0, 0.5f } }; q.blocks[1].lanes.push_back (l); }); taken ("a modulator that waits for its notes", false, [] (Song& q) { auto& m = q.mixer.mods.mod[0]; m.source = ModSource::Lfo; m.x.notesInstr = 0; });
        { auto q = song(); q->mixer.ch[8].volumeDb = -9; for (int t = 0; t < 8; ++t) q->blocks[1].at (3, t).note = 40; DrumExportAsk x; x.instrument = LAB; x.addTracks = true; const auto pl = planDrumExport (*q, x); if (! pl.ok || pl.newTracks != 15 || pl.tracks[0] != 9) bad.add ("an added track with an old fader is passed over"); q->blocks[1].at (2, 12).note = 40; if (planDrumExport (*q, x).ok) bad.add ("an added track with old notes on it"); auto g = song(); g->blocks[0].lines = 16; g->blocks[0].at (20, 2).note = 40; x.lengthenBlock = true; if (planDrumExport (*g, x).ok) bad.add ("a longer block with old notes in it"); }
        // the live note: no second kit, no note overwritten unasked
        auto l = song(); auto i1 = insertDrumPattern (*l, LAB, 3, 0, 8, 2); int kits = 0; insertDrumPattern (*l, LAB, 4, 0, 16, 2); for (auto& in : l->instruments) kits += (bool) in.kit; if (! i1.ok || kits != 1 || l->blocks[0].at (8, 2).note != 40 || l->blocks[0].at (16, 2).note != 41) bad.add ("put in"); i1 = insertDrumPattern (*l, LAB, 0, 0, 8, 2); if (i1.ok || ! i1.occupied || l->blocks[0].at (8, 2).note != 40) bad.add ("over a note, unasked"); if (! insertDrumPattern (*l, LAB, 0, 0, 8, 2, true).ok) bad.add ("and asked");
        // an instrument's sound into a lane: a copy
        auto c = song(); c->instruments[4] = drum (9); c->instruments[4].cutoff = 900; const auto was4 = c->instruments[4].data; if (! copyInstrumentToLane (*c, 4, kit (*c), 9)) bad.add ("an instrument into a lane"); kit (*c).song.instruments[9].cutoff = 5000; kit (*c).song.instruments[9].data[0] = 77; if (c->instruments[4].cutoff != 900 || c->instruments[4].data != was4) bad.add ("the original was touched");
    }
    check ("room: tracks, instruments and lines are counted first, all of it or nothing; tracks added or the block lengthened only when asked; one kit for all its patterns; a lane's sample is a copy");
    // 5. the bounce
    {
        auto s = song(); s->instruments[LAB].kit.get()->song.mixer.inst[0][0] = FxSlot {}; initFxSlot (kit (*s).song.mixer.inst[0][0], FxType::Delay); auto make = [&] (uint16_t lanes, bool tails) { auto b = drumBounceSong (*s, LAB, 0, lanes); BounceResult r; std::string e; PaulaOptions o; o.crunch8ch = false; if (! bounceRange (*b.song, o, 48000, b.range, r, [] (int, const Instrument& in, double sr) { return createBuiltinSynth (in, sr); }, e)) bad.add ("bounce: " + juce::String (e)); trimDrumBounce (r, 48000, 32, tails); return r; };
        const auto loop = make (0, false); const int whole = (int) std::lround (32 * 48000 * 2.5 / 174 * 6); if ((int) loop.left.size() != whole) bad.add ("the loop's length " + juce::String ((int) loop.left.size()) + " of " + juce::String (whole)); if ((int) make (0, true).left.size() <= whole) bad.add ("its tails");
        std::vector<BounceResult> stems; for (int l = 0; l < 6; ++l) stems.push_back (make ((uint16_t) (1 << l), false)); std::vector<float> sum (loop.left.size(), 0.0f); for (auto& r : stems) for (size_t i = 0; i < sum.size(); ++i) sum[i] += r.left[i]; if (const double w = apart (sum, loop.left); w > 1e-4) bad.add ("the stems together aren't the loop: " + juce::String (w, 5)); stems.push_back (make (1, true)); levelDrumStems (stems); if (stems[1].left.size() != stems.back().left.size()) bad.add ("stems of different lengths");
        const auto in = instrumentFromBounce (loop, 48000, "LOOP"); if (! in.hasData() || in.data.size() != loop.left.size()) bad.add ("as an instrument");
    }
    check ("the bounce: exactly the pattern's length or with its tails; the stems add up to the loop and are as long as each other");
    std::printf ("%d / %d PASSED\n", checks - failed, checks); return failed ? 1 : 0;
}
