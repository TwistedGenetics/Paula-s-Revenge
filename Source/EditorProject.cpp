// Twisted Tracker - (PW-WP3) see ui/ProjectControl.h
#include "ui/ProjectControl.h"
#include "PluginEditor.h"
#include "Prefs.h"
#include "Mp3Export.h"
#include "project/Installer.h"
#include "SongFile.h"
#include "engine/HelixSynth.h"
#include "engine/SongOps.h"
#include "ui/BankEdit.h"
#include "ui/MixerPage.h"
#include "ui/ModPage.h"

namespace prv::ui
{
using View = PaulaProcessor::EditorState::View;
double ProjectControl::watchEvery = 3000.0;

static juce::String sizeText (juce::int64 b) { return juce::File::descriptionOfSizeInBytes (std::max<juce::int64> (0, b)); }
static juce::String inWords (juce::String s) { return s.toLowerCase().replaceSection (0, 1, s.substring (0, 1).toUpperCase()); }
static juce::String legalName (const juce::String& n) { auto x = juce::File::createLegalFileName (n).trim().trimCharactersAtEnd (". "); return x.isEmpty() || filesafe::unsafeName (x).isNotEmpty() ? juce::String ("Song") : x; }

// ---- COLLECT ALL & SAVE's thread: the song's copy, its plug-in instances and everything it writes are its own
struct ProjectControl::CollectJob : RenderJob
{
    CollectJob() : RenderJob ("COLLECT ALL & SAVE") {}
    ArchiveJob a;
    ArchiveResult r;
    PaulaOptions opts;
    double rate = 48000.0;
    std::function<std::unique_ptr<Effect> (int, const FxSlot&, double)> fx[2];
    std::function<std::unique_ptr<PluginSynth> (int, const Instrument&, double)> syn[2];
    std::vector<juce::String> notMade[2];
    std::atomic<int> step { 0 };
    std::atomic<double> part { 0.0 };
    void render() override
    {
        a.progress = [this] (int s, double p) { step.store (s); part.store (p); return ! stop.load(); };
        a.render = [this] (const juce::File& wav, bool stems, juce::String& why, juce::StringArray& leftOut, const std::function<bool (double)>& progress)
        {
            juce::StringArray cv;
            const bool ok = renderSongToWav (*a.song, opts, rate, wav, why, fx[stems ? 1 : 0], syn[stems ? 1 : 0], stems, &leftOut, &cv, nullptr, &progress);
            for (const auto& n : notMade[stems ? 1 : 0]) leftOut.add (n);
            return ok;
        };
        r = makeArchive (a);
    }
};
// ---- Latest Preview.wav, offered after a save
struct ProjectControl::PreviewJob : RenderJob
{
    PreviewJob() : RenderJob ("LATEST PREVIEW") {}
    std::unique_ptr<Song> song;
    PaulaOptions opts;
    double rate = 48000.0;
    std::function<std::unique_ptr<Effect> (int, const FxSlot&, double)> fx;
    std::function<std::unique_ptr<PluginSynth> (int, const Instrument&, double)> syn;
    std::vector<juce::String> notMade;
    juce::StringArray leftOut;
    juce::File to;
    bool ok = false;
    juce::String why;
    void render() override
    {
        const auto progress = progressFn();
        const auto tmp = to.getSiblingFile (".Latest Preview.part.wav");
        juce::StringArray cv;
        ok = renderSongToWav (*song, opts, rate, tmp, why, fx, syn, false, &leftOut, &cv, nullptr, &progress);
        for (const auto& f : cv) tmp.getSiblingFile (f).deleteFile();   // (a preview is the music alone)
        if (ok && ! filesafe::replace (tmp, to)) { ok = false; why = "COULDN'T PUT IT IN PLACE"; }
        if (! ok) tmp.deleteFile();
        for (const auto& n : notMade) leftOut.add (n);
    }
};
// ---- (PF-020, owner 30 Dec 2026) EXPORT MP3: rendered as RENDER WAV renders it (into the system's temporary folder), then LAME's own program makes the MP3
struct ProjectControl::Mp3Job : RenderJob
{
    Mp3Job() : RenderJob ("EXPORT MP3") {}
    std::unique_ptr<Song> song; PaulaOptions opts; double rate = 48000.0; juce::File to; int quality = 0; mp3::Tags tags;
    std::function<std::unique_ptr<Effect> (int, const FxSlot&, double)> fx; std::function<std::unique_ptr<PluginSynth> (int, const Instrument&, double)> syn;
    std::vector<juce::String> notMade; juce::StringArray leftOut; std::atomic<bool> encoding { false }; bool ok = false; juce::String why;
    void render() override
    {
        const juce::TemporaryFile held ("tt.wav"); const auto wav = held.getFile(); juce::StringArray cv; const auto all = progressFn();
        const std::function<bool (double)> first = [&all] (double p) { return all (p * 0.85); }, second = [&all] (double p) { return all (0.85 + p * 0.15); };
        ok = renderSongToWav (*song, opts, rate, wav, why, fx, syn, false, &leftOut, &cv, nullptr, &first);
        for (const auto& f : cv) wav.getSiblingFile (f).deleteFile();   // (control voltages aren't music)
        if (ok) { encoding = true; ok = mp3::encode (wav, to, mp3::qualities[quality], tags, second, why); }
        for (const auto& n : notMade) leftOut.add (n);
    }
};

ProjectControl::ProjectControl (PaulaEditor& e, PaulaProcessor& p)
    : page (*this), ed (e), proc (p), pool (juce::ThreadPoolOptions{}.withThreadName ("PRV PROJECT").withNumberOfThreads (1).withThreadStackSizeBytes (8 << 20))
{
    page.onStatus = [this] (const juce::String& s) { say (s); };
    page.onPlaceChanged = [this] (storage::Place x) { placeChanged (x); };
}
ProjectControl::~ProjectControl()
{
    masterReference.clear();
    if (opening != nullptr) opening->store (true);
    if (job != nullptr) { job->cancelled = true; RenderJob::release (std::move (job), 2000); }
    if (preview != nullptr) { preview->cancelled = true; RenderJob::release (std::move (preview), 2000); }
    if (mp3Job != nullptr) { mp3Job->cancelled = true; RenderJob::release (std::move (mp3Job), 2000); }
    pool.removeAllJobs (true, 20000);   // (what it is writing is finished or taken back; reads of a folder that hangs are elsewhere: watch())
    setAssetMap ({});
}

void ProjectControl::say (const juce::String& s) { ed.setStatus (s); }
void ProjectControl::later (std::function<void()> work, std::function<void()> then)
{
    juce::WeakReference<ProjectControl> w (this);
    pool.addJob ([w, work = std::move (work), then = std::move (then)] { work(); juce::MessageManager::callAsync ([w, then] { if (w != nullptr && then) then(); }); });
}

juce::String ProjectControl::projectName() const { const auto n = juce::File::isAbsolutePath (proc.editorState.currentFile) ? juce::File (proc.editorState.currentFile).getFileNameWithoutExtension() : juce::String (proc.song.name); return legalName (n); }
juce::File ProjectControl::projectsFolder() const
{
    if (storage::isSet (storage::Place::Songs)) return storage::ready (storage::Place::Songs);
    return juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Twisted Tracker");
}
juce::Array<std::pair<juce::String, juce::File>> ProjectControl::cloudFolders() const
{
    juce::Array<std::pair<juce::String, juce::File>> out;
    for (const auto& f : PaulaEditor::sharedFolderCandidates())
    {
        const auto p = f.getFullPathName();
        const juce::String n = p.containsIgnoreCase ("com~apple~CloudDocs") || p.containsIgnoreCase ("iCloudDrive") ? "ICLOUD DRIVE" : p.containsIgnoreCase ("dropbox") ? "DROPBOX" : p.containsIgnoreCase ("onedrive") ? "ONEDRIVE" : p.containsIgnoreCase ("googledrive") ? "GOOGLE DRIVE" : f.getFileName().toUpperCase();
        bool have = false; for (const auto& o : out) have = have || o.first == n;
        if (! have && out.size() < 3) out.add ({ n, f });   // (more than three, or a second account: ANOTHER FOLDER...)
    }
    return out;
}

// ============================================================================ opening
std::shared_ptr<ProjectControl::Opened> ProjectControl::readWith (const juce::File& f, const Song& s, bool recovered)
{
    auto o = std::make_shared<Opened>();
    o->savedNotes = juce::String::fromUTF8 (s.notes.c_str());
    o->driveId = storage::driveOf (f).id;
    o->read = Project::ofSong (f, o->project);
    if (o->read == Project::Read::Damaged) o->said.add ("ITS PROJECT.JSON IS DAMAGED: OPENED AS AN ORDINARY SONG, AND THE FILE IS LEFT AS IT IS");
    if (o->read == Project::Read::Newer) o->said.add ("ITS PROJECT WAS MADE BY A NEWER VERSION: OPENED AS AN ORDINARY SONG, AND THE PROJECT IS LEFT AS IT IS");
    if (o->read == Project::Read::NotHere) o->said.add ("ITS PROJECT.JSON ISN'T ON THIS COMPUTER YET: OPENED AS AN ORDINARY SONG - LET SYNCING FINISH, THEN OPEN IT AGAIN");
    if (o->read != Project::Read::Ok)
    {
        o->project = {};
        // (an ordinary song: its files are where it says or they aren't - nothing is read here)
        for (const auto& n : assetsNeeded (s)) if (! n.path().exists()) { AssetReport r; r.need = n; o->assets.push_back (r); }
    }
    else
    {
        o->assets = findAssets (s, o->project.folder, o->project.assets);
        if (recovered)
        {
            auto held = std::make_unique<Song>(); juce::String err; juce::StringArray n;
            if (loadSongFile (f, *held, err, n)) o->savedNotes = juce::String::fromUTF8 (held->notes.c_str());
            o->notes.file = notes::read (o->project.notesFilePath());
        }
        else o->notes = notesOnOpen (o->project, o->savedNotes);
    }
    juce::StringArray lost;
    for (const auto& a : o->assets) if (a.local == juce::File()) lost.add (a.need.name());
    if (! lost.isEmpty()) o->said.add ("NOT FOUND: " + lost.joinIntoString (", ", 0, 3).toUpperCase() + (lost.size() > 3 ? " AND " + juce::String (lost.size() - 3) + " MORE" : juce::String()) + " (SEE ARCHIVE > CHECK FIRST)");
    return o;
}

void ProjectControl::useMap (const std::vector<AssetReport>& as)
{
    map = {};
    for (const auto& a : as)
    {
        if (const auto c = chosenAssets.find (a.need.id); a.local == juce::File() && c != chosenAssets.end()) map.use[a.need.id.toStdString()] = c->second.getFullPathName().toStdString();
        else if (a.local != juce::File()) map.use[a.need.id.toStdString()] = a.local.getFullPathName().toStdString();
        else map.missing.push_back (a.need.id.toStdString());
    }
    setAssetMap (map);
}

void ProjectControl::closed()
{
    ++openNumber;
    proj = {}; base = {}; baseKnown = true; file = {}; state = notes::State::InStep; conflictFile = juce::File(); conflictsSeen.clear();
    assets.clear(); plugins.clear(); chosenAssets.clear(); looked = false; archiveName = {}; driveId = {};
    map = {}; setAssetMap (map);
    ed.getNotes().setCompare (nullptr);
    showLink();
}

void ProjectControl::goingIn (const std::shared_ptr<Opened>& o)
{
    closed();
    if (o == nullptr) return;
    proj = o->project;
    assets = o->assets;
    driveId = o->driveId;
    if (proj.valid()) { useMap (assets); keepSaves = proj.keepSaves; offerPreview = proj.offerPreview; }
}

juce::StringArray ProjectControl::isIn (const std::shared_ptr<Opened>& o)
{
    juce::StringArray out;
    if (o == nullptr) return out;
    out = o->said;
    base = o->savedNotes; file = o->notes.file;
    baseKnown = o->notes.baseKnown;
    if (proj.valid())
    {
        if (o->notes.finishedSave) out.add ("SONG NOTES.MD WAS BROUGHT UP TO DATE (THE LAST SAVE HAD STOPPED BEFORE IT)");
        if (o->notes.state == notes::State::TakeTheirs)
        {
            setNotes (o->notes.text, "SONG NOTES FROM OUTSIDE");
            base = o->notes.text;
            out.add ("SONG NOTES.MD WAS CHANGED OUTSIDE: ITS NOTES ARE SHOWN (THE ONES IN THE SONG ARE IN VERSIONS) - SAVE KEEPS THEM");
        }
    }
    lookedAt = 0;
    look();
    if (state == notes::State::Ask) out.add ("THE NOTES WERE CHANGED HERE AND OUTSIDE: SEE NOTES");
    else if (state == notes::State::Emptied || state == notes::State::Gone || state == notes::State::Stale || state == notes::State::Wait) out.add (ed.getNotes().shownLink().text.trimCharactersAtEnd (".") + ": SEE NOTES");
    return out;
}

// ============================================================================ notes
void ProjectControl::setNotes (const juce::String& t, const juce::String& why)
{
    const auto now = notes::cut (notes::norm (t)).toStdString();
    if (now == proc.song.notes) return;
    proc.history.settings (why);
    proc.withLock ([&] { proc.song.notes = now; });
    ed.getNotes().songNotesReplaced();
    ed.repaint();
}

void ProjectControl::look()
{
    lookedAt = proc.history.changeId();
    const auto was = state;
    if (! proj.valid() || ! proj.notesFile) { state = notes::State::InStep; showLink(); return; }
    const auto app = juce::String::fromUTF8 (proc.song.notes.c_str());
    state = notes::decide (base, app, file, proj.oldNotes, proj.notesMade);
    if (! baseKnown && (state == notes::State::TakeTheirs || state == notes::State::WriteOurs)) state = notes::State::Ask;
    if (state == notes::State::InStep && file.readable()) { base = app; baseKnown = true; }
    if (was != state && state == notes::State::Ask) say ("THE NOTES WERE CHANGED HERE AND OUTSIDE: SEE NOTES - NOTHING IS WRITTEN OVER");
    if (was != state && state == notes::State::TakeTheirs) say ("SONG NOTES.MD WAS CHANGED OUTSIDE: SEE NOTES");
    showLink();
}

void ProjectControl::takeOutside()
{
    if (! file.readable()) return;
    juce::String why;
    const auto mine = juce::String::fromUTF8 (proc.song.notes.c_str());
    if (! notes::keepCopy (proj.folder, "from the app", mine)) { say ("NOT CHANGED: A COPY OF THE NOTES HERE COULDN'T BE KEPT IN VERSIONS FIRST"); return; }
    setNotes (file.text, "SONG NOTES FROM OUTSIDE");
    base = file.text; baseKnown = true;
    look();
    say ("THE NOTES FROM SONG NOTES.MD - UNDO BRINGS THE OTHERS BACK, AND A COPY IS IN VERSIONS. SAVE KEEPS THESE");
}

void ProjectControl::settle (const juce::String& result, const juce::String& other, bool isConflict)
{
    // both as they were go to Versions first: whichever was picked, nothing is lost
    const auto mine = juce::String::fromUTF8 (proc.song.notes.c_str());
    if (! notes::keepCopy (proj.folder, "from the app", mine) || ! notes::keepCopy (proj.folder, "from outside", other)) { say ("NOT CHANGED: COPIES OF BOTH COULDN'T BE KEPT IN VERSIONS FIRST"); return; }
    if (isConflict) { conflictsSeen.addIfNotAlreadyThere (notes::hashOf (other)); conflictFile = juce::File(); }
    else { base = other; baseKnown = true; }   // (the file holds `other`: SAVE may write over exactly that)
    setNotes (result, "SONG NOTES: BOTH COPIES");
    ed.getNotes().setCompare (nullptr);
    look();
    say ("DONE. BOTH EARLIER COPIES ARE IN VERSIONS - SAVE WRITES THE RESULT INTO SONG NOTES.MD");
}

void ProjectControl::compareNotes (const juce::String& other, bool isConflict)
{
    const auto mine = juce::String::fromUTF8 (proc.song.notes.c_str());
    const auto from = baseKnown && ! isConflict ? base : notes::common (mine, other);
    const auto m = notes::merge (from, mine, other);
    auto c = std::make_shared<NotesPanel::Compare>();
    c->here = mine; c->outside = other; c->base = from;
    c->canJoin = notes::fits (m.text);
    c->note = ! c->canJoin ? "Together they are longer than a song can hold (20,000 bytes): shorten one first" : m.coarse ? "Too long to compare line by line: joining keeps both, one after the other" : m.both > 0 ? "Where both changed the same line, both are kept" : "Joining keeps every line both of you added";
    juce::WeakReference<ProjectControl> w (this);
    c->join = [w, m, other, isConflict] { if (w != nullptr) w->settle (m.text, other, isConflict); };
    c->useHere = [w, mine, other, isConflict] { if (w != nullptr) w->settle (mine, other, isConflict); };
    c->useOutside = [w, other, isConflict] { if (w != nullptr) w->settle (other, other, isConflict); };
    ed.getNotes().setCompare (c);
}

void ProjectControl::showLink()
{
    NotesPanel::Link l;
    juce::WeakReference<ProjectControl> w (this);
    auto again = [w] { if (w != nullptr) { w->lastWatch = 0; w->watch(); w->say ("LOOKING AT SONG NOTES.MD AGAIN"); } };
    auto show = [w] { if (w != nullptr) w->proj.notesFilePath().revealToUser(); };
    auto save = [w] { if (w != nullptr) w->ed.saveSong(); };
    if (! proj.valid())
    {
        l.text = "KEPT IN THIS SONG AND SAVED WITH IT"; l.detail = "Want to edit them on your phone? Make the song a project";
        l.key1 = "MAKE A PROJECT FOLDER"; l.fn1 = [w] { if (w != nullptr) { w->ed.openStorage (StoragePage::Tab::Project); } };
    }
    else if (! proj.notesFile)
    {
        l.text = "KEPT IN THE SONG ONLY"; l.detail = "This project has no Song Notes.md";
        l.key1 = "MAKE THE FILE"; l.fn1 = [w] { if (w != nullptr) { w->proj.notesFile = true; w->proj.notesMade = false; w->look(); w->ed.saveSong(); } };
    }
    else if (conflictFile != juce::File() && (state == notes::State::InStep || state == notes::State::WriteOurs))
    {
        l.warn = true; l.main1 = true;
        l.text = "THERE IS ANOTHER COPY OF THE NOTES."; l.detail = conflictFile.getFileName() + " (made by your cloud service)";
        l.key1 = "COMPARE..."; l.fn1 = [w] { if (w != nullptr) w->compareNotes (w->conflictText, true); };
        l.key2 = "LEAVE IT"; l.fn2 = [w] { if (w != nullptr) { w->conflictsSeen.addIfNotAlreadyThere (notes::hashOf (w->conflictText)); w->conflictFile = juce::File(); w->showLink(); } };
    }
    else switch (state)
    {
        case notes::State::InStep: l.text = "IN STEP WITH SONG NOTES.MD"; l.detail = storage::pretty (proj.folder); l.key1 = "SHOW THE FILE"; l.fn1 = show; break;
        case notes::State::WriteOurs: l.text = "YOUR CHANGES GO INTO SONG NOTES.MD WHEN YOU SAVE"; l.detail = storage::pretty (proj.folder); l.key1 = "SAVE NOW"; l.fn1 = save; break;
        case notes::State::Create: l.text = "SONG NOTES.MD IS MADE WHEN YOU SAVE"; l.detail = storage::pretty (proj.folder); l.key1 = "SAVE NOW"; l.fn1 = save; break;
        case notes::State::TakeTheirs:
            l.warn = true; l.main1 = true; l.text = "SONG NOTES.MD WAS CHANGED OUTSIDE."; l.detail = "You haven't changed anything here";
            l.key1 = "SHOW THE NEW NOTES"; l.fn1 = [w] { if (w != nullptr) w->takeOutside(); };
            break;
        case notes::State::Ask:
            l.warn = true; l.main1 = true; l.text = "THE NOTES WERE CHANGED HERE AND OUTSIDE."; l.detail = "Saving keeps yours in the song and leaves the file alone";
            l.key1 = "COMPARE..."; l.fn1 = [w] { if (w != nullptr) w->compareNotes (w->file.text, false); };
            break;
        case notes::State::Stale:
            l.warn = true; l.main1 = true; l.text = "SONG NOTES.MD IS AN EARLIER VERSION."; l.detail = "It may still be syncing";
            l.key1 = "LOOK AGAIN"; l.fn1 = again; l.key2 = "COMPARE..."; l.fn2 = [w] { if (w != nullptr) w->compareNotes (w->file.text, false); };
            break;
        case notes::State::Emptied:
            l.warn = true; l.text = "SONG NOTES.MD WAS EMPTIED OUTSIDE."; l.detail = "The notes here are still in the song";
            l.key1 = "KEEP THESE"; l.fn1 = [w] { if (w != nullptr) { w->base = w->file.text; w->baseKnown = true; w->look(); w->say ("SAVE WRITES THESE NOTES INTO SONG NOTES.MD AGAIN"); } };
            l.key2 = "EMPTY THEM TOO"; l.fn2 = [w] { if (w != nullptr) w->takeOutside(); };
            break;
        case notes::State::Gone:
            l.warn = true; l.text = "SONG NOTES.MD ISN'T THERE."; l.detail = "Deleted, renamed or not synced yet. The notes are safe in the song";
            l.key1 = "MAKE IT AGAIN"; l.fn1 = [w] { if (w != nullptr) { w->proj.notesMade = false; w->look(); w->ed.saveSong(); } };
            l.key2 = "KEEP THEM IN THE SONG ONLY"; l.fn2 = [w] { if (w != nullptr) { w->proj.notesFile = false; w->look(); auto p = w->proj; w->later ([p]() mutable { juce::String why; p.write (why); }, {}); } };
            break;
        case notes::State::Wait:
            l.warn = true; l.text = "SONG NOTES.MD CAN'T BE USED NOW."; l.detail = file.why.isNotEmpty() ? inWords (file.why) + ". The file is left alone" : juce::String ("These are the notes saved in the song. The file is left alone");
            l.key1 = "LOOK AGAIN"; l.fn1 = again;
            break;
    }
    ed.getNotes().setLink (l);
}

void ProjectControl::watch()
{
    if (! proj.valid() || ! proj.notesFile || watching.exchange (true)) return;
    // (its own thread, let go: a folder on a network or in a cloud can keep a read waiting, and neither the window nor quitting waits with it)
    juce::WeakReference<ProjectControl> w (this);
    const auto folder = proj.folder; const auto path = proj.notesFilePath(); const auto seen = conflictsSeen; const int n = openNumber;
    prv::letGo ([w, folder, path, seen, n]
    {
        auto f = std::make_shared<notes::File> (notes::read (path));
        auto other = std::make_shared<std::pair<juce::File, juce::String>>();
        for (const auto& c : notes::conflictCopies (folder))
        {
            const auto t = notes::read (c);
            if (t.readable() && t.hash != f->hash && ! seen.contains (t.hash)) { *other = { c, t.text }; break; }
        }
        juce::MessageManager::callAsync ([w, f, other, n]
        {
            if (w == nullptr) return;
            w->watching = false;
            if (n != w->openNumber || w->ed.isSaving()) return;   // (another song by now, or a save is writing it)
            w->file = *f;
            // (one that only holds what is here is no question)
            const bool same = other->first == juce::File() || notes::hashOf (other->second) == notes::hashOf (juce::String::fromUTF8 (w->proc.song.notes.c_str()));
            w->conflictFile = same ? juce::File() : other->first; w->conflictText = same ? juce::String() : other->second;
            w->look();
        });
    });
}

void ProjectControl::showNotes() { ed.setView (View::Pattern); if (! ed.getNotes().isOpen()) ed.openNotes (false); }

// ============================================================================ SAVE
std::shared_ptr<SaveExtras> ProjectControl::extrasFor (const juce::File& target)
{
    auto x = std::make_shared<SaveExtras>();
    x->notesNow = juce::String::fromUTF8 (proc.song.notes.c_str());
    if (proj.valid() && target == proj.songFile())
    {
        x->project = proj;
        x->notesBefore = base;
        x->chosen = chosenAssets;
    }
    if (storage::isSet (storage::Place::Backups)) x->backupFolder = storage::chosen (storage::Place::Backups);
    return x;
}

juce::String ProjectControl::saved (const juce::File& f, const std::shared_ptr<SaveExtras>& x)
{
    juce::StringArray out;
    if (x != nullptr) out = x->said;
    if (x != nullptr && x->project.valid())
    {
        // (choices made while it was being written stay)
        const bool keep = proj.keepSaves, prev = proj.offerPreview;
        proj = x->project; proj.keepSaves = keep; proj.offerPreview = prev;
        if (x->notesState == notes::State::InStep && proj.notesFile) { base = x->notesNow; baseKnown = true; file.seen = filesafe::Seen::File; file.tooLong = false; file.text = notes::norm (x->notesNow); file.hash = notes::hashOf (x->notesNow); }
        lastWatch = 0; lookedAt = 0; look();
        // (what was collected is played from the project from now on)
        auto song = std::make_shared<Song> (proc.song);
        auto got = std::make_shared<std::vector<AssetReport>>(); const auto p = proj; const int n = openNumber;
        later ([song, got, p] { *got = findAssets (*song, p.folder, p.assets); }, [this, got, n] { if (n == openNumber && proj.valid()) { assets = *got; for (const auto& a : assets) if (a.local != juce::File()) chosenAssets.erase (a.need.id); useMap (assets); } });
        if (proj.offerPreview) previewAsk();
    }
    else if (proj.valid() && f != proj.songFile())
    {
        // saved somewhere else: an ordinary song from here on (its files stay where they were found, for as long as it is open)
        const auto keepMap = map;
        closed(); map = keepMap; setAssetMap (map);
        out.add ("AN ORDINARY SONG NOW: THE PROJECT IS AS IT WAS");
    }
    driveId = storage::driveOf (f).id;
    page.refresh();
    return out.joinIntoString (" - ");
}

juce::String ProjectControl::notThere (const juce::File& song) const
{
    const auto dir = song.getParentDirectory();
    if (dir.isDirectory()) return {};
    const auto d = storage::driveOf (song);
    return d.external && ! d.mounted ? d.name : dir.getFileName();
}

void ProjectControl::askNotThere (const juce::File& song)
{
    // the same drive under another name (it was unplugged, and mounted as "NAME 1"): found by its identity
    if (const auto again = driveId.isNotEmpty() ? storage::findAgain (song, driveId) : juce::File(); again != juce::File() && again != song && again.getParentDirectory().isDirectory())
    {
        proc.editorState.currentFile = again.getFullPathName();
        if (proj.valid()) proj.folder = again.getParentDirectory();
        say ("THE DRIVE IS BACK UNDER ANOTHER NAME: SAVING THERE");
        ed.saveSong();
        return;
    }
    const auto what = notThere (song).toUpperCase();
    juce::WeakReference<ProjectControl> w (this);
    Sheet::Content c;
    c.title = what + " ISN'T THERE";
    c.lines.push_back ({ "This song is on " + storage::pretty (song) + ".", 20 });
    c.lines.push_back ({ "Nothing was saved, and nothing was put anywhere else. Your changes are still open here, and the crash-recovery autosave goes on.", 19 });
    c.keys.push_back ({ "TRY AGAIN", [w] { if (w != nullptr) { w->sheet.close(); w->ed.saveSong(); } }, true });
    c.keys.push_back ({ "SAVE SOMEWHERE ELSE...", [w] { if (w != nullptr) { w->sheet.close(); w->ed.saveSongAs(); } } });
    c.keys.push_back ({ "NOT NOW", [w] { if (w != nullptr) w->sheet.close(); }, false, true });
    sheet.show (ed, std::move (c));
    say ("NOT SAVED: " + what + " ISN'T THERE");
}

// ============================================================================ making a project
void ProjectControl::makeProjectIn (const juce::File& parent)
{
    if (proj.valid()) return;
    if (! parent.isDirectory()) { say ("NOT MADE: " + parent.getFullPathName().toUpperCase() + " ISN'T THERE"); return; }
    if (ed.isSaving()) ed.finishSaving();
    proc.capturePluginStates();
    auto m = std::make_shared<MakeProject>();
    auto song = std::make_shared<Song> (proc.song);
    const juce::File cur (juce::File::isAbsolutePath (proc.editorState.currentFile) ? proc.editorState.currentFile : juce::String());
    if (cur != juce::File() && ! proc.history.isDirty() && cur.existsAsFile() && cur.getLastModificationTime() == ed.knownFileTime) m->original = cur;   // (byte for byte what is open)
    else proc.prepareSampleSources (*song, parent.getChildFile (projectName()).getChildFile (projectName() + ".prv"));
    m->song = song; m->parent = parent; m->name = projectName(); m->keepSaves = keepSaves; m->offerPreview = offerPreview; m->chosen = chosenAssets;
    const auto id = proc.history.changeId(); const int n = openNumber;
    auto made = std::make_shared<MadeProject>(); auto drive = std::make_shared<juce::String>();
    auto sha = std::make_shared<juce::String>();
    say ("MAKING THE PROJECT FOLDER...");
    later ([m, made, drive, sha] { *made = makeProject (*m); if (made->ok) { *drive = storage::driveOf (made->project.folder).id; *sha = sha256Of (made->project.songFile()); } }, [this, m, made, drive, sha, id, n]
    {
        if (! made->ok) { say ("THE PROJECT WASN'T MADE: " + made->why); return; }
        if (n != openNumber) { say ("THE PROJECT FOLDER IS MADE: " + storage::pretty (made->project.folder).toUpperCase() + " - ANOTHER SONG IS OPEN NOW"); return; }
        proj = made->project; assets = made->assets; driveId = *drive;
        const auto f = proj.songFile();
        proc.editorState.currentFile = f.getFullPathName();
        proc.withLock ([&] { proc.song.name = PaulaEditor::songNameFor (f).toStdString(); });
        ed.knownFileTime = f.getLastModificationTime(); ed.knownFileSha = *sha;
        ed.rememberRecent (f);
        proc.history.markSavedAt (id);
        base = juce::String::fromUTF8 (m->song->notes.c_str()); baseKnown = true;
        file = {}; file.seen = filesafe::Seen::File; file.text = notes::norm (base); file.hash = notes::hashOf (base);
        useMap (assets);
        looked = false; lastWatch = 0; look();
        say ("THIS SONG IS A PROJECT NOW: " + storage::pretty (proj.folder).toUpperCase() + (made->notCollected.isEmpty() ? juce::String() : " - NOT FOUND, SO NOT IN IT: " + made->notCollected.joinIntoString (", ").toUpperCase()));
        ed.refreshAll(); ed.repaint();
        page.refresh();
    });
}

void ProjectControl::projectOptions (bool k, bool p)
{
    keepSaves = k; offerPreview = p;
    if (! proj.valid()) return;
    proj.keepSaves = k; proj.offerPreview = p;
    auto copy = proj;
    auto why = std::make_shared<juce::String>();
    later ([copy, why]() mutable { juce::String w; if (! copy.write (w)) *why = w; }, [this, why] { if (why->isNotEmpty()) say ("PROJECT.JSON NOT WRITTEN: " + *why); });
}

// ============================================================================ files and folders asked for
void ProjectControl::pickFolder (const juce::String& title, const juce::File& start, std::function<void (juce::File)> done)
{
    if (testPicker) { juce::File f = start; testPicker (f); done (f); return; }
    chooser = std::make_unique<juce::FileChooser> (title, start);
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories, [done] (const juce::FileChooser& fc) { if (fc.getResult() != juce::File()) done (fc.getResult()); });
}
void ProjectControl::chooseFile (const juce::String& title, const juce::File& start, const juce::String& pattern, std::function<void (juce::File)> done)
{
    if (testPicker) { juce::File f = start; testPicker (f); if (f != juce::File()) done (f); return; }
    chooser = std::make_unique<juce::FileChooser> (title, start, pattern);
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [done] (const juce::FileChooser& fc) { if (fc.getResult() != juce::File()) done (fc.getResult()); });
}

