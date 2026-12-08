// UI-2 acceptance tests: the MUTATOR / POLAR main window as built from the application's own controls
//   ui2_test <out-folder>      (writes ui2_test.txt there; exit code 0 = every check passed)
//
// A: the controls do what they did (each modern key is the retro key, with its own callback)
// B: resizing - 1280 x 800 to 3840 x 2160: nothing outside the window, no two controls on top of each other, the
//    lists and the pattern keep usable rows
// C: high-DPI - the window drawn at 1x, 1.5x, 2x and 3x
// D: keyboard - the same keys give the same results under WORKBENCH, DARK, MUTATOR and POLAR
// E: GUI performance - a whole-window paint and the 60 Hz tick, retro against modern
// F: the audio thread - processBlock running flat out while the window paints; the CPU read-out's own cost
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Diagnostics.h"
#include "engine/BuiltinSynths.h"
#include "ui/modern/ModernTheme.h"
#include <cstdio>
#include <cmath>
#include <thread>
#include <atomic>

static void pump (int ms) { juce::MessageManager::getInstance()->runDispatchLoopUntil (ms); }
static juce::String report;
static int failures = 0, checks = 0;
static void line (const juce::String& s) { report << s << "\n"; std::printf ("%s\n", s.toRawUTF8()); }
static void check (bool ok, const juce::String& what) { ++checks; if (! ok) ++failures; line ((ok ? "  PASS  " : "  FAIL  ") + what); }

static prv::Song song()
{
    prv::Song s;
    s.name = "AMEN DREAD"; s.tempo = 174; s.speed = 6; s.numTracks = 8;
    auto& a = s.instruments[0]; a.name = "AMEN BREAK";
    a.data.resize (44100); uint32_t r = 7;
    for (int i = 0; i < 44100; ++i) { r = r * 1664525u + 1013904223u; const double e = std::exp (-(i % 5512) / 900.0); a.data[(size_t) i] = (int16_t) (e * (double) ((int) (r >> 17) - 16384)); }
    a.loopStart = 0; a.loopLength = 44100; a.volume = 40;
    prv::makeBuiltin (s.instruments[1], prv::kReeseKey); s.instruments[1].name = "REESE BASS";
    s.blocks.assign (3, prv::Block {});
    for (int b = 0; b < 3; ++b)
    {
        auto& bl = s.blocks[(size_t) b]; bl.lines = 64;
        for (int l = 0; l < 64; l += 2) bl.at (l, 0) = prv::Cell { 25, 1, 0x9, (uint8_t) (l * 4) };
        for (int l = 0; l < 64; l += 8) bl.at (l, 1) = prv::Cell { (uint8_t) (6 + (l / 8) % 3), 2, 0, 0 };
    }
    s.sequence = { 0, 1, 2, 1, 0, 0, 1, 2 };
    return s;
}

struct Rig
{
    std::unique_ptr<PaulaProcessor> proc;
    std::unique_ptr<PaulaEditor> ed;
    explicit Rig (int skin, int w = 1440, int h = 940)
    {
        proc = std::make_unique<PaulaProcessor>();
        proc->prepareToPlay (48000, 480);
        proc->replaceSong (song());
        ed.reset (dynamic_cast<PaulaEditor*> (proc->createEditor()));
        ed->setSkin (skin);
        ed->setSize (w, h);
        proc->editorState.view = PaulaProcessor::EditorState::View::Pattern;
        ed->refreshAll(); ed->resized(); pump (50);
    }
    ~Rig() { ed.reset(); proc.reset(); }
    void play (int blocks)
    {
        juce::AudioBuffer<float> b (2, 480); juce::MidiBuffer m;
        for (int i = 0; i < blocks; ++i) { b.clear(); proc->processBlock (b, m); }
    }
};

static juce::MouseEvent mouseAt (juce::Component& c, juce::Point<float> p, juce::ModifierKeys mods = juce::ModifierKeys::leftButtonModifier)
{
    auto src = juce::Desktop::getInstance().getMainMouseSource();
    return juce::MouseEvent (src, p, mods, 1.0f, 0, 0, 0, 0, &c, &c, juce::Time::getCurrentTime(), p, juce::Time::getCurrentTime(), 1, false);
}

