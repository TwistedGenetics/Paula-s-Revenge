// Paula's Revenge - (PW-WP3) projects, Song Notes.md, the files a song needs, archives, installers and storage places: made, moved, damaged
// and interrupted on purpose. Every refusal has a control that the same check accepts the undamaged thing. Exit status 1 on any failure.
#include <JuceHeader.h>
#include "../Source/AutosaveFile.h"
#include "../Source/SongFile.h"
#include "../Source/Prefs.h"
#include "../Source/engine/BuiltinSynths.h"
#include "../Source/engine/HelixSynth.h"
#include "../Source/engine/Player.h"
#include "../Source/project/ProjectArchive.h"
#include "../Source/project/StorageLocations.h"
#include "../Source/project/ZipStream.h"
#include "miniz.h"
#include <chrono>
#include <cmath>
#include <random>
#include <atomic>
#include <set>
#include <thread>
#if ! JUCE_WINDOWS
 #include <unistd.h>
 #include <csignal>
 #include <sys/resource.h>
 #include <sys/wait.h>
#endif

using namespace prv;
using juce::File; using juce::String;
static int failures = 0, checks = 0;
static void check (bool ok, const String& what) { ++checks; if (! ok) ++failures; std::printf ("%s %s\n", ok ? "ok  " : "FAIL", what.toRawUTF8()); }
static File root;
static File fresh (const String& n) { auto f = root.getChildFile (n); f.deleteRecursively(); f.createDirectory(); return f; }
static std::map<String, String> treeOf (const File& d) { std::map<String, String> m; for (const auto& f : d.findChildFiles (File::findFiles, true)) m[f.getRelativePathFrom (d)] = sha256Of (f); return m; }
static bool leftovers (const File& d) { for (const auto& f : d.findChildFiles (File::findFilesAndDirectories, true)) if (f.getFileName().endsWith (".part") || f.getFileName().endsWith (".saving") || f.getFileName().endsWith (".making") || f.getFileName().endsWith (".opening") || f.getFileName().endsWith (".copying")) { std::printf ("     left: %s\n", f.getFullPathName().toRawUTF8()); return true; } return false; }

static void writeWav (const File& f, int frames, double a, double b, int size = 2048)   // a wavetable of its own: harmonics a and b
{
    f.getParentDirectory().createDirectory(); f.deleteFile();
    juce::WavAudioFormat w;
    std::unique_ptr<juce::AudioFormatWriter> o (w.createWriterFor (new juce::FileOutputStream (f), 44100, 1, 16, {}, 0));
    juce::AudioBuffer<float> buf (1, frames * size);
    for (int k = 0; k < frames; ++k) for (int i = 0; i < size; ++i) { const double p = juce::MathConstants<double>::twoPi * i / size; buf.setSample (0, k * size + i, (float) (0.6 * std::sin (a * p) + 0.3 * std::sin ((b + k) * p))); }
    o->writeFromAudioSampleBuffer (buf, 0, buf.getNumSamples());
}
static std::vector<uint8_t> choppageState (const juce::StringArray& breaks)   // as JUCE packs CHOPPAGE's settings
{
    String t = "CHOPPAGE 1\nselected 0\n[slot 0]\ndemo 1\npath \ngrid 1\n";
    for (int i = 0; i < breaks.size(); ++i) t << "[slot " << (i + 1) << "]\ndemo 0\npath " << breaks[i] << "\ngrid 0\nsens 0.5\nslices 0,1000,2000\n";
    juce::XmlElement x ("CHOPPAGE"); x.setAttribute ("browser", "/somewhere");
    x.createNewChildElement ("SESSION")->setAttribute ("text", t);
    juce::MemoryOutputStream o; o.writeInt (0x21324356); o.writeInt (0); x.writeTo (o, juce::XmlElement::TextFormat().singleLine()); o.writeByte (0);
    std::vector<uint8_t> v (static_cast<const uint8_t*> (o.getData()), static_cast<const uint8_t*> (o.getData()) + o.getDataSize());
    const auto n = (uint32_t) v.size() - 9; std::memcpy (v.data() + 4, &n, 4);
    return v;
}
static std::unique_ptr<Song> readFile (const File& f) { auto s = std::make_unique<Song>(); juce::MemoryBlock mb; String e; if (! f.loadFileAsData (mb) || ! readSong (mb.getData(), mb.getSize(), *s, e)) return nullptr; return s; }
static std::vector<float> play (const Song& s, int blocks = 250)
{
    Player p; p.setSampleRate (48000); p.setSong (&s);
    p.synths().factory = [] (int, const Instrument& in, double sr) -> std::unique_ptr<PluginSynth> { return in.isBuiltin() ? createBuiltinSynth (in, sr) : nullptr; };
    p.synths().syncNow (s, 48000); p.mixer().syncEffectsNow (s.mixer);
    std::vector<float> out; float L[512], R[512];
    for (int k = 0; k < 4; ++k)   // (HELIX's tables come from its own thread: asked for, loaded and taken in before the song starts)
    {
        p.render (L, R, 512);
        for (int i = 0; i < kMaxInstruments; ++i) if (auto* h = dynamic_cast<HelixSynth*> (p.synths().at (i))) h->waitTables();
    }
    p.render (L, R, 512);
    p.playSong();
    for (int b = 0; b < blocks; ++b) { p.render (L, R, 512); out.insert (out.end(), L, L + 512); out.insert (out.end(), R, R + 512); }
    return out;
}
// a busy song: PW.5's banks fixture (samples, synths, modulation banks) with two HELIX and a CHOPPAGE, notes, automation from the fixture
static std::shared_ptr<Song> busySong (const String& tableA, const String& tableB, const juce::StringArray& breaks, const String& notes)
{
    std::shared_ptr<Song> s = readFile (File (__FILE__).getParentDirectory().getChildFile ("data/pw5_banks.prv"));
    if (s == nullptr) return {};
    s->name = "BUSY"; s->notes = notes.toStdString();
    makeBuiltin (s->instruments[20], kHelixKey); s->instruments[20].name = "LEAD";
    if (tableA.isNotEmpty()) setBuiltinText (s->instruments[20], kHelixTableA, tableA.toStdString());
    if (tableB.isNotEmpty()) setBuiltinText (s->instruments[20], kHelixTableB, tableB.toStdString());
    auto& c = s->instruments[21]; c.plugin = true; c.pluginKey = kChoppageInstrument; c.pluginName = "CHOPPAGE"; c.name = "BREAKS"; c.pluginState = choppageState (breaks);
    auto& b = s->blocks[0];
    for (int l = 0; l < b.lines; l += 4) { auto& cell = b.at (l, std::min (3, s->numTracks - 1)); cell.note = 37 + l % 12; cell.instr = 21; }
    return s;
}

static void hashes()
{
    std::printf ("== SHA-256 against JUCE's, any length and any pieces\n");
    std::mt19937 r (3); bool same = true;
    for (int n : { 0, 1, 55, 56, 57, 63, 64, 65, 119, 120, 1000, 100003 })
    {
        std::vector<uint8_t> d ((size_t) n); for (auto& b : d) b = (uint8_t) r();
        Sha256 s; size_t at = 0; while (at < d.size()) { const size_t k = std::min<size_t> (1 + r() % 97, d.size() - at); s.add (d.data() + at, k); at += k; }
        same = same && s.hex() == juce::SHA256 (d.data(), d.size()).toHexString() && sha256Of (d.data(), d.size()) == juce::SHA256 (d.data(), d.size()).toHexString();
    }
    check (same, "twelve lengths agree"); check (sha256Of (String ("abc")) == "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad", "the standard's own example");
}

