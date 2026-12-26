    // (PW.7) the owner's PW.6 studio faults, as a hand meets them; then the approved POLAR look
    static void pw7Faults (const juce::File& out)
    {
        using K = juce::KeyPress; using V = PaulaProcessor::EditorState::View; using F = PaulaProcessor::FocusSection;
        line ("PW.7: THE OWNER'S STUDIO FAULTS (A2, A8, D3, A9), POLAR 1440 x 940, a real window");
        {   // A2: from every place the keyboard could have been, every place in BLOCK: the arrows step the block, and nothing else changes
            const char* from[] = { "the pattern", "SEQUENCE", "INSTRUMENTS", "ARRANGER", "the menu", "a folded BLOCK's title" };
            int tried = 0; juce::StringArray wrong;
            for (int playing = 0; playing < 2; ++playing)
                for (int f = 0; f < 6; ++f)
                {
                    Rig r (22, 1440, 940);
                    auto& ed = *r.ed; auto& st = r.proc->editorState; auto& pr = *r.proc;
                    RealWindow w (r);
                    ed.setView (V::Pattern); if (f == 3 && ! ed.laneOn()) ed.setLane (true);
                    st.block = 1; st.line = 6; st.seqPos = 1; st.follow = playing == 1; ed.refreshAll(); pump (4);
                    if (playing) { ed.playSongBtn.triggerClick(); pump (8); }
                    const auto notes = prv::writeSong (pr.song);
                    std::vector<juce::Point<float>> spots { { 0.02f, 0.5f }, { 0.3f, 0.06f }, { 0.5f, 0.985f }, { 0.985f, 0.5f } };
                    for (size_t s = 0; s < spots.size(); ++s)
                    {
                        if (f == 0) w.click (w.at (ed.pattern, 0.4f, 0.5f));
                        if (f == 1) w.click (w.at (ed.sequence, 0.5f, 0.35f));
                        if (f == 2) w.click (w.at (ed.instruments.listComponent(), 0.4f, 0.3f));
                        if (f == 3) w.click (w.at (ed.lane, 0.5f, 0.5f));
                        if (f == 4) { ed.showSidebarMenu(); pump (3); if (ed.getChoice().isVisible()) ed.getChoice().choose (-1); pump (3); }
                        if (f == 5) { ed.foldPanel (2, true); pump (3); w.click (w.at (ed.blockFold)); settle(); }
                        if (f != 5 || s > 0) w.click (w.at (ed.blockPanel, spots[s].x, spots[s].y));
                        settle(); r.play (1); ed.timerCallback();
                        st.block = 1; ed.refreshAll(); pump (2);
                        const auto seqWas = pr.song.sequence; const int l0 = st.line, playPos = pr.player.uiSeqPos.load();
                        juce::ignoreUnused (playPos);
                        juce::String went;
                        for (int code : { K::downKey, K::downKey, K::upKey, K::upKey, K::upKey, K::upKey }) { w.key (code); ed.timerCallback(); pump (1); went << st.block << " "; }
                        const int last = (int) pr.song.blocks.size() - 1;
                        juce::String want; int b = 1; for (int d : { 1, 1, -1, -1, -1, -1 }) { b = juce::jlimit (0, last, b + d); want << b << " "; }
                        const bool ok = went == want && st.focus == F::Block && st.sidebarFold == 0 && pr.song.sequence == seqWas && (playing == 1) == pr.player.isPlaying() && (playing == 0 ? st.line <= l0 : true);
                        ++tried; if (! ok) wrong.add (juce::String (playing ? "playing" : "stopped") + ", from " + from[f] + ", spot " + juce::String ((int) s) + ": " + went + "(wanted " + want + "), keyboard " + juce::String ((int) st.focus));
                    }
                    if (! prv::writeSong (pr.song).matches (notes.getData(), notes.getSize())) wrong.add (juce::String ("the song changed, from ") + from[f]);
                    ed.stopBtn.triggerClick(); pump (3);
                }
            check (tried == 48 && wrong.isEmpty(), "PW6-A2: Up / Down step the block after a click anywhere in BLOCK - its title and a folded one's too - coming from the pattern, SEQUENCE, INSTRUMENTS, the ARRANGER and a menu, playing and stopped; they stop at the first and last; no note and no song position changes: "
                   + juce::String (tried) + " cases" + (wrong.isEmpty() ? juce::String() : ", WRONG: " + wrong.joinIntoString ("; ")));
        }
        {   // folding is still there: the menu's Side Panels
            Rig r (22, 1440, 940); auto& ed = *r.ed; auto& st = r.proc->editorState;
            bool found = false; juce::PopupMenu m = ed.buildAppMenu();
            for (juce::PopupMenu::MenuItemIterator it (m); it.next();) if (it.getItem().text == "Side Panels" && it.getItem().subMenu != nullptr)
                for (juce::PopupMenu::MenuItemIterator i2 (*it.getItem().subMenu); i2.next();) if (i2.getItem().text == "Fold Block" && i2.getItem().action) { found = true; i2.getItem().action(); }
            check (found && st.sidebarFold == 2 && ! ed.blockPanel.isVisible() && ed.blockFold.isVisible(), "a side section is folded from the menu (DISPLAY & APPEARANCE > Side Panels)");
        }
        {   // A8 / D3 with a plug-in's window: what the Mac is asked, in order; and Esc from wherever the keyboard is
            Rig r (22, 1440, 940); auto& ed = *r.ed; auto& pr = *r.proc; auto& st = pr.editorState;
            prv_test::addTestPlugins (pr.pluginHost, { { "PRV SYNTH A", true, 560, 200, false } });
            RealWindow w (r);
            juce::StringArray calls; prv::pluginWindowTrace() = [&] (const char* t) { calls.add (t); };
            st.instrument = 2; ed.refreshAll(); ed.setView (V::Synth); pump (4); chooseTestInstrument (ed.synthPage, "PRV SYNTH A"); pump (40);
            auto* sy = pr.synthAt (2); auto* inst = sy != nullptr ? &sy->instance() : nullptr; auto* pw = inst != nullptr ? pluginWindowFor (inst) : nullptr;
            check (pw != nullptr && calls.contains ("attach") && calls.contains ("minimise action"), "the plug-in's window is attached to the app's and its minimise is ours: " + calls.joinIntoString (", "));
            if (pw != nullptr)
            {
                ed.setView (V::Pattern); ed.playSongBtn.triggerClick(); pump (6);
                auto* content = pw->getContentComponent(); bool ok = true; juce::String seen;
                for (int k = 0; k < 6; ++k)
                {
                    const auto place = pw->getPosition(); calls.clear();
                    pw->minimiseButtonPressed(); settle(); pump (3);
                    ok = ok && calls == juce::StringArray ("let go") && ! pw->isVisible() && ed.isShowing() && ! ed.getPeer()->isMinimised() && pr.player.isPlaying();
                    calls.clear(); pr.pluginHost.openWindow (*inst, "PRV SYNTH A", nullptr, -1); settle(); pump (3);
                    ok = ok && calls.size() > 0 && calls[0] == "attach" && pw->isVisible() && pluginWindowFor (inst) == pw && pw->getContentComponent() == content && std::abs (pw->getX() - place.x) <= 8 && std::abs (pw->getY() - place.y) <= 32;
                    seen = calls.joinIntoString (", ");
                }
                check (ok, "PW6-A8 (simulated): minimised and brought back six times while the song plays - let go of the app's window before it is hidden, attached again before it is shown; the app's window never minimised; the same editor, the same place (" + seen + ")");
                ed.stopBtn.triggerClick(); ed.setView (V::Synth); pump (4);
                auto& pl = ed.synthPage.pluginParamList(); int bad = 0;
                auto armed = [&] { calls.clear(); pl.learnDial (1); pump (2); const bool a = pl.learning() && pl.dialLearnKey (1).getButtonText() == "CANCEL" && calls.contains ("watch"); calls.clear(); return a; };
                auto off = [&] { return ! pl.learning() && pl.dialParameter (1) == -1 && pl.dialLearnKey (1).getButtonText() == "LEARN" && calls.contains ("unwatch"); };
                bad += ! armed(); w.key (K::escapeKey); bad += ! off();                                          // the page
                bad += ! armed(); ed.setFocusSection (F::Page); ed.grabKeyboardFocus(); w.key (K::escapeKey); bad += ! off();   // the window
                bad += ! armed(); bad += ! pr.pluginHost.onWindowKey (K (K::escapeKey)); bad += ! off();          // the plug-in's window
                bad += pr.pluginHost.onWindowKey (K (K::escapeKey));                                              //   ... which keeps its Esc when nothing is armed
                bad += ! armed(); pl.dialLearnKey (1).onClick(); pump (2); bad += ! off();                           // CANCEL
                check (bad == 0, "PW6-D3: LEARN cancelled by Esc in the page, in the app's window and in the plug-in's window, and by its own CANCEL; nothing learned; an Esc with nothing armed stays the plug-in's" + (bad ? " - " + juce::String (bad) + " WRONG" : juce::String()));
                pw->closeButtonPressed(); settle();
            }
            prv::pluginWindowTrace() = nullptr;
        }
        {   // A9: one track, everything at unity: what each meter reads, and where
            Rig r (22, 1440, 940); auto& pr = *r.proc; auto& mx = pr.player.mixer();
            pr.withLock ([&] { pr.song.mixer = prv::MixerSettings(); });
            auto peaks = [&] (float trackDb, float masterDb, int muteFrom, float monitor)
            {
                pr.player.stop(); r.play (120);
                pr.withLock ([&] { pr.song.mixer.ch[0].volumeDb = trackDb; pr.song.mixer.master.volumeDb = masterDb; });
                for (int t = 0; t < pr.song.numTracks; ++t) if (pr.muteSolo.trackMute[t] != (t >= muteFrom)) r.ed->mixer.toggleMute (t);
                r.ed->applyOptions(); r.ed->setMasterPercent (juce::roundToInt (monitor * 100.0f), false);
                pr.player.playSong (0, 0); r.play (20); 
                // (block by block, both read together: the song has chance commands, so two runs of it are never the same)
                std::vector<float> ts, d;
                for (int k = 0; k < 400; ++k)
                {
                    for (auto& p : mx.trackPeak) p.exchange (0.0f); mx.masterPeakL.exchange (0.0f); mx.masterPeakR.exchange (0.0f); r.play (1);
                    const float t = juce::Decibels::gainToDecibels (mx.trackPeak[0].exchange (0.0f), -90.0f), m = juce::Decibels::gainToDecibels (std::max (mx.masterPeakL.exchange (0.0f), mx.masterPeakR.exchange (0.0f)), -90.0f);
                    if (t > -40.0f) { ts.push_back (t); d.push_back (m - t); }
                }
                if (d.size() < 50) return std::array<float, 2> { -90.0f, 0.0f };
                std::sort (d.begin(), d.end()); return std::array<float, 2> { *std::max_element (ts.begin(), ts.end()), d[d.size() / 2] };
            };
            const auto one = peaks (0, 0, 1, 1.0f), half = peaks (0, -6.0f, 1, 1.0f), quiet = peaks (0, 0, 1, 0.2f), all = peaks (0, 0, prv::kMixTracks, 1.0f);
            auto say = [] (const std::array<float, 2>& v) { return "the track peaks at " + juce::String (v[0], 1) + " dB, the master " + juce::String (v[1], 2) + " dB from it"; };
            line ("        one track alone, all at 0: " + say (one) + "; master fader -6: " + say (half) + "; MONITOR 20 %: " + say (quiet) + "; every track: " + say (all));
            check (one[0] > -30.0f && std::abs (one[1]) < 0.2f, "A9: one track, no effects, no sends, the master's fader at 0: the track's meter and the master's read the same");
            check (std::abs (half[1] + 6.0f) < 0.2f, "A9: the master's fader down 6 dB: its meter 6 dB under the track's (each reads after its own fader)");
            check (std::abs (quiet[1]) < 0.2f, "A9: MONITOR changes neither");
            check (all[1] > 1.0f, "A9: every track in: the master is their sum, not any one of them");
        }
        juce::ignoreUnused (out);
    }
    // the Mac's real windows: the app in full screen, a plug-in's window put away by each way there is
    static void pw7NativeMinimise()
    {
        line ("PW.7 A8, THE REAL WINDOWS: A PLUG-IN'S WINDOW MINIMISED, THE APP ORDINARY AND IN FULL SCREEN");
        if (! prv_native::canMinimise()) { line ("  NOT RUN  only the Mac minimises a plug-in's window through the system (the Mac's runner, and the owner's checklist)"); return; }
        Rig r (22, 1440, 940); auto& ed = *r.ed; auto& pr = *r.proc;
        prv_test::addTestPlugins (pr.pluginHost, { { "PRV SYNTH A", true, 560, 200, false } });
        ed.addToDesktop (juce::ComponentPeer::windowHasTitleBar | juce::ComponentPeer::windowIsResizable); ed.setVisible (true); prv_native::activateApp(); ed.toFront (true); pump (100);
        pr.editorState.instrument = 2; ed.refreshAll(); ed.setView (PaulaProcessor::EditorState::View::Synth); pump (4); chooseTestInstrument (ed.synthPage, "PRV SYNTH A"); pump (60);
        auto* sy = pr.synthAt (2); auto* inst = sy != nullptr ? &sy->instance() : nullptr;
        auto each = [&] (const juce::String& where)
        {
            for (int way = 0; way < 2; ++way)
                for (int again = 0; again < 3; ++again)
                {
                    auto* pw = inst != nullptr ? pluginWindowFor (inst) : nullptr;
                    if (pw == nullptr) { check (false, where + ": the plug-in has its window"); return; }
                    pw->toFront (true); pump (30);
                    const auto s0 = prv_native::appWindow (ed);
                    prv_native::minimise (*pw, way == 1); pump (60); settle();
                    const auto s1 = prv_native::appWindow (ed);
                    const bool gone = ! pw->isVisible() && s1.shown && ! s1.minimised && s1.onActiveSpace && s1.fullScreen == s0.fullScreen;
                    pr.pluginHost.openWindow (*inst, "PRV SYNTH A", nullptr, -1); pump (60); settle();
                    const auto s2 = prv_native::appWindow (ed); const auto ws = prv_native::pluginWindow (*pw, ed);
                    const bool back = pluginWindowFor (inst) == pw && ws.visible && ws.onActiveSpace && ws.inFrontOfApp && s2.shown && ! s2.minimised && s2.fullScreen == s0.fullScreen;
                    check (gone && back, "A8 " + where + (way == 0 ? ", the yellow button" : ", asked by the system (Cmd+M)") + ", time " + juce::String (again + 1) + ": only the plug-in's window goes, and comes back [app: " + s1.said + " / " + s2.said + "; window: visible " + juce::String ((int) ws.visible) + ", space " + juce::String ((int) ws.onActiveSpace) + ", in front " + juce::String ((int) ws.inFrontOfApp) + "]");
                }
        };
        each ("an ordinary window");
        prv_native::setFullScreen (ed, true); for (int n = 0; n < 60 && ! prv_native::isFullScreen (ed); ++n) pump (100);
        if (prv_native::isFullScreen (ed)) { pump (800); each ("full screen"); prv_native::setFullScreen (ed, false); for (int n = 0; n < 60 && prv_native::isFullScreen (ed); ++n) pump (100); }
        else line ("  NOT RUN  full screen: the window could not enter it here");
        if (auto* pw = inst != nullptr ? pluginWindowFor (inst) : nullptr) { pw->closeButtonPressed(); settle(); }
    }
