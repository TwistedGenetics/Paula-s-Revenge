    // (PF-024) the manual's own song and drums, all made here (no samples of anyone's)
    static prv::Instrument manualHit (int what, int n)   // 0 a kick, 1 a snare, 2 a hat
    {
        prv::Instrument in; in.rate = 44100; in.data.resize ((size_t) n); juce::Random g (11 + what); double ph = 0, last = 0;
        for (int i = 0; i < n; ++i)
        {
            const double t = i / 44100.0, w = g.nextDouble() * 2 - 1; double v = 0;
            if (what == 0) { ph += (48 + 150 * std::exp (-t * 38)) / 44100.0; v = std::sin (6.2831853 * ph) * std::exp (-t * 15) + 0.25 * w * std::exp (-t * 400); }
            else if (what == 1) { ph += (185 + 60 * std::exp (-t * 60)) / 44100.0; v = 0.55 * std::sin (6.2831853 * ph) * std::exp (-t * 26) + 0.6 * w * std::exp (-t * 20); }
            else { v = 0.7 * (w - last) * std::exp (-t * (n > 8000 ? 18 : 60)); }
            last = w; in.data[(size_t) i] = (int16_t) juce::jlimit (-32000.0, 32000.0, v * 27000);
        }
        return in;
    }
    static std::unique_ptr<prv::Song> manualSong()
    {
        auto held = std::make_unique<prv::Song>(); auto& s = *held; using prv::Cell; using prv::cmdLetter;
        s.name = "FIRST ROLLER"; s.tempo = 172; s.speed = 6; s.numTracks = 8;
        // 01 the break: one bar at 172, sixteen sixteenths of kick, snare, ghosts and hats
        { auto& in = s.instruments[0]; in.name = "BREAK 172"; in.rate = 44100; in.volume = 58; const int step = 3846, n = step * 16; std::vector<double> mix ((size_t) n, 0.0);
          auto add = [&] (int st, int what, double lv) { const auto h = manualHit (what, what == 2 ? 3000 : 9000); for (int i = 0; i < (int) h.data.size() && st * step + i < n; ++i) mix[(size_t) (st * step + i)] += lv * h.data[(size_t) i]; };
          for (int st : { 0, 2, 10, 11 }) add (st, 0, 0.9); for (int st : { 4, 12 }) add (st, 1, 0.95); for (int st : { 7, 9, 15 }) add (st, 1, 0.25); for (int st = 0; st < 16; st += 2) add (st, 2, 0.4);
          in.data.resize ((size_t) n); for (int i = 0; i < n; ++i) in.data[(size_t) i] = (int16_t) juce::jlimit (-32000.0, 32000.0, mix[(size_t) i]); for (int k = 0; k < 16; ++k) in.slices.push_back (k * step); in.syncLines = 16; }
        auto syn = [&] (int i, const char* key, const char* name, const char* preset) { auto& in = s.instruments[(size_t) i]; prv::makeBuiltin (in, key); in.name = name; for (const auto& p : prv::ui::synthpresets::factory (key)) if (p.name == preset) { prv::writeBuiltinState (in, p.values); break; } };
        syn (1, prv::kSubKey, "CLEAN SUB", "CLEAN SUB"); syn (2, prv::kReeseKey, "DARK REESE", "DARK ROLLER");
        { auto h = manualHit (2, 3500); auto& in = s.instruments[3]; in = h; in.name = "HAT"; in.volume = 30; }
        syn (4, prv::kRaveKey, "RAVE STAB", "STAB"); syn (5, prv::kPadKey, "JUNGLE ATMOS", "JUNGLE ATMOS"); syn (6, prv::kAcidKey, "ACID LINE", "SQUELCH"); { auto& in = s.instruments[7]; in = manualHit (1, 16000); in.name = "CRASH"; in.volume = 40; }
        const char* tr[] = { "BREAK", "SUB", "REESE", "HATS", "STABS", "PAD", "ACID", "FX" }; for (int t = 0; t < 8; ++t) s.trackNames[(size_t) t] = tr[t];
        const char* names[] = { "INTRO", "DROP A", "DROP A FILL", "BREAKDOWN", "DROP B" }; s.blocks.assign (5, prv::Block {}); s.sequence = { 0, 0, 1, 1, 1, 2, 3, 3, 4, 4, 4, 2 };
        const uint8_t S = cmdLetter ('S'), G = cmdLetter ('G'), R = cmdLetter ('R');
        for (int b = 0; b < 5; ++b)
        {
            auto& bl = s.blocks[(size_t) b]; bl.name = names[b]; bl.lines = 64; const bool brk = b == 1 || b == 2 || b == 4, bass = brk, pad = b == 0 || b == 3 || b == 4, stab = b == 2 || b == 4, hats = b != 3;
            const int chop[16] = { 0, -1, 2, -1, 4, -1, 6, 7, 0, 9, 10, -1, 12, -1, 14, 15 }, chop2[16] = { 0, -1, 0, 7, 4, -1, 10, 7, -1, 9, 10, 11, 4, -1, 14, 12 };
            for (int l = 0; l < 64; ++l)
            {
                if (const int c = ((l / 16) % 2 ? chop2 : chop)[l % 16]; brk && c >= 0) { auto& x = bl.at (l, 0); x = Cell { 37, 1, S, (uint8_t) c }; if (c == 7 || c == 9 || c == 15) { x.cmd2 = 0xC; x.param2 = 0x18; } }
                if (hats && l % 4 == 2) bl.at (l, 3) = Cell { 37, 4, 0xC, (uint8_t) (l % 8 == 2 ? 0x30 : 0x20) };
            }
            if (b == 2) for (int l = 60; l < 64; ++l) bl.at (l, 0) = Cell { 37, 1, S, 4, R, (uint8_t) (l == 63 ? 0x1A : 0x31) };
            if (bass) { bl.at (0, 1) = Cell { 18, 2, 0, 0 }; bl.at (12, 1) = Cell { 16, 2, G, 8 }; bl.at (16, 1) = Cell { 18, 2, 0, 0 }; bl.at (28, 1) = Cell { prv::kNoteOff, 0, 0, 0 }; bl.at (30, 1) = Cell { 21, 2, G, 4 }; bl.at (32, 1) = Cell { 18, 2, 0, 0 }; bl.at (56, 1) = Cell { 25, 2, G, 0x10 };
                         for (int l : { 0, 16, 32 }) bl.at (l, 2) = Cell { 30, 3, 0, 0 }; bl.at (12, 2) = Cell { 28, 3, 0, 0 }; bl.at (28, 2) = Cell { prv::kNoteOff, 0, 0, 0 }; bl.at (56, 2) = Cell { 37, 3, 0, 0 }; }
            if (stab) for (int l : { 2, 6, 10, 14, 34, 38, 46 }) bl.at (l, 4) = Cell { (uint8_t) (l == 10 ? 37 : 34), 5, 0, 0 };
            if (pad) { bl.at (0, 5) = Cell { 34, 6, 0, 0 }; bl.at (56, 5) = Cell { prv::kNoteOff, 0, 0, 0 }; }
            if (b == 4) for (int l = 0; l < 64; l += 2) bl.at (l, 6) = Cell { (uint8_t) (l % 16 == 6 ? 28 : l % 8 == 2 ? 37 : 25), 7, (uint8_t) (l % 8 == 0 ? 0xC : 0), (uint8_t) (l % 8 == 0 ? 0x40 : 0) };
            if (b == 1 || b == 4) bl.at (0, 7) = Cell { 37, 8, 0, 0 };
        }
        for (auto [pos, n] : { std::pair<int, const char*> { 0, "INTRO" }, { 2, "DROP" }, { 6, "BREAKDOWN" }, { 8, "DROP 2" } }) s.sections.push_back ({ pos, n });
        auto& m = s.mixer; using X = prv::FxType; auto fx = [&] (int slot, X t) { prv::initFxSlot (m.slot (slot), t); };
        fx (prv::trackSlot (0, 0), X::Compressor); fx (prv::trackSlot (2, 0), X::PhatCrusher); fx (prv::returnSlot (0, 0), X::Vast); fx (prv::returnSlot (1, 0), X::DubDelay); fx (prv::masterSlot (0), X::Compressor); fx (prv::groupSlot (0, 0), X::Compressor); fx (prv::instrumentSlot (6, 0), X::Delay); fx (prv::instrumentSlot (2, 0), X::Drive);
        const float db[8] = { 0, -2, -7, -9, -8, -11, -10, -6 }; for (int t = 0; t < 8; ++t) m.ch[t].volumeDb = db[t]; m.ch[4].send[1] = 0.45f; m.ch[5].send[0] = 0.6f; m.ch[6].send[1] = 0.3f; m.ch[7].send[0] = 0.4f;
        m.duck.from = 1; m.duck.to = 1u << 1 | 1u << 2 | 1u << 5; m.duck.aligned = true; const char* gr[] = { "DRUMS", "BASS", "MUSIC", "FX" }; for (int g = 0; g < 4; ++g) m.group[g].name = gr[g];
        return held;
    }
