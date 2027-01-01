// Paula's Revenge - the main window's MUTATOR / POLAR layout (UI-2)
//
// The approved UI-1 design (docs/gui/accepted/ui1, the geometry of ui/modern/ModernMainPreview.cpp) built from the
// window's own controls: every key here is the one the retro layout shows, with the same callback, so the commands,
// the keyboard and the saved state are untouched. Only the layout and the drawing differ. The other 21 skins keep
// PaulaEditor::resized()'s retro layout; the other pages (mixer, params...) keep theirs until UI-3 to UI-5.
#include "ui/PolarMenu.h"
#include "PluginEditor.h"
#include "SystemMotion.h"
#include "Diagnostics.h"
#include "ui/modern/ModernTheme.h"
#include "ui/modern/PolarPaint.h"

namespace md = prv::ui::modern;

float PaulaEditor::modernScaleFor (int w, int h, int uiZoom)
{
    // the concept's 1440 x 940 at 1.0; A- / A+ step the size by 6% each (the retro layout's zoom, kept)
    const float base = juce::jlimit (0.9f, 3.0f, std::min ((float) w / 1440.0f, (float) h / 940.0f));
    // (PW.7) POLAR: the approved reference keeps its own pixels at 1440 and above - a larger window has more room, not larger keys (A- / A+ does
    // that) - and is about a tenth smaller below, as its own breakpoint is
    return juce::jlimit (0.8f, 3.4f, juce::jlimit (0.89f, 1.0f, std::min ((float) w / 1440.0f, (float) h / 900.0f)) * (1.0f + 0.06f * (float) uiZoom));
}

int PaulaEditor::cpuPercent() const
{
    // the share of each audio callback's time that processBlock used, averaged over about a second. It is the
    // measurement DIAGNOSTICS already makes on every block (two clock reads), so the read-out adds nothing to the
    // audio thread: this reads one atomic on the message thread
    if (! proc.audioRunning.load (std::memory_order_relaxed)) return -1;
    return juce::roundToInt (prv::Diagnostics::get().counts().avgLoad * 100.0);
}