static void notesRules()
{
    using namespace prv::notes;
    std::printf ("== R01: the notes' rules, every combination; wrong rules planted\n");
    const juce::StringArray T { "", "A", "B", "C", "A\nB" };
    auto file = [] (const String& t) { notes::File f; f.seen = filesafe::Seen::File; f.text = norm (t); f.hash = hashOf (t); return f; };
    auto table = [&] (const std::function<State (const String&, const String&, const notes::File&, const juce::StringArray&, bool)>& rule)
    {
        int bad = 0;
        for (const auto& b : T) for (const auto& a : T) for (int e = -2; e < T.size(); ++e) for (int m = 0; m < 32; ++m) for (bool made : { false, true })
        {
            notes::File f; if (e == -2) f.seen = filesafe::Seen::Absent; else if (e == -1) f.seen = filesafe::Seen::OnlineOnly; else f = file (T[e]);
            juce::StringArray old; for (int i = 0; i < T.size(); ++i) if (m >> i & 1) old.add (hashOf (T[i]));
            const auto s = rule (b, a, f, old, made);
            if (s == State::WriteOurs) bad += ! (e >= 0 && T[e] == b);                                   // writes over something unseen
            if (s == State::Create) bad += ! (e == -2 && ! made);                                        // makes one where one was, or can't be seen
            if (s == State::TakeTheirs) bad += ! (e >= 0 && a == b && ! old.contains (f.hash) && T[e].isNotEmpty());
            if (e == -1) bad += s != State::Wait;
            if (e >= 0 && T[e] != b && T[e] != a && a != b) bad += s == State::WriteOurs || s == State::TakeTheirs;
        }
        return bad;
    };
    check (table (decide) == 0, "11 200 combinations: nothing unseen is ever written over or dropped");
    check (table ([] (const String&, const String& a, const notes::File& f, const juce::StringArray&, bool) { return f.readable() && f.text == a ? State::InStep : State::WriteOurs; }) > 0, "control: 'ours always wins' is caught");
    check (table ([] (const String& b, const String& a, const notes::File& f, const juce::StringArray&, bool) { return ! f.readable() ? State::Create : f.text == a ? State::InStep : f.text == b ? State::WriteOurs : State::TakeTheirs; }) > 0, "control: 'missing means make it, the newest wins' is caught");
    check (decide ("x", "x", file (""), {}, true) == State::Emptied && decide ("x", "y", file ("w"), { hashOf ("w") }, true) == State::Stale, "an emptied file and an earlier version are said, not taken");

    std::printf ("== R01: joining\n");
    auto M = [] (const char* b, const char* a, const char* c) { return merge (String::fromUTF8 (b), String::fromUTF8 (a), String::fromUTF8 (c)).text; };
    check (M ("a\nb", "a\nx\nb", "a\nb\ny") == "a\nx\nb\ny", "lines added in two places: both");
    check (M ("a\nb", "a", "a\nb") == "a" && M ("a\nb\nc", "a\nB\nc", "a\nb\nc") == "a\nB\nc", "a change on one side only is followed");
    check (M ("a\nb\nc", "a\nX\nc", "a\nY\nc") == "a\nX\nY\nc" && merge ("a\nb\nc", "a\nX\nc", "a\nY\nc").both == 1, "the same line changed in both: both kept");
    check (M ("-\n-\n-", "-\n-\n-\n-", "-\nq\n-\n-").retainCharacters ("-").length() == 4 && M ("-\n-\n-", "-\n-\n-\n-", "-\nq\n-\n-").contains ("q"), "repeated lines: none lost, none doubled");
    check (M ("\xc3\xa9 \xe2\x98\x82", "\xc3\xa9 \xe2\x98\x82\n\xe6\x97\xa5\xe6\x9c\xac", "\xc3\xa9 \xe2\x98\x82\n\xc3\xb1") == String::fromUTF8 ("\xc3\xa9 \xe2\x98\x82\n\xe6\x97\xa5\xe6\x9c\xac\n\xc3\xb1"), "accents, symbols and Japanese");
    check (common ("a\nb\nc", "a\nx\nc") == "a\nc" && merge (common ("a\nmine", "a\ntheirs"), "a\nmine", "a\ntheirs").text == "a\nmine\ntheirs", "no known common version: both sides' lines kept");
    {
        juce::StringArray x, y; for (int i = 0; i < 9000; ++i) { x.add (String (i % 7)); y.add (String (i % 5)); }
        const auto t0 = std::chrono::steady_clock::now(); const auto r = merge ("start", x.joinIntoString ("\n"), y.joinIntoString ("\n")); const double ms = std::chrono::duration<double, std::milli> (std::chrono::steady_clock::now() - t0).count();
        const auto r2 = merge (x.joinIntoString ("\n"), y.joinIntoString ("\n"), x.joinIntoString ("\n") + "\nz");
        std::printf ("     9000 lines a side: %.0f ms; compared line by line: %s\n", ms, r2.coarse ? "no (kept whole, one after the other)" : "yes");
        check (r2.coarse && r2.text.contains ("--- THE OTHER COPY ---") && ! fits (r2.text), "too long to compare: both whole, and known not to fit a song");
    }
    check (notes::cut (String::fromUTF8 ("\xc3\xa9\xc3\xa9\xc3\xa9"), 5).getNumBytesAsUTF8() == 4, "cut to a length: never inside a letter");
    { auto s = std::make_unique<Song>(); s->notes = String::repeatedString (String::fromUTF8 ("\xe2\x98\x82"), 6666).toStdString(); const auto f = writeSong (*s); auto b = std::make_unique<Song>(); String e; check (readSong (f.getData(), f.getSize(), *b, e) && b->notes == s->notes && fits (String (s->notes)), "6 666 three-byte letters (19 998 bytes) come back whole from a song"); }

    std::printf ("== R01: the file itself\n");
    const auto d = fresh ("notes"); const auto f = d.getChildFile (kFileName); String why;
    check (commit (f, "one", {}, why) == Commit::Written && read (f).text == "one", "made");
    check (commit (f, "again", {}, why) == Commit::Changed && read (f).text == "one", "making it where one has come: refused, left as it is");
    check (commit (f, "two", hashOf ("one"), why) == Commit::Written && read (f).text == "two", "written over the version expected");
    f.replaceWithText ("theirs"); check (commit (f, "three", hashOf ("two"), why) == Commit::Changed && read (f).text == "theirs", "changed since: refused, theirs kept");
    filesafe::faultHook() = [&] (const String& w, const juce::File& x) { if (w == "exchange" && x == f && read (f).text == "theirs") f.replaceWithText ("last moment"); return false; };
    check (commit (f, "four", hashOf ("theirs"), why) == Commit::Changed && read (f).text == "last moment", "an edit in the last moment, after the check: put back, not lost");
    filesafe::faultHook() = nullptr;
    for (const char* step : { "write", "exchange" })
    {
        filesafe::faultHook() = [step] (const String& w, const juce::File&) { return w == step; };
        const bool failed = commit (f, "five", hashOf ("last moment"), why) == Commit::Failed; filesafe::faultHook() = nullptr;
        check (failed && read (f).text == "last moment" && ! leftovers (d), String ("a failure at '") + step + "': the file is as it was, nothing left behind");
    }
    f.replaceWithText (String::repeatedString ("x", kMaxBytes + 1)); check (read (f).tooLong && decide ("a", "a", read (f), {}, true) == State::Wait, "longer than a song holds: left alone, not cut");
    { const char cutShort[] = { 'a', 'b', (char) 0xe2, (char) 0x98 }; f.replaceWithData (cutShort, 4); check (read (f).seen == filesafe::Seen::Unreadable, "half a letter at the end (still syncing): not read as text"); }
    f.deleteFile(); d.getChildFile (String (".") + kFileName + ".icloud").replaceWithText ("x"); check (read (f).seen == filesafe::Seen::OnlineOnly && decide ("a", "b", read (f), {}, false) == State::Wait, "in iCloud, not on this computer: not taken for missing");
    check (read (root.getChildFile ("gone/drive").getChildFile (kFileName)).seen == filesafe::Seen::FolderGone, "its folder or drive gone: not taken for missing");
}

static Project madeProject (const std::shared_ptr<Song>& s, const File& parent, const String& name)
{
    MakeProject m; m.song = s; m.parent = parent; m.name = name;
    const auto r = makeProject (m);
    if (! r.ok) std::printf ("     not made: %s\n", r.why.toRawUTF8());
    return r.project;
}
static bool saveInto (Project& p, const std::shared_ptr<Song>& s, String& before, notes::State* st = nullptr, bool stopAfterSong = false)
{
    SaveExtras x; x.project = p; x.notesBefore = before; x.notesNow = String::fromUTF8 (s->notes.c_str());
    String why;
    beforeSongSave (x);
    if (! saveSongFile (*s, p.songFile(), why)) return false;
    if (stopAfterSong) return true;
    afterSongSave (x, *s, p.songFile());
    p = x.project; before = x.notesNow;
    if (st) *st = x.notesState;
    return true;
}