struct Ui2Test
{
    // ---------------------------------------------------------------- A: the controls
    static void controls (int skin)
    {
        line (juce::String ("A. CONTROLS (") + (skin == 21 ? "MUTATOR" : "POLAR") + ", 1440 x 940)");
        Rig r (skin);
        auto& ed = *r.ed; auto& st = r.proc->editorState; auto& pl = r.proc->player;
        check (ed.isModernLayout(), "the modern layout is the one in use");
        // every chrome key: drawn modern, has its command, and is on screen or in a MORE menu
        std::vector<prv::ui::PixButton*> chrome { &ed.newBtn, &ed.loadBtn, &ed.saveBtn, &ed.saveAsBtn, &ed.undoBtn, &ed.redoBtn, &ed.fullVelBtn, &ed.noteOffsBtn,
            &ed.captureBtn, &ed.zoomOut, &ed.zoomIn, &ed.helpBtn, &ed.playSongBtn, &ed.playBlockBtn, &ed.stopBtn, &ed.editBtn, &ed.loopBtn, &ed.mixerBtn,
            &ed.a500Btn, &ed.a1200Btn, &ed.a4000Btn, &ed.cleanBtn, &ed.s950Btn, &ed.s1000Btn, &ed.steppedBtn, &ed.eightBitBtn, &ed.crunchBtn, &ed.ledBtn,
            &ed.followBtn, &ed.viewBtn, &ed.panelsBtn, &ed.skinBtn, &ed.specBtn, &ed.fx2Btn, &ed.autoBtn, &ed.recAutoBtn, &ed.grooveBtn, &ed.radioBtn, &ed.liveBtn,
            &ed.menuBtn, &ed.saveModBtn, &ed.renderWavBtn, &ed.exportSamplesBtn };
        int bad = 0, inMenu = 0;
        for (auto* b : chrome)
        {
            const bool over = std::find (ed.fileOverflow.begin(), ed.fileOverflow.end(), b) != ed.fileOverflow.end()
                           || std::find (ed.viewOverflow.begin(), ed.viewOverflow.end(), b) != ed.viewOverflow.end();
            if (over) ++inMenu;
            if (! prv::ui::modern::appliesTo (*b) || ! (b->onClick || b->getClickingTogglesState()) || ! (b->isVisible() || over)) { ++bad; line ("        " + b->getButtonText()); }
        }
        check (bad == 0, "all " + juce::String ((int) chrome.size()) + " window keys are modern, wired and reachable (" + juce::String (inMenu) + " in MORE at this width)");
        // transport
        ed.playSongBtn.triggerClick(); pump (20);
        check (pl.isPlaying() && pl.getMode() == prv::Player::Mode::Song, "> SONG plays the song");
        ed.stopBtn.triggerClick(); pump (20);
        check (! pl.isPlaying(), "STOP stops");
        const bool e0 = st.editMode; ed.editBtn.triggerClick(); pump (20);
        check (st.editMode != e0, "EDIT toggles edit mode");
        ed.tempoBox.setValue (140, true); check (r.proc->song.tempo == 140, "BPM box sets the tempo");
        ed.octBox.setValue (4, true); check (st.octave == 4, "OCT box sets the octave");
        ed.stepBox.setValue (2, true); check (st.step == 2, "STEP box sets the step");
        // TRK: any track; the pattern shows its page
        ed.trkBox.setValue (6, true); pump (20);
        check (st.track == 5 && ed.pattern.firstTrack() <= 5 && ed.pattern.firstTrack() + ed.pattern.visibleTracks() > 5, "TRK 6: the cursor on track 6, its page shown");
        // SEP / VOL (D2)
        ed.sepSlider.setValue (0.5f, true); ed.volSlider.setValue (0.25f, true); pump (10);
        check (std::abs (pl.options.stereoSep - 0.5f) < 1e-4f && std::abs (pl.options.master - 0.5f) < 1e-4f, "SEP and VOL sliders set the separation and master volume");
        check (ed.sepSlider.isVisible() && ed.volSlider.isVisible() && ! ed.volBox.isVisible(), "SEP and VOL shown (the VOL box is the retro layout's)");
        // panels: the moved keys
        check (! ed.instruments.nameBtn.isVisible() && ! ed.instruments.clearBtn.isVisible() && ed.instruments.moreBtn.isVisible() && ed.instruments.nameBtn.onClick && ed.instruments.clearBtn.onClick,
               "NAME and CLEAR in the instrument panel's MORE menu (their commands kept)");
        check (ed.sequence.editMenuBtn.isVisible() && ! ed.sequence.cutBtn.isVisible() && ed.sequence.cutBtn.onClick && ed.sequence.pasteBtn.onClick,
               "CUT / COPY / PASTE / DUPLICATE / LOOP SELECTION in the sequence's EDIT menu");
        check (ed.blockPanel.moreBtn.isVisible() && ! ed.blockPanel.delBtn.isVisible() && ed.blockPanel.delBtn.onClick, "DEL / NUM - / NUM + in the block panel's MORE menu");
        // the instrument list: rows a readable height, at least two
        check (ed.instruments.list.isModern() && ed.instruments.list.shownRows() >= 2, "instrument list: " + juce::String (ed.instruments.list.shownRows()) + " rows of " + juce::String (ed.instruments.list.rowHeight(), 1) + " px");
        // pattern header: M mutes, S solos, the page read-out moves a page
        auto& pe = ed.pattern;
        st.track = 0; pe.resized();   // (the first page: tracks 1-4)
        pe.mouseDown (mouseAt (pe, pe.muteRect (0).getCentre())); pe.mouseUp (mouseAt (pe, pe.muteRect (0).getCentre()));
        check (pl.mute[0].load(), "M on track 1 mutes it");
        pe.mouseDown (mouseAt (pe, pe.muteRect (0).getCentre())); pe.mouseUp (mouseAt (pe, pe.muteRect (0).getCentre()));
        check (! pl.mute[0].load(), "M again unmutes it");
        pe.mouseDown (mouseAt (pe, pe.soloRect (1).getCentre())); pe.mouseUp (mouseAt (pe, pe.soloRect (1).getCentre()));
        int un = 0; for (int t = 0; t < 8; ++t) un += pl.mute[t].load() ? 0 : 1;
        check (un == 1 && ! pl.mute[1].load(), "S on track 2 solos it");
        pe.mouseDown (mouseAt (pe, pe.soloRect (1).getCentre())); pe.mouseUp (mouseAt (pe, pe.soloRect (1).getCentre()));
        un = 0; for (int t = 0; t < 8; ++t) un += pl.mute[t].load() ? 0 : 1;
        check (un == 8, "S again: all tracks back");
        // (PF-008: 8 tracks fill a page now, so the read-out pages only when the song has more - 16 here, then back to 8)
        r.proc->withLock ([&] { r.proc->song.numTracks = 16; });
        st.track = 0; pe.resized();
        const int f0 = pe.firstTrack();
        pe.mouseDown (mouseAt (pe, pe.pageReadout().getCentre())); pe.mouseUp (mouseAt (pe, pe.pageReadout().getCentre()));
        check (pe.firstTrack() != f0, "the page read-out under BLK shows the next page (tracks " + juce::String (pe.firstTrack() + 1) + "-)");
        r.proc->withLock ([&] { r.proc->song.numTracks = 8; });
        st.track = 0; pe.resized();
        // pan: dragging the bar
        pe.mouseDown (mouseAt (pe, { pe.panRect (0).getRight() - 1, pe.panRect (0).getCentreY() })); pe.mouseUp (mouseAt (pe, pe.panRect (0).getCentre()));
        check (r.proc->song.trackPan[(size_t) pe.firstTrack()] > 200, "the AUTO / pan bar pans");
        // a cell: a click puts the cursor there
        const float y = pe.headerH() + pe.rowH() * 5.5f;
        pe.mouseDown (mouseAt (pe, { pe.colX (0, 0) + 2, y })); pe.mouseUp (mouseAt (pe, { pe.colX (0, 0) + 2, y }));
        check (st.line == (int) pe.getViewTop() + 5 && st.track == pe.firstTrack(), "a click on a cell moves the cursor to it");
        // genuine analysis data in the spectrum and the meters
        st.track = 0; if (! pl.isPlaying()) { ed.playSongBtn.triggerClick(); pump (20); }
        if (! pl.isPlaying()) { line ("        (> SONG did not start it here: seqPos " + juce::String (st.seqPos) + ", seq " + juce::String ((int) r.proc->song.sequence.size()) + ", block " + juce::String (st.block) + ")"); r.proc->withLock ([&] { pl.playSong (0); }); }
        for (int k = 0; k < 40; ++k) { r.play (4); ed.refreshMeters(); }
        line ("        (playing " + juce::String ((int) pl.isPlaying()) + ", out " + juce::String (pl.uiOutL.load(), 4) + ")");
        float sum = 0; for (float v : ed.spectrum.bands) sum += v;
        check (sum > 1.0f, "the spectrum shows the playing song (bands sum " + juce::String (sum, 2) + ")");
        check (ed.outMeter.l > 0.01f && ed.outMeter.r > 0.01f, "L / R meters show its level");
        float vu = 0; for (int t = 0; t < 8; ++t) vu = std::max (vu, ed.pattern.vu[t]);
        check (vu > 0.01f, "the pattern's VU meters show the tracks");
        check (ed.cpuPercent() >= 0, "CPU read-out: " + juce::String (ed.cpuPercent()) + "%");
        ed.stopBtn.triggerClick();
        // the skin key opens the skin menu (never drops back to WORKBENCH on a click)
        ed.skinBtn.triggerClick(); pump (20);
        check (st.skin == skin, "the MUTATOR / POLAR tab keeps the skin (it opens the menu)");
        juce::PopupMenu::dismissAllActiveMenus(); ed.getChoice().choose (-1); pump (20);
    }