void ProjectControl::reload (const AssetNeed& need)
{
    for (int i = 0; i < kMaxInstruments; ++i)
    {
        const auto& in = proc.song.instruments[(size_t) i];
        const bool uses = need.kind == AssetNeed::Kind::Break ? in.isChoppage() : in.isPlugin() && in.pluginKey == kHelixKey;
        if (uses) proc.reloadInstrumentPlugin (i);
    }
}

void ProjectControl::findAsset (const AssetNeed& need)
{
    const auto was = need.path();
    auto start = was.getParentDirectory(); if (! start.isDirectory()) start = storage::folder (need.kind == AssetNeed::Kind::Break ? storage::Place::Samples : storage::Place::HelixTables); if (! start.isDirectory()) start = juce::File::getSpecialLocation (juce::File::userMusicDirectory);
    const auto done = [this, need] (juce::File f) { pickedAsset (need, f); };
    if (need.kind == AssetNeed::Kind::Cycles) pickFolder ("Find the folder of cycles: " + need.name(), start, done);
    else chooseFile ("Find " + need.name(), start, "*.wav;*.aif;*.aiff;*.flac", done);
}

void ProjectControl::pickedAsset (const AssetNeed& need, const juce::File& f)
{
    juce::String known;
    for (const auto& a : proj.assets) if (a.id == need.id) known = a.sha;
    auto got = std::make_shared<Asset>(); auto ok = std::make_shared<bool> (false); const int n = openNumber;
    later ([need, f, got, ok] { *ok = describeAsset (f, need.kind, *got); }, [this, need, f, known, got, ok, n]
    {
        if (n != openNumber) return;
        if (! *ok) { say ("NOT USED: " + f.getFileName().toUpperCase() + " CAN'T BE READ AS " + (need.kind == AssetNeed::Kind::Break ? "A BREAK" : "A WAVETABLE")); return; }
        auto use = [this, need, f]
        {
            chosenAssets[need.id] = f;
            map.use[need.id.toStdString()] = f.getFullPathName().toStdString();
            map.missing.erase (std::remove (map.missing.begin(), map.missing.end(), need.id.toStdString()), map.missing.end());
            setAssetMap (map);
            reload (need);
            say (proj.valid() ? f.getFileName().toUpperCase() + " IS USED FOR IT - SAVE PUTS IT IN THE PROJECT" : f.getFileName().toUpperCase() + " IS USED WHILE THIS SONG IS OPEN, AND GOES INTO ITS ARCHIVE OR PROJECT");
            page.refresh();
        };
        if (known.isNotEmpty() && known == got->sha) { use(); return; }   // (its SHA-256 is the recorded one: the very same file)
        juce::WeakReference<ProjectControl> w (this);
        Sheet::Content c;
        c.title = "USE THIS FILE INSTEAD?";
        c.lines.push_back ({ f.getFileName(), 22 });
        c.lines.push_back ({ storage::pretty (f), 18, boardcol::soft });
        c.lines.push_back ({ known.isNotEmpty() ? "It is NOT the file this project was saved with: its contents are different, whatever its name is." : "There is no record of what the missing file held, so nothing can say whether this is the same one. Listen before you save.", 19, boardcol::amber });
        c.lines.push_back ({ "It would be used for " + need.name() + " (" + need.usedBy + ").", 19 });
        c.keys.push_back ({ "USE IT", [w, use] { if (w != nullptr) { w->sheet.close(); use(); } }, true });
        c.keys.push_back ({ "LEAVE IT MISSING", [w] { if (w != nullptr) w->sheet.close(); }, false, true });
        sheet.show (ed, std::move (c));
    });
}

