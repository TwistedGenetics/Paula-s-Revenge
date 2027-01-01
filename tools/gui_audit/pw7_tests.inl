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
                    if (playing) { ed.playSongBtn.triggerClick(); settle(); pump (8); }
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
                    ed.stopBtn.triggerClick(); settle(); pump (3);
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
                ed.setView (V::Pattern); ed.playSongBtn.triggerClick(); settle(); pump (6);
                auto* content = pw->getContentComponent(); bool ok = true; juce::String seen, wrong;
                // X's window manager may report its own frame (1 x 20 screen pixels here, NEW-050) once more after a window is shown: on Linux the limits are
                // in screen pixels, as they were meant - at the Mac display's half scale those 20 pixels read as 40. On the Mac nothing changes
               #if JUCE_LINUX
                const float px = w.scale;
               #else
                const float px = 1.0f;
               #endif
                auto need = [&] (bool good, int k, const juce::String& what) { if (! good) { ok = false; wrong << " [" << (k + 1) << ": " << what << "]"; } };
                for (int k = 0; k < 6; ++k)
                {
                    const auto place = pw->getPosition(); calls.clear();
                    pw->minimiseButtonPressed(); settle(); pump (3);
                    need (calls == juce::StringArray ("let go"), k, "away: " + calls.joinIntoString (", ")); need (! pw->isVisible(), k, "still shown"); need (ed.isShowing(), k, "the app not showing"); need (! ed.getPeer()->isMinimised(), k, "the app minimised"); need (pr.player.isPlaying(), k, "stopped playing");
                    calls.clear(); pr.pluginHost.openWindow (*inst, "PRV SYNTH A", nullptr, -1); settle(); pump (3);
                    need (calls.size() > 0 && calls[0] == "attach", k, "back: " + calls.joinIntoString (", ")); need (pw->isVisible(), k, "not shown"); need (pluginWindowFor (inst) == pw && pw->getContentComponent() == content, k, "another window or editor");
                    need (std::abs (pw->getX() - place.x) * px <= 8.0f && std::abs (pw->getY() - place.y) * px <= 32.0f, k, "from " + place.toString() + " to " + pw->getPosition().toString());
                    seen = calls.joinIntoString (", ");
                }
                check (ok, "PW6-A8 (simulated): minimised and brought back six times while the song plays - let go of the app's window before it is hidden, attached again before it is shown; the app's window never minimised; the same editor, the same place (" + seen + ")" + (ok ? juce::String() : " - WRONG:" + wrong));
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
                    prv_native::minimise (*pw, way == 1); pump (60); settle(); waitUntil ([&] { const auto a = prv_native::appWindow (ed); return ! pw->isVisible() && a.shown && a.onActiveSpace; }, 5000.0);   // (NEW-099)
                    const auto s1 = prv_native::appWindow (ed);
                    const bool gone = ! pw->isVisible() && s1.shown && ! s1.minimised && s1.onActiveSpace && s1.fullScreen == s0.fullScreen;
                    pr.pluginHost.openWindow (*inst, "PRV SYNTH A", nullptr, -1); pump (60); settle(); waitUntil ([&] { const auto x = prv_native::pluginWindow (*pw, ed); return x.visible && x.onActiveSpace && x.inFrontOfApp; }, 5000.0);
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
    // the approved mock-up's own song, so the two can be laid side by side: its blocks, sections, instruments, track names, notes, effects and routes
    static std::unique_ptr<prv::Song> pw7Song()
    {
        auto held = std::make_unique<prv::Song>(); auto& s = *held;
        s.name = "DARK BRISTOL ROLLER"; s.tempo = 172; s.speed = 6; s.numTracks = 16;
        auto wave = [] (prv::Instrument& in, int n, double decay, uint32_t seed) { in.data.resize ((size_t) n); uint32_t r = seed; for (int i = 0; i < n; ++i) { r = r * 1664525u + 1013904223u; in.data[(size_t) i] = (int16_t) (std::exp (-(i % (n / 16 + 1)) / decay) * (double) ((int) (r >> 17) - 16384)); } in.volume = 40; };
        const char* ins[] = { "AMEN BREAK", "ACID", "AU/VST SYNTH", "KICK", "SNARE", "HATS", "ATMOS PAD", "RAVE STAB" };
        for (int i = 0; i < 8; ++i) { auto& in = s.instruments[(size_t) i]; if (i == 1) prv::makeBuiltin (in, prv::kAcidKey); else if (i != 2) { wave (in, i == 0 ? 88200 : 11025, i == 0 ? 1600.0 : 700.0, 7u + (uint32_t) i); } in.name = ins[i]; }
        const char* tracks[] = { "AMEN", "BASS", "SUB", "KICK", "SNARE", "HATS", "PAD", "STAB", "BREAK 2", "PERC", "RIDE", "VOCAL", "FX", "ATMOS", "LEAD", "RUMBLE" };
        for (int t = 0; t < 16; ++t) s.trackNames[(size_t) t] = tracks[t];
        const char* names[] = { "INTRO", "BUILD", "DROP", "BREAK", "SECOND DROP", "OUTRO", "BRIDGE", "DROP B", "DROP B", "DROP A" };
        const int seq[] = { 0, 1, 2, 2, 3, 4, 5, 6, 7, 7, 8, 9, 9 };
        s.blocks.assign (10, prv::Block {}); s.sequence.assign (std::begin (seq), std::end (seq));
        const int beats[] = { 4, 8, 16, 8, 8, 2, 16, 8 }; const uint8_t note[] = { 25, 18, 20, 25, 27, 31, 34, 32 }, vol[] = { 40, 38, 40, 40, 38, 24, 32, 30 };
        for (int b = 0; b < 10; ++b)
        {
            auto& bl = s.blocks[(size_t) b]; bl.name = names[b]; bl.lines = 64;
            for (int t = 0; t < 16; ++t) for (int l = 0; l < 64; ++l) if (const int i = t % 8; (l + i * 2) % beats[i] == 0 && (b == 0 || (b + t) % 3 != 0 || t < 2))
            {
                auto& c = bl.at (l, t); c.note = note[i]; c.instr = (uint8_t) (i == 0 ? 1 : i <= 2 ? 2 : i + 1);
                c.cmd = l % 16 == 0 ? 0xC : l % 8 == 0 ? 0xA : 0; c.param = l % 16 == 0 ? 0x40 : l % 8 == 0 ? 2 : 0;
                if (l % 16 == 0 && i == 0) { c.cmd2 = 9; c.param2 = 0; }
                juce::ignoreUnused (vol);
            }
        }
        for (auto [pos, n] : { std::pair<int, const char*> { 0, "INTRO" }, { 1, "BUILD" }, { 2, "DROP" }, { 4, "BREAK" }, { 5, "SECOND DROP" }, { 6, "OUTRO" }, { 7, "BRIDGE" }, { 8, "DROP B" }, { 11, "DROP A" } }) s.sections.push_back ({ pos, n });
        auto& m = s.mixer;
        prv::initFxSlot (m.slot (prv::instrumentSlot (1, 0)), prv::FxType::Morph); prv::initFxSlot (m.slot (prv::instrumentSlot (1, 1)), prv::FxType::DubDelay); prv::initFxSlot (m.slot (prv::instrumentSlot (1, 2)), prv::FxType::Reverb);
        prv::initFxSlot (m.slot (prv::trackSlot (0, 0)), prv::FxType::Compressor); prv::initFxSlot (m.slot (prv::trackSlot (0, 1)), prv::FxType::Morph);
        prv::initFxSlot (m.slot (prv::trackSlot (1, 0)), prv::FxType::Morph); prv::initFxSlot (m.slot (prv::trackSlot (1, 1)), prv::FxType::Drive);
        prv::initFxSlot (m.slot (prv::returnSlot (0, 0)), prv::FxType::Reverb); prv::initFxSlot (m.slot (prv::returnSlot (1, 0)), prv::FxType::Delay);
        prv::initFxSlot (m.slot (prv::masterSlot (0)), prv::FxType::Compressor); prv::initFxSlot (m.slot (prv::groupSlot (0, 0)), prv::FxType::Compressor); prv::initFxSlot (m.slot (prv::groupSlot (1, 0)), prv::FxType::Drive);
        const char* gr[] = { "DRUMS", "BASS", "SYNTHS", "FX" }; for (int g = 0; g < 4; ++g) m.group[g].name = gr[g];
        return held;
    }
    // every state of the approved mock-up in the app itself, whole window, named as tools/polar_reference names the mock-up's own
    // (PW.7) the approved POLAR look: what is new or arranged differently, as a hand uses it (the sizes and colours themselves: PW7's comparisons)
    static void pw7Look (const juce::File&)
    {
        using V = PaulaProcessor::EditorState::View; using N = prv::ui::PolarNav; using K = juce::KeyPress;
        line ("PW.7: THE APPROVED POLAR INTERFACE, AS A HAND USES IT");
        auto fresh = [] (Rig& r) { r.proc->replaceSong (std::move (*pw7Song())); r.proc->updateMixerEffects(); r.proc->editorState.instrument = 1; r.ed->setView (V::Pattern); r.ed->refreshAll(); r.ed->resized(); pump (6); };
        auto tick = [] (Rig& r) { for (int i = 0; i < 4; ++i) r.ed->timerCallback(); pump (3); };
        const char* kept[] = { "mixerWidth", "mixerCompactView", "mixerFadersView" }; for (auto* k : kept) prv::prefs().removeValue (k);
        const bool was = prv::ui::MixerPage::approvedDefaults(); prv::ui::MixerPage::approvedDefaults() = true;
        for (auto d : { std::pair<int, int> { 1280, 800 }, { 1440, 940 }, { 1920, 1080 }, { 2056, 1224 } })
        {
            const juce::String at = " (" + juce::String (d.first) + " x " + juce::String (d.second) + ")";
            Rig r (22, d.first, d.second); auto& ed = *r.ed; auto& mx = ed.getMixer(); fresh (r);
            ed.setView (V::Mixer); mx.showStrips(); tick (r);
            auto shown = [&] { juce::StringArray a; for (int t = 0; t < 16; ++t) if (mx.stripAt (t)->isVisible()) a.add (juce::String (t + 1)); return a; };
            const int want = d.first >= 1800 ? 8 : 4; const auto first = shown();
            const bool compact = mx.compactBtn.getToggleState(); mx.bankNext.triggerClick(); settle(); const auto second = shown();
            mx.widthKey[2].triggerClick(); settle(); const auto all = shown(); mx.widthKey[want == 4 ? 0 : 1].triggerClick(); settle();
            check (first.size() == want && first[0] == "1" && compact && second.size() == want && second[0] == juce::String (want + 1) && all.size() == 16,
                   "PW.7 mixer" + at + ": opens COMPACT with " + juce::String (first.size()) + " tracks (approved " + juce::String (want) + "); > shows " + second.joinIntoString (" ") + "; ALL 16 shows " + juce::String (all.size()));
            for (auto* k : kept) prv::prefs().removeValue (k);
            // the approved dials
            ed.goNav (N::Builtin); tick (r); float least = 1e9f, most = 0; int n = 0;
            const auto& ps = prv::builtinParams (prv::kAcidKey);
            for (int i = 0; i < (int) ps.size(); ++i) if (auto* s = ed.getEnginePage().sliderFor (i); s != nullptr && s->isVisible() && s->getWidth() > 0) { const float w = s->polarDial().dial.getWidth() / prv::ui::modern::live().scale; least = std::min (least, w); most = std::max (most, w); ++n; }
            const float face = d.first >= 1800 ? 100.0f : 84.0f, area = prv::ui::modern::polar::dialArea (face);
            check (n >= 10 && std::abs (most - area) < 1.5f && most - least < 1.5f, "PW.7 dials" + at + ": BL-3's " + juce::String (n) + " all one size, " + juce::String (juce::roundToInt (least)) + " .. " + juce::String (juce::roundToInt (most)) + " with the ring (approved: " + juce::String (area, 0) + ", a " + juce::String (face, 0) + " pixel dial)");
        }
        for (auto d : { std::pair<int, int> { 1024, 700 }, { 1280, 800 }, { 1440, 940 }, { 1920, 1080 }, { 2056, 1224 } })
        {   // NEW-078: every digit of the last command clear of the track's meter, with the panels open
            juce::String bad;
            for (int fx2 = 0; fx2 < 2; ++fx2)
                for (int all = 0; all < 2; ++all)
                {
                    Rig r (22, d.first, d.second); auto& ed = *r.ed; fresh (r); auto& st = r.proc->editorState; st.showFx2 = fx2 == 1; ed.pattern.setAllTracks (all == 1 ? prv::ui::PatternEditor::kAll16Ch : 0); ed.refreshAll(); ed.resized(); pump (4); auto& p = ed.pattern;
                    if (p.noteOnly()) continue;   // (16 tracks in a small window: no command columns)
                    const auto& T = prv::ui::modern::live(); const int last = p.cellGroups() - 1, n = last >= 2 ? 3 : 2; const auto c = p.cellArea (0, last);
                    const float text = (float) n * p.fontPx() * (float) prv::ui::PixelFont::kCellW, right = c.getCentreX() + text * 0.5f, meter = p.trackLeft (0) + p.trackW() - T.s (p.allTracksShown() ? 4.0f : 7.0f);
                    if (right > meter || text > c.getWidth() + 0.5f) bad << " [" << (all ? "16" : "8") << (fx2 ? " FX2" : " FX1") << ": text to " << juce::String (right, 1) << ", meter at " << juce::String (meter, 1) << "]";
                }
            check (bad.isEmpty(), "NEW-078 (" + juce::String (d.first) + " x " + juce::String (d.second) + "): the last command's digits whole and clear of the meter, 8 and 16 tracks, FX1 alone and with FX2" + bad);
        }
        {   // the strip's PRE / POST key: one undo step each way
            Rig r (22, 1440, 940); auto& ed = *r.ed; auto& mx = ed.getMixer(); fresh (r); ed.setView (V::Mixer); mx.showStrips(); tick (r);
            prv::ui::PixButton* key = nullptr; for (auto* c : mx.stripAt (0)->getChildren()) if (auto* b = dynamic_cast<prv::ui::PixButton*> (c); b != nullptr && b->isVisible() && b->getButtonText() == "POST") { key = b; break; }
            const int u0 = r.proc->history.undoCount(); if (key != nullptr) { key->triggerClick(); settle(); tick (r); }
            const bool pre = key != nullptr && r.proc->song.mixer.ch[0].sendPre[0] && key->getButtonText() == "PRE" && r.proc->history.undoCount() == u0 + 1;
            r.proc->history.undo(); tick (r);
            check (pre && ! r.proc->song.mixer.ch[0].sendPre[0], "PW.7 mixer: SEND A's POST key makes it PRE, one undo step, and UNDO puts it back");
        }
        {   // LOAD: the synths as large keys; the search; a press picks, LOAD takes; undo
            Rig r (22, 1440, 940); auto& ed = *r.ed; auto& pr = *r.proc; fresh (r);
            pr.editorState.instrument = 2; ed.refreshAll(); ed.openLoad (4); tick (r); auto& t = ed.synthTiles;
            const bool open = t.isVisible() && ed.loadTabShown() == 4 && t.numTiles() >= 13; const int all = t.numShown();
            t.searchField().setText ("reese"); pump (4); const int found = t.numShown(); t.searchField().setText ({}); pump (2);
            int reese = -1; for (int i = 0; i < t.numTiles(); ++i) if (t.tileKey (i).getButtonText() == "REESE") reese = i;
            if (reese >= 0) { t.tileKey (reese).triggerClick(); settle(); } const bool notYet = reese >= 0 && pr.song.instruments[2].pluginKey != prv::kReeseKey;
            t.loadBtn.triggerClick(); settle(); tick (r);
            const bool loaded = pr.song.instruments[2].pluginKey == prv::kReeseKey; pr.history.undo(); tick (r);
            check (open && all == t.numTiles() && found >= 1 && found < all && notYet && loaded && pr.song.instruments[2].pluginKey != prv::kReeseKey,
                   "PW.7 LOAD, SYNTHS: " + juce::String (all) + " keys, a search finds " + juce::String (found) + "; a press picks " + juce::String (notYet ? "yes" : "NO") + ", LOAD loads " + (loaded ? "yes" : "NO") + ", UNDO");
        }
        {   // LOAD > SAVED INSTRUMENT: the same page as a list; one saved here, found by the search, loaded, undone
            Rig r (22, 1440, 940); auto& ed = *r.ed; auto& pr = *r.proc; fresh (r); auto& t = ed.synthTiles;
            const juce::String name = "PW7 LOOK " + juce::String (juce::Random::getSystemRandom().nextInt (1 << 30)); const auto file = prv::instrumentFolder().getChildFile (name + prv::kInstrumentExt);
            ed.instruments.saveInstrument (1, name); pr.editorState.instrument = 4; ed.refreshAll(); ed.instruments.showLoadInstrument (4); tick (r);
            const bool open = file.existsAsFile() && t.isVisible() && t.asRows && ed.loadTabShown() == 5 && t.numShown() >= 1; t.searchField().setText (name); pump (4); const int found = t.numShown();
            if (found == 1) t.mouseDown (mouseAt (t, t.rowBounds (0).getCentre())); const bool notYet = ! pr.song.instruments[4].isPlugin(); t.loadBtn.triggerClick(); settle(); tick (r);
            const bool loaded = pr.song.instruments[4].pluginKey == prv::kAcidKey && ! t.isVisible(); pr.history.undo(); tick (r); file.deleteFile();
            check (open && found == 1 && notYet && loaded && ! pr.song.instruments[4].isPlugin(), "PW.7 LOAD, SAVED INSTRUMENTS: a list " + juce::String (open ? "yes" : "NO") + ", the search finds the one saved (" + juce::String (found) + "), a press picks it, LOAD loads it " + (loaded ? "yes" : "NO") + ", UNDO");
        }
        for (const char* key : { prv::kAcidKey, "" })   // NEW-081: a list opened from LOAD stays, over a synth and over a MIDI OUT
        {
            Rig r (22, 1440, 940); auto& ed = *r.ed; auto& pr = *r.proc; fresh (r); prv_test::addTestPlugins (pr.pluginHost, { { "PRV SYNTH A", true, 560, 200, false } });
            if (*key == 0) { pr.withLock ([&] { pr.song.instruments[1] = {}; pr.song.instruments[1].plugin = pr.song.instruments[1].midiOut = true; }); ed.refreshAll(); }
            const bool midi = pr.song.instruments[1].isMidiOut(); const int tab = *key == 0 ? 1 : 2;
            ed.openLoad (tab); for (int i = 0; i < 12; ++i) { ed.timerCallback(); pump (2); }
            const bool stays = pr.editorState.view == (tab == 1 ? V::Synth : V::MidiOut);
            check (stays && (tab == 2 || midi), "NEW-081: LOAD's " + juce::String (tab == 1 ? "VST / AU" : "MIDI OUT") + " list stays open over a " + (tab == 1 ? "MIDI OUT" : "synth") + " instrument");
        }
        {   // NEW-085: a tip that is up over a control takes neither the source dropped on it nor a press
            Rig r (22, 1440, 940); auto& ed = *r.ed; fresh (r); RealWindow w (r); ed.goNav (N::Builtin); tick (r); juce::TooltipWindow* tip = &ed.tips;
            prv::ui::PixSlider* k = nullptr; for (int i = 0; i < 12 && k == nullptr; ++i) if (auto* s = ed.getEnginePage().sliderFor (i); s != nullptr && s->knob && s->getWidth() > 0 && prv::ui::modTargetAt (ed, ed.getLocalPoint (s, s->getLocalBounds().getCentre()).toFloat()).valid()) k = s;
            bool covered = false, found = false;
            if (tip != nullptr && k != nullptr) { const auto at = ed.getLocalPoint (k, k->getLocalBounds().getCentre()); tip->displayTip (ed.localPointToGlobal (at), "A TIP"); tip->setBounds (juce::Rectangle<int> (160, 60).withCentre (at)); tip->setVisible (true); tip->toFront (false); covered = tip->getBounds().contains (at) && tip->isVisible(); found = prv::ui::modTargetAt (ed, at.toFloat()).valid(); }
            check (covered && found, "NEW-085: a tip up over a dial (" + juce::String (covered ? "yes" : "NO") + (covered ? "" : tip == nullptr ? ": no tip window" : k == nullptr ? ": no dial" : ": " + tip->getBounds().toString() + " visible " + juce::String ((int) tip->isVisible())) + ") - a source dropped there still finds the dial " + juce::String (found ? "yes" : "NO"));
        }
        {   // RECORD SAMPLE: armed or recording, the choices wait for STOP
            Rig r (22, 1440, 940); auto& ed = *r.ed; fresh (r); ed.toggleSample(); auto& p = ed.samplePage; const auto t0 = p.trigger; p.setTrigger (prv::RecTrigger::Threshold); tick (r);
            const bool before = p.inputBtn.isEnabled() && p.stereoBtn.isEnabled() && p.manualBtn.isEnabled() && ! p.stopBtn.isEnabled();
            p.record(); p.refreshButtons(); const bool armed = ! p.inputBtn.isEnabled() && ! p.amigaBtn.isEnabled() && ! p.stereoBtn.isEnabled() && ! p.manualBtn.isEnabled() && ! p.rateBtns[0]->isEnabled() && p.stopBtn.isEnabled() && p.recordBtn.getButtonText() == "ARMED";
            p.stopBtn.triggerClick(); settle(); p.refreshButtons(); const bool after = p.inputBtn.isEnabled() && p.stereoBtn.isEnabled() && ! p.stopBtn.isEnabled(); p.setTrigger (t0);
            check (before && armed && after, "PW.7 RECORD SAMPLE: armed, the source, sampler, rate, channels and trigger keys wait " + juce::String (armed ? "yes" : "NO") + "; STOP gives them back " + (after ? "yes" : "NO"));
        }
        {   // SEARCH SAMPLES
            const auto d = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("prv_pw7_search_" + juce::String (juce::Random::getSystemRandom().nextInt (1 << 30))); d.createDirectory();
            for (const char* n : { "AMEN_172.wav", "KICK.wav", "SNARE.wav" }) { juce::AudioBuffer<float> b (1, 400); b.clear(); juce::WavAudioFormat w; std::unique_ptr<juce::AudioFormatWriter> wr (w.createWriterFor (d.getChildFile (n).createOutputStream().release(), 44100, 1, 16, {}, 0)); if (wr) wr->writeFromAudioSampleBuffer (b, 0, 400); }
            Rig r (22, 1440, 940); auto& ed = *r.ed; fresh (r); ed.openLoad (0); auto& b = ed.browser; b.setDirectory (d); pump (4);
            const int all = (int) b.entries.size(); b.search.setText ("amen"); pump (4); const int found = (int) b.entries.size(); b.search.setText ({}); pump (4); const int again = (int) b.entries.size(); d.deleteRecursively();
            check (all >= 3 && found < all && found >= 1 && again == all, "PW.7 LOAD, SEARCH SAMPLES: " + juce::String (all) + " rows, " + juce::String (found) + " for AMEN, all " + juce::String (again) + " again when cleared");
        }
        {   // LOAD EFFECT: the effects as large keys over the whole page
            Rig r (22, 1440, 940); auto& ed = *r.ed; auto& pr = *r.proc; auto& mx = ed.getMixer(); fresh (r); ed.goNav (N::InstrFx); tick (r);
            const int slot = mx.effectSlot(); const auto was0 = pr.song.mixer.slot (slot).type; mx.showEffectMenu(); settle(); tick (r); auto& t = mx.fxTiles;
            const bool open = t.isVisible() && ! ed.bankDock.isVisible() && t.numShown() > 15 && t.pickedId() == (int) was0;
            mx.pickCancelBtn.triggerClick(); settle(); tick (r); const bool cancelled = ! t.isVisible() && ed.bankDock.isVisible() && pr.song.mixer.slot (slot).type == was0;
            mx.showEffectMenu(); settle(); t.pickId ((int) prv::FxType::Chorus); t.keyPressed (K (K::returnKey)); settle(); tick (r);
            const bool took = pr.song.mixer.slot (slot).type == prv::FxType::Chorus && ! t.isVisible(); pr.history.undo(); tick (r);
            check (open && cancelled && took && pr.song.mixer.slot (slot).type == was0, "PW.7 LOAD EFFECT: the whole page, the present effect picked " + juce::String (open ? "yes" : "NO") + "; CANCEL changes nothing " + (cancelled ? "yes" : "NO") + "; RETURN loads the picked one " + (took ? "yes" : "NO") + ", UNDO");
        }
        for (auto d : { std::pair<int, int> { 1024, 700 }, { 1440, 940 } })   // the two windows over the pattern: over everything, whole, and a press beside them closes with nothing changed
        {
            Rig r (22, d.first, d.second); auto& ed = *r.ed; auto& pr = *r.proc; fresh (r); auto& st = pr.editorState; st.line = 16; const auto bytes = prv::writeSong (pr.song);
            ed.pattern.openCommandMenu (st.line, st.track, 1); pump (6); auto* c = ed.pattern.commandMenu();
            const bool whole = c != nullptr && c->isVisible() && c->getBounds() == c->getParentComponent()->getLocalBounds() && c->getParentComponent()->getWidth() == ed.getWidth() && c->getLocalBounds().toFloat().contains (c->window()) && c->window().getWidth() < (float) c->getWidth();
            if (c != nullptr) { c->mouseDown (mouseAt (*c, { 2.0f, 2.0f })); settle(); }
            check (whole && ! ed.pattern.isCommandMenuOpen() && prv::writeSong (pr.song) == bytes, "PW.7 EFFECT COMMANDS (" + juce::String (d.first) + " x " + juce::String (d.second) + "): over the whole window " + juce::String (whole ? "yes" : "NO") + "; a press beside it closes it, nothing changed");
        }
        for (auto* k : kept) prv::prefs().removeValue (k);
        prv::ui::MixerPage::approvedDefaults() = was;
    }
    // NEW-085, end to end: a tip that came up by itself (the mouse resting) covers a dial; a source's tab is dragged onto that dial with real mouse events.
    // The planted control is the correction taken out again (the tip taking the mouse, JUCE's default): every such drag must then be lost.
    static void pw7Drag (const juce::File&)
    {
        using V = PaulaProcessor::EditorState::View; using N = prv::ui::PolarNav;
        line ("PW.7 NEW-085: SOURCES DRAGGED ONTO DIALS UNDER A TIP, AND THE ASSIGNMENT AFTERWARDS");
        for (auto d : { std::pair<int, int> { 1280, 800 }, { 1440, 940 } })
        {
            const juce::String at = " (" + juce::String (d.first) + " x " + juce::String (d.second) + ")";
            Rig r (22, d.first, d.second); auto& ed = *r.ed; auto& pr = *r.proc; auto& song = pr.song; auto& dk = ed.bankDock;
            pr.replaceSong (std::move (*pw7Song())); pr.editorState.instrument = 1; ed.setView (V::Pattern); ed.refreshAll(); ed.resized(); pump (6);
            RealWindow w (r); auto tick = [&] { for (int i = 0; i < 4; ++i) ed.timerCallback(); pump (3); };
            ed.goNav (N::Builtin); tick(); const int src = prv::kBankDraw0 + 1;
            struct Dial { prv::ui::PixSlider* k; juce::Point<float> at; prv::ui::ModTargetRef ref; };
            std::vector<Dial> dials;
            for (int i = 0; i < (int) prv::builtinParams (prv::kAcidKey).size(); ++i)
                if (auto* k = ed.getEnginePage().sliderFor (i); k != nullptr && k->isShowing() && k->knob) { const auto p = w.at (*k, 0.5f, 0.35f); ed.tips.setVisible (false); if (const auto ref = prv::ui::modTargetAt (ed, p); ref.valid()) dials.push_back ({ k, p, ref }); }
            // rest the mouse on each dial in turn until its own tip comes up over a dial
            int target = -1, rest = -1, tipsUp = 0; juce::String tipWas;
            auto rest0 = [&] (juce::Point<float> p) { juce::Desktop::getInstance().setMousePosition (ed.localPointToGlobal (p.toInt())); };   // (the real pointer: tips follow it)
            std::vector<juce::Point<float>> rests; for (float y : { 0.35f, 0.95f, 0.08f }) for (float x : { 0.5f, 0.95f, 0.05f }) for (auto& q : dials) rests.push_back (w.at (*q.k, x, y));
            auto hover = [&] (int i) { rest0 ({ 3.0f, 3.0f }); for (int k = 0; k < 4 || (k < 60 && ed.tips.isVisible()); ++k) pump (50); rest0 (rests[(size_t) i]); for (int k = 0; k < 40 && ! ed.tips.isVisible(); ++k) pump (50); };
            auto over = [&] (int j) { return ed.tips.isVisible() && ed.tips.getBounds().toFloat().contains (dials[(size_t) j].at); };   // (RC1's checks: looked at twice. Once in about 13 runs the tip seen first was the spot before's, late, and never came again)
            for (int i = 0; i < (int) rests.size() && target < 0 && (i < 4 || tipsUp > 0); ++i) { hover (i); tipsUp += ed.tips.isVisible() ? 1 : 0; if (ed.tips.isVisible()) for (int j = 0; j < (int) dials.size(); ++j) if (over (j)) { hover (i); if (over (j)) { target = j; rest = i; tipWas = ed.tips.getBounds().toString(); } break; } }
            const auto tab = ed.getLocalPoint (&dk, dk.tabBounds (src).getCentre().toFloat());
            auto routes = [&] { return target < 0 ? std::vector<prv::ui::BankRouteRef>() : prv::ui::bankRoutesOn (song, 1, dials[(size_t) target].ref.target, dials[(size_t) target].ref.param); };
            int covered[2] = {}, mapped[2] = {}; const int rounds = 10;
            if (target >= 0)
                for (int arm = 0; arm < 2; ++arm)
                {
                    ed.tips.setInterceptsMouseClicks (arm == 0, arm == 0);   // (arm 0: the correction taken out)
                    for (int n = 0; n < rounds; ++n)
                    {
                        for (int go = 0; go < 3 && ! over (target); ++go) hover (rest);   // (the tip up is what the round needs, not what it judges: every round must still have it)
                        covered[arm] += over (target) ? 1 : 0;
                        const int u = pr.history.undoCount(); w.drag (tab, dials[(size_t) target].at, 12); settle();
                        const auto on = routes(); if (on.size() == 1 && on[0].source == src && pr.history.undoCount() == u + 1) { ++mapped[arm]; pr.history.undo(); ed.refreshAll(); settle(); }
                    }
                }
            bool natural = target >= 0;
           #if ! JUCE_LINUX
            if (target < 0)   // (a computer whose pointer the test can't move, or a window behind another: no tip comes up. Said, never counted as a pass)
                line ("  NOT RUN  NEW-085" + at + ": no tip came up over a dial here (" + juce::String (tipsUp) + " tips) - the drag under a tip is not judged on this computer");
            else
           #endif
            check (target >= 0 && covered[0] == rounds && covered[1] == rounds && mapped[0] == 0 && mapped[1] == rounds, "NEW-085" + at + ": a tip that came up by itself (" + tipWas + ") over a dial, the source dragged there with the mouse: without the correction "
                   + juce::String (mapped[0]) + " of " + juce::String (rounds) + " mapped (none expected), with it " + juce::String (mapped[1]) + " of " + juce::String (rounds) + "; the tip up in " + juce::String (covered[0]) + " and " + juce::String (covered[1]));
            if (target < 0 && ! dials.empty()) { target = 0; rest = 0; }
            if (target < 0) { check (false, "NEW-085" + at + ": no dial on the page"); continue; }
            // the assignment made under a tip: its depth from the ring, from the matrix, removed there; the dial, the dock's bank and the matrix one and the same
            auto* k = dials[(size_t) target].k; const float value = k->value;
            if (natural) hover (rest); w.drag (tab, dials[(size_t) target].at, 12); settle(); tick(); const auto a = routes(); const bool made = a.size() == 1 && k->modTag.startsWith ("DRAW 2");
            juce::Point<float> p; bool found = false; for (float y = 1; y < (float) k->getHeight() && ! found; y += 1.0f) for (float x = 1; x < (float) k->getWidth() && ! found; x += 1.0f) if (k->inRing ({ x, y })) { p = { x + 1.0f, y + 1.0f }; found = k->inRing (p); }
            const auto from = ed.getLocalPoint (k, p); if (made && found) w.drag (from, from.translated (0.0f, prv::ui::Theme::px * 24.0f), 8); settle(); tick();
            const auto b = routes(); const bool depth = made && b.size() == 1 && b[0].amount < a[0].amount - 0.1f && std::abs (k->value - value) < 1e-5f;
            ed.openMatrix(); tick(); auto& mt = ed.matrix; auto row = [&] { const auto rs = mt.rowsShown(); for (int i = 0; i < (int) rs.size(); ++i) if (rs[(size_t) i].bank == 1 && rs[(size_t) i].source == src) return i; return -1; };
            const int i0 = row(); auto* amt = i0 >= 0 ? dynamic_cast<prv::ui::PixSlider*> (mt.rowControl (i0, "AMOUNT")) : nullptr;
            const bool same = amt != nullptr && ! b.empty() && std::abs ((amt->value * 2.0f - 1.0f) - b[0].amount) < 0.006f;
            if (amt != nullptr) { amt->setValue (0.8f, true); settle(); } ed.goNav (N::Builtin); tick(); const auto c = routes(); const bool backOn = c.size() == 1 && std::abs (c[0].amount - 0.6f) < 1e-4f && k->modTag.startsWith ("DRAW 2 +60%");
            ed.openMatrix(); tick(); const int i1 = row(); if (auto* rm = i1 >= 0 ? dynamic_cast<prv::ui::PixButton*> (mt.rowControl (i1, "REMOVE")) : nullptr) { rm->triggerClick(); settle(); mt.refresh(); }
            const bool gone = i1 >= 0 && row() < 0 && routes().empty(); ed.goNav (N::Builtin); tick(); const bool unmarked = ! k->modTag.contains ("DRAW 2");
            pr.history.undo(); ed.refreshAll(); tick(); const auto e = routes(); const bool restored = e.size() == 1 && std::abs (e[0].amount - 0.6f) < 1e-4f && k->modTag.startsWith ("DRAW 2");
            check (made && depth && same && backOn && gone && unmarked && restored, "NEW-085" + at + ": assigned " + juce::String (made ? "yes" : "NO") + "; the ring sets the depth, the dial's value kept " + (depth ? "yes" : "NO") + "; the matrix shows the same depth " + (same ? "yes" : "NO")
                   + ", its change is on the dial " + (backOn ? "yes" : "NO (" + k->modTag + ")") + "; REMOVE there clears both " + (gone && unmarked ? "yes" : "NO") + "; UNDO brings both back " + (restored ? "yes" : "NO"));
        }
    }
    #include "manual_song.inl"
    // every key and box on the page with its place: what a figure's numbers point at (tools/make_manual.py)
    static void manualControls (juce::Component& ed, const juce::File& to)
    {
        juce::Array<juce::var> all; std::function<void (juce::Component&)> walk = [&] (juce::Component& c)
        {
            for (auto* k : c.getChildren()) { if (! k->isVisible() || k->getWidth() < 2) continue; juce::String t; if (auto* b = dynamic_cast<juce::Button*> (k)) t = b->getButtonText(); else if (auto* n = dynamic_cast<prv::ui::NumberBox*> (k)) t = n->getLabel(); else if (auto* s = dynamic_cast<prv::ui::PixSlider*> (k)) t = s->getLabel();
                t = t.retainCharacters (juce::String (" ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+-/&?.,:<>%#*()=")).trim(); const auto b = ed.getLocalArea (&c, k->getBounds()); if (t.isNotEmpty()) { auto* o = new juce::DynamicObject(); o->setProperty ("t", t); juce::Array<juce::var> r { b.getX(), b.getY(), b.getWidth(), b.getHeight() }; o->setProperty ("r", r); all.add (o); } walk (*k); }
        };
        walk (ed); to.replaceWithText (juce::JSON::toString (all, true));
    }
    // (PF-024) the command registry and the shortcut list as they are in this build, for tools/make_manual.py: the reference is made from these, never typed
    static void manualData (const juce::File& out)
    {
        line ("PF-024. THE MANUAL'S DATA: THE COMMAND REGISTRY AND THE SHORTCUTS");
        auto obj = [] { return new juce::DynamicObject(); }; auto S = [] (const std::string& t) { return juce::String::fromUTF8 (t.c_str()); }; juce::Array<juce::var> cmds, table, keys;
        for (const auto& c : prv::commandList())
        {
            auto* o = obj(); o->setProperty ("code", c.code); o->setProperty ("name", c.name); o->setProperty ("what", c.overview); o->setProperty ("mod", prv::isProTrackerCommand (c.cmd)); juce::Array<juce::var> parts, ex;
            for (const auto& p : prv::commandParts (c, false)) { auto* q = obj(); q->setProperty ("label", S (p.label)); juce::Array<juce::var> ch; for (const auto& [v, n] : p.choices) { juce::Array<juce::var> one { v, S (n) }; ch.add (one); } q->setProperty ("choices", ch); parts.add (q); }
            for (auto v : prv::commandExamples (c, false)) { juce::Array<juce::var> one { juce::String::charToString ((juce::juce_wchar) prv::commandChar (c.cmd)) + juce::String::toHexString ((int) v).paddedLeft ('0', 2).toUpperCase(), S (prv::describeCommand (c.cmd, v)) }; ex.add (one); }
            o->setProperty ("parts", parts); o->setProperty ("examples", ex); if (const auto n = prv::choppageCommandName (c.cmd); ! n.empty()) { o->setProperty ("chopName", S (n)); o->setProperty ("chopWhat", S (prv::choppageOverview (c.cmd))); } cmds.add (o);
        }
        for (const auto& c : prv::tableCommandList (true)) { auto* o = obj(); o->setProperty ("code", c.code); o->setProperty ("name", c.name); o->setProperty ("what", c.overview); table.add (o); }
        for (const auto& k : prv::ui::allShortcuts()) { auto* o = obj(); o->setProperty ("group", k.group); o->setProperty ("keys", k.keys); o->setProperty ("what", k.what); o->setProperty ("where", k.where); if (k.pc != nullptr) o->setProperty ("pc", k.pc); keys.add (o); }
        auto* all = obj(); all->setProperty ("version", juce::String (JucePlugin_VersionString)); all->setProperty ("commands", cmds); all->setProperty ("table", table); all->setProperty ("shortcuts", keys);
        const bool ok = out != juce::File() && out.getChildFile ("data.json").replaceWithText (juce::JSON::toString (juce::var (all)));
        check (ok && cmds.size() > 40 && keys.size() > 100, "MANUAL DATA: " + juce::String (cmds.size()) + " commands, " + juce::String (table.size()) + " table commands, " + juce::String (keys.size()) + " shortcuts");
    }
    static void pw7Shots (const juce::File& out, const juce::StringArray& only, const juce::StringArray& sizes)
    {
        using V = PaulaProcessor::EditorState::View; using N = prv::ui::PolarNav; using F = PaulaProcessor::FocusSection;
        line ("PW.7. EVERY STATE OF THE APPROVED POLAR DESIGN, IN THE APP");
        struct KeepDock { const prv::ui::BankDock::Size was = prv::ui::BankDock::wanted(); ~KeepDock() { prv::ui::BankDock::wanted() = was; prv::prefs().setValue ("polarDockSize", (int) was); } } keepDock;   // (NEW-086: photographing the folded dock isn't a choice)
        for (const auto& sz : sizes)
        {
            const int W = sz.upToFirstOccurrenceOf ("x", false, false).getIntValue(), H = sz.fromFirstOccurrenceOf ("x", false, false).getIntValue();
            std::unique_ptr<RealWindow> shown;
            auto one = [&] (const char* name, const std::function<void (Rig&)>& go)
            {
                if (! only.isEmpty() && ! only.contains (name)) return;
                prv::ui::BankDock::wanted() = prv::ui::BankDock::Size::Balanced; for (const char* k : { "mixerWidth", "mixerCompactView", "mixerFadersView" }) prv::prefs().removeValue (k);
                Rig r (22, W, H); auto& pr = *r.proc; auto& ed = *r.ed;
                if (const char* sc = std::getenv ("PW7_SCHEME")) { prv::ui::scheme::Scheme q; juce::String e; const juce::File f (sc); if (prv::ui::schemefile::read (f.loadFileAsString(), q, e)) ed.applyScheme (q); else line ("   NO SCHEME: " + e); }   // (the retired skins' removal: the same pages in a palette)
                const bool manual = juce::String (name).startsWith ("m_");   // (PF-024: the manual's figures, on its own song)
                pr.replaceSong (std::move (*(manual ? manualSong() : pw7Song()))); pr.updateMixerEffects();
                const int ins = prv::kAutoInstrumentBase + 1; const auto& ps = prv::builtinParams (prv::kAcidKey);
                auto map = [&] (int bank, int src, int target, int param, float amt) { prv::ui::mapBankSource (pr, bank, src, target, param, amt, target == ins ? juce::String ("ACID: ") + juce::String (ps[(size_t) param].name) : prv::ui::ModPage::targetName (pr, target, param)); };
                auto find = [&] (const char* n) { for (int i = 0; i < (int) ps.size(); ++i) if (juce::String (ps[(size_t) i].name).containsIgnoreCase (n)) return i; return 1; };
                if (manual) { auto to = [&] (int bank, int src, int target, int param, float amt, const char* n) { prv::ui::mapBankSource (pr, bank, src, target, param, amt, n); }; const int a = prv::kAutoInstrumentBase + 6;
                    to (6, 0, a, find ("CUTOFF"), 0.45f, "ACID: CUTOFF"); to (6, prv::kBankEnv0, a, find ("RES"), 0.25f, "ACID: RESONANCE"); to (6, prv::kBankDraw0, prv::instrumentSlot (6, 0), 0, 0.3f, "DELAY: TIME"); to (prv::kChanBank0 + 1, 0, prv::kModStripBase + 1, 0, 0.2f, "TRACK 2: VOLUME"); }
                else {
                map (1, 0, ins, find ("CUTOFF"), 0.42f); map (1, 0, ins, find ("RES"), 0.17f); map (1, prv::kBankEnv0, ins, find ("ACCENT"), 0.25f); map (1, 0, prv::instrumentSlot (1, 0), 0, 0.28f); map (1, prv::kBankDraw0, prv::instrumentSlot (1, 0), 1, 0.30f);
                map (prv::kChanBank0, 0, prv::kModStripBase, 0, 0.22f); }
                auto& st = pr.editorState; st.instrument = manual ? 0 : 1; st.block = manual ? 1 : 0; st.seqPos = manual ? 2 : 0; st.line = manual ? 0 : 16; st.showFx2 = true; st.showLane = true; st.showSpectrum = false; st.sampleFolder = "/tmp/pw7files";
                ed.setView (V::Pattern); ed.refreshAll(); ed.resized(); pump (8);
                go (r); settle(); ed.timerCallback(); pump (4); ed.resized(); ed.timerCallback(); pump (4);
                {   // the window, with any menu that is open over it (a window of its own on the desktop) drawn where it stands
                    static const float sc = std::getenv ("PW7_SCALE") != nullptr ? (float) std::atof (std::getenv ("PW7_SCALE")) : 1.0f;
                    if (manual || sc != 1.0f) manualControls (ed, out.getChildFile (juce::String (name) + "_" + sz + ".json"));
                    auto img = ed.createComponentSnapshot (ed.getLocalBounds(), true, sc); const auto at = ed.getScreenPosition(); auto& dt = juce::Desktop::getInstance();
                    { juce::Graphics g (img); for (int i = 0; i < dt.getNumComponents(); ++i) { auto* c = dt.getComponent (i); if (c == ed.getTopLevelComponent() || ! c->isVisible() || c->getWidth() < 4) continue; const auto p = c->getScreenPosition() - at; g.drawImageAt (c->createComponentSnapshot (c->getLocalBounds(), true, sc), juce::roundToInt ((float) p.x * sc), juce::roundToInt ((float) p.y * sc)); } }
                    auto f = out.getChildFile (juce::String (name) + "_" + sz + ".png"); f.deleteFile(); juce::FileOutputStream os (f); juce::PNGImageFormat().writeImageToStream (img, os);
                }
                juce::PopupMenu::dismissAllActiveMenus(); pump (4); shown.reset(); line ("   " + juce::String (name) + " " + sz);
                pr.player.stop(); prv::ui::BankPreview::get().setOn (false); prv::ui::BankDock::wanted() = prv::ui::BankDock::Size::Balanced;
            };
            auto find2 = [] (const char* n) { const auto& ps = prv::builtinParams (prv::kAcidKey); for (int i = 0; i < (int) ps.size(); ++i) if (juce::String (ps[(size_t) i].name).containsIgnoreCase (n)) return i; return 1; };
            one ("home", [] (Rig&) {});
            one ("home_playing", [] (Rig& r) { r.proc->player.playSong(); r.play (120); });
            one ("home_recording", [] (Rig& r) { r.proc->editorState.editMode = true; r.proc->player.playSong(); r.play (120); r.ed->refreshAll(); });
            one ("home_edit", [] (Rig& r) { r.proc->editorState.editMode = true; r.ed->refreshAll(); });
            one ("focus_sequence", [] (Rig& r) { r.ed->setFocusSection (F::Sequence); }); one ("focus_arranger", [] (Rig& r) { r.ed->setFocusSection (F::Arranger); });
            one ("focus_block", [] (Rig& r) { r.ed->setFocusSection (F::Block); }); one ("focus_instruments", [] (Rig& r) { r.ed->setFocusSection (F::Instruments); });
            one ("bigview", [] (Rig& r) { r.proc->editorState.fourTrackView = true; r.ed->refreshAll(); r.ed->resized(); });
            one ("spectrum", [] (Rig& r) { r.proc->editorState.showSpectrum = true; r.ed->resized(); });
            one ("showall", [] (Rig& r) { r.ed->setSequenceShowAll (true); });
            one ("pattern_focus", [] (Rig& r) { r.ed->panelsBtn.triggerClick(); settle(); });
            one ("automation", [] (Rig& r)
            {
                auto& b = r.proc->song.blocks[0]; prv::AutoLane l; l.target = prv::kModStripBase; l.param = 0; for (auto [p, v] : { std::pair<float, float> { 0, 0.08f }, { 12, 0.42f }, { 25, 0.25f }, { 38, 0.85f }, { 51, 0.60f }, { 63, 0.90f } }) l.points.push_back ({ p, v });
                b.lanes.push_back (l); r.ed->autoBtn.triggerClick(); settle();
            });
            one ("notes", [] (Rig& r) { r.proc->song.notes = "## Mix notes\n- Check kick and sub balance\n- Automate the filter in the second section\n- Export reference mix"; r.ed->openNotes (false); });
            one ("menu", [&] (Rig& r) { shown = std::make_unique<RealWindow> (r); settle(); r.ed->showAppMenu(); pump (30); });
            one ("rec_options", [] (Rig& r) { if (r.ed->editBtn.onRightClick) r.ed->editBtn.onRightClick(); pump (10); });
            one ("load_kinds", [] (Rig& r) { r.ed->showLoadMenu(); pump (10); });
            one ("params", [] (Rig& r) { r.ed->goNav (N::Params); }); one ("params_sample", [] (Rig& r) { r.proc->editorState.instrument = 0; r.ed->refreshAll(); r.ed->goNav (N::Params); }); one ("synth", [] (Rig& r) { r.ed->goNav (N::Builtin); });
            one ("synth_focus", [] (Rig& r) { r.ed->goNav (N::Builtin); settle(); r.ed->bankDock.focusBtn.triggerClick(); settle(); }); one ("synth_dock_closed", [] (Rig& r) { r.ed->goNav (N::Builtin); settle(); r.ed->bankDock.foldBtn.triggerClick(); settle(); });
            for (const std::string bk : { prv::kSubKey, prv::kReeseKey, prv::kRaveKey, prv::kRomKey, prv::kMorphKey, prv::kTg101Key, prv::kPadKey, prv::kGrainKey, prv::kHelixKey, prv::kCraftyKey, prv::kDrum808Key, prv::kDrum909Key }) one (("eng_" + juce::String (bk).fromFirstOccurrenceOf (":", false, false).toLowerCase()).toRawUTF8(), [bk] (Rig& r) { auto& in = r.proc->song.instruments[1]; in.pluginKey = bk; in.pluginName = juce::String (bk).toStdString(); in.pluginState.clear(); r.ed->refreshAll(); r.ed->goNav (N::Builtin); });
            one ("sample", [] (Rig& r) { r.proc->editorState.instrument = 0; r.ed->refreshAll(); r.ed->goNav (N::Builtin); });
            one ("host", [] (Rig& r) { prv_test::addTestPlugins (r.proc->pluginHost, { { "PRV SYNTH A", true, 560, 200, false } }); r.proc->pluginHost.showWindows = false; r.proc->editorState.instrument = 2; r.ed->refreshAll(); r.ed->setView (V::Synth); pump (4); chooseTestInstrument (r.ed->synthPage, "PRV SYNTH A"); pump (40); });
            one ("fx", [] (Rig& r) { r.ed->goNav (N::InstrFx); }); one ("direct_trackfx", [] (Rig& r) { r.ed->goNav (N::TrackFx); });
            one ("mixer", [] (Rig& r) { r.ed->setView (V::Mixer); r.ed->getMixer().showStrips(); });
            one ("mixer_8", [] (Rig& r) { r.ed->setView (V::Mixer); r.ed->getMixer().showStrips(); r.ed->getMixer().setStripWidth (1); });
            one ("mixer_16", [] (Rig& r) { r.ed->setView (V::Mixer); r.ed->getMixer().showStrips(); r.ed->getMixer().setStripWidth (2); });
            one ("mixer_full", [] (Rig& r) { r.ed->setView (V::Mixer); r.ed->getMixer().showStrips(); r.ed->getMixer().fullKey().triggerClick(); settle(); });
            one ("mixer_faders", [] (Rig& r) { r.ed->setView (V::Mixer); r.ed->getMixer().showStrips(); r.ed->getMixer().fadersKey().triggerClick(); settle(); });
            one ("mixer_mod", [] (Rig& r) { r.ed->setView (V::Mixer); r.ed->getMixer().showStrips(); prv::ui::dockShowHook() (prv::kChanBank0, true); });
            one ("groups", [] (Rig& r) { r.ed->goNav (N::Groups); });
            one ("eq", [] (Rig& r) { r.ed->setView (V::Mixer); r.ed->getMixer().openChannel (0); });
            one ("matrix", [] (Rig& r) { r.ed->openMatrix(); });
            auto fill = [] (prv::ui::TablePage& t) { const int n[4] = { 0, 7, 12, 7 }; for (int k = 0; k < 4; ++k) { t.setNote (k, n[k]); t.setVol (k, 0x40); } t.setFx (0, 0, 0x0C, 0x40, false); t.row = 0; t.col = 0; };
            one ("table", [&] (Rig& r) { r.ed->openTable(); fill (r.ed->getTablePage()); });
            one ("table_bank", [&] (Rig& r)
            {
                r.proc->editorState.tableBankView = true; r.ed->openTable(); auto& t = r.ed->getTablePage();
                struct B { const char* n; const char* c; }; for (const B& b : { B { "ROLLING ARP", "Arp" }, { "BASS PULSE", "Rhythm" }, { "OCTAVE JUMP", "Pitch" }, { "REVERSE CHOP", "FX" }, { "JUNGLE STUTTER", "Rhythm" } }) { t.addBankTable(); t.renameBankTable (b.n); t.setBankCategory (b.c); fill (t); }
                t.selectBankSlot (0); t.listFocus = true; t.repaint();
            });
            auto stationsIn = [] (Rig& r, bool playing)
            {
                r.ed->radioBtn.triggerClick(); settle(); pump (40); auto& p = r.ed->radioPage; std::vector<prv::RadioStation> v;
                struct S { const char* n; const char* t; const char* c; const char* k; int b; };
                for (const S& s : { S { "Jungle Radio (demo)", "jungle,drum and bass", "GB", "MP3", 128 }, { "Breakbeat FM (demo)", "breakbeat", "GB", "AAC", 128 }, { "Deep Frequency (demo)", "electronic", "DE", "MP3", 192 }, { "Dub Sessions (demo)", "dub,reggae", "GB", "MP3", 128 }, { "Underground Mix (demo)", "house,techno", "NL", "MP3", 128 } })
                { prv::RadioStation x; x.uuid = s.n; x.name = s.n; x.url = "http://127.0.0.1/none"; x.tags = s.t; x.countryCode = s.c; x.codec = s.k; x.bitrate = s.b; v.push_back (x); }
                p.problemText.clear(); p.loading = 0; ++p.request; p.setStations (std::move (v), "JUNGLE"); p.list.selected = 0; if (playing) { p.meterL = 0.5f; p.meterR = 0.42f; } p.repaint();
            };
            one ("radio", [&] (Rig& r) { stationsIn (r, false); }); one ("direct_radio", [&] (Rig& r) { stationsIn (r, false); }); one ("radio_playing", [&] (Rig& r) { stationsIn (r, true); });
            auto files = [] { const juce::File d ("/tmp/pw7files"); if (d.getChildFile ("AMEN_172_01.wav").existsAsFile()) return; for (const char* f : { "BREAKS", "BASS", "PADS" }) d.getChildFile (f).createDirectory();
                for (const char* n : { "AMEN_172_01.wav", "THINK_172_02.wav", "KICK_01.wav", "SNARE_03.wav", "SUB_F_LONG.wav" })
                { juce::AudioBuffer<float> b (2, 44100 * 2); juce::Random rnd (7); for (int i = 0; i < b.getNumSamples(); ++i) { const float t = (float) i / 44100.0f, e = std::exp (-std::fmod (t, 0.174f) * 14.0f); const float v = e * (0.7f * std::sin (t * 900.0f * e) + 0.3f * (rnd.nextFloat() * 2 - 1)); b.setSample (0, i, v); b.setSample (1, i, v * 0.9f); }
                  juce::WavAudioFormat w; std::unique_ptr<juce::AudioFormatWriter> wr (w.createWriterFor (d.getChildFile (n).createOutputStream().release(), 44100, 2, 16, {}, 0)); if (wr) wr->writeFromAudioSampleBuffer (b, 0, b.getNumSamples()); } };
            one ("browser", [&] (Rig& r) { files(); r.ed->openLoad (0); r.ed->browser.setDirectory (juce::File ("/tmp/pw7files")); r.ed->browser.selectRow (4, true); pump (10); }); one ("browser_synths", [] (Rig& r) { r.ed->openLoad (4); });
            one ("browser_search", [&] (Rig& r) { files(); r.ed->openLoad (0); r.ed->browser.setDirectory (juce::File ("/tmp/pw7files")); r.ed->browser.search.setText ("172"); pump (4); });
            one ("load_ask", [&] (Rig& r) { files(); r.ed->openLoad (0); r.ed->browser.setDirectory (juce::File ("/tmp/pw7files")); r.ed->browser.selectRow (4, false); pump (4); r.ed->browser.loadSelected(); pump (6); });
            one ("browser_saved", [] (Rig& r) { auto d = prv::instrumentFolder(); d.createDirectory(); juce::Array<juce::File> made; for (const char* n : { "Amen Kit", "Acid Roller", "Deep Sub", "Atmos Pad" }) { auto f = d.getChildFile (juce::String (n) + ".prvi"); if (! f.existsAsFile()) { f.create(); made.add (f); } } r.ed->instruments.showLoadInstrument (1); settle(); for (auto& f : made) f.deleteFile(); });
            one ("fx2", [] (Rig& r) { r.proc->withLock ([&] { prv::initFxSlot (r.proc->song.mixer.slot (prv::instrumentSlot (1, 1)), prv::FxType::Compressor); }); r.proc->updateMixerEffects(); r.ed->goNav (N::InstrFx); settle(); r.ed->getMixer().fxTabBtn[1].onClick(); settle(); });
            one ("fx_host", [] (Rig& r) { prv_test::addTestPlugins (r.proc->pluginHost, { { "PRV FX A", false, 560, 200, false } }); r.proc->pluginHost.showWindows = false; auto& mx = r.ed->getMixer(); r.ed->goNav (N::InstrFx); settle(); mx.fxTabBtn[3].onClick(); settle(); if (mx.pickingEffect) mx.pickCancelBtn.triggerClick(); settle(); chooseTestEffect (mx, "PRV FX A"); pump (40); });
            one ("inst_more", [&] (Rig& r) { shown = std::make_unique<RealWindow> (r); settle(); r.ed->instruments.moreBtn.triggerClick(); settle(); pump (30); });
            one ("synth_popup", [&] (Rig& r) { shown = std::make_unique<RealWindow> (r); settle(); r.ed->goNav (N::Builtin); settle(); if (auto* s = r.ed->getEnginePage().sliderFor (find2 ("CUTOFF")); s != nullptr && s->onRightClick) s->onRightClick(); pump (30); });
            one ("fxpicker", [] (Rig& r) { r.ed->goNav (N::InstrFx); settle(); r.ed->getMixer().showEffectMenu(); settle(); });
            one ("fxplugins", [] (Rig& r) { prv_test::addTestPlugins (r.proc->pluginHost, { { "PRV FX A", false, 560, 200, false }, { "PRV FX B", false, 560, 200, false } }); r.ed->goNav (N::InstrFx); settle(); r.ed->getMixer().showPluginList (true); settle(); });
            one ("browser_midi", [] (Rig& r) { r.ed->openLoad (2); });
            one ("browser_plugins", [] (Rig& r) { prv_test::addTestPlugins (r.proc->pluginHost, { { "PRV SYNTH A", true, 560, 200, false }, { "PRV SYNTH B", true, 560, 200, false } }); r.ed->openLoad (1); });
            one ("sampling", [] (Rig& r) { r.ed->toggleSample(); r.ed->samplePage.setTrigger (prv::RecTrigger::Manual); r.ed->samplePage.setModel (prv::SamplerModel::Clean); });
            auto level = [] (prv::ui::SamplePage& p) { p.meterL = 0.18f; p.meterR = 0.09f; p.holdL = 0.24f; p.holdR = 0.15f; p.repaint(); };
            auto wave = [] (std::vector<float>& v) { v.resize (44100 * 3); juce::Random rnd (3); for (int i = 0; i < (int) v.size(); ++i) { const float t = (float) i / 44100.0f, e = std::exp (-std::fmod (t, 0.174f) * 12.0f); v[(size_t) i] = e * (0.75f * std::sin (t * 700.0f * e) + 0.25f * (rnd.nextFloat() * 2 - 1)); } };
            one ("sampling_armed", [&] (Rig& r) { r.ed->toggleSample(); auto& p = r.ed->samplePage; p.setTrigger (prv::RecTrigger::Threshold); p.record(); pump (2); level (p); });
            one ("sampling_recording", [&] (Rig& r) { r.ed->toggleSample(); auto& p = r.ed->samplePage; p.setTrigger (prv::RecTrigger::Manual); p.record(); r.play (60); pump (3); wave (p.live); level (p); });
            one ("sampling_vintage", [&] (Rig& r) { r.ed->toggleSample(); r.ed->samplePage.setModel (prv::SamplerModel::S950); });
            one ("sampling_done", [&] (Rig& r) { r.ed->toggleSample(); auto& p = r.ed->samplePage; wave (p.takeL); p.takeR = p.takeL; p.takeRate = 44100; p.setTrigger (prv::RecTrigger::Manual); p.setModel (prv::SamplerModel::Clean); p.refreshButtons(); });
            one ("direct_commands", [] (Rig& r) { auto& s = r.proc->editorState; r.ed->pattern.openCommandMenu (s.line, s.track, 1); pump (10); });
            one ("direct_chords", [] (Rig& r) { auto& s = r.proc->editorState; r.ed->pattern.openChordMenu (s.line, s.track, 1); pump (10); });
            #include "pw8_shots.inl"
            #include "manual_shots.inl"
            // the pages the approved design does not draw: they take its controls, lists and boxes
            one ("x_help", [] (Rig& r) { r.ed->setView (V::Help); }); one ("x_chords", [] (Rig& r) { r.ed->openChords (1); }); one ("x_live", [] (Rig& r) { r.ed->openLive(); }); one ("x_break", [] (Rig& r) { r.ed->openBreak(); });
            one ("x_cv", [] (Rig& r) { r.ed->setView (V::CvSources); }); one ("x_palette", [] (Rig& r) { r.ed->showPalette(); pump (6); }); one ("x_presets", [] (Rig& r) { r.ed->openTable(); r.ed->getTablePage().showPresets (true); });
            one ("x_fxpresets", [] (Rig& r) { r.ed->goNav (N::InstrFx); settle(); r.ed->getMixer().showFxPresets (true); }); one ("x_duck", [] (Rig& r) { r.ed->setView (V::Mixer); r.ed->getMixer().showStrips(); r.ed->getMixer().duckBtn.triggerClick(); settle(); });
            one ("x_lowend", [] (Rig& r) { r.ed->setView (V::Mixer); r.ed->getMixer().showStrips(); r.ed->getMixer().lowEndBtn.triggerClick(); settle(); }); one ("x_bounce", [] (Rig& r) { r.ed->showBouncePanel(); pump (6); }); one ("x_notes_bugs", [] (Rig& r) { r.ed->openNotes (true); });
            one ("x_tablehelp", [] (Rig& r) { r.ed->openTable(); r.ed->getTablePage().showHelp (true); }); one ("x_storage_project", [] (Rig& r) { r.ed->openStorage (prv::ui::StoragePage::Tab::Project); }); one ("x_storage_archive", [] (Rig& r) { r.ed->openStorage (prv::ui::StoragePage::Tab::Archive); });
            one ("x_visuals", [] (Rig& r) { r.ed->openVisuals(); }); one ("x_songmods", [] (Rig& r) { r.ed->setView (V::Mixer); r.ed->getMixer().showMods(); r.ed->getMixer().refresh(); });
            one ("storage", [] (Rig& r) { r.ed->openStorage (prv::ui::StoragePage::Tab::Locations); });
        }
    }
