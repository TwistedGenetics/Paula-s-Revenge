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
#include "ui/modern/ModernMainPreview.h"

namespace md = prv::ui::modern;

float PaulaEditor::modernScaleFor (int w, int h, int uiZoom)
{
    // the concept's 1440 x 940 at 1.0; A- / A+ step the size by 6% each (the retro layout's zoom, kept)
    const float base = juce::jlimit (0.9f, 3.0f, std::min ((float) w / 1440.0f, (float) h / 940.0f));
    // (PW.7) POLAR: the approved reference keeps its own pixels at 1440 and above - a larger window has more room, not larger keys (A- / A+ does
    // that) - and is about a tenth smaller below, as its own breakpoint is
    if (! prv::ui::Theme::skin.ledTitles) return juce::jlimit (0.8f, 3.4f, juce::jlimit (0.89f, 1.0f, std::min ((float) w / 1440.0f, (float) h / 900.0f)) * (1.0f + 0.06f * (float) uiZoom));
    return juce::jlimit (0.8f, 3.4f, base * (1.0f + 0.06f * (float) uiZoom));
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
            &viewBtn, &mixerBtn, &statusLabel, &skinBtn, &specBtn, &fx2Btn, &recAutoBtn, &grooveBtn, &radioBtn, &autoBtn, &liveBtn, &spectrum,
            &pattern, &sequence, &blockPanel, &instruments, &seqFold, &blockFold, &instFold,
            &menuBtn, &saveModBtn, &renderWavBtn, &exportSamplesBtn, &fileMoreBtn, &viewMoreBtn, &trkBox })
        c->getProperties().set ("prvModern", true);
    for (auto* b : { &followBtn, &viewBtn, &panelsBtn, &skinBtn, &specBtn, &fx2Btn, &autoBtn, &recAutoBtn, &grooveBtn, &radioBtn, &liveBtn })
{ b->getProperties().set ("prvTab", true); b->getProperties().set ("prvRect", true); }   // (prvRect: straight sides under POLAR, revision 2)
    loopBtn.getProperties().set ("prvKind", (int) md::KeyKind::Secondary);
    // (Mac feedback MF-003) SONG / BLOCK lit with LOOP's glow and outline when their mode plays (syncPlayKeys: POLAR only; the kind
    // matters only for a lit key, so the other modern skins, which never light them, look as before)
    for (auto* b : { &playSongBtn, &playBlockBtn }) b->getProperties().set ("prvKind", (int) md::KeyKind::Secondary);
    helpBtn.getProperties().set ("prvShort", "?");
    zoomOut.getProperties().set ("prvShort", juce::String::fromUTF8 ("A\xe2\x88\x92"));
    for (auto* b : { &fileMoreBtn, &viewMoreBtn }) b->getProperties().set ("prvShort", juce::String::fromUTF8 ("MORE \xe2\x96\xbe"));

    menuBtn.onClick = [this] { if (polarR2) showAppMenu(); else showPalette(); };   // (POLAR revision 2: the grouped menu; Cmd+K is the list as before)
    audioBtn.getProperties().set ("prvModern", true);
    audioBtn.getProperties().set ("prvDropdown", true);
    // (PG-023) TABLE: POLAR's bottom row, drawn as its neighbours (a tab, straight sides)
    for (auto* p : { "prvModern", "prvTab", "prvRect" }) tableNavBtn.getProperties().set (p, true);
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
        sl->onChange = [this, was] (float v) { if (was) was (v); if (modernUi) repaint (mr.sepText.getUnion (mr.volVal).toNearestInt().expanded (2)); };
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

namespace
{
    struct Item { prv::ui::PixButton* key; float width; int priority; };

