// Twisted Tracker - POLAR Design A, revision 2 (approved 9 December 2026): the main window's rows under POLAR.
//
// POLAR only, until the owner has reviewed it (MUTATOR keeps the UI-2 layout in EditorModern.cpp; the 21 original skins
// keep PaulaEditor::resized()). What changes is where things are and how they are drawn. Every control is the window's own,
// with the callback it has always had:
//   - command row: the three-bar key (now the grouped menu), NEW .. CAPTURE, then MASTER as a dial with its value and the
//     L / R meters stacked. SAVE MOD, RENDER WAV, EXPORT SAMPLES and A- / A+ are in the menu.
//   - transport: the play keys, BPM / SPD / OCT / STEP without - / + (drag, wheel, double-click to type), MIXER, the track
//     banks as keys (no row of their own), TRK.
//   - one bottom row: AUDIO (a dropdown: the playback model and, since PG-020, STEPPED, 8-BIT, 8CH GRIT and LED), FOLLOW,
//     BIG VIEW, PANELS, the skin, SPECTRUM, FX2, AUTOMATION, REC AUTO, TABLE (PG-023), RADIO (PG-016), MORE - straight-sided keys. SEP is in
//     the menu (AUDIO & MIDI).
//   - the status read-out: in the title row, right of the song (two lines). REPORTED DEVIATION: the reference has no status
//     region; the specification says to keep it "through existing status region or accessible context".
// The height the two removed rows and the bank row took goes to the pattern.
#include "PluginEditor.h"
#include "Diagnostics.h"
#include "ui/modern/ModernTheme.h"
#include "ui/modern/ModernMainPreview.h"
#include "ChordPrefs.h"

namespace md = prv::ui::modern;

// ------------------------------------------------------------------------------------------------ master volume
void PaulaEditor::setMasterPercent (int percent, bool say)
{
    percent = juce::jlimit (0, 100, percent);   // (PW.4 C04: MONITOR - silence to unity)
    volSlider.setValue ((float) percent / 100.0f);
    volBox.setValue (percent);
    applyOptions();
    if (say) setStatus (monitorStatus (percent));
    masterDial.repaint();
    repaint (mr.masterVal.toNearestInt().expanded (2));
}

void PaulaEditor::MasterDial::paint (juce::Graphics& g)
{
    const auto& t = md::live();
    md::State st; st.enabled = isEnabled(); st.hover = isMouseOver();
    md::paint::knob (g, getLocalBounds().toFloat().reduced (t.s (1)), t, juce::jlimit (0.0f, 1.0f, ed.volSlider.value), false, -1, -1, -1, 0, st);
}
void PaulaEditor::MasterDial::mouseDown (const juce::MouseEvent& e)
{
    dragStart = (float) ed.masterPercent();
    if (e.mods.isAltDown()) ed.setMasterPercent (100);   // (Alt-click: back to 100%)
}
void PaulaEditor::MasterDial::mouseDrag (const juce::MouseEvent& e)
{
    if (e.mods.isAltDown()) return;
    // up = louder; 1% for every 2 pixels, Shift = 1% for every 8 (fine)
    const float per = e.mods.isShiftDown() ? 8.0f : 2.0f;
    ed.setMasterPercent (juce::roundToInt (dragStart - (float) e.getDistanceFromDragStartY() / per));
}
void PaulaEditor::MasterDial::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    wheelAccum += w.deltaY * (w.isReversed ? -1.0f : 1.0f) * 40.0f;
    const int n = (int) wheelAccum;
    if (n == 0) return;
    wheelAccum -= (float) n;
    ed.setMasterPercent (ed.masterPercent() + n * (e.mods.isShiftDown() ? 1 : 2));
}
void PaulaEditor::MasterDial::mouseDoubleClick (const juce::MouseEvent&)
{
    auto* w = new juce::AlertWindow ("MONITOR", "Listening level only - not the mix or exports. Type a value (0 to 100 %)", juce::MessageBoxIconType::NoIcon);
    w->addTextEditor ("v", juce::String (ed.masterPercent()));
    w->addButton ("OK", 1, juce::KeyPress (juce::KeyPress::returnKey));
    w->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    juce::Component::SafePointer<PaulaEditor> safe (&ed);
    w->enterModalState (true, juce::ModalCallbackFunction::create ([safe, w] (int r)
    {
        if (r != 1 || safe == nullptr) return;
        const auto t = w->getTextEditorContents ("v").trim();
        if (t.containsAnyOf ("0123456789")) safe->setMasterPercent (t.getIntValue());
    }), true);
}

