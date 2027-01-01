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
    // (s1) the BLOCK panel's VIEW and its pages; (s2) every character of a cell in one place: dots, digits, cursor, mouse
    static void pw19Views (const juce::File& out)
    {
        line ("PW.19. VIEW, its pages and its keys"); using namespace prv; using KP = juce::KeyPress; using MK = juce::ModifierKeys; using F = PaulaProcessor::FocusSection;
        for (const auto& d : { std::array<int, 2> { 1440, 940 }, { 1180, 743 }, { 1040, 681 } })
        {
            Rig r (22, d[0], d[1]); auto& ed = *r.ed; auto& pr = *r.proc; auto& st = pr.editorState; auto& pat = ed.pattern; auto& bp = ed.blockPanel; juce::StringArray bad; const auto sz = juce::String (d[0]) + "x" + juce::String (d[1]);
            auto say = [&] (bool ok, const juce::String& what) { if (! ok) bad.add (what); };
            auto show = [&] { ed.refreshAll(); settle(); pat.updateView (false); };
            pr.withLock ([&] { pr.song.blocks[0].lines = 64; }); st.block = 0; st.line = 0; ed.setView (PaulaProcessor::EditorState::View::Pattern); st.focus = F::Page; ed.resized(); show(); const auto was = writeSong (pr.song);
            // the list: a click opens it, its five lines choose
            auto& hook = prv::ui::menuHook(); const auto hookWas = hook; juce::StringArray names; int choose = -1;
            hook = [&] (const juce::String&, const juce::StringArray& n, std::function<void (int)> pick) { names = n; if (choose >= 0) pick (choose); };
            const int views[] = { 1, 2, 4, 8, 0 }; for (int k = 0; k < 5; ++k) { choose = k; bp.getPageViewButton().triggerClick(); show(); say (names.size() == 6 && pat.blockView() == views[k], "the list's line " + juce::String (k + 1) + " gives view " + juce::String (pat.blockView())); }
            hook = hookWas;
            // the keys, and the page's number and lines
            auto key = [&] (int code, int mods) { const bool took = ed.keyPressed (KP (code, mods, 0)); show(); return took; }; const int ca = MK::commandModifier | MK::altModifier, as = MK::altModifier | MK::shiftModifier;
            const char* first[] = { "1 / 1 \xc2\xb7 00\xe2\x80\x93" "3F", "1 / 2 \xc2\xb7 00\xe2\x80\x93" "1F", "1 / 4 \xc2\xb7 00\xe2\x80\x93" "0F", "1 / 8 \xc2\xb7 00\xe2\x80\x93" "07" };
            for (int k = 0; k < 4; ++k)
            {
                st.line = 0; say (key ('1' + k, ca) && pat.blockView() == (1 << k), "CMD+ALT+" + juce::String (k + 1)); say (bp.getPageText() == juce::String::fromUTF8 (first[k]), "view " + juce::String (1 << k) + " says " + bp.getPageText());
                say (bp.getPageNext().isEnabled() == (k > 0), "its keys"); shotEd (ed, out, "pw19_view" + juce::String (1 << k) + "_" + sz);
                if (k == 0) { std::cout << "        " << sz << ": FULL, 64 lines: " << (pat.pagedView() ? "whole" : "scrolls") << ", " << pat.fullRows() << " lines shown" << std::endl; continue; }
                const int pl = 64 >> k; bp.getPageNext().triggerClick(); show(); say (st.line == pl && pat.getViewTop() <= (float) pl && pat.getViewTop() + (float) pat.fullRows() > (float) pl, "next page");
                key (KP::rightKey, as); say (st.line == (2 * pl) % 64, "ALT+SHIFT+RIGHT"); key (KP::leftKey, as); key (KP::pageUpKey, 0); say (st.line == 0, "ALT+SHIFT+LEFT, PAGE UP"); bp.getPagePrev().triggerClick(); show(); say (st.line == 64 - pl, "round to the last page"); key (KP::pageDownKey, 0); say (st.line == 0, "PAGE DOWN");
            }
            // a page too long for the window still turns; a block that isn't whole pages; following the play line, a page picked stays
            pr.withLock ([&] { pr.song.blocks[0].lines = 256; }); key ('2', ca); st.line = 3; show(); bp.getPageNext().triggerClick(); show(); say (st.line == 131 && bp.getPageText() == juce::String::fromUTF8 ("2 / 2 \xc2\xb7 80\xe2\x80\x93" "FF"), "256 lines in halves: " + bp.getPageText());
            pr.withLock ([&] { pr.song.blocks[0].lines = 20; }); key ('4', ca); st.line = 19; show(); say (bp.getPageText() == juce::String::fromUTF8 ("7 / 7 \xc2\xb7 12\xe2\x80\x93" "13"), "20 lines in eighths: " + bp.getPageText());
            pr.withLock ([&] { pr.song.blocks[0].lines = 64; }); key ('3', ca); st.line = 0; st.follow = true; pr.withLock ([&] { pr.player.playBlock (0, 0); }); r.play (4); show(); bp.getPageNext().triggerClick(); show(); r.play (4); show(); say (st.line >= 16 && st.line < 32 && pat.getViewTop() == 16.0f, "a page picked while it follows goes back: line " + juce::String (st.line)); pr.withLock ([&] { pr.player.stop(); });
            // other places: not the pattern's keys, and not Cmd+1's page either
            key ('3', ca); ed.setView (PaulaProcessor::EditorState::View::Mixer); settle(); key ('1', ca); say (pat.blockView() == 4 && st.view == PaulaProcessor::EditorState::View::Mixer, "the mixer's keys changed the pattern, or its page"); ed.setView (PaulaProcessor::EditorState::View::Pattern); st.focus = F::Sequence; key ('1', ca); say (pat.blockView() == 4, "the sequence's keys changed the pattern"); st.focus = F::Page;
            // where they are
            const auto box = bp.getLocalBounds(); for (auto* b : { &bp.getPagePrev(), &bp.getPageNext(), &bp.getPageViewButton(), &bp.getGridButton() }) say (b->isVisible() && box.contains (b->getBounds()) && b->getHeight() >= 18, "a key outside the panel");
            say (! bp.getPagePrev().getBounds().intersects (bp.current.getBounds()) && ! bp.getPageNext().getBounds().intersects (bp.getPagePrev().getBounds()), "keys over each other"); say (writeSong (pr.song) == was, "the song changed");
            check (bad.isEmpty(), "VIEW, its pages and keys, " + sz + (bad.isEmpty() ? juce::String() : " - WRONG: " + bad.joinIntoString ("; ")));
        }
    }
    static void pw19Cells (const juce::File& out)
    {
        line ("PW.19. A cell's characters, dots and cursor in one place"); using namespace prv; using PE = prv::ui::PatternEditor;
        for (const auto& d : { std::array<int, 2> { 1440, 940 }, { 1180, 743 }, { 1040, 681 } }) for (int mode = 0; mode < 6; ++mode)
        {
            const bool big = mode == 1 || mode == 4, two = mode != 2 && mode != 4; const int view = mode == 3 ? 4 : mode == 5 ? 2 : 0;
            Rig r (22, d[0], d[1]); auto& ed = *r.ed; auto& pr = *r.proc; auto& st = pr.editorState; auto& pat = ed.pattern; juce::StringArray bad; double worst = 0, worstY = 0, cur = 0;
            pr.withLock ([&] { auto& b = pr.song.blocks[0]; b.lines = 64; for (int l = 0; l < 64; ++l) for (int t = 0; t < kMaxTracks; ++t) b.at (l, t) = {}; for (int t = 0; t < 4; ++t) b.at (2, t) = { 0, 0x88, 8, 0x88, 8, 0x88 }; });   // (line 2: 88 888 888; line 3: empty)
            st.block = 0; st.line = 9; st.track = 0; st.column = 3; st.showFx2 = two; st.fourTrackView = big; st.editMode = true; ed.setView (PaulaProcessor::EditorState::View::Pattern); pat.setBlockView (view); ed.refreshAll(); ed.resized(); settle(); pat.updateView (false);
            const float k = 4.0f; const auto img = pat.createComponentSnapshot (pat.getLocalBounds(), true, k); const float cw = pat.fontPx() * (float) prv::ui::PixelFont::kCellW, rh = pat.rowH(); auto rowAt = [&] (int l) { return pat.headerH() + ((float) l - pat.getViewTop()) * pat.rowH(); };
            // the middle of the ink in one character's place on one line, and the lowest of it
            auto ink = [&] (int ln, float x) { const float y = rowAt (ln); double sx = 0, n = 0, low = 0; const auto back = img.getPixelAt ((int) ((x + cw * 0.5f) * k), (int) ((y + 1.6f) * k)); for (int py = (int) std::ceil ((y + 1.5f) * k); py < (int) ((y + rh - 1.5f) * k); ++py) for (int px = (int) ((x + cw * 0.08f) * k); px < (int) ((x + cw * 0.92f) * k); ++px)   /* (the level meter stands close beside the last column) */ { const auto c = img.getPixelAt (px, py); const double a = std::abs (c.getBrightness() - back.getBrightness()); if (a > 0.06) { sx += a * ((px + 0.5) / k - x); n += a; low = std::max (low, (py + 1.0) / k - y); } } return std::array<double, 3> { n > 0 ? sx / n : -1, low, n }; };
            int seen = 0; for (int slot = 0; slot < std::min (4, pat.visibleTracks()); ++slot) for (int c = 1; c < (two ? 9 : 6); ++c)
            {
                const float x = pat.colX (slot, c); const auto digit = ink (2, x), dot = ink (3, x); if (digit[2] <= 0 || dot[2] <= 0) { bad.addIfNotAlreadyThere ("nothing drawn in a place"); continue; }
                ++seen; worst = std::max (worst, std::abs (digit[0] - dot[0])); worstY = std::max (worstY, std::abs (digit[1] - dot[1])); if (std::abs (digit[1] - dot[1]) > 0.8 && bad.size() < 3) bad.add ("slot " + juce::String (slot) + " column " + juce::String (c) + ": digit down to " + juce::String (digit[1], 2) + ", dot " + juce::String (dot[1], 2) + " of " + juce::String (rh, 1));
                int ln = -1, tr = -1, col = -1; for (float u : { 0.1f, 0.5f, 0.9f }) if (! pat.cellAt ({ x + cw * u, rowAt (3) + rh * 0.5f }, ln, tr, col) || ln != 3 || tr != slot + pat.firstTrack() || col != c) bad.addIfNotAlreadyThere ("the mouse picks another place");
            }
            // the cursor's box round the character under it: as much room on its left as on its right
            for (int c : { 1, 2, 3, 4, 5, 6, 8 }) { if (c > 5 && ! two) break; st.line = 3; st.column = c; pat.repaint(); const auto shotC = pat.createComponentSnapshot (pat.getLocalBounds(), true, k); const float mid = pat.colX (0, c) + cw * 0.5f, y = rowAt (3) + rh * 0.5f; double l = -1, rr = -1; auto edge = [&] (float at) { const auto p = shotC.getPixelAt ((int) (at * k), (int) ((y - rh * 0.22f) * k)); return p.getBrightness(); }; const double base = edge (mid); for (float q = cw * 0.5f; q < cw * 2.0f; q += 1.0f / k) { if (l < 0 && std::abs (edge (mid - q) - base) > 0.2) l = q; if (rr < 0 && std::abs (edge (mid + q) - base) > 0.2) rr = q; } if (l < 0 || rr < 0) bad.addIfNotAlreadyThere ("no cursor seen"); else cur = std::max (cur, std::abs (l - rr)); }
            if (worst > 0.45) bad.add ("dots beside their characters"); if (worstY > 0.8) bad.add ("another baseline"); if (cur > 0.6) bad.add ("the cursor to one side"); if (seen < 5) bad.add ("nothing measured");
            if (mode < 2) shotEd (ed, out, "pw19_cells_" + juce::String (mode) + "_" + juce::String (d[0]));
            check (bad.isEmpty(), juce::String (d[0]) + "x" + juce::String (d[1]) + (big ? ", BIG VIEW" : "") + (two ? ", FX2" : ", no FX2") + ", VIEW " + PE::blockViewName (view) + ": dots off by " + juce::String (worst, 2) + " px, baseline " + juce::String (worstY, 2) + ", cursor " + juce::String (cur, 2) + (bad.isEmpty() ? juce::String() : " - WRONG: " + bad.joinIntoString ("; ")));
        }
    }

    // (s3, s4) BREAK LAB: its page at three sizes, every tab, its keys and mouse, what goes into the song and what never does
    static void labBreak (prv::Instrument& in)
    {
        using namespace prv; const double step = 44100.0 * 15.0 / 170; const int len = (int) (step * 16); std::vector<double> x ((size_t) len); juce::Random g (7); const char* plan = "K.H.S.H.K.K.S.H."; double last = 0;
        for (int s = 0; s < 16; ++s) { const char c = plan[s]; if (c == '.') continue; const int a = (int) (s * step) + (s == 6 ? 900 : s == 14 ? 500 : 0); for (int i = 0; i < 6200 && a + i < len; ++i) { const double t = i / 44100.0, n = g.nextDouble() * 2 - 1, hp = n - last; last = n; x[(size_t) (a + i)] += c == 'K' ? 0.95 * std::sin (6.2832 * (55 * t + 6 * (1 - std::exp (-t * 30)))) * std::exp (-t * 22) : c == 'S' ? (0.55 * n + 0.35 * std::sin (6.2832 * 190 * t)) * std::exp (-t * 26) : 0.3 * hp * std::exp (-t * 60); } }
        in = Instrument {}; for (double v : x) in.data.push_back ((int16_t) (std::clamp (v * 0.75, -1.0, 1.0) * 32767)); in.rate = in.natRate = 44100; in.name = "JUNGLE BREAK 01";
    }
    static std::unique_ptr<prv::Song> readBack (const juce::MemoryBlock& m) { auto s = std::make_unique<prv::Song>(); juce::String e; if (! prv::readSong (m.getData(), m.getSize(), *s, e)) return nullptr; return s; }
    static bool sameNotes (const prv::Block& a, const prv::Block& b) { if (a.lines != b.lines) return false; for (int l = 0; l < a.lines; ++l) for (int t = 0; t < prv::kMaxTracks; ++t) if (! (a.at (l, t) == b.at (l, t))) return false; return true; }
    static void pw19Lab (const juce::File& out)
    {
        line ("PW.19. BREAK LAB's page"); using namespace prv; using KP = juce::KeyPress; using MK = juce::ModifierKeys; using V = PaulaProcessor::EditorState::View; using B = prv::ui::BreakPage;
        for (const auto& d : { std::array<int, 2> { 1440, 940 }, { 1180, 743 }, { 1040, 681 }, { 1920, 1200 } })
        {
            Rig r (22, d[0], d[1]); auto& ed = *r.ed; auto& pr = *r.proc; auto& st = pr.editorState; auto& bp = ed.breakPage; auto& song = pr.song; juce::StringArray bad; const auto sz = juce::String (d[0]) + "x" + juce::String (d[1]); auto say = [&] (bool ok, const juce::String& w) { if (! ok) bad.add (w); };
            pr.withLock ([&] { labBreak (song.instruments[40]); labBreak (song.instruments[41]); song.instruments[41].name = "ONE SHOT"; song.instruments[41].data.resize (6000); }); st.instrument = 40; st.block = 0; st.track = 4; ed.refreshAll(); const auto before = writeSong (song);
            ed.breakNavBtn.triggerClick(); settle(); say (st.view == V::Break && ed.breakNavBtn.getToggleState() && ed.nav.key (prv::ui::PolarNav::BreakLab).getToggleState(), "BREAK LAB's keys don't open it, or aren't lit");
            auto within = [&] (const juce::String& where)   // every control of the tab on the page, whole, and none over another
            {
                std::vector<juce::Component*> c; for (auto* k : bp.getChildren()) if (k->isVisible()) c.push_back (k); for (auto* k : c) { const auto b = k->getBounds(); juce::String n = k->getName(); if (auto* q = dynamic_cast<juce::Button*> (k)) n = q->getButtonText(); if (auto* q = dynamic_cast<prv::ui::PixSlider*> (k)) n = q->getLabel();
                    if (b.getHeight() < 15 || b.getWidth() < 15 || ! bp.getLocalBounds().contains (b)) bad.add (where + ": " + n + " at " + b.toString()); for (auto* o : c) if (o != k && o->getBounds().reduced (1).intersects (b.reduced (1))) { bad.add (where + ": " + n + " over another"); break; } if (bad.size() > 8) return; }
            };
            const char* tn[] = { "slice", "groove", "layer", "pattern" }; for (int t = 0; t < 4; ++t) { bp.tabs[t].triggerClick(); settle(); say (bp.tab == t, "tab"); within (tn[t]); if (t == 1) bp.takeBtn.triggerClick(); if (t == 2) bp.edit ("LAYER", false, [] (BreakLabState& s) { s.layer = 41; }); if (t == 0) bp.pickSlice (4); settle(); shotEd (ed, out, "pw19_lab_" + juce::String (tn[t]) + "_" + sz); }
            for (int k = 0; k < kLabTools; ++k) { bp.toolBtn[k].triggerClick(); settle(); within (labToolName (k)); } say (bp.state().slices.size() == 8 && bp.kinds()[0] == HitKind::Kick && bp.kinds()[2] == HitKind::Snare, "slices " + juce::String ((int) bp.state().slices.size()));
            // nothing of the song has changed: not its notes, not the sample, not its slices
            pr.withLock ([&] { std::shared_ptr<const BreakLabState> none; song.instruments[40].lab.swap (none); }); say (writeSong (song) == before, "looking at it changed the song"); pr.history.clear(); bp.tick();
            check (bad.isEmpty(), "BREAK LAB's four tabs, " + sz + (bad.isEmpty() ? juce::String() : " - WRONG: " + bad.joinIntoString ("; "))); if (d[0] != 1440) continue;

            // ---- the source: markers by mouse and key, a lock, undo
            bad.clear(); bp.setTab (B::Slice); settle(); const auto& s = bp.state(); auto click = [&] (juce::Point<float> p, MK m = MK::leftButtonModifier) { const auto e = mouseAt (bp, p, m); bp.mouseDown (e); bp.mouseUp (e); }; const float y = bp.waveRect().getCentreY();
            click ({ bp.markerX (3) + 20, y }); say (bp.selectedMarker == 3 && bp.hearing == B::Hearing::Slice, "a click on a slice"); bp.stopSound(); const int n0 = (int) s.slices.size(); bp.addMarker ((s.slices[3].at + s.slices[4].at) / 2); say ((int) bp.state().slices.size() == n0 + 1 && bp.selectedMarker == 4, "ADD");
            say (bp.keyPressed (KP (KP::deleteKey)) && (int) bp.state().slices.size() == n0, "DELETE"); bp.pickSlice (2); bp.lockBtn.triggerClick(); settle(); const int held = bp.state().slices[2].at; say (! bp.deleteMarker (2) && ! bp.moveMarker (2, held + 300), "a locked slice moved or went"); for (int c : { 4, 32, 0 }) { bp.edit ("CUT", false, [c] (BreakLabState& q) { q.cut = c; }); bp.sliceAuto(); bool there = false; for (const auto& h : bp.state().slices) there = there || (h.at == held && h.lock); say (there, "DETECT moved a locked slice"); }
            bp.pickSlice (1); const int at1 = bp.state().slices[1].at; bp.keyPressed (KP (KP::rightKey)); say (bp.state().slices[1].at > at1, "RIGHT"); pr.history.undo(); bp.tick(); say (bp.state().slices[1].at == at1, "UNDO of a nudge"); pr.history.redo(); bp.tick(); say (bp.state().slices[1].at > at1, "REDO"); pr.history.undo(); bp.tick();
            bp.keyPressed (KP (KP::downKey)); say (bp.selectedMarker == 2, "DOWN"); bp.zoomIn.triggerClick(); bp.zoomIn.triggerClick(); settle(); say (bp.zoom == 4 && bp.markerX (2) >= bp.waveRect().getX() - 1 && bp.markerX (2) < bp.waveRect().getRight(), "ZOOM lost the slice"); shotEd (ed, out, "pw19_lab_zoomed"); bp.zoomOut.triggerClick(); bp.zoomOut.triggerClick(); settle();
            check (bad.isEmpty(), "its slices: picked, heard, added, deleted, locked through DETECT, nudged, undone, zoomed" + (bad.isEmpty() ? juce::String() : " - WRONG: " + bad.joinIntoString ("; ")));

            // ---- hearing it: the preview lasts its bars and goes round; a dial's change is heard; the song is never touched
            bad.clear(); bp.pickSlice (0); PaulaProcessor::PreviewAudio a, b2, c2; say (bp.soundReady (B::Hearing::Pattern, -1, a), "no preview"); const double bar = 4 * 60.0 / song.tempo * (6.0 / 6) * (song.speed / 6.0); say (std::abs ((double) a.left.size() / a.rate - bar * s.patternBars) < 0.02, "the preview lasts " + juce::String ((double) a.left.size() / a.rate, 3) + " s, not " + juce::String (bar * s.patternBars, 3));
            double e1 = 0, e2 = 0; for (size_t i = 0; i < 3000; ++i) e1 += a.left[i] * a.left[i]; bp.setDial (0, 0.0f); say (bp.state().slices[0].gain == -24.0f, "GAIN"); bp.soundReady (B::Hearing::Pattern, -1, b2); for (size_t i = 0; i < std::min<size_t> (3000, b2.left.size()); ++i) e2 += b2.left[i] * b2.left[i]; say (e1 > 0.01 && e2 < e1 * 0.05, "GAIN isn't heard"); bp.resetBtn.triggerClick(); settle(); say (! bp.state().edited(), "RESET SLICE");
            bp.keepBtn.triggerClick(); settle(); say (bp.soundReady (B::Hearing::Pattern, -1, c2) && c2.left.size() == a.left.size() && c2.left != a.left, "KEEP PITCH isn't heard"); bp.keepBtn.triggerClick(); settle();
            bp.keyPressed (KP (KP::spaceKey)); say (bp.hearing == B::Hearing::Pattern && ! pr.player.isPlaying(), "SPACE"); r.play (30); bp.tick(); say (pr.previewPos.load() > 0, "silent"); shotEd (ed, out, "pw19_lab_playing"); bp.mutate(); for (int k = 0; k < 10; ++k) bp.tick(); say (bp.hearing == B::Hearing::Pattern && pr.previewPos.load() >= 0, "a change stopped it"); bp.keyPressed (KP (KP::spaceKey)); say (bp.hearing == B::Hearing::None && pr.previewPos.load() < 0, "SPACE again");
            ed.setView (V::Pattern); settle(); bp.playPattern(); ed.setView (V::Break); settle(); bp.playPattern(); ed.setView (V::Mixer); settle(); say (bp.hearing == B::Hearing::None, "it goes on playing on another page"); ed.setView (V::Break); settle();
            check (bad.isEmpty(), "what is heard: the preview's length, a dial, KEEP PITCH, SPACE, a change while it plays, another page stops it" + (bad.isEmpty() ? juce::String() : " - WRONG: " + bad.joinIntoString ("; ")));

            // ---- every pattern control does something, and UNDO takes back exactly that
            bad.clear(); bp.styleBtn.triggerClick(); settle(); say (ed.choice.isVisible(), "no STYLE list"); ed.choice.setVisible (false); auto& hook = prv::ui::menuHook(); const auto hookWas = hook; juce::String title; juce::StringArray names; int choose = -1; hook = [&] (const juce::String& t, const juce::StringArray& n, std::function<void (int)> pick) { title = t; names = n; if (choose >= 0) pick (choose); };
            choose = 0; bp.styleBtn.triggerClick(); settle(); const auto recorded = bp.state().pattern; for (int k = 0; k < kBeatStyles; ++k) { choose = k + 1; bp.styleBtn.triggerClick(); settle(); bp.writeBeat(); say (bp.state().style == k && ! (bp.state().pattern == recorded), juce::String ("WRITE BEAT ") + beatStyleName (k)); }
            bp.pickStep (17); say (bp.bar == 1, "a step's bar"); const auto p0 = bp.state().pattern; bool some = false; for (int k = 0; k < 6; ++k) { bp.rerollBar(); some = some || ! (bp.state().pattern == p0); say (std::equal (p0.begin(), p0.begin() + 16, bp.state().pattern.begin()), "RE-ROLL BAR touched the other bar"); } say (some, "RE-ROLL BAR");
            bp.copyBar(); bp.pickStep (0); bp.pasteBar(); say (std::equal (bp.state().pattern.begin(), bp.state().pattern.begin() + 16, bp.state().pattern.begin() + 16), "COPY / PASTE BAR"); const auto q = bp.state().pattern; bp.setTab (B::Pattern); settle(); choose = 0;
            for (int k = 0; k < kLabTools; ++k) { bp.toolBtn[k].triggerClick(); settle(); if (k == (int) LabTool::CutUp || k == (int) LabTool::Morph) bp.edit ("A", false, [k] (BreakLabState& z) { z.ask[(size_t) k][0] = 100; }); bool did = false; for (int go = 0; go < 6 && ! did; ++go) { const auto w = bp.state().pattern; bp.applyTool(); did = ! (bp.state().pattern == w); if (did) { bp.revertBtn.triggerClick(); settle(); say (bp.state().pattern == w, juce::String ("REVERT ") + labToolName (k)); bp.applyTool(); } } say (did, juce::String (labToolName (k)) + " does nothing"); }
            const auto was = bp.state().pattern; click (bp.stepRect (5).getCentre(), MK::rightButtonModifier); say (bp.state().pattern[5].isEmpty(), "right-click doesn't clear a step"); bp.pickSlice (3); bp.mouseDoubleClick (mouseAt (bp, bp.stepRect (5).getCentre())); say (sliceForNote (bp.state().pattern[5].note, (int) bp.state().slices.size()) == 3, "double-click doesn't put the slice there"); juce::ignoreUnused (was, q);
            choose = 1; bp.timingBtn.triggerClick(); settle(); bool lateLeft = false; for (const auto& c : bp.state().pattern) lateLeft = lateLeft || c.cmd == cmdLetter ('M') || c.cmd2 == cmdLetter ('M'); say (! bp.state().exact && ! lateLeft, "1/16 GRID"); choose = 0; bp.timingBtn.triggerClick(); settle(); { choose = 0; bp.styleBtn.triggerClick(); settle(); say (bp.state().pattern == recorded, "AS RECORDED"); }
            // the groove on the preview: what has its own timing is asked about first
            bp.setTab (B::GrooveTab); bp.takeBtn.triggerClick(); settle(); say (bp.state().grooveTaken, "GET GROOVE"); title.clear(); choose = 1; const auto g0 = bp.state().pattern; bp.applyGroove(); say (title.contains ("OWN") && bp.state().pattern == g0, "its own timing wasn't asked about: " + title); choose = 0; bp.writeBeat(); { auto z = bp.state().pattern; bp.applyGroove(); say (! (z == bp.state().pattern), "APPLY TO PREVIEW"); }
            say (sameNotes (song.blocks[0], readBack (before)->blocks[0]) && song.instruments[40].slices.empty(), "the preview's tools changed the song"); check (bad.isEmpty(), "the pattern: twelve styles, bars, twelve tools with REVERT, steps by mouse, timing, groove" + (bad.isEmpty() ? juce::String() : " - WRONG: " + bad.joinIntoString ("; ")));

            // ---- into the song: asked first, only what was said, one UNDO
            bad.clear(); choose = -1; pr.withLock ([&] { auto& b = song.blocks[0]; for (int l = 0; l < b.lines; ++l) b.at (l, 4) = {}; b.at (3, 4) = { 30, 1, 0, 0, 0, 0 }; }); const auto other = song.blocks[0].at (3, 4); const int blocks = (int) song.blocks.size();
            title.clear(); bp.chopHere(); say (title.contains ("TRACK 5") && names.size() == 3 && song.blocks[0].at (3, 4) == other, "a track in use wasn't asked about: " + title); choose = 2; bp.chopHere(); { int k = 0; for (int l = 0; l < song.blocks[0].lines; ++l) k += song.blocks[0].at (l, 4).instr == 41; say (k == 0, "CANCEL wrote notes"); }
            choose = 1; bp.chopHere(); { int k = 0; for (int l = 0; l < song.blocks[0].lines; ++l) k += song.blocks[0].at (l, 4).instr == 41; say (k > 8 && song.blocks[0].at (3, 4) == other && song.instruments[40].sliceKeys && song.instruments[40].syncLines == 16 && song.instruments[40].slices == bp.state().points(), "only the empty lines: " + juce::String (k) + ", fitted to " + juce::String (song.instruments[40].syncLines)); }
            pr.history.undo(); pr.history.undo(); bp.tick(); say (song.instruments[40].slices.empty() && song.blocks[0].at (0, 4).isEmpty(), "UNDO of CHOP HERE"); choose = 0; bp.chopHere(); say (! (song.blocks[0].at (3, 4) == other), "REPLACE");
            // the slices it has now are in use: other ones are asked about; processed ones go to a new instrument
            title.clear(); bp.addMarker (1500); choose = 2; say (! bp.keepSlices() && title.contains ("IN THE SONG"), "KEEP SLICES over notes in use: " + title); choose = -1; bp.setDial (1, 1.0f); title.clear(); const auto sample = song.instruments[40].data; say (bp.chopHere (false), "chop"); int fresh = -1; for (int l = 0; l < 64; ++l) if (const int i = song.blocks[0].at (l, 4).instr; i != 0) { fresh = i - 1; break; }
            say (fresh >= 0 && fresh != 40 && song.instruments[(size_t) std::max (0, fresh)].data != sample && song.instruments[40].data == sample && juce::String (song.instruments[(size_t) std::max (0, fresh)].name).endsWith ("LAB"), "a processed break didn't become an instrument of its own");
            const int nb = bp.makeBlock (false); say (nb == blocks && st.block == nb && song.blocks[(size_t) nb].at (0, 4).instr != 0, "MAKE BLOCK"); say (bp.variations (false) == 4 && (int) song.blocks.size() == blocks + 5 && ! sameNotes (song.blocks[(size_t) blocks + 1], song.blocks[(size_t) blocks + 2]), "4 VARIATIONS");
            title.clear(); bp.edit ("ALL", false, [] (BreakLabState& z) { z.grooveAll = true; z.grooveTaken = true; z.groove = readyGroove (4); }); st.block = 0; bp.tick(); choose = 1; const auto b0 = song.blocks[0]; bp.applyGroove(); say (title.contains ("THIS CHANGES THE SONG") && sameNotes (song.blocks[0], b0), "ALL TRACKS wasn't asked about"); choose = 0; bp.applyGroove(); say (! sameNotes (song.blocks[0], b0), "ALL TRACKS"); pr.history.undo(); bp.tick(); say (sameNotes (song.blocks[0], b0), "UNDO of ALL TRACKS");
            st.instrument = 40; bp.tick(); const int ph = bp.toPhrase (false); settle(); say (ph == 0 && st.view == V::Params, "TO PHRASE"); hook = hookWas;
            // saved and opened: everything this page keeps is there
            st.instrument = 40; ed.setView (V::Break); settle(); { const auto want = bp.state(); auto back = readBack (writeSong (song)); say (back != nullptr && back->instruments[40].lab != nullptr && *back->instruments[40].lab == want, "the file doesn't keep it"); }
            check (bad.isEmpty(), "into the song: asked first, CANCEL, empty lines only, REPLACE, UNDO, a new instrument for processed slices, blocks, a phrase, all tracks; the file" + (bad.isEmpty() ? juce::String() : " - WRONG: " + bad.joinIntoString ("; ")));
            // an instrument without a sample: said, and nothing breaks
            bad.clear(); st.instrument = 55; bp.tick(); settle(); for (int t = 0; t < 4; ++t) { bp.setTab (t); settle(); for (auto* c : bp.getChildren()) if (auto* k = dynamic_cast<juce::Button*> (c); k != nullptr && k->isVisible() && k != &bp.closeBtn && k != &bp.againBtn) { bool tabKey = false; for (auto& x : bp.tabs) tabKey = tabKey || k == &x; if (! tabKey && k->isEnabled() && k != &bp.trackBtn) bad.addIfNotAlreadyThere (k->getButtonText() + " can be pressed"); } } shotEd (ed, out, "pw19_lab_empty"); say (! bp.chopHere (false) && bp.makeBlock (false) < 0 && bp.saveNew (false) < 0 && ! bp.keepSlices (false), "something was made of nothing"); check (bad.isEmpty(), "no sample" + (bad.isEmpty() ? juce::String() : " - WRONG: " + bad.joinIntoString ("; ")));
        }
    }