    // a row of keys at the approved widths; what does not fit goes into MORE, least needed first (fitRow's policy)
    void placeRow (const std::vector<Item>& items, juce::Rectangle<float> area, float scale, float gap,
                   prv::ui::PixButton& more, std::vector<prv::ui::PixButton*>& overflow)
    {
        std::vector<md::RowItem> ri;
        for (auto& it : items) ri.push_back ({ it.key != nullptr ? juce::String ("k") : juce::String(), it.width, it.key != nullptr ? it.priority : 100 });
        const auto fit = md::fitRow (ri, area.getWidth(), scale, gap, 92);
        overflow.clear();
        float x = area.getX();
        for (int i : fit.shown)
        {
            const float w = items[(size_t) i].width * scale;
            if (auto* k = items[(size_t) i].key) { k->setVisible (true); k->setBounds (juce::Rectangle<float> (x, area.getY(), w, area.getHeight()).toNearestInt()); }
            x += w + gap;
        }
        for (int i : fit.overflow) if (auto* k = items[(size_t) i].key) { k->setVisible (false); overflow.push_back (k); }
        more.setVisible (! overflow.empty());
        if (! overflow.empty()) more.setBounds (juce::Rectangle<float> (x, area.getY(), 92 * scale, area.getHeight()).toNearestInt());
    }
}

