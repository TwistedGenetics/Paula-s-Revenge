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
    check ("a song with a lab reads back the same and plays the same; one without is byte for byte as before; damaged ones refused; kits, patterns and saved instruments on disk");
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
        refuse ("a delay with a volume", "A LITTLE DIFFERENT", [&] { kit (*s).pattern[0].at (1, 16).late = 2; kit (*s).pattern[0].at (1, 16).vel = 80; }); refuse ("a roll with an envelope", "A LITTLE DIFFERENT", [&] { kit (*s).song.instruments[0].volEnv.on = true; });
        { auto c = std::make_unique<Song> (*s); kit (*c).pattern[0].at (1, 16).late = 2; kit (*c).pattern[0].at (1, 16).vel = 80; kit (*c).compile (0); auto b = a; b.allowClose = true; const auto q = planDrumExport (*c, b); if (! q.ok || q.close != 1 || q.notes.size() != 1 || ! applyDrumExport (*c, b, q)) bad.add ("agreed to"); }
        refuse ("a note in the way", "HAS NOTES", [&] { s->blocks[0].at (31, 3).note = 40; }); refuse ("a command in the way", "HAS NOTES", [&] { s->blocks[0].at (30, 3).cmd = 0xC; }); refuse ("a short block", "LINES LONG", [&] { s->blocks[0].lines = 16; });
    }
    check ("a single track: written when it is faithful, and then the same sound; else refused with the reason and nothing changed");
    // 4. room: all of it or nothing
    {
        auto s = song(); DrumExportAsk a; a.instrument = LAB; for (int t = 0; t < 4; ++t) s->blocks[1].at (3, t).note = 40; auto p = planDrumExport (*s, a); if (p.ok || ! p.needsTracks || p.freeTracks != 4) bad.add ("4 tracks for 6"); const auto was = writeSong (*s); if (applyDrumExport (*s, a, p) || writeSong (*s) != was) bad.add ("it wrote part of it"); a.addTracks = true; p = planDrumExport (*s, a); if (! p.ok || p.newTracks != 10 || p.tracks.back() != 9) bad.add ("tracks added"); if (! applyDrumExport (*s, a, p) || s->numTracks != 10 || s->blocks[1].at (3, 0).note != 40) bad.add ("and written");
        auto f = song(); a.addTracks = false; for (int i = 0; i < kMaxInstruments; ++i) if (i != LAB && i > 3) f->instruments[(size_t) i].name = "TAKEN"; p = planDrumExport (*f, a); if (p.ok || ! p.needsInstruments || p.freeInstruments != 4) bad.add ("4 instruments for 6"); auto m = song(); kit (*m).mute = 3; p = planDrumExport (*m, a); if (! p.ok || p.lanes.size() != 4 || p.muted.size() != 2) bad.add ("muted lanes"); 
        auto b = song(); b->blocks[0].lines = 16; p = planDrumExport (*b, a); if (p.ok || ! p.needsLines) bad.add ("a short block"); a.lengthenBlock = true; p = planDrumExport (*b, a); if (! p.ok || p.newLines != 32 || ! applyDrumExport (*b, a, p) || b->blocks[0].lines != 32) bad.add ("made longer");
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
