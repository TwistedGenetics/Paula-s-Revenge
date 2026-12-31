// Paula's Revenge - main window
#include "PluginEditor.h"
#include "ui/RenderPlugins.h"
#include "ui/modern/PolarPaint.h"
#include "engine/DuckRules.h"
#include "engine/FxIdentity.h"
#include "ui/BankEdit.h"   // (MOD-V4 B: the dock's hooks)
#include "ui/InlineEdit.h"
#include "AutosaveFile.h"
#include "engine/Crunch.h"
#include "engine/HelixSynth.h"
#include "engine/CraftySynth.h"
#include "Diagnostics.h"
#include "ui/ChoiceBox.h"
#include "ui/LoadAsk.h"
#include "ui/MeterColours.h"
#include "engine/Capture.h"
#include "engine/Groove.h"
#include "SongFile.h"
#include "Mp3Export.h"
#include "engine/Bounce.h"
#include "engine/ModuleIO.h"
#include "Prefs.h"
#include "ui/modern/ModernTheme.h"

using namespace prv::ui;

namespace { const juce::String kHelpText = "SPACE=PLAY  RETURN=PLAY+REC  ESC=EDIT"; }

PaulaEditor::PaulaEditor (PaulaProcessor& p)
    : AudioProcessorEditor (p), proc (p),
      matrix (p), pattern (p), lane (p), pads (p),
      sequence (p, [this] { refreshAll(); }),
      blockPanel (p, [this] { refreshAll(); }),
      instruments (p, [this] { refreshAll(); if (params.isVisible()) params.refresh(); if (synthPage.isVisible()) synthPage.refresh(); },   // (PW.4 C05: the list's OUT and the page's in step)
                   [this] (const juce::String& s) { setStatus (s); }),
      spectrum (p), sampleEditor (p), browser (p), params (p), synthPage (p), midiPage (p), arrange (p), mixer (p), chords (p), samplePage (p), cvPage (p), cvSources (p), outMeter (p)
{
    auto& st = proc.editorState;
    st.skin = Theme::allowedSkin (st.skin); st.darkSkin = Theme::skinIsDark (st.skin);
    { juce::String said; prv::ui::scheme::use (prv::ui::schemefile::atStart (said)); schemeSaid = said; }   // (PW.9: the colour scheme picked)
    Theme::setSkinId ((Theme::SkinId) st.skin);
    prv::ui::modern::remakeLive(); prv::ui::modern::polar::col::remake(); prv::ui::boardcol::remake();
    Theme::crt = st.crt;
    // DARK: click flips WORKBENCH / DARK; right-click (or the View menu) has every SKIN and CRT
    skinBtn.setClickingTogglesState (false);
    skinBtn.onClick = [this, &st] { if (prv::ui::Theme::skin.custom()) showSkinMenu(); else setSkin (st.skin == 0 ? 1 : 0); };   // (MUTATOR / POLAR: the menu - a click never drops back to WORKBENCH)
    skinBtn.onRightClick = [this] { showSkinMenu(); };
    specBtn.onClick = [this, &st] { st.showSpectrum = specBtn.getToggleState(); resized(); };
    automation.onClose = [this] { autoBtn.triggerClick(); };
    autoBtn.onClick = [this, &st]
    {
        st.showAutomation = autoBtn.getToggleState();
        if (st.showAutomation && st.view != View::Pattern) setView (View::Pattern);
        automation.refresh();
        resized();
        setStatus (st.showAutomation ? "AUTOMATION: PICK A CONTROL ON THE LEFT, DOUBLE-CLICK THE GRAPH TO ADD POINTS (DRAG ITS TOP EDGE TO RESIZE)" : "AUTOMATION HIDDEN (THE ENVELOPES STILL PLAY)");
    };
    automation.onStatus = [this] (const juce::String& t) { setStatus (t); };
    enginePage.onAutomate = [this] (int target, int param) { automateControl (target, param); };
    mixer.onAutomate      = [this] (int target, int param) { automateControl (target, param); };
    // (Test Build 4, issue #3) a control's right-click also offers its automation's EDIT / BYPASS or ENABLE / CLEAR
    auto laneItems = [this] (int target, int param) { return automation.laneMenuItems (target, param, [this, target, param] { automateControl (target, param); }); };
    mixer.automationItems = laneItems;
    enginePage.automationItems = laneItems;
    enginePage.onTouched  = [this] (int target, int param) { touchedControl (target, param); };
    pattern.onTracksChanged = [this] { refreshAll(); resized(); };
    mixer.onTouched       = [this] (int target, int param) { touchedControl (target, param); };
    automation.onResize = [this, &st] (int h) { st.autoHeight = juce::jmax ((int) (prv::ui::Theme::px * 60), h); resized(); };

    // ---- title bar
    newBtn.onClick  = [this] { newSong(); };
    loadBtn.onClick = [this] { openLoadPanel(); };
    loadPanel.onOpen = [this] (const juce::File& f) { guardUnsaved ("OPENING " + f.getFileNameWithoutExtension().toUpperCase(), [this, f] { openSong (f); }); };
    loadPanel.onNew = [this] { guardUnsaved ("A NEW PROJECT", [this] { clearToNewSong(); }); };
    loadPanel.onBrowse = [this] { loadSong(); };
    saveBtn.onClick = [this] { saveSong(); };
    saveAsBtn.onClick = [this] { saveSongAs(); };
    undoBtn.onClick = [this] { if (! proc.history.undo()) setStatus ("NOTHING TO UNDO"); };
    redoBtn.onClick = [this] { if (! proc.history.redo()) setStatus ("NOTHING TO REDO"); };
    proc.history.onRestored = [this] (const juce::String& what) { historyRestored (what); };
    fullVelBtn.onClick = [this] { setFullVelocity (fullVelBtn.getToggleState()); };
    noteOffsBtn.onClick = [this] { setNoteOffs (noteOffsBtn.getToggleState()); };
    fullVelBtn.setToggleState (proc.fullVelocity.load(), juce::dontSendNotification);
    noteOffsBtn.setToggleState (prv::ui::PatternEditor::recordNoteOffs(), juce::dontSendNotification);
    autoInstBtn.onClick = [this] { setFollowInstrument (autoInstBtn.getToggleState()); };
    autoInstBtn.setToggleState (prv::ui::PatternEditor::followInstrument(), juce::dontSendNotification);
    autoInstBtn.setTooltip ("AUTO INST - ON: CLICKING A NOTE PICKS ITS INSTRUMENT. OFF: ONLY A CLICK ON THE INSTRUMENT NUMBER DOES");
    addChildComponent (autoInstBtn);   // (POLAR's command row shows it; the other skins: the CAPTURE menu's entry)
    // (Production Workflow item 53) HOME: back to the tracker's main screen - the pattern with its panels - from any page; the song
    // and playback carry on
    homeBtn.setTooltip ("HOME - BACK TO THE TRACKER'S MAIN SCREEN (THE SONG KEEPS PLAYING)");
    homeBtn.getProperties().set ("prvModern", true);
    modBtn.getProperties().set ("prvModern", true); modBtn.getProperties().set ("prvKind", (int) prv::ui::modern::KeyKind::Secondary);
    homeBtn.onClick = [this] { goHome(); };
    addChildComponent (homeBtn);
    for (auto* b : { &fullBtn, &barFx2Btn, &barArrBtn, &barFocusBtn }) { b->setClickingTogglesState (false); b->setWantsKeyboardFocus (false); addChildComponent (*b); }
    helpBtn.onClick = [this] { toggleHelp(); };
    help.onClose = [this] { setView (helpReturn == View::Help ? View::Pattern : helpReturn); };
    help.onStatus = [this] (const juce::String& m) { setStatus (m); };
    addChildComponent (help);
    // (Space while the song plays: it stops. PG-011: Space no longer touches EDIT)
    chords.onStopSong = [this] { pattern.stopPlayback(); refreshAll(); setStatus ("STOPPED"); };
    sampleEditor.onStopSong = [this] { pattern.stopPlayback(); refreshAll(); setStatus ("STOPPED"); };
    chords.onClose = [this] { setView (chordsReturn == View::Chords || chordsReturn == View::Help ? View::Pattern : chordsReturn); };
    chords.onStatus = [this] (const juce::String& m) { setStatus (m); };
    chords.onChanged = [this] { refreshAll(); };
    pattern.onInputNote = [this] (int note, bool on)
    {
        if (! (chords.isVisible() && chords.isRecording())) return false;
        chords.inputNote (note, on);
        return true;
    };
    addChildComponent (chords);
    // SAMPLE: record audio into the instrument
    samplePage.onClose = [this] { setView (sampleReturn == View::Sample || sampleReturn == View::Help ? View::Pattern : sampleReturn); };
    samplePage.onChanged = [this] { refreshAll(); };
    samplePage.onStatus = [this] (const juce::String& m) { setStatus (m); };
    samplePage.onAudioSettings = [this] { if (openAudioSettings) openAudioSettings(); else setStatus ("AUDIO/MIDI SETTINGS: IN THE APP MENU"); };
    samplePage.onEdit = [this] { setView (View::SampleEdit); };
    addChildComponent (samplePage);
    // CV out to a modular (ES-9)
    cvPage.onClose = [this] { setView (View::Pattern); };
    enginePage.onClose = [this] { setView (View::Pattern); };
    enginePage.onFitChanged = [this] { if (! inEngineWideCheck && modernUi && proc.editorState.view == View::Engine) resized(); };
    enginePage.onChanged = [this] { instruments.refresh(); };
    enginePage.onStatus = [this] (const juce::String& m) { setStatus (m); };
    enginePage.onLoadSample = [this] { openLoad (0); setStatus ("PICK A SAMPLE FOR GRANULAR - DOUBLE-CLICK OR LOAD INTO LOADS IT"); };
    enginePage.onLoadPadSample = [this] (int l)
    {
        browser.padLayer = l;
        openLoad (0);
        setStatus ("PICK A SAMPLE FOR PAD LAYER " + juce::String::charToString ((juce::juce_wchar) ('A' + l)) + " - CLICK TO HEAR IT, DOUBLE-CLICK OR LOAD INTO LOADS IT");
    };
    enginePage.onOptions = [this] { setView (View::Synth); };
    addChildComponent (enginePage);
    drumLab.onAutomate = enginePage.onAutomate; drumLab.automationItems = enginePage.automationItems; setUpDrumLab();   // (item 34)
    bankDock.onStatus = [this] (const juce::String& m) { setStatus (m); };   // (MOD-V4 B)
    bankDock.onClose = [this] { setMixerModulation (false); };                // (M-5: MIXER MODULATION's CLOSE)
    bankDock.onSize = [this] (prv::ui::BankDock::Size z)
    {
        // (PW.7) the mixer's is folded and opened with MODULATION itself; an instrument's keeps the size picked
        const bool strips = proc.editorState.view == View::Mixer && mixer.stripsShown();
        if (strips && (z != prv::ui::BankDock::Size::Folded) != mixerModOpen) { setMixerModulation (z != prv::ui::BankDock::Size::Folded); return; }
        resized();
    };
    addChildComponent (bankDock);
    modDockWanted = prv::prefs().getBoolValue ("modDock", false);   // (the earlier opt-in layout's preference: M-5 makes the dock POLAR's default)
    prv::ui::dockShownHook() = [this] (int bank)
    {
        if (! prv::ui::modV4Default()) return modDockWanted;
        return prv::ui::isMixerBank (bank) ? modulationDockBank() == bank : true;   // (M-5: an instrument's dock is fixed on its pages)
    };
    prv::ui::dockShowHook() = [this] (int bank, bool on)
    {
        if (! prv::ui::modV4Default()) { setModDock (on); return; }
        if (! prv::ui::isMixerBank (bank)) return;
        if (on) followChannel (bank);
        setMixerModulation (on);
    };
    prv::ui::dockSourceHook() = [this] (int bank) { return bankDock.isVisible() && bankDock.bank() == bank ? bankDock.source() : -1; };
    prv::ui::dockPickHook() = [this] (int bank, int source) { if (bankDock.isVisible() && bankDock.bank() == bank) bankDock.selectSource (source); };
    prv::ui::dockFollowHook() = [this] (int bank) { if (proc.editorState.view == View::Mixer && mixer.stripsShown()) followChannel (bank); };
    prv::ui::openMatrixHook() = [this] { openMatrix(); };
    prv::ui::openBankHook() = [this] (int bank)
    {
        // (MOD-V4 B: the overview's OPEN) the bank's page with its dock: an instrument's, a mixer channel's strip; PW.5's one mixer bank has no
        // page of its own any more - its assignments are on the matrix
        if (! prv::ui::modV4Default()) { modDockWanted = true; prv::prefs().setValue ("modDock", true); }
        if (bank == prv::ui::kMixerBank) { openMatrix (bank); return; }
        if (bank < 0) { setMixerModulation (true); return; }   // (the mixer's, on the channel it last showed)
        if (prv::ui::isChannelBank (bank)) { followChannel (bank); setMixerModulation (true); }
        else if (bank >= 0 && bank < prv::kMixInstruments)
        {
            proc.editorState.instrument = bank;
            const auto& in = proc.song.instruments[(size_t) bank];
            if (prv::isBuiltinKey (in.pluginKey)) setView (View::Engine);
            else if (in.isPlugin()) setView (View::Synth);
            else { fxReturn = proc.editorState.view; setView (View::Mixer); mixer.openInstrumentFx (bank); }
        }
        resized();
        setStatus ("MODULATION OF " + prv::ui::bankName (proc.song, bank) + ": ITS LFO 1-8 / DRAW 1-4 / ENV 1-8 IN THE DOCK");
    };
    bankDock.onMatrix = [this] { openMatrix (bankDock.bank()); };
    bankDock.onOpenRoute = matrix.onOpenRoute = [this] (int bank, int source, int route) { openRoute (bank, source, route); };
    matrix.onStatus = [this] (const juce::String& m) { setStatus (m); };
    matrix.onClose = [this] { setView (matrixReturn); };
    projects.page.onClose = [this] { setView (storageReturn); };
    addChildComponent (projects.page);
    matrix.onSongModulators = [this] { setView (View::Mixer); mixer.showMods(); mixer.refresh(); resized(); };
    matrix.editPool = [this] (const juce::String& label, bool merge, std::function<void (prv::MixerSettings&)> fn) { mixer.editMixer (label, merge, std::move (fn)); };
    addChildComponent (matrix);
    modBtn.setClickingTogglesState (false);
    modBtn.onClick = [this] { if (proc.editorState.view == View::Matrix) setView (matrixReturn); else openMatrix(); };
    prv::ui::setTip (&modBtn, "Modulation: every modulation in the song on one page, edited there");
    addChildComponent (modBtn);
    nav.onGo = [this] (int where) { goNav (where); };
    nav.inst.onClick = [this]
    {
        juce::Component::SafePointer<PaulaEditor> safe (this);
        std::vector<prv::ui::MenuItem> v;
        for (int i = 0; i < prv::kMaxInstruments; ++i)
            if (const auto& in = proc.song.instruments[(size_t) i]; in.hasData() || in.isPlugin() || in.isMidiOut() || in.isCvOut() || i == proc.editorState.instrument)
                v.push_back ({ navInstrumentText (i), [safe, i] { if (safe) safe->pickNavInstrument (i); } });
        prv::ui::showMenu ("INSTRUMENT", std::move (v));
    };
    addChildComponent (nav);
    dockHookOwner = this;
    synthPage.onOpenBuiltin = [this] { setView (View::Engine); };
    proc.pluginHost.onPutAway = [this] (const juce::String& n) { setStatus (n.toUpperCase() + " PUT AWAY, STILL RUNNING - CLICK ITS SLOT OR OPEN PLUG-IN WINDOW TO BRING IT BACK"); refreshAll(); };
    proc.pluginHost.onShowDocked = [this] { setView (View::Synth); synthPage.openWindow(); };
    cvPage.onChanged = [this] { refreshAll(); };
    cvPage.onStatus = [this] (const juce::String& m) { setStatus (m); };
    cvPage.onSources = [this] { setView (View::CvSources); };
    cvPage.onChords = [this] { openChords(); };
    addChildComponent (cvPage);
    cvSources.onClose = [this] { setView (proc.song.instruments[(size_t) proc.editorState.instrument].isCvOut() ? View::CvOut : View::Pattern); };
    cvSources.onStatus = [this] (const juce::String& m) { setStatus (m); };
    addChildComponent (cvSources);
    // an instrument's own effects: edited on the mixer's effect page, BACK returns here
    auto openInstrumentFx = [this] (int slot)
    {
        fxReturn = proc.editorState.view;
        setView (View::Mixer);
        mixer.openEffect (slot);
    };
    params.onOpenFx = openInstrumentFx;
    // (Production Workflow items 5 + 36) the FX-slot menu's REPLACE... and PRESETS... for an instrument's own slots: on the mixer's effect page too
    auto replaceInstrumentFx = [this] (int slot) { fxReturn = proc.editorState.view; setView (View::Mixer); mixer.replaceEffect (slot); };
    auto presetsInstrumentFx = [this] (int slot) { fxReturn = proc.editorState.view; setView (View::Mixer); mixer.effectPresets (slot); };
    params.onReplaceFx = replaceInstrumentFx; params.onPresetsFx = presetsInstrumentFx;
    synthPage.onReplaceFx = replaceInstrumentFx; synthPage.onPresetsFx = presetsInstrumentFx;
    // its own EQ and the 3 effects together (the EQ button on the FX row)
    auto openEqFx = [this]
    {
        fxReturn = proc.editorState.view;
        setView (View::Mixer);
        mixer.openInstrument (proc.editorState.instrument);
    };
    params.onOpenEqFx = openEqFx;
    instruments.openEqFx = openEqFx;   // (EQ/FX on the instruments panel)
    // (Test Build 4, PG-022, POLAR) EQ and FX: the instrument's two pages in the page area
    instruments.openEq = [this] { fxReturn = proc.editorState.view; setView (View::Mixer); mixer.openInstrumentEq (proc.editorState.instrument); };
    instruments.openFx = [this] { fxReturn = proc.editorState.view; setView (View::Mixer); mixer.openInstrumentFx (proc.editorState.instrument); };
    instruments.openPhrase = [this] (int k) { setView (View::Params); params.showPhrases (true); params.phraseView().select (k); };
    breakPage.onOpenPhrase = [this] (int k) { setView (View::Params); params.showPhrases (true); params.phraseView().select (k); };
    synthPage.onOpenEqFx = openEqFx;
    // a VST3 / AU instrument's filter and envelopes: the PARAMS page, BACK TO THE PLUG-IN returns
    synthPage.onOpenShape = [this] { paramsForPlugin = proc.editorState.instrument; setView (View::Params); };
    params.onBackToPlugin = [this] { paramsForPlugin = -1; setView (View::Synth); };
    params.onFitStretch = [this] (int lines) { setView (View::SampleEdit); sampleEditor.openFit (lines); };
    synthPage.onOpenFx = openInstrumentFx;
    mixer.onBackFromInstrument = [this] { setView (fxReturn == View::Mixer ? View::Params : fxReturn); };
    // (PG-021, POLAR) an instrument's own EQ / FX page beside the panels, like EDIT and PARAMS: lay out again when one comes
    // up or goes; MIXER is lit only for the MIXER itself
    mixer.onInstrumentPageChanged = [this]
    {
        mixerBtn.setToggleState (proc.editorState.view == View::Mixer && ! mixer.insetInWindow(), juce::dontSendNotification);
        if (polarR2 && proc.editorState.view == View::Mixer) { resized(); repaint(); }
    };
    instruments.openSample = [this] { openSample(); };
    pattern.onEditChords = [this] (int slot) { openChords (slot); };
    for (auto& a : recSeenTrack) for (auto& v : a) v = -1.0f;
    for (auto& a : recSeenInst) for (auto& v : a) v = -1.0f;
    for (auto& a : recLastTrack) for (auto& v : a) v = -1;
    for (auto& a : recLastInst) for (auto& v : a) v = -1;
    // INTERNET RADIO (a page of its own; it keeps playing on the others)
    radioBtn.setClickingTogglesState (false);
    radioBtn.onClick = [this]
    {
        if (proc.editorState.view == View::Radio) { radioPage.onClose(); return; }
        radioReturn = proc.editorState.view;
        setView (View::Radio);
    };
    // (PG-023, Test Build 4) TABLE: a permanent key of POLAR's bottom row, as Cmd+9 (again goes back); lit while the page is
    // open. The other skins keep Cmd+9 and the instrument's right-click (POLAR-first: INTERFACE_ALIGNMENT_REGISTER.md)
    phrasesNavBtn.setClickingTogglesState (false);
    phrasesNavBtn.onClick = [this] { openPhrases(); };
    phrasesNavBtn.setTitle ("PHRASES");
    phrasesNavBtn.setDescription ("Opens the selected instrument's phrases; press again to go back");
    phrasesNavBtn.getProperties().set ("prvViewBar", true);
    addChildComponent (phrasesNavBtn);
    tableNavBtn.setClickingTogglesState (false);
    tableNavBtn.onClick = [this] { openTable(); };
    tableNavBtn.setTitle ("TABLE");
    tableNavBtn.setDescription ("Opens the TABLE page (CMD+9); press again to go back");
    tableNavBtn.getProperties().set ("prvViewBar", true);
    addChildComponent (tableNavBtn);
    radioPage.onClose = [this] { setView (radioReturn == View::Radio ? View::Pattern : radioReturn); };
    radioPage.onStatus = [this] (const juce::String& m) { setStatus (m); };
    radioPage.onGrabbed = [this] (int) { refreshAll(); setView (View::SampleEdit); };
    addChildComponent (radioPage);
    // the BREAK page
    addChildComponent (breakPage);
    breakPage.onStatus = [this] (const juce::String& m) { setStatus (m); };
    breakPage.onChanged = [this] { refreshAll(); };
    breakPage.onClose = [this] { setView (breakReturn == View::Break ? View::Pattern : breakReturn); };
    addChildComponent (tablePage);
    tablePage.onStatus = [this] (const juce::String& m) { setStatus (m); };
    tablePage.onChanged = [this] { refreshAll(); };
    tablePage.onClose = [this] { setView (tableReturn == View::Table ? View::Pattern : tableReturn); };
    instruments.openBreak = [this] { openBreak(); };
    instruments.openTable = [this] { openTable(); };
    // LIVE MODE and VISUALS
    addChildComponent (livePage);
    livePage.onStatus = [this] (const juce::String& m) { setStatus (m); };
    livePage.onChanged = [this] { refreshAll(); };
    livePage.onClose = [this] { setView (liveReturn == View::Live ? View::Pattern : liveReturn); };
    livePage.visualsBtn.onClick = [this] { openVisuals(); };
    addChildComponent (visualsPage);
    visualsPage.onClose = [this] { setView (visualsReturn == View::Visuals ? View::Pattern : visualsReturn); };
    liveBtn.setClickingTogglesState (false);
    liveBtn.onClick = [this] { openLive(); };
    grooveBtn.setClickingTogglesState (false);
    grooveBtn.onClick = [this] { showGrooveMenu(); };
    recAutoBtn.onClick = [this, &st]
    {
        st.recAuto = recAutoBtn.getToggleState();
        setStatus (st.recAuto ? "REC AUTO ON: WITH EDIT ON AND THE SONG PLAYING, MOVING A LEARNED CONTROL WRITES ITS V / J / L / Q / H / W"
                              : "REC AUTO OFF");
        pattern.grabKeyboardFocus();
    };
    zoomOut.onClick = [this, &st] { st.uiZoom = std::max (-3, st.uiZoom - 1); resized(); repaint(); };
    zoomIn.onClick  = [this, &st] { st.uiZoom = std::min (4, st.uiZoom + 1); resized(); repaint(); };

    // ---- transport
    // SONG / BLOCK: play - and back to the main page (the pattern) from whatever page is open
    // (Production Workflow item 55, VDC) right-click SONG: the play line's timing - what delays the sound, and the manual calibration
    proc.visualOffsetMs.store (juce::jlimit (-50, 150, prv::prefs().getIntValue ("visualOffsetMs", 0)), std::memory_order_relaxed);
    proc.player.directAudition.store (prv::prefs().getBoolValue ("directAudition", false));   // (PW CP2 review s3: live audition)
    playSongBtn.onRightClick = [this]
    {
        const double rate = std::max (1.0, proc.getSampleRate());
        auto ms = [rate] (int smp) { return juce::String (smp * 1000.0 / rate, 1) + " MS"; };
        const int pdc = proc.player.latencySamples(), dev = proc.deviceOutLatency.load(), cal = proc.visualOffsetMs.load();
        const int offsets[] = { -20, -10, 0, 10, 20, 30, 50, 75, 100, 150 };
        juce::StringArray items;
        items.add ("THE PLAY LINE FOLLOWS THE SOUND: DELAY COMPENSATION " + ms (pdc) + " + DEVICE " + ms (dev) + " + CALIBRATION " + juce::String (cal) + " MS");
        for (int o : offsets) items.add (juce::String (o == cal ? "> " : "") + "CALIBRATION " + (o > 0 ? "+" : "") + juce::String (o) + " MS" + (o == 0 ? " (NONE)" : ""));
        items.add ("DIAGNOSTIC: TIMING AND LATENCY...");   // (D16)
        items.add (proc.performing() ? "MODE: PERFORMANCE (CHANGE TO STUDIO - FULL DELAY COMPENSATION, EVERYTHING BACK)"
                                     : "MODE: STUDIO (CHANGE TO PERFORMANCE - THE LEAST PLAYING LATENCY...)");   // (D16)
        items.add (automationTimingText (proc.song) + (proc.song.automationLegacy ? " (CORRECT IT...)" : " (BACK TO LEGACY...)"));   // (NEW-062 Option B)
        items.add (noteTimingText (proc.song) + (notesLegacy (proc.song) ? " (CORRECT IT...)" : proc.song.usesNoteTiming() || proc.song.usesLateLevel() ? " (BACK TO LEGACY...)" : ""));
        const int extra = items.size(); items.add (antiClickText (proc.song, proc.getSampleRate(), proc.player.options.model)); items.add (gritShutText (proc.song)); items.add (noteReleaseText (proc.song));
        juce::Component::SafePointer<PaulaEditor> safe (this);
        choice.show (*this, "DISPLAY TIMING", items, [safe, offsets, extra] (int a)
        {
            if (safe != nullptr && a == extra) { juce::MessageManager::callAsync ([safe] { if (safe != nullptr) safe->chooseAntiClick(); }); return; }
            if (safe != nullptr && a == extra + 2) { safe->setNoteRelease (! safe->proc.song.noteRelease); return; }
            if (safe != nullptr && a == extra + 1) { safe->setPlayChoices (safe->proc.song.antiClick, ! safe->proc.song.gritShut); return; }
            if (safe != nullptr && a == (int) std::size (offsets) + 1) { safe->openTiming(); return; }
            if (safe != nullptr && a == (int) std::size (offsets) + 2) { juce::MessageManager::callAsync ([safe] { if (safe != nullptr) safe->chooseLatencyMode(); }); return; }
            if (safe != nullptr && a == (int) std::size (offsets) + 3) { juce::MessageManager::callAsync ([safe] { if (safe != nullptr) safe->chooseAutomationTiming(); }); return; }
            if (safe != nullptr && a == (int) std::size (offsets) + 4) { juce::MessageManager::callAsync ([safe] { if (safe != nullptr) safe->chooseNoteTiming(); }); return; }
            if (safe == nullptr || a < 1 || a > (int) std::size (offsets)) return;
            const int o = offsets[a - 1];
            safe->proc.visualOffsetMs.store (o, std::memory_order_relaxed);
            prv::prefs().setValue ("visualOffsetMs", o); prv::prefs().saveIfNeeded();
            safe->setStatus ("PLAY LINE CALIBRATION " + juce::String (o > 0 ? "+" : "") + juce::String (o) + " MS (DISPLAY ONLY - THE SOUND IS UNCHANGED)");
        });
    };
    playSongBtn.onClick  = [this, &st]
    {
        // (PG-012) SONG pressed twice quickly: the song from its first position (once: from the position selected, as before)
        const auto now = juce::Time::getMillisecondCounter();
        const bool twice = lastSongPress != 0 && now - lastSongPress < 450;
        lastSongPress = twice ? 0 : now;
        if (twice) st.seqPos = 0;
        if (st.view != View::Pattern) setView (View::Pattern);
        proc.withLock ([&] { proc.player.playSong (st.seqPos, 0); });
        if (twice) { st.block = proc.song.safeBlock (proc.song.sequence[0]); st.line = 0; setStatus ("SONG: FROM THE BEGINNING"); }
        refreshAll();
    };
    playBlockBtn.onClick = [this, &st]
    {
        if (st.view != View::Pattern) setView (View::Pattern);
        // (v0.79) while playing: the block goes on in time (the one playing loops from where it is; another plays
        // when this one ends) - nothing restarts
        bool inTime = false, waits = false;
        proc.withLock ([&] { inTime = proc.player.cueBlock (st.block); waits = proc.player.queuedBlock() >= 0; if (! inTime) proc.player.playBlock (st.block, 0); });
        lastPickedBlock = st.block;
        refreshAll();
        if (inTime) setStatus (waits ? "BLOCK " + juce::String (st.block).paddedLeft ('0', 3) + " PLAYS NEXT - WHEN THIS BLOCK ENDS (IN TIME)"
                                     : "BLOCK " + juce::String (st.block).paddedLeft ('0', 3) + " LOOPS FROM HERE (IN TIME)");
    };
    stopBtn.onClick      = [this]
    {
        // STOP while already stopped: panic (all notes off on every MIDI output)
        if (! proc.player.isPlaying()) { proc.midiPanic(); setStatus ("PANIC: ALL NOTES OFF ON EVERY MIDI OUTPUT"); }
        pattern.stopPlayback(); refreshAll();
    };
    editBtn.onClick      = [this, &st] { st.editMode = editBtn.getToggleState(); pattern.grabKeyboardFocus(); refreshAll(); };
    captureBtn.onClick   = [this] { captureNow(); };
    // right-click EDIT: recording options and CAPTURE
    editBtn.onRightClick = [this, &st]
    {
        juce::Component::SafePointer<PaulaEditor> safe (this);
        choice.show (*this, "RECORDING", { st.recNoteOffs ? "STEP ENTRY NOTE-OFFS: ON (TURN OFF)" : "STEP ENTRY NOTE-OFFS: OFF (TURN ON)",
                                           prv::ui::PatternEditor::detectChords() ? "DETECT CHORDS: ON (TURN OFF)" : "DETECT CHORDS: OFF (TURN ON)",
                                           "CAPTURE WHAT I PLAYED (CMD+R)",
                                           prv::ui::PatternEditor::recordNoteOffs() ? "NOTE-OFFS: ON (TURN OFF - NO OFFS RECORDED AT ALL)" : "NOTE-OFFS: OFF (TURN ON)",
                                           proc.fullVelocity.load() ? "FULL VEL: ON (TURN OFF - USE THE KEYBOARD'S VELOCITY)" : "FULL VEL: OFF (TURN ON - EVERY NOTE AT 127)",
                                           prv::ui::PatternEditor::followInstrument() ? "AUTO INST: ON (TURN OFF)" : "AUTO INST: OFF (TURN ON - CLICKING A NOTE PICKS ITS INSTRUMENT)",
                                           "QUANTISE: " + quantiseName (prv::ui::PatternEditor::captureQuantise()) + " (CHANGE...)",
                                           proc.player.directAudition.load() ? "KEYS: DIRECT AUDITION (CHANGE TO: THROUGH THE SELECTED TRACK'S EFFECTS)"
                                                                             : "KEYS: THROUGH TRACK " + juce::String (st.track + 1) + "'S EFFECTS (CHANGE TO: DIRECT AUDITION)",
                                           prv::ui::PatternEditor::recordFlash() ? "RECORDING TRACK OUTLINE: FLASHING (CHANGE TO: STEADY)" : "RECORDING TRACK OUTLINE: STEADY (CHANGE TO: FLASHING)" },
                     [safe] (int a)
        {
            if (safe == nullptr) return;
            auto& s2 = safe->proc.editorState;
            if (a == 0)
            {
                s2.recNoteOffs = ! s2.recNoteOffs;
                safe->setStatus (s2.recNoteOffs ? "STEP ENTRY: LETTING GO OF A KEY WRITES OFF (PLUG-IN / MIDI-OUT INSTRUMENTS)"
                                                : "STEP ENTRY: NO NOTE-OFFS (WHILE PLAYING THEY'RE STILL RECORDED)");
            }
            else if (a == 1)
            {
                const bool on = ! prv::ui::PatternEditor::detectChords();
                prv::ui::PatternEditor::setDetectChords (on);
                safe->setStatus (on ? "DETECT CHORDS: NOTES PLAYED TOGETHER THAT MATCH THE CHORD TABLE GO IN AS ONE NOTE + #XY"
                                    : "DETECT CHORDS OFF: EVERY NOTE GOES IN AS PLAYED");
            }
            else if (a == 2) safe->captureNow();
            else if (a == 3) safe->setNoteOffs (! prv::ui::PatternEditor::recordNoteOffs());
            else if (a == 4) safe->setFullVelocity (! safe->proc.fullVelocity.load());
            else if (a == 5) safe->setFollowInstrument (! prv::ui::PatternEditor::followInstrument());
            else if (a == 6) juce::MessageManager::callAsync ([safe] { if (safe != nullptr) safe->chooseCaptureQuantise(); });   // (after this box has closed)
            else if (a == 7) safe->setDirectAudition (! safe->proc.player.directAudition.load());
            else if (a == 8)
            {
                const bool on = ! prv::ui::PatternEditor::recordFlash();   // (item 37)
                prv::ui::PatternEditor::setRecordFlash (on);
                safe->setStatus (on ? "RECORDING: THE TRACK BEING RECORDED HAS A FLASHING RED OUTLINE (POLAR)" : "RECORDING: THE TRACK BEING RECORDED HAS A STEADY RED OUTLINE (POLAR)");
                safe->pattern.repaint();
            }
        });
    };
    loopBtn.onClick      = [this] { pattern.setLoopOn (loopBtn.getToggleState()); pattern.grabKeyboardFocus(); refreshAll(); };
    followBtn.onClick    = [this, &st] { st.follow = followBtn.getToggleState(); refreshAll(); };
    // GRID: click steps 2 > 4 > 8 > 16; right-click picks one
    blockPanel.onGrid = [this]
    {
        const int g = prv::ui::PatternEditor::gridLines();
        setGridLines (g >= 16 ? 2 : g * 2);
        pattern.grabKeyboardFocus();
    };
    blockPanel.onGridMenu = [this] { chooseGrid(); };
    pattern.onClearBlock = [this] { blockPanel.clearBlockAsk(); };   // (Production Workflow item 20)
    // (PF-004 / PF-005) VIEW: click steps SCROLL > FULL > 1/2 > 1/4 > 1/8; right-click picks one, and LOOP PAGE
    blockPanel.onPageView = [this]
    {
        const int v = pattern.blockView();
        pattern.setBlockView (v == 0 ? 1 : v >= 8 ? 0 : v * 2);
        pattern.grabKeyboardFocus();
    };
    blockPanel.onPageViewMenu = [this]
    {
        juce::Component::SafePointer<PaulaEditor> safe (this);
        std::vector<prv::ui::MenuItem> items;
        const std::pair<int, const char*> views[] = { { 0, "SCROLL: THE BLOCK AT ITS USUAL SIZE" }, { 1, "FULL: THE WHOLE BLOCK AT ONCE" }, { 2, "1/2: HALF THE BLOCK TO A PAGE" },
                                                      { 4, "1/4: A QUARTER TO A PAGE" }, { 8, "1/8: AN EIGHTH TO A PAGE" } };
        for (auto& [d, name] : views)
            items.push_back ({ (pattern.blockView() == d ? "> " : "  ") + juce::String (name), [safe, d = d] { if (safe) { safe->pattern.setBlockView (d); safe->pattern.grabKeyboardFocus(); } } });
        items.push_back ({ proc.editorState.pageLoop ? "LOOP PAGE: OFF" : "LOOP PAGE: BLOCK PLAY LOOPS THE PAGE SHOWN", [safe] { if (safe) { safe->pattern.setPageLoop (! safe->proc.editorState.pageLoop); safe->pattern.grabKeyboardFocus(); } } });
        prv::ui::showMenu ("HOW MUCH OF THE BLOCK THE PATTERN SHOWS", std::move (items));
    };
    blockPanel.setGridLines (prv::ui::PatternEditor::gridLines());
    panelsBtn.onClick    = [this] { showPanels = panelsBtn.getToggleState(); resized(); };
    for (auto* b : { &tempoBox, &speedBox, &octBox, &stepBox }) b->compact = true;
    tempoBox.onChange = [this] (int v) { proc.history.settings ("BPM", true); proc.withLock ([&] { proc.song.tempo = v; }); };
    speedBox.onChange = [this] (int v) { proc.history.settings ("SPEED", true); proc.withLock ([&] { proc.song.speed = v; }); };
    octBox.onChange   = [&st] (int v) { st.octave = v; };
    stepBox.onChange  = [&st] (int v) { st.step = v; };
    octBox.labelChars = 4; stepBox.labelChars = 5; tempoBox.labelChars = 4; speedBox.labelChars = 4;
    speedBox.valueChars = 2; octBox.valueChars = 1; stepBox.valueChars = 2;

    // ---- paula strip
    auto setModel = [this] (prv::PaulaOptions::Model m)
    {
        proc.withLock ([&] { proc.player.options.model = m; });
        refreshAll();
    };
    a500Btn.onClick  = [this, setModel] { setModel (prv::PaulaOptions::Model::A500);
                                          setStatus ("A500 / A600 / A2000: PAULA, 4.4 KHZ OUTPUT FILTER"); };
    a1200Btn.onClick = [this, setModel] { setModel (prv::PaulaOptions::Model::A1200);
                                          setStatus ("A1200: PAULA, BRIGHT OUTPUT (-3 DB AROUND 14 KHZ)"); };
    a4000Btn.onClick = [this, setModel] { setModel (prv::PaulaOptions::Model::A4000);
                                          setStatus ("A4000: PAULA, 4.6 KHZ OUTPUT FILTER (MEASURED)"); };
    cleanBtn.onClick = [setModel] { setModel (prv::PaulaOptions::Model::Clean); };
    s950Btn.onClick  = [this, setModel] { setModel (prv::PaulaOptions::Model::S950);
                                          setStatus ("AKAI S950: 12-BIT, VARIABLE-RATE PLAYBACK, 6-POLE SWITCHED-CAP FILTER"); };
    s1000Btn.onClick = [this, setModel] { setModel (prv::PaulaOptions::Model::S1000);
                                          setStatus ("AKAI S1000: 16-BIT, INTERPOLATED PLAYBACK, CLEAN 44.1K OUTPUT FILTER"); };
    steppedBtn.onClick  = [this] { applyOptions(); };
    eightBitBtn.onClick = [this] { applyOptions(); };
    crunchBtn.onClick   = [this] { applyOptions(); };
    ledBtn.onClick = [this] { proc.history.settings ("LED FILTER"); proc.withLock ([&] { proc.song.ledFilterAtStart = ledBtn.getToggleState(); proc.player.setLed (ledBtn.getToggleState()); }); };
    sepSlider.defaultValue = 0.2f;
    sepSlider.labelChars = volSlider.labelChars = 4;
    volSlider.defaultValue = 1.0f;   // (PW.4 C04: MONITOR, 0 .. 100 % - unity at the top, no gain above it)
    volSlider.format = [] (float v) { return juce::String (juce::roundToInt (v * 100)) + "%"; };
    sepSlider.onChange = [this] (float) { applyOptions(); };
    volSlider.onChange = [this] (float) { applyOptions(); };
    // the master VOL: a compact box by the L / R meter (0-200 %, 100 = as it is)
    volBox.compact = true; volBox.labelChars = 3; volBox.valueChars = 3;
    volBox.onChange = [this] (int v) { volSlider.setValue (v / 100.0f); applyOptions(); setStatus (monitorStatus (v)); };
    // SEP (stereo separation) lives in a menu now: right-click a machine button, or the View menu
    for (auto* b : { &a500Btn, &a1200Btn, &a4000Btn, &cleanBtn, &s950Btn, &s1000Btn }) b->onRightClick = [this] { showSeparationMenu(); };

    // ---- song strip
    viewBtn.onClick = [this, &st] { st.fourTrackView = viewBtn.getToggleState(); refreshAll(); };

    pattern.onStateChanged = [this] { refreshAll(); };
    pattern.onViewChanged = [this] { resized(); };
    pattern.onBounce = [this] { askBounce(); };
    params.onEditPhrase = [this] (int b, int t)
    {
        auto& st = proc.editorState;
        st.block = proc.song.safeBlock (b);
        st.track = juce::jlimit (0, proc.song.numTracks - 1, t);
        st.line = 0;
        setView (View::Pattern);
        refreshAll();
        setStatus ("THE PHRASE: BLOCK " + juce::String (st.block).paddedLeft ('0', 3) + " TRACK " + juce::String (st.track + 1) + " - WRITE IT FROM C-3 (THE NOTE PLAYED MOVES IT)");
    };
    pattern.onResample = [this] { resampleChop(); };
    addChildComponent (lane);
    addChildComponent (bankBar);
    addChildComponent (notes);
    notes.onStatus = [this] (const juce::String& m) { setStatus (m); };
    notes.onClose = [this] { if (sequence.returnFocus) sequence.returnFocus(); };
    notes.onSongChanged = [this] { repaint(); };
    addChildComponent (pads);
    lane.onPick = [this] (int pos) { if (sequence.songPlaying() && songJumpClick (pos)) { refreshAll(); return; } sequence.selectPosition (pos); };
    // (Production Workflow items 16 + 50) clicks while the song plays: song jumps
    lane.onPlayingPick = [this] (int pos) { const bool taken = songJumpClick (pos); if (taken) refreshAll(); return taken; };
    sequence.onPlayingClick = [this] (int pos) { return songJumpClick (pos); };
    sequence.onSongJump = [this] (int pos, int how) { songJump (pos, how); };
    sequence.onJumpClickSetting = [this] { askJumpClickMode(); };
    sequence.jumpClickName = [] { const int m = jumpClickMode(); return juce::String (m == 1 ? "JUMPS NOW" : m == 2 ? "ONLY SELECTS" : "PLAYS IT WHEN THIS BLOCK ENDS"); };
    // (Beta 3) the arranger edits the song: what it changes shows everywhere, and its keys follow the SEQUENCE list's rules
    lane.onChanged = [this] (const juce::String& m) { refreshAll(); if (m.isNotEmpty()) setStatus (m); };
    lane.onHide = [this] { setLane (false); };
    lane.returnFocus = [this] { if (sequence.returnFocus) sequence.returnFocus(); };
    lane.keyToPage = [this] (const juce::KeyPress& k) { if (proc.editorState.view == View::Pattern) pattern.keyPressed (k); };
    pads.onPadDown = [this] (int ins)
    {
        auto& es = proc.editorState;
        if (es.instrument != ins) { es.instrument = ins; proc.jamInstrument = ins; refreshAll(); }
        pattern.padDown();
        setStatus ("PAD " + juce::String (ins % 16 + 1) + ": INSTRUMENT " + juce::String (ins + 1).paddedLeft ('0', 2)
                   + (es.editMode ? " - WRITTEN AT THE CURSOR" : " - EDIT ON WRITES IT AT THE CURSOR"));
    };
    pads.onPadUp = [this] { pattern.padUp(); };
    pads.onBank = [this] { setStatus ("PADS BANK " + juce::String::charToString ((juce::juce_wchar) ('A' + proc.editorState.padBank))
                                      + ": INSTRUMENTS " + juce::String (proc.editorState.padBank * 16 + 1) + "-" + juce::String (std::min (prv::kMaxInstruments, proc.editorState.padBank * 16 + 16))); };
    pattern.onFollowInstrument = [this] (int ins)
    {
        if (proc.editorState.instrument == ins) return;
        proc.editorState.instrument = ins;
        proc.jamInstrument = ins;
        refreshAll();
    };
    pattern.onSelectionMenu = [this] (int line, int track, int group)
    {
        juce::Component::SafePointer<PaulaEditor> safe (this);
        choice.show (*this, "THE HIGHLIGHTED NOTES", { "BOUNCE: NO FX", "BOUNCE: INSTRUMENT FX ONLY", "BOUNCE: MIXER FX ONLY", "BOUNCE: ALL FX", "EFFECT COMMANDS...",
                                                        "REVERSE THE LINES", "STUTTER (THE FIRST QUARTER, OVER AND OVER)", "RATCHET (ROLLS THAT SPEED UP)", "RE-SEQUENCE THE SLICES (SHUFFLE)",
                                                        "CONDITION (WHICH PASSES PLAY)...", "FILL... (THE FIRST NOTE EVERY n LINES, OR FADE / ALTERNATE AN EFFECT COLUMN)", "BOUNCE... (ONE INSTRUMENT OR A GROUP - MODES A / B / C)",
                                                        "CHANGE INSTRUMENT... (EVERY HIGHLIGHTED NOTE)", "TRANSPOSE... (THE HIGHLIGHTED NOTES; CMD+UP / DOWN TOO)",
                                                        "TRIPLETS... (ONE LANE'S NOTES: 3 IN 4, 8 OR 16 LINES)", "MUTE / UNMUTE THE NOTES (CMD+SHIFT+U)" },
                     [safe, line, track, group] (int a)
        {
            if (safe == nullptr) return;
            if (a >= 0 && a <= 3) safe->bounceSelection (a);   // (CP18 review s6: renders in the dialog; what to do next is asked when it's in)
            else if (a == 4) safe->pattern.openCommandMenu (line, track, group);
            else if (a >= 5 && a <= 8) { safe->pattern.breakTool (a - 5); safe->refreshAll(); }
            else if (a == 9) safe->showConditionMenu();
            else if (a == 10) juce::MessageManager::callAsync ([safe] { if (safe != nullptr) safe->pattern.showFillMenu(); });
            else if (a == 11) safe->askBounce();
            else if (a == 12) safe->askChangeInstrument();
            else if (a == 13) safe->askTranspose();
            else if (a == 14) safe->askTriplets();   // (Production Workflow item 27, option 1)
            else if (a == 15) { safe->pattern.muteNotes(); safe->refreshAll(); }   // (item 24)
        });
    };
    // (Production Workflow items 23 + 49) the instrument lane highlighted on its own: what to do with its numbers
    pattern.onInstrumentSelectionMenu = [this] (int, int)
    {
        juce::Component::SafePointer<PaulaEditor> safe (this);
        choice.show (*this, "THE HIGHLIGHTED INSTRUMENT NUMBERS", { "CHANGE INSTRUMENT...", "THE NEXT INSTRUMENT (+1, OR DOWN)", "THE ONE BEFORE (-1, OR UP)",
                                                                    "CLEAR THE NUMBERS (THE NOTES KEPT)" }, [safe] (int a)
        {
            if (safe == nullptr) return;
            if (a == 0) safe->askChangeInstrument();
            else if (a == 1 || a == 2)
            {
                const int n = safe->pattern.stepSelectedInstrument (a == 1 ? 1 : -1);
                if (const int now = safe->pattern.selectedInstrument(); now >= 0) { safe->proc.editorState.instrument = now; safe->refreshAll(); }
                safe->setStatus (juce::String (n) + (n == 1 ? " INSTRUMENT NUMBER " : " INSTRUMENT NUMBERS ") + (a == 1 ? "+1" : "-1") + " (UNDO PUTS THEM BACK)");
            }
            else if (a == 3) { safe->pattern.deleteSelection(); safe->setStatus ("THE HIGHLIGHTED INSTRUMENT NUMBERS CLEARED - THE NOTES PLAY THE TRACK'S LAST INSTRUMENT (UNDO PUTS THEM BACK)"); }
        });
    };
    pattern.onStatus = [this] (const juce::String& m) { setStatus (m); };
    blockPanel.onCopyBlock = [this] (bool cut) { pattern.copyBlock (cut); };
    blockPanel.onPasteBlock = [this] { pattern.pasteBlock(); };
    prv::ui::menuHook() = [this] (const juce::String& t, const juce::StringArray& a, std::function<void (int)> done) { choice.show (*this, t, a, std::move (done)); };
    pattern.onVuMenu = [this] { showMeterColourMenu (false); };
    outMeter.onColourMenu = [this] { showMeterColourMenu (false); };
    mixer.onMeterColourMenu = [this] { showMeterColourMenu (false); };
    spectrum.onColourMenu = [this] { showMeterColourMenu (true); };
    pattern.onSpectrumMenu = [this] { showMeterColourMenu (true); };

    // PARAMS: a plug-in instrument has its own page
    instruments.openParams = [this]
    {
        if (params.phrasesShown()) params.showPhrases (false);   // (PARAMS is the sound; PHRASES has its own key)
        const auto& in = proc.song.instruments[(size_t) proc.editorState.instrument];
        // (PW6-C04, owner 24 Dec 2026) a built-in synth: its filter and envelopes, not its settings (EDIT, or BACK TO PLUG-IN there, has those)
        setView (in.isMidiOut() ? View::MidiOut : in.isCvOut() ? View::CvOut : in.isPlugin() && ! in.isBuiltin() ? View::Synth : View::Params);
        notePageKey (3);
    };
    sequence.openArrange = [this] { setView (View::Pattern); setLane (true); };
    sequence.openNotes = [this] { openNotes (false); sequence.notesBtn.setToggleState (notes.isOpen() && ! notes.showingFeedback(), juce::dontSendNotification); };   // (item 46)   // (Beta 3.1: the ARRANGER, not the SONG VIEW page)
    sequence.openBlock = [this] { setFocusSection (PaulaProcessor::FocusSection::Page); if (proc.editorState.view != View::Pattern) setView (View::Pattern); pattern.grabKeyboardFocus(); };
    blockPanel.toPage = lane.toPage = instruments.toPage = [this] { setFocusSection (PaulaProcessor::FocusSection::Page); };
    addMouseListener (&focusClicks, true);   // (every click in the window: which section it was in)
    focusClicks.ed = this;
    instruments.openLoadMenu = [this] { showLoadMenu(); };
    sequence.onStatus = [this] (const juce::String& m) { setStatus (m); };
    sequence.returnFocus = [this]
    {
        // (PB-002, Beta 3.1) a side section that was clicked keeps the keyboard until the page is clicked (or Return / Esc)
        if (auto* sec = focusComponent()) { if (sec->isShowing() || sec->isVisible()) { sec->grabKeyboardFocus(); return; } }
        if (auto* page = pageComponent()) page->grabKeyboardFocus();
    };
    // (PB-002) the side lists never keep Delete, and the instrument list never keeps the keyboard
    instruments.returnFocus = [this] { if (sequence.returnFocus) sequence.returnFocus(); };
    arrange.onClose = [this] { setView (View::Pattern); };
    arrange.onChanged = [this] { sequence.refresh(); blockPanel.refresh(); };
    arrange.onStatus = [this] (const juce::String& m) { setStatus (m); };
    addChildComponent (arrange);
    mixer.onClose = [this] { setView (View::Pattern); };
    mixer.onStatus = [this] (const juce::String& m) { setStatus (m); };
    mixer.onOpenGroups = [this] { openGroups(); };   // (mixer stage 5)
    mixer.onTrackNamesChanged = [this] { pattern.repaint(); repaint(); };   // (Production Workflow item 11: one name, both places)
    mixer.onPlayStop = [this] (bool song) { pattern.togglePlayStop (song, true); refreshAll(); };
    mixer.onPageShown = [this] { if (polarR2 && modulationDockBank() != (bankDock.isVisible() ? bankDock.bank() : -1)) resized(); };   // (PW.6: the page's bank docked at once, not at the next tick)
    mixer.onModulation = [this] (bool open) { setMixerModulation (open); };
    mixer.onOctave = [this] { refreshAll(); mixer.repaint(); };
    addChildComponent (mixer);
    mixerBtn.onClick = [this]
    {
        // (PG-021) on an instrument's own EQ / FX page in the page area, MIXER opens the MIXER itself
        if (proc.editorState.view == View::Mixer && mixer.insetInWindow()) { mixer.showStrips(); return; }
        if (polarR2 && modernUi && proc.editorState.view == View::Mixer && mixer.groupsViewShown()) { mixer.showStrips(); mixer.showGroupsView (false); refreshAll(); return; }   // (PW.7: GROUPS is its own place in the row)
        setView (proc.editorState.view == View::Mixer ? View::Pattern : View::Mixer);
    };
    // (PG-009) ARRANGER: straight from the main window. From another page it comes back to the pattern with the arranger open.
    sequence.arrangerBtn.setClickingTogglesState (false);
    sequence.arrangerBtn.onClick = [this]
    {
        const bool shown = proc.editorState.showLane && proc.editorState.view == View::Pattern;
        if (proc.editorState.view != View::Pattern) setView (View::Pattern);
        setLane (! shown);
    };
    prv::ui::setTip (&sequence.arrangerBtn, "Arranger: the whole song as clips over the pattern. Click a clip to go there; drag to select; right-click to edit");
    fx2Btn.onClick = [this, &st] { st.showFx2 = fx2Btn.getToggleState(); if (! st.showFx2) st.column = std::min (st.column, 5); refreshAll(); };
    params.onClose = [this] { setView (View::Pattern); };
    params.onPhrases = [this] { resized(); refreshAll(); };
    params.onNoteRelease = [this] (bool on) { setNoteRelease (on); };
    params.onUsePlugin = [this]
    {
        juce::Component::SafePointer<PaulaEditor> safe (this);
        choice.show (*this, "PLAY THIS INSTRUMENT WITH", { "A VST3 / AU INSTRUMENT", "MIDI OUT TO HARDWARE", "CV OUT TO A MODULAR (ES-9)" }, [safe] (int a)
        {
            if (safe == nullptr || a < 0) return;
            if (a == 0) { safe->setView (View::Synth); safe->synthPage.opened (true); }
            else if (a == 1) { safe->setView (View::MidiOut); safe->midiPage.opened (true); }
            else safe->makeCvOut();
        });
    };
    params.onStatus = [this] (const juce::String& m) { setStatus (m); };
    midiPage.onClose = [this] { setView (View::Pattern); };
    midiPage.onChords = [this] { openChords(); };
    synthPage.onChords = [this] { openChords(); };
    midiPage.onChanged = [this] { refreshAll(); };
    midiPage.onStatus = [this] (const juce::String& m) { setStatus (m); };
    addChildComponent (midiPage);
    synthPage.onClose = [this] { setView (View::Pattern); };
    synthPage.onFindBreak = [this] (const juce::String& path)
    {
        if (projects.isProject()) { prv::AssetNeed n; n.kind = prv::AssetNeed::Kind::Break; n.id = "break:" + path; projects.findAsset (n); return; }   // (a project: into its own files, as ARCHIVE > CHECK FIRST does)
        juce::Component::SafePointer<PaulaEditor> safe (this); const auto was = juce::File::createFileWithoutCheckingPath (path); auto start = was.getParentDirectory(); if (! start.isDirectory()) start = prv::storage::folder (prv::storage::Place::Samples); if (! start.isDirectory()) start = juce::File::getSpecialLocation (juce::File::userMusicDirectory);
        projects.askFile ("Find " + was.getFileName(), start, "*.wav;*.aif;*.aiff;*.flac;*.mp3;*.rx2;*.rex", [safe, path] (juce::File f) { if (safe != nullptr) safe->synthPage.useBreak (path, f); });
    };
    synthPage.onBack = [this] { setView (instrPageReturn); };   // (PF-018: where the plug-in's page was opened from)
    synthPage.onChanged = [this] { refreshAll(); };
    synthPage.onStatus = [this] (const juce::String& m) { setStatus (m); };
    synthPage.onAutomate = [this] (int target, int param) { automateControl (target, param); };   // (MOD-V4 C)
    addChildComponent (synthPage);
    params.onChanged = [this] { instruments.refresh(); };
    addChildComponent (params);
    sequence.pushStructUndo = [this] (const juce::String& w) { pattern.pushStructureUndo (w); };
    blockPanel.pushStructUndo = [this] (const juce::String& w) { pattern.pushStructureUndo (w); };
    blockPanel.onDouble = [this] { pattern.doubleBlock(); };
    blockPanel.onStatus = [this] (const juce::String& m) { setStatus (m); };
    blockPanel.returnFocus = [this] { if (sequence.returnFocus) sequence.returnFocus(); };
    blockPanel.onHalve = [this] { pattern.halveBlock(); };
    pattern.onMoveSequence = [this] (int d) { sequence.moveSelected (d); };
    instruments.openBrowser = [this] { setView (View::Browser); notePageKey (1); };
    instruments.openSource = [this] (int kind) { openLoad (kind); notePageKey (1); };
    instruments.openReplaceKeep = [this] (int i) { replaceKeepSettings (i); };
    for (int k = 0; k < 5; ++k)
    {
        static const int kindOfTab[5] = { 0, 4, 1, 2, 3 };   // SAMPLES, SYNTHS, VST / AU, MIDI OUT, CV OUT
        loadTab[k].setClickingTogglesState (false);
        loadTab[k].onClick = [this, k] { openLoad (kindOfTab[k]); };
        addChildComponent (loadTab[k]);
    }
    addChildComponent (loadClose); addChildComponent (synthTiles);
    loadClose.onClick = [this] { if (synthTilesOpen || proc.editorState.view == View::Browser) { synthTilesOpen = false; browser.keyPressed (juce::KeyPress (juce::KeyPress::escapeKey)); } else setView (View::Pattern); };
    synthTiles.onCancel = [this] { synthTilesOpen = false; setView (returnView); };
    instruments.onShowSaved = [this] (int i) { return showSavedInstruments (i); };
    synthTiles.extra[0].setButtonText ("ANOTHER FILE..."); synthTiles.extra[1].setButtonText ("SHOW THE FOLDER");
    synthTiles.extra[0].onClick = [this] { const int i = proc.editorState.instrument; synthTilesOpen = false; setView (returnView); instruments.browseInstrument (i); };
    synthTiles.extra[1].onClick = [] { auto d = prv::instrumentFolder(); d.createDirectory(); d.revealToUser(); };
    instruments.openSampleEditor = [this]
    {
        // EDIT opens the instrument: a sample's editor, a built-in synth's panel, CHOPPAGE's panel in its page, a
        // VST / AU's own window
        const auto& in = proc.song.instruments[(size_t) proc.editorState.instrument];
        if (in.isMidiOut()) setView (View::MidiOut);
        else if (in.isCvOut()) setView (View::CvOut);
        else if (in.isBuiltin()) setView (View::Engine);
        else if (auto* sy = in.isPlugin() ? proc.synthAt (proc.editorState.instrument) : nullptr; sy != nullptr && prv::PluginHost::docks (sy->instance()))
        {
            setView (View::Synth);          // CHOPPAGE (an instrument with its panel in the page): its panel, here
            synthPage.openWindow();
        }
        else if (in.isPlugin() && synthPage.embedsEditor()) { setView (View::Synth); synthPage.openWindow(); }   // (POLAR, PG-025: its editor in its page)
        else if (in.isPlugin()) synthPage.openWindow();
        else setView (View::SampleEdit);
        notePageKey (2);
    };
    sampleEditor.onChanged = [this] { instruments.refresh(); };
    sampleEditor.onClose = [this] { setView (View::Pattern); };
    sampleEditor.onLoadSample = [this] { setView (View::Browser); };   // (it comes back here)
    sampleEditor.onStatus = [this] (const juce::String& m) { setStatus (m); };
    sampleEditor.onStems = [this] { splitStems(); };
    prv::ui::Theme::markDarkPage (stemsPanel);
    addChildComponent (stemsPanel);
    browser.onLoaded = [this] { refreshAll(); setView (returnView); };
    browser.onClose = [this] { browser.padLayer = browser.drumLane = -1; setView (returnView); };
    browser.onStatus = [this] (const juce::String& m) { setStatus (m); };
    addChildComponent (sampleEditor);
    addChildComponent (browser);
    addChildComponent (automation);
    addChildComponent (crtOverlay);
    addChildComponent (dragReadout);
    // SMARTER LAYOUT: the sidebar panels fold to their titles
    for (auto* f : { &seqFold, &blockFold, &instFold }) { addChildComponent (*f); f->onRightClick = [this] { showSidebarMenu(); }; }
    // (a folded section opened by its title: it has the keyboard, as after any click in it)
    seqFold.onClick   = [this] { foldPanel (1, false); setFocusSection (PaulaProcessor::FocusSection::Sequence); };
    blockFold.onClick = [this] { foldPanel (2, false); setFocusSection (PaulaProcessor::FocusSection::Block); };
    instFold.onClick  = [this] { foldPanel (4, false); setFocusSection (PaulaProcessor::FocusSection::Instruments); };
    titleClicks.ed = this;
    sequence.onShowAll = [this] (bool on) { setSequenceShowAll (on); };
    sequence.addMouseListener (&titleClicks, false);
    blockPanel.addMouseListener (&titleClicks, false);
    instruments.addMouseListener (&titleClicks, false);
    // PICTURES: icons beside the labels (when there's room for both at full size)
    using Icon = prv::ui::PixButton::Icon;
    for (auto* b : { &viewBtn, &panelsBtn, &skinBtn, &specBtn, &fx2Btn, &recAutoBtn, &grooveBtn, &radioBtn, &autoBtn, &liveBtn })
        b->getProperties().set ("prvViewBar", true);   // (POLAR draws these as angled tabs)
    helpBtn.icon = Icon::Help; newBtn.icon = Icon::Page; loadBtn.icon = Icon::Folder; saveBtn.icon = Icon::Disk; saveAsBtn.icon = Icon::Disk;
    undoBtn.icon = Icon::Undo; redoBtn.icon = Icon::Redo; mixerBtn.icon = Icon::Mixer; specBtn.icon = Icon::Spectrum;
    radioBtn.icon = Icon::Radio; autoBtn.icon = Icon::Curve;
    prv::ui::DragReadout::instance = &dragReadout;

    mixer.outputMeter = [this]() -> prv::ui::FaderMeter::Shown { const auto o = outMeter.now(); return { o.l, o.r, o.holdL, o.holdR }; };   // (ticked before the mixer, in the same frame)
    addChildComponent (logoMark);   // (PW.10: shown only while it is on)
    for (auto* c : std::initializer_list<juce::Component*> {
            &helpBtn, &newBtn, &loadBtn, &saveBtn, &saveAsBtn, &undoBtn, &redoBtn, &fullVelBtn, &noteOffsBtn, &zoomOut, &zoomIn, &outMeter,
            &playSongBtn, &playBlockBtn, &stopBtn, &editBtn, &captureBtn, &loopBtn, &followBtn, &panelsBtn, &tempoBox, &speedBox, &octBox, &stepBox, &posLabel,
            &a500Btn, &a1200Btn, &a4000Btn, &cleanBtn, &s950Btn, &s1000Btn, &steppedBtn, &eightBitBtn, &crunchBtn, &ledBtn, &ledLabel, &volBox,
            &viewBtn, &mixerBtn, &statusLabel,
            &skinBtn, &specBtn, &fx2Btn, &recAutoBtn, &grooveBtn, &radioBtn, &autoBtn, &liveBtn, &spectrum,
            &pattern, &sequence, &blockPanel, &instruments })
        addAndMakeVisible (c);

    panelsBtn.setToggleState (true, juce::dontSendNotification);
    initModern();   // (UI-2: MUTATOR / POLAR)
    setStatus (kHelpText);

    setResizable (true, true);
    // (the transport row at full size; MUTATOR / POLAR: 1280 x 800, D7)
    if (prv::ui::Theme::skin.custom()) setResizeLimits (1280, 800, 8000, 5000);
    else setResizeLimits (1000, 640, 8000, 5000);
    setSize (1440, 900);
    refreshAll();
    setView (st.view == View::Browser ? View::Pattern : st.view);
    startTimerHz (60);
    juce::MessageManager::callAsync ([safe = juce::Component::SafePointer<PaulaEditor> (this)] { if (safe) safe->pattern.grabKeyboardFocus(); });

    // with a plug-in's window in front, the computer keyboard still plays (and edits) here
    proc.pluginHost.onWindowKey = [this] (const juce::KeyPress& k)
    {
        if (k.getKeyCode() == juce::KeyPress::escapeKey && cancelLearning()) return true;   // (PW.7, D3)
        if (k.getKeyCode() == juce::KeyPress::escapeKey || k.getKeyCode() == juce::KeyPress::tabKey) return false;
        // (PB-010, Test Build 4) as with the page: a side section (SEQUENCE / ARRANGER / BLOCK) that was last clicked never
        // takes a key typed in a plug-in's window (Backspace there took a song position out)
        const juce::ScopedValueSetter<bool> fromPlugin (keyFromPluginWindow, true);
        return keyPressed (k);
    };
    proc.pluginHost.onWindowKeyState = [this] (bool down) { keyStateFromElsewhere (down); };
    if (schemeSaid.isNotEmpty())   // (PW.9: after the start's own messages)
    {
        juce::Component::SafePointer<PaulaEditor> safe (this);
        juce::MessageManager::callAsync ([safe] { if (safe != nullptr) safe->setStatus (safe->schemeSaid); });
    }
    proc.pluginHost.appWindow = this;   // (TB4 owner feedback, NEW-038: plug-in windows open over this window and stay in front of it)
}

void PaulaEditor::keyStateFromElsewhere (bool down)
{
    // (v0.79) a key coming up goes to EVERY page that plays notes from the keys - each lets go of the notes whose
    // keys are up. Before, only the page on screen heard it, and only when it had the focus: after a click on a
    // knob or button (the window had the focus) or a change of page, the note never stopped
    sampleEditor.keyStateChanged (down);
    browser.keyStateChanged (down);
    instruments.keyStateChanged (down);
    enginePage.keyStateChanged (down);
    params.keyStateChanged (down);
    synthPage.keyStateChanged (down);
    midiPage.keyStateChanged (down);
    mixer.keyStateChanged (down);
    chords.keyStateChanged (down);
    cvPage.keyStateChanged (down);
    livePage.keyStateChanged (down);
    pattern.keyStateChanged (down);
}

bool PaulaEditor::keyStateChanged (bool down)
{
    keyStateFromElsewhere (down);
    return false;
}

PaulaEditor::~PaulaEditor()
{
    proc.pluginHost.onShowDocked = nullptr; proc.pluginHost.onPutAway = nullptr;
    proc.pluginHost.appWindow = nullptr;
    prv::ui::menuHook() = nullptr;
    if (dockHookOwner == this) { prv::ui::dockFollowHook() = nullptr; prv::ui::dockPickHook() = nullptr; prv::ui::openMatrixHook() = nullptr; prv::ui::dockShownHook() = nullptr; prv::ui::dockShowHook() = nullptr; prv::ui::dockSourceHook() = nullptr; prv::ui::openBankHook() = nullptr; dockHookOwner = nullptr; }   // (MOD-V4 B)
    if (prv::ui::DragReadout::instance == &dragReadout) prv::ui::DragReadout::instance = nullptr;
    sequence.removeMouseListener (&titleClicks);
    blockPanel.removeMouseListener (&titleClicks);
    instruments.removeMouseListener (&titleClicks);
    proc.pluginHost.onWindowKey = nullptr;
    proc.pluginHost.onWindowKeyState = nullptr;
    stopTimer();
    proc.history.onRestored = nullptr;
    waitForSave();   // (a save still being written finishes first)
}

void PaulaEditor::historyRestored (const juce::String& what)
{
    sampleEditor.stop();
    sampleEditor.instrumentSelected();
    sampleEditor.repaint();
    pattern.syncLoop();
    if (params.isVisible()) params.refresh();
    if (synthPage.isVisible()) synthPage.refresh();
    if (arrange.isVisible()) arrange.opened();
    if (mixer.isVisible()) mixer.refresh();
    setStatus (what);
    refreshAll();
    repaint();
}

// (v0.86) a control's right-click AUTOMATE: the AUTOMATION panel opens under the pattern with that control picked. Its
// list follows the track and instrument you're on, so they move to the control's own first
void PaulaEditor::automateControl (int target, int param)
{
    auto& st = proc.editorState;
    {
        std::string why;   // (CP16 review s7) a group's send that couldn't move without making a loop: not automated, and why
        if (prv::mixroute::movingSendRefused (proc.song.mixer, proc.song.movedGroupSends(), target, param, &why)) { setStatus ("NOT AUTOMATED: " + juce::String (why)); return; }
        // (CP18 review s2) a lane on a send is a route even at zero: refused when a group duck would then dip twice or duck its own trigger
        prv::duckrules::Conflict dc;
        if (prv::duckrules::movingSendRefused (proc.song.mixer, proc.song.movedTrackSends(), proc.song.movedGroupSends(), target, param, &why, &dc)) { mixer.sayDuck ("NOT AUTOMATED: ", proc.song.mixer, dc); return; }
    }
    if (prv::isTrackSlot (target)) st.track = prv::trackOfSlot (target);
    else if (prv::isInstrumentSlot (target)) st.instrument = prv::instrumentOfSlot (target);
    else if (target >= prv::kModStripBase && target < prv::kModStripBase + prv::kMixTracks) st.track = target - prv::kModStripBase;
    else if (target >= prv::kAutoInstrumentBase && target < prv::kAutoInstrumentBase + prv::kMaxInstruments) st.instrument = target - prv::kAutoInstrumentBase;
    st.track = juce::jlimit (0, std::max (0, proc.song.numTracks - 1), st.track);
    st.showAutomation = true;
    autoBtn.setToggleState (true, juce::dontSendNotification);
    setView (View::Pattern);
    refreshAll();
    resized();
    if (automation.show (target, param))
        setStatus ("AUTOMATION: " + automation.selectedName() + " - DOUBLE-CLICK THE GRAPH TO ADD POINTS, OR DRAW");
    else
        setStatus ("THAT CONTROL ISN'T IN THE AUTOMATION LIST HERE");
}

// (v0.92) a control was moved: the AUTOMATION panel's list picks it (shown or not), so its envelope is there to draw
void PaulaEditor::touchedControl (int target, int param)
{
    if (target == lastTouched.first && param == lastTouched.second) return;
    lastTouched = { target, param };
    if (automation.follow (target, param) && proc.editorState.showAutomation)
        setStatus ("AUTOMATION: " + automation.selectedName() + " (THE LAST CONTROL YOU MOVED)");
}

juce::Component* PaulaEditor::pageComponent()
{
    switch (proc.editorState.view)
    {
        case View::SampleEdit: return &sampleEditor;
        case View::Browser: return &browser;
        case View::Params: return &params;
        case View::Synth: return &synthPage;
        case View::MidiOut: return &midiPage;
        case View::Arrange: return &arrange;
        case View::Mixer: return &mixer;
        case View::Help: return &help;
        case View::Chords: return &chords;
        case View::Sample: return &samplePage;
        case View::CvOut: return &cvPage;
        case View::CvSources: return &cvSources;
        case View::Radio: return &radioPage;
        case View::Break: return &breakPage;
        case View::Table: return &tablePage;
        case View::Live: return &livePage;
        case View::Visuals: return &visualsPage;
        case View::Matrix: return &matrix;
        case View::Storage: return &projects.page;
        case View::Pattern: return &pattern;
    }
    return &pattern;
}

// (PB-002, Beta 3.1) the section the keyboard edits
juce::Component* PaulaEditor::focusComponent()
{
    switch (proc.editorState.focus)
    {
        case PaulaProcessor::FocusSection::Sequence: return &sequence;
        case PaulaProcessor::FocusSection::Arranger: return &lane;
        case PaulaProcessor::FocusSection::Block:    return &blockPanel;
        case PaulaProcessor::FocusSection::Instruments: return &instruments;
        case PaulaProcessor::FocusSection::Page:     break;
    }
    return nullptr;
}

void PaulaEditor::setFocusSection (PaulaProcessor::FocusSection f)
{
    auto& st = proc.editorState;
    if (f == PaulaProcessor::FocusSection::Arranger && ! lane.isVisible()) f = PaulaProcessor::FocusSection::Page;
    const bool was = st.focus != f;
    st.focus = f;
    if (auto* sec = focusComponent()) { if (! sec->hasKeyboardFocus (true)) sec->grabKeyboardFocus(); }
    else if (was && sequence.returnFocus) sequence.returnFocus();
    if (was)
    {
        repaint();
        if (f == PaulaProcessor::FocusSection::Sequence) setStatus ("SEQUENCE LIST: UP / DOWN PICK THE POSITION; DELETE TAKES IT OUT OF THE SONG (THE BLOCK IS KEPT) - CUT, COPY AND PASTE WORK HERE; RETURN GOES BACK TO THE PATTERN");
        if (f == PaulaProcessor::FocusSection::Arranger) setStatus ("ARRANGER: DELETE TAKES THE POSITION OUT OF THE SONG (THE BLOCK IS KEPT) - CUT, COPY, PASTE AND THE ARROWS WORK HERE; RETURN GOES BACK TO THE PATTERN");
        if (f == PaulaProcessor::FocusSection::Instruments) setStatus ("INSTRUMENTS: UP / DOWN, PAGE UP / DOWN, HOME / END PICK THE INSTRUMENT; THE NOTE KEYS PLAY IT (NOTHING IS WRITTEN); CMD+C / X / V COPY, CUT, PASTE IT; DELETE ASKS BEFORE CLEARING IT; RETURN OR A CLICK ON THE PAGE GIVES IT THE KEYBOARD BACK");
        if (f == PaulaProcessor::FocusSection::Block)    setStatus ("BLOCK: DELETE ASKS BEFORE DELETING THE BLOCK ITSELF - COPY, CUT, PASTE AND THE ARROWS WORK ON BLOCKS HERE; RETURN GOES BACK TO THE PATTERN");
    }
}

// a click anywhere in the window: in a side section, that section gets the keyboard; on the page (or the instrument list,
// which only picks what the page plays), the page does. Clicks on menus, the transport and the title leave it as it is.
void PaulaEditor::FocusClicks::mouseDown (const juce::MouseEvent& e)
{
    if (ed == nullptr || e.eventComponent == nullptr) return;
    auto* c = e.eventComponent;
    if (dynamic_cast<juce::TextEditor*> (c) != nullptr) return;   // (a name being typed keeps the keyboard)
    auto in = [c] (juce::Component& s) { return c == &s || s.isParentOf (c); };
    using F = PaulaProcessor::FocusSection;
    if (in (ed->sequence))        ed->setFocusSection (F::Sequence);
    else if (in (ed->lane))       ed->setFocusSection (F::Arranger);
    else if (in (ed->blockPanel)) ed->setFocusSection (F::Block);
    // (Production Workflow item 38, PB-010 reopened; owner: "each window needs its own focus") a click in the INSTRUMENTS list
    // gives it the keyboard: its arrows pick instruments and never move the pattern; the keys it doesn't use (notes, Delete ...)
    // still go to the page. Its keys (LOAD, EDIT ...) and controls under the list leave the keyboard where it was
    else if (in (ed->instruments.listComponent())) ed->setFocusSection (F::Instruments);
    else if (in (ed->instruments) || in (ed->pattern)) ed->setFocusSection (F::Page);
    // (PB-010, Test Build 4) the AUTOMATION strip under the pattern: the keyboard is the page's (it was left with the SEQUENCE
    // list, BLOCK or ARRANGER if one had it, and the keys the strip didn't use went there)
    else if (in (ed->automation)) ed->setFocusSection (F::Page);
    else if (in (ed->notes)) ed->setFocusSection (F::Page);   // (PB-010) NOTES over the page: the page's keyboard
    else if (auto* page = ed->pageComponent(); page != nullptr && in (*page)) ed->setFocusSection (F::Page);
}

void PaulaEditor::paintOverChildren (juce::Graphics& g)
{
    // (PB-002, Beta 3.1) the section that has the keyboard, when it isn't the page: a thin line round it in the skin's own
    // highlight colour. Nothing is drawn while the page has the keyboard, as before.
    if (auto* sec = focusComponent())
        if (sec->isVisible())
        {
            // (Production Workflow item 18, PG-032) never over an open menu / question: the line was drawn over the children,
            // the arrangement position menu included (owner image p07_18)
            if (const auto menu = choice.panelInParent(); ! menu.isEmpty()) g.excludeClipRegion (menu);
            if (tips.isVisible() && tips.getParentComponent() == this) g.excludeClipRegion (tips.getBounds());   // (PW.12, brief s3) nor across a tooltip's words
            const float t = 2.0f;
            g.setColour (polarR2 ? prv::ui::modern::polar::col::focus : prv::ui::Theme::skin.hot);   // (PW.7: the approved cyan)
            if (polarR2) g.drawRoundedRectangle (sec->getBounds().toFloat().reduced (1.0f), prv::ui::modern::live().s (sec == &lane ? 2.0f : 4.0f), t);
            else g.drawRect (sec->getBounds().toFloat(), t);
        }
}

void PaulaEditor::setView (View v)
{
    auto& st = proc.editorState;
    // (Beta 3.1) the SONG VIEW page is consolidated into the ARRANGER: anything that still asks for it (a saved window
    // state, an old shortcut) gets the pattern with the ARRANGER over it
    if (v == View::Arrange) { v = View::Pattern; st.showLane = true; }
    if (v != View::Mixer) mixerModOpen = false;   // (M-5: leaving the mixer closes MIXER MODULATION)
    if (notes.isOpen()) notes.close();
    {
        // (PF-018) BACK on a plug-in's page: the page it was opened from - remembered when the instrument's pages are entered
        // from somewhere else (the mixer, the sample page ...), not when moving between its own pages
        auto own = [] (View w) { return w == View::Synth || w == View::Params || w == View::Engine || w == View::MidiOut || w == View::CvOut; };
        if (own (v) && ! own (st.view)) instrPageReturn = st.view == View::Help || st.view == View::Browser ? View::Pattern : st.view;
    }
    if (v == View::Browser && st.view != View::Browser) returnView = st.view;
    const bool tilesClosed = synthTilesOpen; if (synthTilesOpen) { synthTilesOpen = false; synthTiles.setVisible (false); }
    if (st.view == View::SampleEdit && v != View::SampleEdit) sampleEditor.stop();
    if (st.view == View::Params && v != View::Params) proc.withLock ([&] { proc.player.jamAllOff(); });
    if (st.view == View::Synth && v != View::Synth) proc.withLock ([&] { proc.player.jamAllOff(); });
    if (st.view == View::MidiOut && v != View::MidiOut) proc.withLock ([&] { proc.player.jamAllOff(); });
    if (st.view == View::CvOut && v != View::CvOut) proc.withLock ([&] { proc.player.jamAllOff(); });
    if (st.view == View::Engine && v != View::Engine) proc.withLock ([&] { proc.player.jamAllOff(); });   // (v0.79)
    if (v == View::Matrix && st.view != View::Matrix) matrixReturn = st.view == View::Help || st.view == View::Browser ? View::Pattern : st.view;
    if (v == View::Storage && st.view != View::Storage) storageReturn = st.view == View::Help || st.view == View::Browser ? View::Pattern : st.view;
    auto wide = [] (View w) { return w == View::Storage || w == View::Matrix || w == View::Params || w == View::Synth || w == View::Mixer || w == View::Help || w == View::Chords || w == View::CvSources || w == View::Radio || w == View::Break || w == View::Live || w == View::Table; };
    if (st.view == View::Visuals && v != View::Visuals) visualsPage.closed();
    const bool layoutChange = tilesClosed || wide (st.view) != wide (v)
                           || (modernUi && (st.view == View::Engine) != (v == View::Engine))   // (UI-4: the spectrum's room)
                           || (st.view == View::Mixer) != (v == View::Mixer);   // (NEW-047: the mixer is laid out only while it is the view)
    st.view = v;
    if (st.focus != PaulaProcessor::FocusSection::Page) { st.focus = PaulaProcessor::FocusSection::Page; repaint(); }   // (a page opened: the keyboard is the page's)
    if (layoutChange) resized();
    pattern.setVisible (v == View::Pattern);
    sampleEditor.setVisible (v == View::SampleEdit);
    browser.setVisible (v == View::Browser);
    params.setVisible (v == View::Params);
    synthPage.setVisible (v == View::Synth);
    midiPage.setVisible (v == View::MidiOut);
    arrange.setVisible (v == View::Arrange);
    mixer.setVisible (v == View::Mixer);
    help.setVisible (v == View::Help);
    chords.setVisible (v == View::Chords);
    samplePage.setVisible (v == View::Sample);
    cvPage.setVisible (v == View::CvOut);
    showEnginePages();
    cvSources.setVisible (v == View::CvSources);
    radioPage.setVisible (v == View::Radio);
    breakPage.setVisible (v == View::Break);
    tablePage.setVisible (v == View::Table);
    livePage.setVisible (v == View::Live);
    visualsPage.setVisible (v == View::Visuals);
    matrix.setVisible (v == View::Matrix);
    projects.page.setVisible (v == View::Storage);
    modBtn.setToggleState (v == View::Matrix, juce::dontSendNotification);
    if (v == View::Visuals) visualsPage.toFront (false);
    liveBtn.setToggleState (v == View::Live, juce::dontSendNotification);
    tableNavBtn.setToggleState (v == View::Table, juce::dontSendNotification);
    radioBtn.setToggleState (v == View::Radio || proc.radio.state() != prv::RadioPlayer::State::Stopped, juce::dontSendNotification);
    helpBtn.setToggleState (v == View::Help, juce::dontSendNotification);
    mixerBtn.setToggleState (v == View::Mixer && ! mixer.insetInWindow(), juce::dontSendNotification);
    sequence.arrangerBtn.setToggleState (proc.editorState.showLane && v == View::Pattern, juce::dontSendNotification);
    if (v == View::Params) { params.refresh(); params.grabKeyboardFocus(); }
    else if (v == View::Synth) synthPage.opened (false);
    else if (v == View::MidiOut) midiPage.opened (false);
    else if (v == View::Arrange) arrange.opened();
    else if (v == View::SampleEdit) { sampleEditor.instrumentSelected(); sampleEditor.grabKeyboardFocus(); }
    else if (v == View::Browser) browser.opened();
    else if (v == View::Mixer) mixer.opened();
    else if (v == View::Help) help.opened();
    else if (v == View::Chords) chords.opened();
    else if (v == View::Sample) samplePage.opened();
    else if (v == View::CvOut) cvPage.opened();
    else if (v == View::Engine) { if (drumLab.isVisible()) drumLab.grabKeyboardFocus(); else { enginePage.refresh(); enginePage.grabKeyboardFocus(); } }
    else if (v == View::CvSources) cvSources.opened();
    else if (v == View::Radio) radioPage.opened();
    else if (v == View::Break) breakPage.opened();
    else if (v == View::Table) tablePage.opened();
    else if (v == View::Live) livePage.opened();
    else if (v == View::Visuals) visualsPage.opened();
    else if (v == View::Matrix) { matrix.refresh (true); matrix.grabKeyboardFocus(); }
    else if (v == View::Storage) { projects.page.refresh(); projects.page.grabKeyboardFocus(); }
    else pattern.grabKeyboardFocus();
    refreshAll();
}

// ---------------------------------------------------------------------------
void PaulaEditor::applyOptions()
{
    proc.withLock ([&] {
        auto& o = proc.player.options;
        if (! o.isAkai())   // the Akai models show their own fixed settings on these buttons
        {
            o.zeroOrderHold = steppedBtn.getToggleState();
            o.eightBit = eightBitBtn.getToggleState();
            if (o.isAmiga()) o.crunch8ch = crunchBtn.getToggleState();
        }
        o.stereoSep = sepSlider.value;
    });
    proc.setMonitor (volSlider.value);   // (PW.4 C04: MONITOR - the listening level, the processor's, never in the mix)
}

juce::String PaulaEditor::monitorStatus (int percent)
{
    return "MONITOR " + juce::String (percent) + "% - LISTENING LEVEL ONLY (SPEAKERS / HEADPHONES): THE MIX, THE MASTER FADER AND EVERY EXPORT STAY AS THEY ARE";
}

void PaulaEditor::syncPlayKeys()
{
    using M = prv::Player::Mode;
    const int m = polarR2 ? proc.player.uiMode.load (std::memory_order_relaxed) : (int) M::Stopped;
    const bool songOn = m == (int) M::Song, blockOn = m == (int) M::Block;
    if (playSongBtn.getToggleState() != songOn) playSongBtn.setToggleState (songOn, juce::dontSendNotification);
    if (playBlockBtn.getToggleState() != blockOn) playBlockBtn.setToggleState (blockOn, juce::dontSendNotification);
}

void PaulaEditor::refreshAll()
{
    auto& st = proc.editorState;
    {
        static const int tabOfKind[5] = { 0, 2, 3, 4, 1 };
        if (loadTabsShown() != tabsLaidOut || (tabsLaidOut && ! loadTab[tabOfKind[loadTabShown()]].getToggleState())) resized();   // (LOAD's tabs came or went)
    }
    if (bankBar.isVisible() != (st.view == View::Pattern && bankBar.wanted())) resized();   // (Beta 3.1: the track banks came or went)
    else if (bankBar.isVisible()) bankBar.repaint();
    const auto& song = proc.song;
    st.block = song.safeBlock (st.block);
    st.line = juce::jlimit (0, song.blocks[(size_t) st.block].lines - 1, st.line);
    // (PF-003) the Block Menu and the sequencer lead the arrangement as well as following it: a block picked there (the
    // song position not having moved) takes the position to the next place in the song that plays it, so the ARRANGER,
    // the SEQUENCE list and SONG VIEW show where the block being edited is. A block the song doesn't play leaves the
    // position alone. (Not while the song plays: the position is the player's then. Not on LIVE: its blocks are launched.)
    {
        const int n = (int) song.sequence.size();
        st.seqPos = juce::jlimit (0, std::max (0, n - 1), st.seqPos);
        const bool songPlaying = proc.player.isPlaying() && proc.player.getMode() == prv::Player::Mode::Song;
        if (st.block != syncedBlock && st.seqPos == syncedPos && syncedBlock >= 0 && ! songPlaying && st.view != View::Live
            && song.safeBlock (song.sequence[(size_t) st.seqPos]) != st.block)
            // (PW6-C01) the nearest place that plays it, the one before first: stepping down a block and up again comes back to where it was
            // (it took the next one after, so Up went further down the song)
            for (int k = 1, from = st.seqPos; k < 2 * n; ++k)
            {
                const int p = from + (k % 2 == 1 ? -(k + 1) / 2 : k / 2);
                if (p < 0 || p >= n) continue;
                if (song.safeBlock (song.sequence[(size_t) p]) == st.block) { st.seqPos = p; st.seqAnchor = st.seqSelCursor = -1; break; }
            }
        syncedBlock = st.block; syncedPos = st.seqPos;
    }
    st.track = juce::jlimit (0, song.numTracks - 1, st.track);
    // block play: picking another block plays it next, in time - the block playing plays to its end first (v0.79)
    if (pattern.followMoved) lastPickedBlock = st.block;   // (E01: FOLLOW showing what plays picks nothing)
    if (st.block != lastPickedBlock)
    {
        lastPickedBlock = st.block;
        bool cued = false; int was = -1;
        if (st.view != View::Live)
            proc.withLock ([&] { if (proc.player.getMode() == prv::Player::Mode::Block) { was = proc.player.queuedBlock(); cued = proc.player.cueBlock (st.block) && proc.player.queuedBlock() >= 0; } });
        if (cued) setStatus ("BLOCK " + juce::String (st.block).paddedLeft ('0', 3) + " PLAYS NEXT - WHEN THIS BLOCK ENDS (IN TIME)");
        else if (was >= 0) setStatus ("BLOCK " + juce::String (st.block).paddedLeft ('0', 3) + " PLAYS ON");
    }
    if (chords.isVisible()) chords.refresh();

    const auto& o = proc.player.options;
    a500Btn.setToggleState (o.model == prv::PaulaOptions::Model::A500, juce::dontSendNotification);
    a1200Btn.setToggleState (o.model == prv::PaulaOptions::Model::A1200, juce::dontSendNotification);
    a4000Btn.setToggleState (o.model == prv::PaulaOptions::Model::A4000, juce::dontSendNotification);
    cleanBtn.setToggleState (o.model == prv::PaulaOptions::Model::Clean, juce::dontSendNotification);
    s950Btn.setToggleState (o.model == prv::PaulaOptions::Model::S950, juce::dontSendNotification);
    s1000Btn.setToggleState (o.model == prv::PaulaOptions::Model::S1000, juce::dontSendNotification);
    // the Akai models set these themselves; show what they do
    const bool akai = o.isAkai();
    steppedBtn.setToggleState (o.stepped(), juce::dontSendNotification);
    eightBitBtn.setToggleState (akai ? false : o.eightBit, juce::dontSendNotification);
    crunchBtn.setToggleState (o.isAmiga() && o.crunch8ch, juce::dontSendNotification);
    steppedBtn.setEnabled (! akai);
    eightBitBtn.setEnabled (! akai);
    crunchBtn.setEnabled (o.isAmiga());   // 8CH GRIT: the Amiga models
    ledBtn.setEnabled (! akai);
    ledBtn.setToggleState (song.ledFilterAtStart, juce::dontSendNotification);
    sepSlider.setValue (o.stereoSep);
    volSlider.setValue (proc.monitor());
    volBox.setValue (juce::roundToInt (proc.monitor() * 100.0f));

    editBtn.setToggleState (st.editMode, juce::dontSendNotification);
    loopBtn.setToggleState (st.loopOn, juce::dontSendNotification);
    syncPlayKeys();
    undoBtn.setEnabled (proc.history.canUndo());
    redoBtn.setEnabled (proc.history.canRedo());
    followBtn.setToggleState (st.follow, juce::dontSendNotification);
    tempoBox.setValue (song.tempo);
    speedBox.setValue (song.speed);
    octBox.setValue (st.octave);
    stepBox.setValue (st.step);

    viewBtn.setToggleState (st.fourTrackView, juce::dontSendNotification);
    blockPanel.setPageViewName (prv::ui::PatternEditor::blockViewName (pattern.blockView()));
    if (st.darkSkin != prv::ui::Theme::skinIsDark (st.skin)) st.skin = prv::ui::Theme::allowedSkin (st.darkSkin ? 1 : 0);   // (something set DARK directly)
    skinBtn.setToggleState (st.skin != 0, juce::dontSendNotification);
    if (sequence.wholeBtn.getToggleState() && seqSpread != (sequence.visibleListRows() < (int) proc.song.sequence.size() || seqSpread))
        resized();   // (SHOW ALL: the song grew past the sidebar)
    // (WORKBENCH and DARK: the button says DARK, off or on; the long names short; the rest by name)
    skinBtn.setButtonText (st.skin == 2 ? "KS 1.3" : st.skin == 3 ? "HI CON" : st.skin <= 1 ? "DARK"
                           : st.skin == (int) prv::ui::Theme::SkinId::MutatorHeritage ? juce::String ("M HERITAGE")
                           : st.skin == (int) prv::ui::Theme::SkinId::PolarHeritage ? juce::String ("P HERITAGE")
                           : prv::ui::Theme::skinName ((prv::ui::Theme::SkinId) juce::jlimit (0, prv::ui::Theme::kSkins - 1, st.skin)));
    specBtn.setToggleState (st.showSpectrum, juce::dontSendNotification);
    autoBtn.setToggleState (st.showAutomation, juce::dontSendNotification);
    automation.refresh();
    fx2Btn.setToggleState (st.showFx2, juce::dontSendNotification);
    recAutoBtn.setToggleState (st.recAuto, juce::dontSendNotification);
    grooveBtn.setToggleState (proc.song.grooveKind != 0, juce::dontSendNotification);
    if (! st.showFx2) st.column = std::min (st.column, 5);
    // (PG-021) an instrument's own EQ / FX page beside the panels follows the instrument picked there, as PARAMS does
    if (st.view == View::Mixer && mixer.insetInWindow()) mixer.followInstrument (st.instrument);

    proc.jamInstrument = st.instrument;
    sequence.refresh();
    blockPanel.refresh();
    instruments.refresh();
    pattern.repaint();
    if (arrange.isVisible()) arrange.repaint();
    repaint (getLocalBounds().removeFromTop (modernUi ? (int) std::ceil (mr.title.getBottom()) : (int) (prv::ui::Theme::px * 14)));
}

void PaulaEditor::setStatus (const juce::String& s)
{
    statusText = s.toUpperCase();
    statusLabel.setText (statusText);
    statusTimer = 30 * 12;
}

void PaulaEditor::timerCallback()
{
    // (v0.79) a key that came up while a menu or another window had the keys: its note stops anyway
    if (++keyPoll >= 6) { keyPoll = 0; keyStateFromElsewhere (false); }
    if ((frame & 7) == 5) projects.tick();   // (PW-WP3: the notes file, an archive being made)
    if ((frame & 7) == 0) tickModern();   // (UI-2: CPU, the song's name, TRK - 7.5 times a second)
    if ((frame & 3) == 1) tickLogo();   // (PW.10, item 25: 15 times a second, nothing at all while it is off)
    if ((frame & 1) == 0) tickActivity();   // (items 22 + 54, POLAR: 30 times a second)
    // (mixer stage 9) while anything is soloed, what it reaches follows the song's routing as it is now (an UNDO, a load, a destination
    // changed anywhere): worked out again 7.5 times a second - only flags that change are written
    if ((frame & 7) == 2 && proc.muteSolo.anySolo()) proc.applyMuteSolo();
    // (MOD-V4 C) the banks' routes on hosted parameters, found again by their IDs (a plug-in loaded, replaced or updated): twice a second;
    // a parameter that went is said once (the overview lists it)
    if ((frame & 31) == 10)
    {
        const auto before = proc.hostedMissing.size();
        const auto gone = proc.resolveHostedRoutes();
        if (gone.size() > before) setStatus ("MODULATION: " + gone.back() + (gone.size() > 1 ? " (AND " + juce::String ((int) gone.size() - 1) + " MORE - SEE THE MODULATION OVERVIEW)" : juce::String()));
    }
    // (CP18 review s2, rule 1) the safety net under every check: should anything leave a group duck that would dip twice or duck its own
    // trigger (a paste of lanes, a restored step meeting a later one - or the engine meeting one), it is SUSPENDED and said, never doubled
    if ((frame & 15) == 6)
    {
        const bool engineMet = proc.player.mixer().uiDuckConflicts.exchange (0, std::memory_order_relaxed) > 0;
        if (proc.song.mixer.duck.groupsNow() != 0 || engineMet)
        {
            std::string notes;
            uint32_t newly = 0;
            proc.withLock ([&] { newly = prv::duckrules::suspendConflicts (proc.song.mixer, proc.song.movedTrackSends(), proc.song.movedGroupSends(), &notes); });
            if (newly != 0) { mixer.sayDuckNotes (juce::String (notes)); mixer.refresh(); }
        }
    }
    if ((frame & 7) == 4 && sequence.notesBtn.isVisible())   // (item 46: NOTES lit while the song's notes are open, however they were opened)
        sequence.notesBtn.setToggleState (notes.isOpen() && ! notes.showingFeedback(), juce::dontSendNotification);
    // FILL: while F2 is held (or latched with Shift+F2, or the BREAK page's FILL)
    {
        const bool held = hasKeyboardFocus (true) && juce::KeyPress::isKeyCurrentlyDown (juce::KeyPress::F2Key);
        const bool want = fillLatched || held || breakPage.fillBtn.getToggleState();
        if (proc.player.fill.load() != want)
        {
            proc.player.fill.store (want);
            pattern.repaint();
            if (held) setStatus ("FILL - ?01 STEPS PLAY, ?02 STEPS DON'T (SHIFT+F2 LATCHES IT)");
        }
    }
    // LIVE FEEDBACK at 60 frames a second: the pattern (play line, meters, scopes, note flashes) and the output meter
    proc.player.jamTrack.store (proc.editorState.track, std::memory_order_relaxed);   // (AUTO instruments play what you play out of this track)
    pattern.tick();
    outMeter.tick();
    if (mixer.isVisible()) mixer.tickMeters();
    if ((++frame & 1) != 0) return;   // everything else, 30 times a second as before
    syncPlayKeys();   // (MF-003: SONG / BLOCK follow the playback mode, however it changed)
    if (lane.isVisible()) { lane.tick(); if ((frame & 15) == 0) lane.repaint(); }   // (and now and then: notes typed in show up)
    if ((frame & 15) == 0)
    {
        // STRETCH: refit stretched instruments when the tempo or LINES changed (about 4 times a second)
        proc.collectFadedEffects();   // (CP11 review A: effects that finished fading out, freed here)
        const auto said = proc.refreshStretches();
        if (! said.isEmpty()) { setStatus (said[said.size() - 1]); instruments.repaint(); if (params.isVisible()) params.refresh(); }
    }
    prv::Diagnostics::get().tick();   // (slow audio blocks into the log; a stall of this window too)
    {
        // the radio's changes, and it running dry (the network too slow), into the log
        const int rs = (int) proc.radio.state();
        const auto dry = proc.radio.underruns();
        if (rs != lastRadioState)
        {
            const auto s = proc.radio.station();
            const auto why = proc.radio.problem();
            prv::Diagnostics::get().log ("RADIO " + prv::RadioPlayer::stateName ((prv::RadioPlayer::State) rs) + ": " + s.name + " (" + s.format() + ") " + s.url
                                         + (why.isNotEmpty() ? " - " + why : juce::String()));
            lastRadioState = rs;
        }
        if (dry > lastRadioDry)
            prv::Diagnostics::get().log ("RADIO RAN DRY (THE STATION / NETWORK FELL BEHIND): " + proc.radio.station().name + ", " + juce::String (dry) + " TIMES SO FAR");
        lastRadioDry = dry;
    }
    // the pattern gets the keyboard back when nothing else has it (after a dialog, a plug-in
    // window, the app coming to the front...), so typing always lands in the pattern
    if (proc.editorState.view == View::Pattern && juce::ModalComponentManager::getInstance()->getNumModalComponents() == 0
        && ! juce::ModifierKeys::currentModifiers.isAnyMouseButtonDown())
    {
        auto* f = juce::Component::getCurrentlyFocusedComponent();
        if ((f == nullptr || f == this) && isShowing() && getPeer() != nullptr && getPeer()->isFocused()) pattern.grabKeyboardFocus();
    }
    if (automation.isVisible()) automation.tick();
    if (proc.followClock.load())
    {
        // the tempo it's following, when it changes by a whole BPM
        const float b = proc.clockBpm.load();
        if (std::abs (b - shownClockBpm) >= 1.0f || (b == 0) != (shownClockBpm == 0))
        {
            shownClockBpm = b;
            setStatus (b > 0 ? "MIDI CLOCK: " + juce::String (b, 1) + " BPM" : juce::String ("MIDI CLOCK: WAITING FOR A CLOCK ON THE MIDI INPUT"));
        }
    }
    if (spectrum.isVisible())
    {
        // at instrument level (its PARAMS or plug-in page) the strip shows just that instrument
        const auto v = proc.editorState.view;
        spectrum.setInstrument (v == View::Params || v == View::Synth ? proc.editorState.instrument : -1);
        // PARAMS: the strip shows the filter's curve over the instrument's sound too
        if (v == View::Params && ! params.phrasesShown())
        {
            if (! spectrum.overlay)
                spectrum.overlay = [this] (juce::Graphics& g, juce::Rectangle<float> r)
                {
                    if (proc.editorState.view != View::Params || params.phrasesShown()) return;
                    prv::ui::FilterScope::drawCurve (g, r, proc.song.instruments[(size_t) juce::jlimit (0, prv::kMaxInstruments - 1, proc.editorState.instrument)], proc.getSampleRate(),
                                                     spectrum.axisLo(), spectrum.axisHi());   // (MF-007: on the strip's own axis)
                };
        }
        else spectrum.overlay = nullptr;
        spectrum.tick();
    }
    else spectrum.setInstrument (-1);
    if (sampleEditor.isVisible()) sampleEditor.tick();
    if (browser.isVisible()) browser.tick();
    if (params.isVisible()) params.tick();
    if (synthPage.isVisible()) synthPage.tick();
    // SAMPLE: its meter, and a take finishing even while another page is showing
    if (samplePage.isVisible() || proc.recorder.state() != prv::TakeRecorder::State::Idle) samplePage.tick();
    if (midiPage.isVisible()) midiPage.tick();
    if (cvPage.isVisible()) cvPage.tick();
    if (proc.editorState.view == View::Engine && drumLab.isVisible() != drumLab.isLab()) { showEnginePages(); if (enginePage.isVisible()) enginePage.refresh(); }   // (another instrument picked, an UNDO)
    if (enginePage.isVisible()) enginePage.tick();
    if (drumLab.isVisible() || drumLab.rendering()) drumLab.tick();
    if (const int db = modulationDockBank(); (db >= 0) != bankDock.isVisible() || (db >= 0 && db != bankDock.bank())) resized();   // (MOD-V4 B: another instrument, page)
    if (bankDock.isVisible()) bankDock.tick();
    if (matrix.isVisible()) { matrix.refresh(); matrix.tick(); }
    refreshNav();
    if (radioPage.isVisible()) radioPage.tick();
    if (breakPage.isVisible()) breakPage.tick();
    if (tablePage.isVisible()) tablePage.tick();
    // (Feature Update 5) the instrument's EQ / FX key lit while its page is up (changed only when it changes)
    // (Production Workflow item 3) ... and LOAD / EDIT / PARAMS: the key that opened the page up now, else the page's own key
    {
        const auto v = proc.editorState.view;
        const bool keyed = pageKey != 0 && v == pageKeyView;
        instruments.showPageKeys (keyed ? pageKey == 1 : v == View::Browser,
                                  keyed ? pageKey == 2 : (v == View::SampleEdit || v == View::Engine),
                                  keyed ? pageKey == 3 : v == View::Params,
                                  v == View::Mixer && mixer.eqView(), v == View::Mixer && mixer.fxView());
    }
    if (livePage.isVisible()) livePage.tick();
    if (stemsPanel.isVisible()) stemsPanel.repaint();
    radioBtn.setToggleState (proc.editorState.view == View::Radio || proc.radio.state() != prv::RadioPlayer::State::Stopped, juce::dontSendNotification);
    // the PARAMS page follows the instrument: a plug-in or MIDI-out instrument shows its own page
    {
        const auto& cur = proc.song.instruments[(size_t) proc.editorState.instrument];
        const auto view = proc.editorState.view;
        const bool choosing = (view == View::MidiOut && midiPage.isBrowsing()) || (view == View::Synth && synthPage.isBrowsing());   // (NEW-081: LOAD's MIDI OUT list went away at the next tick over a synth, and VST / AU over a MIDI OUT)
        if (choosing) {}
        else if ((view == View::Params || view == View::Synth || view == View::CvOut) && cur.isMidiOut()) setView (View::MidiOut);
        else if ((view == View::Params || view == View::Synth || view == View::MidiOut) && cur.isCvOut()) setView (View::CvOut);
        else if ((view == View::Params || view == View::MidiOut || view == View::CvOut) && cur.isPlugin() && ! cur.isMidiOut() && ! cur.isCvOut()
                 && ! (view == View::Params && (cur.isBuiltin() || paramsForPlugin == proc.editorState.instrument))) setView (View::Synth);   // (unless its filter / envelopes asked for)
        else if (view == View::CvOut && ! cur.isCvOut()) setView (View::Params);
    }
    recordAutomation();
    recordPluginAutomation();
    if (arrange.isVisible()) arrange.tick();
    if (mixer.isVisible()) mixer.tick();
    if (autosave != nullptr)
    {
        autosave->tick();
        if (const auto msg = autosave->takeStatus(); msg.isNotEmpty()) setStatus (msg);   // (NEW-011)
    }
    auto& st = proc.editorState;
    const bool playing = proc.player.isPlaying();
    const int seqNow = proc.shownPosition().seqPos;   // (item 55, VDC)
    if (playing != lastPlaying || (playing && seqNow != lastSeq))
    {
        const bool stopped = lastPlaying && ! playing;
        lastPlaying = playing; lastSeq = seqNow;
        if (stopped) refreshAll();
        sequence.refresh();
        blockPanel.refresh();
    }

    const juce::String pos = "POS " + juce::String (st.seqPos).paddedLeft ('0', 3)
                           + "  BLK " + juce::String (st.block).paddedLeft ('0', 3)
                           + "  LINE " + juce::String (st.line).paddedLeft ('0', 3)
                           + "  INS " + juce::String::toHexString (st.instrument + 1).toUpperCase().paddedLeft ('0', 2);
    posLabel.setText (pos);

    // while playing, the tempo/speed boxes and the LED button show the live values
    if (playing)
    {
        tempoBox.setValue (proc.player.uiTempo.load());
        speedBox.setValue (proc.player.uiSpeed.load());
        ledBtn.setToggleState (proc.player.uiLed.load(), juce::dontSendNotification);
    }


    const bool dirty = proc.history.isDirty();
    if (dirty != lastDirty)
    {
        lastDirty = dirty;
        saveBtn.setButtonText (dirty ? "SAVE*" : "SAVE");   // unsaved changes
        repaint (getLocalBounds().removeFromTop ((int) (prv::ui::Theme::px * 14)));
    }
    if (undoBtn.isEnabled() != proc.history.canUndo()) undoBtn.setEnabled (proc.history.canUndo());
    if (redoBtn.isEnabled() != proc.history.canRedo()) redoBtn.setEnabled (proc.history.canRedo());

    if (statusTimer > 0 && --statusTimer == 0)
        statusLabel.setText (kHelpText);
}

// ---------------------------------------------------------------------------
void PaulaEditor::paint (juce::Graphics& g)
{
    using prv::ui::Theme;
    using prv::ui::PixelFont;
    if (modernUi) { paintModern (g); return; }
    Theme::paintBackground (g, getLocalBounds());
    const float px = Theme::px;
    auto r = getLocalBounds().toFloat();

    // title bar: horizontal rules with the name knocked out (drawn in black on white; on a wash, straight on it)
    auto title = r.removeFromTop (px * 14);
    if (Theme::skin.custom())
    {
        paintCustomTitle (g, title);
    }
    else paintTitle (g, title);
    if (Theme::skin.edgeGlow && pattern.isVisible() && pattern.getX() >= 3)
    {
        // POLAR: a lit cyan edge down the pattern's left, broken by small notches
        auto pr = pattern.getBounds().toFloat();
        auto edge = juce::Rectangle<float> (pr.getX() - std::min (3.0f, px), pr.getY(), std::min (3.0f, px), pr.getHeight());
        Theme::softGlow (g, edge, 1.0f, Theme::skin.accentSel, px * 1.5f, 0.8f);
        g.setColour (Theme::skin.accentSel);
        g.fillRect (edge);
        g.setColour (pc (0xff12161d));
        for (float y = edge.getY() + px * 12; y < edge.getBottom() - px * 6; y += px * 24)
            g.fillRect (edge.getX(), y, edge.getWidth(), px * 2);
    }
    if (Theme::outlined())
    {
        // (v1.01) the bars at the top and bottom set apart from the page between them
        const float y1 = (float) playSongBtn.getBottom() + px * 0.8f, y2 = (float) a500Btn.getY() - px * 0.8f;
        const float line = std::max (1.0f, Theme::snap (px * 0.5f));
        g.setColour (Theme::ink.withAlpha (0.55f));
        for (float y : { y1, y2 }) g.fillRect (0.0f, y - line, (float) getWidth(), line * 2);
    }
}

// the classic title bar: horizontal rules with the name knocked out (drawn in black on white; on a wash, straight on it)
void PaulaEditor::paintTitle (juce::Graphics& g, juce::Rectangle<float> title)
{
    using prv::ui::Theme;
    using prv::ui::PixelFont;
    const float px = Theme::px;
    if (! Theme::skin.wash)
    {
        g.setColour (Theme::panel);
        g.fillRect (title);
        Theme::bevel (g, title.reduced (1.0f), true, std::max (1.0f, px * 0.5f));
    }
    const float tpx = px * 1.5f;
    const juce::String name = "TWISTED TRACKER";   // (PF-010: was PAULA'S REVENGE)
    const float nameW = PixelFont::textWidth (name, tpx);
    auto nameArea = title.withTrimmedLeft (px * 4).withWidth (nameW + px * 2);
    if (nameArea.getRight() + px * 2 < helpBtn.getX())   // only when it fits (the window title has it anyway)
        PixelFont::drawLeft (g, name, nameArea, tpx, Theme::ink);
    else nameArea = nameArea.withWidth (0);
    auto rules = title.withLeft (nameArea.getRight() + px * 3).withRight (helpBtn.getX() - px * 4.0f).reduced (0, px * 4);
    g.setColour (Theme::ink);
    for (float y = rules.getY(); y < rules.getBottom(); y += px * 2)
        g.fillRect (rules.getX(), y, std::max (0.0f, rules.getWidth()), std::max (1.0f, px * 0.5f));
    const juce::String songName = "\"" + juce::String (proc.song.name) + "\"" + (proc.history.isDirty() ? " *" : "") + (autosaveOn() ? "" : "  AUTOSAVE OFF");   // (PF-019: said for as long as it is off)
    const float snW = PixelFont::textWidth (songName, px) + px * 4;
    if (rules.getWidth() > snW + px * 8)
    {
        auto sn = rules.withSizeKeepingCentre (snW, rules.getHeight() + px * 2);
        songNameRect = sn;
        g.setColour (Theme::panel);
        g.fillRect (sn);
        PixelFont::drawCentred (g, songName, sn, px, Theme::ink);
    }
}

// the MUTATOR / POLAR title bar: a helix mark, the name in its two-colour gradient with a soft glow, the song in a key box
void PaulaEditor::paintCustomTitle (juce::Graphics& g, juce::Rectangle<float> title)
{
    using prv::ui::Theme;
    using prv::ui::PixelFont;
    const auto& K = Theme::skin;
    const float px = Theme::px;
    const float hair = 1.0f / Theme::deviceScale;
    const bool mut = K.ledTitles;
    if (mut)
    {
        g.setColour (pc (0xff151515));
        g.fillRect (title);
        g.setColour (pc (0xff3a3a3a));
        g.fillRect (title.getX(), title.getBottom() - hair, title.getWidth(), hair);
    }
    else
    {
        g.setGradientFill (juce::ColourGradient (pc (0xff222833), 0, title.getY(), pc (0xff161a22), 0, title.getBottom(), false));
        g.fillRect (title);
        g.setColour (pc (0xff0b0e13));
        g.fillRect (title.getX(), title.getBottom() - hair, title.getWidth(), hair);
        g.setColour (pc (0xff2fc8ff).withAlpha (0.25f));
        g.fillRect (title.getX(), title.getBottom() - hair * 2, title.getWidth(), hair);
    }
    const auto colA = mut ? pc (0xff7ee08a) : pc (0xff7fe2ff);
    const auto colB = mut ? pc (0xff3fd0d8) : pc (0xff1d9be0);
    const float right = (float) helpBtn.getX() - px * 3;

    // the helix: two strands crossing, joined by rungs
    auto logo = title.withTrimmedLeft (px * 3).withWidth (px * 9).reduced (0, px * 2.5f);
    if (logo.getRight() < right)
    {
        const float sw = std::max (1.5f, px * 0.6f);
        for (int strand = 0; strand < 2; ++strand)
        {
            juce::Path p;
            for (int i = 0; i <= 24; ++i)
            {
                const float t = (float) i / 24.0f;
                const float x = logo.getCentreX() + std::sin (t * juce::MathConstants<float>::twoPi + strand * juce::MathConstants<float>::pi) * logo.getWidth() * 0.38f;
                const float y = logo.getY() + t * logo.getHeight();
                if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
            }
            g.setColour ((strand == 0 ? colA : colB).withAlpha (0.25f));
            g.strokePath (p, juce::PathStrokeType (sw * 3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour (strand == 0 ? colA : colB);
            g.strokePath (p, juce::PathStrokeType (sw, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
        g.setColour (K.text.withAlpha (0.55f));
        for (int i = 1; i < 6; ++i)
        {
            const float t = (float) i / 6.0f;
            const float w = std::abs (std::sin (t * juce::MathConstants<float>::twoPi)) * logo.getWidth() * 0.38f;
            if (w > px) g.fillRect (logo.getCentreX() - w, logo.getY() + t * logo.getHeight() - hair, w * 2, hair * 2);
        }
    }

    // the name: TWISTED GENETICS small above (MUTATOR), PAULA'S REVENGE in the gradient with a glow
    float x = logo.getRight() + px * 3;
    auto nameFont = PixelFont::face (mut ? PixelFont::Montserrat : PixelFont::BarlowCondensed, title.getHeight() * (mut ? 0.46f : 0.72f));
    if (! mut) nameFont = nameFont.withExtraKerningFactor (0.04f);
    const juce::String name = "TWISTED TRACKER";
    const float nameW = juce::GlyphArrangement::getStringWidth (nameFont, name);
    float nameRight = x;
    if (x + nameW < right)
    {
        auto nameArea = juce::Rectangle<float> (x, title.getY(), nameW + px, title.getHeight());
        if (mut)
        {
            auto small = PixelFont::face (PixelFont::Montserrat, title.getHeight() * 0.22f).withExtraKerningFactor (0.18f);
            g.setFont (small);
            g.setColour (pc (0xff9fb0c0));
            g.drawText ("TWISTED GENETICS", nameArea.withHeight (title.getHeight() * 0.42f).withTrimmedTop (title.getHeight() * 0.1f), juce::Justification::bottomLeft, false);
            nameArea = nameArea.withTrimmedTop (title.getHeight() * 0.40f).withTrimmedBottom (title.getHeight() * 0.06f);
        }
        g.setFont (nameFont);
        for (int k = 3; k >= 1; --k)   // the glow: the name again, wider and fainter
            for (auto d : { juce::Point<float> (-1, 0), { 1, 0 }, { 0, -1 }, { 0, 1 } })
            {
                g.setColour ((k & 1 ? colA : colB).withAlpha (0.07f));
                g.drawText (name, nameArea.translated (d.x * k * px * 0.5f, d.y * k * px * 0.5f), juce::Justification::centredLeft, false);
            }
        juce::ColourGradient grad (colA, nameArea.getX(), 0, colB, nameArea.getX() + nameW, 0, false);
        if (! mut) grad.addColour (0.5, pc (0xff2fc8ff));
        g.setGradientFill (grad);
        g.drawText (name, nameArea, juce::Justification::centredLeft, false);
        nameRight = x + nameW;
    }

    // the song: its name in a key box, an amber dot while it has unsaved changes
    const juce::String song = proc.song.name.empty() ? juce::String ("UNTITLED") : juce::String (proc.song.name);
    auto songFont = PixelFont::face (mut ? PixelFont::Montserrat : PixelFont::BarlowCondensed, title.getHeight() * 0.46f);
    const float dot = px * 2.0f;
    const float sw = juce::GlyphArrangement::getStringWidth (songFont, song) + px * 6 + dot * 2;
    const float room = right - nameRight - px * 6;
    if (room > sw)
    {
        auto box = juce::Rectangle<float> (nameRight + px * 6 + (room - sw) * 0.5f, title.getY(), sw, title.getHeight()).reduced (0, px * 2.5f);
        Theme::customWell (g, box, px * 1.2f);
        g.setFont (songFont);
        g.setColour (K.text);
        g.drawText (song, box.withTrimmedLeft (px * 3).withTrimmedRight (px * 3 + dot * 2), juce::Justification::centred, false);
        if (proc.history.isDirty())
        {
            auto d = juce::Rectangle<float> (dot, dot).withCentre ({ box.getRight() - px * 2.5f - dot * 0.5f, box.getCentreY() });
            Theme::softGlow (g, d, dot * 0.5f, K.amber, px * 1.5f, 1.0f);
            g.setColour (K.amber);
            g.fillEllipse (d);
        }
    }
}

void PaulaEditor::setMixerModulation (bool on)
{
    // (M-5, spec s8; PW.6) the mixer's MODULATION: the strips with one channel's bank in the dock under them, only while it is open - touch a
    // strip and the dock is that channel's. CLOSE: the whole mixer, its faders' full travel
    mixerModOpen = on;
    if (on) { setView (View::Mixer); mixer.showStrips(); mixerModOpen = true; }
    resized();
    refreshAll();
    setStatus (on ? prv::ui::bankName (proc.song, prv::kChanBank0 + mixerChannel) + ": ITS OWN LFO 1-8 / DRAW 1-4 / ENV 1-8 - DRAG A TAB ONTO A CONTROL, OR RIGHT-CLICK THE CONTROL; TOUCH ANOTHER STRIP FOR ITS BANK"
                  : juce::String ("MIXER MODULATION CLOSED - THE MIXER AS IT WAS"));
}

void PaulaEditor::followChannel (int bank)
{
    if (! prv::ui::isChannelBank (bank)) return;
    mixerChannel = bank - prv::kChanBank0;
    if (bankDock.isVisible() && prv::ui::isChannelBank (bankDock.bank()) && bankDock.bank() != bank) { bankDock.setBank (bank); bankDock.repaint(); }
}

void PaulaEditor::openMatrix (int bank)
{
    if (! modernUi || ! polarR2) { setView (View::Mixer); mixer.showMods(); mixer.refresh(); resized(); return; }   // (POLAR's; the other skins keep MODULATION)
    setView (View::Matrix);
    if (bank >= 0) matrix.showBank (bank);
    setStatus ("PROJECT MODULATION: EVERY ROUTE IN THE SONG - CHANGE IT HERE, OR OPEN THE PAGE IT IS ON");
}

// a destination's OPEN: the page its control is on, its source picked in the dock there
void PaulaEditor::openRoute (int bank, int source, int route)
{
    prv::ModRoute r;
    if (bank == prv::ui::ModMatrix::kPool)
    {
        if (source < 0 || source >= prv::kMods || route < 0 || route >= prv::kModRoutes) return;
        r = proc.song.mixer.mods.mod[source].route[route];
        if (! r.valid()) { setView (View::Mixer); mixer.showMods (source); resized(); return; }
    }
    else
    {
        const auto* b = prv::ui::bankOf (proc.song, bank);
        if (b == nullptr || source < 0 || source >= prv::kBankSources || route < 0 || route >= prv::kModRoutes) return;
        r = b->src[source].route[route];
        if (! r.valid()) return;
    }
    const int t = r.target, owner = prv::ui::bankFor (t);
    auto& st = proc.editorState;
    if (owner >= 0 && owner < prv::kMixInstruments)
    {
        st.instrument = owner;
        const auto& in = proc.song.instruments[(size_t) owner];
        if (t < prv::kTotalSlots) { fxReturn = st.view == View::Mixer ? View::Params : st.view; setView (View::Mixer); mixer.openInstrumentFx (owner, prv::insertOfSlot (t)); }
        else if (t == prv::kAutoInstrumentBase + owner) setView (in.isBuiltin() ? View::Engine : View::Synth);
        else if (prv::isInstEqTarget (t)) { fxReturn = st.view == View::Mixer ? View::Params : st.view; setView (View::Mixer); mixer.openInstrumentEq (owner); }
        else if (prv::isInstStripTarget (t) && r.param >= prv::kShapeCutoff && r.param <= prv::kShapeVolR) setView (View::Params);   // (R01: its filter and envelopes)
        else setView (in.isPlugin() && ! in.isBuiltin() ? View::Synth : View::Params);   // (its VOLUME / OUT / PAN)
        if (in.isPlugin() && ! in.isBuiltin() && st.view == View::Params) paramsForPlugin = owner;
    }
    else if (prv::ui::isMixerBank (owner))
    {
        if (t < prv::kTotalSlots) { setView (View::Mixer); mixer.openEffect (t); }
        else if (prv::isEqTarget (t)) { setView (View::Mixer); mixer.openChannel (t - prv::kModEqBase); }
        else
        {
            const int ch = owner - prv::kChanBank0;
            followChannel (owner);
            setMixerModulation (true);
            if (ch >= prv::kChanBankGroup && ch < prv::kChanBankReturn) mixer.showGroupsView (true);
            else if (ch < prv::kChanBankGroup && mixer.stripView() < 2) mixer.setStripView (ch / 8);
        }
    }
    else if (bank != prv::ui::ModMatrix::kPool && prv::ui::openBankHook() && ! prv::ui::isMixerBank (bank)) prv::ui::openBankHook() (bank);
    else { setView (View::Mixer); mixer.showMods (bank == prv::ui::ModMatrix::kPool ? source : -1); }
    resized();
    if (bankDock.isVisible() && bankDock.bank() == bank) bankDock.selectSource (source);
    refreshAll();
}

juce::String PaulaEditor::navInstrumentText (int i) const
{
    return juce::String::toHexString (i + 1).toUpperCase().paddedLeft ('0', 2) + "  " + juce::String (proc.song.instruments[(size_t) i].name).toUpperCase();
}

void PaulaEditor::pickNavInstrument (int i)
{
    auto& st = proc.editorState;
    st.instrument = juce::jlimit (0, prv::kMaxInstruments - 1, i);
    const auto& in = proc.song.instruments[(size_t) st.instrument];
    // the page stays; one that isn't this instrument's (a synth's EDIT for a sample) becomes its own
    if (st.view == View::Mixer && mixer.insetInWindow()) mixer.followInstrument (st.instrument);
    else if (st.view == View::Engine && ! in.isBuiltin()) setView (in.isPlugin() ? View::Synth : View::Params);
    else if (st.view == View::Synth && (in.isBuiltin() || ! in.isPlugin())) setView (in.isBuiltin() ? View::Engine : View::Params);
    refreshAll();
}

void PaulaEditor::goNav (int where)
{
    using N = prv::ui::PolarNav;
    auto& st = proc.editorState;
    const int i = st.instrument;
    auto fromHere = [&] { return st.view == View::Mixer ? (fxReturn == View::Mixer ? View::Params : fxReturn) : st.view; };
    // the insert last shown there if it still holds an effect, else the first that does, else the first
    auto insertIn = [&] (int kind, prv::SlotOwner o, int index)
    {
        int k = navInsert[kind];
        if (proc.song.mixer.slot (prv::slotNumber (o, index, k)).type == prv::FxType::None)
        {
            k = 0;
            for (int n = 0; n < prv::kChannelInserts; ++n) if (proc.song.mixer.slot (prv::slotNumber (o, index, n)).type != prv::FxType::None) { k = n; break; }
        }
        setView (View::Mixer);
        mixer.openEffect (prv::slotNumber (o, index, k));
    };
    switch (where)
    {
        case N::Params:   paramsForPlugin = i; if (params.phrasesShown()) params.showPhrases (false); setView (View::Params); break;
        case N::Builtin:  if (proc.song.instruments[(size_t) i].isBuiltin()) setView (View::Engine); else { fxReturn = fromHere(); instruments.openSampleEditor(); } break;   // (PW.7: EDIT - a sample opens the sample editor)
        case N::Hosted:   setView (View::Synth); break;
        case N::InstrFx:  fxReturn = fromHere(); setView (View::Mixer); mixer.openInstrumentFx (i); break;
        case N::Groups:   setView (View::Mixer); mixer.showStrips(); mixer.showGroupsView (true); break;
        case N::TrackFx:  insertIn (0, prv::SlotOwner::Track, juce::jlimit (0, std::max (0, proc.song.numTracks - 1), st.track)); break;
        case N::GroupFx:  insertIn (1, prv::SlotOwner::Group, navGroup); break;
        case N::SendAFx:  insertIn (2, prv::SlotOwner::Return, 0); break;
        case N::SendBFx:  insertIn (2, prv::SlotOwner::Return, 1); break;
        case N::MasterFx: insertIn (3, prv::SlotOwner::Master, 0); break;
        default: return;
    }
    resized();
    refreshAll();
}

void PaulaEditor::refreshNav()
{
    if (! nav.isVisible()) return;
    using N = prv::ui::PolarNav;
    const auto& st = proc.editorState;
    const auto& in = proc.song.instruments[(size_t) st.instrument];
    int where = -1;
    const bool phrases = st.view == View::Params && params.phrasesShown();
    phrasesNavBtn.setToggleState (phrases, juce::dontSendNotification);
    if (phrases) where = -1;   // (PHRASES is lit instead)
    else if (st.view == View::Params) where = N::Params;
    else if (st.view == View::Engine || st.view == View::SampleEdit) where = N::Builtin;
    else if (st.view == View::Synth) where = N::Hosted;
    else if (st.view == View::Mixer)
    {
        if (mixer.page() == prv::ui::MixerPage::Page::Effect)
        {
            const auto p = prv::slotPlace (mixer.effectSlot());
            switch (p.owner)
            {
                case prv::SlotOwner::Instrument: where = N::InstrFx; break;
                case prv::SlotOwner::Track:  where = N::TrackFx; navInsert[0] = p.k; break;
                case prv::SlotOwner::Group:  where = N::GroupFx; navInsert[1] = p.k; navGroup = p.index; break;
                case prv::SlotOwner::Return: where = p.index == 0 ? N::SendAFx : N::SendBFx; navInsert[2] = p.k; break;
                case prv::SlotOwner::Master: where = N::MasterFx; navInsert[3] = p.k; break;
                default: break;
            }
        }
        else if (mixer.stripsShown() && mixer.groupsViewShown()) where = N::Groups;
    }
    std::array<juce::String, N::Count> why;
    const juce::String out = in.isMidiOut() ? "THIS INSTRUMENT PLAYS MIDI OUT" : in.isCvOut() ? "THIS INSTRUMENT PLAYS CV OUT" : "";
    why[N::Params] = out;
    if (phrasesNavBtn.isEnabled() != out.isEmpty()) phrasesNavBtn.setEnabled (out.isEmpty());
    if (const auto tip = out.isNotEmpty() ? out : "PHRASES: " + (in.hasPhrase() ? juce::String ((int) in.phrases.size()) + " OF THIS INSTRUMENT'S" : juce::String ("NONE YET ON THIS INSTRUMENT")); phrasesNavBtn.getTooltip() != tip) phrasesNavBtn.setTooltip (tip);
    why[N::Builtin] = out.isNotEmpty() ? out : in.isPlugin() && ! in.isBuiltin() ? "THIS INSTRUMENT IS AN AU / VST: ITS OWN EDIT" : "";
    if (in.isBuiltin() || ! in.isPlugin()) why[N::Hosted] = out.isNotEmpty() ? out : in.isBuiltin() ? "THIS INSTRUMENT IS A BUILT-IN SYNTH" : "THIS INSTRUMENT PLAYS SAMPLES, NOT A PLUG-IN";
    nav.show (where, why, navInstrumentText (st.instrument));
}

void PaulaEditor::setModDock (bool on)
{
    modDockWanted = on;
    prv::prefs().setValue ("modDock", on);
    prv::prefs().saveIfNeeded();
    resized();
    setStatus (on ? (modulationDockBank() >= 0 ? juce::String ("THE MODULATION DOCK: THIS INSTRUMENT'S LFO 1-8 / DRAW 1-4 / ENV 1-8 (THE PANELS COME BACK WHEN YOU LEAVE THE PAGE)")
                                               : juce::String ("THE MODULATION DOCK SHOWS ON AN INSTRUMENT'S EDIT AND EQ / FX PAGES (POLAR)"))
                  : juce::String ("THE MODULATION DOCK IS HIDDEN"));
}

int PaulaEditor::modulationDockBank() const
{
    if (! polarR2 || ! modernUi) return -1;   // (POLAR only: the other skins keep what they have)
    const bool v4 = prv::ui::modV4Default();  // (M-5, owner 24 Dec 2026: the V4 interface is POLAR's default)
    if (! v4 && ! modDockWanted) return -1;   // (the earlier layout: opened by the user)
    const auto& st = proc.editorState;
    if (st.view == View::Mixer && (mixer.pickingEffect || mixer.fxPresetsShowing() || (v4 && mixer.isBrowsingPlugins()))) return -1;   // (PW.7: LOAD EFFECT has the whole page)
    if (st.view == View::Mixer && ! mixer.insetInWindow())   // (MIXER MODULATION: the mixer's bank - V4: its own page, under the strips alone)
    {
        // (PW.6) every channel has its own bank: under the strips while MODULATION is open, and always on an insert's page
        if (mixer.page() == prv::ui::MixerPage::Page::Effect) return mixer.songModulatorSectionOpen() ? -1 : prv::ui::bankFor (mixer.effectSlot());
        if (mixer.page() == prv::ui::MixerPage::Page::Channel && mixer.eqDockTarget() >= 0) return prv::ui::bankFor (mixer.eqDockTarget());   // (PW.7: the approved EQ page has its channel's)
        return (mixerModOpen || ! v4) && mixer.stripsShown() ? prv::kChanBank0 + mixerChannel : -1;
    }
    const int i = st.instrument;
    if (i < 0 || i >= prv::kMixInstruments) return -1;
    const auto& in = proc.song.instruments[(size_t) i];
    if (st.view == View::Engine && in.isDrumLab() && ! drumLab.modulationOpen) return -1;   // (item 34: its steps have the page; the dock is under it when MODULATION is pressed)
    if (st.view == View::Engine && prv::isBuiltinKey (in.pluginKey)) return i;
    if (st.view == View::SampleEdit && ! in.isPlugin()) return i;   // (PW.7, the approved sample page: the instrument's modulation under it too)
    if (st.view == View::Params && params.phrasesShown()) return -1;   // (PW.13: a phrase is written there, in the room the dock had)
    if (v4 && ! in.isMidiOut() && ! in.isCvOut() && (st.view == View::Params || (st.view == View::Synth && in.isPlugin() && ! in.isBuiltin()))) return i;   // (PW.6: the same bank on every page of the instrument)
    // (the instrument's FX page and its inserts' pages; the EQ-only page keeps the panels beside it - the approved plan names EDIT and FX;
    //  its bands are still mapped from their right-click)
    // (and the TB6 section opened from SONG MODULATORS takes the dock's place while it is open: one modulation editor on the page)
    if (st.view == View::Mixer && mixer.insetInWindow() && mixer.channelInstrument() >= 0 && ! (v4 && mixer.songModulatorSectionOpen())) return mixer.channelInstrument();
    return -1;
}

void PaulaEditor::resized()
{
    if (bouncePanel.isVisible()) bouncePanel.setBounds (getLocalBounds());   // (CP16 review s8: the BOUNCE dialog covers the window)
    if (rangePanel.isVisible()) rangePanel.setBounds (getLocalBounds());
    autoInstBtn.setVisible (false);   // (POLAR's command row shows it again; every other skin leaves it hidden)
    homeBtn.setVisible (false);       // (item 53: POLAR's transport row shows it again)
    modBtn.setVisible (false); nav.setVisible (false);   // (PW.6: POLAR's)
    mr.clock = {};                    // (item 56: POLAR's title bar sets it again)
    // (UI-4, MUTATOR / POLAR) a built-in synth's page is laid out beside the side panels; if even its smallest knobs don't fit
    // there (MORPH's and GRAIN's pages at 1440 x 940), it takes the window's width instead, as the mixer does - every control
    // stays reachable. Decided afresh on every layout (a bigger window brings the panels back); the retro skins never do this.
    if (! inEngineWideCheck)
    {
        inEngineWideCheck = true;
        engineWide = false;
        resized();
        if (modernUi && proc.editorState.view == View::Engine && ! enginePage.fitsPage())
        {
            engineWide = true;
            resized();
        }
        inEngineWideCheck = false;
        return;
    }
    using prv::ui::Theme;
    auto& st = proc.editorState;
    const float base = std::min ((float) getHeight() / 300.0f, (float) getWidth() / 480.0f);
    // (text and lines snap to whole screen pixels: crisp at any size)
    {
        float scale = 1.0f;
        if (auto* d = juce::Desktop::getInstance().getDisplays().getDisplayForRect (getScreenBounds())) scale = (float) d->scale;
        scale = std::max (1.0f, std::round (scale));
        Theme::deviceScale = scale;
        prv::ui::PixelFont::snapScale = scale;
    }
    Theme::px = juce::jlimit (1.5f, 5.0f, std::floor (base * 2.0f) / 2.0f + st.uiZoom * 0.5f);
    crtOverlay.setBounds (getLocalBounds());
    crtOverlay.setVisible (Theme::crt);
    crtOverlay.toFront (false);
    const float px = Theme::px;
    const int rowH = (int) (px * 11);
    int gap = (int) std::max (2.0f, px * 1.5f);
    auto charsW = [px] (int chars) { return (int) (px * 6 * chars + px * 4); };

    auto r = getLocalBounds();
    modernUi = Theme::skin.custom();
    juce::Rectangle<int> main;
    if (modernUi)
    {
        // (UI-2) MUTATOR / POLAR: the approved layout (EditorModern.cpp); the main area below is shared
        layoutModernChrome (main);
        gap = (int) std::round (prv::ui::modern::live().s (polarR2 ? 7.0f : 12.0f));
    }
    else
    {
    // (the modern layout's own keys away; what it may have put into MORE back)
    leavePolarR2();
    for (auto* c : std::initializer_list<juce::Component*> { &menuBtn, &saveModBtn, &renderWavBtn, &exportSamplesBtn, &fileMoreBtn, &viewMoreBtn, &trkBox, &sepSlider, &volSlider, &audioBtn })
        c->setVisible (false);
    for (auto* b : { &newBtn, &loadBtn, &saveBtn, &saveAsBtn, &undoBtn, &redoBtn, &fullVelBtn, &noteOffsBtn, &captureBtn, &followBtn, &viewBtn, &panelsBtn,
                     &skinBtn, &specBtn, &fx2Btn, &autoBtn, &recAutoBtn, &grooveBtn, &radioBtn, &liveBtn,
                     &a500Btn, &a1200Btn, &a4000Btn, &cleanBtn, &s950Btn, &s1000Btn, &steppedBtn, &eightBitBtn, &crunchBtn, &ledBtn })   // (PG-020: AUDIO's list under MUTATOR / POLAR)
        b->setVisible (true);
    volBox.setVisible (true);
    mr.patternPlate = {};
    if (modernBack.isValid()) { setModernKeysBuffered (false); modernBack = {}; modernBackKey.clear(); }

    // title bar buttons (right side)
    auto title = r.removeFromTop ((int) (px * 14)).reduced (gap, (int) (px * 1.5f));
    // the wide gaps between the groups close up when the window is narrow, so every label stays full size
    const int buttonsW = 2 * (charsW (2) + gap) + charsW (7) + charsW (9) + charsW (8) + 2 * charsW (4) + charsW (7)
                       + charsW (5) + charsW (4) + charsW (3) + charsW (4) + gap * 7;
    const int wide = buttonsW + gap * 3 * 4 <= title.getWidth() ? gap * 3 : gap;
    // PICTURES: the spare room left of the buttons buys icons, most useful first (labels never shrink for them)
    std::map<prv::ui::PixButton*, int> plus;
    {
        int spare = title.getWidth() - buttonsW - wide * 4 - charsW (4);   // (keep some of the title's rules)
        const int iconW = (int) std::ceil (px * 9);
        for (auto* b : { &helpBtn, &loadBtn, &saveBtn, &newBtn, &undoBtn, &redoBtn, &saveAsBtn })
            if (spare >= iconW) { plus[b] = iconW; spare -= iconW; }
    }
    auto withIcon = [&plus] (prv::ui::PixButton& b, int w) { auto it = plus.find (&b); return w + (it != plus.end() ? it->second : 0); };
    zoomIn.setBounds (title.removeFromRight (charsW (2) + gap)); title.removeFromRight (gap);
    zoomOut.setBounds (title.removeFromRight (charsW (2) + gap)); title.removeFromRight (wide);
    captureBtn.setBounds (title.removeFromRight (charsW (7))); title.removeFromRight (gap);
    noteOffsBtn.setBounds (title.removeFromRight (charsW (9))); title.removeFromRight (gap);
    fullVelBtn.setBounds (title.removeFromRight (charsW (8))); title.removeFromRight (wide);
    redoBtn.setBounds (title.removeFromRight (withIcon (redoBtn, charsW (4)))); title.removeFromRight (gap);
    undoBtn.setBounds (title.removeFromRight (withIcon (undoBtn, charsW (4)))); title.removeFromRight (wide);
    saveAsBtn.setBounds (title.removeFromRight (withIcon (saveAsBtn, charsW (7)))); title.removeFromRight (gap);
    saveBtn.setBounds (title.removeFromRight (withIcon (saveBtn, charsW (5)))); title.removeFromRight (gap);
    loadBtn.setBounds (title.removeFromRight (withIcon (loadBtn, charsW (4)))); title.removeFromRight (gap);
    newBtn.setBounds (title.removeFromRight (withIcon (newBtn, charsW (3)))); title.removeFromRight (wide);
    helpBtn.setBounds (title.removeFromRight (withIcon (helpBtn, charsW (4))));

    r.removeFromTop (gap);

    // transport row
    // (FOLLOW and MIXER after STEP; the wider gaps close up when the window is narrow, labels stay full size)
    auto tr = r.removeFromTop (rowH).reduced (std::max (1, gap / 2), 0);
    auto tW = [px] (int chars) { return (int) std::ceil (px * 6 * chars - px + 7.0f); };   // (the text at full size, a little room)
    const int fixedW = tW (6) + tW (7) + tW (6) + tW (6) + tW (4) + tW (6) + tW (5)
                     + tempoBox.preferredWidth (px) + speedBox.preferredWidth (px) + octBox.preferredWidth (px) + stepBox.preferredWidth (px);
    const int tg = std::max (2, (int) px);   // between the buttons
    const int spare = tr.getWidth() - fixedW - tg * 6;
    const int bigGap = juce::jlimit (tg, gap * 3, spare / 5);
    playSongBtn.setBounds (tr.removeFromLeft (tW (6))); tr.removeFromLeft (tg);
    playBlockBtn.setBounds (tr.removeFromLeft (tW (7))); tr.removeFromLeft (tg);
    stopBtn.setBounds (tr.removeFromLeft (tW (6))); tr.removeFromLeft (tg);
    editBtn.setBounds (tr.removeFromLeft (tW (6))); tr.removeFromLeft (tg);
    loopBtn.setBounds (tr.removeFromLeft (tW (4))); tr.removeFromLeft (bigGap);
    tempoBox.setBounds (tr.removeFromLeft (tempoBox.preferredWidth (px))); tr.removeFromLeft (bigGap);
    speedBox.setBounds (tr.removeFromLeft (speedBox.preferredWidth (px))); tr.removeFromLeft (bigGap);
    octBox.setBounds (tr.removeFromLeft (octBox.preferredWidth (px))); tr.removeFromLeft (bigGap);
    stepBox.setBounds (tr.removeFromLeft (stepBox.preferredWidth (px))); tr.removeFromLeft (bigGap);
    followBtn.setBounds (tr.removeFromLeft (tW (6))); tr.removeFromLeft (tg);
    mixerBtn.setBounds (tr.removeFromLeft (tW (5)));
    posLabel.setVisible (false);

    r.removeFromTop (gap);

    // bottom strips
    auto status = r.removeFromBottom (rowH).reduced (gap, 0);
    r.removeFromBottom (gap);
    auto paula = r.removeFromBottom (rowH).reduced (gap, 0);    // models, options, meter
    r.removeFromBottom (gap);

    viewBtn.setBounds (status.removeFromLeft (charsW (8))); status.removeFromLeft (gap);
    panelsBtn.setBounds (status.removeFromLeft (charsW (6))); status.removeFromLeft (gap);
    skinBtn.setBounds (status.removeFromLeft (charsW (8))); status.removeFromLeft (gap);
    specBtn.setBounds (status.removeFromLeft (charsW (8))); status.removeFromLeft (gap);
    fx2Btn.setBounds (status.removeFromLeft (charsW (3))); status.removeFromLeft (gap);
    recAutoBtn.setBounds (status.removeFromLeft (charsW (8))); status.removeFromLeft (gap);
    grooveBtn.setBounds (status.removeFromLeft (charsW (6))); status.removeFromLeft (gap);
    radioBtn.setBounds (status.removeFromLeft (charsW (5))); status.removeFromLeft (gap);
    autoBtn.setBounds (status.removeFromLeft (charsW (10))); status.removeFromLeft (gap);
    liveBtn.setBounds (status.removeFromLeft (charsW (4))); status.removeFromLeft (gap);
    status.removeFromLeft (gap * 2);
    ledLabel.setVisible (false);
    statusLabel.setBounds (status);

    a500Btn.setBounds (paula.removeFromLeft (charsW (5))); paula.removeFromLeft (gap);
    a1200Btn.setBounds (paula.removeFromLeft (charsW (5))); paula.removeFromLeft (gap);
    a4000Btn.setBounds (paula.removeFromLeft (charsW (5))); paula.removeFromLeft (gap);
    cleanBtn.setBounds (paula.removeFromLeft (charsW (5))); paula.removeFromLeft (gap);
    s950Btn.setBounds (paula.removeFromLeft (charsW (4))); paula.removeFromLeft (gap);
    s1000Btn.setBounds (paula.removeFromLeft (charsW (5))); paula.removeFromLeft (gap * 3);
    steppedBtn.setBounds (paula.removeFromLeft (charsW (7))); paula.removeFromLeft (gap);
    eightBitBtn.setBounds (paula.removeFromLeft (charsW (5))); paula.removeFromLeft (gap);
    crunchBtn.setBounds (paula.removeFromLeft (charsW (8))); paula.removeFromLeft (gap);
    ledBtn.setBounds (paula.removeFromLeft (charsW (4))); paula.removeFromLeft (gap * 3);
    // the master VOL beside the L / R meter (SEP: right-click a machine button)
    {
        auto meterArea = paula.withTrimmedLeft (std::max (0, paula.getWidth() - charsW (34)));
        volBox.setBounds (meterArea.removeFromLeft (std::min (volBox.preferredWidth (px), meterArea.getWidth() - charsW (6)))); meterArea.removeFromLeft (gap * 2);
        outMeter.setBounds (meterArea);
    }

    // main area
    main = r.reduced (gap, 0);
    }
    // the mixer uses the whole width
    // the mixer and HELP use the whole width
    // (PG-021, POLAR) an instrument's own EQ / FX page goes in the page area beside the panels, as PARAMS does (below)
    mixer.setIntegratedInstrumentPages (polarR2);
    synthPage.setEmbeddedEditor (polarR2);   // (TB4 owner feedback, PG-025: POLAR - a plug-in instrument's editor in its page)
    const bool mixerInset = st.view == View::Mixer && mixer.insetInWindow();
    // (MOD-V4 B) MIXER MODULATION: the mixer bank's dock under the mixer (the mixer's whole view; an instrument's page has its own bank)
    const int dockBank = modulationDockBank();
    const bool mixerDock = prv::ui::isMixerBank (dockBank);
    auto dockH = [&]
    {
        using DS = prv::ui::BankDock::Size;
        const int h = bankDock.preferredHeight();
        return bankDock.size() == DS::Folded ? h : std::min (h, (int) (main.getHeight() * (bankDock.size() == DS::Focus ? 0.56f : 0.50f)));
    };

    prv::ui::modern::polar::dialMax() = dockBank >= 0 && bankDock.size() == prv::ui::BankDock::Size::Focus ? (getWidth() >= 1800 ? 76.0f : 66.0f) : getWidth() >= 1800 ? 100.0f : 84.0f;
    bankDock.closable = mixerDock && mixer.stripsShown();
    if (mixerDock)
    {
        bankDock.setBank (dockBank);
        bankDock.setBounds (main.removeFromBottom (dockH()));
        main.removeFromBottom (gap);
    }
    if (st.view == View::Mixer && ! mixerInset) mixer.setBounds (main);
    help.setBounds (main);
    chords.setBounds (main);
    cvSources.setBounds (main);
    radioPage.setBounds (main);
    breakPage.setBounds (main);
    tablePage.setBounds (main);
    livePage.setBounds (main);
    matrix.setBounds (main);
    projects.page.setBounds (main);
    if (projects.sheet.isVisible()) projects.sheet.setBounds (getLocalBounds());
    if (loadPanel.isVisible()) loadPanel.setBounds (getLocalBounds());
    visualsPage.setBounds (getLocalBounds());   // (VISUALS: the whole window)
    const bool wideView = (st.view == View::Mixer && ! mixerInset) || st.view == View::Storage || st.view == View::Matrix || st.view == View::Help || st.view == View::Chords || st.view == View::CvSources || st.view == View::Radio || st.view == View::Break || st.view == View::Live || st.view == View::Table
                       || (engineWide && st.view == View::Engine)    // (UI-4: a synth page that doesn't fit beside the panels)
                       || (polarR2 && st.view != View::Pattern && ! mixerInset)      // (PW.7: the approved POLAR - the panels belong to HOME; every page has the window)
                       || (st.view == View::Pattern && pattern.fullTracksShown());   // (POLAR: the sequencer's FULL - all tracks at the window's width)   // (POLAR proof of concept: ALL 16 has the window's width, as the mixer's ALL 16)
    // (MOD-V4 B, M-1: a page with the dock is focused - the panels give it their room)
    // (PW.6: nor beside the TB6 section opened from SONG MODULATORS - it takes the dock's place, and needs its width)
    const bool sectionPage = prv::ui::modV4Default() && polarR2 && st.view == View::Mixer && mixer.insetInWindow() && mixer.songModulatorSectionOpen();
    const bool panels = showPanels && ! wideView && ! (st.view == View::Mixer && polarR2 && (mixer.pickingEffect || mixer.fxPresetsShowing() || mixer.isBrowsingPlugins())) && dockBank < 0 && ! sectionPage;
    // SMARTER LAYOUT: a folded panel is just its title bar; the open ones share the room
    const int fold = st.sidebarFold;
    sequence.wholeBtn.setToggleState ((fold & 7) == 6, juce::dontSendNotification);
    sequence.setVisible (panels && (fold & 1) == 0);
    blockPanel.setVisible (panels && (fold & 2) == 0);
    instruments.setVisible (panels && (fold & 4) == 0);
    seqFold.setVisible (panels && (fold & 1) != 0);
    blockFold.setVisible (panels && (fold & 2) != 0);
    instFold.setVisible (panels && (fold & 4) != 0);
    // PADS (the pattern page): four by four beside the pattern when there's no sidebar, otherwise two rows
    // of eight under it in the spectrum's place - either way the pattern keeps its width and its text size
    const bool padsShown = st.showPads && st.view == View::Pattern;
    pads.setVisible (padsShown);
    padsBeside = padsShown && ! panels;
    if (panels && modernUi) layoutModernPanels (main, fold);
    if (panels && ! modernUi)
    {
        auto left = main.removeFromLeft (std::min (charsW (32), main.getWidth() / 2));
        main.removeFromLeft (gap * 2);
        const int foldH = (int) (prv::ui::PixelFont::textHeight (px) + px * 3);
        const int blockH = (int) (px * 14) + rowH * 3 + gap * 3;
        const bool seqOpen = (fold & 1) == 0, blockOpen = (fold & 2) == 0, instOpen = (fold & 4) == 0;
        // what's left for the two lists once the block panel and the folded titles have theirs
        int room = left.getHeight() - gap * 2 - (blockOpen ? blockH : foldH) - (seqOpen ? 0 : foldH) - (instOpen ? 0 : foldH);
        // (a fourth row of sequence buttons: LOOP SELECTION / LOOP SECTION, taken from the instrument list)
        const int seqH = ! seqOpen ? foldH
                       : ! instOpen ? room
                       : std::max (rowH * 9, (int) ((left.getHeight() - rowH - gap) * 0.40f) + rowH + gap);
        (seqOpen ? (juce::Component&) sequence : (juce::Component&) seqFold).setBounds (left.removeFromTop (seqH));
        left.removeFromTop (gap);
        (blockOpen ? (juce::Component&) blockPanel : (juce::Component&) blockFold).setBounds (left.removeFromTop (blockOpen ? blockH : foldH));
        left.removeFromTop (gap);
        if (instOpen) instruments.setBounds (left);
        else instFold.setBounds (left.removeFromTop (foldH));
        juce::ignoreUnused (room);
    }
    if (panels)
    {
        // SHOW ALL: when the song is longer than the sidebar shows, the sequence spreads across the main area
        // too, in columns (the pattern is back when SHOW ALL is off)
        sequence.layoutList();
        if (sequence.wholeBtn.getToggleState() && sequence.visibleListRows() < (int) proc.song.sequence.size())
        {
            // (the whole of the side and the main area: the folded titles wait under it until SHOW ALL is off)
            sequence.setBounds (sequence.getBounds().withRight (main.getRight()).withBottom (std::max (main.getBottom(), sequence.getBottom())));
            blockFold.setVisible (false);
            instFold.setVisible (false);
            pads.setVisible (false);
            sequence.layoutList();
            sequence.toFront (false);
            crtOverlay.toFront (false);
            seqSpread = true;
        }
        else seqSpread = false;
    }
    if (modernUi && st.view == View::Pattern && ! seqSpread)
    {
        // (UI-2) the pattern's plate: the pattern, the spectrum (or AUTOMATION, PADS) inside it
        if (polarR2)
        {
            mr.patternPlate = main.toFloat();
            main = main.reduced (1);
            mr.patternFoot = main.removeFromBottom ((int) std::round (prv::ui::modern::live().s (27))).toFloat();
        }
        else
        {
        mr.patternPlate = main.toFloat().reduced (prv::ui::modern::live().s (2));
        main = main.reduced ((int) std::round (prv::ui::modern::live().s (10)));
        }
    }
    else if (modernUi) mr.patternPlate = {};
    if (padsShown && ! padsBeside)
    {
        pads.setBounds (main.removeFromBottom (std::min (pads.preferredHeightFor (main.getWidth()), (int) (main.getHeight() * 0.3f))));
        main.removeFromBottom (gap);
    }
    // AUTOMATION under the pattern takes the spectrum's place (and as much room as it's dragged to)
    const bool autoShown = st.showAutomation && st.view == View::Pattern;
    automation.setVisible (autoShown);
    // (UI-4) under MUTATOR / POLAR a built-in synth's page takes the spectrum strip's room too: 13 synth panels need the height
    // (PG-021) an instrument's EQ / FX page beside the panels has its own analyser (the EQ's SPECTRUM, the insert's INSTRUMENT ONLY)
    spectrum.setVisible (st.showSpectrum && ! wideView && ! autoShown && ! (padsShown && ! padsBeside) && ! (modernUi && st.view == View::Engine) && ! mixerInset && dockBank < 0);
    if (autoShown)
    {
        const int h = juce::jlimit ((int) (px * 60), std::max ((int) (px * 60), main.getHeight() - (int) (px * 80)), st.autoHeight > 0 ? st.autoHeight : (int) (main.getHeight() * 0.42f));
        automation.setBounds (main.removeFromBottom (h));
        main.removeFromBottom (gap);
    }
    else if (spectrum.isVisible())
    {
        spectrum.setBounds (main.removeFromBottom (modernUi ? (int) std::round (prv::ui::modern::live().s (96)) : (int) (px * 22)));
        main.removeFromBottom (gap);
    }
    // THE ARRANGER over the pattern, the PADS beside it (the pattern page only)
    const bool laneShown = st.showLane && st.view == View::Pattern;
    lane.setVisible (laneShown);
    if (padsBeside)
    {
        // (no sidebar: four by four beside the pattern)
        pads.setBounds (main.removeFromRight (std::min (charsW (24), main.getWidth() / 3)));
        main.removeFromRight (gap);
    }
    if (laneShown)
    {
        lane.setBounds (main.removeFromTop (std::min (lane.preferredHeight(), (int) (main.getHeight() * (polarR2 ? 0.45f : 0.35f)))));
        if (! polarR2) main.removeFromTop (gap);
    }
    if (polarR2 && st.view == View::Pattern && ! seqSpread) layoutPatternBar (main.removeFromTop ((int) std::round (prv::ui::modern::live().s (42))));
    // (Beta 3.1) the track banks, when the song has more tracks than a page
    if (notes.isOpen()) if (auto* page = pageComponent()) notes.setBounds (notesArea (*page));
    if (timing.isOpen()) if (auto* page = pageComponent()) timing.setBounds (page->getBounds());   // (D16 DIAGNOSTIC)
    if (groups.isOpen()) if (auto* page = pageComponent()) groups.setBounds (page->getBounds());   // (mixer stage 5)
    if (! polarR2)   // (POLAR revision 2: the banks are keys in the transport row - no row here)
    {
        bankBar.setVisible (st.view == View::Pattern && bankBar.wanted());
        if (bankBar.isVisible()) bankBar.setBounds (main.removeFromTop (bankBar.preferredHeight()));
    }
    pattern.setBounds (main);
    // (PF-004, checkpoint 3 response) VIEW FULL: when the whole block doesn't fit the rows at a size that can be read, the
    // pattern takes the spectrum's room too (the spectrum comes back with any other view, or a taller window)
    if (st.view == View::Pattern && st.blockView == 1 && spectrum.isVisible() && ! pattern.pagedView())
    {
        const auto all = main.getUnion (spectrum.getBounds());
        spectrum.setVisible (false);
        pattern.setBounds (all);
    }
    // (MOD-V4 B) the modulation dock: the instrument's LFO 1-5 / ENV 1-4 along the bottom of its focused EDIT / EQ / FX page
    bankDock.setVisible (dockBank >= 0);
    mixer.setDockBelow (dockBank >= 0 && st.view == View::Mixer);
    if (dockBank >= 0 && ! mixerDock)
    {
        bankDock.setBank (dockBank);
        bankDock.setBounds (main.removeFromBottom (dockH()));
        main.removeFromBottom (gap);
    }
    sampleEditor.setBounds (main);
    params.setBounds (main);
    if (mixerInset) mixer.setBounds (main);   // (PG-021: where PARAMS is)
    enginePage.setBounds (main);
    drumLab.setBounds (main);
    {
        // LOAD's tabs over the sample browser, the plug-in list and the MIDI outputs: SAMPLES, VST / AU, MIDI OUT, CV OUT
        const int lit = loadTabShown();
        tabsLaidOut = lit >= 0;
        auto tabbed = main;
        const bool ph = tabsLaidOut && modernUi && prv::ui::modern::live().polar();
        const auto& PT = prv::ui::modern::live();
        loadTitleArea = {};
        if (ph)
        {
            tabbed = tabbed.withTrimmedTop (PT.si (2)); auto head = tabbed.removeFromTop (PT.si (29)).reduced (PT.si (2), 0); tabbed.removeFromTop (PT.si (8));
            loadClose.setBounds (head.removeFromRight (prv::ui::modern::polar::keyW (PT, "CLOSE"))); loadTitleArea = head.toFloat();
        }
        loadClose.setVisible (ph); if (synthPage.underTabs != ph) { synthPage.underTabs = ph; } midiPage.underTabs = ph;
        auto row = tabbed.removeFromTop (ph ? PT.si (32) : rowH); tabbed.removeFromTop (ph ? PT.si (7) : gap);
        if (ph) row = row.reduced (PT.si (2), 0);
        const int w = (row.getWidth() - gap * 4) / 5;
        static const int tabOfKind[5] = { 0, 2, 3, 4, 1 };
        for (int k = 0; k < 5; ++k)
        {
            loadTab[k].setBounds (k < 4 ? row.removeFromLeft (w) : row); row.removeFromLeft (gap);
            loadTab[k].setVisible (tabsLaidOut);
            loadTab[k].setToggleState (lit >= 0 && lit < 5 && k == tabOfKind[lit], juce::dontSendNotification);
        }
        browser.setBounds (tabbed);
        synthPage.setBounds (tabsLaidOut && lit == 1 ? tabbed : main);
        midiPage.setBounds (tabsLaidOut && lit == 2 ? tabbed : main);
        if (ph) { synthPage.resized(); midiPage.resized(); }
        synthTiles.setBounds (tabbed); synthTiles.setVisible (synthTilesOpen); if (synthTilesOpen) synthTiles.toFront (false);
        repaint();
    }
    arrange.setBounds (main);
    samplePage.setBounds (main);
    cvPage.setBounds (main);
    {
        // STEMS' progress: a box across the middle of the page (the rest carries on around it)
        const int h = (int) (px * 12 * 4 + px * 30);
        stemsPanel.setBounds (main.withSizeKeepingCentre (std::min (main.getWidth(), charsW (52)), std::min (main.getHeight(), h)));
    }
}

juce::Rectangle<int> PaulaEditor::notesArea (const juce::Component& page) const
{
    if (modernUi && prv::ui::modern::live().polar() && proc.editorState.view == View::Pattern && ! mr.patternPlate.isEmpty()) return mr.patternPlate.getSmallestIntegerContainer();
    return page.getBounds();
}

bool PaulaEditor::loadTabsShown() const { return loadTabShown() >= 0; }

int PaulaEditor::loadTabShown() const
{
    const auto v = proc.editorState.view;
    if (v == View::Browser) return synthTilesOpen ? (synthTiles.asRows ? 5 : 4) : 0;   // (5: SAVED INSTRUMENTS, under the same tabs)
    if (v == View::Synth && synthPage.isBrowsing()) return 1;
    if (v == View::MidiOut && midiPage.isBrowsing()) return 2;
    return -1;
}

// (v0.79) Tab: EDIT > EQ/FX > PARAMS > the pattern, round again. False when not on one of them
bool PaulaEditor::cycleInstrumentPages (int dir)
{
    const auto v = proc.editorState.view;
    const auto& in = proc.song.instruments[(size_t) proc.editorState.instrument];
    // each stage's page for this instrument
    auto viewOf = [&] (int stage) -> View
    {
        switch (stage)
        {
            case 0:  return in.isMidiOut() ? View::MidiOut : in.isCvOut() ? View::CvOut : in.isBuiltin() ? View::Engine : in.isPlugin() ? View::Synth : View::SampleEdit;
            case 1:  return View::Mixer;
            case 2:  return in.isMidiOut() ? View::MidiOut : in.isCvOut() ? View::CvOut : in.isPlugin() && ! in.isBuiltin() ? View::Synth : View::Params;
            default: return View::Pattern;
        }
    };
    int stage = -1;
    if (v == View::Mixer) { if (mixer.showsInstrument()) stage = 1; }
    else if (v == View::Params) stage = 2;
    else if (v == viewOf (0)) stage = 0;
    else if (v == viewOf (2)) stage = 2;
    if (stage < 0) return false;
    for (int n = 1; n <= 4; ++n)
    {
        const int s = ((stage + dir * n) % 4 + 4) % 4;
        const View to = viewOf (s);
        if (to == v && s != 1) continue;   // (the same page twice - a plug-in's EDIT and PARAMS)
        if (s == 1)
        {
            fxReturn = v;
            setView (View::Mixer);
            mixer.openInstrument (proc.editorState.instrument);
        }
        else
        {
            setView (to);
            if (to == View::Pattern) pattern.grabKeyboardFocus();
        }
        static const char* names[4] = { "EDIT", "EQ/FX", "PARAMS", "THE PATTERN" };
        setStatus (juce::String (names[s]) + " (TAB: NEXT, SHIFT+TAB: BACK)");
        return true;
    }
    return false;
}

// (v0.79) LOAD: first, what kind of instrument
void PaulaEditor::showLoadMenu()
{
    const int i = proc.editorState.instrument;
    const auto hex = juce::String::toHexString (i + 1).toUpperCase().paddedLeft ('0', 2);
    juce::Component::SafePointer<PaulaEditor> safe (this);
    choice.show (*this, "LOAD INTO INSTRUMENT " + hex + ": WHAT KIND?",
                 { "SAMPLE - A WAV / AIFF / MP3 FROM YOUR FILES (THE SAMPLE BROWSER)",
                   "BUILT-IN SYNTH - SUB, REESE, RAVE, ROM, MORPH, ACID, TG 101, HELIX, CRAFTY, PAD, GRANULAR",
                   "VST3 / AU SYNTH - A PLUG-IN INSTRUMENT",
                   "SAVED INSTRUMENT - ONE OF YOURS (.PRVI)",
                   "MIDI OUT - PLAY YOUR HARDWARE",
                   "CV OUT - PLAY A MODULAR (ES-9)",
                   "RECORD AUDIO - SAMPLE FROM AN INPUT" }, [safe, i] (int a)
    {
        if (safe == nullptr) return;
        switch (a)
        {
            case 0: safe->openLoad (0); break;
            case 1: safe->openLoad (4); break;
            case 2: safe->openLoad (1); break;
            case 3: safe->instruments.showLoadInstrument (i); break;
            case 4: safe->openLoad (2); break;
            case 5: safe->openLoad (3); break;
            case 6: safe->openSample(); break;
            default: break;
        }
    });
}

// (Production Workflow item 3) which instrument key (1 LOAD, 2 EDIT, 3 PARAMS) opened the page that is up - so one key is lit
// when two keys open the same page (a plug-in's, a MIDI-out's). Only an instrument page counts; another view clears it
void PaulaEditor::notePageKey (int key)
{
    const auto v = proc.editorState.view;
    const bool page = v == View::Browser || v == View::SampleEdit || v == View::Engine || v == View::Params
                   || v == View::Synth || v == View::MidiOut || v == View::CvOut;
    pageKey = page ? key : 0;
    pageKeyView = v;
}

// (Production Workflow items 16 + 50, D11) song jumps
int  PaulaEditor::jumpClickMode()           { return juce::jlimit (0, 2, prv::prefs().getIntValue ("songJumpClick", 0)); }
void PaulaEditor::setJumpClickMode (int m)  { prv::prefs().setValue ("songJumpClick", juce::jlimit (0, 2, m)); }

bool PaulaEditor::songJumpClick (int pos)
{
    if (! (proc.player.isPlaying() && proc.player.getMode() == prv::Player::Mode::Song) || jumpClickMode() == 2) return false;
    // LOOP SECTION / LOOP SELECTION on: a click picks the part to loop, as it always has (playback goes there when the block ends)
    if (proc.editorState.sectionLoop || proc.editorState.selectionLoop) return false;
    // the position a jump already waits for, clicked again: called off
    if (pos == proc.player.cuedSongPos()) songJump (-1, -1); else songJump (pos, jumpClickMode() == 1 ? 1 : 0);
    return true;
}

void PaulaEditor::songJump (int pos, int how)
{
    const auto& song = proc.song;
    auto label = [&song] (int p)
    {
        juce::String sec;
        int at = -1;
        for (const auto& s : song.sections) if (s.pos <= p && s.pos > at && ! s.name.empty()) { at = s.pos; sec = juce::String (s.name).toUpperCase(); }
        return "POSITION " + juce::String (p).paddedLeft ('0', 3) + (sec.isNotEmpty() ? " (" + sec + ")" : juce::String());
    };
    const int was = proc.player.cuedSongPos();
    bool ok = false;
    proc.withLock ([&] { ok = how < 0 ? (proc.player.cueSongPos (-1, false), true) : proc.player.cueSongPos (pos, how == 1); });
    if (how < 0) { setStatus (was >= 0 ? "THE JUMP TO " + label (was) + " IS CALLED OFF - THE SONG GOES ON AS IT WAS" : juce::String ("NO JUMP WAITING")); refreshAll(); return; }
    if (! ok) { setStatus ("A SONG JUMP NEEDS THE SONG PLAYING (SONG)"); return; }
    const bool looping = proc.editorState.sectionLoop || proc.editorState.selectionLoop;
    setStatus ((how == 1 ? "JUMPING TO " + label (pos) + " NOW" : label (pos) + " PLAYS WHEN THIS BLOCK ENDS")
               + (looping ? juce::String (" - THE LOOP STAYS ON: SONG PLAY GOES BACK TO IT AFTER THAT BLOCK")
                          : how == 1 ? juce::String (" - THE SONG GOES ON FROM THERE") : juce::String (" - THE SONG GOES ON FROM THERE (CLICK IT AGAIN TO CALL IT OFF)")));
    refreshAll();
}

void PaulaEditor::askJumpClickMode()
{
    juce::Component::SafePointer<PaulaEditor> safe (this);
    choice.show (*this, "WHILE THE SONG PLAYS, A CLICK ON A POSITION OR A SECTION'S NAME...", { "PLAYS IT WHEN THIS BLOCK ENDS (IN TIME)", "JUMPS TO IT NOW (AT THE NEXT LINE, FROM ITS TOP)",
                                                                                                 "ONLY SELECTS IT (NO JUMP)" }, [safe] (int a)
    {
        if (safe == nullptr || a < 0) return;
        setJumpClickMode (a);
        safe->setStatus (a == 0 ? "A CLICK WHILE THE SONG PLAYS: PLAYS THAT POSITION WHEN THIS BLOCK ENDS" : a == 1 ? "A CLICK WHILE THE SONG PLAYS: JUMPS THERE NOW"
                                                                                                                  : "A CLICK WHILE THE SONG PLAYS: ONLY SELECTS (NO JUMP)");
    });
}

// (Production Workflow items 23 + 49) CHANGE INSTRUMENT...: the instruments that have something in them, the current one first
void PaulaEditor::askTriplets()
{
    if (! pattern.hasSelection()) { setStatus ("TRIPLETS: HIGHLIGHT THE NOTES OF ONE LANE FIRST"); return; }
    juce::Component::SafePointer<PaulaEditor> safe (this);
    choice.show (*this, "TRIPLETS: THE HIGHLIGHTED NOTES, IN ORDER, ON...", { "3 IN 4 LINES (EIGHTH TRIPLETS ON SIXTEENTH LINES)", "3 IN 8 LINES", "3 IN 16 LINES" }, [safe] (int a)
    {
        if (safe == nullptr || a < 0) return;
        safe->pattern.tripletsSelection (a == 0 ? 4 : a == 1 ? 8 : 16);
        safe->refreshAll();
    });
}

void PaulaEditor::askChangeInstrument()
{
    // (PW6-C02, the owner's failed test 44) nothing highlighted: the cell under the cursor, when it has a note or an instrument number, is what
    // is meant - it is highlighted, so what will change is seen. An empty cell still changes nothing, and says why
    if (! pattern.hasSelection())
    {
        if (! pattern.cursorHasNote()) { setStatus ("CHANGE INSTRUMENT: HIGHLIGHT SOME NOTES (OR THE INSTRUMENT LANE) FIRST, OR PUT THE CURSOR ON A NOTE"); return; }
        pattern.highlightCursorCell();
    }
    std::vector<int> pick;
    juce::StringArray names;
    for (int i = 0; i < prv::kMaxInstruments; ++i)
    {
        const auto& in = proc.song.instruments[(size_t) i];
        if (! in.hasData() && ! in.isPlugin()) continue;
        pick.push_back (i);
        names.add (juce::String::toHexString (i + 1).toUpperCase().paddedLeft ('0', 2) + "  " + juce::String (in.name).toUpperCase() + (i == proc.editorState.instrument ? "  (SELECTED)" : ""));
    }
    if (pick.empty()) { setStatus ("NO INSTRUMENT HAS ANYTHING IN IT YET"); return; }
    juce::Component::SafePointer<PaulaEditor> safe (this);
    choice.show (*this, "CHANGE THE HIGHLIGHTED NOTES' INSTRUMENT TO...", names, [safe, pick] (int a)
    {
        if (safe == nullptr || a < 0 || a >= (int) pick.size()) return;
        const int n = safe->pattern.setSelectedInstrument (pick[(size_t) a]);
        safe->proc.editorState.instrument = pick[(size_t) a];
        safe->refreshAll();
        const auto hex = juce::String::toHexString (pick[(size_t) a] + 1).toUpperCase().paddedLeft ('0', 2);
        safe->setStatus (n > 0 ? juce::String (n) + (n == 1 ? " NOTE NOW PLAYS " : " NOTES NOW PLAY ") + hex + " (UNDO PUTS THEM BACK)" : "THEY ALREADY PLAY " + hex);
    });
}

void PaulaEditor::askTranspose()
{
    if (! pattern.hasSelection()) { setStatus ("HIGHLIGHT SOME NOTES FIRST"); return; }
    static const int steps[] = { 12, 7, 5, 1, -1, -5, -7, -12 };
    juce::StringArray names;
    for (int s : steps) names.add ((s > 0 ? "+" : "") + juce::String (s) + (std::abs (s) == 12 ? " (AN OCTAVE)" : std::abs (s) == 1 ? " (A SEMITONE)" : std::abs (s) == 7 ? " (A FIFTH)" : " (A FOURTH)"));
    juce::Component::SafePointer<PaulaEditor> safe (this);
    choice.show (*this, "TRANSPOSE THE HIGHLIGHTED NOTES BY... (THEIR INSTRUMENTS KEPT)", names, [safe] (int a)
    {
        if (safe == nullptr || a < 0 || a >= (int) (sizeof (steps) / sizeof (steps[0]))) return;
        const int n = safe->pattern.transposeSelection (steps[a]);
        safe->refreshAll();
        safe->setStatus (n > 0 ? "TRANSPOSED " + juce::String (n) + (n == 1 ? " NOTE " : " NOTES ") + (steps[a] > 0 ? "+" : "") + juce::String (steps[a]) + " (UNDO PUTS THEM BACK)"
                               : juce::String ("NOTHING TO TRANSPOSE (OR AT THE TOP / BOTTOM NOTE)"));
    });
}

void PaulaEditor::replaceKeepSettings (int i)
{
    if (i < 0 || i >= prv::kMaxInstruments) return;
    const auto hex = juce::String::toHexString (i + 1).toUpperCase().paddedLeft ('0', 2);
    const auto& cur = proc.song.instruments[(size_t) i];
    if (! cur.hasData() && ! cur.isPlugin()) { setStatus ("INSTRUMENT " + hex + " IS EMPTY - NO SETTINGS TO KEEP: LOAD INTO IT AS USUAL"); return; }
    juce::Component::SafePointer<PaulaEditor> safe (this);
    auto done = [safe, i] (const prv::Instrument& made)
    {
        if (safe == nullptr) return;
        juce::String said;
        safe->proc.replaceKeepingSettings (i, made, said);
        safe->proc.editorState.instrument = i;
        safe->refreshAll();
        safe->setStatus (said);
    };
    // the built-in synths, as LOAD offers them (RAVE: its first sound; CHOPPAGE, MIDI OUT and CV OUT: loaded as usual)
    struct B { const char* key; const char* label; };
    static const B builtins[] = { { prv::kSubKey, "SUB" }, { prv::kReeseKey, "REESE" }, { prv::kGrainKey, "GRANULAR" }, { prv::kRaveKey, "RAVE" },
                                  { prv::kRomKey, "ROM" }, { prv::kMorphKey, "MORPH" }, { prv::kAcidKey, "ACID" }, { prv::kPadKey, "PAD" },
                                  { prv::kDrum808Key, "808" }, { prv::kDrum909Key, "909" }, { prv::kTg101Key, "TG 101" }, { prv::kHelixKey, "HELIX" },
                                  { prv::kCraftyKey, "CRAFTY" } };
    choice.show (*this, "INSTRUMENT " + hex + ": REPLACE ITS SOUND, KEEP ITS SETTINGS (VOL, OUT, ENVELOPES, FILTER, EQ, EFFECTS, MODULATION) - WITH...",
                 { "A SAMPLE FILE...", "A BUILT-IN SYNTH...", "A VST / AU SYNTH..." }, [safe, i, hex, done] (int a)
    {
        if (safe == nullptr) return;
        auto& self = *safe;
        if (a == 0)
        {
            // (owner: a sample swapped opens where the old one came from)
            auto start = self.proc.sampleSourceOf (i);
            juce::File folder = start.existsAsFile() ? start.getParentDirectory()
                              : self.proc.editorState.lastFolder.isNotEmpty() ? juce::File (self.proc.editorState.lastFolder)
                              : juce::File::getSpecialLocation (juce::File::userMusicDirectory);
            self.replaceChooser = std::make_unique<juce::FileChooser> ("Replace instrument " + hex + "'s sound with a sample (its settings kept)", folder,
                                                                       "*.wav;*.aif;*.aiff;*.flac;*.mp3;*.ogg;*.8svx;*.iff;*.svx");
            self.replaceChooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [safe, i, done] (const juce::FileChooser& fc)
            {
                if (safe == nullptr) return;
                const auto file = fc.getResult();
                if (! file.existsAsFile()) return;
                safe->proc.editorState.lastFolder = file.getParentDirectory().getFullPathName();
                prv::Instrument made;
                juce::String err;
                if (! prv::importSample (file, made, err)) { safe->setStatus ("ERROR: " + err); return; }
                done (made);
                if (safe != nullptr && safe->proc.song.instruments[(size_t) i].hasData() && ! safe->proc.song.instruments[(size_t) i].isPlugin()) safe->proc.noteSampleSource (i, file);   // (item 30)
            });
            return;
        }
        if (a == 1)
        {
            juce::StringArray names; for (const auto& b : builtins) names.add (b.label);
            self.choice.show (self, "INSTRUMENT " + hex + ": WHICH BUILT-IN SYNTH? (ITS SETTINGS KEPT)", names, [done] (int k)
            {
                if (k < 0 || k >= (int) (sizeof (builtins) / sizeof (builtins[0]))) return;
                prv::Instrument made;
                if (builtins[k].key == std::string (prv::kRaveKey)) prv::makeRave (made, 0); else prv::makeBuiltin (made, builtins[k].key);
                done (made);
            });
            return;
        }
        if (a == 2)
        {
            const auto all = self.proc.pluginHost.instruments();
            if (all.empty()) { self.setStatus ("NO VST / AU SYNTHS FOUND - SCAN FOR THEM ON A PLUG-IN PAGE FIRST"); return; }
            juce::StringArray names; for (const auto& d : all) names.add (d.name.toUpperCase() + " (" + d.manufacturerName.toUpperCase() + ")");
            self.choice.show (self, "INSTRUMENT " + hex + ": WHICH VST / AU SYNTH? (ITS SETTINGS KEPT)", names, [done, all] (int k)
            {
                if (k < 0 || k >= (int) all.size()) return;
                const auto& d = all[(size_t) k];
                prv::Instrument made;
                made.plugin = true;
                made.pluginKey = prv::PluginHost::keyFor (d);
                made.pluginName = d.name.toUpperCase().toStdString();
                made.name = made.pluginName.substr (0, 22);
                done (made);
            });
        }
    });
}

// (PW.7) the approved SAVED INSTRUMENTS: the folder's instruments as a list, with a search; LOAD (or a double-click) takes one
bool PaulaEditor::showSavedInstruments (int i)
{
    if (! modernUi || ! prv::ui::modern::live().polar()) return false;
    auto files = prv::instrumentFolder().findChildFiles (juce::File::findFiles, false, juce::String ("*") + prv::kInstrumentExt);
    std::sort (files.begin(), files.end(), [] (const juce::File& a, const juce::File& b) { return a.getFileName().compareIgnoreCase (b.getFileName()) < 0; });
    const auto hex = juce::String::toHexString (i + 1).toUpperCase().paddedLeft ('0', 2);
    std::vector<prv::ui::TilePage::Tile> rows;
    for (int k = 0; k < files.size(); ++k) rows.push_back ({ files[k].getFileName(), "SAVED INSTRUMENT", k });
    synthTiles.showCancel = false; synthTiles.asRows = true;
    synthTiles.onChoose = [this, files, i] (int k)
    {
        if (k < 0 || k >= files.size()) return;
        const auto back = returnView; synthTilesOpen = false; synthTiles.setVisible (false);
        setView (back); instruments.askLoadInstrument (i, files[k]);
    };
    if (proc.editorState.view != View::Browser) setView (View::Browser);
    synthTilesOpen = true;
    synthTiles.open (std::move (rows), files.isEmpty() ? -1 : 0, "SAVED INSTRUMENTS (.PRVI)", "LOAD INTO " + hex, "SEARCH SAVED INSTRUMENTS");
    resized(); synthTiles.grabKeyboardFocus();
    setStatus ("INSTRUMENT " + hex + ": PICK ONE OF YOUR INSTRUMENTS, THEN LOAD (UNDO BRINGS BACK WHAT WAS THERE)");
    return true;
}

void PaulaEditor::openLoad (int kind)
{
    const int i = proc.editorState.instrument;
    const auto hex = juce::String::toHexString (i + 1).toUpperCase().paddedLeft ('0', 2);
    if (kind == 4)
    {
        // SYNTHS: the built-in ones (it turns the instrument into one, so it asks)
        juce::Component::SafePointer<PaulaEditor> safe (this);
        const auto& in = proc.song.instruments[(size_t) i];
        const bool has = in.hasData() || in.isPlugin();
        if (modernUi && prv::ui::modern::live().polar())
        {
            // (PW.7) the approved SYNTHS page: large keys; one is picked, LOAD (or a second press) turns the instrument into it
            struct S { const char* name; const char* detail; const char* key; };
            static const S all[] = { { "SUB", "A CLICK-FREE SUB BASS: MONO, GLIDE, 808 DROP, DRIVE", prv::kSubKey }, { "REESE", "DETUNED SAWS THAT PHASE, OR A HOOVER: FILTER, WOBBLE", prv::kReeseKey },
                { "RAVE", "JUNGLE KEYS: STAB, PAD, ORGAN, BLEEP, BELL, HOOVER, MENTASM, PIANO", prv::kRaveKey }, { "ROM", "A ROMPLER: FOUR TONES OF YOUR OWN LOOPED MULTISAMPLES", prv::kRomKey },
                { "MORPH", "A MORPHING-FILTER SYNTH: VOWELS, PHASES, COMBS ON EVERY NOTE", prv::kMorphKey }, { "ACID", "A BASS LINE WITH ACCENT, SLIDE AND SQUELCH", prv::kAcidKey },
                { "TG 101", "A CLASSIC MONOSYNTH: SAW, PULSE, SUB, SQUELCHY FILTER, PORTAMENTO, ARPEGGIO", prv::kTg101Key }, { "HELIX", "WAVETABLE SYNTH: TWO TABLES, TWO FILTERS, MACROS, 54 PRESETS", prv::kHelixKey },
                { "CRAFTY", "A WAVETABLE MONOSYNTH WITH ARP, 64 PRESETS", prv::kCraftyKey }, { "PAD", "FOUR LAYERS: UNISON, SPLITS, VELOCITY LAYERS, LFOS, REVERB", prv::kPadKey },
                { "GRANULAR", "GRAINS OF WAVETABLES, A SAMPLE OR THE INPUT: FREEZE, LFOS", prv::kGrainKey }, { "808", "DRUM MACHINE: BOOM KICK, SNARE, CLAP, HATS, COWBELL (C = KICK, D = SNARE...)", prv::kDrum808Key },
                { "909", "DRUM MACHINE: PUNCHY KICK, SNARE, CLAP, HATS, CRASH, RIDE (C = KICK...)", prv::kDrum909Key }, { "DRUM LAB", "SIXTEEN SAMPLE LANES, EIGHT STEP PATTERNS, ALL ON ONE TRACK", prv::kDrumLabKey }, { "CHOPPAGE", "BREAK CHOPPER: EIGHT BREAKS, SLICES, PATTERNS (ITS OWN PANEL)", nullptr } };
            std::vector<prv::ui::TilePage::Tile> tiles; int now = -1;
            for (int k = 0; k < (int) std::size (all); ++k) { tiles.push_back ({ all[k].name, all[k].detail, k }); if (all[k].key != nullptr && in.pluginKey == all[k].key) now = k; }
            synthTiles.showCancel = false; synthTiles.asRows = false;
            synthTiles.onChoose = [this, hex] (int k)
            {
                if (k < 0 || k >= (int) std::size (all)) return;
                const auto back = returnView; synthTilesOpen = false; synthTiles.setVisible (false);
                if (all[k].key == nullptr) { setView (back); makeChoppage(); return; }
                if (juce::String (all[k].name) != "RAVE") { setView (back); makeBuiltinSynth (all[k].key); return; }
                juce::Component::SafePointer<PaulaEditor> s2 (this); setView (back);
                choice.show (*this, "INSTRUMENT " + hex + ": WHICH RAVE SOUND? (EVERY CONTROL CAN BE CHANGED AFTER)",
                             { "STAB: THE RAVE CHORD STAB (ONE KEY PLAYS A MINOR CHORD)", "PAD: WIDE, SLOW, DRIFTING - THE ROLLING-JUNGLE ATMOSPHERE", "ORGAN: THE HOUSE / HARDCORE ORGAN (DRAWBARS AND A CLICK)",
                               "BLEEP: BLEEP-AND-BASS TONES (A SINE WITH ECHO)", "BELL: FM ELECTRIC PIANO / BELL, BRIGHT THEN MELLOW", "HOOVER: THE HOOVER STAB - CHORUSED PULSE-SAWS SWOOPING UP",
                               "MENTASM: THE SCREAM - FALLING INTO EACH NOTE, RACING PULSE WIDTH", "PIANO: THE RAVE / HOUSE PIANO STAB", "BELGIAN: THE BELGIAN TECHNO STAB - DRIVEN, ONE KEY PLAYS A 5TH" },
                             [s2] (int t) { if (s2 != nullptr && t >= 0 && t < prv::rave::Types) s2->makeBuiltinSynth (prv::kRaveKey, t); });
            };
            if (proc.editorState.view != View::Browser) setView (View::Browser);
            synthTilesOpen = true;
            synthTiles.open (std::move (tiles), now, "BUILT-IN SYNTHS", "LOAD INTO " + hex, "SEARCH SYNTHS");
            resized(); synthTiles.grabKeyboardFocus();
            setStatus ("INSTRUMENT " + hex + (has ? ": PICK A SYNTH, THEN LOAD (IT REPLACES WHAT IS THERE; UNDO BRINGS IT BACK)" : ": PICK A SYNTH, THEN LOAD"));
            return;
        }
        choice.show (*this, "INSTRUMENT " + hex + (has ? ": PLAY A BUILT-IN SYNTH INSTEAD? (UNDO BRINGS IT BACK)" : ": A BUILT-IN SYNTH"),
                     { "SUB - A CLICK-FREE SUB BASS (MONO, GLIDE, 808 DROP, DRIVE)",
                       "REESE - DETUNED SAWS THAT PHASE, OR A HOOVER (FILTER, WOBBLE)",
                       "GRANULAR - GRAINS OF WAVETABLES, A SAMPLE OR THE INPUT (FREEZE, LFOS)",
                       "RAVE - JUNGLE KEYS: STAB, PAD, ORGAN, BLEEP, BELL, HOOVER, MENTASM, PIANO...",
                       "ROM - A ROMPLER: FOUR TONES OF YOUR OWN LOOPED MULTISAMPLES (JV / M1 STYLE)",
                       "MORPH - A MORPHING-FILTER SYNTH: VOWELS, PHASES, COMBS ON EVERY NOTE (MORPHEUS STYLE)",
                       "ACID - A 303 BASS LINE WITH THE DEVIL FISH MODS (ACCENT, SLIDE, SQUELCH)",
                       "PAD - FOUR LAYERS OF SOUND: UNISON, SPLITS, VELOCITY LAYERS, LFOS, REVERB",
                       "808 - THE TR-808 DRUM MACHINE: BOOM KICK, SNARE, CLAP, HATS, COWBELL (C = KICK, D = SNARE...)",
                       "909 - THE TR-909 DRUM MACHINE: PUNCHY KICK, SNARE, CLAP, HATS, CRASH, RIDE (C = KICK...)",
                       "TG 101 - A CLASSIC MONOSYNTH: SAW + PULSE + SUB, SQUELCHY FILTER, PORTAMENTO, ARPEGGIO",
                       "HELIX - TWISTED GENETICS' WAVETABLE SYNTH: TWO TABLES, TWO FILTERS, MACROS, 54 PRESETS",
                       "CRAFTY - TWISTED GENETICS' CRAFTY SYNTH: A WAVETABLE MONOSYNTH WITH ARP, 64 PRESETS",
                       "CHOPPAGE - TWISTED GENETICS' BREAK CHOPPER: EIGHT BREAKS, SLICES, PATTERNS (ITS OWN PANEL)" }, [safe, hex] (int a)
        {
            if (safe != nullptr && a == 0) safe->makeBuiltinSynth (prv::kSubKey);
            if (safe != nullptr && a == 1) safe->makeBuiltinSynth (prv::kReeseKey);
            if (safe != nullptr && a == 2) safe->makeBuiltinSynth (prv::kGrainKey);
            if (safe != nullptr && a == 4) safe->makeBuiltinSynth (prv::kRomKey);
            if (safe != nullptr && a == 5) safe->makeBuiltinSynth (prv::kMorphKey);
            if (safe != nullptr && a == 6) safe->makeBuiltinSynth (prv::kAcidKey);
            if (safe != nullptr && a == 7) safe->makeBuiltinSynth (prv::kPadKey);
            if (safe != nullptr && a == 8) safe->makeBuiltinSynth (prv::kDrum808Key);
            if (safe != nullptr && a == 9) safe->makeBuiltinSynth (prv::kDrum909Key);
            if (safe != nullptr && a == 10) safe->makeBuiltinSynth (prv::kTg101Key);
            if (safe != nullptr && a == 11) safe->makeBuiltinSynth (prv::kHelixKey);
            if (safe != nullptr && a == 12) safe->makeBuiltinSynth (prv::kCraftyKey);
            if (safe != nullptr && a == 13) safe->makeChoppage();
            if (safe != nullptr && a == 3)
                safe->choice.show (*safe, "INSTRUMENT " + hex + ": WHICH RAVE SOUND? (EVERY CONTROL CAN BE CHANGED AFTER)",
                                   { "STAB - THE RAVE CHORD STAB (ONE KEY PLAYS A MINOR CHORD)",
                                     "PAD - WIDE, SLOW, DRIFTING: THE ROLLING-JUNGLE ATMOSPHERE",
                                     "ORGAN - THE HOUSE / HARDCORE ORGAN (DRAWBARS AND A CLICK)",
                                     "BLEEP - BLEEP-AND-BASS TONES (A SINE WITH ECHO)",
                                     "BELL - FM ELECTRIC PIANO / BELL, BRIGHT THEN MELLOW",
                                     "HOOVER - THE HOOVER STAB: CHORUSED PULSE-SAWS SWOOPING UP",
                                     "MENTASM - THE SCREAM: FALLING INTO EACH NOTE, RACING PULSE WIDTH",
                                     "PIANO - THE RAVE / HOUSE PIANO STAB",
                                     "BELGIAN - THE BELGIAN TECHNO STAB: DRIVEN, ONE KEY PLAYS A 5TH" }, [safe] (int t)
                {
                    if (safe != nullptr && t >= 0 && t < prv::rave::Types) safe->makeBuiltinSynth (prv::kRaveKey, t);
                });
        });
        return;
    }
    if (kind == 0) setView (View::Browser);
    else if (kind == 1) { setView (View::Synth); synthPage.opened (true); setStatus ("INSTRUMENT " + hex + ": DOUBLE-CLICK A VST3 / AU INSTRUMENT TO LOAD IT (TYPE TO SEARCH)"); }
    else if (kind == 2) { setView (View::MidiOut); midiPage.opened (true); setStatus ("INSTRUMENT " + hex + ": DOUBLE-CLICK A MIDI OUTPUT TO PLAY YOUR HARDWARE"); }
    else
    {
        // CV OUT has no list: it turns the instrument into one straight away, so it asks
        juce::Component::SafePointer<PaulaEditor> safe (this);
        choice.show (*this, "INSTRUMENT " + hex + ": CV OUT TO A MODULAR (ES-9)?", { "YES, PLAY A MODULAR", "NO" }, [safe] (int a)
        {
            if (safe != nullptr && a == 0) safe->makeCvOut();
        });
        return;
    }
    refreshAll();
}

// (PW.4 C06) a built-in synth into an instrument that has a sound: KEEP SETTINGS & LOAD / CLEAR SETTINGS & LOAD / CANCEL; an empty one
// as always (makeBuiltinSynthNow: the new synth, its inserts emptied)
void PaulaEditor::makeBuiltinSynth (const std::string& key, int raveType)
{
    const int i = proc.editorState.instrument;
    auto made = std::make_shared<prv::Instrument>();
    if (key == prv::kRaveKey) prv::makeRave (*made, raveType); else if (key == prv::kDrumLabKey) prv::makeDrumLab (*made); else prv::makeBuiltin (*made, key);
    juce::Component::SafePointer<PaulaEditor> safe (this);
    prv::ui::askLoadInto (proc.song.instruments[(size_t) i], i, juce::String (made->pluginName) + (key == prv::kRaveKey ? " " + juce::String (prv::raveTypeName (raveType)) : juce::String()),
        [safe, made, i]
        {
            if (safe == nullptr) return;
            juce::String said;
            safe->proc.replaceKeepingSettings (i, *made, said);
            safe->refreshAll(); safe->setView (View::Engine); safe->setStatus (said);
        },
        [safe, key, raveType] { if (safe != nullptr) safe->makeBuiltinSynthNow (key, raveType); },
        [safe, i] { if (safe != nullptr) safe->setStatus ("NOTHING LOADED - INSTRUMENT " + juce::String::toHexString (i + 1).toUpperCase().paddedLeft ('0', 2) + " AS IT WAS"); },
        [safe, key, raveType] { if (safe != nullptr) safe->makeBuiltinSynthNow (key, raveType); });
}

void PaulaEditor::makeBuiltinSynthNow (const std::string& key, int raveType)
{
    const int i = proc.editorState.instrument;
    proc.history.instrument (i, key == prv::kSubKey ? "SUB SYNTH" : key == prv::kReeseKey ? "REESE SYNTH" : key == prv::kRaveKey ? "RAVE SYNTH" : key == prv::kRomKey ? "ROM SYNTH" : key == prv::kMorphKey ? "MORPH SYNTH" : key == prv::kAcidKey ? "ACID SYNTH" : key == prv::kTg101Key ? "TG 101" : key == prv::kHelixKey ? "HELIX" : key == prv::kCraftyKey ? "CRAFTY" : key == prv::kPadKey ? "PAD SYNTH" : key == prv::kDrum808Key ? "808 DRUMS" : key == prv::kDrum909Key ? "909 DRUMS" : key == prv::kDrumLabKey ? "TWISTED DRUM LAB" : "GRANULAR SYNTH");
    proc.withLock ([&] {
        proc.player.jamAllOff();
        if (key == prv::kRaveKey) prv::makeRave (proc.song.instruments[(size_t) i], raveType);
        else if (key == prv::kDrumLabKey) prv::makeDrumLab (proc.song.instruments[(size_t) i]);
        else prv::makeBuiltin (proc.song.instruments[(size_t) i], key);
        for (auto& sl : proc.song.mixer.inst[i]) sl = prv::FxSlot {};
    });
    proc.updateMixerEffects();
    refreshAll();
    setView (View::Engine);
    if (key == prv::kDrumLabKey) { setStatus ("INSTRUMENT " + juce::String::toHexString (i + 1).toUpperCase().paddedLeft ('0', 2) + " IS A TWISTED DRUM LAB - PICK A LANE, BROWSE SAMPLES, THEN CLICK STEPS"); return; }
    setStatus ("INSTRUMENT " + juce::String::toHexString (i + 1).toUpperCase().paddedLeft ('0', 2) + " IS A " + juce::String (key == prv::kSubKey ? "SUB" : key == prv::kReeseKey ? "REESE" : key == prv::kRaveKey ? "RAVE " + juce::String (prv::raveTypeName (raveType)) : key == prv::kRomKey ? juce::String ("ROM - LOAD ITS TONES' SAMPLES ON ITS PAGE") : key == prv::kMorphKey ? juce::String ("MORPH - PRESETS... HAS SOUNDS TO START FROM") : key == prv::kAcidKey ? juce::String ("ACID - C40 NOTES ARE ACCENTED, PRESETS... HAS SOUNDS") : key == prv::kTg101Key ? juce::String ("TG 101 - A MONOSYNTH; PRESETS... HAS SOUNDS, ARP ON ITS LAST TAB") : key == prv::kHelixKey ? juce::String ("HELIX - PICK A SOUND WITH PRESET, THEN SHAPE IT") : key == prv::kCraftyKey ? juce::String ("CRAFTY - PICK A SOUND WITH PRESET, THEN SHAPE IT") : key == prv::kPadKey ? juce::String ("PAD - FOUR LAYERS, ONE TAB EACH; PRESETS... HAS SOUNDS") : prv::isDrumKey (key) ? juce::String (key == prv::kDrum808Key ? "808" : "909") + " DRUM KIT - C KICK, C# RIM, D SNARE, D# CLAP, F CLOSED HAT, G OPEN HAT (ANY OCTAVE)" : "GRANULAR")
               + " - PLAY IT WITH THE NOTE KEYS; RIGHT-CLICK A CONTROL TO MAKE IT A KNOB (LXX...)");
}

void PaulaEditor::makeChoppage()
{
    // (PW.4 C06) into an instrument that has a sound: KEEP SETTINGS & LOAD / CLEAR SETTINGS & LOAD / CANCEL; an empty one as always
    const int i = proc.editorState.instrument;
    auto made = std::make_shared<prv::Instrument>();
    made->plugin = true; made->pluginKey = prv::kChoppageKey; made->pluginName = "CHOPPAGE"; made->name = "CHOPPAGE";
    juce::Component::SafePointer<PaulaEditor> safe (this);
    prv::ui::askLoadInto (proc.song.instruments[(size_t) i], i, "CHOPPAGE",
        [safe, made, i]
        {
            if (safe == nullptr) return;
            juce::String said;
            safe->proc.replaceKeepingSettings (i, *made, said);
            safe->refreshAll(); safe->setView (View::Synth); safe->synthPage.openWindow(); safe->setStatus (said);
        },
        [safe] { if (safe != nullptr) safe->makeChoppageNow(); },
        [safe, i] { if (safe != nullptr) safe->setStatus ("NOTHING LOADED - INSTRUMENT " + juce::String::toHexString (i + 1).toUpperCase().paddedLeft ('0', 2) + " AS IT WAS"); },
        [safe] { if (safe != nullptr) safe->makeChoppageNow(); });
}

void PaulaEditor::makeChoppageNow()
{
    // CHOPPAGE is hosted like a plug-in (its own S950 window), but comes with the app
    const int i = proc.editorState.instrument;
    prv::Instrument made;   // (PR-AUD-001 rank 4: made here and changed over; the old one is freed after the lock)
    made.volume = proc.song.instruments[(size_t) i].volume;
    made.plugin = true;
    made.pluginKey = prv::kChoppageKey;
    made.pluginName = "CHOPPAGE";
    made.name = "CHOPPAGE";
    proc.loadClearingSettings (i, made, "CHOPPAGE");
    refreshAll();
    setView (View::Synth);
    synthPage.openWindow();   // (its panel, in the page)
    setStatus ("INSTRUMENT " + juce::String::toHexString (i + 1).toUpperCase().paddedLeft ('0', 2) + " IS CHOPPAGE - C1 TO G1 PLAY ITS EIGHT BREAKS; DROP BREAKS ON ITS PANEL");
}

void PaulaEditor::makeCvOut()
{
    // (PW.9) a synth, a plug-in or MIDI OUT there goes only if you say so
    const int at = proc.editorState.instrument;
    if (proc.song.instruments[(size_t) at].isCvOut()) { setView (View::CvOut); return; }
    juce::Component::SafePointer<PaulaEditor> safe (this);
    prv::ui::askReplaceSynth (proc.song.instruments[(size_t) at], at, "CV OUT", [safe, at] { if (safe != nullptr) { safe->proc.editorState.instrument = at; safe->makeCvOutNow(); } },
                              [safe] { if (safe != nullptr) safe->setStatus ("NOTHING CHANGED"); });
}

void PaulaEditor::makeCvOutNow()
{
    // this instrument plays a modular through the interface's outputs
    const int i = proc.editorState.instrument;
    proc.history.instrument (i, "CV OUT");
    proc.withLock ([&] {
        auto& in = proc.song.instruments[(size_t) i];
        in.plugin = true; in.cvOut = true; in.midiOut = false; in.pluginKey = "CV:"; in.pluginName = "CV OUT";
        if (in.name.empty() || in.hasData()) in.name = "CV OUT";
        in.bendRange = 12;
    });
    proc.updateMixerEffects();
    refreshAll();
    setView (View::CvOut);
}

void PaulaEditor::openChords (int slot)
{
    auto& st = proc.editorState;
    if (st.view != View::Chords) chordsReturn = st.view == View::Browser ? View::Pattern : st.view;
    setView (View::Chords);
    if (slot > 0) chords.opened (slot);
}

void PaulaEditor::toggleSample()
{
    if (proc.editorState.view == View::Sample) samplePage.onClose();
    else openSample();
}

void PaulaEditor::openSample()
{
    auto& st = proc.editorState;
    if (st.view != View::Sample) sampleReturn = st.view == View::Browser ? View::Pattern : st.view;
    setView (View::Sample);
}

void PaulaEditor::setFullVelocity (bool on)
{
    proc.setFullVelocity (on);
    fullVelBtn.setToggleState (on, juce::dontSendNotification);
    setStatus (on ? "FULL VEL: EVERY NOTE YOU PLAY GOES IN AT FULL VELOCITY (127)" : "FULL VEL OFF: NOTES USE THE KEYBOARD'S VELOCITY");
}

void PaulaEditor::showSeparationMenu()
{
    // SEP: how far the Amiga layout spreads the tracks (1, 4, 5, 8 left; 2, 3, 6, 7 right)
    juce::Component::SafePointer<PaulaEditor> safe (this);
    std::vector<prv::ui::MenuItem> items;
    const int now = juce::roundToInt (sepSlider.value * 100.0f);
    for (int v : { 0, 10, 20, 35, 50, 75, 100 })
        items.push_back ({ juce::String (v == now ? "> " : "  ") + juce::String (v) + "%" + (v == 0 ? " (MONO)" : v == 20 ? " (DEFAULT)" : v == 100 ? " (HARD AMIGA)" : ""),
                           [safe, v] { if (safe) safe->setSeparation (v / 100.0f); } });
    prv::ui::showMenu ("STEREO SEPARATION (SEP)", items);
}

void PaulaEditor::showGrooveMenu()
{
    // GROOVE: the song's feel (notes on some lines a little late as it plays), then how much
    juce::Component::SafePointer<PaulaEditor> safe (this);
    juce::StringArray kinds;
    const int now = proc.song.grooveKind;
    for (int k = 0; k < prv::kGrooveKinds; ++k) kinds.add (juce::String (k == now ? "> " : "  ") + prv::grooveName ((prv::GrooveKind) k));
    choice.show (*this, "GROOVE (THE SONG'S FEEL)", kinds, [safe] (int k)
    {
        if (safe == nullptr || k < 0) return;
        if (k == 0) { safe->setGroove (0, safe->proc.song.grooveAmount); return; }
        juce::StringArray amounts;
        for (int a : { 25, 50, 66, 75, 100 }) amounts.add (juce::String (a) + "%" + (a == safe->proc.song.grooveAmount ? " (NOW)" : ""));
        safe->choice.show (*safe, juce::String ("HOW MUCH ") + prv::grooveName ((prv::GrooveKind) k) + "?", amounts, [safe, k] (int a)
        {
            static const int pct[] = { 25, 50, 66, 75, 100 };
            if (safe != nullptr && a >= 0 && a < 5) safe->setGroove (k, pct[a]);
        });
    });
}

void PaulaEditor::setGroove (int kind, int amount)
{
    proc.history.settings ("GROOVE");
    proc.withLock ([&] { proc.song.grooveKind = (uint8_t) juce::jlimit (0, prv::kGrooveKinds - 1, kind); proc.song.grooveAmount = juce::jlimit (0, 100, amount); });
    refreshAll();
    setStatus (kind == 0 ? juce::String ("GROOVE OFF: EVERY NOTE ON ITS LINE")
                         : "GROOVE: " + juce::String (prv::grooveName ((prv::GrooveKind) kind)) + " " + juce::String (amount) + "% (AS IT PLAYS; THE PATTERN ISN'T CHANGED)");
}

void PaulaEditor::setSeparation (float v)
{
    sepSlider.setValue (juce::jlimit (0.0f, 1.0f, v));
    applyOptions();
    setStatus ("STEREO SEPARATION " + juce::String (juce::roundToInt (sepSlider.value * 100.0f)) + "%: HOW FAR TRACKS 1, 4, 5, 8 SIT LEFT AND 2, 3, 6, 7 RIGHT");
}

void PaulaEditor::setFollowInstrument (bool on)
{
    prv::ui::PatternEditor::setFollowInstrument (on);
    autoInstBtn.setToggleState (on, juce::dontSendNotification);
    setStatus (on ? "AUTO INST: CLICKING A NOTE PICKS ITS INSTRUMENT IN THE LIST"
                  : "AUTO INST OFF: ONLY A CLICK ON A NOTE'S INSTRUMENT NUMBER PICKS THE INSTRUMENT");
}

void PaulaEditor::setNoteOffs (bool on)
{
    prv::ui::PatternEditor::setRecordNoteOffs (on);
    noteOffsBtn.setToggleState (on, juce::dontSendNotification);
    setStatus (on ? "NOTE-OFFS: LETTING GO OF A KEY WRITES OFF (NOT WHEN THE NEXT NOTE STARTS ON THE SAME LINE)"
                  : "NOTE-OFFS OFF: NO OFFS ARE RECORDED (LIVE, STEP ENTRY OR CAPTURE)");
}

juce::String PaulaEditor::quantiseName (int q)
{
    if (q <= 0) return "OFF (AS PLAYED)";
    return q == 1 ? "EVERY LINE" : "EVERY " + juce::String (q) + " LINES";
}

void PaulaEditor::chooseCaptureQuantise()
{
    static const int qs[] { 1, 2, 4, 8, 0 };
    juce::StringArray items;
    const int cur = prv::ui::PatternEditor::captureQuantise();
    for (int q : qs) items.add ((q == cur ? "> " : "") + quantiseName (q)
                                + (q == 0 ? " - CAPTURE KEEPS YOUR TIMING (MXX)" : ""));
    juce::Component::SafePointer<PaulaEditor> safe (this);
    choice.show (*this, "QUANTISE: LIVE RECORDING AND CAPTURE SNAP NOTES TO", items, [safe] (int a)
    {
        if (safe == nullptr || a < 0 || a >= 5) return;
        safe->setCaptureQuantise (qs[a]);
    });
}

void PaulaEditor::chooseGrid()
{
    juce::Component::SafePointer<PaulaEditor> safe (this);
    std::vector<prv::ui::MenuItem> items;
    for (int g : { 2, 4, 8, 16 })
        items.push_back ({ (prv::ui::PatternEditor::gridLines() == g ? "> " : "  ") + juce::String ("EVERY ") + juce::String (g) + " LINES",
                           [safe, g] { if (safe != nullptr) safe->setGridLines (g); } });
    prv::ui::showMenu ("GRID: HIGHLIGHT A LINE", std::move (items));
}

void PaulaEditor::setGridLines (int g)
{
    prv::ui::PatternEditor::setGridLines (g);
    const int now = prv::ui::PatternEditor::gridLines();
    blockPanel.setGridLines (now);
    pattern.repaint(); automation.repaint();
    setStatus ("GRID: A HIGHLIGHTED LINE EVERY " + juce::String (now) + " LINES (CLICK GRID FOR THE NEXT, RIGHT-CLICK TO PICK)");
}

void PaulaEditor::setCaptureQuantise (int q)
{
    prv::ui::PatternEditor::setCaptureQuantise (q);
    setStatus (q > 0 ? "QUANTISE: " + quantiseName (q) + " - LIVE RECORDING AND CAPTURE PUT NOTES ON THE NEAREST ONE, NO MXX"
                     : juce::String ("QUANTISE OFF: LIVE NOTES GO ON THE LINE PLAYING; CAPTURE KEEPS YOUR TIMING WITH MXX MICRO-MOVES"));
}

int PaulaEditor::captureNow()
{
    // CAPTURE: the latest take of what was played (MIDI keyboard, laptop keys) into the pattern
    auto& st = proc.editorState;
    { PaulaProcessor::InputNote in; while (proc.popMidiNote (in)) {} }   // (anything still on its way)
    std::vector<prv::CapturedNote> log;
    for (const auto& n : proc.captureLog)
    {
        prv::CapturedNote c;
        c.timeMs = n.timeMs; c.note = n.note; c.velocity = n.velocity; c.on = n.on; c.instrument = n.instrument;
        c.playing = n.pos.playing; c.seqPos = n.pos.seqPos; c.block = n.pos.block; c.line = n.pos.line; c.speed = n.pos.speed; c.pass = n.pos.pass;
        log.push_back (c);
    }
    if (log.empty()) { setStatus ("CAPTURE: NOTHING PLAYED YET - PLAY SOMETHING, THEN CAPTURE"); return 0; }
    std::vector<bool> offs ((size_t) prv::kMaxInstruments, false);
    for (int i = 0; i < prv::kMaxInstruments; ++i) offs[(size_t) i] = proc.song.instruments[(size_t) i].isPlugin();
    const auto res = prv::placeCapture (proc.song, log, st.block, st.line, st.track, proc.song.tempo, proc.song.speed, offs,
                                        prv::ui::PatternEditor::detectChords(), prv::ui::PatternEditor::recordNoteOffs(),
                                        prv::ui::PatternEditor::captureQuantise());
    int notes = 0;
    for (const auto& p : res.places) if (p.note != prv::kNoteOff) ++notes;
    if (res.places.empty())
    {
        setStatus ("CAPTURE: NO ROOM - " + juce::String (res.skipped) + " NOTES HAD NO FREE CELL");
        return 0;
    }
    proc.history.structure ("CAPTURE " + juce::String (notes) + " NOTES");
    proc.withLock ([&]
    {
        for (const auto& p : res.places)
        {
            auto& c = proc.song.blocks[(size_t) p.block].at (p.line, p.track);
            c.note = p.note; c.instr = p.instr;
            if (p.chordSlot != 0)
            {
                if (c.fx1Empty()) { c.cmd = prv::kCmdChord; c.param = p.chordSlot; }
                else if (c.fx2Empty()) { c.cmd2 = prv::kCmdChord; c.param2 = p.chordSlot; }
            }
            if (p.micro != 0)
            {
                const uint8_t m = prv::cmdLetter ('M');
                if (c.fx1Empty()) { c.cmd = m; c.param = p.micro; }
                else if (c.fx2Empty()) { c.cmd2 = m; c.param2 = p.micro; }
            }
        }
    });
    proc.captureLog.clear();
    st.block = res.firstBlock; st.line = res.firstLine;
    const int singles = notes - res.chords;
    juce::String what;
    if (singles > 0 || res.chords == 0) what << singles << (singles == 1 ? " NOTE" : " NOTES");
    if (res.chords > 0) what << (what.isEmpty() ? "" : " AND ") << res.chords << (res.chords == 1 ? " CHORD (#)" : " CHORDS (#)");
    setStatus ("CAPTURED " + what + " INTO BLOCK " + juce::String (res.firstBlock).paddedLeft ('0', 3)
               + " FROM LINE " + juce::String (res.firstLine).paddedLeft ('0', 3) + (res.played ? " (WHERE THEY WERE PLAYED)" : " (FROM THE CURSOR)")
               + (res.skipped > 0 ? " - " + juce::String (res.skipped) + " SKIPPED (NO FREE CELL)" : juce::String()));
    refreshAll();
    repaint();
    return notes;
}

void PaulaEditor::showMeterColourMenu (bool forSpectrum)
{
    // one colour for every level meter (pattern VU bars, L/R, mixer), another for the spectrum
    namespace meters = prv::ui::meters;
    juce::Component::SafePointer<PaulaEditor> safe (this);
    auto names = meters::names (forSpectrum);
    const bool styles = forSpectrum && spectrum.isModernStyle();   // (UI-2, D3: MUTATOR / POLAR draw bars or the line)
    if (styles) { names.add ("STYLE: BARS WITH PEAKS"); names.add ("STYLE: LINE"); }
    choice.show (*this, forSpectrum ? "SPECTRUM COLOUR" : "VU METER COLOUR", names, [safe, forSpectrum, styles] (int a)
    {
        if (safe == nullptr || a < 0) return;
        if (styles && a >= meters::count())
        {
            prv::ui::Spectrum::setBarsStyle (a == meters::count());
            safe->setStatus (a == meters::count() ? "SPECTRUM: BARS WITH PEAKS" : "SPECTRUM: LINE");
            safe->repaint();
            return;
        }
        if (forSpectrum) meters::setSpectrumChoice (a); else meters::setVuChoice (a);
        safe->setStatus ((forSpectrum ? "SPECTRUM: " : "VU METERS: ") + meters::names (forSpectrum)[a]
                         + (forSpectrum ? " - RIGHT-CLICK THE METERS FOR THEIR COLOUR" : " - RIGHT-CLICK THE SPECTRUM FOR ITS COLOUR"));
        safe->repaint();
    });
}

void PaulaEditor::toggleHelp()
{
    auto& st = proc.editorState;
    if (st.view == View::Help) { setView (helpReturn == View::Help ? View::Pattern : helpReturn); return; }
    helpReturn = st.view == View::Browser ? View::Pattern : st.view;
    setView (View::Help);
}

void PaulaEditor::setHoldKeys (bool on)
{
    proc.withLock ([&] { proc.player.setHoldKeys (on); });
    setStatus (on ? "HOLD KEYS ON: A NOTE STAYS ON AFTER ITS KEY COMES UP - PLAY IT AGAIN TO STOP IT (F4 TO TURN OFF)"
                  : "HOLD KEYS OFF (NOTES STOP WHEN THEIR KEYS COME UP)");
}

// (Test Build 4, issue #4) a hosted plug-in's own controls, moved in its window (the host hears them on the message thread
// only, so the player's envelopes and commands are never taken for a hand): the AUTOMATION list follows the control; with REC
// AUTO, EDIT and the song playing, each move is a point in that control's envelope, in the block playing. A control learned
// as a knob (V / J / L / Q / H / W) is recorded as its command by recordAutomation and is never written twice.
void PaulaEditor::recordPluginAutomation()
{
    const auto& st = proc.editorState;
    const bool on = st.recAuto && st.editMode && proc.player.isPlaying();
    // (PW.9, PB-034: Serum AU's slow presets) an Audio Unit reports EVERY control when its preset changes, a VST3 only those that moved - and an Audio
    // Unit's values are read from the plug-in one by one, a VST3's from JUCE's own copy. Each report made the AUTOMATION list again, two or three times
    // over, reading every control each time: some hundreds of controls squared, on the window's thread. Now a round of reports is worked through once:
    // the last value of each control, and the list follows one control at most
    const double t0 = juce::Time::getMillisecondCounterHiRes();
    auto& w = proc.pluginHost.paramWatch;
    const int reports = std::exchange (w.reports, 0), refreshes = std::exchange (w.refreshes, 0);
    const auto events = proc.pluginHost.takeParamEvents();
    std::map<const void*, int> targets;
    auto targetOf = [&] (const juce::AudioProcessor* p)
    {
        if (const auto it = targets.find (p); it != targets.end()) return it->second;
        int target = -1;
        for (int sl = 0; sl < prv::kTotalSlots && target < 0; ++sl)
            if (auto* fx = proc.pluginAt (sl)) if (&fx->instance() == p) target = sl;
        for (int i = 0; i < prv::kMaxInstruments && target < 0; ++i)
            if (auto* sy = proc.synthAt (i)) if (&sy->instance() == p) target = prv::kAutoInstrumentBase + i;
        return targets[p] = target;
    };
    int moved = 0; std::pair<int, int> last { -1, -1 }, held { -1, -1 };
    for (const auto& e : events)
    {
        if (e.index < 0) continue;
        const int target = targetOf (e.plugin);
        if (target < 0) continue;
        if (e.kind == 1) held = { target, e.index };
        if (e.kind != 0) continue;
        ++moved; last = { target, e.index };
        if (! on) continue;
        juce::String name;
        if (target >= prv::kAutoInstrumentBase) { if (auto* sy = proc.synthAt (target - prv::kAutoInstrumentBase)) name = juce::String (proc.song.instruments[(size_t) (target - prv::kAutoInstrumentBase)].pluginName) + ": " + prv::PluginHost::parameterName (sy->instance(), e.index); }
        else if (auto* fx = proc.pluginAt (target)) name = "SLOT " + juce::String (target) + ": " + prv::PluginHost::parameterName (fx->instance(), e.index);
        automation.recordPoint (target, e.index, e.value, name.toUpperCase());
    }
    // the list follows the control under the hand. Many at once are a preset, not a hand: then only one that was taken hold of
    constexpr int kManyControls = 8;
    if (moved > kManyControls) last = held;
    if (last.first >= 0) touchedControl (last.first, last.second);
    if (const double ms = juce::Time::getMillisecondCounterHiRes() - t0; moved > kManyControls || ms > 50.0)
    {
        lastBurst = { moved, reports, refreshes, ms };
        prv::Diagnostics::get().log ("PLUG-IN: " + juce::String (moved) + " CONTROLS CHANGED TOGETHER (" + juce::String (reports) + " REPORTS, " + juce::String (refreshes) + " REFRESHES): " + juce::String (ms, 1) + " MS HERE");
    }
    if (! on) automation.endRecordPass();
}

void PaulaEditor::showTouchedAutomationMenu()
{
    const int target = lastTouched.first, param = lastTouched.second;
    if (target < 0) { setStatus ("MOVE A CONTROL FIRST (ON A PAGE, OR IN A PLUG-IN'S WINDOW) - CMD+ALT+A THEN OFFERS ITS AUTOMATION"); return; }
    std::vector<prv::ui::MenuItem> items { { "AUTOMATE IT (DRAW ITS ENVELOPE)", [this, target, param] { automateControl (target, param); } } };
    for (auto& m : automation.laneMenuItems (target, param, [this, target, param] { automateControl (target, param); })) items.push_back (std::move (m));
    prv::ui::showMenu ("AUTOMATION: THE LAST CONTROL MOVED", std::move (items));
}

bool PaulaEditor::cancelLearning() { return synthPage.pluginParamList().cancelLearn() || mixer.pluginParamList().cancelLearn(); }

bool PaulaEditor::keyPressed (const juce::KeyPress& k)
{
    if (k.getKeyCode() == juce::KeyPress::escapeKey && cancelLearning()) return true;   // (PW.7, D3: Esc in Paula always cancels LEARN)
    // (Test Build 4, issue #3) Cmd+Alt+A: the last control moved - its automation's menu. The host's own fallback where a
    // plug-in's window keeps the right-click for itself (the host hears a plug-in window's keys first)
    if (k.getModifiers().isCommandDown() && k.getModifiers().isAltDown() && ! k.getModifiers().isShiftDown()
        && (k.getKeyCode() == 'A' || k.getKeyCode() == 'a'))
    {
        showTouchedAutomationMenu();
        return true;
    }
    // F2: FILL (held - the timer watches it); Shift+F2 latches it
    if (k.getKeyCode() == juce::KeyPress::F2Key)
    {
        if (k.getModifiers().isShiftDown()) setFillLatch (! fillLatched);
        return true;
    }
    // (v0.79) Tab on an instrument's pages: EDIT > EQ/FX > PARAMS > the pattern (Shift+Tab back); on the pattern, Tab
    // moves track as ever
    if (k.getKeyCode() == juce::KeyPress::tabKey && ! k.getModifiers().isCommandDown() && ! k.getModifiers().isAltDown()
        && cycleInstrumentPages (k.getModifiers().isShiftDown() ? -1 : 1))
        return true;
    // F4: HOLD KEYS - notes from the computer keys (and MIDI) stay on until played again
    if (k.getKeyCode() == juce::KeyPress::F4Key)
    {
        bool on = false;
        proc.withLock ([&] { on = proc.player.isHoldKeys(); });
        setHoldKeys (! on);
        return true;
    }
    // Cmd+K: the command palette
    if (k.getModifiers().isCommandDown() && ! k.getModifiers().isShiftDown() && (k.getKeyCode() == 'K' || k.getKeyCode() == 'k'))
    {
        showPalette();
        return true;
    }
    // HELP: F1 or Cmd+/ (Cmd+?)
    if (k.getKeyCode() == juce::KeyPress::F1Key
        || (k.getModifiers().isCommandDown() && (k.getKeyCode() == '/' || k.getKeyCode() == '?' || k.getTextCharacter() == '/' || k.getTextCharacter() == '?')))
    {
        toggleHelp();
        return true;
    }
    // [ ] octave down / up on every page that plays notes (and with a plug-in's window in front);
    // the pattern and the sample browser do their own, HELP's search keeps its typing
    {
        const auto mm = k.getModifiers();
        const auto tc = k.getTextCharacter();
        const auto v = proc.editorState.view;
        if (! mm.isCommandDown() && ! mm.isCtrlDown() && ! mm.isAltDown() && (tc == '[' || tc == ']')
            && v != View::Pattern && v != View::Browser && v != View::Help)
        {
            auto& st = proc.editorState;
            st.octave = juce::jlimit (0, 6, st.octave + (tc == ']' ? 1 : -1));
            octBox.setValue (st.octave);
            setStatus ("OCTAVE " + juce::String (st.octave) + " ([ DOWN, ] UP)");
            return true;
        }
    }
    // Space on every page: the song / block plays or stops (and any sample preview stops);
    // the pattern, HELP's search, the sample editor and CHORDS do their own first
    {
        const auto mm = k.getModifiers();
        const auto v = proc.editorState.view;
        const bool space = k.getKeyCode() == juce::KeyPress::spaceKey, ret = k.getKeyCode() == juce::KeyPress::returnKey;
        if (ret && ! mm.isAnyModifierKeyDown() && v == View::Mixer && ! keyFromPluginWindow && mixer.loadIntoEmpty()) return true;   // (PW.8 D: an empty insert is picked)
        if ((space || ret) && ! mm.isCommandDown() && ! mm.isCtrlDown() && ! mm.isAltDown()
            && v != View::Pattern && v != View::Help)
        {
            // (PG-011) Space: play / stop only; Return: play and record (EDIT on) / stop (EDIT off)
            const bool previewOnly = ! proc.player.isPlaying() && proc.previewPos.load() >= 0;
            sampleEditor.stop();
            proc.stopPreview();
            if (! previewOnly) pattern.togglePlayStop (mm.isShiftDown(), ret);
            refreshAll();
            setStatus (proc.player.isPlaying() ? (ret ? "PLAYING, RECORDING (RETURN STOPS IT)" : "PLAYING (SPACE STOPS IT)") : "STOPPED");
            return true;
        }
    }
    // window-wide shortcuts (pages pass on keys they don't use)
    const auto m = k.getModifiers();
    if (m.isCommandDown())
    {
        const auto ch = juce::CharacterFunctions::toLowerCase ((juce::juce_wchar) k.getKeyCode());
        // (Production Workflow item 21: the keys K1-K10, owner-approved as proposed 23 Dec 2026 - PW_WP1_SHORTCUT_AUDIT.md)
       #if JUCE_MAC
        const bool ctrlToo = m.isCtrlDown();   // (Ctrl+Cmd keys stay the system's / full screen's)
       #else
        const bool ctrlToo = false;            // (on a PC Cmd is Ctrl)
       #endif
        if (! m.isAltDown() && ! ctrlToo)
        {
            const bool shift = m.isShiftDown();
            const bool onPattern = proc.editorState.view == View::Pattern;
            if (! shift && ch == 'n') { newBtn.onClick(); return true; }                                   // K1 NEW (it asks first)
            if (! shift && ch == 'l')                                                                     // K2 LOOP on / off
            {
                const bool want = ! proc.editorState.loopOn;
                loopBtn.setToggleState (want, juce::dontSendNotification);
                loopBtn.onClick();
                if (proc.editorState.loopOn == want) setStatus (want ? "LOOP ON (CMD+L)" : "LOOP OFF (CMD+L)");   // (else LOOP's own reason - no loop marked - stays)
                return true;
            }
            if (shift && ch == 'd') { sequence.cloneInPlace(); refreshAll(); return true; }                // K3 CLONE IN PLACE
            if (! shift && ch == 'i')
            {
                if (onPattern) askChangeInstrument();
                else setStatus ("CHANGE INSTRUMENT (CMD+I) WORKS ON THE PATTERN'S NOTES: HOME FIRST");
                return true;
            }                // K4 CHANGE INSTRUMENT...
            if (shift && ch == 'f' && onPattern) { pattern.showFillMenu(); return true; }                 // K5 FILL...
            if (! shift && ch == 'j' && onPattern) { showConditionMenu(); return true; }                  // K6 CONDITION...
            if (shift && ch == 'u' && onPattern) { pattern.muteNotes(); refreshAll(); return true; }       // (item 24) MUTE / UNMUTE the notes
            if (shift && ch == 'i') { instruments.soloInstrument (proc.editorState.instrument, false); refreshAll(); return true; }   // K7 SOLO the selected instrument
            if (shift && (ch == 'm' || ch == 'o'))                                                       // K8 MUTE / SOLO the cursor's track
            {
                const int t = juce::jlimit (0, std::max (0, proc.song.numTracks - 1), proc.editorState.track);
                if (ch == 'm') mixer.toggleMute (t); else mixer.toggleSolo (t);
                refreshAll();
                setStatus ("TRACK " + juce::String (t + 1) + (ch == 'm' ? (proc.muteSolo.trackMute[t] ? " MUTED (CMD+SHIFT+M)" : " UNMUTED (CMD+SHIFT+M)")
                                                                 : (proc.muteSolo.trackSolo[t] ? " SOLO (CMD+SHIFT+O)" : " SOLO OFF (CMD+SHIFT+O)")));
                return true;
            }
            if (! shift && ch == '0') { sequence.arrangerBtn.onClick(); return true; }                     // K9 ARRANGER
            if (shift && (ch == '2' || k.getTextCharacter() == '@'))                                     // K10 MODULATION
            {
                setView (View::Mixer); mixer.showMods(); mixer.refresh(); resized();
                setStatus ("MODULATION (CMD+SHIFT+2)");
                return true;
            }
        }
        if (ch == 's') { if (m.isShiftDown()) saveSongAs(); else saveSong(); return true; }
        if (ch == 'o' && ! m.isShiftDown()) { openLoadPanel(); return true; }
        // (CHOPPAGE docked: its own UNDO / REDO, for everything in it)
        if ((ch == 'z' || ch == 'y') && proc.editorState.view == View::Synth && synthPage.dockedUndoKey (k)) return true;
        if (ch == 'z') { if (m.isShiftDown()) redoBtn.onClick(); else undoBtn.onClick(); return true; }
        if (ch == 'y') { redoBtn.onClick(); return true; }
        if (ch == '2') { mixerBtn.onClick(); return true; }
        if (ch == '1') { setView (View::Pattern); return true; }
       #if JUCE_MAC
        const bool fullScreenKeys = m.isCtrlDown();   // (Ctrl+Cmd+F stays full screen)
       #else
        const bool fullScreenKeys = false;
       #endif
        if (ch == 'f' && ! fullScreenKeys)
        {
            auto& st = proc.editorState;
            st.follow = ! st.follow;
            followBtn.setToggleState (st.follow, juce::dontSendNotification);
            setStatus (st.follow ? "FOLLOW ON - THE VIEW MOVES WITH PLAYBACK (CMD+F)" : "FOLLOW OFF (CMD+F)");
            refreshAll();
            return true;
        }
        if (ch == '3') { if (proc.editorState.view == View::Chords) chords.onClose(); else openChords(); return true; }
        if (ch == '4') { toggleSample(); return true; }
        if (ch == '5') { radioBtn.onClick(); return true; }   // INTERNET RADIO (again to go back)
        if (ch == '6') { openBreak(); return true; }          // the BREAK page (again to go back)
        if (ch == '7') { openLive(); return true; }           // LIVE MODE (again to go back)
        if (ch == '8') { openVisuals(); return true; }        // VISUALS (again to go back)
        if (ch == '9') { openTable(); return true; }          // (v0.99) the instrument's TABLE (again to go back)
        if (ch == 'r' && ! m.isShiftDown()) { captureNow(); return true; }
    }
    // (PB-002, Beta 3.1) a side section has the keyboard: what it didn't use stops here. It used to go on to the pattern,
    // where Delete took the note under the cursor. Space / Return still play and stop.
    if (auto* sec = keyFromPluginWindow ? nullptr : focusComponent())
    {
        const int code = k.getKeyCode();
        if (! m.isCommandDown() && ! m.isCtrlDown() && ! m.isAltDown() && proc.editorState.view == View::Pattern && code == juce::KeyPress::spaceKey)
        { pattern.togglePlayStop (m.isShiftDown(), false); refreshAll(); return true; }
        if (code == juce::KeyPress::escapeKey) { setFocusSection (PaulaProcessor::FocusSection::Page); return true; }
        if (! sec->hasKeyboardFocus (true)) return sec->keyPressed (k) || true;   // (the key landed on the window: it is the section's)
        if (! m.isCommandDown() && k.getTextCharacter() > 32)
            setStatus ("THE KEYBOARD IS IN THE " + juce::String (proc.editorState.focus == PaulaProcessor::FocusSection::Block ? "BLOCK SECTION" : proc.editorState.focus == PaulaProcessor::FocusSection::Arranger ? "ARRANGER" : "SEQUENCE LIST")
                       + " - CLICK THE PATTERN (OR PRESS RETURN / ESC) TO TYPE NOTES");
        return true;
    }
    // (PW.12) a plug-in's window in front while a side section was last clicked: the note keys play the instrument (the pattern takes no key then)
    if (keyFromPluginWindow && focusComponent() != nullptr && proc.editorState.view == View::Pattern) return instruments.playKey (k);
    // keys that land on the window (e.g. after clicking a button) go to the active view
    switch (proc.editorState.view)
    {
        case View::SampleEdit: return sampleEditor.keyPressed (k);
        case View::Browser:    return browser.keyPressed (k);
        case View::Engine:     return drumLab.isVisible() ? drumLab.keyPressed (k) : enginePage.keyPressed (k);
        case View::Params:     return params.keyPressed (k);
        case View::Synth:      return synthPage.keyPressed (k);
        case View::MidiOut:    return midiPage.keyPressed (k);
        case View::Arrange:    return arrange.keyPressed (k);
        case View::Mixer:      return mixer.keyPressed (k);
        case View::Help:       return help.keyPressed (k);
        case View::Chords:     return chords.keyPressed (k);
        case View::Sample:     return samplePage.keyPressed (k);
        case View::CvOut:      return cvPage.keyPressed (k);
        case View::CvSources:  return cvSources.keyPressed (k);
        case View::Radio:      return radioPage.keyPressed (k);
        // (PW-WP1, item 38: "each window needs its own focus") BREAK covers the pattern: the keys it doesn't use still reach the pattern
        // for playing notes, but never the pattern's cursor or editing keys - arrows, Page, Home / End, Delete, Backspace and Insert
        // moved the hidden cursor and took notes out of a pattern you couldn't see (found by the focus sweep)
        case View::Break:
        {
            if (breakPage.keyPressed (k)) return true;
            using KP = juce::KeyPress;
            for (int c : { KP::upKey, KP::downKey, KP::leftKey, KP::rightKey, KP::pageUpKey, KP::pageDownKey, KP::homeKey, KP::endKey,
                           KP::deleteKey, KP::backspaceKey, KP::insertKey })
                if (k.getKeyCode() == c) return true;   // (the BREAK page's: used up here)
            return pattern.keyPressed (k);
        }
        case View::Table:      return tablePage.keyPressed (k);
        case View::Live:       return livePage.keyPressed (k);
        case View::Visuals:    return visualsPage.keyPressed (k);
        case View::Matrix:     return matrix.keyPressed (k);
        case View::Storage:    return projects.page.keyPressed (k);
        default:               return pattern.keyPressed (k);
    }
}

// ---------------------------------------------------------------------------
// NEW (its key, the menu) always asks, as it always has: a key pressed by mistake closes nothing
void PaulaEditor::newSong()
{
    waitForSave(); finishPendingSave();
    if (proc.history.isDirty()) { guardUnsaved ("A NEW PROJECT", [this] { clearToNewSong(); }); return; }
    juce::Component::SafePointer<PaulaEditor> safe (this);
    prv::ui::Sheet::Content c; c.title = "START A NEW PROJECT?";
    c.lines.push_back ({ "Everything in this one is saved.", 20 });
    c.keys.push_back ({ "NEW PROJECT", [safe] { if (safe != nullptr) { safe->projects.sheet.close(); safe->clearToNewSong(); } }, true });
    c.keys.push_back ({ "CANCEL", [safe] { if (safe != nullptr) safe->projects.sheet.close(); }, false, true });
    projects.sheet.show (*this, std::move (c));
}

// (PW.15) every way of opening or making a project comes through here: with changes not saved, they are saved first, left behind, or nothing happens
void PaulaEditor::guardUnsaved (const juce::String& doing, std::function<void()> go)
{
    waitForSave(); finishPendingSave();
    if (! proc.history.isDirty()) { go(); return; }
    juce::Component::SafePointer<PaulaEditor> safe (this);
    prv::ui::Sheet::Content c; c.title = "THIS PROJECT HAS CHANGES YOU HAVEN'T SAVED";
    c.lines.push_back ({ doing + " CLOSES " + (proc.song.name.empty() ? juce::String ("THE UNTITLED PROJECT") : "\"" + juce::String (proc.song.name) + "\"") + ".", 20 });
    c.keys.push_back ({ "SAVE FIRST", [safe, go] { if (safe == nullptr) return; safe->projects.sheet.close(); safe->afterSave = go; safe->saveSong(); }, true });
    c.keys.push_back ({ "DON'T SAVE", [safe, go] { if (safe == nullptr) return; safe->projects.sheet.close(); go(); } });
    c.keys.push_back ({ "CANCEL", [safe] { if (safe != nullptr) safe->projects.sheet.close(); }, false, true });
    projects.sheet.show (*this, std::move (c));
}

void PaulaEditor::openLoadPanel()
{
    const auto times = juce::StringArray::fromLines (prv::prefs().getValue ("recentOpened")); std::vector<prv::ui::LoadPanel::Recent> all;
    for (const auto& p : recentPaths())
    {
        const juce::File f (p); juce::Time when = f.getLastModificationTime();   // (one from before the time was kept: when its file was last saved)
        for (const auto& t : times) if (t.fromFirstOccurrenceOf ("|", false, false) == p) when = juce::Time (t.getLargeIntValue());
        all.push_back ({ f, when });
    }
    loadPanel.show (*this, all);
}

// (v0.88) a blank canvas: no instruments, one empty block, the mixer as new, 125 BPM
void PaulaEditor::clearToNewSong()
{
    proc.withLock ([&] { proc.player.stop(); proc.player.jamAllOff(); });
    auto sHeld = std::make_unique<prv::Song>(); auto& s = *sHeld;   // (TB4: a Song is ~265 KB with the TABLE BANK - kept off the stack; macOS gives a thread 512 KB)
    s.chordsSaved = false;   // (the global chord set)
    s.newSongChoices();
    proc.replaceSong (std::move (s));
    auto& st = proc.editorState;
    st.block = 0; st.line = 0; st.seqPos = 0; st.track = 0; st.instrument = 0;
    st.currentFile = {}; knownFileTime = {}; knownFileSha = {};
    ++openToken;
    projects.closed();
    setStatus ("NEW SONG - A BLANK CANVAS");
    refreshAll();
    repaint();
}

juce::String PaulaEditor::songNameFor (const juce::File& f)
{
    return f.getFileNameWithoutExtension().toUpperCase().substring (0, 40);
}

void PaulaEditor::loadSong()
{
    auto& st = proc.editorState;
    juce::File start = prv::startFolder (st.lastFolder, "songFolder");
    chooser = std::make_unique<juce::FileChooser> ("Load a song or module", start, "*.prv;*.mod;*.med;*.mmd0;*.mmd1;*");
    juce::Component::SafePointer<PaulaEditor> safe (this);
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [safe] (const juce::FileChooser& fc)
    {
        if (safe == nullptr) return;
        const auto file = fc.getResult();
        if (! file.existsAsFile()) return;
        safe->guardUnsaved ("OPENING " + file.getFileNameWithoutExtension().toUpperCase(), [safe, file] { if (safe != nullptr) safe->openSong (file); });
    });
}

// (PW-WP3) reading a song - the file, its SHA-256, its project, the files it needs, its notes file - and putting it in are two steps: the
// menus read it on a worker (a cloud folder or a slow drive never holds the window), and anything that must have it now does both here
std::shared_ptr<PaulaEditor::ReadSong> PaulaEditor::readSongFile (const juce::File& file, const juce::File& from)
{
    auto r = std::make_shared<ReadSong>();
    r->file = file;
    r->song = std::make_unique<prv::Song>();   // (TB4: a Song is ~265 KB with the TABLE BANK - kept off the stack; macOS gives a thread 512 KB)
    r->time = file.getLastModificationTime();
    r->bytes = file.getSize();
    r->ok = prv::loadSongFile (file, *r->song, r->err, r->notes);
    if (! r->ok) return r;
    const auto& home = from != juce::File() ? from : file;
    if (home.hasFileExtension ("prv") && home.existsAsFile())
    {
        r->sha = prv::sha256Of (home);
        r->opened = prv::ui::ProjectControl::readWith (home, *r->song, from != juce::File());
    }
    return r;
}

bool PaulaEditor::loadSongFrom (const juce::File& file, const juce::File& recovered)
{
    waitForSave(); finishPendingSave();
    ++openToken;
    prv::Diagnostics::get().activity ("LOADING " + file.getFileName().toUpperCase());
    const auto r = readSongFile (file, recovered);
    return putIn (*r);
}

void PaulaEditor::openSong (const juce::File& file)
{
    waitForSave(); finishPendingSave();
    prv::Diagnostics::get().activity ("LOADING " + file.getFileName().toUpperCase());
    setStatus ("OPENING " + file.getFileName().toUpperCase() + "...");
    const int token = ++openToken;
    juce::Component::SafePointer<PaulaEditor> safe (this);
    // (its own thread, let go: a file that never comes - a drive or a cloud service not answering - keeps nothing else waiting)
    struct Reader : juce::Thread
    {
        Reader() : juce::Thread ("PRV OPEN", 8 << 20) {}
        std::function<void()> fn;
        void run() override { fn(); juce::MessageManager::callAsync ([this] { waitForThreadToExit (-1); delete this; }); }
    };
    auto* t = new Reader();
    t->fn = [safe, file, token]
    {
        auto r = readSongFile (file, {});
        juce::MessageManager::callAsync ([safe, r, token]
        {
            if (safe == nullptr || token != safe->openToken) return;   // (STOP WAITING, or something else was opened)
            if (safe->projects.sheet.isShowing ("OPENING")) safe->projects.sheet.close();
            safe->waitForSave(); safe->finishPendingSave();
            safe->putIn (*r);
        });
    };
    t->startThread();
    juce::Timer::callAfterDelay (500, [safe, file, token]
    {
        if (safe == nullptr || token != safe->openToken || ! safe->opening (token)) return;
        prv::ui::Sheet::Content c;
        c.title = "OPENING";
        c.lines.push_back ({ file.getFileName(), 22 });
        c.lines.push_back ({ "The song you have open plays on, and stays until this one is ready. A large song, or one still coming down from a cloud folder, takes a while.", 19 });
        c.keys.push_back ({ "STOP WAITING", [safe] { if (safe != nullptr) { ++safe->openToken; safe->projects.sheet.close(); safe->setStatus ("NOT OPENED: THE SONG THAT WAS OPEN IS STILL HERE"); } }, false, true });
        c.onEscape = c.keys[0].fn;
        safe->projects.sheet.show (*safe, std::move (c));
    });
}

bool PaulaEditor::putIn (ReadSong& r)
{
    openDone = openToken;
    const auto& file = r.file;
    auto& s = *r.song;
    auto& notes = r.notes;
    prv::rememberFolder (proc.editorState.lastFolder, "songFolder", file.getParentDirectory());
    if (! r.ok)
    {
        // (a shared folder may still be bringing it over from the other computer)
        const auto shared = sharedFolder();
        const bool syncing = shared != juce::File() && file.isAChildOf (shared);
        prv::Diagnostics::get().log ("LOAD FAILED: " + file.getFullPathName() + ": " + r.err);
        setStatus ("ERROR: " + r.err + (syncing ? " - IF IT WAS JUST SAVED ON THE OTHER COMPUTER, IT MAY STILL BE SYNCING: TRY AGAIN IN A MOMENT" : juce::String()));
        return false;
    }
    if (s.chordsLegacy || s.chordsSaved) notes.add (proc.chordReport (s));
    if (! s.loadNote.empty()) notes.add (juce::String (s.loadNote));   // (v43: optional data left out - said, never quietly)
    if (file.hasFileExtension ("prv")) s.name = songNameFor (file).toStdString();   // (a MOD keeps its own name)
    const bool incomplete = s.incompleteFile;   // (NEW-020: opened as an unsaved song - SAVE asks for a name)
    if (incomplete) prv::Diagnostics::get().log ("LOADED AN INCOMPLETE FILE (ENDS EARLY), OPEN AS UNSAVED: " + file.getFullPathName());
    if (incomplete) r.opened = nullptr;
    projects.goingIn (r.opened);   // (before the song: the files it needs are looked up as its instruments are made)
    proc.replaceSong (std::move (s));
    auto& st2 = proc.editorState;
    st2.block = proc.song.safeBlock (proc.song.sequence[0]); st2.line = 0; st2.seqPos = 0; st2.track = 0;
    st2.currentFile = prv::fileToBindAfterOpen (file, proc.song);
    knownFileTime = r.time; knownFileSha = r.sha;
    notes.addArray (projects.isIn (r.opened));
    prv::Diagnostics::get().log ("LOADED " + file.getFullPathName() + " (" + juce::String (r.bytes / 1048576.0, 1) + " MB)");
    rememberRecent (file);   // (Recent Projects)
    setStatus ("LOADED " + file.getFileName() + (notes.isEmpty() ? juce::String() : "  -  " + notes.joinIntoString ("  ")));
    refreshAll();
    repaint();
    return true;
}

void PaulaEditor::startAutosave()
{
    autosave = std::make_unique<prv::Autosave> (proc);
    autosave->enabled = prv::prefs().getBoolValue ("autosaveOn", true);   // (PF-019)
    if (! autosave->startSession()) return;
    // the last session didn't end cleanly: offer its autosave back (NEW-013: labelled when an earlier session wrote it).
    // No autosave is written until this is answered, so nothing offered here can be replaced meanwhile.
    autosave->hold = true;
    const auto all = autosave->candidates();
    if (all.empty()) { autosave->hold = false; return; }
    const auto label = prv::recoveryLabel (all.front());
    juce::Component::SafePointer<PaulaEditor> safe (this);
    juce::Timer::callAfterDelay (500, [safe, label]
    {
        if (safe == nullptr) return;
        safe->choice.show (*safe, "TWISTED TRACKER DIDN'T CLOSE PROPERLY LAST TIME",
                           { label, "START AS NORMAL (THE AUTOSAVE IS KEPT UNTIL THE NEXT ONE)" },
                           [safe] (int a)
                           {
                               if (safe == nullptr) return;
                               if (a == 0) safe->recoverAutosave();
                               else if (safe->autosave != nullptr) safe->autosave->hold = false;
                           });
    });
}

// (Beta 3.1, PF-019) AUTOSAVE ON / OFF: kept with the app's settings, said in the title for as long as it is off
bool PaulaEditor::autosaveOn() const { return autosave != nullptr ? autosave->enabled : prv::prefs().getBoolValue ("autosaveOn", true); }
void PaulaEditor::setAutosaveOn (bool on)
{
    prv::prefs().setValue ("autosaveOn", on);
    if (autosave != nullptr) autosave->enabled = on;
    setStatus (on ? "AUTOSAVE ON: A COPY OF THE SONG EVERY 2 MINUTES WHILE IT CHANGES, OFFERED BACK AFTER A CRASH"
                  : "AUTOSAVE OFF: NO COPIES ARE WRITTEN UNTIL IT IS SWITCHED ON AGAIN (THE TITLE SAYS SO) - SAVE OFTEN. THE LAST COPY ALREADY WRITTEN IS KEPT");
    repaint();
}

// (Beta 3.1, PF-021 / PF-022) NOTES: the song's own, or the feedback notes kept for every song
void PaulaEditor::openNotes (bool feedback)
{
    if (notes.isOpen() && notes.showingFeedback() == feedback) { notes.close(); return; }
    if (auto* page = pageComponent()) notes.setBounds (notesArea (*page));
    notes.open (feedback);
}

void PaulaEditor::endAutosave()
{
    if (autosave != nullptr) autosave->endSession();
}

bool PaulaEditor::recoverAutosave (int which)
{
    const auto all = autosave != nullptr ? autosave->candidates() : std::vector<prv::RecoveryCandidate> {};
    if (which < 0 || which >= (int) all.size()) { setStatus ("NO AUTOSAVE TO RECOVER"); if (autosave != nullptr) autosave->hold = false; return false; }
    const auto c = all[(size_t) which];
    if (! loadSongFrom (c.file, juce::File::isAbsolutePath (c.from) ? juce::File (c.from) : juce::File()))
    {
        // (NEW-012) the newest didn't load: offer the one before it, if there is one
        if (which + 1 < (int) all.size())
        {
            const auto next = prv::recoveryLabel (all[(size_t) which + 1]);
            juce::Component::SafePointer<PaulaEditor> safe (this);
            choice.show (*this, "THE AUTOSAVE COULDN'T BE LOADED", { next, "START AS NORMAL (BOTH AUTOSAVES ARE KEPT)" },
                         [safe, which] (int a)
                         {
                             if (safe == nullptr) return;
                             if (a == 0) safe->recoverAutosave (which + 1);
                             else if (safe->autosave != nullptr) safe->autosave->hold = false;
                         });
        }
        else if (autosave != nullptr) autosave->hold = false;
        return false;
    }
    // back as the song it was: its own file (if it had one), with changes not saved there yet
    auto& st = proc.editorState;
    st.currentFile = prv::fileToBindAfterRecovery (c.from, proc.song);   // (NEW-020: a cut-short autosave stays unsaved)
    proc.withLock ([&] { proc.song.name = c.from.isNotEmpty() ? songNameFor (juce::File (c.from)).toStdString() : std::string(); });
    if (juce::File::isAbsolutePath (c.from)) { knownFileTime = juce::File (c.from).getLastModificationTime(); knownFileSha = {}; }   // (PW.15: not the last song's)
    proc.history.markChanged();
    autosave->hold = false;
    autosave->tick (true);   // (and that's the new autosave)
    setStatus ("RECOVERED THE " + juce::String (c.spare ? "EARLIER " : "") + "AUTOSAVE FROM " + c.when.formatted ("%H:%M").toUpperCase()
               + (c.earlierSession ? " (AN EARLIER SESSION)" : "")
               + (proc.song.incompleteFile ? " - IT ENDS EARLY, SO IT IS OPEN AS AN UNSAVED SONG: USE SAVE AS" : " - SAVE IT TO KEEP IT"));
    refreshAll();
    return true;
}

bool PaulaEditor::writeSongTo (const juce::File& file, bool checkChanged)
{
    // (PW.15, NEW-112) saving the song that is open never asks. If something else has written its file since this app last read or wrote it - seen as it is saved, by what it holds
    // (PW-WP3, R01: a date alone neither proves a change nor rules one out) - that version is kept aside first, and the status line says where
    const bool ours = proc.editorState.currentFile == file.getFullPathName();
    saveTries = 0;
    startSaving (file, checkChanged && ours ? Changed::Look : Changed::Ignore);
    return true;
}

juce::File PaulaEditor::keptAsideFolder() { return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Paula's Revenge").getChildFile ("Kept before saving"); }

void PaulaEditor::askNameTaken (const juce::File& file, std::function<void()> overwrite)
{
    juce::Component::SafePointer<PaulaEditor> safe (this);
    prv::ui::Sheet::Content c; c.title = "A FILE WITH THIS NAME ALREADY EXISTS.";
    c.lines.push_back ({ file.getFileName(), 21 }); c.lines.push_back ({ "In " + file.getParentDirectory().getFullPathName(), 17, prv::ui::boardcol::soft });
    c.onEscape = [safe] { if (safe != nullptr) { safe->projects.sheet.close(); safe->afterSave = nullptr; safe->setStatus ("NOT SAVED: NOTHING WAS REPLACED"); } };
    c.keys.push_back ({ "OVERWRITE", [safe, overwrite] { if (safe != nullptr) { safe->projects.sheet.close(); overwrite(); } } });
    c.keys.push_back ({ "RENAME / SAVE AS", [safe, file] { if (safe != nullptr) { safe->projects.sheet.close(); safe->saveSongAs ({}, file.getParentDirectory().getNonexistentChildFile (file.getFileNameWithoutExtension(), ".prv", false)); } }, true });
    c.keys.push_back ({ "CANCEL", c.onEscape, false, true });
    projects.sheet.show (*this, std::move (c));
}

bool PaulaEditor::sameBytes (const juce::File& a, const juce::File& b)
{
    if (! a.existsAsFile() || ! b.existsAsFile() || a.getSize() != b.getSize()) return false;
    juce::FileInputStream ia (a), ib (b);
    if (! ia.openedOk() || ! ib.openedOk()) return false;
    constexpr int kChunk = 1 << 20;
    juce::HeapBlock<char> ba (kChunk), bb (kChunk);
    for (;;)
    {
        const int na = ia.read (ba.get(), kChunk), nb = ib.read (bb.get(), kChunk);
        if (na != nb || na < 0) return false;
        if (na == 0) return ia.isExhausted() && ib.isExhausted();
        if (std::memcmp (ba.get(), bb.get(), (size_t) na) != 0) return false;
    }
}

// what a song file needs of the app that opens it (prv::songFileLevel): remembered for the file last opened or saved, so an ordinary save reads nothing
int PaulaEditor::levelOf (const juce::File& file)
{
    if (levelKnown.file == file && levelKnown.size == file.getSize() && levelKnown.time == file.getLastModificationTime()) return levelKnown.level;
    noteLevel (file, prv::songFileLevel (file));
    return levelKnown.level;
}
void PaulaEditor::noteLevel (const juce::File& file, int level) { levelKnown = { file, file.getSize(), file.getLastModificationTime(), level }; }

void PaulaEditor::startSaving (const juce::File& file, Changed changed)
{
    waitForSave(); finishPendingSave();
    // (Beta 3) a song with track names is written as file version 38, which Beta 1 and Beta 2 refuse. The first time such a
    // save would replace a file those betas can open, that file is kept beside it, untouched, under another name.
    // (Beta 3.1) the same for a song with notes: file version 39, which Beta 3 refuses too.
    // (Production Workflow item 30) and for a song that remembers where its samples came from: v43, which Test Build 6 and earlier refuse.
    // (CP7 review s2B) the older file is never replaced unless that copy was made and checked: when it can't be (a failed copy, no
    // permission, the storage gone), nothing is saved over it - SAVE AS (another name) is the way on
    newerFormatNote.clear();
    proc.withLock ([&] { prv::fxid::ensure (proc.song); });   // (mixer stage 1: every effect and target with its id before it is written)
    int now = 0; juce::String why, keepAs;
    if (proc.song.needsV43())
    {
        now = 43;
        const bool sources = std::any_of (proc.song.instruments.begin(), proc.song.instruments.end(), [] (const prv::Instrument& in) { return ! in.sourcePath.empty(); });
        // (PW.9, review E01) what a file needs, not its number: PW.8 writes v43 too, and refuses these. Named first, as the newest builds that can't
        // open it are the ones to know about (a song with groups as well: PW.8 and earlier take in Test Build 6)
        const bool fades = proc.song.fades().first > 0, throws = proc.song.reverbThrows() > 0;
        if (proc.song.usesNoteRelease()) { now = prv::kSongLevelPw15; why = " - NOTE RELEASE IS ON IN IT: THIS FILE WON'T OPEN IN PW.14 OR EARLIER"; keepAs = " (before note release)"; }
        else if (proc.song.usesPlayChoices()) { now = prv::kSongLevelPw14; why = juce::String (" - ") + (proc.song.antiClick != 0 ? "ANTI-CLICK" : "8CH GRIT'S SHUT TRACKS CORRECTED") + " IS ON IN IT: THIS FILE WON'T OPEN IN PW.13 OR EARLIER"; keepAs = " (before how it is played)"; }
        else if (proc.song.usesDrumLab()) { now = prv::songLevel (proc.song); why = prv::songLevel (proc.song) == prv::kSongLevelPw13 && ! proc.song.usesDrumLabPw13() ? " - ITS LATE NOTES (GROOVE, MXX) KEEP THEIR CXX: THIS FILE WON'T OPEN IN PW.12 OR EARLIER" : proc.song.usesDrumLabPw13() ? " - ITS DRUM LAB FOLLOWS THE GROOVE, OR HAS A ROLL OF MORE THAN 6 HITS, OF A NEW LENGTH, OR THAT FADES: THIS FILE WON'T OPEN IN PW.12 OR EARLIER" : proc.song.usesDrumLabPw12() ? " - ITS DRUM LAB HAS A ONE-BAR PATTERN, A LONG ROLL OR LANE ROLES: THIS FILE WON'T OPEN IN PW.11 OR EARLIER" : " - IT HAS A TWISTED DRUM LAB: THIS FILE WON'T OPEN IN PW.10 OR EARLIER"; keepAs = " (before Drum Lab)"; }
        else if (! proc.song.lateLevelLegacy && proc.song.usesLateLevel()) { now = prv::kSongLevelPw13; why = " - ITS LATE NOTES (GROOVE, MXX) KEEP THEIR CXX: THIS FILE WON'T OPEN IN PW.12 OR EARLIER"; keepAs = " (before late notes' volume)"; }
        else if (! proc.song.noteTimingLegacy && proc.song.usesNoteTiming()) { now = prv::kSongLevelPw11; why = " - IT HAS LATE, EARLY OR DELAYED NOTES IN THE CORRECTED TIMING: THIS FILE WON'T OPEN IN PW.10 OR EARLIER"; keepAs = " (before note timing)"; }
        else if (fades || throws)
        {
            now = prv::kSongLevelPw9;
            why = " - IT USES " + juce::String (fades && throws ? "FADE OUT (E3 / EF) AND REVERB THROW (%)" : fades ? "FADE OUT (E3 / EF)" : "REVERB THROW (%)") + ": THIS FILE WON'T OPEN IN PW.8 OR EARLIER";
            keepAs = fades ? " (before fades)" : " (before reverb throws)";
        }
        else if (sources) { why = " - IT REMEMBERS WHERE ITS SAMPLES CAME FROM: THIS FILE WON'T OPEN IN TEST BUILD 6 OR EARLIER"; keepAs = " (before sample folders)"; }
        else if (proc.song.mixer.routingUsed()) { why = " - IT USES MIXER GROUPS: THIS FILE WON'T OPEN IN TEST BUILD 6 OR EARLIER"; keepAs = " (before groups)"; }
        else if (proc.song.mixer.usesNewInserts()) { why = " - IT USES MORE INSERTS (4-8 ON A CHANNEL, A GROUP'S, AN INSTRUMENT'S 4TH): THIS FILE WON'T OPEN IN TEST BUILD 6 OR EARLIER"; keepAs = " (before more inserts)"; }
        else if (proc.song.usesModLinkTargets()) { why = " - ITS MODULATORS MOVE EACH OTHER (OR A KNOB / LANE MOVES ONE): THIS FILE WON'T OPEN IN TEST BUILD 6 OR EARLIER"; keepAs = " (before modulator links)"; }
        else if ((proc.song.gritShut || proc.song.noteRelease) && proc.song.fxIdsLegacy()) { why = " - THIS FILE WON'T OPEN IN TEST BUILD 6 OR EARLIER"; keepAs = " (before how it is played)"; }
        else { why = " - AN EFFECT WAS MOVED, OR ONE'S AUTOMATION IS KEPT APART FROM A NEW ONE: THIS FILE WON'T OPEN IN TEST BUILD 6 OR EARLIER"; keepAs = " (before effect ids)"; }
    }
    else if (proc.song.hasNotes()) { now = 39; why = " - IT HAS SONG NOTES: THIS FILE WON'T OPEN IN BETA 1, 2 OR 3"; keepAs = " (before notes)"; }
    else if (proc.song.hasTrackNames()) { now = 38; why = " - IT HAS TRACK NAMES: THIS FILE WON'T OPEN IN BETA 1 OR BETA 2"; keepAs = " (before track names)"; }
    if (now > 0)
    {
        newerFormatNote = why;
        const int was = file.existsAsFile() ? prv::songFileVersion (file) : 0;
        // (a v43 file can hold what PW.8 reads or what only PW.9 does: looked at only when this save needs the second)
        const int level = was == 43 && now > 43 ? levelOf (file) : was;
        if (was > 0 && level < now)
        {
            const auto keep = file.getParentDirectory().getNonexistentChildFile (file.getFileNameWithoutExtension() + keepAs, ".prv", false);
            // (copied and checked here on the message thread with no audio lock held: the sound never waits for the disk)
            const bool injected = backupFaultHook() && backupFaultHook() (keep);
            const bool copied = ! injected && file.copyFileTo (keep);
            if (copied && backupTamperHook()) backupTamperHook() (keep);
            // (CP8 review C: checked byte for byte against the original - a size and a version alone can't tell a damaged copy - and still
            // the older version)
            const bool identical = copied && keep.existsAsFile() && sameBytes (file, keep);
            const bool kept = identical && prv::songFileVersion (keep) == was;
            if (! kept)
            {
                if (keep.existsAsFile()) keep.deleteFile();   // (a part-copy or a damaged one is not a backup)
                prv::Diagnostics::get().log ("SAVE STOPPED: " + juce::String (copied ? "THE COPY OF " : "COULDN'T COPY ") + file.getFullPathName() + " AS " + keep.getFileName()
                                             + (copied ? " DIDN'T MATCH IT" : ""));
                lastSaveOk = false;
                setStatus ("NOT SAVED: " + file.getFileName().toUpperCase() + (was < 43 ? " IS IN AN OLDER FORMAT AND " : " STILL OPENS IN PW.8, THIS SAVE WOULDN'T, AND ")
                           + (copied ? juce::String ("ITS COPY DIDN'T MATCH IT BYTE FOR BYTE (THE DISK OR THE DRIVE MAY BE FAILING)")
                                     : juce::String ("ITS COPY COULDN'T BE MADE (NO PERMISSION, NO ROOM, OR THE DRIVE IS GONE)"))
                           + " - THE FILE IS UNCHANGED. USE SAVE AS TO SAVE UNDER ANOTHER NAME OR ON ANOTHER DRIVE");
                return;
            }
            newerFormatNote << "; THE FILE AS IT WAS IS KEPT AS " << keep.getFileName().toUpperCase();
        }
    }
    // the song is called what its file is called
    proc.withLock ([&] { proc.song.name = songNameFor (file).toStdString(); });
    proc.capturePluginStates();
    // a copy, taken here without the lock: this is the only thread that changes the song, and
    // the music keeps playing; packing and writing it happen in the background
    const double t0 = juce::Time::getMillisecondCounterHiRes();
    auto copy = std::make_shared<prv::Song> (proc.song);
    proc.prepareSampleSources (*copy, file);   // (item 30: each sample's origin, also from the song's folder)
    const auto id = proc.history.changeId();
    auto extras = projects.extrasFor (file);   // (PW-WP3: its project, its notes file, BACKUPS)
    const auto known = knownFileSha; const auto knownTime = knownFileTime;
    saving = true;
    lastSaveOk = false;
    prv::Diagnostics::get().activity ("SAVING " + file.getFileName().toUpperCase());
    setStatus ("SAVING " + file.getFileName().toUpperCase() + "...");
    juce::Component::SafePointer<PaulaEditor> safe (this);
    saveThread = std::thread ([copy, file, safe, id, t0, extras, changed, known, knownTime]
    {
        // (NEW-019) written next to it, read back, then put in its place in one rename: never half a song, and a failed
        // save never deletes the song it was replacing (prv::saveSongFile, AutosaveFile.h)
        SaveResult r { false, file, id, 0.0, 0, {} };
        r.extras = extras;
        r.level = prv::songLevel (*copy);
        // (PW-WP3, R01) is the file still the one this app read or wrote? By its SHA-256; when what it held isn't known, by its date
        auto isKnown = [&] { return ! file.exists() || (known.isNotEmpty() ? prv::sha256Of (file) == known : knownTime != juce::Time() && file.getLastModificationTime() <= knownTime + juce::RelativeTime::seconds (2)); };
        bool go = true;
        juce::String held;       // what the file held when it was looked at here
        if (changed == Changed::Look && ! isKnown())
        {
const auto aside = keptAsideFolder(); aside.createDirectory(); const auto keep = aside.getNonexistentChildFile (file.getFileNameWithoutExtension() + " " + juce::Time::getCurrentTime().formatted ("%Y-%m-%d %H-%M"), ".prv", false);
            if (prv::filesafe::copyNew (file, keep, r.why, {}, &held)) { if (known.isNotEmpty() || knownTime != juce::Time()) r.keptOther = keep.getFileName(); }   // (never read or written by this app that it knows of: kept all the same, but not called changed)
            else { r.why = "ITS FILE WAS CHANGED OUTSIDE, AND THAT VERSION COULDN'T BE KEPT FIRST (" + r.why + "): NOTHING WAS SAVED. USE SAVE AS"; go = false; }
        }
        if (go)
        {
            prv::beforeSongSave (*extras);
            // looked at once more just before it is put in place: packing and checking a large song takes a while
            const auto size = file.getSize(); const auto time = file.getLastModificationTime(); const bool was = file.existsAsFile();
            auto lastLook = [&]() -> juce::String
            {
                if (changed == Changed::Ignore) return {};
                if (file.existsAsFile() == was && file.getSize() == size && file.getLastModificationTime() == time) return {};
                if (held.isNotEmpty() ? prv::sha256Of (file) == held : isKnown()) return {};
                r.changed = true;
                return "IT WAS CHANGED WHILE IT WAS BEING SAVED";
            };
            r.ok = prv::saveSongFile (*copy, file, r.why, nullptr, lastLook);
        }
        if (r.ok)
        {
            r.bytes = (size_t) file.getSize();
            r.sha = prv::sha256Of (file);
            prv::afterSongSave (*extras, *copy, file);
        }
        r.ms = juce::Time::getMillisecondCounterHiRes() - t0;
        if (auto* ed = safe.getComponent())   // (the window joins this thread before it goes)
        {
            std::lock_guard<std::mutex> l (ed->saveMutex);
            ed->pendingSave = std::move (r);
        }
        juce::MessageManager::callAsync ([safe] { if (safe != nullptr) safe->finishPendingSave(); });
    });
}

void PaulaEditor::finishPendingSave()
{
    std::optional<SaveResult> r;
    {
        std::lock_guard<std::mutex> l (saveMutex);
        r.swap (pendingSave);
    }
    if (r) saveFinished (*r);
}

void PaulaEditor::waitForSave()
{
    if (saveThread.joinable()) saveThread.join();
}

void PaulaEditor::saveFinished (const SaveResult& r)
{
    const bool ok = r.ok; const auto& file = r.file; const auto changeId = r.id; const double ms = r.ms; const size_t bytes = r.bytes; const auto& why = r.why;
    saving = false;
    lastSaveOk = ok;
    if (r.changed)
    {
        // (written by something else in the very moment it was being saved: that version is kept too, and it is saved again)
        prv::Diagnostics::get().log ("SAVE: " + file.getFullPathName() + " WAS CHANGED BY SOMETHING ELSE WHILE IT WAS BEING SAVED");
        if (++saveTries <= 2) { startSaving (file, Changed::Look); return; }
        afterSave = nullptr; setStatus ("NOT SAVED: SOMETHING ELSE KEEPS WRITING " + file.getFileName().toUpperCase() + " - USE SAVE AS");
        return;
    }
    prv::Diagnostics::get().log ((ok ? "SAVED " : "SAVE FAILED: ") + file.getFullPathName() + " (" + juce::String (bytes / 1048576.0, 1) + " MB, "
                                  + juce::String (juce::roundToInt (ms)) + " MS)" + (ok ? juce::String() : ": " + why));
    if (! ok)
    {
        afterSave = nullptr;
        setStatus ("ERROR: " + (why.isNotEmpty() ? why : "COULDN'T WRITE " + file.getFullPathName()));
        return;
    }
    auto& st = proc.editorState;
    st.currentFile = file.getFullPathName();
    knownFileTime = file.getLastModificationTime(); knownFileSha = r.sha;
    noteLevel (file, r.level);
    prv::rememberFolder (st.lastFolder, "songFolder", file.getParentDirectory());
    proc.history.markSavedAt (changeId);
    const auto more = projects.saved (file, r.extras);
    rememberRecent (file);   // (Recent Projects)
    if (proc.song.name != songNameFor (file).toStdString()) proc.withLock ([&] { proc.song.name = songNameFor (file).toStdString(); });
    const auto shared = sharedSongsFolder();
    setStatus ("SAVED " + file.getFileName() + (shared != juce::File() && file.isAChildOf (shared) ? " IN THE SHARED FOLDER" : " IN " + file.getParentDirectory().getFullPathName())
               + (r.keptOther.isNotEmpty() ? " - ITS FILE HAD BEEN CHANGED OUTSIDE: THAT VERSION IS KEPT (" + r.keptOther.toUpperCase() + ")" : juce::String()) + (more.isNotEmpty() ? " - " + more : juce::String()) + newerFormatNote);
    refreshAll();
    repaint();
    if (auto next = std::move (afterSave)) { afterSave = nullptr; next(); }
}

bool PaulaEditor::saveSongDirect()
{
    const auto& path = proc.editorState.currentFile;
    if (path.isEmpty() || ! juce::File::isAbsolutePath (path)) return false;
    const juce::File file (path);
    // (PW-WP3, D-item 6) its drive or folder isn't there: said and asked - never saved somewhere else instead
    if (projects.notThere (file).isNotEmpty()) { projects.askNotThere (file); return true; }
    return writeSongTo (file);
}

// (PW-WP3 item 6) where a file window starts: the place the user set, when it is there; else as it always did
juce::File PaulaEditor::placeOr (prv::storage::Place p, const juce::File& usual) { juce::String said; const auto f = prv::storage::startAt (p, usual, said); if (said.isNotEmpty()) setStatus (said); return f; }
juce::File PaulaEditor::exportsFolder (const juce::File& usual)
{
    // (the place set for exports alone; else the project's own Exports; else the DEFAULT FOLDER's)
    if (prv::storage::ownChoice (prv::storage::Place::Exports) != juce::File()) return placeOr (prv::storage::Place::Exports, usual);
    if (projects.isProject()) { const auto e = projects.current().folder.getChildFile ("Exports"); if (e.isDirectory()) return e; }
    return placeOr (prv::storage::Place::Exports, usual);
}

void PaulaEditor::openStorage (prv::ui::StoragePage::Tab t)
{
    setView (View::Storage);
    projects.page.open (t);
    setStatus ("STORAGE: WHERE FILES GO, THIS SONG'S PROJECT FOLDER, AND ITS ARCHIVE - ESC OR CLOSE GOES BACK");
}

void PaulaEditor::saveSong()
{
    // straight to the song's file; the first save asks for a name
    if (! saveSongDirect()) saveSongAs();
}

// ---------------------------------------------------------------------------- SHARED FOLDER
juce::File PaulaEditor::sharedFolder()
{
    const auto p = prv::prefs().getValue ("sharedFolder");
    return p.isNotEmpty() && juce::File::isAbsolutePath (p) ? juce::File (p) : juce::File();
}

juce::File PaulaEditor::sharedSongsFolder()
{
    const auto f = sharedFolder();
    return f == juce::File() ? juce::File() : f.getChildFile ("Paula's Revenge").getChildFile ("Songs");
}

juce::Array<juce::File> PaulaEditor::sharedFolderCandidates()
{
    juce::Array<juce::File> out;
    const auto home = juce::File::getSpecialLocation (juce::File::userHomeDirectory);
    auto add = [&] (const juce::File& f) { if (f.isDirectory() && ! out.contains (f)) out.add (f); };
    // Dropbox says where it is in its info.json
    for (auto info : { home.getChildFile (".dropbox/info.json"),
                       juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Dropbox/info.json"),
                       juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getSiblingFile ("Local").getChildFile ("Dropbox/info.json") })
    {
        const auto v = juce::JSON::parse (info);
        for (auto kind : { "personal", "business" })
            if (v[kind].isObject()) add (juce::File (v[kind]["path"].toString()));
    }
    add (home.getChildFile ("Dropbox"));
    // macOS File Provider folders (Dropbox, OneDrive, Google Drive) and iCloud Drive
    const auto cloud = home.getChildFile ("Library/CloudStorage");
    if (cloud.isDirectory())
        for (const auto& f : cloud.findChildFiles (juce::File::findDirectories, false))
        {
            const auto n = f.getFileName();
            if (n.startsWith ("Dropbox") || n.startsWith ("OneDrive")) add (f);
            if (n.startsWith ("GoogleDrive")) add (f.getChildFile ("My Drive"));
        }
    add (home.getChildFile ("Library/Mobile Documents/com~apple~CloudDocs"));
    // Windows
    for (const auto& f : home.findChildFiles (juce::File::findDirectories, false, "OneDrive*")) add (f);
    add (home.getChildFile ("iCloudDrive"));
    return out;
}

bool PaulaEditor::setSharedFolder (const juce::File& f)
{
    if (f == juce::File())
    {
        prv::prefs().removeValue ("sharedFolder");
        prv::prefs().saveIfNeeded();
        setStatus ("NO SHARED FOLDER: SONGS SAVE WHERE YOU PUT THEM");
        return true;
    }
    if (! f.isDirectory()) { setStatus ("ERROR: " + f.getFullPathName() + " ISN'T A FOLDER"); return false; }
    prv::prefs().setValue ("sharedFolder", f.getFullPathName());
    prv::prefs().saveIfNeeded();
    const auto songs = sharedSongsFolder();
    songs.createDirectory();
    prv::Diagnostics::get().log ("SHARED FOLDER: " + songs.getFullPathName());
    setStatus ("SHARED FOLDER: " + songs.getFullPathName() + " - SET THE SAME ONE ON YOUR OTHER COMPUTER");
    return songs.isDirectory();
}

void PaulaEditor::chooseSharedFolder()
{
    const auto found = sharedFolderCandidates();
    juce::StringArray answers;
    auto nameFor = [] (const juce::File& f)
    {
        const auto p = f.getFullPathName();
        if (p.contains ("com~apple~CloudDocs") || p.endsWithIgnoreCase ("iCloudDrive")) return juce::String ("ICLOUD DRIVE");
        if (p.containsIgnoreCase ("Dropbox")) return "DROPBOX (" + f.getFileName().toUpperCase() + ")";
        if (p.containsIgnoreCase ("OneDrive")) return "ONEDRIVE (" + f.getFileName().toUpperCase() + ")";
        if (p.containsIgnoreCase ("GoogleDrive")) return juce::String ("GOOGLE DRIVE");
        return f.getFileName().toUpperCase();
    };
    for (auto& f : found) answers.add ("USE " + nameFor (f));
    answers.add ("CHOOSE ANOTHER FOLDER...");
    if (sharedFolder() != juce::File()) answers.add ("STOP USING A SHARED FOLDER");
    juce::Component::SafePointer<PaulaEditor> safe (this);
    const auto cur = sharedFolder();
    choice.show (*this, cur == juce::File() ? juce::String ("SHARE SONGS BETWEEN COMPUTERS: PICK THE SYNCED FOLDER")
                                            : "SHARED FOLDER NOW: " + cur.getFullPathName().toUpperCase(),
                 answers, [safe, found] (int a)
    {
        if (safe == nullptr || a < 0) return;
        if (a < found.size()) { safe->setSharedFolder (found[a]); return; }
        if (a == found.size())
        {
            safe->chooser = std::make_unique<juce::FileChooser> ("The synced folder (Dropbox, iCloud Drive, OneDrive...)",
                                                                 juce::File::getSpecialLocation (juce::File::userHomeDirectory));
            safe->chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories, [safe] (const juce::FileChooser& fc)
            {
                if (safe != nullptr && fc.getResult().isDirectory()) safe->setSharedFolder (fc.getResult());
            });
            return;
        }
        safe->setSharedFolder ({});
    });
}

void PaulaEditor::openShared()
{
    const auto songs = sharedSongsFolder();
    if (songs == juce::File()) { chooseSharedFolder(); return; }
    songs.createDirectory();
    chooser = std::make_unique<juce::FileChooser> ("Open a shared song", songs, "*.prv");
    juce::Component::SafePointer<PaulaEditor> safe (this);
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [safe] (const juce::FileChooser& fc)
    {
        if (const auto file = fc.getResult(); safe != nullptr && file.existsAsFile()) safe->guardUnsaved ("OPENING " + file.getFileNameWithoutExtension().toUpperCase(), [safe, file] { if (safe != nullptr) safe->openSong (file); });
    });
}

void PaulaEditor::saveToShared()
{
    const auto songs = sharedSongsFolder();
    if (songs == juce::File()) { chooseSharedFolder(); return; }
    songs.createDirectory();
    const juce::File cur (juce::File::isAbsolutePath (proc.editorState.currentFile) ? proc.editorState.currentFile : juce::String());
    if (cur != juce::File() && cur.isAChildOf (songs)) { writeSongTo (cur); return; }
    const juce::String base = cur != juce::File() ? cur.getFileNameWithoutExtension()
                            : juce::File::createLegalFileName (juce::String (proc.song.name).toLowerCase());
    auto target = songs.getChildFile ((base.isNotEmpty() ? base : juce::String ("untitled")) + ".prv");
    if (target.existsAsFile())
    {
        askNameTaken (target, [this, target] { writeSongTo (target, false); });
        return;
    }
    writeSongTo (target, false);
}

// ---------------------------------------------------------------------------- STEMS
void PaulaEditor::splitStems()
{
    const int i = proc.editorState.instrument;
    const auto& in = proc.song.instruments[(size_t) i];
    if (! in.hasData()) { setStatus ("THIS INSTRUMENT HAS NO SAMPLE TO SPLIT"); return; }
    if (stemJob.running()) { setStatus ("STEMS ARE ALREADY BEING MADE - WAIT, OR CANCEL THEM"); return; }
    if (! prv::stems::onnxAvailable()) { setStatus ("STEMS AREN'T BUILT INTO THIS VERSION"); return; }
    const double secs = (double) in.data.size() / std::max (1.0, in.rate);
    auto dl = [] (prv::stems::Quality q)
    {
        const auto b = prv::StemsJob::downloadSize (q);
        return b > 0 ? " - DOWNLOADS " + juce::String (juce::roundToInt (b / 1048576.0)) + " MB ONCE" : juce::String();
    };
    juce::Component::SafePointer<PaulaEditor> safe (this);
    choice.show (*this, "SPLIT " + juce::String (in.name).toUpperCase() + " (" + juce::String (secs, 1) + " S) INTO DRUMS, BASS, OTHER, VOCALS",
                 { "BEST: FOUR FINE-TUNED MODELS, SLOWER" + dl (prv::stems::Quality::Best),
                   "FAST: ONE MODEL, FOR A QUICK LISTEN" + dl (prv::stems::Quality::Fast) },
                 [safe] (int a) { if (safe != nullptr && a >= 0) safe->startStems (a == 0 ? prv::stems::Quality::Best : prv::stems::Quality::Fast); });
}

bool PaulaEditor::startStems (prv::stems::Quality q)
{
    const int i = proc.editorState.instrument;
    const auto& in = proc.song.instruments[(size_t) i];
    if (! in.hasData() || stemJob.running()) return false;
    std::vector<float> L (in.data.size()), R;
    for (size_t k = 0; k < L.size(); ++k) L[k] = in.data[k] / 32768.0f;
    if (in.isStereo()) { R.resize (in.dataR.size()); for (size_t k = 0; k < R.size(); ++k) R[k] = in.dataR[k] / 32768.0f; }
    const juce::String name (in.name);
    juce::Component::SafePointer<PaulaEditor> safe (this);
    stemsPanel.title = [q, name] { return "STEMS (" + juce::String (q == prv::stems::Quality::Best ? "BEST" : "FAST") + "): " + name.toUpperCase(); };
    stemsPanel.stage = [this] { return stemJob.stage(); };
    stemsPanel.progress = [this] { return stemJob.progress(); };
    stemsPanel.left = [this]
    {
        const double s = stemJob.secondsLeft();
        if (s < 0) return juce::String ("WORKING IT OUT...");
        if (s < 10) return juce::String ("A FEW SECONDS LEFT");
        return s < 90 ? "ABOUT " + juce::String (juce::roundToInt (s)) + " SECONDS LEFT" : "ABOUT " + juce::String (juce::roundToInt (s / 60)) + " MINUTES LEFT";
    };
    stemsPanel.cancel.onClick = [this] { stemJob.cancel(); setStatus ("CANCELLING THE STEMS..."); };
    prv::Diagnostics::get().activity ("MAKING STEMS");
    const bool ok = stemJob.start (std::move (L), std::move (R), in.rate, q, [safe, i] (bool done, juce::String err, std::shared_ptr<prv::stems::StemResult> r)
    {
        if (safe != nullptr) safe->stemsFinished (done, err, r, i);
    });
    stemsPanel.setVisible (ok);
    stemsPanel.toFront (false);
    resized();
    setStatus ("SPLITTING INTO STEMS - THE MUSIC AND THE PAGES CARRY ON MEANWHILE");
    return ok;
}

void PaulaEditor::stemsFinished (bool ok, const juce::String& error, std::shared_ptr<prv::stems::StemResult> r, int from)
{
    stemsPanel.setVisible (false);
    if (! ok || r == nullptr) { setStatus (error == "CANCELLED" ? juce::String ("STEMS CANCELLED") : "STEMS: " + error); return; }
    // four new instruments, in the first empty slots
    const auto base = juce::String (proc.song.instruments[(size_t) from].name).toUpperCase().substring (0, 15).trimEnd();
    juce::Array<int> made;
    for (int s = 0; s < prv::stems::kSources; ++s)
    {
        int idx = -1;
        for (int k = 0; k < prv::kMaxInstruments && idx < 0; ++k)
        {
            const auto& c = proc.song.instruments[(size_t) k];
            if (! c.hasData() && ! c.isPlugin()) idx = k;
        }
        if (idx < 0) break;
        prv::TakeOptions o;
        o.channels = prv::RecChannels::Stereo;
        o.trimSilence = false;
        o.normalise = false;
        o.name = (base + " " + prv::stems::sourceName (s)).trim().toStdString();
        prv::Instrument in;
        // (a stem that's silence still becomes an instrument, so the four line up)
        auto& Ls = r->left[s];
        auto& Rs = r->right[s];
        if (! prv::takeToInstrument (Ls, Rs, r->rate, o, in)) { in = prv::Instrument {}; in.name = o.name; }
        proc.history.instrument (idx, "STEMS: " + juce::String (prv::stems::sourceName (s)));
        proc.withLock ([&] { proc.player.jamAllOff(); std::swap (proc.song.instruments[(size_t) idx], in); });
        made.add (idx);
    }
    if (made.isEmpty()) { setStatus ("NO EMPTY INSTRUMENTS FOR THE STEMS - CLEAR FOUR, THEN SPLIT AGAIN"); return; }
    proc.editorState.instrument = made[0];
    juce::StringArray where;
    for (int k = 0; k < made.size(); ++k) where.add (juce::String::toHexString (made[k] + 1).toUpperCase().paddedLeft ('0', 2) + " " + prv::stems::sourceName (k));
    setStatus ("STEMS: " + where.joinIntoString (", ") + (made.size() < prv::stems::kSources ? " (NO ROOM FOR THE REST)" : juce::String()));
    refreshAll();
    sampleEditor.instrumentSelected();
}

void PaulaEditor::StemsPanel::paint (juce::Graphics& g)
{
    const float px = prv::ui::Theme::px;
    const auto& pal = prv::ui::Theme::palFor (*this);
    const auto& sk = prv::ui::Theme::skin;
    auto r = getLocalBounds().toFloat();
    g.setColour (pal.panel);
    g.fillRect (r);
    prv::ui::Theme::bevel (g, r, true, std::max (1.0f, px), pal);
    r = r.reduced (px * 6);
    const float lh = px * 12;
    auto line = [&] (const juce::String& t, juce::Colour c)
    {
        const int n = std::max (4, (int) (r.getWidth() / (px * prv::ui::PixelFont::kCellW)));
        prv::ui::PixelFont::drawLeft (g, t.length() > n ? t.substring (0, n - 2) + ".." : t, r.removeFromTop (lh), px, c);
    };
    line (title ? title() : juce::String(), pal.ink);
    line (stage ? stage() : juce::String(), pal.ink);
    r.removeFromTop (px * 3);
    auto bar = r.removeFromTop (px * 12);
    g.setColour (sk.bg);
    g.fillRect (bar);
    const double p = progress ? juce::jlimit (0.0, 1.0, progress()) : 0.0;
    g.setColour (sk.track[2].withAlpha (0.55f));
    g.fillRect (bar.reduced (px).withWidth ((bar.getWidth() - px * 2) * (float) p));
    prv::ui::Theme::bevel (g, bar, false, std::max (1.0f, px * 0.5f), pal);
    prv::ui::PixelFont::drawCentred (g, juce::String (juce::roundToInt (p * 100)) + "%", bar, px, sk.text);
    r.removeFromTop (px * 3);
    line (left ? left() : juce::String(), pal.ink);
}

void PaulaEditor::StemsPanel::resized()
{
    const float px = prv::ui::Theme::px;
    auto r = getLocalBounds().reduced ((int) (px * 6));
    cancel.setBounds (r.removeFromBottom ((int) (px * 11)).removeFromRight ((int) (px * 6 * 6 + px * 4)));
}

void PaulaEditor::saveDiagnostics()
{
    const auto f = prv::Diagnostics::get().saveReport (placeOr (prv::storage::Place::Feedback, {}));
    f.revealToUser();
    setStatus ("DIAGNOSTICS REPORT IN " + f.getParentDirectory().getFileName().toUpperCase() + ": " + f.getFileName().toUpperCase() + " - SEND IT OVER");
}

// (PG-006) the song's name, typed where it is shown (a double-click on it). A song is named after its file, so: one not
// saved yet takes the name (the first SAVE offers it); one with a file is saved under the new name with SAVE AS (the old
// file stays where it is - nothing is renamed or deleted on disk without being asked).
void PaulaEditor::renameSongInPlace()
{
    const auto box = modernUi ? mr.songBox.reduced (prv::ui::modern::live().s (6), prv::ui::modern::live().s (3)) : songNameRect.expanded (Theme::px * 12, Theme::px);
    if (box.isEmpty()) return;
    juce::Component::SafePointer<PaulaEditor> safe (this);
    prv::ui::openInlineEdit (songNameEdit, *this, box.toNearestInt(), juce::String (proc.song.name), 24, [safe] (const juce::String& typed)
    {
        if (safe == nullptr) return;
        if (typed.isNotEmpty() && typed.toStdString() != safe->proc.song.name) safe->renameSong (typed);
        safe->pattern.grabKeyboardFocus();
    });
}

void PaulaEditor::renameSong (const juce::String& name)
{
    const auto nm = juce::File::createLegalFileName (name.trim()).trim().substring (0, 24);
    if (nm.isEmpty()) return;
    auto& st = proc.editorState;
    const bool hasFile = juce::File::isAbsolutePath (st.currentFile) && juce::File (st.currentFile).existsAsFile();
    if (! hasFile)
    {
        proc.withLock ([&] { proc.song.name = nm.toStdString(); });
        setStatus ("THE SONG IS NOW \"" + nm + "\" - SAVE KEEPS IT UNDER THAT NAME");
        repaint();
        return;
    }
    setStatus ("\"" + nm + "\": SAVE AS, TO KEEP THE SONG UNDER THE NEW NAME (THE FILE " + juce::File (st.currentFile).getFileName().toUpperCase() + " STAYS AS IT IS)");
    saveSongAs (nm);
}

void PaulaEditor::mouseDoubleClick (const juce::MouseEvent& e)
{
    if ((modernUi ? mr.songBox : songNameRect.expanded (Theme::px * 4, Theme::px * 2)).contains (e.position)) renameSongInPlace();
}

void PaulaEditor::saveSongAs (const juce::String& newName, const juce::File& suggested)
{
    auto& st = proc.editorState;
    const juce::File current (juce::File::isAbsolutePath (st.currentFile) ? st.currentFile : juce::String());
    juce::File start = suggested != juce::File() ? suggested : current != juce::File() && newName.isNotEmpty() ? current.getSiblingFile (juce::File::createLegalFileName (newName.toLowerCase()) + ".prv")
                     : current != juce::File() ? current
                     : sharedSongsFolder().isDirectory() ? sharedSongsFolder().getChildFile (juce::File::createLegalFileName (juce::String (proc.song.name).toLowerCase()) + ".prv")
                     : placeOr (prv::storage::Place::Songs, prv::startFolder (st.lastFolder, "songFolder"))
                           .getChildFile (juce::File::createLegalFileName (juce::String (proc.song.name).toLowerCase()) + ".prv");
    chooser = std::make_unique<juce::FileChooser> ("Save song as", start, "*.prv");
    juce::Component::SafePointer<PaulaEditor> safe (this);
    // (PW.15, NEW-112) a name that is taken is asked about once: by the Mac's own save window, which always does, or else here
    chooser->launchAsync (juce::FileBrowserComponent::saveMode, [safe] (const juce::FileChooser& fc) 
    {
       #if JUCE_MAC
        const bool windowAsks = true;
       #else
        const bool windowAsks = false;
       #endif
        if (safe != nullptr) safe->saveAsChosen (fc.getResult(), windowAsks);
    });
}

void PaulaEditor::saveAsChosen (const juce::File& chosen, bool windowAsks)
{
    if (chosen == juce::File()) { afterSave = nullptr; return; }
    const auto file = chosen.hasFileExtension ("prv") ? chosen : chosen.withFileExtension ("prv");
    if (file.existsAsFile() && ! (windowAsks && file == chosen)) { askNameTaken (file, [this, file] { writeSongTo (file, false); }); return; }
    writeSongTo (file, false);
}

void PaulaEditor::exportMod()
{
    auto& st = proc.editorState;
    juce::File start = exportsFolder (prv::startFolder (st.lastFolder, "songFolder"))
                           .getChildFile (juce::File::createLegalFileName (juce::String (proc.song.name).toLowerCase()) + ".mod");
    chooser = std::make_unique<juce::FileChooser> ("Save as MOD", start, "*.mod");
    juce::Component::SafePointer<PaulaEditor> safe (this);
    chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting, [safe] (const juce::FileChooser& fc)
    {
        if (safe == nullptr) return;
        auto file = fc.getResult();
        if (file == juce::File()) return;
        if (! file.hasFileExtension ("mod")) file = file.withFileExtension ("mod");
        auto& self = *safe;
        std::vector<uint8_t> bytes;
        prv::IOResult res;
        self.proc.withLock ([&] { res = prv::saveMOD (self.proc.song, bytes); });
        juce::StringArray notes;
        for (auto& w : res.warnings) notes.add (w);
        if (file.replaceWithData (bytes.data(), bytes.size()))
            self.setStatus ("SAVED " + file.getFileName() + (notes.isEmpty() ? juce::String() : "  -  " + notes.joinIntoString ("  ")));
        else self.setStatus ("ERROR: COULDN'T WRITE " + file.getFileName());
    });
}

void PaulaEditor::exportWav()
{
    juce::Component::SafePointer<PaulaEditor> safe (this);
    choice.show (*this, "RENDER WAV", { "SONG (ONE WAV FILE)", "STEMS (A WAV PER TRACK)", "THE HIGHLIGHTED RANGE (A WAV PER TRACK, LINED UP)...", "THE SONG AS AN MP3..." }, [safe] (int a)
    {
        if (safe == nullptr || a < 0) return;
        if (a == 2) safe->askRangeExport();
        else if (a == 3) safe->exportMp3();
        else safe->exportWav (a == 1);
    });
}

juce::File PaulaEditor::mp3Start() { return exportsFolder (prv::startFolder (proc.editorState.lastFolder, "songFolder")).getChildFile (juce::File::createLegalFileName (juce::String (proc.song.name).toLowerCase()) + ".mp3"); }   // (the place set for exports, as RENDER WAV's)
void PaulaEditor::exportMp3()
{
    if (projects.makingMp3()) { projects.showMp3Again(); return; }
    if (prv::ui::RenderJob::live() > 0) { setStatus ("NOT NOW: " + prv::ui::RenderJob::busyText()); return; }
    juce::Component::SafePointer<PaulaEditor> safe (this); juce::StringArray items; for (const auto& q : prv::mp3::qualities) items.add (q.name);
    choice.show (*this, "EXPORT MP3: THE WHOLE SONG. WHICH QUALITY?", items, [safe] (int a)
    {
        if (safe == nullptr || a < 0) return; auto& self = *safe;
        self.chooser = std::make_unique<juce::FileChooser> ("Export the song as an MP3", self.mp3Start(), "*.mp3");
        self.chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting, [safe, a] (const juce::FileChooser& fc)
        {
            auto file = fc.getResult(); if (safe == nullptr || file == juce::File()) return; const bool named = file.hasFileExtension ("mp3"); if (! named) file = juce::File (file.getFullPathName() + ".mp3");
            if (named || ! file.exists()) { safe->projects.makeMp3 (file, a); return; }   // (the window asked about the name typed, not the one with .mp3 after it)
            safe->choice.show (*safe, file.getFileName().toUpperCase() + " IS THERE ALREADY. REPLACE IT?", { "REPLACE IT", "KEEP IT" }, [safe, a, file] (int k) { if (safe != nullptr && k == 0) safe->projects.makeMp3 (file, a); });
        });
    });
}

// (CP17 review s9) RENDER WAV's THE HIGHLIGHTED RANGE: the highlighted lines of the highlighted tracks (the whole block when nothing is
// highlighted) as a WAV per track, the groups they go into, the returns and the master - lined up, into a new folder; the song is not changed
void PaulaEditor::askRangeExport()
{
    int block = 0, l0 = 0, l1 = 0, t0 = 0, t1 = 0;
    if (! pattern.selectionArea (block, l0, l1, t0, t1))
    {
        block = proc.song.safeBlock (proc.editorState.block);
        l0 = 0; l1 = proc.song.blocks[(size_t) block].lines - 1; t0 = 0; t1 = std::clamp (proc.song.numTracks, 1, prv::kMaxTracks) - 1;
    }
    auto& st = proc.editorState;
    const auto base = exportsFolder (prv::startFolder (st.lastFolder, "songFolder"))
                          .getChildFile (juce::File::createLegalFileName (juce::String (proc.song.name).toLowerCase() + " range") + ".wav");
    rangePanel.onClose = [this] { rangePanel.setVisible (false); grabKeyboardFocus(); };
    rangePanel.onStatus = [this] (const juce::String& m) { setStatus (m); };
    rangePanel.onChooseWhere = [this] (std::function<void (juce::File)> done)
    {
        chooser = std::make_unique<juce::FileChooser> ("Export the range (a new folder \"<name> LANES\" is made next to this name)", rangePanel.base, "*.wav");
        chooser->launchAsync (juce::FileBrowserComponent::saveMode, [done] (const juce::FileChooser& fc) { done (fc.getResult()); });
    };
    rangePanel.setBounds (getLocalBounds());
    addAndMakeVisible (rangePanel);
    rangePanel.toFront (true);
    // (CP19 review s2) opened again while its export runs or stops: shown as it is - the export is never dropped or doubled
    if (rangePanel.jobPending()) { rangePanel.open (block, l0, l1, t0, t1, base); setStatus (prv::ui::RenderJob::busyText()); return; }
    rangePanel.open (block, l0, l1, t0, t1, base);
    setStatus ("RENDER THE RANGE: PICK THE RATE AND BIT DEPTH, THEN EXPORT - IT GOES INTO A NEW FOLDER");
}

void PaulaEditor::exportWav (bool stems)
{
    auto& st = proc.editorState;
    juce::File start = exportsFolder (prv::startFolder (st.lastFolder, "songFolder"))
                           .getChildFile (juce::File::createLegalFileName (juce::String (proc.song.name).toLowerCase()) + ".wav");
    chooser = std::make_unique<juce::FileChooser> (stems ? "Render stems (a folder is made next to this name)" : "Render song to WAV", start, "*.wav");
    juce::Component::SafePointer<PaulaEditor> safe (this);
    chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting, [safe, stems] (const juce::FileChooser& fc)
    {
        if (safe == nullptr) return;
        auto file = fc.getResult();
        if (file == juce::File()) return;
        if (! file.hasFileExtension ("wav")) file = file.withFileExtension ("wav");
        safe->renderTo (file, stems);
    });
}

void PaulaEditor::renderTo (const juce::File& file, bool stems, bool anyway)
{
    // (CP19 review s2) one render at a time: not while a bounce or range export runs, stops, or waits on a plug-in that isn't responding
    if (prv::ui::RenderJob::live() > 0) { setStatus ("NOT RENDERED: " + prv::ui::RenderJob::busyText()); return; }
    auto copyHeld = std::make_unique<prv::Song>(); auto& copy = *copyHeld;   // (TB4: a Song is ~265 KB with the TABLE BANK - kept off the stack; macOS gives a thread 512 KB)
    proc.capturePluginStates();   // plug-ins render with their current settings
    copy = proc.song;   // (PR-AUD-001 rank 1: the song copied outside the lock - the message thread is its only writer, PR-SW-005)
    const auto opts = proc.renderOptions();
    juce::String err;
    juce::StringArray leftOut, cvFiles;
    const double rate = proc.getSampleRate() > 0 ? proc.getSampleRate() : 48000.0;
    // (PW.14 review, NEW-106) what it can't play is known before anything is written: a plug-in that didn't load, each of CHOPPAGE's breaks that isn't there
    prv::ui::HeldPlugins held; std::vector<juce::String> without; std::vector<int> whose;
    std::function<std::unique_ptr<prv::Effect> (int, const prv::FxSlot&, double)> fx; std::function<std::unique_ptr<prv::PluginSynth> (int, const prv::Instrument&, double)> syn;
    prv::ui::holdPlugins (held, copy, rate, proc.pluginFactory(), proc.synthFactory(), without, fx, syn, nullptr, nullptr, &whose);
    if (! without.empty() && ! anyway)
    {
        juce::Component::SafePointer<PaulaEditor> safe (this);
        projects.askIncomplete (stems ? "THE STEMS" : "THE WAV", without, whose, [safe, file, stems] { if (safe != nullptr) safe->renderTo (file, stems, true); });
        return;
    }
    if (prv::renderSongToWav (copy, opts, rate, file, err, fx, syn, stems, &leftOut, &cvFiles))
    {
        juce::String m = stems ? "RENDERED STEMS INTO " + prv::stemFolderFor (file).getFileName() : "RENDERED " + file.getFileName();
        if (! cvFiles.isEmpty()) m << " + " << cvFiles.size() << " CV FILE" << (cvFiles.size() == 1 ? "" : "S") << " (CV OUT 3...)";
        if (! leftOut.isEmpty()) m << " - LEFT OUT (MIDI OUT, HARDWARE): " << leftOut.joinIntoString (", ");
        if (! without.empty()) m << " - INCOMPLETE, WITHOUT: " << juce::StringArray (without.data(), (int) without.size()).joinIntoString (", ");
        if (opts.heardBlock <= 0) m << " - NO SOUND CARD HAS RUN: MADE WITH BUFFERS OF " << opts.renderBlock (rate);
        setStatus (m);
    }
    else setStatus ("ERROR: " + err);
}

// ---------------------------------------------------------------------------
// BOUNCE: the highlighted lines and tracks become a new sample instrument (the
// instruments that played them, and the pattern, stay as they are)
void PaulaEditor::askBounce()
{
    // (CP16 review s8) the BOUNCE dialog: the highlighted notes (as BOUNCE always did: four effect choices, RESAMPLE), one instrument in
    // modes A / B / C, or a group - on the highlight, or the whole block when nothing is highlighted
    int block = 0, l0 = 0, l1 = 0, t0 = 0, t1 = 0;
    const bool sel = pattern.selectionArea (block, l0, l1, t0, t1);
    if (! sel) block = proc.editorState.block;
    if (bouncePanel.jobPending()) { showBouncePanel(); setStatus (prv::ui::RenderJob::busyText()); return; }
    showBouncePanel();
    bouncePanel.open (block, l0, l1, t0, t1, sel, proc.editorState.instrument);
    setStatus ("BOUNCE: PICK WHAT TO BOUNCE AND HOW - NOTHING CHANGES UNTIL YOU PRESS BOUNCE");
}

// RESAMPLE: what to do with what was just bounced - slice it, make it GRANULAR, crunch it, reverse it
void PaulaEditor::askAfterBounce (int slot)
{
    juce::Component::SafePointer<PaulaEditor> safe (this);
    choice.show (*this, "BOUNCED TO INSTRUMENT " + juce::String::toHexString (slot + 1).toUpperCase().paddedLeft ('0', 2) + " - AND THEN?",
                 { "KEEP IT AS IT IS", "SLICE IT ON THE BREAK PAGE (IT FINDS THE HITS)", "MAKE IT A GRANULAR (ITS GRAINS COME FROM IT)",
                   "CRUNCH: AMIGA 8-BIT", "CRUNCH: SP-1200 (GRITTY)", "CRUNCH: MPC60 (WARM)", "REVERSE IT", "STRETCH IT TO FIT A NUMBER OF LINES" }, [safe, slot] (int a)
    {
        if (safe != nullptr && a > 0) safe->afterBounce (slot, a);
    });
}

bool PaulaEditor::afterBounce (int slot, int what)
{
    if (slot < 0 || slot >= prv::kMaxInstruments || ! proc.song.instruments[(size_t) slot].hasData()) return false;
    auto& st = proc.editorState;
    st.instrument = slot;
    const juce::String num = juce::String::toHexString (slot + 1).toUpperCase().paddedLeft ('0', 2);
    if (what == 1)
    {
        openBreak();
        breakPage.sliceAuto();
        return true;
    }
    if (what == 2)
    {
        proc.history.instrument (slot, "MAKE IT GRANULAR");
        proc.withLock ([&]
        {
            auto& in = proc.song.instruments[(size_t) slot];
            auto data = std::move (in.data); auto dataR = std::move (in.dataR);
            const double rate = in.rate, nat = in.natRate;
            const auto name = in.name;
            prv::makeBuiltin (in, prv::kGrainKey);
            in.data = std::move (data); in.dataR = std::move (dataR); in.rate = rate; in.natRate = nat;
            in.name = ("GRAIN " + juce::String (name).fromFirstOccurrenceOf ("BOUNCE", false, false).trim()).substring (0, 22).toStdString();
            auto v = prv::readBuiltinState (in);
            v[prv::grain::Source] = 1; v[prv::grain::SampleSlot] = (float) (slot + 1);
            prv::writeBuiltinState (in, v);
        });
        proc.updateMixerEffects();
        setView (View::Engine);
        setStatus ("INSTRUMENT " + num + " IS NOW A GRANULAR PLAYING THE BOUNCE - PLAY IT, SCAN IT, FREEZE IT");
        refreshAll();
        return true;
    }
    if (what >= 3 && what <= 5)
    {
        const auto style = (prv::CrunchStyle) (what - 3);
        proc.history.instrument (slot, juce::String ("CRUNCH: ") + prv::crunchName (style));
        bool ok = false;
        proc.withLock ([&] { ok = prv::crunchInstrument (proc.song.instruments[(size_t) slot], style); });
        setStatus (ok ? "INSTRUMENT " + num + " CRUNCHED: " + prv::crunchName (style) + " (" + juce::String ((int) proc.song.instruments[(size_t) slot].rate) + " HZ) - SAME PITCH, OLD-SAMPLER GRIT"
                      : juce::String ("NOTHING TO CRUNCH"));
        refreshAll();
        return ok;
    }
    if (what == 6)
    {
        proc.history.instrument (slot, "REVERSE IT");
        proc.withLock ([&]
        {
            auto& in = proc.song.instruments[(size_t) slot];
            std::reverse (in.data.begin(), in.data.end());
            std::reverse (in.dataR.begin(), in.dataR.end());
        });
        setStatus ("INSTRUMENT " + num + " REVERSED");
        refreshAll();
        return true;
    }
    if (what == 7)
    {
        // the stretch, set up to fit the nearest whole bar (16 lines) - change LINES and APPLY
        const auto& in = proc.song.instruments[(size_t) slot];
        const double secs = (double) in.data.size() / std::max (1.0, in.rate);
        const double lineSecs = proc.song.speed * 2.5 / std::max (1.0, (double) proc.song.tempo);
        const int lines = juce::jlimit (1, 256, std::max (4, (int) std::lround (secs / lineSecs / 4.0) * 4));
        setView (View::SampleEdit);
        sampleEditor.openFit (lines);
        return true;
    }
    return false;
}

bool PaulaEditor::bounceSelection (int fx)
{
    // (CP18 review s6) the highlighted notes' right-click BOUNCE: rendered in the BOUNCE dialog - away from the playing sound, with progress
    // and CANCEL, the plug-ins it needs made here - then a new sample instrument as always, and what to do with it next
    prv::BounceRange r;
    if (! pattern.selectionArea (r.block, r.line0, r.line1, r.track0, r.track1))
    {
        setStatus ("HIGHLIGHT SOME NOTES FIRST (DRAG OVER THEM)");
        return false;
    }
    showBouncePanel();
    return bouncePanel.startHighlighted (r, juce::jlimit (0, 3, fx));
}

void PaulaEditor::showBouncePanel()
{
    bouncePanel.onClose = [this] { bouncePanel.setVisible (false); grabKeyboardFocus(); };
    bouncePanel.onStatus = [this] (const juce::String& m) { setStatus (m); };
    bouncePanel.onHighlightedDone = [this] (int slot) { askAfterBounce (slot); };
    bouncePanel.onResample = [this] { resampleChop(); };
    bouncePanel.onDone = [this] (int slot) { if (slot >= 0) proc.editorState.instrument = slot; refreshAll(); };
    bouncePanel.setBounds (getLocalBounds());
    addAndMakeVisible (bouncePanel);
    bouncePanel.toFront (true);
}

void PaulaEditor::setSkin (int id)
{
    auto& st = proc.editorState;
    st.skin = prv::ui::Theme::allowedSkin (id);
    st.darkSkin = prv::ui::Theme::skinIsDark (st.skin);
    prv::ui::Theme::setSkinId ((prv::ui::Theme::SkinId) st.skin);
    // (MUTATOR / POLAR: the modern layout's minimum, D7; the window grows to it if it was smaller)
    if (prv::ui::Theme::skin.custom()) setResizeLimits (1280, 800, 8000, 5000);
    else setResizeLimits (1000, 640, 8000, 5000);
    refreshAll();
    resized();
    repaint();
    if (prv::ui::Theme::retiredSkins) setStatus ("SKIN: " + prv::ui::Theme::skinName ((prv::ui::Theme::SkinId) st.skin) + " - RIGHT-CLICK FOR MORE");
}

// ---- SMARTER LAYOUT: the sidebar's panels fold to their titles
void PaulaEditor::TitleClicks::mouseDown (const juce::MouseEvent& e)
{
    if (ed == nullptr || e.mods.isPopupMenu()) return;
    // (PW.7, the owner's test A2: "the block steps every time" after a click anywhere in BLOCK) in POLAR a click on a section's title gives it the
    // keyboard like a click anywhere else in it. It used to fold the section away, and the arrows then moved the pattern. Folding is in the menu:
    // DISPLAY & APPEARANCE > Side Panels
    if (ed->polarR2) return;
    const float titleH = prv::ui::PixelFont::textHeight (prv::ui::Theme::px) + prv::ui::Theme::px * 2;
    if (e.position.y > titleH) return;
    const int bit = e.eventComponent == &ed->sequence ? 1 : e.eventComponent == &ed->blockPanel ? 2 : e.eventComponent == &ed->instruments ? 4 : 0;
    if (bit == 0) return;
    juce::Component::SafePointer<PaulaEditor> safe (ed);
    juce::MessageManager::callAsync ([safe, bit] { if (safe != nullptr && ! safe->sidebarTabs()) safe->foldPanel (bit, true); });   // (after this click is done with the panel)
}

void PaulaEditor::foldPanel (int bit, bool folded)
{
    auto& st = proc.editorState;
    if (st.sidebarTabs) st.sidebarFold = folded ? st.sidebarFold : (7 & ~bit);   // TABS: this one open, the others folded
    else st.sidebarFold = folded ? (st.sidebarFold | bit) : (st.sidebarFold & ~bit);
    using F = PaulaProcessor::FocusSection;
    if (folded && ((bit == 2 && st.focus == F::Block && (st.sidebarFold & 2)) || (bit == 1 && st.focus == F::Sequence && (st.sidebarFold & 1)) || (bit == 4 && st.focus == F::Instruments && (st.sidebarFold & 4))))
        setFocusSection (F::Page);   // (PW6-C01: the keyboard never stays with a section that is folded away)
    resized();
    repaint();
    const juce::String name = bit == 1 ? "SEQUENCE" : bit == 2 ? "BLOCK" : "INSTRUMENTS";
    setStatus (name + (folded ? " FOLDED - CLICK ITS TITLE TO OPEN IT (RIGHT-CLICK: TABS)" : polarR2 ? " OPEN (MENU > SIDE PANELS FOLDS IT)" : " OPEN - CLICK ITS TITLE TO FOLD IT"));
}

void PaulaEditor::setSequenceShowAll (bool on)
{
    auto& st = proc.editorState;
    if (on == sequenceShowAll()) return;
    if (on) { foldBeforeShowAll = st.sidebarFold; st.sidebarFold = 6; }
    else st.sidebarFold = (foldBeforeShowAll & 6) == 6 || (foldBeforeShowAll & 1) != 0 ? (st.sidebarTabs ? 3 : 0) : foldBeforeShowAll;
    resized();
    repaint();
    setStatus (on ? "SEQUENCE: SHOW ALL - " + juce::String ((int) proc.song.sequence.size()) + " POSITIONS (CLICK SHOW ALL AGAIN FOR THE OTHER PANELS)"
                  : "SEQUENCE: THE OTHER PANELS ARE BACK");
}

void PaulaEditor::setSidebarTabs (bool on)
{
    auto& st = proc.editorState;
    st.sidebarTabs = on;
    if (on)
    {
        // keep the instruments open (or whichever is open now)
        const int open = (st.sidebarFold & 4) == 0 ? 4 : (st.sidebarFold & 1) == 0 ? 1 : (st.sidebarFold & 2) == 0 ? 2 : 4;
        st.sidebarFold = 7 & ~open;
    }
    else st.sidebarFold = 0;
    resized();
    repaint();
    setStatus (on ? "SIDEBAR TABS: ONE PANEL AT A TIME - CLICK A TITLE TO SWITCH" : "SIDEBAR: ALL PANELS OPEN");
}

void PaulaEditor::setLane (bool on)
{
    proc.editorState.showLane = on;
    sequence.arrangerBtn.setToggleState (on && proc.editorState.view == View::Pattern, juce::dontSendNotification);
    barArrBtn.setToggleState (on, juce::dontSendNotification);   // (PW.9: at once, not at the next look)
    resized();
    repaint();
    setStatus (on ? "ARRANGER: THE WHOLE SONG AS CLIPS OVER THE PATTERN - CLICK ONE TO GO THERE, RIGHT-CLICK TO EDIT" : "ARRANGER: OFF");
}

void PaulaEditor::setPads (bool on)
{
    proc.editorState.showPads = on;
    resized();
    repaint();
    setStatus (on ? "PADS: CLICK ONE TO PLAY ITS INSTRUMENT (EDIT ON: WRITES IT) - + / - FOR THE NEXT 16" : "PADS: OFF");
}

void PaulaEditor::showSidebarMenu()
{
    auto& st = proc.editorState;
    juce::Component::SafePointer<PaulaEditor> safe (this);
    prv::ui::showMenu ("SIDEBAR", {
        { st.sidebarTabs ? "TABS: OFF (ALL PANELS)" : "TABS: ONE PANEL AT A TIME", [safe] { if (safe) safe->setSidebarTabs (! safe->sidebarTabs()); } },
        { "OPEN ALL PANELS", [safe] { if (safe) { safe->proc.editorState.sidebarTabs = false; safe->proc.editorState.sidebarFold = 0; safe->resized(); safe->repaint(); } } },
        { st.showLane ? "ARRANGER: OFF" : "ARRANGER: THE SONG OVER THE PATTERN", [safe] { if (safe) safe->setLane (! safe->laneOn()); } },
        { st.showPads ? "PADS: OFF" : "PADS: 16 INSTRUMENT PADS", [safe] { if (safe) safe->setPads (! safe->padsOn()); } },
    });
}

// ---- Cmd+K: everything the app can do, by name
std::vector<prv::ui::PaletteItem> PaulaEditor::paletteItems()
{
    std::vector<prv::ui::PaletteItem> out;
    juce::Component::SafePointer<PaulaEditor> safe (this);
    // every button on screen (by its label)
    std::function<void (juce::Component&)> walk = [&] (juce::Component& c)
    {
        for (auto* ch : c.getChildren())
        {
            if (! ch->isVisible() || ch == &palette || ch == &shortcuts) continue;
            if (auto* b = dynamic_cast<prv::ui::PixButton*> (ch); b != nullptr && b->isEnabled())
            {
                const auto t = b->getButtonText().replaceCharacter ('\n', ' ').trim();
                bool word = false;
                for (auto ch2 : t) if (juce::CharacterFunctions::isLetter (ch2)) word = true;
                if (t.length() >= 2 && word)
                {
                    juce::Component::SafePointer<prv::ui::PixButton> sb (b);
                    out.push_back ({ t.toUpperCase(), {}, "BUTTON", [sb] { if (sb != nullptr) sb->triggerClick(); }, {}, b });
                }
            }
            walk (*ch);
        }
    };
    walk (*this);
    // the pages
    using V = View;
    const std::pair<const char*, V> pages[] = { { "PAGE: INSTRUMENT PARAMS", V::Params },
                                                { "PAGE: SAMPLE EDITOR", V::SampleEdit } };
    for (auto& [n, v] : pages) { const auto vv = v; out.push_back ({ n, {}, "PAGE", [safe, vv] { if (safe) safe->setView (vv); } }); }
    // the look and the layout
    if (prv::ui::Theme::retiredSkins) for (int i = 0; i < prv::ui::Theme::kSkins; ++i)
        out.push_back ({ "SKIN: " + prv::ui::Theme::skinName ((prv::ui::Theme::SkinId) i), {}, "VIEW", [safe, i] { if (safe) safe->setSkin (i); } });
    out.push_back ({ "CRT SCANLINES ON / OFF", {}, "VIEW", [safe] { if (safe) safe->setCrt (! safe->crtOn()); } });
    out.push_back ({ "TRACK SCOPES ON / OFF", {}, "VIEW", [safe] { if (safe) safe->setScopes (! safe->scopesOn()); } });
    for (auto& [d, name] : { std::pair<int, const char*> { 0, "BLOCK VIEW: SCROLL (USUAL SIZE)" }, { 1, "BLOCK VIEW: FULL (THE WHOLE BLOCK)" }, { 2, "BLOCK VIEW: HALF (1/2)" }, { 4, "BLOCK VIEW: QUARTER (1/4)" }, { 8, "BLOCK VIEW: EIGHTH (1/8)" } })
        out.push_back ({ name, {}, "VIEW", [safe, d = d] { if (safe) safe->pattern.setBlockView (d); } });
    out.push_back ({ "PURGE UNUSED INSTRUMENTS...", {}, "INSTRUMENT", [safe] { if (safe) safe->instruments.purgeUnusedInstruments(); } });
    out.push_back ({ "SONG NOTES (KEPT IN THE SONG)...", {}, "SONG", [safe] { if (safe) safe->openNotes (false); } });
    out.push_back ({ "FEEDBACK NOTES: BUGS, REQUESTS, SUGGESTIONS (KEPT FOR EVERY SONG)...", {}, "APP", [safe] { if (safe) safe->openNotes (true); } });
    out.push_back ({ autosaveOn() ? "AUTOSAVE: ON - SWITCH IT OFF" : "AUTOSAVE: OFF - SWITCH IT ON", {}, "APP", [safe] { if (safe) safe->setAutosaveOn (! safe->autosaveOn()); } });
    out.push_back ({ "CLEAR BLOCK... (THE CURRENT BLOCK'S NOTES; THE BLOCK STAYS)", {}, "BLOCK", [safe] { if (safe) safe->blockPanel.clearBlockAsk(); } });   // (item 20)
    out.push_back ({ "DIAGNOSTIC: TIMING AND LATENCY (POSITIONS, DEVICE, DELAY COMPENSATION, MISSED DEADLINES)", {}, "VIEW", [safe] { if (safe) safe->openTiming(); } });   // (D16)
    out.push_back ({ "GROUPS: THE 8 MIXER GROUPS, SEND A, SEND B AND THE MASTER", {}, "MIXER", [safe] { if (safe) safe->openGroups(); } });   // (mixer stage 5)
    out.push_back ({ "MODE: STUDIO / PERFORMANCE (THE LEAST PLAYING LATENCY WHILE PERFORMING)", {}, "VIEW", [safe] { if (safe) safe->chooseLatencyMode(); } });   // (D16)
    out.push_back ({ "PURGE UNUSED BLOCKS...", {}, "BLOCK", [safe] { if (safe) safe->blockPanel.purgeUnusedBlocks(); } });
    out.push_back ({ "LOOP PAGE (BLOCK PLAY LOOPS THE PAGE SHOWN) ON / OFF", {}, "VIEW", [safe] { if (safe) safe->pattern.setPageLoop (! safe->proc.editorState.pageLoop); } });
    out.push_back ({ "PADS ON / OFF", {}, "VIEW", [safe] { if (safe) safe->setPads (! safe->padsOn()); } });
    out.push_back ({ "SIDEBAR TABS ON / OFF", {}, "VIEW", [safe] { if (safe) safe->setSidebarTabs (! safe->sidebarTabs()); } });
    out.push_back ({ "SIDEBAR: OPEN ALL PANELS", {}, "VIEW", [safe] { if (safe) { safe->proc.editorState.sidebarTabs = false; safe->proc.editorState.sidebarFold = 0; safe->resized(); } } });
    for (int b = 1; b <= 4; b <<= 1)
    {
        const juce::String n = b == 1 ? "SEQUENCE" : b == 2 ? "BLOCK" : "INSTRUMENTS";
        out.push_back ({ "SIDEBAR: FOLD / OPEN " + n, {}, "VIEW", [safe, b] { if (safe) safe->foldPanel (b, (safe->sidebarFold() & b) == 0); } });
    }
    using SP = prv::ui::StoragePage::Tab;
    out.push_back ({ "COLLECT ALL & SAVE... (THE SONG AND EVERYTHING IT NEEDS IN ONE FILE)", {}, "SONG", [safe] { if (safe) safe->projects.askCollect(); }, "ARCHIVE BACKUP ZIP" });
    out.push_back ({ "OPEN PROJECT ARCHIVE...", {}, "SONG", [safe] { if (safe) safe->projects.openArchiveAsk(); }, "ZIP" });
    out.push_back ({ "PROJECT FOLDER... (THE SONG, ITS NOTES AND WHAT BELONGS WITH IT)", {}, "SONG", [safe] { if (safe) safe->openStorage (SP::Project); }, "CLOUD ICLOUD DROPBOX ONEDRIVE" });
    out.push_back ({ "FILE LOCATIONS... (WHERE NEW FILES GO)", {}, "APP", [safe] { if (safe) safe->openStorage (SP::Locations); }, "FOLDERS DRIVE STORAGE SETTINGS DEFAULT" });
    if (addAppCommands) addAppCommands (out);
    // (PW-WP3, item 21 F1) the window's own shortcuts, each against the one action it does. What a line does is press its key here - the very
    // code the key runs, so the two can't differ. The button, page or menu command that does the same goes into that line instead of standing
    // beside it; the menu commands' keys come from the app's own command list (the registry), which wins where it has one
    struct Row { juce::KeyPress key; const char* name; const char* where; bool pattern; const prv::ui::PixButton* button; juce::StringArray same; };
    using KP = juce::KeyPress; using MK = juce::ModifierKeys;
    const int c = MK::commandModifier, sh = MK::shiftModifier, al = MK::altModifier;
    const Row rows[] = {
        { KP ('n', c, 0), "NEW SONG... (IT ASKS FIRST)", "SONG", false, &newBtn, { "NEW" } },
        { KP ('o', c, 0), "LOAD A SONG...", "SONG", false, &loadBtn, { "LOAD..." } },
        { KP ('s', c, 0), "SAVE", "SONG", false, &saveBtn, {} },
        { KP ('s', c | sh, 0), "SAVE AS...", "SONG", false, &saveAsBtn, {} },
        { KP ('z', c, 0), "UNDO", "EDIT", false, &undoBtn, {} },
        { KP ('z', c | sh, 0), "REDO", "EDIT", false, &redoBtn, {} },
        { KP ('1', c, 0), "PAGE: PATTERN", "PAGE", false, &homeBtn, {} },
        { KP ('2', c, 0), "PAGE: MIXER", "PAGE", false, &mixerBtn, {} },
        { KP ('2', c | sh, 0), "PAGE: MODULATION", "PAGE", false, nullptr, {} },
        { KP ('3', c, 0), "PAGE: CHORDS", "PAGE", false, nullptr, {} },
        { KP ('4', c, 0), "PAGE: SAMPLE (RECORD)", "PAGE", false, nullptr, { "SAMPLE AUDIO..." } },
        { KP ('5', c, 0), "PAGE: RADIO", "PAGE", false, &radioBtn, {} },
        { KP ('6', c, 0), "PAGE: BREAK", "PAGE", false, nullptr, {} },
        { KP ('7', c, 0), "PAGE: LIVE MODE", "PAGE", false, &liveBtn, {} },
        { KP ('8', c, 0), "PAGE: VISUALS", "PAGE", false, nullptr, {} },
        { KP ('9', c, 0), "PAGE: TABLE (THE INSTRUMENT'S)", "PAGE", false, &tableNavBtn, {} },
        { KP ('0', c, 0), "ARRANGER (SONG CLIPS OVER THE PATTERN) ON / OFF", "VIEW", false, &sequence.arrangerBtn, { "ARRANGER" } },
        { KP (KP::F1Key), "PAGE: HELP", "PAGE", false, &helpBtn, {} },
        { KP ('f', c, 0), "FOLLOW PLAYBACK ON / OFF", "VIEW", false, &followBtn, {} },
        { KP ('l', c, 0), "LOOP ON / OFF", "PLAY", false, &loopBtn, {} },
        { KP ('r', c, 0), "CAPTURE WHAT I PLAYED", "PLAY", false, &captureBtn, {} },
        { KP (KP::F2Key, sh, 0), "FILL: LATCH ON / OFF", "PLAY", false, nullptr, {} },
        { KP (KP::F4Key), "HOLD KEYS: ON / OFF (NOTES STAY ON)", "PLAY", false, nullptr, {} },
        { KP (KP::spaceKey), "PLAY / STOP THE BLOCK", "PLAY", true, nullptr, {} },
        { KP (KP::spaceKey, sh, 0), "PLAY / STOP THE SONG", "PLAY", true, nullptr, {} },
        { KP (KP::returnKey), "PLAY AND RECORD THE BLOCK", "PLAY", true, nullptr, {} },
        { KP (KP::returnKey, c, 0), "PLAY THE BLOCK FROM THE CURSOR", "PLAY", true, nullptr, {} },
        { KP (KP::escapeKey), "EDIT MODE ON / OFF", "EDIT", true, &editBtn, {} },
        { KP ('i', c, 0), "CHANGE INSTRUMENT... (THE HIGHLIGHTED NOTES')", "EDIT", true, nullptr, {} },
        { KP ('f', c | sh, 0), "FILL... (THE NOTE EVERY n LINES; FADE, ALTERNATE, RANDOM VALUES)", "EDIT", true, nullptr, {} },
        { KP ('j', c, 0), "CONDITION ON THE HIGHLIGHTED NOTES...", "EDIT", true, nullptr, {} },
        { KP ('u', c | sh, 0), "MUTE / UNMUTE THE HIGHLIGHTED NOTES", "EDIT", true, nullptr, {} },
        { KP ('c', c, 0), "COPY (THE HIGHLIGHT, OR THE TRACK)", "EDIT", true, nullptr, {} },
        { KP ('x', c, 0), "CUT (THE HIGHLIGHT, OR THE TRACK)", "EDIT", true, nullptr, {} },
        { KP ('v', c, 0), "PASTE", "EDIT", true, nullptr, {} },
        { KP ('c', c | sh, 0), "COPY THE WHOLE BLOCK", "EDIT", true, nullptr, {} },
        { KP ('x', c | sh, 0), "CUT THE WHOLE BLOCK", "EDIT", true, nullptr, {} },
        { KP ('v', c | sh, 0), "PASTE THE WHOLE BLOCK", "EDIT", true, nullptr, {} },
        { KP ('a', c, 0), "HIGHLIGHT THE WHOLE BLOCK", "EDIT", true, nullptr, {} },
        { KP ('b', c, 0), "BOUNCE THE HIGHLIGHTED NOTES...", "EDIT", true, nullptr, {} },
        { KP ('b', c | sh, 0), "RESAMPLE THE HIGHLIGHT (OR THE BLOCK)...", "EDIT", true, nullptr, {} },
        { KP (KP::upKey, c, 0), "TRANSPOSE UP A SEMITONE", "EDIT", true, nullptr, {} },
        { KP (KP::downKey, c, 0), "TRANSPOSE DOWN A SEMITONE", "EDIT", true, nullptr, {} },
        { KP (KP::upKey, c | sh, 0), "TRANSPOSE UP AN OCTAVE", "EDIT", true, nullptr, {} },
        { KP (KP::downKey, c | sh, 0), "TRANSPOSE DOWN AN OCTAVE", "EDIT", true, nullptr, {} },
        { KP ('[', c, 0), "LOOP: START AT THE CURSOR", "PLAY", true, nullptr, {} },
        { KP (']', c, 0), "LOOP: END AT THE CURSOR", "PLAY", true, nullptr, {} },
        { KP (KP::downKey, c | al, 0), "LOOP: MOVE IT DOWN BY ITS LENGTH", "PLAY", true, nullptr, {} },
        { KP (KP::upKey, c | al, 0), "LOOP: MOVE IT UP BY ITS LENGTH", "PLAY", true, nullptr, {} },
        { KP (KP::rightKey, c | al, 0), "LOOP: DOUBLE ITS LENGTH", "PLAY", true, nullptr, {} },
        { KP (KP::leftKey, c | al, 0), "LOOP: HALVE ITS LENGTH", "PLAY", true, nullptr, {} },
        { KP (KP::leftKey, al, 0), "TRACKS: THE PAGE BEFORE (1-8, 9-16)", "VIEW", true, nullptr, {} },
        { KP (KP::rightKey, al, 0), "TRACKS: THE NEXT PAGE (1-8, 9-16)", "VIEW", true, nullptr, {} },
        { KP (KP::leftKey, al | sh, 0), "BLOCK VIEW: THE PART BEFORE (1/2, 1/4, 1/8)", "VIEW", true, nullptr, {} },
        { KP (KP::rightKey, al | sh, 0), "BLOCK VIEW: THE NEXT PART (1/2, 1/4, 1/8)", "VIEW", true, nullptr, {} },
        { KP ('d', c | sh, 0), "CLONE IN PLACE (THE SEQUENCE POSITION GETS ITS OWN COPY)", "BLOCK", false, nullptr, {} },
        { KP ('i', c | sh, 0), "SOLO THE SELECTED INSTRUMENT", "INSTRUMENT", false, nullptr, {} },
        { KP ('m', c | sh, 0), "MUTE THE CURSOR'S TRACK", "MIXER", false, nullptr, {} },
        { KP ('o', c | sh, 0), "SOLO THE CURSOR'S TRACK", "MIXER", false, nullptr, {} },
        { KP ('a', c | al, 0), "AUTOMATION FOR THE LAST CONTROL MOVED...", "EDIT", false, nullptr, {} } };
    for (const auto& r : rows)
    {
        prv::ui::PaletteItem it { r.name, prv::ui::CommandPalette::keyText (r.key), r.where, {}, {} };
        const auto k = r.key; const bool onPattern = r.pattern;
        it.action = [safe, k, onPattern]
        {
            if (safe == nullptr) return;
            if (onPattern && safe->proc.editorState.view != View::Pattern) safe->setView (View::Pattern);
            safe->proc.editorState.focus = PaulaProcessor::FocusSection::Page;   // (the palette was in front: no side section takes the key)
            if (onPattern) { if (! safe->keyPressed (k)) safe->pattern.keyPressed (k); }
            else safe->keyPressed (k);
        };
        for (auto i = out.begin(); i != out.end();)
        {
            const bool same = i->name == it.name || r.same.contains (i->name) || (r.button != nullptr && i->from == r.button);
            if (! same) { ++i; continue; }
            if (i->name != it.name) it.also << " " << i->name;
            if (i->where == "MENU" && i->keys.isNotEmpty()) it.keys = i->keys;
            i = out.erase (i);
        }
        out.push_back (std::move (it));
    }
    return out;
}

// (PW.8 C) a reference, over the window: nothing in it runs; closed, the keyboard is back where it was
void PaulaEditor::showShortcuts() { shortcuts.open (*this); }

// (PW.9 s5) POLAR's colours: the resolver first, then what was made from it - the palettes, the tokens, the named colours, the pictures kept - and
// the window drawn again. No size, place or setting is touched
static void takeSchemeColours()
{
    using namespace prv::ui;
    Theme::setSkinId ((Theme::SkinId) Theme::skin.id); modern::remakeLive(); modern::polar::col::remake(); boardcol::remake();
}
void PaulaEditor::applyScheme (const prv::ui::scheme::Scheme& s)
{
    prv::ui::scheme::use (s); takeSchemeColours();
    polarMenuLook->setColour (juce::PopupMenu::backgroundColourId, prv::ui::pc (0xff1d2630));
    modernBack = {}; modernBackKey.clear();
    sendLookAndFeelChange();   // (boxes to type in take their colours again: lookAndFeelChanged)
    if (projects.page.isVisible()) projects.page.refresh();   // (a board keeps its words' colours from when it was laid out)
    if (matrix.isVisible()) matrix.refresh (true);
    refreshAll(); resized(); repaint();
}
void PaulaEditor::showColours()
{
    colours.onShow = [this] (const prv::ui::scheme::Scheme& s) { applyScheme (s); };
    colours.onStatus = [this] (const juce::String& m) { setStatus (m); };
    colours.open (*this);
}

void PaulaEditor::showPalette()
{
    palette.open (*this, paletteItems());
    setStatus ("COMMANDS: TYPE A FEW LETTERS - OR A SHORTCUT (E.G. CMD S) - AND ENTER DOES IT");
}

// ---- CONDITIONS: ?xy on the highlighted notes
void PaulaEditor::showConditionMenu()
{
    static const std::pair<const char*, uint8_t> conds[] = {
        { "1ST OF EVERY 2 (?12)", 0x12 }, { "2ND OF EVERY 2 (?22)", 0x22 },
        { "1ST OF EVERY 4 (?14)", 0x14 }, { "2ND OF EVERY 4 (?24)", 0x24 }, { "3RD OF EVERY 4 (?34)", 0x34 }, { "4TH OF EVERY 4 (?44)", 0x44 },
        { "4TH OF EVERY 8 (?48)", 0x48 }, { "8TH OF EVERY 8 (?88)", 0x88 },
        { "ONLY IN A FILL - HOLD F2 (?01)", 0x01 }, { "NOT IN A FILL (?02)", 0x02 },
        { "THE FIRST TIME ONLY (?03)", 0x03 }, { "EVERY TIME BUT THE FIRST (?04)", 0x04 },
        { "NONE - ALWAYS PLAY", 0x00 } };
    juce::StringArray names;
    for (auto& c : conds) names.add (c.first);
    juce::Component::SafePointer<PaulaEditor> safe (this);
    choice.show (*this, "PLAY THE HIGHLIGHTED NOTES...", names, [safe] (int a)
    {
        if (safe == nullptr || a < 0 || a >= (int) std::size (conds)) return;
        safe->pattern.setCondition (conds[a].second);
        safe->refreshAll();
    });
}

void PaulaEditor::setFillLatch (bool on)
{
    fillLatched = on;
    setStatus (on ? "FILL ON (LATCHED) - ?01 STEPS PLAY, ?02 STEPS DON'T - SHIFT+F2 AGAIN TO LET GO" : "FILL OFF");
}

void PaulaEditor::openLive()
{
    if (proc.editorState.view == View::Live) { livePage.onClose(); return; }
    liveReturn = proc.editorState.view;
    setView (View::Live);
}

void PaulaEditor::openVisuals()
{
    if (proc.editorState.view == View::Visuals) { visualsPage.onClose(); return; }
    visualsReturn = proc.editorState.view;
    setView (View::Visuals);
    setStatus ("VISUALS - TAB FOR THE NEXT SCENE, ESC OR CMD+8 TO GO BACK");
}

void PaulaEditor::openPhrases()
{
    auto& st = proc.editorState;
    if (st.view == View::Params && params.phrasesShown()) { params.showPhrases (false); if (phraseReturn != View::Params) setView (phraseReturn); refreshAll(); return; }
    phraseReturn = st.view; paramsForPlugin = st.instrument;   // (the instrument that is selected, whatever it plays with)
    setView (View::Params); params.showPhrases (true); refreshAll();
}

void PaulaEditor::openTable()
{
    if (proc.editorState.view == View::Table) { tablePage.onClose(); return; }
    tableReturn = proc.editorState.view;
    setView (View::Table);
}

void PaulaEditor::openBreak()
{
    if (proc.editorState.view == View::Break) { breakPage.onClose(); return; }
    breakReturn = proc.editorState.view;
    setView (View::Break);
}

void PaulaEditor::setScopes (bool on)
{
    (pattern.isModern() ? proc.editorState.modernScopes : proc.editorState.scopes) = on;   // (UI-2: the modern layout has its own)
    pattern.resized();
    pattern.repaint();
    setStatus (on ? "TRACK SCOPES ON (VIEW > TRACK SCOPES)" : "TRACK SCOPES OFF");
}

void PaulaEditor::setCrt (bool on)
{
    proc.editorState.crt = on;
    prv::ui::Theme::crt = on;
    crtOverlay.setVisible (on);
    crtOverlay.toFront (false);
    repaint();
    setStatus (on ? "CRT: SCANLINES ON" : "CRT OFF");
}

void PaulaEditor::showSkinMenu()
{
    juce::Component::SafePointer<PaulaEditor> safe (this);
    std::vector<prv::ui::MenuItem> items;
    for (int i = 0; i < prv::ui::Theme::kSkins; ++i)
        items.push_back ({ (proc.editorState.skin == i ? "> " : "  ") + prv::ui::Theme::skinName ((prv::ui::Theme::SkinId) i), [safe, i] { if (safe) safe->setSkin (i); } });
    items.push_back ({ juce::String ("  CRT: ") + (proc.editorState.crt ? "ON (TURN OFF)" : "OFF (TURN ON)"), [safe] { if (safe) safe->setCrt (! safe->proc.editorState.crt); } });
    prv::ui::showMenu ("SKIN", std::move (items));
}

void PaulaEditor::setFollowClock (bool on)
{
    proc.setFollowClock (on);
    setStatus (on ? "FOLLOWING MIDI CLOCK: THE TEMPO, START, STOP AND POSITION COME FROM THE MIDI INPUT (TURN ITS DEVICE ON IN AUDIO/MIDI SETTINGS)"
                  : "MIDI CLOCK OFF: THE SONG'S OWN TEMPO AGAIN");
}

bool PaulaEditor::resampleChop()
{
    // (CP18 review s6) RESAMPLE: rendered in the BOUNCE dialog like every bounce (progress, CANCEL, the plug-ins made here), then cut to its
    // lines and sliced a beat apart as always
    prv::BounceRange r;
    if (! pattern.selectionArea (r.block, r.line0, r.line1, r.track0, r.track1))
    {
        // nothing highlighted: the whole block, every track
        r.block = proc.editorState.block; r.line0 = 0; r.line1 = proc.song.blocks[(size_t) r.block].lines - 1;
        r.track0 = 0; r.track1 = proc.song.numTracks - 1;
    }
    showBouncePanel();
    return bouncePanel.startResample (r);
}

// ---------------------------------------------------------------------------
// REC AUTO
float PaulaEditor::targetValue (const prv::AutoTarget& t)
{
    if (! t.valid() || t.param == prv::kAutoOnOff) return -1.0f;
    if (t.target < prv::kAutoInstrumentBase)
    {
        if (t.target >= prv::kTotalSlots) return -1.0f;
        const auto& s = proc.song.mixer.slot (t.target);
        if (s.type == prv::FxType::Plugin)
        {
            auto* pe = proc.pluginAt (t.target);
            if (pe == nullptr) return -1.0f;
            const auto& ps = pe->instance().getParameters();
            return t.param < ps.size() ? ps[t.param]->getValue() : -1.0f;
        }
        return t.param < prv::kFxParams ? s.p[t.param] : -1.0f;
    }
    const int i = t.target - prv::kAutoInstrumentBase;
    if (auto* m = proc.midiAt (i)) return m->knobValue (t.param);
    if (auto* s = proc.synthAt (i))
    {
        const auto& ps = s->instance().getParameters();
        return t.param < ps.size() ? ps[t.param]->getValue() : -1.0f;
    }
    return -1.0f;
}

void PaulaEditor::openGroups()
{
    // (owner testing corrections 22 Dec 2026, POLAR) the groups' strips in the mixer - the main mixer's own strips; another skin: the page
    if (mixer.groupsViewAvailable())
    {
        setView (View::Mixer);
        mixer.showGroupsView (true);
        return;
    }
    openGroupsPage();
}

void PaulaEditor::openGroupsPage()
{
    // (mixer stage 5) the GROUPS page over the current page; every change one undo step
    if (groups.getParentComponent() == nullptr)
    {
        addChildComponent (groups);
        groups.onClosed = [this] { mixer.refresh(); pattern.grabKeyboardFocus(); };
        groups.onStatus = [this] (const juce::String& m) { setStatus (m); };
        groups.onChanged = [this] { mixer.refresh(); };
        // (mixer stage 6) a group's insert: its effect on the mixer's effect page (the GROUPS page closes; BACK returns to the mixer), or the
        // shared FX-slot menu
        groups.onOpenEffect = [this] (int slot) { groups.close(); setView (View::Mixer); mixer.openEffect (slot); };
        groups.onSlotMenu = [this] (int slot) { mixer.slotMenu (slot); };
    }
    if (auto* page = pageComponent()) groups.setBounds (page->getBounds());
    groups.open();
}

// (Production Workflow D16) STUDIO / PERFORMANCE. Entering PERFORMANCE: the keys straight out (DIRECT); if effects add more than 5 ms, asks
// whether to take them out while performing (named; they come back on leaving) - never without the owner's choice. Leaving: everything back
void PaulaEditor::chooseLatencyMode()
{
    if (proc.performing()) { setLatencyMode (false, false); return; }
    const auto slow = proc.highLatencySlots();
    if (slow.empty()) { setLatencyMode (true, false); return; }
    const double rate = std::max (1.0, proc.getSampleRate());
    juce::StringArray names;
    for (int sl : slow)
    {
        const auto& fx = proc.song.mixer.slot (sl);
        const int lat = proc.player.mixer().effectAt (sl) != nullptr ? proc.player.mixer().effectAt (sl)->latency() : 0;
        names.add (prv::ui::MixerPage::slotOwner (sl) + " " + (fx.type == prv::FxType::Plugin ? juce::String (fx.pluginName).toUpperCase() : juce::String (prv::fxName (fx.type)))
                   + " (" + juce::String (lat * 1000.0 / rate, 1) + " MS)");
    }
    juce::Component::SafePointer<PaulaEditor> safe (this);
    choice.show (*this, "PERFORMANCE: " + juce::String ((int) slow.size()) + " EFFECT" + (slow.size() == 1 ? "" : "S") + " ADD MORE THAN 5 MS - " + names.joinIntoString (", "),
                 { "TAKE THEM OUT WHILE PERFORMING (THEY COME BACK WHEN YOU LEAVE PERFORMANCE)", "KEEP THEM (THE TRACKS STAY AS LATE AS THEY ARE)", "CANCEL" },
                 [safe] (int a) { if (safe != nullptr && (a == 0 || a == 1)) safe->setLatencyMode (true, a == 0); });
}

juce::String PaulaEditor::automationTimingText (const prv::Song& song)
{
    return song.automationLegacy ? juce::String ("AUTOMATION LANES: LEGACY TIMING - A TICK EARLY, AS THIS SONG WAS SAVED")
                                 : juce::String ("AUTOMATION LANES: CORRECTED TIMING - AT THE TICK YOU HEAR");
}

void PaulaEditor::chooseAutomationTiming()
{
    juce::Component::SafePointer<PaulaEditor> safe (this);
    if (proc.song.automationLegacy)
        choice.show (*this, "THIS SONG'S AUTOMATION LANES PLAY A TICK EARLY, AS EVERY BUILD BEFORE PLAYED THEM. CORRECT THEM?",
                     { "CORRECT: READ THE LANES AT THE TICK YOU HEAR (UNDO PUTS THEM BACK; SAVED, IT NEEDS THIS VERSION OR LATER)", "KEEP THEM AS SAVED" },
                     [safe] (int a) { if (safe != nullptr && a == 0) safe->setAutomationTiming (false); });
    else
        choice.show (*this, "THIS SONG'S AUTOMATION LANES ARE READ AT THE TICK YOU HEAR. GO BACK TO THE LEGACY TIMING (A TICK EARLY, AS BUILDS BEFORE PLAYED THEM)?",
                     { "BACK TO LEGACY TIMING (UNDO PUTS IT BACK)", "KEEP THE CORRECTED TIMING" },
                     [safe] (int a) { if (safe != nullptr && a == 0) safe->setAutomationTiming (true); });
}

void PaulaEditor::setAutomationTiming (bool legacy)
{
    if (proc.song.automationLegacy == legacy) return;
    proc.history.settings (legacy ? "AUTOMATION TIMING: LEGACY" : "AUTOMATION TIMING: CORRECTED");
    proc.withLock ([&] { proc.song.automationLegacy = legacy; });
    setStatus (legacy ? "AUTOMATION LANES: LEGACY TIMING - A TICK EARLY, AS BUILDS BEFORE PLAYED THEM (UNDO PUTS IT BACK)"
                      : "AUTOMATION LANES CORRECTED: READ AT THE TICK YOU HEAR (UNDO PUTS THEM BACK; SAVED, THE SONG NEEDS THIS VERSION OR LATER)");
    refreshAll();
}

juce::String PaulaEditor::antiClickText (const prv::Song& song, double rate, prv::PaulaOptions::Model model)
{
    if (song.antiClick == 0) return "ANTI-CLICK: OFF (CHANGE IT...)"; const auto on = "ANTI-CLICK: ON, " + juce::String ((int) song.antiClick) + " MS";
    if (rate > prv::Player::kAntiClickMaxRate + 0.5) return on + " - NOT AVAILABLE ABOVE 96 KHZ, THE SETTING IS KEPT (CHANGE IT...)";
    return on + (model != prv::PaulaOptions::Model::Clean ? " - HEARD WITH CLEAN ONLY" : "") + " (CHANGE IT...)";
}
void PaulaEditor::chooseAntiClick()
{
    juce::Component::SafePointer<PaulaEditor> safe (this); const int now = proc.song.antiClick; juce::StringArray items { "OFF: A CUT SOUND STOPS DEAD, AS IN EARLIER BUILDS", "ON, 1 MS", "ON, 2 MS: SOFTER, A LITTLE MORE LEVEL WHERE NOTES MEET" }; items.set (now, "> " + items[now]);
    choice.show (*this, "ANTI-CLICK, FOR THIS SONG: A SOUND THAT IS CUT FADES OUT UNDER THE NEXT ONE. CLEAN ONLY", items, [safe] (int a) { if (safe != nullptr && a >= 0) safe->setPlayChoices (a, safe->proc.song.gritShut); });
}
juce::String PaulaEditor::gritShutText (const prv::Song& song)
{
    return song.gritShut ? "8CH GRIT: A TRACK SHUT BY ITS GROUP OR FADER LEAVES ITS PARTNER ALONE (BACK TO HOW EARLIER BUILDS PLAYED IT...)" : "8CH GRIT: A TRACK SHUT BY ITS GROUP OR FADER STILL COLOURS ITS PARTNER, AS EARLIER BUILDS (CORRECT IT...)";
}
void PaulaEditor::setPlayChoices (int antiClick, bool gritShut)
{
    auto& s = proc.song; if (s.antiClick == antiClick && s.gritShut == gritShut) return; const bool click = s.antiClick != antiClick;
    proc.history.settings (click ? (antiClick != 0 ? "ANTI-CLICK " + juce::String (antiClick) + " MS" : juce::String ("ANTI-CLICK OFF")) : juce::String (gritShut ? "8CH GRIT: SHUT TRACKS CORRECTED" : "8CH GRIT: AS EARLIER BUILDS"));
    proc.withLock ([&] { s.antiClick = (uint8_t) juce::jlimit (0, 2, antiClick); s.gritShut = gritShut; });
    setStatus ((click ? antiClickText (s, proc.getSampleRate(), proc.player.options.model) : gritShutText (s)).upToFirstOccurrenceOf (" (", false, false) + (s.usesPlayChoices() ? " - UNDO PUTS IT BACK; SAVED, THE SONG NEEDS THIS VERSION OR LATER" : " - UNDO PUTS IT BACK")); refreshAll();
}
juce::String PaulaEditor::noteReleaseText (const prv::Song& song)
{
    return song.noteRelease ? "NOTE RELEASE: ON - A NEW NOTE LETS THE ONE BEFORE IT RELEASE, AS THE KEYS DO (BACK TO CUTTING IT...)" : "NOTE RELEASE: OFF - A NEW NOTE CUTS THE ONE BEFORE IT ON ITS TRACK, AS THIS SONG WAS SAVED (TURN IT ON...)";
}
void PaulaEditor::setNoteRelease (bool on)
{
    auto& s = proc.song; if (s.noteRelease == on) return;
    proc.history.settings (on ? "NOTE RELEASE ON" : "NOTE RELEASE OFF"); proc.withLock ([&] { s.noteRelease = on; });
    setStatus (noteReleaseText (s).upToFirstOccurrenceOf (" (", false, false) + (s.usesNoteRelease() ? " - UNDO PUTS IT BACK; SAVED, THE SONG NEEDS THIS VERSION OR LATER" : " - UNDO PUTS IT BACK")); refreshAll();
}
bool PaulaEditor::notesLegacy (const prv::Song& song) { return song.noteTimingLegacy || song.lateLevelLegacy; }   // (NEW-102, NEW-103, NEW-105: one switch)
juce::String PaulaEditor::noteTimingText (const prv::Song& song)
{
    return notesLegacy (song) ? juce::String ("NOTES: LEGACY - ") + (song.noteTimingLegacy ? "SOME LATE NOTES LOST, DELAYED ONES AT FULL VOLUME" : "LATE NOTES (GROOVE, MXX) AT FULL VOLUME, NOT THEIR CXX") + ", AS THIS SONG WAS SAVED"
                                 : juce::String ("NOTES: CORRECTED TIMING - EVERY LATE, EARLY AND DELAYED NOTE AS WRITTEN");
}
void PaulaEditor::chooseNoteTiming()
{
    juce::Component::SafePointer<PaulaEditor> safe (this); const bool legacy = notesLegacy (proc.song);
    if (! legacy && ! proc.song.usesNoteTiming() && ! proc.song.usesLateLevel()) { setStatus ("NO NOTE IN THIS SONG PLAYS DIFFERENTLY EITHER WAY"); return; }
    if (legacy)
        choice.show (*this, "IN THIS SONG A LATE NOTE (MXX OR GROOVE) BEFORE AN EARLY ONE IS LOST, OR A LATE OR DELAYED NOTE (GROOVE, MXX, EDX) IGNORES ITS CXX. CORRECT THEM?",
                     { "CORRECT: PLAY THEM AS WRITTEN (THE SONG WILL SOUND DIFFERENT THERE; UNDO PUTS IT BACK; SAVED, IT NEEDS THIS VERSION OR LATER)", "KEEP THEM AS SAVED" },
                     [safe] (int a) { if (safe != nullptr && a == 0) safe->setNoteTiming (false); });
    else
        choice.show (*this, "THIS SONG'S LATE, EARLY AND DELAYED NOTES PLAY AS WRITTEN. GO BACK TO THE LEGACY TIMING, AS BUILDS BEFORE PLAYED THEM?",
                     { "BACK TO LEGACY TIMING (UNDO PUTS IT BACK)", "KEEP THE CORRECTED TIMING" },
                     [safe] (int a) { if (safe != nullptr && a == 0) safe->setNoteTiming (true); });
}
void PaulaEditor::setNoteTiming (bool legacy)
{
    if (proc.song.noteTimingLegacy == legacy && proc.song.lateLevelLegacy == legacy) return;
    proc.history.settings (legacy ? "NOTE TIMING: LEGACY" : "NOTE TIMING: CORRECTED");
    proc.withLock ([&] { proc.song.noteTimingLegacy = proc.song.lateLevelLegacy = legacy; });
    setStatus (legacy ? "NOTES: LEGACY TIMING, AS BUILDS BEFORE PLAYED THEM (UNDO PUTS IT BACK)" : "NOTES CORRECTED: EVERY ONE AS WRITTEN (UNDO PUTS THEM BACK; SAVED, THE SONG NEEDS THIS VERSION OR LATER)");
    refreshAll();
}

void PaulaEditor::setLatencyMode (bool performance, bool takeOutHighLatency)
{
    const double rate = std::max (1.0, proc.getSampleRate());
    auto ms = [rate] (int smp) { return juce::String (smp * 1000.0 / rate, 1) + " MS"; };
    if (performance)
    {
        proc.enterPerformance (takeOutHighLatency);
        const int out = (int) proc.perfSkippedIds.size();
        setStatus ("PERFORMANCE: KEYS DIRECT (NOT THROUGH THE TRACK'S EFFECTS) - PLAYING LATENCY " + ms (proc.playingLatencySamples())
                   + (out > 0 ? " - " + juce::String (out) + " EFFECT" + (out == 1 ? "" : "S") + " OUT WHILE PERFORMING" : juce::String()) + " - " + proc.bufferAdvice());
    }
    else
    {
        const int back = (int) proc.perfSkippedIds.size();
        proc.leavePerformance();
        setStatus ("STUDIO: FULL DELAY COMPENSATION, THE SCREEN WITH WHAT'S HEARD" + (back > 0 ? " - " + juce::String (back) + " EFFECT" + (back == 1 ? "" : "S") + " BACK IN THE SOUND" : juce::String())
                   + " - KEYS " + (proc.player.directAudition.load() ? "DIRECT" : "THROUGH THE TRACK'S EFFECTS") + " AS BEFORE");
    }
    mixer.refresh();
}

void PaulaEditor::openTiming()
{
    // (Production Workflow D16 DIAGNOSTIC) the timing and latency page over the current page: read only - nothing about the sound changes
    if (timing.getParentComponent() == nullptr) { addChildComponent (timing); timing.onClosed = [this] { pattern.grabKeyboardFocus(); }; }
    if (auto* page = pageComponent()) timing.setBounds (page->getBounds());
    timing.open();
    setStatus ("DIAGNOSTIC: TIMING AND LATENCY - READ ONLY, NOTHING ABOUT THE SOUND CHANGES (CLOSE OR ESC)");
}

void PaulaEditor::goHome()
{
    // (item 53) the tracker's main screen: the pattern view, its panels and the pattern taking the keys; playback is not touched
    if (proc.editorState.view != View::Pattern) setView (View::Pattern);
    refreshAll();
    pattern.grabKeyboardFocus();
    setStatus ("HOME: THE TRACKER" + juce::String (proc.player.isPlaying() ? " (STILL PLAYING)" : ""));
}

void PaulaEditor::setDirectAudition (bool on)
{
    // (Production Workflow, PW CP2 review s3) where the keys are heard: through the selected track's strip (its effects, level, sends
    // and delay compensation - as a plug-in instrument's keys), or DIRECT AUDITION (outside the tracks, as before). An app setting:
    // no song changes. The sample browser's preview is always direct
    proc.player.directAudition.store (on);
    prv::prefs().setValue ("directAudition", on); prv::prefs().saveIfNeeded();
    setStatus (on ? "KEYS: DIRECT AUDITION - THE TRACKS' EFFECTS ARE NOT HEARD ON WHAT YOU PLAY (RIGHT-CLICK EDIT TO CHANGE)"
                  : "KEYS: THROUGH TRACK " + juce::String (proc.editorState.track + 1) + "'S EFFECTS - THE SELECTED TRACK, AS ITS NOTES (RIGHT-CLICK EDIT TO CHANGE)");
}

void PaulaEditor::recordValue (int track, char letter, float value, int& lastWritten)
{
    const int v = juce::jlimit (0, 255, juce::roundToInt (value * 255.0f));
    if (v == lastWritten) return;   // (the same as the last value written: nothing new)
    const int b = proc.song.safeBlock (proc.player.uiBlock.load());
    const auto& blk = proc.song.blocks[(size_t) b];
    const int line = juce::jlimit (0, blk.lines - 1, proc.player.uiLine.load());
    const uint8_t cmd = prv::cmdLetter (letter);
    const auto& c = blk.at (line, track);
    int column = -1;
    if ((c.cmd == 0 && c.param == 0) || c.cmd == cmd) column = 0;
    else if ((c.cmd2 == 0 && c.param2 == 0) || c.cmd2 == cmd) column = 1;
    if (column < 0)
    {
        setStatus ("REC AUTO: LINE " + juce::String (line).paddedLeft ('0', 3) + " OF TRACK " + juce::String (track + 1) + " HAS NO FREE EFFECT COLUMN - SKIPPED");
        return;
    }
    if (! recPass) { proc.history.structure ("RECORD AUTOMATION"); recPass = true; }
    proc.withLock ([&]
    {
        auto& cell = proc.song.blocks[(size_t) b].at (line, track);
        if (column == 0) { cell.cmd = cmd; cell.param = (uint8_t) v; }
        else { cell.cmd2 = cmd; cell.param2 = (uint8_t) v; }
    });
    lastWritten = v;
    pattern.repaint();
}

void PaulaEditor::recordAutomation()
{
    const auto& st = proc.editorState;
    const bool on = st.recAuto && st.editMode && proc.player.isPlaying();
    const int nt = proc.song.numTracks;
    // track knobs (V / J)
    for (int t = 0; t < prv::kMaxTracks; ++t)
        for (int k = 0; k < prv::kTrackKnobs; ++k)
        {
            const float v = t < nt ? targetValue (proc.song.mixer.trackAuto[t][k]) : -1.0f;
            float& seen = recSeenTrack[t][k];
            if (! on || v < 0 || seen < 0) { seen = v; continue; }
            if (std::abs (v - seen) < 0.002f) continue;
            seen = v;
            // (the pattern moving it isn't the hand moving it)
            const float lane = proc.player.laneValue (0, t, k);
            if (lane >= 0 && std::abs (lane - v) < 0.006f) continue;
            recordValue (t, k == 0 ? 'V' : 'J', v, recLastTrack[t][k]);
        }
    // a plug-in / MIDI-out instrument's own knobs (L / Q / H / W) on the track playing it
    static const char letters[prv::kInstrumentKnobs] = { 'L', 'Q', 'H', 'W' };
    for (int i = 0; i < prv::kMaxInstruments; ++i)
    {
        const auto& in = proc.song.instruments[(size_t) i];
        if (! in.isPlugin()) continue;
        for (int k = 0; k < prv::kInstrumentKnobs; ++k)
        {
            const float v = targetValue (in.knobs[k]);
            float& seen = recSeenInst[i][k];
            if (! on || v < 0 || seen < 0) { seen = v; continue; }
            if (std::abs (v - seen) < 0.002f) continue;
            seen = v;
            const float lane = proc.player.laneValue (1, i, k);
            if (lane >= 0 && std::abs (lane - v) < 0.006f) continue;
            int track = -1;
            for (int t = 0; t < nt && track < 0; ++t) if (proc.player.uiTrackInstr[t].load() == i) track = t;
            if (track < 0) continue;
            recordValue (track, letters[k], v, recLastInst[i][k]);
        }
    }
    if (! on)
    {
        // a new pass next time (its own undo step), and nothing counts as already written
        recPass = false;
        for (auto& a : recLastTrack) for (auto& x : a) x = -1;
        for (auto& a : recLastInst) for (auto& x : a) x = -1;
    }
}

bool PaulaEditor::exportSamplesTo (const juce::File& folder, int& written, juce::String& error)
{
    written = 0;
    if (! folder.isDirectory() && ! folder.createDirectory()) { error = "Couldn't create " + folder.getFullPathName(); return false; }
    std::vector<prv::Instrument> copies;
    // (PR-AUD-001) a read on the message thread - the only one that changes the song - needs no audio lock; copying every
    // sample used to happen while the audio waited
    copies.assign (proc.song.instruments.begin(), proc.song.instruments.end());
    for (int i = 0; i < (int) copies.size(); ++i)
    {
        const auto& in = copies[(size_t) i];
        if (! in.hasData()) continue;
        const juce::String name = juce::String (i + 1).paddedLeft ('0', 2) + " "
                                + juce::File::createLegalFileName (in.name.empty() ? juce::String ("SAMPLE") : juce::String (in.name)) + ".wav";
        auto f = folder.getChildFile (name);
        if (! prv::writeInstrumentWav (in, f, error)) return false;
        ++written;
    }
    return true;
}

void PaulaEditor::exportSamples()
{
    auto& st = proc.editorState;
    juce::File start = prv::startFolder (st.lastFolder, "songFolder");
    chooser = std::make_unique<juce::FileChooser> ("Choose a folder for the samples", exportsFolder (start));
    juce::Component::SafePointer<PaulaEditor> safe (this);
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories, [safe] (const juce::FileChooser& fc)
    {
        if (safe == nullptr) return;
        const auto dir = fc.getResult();
        if (dir == juce::File()) return;
        int n = 0;
        juce::String err;
        if (safe->exportSamplesTo (dir, n, err)) safe->setStatus ("EXPORTED " + juce::String (n) + " SAMPLES TO " + dir.getFileName());
        else safe->setStatus ("ERROR: " + err);
    });
}