void PaulaEditor::layoutModernChrome (juce::Rectangle<int>& main)
{
    auto& st = proc.editorState;
    const float W = (float) getWidth(), H = (float) getHeight();
    const float scale = modernScaleFor (getWidth(), getHeight(), st.uiZoom);
    md::setLive (prv::ui::Theme::skin.ledTitles ? md::Look::Mutator : md::Look::Polar, scale);
    const auto& t = md::live();
    if (t.polar() && polarR2Enabled) { layoutPolarR2 (main); return; }
    leavePolarR2();
    auto S = [&] (float v) { return v * scale; };
    const float M = S (8), gap = S (7);

    // ---- the bands of the concept, scaled; extra height goes to the pattern and the lists
    for (auto* b : { &fullBtn, &barFx2Btn, &barArrBtn, &barFocusBtn }) b->setVisible (false);
    mr.title = { 0, 0, W, S (52) };
    juce::Rectangle<float> fileRow (M, S (60), W - 2 * M, S (40));
    juce::Rectangle<float> transport (M, S (109), W - 2 * M, S (38));
    juce::Rectangle<float> viewRow (M, H - S (10) - S (42), W - 2 * M, S (42));
    juce::Rectangle<float> sepRow (M, viewRow.getY() - S (14) - S (30), W - 2 * M, S (30));
    juce::Rectangle<float> outRow (M, sepRow.getY() - S (12) - S (40), W - 2 * M, S (40));
    const float mainTop = S (158), mainBottom = outRow.getY() - S (16);

    // ---- title: the wordmark (painted), the song centred, CPU and HELP at the right
    {
        const auto f = t.polar() ? t.label (25) : t.label (19);
        const juce::String song = "\"" + (proc.song.name.empty() ? juce::String ("UNTITLED") : juce::String (proc.song.name)) + "\"";
        const float w = juce::jlimit (S (300), std::max (S (300), W * 0.3f), juce::GlyphArrangement::getStringWidth (f, song) + S (60));
        mr.songBox = juce::Rectangle<float> (w, S (34)).withCentre ({ W * 0.5f, S (26) });
    }
    helpBtn.setBounds (juce::Rectangle<float> (W - M - S (38), S (8), S (38), S (36)).toNearestInt());
    mr.cpu = { W - M - S (38) - S (120), S (8), S (110), S (36) };

    // ---- file row (D1): the commands, the input options; SAVE MOD / RENDER WAV / EXPORT SAMPLES into MORE first
    {
        auto row = fileRow;
        zoomIn.setBounds (row.removeFromRight (S (50)).toNearestInt()); row.removeFromRight (S (8));
        zoomOut.setBounds (row.removeFromRight (S (50)).toNearestInt()); row.removeFromRight (S (24));
        placeRow ({ { &menuBtn, 43, 100 }, { &newBtn, 64, 90 }, { &loadBtn, 70, 90 }, { &saveBtn, 68, 90 }, { &saveAsBtn, 92, 80 },
                    { &undoBtn, 74, 85 }, { &redoBtn, 70, 85 }, { &saveModBtn, 111, 20 }, { &renderWavBtn, 136, 30 }, { &exportSamplesBtn, 171, 10 },
                    { nullptr, 14, 100 }, { &fullVelBtn, 96, 40 }, { &noteOffsBtn, 112, 50 }, { &captureBtn, 96, 45 } },
                  row, scale, gap, fileMoreBtn, fileOverflow);
    }
    // ---- transport: the play keys, the four value boxes, MIXER, TRK
    {
        auto row = transport;
        trkBox.modernLabelW = S (48);
        trkBox.setVisible (true);
        trkBox.setBounds (row.removeFromRight (S (196)).toNearestInt()); row.removeFromRight (gap * 2);
        mixerBtn.setBounds (row.removeFromRight (S (92)).toNearestInt());
        const std::pair<PixButton*, float> play[] = { { &playSongBtn, 86 }, { &playBlockBtn, 96 }, { &stopBtn, 81 }, { &editBtn, 77 }, { &loopBtn, 71 } };
        for (auto& [b, w] : play) { b->setBounds (row.removeFromLeft (S (w)).toNearestInt()); row.removeFromLeft (gap); }
        row.removeFromLeft (S (16));
        // the boxes keep their approved widths while they fit; narrower windows narrow them (never drop one)
        const std::tuple<NumberBox*, float, float> boxes[] = { { &tempoBox, 52, 214 }, { &speedBox, 50, 182 }, { &octBox, 50, 182 }, { &stepBox, 58, 190 } };
        float want = 0; for (auto& [b, lw, w] : boxes) want += S (w) + S (10);
        const float k = juce::jlimit (0.72f, 1.0f, (row.getWidth() - S (14)) / want);
        for (auto& [b, lw, w] : boxes)
        {
            b->modernLabelW = S (lw);
            b->setBounds (row.removeFromLeft (S (w) * k).toNearestInt()); row.removeFromLeft (S (10) * k);
        }
    }
    // ---- output row: machines and options, then L / R. (PG-020) MUTATOR: the machines and options are AUDIO's list, as
    // under POLAR; the keys row of POLAR's checkpoint 3 layout (tools only: before / after measurements) is kept as it was
    {
        auto row = outRow;
        PixButton* const audioKeys[] = { &a500Btn, &a1200Btn, &a4000Btn, &cleanBtn, &s950Btn, &s1000Btn, &steppedBtn, &eightBitBtn, &crunchBtn, &ledBtn };
        if (! t.polar())
        {
            for (auto* b : audioKeys) b->setVisible (false);
            updateAudioKeyText();
            audioBtn.setVisible (true);
            audioBtn.setBounds (row.removeFromLeft (S (210)).toNearestInt());
        }
        else
        {
            audioBtn.setVisible (false);
            for (auto* b : audioKeys) b->setVisible (true);
            const std::pair<PixButton*, float> keys[] = { { &a500Btn, 82 }, { &a1200Btn, 98 }, { &a4000Btn, 98 }, { &cleanBtn, 98 }, { &s950Btn, 80 }, { &s1000Btn, 92 },
                                                          { nullptr, 14 }, { &steppedBtn, 122 }, { &eightBitBtn, 92 }, { &crunchBtn, 118 }, { &ledBtn, 70 } };
            for (auto& [b, w] : keys)
            {
                if (b != nullptr) b->setBounds (row.removeFromLeft (S (w)).toNearestInt()); else row.removeFromLeft (S (w));
                row.removeFromLeft (S (6));
            }
        }
        row.removeFromLeft (S (16));
        outMeter.setBounds (row.toNearestInt());
    }
    // ---- SEP / VOL (D2): sliders with their names and values
    {
        auto row = sepRow;
        const float half = row.getWidth() / 2;
        for (int k = 0; k < 2; ++k)
        {
            auto part = row.removeFromLeft (half).withTrimmedRight (k == 0 ? S (40) : 0);
            (k ? mr.volText : mr.sepText) = part.removeFromLeft (S (54));
            (k ? mr.volVal : mr.sepVal) = part.removeFromRight (S (70));
            auto& sl = k ? volSlider : sepSlider;
            sl.setVisible (true);
            sl.setBounds (part.toNearestInt());
        }
    }
    // ---- view row: tabs (FOLLOW first), MORE, the status read-out at the right
    {
        auto row = viewRow;
        auto status = row.removeFromRight (std::min (S (360), row.getWidth() * 0.3f));
        followBtn.getProperties().set ("prvTab", true); followBtn.getProperties().set ("prvRect", true); followBtn.getProperties().remove ("prvKind");   // (POLAR moves it, item 44)
        placeRow ({ { &followBtn, 100, 95 }, { &viewBtn, 112, 80 }, { &panelsBtn, 100, 70 }, { &skinBtn, 120, 90 }, { &specBtn, 124, 85 }, { &fx2Btn, 68, 60 },
                    { &autoBtn, 140, 75 }, { &recAutoBtn, 112, 50 }, { &grooveBtn, 98, 40 }, { &radioBtn, 86, 30 }, { &liveBtn, 72, 35 } },
                  row, scale, S (8), viewMoreBtn, viewOverflow);
        // (the status takes what the tabs leave, at least its approved width)
        float used = row.getX();
        for (auto* b : { &followBtn, &viewBtn, &panelsBtn, &skinBtn, &specBtn, &fx2Btn, &autoBtn, &recAutoBtn, &grooveBtn, &radioBtn, &liveBtn, &viewMoreBtn })
            if (b->isVisible()) used = std::max (used, (float) b->getRight());
        statusLabel.setBounds (status.withLeft (std::min (status.getX(), used + S (16))).toNearestInt());
    }
    for (auto* c : std::initializer_list<juce::Component*> { &posLabel, &ledLabel, &volBox }) c->setVisible (false);
    setModernKeysBuffered (true);
    main = juce::Rectangle<float> (M, mainTop, W - 2 * M, mainBottom - mainTop).toNearestInt();
}