static void projects()
{
    std::printf ("== a project folder: made, moved, saved into, interrupted\n");
    const auto d = fresh ("projects"), ext = fresh ("outside");
    writeWav (ext.getChildFile ("a/Growl.wav"), 4, 1, 3); writeWav (ext.getChildFile ("b/Growl.wav"), 4, 2, 7);
    for (int i = 0; i < 5; ++i) writeWav (ext.getChildFile ("Cycles/" + String (i) + ".wav"), 1, 1 + i, 4, 600);
    writeWav (ext.getChildFile ("amen.wav"), 8, 3, 9);
    const auto A = "path:" + ext.getChildFile ("a/Growl.wav").getFullPathName(), B = "path:" + ext.getChildFile ("b/Growl.wav").getFullPathName(), C = "dir:" + ext.getChildFile ("Cycles").getFullPathName();
    auto s = busySong (A, B, { ext.getChildFile ("amen.wav").getFullPathName() }, "# Notes\n- one");
    check (s != nullptr && assetsNeeded (*s).size() == 3, "the song names three files it doesn't hold: two wavetables with the same name and a break (CHOPPAGE's demo left out)");
    const auto original = d.getChildFile ("busy.prv"); String why; saveSongFile (*s, original, why); const auto wasOriginal = sha256Of (original);
    MakeProject m; m.song = s; m.original = original; m.parent = d; m.name = "Busy";
    const auto r = makeProject (m); auto p = r.project;
    check (r.ok && r.notCollected.isEmpty() && sha256Of (p.songFile()) == wasOriginal && sha256Of (original) == wasOriginal, "made: the song copied byte for byte, the original untouched");
    check (p.assets.size() == 3 && p.assets[0].file != p.assets[1].file && p.assets[0].sha != p.assets[1].sha, "R02: two different wavetables called Growl.wav are both in it, under two names (" + p.assets[0].file + ", " + p.assets[1].file + ")");
    check (makeProject (m).project.folder.getFileName() == "Busy 2", "made again: a new folder, never over the first"); d.getChildFile ("Busy 2").deleteRecursively();
    // moved and renamed, the originals gone, other files under their names
    const auto reference = play (*s); check (play (*s) == reference, "control: a song played twice is the same");
    const auto moved = d.getChildFile ("Elsewhere/Renamed"); moved.getParentDirectory().createDirectory(); p.folder.moveFileTo (moved);
    ext.moveFileTo (root.getChildFile ("outside kept"));
    writeWav (ext.getChildFile ("a/Growl.wav"), 4, 5, 11);   // a different one, same name, same place
    Project q; check (Project::ofSong (moved.getChildFile ("Busy.prv"), q) == Project::Read::Ok && q.id == p.id, "moved and renamed: still the project");
    auto back = readFile (q.songFile());
    auto use = [] (const std::vector<AssetReport>& as) { AssetMap map; for (const auto& a : as) if (a.local != File()) map.use[a.need.id.toStdString()] = a.local.getFullPathName().toStdString(); else map.missing.push_back (a.need.id.toStdString()); return map; };
    auto found = findAssets (*back, q.folder, q.assets);
    int ready = 0; for (const auto& a : found) ready += a.local.isAChildOf (q.folder);
    check (ready == 3 && found[0].state == AssetReport::State::ChangedOutside, "every file found in the project; the other Growl.wav at the old place is said, not used");
    setAssetMap (use (found)); const auto mapped = play (*back); setAssetMap ({}); const auto unmapped = play (*back);
    float peak = 0; for (float x : reference) peak = std::max (peak, std::abs (x));
    check (peak > 0.01f && mapped == reference, "it plays exactly as it did (peak " + String (peak, 3) + ")");
    check (unmapped != reference, "control: without the look-up the same-named file would have been played, and is heard");
    { const auto st = choppagePaths (back->instruments[21].pluginState, true); check (st == back->instruments[21].pluginState, "CHOPPAGE's settings aren't touched when there is nothing to look up"); }
    setAssetMap (use (found));
    { const auto& was = back->instruments[21].pluginState; const auto toPlay = choppagePaths (was, true); const auto paths = choppageBreaks (toPlay); const auto again = choppagePaths (toPlay, false);
      check (paths.size() == 1 && File (paths[0]).isAChildOf (q.folder) && choppageBreaks (again) == choppageBreaks (was), "a break plays from the project, and the song keeps its own path"); }
    // the project's copy damaged, a wrong file at the original place: missing, never swapped
    const auto g = q.folder.getChildFile (q.assets[0].file); const auto good = g.loadFileAsString(); juce::MemoryBlock keep; g.loadFileAsData (keep);
    { juce::MemoryBlock bad (keep); static_cast<char*> (bad.getData())[bad.getSize() / 2] ^= 1; g.replaceWithData (bad.getData(), bad.getSize()); }
    found = findAssets (*back, q.folder, q.assets);
    check (found[0].state == AssetReport::State::Damaged && found[0].local == File() && found[0].note.contains ("DIFFERENT ONE"), "R02: one bit wrong in the copy, and another file with its name: neither is used");
    setAssetMap (use (found)); check (helixTableFor (A.toStdString()).find ("not found") != std::string::npos, "HELIX is told it is missing"); setAssetMap ({});
    writeWav (ext.getChildFile ("a/Growl.wav"), 4, 1, 3); found = findAssets (*back, q.folder, q.assets);
    check (found[0].local == ext.getChildFile ("a/Growl.wav"), "the right file back at its old place: used, by its contents"); g.replaceWithData (keep.getData(), keep.getSize());
    // a folder of cycles
    writeWav (ext.getChildFile ("Cycles/0.wav"), 1, 1, 4, 600);
    { auto cy = busySong ("dir:" + root.getChildFile ("outside kept/Cycles").getFullPathName(), {}, {}, "x"); auto cp = madeProject (cy, d, "Cycles song"); check (cp.assets.size() == 1 && cp.assets[0].parts.size() == 5 && cp.folder.getChildFile (cp.assets[0].file).isDirectory(), "a folder of single cycles is kept as its five files"); }

    std::printf ("== R01: saves and notes, stopped between the song, the notes and Project.json\n");
    String before = String::fromUTF8 (back->notes.c_str()); std::shared_ptr<Song> live (std::move (back));
    notes::State st {};
    live->notes = "# Notes\n- one\n- two"; check (saveInto (q, live, before, &st) && st == notes::State::InStep && notes::read (q.notesFilePath()).text == "# Notes\n- one\n- two", "saved: Song Notes.md follows");
    live->notes = "# Notes\n- one\n- two\n- three"; saveInto (q, live, before, nullptr, true);   // the app stops here
    { Project z; Project::ofSong (q.songFile(), z); const auto o = notesOnOpen (z, String (readFile (z.songFile())->notes)); check (o.finishedSave && notes::read (z.notesFilePath()).text.endsWith ("- three") && ! notes::readJournal (z.id).valid(), "stopped after the song: the next opening finishes the notes by itself"); q = z; before = String (live->notes); }
    live->notes += "\n- four"; saveInto (q, live, before, nullptr, true); q.notesFilePath().replaceWithText ("# Notes\n- one\n- two\n- three\n- from the train\n");
    { Project z; Project::ofSong (q.songFile(), z); auto o = notesOnOpen (z, String (live->notes)); check (o.state == notes::State::Ask && ! o.baseKnown && notes::read (z.notesFilePath()).text.contains ("train"), "stopped there and edited on a phone meanwhile: asked, the edit kept");
      const auto j = notes::merge (notes::common (String (live->notes), o.file.text), String (live->notes), o.file.text).text; check (j.contains ("- four") && j.contains ("train"), "joined: both"); 
      z.notesFilePath().replaceWithText ("# Notes\n- one\n"); o = notesOnOpen (z, String (live->notes)); check (o.state == notes::State::Stale, "an old copy arriving late from the cloud: known as one, not taken"); }
    {
        const auto cloud = fresh ("cloud"); auto n = busySong ({}, {}, {}, "base"); auto a = madeProject (n, cloud, "Two"); String base = "base";
        n->notes = "base\nmac"; a.notesFilePath().replaceWithText ("base\nphone\n"); saveInto (a, n, base, &st);
        check (st == notes::State::Ask && notes::read (a.notesFilePath()).text == "base\nphone", "changed here and outside: SAVE keeps the song, leaves the file, says so");
        Project z; Project::ofSong (a.songFile(), z); const auto o = notesOnOpen (z, "base\nmac"); check (o.state == notes::State::Ask, "closed without answering: asked again, no side taken quietly");
        a.notesFilePath().deleteFile(); n->notes = "base\nmac"; base = "base"; saveInto (a, n, base, &st); check (st == notes::State::Gone && ! a.notesFilePath().exists(), "the file deleted outside: not made again without being asked");
    }
    // random work on two computers and a phone, through real files
    {
        std::mt19937 r (11); int lost = 0, typed = 0;
        for (int run = 0; run < 60; ++run)
        {
            const auto cl = fresh ("sim"); auto n = busySong ({}, {}, {}, "start"); auto p0 = madeProject (n, cl, "S"); juce::StringArray lines; int id = 0;
            struct Mac { Project p; std::unique_ptr<Song> s; String base; }; Mac macs[2];
            for (auto& mm : macs) { Project::ofSong (p0.songFile(), mm.p); mm.s = readFile (mm.p.songFile()); mm.base = "start"; }
            String songText = "start";
            for (int step = 0; step < 14; ++step)
            {
                auto& mm = macs[r() % 2]; const String line = "line" + String (++id);
                switch (r() % 3)
                {
                    case 0: mm.s->notes += ("\n" + line).toStdString(); lines.add (line); break;
                    case 1: { auto f = mm.p.notesFilePath(); f.replaceWithText (notes::read (f).text + "\n" + line + "\n"); lines.add (line); break; }
                    default:
                    {
                        // SAVE's notes part (each computer has the song open: its own copy)
                        SaveExtras x; x.project = mm.p; x.project.keepSaves = false; x.notesBefore = mm.base; x.notesNow = String (mm.s->notes);
                        auto two = std::make_shared<Song> (*mm.s); afterSongSave (x, *two, mm.p.songFile()); mm.p = x.project;
                        if (x.notesState == notes::State::InStep) mm.base = x.notesNow;
                        else if (x.notesState == notes::State::Ask || x.notesState == notes::State::TakeTheirs)
                        { const auto e = notes::read (mm.p.notesFilePath()); notes::keepCopy (mm.p.folder, "here", x.notesNow); notes::keepCopy (mm.p.folder, "outside", e.text); mm.s->notes = notes::merge (mm.base, x.notesNow, e.text).text.toStdString(); mm.base = e.text; }
                        break;
                    }
                }
            }
            String everything = notes::read (p0.notesFilePath()).text + "\n" + String (macs[0].s->notes) + "\n" + String (macs[1].s->notes);
            for (const auto& f : p0.folder.getChildFile ("Versions").findChildFiles (File::findFiles, false, "*.md")) everything << "\n" << f.loadFileAsString();
            const auto all = juce::StringArray::fromLines (everything); for (const auto& l : lines) { ++typed; lost += ! all.contains (l); }
        }
        check (lost == 0 && typed > 400, "two computers and a phone, 60 runs in any order: " + String (typed) + " lines typed, " + String (lost) + " lost");
    }

    std::printf ("== WP3-D2: the last five saves\n");
    {
        const auto v = q.folder.getChildFile ("Versions"); const auto mine = v.getChildFile ("Busy my own copy.prv"), other = v.getChildFile ("Busyness 2026-01-01 00-00-00.prv"), old = v.getChildFile ("Busy 2020-01-01 00-00-00.prv");
        for (auto x : { mine, other, old }) q.songFile().copyFileTo (x);
        for (int i = 0; i < 8; ++i) { live->tempo = 100 + i; saveInto (q, live, before); }
        const auto k = keptSaves (v, "Busy"); std::shared_ptr<Song> newest = k.isEmpty() ? nullptr : std::shared_ptr<Song> (readFile (k[0]));
        check (k.size() == 5 && newest && newest->tempo == 107 && ! old.exists() && mine.exists() && other.exists(), "eight saves: five kept, the newest is the last; only its own dated copies are ever removed");
        q.keepSaves = false; const auto n = k.size(); saveInto (q, live, before); check (keptSaves (v, "Busy").size() == n, "switched off: no more copies, and none removed");
        filesafe::faultHook() = [] (const String& w, const File& f) { return w == "copy" && f.getParentDirectory().getFileName() == "Versions"; }; q.keepSaves = true; saveInto (q, live, before); filesafe::faultHook() = nullptr; check (keptSaves (v, "Busy").size() == 5, "a copy that fails takes no older one with it");
    }
    { auto j = q.folder.getChildFile (Project::kFileName); const auto t = j.loadFileAsString(); Project z;
      j.replaceWithText (t.substring (0, 40)); check (Project::ofSong (q.songFile(), z) == Project::Read::Damaged, "Project.json cut short: known as damaged (the song opens as an ordinary one)");
      j.replaceWithText (t.replace ("\"format\": 1", "\"format\": 99")); check (Project::ofSong (q.songFile(), z) == Project::Read::Newer, "... from a newer version: left alone");
      j.replaceWithText (t.replace ("Assets/Wavetables/", "../../")); Project::ofSong (q.songFile(), z); check (z.assets.size() < q.assets.size(), "... naming files outside its folder: those aren't believed"); j.replaceWithText (t); }
    for (const char* step : { "copy", "publish", "write" })
    {
        const auto w = fresh ("fails"); const auto songWas = sha256Of (original); filesafe::faultHook() = [step] (const String& x, const File&) { return x == step; }; m.parent = w; m.song = busySong (B.replace ("outside/", "outside kept/"), {}, {}, "n"); const auto fr = makeProject (m); filesafe::faultHook() = nullptr;
        check (! fr.ok && w.getNumberOfChildFiles (File::findFilesAndDirectories) == 0 && sha256Of (original) == songWas, String ("making one fails at '") + step + "': nothing left, the song as it was");
    }
    check (! leftovers (root), "no temporary files anywhere");
}