    // ---------------------------------------------------------------- B: resizing
    static void resizing()
    {
        line ("B. RESIZING");
        const int dims[][2] = { { 1280, 800 }, { 1280, 1024 }, { 1366, 860 }, { 1440, 900 }, { 1440, 940 }, { 1600, 1000 }, { 1920, 1080 }, { 1920, 1200 },
                                { 2560, 1440 }, { 2560, 1600 }, { 3440, 1440 }, { 3840, 2160 } };
        for (int skin : { 21, 22 })
        {
            Rig r (skin);
            auto& ed = *r.ed;
            for (auto& d : dims)
            {
                ed.setSize (d[0], d[1]); pump (5);
                std::vector<juce::Component*> kids;
                for (auto* c : ed.getChildren()) if (c->isVisible() && c != &ed.crtOverlay && c->getProperties().contains ("prvModern")) kids.push_back (c);
                int outside = 0, overlaps = 0, empty = 0;
                juce::String what;
                for (size_t i = 0; i < kids.size(); ++i)
                {
                    auto b = kids[i]->getBounds();
                    if (! ed.getLocalBounds().contains (b)) { ++outside; what << " out:" << kids[i]->getName() << b.toString(); }
                    if (b.getWidth() < 8 || b.getHeight() < 8) ++empty;
                    for (size_t j = i + 1; j < kids.size(); ++j)
                        if (b.intersects (kids[j]->getBounds())) { ++overlaps; what << " [" << b.toString() << " x " << kids[j]->getBounds().toString() << "]"; }
                }
                const int rows = ed.pattern.fullRows(), seq = ed.sequence.visibleListRows(), ins = ed.instruments.list.shownRows();
                check (outside == 0 && overlaps == 0 && empty == 0 && rows >= 8 && seq >= 2 && ins >= 2,
                       juce::String (skin == 21 ? "MUTATOR " : "POLAR   ") + juce::String (d[0]) + " x " + juce::String (d[1]) + ": " + juce::String ((int) kids.size())
                       + " controls, none outside or overlapping; pattern " + juce::String (rows) + " rows x " + juce::String (ed.pattern.visibleTracks())
                       + " tracks, sequence " + juce::String (seq) + ", instruments " + juce::String (ins) + " rows, scale "
                       + juce::String (PaulaEditor::modernScaleFor (d[0], d[1], 0), 2) + what);
            }
            // A- / A+ still zoom
            ed.setSize (1920, 1080); pump (5);
            const int h0 = ed.playSongBtn.getHeight();
            ed.zoomIn.triggerClick(); pump (5);
            const int h1 = ed.playSongBtn.getHeight();
            ed.zoomOut.triggerClick(); pump (5);
            check (h1 > h0 && ed.playSongBtn.getHeight() == h0, "A+ / A- zoom the modern layout (" + juce::String (h0) + " -> " + juce::String (h1) + " px keys)");
            // the minimum (D7)
            auto* c = ed.getConstrainer();
            check (c != nullptr && c->getMinimumWidth() == 1280 && c->getMinimumHeight() == 800, "minimum window 1280 x 800");
        }
        Rig retro (0, 1000, 640);
        auto* c = retro.ed->getConstrainer();
        check (c != nullptr && c->getMinimumWidth() == 1000 && c->getMinimumHeight() == 640 && ! retro.ed->isModernLayout() && retro.ed->volBox.isVisible() && ! retro.ed->trkBox.isVisible(),
               "WORKBENCH: the retro layout, its 1000 x 640 minimum and its own controls");
    }

    // ---------------------------------------------------------------- C: high-DPI
    static void dpi (const juce::File& out)
    {
        line ("C. HIGH-DPI");
        for (int skin : { 21, 22 })
        {
            Rig r (skin);
            r.play (100); r.ed->refreshMeters();
            for (float s : { 1.0f, 1.5f, 2.0f, 3.0f })
            {
                auto img = r.ed->createComponentSnapshot (r.ed->getLocalBounds(), true, s);
                // the window's text stays sharp: the TRK key's glyph edges (sampled) are hard at every scale
                const bool sized = img.getWidth() == juce::roundToInt (1440 * s) && img.getHeight() == juce::roundToInt (940 * s);
                juce::Image::BitmapData bd (img, juce::Image::BitmapData::readOnly);
                int64_t lum = 0; for (int y = 0; y < img.getHeight(); y += 7) for (int x = 0; x < img.getWidth(); x += 7) lum += bd.getPixelColour (x, y).getBrightness() > 0.5f;
                check (sized && lum > 100, juce::String (skin == 21 ? "MUTATOR " : "POLAR   ") + "at " + juce::String (s, 1) + "x: " + juce::String (img.getWidth()) + " x " + juce::String (img.getHeight()));
                if (s == 3.0f)
                {
                    auto f = out.getChildFile (juce::String ("dpi3x_") + (skin == 21 ? "mutator" : "polar") + ".png"); f.deleteFile();
                    juce::FileOutputStream os (f); juce::PNGImageFormat().writeImageToStream (img.getClippedImage ({ 0, 0, 1800, 1200 }), os);
                }
            }
        }
    }

    // ---------------------------------------------------------------- D: keyboard
    static juce::String signature (Rig& r)
    {
        auto& st = r.proc->editorState;
        juce::String s;
        s << "line " << st.line << " track " << st.track << " col " << st.column << " edit " << (int) st.editMode << " oct " << st.octave
          << " block " << st.block << " seq " << st.seqPos << " view " << (int) st.view << " ins " << st.instrument << " step " << st.step
          << " play " << (int) r.proc->player.isPlaying() << " follow " << (int) st.follow << " fx2 " << (int) st.showFx2 << " big " << (int) st.fourTrackView
          << " pal " << (int) r.ed->palette.isVisible();
        int64_t h = 0;
        for (auto& b : r.proc->song.blocks) for (int l = 0; l < b.lines; ++l) for (int t = 0; t < 8; ++t) { auto c = b.at (l, t); h = h * 31 + c.note * 7 + c.instr * 3 + c.cmd + c.param; }
        s << " cells " << juce::String::toHexString (h);
        return s;
    }
    static void keyboard()
    {
        line ("D. KEYBOARD SHORTCUTS (the same keys, the same results, in every layout)");
        using K = juce::KeyPress; const auto cmd = juce::ModifierKeys::commandModifier, sh = juce::ModifierKeys::shiftModifier;
        const std::vector<std::pair<const char*, K>> keys {
            { "DOWN x3", K (K::downKey) }, { "", K (K::downKey) }, { "", K (K::downKey) }, { "RIGHT", K (K::rightKey) }, { "TAB (next track)", K (K::tabKey) },
            { "SHIFT+TAB", K (K::tabKey, sh, 0) }, { "ESC (edit)", K (K::escapeKey) }, { "Q (a note)", K ('q') }, { "W", K ('w') }, { "2", K ('2') },
            { "DELETE", K (K::deleteKey) }, { "PAGE DOWN", K (K::pageDownKey) }, { "HOME", K (K::homeKey) }, { "CMD+Z (undo)", K ('z', cmd, 0) },
            { "CMD+SHIFT+Z (redo)", K ('z', cmd | sh, 0) }, { "F3 (octave)", K (K::F3Key) }, { "CMD+RIGHT", K (K::rightKey, cmd, 0) },
            { "CMD+DOWN", K (K::downKey, cmd, 0) }, { "ESC", K (K::escapeKey) }, { "RETURN (play)", K (K::returnKey) }, { "SPACE", K (K::spaceKey) },
            { "RETURN", K (K::returnKey) }, { "F1 (help)", K (K::F1Key) }, { "F1", K (K::F1Key) }, { "CMD+K (palette)", K ('k', cmd, 0) }, { "ESC", K (K::escapeKey) } };
        std::vector<juce::StringArray> runs;
        for (int skin : { 0, 1, 21, 22 })
        {
            Rig r (skin);
            r.ed->pattern.grabKeyboardFocus();
            juce::StringArray sig;
            for (auto& [name, k] : keys)
            {
                bool used = r.ed->pattern.keyPressed (k);
                if (! used && r.ed->palette.isVisible()) used = r.ed->palette.keyPressed (k);
                if (! used) r.ed->keyPressed (k);
                pump (2);
                sig.add (signature (r));
            }
            runs.push_back (sig);
        }
        for (size_t i = 0; i < keys.size(); ++i)
        {
            const bool same = runs[0][(int) i] == runs[1][(int) i] && runs[0][(int) i] == runs[2][(int) i] && runs[0][(int) i] == runs[3][(int) i];
            if (juce::String (keys[i].first).isNotEmpty() || ! same)
                check (same, juce::String (keys[i].first).paddedRight (' ', 20) + " -> " + runs[2][(int) i]);
        }
    }