// ============================================================================ what it needs
std::vector<PluginNeed> ProjectControl::pluginNeeds() const
{
    const auto& s = proc.song;
    std::vector<PluginNeed> out;
    std::map<int, size_t> of;   // target (slot, or an instrument's) -> its entry
    auto add = [&] (const std::string& key, const std::string& name, const juce::String& where, int target)
    {
        PluginNeed p;
        p.name = juce::String (name); p.id = juce::String (key); p.usedBy = where;
        juce::PluginDescription d; bool same = true;
        p.format = juce::String (key).upToFirstOccurrenceOf ("-", false, false).upToFirstOccurrenceOf (":", false, false);
        if (proc.pluginHost.findDescription (key, d, &same)) { p.installed = true; p.maker = d.manufacturerName; p.version = d.version; p.format = d.pluginFormatName; if (! same) p.usedBy << " (only the " + d.pluginFormatName + " is here)"; }
        for (size_t i = 0; i < out.size(); ++i) if (out[i].id == p.id) { out[i].usedBy << ", " << where; of[target] = i; return; }
        of[target] = out.size();
        out.push_back (p);
    };
    for (int i = 0; i < kTotalSlots; ++i) if (const auto& sl = s.mixer.slot (i); sl.type == FxType::Plugin) add (sl.pluginKey, sl.pluginName, MixerPage::slotOwner (i), i);
    for (int i = 0; i < kMaxInstruments; ++i)
    {
        const auto& in = s.instruments[(size_t) i];
        if (in.isPlugin() && ! in.isBuiltin() && ! in.isMidiOut() && ! in.isCvOut() && ! in.isChoppage()) add (in.pluginKey, in.pluginName, juce::String::toHexString (i + 1).toUpperCase().paddedLeft ('0', 2) + " " + juce::String (in.name), kAutoInstrumentBase + i);
    }
    auto control = [&] (int target, const std::string& name) { const auto it = of.find (target); if (it != of.end() && ! name.empty()) out[it->second].controls.addIfNotAlreadyThere (juce::String (name)); };
    for (const auto& b : s.blocks) for (const auto& l : b.lanes) control (l.target, l.name);
    for (int b = 0; b < kAllBanks; ++b) if (const auto* bank = bankOf (s, b)) for (const auto& m : bank->src) for (const auto& r : m.route) if (r.valid()) control (r.target, r.name);
    return out;
}

