    // PW.13: the manual in HELP (PF-024), and two pages it found wanting
    static void pw13Help (const juce::File& out)
    {
        using V = PaulaProcessor::EditorState::View; using K = juce::KeyPress; line ("PW.13. THE MANUAL IN HELP");
        Rig r (22, 1440, 940); RealWindow w (r); auto& ed = *r.ed; auto& h = ed.getHelp(); juce::StringArray bad; h.launchPdf = false;
        const auto keep = std::pair { prv::prefs().getDoubleValue ("helpTextSize", 1.0), prv::prefs().getBoolValue ("helpLightPage", true) }; h.setTextSize (1.0f); h.setLightPage (true);
        w.key (K::F1Key); settle(); if (r.proc->editorState.view != V::Help || ! h.isVisible()) bad.add ("F1 doesn't open it");
        // every chapter the owner asked for, the pictures all in the app, nothing named that isn't
        for (const char* n : { "Getting started", "The screen", "Tracker basics", "Keyboard and focus", "Blocks, sequence", "Samples, recording", "Built-in instruments", "Instrument parameters", "AU and VST", "The mixer", "Gain staging", "Modulation", "Automation",
                               "FX commands in practice", "Tables, phrases", "Twisted Drum Lab", "Drum Lab: rolls", "Drum Lab: export", "Internet radio", "Saving", "File locations", "Colour schemes", "Jungle and drum", "Troubleshooting", "FX command reference" })
            if (! h.showChapterNamed (n)) bad.add ("no chapter: " + juce::String (n)); else if (const auto at = h.chapterName (h.currentChapter()); ! at.contains (n)) bad.add (juce::String (n) + " opens " + at);
        if (h.pictureCount() < 50 || ! h.picturesMissing().isEmpty()) bad.add ("pictures: " + juce::String (h.pictureCount()) + ", missing " + h.picturesMissing().joinIntoString (" "));
        // the commands and the shortcuts are this build's own: a new one without the manual made again fails here
        const auto all = h.copyText (-1); int cmds = 0, keys = 0;
        for (const auto& c : prv::commandList()) { juce::String n (c.name); n = n.substring (0, 1) + n.substring (1).toLowerCase(); if (all.contains (n)) ++cmds; else bad.add ("command not in the manual: " + n); }
        for (const auto& k : prv::ui::allShortcuts()) if (all.contains (juce::String (k.what).upToFirstOccurrenceOf ("\"", false, false))) ++keys; else bad.add ("shortcut not in the manual: " + juce::String (k.what));
        for (const char* n : { "track grid", "HERITAGE skin", "MUTATOR skin", "other skins" }) if (all.containsIgnoreCase (n)) bad.add ("it names " + juce::String (n));
        // search by typing, through the real keys; Enter the next; Esc clears, then closes
        h.showChapter (0); for (auto c : juce::String ("sidechain")) w.key ((int) juce::CharacterFunctions::toUpperCase (c), {}, c); settle();
        if (h.search() != "sidechain" || h.matchCount() < 2 || ! h.rowText (h.currentMatchRow()).containsIgnoreCase ("sidechain") || h.listedChapters() >= h.chapterCount()) bad.add ("search: \"" + h.search() + "\" " + juce::String (h.matchCount()));
        { const int m = h.currentMatch(); w.key (K::returnKey); if (h.matchCount() > 1 && h.currentMatch() == m) bad.add ("Enter doesn't go on"); } shotEd (ed, out, "pw13_help_search"); w.key (K::escapeKey); if (h.search().isNotEmpty() || r.proc->editorState.view != V::Help) bad.add ("Esc clears first");
        // the size of its words: the chapter stays where it was; both pages; a small window
        h.showChapter (9); const int rows1 = h.rowCount(); h.setTextSize (1.5f); if (h.rowCount() <= rows1 || h.currentChapter() != 9) bad.add ("A+: " + juce::String (h.currentChapter())); shotEd (ed, out, "pw13_help_large"); h.setTextSize (1.0f); if (h.rowCount() != rows1) bad.add ("A-");
        h.showChapterNamed ("Twisted Drum Lab"); shotEd (ed, out, "pw13_help_light"); h.setLightPage (false); shotEd (ed, out, "pw13_help_scheme"); h.setLightPage (true);
        for (auto d : { std::pair { 1280, 800 }, { 1920, 1080 } }) { ed.setSize (d.first, d.second); settle(); if (! h.showChapterNamed ("FX command reference")) bad.add ("a chapter at " + juce::String (d.first)); shotEd (ed, out, "pw13_help_" + juce::String (d.first)); } ed.setSize (1440, 940); settle();
        { const auto t = juce::Time::getMillisecondCounterHiRes(); h.setTextSize (1.1f); h.setTextSize (1.0f); const double ms = (juce::Time::getMillisecondCounterHiRes() - t) / 2; line ("   the whole of it laid out in " + juce::String (ms, 1) + " ms, " + juce::String (h.rowCount()) + " lines"); }
        // the PDFs, whole; the menu's reference opens the chapter
        for (auto p : { prv::ui::HelpPage::Pdf::Manual, prv::ui::HelpPage::Pdf::Keys, prv::ui::HelpPage::Pdf::Commands }) { const auto f = h.openPdf (p); juce::MemoryBlock b; f.loadFileAsData (b); if (b.getSize() < 20000 || memcmp (b.getData(), "%PDF", 4) != 0) bad.add ("PDF " + f.getFileName()); f.deleteFile(); }
        w.key (K::escapeKey); settle(); if (r.proc->editorState.view == V::Help) bad.add ("Esc doesn't close it");
        { auto m = ed.buildAppMenu(); juce::PopupMenu::MenuItemIterator it (m); bool found = false; while (it.next()) if (it.getItem().text == "FX Command Reference..." && it.getItem().action) { it.getItem().action(); found = true; break; } settle(); if (! found || r.proc->editorState.view != V::Help || ! h.chapterName (h.currentChapter()).contains ("FX command reference")) bad.add ("the menu's FX Command Reference"); }
        h.setTextSize ((float) keep.first); h.setLightPage (keep.second);
        check (bad.isEmpty(), "PW.13 HELP: " + (bad.isEmpty() ? juce::String (h.chapterCount()) + " chapters, " + juce::String (h.pictureCount()) + " pictures, " + juce::String (cmds) + " commands and " + juce::String (keys) + " shortcuts as in this build; search, size, page, PDFs, menu" : bad.joinIntoString ("; ")));

        // PHRASES has the page's whole height; VISUALS the whole window
        bad.clear(); r.proc->editorState.instrument = 0; ed.refreshAll(); ed.goNav (prv::ui::PolarNav::Params); settle(); const bool dock = ed.bankDock.isVisible(); ed.getParams().showPhrases (true); settle();
        for (auto* c : ed.getParams().phraseView().getChildren()) if (c->isVisible() && dynamic_cast<juce::Button*> (c) != nullptr && c->getHeight() < 16) bad.add ("a PHRASES key " + juce::String (c->getHeight()) + " high");
        if (ed.bankDock.isVisible()) bad.add ("the dock is still under PHRASES"); ed.getParams().showPhrases (false); settle(); if (ed.bankDock.isVisible() != dock) bad.add ("the dock doesn't come back");
        ed.openVisuals(); settle(); ed.resized(); for (auto* b : { &ed.homeBtn, &ed.mixerBtn, &ed.modBtn }) if (ed.getIndexOfChildComponent (b) > ed.getIndexOfChildComponent (&ed.visualsPage)) bad.add (b->getButtonText() + " is over VISUALS"); shotEd (ed, out, "pw13_visuals"); ed.setView (V::Pattern); settle(); if (! ed.homeBtn.isShowing()) bad.add ("HOME doesn't come back");
        check (bad.isEmpty(), "PW.13 PHRASES and VISUALS: " + (bad.isEmpty() ? juce::String ("each has its room") : bad.joinIntoString ("; ")));
    }