void PaulaEditor::initModern()
{
    // the controls this layout draws in the modern style (the property is read only under MUTATOR / POLAR)
    for (auto* c : std::initializer_list<juce::Component*> {
            &helpBtn, &newBtn, &loadBtn, &saveBtn, &saveAsBtn, &undoBtn, &redoBtn, &fullVelBtn, &noteOffsBtn, &autoInstBtn, &zoomOut, &zoomIn, &outMeter,
            &playSongBtn, &playBlockBtn, &stopBtn, &editBtn, &captureBtn, &loopBtn, &followBtn, &panelsBtn, &tempoBox, &speedBox, &octBox, &stepBox,
            &a500Btn, &a1200Btn, &a4000Btn, &cleanBtn, &s950Btn, &s1000Btn, &steppedBtn, &eightBitBtn, &crunchBtn, &ledBtn, &sepSlider, &volSlider,
            &viewBtn, &mixerBtn, &statusLabel, &specBtn, &fx2Btn, &recAutoBtn, &grooveBtn, &radioBtn, &autoBtn, &liveBtn, &spectrum,
            &pattern, &sequence, &blockPanel, &instruments, &seqFold, &blockFold, &instFold,
            &menuBtn, &saveModBtn, &renderWavBtn, &exportSamplesBtn, &fileMoreBtn, &viewMoreBtn, &trkBox })
        c->getProperties().set ("prvModern", true);
    for (auto* b : { &followBtn, &viewBtn, &panelsBtn, &specBtn, &fx2Btn, &autoBtn, &recAutoBtn, &grooveBtn, &radioBtn, &liveBtn })
{ b->getProperties().set ("prvTab", true); b->getProperties().set ("prvRect", true); }   // (prvRect: straight sides under POLAR, revision 2)
    loopBtn.getProperties().set ("prvKind", (int) md::KeyKind::Secondary);
    // (Mac feedback MF-003) SONG / BLOCK lit with LOOP's glow and outline when their mode plays (syncPlayKeys: POLAR only; the kind
    // matters only for a lit key, so the other modern skins, which never light them, look as before)
    for (auto* b : { &playSongBtn, &playBlockBtn }) b->getProperties().set ("prvKind", (int) md::KeyKind::Secondary);
    helpBtn.getProperties().set ("prvShort", "?");
    zoomOut.getProperties().set ("prvShort", juce::String::fromUTF8 ("A\xe2\x88\x92"));
    for (auto* b : { &fileMoreBtn, &viewMoreBtn }) b->getProperties().set ("prvShort", juce::String::fromUTF8 ("MORE \xe2\x96\xbe"));

    menuBtn.onClick = [this] { showAppMenu(); };   // (POLAR revision 2: the grouped menu; Cmd+K is the list as before)
    audioBtn.getProperties().set ("prvModern", true);
    audioBtn.getProperties().set ("prvDropdown", true);
    // (PG-023) TABLE: POLAR's bottom row, drawn as its neighbours (a tab, straight sides)
    for (auto* p : { "prvModern", "prvTab", "prvRect" }) { tableNavBtn.getProperties().set (p, true); phrasesNavBtn.getProperties().set (p, true); breakNavBtn.getProperties().set (p, true); }
    audioBtn.setWantsKeyboardFocus (false);
    audioBtn.setMouseClickGrabsKeyboardFocus (false);
    audioBtn.onClick = [this] { showAudioModelMenu(); };
    addChildComponent (audioBtn);
    addChildComponent (masterDial);
    saveModBtn.onClick = [this] { exportMod(); };
    renderWavBtn.onClick = [this] { exportWav(); };
    exportSamplesBtn.onClick = [this] { exportSamples(); };
    fileMoreBtn.onClick = [this] { showOverflow (fileMoreBtn, fileOverflow); };
    viewMoreBtn.onClick = [this] { showOverflow (viewMoreBtn, viewOverflow); };
    trkBox.onChange = [this] (int v)
    {
        // TRK: the cursor to any track (D4: the pattern shows a page of them; this reaches the rest)
        auto& st = proc.editorState;
        st.track = juce::jlimit (0, proc.song.numTracks - 1, v - 1);
        pattern.resized();
        pattern.repaint();
        setStatus ("TRACK " + juce::String (st.track + 1) + " OF " + juce::String (proc.song.numTracks));
    };
    for (auto* b : { &fullBtn, &barFx2Btn, &barArrBtn, &barFocusBtn }) b->getProperties().set ("prvModern", true);
    fullBtn.onClick = [this] { std::vector<prv::ui::PaletteItem> app; if (addAppCommands) addAppCommands (app); for (auto& a : app) if (a.name == "TOGGLE FULL SCREEN" && a.action) { a.action(); return; } };
    barFx2Btn.onClick = [this] { fx2Btn.triggerClick(); }; barArrBtn.onClick = [this] { sequence.arrangerBtn.onClick(); }; barFocusBtn.onClick = [this] { panelsBtn.triggerClick(); };
    for (auto* b : { &fullBtn, &barFx2Btn, &barArrBtn, &barFocusBtn, &menuBtn, &saveModBtn, &renderWavBtn, &exportSamplesBtn, &fileMoreBtn, &viewMoreBtn })
    {
        b->setWantsKeyboardFocus (false);
        b->setMouseClickGrabsKeyboardFocus (false);
        addChildComponent (*b);
    }
    for (auto* sl : { &sepSlider, &volSlider })
    {
        auto was = sl->onChange;
        sl->onChange = [this, was] (float v) { if (was) was (v); repaint (mr.sepText.getUnion (mr.volVal).toNearestInt().expanded (2)); };
    }
    trkBox.setWantsKeyboardFocus (false);
    addChildComponent (trkBox);
    addChildComponent (sepSlider);
    addChildComponent (volSlider);
}

void PaulaEditor::showOverflow (PixButton& from, const std::vector<PixButton*>& keys)
{
    // MORE: the keys that did not fit, by name (ticked when on); choosing one clicks it
    juce::PopupMenu m;
    for (size_t i = 0; i < keys.size(); ++i)
        m.addItem ((int) i + 1, md::symbols (keys[i]->getButtonText()).replaceCharacter ('\n', ' '), keys[i]->isEnabled(), keys[i]->getToggleState());
    juce::Component::SafePointer<PaulaEditor> safe (this);
    std::vector<juce::Component::SafePointer<PixButton>> ks;
    for (auto* k : keys) ks.emplace_back (k);
    prv::ui::styleMenu (m); m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&from), [safe, ks] (int r)
    {
        if (safe == nullptr || r <= 0 || ks[(size_t) r - 1] == nullptr) return;
        ks[(size_t) r - 1]->triggerClick();
    });
}