void ProjectControl::lookAtNeeds (std::function<void()> done)
{
    if (archiveName.isEmpty()) archiveName = projectName();
    plugins = pluginNeeds();
    const auto rate = proc.getSampleRate() > 0 ? proc.getSampleRate() : 48000.0;
    const auto t = songTimeline (proc.song);
    mixBytes = (juce::int64) ((t.total + 2.0) * rate) * 2 * 3;
    int lanes = 1; for (int k = 0; k < std::min (proc.song.numTracks, (int) kMaxTracks); ++k) { bool used = false; for (const auto& b : proc.song.blocks) { for (int l = 0; l < b.lines && ! used; ++l) used = ! b.at (l, k).isEmpty(); if (used) break; } lanes += used; }
    stemsBytes = mixBytes * lanes;
    auto song = std::make_shared<Song> (proc.song);
    const auto p = proj; const int n = openNumber;
    const juce::File cur (juce::File::isAbsolutePath (proc.editorState.currentFile) ? proc.editorState.currentFile : juce::String());
    struct Got { std::vector<AssetReport> a; Installer i; juce::int64 song = 0, orig = 0, img = 0; };
    auto g = std::make_shared<Got>();
    later ([song, p, cur, g]
    {
        g->a = findAssets (*song, p.folder, p.assets);
        g->i = storedInstaller();
        g->song = cur.existsAsFile() ? cur.getSize() : (juce::int64) writeSong (*song).getSize();
        std::set<std::string> seen;
        for (const auto& in : song->instruments) if (! in.sourcePath.empty() && seen.insert (in.sourcePath).second) if (const auto s = juce::String::fromUTF8 (in.sourcePath.c_str()); juce::File::isAbsolutePath (s)) g->orig += juce::File (s).getSize();
        if (p.valid()) for (const char* d : { "Images", "References" }) for (const auto& f : p.folder.getChildFile (d).findChildFiles (juce::File::findFiles | juce::File::ignoreHiddenFiles, true, "*", juce::File::FollowSymlinks::no)) g->img += f.getSize();
    }, [this, g, n, done] { if (n != openNumber) return; assets = g->a; installer = g->i; songBytes = g->song; originalsBytes = g->orig; imagesBytes = g->img; looked = true; if (done) done(); });
}

