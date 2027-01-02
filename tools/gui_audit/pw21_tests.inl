// (PW.21) ENV START and OSC PHASE on the synths' own pages: there, whole, over nothing, at every size; a click sets them, one undo step; the protected synths have neither; what MIX says when the song plays the instrument too
    static void pw21Synths (const juce::File& out)
    {
        line ("PW.21. How a new note starts a synth"); using namespace prv; using V = PaulaProcessor::EditorState::View;
        struct S { const char* key; const char* name; }; const S all[] = { { kSubKey, "SUB" }, { kReeseKey, "REESE" }, { kAcidKey, "ACID" }, { kTg101Key, "TG101" }, { kRaveKey, "RAVE" }, { kMorphKey, "MORPH" }, { kPadKey, "PAD" }, { kRomKey, "ROM" }, { kGrainKey, "GRAIN" }, { kHelixKey, "HELIX" }, { kCraftyKey, "CRAFTY" } };
        for (const auto& d : { std::array<int, 2> { 1440, 940 }, { 1180, 743 }, { 1280, 800 }, { 1040, 681 }, { 1680, 1050 } })
        {
            Rig r (22, d[0], d[1]); auto& ed = *r.ed; auto& pr = *r.proc; auto& song = pr.song; juce::StringArray bad; const auto sz = juce::String (d[0]) + "x" + juce::String (d[1]);
            for (const auto& s : all)
            {
                pr.withLock ([&] { makeBuiltin (song.instruments[9], s.key); song.instruments[9].name = s.name; }); pr.editorState.instrument = 9; ed.refreshAll(); ed.setView (V::Engine); ed.refreshAll(); settle(); auto& ep = ed.getEnginePage(); const auto* w = synthstart::whereFor (s.key); const auto& ps = builtinParams (s.key);
                if (! ep.isVisible()) { bad.add (juce::String (s.name) + ": its page isn't up"); continue; }
                for (int which = 0; which < 3; ++which)
                {
                    const int i = w == nullptr ? -1 : which == 0 ? w->env : which == 1 ? w->phase : w->steal; if (i < 0) continue; const auto at = juce::String (s.name) + " " + ps[(size_t) i].name; auto* k = ep.leverFor (i); if (k == nullptr) { bad.add (at + ": no control"); continue; }
                    for (int t = -1; ! k->isVisible() && t < ep.tabCount(); ++t) { if (t < 0) { for (int q = 0; q < 4 && ! k->isVisible(); ++q) { ep.showPage (q); settle(); } } else { ep.tabButton (t)->triggerClick(); settle(); } }
                    if (! k->isVisible()) { bad.add (at + ": on no page"); continue; } const auto b = k->getBounds(); if (b.getWidth() < 30 || b.getHeight() < 30 || ! ep.getLocalBounds().contains (b)) bad.add (at + " at " + b.toString());
                    for (auto* o : ep.getChildren()) if (o != k && o->isVisible() && o->getBounds().reduced (1).intersects (b.reduced (1))) { bad.add (at + " over another"); break; }
                    shotEd (ed, out, "pw21_" + juce::String (s.name) + (which == 2 ? "_steal_" : which ? "_phase_" : "_env_") + sz); if (d[0] != 1440) continue;
                    const auto was = readBuiltinState (song.instruments[9]); k->onPick (k->options.size() - 1); ep.tick(); settle(); auto now = readBuiltinState (song.instruments[9]); const bool set = now[(size_t) i] == (float) (k->options.size() - 1) && k->selected == k->options.size() - 1 && song.usesSynthStart(); now[(size_t) i] = was[(size_t) i]; if (! set || now != was) bad.add (at + ": a click");
                    pr.history.undo(); ed.refreshAll(); settle(); if (readBuiltinState (song.instruments[9]) != was || song.usesSynthStart()) bad.add (at + ": UNDO");
                }
                if (w == nullptr) for (const auto& q : ps) if (std::string (q.name) == "ENV START" || std::string (q.name) == "OSC PHASE") bad.add (juce::String (s.name) + " has it");
            }
            check (bad.isEmpty(), "ENV START and OSC PHASE on nine synths' pages, " + sz + (bad.isEmpty() ? juce::String() : " - WRONG: " + bad.joinIntoString ("; ")));
        }
        {
            // the preview while the song plays the same instrument on another track, its effects shared: said, and gone when it isn't so
            juce::StringArray bad; Rig r (22, 1440, 940); auto& ed = *r.ed; auto& pr = *r.proc; auto& bp = ed.breakPage; auto& song = pr.song; juce::String said; const auto os = bp.onStatus; bp.onStatus = [&] (const juce::String& m) { said << m << "|"; };
            pr.withLock ([&] { labBreak (song.instruments[40]); song.instruments[40].eq.band[0] = { true, true, EqType::HighPass, 200, 0, 0.7f }; auto& b = song.blocks[0]; for (int l = 0; l < b.lines; ++l) for (int t = 0; t < kMaxTracks; ++t) b.at (l, t) = {}; for (int l = 0; l < b.lines; l += 2) b.at (l, 2) = { 37, 41, 0, 0 }; }); pr.editorState.instrument = 40; pr.editorState.block = 0; pr.editorState.track = 4; ed.setView (V::Break); ed.refreshAll(); settle();
            pr.withLock ([&] { pr.player.playBlock (0, 0); }); r.play (40); bp.throughMix = true; bp.playPattern(); waitUntil ([&] { return pr.feed != nullptr; }, 4000.0); r.play (40); bp.tick(); settle(); if (pr.player.uiFeedShared.load() != 2 || ! said.contains ("TRACK 3 PLAYS THIS INSTRUMENT TOO")) bad.add ("not said: " + said); shotEd (ed, out, "pw21_mix_shared");
            pr.withLock ([&] { auto& b = song.blocks[0]; for (int l = 0; l < b.lines; ++l) b.at (l, 2) = {}; }); r.play (700); bp.tick(); if (pr.player.uiFeedShared.load() != -1) bad.add ("still said when the other track has stopped"); bp.stopSound(); bp.onStatus = os;
            check (bad.isEmpty(), "MIX says which track has the instrument's effects while the song plays it there" + (bad.isEmpty() ? juce::String() : " - WRONG: " + bad.joinIntoString ("; ")));
        }
    }
    // (NEW-128) songs with stretched samples through the app's own ways of saving: SAVE AS, SAVE over it, PROJECT FOLDER, COLLECT ALL & SAVE, and each opened again
    static void pw21Stretch (const juce::File&)
    {
        line ("PW.21. Songs with stretched samples, saved"); using namespace prv; juce::StringArray bad; Wp3Room room; Rig r (22, 1440, 940); auto& ed = *r.ed; auto& pr = *r.proc; auto& pc = ed.projects; auto& song = pr.song;
        auto fit = [&] { for (int k = 0; k < 4; ++k) pr.refreshStretches(); }; auto shaOf = [] (const std::vector<int16_t>& v) { return juce::SHA256 (v.data(), v.size() * 2).toHexString(); };
        pr.withLock ([&]
        {
            labBreak (song.instruments[0]); auto& a = song.instruments[0]; a.stretchMode = 1; a.syncLines = 16; a.slices = { 4000, 12000, 30000 }; a.loopStart = 4000; a.loopLength = 20000; a.cutoff = 5000; a.volume = 50;
            labBreak (song.instruments[1]); auto& b = song.instruments[1]; b.dataR = b.data; for (size_t i = 0; i < b.dataR.size(); ++i) b.dataR[i] = (int16_t) (b.dataR[i] / 2); b.stretchMode = 2; b.syncLines = 24; b.stretchSemis = -3; b.name = "STEREO";
            initFxSlot (song.mixer.inst[0][0], FxType::Delay); auto& m = song.mixer.mods.mod[0]; initModulator (m, ModSource::Lfo); m.route[0].target = instrumentSlot (0, 0); m.route[0].param = 1; m.route[0].amount = 0.3f; song.tempo = 168; song.blocks[0].at (0, 0) = { 37, 1, 0, 0 }; song.blocks[0].at (4, 1) = { 37, 2, 0, 0 };
        });
        fit(); struct Want { juce::String src[2][2], now[2]; std::vector<int> slices; juce::MemoryBlock file; } want; for (int i = 0; i < 2; ++i) { const auto& in = song.instruments[(size_t) i]; want.src[i][0] = shaOf (in.stretchSrc.data); want.src[i][1] = shaOf (in.stretchSrc.dataR); want.now[i] = shaOf (in.data); if (in.stretchSrc.empty() || in.data.size() == in.stretchSrc.data.size()) bad.add ("instrument " + juce::String (i + 1) + " isn't stretched"); } want.slices = song.instruments[0].stretchSrc.slices; want.file = writeSong (song);
        auto same = [&] (const juce::String& when)
        {
            fit(); for (int i = 0; i < 2; ++i) { const auto& in = song.instruments[(size_t) i]; if (shaOf (in.stretchSrc.data) != want.src[i][0] || shaOf (in.stretchSrc.dataR) != want.src[i][1]) bad.add (when + ": the original isn't what it was, " + juce::String (i + 1)); if (shaOf (in.data) != want.now[i]) bad.add (when + ": it doesn't play the same, " + juce::String (i + 1)); }
            if (writeSong (song) != want.file) bad.add (when + ": the song isn't the same");
        };
        const auto f = room.at ("stretched.prv"); ed.saveAsChosen (f, false); ed.finishSaving(); settle(); want.file = writeSong (song);   /* (SAVE AS names the song after its file) */ if (! f.existsAsFile() || pr.history.isDirty()) bad.add ("SAVE AS: " + ed.statusText); ed.clearToNewSong(); settle(); ed.loadSongFrom (f); settle(); same ("SAVE AS, opened");
        for (int k = 0; k < 4; ++k) { pr.withLock ([&] { song.name = k % 2 ? "A" : "B"; }); pr.history.markChanged(); ed.saveSong(); ed.finishSaving(); settle(); if (pr.history.isDirty() || ed.projects.sheet.isVisible()) { bad.add ("SAVE " + juce::String (k) + ": " + ed.statusText); break; } want.file = writeSong (song); ed.clearToNewSong(); settle(); ed.loadSongFrom (f); settle(); same ("SAVE " + juce::String (k) + ", opened"); }
        // KEEP PITCH and FIT TO TEMPO as the Break Lab sets them, another tempo, then saved
        pr.withLock ([&] { song.tempo = 150; }); pr.history.markChanged(); fit(); want.now[0] = shaOf (song.instruments[0].data); want.now[1] = shaOf (song.instruments[1].data); want.file = writeSong (song); ed.saveSong(); ed.finishSaving(); settle(); ed.clearToNewSong(); settle(); ed.loadSongFrom (f); settle(); same ("another tempo");
        // the project folder, its saves, and opened again
        pc.makeProjectIn (room.at ("Songs")); waitUntil ([&] { return pc.isProject(); }, 30000); settle(); if (! pc.isProject()) bad.add ("PROJECT FOLDER: not made, " + ed.statusText); else { pr.withLock ([&] { song.name = "PROJECT"; }); pr.history.markChanged(); ed.saveSong(); ed.finishSaving(); settle(); if (pr.history.isDirty()) bad.add ("PROJECT, SAVE: " + ed.statusText); want.file = writeSong (song); const auto pf = pc.current().songFile(); ed.clearToNewSong(); settle(); ed.loadSongFrom (pf); settle(); same ("the project, opened"); }
        // COLLECT ALL & SAVE, and the archive opened
        ed.openStorage (ui::StoragePage::Tab::Archive); pc.askCollect(); waitUntil ([&] { return pc.looked; }, 20000); settle(); pump (30); pc.sheet.mainKey(); settle(); waitUntil ([&] { ed.projects.tick(); return ! pc.collecting() && pc.lastResult.file != juce::File(); }, 120000); settle(); if (! pc.lastResult.ok || ! pc.lastResult.intact || ! pc.lastResult.complete()) bad.add ("COLLECT ALL & SAVE: " + pc.lastResult.why); pc.sheet.escape(); settle();
        if (pc.lastResult.ok) { const auto zip = pc.lastResult.file; want.file = writeSong (song); ed.clearToNewSong(); settle(); pr.history.markSaved(); pc.openArchiveFile (zip); waitUntil ([&] { pc.tick(); return pc.sheet.title() == "OPENED FROM AN ARCHIVE"; }, 120000); settle(); if (pc.sheet.title() != "OPENED FROM AN ARCHIVE") bad.add ("the archive doesn't open: " + pc.sheet.title()); else { pc.sheet.escape(); settle(); same ("the archive, opened"); } }
        check (bad.isEmpty(), "songs with stretched samples: SAVE AS, SAVE four times over, another tempo, PROJECT FOLDER, COLLECT ALL & SAVE, each opened again with the originals, the stretches and every setting" + (bad.isEmpty() ? juce::String() : " - WRONG: " + bad.joinIntoString ("; ")));
    }
    // (NEW-127) GRANULAR: every control at a size that can be read and used, on some page, at every window size with the modulation panel open; where there is room, its pages as they were. And a switch's automation lane steps
    static void pw21Grain (const juce::File& out)
    {
        line ("PW.21. GRANULAR in small windows"); using namespace prv; using V = PaulaProcessor::EditorState::View;
        for (const auto& d : { std::array<int, 2> { 1040, 681 }, { 1180, 743 }, { 1280, 800 }, { 1440, 940 }, { 1680, 1050 } })
        {
            Rig r (22, d[0], d[1]); auto& ed = *r.ed; auto& pr = *r.proc; juce::StringArray bad; const auto sz = juce::String (d[0]) + "x" + juce::String (d[1]); pr.withLock ([&] { makeBuiltin (pr.song.instruments[9], kGrainKey); pr.song.instruments[9].name = "GRAIN"; }); pr.editorState.instrument = 9; ed.refreshAll(); ed.setView (V::Engine); ed.refreshAll(); settle(); auto& ep = ed.getEnginePage(); const auto& ps = builtinParams (kGrainKey); std::vector<int> seen (ps.size(), 0); float least = 1000;
            for (int page : { 0, 1, 3, 4 })
            {
                ep.showPage (page); settle(); if (ep.pageNow() != page) { if (page != 4) bad.add ("page " + juce::String (page) + " isn't there"); continue; } shotEd (ed, out, "pw21_grain_" + sz + "_page" + juce::String (page)); if (! ep.fitsPage()) bad.add ("page " + juce::String (page) + " doesn't fit");
                std::vector<std::pair<juce::Component*, juce::String>> all;
                for (auto& rw : ep.rows) for (juce::Component* c : { (juce::Component*) rw.slider.get(), (juce::Component*) rw.lever.get(), (juce::Component*) rw.number.get(), (juce::Component*) rw.cycle.get() }) if (c != nullptr && c->isVisible()) { seen[(size_t) rw.param] = 1; all.push_back ({ c, ps[(size_t) rw.param].name }); if (! ep.getLocalBounds().contains (c->getBounds())) bad.add (juce::String (ps[(size_t) rw.param].name) + " is outside"); if (c == rw.slider.get() && page != 4) { least = std::min (least, (float) c->getHeight()); if (c->getHeight() < 66) bad.add (juce::String (ps[(size_t) rw.param].name) + " is " + juce::String (c->getHeight()) + " high"); } }
                for (auto& rw : ep.rows) for (auto& c : rw.choices) if (c->isVisible()) { seen[(size_t) rw.param] = 1; if (c->getHeight() < 11) bad.add (juce::String (ps[(size_t) rw.param].name) + "'s choices are " + juce::String (c->getHeight()) + " high"); }
                for (size_t i = 0; i < all.size(); ++i) for (size_t k = i + 1; k < all.size(); ++k) if (all[i].first->getBounds().reduced (1).intersects (all[k].first->getBounds().reduced (1))) bad.add (all[i].second + " over " + all[k].second);
            }
            ep.showPage (0); settle(); auto& key = ep.pageBtn[3]; const bool own = key.isVisible(); if (own) { if (! ep.getLocalBounds().contains (key.getBounds())) bad.add ("the SOURCE key is outside"); key.triggerClick(); settle(); if (ep.pageNow() != 4 || ep.waveArea.isEmpty()) bad.add ("the SOURCE key doesn't open it"); ep.showPage (0); settle(); } if (own == ! ep.waveArea.isEmpty()) bad.add ("the sound and its SOURCE: " + juce::String (own ? "twice" : "nowhere")); if (own != (d[1] == 681)) std::printf ("     %s: the sound %s\n", sz.toRawUTF8(), own ? "on a page of its own" : "above every page"); if (own && d[1] >= 940) bad.add ("there is room, and the sound isn't above every page");
            const auto vals = readBuiltinState (pr.song.instruments[9]); for (size_t i = 0; i < ps.size(); ++i) if (! seen[i] && (int) i != grain::SampleSlot && (int) i != grain::Table && std::string (ps[i].name) != "SLOT") bad.add (juce::String (ps[i].name) + " is on no page");
            check (bad.isEmpty(), "GRANULAR, " + sz + ": every control on a page, to be read and used (the lowest " + juce::String (least, 0) + " high)" + (bad.isEmpty() ? juce::String() : " - WRONG: " + bad.joinIntoString ("; ")));
        }
        {
            juce::StringArray bad; Rig r (22, 1440, 940); auto& ed = *r.ed; auto& pr = *r.proc; auto& song = pr.song; pr.withLock ([&] { makeBuiltin (song.instruments[9], kSubKey); }); pr.editorState.instrument = 9; ed.refreshAll(); ed.setView (V::Pattern); const int sw = synthstart::whereFor (kSubKey)->env; if (! ed.automation.show (kAutoInstrumentBase + 9, sw)) bad.add ("no lane for it"); settle(); if (ed.automation.valueText (0.0f) != "AS NOW" || ed.automation.valueText (0.5f) != "FROM ZERO") bad.add ("it reads " + ed.automation.valueText (0.5f));
            const auto& l = ed.automation.laneForEdit ("ADD POINT", false); if (l.shape != AutoShape::Points) bad.add ("its lane isn't POINTS"); ed.automation.show (kAutoInstrumentBase + 9, 3); const auto& k = ed.automation.laneForEdit ("ADD POINT", false); if (k.shape == AutoShape::Points) bad.add ("another control's lane is"); if (! song.usesSynthStart()) bad.add ("the song isn't marked");
            check (bad.isEmpty(), "ENV START's automation lane steps from choice to choice by name; other lanes as they were" + (bad.isEmpty() ? juce::String() : " - WRONG: " + bad.joinIntoString ("; ")));
        }
    }
