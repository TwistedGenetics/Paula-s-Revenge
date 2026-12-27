    // (PW.8 review, 27 Dec 2026) the owner's studio faults E01-E04 and the review's R01-R04
    static void pw8rBlock()
    {
        using K = juce::KeyPress; using V = PaulaProcessor::EditorState::View; using F = PaulaProcessor::FocusSection;
        line ("PW.8 REVIEW E01: Up / Down in BLOCK, as a real song plays - the sound card's delay included");
        juce::StringArray wrong; int tried = 0;
        for (int mode = 0; mode < 3; ++mode)   // stopped, BLOCK playing, SONG playing
            for (int delay : { 0, 1024, 9600 })   // samples between the engine and the ear (none; a studio interface; Bluetooth)
            {
                if (mode == 0 && delay > 0) continue;
                Rig r (22, 1440, 940); auto& ed = *r.ed; auto& pr = *r.proc; auto& st = pr.editorState; RealWindow w (r);
                pr.withLock ([&] { pr.song.tempo = 200; pr.song.speed = 3; for (auto& b : pr.song.blocks) b.lines = 16; });
                pr.deviceOutLatency = delay; ed.setView (V::Pattern); st.block = 1; st.seqPos = 1; st.line = 0; st.follow = true; ed.refreshAll(); pump (4);
                auto run = [&] (int blocks) { for (int i = 0; i < blocks; ++i) { r.play (1); ed.timerCallback(); } };
                w.click (w.at (ed.blockPanel, 0.3f, 0.06f)); settle();
                if (mode == 1) { ed.playBlockBtn.triggerClick(); settle(); } if (mode == 2) { ed.playSongBtn.triggerClick(); settle(); }
                run (30); const auto seqWas = pr.song.sequence;
                juce::String went, want; int b = st.block;
                for (int code : { K::downKey, K::upKey, K::upKey, K::downKey, K::downKey })
                {
                    b = juce::jlimit (0, 2, b + (code == K::downKey ? 1 : -1)); want << b << " ";
                    w.key (code); const int now = st.block; run (mode == 0 ? 4 : 260);   // (longer than two 16-line blocks: the block picked has started and gone round)
                    went << (now == st.block ? juce::String (now) : juce::String (now) + ">" + juce::String (st.block)) << " ";
                    if (mode == 1 && pr.player.playingBlock() != b) went << "(plays " << pr.player.playingBlock() << ") ";
                }
                ++tried;
                if (went != want || st.focus != F::Block || pr.song.sequence != seqWas || (mode != 0) != pr.player.isPlaying())
                    wrong.add (juce::String (mode == 0 ? "stopped" : mode == 1 ? "BLOCK playing" : "SONG playing") + ", " + juce::String (delay) + " samples late: " + went + "(wanted " + want + ")");
                ed.stopBtn.triggerClick(); settle(); pump (3);
            }
        check (wrong.isEmpty(), "E01: the block stepped to stays shown, and in BLOCK play is the one that plays, whatever the sound card's delay: " + juce::String (tried) + " cases" + (wrong.isEmpty() ? juce::String() : ", WRONG: " + wrong.joinIntoString ("; ")));
    }
    // E02: the owner's own case - one sample instrument, its track at +6, the master at 0, sends 0 %, POST - read from the meters he looks at
    static void pw8rMeters()
    {
        using V = PaulaProcessor::EditorState::View;
        line ("PW.8 REVIEW E02: one steady sample; what the track's meter, the MASTER strip and the top bar show, and what goes out (dB)");
        Rig r (22, 1440, 940); auto& ed = *r.ed; auto& pr = *r.proc; auto& mx = ed.getMixer();
        auto s = song(); s->sequence = { 0 }; s->blocks.assign (1, prv::Block {}); s->blocks[0].lines = 64; s->tempo = 125; s->speed = 6;
        auto& in = s->instruments[0]; in = prv::Instrument {}; in.name = "TONE"; in.data.resize (3200); in.loopStart = 0; in.loopLength = 3200; in.volume = 64;
        for (int l = 0; l < 64; l += 16) s->blocks[0].at (l, 0) = prv::Cell { 25, 1, 0, 0 };
        pr.replaceSong (std::move (*s)); ed.setView (V::Mixer); mx.showStrips(); settle();
        struct Got { float track, master, top, out; };
        auto db = [] (float g) { return juce::Decibels::gainToDecibels (g, -90.0f); };
        auto measure = [&] (float amp, float trackDb, float masterDb, int monitor, bool flatOff)
        {
            pr.player.stop(); juce::ignoreUnused (flatOff);
            pr.withLock ([&] { auto& d = pr.song.instruments[0].data; for (int i = 0; i < (int) d.size(); ++i) d[(size_t) i] = (int16_t) std::lround (32767.0 * amp * std::sin (2.0 * 3.14159265358979 * i / 160.0));
                               pr.song.mixer.ch[0].volumeDb = trackDb; pr.song.mixer.master.volumeDb = masterDb; });
            ed.setMasterPercent (monitor, false); r.play (60); pr.player.playSong (0, 0);
            float out = 0; juce::AudioBuffer<float> b (2, 480); juce::MidiBuffer m;
            for (int i = 0; i < 300; ++i) { b.clear(); pr.processBlock (b, m); if (i > 200) out = std::max (out, b.getMagnitude (0, 480)); ed.timerCallback(); }
            Got g { db (mx.stripFader (0)->levelNow()), db (std::max (mx.masterMeter()->levelNow(), mx.masterMeter()->levelNowR())), db (std::max (ed.outMeter.l, ed.outMeter.r)), db (out) };
            pr.player.stop(); return g;
        };
        juce::StringArray wrong; float worst = 0; bool everRed = false;
        float gritGap = 0;
        for (int plant = 2; plant >= 0; --plant)
        {
            pr.player.meterPlantAfterLimiter = plant == 2; pr.player.options.crunch8ch = plant != 0; ed.refreshAll();   // (8CH GRIT rounds the tracks' sum to 8 bits after their meters: a real change of the sound, so shown apart)
            line (plant == 1 ? "        NOW, 8CH GRIT on (the default; it rounds the mix to 8 bits, so quiet sounds differ a little):" : plant ? "        BEFORE (measured after the safety limiter):   sample  track fader  master fader  MONITOR |  track   MASTER  top bar |  sent out" : "        NOW, 8CH GRIT off:");
            float gap = 0;
            for (float amp : { 0.1f, 0.5f, 1.0f }) for (auto [t, m, mon] : { std::tuple<float, float, int> { 6.0f, 0.0f, 100 }, { 0.0f, 0.0f, 100 }, { -6.0f, 0.0f, 100 }, { 6.0f, -6.0f, 100 }, { 6.0f, 0.0f, 20 } })
            {
                const auto g = measure (amp, t, m, mon, true);
                line (juce::String::formatted ("        %48.1f  %11.0f  %12.0f  %6d%% | %6.2f  %7.2f  %7.2f |  %7.2f", (double) db (amp), (double) t, (double) m, mon, (double) g.track, (double) g.master, (double) g.top, (double) g.out));
                const float off = std::max (std::abs (g.master - (g.track + m)), std::abs (g.top - g.master));
                gap = std::max (gap, off);
                if (! plant) { worst = std::max (worst, off); everRed = everRed || g.master > 0.0f; if (off > 0.1f || g.track < -40.0f) wrong.add (juce::String (db (amp), 1) + " dB sample, track " + juce::String (t, 0) + ", master " + juce::String (m, 0)); }
            }
            if (plant == 1) gritGap = gap;
            if (plant == 2) check (gap > 2.0f, "E02 control: measured where it was, the check sees the owner's discrepancy (up to " + juce::String (gap, 2) + " dB)");
        }
        ed.setMasterPercent (100, false); prv::prefs().saveIfNeeded();   // (MONITOR is this computer's setting: the next program starts with it)
        check (wrong.isEmpty() && everRed, "E02: the same sound at the same settings reads the same on its track, the MASTER and the top bar; the master's fader takes off what it says; MONITOR moves none of them; an overload shows on the master too (largest difference "
               + juce::String (worst, 3) + " dB; with 8CH GRIT " + juce::String (gritGap, 2) + ")" + (wrong.isEmpty() ? juce::String() : " WRONG: " + wrong.joinIntoString ("; ")));
    }
    // R01: FREE DRAW with SNAP off puts points where the hand was; R04: the grid and snap keys remembered on this computer
    static void pw8rDraw()
    {
        using N = prv::ui::PolarNav; const int B = prv::kBankDraw0;
        line ("PW.8 REVIEW R01 / R04: FREE DRAW's places, and the DRAW keys remembered");
        Rig r (22, 1440, 940); auto& ed = *r.ed; auto& pr = *r.proc; pr.replaceSong (std::move (*pw7Song())); pr.updateMixerEffects(); pr.editorState.instrument = 1; ed.refreshAll();
        RealWindow w (r); ed.goNav (N::InstrFx); settle(); auto& dk = ed.bankDock; dk.selectSource (B + 1); settle(); auto& g = dk.graph();
        auto src = [&]() -> prv::ModExt& { return pr.song.instruments[1].bank.get()->src[B + 1].x; };
        auto at = [&] (float t, float v) { const auto a = g.plotArea(); return ed.getLocalPoint (&g, juce::Point<float> (a.getX() + a.getWidth() * t, a.getBottom() - a.getHeight() * v)); };
        std::vector<juce::Point<float>> hand;   // (what the hand did, as the graph reads it: t, v)
        auto stroke = [&] (const std::vector<juce::Point<float>>& path)
        {
            const juce::ModifierKeys down (juce::ModifierKeys::leftButtonModifier); hand.clear(); w.t += 900; juce::ModifierKeys::currentModifiers = {}; w.mouse (path[0], {}); juce::ModifierKeys::currentModifiers = down;
            for (const auto& p : path) { w.mouse (p, down); const auto l = g.getLocalPoint (&ed, p); const auto a = g.plotArea(); hand.push_back ({ juce::jlimit (0.0f, 1.0f, (l.x - a.getX()) / a.getWidth()), juce::jlimit (0.0f, 1.0f, (a.getBottom() - l.y) / a.getHeight()) }); }
            juce::ModifierKeys::currentModifiers = {}; w.mouse (path.back(), {}); pump (4);
        };
        auto path = [&] (float t0, float t1, int n) { std::vector<juce::Point<float>> p; for (int i = 0; i < n; ++i) { const float f = (float) i / (float) (n - 1); p.push_back (at (t0 + (t1 - t0) * f + 0.0021f * std::sin ((float) i * 1.7f), 0.5f + 0.38f * std::sin (f * 9.4f) * (1.0f - 0.4f * f))); } return p; };
        // the check itself: how many of the points inside a stretch lie on some even grid (8 .. 64 steps, the hidden 63 among them)
        auto onGrid = [] (const std::vector<float>& ts) { int most = 0; for (int n = 8; n <= 64; ++n) { int k = 0; for (float t : ts) k += std::abs (t * (float) n - std::round (t * (float) n)) < 0.004f * (float) n / 16.0f; most = std::max (most, k); } return ts.empty() ? 0.0f : (float) most / (float) ts.size(); };
        auto times = [&] { std::vector<float> v; for (int i = 1; i + 1 < src().numPts; ++i) v.push_back (src().pts[i].t); return v; };
        auto reset = [&] (bool snap) { pr.withLock ([&] { prv::ui::ModGraph::presetShape (src(), 0); }); dk.refresh(); g.draw.free = true; g.draw.snap = snap; g.draw.grid = 16; g.onDrawEdit(); };

        g.addDrawPoint (0.25f, 0.8f);   // (its bank is made at the first edit)
        reset (true); stroke (path (0.06f, 0.93f, 220)); const float snapped = onGrid (times()); bool onLines = true; for (float t : times()) if (t > 0.07f && t < 0.92f) onLines = onLines && std::abs (t * 16.0f - std::round (t * 16.0f)) < 1e-4f;
        reset (false); int u = pr.history.undoCount(); stroke (path (0.06f, 0.93f, 220)); const auto free1 = src(); const float loose = onGrid (times());
        int real = 0, inside = 0; float off = 0;
        for (int i = 1; i + 1 < free1.numPts; ++i) { ++inside; bool hit = false; for (const auto& h : hand) hit = hit || (std::abs (h.x - free1.pts[i].t) < 2e-6f && std::abs (h.y - free1.pts[i].v) < 2e-6f); real += hit; }
        for (const auto& h : hand) off = std::max (off, std::abs (h.y - (float) prv::modShapeAt (free1, h.x)));
        std::vector<float> hidden; for (float t : times()) hidden.push_back (std::round (t * 63.0f) / 63.0f);   // (the control: the same drawing put on the old hidden grid)
        check (snapped > 0.9f && onLines && onGrid (hidden) > 0.99f, "R01 control: the grid check sees SNAP ON's 16 divisions (" + juce::String (snapped * 100.0f, 0) + " %) and the old hidden 63 steps (" + juce::String (onGrid (hidden) * 100.0f, 0) + " %)");
        check (inside >= 12 && real == inside && loose < 0.8f && off < 0.03f && pr.history.undoCount() == u + 1, "R01: SNAP OFF: every one of the " + juce::String (inside) + " points is a place the hand was (" + juce::String (real) + "), on no even grid (at most " + juce::String (loose * 100.0f, 0) + " % by chance); the shape is within " + juce::String (off, 4) + " of the hand all the way; one undo step");
        bool vis = true; for (int gr : { 8, 32 }) { reset (false); g.draw.grid = gr; g.onDrawEdit(); stroke (path (0.06f, 0.93f, 220)); vis = vis && src() == free1; }
        check (vis, "R01: the grid shown (8, 16 or 32) changes nothing that is drawn with SNAP off");

        // undo, redo; saved and opened again: the same shape to the last bit
        pr.history.undo(); dk.refresh(); const bool undone = src().numPts == 3; pr.history.redo(); dk.refresh(); const bool redone = src() == free1;
        const auto mb = prv::writeSong (pr.song); auto back = std::make_unique<prv::Song>(); juce::String err; const bool read = prv::readSong (mb.getData(), mb.getSize(), *back, err); const auto& x2 = back->instruments[1].bank.get()->src[B + 1].x;
        bool alike = read && x2 == free1; for (int i = 0; i <= 1000 && alike; ++i) alike = prv::modShapeAt (x2, i / 1000.0) == prv::modShapeAt (free1, i / 1000.0);
        check (undone && redone && alike, juce::String ("R01: UNDO ") + (undone ? "yes" : "NO") + ", REDO " + (redone ? "yes" : "NO") + "; saved and opened again the curve is the same at 1001 places " + (alike ? "yes" : "NO"));

        // the slopes still bend one by one
        g.draw.free = false; g.onDrawEdit(); int sl = 1; for (int i = 1; i + 1 < src().numPts; ++i) if (! g.slopeFlat (i) && src().pts[i + 1].t - src().pts[i].t > src().pts[sl + 1].t - src().pts[sl].t) sl = i;
        const auto b0 = src(); g.bendSlope (sl, 0.6f, false); const float up = prv::ui::ModGraph::bendOf (src(), sl); g.bendSlope (sl, -0.4f, false); bool alone = true; for (int i = 0; i < b0.numPts; ++i) alone = alone && src().pts[i].t == b0.pts[i].t && src().pts[i].v == b0.pts[i].v && (i == sl || src().pts[i].curve == b0.pts[i].curve);
        check (alone && std::abs (up - 0.6f) < 1e-4f && std::abs (prv::ui::ModGraph::bendOf (src(), sl) + 0.4f) < 1e-4f, "R01: a slope of it bent up, then down; no other point or slope changes");

        // full: what is outside the stretch drawn never changes; never more than 64; with no room at all it says so
        auto fill = [&] (int n, float from, float to) { pr.withLock ([&] { auto& x = src(); prv::ui::ModGraph::presetShape (x, 0); x.numPts = n; for (int i = 0; i < n; ++i) x.pts[i] = { i == 0 ? 0.0f : i == n - 1 ? 1.0f : from + (to - from) * (float) i / (float) n, (float) ((i * 7) % 10) / 10.0f, i % 3 == 0 ? 0.3f : 0.0f }; }); dk.refresh(); g.draw.free = true; g.draw.snap = false; g.onDrawEdit(); };
        bool kept = true; juce::String said; int most = 0;
        for (int n : { 40, 62, 64 }) for (bool snap : { false, true })
        {
            fill (n, 0.0f, 0.5f); g.draw.snap = snap; g.draw.grid = 32; const auto was = src(); stroke (path (0.62f, 0.95f, 160)); most = std::max (most, src().numPts); said << " " << n << (snap ? " snapped" : " free") << ">" << src().numPts;
            for (int i = 0; i < was.numPts; ++i) { const auto& p = was.pts[i]; if (p.t > 0.60f && p.t < 0.97f) continue; bool there = false; for (int k = 0; k < src().numPts; ++k) there = there || (src().pts[k].t == p.t && src().pts[k].v == p.v); kept = kept && there; }
            for (int i = 1; i < src().numPts; ++i) kept = kept && src().pts[i].t > src().pts[i - 1].t;
        }
        check (kept && most <= prv::kModPoints, "R01: a nearly full shape: no point outside the stretch drawn moves, at most 64, in order (points before>after:" + said + ")");
        reset (false); stroke (path (0.2f, 0.8f, 90)); { auto p = path (0.7f, 0.3f, 90); stroke (p); } bool order = src().numPts <= prv::kModPoints; for (int i = 1; i < src().numPts; ++i) order = order && src().pts[i].t > src().pts[i - 1].t; float off2 = 0; for (const auto& h : hand) off2 = std::max (off2, std::abs (h.y - (float) prv::modShapeAt (src(), h.x)));
        check (order && off2 < 0.08f, "R01: drawn over again from right to left: in order, and it follows the last stroke (within " + juce::String (off2, 3) + ")");

        // R04
        g.draw = {}; g.resized(); w.click (w.at (g.gridKey[2])); w.click (w.at (g.snapKey)); w.click (w.at (g.snapLevelKey)); const auto song = prv::writeSong (pr.song);
        dk.selectSource (B + 2); settle(); const bool next = g.draw.grid == 32 && ! g.draw.snap && g.draw.snapLevel;
        prv::prefs().saveIfNeeded(); juce::PropertiesFile disk (prv::prefs().getFile(), juce::PropertiesFile::Options()); const bool onDisk = disk.getIntValue ("drawGrid") == 32 && ! disk.getBoolValue ("drawSnap", true) && disk.getBoolValue ("drawSnapLevel");
        bool again = false; { const juce::ScopedValueSetter<bool> k (Rig::keepDrawKeys, true); Rig q (22, 1440, 940); q.proc->replaceSong (std::move (*pw7Song())); q.proc->editorState.instrument = 1; q.ed->refreshAll(); q.ed->goNav (N::InstrFx); settle(); q.ed->bankDock.selectSource (B); settle(); const auto& dr = q.ed->bankDock.graph().draw; again = dr.grid == 32 && ! dr.snap && dr.snapLevel && ! dr.free; }
        const bool songSame = prv::writeSong (pr.song).matches (song.getData(), song.getSize()); for (auto* k : { "drawGrid", "drawSnap", "drawSnapLevel" }) prv::prefs().removeValue (k); prv::prefs().saveIfNeeded();
        check (next && onDisk && again && songSame, juce::String ("R04: CYCLE GRID, SNAP and Y SNAP: the next source has them ") + (next ? "yes" : "NO") + ", in the app's settings file " + (onDisk ? "yes" : "NO") + ", the app opened again " + (again ? "yes" : "NO") + "; the song is the same bytes " + (songSame ? "yes" : "NO"));
    }

    // E04: the transport right after REDO, on every POLAR page and size
    static void pw8rTransport()
    {
        using V = PaulaProcessor::EditorState::View; using N = prv::ui::PolarNav;
        line ("PW.8 REVIEW E04: the transport after REDO");
        juce::String wrong; int seen = 0;
        for (auto d : { std::pair<int, int> { 1024, 700 }, { 1280, 800 }, { 1440, 940 }, { 1920, 1080 }, { 2056, 1224 } })
        {
            Rig r (22, d.first, d.second); auto& ed = *r.ed; auto& st = r.proc->editorState; const float u = prv::ui::modern::live().s (1);
            const std::vector<prv::ui::PixButton*> row { &ed.menuBtn, &ed.loadBtn, &ed.saveBtn, &ed.undoBtn, &ed.redoBtn, &ed.playSongBtn, &ed.playBlockBtn, &ed.stopBtn, &ed.editBtn, &ed.loopBtn, &ed.followBtn };
            std::vector<int> first;
            for (int pg = 0; pg < 8; ++pg) for (bool dirty : { false, true })
            {
                if (pg == 0) ed.setView (V::Pattern); if (pg == 1) { ed.setView (V::Mixer); ed.getMixer().showStrips(); } if (pg == 2) ed.goNav (N::Groups); if (pg == 3) ed.goNav (N::InstrFx); if (pg == 4) ed.setView (V::Params); if (pg == 5) ed.setView (V::SampleEdit); if (pg == 6) ed.setView (V::Table); if (pg == 7) ed.setView (V::Matrix);
                if (dirty) r.proc->history.markChanged(); ed.timerCallback(); ed.timerCallback(); ed.resized(); settle(); ++seen;
                std::vector<int> xs; const prv::ui::PixButton* before = nullptr; juce::String bad;
                for (auto* b : row)
                {
                    xs.push_back (b->getX()); if (! b->isVisible() || b->getWidth() < 12) bad << " " << b->getButtonText() << " isn't shown";
                    if (before != nullptr) { const int gap = b->getX() - before->getRight(); const bool join = b == &ed.playSongBtn; if (gap < 1 || (float) gap > (join ? 14.0f : 5.0f) * u + 1.0f || b->getY() != before->getY()) bad << " " << b->getButtonText() << " " << gap << " px after " << before->getButtonText(); }
                    before = b;
                }
                if (ed.followBtn.getRight() + 4 > ed.tempoBox.getX() || ed.stepBox.getRight() < ed.getWidth() - (int) (30.0f * u) || ! (ed.tempoBox.getX() < ed.speedBox.getX() && ed.speedBox.getX() < ed.octBox.getX() && ed.octBox.getX() < ed.stepBox.getX())) bad << " BPM / SPD / OCT / STEP not at the right (FOLLOW ends at " << ed.followBtn.getRight() << ", BPM begins at " << ed.tempoBox.getX() << ")";
                if (first.empty()) first = xs; else if (xs != first) bad << " moved between pages or when the song changed";
                if (bad.isNotEmpty()) wrong << " [" << d.first << " x " << d.second << " page " << pg << (dirty ? " changed:" : ":") << bad << "]";
            }
            juce::ignoreUnused (st);
        }
        check (wrong.isEmpty(), "E04: MENU LOAD SAVE UNDO REDO SONG BLOCK STOP EDIT LOOP FOLLOW in one line from the left, BPM / SPD / OCT / STEP at the right, the same place on every page: " + juce::String (seen) + " views" + wrong);
    }
    // R03: every kind of strip with nought to eight effects, in every view and size; every control within reach
    static void pw8rMixer()
    {
        using V = PaulaProcessor::EditorState::View; using X = prv::FxType;
        line ("PW.8 REVIEW R03: STRIPS WITH 0 - 8 EFFECTS");
        const char* kept[] = { "mixerWidth", "mixerCompactView", "mixerFadersView" };
        const X kinds[8] = { X::Compressor, X::Drive, X::Delay, X::Reverb, X::Morph, X::Chorus, X::Compressor, X::Delay };
        for (auto d : { std::pair<int, int> { 1024, 700 }, { 1280, 800 }, { 1440, 940 }, { 1920, 1080 }, { 2056, 1224 } })
        {
            for (auto* k : kept) prv::prefs().removeValue (k);
            Rig r (22, d.first, d.second); auto& ed = *r.ed; auto& pr = *r.proc; auto& mx = ed.getMixer(); pr.replaceSong (std::move (*pw7Song())); ed.setView (V::Mixer); mx.showStrips(); settle();
            juce::StringArray bad; int views = 0, loads = 0, reached = 0, tall = 0; float least = 1e6f; juce::String where; std::map<int, float> travel;
            for (int groups = 0; groups < 2; ++groups) for (int width = 0; width < (groups ? 2 : 3); ++width) for (int dock = 0; dock < 2; ++dock) for (int mode = 0; mode < 3; ++mode)
            {
                if (mx.groupsViewShown() != (groups == 1)) { mx.showGroupsView (groups == 1); settle(); }
                mx.setStripWidth (width); if (mx.dockBelow != (dock == 1)) { mx.pickMod.triggerClick(); settle(); }
                (mode == 0 ? mx.compactBtn : mode == 1 ? mx.fullKey() : mx.fadersKey()).triggerClick(); settle(); ++views;
                const juce::String name = juce::String (groups ? "groups " : "tracks ") + (width == 0 ? "4 WIDE" : width == 1 ? "8" : "ALL 16") + (mode == 0 ? " COMPACT" : mode == 1 ? " FULL" : " FADERS") + (dock ? " + MODULATION" : "");
                // where everything in every strip is, whatever it says
                auto layout = [&] { std::vector<juce::Rectangle<int>> v; for (int i = 0; i < mx.stripCount(); ++i) { auto* s = mx.stripAt (i); if (! s->isVisible()) continue; v.push_back (s->getBounds()); for (auto* c : s->getChildren()) v.push_back (c->isVisible() ? c->getBounds() : juce::Rectangle<int>()); } return v; };
                std::vector<juce::Rectangle<int>> first;
                for (int n = 0; n <= 8; ++n)
                {
                    pr.withLock ([&] { auto& m = pr.song.mixer; for (int k = 0; k < 8; ++k)
                    {
                        auto put = [&] (int slot, bool on) { if (on) prv::initFxSlot (m.slot (slot), kinds[k]); else m.slot (slot) = prv::FxSlot {}; };
                        for (int t = 0; t < 16; ++t) put (prv::trackSlot (t, k), k < (n + t) % 9);   // (every strip another number, and every strip every number in turn)
                        for (int g = 0; g < 8; ++g) put (prv::groupSlot (g, k), k < (n + g) % 9);
                        put (prv::returnSlot (0, k), k < n); put (prv::returnSlot (1, k), k < 8 - n); put (prv::masterSlot (k), k < (n + 4) % 9);
                    } });
                    mx.refresh(); mx.tickMeters(); const auto now = layout(); ++loads;
                    if (first.empty()) first = now; else if (now != first) bad.add (name + ": moved with " + juce::String (n) + " effects");
                }
                // every control can be brought wholly into sight, under the strip's name
                const int room = mx.stripWindow().getHeight(), high = mx.stripPlan().height, was = mx.stripScroll(); std::set<std::pair<int, int>> out;
                const int most = std::max (0, high - room); std::vector<int> stops; for (int y = 0; y < most; y += 4) stops.push_back (y); stops.push_back (most);
                struct Seen { bool whole = false, top = false, bottom = false; int h = 0; }; std::map<std::pair<int, int>, Seen> can; const int head = most > 0 ? mx.stripPlan().head + prv::ui::modern::live().si (3) : 0;   // (what the pinned name covers)
                for (int y : stops)
                {
                    mx.scrollStrips (y);
                    for (int i = 0; i < mx.stripCount(); ++i)
                    {
                        auto* s = mx.stripAt (i); if (! s->isVisible()) continue; const auto kids = s->getChildren();
                        for (int c = 0; c < kids.size(); ++c) if (kids[c]->isVisible()) { const auto b = kids[c]->getBounds() + s->getPosition(); auto& q = can[{ i, c }]; q.h = b.getHeight(); const int over = mx.stripScroll() > 0 && b.getHeight() != mx.stripPlan().head ? head : 0; const bool side = b.getX() >= 0 && b.getRight() <= mx.stripWindow().getWidth(); q.whole = q.whole || (side && b.getY() >= over && b.getBottom() <= room); q.top = q.top || (side && b.getY() >= over && b.getY() + 20 <= room); q.bottom = q.bottom || (side && b.getBottom() <= room && b.getBottom() - 20 >= over); }
                    }
                }
                mx.scrollStrips (was);
                for (const auto& [k, q] : can) if (q.whole || (q.h > room - head && q.top && q.bottom)) { ++reached; tall += ! q.whole; } else bad.add (name + ": strip " + juce::String (k.first) + " control " + juce::String (k.second) + " can't be reached (window " + juce::String (room) + ", strip " + juce::String (high) + ")");
                float a = -1; for (int i = 0; i < mx.stripCount(); ++i) if (mx.stripAt (i)->isVisible()) { const float tr = mx.stripFader (i)->yOfDb (-60.0f) - mx.stripFader (i)->yOfDb (6.0f); if (a < 0) a = tr; else if (std::abs (tr - a) > 0.01f) bad.add (name + ": travel " + juce::String (tr, 1) + ", not " + juce::String (a, 1)); }
                if (a < least) { least = a; where = name; } if (! dock) travel[mode] = travel.count (mode) ? std::min (travel[mode], a) : a;
            }
            bad.removeDuplicates (false);
            check (views == 30 && loads == 270 && bad.isEmpty(), "R03 (" + juce::String (d.first) + " x " + juce::String (d.second) + "): tracks, groups, SEND A, SEND B and MASTER with 0 to 8 effects in " + juce::String (views) + " views: nothing in any strip moves by a pixel; " + juce::String (reached) + " controls all within reach (" + juce::String (tall) + " taller than what shows, from end to end by scrolling); fader travel, MODULATION shut: COMPACT "
                   + juce::String (travel[0], 0) + ", FULL " + juce::String (travel[1], 0) + ", FADERS " + juce::String (travel[2], 0) + " px; the shortest " + juce::String (least, 0) + " (" + where + ")" + (bad.isEmpty() ? juce::String() : " - WRONG " + juce::String (bad.size()) + ": " + bad.joinIntoString ("; ").substring (0, 900)));
        }
        for (auto* k : kept) prv::prefs().removeValue (k);
    }
    static juce::String systemPlace (juce::Component& c)   // (R02, NEW-050) where the system has a window, apart from where JUCE thinks it is
    {
       #if JUCE_LINUX
        static void* lib = dlopen ("libX11.so.6", RTLD_NOW | RTLD_GLOBAL); if (lib == nullptr || c.getPeer() == nullptr) return "-";
        using Open = void* (*) (const char*); using Root = unsigned long (*) (void*); using Tr = int (*) (void*, unsigned long, unsigned long, int, int, int*, int*, unsigned long*);
        static void* dpy = ((Open) dlsym (lib, "XOpenDisplay")) (nullptr); if (dpy == nullptr) return "-";
        using Geo = int (*) (void*, unsigned long, unsigned long*, int*, int*, unsigned*, unsigned*, unsigned*, unsigned*); int x = 0, y = 0, gx = 0, gy = 0; unsigned gw = 0, gh = 0, gb = 0, gd = 0; unsigned long child = 0, rt = 0; ((Geo) dlsym (lib, "XGetGeometry")) (dpy, (unsigned long) (juce::pointer_sized_int) c.getPeer()->getNativeHandle(), &rt, &gx, &gy, &gw, &gh, &gb, &gd); ((Tr) dlsym (lib, "XTranslateCoordinates")) (dpy, (unsigned long) (juce::pointer_sized_int) c.getPeer()->getNativeHandle(), ((Root) dlsym (lib, "XDefaultRootWindow")) (dpy), 0, 0, &x, &y, &child);
        return juce::String (x) + " " + juce::String (y) + " " + juce::String ((int) gw) + " " + juce::String ((int) gh);
       #else
        juce::ignoreUnused (c); return "not read here";
       #endif
    }
    // R02 (NEW-050): a plug-in's window opened many times over the app's window; where it was asked to go, where JUCE says it is, where the
    // system really has it - at once and after - so a wrong place says whose it is
    static void pw8rWindow()
    {
        line ("PW.8 REVIEW R02 (NEW-050): WHERE A PLUG-IN'S WINDOW OPENS");
        std::vector<juce::PluginDescription> found = realTestPlugins(); const juce::PluginDescription* fxd = nullptr; for (auto& d : found) if (! d.isInstrument) { fxd = &d; break; }
        if (fxd == nullptr) { line ("  NOT RUN  no real effect plug-in here"); return; }
        const char* env = std::getenv ("UI2_WINDOWS"); const int times = env != nullptr ? std::atoi (env) : 24;
        int right = 0, late = 0; juce::StringArray wrong;
        Rig r (22, 1200, 800); auto& pr = *r.proc; auto& mx = r.ed->getMixer(); r.ed->addToDesktop (juce::ComponentPeer::windowHasTitleBar | juce::ComponentPeer::windowIsResizable); r.ed->setVisible (true); prv_native::activateApp(); r.ed->toFront (true); pump (100);
        for (auto& d : found) pr.pluginHost.known.addType (d);
        pr.editorState.instrument = 1; r.ed->refreshAll(); r.ed->instruments.fxOnlyBtn.onClick(); pump (4); mx.fxTabBtn[0].onClick(); pump (3); chooseTestEffect (mx, fxd->name); waitUntil ([&] { return pr.pluginAt (mx.effectSlot()) != nullptr; }, 8000); pump (60);
        if (pr.pluginAt (mx.effectSlot()) == nullptr) { check (false, "R02: the test plug-in loaded"); return; }
        auto& inst = pr.pluginAt (mx.effectSlot())->instance();
        const auto* home = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay(); const auto area = home->userArea;
        for (int n = 0; n < times; ++n)
        {
            if (auto* o = pluginWindowFor (&inst)) { o->closeButtonPressed(); pump (60); pr.pluginHost.windowPos.clear(); }
            r.ed->setTopLeftPosition (area.getX() + 40 + (n * 37) % std::max (1, area.getWidth() - 1300), area.getY() + 40 + (n * 23) % std::max (1, area.getHeight() - 900)); pump (n % 3 == 0 ? 5 : 120);
            const auto app = r.ed->getScreenBounds(); pr.pluginHost.openWindow (inst, "R02", nullptr, -1);
            auto* w = pluginWindowFor (&inst); if (w == nullptr) { wrong.add ("no window"); continue; }
            juce::String log = "asked over " + app.toString() + ":"; const auto asked = w->getScreenBounds().getCentre(); const bool good0 = app.contains (asked); juce::Point<int> last;
            for (int ms : { 0, 20, 80, 200, 500 }) { if (ms) pump (ms); last = w->getScreenBounds().getCentre(); log << " [+" << ms << " JUCE " << w->getScreenBounds().toString() << " system " << systemPlace (*w) << "]"; }
            if (app.contains (last)) ++right; else wrong.add (juce::String (n) + ": " + (good0 ? "" : "asked wrongly, ") + log); late += ! good0;
        }
        line ("        " + juce::String (right) + " of " + juce::String (times) + " over the app's window" + (wrong.isEmpty() ? juce::String() : "; elsewhere: " + wrong.joinIntoString ("\n          ")));
        check (late == 0, "R02: Paula asks for the right place every time (" + juce::String (times) + " windows)");
        check (wrong.isEmpty(), "R02: and that is where the window stays");
        if (auto* o = pluginWindowFor (&inst)) { o->closeButtonPressed(); pump (60); }
    }
    // NEW-093 (Mac preflight 52098351126): a press under another window. One of ours over the app's still takes the press, is named, and nothing is moved for it
    static void pw8rCovered()
    {
        line ("PW.8, NEW-093: A PRESS UNDER ANOTHER WINDOW IS SEEN, AND SAYS WHOSE");
        Rig r (22, 1024, 700); RealWindow w (r); auto& b = r.ed->followBtn; const auto at = w.at (b); const bool was = b.getToggleState();
        w.click (at); settle(); const bool clear = b.getToggleState() != was && w.covered.isEmpty(); w.click (at); settle();
        struct Cover : juce::Component { Cover() { setName ("COVER"); setOpaque (true); } void paint (juce::Graphics& g) override { g.fillAll (juce::Colours::red); } } c;
        const auto spot = at * w.scale;   // (physical)
        auto g = [&] { return w.peer->localToGlobal (spot); };   // (asked each time: X may report the app's window 1 x 20 px on, its frame, after it is shown - NEW-050)
        auto place = [&] { return juce::Rectangle<int> (120, 80).withCentre ((g() / w.scale).toInt()); }; c.setBounds (place()); c.addToDesktop (0); c.setVisible (true); c.toFront (false); pump (120);
        auto over = [&] { return c.getPeer() != nullptr && c.getPeer()->getBounds().toFloat().reduced (8.0f).contains (g()); };   // (the control is one only if its window is really there)
        const auto first = c.getPeer()->getBounds(); if (! waitUntil (over, 1000)) { c.setBounds (place()); waitUntil (over, 2000); }
        const juce::String where = first.toString() + " then " + c.getPeer()->getBounds().toString() + ", the press at " + g().toString(); const bool there = over();
        const int said = RealWindow::coveredSaid; RealWindow::coveredSaid = 12;   // (planted: not among the run's own lines)
        const bool now = b.getToggleState(); w.click (at); settle(); const bool after = b.getToggleState(), blocked = after == now, named = w.covered.contains ("COVER"); RealWindow::coveredSaid = said;
        c.removeFromDesktop(); pump (60); waitUntil ([&] { return w.peer->contains (spot.toInt(), true); }, 3000); w.covered.clear(); w.click (at); settle(); const bool again = b.getToggleState() != after && w.covered.isEmpty();
        const bool ok = clear && there && named && again;
        check (ok, juce::String ("a press reaches a bare window ") + (clear ? "yes" : "NO") + "; under a window of ours it is seen and named " + (named ? "yes" : "NO (" + w.covered + ")") + "; the press then " + (blocked ? "goes to that window" : "still arrives (this platform's injected presses)") + "; that window gone, it reaches again " + (again ? "yes" : "NO") + (ok ? juce::String() : " - the window over it: " + where));
    }