// ============================================================================ the installer
void ProjectControl::chooseInstaller()
{
    chooseFile ("Choose this version's installer (the file you installed it from)", juce::File::getSpecialLocation (juce::File::userHomeDirectory).getChildFile ("Downloads"), "*.dmg;*.zip;*.exe;*.pkg", [this] (juce::File f) { useInstaller (f, false); });
}
void ProjectControl::useInstaller (const juce::File& f, bool even)
{
    auto got = std::make_shared<Installer>(); auto why = std::make_shared<juce::String>(); auto ok = std::make_shared<bool> (false);
    say ("CHECKING " + f.getFileName().toUpperCase() + " AGAINST THE APP THAT IS RUNNING...");
    later ([f, even, got, why, ok] { *ok = addInstaller (f, even, *got, *why); }, [this, f, even, got, why, ok]
    {
        if (*ok)
        {
            installer = *got; choices.installer = true;
            say (installer.verified ? "THE INSTALLER IS KEPT AND VERIFIED: IT GOES INTO YOUR ARCHIVES" : "THE INSTALLER IS KEPT, MARKED NOT VERIFIED");
            page.refresh();
            return;
        }
        if (even || got->how.isEmpty()) { say ("NOT KEPT: " + *why); return; }
        juce::WeakReference<ProjectControl> w (this);
        Sheet::Content c;
        c.title = "THIS INSTALLER COULDN'T BE VERIFIED";
        c.lines.push_back ({ f.getFileName(), 21 });
        c.lines.push_back ({ inWords (got->how) + ".", 19, boardcol::amber });
        c.lines.push_back ({ "You can keep it anyway. It is marked NOT VERIFIED here, in the archive and in its read-me. It is never opened or run.", 19 });
        c.keys.push_back ({ "KEEP IT, NOT VERIFIED", [w, f] { if (w != nullptr) { w->sheet.close(); w->useInstaller (f, true); } } });
        c.keys.push_back ({ "CHOOSE ANOTHER...", [w] { if (w != nullptr) { w->sheet.close(); w->chooseInstaller(); } }, true });
        c.keys.push_back ({ "CANCEL", [w] { if (w != nullptr) w->sheet.close(); }, false, true });
        sheet.show (ed, std::move (c));
    });
}

// ============================================================================ COLLECT ALL & SAVE
Sheet::Content ProjectControl::collectContent()
{
    juce::WeakReference<ProjectControl> w (this);
    const int lost = missingAssets();
    Sheet::Content c;
    c.title = "COLLECT ALL & SAVE";
    c.lines.push_back ({ "Puts this song and everything it needs into one file you can keep for years or open on another computer.", 21 });
    c.fields.push_back ({ "NAME", archiveName, {}, {}, true });
    c.fields.push_back ({ "GOES TO", storage::shown (storage::Place::Archives), "CHANGE...", [w]
    {
        if (w == nullptr) return;
        w->archiveName = w->sheet.typed();
        auto start = storage::folder (storage::Place::Archives); while (! start.isDirectory()) start = start.getParentDirectory();
        w->pickFolder ("Where should archives go?", start, [w] (juce::File f) { if (w == nullptr) return; w->page.change (storage::Place::Archives, f); w->sheet.show (w->ed, w->collectContent()); });
    } });
    juce::StringArray with { "the song", "its notes", "its plug-in list" };
    if (! assets.empty()) with.add ("its wavetables and breaks");
    if (choices.mixdown) with.add ("a mixdown"); if (choices.stems) with.add ("stems"); if (choices.instruments) with.add ("the instruments"); if (choices.originals) with.add ("the original samples"); if (choices.presets) with.add ("all your presets");
    if (choices.images && proj.valid()) with.add ("images and references"); if (choices.installer && installer.valid()) with.add (installer.verified ? "this version's installer" : "an installer that is NOT VERIFIED");
    const auto last = with[with.size() - 1]; with.remove (with.size() - 1);
    c.lines.push_back ({ "In it: " + with.joinIntoString (", ") + " and " + last + ". " + (looked ? "About " + sizeText (estimate()) + "." : juce::String ("Working out the size...")), 19 });
    if (lost > 0) c.lines.push_back ({ juce::String (lost) + (lost == 1 ? " file the song needs can't be found. The archive will say so." : " files the song needs can't be found. The archive will say so."), 19, boardcol::amber });
    c.lines.push_back ({ "Your song and your files are only read, never changed.", 18, boardcol::soft });
    c.keys.push_back ({ "COLLECT ALL & SAVE", [w] { if (w != nullptr) { w->archiveName = w->sheet.typed(); w->collect(); } }, true });
    c.keys.push_back (lost > 0 ? Sheet::Key { "SEE WHAT'S MISSING", [w] { if (w != nullptr) { w->sheet.close(); w->ed.openStorage (StoragePage::Tab::Check); } } } : Sheet::Key { "CHOOSE WHAT GOES IN...", [w] { if (w != nullptr) { w->sheet.close(); w->ed.openStorage (StoragePage::Tab::Archive); } } });
    c.keys.push_back ({ "CANCEL", [w] { if (w != nullptr) w->sheet.close(); }, false, true });
    return c;
}

void ProjectControl::askCollect()
{
    if (job != nullptr) { jobHidden = false; showProgress(); return; }
    if (archiveName.isEmpty()) archiveName = projectName();
    sheet.show (ed, collectContent());
    lookAtNeeds ([this] { if (sheet.isShowing ("COLLECT ALL & SAVE") && job == nullptr) { archiveName = sheet.typed(); sheet.show (ed, collectContent()); } page.refresh(); });
}

