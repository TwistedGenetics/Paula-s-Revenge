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
        check (wrong.isEmpty() && everRed, "E02: the same sound at the same settings reads the same on its track, the MASTER and the top bar; the master's fader takes off what it says; MONITOR moves none of them; an overload shows on the master too (largest difference "
               + juce::String (worst, 3) + " dB; with 8CH GRIT " + juce::String (gritGap, 2) + ")" + (wrong.isEmpty() ? juce::String() : " WRONG: " + wrong.joinIntoString ("; ")));
    }