void PaulaEditor::layoutModernChrome (juce::Rectangle<int>& main)
{
    md::setLive (modernScaleFor (getWidth(), getHeight(), proc.editorState.uiZoom));
    layoutPolarR2 (main);
}

void PaulaEditor::setModernKeysBuffered (bool on)
{
    // the keys and value boxes keep their drawn face in an image (redrawn when they change: a click, a hover, a value),
    // so a whole-window repaint does not redraw fifty-odd lit keys (UI2_REPORT, GUI performance)
    std::function<void (juce::Component&)> walk = [&] (juce::Component& c)
    {
        for (auto* ch : c.getChildren())
        {
            if (dynamic_cast<prv::ui::PixButton*> (ch) != nullptr || dynamic_cast<prv::ui::NumberBox*> (ch) != nullptr)
            {
                if (ch->getProperties().contains ("prvModern") || ch->getParentComponent() != this) ch->setBufferedToImage (on);
            }
            else if (ch == &sequence || ch == &blockPanel || ch == &instruments) walk (*ch);
        }
    };
    walk (*this);
    for (auto* c : std::initializer_list<juce::Component*> { &sequence, &blockPanel, &instruments, &seqFold, &blockFold, &instFold }) c->setBufferedToImage (on);
}

void PaulaEditor::layoutModernPanels (juce::Rectangle<int>& main, int fold)
{
    // the left column: SEQUENCE, BLOCK, INSTRUMENTS at the approved sizes; a taller window gives both lists more rows,
    // a shorter one first folds away the instrument waveform, then a sequence row (no list under two rows)
    const auto& t = md::live();
    auto S = [&] (float v) { return t.s (v); };
    auto mainF = main.toFloat();
    // (PW.7) the approved column: SEQUENCE, BLOCK and INSTRUMENTS, 24 % of the room (26 % below 1440); BLOCK has its rows, the lists share the rest
    auto col = mainF.removeFromLeft (std::max (S (260), mainF.getWidth() * (getWidth() < 1440 ? 0.26f : 0.24f)));
    mainF.removeFromLeft (S (9));
    const float gap7 = S (7), foldH7 = S (34), blk = (fold & 2) == 0 ? S (150) : foldH7;   // (PW.19: its pages' row with it)
    
    const bool s7 = (fold & 1) == 0, i7 = (fold & 4) == 0;
    const float room = col.getHeight() - blk - 2 * gap7, fixedSeq = S (113), fixedInst = S (152);
    const float lists = std::max (0.0f, room - fixedSeq - fixedInst);
    const float seq = ! s7 ? foldH7 : ! i7 ? room - foldH7 : fixedSeq + std::max (S (68), std::min (lists - S (102), lists * (lists < S (330) ? 0.375f : 0.46f)));
    (s7 ? (juce::Component&) sequence : (juce::Component&) seqFold).setBounds (col.removeFromTop (seq).toNearestInt()); col.removeFromTop (gap7);
    ((fold & 2) == 0 ? (juce::Component&) blockPanel : (juce::Component&) blockFold).setBounds (col.removeFromTop (blk).toNearestInt()); col.removeFromTop (gap7);
    if (i7) instruments.setBounds (col.toNearestInt()); else instFold.setBounds (col.removeFromTop (foldH7).toNearestInt());
    main = mainF.toNearestInt();
    return;
}

