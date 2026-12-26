// Paula's Revenge - (PW-WP3) see ProjectFolder.h
#include "ProjectFolder.h"
#include "../AutosaveFile.h"

namespace prv
{
static juce::var assetsJson (const std::vector<Asset>& as)
{
    juce::Array<juce::var> list;
    for (const auto& a : as)
    {
        auto* o = new juce::DynamicObject(); const juce::var v (o);
        o->setProperty ("inSong", a.id); o->setProperty ("file", a.file); o->setProperty ("sha256", a.sha); o->setProperty ("bytes", a.bytes);
        if (a.replaced) o->setProperty ("replaced", true);
        if (! a.parts.empty())
        {
            juce::Array<juce::var> ps;
            for (const auto& p : a.parts) { auto* q = new juce::DynamicObject(); q->setProperty ("name", p.name); q->setProperty ("sha256", p.sha); q->setProperty ("bytes", p.bytes); ps.add (juce::var (q)); }
            o->setProperty ("parts", ps);
        }
        list.add (v);
    }
    return list;
}
static std::vector<Asset> assetsFrom (const juce::var& v)
{
    std::vector<Asset> out;
    if (const auto* l = v.getArray())
        for (const auto& o : *l)
        {
            Asset a { o["inSong"].toString(), o["file"].toString(), o["sha256"].toString(), (juce::int64) o["bytes"], (bool) o["replaced"], {} };
            if (const auto* ps = o["parts"].getArray()) for (const auto& p : *ps) a.parts.push_back ({ p["name"].toString(), p["sha256"].toString(), (juce::int64) p["bytes"] });
            if (a.id.isNotEmpty() && a.file.isNotEmpty() && a.sha.length() == 64 && filesafe::unsafeName (a.file).isEmpty()) out.push_back (std::move (a));
            if (out.size() >= 1000) break;
        }
    return out;
}

juce::String Project::toJson() const
{
    auto* o = new juce::DynamicObject(); const juce::var v (o);
    if (auto* e = extra.getDynamicObject()) for (const auto& p : e->getProperties()) o->setProperty (p.name, p.value);   // (a later version's own things)
    o->setProperty ("format", kFormat); o->setProperty ("app", "Twisted Tracker"); o->setProperty ("project", id); o->setProperty ("song", song);
    if (openedFrom.isNotEmpty()) o->setProperty ("openedFrom", openedFrom);
    o->setProperty ("keepSaves", keepSaves); o->setProperty ("offerPreview", offerPreview);
    o->setProperty ("notesFile", notesFile); o->setProperty ("notesMade", notesMade);
    o->setProperty ("notesInStep", notesInStep);
    juce::Array<juce::var> old; for (const auto& h : oldNotes) old.add (h);
    o->setProperty ("earlierNotes", old);
    o->setProperty ("assets", assetsJson (assets));
    return juce::JSON::toString (v);
}
bool Project::fromJson (const juce::String& t)
{
    juce::var v;
    if (! filesafe::parseJson (t, v) || ! v.isObject() || v["project"].toString().isEmpty() || v["song"].toString().isEmpty()) return false;
    id = v["project"].toString().substring (0, 80);
    song = v["song"].toString();
    if (filesafe::unsafeName (song).isNotEmpty() || song.containsChar ('/')) return false;
    openedFrom = v["openedFrom"].toString();
    keepSaves = (bool) v.getProperty ("keepSaves", true); offerPreview = (bool) v["offerPreview"];
    notesFile = (bool) v.getProperty ("notesFile", true); notesMade = (bool) v["notesMade"];
    notesInStep = v["notesInStep"].toString();
    oldNotes.clear();
    if (const auto* l = v["earlierNotes"].getArray()) for (const auto& h : *l) if (h.toString().length() == 64 && oldNotes.size() < kOldNotes) oldNotes.add (h.toString());
    assets = assetsFrom (v["assets"]);
    extra = v.clone();
    return true;
}

Project::Read Project::read (const juce::File& folder, Project& p)
{
    const auto f = folder.getChildFile (kFileName);
    switch (filesafe::look (f))
    {
        case filesafe::Seen::Absent: return Read::None;
        case filesafe::Seen::File: break;
        case filesafe::Seen::OnlineOnly: case filesafe::Seen::FolderGone: case filesafe::Seen::Unreadable: return Read::NotHere;
    }
    if (f.getSize() > (4 << 20)) return Read::Damaged;
    const auto text = f.loadFileAsString();
    juce::var j;
    if (! filesafe::parseJson (text, j)) return Read::Damaged;
    if ((int) j["format"] > kFormat) return Read::Newer;   // (left alone: opened as an ordinary song)
    Project q;
    if (! q.fromJson (text)) return Read::Damaged;
    q.folder = folder;
    p = std::move (q);
    return Read::Ok;
}
Project::Read Project::ofSong (const juce::File& f, Project& p)
{
    Project q;
    const auto r = read (f.getParentDirectory(), q);
    if (r != Read::Ok) return r;
    if (! q.song.equalsIgnoreCase (f.getFileName()))
    {
        // (the song renamed in Finder: still its song when the one it names is gone and this is the only song here)
        const auto songs = q.folder.findChildFiles (juce::File::findFiles | juce::File::ignoreHiddenFiles, false, "*.prv");
        if (q.songFile().existsAsFile() || songs.size() != 1 || songs[0] != f) return Read::None;
        q.song = f.getFileName();
    }
    p = std::move (q);
    return Read::Ok;
}

void Project::rememberNotes (const juce::String& h)
{
    if (h.isEmpty()) return;
    oldNotes.removeString (h);
    oldNotes.add (h);
    while (oldNotes.size() > kOldNotes) oldNotes.remove (0);
}
bool Project::write (juce::String& why)
{
    Project there;
    if (read (folder, there) == Read::Ok && there.id == id)
    {
        juce::StringArray all (there.oldNotes);
        for (const auto& h : oldNotes) { all.removeString (h); all.add (h); }
        while (all.size() > kOldNotes) all.remove (0);
        oldNotes = all;
        notesMade = notesMade || there.notesMade;
        for (const auto& a : there.assets) { bool have = false; for (const auto& b : assets) have = have || b.id == a.id; if (! have) assets.push_back (a); }
        extra = there.extra;
    }
    return filesafe::writeText (folder.getChildFile (kFileName), toJson(), why);
}

// ----------------------------------------------------------------------------
static bool sameFile (const juce::File& a, const juce::File& b) { const auto h = sha256Of (a); return h.isNotEmpty() && h == sha256Of (b); }

MadeProject makeProject (const MakeProject& m, const StopFn& stop)
{
    MadeProject r;
    auto fail = [&r] (const juce::String& w) { r.ok = false; r.why = w; return r; };
    if (m.song == nullptr) return fail ("NO SONG");
    if (! m.parent.isDirectory()) return fail (m.parent.getFullPathName() + " ISN'T THERE");
    auto name = juce::File::createLegalFileName (m.name).trim().trimCharactersAtEnd (". ");
    if (name.isEmpty() || filesafe::unsafeName (name).isNotEmpty()) name = "Song";
    const auto target = filesafe::unusedName (m.parent.getChildFile (name));
    const auto tmp = filesafe::staging (target, ".making");
    if (! tmp.createDirectory()) return fail ("COULDN'T MAKE A FOLDER IN " + m.parent.getFullPathName());
    struct Clear { juce::File f; ~Clear() { if (f != juce::File()) f.deleteRecursively(); } } clear { tmp };
    Project p;
    p.folder = tmp;
    p.id = juce::Uuid().toDashedString();
    p.song = name + ".prv";
    p.keepSaves = m.keepSaves; p.offerPreview = m.offerPreview;
    juce::String why;
    if (m.original.existsAsFile()) { if (! filesafe::copyNew (m.original, p.songFile(), why, stop) || ! sameFile (m.original, p.songFile())) return fail (why.isEmpty() ? juce::String ("THE COPY OF THE SONG DIDN'T MATCH IT") : why); }
    else if (! saveSongFile (*m.song, p.songFile(), why)) return fail (why);
    r.assets = findAssets (*m.song, {}, {}, stop);
    for (auto& a : r.assets)
    {
        const auto pick = m.chosen.find (a.need.id);
        const auto from = pick != m.chosen.end() ? pick->second : a.local;
        Asset got;
        if (from == juce::File() || ! collectAsset (a.need, from, tmp, got, why, stop))
        {
            if (stop && stop()) return fail ("STOPPED");
            r.notCollected.add (a.need.name() + " (" + a.need.usedBy + ")");
            continue;
        }
        got.replaced = pick != m.chosen.end();
        p.assets.push_back (got);
        a.asset = got; a.state = AssetReport::State::Ready;
    }
    const auto text = juce::String::fromUTF8 (m.song->notes.c_str());
    if (notes::commit (p.notesFilePath(), text, {}, why) != notes::Commit::Written) return fail (why);
    p.notesMade = true;
    p.rememberNotes (notes::hashOf (text)); p.notesInStep = notes::hashOf (text);
    if (! p.write (why)) return fail (why);
    if (stop && stop()) return fail ("STOPPED");
    if (! filesafe::putNew (tmp, target)) return fail ("COULDN'T PUT THE NEW FOLDER IN PLACE");
    clear.f = juce::File();
    p.folder = target;
    for (auto& a : r.assets) if (a.asset.file.isNotEmpty()) a.local = target.getChildFile (a.asset.file);
    r.project = p;
    r.ok = true;
    return r;
}

// ----------------------------------------------------------------------------
juce::Array<juce::File> keptSaves (const juce::File& dir, const juce::String& name)
{
    // "<name> 2026-12-25 17-20-31.prv" exactly (and "... 2.prv" for two in one second): nothing else is ever counted, or removed
    juce::Array<juce::File> out;
    for (const auto& f : dir.findChildFiles (juce::File::findFiles, false, "*.prv"))
    {
        const auto n = f.getFileNameWithoutExtension();
        if (! n.startsWith (name + " ")) continue;
        const auto t = n.substring (name.length() + 1);
        if (t.length() < 19) continue;
        bool good = true;
        for (int i = 0; i < 19; ++i) good = good && (i == 4 || i == 7 || i == 13 || i == 16 ? t[i] == '-' : i == 10 ? t[i] == ' ' : juce::CharacterFunctions::isDigit (t[i]));
        if (good && (t.length() == 19 || (t[19] == ' ' && t.substring (20).containsOnly ("0123456789")))) out.add (f);
    }
    std::sort (out.begin(), out.end(), [] (const juce::File& a, const juce::File& b) { return a.getFileNameWithoutExtension().compareNatural (b.getFileNameWithoutExtension()) > 0; });
    return out;
}
bool keepSave (const juce::File& saved, const juce::File& dir, const juce::String& name, int keep, juce::String& why)
{
    if (! dir.createDirectory()) { why = "COULDN'T MAKE " + dir.getFullPathName(); return false; }
    // (named by the time; more than one in a second: a number after the highest one there, so the newest always sorts last)
    const auto stamp = name + " " + juce::Time::getCurrentTime().formatted ("%Y-%m-%d %H-%M-%S");
    int n = 0;
    for (const auto& f : keptSaves (dir, name)) if (f.getFileNameWithoutExtension().startsWith (stamp)) n = std::max (n, std::max (1, f.getFileNameWithoutExtension().substring (stamp.length()).trim().getIntValue()));
    const auto to = dir.getChildFile (stamp + (n > 0 ? " " + juce::String (n + 1) : juce::String()) + ".prv");
    if (! filesafe::copyNew (saved, to, why)) return false;   // (none goes until the new one is in and checked)
    const auto all = keptSaves (dir, name);
    for (int i = keep; i < all.size(); ++i) all[i].deleteFile();
    return true;
}

void beforeSongSave (SaveExtras& x)
{
    if (! x.project.valid() || ! x.project.notesFile) return;
    // (without it a stop between the song and its notes is asked about at the next opening instead of being finished by itself)
    if (! notes::writeJournal ({ x.project.id, notes::hashOf (x.notesBefore), notes::hashOf (x.notesNow) })) x.said.add ("THE NOTES' SAFETY RECORD COULDN'T BE WRITTEN (IS THE DISK FULL?)");
}

void afterSongSave (SaveExtras& x, const Song& song, const juce::File& saved, const StopFn& stop)
{
    juce::String why;
    auto& p = x.project;
    if (p.valid())
    {
        // what the song needs, collected now while it can be found
        for (const auto& a : findAssets (song, p.folder, p.assets, stop))
        {
            const bool have = a.asset.file.isNotEmpty() && a.local.isAChildOf (p.folder);
            if (have) continue;
            Asset got;
            const auto pick = x.chosen.find (a.need.id);
            const auto from = a.local == juce::File() && pick != x.chosen.end() ? pick->second : a.local;
            if (from != juce::File() && collectAsset (a.need, from, p.folder, got, why, stop))
            {
                got.replaced = a.local == juce::File();
                bool known = false;
                for (auto& b : p.assets) if (b.id == got.id) { b = got; known = true; }
                if (! known) p.assets.push_back (got);
            }
            else x.said.add ("NOT IN THE PROJECT: " + a.need.name().toUpperCase());
        }
        if (p.notesFile)
        {
            const auto f = p.notesFilePath();
            const auto there = notes::read (f);
            x.notesState = notes::decide (x.notesBefore, x.notesNow, there, p.oldNotes, p.notesMade);
            if (x.notesState == notes::State::WriteOurs || x.notesState == notes::State::Create)
            {
                const auto c = notes::commit (f, x.notesNow, x.notesState == notes::State::Create ? juce::String() : there.hash, why);
                if (c == notes::Commit::Written) { p.notesMade = true; x.notesState = notes::State::InStep; }
                else { x.said.add (juce::String (notes::kFileName).toUpperCase() + " NOT WRITTEN: " + why); if (c == notes::Commit::Changed) x.notesState = notes::decide (x.notesBefore, x.notesNow, notes::read (f), p.oldNotes, p.notesMade); }
            }
            else if (x.notesState != notes::State::InStep) x.said.add ("SONG NOTES.MD WAS LEFT ALONE - SEE NOTES");
            p.rememberNotes (notes::hashOf (x.notesBefore));
            if (x.notesState == notes::State::InStep) { p.rememberNotes (notes::hashOf (x.notesNow)); p.notesInStep = notes::hashOf (x.notesNow); p.notesMade = true; }
        }
        p.song = saved.getFileName();
        if (! p.write (why)) x.said.add ("PROJECT.JSON NOT WRITTEN: " + why);
        else if (x.notesState == notes::State::InStep) notes::clearJournal (p.id);
        if (p.keepSaves && ! keepSave (saved, p.folder.getChildFile ("Versions"), saved.getFileNameWithoutExtension(), Project::kKeepSaves, why)) x.said.add ("NO COPY IN VERSIONS: " + why);
    }
    if (x.backupFolder != juce::File())
    {
        if (! x.backupFolder.isDirectory()) x.said.add ("NO BACKUP: ITS FOLDER ISN'T THERE");
        else if (! keepSave (saved, x.backupFolder.getChildFile (saved.getFileNameWithoutExtension()), saved.getFileNameWithoutExtension(), 10, why)) x.said.add ("NO BACKUP: " + why);
    }
}

OpenedNotes notesOnOpen (Project& p, const juce::String& inSong)
{
    OpenedNotes o;
    o.text = inSong;
    if (! p.valid() || ! p.notesFile) return o;
    o.file = notes::read (p.notesFilePath());
    // (a save that stopped between the song and its notes: the file still holds exactly what that save was replacing - finished now)
    const auto j = notes::readJournal (p.id);
    const auto songHash = notes::hashOf (inSong);
    if (j.valid() && j.now == songHash && o.file.readable() && o.file.hash == j.before && j.before != j.now)
    {
        juce::String why;
        if (notes::commit (p.notesFilePath(), inSong, o.file.hash, why) == notes::Commit::Written)
        {
            p.rememberNotes (j.before); p.rememberNotes (songHash); p.notesInStep = songHash; p.notesMade = true;
            if (p.write (why)) notes::clearJournal (p.id);
            o.file = notes::read (p.notesFilePath());
            o.finishedSave = true;
            return o;
        }
    }
    o.state = notes::decide (inSong, inSong, o.file, p.oldNotes, p.notesMade);
    if (o.state == notes::State::InStep && j.valid()) notes::clearJournal (p.id);
    // (the song was saved while its notes and the file differed: both have changed since they were last the same - asked, as it was then)
    if (o.state == notes::State::TakeTheirs && p.notesInStep.isNotEmpty() && p.notesInStep != songHash) { o.state = notes::State::Ask; o.baseKnown = false; return o; }
    if (o.state == notes::State::TakeTheirs)
    {
        if (! notes::keepCopy (p.folder, "from the song", inSong)) { o.state = notes::State::Ask; return o; }   // (the one shown before must be safe first)
        o.text = o.file.text;
    }
    return o;
}
} // namespace prv
