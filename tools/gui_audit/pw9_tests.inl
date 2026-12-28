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
        // (NEW-098, Mac preflight 52283409038) three parts of these pages change by themselves, and did between the two pictures there: the spectrum draws one unbroken line
        // until its first reading; RADIO asks the internet for its stations; the plug-in list looks for plug-ins. So: the first reading waited for, a station and a
        // plug-in of the test's own (nothing asked, nothing looked for). UI2_PLANT_MOVING: without that, as it was on the Mac (must fail)
        const juce::String plant (std::getenv ("UI2_PLANT_MOVING") != nullptr ? std::getenv ("UI2_PLANT_MOVING") : ""); const bool planted = plant == "1", unasked = plant == "live";   // (live: the content changes between the pictures all the same - said, never a failure)
        if (! planted)
        {
            prv_test::addTestPlugins (pr.pluginHost, { { "PRV SYNTH A", true, 560, 200, false } }); ed.synthPage.refreshList();
            prv::RadioStation own; own.uuid = "test"; own.name = "TEST STATION"; own.url = "http://127.0.0.1/none"; own.codec = "MP3"; ed.radioPage.stations = { own };
        }
        const auto song = prv::writeSong (pr.song); const int u = pr.history.undoCount();
        struct P { const char* n; std::function<void()> go; };
        const std::vector<P> pages { { "pattern", [&] { ed.setView (V::Pattern); } }, { "arranger", [&] { ed.setView (V::Pattern); ed.setLane (true); ed.refreshAll(); } }, { "mixer", [&] { ed.setLane (false); ed.setView (V::Mixer); ed.getMixer().showStrips(); } },
            { "effect", [&] { ed.setView (V::Mixer); ed.getMixer().openEffect (prv::trackSlot (0, 0)); } }, { "synth", [&] { st.instrument = 6; ed.setView (V::Engine); } }, { "params", [&] { ed.setView (V::Params); } }, { "sample", [&] { st.instrument = 0; ed.setView (V::SampleEdit); } },
            { "matrix", [&] { ed.setView (V::Matrix); } }, { "table", [&] { ed.setView (V::Table); } }, { "chords", [&] { ed.setView (V::Chords); } }, { "help", [&] { ed.setView (V::Help); } }, { "storage", [&] { ed.setView (V::Storage); } }, { "browser", [&] { ed.setView (V::Browser); } }, { "record", [&] { ed.setView (V::Sample); } }, { "break", [&] { ed.setView (V::Break); } }, { "radio", [&] { ed.setView (V::Radio); } }, { "plugin", [&] { ed.setView (V::Synth); } } };
        const auto warm = tgPalette ("Sandstone_POLAR.json", "SANDSTONE"), light = tgPalette ("Rosewood_light_POLAR.json", "ROSEWOOD LIGHT");
        juce::StringArray moved, notBack, unchanged, blue, restless, missed; int exact = 0;
        // (NEW-098; owner, 28 Dec 2026: what changes by itself must not fail a still picture) what the moving parts show right now: two pictures are held against each other only when it is
        // the same in both. And what still moves with nothing done is left out of the comparison and said - the planted colour below has to be seen in what is left
        auto live = [&] { juce::String o; for (float v : ed.spectrum.ball.cols) o << juce::roundToInt (v * 100.0f) << " "; for (float v : ed.spectrum.ball.peaks) o << juce::roundToInt (v * 100.0f) << " ";
                          o << "|" << ed.radioPage.loading << " " << (int) ed.radioPage.stations.size() << "|" << (pr.pluginHost.isScanning() ? 1 : 0) << pr.pluginHost.scanStatus() << "|" << ed.statusText; return o; };
        using Mask = std::vector<uint8_t>;
        auto differ = [] (const juce::Image& a, const juce::Image& b, const Mask& m, Mask* add) -> juce::Rectangle<int>
        {
            if (a.getBounds() != b.getBounds()) return a.getBounds();
            const juce::Image::BitmapData x (a, juce::Image::BitmapData::readOnly), y (b, juce::Image::BitmapData::readOnly); int x0 = a.getWidth(), y0 = a.getHeight(), x1 = -1, y1 = -1;
            for (int v = 0; v < a.getHeight(); ++v) for (int h = 0; h < a.getWidth(); ++h)
            {
                const size_t at = (size_t) v * (size_t) a.getWidth() + (size_t) h; if (m[at] != 0 || x.getPixelColour (h, v) == y.getPixelColour (h, v)) continue;
                if (add != nullptr) (*add)[at] = 1;
                x0 = std::min (x0, h); x1 = std::max (x1, h); y0 = std::min (y0, v); y1 = std::max (y1, v);
            }
            return x1 < 0 ? juce::Rectangle<int>() : juce::Rectangle<int> (x0, y0, x1 - x0 + 1, y1 - y0 + 1);
        };
        // Original POLAR but for one colour a shade out: the smallest wrong restoration worth the name
        auto wrong = C::originalPolar(); wrong.name = "ONE COLOUR WRONG"; wrong.rgb[(size_t) C::Text] ^= 0x00060000u;
        for (const auto& p : pages)
        {
            const juce::String page (p.n);
            for (int attempt = 0; attempt < 3; ++attempt)
            {
                ed.applyScheme (C::originalPolar()); p.go(); ed.refreshAll(); settle(); pump (15);
                if (planted) { ed.spectrum.ball = {}; ed.radioPage.loading = page == "radio" ? 1 : 0; }
                else for (int k = 0; k < 200 && ((ed.spectrum.isVisible() && ed.spectrum.ball.cols.empty()) || ed.radioPage.loading > 0 || pr.pluginHost.isScanning()); ++k) pump (3);
                Mask mask ((size_t) (ed.getWidth() * ed.getHeight()), 0); const Mask none = mask;
                // still? three pictures with nothing done in between
                const auto b0 = bounds(); const auto s0 = live(); const auto i0 = grab(); if (planted) ed.radioPage.loading = 0;
                juce::Rectangle<int> by; if (! planted) for (int k = 0; k < 2; ++k) { settle(); pump (4); by = by.getUnion (differ (i0, grab(), none, &mask)); }
                for (const auto* s : { &warm, &light })
                {
                    ed.applyScheme (*s); settle(); pump (2); const auto i1 = grab(); if (bounds() != b0) moved.addIfNotAlreadyThere (page + " " + s->name); if (same (i0, i1)) unchanged.addIfNotAlreadyThere (page);
                    { juce::PNGImageFormat png; auto f = out.getChildFile ("pw9_scheme_" + s->name.toLowerCase().replaceCharacter (' ', '_') + "_" + page + ".png"); f.deleteFile(); juce::FileOutputStream o (f); png.writeImageToStream (i1, o); }
                    if (s == &warm) { int n = 0; for (int y = 0; y < i1.getHeight(); y += 2) for (int x = 0; x < i1.getWidth(); x += 2) { const auto c = i1.getPixelAt (x, y); if (c.getSaturation() > 0.45f && c.getBrightness() > 0.35f && std::abs (c.getHue() - 0.54f) < 0.03f) ++n; } if (n > 40) blue.addIfNotAlreadyThere (page + " " + juce::String (n)); }
                }
                ed.applyScheme (C::originalPolar()); settle(); pump (2);
                if (unasked) { ed.stopTimer(); ed.spectrum.ball = {}; ed.radioPage.loading = 1; }
                const auto s2 = live(); const auto i2 = grab(); if (bounds() != b0) moved.addIfNotAlreadyThere (page + " back");
                const auto d = differ (i0, i2, mask, nullptr);
                if (unasked) { ed.radioPage.loading = 0; ed.startTimerHz (60); }
                if (! d.isEmpty() && s0 != s2 && ! planted) { restless.add (page + " at " + d.toString() + ": what it shows changed meanwhile, " + (attempt < 2 ? "taken again" : "NOT JUDGED")); continue; }
                if (! by.isEmpty()) restless.add (page + ": moves by itself at " + by.toString() + ", left out");
                if (! d.isEmpty()) notBack.add (page + " at " + d.toString()); else ++exact;
                ed.applyScheme (wrong); settle(); pump (2); if (differ (i0, grab(), mask, nullptr).isEmpty()) missed.add (page);
                break;
            }
        }
        ed.applyScheme (C::originalPolar()); settle(); if (! restless.isEmpty()) line ("EXTENDED  pw9Scheme, moving content (diagnostic, no gate): " + restless.joinIntoString ("; "));
        // and without any picture: every shade the design is drawn in, resolved, is itself again
        { int off = 0; for (int k = 0; k < C::Roles; ++k) if (C::as (k, C::info (k).original).getARGB() != C::info (k).original || C::resolve (C::info (k).original) != C::info (k).original) ++off; if (off > 0 || C::active) notBack.add (juce::String (off) + " colours of the design itself"); }
        check (missed.isEmpty(), "PLANTED: Original POLAR put back with one colour a shade wrong is seen on every page" + (missed.isEmpty() ? juce::String() : " - NOT SEEN: " + missed.joinIntoString (", ")));
        check (moved.isEmpty() && unchanged.isEmpty(), juce::String ((int) pages.size()) + " pages in two schemes: every colour page changes, and nothing has another size or place" + (moved.isEmpty() ? juce::String() : " - MOVED: " + moved.joinIntoString (", ")) + (unchanged.isEmpty() ? juce::String() : " - THE SAME PICTURE: " + unchanged.joinIntoString (", ")));
        check (notBack.isEmpty(), "Original POLAR again: every page pixel for pixel as it was, and all 89 colours the design's (pictures judged: " + juce::String (exact) + " of " + juce::String ((int) pages.size()) + ")" + (notBack.isEmpty() ? juce::String() : " - NOT: " + notBack.joinIntoString (", ")));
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
    // ---- the review of PW.9 (ChatGPT, 28 Dec 2026): E01, E02, E03 and PB-034
    static float pw9Contrast (juce::uint32 a, juce::uint32 b)
    {
        auto l = [] (juce::uint32 c) { const juce::Colour q (c); auto f = [] (float v) { return v <= 0.04045f ? v / 12.92f : std::pow ((v + 0.055f) / 1.055f, 2.4f); }; return 0.2126f * f (q.getFloatRed()) + 0.7152f * f (q.getFloatGreen()) + 0.0722f * f (q.getFloatBlue()); };
        const float x = l (a), y = l (b); return (std::max (x, y) + 0.05f) / (std::min (x, y) + 0.05f);
    }
    static void pw9Read (const juce::File& out)
    {
        using V = PaulaProcessor::EditorState::View; namespace C = prv::ui::scheme;
        line ("PW.9 REVIEW, E03: WHATEVER THE PALETTE, IT CAN BE READ AND ITS STATES TOLD APART");
        auto at = [] (int k) { return C::as (k, C::info (k).original).getARGB(); };
        auto pairs = [] { std::vector<std::array<int, 3>> v; for (int b : { C::Panel, C::Toolbar, C::Button, C::Field, C::Background, C::Selection, C::ModPanel }) v.push_back ({ C::Text, b, 40 }); for (int b : { C::Grid, C::Beat, C::Cursor, C::Play }) { v.push_back ({ C::Note, b, 40 }); v.push_back ({ C::Volume, b, 30 }); } for (int b : { C::Panel, C::Toolbar, C::Button, C::Field, C::Background }) { v.push_back ({ C::Muted, b, 30 }); v.push_back ({ C::Record, b, 22 }); v.push_back ({ C::Focus, b, 22 }); } return v; };
        // measured here, not by the app's own sum: words on every surface they stand on
        auto unreadable = [&] (bool raw) { juce::StringArray o; for (const auto& p : pairs()) { const auto a = raw ? C::current().rgb[(size_t) p[0]] : at (p[0]), b = raw ? C::current().rgb[(size_t) p[1]] : at (p[1]); if (pw9Contrast (a, b) < (float) p[2] * 0.1f - 0.12f) o.add (juce::String (C::info (p[0]).key) + " on " + C::info (p[1]).key); } return o; };
        juce::StringArray bad;
        for (const char* f : { "Moss", "Sandstone", "Ultraviolet_contrast", "Rosewood_light", "POLAR_original" }) { const auto s = tgPalette ((juce::String (f) + "_POLAR.json").toRawUTF8(), f); C::use (s); if (! C::lifted().isEmpty() || ! C::unmet().isEmpty() || ! unreadable (false).isEmpty()) bad.add (juce::String (f) + ": " + C::lifted().joinIntoString (",") + " / " + C::unmet().joinIntoString (",") + " / " + unreadable (false).joinIntoString (",")); }
        check (bad.isEmpty(), "TG CHROMA's own five are readable as they are: not one colour is changed" + (bad.isEmpty() ? juce::String() : " - WRONG: " + bad.joinIntoString ("; ")));
        // three made hard on purpose, and random ones. Mixed: dark, light and middling surfaces beside each other, so no one ink suits all
        auto hard = [] (const char* name, std::initializer_list<juce::uint32> surfaces, juce::uint32 ink)
        {
            auto s = C::originalPolar(); s.name = name; int n = 0; const std::vector<juce::uint32> c (surfaces);
            for (int k : { C::Background, C::Panel, C::Toolbar, C::Button, C::Field, C::Selection, C::Grid, C::Beat, C::Cursor, C::Play, C::GraphBg, C::ModPanel }) s.rgb[(size_t) k] = 0xff000000u | c[(size_t) (n++) % c.size()];
            for (int k : { C::Text, C::Note, C::Muted, C::Value, C::Volume, C::Record, C::Focus }) s.rgb[(size_t) k] = 0xff000000u | ink;
            return s;
        };
        std::vector<C::Scheme> all { hard ("DARK", { 0x101418, 0x181c22, 0x20262c }, 0x2c3238), hard ("LIGHT", { 0xf4f0e8, 0xe8e2d6, 0xdcd6c8 }, 0xd0c8b8), hard ("MIXED", { 0x101418, 0xf0ece4, 0x808080, 0x402020, 0xc0d0e0 }, 0x7a7a7a) };
        juce::Random rnd (928); for (int i = 0; i < 300; ++i) { auto s = C::originalPolar(); s.name = "RANDOM " + juce::String (i); for (auto& c : s.rgb) c = 0xff000000u | (juce::uint32) rnd.nextInt (0x1000000); all.push_back (s); }
        bad.clear(); int planted = 0, kept = 0;
        for (const auto& s : all)
        {
            C::use (s); if (! unreadable (true).isEmpty()) ++planted; if (C::current().rgb == s.rgb) ++kept;
            const auto u = C::unmet(), w = unreadable (false); if (! u.isEmpty() || ! w.isEmpty()) bad.add (s.name + ": " + u.joinIntoString (",") + " / " + w.joinIntoString (","));
            for (auto [a, b] : { std::pair<int, int> { C::Record, C::Accent }, { C::Record, C::Focus }, { C::Selection, C::Panel }, { C::Cursor, C::Grid }, { C::MeterClip, C::MeterLow }, { C::Muted, C::Text } }) if (at (a) == at (b)) bad.add (s.name + ": " + C::info (a).key + " looks like " + C::info (b).key);
        }
        check (bad.isEmpty() && kept == (int) all.size(), "a dark, a light and a mixed palette with unreadable words, and 300 random ones: every word readable on every surface it stands on, selected, focused, off, recording and clipping apart; the palettes themselves kept as given" + (bad.isEmpty() ? juce::String() : " - WRONG " + juce::String (bad.size()) + ": " + bad.joinIntoString ("; ").substring (0, 400)));
        check (planted == (int) all.size(), "PLANTED: without it, every one of them fails the same reading test (" + juce::String (planted) + " of " + juce::String ((int) all.size()) + ")");
        C::use (C::originalPolar()); juce::StringArray off; for (int k = 0; k < C::Roles; ++k) if (at (k) != C::info (k).original) off.add (C::info (k).key);
        check (off.isEmpty() && C::lifted().isEmpty(), "Original POLAR after all of them: every colour exactly the design's");
        Rig r (22, 1440, 940); auto& ed = *r.ed; for (int k = 0; k < 3; ++k) { ed.applyScheme (all[(size_t) k]); ed.setView (V::Pattern); ed.refreshAll(); pump (2); juce::Image im (juce::Image::ARGB, ed.getWidth(), ed.getHeight(), true); juce::Graphics g (im); ed.paintEntireComponent (g, true); auto f = out.getChildFile ("pw9_read_" + all[(size_t) k].name.toLowerCase() + ".png"); f.deleteFile(); juce::FileOutputStream o (f); juce::PNGImageFormat().writeImageToStream (im, o); }
        ed.applyScheme (C::originalPolar()); C::use (C::originalPolar());
    }
    // E01: a file PW.8 opens is kept before a save it can't open - v43 or older; and only then
    static void pw9Keep()
    {
        line ("PW.9 REVIEW, E01: A SONG FILE PW.8 OPENS IS KEPT BEFORE FADES OR REVERB THROWS GO INTO IT");
        const auto dir = juce::File::createTempFile ("keep"); dir.createDirectory(); juce::StringArray bad;
        auto bytes = [] (const juce::File& f) { juce::MemoryBlock m; f.loadFileAsData (m); return m; };
        auto copies = [&] { return dir.findChildFiles (juce::File::findFiles, false, "* (before *"); };
        for (int kind = 0; kind < 6; ++kind)   // what goes in: fades, throws, both; then the file already has fades; PW.8 data only; an unreadable v43
        {
            const juce::String at = juce::StringArray { "fades", "throws", "both", "already", "no new data", "unreadable" }[kind] + ": ";
            Rig r (22, 1440, 940); auto& ed = *r.ed; auto& pr = *r.proc; auto cell = [&] (int l) -> prv::Cell& { return pr.song.blocks[0].at (l, 2); };
            pr.withLock ([&] { for (auto& i : pr.song.instruments) i.sourcePath.clear(); for (auto& b : pr.song.blocks) for (auto& row : b.rows) for (auto& c : row) if (c.cmd == prv::kCmdVerb || prv::isFadeCommand (c.cmd, c.param)) c.cmd = c.param = 0;
                                 pr.song.instruments[0].sourcePath = "/samples/amen.wav"; if (kind == 3) { cell (1).cmd = 0xE; cell (1).param = 0xF4; } });   // (a sample's folder: v43, and PW.8 opens it)
            const auto f = dir.getChildFile ("SONG.prv"); auto d = prv::writeSong (pr.song); if (kind == 5) { auto* p = static_cast<char*> (d.getData()); std::memset (p + d.getSize() / 2, 0x55, d.getSize() / 3); } f.replaceWithData (d.getData(), d.getSize());
            if (prv::songFileVersion (f) != 43 || (kind < 5 && prv::songFileLevel (f) != (kind == 3 ? prv::kSongLevelPw9 : 43))) bad.add (at + "the file to start from: v" + juce::String (prv::songFileVersion (f)) + ", level " + juce::String (prv::songFileLevel (f)));
            const auto was = bytes (f); auto save = [&] { ed.writeSongTo (f, false); ed.waitForSave(); ed.finishSaving(); settle(); return ed.statusLabel.getText(); };
            pr.withLock ([&] { if (kind == 0 || kind == 2 || kind >= 5) { cell (3).cmd = 0xE; cell (3).param = 0xF8; } if (kind == 1 || kind == 2 || kind == 3) { cell (4).cmd = prv::kCmdVerb; cell (4).param = 0xF0; } if (kind == 4) pr.song.name = "OTHER"; });
            const bool wants = kind < 3 || kind == 5;
            if (wants)
            {
                // the copy fails, or comes out different: nothing is written
                PaulaEditor::backupFaultHook() = [] (const juce::File&) { return true; }; auto s = save(); PaulaEditor::backupFaultHook() = nullptr;
                if (bytes (f) != was || ! copies().isEmpty() || ! s.contains ("NOT SAVED") || ! s.contains ("PW.8")) bad.add (at + "a copy that can't be made: " + s);
                PaulaEditor::backupTamperHook() = [] (const juce::File& k) { juce::MemoryBlock m; k.loadFileAsData (m); static_cast<char*> (m.getData())[m.getSize() - 3] ^= 1; k.replaceWithData (m.getData(), m.getSize()); return false; }; s = save(); PaulaEditor::backupTamperHook() = nullptr;
                if (bytes (f) != was || ! copies().isEmpty() || ! s.contains ("NOT SAVED")) bad.add (at + "a copy that differs: " + s);
            }
            auto s = save(); const auto k = copies();
            if (k.size() != (wants ? 1 : 0)) bad.add (at + juce::String (k.size()) + " copies");
            if (wants && k.size() == 1 && (bytes (k[0]) != was || ! k[0].getFileName().contains (kind == 1 ? "(before reverb throws)" : "(before fades)"))) bad.add (at + "the copy isn't the file as it was: " + k[0].getFileName());
            if (wants && (! s.contains ("WON'T OPEN IN PW.8 OR EARLIER") || (kind != 1 && ! s.contains ("FADE OUT")) || ((kind == 1 || kind == 2) && ! s.contains ("REVERB THROW")))) bad.add (at + "said: " + s);
            if (prv::songFileLevel (f) != (kind == 4 ? 43 : prv::kSongLevelPw9)) bad.add (at + "not saved");
            // later saves of the same song, more of the same in it: no second copy; and the copy opens
            pr.withLock ([&] { if (kind != 4) { cell (6).cmd = 0xE; cell (6).param = 0xF2; } pr.song.name = "LATER"; }); save(); save(); if (copies().size() != (wants ? 1 : 0)) bad.add (at + "a later save made another copy: " + juce::String (copies().size()));
            if (wants && kind != 5 && k.size() == 1) { prv::Song o; juce::String e; const auto m = bytes (k[0]); if (! prv::readSong (m.getData(), m.getSize(), o, e) || prv::songLevel (o) != 43 || o.instruments[0].sourcePath != "/samples/amen.wav") bad.add (at + "the copy doesn't open as the older song: " + e); }
            for (const auto& x : copies()) x.deleteFile(); f.deleteFile();
        }
        dir.deleteRecursively();
        check (bad.isEmpty(), "a v43 song PW.8 opens, saved over with fades, throws or both: one copy byte for byte, named and said for PW.8; the copy failing or differing stops the save; later saves, a file that has them already and an ordinary save make none" + (bad.isEmpty() ? juce::String() : " - WRONG: " + bad.joinIntoString ("; ").substring (0, 700)));
    }
    // E02: the copy is a new instrument with effects of its own; whatever moves the original still moves the original, and only that
    static void pw9CopyFx()
    {
        using namespace prv_test; using V = PaulaProcessor::EditorState::View;
        line ("PW.9 REVIEW, E02: THE COPIED INSTRUMENT'S EFFECTS ARE ITS OWN");
        juce::StringArray bad;
        for (bool earlier : { true, false })
        {
            const juce::String at = earlier ? "a free slot before it: " : "a free slot after it: "; constexpr int src = 5; const int to = earlier ? 2 : 6;
            Rig r (22, 1440, 940); auto& ed = *r.ed; auto& pr = *r.proc; auto& st = pr.editorState; auto& song = pr.song; auto& mx = ed.mixer;
            addTestPlugins (pr.pluginHost, { { "PRV FX A", false, 480, 220, false } });
            pr.withLock ([&] { for (int i = 0; i < prv::kMaxInstruments; ++i) { song.instruments[(size_t) i] = {}; for (auto& x : song.mixer.inst[i]) x = {}; if (i == to || i > 6) continue; if (! earlier && i == 6) continue; auto& in = song.instruments[(size_t) i]; in.name = "I"; for (int k = 0; k < 4000; ++k) in.data.push_back ((int16_t) (k * 7)); }
                                 prv::initFxSlot (song.mixer.inst[src][0], prv::FxType::Drive); prv::initFxSlot (song.mixer.inst[src][2], prv::FxType::Filter); });   // (the third: nothing names it, so only its place could settle whose number it is)
            pr.updateMixerEffects(); st.instrument = src; ed.refreshAll(); ed.instruments.fxOnlyBtn.onClick(); pump (4);
            mx.fxTabBtn[1].onClick(); pump (3); chooseTestEffect (mx, "PRV FX A"); pump (5); const int hs = prv::instrumentSlot (src, 1), bs = prv::instrumentSlot (src, 0);
            auto plug = [&] (int slot) { auto* p = pr.pluginAt (slot); return p != nullptr ? dynamic_cast<TestPlugin*> (&p->instance()) : nullptr; };
            if (plug (hs) == nullptr) { bad.add (at + "the hosted effect didn't load"); continue; }
            // everything that can name an effect or the instrument names the original's
            pr.withLock ([&]
            {
                prv::fxid::ensure (song); const auto bid = song.mixer.slot (bs).fxId, hid = song.mixer.slot (hs).fxId;
                for (auto [slot, id] : { std::pair<int, uint32_t> { bs, bid }, { hs, hid } }) { prv::AutoLane l; l.target = slot; l.param = 0; l.fxId = id; l.points.push_back ({ 0, 0.3f }); song.blocks[0].lanes.push_back (l); }
                prv::ModRoute m; m.target = bs; m.param = 0; m.fxId = bid; song.mixer.mods.mod[0].source = prv::ModSource::Lfo; song.mixer.mods.mod[0].route[0] = m; m.target = hs; m.fxId = hid; song.mixer.instMacro[src][0].route[0] = m;
                auto& in = song.instruments[src]; in.bank.p = std::make_unique<prv::ModBank>(); in.knobs[0].target = prv::kAutoInstrumentBase + src; in.knobs[0].param = 1;
                song.mixer.instMacro[to][3].value = 0.7f;
            });
            ed.refreshAll(); *plug (hs)->gain = 0.83f; plug (hs)->marker = 41;   // (turned in its window since the last save: only the running plug-in knows)
            auto ids = [&] { std::vector<std::pair<int, uint32_t>> v; prv::fxid::eachTarget (std::as_const (song), [&] (int s, uint32_t i) { v.push_back ({ s, i }); }); for (int k = 0; k < prv::kInstInserts; ++k) v.push_back ({ k, song.mixer.inst[src][k].fxId }); return v; };
            const auto wasIds = ids(); const auto was = prv::writeSong (song); auto* const running = plug (hs); const int u = pr.history.undoCount();
            ed.setView (V::SampleEdit); ed.refreshAll(); ed.sampleEditor.setSelection (500, 1500);
            if (! ed.sampleEditor.copyToNewInstrument() || st.instrument != to || pr.history.undoCount() != u + 1) { bad.add (at + "not made in slot " + juce::String (to + 1) + " in one step"); continue; }
            settle(); pump (3); const auto& n = song.instruments[(size_t) to]; const auto* nf = song.mixer.inst[to];
            if (ids() != wasIds) bad.add (at + "a target or an identity of the original changed");
            if (plug (hs) != running || ! juce::approximatelyEqual (running->gain->get(), 0.83f) || running->marker != 41) bad.add (at + "the original's running plug-in was touched");
            if (nf[0].type != prv::FxType::Drive || nf[1].type != prv::FxType::Plugin) bad.add (at + "its effects");
            std::set<uint32_t> seen; for (int i = 0; i < prv::kTotalSlots; ++i) if (song.mixer.slot (i).type != prv::FxType::None && ! seen.insert (song.mixer.slot (i).fxId).second) bad.add (at + "two effects with one identity"); if (nf[0].fxId == 0 || nf[1].fxId == 0) bad.add (at + "a copied effect with none");
            auto* mine = plug (prv::instrumentSlot (to, 1)); if (mine == nullptr || mine == running || ! juce::approximatelyEqual (mine->gain->get(), 0.83f) || mine->marker != 41) bad.add (at + "the copy's plug-in isn't one of its own with the settings it had just now");
            if (n.bank || n.knobs[0].target >= 0 || song.mixer.instMacro[to][3].value != 0.0f || song.mixer.instMacro[to][0].routes() != 0) bad.add (at + "a modulation shared with the original, or left from before");
            // turned apart
            if (mine != nullptr) { *mine->gain = 0.1f; if (! juce::approximatelyEqual (running->gain->get(), 0.83f)) bad.add (at + "the copy's plug-in turns the original's"); *mine->gain = 0.83f; }
            // saved and read: the same targets, the same identities; UNDO: the song as it was
            prv::Song back; juce::String e; const auto now = prv::writeSong (song); if (! prv::readSong (now.getData(), now.getSize(), back, e)) bad.add (at + "read again: " + e);
            else { prv::fxid::ensure (back); std::vector<std::pair<int, uint32_t>> v; prv::fxid::eachTarget (std::as_const (back), [&] (int s, uint32_t i) { v.push_back ({ s, i }); }); for (int k = 0; k < prv::kInstInserts; ++k) v.push_back ({ k, back.mixer.inst[src][k].fxId }); if (v != wasIds || back.mixer.inst[to][1].fxId != nf[1].fxId || back.mixer.inst[to][1].pluginState != nf[1].pluginState) bad.add (at + "saved and read again it isn't the same"); }
            pr.history.undo(); ed.refreshAll(); settle(); if (prv::writeSong (song) != was || ids() != wasIds || plug (hs) != running) bad.add (at + "UNDO isn't the song as it was"); pr.history.redo(); ed.refreshAll(); settle(); if (ids() != wasIds || song.instruments[(size_t) to].data.size() != 1000) bad.add (at + "REDO");
        }
        check (bad.isEmpty(), "into a free slot before and after the original, with a built-in and a hosted effect: its own identities, the hosted one's settings of this moment, nothing that moves the original moved or shared; turned apart; saved, read, UNDO, REDO" + (bad.isEmpty() ? juce::String() : " - WRONG: " + bad.joinIntoString ("; ")));
    }
    // PB-034: what an Audio Unit does when its preset changes - every control reported at once, each value read from the plug-in. A model of it, not Serum
    static void pw9Storm()
    {
        using namespace prv_test;
        line ("PW.9, PB-034: A PLUG-IN THAT REPORTS ALL ITS CONTROLS AT ONCE (AN AUDIO UNIT'S PRESET)");
        Rig r (22, 1440, 940); auto& ed = *r.ed; auto& pr = *r.proc; auto& st = pr.editorState; auto& mx = ed.mixer; TestPlugin::Kind big { "PRV FX MANY", false, 480, 220, false }; big.extra = 500;
        addTestPlugins (pr.pluginHost, { big }); st.instrument = 0; ed.refreshAll(); ed.instruments.fxOnlyBtn.onClick(); pump (4); chooseTestEffect (mx, "PRV FX MANY"); pump (5); const int slot = mx.effectSlot();
        auto* pl = pr.pluginAt (slot); if (pl == nullptr) { check (false, "the test plug-in didn't load"); return; } auto& ps = pl->instance().getParameters();
        ed.recordPluginAutomation(); juce::Random rnd (74); std::vector<float> last ((size_t) ps.size());
        auto storm = [&] (int times) { for (int k = 0; k < times; ++k) for (int i = 0; i < ps.size(); ++i) { last[(size_t) i] = rnd.nextFloat(); ps[i]->setValueNotifyingHost (last[(size_t) i]); } };
        auto timed = [&] { TestParam::reads = 0; TestParam::readMicros = 5; const double t = juce::Time::getMillisecondCounterHiRes(); ed.recordPluginAutomation(); const double ms = juce::Time::getMillisecondCounterHiRes() - t; TestParam::readMicros = 0; return ms; };
        storm (3); const double ms = timed(); const int reads = TestParam::reads.load();
        std::cout << "        502 controls reported three times over: " << reads << " values read back, " << ms << " ms of the window's time (a value: 5 us)" << std::endl;
        check (reads <= 2 * ps.size(), "each control is looked at a set number of times, not once for every other one: " + juce::String (reads) + " reads for " + juce::String (ps.size()) + " controls");
        // one control under the hand is followed as before; a preset doesn't move the list
        juce::StringArray bad; auto target = [&] { return ed.lastTouched; };
        ps[7]->beginChangeGesture(); ps[7]->setValueNotifyingHost (0.4f); ps[7]->endChangeGesture(); ed.recordPluginAutomation(); if (target() != std::pair<int, int> { slot, 7 }) bad.add ("one control moved: the list isn't on it");
        ps[9]->setValueNotifyingHost (0.4f); ps[9]->setValueNotifyingHost (0.6f); ed.recordPluginAutomation(); if (target() != std::pair<int, int> { slot, 9 }) bad.add ("a control moved without saying it was taken hold of");
        storm (1); ed.recordPluginAutomation(); if (target() != std::pair<int, int> { slot, 9 }) bad.add ("a preset moved the list");
        // REC AUTO: the last value of every one is written down
        st.editMode = true; st.recAuto = true; pr.withLock ([&] { pr.player.playSong(); }); r.play (4); if (! pr.player.isPlaying()) bad.add ("not playing"); storm (2); ed.recordPluginAutomation(); int right = 0;
        for (const auto& b : pr.song.blocks) for (const auto& l : b.lanes) if (l.target == slot && l.param >= 0 && l.param < ps.size() && ! l.points.empty()) for (const auto& p : l.points) if (std::abs (p.value - last[(size_t) l.param]) < 0.002f) { ++right; break; }
        if (right != ps.size()) bad.add ("REC AUTO: the last value of " + juce::String (right) + " of " + juce::String (ps.size())); pr.withLock ([&] { pr.player.stop(); }); st.recAuto = false;
        // a real Audio Unit of Apple's with many controls, where there is one (macOS): its settings put back as a preset does. Measured, no gate; it says nothing about Serum
       #if JUCE_MAC
        {
            juce::AudioUnitPluginFormat au; juce::OwnedArray<juce::PluginDescription> d; au.findAllTypesForFile (d, "AudioUnit:Effects/aufx,nbeq,appl");
            if (d.isEmpty()) line ("EXTENDED  PB-034: Apple's N-band equaliser was not found");
            else
            {
                pr.pluginHost.known.addType (*d[0]); pr.withLock ([&] { auto& x = pr.song.mixer.slot (slot); x = {}; x.type = prv::FxType::Plugin; x.pluginKey = prv::PluginHost::keyFor (*d[0]); x.pluginName = d[0]->name.toStdString(); }); pr.updateMixerEffects(); settle(); for (int k = 0; k < 40 && pr.pluginAt (slot) == nullptr; ++k) pump (10);
                if (auto* q = pr.pluginAt (slot); q == nullptr) line ("EXTENDED  PB-034: Apple's N-band equaliser didn't load");
                else { juce::MemoryBlock m; q->instance().getStateInformation (m); pump (10); for (auto* x : q->instance().getParameters()) x->setValue (0.35f); pump (10); ed.lastBurst = {}; const double t = juce::Time::getMillisecondCounterHiRes(); q->instance().setStateInformation (m.getData(), (int) m.getSize()); const double set = juce::Time::getMillisecondCounterHiRes() - t; pump (30); line ("EXTENDED  PB-034 (measured, no gate): " + d[0]->name + ", an Audio Unit with " + juce::String (q->instance().getParameters().size()) + " controls, given its settings (" + juce::String (set, 2) + " ms): " + juce::String (ed.lastBurst.controls) + " controls reported together in " + juce::String (ed.lastBurst.reports) + " reports, worked through in " + juce::String (ed.lastBurst.ms, 2) + " ms"); }
            }
        }
       #endif
        check (bad.isEmpty(), "a control moved by hand is followed, a preset isn't; REC AUTO keeps the last value of every control" + (bad.isEmpty() ? juce::String() : " - WRONG: " + bad.joinIntoString ("; ")));
    }
    // NEW-099: the rule every native window check goes by, on states of our own: what is late is waited for, what is wrong is still caught
    static void windowFactsControls()
    {
        line ("NEW-099: A PLUG-IN WINDOW'S FACTS ARE WAITED FOR; A WINDOW THAT IS REALLY WRONG IS CAUGHT");
        using W = prv_native::WindowState; juce::StringArray bad; juce::String why;
        W good; good.known = good.visible = good.onActiveSpace = good.unobscured = good.appUnobscured = good.inFrontOfApp = true;
        auto run = [&] (const W& first, const W& then, int after) { const double t0 = juce::Time::getMillisecondCounterHiRes(); return windowFacts ([&] { return juce::Time::getMillisecondCounterHiRes() - t0 < after ? first : then; }, why, [] { return juce::String (" (a state of the test's own)"); }, 400.0); };
        W dim = good; dim.unobscured = false; W behind = good; behind.inFrontOfApp = false; W hidden = good; hidden.visible = false; W away = good; away.onActiveSpace = false;
        if (! run (good, good, 0)) bad.add ("a good one");
        if (! run (dim, good, 100)) bad.add ("the notice late"); if (! run (dim, dim, 0)) bad.add ("the notice never came: as on the Mac");
        for (const auto& [w, n] : { std::pair<W, const char*> { behind, "behind the app" }, { hidden, "not shown" }, { away, "on another space" } }) { if (run (w, w, 0)) bad.add (juce::String (n) + ": NOT CAUGHT"); if (! run (w, good, 100)) bad.add (juce::String (n) + " at first, then right"); }
        check (bad.isEmpty(), "late answers waited for; a window behind the app, not shown or on another space fails; the system's \"unobscured\" alone is said, not judged" + (bad.isEmpty() ? juce::String() : " - WRONG: " + bad.joinIntoString ("; ")));
    }