void PaulaEditor::paintModern (juce::Graphics& g)
{
    const auto& t = md::live();
    auto S = [&] (float v) { return t.s (v); };
    // the parts that only change with the layout (the window, the title area, the wordmark, the pattern's plate, bezel
    // and POLAR's edge) are drawn once into an image at the screen's scale and reused; the read-outs are drawn over it
    const float ds = (float) g.getInternalContext().getPhysicalPixelScaleFactor();
    const juce::String key = juce::String ((int) logoMark.isVisible()) + " " + juce::String (getWidth()) + "x" + juce::String (getHeight()) + " " + juce::String (ds) + " " + " "
                           + juce::String (t.scale) + " " + mr.patternPlate.toString() + " " + pattern.getBounds().toString() + juce::String ((int) pattern.isVisible())
                           + spectrum.getBounds().toString() + juce::String ((int) spectrum.isVisible()) + mr.patternBar.toString() + mr.patternFoot.toString() + mr.songBox.toString() + juce::String ((int) lane.isVisible()) + juce::String ((int) mr.tools.isEmpty());
    if (key != modernBackKey || ! modernBack.isValid())
    {
        modernBackKey = key;
        modernBack = juce::Image (juce::Image::RGB, std::max (1, juce::roundToInt ((float) getWidth() * ds)), std::max (1, juce::roundToInt ((float) getHeight() * ds)), false);
        juce::Graphics bg (modernBack);
        bg.addTransform (juce::AffineTransform::scale (ds));
        paintModernBack (bg);
    }
    g.drawImage (modernBack, getLocalBounds().toFloat());
    paintModernFront (g);
}

void PaulaEditor::paintModernBack (juce::Graphics& g)
{
    const auto& t = md::live();
    auto S = [&] (float v) { return t.s (v); };
    md::paint::window (g, getLocalBounds().toFloat(), t);
    if (! mr.nav.isEmpty())
    {
        namespace P = md::polar;
        auto band = [&] (juce::Rectangle<float> r, juce::Colour a, juce::Colour b) { g.setGradientFill (juce::ColourGradient (a, 0, r.getY(), b, 0, r.getBottom(), false)); g.fillRect (r); };
        auto rule = [&] (float y, juce::uint32 c, float h = 1.0f) { g.setColour (P::col::of (c)); g.fillRect (0.0f, std::round (y), (float) getWidth(), std::max (1.0f, S (h))); };
        band (mr.title, P::col::of (0x282e39), P::col::of (0x202630));
        g.setColour (P::col::of (0x151a22)); g.fillRect (0.0f, mr.title.getBottom(), (float) getWidth(), mr.nav.getY() - mr.title.getBottom());
        g.setColour (P::col::of (0x1b232d)); g.fillRect (mr.nav); rule (mr.nav.getY() - S (1), 0x394b58, 1.6f); rule (mr.nav.getBottom() - 1, 0x394b58);
        if (! mr.tools.isEmpty()) { g.setColour (P::col::of (0x18202a)); g.fillRect (mr.tools); rule (mr.tools.getBottom() - 1, 0x2d3b48); }
        g.setColour (P::col::of (0x1a212b)); g.fillRect (mr.footer); rule (mr.footer.getY(), 0x394b58);
        {   // the mark and the name
            if (! logoMark.isVisible()) { prv::ui::LogoMark::drawStill (g, mr.title, S (1)); prv::ui::LogoMark::drawName (g, mr.title, S (1), mr.songBox.getX()); }   // (PW.10: else it draws itself; PW.13: the name with it)
        }
        g.setGradientFill (juce::ColourGradient (P::col::of (0x2b333e), 0, mr.songBox.getY(), P::col::of (0x222a34), 0, mr.songBox.getBottom(), false)); g.fillRoundedRectangle (mr.songBox, S (4));
        g.setColour (P::col::of (0x465866)); g.drawRoundedRectangle (mr.songBox.reduced (0.5f), S (4), std::max (1.0f, S (1)));
        paintModernPlate (g);
        return;
    }
    // the title area: a hard rule under it
    g.setColour (prv::ui::pc (0xff1b2029));
    g.fillRect (mr.title);
    g.setGradientFill (juce::ColourGradient (prv::ui::pc (0xff232934), 0, 0, prv::ui::pc (0xff1b2029), 0, mr.title.getBottom(), false));
    g.fillRect (mr.title);
    g.setColour (prv::ui::pc (0xff0b0e13));
    g.fillRect (mr.title.withY (mr.title.getBottom() - S (1)).withHeight (S (1)));
    // the wordmark (only as wide as the room left of the song)
    if (mr.songBox.getX() - S (24) > S (300)) md::paint::wordmark (g, juce::Rectangle<float> (S (14), S (3), std::min (S (520), mr.songBox.getX() - S (30)), S (46)), t);
    // the song's key box
    md::paint::key (g, mr.songBox, t, {}, false, md::KeyKind::Normal, {});
    paintModernPlate (g);
}