void ProjectControl::collect()
{
    if (job != nullptr) return;
    if (RenderJob::live() > 0) { say ("NOT STARTED: " + RenderJob::busyText()); return; }
    const auto dir = storage::ready (storage::Place::Archives);
    if (! dir.isDirectory())
    {
        juce::WeakReference<ProjectControl> w (this);
        Sheet::Content c;
        c.title = "THE ARCHIVES' FOLDER ISN'T THERE";
        c.lines.push_back ({ storage::shown (storage::Place::Archives), 21 });
        c.lines.push_back ({ "Nothing was written, and nothing was put anywhere else.", 19 });
        c.keys.push_back ({ "TRY AGAIN", [w] { if (w != nullptr) w->collect(); }, true });
        c.keys.push_back ({ "ANOTHER FOLDER...", [w] { if (w == nullptr) return; w->sheet.close(); w->pickFolder ("Where should archives go?", juce::File::getSpecialLocation (juce::File::userDocumentsDirectory), [w] (juce::File f) { if (w != nullptr) { w->page.change (storage::Place::Archives, f); w->askCollect(); } }); } });
        c.keys.push_back ({ "NOT NOW", [w] { if (w != nullptr) w->sheet.close(); }, false, true });
        sheet.show (ed, std::move (c));
        return;
    }
    archiveName = legalName (archiveName);
    // one copy of the song, taken here: everything in the archive is made from it, whatever is changed or played meanwhile
    proc.capturePluginStates();
    auto song = std::make_shared<Song> (proc.song);
    proc.withLock ([&] { fxid::ensure (proc.song); });
    fxid::ensure (*song);
    if (juce::File::isAbsolutePath (proc.editorState.currentFile)) proc.prepareSampleSources (*song, juce::File (proc.editorState.currentFile));
    job = std::make_unique<CollectJob>();
    auto& a = job->a;
    a.name = archiveName; a.target = filesafe::unusedName (dir.getChildFile (archiveName + ".zip"));
    a.project = proj; a.plugins = pluginNeeds(); a.with = choices; a.installer = installer; a.chosen = chosenAssets;
    if (choices.presets) a.presets = storage::presetFiles();
    if (! installer.valid()) a.with.installer = false;
    song->name = PaulaEditor::songNameFor (juce::File (dir.getChildFile (archiveName + ".prv"))).toStdString();
    job->opts = proc.renderOptions();
    job->rate = proc.getSampleRate() > 0 ? proc.getSampleRate() : 48000.0;
    if (choices.mixdown) holdPlugins (job->held, *song, job->rate, proc.pluginFactory(), proc.synthFactory(), job->notMade[0], job->fx[0], job->syn[0]);
    if (choices.stems) holdPlugins (job->held2, *song, job->rate, proc.pluginFactory(), proc.synthFactory(), job->notMade[1], job->fx[1], job->syn[1]);
    a.song = song;
    prefs().setValue ("archiveBeingMade", (a.part = archivePart (a.target)).getFullPathName()); prefs().saveIfNeeded();
    Diagnostics::get().log ("COLLECT ALL & SAVE: " + a.target.getFullPathName());
    jobHidden = false; shownPart = -1;
    job->go (false);
    showProgress();
}

int ProjectControl::collectStep() const { return job != nullptr ? job->step.load() : -1; }
void ProjectControl::stopCollect() { if (job != nullptr) { job->requestStop(); say ("STOPPING - NOTHING IS LEFT BEHIND"); showProgress(); } }

void ProjectControl::showProgress()
{
    if (job == nullptr) return;
    juce::WeakReference<ProjectControl> w (this);
    const int at = job->step.load(); const double part = job->part.load();
    static const char* steps[] = { "Copying the song as it is now", "Collecting what it needs", "Recording the mixdown and stems", "Writing the archive", "Checking every file in it" };
    static const double from[] = { 0.0, 0.02, 0.10, 0.60, 0.85, 1.0 };
    Sheet::Content c;
    c.title = "COLLECTING " + archiveName.toUpperCase();
    const double all = from[at] + (from[at + 1] - from[at]) * juce::jlimit (0.0, 1.0, part);
    c.progress = all;
    bool amber = false; const auto foot = job->stopAsked() || job->stuckSeconds() > RenderJob::slowAfter ? job->footer ("ARCHIVE", amber) : juce::String();
    c.lines.push_back ({ foot.isNotEmpty() ? foot : juce::String (juce::roundToInt (all * 100)) + "%", 20, amber ? boardcol::amber : boardcol::text });
    for (int i = 0; i < 5; ++i)
    {
        if (i == 2 && ! choices.mixdown && ! choices.stems) continue;
        c.lines.push_back ({ steps[i], 19, boardcol::text, true, i < at ? 2 : i == at ? 1 : 0, i == at && at >= 2 ? juce::String (juce::roundToInt (part * 100)) + "%" : juce::String() });
    }
    c.lines.push_back ({ "You can keep playing and working. Changes you make now aren't in this archive.", 18, boardcol::soft });
    c.fieldsAfter = 99;
    c.keys.push_back ({ "CARRY ON WORKING", [w] { if (w != nullptr) { w->jobHidden = true; w->sheet.close(); w->say ("COLLECTING GOES ON - THE STATUS LINE SAYS WHEN IT IS DONE. COLLECT ALL & SAVE IN THE MENU SHOWS IT AGAIN"); } }, true });
    c.keys.push_back ({ "STOP", [w] { if (w != nullptr) w->stopCollect(); }, false, true });
    c.onEscape = c.keys[0].fn;
    sheet.show (ed, std::move (c));
}

void ProjectControl::finishCollect()
{
    lastResult = job->r;
    const auto r = job->r;
    RenderJob::release (std::move (job), 1000);
    job.reset();
    prefs().removeValue ("archiveBeingMade"); prefs().saveIfNeeded();
    Diagnostics::get().log ("COLLECT ALL & SAVE: " + (r.ok ? "DONE, " + juce::String (r.files) + " FILES, " + sizeText (r.bytes) : r.why));
    if (sheet.title().startsWith ("COLLECTING ")) sheet.close();
    if (r.stopped) { say ("STOPPED: NO ARCHIVE WAS MADE, AND NOTHING IS LEFT BEHIND"); return; }
    juce::WeakReference<ProjectControl> w (this);
    Sheet::Content c;
    c.fieldsAfter = 99;
    if (! r.ok)
    {
        c.title = "THE ARCHIVE WASN'T MADE";
        c.lines.push_back ({ inWords (r.why) + ".", 21, boardcol::amber });
        c.lines.push_back ({ "Nothing was left behind. Your song and your files are as they were.", 19 });
        c.keys.push_back ({ "TRY AGAIN...", [w] { if (w != nullptr) { w->sheet.close(); w->askCollect(); } }, true });
        c.keys.push_back ({ "CLOSE", [w] { if (w != nullptr) w->sheet.close(); }, false, true });
        say ("THE ARCHIVE WASN'T MADE: " + r.why);
    }
    else
    {
        // four different things, each said for itself: the file is whole; Paula's own things are all in it; others' plug-ins; the sound
        const bool whole = r.complete();
        c.title = whole ? "THE ARCHIVE IS MADE AND CHECKED" : "SAVED, BUT NOT COMPLETE";
        c.lines.push_back ({ r.file.getFileName() + "   (" + sizeText (r.bytes) + ", " + juce::String (r.files) + " files)", 21 });
        c.lines.push_back ({ "Every file in it was read back and matches", 19, boardcol::text, true, 2 });
        if (whole) c.lines.push_back ({ "Everything of the song's own is in it (samples: inside the song and the .prvi files)", 19, boardcol::text, true, 2 });
        else c.lines.push_back ({ "NOT IN IT: " + r.missing.joinIntoString ("; "), 19, boardcol::amber });
        if (r.pluginsNeeded.isEmpty()) c.lines.push_back ({ "No other maker's plug-ins are needed", 19, boardcol::text, true, 2 });
        else c.lines.push_back ({ "Plug-ins it needs (never copied, listed in it): " + r.pluginsNeeded.joinIntoString (", ") + (r.pluginsNotHere.isEmpty() ? juce::String() : ". Not installed here: " + r.pluginsNotHere.joinIntoString (", ")), 19, r.pluginsNotHere.isEmpty() ? boardcol::text : boardcol::amber });
        if (r.audio.isNotEmpty()) c.lines.push_back ({ r.audioWhole ? inWords (r.audio) + ": the whole song" : inWords (r.audio), 19, r.audioWhole ? boardcol::text : boardcol::amber, r.audioWhole, 2 });
        if (r.installer.isNotEmpty() && r.installer != "NOT INCLUDED") c.lines.push_back ({ "This version's installer: " + r.installer.toLowerCase(), 19, r.installer == "VERIFIED" ? boardcol::text : boardcol::amber, r.installer == "VERIFIED", 2 });
        if (! r.notes.isEmpty()) c.lines.push_back ({ r.notes.joinIntoString ("; ", 0, 3) + (r.notes.size() > 3 ? "; and " + juce::String (r.notes.size() - 3) + " more, listed in it" : juce::String()), 17, boardcol::soft });
        const auto f = r.file;
        c.keys.push_back ({ "SHOW IT", [f] { f.revealToUser(); }, false });
        if (! whole) c.keys.push_back ({ "SEE WHAT'S MISSING", [w] { if (w != nullptr) { w->sheet.close(); w->ed.openStorage (StoragePage::Tab::Check); } } });
        c.keys.push_back ({ "DONE", [w] { if (w != nullptr) w->sheet.close(); }, true, true });
        say (whole ? "THE ARCHIVE IS MADE AND CHECKED: " + r.file.getFileName().toUpperCase() : "THE ARCHIVE IS SAVED, BUT NOT COMPLETE: " + r.missing.joinIntoString ("; ").toUpperCase());
    }
    if (sheet.isVisible() || ed.choice.isShowing()) return;   // (a question is up: the status line has said it)
    sheet.show (ed, std::move (c));
}

// ============================================================================ opening an archive
void ProjectControl::openArchiveAsk()
{
    auto start = storage::folder (storage::Place::Archives); while (! start.isDirectory()) start = start.getParentDirectory();
    chooseFile ("Open a project archive", start, "*.zip", [this] (juce::File f) { openArchiveFile (f); });
}

