    // Owner, 27 Dec 2026 (docs/tasks/PW8_POLAR_ONLY_AND_DELIVERY_2026-12-27.md s1, s3): POLAR is the app's one look. As the app ships: nothing let in
    static void polarOnly()
    {
        line ("POLAR ONLY: NO OTHER SKIN CAN BE CHOSEN, AND A SAVED ONE OPENS IN POLAR");
        using T = prv::ui::Theme; const int polar = (int) T::SkinId::Polar;
        T::retiredSkins = false;
        auto isPolar = [&] (PaulaEditor& e) { return e.skinId() == polar && T::skin.id == T::SkinId::Polar && T::presentationOf ((T::SkinId) e.skinId()) == T::Presentation::Modern && e.isPolarR2(); };
        {   // the first start: nothing saved yet
            PaulaProcessor p; p.prepareToPlay (48000, 480); std::unique_ptr<PaulaEditor> e (dynamic_cast<PaulaEditor*> (p.createEditor())); pump (30);
            check (isPolar (*e) && e->getConstrainer()->getMinimumWidth() == 1280 && e->getConstrainer()->getMinimumHeight() == 800, "a first start opens in POLAR, with POLAR's smallest window");
        }
        Rig r (22); auto& ed = *r.ed; auto& st = r.proc->editorState;
        check (isPolar (ed), "the test's POLAR window is the shipped one (no retired skin let in)");
        // asked for one directly: still POLAR
        int other = 0; for (int i = -1; i <= T::kSkins; ++i) { ed.setSkin (i); other += isPolar (ed) ? 0 : 1; }
        T::setSkin (false); const bool light = T::skin.id == T::SkinId::Polar; T::setSkin (true);
        check (other == 0 && light && T::skin.id == T::SkinId::Polar, "asked for any of the " + juce::String (T::kSkins) + " looks by number, or for light or dark: POLAR every time (" + juce::String (other) + " not)");
        // nothing on the screen, in the menu or in Cmd+K offers one
        juce::StringArray offers;
        if (ed.skinBtn.isVisible()) offers.add ("the skin key");
        std::function<void (const juce::PopupMenu&)> walk = [&] (const juce::PopupMenu& m) { for (juce::PopupMenu::MenuItemIterator it (m); it.next();) { auto& i = it.getItem(); if (i.text.containsIgnoreCase ("skin")) offers.add ("menu: " + i.text); if (i.subMenu != nullptr) walk (*i.subMenu); } };
        walk (ed.buildAppMenu()); bool crt = false;
        for (const auto& c : ed.paletteItems()) { if (c.name.startsWithIgnoreCase ("SKIN") || c.name.containsIgnoreCase ("SKIN:")) offers.add ("Cmd+K: " + c.name); if (c.name.startsWith ("CRT")) crt = true; }
        check (offers.isEmpty() && crt, "no skin key, no Skin menu, no SKIN in Cmd+K; CRT still there" + (offers.isEmpty() ? juce::String() : " - FOUND: " + offers.joinIntoString (", ")));
        // the look the footer had: its other keys, in order, none over another
        juce::StringArray over; juce::Rectangle<int> last; for (auto* b : std::initializer_list<juce::Component*> { &ed.audioBtn, &ed.viewBtn, &ed.panelsBtn, &ed.specBtn, &ed.fx2Btn, &ed.autoBtn, &ed.recAutoBtn, &ed.tableNavBtn, &ed.radioBtn }) { if (! b->isVisible() || b->getX() < last.getRight()) over.add (b->getBounds().toString()); last = b->getBounds(); }
        check (over.isEmpty(), "the footer's other keys are all there, side by side" + (over.isEmpty() ? juce::String() : " - WRONG: " + over.joinIntoString (" / ")));
        // projects saved with every one of the old skins, by the app that had them: the same song, in POLAR, and saved as POLAR (which the earlier builds know)
        juce::StringArray bad;
        auto saved = [] (PaulaProcessor& p) { juce::MemoryBlock m; p.getStateInformation (m); return m; };
        auto tree = [] (const juce::MemoryBlock& m) { std::unique_ptr<juce::XmlElement> x (juce::AudioProcessor::getXmlFromBinary (m.getData(), (int) m.getSize())); return x; };
        for (int k = -1; k <= T::kSkins; ++k)
        {
            T::retiredSkins = true; Rig a (juce::jlimit (0, T::kSkins - 1, k)); a.proc->editorState.instrument = 3; a.proc->editorState.crt = (k & 1) != 0; auto m = saved (*a.proc); a.ed.reset();
            if (auto x = tree (m); x != nullptr && (k < 0 || k == T::kSkins))   // (a number no version ever had)
            {
                std::function<void (juce::XmlElement&)> set = [&] (juce::XmlElement& e) { if (e.hasAttribute ("skin")) e.setAttribute ("skin", k < 0 ? -5 : 999); for (auto* c : e.getChildIterator()) set (*c); };
                set (*x); m.reset(); juce::AudioProcessor::copyXmlToBinary (*x, m);
            }
            T::retiredSkins = false;
            PaulaProcessor q; q.prepareToPlay (48000, 480); q.setStateInformation (m.getData(), (int) m.getSize());
            const bool loaded = q.editorState.skin == polar && q.editorState.darkSkin && q.editorState.instrument == 3 && q.editorState.crt == ((k & 1) != 0);
            std::unique_ptr<PaulaEditor> e (dynamic_cast<PaulaEditor*> (q.createEditor())); pump (4); const bool shown = isPolar (*e); e.reset();
            const auto notes = [] (PaulaProcessor& p) { juce::int64 h = 0; for (auto& b : p.song.blocks) for (auto& row : b.rows) for (auto& c : row) h = h * 31 + c.note * 65536 + c.instr * 256 + c.cmd * 16 + c.param; return h; };
            PaulaProcessor z; z.prepareToPlay (48000, 480); { auto m2 = saved (q); z.setStateInformation (m2.getData(), (int) m2.getSize()); }
            if (! loaded || ! shown || notes (q) != notes (*a.proc) || z.editorState.skin != polar || z.song.sequence != a.proc->song.sequence) bad.add (juce::String (k) + (loaded ? "" : " load") + (shown ? "" : " shown") + (notes (q) != notes (*a.proc) ? " notes" : ""));
        }
        T::retiredSkins = false;
        check (bad.isEmpty(), "a project saved in each of the " + juce::String (T::kSkins) + " old looks, and with numbers no version had, opens in POLAR: its notes, its place and CRT as saved; saved again and reopened the same" + (bad.isEmpty() ? juce::String() : " - WRONG: " + bad.joinIntoString (", ")));
        // the control: let in, a retired one does show - so the checks above can fail
        wear (ed, 21); const bool lets = T::skin.id == T::SkinId::Mutator && ed.skinBtn.isVisible(); wear (ed, 22);
        check (lets && isPolar (ed) && ! ed.skinBtn.isVisible() && st.skin == polar, "control: MUTATOR shows only when the test lets it in, and POLAR comes back whole");
    }