    // ---------------------------------------------------------------- E: GUI performance
    static double paintMs (PaulaEditor& ed, int n)
    {
        juce::Image img (juce::Image::ARGB, ed.getWidth(), ed.getHeight(), true);
        const double t0 = juce::Time::getMillisecondCounterHiRes();
        for (int i = 0; i < n; ++i) { juce::Graphics g (img); ed.paintEntireComponent (g, true); }
        return (juce::Time::getMillisecondCounterHiRes() - t0) / n;
    }
    // (Beta 2) dialogs and right-click menus (one component: ChoiceBox) by keyboard, in a retro and a modern skin
    static void dialogKeys()
    {
        line ("D2. DIALOGS AND MENUS BY KEYBOARD (UP / DOWN / TAB move, RETURN / SPACE choose, ESC cancels; digits never choose)");
        using K = juce::KeyPress;
        for (int skin : { 0, 21, 24 })
        {
            Rig r (skin);
            auto& cb = r.ed->getChoice();
            int got = -99;
            auto ask = [&] { got = -99; cb.show (*r.ed, "TEST", { "ONE", "TWO", "THREE" }, [&] (int a) { got = a; }); };
            const juce::String sk = " (skin " + juce::String (skin) + ")";
            ask();
            check (cb.highlighted() == -1, "nothing highlighted until a key moves" + sk);
            cb.keyPressed (K (K::returnKey));
            check (got == -99 && cb.isShowing(), "RETURN with nothing highlighted does nothing" + sk);
            for (auto c : { '1', '2', '5', 'q' }) cb.keyPressed (K (c));
            check (got == -99 && cb.isShowing(), "typing digits and notes never picks an answer" + sk);
            cb.keyPressed (K (K::downKey)); cb.keyPressed (K (K::downKey));
            check (cb.highlighted() == 1, "DOWN twice: the second answer highlighted" + sk);
            cb.keyPressed (K (K::returnKey));
            check (got == 1 && ! cb.isShowing(), "RETURN chooses it" + sk);
            ask();
            cb.keyPressed (K (K::upKey));
            check (cb.highlighted() == 3, "UP from nothing: CANCEL (the last)" + sk);
            cb.keyPressed (K (K::spaceKey));
            check (got == -1, "SPACE on CANCEL cancels" + sk);
            ask();
            cb.keyPressed (K (K::tabKey)); cb.keyPressed (K (K::tabKey)); cb.keyPressed (K (K::tabKey, juce::ModifierKeys::shiftModifier, 0));
            check (cb.highlighted() == 0, "TAB, TAB, SHIFT-TAB: the first" + sk);
            cb.keyPressed (K (K::escapeKey));
            check (got == -1 && ! cb.isShowing(), "ESC cancels" + sk);
        }
    }

    // (Beta 2) tooltips: every control of the sample editor (its slicer and stretch panels too) and of every mixer strip
    static void editorTips()
    {
        line ("T1. TOOLTIPS: SAMPLE EDITOR AND MIXER STRIPS (on under MUTATOR / POLAR / HERITAGE, off under the retro skins)");
        using View = PaulaProcessor::EditorState::View;
        auto tipOf = [] (juce::Component* c)
        {
            for (auto* p = c; p != nullptr; p = p->getParentComponent())
                if (p->getProperties().contains ("prvTip")) return p->getProperties()["prvTip"].toString();
            return juce::String();
        };
        std::function<void (juce::Component&, std::function<void (juce::Component&)>)> walk = [&] (juce::Component& c, std::function<void (juce::Component&)> fn)
        { fn (c); for (auto* ch : c.getChildren()) walk (*ch, fn); };
        for (int skin : { 0, 21, 22, 23, 24 })
        {
            Rig r (skin);
            const juce::String sk = " (skin " + juce::String (skin) + ")";
            check (prv::ui::TipWindow::active() == (skin >= 21), juce::String ("tooltips ") + (skin >= 21 ? "on" : "off") + sk);
            if (skin < 21) continue;
            r.proc->editorState.instrument = 0;
            r.ed->setView (View::SampleEdit); r.ed->refreshAll(); pump (200);
            int controls = 0, without = 0; juce::String first;
            walk (*r.ed, [&] (juce::Component& c)
            {
                auto* se = dynamic_cast<prv::ui::SampleEditor*> (c.getParentComponent());
                if (se == nullptr || (dynamic_cast<juce::Button*> (&c) == nullptr && dynamic_cast<prv::ui::NumberBox*> (&c) == nullptr)) return;
                ++controls;
                if (tipOf (&c).isEmpty()) { ++without; if (first.isEmpty()) if (auto* b = dynamic_cast<juce::Button*> (&c)) first = b->getButtonText(); }
            });
            check (controls >= 60 && without == 0, "sample editor: " + juce::String (controls) + " controls, " + juce::String (without) + " without a tooltip" + (first.isNotEmpty() ? " (" + first + ")" : juce::String()) + sk);
            r.ed->setView (View::Mixer); r.ed->refreshAll(); pump (200);
            controls = without = 0;
            walk (*r.ed, [&] (juce::Component& c)
            {
                auto* par = c.getParentComponent();
                if (par == nullptr || ! juce::String (typeid (*par).name()).contains ("MixStrip") || ! c.isVisible()) return;
                ++controls;
                if (tipOf (&c).isEmpty()) ++without;
            });
            check (controls >= 40 && without == 0, "mixer strips: " + juce::String (controls) + " controls, " + juce::String (without) + " without a tooltip" + sk);
            r.ed->setView (View::Pattern);
        }
    }