void ProjectControl::openArchiveFile (const juce::File& zip)
{
    if (opening != nullptr) return;
    const auto parent = projectsFolder();
    if (! storage::isSet (storage::Place::Songs)) parent.createDirectory();
    if (! parent.isDirectory()) { say ("NOT OPENED: " + storage::pretty (parent).toUpperCase() + " ISN'T THERE - SEE FILE LOCATIONS"); return; }
    opening = std::make_shared<std::atomic<bool>> (false); openingPart = std::make_shared<std::atomic<double>> (0.0);
    auto stop = opening; auto part = openingPart;
    auto r = std::make_shared<OpenedArchive>();
    later ([zip, parent, stop, part, r] { *r = openArchive (zip, parent, [stop, part] (double p) { part->store (p); return ! stop->load(); }); }, [this, zip, stop, r]
    {
        opening.reset(); openingPart.reset();
        if (sheet.isShowing ("OPENING THE ARCHIVE")) sheet.close();
        juce::WeakReference<ProjectControl> w (this);
        if (! r->ok)
        {
            if (stop->load()) { say ("STOPPED: NOTHING WAS UNPACKED"); return; }
            Sheet::Content c;
            c.title = "THE ARCHIVE COULDN'T BE OPENED";
            c.lines.push_back ({ zip.getFileName(), 21 });
            c.lines.push_back ({ inWords (r->why) + ".", 19, boardcol::amber });
            c.lines.push_back ({ "Nothing was unpacked, and nothing of yours was changed.", 19 });
            c.keys.push_back ({ "CLOSE", [w] { if (w != nullptr) w->sheet.close(); }, true, true });
            sheet.show (ed, std::move (c));
            say ("NOT OPENED: " + r->why);
            return;
        }
        const auto got = *r;
        if (! proc.history.isDirty()) { archiveOpened (got, ed.loadSongFrom (got.song)); return; }
        Sheet::Content c;
        c.title = "THE ARCHIVE IS UNPACKED";
        c.lines.push_back ({ "It is in its own new folder: " + storage::pretty (got.folder), 20 });
        c.lines.push_back ({ "The song that is open has changes you haven't saved. Opening the other one leaves them behind.", 19, boardcol::amber });
        c.keys.push_back ({ "NOT NOW", [w] { if (w != nullptr) w->sheet.close(); }, true });
        c.keys.push_back ({ "OPEN IT, WITHOUT SAVING THIS SONG", [w, got] { if (w != nullptr) { w->sheet.close(); w->archiveOpened (got, w->ed.loadSongFrom (got.song)); } }, false, true });
        sheet.show (ed, std::move (c));
    });
}

void ProjectControl::archiveOpened (const OpenedArchive& a, bool loaded)
{
    if (! loaded) return;   // (the status line says why)
    juce::WeakReference<ProjectControl> w (this);
    Sheet::Content c;
    c.title = "OPENED FROM AN ARCHIVE";
    c.fieldsAfter = 1;
    c.lines.push_back ({ a.info.name + " is in its own new folder. The archive wasn't changed.", 21 });
    c.fields.push_back ({ "FOLDER", storage::pretty (a.folder), "SHOW IT", [a] { a.folder.revealToUser(); } });
    c.lines.push_back ({ "Every file matches the archive's list", 19, boardcol::text, true, 2 });
    if (a.complete()) c.lines.push_back ({ "Everything of the song's own is here", 19, boardcol::text, true, 2 });
    else c.lines.push_back ({ "NOT EVERYTHING IS HERE. Missing: " + a.missing.joinIntoString ("; "), 19, boardcol::amber });
    juce::StringArray notHere, other;
    for (const auto& p : a.info.plugins)
    {
        juce::PluginDescription d;
        if (! proc.pluginHost.findDescription (p.id.toStdString(), d)) notHere.add (p.name + (p.maker.isNotEmpty() ? " (" + p.maker + ")" : juce::String()));
        else if (p.version.isNotEmpty() && d.version.isNotEmpty() && p.version != d.version) other.add (p.name + " (" + p.version + " then, " + d.version + " here)");
    }
    if (a.info.plugins.empty()) c.lines.push_back ({ "It needs no other maker's plug-ins", 19, boardcol::text, true, 2 });
    else if (notHere.isEmpty()) c.lines.push_back ({ "The plug-ins it needs are installed here", 19, boardcol::text, true, 2 });
    else c.lines.push_back ({ "NOT INSTALLED HERE: " + notHere.joinIntoString (", ") + ". Their settings are kept in the song.", 19, boardcol::amber });
    if (! other.isEmpty()) c.lines.push_back ({ "Another version is installed: " + other.joinIntoString (", ") + ". They may sound different.", 18, boardcol::amber });
    c.lines.push_back ({ "Made with Twisted Tracker " + a.info.version + " (" + a.info.platform + ")" + (a.info.hasInstaller ? a.info.installerVerified ? ". That version's installer is in its App folder; it was verified when the archive was made." : ". An installer is in its App folder, NOT VERIFIED." : "."), 18, boardcol::soft });
    c.keys.push_back ({ "START WORKING", [w] { if (w != nullptr) w->sheet.close(); }, true });
    c.keys.push_back ({ "SEE WHAT IT NEEDS", [w] { if (w != nullptr) { w->sheet.close(); w->ed.openStorage (StoragePage::Tab::Check); } } });
    sheet.show (ed, std::move (c));
}

// ============================================================================ Latest Preview.wav
void ProjectControl::askIncomplete (const juce::String& what, const std::vector<juce::String>& without, const std::vector<int>& whose, std::function<void()> anyway)
{
    juce::WeakReference<ProjectControl> w (this); Sheet::Content c; c.title = what + " WOULDN'T BE THE WHOLE SONG"; c.fieldsAfter = 99;
    c.lines.push_back ({ "Nothing has been written yet. What isn't whole:", 19 });
    for (size_t i = 0; i < without.size() && i < 6; ++i) c.lines.push_back ({ without[i], 19, boardcol::amber });
    if (without.size() > 6) c.lines.push_back ({ "and " + juce::String ((int) without.size() - 6) + " more", 19, boardcol::amber });
    if (! whose.empty()) c.keys.push_back ({ "SHOW ME", [w, i = whose.front()] { if (w == nullptr) return; w->sheet.close(); w->proc.editorState.instrument = i; w->ed.refreshAll(); w->ed.setView (PaulaProcessor::EditorState::View::Synth); }, true });
    c.keys.push_back ({ "EXPORT ANYWAY - INCOMPLETE", [w, anyway] { if (w != nullptr) { w->sheet.close(); anyway(); } } });
    c.keys.push_back ({ "NOT NOW", [w] { if (w != nullptr) w->sheet.close(); }, whose.empty(), true });
    say ("NOT EXPORTED YET: " + juce::StringArray (without.data(), (int) without.size()).joinIntoString (", ")); sheet.show (ed, std::move (c));
}
void ProjectControl::makeMp3 (const juce::File& to, int quality, bool anyway)
{
    if (RenderJob::live() > 0) { say ("NOT MADE: " + RenderJob::busyText()); return; }
    if (! mp3::program().existsAsFile()) { say ("NOT MADE: THE MP3 ENCODER ISN'T IN THIS COPY OF THE APP. RENDER WAV STILL WORKS"); return; }
    proc.capturePluginStates(); mp3Job = std::make_unique<Mp3Job>(); auto& j = *mp3Job; j.song = std::make_unique<Song> (proc.song); j.to = to; j.quality = juce::jlimit (0, mp3::kQualities - 1, quality);
    j.opts = proc.renderOptions(); j.rate = mp3::rateFor (proc.getSampleRate());
    j.tags = { juce::String (proc.song.name).trim(), proc.song.speed == 6 ? proc.song.tempo : 0, "Twisted Tracker " + appVersion() + ", LAME 4.1" }; if (j.tags.title.isEmpty()) j.tags.title = to.getFileNameWithoutExtension();
    std::vector<int> whose; holdPlugins (j.held, *j.song, j.rate, proc.pluginFactory(), proc.synthFactory(), j.notMade, j.fx, j.syn, nullptr, nullptr, &whose);
    if (! j.notMade.empty() && ! anyway)
    {
        const auto without = j.notMade; j.requestStop(); j.go (true); mp3Job.reset();   // (never started: ended here - then its plug-ins go, on this thread)
        juce::WeakReference<ProjectControl> w (this); askIncomplete ("THE MP3", without, whose, [w, to, quality] { if (w != nullptr) w->makeMp3 (to, quality, true); }); return;
    }
    mp3Hidden = false; mp3Shown = -1; j.go (false); showMp3();
}
void ProjectControl::stopMp3() { if (mp3Job != nullptr) { mp3Job->requestStop(); say ("STOPPING - WHAT WAS THERE STAYS AS IT WAS"); showMp3(); } }
void ProjectControl::showMp3()
{
    if (mp3Job == nullptr) return; juce::WeakReference<ProjectControl> w (this); auto& j = *mp3Job; const double p = juce::jlimit (0.0, 1.0, j.prog.load());
    Sheet::Content c; c.title = "MAKING " + j.to.getFileName().toUpperCase(); c.progress = p; bool amber = false; const auto foot = j.stopAsked() || j.stuckSeconds() > RenderJob::slowAfter ? j.footer ("MP3", amber) : juce::String();
    c.lines.push_back ({ foot.isNotEmpty() ? foot : juce::String (juce::roundToInt (p * 100)) + "%", 20, amber ? boardcol::amber : boardcol::text });
    c.lines.push_back ({ "Playing the song into a file", 19, boardcol::text, true, j.encoding ? 2 : 1 }); c.lines.push_back ({ juce::String ("Making the MP3, ") + mp3::qualities[j.quality].tag, 19, boardcol::text, true, j.encoding ? 1 : 0 });
    c.lines.push_back ({ "You can keep playing and working. Changes you make now aren't in this MP3.", 18, boardcol::soft }); c.fieldsAfter = 99;
    c.keys.push_back ({ "CARRY ON WORKING", [w] { if (w != nullptr) { w->mp3Hidden = true; w->sheet.close(); w->say ("THE MP3 GOES ON - THE STATUS LINE SAYS WHEN IT IS DONE. EXPORT MP3 IN THE MENU SHOWS IT AGAIN"); } }, true });
    c.keys.push_back ({ "STOP", [w] { if (w != nullptr) w->stopMp3(); }, false, true }); c.onEscape = c.keys[0].fn; sheet.show (ed, std::move (c));
}
void ProjectControl::tickMp3()
{
    if (mp3Job == nullptr) return; const auto title = "MAKING " + mp3Job->to.getFileName().toUpperCase();
    if (! mp3Job->finished()) { const double p = mp3Job->prog.load(); if (std::abs (p - mp3Shown) > 0.004 || mp3Job->stopAsked() || mp3Job->stuckSeconds() > RenderJob::slowAfter) { mp3Shown = p; if (! mp3Hidden && sheet.isShowing (title)) showMp3(); } return; }
    const bool ok = mp3Job->ok; const auto why = mp3Job->why, left = mp3Job->leftOut.joinIntoString (", "), tag = juce::String (mp3::qualities[mp3Job->quality].tag); const auto to = mp3Job->to; const bool asked = mp3Job->stopAsked();
    RenderJob::release (std::move (mp3Job), 1000); mp3Job.reset(); if (sheet.isShowing (title)) sheet.close();
    say (ok ? "MADE " + to.getFileName() + ", " + tag + ", " + sizeText (to.getSize()) + ", IN " + to.getParentDirectory().getFullPathName() + (left.isEmpty() ? juce::String() : " - LEFT OUT: " + left) : asked ? juce::String ("STOPPED: NO MP3 WAS MADE") : "NO MP3: " + why);
}
void ProjectControl::previewAsk()
{
    if (preview != nullptr || job != nullptr || RenderJob::live() > 0 || sheet.isVisible() || ed.choice.isShowing()) return;
    juce::WeakReference<ProjectControl> w (this);
    Sheet::Content c;
    c.title = "MAKE THE LATEST PREVIEW?";
    c.lines.push_back ({ "A WAV of the song as it was just saved, in the project folder, for listening away from here. It takes the place of the last one.", 20 });
    c.keys.push_back ({ "MAKE IT", [w]
    {
        if (w == nullptr) return;
        w->sheet.close(); w->makePreview (false);
    }, true });
    c.keys.push_back ({ "NOT NOW", [w] { if (w != nullptr) w->sheet.close(); }, false, true });
    sheet.show (ed, std::move (c));
}
void ProjectControl::makePreview (bool anyway)
{
    if (RenderJob::live() > 0) { say ("NOT MADE: " + RenderJob::busyText()); return; }
    if (! proj.valid()) return;
    proc.capturePluginStates(); preview = std::make_unique<PreviewJob>(); auto& j = *preview;
    j.song = std::make_unique<Song> (proc.song); j.to = proj.folder.getChildFile ("Latest Preview.wav"); j.opts = proc.renderOptions(); j.rate = proc.getSampleRate() > 0 ? proc.getSampleRate() : 48000.0;
    std::vector<int> whose; holdPlugins (j.held, *j.song, j.rate, proc.pluginFactory(), proc.synthFactory(), j.notMade, j.fx, j.syn, nullptr, nullptr, &whose);
    if (! j.notMade.empty() && ! anyway)
    {
        const auto without = j.notMade; j.requestStop(); j.go (true); preview.reset();
        juce::WeakReference<ProjectControl> w (this); askIncomplete ("THE PREVIEW", without, whose, [w] { if (w != nullptr) w->makePreview (true); }); return;
    }
    j.go (false); say ("MAKING LATEST PREVIEW.WAV - CARRY ON WORKING");
}

