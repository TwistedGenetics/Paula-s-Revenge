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