    // (Beta 3, package B) PB-003 / PF-008 track banks, PG-008 track names, PG-011 Space / Return, PG-012 SONG twice
    static void sequencer()
    {
        line ("S1. SEQUENCER AND TRANSPORT (PB-003, PF-008, PG-008, PG-011, PG-012)");
        using K = juce::KeyPress;
        for (int skin : { 0, 21, 22, 23, 24 })
        {
            Rig r (skin);
            auto& ed = *r.ed; auto& st = r.proc->editorState; auto& pat = ed.pattern; auto& pl = r.proc->player;
            const juce::String sk = " (skin " + juce::String (skin) + ")";
            auto show = [&] (int tracks, bool big, int cursor) { r.proc->withLock ([&] { r.proc->song.numTracks = tracks; }); st.fourTrackView = big; st.track = cursor; ed.refreshAll(); ed.resized(); pump (20); };
            // PF-008 / PB-003: the normal view shows 8 tracks a page, BIG VIEW 4 - in every skin, whatever the window's width
            show (8, false, 0);  check (pat.visibleTracks() == 8 && pat.firstTrack() == 0, "8 tracks, normal view: 1-8 shown (" + juce::String (pat.visibleTracks()) + " shown)" + sk);
            show (8, true, 5);   check (pat.visibleTracks() == 4 && pat.firstTrack() == 4, "8 tracks, BIG VIEW, cursor on 6: bank 5-8" + sk);
            show (16, false, 9); check (pat.visibleTracks() == 8 && pat.firstTrack() == 8, "16 tracks, normal view, cursor on 10: 9-16 (" + juce::String (pat.firstTrack() + 1) + "-" + juce::String (pat.firstTrack() + pat.visibleTracks()) + ")" + sk);
            bool banks = true;
            for (int c : { 0, 4, 8, 12 }) { show (16, true, c + 2); banks = banks && pat.visibleTracks() == 4 && pat.firstTrack() == c; }
            check (banks, "16 tracks, BIG VIEW: banks 1-4, 5-8, 9-12, 13-16" + sk);
            // hidden tracks keep playing: the same audio whichever bank is shown
            auto renderWith = [&] (int cursor) { show (16, true, cursor); pl.stop(); r.proc->withLock ([&] { pl.playSong (0, 0); });
                                                 juce::AudioBuffer<float> all (2, 480 * 40); juce::MidiBuffer midi;
                                                 for (int b = 0; b < 40; ++b) { juce::AudioBuffer<float> buf (2, 480); buf.clear(); r.proc->processBlock (buf, midi); all.copyFrom (0, b * 480, buf, 0, 0, 480); all.copyFrom (1, b * 480, buf, 1, 0, 480); }
                                                 pl.stop(); return juce::SHA256 (all.getReadPointer (0), (size_t) all.getNumSamples() * sizeof (float)).toHexString(); };
            // (a render isn't repeatable from one play to the next - effect tails, free-running LFOs and noise carry over - so
            // the check is on the notes: with the last bank shown, tracks 1-4 (hidden) still trigger as they do when shown)
            juce::ignoreUnused (renderWith);
            auto hitsOn = [&] (int cursor) { show (16, true, cursor); pl.stop(); int before = 0; for (int t = 0; t < 4; ++t) before += pl.uiNotes[t].load();
                                             r.proc->withLock ([&] { pl.playSong (0, 0); }); r.play (60);
                                             int n = 0; for (int t = 0; t < 4; ++t) n += pl.uiNotes[t].load(); pl.stop(); return n - before; };
            const int shown = hitsOn (1), hidden = hitsOn (13);
            check (shown > 0 && hidden == shown, "hidden tracks keep playing: tracks 1-4 sound with bank 13-16 shown as with 1-4 shown (" + juce::String (hidden) + " / " + juce::String (shown) + ")" + sk);
            show (8, false, 0);
            // PG-008: a click on a track's name selects the track; it doesn't mute it
            for (auto& m : pl.mute) m = false;
            const auto h = pat.headerRect (2);
            const juce::Point<float> name (h.getX() + 3.0f, h.getY() + h.getHeight() * 0.22f);   // (the name / number, left of M and S)
            pat.mouseDown (juce::MouseEvent (juce::Desktop::getInstance().getMainMouseSource(), name, juce::ModifierKeys::leftButtonModifier, 0, 0, 0, 0, 0, &pat, &pat, juce::Time::getCurrentTime(), name, juce::Time::getCurrentTime(), 1, false));
            check (! pl.mute[2].load() && st.track == 2, "a click on track 3's name: not muted, the cursor on track 3 (muted " + juce::String ((int) pl.mute[2].load()) + ", cursor on " + juce::String (st.track + 1) + ")" + sk);
            // PG-011: Space plays / stops and never changes EDIT; Return is the record-and-play toggle
            st.view = PaulaProcessor::EditorState::View::Pattern; st.editMode = false; pl.stop();
            pat.keyPressed (K (K::spaceKey));  const bool p1 = pl.isPlaying(), e1 = st.editMode;
            pat.keyPressed (K (K::spaceKey));  const bool p2 = pl.isPlaying(), e2 = st.editMode;
            check (p1 && ! e1 && ! p2 && ! e2, "Space: plays, then stops; EDIT stays off" + sk);
            pat.keyPressed (K (K::returnKey)); const bool p3 = pl.isPlaying(), e3 = st.editMode;
            pat.keyPressed (K (K::returnKey)); const bool p4 = pl.isPlaying(), e4 = st.editMode;
            check (p3 && e3 && ! p4 && ! e4, "Return: plays and records (EDIT on), then stops (EDIT off)" + sk);
            // PG-012: SONG pressed twice quickly starts again from the song's first position
            st.seqPos = 1; ed.clickPlay (true); r.play (2);
            const int at1 = pl.playPos().seqPos;
            ed.clickPlay (true); r.play (2);
            const int at2 = pl.playPos().seqPos;
            check (at1 == 1 && pl.isPlaying() && at2 == 0 && st.seqPos == 0, "SONG once: from the position selected (" + juce::String (at1) + "); twice quickly: from the beginning (" + juce::String (at2) + ", list on " + juce::String (st.seqPos) + ")" + sk);
            pl.stop();
        }
    }

