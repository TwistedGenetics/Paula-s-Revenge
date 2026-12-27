    // PW.9 (docs/tasks/PW9_BETA4_CONTINUATION_2026-12-27.md)
    // s2: BACK TO INSTRUMENT only goes back. Every built-in synth, CHOPPAGE, a hosted plug-in, MIDI OUT and CV OUT, set up as a player would
    static void pw9Nav()
    {
        using V = PaulaProcessor::EditorState::View;
        line ("PW.9: BACK TO INSTRUMENT NEVER TOUCHES THE INSTRUMENT; PUTTING SOMETHING ELSE IN A SYNTH'S PLACE ASKS");
        Rig r (22, 1440, 940); auto& ed = *r.ed; auto& pr = *r.proc; auto& st = pr.editorState; auto& song = pr.song;
        prv_test::addTestPlugins (pr.pluginHost, { { "PRV SYNTH A", true, 560, 200, false }, { "PRV FX A", false, 480, 220, false } });
        const char* keys[] = { prv::kSubKey, prv::kReeseKey, prv::kGrainKey, prv::kRaveKey, prv::kRomKey, prv::kMorphKey, prv::kAcidKey, prv::kPadKey, prv::kDrum808Key, prv::kDrum909Key, prv::kTg101Key, prv::kHelixKey, prv::kCraftyKey };
        std::vector<int> at; juce::StringArray names;
        int i = 20;
        for (auto* k : keys) { pr.withLock ([&] { if (k == prv::kRaveKey) prv::makeRave (song.instruments[(size_t) i], 2); else prv::makeBuiltin (song.instruments[(size_t) i], k); }); at.push_back (i); names.add (song.instruments[(size_t) i].pluginName); ++i; }
        st.instrument = i; ed.refreshAll(); ed.makeChoppageNow(); pump (4); at.push_back (i++); names.add ("CHOPPAGE");
        st.instrument = i; ed.refreshAll(); ed.setView (V::Synth); ed.synthPage.opened (true); pump (2); const bool hosted = chooseTestInstrument (ed.synthPage, "PRV SYNTH A"); pump (6); at.push_back (i++); names.add ("PRV SYNTH A");
        pr.withLock ([&] { auto& in = song.instruments[(size_t) i]; in.plugin = in.midiOut = true; in.midiDevice = "TEST PORT"; in.pluginKey = "MIDI:TEST PORT"; in.pluginName = "TEST PORT"; in.midiChannel = 7; in.midiClock = true; }); const int midi = i; at.push_back (i++); names.add ("MIDI OUT");
        st.instrument = i; ed.refreshAll(); ed.makeCvOut(); pump (2); const int cv = i; at.push_back (i++); names.add ("CV OUT");
        // what a player would lose: level, envelope, EQ, effects, a modulation source and route, an automation lane
        for (int k : at)
        {
            pr.withLock ([&]
            {
                auto& in = song.instruments[(size_t) k]; in.volume = 41; in.outDb = -2.5f; in.volEnv.on = true; in.volEnv.attack = 0.123f; in.name = "KEEP " + std::to_string (k);
                in.eq.add (900.0f, 5.0f);
                if (k < prv::kMixInstruments) { prv::initFxSlot (song.mixer.inst[k][0], prv::FxType::Filter); prv::initFxSlot (song.mixer.inst[k][3], prv::FxType::Delay); song.mixer.inst[k][3].p[2] = 0.61f; }
                prv::AutoLane l; l.target = prv::kAutoInstrumentBase + k; l.param = 2; l.name = "KEEP"; l.points = { prv::AutoPoint { 0.0f, 0.3f, 0.0f }, prv::AutoPoint { 8.0f, 0.7f, 0.0f } }; song.blocks[0].lanes.push_back (l);
            });
        }
        pr.updateMixerEffects(); ed.refreshAll(); pump (10);
        auto shot = [&] { pr.capturePluginStates(); return prv::writeSong (song); };
        st.instrument = midi; ed.setView (V::MidiOut); ed.refreshAll(); pump (3); ed.setView (V::Pattern); pump (2);   // (its page names its four knobs the first time it is opened)
        const auto before = shot(); const int undo0 = pr.history.undoCount();
        auto label = [] (juce::Component& c) { std::function<bool (juce::Component&)> old = [&] (juce::Component& x) { if (auto* b = dynamic_cast<juce::Button*> (&x); b != nullptr && b->isVisible() && b->getButtonText().containsIgnoreCase ("BACK TO A SAMPLE")) return true; for (auto* k : x.getChildren()) if (old (*k)) return true; return false; }; return old (c); };
        juce::StringArray bad; int went = 0, oldName = 0;
        for (size_t n = 0; n < at.size(); ++n)
        {
            const int k = at[n]; st.instrument = k;
            const bool cvp = k == cv, mp = k == midi; auto* synthWas = pr.synthAt (k);
            ed.setView (mp ? V::MidiOut : cvp ? V::CvOut : V::Synth); ed.refreshAll(); pump (3);
            if (! mp && ! cvp && ed.synthPage.knobsBtn.isVisible()) { ed.synthPage.setKnobsOpen (true); pump (2); }
            oldName += label (ed) ? 1 : 0;
            auto& b = mp ? ed.midiPage.instrBtn : cvp ? ed.cvPage.instrBtn : ed.synthPage.instrBtn;
            const bool named = b.getButtonText() == "BACK TO INSTRUMENT"; b.triggerClick(); settle(); pump (4);
            const auto& in = song.instruments[(size_t) k];
            const V want = mp ? V::MidiOut : cvp ? V::CvOut : in.isBuiltin() ? V::Engine : V::Synth;
            const bool there = st.view == want && st.instrument == k, same = in.isPlugin() && pr.synthAt (k) == synthWas && in.name == "KEEP " + std::to_string (k);
            if (named && there && same) ++went; else bad.add (names[(int) n] + (named ? "" : " label") + (there ? "" : " page " + juce::String ((int) st.view)) + (same ? "" : " CHANGED"));
        }
        const bool whole = shot() == before; 
        check (hosted && bad.isEmpty() && whole && oldName == 0 && pr.history.undoCount() == undo0,
               juce::String (went) + " of " + juce::String ((int) at.size()) + " instruments: BACK TO INSTRUMENT shows the instrument's own page and leaves it alone - the whole song byte for byte as before " + (whole ? "yes" : "NO")
               + ", no undo step " + (pr.history.undoCount() == undo0 ? "yes" : "NO") + ", the old name nowhere " + (oldName == 0 ? "yes" : "NO") + (bad.isEmpty() ? juce::String() : " - WRONG: " + bad.joinIntoString (", ")));
        // saved after it and opened again: the same song, every synth there
        {
            juce::MemoryBlock m; pr.getStateInformation (m); PaulaProcessor q; prv_test::addTestPlugins (q.pluginHost, { { "PRV SYNTH A", true, 560, 200, false }, { "PRV FX A", false, 480, 220, false } });
            q.prepareToPlay (48000, 480); q.setStateInformation (m.getData(), (int) m.getSize()); pump (30); juce::StringArray lost;
            for (size_t n = 0; n < at.size(); ++n) { const auto &x = song.instruments[(size_t) at[n]], &y = q.song.instruments[(size_t) at[n]]; if (! y.isPlugin() || y.pluginKey != x.pluginKey || y.pluginState != x.pluginState || y.name != x.name || y.outDb != x.outDb || y.eq.points() != 1 || (at[n] < prv::kMixInstruments && q.song.mixer.inst[at[n]][3].p[2] != 0.61f)) lost.add (names[(int) n]); }
            check (lost.isEmpty() && q.song.blocks[0].lanes.size() == song.blocks[0].lanes.size(), "saved after it and opened again: every synth with its settings, EQ, effects and automation" + (lost.isEmpty() ? juce::String() : " - LOST: " + lost.joinIntoString (", ")));
        }
        // the control: what the button used to do is seen by the same comparison, and undo puts it back
        {
            const int k = at[0]; pr.history.instrument (k, "PLANTED"); pr.withLock ([&] { auto& in = song.instruments[(size_t) k]; in.plugin = false; in.pluginKey.clear(); in.pluginName.clear(); in.pluginState.clear(); }); pr.updateMixerEffects();
            const bool seen = shot() != before; pr.history.undo(); ed.refreshAll(); pump (6);
            check (seen && shot() == before, juce::String ("control: the old button's wipe is caught by that comparison ") + (seen ? "yes" : "NO") + "; UNDO brings the synth back whole " + (shot() == before ? "yes" : "NO"));
        }
        // the ways to put something else in a synth's place ask; CANCEL changes nothing, yes is one undo step
        juce::StringArray asks;
        auto tryIt = [&] (const juce::String& what, int k, std::function<void()> go)
        {
            st.instrument = k; ed.refreshAll(); const auto was = shot(); const int u = pr.history.undoCount(); auto& c = ed.getChoice();
            go(); settle(); const bool asked = c.isVisible() && c.getTitle().contains ("IN ITS PLACE?"), untouched = shot() == was;
            if (c.isVisible()) c.choose (1); pump (3); const bool cancelled = shot() == was && pr.history.undoCount() == u;
            st.instrument = k; go(); settle(); if (c.isVisible()) c.choose (0); pump (5); const bool done = shot() != was && pr.history.undoCount() == u + 1;
            pr.history.undo(); ed.refreshAll(); pump (6); const bool back = shot() == was;
            if (! (asked && untouched && cancelled && done && back)) asks.add (what + (asked ? "" : " not asked") + (untouched ? "" : " changed before the answer") + (cancelled ? "" : " CANCEL changed it") + (done ? "" : " not done") + (back ? "" : " undo"));
        };
        auto& sp = ed.samplePage;
        auto take = [&] { sp.takeL.assign (4000, 0.4f); sp.takeR.assign (4000, 0.3f); sp.takeRate = 44100; sp.askKeep(); };
        const auto f = juce::File::createTempFile (prv::kInstrumentExt); juce::String err; { auto other = std::make_unique<prv::Song>(); prv::makeBuiltin (other->instruments[0], prv::kReeseKey); prv::saveInstrumentFile (*other, 0, f, err); }
        for (int k : { at[0], at[14] })
        {
            tryIt ("a recording", k, take); tryIt ("CV OUT", k, [&] { ed.makeCvOut(); }); tryIt ("an instrument file", k, [&] { ed.instruments.askLoadInstrument (k, f); });
            tryIt ("MIDI OUT", k, [&] { ed.midiPage.devices = { "TEST PORT 2" }; ed.midiPage.choose (0); });
        }
        f.deleteFile();
        check (asks.isEmpty(), "a recording kept, CV OUT, MIDI OUT and an instrument file over a built-in synth and a plug-in: asked first, CANCEL changes nothing, yes is one undo step that brings it all back" + (asks.isEmpty() ? juce::String() : " - WRONG: " + asks.joinIntoString (", ")));
    }
    // s4: the track pages and the block's parts from the keyboard
    static void pw9Pages()
    {
        using K = juce::KeyPress; using MK = juce::ModifierKeys; using V = PaulaProcessor::EditorState::View;
        line ("PW.9: TRACK PAGES AND THE BLOCK'S PARTS FROM THE KEYBOARD");
        juce::StringArray bad; int tried = 0;
        for (int tracks : { 8, 12, 16 }) for (bool big : { false, true }) for (int view : { 0, 1, 2, 4, 8 }) for (bool edit : { false, true })
        {
            Rig r (22, 1440, 940); auto& ed = *r.ed; auto& pr = *r.proc; auto& st = pr.editorState; auto& pat = ed.pattern;
            pr.withLock ([&] { pr.song.numTracks = tracks; for (auto& b : pr.song.blocks) b.lines = 64; });
            st.fourTrackView = big; st.editMode = edit; ed.setView (V::Pattern); pat.setAllTracks (prv::ui::PatternEditor::kAllOff); pat.setBlockView (view); ed.refreshAll(); pump (2);
            const auto was = prv::writeSong (pr.song); const int u = pr.history.undoCount();
            const juce::String at = juce::String (tracks) + " tracks, " + (big ? "BIG, " : "") + "VIEW " + prv::ui::PatternEditor::blockViewName (view) + ": ";
            auto alt = [&] (int code, bool shift) { return pat.keyPressed (K (code, MK::altModifier | (shift ? MK::shiftModifier : 0), 0)); };
            const int pg = pat.pageTracks(), pages = (tracks + pg - 1) / pg;
            st.track = 1; st.column = 3; st.line = 21; ed.refreshAll();
            for (int s = 1; s <= pages; ++s) { alt (K::rightKey, false); const int first = (s % pages) * pg; if (pat.firstTrack() != first || st.track != std::min (tracks - 1, first + 1) || st.column != 3 || st.line != 21) bad.add (at + "tracks +" + juce::String (s) + " at " + juce::String (st.track)); }
            alt (K::leftKey, false); if (pat.firstTrack() != (pages - 1) * pg) bad.add (at + "tracks back");
            alt (K::rightKey, false); st.track = 1; st.line = 5; ed.refreshAll();
            if (pat.pagedView())
            {
                const int n = pat.pageCount(), pl = pat.pageLines();
                for (int s = 1; s <= n; ++s) { alt (K::rightKey, true); const int want = (s % n) * pl + 5 % pl; if (st.line != want || st.track != 1 || st.column != 3) bad.add (at + "part +" + juce::String (s) + " line " + juce::String (st.line) + " not " + juce::String (want)); }
                alt (K::leftKey, true); if (pat.pageOf (st.line) != n - 1) bad.add (at + "part back");
            }
            else { alt (K::rightKey, true); if (st.line != 21) bad.add (at + "16 lines on: " + juce::String (st.line)); }
            // Alt+Up / Down and the plain arrows keep their own work
            const int seq = st.seqPos; pat.keyPressed (K (K::rightKey)); if (st.seqPos != seq || st.column != 4) bad.add (at + "RIGHT is still a column");
            if (prv::writeSong (pr.song) != was || pr.history.undoCount() != u) bad.add (at + "THE SONG CHANGED");
            ++tried;
        }
        check (bad.isEmpty(), "Alt+Left / Right the tracks, Alt+Shift+Left / Right the block's part, round at the ends; the line, column and place in the page kept; nothing written: " + juce::String (tried) + " set-ups" + (bad.isEmpty() ? juce::String() : " - WRONG: " + bad.joinIntoString ("; ").substring (0, 900)));
        Rig r (22, 1440, 940); auto& ed = *r.ed; int found = 0; for (const auto& c : ed.paletteItems()) found += c.name.startsWith ("TRACKS: THE") || c.name.startsWith ("BLOCK VIEW: THE ");
        check (found == 4, "in Cmd+K too: " + juce::String (found) + " of 4 (Help > Keyboard Shortcuts: pw8Keys holds it to these keys)");
    }
    // s4: the highlight to a new instrument
    static void pw9Copy()
    {
        using K = juce::KeyPress; using MK = juce::ModifierKeys; using V = PaulaProcessor::EditorState::View;
        line ("PW.9: A PART OF A SAMPLE TO A NEW INSTRUMENT");
        juce::StringArray bad;
        for (bool stereo : { false, true })
        {
            Rig r (22, 1440, 940); auto& ed = *r.ed; auto& pr = *r.proc; auto& st = pr.editorState; auto& song = pr.song; auto& se = ed.sampleEditor;
            pr.withLock ([&] { auto& in = song.instruments[0]; in = prv::Instrument {}; in.name = "AMEN BREAK"; in.rate = 27928; in.volume = 50; in.outDb = -1.5f; in.volEnv.on = true; for (int k = 0; k < 9000; ++k) { in.data.push_back ((int16_t) (k * 3)); if (stereo) in.dataR.push_back ((int16_t) -k); }
                                 in.slices = { 0, 2500, 4000, 7000 }; in.loopStart = 3000; in.loopLength = 1500; in.playStart = 100; in.playEnd = 8000; prv::initFxSlot (song.mixer.inst[0][2], prv::FxType::Drive); });
            pr.updateMixerEffects(); st.instrument = 0; ed.setView (V::SampleEdit); ed.refreshAll(); pump (3);
            const auto was = prv::writeSong (song); const int u = pr.history.undoCount(), to = prv::firstFreeInstrument (song);
            se.setSelection (2000, 6000); const bool took = se.keyPressed (K ('d', MK::commandModifier, 0)); settle();
            const auto& o = song.instruments[0]; const auto& n = song.instruments[(size_t) to]; const juce::String at = stereo ? "stereo: " : "mono: ";
            if (! took || st.instrument != to || pr.history.undoCount() != u + 1) bad.add (at + "not made, not shown or not one step");
            bool same = n.data.size() == 4000 && n.dataR.size() == (stereo ? 4000u : 0u); for (size_t k = 0; same && k < n.data.size(); ++k) same = n.data[k] == o.data[k + 2000] && (! stereo || n.dataR[k] == o.dataR[k + 2000]);
            if (! same) bad.add (at + "not the highlighted samples");
            if (n.rate != o.rate || n.volume != 50 || n.outDb != -1.5f || ! n.volEnv.on || song.mixer.inst[to][2].type != prv::FxType::Drive || n.name != "AMEN BREAK PART") bad.add (at + "its settings, effects or name: " + juce::String (n.name));
            if (n.slices != std::vector<int> { 0, 500, 2000 } || n.loopStart != 1000 || n.loopLength != 1500 || n.playStart != 0 || n.playEnd != 0) bad.add (at + "its slices, loop or range");
            pr.history.undo(); ed.refreshAll(); if (prv::writeSong (song) != was) bad.add (at + "UNDO isn't the song as it was"); pr.history.redo(); ed.refreshAll(); if (song.instruments[(size_t) to].data.size() != 4000) bad.add (at + "REDO");
            pr.history.undo(); ed.refreshAll(); pump (2);
            // everything else as it was: only the new slot differs
            st.instrument = 0; ed.refreshAll(); se.instrumentSelected(); se.setSelection (10, 200); se.copyToNewInstrument(); pr.withLock ([&] { song.instruments[(size_t) to] = prv::Instrument {}; for (auto& x : song.mixer.inst[to]) x = prv::FxSlot {}; });
            if (prv::writeSong (song) != was) bad.add (at + "something besides the new instrument changed");
            // nothing free: said, nothing done
            pr.withLock ([&] { for (auto& x : song.instruments) if (! x.hasData() && ! x.isPlugin()) x.data.assign (8, 1); }); st.instrument = 0; ed.refreshAll(); const auto full = prv::writeSong (song); const int u2 = pr.history.undoCount();
            if (se.copyToNewInstrument() || prv::writeSong (song) != full || pr.history.undoCount() != u2 || ! ed.statusText.contains ("ALL 63")) bad.add (at + "every instrument in use");
        }
        check (bad.isEmpty(), "Cmd+D: the highlighted samples exactly, with the instrument's settings, effects, loop and slices, in the first free slot; the original and all else untouched; one undo step; no slot free is said" + (bad.isEmpty() ? juce::String() : " - WRONG: " + bad.joinIntoString ("; ")));
    }