// ------------------------------------------------------------------------------------------------ the AUDIO dropdown
// (PG-020) two groups: the playback models (one at a time) and the playback options STEPPED, 8-BIT, 8CH GRIT and LED (each
// its own switch), which were keys of the bottom row. Every entry presses the window's own key, so the callbacks, the undo
// history, the saved settings and each model's restrictions are the ones they always were: the ticks and the greyed entries
// are the keys' own state (refreshAll() sets it from the player and the song), read each time the list opens. OctaMED
// Standard / HQ (PF-023), once approved, are two more entries in the models' table; nothing else here changes.
namespace { constexpr int kAudioModelId = 1, kAudioModels = 6, kAudioOptionId = 101, kAudioOptions = 4; }

PaulaEditor::PixButton* PaulaEditor::audioMenuKey (int id)
{
    PixButton* models[kAudioModels]   = { &a500Btn, &a1200Btn, &a4000Btn, &s950Btn, &s1000Btn, &cleanBtn };
    PixButton* options[kAudioOptions] = { &steppedBtn, &eightBitBtn, &crunchBtn, &ledBtn };
    if (id >= kAudioModelId && id < kAudioModelId + kAudioModels) return models[id - kAudioModelId];
    if (id >= kAudioOptionId && id < kAudioOptionId + kAudioOptions) return options[id - kAudioOptionId];
    return nullptr;
}

juce::PopupMenu PaulaEditor::buildAudioModelMenu()
{
    juce::PopupMenu m;
    m.addSectionHeader ("PLAYBACK MODEL");
    for (int id = kAudioModelId; id < kAudioModelId + kAudioModels; ++id)
        if (auto* k = audioMenuKey (id)) m.addItem (id, k->getButtonText(), true, k->getToggleState());
    m.addSectionHeader ("PLAYBACK OPTIONS");
    for (int id = kAudioOptionId; id < kAudioOptionId + kAudioOptions; ++id)
        if (auto* k = audioMenuKey (id)) m.addItem (id, k->getButtonText(), k->isEnabled(), k->getToggleState());
    return m;
}

void PaulaEditor::audioMenuChosen (int id)
{
    if (auto* k = audioMenuKey (id)) if (k->isEnabled()) k->triggerClick();
}

void PaulaEditor::updateAudioKeyText()
{
    PixButton* keys[] = { &a500Btn, &a1200Btn, &a4000Btn, &cleanBtn, &s950Btn, &s1000Btn };
    juce::String now = "A500";
    for (auto* k : keys) if (k->getToggleState()) now = k->getButtonText();
    if (audioBtn.getButtonText() != "AUDIO   " + now) audioBtn.setButtonText ("AUDIO   " + now);
}

void PaulaEditor::showAudioModelMenu (juce::Component* drawInside)
{
    auto m = buildAudioModelMenu();
    juce::Component::SafePointer<PaulaEditor> safe (this);
    auto opts = juce::PopupMenu::Options().withTargetComponent (&audioBtn);
    if (drawInside != nullptr) opts = opts.withParentComponent (drawInside);
    m.showMenuAsync (opts, [safe] (int r)
    {
        if (safe != nullptr && r > 0) safe->audioMenuChosen (r);
    });
}

