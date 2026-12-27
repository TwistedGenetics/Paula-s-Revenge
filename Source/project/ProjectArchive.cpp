// Paula's Revenge - (PW-WP3) see ProjectArchive.h
#include "ProjectArchive.h"
#include "ZipStream.h"
#include "../AutosaveFile.h"
#include "../SongFile.h"

namespace prv
{
namespace
{
    constexpr const char* kManifest = "Manifest.json";
    constexpr int kManifestFormat = 1;
    constexpr size_t kMostManifest = 16 << 20;

    juce::var strings (const juce::StringArray& a) { juce::Array<juce::var> v; for (const auto& s : a) v.add (s); return v; }
    juce::StringArray stringsOf (const juce::var& v) { juce::StringArray a; if (const auto* l = v.getArray()) for (const auto& s : *l) a.add (s.toString()); return a; }
    juce::var pluginsJson (const std::vector<PluginNeed>& ps)
    {
        juce::Array<juce::var> l;
        for (const auto& p : ps)
        {
            auto* o = new juce::DynamicObject();
            o->setProperty ("name", p.name); o->setProperty ("maker", p.maker); o->setProperty ("format", p.format); o->setProperty ("identifier", p.id); o->setProperty ("versionInstalled", p.version);
            o->setProperty ("installed", p.installed); o->setProperty ("usedBy", p.usedBy); o->setProperty ("controls", strings (p.controls));
            l.add (juce::var (o));
        }
        return l;
    }
    std::vector<PluginNeed> pluginsOf (const juce::var& v)
    {
        std::vector<PluginNeed> out;
        if (const auto* l = v.getArray()) for (const auto& o : *l)
            out.push_back ({ o["name"].toString(), o["maker"].toString(), o["format"].toString(), o["identifier"].toString(), o["versionInstalled"].toString(), o["usedBy"].toString(), (bool) o["installed"], stringsOf (o["controls"]) });
        return out;
    }
    juce::String size (juce::int64 b) { return juce::File::descriptionOfSizeInBytes (b); }
}

juce::int64 archiveEstimate (const ArchiveJob& j, const std::vector<AssetReport>& as, juce::int64 songBytes)
{
    juce::int64 n = songBytes + 65536;
    for (const auto& a : as) if (a.local != juce::File()) n += a.asset.bytes;
    if (j.with.installer && j.installer.valid()) n += j.installer.bytes;
    if (j.with.instruments) n += songBytes;   // (roughly: the same samples again)
    if (j.with.images && j.project.valid())
        for (const char* d : { "Images", "References" }) for (const auto& f : j.project.folder.getChildFile (d).findChildFiles (juce::File::findFiles | juce::File::ignoreHiddenFiles, true, "*", juce::File::FollowSymlinks::no)) n += f.getSize();
    if (j.with.originals && j.song != nullptr) for (const auto& in : j.song->instruments) if (! in.sourcePath.empty()) n += juce::File::isAbsolutePath (juce::String (in.sourcePath)) ? juce::File (juce::String::fromUTF8 (in.sourcePath.c_str())).getSize() : 0;
    return n;
}

static juce::String lockName (const juce::File& part) { return "prv-archive-" + sha256Of (part.getFullPathName()).substring (0, 24); }
juce::File archivePart (const juce::File& target) { return filesafe::staging (target, ".part"); }
bool archiveIsBeingMade (const juce::File& part) { juce::InterProcessLock l (lockName (part)); return ! l.enter (0); }

ArchiveResult makeArchive (const ArchiveJob& j)
{
    ArchiveResult r;
    bool stopped = false;
    auto go = [&] (int step, double part) { if (! stopped && j.progress && ! j.progress (step, part)) stopped = true; return ! stopped; };
    const StopFn stop = [&] { return stopped; };
    juce::String why;
    // whatever happens, only a finished archive stays: the part file and the working folder go when this ends
    const auto part = j.part != juce::File() ? j.part : archivePart (j.target);
    juce::InterProcessLock mine (lockName (part));   // (goes with the app if that stops: another copy can tell an abandoned part file from one being written)
    mine.enter (0);
    const auto work = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("Twisted Tracker " + juce::Uuid().toString());
    struct Clear { juce::File a, b; ~Clear() { a.deleteFile(); b.deleteRecursively(); } } clear { part, work };
    auto fail = [&] (const juce::String& w) { r.ok = false; r.stopped = stopped || w == "STOPPED"; r.why = r.stopped ? juce::String ("STOPPED") : w; return r; };

    if (j.song == nullptr) return fail ("NO SONG");
    if (j.target.exists()) return fail (j.target.getFileName() + " IS THERE ALREADY");
    if (! j.target.getParentDirectory().isDirectory()) return fail (j.target.getParentDirectory().getFullPathName() + " ISN'T THERE");
    if (! work.createDirectory()) return fail ("COULDN'T MAKE A WORKING FOLDER");
    if (! go (0, 0.0)) return fail ("STOPPED");

    // ---- the song, as bytes, once: everything below is of these
    const auto songBytes = writeSong (*j.song);
    if (songBytes.getSize() == 0) return fail ("COULDN'T PACK THE SONG");
    auto base = juce::File::createLegalFileName (j.name).trim().trimCharactersAtEnd (". ");
    if (base.isEmpty() || filesafe::unsafeName (base).isNotEmpty()) base = "Song";
    if (! go (1, 0.0)) return fail ("STOPPED");

    // ---- what it needs
    Project p;
    p.id = juce::Uuid().toDashedString();
    p.song = base + ".prv";
    p.openedFrom = j.project.id;
    p.keepSaves = j.project.valid() ? j.project.keepSaves : true;
    const auto needs = findAssets (*j.song, j.project.folder, j.project.assets, [&] { return ! go (1, 0.1); });
    if (stopped) return fail ("STOPPED");
    struct Out { juce::String path; juce::File file; juce::MemoryBlock data; bool compress = false; juce::int64 size = 0; juce::String sha; };
    std::vector<Out> outs;
    std::map<juce::String, juce::String> taken;   // name key -> sha
    auto addData = [&] (const juce::String& path, const void* d, size_t n, bool c) { outs.push_back ({ path, {}, juce::MemoryBlock (d, n), c, (juce::int64) n, {} }); taken[filesafe::nameKey (path)] = {}; };
    auto addText = [&] (const juce::String& path, const juce::String& t) { addData (path, t.toRawUTF8(), t.getNumBytesAsUTF8(), true); };
    auto addFile = [&] (const juce::String& path, const juce::File& f, bool c, const juce::String& sha = {}) { outs.push_back ({ path, f, {}, c, f.getSize(), sha }); taken[filesafe::nameKey (path)] = sha; };
    auto freeName = [&] (const juce::String& path) { if (taken.count (filesafe::nameKey (path)) == 0) return path; const auto stem = path.upToLastOccurrenceOf (".", false, false), ext = path.substring (stem.length()); for (int k = 2;; ++k) if (const auto n = stem + " " + juce::String (k) + ext; taken.count (filesafe::nameKey (n)) == 0) return n; };

    addData (p.song, songBytes.getData(), songBytes.getSize(), false);
    for (const auto& a : needs)
    {
        const auto pick = j.chosen.find (a.need.id);
        const auto from = pick != j.chosen.end() ? pick->second : a.local;
        Asset got;
        if (from == juce::File() || ! describeAsset (from, a.need.kind, got, [&] { return ! go (1, 0.3); }))
        {
            if (stopped) return fail ("STOPPED");
            r.missing.add (a.need.name() + " (" + a.need.usedBy + ")" + (a.note.isNotEmpty() ? ": " + a.note.upToFirstOccurrenceOf ("/", false, false).toLowerCase() + (a.note.containsChar ('/') ? "/" + a.note.fromFirstOccurrenceOf ("/", false, false) : juce::String()) : juce::String()));
            continue;
        }
        got.id = a.need.id; got.replaced = pick != j.chosen.end() || a.asset.replaced;
        auto nm = juce::File::createLegalFileName (from.getFileName());
        if (filesafe::unsafeName (nm).isNotEmpty()) nm = a.need.kind == AssetNeed::Kind::Cycles ? juce::String ("Cycles") : juce::String ("Sound.wav");
        auto path = kindFolder (a.need.kind) + "/" + nm;
        // (the same name for other contents: a few letters of its hash - both go in)
        if (const auto t = taken.find (filesafe::nameKey (path)); t != taken.end() && t->second != got.sha)
            path = kindFolder (a.need.kind) + "/" + (got.parts.empty() ? nm.upToLastOccurrenceOf (".", false, false) + " (" + got.sha.substring (0, 8) + ")." + nm.fromLastOccurrenceOf (".", false, false) : nm + " (" + got.sha.substring (0, 8) + ")");
        if (taken.count (filesafe::nameKey (path)) == 0)
        {
            if (got.parts.empty()) addFile (path, from, false, got.sha);
            else { taken[filesafe::nameKey (path)] = got.sha; for (const auto& q : got.parts) addFile (path + "/" + q.name, from.getChildFile (q.name), false, q.sha); }
        }
        got.file = path;
        p.assets.push_back (got);
    }
    const auto notesText = notes::norm (juce::String::fromUTF8 (j.song->notes.c_str()));
    addText (notes::kFileName, notesText + "\n");
    p.notesMade = true; p.rememberNotes (notes::hashOf (notesText)); p.notesInStep = notes::hashOf (notesText);
    addText (Project::kFileName, p.toJson());

    if (j.with.instruments)
        for (int i = 0; i < kMaxInstruments; ++i)
        {
            const auto& in = j.song->instruments[(size_t) i];
            if (! in.hasData() && ! in.isPlugin()) continue;
            if (! go (1, 0.4 + 0.3 * i / kMaxInstruments)) return fail ("STOPPED");
            const auto mb = writeInstrument (*j.song, i);
            auto n = juce::File::createLegalFileName (juce::String (in.name)).trim().trimCharactersAtEnd (". ");
            if (n.isEmpty() || filesafe::unsafeName (n).isNotEmpty()) n = "Instrument";
            const auto f = work.getChildFile ("i" + juce::String (i));   // (on the disk, not in memory: a song can hold a lot of sound)
            if (! filesafe::writeTemp (f, mb.getData(), mb.getSize(), why)) return fail (why);
            addFile (freeName ("Instruments/" + juce::String::toHexString (i + 1).toUpperCase().paddedLeft ('0', 2) + " " + n + ".prvi"), f, false);
        }
    if (j.with.presets) for (const auto& [n, t] : j.presets) addText ("Presets/" + n, t);
    if (j.with.images && j.project.valid())
        for (const char* d : { "Images", "References" })
            for (const auto& f : j.project.folder.getChildFile (d).findChildFiles (juce::File::findFiles | juce::File::ignoreHiddenFiles, true, "*", juce::File::FollowSymlinks::no))
            {
                const auto rel = filesafe::relativePath (f, j.project.folder);
                if (f.isSymbolicLink() || filesafe::unsafeName (rel).isNotEmpty() || taken.count (filesafe::nameKey (rel)) != 0) { r.notes.add ("LEFT OUT: " + rel + " (its name or kind can't go in an archive)"); continue; }
                if (filesafe::look (f) != filesafe::Seen::File) { r.notes.add ("LEFT OUT: " + rel + " (" + filesafe::seenText (filesafe::look (f)).toLowerCase() + ")"); continue; }
                addFile (rel, f, false);
            }
    if (j.with.originals)
    {
        std::map<juce::String, juce::String> done;
        for (const auto& in : j.song->instruments)
        {
            if (in.sourcePath.empty()) continue;
            const auto s = juce::String::fromUTF8 (in.sourcePath.c_str());
            if (! done.emplace (s, "").second) continue;
            const juce::File f (juce::File::isAbsolutePath (s) ? s : juce::String());
            if (filesafe::look (f) != filesafe::Seen::File) { r.notes.add ("ORIGINAL SAMPLE NOT FOUND: " + s.replaceCharacter ('\\', '/').fromLastOccurrenceOf ("/", false, false) + " (the song holds the sound it plays)"); continue; }
            auto n = juce::File::createLegalFileName (f.getFileName());
            if (filesafe::unsafeName (n).isNotEmpty()) n = "Sample" + f.getFileExtension();
            addFile (freeName ("Samples (originals)/" + n), f, false);
        }
    }
    if (j.with.installer && j.installer.valid())
    {
        if (sha256Of (j.installer.file, [&] { return ! go (1, 0.8); }) != j.installer.sha256) { if (stopped) return fail ("STOPPED"); r.installer = "LEFT OUT: THE KEPT INSTALLER IS DAMAGED"; }
        else { addFile ("App/" + j.installer.name, j.installer.file, false, j.installer.sha256); r.installer = j.installer.verified ? juce::String ("VERIFIED") : juce::String ("INCLUDED, NOT VERIFIED"); addText ("App/About this installer.txt", "Twisted Tracker " + j.installer.version + " (" + j.installer.commit + "), " + j.installer.platform + ", " + j.installer.architecture + "\n" + (j.installer.verified ? "VERIFIED: " : "NOT VERIFIED: ") + j.installer.how + "\nSigning: " + (j.installer.signing.isEmpty() ? juce::String ("nothing known") : j.installer.signing) + "\nSHA-256: " + j.installer.sha256 + "\n"); }
    }
    else r.installer = "NOT INCLUDED";

    // ---- the sound, from the same copy
    juce::StringArray leftOut;
    if ((j.with.mixdown || j.with.stems) && j.render)
    {
        juce::StringArray made;
        auto one = [&] (bool stems) -> bool
        {
            const auto dir = work.getChildFile (stems ? "stems" : "mix");
            dir.createDirectory();
            juce::String w;
            if (! j.render (dir.getChildFile (base + ".wav"), stems, w, leftOut, [&] (double f) { return go (2, j.with.mixdown && j.with.stems ? (stems ? 0.35 + 0.65 * f : 0.35 * f) : f); }))
            { if (stopped) return false; r.audioWhole = false; made.add ((stems ? juce::String ("STEMS") : juce::String ("MIXDOWN")) + " NOT MADE: " + w.toUpperCase()); return true; }
            int n = 0;
            for (const auto& f : dir.findChildFiles (juce::File::findFiles | juce::File::ignoreHiddenFiles, true, "*", juce::File::FollowSymlinks::no)) { const auto rel = filesafe::relativePath (f, dir).fromLastOccurrenceOf ("/", false, false); addFile (freeName ((stems ? juce::String ("Exports/Stems/") : juce::String ("Exports/Mixdown - ")) + rel), f, rel.endsWithIgnoreCase (".txt")); ++n; }
            made.add (stems ? "STEMS (" + juce::String (n) + " FILES)" : juce::String ("MIXDOWN"));
            return true;
        };
        if (j.with.mixdown && ! one (false)) return fail ("STOPPED");
        if (j.with.stems && ! one (true)) return fail ("STOPPED");
        leftOut.removeDuplicates (true);
        r.audio = made.joinIntoString (" + ");
        if (! leftOut.isEmpty()) { r.audioWhole = false; r.audio << " - NOT THE WHOLE SOUND, WITHOUT: " << leftOut.joinIntoString (", "); }
    }
    else if (j.with.mixdown || j.with.stems) { r.audio = "NOT MADE"; r.audioWhole = false; }

    for (const auto& q : j.plugins) { r.pluginsNeeded.add (q.name); if (! q.installed) r.pluginsNotHere.add (q.name); }

    // ---- room, before anything is written there
    juce::int64 total = 1 << 20;
    for (const auto& o : outs) total += o.size + 512;
    const auto room = j.target.getParentDirectory().getBytesFreeOnVolume();
    if (room > 0 && total + (32 << 20) > room) return fail ("NOT ENOUGH ROOM: IT NEEDS " + size (total).toUpperCase() + ", AND " + size (room).toUpperCase() + " IS FREE. LEAVE THE STEMS OUT, OR CHOOSE ANOTHER PLACE");
    if ((int) outs.size() + 8 > ZipReader::kMaxEntries) return fail ("THERE ARE TOO MANY FILES FOR ONE ARCHIVE");

    // ---- the readable part
    auto text = [&]
    {
        juce::String t;
        t << "WHAT THIS IS\r\n\r\nA whole Twisted Tracker project: " << base << "\r\nMade " << juce::Time::getCurrentTime().toString (true, true) << " with Twisted Tracker " << appVersion() << " (" << appCommit() << ", " << appPlatform() << ")\r\n\r\n"
          << "TO OPEN IT\r\n\r\nIn Twisted Tracker: menu > Open Project Archive... Or unzip it and open " << p.song << " in the folder.\r\n"
          << "WHERE THE SAMPLES ARE\r\n\r\nInside " << p.song << ": the song holds the sound of every sample it plays. Each .prvi file in Instruments holds one instrument with its sample, so there are no WAV files to look for. The WAVs they came from aren't needed; to have them here as well, turn on the original samples in Collect All & Save.\r\n\r\n"
          << "Song Notes.md is plain text. The mixdown and stems, if they are here, are ordinary WAV files in Exports.\r\n\r\n"
          << "WHAT IT NEEDS THAT ISN'T HERE\r\n\r\n";
        if (r.missing.isEmpty()) t << "Nothing of the song's own.\r\n"; else for (const auto& m : r.missing) t << "* MISSING: " << m << "\r\n";
        t << "\r\nPLUG-INS (made by others: never copied; their settings are in the song. A plug-in's own sample library isn't here either)\r\n\r\n";
        if (j.plugins.empty()) t << "None.\r\n";
        for (const auto& q : j.plugins)
        {
            t << "* " << q.name << (q.maker.isNotEmpty() ? " (" + q.maker + ")" : juce::String()) << ", " << q.format << (q.installed ? ", version " + (q.version.isEmpty() ? juce::String ("not stated") : q.version) + " when this was made" : juce::String (", NOT INSTALLED when this was made")) << "\r\n    used by " << q.usedBy << "\r\n    identifier " << q.id << "\r\n";
            if (! q.controls.isEmpty()) t << "    moved by the song: " << q.controls.joinIntoString (", ") << "\r\n";
        }
        if (r.audio.isNotEmpty()) t << "\r\nTHE SOUND FILES\r\n\r\n" << r.audio << "\r\n";
        if (r.installer.isNotEmpty()) t << "\r\nTHE APP'S INSTALLER\r\n\r\n" << r.installer << "\r\n";
        return t;
    }();
    addText ("READ ME.txt", text);

    // ---- written, hashed as it goes
    juce::int64 all = 0, done = 0;
    for (const auto& o : outs) all += o.size;
    ZipWriter z;
    if (! z.open (part, why)) return fail (why);
    juce::Array<juce::var> files;
    auto moved = [&] (juce::int64 n) { done += n; go (3, all > 0 ? (double) done / (double) all : 1.0); };
    for (auto& o : outs)
    {
        juce::String sha;
        std::unique_ptr<juce::InputStream> in;
        if (o.file != juce::File()) in = o.file.createInputStream(); else in = std::make_unique<juce::MemoryInputStream> (o.data, false);
        if (in == nullptr) return fail ("COULDN'T READ " + o.file.getFullPathName());
        if (! go (3, all > 0 ? (double) done / (double) all : 1.0) || ! z.add (base + "/" + o.path, *in, o.size, o.compress, sha, why, stop, moved)) return fail (stopped ? juce::String ("STOPPED") : why);
        if (o.sha.isNotEmpty() && sha != o.sha) return fail (o.path + " CHANGED WHILE IT WAS COLLECTED");
        o.sha = sha;
        auto* e = new juce::DynamicObject();
        e->setProperty ("path", o.path); e->setProperty ("bytes", o.size); e->setProperty ("sha256", sha);
        files.add (juce::var (e));
    }
    auto* m = new juce::DynamicObject(); const juce::var mv (m);
    m->setProperty ("format", kManifestFormat); m->setProperty ("app", "Twisted Tracker"); m->setProperty ("version", appVersion()); m->setProperty ("commit", appCommit()); m->setProperty ("platform", appPlatform()); m->setProperty ("architecture", appArchitecture());
    m->setProperty ("created", juce::Time::getCurrentTime().toISO8601 (true)); m->setProperty ("name", base); m->setProperty ("song", p.song); m->setProperty ("songSha256", outs.front().sha);
    m->setProperty ("assetsComplete", r.missing.isEmpty()); m->setProperty ("missing", strings (r.missing)); m->setProperty ("plugins", pluginsJson (j.plugins));
    m->setProperty ("audio", r.audio); m->setProperty ("audioWhole", r.audioWhole); m->setProperty ("leftOut", strings (r.notes));
    if (j.with.installer && j.installer.valid()) m->setProperty ("installer", j.installer.toJson());
    m->setProperty ("files", files);
    const auto mt = juce::JSON::toString (mv);
    juce::String msha;
    if (! z.add (base + "/" + kManifest, mt.toRawUTF8(), mt.getNumBytesAsUTF8(), true, msha, why) || ! z.finish (why)) return fail (why);
    if (! go (4, 0.0)) return fail ("STOPPED");

    // ---- opened again: every file against the list, and the song against the one it was made from
    ZipReader rd;
    if (filesafe::faultHook()) filesafe::faultHook() ("archive written", part);   // (tests damage it here)
    if (! rd.open (part, why)) return fail ("THE ARCHIVE DIDN'T READ BACK: " + why);
    if ((int) rd.entries().size() != (int) outs.size() + 1) return fail ("THE ARCHIVE DIDN'T READ BACK: FILES ARE MISSING");
    juce::int64 checked = 0;
    for (const auto& o : outs)
    {
        const auto* e = rd.find (base + "/" + o.path);
        Sha256 h;
        if (e == nullptr || e->size != o.size) return fail ("THE ARCHIVE DIDN'T READ BACK: " + o.path);
        juce::MemoryBlock back;
        const bool isSong = &o == &outs.front();
        if (! rd.read (*e, [&] (const void* d, size_t n) { h.add (d, n); if (isSong) back.append (d, n); checked += (juce::int64) n; go (4, all > 0 ? (double) checked / (double) all : 1.0); return true; }, why, stop)) return fail (stopped ? juce::String ("STOPPED") : "THE ARCHIVE DIDN'T READ BACK: " + why);
        if (h.hex() != o.sha) return fail ("THE ARCHIVE DIDN'T READ BACK: " + o.path + " IS DIFFERENT");
        if (isSong)
        {
            auto s = std::make_unique<Song>(); juce::String err;
            if (! readSong (back.getData(), back.getSize(), *s, err) || s->incompleteFile || ! writeSong (*s).matches (songBytes.getData(), songBytes.getSize()))
                return fail ("THE SONG IN THE ARCHIVE DIDN'T OPEN AS THE SAME SONG" + (err.isNotEmpty() ? ": " + err.toUpperCase() : juce::String()));
        }
    }
    r.intact = true;
    r.files = (int) outs.size() + 1;
    if (stopped) return fail ("STOPPED");
    if (! filesafe::putNew (part, j.target)) return fail ("COULDN'T PUT " + j.target.getFileName() + " IN PLACE");
    r.file = j.target;
    r.bytes = j.target.getSize();
    r.ok = true;
    return r;
}

juce::String archiveFolderCheck (const juce::File& dir)
{
    juce::StringArray n;
    for (const auto& f : dir.findChildFiles (juce::File::findFiles, false, ".*.zip*.part")) n.add (f.getFileName());
    return n.joinIntoString (", ");
}

// ----------------------------------------------------------------------------
static bool openManifest (const ZipReader& z, juce::var& m, juce::String& top, juce::String& why)
{
    const ZipReader::Entry* e = nullptr;
    for (const auto& x : z.entries()) if (! x.folder && x.path.fromFirstOccurrenceOf ("/", false, false) == kManifest) { if (e != nullptr) { why = "IT HOLDS MORE THAN ONE PROJECT"; return false; } e = &x; }
    if (e == nullptr) { why = "IT ISN'T A TWISTED TRACKER PROJECT ARCHIVE"; return false; }
    juce::MemoryBlock mb;
    if (! z.readAll (*e, mb, kMostManifest, why)) return false;
    if (! filesafe::parseJson (mb.toString(), m) || ! m.isObject()) { why = "ITS LIST OF FILES IS DAMAGED"; return false; }
    top = e->path.upToFirstOccurrenceOf ("/", false, false);
    if ((int) m["format"] > kManifestFormat) { why = "IT WAS MADE BY A NEWER VERSION OF THE APP"; return false; }
    if (! m["format"].isInt() || (int) m["format"] < 1 || m["files"].getArray() == nullptr || m["song"].toString().isEmpty()) { why = "ITS LIST OF FILES IS DAMAGED"; return false; }
    juce::int64 total = 0, n = 0;
    for (const auto& f : *m["files"].getArray()) if (! f.isObject() || ! filesafe::wholeNumber (f["bytes"], n) || ! filesafe::addTo (total, n)) { why = "ITS LIST OF FILES HAS A SIZE THAT CAN'T BE"; return false; }
    return true;
}
static ArchiveInfo infoOf (const juce::var& m)
{
    ArchiveInfo i { m["name"].toString(), m["song"].toString(), m["version"].toString(), m["commit"].toString(), m["platform"].toString(), m["created"].toString(), stringsOf (m["missing"]), pluginsOf (m["plugins"]), 0, 0, false, false };
    for (const auto& f : *m["files"].getArray()) { i.bytes += (juce::int64) f["bytes"]; ++i.files; }   // (checked by openManifest)
    i.hasInstaller = m["installer"].isObject(); i.installerVerified = (bool) m["installer"]["verified"];
    return i;
}
bool readArchive (const juce::File& f, ArchiveInfo& i, juce::String& why)
{
    ZipReader z; juce::var m; juce::String top;
    if (! z.open (f, why) || ! openManifest (z, m, top, why)) return false;
    i = infoOf (m);
    return true;
}

OpenedArchive openArchive (const juce::File& f, const juce::File& parent, const std::function<bool (double)>& progress)
{
    OpenedArchive r;
    auto fail = [&r] (const juce::String& w) { r.ok = false; r.why = w; return r; };
    ZipReader z; juce::var m; juce::String top, why;
    if (! parent.isDirectory()) return fail (parent.getFullPathName() + " ISN'T THERE");
    if (! z.open (f, why) || ! openManifest (z, m, top, why)) return fail (why);
    r.info = infoOf (m);
    // the list and the ZIP must name the same files, with the same sizes - before anything is unpacked
    struct Item { const ZipReader::Entry* e; juce::String path, sha; };
    std::vector<Item> items;
    std::set<juce::String> listed;
    juce::int64 total = 0, listedSize = 0;
    for (const auto& x : *m["files"].getArray())
    {
        const auto path = x["path"].toString();
        const auto* e = z.find (top + "/" + path);
        if (e == nullptr || e->folder || ! filesafe::wholeNumber (x["bytes"], listedSize) || e->size != listedSize || x["sha256"].toString().length() != 64 || ! listed.insert (e->path).second) return fail ("ITS FILES DON'T MATCH ITS LIST (" + path + ")");
        items.push_back ({ e, path, x["sha256"].toString() });
        if (! filesafe::addTo (total, e->size)) return fail ("IT CLAIMS TO UNPACK TO AN IMPOSSIBLE SIZE");
    }
    for (const auto& e : z.entries()) if (! e.folder && e.path != top + "/" + kManifest && listed.count (e.path) == 0) return fail ("IT HOLDS A FILE THAT ISN'T ON ITS LIST (" + e.path + ")");
    const auto song = m["song"].toString();
    if (song.containsChar ('/') || listed.count (top + "/" + song) == 0) return fail ("ITS SONG IS MISSING");
    const auto room = parent.getBytesFreeOnVolume();
    if (room > 0 && total > room - (32 << 20)) return fail ("NOT ENOUGH ROOM: IT NEEDS " + size (total).toUpperCase());

    auto target = filesafe::unusedName (parent.getChildFile (top));
    const auto tmp = filesafe::staging (target, ".opening");
    if (! tmp.createDirectory()) return fail ("COULDN'T MAKE A FOLDER IN " + parent.getFullPathName());
    struct Clear { juce::File f; ~Clear() { if (f != juce::File()) f.deleteRecursively(); } } clear { tmp };
    juce::int64 done = 0;
    bool stopped = false;
    auto step = [&] (juce::int64 n) { done += n; if (progress && ! progress (total > 0 ? (double) done / (double) total : 1.0)) stopped = true; return ! stopped; };
    for (const auto& i : items)
    {
        const auto to = tmp.getChildFile (i.path);
        if (! to.isAChildOf (tmp) || ! to.getParentDirectory().createDirectory()) return fail ("COULDN'T MAKE " + i.path);
        Sha256 h;
        {
            juce::FileOutputStream o (to);
            if (! o.openedOk() || (filesafe::faultHook() && filesafe::faultHook() ("unpack", to))) return fail ("COULDN'T WRITE IN " + parent.getFullPathName());
            if (! z.read (*i.e, [&] (const void* d, size_t n) { h.add (d, n); return o.write (d, n) && step ((juce::int64) n); }, why)) return fail (stopped ? juce::String ("STOPPED") : why);
            o.flush();
            if (o.getStatus().failed()) return fail ("COULDN'T WRITE IN " + parent.getFullPathName() + " (FULL?)");
        }
        if (h.hex() != i.sha || sha256Of (to) != i.sha) return fail (i.path + " IS DAMAGED: IT DOESN'T MATCH THE ARCHIVE'S LIST");
    }
    auto s = std::make_unique<Song>();
    {
        juce::String err; juce::MemoryBlock mb;
        if (! tmp.getChildFile (song).loadFileAsData (mb) || ! readSong (mb.getData(), mb.getSize(), *s, err) || s->incompleteFile) return fail ("ITS SONG DOESN'T OPEN" + (err.isNotEmpty() ? ": " + err.toUpperCase() : juce::String()));
    }
    // (a project of its own from here on: two copies of one archive never take each other's unfinished saves for theirs)
    Project p;
    // every archive of ours has a project file that names this song and only files on the list: anything else isn't called restored
    switch (Project::read (tmp, p))
    {
        case Project::Read::Ok: break;
        case Project::Read::Newer: return fail ("ITS PROJECT WAS MADE BY A NEWER VERSION OF THE APP");
        case Project::Read::None: return fail ("ITS PROJECT FILE IS MISSING");
        case Project::Read::Damaged: case Project::Read::NotHere: return fail ("ITS PROJECT FILE IS DAMAGED");
    }
    std::map<juce::String, juce::String> shas;
    for (const auto& i : items) shas[i.path] = i.sha;
    if (p.song != song) return fail ("ITS PROJECT FILE NAMES ANOTHER SONG (" + p.song + ")");
    if (const auto h = m["songSha256"].toString(); h.isNotEmpty() && h != shas[song]) return fail ("ITS SONG ISN'T THE ONE ITS LIST NAMES");
    for (const auto& a : p.assets)
    {
        const auto has = [&] (const juce::String& path, const juce::String& sha) { const auto it = shas.find (path); return it != shas.end() && it->second == sha; };
        bool ok = ! a.parts.empty() || has (a.file, a.sha);
        for (const auto& q : a.parts) ok = ok && has (a.file + "/" + q.name, q.sha);
        if (! ok) return fail ("A FILE ITS SONG NEEDS IS MISSING OR DAMAGED (" + a.file + ")");
    }
    // (what the song needs, looked for in this folder: said by name when it isn't there, whatever the list says)
    for (const auto& n : assetsNeeded (*s)) { bool have = false; for (const auto& a : p.assets) have = have || a.id == n.id; if (! have) r.missing.add (n.name() + " (" + n.usedBy + ")"); }
    if (r.missing.isEmpty() && ! r.info.missing.isEmpty()) r.missing = r.info.missing;
    if (p.openedFrom.isEmpty()) p.openedFrom = p.id;
    p.id = juce::Uuid().toDashedString();
    if (! filesafe::writeText (tmp.getChildFile (Project::kFileName), p.toJson(), why)) return fail (why);
    if (stopped) return fail ("STOPPED");
    for (int tries = 0; ! filesafe::putNew (tmp, target); ++tries)
    {
        if (! target.exists() || tries == 20) return fail ("COULDN'T PUT THE FOLDER IN PLACE");
        target = filesafe::unusedName (parent.getChildFile (top));   // (the name was taken meanwhile: the next one)
    }
    clear.f = juce::File();
    r.folder = target;
    r.song = target.getChildFile (song);
    r.ok = true;
    return r;
}
} // namespace prv