static void zips()
{
    std::printf ("== R03: archives that must be refused\n");
    const auto d = fresh ("zips");
    auto build = [&] (const String& name, const std::vector<std::pair<String, String>>& files) { mz_zip_archive z {}; mz_zip_writer_init_heap (&z, 0, 0); for (const auto& [n, t] : files) mz_zip_writer_add_mem (&z, n.toRawUTF8(), t.toRawUTF8(), t.getNumBytesAsUTF8(), 6); void* p = nullptr; size_t n = 0; mz_zip_writer_finalize_heap_archive (&z, &p, &n); const auto f = d.getChildFile (name); f.replaceWithData (p, n); mz_free (p); mz_zip_writer_end (&z); return f; };
    String why; ZipReader z;
    check (z.open (build ("ok.zip", { { "a/b.txt", "hello" }, { "a/c.txt", "there" } }), why) && z.entries().size() == 2, "control: a plain one opens");
    for (auto [n, label] : { std::pair<const char*, const char*> { "../evil.txt", "a path out of its folder" }, { "a/../../evil.txt", "one hidden in the middle" }, { "a\\..\\evil.txt", "a Windows path" }, { "C:evil.txt", "a drive letter" }, { "a/CON.txt", "a name Windows can't hold" }, { "a/b.txt ", "a name ending in a space" }, { "a//b.txt", "an empty part" } })
        check (! z.open (build ("bad.zip", { { "a/ok.txt", "x" }, { n, "x" } }), why), String (label) + ": " + why);
    { auto f = build ("abs.zip", { { "Xetc/passwd", "x" } }); juce::MemoryBlock mb; f.loadFileAsData (mb); for (size_t i = 0; i + 11 < mb.getSize(); ++i) if (std::memcmp (static_cast<char*> (mb.getData()) + i, "Xetc/passwd", 11) == 0) static_cast<char*> (mb.getData())[i] = '/'; f.replaceWithData (mb.getData(), mb.getSize()); check (! z.open (f, why), "an absolute path: " + why); }
    check (! z.open (build ("dup.zip", { { "a/B.txt", "1" }, { "a/b.txt", "2" } }), why), "two names a Mac takes for one: " + why);
    check (! z.open (build ("clash.zip", { { "a/b", "1" }, { "a/b/c.txt", "2" } }), why), "a file and a folder with one name: " + why);
    { auto f = build ("link.zip", { { "a/l", "/etc/passwd" } }); juce::MemoryBlock mb; f.loadFileAsData (mb); auto* b = static_cast<uint8_t*> (mb.getData()); for (size_t i = 0; i + 46 < mb.getSize(); ++i) if (b[i] == 'P' && b[i + 1] == 'K' && b[i + 2] == 1 && b[i + 3] == 2) { b[i + 5] = 3; b[i + 41] = 0xA1; } f.replaceWithData (mb.getData(), mb.getSize()); check (! z.open (f, why), "a link: " + why); }
    { auto f = build ("bomb.zip", { { "a/big", String::repeatedString ("0", 100000) } }); juce::MemoryBlock mb; f.loadFileAsData (mb); auto* b = static_cast<uint8_t*> (mb.getData()); for (size_t i = 0; i + 46 < mb.getSize(); ++i) if (b[i] == 'P' && b[i + 1] == 'K' && b[i + 2] == 1 && b[i + 3] == 2) { b[i + 27] = 0x7f; } f.replaceWithData (mb.getData(), mb.getSize()); check (! z.open (f, why), "a size it can't have: " + why); }
    { auto f = build ("cut.zip", { { "a/b.txt", String::repeatedString ("abc", 5000) } }); juce::MemoryBlock mb; f.loadFileAsData (mb); f.replaceWithData (mb.getData(), mb.getSize() / 2); check (! z.open (f, why), "cut short: " + why); }
    { auto f = build ("flip.zip", { { "a/b.txt", String::repeatedString ("abcdefgh", 5000) } }); juce::MemoryBlock mb; f.loadFileAsData (mb); static_cast<uint8_t*> (mb.getData())[60] ^= 0x10; f.replaceWithData (mb.getData(), mb.getSize()); juce::MemoryBlock o; check (z.open (f, why) && ! z.readAll (z.entries()[0], o, 1 << 20, why), "a bit wrong inside: " + why); }
    if (juce::SystemStats::getEnvironmentVariable ("PRV_BIG", {}).isNotEmpty())
    {
        struct Big : juce::InputStream { juce::int64 n, at = 0; explicit Big (juce::int64 k) : n (k) {} juce::int64 getTotalLength() override { return n; } bool isExhausted() override { return at >= n; } juce::int64 getPosition() override { return at; } bool setPosition (juce::int64 p) override { at = p; return true; }
            int read (void* b, int k) override { k = (int) std::min<juce::int64> (k, n - at); for (int i = 0; i < k; i += 4096) std::memset (static_cast<char*> (b) + i, (int) ((at + i) >> 12), (size_t) std::min (4096, k - i)); at += k; return k; } };
        const juce::int64 n = ((juce::int64) 9 << 29) + 12345; ZipWriter w; const auto f = d.getChildFile ("big.zip"); String a, b, c; Big one (n);
        const bool ok = w.open (f, why) && w.add ("p/small first.txt", "x", 1, true, a, why) && w.add ("p/big.wav", one, n, false, b, why) && w.add ("p/last.txt", "y", 1, true, c, why) && w.finish (why);
        Sha256 h; const auto* e = ok && z.open (f, why) ? z.find ("p/big.wav") : nullptr; check (e != nullptr && e->size == n && z.read (*e, [&] (const void* p, size_t k) { h.add (p, k); return true; }, why) && h.hex() == b, "4.8 GB in one file (ZIP64): written, read back, the same");
        std::printf ("     %s kept for unzip and Python to read too\n", f.getFullPathName().toRawUTF8());
    }
    else std::printf ("     NOT RUN: a file over 4 GB (PRV_BIG=1 runs it)\n");
}