void PaulaEditor::paintModernFront (juce::Graphics& g)
{
    if (tabsLaidOut && ! loadTitleArea.isEmpty())   // (PW.7) LOAD INTO INSTRUMENT, over its tabs
        md::polar::pageTitle (g, loadTitleArea, md::live(), "LOAD INTO INSTRUMENT " + juce::String::toHexString (proc.editorState.instrument + 1).toUpperCase().paddedLeft ('0', 2), juce::String (proc.song.instruments[(size_t) proc.editorState.instrument].name).toUpperCase());
    const auto& t = md::live();
    auto S = [&] (float v) { return t.s (v); };
    // (PG-014, Option A, approved) subtle vertical dividers between the transport's adjacent read-outs - BPM | SPD | OCT |
    // STEP, and one each side of the group. Nothing moves; colours and type are as they were.
    // the song, the amber dot while it has unsaved changes
    {
        const auto f = t.label (md::polar::css (14));
        const juce::String song = "\"" + (proc.song.name.empty() ? juce::String ("UNTITLED") : juce::String (proc.song.name)) + "\"";
        const float sw = std::min (juce::GlyphArrangement::getStringWidth (f, song), mr.songBox.getWidth() - S (40));
        md::paint::text (g, song, mr.songBox.withTrimmedRight (S (18)).withSizeKeepingCentre (sw + S (4), mr.songBox.getHeight()), f, t.text, juce::Justification::centred);
        if (proc.history.isDirty())
            md::paint::led (g, { mr.songBox.getCentreX() - S (9) + sw * 0.5f + S (12.0f), mr.songBox.getCentreY() }, S (9), t, true, t.amber, 0.5f);
    }
    paintPatternFrame (g);
    if (! autosaveOn()) md::paint::text (g, "AUTOSAVE OFF", mr.autosaveNote, t.label (md::polar::css (12)), t.amber, juce::Justification::centredRight);
    // (Production Workflow item 56, D15) POLAR's playback clock: the time heard / one pass of the song or of the block playing
    if (! mr.clock.isEmpty())
        md::paint::text (g, clockShown, mr.clock, t.label (md::polar::css (14)), t.text, juce::Justification::centredRight);
    // CPU (D2)
    {
        const int c = cpuPercent();
        const auto col = c >= 90 ? t.hot : c >= 70 ? t.amber : t.muted;
        md::paint::text (g, t.caps (c < 0 ? juce::String ("CPU --") : "CPU " + juce::String (c) + "%"), mr.cpu, t.label (md::polar::css (11)), c < 70 ? md::polar::col::of (0xaeb9c5) : col,
                         juce::Justification::centredRight);
    }
    // SEP / VOL: names and values
    }

void PaulaEditor::paintModernPlate (juce::Graphics& g)
{
    const auto& t = md::live();
    auto S = [&] (float v) { return t.s (v); };
    // the pattern's plate (with the spectrum at its foot) and the bezel round the screen
    if (! mr.patternPlate.isEmpty())
    {
        md::polar::panel (g, mr.patternPlate, t);
        g.setColour (md::polar::col::of (0x101820));
        if (pattern.isVisible()) g.fillRect (mr.patternPlate.reduced (S (1)).withTop (mr.patternBar.isEmpty() ? (float) pattern.getY() : mr.patternBar.getBottom()).withBottom (mr.patternFoot.isEmpty() ? mr.patternPlate.getBottom() - S (1) : mr.patternFoot.getY()));
        g.setColour (md::polar::col::panelEdge);
        if (! mr.patternFoot.isEmpty()) g.fillRect (mr.patternFoot.withHeight (1.0f));
        if (lane.isVisible() && ! mr.patternBar.isEmpty()) g.fillRect (mr.patternBar.withHeight (1.0f));
    }
    else if (! mr.patternPlate.isEmpty())
    {
        md::paint::plate (g, mr.patternPlate, t, {});
        if (pattern.isVisible())
        {
            g.setColour (t.bezel);
            g.fillRoundedRectangle (pattern.getBounds().toFloat().expanded (S (3)), S (6));
        }
        if (pattern.isVisible())
        {
            // POLAR's signature: the lit edge down the pattern's left, with its notches
            const float bottom = spectrum.isVisible() ? (float) spectrum.getBottom() : (float) pattern.getBottom();
            auto edge = juce::Rectangle<float> ((float) pattern.getX() - S (12), (float) pattern.getY(), S (3), bottom - (float) pattern.getY());
            juce::Path ep; ep.addRectangle (edge); md::paint::glowFill (g, ep, t.accent, S (4), 0.7f);
            g.setColour (t.accent); g.fillRect (edge);
            for (int k = 0; k < 3; ++k)
            {
                const float ny = edge.getY() + edge.getHeight() * (0.15f + 0.35f * (float) k);
                juce::Path tri; tri.addTriangle (edge.getRight(), ny - S (6), edge.getRight() + S (6), ny, edge.getRight(), ny + S (6));
                g.fillPath (tri);
            }
        }
    }
}