// ------------------------------------------------------------------------------------------------ recent projects
juce::StringArray PaulaEditor::recentSongs()
{
    juce::StringArray out;
    for (auto& p : juce::StringArray::fromLines (prv::prefs().getValue ("recentSongs")))
        if (p.isNotEmpty() && juce::File::isAbsolutePath (p) && juce::File (p).existsAsFile()) out.addIfNotAlreadyThere (p);
    return out;
}

void PaulaEditor::rememberRecent (const juce::File& f)
{
    if (! f.existsAsFile()) return;
    auto list = juce::StringArray::fromLines (prv::prefs().getValue ("recentSongs"));
    list.removeEmptyStrings();
    list.removeString (f.getFullPathName());
    list.insert (0, f.getFullPathName());
    while (list.size() > 10) list.remove (list.size() - 1);
    prv::prefs().setValue ("recentSongs", list.joinIntoString ("\n"));
    prv::prefs().saveIfNeeded();
}

void PaulaEditor::showAbout()
{
    juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::NoIcon, "Twisted Tracker",
        "Twisted Tracker " + juce::String (JucePlugin_VersionString) + (prv::buildLabel().isEmpty() ? juce::String() : "-" + prv::buildLabel()) + "\n\nTwisted Genetics\n\nHELP (F1) has the manual; HELP & SUPPORT > Diagnostics writes a report for bug reports.");
}