void PaulaEditor::leavePolarR2()
{
    if (! polarR2) return;
    polarR2 = false;
    for (auto* b : { &fullBtn, &barFx2Btn, &barArrBtn, &barFocusBtn }) b->setVisible (false);
    audioBtn.getProperties().remove ("prvPlain");
    helpBtn.setVisible (true);
    mr.nav = mr.tools = mr.footer = mr.patternBar = mr.patternFoot = {};
    for (auto* b : { &tempoBox, &speedBox, &octBox, &stepBox, &trkBox }) { b->noSteppers = false; b->resized(); }
    syncPlayKeys();   // (MF-003: lit under POLAR only)
    outMeter.stacked = false;
    bankBar.inlineRow = false;
    bankBar.getProperties().remove ("prvModern");
    statusLabel.modernLines = 1;
    masterDial.setVisible (false);
    audioBtn.setVisible (false);
    tableNavBtn.setVisible (false);   // (PG-023: POLAR only)
    for (auto* b : { &a500Btn, &a1200Btn, &a4000Btn, &cleanBtn, &s950Btn, &s1000Btn, &zoomOut, &zoomIn }) b->setVisible (true);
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
    if (t.polar())
    {
        // (PW.7) the approved column: SEQUENCE, BLOCK and INSTRUMENTS, 24 % of the room (26 % below 1440); BLOCK has its rows, the lists share the rest
        auto col = mainF.removeFromLeft (std::max (S (260), mainF.getWidth() * (getWidth() < 1440 ? 0.26f : 0.24f)));
        mainF.removeFromLeft (S (9));
        const float gap7 = S (7), foldH7 = S (34), blk = (fold & 2) == 0 ? S (116) : foldH7;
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
    const float leftW = std::min (S (590), (float) getWidth() * 0.42f);
    auto left = mainF.removeFromLeft (leftW - S (8));
    mainF.removeFromLeft (S (11));
    const float rowH = S (33), foldH = S (44), blkH = S (t.polar() ? 128 : 122);
    const bool seqOpen = (fold & 1) == 0, blockOpen = (fold & 2) == 0, instOpen = (fold & 4) == 0;
    const float need = S (618) + S (t.polar() ? 12 : 6);
    const float extra = left.getHeight() - need;
    const int extraRows = extra > 0 ? (int) (extra / rowH) : 0;
    const int seqRows = extra >= -S (20) ? 3 + extraRows / 2 : 2;
    float seqH = S (238) + rowH * (float) (seqRows - 3);
    if (! seqOpen) seqH = foldH;
    else if (! instOpen) seqH = left.getHeight() - (blockOpen ? blkH : foldH) - foldH - S (20);   // (the room the folded list leaves)
    (seqOpen ? (juce::Component&) sequence : (juce::Component&) seqFold).setBounds (left.removeFromTop (seqH).toNearestInt());
    left.removeFromTop (S (10));
    (blockOpen ? (juce::Component&) blockPanel : (juce::Component&) blockFold).setBounds (left.removeFromTop (blockOpen ? blkH : foldH).toNearestInt());
    left.removeFromTop (S (10));
    if (instOpen) instruments.setBounds (left.toNearestInt());
    else instFold.setBounds (left.removeFromTop (foldH).toNearestInt());
    main = mainF.toNearestInt();
}

void PaulaEditor::paintModern (juce::Graphics& g)
{
    const auto& t = md::live();
    auto S = [&] (float v) { return t.s (v); };
    // the parts that only change with the layout (the window, the title area, the wordmark, the pattern's plate, bezel
    // and POLAR's edge) are drawn once into an image at the screen's scale and reused; the read-outs are drawn over it
    const float ds = (float) g.getInternalContext().getPhysicalPixelScaleFactor();
    const juce::String key = juce::String ((int) logoMark.isVisible()) + " " + juce::String (getWidth()) + "x" + juce::String (getHeight()) + " " + juce::String (ds) + " " + juce::String ((int) t.look) + " "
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
    if (t.polar() && ! mr.nav.isEmpty())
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
            const auto f = t.label (P::css (21)).withExtraKerningFactor (0.09f);
            auto r = mr.title.withTrimmedLeft (S (13));
            if (! logoMark.isVisible()) prv::ui::LogoMark::drawStill (g, mr.title, S (1));   // (PW.10: else it draws itself)
            r.removeFromLeft (S (28));
            md::paint::text (g, "TWISTED TRACKER", r.withRight (mr.songBox.getX() - S (6)), f, P::col::of (0x4bcbf5), juce::Justification::centredLeft);
        }
        g.setGradientFill (juce::ColourGradient (P::col::of (0x2b333e), 0, mr.songBox.getY(), P::col::of (0x222a34), 0, mr.songBox.getBottom(), false)); g.fillRoundedRectangle (mr.songBox, S (4));
        g.setColour (P::col::of (0x465866)); g.drawRoundedRectangle (mr.songBox.reduced (0.5f), S (4), std::max (1.0f, S (1)));
        paintModernPlate (g);
        return;
    }
    // the title area: a hard rule under it
    g.setColour (t.polar() ? prv::ui::pc (0xff1b2029) : t.plate);
    g.fillRect (mr.title);
    if (t.polar())
    {
        g.setGradientFill (juce::ColourGradient (prv::ui::pc (0xff232934), 0, 0, prv::ui::pc (0xff1b2029), 0, mr.title.getBottom(), false));
        g.fillRect (mr.title);
    }
    g.setColour (t.polar() ? prv::ui::pc (0xff0b0e13) : t.edge);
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
    if (! polarR2)
    {
        juce::Component* row[] = { &loopBtn, &tempoBox, &speedBox, &octBox, &stepBox, &mixerBtn };
        g.setColour (t.muted.withAlpha (0.42f));
        for (int i = 0; i + 1 < (int) std::size (row); ++i)
        {
            const auto a = row[i]->getBounds().toFloat(), b = row[i + 1]->getBounds().toFloat();
            if (! row[i]->isVisible() || ! row[i + 1]->isVisible() || b.getX() <= a.getRight() || std::abs (a.getCentreY() - b.getCentreY()) > a.getHeight()) continue;
            const float x = std::round ((a.getRight() + b.getX()) * 0.5f), h = b.getHeight() * 0.62f;
            g.fillRect (x - S (0.75f), b.getCentreY() - h * 0.5f, std::max (1.0f, S (1.5f)), h);
        }
    }
    // the song, the amber dot while it has unsaved changes
    {
        const auto f = t.polar() ? t.label (md::polar::css (14)) : t.label (19);
        const juce::String song = "\"" + (proc.song.name.empty() ? juce::String ("UNTITLED") : juce::String (proc.song.name)) + "\"";
        const float sw = std::min (juce::GlyphArrangement::getStringWidth (f, song), mr.songBox.getWidth() - S (40));
        md::paint::text (g, song, mr.songBox.withTrimmedRight (S (18)).withSizeKeepingCentre (sw + S (4), mr.songBox.getHeight()), f, t.text, juce::Justification::centred);
        if (proc.history.isDirty())
            md::paint::led (g, { mr.songBox.getCentreX() - S (9) + sw * 0.5f + S (t.polar() ? 12.0f : 6.0f), mr.songBox.getCentreY() }, S (9), t, true, t.amber, 0.5f);
    }
    if (polarR2)
    {
        paintPatternFrame (g);
        if (! autosaveOn()) md::paint::text (g, "AUTOSAVE OFF", mr.autosaveNote, t.label (md::polar::css (12)), t.amber, juce::Justification::centredRight);
    }
    // (PF-019) AUTOSAVE OFF, said beside the CPU read-out for as long as it is off
    else if (! autosaveOn())
        md::paint::text (g, "AUTOSAVE OFF", juce::Rectangle<float> (mr.songBox.getRight() + S (16), mr.cpu.getY(), mr.cpu.getX() - mr.songBox.getRight() - S (28), mr.cpu.getHeight()),
                         t.polar() ? t.label (21) : t.label (16), t.amber, juce::Justification::centredRight);
    // (Production Workflow item 56, D15) POLAR's playback clock: the time heard / one pass of the song or of the block playing
    if (polarR2 && ! mr.clock.isEmpty())
        md::paint::text (g, clockShown, mr.clock, t.label (md::polar::css (14)), t.text, juce::Justification::centredRight);
    // CPU (D2)
    {
        const int c = cpuPercent();
        const auto col = c >= 90 ? t.hot : c >= 70 ? t.amber : t.muted;
        md::paint::text (g, t.caps (c < 0 ? juce::String ("CPU --") : "CPU " + juce::String (c) + "%"), mr.cpu, t.polar() ? t.label (md::polar::css (11)) : t.labelLight (16), t.polar() && c < 70 ? md::polar::col::of (0xaeb9c5) : col,
                         juce::Justification::centredRight);
    }
    // SEP / VOL: names and values
    if (! polarR2)
    {
        const auto lf = t.label (t.polar() ? 23 : 16.5f);
        md::paint::text (g, "SEP", mr.sepText, lf, t.fieldLabel, juce::Justification::centredLeft);
        md::paint::text (g, "VOL", mr.volText, lf, t.fieldLabel, juce::Justification::centredLeft);
        md::paint::text (g, sepSlider.format (sepSlider.value), mr.sepVal, t.mono (22), t.text, juce::Justification::centredRight);
        md::paint::text (g, volSlider.format (volSlider.value), mr.volVal, t.mono (22), t.text, juce::Justification::centredRight);
    }
}

void PaulaEditor::paintModernPlate (juce::Graphics& g)
{
    const auto& t = md::live();
    auto S = [&] (float v) { return t.s (v); };
    // the pattern's plate (with the spectrum at its foot) and the bezel round the screen
    if (! mr.patternPlate.isEmpty() && t.polar())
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
        if (t.polar() && pattern.isVisible())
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
    const bool show = logoWanted && polarR2 && ! mr.nav.isEmpty() && ! logoReduced;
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
    if (! modernUi) return;
    // the CPU figure and the song's name / unsaved dot: repainted when they change
    const int c = cpuPercent();
    if (c != cpuShown) { cpuShown = c; repaint (mr.cpu.toNearestInt().expanded (2)); }
    if (polarR2)
    {
        const auto txt = clockText();
        if (txt != clockShown) { clockShown = txt; repaint (mr.clock.toNearestInt().expanded (2)); }
    }
    if (polarR2)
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
    if (! (modernUi && polarR2))
    {
        if (instruments.activityShown()) instruments.setActivity (false, {}, 0, 0);
        if (pattern.setInstrumentTracks (0)) bankBar.repaint();
        actUsageBlock = -2;
        return;
    }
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
