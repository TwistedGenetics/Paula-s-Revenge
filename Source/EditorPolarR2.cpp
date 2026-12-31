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
#include "ui/PolarMenu.h"
#include "PluginEditor.h"
#include "Diagnostics.h"
#include "ui/modern/ModernTheme.h"
#include "ui/modern/PolarPaint.h"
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
    // (PW.7) MONITOR and its value, as the approved top bar has them: drag up or down, wheel, Alt-click for 100 %, double-click to type
    const auto& t = md::live();
    const auto f = t.label (md::polar::css (13));
    auto r = getLocalBounds().toFloat();
    const juce::String v = juce::String (ed.masterPercent()) + "%";
    const float w = juce::GlyphArrangement::getStringWidth (f, v);
    if (isMouseOver() || isMouseButtonDown()) { g.setColour (juce::Colours::white.withAlpha (0.06f)); g.fillRoundedRectangle (r, t.s (3)); }
    md::paint::text (g, v, r.removeFromRight (w + t.s (3)), f, prv::ui::pc (0xfff3f6f7), juce::Justification::centredRight);
    md::paint::text (g, "MONITOR", r.withTrimmedRight (t.s (5)), f, t.text, juce::Justification::centredRight);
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
    prv::ui::styleMenu (m); m.showMenuAsync (opts, [safe] (int r)
    {
        if (safe != nullptr && r > 0) safe->audioMenuChosen (r);
    });
}

// ------------------------------------------------------------------------------------------------ recent projects
juce::StringArray PaulaEditor::recentPaths()
{
    juce::StringArray out;
    for (auto& p : juce::StringArray::fromLines (prv::prefs().getValue ("recentSongs"))) if (p.isNotEmpty() && juce::File::isAbsolutePath (p)) out.addIfNotAlreadyThere (p);
    return out;
}
juce::StringArray PaulaEditor::recentSongs() { auto out = recentPaths(); for (int i = out.size(); --i >= 0;) if (! juce::File (out[i]).existsAsFile()) out.remove (i); return out; }

void PaulaEditor::rememberRecent (const juce::File& f)
{
    if (! f.existsAsFile()) return;
    auto list = juce::StringArray::fromLines (prv::prefs().getValue ("recentSongs"));
    list.removeEmptyStrings();
    list.removeString (f.getFullPathName());
    list.insert (0, f.getFullPathName());
    while (list.size() > 10) list.remove (list.size() - 1);
    prv::prefs().setValue ("recentSongs", list.joinIntoString ("\n"));
    auto times = juce::StringArray::fromLines (prv::prefs().getValue ("recentOpened"));   // (PW.15, LOAD's LAST OPENED: "milliseconds|path")
    for (int i = times.size(); --i >= 0;) { const auto p = times[i].fromFirstOccurrenceOf ("|", false, false); if (p == f.getFullPathName() || ! list.contains (p)) times.remove (i); }
    times.insert (0, juce::String (juce::Time::currentTimeMillis()) + "|" + f.getFullPathName());
    prv::prefs().setValue ("recentOpened", times.joinIntoString ("\n"));
    prv::prefs().saveIfNeeded();
}

