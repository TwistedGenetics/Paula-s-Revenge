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
            auto ink = [&] (int ln, float x) { const float y = rowAt (ln); double sx = 0, n = 0, low = 0; const auto back = img.getPixelAt ((int) ((x - 1.5f) * k), (int) ((y + rh * 0.5f) * k)); for (int py = (int) std::ceil ((y + 1.5f) * k); py < (int) ((y + rh - 1.5f) * k); ++py) for (int px = (int) ((x + cw * 0.08f) * k); px < (int) ((x + cw * 0.92f) * k); ++px)   /* (the level meter stands close beside the last column) */ { const auto c = img.getPixelAt (px, py); const double a = std::abs (c.getBrightness() - back.getBrightness()); if (a > 0.06) { sx += a * ((px + 0.5) / k - x); n += a; low = std::max (low, (py + 1.0) / k - y); } } return std::array<double, 3> { n > 0 ? sx / n : -1, low, n }; };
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