// (PW.10, item 25) the animated logo: off, this is one comparison 15 times a second. Shown but held - recording, out of sight - it rests where it is, unpainted;
// with the Mac's Reduce Motion it goes back to the still mark
void PaulaEditor::tickLogo()
{
    if (! logoWanted && ! logoMark.isVisible()) return;
    if (logoCheck == 0)
    {
        logoReduced = logoReduceHook ? logoReduceHook() : prv::systemReducesMotion();
        auto* peer = getPeer(); logoHidden = peer == nullptr ? ! logoCheckHook : peer->isMinimised() || ! isShowing() || (! peer->isFocused() && prv::windowIsCovered (peer->getNativeHandle()));   // (PW.12: the window being typed in is never taken for a covered one)
    }
    logoCheck = (logoCheck + 1) % 8;
    const bool show = logoWanted && ! mr.nav.isEmpty() && ! logoReduced;
    if (show != logoMark.isVisible()) { logoMark.setVisible (show); repaint (logoMark.getBounds().expanded (2)); }
    logoMark.tick (show && ! logoHidden && ! logoRecording(), juce::Time::getMillisecondCounterHiRes());
}
void PaulaEditor::setAnimatedLogo (bool on)
{
    prv::ui::LogoMark::setWanted (on); logoWanted = on; logoCheck = 0; tickLogo();
    setStatus (! on ? "ANIMATED LOGO OFF" : logoReduced ? "ANIMATED LOGO ON - BUT YOUR SYSTEM ASKS FOR REDUCED MOTION, SO IT STAYS STILL" : "ANIMATED LOGO ON - IT RESTS WHILE YOU RECORD");
}
// (PW.12, brief s13) why it stands still, in the menu's own line; empty: it moves, or it is off
juce::String PaulaEditor::logoRestsBecause() const
{
    if (! logoWanted) return {};
    if (logoReduceHook ? logoReduceHook() : prv::systemReducesMotion())
       #if JUCE_MAC
        return "Still: Reduce Motion is on in System Settings > Accessibility";
       #else
        return "Still: reduced motion is on in the system's settings";
       #endif
    if (logoRecording()) return "Resting while you record (EDIT is on and playing)";
    return {};
}
bool PaulaEditor::logoRecording() const
{
    const auto rec = proc.recorder.state();
    return rec == prv::TakeRecorder::State::Armed || rec == prv::TakeRecorder::State::Recording || chords.isRecording() || livePage.recording()
           || (proc.editorState.editMode && proc.player.isPlaying());   // (EDIT on and playing: notes and REC AUTO are being written)
}