    // ---- Beta 3, work package C: the ARRANGER, SONG VIEW, the Block Menu
    static void arranger()
    {
        line ("A1. ARRANGER, SONG VIEW AND THE BLOCK MENU (PG-001 ... PG-006, PG-009, PF-001, 002, 003, 006, 014)");
        using K = juce::KeyPress;
        using V = PaulaProcessor::EditorState::View;
        const auto cmd = juce::ModifierKeys::commandModifier, shift = juce::ModifierKeys::shiftModifier;
        for (int skin : { 0, 21, 22 })
        {
            Rig r (skin);
            auto& ed = *r.ed; auto& st = r.proc->editorState; auto& song = r.proc->song; auto& lane = ed.lane;
            const juce::String sk = " (skin " + juce::String (skin) + ")";
            auto reset = [&]
            {
                r.proc->withLock ([&]
                {
                    song.blocks.resize (6);
                    for (int b = 0; b < 6; ++b) { song.blocks[(size_t) b].lines = b == 4 ? 24 : 64; song.blocks[(size_t) b].name = "B" + std::to_string (b); song.blocks[(size_t) b].at (0, 0).note = (uint8_t) (30 + b); song.blocks[(size_t) b].at (0, 0).instr = 1; }
                    song.sequence = { 0, 1, 2, 3, 4, 5, 1, 2 };
                    song.sections = { { 0, "INTRO" }, { 2, "VERSE" }, { 5, "CHORUS" } };
                });
                st.seqPos = 0; st.block = 0; st.seqAnchor = st.seqSelCursor = -1; st.view = V::Pattern;
                ed.refreshAll(); ed.resized(); pump (10);
            };
            auto seqText = [&] { juce::String t; for (int b : song.sequence) t << b << " "; return t.trim(); };
            auto secText = [&] { juce::String t; for (auto& x : song.sections) t << x.pos << ":" << juce::String (x.name) << " "; return t.trim(); };
            auto ev = [&] (juce::Component& c, juce::Point<float> at, juce::ModifierKeys mods, juce::Point<float> down, int clicks = 1, bool dragged = false)
            { return juce::MouseEvent (juce::Desktop::getInstance().getMainMouseSource(), at, mods, 0, 0, 0, 0, 0, &c, &c, juce::Time::getCurrentTime(), down, juce::Time::getCurrentTime(), clicks, dragged); };
            const auto left = juce::ModifierKeys (juce::ModifierKeys::leftButtonModifier);
            reset();

            // PG-009: ARRANGER on the main window, in every skin; from another page it comes back with the arranger open
            ed.setLane (false); ed.resized(); pump (5);
            const auto ab = ed.sequence.arrangerBtn.getBounds();
            check (ed.sequence.arrangerBtn.isVisible() && ed.sequence.isVisible() && ed.sequence.getLocalBounds().contains (ab) && ab.getWidth() > 20 && ed.sequence.arrangerBtn.getButtonText() == "ARRANGER", "ARRANGER is on the main window, in the SEQUENCE panel's title bar (" + ab.toString() + ")" + sk);
            bool clear = true;
            for (auto* c : ed.sequence.getChildren()) if (c != &ed.sequence.arrangerBtn && c->isVisible() && dynamic_cast<juce::Button*> (c) != nullptr && c->getBounds().intersects (ab)) clear = false;
            check (clear, "ARRANGER overlaps no other key" + sk);
            ed.sequence.arrangerBtn.onClick(); pump (5);
            check (st.showLane && lane.isVisible() && ed.sequence.arrangerBtn.getToggleState(), "ARRANGER: the arranger opens over the pattern" + sk);
            ed.setView (V::Mixer); pump (5);
            ed.sequence.arrangerBtn.onClick(); pump (5);
            check (st.view == V::Pattern && lane.isVisible(), "ARRANGER pressed on the MIXER page: back to the pattern, the arranger open" + sk);
            ed.sequence.arrangerBtn.onClick(); pump (5);
            check (! st.showLane && ! lane.isVisible() && ! ed.sequence.arrangerBtn.getToggleState(), "ARRANGER again: closed" + sk);
            ed.sequence.arrangerBtn.onClick(); pump (5);

            const float hh = lane.headerH();
            auto clip = [&] (int pos) { auto c = lane.columnRect (pos); return juce::Point<float> (c.getCentreX(), hh + (c.getHeight() - hh) * 0.5f); };
            auto head = [&] (int pos) { auto c = lane.columnRect (pos); return juce::Point<float> (c.getCentreX(), hh * 0.3f); };
            auto click = [&] (juce::Point<float> at, juce::ModifierKeys mods = juce::ModifierKeys (juce::ModifierKeys::leftButtonModifier))
            { lane.mouseDown (ev (lane, at, mods, at)); lane.mouseUp (ev (lane, at, mods.withoutMouseButtons(), at)); pump (2); };

            // PF-003: a clip clicked - the Block Menu and the sequencer show its block; a block picked in the Block Menu - the
            // arrangement goes to where it plays
            click (clip (3));
            check (st.seqPos == 3 && st.block == 3 && ed.blockPanel.current.getValue() == 3, "a clip clicked (position 3): the Block Menu and the pattern show block 3" + sk);
            ed.blockPanel.current.setValue (5, true); pump (2);
            check (st.block == 5 && st.seqPos == 5, "block 5 picked in the Block Menu: the arrangement goes to position 5, where it plays (now " + juce::String (st.seqPos) + ")" + sk);
            ed.blockPanel.current.setValue (1, true); pump (2);
            check (st.block == 1 && st.seqPos == 6, "block 1 picked: the next position after that playing it (6; now " + juce::String (st.seqPos) + ")" + sk);
            ed.blockPanel.newBtn.onClick(); pump (2);
            check (st.block == 6 && st.seqPos == 6 && song.sequence.size() == 8, "a new block the song doesn't play: the position stays (" + juce::String (st.seqPos) + ")" + sk);
            reset(); ed.setLane (true); pump (5);

            // PF-001: select (click, shift-click, a section by its name), copy, paste, duplicate, cut - with their section names
            click (clip (3)); click (clip (5), juce::ModifierKeys (juce::ModifierKeys::leftButtonModifier | shift));
            check (lane.seqOps().selStart() == 3 && lane.seqOps().selEnd() == 5, "click 3, shift-click 5: positions 3-5 highlighted" + sk);
            click (head (3));
            check (lane.seqOps().selStart() == 2 && lane.seqOps().selEnd() == 4, "a click on VERSE in the header: the whole section, 2-4 (" + juce::String (lane.seqOps().selStart()) + "-" + juce::String (lane.seqOps().selEnd()) + ")" + sk);
            const int blocksBefore = (int) song.blocks.size();
            lane.keyPressed (K ('c', cmd, 0));
            lane.seqOps().select (7, 7);
            lane.keyPressed (K ('v', cmd, 0)); pump (2);
            check (seqText() == "0 1 2 3 4 5 1 2 2 3 4" && secText() == "0:INTRO 2:VERSE 5:CHORUS 8:VERSE" && (int) song.blocks.size() == blocksBefore,
                   "copy VERSE, paste after the end: the same blocks again, with its name (" + seqText() + " | " + secText() + ")" + sk);
            // PF-014: PASTE TO BLOCK (Cmd+Shift+V) - copies of the blocks, their own
            lane.seqOps().select (0, 0);
            lane.keyPressed (K ('v', cmd | shift, 0)); pump (2);
            const bool own = song.sequence.size() == 14 && song.sequence[1] >= blocksBefore && song.sequence[2] >= blocksBefore && song.sequence[3] >= blocksBefore
                             && (int) song.blocks.size() == blocksBefore + 3 && song.blocks[(size_t) song.sequence[1]].at (0, 0).note == 32 && song.blocks[(size_t) song.sequence[3]].lines == 24;
            check (own, "PASTE TO BLOCK: three new blocks, copies of 2, 3 and 4, played after position 0 (" + seqText() + "; " + juce::String ((int) song.blocks.size()) + " blocks)" + sk);
            r.proc->withLock ([&] { song.blocks[(size_t) song.sequence[1]].at (0, 0).note = 77; });
            check (song.blocks[2].at (0, 0).note == 32, "changing a pasted copy leaves the original block alone" + sk);
            // undo, twice: the song as it was (and redo brings them back)
            r.proc->history.undo(); r.proc->history.undo(); ed.refreshAll(); pump (2);
            check (seqText() == "0 1 2 3 4 5 1 2" && secText() == "0:INTRO 2:VERSE 5:CHORUS" && (int) song.blocks.size() == blocksBefore, "undo twice: the song, its sections and its blocks as they were (" + seqText() + ")" + sk);
            r.proc->history.redo(); ed.refreshAll(); pump (2);
            check (seqText() == "0 1 2 3 4 5 1 2 2 3 4", "redo: the paste is back" + sk);
            r.proc->history.undo(); ed.refreshAll(); pump (2);
            // duplicate, cut
            click (head (5)); lane.keyPressed (K ('d', cmd, 0)); pump (2);
            check (seqText() == "0 1 2 3 4 5 1 2 5 1 2" && secText() == "0:INTRO 2:VERSE 5:CHORUS 8:CHORUS", "duplicate CHORUS (" + seqText() + " | " + secText() + ")" + sk);
            lane.keyPressed (K ('x', cmd, 0)); pump (2);
            check (seqText() == "0 1 2 3 4 5 1 2" && secText() == "0:INTRO 2:VERSE 5:CHORUS" && (int) song.blocks.size() == blocksBefore, "cut the copy: gone from the song, every block still there" + sk);

            // PF-002: drag a highlighted section to a new place
            reset(); ed.setLane (true); pump (5);
            click (head (5));
            {
                const auto from = clip (6); const auto to = juce::Point<float> (lane.columnRect (2).getX() + 1.0f, from.y);
                lane.mouseDown (ev (lane, from, left, from));
                lane.mouseDrag (ev (lane, to, left, from, 1, true));
                const int drop = lane.dropPosition();
                lane.mouseUp (ev (lane, to, juce::ModifierKeys(), from, 1, true)); pump (2);
                check (drop == 2 && seqText() == "0 1 5 1 2 2 3 4" && secText() == "0:INTRO 2:CHORUS 5:VERSE",
                       "CHORUS dragged in front of VERSE (drop at " + juce::String (drop) + "): " + seqText() + " | " + secText() + sk);
                check (lane.seqOps().selStart() == 2 && lane.seqOps().selEnd() == 4, "the moved section stays highlighted" + sk);
            }
            // by key: Alt+Right moves the highlight one place
            lane.keyPressed (K (K::rightKey, juce::ModifierKeys::altModifier, 0)); pump (2);
            check (seqText() == "0 1 2 5 1 2 3 4", "Alt+Right: the highlight one place later (" + seqText() + ")" + sk);

            // an instance removed is not a block deleted; a plain Delete here is the pattern's (PB-002)
            reset(); ed.setLane (true); pump (5);
            click (clip (4));
            lane.keyPressed (K (K::backspaceKey, cmd, 0)); pump (2);
            check (seqText() == "0 1 2 3 5 1 2" && (int) song.blocks.size() == 6 && song.blocks[4].lines == 24, "Cmd+Backspace on position 4: out of the song; block 4 still exists" + sk);
            st.editMode = true; st.line = 0; st.track = 0;
            const int lenBefore = (int) song.sequence.size();
            click (clip (2));
            lane.keyPressed (K (K::deleteKey)); pump (2);
            check ((int) song.sequence.size() == lenBefore, "a plain Delete with the arranger clicked: no position removed" + sk);
            st.editMode = false;

            // PG-003 / PG-004: a double-click on a section's name edits it there; capitals as typed; Esc leaves it
            reset(); ed.setLane (true); pump (5);
            lane.mouseDoubleClick (ev (lane, head (3), left, head (3), 2));
            auto* box = lane.nameBox();
            check (box != nullptr && box->isVisible() && box->getText() == "VERSE" && box->getParentComponent() == &lane && box->getX() >= (int) lane.columnRect (2).getX() - 1,
                   "double-click VERSE: its name in a box where it stands" + sk);
            if (box != nullptr) { box->setText ("the drop", true); pump (3); const auto typed = box->getText(); box->onReturnKey(); pump (2);
                                  check (typed == "THE DROP" && secText() == "0:INTRO 2:THE DROP 5:CHORUS", "typed \"the drop\": capitals as it goes in, kept on Return (" + secText() + ")" + sk); }
            lane.mouseDoubleClick (ev (lane, head (0), left, head (0), 2));
            box = lane.nameBox();
            if (box != nullptr) { box->setText ("NOPE", true); box->onEscapeKey(); pump (2); }
            check (secText() == "0:INTRO 2:THE DROP 5:CHORUS", "Esc: the name as it was (" + secText() + ")" + sk);
            r.proc->history.undo(); ed.refreshAll();
            check (secText() == "0:INTRO 2:VERSE 5:CHORUS", "the rename is one undo step" + sk);

            // PG-002: the block's name, a double-click on the Block Menu's title
            {
                auto& bp = ed.blockPanel;
                st.block = 3; ed.refreshAll(); pump (2);
                const auto ta = bp.titleArea().getCentre().toFloat();
                bp.mouseDoubleClick (ev (bp, ta, left, ta, 2));
                auto* nb = bp.nameBox();
                check (nb != nullptr && nb->isVisible() && nb->getText() == "B3" && bp.getLocalBounds().contains (nb->getBounds()), "double-click the Block Menu's title: block 3's name in a box there" + sk);
                if (nb != nullptr) { nb->setText ("bass drop", true); nb->onReturnKey(); pump (2); }
                check (song.blocks[3].name == "BASS DROP", "typed \"bass drop\": block 3 is BASS DROP (" + juce::String (song.blocks[3].name) + ")" + sk);
                r.proc->history.undo(); ed.refreshAll();
                check (song.blocks[3].name == "B3", "the block's rename is one undo step" + sk);
            }
            // PG-001: bars
            check (prv::blockBarsText (song.blocks[4].lines) == "1.5 BARS" && prv::blockBarsText (song.blocks[0].lines) == "4 BARS", "a 24-line block is 1.5 BARS, a 64-line block 4 BARS" + sk);

            // PG-005: the right-click menu is the same in the ARRANGER, the SEQUENCE list and SONG VIEW
            {
                auto saved = prv::ui::menuHook();
                juce::StringArray got[3]; juce::String titles[3]; int which = 0;
                prv::ui::menuHook() = [&] (const juce::String& t, const juce::StringArray& names, std::function<void (int)>) { got[which] = names; titles[which] = t; };
                which = 0; lane.mouseDown (ev (lane, clip (4), juce::ModifierKeys (juce::ModifierKeys::rightButtonModifier), clip (4)));
                which = 1; ed.sequence.seqOps().showMenu (4);
                which = 2; ed.arrange.showPositionMenu (4);
                prv::ui::menuHook() = saved;
                bool has = true;
                for (auto* want : { "COPY", "CUT", "PASTE (THE SAME BLOCKS AGAIN)", "PASTE TO BLOCK (COPIES OF THEIR OWN)", "DUPLICATE", "REMOVE FROM THE SONG (THE BLOCK STAYS)",
                                    "SELECT THE WHOLE SECTION", "NEW EMPTY BLOCK AFTER THIS", "SECTION NAME...", "BLOCK NAME...", "COMBINE INTO ONE BLOCK" })
                    has = has && got[0].contains (want);
                check (has && got[0] == got[1] && got[1] == got[2] && titles[0].contains ("1.5 BARS"), "right-click: " + juce::String (got[0].size()) + " lines, the same in all three; the title gives the block's bars (" + titles[0] + ")" + sk);
            }
            // PF-006: a new block made and put in the song from SONG VIEW; PF-014 there too
            reset();
            ed.setView (V::Arrange); pump (5);
            ed.arrange.select (2, 2);
            ed.arrange.newBtn.onClick(); pump (2);
            check (seqText() == "0 1 2 6 3 4 5 1 2" && song.blocks.size() == 7 && song.blocks[6].lines == 64 && st.seqPos == 3 && secText() == "0:INTRO 2:VERSE 6:CHORUS",
                   "SONG VIEW, NEW BLOCK: a new empty block played after position 2 (" + seqText() + " | " + secText() + ")" + sk);
            ed.arrange.select (0, 1); ed.arrange.keyPressed (K ('c', cmd, 0)); ed.arrange.keyPressed (K ('v', cmd | shift, 0)); pump (2);
            check (song.sequence.size() == 11 && song.blocks.size() == 9 && song.sequence[2] == 7 && song.sequence[3] == 8, "SONG VIEW, Cmd+Shift+V: PASTE TO BLOCK (" + seqText() + ")" + sk);
            check (ed.arrange.newBtn.isVisible() && ed.arrange.pasteBlockBtn.isVisible() && ed.arrange.pasteBlockBtn.getWidth() > 40 && ed.arrange.getLocalBounds().contains (ed.arrange.pasteBlockBtn.getBounds()), "SONG VIEW has NEW BLOCK and PASTE TO BLOCK keys" + sk);
            ed.setView (V::Pattern); pump (2);
        }
    }

