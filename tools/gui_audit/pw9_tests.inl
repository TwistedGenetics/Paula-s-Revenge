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
    // s5: POLAR's colours, in two palettes TG CHROMA made: one dark, one light
    static prv::ui::scheme::Scheme tgPalette (const char* file, const char* name)
    {
        prv::ui::scheme::Scheme s; juce::String e; const bool ok = prv::ui::schemefile::read (juce::File (__FILE__).getParentDirectory().getParentDirectory().getChildFile ("scheme/palettes").getChildFile (file).loadFileAsString(), s, e);
        s.name = ok ? name : "NOT READ"; return s;
    }
    static void pw9Scheme (const juce::File& out)
    {
        using V = PaulaProcessor::EditorState::View; namespace C = prv::ui::scheme; namespace F = prv::ui::schemefile;
        line ("PW.9: COLOUR SCHEMES - ONLY COLOURS CHANGE, AND ORIGINAL POLAR COMES BACK EXACTLY");
        const auto kept = F::folder().getSiblingFile ("Colour Schemes kept by the test"); const bool had = F::folder().isDirectory(); if (had) F::folder().moveFileTo (kept);
        F::choose ({}); C::use (C::originalPolar());
        Rig r (22, 1440, 940); auto& ed = *r.ed; auto& pr = *r.proc; auto& st = pr.editorState;
        pr.withLock ([&] { pr.song.numTracks = 16; prv::makeBuiltin (pr.song.instruments[6], prv::kReeseKey); prv::initFxSlot (pr.song.mixer.slot (prv::trackSlot (0, 0)), prv::FxType::Filter); prv::initFxSlot (pr.song.mixer.inst[6][0], prv::FxType::Reverb); });
        pr.updateMixerEffects(); ed.refreshAll(); pump (5);
        auto grab = [&] { juce::Image im (juce::Image::ARGB, ed.getWidth(), ed.getHeight(), true); juce::Graphics g (im); ed.paintEntireComponent (g, true); return im; };
        auto bounds = [&] { juce::String o; std::function<void (juce::Component&)> w = [&] (juce::Component& c) { o << c.getBounds().toString() << (c.isVisible() ? "v " : "- "); for (auto* k : c.getChildren()) w (*k); }; w (ed); return o; };
        auto same = [] (const juce::Image& a, const juce::Image& b) { if (a.getBounds() != b.getBounds()) return false; for (int y = 0; y < a.getHeight(); ++y) for (int x = 0; x < a.getWidth(); ++x) if (a.getPixelAt (x, y) != b.getPixelAt (x, y)) return false; return true; };
        const auto song = prv::writeSong (pr.song); const int u = pr.history.undoCount();
        struct P { const char* n; std::function<void()> go; };
        const std::vector<P> pages { { "pattern", [&] { ed.setView (V::Pattern); } }, { "arranger", [&] { ed.setView (V::Pattern); ed.setLane (true); ed.refreshAll(); } }, { "mixer", [&] { ed.setLane (false); ed.setView (V::Mixer); ed.getMixer().showStrips(); } },
            { "effect", [&] { ed.setView (V::Mixer); ed.getMixer().openEffect (prv::trackSlot (0, 0)); } }, { "synth", [&] { st.instrument = 6; ed.setView (V::Engine); } }, { "params", [&] { ed.setView (V::Params); } }, { "sample", [&] { st.instrument = 0; ed.setView (V::SampleEdit); } },
            { "matrix", [&] { ed.setView (V::Matrix); } }, { "table", [&] { ed.setView (V::Table); } }, { "chords", [&] { ed.setView (V::Chords); } }, { "help", [&] { ed.setView (V::Help); } }, { "storage", [&] { ed.setView (V::Storage); } }, { "browser", [&] { ed.setView (V::Browser); } }, { "record", [&] { ed.setView (V::Sample); } }, { "break", [&] { ed.setView (V::Break); } }, { "radio", [&] { ed.setView (V::Radio); } }, { "plugin", [&] { ed.setView (V::Synth); } } };
        const auto warm = tgPalette ("Sandstone_POLAR.json", "SANDSTONE"), light = tgPalette ("Rosewood_light_POLAR.json", "ROSEWOOD LIGHT");
        juce::StringArray moved, notBack, unchanged, blue;
        for (const auto& p : pages)
        {
            ed.applyScheme (C::originalPolar()); p.go(); ed.refreshAll(); settle(); pump (15); const auto b0 = bounds(); const auto i0 = grab();
            for (const auto* s : { &warm, &light })
            {
                ed.applyScheme (*s); settle(); pump (2); const auto i1 = grab(); if (bounds() != b0) moved.add (juce::String (p.n) + " " + s->name); if (same (i0, i1)) unchanged.add (p.n);
                { juce::PNGImageFormat png; auto f = out.getChildFile ("pw9_scheme_" + s->name.toLowerCase().replaceCharacter (' ', '_') + "_" + p.n + ".png"); f.deleteFile(); juce::FileOutputStream o (f); png.writeImageToStream (i1, o); }
                if (s == &warm) { int n = 0; for (int y = 0; y < i1.getHeight(); y += 2) for (int x = 0; x < i1.getWidth(); x += 2) { const auto c = i1.getPixelAt (x, y); if (c.getSaturation() > 0.45f && c.getBrightness() > 0.35f && std::abs (c.getHue() - 0.54f) < 0.03f) ++n; } if (n > 40) blue.add (juce::String (p.n) + " " + juce::String (n)); }
            }
            ed.applyScheme (C::originalPolar()); settle(); pump (2); const auto i2 = grab(); if (! same (i0, i2) || bounds() != b0)
            {
                juce::Rectangle<int> d; for (int y = 0; y < i0.getHeight(); ++y) for (int x = 0; x < i0.getWidth(); ++x) if (i0.getPixelAt (x, y) != i2.getPixelAt (x, y)) d = d.isEmpty() ? juce::Rectangle<int> (x, y, 1, 1) : d.getUnion ({ x, y, 1, 1 });
                notBack.add (juce::String (p.n) + " at " + d.toString());
            }
        }
        check (moved.isEmpty() && unchanged.isEmpty(), juce::String ((int) pages.size()) + " pages in two schemes: every colour page changes, and nothing has another size or place" + (moved.isEmpty() ? juce::String() : " - MOVED: " + moved.joinIntoString (", ")) + (unchanged.isEmpty() ? juce::String() : " - THE SAME PICTURE: " + unchanged.joinIntoString (", ")));
        check (notBack.isEmpty(), "Original POLAR again: every page pixel for pixel as it was" + (notBack.isEmpty() ? juce::String() : " - NOT: " + notBack.joinIntoString (", ")));
        check (blue.isEmpty(), "no page keeps POLAR's own cyan in a warm scheme" + (blue.isEmpty() ? juce::String() : " - LEFT (pixels of a quarter): " + blue.joinIntoString (", ")));
        check (prv::writeSong (pr.song) == song && pr.history.undoCount() == u, "the song and its undo steps are untouched by any of it");
        C::use (C::originalPolar()); F::choose ({}); F::folder().deleteRecursively(); if (had) kept.moveFileTo (F::folder());
    }
    // s5: the palette file is TG CHROMA's own, both ways; the page's keys; what a bad file does; the next start
    static void pw9Files (const juce::File& out)
    {
        namespace C = prv::ui::scheme; namespace F = prv::ui::schemefile;
        line ("PW.9: COLOUR SCHEME FILES - TG CHROMA'S OWN PALETTES, IN AND OUT, AND NOTHING LOST TO A BAD ONE");
        const auto kept = F::folder().getSiblingFile ("Colour Schemes kept by the test"); const bool had = F::folder().isDirectory(); if (had) F::folder().moveFileTo (kept);
        F::choose ({}); C::use (C::originalPolar());
        const auto dir = juce::File (__FILE__).getParentDirectory().getParentDirectory().getChildFile ("scheme/palettes");
        juce::StringArray bad; const char* made[] = { "Moss", "Sandstone", "Ultraviolet_contrast", "Rosewood_light", "POLAR_original" };
        // 1. each palette the tool made reads complete, and written again holds the same 89 colours
        for (const char* n : made)
        {
            const auto t = dir.getChildFile (juce::String (n) + "_POLAR.json").loadFileAsString(); C::Scheme s; juce::String e; if (! F::read (t, s, e)) { bad.add (juce::String (n) + ": " + e); continue; }
            const auto a = juce::JSON::parse (t), b = juce::JSON::parse (F::write (s)); const auto* x = a["colours"].getDynamicObject(); const auto* y = b["colours"].getDynamicObject();
            if (x == nullptr || y == nullptr || x->getProperties().size() != 89 || y->getProperties().size() != 89) { bad.add (juce::String (n) + ": not 89 colours"); continue; }
            for (const auto& p : x->getProperties()) if (! y->getProperty (p.name).toString().equalsIgnoreCase (p.value.toString())) bad.add (juce::String (n) + ": " + p.name.toString());
            out.getChildFile ("app_" + juce::String (n) + "_POLAR.json").replaceWithText (F::write (s));   // (tools/scheme/make_palettes.js check: the tool's own import test on them)
            if (juce::String (n) == "POLAR_original") for (int r = 0; r < C::Roles; ++r) if (s.rgb[(size_t) r] != C::info (r).original) bad.add (juce::String ("the tool's own POLAR differs: ") + C::info (r).name);
        }
        check (bad.isEmpty(), "five palettes made by TG CHROMA's own code: each read whole, all 89 colours, and the same when written again" + (bad.isEmpty() ? juce::String() : " - WRONG: " + bad.joinIntoString ("; ").substring (0, 300)));
        // 2. the shades between: what the tool's preview makes of each
        bad.clear(); int compared = 0; const auto sums = juce::JSON::parse (dir.getChildFile ("shades.json").loadFileAsString());
        for (const char* n : { "Moss", "Sandstone", "Ultraviolet contrast" })
        {
            C::Scheme s; juce::String e; F::read (dir.getChildFile (juce::String (n).replaceCharacter (' ', '_') + "_POLAR.json").loadFileAsString(), s, e); C::use (s);
            if (! C::lifted().isEmpty()) bad.add (juce::String (n) + " was changed: " + C::lifted().joinIntoString (", "));
            for (const auto& q : *sums[n].getArray())
            {
                const auto from = (juce::uint32) q[1].toString().substring (1).getHexValue32(), to = (juce::uint32) q[2].toString().substring (1).getHexValue32(); if (q[0].toString() != C::info (C::roleOf (0xff000000u | from)).key) continue;
                const auto got = C::resolve (0xff000000u | from); ++compared; for (int k = 0; k < 24; k += 8) if (std::abs ((int) ((got >> k) & 255) - (int) ((to >> k) & 255)) > 1) { bad.add (juce::String (n) + " " + q[1].toString() + ": " + juce::String::toHexString ((int) got) + " not " + q[2].toString()); break; }
            }
        }
        C::use (C::originalPolar());
        check (bad.isEmpty() && compared > 600, juce::String (compared) + " shades in three of them: as the tool's own preview shows them, and none needs lifting" + (bad.isEmpty() ? juce::String() : " - WRONG " + juce::String (bad.size()) + ": " + bad.joinIntoString ("; ").substring (0, 300)));
        // 3. the page
        Rig r (22, 1440, 940); auto& ed = *r.ed; bad.clear(); ed.showColours(); auto& sh = ed.colours; pump (2);
        auto press = [&] (const juce::String& t) { if (auto* k = sh.shown().find (t); k != nullptr && k->isEnabled()) { k->triggerClick(); settle(); return true; } bad.add ("no key " + t); return false; };
        auto rgb = [] { return C::current().rgb; }; const auto orig = C::originalPolar().rgb;
        if (! sh.importFile (dir.getChildFile ("Moss_POLAR.json")) || C::current().name != "Moss" || sh.list() != juce::StringArray { "Moss" } || F::chosen().isNotEmpty()) bad.add ("IMPORT: not shown, not listed, or kept before APPLY");
        pump (2); { juce::Image im (juce::Image::ARGB, ed.getWidth(), ed.getHeight(), true); juce::Graphics g (im); ed.paintEntireComponent (g, true); auto pf = out.getChildFile ("pw9_colour_scheme_page.png"); pf.deleteFile(); juce::FileOutputStream o (pf); juce::PNGImageFormat().writeImageToStream (im, o); }
        const auto moss = rgb(); press ("CANCEL"); if (rgb() != orig || sh.isVisible()) bad.add ("CANCEL");
        ed.showColours(); press ("MOSS"); if (rgb() != moss) bad.add ("a click on its name"); press ("APPLY"); if (F::chosen() != "Moss" || rgb() != moss || sh.isVisible()) bad.add ("APPLY");
        ed.showColours(); if (! sh.importFile (dir.getChildFile ("Moss_POLAR.json")) || C::current().name != "Moss 2") bad.add ("a second one with the same name: " + C::current().name); if (! sh.saveAs ("NIGHT BUS") || C::current().name != "NIGHT BUS") bad.add ("SAVE AS");
        if (sh.rename ("Moss") || C::current().name != "NIGHT BUS") bad.add ("RENAME to one that is there"); if (! sh.rename ("LAST BUS") || sh.list() != juce::StringArray { "LAST BUS", "Moss", "Moss 2" }) bad.add ("RENAME: " + sh.list().joinIntoString (","));
        const auto f = out.getChildFile ("pw9_export.json"); C::Scheme back; juce::String e; if (! sh.exportFile (f) || ! F::read (f.loadFileAsString(), back, e) || back.name != "LAST BUS" || back.rgb != moss) bad.add ("EXPORT");
        sh.remove(); if (rgb() != orig || sh.list().size() != 2) bad.add ("DELETE"); sh.keyPressed (juce::KeyPress (juce::KeyPress::downKey)); if (C::current().name != "Moss") bad.add ("the down arrow: " + C::current().name);
        press ("RESTORE ORIGINAL POLAR"); if (rgb() != orig) bad.add ("RESTORE"); sh.keyPressed (juce::KeyPress (juce::KeyPress::escapeKey)); if (rgb() != moss || F::chosen() != "Moss") bad.add ("ESC doesn't put back the one that was there");
        check (bad.isEmpty(), "IMPORT, EXPORT, SAVE AS, RENAME, DELETE, RESTORE, APPLY, CANCEL, the arrows and ESC" + (bad.isEmpty() ? juce::String() : " - WRONG: " + bad.joinIntoString ("; ")));
        // 4. bad files: said, and the colours stay
        bad.clear(); ed.showColours(); const auto good = dir.getChildFile ("Sandstone_POLAR.json").loadFileAsString(); const auto g2 = [&] (const char* a, const char* b) { return good.replaceFirstOccurrenceOf (a, b); };
        const std::pair<const char*, juce::String> files[] = { { "empty", {} }, { "not JSON", "hello" }, { "cut short", good.substring (0, 900) }, { "another format", g2 ("Paula POLAR palette", "Paula DARK palette") }, { "version 2", g2 ("\"version\": 1", "\"version\": 2") }, { "a colour missing", g2 ("\"panel\"", "\"pannel\"") },
            { "a short colour", good.replace ("\"accent\": \"#", "\"accent\": \"#f") }, { "a colour by name", good.replace ("\"accent\": \"#", "\"accent\": \"red") }, { "one too many", g2 ("\"panel\"", "\"extra\": \"#112233\", \"panel\"") }, { "no colours", "{\"format\":\"Paula POLAR palette\",\"version\":1,\"name\":\"X\"}" }, { "colours in a list", "{\"format\":\"Paula POLAR palette\",\"version\":1,\"name\":\"X\",\"colours\":[]}" }, { "too big", good + juce::String::repeatedString (" ", 110000) } };
        const auto bf = out.getChildFile ("pw9_bad.json");
        for (const auto& [n, t] : files) { bf.replaceWithText (t); const auto list = sh.list(); if (sh.importFile (bf)) bad.add (juce::String (n) + ": taken"); if (rgb() != moss || sh.list() != list || F::chosen() != "Moss") bad.add (juce::String (n) + ": something changed"); if (! ed.statusText.startsWith ("NOT IMPORTED")) bad.add (juce::String (n) + ": not said"); }
        bf.replaceWithText (good); if (! sh.importFile (bf)) bad.add ("PLANTED: the good file they were made from must be taken"); sh.cancel(); bf.deleteFile();
        check (bad.isEmpty(), juce::String ((int) std::size (files)) + " bad files: each refused and said why, the colours and the list as they were (the good file they were made from is taken)" + (bad.isEmpty() ? juce::String() : " - WRONG: " + bad.joinIntoString ("; ")));
        // 5. the next start
        bad.clear(); C::use (C::originalPolar()); { Rig q (22, 1440, 940); if (rgb() != moss) bad.add ("not worn at the next start"); }
        F::folder().getChildFile ("Moss.json").replaceWithText ("broken"); C::use (C::originalPolar()); { Rig q (22, 1440, 940); settle(); if (rgb() != orig) bad.add ("a broken one isn't Original POLAR"); if (! q.ed->statusText.contains ("MOSS COULDN'T BE READ")) bad.add ("not said at the start: " + q.ed->statusText); }
        check (bad.isEmpty(), "the next start wears it; when its file can't be read, Original POLAR, and it says so" + (bad.isEmpty() ? juce::String() : " - WRONG: " + bad.joinIntoString ("; ")));
        // 6. a palette nobody could read is made readable on the screen only
        auto grey = C::originalPolar(); grey.name = "GREY"; for (auto& c : grey.rgb) c = 0xff303030; C::use (grey); auto ratio = [] (juce::uint32 a, juce::uint32 b) { auto l = [] (juce::uint32 c) { const juce::Colour q (c); auto f2 = [] (float v) { return v <= 0.04045f ? v / 12.92f : std::pow ((v + 0.055f) / 1.055f, 2.4f); }; return 0.2126f * f2 (q.getFloatRed()) + 0.7152f * f2 (q.getFloatGreen()) + 0.0722f * f2 (q.getFloatBlue()); }; const float x = l (a), y = l (b); return (std::max (x, y) + 0.05f) / (std::min (x, y) + 0.05f); };
        auto at = [] (int k) { return C::as (k, C::info (k).original).getARGB(); };
        const bool ok = ratio (at (C::Text), at (C::Panel)) >= 3.9f && ratio (at (C::Note), at (C::Grid)) >= 3.9f && ratio (at (C::Record), at (C::Panel)) >= 2.1f && at (C::Record) != at (C::Accent) && at (C::MeterClip) != at (C::MeterLow) && ! C::lifted().isEmpty() && C::current().rgb == grey.rgb;
        check (ok, "one grey for all 89: words, notes, recording and clipping are still told apart on the screen, it is said, and the palette itself is kept as given");
        C::use (C::originalPolar()); F::choose ({}); F::folder().deleteRecursively(); if (had) kept.moveFileTo (F::folder());
    }
    // s8 B / C: FADE OUT and REVERB THROW as they are typed, picked, shown and saved
    static void pw9Fx (const juce::File& out)
    {
        using K = juce::KeyPress; using MK = juce::ModifierKeys; using V = PaulaProcessor::EditorState::View;
        line ("PW.9: FADE OUT (E3 / EF) AND REVERB THROW (%) IN THE PATTERN");
        Rig r (22, 1440, 940); auto& ed = *r.ed; auto& pr = *r.proc; auto& st = pr.editorState; auto& pe = ed.pattern; ed.setView (V::Pattern); st.editMode = true; ed.refreshAll(); pump (3); juce::StringArray bad;
        auto cell = [&] (int l) -> prv::Cell& { return pr.song.blocks[(size_t) st.block].at (l, 2); };
        pr.withLock ([&] { for (int l = 0; l < 12; ++l) cell (l) = {}; }); st.track = 2;
        auto type = [&] (int l, int col, std::initializer_list<K> ks) { st.line = l; st.column = col; for (const auto& k : ks) { st.line = l; pe.keyPressed (k); } settle(); };
        auto ch = [] (char c) { return K (juce::CharacterFunctions::toUpperCase (c), 0, (juce::juce_wchar) c); };
        type (1, 3, { ch ('e') }); type (1, 4, { ch ('f') }); type (1, 5, { ch ('8') }); if (cell (1).cmd != 0xE || cell (1).param != 0xF8) bad.add ("EF8 typed: " + juce::String (cell (1).cmd) + " " + juce::String::toHexString ((int) cell (1).param));
        const int u = pr.history.undoCount(); type (2, 3, { K ('5', MK::shiftModifier, '%') }); if (cell (2).cmd != prv::kCmdVerb || cell (2).param != 0xF0 || pr.history.undoCount() != u + 1 || ! ed.statusText.contains ("REVERB")) bad.add ("% typed: " + ed.statusText);
        type (3, 3, { ch ('~') }); if (cell (3).cmd != 0) bad.add ("~ can be typed");
        for (const auto& [c, code] : { std::pair<int, const char*> { 0x33, "E3" }, { 0xF5, "EF" }, { 0xC0, "%" } })
        { int n = 0; for (const auto& i : prv::commandList()) if (std::string (i.code) == code && i.param == c) ++n; if (n != 1) bad.add (juce::String (code) + " in the command list " + juce::String (n) + " times"); }
        pr.withLock ([&] { cell (4) = { 25, 1, prv::kCmdPtLegacy, 0x31 }; }); st.line = 4; st.column = 3; ed.refreshAll(); pump (2);
        for (auto [c, p, w] : { std::tuple<int, int, const char*> { 0xE, 0xF8, "OVER 20 MS" }, { 0xE, 0x30, "OVER THIS STEP" }, { 0xE, 0xF0, "NOTHING" }, { prv::kCmdVerb, 0xC2, "FOR 2 LINES" }, { prv::kCmdPtLegacy, 0x31, "GLISSANDO" } }) if (! juce::String (prv::describeCommand (c, (uint8_t) p)).contains (w)) bad.add (juce::String (w) + ": " + prv::describeCommand (c, (uint8_t) p));
        for (const auto& i : prv::tableCommandList (true)) if (i.cmd == prv::kCmdVerb || (i.cmd == 0xE && ((i.param >> 4) == 3 || (i.param >> 4) == 15))) bad.add ("offered in a TABLE, where it does nothing");
        { juce::Image im (juce::Image::ARGB, ed.getWidth(), ed.getHeight(), true); juce::Graphics g (im); ed.paintEntireComponent (g, true); auto f = out.getChildFile ("pw9_fx.png"); f.deleteFile(); juce::FileOutputStream o (f); juce::PNGImageFormat().writeImageToStream (im, o); }
        // what SAVE says, and the older file kept
        const auto f = juce::File::createTempFile (".prv"); { prv::Song old = pr.song; for (auto& b : old.blocks) for (auto& row : b.rows) for (auto& c : row) { if (c.cmd == prv::kCmdVerb || prv::isFadeCommand (c.cmd, c.param)) c.cmd = c.param = 0; } for (auto& i : old.instruments) i.sourcePath.clear(); const auto d = prv::writeSong (old); f.replaceWithData (d.getData(), d.getSize()); if (prv::songFileVersion (f) >= 43) bad.add ("the older file isn't one"); }
        pr.withLock ([&] { for (auto& i : pr.song.instruments) i.sourcePath.clear(); }); ed.writeSongTo (f, false); settle(); for (int k = 0; k < 80 && ! ed.statusText.contains ("FADE OUT"); ++k) pump (3);
        const auto keep = f.getSiblingFile (f.getFileNameWithoutExtension() + " (before fades).prv"); if (! ed.statusText.contains ("FADE OUT") || ! keep.existsAsFile() || prv::songFileVersion (f) != 43) bad.add ("SAVE: " + ed.statusText); keep.deleteFile(); f.deleteFile();
        check (bad.isEmpty(), "EF8 and % typed (one undo step), in the command list once, said in words; a MOD's ~31 can't be typed; not offered in TABLEs; SAVE says the format and keeps the older file" + (bad.isEmpty() ? juce::String() : " - WRONG: " + bad.joinIntoString ("; ")));
    }
