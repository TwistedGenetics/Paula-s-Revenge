// Twisted Tracker - (PW-WP3) see StoragePage.h
#include "StoragePage.h"
#include "ChoiceBox.h"

namespace prv::ui
{
using storage::Place; using storage::State;
static juce::String size (juce::int64 b)
{
    if (b >= (juce::int64) 1000 << 20) return juce::String ((double) b / (1 << 30), 1) + " GB";
    if (b >= 10 << 20) return juce::String (juce::roundToInt ((double) b / (1 << 20))) + " MB";
    if (b >= 1 << 20) return juce::String ((double) b / (1 << 20), 1) + " MB";
    return juce::String (std::max<juce::int64> (1, b / 1024)) + " KB";
}
static juce::String words (const juce::String& s) { const int p = s.indexOfChar ('/') >= 0 ? s.indexOfChar ('/') : s.length(); return s.substring (0, 1) + s.substring (1, p).toLowerCase() + s.substring (p); }   // (a path keeps its letters)
juce::int64 StorageHost::estimate() const
{
    juce::int64 n = songBytes + 65536;
    for (const auto& a : assets) if (a.local != juce::File()) n += a.asset.bytes;
    if (choices.installer && installer.valid()) n += installer.bytes;
    if (choices.instruments) n += songBytes;
    if (choices.originals) n += originalsBytes;
    if (choices.images) n += imagesBytes;
    if (choices.mixdown) n += mixBytes;
    if (choices.stems) n += stemsBytes;
    return n;
}

StoragePage::StoragePage (StorageHost& h) : host (h), board (*this) { setWantsKeyboardFocus (true); setOpaque (true); getProperties().set ("prvModern", true); }

void StoragePage::open (Tab t)
{
    now = t;
    refresh();
    if (t == Tab::Locations) lookAgain();
    if (t == Tab::Archive || t == Tab::Check) { juce::Component::SafePointer<StoragePage> safe (this); host.lookAtNeeds ([safe] { if (safe != nullptr) safe->refresh(); }); }
}
bool StoragePage::keyPressed (const juce::KeyPress& k) { if (k == juce::KeyPress::escapeKey) { if (onClose) onClose(); return true; } return false; }

void StoragePage::lookAgain()
{
    if (busy.exchange (true)) return;
    // (its own thread, let go: a network drive can take a minute to say it isn't there. It touches nothing of the page but through the message thread)
    juce::Component::SafePointer<StoragePage> safe (this);
    prv::letGo ([safe]
    {
        auto got = std::make_shared<std::map<Place, storage::Status>>();
        for (const auto& i : storage::all()) (*got)[i.place] = storage::check (i.place);
        juce::MessageManager::callAsync ([safe, got] { if (safe == nullptr) return; safe->states = *got; safe->busy = false; safe->refresh(); });
    });
}

void StoragePage::change (Place p, const juce::File& f)
{
    const auto old = storage::shown (p);
    juce::String why;
    if (! storage::set (p, f, why)) { say ("NOT CHANGED: " + why); lookAgain(); refresh(); return; }
    if (onPlaceChanged) onPlaceChanged (p);
    say (juce::String (storage::info (p).name) + ": NEW FILES GO TO " + storage::shown (p).toUpperCase() + " - THE ONES YOU HAVE STAY WHERE THEY ARE");
    lookAgain(); refresh();
}

juce::Rectangle<float> StoragePage::header()
{
    auto S = [this] (float v) { return board.S (v); };
    auto r = getLocalBounds().toFloat().reduced (S (4), S (2));
    auto top = r.removeFromTop (S (42)); r.removeFromTop (S (6));
    titleArea = top.removeFromLeft (S (118));
    const float h = S (36);
    auto k = [&] (const juce::String& t, Tab x) { const float w = board.keyWidth (t, h); board.key (t, top.removeFromLeft (w).withSizeKeepingCentre (w, h), [this, x] { open (x); }, now == x || (x == Tab::Archive && now == Tab::Check) ? Board::Look::On : Board::Look::Normal); top.removeFromLeft (S (8)); };
    k ("LOCATIONS", Tab::Locations); k ("PROJECT FOLDER", Tab::Project); k ("ARCHIVE", Tab::Archive);
    const float w = board.keyWidth ("CLOSE", h);
    board.key ("CLOSE", top.removeFromRight (w).withSizeKeepingCentre (w, h), [this] { if (onClose) onClose(); });
    return r;
}

void StoragePage::refresh()
{
    if (getWidth() <= 0) return;
    board.clear();
    auto r = header();
    switch (now)
    {
        case Tab::Locations: locations (r); break;
        case Tab::Project: projectTab (r); break;
        case Tab::Archive: archive (r); break;
        case Tab::Check: check (r); break;
    }
    repaint();
}

void StoragePage::paint (juce::Graphics& g)
{
    g.fillAll (boardcol::back);
    const auto& T = modern::live();
    g.setColour (boardcol::cyan); g.setFont (T.label (24));
    g.drawText ("STORAGE", titleArea, juce::Justification::centredLeft, true);
    board.paint (g);
}

void StoragePage::locations (juce::Rectangle<float> r)
{
    auto S = [this] (float v) { return board.S (v); };
    juce::StringArray gone;
    for (const auto& [p, s] : states) { juce::ignoreUnused (p); if (s.state == State::NotConnected) gone.addIfNotAlreadyThere (s.drive); }
    if (! gone.isEmpty())
    {
        auto w = r.removeFromTop (S (48)); r.removeFromTop (S (7));
        board.plate (w, {}, {}, true);
        auto in = w.reduced (S (12), S (6));
        board.key ("LOOK AGAIN", in.removeFromRight (board.keyWidth ("LOOK AGAIN", S (34))), [this] { lookAgain(); say ("LOOKING AT THE FOLDERS AGAIN"); });
        const auto t = gone.joinIntoString (", ").toUpperCase() + (gone.size() == 1 ? " ISN'T CONNECTED." : " AREN'T CONNECTED.");
        board.text (t, in.removeFromLeft (Board::widthOf (t, S (19)) * 1.04f + S (12)), 19, boardcol::amber);
        board.text ("Nothing has been moved, and nothing is saved anywhere else without asking you.", in, 18);
    }
    auto foot = r.removeFromBottom (S (44));
    int files = -1, libs = 0; for (const auto& i : storage::all()) (i.library ? libs : files)++;
    const float gap = S (7), row = std::min (S (45), (r.getHeight() - 3 * S (Board::kTitleH) - 2 * gap - S (18)) / (float) (files + libs + 1));
    auto group = [&] (int which, const juce::String& title, const juce::String& small, int n)   // (0 the places, 1 the libraries, 2 the default folder)
    {
        auto p = r.removeFromTop (S (Board::kTitleH) + row * (float) n + S (6)); r.removeFromTop (gap);
        board.plate (p, title, small);
        p.removeFromTop (S (Board::kTitleH) + S (3));
        for (const auto& i : storage::all())
        {
            if ((i.place == storage::Place::Default ? 2 : i.library ? 1 : 0) != which) continue;
            auto l = p.removeFromTop (row).reduced (S (12), 0);
            const auto it = states.find (i.place);
            const auto st = it != states.end() ? it->second.state : storage::isSet (i.place) ? State::Checking : storage::standard (i.place) != juce::File() ? State::Standard : State::AsBefore;
            const bool set = storage::ownChoice (i.place) != juce::File(), known = storage::folder (i.place) != juce::File(), off = st == State::NotConnected || st == State::Gone;
            const float kh = std::min (S (33), row - S (6));
            auto key = [&] (const juce::String& t, float w, std::function<void()> fn, bool on) { board.key (t, l.removeFromRight (S (w)).withSizeKeepingCentre (S (w), kh), std::move (fn), Board::Look::Normal, on); l.removeFromRight (S (8)); };
            const auto place = i.place;
            key ("RESET", 92, [this, place] { const juce::String n = storage::info (place).name; storage::reset (place); if (onPlaceChanged) onPlaceChanged (place); say (n + (storage::fromDefault (place) ? ": IN THE DEFAULT FOLDER AGAIN" : ": BACK TO THE DEFAULT") + juce::String (" - NO FILES WERE MOVED")); lookAgain(); refresh(); }, set);
            key ("OPEN", 84, [this, place] { const auto f = storage::ready (place); if (f.isDirectory()) f.revealToUser(); else say ("THAT FOLDER ISN'T THERE NOW"); }, known && ! off);
            key ("CHANGE...", 118, [this, place]
            {
                const juce::String n = storage::info (place).name;
                auto start = storage::folder (place); if (! start.isDirectory()) start = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory);
                juce::Component::SafePointer<StoragePage> safe (this);
                host.pickFolder ("Where should " + n.toLowerCase() + " go?", start, [safe, place] (juce::File f) { if (safe != nullptr && f != juce::File()) safe->change (place, f); });
            }, true);
            const auto tone = st == State::Ready ? Board::Tone::Good : off || st == State::CantWrite ? Board::Tone::Bad : Board::Tone::Plain;
            board.chip (l.removeFromRight (S (184)).withSizeKeepingCentre (S (184), std::min (S (29), row - S (8))), storage::stateText (st), tone);
            l.removeFromRight (S (10));
            board.text (i.name, l.removeFromLeft (S (236)), 19);
            board.text (storage::shown (i.place) + (storage::fromDefault (i.place) ? "  (in the default folder)" : ""), l, 18, pc (0xffcfdae5));
        }
    };
    group (2, "ONE FOLDER FOR EVERYTHING", "Each kind below then gets its own folder inside it, unless you choose another place for it", 1);
    group (0, "WHERE NEW FILES GO", "Changing a place never moves or deletes the files you already have", files);
    group (1, "SOUND LIBRARIES", "Folders the app looks in", libs);
    foot = foot.reduced (S (6), S (4));
    const float a = board.keyWidth ("RESTORE ALL DEFAULTS", S (34)), b = board.keyWidth ("OPEN THAT FOLDER", S (34));
    board.key ("RESTORE ALL DEFAULTS", foot.removeFromRight (a), [this]
    {
        juce::Component::SafePointer<StoragePage> safe (this);
        showMenu ("RESTORE ALL DEFAULTS? YOUR FILES STAY WHERE THEY ARE", { { "RESTORE THE DEFAULT PLACES", [safe] { if (safe == nullptr) return; storage::resetAll(); if (safe->onPlaceChanged) for (const auto& i : storage::all()) safe->onPlaceChanged (i.place); safe->say ("ALL PLACES ARE BACK TO THEIR DEFAULTS - NO FILES WERE MOVED"); safe->lookAgain(); safe->refresh(); } } });
    });
    foot.removeFromRight (S (8));
    board.key ("OPEN THAT FOLDER", foot.removeFromRight (b), [] { juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Paula's Revenge").revealToUser(); });
    const juce::String kept = "KEPT BY THE APP ON THIS COMPUTER:";
    board.text (kept, foot.removeFromLeft (Board::widthOf (kept, S (18)) * 1.04f + S (10)), 18, boardcol::soft);
    board.text ("crash-recovery autosave, settings, logs", foot, 18);
}

void StoragePage::projectTab (juce::Rectangle<float> r)
{
    auto S = [this] (float v) { return board.S (v); };
    const auto& p = host.project();
    const bool made = p.valid();
    auto left = r.removeFromLeft ((r.getWidth() - S (9)) * 0.5f); r.removeFromLeft (S (9));
    board.plate (left, made ? "THIS SONG IS A PROJECT" : "MAKE THIS SONG A PROJECT", made ? "Its folder can be moved or renamed as a whole" : "Optional: ordinary songs work as before");
    auto l = left.reduced (S (16), 0).withTrimmedTop (S (Board::kTitleH + 14));
    auto line = [&] (float h) { auto x = l.removeFromTop (S (h)); l.removeFromTop (S (10)); return x; };
    board.text ("A project is one folder that holds the song, its notes and anything that belongs with it.", line (52), 19, boardcol::text, 3, juce::Justification::topLeft);
    const auto clouds = host.cloudFolders();
    if (made)
    {
        board.text ("IT IS HERE", line (26), 21);
        board.text (storage::pretty (p.folder), line (56), 19, pc (0xffcfdae5), 3, juce::Justification::topLeft);
    }
    else
    {
        board.text ("WHERE?", line (26), 21);
        const int n = 1 + clouds.size();
        auto row = line (72);
        const float w = (row.getWidth() - S (8) * (float) (n - 1)) / (float) n;
        for (int i = 0; i < n; ++i)
        {
            auto k = row.removeFromLeft (w); row.removeFromLeft (S (8));
            const auto name = i == 0 ? juce::String ("THIS COMPUTER") : clouds[i - 1].first;
            board.key (name, k.removeFromTop (S (44)), [this, i] { projectPlace = i; refresh(); }, projectPlace == i ? Board::Look::On : Board::Look::Normal);
            board.text (i == 0 ? "Not synced" : "Found here", k, 16, boardcol::soft, 1, juce::Justification::centred);
        }
        auto o = line (36);
        const float ow = board.keyWidth ("ANOTHER FOLDER...", S (34));
        board.key ("ANOTHER FOLDER...", o.removeFromLeft (ow), [this] { juce::Component::SafePointer<StoragePage> safe (this); host.pickFolder ("Where should the project folder go?", juce::File::getSpecialLocation (juce::File::userDocumentsDirectory), [safe] (juce::File f) { if (safe != nullptr && f.isDirectory()) { safe->otherFolder = f; safe->projectPlace = -1; safe->refresh(); } }); }, projectPlace < 0 ? Board::Look::On : Board::Look::Normal);
        o.removeFromLeft (S (10));
        board.text (projectPlace < 0 ? storage::pretty (otherFolder) : projectPlace > 0 ? juce::String ("Your cloud app does the syncing. No sign-in here.") : juce::String ("You can move it into a cloud folder later."), o, 18, boardcol::soft);
    }
    const bool keep = made ? p.keepSaves : host.keepSaves, prev = made ? p.offerPreview : host.offerPreview;
    auto toggle = [&] (bool on, const juce::String& t, std::function<void()> fn) { auto x = line (36); board.key (on ? "ON" : "OFF", x.removeFromLeft (S (60)), std::move (fn), on ? Board::Look::On : Board::Look::Normal); x.removeFromLeft (S (12)); board.text (t, x, 18); };
    toggle (keep, "KEEP THE LAST 5 SAVES in the project's Versions folder", [this, keep, prev] { host.projectOptions (! keep, prev); refresh(); });
    toggle (prev, "OFFER A LATEST PREVIEW WAV after saving, for listening away from here", [this, keep, prev] { host.projectOptions (keep, ! prev); refresh(); });
    auto b = line (44);
    if (made)
    {
        const float w1 = board.keyWidth ("SHOW IT", S (40)), w2 = board.keyWidth ("OPEN THE NOTES", S (40));
        board.key ("SHOW IT", b.removeFromLeft (w1), [this] { host.project().folder.revealToUser(); }); b.removeFromLeft (S (9));
        board.key ("OPEN THE NOTES", b.removeFromLeft (w2), [this] { host.showNotes(); }, Board::Look::Main);
        board.text ("The song you started from is still where it was, unchanged.", line (50), 18, boardcol::soft, 3, juce::Justification::topLeft);
    }
    else
    {
        board.key ("MAKE THE PROJECT FOLDER", b.removeFromLeft (board.keyWidth ("MAKE THE PROJECT FOLDER", S (40))), [this, clouds]
        {
            juce::File parent;
            if (projectPlace < 0) parent = otherFolder;
            else if (projectPlace > 0 && projectPlace <= clouds.size()) { parent = clouds[projectPlace - 1].second.getChildFile ("Paula's Revenge").getChildFile ("Projects"); parent.createDirectory(); }
            else { parent = storage::isSet (Place::Songs) ? storage::chosen (Place::Songs) : juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Twisted Tracker"); if (! storage::isSet (Place::Songs)) parent.createDirectory(); }
            host.makeProjectIn (parent);
        }, Board::Look::Main);
        board.text ("Your song file is copied into the new folder and checked. The original stays where it is.", line (50), 18, boardcol::soft, 3, juce::Justification::topLeft);
    }

    const bool cloud = made ? [&] { for (const auto& c : clouds) if (p.folder.isAChildOf (c.second)) return true; return false; }() : projectPlace > 0;
    board.plate (r, "WHAT'S IN THE FOLDER");
    auto t = r.reduced (S (16), 0).withTrimmedTop (S (Board::kTitleH + 12));
    board.text (made ? p.folder.getFileName() : host.projectName(), t.removeFromTop (S (34)), 21, boardcol::cyan);
    const juce::String song = made ? p.song : host.projectName() + ".prv";
    for (const auto& [a, d] : { std::pair<juce::String, juce::String> { song, "The song. Opens on its own too" }, { "Song Notes.md", "Plain text you can edit on your phone" }, { "Latest Preview.wav", prev ? "Made when you say yes after a save" : "Off" }, { "Images, References", "Yours to fill" },
                                 { "Exports", "Mixdowns and stems of this song start here" }, { "Versions", keep ? "The last 5 saves, and replaced notes" : "Replaced notes only" }, { "Assets", "Wavetables and breaks the song needs" }, { "Project.json", "For the app: leave this one alone" } })
    { auto x = t.removeFromTop (S (33)); board.text (a, x.removeFromLeft (x.getWidth() * 0.44f), 19); board.text (d, x, 18, boardcol::soft); }
    if (cloud)
    {
        t.removeFromTop (S (18));
        board.text ("Let syncing finish before opening the song on another computer.", t.removeFromTop (S (28)), 19, boardcol::amber);
        board.text ("Notes changed in two places can be joined. Songs can't: if the song changed in both, yours is saved as a separate copy.", t.removeFromTop (S (56)), 18, boardcol::text, 3, juce::Justification::topLeft);
    }
}

void StoragePage::archive (juce::Rectangle<float> r)
{
    auto S = [this] (float v) { return board.S (v); };
    auto right = r.removeFromRight (std::min (S (440), r.getWidth() * 0.31f)); r.removeFromRight (S (9));
    board.plate (r, "WHAT GOES IN THE ARCHIVE");
    auto l = r.reduced (S (12), 0).withTrimmedTop (S (Board::kTitleH + 4));
    auto& c = host.choices;
    const int lost = host.missingAssets();
    juce::int64 ab = 0; int found = 0; for (const auto& a : host.assets) if (a.local != juce::File()) { ab += a.asset.bytes; ++found; }
    struct Row { juce::String name, detail; juce::String size; bool* on; bool warn = false, enabled = true; std::function<void()> extra; juce::String extraText; };
    const bool looked = host.looked;
    std::vector<Row> rows {
        { "THE SONG", "Every block, sample, built-in sound, effect, plug-in setting, automation and modulation", looked ? size (host.songBytes) : "...", nullptr },
        { "SONG NOTES", "Also as Song Notes.md", "", nullptr },
        { "WAVETABLES & BREAKS", ! looked ? juce::String ("Looking...") : lost > 0 ? juce::String (lost) + " of " + juce::String ((int) host.assets.size()) + " not found: see CHECK FIRST" : host.assets.empty() ? juce::String ("The song uses none of its own") : juce::String (found) + " files HELIX and CHOPPAGE play", ab > 0 ? size (ab) : juce::String(), nullptr, lost > 0 },
        { "PLUG-IN LIST", "Names, makers, versions and which controls the song moves", "", nullptr },
        { "THIS VERSION OF THE APP", ! host.installer.valid() ? "No installer kept for this version" : host.installer.verified ? "Its installer, checked file by file against the app you are running" : "NOT VERIFIED: " + host.installer.how, host.installer.valid() ? size (host.installer.bytes) : juce::String(), &c.installer, host.installer.valid() && ! host.installer.verified, host.installer.valid(), [this] { host.chooseInstaller(); }, host.installer.valid() ? "CHANGE..." : "CHOOSE IT..." },
        { "MIXDOWN", "The whole song as one WAV, in case a plug-in is gone one day", "about " + size (host.mixBytes), &c.mixdown },
        { "STEMS", "A WAV for each track: the safest copy for the far future", "about " + size (host.stemsBytes), &c.stems },
        { "ORIGINAL SAMPLE FILES", "The song holds the samples it plays. This adds the untrimmed files", host.originalsBytes > 0 ? size (host.originalsBytes) : juce::String(), &c.originals },
        { "SAVED INSTRUMENTS", "A file for each instrument, to load in other songs", looked ? "about " + size (host.songBytes) : "...", &c.instruments },
        { "ALL MY PRESETS", "Synth, effect, EQ and TABLE presets", "", &c.presets },
        { "IMAGES & REFERENCES", host.project().valid() ? "From the project folder" : "Only a project has these", host.imagesBytes > 0 ? size (host.imagesBytes) : juce::String(), &c.images, false, host.project().valid() } };
    const float rh = std::min (S (52), (l.getHeight() - S (6)) / (float) rows.size());
    for (auto& w : rows)
    {
        auto x = l.removeFromTop (rh);
        auto sw = x.removeFromLeft (S (72)).withSizeKeepingCentre (S (68), std::min (S (31), rh - S (8)));
        const bool on = w.on == nullptr || (*w.on && w.enabled);
        if (w.on == nullptr) board.chip (sw, "ALWAYS", Board::Tone::Good);
        else { auto* v = w.on; board.key (on ? "ON" : "OFF", sw, [this, v] { *v = ! *v; refresh(); }, on ? Board::Look::On : Board::Look::Normal, w.enabled); }
        x.removeFromLeft (S (12));
        board.text (on && w.size.isNotEmpty() ? w.size : juce::String ("-"), x.removeFromRight (S (108)), 17, pc (0xffcfdae5), 1, juce::Justification::centredRight);
        board.text (w.name, x.removeFromLeft (S (244)), 19);
        if (w.extraText.isNotEmpty()) { const float ew = board.keyWidth (w.extraText, S (31)); board.key (w.extraText, x.removeFromRight (ew).withSizeKeepingCentre (ew, std::min (S (31), rh - S (8))), w.extra); x.removeFromRight (S (8)); }
        board.text (w.detail, x, 17, w.warn ? boardcol::amber : pc (0xffbccad7), 2);
    }
    auto top = right.removeFromTop (S (300)); right.removeFromTop (S (9));
    board.plate (top, "THE ARCHIVE");
    auto t = top.reduced (S (14), 0).withTrimmedTop (S (Board::kTitleH + 10));
    board.text (host.archiveName + ".zip", t.removeFromTop (S (28)), 21);
    board.text ("Any computer can unzip it. Inside is a project folder, ready to open in the app.", t.removeFromTop (S (50)), 18, boardcol::text, 3, juce::Justification::topLeft);
    auto pair = [&] (const juce::String& a, const juce::String& b) { auto x = t.removeFromTop (S (30)); board.text (a, x.removeFromLeft (S (96)), 18, boardcol::soft); board.text (b, x, 19); };
    pair ("GOES TO", storage::shown (Place::Archives));
    pair ("SIZE", "about " + size (host.estimate()));
    const auto dir = storage::folder (Place::Archives); auto real = dir; while (! real.isDirectory() && real.getParentDirectory() != real) real = real.getParentDirectory();
    pair ("ROOM THERE", size (real.getBytesFreeOnVolume()));
    t.removeFromTop (S (8));
    auto k = t.removeFromTop (S (42));
    board.key ("CHECK FIRST", k.removeFromLeft ((k.getWidth() - S (9)) * 0.45f), [this] { open (Tab::Check); }, lost > 0 ? Board::Look::Main : Board::Look::Normal); k.removeFromLeft (S (9));
    board.key ("COLLECT ALL & SAVE...", k, [this] { host.askCollect(); }, lost > 0 ? Board::Look::Normal : Board::Look::Main);
    board.plate (right.removeFromTop (std::min (right.getHeight(), S (222))), "NOT INCLUDED");
    const auto ni = juce::Rectangle<float> (top.getX(), top.getBottom() + S (9), top.getWidth(), S (222));
    board.text ("Plug-ins themselves, their licences, and sample libraries a plug-in keeps for itself. You'll need those installed to hear them again. A mixdown or stems keep the sound whatever happens.", ni.reduced (S (14), 0).withTrimmedTop (S (Board::kTitleH + 10)), 18, boardcol::text, 8, juce::Justification::topLeft);
}

void StoragePage::check (juce::Rectangle<float> r)
{
    auto S = [this] (float v) { return board.S (v); };
    const int lost = host.missingAssets();
    auto w = r.removeFromTop (S (50)); r.removeFromTop (S (7));
    board.plate (w, {}, {}, lost > 0);
    auto in = w.reduced (S (12), S (7));
    const juce::String go = lost > 0 ? "COLLECT WITHOUT " + juce::String (lost == 1 ? "IT" : "THEM") : juce::String ("COLLECT ALL & SAVE...");
    board.key (go, in.removeFromRight (board.keyWidth (go, S (36))), [this] { host.askCollect(); }, lost > 0 ? Board::Look::Normal : Board::Look::Main); in.removeFromRight (S (9));
    board.key ("BACK", in.removeFromRight (board.keyWidth ("BACK", S (36))), [this] { open (Tab::Archive); });
    board.text (! host.looked ? juce::String ("LOOKING...") : lost > 0 ? juce::String (lost) + (lost == 1 ? " THING THE SONG NEEDS CAN'T BE FOUND" : " THINGS THE SONG NEEDS CAN'T BE FOUND") : juce::String ("EVERYTHING THE SONG NEEDS WAS FOUND"), in, 19, lost > 0 ? boardcol::amber : boardcol::green);

    // (the longer list gets the room; what doesn't fit is counted, never left out unsaid)
    const float rh = S (40), th = S (Board::kTitleH), hh = S (28);
    const int as = (int) host.assets.size() + 1, ps = std::max (1, (int) host.plugins.size());
    const float room = r.getHeight() - 2 * (th + hh) - S (9) - S (12);
    const int fit = std::max (2, (int) (room / rh)), af = std::min (as, std::max (1, std::max (fit - ps, fit / 2))), pf = std::max (1, fit - af);
    auto head = [&] (juce::Rectangle<float>& a, std::initializer_list<std::pair<const char*, float>> cols) { auto x = a.removeFromTop (hh).reduced (S (14), 0); const float tw = x.getWidth(); for (auto& [n, f] : cols) board.text (n, x.removeFromLeft (tw * f), 16, pc (0xffa9bacb)); };
    auto fa = r.removeFromTop (th + hh + rh * (float) af + S (4)); r.removeFromTop (S (9));
    board.plate (fa, "FILES");
    fa.removeFromTop (th);
    head (fa, { { "WHAT", 0.28f }, { "USED BY", 0.24f }, { "STATE", 0.38f } });
    auto row = [&] (juce::Rectangle<float>& a) { return a.removeFromTop (rh).reduced (S (14), 0); };
    {
        auto x = row (fa); const float tw = x.getWidth();
        board.text ("All its samples", x.removeFromLeft (tw * 0.28f), 18); board.text ("Its instruments", x.removeFromLeft (tw * 0.24f), 18); board.text ("In the song", x, 18, boardcol::green);
    }
    for (int i = 0; i < (int) host.assets.size() && i < af - 1; ++i)
    {
        const auto& a = host.assets[(size_t) i];
        auto x = row (fa); const float tw = x.getWidth();
        if (i == af - 2 && (int) host.assets.size() > af - 1) { board.text ("... and " + juce::String ((int) host.assets.size() - i) + " more (all are in the archive's list)", x, 18, boardcol::amber); break; }
        const bool picked = host.chosenAssets.count (a.need.id) != 0;
        board.text (a.need.name() + (a.need.kind == AssetNeed::Kind::Break ? " (break)" : a.need.kind == AssetNeed::Kind::Cycles ? " (cycles)" : " (wavetable)"), x.removeFromLeft (tw * 0.28f), 18);
        board.text (a.need.usedBy, x.removeFromLeft (tw * 0.24f), 18, pc (0xffcfdae5));
        if (a.local == juce::File() || picked) { const auto need = a.need; const juce::String t = picked ? "CHANGE..." : "FIND IT..."; board.key (t, x.removeFromRight (board.keyWidth (t, S (32))).withSizeKeepingCentre (board.keyWidth (t, S (32)), S (32)), [this, need] { host.findAsset (need); }, picked ? Board::Look::Normal : Board::Look::Main); }
        board.text (picked ? "You picked " + host.chosenAssets.at (a.need.id).getFileName() : a.local != juce::File() ? (a.state == AssetReport::State::ChangedOutside ? juce::String ("In the project (the file it came from has changed since)") : a.local.isAChildOf (host.project().folder) && host.project().valid() ? juce::String ("In the project") : juce::String ("Found")) : a.note.isEmpty() ? juce::String ("Not found") : words (a.note),
                    x, 18, picked || a.local != juce::File() ? boardcol::green : boardcol::amber, 2);
    }
    board.plate (r, "PLUG-INS THE SONG NEEDS", "Their settings are in the song. The plug-ins themselves aren't copied");
    r.removeFromTop (th);
    head (r, { { "PLUG-IN", 0.26f }, { "KIND", 0.1f }, { "USED BY", 0.26f }, { "VERSION HERE", 0.12f }, { "STATE", 0.26f } });
    if (host.plugins.empty()) board.text (host.looked ? "None: every sound is the app's own" : "...", row (r), 18, boardcol::soft);
    for (int i = 0; i < (int) host.plugins.size() && i < pf; ++i)
    {
        const auto& p = host.plugins[(size_t) i];
        auto x = row (r); const float tw = x.getWidth();
        if (i == pf - 1 && (int) host.plugins.size() > pf) { board.text ("... and " + juce::String ((int) host.plugins.size() - i) + " more (all are in the archive's list)", x, 18, boardcol::amber); break; }
        board.text (p.name + (p.maker.isNotEmpty() ? " (" + p.maker + ")" : juce::String()), x.removeFromLeft (tw * 0.26f), 18); board.text (p.format, x.removeFromLeft (tw * 0.1f), 18); board.text (p.usedBy, x.removeFromLeft (tw * 0.26f), 17, pc (0xffcfdae5), 2);
        board.text (p.version.isEmpty() ? juce::String ("-") : p.version, x.removeFromLeft (tw * 0.12f), 18); board.text (p.installed ? "Installed" : "Not installed here", x, 18, p.installed ? boardcol::green : boardcol::amber);
    }
}
} // namespace prv::ui
