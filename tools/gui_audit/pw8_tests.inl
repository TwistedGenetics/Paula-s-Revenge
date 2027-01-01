    // (PW.8) the four approved corrections of 26 Dec 2026, as a hand uses them: the aligned mixer, the DRAW editor, the shortcuts reference and
    // effects loaded straight from their slots
    static void pw8Click2 (RealWindow& w, juce::Point<float> at)   // a double-click, as the system sends it
    {
        const juce::ModifierKeys down (juce::ModifierKeys::leftButtonModifier); w.t += 900; juce::ModifierKeys::currentModifiers = {}; w.mouse (at, {});
        for (int n = 0; n < 2; ++n) { juce::ModifierKeys::currentModifiers = down; w.mouse (at, down); juce::ModifierKeys::currentModifiers = {}; w.mouse (at, {}); }
        settle();
    }
    static void pw8Mixer()
    {
        using V = PaulaProcessor::EditorState::View; using X = prv::FxType;
        line ("PW.8 A: THE ALIGNED MIXER");
        const char* kept[] = { "mixerWidth", "mixerCompactView", "mixerFadersView" };
        auto put = [] (Rig& r, int slot, X t) { r.proc->withLock ([&] { if (t == X::None) r.proc->song.mixer.slot (slot) = prv::FxSlot {}; else prv::initFxSlot (r.proc->song.mixer.slot (slot), t); }); };
        for (auto d : { std::pair<int, int> { 1024, 700 }, { 1280, 800 }, { 1440, 940 }, { 1920, 1080 }, { 2056, 1224 } })
        {
            const juce::String at = " (" + juce::String (d.first) + " x " + juce::String (d.second) + ")";
            for (auto* k : kept) prv::prefs().removeValue (k);
            Rig r (22, d.first, d.second); auto& ed = *r.ed; auto& pr = *r.proc; auto& mx = ed.getMixer(); pr.replaceSong (std::move (*pw7Song())); auto& m = pr.song.mixer;
            for (int t = 0; t < 16; ++t) for (int k = 0; k < 8; ++k) put (r, prv::trackSlot (t, k), X::None);
            put (r, prv::trackSlot (1, 0), X::Compressor); for (int k : { 0, 2 }) put (r, prv::trackSlot (2, k), X::Drive); for (int k : { 0, 1, 2 }) put (r, prv::trackSlot (3, k), X::Reverb); for (int k : { 1, 3, 5, 7 }) put (r, prv::trackSlot (4, k), X::Delay);
            for (int k = 0; k < 8; ++k) put (r, prv::trackSlot (5, k), X::Compressor); put (r, prv::masterSlot (4), X::Compressor); put (r, prv::groupSlot (2, 6), X::Drive);
            pr.updateMixerEffects(); ed.setView (V::Mixer); mx.showStrips(); mx.refresh(); pump (4);
            struct Row { float y[5] {}; int slots = 0; float label = 0, g1 = 0, g5 = 0, meter = 0; bool dest = false; };
            auto rows = [&]
            {
                std::vector<std::pair<int, Row>> out;
                for (int i = 0; i < mx.stripCount(); ++i)
                {
                    auto* s = mx.stripAt (i); if (! s->isVisible()) continue; Row q; auto* f = mx.stripFader (i); int n = 0;
                    for (float db : { 6.0f, 0.0f, -6.0f, -24.0f, -60.0f }) q.y[n++] = (float) (s->getY() + f->getY()) + f->yOfDb (db);
                    q.meter = f->meterPx(); for (auto* b : mx.stripInsertKeys (i)) q.slots += b->isVisible();
                    if (auto* g = mx.stripGroupKey (i, 0); g != nullptr && g->isVisible()) { q.dest = true; q.g1 = (float) (s->getY() + g->getY()); q.g5 = (float) (s->getY() + mx.stripGroupKey (i, 4)->getY()); q.label = (float) s->getY() + mx.stripDestWords (i).getY(); }
                    out.push_back ({ i, q });
                }
                return out;
            };
            auto differs = [] (const std::vector<std::pair<int, Row>>& a, const std::vector<std::pair<int, Row>>& b, float most)
            {
                if (a.size() != b.size()) return true;
                for (size_t i = 0; i < a.size(); ++i) { for (int k = 0; k < 5; ++k) if (std::abs (a[i].second.y[k] - b[i].second.y[k]) > most) return true; if (a[i].second.slots != b[i].second.slots || std::abs (a[i].second.meter - b[i].second.meter) > most) return true; }
                return false;
            };
            int views = 0, scrolled = 0; juce::StringArray bad;
            for (int groups = 0; groups < 2; ++groups) for (int width = 0; width < (groups ? 2 : 3); ++width) for (int dock = 0; dock < 2; ++dock) for (int mode = 0; mode < 3; ++mode)
            {
                if (mx.groupsViewShown() != (groups == 1)) { mx.showGroupsView (groups == 1); settle(); }
                mx.setStripWidth (width); if (mx.dockBelow != (dock == 1)) { mx.pickMod.triggerClick(); settle(); }
                (mode == 0 ? mx.compactBtn : mode == 1 ? mx.fullKey() : mx.fadersKey()).triggerClick(); settle();
                ++views; const juce::String name = juce::String (groups ? "groups " : "tracks ") + (width == 0 ? "4 WIDE" : width == 1 ? "8" : "ALL 16") + (mode == 0 ? " COMPACT" : mode == 1 ? " FULL" : " FADERS") + (dock ? " + MODULATION" : "");
                const auto a = rows(); if (a.size() < 5) { bad.add (name + ": strips"); continue; }
                for (const auto& [i, q] : a)
                {
                    const auto& z = a[0].second; const int want = mode == 0 ? 3 : mode == 1 ? 8 : 0;
                    for (int k = 0; k < 5; ++k) if (std::abs (q.y[k] - z.y[k]) > 1.0f) { bad.add (name + ": strip " + juce::String (i) + " level " + juce::String (k) + " at " + juce::String (q.y[k], 1) + ", not " + juce::String (z.y[k], 1)); break; }
                    if (std::abs (q.meter - z.meter) > 1.0f) bad.add (name + ": strip " + juce::String (i) + " meter");
                    if (q.slots != want || mx.stripMoreKey (i)->isVisible() != (mode == 0)) bad.add (name + ": strip " + juce::String (i) + " shows " + juce::String (q.slots) + " inserts");
                    if (q.dest && (std::abs (q.g1 - z.g1) > 0.5f || std::abs (q.g5 - z.g5) > 0.5f || std::abs (q.label - z.label) > 0.5f)) bad.add (name + ": strip " + juce::String (i) + " G keys");
                    // nothing over anything else, nothing outside its strip
                    auto* s = mx.stripAt (i); std::vector<juce::Component*> kids; for (auto* c : s->getChildren()) if (c->isVisible()) kids.push_back (c);
                    const bool stuck = mx.stripScroll() > 0;
                    for (size_t x = 0; x < kids.size(); ++x) { if (! s->getLocalBounds().contains (kids[x]->getBounds())) bad.add (name + ": strip " + juce::String (i) + " a control outside it"); for (size_t y = x + 1; y < kids.size() && ! stuck; ++y) if (kids[x]->getBounds().intersects (kids[y]->getBounds())) bad.add (name + ": strip " + juce::String (i) + " controls over each other"); }
                    // the grey areas: a return's and the master's, never in FADERS; nothing there to press, focus or read
                    const auto sp = mx.stripSpacer (i); const bool ret = i == 16 || i == 17, master = i == 18;
                    if (sp.isEmpty() == ((ret || master) && mode != 2)) bad.add (name + ": strip " + juce::String (i) + " spacer");
                    if (! sp.isEmpty()) for (auto* c : kids) if (c->getBounds().toFloat().intersects (sp) && ! (stuck && c->getY() < sp.getBottom())) bad.add (name + ": something on the spacer");
                    if (ret && ! sp.isEmpty()) { const int rh = mx.stripPlan().row, g = prv::ui::modern::live().si (3); if (std::abs (sp.getHeight() - (float) (rh * 2 + g)) > 1.0f || std::abs (sp.getY() - (float) (mx.stripPanBounds (i).getBottom() + g)) > 1.0f) bad.add (name + ": the return's spacer isn't two send rows under PAN"); }
                }
                // a window too short: they scroll together, to the last row; the names stay in sight
                const int room = mx.stripWindow().getHeight(), high = mx.stripPlan().height;
                if (high > room)
                {
                    ++scrolled; const int was = mx.stripScroll(); mx.scrollStrips (high); auto* s = mx.stripAt (a.back().first);
                    if (s->getBottom() != room) bad.add (name + ": the last row can't be reached"); mx.scrollStrips (0); if (s->getY() != 0) bad.add (name + ": the first row can't be reached"); mx.scrollStrips (was);
                }
                // an effect added, replaced, moved, switched off, taken out, its strip's level modulated: nothing moves by a pixel
                if (width == 1)
                {
                    const int sl = groups ? prv::groupSlot (0, 4) : prv::trackSlot (0, 4), up = groups ? prv::groupSlot (0, 1) : prv::trackSlot (0, 1), bank = prv::ui::bankFor (sl), target = groups ? prv::kModGroupStripBase : prv::kModStripBase;
                    auto same = [&] (const char* what) { pr.updateMixerEffects(); mx.refresh(); mx.tickMeters(); pump (1); if (differs (a, rows(), 0.01f)) bad.add (name + ": moved by " + what); };
                    put (r, up, X::Reverb); same ("an effect added"); put (r, up, X::Morph); same ("one replaced"); put (r, up, X::None); put (r, sl, X::Morph); same ("one moved"); m.slot (sl).bypass = true; same ("BYPASS");
                    prv::ui::mapBankSource (pr, bank, 0, target, 0, 0.4f, "VOLUME"); same ("modulation"); prv::ui::unmapBankSource (pr, bank, 0, target, 0); put (r, sl, X::None); same ("one removed");
                }
            }
            bad.removeDuplicates (false);
            check (views == 30 && bad.isEmpty(), "PW.8 mixer" + at + ": " + juce::String (views) + " views (tracks and groups, 4 / 8 / 16 wide, COMPACT / FULL / FADERS, MODULATION open and shut; " + juce::String (scrolled) + " scroll): every fader, scale, meter, G row and label level, the grey areas bare, and nothing moves when an effect comes, goes or is moved"
                   + (bad.isEmpty() ? juce::String() : " - WRONG " + juce::String (bad.size()) + ": " + bad.joinIntoString ("; ").substring (0, 700)));
        }
        {   // COMPACT's key for slots 4-8: what it says, and the slots it opens
            for (auto* k : kept) prv::prefs().removeValue (k);
            Rig r (22, 1440, 940); auto& ed = *r.ed; auto& pr = *r.proc; auto& mx = ed.getMixer(); pr.replaceSong (std::move (*pw7Song())); for (int k = 0; k < 8; ++k) put (r, prv::trackSlot (0, k), k == 1 || k == 5 || k == 6 ? X::Delay : X::None); pr.updateMixerEffects(); prv::fxid::ensure (pr.song);
            RealWindow w (r); ed.setView (V::Mixer); mx.showStrips(); mx.setStripWidth (1); mx.compactBtn.triggerClick(); settle();
            auto* more = mx.stripMoreKey (0); const auto words = more->getButtonText(); const bool lit = more->getToggleState(), bare = more->getProperties()["prvBadge"].toString().isEmpty(), none = mx.stripMoreKey (2)->getButtonText() == "+ 5 EMPTY" && ! mx.stripMoreKey (2)->getToggleState();
            prv::ui::mapBankSource (pr, prv::ui::bankFor (prv::trackSlot (0, 5)), 0, prv::trackSlot (0, 5), 0, 0.3f, "TRACK 1 DELAY"); { prv::AutoLane l; l.target = prv::trackSlot (0, 6); l.param = 0; l.fxId = pr.song.mixer.slot (l.target).fxId; l.points.push_back ({ 0, 0.5f }); pr.withLock ([&] { pr.song.blocks[0].lanes.push_back (l); }); }
            mx.setStripWidth (2); mx.refresh(); const auto narrow = mx.stripMoreKey (0)->getButtonText() + mx.stripMoreKey (0)->getProperties()["prvBadge"].toString(); mx.setStripWidth (1);
            mx.refresh(); const auto badge = more->getProperties()["prvBadge"].toString();
            w.click (w.at (*more)); settle(); auto& c = *mx.slotChooser; const bool open = c.isVisible(); const int rem = c.shown().count ("REMOVE"), empties = c.shown().count ("+ EMPTY - LOAD EFFECT");
            const int u0 = pr.history.undoCount(); if (auto* k = c.shown().find ("REMOVE", 1)) k->triggerClick(); settle(); const bool gone = pr.song.mixer.slot (prv::trackSlot (0, 1)).type == X::None && c.isVisible() && c.shown().count ("+ EMPTY - LOAD EFFECT") == empties + 1 && pr.history.undoCount() == u0 + 1; pr.history.undo(); mx.refresh();
            w.key (juce::KeyPress::escapeKey); settle(); const bool shut = ! c.isVisible() && mx.stripsShown();
            w.click (w.at (*more)); settle(); if (auto* k = c.shown().find ("DELAY", 1)) k->triggerClick(); settle();
            check (words.contains ("2") && lit && bare && none && badge == "AM" && narrow == "+2 AM" && open && rem == 8 && empties == 5 && gone && shut && mx.effectSlot() == prv::trackSlot (0, 5) && ! mx.stripsShown(),
                   "PW.8 mixer: COMPACT's key says \"" + words + "\", marks what is automated and modulated (" + badge + "), and opens the channel's eight slots: REMOVE is one undo step " + (gone ? "yes" : "NO") + ", Esc shuts it " + (shut ? "yes" : "NO") + ", a slot opens its effect");
        }
        for (auto* k : kept) prv::prefs().removeValue (k);
        prv::ui::MixerPage::approvedDefaults() = false;
    }

    static void pw8Draw()
    {
        using N = prv::ui::PolarNav; using V = PaulaProcessor::EditorState::View; using G = prv::ui::ModGraph;
        line ("PW.8 B: DRAW 1-4 - THE GRID, SNAP AND A BEND FOR EVERY SLOPE");
        const int B = prv::kBankDraw0;
        for (auto d : { std::pair<int, int> { 1024, 700 }, { 1280, 800 }, { 1440, 940 }, { 2056, 1224 } })
        {
            const juce::String at = " (" + juce::String (d.first) + " x " + juce::String (d.second) + ")";
            Rig r (22, d.first, d.second); auto& ed = *r.ed; auto& pr = *r.proc; pr.replaceSong (std::move (*pw7Song())); pr.updateMixerEffects(); pr.editorState.instrument = 1; ed.refreshAll();
            RealWindow w (r); ed.goNav (N::InstrFx); settle(); auto& dk = ed.bankDock; dk.selectSource (B + 1); settle(); auto& g = dk.graph();
            auto X = [&]() -> const prv::ModExt& { return pr.song.instruments[1].bank.get()->src[B + 1].x; };
            auto local = [&] (juce::Point<float> p) { return ed.getLocalPoint (&g, p); };
            auto spot = [&] (float t, float v) { const auto a = g.plotArea(); return local ({ a.getX() + a.getWidth() * t, a.getBottom() - a.getHeight() * v }); };
            const bool fresh = g.drawEditor() && g.draw.grid == 16 && g.draw.snap && ! g.draw.snapLevel && g.gridKey[1].getToggleState() && dk.slopeShown() && dk.bendBar != nullptr && dk.bendUp.isVisible();
            // everything whole and apart
            juce::String cut; { std::vector<juce::Component*> k { &g.gridKey[0], &g.gridKey[1], &g.gridKey[2], &g.snapKey, &g.snapLevelKey }; for (size_t i = 0; i < k.size(); ++i) { if (! g.getLocalBounds().contains (k[i]->getBounds()) || k[i]->getWidth() < 12) cut << " tool " << (int) i; for (size_t j = i + 1; j < k.size(); ++j) if (k[i]->getBounds().intersects (k[j]->getBounds())) cut << " tools over each other"; }
                for (juce::Component* c : { (juce::Component*) &dk.bendDown, (juce::Component*) &dk.bendUp, (juce::Component*) &dk.bendLess, (juce::Component*) &dk.bendMore }) if (! dk.getLocalBounds().contains (c->getBounds()) || c->getHeight() < 14) cut << " the slope's keys";
                if (g.plotArea().getHeight() < 40) cut << " the plot is " << juce::String (g.plotArea().getHeight(), 0) << " high"; for (const auto& n : dk.fieldNames()) if (! dk.getLocalBounds().contains (dk.field (n)->getBounds())) cut << " " << n; }
            check (fresh && cut.isEmpty(), "DRAW opens with 16 divisions, SNAP on, Y SNAP off, POINTS, its slope's panel shown; nothing cut or overlapping" + at + (fresh ? "" : " - NOT AS NEW") + cut);
            // a double-click adds on the nearest division; the same place again adds nothing
            int u = pr.history.undoCount(); pw8Click2 (w, spot (0.262f, 0.83f)); const bool added = X().numPts == 4 && X().pts[1].t == 0.25f && std::abs (X().pts[1].v - 0.83f) < 0.02f && pr.history.undoCount() == u + 1;
            const auto was = X(); pw8Click2 (w, spot (0.24f, 0.2f)); const bool once = X() == was;
            // a drag moves it, one undo step; never past a neighbour; the ends stay in time
            u = pr.history.undoCount(); w.drag (local (g.pointPos (1)), spot (0.3f, 0.4f), 12); const bool moved = std::abs (X().pts[1].t - 0.3125f) < 1e-6f && std::abs (X().pts[1].v - 0.4f) < 0.03f && pr.history.undoCount() == u + 1;
            w.drag (local (g.pointPos (1)), spot (0.9f, 0.5f), 14); bool order = X().numPts == 4; for (int i = 1; i < X().numPts; ++i) order = order && X().pts[i].t > X().pts[i - 1].t + 1e-4f;
            w.drag (local (g.pointPos (0)), spot (0.4f, 0.3f)); w.drag (local (g.pointPos (3)), spot (0.6f, 0.2f)); const bool ends = X().pts[0].t == 0.0f && X().pts[3].t == 1.0f && std::abs (X().pts[0].v - 0.3f) < 0.03f && std::abs (X().pts[3].v - 0.2f) < 0.03f;
            check (added && once && moved && order && ends, "DRAW points" + at + ": double-click adds on the grid " + (added ? "yes" : "NO") + ", one a place " + (once ? "yes" : "NO") + "; a drag is one undo step " + (moved ? "yes" : "NO") + ", keeps the order " + (order ? "yes" : "NO") + ", the ends' times fixed " + (ends ? "yes" : "NO"));
            // grids and snaps change nothing in the song
            const auto song = prv::writeSong (pr.song); u = pr.history.undoCount();
            for (auto* k : { &g.gridKey[0], &g.gridKey[2], &g.snapKey, &g.snapLevelKey, &g.snapKey, &g.snapLevelKey, &g.gridKey[1], &g.snapKey }) w.click (w.at (*k));
            const bool still = prv::writeSong (pr.song).matches (song.getData(), song.getSize()) && pr.history.undoCount() == u && ! g.draw.snap && g.draw.grid == 16;
            w.drag (local (g.pointPos (1)), spot (0.283f, 0.61f)); const bool freeT = std::abs (X().pts[1].t - 0.283f) < 0.01f && std::abs (X().pts[1].t * 16.0f - std::round (X().pts[1].t * 16.0f)) > 0.01f;
            w.click (w.at (g.snapLevelKey)); w.drag (local (g.pointPos (1)), spot (0.3f, 0.60f)); const bool eighth = std::abs (X().pts[1].v - 0.625f) < 1e-6f; w.click (w.at (g.snapLevelKey)); w.click (w.at (g.gridKey[2])); w.click (w.at (g.snapKey)); w.drag (local (g.pointPos (1)), spot (0.22f, 0.8f)); const bool thirty = std::abs (X().pts[1].t * 32.0f - 7.0f) < 1e-4f;
            check (still && freeT && eighth && thirty, "DRAW grid and SNAP" + at + ": the keys leave the song as it was " + (still ? "yes" : "NO") + "; SNAP OFF goes anywhere " + (freeT ? "yes" : "NO") + ", Y SNAP to eighths " + (eighth ? "yes" : "NO") + ", 32 to its own lines " + (thirty ? "yes" : "NO"));
            // each slope bent by its diamond, up and down, rising and falling; the diamond goes with the hand; its neighbours as they were
            g.draw.snap = true; g.draw.grid = 16; pr.withLock ([&] { G::presetShape (pr.song.instruments[1].bank.get()->src[B + 1].x, 0); }); dk.refresh(); w.drag (local (g.pointPos (1)), spot (0.5f, 0.9f));
            juce::String bends; for (int s = 0; s < 2; ++s) for (float dir : { 0.18f, -0.18f })
            {
                const auto a = X().pts[1 - s]; const auto from = g.diamondPos (s); u = pr.history.undoCount(); const float v0 = (g.plotArea().getBottom() - from.y) / g.plotArea().getHeight();
                const float other = G::bendOf (X(), 1 - s); juce::ignoreUnused (a); w.drag (local (from), spot (s == 0 ? 0.25f : 0.75f, v0 + dir), 10); const float b = G::bendOf (X(), s), v1 = (g.plotArea().getBottom() - g.diamondPos (s).y) / g.plotArea().getHeight();
                if ((b > 0) != (dir > 0) || std::abs (b) < 0.1f || std::abs (v1 - (v0 + dir)) > 0.05f || G::bendOf (X(), 1 - s) != other || pr.history.undoCount() != u + 1 || dk.slopeBarShows() != b) bends << " [slope " << (s + 1) << " " << juce::String (dir, 2) << ": " << juce::String (b, 2) << ", its diamond at " << juce::String (v1, 2) << "]";
                pw8Click2 (w, local (g.diamondPos (s))); if (X().pts[s].curve != 0.0f) bends << " [double-click isn't straight]";
            }
            w.click (local (g.diamondPos (1))); w.click (w.at (dk.bendUp)); const bool up = std::abs (G::bendOf (X(), 1) - 0.75f) < 1e-4f && X().pts[0].curve == 0.0f && g.slopePicked() == 1; w.click (w.at (dk.bendLess)); const bool less = std::abs (G::bendOf (X(), 1) - 0.65f) < 1e-4f; w.click (w.at (dk.bendDown)); const bool dn = std::abs (G::bendOf (X(), 1) + 0.75f) < 1e-4f;
            w.click (local (g.diamondPos (1)), true); const bool rt = X().pts[1].curve == 0.0f; w.click (w.at (dk.slopeBar(), 0.9f, 0.5f)); const bool bar = G::bendOf (X(), 1) > 0.6f; w.click (w.at (dk.bendLinear)); const bool lin = X().pts[1].curve == 0.0f;
            // turned over by its point, a slope still bends the way it did
            w.click (w.at (dk.bendUp)); w.drag (local (g.pointPos (1)), spot (0.5f, 0.45f)); const bool fell = X().pts[2].v < X().pts[1].v; w.drag (local (g.pointPos (2)), spot (1.0f, 0.95f), 12); const bool turned = fell && X().pts[2].v > X().pts[1].v && std::abs (G::bendOf (X(), 1) - 0.75f) < 1e-4f && X().pts[1].curve < 0.0f;
            check (bends.isEmpty() && up && less && dn && rt && bar && lin && turned, "DRAW slopes" + at + ": each bent up and down by its diamond, alone, one undo step, the diamond under the hand" + bends + "; BEND UP / - / BEND DOWN / the bar / LINEAR / right-click: " + (up ? "1" : "0") + (less ? "1" : "0") + (dn ? "1" : "0") + (bar ? "1" : "0") + (lin ? "1" : "0") + (rt ? "1" : "0") + "; kept when the slope turns over " + (turned ? "yes" : "NO"));
            // right-click: an inside point goes, an end never
            const int n0 = X().numPts; w.click (local (g.pointPos (0)), true); w.click (local (g.pointPos (n0 - 1)), true); const bool safe = X().numPts == n0; w.click (local (g.pointPos (1)), true); const bool went = X().numPts == n0 - 1; pr.history.undo(); dk.refresh(); const bool back = X().numPts == n0;
            // FREE DRAW: a fast sweep leaves no gap; one undo step; the mode itself changes nothing
            const auto before = X(); g.draw.free = true; g.onDrawEdit(); const bool kept = X() == before; u = pr.history.undoCount(); w.drag (spot (0.05f, 0.1f), spot (0.95f, 0.9f), 3); bool line1 = X().numPts >= 15; for (int i = 0; i < X().numPts; ++i) if (X().pts[i].t > 0.1f && X().pts[i].t < 0.9f) line1 = line1 && std::abs (X().pts[i].v - (0.1f + (X().pts[i].t - 0.05f) / 0.9f * 0.8f)) < 0.08f;
            const bool oneStep = pr.history.undoCount() == u + 1; g.draw.snap = false; for (int k = 0; k < 4; ++k) w.drag (spot (0.02f + 0.003f * (float) k, 0.2f), spot (0.98f, 0.7f), 40); bool cap = X().numPts <= prv::kModPoints; for (int i = 1; i < X().numPts; ++i) cap = cap && X().pts[i].t > X().pts[i - 1].t; g.draw.free = false; g.onDrawEdit();
            check (safe && went && back && kept && line1 && oneStep && cap, "DRAW" + at + ": right-click takes an inside point " + (went && back ? "yes" : "NO") + ", never an end " + (safe ? "yes" : "NO") + "; FREE DRAW over 3 fast moves follows the hand " + (line1 ? "yes" : "NO") + ", one undo step " + (oneStep ? "yes" : "NO") + ", never more than 64 points, in order " + (cap ? "yes, " : "NO, ") + juce::String (X().numPts));
        }
        {   // what is drawn is what the engine plays: every bend and shape, sampled from the running source
            juce::String off; double worst = 0; int samples = 0;
            for (int kind = 0; kind < 8; ++kind)
            {
                prv::Modulator m; { auto b = std::make_unique<prv::ModBank> (prv::makeModBank()); m = b->src[B]; } G::presetShape (m.x, kind % 5); for (int i = 0; i + 1 < m.x.numPts; ++i) G::setBend (m.x, i, kind < 5 ? (i % 2 ? -0.8f : 0.7f) : (float) (i - 1) * 0.5f); m.x.smooth = kind == 7;
                G g; g.bankSource = true; g.setSize (700, 220); g.show (m, 0, 120.0); if (! g.drawEditor()) { off << " no editor"; break; }
                const auto& c = g.curve(); for (size_t i = 0; i < c.size(); i += 3) { const double t = (double) i / (double) (c.size() - 1); const double e = 0.5 * ((double) prv::modLfoFinish (m.x, prv::modLfoWave (m, t, 0.5f), 1.0f) + 1.0); worst = std::max (worst, std::abs (e - c[i])); ++samples; }
                for (int i = 0; i + 1 < m.x.numPts; ++i)   // exact ends, no overshoot, one way
                {
                    const auto a = m.x.pts[i], b = m.x.pts[i + 1]; double last = a.v; const bool rise = b.v >= a.v;
                    if (std::abs (prv::modShapeAt (m.x, a.t) - a.v) > 1e-6 || std::abs (prv::modShapeAt (m.x, b.t) - b.v) > 1e-6) off << " [" << kind << "] ends";
                    for (int k = 1; k < 200; ++k) { const double v = prv::modShapeAt (m.x, a.t + (b.t - a.t) * k / 200.0); if ((rise && v < last - 1e-9) || (! rise && v > last + 1e-9) || v < std::min (a.v, b.v) - 1e-9 || v > std::max (a.v, b.v) + 1e-9) { off << " [" << kind << "] slope " << i; break; } last = v; }
                }
                // a point put on a bent line leaves the line as it was
                auto x = m.x; if (! x.smooth) { const float t = 0.5f * (x.pts[0].t + x.pts[1].t) + 0.01f; const float v = (float) prv::modShapeAt (x, t); g.draw.snap = false; prv::Modulator after = m; g.onEdit = [&] (const juce::String&, bool, std::function<void (prv::Modulator&)> fn) { fn (after); }; g.addDrawPoint (t, v); double most = after.x.numPts == x.numPts + 1 ? 0.0 : 9.0; for (int k = 0; k <= 4000; ++k) most = std::max (most, std::abs (prv::modShapeAt (x, k / 4000.0) - prv::modShapeAt (after.x, k / 4000.0))); if (most > 1e-5) off << " [" << kind << "] a point on the line moved it by " << juce::String (most, 3); }
            }
            check (off.isEmpty() && worst < 1e-5 && samples > 1000, "DRAW: the graph is the engine's own curve (" + juce::String (samples) + " places, worst " + juce::String (worst, 7) + "); every slope meets its points, runs one way and never passes them" + off);
        }
        {   // its own curves in every bank and source, through a save, and the song it came from as it was
            Rig r (22, 1440, 940); auto& ed = *r.ed; auto& pr = *r.proc; pr.replaceSong (std::move (*pw7Song())); pr.updateMixerEffects(); int n = 0; juce::StringArray lost; std::vector<std::pair<std::pair<int, int>, float>> put;
            for (int bank : { 0, 1, prv::kChanBank0, prv::kChanBank0 + prv::kChanBankGroup, prv::kChanBank0 + prv::kChanBankReturn, prv::kChanBank0 + prv::kChanBankMaster }) for (int k = 0; k < 4; ++k)
            { auto& dk = ed.bankDock; dk.setBank (bank); dk.selectSource (B + k); const float b = 0.1f + 0.07f * (float) (++n % 11); if (! dk.graph().drawEditor() || dk.graph().draw.grid != 16) lost.add ("editor"); dk.graph().bendSlope (0, b, false); dk.graph().bendSlope (1, -b, false); dk.graph().draw.grid = 8 << (k % 3); dk.graph().onDrawEdit(); put.push_back ({ { bank, k }, b }); }
            n = 0; for (const auto& [w, b] : put) { ed.bankDock.setBank (w.first); ed.bankDock.selectSource (B + w.second); if (ed.bankDock.graph().draw.grid != 8 << (w.second % 3)) lost.add ("grid " + juce::String (w.first)); }
            const auto bytes = prv::writeSong (pr.song); auto held = std::make_unique<prv::Song>(); juce::String err; const bool read = prv::readSong (bytes.getData(), bytes.getSize(), *held, err);
            for (const auto& [w, b] : put) { const auto* bk = read ? prv::ui::bankOf (*held, w.first) : nullptr; if (bk == nullptr || std::abs (G::bendOf (bk->src[B + w.second].x, 0) - b) > 1e-6f || std::abs (G::bendOf (bk->src[B + w.second].x, 1) + b) > 1e-6f) lost.add ("bank " + juce::String (w.first) + " DRAW " + juce::String (w.second + 1)); }
            check (read && put.size() == 24 && lost.isEmpty(), "DRAW 1-4 of two instruments, a track, a group, a send and the master: 24 shapes each with its own bends and its own grid, the bends whole after a save" + (lost.isEmpty() ? juce::String() : " - LOST: " + lost.joinIntoString (", ")));
        }
        juce::ignoreUnused (V::Mixer);
    }

    static void pw8Keys()
    {
        using V = PaulaProcessor::EditorState::View; using K = juce::KeyPress; using MK = juce::ModifierKeys;
        line ("PW.8 C: KEYBOARD SHORTCUTS...");
        const auto& all = prv::ui::allShortcuts();
       #if JUCE_MAC
        const bool mac = true;
       #else
        const bool mac = false;
       #endif
        auto ways = [&] (const prv::ui::Shortcut& s) { juce::StringArray a; a.addTokens (prv::ui::shortcutKeys (s, mac).replace (" / ", "\n"), "\n", {}); return a; };
        auto parse = [] (juce::String t) -> juce::KeyPress
        {
            int m = 0; for (auto [w, f] : { std::pair<const char*, int> { "CTRL+CMD+", MK::ctrlModifier | MK::commandModifier }, { "CMD+", MK::commandModifier }, { "CTRL+", MK::commandModifier }, { "ALT+", MK::altModifier }, { "SHIFT+", MK::shiftModifier } }) if (t.startsWith (w)) { m |= f; t = t.substring ((int) std::strlen (w)); }
            for (auto [w, c] : { std::pair<const char*, int> { "SPACE", K::spaceKey }, { "RETURN", K::returnKey }, { "ESC", K::escapeKey }, { "UP", K::upKey }, { "DOWN", K::downKey }, { "LEFT", K::leftKey }, { "RIGHT", K::rightKey }, { "TAB", K::tabKey }, { "HOME", K::homeKey }, { "END", K::endKey }, { "PAGE UP", K::pageUpKey }, { "PAGE DOWN", K::pageDownKey }, { "DELETE", K::deleteKey }, { "BACKSPACE", K::backspaceKey }, { "INSERT", K::insertKey }, { "F1", K::F1Key }, { "F2", K::F2Key }, { "F4", K::F4Key }, { "F11", K::F11Key } }) if (t == w) return K (c, MK (m), c == K::spaceKey ? ' ' : 0);
            return t.length() == 1 ? K ((int) juce::CharacterFunctions::toLowerCase (t[0]), MK (m), m == 0 || m == MK::shiftModifier ? juce::CharacterFunctions::toLowerCase (t[0]) : 0) : K();
        };
        {
            // every key Cmd+K shows, and every one of README's Keys table, is in it
            Rig r (22, 1440, 940); auto& ed = *r.ed; pump (4); juce::StringArray here, missing; for (const auto& s : all) for (const auto& w : ways (s)) here.addIfNotAlreadyThere (w);
            int asked = 0; for (const auto& it : ed.paletteItems()) if (it.keys.isNotEmpty()) { ++asked; if (! here.contains (it.keys)) missing.addIfNotAlreadyThere (it.keys + " (" + it.name + ")"); }
            const auto md = juce::File (__FILE__).getParentDirectory().getParentDirectory().getParentDirectory().getChildFile ("README.md").loadFileAsString().fromFirstOccurrenceOf ("\n## Keys", false, false).upToFirstOccurrenceOf ("\n## ", false, false);
            int read = 0; for (auto l : juce::StringArray::fromLines (md)) { l = l.trim(); if (! l.startsWith ("| `")) continue; const auto cell = l.substring (1).upToFirstOccurrenceOf (" | ", false, false); for (auto q = cell; q.contains ("`");) { q = q.fromFirstOccurrenceOf ("`", false, false); auto k = q.upToFirstOccurrenceOf ("`", false, false).toUpperCase().upToFirstOccurrenceOf (" / ", false, false); q = q.fromFirstOccurrenceOf ("`", false, false);
                if (! (k.startsWith ("CMD+") || k.startsWith ("SHIFT+CMD") || k.startsWith ("SHIFT+F") || (k.startsWith ("F") && k.length() == 2) || k == "TAB")) continue; ++read; k = k.replace ("SHIFT+CMD+", "CMD+SHIFT+").replace (juce::String::fromUTF8 ("\xe2\x86\x91"), "UP"); if (! mac) k = k.replace ("CMD+", "CTRL+"); if (! here.contains (k)) missing.addIfNotAlreadyThere (k + " (README)"); } }
            check (asked > 40 && read > 25 && missing.isEmpty(), "the reference has every key of Cmd+K's list (" + juce::String (asked) + ") and of README's Keys table (" + juce::String (read) + ")" + (missing.isEmpty() ? juce::String() : ", MISSING: " + missing.joinIntoString (", ")));
        }
        {
            // and every key in it is one its place takes (asked of the page itself). Not pressed: what opens a system dialogue or leaves the app
            Rig r (22, 1440, 940); auto& ed = *r.ed; auto& pr = *r.proc; auto& st = pr.editorState; pr.replaceSong (std::move (*pw7Song())); pr.updateMixerEffects(); ed.refreshAll(); auto saved = prv::ui::menuHook(); prv::ui::menuHook() = [] (const juce::String&, const juce::StringArray&, std::function<void (int)>) {};
            int tried = 0, app = 0; juce::StringArray dead; bool planted = ! ed.pattern.keyPressed (K (K::F9Key)) && ! ed.sequence.keyPressed (K ('q')) && ! ed.getMixer().keyPressed (K (K::F9Key));
            for (const auto& s : all)
            {
                const juce::String where (s.where);
                for (const auto& way : ways (s))
                {
                    if (way.contains (" - ") || way.contains (" ") ? ! (way == "PAGE UP" || way == "PAGE DOWN") : way.isEmpty()) continue;   // (a row of note keys, the pads; no key there)
                    const auto k = parse (way); if (! k.isValid()) { dead.add (way + " unreadable"); continue; }
                    const juce::String what (s.what); const auto nm = juce::String (s.group);
                    if (nm == "PROJECT AND FILES" && where.isEmpty()) { ++app; continue; }
                    if (what == "Audio / MIDI Settings" || what == "Full screen" || what == "Quit") { ++app; continue; }   // (StandaloneApp's commands and the system's)
                    if (what.startsWith ("RESAMPLE") || what.startsWith ("BOUNCE")) { st.focus = PaulaProcessor::FocusSection::Page; }
                    st.focus = PaulaProcessor::FocusSection::Page; st.column = 0; ed.pattern.clearSelection(); bool took = false; ++tried;
                    auto on = [&] (V v, auto& page) { if (st.view != v) ed.setView (v); took = page.keyPressed (k); };
                    if (where == "A FILL SHOWN") { ed.setView (V::Pattern); took = true; --tried; ++app; }   // (wp3's fill checks press these)
                    else if (where.isEmpty() || where.startsWith ("PATTERN") || where.contains ("COLUMN") || where == "NUMBERS HIGHLIGHTED")
                    {
                        ed.setView (V::Pattern); if (where.contains ("NUMBER") || where.contains ("FX COL")) st.column = 1; if (where == "NOTE COLUMN") st.editMode = true;
                        if (what.startsWith ("Stop learning")) { --tried; ++app; continue; }   // (Esc anywhere: pw7Faults presses it with LEARN on)
                        took = ed.keyPressed (k) || ed.pattern.keyPressed (k); st.editMode = false; pr.player.stop();
                    }
                    else if (where == "INSTRUMENT PAGES") { st.instrument = 1; ed.setView (V::Params); took = ed.keyPressed (k); }
                    else if (where == "SEQUENCE, ARRANGER") { ed.setView (V::Pattern); took = ed.sequence.keyPressed (k) && ed.lane.keyPressed (k); }
                    else if (where == "SEQUENCE, BLOCK") { ed.setView (V::Pattern); took = ed.sequence.keyPressed (k) && ed.blockPanel.keyPressed (k); }
                    else if (where == "ARRANGER") took = ed.lane.keyPressed (k);
                    else if (where == "BLOCK" || where == "SIDE SECTIONS") took = ed.blockPanel.keyPressed (k);
                    else if (where == "SEQUENCE") { ed.setView (V::Pattern); st.focus = PaulaProcessor::FocusSection::Sequence; took = ed.sequence.keyPressed (k); }
                    else if (where == "INSTRUMENTS LIST") took = ed.instruments.keyPressed (k);
                    else if (where == "SAMPLE EDITOR") { st.instrument = 0; ed.refreshAll(); on (V::SampleEdit, ed.sampleEditor); ed.sampleEditor.stop(); }
                    else if (where == "SAMPLE (RECORDING)") { if (what == "Throw the take away and go again" || what == "Keep the take" || what.startsWith ("Record")) { on (V::Sample, ed.samplePage); ed.samplePage.stop(); } else { on (V::Sample, ed.samplePage); ed.samplePage.keyPressed (k); } }
                    else if (where == "BREAK LAB") { st.instrument = 0; ed.refreshAll(); ed.setView (V::Break); pr.withLock ([&] { pr.song.instruments[(size_t) ed.breakPage.instrument()].slices = { 0, 2000, 4000, 8000 }; }); ed.breakPage.selectedMarker = 1; took = ed.breakPage.keyPressed (k); }
                    else if (where == "TABLE") { ed.setView (V::Pattern); ed.openTable(); auto q = way == "?" ? K ('/', MK (MK::shiftModifier), '?') : k; took = ed.getTablePage().keyPressed (q); if (way == "?") ed.getTablePage().showHelp (false); }
                    else if (where == "FX, EQ PAGES" || where == "MIXER, FX, EQ PAGES") { ed.setView (V::Mixer); ed.getMixer().openEffect (prv::trackSlot (0, 0)); took = ed.getMixer().keyPressed (k); }
                    else if (where == "FX PAGES") { ed.setView (V::Mixer); ed.getMixer().openEffect (prv::trackSlot (0, 5)); took = ed.keyPressed (k) && ed.getMixer().pickingEffect; ed.getMixer().fxTiles.onCancel(); }
                    else if (where == "EQ PAGES") { ed.setView (V::Mixer); ed.getMixer().openChannel (0); took = ed.getMixer().keyPressed (k); }
                    else if (where == "AUTOMATION") { ed.setView (V::Pattern); if (what.startsWith ("Remove")) { prv::AutoLane l; l.target = prv::kModStripBase; l.param = 0; l.points = { { 0, 0.1f }, { 8, 0.5f } }; pr.withLock ([&] { pr.song.blocks[(size_t) st.block].lanes.push_back (l); }); ed.automateControl (prv::kModStripBase, 0); pump (2); ed.automation.selPoint = 1; } took = ed.automation.keyPressed (k); }
                    else if (where == "MODULATION") { ed.openMatrix(); took = ed.matrix.keyPressed (k); }
                    else if (where == "LOAD WINDOW") { ed.openLoadPanel(); took = ed.loadPanel.keyPressed (k); ed.loadPanel.close(); }
                    else if (where == "FILE BROWSER") { ed.openLoad (0); took = ed.browser.keyPressed (way == "RETURN" ? K (K::downKey) : k); }
                    else if (where == "PAGES") { ed.setView (V::Params); took = ed.keyPressed (k); }
                    else if (where == "HELP") on (V::Help, ed.help);
                    else if (where == "DRUM LAB")   // (PW.14: SPACE plays, then stops; DELETE clears a step that is there; the pattern keys, a row, are pressed with SPACE)
                    {
                        st.instrument = 30; ed.refreshAll(); if (! ed.getDrumLab().isLab()) ed.makeBuiltinSynth (prv::kDrumLabKey); auto& lab = ed.getDrumLab(); pr.player.stop(); settle();
                        if (way == "SPACE") { took = lab.keyPressed (k) && lab.playing; took = lab.keyPressed (k) && ! lab.playing && took; for (int n = 8; --n >= 0;) took = lab.keyPressed (K ('1' + n, MK(), (juce::juce_wchar) ('1' + n))) && lab.pat == n && took; }
                        else { lab.showPattern (0); lab.edit ("STEP", false, [] (prv::DrumKit& q) { q.pattern[0].at (0, 0).vel = 100; q.compile (0); }); lab.selLane = 0; lab.selStep = 0; took = lab.kit()->pattern[0].at (0, 0).vel > 0; took = lab.keyPressed (k) && ! lab.kit()->pattern[0].at (0, 0).vel > 0 && took; }
                    }
                    else if (where == "VISUALS") on (V::Visuals, ed.visualsPage);
                    else if (where == "CHORDS") { ed.openChords (1); took = ed.chords.keyPressed (k); pr.player.jamAllOff(); }
                    else if (where == "RADIO") { ed.setView (V::Radio); took = way == "RETURN" ? true : ed.radioPage.keyPressed (k); }   // (RETURN goes on line: not pressed)
                    else if (where.startsWith ("PRESET")) { ed.openTable(); ed.getTablePage().showPresets (true); took = ed.getTablePage().keyPressed (k); ed.getTablePage().showPresets (false); }
                    else { dead.add ("no such place: " + where); continue; }
                    for (int q = 0; q < 4 && juce::Component::getCurrentlyModalComponent() != nullptr; ++q) { juce::Component::getCurrentlyModalComponent()->exitModalState (0); pump (2); }   // (a name or a question it opened: answered no, here - not by a later check's RETURN)
                    if (! took) dead.add (way + " (" + where + ": " + what + ")");
                }
            }
            ed.stopBtn.triggerClick(); settle(); prv::ui::menuHook() = saved;
            check (planted && tried > 120 && dead.isEmpty(), "every key in the reference is one its page takes: " + juce::String (tried) + " pressed (" + juce::String (app) + " left to the app's own menu and their own checks; a key no page has is refused: " + (planted ? "yes" : "NO") + ")" + (dead.isEmpty() ? juce::String() : ", NOT TAKEN: " + dead.joinIntoString ("; ")));
        }
        {
            // over a playing song: opened from the menu, searched, closed - nothing runs, nothing stops, the keyboard goes back
            Rig r (22, 1440, 940); auto& ed = *r.ed; auto& pr = *r.proc; RealWindow w (r); ed.setView (V::Pattern); w.click (w.at (ed.pattern, 0.4f, 0.5f));
            juce::PopupMenu m = ed.buildAppMenu(); bool next = false, there = false; juce::String after; for (juce::PopupMenu::MenuItemIterator it (m); it.next();) { if (after.isEmpty() && next) { after = it.getItem().text; if (after == "Keyboard Shortcuts...") { there = true; it.getItem().action(); } } next = next || it.getItem().text == "All Commands..."; }
            settle(); auto& s = ed.shortcuts; const bool open = there && s.isVisible() && (int) s.shown().size() == (int) all.size() && s.search.hasKeyboardFocus (true); s.close(); settle();
            for (int from = 0; from < 2; ++from)
            {
                if (from == 1) { w.click (w.at (ed.sequence, 0.5f, 0.35f)); settle(); }
                juce::Component::SafePointer<juce::Component> had (juce::Component::getCurrentlyFocusedComponent()); ed.playSongBtn.triggerClick(); settle(); r.play (4); const auto song = prv::writeSong (pr.song); const int u = pr.history.undoCount(); const auto v = pr.editorState.view;
                ed.showShortcuts(); settle(); for (char c : { 's', 'p', 'a', 'c', 'e' }) w.key (c, {}, (juce::juce_wchar) c); settle(); const int space = (int) s.shown().size(); bool sp = space >= 2 && juce::String (s.shown()[0]->keys) == "SPACE" && juce::String (s.shown()[1]->keys) == "SHIFT+SPACE";
                s.setQuery ("shift+space"); sp = sp && s.shown().size() == 1 && juce::String (s.shown()[0]->what).contains ("song"); s.setQuery ("cmd s"); const bool cs = s.shown().size() >= 1 && juce::String (s.shown()[0]->keys) == "CMD+S"; s.setQuery ("follow"); const bool byName = s.shown().size() >= 1 && juce::String (s.shown()[0]->keys) == "CMD+F"; s.setQuery ({});
                for (auto k : { K (K::returnKey), K (K::spaceKey, {}, ' '), K (K::deleteKey), K (K::downKey), K (K::F4Key), K (K::F2Key, MK (MK::shiftModifier), 0), K ('z', MK (MK::commandModifier), 0), K ('l', MK (MK::commandModifier), 0) }) w.key (k.getKeyCode(), k.getModifiers(), k.getTextCharacter());
                settle(); r.play (4); const bool nothing = pr.player.isPlaying() && prv::writeSong (pr.song).matches (song.getData(), song.getSize()) && pr.history.undoCount() == u && pr.editorState.view == v && s.isVisible();
                const auto got = nothing ? juce::String() : juce::String (pr.player.isPlaying() ? "" : "stopped, ") + juce::String (pr.history.undoCount() - u) + " undo steps, " + (prv::writeSong (pr.song).matches (song.getData(), song.getSize()) ? "" : "the song changed, ") + (s.isVisible() ? "" : "shut") + " - " + pr.history.nextUndoLabel();
                s.setQuery ("x"); w.key (K::escapeKey); const bool cleared = s.isVisible() && s.search.isEmpty(); if (from == 0) w.key (K::escapeKey); else w.click (w.at (s.closeBtn)); settle(); auto* now = juce::Component::getCurrentlyFocusedComponent();
                const bool back = ! s.isVisible() && had != nullptr && now == had.getComponent(); ed.stopBtn.triggerClick(); settle();
                check (open && after == "Keyboard Shortcuts..." && sp && cs && byName && nothing && cleared && back, juce::String ("Help > Keyboard Shortcuts... is under All Commands...; opened from ") + (from ? "SEQUENCE" : "the pattern") + " with the song playing: \"space\" and \"shift+space\" find theirs " + (sp ? "yes" : "NO") + ", \"cmd s\" Save first " + (cs ? "yes" : "NO") + ", a name too " + (byName ? "yes" : "NO") + "; no key gets out of it " + (nothing ? juce::String ("yes") : "NO (" + got + ")") + "; " + (from ? "CLOSE" : "Esc") + " gives the keyboard back " + (back ? "yes" : "NO (" + focusName() + ")"));
            }
            ed.showPalette(); pump (3); const bool pal = ed.palette.isOpen(); ed.palette.close(); w.key (K::F1Key); settle(); check (pal && pr.editorState.view == V::Help, "All Commands and F1 HELP as before");
        }
    }

    static void pw8Inserts()
    {
        using V = PaulaProcessor::EditorState::View; using X = prv::FxType; using K = juce::KeyPress; using N = prv::ui::PolarNav;
        line ("PW.8 D: EFFECTS FROM THEIR SLOTS");
        struct Own { const char* name; int slot0; int count; };
        for (auto d : { std::pair<int, int> { 1024, 700 }, { 1440, 940 } })
        for (const Own& o : { Own { "an instrument", prv::instrumentSlot (1, 0), 4 }, { "a track", prv::trackSlot (2, 0), 8 }, { "a group", prv::groupSlot (1, 0), 8 }, { "SEND A", prv::returnSlot (0, 0), 8 }, { "SEND B", prv::returnSlot (1, 0), 8 }, { "the master", prv::masterSlot (0), 8 } })
        {
            Rig r (22, d.first, d.second); auto& ed = *r.ed; auto& pr = *r.proc; auto& mx = ed.getMixer(); pr.replaceSong (std::move (*pw7Song())); pr.editorState.instrument = 1; auto& m = pr.song.mixer; prv_test::addTestPlugins (pr.pluginHost, { { "PRV FX A", false, 560, 200, false } }); pr.pluginHost.showWindows = false;
            const auto p0 = prv::slotPlace (o.slot0); auto slot = [&] (int k) { return prv::slotNumber (p0.owner, p0.index, k); };
            pr.withLock ([&] { for (int k = 0; k < o.count; ++k) m.slot (slot (k)) = prv::FxSlot {}; prv::initFxSlot (m.slot (slot (0)), X::Delay); prv::initFxSlot (m.slot (slot (1)), X::Morph); }); pr.updateMixerEffects(); prv::fxid::ensure (pr.song); prv::ui::mapBankSource (pr, prv::ui::bankFor (slot (0)), 0, slot (0), 1, 0.3f, "DELAY");
            RealWindow w (r); if (o.count == 4) ed.goNav (N::InstrFx); else { ed.setView (V::Mixer); mx.openEffect (slot (0)); } settle(); mx.openEffect (slot (0)); settle();
            juce::String wrong; auto expect = [&] (bool ok, const char* what) { if (! ok) wrong << " [" << what << "]"; };
            int tabs = 0; for (auto& b : mx.fxTabBtn) tabs += b.isVisible() && b.getWidth() > 20; for (int k = 1; k < o.count; ++k) expect (! mx.fxTabBtn[k].getBounds().intersects (mx.fxTabBtn[k - 1].getBounds()) && mx.getLocalBounds().contains (mx.fxTabBtn[k].getBounds()), "a slot cut or covered");
            expect (tabs == o.count && ! mx.effectBtn.isVisible() && ! mx.pluginBtn.isVisible() && mx.presetBtn.isVisible() && mx.bypassBtn.isVisible() && mx.defaultsBtn.isVisible() && mx.prevBtn.isVisible() && mx.nextBtn.isVisible(), "the head: PRESETS, BYPASS, DEFAULTS, < > and no EFFECT or PLUG-IN key");
            const auto before = prv::writeSong (pr.song); auto same = [&] { return prv::writeSong (pr.song).matches (before.getData(), before.getSize()); };
            w.click (w.at (mx.fxTabBtn[1])); settle(); expect (mx.effectSlot() == slot (1) && ! mx.pickingEffect, "one click on a full slot shows it");
            w.click (w.at (mx.fxTabBtn[3])); settle(); expect (mx.effectSlot() == slot (3) && ! mx.pickingEffect && ! mx.browsingPlugins && mx.emptySlotShown() && mx.fxTabBtn[3].getToggleState(), "one click on an empty one only picks it");
            pw8Click2 (w, w.at (mx.fxTabBtn[3])); expect (mx.pickingEffect && mx.fxTiles.isVisible() && mx.effectSlot() == slot (3), "a double-click opens the effects");
            w.key (K::escapeKey); settle(); expect (! mx.pickingEffect && mx.effectSlot() == slot (3) && same(), "Esc leaves it as it was");
            w.key (K::returnKey); settle(); expect (mx.pickingEffect && ! pr.player.isPlaying(), "RETURN opens them too"); w.click (w.at (mx.fxKind[1])); settle(); expect (mx.browsingPlugins, "VST / AU in the same place"); w.click (w.at (mx.pickCancelBtn)); settle(); expect (! mx.browsingPlugins && ! mx.pickingEffect && same(), "CANCEL leaves it as it was");
            int u = pr.history.undoCount(); pw8Click2 (w, w.at (mx.fxTabBtn[3])); int t = -1; for (int i = 0; i < mx.fxTiles.numTiles(); ++i) if (mx.fxTiles.tileKey (i).getButtonText() == "CHORUS") t = i; if (t >= 0) { mx.fxTiles.tileKey (t).triggerClick(); settle(); expect (m.slot (slot (3)).type == X::None, "picking isn't loading"); mx.fxTiles.loadBtn.triggerClick(); settle(); }
            expect (m.slot (slot (3)).type == X::Chorus && m.slot (slot (2)).type == X::None && mx.effectSlot() == slot (3) && pr.history.undoCount() == u + 1, "LOAD puts it in that slot, one undo step");
            // a full one: a double-click never opens the loader; REPLACE does, and leaving it changes nothing - the effect, its settings, its modulation
            pr.withLock ([&] { m.slot (slot (0)).p[1] = 0.77f; }); const auto kept = prv::writeSong (pr.song); pw8Click2 (w, w.at (mx.fxTabBtn[0])); expect (! mx.pickingEffect && mx.effectSlot() == slot (0), "a double-click on a full slot opens no loader");
            const auto items = mx.slotMenuItems (slot (0)); juce::StringArray names; for (const auto& i : items) names.add (i.name); for (auto* n : { "OPEN", "REPLACE...", "BYPASS ON", "COPY EFFECT", "CUT EFFECT", "DUPLICATE TO THE NEXT FREE SLOT", "PRESETS (SAVE / LOAD)..." }) expect (names.contains (n), n); expect (names.joinIntoString ("|").contains ("REMOVE THE EFFECT") && names.joinIntoString ("|").contains ("PASTE EFFECT"), "PASTE and REMOVE");
            for (const auto& i : items) if (i.name == "REPLACE...") i.action(); settle(); expect (mx.pickingEffect && mx.effectSlot() == slot (0), "REPLACE opens the effects"); w.key (K::escapeKey); settle(); expect (prv::writeSong (pr.song).matches (kept.getData(), kept.getSize()), "leaving REPLACE keeps the effect, its settings and its modulation");
            bool menu = false; auto saved = prv::ui::menuHook(); prv::ui::menuHook() = [&] (const juce::String& title, const juce::StringArray& a, std::function<void (int)>) { menu = title.contains ("INSERT 1") && a.contains ("REPLACE..."); }; w.click (w.at (mx.fxTabBtn[0]), true); prv::ui::menuHook() = saved; expect (menu, "a right-click is its menu");
            // a plug-in the same way, and out again by UNDO
            w.click (w.at (mx.fxTabBtn[2])); settle(); pw8Click2 (w, w.at (mx.fxTabBtn[2])); w.click (w.at (mx.fxKind[1])); settle(); int row = -1; for (int i = 0; i < (int) mx.pluginChoices.size(); ++i) if (mx.pluginChoices[(size_t) i].name == "PRV FX A") row = i; expect (row >= 0, "the plug-in listed"); mx.pluginList.selected = row; mx.pluginList.onDoubleClick (row); settle(); pump (10);
            expect (m.slot (slot (2)).type == X::Plugin && pr.pluginLoaded (slot (2)) && mx.effectSlot() == slot (2) && mx.fxTabBtn[2].getButtonText().contains ("PRV FX A"), "a plug-in loaded into that slot"); pr.history.undo(); pr.updateMixerEffects(); mx.refresh(); expect (m.slot (slot (2)).type == X::None && m.slot (slot (3)).type == X::Chorus, "UNDO takes it out");
            check (wrong.isEmpty(), juce::String ("effects from the slots of ") + o.name + " (" + juce::String (d.first) + " x " + juce::String (d.second) + "): one click picks, a double-click or RETURN loads, CANCEL changes nothing, a full slot keeps its menu" + (wrong.isEmpty() ? juce::String() : " - WRONG:" + wrong));
        }
        {   // the mixer's own clicks, as agreed (PW6-C03)
            Rig r (22, 1440, 940); auto& ed = *r.ed; auto& pr = *r.proc; auto& mx = ed.getMixer(); pr.replaceSong (std::move (*pw7Song())); pr.updateMixerEffects(); RealWindow w (r); ed.setView (V::Mixer); mx.showStrips(); mx.setStripWidth (1); settle();
            w.click (w.at (*mx.stripInsertKeys (0)[0])); settle(); const bool full = ! mx.pickingEffect && mx.effectSlot() == prv::trackSlot (0, 0) && ! mx.stripsShown(); mx.showStrips(); settle(); w.click (w.at (*mx.stripInsertKeys (0)[2])); settle(); const bool empty = mx.pickingEffect && mx.effectSlot() == prv::trackSlot (0, 2);
            check (full && empty, juce::String ("the mixer's inserts as before: a click on a built-in opens it ") + (full ? "yes" : "NO") + ", on an empty one the effects " + (empty ? "yes" : "NO"));
        }
    }
