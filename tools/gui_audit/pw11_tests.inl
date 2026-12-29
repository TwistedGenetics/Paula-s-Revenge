    // PW.11 - NEW-102, NEW-103: a song from before opens and is saved as before; its owner corrects it, undoes it; only a corrected song that has such notes needs PW.11
    static void pw11NoteTiming (const juce::File&)
    {
        using namespace prv; line ("PW.11: LATE, EARLY AND DELAYED NOTES"); juce::StringArray bad;
        Rig r (22, 1440, 940); auto& ed = *r.ed; auto& pr = *r.proc; auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("prv_notetiming"); dir.deleteRecursively(); dir.createDirectory();
        auto open = [] (const juce::MemoryBlock& m, Song& s) { juce::String e; return readSong (m.getData(), m.getSize(), s, e) ? juce::String() : e; };
        auto put = [] (Song& s, int l, int c, int p, int c2, int p2) { auto& x = s.blocks[0].at (l, 3); x.note = 37; x.instr = 1; x.cmd = (uint8_t) c; x.param = (uint8_t) p; x.cmd2 = (uint8_t) c2; x.param2 = (uint8_t) p2; };
        const int M = cmdLetter ('M'); auto plain = std::make_unique<Song> (pr.song); for (int l = 0; l < 8; ++l) plain->blocks[0].at (l, 3) = Cell {}; if (plain->usesNoteTiming()) bad.add ("the test song has such notes already"); const auto levelPlain = songLevel (*plain); const auto plainFile = writeSong (*plain);
        plain->noteTimingLegacy = true; if (writeSong (*plain) != plainFile) bad.add ("a song without such notes is saved differently"); plain->noteTimingLegacy = false;
        for (int kind = 0; kind < 2; ++kind)
        {
            const juce::String k = kind == 0 ? "late then early: " : "delayed with Cxx: "; auto s = std::make_unique<Song> (*plain); if (kind == 0) { put (*s, 1, M, 0x20, 0, 0); put (*s, 2, M, 0xA0, 0, 0); } else put (*s, 1, 0xE, 0xD2, 0xC, 0x20);
            s->noteTimingLegacy = true; const auto before = writeSong (*s); if (songLevel (*s) != levelPlain) bad.add (k + "a song on the old timing needs a newer app");   // (as an earlier build wrote it: no NTIM)
            auto a = std::make_unique<Song>(); if (const auto e = open (before, *a); e.isNotEmpty() || ! a->noteTimingLegacy) bad.add (k + "doesn't open on the old timing " + e); if (writeSong (*a) != before) bad.add (k + "opened and saved, it differs");
            a->noteTimingLegacy = false; const auto now = writeSong (*a); if (now == before || songLevel (*a) != kSongLevelPw11) bad.add (k + "corrected, it isn't marked"); auto b = std::make_unique<Song>(); if (const auto e = open (now, *b); e.isNotEmpty() || b->noteTimingLegacy) bad.add (k + "corrected, it doesn't come back so " + e); if (writeSong (*b) != now) bad.add (k + "corrected, opened and saved, it differs");
            // the menu's way, UNDO, the file kept
            const auto f = dir.getChildFile (juce::String (kind) + ".prv"); f.replaceWithData (before.getData(), before.getSize()); pr.withLock ([&] { pr.song = *a; pr.song.noteTimingLegacy = true; }); ed.refreshAll();
            ed.chooseNoteTiming(); settle(); if (! ed.getChoice().isVisible()) bad.add (k + "it isn't asked"); else ed.getChoice().choose (0); settle(); if (pr.song.noteTimingLegacy) bad.add (k + "CORRECT does nothing"); pr.history.undo(); if (! pr.song.noteTimingLegacy) bad.add (k + "UNDO"); pr.history.redo(); if (pr.song.noteTimingLegacy) bad.add (k + "REDO");
            ed.startSaving (f, PaulaEditor::Changed::Ignore); ed.waitForSave(); ed.finishPendingSave(); const auto kept = dir.findChildFiles (juce::File::findFiles, false, juce::String (kind) + " (before*"); juce::MemoryBlock was; if (kept.size() == 1) kept[0].loadFileAsData (was); if (was != before) bad.add (k + "the file from before isn't kept: " + ed.statusText);
        }
        pr.withLock ([&] { pr.song.reset(); }); ed.refreshAll(); if (pr.song.noteTimingLegacy) bad.add ("a new song starts on the old timing");
        dir.deleteRecursively();
        check (bad.isEmpty(), "a song from before plays, opens and is saved as before; corrected by its owner it is marked, needs PW.11, keeps the older file, and UNDO takes it back; a new song is right from the start" + (bad.isEmpty() ? juce::String() : " - WRONG: " + bad.joinIntoString ("; ")));
    }
