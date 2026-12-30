            // (PF-024, the manual) the pages of docs/manual-src's figures, on a song of the manual's own, each with a list of the controls on it
            // (name_WxH.json): the generator checks that a control a figure points at is really on the page. In pw7Shots: PW7_ONLY="m_home m_mixer"
            auto withBreak = [] (Rig& r) { r.proc->editorState.instrument = 0; r.ed->refreshAll(); };
            auto drums = [] (Rig& r)
            {   // the Drum Lab, on a page of its own: samples made here, two bars of a roller
                auto& pr = *r.proc; auto& ed = *r.ed; auto& lab = ed.getDrumLab(); pr.editorState.instrument = 9; ed.refreshAll(); ed.makeBuiltinSynth (prv::kDrumLabKey); settle(); pump (10);
                static const char* const nm[8] = { "KICK", "SNARE", "GHOST SNARE", "CLOSED HAT", "OPEN HAT", "RIDE", "SHAKER", "RIM" };
                lab.edit ("KIT", false, [&] (prv::DrumKit& q) { for (int l = 0; l < 8; ++l) q.setLane (l, manualHit (l == 2 ? 1 : l == 1 ? 1 : l == 0 ? 0 : 2, l == 4 || l == 5 ? 12000 : 5000), nm[l]);
                    auto put = [&] (int l, int s, int v, int hits = 1, int pitch = 0) { auto& t = q.pattern[0].at (l, s); t = {}; t.vel = (uint8_t) v; t.hits = (uint8_t) hits; t.pitch = (int8_t) pitch; };
                    q.pattern[0].setBars (2); for (int b = 0; b < 2; ++b) { const int o = b * 16; for (int s : { 0, 10 }) put (0, o + s, 118); for (int s : { 4, 12 }) put (1, o + s, 120); for (int s : { 7, 9, 15 }) put (2, o + s, 45); for (int s = 0; s < 16; s += 2) put (3, o + s, s % 4 == 0 ? 95 : 65); put (4, o + 14, 80); put (6, o + 3, 50); }
                    put (3, 30, 90, 3); put (1, 28, 100, 1, -3); q.compile (0); });
                lab.pickStep (3, 30); settle();
            };
            one ("m_home", [] (Rig& r) { r.proc->editorState.line = 0; }); one ("m_playing", [] (Rig& r) { r.proc->editorState.showSpectrum = true; r.proc->player.playSong(); r.play (150); r.ed->resized(); });
            one ("m_edit", [] (Rig& r) { r.proc->editorState.editMode = true; r.ed->refreshAll(); }); one ("m_big", [] (Rig& r) { r.proc->editorState.fourTrackView = true; r.proc->editorState.line = 8; r.ed->refreshAll(); r.ed->resized(); });
            one ("m_seq", [] (Rig& r) { r.ed->setFocusSection (F::Sequence); r.ed->setSequenceShowAll (true); });
            one ("m_notes_menu", [] (Rig& r) { auto& p = r.ed->getPattern(); auto& s = r.proc->editorState; s.line = 4; s.track = 1; r.ed->refreshAll(); p.selectRange (0, 15, 0, 0, 1, 2); p.mouseDown (mouseAt (p, { 220, 150 }, juce::ModifierKeys::rightButtonModifier)); pump (10); });
            one ("m_command", [] (Rig& r) { auto& s = r.proc->editorState; s.line = 0; s.track = 0; r.ed->pattern.openCommandMenu (0, 0, 1); pump (10); });
            one ("m_mixer", [] (Rig& r) { r.ed->setView (V::Mixer); r.ed->getMixer().showStrips(); r.proc->player.playSong(); r.play (120); }); one ("m_mixer_full", [] (Rig& r) { r.ed->setView (V::Mixer); r.ed->getMixer().showStrips(); r.ed->getMixer().fullKey().triggerClick(); settle(); });
            one ("m_mixer_mod", [] (Rig& r) { r.ed->setView (V::Mixer); r.ed->getMixer().showStrips(); prv::ui::dockShowHook() (prv::kChanBank0 + 1, true); });
            one ("m_groups", [] (Rig& r) { r.ed->goNav (N::Groups); }); one ("m_duck", [] (Rig& r) { r.ed->setView (V::Mixer); r.ed->getMixer().showStrips(); r.ed->getMixer().duckBtn.triggerClick(); settle(); });
            one ("m_eq", [] (Rig& r) { auto& e = r.proc->song.mixer.ch[0].eq; e.band[0] = { true, true, prv::EqType::HighPass, 38.0f, 0, 1 }; e.band[1] = { true, true, prv::EqType::Bell, 260.0f, -4.5f, 1.1f }; e.band[2] = { true, true, prv::EqType::Bell, 3200.0f, 3.0f, 0.8f }; e.band[3] = { true, true, prv::EqType::HighShelf, 11000.0f, 2.5f, 1 }; r.proc->updateMixerEffects(); r.ed->setView (V::Mixer); r.ed->getMixer().openChannel (0); r.proc->player.playSong(); r.play (120); });
            one ("m_effect", [] (Rig& r) { r.ed->setView (V::Mixer); r.ed->getMixer().openEffect (prv::returnSlot (0, 0)); settle(); }); one ("m_effect_list", [] (Rig& r) { r.ed->goNav (N::InstrFx); settle(); r.ed->getMixer().showEffectMenu(); settle(); });
            one ("m_params", [&] (Rig& r) { withBreak (r); r.ed->goNav (N::Params); }); one ("m_sample", [&] (Rig& r) { withBreak (r); r.ed->goNav (N::Builtin); settle(); }); one ("m_slicer", [&] (Rig& r) { withBreak (r); r.ed->goNav (N::Builtin); settle(); r.ed->getSampleEditor().showSlicer (true); settle(); });
            one ("m_stretch", [&] (Rig& r) { withBreak (r); r.ed->goNav (N::Builtin); settle(); r.ed->getSampleEditor().showStretch (true); settle(); }); one ("m_break", [&] (Rig& r) { withBreak (r); r.proc->withLock ([&] { r.proc->song.instruments[0].sliceKeys = true; for (auto& row : r.proc->song.blocks[1].rows) if (auto& c = row[0]; c.note != 0 && c.cmd == prv::cmdLetter ('S')) { c.note = (uint8_t) (37 + c.param); c.cmd = c.param = 0; } }); r.ed->openBreak(); });
            one ("m_phrases", [&] (Rig& r) { withBreak (r); r.ed->goNav (N::Params); settle(); r.ed->getParams().showPhrases (true); settle(); for (auto* c : r.ed->getParams().phraseView().getChildren()) if (auto* b = dynamic_cast<juce::Button*> (c); b != nullptr && b->getButtonText() == "ADD") { b->triggerClick(); break; } settle();
                r.proc->withLock ([&] { const auto& ph = r.proc->song.instruments[0].phrases; if (! ph.empty()) { auto& b = r.proc->song.blocks[(size_t) ph[0].block]; const int sl[8] = { 0, 2, 4, 7, 0, 10, 4, 15 }; for (int k = 0; k < 8; ++k) b.at (k * 2, ph[0].track) = prv::Cell { 37, 1, prv::cmdLetter ('S'), (uint8_t) sl[k] }; } }); r.ed->refreshAll(); settle(); });
            one ("m_sub", [] (Rig& r) { r.proc->editorState.instrument = 1; r.ed->refreshAll(); r.ed->goNav (N::Builtin); }); one ("m_reese", [] (Rig& r) { r.proc->editorState.instrument = 2; r.ed->refreshAll(); r.ed->goNav (N::Builtin); });
            one ("m_pad", [] (Rig& r) { r.proc->editorState.instrument = 5; r.ed->refreshAll(); r.ed->goNav (N::Builtin); }); one ("m_acid", [] (Rig& r) { r.proc->editorState.instrument = 6; r.ed->refreshAll(); r.ed->goNav (N::Builtin); });
            one ("m_lfo", [] (Rig& r) { r.proc->editorState.instrument = 6; r.ed->refreshAll(); r.ed->goNav (N::Builtin); settle(); r.ed->bankDock.selectSource (0); settle(); }); one ("m_env", [] (Rig& r) { r.proc->editorState.instrument = 6; r.ed->refreshAll(); r.ed->goNav (N::Builtin); settle(); r.ed->bankDock.selectSource (prv::kBankEnv0); settle(); });
            one ("m_draw", [&] (Rig& r) { r.proc->editorState.instrument = 6; r.ed->refreshAll(); draw8 (r, 32, true, 1); });
            one ("m_matrix", [] (Rig& r) { r.ed->openMatrix(); }); one ("m_automation", [] (Rig& r)
            {
                auto& b = r.proc->song.blocks[1]; prv::AutoLane l; l.target = prv::kModStripBase; l.param = 0; for (auto [p, v] : { std::pair<float, float> { 0, 0.30f }, { 16, 0.36f }, { 32, 0.55f }, { 48, 0.72f }, { 63, 0.95f } }) l.points.push_back ({ p, v });
                b.lanes.push_back (l); r.ed->autoBtn.triggerClick(); settle();
            });
            one ("m_table", [] (Rig& r) { r.proc->editorState.instrument = 4; r.ed->refreshAll(); r.ed->openTable(); auto& t = r.ed->getTablePage(); const int n[4] = { 0, 3, 7, 12 }; for (int k = 0; k < 4; ++k) { t.setNote (k, n[k]); t.setVol (k, 0x40 - k * 8); } r.proc->withLock ([&] { auto& tb = r.proc->song.instruments[4].table; tb.on = true; tb.speed = 1; tb.rows[3].cmd = prv::kCmdHop; tb.rows[3].param = 0; }); t.row = 0; t.col = 0; t.repaint(); });
            one ("m_chords", [] (Rig& r) { r.ed->openChords (1); });
            one ("m_drumlab", [&] (Rig& r) { drums (r); }); one ("m_drum_step", [&] (Rig& r) { drums (r); auto& l = r.ed->getDrumLab(); l.view.setViewPosition (0, 330); settle(); });
            one ("m_drum_roll", [&] (Rig& r) { drums (r); auto& l = r.ed->getDrumLab(); l.edit ("ROLL", false, [] (prv::DrumKit& q) { auto& t = q.pattern[0].at (1, 8); t = {}; t.vel = 120; t.hits = 12; t.over = 8; t.shape (16, 120); q.compile (0); }); l.lane = l.selLane = 1; l.selStep = 8; l.refresh(); settle(); l.view.setViewPosition (0, (int) l.body->pStep.getY()); settle(); });
            one ("m_drum_effects", [&] (Rig& r) { drums (r); auto& l = r.ed->getDrumLab(); l.showTab (2); l.view.setViewPosition (0, 330); settle(); });
            one ("m_drum_groove", [&] (Rig& r) { drums (r); r.proc->song.grooveKind = 1; r.proc->song.grooveAmount = 100; auto& l = r.ed->getDrumLab(); l.body->groove.onClick(); l.view.setViewPosition (0, 0); settle(); });
            one ("m_mp3", [] (Rig& r) { r.ed->exportMp3(); settle(); });
            one ("m_drum_export", [&] (Rig& r) { drums (r); auto& l = r.ed->getDrumLab(); l.showExport (prv::DrumExport::SeparateTracks); l.view.setViewPosition (0, l.body->getHeight()); settle(); });
            one ("m_drum_note", [&] (Rig& r) { drums (r); r.proc->withLock ([&] { r.proc->song.blocks[1].at (0, 7) = prv::Cell { 37, 10, 0, 0 }; r.proc->song.blocks[1].at (8, 7) = prv::Cell { 38, 10, 0, 0 }; }); r.ed->setView (V::Pattern); r.ed->refreshAll(); });
            one ("m_colours", [] (Rig& r) { r.ed->showColours(); pump (10); }); one ("m_help", [] (Rig& r) { r.ed->setView (V::Help); settle(); });
            one ("m_bounce", [] (Rig& r) { r.ed->getPattern().selectRange (0, 15, 0, 0, 1, 2); r.ed->askBounce(); pump (6); });
            one ("m_midi", [] (Rig& r) { r.ed->setView (V::MidiOut); }); one ("m_keys", [] (Rig& r) { r.ed->showShortcuts(); pump (4); });