static void archives()
{
    std::printf ("== COLLECT ALL & SAVE: made, checked, moved, opened\n");
    const auto d = fresh ("archives"), ext = fresh ("lib"), out = fresh ("out");
    writeWav (ext.getChildFile ("x/Metal.wav"), 4, 1, 3); writeWav (ext.getChildFile ("y/Metal.wav"), 4, 2, 9); writeWav (ext.getChildFile ("amen.wav"), 8, 3, 9); writeWav (ext.getChildFile ("kick 24.wav"), 2, 1, 1);
    auto s = busySong ("path:" + ext.getChildFile ("x/Metal.wav").getFullPathName(), "path:" + ext.getChildFile ("y/Metal.wav").getFullPathName(), { ext.getChildFile ("amen.wav").getFullPathName() }, String::fromUTF8 ("# Caf\xc3\xa9\n- \xe2\x98\x82"));
    s->instruments[0].sourcePath = ext.getChildFile ("kick 24.wav").getFullPathName().toStdString();
    auto p = madeProject (s, d, "Dark Bristol Roller");
    p.folder.getChildFile ("Images").createDirectory(); p.folder.getChildFile ("Images/ref.png").replaceWithText ("png"); 
    #if ! JUCE_WINDOWS
    symlink ("/etc", p.folder.getChildFile ("Images/outside").getFullPathName().toRawUTF8());
    #endif
    ArchiveJob j; j.song = s; j.name = "Dark Bristol Roller"; j.project = p; j.target = out.getChildFile ("Dark Bristol Roller - 1.zip"); j.with.installer = false; j.with.originals = true; j.with.presets = true; j.presets = { { "Synth Presets.txt", "one" } };
    j.plugins = { { "Pro-L 2", "FabFilter", "VST3", "VST3-Pro-L 2-1234", "2.2.4", "MASTER, INSERT 1", true, { "GAIN" } }, { "Old Chorus", "Maker", "VST3", "VST3-Old-9", "", "TRACK 6, INSERT 2", false, {} } };
    j.render = [&] (const File& f, bool stems, String& why, juce::StringArray& left, const std::function<bool (double)>& pr) { left.add ("OLD CHORUS"); juce::ignoreUnused (why); if (stems) { const auto sf = stemFolderFor (f); sf.createDirectory(); writeWav (sf.getChildFile ("MASTER.wav"), 2, 1, 1); } else writeWav (f, 2, 1, 1); return pr (1.0); };
    const auto before = treeOf (d), lib = treeOf (ext); const auto r = makeArchive (j);
    if (! r.ok) std::printf ("     %s\n", r.why.toRawUTF8());
    check (r.ok && r.intact && r.complete() && r.file.existsAsFile(), "made and checked: " + String (r.files) + " files, " + String (r.bytes) + " bytes");
    check (treeOf (d) == before && treeOf (ext) == lib, "the project and every source file: unchanged");
    check (r.pluginsNeeded.size() == 2 && r.pluginsNotHere == juce::StringArray ("Old Chorus") && ! r.audioWhole && r.audio.contains ("NOT THE WHOLE SOUND"), "said apart: files whole; plug-ins needed; the mixdown without one of them");
    { auto k = j; k.target = r.file; const auto h = sha256Of (r.file); check (! makeArchive (k).ok && sha256Of (r.file) == h, "never over an archive that is there"); }
    // moved to another place, the originals gone
    const auto there = fresh ("another computer"); const auto zip = there.getChildFile ("copy.zip"); r.file.copyFileTo (zip); const auto zipWas = sha256Of (zip);
    const auto reference = play (*s); ext.moveFileTo (root.getChildFile ("lib kept")); writeWav (ext.getChildFile ("x/Metal.wav"), 4, 6, 13);
    const auto o = openArchive (zip, there); if (! o.ok) std::printf ("     %s\n", o.why.toRawUTF8());
    Project q; check (o.ok && Project::ofSong (o.song, q) == Project::Read::Ok && q.id != p.id && q.openedFrom == p.id && sha256Of (zip) == zipWas, "opened in a new folder as a project of its own; the archive unchanged");
    auto back = readFile (o.song); const auto found = findAssets (*back, q.folder, q.assets); AssetMap map; int own = 0; for (const auto& a : found) { own += a.local.isAChildOf (q.folder); if (a.local != File()) map.use[a.need.id.toStdString()] = a.local.getFullPathName().toStdString(); }
    check (own == 3 && writeSong (*back).matches (writeSong (*s).getData(), writeSong (*s).getSize()) && (bool) back->instruments[0].bank, "the song is byte for byte the same - modulation banks, automation, plug-in settings, notes - and its three files are found");
    setAssetMap (map); const auto same = play (*back) == reference; setAssetMap ({}); check (same && play (*back) != reference, "it plays exactly the same there (and wouldn't with the other Metal.wav now at the old place)");
    check (openArchive (zip, there).folder.getFileName() == "Dark Bristol Roller 2", "opened again: another new folder");
    check (notes::read (o.folder.getChildFile ("Song Notes.md")).text == notes::norm (String::fromUTF8 (s->notes.c_str())), "the notes, accents and symbols");
    check (o.folder.getChildFile ("Exports/Mixdown - Dark Bristol Roller.wav").existsAsFile() && o.folder.getChildFile ("Instruments").getNumberOfChildFiles (File::findFiles) > 3 && o.folder.getChildFile ("Samples (originals)/kick 24.wav").existsAsFile() && o.folder.getChildFile ("Images/ref.png").existsAsFile() && ! o.folder.getChildFile ("Images/outside").exists(), "mixdown, instruments, the original sample, images (a link out of the project left behind)");
    { InstrumentFile inst; String e; const auto f = o.folder.getChildFile ("Instruments").findChildFiles (File::findFiles, false, "01*")[0]; check (loadInstrumentFile (f, inst, e) && inst.instrument.data == s->instruments[0].data, "an instrument file from it loads"); }

    std::printf ("== WP3-D1 / R03: missing things, switches, stops and failures\n");
    { auto k = j; k.target = out.getChildFile ("m.zip"); k.project = {}; k.with = {}; k.with.installer = false; k.with.mixdown = false; ext.getChildFile ("x/Metal.wav").deleteFile(); const auto x = makeArchive (k); ArchiveInfo i; String w; check (x.ok && x.intact && ! x.complete() && x.missing.size() == 3 && readArchive (x.file, i, w) && i.missing.size() == 3, "three files not found: the archive is whole, says it is NOT complete, and names them");
      auto k2 = k; k2.target = out.getChildFile ("m2.zip"); for (const auto& n : assetsNeeded (*s)) k2.chosen[n.id] = root.getChildFile ("lib kept").getChildFile (n.id.contains ("amen") ? "amen.wav" : n.id.contains ("/x/") ? "x/Metal.wav" : "y/Metal.wav"); const auto y = makeArchive (k2); const auto oo = openArchive (y.file, fresh ("picked")); Project pp; Project::ofSong (oo.song, pp); check (y.complete() && pp.assets.size() == 3 && pp.assets[0].replaced, "the user picks them: complete, and marked as picked"); }
    { auto k = j; k.with = {}; k.with.installer = false; k.with.mixdown = k.with.instruments = k.with.images = false; k.target = out.getChildFile ("min.zip"); const auto x = makeArchive (k); ZipReader z; String w; z.open (x.file, w); bool only = x.ok; for (const auto& e : z.entries()) only = only && ! e.path.contains ("Exports") && ! e.path.contains ("Instruments") && ! e.path.contains ("Images") && ! e.path.contains ("App") && ! e.path.contains ("Presets"); check (only && x.audio.isEmpty(), "everything optional off: only what always goes in (" + String (x.files) + " files)"); }
    { auto k = j; k.with.stems = true; k.target = out.getChildFile ("stems.zip"); const auto x = makeArchive (k); ZipReader z; String w; z.open (x.file, w); check (x.ok && z.find ("Dark Bristol Roller/Exports/Stems/MASTER.wav") != nullptr, "stems when asked for"); }
    { auto k = j; k.target = out.getChildFile ("r.zip"); k.render = [] (const File&, bool, String& w, juce::StringArray&, const std::function<bool (double)>&) { w = "a plug-in failed"; return false; }; const auto x = makeArchive (k); check (x.ok && x.intact && ! x.audioWhole && x.audio.contains ("NOT MADE"), "a mixdown that fails: said, the rest is safe"); }
    int stops = 0, clean = 0, total = 0; { auto k = j; k.progress = [&] (int, double) { ++total; return true; }; k.target = out.getChildFile ("count.zip"); makeArchive (k); }
    for (int at = 1; at < total; at += std::max (1, total / 40)) { auto k = j; int n = 0; k.target = out.getChildFile ("stop.zip"); k.progress = [&] (int, double) { return ++n < at; }; const auto x = makeArchive (k); ++stops; clean += x.stopped && ! x.ok && ! k.target.exists() && ! leftovers (out); }
    check (stops > 20 && clean == stops, "STOP at " + String (stops) + " different moments: no archive, nothing left, every time");
    for (const char* step : { "write", "publish" }) { auto k = j; k.target = out.getChildFile ("f.zip"); filesafe::faultHook() = [step, t = k.target] (const String& w, const File& f) { return w == step && (w == "write" || f == t); }; const auto x = makeArchive (k); filesafe::faultHook() = nullptr; check (! x.ok && ! k.target.exists() && ! leftovers (out), String ("the disk refuses at '") + step + "': said, nothing left: " + x.why); }
    { auto k = j; k.target = out.getChildFile ("dmg.zip"); filesafe::faultHook() = [] (const String& w, const File& f) { if (w == "archive written") { juce::FileOutputStream o (f); o.setPosition (5000); o.writeByte (o.getPosition() % 3 == 0 ? 7 : 91); } return false; }; const auto x = makeArchive (k); filesafe::faultHook() = nullptr; check (! x.ok && x.why.contains ("READ BACK") && ! k.target.exists(), "the disk writes one byte wrong: caught before it is called done: " + x.why); }
    #if JUCE_LINUX
    {   // (a disk that stops taking data at 40 000 bytes: the system's own limit on a file's size)
        const auto was = signal (SIGXFSZ, SIG_IGN); rlimit old {}, small {}; getrlimit (RLIMIT_FSIZE, &old); small = old; small.rlim_cur = 40000; setrlimit (RLIMIT_FSIZE, &small);
        auto k = j; k.target = out.getChildFile ("full.zip"); const auto x = makeArchive (k); setrlimit (RLIMIT_FSIZE, &old); signal (SIGXFSZ, was);
        check (! x.ok && ! k.target.exists() && ! leftovers (out), "a disk that fills up: " + x.why);
    }
    #endif
    check (treeOf (d) == before, "after all of it: the project is as it was");

    std::printf ("== opening: tampering\n");
    auto tamper = [&] (const String& label, const std::function<void (juce::DynamicObject&, std::vector<std::pair<String, juce::MemoryBlock>>&)>& fn)
    {
        ZipReader z; String w; z.open (zip, w); std::vector<std::pair<String, juce::MemoryBlock>> fs; juce::var m;
        for (const auto& e : z.entries()) { juce::MemoryBlock mb; z.readAll (e, mb, 1 << 28, w); if (e.path.endsWith ("/Manifest.json")) m = juce::JSON::parse (mb.toString()); else fs.push_back ({ e.path, mb }); }
        fn (*m.getDynamicObject(), fs); const auto t = juce::JSON::toString (m); fs.push_back ({ "Dark Bristol Roller/Manifest.json", juce::MemoryBlock (t.toRawUTF8(), t.getNumBytesAsUTF8()) });
        const auto f = there.getChildFile ("t.zip"); ZipWriter wr; String h; wr.open (f, w); for (const auto& [n, mb] : fs) wr.add (n, mb.getData(), mb.getSize(), false, h, w); wr.finish (w);
        const auto into = fresh ("into"); const auto x = openArchive (f, into); if (label.isEmpty()) check (x.ok, "control: rebuilt unchanged, it opens"); else check (! x.ok && into.getNumberOfChildFiles (File::findFilesAndDirectories) == 0, label + ": " + x.why);
    };
    tamper ({}, [] (auto&, auto&) {});
    tamper ("a file changed", [] (auto&, auto& f) { static_cast<char*> (f[1].second.getData())[10] ^= 1; });
    tamper ("a file taken out", [] (auto&, auto& f) { f.erase (f.begin() + 2); });
    tamper ("a file slipped in", [] (auto&, auto& f) { f.push_back ({ "Dark Bristol Roller/extra.sh", juce::MemoryBlock ("x", 1) }); });
    tamper ("a second project slipped in", [] (auto&, auto& f) { f.push_back ({ "Other/Manifest.json", juce::MemoryBlock ("{}", 2) }); });
    tamper ("made by a newer version", [] (auto& m, auto&) { m.setProperty ("format", 9); });
    // (WP3-IR3) sizes and contents that can't be, with the list and the hashes made to agree so that only the check itself can catch them
    auto item = [] (juce::DynamicObject& m, const String& end) -> juce::DynamicObject* { for (auto& x : *m.getProperty ("files").getArray()) if (x["path"].toString().endsWith (end)) return x.getDynamicObject(); return nullptr; };
    auto rewrite = [&] (juce::DynamicObject& m, std::vector<std::pair<String, juce::MemoryBlock>>& fs, const String& end, const std::function<String (const String&)>& fn)
    { for (auto& [n, mb] : fs) if (n.endsWith ("/" + end)) { const auto t = fn (mb.toString()); mb = juce::MemoryBlock (t.toRawUTF8(), t.getNumBytesAsUTF8()); auto* e = item (m, end); e->setProperty ("bytes", (juce::int64) mb.getSize()); e->setProperty ("sha256", sha256Of (mb.getData(), mb.getSize())); } };
    auto project = [&] (const String& label, const std::function<void (juce::DynamicObject&)>& fn) { tamper (label, [&] (auto& m, auto& fs) { rewrite (m, fs, Project::kFileName, [&] (const String& t) { auto v = juce::JSON::parse (t); fn (*v.getDynamicObject()); return juce::JSON::toString (v); }); }); };
    tamper ("a negative size", [&] (auto& m, auto&) { item (m, "Song Notes.md")->setProperty ("bytes", -5); });
    tamper ("a size past any number", [&] (auto& m, auto&) { item (m, "Song Notes.md")->setProperty ("bytes", 1e300); });
    tamper ("sizes that run over when added", [&] (auto& m, auto&) { item (m, "Song Notes.md")->setProperty ("bytes", std::numeric_limits<juce::int64>::max()); });
    tamper ("a size as a word", [&] (auto& m, auto&) { item (m, "Song Notes.md")->setProperty ("bytes", "12"); });
    tamper ("the list without its files", [] (auto& m, auto&) { m.removeProperty ("files"); });
    tamper ("the project file is not JSON", [&] (auto& m, auto& fs) { rewrite (m, fs, Project::kFileName, [] (const String&) { return String ("{ half a"); }); });
    tamper ("the project file taken out, and off the list", [&] (auto& m, auto& fs) { for (size_t i = 0; i < fs.size(); ++i) if (fs[i].first.endsWith (Project::kFileName)) { fs.erase (fs.begin() + (long) i); break; } auto* l = m.getProperty ("files").getArray(); for (int i = l->size(); --i >= 0;) if ((*l)[i]["path"].toString().endsWith (Project::kFileName)) l->remove (i); });
    project ("the project names another song", [] (auto& o) { o.setProperty ("song", "Other.prv"); });
    project ("the project has no identity", [] (auto& o) { o.setProperty ("project", ""); });
    project ("the project from a newer version", [] (auto& o) { o.setProperty ("format", 99); });
    project ("the project names a file that isn't there", [] (auto& o) { (*o.getProperty ("assets").getArray())[0].getDynamicObject()->setProperty ("file", "Assets/Wavetables/None.wav"); });
    project ("the project names other contents for a file", [] (auto& o) { (*o.getProperty ("assets").getArray())[0].getDynamicObject()->setProperty ("sha256", String::repeatedString ("0", 64)); });
    {   // an asset the project forgets, with nothing said in the list: opened, and named as missing
        ZipReader z; String w; z.open (zip, w); std::vector<std::pair<String, juce::MemoryBlock>> fs; juce::var m; for (const auto& e : z.entries()) { juce::MemoryBlock mb; z.readAll (e, mb, 1 << 28, w); if (e.path.endsWith ("/Manifest.json")) m = juce::JSON::parse (mb.toString()); else fs.push_back ({ e.path, mb }); }
        rewrite (*m.getDynamicObject(), fs, Project::kFileName, [] (const String& t) { auto v = juce::JSON::parse (t); v["assets"].getArray()->remove (0); return juce::JSON::toString (v); });
        const auto t = juce::JSON::toString (m); fs.push_back ({ "Dark Bristol Roller/Manifest.json", juce::MemoryBlock (t.toRawUTF8(), t.getNumBytesAsUTF8()) }); const auto f = there.getChildFile ("t2.zip"); ZipWriter wr; String h; wr.open (f, w); for (const auto& [n, mb] : fs) wr.add (n, mb.getData(), mb.getSize(), false, h, w); wr.finish (w);
        const auto x = openArchive (f, fresh ("into")), full = openArchive (zip, fresh ("into2")); check (x.ok && ! x.complete() && x.missing.size() == 1 && full.complete(), "a needed file nobody mentions: opened, never called complete: " + x.missing.joinIntoString (", "));
    }
    {   // the drive goes away halfway through the unpacking
        const auto into = fresh ("into"); int n = 0; const auto x = openArchive (zip, into, [&] (double) { if (++n == 4) into.deleteRecursively(); return true; }); check (! x.ok && ! into.getChildFile ("Dark Bristol Roller").exists(), "the drive goes halfway: said, never called restored: " + x.why);
    }
    {   // two of the same at once: each in its own folder
        const auto into = fresh ("into"); OpenedArchive a[4]; std::vector<std::thread> t; for (auto& r1 : a) t.emplace_back ([&into, &zip, &r1] { r1 = openArchive (zip, into); }); for (auto& x : t) x.join(); int okd = 0; std::set<String> seen; for (auto& r1 : a) if (r1.ok) { ++okd; seen.insert (r1.folder.getFullPathName()); Project one; if (Project::ofSong (r1.song, one) != Project::Read::Ok) okd = -99; }
        check (okd == 4 && (int) seen.size() == okd && ! leftovers (into), String (okd) + " of 4 openings at once done, each in a folder of its own");
        ArchiveResult b[3]; t.clear(); for (auto& r1 : b) t.emplace_back ([&j, &out, &r1] { auto k = j; k.target = out.getChildFile ("at once.zip"); r1 = makeArchive (k); }); for (auto& x : t) x.join(); int made = 0; for (auto& r1 : b) made += r1.ok; ArchiveInfo i; String w; check (made == 1 && readArchive (out.getChildFile ("at once.zip"), i, w) && ! leftovers (out), "three archives to one name at once: one made, whole; the others say so");
    }
    #if JUCE_LINUX
    {   // a part file that another copy of the app is writing is told from one left by a crash
        const auto part = archivePart (out.getChildFile ("live.zip")); int up[2], down[2]; pipe (up); pipe (down); const auto pid = fork();
        if (pid == 0) { auto k = j; k.target = out.getChildFile ("live.zip"); k.part = part; bool told = false; k.progress = [&] (int, double) { if (! told) { told = true; char c = 1; if (write (up[1], &c, 1) != 1 || read (down[0], &c, 1) < 0) {} } return false; }; makeArchive (k); _exit (0); }
        char c = 0; const bool got = read (up[0], &c, 1) == 1; const bool live = archiveIsBeingMade (part); if (write (down[1], &c, 1) != 1) {} int st = 0; waitpid (pid, &st, 0); check (got && live && ! archiveIsBeingMade (part), "an archive being made by another copy of the app is seen as that; afterwards not"); for (int q : { up[0], up[1], down[0], down[1] }) close (q);
    }
    #endif
    { const auto into = fresh ("into"); filesafe::faultHook() = [] (const String& w, const File& f) { return w == "unpack" && f.getFileName() == "Song Notes.md"; }; const auto x = openArchive (zip, into); filesafe::faultHook() = nullptr; check (! x.ok && into.getNumberOfChildFiles (File::findFilesAndDirectories) == 0, "the disk fails halfway: nothing left"); }
    { const auto into = fresh ("into"); int n = 0; const auto x = openArchive (zip, into, [&] (double) { return ++n < 4; }); check (! x.ok && x.why == "STOPPED" && into.getNumberOfChildFiles (File::findFilesAndDirectories) == 0, "stopped halfway: nothing left"); }
    check (! leftovers (root), "no temporary files anywhere");
}

