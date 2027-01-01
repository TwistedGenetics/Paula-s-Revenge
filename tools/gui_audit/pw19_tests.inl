    // (after RC1, 1 Jan 2027) one instrument's own ANTI-CLICK on PARAMS: placed, its list, UNDO, another instrument's untouched, the song's and the machine shown, only where there is something to cut
    static void pw19Clicks (const juce::File& out)
    {
        line ("PW.19. One instrument's own ANTI-CLICK on PARAMS");
        for (const auto& d : { std::array<int, 2> { 1440, 940 }, { 1180, 743 }, { 1040, 681 } })
        {
            Rig r (22, d[0], d[1]); auto& ed = *r.ed; auto& pp = ed.params; auto& pr = *r.proc; juce::StringArray bad; using namespace prv; using M = PaulaOptions::Model;
            pr.withLock ([&] { pr.player.options.model = M::Clean; }); pr.editorState.instrument = 0; ed.refreshAll(); ed.instruments.openParams(); ed.resized(); settle(); pp.tick();
            auto& b = pp.antiClickBtn; const auto at = b.getBounds(); auto& song = pr.song; const auto was = writeSong (song);
            if (! b.isVisible() || at.isEmpty() || ! pp.getLocalBounds().contains (at) || ! pp.moduleArea (0).contains (at.toFloat())) bad.add ("not in AMPLITUDE ENVELOPE");
            for (auto* c : pp.soundControls()) if (c != &b && c->isVisible() && c != (juce::Component*) &pp.utility && c->getBounds().intersects (at)) bad.add ("over another control");
            if (b.getButtonText() != "ANTI-CLICK: SONG (OFF)") bad.add ("starts as " + b.getButtonText()); if (at.getHeight() < pp.monoBtn.getHeight() - 1) bad.add ("smaller than the keys beside it");
            shotEd (ed, out, "pw19_params_" + juce::String (d[0]) + "x" + juce::String (d[1]));
            const char* text[] = { "ANTI-CLICK: SONG (OFF)", "ANTI-CLICK: OFF", "ANTI-CLICK: 1 MS", "ANTI-CLICK: 2 MS" };
            for (int c : { 1, 2, 0, 3 }) { pp.setAntiClick (c); if (song.instruments[0].antiClick != c || song.instruments[1].antiClick != 0 || b.getButtonText() != text[c]) bad.add ("choice " + juce::String (c)); }
            pr.history.undo(); ed.refreshAll(); pp.refresh();   // (quick changes of one page are one step)
             if (song.instruments[0].antiClick != 0 || writeSong (song) != was) bad.add ("UNDO"); pr.history.redo(); if (song.instruments[0].antiClick != 3) bad.add ("REDO"); pp.setAntiClick (0);
            b.triggerClick(); settle(); if (! ed.choice.isVisible()) bad.add ("no list"); shotEd (ed, out, "pw19_list_" + juce::String (d[0]) + "x" + juce::String (d[1])); ed.choice.setVisible (false);
            ed.setPlayChoices (2, song.gritShut); pp.tick(); if (b.getButtonText() != "ANTI-CLICK: SONG (2 MS)" || b.getAlpha() < 0.99f) bad.add ("the song's isn't shown: " + b.getButtonText());
            pr.withLock ([&] { pr.player.options.model = M::A1200; }); pp.tick(); if (b.getAlpha() > 0.7f) bad.add ("not quiet on a machine it does nothing on");
            pr.withLock ([&] { makeDrumLab (song.instruments[40]); }); pr.editorState.instrument = 40; pp.refresh(); pp.resized(); if (! b.isVisible() || b.getBounds().isEmpty()) bad.add ("a DRUM LAB has none");
            pr.withLock ([&] { song.instruments[41] = Instrument {}; song.instruments[41].plugin = true; song.instruments[41].pluginKey = "builtin:SUB"; }); pr.editorState.instrument = 41; pp.refresh(); pp.resized(); if (b.isVisible()) bad.add ("a synth has one");
            check (bad.isEmpty(), "one instrument's ANTI-CLICK, " + juce::String (d[0]) + " x " + juce::String (d[1]) + (bad.isEmpty() ? juce::String() : " - WRONG: " + bad.joinIntoString ("; ")));
        }
    }
