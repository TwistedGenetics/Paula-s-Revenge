    // Owner, 27 Dec 2026 (docs/tasks/PW8_POLAR_ONLY_AND_DELIVERY_2026-12-27.md s1, s3): POLAR is the app's one look. As the app ships: nothing let in
    static void polarOnly()
    {
        line ("POLAR ONLY: NO OTHER SKIN CAN BE CHOSEN, AND A SAVED ONE OPENS IN POLAR");
        using T = prv::ui::Theme; const int polar = T::kPolar; const int kOld = 25;   // (the looks there once were, by the number a project keeps)
        auto isPolar = [&] (PaulaEditor& e) { return e.proc.editorState.skin == polar && T::lightPalette().paper == prv::ui::pc (0xff101721) && prv::ui::modern::live().accent == prv::ui::pc (0xff39c5f0); };
        {   // the first start: nothing saved yet
            PaulaProcessor p; p.prepareToPlay (48000, 480); std::unique_ptr<PaulaEditor> e (dynamic_cast<PaulaEditor*> (p.createEditor())); pump (30);
            check (isPolar (*e) && e->getConstrainer()->getMinimumWidth() == 1280 && e->getConstrainer()->getMinimumHeight() == 800, "a first start opens in POLAR, with POLAR's smallest window");
        }
        Rig r (22); auto& ed = *r.ed;
        check (isPolar (ed), "the test's POLAR window is the shipped one ");
        // nothing on the screen, in the menu or in Cmd+K offers one
        juce::StringArray offers;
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
        for (int k = -1; k <= kOld; ++k)
        {
            Rig a (22); a.proc->editorState.instrument = 3; a.proc->editorState.crt = (k & 1) != 0; auto m = saved (*a.proc); a.ed.reset();
            if (auto x = tree (m); x != nullptr)   // (as the app that had it wrote it: its number, and DARK or not; the first and last are numbers no version had)
            {
                std::function<void (juce::XmlElement&)> set = [&] (juce::XmlElement& e) { if (e.hasAttribute ("skin")) e.setAttribute ("skin", k < 0 ? -5 : k == kOld ? 999 : k); if (e.hasAttribute ("dark")) e.setAttribute ("dark", k != 0 && k != 5 && k != 11 ? 1 : 0); for (auto* c : e.getChildIterator()) set (*c); };
                set (*x); m.reset(); juce::AudioProcessor::copyXmlToBinary (*x, m);
            }
            PaulaProcessor q; q.prepareToPlay (48000, 480); q.setStateInformation (m.getData(), (int) m.getSize());
            const bool loaded = q.editorState.skin == polar && q.editorState.darkSkin && q.editorState.instrument == 3 && q.editorState.crt == ((k & 1) != 0);
            std::unique_ptr<PaulaEditor> e (dynamic_cast<PaulaEditor*> (q.createEditor())); pump (4); const bool shown = isPolar (*e); e.reset();
            const auto notes = [] (PaulaProcessor& p) { juce::int64 h = 0; for (auto& b : p.song.blocks) for (auto& row : b.rows) for (auto& c : row) h = h * 31 + c.note * 65536 + c.instr * 256 + c.cmd * 16 + c.param; return h; };
            PaulaProcessor z; z.prepareToPlay (48000, 480); { auto m2 = saved (q); z.setStateInformation (m2.getData(), (int) m2.getSize()); }
            if (! loaded || ! shown || notes (q) != notes (*a.proc) || z.editorState.skin != polar || z.song.sequence != a.proc->song.sequence) bad.add (juce::String (k) + (loaded ? "" : " load") + (shown ? "" : " shown") + (notes (q) != notes (*a.proc) ? " notes" : ""));
        }
        check (bad.isEmpty(), "a project saved in each of the " + juce::String (kOld) + " old looks, and with numbers no version had, opens in POLAR: its notes, its place and CRT as saved; saved again and reopened the same" + (bad.isEmpty() ? juce::String() : " - WRONG: " + bad.joinIntoString (", ")));
    }
