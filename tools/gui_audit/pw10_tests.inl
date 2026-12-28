    // PW.10, item 25: the animated logo
    static void pw10Logo (const juce::File& out)
    {
        using V = PaulaProcessor::EditorState::View; namespace C = prv::ui::scheme; using L = prv::ui::LogoMark;
        line ("PW.10, ITEM 25: THE ANIMATED LOGO");
        const bool had = L::wanted(); L::setWanted (false); juce::StringArray bad;
        {
            Rig r (22, 1440, 940); auto& ed = *r.ed; auto& pr = *r.proc; ed.setView (V::Pattern); ed.refreshAll(); settle(); pump (30); ed.stopTimer(); ed.logoCheckHook = true;
            auto grab = [&] { ed.setStatus ("-"); juce::Image im (juce::Image::ARGB, ed.getWidth(), ed.getHeight(), true); juce::Graphics g (im); ed.paintEntireComponent (g, true); return im; };
            auto differ = [] (const juce::Image& a, const juce::Image& b) { juce::Rectangle<int> d; for (int y = 0; y < a.getHeight(); ++y) for (int x = 0; x < a.getWidth(); ++x) if (a.getPixelAt (x, y) != b.getPixelAt (x, y)) d = d.getUnion ({ x, y, 1, 1 }); return d; };
            const auto i0 = grab(); for (int k = 0; k < 60; ++k) ed.tickLogo(); if (ed.logoMark.isVisible() || ed.logoMark.paints != 0 || ed.logoMark.phase != 0) bad.add ("off to begin with, yet something runs");
            auto run = [&] (double ms) { for (int k = 0; k < 9; ++k) { ed.logoCheck = 0; ed.tickLogo(); } ed.logoMark.tick (false, 0); const double p = ed.logoMark.phase; ed.logoMark.tick (true, 1000.0); for (double t = 50; t <= ms; t += 50) ed.logoMark.tick (true, 1000.0 + t); return ed.logoMark.phase - p; };
            ed.setAnimatedLogo (true); if (! ed.logoMark.isVisible() || ! L::wanted()) bad.add ("ON doesn't show it");
            if (std::abs (run (2000) - 0.25) > 1e-6) bad.add ("two seconds aren't a quarter of a passage");
            const auto place = ed.logoMark.getBounds(); int seen = 0;
            for (const auto& s : { C::originalPolar(), tgPalette ("Sandstone_POLAR.json", "SANDSTONE") })
            {
                ed.applyScheme (s); ed.setAnimatedLogo (false); const auto still = grab(); ed.setAnimatedLogo (true);
                for (int k = 0; k < 16; ++k)
                {
                    ed.logoMark.phase = k * 0.5 + 0.1; const auto d = differ (still, grab()); if (! d.isEmpty()) ++seen; if (! place.contains (d) && ! d.isEmpty()) bad.add ("drawn outside the mark: " + d.toString());
                    if (k < 8) { auto big = grab().getClippedImage (place.expanded (4)).rescaled (place.getWidth() * 8, place.getHeight() * 8); auto f = out.getChildFile ("pw10_logo_" + juce::String (s.name.isEmpty() ? "polar" : "sandstone") + "_" + juce::String (k) + ".png"); f.deleteFile(); juce::FileOutputStream o (f); juce::PNGImageFormat().writeImageToStream (big, o); }
                }
                // the outline is the still one's: the same pixels are inked, whatever their colour
                ed.logoMark.phase = 0; if (! differ (still, grab()).isEmpty()) bad.add ("between passages it isn't the still mark: " + differ (still, grab()).toString());
            }
            if (seen != 32) bad.add ("the band is seen in " + juce::String (seen) + " of 32 places");
            ed.applyScheme (C::originalPolar());
            ed.setAnimatedLogo (false); if (const auto d = differ (i0, grab()); ! d.isEmpty()) bad.add ("OFF again isn't the page as it was: " + d.toString()); ed.setAnimatedLogo (true);
            // held: recording, the system's Reduce Motion, out of sight
            auto still = [&] (const char* why) { ed.logoCheck = 0; const double p = ed.logoMark.phase; for (int k = 0; k < 20; ++k) { ed.tickLogo(); juce::Thread::sleep (3); } if (ed.logoMark.phase != p) bad.add (juce::String (why) + ": it moves"); };
            auto moves = [&] { const double p = ed.logoMark.phase; for (int k = 0; k < 20; ++k) { ed.tickLogo(); juce::Thread::sleep (3); } return ed.logoMark.phase != p; };
            if (! moves()) bad.add ("nothing holds it, yet it stands");
            pr.editorState.editMode = true; pr.withLock ([&] { pr.player.playSong(); }); r.play (4); still ("EDIT on and playing"); pr.editorState.editMode = false; if (! moves()) bad.add ("playing alone holds it"); pr.withLock ([&] { pr.player.stop(); }); r.play (4);
            ed.logoCheckHook = false; still ("no window to be seen"); ed.logoCheckHook = true;
            ed.logoReduceHook = [] { return true; }; still ("Reduce Motion"); if (ed.logoMark.isVisible()) bad.add ("Reduce Motion: not the still mark"); ed.setAnimatedLogo (true); if (! ed.statusText.contains ("REDUCED MOTION")) bad.add ("Reduce Motion isn't said"); ed.logoReduceHook = nullptr;
            ed.logoCheck = 0; ed.tickLogo(); if (! ed.logoMark.isVisible()) bad.add ("Reduce Motion switched off again: it doesn't come back");
            ed.setAnimatedLogo (false); const int n = ed.logoMark.paints; for (int k = 0; k < 60; ++k) ed.tickLogo(); if (ed.logoMark.paints != n) bad.add ("OFF still paints");
        }
        L::setWanted (had);
        check (bad.isEmpty(), "off to begin with and then nothing runs or paints; on, only the mark's own pixels change, in the scheme's colours, 8 s a passage; it rests while recording, unseen and with Reduce Motion; off again the page is pixel for pixel as before" + (bad.isEmpty() ? juce::String() : " - WRONG: " + bad.joinIntoString ("; ")));
    }
    // PW.10 review s4C: BLOCK's arrows after what a studio session does in between - a menu used, a number typed, another program, a plug-in's window. Real clicks and keys
    static void pw10Block()
    {
        using K = juce::KeyPress; using V = PaulaProcessor::EditorState::View; using F = PaulaProcessor::FocusSection;
        line ("PW.10 s4C: UP / DOWN IN BLOCK AFTER A MENU, A TYPED NUMBER, ANOTHER PROGRAM AND A PLUG-IN'S WINDOW");
        juce::StringArray wrong; int tried = 0;
        // (a dialog an earlier section of the whole run left open would take the keys: closed first, and said)
        for (int i = juce::Component::getNumCurrentlyModalComponents(); --i >= 0;) if (auto* m = juce::Component::getCurrentlyModalComponent (i)) { std::cout << "        (left open by an earlier section: \"" << m->getName() << "\")" << std::endl; m->exitModalState (0); }
        settle();
        struct S { const char* name; std::function<void (Rig&, RealWindow&)> go; };
        auto away = [] (Rig& r) { auto* p = r.ed->getPeer(); p->handleFocusLoss(); pump (40); for (int i = 0; i < 4; ++i) r.ed->timerCallback(); p->handleFocusGain(); pump (40); for (int i = 0; i < 4; ++i) r.ed->timerCallback(); };
        const std::vector<S> all {
            { "a click", [] (Rig&, RealWindow&) {} },
            { "GRID picked in its menu", [] (Rig& r, RealWindow& w) { auto& h = prv::ui::menuHook(); const auto was = h; h = [] (const juce::String&, const juce::StringArray&, std::function<void (int)> pick) { pick (1); }; w.click (w.at (r.ed->blockPanel.getGridButton())); settle(); pump (10); h = was; } },
            { "the page view picked", [] (Rig& r, RealWindow& w) { auto& h = prv::ui::menuHook(); const auto was = h; h = [] (const juce::String&, const juce::StringArray&, std::function<void (int)> pick) { pick (0); }; w.click (w.at (r.ed->blockPanel.getPageViewButton())); settle(); pump (10); h = was; } },
{ "LINES typed", [] (Rig& r, RealWindow& w) { const auto at = w.at (r.ed->blockPanel.lines, 0.62f); w.click (at); w.t -= 860; w.click (at); settle(); pump (10);
                juce::AlertWindow* a = nullptr; for (int i = 0; i < juce::Component::getNumCurrentlyModalComponents() && a == nullptr; ++i) if (auto* x = dynamic_cast<juce::AlertWindow*> (juce::Component::getCurrentlyModalComponent (i)); x != nullptr && x->getTextEditor ("v") != nullptr) a = x; if (a == nullptr) { std::cout << "        (no dialog)" << std::endl; return; } a->getTextEditor ("v")->setText ("32"); a->exitModalState (1); settle(); pump (20); if (r.proc->song.blocks[1].lines != 32) std::cout << "        (LINES not taken)" << std::endl; } },
            { "CLONE", [] (Rig& r, RealWindow& w) { w.click (w.at (r.ed->blockPanel.cloneBtn)); settle(); pump (10); if (r.ed->getChoice().isVisible()) r.ed->getChoice().choose (0); r.proc->editorState.block = 1; r.ed->refreshAll(); } },
            { "another program and back", [away] (Rig& r, RealWindow&) { away (r); } },
            { "a plug-in's window in front and back", [away] (Rig& r, RealWindow&) { away (r); r.ed->toFront (true); pump (10); } } };
        for (int playing = 0; playing < 3; ++playing) for (const auto& s : all)
        {
            Rig r (22, 1440, 940); auto& ed = *r.ed; auto& pr = *r.proc; auto& st = pr.editorState; RealWindow w (r); ed.setView (V::Pattern); st.follow = true; st.block = 1; st.seqPos = 1; ed.refreshAll(); pump (4);
            if (playing == 1) ed.playBlockBtn.triggerClick(); if (playing == 2) ed.playSongBtn.triggerClick(); settle();
            w.click (w.at (ed.blockPanel, 0.3f, 0.06f)); settle(); s.go (r, w); for (int i = 0; i < 6; ++i) { r.play (1); ed.timerCallback(); }
            const int nb = (int) pr.song.blocks.size(); juce::String went, want; int b = st.block; const int l0 = st.line; ++tried;
            for (int code : { K::downKey, K::upKey, K::upKey, K::downKey }) { b = juce::jlimit (0, nb - 1, b + (code == K::downKey ? 1 : -1)); want << b << " "; w.key (code); pump (2); r.play (1); ed.timerCallback(); went << st.block << " "; }
            if (went != want || st.focus != F::Block || (playing == 0 && st.line != std::min (l0, pr.song.blocks[(size_t) st.block].lines - 1))) wrong.add (juce::String (playing == 0 ? "stopped" : playing == 1 ? "BLOCK playing" : "SONG playing") + ", " + s.name + ": " + went + "(wanted " + want + "), section " + juce::String ((int) st.focus) + ", keyboard " + focusName());
            if (playing > 0) { ed.stopBtn.triggerClick(); settle(); }
        }
        check (wrong.isEmpty(), juce::String (tried) + " cases" + (wrong.isEmpty() ? juce::String (": the block steps in each") : ", WRONG: " + wrong.joinIntoString ("; ")));
    }
    // PW.10 review s4B: a break, not a steady tone; through a group, with a send; the mixer opened in the middle. What the MASTER strip and the top bar show, frame by frame
    static void pw10Meters()
    {
        using V = PaulaProcessor::EditorState::View;
        line ("PW.10 s4B: TRACK, GROUP, MASTER AND THE TOP BAR WITH DRUM HITS, FRAME BY FRAME, THEIR PEAK HOLD TOO");
        Rig r (22, 1440, 940); auto& ed = *r.ed; auto& pr = *r.proc; auto& mx = ed.getMixer(); pr.player.options.crunch8ch = false; ed.stopTimer();
        auto s = song(); s->sequence = { 0 }; s->blocks.assign (1, prv::Block {}); s->blocks[0].lines = 16; s->tempo = 125; s->speed = 6; auto& in = s->instruments[0]; in = prv::Instrument {}; in.name = "HIT"; in.volume = 64; in.pan = 128; in.amigaPan = false;
        for (int i = 0; i < 9000; ++i) in.data.push_back ((int16_t) std::lround (26000.0 * std::sin (i * 0.09) * std::exp (-i / 1500.0))); s->blocks[0].at (0, 0) = prv::Cell { 25, 1, 0, 0 }; s->blocks[0].at (6, 0) = prv::Cell { 25, 1, 0xC, 0x28 };
        pr.replaceSong (std::move (*s)); auto db = [] (float g) { return juce::Decibels::gainToDecibels (g, -60.0f); };
        juce::StringArray bad; float worstTop = 0, worstPath = 0; juce::AudioBuffer<float> b (2, 800); juce::MidiBuffer m;
        for (int route = 0; route < 3; ++route)   // straight; through group 1; through group 1 with the mixer left and opened again in the middle
        {
            pr.withLock ([&] { pr.song.mixer.trackDest[0] = route > 0 ? 1 : 0; pr.song.mixer.ch[0].volumeDb = 6.0f; pr.song.mixer.master.volumeDb = -3.0f; }); pr.updateMixerEffects(); ed.setView (V::Mixer); mx.showStrips(); ed.refreshAll(); settle(); pr.player.playSong (0, 0);
            float track = 0, master = 0, top = 0;
            for (int i = 0; i < 360; ++i)
            {
                if (route == 2 && i == 100) { ed.setView (V::Pattern); settle(); juce::Thread::sleep (300); } if (route == 2 && i == 150) { ed.setView (V::Mixer); mx.showStrips(); settle(); }
                b.clear(); pr.processBlock (b, m); ed.timerCallback();
                if (ed.getMixer().isVisible())
                {
                    const auto a = mx.masterMeter()->shown(); const auto o = ed.outMeter.now(); for (auto [x, y] : { std::pair<float, float> { a.l, o.l }, { a.r, o.r }, { a.holdL, o.holdL }, { a.holdR, o.holdR } }) worstTop = std::max (worstTop, std::abs (db (x) - db (y)));
                    if (i > 150) { track = std::max (track, mx.stripFader (0)->levelNow()); master = std::max (master, a.l); top = std::max (top, o.l); }
                }
            }
            pr.player.stop(); line (juce::String::formatted ("        route %d: track %.2f, master %.2f, top bar %.2f dB", route, (double) db (track), (double) db (master), (double) db (top)));
            const float off = std::max (std::abs (db (track) - 3.0f - db (master)), std::abs (db (master) - db (top))); worstPath = std::max (worstPath, off); if (off > 0.1f || db (track) < -20.0f) bad.add ("route " + juce::String (route) + ": " + juce::String (off, 2) + " dB");
        }
        check (bad.isEmpty() && worstTop < 0.001f, "the track's peak less the master's fader is the MASTER's, straight and through a group (furthest " + juce::String (worstPath, 3) + " dB); the MASTER strip and the top bar are the same in every frame, hold and all, also just after the mixer is opened (furthest " + juce::String (worstTop, 3) + " dB)" + (bad.isEmpty() ? juce::String() : " - WRONG: " + bad.joinIntoString ("; ")));
    }
    // PW.10 review s4D: an instrument copied, pasted, duplicated or saved and loaded somewhere else moves itself, never the one it came from; PASTE over a synth asks
    static void pw10Instruments()
    {
        using namespace prv_test;
        line ("PW.10 s4D: A COPIED OR LOADED INSTRUMENT'S MODULATION, KNOBS AND EFFECTS ARE ITS OWN; PASTE OVER A SYNTH ASKS");
        Rig r (22, 1440, 940); auto& ed = *r.ed; auto& pr = *r.proc; auto& song = pr.song; auto& ip = ed.instruments; juce::StringArray bad;
        addTestPlugins (pr.pluginHost, { { "PRV FX A", false, 480, 220, false } }); constexpr int src = 5;
        pr.withLock ([&] { for (int i = 0; i < prv::kMaxInstruments; ++i) { song.instruments[(size_t) i] = {}; for (auto& x : song.mixer.inst[i]) x = {}; } auto& in = song.instruments[src]; in.name = "WOBBLE"; for (int k = 0; k < 4000; ++k) in.data.push_back ((int16_t) (k * 7)); prv::initFxSlot (song.mixer.inst[src][0], prv::FxType::Filter); prv::makeBuiltin (song.instruments[7], prv::kReeseKey); });
        pr.updateMixerEffects(); pr.editorState.instrument = src; ed.refreshAll(); ip.fxOnlyBtn.onClick(); pump (4); ed.mixer.fxTabBtn[1].onClick(); pump (3); chooseTestEffect (ed.mixer, "PRV FX A"); pump (5);
        auto plug = [&] (int i) { auto* p = pr.pluginAt (prv::instrumentSlot (i, 1)); return p != nullptr ? dynamic_cast<TestPlugin*> (&p->instance()) : nullptr; }; if (plug (src) == nullptr) { check (false, "the hosted effect didn't load"); return; }
        pr.withLock ([&]
        {
            prv::fxid::ensure (song); auto& in = song.instruments[src]; in.bank.p = std::make_unique<prv::ModBank>(); auto& m = in.bank.p->src[0]; m.source = prv::ModSource::Lfo; auto put = [&] (int k, int t, int p) { m.route[k].target = t; m.route[k].param = p; m.route[k].amount = 0.5f; };
            put (0, prv::kModInstStripBase + src, prv::kShapeCutoff); put (1, prv::kModEqInstBase + src, 1); put (2, prv::instrumentSlot (src, 0), 0); put (3, prv::kModStripBase + 2, 0);   // (its filter, its EQ, its effect - and a track's volume)
            in.knobs[0].target = prv::kAutoInstrumentBase + src; in.knobs[0].param = 1; auto& mc = song.mixer.instMacro[src][0]; mc.value = 0.3f; mc.route[0].target = prv::instrumentSlot (src, 1); mc.route[0].param = 0; mc.route[0].fxId = song.mixer.inst[src][1].fxId;
        });
        *plug (src)->gain = 0.77f; pr.capturePluginStates(); const auto was = prv::writeSong (song);
        auto own = [&] (int at, const char* how, bool others)
        {
            const auto& in = song.instruments[(size_t) at]; juce::StringArray w; const auto* b = in.bank.get(); if (b == nullptr) { bad.add (juce::String (how) + ": no modulation"); return; } const auto& m = b->src[0];
            if (m.route[0].target != prv::kModInstStripBase + at) w.add ("its filter: moves instrument " + juce::String (m.route[0].target - prv::kModInstStripBase + 1)); if (m.route[1].target != prv::kModEqInstBase + at) w.add ("its EQ"); if (m.route[2].target != prv::instrumentSlot (at, 0)) w.add ("its effect");
            if (! others && m.route[3].valid()) w.add ("the track's volume is moved twice"); if (! others && in.knobs[0].target != prv::kAutoInstrumentBase + at) w.add ("its knob"); const auto& rt = song.mixer.instMacro[at][0].route[0]; if (rt.target != prv::instrumentSlot (at, 1) || rt.fxId != song.mixer.inst[at][1].fxId) w.add ("its macro");
            std::set<uint32_t> ids; for (int s = 0; s < prv::kTotalSlots; ++s) if (song.mixer.slot (s).type != prv::FxType::None && ! ids.insert (song.mixer.slot (s).fxId).second) w.add ("two effects with one identity"); if (auto* p = plug (at); p == nullptr || p == plug (src) || ! juce::approximatelyEqual (p->gain->get(), 0.77f)) w.add ("its plug-in's settings");
            if (! w.isEmpty()) bad.add (juce::String (how) + ": " + w.joinIntoString (", "));
        };
        auto& hook = prv::ui::menuHook(); const auto before = hook; juce::String asked; int answer = -1; juce::StringArray path;
        hook = [&] (const juce::String& t, const juce::StringArray& items, std::function<void (int)> pick) { if (! path.isEmpty()) { const auto want = path[0]; path.remove (0); for (int i = 0; i < items.size(); ++i) if (items[i].startsWith (want)) { pick (i); return; } bad.add ("no " + want); return; } asked = t; pick (answer); };
        auto pick = [&] (int at, const char* what) { asked.clear(); path = { what }; ip.showInstrumentMenu (at); settle(); pump (4); };
        const int u = pr.history.undoCount(); pick (src, "DUPLICATE"); own (0, "DUPLICATE into 01", false); if (pr.history.undoCount() != u + 1) bad.add ("DUPLICATE isn't one step"); pr.history.undo(); ed.refreshAll(); settle(); if (prv::writeSong (song) != was) bad.add ("UNDO of DUPLICATE isn't the song as it was");
        pick (src, "COPY"); pick (9, "PASTE"); own (9, "PASTE into 0A", false); pr.history.undo(); settle();
        answer = 1; pick (7, "PASTE"); if (asked.isEmpty() || ! song.instruments[7].isBuiltin()) bad.add ("PASTE over a synth: " + (asked.isEmpty() ? juce::String ("not asked") : juce::String ("CANCEL didn't keep it"))); answer = 0; pick (7, "PASTE"); own (7, "PASTE over a synth, REPLACE", false); pr.history.undo(); settle(); if (! song.instruments[7].isBuiltin()) bad.add ("UNDO doesn't bring the synth back");
        const auto f = juce::File::createTempFile (".prvi"); juce::String e; pr.capturePluginStates(); if (! prv::saveInstrumentFile (song, src, f, e)) bad.add ("save: " + e); if (! ip.loadInstrument (11, f)) bad.add ("load: " + ed.statusText); settle(); pump (5); own (11, "a .prvi into 0C", true); pr.history.undo(); settle(); ip.loadInstrument (src, f); settle(); pump (5); if (song.instruments[src].bank.get() == nullptr || song.instruments[src].bank.get()->src[0].route[0].target != prv::kModInstStripBase + src) bad.add ("a .prvi back into its own slot"); f.deleteFile();
        {   // (a file an earlier build wrote - its MACRO still names the effect where it was saved from - used to be refused as damaged; and a synth's knob, which only a synth's file keeps)
            auto old = std::make_unique<prv::Song>(); old->instruments[0] = song.instruments[src]; for (int k = 0; k < prv::kInstInserts; ++k) old->mixer.inst[0][k] = song.mixer.inst[src][k]; for (int k = 0; k < prv::kInstMacros; ++k) old->mixer.instMacro[0][k] = song.mixer.instMacro[src][k];
            const auto mb = prv::writeSong (*old); f.replaceWithData (mb.getData(), mb.getSize()); if (! ip.loadInstrument (11, f)) bad.add ("an earlier build's file: " + ed.statusText); settle(); pump (5); own (11, "an earlier build's file into 0C", true); pr.history.undo(); settle();
            pr.withLock ([&] { song.instruments[7].knobs[0].target = prv::kAutoInstrumentBase + 7; song.instruments[7].knobs[0].param = 1; }); if (! prv::saveInstrumentFile (song, 7, f, e) || ! ip.loadInstrument (11, f)) bad.add ("a synth's file: " + ed.statusText); settle();
            if (song.instruments[11].knobs[0].target != prv::kAutoInstrumentBase + 11) bad.add ("a synth's file: its knob moves " + juce::String (song.instruments[11].knobs[0].target)); f.deleteFile();
        }
        hook = before; check (bad.isEmpty(), "DUPLICATE, COPY / PASTE and a saved instrument loaded elsewhere: its LFO, EQ, effect, knob and macro move itself; the hosted effect with the settings of the moment; PASTE over a synth asks, CANCEL keeps it; UNDO" + (bad.isEmpty() ? juce::String() : " - WRONG: " + bad.joinIntoString ("; ")));
    }

    // s4A, PB-034: stepping through the presets of an Audio Unit whose settings are slow to read
    static void pw10PresetSteps()
    {
        using namespace prv_test;
        line ("PW.10 s4A: PRESETS STEPPED THROUGH - AN AUDIO UNIT WITH SLOW SETTINGS IS READ ONCE AT THE END, ANY OTHER PLUG-IN AS BEFORE");
        juce::StringArray bad; int reads[2] {}, steps[2] {};
        for (int au = 0; au < 2; ++au)
        {
            Rig r (22, 1440, 940); auto& ed = *r.ed; auto& pr = *r.proc; const auto keep = PluginUndoWatch::costlyFormat; if (au) PluginUndoWatch::costlyFormat = "PRVTEST";
            addTestPlugins (pr.pluginHost, { { "PRV FX A", false, 480, 220, false } }); pr.editorState.instrument = 0; ed.refreshAll(); ed.instruments.fxOnlyBtn.onClick(); pump (4); TestPlugin::stateMillis = 100; chooseTestEffect (ed.mixer, "PRV FX A"); pump (5);
            auto* p = pr.pluginAt (ed.mixer.effectSlot()); auto* t = p != nullptr ? dynamic_cast<TestPlugin*> (&p->instance()) : nullptr; if (t == nullptr) { check (false, "the test plug-in didn't load"); TestPlugin::stateMillis = 0; PluginUndoWatch::costlyFormat = keep; return; }
            const float first = t->gain->get(); juce::MessageManager::getInstance()->runDispatchLoopUntil (2200); const int u = pr.history.undoCount(); TestPlugin::stateReads = 0;
            for (int k = 0; k < 5; ++k) { *t->gain = 0.1f + 0.15f * (float) k; t->updateHostDisplay (juce::AudioProcessorListener::ChangeDetails().withProgramChanged (true)); juce::MessageManager::getInstance()->runDispatchLoopUntil (650); }
            juce::MessageManager::getInstance()->runDispatchLoopUntil (1500); reads[au] = TestPlugin::stateReads.load(); steps[au] = pr.history.undoCount() - u;
            TestPlugin::stateMillis = 0; PluginUndoWatch::costlyFormat = keep;
            if (au) { pr.history.undo(); settle(); if (auto* q = pr.pluginAt (ed.mixer.effectSlot())) if (auto* x = dynamic_cast<TestPlugin*> (&q->instance()); x != nullptr && std::abs (x->gain->get() - first) > 0.001f) bad.add ("UNDO: not the preset before"); }
        }
        std::cout << "        five presets, 650 ms apart, settings 100 ms to read: any other plug-in " << reads[0] << " reads, " << steps[0] << " undo steps; an Audio Unit " << reads[1] << " reads, " << steps[1] << std::endl;
        if (reads[0] < 5) bad.add ("another plug-in is no longer read after each preset"); if (reads[1] != 1 || steps[1] != 1) bad.add ("an Audio Unit: " + juce::String (reads[1]) + " reads, " + juce::String (steps[1]) + " steps");
        check (bad.isEmpty(), "presets stepped through" + (bad.isEmpty() ? juce::String() : " - WRONG: " + bad.joinIntoString ("; ")));
    }

    // s4E: a colour scheme goes everywhere - every built-in effect's page and every synth's, a section at a time (pw9Scheme holds the app's pages to it; this, what those pages show)
    static void pw10Schemes (const juce::File& out)
    {
        using V = PaulaProcessor::EditorState::View; namespace C = prv::ui::scheme; using namespace prv_test;
        line ("PW.10 s4E: EVERY EFFECT AND SYNTH IN A WARM SCHEME - NONE KEEPS POLAR'S OWN CYAN");
        Rig r (22, 1440, 940); auto& ed = *r.ed; auto& pr = *r.proc; auto& st = pr.editorState; juce::StringArray left; int seen = 0;
        ed.applyScheme (tgPalette ("Sandstone_POLAR.json", "SANDSTONE")); settle();
        auto look = [&] (const juce::String& name)
        {
            ed.refreshAll(); settle(); pump (4); juce::Image im (juce::Image::ARGB, ed.getWidth(), ed.getHeight(), true); { juce::Graphics g (im); ed.paintEntireComponent (g, true); } ++seen; int n = 0; juce::Rectangle<int> at;
            for (int y = 0; y < im.getHeight(); y += 2) for (int x = 0; x < im.getWidth(); x += 2) { const auto c = im.getPixelAt (x, y); if (c.getSaturation() > 0.45f && c.getBrightness() > 0.35f && std::abs (c.getHue() - 0.54f) < 0.03f) { ++n; at = at.isEmpty() ? juce::Rectangle<int> (x, y, 1, 1) : at.getUnion ({ x, y, 1, 1 }); } }
            if (n > 12) { left.add (name + " " + juce::String (n) + " at " + at.toString()); juce::PNGImageFormat png; auto f = out.getChildFile ("pw10_scheme_" + name.replaceCharacters (" /:", "___") + ".png"); f.deleteFile(); juce::FileOutputStream o (f); png.writeImageToStream (im, o); }
        };
        for (int t = 1; t < (int) prv::FxType::Count; ++t) if (prv::isBuiltinFx ((prv::FxType) t))
        {
            pr.withLock ([&] { prv::initFxSlot (pr.song.mixer.slot (prv::trackSlot (0, 0)), (prv::FxType) t); }); pr.updateMixerEffects(); ed.setView (V::Mixer); ed.getMixer().openEffect (prv::trackSlot (0, 0)); look ("FX " + juce::String (t));
        }
        for (const char* key : { "SYN:808", "SYN:909", "SYN:ACID", "SYN:CRAFTY", "SYN:GRAIN", "SYN:HELIX", "SYN:MORPH", "SYN:PAD", "SYN:RAVE", "SYN:REESE", "SYN:ROM", "SYN:SUB", "SYN:TG101" })
        {
            pr.withLock ([&] { prv::makeBuiltin (pr.song.instruments[6], key); }); pr.updateMixerEffects(); st.instrument = 6; ed.setView (V::Engine); look ("SYNTH " + juce::String (key));
        }
        ed.applyScheme (C::originalPolar()); settle();
        check (left.isEmpty(), juce::String (seen) + " effects and synths in a warm scheme" + (left.isEmpty() ? juce::String() : " - POLAR'S CYAN LEFT (pixels of a quarter): " + left.joinIntoString ("; ")));
    }

    // (item 27, STUDY branch only) a track with a grid of its own in the app: the older file kept, a MOD asked about first, undo, clone, autosave's reader. No page draws or edits one yet
    static void gridApp()
    {
        line ("ITEM 27 (STUDY): A TRACK'S OWN GRID - SAVE, SAVE MOD, UNDO, CLONE"); using namespace prv_test;
        Rig r (22, 1440, 940); auto& ed = *r.ed; auto& pr = *r.proc; juce::StringArray bad; const auto dir = juce::File::createTempFile ("grid"); dir.createDirectory(); const auto f = dir.getChildFile ("song.prv");
        pr.withLock ([&] { pr.song.blocks[0] = prv::Block {}; pr.song.blocks[0].lines = 64; pr.song.sequence = { 0 }; for (int l = 0; l < 64; l += 4) pr.song.blocks[0].at (l, 1) = { 36, 1, 0, 0 }; });
        auto save = [&] { ed.writeSongTo (f, false); settle(); for (int k = 0; k < 400 && ed.saving; ++k) pump (3); settle(); pump (3); return ed.statusText; }; save(); juce::MemoryBlock was; f.loadFileAsData (was); const auto song = prv::writeSong (pr.song);
        // a grid, one undo step, and back
        pr.history.block (0, "TRACK GRID"); prv::GridChange c; pr.withLock ([&] { auto& b = pr.song.blocks[0]; c = prv::setTrackGrid (b, 1, 3, 2, prv::GridNotes::KeepTiming); for (int k = 0; k < 96; ++k) if (auto* x = prv::trackCell (b, 1, k); x->note == 0) x->note = 40, x->instr = 1; }); if (! c.complete()) bad.add ("the grid");
        const auto with = prv::writeSong (pr.song); pr.history.undo(); settle(); if (prv::writeSong (pr.song) != song) bad.add ("UNDO"); pr.history.redo(); settle(); if (prv::writeSong (pr.song) != with) bad.add ("REDO");
        // saved over a file earlier builds open: that one is kept, byte for byte; a second save makes no other
        const auto said = save(); auto copies = dir.findChildFiles (juce::File::findFiles, false, "*before track grids*"); juce::MemoryBlock kept; if (copies.size() == 1) copies[0].loadFileAsData (kept); if (copies.size() != 1 || kept != was || ! said.contains ("GRID OF ITS OWN")) bad.add ("SAVE: " + juce::String (copies.size()) + " copies, " + said);
        pr.withLock ([&] { pr.song.name = "LATER"; }); save(); if (dir.findChildFiles (juce::File::findFiles, false, "*before track grids*").size() != 1) bad.add ("a second copy");
        auto back = std::make_unique<prv::Song>(); juce::String e; juce::StringArray said2; if (! prv::loadSongFile (f, *back, e, said2) || ! (back->blocks[0].grids == pr.song.blocks[0].grids)) bad.add ("opened again: " + e);
        // SAVE MOD asks, says what each way costs, and writes nothing until one is chosen
        const auto mod = dir.getChildFile ("song.mod"); ed.askModGrids (mod); settle(); if (! ed.choice.isVisible() || mod.existsAsFile()) bad.add ("SAVE MOD: not asked"); const auto q = ed.choice.getTitle(); if (! q.contains ("96 NOTES")) bad.add ("the question: " + q);
        auto answer = [&] (int a) { ed.choice.choose (a); settle(); }; answer (-1); if (mod.existsAsFile() || ! ed.statusText.contains ("NO MOD WRITTEN")) bad.add ("CANCEL: " + ed.statusText);
        ed.askModGrids (mod); settle(); answer (0); if (! mod.existsAsFile() || ! ed.statusText.contains ("32 NOTES LEFT OUT")) bad.add ("ONTO THE LINES: " + ed.statusText); const auto a = mod.getSize(); juce::MemoryBlock m1, m2; mod.loadFileAsData (m1); mod.deleteFile();
        ed.askModGrids (mod); settle(); answer (1); mod.loadFileAsData (m2); if (! mod.existsAsFile() || ! ed.statusText.contains ("96 NOTES LEFT OUT") || m1 == m2 || a == 0) bad.add ("WITHOUT THEM: " + ed.statusText);
        if (prv::writeSong (pr.song).getSize() == 0 || pr.song.gridTracks() != 1) bad.add ("the song itself changed");
        // CLONE takes it along; the block's length; a render of the app's own is what the player plays (GridTest); the views open over it
        const int blocks = (int) pr.song.blocks.size(); int nb = -1; pr.withLock ([&] { nb = prv::cloneInPlace (pr.song, 0); }); if (nb < 0 || (int) pr.song.blocks.size() < blocks || ! (pr.song.blocks[(size_t) nb].grids == pr.song.blocks[0].grids)) bad.add ("CLONE");
        using V = PaulaProcessor::EditorState::View; for (auto v : { V::Pattern, V::Mixer, V::Matrix }) { ed.setView (v); ed.refreshAll(); settle(); pump (3); } ed.setLane (true); ed.refreshAll(); pr.withLock ([&] { pr.player.playSong(); }); r.play (30); if (! pr.player.isPlaying()) bad.add ("it doesn't play"); pr.withLock ([&] { pr.player.stop(); });
        dir.deleteRecursively(); check (bad.isEmpty(), "a track's own grid: one undo step; the older file kept byte for byte, once; a MOD asked about with its cost and CANCEL writes nothing; CLONE; the app's pages over it" + (bad.isEmpty() ? juce::String() : " - WRONG: " + bad.joinIntoString ("; ")));
    }