void PaulaEditor::showAbout()
{
    juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::NoIcon, "Twisted Tracker",
        "Twisted Tracker " + juce::String (JucePlugin_VersionString) + (prv::buildLabel().isEmpty() ? juce::String() : "-" + prv::buildLabel()) + "\n\nTwisted Genetics\n\nHELP (F1) has the manual; HELP & SUPPORT > Diagnostics writes a report for bug reports."
       #if ! JUCE_WINDOWS
        "\n\nMP3 files are made by LAME 4.1 (https://lame.sourceforge.io), a separate program under the GNU Library General Public License, version 2. Its licence and source code are in the app, in Contents/Resources/LAME."
       #endif
        );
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
    item (m, "Open Project...", [safe] { if (safe) safe->openLoadPanel(); }, false, true, cmd + "O");
    {
        juce::PopupMenu recent;
        const auto files = recentSongs();
        for (auto& p : files)
        {
            const juce::File f (p);
            item (recent, f.getFileName() + "   -   " + f.getParentDirectory().getFullPathName(), [safe, f] { if (safe) safe->guardUnsaved ("OPENING " + f.getFileNameWithoutExtension().toUpperCase(), [safe, f] { if (safe != nullptr) safe->openSong (f); }); });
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
    item (m, "File Locations...", [safe] { if (safe) safe->openStorage (prv::ui::StoragePage::Tab::Locations); });
    item (m, "Autosave", [safe] { if (safe) safe->setAutosaveOn (! safe->autosaveOn()); }, autosaveOn());

    m.addSeparator();
    m.addSectionHeader ("IMPORT & EXPORT");
    item (m, "Save MOD...", [safe] { if (safe) safe->exportMod(); });
    item (m, "Render WAV...", [safe] { if (safe) safe->exportWav (false); });
    item (m, "Export Stems...", [safe] { if (safe) safe->exportWav (true); });
    item (m, "Export Samples...", [safe] { if (safe) safe->exportSamples(); });
    item (m, "Export MP3...", [safe] { if (safe) safe->exportMp3(); });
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
    item (m, "Colour Scheme...", [safe] { if (safe) safe->showColours(); });
    { const auto why = logoRestsBecause(); item (m, "Animated Logo" + (why.isEmpty() ? juce::String() : " (" + why + ")"), [safe] { if (safe) safe->setAnimatedLogo (! safe->logoWanted); }, logoWanted); }
    if (prv::ui::Theme::retiredSkins)   // (POLAR only: nothing to choose)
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
    item (m, "Keyboard Shortcuts...", [safe] { if (safe) safe->showShortcuts(); });
    item (m, "Feedback Notes", [safe] { if (safe) safe->openNotes (true); });
    item (m, "FX Command Reference...", [safe] { if (safe) { if (safe->proc.editorState.view != PaulaProcessor::EditorState::View::Help) safe->toggleHelp(); safe->help.showChapterNamed ("FX command reference"); } });
    item (m, "Manual (PDF)...", [safe] { if (safe) safe->help.openPdf(); });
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
    auto m = buildAppMenu(); prv::ui::styleMenu (m); m.showMenuAsync (opts);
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

// (PW.7) the approved design's rows (docs/design/approved-polar-v3-2026-12-25): the title bar, the commands with the transport in the middle and
// the tempo at the right, one navigation bar, HOME's tools row, the page, the footer. Sizes are the reference's own pixels at scale 1
void PaulaEditor::layoutPolarR2 (juce::Rectangle<int>& main)
{
    auto& st = proc.editorState;
    const float W = (float) getWidth(), H = (float) getHeight();
    const auto& t = md::live();
    auto S = [&] (float v) { return t.s (v); };
    const bool home = st.view == View::Pattern;
    mr.title = { 0, 0, W, S (46) };
    const juce::Rectangle<float> commands (S (12), S (53.5f), W - S (24), S (30.3f));
    mr.nav = { 0, S (92), W, S (48) };
    mr.tools = home ? juce::Rectangle<float> (0, S (140), W, S (31)) : juce::Rectangle<float>();
    mr.footer = { 0, H - S (35), W, S (35) };
    const float mainTop = home ? S (180) : S (148);
    auto textW = [&] (const juce::String& s, float px) { return juce::GlyphArrangement::getStringWidth (t.label (md::polar::css (px)), s); };
    auto keyText = [&] (PixButton& b) { return t.caps (md::symbols (b.getProperties().contains ("prvShort") ? b.getProperties()["prvShort"].toString() : b.getButtonText())); };
    auto keyW = [&] (PixButton& b, float px, float pad) { return textW (&b == &saveBtn ? juce::String ("SAVE*") : keyText (b), px) + S (pad * 2 + 2); };   // (SAVE keeps the room of its *: nothing beside it moves)
    auto put = [] (PixButton& b, juce::Rectangle<float> r) { b.setVisible (true); b.setBounds (r.toNearestInt()); };
    auto rowOf = [&] (std::initializer_list<PixButton*> keys, juce::Rectangle<float> r, float px, float pad, float gap) { float x = r.getX(); for (auto* b : keys) { const float w = keyW (*b, px, pad); put (*b, { x, r.getY(), w, r.getHeight() }); x += w + S (gap); } return x; };

    // ---- the title bar: the mark (painted), the song in the middle, the clock, CPU, MONITOR and the master's L / R at the right
    {
        const juce::String song = "\"" + (proc.song.name.empty() ? juce::String ("UNTITLED") : juce::String (proc.song.name)) + "\"";
        mr.songBox = juce::Rectangle<float> (juce::jlimit (S (110), W * 0.34f, textW (song, 14) + S (54)), S (30)).withCentre ({ W * 0.5f, S (23) });
        logoMark.place (mr.title, S (1), mr.songBox.getX());   // (PW.10; PW.13: and the name)
        auto r = mr.title.reduced (S (13), S (6));
        outMeter.stacked = true;
        outMeter.setBounds (r.removeFromRight (S (92)).withSizeKeepingCentre (S (92), S (19)).toNearestInt()); r.removeFromRight (S (4));
        masterDial.setVisible (true);
        masterDial.setBounds (r.removeFromRight (textW ("MONITOR 100%", 13) + S (12)).withSizeKeepingCentre (textW ("MONITOR 100%", 13) + S (12), S (26)).toNearestInt()); r.removeFromRight (S (8));
        mr.cpu = r.removeFromRight (textW ("CPU 100%", 11) + S (4)); r.removeFromRight (S (6));
        mr.clock = r.removeFromRight (std::min (S (190), textW ("BLOCK 00:00 / 00:00 LOOP", 14) + S (4)));
        mr.masterText = mr.masterVal = {};
        statusLabel.modernLines = 2;
        const float sx = mr.songBox.getRight() + S (12);
        statusLabel.setBounds (juce::Rectangle<float> (sx, S (5), std::max (S (40), mr.clock.getX() - sx - S (8)), S (36)).toNearestInt());
        mr.autosaveNote = { mr.songBox.getX() - S (130), S (8), S (118), S (30) };
        helpBtn.setVisible (false);   // (HELP is in the menu, on F1 and Cmd+/)
    }
    // ---- the commands, the transport right after them (PW.8 review E04, the owner) | the tempo
    {
        for (auto* b : { &newBtn, &saveAsBtn, &saveModBtn, &renderWavBtn, &exportSamplesBtn, &zoomOut, &zoomIn }) b->setVisible (false);   // (in the menu)
        fileOverflow.clear(); fileMoreBtn.setVisible (false);
        const float left = rowOf ({ &menuBtn, &loadBtn, &saveBtn, &undoBtn, &redoBtn }, commands, 13, 11, 3);
        followBtn.getProperties().set ("prvTab", false); followBtn.getProperties().set ("prvRect", false);
        followBtn.getProperties().set ("prvKind", (int) md::KeyKind::Secondary);   // (a transport key, as LOOP)
        std::initializer_list<PixButton*> play { &playSongBtn, &playBlockBtn, &stopBtn, &editBtn, &loopBtn, &followBtn };
        const std::pair<NumberBox*, float> boxes[] = { { &tempoBox, 34 }, { &speedBox, 24 }, { &octBox, 22 }, { &stepBox, 24 } };
        float x = commands.getRight();
        for (int k = 3; k >= 0; --k)
        {
            auto& b = *boxes[k].first;
            b.noSteppers = true;
            b.modernLabelW = textW (t.caps (b.getLabel().trim()), 13) + S (5);
            const float w = b.modernLabelW + S (boxes[k].second);
            x -= w; b.setBounds (juce::Rectangle<float> (x, commands.getY() + S (1), w, S (28.3f)).toNearestInt()); x -= S (8);
            b.resized();
        }
        juce::ignoreUnused (x);
        rowOf (play, commands.withX (left + S (9)), 13, 11, 3);   // (a small gap: another group of keys)
    }
    // ---- where to go: HOME, MIXER, GROUPS, MODULATION | the instrument and its pages | the mixer's effects
    const bool navShown = prv::ui::modV4Default();   // (the layout before the V4 interface, kept for traceability, has only the first two)
    nav.setVisible (navShown);
    {
        auto r = mr.nav.reduced (S (12), 0).withSizeKeepingCentre (W - S (24), S (32));
        nav.setBounds (r.toNearestInt());
        nav.layoutFor (t, keyW (homeBtn, 13, 11), keyW (mixerBtn, 13, 11), keyW (modBtn, 13, 11));
        const auto o = r.getPosition();
        put (homeBtn, nav.homeSpot.translated (o.x, o.y)); put (mixerBtn, nav.mixerSpot.translated (o.x, o.y)); put (modBtn, nav.modSpot.translated (o.x, o.y));
        for (auto* b : { &homeBtn, &mixerBtn, &modBtn }) b->toFront (false);
        if (st.view == PaulaProcessor::EditorState::View::Visuals) visualsPage.toFront (false);   // (PW.13: the light show fills the window; the three keys were drawn over it)
        for (juce::Component* c : std::initializer_list<juce::Component*> { &bouncePanel, &rangePanel, &stemsPanel }) if (c->isVisible()) c->toFront (false);
        if (choice.isVisible()) choice.toFront (false);
        homeBtn.setToggleState (home, juce::dontSendNotification);
    }
    refreshNav();
    // ---- HOME's tools
    {
        for (auto* b : { &fullVelBtn, &noteOffsBtn, &autoInstBtn, &captureBtn }) b->setVisible (home);
        if (home)
        {
            float w = -S (4); for (auto* b : { &fullVelBtn, &noteOffsBtn, &autoInstBtn, &captureBtn }) w += keyW (*b, 11, 6) + S (4);
            rowOf ({ &fullVelBtn, &noteOffsBtn, &autoInstBtn, &captureBtn }, { W - S (8) - w, S (144), w, S (22) }, 11, 6, 4);
            mr.toolText = { S (8), mr.tools.getY(), W - w - S (28), mr.tools.getHeight() };
        }
    }
    // ---- the footer: AUDIO (models and options), the view keys, TABLE, RADIO, MORE | FULL SCREEN
    {
        for (auto* b : { &a500Btn, &a1200Btn, &a4000Btn, &cleanBtn, &s950Btn, &s1000Btn, &steppedBtn, &eightBitBtn, &crunchBtn, &ledBtn, &grooveBtn, &liveBtn }) b->setVisible (false);
        for (auto* sl : { &sepSlider, &volSlider }) sl->setVisible (false);
        updateAudioKeyText();
        auto r = mr.footer.withTrimmedTop (S (6)).withHeight (S (24));
        audioBtn.getProperties().set ("prvPlain", true);
        const float aw = textW ("AUDIO  A1200", 14) + S (20);
        put (audioBtn, { S (4), r.getY(), aw, r.getHeight() });
        skinBtn.setVisible (false);   // (POLAR only, owner, 27 Dec 2026: nothing to choose; CRT is in the menu)
        rowOf ({ &viewBtn, &panelsBtn, &specBtn, &fx2Btn, &autoBtn, &recAutoBtn, &tableNavBtn, &phrasesNavBtn, &radioBtn, &viewMoreBtn }, r.withX (S (8) + aw), 11, 7, 4);
        viewOverflow = { &grooveBtn, &liveBtn };   // (as before: in MORE)
        const float fw = keyW (fullBtn, 11, 7);
        put (fullBtn, { W - S (12) - fw, r.getY(), fw, r.getHeight() });
        fullBtn.setEnabled ((bool) addAppCommands);
        fullBtn.setTooltip (addAppCommands ? juce::String() : juce::String ("FULL SCREEN BELONGS TO THE HOST HERE"));
    }
    trkBox.noSteppers = true; trkBox.setVisible (false);
    bankBar.inlineRow = true;
    bankBar.getProperties().set ("prvModern", true);   // (drawn as keys of the pattern's bar; elsewhere the bar keeps its own drawing)
    bankBar.setVisible (false);                        // (layoutPatternBar shows it)
    for (auto* b : { &barFx2Btn, &barArrBtn, &barFocusBtn }) b->setVisible (false);
    mr.patternBar = mr.patternFoot = {};
    for (auto* c : std::initializer_list<juce::Component*> { &posLabel, &ledLabel, &volBox }) c->setVisible (false);
    setModernKeysBuffered (true);
    polarR2 = true;
    syncPlayKeys();   // (MF-003)
    main = juce::Rectangle<float> (S (9), mainTop, W - S (18), H - S (44) - mainTop).toNearestInt();
}

// the pattern's bar: the block shown, at the left; TRK, the track banks, FX2, ARRANGER, PATTERN FOCUS at the right
void PaulaEditor::layoutPatternBar (juce::Rectangle<int> row)
{
    const auto& t = md::live();
    auto S = [&] (float v) { return t.s (v); };
    mr.patternBar = row.toFloat();
    auto r = mr.patternBar.reduced (S (6), 0).withSizeKeepingCentre (mr.patternBar.getWidth() - S (12), S (29));
    auto place = [&] (PixButton& b) { const float w = juce::GlyphArrangement::getStringWidth (t.label (md::polar::css (12)), b.getButtonText()) + S (17); b.setVisible (true); b.setBounds (r.removeFromRight (w).toNearestInt()); r.removeFromRight (S (4)); };
    barFocusBtn.setButtonText (showPanels ? "PATTERN FOCUS" : "SHOW PANELS");
    place (barFocusBtn); place (barArrBtn); place (barFx2Btn);
    const bool banks = bankBar.wanted();
    bankBar.setVisible (banks);
    if (banks) { const int n = bankBar.banks(); bankBar.setBounds (r.removeFromRight (std::min (r.getWidth() * 0.62f, S (50) * (float) n)).toNearestInt()); r.removeFromRight (S (8)); }
    trkBox.modernLabelW = juce::GlyphArrangement::getStringWidth (t.label (md::polar::css (13)), "TRK") + S (5);
    trkBox.setVisible (true);
    trkBox.setBounds (r.removeFromRight (trkBox.modernLabelW + S (30)).toNearestInt());
    trkBox.resized();
}

juce::String PaulaEditor::focusText() const
{
    using F = PaulaProcessor::FocusSection;
    switch (proc.editorState.focus)
    {
        case F::Sequence: return "SEQUENCE";
        case F::Arranger: return "ARRANGER";
        case F::Block: return "BLOCK";
        case F::Instruments: return "INSTRUMENTS";
        case F::Page: break;
    }
    return "PATTERN";
}

// the words that follow the song: HOME's tools row (where the keyboard is, what is being recorded) and the pattern's bar and foot
void PaulaEditor::paintPatternFrame (juce::Graphics& g)
{
    const auto& t = md::live();
    auto S = [&] (float v) { return t.s (v); };
    namespace P = md::polar;
    const auto& st = proc.editorState;
    const bool playing = proc.player.isPlaying();
    if (! mr.tools.isEmpty())
    {
        auto r = mr.toolText;
        auto word = [&] (const juce::String& s, float px, juce::Colour c, float after) { const auto f = t.label (P::css (px)).withExtraKerningFactor (0.04f); const float w = juce::GlyphArrangement::getStringWidth (f, s) + S (2); md::paint::text (g, s, r.removeFromLeft (w), f, c, juce::Justification::centredLeft); r.removeFromLeft (S (after)); };
        word ("SONG / PATTERN", 11, P::col::of (0x8babbc), 6);
        word ("KEYS: " + focusText(), 13, P::col::of (0x8bdcf0), 10);
        if (st.editMode) word (playing ? juce::String::fromUTF8 ("\xe2\x97\x8f") + " RECORDING " + juce::String::fromUTF8 ("\xc2\xb7") + " TRACK " + juce::String (st.track + 1).paddedLeft ('0', 2)
                                       : juce::String::fromUTF8 ("\xe2\x97\x8f") + " EDIT " + juce::String::fromUTF8 ("\xc2\xb7") + " STEP ENTRY", 13, P::col::record, 6);
        else if (playing) word (juce::String::fromUTF8 ("\xe2\x96\xb6") + " PLAYING", 13, P::col::of (0x9deac0), 6);
    }
    if (! mr.patternBar.isEmpty())
    {
        const int b = proc.song.safeBlock (st.block);
        const juce::String name (proc.song.blocks[(size_t) b].name);
        auto r = mr.patternBar.withTrimmedLeft (S (6)).withRight ((float) trkBox.getX() - S (8));
        md::paint::textFit (g, "BLOCK " + juce::String (b).paddedLeft ('0', 3) + (name.trim().isEmpty() ? juce::String() : juce::String::fromUTF8 (" \xc2\xb7 ") + name.trim().toUpperCase()), r, t, false, P::col::of (0x6ad4f5), juce::Justification::centredLeft, S (P::css (16)));
    }
    if (! mr.patternFoot.isEmpty())
    {
        const auto f = t.label (P::css (11)); const auto c = P::col::of (0x92a9b9);
        auto r = mr.patternFoot.reduced (S (8), 0);
        const int lines = proc.song.blocks[(size_t) proc.song.safeBlock (st.block)].lines;
        md::paint::text (g, "INSTRUMENT " + juce::String::toHexString (st.instrument + 1).toUpperCase().paddedLeft ('0', 2), r, f, c, juce::Justification::centredRight);
        md::paint::text (g, "LINE " + juce::String (st.line).paddedLeft ('0', 2) + " / " + juce::String (lines - 1) + "     TRACK " + juce::String (st.track + 1).paddedLeft ('0', 2), r, f, c, juce::Justification::centredLeft);
    }
}