// ------------------------------------------------------------------------------------------------ the grouped menu
juce::PopupMenu PaulaEditor::buildAppMenu()
{
    // Every entry calls the handler the key, the menu bar or the command list already uses. Entries the standalone app
    // owns (the audio device, full screen) come from its command list; where that is not there (the plug-in) they are
    // shown, disabled, with the reason - not as if they worked.
    juce::Component::SafePointer<PaulaEditor> safe (this);
    auto& st = proc.editorState;
    std::vector<prv::ui::PaletteItem> app;
    if (addAppCommands) addAppCommands (app);
    auto appCmd = [&app] (const juce::String& name) -> std::function<void()>
    {
        for (auto& a : app) if (a.name == name) return a.action;
        return nullptr;
    };
    auto appKeys = [&app] (const juce::String& name) { for (auto& a : app) if (a.name == name) return a.keys; return juce::String(); };
    auto item = [] (juce::PopupMenu& m, const juce::String& text, std::function<void()> fn, bool ticked = false, bool enabled = true, const juce::String& keys = {})
    {
        juce::PopupMenu::Item it (text);
        it.setEnabled (enabled && fn != nullptr).setTicked (ticked);
        if (keys.isNotEmpty()) it.shortcutKeyDescription = keys;
        it.action = std::move (fn);
        m.addItem (it);
    };
    auto click = [safe] (PixButton PaulaEditor::* key) { return [safe, key] { if (safe != nullptr) ((*safe).*key).triggerClick(); }; };
    const juce::String cmd = juce::String::fromUTF8 (
       #if JUCE_MAC
        "\xe2\x8c\x98"
       #else
        "Ctrl+"
       #endif
    );

    juce::PopupMenu m;
    m.addSectionHeader ("PROJECT");
    item (m, "New Project", [safe] { if (safe) safe->newSong(); });
    item (m, "Open Project...", [safe] { if (safe) safe->loadSong(); }, false, true, cmd + "O");
    {
        juce::PopupMenu recent;
        const auto files = recentSongs();
        for (auto& p : files)
        {
            const juce::File f (p);
            item (recent, f.getFileName() + "   -   " + f.getParentDirectory().getFullPathName(), [safe, f] { if (safe) safe->openSong (f); });
        }
        if (files.isEmpty()) item (recent, "(no songs opened or saved yet)", nullptr, false, false);
        m.addSubMenu ("Recent Projects", recent);
    }
    item (m, "Save", [safe] { if (safe) safe->saveSong(); }, false, true, cmd + "S");
    item (m, "Save As...", [safe] { if (safe) safe->saveSongAs(); }, false, true, juce::String::fromUTF8 ("\xe2\x87\xa7") + cmd + "S");
    item (m, "Song Notes", [safe] { if (safe) safe->openNotes (false); });
    item (m, "Project Folder...", [safe] { if (safe) safe->openStorage (prv::ui::StoragePage::Tab::Project); });
    item (m, "Collect All & Save...", [safe] { if (safe) safe->projects.askCollect(); });
    item (m, "Open Project Archive...", [safe] { if (safe) safe->projects.openArchiveAsk(); });
    item (m, "Storage Locations...", [safe] { if (safe) safe->openStorage (prv::ui::StoragePage::Tab::Locations); });
    item (m, "Autosave", [safe] { if (safe) safe->setAutosaveOn (! safe->autosaveOn()); }, autosaveOn());

    m.addSeparator();
    m.addSectionHeader ("IMPORT & EXPORT");
    item (m, "Save MOD...", [safe] { if (safe) safe->exportMod(); });
    item (m, "Render WAV...", [safe] { if (safe) safe->exportWav (false); });
    item (m, "Export Stems...", [safe] { if (safe) safe->exportWav (true); });
    item (m, "Export Samples...", [safe] { if (safe) safe->exportSamples(); });
    item (m, "Export MP3...   (planned - not available)", nullptr, false, false);
    item (m, "Open Shared Project...", [safe] { if (safe) safe->openShared(); });
    item (m, "Save Shared Project", [safe] { if (safe) safe->saveToShared(); });

    m.addSeparator();
    m.addSectionHeader ("EDITING & RECORDING");
    {
        juce::PopupMenu ur;
        item (ur, "Undo", click (&PaulaEditor::undoBtn), false, undoBtn.isEnabled(), cmd + "Z");
        item (ur, "Redo", click (&PaulaEditor::redoBtn), false, redoBtn.isEnabled(), juce::String::fromUTF8 ("\xe2\x87\xa7") + cmd + "Z");
        m.addSubMenu ("Undo / Redo", ur);
    }
    item (m, "Full Velocity", [safe] { if (safe) safe->setFullVelocity (! safe->fullVelocityOn()); }, fullVelocityOn());
    item (m, "Note-offs", [safe] { if (safe) safe->setNoteOffs (! prv::ui::PatternEditor::recordNoteOffs()); }, prv::ui::PatternEditor::recordNoteOffs());
    item (m, "Capture", [safe] { if (safe) safe->captureNow(); }, false, true, cmd + "R");
    item (m, "Sample Recording...", [safe] { if (safe) safe->toggleSample(); }, false, true, cmd + "4");
    item (m, "Purge Unused Blocks...", [safe] { if (safe) safe->blockPanel.purgeUnusedBlocks(); });
    item (m, "Purge Unused Instruments...", [safe] { if (safe) safe->instruments.purgeUnusedInstruments(); });

    m.addSeparator();
    m.addSectionHeader ("DISPLAY & APPEARANCE");
    {
        juce::PopupMenu skins;
        for (int i = 0; i < prv::ui::Theme::kSkins; ++i)
            item (skins, prv::ui::Theme::skinName ((prv::ui::Theme::SkinId) i), [safe, i] { if (safe) safe->setSkin (i); }, st.skin == i);
        m.addSubMenu ("Skin   (" + juce::String (prv::ui::Theme::skinName ((prv::ui::Theme::SkinId) st.skin)) + ")", skins);
    }
    {
        juce::PopupMenu size;
        const int pct = 100 + 6 * st.uiZoom;
        item (size, juce::String::fromUTF8 ("Smaller (A\xe2\x88\x92)"), click (&PaulaEditor::zoomOut), false, st.uiZoom > -3);
        item (size, "Larger (A+)", click (&PaulaEditor::zoomIn), false, st.uiZoom < 4);
        m.addSubMenu ("Interface Size   (" + juce::String (pct) + "%)", size);
    }
    item (m, "Full Screen", appCmd ("TOGGLE FULL SCREEN"), false, true, appKeys ("TOGGLE FULL SCREEN"));
    {
        juce::PopupMenu sp;
        item (sp, "Spectrum", click (&PaulaEditor::specBtn), st.showSpectrum);
        item (sp, "Track Scopes", [safe] { if (safe) safe->setScopes (! safe->scopesOn()); }, scopesOn());
        m.addSubMenu ("Spectrum / Scopes", sp);
    }
    {
        juce::PopupMenu side;   // (what a click on a section's title did before PW.7)
        for (auto [bit, name] : { std::pair<int, const char*> { 1, "Fold Sequence" }, { 2, "Fold Block" }, { 4, "Fold Instruments" } })
            item (side, name, [safe, bit = bit] { if (safe) safe->foldPanel (bit, (safe->proc.editorState.sidebarFold & bit) == 0); }, (st.sidebarFold & bit) != 0);
        item (side, "One Panel at a Time", [safe] { if (safe) safe->setSidebarTabs (! safe->sidebarTabs()); }, st.sidebarTabs);
        m.addSubMenu ("Side Panels", side);
    }
    item (m, "Grid Settings...", [safe] { if (safe) safe->chooseGrid(); });
    item (m, "CRT Effect", [safe] { if (safe) safe->setCrt (! safe->crtOn()); }, crtOn());

    m.addSeparator();
    m.addSectionHeader ("AUDIO & MIDI");
    if (auto fn = appCmd ("AUDIO/MIDI SETTINGS...")) item (m, "Audio / MIDI Settings...", fn, false, true, appKeys ("AUDIO/MIDI SETTINGS..."));
    else item (m, "Audio / MIDI Settings   (set by the host)", nullptr, false, false);
    {
        juce::PopupMenu sep;
        const int now = juce::roundToInt (sepSlider.value * 100.0f);
        for (int v : { 0, 10, 20, 35, 50, 75, 100 })
            item (sep, juce::String (v) + "%" + (v == 0 ? "  (mono)" : v == 20 ? "  (default)" : v == 100 ? "  (hard Amiga)" : ""), [safe, v] { if (safe) safe->setSeparation ((float) v / 100.0f); }, v == now);
        m.addSubMenu ("Stereo Separation   (" + juce::String (now) + "%)", sep);
    }
    item (m, "Follow External Clock", [safe] { if (safe) safe->setFollowClock (! safe->followClockOn()); }, followClockOn());
    if (auto fn = appCmd ("FOLLOW SYSTEM OUTPUT (HEADPHONES)")) item (m, "Follow System Output (Headphones)", fn);
    item (m, "Shared Folder...", [safe] { if (safe) safe->chooseSharedFolder(); });

    m.addSeparator();
    m.addSectionHeader ("HELP & SUPPORT");
    item (m, "Help", [safe] { if (safe) safe->toggleHelp(); }, false, true, "F1");
    item (m, "All Commands...", [safe] { if (safe) safe->showPalette(); }, false, true, cmd + "K");
    item (m, "Feedback Notes", [safe] { if (safe) safe->openNotes (true); });
    item (m, "FX Command Reference...", [safe] { if (safe) { auto& s = safe->proc.editorState; safe->pattern.openCommandMenu (s.line, s.track, 1); } });
    item (m, "Diagnostics...", [safe] { if (safe) safe->saveDiagnostics(); });
    item (m, "Open Log Folder", [] { prv::Diagnostics::get().logFile().revealToUser(); });
    item (m, "About Twisted Tracker", [safe] { if (safe) safe->showAbout(); });
    return m;
}