// ============================================================================ the window's timer, the start
void ProjectControl::tick()
{
    const double now = juce::Time::getMillisecondCounterHiRes();
    if (proj.valid() && now - lastWatch > watchEvery && ! ed.isSaving()) { lastWatch = now; watch(); }
    if (proj.valid() && lookedAt != proc.history.changeId() && ! ed.isSaving()) look();
    if (job != nullptr)
    {
        if (job->finished()) finishCollect();
        else
        {
            const double p = job->step.load() + job->part.load();
            if (std::abs (p - shownPart) > 0.004 || job->stopAsked() || job->stuckSeconds() > RenderJob::slowAfter)
            {
                shownPart = p;
                if (! jobHidden && sheet.title().startsWith ("COLLECTING ")) showProgress();
            }
        }
    }
    tickMp3();
    if (preview != nullptr && preview->finished())
    {
        const bool ok = preview->ok; const auto why = preview->why; const auto left = preview->leftOut.joinIntoString (", ");
        RenderJob::release (std::move (preview), 1000); preview.reset();
        say (ok ? "LATEST PREVIEW.WAV IS IN THE PROJECT" + (left.isEmpty() ? juce::String() : " - NOT THE WHOLE SOUND, WITHOUT: " + left) : "NO PREVIEW: " + why);
    }
    if (opening != nullptr)
    {
        const double p = openingPart->load();
        if (! sheet.isVisible() || (sheet.isShowing ("OPENING THE ARCHIVE") && std::abs (p - shownPart) > 0.01))
        {
            shownPart = p;
            juce::WeakReference<ProjectControl> w (this);
            Sheet::Content c;
            c.title = "OPENING THE ARCHIVE"; c.progress = p; c.fieldsAfter = 99;
            c.lines.push_back ({ "Unpacking it into a new folder and checking every file", 20 });
            c.keys.push_back ({ "STOP", [w] { if (w != nullptr && w->opening != nullptr) w->opening->store (true); }, false, true });
            c.onEscape = c.keys[0].fn;
            sheet.show (ed, std::move (c));
        }
    }
    // the presets' copies: a moment after a list changes (the app's own lists are what counts)
    if (lastPresets > 0 && now - lastPresets > 5000.0 && ! prefs().getBoolValue ("noPresetCopies", false))
    {
        lastPresets = now;
        juce::String all; for (const auto& [n, t] : storage::presetFiles()) all << n << t;
        const auto h = juce::String::toHexString (all.hashCode64()) + storage::folder (storage::Place::Presets).getFullPathName();
        if (h != presetsSeen)
        {
            presetsSeen = h;
            auto why = std::make_shared<juce::String>();
            later ([why] { juce::String w; if (! storage::copyPresets (w)) *why = w; }, [this, why] { if (why->isNotEmpty()) say ("THE COPIES OF YOUR PRESETS WEREN'T WRITTEN (YOUR PRESETS ARE SAFE IN THE APP): " + *why); });
        }
    }
}

void ProjectControl::useInstrumentPlace()
{
    if (! storage::isSet (storage::Place::Instruments)) { setInstrumentFolder ({}); return; }
    setInstrumentFolder (storage::ready (storage::Place::Instruments));
}

void ProjectControl::startUp()
{
    lastPresets = 1;
    useInstrumentPlace();
    // an archive that was being made when the app stopped: only its unfinished file, by its own name, and only if you say so
    const auto p = prefs().getValue ("archiveBeingMade");
    if (p.isEmpty() || ! juce::File::isAbsolutePath (p)) return;
    const juce::File f (p);
    if (! f.existsAsFile() || ! f.getFileName().startsWith (".") || ! f.getFileName().contains (".zip") || ! f.getFileName().endsWith (".part")) { prefs().removeValue ("archiveBeingMade"); return; }
    if (archiveIsBeingMade (f)) return;   // (another copy of the app is writing it now)
    juce::WeakReference<ProjectControl> w (this);
    juce::Timer::callAfterDelay (1500, [w, f]
    {
        if (w == nullptr || w->ed.choice.isShowing()) return;   // (the crash's own question first: this one waits for the next start)
        Sheet::Content c;
        c.title = "AN ARCHIVE WASN'T FINISHED";
        c.lines.push_back ({ "The app stopped while it was making " + f.getFileName().substring (1).upToLastOccurrenceOf (".zip", true, false) + ".", 20 });
        c.lines.push_back ({ "Its unfinished file (" + sizeText (f.getSize()) + ") is of no use. Your song and your files weren't touched.", 19 });
        c.keys.push_back ({ "REMOVE IT", [w, f] { if (w != nullptr) { f.deleteFile(); prefs().removeValue ("archiveBeingMade"); w->sheet.close(); w->say ("REMOVED: " + f.getFileName().toUpperCase()); } }, true });
        c.keys.push_back ({ "LEAVE IT", [w] { if (w != nullptr) { prefs().removeValue ("archiveBeingMade"); w->sheet.close(); } }, false, true });
        w->sheet.show (w->ed, std::move (c));
    });
}

void ProjectControl::placeChanged (storage::Place p)
{
    if (p == storage::Place::Default) { for (auto x : { storage::Place::Instruments, storage::Place::Songs, storage::Place::Presets }) if (storage::ownChoice (x) == juce::File()) placeChanged (x); return; }
    if (p == storage::Place::Instruments) { useInstrumentPlace(); ed.refreshAll(); }
    if (p == storage::Place::Samples && storage::isSet (p)) proc.editorState.sampleFolder = storage::chosen (p).getFullPathName();
    if (p == storage::Place::Songs && storage::isSet (p)) rememberFolder (proc.editorState.lastFolder, "songFolder", storage::ready (p));
    if (p == storage::Place::Presets) presetsSeen = {};
}
} // namespace prv::ui
