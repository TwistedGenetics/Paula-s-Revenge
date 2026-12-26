            // (PW.8) the approved designs of 26 Dec 2026, in the app: included in pw7Shots, on its song
            auto racks8 = [] (Rig& r)
            {   // 0, 1, 2, 3, 4 and 8 inserts, with gaps, some only in 4-8, one of those automated and one modulated
                auto& pr = *r.proc; auto& m = pr.song.mixer; using X = prv::FxType;
                auto put = [&] (int slot, X t) { prv::initFxSlot (m.slot (slot), t); };
                for (int t = 0; t < 8; ++t) for (int k = 0; k < 8; ++k) m.slot (prv::trackSlot (t, k)) = prv::FxSlot {};
                put (prv::trackSlot (1, 0), X::Compressor); for (int k : { 0, 2 }) put (prv::trackSlot (2, k), k ? X::Drive : X::Morph); for (int k : { 0, 1, 2 }) put (prv::trackSlot (3, k), X::Reverb);
                for (int k : { 1, 3, 5, 7 }) put (prv::trackSlot (4, k), X::Delay); for (int k = 0; k < 8; ++k) put (prv::trackSlot (5, k), k % 2 ? X::DubDelay : X::Compressor); put (prv::trackSlot (6, 4), X::Morph);
                put (prv::returnSlot (1, 2), X::Drive); for (int k = 1; k < 5; ++k) put (prv::masterSlot (k), X::Compressor);
                pr.updateMixerEffects(); prv::fxid::ensure (pr.song);
                prv::AutoLane l; l.target = prv::trackSlot (4, 5); l.param = 0; l.fxId = m.slot (l.target).fxId; l.points.push_back ({ 0, 0.5f }); pr.song.blocks[0].lanes.push_back (l);
                prv::ui::mapBankSource (pr, prv::kChanBank0 + 6, 0, prv::trackSlot (6, 4), 0, 0.3f, "TRACK 7 MORPH FILTER");
            };
            auto mix8 = [&] (Rig& r, int width, int mode, bool dock, bool groups) { racks8 (r); auto& mx = r.ed->getMixer(); r.ed->setView (V::Mixer); mx.showStrips(); mx.setStripWidth (width); (mode == 0 ? mx.compactBtn : mode == 1 ? mx.fullKey() : mx.fadersKey()).triggerClick(); settle(); if (groups) { mx.showGroupsView (true); settle(); } if (dock) { mx.pickMod.triggerClick(); settle(); } mx.refresh(); };
            for (int w = 0; w < 3; ++w) for (int md = 0; md < 3; ++md) for (int dk = 0; dk < 2; ++dk)
                one (("p8_mixer_" + juce::String (w == 0 ? "4" : w == 1 ? "8" : "16") + (md == 0 ? "_compact" : md == 1 ? "_full" : "_faders") + (dk ? "_dock" : "")).toRawUTF8(), [&] (Rig& r) { mix8 (r, w, md, dk == 1, false); });
            for (int md = 0; md < 3; ++md) one (("p8_groups" + juce::String (md == 0 ? "_compact" : md == 1 ? "_full" : "_faders")).toRawUTF8(), [&] (Rig& r) { mix8 (r, 1, md, false, true); });
            one ("p8_slots", [&] (Rig& r) { mix8 (r, 1, 0, false, false); r.ed->getMixer().stripMoreKey (4)->triggerClick(); settle(); pump (4); });
            auto draw8 = [] (Rig& r, int grid, bool snap, int kind)
            {
                r.ed->goNav (N::InstrFx); settle(); auto& d = r.ed->bankDock; d.selectSource (prv::kBankDraw0 + 1); settle(); auto& gr = d.graph();
                if (kind == 0) { gr.addDrawPoint (0.125f, 0.76f); }
                if (kind == 1) { gr.placeDrawPoint (0, 0, 0.12f, false); gr.addDrawPoint (0.125f, 0.76f); gr.placeDrawPoint (2, 0.625f, 0.74f, false); gr.placeDrawPoint (3, 1, 0.12f, false); gr.bendSlope (0, 0.8f, false); gr.bendSlope (2, 0.4f, false); }
                if (kind == 2) { gr.placeDrawPoint (0, 0, 0.1f, false); gr.addDrawPoint (0.25f, 0.9f); gr.placeDrawPoint (2, 0.5f, 0.1f, false); gr.addDrawPoint (0.75f, 0.9f); gr.placeDrawPoint (4, 1, 0.1f, false); gr.bendSlope (0, 0.85f, false); gr.bendSlope (1, -0.85f, false); gr.bendSlope (3, 0.85f, false); }
                if (kind == 3) { gr.draw.grid = 32; gr.draw.free = true; for (int k = 0; k < 32; ++k) gr.drawLine ((float) k / 32.0f, 0.5f + 0.42f * std::sin ((float) k * 0.61f), (float) (k + 1) / 32.0f, 0.5f + 0.42f * std::sin ((float) (k + 1) * 0.61f), k > 0); gr.draw.free = false; }
                gr.draw.grid = grid; gr.draw.snap = snap; gr.draw.slope = kind == 1 ? 1 : 0; gr.onDrawEdit(); d.refresh();
            };
            one ("p8_draw_16", [&] (Rig& r) { draw8 (r, 16, true, 0); }); one ("p8_draw_32", [&] (Rig& r) { draw8 (r, 32, true, 1); r.ed->bankDock.focusBtn.triggerClick(); settle(); }); one ("p8_draw_bends", [&] (Rig& r) { draw8 (r, 16, false, 2); });
            one ("p8_draw_dense", [&] (Rig& r) { draw8 (r, 32, true, 3); }); one ("p8_draw_mixer", [&] (Rig& r) { r.ed->setView (V::Mixer); auto& mx = r.ed->getMixer(); mx.showStrips(); mx.pickMod.triggerClick(); settle(); r.ed->bankDock.selectSource (prv::kBankDraw0); settle(); });
            one ("p8_keys", [&] (Rig& r) { r.ed->showShortcuts(); pump (4); }); one ("p8_keys_space", [&] (Rig& r) { r.ed->showShortcuts(); r.ed->shortcuts.setQuery ("space"); pump (4); }); one ("p8_keys_loop", [&] (Rig& r) { r.ed->showShortcuts(); r.ed->shortcuts.setQuery ("loop"); pump (4); });
            one ("p8_insert_empty", [&] (Rig& r) { r.ed->goNav (N::InstrFx); settle(); r.ed->getMixer().fxTabBtn[3].onClick(); settle(); });
            one ("p8_insert_browser", [&] (Rig& r) { r.ed->goNav (N::InstrFx); settle(); auto& mx = r.ed->getMixer(); mx.fxTabBtn[3].onClick(); settle(); mx.fxTabBtn[3].onDoubleClick(); settle(); });
            one ("p8_insert_track", [&] (Rig& r) { racks8 (r); r.ed->setView (V::Mixer); r.ed->getMixer().openEffect (prv::trackSlot (4, 1)); settle(); }); one ("p8_insert_master_empty", [&] (Rig& r) { racks8 (r); r.ed->setView (V::Mixer); r.ed->getMixer().openEffect (prv::masterSlot (6)); settle(); });
