    // ================================================================ PW-WP3: storage, projects, notes, archives, Cmd+K keys, random fills
    // (included inside struct Ui2Test: it is the app's own test friend)
    struct Wp3Room   // a place of its own for every file these tests write; the user's places and folders are put back after
    {
        juce::File dir;
        juce::StringArray keys; juce::Array<juce::String> was;
        juce::File journal, store;
        Wp3Room()
        {
            dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("prv wp3 " + juce::Uuid().toString().substring (0, 8));
            dir.createDirectory();
            journal = prv::notes::journalFolder(); store = prv::installerStore();
            prv::notes::journalFolder() = dir.getChildFile ("journal"); prv::installerStore() = dir.getChildFile ("store");
            prv::storage::resetAll();
            prv::ui::ProjectControl::watchEvery = 60.0;
            juce::String why;
            for (auto p : { std::make_pair (prv::storage::Place::Archives, "Archives"), std::make_pair (prv::storage::Place::Songs, "Songs") }) { dir.getChildFile (p.second).createDirectory(); prv::storage::set (p.first, dir.getChildFile (p.second), why); }
        }
        ~Wp3Room() { prv::storage::resetAll(); prv::notes::journalFolder() = journal; prv::installerStore() = store; prv::ui::ProjectControl::watchEvery = 3000.0; if (std::getenv ("PRV_KEEP") == nullptr) dir.deleteRecursively(); }
        juce::File at (const juce::String& n) const { return dir.getChildFile (n); }
    };
    static void wp3Wav (const juce::File& f, int frames, double a, double b)
    {
        f.getParentDirectory().createDirectory(); f.deleteFile();
        std::unique_ptr<juce::AudioFormatWriter> w (juce::WavAudioFormat().createWriterFor (new juce::FileOutputStream (f), 48000.0, 1, 24, {}, 0));
        juce::AudioBuffer<float> x (1, 2048 * frames);
        for (int i = 0; i < x.getNumSamples(); ++i) { const double p = juce::MathConstants<double>::twoPi * i / 2048.0; x.setSample (0, i, (float) (0.4 * std::sin (a * p) + 0.3 * std::sin (b * p + i / 2048))); }
        w->writeFromAudioSampleBuffer (x, 0, x.getNumSamples());
    }
    static void wp3Save (PaulaEditor& ed, const juce::File& f) { ed.writeSongTo (f, false); ed.finishSaving(); settle(); }
    static bool wp3Click (const prv::ui::Board& b, const juce::String& t, int which = 0) { auto* k = b.find (t, which); if (k == nullptr || ! k->isEnabled() || ! k->onClick) return false; k->onClick(); settle(); return true; }
    static std::vector<float> wp3Play (PaulaProcessor& pr, int blocks)
    {
        pr.withLock ([&] { pr.player.stop(); pr.player.jamAllOff(); pr.player.playSong(); });
        std::vector<float> out; juce::AudioBuffer<float> b (2, 480); juce::MidiBuffer m;
        for (int i = 0; i < blocks; ++i) { b.clear(); pr.processBlock (b, m); for (int s = 0; s < 480; ++s) out.push_back (b.getSample (0, s)); }
        pr.withLock ([&] { pr.player.stop(); pr.player.jamAllOff(); });
        return out;
    }
    static juce::String wp3Songs (const juce::File& f) { return prv::sha256Of (f); }

    // ---------------------------------------------------------------- the STORAGE page and its dialogues, at three sizes
    static void wp3Pages (const juce::File& out, int W, int H)
    {
        using V = PaulaProcessor::EditorState::View; using Tab = prv::ui::StoragePage::Tab; using P = prv::storage::Place;
        Wp3Room room;
        Rig r (22, W, H);
        auto& ed = *r.ed; auto& pr = *r.proc; auto& pc = ed.projects;
        RealWindow w (r);
        const juce::String at = " (" + juce::String (W) + " x " + juce::String (H) + ")", sz = "_" + juce::String (W) + "x" + juce::String (H) + ".png";
        line ("PW-WP3: THE STORAGE PAGE AND ITS DIALOGUES" + at);
        auto fits = [&] (const prv::ui::Board& b, const juce::String& what) { const auto bad = b.tooTight(); check (bad.isEmpty(), what + at + ": every word fits and every key is inside" + (bad.isEmpty() ? juce::String() : " - NOT: " + bad.joinIntoString (" | "))); };
        ed.setView (V::Mixer);
        snapTo (ed, out, "wp3_mixer_before" + sz);
        ed.openStorage (Tab::Locations); waitUntil ([&] { return ! pc.page.looking(); }, 20000); settle();
        const auto& b = pc.page.shown();
        check (pr.editorState.view == V::Storage && pc.page.isVisible() && b.count ("CHANGE...") == (int) prv::storage::all().size() && b.allText().contains ("SONGS & PROJECTS") && b.allText().contains ("crash-recovery autosave"),
               "STORAGE LOCATIONS" + at + ": a row with CHANGE... for each of the " + juce::String ((int) prv::storage::all().size()) + " places, and what the app keeps for itself");
        fits (b, "LOCATIONS"); snapTo (ed, out, "wp3_1_locations" + sz);
        // a place changed; its folder taken away; put back
        auto ex = room.at ("STUDIO/Exports"); ex.createDirectory();
        const auto keep = room.at ("Archives/keep me.txt"); keep.replaceWithText ("x");
        pc.page.change (P::Exports, ex); waitUntil ([&] { return ! pc.page.looking(); }, 20000); settle();
        const bool set = prv::storage::chosen (P::Exports) == ex && b.allText().contains ("READY");
        ex.getParentDirectory().moveFileTo (room.at ("UNPLUGGED")); pc.page.lookAgain(); waitUntil ([&] { return ! pc.page.looking(); }, 20000); settle();
        const bool gone = prv::storage::check (P::Exports).state != prv::storage::State::Ready && ! ex.exists();
        snapTo (ed, out, "wp3_1_locations_folder_gone" + sz);
        room.at ("UNPLUGGED").moveFileTo (room.at ("STUDIO")); pc.page.lookAgain(); waitUntil ([&] { return ! pc.page.looking(); }, 20000); settle();
        const bool back = prv::storage::check (P::Exports).state == prv::storage::State::Ready;
        pc.page.change (P::Exports, room.at ("not there")); settle();
        const bool refused = prv::storage::chosen (P::Exports) == ex && ed.statusText.startsWith ("NOT CHANGED");
        check (set && gone && back && refused && keep.existsAsFile(), "a place" + at + ": set " + juce::String (set ? "yes" : "NO") + "; its folder gone: said, nothing made in its place " + (gone ? "yes" : "NO") + "; back: READY " + (back ? "yes" : "NO") + "; a folder that isn't there is refused " + (refused ? "yes" : "NO"));
        prv::storage::reset (P::Exports);

        // PROJECT FOLDER
        wp3Save (ed, room.at ("roller.prv"));
        ed.openStorage (Tab::Project); settle();
        fits (b, "PROJECT FOLDER, an ordinary song"); snapTo (ed, out, "wp3_6_project_ordinary" + sz);
        pc.makeProjectIn (room.at ("Songs")); waitUntil ([&] { return pc.isProject(); }, 30000); settle();
        check (pc.isProject() && b.allText().contains ("THIS SONG IS A PROJECT"), "MAKE THE PROJECT FOLDER" + at + ": made, and the page says where (" + ed.statusText + ")");
        fits (b, "PROJECT FOLDER, a project"); snapTo (ed, out, "wp3_6_project_made" + sz);

        // ARCHIVE, CHECK FIRST with something missing, the dialogue, the end
        const auto table = room.at ("elsewhere/Reese Sync 2.wav"); wp3Wav (table, 8, 3, 5);
        pr.withLock ([&] { prv::makeBuiltin (pr.song.instruments[2], prv::kHelixKey); pr.song.instruments[2].name = "METAL REESE"; prv::setBuiltinText (pr.song.instruments[2], prv::kHelixTableA, "path:" + table.getFullPathName().toStdString()); prv::setBuiltinText (pr.song.instruments[2], prv::kHelixTableB, "path:/Volumes/OLD DRIVE/Metal Vox.wav"); });
        pr.history.markChanged();
        ed.openStorage (Tab::Archive); waitUntil ([&] { return pc.looked && pc.assets.size() == 2; }, 30000); settle();
        fits (b, "ARCHIVE"); snapTo (ed, out, "wp3_3_archive" + sz);
        wp3Click (b, "CHECK FIRST"); waitUntil ([&] { return pc.looked; }, 20000); settle();
        check (pc.page.tab() == Tab::Check && pc.missingAssets() == 1 && b.count ("FIND IT...") == 1 && b.allText().contains ("Metal Vox"), "CHECK FIRST" + at + ": the wavetable that can't be found is named, with FIND IT...");
        fits (b, "CHECK FIRST"); snapTo (ed, out, "wp3_5_check_first" + sz);
        pc.askCollect(); waitUntil ([&] { return pc.looked; }, 20000); settle(); pump (30);
        fits (pc.sheet.shown(), "COLLECT ALL & SAVE"); snapTo (ed, out, "wp3_2_collect" + sz);
        pc.choices.mixdown = true;
        pc.sheet.mainKey(); settle();
        waitUntil ([&] { ed.projects.tick(); return ! pc.collecting() || pc.collectStep() >= 2; }, 30000);
        const bool shown = pc.sheet.title().startsWith ("COLLECTING");
        if (shown) { fits (pc.sheet.shown(), "its progress"); snapTo (ed, out, "wp3_4_collecting" + sz); }
        waitUntil ([&] { ed.projects.tick(); return ! pc.collecting(); }, 120000); settle();
        check (shown && pc.lastResult.ok && ! pc.lastResult.complete() && pc.sheet.title() == "SAVED, BUT NOT COMPLETE" && pc.sheet.shown().allText().contains ("Metal Vox"),
               "with a wavetable missing" + at + ": the archive is made and called SAVED, BUT NOT COMPLETE, naming it (" + pc.lastResult.why + ")");
        fits (pc.sheet.shown(), "the end, not complete"); snapTo (ed, out, "wp3_4_not_complete" + sz);
        pc.sheet.escape(); settle();
        // ESC goes back to the page it was opened from
        ed.setView (V::Mixer); ed.openStorage (Tab::Locations); settle();
        pc.page.keyPressed (juce::KeyPress (juce::KeyPress::escapeKey)); settle();
        check (pr.editorState.view == V::Mixer && ! pc.page.isVisible(), "ESC" + at + ": back to the page it was opened from");
        // NOTES: the strips and COMPARE
        ed.setView (V::Pattern); pc.showNotes(); settle();
        auto& np = ed.getNotes();
        const auto file = pc.current().notesFilePath();
        np.textBox().setText ("Break: Amen, ghosts at 20%\nBass: check the sub in mono\n", true); settle(); wp3Save (ed, pc.current().songFile());
        waitUntil ([&] { pc.tick(); return pc.notesState() == prv::notes::State::InStep; }, 5000);
        fits (np.linkBoard(), "NOTES, in step"); snapTo (ed, out, "wp3_7_notes_in_step" + sz);
        file.replaceWithText ("Break: Amen, ghosts at 20%\nBass: check the sub in mono\nPhone: longer intro\n");
        waitUntil ([&] { pc.tick(); return pc.notesState() == prv::notes::State::TakeTheirs; }, 5000);
        fits (np.linkBoard(), "NOTES, changed outside"); snapTo (ed, out, "wp3_7_notes_changed_outside" + sz);
        np.textBox().setText ("Break: Amen, ghosts at 30%\nBass: check the sub in mono\n", true);
        waitUntil ([&] { pc.tick(); return pc.notesState() == prv::notes::State::Ask; }, 5000);
        wp3Click (np.linkBoard(), "COMPARE...");
        check (np.comparing() && np.linkBoard().find ("JOIN THEM") != nullptr, "NOTES" + at + ": changed in both places - COMPARE... shows the two side by side");
        fits (np.linkBoard(), "NOTES, compared"); snapTo (ed, out, "wp3_8_notes_compare" + sz);
        wp3Click (np.linkBoard(), "JOIN THEM");
        const juce::String joined = juce::String::fromUTF8 (pr.song.notes.c_str());
        check (joined.contains ("ghosts at 30%") && joined.contains ("Phone: longer intro"), "JOIN THEM" + at + ": both changes are in the notes");
        np.close();
        // the menu has them
        juce::StringArray names; { const auto menu = ed.buildAppMenu(); for (juce::PopupMenu::MenuItemIterator it (menu); it.next();) names.add (it.getItem().text); }
        check (names.contains ("Collect All & Save...") && names.contains ("Open Project Archive...") && names.contains ("Project Folder...") && names.contains ("File Locations..."), "the menu has PROJECT FOLDER, COLLECT ALL & SAVE, OPEN PROJECT ARCHIVE and STORAGE LOCATIONS" + at);
        // a random fill's preview
        ed.setView (V::Pattern); ed.refreshAll(); settle();
        { auto& st = pr.editorState; st.editMode = true; st.block = 0; st.line = 0; st.track = 0;
          pr.withLock ([&] { auto& bl = pr.song.blocks[0]; for (int l = 0; l < 32; ++l) { bl.at (l, 0).cmd = 0; bl.at (l, 0).param = 0; } bl.at (0, 0).cmd = 0xC; bl.at (0, 0).param = 0x10; bl.at (30, 0).cmd = 0xC; bl.at (30, 0).param = 0x40; });
          ed.pattern.selectRange (0, 31, 0, 0, 0, 1);
          const bool up = ed.pattern.previewFill (prv::ui::PatternEditor::FillKind::Random, 0, true); settle();
          fits (ed.pattern.fillBoard(), "the fill's preview"); snapTo (ed, out, "wp3_9_random_fill_preview" + sz);
          check (up && ed.pattern.fillBoard().find ("ROLL AGAIN (R)") != nullptr, "RANDOM" + at + ": a preview with APPLY, ROLL AGAIN and CANCEL");
          ed.pattern.cancelFill(); }
        // Cmd+K by shortcut
        ed.showPalette(); ed.palette.setQuery ("CMD S"); settle(); snapTo (ed, out, "wp3_10_command_by_shortcut" + sz); ed.palette.close();
    }

    // ---------------------------------------------------------------- the whole way: a project made, saved, moved, damaged, archived, opened again
    static void wp3Journeys (const juce::File& out)
    {
        juce::ignoreUnused (out);
        using N = prv::notes::State;
        line ("PW-WP3: PROJECTS, NOTES AND ARCHIVES, THE WHOLE WAY");
        Wp3Room room;
        Rig r (22, 1440, 940);
        auto& ed = *r.ed; auto& pr = *r.proc; auto& pc = ed.projects; auto& song = pr.song; auto& np = ed.getNotes();
        prv_test::addTestPlugins (pr.pluginHost, { { "PRV FX A", false, 480, 220, false }, { "PRV SYNTH A", true, 560, 200, false } });
        auto state = [&] (N s) { return waitUntil ([&] { pc.tick(); return pc.notesState() == s; }, 6000); };
        auto notesNow = [&] { return juce::String::fromUTF8 (song.notes.c_str()); };
        auto type = [&] (const juce::String& t) { if (! np.isOpen()) pc.showNotes(); np.textBox().setText (t, true); settle(); };
        auto saveIt = [&] { ed.saveSong(); ed.finishSaving(); settle(); };
        // a song with HELIX's own wavetables from two folders under ONE name, automation, a bank's route, notes
        const auto t1 = room.at ("drive A/Growl.wav"), t2 = room.at ("drive B/Growl.wav");
        wp3Wav (t1, 16, 1, 7); wp3Wav (t2, 16, 2, 11);
        pr.withLock ([&]
        {
            prv::makeBuiltin (song.instruments[2], prv::kHelixKey); song.instruments[2].name = "GROWL"; song.instruments[2].volume = 50;
            prv::setBuiltinText (song.instruments[2], prv::kHelixTableA, "path:" + t1.getFullPathName().toStdString()); prv::setBuiltinText (song.instruments[2], prv::kHelixTableB, "path:" + t2.getFullPathName().toStdString());
            for (int b = 0; b < 3; ++b) for (int l = 0; l < 64; l += 16) song.blocks[(size_t) b].at (l, 2) = prv::Cell { 30, 3, 0, 0 };
            prv::AutoLane ln; ln.target = prv::trackSlot (0, 0); ln.param = 0; ln.name = "TRACK 1 FILTER: CUTOFF"; ln.points = { { 0.0f, 0.2f }, { 60.0f, 0.9f } }; song.blocks[0].lanes.push_back (ln);
            prv::initFxSlot (song.mixer.slot (prv::trackSlot (0, 0)), prv::FxType::Filter);
        });
        pr.updateMixerEffects(); ed.refreshAll(); pump (50);
        const auto plain = room.at ("work/dark roller.prv"); plain.getParentDirectory().createDirectory();
        wp3Save (ed, plain);
        const auto plainSha = wp3Songs (plain); const auto t1Sha = prv::sha256Of (t1);
        check (plainSha.isNotEmpty() && ! pc.isProject() && ed.knownFileSha == plainSha, "an ordinary song saves as before: no project, nothing beside it (" + juce::String (plain.getParentDirectory().getNumberOfChildFiles (juce::File::findFilesAndDirectories)) + " file in its folder)");

        // MAKE IT A PROJECT
        pc.makeProjectIn (room.at ("Songs")); waitUntil ([&] { return pc.isProject(); }, 30000); settle();
        const auto pf = pc.current().folder;
        const bool copyOk = wp3Songs (pc.current().songFile()) == plainSha && wp3Songs (plain) == plainSha;
        const auto tables = pf.getChildFile ("Assets/Wavetables").findChildFiles (juce::File::findFiles, false, "*.wav");
        check (pc.isProject() && copyOk && tables.size() == 2 && pr.editorState.currentFile == pc.current().songFile().getFullPathName() && ! pr.history.isDirty(),
               "MAKE THIS SONG A PROJECT: the song is copied byte for byte, the first file is as it was, two different wavetables called Growl.wav are both in it (" + (tables.isEmpty() ? juce::String ("none") : tables[0].getFileName() + " / " + (tables.size() > 1 ? tables[1].getFileName() : juce::String ("-"))) + ")");

        // the notes: written with a save; changed outside; both; stale; emptied; gone; can't be read
        const auto nf = pc.current().notesFilePath();
        type ("one\ntwo\n"); const bool willWrite = state (N::WriteOurs) || pc.notesState() == N::Create; saveIt();
        const bool written = prv::notes::norm (nf.loadFileAsString()) == "one\ntwo" && state (N::InStep);
        nf.replaceWithText ("one\ntwo\nfrom the phone\n");
        const bool theirs = state (N::TakeTheirs); const bool untouched = prv::notes::norm (notesNow()) == "one\ntwo";
        wp3Click (np.linkBoard(), "SHOW THE NEW NOTES");
        const bool taken = notesNow().contains ("from the phone") && pc.notesState() == N::InStep && pr.history.isDirty();
        pr.history.undo(); settle(); const bool undone = ! notesNow().contains ("from the phone"); pr.history.redo(); settle();
        saveIt();
        check (willWrite && written && theirs && untouched && taken && undone, "SONG NOTES.MD: written by SAVE " + juce::String (written ? "yes" : "NO") + "; an edit outside is said, not taken by itself " + (theirs && untouched ? "yes" : "NO") + "; SHOW THE NEW NOTES takes it, UNDO gives the others back " + (taken && undone ? "yes" : "NO"));
        type ("one\nTWO here\nfrom the phone\n"); nf.replaceWithText ("one\ntwo\nfrom the phone\nand more\n");
        const bool ask = state (N::Ask); saveIt();
        const bool leftAlone = nf.loadFileAsString().contains ("and more") && notesNow().contains ("TWO here") && state (N::Ask);
        const bool noted = ed.statusText.contains ("NOTES");
        check (ask && leftAlone && noted, "changed in both places: SAVE keeps yours in the song, leaves the file alone and says so " + juce::String (leftAlone ? "yes" : "NO") + " (" + ed.statusText.substring (0, 160) + ")");
        // closed and opened again without answering: still asked, neither taken
        const auto songFile = pc.current().songFile();
        ed.loadSongFrom (songFile); settle();
        const bool stillAsks = pc.isProject() && pc.notesState() == N::Ask && notesNow().contains ("TWO here");
        pc.showNotes(); wp3Click (np.linkBoard(), "COMPARE..."); wp3Click (np.linkBoard(), "JOIN THEM"); saveIt();
        const auto joined = nf.loadFileAsString();
        const int kept = pf.getChildFile ("Versions").getNumberOfChildFiles (juce::File::findFiles, "*.md") + pf.getChildFile ("Versions").getNumberOfChildFiles (juce::File::findFiles, "*.txt");
        check (stillAsks && joined.contains ("TWO here") && joined.contains ("and more") && kept >= 2 && state (N::InStep), "opened again unanswered it still asks; JOIN THEM then SAVE: both edits in the file, both earlier copies in Versions (" + juce::String (kept) + ")");
        nf.replaceWithText ("one\ntwo\n"); const bool stale = state (N::Stale); saveIt(); const bool staleKept = prv::notes::norm (nf.loadFileAsString()) == "one\ntwo";
        nf.replaceWithText (joined); state (N::InStep);
        nf.replaceWithText (""); const bool emptied = state (N::Emptied) && notesNow().isNotEmpty();
        nf.replaceWithText (joined); state (N::InStep);
        nf.deleteFile(); const bool gone = state (N::Gone); saveIt(); const bool notMade = ! nf.exists();
        wp3Click (np.linkBoard(), "MAKE IT AGAIN"); ed.finishSaving(); settle(); const bool again = nf.existsAsFile() && state (N::InStep);
        juce::MemoryBlock junk; for (int i = 0; i < 64; ++i) { const char c = (char) (i % 3 == 0 ? 0 : 0xC3); junk.append (&c, 1); }
        nf.replaceWithData (junk.getData(), junk.getSize()); const bool wait = state (N::Wait); saveIt(); juce::MemoryBlock now; nf.loadFileAsData (now); const bool waitKept = now == junk;
        nf.replaceWithText (joined); state (N::InStep);
        check (stale && staleKept && emptied && gone && notMade && again && wait && waitKept, "an earlier version (syncing): not taken, not written over " + juce::String (stale && staleKept ? "yes" : "NO") + "; emptied: asked " + (emptied ? "yes" : "NO") + "; deleted: said, made again only when asked " + (gone && notMade && again ? "yes" : "NO") + "; damaged: left alone " + (wait && waitKept ? "yes" : "NO"));
        // a cloud service's second copy
        pf.getChildFile ("Song Notes (conflicted copy 2026-12-25).md").replaceWithText (joined + "on the laptop\n");
        const bool other = waitUntil ([&] { pc.tick(); return np.shownLink().text.startsWith ("THERE IS ANOTHER COPY"); }, 6000);
        wp3Click (np.linkBoard(), "COMPARE..."); wp3Click (np.linkBoard(), "JOIN THEM"); saveIt();
        check (other && nf.loadFileAsString().contains ("on the laptop") && pf.getChildFile ("Song Notes (conflicted copy 2026-12-25).md").existsAsFile(), "a conflicted copy beside it: found, joined, and the copy itself left where it is");
        // notes at the limit, in bytes
        type (juce::String::repeatedString (juce::String::repeatedString (juce::String::fromUTF8 ("\xc3\xa9"), 49) + "\n", 300)); const int held = (int) notesNow().getNumBytesAsUTF8(); const bool bytes = held <= 20000 && held >= 19998 && notesNow().length() > 10000;
        saveIt(); { auto h = std::make_unique<prv::Song>(); juce::String e; juce::StringArray n; prv::loadSongFile (songFile, *h, e, n); check (bytes && h->notes == song.notes, "NEW-076: 15,000 accented letters typed: held at the 20,000 bytes a song keeps, and every one of them is in the saved song"); }
        type (joined); saveIt();

        // the song changed by something else: saved without a question (PW.15, NEW-112), and that version kept aside, said in the status line
        auto changeOutside = [&] { auto h = std::make_unique<prv::Song> (song); h->tempo = 150; juce::String e; prv::saveSongFile (*h, songFile, e); };
        const auto when = songFile.getLastModificationTime();
        changeOutside(); songFile.setLastModificationTime (when);   // (its date says nothing)
        const auto theirsSha = wp3Songs (songFile);
        pr.withLock ([&] { song.tempo = 175; }); pr.history.markChanged();
        ed.saveSong(); ed.finishSaving(); settle();
        const bool unasked = ! ed.choice.isShowing() && ! pc.sheet.isVisible() && ed.statusText.contains ("THAT VERSION IS KEPT");
        juce::Array<juce::File> copies; for (const auto& f : PaulaEditor::keptAsideFolder().findChildFiles (juce::File::findFiles, false, "*.prv")) if (wp3Songs (f) == theirsSha) copies.add (f);
        const bool both = copies.size() == 1 && pf.findChildFiles (juce::File::findFiles, false, "*.prv").size() == 1 && wp3Songs (songFile) != theirsSha && ! pr.history.isDirty() && pc.isProject();
        check (unasked && both, "the song changed by something else (even with the same date): saved with no question " + juce::String (unasked ? "yes" : "NO") + "; that version kept aside, nothing added beside the song " + (both ? "yes" : "NO")); for (const auto& f : copies) f.deleteFile();
        // touched but the same: no question
        songFile.setLastModificationTime (juce::Time::getCurrentTime() + juce::RelativeTime::hours (1)); pr.history.markChanged(); saveIt();
        check (! ed.choice.isShowing() && ! pr.history.isDirty(), "a new date on the same contents asks nothing");

        // the last five saves
        for (int i = 0; i < 7; ++i) { pr.withLock ([&] { song.tempo = 160 + i; }); pr.history.markChanged(); saveIt(); }
        const auto five = prv::keptSaves (pf.getChildFile ("Versions"), songFile.getFileNameWithoutExtension());
        check (five.size() == 5 && wp3Songs (five[0]) == wp3Songs (songFile), "Versions keeps the last 5 saves (" + juce::String (five.size()) + "), the newest the same as the song");
        pc.projectOptions (false, false); saveIt(); check (prv::keptSaves (pf.getChildFile ("Versions"), songFile.getFileNameWithoutExtension()).size() == 5, "switched off: the ones there stay, none is added or removed"); pc.projectOptions (true, false);

        // its drive gone: nothing saved anywhere else
        pf.moveFileTo (room.at ("gone")); pr.history.markChanged();
        ed.saveSong(); settle();
        const bool asked = pc.sheet.isVisible() && pc.sheet.title().contains ("ISN'T THERE") && pr.history.isDirty() && ! pf.exists();
        room.at ("gone").moveFileTo (pf); pc.sheet.mainKey(); ed.finishSaving(); settle();
        check (asked && ! pc.sheet.isVisible() && ! pr.history.isDirty(), "the folder isn't there: SAVE says so, makes nothing and saves nowhere else " + juce::String (asked ? "yes" : "NO") + "; TRY AGAIN once it is back saves there");

        // moved as a whole, the original wavetables gone: it plays the same
        ed.finishSaving(); pump (50);
        auto tablesIn = [&] { for (int k = 0; k < 3; ++k) { wp3Play (pr, 5); if (auto* h = dynamic_cast<prv::HelixSynth*> (pr.player.synths().at (2))) h->waitTables(); } };
        // (compared as renders: a render starts from nothing, live playback carries tails and free-running phases over)
        int renders = 0; auto heard = [&] { const auto f = room.at ("heard " + juce::String (renders++) + ".wav"); ed.renderTo (f, false); juce::MemoryBlock m; f.loadFileAsData (m); return prv::sha256Of (m.getData(), m.getSize()) + (m.getSize() < 100000 ? "SHORT" : ""); };
        wp3Play (pr, 40); if (pr.renderOptions().heardBlock <= 0) check (false, "(the sound card's buffer isn't known)");   // (PW.14: a render takes the sound card's buffer - known, and the same, for every one compared here)
        const auto before = heard(); const bool steady = heard() == before;
        const auto moved = room.at ("another disk/Dark Roller moved"); moved.getParentDirectory().createDirectory(); pf.moveFileTo (moved);
        const auto dA = t1.getParentDirectory(), dB = t2.getParentDirectory(); dA.moveFileTo (room.at ("hidden A")); dB.moveFileTo (room.at ("hidden B"));
        wp3Wav (t1, 16, 5, 13);   // (and another file under the old name in the old place: never taken for it)
        const bool openedMoved = ed.loadSongFrom (moved.getChildFile (songFile.getFileName())); settle(); tablesIn();
        const auto after = heard();
        const bool same = steady && before == after && ! after.endsWith ("SHORT");
        check (openedMoved && pc.isProject() && pc.missingAssets() == 0 && same, "the project moved, its original wavetables gone and a different file under the old name: it plays the same, sample for sample " + juce::String (same ? "yes" : "NO") + " (rendered twice before: the same " + juce::String (steady ? "yes" : "NO") + ")");
        {   // (planted control: the other file, played, is heard as different)
            prv::setAssetMap ({}); for (int i = 0; i < 1; ++i) pr.reloadInstrumentPlugin (2);
            ed.loadSongFrom (plain); settle(); const auto told = ed.statusText; tablesIn();
            check (heard() != before && told.contains ("NOT FOUND"), "planted: the first song, whose wavetables are gone or replaced, is heard as different and says what it can't find"); }
        ed.loadSongFrom (moved.getChildFile (songFile.getFileName())); settle();

        // SAVE AS elsewhere: an ordinary song; the project as it was
        const auto pj = moved.getChildFile ("Project.json").loadFileAsString(); const auto was = wp3Songs (moved.getChildFile (songFile.getFileName()));
        wp3Save (ed, room.at ("work/another name.prv"));
        check (! pc.isProject() && moved.getChildFile ("Project.json").loadFileAsString() == pj && wp3Songs (moved.getChildFile (songFile.getFileName())) == was, "SAVE AS somewhere else: an ordinary song from then on, the project untouched");
        ed.loadSongFrom (moved.getChildFile (songFile.getFileName())); settle();

        // a wavetable lost: found again by contents; another file only if you say so
        { const auto as = moved.getChildFile ("Assets/Wavetables").findChildFiles (juce::File::findFiles, false, "*.wav");
          std::vector<std::pair<juce::File, juce::MemoryBlock>> held; for (const auto& f : as) { juce::MemoryBlock m; f.loadFileAsData (m); held.push_back ({ f, m }); f.deleteFile(); }
          t1.deleteFile();
          ed.loadSongFrom (moved.getChildFile (songFile.getFileName())); settle();
          const bool two = pc.missingAssets() == 2 && ed.statusText.contains ("NOT FOUND: GROWL.WAV");
          ed.openStorage (prv::ui::StoragePage::Tab::Check); waitUntil ([&] { return pc.looked; }, 20000);
          const auto wrong = room.at ("wrong/Growl.wav"); wp3Wav (wrong, 16, 9, 10);
          const auto need = pc.assets[0].need;
          pc.testPicker = [&] (juce::File& f) { f = wrong; };
          pc.findAsset (need); waitUntil ([&] { return pc.sheet.isVisible(); }, 10000); const bool confirm = pc.sheet.title() == "USE THIS FILE INSTEAD?" && pc.chosenAssets.empty();
          pc.sheet.escape(); settle(); const bool no = pc.chosenAssets.empty();
          const auto right = need.path() == t1 ? room.at ("hidden A/Growl.wav") : room.at ("hidden B/Growl.wav");
          pc.testPicker = [&] (juce::File& f) { f = right; };
          pc.findAsset (need); waitUntil ([&] { return ! pc.chosenAssets.empty(); }, 10000); const bool silent = ! pc.sheet.isVisible() && pc.missingAssets() == 1;
          pc.testPicker = nullptr;
          check (two && confirm && no && silent, "lost wavetables are named when it opens " + juce::String (two ? "yes" : "NO") + "; another file with the same name is asked about and not used on ESC " + (confirm && no ? "yes" : "NO") + "; the very same file (its SHA-256) is taken without a question " + (silent ? "yes" : "NO"));
          for (auto& [f, m] : held) f.replaceWithData (m.getData(), m.getSize());
          ed.setView (PaulaProcessor::EditorState::View::Pattern);
          ed.loadSongFrom (moved.getChildFile (songFile.getFileName())); settle(); }

        // COLLECT ALL & SAVE while changing the song; opened somewhere else
        pc.choices = {}; pc.choices.stems = true;
        const int busyTempo = song.tempo;
        pc.archiveName = "Dark Roller"; pc.collect();
        const bool started = pc.collecting(); pr.withLock ([&] { song.tempo = 90; }); pr.history.markChanged();   // (a change meanwhile isn't in it)
        waitUntil ([&] { pc.tick(); return ! pc.collecting(); }, 240000); settle(); pc.sheet.escape();
        const auto res = pc.lastResult;
        check (started && res.ok && res.complete() && res.intact && res.audioWhole && res.audio.contains ("MIXDOWN") && res.audio.contains ("STEMS"), "COLLECT ALL & SAVE with a mixdown and stems: made, read back, complete (" + juce::String (res.files) + " files, " + juce::File::descriptionOfSizeInBytes (res.bytes) + "; " + res.audio + ") " + res.why);
        pr.history.markSaved();
        const auto archiveSha = prv::sha256Of (res.file);
        pc.openArchiveFile (res.file); waitUntil ([&] { pc.tick(); return pc.sheet.title() == "OPENED FROM AN ARCHIVE"; }, 120000); settle();
        const auto newFolder = pc.current().folder;
        snapTo (ed, out, "wp3_opened_from_an_archive_1440x940.png");
        tablesIn();
        const auto fromArchive = heard();
        check (pc.isProject() && newFolder.isAChildOf (room.at ("Songs")) && song.tempo == busyTempo && ! song.blocks[0].lanes.empty() && song.blocks[0].lanes[0].name == "TRACK 1 FILTER: CUTOFF" && pc.missingAssets() == 0 && prv::sha256Of (res.file) == archiveSha,
               "opened from the archive into its own new folder: the song as it was when it was collected (tempo " + juce::String (song.tempo) + ", not the 90 set meanwhile), its automation there, nothing missing, the archive unchanged");
        check (fromArchive == before, "... and it plays the same, sample for sample");
        pc.sheet.escape(); settle();
        // STOP: nothing left
        pc.choices.stems = true; pc.archiveName = "Stopped"; pc.collect(); waitUntil ([&] { pc.tick(); return ! pc.collecting() || pc.collectStep() >= 2; }, 60000); pc.stopCollect();
        waitUntil ([&] { pc.tick(); return ! pc.collecting(); }, 60000); settle();
        check (pc.lastResult.stopped && ! room.at ("Archives/Stopped.zip").exists() && prv::archiveFolderCheck (room.at ("Archives")).isEmpty() && prv::prefs().getValue ("archiveBeingMade").isEmpty(), "STOP while it records: no archive, no part file (" + ed.statusText + ")");
        // a damaged archive: refused, nothing unpacked
        { const auto bad = room.at ("Archives/bad.zip"); juce::MemoryBlock m; res.file.loadFileAsData (m); for (size_t i = m.getSize() / 3; i < m.getSize() / 3 + 40; ++i) m[i] = (char) ~m[i]; bad.replaceWithData (m.getData(), m.getSize());
          const int folders = room.at ("Songs").getNumberOfChildFiles (juce::File::findDirectories);
          pr.history.markSaved(); pc.openArchiveFile (bad); waitUntil ([&] { pc.tick(); return pc.sheet.title() == "THE ARCHIVE COULDN'T BE OPENED"; }, 60000); settle();
          check (pc.sheet.title() == "THE ARCHIVE COULDN'T BE OPENED" && room.at ("Songs").getNumberOfChildFiles (juce::File::findDirectories) == folders && song.tempo == busyTempo, "a damaged archive: refused, nothing unpacked, the open song still here (" + ed.statusText + ")"); pc.sheet.escape(); settle(); }
        // unsaved changes: asked before the other song is opened
        { pr.withLock ([&] { song.tempo = 123; }); pr.history.markChanged(); pc.openArchiveFile (res.file); waitUntil ([&] { pc.tick(); return pc.sheet.title() == "THE ARCHIVE IS UNPACKED"; }, 60000); settle(); const bool a = song.tempo == 123; pc.sheet.mainKey(); settle(); check (a && song.tempo == 123, "with unsaved changes, opening an archive asks before it leaves the song"); }
        // recovery: the crash's autosave is of a project's song: its project, wavetables and notes come with it, and a newer notes file isn't lost
        { pr.history.markSaved(); ed.loadSongFrom (moved.getChildFile (songFile.getFileName())); settle();
          const auto f = moved.getChildFile (songFile.getFileName()), mn = moved.getChildFile ("Song Notes.md");
          auto h = std::make_unique<prv::Song> (song); h->notes = "typed before the crash"; const auto as = room.at ("autosave.prv"); juce::String e; prv::saveSongFile (*h, as, e);
          mn.replaceWithText ("typed on the phone since\n");
          ed.loadSongFrom (as, f); settle();
          check (pc.isProject() && pc.missingAssets() == 0 && notesNow() == "typed before the crash" && pc.notesState() == N::Ask && mn.loadFileAsString().startsWith ("typed on the phone"), "a recovered autosave of a project's song: its project and wavetables are found, and notes changed on both sides are asked about"); }
        // LOAD as the menus do it (read off the window's thread); given up on; the preview offered after a save; BACKUPS; an archive a crash left
        { pr.history.markSaved(); ed.openSong (plain); const bool later = pr.editorState.currentFile != plain.getFullPathName();
          const bool came = waitUntil ([&] { return pr.editorState.currentFile == plain.getFullPathName(); }, 20000); settle();
          ed.openSong (moved.getChildFile (songFile.getFileName())); ++ed.openToken; waitUntil ([] { return false; }, 900); settle();
          check (later && came && pr.editorState.currentFile == plain.getFullPathName() && ! pc.sheet.isVisible(), "LOAD reads the song in the background and puts it in when it is ready; one that is given up on never replaces the song that is open"); }
        { ed.loadSongFrom (moved.getChildFile (songFile.getFileName())); settle(); pc.projectOptions (true, true); const auto bk = room.at ("backups"); bk.createDirectory(); juce::String w; prv::storage::set (prv::storage::Place::Backups, bk, w);
          pr.history.markChanged(); saveIt(); const bool offered = pc.sheet.title() == "MAKE THE LATEST PREVIEW?"; pc.sheet.mainKey(); settle(); const auto wav = moved.getChildFile ("Latest Preview.wav");
          waitUntil ([&] { pc.tick(); return ed.statusText.startsWith ("LATEST PREVIEW") || ed.statusText.startsWith ("NO PREVIEW"); }, 60000);
          const bool made = wav.getSize() > 100000 && moved.findChildFiles (juce::File::findFiles, false, "*.part.wav").isEmpty();
          const auto b = prv::keptSaves (bk.getChildFile (songFile.getFileNameWithoutExtension()), songFile.getFileNameWithoutExtension());
          check (offered && made && b.size() == 1 && wp3Songs (b[0]) == wp3Songs (moved.getChildFile (songFile.getFileName())), "after a save: LATEST PREVIEW.WAV is offered and made " + juce::String (offered && made ? "yes" : "NO") + "; BACKUPS, once set, gets a checked copy (" + juce::String (b.size()) + ")"); pc.projectOptions (true, false); }
        { const auto left = room.at ("Archives/.Crashed.zip.part"); left.replaceWithText ("half"); prv::prefs().setValue ("archiveBeingMade", left.getFullPathName()); pc.startUp();
          const bool said = waitUntil ([&] { return pc.sheet.title() == "AN ARCHIVE WASN'T FINISHED"; }, 5000) && left.exists(); pc.sheet.mainKey(); settle(); pc.lastPresets = 0;
          check (said && ! left.exists() && res.file.existsAsFile(), "an archive a crash left unfinished: said at the next start, removed only on REMOVE IT"); }
    }

    // ---------------------------------------------------------------- item 21 F1: Cmd+K shows and finds the shortcuts
    static void wp3Keys()
    {
        line ("PW-WP3 item 21 F1: SHORTCUTS IN CMD+K");
        using CP = prv::ui::CommandPalette; using V = PaulaProcessor::EditorState::View;
        Rig r (22, 1440, 940); RealWindow w (r);
        auto& ed = *r.ed; auto& pr = *r.proc; auto& st = pr.editorState;
       #if JUCE_MAC
        const juce::String C = "CMD";
       #else
        const juce::String C = "CTRL";
       #endif
        ed.showPalette();
        auto top = [&] (const juce::String& q) { ed.palette.setQuery (q); const auto* m = ed.palette.match (0); return m != nullptr ? m->name : juce::String ("(nothing)"); };
        const std::pair<const char*, const char*> asks[] = { { "cmd s", "SAVE" }, { "CMD+SHIFT+S", "SAVE AS..." }, { "shift cmd s", "SAVE AS..." }, { "ctrl+k", nullptr }, { "f4", "HOLD KEYS: ON / OFF (NOTES STAY ON)" }, { "shift f2", "FILL: LATCH ON / OFF" }, { "cmd alt down", "LOOP: MOVE IT DOWN BY ITS LENGTH" },
                                                             { "cmd+2", "PAGE: MIXER" }, { "command 0", "ARRANGER (SONG CLIPS OVER THE PATTERN) ON / OFF" }, { "space", "PLAY / STOP THE BLOCK" }, { "option cmd a", "AUTOMATION FOR THE LAST CONTROL MOVED..." }, { "cmd shift f", "FILL... (THE NOTE EVERY n LINES; FADE, ALTERNATE, RANDOM VALUES)" }, { "save as", "SAVE AS..." }, { "home", "HOME" } };
        juce::StringArray bad;
        for (auto& [q, n] : asks) if (n != nullptr && juce::String (n) != "HOME") { const auto got = top (q); if (got != n) bad.add (juce::String (q) + " -> " + got); }
        check (bad.isEmpty(), "typing a shortcut finds its action first, in any order and by either name (\"cmd s\", \"shift cmd s\", \"f4\", \"option cmd a\")" + (bad.isEmpty() ? juce::String() : ": " + bad.joinIntoString ("; ")));
        ed.palette.setQuery ({});
        std::map<juce::String, int> byKey, byName; int withKey = 0;
        for (int i = 0; i < ed.palette.numMatches(); ++i) { const auto& m = *ed.palette.match (i); ++byName[m.name]; if (m.keys.isNotEmpty()) { ++byKey[m.keys]; ++withKey; } }
        juce::StringArray twice; for (auto& [k, n] : byKey) if (n > 1) twice.add (k); for (auto& [k, n] : byName) if (n > 1) twice.add (k);
        for (const char* gone : { "SAVE AS", "MIXER", "HOME", "NEW", "ARRANGER" }) if (byName.count (gone)) twice.add (juce::String (gone) + " (beside its own line)");
        check (withKey >= 50 && twice.isEmpty(), juce::String (withKey) + " actions show their shortcut; no shortcut or action is listed twice" + (twice.isEmpty() ? juce::String() : ": " + twice.joinIntoString (", ")));
        ed.palette.close(); settle();
        // each line does what its key does: from the same start, the key pressed and the line picked leave the window in the same state
        // (while it plays FOLLOW moves the cursor at the screen's next tick: the line is compared only when stopped)
        auto finger = [&] { juce::String s; s << (int) st.view << "/" << (int) st.editMode << (int) st.loopOn << (int) st.follow << (int) st.showLane << (int) ed.fillLatched << (int) pr.player.isPlaying() << (int) pr.player.getMode() << (int) pr.player.isHoldKeys() << "/" << (pr.player.isPlaying() ? -1 : st.line) << "." << st.track << "/" << st.loopFrom << "-" << st.loopTo << "/" << (int) ed.choice.isShowing() << ed.choice.getTitle() << "/" << pr.history.undoCount() << "/" << prv::sha256Of (prv::writeSong (pr.song).getData(), prv::writeSong (pr.song).getSize()).substring (0, 12) << "/" << ed.statusText; return s; };
        const auto savedMenu = prv::ui::menuHook(); juce::String menuTitle; prv::ui::menuHook() = [&] (const juce::String& t, const juce::StringArray&, std::function<void (int)>) { menuTitle = t; };
        auto start = [&]
        {
            if (ed.choice.isShowing()) ed.choice.choose (-1);
            pr.withLock ([&] { pr.player.stop(); pr.player.setHoldKeys (false); });
            pr.replaceSong (std::move (*song())); st.editMode = false; st.loopOn = false; st.follow = true; st.showLane = false; ed.fillLatched = false; st.block = 0; st.line = 4; st.track = 0; st.column = 0; st.loopFrom = 0; st.loopTo = 7; st.loopBlock = 0; st.instrument = 0; menuTitle = {};
            st.focus = PaulaProcessor::FocusSection::Page; ed.setView (V::Pattern); ed.pattern.clearSelection(); ed.refreshAll(); ed.setStatus ("-"); settle();
        };
        int same = 0; juce::StringArray differ;
        const int c = juce::ModifierKeys::commandModifier, sh = juce::ModifierKeys::shiftModifier, al = juce::ModifierKeys::altModifier; using K = juce::KeyPress;
        const std::pair<const char*, K> tryThem[] = { { "PAGE: MIXER", K ('2', c, 0) }, { "PAGE: MODULATION", K ('2', c | sh, 0) }, { "PAGE: CHORDS", K ('3', c, 0) }, { "PAGE: TABLE (THE INSTRUMENT'S)", K ('9', c, 0) }, { "PAGE: HELP", K (K::F1Key) }, { "PAGE: BREAK LAB", K ('6', c, 0) }, { "PAGE: LIVE MODE", K ('7', c, 0) }, { "FOLLOW PLAYBACK ON / OFF", K ('f', c, 0) }, { "LOOP ON / OFF", K ('l', c, 0) },
            { "ARRANGER (SONG CLIPS OVER THE PATTERN) ON / OFF", K ('0', c, 0) }, { "FILL: LATCH ON / OFF", K (K::F2Key, sh, 0) }, { "HOLD KEYS: ON / OFF (NOTES STAY ON)", K (K::F4Key) }, { "PLAY / STOP THE BLOCK", K (K::spaceKey) }, { "PLAY / STOP THE SONG", K (K::spaceKey, sh, 0) }, { "PLAY AND RECORD THE BLOCK", K (K::returnKey) }, { "EDIT MODE ON / OFF", K (K::escapeKey) },
            { "TRANSPOSE UP A SEMITONE", K (K::upKey, c, 0) }, { "TRANSPOSE DOWN AN OCTAVE", K (K::downKey, c | sh, 0) }, { "HIGHLIGHT THE WHOLE BLOCK", K ('a', c, 0) }, { "CUT THE WHOLE BLOCK", K ('x', c | sh, 0) }, { "LOOP: START AT THE CURSOR", K ('[', c, 0) }, { "LOOP: MOVE IT DOWN BY ITS LENGTH", K (K::downKey, c | al, 0) }, { "LOOP: DOUBLE ITS LENGTH", K (K::rightKey, c | al, 0) },
            { "CLONE IN PLACE (THE SEQUENCE POSITION GETS ITS OWN COPY)", K ('d', c | sh, 0) }, { "MUTE THE CURSOR'S TRACK", K ('m', c | sh, 0) }, { "SOLO THE SELECTED INSTRUMENT", K ('i', c | sh, 0) }, { "NEW SONG... (IT ASKS FIRST)", K ('n', c, 0) }, { "FILL... (THE NOTE EVERY n LINES; FADE, ALTERNATE, RANDOM VALUES)", K ('f', c | sh, 0) }, { "MUTE / UNMUTE THE HIGHLIGHTED NOTES", K ('u', c | sh, 0) } };
        for (auto& [n, k] : tryThem)
        {
            start(); if (! ed.keyPressed (k)) ed.pattern.keyPressed (k); settle(); const auto a = finger() + menuTitle;
            pr.muteSolo = {}; pr.applyMuteSolo();
            start(); ed.showPalette(); bool found = false;
            for (int i = 0; i < ed.palette.numMatches() && ! found; ++i) if (ed.palette.match (i)->name == n) { found = ed.palette.match (i)->keys == CP::keyText (k); auto f = ed.palette.match (i)->action; ed.palette.close(); ed.setStatus ("-"); f(); break; }
            settle(); const auto b = finger() + menuTitle;
            pr.muteSolo = {}; pr.applyMuteSolo();
            if (found && a == b) ++same; else differ.add (juce::String (n) + (found ? ": " + a + " | " + b : juce::String (": not listed with that key")));
        }
        prv::ui::menuHook() = savedMenu;
        check (differ.isEmpty(), juce::String (same) + " / " + juce::String ((int) std::size (tryThem)) + " lines do exactly what their key does (view, transport, loop, song, status)" + (differ.isEmpty() ? juce::String() : ": " + differ.joinIntoString ("\n        ")));
        check (CP::keyScore (C + "+S", "cmd s") == 3000 && CP::keyScore (C + "+SHIFT+S", "cmd s") < 3000 && CP::keyScore (C + "+S", "cmd d") == 0 && CP::keyScore ("F4", "f2") == 0 && CP::keyScore (C + "+S", "s") == 0, "planted: a different key, or one letter of a name, isn't taken for a shortcut");
    }

    // ---------------------------------------------------------------- item 48: RANDOM BETWEEN TWO VALUES, and every fill's preview
    static void wp3Fill (const juce::File& out)
    {
        line ("PW-WP3 item 48: RANDOM BETWEEN TWO VALUES, PREVIEWED FIRST");
        using FK = prv::ui::PatternEditor::FillKind; using K = juce::KeyPress;
        Rig r (22, 1440, 940); RealWindow w (r);
        auto& ed = *r.ed; auto& pr = *r.proc; auto& st = pr.editorState; auto& pat = ed.pattern; auto& s = pr.song;
        st.editMode = true; st.showFx2 = true; ed.resized();
        auto& b = s.blocks[0];
        auto bytes = [&] { const auto m = prv::writeSong (s); return prv::sha256Of (m.getData(), m.getSize()); };
        auto put = [&] (int l, int t, int cmd, int par) { pr.withLock ([&] { b.at (l, t).cmd = (uint8_t) cmd; b.at (l, t).param = (uint8_t) par; }); };
        pr.withLock ([&] { for (int l = 0; l < 64; ++l) for (int t = 0; t < 4; ++t) { b.at (l, t) = {}; if (l % 2 == 0) b.at (l, t) = { (uint8_t) (30 + t), 1, 0, 0 }; } });
        put (0, 1, 0xC, 0x10); put (30, 1, 0xC, 0x40); put (8, 1, 0x9, 0x20); put (0, 2, 0xC, 0x30); put (30, 2, 0xC, 0x20); put (4, 0, 0xA, 0x02);
        ed.refreshAll(); settle();
        const auto h0 = bytes(); const int u0 = pr.history.undoCount();
        pat.selectRange (0, 31, 1, 0, 2, 1);
        pat.previewFill (FK::Random, 0, true); settle();
        snapTo (ed, out, "wp3_item48_preview_1440x940.png");
        auto shown = [&] { juce::StringArray a; for (int l = 0; l < 32; ++l) for (int t = 0; t < 4; ++t) a.add (pat.fillPreviewAt (l, t)); return a.joinIntoString (","); };
        const auto roll1 = shown(); int n = 0, outside = 0, offNote = 0;
        for (int l = 0; l < 64; ++l) for (int t = 0; t < 4; ++t) if (const auto v = pat.fillPreviewAt (l, t); v.isNotEmpty()) { ++n; const int p = v.substring (1).getHexValue32(); if (v[0] != 'C' || p < (t == 1 ? 0x10 : 0x20) || p > (t == 1 ? 0x40 : 0x30) || t < 1 || t > 2) ++outside; if (b.at (l, t).note == 0) ++offNote; }
        pr.withLock ([&] { pr.player.playSong(); }); r.play (20); settle();
        const bool untouched = bytes() == h0 && pr.history.undoCount() == u0 && pat.fillPreviewAt (8, 1).isEmpty() && pat.fillPreviewAt (8, 2).isNotEmpty();
        pat.keyPressed (K ('r', 0, 'r')); const auto roll2 = shown(); pat.keyPressed (K ('q', 0, 'q')); settle();
        check (n == 14 + 13 && outside == 0 && offNote == 0 && untouched && roll2 != roll1 && bytes() == h0 && pat.fillPreviewing(), "the preview: " + juce::String (n) + " notes on two tracks, each within its own two limits; the line with another command (920) left out; the song unchanged while it shows and plays; R rolls new values; a note key types nothing");
        pr.withLock ([&] { pr.player.stop(); });
        pat.keyPressed (K (K::returnKey)); settle();
        bool as = true; { int i = 0; const auto want = juce::StringArray::fromTokens (roll2, ",", {}); for (int l = 0; l < 32; ++l) for (int t = 0; t < 4; ++t, ++i) if (want[i].isNotEmpty()) as = as && b.at (l, t).cmd == 0xC && juce::String::toHexString ((int) b.at (l, t).param).toUpperCase().paddedLeft ('0', 2) == want[i].substring (1); }
        const auto h1 = bytes();
        const bool kept = b.at (8, 1).cmd == 0x9 && b.at (4, 0).cmd == 0xA && b.at (0, 1).param == 0x10 && b.at (30, 1).param == 0x40 && b.at (3, 1).cmd == 0 && b.at (8, 1).note == 31;
        const bool one = pr.history.undoCount() == u0 + 1; pr.history.undo(); settle(); const bool undone = bytes() == h0; pr.history.redo(); settle();
        check (as && kept && one && undone && bytes() == h1 && ! pat.fillPreviewing(), "ENTER writes exactly what was shown, as one undo step; undo and redo give the same bytes; other tracks, commands, notes and the two limits are kept");
        wp3Play (pr, 40); check (bytes() == h1, "once applied they are ordinary, fixed values: playing changes nothing");
        pr.history.undo(); settle();
        pat.selectRange (0, 31, 1, 0, 1, 1); pat.previewFill (FK::Random, 0, false); pat.keyPressed (K (K::escapeKey)); settle();
        const bool esc = ! pat.fillPreviewing() && bytes() == h0 && st.editMode;
        pat.previewFill (FK::Fade, 0, true); const bool fade = pat.fillPreviewing() && pat.fillBoard().find ("ROLL AGAIN (R)") == nullptr && bytes() == h0; put (2, 3, 0x8, 0x10); pr.history.markChanged(); const int late = pat.applyFill(); settle();
        check (esc && fade && late == 0 && ! pat.fillPreviewing(), "ESC leaves everything as it was; FADE and ALTERNATE are previewed too; a preview the song has moved on from is dropped, never written");
        // refused, and never an invalid value
        auto refuse = [&] (int c1, int p1, int c2, int p2) { pr.withLock ([&] { for (int l = 0; l < 32; ++l) { b.at (l, 3).cmd = 0; b.at (l, 3).param = 0; } }); put (0, 3, c1, p1); put (30, 3, c2, p2); pat.selectRange (0, 31, 3, 0, 3, 1); const bool up = pat.previewFill (FK::Random, 0, true); pat.cancelFill(); return ! up; };
        const int X = prv::cmdLetter ('X');
        const bool no = refuse (0xC, 0x10, 0x8, 0x40) && refuse (0xB, 1, 0xB, 9) && refuse (0xD, 0, 0xD, 9) && refuse (0xE, 0x61, 0xE, 0x64) && refuse (0xE, 0x91, 0xE, 0xD3) && refuse (prv::kCmdCond, 0x12, prv::kCmdCond, 0x44) && refuse (prv::kCmdBank, 1, prv::kCmdBank, 9) && refuse (0xF, 6, 0xF, 0x90) && refuse (X, 0x05, X, 0x25) && refuse (0xC, 0x20, 0xC, 0x20) && refuse (0xC, 0x20, 0xC, 0x50);
        int illegal = 0, pairs = 0; std::string why;
        for (const auto& ci : prv::commandList()) for (int a = 0; a < 256; a += 5) for (int z = 0; z < 256; z += 7)
        {
            const auto v = prv::valuesBetween (ci.cmd, (uint8_t) a, (uint8_t) z, false, why);
            if (v.empty()) continue;
            ++pairs;
            for (auto x : v) { const int hi = x >> 4, lo = x & 15; if ((ci.cmd == 0xC && x > 0x40) || (ci.cmd == 0xA && hi != 0 && lo != 0) || (ci.cmd == 0xF && x == 0) || (ci.cmd == 0xE && hi != a >> 4) || (ci.cmd == prv::cmdLetter ('Z') && (x < 1 || x > 15)) || (ci.cmd == 0x0 && x == 0)) ++illegal; }
            if (std::find (v.begin(), v.end(), (uint8_t) a) == v.end() || std::find (v.begin(), v.end(), (uint8_t) z) == v.end()) ++illegal;
        }
        check (no && illegal == 0 && pairs > 1000, "refused with a reason: two different commands, jumps and loops, conditions, named tables, a speed with a tempo, a value out of range; " + juce::String (pairs) + " pairs of limits over every command give no value the command can't take");
        // the menu's line opens the preview; both limits themselves can come up
        { const auto v = prv::valuesBetween (0xC, 0x10, 0x13, false, why); check (v.size() == 4 && v.front() == 0x10 && v.back() == 0x13, "both limits can come up themselves (C10-C13: 4 values)"); }
    }

    // ---------------------------------------------------------------- R05: playing a busy project while storage works (a study of this machine: its
    // times are reported, never judged; what is judged is that the sound goes on and the audio never waits for a file)
    static void wp3Audio (const juce::File& out)
    {
        juce::ignoreUnused (out);
        line ("PW-WP3 R05: A BUSY PROJECT PLAYING WHILE ARCHIVES, SAVES, HASHES AND SLOW STORAGE GO ON (measurements of this machine)");
        Wp3Room room;
        Rig r (22, 1440, 940);
        auto& ed = *r.ed; auto& pr = *r.proc; auto& pc = ed.projects; auto& song = pr.song;
        prv_test::addTestPlugins (pr.pluginHost, { { "PRV FX A", false, 480, 220, false }, { "PRV SYNTH A", true, 560, 200, false } });
        { auto h = std::make_unique<prv::Song>(); juce::String e; juce::StringArray n;
          const bool ok = prv::loadSongFile (juce::File (__FILE__).getParentDirectory().getParentDirectory().getSiblingFile ("Tests").getChildFile ("data/pw5_banks.prv"), *h, e, n); check (ok, "the PW.5 banks fixture (instruments, synths, groups, sends, automation, modulation banks) is the song " + e);
          const auto t1 = room.at ("a/Big One.wav"), t2 = room.at ("b/Big One.wav"); wp3Wav (t1, 256, 1, 7); wp3Wav (t2, 256, 2, 9);
          for (int i : { 20, 22 }) { prv::makeBuiltin (h->instruments[(size_t) i], prv::kHelixKey); h->instruments[(size_t) i].name = "HELIX"; prv::setBuiltinText (h->instruments[(size_t) i], prv::kHelixTableA, "path:" + t1.getFullPathName().toStdString()); prv::setBuiltinText (h->instruments[(size_t) i], prv::kHelixTableB, "path:" + t2.getFullPathName().toStdString()); }
          // (a hundred MB of samples: saving, hashing and archiving have real work)
          for (int i = 30; i < 34; ++i) { auto& in = h->instruments[(size_t) i]; in.name = "LONG"; in.data.resize (12000000); uint32_t q = (uint32_t) i; for (auto& v : in.data) { q = q * 1664525u + 1013904223u; v = (int16_t) (q >> 18); } in.volume = 10; }
          for (auto& b : h->blocks) for (int l = 0; l < b.lines; l += 8) { if (h->numTracks > 2) b.at (l, h->numTracks - 1) = { 30, 21, 0, 0 }; if (h->numTracks > 3) b.at (l, h->numTracks - 2) = { 42, 23, 0, 0 }; }
          pr.replaceSong (std::move (*h)); }
        juce::String key; for (const auto& d : pr.pluginHost.effects()) if (d.name == "PRV FX A") key = juce::String (prv::PluginHost::keyFor (d));
        if (key.isNotEmpty()) pr.withLock ([&] { auto& sl = song.mixer.slot (prv::masterSlot (2)); prv::initFxSlot (sl, prv::FxType::Plugin); sl.pluginKey = key.toStdString(); sl.pluginName = "PRV FX A"; });
        pr.updateMixerEffects(); ed.refreshAll(); pump (300);
        wp3Save (ed, room.at ("busy.prv")); pc.makeProjectIn (room.at ("Songs")); waitUntil ([&] { return pc.isProject(); }, 60000); settle();
        // the audio thread: 480 frames every 10 ms, by a clock, as a device would ask
        std::atomic<bool> stop { false }; std::atomic<int> phase { 0 }; std::vector<float> took[8]; std::atomic<int> silent { 0 };
        for (auto& t : took) t.reserve (60000);
        pr.withLock ([&] { pr.player.playSong(); });
        std::thread audio ([&]
        {
            juce::Thread::setCurrentThreadName ("AUDIO");
           #if JUCE_LINUX
            struct sched_param sp { 50 }; pthread_setschedparam (pthread_self(), SCHED_FIFO, &sp);
           #endif
            juce::AudioBuffer<float> b (2, 480); juce::MidiBuffer m; auto next = std::chrono::steady_clock::now();
            while (! stop.load())
            {
                b.clear(); const auto t0 = std::chrono::steady_clock::now(); pr.processBlock (b, m);
                const float ms = std::chrono::duration<float, std::milli> (std::chrono::steady_clock::now() - t0).count();
                auto& v = took[phase.load()]; if (v.size() < v.capacity()) v.push_back (ms);
                if (b.getMagnitude (0, 480) == 0.0f) silent.fetch_add (1);
                next += std::chrono::milliseconds (10); std::this_thread::sleep_until (next);
            }
        });
        const char* names[8] = { "playing alone", "COLLECT ALL & SAVE (mixdown + stems)", "stopping one half way", "three saves of the project", "hashing 500 MB", "slow storage (each write 400 ms late)", "a failed save (disk full)", "playing alone again" };
        waitUntil ([] { return false; }, 6000);
        phase = 1; pc.choices = {}; pc.choices.stems = true; pc.archiveName = "Busy"; pc.collect(); waitUntil ([&] { pc.tick(); return ! pc.collecting(); }, 400000); settle(); pc.sheet.escape();
        const bool made = pc.lastResult.complete() && pc.lastResult.audioWhole; const auto why = pc.lastResult.why + " " + pc.lastResult.audio;
        phase = 2; pc.archiveName = "Stopped"; pc.collect(); waitUntil ([&] { pc.tick(); return pc.collectStep() >= 2 || ! pc.collecting(); }, 60000); waitUntil ([] { return false; }, 1000); pc.stopCollect(); waitUntil ([&] { pc.tick(); return ! pc.collecting(); }, 60000); settle(); pc.sheet.escape(); const bool stopped = pc.lastResult.stopped;
        auto save = [&] { pr.history.markChanged(); ed.saveSong(); waitUntil ([&] { return ! ed.isSaving(); }, 120000); settle(); return ed.lastSaveOk; };
        phase = 3; bool saved = true; for (int i = 0; i < 3; ++i) saved = save() && saved;
        phase = 4; { juce::MemoryBlock big (50 << 20); std::atomic<bool> done { false }; prv::letGo ([&] { for (int i = 0; i < 10; ++i) prv::sha256Of (big.getData(), big.getSize()); done = true; }); waitUntil ([&] { return done.load(); }, 60000); }
        phase = 5; prv::filesafe::faultHook() = [] (const juce::String&, const juce::File&) { juce::Thread::sleep (400); return false; }; saved = save() && saved;
        phase = 6; prv::filesafe::faultHook() = {}; prv::saveFaultHook() = [] (prv::SaveStep s) { return s == prv::SaveStep::WriteTemp; }; const bool failed = ! save(); prv::saveFaultHook() = {};
        phase = 7; waitUntil ([] { return false; }, 6000);
        stop = true; audio.join();
        const bool playing = pr.player.isPlaying(); pr.withLock ([&] { pr.player.stop(); });
        for (int p = 0; p < 8; ++p)
        {
            auto v = took[p]; if (v.empty()) continue; std::sort (v.begin(), v.end());
            int late = 0; for (float x : v) late += x > 10.0f; double sum = 0; for (float x : v) sum += x;
            line (juce::String ("        ") + juce::String (names[p]).paddedRight (' ', 40) + juce::String ((int) v.size()).paddedLeft (' ', 6) + " blocks, mean " + juce::String (sum / (double) v.size(), 2) + " ms, 99.9% " + juce::String (v[(size_t) ((double) (v.size() - 1) * 0.999)], 2) + ", longest " + juce::String (v.back(), 2) + ", over 10 ms: " + juce::String (late));
        }
        check (made && stopped && saved && failed && playing && silent.load() < 100, "all the work was done or refused as it should be while the song played on (" + why + "; silent blocks " + juce::String (silent.load()) + ")");
    }