static void installers()
{
    std::printf ("== R04: installers\n");
    const auto d = fresh ("installer"); installerStore() = d.getChildFile ("store");
    const auto app = d.getChildFile ("app"); app.createDirectory(); app.getChildFile ("Resources").createDirectory(); app.getChildFile ("program").replaceWithText ("the program"); app.getChildFile ("Resources/font.ttf").replaceWithText ("a font");
    const auto copy = d.getChildFile ("copy"); app.copyDirectoryTo (copy); String how;
    check (sameTree (app, copy, how), "the same app: " + how);
    copy.getChildFile ("Resources/font.ttf").replaceWithText ("A font"); check (! sameTree (app, copy, how), "the program the same, one other file different: not verified (" + how + ")");
    copy.getChildFile ("Resources/font.ttf").replaceWithText ("a font"); copy.getChildFile ("Resources/more").replaceWithText ("x"); check (! sameTree (app, copy, how) && ! sameTree (copy, app, how), "a file added: not verified (" + how + ")");
    Installer i; String why; const auto setup = d.getChildFile ("Setup.exe"); setup.replaceWithText ("something");
    check (! addInstaller (setup, false, i, why) && ! storedInstaller().valid(), "one that can't be looked into isn't kept unless asked: " + why);
    const bool kept = addInstaller (setup, true, i, why); if (! kept) std::printf ("     %s\n", why.toRawUTF8()); check (kept && ! i.verified && storedInstaller (true).valid() && ! storedInstaller().verified, "asked: kept, and NOT VERIFIED (" + i.how + ")");
    i.file.replaceWithText ("somethinG"); check (! storedInstaller (true).valid(), "the kept copy changed since: not used");
    {   // a ZIP of the program that is running, and the same with one byte more in a file
        #if JUCE_MAC
        if (! runningApp().hasFileExtension ("app")) std::printf ("     (run from a plain folder: the signed app's own checks are in the signed run)\n");
        #endif
        const auto me = runningApp(); const auto z1 = d.getChildFile ("app.zip"), z2 = d.getChildFile ("app2.zip"); juce::int64 total = 0; for (const auto& f : me.findChildFiles (File::findFiles, true)) total += f.getSize();
        if (total < ((juce::int64) 1 << 30))
        {
            for (auto z : { z1, z2 }) { ZipWriter w; String h; w.open (z, why); bool first = true; for (const auto& f : me.findChildFiles (File::findFiles, true)) { juce::MemoryBlock mb; f.loadFileAsData (mb); if (z == z2 && first) mb.append ("!", 1); first = false; w.add ((me.hasFileExtension ("app") ? me.getFileName() + "/" : String()) + filesafe::relativePath (f, me), mb.getData(), mb.getSize(), false, h, why); } w.finish (why); }
            // (links and empty folders in a build folder can't be in this ZIP: compared where there are none)
            bool plain = true; for (const auto& f : me.findChildFiles (File::findFilesAndDirectories, true)) plain = plain && ! f.isSymbolicLink() && ! (f.isDirectory() && f.getNumberOfChildFiles (File::findFilesAndDirectories) == 0);
            if (plain) { const bool ok1 = addInstaller (z1, false, i, why); if (! ok1) std::printf ("     %s\n", why.toRawUTF8()); 
               #if JUCE_MAC
                if (me.hasFileExtension ("app")) check (ok1 && i.verified && i.signing.startsWith ("signature valid"), "a ZIP of this signed app: VERIFIED by the Mac's own codesign (" + i.how + "; " + i.signing + ")");
                else
                // (NEW-089) here the program is a file in a plain folder, not a signed app: the Mac's own codesign must refuse it, and so must the app, though every file is the same
                check (! ok1 && ! i.verified && i.how.startsWith ("all ") && i.how.contains ("signature not valid"), "a ZIP of the very program running, not a signed app: the same files, and NOT VERIFIED (" + i.how + ")");
               #else
                check (ok1 && i.verified && i.sha256 == sha256Of (z1), "a ZIP of the very program running: VERIFIED (" + i.how + ")");
               #endif
                 check (! addInstaller (z2, false, i, why), "one byte more in one file: " + why); }
            else std::printf ("     NOT RUN: the program's own folder has links in it here\n");
        }
    }
   #if JUCE_MAC
    {   // (NEW-089) the Mac's real codesign: a small app signed here is valid; one of its files changed, or no signature at all, is not
        const auto real = d.getChildFile ("Real.app"), in = real.getChildFile ("Contents"); in.getChildFile ("MacOS").createDirectory(); in.getChildFile ("Resources").createDirectory();
        const bool put = File ("/usr/bin/true").copyFileTo (in.getChildFile ("MacOS/Real")) && in.getChildFile ("Resources/note.txt").replaceWithText ("one")
            && in.getChildFile ("Info.plist").replaceWithText ("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<!DOCTYPE plist PUBLIC \"-//Apple//DTD PLIST 1.0//EN\" \"http://www.apple.com/DTDs/PropertyList-1.0.dtd\">\n<plist version=\"1.0\"><dict><key>CFBundleExecutable</key><string>Real</string><key>CFBundleIdentifier</key><string>com.twistedgenetics.test.real</string><key>CFBundlePackageType</key><string>APPL</string></dict></plist>\n");
        in.getChildFile ("MacOS/Real").setExecutePermission (true);
        const auto sign = runTool ({ "/usr/bin/codesign", "--force", "--sign", "-", real.getFullPathName() }, 60000); String said, said2;
        const bool valid = put && sign.good() && signatureOf (real, said); in.getChildFile ("Resources/note.txt").replaceWithText ("two"); const bool changed = signatureOf (real, said2);
        check (valid && ! changed, "the Mac's own codesign: signed: " + said + "; one file changed since: " + said2 + (sign.good() ? String() : " [signing: " + sign.output + "]"));
    }
   #endif
    std::printf ("== WP3-IR2: installers when things go wrong (the Mac's tools played by the test)\n");
    #if ! JUCE_WINDOWS
    {
        const auto a = runTool ({ "/bin/sh", "-c", "echo out; echo err >&2" }, 5000), b = runTool ({ "/bin/sh", "-c", "exit 3" }, 5000), c = runTool ({ "/no/such/tool" }, 5000), e = runTool ({ "/bin/sh", "-c", "kill -9 $$" }, 5000), t = runTool ({ "/bin/sleep", "20" }, 150), big = runTool ({ "/bin/sh", "-c", "i=0; while [ $i -lt 4000 ]; do echo 0123456789012345678901234567890123456789; i=$((i+1)); done" }, 20000);
        check (a.good() && a.output.contains ("out") && a.output.contains ("err") && b.finished && b.exitCode == 3 && ! b.good() && ! c.good() && ! e.good() && t.started && ! t.finished && ! t.good() && big.good() && big.output.length() > 160000, "a tool: 0 is good; another answer, no such tool, killed, too slow: none is; 160 kB of talk doesn't hold it up");
    }
    #endif
    {
        const auto me = d.getChildFile ("app"); juce::ignoreUnused (me); const auto dmg = d.getChildFile ("Twisted.dmg"); dmg.replaceWithText ("image one");
        struct Play { int attach = 0, verify = 0; bool attachStarts = true, attachEnds = true, verifyStarts = true, verifyEnds = true, mounts = true, sameApp = true; int detached = 0; String detachedAt, mountedAt; std::function<void()> during; } pl;
        installerTools() = [&pl] (const juce::StringArray& c, int) -> ToolRun
        {
            if (c[1] == "attach") { const File m (c[c.size() - 1]); pl.mountedAt = m.getFullPathName(); if (pl.during) pl.during(); if (pl.mounts) { const auto a = m.getChildFile ("Twisted Tracker.app"); if (pl.sameApp) runningApp().copyDirectoryTo (a); else { a.createDirectory(); a.getChildFile ("x").replaceWithText ("x"); } } return { pl.attachStarts, pl.attachEnds, pl.attachEnds ? pl.attach : -1, {} }; }
            if (c[1] == "detach") { ++pl.detached; pl.detachedAt = c[2]; return { true, true, 0, {} }; }
            if (c[1] == "--verify") return { pl.verifyStarts, pl.verifyEnds, pl.verifyEnds ? pl.verify : -1, pl.verify != 0 ? "a sealed resource is missing" : "" };
            return { true, true, 0, "Identifier=com.twisted\nSignature=adhoc\n" };
        };
        juce::int64 mine = 0; bool plain = true; for (const auto& f : runningApp().findChildFiles (File::findFilesAndDirectories, true)) { mine += f.getSize(); plain = plain && ! f.isSymbolicLink(); }
        auto folders = [] { int n = 0; for (const auto& f : installerStore().findChildFiles (File::findDirectories, false)) n += f.getNumberOfChildFiles (File::findDirectories); return n; };
        if (plain && mine < ((juce::int64) 1 << 30))
        {
            bool r = addInstaller (dmg, false, i, why); if (! r) std::printf ("     %s\n", why.toRawUTF8());
            check (r && i.verified && i.signing.startsWith ("signature valid; Identifier=com.twisted") && storedInstaller (true).verified && pl.detached == 1 && pl.detachedAt == pl.mountedAt && folders() == 1, "control: the same app, signature confirmed: VERIFIED, our own image let go once, one kept");
            const auto good = storedInstaller (true); const auto goodSha = good.sha256; dmg.replaceWithText ("image two");
            auto still = [&] { const auto n = storedInstaller (true); return n.valid() && n.sha256 == goodSha && n.verified && folders() == 1; };
            pl = {}; pl.verify = 1; check (! addInstaller (dmg, false, i, why) && still() && i.signing.startsWith ("signature not valid"), "the signature is refused: " + why + "; the last one still kept");
            pl = {}; pl.verifyStarts = pl.verifyEnds = false; check (! addInstaller (dmg, false, i, why) && still() && ! i.signing.contains ("valid"), "the signature tool doesn't start (it says nothing): never 'valid': " + i.signing);
            pl = {}; pl.verifyEnds = false; check (! addInstaller (dmg, false, i, why) && still() && ! i.signing.contains ("valid"), "it never ends: " + i.signing);
            pl = {}; pl.attach = 1; pl.mounts = false; check (! addInstaller (dmg, false, i, why) && still() && pl.detached == 0, "the image doesn't open: nothing of anyone else's is let go: " + why);
            pl = {}; pl.attachEnds = false; check (! addInstaller (dmg, false, i, why) && still() && pl.detached == 1 && pl.detachedAt == pl.mountedAt, "it took too long but did mount: let go: " + why);
            pl = {}; pl.sameApp = false; check (! addInstaller (dmg, false, i, why) && still(), "another app in it: " + why);
            pl = {}; { bool stopNow = false; pl.during = [&] { stopNow = true; }; check (! addInstaller (dmg, true, i, why, [&] { return stopNow; }) && why == "STOPPED" && still(), "stopped halfway: the last one still kept"); }
            for (const char* step : { "copy", "publish" }) { pl = {}; filesafe::faultHook() = [step] (const String& w, const File& f) { return w == step && f.getFileName() != "installer.json"; }; check (! addInstaller (dmg, true, i, why) && still(), String ("the disk refuses at '") + step + "': " + why + "; the last one still kept"); filesafe::faultHook() = nullptr; }
            pl = {}; filesafe::faultHook() = [] (const String& w, const File& f) { return w == "publish" && f.getFileName() == "installer.json"; }; check (! addInstaller (dmg, true, i, why) && still(), "its record can't be written: " + why + "; the last one still kept, whole"); filesafe::faultHook() = nullptr;
            // the picked file is changed while it is looked into: what is kept is what was looked at
            pl = {}; const auto two = sha256Of (dmg); pl.during = [&] { dmg.replaceWithText ("swapped"); }; r = addInstaller (dmg, false, i, why); check (r && i.sha256 == two && storedInstaller (true).sha256 == two && sha256Of (dmg) != two && folders() == 1, "the picked file changed meanwhile: the copy that was checked is the one kept; the same name replaced in one step, the old one gone");
        }
        else std::printf ("     NOT RUN: the program's own folder is too big or has links here\n");
        installerTools() = nullptr;
    }
    installerStore() = root.getChildFile ("none");
}

