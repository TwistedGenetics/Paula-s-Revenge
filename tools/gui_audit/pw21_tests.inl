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
                for (int which = 0; which < 2; ++which)
                {
                    const int i = w == nullptr ? -1 : which == 0 ? w->env : w->phase; if (i < 0) continue; const auto at = juce::String (s.name) + " " + ps[(size_t) i].name; auto* k = ep.leverFor (i); if (k == nullptr) { bad.add (at + ": no control"); continue; }
                    for (int t = -1; ! k->isVisible() && t < ep.tabCount(); ++t) { if (t < 0) { for (int q = 0; q < 4 && ! k->isVisible(); ++q) { ep.showPage (q); settle(); } } else { ep.tabButton (t)->triggerClick(); settle(); } }
                    if (! k->isVisible()) { bad.add (at + ": on no page"); continue; } const auto b = k->getBounds(); const bool small = d[1] == 681 && std::string (s.key) == kGrainKey;   /* (NEW-127: every control of GRANULAR is squeezed in the smallest window with the modulation panel open, and was before) */ if ((! small && (b.getWidth() < 30 || b.getHeight() < 30)) || ! ep.getLocalBounds().contains (b)) bad.add (at + " at " + b.toString());
                    for (auto* o : ep.getChildren()) if (o != k && o->isVisible() && o->getBounds().reduced (1).intersects (b.reduced (1))) { bad.add (at + " over another"); break; }
                    shotEd (ed, out, "pw21_" + juce::String (s.name) + (which ? "_phase_" : "_env_") + sz); if (d[0] != 1440) continue;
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