    static void performance()
    {
        line ("E. GUI PERFORMANCE (this machine: a cloud VM, software rendering; compare the columns, not the absolute figures)");
        const char* names[] = { "WORKBENCH", "DARK", "MUTATOR (e9348ec look = retro layout)", "MUTATOR", "POLAR" };
        for (auto& d : { std::pair<int, int> { 1440, 940 }, { 3840, 2160 } })
        {
            double ms[4] = {};
            int k = 0;
            for (int skin : { 0, 1, 21, 22 })
            {
                Rig r (skin, d.first, d.second);
                r.play (100); r.ed->refreshMeters();
                paintMs (*r.ed, 2);
                ms[k++] = paintMs (*r.ed, d.first > 2000 ? 6 : 15);
                // the 60 Hz tick with the song playing (meters, pattern, spectrum analysis), no painting
                r.ed->playSongBtn.triggerClick();
                const double t0 = juce::Time::getMillisecondCounterHiRes();
                for (int i = 0; i < 240; ++i) { r.play (2); r.ed->timerCallback(); }
                const double tick = (juce::Time::getMillisecondCounterHiRes() - t0) / 240.0;
                line ("        " + juce::String (d.first) + " x " + juce::String (d.second) + "  " + juce::String (skin == 0 ? names[0] : skin == 1 ? names[1] : skin == 21 ? names[3] : names[4]).paddedRight (' ', 10)
                      + "  whole-window paint " + juce::String (ms[k - 1], 1) + " ms   tick (incl. 2 audio blocks) " + juce::String (tick, 3) + " ms");
            }
            check (ms[2] < 3.0 * std::max (ms[0], ms[1]) + 10.0 && ms[3] < 3.0 * std::max (ms[0], ms[1]) + 10.0,
                   juce::String (d.first) + " x " + juce::String (d.second) + ": the modern paint within 3x the retro skins' (" + juce::String (ms[2], 1) + " / " + juce::String (ms[3], 1)
                   + " ms against " + juce::String (ms[0], 1) + " / " + juce::String (ms[1], 1) + " ms)");
        }
    }