#if JUCE_MAC
// (NEW-089; owner / ChatGPT, 26 Dec 2026) nothing played: this program inside a signed app of its own (tools/gui_audit/signed_project_test.sh), looked into by the
// Mac's own hdiutil and codesign, as the app does with its own disk image. Only when it was started from such an app
static void signedInstallers()
{
    const auto me = runningApp();
    if (! me.hasFileExtension ("app")) { std::printf ("== NEW-089: the signed app - NOT RUN here (started from a plain folder)\n"); return; }
    std::printf ("== NEW-089: a signed app, looked into by macOS itself\n");
    const auto d = fresh ("signed"); installerStore() = d.getChildFile ("store"); installerTools() = nullptr; String why, said;
    const auto tool = [] (const StringArray& c) { const auto r = runTool (c, 120000); if (! r.good()) std::printf ("     %s: %s\n", c.joinIntoString (" ").toRawUTF8(), r.output.toRawUTF8()); return r.good(); };
    // each image: a copy of this app, changed as asked
    const auto image = [&] (const String& name, const std::function<bool (const File&)>& change)
    {
        const auto from = d.getChildFile (name), a = from.getChildFile (me.getFileName()), out = d.getChildFile (name + ".dmg"); from.createDirectory();
        bool ok = tool ({ "/usr/bin/ditto", me.getFullPathName(), a.getFullPathName() }) && change (a);
        for (int t = 0; ok && t < 4; ++t) { if (tool ({ "/usr/bin/hdiutil", "create", "-volname", name, "-srcfolder", from.getFullPathName(), "-ov", "-format", "UDZO", out.getFullPathName() })) return out; juce::Thread::sleep (3000); }
        check (false, "the test's own disk image was made: " + name); return File();
    };
    const auto sign = [&] (const File& a) { return tool ({ "/usr/bin/codesign", "--force", "--deep", "--sign", "-", a.getFullPathName() }); };
    const auto note = [] (const File& a) { return a.getChildFile ("Contents/Resources/note.txt"); };
    check (signatureOf (me, said), "this app itself: " + said);
    Installer i;
    const auto good = image ("good", [] (const File&) { return true; });
    const bool ok = addInstaller (good, false, i, why); const auto sha = i.sha256;
    check (ok && i.verified && i.signing.startsWith ("signature valid") && storedInstaller (true).verified, "a valid signed app in a disk image: accepted, VERIFIED (" + i.how + "; " + i.signing + ") " + why);
    const auto still = [&] { const auto n = storedInstaller (true); return ok && n.valid() && n.verified && n.sha256 == sha && sha256Of (n.file) == sha; };
    struct Case { const char* name; std::function<bool (const File&)> change; bool validSignature; };
    for (const auto& c : std::vector<Case> {
        { "changed", [&] (const File& a) { return note (a).replaceWithText ("changed after signing"); }, false },
        { "unsigned", [&] (const File& a) { return tool ({ "/usr/bin/codesign", "--remove-signature", a.getFullPathName() }); }, false },
        { "resigned", [&] (const File& a) { return note (a).replaceWithText ("another app") && sign (a); }, true } })
    {
        const auto dmg = image (c.name, c.change); String s; const bool v = signatureOf (d.getChildFile (c.name).getChildFile (me.getFileName()), s);
        check (v == c.validSignature, String (c.name) + ": macOS says " + s);
        check (! addInstaller (dmg, false, i, why) && ! i.verified && still(), String (c.name) + ": refused (" + why + "); the verified one kept before is still there, whole");
    }
    const auto junk = d.getChildFile ("junk.dmg"); junk.replaceWithText ("not an image");
    check (! addInstaller (junk, false, i, why) && still(), "not a disk image at all: refused (" + why + "); the verified one is still there");
    installerStore() = root.getChildFile ("none");
}
#endif

static void neverOver()
{
    std::printf ("== WP3-IR1: a name taken meanwhile is never written over\n");
    const auto d = fresh ("over"); String why;
    auto make = [&] (bool folder) { const auto f = d.getChildFile ("mine"); f.deleteRecursively(); if (folder) { f.createDirectory(); f.getChildFile ("a.txt").replaceWithText ("mine"); } else f.replaceWithText ("mine"); return f; };
    for (bool folder : { false, true })
        for (int way = 0; way < 3; ++way)   // 0: the system's own step; 1: without it; 2: nor hard links
        {
            if (folder && way == 2) continue;
            const String label = String (folder ? "a folder" : "a file") + (way == 0 ? "" : way == 1 ? ", no exclusive rename" : ", no exclusive rename and no links");
            auto hook = [way] (const String& w, const File&) { return (w == "no step" && way > 0) || (w == "no link" && way > 1); };
            const auto to = d.getChildFile ("to"); to.deleteRecursively();
            filesafe::faultHook() = hook; auto from = make (folder);
            check (filesafe::putNew (from, to) && ! from.exists() && (folder ? to.getChildFile ("a.txt") : to).loadFileAsString() == "mine", label + ": control, put in place");
            from = make (folder); if (folder) to.getChildFile ("a.txt").replaceWithText ("theirs"); else to.replaceWithText ("theirs");
            check (! filesafe::putNew (from, to) && (folder ? to.getChildFile ("a.txt") : to).loadFileAsString() == "theirs" && from.exists(), label + ": there already: refused, both kept");
            to.deleteRecursively();
            filesafe::faultHook() = [hook, folder] (const String& w, const File& t) { if (w == "claim") { if (folder) { t.createDirectory(); t.getChildFile ("a.txt").replaceWithText ("theirs"); } else t.replaceWithText ("theirs"); } return hook (w, t); };
            if (way > 0) check (! filesafe::putNew (from, to) && (folder ? to.getChildFile ("a.txt") : to).loadFileAsString() == "theirs" && from.exists(), label + ": it comes there at the last moment: refused, both kept");
            // (a folder's name taken by a file, and the other way round)
            to.deleteRecursively(); if (folder) to.replaceWithText ("theirs"); else to.createDirectory();
            filesafe::faultHook() = hook; check (! filesafe::putNew (from, to) && to.exists() && from.exists(), label + ": the name taken by the other kind: refused");
            filesafe::faultHook() = nullptr;
        }
    {   // the exclusive copy stops partway: only our own unfinished file goes
        const auto to = d.getChildFile ("to"); to.deleteRecursively(); const auto from = make (false);
        filesafe::faultHook() = [] (const String& w, const File&) { return w == "no step" || w == "no link" || w == "claimed copy"; };
        check (! filesafe::putNew (from, to) && ! to.exists() && from.existsAsFile(), "the disk refuses inside the claimed name: nothing left under it"); filesafe::faultHook() = nullptr;
    }
    {   // many jobs for one name at once: one gets it, whole; nobody's working file is touched by another
        const auto to = d.getChildFile ("race.wav"); std::vector<std::thread> t; std::atomic<int> won { 0 }; std::atomic<int> bad { 0 };
        for (int round = 0; round < 25; ++round)
        {
            to.deleteFile(); won = 0; t.clear();
            for (int k = 0; k < 6; ++k) t.emplace_back ([&, k] { const auto src = d.getChildFile ("src" + String (k)); src.replaceWithText (String::repeatedString (String (k), 20000)); String w; if (filesafe::copyNew (src, to, w)) ++won; });
            for (auto& x : t) x.join();
            const auto got = to.loadFileAsString(); if (won != 1 || got.length() != 20000 || ! got.containsOnly (got.substring (0, 1))) ++bad;
        }
        check (bad == 0 && ! leftovers (d), "six copies to one name at once, 25 times: exactly one wins, whole, nothing left");
        t.clear(); std::atomic<int> fine { 0 };
        for (int k = 0; k < 6; ++k) t.emplace_back ([&, k] { for (int i = 0; i < 25; ++i) { String w; if (filesafe::writeText (d.getChildFile ("same.json"), String::repeatedString (String (k), 5000), w)) ++fine; } });
        for (auto& x : t) x.join();
        const auto got = d.getChildFile ("same.json").loadFileAsString(); check (fine == 150 && got.length() == 5000 && got.containsOnly (got.substring (0, 1)) && ! leftovers (d), "six writers of one file at once: every write whole");
    }
    std::set<String> names; for (int i = 0; i < 1000; ++i) names.insert (filesafe::staging (d.getChildFile ("x.zip"), ".part").getFileName()); check (names.size() == 1000, "a working name is never used twice");
    { juce::var v; juce::int64 n = 0, t = std::numeric_limits<juce::int64>::max() - 5; check (filesafe::parseJson ("{\"a\":[1,{\"b\":\"[[[[\"}]}", v) && ! filesafe::parseJson (String::repeatedString ("[", 200000), v) && ! filesafe::parseJson ("{\"a\":", v), "JSON: ours reads; 200 000 nested lists and a cut one are refused"); 
      check (filesafe::wholeNumber (juce::var ((juce::int64) 5000000000), n) && n == 5000000000 && ! filesafe::wholeNumber (juce::var (-1), n) && ! filesafe::wholeNumber (juce::var (1e300), n) && ! filesafe::wholeNumber (juce::var ("7"), n) && filesafe::addTo (t, 5) && ! filesafe::addTo (t, 1), "sizes: whole numbers from 0; a sum never runs over"); }
}