void PaulaEditor::showAppMenu (juce::Component* drawInside)
{
    // (one column where the screen is tall enough for it; a second only when it is not)
    auto opts = juce::PopupMenu::Options().withTargetComponent (&menuBtn).withMaximumNumColumns (2);
    if (drawInside != nullptr) opts = opts.withParentComponent (drawInside);
    buildAppMenu().showMenuAsync (opts);
    setStatus ("MENU - EVERY COMMAND BY NAME IS STILL ON " +
              #if JUCE_MAC
               juce::String ("CMD+K")
              #else
               juce::String ("CTRL+K")
              #endif
              );
}

// ------------------------------------------------------------------------------------------------ the layout
namespace
{
    struct Item { prv::ui::PixButton* key; float width; int priority; };
    // alwaysMore: MORE is part of the row whether or not anything went into it (the bottom row: GROOVE and LIVE live there)
    void placeKeys (const std::vector<Item>& items, juce::Rectangle<float> area, float scale, float gap, float moreW,
                    prv::ui::PixButton& more, std::vector<prv::ui::PixButton*>& overflow, bool alwaysMore)
    {
        std::vector<md::RowItem> ri;
        for (auto& it : items) ri.push_back ({ it.key != nullptr ? juce::String ("k") : juce::String(), it.width, it.key != nullptr ? it.priority : 100 });
        // (MORE is always in the row here, so its room is taken off first)
        const auto fit = alwaysMore ? md::fitRow (ri, area.getWidth() - (moreW * scale + gap), scale, gap, 0) : md::fitRow (ri, area.getWidth(), scale, gap, moreW);
        overflow.clear();
        float x = area.getX();
        for (int i : fit.shown)
        {
            const float w = items[(size_t) i].width * scale;
            if (auto* k = items[(size_t) i].key) { k->setVisible (true); k->setBounds (juce::Rectangle<float> (x, area.getY(), w, area.getHeight()).toNearestInt()); }
            x += w + gap;
        }
        for (int i : fit.overflow) if (auto* k = items[(size_t) i].key) { k->setVisible (false); overflow.push_back (k); }
        more.setVisible (alwaysMore || ! overflow.empty());
        more.setBounds (juce::Rectangle<float> (x, area.getY(), moreW * scale, area.getHeight()).toNearestInt());
    }
}