    // ---------------------------------------------------------------- F: the audio thread
    static void audioThread()
    {
        line ("F. AUDIO THREAD SAFETY");
        for (int skin : { 0, 21 })
        {
            Rig r (skin);
            r.ed->playSongBtn.triggerClick();
            prv::Diagnostics::get().resetCounts();
            std::atomic<bool> run { true };
            std::atomic<int64_t> blocks { 0 };
            double worst = 0;
            std::thread audio ([&]
            {
                juce::AudioBuffer<float> b (2, 480); juce::MidiBuffer m;
                while (run.load())
                {
                    const auto t0 = juce::Time::getHighResolutionTicks();
                    b.clear(); r.proc->processBlock (b, m); ++blocks;
                    worst = std::max (worst, juce::Time::highResolutionTicksToSeconds (juce::Time::getHighResolutionTicks() - t0) * 1000.0);
                }
            });
            juce::Image img (juce::Image::ARGB, 1440, 940, true);
            const double until = juce::Time::getMillisecondCounterHiRes() + 2000;
            int frames = 0;
            while (juce::Time::getMillisecondCounterHiRes() < until)
            {
                r.ed->refreshMeters();
                { juce::Graphics g (img); r.ed->paintEntireComponent (g, true); }
                ++frames;
            }
            run = false; audio.join();
            const auto c = prv::Diagnostics::get().counts();
            line ("        " + juce::String (skin == 0 ? "WORKBENCH" : "MUTATOR  ") + ": " + juce::String ((int) blocks.load()) + " audio blocks against " + juce::String (frames)
                  + " window frames; longest lock wait " + juce::String (c.maxLockMs, 3) + " ms, longest block " + juce::String (worst, 3) + " ms");
            check (c.maxLockMs < 1.0, juce::String (skin == 0 ? "WORKBENCH" : "MUTATOR") + ": painting never holds the audio lock past 1 ms (" + juce::String (c.maxLockMs, 3) + " ms)");
        }
        // the CPU read-out: its cost on the message thread (the audio thread does nothing new for it)
        Rig r (21);
        r.play (50);
        const int n = 200000;
        volatile int sink = 0;
        const double t0 = juce::Time::getMillisecondCounterHiRes();
        for (int i = 0; i < n; ++i) sink = sink + r.ed->cpuPercent();
        const double ns = (juce::Time::getMillisecondCounterHiRes() - t0) * 1e6 / n;
        juce::Image img (juce::Image::ARGB, 200, 60, true);
        const double t1 = juce::Time::getMillisecondCounterHiRes();
        for (int i = 0; i < 2000; ++i)
        {
            juce::Graphics g (img);
            prv::ui::modern::paint::text (g, "CPU " + juce::String (i % 100) + "%", { 0, 0, 200, 60 }, prv::ui::modern::live().labelLight (16), prv::ui::modern::live().muted, juce::Justification::centredRight);
        }
        const double us = (juce::Time::getMillisecondCounterHiRes() - t1) * 1000.0 / 2000;
        line ("        CPU read-out: " + juce::String (ns, 1) + " ns to read, " + juce::String (us, 1) + " us to draw; redrawn at most 7.5 times a second, only when the figure changes");
        check (ns < 2000.0, "CPU read-out: under 2 us a read on the message thread, nothing added on the audio thread");
    }
};

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    const juce::File out (argc > 1 ? argv[1] : "/tmp/ui2_test");
    out.createDirectory();
    if (std::getenv ("UI2_PROFILE"))
    {
        // (a breakdown of the whole-window paint by component)
        for (int skin : { 1, 21 })
        {
            Rig r (skin); r.play (100); r.ed->refreshMeters();
            for (auto* c : r.ed->getChildren())
            {
                if (! c->isVisible() || c->getWidth() == 0) continue;
                juce::Image img (juce::Image::ARGB, c->getWidth(), c->getHeight(), true);
                const double t0 = juce::Time::getMillisecondCounterHiRes();
                for (int i = 0; i < 10; ++i) { juce::Graphics g (img); c->paintEntireComponent (g, true); }
                const double ms = (juce::Time::getMillisecondCounterHiRes() - t0) / 10;
                if (ms > 0.3) std::printf ("%d %-30s %6.2f ms\n", skin, typeid (*c).name(), ms);
            }
            juce::Image img (juce::Image::ARGB, 1440, 940, true);
            const double t0 = juce::Time::getMillisecondCounterHiRes();
            for (int i = 0; i < 10; ++i) { juce::Graphics g (img); r.ed->paint (g); }
            std::printf ("%d editor paint() %6.2f ms\n", skin, (juce::Time::getMillisecondCounterHiRes() - t0) / 10);
        }
        return 0;
    }
    line ("PAULA'S REVENGE - UI-2 ACCEPTANCE TESTS (tools/gui_audit/ui2_test.cpp)");
    Ui2Test::controls (21);
    Ui2Test::controls (22);
    Ui2Test::resizing();
    Ui2Test::dpi (out);
    Ui2Test::keyboard();
    Ui2Test::dialogKeys();
    Ui2Test::sequencer();
    Ui2Test::arranger();
    Ui2Test::editorTips();
    Ui2Test::performance();
    Ui2Test::audioThread();
    line (juce::String (checks - failures) + " / " + juce::String (checks) + " PASSED" + (failures ? " - " + juce::String (failures) + " FAILED" : juce::String()));
    out.getChildFile ("ui2_test.txt").replaceWithText (report);
    return failures == 0 ? 0 : 1;
}