static void places()
{
    std::printf ("== item 6: storage places\n");
    using namespace prv::storage;
    for (const auto& i : all()) storage::reset (i.place);
    bool before = true; for (const auto& i : all()) before = before && ! isSet (i.place);
    check (before && folder (Place::Songs) == File() && folder (Place::Exports) == File() && folder (Place::Instruments).getFileName() == "Instruments" && folder (Place::Feedback) == File::getSpecialLocation (File::userDesktopDirectory), "nothing set: as it was before the page");
    const auto a = fresh ("place a"), b = fresh ("place b"); a.getChildFile ("mine.wav").replaceWithText ("x"); String why; const auto was = treeOf (a);
    check (storage::set (Place::Exports, a, why) && folder (Place::Exports) == a && check (Place::Exports).state == State::Ready, "set");
    check (storage::set (Place::Exports, b, why) && treeOf (a) == was && b.getNumberOfChildFiles (File::findFilesAndDirectories) == 0, "changed: the old folder as it was, nothing in the new one");
    check (! storage::set (Place::Exports, root.getChildFile ("not there"), why) && folder (Place::Exports) == b, "a folder that isn't there: refused, the old choice kept (" + why + ")");
    filesafe::faultHook() = [] (const String& w, const File&) { return w == "write"; }; check (! storage::set (Place::Songs, a, why) && ! isSet (Place::Songs), "one that can't be written in: " + why); filesafe::faultHook() = nullptr;
    b.deleteRecursively(); check (check (Place::Exports).state == State::Gone && folder (Place::Exports) == b, "taken away: said, the choice stays, nothing else is used instead");
    prefs().setValue ("placeBackups", "/Volumes/NO SUCH DRIVE/Backups"); { const auto st = check (Place::Backups); check (st.state == State::NotConnected && st.drive == "NO SUCH DRIVE", "a drive that isn't connected: said by its name"); }
    prefs().saveIfNeeded(); { juce::PropertiesFile again (prefs().getFile(), juce::PropertiesFile::Options()); check (again.getValue ("placeExports") == b.getFullPathName(), "kept in the settings file"); }
    resetAll(); check (! isSet (Place::Exports) && ! isSet (Place::Backups), "RESTORE ALL DEFAULTS");
    prefs().setValue ("synthPresets", "one"); storage::set (Place::Presets, a, why); const auto f = a.getChildFile ("Synth Presets.txt"); check (f.loadFileAsString() == "one" && prefs().getValue ("synthPresets") == "one", "WP3-D3: the presets copied, the app's own kept");
    prefs().setValue ("synthPresets", "two"); check (copyPresets (why) && f.loadFileAsString() == "two", "... and again after a change"); prefs().removeValue ("synthPresets"); check (copyPresets (why) && f.loadFileAsString() == "two", "the last preset removed in the app: the copy isn't deleted"); storage::reset (Place::Presets);
    // (PW.12, ChatGPT's review) a folder with somebody else's preset files in it: never written over, by choosing the folder or by a later save
    {
        const auto box = root.getChildFile ("Dropbox"), folder1 = box.getChildFile ("Presets"); folder1.createDirectory(); const auto theirs = folder1.getChildFile ("Synth Presets.txt"), mine = folder1.getChildFile ("Synth Presets (2).txt"), same = folder1.getChildFile ("EQ Presets.txt"); theirs.replaceWithText ("another computer's"); same.replaceWithText ("equal"); const auto at = same.getLastModificationTime();
        prefs().setValue ("synthPresets", "mine 1"); prefs().setValue ("eqPresets", "equal"); check (storage::set (Place::Default, box, why) && theirs.loadFileAsString() == "another computer's", "DEFAULT FOLDER with another computer's presets in it: theirs untouched"); check (mine.loadFileAsString() == "mine 1", "... and the copy is beside it");
        check (same.loadFileAsString() == "equal" && same.getLastModificationTime() == at && ! folder1.getChildFile ("EQ Presets (2).txt").exists(), "a file that says the same is taken as the copy: not written, not doubled");
        prefs().setValue ("synthPresets", "mine 2"); prefs().setValue ("eqPresets", "equal 2"); check (copyPresets (why) && mine.loadFileAsString() == "mine 2" && same.loadFileAsString() == "equal 2" && theirs.loadFileAsString() == "another computer's" && folder1.getNumberOfChildFiles (File::findFiles, "Synth*") == 2 && folder1.getNumberOfChildFiles (File::findFiles, "EQ*") == 1, "presets saved later: the app's own copies kept up, no more files");
        mine.replaceWithText ("changed by hand"); prefs().setValue ("synthPresets", "mine 3"); check (copyPresets (why) && mine.loadFileAsString() == "changed by hand" && folder1.getChildFile ("Synth Presets (3).txt").loadFileAsString() == "mine 3", "a copy changed outside the app: kept as it is");
        storage::reset (Place::Default); prefs().removeValue ("eqPresets"); prefs().removeValue ("synthPresets"); prefs().removeValue ("presetCopy Synth Presets.txt"); prefs().removeValue ("presetCopy EQ Presets.txt");
    }
}

// (PW.8 review E03) the archive restored by another run of the program, after the folder the samples came from has gone:
// `prv_project_test e03make <samples> <out>` then `prv_project_test e03open <zip> <into>`; tools/ci/restore_test.py does both
static int restoreMake (const File& samples, const File& out)
{
    auto s = std::make_shared<Song>(); s->name = "RESTORE"; s->blocks.assign (1, Block {}); s->sequence = { 0 }; s->blocks[0].lines = 64;
    int i = 0; auto wavs = samples.findChildFiles (File::findFiles, false, "*.wav"); wavs.sort();
    for (const auto& f : wavs) { String e; if (! importSample (f, s->instruments[(size_t) i], e)) { std::printf ("%s\n", e.toRawUTF8()); return 1; } for (int l = i * 4; l < 64; l += 16) s->blocks[0].at (l, i) = Cell { (uint8_t) (22 + i), (uint8_t) (i + 1), 0, 0 }; ++i; }
    ArchiveJob j; j.song = s; j.name = "Restore"; j.target = out.getChildFile ("Restore.zip"); j.with.installer = j.with.mixdown = j.with.images = false; const auto r = makeArchive (j);
    const auto a = play (*s); out.getChildFile ("before.f32").replaceWithData (a.data(), a.size() * sizeof (float));
    std::printf ("%d samples, archive %s, complete %s\n", i, r.ok ? "made" : r.why.toRawUTF8(), r.complete() ? "yes" : "NO"); return r.ok && i > 0 ? 0 : 1;
}
static int restoreOpen (const File& zip, const File& into)
{
    const auto o = openArchive (zip, into); if (! o.ok) { std::printf ("%s\n", o.why.toRawUTF8()); return 1; }
    auto s = readFile (o.song); const auto a = play (*s); into.getChildFile ("after.f32").replaceWithData (a.data(), a.size() * sizeof (float));
    // ... and from the .prvi files alone: every instrument emptied, then loaded from its file
    int n = 0; auto fs = o.folder.getChildFile ("Instruments").findChildFiles (File::findFiles, false, "*.prvi"); fs.sort();
    for (int k = 0; k < kMaxInstruments; ++k) { s->instruments[(size_t) k].data.clear(); s->instruments[(size_t) k].sourcePath.clear(); }
    for (const auto& f : fs) { InstrumentFile in; String e; const int at = f.getFileName().substring (0, 2).getHexValue32() - 1; if (! loadInstrumentFile (f, in, e)) { std::printf ("%s\n", e.toRawUTF8()); return 1; } prepareInstrument (in, at); placeInstrument (*s, at, in); ++n; }
    const auto b = play (*s); into.getChildFile ("prvi.f32").replaceWithData (b.data(), b.size() * sizeof (float));
    std::printf ("opened %s; %d instrument files\n", o.folder.getFullPathName().toRawUTF8(), n); return 0;
}

int main (int argc, char** argv)
{
    if (argc == 4 && String (argv[1]) == "e03make") return restoreMake (File (String::fromUTF8 (argv[2])), File (String::fromUTF8 (argv[3])));
    if (argc == 4 && String (argv[1]) == "e03open") return restoreOpen (File (String::fromUTF8 (argv[2])), File (String::fromUTF8 (argv[3])));
    root = File::getSpecialLocation (File::tempDirectory).getChildFile ("prv-project-test"); root.deleteRecursively(); root.createDirectory();
    notes::journalFolder() = root.getChildFile ("journal");
    hashes(); neverOver(); notesRules(); projects(); zips(); archives(); installers();
   #if JUCE_MAC
    signedInstallers();
   #endif
    places();
    if (juce::SystemStats::getEnvironmentVariable ("PRV_KEEP", {}).isEmpty()) root.deleteRecursively();
    std::printf ("%d checks, %d failed\n%s\n", checks, failures, failures == 0 ? "PASSED" : "FAILED");
    return failures == 0 ? 0 : 1;
}