void PaulaEditor::layoutPolarR2 (juce::Rectangle<int>& main)
{
    auto& st = proc.editorState;
    const float W = (float) getWidth(), H = (float) getHeight();
    const auto& t = md::live();
    const float scale = t.scale;
    auto S = [&] (float v) { return v * scale; };
    const float M = S (8), gap = S (7);

    mr.title = { 0, 0, W, S (52) };
    juce::Rectangle<float> fileRow (M, S (60), W - 2 * M, S (40));
    juce::Rectangle<float> transport (M, S (109), W - 2 * M, S (38));
    juce::Rectangle<float> bottomRow (M, H - S (10) - S (40), W - 2 * M, S (40));
    // (PW.6) the permanent navigation bar, under the transport row on every page
    juce::Rectangle<float> navBar (M, S (153), W - 2 * M, S (30));
    const bool navShown = prv::ui::modV4Default();   // (the layout before the V4 interface, kept for traceability, stays as it was)
    const float mainTop = S (navShown ? 190.0f : 158.0f), mainBottom = bottomRow.getY() - S (12);

    // ---- title: the wordmark (painted), the song centred, then the status read-out, CPU and HELP at the right
    {
        const auto f = t.label (25);
        const juce::String song = "\"" + (proc.song.name.empty() ? juce::String ("UNTITLED") : juce::String (proc.song.name)) + "\"";
        const float w = juce::jlimit (S (300), std::max (S (300), W * 0.3f), juce::GlyphArrangement::getStringWidth (f, song) + S (60));
        mr.songBox = juce::Rectangle<float> (w, S (34)).withCentre ({ W * 0.5f, S (26) });
    }
    helpBtn.setBounds (juce::Rectangle<float> (W - M - S (38), S (8), S (38), S (36)).toNearestInt());
    mr.cpu = { W - M - S (38) - S (104), S (8), S (96), S (36) };
    mr.clock = { mr.cpu.getX() - S (172), S (8), S (164), S (36) };   // (Production Workflow item 56: the playback clock, left of CPU)
    statusLabel.modernLines = 2;
    statusLabel.setBounds (juce::Rectangle<float> (mr.songBox.getRight() + S (14), S (4), mr.clock.getX() - mr.songBox.getRight() - S (22), S (44)).toNearestInt());
    // AUTOSAVE OFF (PF-019): left of the song, where the status read-out is not
    mr.autosaveNote = { mr.songBox.getX() - S (190), S (8), S (178), S (36) };

    // ---- command row: the commands at the left, MASTER (dial, value, L / R) at the right
    {
        auto row = fileRow;
        // (PW items 31 / 52: the meter 13 % of the row, not 17 %, so AUTO INST joins FULL VEL / NOTE-OFFS / CAPTURE without pushing them into MORE)
        const float meterW = juce::jlimit (S (130), S (250), row.getWidth() * 0.13f);
        outMeter.stacked = true;
        outMeter.setBounds (row.removeFromRight (meterW).reduced (0, S (3)).toNearestInt()); row.removeFromRight (S (14));
        mr.masterVal = row.removeFromRight (S (66));
        masterDial.setVisible (true);
        masterDial.setBounds (row.removeFromRight (S (44)).expanded (0, S (2)).toNearestInt()); row.removeFromRight (S (6));
        mr.masterText = row.removeFromRight (S (86)); row.removeFromRight (S (16));
        placeKeys ({ { &menuBtn, 43, 100 }, { &newBtn, 64, 90 }, { &loadBtn, 70, 90 }, { &saveBtn, 68, 90 }, { &saveAsBtn, 92, 80 },
                     { &undoBtn, 74, 85 }, { &redoBtn, 70, 85 }, { nullptr, 14, 100 }, { &fullVelBtn, 96, 40 }, { &noteOffsBtn, 112, 50 }, { &autoInstBtn, 108, 48 },
                     { &captureBtn, 96, 45 } },
                   row, scale, gap, 92, fileMoreBtn, fileOverflow, false);
        for (auto* b : { &saveModBtn, &renderWavBtn, &exportSamplesBtn, &zoomOut, &zoomIn }) b->setVisible (false);   // (in the menu)
    }
    // ---- transport: play keys | BPM SPD OCT STEP | MIXER | the track banks | TRK - one row at every width. What the row
    // lacks is taken from every part in proportion (down to 70%), so nothing drops out and no second row appears.
    {
        auto row = transport;
        const bool banksWanted = st.view == View::Pattern && bankBar.wanted();
        // (Production Workflow item 44) FOLLOW beside LOOP; (item 53) HOME beside MIXER
        followBtn.getProperties().set ("prvTab", false); followBtn.getProperties().set ("prvRect", false);
        followBtn.getProperties().set ("prvKind", (int) md::KeyKind::Secondary);   // (a transport key, as LOOP)
        const std::pair<PixButton*, float> play[] = { { &playSongBtn, 82 }, { &playBlockBtn, 92 }, { &stopBtn, 76 }, { &editBtn, 72 }, { &loopBtn, 68 }, { &followBtn, 86 } };
        const std::tuple<NumberBox*, float, float> boxes[] = { { &tempoBox, 46, 60 }, { &speedBox, 44, 48 }, { &octBox, 44, 48 }, { &stepBox, 52, 48 } };
        const float banksW = 330, trkLabel = 44, trkWell = 56, mixerW = 84, homeW = 70, modW = 122;
        float want = 0;
        for (auto& [b, w] : play) want += w + 7;
        want += 12;
        for (auto& [b, lw, w] : boxes) want += lw + w + 14;
        want += mixerW + 10 + homeW + 10 + modW + 10 + (banksWanted ? banksW + 10 : 0) + trkLabel + trkWell;
        const float k = juce::jlimit (0.62f, 1.0f, row.getWidth() / S (want));
        auto K = [&] (float v) { return S (v) * k; };
        for (auto& [b, w] : play) { b->setBounds (row.removeFromLeft (K (w)).toNearestInt()); row.removeFromLeft (K (7)); }
        row.removeFromLeft (K (12));
        for (auto& [b, lw, w] : boxes)
        {
            b->noSteppers = true;
            b->modernLabelW = K (lw);
            b->setBounds (row.removeFromLeft (K (lw + w)).toNearestInt()); row.removeFromLeft (K (14));
            b->resized();
        }
        mixerBtn.setBounds (row.removeFromLeft (K (mixerW)).toNearestInt()); row.removeFromLeft (K (10));
        modBtn.setVisible (true);
        modBtn.setBounds (row.removeFromLeft (K (modW)).toNearestInt()); row.removeFromLeft (K (10));
        homeBtn.setVisible (true);
        homeBtn.setBounds (row.removeFromLeft (K (homeW)).toNearestInt()); row.removeFromLeft (K (10));
        trkBox.noSteppers = true;
        trkBox.modernLabelW = K (trkLabel);
        trkBox.setVisible (true);
        trkBox.setBounds (row.removeFromRight (K (trkLabel + trkWell)).toNearestInt()); row.removeFromRight (K (10));
        trkBox.resized();
        bankBar.inlineRow = true;
        bankBar.getProperties().set ("prvModern", true);   // (drawn as keys of this row; elsewhere the bar keeps its own drawing)
        bankBar.setVisible (banksWanted);
        if (banksWanted) bankBar.setBounds (row.removeFromRight (std::min (row.getWidth(), K (banksW))).toNearestInt());
    }
    nav.setVisible (navShown);
    nav.setBounds (navBar.toNearestInt());
    refreshNav();
    // ---- the bottom row: AUDIO (models and options), the view keys, TABLE (PG-023), RADIO, MORE
    {
        auto row = bottomRow;
        for (auto* b : { &a500Btn, &a1200Btn, &a4000Btn, &cleanBtn, &s950Btn, &s1000Btn, &steppedBtn, &eightBitBtn, &crunchBtn, &ledBtn })
            b->setVisible (false);   // (in AUDIO's list; the options since PG-020)
        for (auto* sl : { &sepSlider, &volSlider }) sl->setVisible (false);
        updateAudioKeyText();
        audioBtn.setVisible (true);
        std::vector<Item> items = { { &audioBtn, 178, 100 },
                                    { &viewBtn, 98, 80 }, { &panelsBtn, 90, 70 }, { &skinBtn, 84, 90 }, { &specBtn, 108, 85 }, { &fx2Btn, 56, 60 },
                                    { &autoBtn, 130, 75 }, { &recAutoBtn, 102, 50 },
                                    { &tableNavBtn, 76, 100 },   // (PG-023) TABLE: a permanent key, never put into MORE
                                    { &radioBtn, 80, 100 } };   // (PG-016) RADIO: a permanent key again, never put into MORE
        float keys = 78;   // MORE
        for (auto& it : items) keys += it.width;
        // the approved keys at the approved proportions; a narrower window narrows them all a little before any goes into MORE
        // (the gaps between them do not shrink, so they are taken off the row first)
        const float k = juce::jlimit (0.86f, 1.12f, (row.getWidth() / scale - 6.0f * (float) items.size() - 2.0f) / keys);
        for (auto& it : items) it.width *= k;
        for (auto* b : { &grooveBtn, &liveBtn }) b->setVisible (false);
        placeKeys (items, row, scale, S (6), 78 * k, viewMoreBtn, viewOverflow, true);
        for (auto* b : { &grooveBtn, &liveBtn }) viewOverflow.push_back (b);   // (as in UI-2 at this width: in MORE)
    }
    for (auto* c : std::initializer_list<juce::Component*> { &posLabel, &ledLabel, &volBox }) c->setVisible (false);
    setModernKeysBuffered (true);
    polarR2 = true;
    syncPlayKeys();   // (MF-003)
    main = juce::Rectangle<float> (M, mainTop, W - 2 * M, mainBottom - mainTop).toNearestInt();
}