void PaulaEditor::tickModern()
{
    // the CPU figure and the song's name / unsaved dot: repainted when they change
    const int c = cpuPercent();
    if (c != cpuShown) { cpuShown = c; repaint (mr.cpu.toNearestInt().expanded (2)); }
    {
        const auto txt = clockText();
        if (txt != clockShown) { clockShown = txt; repaint (mr.clock.toNearestInt().expanded (2)); }
    }
    {
        // (PW.7) the tools row, the pattern's bar and foot: redrawn when what they say changes
        const auto& st = proc.editorState;
        const auto now = focusText() + juce::String ((int) st.editMode) + juce::String ((int) proc.player.isPlaying()) + " " + juce::String (st.track) + " " + juce::String (st.line) + " " + juce::String (st.block) + " " + juce::String (st.instrument) + juce::String (proc.song.blocks[(size_t) proc.song.safeBlock (st.block)].name);
        if (now != chromeShown) { chromeShown = now; for (const auto& r : { mr.toolText, mr.patternBar, mr.patternFoot }) repaint (r.toNearestInt().expanded (1)); }
        const auto light = [] (PixButton& b, bool on) { if (b.getToggleState() != on) b.setToggleState (on, juce::dontSendNotification); };
        light (barFx2Btn, st.showFx2); light (barArrBtn, st.showLane); light (homeBtn, st.view == View::Pattern);
    }
    const juce::String song = juce::String (proc.song.name) + (proc.history.isDirty() ? "*" : "");
    if (song != songShown)
    {
        const bool resize = juce::String (proc.song.name) != songShown.trimCharactersAtEnd ("*");
        songShown = song;
        if (resize) resized();
        repaint (mr.title.toNearestInt());
    }
    if (audioBtn.isVisible()) updateAudioKeyText();   // (POLAR revision 2; MUTATOR since PG-020)
    // TRK follows the cursor; its range the song's tracks
    trkBox.setRange (1, proc.song.numTracks);
    trkBox.setValue (proc.editorState.track + 1);
}

void PaulaEditor::tickActivity()
{
    // (Production Workflow items 22 + 54, POLAR proof - owner approval before final integration) the five states kept apart: the
    // selected instrument (its row, as before), the tracks that play it in the song and in this block (from the song), triggered and
    // sounding (from the Player, at the heard time - VDC). Other skins: off, as before
    auto& st = proc.editorState;
    if (++actFrame >= 15 || st.block != actUsageBlock)
    {
        actFrame = 0; actUsageBlock = st.block;
        actUsage = prv::instrumentUsage (proc.song, proc.song.safeBlock (st.block));
    }
    const double sr = proc.getSampleRate() > 0 ? proc.getSampleRate() : 48000.0;
    const auto a = proc.player.activityAt (proc.audibleClock (true), (int64_t) std::lround (sr * 0.12));   // (a 120 ms flash)
    instruments.setActivity (true, actUsage, a.valid ? a.sounding : 0, a.valid ? a.triggered : 0);
    const int sel = st.instrument;
    if (pattern.setInstrumentTracks (sel >= 0 && sel < prv::kMaxInstruments ? actUsage.song[(size_t) sel] : 0u)) bankBar.repaint();
}

juce::String PaulaEditor::clockText() const
{
    // (Production Workflow item 56, D15) CURRENT / TOTAL: where the sound is (VDC: the row heard) against one pass of the song - or, in
    // BLOCK play, of the block. Worked out from the song's tempo, speed and timing commands (prv::songTimeline), twice a second.
    // A song that jumps back for ever says LOOP; one that stops on F00 says END
    auto* self = const_cast<PaulaEditor*> (this);
    const double now = juce::Time::getMillisecondCounterHiRes();
    const bool playing = proc.player.isPlaying();
    const bool blockMode = playing && proc.player.getMode() == prv::Player::Mode::Block;
    const auto heard = proc.shownPosition();
    const int blk = blockMode ? heard.block : proc.editorState.block;
    if (now - clockComputedMs > 500.0 || (blockMode && blk != clockBlockOf))
    {
        self->clockSong = prv::songTimeline (proc.song);
        self->clockBlock = prv::songTimeline (proc.song, proc.song.safeBlock (blk));
        self->clockBlockOf = blk;
        self->clockComputedMs = now;
    }
    auto mmss = [] (double s)
    {
        const int t = std::max (0, (int) std::floor (s + 1e-6));
        return juce::String (t / 60).paddedLeft ('0', 2) + ":" + juce::String (t % 60).paddedLeft ('0', 2);
    };
    const auto& tl = blockMode ? clockBlock : clockSong;
    double cur = 0.0;
    if (playing) cur = blockMode ? tl.at (0, heard.line) : tl.at (heard.seqPos, heard.line);
    else cur = tl.at (proc.editorState.seqPos, proc.editorState.line);
    const juce::String tail = tl.end == prv::SongTimeline::End::JumpedBack ? " LOOP" : tl.end == prv::SongTimeline::End::Stopped ? " END" : "";
    return (blockMode ? "BLOCK " : "") + mmss (std::max (0.0, cur)) + " / " + mmss (tl.total) + tail;
}
