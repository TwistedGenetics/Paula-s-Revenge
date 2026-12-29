    // Item 34: TWISTED DRUM LAB in the app - with real clicks, drags and files, on its page as the owner approved it
    static void drumLab (const juce::File& out)
    {
        using V = PaulaProcessor::EditorState::View; using namespace prv;
        line ("ITEM 34: TWISTED DRUM LAB");
        juce::StringArray bad; auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("prv_drumlab_ui"); dir.deleteRecursively(); dir.createDirectory();
        auto shot = [&] (juce::Component& ed, const juce::String& name) { if (out == juce::File()) return; auto img = ed.createComponentSnapshot (ed.getLocalBounds()); auto f = out.getChildFile (name + ".png"); f.deleteFile(); juce::FileOutputStream os (f); juce::PNGImageFormat().writeImageToStream (img, os); };
        static const char* const names[8] = { "KICK", "SNARE", "GHOST SNARE", "CLOSED HAT", "OPEN HAT", "RIDE", "SHAKER", "RIM" }; juce::StringArray files;
        for (int k = 0; k < 8; ++k) { Instrument in; juce::Random g (k); const int n = 3000 + 1500 * k; for (int i = 0; i < n; ++i) in.data.push_back ((int16_t) (20000 * std::exp (-i / (400.0 + 150 * k)) * (k % 3 == 0 ? std::sin (i * 0.02 * (k + 1)) : g.nextDouble() * 2 - 1))); in.rate = 22050; juce::String e; const auto f = dir.getChildFile (juce::String (names[k]) + ".wav"); writeInstrumentWav (in, f, e); files.add (f.getFullPathName()); }
        Rig r (22, 1600, 1000); RealWindow w (r); auto& ed = *r.ed; auto& pr = *r.proc; auto& lab = ed.getDrumLab(); auto& song = pr.song; const int ins = 30;
        auto menu = [&] (int pick, std::function<void()> f) { auto& h = prv::ui::menuHook(); const auto was = h; h = [pick] (const juce::String&, const juce::StringArray&, std::function<void (int)> go) { go (pick); }; f(); h = was; settle(); };
        pr.editorState.instrument = ins; ed.refreshAll(); ed.makeBuiltinSynth (kDrumLabKey); settle(); pump (10);
        if (! lab.isVisible() || ed.getEnginePage().isVisible() || lab.kit() == nullptr || pr.labAt (ins) == nullptr) { bad.add ("the instrument isn't made, or its page isn't up"); check (false, "DRUM LAB: " + bad.joinIntoString ("; ")); return; }
        auto& b = *lab.body; auto kit = [&]() -> DrumKit& { return *lab.kit(); };
        auto onBody = [&] (juce::Point<float> p) { lab.view.setViewPosition (0, juce::jlimit (0, std::max (0, b.getHeight() - lab.view.getHeight()), (int) p.y - lab.view.getHeight() / 2)); return ed.getLocalPoint (&b, p); };
        auto press = [&] (juce::Component& c) { w.click (onBody (c.getBounds().toFloat().getCentre())); settle(); };
        // files dropped from Finder: a lane each, from the lane under the pointer
        { const auto p = lab.getLocalPoint (&b, b.nameBox (0).getCentre()).toInt(); lab.filesDropped (files, p.x, p.y); }
        for (int k = 0; k < 8; ++k) if (! kit().laneUsed (k) || juce::String (kit().song.instruments[(size_t) k].name) != names[k]) bad.add ("dropped file " + juce::String (k + 1));
        // steps: click on, click off, drag for velocity; UNDO each
        w.click (onBody (b.cell (0, 0).getCentre())); if (kit().pattern[0].at (0, 0).vel != 100) bad.add ("a click doesn't put a step in"); w.t += 900; w.click (onBody (b.cell (0, 0).getCentre())); if (kit().pattern[0].at (0, 0).on()) bad.add ("a second click doesn't take it out");
        w.t += 900; { const auto c = onBody (b.cell (1, 4).getCentre()); w.drag (c, c.translated (0, 40)); } if (const int v = kit().pattern[0].at (1, 4).vel; v < 20 || v > 60) bad.add ("dragging down: velocity " + juce::String (v));
        if (kit().song.blocks[0].at (4, 1).note == 0) bad.add ("the step isn't in what plays"); pr.history.undo(); ed.refreshAll(); lab.refresh(); if (kit().pattern[0].at (1, 4).on()) bad.add ("UNDO of a drag"); pr.history.redo(); lab.refresh(); if (! kit().pattern[0].at (1, 4).on()) bad.add ("REDO");
        // a rolling pattern as the approved design shows it
        auto put = [&] (int l, int s, int v, int hits = 1, int pitch = 0) { lab.edit ("STEP", false, [=] (DrumKit& q) { auto& t = q.pattern[0].at (l, s); t = {}; t.vel = (uint8_t) v; t.hits = (uint8_t) hits; t.pitch = (int8_t) pitch; q.compile (0); }); };
        lab.edit ("CLEAR", false, [] (DrumKit& q) { for (auto& t : q.pattern[0].steps) t = {}; q.compile (0); });
        for (int bar = 0; bar < 2; ++bar) { const int o = bar * 16; for (int s : { 0, 10 }) put (0, o + s, 118); for (int s : { 4, 12 }) put (1, o + s, 120); for (int s : { 7, 9, 15 }) put (2, o + s, 45); for (int s = 0; s < 16; s += 2) put (3, o + s, s % 4 == 0 ? 95 : 65); put (4, o + 14, 80); put (6, o + 3, 50); } put (3, 30, 90, 3); put (1, 28, 100, 1, -3);
        lab.pickStep (3, 14); settle(); shot (ed, "drumlab_1600");
        // the step panel: a command out of its menu
        menu (3, [&] { press (b.command); }); if (kit().pattern[0].at (3, 14).cmd == 0) bad.add ("the step's command"); 
        // M, S
        w.click (onBody (b.keyBox (3, 0).getCentre())); if (kit().mute != 8) bad.add ("M"); w.t += 900; w.click (onBody (b.keyBox (3, 0).getCentre())); if (kit().mute != 0) bad.add ("M off");
        // patterns: another picked, pasted into, duplicated; a longer one, a shorter one asked about first
        press (b.copy); press (b.bank[1]); if (lab.patternNow() != 1) bad.add ("pattern 2 picked"); press (b.paste); if (! (kit().pattern[1] == kit().pattern[0])) bad.add ("PASTE"); menu (0, [&] { press (b.more); }); if (! (kit().pattern[2] == kit().pattern[1]) || lab.patternNow() != 2) bad.add ("DUPLICATE");
        press (b.bars[2]); if (kit().pattern[2].bars != 4) bad.add ("4 BARS"); lab.edit ("STEP", false, [] (DrumKit& q) { q.pattern[2].at (0, 40).vel = 90; q.compile (2); }); menu (1, [&] { press (b.bars[1]); }); if (kit().pattern[2].bars != 4) bad.add ("shortened though CANCEL was pressed"); menu (0, [&] { press (b.bars[1]); }); if (kit().pattern[2].bars != 2) bad.add ("2 BARS");
        menu (2, [&] { press (b.change); }); if (kit().change != DrumChange::PatternEnd) bad.add ("WHEN PATTERNS CHANGE");
        // it plays, and shows what plays and what waits
        auto level = [&] (int blocks) { juce::AudioBuffer<float> buf (2, 480); juce::MidiBuffer m; float pk = 0; for (int i = 0; i < blocks; ++i) { buf.clear(); pr.processBlock (buf, m); pk = std::max (pk, buf.getMagnitude (0, 480)); } return pk; };
        lab.showPattern (0); lab.play(); if (level (60) < 0.01f) bad.add ("PLAY is silent"); lab.tick(); auto* sy = pr.labAt (ins); if (sy->uiPattern != 0 || sy->uiStep < 0) bad.add ("what plays isn't shown"); lab.showPattern (1); level (3); lab.tick(); if (sy->uiQueued != 1) bad.add ("a pattern asked for doesn't wait"); shot (ed, "drumlab_playing"); level (400); if (sy->uiPattern != 1) bad.add ("it never takes over"); lab.stop(); level (20); if (sy->uiPattern != -1) bad.add ("STOP");
        // the lane's knobs, loop, EQ and effects; the effect is really made
        lab.showPattern (0); lab.pick (1); b.dial[dpCutoff]->setValue (0.6f, true); if (kit().song.instruments[1].filter == FilterType::Off) bad.add ("CUTOFF"); press (b.tab[1]); b.dial[5]->setValue (0.75f, true); if (std::abs (kit().song.instruments[1].eq.band[1].gain - 9) > 0.5f) bad.add ("EQ"); press (b.loopOn); if (! kit().song.instruments[1].isLooped()) bad.add ("LOOP"); press (b.loopOn); shot (ed, "drumlab_loop_eq");
        press (b.tab[2]); menu (5, [&] { press (b.slot[0]); }); if (kit().song.mixer.inst[1][0].type != (FxType) 5 || pr.labAt (ins)->mixer().effectAt (instrumentSlot (1, 0)) == nullptr) bad.add ("an effect on a lane"); shot (ed, "drumlab_effects"); pr.history.undo(); pr.updateMixerEffects(); level (40); pr.collectFadedEffects(); lab.refresh(); if (kit().song.mixer.inst[1][0].type != FxType::None) bad.add ("UNDO of an effect"); press (b.tab[0]);
        // a lane's EQ, loop and effect knobs take the same modulation and envelopes; another effect in the slot takes them away with it, in one undo step
        {
            lab.pick (1); lab.edit ("EFFECT", false, [] (DrumKit& q) { initFxSlot (q.song.mixer.inst[1][1], FxType::Filter); }, true); lab.pickEffect (1); lab.showTab (2); int k = 0; while (k < b.kDials && ! b.canMove (k)) ++k; juce::String said;
            if (k == b.kDials || ! prv::ui::mapBankSource (pr, ins, 0, b.autoTarget(), b.autoParam (k), 0.3f, b.autoName (k), &said)) bad.add ("LFO on a lane's effect: " + said);
            AutoLane al; al.target = b.autoTarget(); al.param = b.autoParam (k); al.points.push_back ({ 0, 0.5f }); song.blocks[0].lanes.push_back (al); lab.tick(); if (b.dial[k]->modHi < 0) bad.add ("the effect's knob shows no modulation"); if (laneEffectMoves (song, ins, 1, 1, false) != 2) bad.add ("what moves the effect isn't counted");
            const auto was = writeSong (song); b.setFx (1, [] (FxSlot& f) { f = FxSlot {}; initFxSlot (f, FxType::Drive); }, true); if (laneEffectMoves (song, ins, 1, 1, false) != 0) bad.add ("the old effect's modulation stays on the new one"); pr.history.undo(); pr.updateMixerEffects(); lab.refresh(); if (writeSong (song) != was) bad.add ("UNDO of another effect");
            song.blocks[0].lanes.clear(); lab.showTab (1); if (! b.canMove (3) || b.canMove (0)) bad.add ("which LOOP / EQ knobs take modulation"); b.dial[3]->setValue (0.75f, true); if (std::abs (kit().song.instruments[1].eq.band[0].gain - 9) > 0.2f) bad.add ("LOW GAIN"); lab.edit ("OFF", false, [] (DrumKit& q) { q.song.mixer.inst[1][1] = FxSlot {}; }, true); lab.showTab (0);
        }
        // a real VST3 on a lane: loaded, heard, its window, its settings saved with the song, in a bounce, gone with UNDO
        if (const auto tp = realTestPlugins(); tp.empty()) bad.add ("the test plug-in isn't there");
        else
        {
            for (auto& x : tp) pr.pluginHost.known.addType (x);
            const auto d = [&] { for (auto& x : tp) if (! x.isInstrument) return x; return tp.front(); }(); const auto key = PluginHost::keyFor (d); lab.pick (0); lab.showTab (2); lab.pickEffect (0);
            b.setFx (0, [&] (FxSlot& f) { f = FxSlot {}; f.type = FxType::Plugin; f.pluginKey = key; f.pluginName = d.name.toStdString(); }, true); auto* pe = pr.lanePluginAt (ins, 0, 0);
            if (pe == nullptr) bad.add ("the plug-in isn't loaded on the lane: " + ed.statusText);
            else
            {
                pe->instance().getParameters()[0]->setValue (0.25f); shot (ed, "drumlab_plugin"); press (b.plugWindow); if (pr.pluginHost.windowFor (pe->instance()) == nullptr) bad.add ("its window doesn't open");
                {   // its five dials: learned, moved by the instrument's LFO from the parameter's own value, saved with the song; another parameter on the dial takes the movement over
                    auto& pl = b.plugList; const int t = kAutoInstrumentBase + ins, par = dpFx; auto ps = pe->instance().getParameters(); auto route = [&] () -> const ModRoute* { for (const auto& r : prv::ui::allRoutesOn (song, t, par)) return &prv::ui::bankOf (song, r.bank)->src[r.source].route[r.route]; return nullptr; };
                    if (! pl.isVisible() || ! b.plugWindow.isVisible()) bad.add ("its dials aren't there"); if (! pl.rowMenuItems (0).empty()) bad.add ("a parameter on no dial offers modulation");
                    pl.assignDial (0, 0); pl.tickLearn(); juce::String said; if (pl.dialParameter (0) != 0 || std::abs (pl.dial (0).value - 0.25f) > 0.01f) bad.add ("the dial isn't its parameter"); if (pl.rowMenuItems (0).empty()) bad.add ("its dial offers no modulation");
                    if (! prv::ui::mapBankSource (pr, ins, 0, t, par, 0.3f, "LANE 1 PLUG-IN", &said) || route() == nullptr || std::abs (route()->base - 0.25f) > 0.01f) bad.add ("LFO on the dial: " + said); pl.tickLearn(); if (pl.dial (0).modHi < 0) bad.add ("the plug-in's dial shows no modulation"); shot (ed, "drumlab_plugin_dials");
                    const auto dm = writeSong (song); auto db = std::make_unique<Song>(); juce::String de; if (! readSong (dm.getData(), dm.getSize(), *db, de) || drumLaneDial (*db->instruments[(size_t) ins].kit.get(), 0, par) == nullptr || drumLaneDial (*db->instruments[(size_t) ins].kit.get(), 0, par)->index != 0) bad.add ("the dial isn't saved " + de);
                    int undos = 2; if (ps.size() > 1) { ps[1]->setValue (0.75f); pl.assignDial (0, 1); ++undos; if (route() == nullptr || std::abs (route()->base - ps[1]->getValue()) > 0.01f || std::abs (ps[0]->getValue() - 0.25f) > 0.01f) bad.add ("another parameter on the dial"); }
                    pl.setListShown (true); shot (ed, "drumlab_plugin_list"); pl.setListShown (false); for (int k = 0; k < undos; ++k) pr.history.undo(); pr.updateMixerEffects(); lab.refresh(); pe = pr.lanePluginAt (ins, 0, 0); if (pe == nullptr || route() != nullptr || pl.dialParameter (0) != -1) bad.add ("UNDO of the dials"); if (pe != nullptr) pe->instance().getParameters()[0]->setValue (0.25f);
                }
                if (pe != nullptr) { pr.capturePluginStates(); const auto sm = writeSong (song); auto back = std::make_unique<Song>(); juce::String e; if (! readSong (sm.getData(), sm.getSize(), *back, e) || back->instruments[(size_t) ins].kit.get()->song.mixer.inst[0][0].pluginState.empty()) bad.add ("its settings aren't saved " + e);
                prv::ui::HeldPlugins held; std::vector<juce::String> out2; std::function<std::unique_ptr<Effect> (int, const FxSlot&, double)> f1; std::function<std::unique_ptr<PluginSynth> (int, const Instrument&, double)> f2; prv::ui::holdPlugins (held, *back, 48000, pr.pluginFactory(), pr.synthFactory(), out2, f1, f2);
                if (held.fx.size() != 1 || ! out2.empty()) bad.add ("a render doesn't hold the lane's plug-in"); else { if (std::abs (dynamic_cast<PluginEffect*> (held.fx.begin()->second.get())->instance().getParameters()[0]->getValue() - 0.25f) > 0.01f) bad.add ("a render's copy has other settings"); auto rs = f2 (ins, back->instruments[(size_t) ins], 48000); auto* rl = dynamic_cast<DrumLabSynth*> (rs.get()); if (rl == nullptr || rl->mixer().effectAt (instrumentSlot (0, 0)) == nullptr) bad.add ("a render plays the lane without its plug-in"); }
                pr.history.undo(); pr.updateMixerEffects(); lab.refresh(); if (pr.lanePluginAt (ins, 0, 0) != nullptr) bad.add ("UNDO leaves the plug-in"); }
            }
            lab.showTab (0);
        }
        // the instrument's own LFO on a lane's knob: the same modulation as every other control's
        { juce::String said; if (! prv::ui::mapBankSource (pr, ins, 0, kAutoInstrumentBase + ins, 1 * kDrumLaneParams + dpCutoff, 0.3f, "LANE 2 CUTOFF", &said)) bad.add ("LFO on a lane: " + said); lab.pick (1); lab.tick(); if (b.dial[dpCutoff]->modHi < 0) bad.add ("the knob shows no modulation"); shot (ed, "drumlab_modulation"); pr.history.undo(); lab.refresh(); }
        // a pattern dragged into a track: one note; asked before one is replaced; UNDO; a double-click brings the page back on that pattern
        {
            pr.editorState.block = 0; const auto from = onBody (b.bank[1].getBounds().toFloat().getCentre()); auto& pe = ed.getPattern(); int l = 0, t = 0, c = 0; juce::Point<float> to; bool found = false;
            pe.setBounds (lab.getBounds()); for (int y = 120; y < pe.getHeight() - 20 && ! found; y += 6) for (int x = 60; x < pe.getWidth() - 20 && ! found; x += 12) if (pe.cellAt ({ (float) x, (float) y }, l, t, c) && t == 2 && song.blocks[0].at (l, t).isEmpty()) { found = true; to = ed.getLocalPoint (&pe, juce::Point<float> ((float) x, (float) y)); }
            ed.resized(); if (! found) bad.add ("no empty cell to drop on"); w.drag (from, to, 12); settle(); int at = -1; for (int k = 0; k < song.blocks[0].lines; ++k) if (song.blocks[0].at (k, 2).instr == ins + 1) at = k; if (at < 0 || song.blocks[0].at (at, 2).note != 38) bad.add ("the drag puts no note there (" + ed.statusText + ")");
            else { if (! lab.isVisible()) bad.add ("the page isn't back after the drop"); ed.dropDrumPattern (2, 0, at, 2, false); settle(); if (! ed.getChoice().isVisible()) bad.add ("a note is replaced without asking"); else ed.getChoice().choose (1); settle(); if (song.blocks[0].at (at, 2).note != 38) bad.add ("CANCEL replaced it"); pr.history.undo(); if (! song.blocks[0].at (at, 2).isEmpty()) bad.add ("UNDO of the drop"); pr.history.redo();
                   ed.setView (V::Pattern); pr.editorState.line = at; ed.refreshAll(); pe.onOpenDrumLab (ins, 1); settle(); if (! lab.isVisible() || lab.patternNow() != 1) bad.add ("opening it from its note"); }
        }
        // written out as tracks: what it needs is said first; every lane its track and instrument; UNDO takes all of it back
        {
            lab.showPattern (0); lab.showExport (DrumExport::SeparateTracks); const auto before = writeSong (song); if (b.plan.lanes.size() != 6) bad.add ("the plan has " + juce::String ((int) b.plan.lanes.size()) + " lanes"); lab.view.setViewPosition (0, b.getHeight()); shot (ed, "drumlab_export");
            if (! b.plan.ok && b.addTracks.isVisible()) press (b.addTracks); if (! b.plan.ok && b.longer.isVisible()) press (b.longer); if (! b.plan.ok && b.agree.isVisible()) press (b.agree); if (! b.plan.ok) { juce::String y; for (auto& s : b.plan.why) y << s << " / "; bad.add ("can't be exported: " + y); }
            else { const auto pl = b.plan; press (b.go); int hits = 0; for (size_t k = 0; k < pl.lanes.size(); ++k) for (int s = 0; s < 32; ++s) hits += song.blocks[(size_t) song.safeBlock (pr.editorState.block)].at (s, pl.tracks[k]).instr == pl.instruments[k] + 1; if (hits != 34) bad.add ("hits written: " + juce::String (hits)); if (! lab.kit()->laneUsed (0)) bad.add ("the kit is gone"); pr.history.undo(); pr.updateMixerEffects(); lab.refresh(); if (writeSong (song) != before) bad.add ("UNDO of the export leaves something"); }
        }
        // as audio: into an instrument, and a file a lane
        {
            auto wait = [&] { for (int k = 0; k < 600 && lab.rendering(); ++k) { pump (10); lab.tick(); } }; const int slot = firstFreeInstrument (song); if (! lab.startAudio (0)) bad.add ("BOUNCE doesn't start: " + ed.statusText); wait(); if (slot < 0 || ! song.instruments[(size_t) slot].hasData()) bad.add ("BOUNCE: " + ed.statusText);
            if (! lab.startAudio (2, dir.getChildFile ("LOOP.wav"))) bad.add ("STEMS don't start"); wait(); if (lab.stemsWritten != 6 || dir.findChildFiles (juce::File::findFiles, false, "LOOP *.wav").size() != 6) bad.add ("stems: " + ed.statusText); lab.startAudio (2, dir.getChildFile ("LOOP.wav")); wait(); if (! ed.statusText.contains ("ALREADY")) bad.add ("stems over files already there: " + ed.statusText);
        }
        // saved and opened: the same song; a file earlier builds open is kept
        { auto sm = writeSong (song); auto back = std::make_unique<Song>(); juce::String e; if (! readSong (sm.getData(), sm.getSize(), *back, e)) bad.add ("doesn't open again: " + e); else if (writeSong (*back) != sm) bad.add ("saved, opened and saved again differs"); if (songLevel (song) != kSongLevelDrumLab) bad.add ("its level"); }
        // saved over a file PW.10 opens: that file is kept beside it, byte for byte, once
        {
            auto older = std::make_unique<Song> (song); older->instruments[(size_t) ins] = Instrument {}; const auto f = dir.getChildFile ("OLDER.prv"); const auto was = writeSong (*older); f.replaceWithData (was.getData(), was.getSize());
            for (int k = 0; k < 2; ++k) { ed.startSaving (f, PaulaEditor::Changed::Ignore); ed.waitForSave(); ed.finishPendingSave(); }
            const auto kept = dir.findChildFiles (juce::File::findFiles, false, "OLDER*(before*.prv"); juce::MemoryBlock b1; if (kept.size() == 1) kept[0].loadFileAsData (b1); if (kept.size() != 1 || b1 != was || ! kept[0].getFileName().contains ("Drum Lab")) bad.add ("the older file: " + juce::String (kept.size()) + " kept; " + ed.statusText);
            auto back = std::make_unique<Song>(); juce::String e; juce::StringArray notes; if (! loadSongFile (f, *back, e, notes) || ! back->usesDrumLab()) bad.add ("the file saved: " + e);
        }
        // other sizes: nothing over the edge
        for (const auto& [ww, hh] : { std::pair<int, int> { 1280, 800 }, { 1920, 1160 } }) { ed.setSize (ww, hh); settle(); lab.refresh(); lab.view.setViewPosition (0, 0); for (auto* c : b.getChildren()) if (c->isVisible() && ! b.getLocalBounds().contains (c->getBounds())) bad.add (juce::String (ww) + ": a control over the edge at " + c->getBounds().toString()); shot (ed, "drumlab_" + juce::String (ww)); }
        dir.deleteRecursively();
        check (bad.isEmpty(), "made from SYNTHS; files dropped on lanes; steps, velocity, M / S, patterns, lengths, commands; it plays and shows it; knobs, loop, EQ, effects, the instrument's LFO; dragged into a track, opened from its note; tracks, bounce and stems; saved and opened; UNDO; three window sizes"
               + (bad.isEmpty() ? juce::String() : " - WRONG: " + bad.joinIntoString ("; ")));
    }
